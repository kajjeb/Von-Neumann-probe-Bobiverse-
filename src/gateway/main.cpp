// Firmware for BobNet, the ESP32-S3 N16R8 gateway (board ADAC): the world's clock and events, the radio
// to the probes (step c), the star map and the "A Bob is born!" call (step e) and the uploads to the website (step f).
//
// Screen: tap a star or probe to see it and centre on it, tap empty space to go back to Sol, drag to
// turn, - and + zoom. Hold a finger on it at power-up to calibrate the touch again.
//
// Words: TICK = the world's clock step. NVS = Non-Volatile Storage, the ESP32's small key-value area
// in flash. MAC = a board's radio address.
//
// Serial commands, typed the way the Project 1 gateway takes them. One key, no Enter:
//   s  status: the world and the probes heard from
//   t  the next TICK now
//   f  switches between 30 s and one hour TICKs
//   a  an alien encounter where the first probe is
//   n  a space anomaly, same
//   u  upload the fleet file to the website now
//   b  celebrates "A Bob is born!" now (speaker and screen test)
//   j  writes the daily journal for today so far, and uploads it (the evening edition replaces it)
//   m  sound on or off
//   h  help
// A line starting with ':' is read to the Enter key:
//   :every N         N seconds between TICKs (10 to 86400)
//   :alien [star]    an encounter at a star, by number
//   :anomaly [star]  a space anomaly, same
//   :newworld        a new world from TICK 0: every probe starts a new life
//
// A serial monitor can send the board's own output back to it ("echo"). Echo arrives many characters
// at once and a key press alone, so characters that arrive together and do not start with ':' are dropped.
#include <Arduino.h>
#include <string.h>

#include <EspNowRadio.h>

#include "BobNet.h"
#include "FleetFile.h"
#include "PreferencesStorage.h"
#include "RadioCare.h"
#include "Screen.h"
#include "Sound.h"
#include "Upload.h"

#define FW_VERSION "2.6.5"
#ifndef BOB_CHANNEL
#define BOB_CHANNEL 1   // WiFi channel; probes search all 13 for it
#endif

using namespace boblink;

// ---- Seconds between TICKs: change this and flash again. 300 = five minutes; 3600 = one hour. ----
static constexpr uint32_t kTickSeconds = 300;
// ---- Seconds between uploads to the website. 600 = ten minutes; do not go much under that. ----
static constexpr uint32_t kUploadSeconds = 600;
// ---- The daily "Bobiverse updates!!!": the hour it comes out (24 h clock) and the time zone ----
// (POSIX TZ string: this one is Eastern time, with daylight saving).
static constexpr int kEditionHour = 18;
static constexpr const char* kTimeZone = "EST5EDT,M3.2.0,M11.1.0";

static constexpr const char* kKey = "world2";   // change the number if boblink::World changes
static neuroevo::PreferencesStorage storage("bobnet");
static EspNowRadio radio;
static BobNet net(radio);
static Chronicle chronicle;   // trail and journal for the website
static constexpr const char* kLogKey = "log2";   // change the number if boblink::Chronicle changes
static Newsroom newsroom;     // the daily journal
static constexpr const char* kNewsKey = "news1";   // change the number if boblink::Newsroom changes
static uint32_t lastTickMs = 0, nextUploadMs = 0, lastDrawMs = 0;
static bobmap::StarMap starMap;
static bool redraw = true;   // the screen is out of date
static constexpr uint32_t kPartyMs = 5000;   // how long the screen celebrates a birth
static uint32_t partyStartMs = 0;
static bool party = false;
static char partyName[9] = {};
static bool uploadNow = false;
static char line[24];
static size_t lineLen = 0;
static bool inLine = false;   // reading a ':' line

static const char* starName(int s) { return s >= 0 && s < bobsim::kNumStars ? bobsim::kStars[s].name : "-"; }
static const char* eventName(uint8_t e) { return e == 1 ? "anomaly" : e == 2 ? "alien encounter" : "none"; }

static void save() {
    const World w = net.world();
    if (!storage.write(kKey, &w, sizeof w)) Serial.println("[save] FAILED");
}

static void saveLog() {
    if (!storage.write(kLogKey, &chronicle, sizeof chronicle)) Serial.println("[save] log FAILED");
}

static void saveNews() {
    if (!storage.write(kNewsKey, &newsroom, sizeof newsroom)) Serial.println("[save] journal FAILED");
}

// Today's date (20261230) and hour in kTimeZone. False until the first upload has set the clock.
static bool localDate(uint32_t& date, int& hour) {
    const time_t t = (time_t)upload::now();
    if (!t) return false;
    struct tm l;
    localtime_r(&t, &l);
    date = (uint32_t)((l.tm_year + 1900) * 10000 + (l.tm_mon + 1) * 100 + l.tm_mday);
    hour = l.tm_hour;
    return true;
}

// Writes an edition and asks for an upload. `close` = the regular evening one.
static void publish(uint32_t date, bool close) {
    if (!newsroom.publish(net, date, close)) {
        if (!close) Serial.println("[journal] nothing to report yet, or today's edition is already out");
        return;
    }
    saveNews();
    const Story s = storyOf(newsroom.editions[newsroom.editionCount - 1]);
    Serial.printf("[journal] %s\n  %s\n  %s\n  %s\n", s.headline.c_str(), s.log.c_str(), s.others.c_str(),
                  s.world.c_str());
    uploadNow = true;
}

// The screen, at once. `status` replaces the probe count in the header.
static void drawScreen(const char* status = nullptr) {
    char buf[24];
    snprintf(buf, sizeof buf, "%d probe%s  ch %u", net.probes(), net.probes() == 1 ? "" : "s", radio.channel());
    screen::draw(starMap, bobmap::makeScene(net, chronicle, millis()), status ? status : buf,
                 party ? partyName : nullptr, (int)((millis() - partyStartMs) / 100));
    lastDrawMs = millis();
    redraw = false;
}

// "A Bob is born!": the sound and the party on the screen.
static void welcome(const char* name, size_t len) {
    snprintf(partyName, sizeof partyName, "%.*s", (int)len, name);
    partyStartMs = millis();
    party = redraw = true;
    sound::play();
}

static void readdPeers() {
    for (int i = 0; i < net.probes(); i++) radio.addPeer(net.probe(i).mac);
}

static void printProbe(const Probe& p) {
    const Report& r = p.last;
    char name[sizeof r.name + 1] = {};
    memcpy(name, r.name, sizeof r.name);
    static const char* const kChoices[] = {"explore", "travel", "replicate"};
    char id[kIdText];
    idText(p.id, id);
    Serial.printf("  %-8s %-9s %02X%02X: TICK %lu, ", name, id, p.mac.b[4], p.mac.b[5], (unsigned long)r.lastTick);
    if (r.lastTick == 0) Serial.print("just joined");
    else if (r.at >= 0) Serial.printf("at %s", starName(r.at));
    else Serial.printf("flying %s -> %s", starName(r.from), starName(r.to));
    Serial.printf(", chose %s, hull %u, ore %u, mood %d, fear %d, copies %u, stars %u%s (heard %lu s ago)\n",
                  r.choice < 3 ? kChoices[r.choice] : "-", r.hull, r.ore, r.mood, r.fear, r.copies, r.stars,
                  r.alive ? "" : ", LOST", (unsigned long)((millis() - p.heardMs) / 1000));
}

static void status() {
    const World& w = net.world();
    Serial.printf("[world] TICK %lu, every %lu s, next in %lu s, event: %s", (unsigned long)w.tick,
                  (unsigned long)w.intervalS, (unsigned long)(net.msToNextTick(millis()) / 1000), eventName(w.event));
    if (w.eventStar >= 0) Serial.printf(" at %s (%u TICKs left)", starName(w.eventStar), w.eventLeft);
    Serial.printf("\n[radio] channel %u, %d probe(s), sends refused %lu, not acknowledged %lu\n", radio.channel(),
                  net.probes(), (unsigned long)EspNowRadio::sendErrors(), (unsigned long)EspNowRadio::undelivered());
    for (int i = 0; i < net.probes(); i++) printProbe(net.probe(i));
}

static void help() {
    Serial.println("keys (no Enter): s status, t TICK now, f 30 s or 1 h TICKs, a alien, n anomaly, u upload, b born sound, m mute, h help, j journal");
    Serial.println("lines (then Enter): :every N, :alien [star], :anomaly [star], :newworld");
}

static void event(Event e, const char* arg) {
    int star = -1;
    if (*arg) star = atoi(arg);
    else if (net.probes() > 0) star = net.probe(0).last.at >= 0 ? net.probe(0).last.at : net.probe(0).last.to;
    if (star < 0 || star >= bobsim::kNumStars) {
        Serial.printf("give a star number, 0 to %d\n", bobsim::kNumStars - 1);
        return;
    }
    net.startEvent(e, star);
    Serial.printf("[event] %s at %s, sent with the next TICK (t = now)\n", eventName((uint8_t)e), starName(star));
}

static void every(uint32_t s) {
    net.setInterval(s, millis());
    save();
    Serial.printf("[world] one TICK every %lu s\n", (unsigned long)s);
}

static void key(char c) {
    if (c == 's') status();
    else if (c == 't') net.tickNow(millis());
    else if (c == 'f') every(net.world().intervalS == 30 ? 3600 : 30);
    else if (c == 'a') event(Event::Alien, "");
    else if (c == 'n') event(Event::Anomaly, "");
    else if (c == 'u') uploadNow = true;
    else if (c == 'b') welcome("Bob", 3);
    else if (c == 'm') Serial.printf("[sound] %s\n", sound::toggleMute() ? "off" : "on");
    else if (c == 'h') help();
    else if (c == 'j') {
        uint32_t date;
        int hour;
        if (localDate(date, hour)) publish(date, false);
        else Serial.println("[journal] no date yet: it comes with the first upload (u)");
    }
}

// Sends the fleet file. Blocks for some seconds (WiFi join, clock, HTTPS).
static void sendFleet() {
    if (!upload::configured()) {
        Serial.println("[upload] not set up: src/gateway/Secrets.h needs the WiFi name, password and token");
        return;
    }
    if (net.probes() == 0) {   // keep the last file rather than upload an empty fleet
        Serial.println("[upload] no probe heard yet, nothing sent");
        return;
    }
    drawScreen("uploading...");   // the screen holds still until the upload is over
    bool ok = false;
    if (upload::join(kTimeZone)) ok = upload::put(fleetJson(net, chronicle, FW_VERSION, upload::now(), &newsroom));
    upload::leave();
    radio.setChannel(BOB_CHANNEL);   // back to the probes' channel
    Serial.printf("[upload] %s; radio back on channel %u\n", ok ? "done" : "failed", radio.channel());
}

// A ':' line. Anything unknown is ignored without a reply, so an echo cannot keep itself going.
static void command(char* cmd) {
    char* arg = strchr(cmd, ' ');
    if (arg) *arg++ = '\0';
    else arg = cmd + strlen(cmd);
    if (strcmp(cmd, "every") == 0) {
        const long s = atol(arg);
        if (s >= 10 && s <= 86400) every((uint32_t)s);
    } else if (strcmp(cmd, "alien") == 0) event(Event::Alien, arg);
    else if (strcmp(cmd, "anomaly") == 0) event(Event::Anomaly, arg);
    else if (strcmp(cmd, "newworld") == 0) {
        net.newWorld(esp_random() | 1, millis());
        save();
        chronicle.startWorld(net.world().seed);
        saveLog();
        newsroom.startWorld(net.world().seed);
        saveNews();
        Serial.println("[world] new world, first TICK in 30 s");
    }
}

static void handleSerial() {
    while (Serial.available()) {
        const char c = (char)Serial.read();
        const bool enter = c == '\r' || c == '\n';
        if (inLine) {
            if (!enter) {
                if (lineLen < sizeof(line)) line[lineLen] = c;
                lineLen++;
                continue;
            }
            if (lineLen > 0 && lineLen < sizeof(line)) {
                line[lineLen] = '\0';
                command(line);
            }
            inLine = false;
        } else if (c == ':') {
            inLine = true;
            lineLen = 0;
        } else if (!enter) {
            delay(5);   // let the rest of a burst arrive
            const int next = Serial.peek();
            if (next < 0 || next == '\r' || next == '\n') key(c);
            else while (Serial.available() && Serial.peek() != '\n') Serial.read();   // echo or paste: drop it
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(2000);   // give the USB serial port time to appear
    Serial.printf("[boot] bobnet %s, flash %u MB, PSRAM %u MB\n", FW_VERSION,
                  (unsigned)(ESP.getFlashChipSize() / (1024 * 1024)), (unsigned)(ESP.getPsramSize() / (1024 * 1024)));
    if (!radio.begin(BOB_CHANNEL)) Serial.println("[radio] ESP-NOW did not start");
    radio.setPaced(true);
    screen::begin();
    if (!sound::begin()) Serial.println("[sound] did not start");
    World w;
    if (storage.read(kKey, &w, sizeof w) != sizeof w) {
        w = World();
        w.seed = esp_random() | 1;   // never 0: a probe takes 0 as "not born"
        Serial.println("[load] no saved world, made a new one");
    }
    w.intervalS = kTickSeconds;   // the code wins over the saved value; 'f' and ':every' hold until a restart
    net.begin(w, millis());
    save();
    if (storage.read(kLogKey, &chronicle, sizeof chronicle) != sizeof chronicle) chronicle = Chronicle();
    chronicle.startWorld(w.seed);
    if (storage.read(kNewsKey, &newsroom, sizeof newsroom) != sizeof newsroom) newsroom = Newsroom();
    newsroom.startWorld(w.seed);
    nextUploadMs = millis() + 60000;   // first upload after the probes have checked in
    Serial.printf("[boot] website upload: %s\n", upload::configured() ? "set up" : "not set up (no Secrets.h)");
    help();
    status();
}

void loop() {
    handleSerial();
    tttlink::Frame f;
    while (radio.receive(f)) {
        bool joined = false, named = false;
        const int i = net.onReceive(f.peer, f.data, f.len, millis(), &joined, &named);
        if (i < 0) continue;
        if (named) save();   // the ID must survive a restart
        if (joined) Serial.println("[probe] joined:");
        printProbe(net.probe(i));
        redraw = true;
        if (chronicle.isBirth(net.probe(i).mac, net.probe(i).last)) {   // before note(), which records it
            Serial.println("[probe] a Bob is born!");
            welcome(net.probe(i).last.name, sizeof net.probe(i).last.name);
        }
        if (chronicle.note(net.probe(i).mac, net.probe(i).last, upload::now())) saveLog();
        if (newsroom.note(net.probe(i).mac, net.probe(i).last)) saveNews();
    }
    if (net.poll(millis())) {
        redraw = true;
        save();
        lastTickMs = millis();
        const World& w = net.world();
        if (chronicle.noteWorld(w, upload::now())) {
            saveLog();
            newsroom.noteEvent(w.event, w.eventStar);
            saveNews();
        }
        Serial.printf("[tick] %lu, event: %s %s\n", (unsigned long)w.tick, eventName(w.event),
                      w.eventStar >= 0 ? starName(w.eventStar) : "");
    }
    careForRadio(radio, save, readdPeers);
    uint32_t date;
    int hour;
    if (localDate(date, hour) && newsroom.due(date, hour, kEditionHour)) publish(date, true);
    // Upload a few seconds after a TICK, once the reports are in.
    const bool due = (int32_t)(millis() - nextUploadMs) >= 0 && millis() - lastTickMs >= 4000;
    if (!party && (uploadNow || (due && upload::configured()))) {   // an upload would freeze the party
        uploadNow = false;
        nextUploadMs = millis() + kUploadSeconds * 1000u;
        sendFleet();
    }
    if (screen::handleTouch(starMap)) redraw = true;
    // Touch and news redraw at most ten times a second; otherwise once a second, for the countdown.
    const uint32_t age = millis() - lastDrawMs;
    if (party && millis() - partyStartMs >= kPartyMs) {
        party = false;
        redraw = true;
    }
    if (age >= 1000 || ((redraw || party) && age >= 100)) drawScreen();
    delay(2);
}

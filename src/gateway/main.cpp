// Step 2c firmware for BobNet, the ESP32-S3 N16R8 gateway (board ADAC): the world's clock and events,
// and the radio to the probes. The screen (step e) and the site uploads (step f) are not here yet.
//
// Words: TICK = the world's clock step. NVS = Non-Volatile Storage, the ESP32's small key-value area
// in flash. MAC = a board's radio address.
//
// Serial commands, each on its own line (type it, then Enter):
//   s               status: the world and the probes heard from
//   t               the next TICK now
//   every N         N seconds between TICKs (10 to 86400; 3600 = one hour)
//   alien [star]    an encounter at a star (no number: where the first probe is)
//   anomaly [star]  a space anomaly, same
//   newworld        a new world from TICK 0: every probe starts a new life
//   h               help
#include <Arduino.h>
#include <string.h>

#include <EspNowRadio.h>

#include "BobNet.h"
#include "PreferencesStorage.h"
#include "RadioCare.h"

#define FW_VERSION "2.3.0"
#ifndef BOB_CHANNEL
#define BOB_CHANNEL 1   // WiFi channel; probes search all 13 for it
#endif

using namespace boblink;

static constexpr const char* kKey = "world1";
static neuroevo::PreferencesStorage storage("bobnet");
static EspNowRadio radio;
static BobNet net(radio);
static char line[24];
static size_t lineLen = 0;

static const char* starName(int s) { return s >= 0 && s < bobsim::kNumStars ? bobsim::kStars[s].name : "-"; }
static const char* eventName(uint8_t e) { return e == 1 ? "anomaly" : e == 2 ? "alien encounter" : "none"; }

static void save() {
    const World w = net.world();
    if (!storage.write(kKey, &w, sizeof w)) Serial.println("[save] FAILED");
}

static void readdPeers() {
    for (int i = 0; i < net.probes(); i++) radio.addPeer(net.probe(i).mac);
}

static void printProbe(const Probe& p) {
    const Report& r = p.last;
    char name[sizeof r.name + 1] = {};
    memcpy(name, r.name, sizeof r.name);
    static const char* const kChoices[] = {"explore", "travel", "replicate"};
    Serial.printf("  %-8s %02X%02X: TICK %lu, ", name, p.mac.b[4], p.mac.b[5], (unsigned long)r.lastTick);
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
    Serial.println("commands, then Enter: s status, t TICK now, every N, alien [star], anomaly [star], newworld, h");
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

// Anything that is not a command is ignored without a reply, so an echo cannot keep itself going.
static void command(char* cmd) {
    char* arg = strchr(cmd, ' ');
    if (arg) *arg++ = '\0';
    else arg = cmd + strlen(cmd);
    if (strcmp(cmd, "s") == 0) status();
    else if (strcmp(cmd, "t") == 0) net.tickNow(millis());
    else if (strcmp(cmd, "every") == 0) {
        const long s = atol(arg);
        if (s < 10 || s > 86400) return;
        net.setInterval((uint32_t)s, millis());
        save();
        Serial.printf("[world] one TICK every %ld s\n", s);
    } else if (strcmp(cmd, "alien") == 0) event(Event::Alien, arg);
    else if (strcmp(cmd, "anomaly") == 0) event(Event::Anomaly, arg);
    else if (strcmp(cmd, "newworld") == 0) {
        net.newWorld(esp_random() | 1, millis());
        save();
        Serial.println("[world] new world, first TICK in 30 s");
    } else if (strcmp(cmd, "h") == 0) help();
}

static void handleSerial() {
    while (Serial.available()) {
        const char c = (char)Serial.read();
        if (c != '\r' && c != '\n') {
            if (lineLen < sizeof(line)) line[lineLen] = c;
            lineLen++;
            continue;
        }
        if (lineLen > 0 && lineLen < sizeof(line)) {
            line[lineLen] = '\0';
            command(line);
        }
        lineLen = 0;
    }
}

void setup() {
    Serial.begin(115200);
    delay(2000);   // give the USB serial port time to appear
    Serial.printf("[boot] bobnet %s, flash %u MB, PSRAM %u MB\n", FW_VERSION,
                  (unsigned)(ESP.getFlashChipSize() / (1024 * 1024)), (unsigned)(ESP.getPsramSize() / (1024 * 1024)));
    if (!radio.begin(BOB_CHANNEL)) Serial.println("[radio] ESP-NOW did not start");
    radio.setPaced(true);
    World w;
    if (storage.read(kKey, &w, sizeof w) != sizeof w) {
        w = World();
        w.seed = esp_random() | 1;   // never 0: a probe takes 0 as "not born"
        Serial.println("[load] no saved world, made a new one");
    }
    net.begin(w, millis());
    save();
    help();
    status();
}

void loop() {
    handleSerial();
    tttlink::Frame f;
    while (radio.receive(f)) {
        bool joined = false;
        const int i = net.onReceive(f.peer, f.data, f.len, millis(), &joined);
        if (i < 0) continue;
        if (joined) Serial.println("[probe] joined:");
        printProbe(net.probe(i));
    }
    if (net.poll(millis())) {
        save();
        const World& w = net.world();
        Serial.printf("[tick] %lu, event: %s %s\n", (unsigned long)w.tick, eventName(w.event),
                      w.eventStar >= 0 ? starName(w.eventStar) : "");
    }
    careForRadio(radio, save, readdPeers);
    delay(2);
}

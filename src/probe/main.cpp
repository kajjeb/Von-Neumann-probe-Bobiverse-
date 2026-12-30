// Probe firmware for one ESP32-S3 SuperMini. Step b: evolves a probe brain on the board, the same way
// the PC program (src/train) does, and keeps the champion in flash. Step c: flies in BobNet's world,
// one move for each TICK the gateway sends, steered by that champion, and reports back.
//
// Words: NVS = Non-Volatile Storage, the ESP32's small key-value area in flash. PSRAM = extra RAM chip
// (not used here). Stack = the memory a task uses for its local variables; "stack free" is the least it
// has had left. Heap = the memory handed out while the program runs.
//
// Serial commands, each on its own line (type it, then Enter): s status, m measure the champion on 200
// unseen scenarios, k save now, name X (up to 8 letters), erase (erase the saved champion and restart),
// h help.
// A whole line is needed because a serial monitor that is just opening can send the board's own output
// back to it ("echo"). With one-key commands the board then obeyed letters from its own messages.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <string.h>

#include <EspNowRadio.h>

#include "BobBrain.h"
#include "Life.h"
#include "Persistence.h"
#include "PreferencesStorage.h"
#include "ProbeLink.h"
#include "RadioCare.h"

#define FW_VERSION "2.3.3"

using namespace bobsim;

static constexpr uint16_t kDataVersion = 1;   // saved champion format: bump when the brain's meaning changes
static constexpr const char* kKey = "champ";
static constexpr uint32_t kReportEveryMs = 30000;
static constexpr uint32_t kSeed = 1;           // same as try 1 of the PC program, so the two can be compared
static constexpr uint32_t kUnseenFirst = 100000;
static constexpr int kUnseen = 200;

static neuroevo::PreferencesStorage storage("bob_v1");
static Training training;
static neuroevo::Rng rng(kSeed);
static BrainEvolution evo(fitness, &training, rng, randomBrain);

static EspNowRadio radio;
static boblink::ProbeLink net(radio);
static boblink::Life life;
// Its own namespace, so "erase" (the brain) does not end the probe's life.
static neuroevo::PreferencesStorage lifeStorage("bob_life");
static constexpr const char* kLifeKey = "life3";   // change the number if boblink::Life changes
static BrainGenome pilot;          // a copy of the champion that steers the live flight
static uint32_t probeSeed = 1;     // from the MAC: this probe's birth traits
static char probeName[9] = "Bob";
static uint8_t channel = 1;
static bool radioUp = false;

static uint32_t lastSaveMs = 0, lastReportMs = 0, trainMs = 0, gensThisBoot = 0;
static int32_t savedFitness = INT32_MIN;
static char line[16];         // the command being typed
static size_t lineLen = 0;    // counts past sizeof(line), so a long line can never pass as a command

static void save() {
    const BrainGenome& champ = evo.champion();
    const neuroevo::ChampionMeta meta = {evo.generations(), 0, {0, 0, 0}};
    if (neuroevo::saveChampion(storage, kKey, kDataVersion, champ, meta)) {
        savedFitness = champ.fitness;
        lastSaveMs = millis();
        Serial.printf("[save] generation %lu, %.1f points per run\n", (unsigned long)meta.generations,
                      (double)champ.fitness / training.count);
    } else {
        Serial.println("[save] FAILED");
    }
}

static void printFlight() {
    if (!life.born()) {
        Serial.println("[flight] not born yet: waiting for BobNet's first TICK");
        return;
    }
    const Sim& s = life.sim;
    char id[boblink::kIdText];
    boblink::idText(life.id, id);
    Serial.printf("[flight] %s %s, TICK %lu, ", probeName, id[0] ? id : "(no ID yet)", (unsigned long)life.lastTick);
    if (s.at() >= 0) Serial.printf("at %s%s", kStars[s.at()].name, s.building() ? ", building a copy" : "");
    else Serial.printf("flying %s -> %s", kStars[s.from()].name, kStars[s.to()].name);
    Serial.printf(", hull %d, ore %d, mood %d, fear %d, copies %d, stars %d\n", s.hull(), s.ore(), s.mood(),
                  s.fear(), s.outcome().replicas, s.outcome().starsVisited);
}

// Puts the probe's latest state into the report the radio sends.
static void refreshReport() {
    boblink::Report r = {};
    life.fill(r);
    strncpy(r.name, probeName, sizeof r.name);
    r.generation = evo.generations();
    unsigned a = 0, b = 0, c = 0;
    sscanf(FW_VERSION, "%u.%u.%u", &a, &b, &c);
    r.fw[0] = (uint8_t)a;
    r.fw[1] = (uint8_t)b;
    r.fw[2] = (uint8_t)c;
    net.setReport(r);
}

static void saveLife() {
    if (life.born() && !lifeStorage.write(kLifeKey, &life, sizeof life)) Serial.println("[save] flight FAILED");
}

static void readdPeers() {
    if (net.connected()) radio.addPeer(net.gateway());
}

// The radio and the flight. Called from loop() and between two scored brains during training, so a
// long generation does not keep BobNet waiting.
static void serviceRadio() {
    if (!radioUp) return;
    tttlink::Frame f;
    while (radio.receive(f)) {
        const bool before = net.connected();
        boblink::Tick t;
        if (!net.onReceive(f.peer, f.data, f.len, millis(), t)) continue;
        if (!before) Serial.printf("[radio] found BobNet on channel %u\n", channel);
        const bool newWorld = t.worldSeed != life.worldSeed;
        const uint32_t was = life.lastTick;
        const uint16_t hadId = life.id.num;
        const uint32_t lived = life.advance(t, probeSeed, brainPolicy, &pilot);
        // The first probe of a world is always Bob, whatever this board was called before.
        if (life.id.star == 0 && life.id.num == 1 && (hadId != 1 || newWorld) && strcmp(probeName, "Bob") != 0) {
            strcpy(probeName, "Bob");
            lifeStorage.write("name", probeName, sizeof probeName);
            refreshReport();
        }
        if (life.id.num != hadId && life.id.num != 0 && !newWorld && lived == 0 && life.lastTick == was) {
            saveLife();   // only the ID is new, nothing to report
            printFlight();
        }
        if (newWorld || lived > 0 || life.lastTick != was) {
            saveLife();
            printFlight();
            refreshReport();
            net.report(millis(), esp_random() % 50);
        }
    }
    const bool was = net.connected();
    net.poll(millis());
    if (was && !net.connected()) Serial.println("[radio] lost BobNet, searching");
    if (net.takeChannelStep()) {
        channel = channel % boblink::ProbeLink::kChannels + 1;
        radio.setChannel(channel);
    }
    net.sendSearch();
    boblink::careForRadio(radio, saveLife, readdPeers);
}

static void status() {
    printFlight();
    Serial.printf("[radio] %s, channel %u\n", net.connected() ? "linked to BobNet" : "searching for BobNet", channel);
    Serial.printf("[train] generation %lu, %.1f points per run, %.0f ms per generation\n",
                  (unsigned long)evo.generations(), (double)evo.champion().fitness / training.count,
                  gensThisBoot ? (double)trainMs / gensThisBoot : 0.0);
    Serial.printf("[mem] heap free %u, lowest %u, largest block %u, stack free %u bytes\n",
                  (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
                  (unsigned)uxTaskGetStackHighWaterMark(nullptr));
}

// What the champion does in scenarios it was not trained on.
static void measure() {
    const BrainGenome champ = evo.champion();
    long alive = 0, stars = 0, copies = 0, total = 0;
    const uint32_t start = millis();
    for (int i = 0; i < kUnseen; i++) {
        const Outcome o = run(kUnseenFirst + i, brainPolicy, const_cast<BrainGenome*>(&champ));
        alive += o.alive;
        stars += o.starsVisited;
        copies += o.replicas;
        total += points(o, training.score);
        delay(0);
        serviceRadio();
    }
    Serial.printf("[measure] %d unseen scenarios: alive %ld%%, stars %.1f, copies %.1f, points %.1f (%lu ms)\n",
                  kUnseen, alive * 100 / kUnseen, (double)stars / kUnseen, (double)copies / kUnseen,
                  (double)total / kUnseen, (unsigned long)(millis() - start));
}

static void help() {
    Serial.println("commands, then Enter: s status, m measure the champion, k save now, name X, erase (saved champion), h help");
}

// Anything that is not exactly a command is ignored without a reply, so an echo cannot keep itself going.
static void command(const char* cmd) {
    if (strcmp(cmd, "s") == 0) status();
    else if (strcmp(cmd, "m") == 0) measure();
    else if (strcmp(cmd, "k") == 0) save();
    else if (strcmp(cmd, "h") == 0) help();
    else if (strncmp(cmd, "name ", 5) == 0 && cmd[5]) {
        strncpy(probeName, cmd + 5, sizeof(probeName) - 1);
        lifeStorage.write("name", probeName, sizeof probeName);
        refreshReport();
        Serial.printf("[name] %s (BobNet hears it at the next report)\n", probeName);
    } else if (strcmp(cmd, "erase") == 0) {
        storage.clear();
        ESP.restart();
    }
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

// Runs between two scored brains, so the board stays responsive during a long generation.
static void breathe(void*) {
    delay(0);
    serviceRadio();
}

void setup() {
    Serial.begin(115200);
    delay(2000);   // give the USB serial port time to appear
    Serial.printf("[boot] probe %s, %u MHz, flash %u MB\n", FW_VERSION, (unsigned)getCpuFrequencyMhz(),
                  (unsigned)(ESP.getFlashChipSize() / (1024 * 1024)));
    Serial.printf("[boot] one brain %u bytes, one probe world %u bytes, evolution %u bytes\n",
                  (unsigned)sizeof(BrainGenome), (unsigned)sizeof(Sim), (unsigned)sizeof(evo));
    help();

    useBigStepsWhenStuck(evo);
    evo.setTick(breathe);
    BrainGenome saved;
    neuroevo::ChampionMeta meta;
    if (neuroevo::loadChampion(storage, kKey, kDataVersion, saved, meta)) {
        evo.init(&saved);
        evo.setGenerations(meta.generations);
        savedFitness = evo.champion().fitness;
        Serial.printf("[load] saved champion from generation %lu\n", (unsigned long)meta.generations);
    } else {
        evo.init();
        Serial.println("[load] nothing saved, starting from random brains");
    }

    pilot = evo.champion();
    if (lifeStorage.read("name", probeName, sizeof probeName) != sizeof probeName || strcmp(probeName, "Bob1") == 0)
        strcpy(probeName, "Bob");   // "Bob1" was the default before IDs: the number is in the ID now
    if (lifeStorage.read(kLifeKey, &life, sizeof life) != sizeof life) life = boblink::Life();
    const uint64_t mac = ESP.getEfuseMac();
    probeSeed = mix((uint32_t)mac, (uint32_t)(mac >> 32), 0) | 1;
    // Boards on one supply should not all draw the radio's start-up current at the same moment.
    delay(esp_random() % 3000);
    radioUp = radio.begin(channel);
    if (!radioUp) Serial.println("[radio] ESP-NOW did not start");
    radio.setPaced(true);
    refreshReport();
    status();
}

void loop() {
    handleSerial();
    serviceRadio();

    const uint32_t start = millis();
    evo.step();
    pilot = evo.champion();
    trainMs += millis() - start;
    gensThisBoot++;

    if (millis() - lastReportMs >= kReportEveryMs || gensThisBoot == 1 || gensThisBoot % 100 == 0) {
        status();
        lastReportMs = millis();
    }
    // Keep a better champion, but not too often: flash wears out.
    if (evo.champion().fitness > savedFitness &&
        (lastSaveMs == 0 || millis() - lastSaveMs >= neuroevo::kAutoSaveMinIntervalMs))
        save();
    delay(1);
}

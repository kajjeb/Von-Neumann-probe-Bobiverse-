// Step 2b firmware for one ESP32-S3 SuperMini: evolves a probe brain on the board, the same way the
// PC program (src/train) does, reports speed and memory, and keeps the champion in flash.
//
// Words: NVS = Non-Volatile Storage, the ESP32's small key-value area in flash. PSRAM = extra RAM chip
// (not used here). Stack = the memory a task uses for its local variables; "stack free" is the least it
// has had left. Heap = the memory handed out while the program runs.
//
// Serial commands, each on its own line (type it, then Enter): s status, m measure the champion on 200
// unseen scenarios, k save now, erase (erase the saved champion and restart), h help.
// A whole line is needed because a serial monitor that is just opening can send the board's own output
// back to it ("echo"). With one-key commands the board then obeyed letters from its own messages.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <string.h>

#include "BobBrain.h"
#include "Persistence.h"
#include "PreferencesStorage.h"

#define FW_VERSION "2.2.1"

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

static uint32_t lastSaveMs = 0, lastReportMs = 0, trainMs = 0, gensThisBoot = 0;
static int32_t savedFitness = INT32_MIN;
static char line[8];          // the command being typed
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

static void status() {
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
    }
    Serial.printf("[measure] %d unseen scenarios: alive %ld%%, stars %.1f, copies %.1f, points %.1f (%lu ms)\n",
                  kUnseen, alive * 100 / kUnseen, (double)stars / kUnseen, (double)copies / kUnseen,
                  (double)total / kUnseen, (unsigned long)(millis() - start));
}

static void help() {
    Serial.println("commands, then Enter: s status, m measure the champion, k save now, erase (saved champion), h help");
}

// Anything that is not exactly a command is ignored without a reply, so an echo cannot keep itself going.
static void command(const char* cmd) {
    if (strcmp(cmd, "s") == 0) status();
    else if (strcmp(cmd, "m") == 0) measure();
    else if (strcmp(cmd, "k") == 0) save();
    else if (strcmp(cmd, "h") == 0) help();
    else if (strcmp(cmd, "erase") == 0) {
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
static void breathe(void*) { delay(0); }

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
    status();
}

void loop() {
    handleSerial();

    const uint32_t start = millis();
    evo.step();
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

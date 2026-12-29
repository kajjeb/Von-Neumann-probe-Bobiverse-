// PC program: evolves a probe brain in the simulator, then measures it on scenarios it never saw.
//   pio run -e train -t exec
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "BobBrain.h"

using namespace bobsim;

static constexpr uint32_t kUnseenFirst = 100000;   // test seeds, far from the training seeds
static constexpr int kUnseen = 1000;

static Action alwaysTravel(const int8_t*, void*) { return Action::kTravel; }

// A rule written by hand that reads the same inputs: copy when there is ore enough, move on when
// the mood has sunk back to flat (nothing new has happened for a while), else explore.
static Action handRule(const int8_t* in, void*) {
    if (in[kOre] >= Rules().replicaOre * kInputOn / kMaxOre) return Action::kReplicate;
    if (in[kMood] < 3) return Action::kTravel;
    return Action::kExplore;
}

// Watching the winner: wraps a policy and counts what it chooses.
struct Watched {
    Policy policy;
    void* ctx;
    long chosen[kNumActions] = {};
};

static Action watch(const int8_t* in, void* ctx) {
    Watched& w = *static_cast<Watched*>(ctx);
    const Action a = w.policy(in, w.ctx);
    w.chosen[(int)a]++;
    return a;
}

static void report(const char* name, Policy policy, void* ctx, const Score& score) {
    Watched w{policy, ctx};
    long alive = 0, stars = 0, copies = 0, total = 0;
    long probes[2] = {}, byAmbition[2] = {};   // copies made by the less [0] and more [1] ambitious
    for (int i = 0; i < kUnseen; i++) {
        const Outcome o = run(kUnseenFirst + i, watch, &w);
        alive += o.alive;
        stars += o.starsVisited;
        copies += o.replicas;
        total += points(o, score);
        const int keen = o.ambition > kInputOn / 2;
        probes[keen]++;
        byAmbition[keen] += o.replicas;
    }
    const long decisions = w.chosen[0] + w.chosen[1] + w.chosen[2];
    printf("%-16s %5ld%% %8.1f %8.1f %8.1f %10.1f %8.1f   %3ld/%ld/%ld\n", name, alive * 100 / kUnseen, (double)stars / kUnseen,
           (double)copies / kUnseen, (double)total / kUnseen, (double)byAmbition[0] / probes[0],
           (double)byAmbition[1] / probes[1], w.chosen[0] * 100 / decisions, w.chosen[1] * 100 / decisions,
           w.chosen[2] * 100 / decisions);
}

// Usage: program [generations] [tries] [score]
// Each try starts from different random brains; the best one is kept. score is "personality"
// (default), "balanced" (copy 10, star 3), "copies" (20, 1) or "explore" (3, 5).
int main(int argc, char** argv) {
    const int generations = argc > 1 ? atoi(argv[1]) : 1500;
    const int tries = argc > 2 ? atoi(argv[2]) : 3;
    const char* mode = argc > 3 ? argv[3] : "personality";
    Training training;
    training.score.byPersonality = strcmp(mode, "personality") == 0;
    if (strcmp(mode, "copies") == 0) training.score.perCopy = 20, training.score.perStar = 1;
    else if (strcmp(mode, "explore") == 0) training.score.perCopy = 3, training.score.perStar = 5;
    else if (!training.score.byPersonality && strcmp(mode, "balanced") != 0) {
        printf("unknown score \"%s\"\n", mode);
        return 1;
    }
    if (generations < 1 || tries < 1) {
        printf("generations and tries must be 1 or more\n");
        return 1;
    }

    BrainGenome champion = {};
    for (int t = 1; t <= tries; t++) {
        neuroevo::Rng rng(t);
        BrainEvolution evo(fitness, &training, rng, randomBrain);
        useBigStepsWhenStuck(evo);
        evo.init();
        for (int g = 0; g < generations; g++) evo.step();
        printf("try %d: %.1f points per training run\n", t, (double)evo.champion().fitness / training.count);
        if (t == 1 || evo.champion().fitness > champion.fitness) champion = evo.champion();
    }

    printf("\n%d unseen scenarios, score: %s\n", kUnseen, mode);
    printf("%-16s %6s %8s %8s %8s %21s   %s\n", "policy", "alive", "stars", "copies", "points", "copies if ambition is",
           "% of choices");
    printf("%-16s %6s %8s %8s %8s %10s %8s   %s\n", "", "", "", "", "", "low", "high", "explore/travel/replicate");
    report("evolved brain", brainPolicy, &champion, training.score);
    report("hand rule", handRule, nullptr, training.score);
    report("always travel", alwaysTravel, nullptr, training.score);
}

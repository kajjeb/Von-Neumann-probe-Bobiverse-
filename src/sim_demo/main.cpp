// PC program: runs a few simple fixed policies through the same 1000 scenarios. It shows that the
// simulator works and gives step b's evolved network something to beat.
#include <stdio.h>

#include "BobSim.h"

using namespace bobsim;

static Action alwaysExplore(const int8_t*, void*) { return Action::kExplore; }
static Action alwaysTravel(const int8_t*, void*) { return Action::kTravel; }

// Takes turns: ctx counts the decisions made so far.
static Action takeTurns(const int8_t*, void* ctx) {
    int& n = *static_cast<int*>(ctx);
    return static_cast<Action>(n++ % kNumActions);
}

// Mostly explores, leaves every 8th decision, and tries for a copy every 7th.
static Action steady(const int8_t*, void* ctx) {
    const int n = ++*static_cast<int*>(ctx);
    if (n % 8 == 0) return Action::kTravel;
    if (n % 7 == 0) return Action::kReplicate;
    return Action::kExplore;
}

int main() {
    const struct { const char* name; Policy policy; } policies[] = {
        {"always explore", alwaysExplore},
        {"always travel", alwaysTravel},
        {"take turns", takeTurns},
        {"steady", steady},
    };
    const int runs = 1000;
    printf("%-16s %6s %8s %8s %8s %8s\n", "policy", "alive", "stars", "copies", "ore", "ly");
    for (const auto& p : policies) {
        long alive = 0, stars = 0, copies = 0, ore = 0;
        long long flown = 0;
        for (int seed = 1; seed <= runs; seed++) {
            int count = 0;
            const Outcome o = run((uint32_t)seed, p.policy, &count);
            alive += o.alive;
            stars += o.starsVisited;
            copies += o.replicas;
            ore += o.oreMined;
            flown += o.distance;
        }
        printf("%-16s %5ld%% %8.1f %8.1f %8.1f %8.1f\n", p.name, alive * 100 / runs, (double)stars / runs,
               (double)copies / runs, (double)ore / runs, (double)flown / runs / 100);
    }
}

#pragma once
// BobBrain (Bob brain): joins the NeuroEvo engine to the simulator. No Arduino code.
//
// The brain is an Mlp<9, 6, 3> (Mlp = multi-layer perceptron, a small neural network): 9 inputs,
// 6 hidden neurons, 3 outputs, one per action. The highest output is the probe's choice.
// Evolution needs a score ("fitness", higher is better) for a brain: it lives the same seeded
// scenarios as every other brain and earns points for what it did there.
#include <stdint.h>

#include "BobSim.h"
#include "Evolution.h"
#include "Mlp.h"

namespace bobsim {

using Brain = neuroevo::Mlp<kNumInputs, 6, kNumActions>;
using BrainGenome = Brain::G;                        // the 81 weights and biases, plus fitness
using BrainEvolution = neuroevo::Evolution<Brain::kParams>;

inline Action think(const BrainGenome& g, const int8_t* in) {
    int32_t out[kNumActions];
    Brain::forward(g, in, out);
    int best = 0;
    for (int a = 1; a < kNumActions; a++)
        if (out[a] > out[best]) best = a;
    return static_cast<Action>(best);
}

// The brain as a simulator Policy: ctx (context) is the genome.
inline Action brainPolicy(const int8_t* in, void* ctx) { return think(*static_cast<const BrainGenome*>(ctx), in); }

// What a run is worth, in points. By default each probe is scored by its own personality: an ambitious
// one earns more for a copy, a curious one more for a new star. The brain sees both inputs, so it can
// learn to act on them. With byPersonality false every probe earns perCopy and perStar.
struct Score {
    bool byPersonality = true;
    int perCopy = 10;       // a copy finished (not used by personality)
    int perStar = 3;        // a new star visited (not used by personality)
    int perTenTicks = 1;    // every 10 TICKs alive
};

inline int32_t points(const Outcome& o, const Score& s) {
    // By personality: a copy is worth 2 to 20 with ambition, a new star 1 to 6 with curiosity.
    const int copy = s.byPersonality ? 2 + o.ambition * 18 / kInputOn : s.perCopy;
    const int star = s.byPersonality ? 1 + o.curiosity * 5 / kInputOn : s.perStar;
    return o.replicas * copy + (o.starsVisited - 1) * star + o.ticksAlive / 10 * s.perTenTicks;
}

// The scenarios a brain is trained on: seeds firstSeed .. firstSeed + count - 1.
struct Training {
    uint32_t firstSeed = 1;
    int count = 64;
    Score score;
    Rules rules;
};

// Fitness callback for NeuroEvo: total points over the training scenarios. ctx is a Training.
inline int32_t fitness(const BrainGenome& g, void* ctx) {
    const Training& t = *static_cast<const Training*>(ctx);
    int32_t total = 0;
    for (int i = 0; i < t.count; i++)
        total += points(run(t.firstSeed + i, brainPolicy, const_cast<BrainGenome*>(&g), t.rules), t.score);
    return total;
}

// Sets up an evolution the way that trained best: after 100 generations without progress, the
// copies are changed with bigger steps (NeuroEvo's "stall-breaker A") until something improves.
inline void useBigStepsWhenStuck(BrainEvolution& evo) {
    neuroevo::StallConfig stall;
    stall.mode = neuroevo::StallMode::kBigSteps;
    stall.triggerGens = 100;
    evo.setStall(stall);
}

// Fresh random brain, for the first generation.
inline void randomBrain(BrainGenome& g, neuroevo::Rng& rng, void*) { Brain::randomize(g, rng); }

}  // namespace bobsim

#pragma once
// BobSim (Bob simulator): one probe living among the real nearby stars. No Arduino code, so the same
// file runs in PC tests and later on a SuperMini. Whole numbers only, so both give identical results.
//
// Time moves in TICKs (the fleet's clock step). Each TICK the probe's policy (the thing that decides:
// later the 9-6-3 neural network) sees 9 inputs and picks explore, travel or replicate. Code, not the
// policy, works out how: which star to fly to, how much to mine.
//
// A scenario is a world built from a seed (the starting number of the randomness): the same seed gives
// the same ore, hazards, encounters and luck, so every candidate policy is compared fairly.
#include <stdint.h>

#include "Stars.h"

namespace bobsim {

enum class Action : uint8_t { kExplore = 0, kTravel = 1, kReplicate = 2 };
constexpr int kNumActions = 3;

// Order of the 9 inputs; the first seven match "traits" in doc/data-format.md.
enum Input : int {
    kAmbition = 0, kEgo, kFear, kCuriosity, kBrotherhood,
    kAnomaly,   // a space anomaly at the current star
    kAlien,     // an extra-terrestrial encounter at the current star
    kSpare1,    // not chosen yet: always 0
    kSpare2,    // not chosen yet: always 0
    kNumInputs
};
// The first five inputs are personality. They come from the seed and stay put for a whole run.
// That is a placeholder: which ones are fixed at birth and which change is not decided.
constexpr int kNumTraits = 5;
constexpr int8_t kInputOn = 127;   // inputs run from 0 to 127

// The numbers that shape the world. First guesses, to tune when the network starts training (step b).
struct Rules {
    int ticks = 240;          // length of one run (10 days at one TICK an hour)
    int startStar = 0;        // index in kStars; 0 = Sol
    int lyPerTick = 1;        // speed: light years flown per TICK
    int fuelPerLy = 4;        // fuel burned per light year; a full tank of 100 flies 25 ly
    int refuel = 15;          // fuel gained by one TICK of exploring
    int mineRate = 10;        // most ore mined in one TICK of exploring
    int maxStarOre = 100;     // a star holds 0..this much ore
    int replicaOre = 60;      // ore one copy costs
    int replicaTicks = 6;     // TICKs one copy takes to build
    int maxHazard = 5;        // a star's chance of a hit per TICK, 0..this many percent (Sol: 0)
    int anomalyPercent = 15;  // share of stars with an anomaly
    int alienPercent = 10;    // share of stars with an encounter
};
constexpr int kFullTank = 100, kFullHull = 100, kMaxOre = 100;

// Scrambles numbers into one random-looking number. Luck is looked up by (seed, what, where, when)
// instead of drawn in turn, so what one policy does never changes the dice another one gets.
inline uint32_t mix(uint32_t seed, uint32_t what, uint32_t a, uint32_t b = 0) {
    uint32_t h = seed;
    const uint32_t parts[] = {what, a, b};
    for (uint32_t p : parts) {
        h += 0x9E3779B9u + p;
        h = (h ^ (h >> 16)) * 0x85EBCA6Bu;
        h = (h ^ (h >> 13)) * 0xC2B2AE35u;
        h ^= h >> 16;
    }
    return h;
}

// Distance between two stars in hundredths of a light year (square root by whole-number steps).
inline int32_t distance(int a, int b) {
    const int32_t dx = kStars[a].x - kStars[b].x, dy = kStars[a].y - kStars[b].y,
                  dz = kStars[a].z - kStars[b].z;
    const uint32_t sq = (uint32_t)(dx * dx + dy * dy + dz * dz);
    uint32_t root = 0;
    for (uint32_t bit = 1u << 15; bit; bit >>= 1)
        if ((uint64_t)(root + bit) * (root + bit) <= sq) root += bit;
    return (int32_t)root;
}

inline int fuelFor(int a, int b, const Rules& r) { return (distance(a, b) * r.fuelPerLy + 99) / 100; }
inline int ticksFor(int a, int b, const Rules& r) {
    const int perTick = r.lyPerTick * 100;
    return (distance(a, b) + perTick - 1) / perTick;
}

struct System {
    uint8_t ore;       // ore left
    uint8_t hazard;    // percent per TICK
    bool anomaly, alien;
    bool visited;
};

// What one run produced. Step b turns these into a fitness score.
struct Outcome {
    int ticksAlive = 0;
    int starsVisited = 1;    // different stars, the start included
    int replicas = 0;
    int oreMined = 0;
    int32_t distance = 0;    // flown, in hundredths of a light year
    int blocked = 0;         // choices that were not possible (no fuel or ore), so it explored instead
    bool alive = true;
};

class Sim {
public:
    explicit Sim(uint32_t seed, const Rules& rules = Rules()) : rules_(rules), seed_(seed), at_(rules.startStar) {
        for (int s = 0; s < kNumStars; s++) {
            System& sys = systems_[s];
            sys.ore = (uint8_t)(mix(seed, kOreDice, s) % (uint32_t)(rules.maxStarOre + 1));
            sys.hazard = s == 0 ? 0 : (uint8_t)(mix(seed, kHazardDice, s) % (uint32_t)(rules.maxHazard + 1));
            sys.anomaly = s != 0 && (int)(mix(seed, kAnomalyDice, s) % 100) < rules.anomalyPercent;
            sys.alien = s != 0 && (int)(mix(seed, kAlienDice, s) % 100) < rules.alienPercent;
            sys.visited = false;
        }
        systems_[at_].visited = true;
        for (int i = 0; i < kNumTraits; i++) traits_[i] = (int8_t)(mix(seed, kTraitDice, i) % 128);
    }

    bool done() const { return !out_.alive || tick_ >= rules_.ticks; }
    // True when the probe is free to choose; false while it is flying or building a copy.
    bool deciding() const { return !done() && busy_ == 0; }

    void inputs(int8_t in[kNumInputs]) const {
        for (int i = 0; i < kNumInputs; i++) in[i] = 0;
        for (int i = 0; i < kNumTraits; i++) in[i] = traits_[i];
        if (to_ < 0) {
            in[kAnomaly] = systems_[at_].anomaly ? kInputOn : 0;
            in[kAlien] = systems_[at_].alien ? kInputOn : 0;
        }
    }

    // One TICK. `choice` only counts when deciding() is true.
    void step(Action choice) {
        if (done()) return;
        if (busy_ == 0) start(choice);
        else if (to_ < 0) hazardRoll();   // building a copy at a star
        if (busy_ > 0 && --busy_ == 0) finish();
        tick_++;
        if (out_.alive) out_.ticksAlive = tick_;
    }

    int tick() const { return tick_; }
    int at() const { return to_ < 0 ? at_ : -1; }   // star index, -1 while travelling
    int from() const { return at_; }
    int to() const { return to_; }                  // -1 when not travelling
    int fuel() const { return fuel_; }
    int hull() const { return hull_; }
    int ore() const { return ore_; }
    const System& system(int s) const { return systems_[s]; }
    const Outcome& outcome() const { return out_; }

    // The star a "travel" choice heads for next: the first hop on the shortest way to the nearest
    // star not visited yet, using only hops a full tank can make (Dijkstra's shortest-path method).
    // With every star visited, the closest neighbour. -1 if no star is within a full tank.
    int nextHop() const {
        int32_t best[kNumStars];
        int first[kNumStars];
        bool used[kNumStars] = {};
        for (int s = 0; s < kNumStars; s++) { best[s] = INT32_MAX; first[s] = -1; }
        best[at_] = 0;
        int nearest = -1;
        for (;;) {
            int u = -1;
            for (int s = 0; s < kNumStars; s++)
                if (!used[s] && best[s] != INT32_MAX && (u < 0 || best[s] < best[u])) u = s;
            if (u < 0) return nearest;   // nothing unvisited is left to reach
            if (!systems_[u].visited) return first[u];
            if (u != at_ && nearest < 0) nearest = first[u];
            used[u] = true;
            for (int v = 0; v < kNumStars; v++) {
                if (used[v] || fuelFor(u, v, rules_) > kFullTank) continue;
                const int32_t d = best[u] + distance(u, v);
                if (d < best[v]) { best[v] = d; first[v] = u == at_ ? v : first[u]; }
            }
        }
    }

private:
    enum Dice : uint32_t { kOreDice = 1, kHazardDice, kAnomalyDice, kAlienDice, kTraitDice, kHitDice, kDamageDice };
    enum class Job : uint8_t { kNone, kFly, kBuild };

    void start(Action choice) {
        if (choice == Action::kTravel) {
            const int hop = nextHop();
            if (hop >= 0 && fuelFor(at_, hop, rules_) <= fuel_) {
                fuel_ -= fuelFor(at_, hop, rules_);
                to_ = hop;
                job_ = Job::kFly;
                busy_ = ticksFor(at_, hop, rules_);
                if (busy_ < 1) busy_ = 1;
                return;
            }
            out_.blocked++;
        } else if (choice == Action::kReplicate) {
            if (ore_ >= rules_.replicaOre) {
                ore_ -= rules_.replicaOre;
                job_ = Job::kBuild;
                busy_ = rules_.replicaTicks;
                hazardRoll();
                return;
            }
            out_.blocked++;
        }
        explore();
    }

    void explore() {
        System& sys = systems_[at_];
        int mined = sys.ore < rules_.mineRate ? sys.ore : rules_.mineRate;
        if (mined > kMaxOre - ore_) mined = kMaxOre - ore_;
        sys.ore = (uint8_t)(sys.ore - mined);
        ore_ += mined;
        out_.oreMined += mined;
        fuel_ = fuel_ + rules_.refuel > kFullTank ? kFullTank : fuel_ + rules_.refuel;
        hazardRoll();
    }

    // A hit takes 10 to 30 off the hull; at 0 the probe is lost. Flying between stars is safe.
    void hazardRoll() {
        if ((int)(mix(seed_, kHitDice, at_, tick_) % 100) >= systems_[at_].hazard) return;
        hull_ -= 10 + (int)(mix(seed_, kDamageDice, at_, tick_) % 21);
        if (hull_ <= 0) {
            hull_ = 0;
            out_.alive = false;
        }
    }

    void finish() {
        if (!out_.alive) return;
        if (job_ == Job::kFly) {
            out_.distance += distance(at_, to_);
            at_ = to_;
            to_ = -1;
            if (!systems_[at_].visited) {
                systems_[at_].visited = true;
                out_.starsVisited++;
            }
        } else if (job_ == Job::kBuild) {
            out_.replicas++;
        }
        job_ = Job::kNone;
    }

    // Names ending in _ are this class's private variables.
    Rules rules_;
    uint32_t seed_;
    System systems_[kNumStars];
    int8_t traits_[kNumTraits];
    int at_;             // current star, or the one being left while flying
    int to_ = -1;        // destination while flying
    int busy_ = 0;       // TICKs left on the current flight or copy
    Job job_ = Job::kNone;
    int tick_ = 0;
    int fuel_ = kFullTank, hull_ = kFullHull, ore_ = 0;
    Outcome out_;
};

// A policy looks at the inputs and picks an action; `ctx` (context) is whatever data it needs.
using Policy = Action (*)(const int8_t* in, void* ctx);

// Plays one whole scenario.
inline Outcome run(uint32_t seed, Policy policy, void* ctx, const Rules& rules = Rules()) {
    Sim sim(seed, rules);
    int8_t in[kNumInputs];
    while (!sim.done()) {
        Action choice = Action::kExplore;
        if (sim.deciding()) {
            sim.inputs(in);
            choice = policy(in, ctx);
        }
        sim.step(choice);
    }
    return sim.outcome();
}

}  // namespace bobsim

#pragma once
// BobSim (Bob simulator): one probe living among the real nearby stars. No Arduino code, so the same
// file runs in PC tests and later on a SuperMini. Whole numbers only, so both give identical results.
//
// Time moves in TICKs (the fleet's clock step). Each TICK the probe's policy (the thing that decides:
// later the 9-6-3 neural network) sees 9 inputs and picks explore, travel or replicate. Code, not the
// policy, works out how: which star to fly to (scored from the probe's inputs, see appeal()), how much
// to mine.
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
    kOre,       // ore (building material) in the hold: 0 empty, 127 full
    kMood,      // how the probe feels: -127 miserable, 0 neutral, 127 elated
    kNumInputs
};
// The first five inputs are personality. Ambition, ego, curiosity and brotherhood are fixed at birth
// (drawn from the seed). Fear changes: hits and encounters raise it, and it fades. Each probe also has
// a fixed fear tolerance, not an input, that sets how fast fear rises.
constexpr int kNumTraits = 5;
constexpr int8_t kInputOn = 127;   // inputs run from 0 to 127 (mood: -127 to 127)

// The numbers that shape the world. First guesses, to tune when the network starts training (step b).
struct Rules {
    int ticks = 240;          // length of one run (10 days at one TICK an hour)
    int startStar = 0;        // index in kStars; 0 = Sol
    int lyPerTick = 1;        // speed: light years flown per TICK
    int mineRate = 10;        // most ore mined in one TICK of exploring
    int maxStarOre = 100;     // a star holds 0..this much ore
    int replicaOre = 60;      // ore one copy costs
    int replicaTicks = 6;     // TICKs one copy takes to build
    int maxHazard = 5;        // a star's chance of a hit per TICK, 0..this many percent (Sol: 0)
    int anomalyPercent = 15;  // share of stars with an anomaly
    int alienPercent = 10;    // share of stars with an encounter
    // What moves mood (-100..100) and fear (0..127). Both also lose 1/16 of their value every TICK.
    int moodNewStar = 20;     // arriving at a star not visited before
    int moodCopy = 40;        // a copy finished
    int moodMined = 2;        // a TICK that mined ore
    int moodHit = -30;        // a hazard hit
    int fearHit = 40;         // a hazard hit, before tolerance
    int fearAlien = 20;       // arriving at an encounter, before tolerance
    int repairPerTick = 0;    // hull the repair bots mend each TICK (0 in training, on in a live flight)
};
constexpr int kFullHull = 100, kMaxOre = 100;   // probes need no fuel

// How strongly things pull a probe towards a star, in points (see Sim::appeal). First guesses.
// They are constants, not Rules, because Rules is part of what a probe saves to flash.
constexpr int kNewStarPull = 40;     // a star not visited yet
constexpr int kCuriousPull = 60;     // extra for a new star at full curiosity
constexpr int kCostPerLy = 8;        // every light year of flight counts against a star
constexpr int kListPotential = 65;   // this potential or more puts a star on the survey list
constexpr int kListPull = 40;        // extra for a new star on the survey list
constexpr int kRetreatFear = 32;     // above this fear, a probe also considers going back
constexpr int kRetreatMood = -16;    // below this mood, the same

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
    int blocked = 0;         // copies chosen without enough ore, so it explored instead
    bool alive = true;
    int8_t ambition = 0, curiosity = 0;   // the probe's own, so a score can depend on them
};

class Sim {
public:
    explicit Sim(uint32_t seed, const Rules& rules = Rules()) : rules_(rules), seed_(seed), at_(rules.startStar) {
        for (int s = 0; s < kNumStars; s++) {
            System& sys = systems_[s];
            // Half from the star's potential, half luck.
            sys.ore = (uint8_t)((kStars[s].potential * rules.maxStarOre / 100 +
                                 mix(seed, kOreDice, s) % (uint32_t)(rules.maxStarOre + 1)) / 2);
            sys.hazard = s == 0 ? 0 : (uint8_t)(mix(seed, kHazardDice, s) % (uint32_t)(rules.maxHazard + 1));
            sys.anomaly = s != 0 && (int)(mix(seed, kAnomalyDice, s) % 100) < rules.anomalyPercent;
            sys.alien = s != 0 && (int)(mix(seed, kAlienDice, s) % 100) < rules.alienPercent;
            sys.visited = false;
        }
        systems_[at_].visited = true;
        drawTraits(seed);
    }

    bool done() const { return !out_.alive || tick_ >= rules_.ticks; }
    // True when the probe is free to choose; false while it is flying or building a copy.
    bool deciding() const { return !done() && busy_ == 0; }

    void inputs(int8_t in[kNumInputs]) const {
        for (int i = 0; i < kNumInputs; i++) in[i] = 0;
        for (int i = 0; i < kNumTraits; i++) in[i] = traits_[i];
        in[kFear] = (int8_t)fear_;
        in[kOre] = (int8_t)(ore_ * kInputOn / kMaxOre);
        in[kMood] = (int8_t)(mood_ * kInputOn / 100);
        if (to_ < 0) {
            in[kAnomaly] = anomalyAt(at_) ? kInputOn : 0;
            in[kAlien] = alienAt(at_) ? kInputOn : 0;
        }
    }

    // One TICK. `choice` only counts when deciding() is true.
    void step(Action choice) {
        if (done()) return;
        mood_ = fade(mood_);
        fear_ = fade(fear_);
        if (busy_ == 0) start(choice);
        else if (to_ < 0) hazardRoll();   // building a copy at a star
        if (busy_ > 0 && --busy_ == 0) finish();
        tick_++;
        if (out_.alive) {
            out_.ticksAlive = tick_;
            hull_ += rules_.repairPerTick;
            if (hull_ > kFullHull) hull_ = kFullHull;
        }
    }

    // Gives this probe its own birth traits. Without it they come from the world's seed, which
    // would make every probe in one world alike.
    void setPersonality(uint32_t probeSeed) {
        drawTraits(probeSeed);
    }

    // A passing event sent by the gateway (the world), on top of what the star always has. star -1
    // means none. An encounter appearing where the probe is frightens it, like arriving at one.
    void setEvent(int star, bool anomaly, bool alien) {
        const bool alienBefore = to_ < 0 && alienAt(at_);
        eventStar_ = star;
        eventAnomaly_ = anomaly;
        eventAlien_ = alien;
        if (to_ < 0 && !alienBefore && alienAt(at_)) frighten(rules_.fearAlien);
    }
    bool anomalyAt(int s) const { return systems_[s].anomaly || (s == eventStar_ && eventAnomaly_); }
    bool alienAt(int s) const { return systems_[s].alien || (s == eventStar_ && eventAlien_); }
    int8_t trait(int i) const { return traits_[i]; }
    bool building() const { return job_ == Job::kBuild; }

    int tick() const { return tick_; }
    int at() const { return to_ < 0 ? at_ : -1; }   // star index, -1 while travelling
    int from() const { return at_; }
    int to() const { return to_; }                  // -1 when not travelling
    int hull() const { return hull_; }
    int ore() const { return ore_; }
    int mood() const { return mood_; }
    int fear() const { return fear_; }
    int fearTolerance() const { return fearTolerance_; }
    const System& system(int s) const { return systems_[s]; }
    const Outcome& outcome() const { return out_; }

    // What a probe expects to find at star s: the ore left if it has been there, else its potential as
    // seen from Earth (a rough guide: the world's luck decides what is really there).
    int surveyOre(int s) const { return systems_[s].visited ? systems_[s].ore : kStars[s].potential; }

    // How much this probe wants to fly to star s from here, now. Higher is better. A new star on the
    // survey list (high potential) gets a head start, so the closest of those usually wins. The inputs decide:
    //   curiosity    new stars, and whatever the gateway reports there
    //   ambition     rich stars, and more so with an empty hold (every probe wants some ore)
    //   ego          far from Sol, the frontier
    //   brotherhood  close to Sol, where the family is
    //   fear         stars it knows are safe, away from encounters
    //   mood         high: ventures farther; low: back to familiar places
    int appeal(int s) const {
        const System& sys = systems_[s];
        const int ambition = traits_[kAmbition], ego = traits_[kEgo], curiosity = traits_[kCuriosity],
                  brotherhood = traits_[kBrotherhood];
        const int32_t hop = distance(at_, s);
        const bool event = s == eventStar_ && (eventAnomaly_ || eventAlien_);
        int pull = -(int)(hop * kCostPerLy / 100);
        if (!sys.visited) pull += kNewStarPull + curiosity * kCuriousPull / kInputOn;
        if (!sys.visited && kStars[s].potential >= kListPotential) pull += kListPull;
        pull += surveyOre(s) * (ambition + (kMaxOre - ore_) * kInputOn / kMaxOre) / 256;
        pull += (ego - brotherhood) * (int)(distance(0, s) / 100) / 64;
        if (sys.visited && rules_.maxHazard > 0) pull += fear_ * (rules_.maxHazard - sys.hazard) / rules_.maxHazard;
        // An encounter is only known where the probe has been, or where the gateway reports one now.
        if ((sys.visited && sys.alien) || (event && eventAlien_)) pull -= fear_;
        pull += mood_ * (int)(hop / 100) / 64;
        if (mood_ < 0 && sys.visited) pull += -mood_ / 2;
        if (event) pull += curiosity / 2;
        return pull;
    }

    // The star a "travel" choice heads for: the one with the most appeal. Only new stars count, unless
    // the probe is frightened or low (it may go back), the gateway reports something at an old one, or
    // there is no new star left. Equal appeal goes to the nearer star.
    int nextStar() const {
        const bool retreat = fear_ > kRetreatFear || mood_ < kRetreatMood;
        bool anyNew = false;
        for (int s = 0; s < kNumStars; s++)
            if (s != at_ && !systems_[s].visited) anyNew = true;
        int best = -1, bestAppeal = 0;
        for (int s = 0; s < kNumStars; s++) {
            if (s == at_) continue;
            const bool event = s == eventStar_ && (eventAnomaly_ || eventAlien_);
            if (systems_[s].visited && anyNew && !retreat && !event) continue;
            const int pull = appeal(s);
            if (best < 0 || pull > bestAppeal || (pull == bestAppeal && distance(at_, s) < distance(at_, best))) {
                best = s;
                bestAppeal = pull;
            }
        }
        return best;
    }

private:
    enum Dice : uint32_t { kOreDice = 1, kHazardDice, kAnomalyDice, kAlienDice, kTraitDice, kHitDice, kDamageDice, kToleranceDice };
    enum class Job : uint8_t { kNone, kFly, kBuild };

    void drawTraits(uint32_t seed) {
        for (int i = 0; i < kNumTraits; i++) traits_[i] = (int8_t)(mix(seed, kTraitDice, i) % 128);
        traits_[kFear] = 0;   // a new probe has had nothing to fear yet
        fearTolerance_ = (int)(mix(seed, kToleranceDice, 0) % 128);
        out_.ambition = traits_[kAmbition];
        out_.curiosity = traits_[kCuriosity];
    }

    void start(Action choice) {
        if (choice == Action::kTravel) {
            to_ = nextStar();
            job_ = Job::kFly;
            busy_ = ticksFor(at_, to_, rules_);
            if (busy_ < 1) busy_ = 1;
            return;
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
        if (mined > 0) feel(rules_.moodMined);
        hazardRoll();
    }

    // A hit takes 10 to 30 off the hull; at 0 the probe is lost. Flying between stars is safe.
    void hazardRoll() {
        if ((int)(mix(seed_, kHitDice, at_, tick_) % 100) >= systems_[at_].hazard) return;
        hull_ -= 10 + (int)(mix(seed_, kDamageDice, at_, tick_) % 21);
        feel(rules_.moodHit);
        frighten(rules_.fearHit);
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
                feel(rules_.moodNewStar);
            }
            if (alienAt(at_)) frighten(rules_.fearAlien);
        } else if (job_ == Job::kBuild) {
            out_.replicas++;
            feel(rules_.moodCopy);
        }
        job_ = Job::kNone;
    }

    // Moves a value 1/16 of the way back to 0, at least 1.
    static int fade(int v) {
        const int step = v / 16 != 0 ? v / 16 : (v > 0) - (v < 0);
        return v - step;
    }
    void feel(int change) {
        mood_ += change;
        if (mood_ > 100) mood_ = 100;
        if (mood_ < -100) mood_ = -100;
    }
    // Tolerance 0 takes one and a half times the base amount, 127 about half.
    void frighten(int base) {
        fear_ += base * (192 - fearTolerance_) / 128;
        if (fear_ > kInputOn) fear_ = kInputOn;
    }

    // Names ending in _ are this class's private variables.
    Rules rules_;
    uint32_t seed_;
    System systems_[kNumStars];
    int8_t traits_[kNumTraits];   // the kFear slot is unused: fear_ holds the changing value
    int fear_ = 0, mood_ = 0, fearTolerance_ = 0;
    int at_;             // current star, or the one being left while flying
    int to_ = -1;        // destination while flying
    int busy_ = 0;       // TICKs left on the current flight or copy
    Job job_ = Job::kNone;
    int tick_ = 0;
    int hull_ = kFullHull, ore_ = 0;
    Outcome out_;
    int eventStar_ = -1;   // where the gateway's current event is, -1 = none
    bool eventAnomaly_ = false, eventAlien_ = false;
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

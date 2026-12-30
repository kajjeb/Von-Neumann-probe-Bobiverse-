#pragma once
// A probe's live flight: the simulator, moved one step for each TICK the gateway sends. The
// gateway's world seed builds the stars; the probe's own seed gives its birth traits. No Arduino code.
#include <stdint.h>
#include <type_traits>

#include "BobMessages.h"
#include "BobSim.h"

namespace boblink {

// A probe that was out of range catches up at most this many TICKs (10 days at one an hour).
constexpr uint32_t kMaxCatchUp = 240;

// The live world's rules: no end of run, and the repair bots from Bob1's starting kit mend the
// hull, so a long flight does not end just because hits add up.
inline bobsim::Rules liveRules() {
    bobsim::Rules r;
    r.ticks = INT32_MAX;
    r.repairPerTick = 1;
    return r;
}

struct Life {   // plain data, saved to flash as it is
    uint32_t worldSeed = 0;   // 0 = not born yet
    uint32_t lastTick = 0;
    uint8_t choice = kNoChoice;
    ProbeId id = {0, 0};      // given by BobNet
    bobsim::Sim sim{0, liveRules()};

    bool born() const { return worldSeed != 0; }

    // Lives up to the gateway's TICK. policy decides, as in the simulator. Returns the TICKs lived.
    uint32_t advance(const Tick& t, uint32_t probeSeed, bobsim::Policy policy, void* ctx) {
        if (t.worldSeed != worldSeed) id = ProbeId{0, 0};   // IDs belong to one world
        if (t.reply && t.id.num != 0) id = t.id;
        if (t.worldSeed != worldSeed) {   // first TICK ever, or the gateway made a new world
            worldSeed = t.worldSeed;
            lastTick = t.tick;
            choice = kNoChoice;
            sim = bobsim::Sim(worldSeed, liveRules());
            sim.setPersonality(probeSeed);
            setEvent(t);
            return 0;
        }
        if (t.tick <= lastTick) {
            if (t.tick < lastTick) lastTick = t.tick;   // the gateway lost its count: follow it
            return 0;
        }
        uint32_t steps = t.tick - lastTick;
        if (steps > kMaxCatchUp) steps = kMaxCatchUp;
        lastTick = t.tick;
        for (uint32_t i = 0; i < steps; i++) {
            // Events of missed TICKs are unknown, so only the newest TICK has one.
            if (i + 1 == steps) setEvent(t);
            else sim.setEvent(-1, false, false);
            bobsim::Action a = bobsim::Action::kExplore;
            if (sim.deciding()) {
                int8_t in[bobsim::kNumInputs];
                sim.inputs(in);
                a = policy(in, ctx);
                choice = (uint8_t)a;
            }
            sim.step(a);
        }
        return steps;
    }

    void fill(Report& r) const {
        r.lastTick = born() ? lastTick : 0;
        r.at = (int8_t)sim.at();
        r.from = (int8_t)sim.from();
        r.to = (int8_t)sim.to();
        r.choice = choice;
        r.hull = (uint8_t)sim.hull();
        r.ore = (uint8_t)sim.ore();
        r.mood = (int8_t)sim.mood();
        r.fear = (int8_t)sim.fear();
        r.copies = (uint16_t)sim.outcome().replicas;
        r.stars = (uint8_t)sim.outcome().starsVisited;
        r.alive = sim.outcome().alive;
        r.traits[0] = (uint8_t)sim.trait(bobsim::kAmbition);
        r.traits[1] = (uint8_t)sim.trait(bobsim::kEgo);
        r.traits[2] = (uint8_t)sim.trait(bobsim::kCuriosity);
        r.traits[3] = (uint8_t)sim.trait(bobsim::kBrotherhood);
    }

private:
    void setEvent(const Tick& t) {
        const bool on = t.eventStar >= 0 && t.eventStar < bobsim::kNumStars && t.eventLeft > 0;
        sim.setEvent(on ? t.eventStar : -1, on && t.event == (uint8_t)Event::Anomaly,
                     on && t.event == (uint8_t)Event::Alien);
    }
};
static_assert(std::is_trivially_copyable<Life>::value, "Life is saved byte for byte");

}  // namespace boblink

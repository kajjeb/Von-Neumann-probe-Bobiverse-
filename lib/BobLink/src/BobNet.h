#pragma once
// BobNet, the gateway: keeps the world's clock and seed, starts passing events, and keeps a list of
// the probes it has heard from. No Arduino code; time comes in as milliseconds.
#include <stdint.h>

#include "BobMessages.h"
#include "BobSim.h"

namespace boblink {

struct Born {   // who got which ID
    uint8_t mac[6];
    ProbeId id;
};

struct World {   // plain data, saved to flash as it is
    uint32_t seed = 1;
    uint32_t tick = 0;
    uint32_t intervalS = 3600;   // one TICK an hour
    uint8_t event = 0;           // Event
    int8_t eventStar = -1;
    uint8_t eventLeft = 0;
    uint8_t bornCount = 0;
    Born born[kMaxProbes] = {};   // in the order they got their IDs, never removed

    // The ID of the board whose address ends in these two bytes, or num = 0.
    ProbeId idOf(const uint8_t* lastTwo) const {
        for (int i = 0; i < bornCount; i++)
            if (memcmp(born[i].mac + 4, lastTwo, 2) == 0) return born[i].id;
        return ProbeId{0, 0};
    }
};

struct Probe {
    Mac mac;
    Report last;
    ProbeId id;
    uint32_t heardMs;
};

class BobNet {
public:
    static constexpr uint8_t kRepeats = 3;        // each TICK is broadcast this many times
    static constexpr uint32_t kRepeatMs = 1000;
    static constexpr uint32_t kFirstTickMs = 30000;   // a brand new world starts this soon after boot
    static constexpr int kEventPercent = 20;      // chance per quiet TICK that an event starts
    static constexpr uint8_t kEventTicks = 6;     // how long one lasts

    explicit BobNet(Radio& radio) : radio_(radio) {}

    void begin(const World& w, uint32_t nowMs) {
        world_ = w;
        nextTickMs_ = nowMs + (w.tick == 0 ? kFirstTickMs : w.intervalS * 1000u);
    }
    const World& world() const { return world_; }
    int probes() const { return count_; }
    const Probe& probe(int i) const { return probes_[i]; }
    uint32_t msToNextTick(uint32_t nowMs) const { return (int32_t)(nextTickMs_ - nowMs) > 0 ? nextTickMs_ - nowMs : 0; }

    void newWorld(uint32_t seed, uint32_t nowMs) {
        World w;
        w.seed = seed;
        w.intervalS = world_.intervalS;
        begin(w, nowMs);
        repeatsLeft_ = 0;
    }
    void setInterval(uint32_t s, uint32_t nowMs) {
        world_.intervalS = s;
        nextTickMs_ = nowMs + s * 1000u;
    }
    // The next TICK now (it starts a new interval).
    void tickNow(uint32_t nowMs) { nextTickMs_ = nowMs; }

    // Starts an event at a star; probes hear of it with the next TICK.
    void startEvent(Event e, int star) {
        world_.event = (uint8_t)e;
        world_.eventStar = (int8_t)star;
        world_.eventLeft = kEventTicks + 1;   // the next TICK takes one off before sending
    }

    // Call often. True when a new TICK has just started (save the world then).
    bool poll(uint32_t nowMs) {
        bool ticked = false;
        if ((int32_t)(nowMs - nextTickMs_) >= 0) {
            step();
            nextTickMs_ = nowMs + world_.intervalS * 1000u;
            repeatsLeft_ = kRepeats;
            nextRepeatMs_ = nowMs;
            ticked = true;
        }
        if (repeatsLeft_ > 0 && (int32_t)(nowMs - nextRepeatMs_) >= 0) {
            repeatsLeft_--;
            nextRepeatMs_ = nowMs + kRepeatMs;
            sendTick(Mac::broadcast(), false, 0, 0);
        }
        return ticked;
    }

    // A received packet. Returns the probe's place in the list if it was a report, else -1.
    // *joined is set when this probe is new, *named when it just got its ID (save the world then).
    int onReceive(const Mac& from, const uint8_t* buf, size_t len, uint32_t nowMs, bool* joined,
                  bool* named = nullptr) {
        Report r;
        if (joined) *joined = false;
        if (named) *named = false;
        if (!decode(buf, len, Type::Report, r)) return -1;
        int i = 0;
        while (i < count_ && probes_[i].mac != from) i++;
        if (i == count_) {
            if (count_ == kMaxProbes) return -1;
            probes_[count_++].mac = from;
            radio_.addPeer(from);
            if (joined) *joined = true;
        }
        probes_[i].id = idFor(from, named);
        probes_[i].last = r;
        probes_[i].heardMs = nowMs;
        sendTick(from, true, r.h.seq, (uint8_t)i, probes_[i].id);
        return i;
    }

private:
    // The probe's ID in this world, given now if it has none. Every probe joining by radio was born
    // at Sol, where the flight starts; copies born elsewhere come with step d.
    ProbeId idFor(const Mac& mac, bool* named) {
        constexpr uint8_t kSol = 0;
        uint16_t bornThere = 0;
        for (int i = 0; i < world_.bornCount; i++) {
            if (memcmp(world_.born[i].mac, mac.b, 6) == 0) return world_.born[i].id;
            if (world_.born[i].id.star == kSol) bornThere++;
        }
        if (world_.bornCount == kMaxProbes) return ProbeId{0, 0};
        Born& b = world_.born[world_.bornCount++];
        memcpy(b.mac, mac.b, 6);
        b.id = ProbeId{kSol, (uint16_t)(bornThere + 1)};
        if (named) *named = true;
        return b.id;
    }

    void step() {
        world_.tick++;
        if (world_.eventLeft > 0) world_.eventLeft--;
        if (world_.eventLeft == 0) {
            world_.event = (uint8_t)Event::None;
            world_.eventStar = -1;
            if ((int)(bobsim::mix(world_.seed, kEventDice, world_.tick) % 100) < kEventPercent) {
                world_.event = (uint8_t)(1 + bobsim::mix(world_.seed, kKindDice, world_.tick) % 2);
                // Any star but Sol, the quiet one.
                world_.eventStar = (int8_t)(1 + bobsim::mix(world_.seed, kStarDice, world_.tick) % (bobsim::kNumStars - 1));
                world_.eventLeft = kEventTicks;
            }
        }
    }

    void sendTick(const Mac& to, bool reply, uint16_t ack, uint8_t slot, ProbeId id = ProbeId{0, 0}) {
        Tick t = {};
        stamp(t, Type::Tick, 0);
        t.reply = reply;
        t.ack = ack;
        t.slot = slot;
        t.tick = world_.tick;
        t.worldSeed = world_.seed;
        t.intervalS = world_.intervalS;
        t.event = world_.event;
        t.eventStar = world_.eventStar;
        t.eventLeft = world_.eventLeft;
        t.id = id;
        radio_.send(to, reinterpret_cast<const uint8_t*>(&t), sizeof t);
    }

    enum Dice : uint32_t { kEventDice = 101, kKindDice, kStarDice };

    Radio& radio_;
    World world_;
    Probe probes_[kMaxProbes] = {};
    int count_ = 0;
    uint32_t nextTickMs_ = 0, nextRepeatMs_ = 0;
    uint8_t repeatsLeft_ = 0;
};

}  // namespace boblink

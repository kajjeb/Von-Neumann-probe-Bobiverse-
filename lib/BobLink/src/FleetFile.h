#pragma once
// What BobNet remembers for the website, and the fleet file built from it (doc/data-format.md).
// Chronicle = the gateway's record of where each probe has been and what happened. It is plain data,
// saved to flash as it is. No Arduino code, so the PC tests run it too.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include <string>

#include "BobNet.h"
#include "DailyNews.h"
#include "Words.h"

namespace boblink {

constexpr int kTrailLen = 24;    // stars kept per probe for the flight trail
constexpr int kEntries = 40;     // journal entries kept, newest last

enum class Kind : uint8_t { Born = 0, Departure, Arrival, Copy, Anomaly, Alien, Lost };

struct Entry {
    uint32_t time;     // UTC seconds since 1970, 0 = the gateway had no clock yet
    uint8_t kind;      // Kind in the low 4 bits, Tone above (kept in one byte so saved logs still load)
    int8_t star;       // index in bobsim::kStars
    char name[8];      // the probe, empty for a world event
    uint8_t mac[2];    // last two bytes of its address
};

inline Kind kindOf(const Entry& e) { return (Kind)(e.kind & 0x0F); }
inline int toneIn(const Entry& e) { return (e.kind >> 4) % 3; }

static_assert(bobsim::kNumStars <= 64, "Track::visited has one bit per star");

struct Track {   // one probe's history
    uint8_t mac[2];
    uint64_t visited;            // bit n set = has been at star n
    uint8_t trail[kTrailLen];    // stars in the order reached
    uint8_t trailLen;
    int8_t to;                   // where it is flying to, -1 = not flying
    uint32_t departTick;         // TICK the flight started
    uint16_t copies;
    uint8_t alive;
};

struct Chronicle {
    uint32_t worldSeed = 0;
    Track tracks[kMaxProbes] = {};
    Entry entries[kEntries] = {};
    uint8_t trackCount = 0, entryCount = 0;

    // A new world has no history.
    void startWorld(uint32_t seed) {
        if (seed == worldSeed) return;
        *this = Chronicle();
        worldSeed = seed;
    }

    const Track* find(const Mac& mac) const {
        for (int i = 0; i < trackCount; i++)
            if (tracks[i].mac[0] == mac.b[4] && tracks[i].mac[1] == mac.b[5]) return &tracks[i];
        return nullptr;
    }

    void add(Kind kind, int star, const char* name, const uint8_t* mac, uint32_t time, Tone tone = Tone::Steady) {
        if (entryCount == kEntries) {
            memmove(entries, entries + 1, sizeof(Entry) * (kEntries - 1));
            entryCount--;
        }
        Entry& e = entries[entryCount++];
        e = Entry();
        e.time = time;
        e.kind = (uint8_t)((uint8_t)kind | ((uint8_t)tone << 4));
        e.star = (int8_t)star;
        if (name) memcpy(e.name, name, sizeof e.name);
        if (mac) memcpy(e.mac, mac, 2);
    }

    // True when this report shows a Bob just born: a probe BobNet has no history of that is still
    // fresh at Sol, or a known probe that has finished a copy. Ask before note(), which records it.
    bool isBirth(const Mac& mac, const Report& r) const {
        const Track* t = find(mac);
        if (t) return r.copies > t->copies;
        return trackCount < kMaxProbes && r.at == 0 && r.copies == 0 && r.stars <= 1;
    }

    // A probe's report. True when something worth saving happened.
    bool note(const Mac& mac, const Report& r, uint32_t time) {
        if (r.lastTick == 0 && r.at != 0) return false;   // nothing lived yet
        const uint8_t* id = mac.b + 4;
        bool changed = false;
        const Tone tone = toneOf(r.mood);
        const bool fresh = isBirth(mac, r);
        Track* t = const_cast<Track*>(find(mac));
        if (!t) {
            if (trackCount == kMaxProbes) return false;
            t = &tracks[trackCount++];
            *t = Track();
            memcpy(t->mac, id, 2);
            t->to = -1;
            t->alive = 1;
            t->copies = r.copies;
            t->visited = 1;   // every probe starts at Sol
            t->trail[t->trailLen++] = 0;
            if (fresh) add(Kind::Born, 0, r.name, id, time, tone);
            changed = true;
        }
        if (r.at >= 0 && r.at < bobsim::kNumStars) {
            t->to = -1;
            if (t->trail[t->trailLen - 1] != r.at) {
                reach(*t, r.at);
                add(Kind::Arrival, r.at, r.name, id, time, tone);
                changed = true;
            }
        } else if (r.to >= 0 && r.to < bobsim::kNumStars && r.from >= 0 && r.from < bobsim::kNumStars && r.to != t->to) {
            if (t->trail[t->trailLen - 1] != r.from) reach(*t, r.from);   // an arrival we missed
            t->to = r.to;
            t->departTick = r.lastTick;
            add(Kind::Departure, r.to, r.name, id, time, tone);
            changed = true;
        }
        if (r.copies > t->copies) {
            add(Kind::Copy, r.at >= 0 ? r.at : r.from, r.name, id, time, tone);
            changed = true;
        }
        t->copies = r.copies;
        if (t->alive && !r.alive) {
            add(Kind::Lost, r.from, r.name, id, time);
            changed = true;
        }
        t->alive = r.alive;
        return changed;
    }

    // Call after each new TICK: records an event that has just started.
    bool noteWorld(const World& w, uint32_t time) {
        if (w.eventStar < 0 || w.eventLeft != BobNet::kEventTicks) return false;
        add(w.event == (uint8_t)Event::Alien ? Kind::Alien : Kind::Anomaly, w.eventStar, nullptr, nullptr, time);
        return true;
    }

private:
    static void reach(Track& t, int star) {
        if (t.trailLen == kTrailLen) {
            memmove(t.trail, t.trail + 1, kTrailLen - 1);
            t.trailLen--;
        }
        t.trail[t.trailLen++] = (uint8_t)star;
        t.visited |= 1ull << star;
    }
};

// ---- The fleet file ------------------------------------------------------------------------

// A string as JSON: quoted, with the few characters that need it escaped.
inline std::string quoted(const char* s, size_t max = 64) {
    std::string out = "\"";
    for (size_t i = 0; i < max && s[i]; i++) {
        const char c = s[i];
        if (c == '"' || c == '\\') out += '\\';
        if ((unsigned char)c >= 32 && (unsigned char)c < 127) out += c;
    }
    return out + "\"";
}

inline std::string isoTime(uint32_t utc) {
    if (!utc) return "null";
    const time_t t = (time_t)utc;
    struct tm parts;
    gmtime_r(&t, &parts);
    char buf[32];
    strftime(buf, sizeof buf, "\"%Y-%m-%dT%H:%M:%SZ\"", &parts);
    return buf;
}

inline std::string star(int s) {
    return s >= 0 && s < bobsim::kNumStars ? quoted(bobsim::kStars[s].name) : std::string("null");
}

inline std::string hex4(const uint8_t* mac) {
    char buf[8];
    snprintf(buf, sizeof buf, "\"%02x%02x\"", mac[0], mac[1]);
    return buf;
}

// The probe's key in the file: its ID ("SOL-1"), or the end of its address if it has none.
inline std::string probeKey(const World& w, const uint8_t* mac) {
    char id[kIdText];
    idText(w.idOf(mac), id);
    return id[0] ? quoted(id) : hex4(mac);
}

// 0..127 as the file's 0..100.
inline int percent(int v) { return v <= 0 ? 0 : v * 100 / bobsim::kInputOn; }

inline std::string entryText(const Entry& e) {
    char name[sizeof e.name + 1] = {};
    memcpy(name, e.name, sizeof e.name);
    const std::string who = name, where = e.star >= 0 && e.star < bobsim::kNumStars ? bobsim::kStars[e.star].name : "?";
    // Which of the variants: fixed by the entry itself, so a line does not change between uploads.
    const uint32_t v = bobsim::mix(e.time, (uint32_t)(e.mac[0] << 8 | e.mac[1]), (uint32_t)(uint8_t)e.star, e.kind) % words::kLines;
    const int tone = toneIn(e);
    const char* line = nullptr;
    switch (kindOf(e)) {
        case Kind::Born: line = words::kBorn[tone][v]; break;
        case Kind::Departure: line = words::kDeparture[tone][v]; break;
        case Kind::Arrival: line = words::kArrival[tone][v]; break;
        case Kind::Copy: line = words::kCopy[tone][v]; break;
        case Kind::Anomaly: line = words::kAnomaly[v]; break;
        case Kind::Alien: line = words::kAlien[v]; break;
        case Kind::Lost: line = words::kLost[v]; break;
    }
    return line ? fill(line, who, "", where) : "";
}

inline const char* kindName(uint8_t k) {
    static const char* const names[] = {"born", "travel", "arrival", "replicate", "anomaly", "alien", "lost"};
    return k < 7 ? names[k] : "?";
}

inline std::string probeJson(const Probe& p, const Chronicle& c, const bobsim::Sim& stars, const World& w) {
    const Report& r = p.last;
    const Track* t = c.find(p.mac);
    const bool flying = r.to >= 0 && r.at < 0;
    char name[sizeof r.name + 1] = {};
    memcpy(name, r.name, sizeof r.name);
    std::string out = "{\"id\":" + probeKey(w, p.mac.b + 4) + ",\"name\":" + quoted(name) +
                      ",\"avatar\":\"captain\",\"parent\":null,\"generation\":0,\"state\":";
    out += flying ? "\"travel\"" : r.choice == 2 ? "\"replicate\"" : "\"explore\"";
    out += ",\"at\":" + (flying ? std::string("null") : star(r.at));
    out += ",\"from\":" + (flying ? star(r.from) : std::string("null"));
    out += ",\"to\":" + (flying ? star(r.to) : std::string("null"));
    out += ",\"progress\":";
    if (flying && t && r.from >= 0 && r.from < bobsim::kNumStars && r.to < bobsim::kNumStars) {
        const int ticks = bobsim::ticksFor(r.from, r.to, bobsim::Rules());
        int done = (int)(r.lastTick - t->departTick) + 1;
        if (done > ticks) done = ticks;
        char buf[16];
        snprintf(buf, sizeof buf, "%.2f", ticks > 0 ? (double)done / ticks : 0.0);
        out += buf;
    } else out += "null";
    const int here = flying ? -1 : r.at;
    const bool known = here >= 0 && here < bobsim::kNumStars;
    const bool anomaly = known && (stars.system(here).anomaly || (w.eventStar == here && w.event == (uint8_t)Event::Anomaly));
    const bool alien = known && (stars.system(here).alien || (w.eventStar == here && w.event == (uint8_t)Event::Alien));
    char buf[256];
    snprintf(buf, sizeof buf,
             ",\"mood\":%d,\"hull\":%u,\"ore\":%u,\"copies\":%u,\"traits\":{\"ambition\":%d,\"ego\":%d,\"fear\":%d,"
             "\"curiosity\":%d,\"brotherhood\":%d,\"anomaly\":%d,\"alien\":%d}",
             r.mood, r.hull, r.ore, r.copies, percent(r.traits[0]), percent(r.traits[1]), percent(r.fear),
             percent(r.traits[2]), percent(r.traits[3]), anomaly ? 100 : 0, alien ? 100 : 0);
    out += buf;
    out += ",\"visited\":" + std::to_string(r.stars) + ",\"trail\":[";
    if (t)
        for (int i = 0; i < t->trailLen; i++) out += (i ? "," : "") + star(t->trail[i]);
    return out + "]}";
}

// "2026-12-30" from 20261230.
inline std::string dateText(uint32_t date) {
    char buf[16];
    snprintf(buf, sizeof buf, "%04u-%02u-%02u", (unsigned)(date / 10000), (unsigned)(date / 100 % 100), (unsigned)(date % 100));
    return buf;
}

// The daily editions, newest first.
inline std::string editionsJson(const Newsroom& n) {
    std::string out = "[";
    for (int i = n.editionCount - 1; i >= 0; i--) {
        const Edition& e = n.editions[i];
        const Story s = storyOf(e);
        char id[kIdText];
        idText(e.id, id);
        out += "{\"date\":\"" + dateText(e.date) + "\",\"probe\":" + quoted(id) +
               ",\"tone\":\"" + toneName((Tone)e.tone) + "\",\"headline\":" + quoted(s.headline.c_str(), 120) +
               ",\"log\":" + quoted(s.log.c_str(), 600) +
               ",\"others\":" + (s.others.empty() ? std::string("null") : quoted(s.others.c_str(), 400)) +
               ",\"world\":" + (s.world.empty() ? std::string("null") : quoted(s.world.c_str(), 200)) + "}";
        if (i) out += ",";
    }
    return out + "]";
}

// The whole file. Only probes heard from since the gateway started are listed.
inline std::string fleetJson(const BobNet& net, const Chronicle& c, const char* firmware, uint32_t now,
                             const Newsroom* news = nullptr) {
    const World& w = net.world();
    const bobsim::Sim stars(w.seed);   // the same stars the probes fly among
    std::string out = "{\"format\":2,\"firmware\":" + quoted(firmware) + ",\"tick\":" + std::to_string(w.tick) +
                      ",\"intervalS\":" + std::to_string(w.intervalS) + ",\"time\":" + isoTime(now) + ",\"probes\":[";
    for (int i = 0; i < net.probes(); i++) out += (i ? "," : "") + probeJson(net.probe(i), c, stars, w);
    // Things at stars: the relay, the current event, and what probes have found where they have been.
    out += "],\"sites\":[{\"star\":\"Sol\",\"kind\":\"hub\"}";
    uint64_t visited = 0;
    for (int i = 0; i < c.trackCount; i++) visited |= c.tracks[i].visited;
    for (int s = 1; s < bobsim::kNumStars; s++) {
        const bool seen = (visited >> s) & 1;
        const bool anomaly = (seen && stars.system(s).anomaly) || (w.eventStar == s && w.event == (uint8_t)Event::Anomaly);
        const bool alien = (seen && stars.system(s).alien) || (w.eventStar == s && w.event == (uint8_t)Event::Alien);
        if (anomaly) out += ",{\"star\":" + star(s) + ",\"kind\":\"anomaly\"}";
        if (alien) out += ",{\"star\":" + star(s) + ",\"kind\":\"alien\"}";
    }
    out += "],\"journal\":[";
    for (int i = c.entryCount - 1; i >= 0; i--) {   // newest first
        const Entry& e = c.entries[i];
        out += "{\"time\":" + isoTime(e.time) + ",\"probe\":" + (e.name[0] ? probeKey(w, e.mac) : std::string("null")) +
               ",\"kind\":\"" + kindName((uint8_t)kindOf(e)) + "\",\"en\":" + quoted(entryText(e).c_str(), 160) + "}";
        if (i) out += ",";
    }
    return out + "],\"editions\":" + (news ? editionsJson(*news) : std::string("[]")) + ",\"notes\":[]}";
}

}  // namespace boblink

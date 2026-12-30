#pragma once
// "Bobiverse updates!!!": once a day BobNet writes an edition about the most active probe.
// Newsroom = what happened since the last edition, plus the past editions. Only facts are kept here;
// the sentences are built from them (Words.h) when the fleet file is written. Plain data, saved to
// flash as it is. No Arduino code, so the PC tests run it too.
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>

#include "BobNet.h"
#include "Words.h"

namespace boblink {

constexpr int kEditions = 14;   // two weeks of past editions, newest last

struct Other {   // one line about another probe
    char name[8];
    uint8_t newStars, copies, alive;
    int8_t at, to;
};

struct Edition {
    uint32_t date;       // local date as a number, e.g. 20261230
    ProbeId id;          // the probe it is about
    char name[8];
    uint8_t tone;        // Tone
    uint8_t newStars, copies, hits, hull, ore;
    int8_t newStar;      // the latest new star, -1 if none
    int8_t at, to;       // where the probe was at press time
    uint8_t alive;
    uint8_t events;      // world events since the last edition
    uint8_t eventKind;   // Event, the latest one
    int8_t eventStar;
    uint8_t otherCount;
    Other others[kMaxProbes - 1];
};

struct DayCount {   // one probe's day so far
    uint8_t mac[2];
    uint8_t startStars;   // stars visited at the last edition
    uint16_t startCopies;
    uint8_t hull;         // last heard, to notice hits
    uint8_t hits;
    int8_t newStar;
};

struct Newsroom {
    uint32_t worldSeed = 0;
    uint32_t lastDate = 0;   // date of the last regular edition
    DayCount days[kMaxProbes] = {};
    Edition editions[kEditions] = {};
    uint8_t dayCount = 0, editionCount = 0;
    uint8_t events = 0, eventKind = 0;
    int8_t eventStar = -1;

    // A new world has no past.
    void startWorld(uint32_t seed) {
        if (seed == worldSeed) return;
        *this = Newsroom();
        worldSeed = seed;
    }

    // A probe's report. True when something worth saving happened.
    bool note(const Mac& mac, const Report& r) {
        if (r.lastTick == 0) return false;   // nothing lived yet
        DayCount* d = find(mac);
        if (!d) {
            if (dayCount == kMaxProbes) return false;
            d = &days[dayCount++];
            memcpy(d->mac, mac.b + 4, 2);
            restart(*d, r);
            return true;
        }
        if (r.stars < d->startStars || r.copies < d->startCopies) {   // the probe started over
            restart(*d, r);
            return true;
        }
        bool changed = false;
        if (r.hull < d->hull && d->hits < 255) {   // only a hazard takes hull away
            d->hits++;
            changed = true;
        }
        d->hull = r.hull;
        // Arrived somewhere new. If the arrival report was missed, it is the star the probe left from.
        const int here = r.at >= 0 ? r.at : r.from;
        if (r.stars > d->startStars && here >= 0 && !seen(*d, r.stars)) {
            d->newStar = (int8_t)here;
            changed = true;
        }
        lastStars_[d - days] = r.stars;
        return changed;
    }

    void noteEvent(uint8_t kind, int star) {
        if (events < 255) events++;
        eventKind = kind;
        eventStar = (int8_t)star;
    }

    // True when the regular edition is due: from `hour` o'clock, once a day.
    bool due(uint32_t date, int hourNow, int hour) const { return hourNow >= hour && date != lastDate; }

    // Writes the edition for `date`. `close` starts a new day; without it this is a preview that the
    // regular edition of the same date will replace. False when no probe has anything to report, or for a
    // preview when the day's regular edition is already out.
    bool publish(const BobNet& net, uint32_t date, bool close) {
        if (!close && date == lastDate) return false;
        int best = -1, bestScore = -1;
        for (int i = 0; i < net.probes(); i++) {
            const Report& r = net.probe(i).last;
            const DayCount* d = find(net.probe(i).mac);
            if (!d || r.lastTick == 0) continue;
            const int score = (r.copies - d->startCopies) * 10 + (r.stars - d->startStars) * 3 + d->hits;
            if (score > bestScore) {
                best = i;
                bestScore = score;
            }
        }
        if (best < 0) return false;
        const Probe& p = net.probe(best);
        const Report& r = p.last;
        const DayCount& d = *find(p.mac);
        Edition e = {};
        e.date = date;
        e.id = p.id;
        memcpy(e.name, r.name, sizeof e.name);
        e.tone = (uint8_t)toneOf(r.mood);
        e.newStars = r.stars > d.startStars ? (uint8_t)(r.stars - d.startStars) : 0;
        e.copies = r.copies > d.startCopies ? (uint8_t)(r.copies - d.startCopies) : 0;
        e.hits = d.hits;
        e.hull = r.hull;
        e.ore = r.ore;
        e.newStar = e.newStars ? d.newStar : (int8_t)-1;
        e.at = r.at;
        e.to = r.to;
        e.alive = r.alive;
        e.events = events;
        e.eventKind = eventKind;
        e.eventStar = eventStar;
        for (int i = 0; i < net.probes() && e.otherCount < kMaxProbes - 1; i++) {
            const Report& q = net.probe(i).last;
            const DayCount* c = find(net.probe(i).mac);
            if (i == best || !c || q.lastTick == 0) continue;
            Other& o = e.others[e.otherCount++];
            memcpy(o.name, q.name, sizeof o.name);
            o.newStars = q.stars > c->startStars ? (uint8_t)(q.stars - c->startStars) : 0;
            o.copies = q.copies > c->startCopies ? (uint8_t)(q.copies - c->startCopies) : 0;
            o.alive = q.alive;
            o.at = q.at;
            o.to = q.to;
        }
        add(e);
        if (close) {
            lastDate = date;
            for (int i = 0; i < net.probes(); i++)
                if (DayCount* c = find(net.probe(i).mac)) restart(*c, net.probe(i).last);
            events = 0;
            eventStar = -1;
        }
        return true;
    }

private:
    uint8_t lastStars_[kMaxProbes] = {};   // stars at the last report, to notice each new one

    DayCount* find(const Mac& mac) {
        for (int i = 0; i < dayCount; i++)
            if (memcmp(days[i].mac, mac.b + 4, 2) == 0) return &days[i];
        return nullptr;
    }
    bool seen(const DayCount& d, uint8_t stars) const { return lastStars_[&d - days] == stars; }
    void restart(DayCount& d, const Report& r) {
        d.startStars = r.stars;
        d.startCopies = r.copies;
        d.hull = r.hull;
        d.hits = 0;
        d.newStar = -1;
        lastStars_[&d - days] = r.stars;
    }
    void add(const Edition& e) {
        if (editionCount && editions[editionCount - 1].date == e.date) editionCount--;
        if (editionCount == kEditions) {
            memmove(editions, editions + 1, sizeof(Edition) * (kEditions - 1));
            editionCount--;
        }
        editions[editionCount++] = e;
    }
};

// ---- The words of one edition ---------------------------------------------------------------

struct Story {
    std::string headline, log, others, world;   // others and world are empty when there is nothing to say
};

inline const char* starText(int s) { return s >= 0 && s < bobsim::kNumStars ? bobsim::kStars[s].name : "?"; }

inline Story storyOf(const Edition& e) {
    char name[sizeof e.name + 1] = {}, id[kIdText];
    memcpy(name, e.name, sizeof e.name);
    idText(e.id, id);
    const int tone = e.tone < 3 ? e.tone : 0;
    const std::string who = name, key = id[0] ? id : name, newStar = starText(e.newStar);
    Story s;
    const char* head = !e.alive       ? words::kHeadLost
                       : e.copies     ? words::kHeadCopy[tone]
                       : e.newStars   ? words::kHeadStar[tone]
                       : e.hits       ? words::kHeadHit[tone]
                                      : words::kHeadQuiet[tone];
    s.headline = fill(head, who, key, newStar);
    if (!e.alive) {
        s.log = "No log from " + key + ". Contact was lost.";
    } else {
        // Different voice from one day to the next.
        const uint32_t pick = bobsim::mix(e.date, e.id.num, e.id.star);
        s.log = "Log, " + key + ". " + words::kOpener[tone][pick % words::kVoices] + " ";
        if (e.newStars == 1) s.log += "One new star: " + newStar + ". ";
        else if (e.newStars) s.log += std::to_string(e.newStars) + " new stars, the latest " + newStar + ". ";
        else s.log += "No new stars. ";
        if (e.copies == 1) s.log += "Built a copy. ";
        else if (e.copies) s.log += "Built " + std::to_string(e.copies) + " copies. ";
        if (e.hits == 1) s.log += "Took a hit. ";
        else if (e.hits) s.log += "Took " + std::to_string(e.hits) + " hits. ";
        else s.log += "No damage. ";
        s.log += "Hull " + std::to_string(e.hull) + ", ore " + std::to_string(e.ore) + ". ";
        if (e.at >= 0) s.log += std::string("Now at ") + starText(e.at) + ". ";
        else if (e.to >= 0) s.log += std::string("Now flying to ") + starText(e.to) + ". ";
        s.log += words::kCloser[tone][(pick >> 8) % words::kVoices];
    }
    for (int i = 0; i < e.otherCount && i < kMaxProbes - 1; i++) {
        const Other& o = e.others[i];
        char other[sizeof o.name + 1] = {};
        memcpy(other, o.name, sizeof o.name);
        if (i) s.others += " ";
        s.others += other;
        if (!o.alive) {
            s.others += ": contact lost.";
            continue;
        }
        if (o.at >= 0) s.others += std::string(": at ") + starText(o.at);
        else s.others += std::string(": flying to ") + starText(o.to);
        if (o.newStars) s.others += ", new stars " + std::to_string(o.newStars);
        if (o.copies) s.others += ", copies built " + std::to_string(o.copies);
        s.others += ".";
    }
    if (e.events && e.eventStar >= 0) {
        const auto& lines = e.eventKind == (uint8_t)Event::Alien ? words::kAlien : words::kAnomaly;
        s.world = "BobNet: " + fill(lines[e.date % words::kLines], "", "", starText(e.eventStar));
        if (e.events > 1) s.world += " World events since the last edition: " + std::to_string(e.events) + ".";
    }
    return s;
}

}  // namespace boblink

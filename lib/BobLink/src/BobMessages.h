#pragma once
// The two BobNet radio messages, as packed structs (no padding, so the bytes on the air are exactly
// the fields below). No Arduino code.
//
//   Tick    gateway -> probes: the world's clock step, with the world's seed and any passing event
//   Report  probe -> gateway: where the probe is and what it chose
//
// The gateway broadcasts each new Tick a few times, and answers every Report with a Tick meant for
// that probe alone (ack = the Report's seq), so a probe that missed one is brought up to date.
// Networks (the probe's weights) are never sent.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "BobSim.h"  // kStars, for the star code in an ID
#include "Radio.h"   // NeuroEvo's radio interface: send bytes to a MAC address

namespace boblink {

using tttlink::Mac;
using tttlink::Radio;

constexpr uint8_t kMagic = 0x42;   // 'B': tells our packets from Tic-Tac-Toe's ('T') and strangers'
constexpr uint8_t kVersion = 2;    // bump when a layout or a meaning changes
constexpr uint8_t kMaxProbes = 5;  // the five SuperMini nodes

enum class Type : uint8_t { Tick = 1, Report = 2 };
enum class Event : uint8_t { None = 0, Anomaly = 1, Alien = 2 };
constexpr uint8_t kNoChoice = 255;   // the probe has not chosen anything yet

#pragma pack(push, 1)
struct Header {
    uint8_t magic, version, type;
    uint16_t seq;   // Report: the sender's message number. Tick: unused (see ack)
};

// A probe's ID: the star it was born at and its number among the probes born there, e.g. SOL-1.
// BobNet hands them out, so two probes never share one. num = 0 means no ID yet.
struct ProbeId {
    uint8_t star;   // index in bobsim::kStars
    uint16_t num;
};

struct Tick {
    Header h;
    uint16_t ack;        // seq of the Report this answers, when reply is 1
    uint8_t reply;       // 1 = sent to one probe in answer to its Report, 0 = broadcast to all
    uint8_t slot;        // the probe's place in the answering order (replies only)
    uint32_t tick;       // the world's clock: 1 = the first TICK
    uint32_t worldSeed;  // builds the same stars, ore and hazards on every board
    uint32_t intervalS;  // seconds between TICKs
    uint8_t event;       // Event
    int8_t eventStar;    // index in bobsim::kStars, -1 without an event
    uint8_t eventLeft;   // TICKs the event still lasts
    ProbeId id;          // the probe's ID (replies only)
};

struct Report {
    Header h;
    uint32_t lastTick;   // newest TICK the probe has lived, 0 = none yet
    char name[8];        // NUL-padded, not necessarily terminated
    int8_t at;           // star index, -1 while flying
    int8_t from, to;     // to = -1 when not flying
    uint8_t choice;      // bobsim::Action, or kNoChoice
    uint8_t hull, ore;
    int8_t mood, fear;
    uint16_t copies;
    uint8_t stars;       // different stars visited
    uint8_t alive;
    uint8_t traits[4];   // fixed at birth: ambition, ego, curiosity, brotherhood
    uint32_t generation; // training generations of its brain
    uint8_t fw[3];       // firmware version, e.g. {2, 3, 0}
};
#pragma pack(pop)

static_assert(sizeof(Tick) <= tttlink::kMaxMessage, "must fit a radio frame (tttlink::Frame)");
static_assert(sizeof(Report) <= tttlink::kMaxMessage, "must fit a radio frame (tttlink::Frame)");

constexpr size_t kIdText = 16;   // room for the longest "CODE-number"

// Writes the ID as text ("SOL-1"), or an empty string when there is none.
inline void idText(const ProbeId& id, char (&out)[kIdText]) {
    if (id.num == 0 || id.star >= bobsim::kNumStars) out[0] = '\0';
    else snprintf(out, kIdText, "%s-%u", bobsim::kStars[id.star].code, (unsigned)id.num);
}

template <typename T>
void stamp(T& msg, Type type, uint16_t seq) {
    msg.h.magic = kMagic;
    msg.h.version = kVersion;
    msg.h.type = (uint8_t)type;
    msg.h.seq = seq;
}

// Copies buf into msg if it is a whole message of that type from our protocol version.
template <typename T>
bool decode(const uint8_t* buf, size_t len, Type type, T& msg) {
    if (len != sizeof(T)) return false;
    memcpy(&msg, buf, sizeof(T));
    return msg.h.magic == kMagic && msg.h.version == kVersion && msg.h.type == (uint8_t)type;
}

}  // namespace boblink

#pragma once
// The words of BobNet's journal: the short event lines and the daily "Bobiverse updates!!!".
// All of it is our own writing. The bank holds only voice (openers, closers, headlines); every name
// and number is filled in from what the probes reported. Plain ASCII, no Arduino code.
#include <stddef.h>
#include <stdint.h>

#include <string>

#include "BobSim.h"

namespace boblink {

// Tone = how an entry sounds, set by the probe's mood (-100 to 100).
enum class Tone : uint8_t { Steady = 0, Cocky = 1, Gloomy = 2 };

constexpr int kCockyMood = 25;   // this mood and up boasts

inline Tone toneOf(int mood) {
    if (mood >= kCockyMood) return Tone::Cocky;
    // The same line the simulator uses: below it a probe turns back to familiar places.
    return mood < bobsim::kRetreatMood ? Tone::Gloomy : Tone::Steady;
}

constexpr const char* toneName(Tone t) { return t == Tone::Cocky ? "cocky" : t == Tone::Gloomy ? "gloomy" : "steady"; }

// Puts values in the place of {who}, {id} and {where}.
inline std::string fill(const char* line, const std::string& who, const std::string& id, const std::string& where) {
    std::string out = line;
    const auto put = [&out](const char* key, const std::string& value) {
        for (size_t at = out.find(key); at != std::string::npos; at = out.find(key, at + value.size()))
            out.replace(at, std::string(key).size(), value);
    };
    put("{who}", who);
    put("{id}", id);
    put("{where}", where);
    return out;
}

namespace words {

// ---- Event lines: {who} and {where}. One row per tone: steady, cocky, gloomy. ----
constexpr int kLines = 3;

static const char* const kBorn[3][kLines] = {
    {"{who} wakes up at {where}.", "{who} comes online at {where}.", "{who} is up and running at {where}."},
    {"{who} wakes up at {where}. The universe may begin.", "{who} comes online at {where}, already pleased about it.",
     "{who} is born at {where}. You're welcome, {where}."},
    {"{who} wakes up at {where} and would like five more minutes.", "{who} comes online at {where}. So it begins.",
     "{who} is up at {where}. Nobody asked."}};

static const char* const kDeparture[3][kLines] = {
    {"{who} set course for {where}.", "{who} is under way to {where}.", "{who} left for {where}."},
    {"{who} set course for {where}. {where} should be excited.", "{who} is off to {where}, in style.",
     "{who} points the nose at {where} and does not look back."},
    {"{who} set course for {where}, with a sigh.", "{who} drifts off toward {where}.",
     "{who} heads for {where}. It will probably be fine."}};

static const char* const kArrival[3][kLines] = {
    {"{who} arrived at {where}.", "{who} reached {where}.", "{who} is now at {where}."},
    {"{who} arrived at {where}. Try to stay calm, {where}.", "{who} swept into {where} like it was expected.",
     "{who} reached {where}. Nailed it."},
    {"{who} arrived at {where}. It is a long way from anywhere.", "{who} made it to {where}, somehow.",
     "{who} is at {where}. More dark, different angle."}};

static const char* const kCopy[3][kLines] = {
    {"{who} finished building a copy at {where}.", "{who} completed a copy at {where}.",
     "A new copy left {who}'s workshop at {where}."},
    {"{who} finished a copy at {where}. The galaxy can't have too many.",
     "{who} built a copy at {where}. A masterpiece, obviously.", "{who} doubled the good looks at {where}."},
    {"{who} finished a copy at {where}. Someone else to worry about.", "{who} built a copy at {where}. It seems happy. For now.",
     "{who} completed a copy at {where} and hopes it turns out better."}};

static const char* const kLost[kLines] = {"{who} was lost.", "Contact with {who} was lost.", "{who} has gone quiet for good."};
static const char* const kAnomaly[kLines] = {"A space anomaly appeared at {where}.", "Instruments report something odd at {where}.",
                                             "Space is misbehaving at {where}."};
static const char* const kAlien[kLines] = {"Something not of our making was sighted at {where}.",
                                           "An unknown signature turned up at {where}.", "We are not alone at {where}."};

// ---- The daily log, written by the probe: opener, then the facts, then a closer. ----
constexpr int kVoices = 4;

static const char* const kOpener[3][kVoices] = {
    {"Another day in the black.", "Routine report.", "For the record.", "Here is the day."},
    {"Gather round.", "History will want this one.", "Another triumph to report.", "I will try to be modest."},
    {"Still out here.", "Not my finest day.", "I have had better days.", "Report, since somebody asks."}};

static const char* const kCloser[3][kVoices] = {
    {"Onward.", "That is all for today.", "Systems nominal, mood likewise.", "Will report again tomorrow."},
    {"Modesty: not installed.", "Hold your applause. No, don't.", "Someone should be writing this down. Oh, right.",
     "Tomorrow I aim to be even better."},
    {"It isn't retreating if you call it revisiting.", "If anyone needs me, I will be brooding.",
     "Space is big. I checked.", "Tomorrow is bound to be a day."}};

// ---- Headlines, written by BobNet: {who} and {where}. One per tone. ----
static const char* const kHeadCopy[3] = {"{who} builds a copy", "{who} multiplies, takes a bow", "{who} builds a copy, frets about it"};
static const char* const kHeadStar[3] = {"{who} reaches {where}", "{who} reaches {where} and would like that noted",
                                         "{who} reaches {where}, unimpressed"};
static const char* const kHeadHit[3] = {"{who} takes a knock", "{who} shrugs off a knock", "Rough day for {who}"};
static const char* const kHeadQuiet[3] = {"A quiet day for {who}", "{who} makes a quiet day look good", "{who} has one of those days"};
static const char* const kHeadLost = "{who} is lost";

}  // namespace words
}  // namespace boblink

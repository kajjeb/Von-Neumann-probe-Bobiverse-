#pragma once
// The star map on the gateway screen (step e): the same "deep space" look as the website's StarMap tab,
// fitted to a 320x240 panel. Real stars as glowing points, rings every 10 light years (ly), the probes
// and their trails. Tap a star or a probe to see what it is and centre on it, drag to turn, - and + zoom.
// No Arduino code: it draws through the small Canvas interface below, so the PC tests run it too.
//
// Words: yaw = turning left and right, tilt = leaning the view. RGB565 = a colour in 16 bits.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <bitset>

#include "BobNet.h"
#include "FleetFile.h"   // Chronicle: where each probe has been

namespace bobmap {

constexpr int kWidth = 320, kHeight = 240;
constexpr int kTop = 17;   // the header bar is above this line

// The drawing calls the map needs. The firmware forwards them to the screen library.
class Canvas {
public:
    virtual ~Canvas() = default;
    virtual void fill(int x, int y, int w, int h, uint16_t c) = 0;
    virtual void line(int x0, int y0, int x1, int y1, uint16_t c) = 0;
    virtual void disc(int x, int y, int r, uint16_t c) = 0;     // filled circle
    virtual void circle(int x, int y, int r, uint16_t c) = 0;   // outline
    virtual void text(int x, int y, uint16_t c, const char* s) = 0;   // 6x8 pixels per character
    virtual void bigText(int x, int y, uint16_t c, const char* s) { text(x, y, c, s); }   // 12x16
};

constexpr uint16_t rgb(int r, int g, int b) {
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
constexpr uint16_t kSpace = rgb(5, 7, 13), kPanel = rgb(16, 24, 40), kText = rgb(238, 244, 255),
                   kDim = rgb(131, 145, 171), kRing = rgb(36, 60, 96), kStem = rgb(52, 70, 104),
                   kAlienTag = rgb(141, 255, 106), kAnomalyTag = rgb(197, 140, 255);
// One colour per probe, as on the website (js/pages.js).
constexpr uint16_t kProbeColours[boblink::kMaxProbes] = {
    rgb(88, 224, 255), rgb(255, 176, 0), rgb(141, 255, 106), rgb(255, 110, 199), rgb(197, 140, 255)};

// The spectral class of each star in bobsim::kStars, same order (data/stars.json "type", first letter).
// A star added to the list but not here is still drawn, in white and with no class shown.
constexpr char kClasses[] = "GGMMMAKKFMKGKAGGGGAAFFKGFK"   // the first 26
                            "MMMMKKKKKMKGKKKGFGGGGGGGGKGKKM";   // 30 more, added by PR 36
inline char starClass(int s) { return s < (int)sizeof(kClasses) - 1 ? kClasses[s] : '?'; }
using StarSet = std::bitset<bobsim::kNumStars>;   // one yes/no per star, however many there are

inline uint16_t starColour(int s) {
    switch (starClass(s)) {
        case 'A': return rgb(207, 224, 255);
        case 'F': return rgb(246, 243, 255);
        case 'G': return rgb(255, 233, 168);
        case 'K': return rgb(255, 194, 122);
        case 'M': return rgb(255, 143, 112);   // red dwarfs
        default: return kText;
    }
}

// `percent` of colour c over the background of space, for glows and fading trails.
constexpr uint16_t fade(uint16_t c, int percent) {
    return (uint16_t)((((((c >> 11) * percent) + ((kSpace >> 11) * (100 - percent))) / 100) << 11) |
                      (((((c >> 5 & 63) * percent) + ((kSpace >> 5 & 63) * (100 - percent))) / 100) << 5) |
                      ((((c & 31) * percent) + ((kSpace & 31) * (100 - percent))) / 100));
}

struct Point {   // light years from Sol
    float x, y, z;
};
inline Point starPoint(int s) {   // Stars.h counts in hundredths of a light year
    return {bobsim::kStars[s].x / 100.0f, bobsim::kStars[s].y / 100.0f, bobsim::kStars[s].z / 100.0f};
}

struct Screen {
    int x, y;
};

struct Camera {
    float yaw = -0.55f, tilt = 0.5f, zoom = 1.25f;
    Point centre = {0, 0, 0};   // the point looked at

    // The website's projection (js/starmap.js), so the screen and the site look alike.
    Screen project(const Point& p) const {
        const float x = p.x - centre.x, y = p.y - centre.y, z = p.z - centre.z;
        const float a = x * cosf(yaw) - y * sinf(yaw), b = x * sinf(yaw) + y * cosf(yaw);
        const float up = b * sinf(tilt) + z * cosf(tilt), depth = b * cosf(tilt) - z * sinf(tilt);
        const float near = 95 + depth;   // the camera is 95 ly away
        const float k = 325.0f * zoom / (near < 10 ? 10 : near);
        return {(int)lroundf(kWidth / 2 + a * k), (int)lroundf(128 - up * k)};
    }
};

// What the map shows of one probe, taken from BobNet's list and the Chronicle.
struct ProbeView {
    char name[9];
    char id[boblink::kIdText];   // "SOL-1", empty without one
    Point where;
    int at, to;                // star numbers, -1 = none (to is set while flying)
    const uint8_t* trail;      // stars in the order reached
    int trailLen;
    bool alive;
    uint8_t hull, ore;
    int8_t mood;
};

struct Scene {
    ProbeView probes[boblink::kMaxProbes];
    int count = 0;
    uint32_t tick = 0, secondsToTick = 0;
    StarSet visited{1};           // star n: some probe has been there; Sol always
    StarSet anomaly, alien;       // star n: reported there
};

inline bool validStar(int s) { return s >= 0 && s < bobsim::kNumStars; }

// The same rules as the website's fleet file (FleetFile.h).
inline Scene makeScene(const boblink::BobNet& net, const boblink::Chronicle& log, uint32_t nowMs) {
    Scene sc;
    const boblink::World& w = net.world();
    const bobsim::Sim stars(w.seed);   // the same stars the probes fly among
    sc.tick = w.tick;
    sc.secondsToTick = net.msToNextTick(nowMs) / 1000;
    for (int i = 0; i < log.trackCount; i++) sc.visited |= StarSet(log.tracks[i].visited);
    for (int s = 1; s < bobsim::kNumStars; s++) {
        const bool seen = sc.visited[s], now = w.eventStar == s;
        if ((seen && stars.system(s).anomaly) || (now && w.event == (uint8_t)boblink::Event::Anomaly)) sc.anomaly.set(s);
        if ((seen && stars.system(s).alien) || (now && w.event == (uint8_t)boblink::Event::Alien)) sc.alien.set(s);
    }
    for (int i = 0; i < net.probes(); i++) {
        const boblink::Probe& p = net.probe(i);
        const boblink::Report& r = p.last;
        const boblink::Track* t = log.find(p.mac);
        ProbeView v = {};
        memcpy(v.name, r.name, sizeof r.name);
        boblink::idText(p.id, v.id);
        v.at = v.to = -1;
        v.alive = r.alive || r.lastTick == 0;
        v.hull = r.hull;
        v.ore = r.ore;
        v.mood = r.mood;
        if (r.at < 0 && validStar(r.from) && validStar(r.to)) {   // flying: part of the way along
            v.to = r.to;
            float done = 0.5f;
            const int ticks = bobsim::ticksFor(r.from, r.to, bobsim::Rules());
            if (t && ticks > 0) done = (float)(int)(r.lastTick - t->departTick + 1) / ticks;
            if (done > 1) done = 1;
            if (done < 0) done = 0;
            const Point a = starPoint(r.from), b = starPoint(r.to);
            v.where = {a.x + (b.x - a.x) * done, a.y + (b.y - a.y) * done, a.z + (b.z - a.z) * done};
        } else {
            v.at = validStar(r.at) ? r.at : 0;
            v.where = starPoint(v.at);
        }
        if (t) {
            v.trail = t->trail;
            v.trailLen = t->trailLen;
        }
        sc.probes[sc.count++] = v;
    }
    return sc;
}

// The map, its view and what is picked.
class StarMap {
public:
    Camera camera;

    int pickedStar() const { return star_; }
    int pickedProbe() const { return probe_; }

    // Draws the whole screen. `status` is a short note for the header's right side.
    void draw(Canvas& c, const Scene& sc, const char* status) {
        if (probe_ >= sc.count) probe_ = -1;
        // Follow what is picked (a probe moves with each report).
        camera.centre = probe_ >= 0 ? sc.probes[probe_].where : star_ >= 0 ? starPoint(star_) : Point{0, 0, 0};
        scene_ = sc;
        boxes_ = 0;
        c.fill(0, 0, kWidth, kHeight, kSpace);
        dust(c);
        rings(c);
        for (int s = 0; s < bobsim::kNumStars; s++) stems(c, s);
        trails(c, sc);
        for (int s = 0; s < bobsim::kNumStars; s++) starDot(c, sc, s);
        probes(c, sc);
        chrome(c, sc, status);   // header, buttons and info go on top; their boxes keep names away
        names(c, sc);
    }

    // A finger tap at a screen point. True when the picture needs drawing again.
    bool tap(int x, int y) {
        if (y >= kHeight - kButton - 4 && x >= kWidth - 2 * kButton - 8) {
            const float z = x >= kWidth - kButton - 4 ? camera.zoom * 1.6f : camera.zoom / 1.6f;
            camera.zoom = z < 0.6f ? 0.6f : z > 6.6f ? 6.6f : z;
            return true;
        }
        if (y < kTop) return false;
        int bestStar = -1, bestProbe = -1, best = 16 * 16 + 1;   // squared pixels: a finger is not exact
        auto closer = [&](const Screen& s, int bonus) {
            const int d = (s.x - x) * (s.x - x) + (s.y - y) * (s.y - y) - bonus;
            if (d >= best) return false;
            best = d;
            return true;
        };
        for (int s = 0; s < bobsim::kNumStars; s++)
            if (closer(camera.project(starPoint(s)), 0)) bestStar = s;
        for (int i = 0; i < scene_.count; i++)
            if (closer(spot_[i], 40)) bestProbe = i, bestStar = -1;   // probes are easier to hit
        star_ = bestStar;
        probe_ = bestProbe;   // a tap on empty space clears the pick and goes back to Sol
        return true;
    }

    // A finger dragged this many pixels.
    void drag(int dx, int dy) {
        camera.yaw -= dx * 0.012f;
        camera.tilt += dy * 0.01f;
        if (camera.tilt < 0.05f) camera.tilt = 0.05f;
        if (camera.tilt > 1.5f) camera.tilt = 1.5f;
    }

private:
    static constexpr int kButton = 28;
    static constexpr int kMaxBoxes = 2 * bobsim::kNumStars + 2 * boblink::kMaxProbes + 4;   // dots, names, buttons
    struct Box {
        int x, y, w, h;
    };

    void take(int x, int y, int w, int h) {
        if (boxes_ < kMaxBoxes) used_[boxes_++] = {x, y, w, h};
    }
    bool free(int x, int y, int w, int h) const {
        if (x < 0 || x + w > kWidth || y < kTop || y + h > kHeight) return false;
        for (int i = 0; i < boxes_; i++) {
            const Box& u = used_[i];
            if (x < u.x + u.w && x + w > u.x && y < u.y + u.h && y + h > u.y) return false;
        }
        return true;
    }
    // Writes a name beside a point, trying a few sides. A name with no free side is left out.
    void label(Canvas& c, const char* s, int x, int y, uint16_t colour) {
        const int w = (int)strlen(s) * 6, h = 8;
        const int sides[][2] = {{7, -3}, {-7 - w, -3}, {-w / 2, -15}, {-w / 2, 8}, {6, -12}, {6, 6}, {-6 - w, -12}, {-6 - w, 6}, {-w / 2, -25}, {-w / 2, 18}};
        for (const auto& d : sides) {
            if (!free(x + d[0], y + d[1], w, h)) continue;
            take(x + d[0], y + d[1], w, h);
            c.text(x + d[0], y + d[1], colour, s);
            return;
        }
    }

    // Keeps lines near the screen: far-off points at high zoom would overflow the drawing code.
    static bool near(const Screen& s) { return s.x > -700 && s.x < 1000 && s.y > -700 && s.y < 900; }
    static void seg(Canvas& c, const Screen& a, const Screen& b, uint16_t colour) {
        if (near(a) && near(b)) c.line(a.x, a.y, b.x, b.y, colour);
    }
    static void dashes(Canvas& c, const Screen& a, const Screen& b, uint16_t colour) {
        if (!near(a) || !near(b)) return;
        const float len = hypotf((float)(b.x - a.x), (float)(b.y - a.y));
        for (float d = 0; d < len; d += 9) {
            const float e = d + 4 < len ? d + 4 : len;
            c.line(a.x + (int)((b.x - a.x) * d / len), a.y + (int)((b.y - a.y) * d / len),
                   a.x + (int)((b.x - a.x) * e / len), a.y + (int)((b.y - a.y) * e / len), colour);
        }
    }

    // Background specks: fixed on the screen, the same every time.
    static void dust(Canvas& c) {
        uint32_t seed = 7;
        for (int i = 0; i < 110; i++) {
            seed = seed * 1103515245u + 12345u;
            const int x = (seed >> 8) % kWidth, y = kTop + (seed >> 18) % (kHeight - kTop);
            c.fill(x, y, 1, 1, fade(kText, 15 + (int)((seed >> 4) % 35)));
        }
    }

    // Distance rings in the plane through the Sun.
    void rings(Canvas& c) const {
        for (int ly = 10; ly <= 30; ly += 10) {
            Screen last = camera.project({(float)ly, 0, 0});
            for (int i = 1; i <= 72; i++) {
                const float a = i * 6.2831853f / 72;
                const Screen next = camera.project({ly * cosf(a), ly * sinf(a), 0});
                seg(c, last, next, kRing);
                last = next;
            }
            const Screen at = camera.project({ly * cosf(-1.2f), ly * sinf(-1.2f), 0});
            char buf[8];
            snprintf(buf, sizeof buf, "%d ly", ly);
            if (near(at)) c.text(at.x + 3, at.y + 3, fade(kDim, 60), buf);
        }
    }

    // A thin line from each star down to the ring plane, to show its height.
    void stems(Canvas& c, int s) const {
        const Point p = starPoint(s);
        const Screen top = camera.project(p), base = camera.project({p.x, p.y, 0});
        dashes(c, base, top, kStem);
        if (near(base)) c.fill(base.x - 1, base.y - 1, 2, 2, kStem);
    }

    void starDot(Canvas& c, const Scene& sc, int s) {
        const Screen at = camera.project(starPoint(s));
        if (!near(at)) return;
        const bool seen = sc.visited[s];
        const uint16_t colour = starColour(s);
        c.disc(at.x, at.y, seen ? 5 : 3, fade(colour, 30));   // the glow
        c.disc(at.x, at.y, seen ? 3 : 2, colour);
        if (s == star_) c.circle(at.x, at.y, 9, kText);
        if (sc.anomaly[s]) c.fill(at.x + 3, at.y - 6, 3, 3, kAnomalyTag);
        if (sc.alien[s]) c.fill(at.x - 6, at.y - 6, 3, 3, kAlienTag);
        if (seen || camera.zoom >= 1.8f) take(at.x - 3, at.y - 3, 6, 6);   // keep names off the dot
    }

    // Older legs are fainter, so the latest part of a flight stands out.
    void trails(Canvas& c, const Scene& sc) const {
        for (int i = 0; i < sc.count; i++) {
            const ProbeView& p = sc.probes[i];
            const uint16_t colour = kProbeColours[i];
            const Screen here = camera.project(p.where);
            for (int k = 1; k <= p.trailLen; k++) {
                const Screen a = camera.project(starPoint(p.trail[k - 1]));
                const Screen b = k < p.trailLen ? camera.project(starPoint(p.trail[k])) : here;
                const int q = k * 100 / p.trailLen;
                seg(c, a, b, fade(colour, 20 + 70 * q * q / 10000));
            }
            if (p.to >= 0) dashes(c, here, camera.project(starPoint(p.to)), fade(colour, 80));
        }
    }

    void probes(Canvas& c, const Scene& sc) {
        int parked[bobsim::kNumStars] = {};
        for (int i = 0; i < sc.count; i++) {
            const ProbeView& p = sc.probes[i];
            Screen at = camera.project(p.where);
            if (p.at >= 0) {   // several probes at one star sit around it
                const float a = -2.3f + parked[p.at]++ * 1.3f;
                at.x += (int)lroundf(cosf(a) * 9);
                at.y += (int)lroundf(sinf(a) * 9);
            }
            spot_[i] = at;
            if (!near(at)) continue;
            const uint16_t colour = p.alive ? kProbeColours[i] : kDim;
            for (int r = 0; r <= 4; r++) c.line(at.x - (4 - r), at.y - r, at.x + (4 - r), at.y - r, colour),
                                         c.line(at.x - (4 - r), at.y + r, at.x + (4 - r), at.y + r, colour);
            if (i == probe_) c.circle(at.x, at.y, 9, kText);
            take(at.x - 5, at.y - 5, 10, 10);
        }
    }

    // The header, the zoom buttons and, when something is picked, its two lines of facts.
    void chrome(Canvas& c, const Scene& sc, const char* status) {
        c.fill(0, 0, kWidth, kTop, kPanel);
        char buf[64];
        snprintf(buf, sizeof buf, "BOBNET  TICK %lu  next %lu:%02lu", (unsigned long)sc.tick,
                 (unsigned long)(sc.secondsToTick / 60), (unsigned long)(sc.secondsToTick % 60));
        c.text(4, 5, kText, buf);
        c.text(kWidth - 4 - (int)strlen(status) * 6, 5, kDim, status);
        for (int b = 0; b < 2; b++) {
            const int x = kWidth - (2 - b) * (kButton + 4), y = kHeight - kButton - 4;
            c.fill(x, y, kButton, kButton, kPanel);
            c.fill(x + 8, y + kButton / 2 - 1, kButton - 16, 2, kText);
            if (b == 1) c.fill(x + kButton / 2 - 1, y + 8, 2, kButton - 16, kText);
            take(x, y, kButton, kButton);
        }
        if (probe_ < 0 && star_ < 0) return;
        char first[40], second[40];
        uint16_t colour = kText;
        if (probe_ >= 0) {
            const ProbeView& p = sc.probes[probe_];
            colour = kProbeColours[probe_];
            if (!p.alive) snprintf(first, sizeof first, "%s  lost", p.name);
            else if (p.to >= 0) snprintf(first, sizeof first, "%s -> %s", p.name, bobsim::kStars[p.to].name);
            else snprintf(first, sizeof first, "%s at %s", p.name, bobsim::kStars[p.at].name);
            snprintf(second, sizeof second, "%s%shull %u  ore %u  mood %d", p.id, p.id[0] ? "  " : "", p.hull, p.ore, p.mood);
        } else {
            const Point p = starPoint(star_);
            const char cls = starClass(star_);
            if (cls == '?') snprintf(first, sizeof first, "%s", bobsim::kStars[star_].name);
            else snprintf(first, sizeof first, "%s  %c star", bobsim::kStars[star_].name, cls);
            const char* found = sc.alien[star_] ? "  alien" : sc.anomaly[star_] ? "  anomaly" : "";
            snprintf(second, sizeof second, "%.1f ly from Sol  %s%s", (double)sqrtf(p.x * p.x + p.y * p.y + p.z * p.z),
                     sc.visited[star_] ? "visited" : "not visited", found);
        }
        const int w = kWidth - 2 * kButton - 16;
        c.fill(4, kHeight - kButton - 4, w, kButton, kPanel);
        c.text(9, kHeight - kButton + 1, colour, first);
        c.text(9, kHeight - kButton + 13, kDim, second);
        take(4, kHeight - kButton - 4, w, kButton);
    }

    // Probe names first, then the stars that matter, so they win the free spots. The other stars are
    // named only when zoomed in: all the names at once do not fit on this screen.
    void names(Canvas& c, const Scene& sc) {
        for (int i = 0; i < sc.count; i++) label(c, sc.probes[i].name, spot_[i].x, spot_[i].y, kProbeColours[i]);
        StarSet important = sc.visited | sc.anomaly | sc.alien;
        for (int i = 0; i < sc.count; i++)
            if (sc.probes[i].to >= 0) important.set(sc.probes[i].to);
        if (star_ >= 0) important.set(star_);
        for (int pass = 0; pass < 2; pass++) {
            if (pass == 1 && camera.zoom < 1.8f) return;
            for (int s = 0; s < bobsim::kNumStars; s++) {
                if ((int)important[s] == pass) continue;
                const Screen at = camera.project(starPoint(s));
                if (near(at)) label(c, bobsim::kStars[s].name, at.x, at.y, pass ? kDim : kText);
            }
        }
    }

    int star_ = -1, probe_ = -1;
    Scene scene_;                               // the last one drawn, for taps
    Screen spot_[boblink::kMaxProbes] = {};     // where each probe was drawn
    Box used_[kMaxBoxes] = {};                  // screen areas taken, so names don't collide
    int boxes_ = 0;
};

// The party when a Bob is born: fireworks, falling confetti and a banner, drawn over the map.
// frame counts up about ten times a second.
inline void celebrate(Canvas& c, const char* name, int frame) {
    // Three fireworks, one after another: a ring of sparks that grows and fades.
    for (int k = 0; k < 6; k++) {
        const int age = frame - k * 7;
        if (age < 0 || age > 12) continue;
        const int x = 45 + (k * 97) % 235, y = 40 + (k * 53) % 45 + (k % 2) * 115;
        const uint16_t colour = fade(kProbeColours[k % boblink::kMaxProbes], 100 - age * 6);
        const float r = 6 + age * 3.5f;
        for (int i = 0; i < 12; i++) {
            const float a = i * 6.2831853f / 12;
            c.line(x + (int)(cosf(a) * r * 0.6f), y + (int)(sinf(a) * r * 0.6f), x + (int)(cosf(a) * r),
                   y + (int)(sinf(a) * r), colour);
        }
    }
    // Confetti: each piece has its own column, speed and colour, and sways as it falls.
    for (int i = 0; i < 70; i++) {
        const uint32_t seed = (uint32_t)(i + 1) * 2654435761u;
        const int speed = 4 + (seed >> 8) % 7;
        const int y = kTop + (int)(((seed >> 16) % 220 + frame * speed) % 220);
        const int x = (int)(seed % (kWidth - 12)) + 6 + (int)(sinf((frame + i) * 0.5f) * 4);
        const bool flat = ((frame + i) / 2) % 2;   // it tumbles
        c.fill(x, y, flat ? 5 : 2, flat ? 2 : 5, kProbeColours[i % boblink::kMaxProbes]);
    }
    const uint16_t edge = kProbeColours[(frame / 2) % boblink::kMaxProbes];   // the frame changes colour
    c.fill(36, 90, 248, 62, edge);
    c.fill(39, 93, 242, 56, kPanel);
    const char* title = "A BOB IS BORN!";
    c.bigText(kWidth / 2 - (int)strlen(title) * 6, 102, kText, title);
    char line[32];
    snprintf(line, sizeof line, "Welcome, %s!", name);
    c.text(kWidth / 2 - (int)strlen(line) * 3, 132, kProbeColours[1], line);
}

// Turns the touch chip's samples into taps and drags.
class Gesture {
public:
    enum class Kind { None, Tap, Drag };
    struct Result {
        Kind kind;
        int x, y;     // Tap: where
        int dx, dy;   // Drag: how far since the last Drag
    };
    static constexpr int kPress = 2, kRelease = 3;   // samples in a row, against noise
    static constexpr int kSlack = 9;                 // a finger that moves this little is a tap

    Result feed(bool pressed, int x, int y) {
        Result out = {Kind::None, 0, 0, 0, 0};
        if (pressed) {
            up_ = 0;
            if (down_ < kPress && ++down_ == kPress) {
                startX_ = lastX_ = x;
                startY_ = lastY_ = y;
                dragging_ = false;
            } else if (down_ == kPress) {
                const int fx = x - startX_, fy = y - startY_;
                if (fx * fx + fy * fy > kSlack * kSlack) dragging_ = true;
                if (dragging_ && (x != lastX_ || y != lastY_)) {
                    out = {Kind::Drag, x, y, x - lastX_, y - lastY_};
                    lastX_ = x;
                    lastY_ = y;
                }
            }
        } else if (down_ == kPress) {
            if (++up_ >= kRelease) {
                if (!dragging_) out = {Kind::Tap, startX_, startY_, 0, 0};
                down_ = up_ = 0;
            }
        } else down_ = 0;
        return out;
    }

private:
    int down_ = 0, up_ = 0, startX_ = 0, startY_ = 0, lastX_ = 0, lastY_ = 0;
    bool dragging_ = false;
};

}  // namespace bobmap

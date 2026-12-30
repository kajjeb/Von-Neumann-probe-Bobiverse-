// PC tests for the gateway's star map: pio test -e native
#include <unity.h>

#include <string>
#include <vector>

#include "StarMap.h"

using namespace boblink;
using bobmap::Gesture;
using bobmap::Scene;
using bobmap::Screen;
using bobmap::StarMap;

void setUp() {}
void tearDown() {}

struct FakeRadio : Radio {
    bool send(const Mac&, const uint8_t*, size_t) override { return true; }
};

// Keeps the texts written; counts anything that would be far off the screen.
struct FakeCanvas : bobmap::Canvas {
    std::vector<std::string> texts;
    int wild = 0;
    void check(int x, int y) { wild += x < -2000 || x > 2000 || y < -2000 || y > 2000; }
    void fill(int x, int y, int, int, uint16_t) override { check(x, y); }
    void line(int a, int b, int c, int d, uint16_t) override { check(a, b), check(c, d); }
    void disc(int x, int y, int, uint16_t) override { check(x, y); }
    void circle(int x, int y, int, uint16_t) override { check(x, y); }
    void text(int x, int y, uint16_t, const char* s) override { check(x, y), texts.push_back(s); }
    bool has(const char* s) const {
        for (const auto& t : texts)
            if (t.find(s) != std::string::npos) return true;
        return false;
    }
};

static const Mac kProbe = {{2, 2, 2, 2, 0x63, 0x74}};

static Report report(int at, int from, int to, uint32_t tick) {
    Report r = {};
    stamp(r, Type::Report, 1);
    memcpy(r.name, "Bob1", 4);
    r.at = (int8_t)at;
    r.from = (int8_t)from;
    r.to = (int8_t)to;
    r.lastTick = tick;
    r.alive = 1;
    r.hull = 90;
    return r;
}

struct Fleet {
    FakeRadio radio;
    BobNet net{radio};
    Chronicle log;
    void hear(const Report& r) {
        net.onReceive(kProbe, reinterpret_cast<const uint8_t*>(&r), sizeof r, 0, nullptr);
        log.note(kProbe, r, 0);
    }
};

void test_scene_places_a_flying_probe_between_the_stars() {
    Fleet f;
    f.hear(report(6, 6, -1, 1));   // at Epsilon Eridani
    f.hear(report(-1, 6, 11, 2));  // leaves for Tau Ceti
    const Scene sc = bobmap::makeScene(f.net, f.log, 0);
    TEST_ASSERT_EQUAL(1, sc.count);
    TEST_ASSERT_EQUAL_STRING("Bob1", sc.probes[0].name);
    TEST_ASSERT_EQUAL(11, sc.probes[0].to);
    const float x = sc.probes[0].where.x, a = bobmap::starPoint(6).x, b = bobmap::starPoint(11).x;
    TEST_ASSERT_TRUE(x > a && x <= b);
    TEST_ASSERT_TRUE(sc.visited & (1u << 6));
    TEST_ASSERT_TRUE(sc.probes[0].trailLen >= 2);
}

void test_map_names_the_probe_and_visited_stars_and_all_of_them_only_zoomed() {
    Fleet f;
    f.hear(report(6, 6, -1, 1));
    StarMap map;
    FakeCanvas c;
    map.draw(c, bobmap::makeScene(f.net, f.log, 0), "1 probe");
    TEST_ASSERT_TRUE(c.has("BOBNET"));
    TEST_ASSERT_TRUE(c.has("Bob1"));
    TEST_ASSERT_TRUE(c.has("Epsilon Eridani"));
    TEST_ASSERT_FALSE(c.has("Wolf 359"));
    TEST_ASSERT_EQUAL(0, c.wild);
    map.tap(300, 220);   // +
    TEST_ASSERT_TRUE(map.camera.zoom >= 1.8f);
    FakeCanvas d;
    map.draw(d, bobmap::makeScene(f.net, f.log, 0), "");
    TEST_ASSERT_TRUE(d.has("Wolf 359"));
}

void test_tap_picks_a_star_or_a_probe_and_centres_on_it() {
    Fleet f;
    StarMap map;
    FakeCanvas c;
    map.draw(c, bobmap::makeScene(f.net, f.log, 0), "");
    const Screen vega = map.camera.project(bobmap::starPoint(18));
    map.tap(vega.x, vega.y);
    TEST_ASSERT_EQUAL(18, map.pickedStar());
    FakeCanvas d;
    map.draw(d, bobmap::makeScene(f.net, f.log, 0), "");
    TEST_ASSERT_TRUE(d.has("Vega  A star"));
    TEST_ASSERT_EQUAL(160, map.camera.project(bobmap::starPoint(18)).x);
    map.tap(5, 100);   // empty space: back to Sol
    TEST_ASSERT_EQUAL(-1, map.pickedStar());

    f.hear(report(6, 6, -1, 1));
    map.draw(c, bobmap::makeScene(f.net, f.log, 0), "");
    const Screen at = map.camera.project(bobmap::starPoint(6));
    map.tap(at.x - 6, at.y - 7);   // the probe's marker sits up and left of its star
    TEST_ASSERT_EQUAL(0, map.pickedProbe());
}

void test_nothing_runs_wild_at_any_angle_and_zoom() {
    Fleet f;
    f.hear(report(6, 6, -1, 1));
    f.hear(report(-1, 6, 25, 2));
    StarMap map;
    for (int i = 0; i < 20; i++) map.tap(300, 220);   // zoom all the way in
    for (int i = 0; i < 40; i++) {
        FakeCanvas c;
        map.drag(23, i % 2 ? 40 : -31);
        map.draw(c, bobmap::makeScene(f.net, f.log, 0), "");
        TEST_ASSERT_EQUAL(0, c.wild);
    }
}

void test_gesture_tells_a_tap_from_a_drag() {
    Gesture g;
    TEST_ASSERT_TRUE(g.feed(true, 100, 100).kind == Gesture::Kind::None);
    g.feed(true, 100, 100);
    g.feed(true, 103, 101);
    g.feed(false, 0, 0);
    g.feed(false, 0, 0);
    const auto tap = g.feed(false, 0, 0);
    TEST_ASSERT_TRUE(tap.kind == Gesture::Kind::Tap);
    TEST_ASSERT_EQUAL(100, tap.x);

    g.feed(true, 100, 100);
    g.feed(true, 100, 100);
    const auto drag = g.feed(true, 130, 100);
    TEST_ASSERT_TRUE(drag.kind == Gesture::Kind::Drag);
    TEST_ASSERT_EQUAL(30, drag.dx);
    for (int i = 0; i < 3; i++) TEST_ASSERT_TRUE(g.feed(false, 0, 0).kind == Gesture::Kind::None);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_scene_places_a_flying_probe_between_the_stars);
    RUN_TEST(test_map_names_the_probe_and_visited_stars_and_all_of_them_only_zoomed);
    RUN_TEST(test_tap_picks_a_star_or_a_probe_and_centres_on_it);
    RUN_TEST(test_nothing_runs_wild_at_any_angle_and_zoom);
    RUN_TEST(test_gesture_tells_a_tap_from_a_drag);
    return UNITY_END();
}

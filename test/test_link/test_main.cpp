// PC tests for the BobNet radio and the live flight: pio test -e native
#include <unity.h>

#include <new>
#include <vector>

#include "BobNet.h"
#include "FleetFile.h"
#include "Life.h"
#include "ProbeLink.h"

using namespace boblink;

void setUp() {}
void tearDown() {}

// A radio that keeps what it is given, so a test can deliver (or lose) it.
struct FakeRadio : Radio {
    std::vector<tttlink::Frame> sent;
    bool send(const Mac& to, const uint8_t* buf, size_t len) override {
        tttlink::Frame f;
        if (!f.set(to, buf, len)) return false;
        sent.push_back(f);
        return true;
    }
};

static const Mac kGw = {{1, 1, 1, 1, 1, 1}}, kProbe = {{2, 2, 2, 2, 2, 2}};

static bobsim::Action travel(const int8_t*, void*) { return bobsim::Action::kTravel; }

static bobsim::Action explore(const int8_t*, void*) { return bobsim::Action::kExplore; }

static Tick makeTick(uint32_t n, uint32_t seed = 7) {
    Tick t = {};
    stamp(t, Type::Tick, 0);
    t.tick = n;
    t.worldSeed = seed;
    t.intervalS = 3600;
    t.eventStar = -1;
    return t;
}

void test_life_is_born_then_catches_up() {
    Life a, b;
    TEST_ASSERT_EQUAL(0, a.advance(makeTick(5), 3, travel, nullptr));
    TEST_ASSERT_TRUE(a.born());
    b.advance(makeTick(5), 3, travel, nullptr);
    for (uint32_t n = 6; n <= 25; n++) a.advance(makeTick(n), 3, travel, nullptr);
    TEST_ASSERT_EQUAL(20, b.advance(makeTick(25), 3, travel, nullptr));   // missed 19 TICKs
    TEST_ASSERT_EQUAL(a.sim.from(), b.sim.from());
    TEST_ASSERT_EQUAL(a.sim.tick(), b.sim.tick());
    TEST_ASSERT_TRUE(a.sim.outcome().starsVisited > 1);
    TEST_ASSERT_EQUAL(0, a.advance(makeTick(25), 3, travel, nullptr));   // a repeat does nothing
    TEST_ASSERT_EQUAL(0, a.advance(makeTick(1, 8), 3, travel, nullptr));   // new world, new life
    TEST_ASSERT_EQUAL(0, a.sim.tick());
}

void test_long_flight_survives_and_traits_are_the_probes_own() {
    Life a, b;
    a.advance(makeTick(1), 11, travel, nullptr);
    b.advance(makeTick(1), 12, travel, nullptr);
    TEST_ASSERT_TRUE(a.sim.trait(bobsim::kAmbition) != b.sim.trait(bobsim::kAmbition) ||
                     a.sim.trait(bobsim::kEgo) != b.sim.trait(bobsim::kEgo));
    for (uint32_t n = 2; n < 3000; n++) a.advance(makeTick(n), 11, travel, nullptr);
    TEST_ASSERT_TRUE(a.sim.outcome().alive);
}

void test_event_reaches_the_inputs() {
    Life a;
    a.advance(makeTick(1), 3, explore, nullptr);
    Tick t = makeTick(2);
    t.event = (uint8_t)Event::Alien;
    t.eventStar = 0;
    t.eventLeft = 3;
    int8_t in[bobsim::kNumInputs];
    TEST_ASSERT_EQUAL(1, a.advance(t, 3, explore, nullptr));   // still at Sol
    a.sim.inputs(in);
    TEST_ASSERT_EQUAL(bobsim::kInputOn, in[bobsim::kAlien]);
    TEST_ASSERT_TRUE(a.sim.fear() > 0);
}

// Gateway and probe talking through fake radios; lose = drop everything on the air.
struct Pair {
    FakeRadio gwRadio, probeRadio;
    BobNet net{gwRadio};
    ProbeLink link{probeRadio};
    Life life;
    uint32_t now = 0;
    bool lose = false;

    void run(uint32_t ms) {
        for (const uint32_t end = now + ms; now < end; now += 10) {
            link.poll(now);
            link.takeChannelStep();
            link.sendSearch();
            net.poll(now);
            for (size_t i = 0; i < probeRadio.sent.size(); i++) {
                const tttlink::Frame f = probeRadio.sent[i];
                if (!lose) net.onReceive(kProbe, f.data, f.len, now, nullptr);
            }
            probeRadio.sent.clear();
            for (size_t i = 0; i < gwRadio.sent.size(); i++) {
                const tttlink::Frame f = gwRadio.sent[i];
                Tick t;
                if (lose || !link.onReceive(kGw, f.data, f.len, now, t)) continue;
                const bool born = life.born();
                if (life.advance(t, 3, travel, nullptr) || !born) {
                    Report r = {};
                    life.fill(r);
                    memcpy(r.name, "Bob", 3);
                    link.setReport(r);
                    link.report(now, 0);
                }
            }
            gwRadio.sent.clear();
        }
    }
};

void test_probe_joins_and_follows_ticks() {
    Pair p;
    World w;
    w.seed = 99;
    w.intervalS = 10;
    p.net.begin(w, 0);
    p.run(1000);
    TEST_ASSERT_TRUE(p.link.connected());
    TEST_ASSERT_EQUAL(1, p.net.probes());
    p.run(BobNet::kFirstTickMs + 35000);   // TICK 1 at 30 s, then one every 10 s
    TEST_ASSERT_EQUAL(4, p.net.world().tick);
    TEST_ASSERT_EQUAL(4, p.life.lastTick);
    TEST_ASSERT_EQUAL(4, p.net.probe(0).last.lastTick);
    TEST_ASSERT_FALSE(p.link.reporting());

    p.lose = true;
    p.run(60000);   // silence for more than two TICKs and 30 s
    TEST_ASSERT_FALSE(p.link.connected());
    p.lose = false;
    p.run(30000);
    TEST_ASSERT_TRUE(p.link.connected());
    TEST_ASSERT_EQUAL(p.net.world().tick, p.life.lastTick);   // caught up
}

// BobNet is switched off and on: the world waits where it was saved, and the probe finds it again.
void test_gateway_restart_resumes_the_world() {
    Pair p;
    World w;
    w.seed = 99;
    w.intervalS = 30;
    p.net.begin(w, 0);
    p.run(BobNet::kFirstTickMs + 65000);
    const World saved = p.net.world();
    TEST_ASSERT_EQUAL(3, p.life.lastTick);

    p.lose = true;
    p.run(120000);   // off for longer than two TICKs and 30 s
    TEST_ASSERT_FALSE(p.link.connected());
    TEST_ASSERT_EQUAL(3, p.life.lastTick);   // no TICKs heard, so no flying

    new (&p.net) BobNet(p.gwRadio);   // back on: an empty probe list, the world from flash
    p.net.begin(saved, p.now);
    p.lose = false;
    p.run(20000);   // found again before the first new TICK
    TEST_ASSERT_TRUE(p.link.connected());
    TEST_ASSERT_EQUAL(1, p.net.probes());
    TEST_ASSERT_EQUAL(1, p.net.probe(0).id.num);
    TEST_ASSERT_EQUAL(3, p.life.lastTick);
    p.run(15000);
    TEST_ASSERT_EQUAL(4, p.life.lastTick);
}

// A probe is switched off while the world runs on: it lives the missed TICKs from its saved flight.
void test_probe_restart_catches_up() {
    Pair p;
    World w;
    w.seed = 99;
    w.intervalS = 30;
    p.net.begin(w, 0);
    p.run(BobNet::kFirstTickMs + 5000);
    const Life saved = p.life;

    p.lose = true;
    p.run(180000);   // six TICKs go by
    new (&p.link) ProbeLink(p.probeRadio);   // boot: nothing but the saved flight
    p.life = saved;
    p.lose = false;
    p.run(20000);
    TEST_ASSERT_TRUE(p.link.connected());
    TEST_ASSERT_EQUAL(p.net.world().tick, p.life.lastTick);
    TEST_ASSERT_EQUAL(p.life.lastTick, p.life.sim.tick());   // born at TICK 0, none skipped
    TEST_ASSERT_EQUAL(p.life.lastTick, p.net.probe(0).last.lastTick);
}

// BobNet numbers each new board once, the probe learns its ID, and the site file uses it.
void test_probe_gets_an_id_and_keeps_it() {
    Pair p;
    World w;
    w.seed = 99;
    w.intervalS = 10;
    p.net.begin(w, 0);
    p.run(BobNet::kFirstTickMs + 15000);
    char id[kIdText];
    idText(p.life.id, id);
    TEST_ASSERT_EQUAL_STRING("SOL-1", id);
    TEST_ASSERT_EQUAL(1, p.net.world().bornCount);   // many reports, one ID

    // A second board gets the next number; after a gateway restart the first keeps its own.
    Report r = {};
    stamp(r, Type::Report, 1);
    static const Mac kOther = {{3, 3, 3, 3, 3, 3}};
    BobNet again(p.gwRadio);
    again.begin(p.net.world(), 0);
    bool named = false;
    again.onReceive(kOther, reinterpret_cast<const uint8_t*>(&r), sizeof r, 0, nullptr, &named);
    TEST_ASSERT_TRUE(named);
    TEST_ASSERT_EQUAL(2, again.probe(0).id.num);
    again.onReceive(kProbe, reinterpret_cast<const uint8_t*>(&r), sizeof r, 0, nullptr, &named);
    TEST_ASSERT_FALSE(named);
    TEST_ASSERT_EQUAL(1, again.probe(1).id.num);

    static Chronicle log;
    log.startWorld(99);
    log.note(p.net.probe(0).mac, p.net.probe(0).last, 0);
    TEST_ASSERT_TRUE(fleetJson(p.net, log, "2.6.3", 0).find("{\"id\":\"SOL-1\",\"name\":\"Bob\"") != std::string::npos);

    p.life.advance(makeTick(1, 100), 3, travel, nullptr);   // a new world: the old ID is gone
    TEST_ASSERT_EQUAL(0, p.life.id.num);
}

// Star codes make the IDs, so no two stars may share one.
void test_star_codes_are_unique() {
    for (int a = 0; a < bobsim::kNumStars; a++)
        for (int b = a + 1; b < bobsim::kNumStars; b++)
            TEST_ASSERT_TRUE(strcmp(bobsim::kStars[a].code, bobsim::kStars[b].code) != 0);
}

void test_a_commanded_event_starts_with_the_next_tick() {
    FakeRadio r;
    BobNet net(r);
    World w;
    w.seed = 5;
    net.begin(w, 0);
    net.startEvent(Event::Anomaly, 6);
    net.tickNow(1);
    TEST_ASSERT_TRUE(net.poll(1));
    TEST_ASSERT_EQUAL((int)Event::Anomaly, net.world().event);
    TEST_ASSERT_EQUAL(6, net.world().eventStar);
    TEST_ASSERT_EQUAL(BobNet::kEventTicks, net.world().eventLeft);
}

// The website file records the flight: departure, arrival and the stars passed through.
void test_fleet_file_records_the_flight() {
    static Chronicle log;
    log.startWorld(99);
    Pair p;
    World w;
    w.seed = 99;
    w.intervalS = 10;
    p.net.begin(w, 0);
    for (int i = 0; i < 40; i++) {
        p.run(5000);
        if (p.net.probes()) log.note(p.net.probe(0).mac, p.net.probe(0).last, 1800000000u + i);
    }
    const Track* t = log.find(kProbe);
    TEST_ASSERT_NOT_NULL(t);
    TEST_ASSERT_TRUE(t->trailLen > 1);
    TEST_ASSERT_EQUAL(0, t->trail[0]);
    const std::string json = fleetJson(p.net, log, "2.6.0", 1800000000u);
    TEST_ASSERT_TRUE(json.find("\"kind\":\"arrival\"") != std::string::npos);
    TEST_ASSERT_TRUE(json.find("\"trail\":[\"Sol\",") != std::string::npos);
    FILE* f = fopen("/tmp/fleet-test.json", "w");
    if (f) {
        fputs(json.c_str(), f);
        fclose(f);
    }
    log.startWorld(100);
    TEST_ASSERT_EQUAL(0, log.entryCount);
}

void test_a_bob_is_born_once_and_again_for_a_copy() {
    Chronicle log;
    Report r = {};
    r.at = 0;
    r.stars = 1;
    r.lastTick = 1;   // the first report after a new world
    r.alive = 1;
    TEST_ASSERT_TRUE(log.isBirth(kProbe, r));
    log.note(kProbe, r, 0);
    TEST_ASSERT_EQUAL((int)Kind::Born, log.entries[0].kind);
    TEST_ASSERT_FALSE(log.isBirth(kProbe, r));
    r.copies = 1;
    TEST_ASSERT_TRUE(log.isBirth(kProbe, r));
    log.note(kProbe, r, 0);
    TEST_ASSERT_FALSE(log.isBirth(kProbe, r));
    Chronicle late;   // a probe that has been flying is not a birth
    r.copies = 0;
    r.at = 6;
    r.stars = 3;
    TEST_ASSERT_FALSE(late.isBirth(kProbe, r));
}

// The daily edition: facts from the reports, one a day, a preview replaced by the evening one.
void test_daily_edition() {
    static Newsroom news;
    news.startWorld(5);
    Pair p;
    World w;
    w.seed = 5;
    w.intervalS = 10;
    p.net.begin(w, 0);
    TEST_ASSERT_FALSE(news.publish(p.net, 20261230, true));   // nobody heard yet
    for (int i = 0; i < 40; i++) {
        p.run(5000);
        if (p.net.probes()) news.note(p.net.probe(0).mac, p.net.probe(0).last);
    }
    TEST_ASSERT_FALSE(news.due(20261230, 17, 18));
    TEST_ASSERT_TRUE(news.due(20261230, 18, 18));
    TEST_ASSERT_TRUE(news.publish(p.net, 20261230, false));
    TEST_ASSERT_TRUE(news.publish(p.net, 20261230, true));
    TEST_ASSERT_EQUAL(1, news.editionCount);
    TEST_ASSERT_FALSE(news.publish(p.net, 20261230, false));   // no preview over the evening one
    TEST_ASSERT_FALSE(news.due(20261230, 23, 18));
    TEST_ASSERT_TRUE(news.editions[0].newStars > 0);
    const Story s = storyOf(news.editions[0]);
    TEST_ASSERT_TRUE(s.log.find("Log, SOL-1.") == 0);
    TEST_ASSERT_TRUE(s.log.find("new star") != std::string::npos);
    TEST_ASSERT_TRUE(news.publish(p.net, 20261231, true));   // a new day starts from zero
    TEST_ASSERT_EQUAL(0, news.editions[1].newStars);
    static Chronicle log;
    const std::string json = fleetJson(p.net, log, "2.6.5", 0, &news);
    TEST_ASSERT_TRUE(json.find("\"editions\":[{\"date\":\"2026-12-31\"") != std::string::npos);
    FILE* f = fopen("/tmp/editions-test.json", "w");
    if (f) {
        fputs(json.c_str(), f);
        fclose(f);
    }
    for (int i = 0; i < 20; i++) news.publish(p.net, 20270101 + i, true);
    TEST_ASSERT_EQUAL(kEditions, news.editionCount);
}

void test_mood_sets_the_tone() {
    TEST_ASSERT_TRUE(toneOf(kCockyMood) == Tone::Cocky);
    TEST_ASSERT_TRUE(toneOf(0) == Tone::Steady);
    TEST_ASSERT_TRUE(toneOf(bobsim::kRetreatMood - 1) == Tone::Gloomy);
    Chronicle log;
    const char name[8] = "Bob";
    log.add(Kind::Arrival, 6, name, nullptr, 100, Tone::Gloomy);
    TEST_ASSERT_TRUE(kindOf(log.entries[0]) == Kind::Arrival);
    TEST_ASSERT_EQUAL((int)Tone::Gloomy, toneIn(log.entries[0]));
    TEST_ASSERT_TRUE(entryText(log.entries[0]).find("Bob") == 0);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_daily_edition);
    RUN_TEST(test_mood_sets_the_tone);
    RUN_TEST(test_life_is_born_then_catches_up);
    RUN_TEST(test_long_flight_survives_and_traits_are_the_probes_own);
    RUN_TEST(test_event_reaches_the_inputs);
    RUN_TEST(test_probe_joins_and_follows_ticks);
    RUN_TEST(test_gateway_restart_resumes_the_world);
    RUN_TEST(test_probe_restart_catches_up);
    RUN_TEST(test_a_commanded_event_starts_with_the_next_tick);
    RUN_TEST(test_fleet_file_records_the_flight);
    RUN_TEST(test_probe_gets_an_id_and_keeps_it);
    RUN_TEST(test_star_codes_are_unique);
    RUN_TEST(test_a_bob_is_born_once_and_again_for_a_copy);
    UNITY_END();
    return 0;
}

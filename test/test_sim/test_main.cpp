// PC tests for the simulator: pio test -e native
#include <unity.h>

#include "BobSim.h"

using namespace bobsim;

void setUp() {}
void tearDown() {}

static Action alwaysExplore(const int8_t*, void*) { return Action::kExplore; }
static Action alwaysTravel(const int8_t*, void*) { return Action::kTravel; }

static int find(const char* name) {
    for (int s = 0; s < kNumStars; s++) {
        const char *a = kStars[s].name, *b = name;
        while (*a && *a == *b) a++, b++;
        if (*a == *b) return s;
    }
    return -1;
}

static Rules calm() {   // no hazards, so nothing is lost by luck
    Rules r;
    r.maxHazard = 0;
    return r;
}

void test_distances_are_the_real_ones() {
    TEST_ASSERT_INT_WITHIN(2, 437, distance(0, find("Alpha Centauri")));
    TEST_ASSERT_INT_WITHIN(2, 1190, distance(0, find("Tau Ceti")));
    TEST_ASSERT_EQUAL(distance(1, 5), distance(5, 1));
}

void test_same_seed_same_world_and_result() {
    Sim a(7), b(7), c(8);
    bool differs = false;
    for (int s = 0; s < kNumStars; s++) {
        TEST_ASSERT_EQUAL(a.system(s).ore, b.system(s).ore);
        differs |= a.system(s).ore != c.system(s).ore;
    }
    TEST_ASSERT_TRUE(differs);
    const Outcome x = run(7, alwaysTravel, nullptr), y = run(7, alwaysTravel, nullptr);
    TEST_ASSERT_EQUAL(x.distance, y.distance);
    TEST_ASSERT_EQUAL(x.ticksAlive, y.ticksAlive);
}

void test_travel_takes_time() {
    Sim sim(1, calm());
    const int hop = sim.nextStar();
    TEST_ASSERT_EQUAL(find("Alpha Centauri"), hop);   // the nearest star to Sol
    sim.step(Action::kTravel);
    TEST_ASSERT_EQUAL(-1, sim.at());
    for (int t = 1; t < 5; t++) sim.step(Action::kReplicate);   // ignored while flying
    TEST_ASSERT_EQUAL(hop, sim.at());
    TEST_ASSERT_EQUAL(2, sim.outcome().starsVisited);
    TEST_ASSERT_EQUAL(0, sim.outcome().blocked);
}

void test_travel_visits_every_star_given_time() {
    Rules r = calm();
    r.ticks = 3000;
    TEST_ASSERT_EQUAL(kNumStars, run(3, alwaysTravel, nullptr, r).starsVisited);
}

void test_replicating_needs_ore_and_time() {
    Rules r = calm();
    r.maxStarOre = 0;
    Sim poor(1, r);
    poor.step(Action::kReplicate);
    TEST_ASSERT_EQUAL(1, poor.outcome().blocked);
    TEST_ASSERT_TRUE(poor.deciding());

    Sim sim(1, calm());
    while (sim.ore() < Rules().replicaOre && !sim.done()) {
        if (sim.deciding()) sim.step(sim.system(sim.from()).ore ? Action::kExplore : Action::kTravel);
        else sim.step(Action::kExplore);
    }
    const int before = sim.ore();
    for (int t = 0; t < Rules().replicaTicks; t++) sim.step(Action::kReplicate);
    TEST_ASSERT_EQUAL(1, sim.outcome().replicas);
    TEST_ASSERT_EQUAL(before - Rules().replicaOre, sim.ore());
}

void test_hazards_can_end_a_run() {
    Rules r;
    r.maxHazard = 100;
    r.startStar = 1;   // Sol is always safe
    int lost = 0;
    for (uint32_t seed = 1; seed <= 20; seed++) {
        const Outcome o = run(seed, alwaysExplore, nullptr, r);
        if (!o.alive) {
            lost++;
            TEST_ASSERT_LESS_THAN(r.ticks, o.ticksAlive);
        }
    }
    TEST_ASSERT_GREATER_THAN(10, lost);
}

void test_inputs() {
    Rules r = calm();
    r.anomalyPercent = 100;
    r.alienPercent = 100;
    Sim sim(5, r);
    int8_t in[kNumInputs];
    sim.inputs(in);
    TEST_ASSERT_EQUAL(0, in[kAnomaly]);   // Sol is quiet
    TEST_ASSERT_EQUAL(0, in[kOre]);
    TEST_ASSERT_EQUAL(0, in[kMood]);
    TEST_ASSERT_EQUAL(0, in[kFear]);
    for (int i = 0; i < kNumTraits; i++) TEST_ASSERT_GREATER_OR_EQUAL(0, in[i]);
    sim.step(Action::kTravel);
    while (sim.at() < 0) sim.step(Action::kExplore);
    sim.inputs(in);
    TEST_ASSERT_EQUAL(kInputOn, in[kAnomaly]);
    TEST_ASSERT_EQUAL(kInputOn, in[kAlien]);
}

void test_ore_input_follows_the_hold() {
    Sim sim(2, calm());
    int8_t in[kNumInputs];
    while (sim.ore() == 0 && !sim.done())
        sim.step(sim.deciding() && !sim.system(sim.from()).ore ? Action::kTravel : Action::kExplore);
    sim.inputs(in);
    TEST_ASSERT_GREATER_THAN(0, sim.ore());
    TEST_ASSERT_EQUAL(sim.ore() * kInputOn / kMaxOre, in[kOre]);
}

void test_mood_and_fear_move_and_fade() {
    Sim sim(1, calm());
    sim.step(Action::kTravel);
    while (sim.at() < 0) sim.step(Action::kExplore);
    TEST_ASSERT_GREATER_THAN(0, sim.mood());   // a new star
    Rules r;
    r.maxHazard = 100;
    r.startStar = 1;
    int8_t in[kNumInputs];
    for (uint32_t seed = 1; seed <= 20; seed++) {
        Sim hurt(seed, r);
        const int8_t ambition = (hurt.inputs(in), in[kAmbition]);
        while (hurt.hull() == kFullHull && !hurt.done()) hurt.step(Action::kExplore);
        if (hurt.done()) continue;
        hurt.inputs(in);
        TEST_ASSERT_GREATER_THAN(0, in[kFear]);
        TEST_ASSERT_LESS_THAN(0, in[kMood]);
        TEST_ASSERT_EQUAL(ambition, in[kAmbition]);   // fixed at birth
    }
    Rules quiet = calm();
    quiet.alienPercent = 100;
    Sim scared(3, quiet);
    scared.step(Action::kTravel);
    while (scared.at() < 0) scared.step(Action::kExplore);
    const int before = scared.fear();
    TEST_ASSERT_GREATER_THAN(0, before);
    for (int t = 0; t < 100; t++) scared.step(Action::kExplore);
    TEST_ASSERT_EQUAL(0, scared.fear());
}

// The first hop from Sol of 200 different probes in one world: how many stars get picked, and how
// far the hop is on average for the probes a test keeps.
template <class Keep>
static int32_t meanFirstHop(Keep keep) {
    int64_t total = 0;
    int n = 0;
    for (uint32_t probe = 1; probe <= 200; probe++) {
        Sim sim(7, calm());
        sim.setPersonality(probe);
        if (!keep(sim)) continue;
        total += distance(0, sim.nextStar());
        n++;
    }
    TEST_ASSERT_GREATER_THAN(0, n);
    return (int32_t)(total / n);
}

void test_inputs_shape_the_destination() {
    bool picked[kNumStars] = {};
    int different = 0;
    for (uint32_t probe = 1; probe <= 200; probe++) {
        Sim sim(7, calm());
        sim.setPersonality(probe);
        const int to = sim.nextStar();
        TEST_ASSERT_NOT_EQUAL(0, to);
        if (!picked[to]) different++;
        picked[to] = true;
    }
    TEST_ASSERT_GREATER_THAN(1, different);   // not all probes head the same way
    // Ego goes further out than brotherhood.
    const int32_t proud = meanFirstHop([](const Sim& s) { return s.trait(kEgo) - s.trait(kBrotherhood) > 64; });
    const int32_t loyal = meanFirstHop([](const Sim& s) { return s.trait(kBrotherhood) - s.trait(kEgo) > 64; });
    TEST_ASSERT_GREATER_THAN(loyal, proud);
}

void test_survey_is_the_promise_until_visited() {
    Sim sim(9, calm());
    for (int s = 1; s < kNumStars; s++) TEST_ASSERT_EQUAL(kStars[s].promise, sim.surveyOre(s));
    const int to = sim.nextStar();
    sim.step(Action::kTravel);
    while (sim.at() < 0) sim.step(Action::kExplore);
    TEST_ASSERT_EQUAL(sim.system(to).ore, sim.surveyOre(to));
}

// Epsilon Eridani, not the nearer Alpha Centauri, is the usual first flight from Sol.
void test_most_probes_head_for_the_survey_list() {
    int picks[kNumStars] = {}, best = 0;
    for (uint32_t probe = 1; probe <= 200; probe++) {
        Sim sim(7, calm());
        sim.setPersonality(probe);
        picks[sim.nextStar()]++;
    }
    for (int s = 0; s < kNumStars; s++)
        if (picks[s] > picks[best]) best = s;
    TEST_ASSERT_EQUAL_STRING("Epsilon Eridani", kStars[best].name);
}

void test_a_reported_event_draws_the_curious() {
    int drawn = 0, curious = 0;
    for (uint32_t probe = 1; probe <= 200; probe++) {
        Sim sim(7, calm());
        sim.setPersonality(probe);
        if (sim.trait(kCuriosity) < 100) continue;
        curious++;
        const int usual = sim.nextStar();
        const int before = sim.appeal(usual);
        sim.setEvent(usual, true, false);
        TEST_ASSERT_GREATER_THAN(before, sim.appeal(usual));
        drawn++;
    }
    TEST_ASSERT_GREATER_THAN(0, curious);
    TEST_ASSERT_EQUAL(curious, drawn);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_distances_are_the_real_ones);
    RUN_TEST(test_same_seed_same_world_and_result);
    RUN_TEST(test_travel_takes_time);
    RUN_TEST(test_travel_visits_every_star_given_time);
    RUN_TEST(test_replicating_needs_ore_and_time);
    RUN_TEST(test_hazards_can_end_a_run);
    RUN_TEST(test_inputs);
    RUN_TEST(test_ore_input_follows_the_hold);
    RUN_TEST(test_mood_and_fear_move_and_fade);
    RUN_TEST(test_inputs_shape_the_destination);
    RUN_TEST(test_survey_is_the_promise_until_visited);
    RUN_TEST(test_most_probes_head_for_the_survey_list);
    RUN_TEST(test_a_reported_event_draws_the_curious);
    return UNITY_END();
}

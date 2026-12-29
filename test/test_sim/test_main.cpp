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

void test_a_full_tank_can_reach_every_star() {
    bool seen[kNumStars] = {true};
    for (int pass = 0; pass < kNumStars; pass++)
        for (int a = 0; a < kNumStars; a++)
            for (int b = 0; b < kNumStars; b++)
                if (seen[a] && fuelFor(a, b, Rules()) <= kFullTank) seen[b] = true;
    for (int s = 0; s < kNumStars; s++) TEST_ASSERT_TRUE(seen[s]);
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

void test_travel_takes_time_and_fuel() {
    Sim sim(1, calm());
    const int hop = sim.nextHop();
    TEST_ASSERT_EQUAL(find("Alpha Centauri"), hop);   // the nearest star to Sol
    sim.step(Action::kTravel);
    TEST_ASSERT_EQUAL(-1, sim.at());
    TEST_ASSERT_EQUAL(kFullTank - 18, sim.fuel());    // 4.37 ly at 4 fuel each, rounded up
    for (int t = 1; t < 5; t++) sim.step(Action::kReplicate);   // ignored while flying
    TEST_ASSERT_EQUAL(hop, sim.at());
    TEST_ASSERT_EQUAL(2, sim.outcome().starsVisited);
    TEST_ASSERT_EQUAL(0, sim.outcome().blocked);
}

void test_travel_visits_every_star_given_time() {
    Rules r = calm();
    r.ticks = 3000;
    // Always choosing travel is enough: a trip without the fuel for it becomes a TICK of refuelling.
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
    TEST_ASSERT_EQUAL(0, in[kSpare1]);
    TEST_ASSERT_EQUAL(0, in[kSpare2]);
    for (int i = 0; i < kNumTraits; i++) TEST_ASSERT_GREATER_OR_EQUAL(0, in[i]);
    sim.step(Action::kTravel);
    while (sim.at() < 0) sim.step(Action::kExplore);
    sim.inputs(in);
    TEST_ASSERT_EQUAL(kInputOn, in[kAnomaly]);
    TEST_ASSERT_EQUAL(kInputOn, in[kAlien]);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_distances_are_the_real_ones);
    RUN_TEST(test_a_full_tank_can_reach_every_star);
    RUN_TEST(test_same_seed_same_world_and_result);
    RUN_TEST(test_travel_takes_time_and_fuel);
    RUN_TEST(test_travel_visits_every_star_given_time);
    RUN_TEST(test_replicating_needs_ore_and_time);
    RUN_TEST(test_hazards_can_end_a_run);
    RUN_TEST(test_inputs);
    return UNITY_END();
}

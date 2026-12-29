// PC tests for the probe brain: pio test -e native
#include <unity.h>

#include "BobBrain.h"

using namespace bobsim;

void setUp() {}
void tearDown() {}

void test_highest_output_wins() {
    TEST_ASSERT_EQUAL(81, Brain::kParams);
    BrainGenome g = {};
    const int8_t in[kNumInputs] = {};
    TEST_ASSERT_EQUAL((int)Action::kExplore, (int)think(g, in));   // a tie goes to the first
    Brain::outBias(g, 2) = 1;
    TEST_ASSERT_EQUAL((int)Action::kReplicate, (int)think(g, in));
    Brain::outBias(g, 1) = 2;
    TEST_ASSERT_EQUAL((int)Action::kTravel, (int)think(g, in));
}

void test_points_follow_personality() {
    Outcome o;
    o.replicas = 2;
    o.starsVisited = 4;
    o.ticksAlive = 240;
    Score same;
    same.byPersonality = false;
    TEST_ASSERT_EQUAL(2 * 10 + 3 * 3 + 24, points(o, same));
    TEST_ASSERT_EQUAL(2 * 2 + 3 * 1 + 24, points(o, Score()));   // no ambition, no curiosity
    o.ambition = 127;
    o.curiosity = 127;
    TEST_ASSERT_EQUAL(2 * 20 + 3 * 6 + 24, points(o, Score()));
}

void test_training_improves_and_repeats() {
    Training t;
    t.count = 16;
    int32_t scores[2];
    for (int r = 0; r < 2; r++) {
        neuroevo::Rng rng(1);
        BrainEvolution evo(fitness, &t, rng, randomBrain);
        useBigStepsWhenStuck(evo);
        evo.init();
        const int32_t start = evo.champion().fitness;
        for (int g = 0; g < 50; g++) evo.step();
        TEST_ASSERT_GREATER_THAN(start, evo.champion().fitness);
        TEST_ASSERT_EQUAL(evo.champion().fitness, fitness(evo.champion(), &t));
        scores[r] = evo.champion().fitness;
    }
    TEST_ASSERT_EQUAL(scores[0], scores[1]);   // same seeds, same result
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_highest_output_wins);
    RUN_TEST(test_points_follow_personality);
    RUN_TEST(test_training_improves_and_repeats);
    return UNITY_END();
}

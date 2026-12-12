#include <unity.h>
#include "sweep.h"

void setUp() {}
void tearDown() {}

// ---- sweep ----
void test_sweep_angle_wraps() {
    TEST_ASSERT_EQUAL_UINT8(0, sweepAngleAt(0));
    TEST_ASSERT_EQUAL_UINT8(64, sweepAngleAt(1000));
    TEST_ASSERT_EQUAL_UINT8(0, sweepAngleAt(4000));
    uint8_t a = sweepAngleAt(0xFFFFFFFFu);
    TEST_ASSERT_TRUE(a < 256);
}

void test_trail_level() {
    TEST_ASSERT_EQUAL_UINT8(255, trailLevel(100, 100));
    TEST_ASSERT_UINT8_WITHIN(2, 127, trailLevel(68, 100));
    TEST_ASSERT_EQUAL_UINT8(0, trailLevel(36, 100));
    TEST_ASSERT_EQUAL_UINT8(0, trailLevel(101, 100));
    TEST_ASSERT_TRUE(trailLevel(250, 10) > 0);
}

void test_heart_level() {
    TEST_ASSERT_EQUAL_UINT8(255, heartLevel(60));
    TEST_ASSERT_EQUAL_UINT8(200, heartLevel(300));
    TEST_ASSERT_EQUAL_UINT8(HEART_REST, heartLevel(2000));
    TEST_ASSERT_EQUAL_UINT8(255, heartLevel(4060));          // repeats every turn
    TEST_ASSERT_TRUE(heartLevel(0xFFFFFFFFu) >= HEART_REST); // no crash at rollover
    for (uint32_t ms = 0; ms < 4000; ms += 7) TEST_ASSERT_TRUE(heartLevel(ms) >= HEART_REST);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_sweep_angle_wraps);
    RUN_TEST(test_trail_level);
    RUN_TEST(test_heart_level);
    return UNITY_END();
}

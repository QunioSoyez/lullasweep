#include <unity.h>
#include "sweep.h"
#include "blips.h"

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

// ---- blips ----
void test_sweep_crossed() {
    TEST_ASSERT_TRUE(sweepCrossed(99, 100, 100));
    TEST_ASSERT_FALSE(sweepCrossed(100, 101, 100));   // start excluded
    TEST_ASSERT_FALSE(sweepCrossed(10, 10, 10));      // no movement
    TEST_ASSERT_TRUE(sweepCrossed(250, 5, 2));        // across the wrap
    TEST_ASSERT_TRUE(sweepCrossed(250, 5, 5));
    TEST_ASSERT_TRUE(sweepCrossed(250, 5, 255));
    TEST_ASSERT_FALSE(sweepCrossed(250, 5, 249));
    TEST_ASSERT_FALSE(sweepCrossed(250, 5, 6));
}

void test_blip_lights_on_cross() {
    BlipField f(1);
    const uint8_t a = f.blips()[0].angle;
    TEST_ASSERT_EQUAL_UINT8(0, f.blips()[0].level);
    f.update((uint8_t)(a - 1), a, 16);
    TEST_ASSERT_EQUAL_UINT8(255, f.blips()[0].level);
}

void test_blip_fades_within_rotation() {
    BlipField f(2);
    const uint8_t a = f.blips()[0].angle;
    f.update((uint8_t)(a - 1), a, 16);
    for (uint32_t t = 0; t < 2000; t += 16) f.update(a, a, 16);   // sweep parked: no new crosses
    TEST_ASSERT_UINT8_WITHIN(10, 127, f.blips()[0].level);
    for (uint32_t t = 2000; t < 4000 + 16; t += 16) f.update(a, a, 16);
    TEST_ASSERT_EQUAL_UINT8(0, f.blips()[0].level);
}

void test_blip_count_max_4() {
    BlipField f(3);
    TEST_ASSERT_EQUAL(4, (int)f.count());
    TEST_ASSERT_TRUE(f.count() <= BLIP_MAX);
}

void test_blip_radius_bounds() {
    BlipField f(4);
    for (int i = 0; i < 1000; ++i) {
        f.update(0, 128, 16);   // two half-turns light every blip
        f.update(128, 0, 16);
        f.update(0, 0, BLIP_FADE_MS);  // fade all out -> respawn
        for (size_t b = 0; b < f.count(); ++b) {
            TEST_ASSERT_TRUE(f.blips()[b].radius >= BLIP_R_MIN);
            TEST_ASSERT_TRUE(f.blips()[b].radius <= BLIP_R_MAX);
        }
    }
}

void test_blip_cross_at_wrap() {
    BlipField f(5);
    // a multi-step sweep jump (as at a slow frame) still lights a blip it passes over
    const uint8_t a = f.blips()[1].angle;
    const uint8_t prev = (uint8_t)(a - 7);
    const uint8_t now = (uint8_t)(a + 3);
    f.update(prev, now, 16);
    TEST_ASSERT_EQUAL_UINT8(255, f.blips()[1].level);
}

void test_blip_unlit_does_not_fade_or_move() {
    BlipField f(6);
    const Blip before = f.blips()[2];
    const uint8_t park = (uint8_t)(before.angle + 128);  // far from it, sweep not moving
    f.update(park, park, 60000);
    TEST_ASSERT_EQUAL_UINT8(before.angle, f.blips()[2].angle);
    TEST_ASSERT_EQUAL_UINT8(0, f.blips()[2].level);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_sweep_angle_wraps);
    RUN_TEST(test_trail_level);
    RUN_TEST(test_heart_level);
    RUN_TEST(test_sweep_crossed);
    RUN_TEST(test_blip_lights_on_cross);
    RUN_TEST(test_blip_fades_within_rotation);
    RUN_TEST(test_blip_count_max_4);
    RUN_TEST(test_blip_radius_bounds);
    RUN_TEST(test_blip_cross_at_wrap);
    RUN_TEST(test_blip_unlit_does_not_fade_or_move);
    return UNITY_END();
}

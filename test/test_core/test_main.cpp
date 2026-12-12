#include <unity.h>
#include "sweep.h"
#include "blips.h"
#include "loadout.h"
#include "messages.h"
#include "shuffle_bag.h"
#include "text_wrap.h"
#include "tap_edge.h"
#include "clock_fmt.h"
#include "backlight.h"
#include "led_color.h"

#include <string.h>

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

// ---- shuffle bag ----
void test_bag_no_repeat_in_cycle() {
    ShuffleBag bag(30, 7);
    bool seen[30] = {};
    for (int i = 0; i < 30; ++i) {
        size_t v = bag.next();
        TEST_ASSERT_TRUE(v < 30);
        TEST_ASSERT_FALSE(seen[v]);
        seen[v] = true;
    }
}

void test_bag_no_repeat_across_refill() {
    ShuffleBag bag(30, 8);
    size_t last = bag.next();
    for (int i = 1; i < 30 * 50; ++i) {
        size_t v = bag.next();
        if (i % 30 == 0) TEST_ASSERT_NOT_EQUAL(last, v);
        last = v;
    }
}

// ---- loadout ----
void test_loadout_phases() {
    Loadout l;
    TEST_ASSERT_TRUE(l.tap(0));
    TEST_ASSERT_EQUAL(LoadoutPhase::Smoke, l.phase(500));
    TEST_ASSERT_EQUAL(LoadoutPhase::Drop, l.phase(1500));
    TEST_ASSERT_EQUAL(LoadoutPhase::Open, l.phase(2000));
    TEST_ASSERT_EQUAL(LoadoutPhase::Card, l.phase(2500));
    TEST_ASSERT_EQUAL_UINT32(200, l.phaseElapsed(2500));
    TEST_ASSERT_EQUAL(LoadoutPhase::Idle, l.phase(8400));
}

void test_loadout_ignores_early_tap() {
    Loadout l;
    l.tap(0);
    TEST_ASSERT_FALSE(l.tap(300));          // during smoke
    TEST_ASSERT_FALSE(l.tap(1500));         // during drop
    TEST_ASSERT_FALSE(l.tap(2000));         // during open
    TEST_ASSERT_EQUAL(LoadoutPhase::Card, l.phase(2500));  // same run, same timeline
}

void test_loadout_dismiss_card() {
    Loadout l;
    l.tap(0);
    TEST_ASSERT_EQUAL(LoadoutPhase::Card, l.phase(3000));
    TEST_ASSERT_FALSE(l.tap(3000));         // dismiss, doesn't start a new drop
    TEST_ASSERT_EQUAL(LoadoutPhase::Idle, l.phase(3001));
    TEST_ASSERT_TRUE(l.tap(3100));          // next tap starts a new drop
    TEST_ASSERT_EQUAL(LoadoutPhase::Smoke, l.phase(3200));
}

void test_loadout_tap_after_auto_return() {
    Loadout l;
    l.tap(0);
    TEST_ASSERT_TRUE(l.tap(9000));          // card timed out at 8300, so this is a new drop
    TEST_ASSERT_EQUAL(LoadoutPhase::Smoke, l.phase(9100));
}

void test_loadout_rollover() {
    Loadout l;
    const uint32_t t0 = 0xFFFFF000u;
    l.tap(t0);
    TEST_ASSERT_EQUAL(LoadoutPhase::Card, l.phase(t0 + 5000));   // wraps past 0
    TEST_ASSERT_EQUAL(LoadoutPhase::Idle, l.phase(t0 + 8400));
}

// ---- text wrap ----
void test_wrap_basic() {
    auto lines = wrapLines("  You've got   this queen ", 10);
    TEST_ASSERT_EQUAL(2, (int)lines.size());
    TEST_ASSERT_EQUAL_STRING("You've got", lines[0].c_str());
    TEST_ASSERT_EQUAL_STRING("this queen", lines[1].c_str());
    TEST_ASSERT_EQUAL(0, (int)wrapLines("", 10).size());
}

void test_wrap_long_word() {
    auto lines = wrapLines("hi abcdefghijklmnop", 5);
    TEST_ASSERT_EQUAL(5, (int)lines.size());
    TEST_ASSERT_EQUAL_STRING("hi", lines[0].c_str());
    TEST_ASSERT_EQUAL_STRING("abcde", lines[1].c_str());
    TEST_ASSERT_EQUAL_STRING("fghij", lines[2].c_str());
    TEST_ASSERT_EQUAL_STRING("klmno", lines[3].c_str());
    TEST_ASSERT_EQUAL_STRING("p", lines[4].c_str());
}

// ---- messages ----
void test_messages_fit() {
    TEST_ASSERT_TRUE(MESSAGE_COUNT >= 30);
    for (size_t i = 0; i < MESSAGE_COUNT; ++i) {
        const char* m = MESSAGES[i];
        TEST_ASSERT_TRUE_MESSAGE(strlen(m) > 0, "empty message");
        for (const char* c = m; *c; ++c) {
            TEST_ASSERT_TRUE_MESSAGE(*c >= 32 && *c <= 126, m);
        }
        TEST_ASSERT_TRUE_MESSAGE(wrapLines(m, MESSAGE_LINE_CHARS).size() <= MESSAGE_MAX_LINES, m);
    }
}

// ---- tap edge ----
void test_tap_fires_once_per_press() {
    TapEdge t;
    TEST_ASSERT_FALSE(t.update(false, 0));
    TEST_ASSERT_TRUE(t.update(true, 10));             // press edge
    for (uint32_t ms = 20; ms < 2000; ms += 10) TEST_ASSERT_FALSE(t.update(true, ms));  // held
}

void test_tap_release_bounce_ignored() {
    TapEdge t;
    TEST_ASSERT_TRUE(t.update(true, 0));
    TEST_ASSERT_FALSE(t.update(false, 100));          // brief lift (resistive jitter)
    TEST_ASSERT_FALSE(t.update(false, 130));
    TEST_ASSERT_FALSE(t.update(true, 140));           // < 50 ms released: same press
    TEST_ASSERT_FALSE(t.update(false, 200));
    TEST_ASSERT_FALSE(t.update(false, 249));
    TEST_ASSERT_TRUE(t.update(true, 260));            // released >= 50 ms: new tap
}

void test_tap_spam() {
    TapEdge t;
    int taps = 0;
    for (int i = 0; i < 20; ++i) {                    // 20 taps: 60 ms down, 60 ms up
        const uint32_t base = i * 120;
        for (uint32_t ms = 0; ms < 60; ms += 10) taps += t.update(true, base + ms);
        for (uint32_t ms = 60; ms < 120; ms += 10) taps += t.update(false, base + ms);
    }
    TEST_ASSERT_EQUAL_INT(20, taps);
}

void test_tap_rollover() {
    TapEdge t;
    TEST_ASSERT_TRUE(t.update(true, 0xFFFFFFE0u));
    TEST_ASSERT_FALSE(t.update(false, 0xFFFFFFF0u));
    TEST_ASSERT_FALSE(t.update(false, 0x00000010u));  // 32 ms after release, across the wrap
    TEST_ASSERT_FALSE(t.update(false, 0x00000030u));   // 64 ms released: re-armed, no tap yet
    TEST_ASSERT_TRUE(t.update(true, 0x00000040u));    // 80 ms released: new tap
}

// ---- clock ----
void test_format_clock() {
    TEST_ASSERT_EQUAL_STRING("12:00", formatClock(0, 0).c_str());
    TEST_ASSERT_EQUAL_STRING("1:05", formatClock(1, 5).c_str());
    TEST_ASSERT_EQUAL_STRING("12:30", formatClock(12, 30).c_str());
    TEST_ASSERT_EQUAL_STRING("11:59", formatClock(23, 59).c_str());
    TEST_ASSERT_EQUAL_STRING("9:41", formatClock(9, 41).c_str());
}

// ---- Backlight (clock-based dim) ----
void test_backlight_target_day_night(void) {
    TEST_ASSERT_EQUAL_UINT8(BL_NIGHT, backlightTarget(true, 22, 0));   // night starts 22:00
    TEST_ASSERT_EQUAL_UINT8(BL_DAY,   backlightTarget(true, 21, 59));
    TEST_ASSERT_EQUAL_UINT8(BL_NIGHT, backlightTarget(true, 0, 0));    // across midnight
    TEST_ASSERT_EQUAL_UINT8(BL_NIGHT, backlightTarget(true, 6, 59));
    TEST_ASSERT_EQUAL_UINT8(BL_DAY,   backlightTarget(true, 7, 0));    // day starts 7:00
    TEST_ASSERT_EQUAL_UINT8(BL_DAY,   backlightTarget(true, 12, 30));
}

void test_backlight_target_unsynced_is_day(void) {
    TEST_ASSERT_EQUAL_UINT8(BL_DAY, backlightTarget(false, 23, 0));
    TEST_ASSERT_EQUAL_UINT8(BL_DAY, backlightTarget(false, 3, 0));
}

void test_backlight_ramp_rate_limit(void) {
    BacklightRamp r(BL_DAY);
    // at most 2 duty steps per 20 ms
    TEST_ASSERT_EQUAL_UINT8(BL_DAY - 2, r.update(BL_NIGHT, 20));
    TEST_ASSERT_EQUAL_UINT8(BL_DAY - 2, r.update(BL_NIGHT, 5));   // 5 ms: not a full step yet
    TEST_ASSERT_EQUAL_UINT8(BL_DAY - 3, r.update(BL_NIGHT, 5));   // 10 ms accumulated -> 1 step
    // a long gap can't jump past the target
    TEST_ASSERT_EQUAL_UINT8(BL_NIGHT, r.update(BL_NIGHT, 60000));
}

void test_backlight_ramp_settles_both_ways(void) {
    BacklightRamp r(BL_DAY);
    uint8_t d = 0;
    for (int i = 0; i < 200; ++i) d = r.update(BL_NIGHT, 20);   // 4 s
    TEST_ASSERT_EQUAL_UINT8(BL_NIGHT, d);
    for (int i = 0; i < 200; ++i) d = r.update(BL_DAY, 20);
    TEST_ASSERT_EQUAL_UINT8(BL_DAY, d);
    TEST_ASSERT_EQUAL_UINT8(BL_DAY, r.update(BL_DAY, 20));      // stays put at target
}

// ---- Pink LED ----
void test_led_pink_full(void) {
    LedRgb c = pinkLed(255, 255);
    TEST_ASSERT_EQUAL_UINT8(255, c.r);
    TEST_ASSERT_EQUAL_UINT8(0, c.g);
    TEST_ASSERT_UINT8_WITHIN(1, 89, c.b);   // ~35% of red
}

void test_led_off_at_zero(void) {
    LedRgb c = pinkLed(0, 255);
    TEST_ASSERT_EQUAL_UINT8(0, c.r);
    TEST_ASSERT_EQUAL_UINT8(0, c.b);
}

void test_led_dims_with_backlight(void) {
    LedRgb c = pinkLed(255, BL_NIGHT);      // night: LED tops out at the backlight level
    TEST_ASSERT_EQUAL_UINT8(BL_NIGHT, c.r);
    TEST_ASSERT_UINT8_WITHIN(1, 14, c.b);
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
    RUN_TEST(test_bag_no_repeat_in_cycle);
    RUN_TEST(test_bag_no_repeat_across_refill);
    RUN_TEST(test_loadout_phases);
    RUN_TEST(test_loadout_ignores_early_tap);
    RUN_TEST(test_loadout_dismiss_card);
    RUN_TEST(test_loadout_tap_after_auto_return);
    RUN_TEST(test_loadout_rollover);
    RUN_TEST(test_wrap_basic);
    RUN_TEST(test_wrap_long_word);
    RUN_TEST(test_messages_fit);
    RUN_TEST(test_tap_fires_once_per_press);
    RUN_TEST(test_tap_release_bounce_ignored);
    RUN_TEST(test_tap_spam);
    RUN_TEST(test_tap_rollover);
    RUN_TEST(test_format_clock);
    RUN_TEST(test_backlight_target_day_night);
    RUN_TEST(test_backlight_target_unsynced_is_day);
    RUN_TEST(test_backlight_ramp_rate_limit);
    RUN_TEST(test_backlight_ramp_settles_both_ways);
    RUN_TEST(test_led_pink_full);
    RUN_TEST(test_led_off_at_zero);
    RUN_TEST(test_led_dims_with_backlight);
    return UNITY_END();
}

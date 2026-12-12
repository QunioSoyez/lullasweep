#pragma once
#include <stdint.h>

// Radar sweep math. Angles are 0-255 for a full turn, 0 = straight up, clockwise.

// Sweep angle at time ms (one turn every SWEEP_PERIOD_MS). Safe across millis() rollover
// in the sense that it only depends on ms itself; callers should not subtract times here.
uint8_t sweepAngleAt(uint32_t ms);

// Trail brightness for a pixel at pixelAngle when the sweep is at sweepAngle:
// 255 right at the sweep, fading linearly to 0 at 64 units (90 deg) behind it, 0 ahead of it.
uint8_t trailLevel(uint8_t pixelAngle, uint8_t sweepAngle);

// Center heart brightness at time ms: a "lub-dub" double thump each time the sweep
// passes 12 o'clock (peaks 255 at 60 ms and 200 at 300 ms into each turn), resting at
// HEART_REST otherwise. Never below HEART_REST.
uint8_t heartLevel(uint32_t ms);

constexpr uint8_t HEART_REST = 80;
constexpr uint32_t SWEEP_PERIOD_MS = 4000;
constexpr uint8_t TRAIL_LENGTH = 64;

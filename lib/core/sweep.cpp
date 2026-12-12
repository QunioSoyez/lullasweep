#include "sweep.h"

uint8_t sweepAngleAt(uint32_t ms) {
    return (uint8_t)((ms % SWEEP_PERIOD_MS) * 256u / SWEEP_PERIOD_MS);
}

uint8_t trailLevel(uint8_t pixelAngle, uint8_t sweepAngle) {
    uint8_t behind = (uint8_t)(sweepAngle - pixelAngle);  // wraps naturally at 256
    if (behind >= TRAIL_LENGTH) return 0;
    return (uint8_t)(255 - (uint16_t)behind * 255 / TRAIL_LENGTH);
}

namespace {
// Triangle bump centred at c (ms), half-width hw, rising from HEART_REST to peak.
uint8_t bump(uint32_t p, uint32_t c, uint32_t hw, uint8_t peak) {
    uint32_t d = p > c ? p - c : c - p;
    if (d >= hw) return HEART_REST;
    return (uint8_t)(HEART_REST + (uint32_t)(peak - HEART_REST) * (hw - d) / hw);
}
}  // namespace

uint8_t heartLevel(uint32_t ms) {
    const uint32_t p = ms % SWEEP_PERIOD_MS;
    const uint8_t a = bump(p, 60, 60, 255);   // lub
    const uint8_t b = bump(p, 300, 60, 200);  // dub
    return a > b ? a : b;
}

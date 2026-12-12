#pragma once
#include <stdint.h>

// Clock-based backlight dimming (the CYD's light sensor can't see out of the case).
// Night 22:00-7:00 -> BL_NIGHT, otherwise BL_DAY. Until the clock syncs: BL_DAY.
constexpr uint8_t BL_DAY = 255;
constexpr uint8_t BL_NIGHT = 40;
constexpr int BL_NIGHT_START_MIN = 22 * 60;  // 22:00
constexpr int BL_NIGHT_END_MIN = 7 * 60;     // 7:00

uint8_t backlightTarget(bool timeKnown, int hour24, int minute);

// Moves the duty toward the target by at most 1 step per 10 ms (2 per 20 ms),
// so day <-> night fades over about 2 s instead of snapping.
class BacklightRamp {
 public:
  explicit BacklightRamp(uint8_t start = BL_DAY) : duty_(start) {}
  uint8_t update(uint8_t target, uint32_t dtMs);
  uint8_t duty() const { return duty_; }

 private:
  uint8_t duty_;
  uint32_t accMs_ = 0;
};

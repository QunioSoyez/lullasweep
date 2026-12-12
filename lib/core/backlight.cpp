#include "backlight.h"

namespace {
constexpr uint32_t MS_PER_STEP = 10;
}

uint8_t backlightTarget(bool timeKnown, int hour24, int minute) {
  if (!timeKnown) return BL_DAY;
  const int m = hour24 * 60 + minute;
  const bool night = (m >= BL_NIGHT_START_MIN) || (m < BL_NIGHT_END_MIN);
  return night ? BL_NIGHT : BL_DAY;
}

uint8_t BacklightRamp::update(uint8_t target, uint32_t dtMs) {
  if (duty_ == target) {
    accMs_ = 0;
    return duty_;
  }
  accMs_ += dtMs;
  uint32_t steps = accMs_ / MS_PER_STEP;
  accMs_ %= MS_PER_STEP;
  const uint32_t gap = duty_ > target ? duty_ - target : target - duty_;
  if (steps > gap) steps = gap;
  duty_ = duty_ > target ? duty_ - steps : duty_ + steps;
  return duty_;
}

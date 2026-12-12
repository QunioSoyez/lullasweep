#pragma once
#include <stdint.h>

struct LedRgb {
  uint8_t r, g, b;
};

// Soft pink for the RGB LED: red = level scaled by the backlight duty (so it dims at
// night with the screen), blue ~35% of red, green off. 0 = off, 255 = full.
LedRgb pinkLed(uint8_t level, uint8_t backlightDuty);

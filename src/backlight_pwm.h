#pragma once
#include <stdint.h>

// Backlight PWM on GPIO21 (TFT_BL). Call backlightBegin() after displayBegin():
// tft.init() drives the pin HIGH, and this takes it over with LEDC.
void backlightBegin();
void backlightSet(uint8_t duty);  // 0 = off, 255 = full

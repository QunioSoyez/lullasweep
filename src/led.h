#pragma once
#include "led_color.h"

// CYD RGB LED, active LOW: R=GPIO4, G=GPIO16, B=GPIO17. Red and blue on LEDC PWM,
// green held off.
void ledBegin();
void ledSet(const LedRgb& c);

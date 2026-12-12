#include "backlight_pwm.h"

#include <Arduino.h>

namespace {
constexpr uint8_t BL_PIN = 21;
constexpr uint8_t BL_CHANNEL = 7;  // LEDC channel; leaves 0-2 free for the RGB LED
constexpr uint32_t BL_FREQ = 5000;
constexpr uint8_t BL_BITS = 8;
uint8_t lastDuty = 0;
}  // namespace

void backlightBegin() {
  ledcSetup(BL_CHANNEL, BL_FREQ, BL_BITS);
  ledcAttachPin(BL_PIN, BL_CHANNEL);
  lastDuty = 255;
  ledcWrite(BL_CHANNEL, lastDuty);
}

void backlightSet(uint8_t duty) {
  if (duty == lastDuty) return;
  lastDuty = duty;
  ledcWrite(BL_CHANNEL, duty);
}

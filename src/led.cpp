#include "led.h"

#include <Arduino.h>

namespace {
constexpr uint8_t PIN_R = 4, PIN_G = 16, PIN_B = 17;
constexpr uint8_t CH_R = 0, CH_B = 1;  // backlight uses channel 7
constexpr uint32_t FREQ = 5000;
constexpr uint8_t BITS = 8;
LedRgb last = {1, 1, 1};  // forces the first write

void writeInverted(uint8_t ch, uint8_t v) { ledcWrite(ch, 255 - v); }  // active LOW
}  // namespace

void ledBegin() {
  pinMode(PIN_G, OUTPUT);
  digitalWrite(PIN_G, HIGH);  // green off
  ledcSetup(CH_R, FREQ, BITS);
  ledcAttachPin(PIN_R, CH_R);
  ledcSetup(CH_B, FREQ, BITS);
  ledcAttachPin(PIN_B, CH_B);
  ledSet({0, 0, 0});
}

void ledSet(const LedRgb& c) {
  if (c.r != last.r) writeInverted(CH_R, c.r);
  if (c.b != last.b) writeInverted(CH_B, c.b);
  last = c;
}

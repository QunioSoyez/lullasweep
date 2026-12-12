#include "led_color.h"

LedRgb pinkLed(uint8_t level, uint8_t backlightDuty) {
  const uint8_t r = (uint16_t)level * backlightDuty / 255;
  const uint8_t b = (uint16_t)r * 35 / 100;
  return {r, 0, b};
}

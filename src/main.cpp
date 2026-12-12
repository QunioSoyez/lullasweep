#include <Arduino.h>

#include "display.h"
#include "radar_scene.h"

namespace {
constexpr uint32_t SPLASH_MS = 3000;

uint32_t statStartMs = 0;
uint32_t frames = 0;
uint64_t drawUsSum = 0;
uint64_t frameUsSum = 0;
}  // namespace

void setup() {
  Serial.begin(115200);
  displayBegin();
  displaySplash();
  delay(SPLASH_MS);
  statStartMs = millis();
}

void loop() {
  const uint32_t t0 = micros();
  const uint32_t now = millis();
  drawUsSum += displayFrame(radarDrawBand, now);
  frameUsSum += micros() - t0;
  ++frames;

  if (now - statStartMs >= 1000) {
    Serial.printf("FPS: %lu  draw: %lu us  frame: %lu us  free heap: %lu\n",
                  (unsigned long)frames, (unsigned long)(drawUsSum / frames),
                  (unsigned long)(frameUsSum / frames), (unsigned long)ESP.getFreeHeap());
    frames = 0;
    drawUsSum = frameUsSum = 0;
    statStartMs = now;
  }
}

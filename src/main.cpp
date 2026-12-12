#include <Arduino.h>

#include "blips.h"
#include "display.h"
#include "radar_scene.h"
#include "sweep.h"

namespace {
constexpr uint32_t SPLASH_MS = 3000;

uint32_t statStartMs = 0;
uint32_t frames = 0;
uint64_t drawUsSum = 0;
uint64_t frameUsSum = 0;

BlipField* blips = nullptr;
uint8_t prevSweep = 0;
uint32_t prevMs = 0;
}  // namespace

void setup() {
  Serial.begin(115200);
  displayBegin();
  displaySplash();
  delay(SPLASH_MS);

  static BlipField field(esp_random());
  blips = &field;
  radarSetBlips(blips->blips(), blips->count());
  prevMs = millis();
  prevSweep = sweepAngleAt(prevMs);
  statStartMs = prevMs;
}

void loop() {
  const uint32_t t0 = micros();
  const uint32_t now = millis();
  const uint8_t sweep = sweepAngleAt(now);
  blips->update(prevSweep, sweep, now - prevMs);  // unsigned: safe across millis() rollover
  prevSweep = sweep;
  prevMs = now;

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

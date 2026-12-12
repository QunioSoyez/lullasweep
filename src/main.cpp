#include <Arduino.h>

#include "backlight.h"
#include "backlight_pwm.h"
#include "blips.h"
#include "clock_fmt.h"
#include "display.h"
#include "led.h"
#include "led_color.h"
#include "loadout.h"
#include "loadout_scene.h"
#include "net.h"
#include "messages.h"
#include "radar_scene.h"
#include "shuffle_bag.h"
#include "sweep.h"
#include "touch.h"

namespace {
constexpr uint32_t SPLASH_MS = 3000;

uint32_t statStartMs = 0;
uint32_t frames = 0;
uint64_t drawUsSum = 0;
uint64_t frameUsSum = 0;

BacklightRamp blRamp(BL_DAY);

BlipField* blips = nullptr;
uint8_t prevSweep = 0;
uint32_t prevMs = 0;

Loadout loadout;
ShuffleBag* bag = nullptr;
LoadoutPhase phase = LoadoutPhase::Idle;
uint32_t phaseElapsed = 0;

void loadoutBand(TFT_eSprite& band, int y0, uint32_t nowMs) {
  loadoutDrawBand(band, y0, nowMs, phase, phaseElapsed);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  displayBegin();
  backlightBegin();
  ledBegin();
  displaySplash();
  netBegin();  // Wi-Fi connects in the background during the splash
  delay(SPLASH_MS);

  touchBegin();
  static BlipField field(esp_random());
  blips = &field;
  static ShuffleBag messageBag(MESSAGE_COUNT, esp_random());
  bag = &messageBag;
  radarSetBlips(blips->blips(), blips->count());
  prevMs = millis();
  prevSweep = sweepAngleAt(prevMs);
  statStartMs = prevMs;
}

void loop() {
  const uint32_t t0 = micros();
  const uint32_t now = millis();
  const uint32_t dtMs = now - prevMs;  // unsigned: safe across millis() rollover
  const uint8_t sweep = sweepAngleAt(now);
  blips->update(prevSweep, sweep, dtMs);
  prevSweep = sweep;
  prevMs = now;

  netLoop();
  int hour24 = 0, minute = 0;
  const bool timeKnown = netTime(hour24, minute);
  radarSetClock(timeKnown ? formatClock(hour24, minute).c_str() : "");
  // Dim 22:00-7:00, full brightness by day (and until the clock syncs); fades over ~2 s.
  const uint8_t blDuty = blRamp.update(backlightTarget(timeKnown, hour24, minute), dtMs);
  backlightSet(blDuty);
  // Pink LED beats with the center heart, dimmed along with the screen at night.
  ledSet(pinkLed(heartLevel(now), blDuty));

  // Tap: Idle starts a drop, the card dismisses, smoke/drop/open ignore it.
  if (touchTapped() && loadout.tap(now)) {
    const size_t msg = bag->next();
    loadoutSceneStart(msg);
    Serial.printf("Loadout drop: message %u\n", (unsigned)msg);
  }
  phase = loadout.phase(now);
  phaseElapsed = loadout.phaseElapsed(now);

  drawUsSum += displayFrame(phase == LoadoutPhase::Idle ? radarDrawBand : loadoutBand, now);
  frameUsSum += micros() - t0;
  ++frames;

  if (now - statStartMs >= 1000) {
    Serial.printf("FPS: %lu  draw: %lu us  frame: %lu us  free heap: %lu  bl: %u\n",
                  (unsigned long)frames, (unsigned long)(drawUsSum / frames),
                  (unsigned long)(frameUsSum / frames), (unsigned long)ESP.getFreeHeap(),
                  (unsigned)blRamp.duty());
    frames = 0;
    drawUsSum = frameUsSum = 0;
    statStartMs = now;
  }
}

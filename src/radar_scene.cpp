#include "radar_scene.h"

#include <math.h>
#include <string.h>

#include "assets/angle_lut.h"
#include "assets/heart.h"
#include "assets/radar_bg.h"
#include "display.h"
#include "sweep.h"

namespace {

constexpr int CX = 160, CY = 120;
constexpr int R_OUTER = 116;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
constexpr uint16_t SWEEP_COL = rgb(0xFF, 0x4F, 0xA3);
constexpr uint16_t HEART_DARK = rgb(0x5A, 0x1A, 0x3C);
constexpr uint16_t HEART_LIT = rgb(0xFF, 0x8C, 0xC6);
constexpr uint16_t BLIP_COL = rgb(0x7C, 0xFF, 0xCB);  // mint accent

constexpr uint16_t CLOCK_COL = rgb(0x7C, 0xFF, 0xCB);  // mint accent
constexpr int CLOCK_RIGHT = SCREEN_W - 4, CLOCK_BOTTOM = SCREEN_H - 3;
constexpr int CLOCK_FONT = 2, CLOCK_FONT_H = 16;
char gClock[8] = "";

const Blip* gBlips = nullptr;
size_t gBlipCount = 0;

// Blend RGB565 a -> b by t (0..255). Plain (unswapped) values.
inline uint16_t blend(uint16_t a, uint16_t b, uint32_t t) {
  int32_t ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  int32_t br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  ar += ((br - ar) * (int32_t)t) >> 8;
  ag += ((bg - ag) * (int32_t)t) >> 8;
  ab += ((bb - ab) * (int32_t)t) >> 8;
  return (uint16_t)((ar << 11) | (ag << 5) | ab);
}

// Sprite buffers (and radar_bg) hold byte-swapped RGB565.
inline uint16_t swap16(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }

// Blend the small heart mask for one blip into the band rows it overlaps.
void drawBlip(uint16_t* buf, int y0, const Blip& b) {
  const float a = b.angle * (2.0f * (float)M_PI / 256.0f);
  const int bx = (int)lroundf(CX + b.radius * sinf(a)) - BLIP_SIZE / 2;
  const int by = (int)lroundf(CY - b.radius * cosf(a)) - BLIP_SIZE / 2;
  for (int j = 0; j < BLIP_SIZE; ++j) {
    const int row = by + j - y0;
    if ((unsigned)row >= (unsigned)BAND_H) continue;
    for (int i = 0; i < BLIP_SIZE; ++i) {
      const int x = bx + i;
      if ((unsigned)x >= (unsigned)SCREEN_W) continue;
      const uint32_t alpha = (uint32_t)blip_mask[j * BLIP_SIZE + i] * b.level / 255;
      if (!alpha) continue;
      uint16_t& px = buf[row * SCREEN_W + x];
      px = swap16(blend(swap16(px), BLIP_COL, alpha));
    }
  }
}

}  // namespace

void radarSetClock(const char* text) {
  strncpy(gClock, text, sizeof gClock - 1);
  gClock[sizeof gClock - 1] = '\0';
}

void radarSetBlips(const Blip* blips, size_t count) {
  gBlips = blips;
  gBlipCount = count;
}

void radarDrawBand(TFT_eSprite& band, int y0, uint32_t nowMs) {
  uint16_t* buf = (uint16_t*)band.getPointer();
  const uint8_t sweep = sweepAngleAt(nowMs);
  const uint16_t heartCol = blend(HEART_DARK, HEART_LIT, heartLevel(nowMs));

  for (int row = 0; row < BAND_H; ++row) {
    const int y = y0 + row;
    const uint16_t* bgRow = &radar_bg[y * SCREEN_W];
    uint16_t* out = &buf[row * SCREEN_W];

    // Horizontal span of this row inside the radar disc (pixel centres).
    const float dy = (y + 0.5f) - CY;
    const float rem = (float)(R_OUTER * R_OUTER) - dy * dy;
    if (rem < 0.0f) {
      memcpy(out, bgRow, SCREEN_W * sizeof(uint16_t));
      continue;
    }
    const float half = sqrtf(rem);
    int xa = (int)ceilf(CX - half - 0.5f);
    int xb = (int)floorf(CX + half - 0.5f);
    if (xa < ANGLE_LUT_X) xa = ANGLE_LUT_X;
    if (xb > ANGLE_LUT_X + ANGLE_LUT_SIZE - 1) xb = ANGLE_LUT_X + ANGLE_LUT_SIZE - 1;

    memcpy(out, bgRow, xa * sizeof(uint16_t));
    memcpy(out + xb + 1, bgRow + xb + 1, (SCREEN_W - xb - 1) * sizeof(uint16_t));

    const uint8_t* angRow = &angle_lut[(y - ANGLE_LUT_Y) * ANGLE_LUT_SIZE - ANGLE_LUT_X];
    const bool heartRow = (unsigned)(y - HEART_Y) < HEART_SIZE;
    const uint8_t* heartMaskRow = heartRow ? &heart_mask[(y - HEART_Y) * HEART_SIZE - HEART_X] : nullptr;

    for (int x = xa; x <= xb; ++x) {
      uint16_t c = bgRow[x];
      const uint8_t t = trailLevel(angRow[x], sweep);
      const uint8_t m = (heartRow && (unsigned)(x - HEART_X) < HEART_SIZE) ? heartMaskRow[x] : 0;
      if (t || m) {
        uint16_t p = swap16(c);
        if (t) p = blend(p, SWEEP_COL, t);
        if (m) p = (m == 255) ? heartCol : blend(p, heartCol, m);
        c = swap16(p);
      }
      out[x] = c;
    }
  }

  for (size_t i = 0; i < gBlipCount; ++i) {
    if (gBlips[i].level) drawBlip(buf, y0, gBlips[i]);
  }

  // Clock, bottom-right (outside the radar disc, on plain background).
  if (gClock[0] && CLOCK_BOTTOM - CLOCK_FONT_H < y0 + BAND_H && CLOCK_BOTTOM > y0) {
    band.setTextFont(CLOCK_FONT);
    band.setTextColor(CLOCK_COL);  // transparent background
    band.setTextDatum(BR_DATUM);
    band.drawString(gClock, CLOCK_RIGHT, CLOCK_BOTTOM - y0);
  }
}

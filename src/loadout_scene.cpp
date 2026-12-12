#include "loadout_scene.h"

#include <math.h>

#include <string>
#include <vector>

#include "assets/photo.h"
#include "display.h"
#include "messages.h"
#include "text_wrap.h"

namespace {

constexpr int CX = SCREEN_W / 2;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
// Plain RGB565. TFT_eSprite drawing calls take plain colours and swap them itself.
constexpr uint16_t BG_COL = rgb(0x0D, 0x02, 0x08);
constexpr uint16_t SMOKE_COL = rgb(0xFF, 0x4F, 0xA3);
constexpr uint16_t SMOKE_LIGHT = rgb(0xF5, 0xF0, 0xF2);  // soft white puffs
// Gold crate, like a real loadout drop, with a pink heart on the front.
constexpr uint16_t CRATE_COL = rgb(0xF2, 0xA9, 0x3B);
constexpr uint16_t LID_COL = rgb(0xD9, 0x8A, 0x1E);
constexpr uint16_t CRATE_EDGE = rgb(0x5A, 0x34, 0x10);
constexpr uint16_t CRATE_HEART = rgb(0xFF, 0x4F, 0xA3);
constexpr uint16_t CARD_EDGE = rgb(0xF2, 0xA9, 0x3B);  // gold border + photo ring
constexpr uint16_t CARD_COL = rgb(0xFF, 0xD6, 0xEA);
constexpr uint16_t TEXT_COL = rgb(0x2A, 0x0A, 0x1F);
constexpr uint16_t SHADOW_COL = rgb(0x2A, 0x0A, 0x1F);

// ---- smoke ----
constexpr int PUFFS = 24;
constexpr uint32_t PUFF_LIFE_MS = 1200;
constexpr uint32_t PUFF_MAX_DELAY_MS = 500;  // last puff gone by 1700 ms, as the crate lands

// ---- crate (y = top of the lid) ----
constexpr int CRATE_W = 96, BODY_H = 60, LID_H = 18, LID_W = 104;
constexpr int CRATE_REST_Y = 98;
constexpr int CRATE_START_Y = -(LID_H + BODY_H + 4);
constexpr int BOUNCE_PX = 12;

// ---- card ----
constexpr int CARD_W = 252, CARD_X = CX - CARD_W / 2;
constexpr int CARD_PAD = 12, PHOTO_GAP = 10, LINE_H = 22;
constexpr uint32_t CARD_SLIDE_MS = 250;
constexpr int CARD_SLIDE_PX = 50;

std::vector<std::string> gLines;

inline uint16_t blend(uint16_t a, uint16_t b, uint32_t t) {
  int32_t ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
  int32_t br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
  ar += ((br - ar) * (int32_t)t) >> 8;
  ag += ((bg - ag) * (int32_t)t) >> 8;
  ab += ((bb - ab) * (int32_t)t) >> 8;
  return (uint16_t)((ar << 11) | (ag << 5) | ab);
}
inline uint16_t swap16(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }

// Does the shape spanning rows [top, top+h) touch this band?
inline bool inBand(int y0, int top, int h) { return top < y0 + BAND_H && top + h > y0; }

// Small integer hash: fixed per-puff parameters, same on every frame.
inline uint32_t hash32(uint32_t x) {
  x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
  return x;
}

void drawSmoke(TFT_eSprite& band, int y0, uint32_t totalMs) {
  for (int i = 0; i < PUFFS; ++i) {
    const uint32_t h = hash32(0x1A55u + i);
    const uint32_t delay = h % (PUFF_MAX_DELAY_MS + 1);
    if (totalMs < delay) continue;
    const uint32_t age = totalMs - delay;
    if (age >= PUFF_LIFE_MS) continue;
    const float p = (float)age / PUFF_LIFE_MS;
    const int x0 = CX - 70 + (int)((h >> 8) % 141);
    const int drift = (int)((h >> 16) % 51) - 25;
    const int rise = 140 + (int)((h >> 4) % 81);
    const int r0 = 5 + (int)((h >> 24) % 5);
    const int r = r0 + (int)(p * 20.0f);
    const int x = x0 + (int)(drift * p);
    const int y = 250 - (int)(rise * p);
    if (!inBand(y0, y - r, 2 * r + 1)) continue;
    const uint16_t base = (i & 1) ? SMOKE_LIGHT : SMOKE_COL;
    const uint16_t c = blend(base, BG_COL, (uint32_t)(p * p * 230.0f));  // fades as it rises
    band.fillCircle(x, y - y0, r, c);
  }
}

void drawHeart(TFT_eSprite& band, int cx, int cy, uint16_t c) {
  band.fillCircle(cx - 6, cy - 3, 7, c);
  band.fillCircle(cx + 6, cy - 3, 7, c);
  band.fillTriangle(cx - 13, cy - 1, cx + 13, cy - 1, cx, cy + 13, c);
}

void drawCrateBody(TFT_eSprite& band, int y0, int lidTop) {
  const int top = lidTop + LID_H - 2;  // lid overlaps the body a little
  if (!inBand(y0, top, BODY_H)) return;
  const int x = CX - CRATE_W / 2, y = top - y0;
  band.fillRoundRect(x, y, CRATE_W, BODY_H, 6, CRATE_COL);
  band.drawRoundRect(x, y, CRATE_W, BODY_H, 6, CRATE_EDGE);
  band.drawFastVLine(x + 22, y + 2, BODY_H - 4, CRATE_EDGE);  // slats
  band.drawFastVLine(x + CRATE_W - 23, y + 2, BODY_H - 4, CRATE_EDGE);
  drawHeart(band, CX, y + BODY_H / 2 - 2, CRATE_HEART);
}

void drawLid(TFT_eSprite& band, int y0, int lidTop, uint16_t col) {
  if (!inBand(y0, lidTop, LID_H)) return;
  const int x = CX - LID_W / 2, y = lidTop - y0;
  band.fillRoundRect(x, y, LID_W, LID_H, 5, col);
  band.drawRoundRect(x, y, LID_W, LID_H, 5, CRATE_EDGE);
}

void drawShadow(TFT_eSprite& band, int y0, float closeness) {  // 0 = far above, 1 = landed
  const int y = CRATE_REST_Y + LID_H + BODY_H + 2;
  if (!inBand(y0, y - 4, 9) || closeness <= 0.0f) return;
  const int rx = 20 + (int)(30.0f * closeness);
  band.fillEllipse(CX, y - y0, rx, 4, blend(BG_COL, SHADOW_COL, (uint32_t)(255 * closeness)));
}

void drawCard(TFT_eSprite& band, int y0, uint32_t e) {
  const int n = (int)gLines.size();
  const int cardH = CARD_PAD + CARD_PHOTO_SIZE + PHOTO_GAP + n * LINE_H + CARD_PAD;
  int cardY = (SCREEN_H - cardH) / 2;
  if (e < CARD_SLIDE_MS) {  // slide up out of the crate, easing out
    const float q = 1.0f - (float)e / CARD_SLIDE_MS;
    cardY += (int)(CARD_SLIDE_PX * q * q);
  }
  if (!inBand(y0, cardY, cardH)) return;

  band.fillRoundRect(CARD_X, cardY - y0, CARD_W, cardH, 12, CARD_COL);
  band.drawRoundRect(CARD_X, cardY - y0, CARD_W, cardH, 12, CARD_EDGE);
  band.drawRoundRect(CARD_X + 1, cardY - y0 + 1, CARD_W - 2, cardH - 2, 11, CARD_EDGE);

  // Round photo: pre-composited on the card colour, so it's a plain square copy.
  uint16_t* buf = (uint16_t*)band.getPointer();
  const int px = CX - CARD_PHOTO_SIZE / 2, py = cardY + CARD_PAD;
  for (int j = 0; j < CARD_PHOTO_SIZE; ++j) {
    const int row = py + j - y0;
    if ((unsigned)row >= (unsigned)BAND_H) continue;
    const uint16_t* src = &card_photo[j * CARD_PHOTO_SIZE];
    uint16_t* dst = &buf[row * SCREEN_W + px];
    for (int i = 0; i < CARD_PHOTO_SIZE; ++i) dst[i] = swap16(src[i]);
  }
  const int pr = CARD_PHOTO_SIZE / 2;  // gold ring just outside the photo
  band.drawCircle(CX, py + pr - y0, pr, CARD_EDGE);
  band.drawCircle(CX, py + pr - y0, pr + 1, CARD_EDGE);

  band.setFreeFont(&FreeSansBold9pt7b);
  band.setTextColor(TEXT_COL);  // transparent background
  band.setTextDatum(TC_DATUM);
  int ty = py + CARD_PHOTO_SIZE + PHOTO_GAP;
  for (const std::string& line : gLines) {
    if (inBand(y0, ty, LINE_H)) band.drawString(line.c_str(), CX, ty - y0);
    ty += LINE_H;
  }
}

}  // namespace

void loadoutSceneStart(size_t messageIndex) {
  gLines = wrapLines(MESSAGES[messageIndex % MESSAGE_COUNT], MESSAGE_LINE_CHARS);
  if (gLines.size() > MESSAGE_MAX_LINES) gLines.resize(MESSAGE_MAX_LINES);
}

void loadoutDrawBand(TFT_eSprite& band, int y0, uint32_t nowMs, LoadoutPhase phase,
                     uint32_t e) {
  (void)nowMs;
  band.fillSprite(BG_COL);

  switch (phase) {
    case LoadoutPhase::Smoke:
      drawSmoke(band, y0, e);
      break;

    case LoadoutPhase::Drop: {
      drawSmoke(band, y0, LOADOUT_SMOKE_MS + e);  // the last puffs clear as it lands
      const float p = (float)e / LOADOUT_DROP_MS;
      int lidTop;
      float closeness;
      if (p < 0.7f) {  // fall, accelerating
        const float q = p / 0.7f;
        lidTop = CRATE_START_Y + (int)((CRATE_REST_Y - CRATE_START_Y) * q * q);
        closeness = q;
      } else {  // one small bounce
        const float q = (p - 0.7f) / 0.3f;
        lidTop = CRATE_REST_Y - (int)(BOUNCE_PX * sinf((float)M_PI * q));
        closeness = 1.0f;
      }
      drawShadow(band, y0, closeness);
      drawCrateBody(band, y0, lidTop);
      drawLid(band, y0, lidTop, LID_COL);
      break;
    }

    case LoadoutPhase::Open: {
      const float p = (float)e / LOADOUT_OPEN_MS;
      const float q = 1.0f - (1.0f - p) * (1.0f - p);  // ease out
      // Glow rising out of the open crate.
      const int mouth = CRATE_REST_Y + LID_H;
      const uint16_t glow = blend(BG_COL, CARD_COL, (uint32_t)(140 * q));
      if (inBand(y0, mouth - 90, 91))
        band.fillTriangle(CX, mouth - y0, CX - 50, mouth - 90 - y0, CX + 50, mouth - 90 - y0, glow);
      drawShadow(band, y0, 1.0f);
      drawCrateBody(band, y0, CRATE_REST_Y);
      drawLid(band, y0, CRATE_REST_Y - (int)(70 * q),
              blend(LID_COL, BG_COL, (uint32_t)(200 * q)));  // slides up and fades
      break;
    }

    case LoadoutPhase::Card:
      drawCard(band, y0, e);
      break;

    case LoadoutPhase::Idle:
      break;
  }
}

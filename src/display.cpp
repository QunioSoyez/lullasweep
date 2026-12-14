#include "display.h"

#include "assets/photo.h"

namespace {
TFT_eSPI tft;
TFT_eSprite bandA(&tft);
TFT_eSprite bandB(&tft);
constexpr uint16_t BG_COL = ((0x0D & 0xF8) << 8) | ((0x02 & 0xFC) << 3) | (0x08 >> 3);
}  // namespace

void displayBegin() {
  tft.init();
  tft.setRotation(1);  // 320x240 landscape
#ifdef DISPLAY_INVERT
  tft.invertDisplay(true);  // two-port boards: panel shows inverted colours otherwise
#endif
  tft.fillScreen(BG_COL);
  for (TFT_eSprite* b : {&bandA, &bandB}) {
    b->setColorDepth(16);
    b->createSprite(SCREEN_W, BAND_H);
  }
  tft.initDMA();
}

void displaySplash() {
  tft.fillScreen(BG_COL);
  tft.setSwapBytes(true);  // photo arrays are plain RGB565
  tft.pushImage((SCREEN_W - SPLASH_SIZE) / 2, (SCREEN_H - SPLASH_SIZE) / 2, SPLASH_SIZE,
                SPLASH_SIZE, splash_photo);
  tft.setSwapBytes(false);  // band buffers are already in display byte order
}

uint32_t displayFrame(BandDrawer drawBand, uint32_t nowMs) {
  uint32_t drawUs = 0;
  tft.startWrite();
  for (int i = 0, y0 = 0; y0 < SCREEN_H; ++i, y0 += BAND_H) {
    // Drawing into this buffer is safe: its last DMA finished before the other buffer's
    // DMA started (pushImageDMA waits for the previous transfer).
    TFT_eSprite& b = (i & 1) ? bandB : bandA;
    const uint32_t t0 = micros();
    drawBand(b, y0, nowMs);
    drawUs += micros() - t0;
    tft.pushImageDMA(0, y0, SCREEN_W, BAND_H, (uint16_t*)b.getPointer());
  }
  tft.dmaWait();
  tft.endWrite();
  return drawUs;
}

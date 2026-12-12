#pragma once
#include <TFT_eSPI.h>
#include <stdint.h>

// The whole screen is drawn as six 320x40 bands. Two band sprites take turns: one is
// sent to the display by DMA while the next is drawn (no full-screen buffer - no PSRAM).
// Band sprite buffers hold byte-swapped RGB565 (TFT_eSprite's own order).
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;
constexpr int BAND_H = 40;

using BandDrawer = void (*)(TFT_eSprite& band, int y0, uint32_t nowMs);

void displayBegin();                                       // TFT init, landscape, DMA, band sprites
void displaySplash();                                      // her photo, full screen, for the boot splash
uint32_t displayFrame(BandDrawer drawBand, uint32_t nowMs);  // draws + sends all bands; returns us spent drawing

#pragma once
#include <TFT_eSPI.h>
#include <stdint.h>

// Draws rows y0..y0+BAND_H-1 of the radar (background, sweep trail, pulsing center heart)
// into the band sprite. All bands of one frame must get the same nowMs.
void radarDrawBand(TFT_eSprite& band, int y0, uint32_t nowMs);

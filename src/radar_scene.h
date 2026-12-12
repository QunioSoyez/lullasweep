#pragma once
#include <TFT_eSPI.h>
#include <stdint.h>

#include "blips.h"

// Blips to draw on the following frames (pointer must stay valid).
void radarSetBlips(const Blip* blips, size_t count);

// Clock text for the bottom-right corner; "" hides it (before the time has synced).
void radarSetClock(const char* text);

// Draws rows y0..y0+BAND_H-1 of the radar (background, sweep trail, heart blips, pulsing center heart)
// into the band sprite. All bands of one frame must get the same nowMs.
void radarDrawBand(TFT_eSprite& band, int y0, uint32_t nowMs);

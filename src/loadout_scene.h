#pragma once
#include <TFT_eSPI.h>
#include <stddef.h>
#include <stdint.h>

#include "loadout.h"

// Picks the message for the next drop (index into MESSAGES) and wraps it for the card.
void loadoutSceneStart(size_t messageIndex);

// Draws rows y0..y0+BAND_H-1 of the Loadout Drop: pink flare smoke, the crate falling
// and landing, the lid opening, then the message card with her photo. All bands of
// one frame must get the same phase/phaseElapsed. Deterministic (no RNG per frame).
void loadoutDrawBand(TFT_eSprite& band, int y0, uint32_t nowMs, LoadoutPhase phase,
                     uint32_t phaseElapsed);

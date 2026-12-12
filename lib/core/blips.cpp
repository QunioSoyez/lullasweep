#include "blips.h"

bool sweepCrossed(uint8_t prev, uint8_t now, uint8_t angle) {
    const uint8_t moved = (uint8_t)(now - prev);
    const uint8_t ahead = (uint8_t)(angle - prev);
    return moved != 0 && ahead != 0 && ahead <= moved;
}

BlipField::BlipField(uint32_t seed) : rng_(seed ? seed : 0x2545F491u) {
    for (size_t i = 0; i < BLIP_MAX; ++i) respawn(i);
}

uint32_t BlipField::rand32() {  // xorshift32
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_;
}

void BlipField::respawn(size_t i) {
    blips_[i].angle = (uint8_t)(rand32() >> 24);
    blips_[i].radius = (uint8_t)(BLIP_R_MIN + rand32() % (BLIP_R_MAX - BLIP_R_MIN + 1));
    blips_[i].level = 0;
    age_[i] = 0;
    lit_[i] = false;
}

void BlipField::update(uint8_t prevSweep, uint8_t sweep, uint32_t dtMs) {
    for (size_t i = 0; i < BLIP_MAX; ++i) {
        if (lit_[i]) {
            age_[i] = (age_[i] + dtMs > BLIP_FADE_MS) ? BLIP_FADE_MS : age_[i] + dtMs;
            if (age_[i] >= BLIP_FADE_MS) {
                respawn(i);
            } else {
                blips_[i].level = (uint8_t)(255u * (BLIP_FADE_MS - age_[i]) / BLIP_FADE_MS);
            }
        }
        if (!lit_[i] && sweepCrossed(prevSweep, sweep, blips_[i].angle)) {
            lit_[i] = true;
            age_[i] = 0;
            blips_[i].level = 255;
        }
    }
}

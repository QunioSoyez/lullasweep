#pragma once
#include <stddef.h>
#include <stdint.h>

// Heart "contacts" on the radar. Angles 0-255 (0 = up, clockwise), radius in pixels.
struct Blip {
    uint8_t angle;
    uint8_t radius;
    uint8_t level;  // 0 = invisible, 255 = just lit
};

constexpr size_t BLIP_MAX = 4;
constexpr uint8_t BLIP_R_MIN = 36;   // clear of the center heart
constexpr uint8_t BLIP_R_MAX = 108;  // inside the outer ring
constexpr uint32_t BLIP_FADE_MS = 4000;

// True if a sweep moving forward from prev to now passed over angle (prev excluded, now included).
bool sweepCrossed(uint8_t prev, uint8_t now, uint8_t angle);

// A blip waits unseen at a random spot until the sweep crosses it, then lights to 255 and
// fades to 0 over BLIP_FADE_MS. A faded blip moves to a new random spot and waits again.
class BlipField {
public:
    explicit BlipField(uint32_t seed);
    void update(uint8_t prevSweep, uint8_t sweep, uint32_t dtMs);
    const Blip* blips() const { return blips_; }
    size_t count() const { return BLIP_MAX; }

private:
    uint32_t rand32();
    void respawn(size_t i);

    uint32_t rng_;
    Blip blips_[BLIP_MAX];
    uint32_t age_[BLIP_MAX];   // ms since lit
    bool lit_[BLIP_MAX];
};

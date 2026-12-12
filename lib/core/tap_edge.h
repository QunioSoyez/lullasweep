#pragma once
#include <stdint.h>

// Turns the raw "screen is pressed" reading into one tap per press.
// A tap fires on the press edge. It can fire again only after the screen has been
// released for at least releaseMs, so a resistive panel's brief lifts during one press
// don't count as new taps. Unsigned time math: safe across the millis() rollover.
class TapEdge {
public:
    explicit TapEdge(uint32_t releaseMs = 50) : releaseMs_(releaseMs) {}
    bool update(bool pressed, uint32_t nowMs);  // true once per press

private:
    uint32_t releaseMs_;
    bool armed_ = true;
    bool down_ = false;
    uint32_t releasedAt_ = 0;
};

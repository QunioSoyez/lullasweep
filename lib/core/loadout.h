#pragma once
#include <stdint.h>

// Loadout Drop timeline. Times are millis(); all math is unsigned so it works across
// the ~49-day rollover.
enum class LoadoutPhase { Idle, Smoke, Drop, Open, Card };

constexpr uint32_t LOADOUT_SMOKE_MS = 1000;
constexpr uint32_t LOADOUT_DROP_MS = 900;
constexpr uint32_t LOADOUT_OPEN_MS = 400;
constexpr uint32_t LOADOUT_CARD_MS = 6000;

class Loadout {
public:
    // Idle: starts a drop and returns true. Card: dismisses it (back to Idle). Otherwise ignored.
    bool tap(uint32_t nowMs);
    LoadoutPhase phase(uint32_t nowMs);              // auto-returns to Idle after the card
    uint32_t phaseElapsed(uint32_t nowMs) const;     // ms since the current phase began

private:
    bool active_ = false;
    uint32_t startMs_ = 0;
};

#include "loadout.h"

namespace {
constexpr uint32_t END_SMOKE = LOADOUT_SMOKE_MS;
constexpr uint32_t END_DROP = END_SMOKE + LOADOUT_DROP_MS;
constexpr uint32_t END_OPEN = END_DROP + LOADOUT_OPEN_MS;
constexpr uint32_t END_CARD = END_OPEN + LOADOUT_CARD_MS;
}  // namespace

bool Loadout::tap(uint32_t nowMs) {
    switch (phase(nowMs)) {
        case LoadoutPhase::Idle:
            active_ = true;
            startMs_ = nowMs;
            return true;
        case LoadoutPhase::Card:
            active_ = false;
            return false;
        default:
            return false;  // smoke / drop / open: ignore
    }
}

LoadoutPhase Loadout::phase(uint32_t nowMs) {
    if (!active_) return LoadoutPhase::Idle;
    const uint32_t e = nowMs - startMs_;  // unsigned: safe across rollover
    if (e < END_SMOKE) return LoadoutPhase::Smoke;
    if (e < END_DROP) return LoadoutPhase::Drop;
    if (e < END_OPEN) return LoadoutPhase::Open;
    if (e < END_CARD) return LoadoutPhase::Card;
    active_ = false;
    return LoadoutPhase::Idle;
}

uint32_t Loadout::phaseElapsed(uint32_t nowMs) const {
    if (!active_) return 0;
    const uint32_t e = nowMs - startMs_;
    if (e < END_SMOKE) return e;
    if (e < END_DROP) return e - END_SMOKE;
    if (e < END_OPEN) return e - END_DROP;
    if (e < END_CARD) return e - END_OPEN;
    return 0;
}

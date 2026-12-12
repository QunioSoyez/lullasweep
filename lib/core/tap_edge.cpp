#include "tap_edge.h"

bool TapEdge::update(bool pressed, uint32_t nowMs) {
    // Re-arm once the screen has been released long enough. Checked on every sample:
    // the next reading after the gap may already be a press.
    if (!armed_ && !down_ && nowMs - releasedAt_ >= releaseMs_) armed_ = true;

    if (pressed) {
        down_ = true;
        if (armed_) {
            armed_ = false;
            return true;
        }
        return false;
    }
    if (down_) {  // just released
        down_ = false;
        releasedAt_ = nowMs;
    }
    return false;
}

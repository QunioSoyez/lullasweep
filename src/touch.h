#pragma once

// XPT2046 resistive touch. Only taps matter (no positions), so there's no calibration.
void touchBegin();
bool touchTapped();  // true once per press, on the press edge (50 ms release debounce)

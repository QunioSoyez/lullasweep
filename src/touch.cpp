#include "touch.h"

#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

#include "tap_edge.h"

namespace {
// Touch has its own SPI bus on the CYD (the display uses HSPI).
constexpr int T_CLK = 25, T_MISO = 39, T_MOSI = 32, T_CS = 33, T_IRQ = 36;

SPIClass touchSpi(VSPI);
XPT2046_Touchscreen ts(T_CS, T_IRQ);
TapEdge tapEdge(50);
}  // namespace

void touchBegin() {
  touchSpi.begin(T_CLK, T_MISO, T_MOSI, T_CS);
  ts.begin(touchSpi);
}

bool touchTapped() {
  return tapEdge.update(ts.touched(), millis());  // touched() uses the library's pressure threshold
}

#pragma once
#include <string>

// 12-hour clock, no leading zero, no AM/PM: (0,0) -> "12:00", (13,5) -> "1:05".
std::string formatClock(int hour24, int minute);

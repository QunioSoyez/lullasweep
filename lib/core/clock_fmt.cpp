#include "clock_fmt.h"

#include <stdio.h>

std::string formatClock(int hour24, int minute) {
    int h = hour24 % 12;
    if (h == 0) h = 12;
    char buf[8];
    snprintf(buf, sizeof buf, "%d:%02d", h, minute);
    return buf;
}

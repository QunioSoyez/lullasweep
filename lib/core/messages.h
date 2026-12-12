#pragma once
#include <stddef.h>

// The positive-vibes messages shown on the loadout card. Edit the list in messages.cpp.
// Rules (checked by the unit tests): plain ASCII only (no emoji - the font can't draw them),
// and each must wrap to at most MESSAGE_MAX_LINES lines of MESSAGE_LINE_CHARS characters.
constexpr size_t MESSAGE_LINE_CHARS = 22;
constexpr size_t MESSAGE_MAX_LINES = 4;

extern const char* const MESSAGES[];
extern const size_t MESSAGE_COUNT;

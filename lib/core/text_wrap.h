#pragma once
#include <stddef.h>
#include <string>
#include <vector>

// Greedy word wrap to lines of at most maxChars. Extra spaces are dropped; a word longer
// than maxChars is hard-split.
std::vector<std::string> wrapLines(const std::string& text, size_t maxChars);

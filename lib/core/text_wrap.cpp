#include "text_wrap.h"

std::vector<std::string> wrapLines(const std::string& text, size_t maxChars) {
    std::vector<std::string> lines;
    if (maxChars == 0) return lines;
    std::string line;
    size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && text[i] == ' ') ++i;
        size_t j = i;
        while (j < text.size() && text[j] != ' ') ++j;
        if (j == i) break;
        std::string word = text.substr(i, j - i);
        i = j;

        if (!line.empty() && line.size() + 1 + word.size() <= maxChars) {
            line += ' ';
            line += word;
            continue;
        }
        if (!line.empty()) {
            lines.push_back(line);
            line.clear();
        }
        while (word.size() > maxChars) {  // hard-split a too-long word
            lines.push_back(word.substr(0, maxChars));
            word.erase(0, maxChars);
        }
        line = word;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

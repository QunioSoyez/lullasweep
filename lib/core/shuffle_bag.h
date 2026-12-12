#pragma once
#include <stddef.h>
#include <stdint.h>
#include <vector>

// Hands out 0..n-1 in random order with no repeats until all have been used, then
// reshuffles. The first pick after a reshuffle is never the last pick before it.
class ShuffleBag {
public:
    ShuffleBag(size_t n, uint32_t seed);
    size_t next();

private:
    void refill();
    uint32_t rand32();

    std::vector<size_t> order_;
    size_t pos_;
    size_t last_;
    uint32_t rng_;
};

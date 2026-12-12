#include "shuffle_bag.h"

ShuffleBag::ShuffleBag(size_t n, uint32_t seed)
    : order_(n), pos_(n), last_(n), rng_(seed ? seed : 0x9E3779B9u) {
    for (size_t i = 0; i < n; ++i) order_[i] = i;
}

uint32_t ShuffleBag::rand32() {  // xorshift32
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_;
}

void ShuffleBag::refill() {
    const size_t n = order_.size();
    for (size_t i = n; i > 1; --i) {  // Fisher-Yates
        const size_t j = rand32() % i;
        const size_t t = order_[i - 1];
        order_[i - 1] = order_[j];
        order_[j] = t;
    }
    // Never start a new round with the item that ended the last one.
    if (n > 1 && order_[0] == last_) {
        const size_t t = order_[0];
        order_[0] = order_[n - 1];
        order_[n - 1] = t;
    }
    pos_ = 0;
}

size_t ShuffleBag::next() {
    if (order_.empty()) return 0;
    if (pos_ >= order_.size()) refill();
    last_ = order_[pos_++];
    return last_;
}

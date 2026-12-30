#include "BarFilter.h"

BarFilter::BarFilter(uint32_t minQuietUs) : minQuietUs_(minQuietUs) {
}

bool IRAM_ATTR BarFilter::accept(bool high, uint32_t nowUs) {
    // A pulse can be over before the ISR reads the pin. The level then looks
    // unchanged, and must not count as the end of the quiet spell.
    if (high == high_) {
        return false;
    }
    high_ = high;

    const uint32_t quietUs = nowUs - lastChangeUs_;
    lastChangeUs_ = nowUs;

    return high && quietUs >= minQuietUs_;
}

#include "RpmCounter.h"

#include <algorithm>

namespace {
    constexpr double US_PER_MINUTE = 60000000.0;

    // How far from its expected time a bar may be, as a share of the time
    // between bars.
    constexpr double TOLERANCE = 0.2;

    // Longest gap that is filled in, in bars: three went unseen.
    constexpr int MAX_GAP_BARS = 4;

    // A correction raises suspicion by 2 and a good bar lowers it by 1. More
    // than this many in close succession means the pace is wrong.
    constexpr uint8_t MAX_SUSPICION = 12;

    // Without a steady revolution for this many turns, the plain count is
    // reported instead.
    constexpr uint8_t PATIENCE_REVOLUTIONS = 4;

    bool isNear(double value, double target) {
        return value > target - TOLERANCE && value < target + TOLERANCE;
    }
}

RpmCounter::RpmCounter(uint8_t stepsPerRevolution, uint32_t stallTimeoutUs)
    : stepsPerRevolution_(stepsPerRevolution), stallTimeoutUs_(stallTimeoutUs) {
}

void RpmCounter::addBar(uint32_t barUs) {
    checkStall(barUs);
    if (!running_) {
        running_ = true;
        plainCount_ = 0;
        plainStartUs_ = barUs;
        plainRevolutions_ = 0;
        learnAgain(barUs);
        return;
    }

    countPlainly(barUs);

    if (!steady_) {
        learnPace(barUs);
        return;
    }

    const uint32_t intervalUs = barUs - lastBarUs_;
    const double ratio = static_cast<double>(intervalUs) / medianInterval();
    if (ratio > MAX_GAP_BARS + TOLERANCE) {
        learnAgain(barUs);
        return;
    }

    const int bars = static_cast<int>(ratio + 0.5);
    const bool onTime = bars > 0 && isNear(ratio, bars);

    if (onTime && bars == 1) {
        suspicion_ -= suspicion_ > 0 ? 1 : 0;
    } else {
        suspicion_ += 2;
        if (suspicion_ > MAX_SUSPICION) {
            learnAgain(barUs);
            return;
        }
    }

    if (onTime) {
        addInterval(intervalUs / bars);
        countBars(bars, barUs);
    }
}

float RpmCounter::rpm(uint32_t nowUs) {
    checkStall(nowUs);
    return rpm_;
}

void RpmCounter::checkStall(uint32_t nowUs) {
    if (running_ && nowUs - lastBarUs_ > stallTimeoutUs_) {
        running_ = false;
        rpm_ = 0.0f;
    }
}

void RpmCounter::countPlainly(uint32_t barUs) {
    if (++plainCount_ < stepsPerRevolution_) {
        return;
    }

    if (plainRevolutions_ < PATIENCE_REVOLUTIONS) {
        plainRevolutions_++;
    }
    if (plainRevolutions_ == PATIENCE_REVOLUTIONS) {
        rpm_ = static_cast<float>(US_PER_MINUTE / (barUs - plainStartUs_));
    }
    plainCount_ = 0;
    plainStartUs_ = barUs;
}

void RpmCounter::learnAgain(uint32_t barUs) {
    steady_ = false;
    intervalCount_ = 0;
    lastBarUs_ = barUs;
}

// The pace is known once the latest interval and all but one of those before
// it agree.
void RpmCounter::learnPace(uint32_t barUs) {
    const uint32_t latestUs = barUs - lastBarUs_;
    addInterval(latestUs);
    lastBarUs_ = barUs;
    if (intervalCount_ < INTERVALS) {
        return;
    }

    const double median = medianInterval();
    const auto agrees = [median](uint32_t intervalUs) { return isNear(intervalUs / median, 1.0); };

    if (agrees(latestUs) && std::count_if(intervalsUs_, intervalsUs_ + INTERVALS, agrees) >= INTERVALS - 1) {
        steady_ = true;
        suspicion_ = 0;
        count_ = 0;
        revolutionStartUs_ = barUs;
    }
}

void RpmCounter::addInterval(uint32_t intervalUs) {
    intervalsUs_[intervalCount_++ % INTERVALS] = intervalUs;
}

uint32_t RpmCounter::medianInterval() const {
    uint32_t sorted[INTERVALS];
    std::copy(intervalsUs_, intervalsUs_ + INTERVALS, sorted);
    std::sort(sorted, sorted + INTERVALS);
    return sorted[INTERVALS / 2];
}

void RpmCounter::countBars(uint8_t bars, uint32_t barUs) {
    count_ += bars;
    lastBarUs_ = barUs;

    if (count_ >= stepsPerRevolution_) {
        // A gap at the very end can carry the count past a full revolution,
        // so scale by the bars that actually went by.
        const double revolutions = static_cast<double>(count_) / stepsPerRevolution_;

        plainRevolutions_ = 0;
        rpm_ = static_cast<float>(US_PER_MINUTE * revolutions / (barUs - revolutionStartUs_));
        count_ = 0;
        revolutionStartUs_ = barUs;
    }
}

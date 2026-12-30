#pragma once

#include <stdint.h>

// Turns the times at which bars passed the sensor into RPM, one value per
// full revolution, so that bars of slightly uneven width don't matter.
//
// It first waits until bars come at a regular pace, then knows when the next
// one is due. A bar at any other time (a scratch, a reflection) is ignored,
// and a gap in which up to three bars went unseen is counted in full. Without
// that, each false or missed bar puts a revolution off by 1/24, about 4%.
// When bars keep coming at the wrong time the pace itself must have changed:
// it is learned again, and no revolution is reported across the change. If no
// pace is found for four turns, it falls back to counting every bar.
//
// Not safe to share between tasks or with an ISR: arduino_target.ino uses it
// from one task only.
//
// All times are in microseconds and may wrap, as micros() does every 71
// minutes. For that to work, call rpm() regularly while the platter is
// stopped too.
class RpmCounter {
public:
    // stepsPerRevolution: bars per full revolution -- 24 for the
    // BG4000-/59xx-series strobe ring.
    // stallTimeoutUs: if this long passes without a bar, the platter is
    // presumed stopped: rpm() goes back to 0 and counting starts over.
    RpmCounter(uint8_t stepsPerRevolution, uint32_t stallTimeoutUs);

    // Feed the time each bar arrived, in order.
    void addBar(uint32_t barUs);

    // RPM over the latest full revolution, or 0 when the platter is stopped
    // or hasn't turned far enough yet.
    float rpm(uint32_t nowUs);

private:
    // Enough to outvote one false or missed bar while learning the pace.
    static constexpr uint8_t INTERVALS = 5;

    void checkStall(uint32_t nowUs);
    // Fallback for a platter without a steady pace, such as one turned by hand
    // or with very uneven bars: every bar counts, false ones too.
    void countPlainly(uint32_t barUs);
    void learnPace(uint32_t barUs);
    void learnAgain(uint32_t barUs);
    void addInterval(uint32_t intervalUs);
    uint32_t medianInterval() const;
    void countBars(uint8_t bars, uint32_t barUs);

    const uint8_t stepsPerRevolution_;
    const uint32_t stallTimeoutUs_;

    bool running_ = false;           // a bar has been seen since the last stall
    bool steady_ = false;            // the pace is known, revolutions are counted
    uint32_t lastBarUs_ = 0;

    uint32_t intervalsUs_[INTERVALS] = {}; // latest times between bars
    uint32_t intervalCount_ = 0;     // total since learning began
    uint8_t suspicion_ = 0;          // rises with each correction, falls with each good bar

    uint8_t count_ = 0;              // bars since revolutionStartUs_
    uint32_t revolutionStartUs_ = 0;

    // The same without any corrections, see countPlainly().
    uint8_t plainCount_ = 0;
    uint32_t plainStartUs_ = 0;
    uint8_t plainRevolutions_ = 0;   // since the last steady revolution

    float rpm_ = 0.0f;
};

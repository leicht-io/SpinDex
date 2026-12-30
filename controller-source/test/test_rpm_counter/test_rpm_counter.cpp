#include <unity.h>
#include <math.h>
#include "../../src/logic/BarFilter.h"
#include "../../src/logic/RpmCounter.h"

namespace {
    constexpr uint8_t BARS = 24; // the real BG4000-series/59xx-series config
    constexpr uint32_t STALL_US = 1000000;

    double barPeriodUs(double rpm) {
        return 60000000.0 / rpm / BARS;
    }

    // A platter turning at a set speed, reporting bars to a counter.
    struct Platter {
        RpmCounter counter{BARS, STALL_US};
        double t;

        explicit Platter(double startUs = 5000000) : t(startUs) {}

        uint32_t now() const { return static_cast<uint32_t>(static_cast<uint64_t>(t)); }

        void turn(double rpm, int bars) {
            for (int i = 0; i < bars; i++) {
                t += barPeriodUs(rpm);
                counter.addBar(now());
            }
        }

        float rpm() { return counter.rpm(now()); }
    };
}

void setUp(void) {}
void tearDown(void) {}

void test_needs_a_steady_revolution_before_reporting(void) {
    Platter p;
    TEST_ASSERT_EQUAL_FLOAT(0.0f, p.rpm());
    p.turn(33.333, 6 + 23); // 5 intervals to learn the pace, then 24
    TEST_ASSERT_EQUAL_FLOAT(0.0f, p.rpm());
    p.turn(33.333, 1);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 33.333f, p.rpm());
}

void test_resolves_thousandths_of_an_rpm(void) {
    const double speeds[] = {33.333, 33.334, 45.000, 45.001, 78.260};
    for (double speed : speeds) {
        Platter p;
        p.turn(speed, 49);
        TEST_ASSERT_FLOAT_WITHIN(0.0003f, speed, p.rpm());
    }
}

void test_uneven_bars_cancel_out_over_a_revolution(void) {
    RpmCounter counter(BARS, STALL_US);
    const double period = barPeriodUs(45);
    uint32_t t = 0;
    for (int i = 0; i <= 48; i++) {
        t = static_cast<uint32_t>(1000000 + i * period + (i % BARS == 7 ? period * 0.1 : 0));
        counter.addBar(t);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 45.0f, counter.rpm(t));
}

// Feeds a steady platter with some bars left out and some false ones added,
// and checks every reading.
void check_steady(int skipFrom, int skipCount, int falseAt, double place, int falseCount, float tolerance) {
    const double period = barPeriodUs(33.333);
    RpmCounter counter(BARS, STALL_US);
    uint32_t t = 0;
    for (int bar = 0; bar < 150; bar++) {
        const double at = 5000000 + bar * period;
        if (bar < skipFrom || bar >= skipFrom + skipCount) {
            t = static_cast<uint32_t>(at);
            counter.addBar(t);
        }
        for (int i = 0; bar == falseAt && i < falseCount; i++) {
            t = static_cast<uint32_t>(at + period * (place + i * 0.08));
            counter.addBar(t);
        }
        const float rpm = counter.rpm(t);
        if (rpm != 0.0f || bar > 100) {
            TEST_ASSERT_FLOAT_WITHIN(tolerance, 33.333f, rpm);
        }
    }
}

void test_ignores_a_false_bar(void) {
    // Too close to a real bar to tell apart, one can be taken for it. That
    // shifts a revolution's end by a fifth of a bar at most.
    for (int at = 0; at < 60; at++) {
        for (double place = 0.05; place < 1; place += 0.05) {
            check_steady(0, 0, at, place, 1, place > 0.79 ? 0.35f : 0.001f);
        }
    }
}

void test_ignores_a_burst_of_false_bars(void) {
    for (int at = 0; at < 60; at++) {
        for (int bars = 2; bars <= 11; bars++) {
            check_steady(0, 0, at, 0.08, bars, 0.35f);
        }
    }
}

void test_fills_in_missed_bars(void) {
    for (int from = 0; from < 60; from++) {
        for (int missed = 1; missed <= 8; missed++) {
            check_steady(from, missed, -1, 0, 0, 0.001f);
        }
    }
}

void test_falls_back_to_plain_counting_when_there_is_no_pace(void) {
    // Every second bar starts late, by more than can be told from a fault.
    RpmCounter counter(BARS, STALL_US);
    uint32_t t = 0;
    for (int i = 0; i < 150; i++) {
        t = static_cast<uint32_t>(5000000 + barPeriodUs(33.333) * (i + (i % 2 ? 0.2 : 0)));
        counter.addBar(t);
        if (i > 4 * BARS) {
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 33.333f, counter.rpm(t));
        }
    }
}

void test_follows_a_platter_turned_by_hand(void) {
    Platter p;
    for (int i = 0; i < 200; i++) {
        p.turn(15 + 6 * sin(i * 0.8), 1);
        if (i > 4 * BARS) {
            TEST_ASSERT_FLOAT_WITHIN(4.0f, 13.5f, p.rpm());
        }
    }
}

void test_follows_a_change_of_speed(void) {
    Platter p;
    p.turn(33.333, 60);
    p.turn(45, 49);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 45.0f, p.rpm());
    p.turn(33.333, 49);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 33.333f, p.rpm());
}

void test_recovers_from_a_wrong_expectation(void) {
    // An abrupt doubling or halving first looks like false or missed bars.
    Platter p;
    p.turn(20, 60);
    p.turn(40, 80);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 40.0f, p.rpm());
    p.turn(20, 80);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 20.0f, p.rpm());
}

void test_is_right_soon_after_spinning_up(void) {
    // Constant acceleration to 33 1/3 RPM in one to three seconds.
    for (double seconds = 1; seconds <= 3; seconds += 0.25) {
        for (double offset = 0; offset < 1; offset += 0.1) {
            RpmCounter counter(BARS, STALL_US);
            const double full = 33.333 / 60 * BARS; // bars per second
            const double rampBars = full * seconds / 2;
            uint32_t t = 0;
            for (int i = 0; i < 100; i++) {
                const double bar = i + offset;
                const double s = bar < rampBars ? sqrt(2 * bar * seconds / full) : seconds + (bar - rampBars) / full;
                t = static_cast<uint32_t>(5000000 + s * 1000000);
                counter.addBar(t);
            }
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 33.333f, counter.rpm(t));
        }
    }
}

void test_stalls_to_zero_and_starts_afresh(void) {
    Platter p;
    p.turn(33.333, 30);
    TEST_ASSERT_TRUE(p.counter.rpm(p.now() + STALL_US - 1) > 0.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, p.counter.rpm(p.now() + STALL_US + 1));

    p.t += 60000000; // the pause must not count towards the next revolution
    p.turn(45, 29);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, p.rpm());
    p.turn(45, 1);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 45.0f, p.rpm());
}

void test_survives_the_clock_wrapping(void) {
    Platter p(4294967296.0 - 2500000); // micros() wraps after 2.5s
    for (int i = 0; i < 120; i++) {
        p.turn(33.333, 1);
        if (i >= BARS + 5) {
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 33.333f, p.rpm());
        }
    }
}

void test_filter_takes_one_bar_per_dark_edge(void) {
    BarFilter filter(2000);
    TEST_ASSERT_TRUE(filter.accept(true, 100000));   // bar starts
    TEST_ASSERT_FALSE(filter.accept(false, 100050)); // chatter
    TEST_ASSERT_FALSE(filter.accept(true, 100090));
    TEST_ASSERT_FALSE(filter.accept(false, 128000)); // bar ends
    TEST_ASSERT_FALSE(filter.accept(true, 128040));  // chatter
    TEST_ASSERT_FALSE(filter.accept(false, 128100));
    TEST_ASSERT_TRUE(filter.accept(true, 156000));   // next bar
}

void test_filter_overlooks_a_pulse_too_short_to_read(void) {
    BarFilter filter(2000);
    filter.accept(true, 100000);
    filter.accept(false, 128000);
    TEST_ASSERT_FALSE(filter.accept(false, 156000)); // was HIGH for a moment
    TEST_ASSERT_TRUE(filter.accept(true, 156050));
}

void test_filter_survives_the_clock_wrapping(void) {
    BarFilter filter(2000);
    filter.accept(true, 4294900000u);
    filter.accept(false, 4294966000u); // about 1300us before wrapping
    TEST_ASSERT_TRUE(filter.accept(true, 5000));
    filter.accept(false, 5100);
    TEST_ASSERT_FALSE(filter.accept(true, 5200));
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_needs_a_steady_revolution_before_reporting);
    RUN_TEST(test_resolves_thousandths_of_an_rpm);
    RUN_TEST(test_uneven_bars_cancel_out_over_a_revolution);
    RUN_TEST(test_ignores_a_false_bar);
    RUN_TEST(test_ignores_a_burst_of_false_bars);
    RUN_TEST(test_fills_in_missed_bars);
    RUN_TEST(test_falls_back_to_plain_counting_when_there_is_no_pace);
    RUN_TEST(test_follows_a_platter_turned_by_hand);
    RUN_TEST(test_follows_a_change_of_speed);
    RUN_TEST(test_recovers_from_a_wrong_expectation);
    RUN_TEST(test_is_right_soon_after_spinning_up);
    RUN_TEST(test_stalls_to_zero_and_starts_afresh);
    RUN_TEST(test_survives_the_clock_wrapping);
    RUN_TEST(test_filter_takes_one_bar_per_dark_edge);
    RUN_TEST(test_filter_overlooks_a_pulse_too_short_to_read);
    RUN_TEST(test_filter_survives_the_clock_wrapping);
    return UNITY_END();
}

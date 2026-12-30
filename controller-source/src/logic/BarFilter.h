#pragma once

#include <stdint.h>

// accept() runs inside the sensor pin's ISR, so it must live in IRAM too --
// code called from an IRAM ISR that isn't IRAM-resident itself can crash the
// chip if the ISR fires while flash cache is disabled (flash/NVS writes, some
// BLE/Wi-Fi operations). IRAM_ATTR is an Arduino-ESP32 macro -- so pull
// Arduino.h in only when actually building under the Arduino framework
// (ARDUINO is defined by that build), and fall back to a no-op so this stays
// compilable standalone for PlatformIO's "native" host unit tests.
#ifdef ARDUINO
#include <Arduino.h>
#else
#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif
#endif

// Picks the start of each dark bar out of the sensor pin's raw level changes.
// A comparator can switch back and forth a few times while a bar's edge
// passes slowly under it. Those extra changes follow each other closely, so
// only a change to HIGH after a quiet spell counts as a bar.
class BarFilter {
public:
    explicit BarFilter(uint32_t minQuietUs);

    // Call on every level change of the pin, with the level it reads now and the time in microseconds (which may wrap). True if this is the
    // start of a bar.
    bool IRAM_ATTR accept(bool high, uint32_t nowUs);

private:
    const uint32_t minQuietUs_;
    bool high_ = false;
    uint32_t lastChangeUs_ = 0;
};

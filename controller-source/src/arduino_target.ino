#define BLUETOOTH_ENABLED           true
#define SERIAL_ENABLED              true

#include "data/SerialComm.h"
#include "data/Bluetooth.h"
#include "logic/BarFilter.h"
#include "logic/RpmCounter.h"

const long baudRate = 115200;
// FC-51 IR obstacle avoidance module (LM393 comparator, ~2-30cm
// adjustable range via onboard trimpot).
// OUT -> G1. VCC -> 3V3 rail directly: measured draw is ~23mA at
// 3.3V, close enough to GPIO source limits that it's kept on the
// dedicated rail rather than a pin, same as the TCRT1000 it replaced.
// Output idles HIGH (no reflection) and drops LOW when a reflective
// bar is detected -- same polarity as the TCRT1000, so no logic
// change was needed here when swapping sensors.
const byte irSensorPin = 1; // G1 on M5Stack StampS3

// The ISR below only notes when each bar arrived, to the microsecond.
// emitRPMLoop picks the times up from a queue and does the math. The logic of
// both is in src/logic, which has host-side unit tests (see test/README).
BarFilter barFilter(/* minQuietUs */ 4000);
RpmCounter rpmCounter(/* stepsPerRevolution */ 24, /* stallTimeoutUs */ 1000000);

// Room for several seconds of bars at 45 RPM (18 per second). emitRPMLoop
// normally empties it twice a second.
QueueHandle_t barQueue;

TaskHandle_t emitRPMTask;
SerialComm serialComm = SerialComm();
Bluetooth bluetooth = Bluetooth();

void initialDevice() {
    if(SERIAL_ENABLED) {
        Serial.begin(baudRate);
#if ARDUINO_USB_CDC_ON_BOOT
        // Once a host has enumerated the USB port, a full TX buffer (cable
        // in a computer, but nothing reading) otherwise makes every print
        // block for up to 100ms -- stalling emitRPMLoop, and with it the
        // Bluetooth notifications. A short timeout drops that output
        // instead (nobody's reading it anyway), yet still lets a print wait
        // out another task's write rather than lose its line: the same
        // timeout applies to taking the driver's write lock.
        Serial.setTxTimeoutMs(10);
#endif
        // Also sent when asked (see loop()), but a host already reading
        // when the sensor restarts learns it from here.
        serialComm.printVersion();
    }

    if(BLUETOOTH_ENABLED) {
        bluetooth.init();
    }
}

 void emitRPMLoop(void *pvParameters) {
    for (;;) {
        uint32_t barUs;
        while (xQueueReceive(barQueue, &barUs, 0) == pdTRUE) {
            rpmCounter.addBar(barUs);
        }

        emitRPM(rpmCounter.rpm(micros()));
        bluetooth.checkConnection();

        delay(500);
    }
}

void IRAM_ATTR onSensorChange() {
    const uint32_t nowUs = micros();

    if (barFilter.accept(digitalRead(irSensorPin) == HIGH, nowUs)) {
        xQueueSendFromISR(barQueue, &nowUs, NULL);
    }
}

void setup(void) {
    pinMode(irSensorPin, INPUT);
    initialDevice();

    barQueue = xQueueCreate(128, sizeof(uint32_t));
    attachInterrupt(digitalPinToInterrupt(irSensorPin), onSensorChange, CHANGE);

   xTaskCreatePinnedToCore(emitRPMLoop, "emitRPMTask", 10000, NULL, 1, &emitRPMTask, 1);
}

void emitRPM(float RPM) {
    if(SERIAL_ENABLED) {
        serialComm.print(RPM);
    }

    if(BLUETOOTH_ENABLED) {
        bluetooth.sendValue(RPM);
    }
}

void loop() {
    if(SERIAL_ENABLED) {
        serialComm.handleInput();
    }

    delay(10);
}
#ifndef LEAKAGE_SENSOR_H
#define LEAKAGE_SENSOR_H

#include <Arduino.h>

class LeakageSensor {

private:

    int pin;

    // HIGH or LOW depending on the module's output when water is present
    int wetState;

    // INPUT, INPUT_PULLUP or INPUT_PULLDOWN
    uint8_t inputMode;

    bool wet = false;       // currently wet (after debouncing)
    bool latched = false;   // has been wet at least once since the last clearLatch()

    uint8_t wetCount = 0;   // consecutive "wet" readings

    // Number of consecutive wet readings needed to confirm a leak
    static const uint8_t DEBOUNCE_COUNT = 3;

public:

    LeakageSensor(int sensorPin,
                  int activeState = HIGH,
                  uint8_t mode = INPUT);

    void begin();
    bool readData();
    bool isWet();
    bool wasEverWet();
    void clearLatch();
    void printData();
};

#endif

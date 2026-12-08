#include "LeakageSensor.h"

LeakageSensor::LeakageSensor(int sensorPin, int activeState, uint8_t mode) {
    pin = sensorPin;
    wetState = activeState;
    inputMode = mode;
}

void LeakageSensor::begin() {
    pinMode(pin, inputMode);
    Serial.println("Leakage sensor initialized!");
}

bool LeakageSensor::readData() {
    bool rawWet = (digitalRead(pin) == wetState);

    // Debounce: require several consecutive wet readings to avoid
    // false alarms from electrical noise or a single splash.
    if (rawWet) {
        if (wetCount < 255) wetCount++;
    } else {
        wetCount = 0;
    }

    wet = (wetCount >= DEBOUNCE_COUNT);

    // Remember that a leak happened, even if the sensor dries out later
    if (wet) latched = true;

    return wet;
}

bool LeakageSensor::isWet() {
    return wet;
}

bool LeakageSensor::wasEverWet() {
    return latched;
}

void LeakageSensor::clearLatch() {
    latched = false;
}

void LeakageSensor::printData() {
    Serial.println("\n--- LEAKAGE SENSOR DATA ---");
    if (wet) {
        Serial.println("WARNING: WATER DETECTED!");
    }
    else if (latched) {
        Serial.println("Dry now, but a leak was detected earlier.");
    }
    else {
        Serial.println("No leakage detected.");
    }
}

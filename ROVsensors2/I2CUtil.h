#ifndef I2C_UTIL_H
#define I2C_UTIL_H

#include <Arduino.h>
#include <Wire.h>

// Returns true if a device acknowledges the given I2C address
inline bool i2cDevicePresent(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

#endif

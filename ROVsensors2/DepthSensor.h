#ifndef DEPTH_SENSOR_H
#define DEPTH_SENSOR_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>

// Depth sensor based on a BMP280 barometric pressure sensor.
//
// NOTE: the BMP280 is only specified for 300-1100 hPa. Sea-level air is
// ~1013 hPa and every metre of seawater adds ~100 hPa, so readings are
// only inside the sensor's specified range for roughly the first 0.8 m.
// The chip is also NOT waterproof.
class DepthSensor {

private:

    Adafruit_BMP280 sensor;

    // Water density in kg/m^3 (seawater ~1025, fresh water ~997)
    float waterDensity;

    // Surface pressure in hPa (mbar)
    float surfacePressure;

    uint8_t address = 0x76;

    bool connected = false;
    bool hasData = false;
    bool outOfRange = false;

    float pressure = 0;      // hPa
    float temperature = 0;   // deg C
    float depth = 0;         // metres

    unsigned long lastRead = 0;
    uint32_t readInterval = 50;  // ms between sensor reads (20 Hz)

    // Connection monitoring
    uint8_t missCount = 0;
    unsigned long lastCheck = 0;
    static const unsigned long CHECK_INTERVAL = 500;  // ms between presence checks
    static const uint8_t MISS_LIMIT = 3;              // failed checks before "disconnected"

    bool initSensor(uint8_t addr);

public:

    DepthSensor(float density = 1025.0,
                float surfacePressureMbar = 1013.25);

    bool begin();
    bool readData();
    void printData();

    // Call often (e.g. every loop). Prints a message when the sensor
    // gets connected or disconnected and re-initializes it automatically.
    bool checkConnection();

    // Averages several readings and uses them as the surface (0 m) pressure
    bool zeroDepth(uint8_t samples = 20);

    void setWaterDensity(float density);
    void setSurfacePressure(float pressureMbar);
    void setReadInterval(uint32_t intervalMs);

    float getDepth();
    float getPressure();
    float getTemperature();

    bool isConnected() const { return connected; }
    bool isOutOfRange() const { return outOfRange; }
};

#endif

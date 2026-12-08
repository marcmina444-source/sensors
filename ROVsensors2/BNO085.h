#ifndef BNO085_H
#define BNO085_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BNO08x.h>

class BNO085Sensor {

private:

    Adafruit_BNO08x bno;

    uint8_t address;
    const char* name;

    // Quaternion
    float qReal = 1.0;
    float qI = 0.0;
    float qJ = 0.0;
    float qK = 0.0;

    // Euler angles in degrees (derived from the quaternion)
    float roll = 0.0;
    float pitch = 0.0;
    float yaw = 0.0;

    // Estimated heading accuracy in degrees
    float accuracyDeg = 0.0;

    bool connected = false;
    bool hasData = false;

    unsigned long lastUpdate = 0;

    // Requested sensor reporting interval in microseconds (10000 = 100 Hz)
    uint32_t reportInterval = 10000;

    // Connection monitoring
    uint8_t missCount = 0;
    unsigned long lastCheck = 0;
    static const unsigned long CHECK_INTERVAL = 500;  // ms between presence checks
    static const uint8_t MISS_LIMIT = 3;              // failed checks before "disconnected"

    bool enableRotationVector();
    void updateEuler();
    bool tryBegin(bool verbose);

public:

    BNO085Sensor(const char* sensorName, uint8_t sensorAddress);

    bool begin();
    bool readData();
    void printData();

    // Call often (e.g. every loop). Prints a message when the sensor
    // gets connected or disconnected and re-initializes it automatically.
    bool checkConnection();

    void setReportInterval(uint32_t interval);

    bool isConnected() const { return connected; }
    bool hasValidData() const { return hasData; }
    unsigned long getAge() const { return millis() - lastUpdate; }

    float getRoll() const { return roll; }
    float getPitch() const { return pitch; }
    float getYaw() const { return yaw; }
};

#endif

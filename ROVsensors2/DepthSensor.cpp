#include "DepthSensor.h"
#include "I2CUtil.h"

static const float GRAVITY = 9.80665f;       // m/s^2
static const float BMP280_MIN_HPA = 300.0f;  // specified operating range
static const float BMP280_MAX_HPA = 1100.0f;

// Expected chip ID: 0x58 = BMP280.
// If the serial monitor says the chip ID is 0x60, your module is really
// a BME280: change this value to 0x60.
static const uint8_t BMP280_CHIP_ID = 0x58;

DepthSensor::DepthSensor(float density,
                         float surfacePressureMbar)
    : sensor(&Wire),
      waterDensity(density),
      surfacePressure(surfacePressureMbar) {
}

bool DepthSensor::initSensor(uint8_t addr) {
    if (!sensor.begin(addr, BMP280_CHIP_ID)) return false;

    // Settings suited for depth: high pressure resolution, light filtering
    sensor.setSampling(Adafruit_BMP280::MODE_NORMAL,
                       Adafruit_BMP280::SAMPLING_X2,    // temperature
                       Adafruit_BMP280::SAMPLING_X16,   // pressure
                       Adafruit_BMP280::FILTER_X4,
                       Adafruit_BMP280::STANDBY_MS_1);

    address = addr;
    connected = true;
    hasData = false;   // don't show stale data after a reconnect
    missCount = 0;
    return true;
}

bool DepthSensor::begin() {
    // BMP280 modules use address 0x76 or 0x77 depending on the SDO pin
    if (initSensor(0x76) || initSensor(0x77)) {
        Serial.println("BMP280 connected!");
        return true;
    }

    Serial.println("BMP280 not found! Will keep checking for it...");
    Serial.print("Chip ID read: 0x");
    Serial.println(sensor.sensorID(), HEX);
    Serial.println("0x0 / 0xFF = no answer (check wiring and 3.3V power).");
    Serial.println("0x60 = it is really a BME280 (see BMP280_CHIP_ID in DepthSensor.cpp).");
    return false;
}

bool DepthSensor::checkConnection() {
    unsigned long now = millis();
    if (now - lastCheck < CHECK_INTERVAL) return connected;
    lastCheck = now;

    if (connected) {
        if (i2cDevicePresent(address)) {
            missCount = 0;
        } else if (++missCount >= MISS_LIMIT) {
            // Several checks in a row failed -> really gone
            connected = false;
            hasData = false;
            missCount = 0;
            Serial.println("\n>>> BMP280 DISCONNECTED! <<<");
        }
    } else {
        const uint8_t candidates[2] = {0x76, 0x77};
        for (uint8_t i = 0; i < 2; i++) {
            if (i2cDevicePresent(candidates[i]) && initSensor(candidates[i])) {
                Serial.println("\n>>> BMP280 CONNECTED! <<<");
                break;
            }
        }
    }

    return connected;
}

bool DepthSensor::readData() {
    if (!connected) return false;

    // Only read the sensor every readInterval ms
    unsigned long now = millis();
    if (now - lastRead < readInterval) return false;
    lastRead = now;

    float p = sensor.readPressure();     // Pa
    float t = sensor.readTemperature();  // deg C

    // The library returns NaN when the measurement is not valid
    if (isnan(p) || isnan(t)) return false;

    pressure = p / 100.0f;  // Pa -> hPa (mbar)
    temperature = t;

    // depth = (P - P_surface) / (rho * g), converting hPa -> Pa
    depth = (pressure - surfacePressure) * 100.0f / (waterDensity * GRAVITY);

    outOfRange = (pressure > BMP280_MAX_HPA || pressure < BMP280_MIN_HPA);
    hasData = true;
    return true;
}

bool DepthSensor::zeroDepth(uint8_t samples) {
    if (!connected || samples == 0) return false;

    float sum = 0;
    uint8_t valid = 0;

    for (uint8_t i = 0; i < samples; i++) {
        float p = sensor.readPressure();
        if (!isnan(p)) {
            sum += p;
            valid++;
        }
        delay(30);
    }

    if (valid < samples / 2) return false;  // too few good readings

    surfacePressure = (sum / valid) / 100.0f;
    return true;
}

void DepthSensor::printData() {
    Serial.println("\n--- DEPTH SENSOR DATA ---");

    if (!connected) {
        Serial.println("Status: NOT CONNECTED");
        return;
    }
    if (!hasData) {
        Serial.println("Status: connected, waiting for data...");
        return;
    }

    Serial.print("Pressure: ");
    Serial.print(pressure, 2);
    Serial.println(" mbar");
    Serial.print("Temperature: ");
    Serial.print(temperature, 1);
    Serial.println(" C");
    Serial.print("Depth: ");
    Serial.print(depth, 2);
    Serial.println(" meters");

    if (outOfRange) {
        Serial.println("WARNING: pressure outside BMP280 range (300-1100 hPa)!");
    }
}

void DepthSensor::setWaterDensity(float density) {
    waterDensity = density;
}

void DepthSensor::setSurfacePressure(float pressureMbar) {
    surfacePressure = pressureMbar;
}

void DepthSensor::setReadInterval(uint32_t intervalMs) {
    readInterval = intervalMs;
}

float DepthSensor::getDepth() {
    return depth;
}

float DepthSensor::getPressure() {
    return pressure;
}

float DepthSensor::getTemperature() {
    return temperature;
}

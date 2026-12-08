#include <Wire.h>
#include "BNO085.h"
#include "DepthSensor.h"
#include "LeakageSensor.h"

// ==================================
// SETTINGS
// ==================================
const int SDA_PIN = 21;
const int SCL_PIN = 22;

const uint8_t IMU_ADDRESS = 0x4A;

const int LEAKAGE_PIN = 27;
// Check your module: many LM393-style leak modules output LOW when wet.
// If the alarm is always on (or never triggers), change this to LOW.
const int LEAKAGE_ACTIVE_STATE = HIGH;

const unsigned long PRINT_INTERVAL = 500;  // ms

// Water density in kg/m^3 (seawater ~1025, fresh water ~997)
const float WATER_DENSITY = 1025.0;
// Fallback surface pressure in hPa (mbar), used if auto-zero is off or fails
const float SURFACE_PRESSURE = 1013.25;
// Set true to measure the surface pressure the first time the depth sensor
// connects (start with the ROV out of the water)
const bool AUTO_ZERO_DEPTH = true;

BNO085Sensor imu("ROV IMU", IMU_ADDRESS);
DepthSensor depthSensor(WATER_DENSITY, SURFACE_PRESSURE);
LeakageSensor leakageSensor(LEAKAGE_PIN, LEAKAGE_ACTIVE_STATE);

void setup() {
  Serial.begin(19200);
  delay(500);  // give the serial monitor a moment to connect

  // Use the pins defined above (ESP32 supports choosing the I2C pins)
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  // If a sensor is missing here, it is picked up automatically
  // later by checkConnection() in loop().
  imu.begin();
  depthSensor.begin();
  leakageSensor.begin();
}

void loop() {
  // Detect sensors being plugged in or unplugged
  imu.checkConnection();
  depthSensor.checkConnection();

  // Zero the depth once, the first time the depth sensor is available.
  // (Not on later reconnects, in case the ROV is already underwater.)
  static bool depthZeroed = !AUTO_ZERO_DEPTH;
  if (!depthZeroed && depthSensor.isConnected()) {
    depthZeroed = true;
    if (depthSensor.zeroDepth()) {
      Serial.println("Depth zeroed at current pressure.");
    } else {
      Serial.println("Depth zero failed, using default surface pressure.");
    }
  }

  imu.readData();
  depthSensor.readData();
  leakageSensor.readData();

  // Report a leak immediately instead of waiting for the next print
  static bool leakReported = false;
  if (leakageSensor.isWet() && !leakReported) {
    Serial.println("\n!!! LEAK DETECTED !!!");
    leakReported = true;
  } else if (!leakageSensor.isWet()) {
    leakReported = false;
  }

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= PRINT_INTERVAL) {
    lastPrint = millis();
    imu.printData();
    depthSensor.printData();
    leakageSensor.printData();
  }
}

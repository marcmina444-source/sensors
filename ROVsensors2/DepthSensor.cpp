
#include "DepthSensor.h"
DepthSensor::DepthSensor(float density,
                         float surfacePressureMbar) {
    waterDensity = density;
    surfacePressure = surfacePressureMbar;
}
bool DepthSensor::begin() {
    if (!sensor.begin(0)) {
        Serial.println("MS5837 not found!");
        return false;
    }
    sensor.setDensity(waterDensity);
    connected = true;
    Serial.println("MS5837 connected!");
    return true;
}
bool DepthSensor::readData() {
    if (!connected) return false;
    if (sensor.read() != MS5837_OK) {
        return false;
    }
    pressure = sensor.getPressure();
    temperature = sensor.getTemperature();
    depth = sensor.getDepth(surfacePressure);
    return true;
}
void DepthSensor::printData() {
    if (!connected) return;
    Serial.println("\n--- DEPTH SENSOR DATA ---");
    Serial.print("Pressure: ");
    Serial.print(pressure);
    Serial.println(" mbar");
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");
    Serial.print("Depth: ");
    Serial.print(depth);
    Serial.println(" meters");
}
void DepthSensor::setWaterDensity(float density) {
    waterDensity = density;
    sensor.setDensity(density);
}
void DepthSensor::setSurfacePressure(float pressureMbar) {
    surfacePressure = pressureMbar;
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
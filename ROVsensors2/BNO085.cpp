#include "BNO085.h"
#include "I2CUtil.h"

// Maximum number of queued events processed per readData() call
static const uint8_t MAX_EVENTS_PER_READ = 8;

BNO085Sensor::BNO085Sensor(const char* sensorName,
                           uint8_t sensorAddress)
    : bno(-1), address(sensorAddress), name(sensorName) {
}

bool BNO085Sensor::enableRotationVector() {
    return bno.enableReport(SH2_ROTATION_VECTOR, reportInterval);
}

bool BNO085Sensor::tryBegin(bool verbose) {
    if (!bno.begin_I2C(address, &Wire)) {
        if (verbose) {
            Serial.print(name);
            Serial.println(" not found!");
        }
        return false;
    }

    if (!enableRotationVector()) {
        if (verbose) {
            Serial.print(name);
            Serial.println(": could not enable rotation vector report!");
        }
        return false;
    }

    connected = true;
    hasData = false;   // don't show stale data after a reconnect
    missCount = 0;
    return true;
}

bool BNO085Sensor::begin() {
    if (tryBegin(true)) {
        Serial.print(name);
        Serial.println(" connected!");
        return true;
    }

    Serial.print(name);
    Serial.println(": will keep checking for it...");
    return false;
}

bool BNO085Sensor::checkConnection() {
    unsigned long now = millis();
    if (now - lastCheck < CHECK_INTERVAL) return connected;
    lastCheck = now;

    bool present = i2cDevicePresent(address);

    if (connected) {
        if (present) {
            missCount = 0;
        } else if (++missCount >= MISS_LIMIT) {
            // Several checks in a row failed -> really gone
            connected = false;
            hasData = false;
            missCount = 0;
            Serial.print("\n>>> ");
            Serial.print(name);
            Serial.println(" DISCONNECTED! <<<");
        }
    } else if (present) {
        if (tryBegin(false)) {
            Serial.print("\n>>> ");
            Serial.print(name);
            Serial.println(" CONNECTED! <<<");
        }
    }

    return connected;
}

bool BNO085Sensor::readData() {
    if (!connected) return false;

    // The sensor can reset itself (brown-out, glitch). After a reset
    // all reports are disabled, so they must be enabled again.
    if (bno.wasReset()) {
        Serial.print(name);
        Serial.println(" was reset, re-enabling report...");
        enableRotationVector();
    }

    bool gotNew = false;
    sh2_SensorValue_t sensorValue;

    // Drain the queue so we always end up with the newest sample
    for (uint8_t i = 0; i < MAX_EVENTS_PER_READ; i++) {
        if (!bno.getSensorEvent(&sensorValue)) break;

        if (sensorValue.sensorId == SH2_ROTATION_VECTOR) {
            qReal = sensorValue.un.rotationVector.real;
            qI = sensorValue.un.rotationVector.i;
            qJ = sensorValue.un.rotationVector.j;
            qK = sensorValue.un.rotationVector.k;
            accuracyDeg = sensorValue.un.rotationVector.accuracy * RAD_TO_DEG;
            gotNew = true;
        }
    }

    if (gotNew) {
        updateEuler();
        lastUpdate = millis();
        hasData = true;
    }
    return gotNew;
}

void BNO085Sensor::updateEuler() {
    // Quaternion -> roll / pitch / yaw (degrees)
    float sinr = 2.0f * (qReal * qI + qJ * qK);
    float cosr = 1.0f - 2.0f * (qI * qI + qJ * qJ);
    roll = atan2f(sinr, cosr) * RAD_TO_DEG;

    float sinp = 2.0f * (qReal * qJ - qK * qI);
    sinp = constrain(sinp, -1.0f, 1.0f);  // protect asin() from rounding errors
    pitch = asinf(sinp) * RAD_TO_DEG;

    float siny = 2.0f * (qReal * qK + qI * qJ);
    float cosy = 1.0f - 2.0f * (qJ * qJ + qK * qK);
    yaw = atan2f(siny, cosy) * RAD_TO_DEG;
}

void BNO085Sensor::printData() {
    Serial.println("\n--- IMU DATA ---");

    if (!connected) {
        Serial.println("Status: NOT CONNECTED");
        return;
    }
    if (!hasData) {
        Serial.println("Status: connected, waiting for data...");
        return;
    }

    Serial.print("Quaternion W: ");
    Serial.println(qReal, 4);
    Serial.print("Quaternion X: ");
    Serial.println(qI, 4);
    Serial.print("Quaternion Y: ");
    Serial.println(qJ, 4);
    Serial.print("Quaternion Z: ");
    Serial.println(qK, 4);

    Serial.print("Roll:  ");
    Serial.print(roll, 1);
    Serial.println(" deg");
    Serial.print("Pitch: ");
    Serial.print(pitch, 1);
    Serial.println(" deg");
    Serial.print("Yaw:   ");
    Serial.print(yaw, 1);
    Serial.println(" deg");

    Serial.print("Accuracy: +/- ");
    Serial.print(accuracyDeg, 1);
    Serial.println(" deg");

    Serial.print("Reading age: ");
    Serial.print(millis() - lastUpdate);
    Serial.println(" ms");
}

void BNO085Sensor::setReportInterval(uint32_t interval) {
    reportInterval = interval;

    // If already connected, apply the new reporting interval
    if (connected) {
        enableRotationVector();
    }
}

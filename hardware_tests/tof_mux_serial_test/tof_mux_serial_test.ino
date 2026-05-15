/**
 * Local TOF + PCA9548A bench test (no ESP-NOW). Serial 115200.
 * Prints distance per channel; presence when distance <= TEST_PRESENCE_MM.
 */
#include <Arduino.h>

#include "../../tof_node/board_config.h"
#include "../../tof_node/TofSensorArray.h"

#include "../../tof_node/Pca9548aMux.cpp"
#include "../../tof_node/TofSensorArray.cpp"
#include "../../tof_node/Vl53l0xSensor.cpp"

namespace {

constexpr uint16_t kTestPresenceMm = 10;
constexpr uint32_t kPrintIntervalMs = 200;

TofSensorArray sensorArray(TOF_NODE_PCA9548A_ADDRESS);

void printReading(const TofReading& reading) {
    Serial.print(F("dist_mm:"));
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        if (channel > 0) {
            Serial.print(F(","));
        }
        if (reading.distances[channel] == SmartTraffic::TOF_NO_READING_MM) {
            Serial.print(F("-"));
        } else {
            Serial.print(reading.distances[channel]);
        }
    }
    Serial.print(F("  presence_10mm:0b"));
    for (int8_t channel = static_cast<int8_t>(SmartTraffic::TOF_SENSOR_COUNT - 1); channel >= 0; channel--) {
        uint16_t distance = reading.distances[static_cast<uint8_t>(channel)];
        bool isPresent = distance != SmartTraffic::TOF_NO_READING_MM && distance <= kTestPresenceMm;
        Serial.print(isPresent ? '1' : '0');
    }
    Serial.print(F("  health:0x"));
    Serial.println(reading.sensorHealth, HEX);
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("tof_mux_serial_test: PCA9548A + 8x VL53L0X, presence if <= 10 mm"));
    if (!sensorArray.begin()) {
        Serial.println(F("ERROR: sensor array init failed (check MUX 0x70, SDA=8, SCL=9)"));
    }
}

void loop() {
    static uint32_t lastPrintMs = 0;
    uint32_t nowMs = millis();
    if (nowMs - lastPrintMs < kPrintIntervalMs) {
        return;
    }
    lastPrintMs = nowMs;
    TofReading reading = sensorArray.readAll(nowMs);
    printReading(reading);
}

/**
 * Master ESP-NOW listener: maps TOF channel 0..7 to shift-register bits 0..7 (IC1 Qa..Qh).
 * LED on when distance <= PRESENCE_MM, off when greater (or no reading).
 * Shift: DATA=11, SRCLK=12, RCLK=13. Serial 115200 prints STA MAC for tof_node board_config.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <esp_idf_version.h>
#include <string.h>

#include <SmartTrafficShared.h>

namespace {

constexpr uint8_t kDataPin = SmartTraffic::MASTER_SHIFT_REGISTER_DATA_PIN;
constexpr uint8_t kClockPin = SmartTraffic::MASTER_SHIFT_REGISTER_CLOCK_PIN;
constexpr uint8_t kLatchPin = SmartTraffic::MASTER_SHIFT_REGISTER_LATCH_PIN;
constexpr uint16_t kPresenceMm = 40;

volatile bool hasPendingTof_ = false;
SmartTraffic::TofMessage pendingTof_ = {};
uint32_t pendingRxMs_ = 0;
uint32_t lastTofRxMs_ = 0;

void writeShiftRegister(uint16_t pattern) {
    digitalWrite(kLatchPin, LOW);
    for (int8_t bitIndex = 15; bitIndex >= 0; bitIndex--) {
        digitalWrite(kClockPin, LOW);
        digitalWrite(kDataPin, (pattern & (1U << bitIndex)) != 0 ? HIGH : LOW);
        digitalWrite(kClockPin, HIGH);
    }
    digitalWrite(kLatchPin, HIGH);
}

uint16_t buildLedPatternFromTof(const SmartTraffic::TofMessage& message) {
    uint16_t pattern = 0;
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        uint16_t distance = message.distances[channel];
        bool isPresent = distance != SmartTraffic::TOF_NO_READING_MM && distance <= kPresenceMm;
        if (isPresent) {
            pattern |= static_cast<uint16_t>(1U << channel);
        }
    }
    return pattern & 0x00FFU;
}

void printStaMac() {
    uint8_t mac[6] = {0};
    WiFi.macAddress(mac);
    Serial.printf("Master STA MAC (set MASTER_MAC in tof_node/board_config.h): "
                  "%02X:%02X:%02X:%02X:%02X:%02X\n",
                  mac[0],
                  mac[1],
                  mac[2],
                  mac[3],
                  mac[4],
                  mac[5]);
}

#if ESP_IDF_VERSION_MAJOR >= 5
void onEspNowReceive(const esp_now_recv_info_t* receiveInfo, const uint8_t* data, int length) {
    (void)receiveInfo;
#else
void onEspNowReceive(const uint8_t* mac, const uint8_t* data, int length) {
    (void)mac;
#endif
    if (data == nullptr || length != sizeof(SmartTraffic::TofMessage)) {
        return;
    }
    SmartTraffic::TofMessage message = {};
    memcpy(&message, data, sizeof(message));
    if (static_cast<SmartTraffic::MsgType>(message.msgType) != SmartTraffic::MsgType::TofData) {
        return;
    }
    if (!SmartTraffic::isTofNode(message.nodeId)) {
        return;
    }
    pendingTof_ = message;
    pendingRxMs_ = millis();
    hasPendingTof_ = true;
}

void processPendingTof(uint32_t nowMs) {
    if (!hasPendingTof_) {
        if (lastTofRxMs_ != 0 && nowMs - lastTofRxMs_ > SmartTraffic::NODE_TIMEOUT_DEGRADE_MS) {
            writeShiftRegister(0);
        }
        return;
    }
    hasPendingTof_ = false;
    lastTofRxMs_ = pendingRxMs_;
    uint16_t pattern = buildLedPatternFromTof(pendingTof_);
    writeShiftRegister(pattern);
    Serial.printf("tof rx: presence=0x%02X pattern=0x%04X dist:", pendingTof_.presenceBitmap, pattern);
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        Serial.printf(channel == 0 ? "%u" : ",%u", pendingTof_.distances[channel]);
    }
    Serial.println();
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(300);
    pinMode(kDataPin, OUTPUT);
    pinMode(kClockPin, OUTPUT);
    pinMode(kLatchPin, OUTPUT);
    writeShiftRegister(0);
    Serial.printf("master_tof_presence_led_test: TOF ch 0..7 -> shift bits 0..7, <=%umm ON\n", kPresenceMm);
    if (!SmartTraffic::EspNowHelper::begin()) {
        Serial.println(F("ERROR: ESP-NOW init failed"));
        return;
    }
    SmartTraffic::EspNowHelper::registerReceiveCallback(onEspNowReceive);
    printStaMac();
}

void loop() {
    processPendingTof(millis());
    delay(5);
}

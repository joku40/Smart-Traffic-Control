/**
 * Master ESP-NOW: TOF channel 0..7 each drives one ampel (green, yellow, red).
 * Presence when distance <= PRESENCE_MM: all three LEDs of that ampel turn on.
 * Shift bits per LED: G,Y,R order (Qa,Qb,Qc). IC2 Qd (bit 11) unused (damaged).
 * Shift: DATA=11, SRCLK=12, RCLK=13.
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
constexpr uint16_t kPresenceMm = 70;
constexpr uint8_t kSkippedShiftBit = 11;

enum class LedKind : uint8_t { ShiftBit, GpioPin };

struct LedOutput {
    LedKind kind;
    uint8_t index;
};

/** Per TOF channel: green, yellow, red (matches lab wiring). */
const LedOutput kTofAmpels[SmartTraffic::TOF_SENSOR_COUNT][3] = {
    {{LedKind::ShiftBit, 0}, {LedKind::ShiftBit, 1}, {LedKind::ShiftBit, 2}},
    {{LedKind::ShiftBit, 3}, {LedKind::ShiftBit, 4}, {LedKind::ShiftBit, 5}},
    {{LedKind::ShiftBit, 6}, {LedKind::ShiftBit, 7}, {LedKind::ShiftBit, 8}},
    {{LedKind::ShiftBit, 9}, {LedKind::ShiftBit, 10}, {LedKind::ShiftBit, 12}},
    {{LedKind::ShiftBit, 13}, {LedKind::ShiftBit, 14}, {LedKind::ShiftBit, 15}},
    {{LedKind::GpioPin, 4}, {LedKind::GpioPin, 5}, {LedKind::GpioPin, 6}},
    {{LedKind::GpioPin, 42}, {LedKind::GpioPin, 41}, {LedKind::GpioPin, 40}},
    {{LedKind::GpioPin, 39}, {LedKind::GpioPin, 38}, {LedKind::GpioPin, 37}},
};

volatile bool hasPendingTof_ = false;
SmartTraffic::TofMessage pendingTof_ = {};
uint32_t pendingRxMs_ = 0;
uint32_t lastTofRxMs_ = 0;

bool isChannelPresent(const SmartTraffic::TofMessage& message, uint8_t channel) {
    if (channel >= SmartTraffic::TOF_SENSOR_COUNT) {
        return false;
    }
    uint16_t distance = message.distances[channel];
    return distance != SmartTraffic::TOF_NO_READING_MM && distance <= kPresenceMm;
}

void writeShiftRegister(uint16_t pattern) {
    digitalWrite(kLatchPin, LOW);
    for (int8_t bitIndex = 15; bitIndex >= 0; bitIndex--) {
        digitalWrite(kClockPin, LOW);
        digitalWrite(kDataPin, (pattern & (1U << bitIndex)) != 0 ? HIGH : LOW);
        digitalWrite(kClockPin, HIGH);
    }
    digitalWrite(kLatchPin, HIGH);
}

void setLedOutput(const LedOutput& led, bool isOn) {
    if (led.kind == LedKind::ShiftBit) {
        return;
    }
    digitalWrite(led.index, isOn ? HIGH : LOW);
}

void clearAllGpioAmpels() {
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        for (uint8_t color = 0; color < 3; color++) {
            const LedOutput& led = kTofAmpels[channel][color];
            if (led.kind == LedKind::GpioPin) {
                digitalWrite(led.index, LOW);
            }
        }
    }
}

void applyAmpelsFromTof(const SmartTraffic::TofMessage& message, uint16_t* shiftPattern) {
    *shiftPattern = 0;
    clearAllGpioAmpels();
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        bool isPresent = isChannelPresent(message, channel);
        for (uint8_t color = 0; color < 3; color++) {
            const LedOutput& led = kTofAmpels[channel][color];
            if (!isPresent) {
                setLedOutput(led, false);
                continue;
            }
            if (led.kind == LedKind::ShiftBit && led.index != kSkippedShiftBit) {
                *shiftPattern |= static_cast<uint16_t>(1U << led.index);
            } else if (led.kind == LedKind::GpioPin) {
                digitalWrite(led.index, HIGH);
            }
        }
    }
}

void clearAllOutputs() {
    writeShiftRegister(0);
    clearAllGpioAmpels();
}

void printStaMac() {
    uint8_t mac[6] = {0};
    WiFi.macAddress(mac);
    Serial.printf("Master STA MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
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
            clearAllOutputs();
        }
        return;
    }
    hasPendingTof_ = false;
    lastTofRxMs_ = pendingRxMs_;
    uint16_t shiftPattern = 0;
    applyAmpelsFromTof(pendingTof_, &shiftPattern);
    writeShiftRegister(shiftPattern);
    uint8_t activeChannels = 0;
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        if (isChannelPresent(pendingTof_, channel)) {
            activeChannels |= static_cast<uint8_t>(1U << channel);
        }
    }
    Serial.printf("tof rx: active=0x%02X shift=0x%04X <=%umm dist:",
                  activeChannels,
                  shiftPattern,
                  kPresenceMm);
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        Serial.printf(channel == 0 ? "%u" : ",%u", pendingTof_.distances[channel]);
    }
    Serial.println();
}

void initGpioAmpelPins() {
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        for (uint8_t color = 0; color < 3; color++) {
            const LedOutput& led = kTofAmpels[channel][color];
            if (led.kind == LedKind::GpioPin) {
                pinMode(led.index, OUTPUT);
                digitalWrite(led.index, LOW);
            }
        }
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(300);
    pinMode(kDataPin, OUTPUT);
    pinMode(kClockPin, OUTPUT);
    pinMode(kLatchPin, OUTPUT);
    initGpioAmpelPins();
    clearAllOutputs();
    Serial.printf("master_tof_presence_led_test: 8 ampels (G,Y,R), TOF ch0..7, <=%umm all colors ON\n",
                    kPresenceMm);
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

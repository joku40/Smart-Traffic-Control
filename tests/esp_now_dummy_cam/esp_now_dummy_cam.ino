/**
 * ESP-NOW dummy camera sender for first hardware bring-up.
 * Sends valid CamMessage and HeartbeatMessage to MASTER_MAC (broadcast default).
 * After flashing the master, copy the printed STA MAC here for unicast if needed.
 */
#include <Arduino.h>
#include <WiFi.h>

#include "board_config.h"
#include <SmartTrafficShared.h>

namespace {

bool isBroadcastMac(const uint8_t mac[6]) {
    for (uint8_t i = 0; i < 6; i++) {
        if (mac[i] != 0xFF) {
            return false;
        }
    }
    return true;
}

void printMacLabel(const char* label) {
    uint8_t mac[6] = {0};
    WiFi.macAddress(mac);
    Serial.printf("%s MAC: %02X:%02X:%02X:%02X:%02X:%02X  channel: %u  NODE_ID: 0x%02X\n",
                  label,
                  mac[0],
                  mac[1],
                  mac[2],
                  mac[3],
                  mac[4],
                  mac[5],
                  static_cast<unsigned>(WiFi.channel()),
                  NODE_ID);
}

bool addMasterPeer() {
    if (isBroadcastMac(MASTER_MAC)) {
        return SmartTraffic::EspNowHelper::addBroadcastPeer(0);
    }
    return SmartTraffic::EspNowHelper::addPeer(MASTER_MAC, 0);
}

bool sendCam(uint32_t nowMs, uint8_t& dataSequence) {
    SmartTraffic::CamMessage message = {};
    message.msgType = static_cast<uint8_t>(SmartTraffic::MsgType::CamData);
    message.protocolVersion = SmartTraffic::PROTOCOL_VERSION;
    message.nodeId = NODE_ID;
    message.sequenceNumber = dataSequence++;
    message.vehicleCount = 2;
    message.confidence = 85;
    message.statusFlags = static_cast<uint8_t>(SmartTraffic::STATUS_OK);
    message.timestamp = nowMs;
    return SmartTraffic::EspNowHelper::sendMessage(MASTER_MAC, &message, sizeof(message));
}

bool sendHeartbeat(uint32_t nowMs, uint8_t& hbSequence) {
    SmartTraffic::HeartbeatMessage message = {};
    message.msgType = static_cast<uint8_t>(SmartTraffic::MsgType::Heartbeat);
    message.protocolVersion = SmartTraffic::PROTOCOL_VERSION;
    message.nodeId = NODE_ID;
    message.sequenceNumber = hbSequence++;
    message.statusFlags = static_cast<uint8_t>(SmartTraffic::STATUS_OK | SmartTraffic::STATUS_COMMUNICATION_OK);
    message.uptime = nowMs;
    return SmartTraffic::EspNowHelper::sendMessage(MASTER_MAC, &message, sizeof(message));
}

}  // namespace

static uint8_t gDataSequence = 0;
static uint8_t gHbSequence = 0;
static uint32_t gLastCamMs = 0;
static uint32_t gLastHbMs = 0;

void setup() {
    Serial.begin(115200);
    delay(300);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    printMacLabel("dummy-cam");
    if (!SmartTraffic::EspNowHelper::begin()) {
        Serial.println("esp_now_init failed");
        while (true) {
            delay(1000);
        }
    }
    if (!addMasterPeer()) {
        Serial.println("addPeer/addBroadcastPeer failed");
        while (true) {
            delay(1000);
        }
    }
    Serial.println("dummy-cam: sending CamMessage + Heartbeat (see master [hw-test] lines)");
}

void loop() {
    uint32_t nowMs = millis();
    if (nowMs - gLastCamMs >= SmartTraffic::CAM_SEND_INTERVAL_MS) {
        gLastCamMs = nowMs;
        if (!sendCam(nowMs, gDataSequence)) {
            Serial.println("send CamMessage failed");
        }
    }
    if (nowMs - gLastHbMs >= SmartTraffic::HEARTBEAT_INTERVAL_MS) {
        gLastHbMs = nowMs;
        if (!sendHeartbeat(nowMs, gHbSequence)) {
            Serial.println("send HeartbeatMessage failed");
        }
    }
    delay(5);
}

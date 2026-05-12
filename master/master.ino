#include "MasterNode.h"

#include <Arduino.h>
#include <WiFi.h>

MasterNode masterNode;

static void printBringUpMacAndChannel() {
    uint8_t mac[6] = {0};
    WiFi.macAddress(mac);
    Serial.printf("[bring-up] master STA MAC: %02X:%02X:%02X:%02X:%02X:%02X  WiFi channel: %u\n",
                  mac[0],
                  mac[1],
                  mac[2],
                  mac[3],
                  mac[4],
                  mac[5],
                  static_cast<unsigned>(WiFi.channel()));
    Serial.println("[bring-up] Copy STA MAC into MASTER_MAC on senders (cam_node/board_config.h or tests/esp_now_dummy_cam/board_config.h). Broadcast 0xFF*6 also works.");
}

void setup() {
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    Serial.println();
    if (!masterNode.begin()) {
        Serial.println("MasterNode startup completed with degraded radio status");
    }
    printBringUpMacAndChannel();
}

void loop() {
    uint32_t nowMs = millis();
    masterNode.update(nowMs);
    delay(SmartTraffic::MASTER_LOOP_TARGET_MS);
}

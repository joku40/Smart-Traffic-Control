#ifndef SMART_TRAFFIC_SHARED_ESPNOWHELPER_H
#define SMART_TRAFFIC_SHARED_ESPNOWHELPER_H

#include <esp_now.h>
#include <stddef.h>
#include <stdint.h>

namespace SmartTraffic {

class EspNowHelper {
public:
    EspNowHelper() = delete;

    static bool begin();
    static void end();
    static bool addPeer(const uint8_t peerMac[6], uint8_t channel = 0, bool encrypt = false);
    static bool addBroadcastPeer(uint8_t channel = 0);
    static bool removePeer(const uint8_t peerMac[6]);
    static bool hasPeer(const uint8_t peerMac[6]);
    static bool sendMessage(const uint8_t peerMac[6], const void* message, size_t length);
    static bool sendBroadcastMessage(const void* message, size_t length);
    static bool registerReceiveCallback(esp_now_recv_cb_t callback);
    static bool registerSendCallback(esp_now_send_cb_t callback);
};

}  // namespace SmartTraffic

#endif  // SMART_TRAFFIC_SHARED_ESPNOWHELPER_H

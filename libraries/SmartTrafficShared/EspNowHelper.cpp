#include "EspNowHelper.h"

#include <WiFi.h>
#include <string.h>

namespace SmartTraffic {
namespace {

constexpr uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

bool isValidMac(const uint8_t mac[6]) {
    return mac != nullptr;
}

}  // namespace

bool EspNowHelper::begin() {
    WiFi.mode(WIFI_STA);
    return esp_now_init() == ESP_OK;
}

void EspNowHelper::end() {
    esp_now_deinit();
}

bool EspNowHelper::addPeer(const uint8_t peerMac[6], uint8_t channel, bool encrypt) {
    if (!isValidMac(peerMac)) {
        return false;
    }
    if (hasPeer(peerMac)) {
        return true;
    }
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, peerMac, 6);
    peerInfo.channel = channel;
    peerInfo.encrypt = encrypt;
    peerInfo.ifidx = WIFI_IF_STA;
    return esp_now_add_peer(&peerInfo) == ESP_OK;
}

bool EspNowHelper::addBroadcastPeer(uint8_t channel) {
    return addPeer(BROADCAST_MAC, channel, false);
}

bool EspNowHelper::removePeer(const uint8_t peerMac[6]) {
    if (!isValidMac(peerMac) || !hasPeer(peerMac)) {
        return false;
    }
    return esp_now_del_peer(peerMac) == ESP_OK;
}

bool EspNowHelper::hasPeer(const uint8_t peerMac[6]) {
    return isValidMac(peerMac) && esp_now_is_peer_exist(peerMac);
}

bool EspNowHelper::sendMessage(const uint8_t peerMac[6], const void* message, size_t length) {
    if (!isValidMac(peerMac) || message == nullptr || length == 0) {
        return false;
    }
    return esp_now_send(peerMac, static_cast<const uint8_t*>(message), length) == ESP_OK;
}

bool EspNowHelper::sendBroadcastMessage(const void* message, size_t length) {
    return sendMessage(BROADCAST_MAC, message, length);
}

bool EspNowHelper::registerReceiveCallback(esp_now_recv_cb_t callback) {
    return esp_now_register_recv_cb(callback) == ESP_OK;
}

bool EspNowHelper::registerSendCallback(esp_now_send_cb_t callback) {
    return esp_now_register_send_cb(callback) == ESP_OK;
}

}  // namespace SmartTraffic

#include "Pca9548aMux.h"

#include <SmartTrafficShared.h>

Pca9548aMux::Pca9548aMux(uint8_t address)
    : address_(address),
      wire_(nullptr) {
}

bool Pca9548aMux::begin(TwoWire& wire) {
    wire_ = &wire;
    wire_->beginTransmission(address_);
    return wire_->endTransmission() == 0;
}

bool Pca9548aMux::selectChannel(uint8_t channel) {
    if (wire_ == nullptr || channel >= SmartTraffic::TOF_SENSOR_COUNT) {
        return false;
    }
    wire_->beginTransmission(address_);
    wire_->write(static_cast<uint8_t>(1 << channel));
    return wire_->endTransmission() == 0;
}

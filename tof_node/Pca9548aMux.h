#ifndef TOF_NODE_PCA9548AMUX_H
#define TOF_NODE_PCA9548AMUX_H

#include <Wire.h>
#include <stdint.h>

class Pca9548aMux {
public:
    explicit Pca9548aMux(uint8_t address);

    bool begin(TwoWire& wire);
    bool selectChannel(uint8_t channel);

private:
    uint8_t address_;
    TwoWire* wire_;
};

#endif  // TOF_NODE_PCA9548AMUX_H

#ifndef ENCODER_H
#define ENCODER_H

#include <Arduino.h>

class Encoder {
  public:
    Encoder(uint8_t clk_pin, uint8_t dt_pin, uint8_t sw_pin);
    void setup();
    int8_t read();
    bool buttonClicked();

  private:
    uint8_t _clkPin;
    uint8_t _dtPin;
    uint8_t _swPin;
    uint8_t _prev;
    int8_t _acc;
    bool _lastBtn = false;
    unsigned long _lastBtnAt;
};

#endif
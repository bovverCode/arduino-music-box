#include "Encoder.h"

#define BTN_WAIT_TIME_MS 30

Encoder::Encoder(uint8_t clk_pin, uint8_t dt_pin, uint8_t sw_pin) {
  _clkPin = clk_pin;
  _dtPin = dt_pin;
  _swPin = sw_pin;
}

void Encoder::setup() {
  pinMode(_clkPin, INPUT_PULLUP);
  pinMode(_dtPin,  INPUT_PULLUP);
  pinMode(_swPin,  INPUT_PULLUP);
  _prev = (digitalRead(_clkPin) << 1) | digitalRead(_dtPin);
  _acc = 0;
}

int8_t Encoder::read() {
  uint8_t clkVal = digitalRead(_clkPin);
  uint8_t dtVal = digitalRead(_dtPin);
  uint8_t now = (clkVal << 1) | dtVal;
  int8_t dir = 0;

  // To the left.
  if      (_prev == 0b00 && now == 0b10) dir = -1;
  else if (_prev == 0b10 && now == 0b11) dir = -1;
  else if (_prev == 0b11 && now == 0b01) dir = -1;
  else if (_prev == 0b01 && now == 0b00) dir = -1;
  // To the right;
  else if (_prev == 0b00 && now == 0b01) dir = 1;
  else if (_prev == 0b01 && now == 0b11) dir = 1;
  else if (_prev == 0b11 && now == 0b10) dir = 1;
  else if (_prev == 0b10 && now == 0b00) dir = 1;

  _prev = now;
  _acc += dir;
  
  if (_acc >= 4) {
    _acc = 0;
    return 1;
  }
  if(_acc <= -4) {
    _acc = 0;
    return -1;
  }

  return 0;
}

bool Encoder::buttonClicked() {
  if (millis() - _lastBtnAt < BTN_WAIT_TIME_MS) {
    return false;
  }
  
  bool now = digitalRead(_swPin);
  if (now == _lastBtn) {
    return false;
  }

  _lastBtn = now;
  _lastBtnAt = millis();

  return !now;
}


#include "Password.h"

#define ONE_PASS_TURN_LENGTH 5

// false = left, true = right.
const bool PASS[5] = {false, false, true, true, false};

Password::Password(Encoder* encoder, uint8_t buzzer_pin) {
  _encoder = encoder;
  _buzzerPin = buzzer_pin;
}

void Password::setup() {
  pinMode(_buzzerPin, OUTPUT);
  digitalWrite(_buzzerPin, LOW);
}

bool Password::processOpen() {
  if (_encoder->buttonClicked()) {
    fail();
    return false;
  }

  int8_t encoderTurn = _encoder->read();
  if (encoderTurn == 0) {
    return false;
  }

  _currentTurnValue += encoderTurn;
  

  if (_currentTurnValue >= ONE_PASS_TURN_LENGTH) {
    if (PASS[_currentStep]) {
      _currentStep++;
      _currentTurnValue = 0;
      tick();
    } else {
      fail();
    }
  } else if (_currentTurnValue <= -ONE_PASS_TURN_LENGTH) {
    if (!PASS[_currentStep]) {
      _currentStep++;
      _currentTurnValue = 0;
      tick();
    } else {
      fail();
    }
  }

  if (_currentStep >= sizeof(PASS) / sizeof(PASS[0])) {
    succeed();
    return true;
  }

  return false;
}

bool Password::processClose() {
  if (_encoder->buttonClicked()) {
    fail();
    return false;
  }

  int8_t encoderTurn = _encoder->read();
  if (encoderTurn >= 0) {
    return false;
  }

  _currentTurnValue += encoderTurn;

  if (_currentTurnValue <= -ONE_PASS_TURN_LENGTH) {
    _currentStep++;
    _currentTurnValue = 0;
  }

  if (_currentStep >= sizeof(PASS) / sizeof(PASS[0])) {
    succeed();
    return true;
  }

  return false;
}

void Password::processBuzz() {
  if (_buzzPlayCounter <= 0 && !_buzzIsPlaying) {
    digitalWrite(_buzzerPin, LOW);
    _buzzPlayTime = 0; 
    _buzzDelay = 0; 
    _buzzPlayCounter = 0;
    return;
  }

  if (_buzzIsPlaying && millis() - _buzzLastUpdatedAt >= _buzzPlayTime) {
    digitalWrite(_buzzerPin, LOW);
    _buzzLastUpdatedAt = millis();
    _buzzIsPlaying = false;
  } else if (!_buzzIsPlaying && millis() - _buzzLastUpdatedAt >= _buzzDelay) {
    digitalWrite(_buzzerPin, HIGH);
    _buzzPlayCounter--;
    _buzzLastUpdatedAt = millis();
    _buzzIsPlaying = true;
  }
}

void Password::tick() {
  if (_buzzPlayCounter > 0 || _buzzIsPlaying) {
    return;
  }
  _buzzPlayCounter = 1;
  _buzzPlayTime = 100;
  _buzzDelay = 0;
}

void Password::reset() {
  _currentStep = 0;
  _currentTurnValue = 0;
}

void Password::fail() {
  _buzzPlayCounter = 3;
  _buzzPlayTime = 100; 
  _buzzDelay = 100; 
  reset();
}

void Password::succeed() {
  _buzzPlayCounter = 1;
  _buzzPlayTime = 1000; 
  _buzzDelay = 0; 
  reset();
}
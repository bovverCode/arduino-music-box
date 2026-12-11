#ifndef PASSWORD_H
#define PASSWORD_H

#include "Encoder.h"
#include "Arduino.h"

class Password {
  public:
    Password(Encoder* encoder, uint8_t buzzer_pin);
    void setup();
    bool processOpen();
    bool processClose();
    void processBuzz();

  private:
    Encoder* _encoder;
    uint8_t _buzzerPin;
    uint8_t _currentStep = 0;
    int8_t _currentTurnValue = 0;
    int8_t _buzzPlayCounter = 0;
    uint16_t _buzzDelay = 0;
    uint16_t _buzzPlayTime = 0; 
    unsigned long _buzzLastUpdatedAt = 0;
    bool _buzzIsPlaying = false;
    void reset();
    void fail();
    void succeed();
    void tick();
};

#endif
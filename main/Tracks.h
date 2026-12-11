#ifndef TRACKS_H
#define TRACKS_H

#include <Arduino.h>

#define EFFECT_BASS    0
#define EFFECT_NOTE    1
#define EFFECT_PALETTE 2
#define EFFECT_FADE    3

#define TICK_MS 4

struct LightEvent {
  uint8_t dt;
  uint8_t effect;
  uint8_t param;
};

class Tracks {
  public:
    static uint16_t length(uint8_t track);
    static LightEvent event(uint8_t track, uint16_t index);

    static uint8_t notePitch(uint8_t param) { 
      return param >> 4;
    }
    static uint8_t noteBright(uint8_t param) {
      return param & 15; // 15 = 1111
    }
    static unsigned long dtMs(uint8_t dt) {
      return (unsigned long) dt * TICK_MS;
    }
};

#endif
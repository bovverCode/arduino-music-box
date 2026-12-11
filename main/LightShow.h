#ifndef LIGHT_SHOW_H
#define LIGHT_SHOW_H

#define PALETTE_COUNT 5
#define FRAME_MS      25
#define PALETTE_SHIFT 50

#include <Arduino.h>
#include "Led.h"
#include "Tracks.h"

class LightShow {
  public:
    LightShow(Led* led);
    void start();
    void update();
    void render();
    void stop();
    void setTrackIndex(uint8_t track_index);
    bool isStarted();

  private:
    Led* _led;
    uint8_t _track_index = 0;
    uint8_t _hue_shift = 0;
    unsigned long _last_updated_at;
    bool _isStarted = false;
    uint16_t _event_index = 0;
    unsigned long _last_frame_at;
};

#endif
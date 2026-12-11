#ifndef LED_H
#define LED_H

#include <FastLED.h>
#define NUM_LEDS 36
#define LED_PIN 6

class Led {
  public:
    void setup();
    void fill(uint8_t hue_color, uint8_t brightness, bool isBass);
    void show() {
      FastLED.show();
    }
    void fade();
    void stop() {
      FastLED.clear(true);
    }

  private:
    CRGB _leds[NUM_LEDS];
};

#endif
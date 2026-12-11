#include "Led.h"

#define BASS_FADE_AMOUNT   40

void Led::setup() {
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(_leds, NUM_LEDS); 
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 400);
  FastLED.setBrightness(120);
}

void Led::fill(uint8_t hue_color, uint8_t brightness, bool isBass) {
  for (uint8_t index = 0; index < NUM_LEDS; index++) {
    if (!isBass && index % 2 == 0) {
      _leds[index] = CHSV(hue_color, 255, brightness);
    } else if(isBass && index % 2 != 0) {
      _leds[index] = CHSV(hue_color, 0, brightness);
    }
  }
}

void Led::fade() {
    // @todo do less bright on latest diods.
    for (uint8_t index = 0; index < NUM_LEDS; index++) {
    if (index % 2 != 0) {
      _leds[index].nscale8(255 - BASS_FADE_AMOUNT);
    }
  }
}

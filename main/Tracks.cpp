#include "Tracks.h"
#include <avr/pgmspace.h>

#include "track1.h"
#include "track2.h"
#include "track3.h"
#include "track4.h"
#include "track5.h"

static const uint8_t TRACKS_COUNT = 5;

static const LightEvent* const TRACK_TABLE[] PROGMEM = {
  TRACK_1, TRACK_2, TRACK_3, TRACK_4, TRACK_5
};

static const uint16_t TRACKS_LENGTHS[] PROGMEM = {
  TRACK_1_LEN, TRACK_2_LEN, TRACK_3_LEN, TRACK_4_LEN, TRACK_5_LEN
};

uint16_t Tracks::length(uint8_t track) {
  if (track < 1 || track > TRACKS_COUNT) {
    return 0;
  }

  return pgm_read_word(&TRACKS_LENGTHS[track - 1]);
}

LightEvent Tracks::event(uint8_t track, uint16_t index) {
  LightEvent e = {0, EFFECT_FADE, 0};

  if (index >= length(track)) {
    return e;
  }

  const LightEvent* arr = (const LightEvent*) pgm_read_word(&TRACK_TABLE[track - 1]);
  memcpy_P(&e, &arr[index], sizeof(e));
  return e;
}
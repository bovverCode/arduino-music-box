#include "LightShow.h"
#include <avr/pgmspace.h>

static const uint8_t PALETTE_HUE[PALETTE_COUNT][12] PROGMEM = {
  // 0 — фиолетовая, центр 215
  { 215, 218, 212, 221, 209, 224, 206, 227, 203, 230, 200, 233 },

  // 1 — красная, центр 230
  { 230, 233, 227, 236, 224, 239, 221, 242, 218, 245, 215, 248 },

  // 2 — синяя, центр 195
  { 195, 198, 192, 201, 189, 204, 186, 207, 183, 210, 180, 213 },

  // 3 — зелёная, центр 125
  { 125, 128, 122, 131, 119, 134, 116, 137, 113, 140, 110, 143 },

  // 4 — бирюзовая, центр 150
  { 150, 153, 147, 156, 144, 159, 141, 162, 138, 165, 135, 168 },
};

LightShow::LightShow(Led* led) {
  _led = led;
}

void LightShow::setTrackIndex(uint8_t track_index) {
  _track_index = track_index;
}

bool LightShow::isStarted() {
  return _isStarted;
}

void LightShow::stop() {
  _led->stop();
  _isStarted = false;
  _last_updated_at = 0;
  _last_frame_at = 0;
  _event_index = 0;
  _hue_shift = 0;
}

void LightShow::start() {
  if (_isStarted) {
    return;
  }

  _last_updated_at = millis();
  _last_frame_at = millis();
  _isStarted = true;
}

void LightShow::update() {
  if(!_isStarted) {
    return;
  }

  if (_event_index >= Tracks::length(_track_index)) {
    stop();
    return;
  }

  LightEvent event = Tracks::event(_track_index, _event_index);
  if (Tracks::dtMs(event.dt) > millis() -  _last_updated_at) {
    return;
  }

  _last_updated_at += Tracks::dtMs(event.dt);
  _event_index++;

  switch(event.effect) {
    case EFFECT_PALETTE:
      _hue_shift = event.param % 2 == 0 ? 0 : PALETTE_SHIFT;
      break;

    case EFFECT_BASS:
      _led->fill(
        0,  
        map(constrain(event.param, 1, 12), 1, 12, 40, 255),
        true
      );
      break;

    case EFFECT_NOTE:
      _led->fill(
        pgm_read_byte(&PALETTE_HUE[_track_index - 1][Tracks::notePitch(event.param)]) + _hue_shift,
        map(constrain(Tracks::noteBright(event.param), 6, 14), 6, 14, 40, 255),
        false
      );
      break;
  }
}

void LightShow::render() {
  if(!_isStarted) {
    return;
  }

  if (millis() - _last_frame_at < FRAME_MS) {
    return;
  }

  _last_frame_at = millis();
  _led->fade();
  _led->show();
}
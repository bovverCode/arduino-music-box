#include "Player.h"
#include <EEPROM.h>
#include "EepromMap.h"

Player::Player(int rxPin, int txPin, int busyPin) : _serial(rxPin, txPin) {
  _isPlaying = false;
  _busyPin = busyPin;
}

void Player::setup() {
  pinMode(_busyPin, INPUT_PULLUP);
  _serial.begin(9600);
  if (!_lib.begin(_serial, false)) {
    return;
  }
  delay(1000);
  _lib.volume(20);
  delay(100);
}

uint8_t Player::play() {
  if (_isPlaying) {
    return _trackIndex;
  }
  _trackIndex = getNextTrackIndex();
  _lib.play(_trackIndex);
  _isPlaying = true;
  return _trackIndex;
}

void Player::stop() {
  if (!_isPlaying) {
    return;
  }
  _lib.stop();
  _isPlaying = false;
}

bool Player::isPlaying() {
  return _isPlaying;
}

// BUSY = LOW, when sound is actually playing.
bool Player::isSounding() {
  return digitalRead(_busyPin) == LOW;
}

int Player::getNextTrackIndex() {
  int next_track = EEPROM.read(EE_LAST_TRACK);
  if (next_track < 1 || next_track >= TRACK_COUNT)  {
      saveLastTrackIndex(1);
      return 1;
  }
  next_track++;
  saveLastTrackIndex(next_track);
  return next_track;
}

void Player::saveLastTrackIndex(int track_index) {
  EEPROM.update(EE_LAST_TRACK, track_index);
}

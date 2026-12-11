#include "Lock.h"
#include <EEPROM.h>
#include "EepromMap.h"

#define LOCK_PAUSE        20
#define LOCK_PROCESS_TIME 600
#define LOCK_CLOSE_LENGTH 2300
#define LOCK_OPEN_LENGTH  1300

Lock::Lock(int pin) {
  _pin = pin;
}

void Lock::setup() {
  pinMode(_pin, OUTPUT);
  digitalWrite(_pin, LOW);
  _isOpen = EEPROM.read(EE_LOCK_STATE) == 1;
}

void Lock::open() {
  drive(LOCK_OPEN_LENGTH);

  _isOpen = true;
  EEPROM.update(EE_LOCK_STATE, 1);
  
}

void Lock::close() {
  drive(LOCK_CLOSE_LENGTH);

  _isOpen = false;
  EEPROM.update(EE_LOCK_STATE, 0);
}

bool Lock::isOpen() {
  return _isOpen;
}

void Lock::drive(uint16_t process_time) {
  unsigned long started_at = millis();
  while (millis() - started_at < LOCK_PROCESS_TIME) {
      digitalWrite(_pin, HIGH);
      delayMicroseconds(process_time);
      digitalWrite(_pin, LOW);
      delay(LOCK_PAUSE);
  }
}
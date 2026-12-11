#ifndef LOCK_H
#define LOCK_H

#include <Arduino.h>

class Lock {
  public:
    Lock(int pin);
    void setup();
    void open();
    void close();
    bool isOpen();

  private:
    int _pin;
    bool _isOpen;
    void drive(uint16_t process_time);
};

#endif
#ifndef PLAYER_H
#define PLAYER_H

#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

const int TRACK_COUNT = 5;

class Player {
  public:
    Player(int rxPin, int txPin, int busyPin);
    void setup();
    uint8_t play();
    void stop();
    bool isPlaying();
    bool isSounding();

  private:
    bool _isPlaying;
    int _busyPin;
    uint8_t _trackIndex = 0;
    DFRobotDFPlayerMini _lib;
    SoftwareSerial _serial;
    int getNextTrackIndex();
    void saveLastTrackIndex(int track_index);
};

#endif
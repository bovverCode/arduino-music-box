#include "Lock.h" 
#include "Player.h"
#include "Led.h"
#include "LightShow.h"
#include "Encoder.h"
#include "Password.h"

// #define PLAYER_RX   10
// #define PLAYER_TX   11

#define PLAYER_RX   11
#define PLAYER_TX   10
#define PLAYER_BUSY 12
#define LOCK_PIN    4
#define ENC_CLK_PIN 3
#define ENC_DT_PIN  2
#define ENC_SW_PIN  5 
#define BUZZER_PIN  7

#define BUSY_TIMEOUT 300

Lock lock(LOCK_PIN);
Player player(PLAYER_RX, PLAYER_TX, PLAYER_BUSY);
Led led;
LightShow ls(&led);
Encoder encoder(ENC_CLK_PIN, ENC_DT_PIN, ENC_SW_PIN);
Password password(&encoder, BUZZER_PIN);

unsigned long playStartedAt = 0;

void setup() {
  lock.setup();
  encoder.setup();
  password.setup();
  delay(2000);
  player.setup();
  led.setup();
}

void loop() {
  password.processBuzz();
  if (lock.isOpen()) {
    if (!player.isPlaying() && !ls.isStarted()) {
      ls.setTrackIndex(player.play());
      playStartedAt = millis();
    }
    if (playStartedAt != 0 && (player.isSounding() || millis() - playStartedAt > BUSY_TIMEOUT)) {
      ls.start();
      playStartedAt = 0;
    }
    ls.update();
    ls.render();
    if (password.processClose()) {
      password.processBuzz();
      player.stop();
      ls.stop();
      playStartedAt = 0;
      lock.close();
    }
    return;
  }

  if (password.processOpen()) {
    password.processBuzz();
    lock.open();
    ls.setTrackIndex(player.play());
    playStartedAt = millis();
  }
}
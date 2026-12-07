// Sound button with three modes:
//   No mode (on startup): a tap plays a random "no" sound.
//   Fun mode: a tap plays a random fun sound.
//   Yes mode: a tap plays a random "yes" sound.
//   2 quick taps switch between no and fun mode (or back to no mode from yes mode).
//   4 quick taps switch to yes mode, or from yes mode back to no mode.
// Never plays the same sound twice in a row. The sounds live in sounds.h, made by tools/make_sounds.py.
//
// The ESP8266's I2S pins are fixed: BCLK = 15, LRC = 2, DIN = RX.
// Button: COM to pin 5, NO to pin 4. Pin 5 is held LOW to act as the button's ground.
// Button light: + to pin 14, - to pin 12. Pin 12 is held LOW to act as the light's ground.
#include <ESP8266WiFi.h>
#include <core_esp8266_i2s.h>
#include "sounds.h"

const int SAMPLE_RATE = SOUND_SAMPLE_RATE;  // set by make_sounds.py
const int VOLUME_PERCENT = 40;     // 0 is silent, 100 is as loud as the recording
const int DOUBLE_TAP_MS = 350;     // each quick tap must come this soon after the one before
const int DEBOUNCE_MS = 30;        // ignore the switch's contact bounce after letting go
const int BUTTON_PIN = 4;
const int BUTTON_GROUND_PIN = 5;
const int LIGHT_PIN = 14;
const int LIGHT_GROUND_PIN = 12;

struct SoundGroup {
  const Sound *sounds;
  int count;
  int last;  // index of the sound that played last, or -1
};

SoundGroup noMode = {NO_SOUNDS, NO_SOUNDS_COUNT, -1};
SoundGroup funMode = {FUN_SOUNDS, FUN_SOUNDS_COUNT, -1};
SoundGroup yesMode = {YES_SOUNDS, YES_SOUNDS_COUNT, -1};
SoundGroup *mode = &noMode;

void playSound(const uint8_t *sound, int length) {
  for (int i = 0; i < length; i++) {
    int16_t s = (int32_t)MULAW_TABLE[pgm_read_byte(&sound[i])] * VOLUME_PERCENT / 100;
    i2s_write_lr(s, s);
  }
}

void playSilence(int ms) {
  long samples = (long)SAMPLE_RATE * ms / 1000;
  for (long i = 0; i < samples; i++) {
    i2s_write_lr(0, 0);
  }
}

void playBeep(float frequency, int ms) {
  long samples = (long)SAMPLE_RATE * ms / 1000;
  for (long i = 0; i < samples; i++) {
    int16_t s = 3000 * sin(2 * PI * frequency * i / SAMPLE_RATE);
    i2s_write_lr(s, s);
  }
}

// Two rising beeps for fun mode, three rising beeps for yes mode, two falling beeps for no mode.
void playModeChime() {
  if (mode == &funMode) {
    playBeep(660, 100);
    playSilence(50);
    playBeep(990, 100);
  } else if (mode == &yesMode) {
    playBeep(660, 80);
    playSilence(40);
    playBeep(880, 80);
    playSilence(40);
    playBeep(1100, 120);
  } else {
    playBeep(990, 100);
    playSilence(50);
    playBeep(660, 100);
  }
}

// Picks a random sound from the group, but never the one that just played.
int pickSound(SoundGroup &group) {
  if (group.count == 1) {
    return 0;
  }
  // ESP.random() uses the chip's hardware random number generator.
  if (group.last < 0) {
    return ESP.random() % group.count;
  }
  // Choose among the other sounds: pick from one fewer, then skip over the last one.
  int pick = ESP.random() % (group.count - 1);
  if (pick >= group.last) {
    pick++;
  }
  return pick;
}

bool buttonPressed() {
  // INPUT_PULLUP keeps the pin HIGH; pressing the button connects it to GND.
  return digitalRead(BUTTON_PIN) == LOW;
}

// Keeps the amp fed with silence while waiting; otherwise it can buzz.
void waitForRelease() {
  while (buttonPressed()) {
    playSilence(5);
  }
  playSilence(DEBOUNCE_MS);
}

// After a tap, watches briefly for another one.
bool anotherTapComing() {
  unsigned long start = millis();
  while (millis() - start < DOUBLE_TAP_MS) {
    if (buttonPressed()) {
      return true;
    }
    playSilence(5);
  }
  return false;
}

void setup() {
  // WiFi isn't used; turning the radio off makes the batteries last much longer.
  WiFi.mode(WIFI_OFF);
  WiFi.forceSleepBegin();

  pinMode(BUTTON_GROUND_PIN, OUTPUT);
  digitalWrite(BUTTON_GROUND_PIN, LOW);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  pinMode(LIGHT_GROUND_PIN, OUTPUT);
  digitalWrite(LIGHT_GROUND_PIN, LOW);
  pinMode(LIGHT_PIN, OUTPUT);
  digitalWrite(LIGHT_PIN, HIGH);

  i2s_begin();
  i2s_set_rate(SAMPLE_RATE);
}

// Counts a burst of quick taps, starting with the one already pressed.
int countTaps() {
  int taps = 1;
  waitForRelease();
  while (anotherTapComing()) {
    waitForRelease();
    taps++;
  }
  return taps;
}

void loop() {
  if (buttonPressed()) {
    int taps = countTaps();
    if (taps == 1) {
      mode->last = pickSound(*mode);
      playSound(mode->sounds[mode->last].samples, mode->sounds[mode->last].length);
    } else if (taps == 2) {
      mode = (mode == &noMode) ? &funMode : &noMode;
      playModeChime();
    } else if (taps >= 4) {
      mode = (mode == &yesMode) ? &noMode : &yesMode;
      playModeChime();
    }
    // 3 taps do nothing, so a sloppy double or quadruple tap doesn't switch to the wrong mode.
  }
  playSilence(5);
}

// Plays "Happy Birthday" through the MAX98357A, then repeats after a pause.
// Each time through, it fades in and ends up louder than the time before.
// The ESP8266's I2S pins are fixed: BCLK = 15, LRC = 2, DIN = RX.
#include <core_esp8266_i2s.h>

const int SAMPLE_RATE = 22050;
const int BEAT = 400;  // milliseconds per beat; smaller is faster

// Volume runs from 0 (silent) to 32767 (loudest).
const int START_VOLUME = 3000;  // how loud the first time through gets
const int VOLUME_STEP = 3000;   // how much louder each time gets
const int MAX_VOLUME = 18000;   // past this, start over quiet
const int FADE_IN_MS = 3000;    // how long each fade-in takes

// Note frequencies in Hz
const float NOTE_G4 = 392.00, NOTE_A4 = 440.00, NOTE_B4 = 493.88;
const float NOTE_C5 = 523.25, NOTE_D5 = 587.33, NOTE_E5 = 659.25, NOTE_F5 = 698.46, NOTE_G5 = 783.99;

// Each note is a pitch and a length in beats.
struct Note { float pitch; float beats; };

const Note song[] = {
  {NOTE_G4, 0.75}, {NOTE_G4, 0.25}, {NOTE_A4, 1}, {NOTE_G4, 1}, {NOTE_C5, 1}, {NOTE_B4, 2},           // Happy birthday to you
  {NOTE_G4, 0.75}, {NOTE_G4, 0.25}, {NOTE_A4, 1}, {NOTE_G4, 1}, {NOTE_D5, 1}, {NOTE_C5, 2},           // Happy birthday to you
  {NOTE_G4, 0.75}, {NOTE_G4, 0.25}, {NOTE_G5, 1}, {NOTE_E5, 1}, {NOTE_C5, 1}, {NOTE_B4, 1}, {NOTE_A4, 2},  // Happy birthday dear ...
  {NOTE_F5, 0.75}, {NOTE_F5, 0.25}, {NOTE_E5, 1}, {NOTE_C5, 1}, {NOTE_D5, 1}, {NOTE_C5, 3},           // Happy birthday to you
};

int16_t sineTable[256];  // one sound wave at full volume
uint32_t phase = 0;

int roundVolume = START_VOLUME;  // how loud this time through gets
long samplesThisRound = 0;       // how far into this time through we are

int currentVolume() {
  long fadeSamples = (long)SAMPLE_RATE * FADE_IN_MS / 1000;
  if (samplesThisRound >= fadeSamples) {
    return roundVolume;
  }
  return roundVolume * samplesThisRound / fadeSamples;
}

void playTone(float frequency, int ms) {
  uint32_t step = frequency * 4294967296.0 / SAMPLE_RATE;
  long samples = (long)SAMPLE_RATE * ms / 1000;
  for (long i = 0; i < samples; i++) {
    int16_t s = (int32_t)sineTable[phase >> 24] * currentVolume() / 32767;
    i2s_write_lr(s, s);
    phase += step;
    samplesThisRound++;
  }
}

void playSilence(int ms) {
  long samples = (long)SAMPLE_RATE * ms / 1000;
  for (long i = 0; i < samples; i++) {
    i2s_write_lr(0, 0);
    samplesThisRound++;
  }
}

void setup() {
  for (int i = 0; i < 256; i++) {
    sineTable[i] = 32767 * sin(2 * PI * i / 256);
  }
  i2s_begin();
  i2s_set_rate(SAMPLE_RATE);
}

void loop() {
  samplesThisRound = 0;
  for (const Note &n : song) {
    int length = n.beats * BEAT;
    // A short gap at the end of each note keeps repeated notes from blurring together.
    playTone(n.pitch, length * 0.9);
    playSilence(length * 0.1);
  }
  playSilence(3000);

  roundVolume += VOLUME_STEP;
  if (roundVolume > MAX_VOLUME) {
    roundVolume = START_VOLUME;
  }
}

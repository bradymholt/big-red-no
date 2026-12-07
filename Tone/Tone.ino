// Plays a rising four-note chime every two seconds through the MAX98357A.
// The ESP8266's I2S pins are fixed: BCLK = 15, LRC = 2, DIN = RX.
#include <core_esp8266_i2s.h>

const int SAMPLE_RATE = 22050;
const int VOLUME = 6000;  // up to 32767

int16_t sineTable[256];
uint32_t phase = 0;

void playTone(float frequency, int ms) {
  uint32_t step = frequency * 4294967296.0 / SAMPLE_RATE;
  long samples = (long)SAMPLE_RATE * ms / 1000;
  for (long i = 0; i < samples; i++) {
    int16_t s = sineTable[phase >> 24];
    i2s_write_lr(s, s);
    phase += step;
  }
}

void playSilence(int ms) {
  long samples = (long)SAMPLE_RATE * ms / 1000;
  for (long i = 0; i < samples; i++) {
    i2s_write_lr(0, 0);
  }
}

void setup() {
  for (int i = 0; i < 256; i++) {
    sineTable[i] = VOLUME * sin(2 * PI * i / 256);
  }
  i2s_begin();
  i2s_set_rate(SAMPLE_RATE);
}

void loop() {
  playTone(523.25, 200);  // C
  playTone(659.25, 200);  // E
  playTone(783.99, 200);  // G
  playTone(1046.50, 400); // high C
  playSilence(2000);
}

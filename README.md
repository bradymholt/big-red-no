# No Button

A big red arcade button that plays a random sound every time you press it. It starts out saying "no" in a dozen different ways, and switches to fun meme sounds or "yes" sounds with a few quick taps.

Built with an ESP8266 D1 mini, a MAX98357A I2S amplifier and a small speaker, running on 3 AA batteries.

## How to use it

| Quick taps | What happens |
|---|---|
| 1 | Plays a random sound from the current mode |
| 2 | Switches between no mode and fun mode (from yes mode, back to no mode) |
| 3 | Nothing, so a sloppy tap doesn't switch to the wrong mode |
| 4 | Switches to yes mode (from yes mode, back to no mode) |

It always starts in no mode. Two rising beeps mean fun mode, three rising beeps mean yes mode, and two falling beeps mean no mode. The same sound never plays twice in a row.

## Parts

- LOLIN (WEMOS) D1 mini (ESP8266)
- MAX98357A I2S amplifier with a 3 W speaker
- Adafruit Massive Arcade Button with LED (100 mm)
- 3 × AA battery pack
- Jumper wires

## Wiring

Pin labels are the ones printed on the back of the D1 mini.

| From | D1 mini pin |
|---|---|
| Amp BCLK | 15 |
| Amp LRC | 2 |
| Amp DIN | RX |
| Amp VIN, battery + | VBUS (spliced together) |
| Amp GND, battery − | GND (spliced together) |
| Button COM | 5 |
| Button NO | 4 |
| Button light + | 14 |
| Button light − | 12 |

Pins 5 and 12 are held LOW in code so they act as extra grounds for the button and its light, since the D1 mini has only one GND pin.

Never connect the battery to 3V3: that pin goes straight to the chip, which only handles 3.6 V. Don't connect the battery and USB at the same time.

## Building and uploading

The main project is in [`NoSound/`](NoSound). It needs the ESP8266 board package for Arduino and `arduino-cli`, which comes with the Arduino IDE.

```bash
arduino-cli compile --upload --fqbn esp8266:esp8266:d1_mini -p /dev/cu.usbserial-210 NoSound
```

Find the port with `ls /dev/cu.usbserial-*`.

## Adding or removing sounds

Sounds live in [`NoSound/audio/`](NoSound/audio) and are listed in [`NoSound/make_sounds.py`](NoSound/make_sounds.py), each with its mode (`no`, `fun` or `yes`). To change them, edit the list and rebuild `sounds.h` (needs Python 3 and ffmpeg):

```bash
cd NoSound
python3 make_sounds.py
```

The script trims leading silence, evens out the loudness and stores each clip as 8-bit mu-law at 16 kHz (16 KB per second). It stops with an error if the sounds won't fit in the board's program space, which holds about 47 seconds in total.

## Practice sketches

- [`Blink/`](Blink): blinks the built-in LED, slow then faster and faster
- [`Tone/`](Tone): plays a four-note chime through the amp
- [`HappyBirthday/`](HappyBirthday): plays "Happy Birthday", fading in and getting louder each time

## Sound credits

Most clips come from [myinstants.com](https://www.myinstants.com) and [Voicemod Tuna](https://tuna.voicemod.net). They belong to their original creators.

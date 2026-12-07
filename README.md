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

## Parts list

| Part | Notes |
|---|---|
| LOLIN (WEMOS) D1 mini (ESP8266), USB-C | Microcontroller. In Arduino, select the "LOLIN(WEMOS) D1 R2 & mini" board |
| MAX98357A I2S audio amplifier and 3 W speaker kit | Plays the sounds; comes with jumper wires |
| [Adafruit Massive Arcade Button with LED, 100 mm red](https://www.adafruit.com/product/1185) | The big button, with a microswitch and a built-in LED |
| 3 × AA battery holder | About 4.5 V with alkaline batteries |
| 3 × AA alkaline batteries | Rechargeable NiMH cells give only about 3.6 V, which is marginal |
| Jumper wires | For the button, its light and the battery |
| Lever connectors or solder and heat-shrink tubing | For the two power splices |
| USB-C data cable | For uploading code; some cables only charge |
| 3D-printed enclosure | See below |
| Small on/off switch (optional) | Mini toggle or round rocker, wired into the battery's red wire so the power can be turned off without opening the box |

## Enclosure

The case is 3D printed from this model on Thingiverse: [thing:2831058](https://www.thingiverse.com/thing:2831058). The bottom attaches with 2 screws.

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

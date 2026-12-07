# Big Red No

<a href="https://youtube.com/shorts/KX3SjuxZwEo"><img src="docs/video-thumbnail.jpg" alt="The finished button, glowing red in its black 3D-printed case. Click to watch the video on YouTube" width="320"></a>

[Watch it in action on YouTube](https://youtube.com/shorts/KX3SjuxZwEo)

A big red arcade button that plays a random sound every time you press it. It starts out saying "no" in a dozen different ways, and switches to fun meme sounds or "yes" sounds with a few quick taps.

Built with an ESP8266 D1 mini, a MAX98357A I2S amplifier and a small speaker, running on 3 AA batteries.

![Wiring diagram](docs/wiring.svg)

## How to use it

| Quick taps | What happens |
|---|---|
| 1 | Plays a random sound from the current mode |
| 2 | Switches between no mode and fun mode (from yes mode, back to no mode) |
| 3 | Nothing, so a sloppy tap doesn't switch to the wrong mode |
| 4 | Switches to yes mode (from yes mode, back to no mode) |

It always starts in no mode. Two rising beeps mean fun mode, three rising beeps mean yes mode, and two falling beeps mean no mode. The same sound never plays twice in a row.

## Parts list

| Part | Where to buy | Notes |
|---|---|---|
| LOLIN (WEMOS) D1 mini (ESP8266), USB-C | [LOLIN D1 mini](https://www.wemos.cc/en/latest/d1/d1_mini.html), or search Amazon for "D1 mini ESP8266" | Microcontroller. In Arduino, select the "LOLIN(WEMOS) D1 R2 & mini" board |
| MAX98357A I2S amplifier | [Adafruit 3006](https://www.adafruit.com/product/3006) | Plays the sounds. We used a MAX98357A and speaker kit from Amazon, which works the same |
| 3 W, 4 Ω speaker | [Adafruit 3351](https://www.adafruit.com/product/3351) | |
| Massive Arcade Button with LED, 100 mm red | [Adafruit 1185](https://www.adafruit.com/product/1185) | The big button, with a microswitch and a built-in LED |
| 3 × AA battery holder with on/off switch | [Adafruit 3287](https://www.adafruit.com/product/3287) | About 4.5 V with alkaline batteries |
| 3 × AA alkaline batteries | Any store | Rechargeable NiMH cells give only about 3.6 V, which is marginal |
| Female/female jumper wires | [Adafruit 1950](https://www.adafruit.com/product/1950) | For the amp, the button, its light and the battery |
| Mini panel-mount toggle switch (optional) | [Adafruit 3221](https://www.adafruit.com/product/3221) | Wired into the battery's red wire so the power can be turned off without opening the box. Use the middle terminal and one end terminal |
| Lever connectors (such as Wago 221), or solder and heat-shrink tubing | Hardware store or Amazon | For the two power splices |
| USB-C data cable | Any store | For uploading code; some cables only charge |
| 3D-printed enclosure | See below | |

## Enclosure

The case is 3D printed from this model on Thingiverse: [thing:2831058](https://www.thingiverse.com/thing:2831058). The bottom attaches with 2 screws.

## Wiring

See the diagram at the top. Pin labels are the ones printed on the back of the D1 mini. The big dots are splices, where wires are joined together.

| From | D1 mini pin |
|---|---|
| Amp BCLK | 15 |
| Amp LRC | 2 |
| Amp DIN | RX |
| Amp VIN, battery + | VBUS (spliced together) |
| Amp GND, battery − | GND (spliced together) |
| Button COM | 5 |
| Button NO | 4 |
| Button light +, − | Battery + and − splices, so it lights whenever the power is on |

Pin 5 is held LOW in code so it acts as a ground for the button, since the D1 mini has only one GND pin.

Never connect the battery to 3V3: that pin goes straight to the chip, which only handles 3.6 V. Don't connect the battery and USB at the same time.

## Building and uploading

The Arduino sketch is in [`BigRedNo/`](BigRedNo). It needs the ESP8266 board package for Arduino and `arduino-cli`, which comes with the Arduino IDE.

```bash
arduino-cli compile --upload --fqbn esp8266:esp8266:d1_mini -p /dev/cu.usbserial-210 BigRedNo
```

Find the port with `ls /dev/cu.usbserial-*`.

## Adding or removing sounds

Sounds live in [`audio/`](audio) and are listed in [`tools/make_sounds.py`](tools/make_sounds.py), each with its mode (`no`, `fun` or `yes`). To change them, edit the list and rebuild `sounds.h` (needs Python 3 and ffmpeg):

```bash
python3 tools/make_sounds.py
```

The script trims leading silence, evens out the loudness and stores each clip as 8-bit mu-law at 16 kHz (16 KB per second). It stops with an error if the sounds won't fit in the board's program space, which holds about 47 seconds in total.

## Sound credits

Most clips come from [myinstants.com](https://www.myinstants.com) and [Voicemod Tuna](https://tuna.voicemod.net). They belong to their original creators.

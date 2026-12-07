"""Builds BigRedNo/sounds.h from the audio clips listed below.

Run from anywhere:  python3 tools/make_sounds.py
Needs ffmpeg. Each clip is trimmed of leading silence, evened out in loudness, and stored as
8-bit mu-law at 16000 samples per second (16 KB per second of sound). Mu-law packs each sample
into one byte, spending more of its precision on quiet sounds, the way telephones do.
"""
import os
import re
import struct
import subprocess
import sys

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))

SAMPLE_RATE = 16000
SOUND_BUDGET = 760_000  # bytes of program space for sounds; the code itself needs the rest
TARGET_MEAN_DB = -15.0  # average loudness every clip is adjusted toward
PEAK_LIMIT_DB = -0.5    # never boost a clip so far that its loudest part clips

# Group "no" plays in no mode (the mode it starts in), "fun" in fun mode, "yes" in yes mode.
# (group, name in code, audio file, seconds to keep after the leading silence or None for all)
CLIPS = [
    ("no", "NO", "audio/no.mp3", None),
    ("no", "NO_WAV", "audio/no.wav", None),
    ("no", "ACE_VENTURA_NOOO", "audio/ace-ventura-nooo.mp3", 3.0),
    ("no", "TALKING_BEN_NO", "audio/talking-ben-no.mp3", None),
    ("no", "VADER_QUIET_NO", "audio/lord-vader-quiet-no.mp3", None),
    ("no", "VADER_NOOO", "audio/darth-vader-no-hq.mp3", 3.4),
    ("no", "MARIO_OH_NO", "audio/mario-ohhh-nooo.mp3", None),
    ("no", "CLEVELAND_NO_NO_NO", "audio/cleveland-brown-no-no-no-nooo.mp3", 3.4),
    ("no", "PVZ_NOOO", "audio/pvz-nooo.mp3", None),
    ("no", "TF2_NOPE", "audio/tf2-engineer-nope.mp3", None),
    ("no", "OH_NO_CARTOON", "audio/oh-no-cartoon.mp3", None),
    ("no", "DRAYMOND_NOPE", "audio/draymond-nope.mp3", None),
    ("yes", "MINION_YES", "audio/minion-yes.mp3", None),
    ("yes", "YES_LARA", "audio/yes-lara.mp3", None),
    ("fun", "CHICKEN_ON_TREE", "audio/chicken-on-tree.mp3", 3.0),
    ("fun", "HUH_CAT", "audio/huh-cat-meme.mp3", None),
    ("fun", "FBI_OPEN_THE_DOOR", "audio/fbi-open-the-door.mp3", None),
    ("fun", "AMONG_US_SUS", "audio/among-us-sus.mp3", 4.65),
    ("fun", "ANIME_WOW", "audio/anime-wow.mp3", None),
    ("fun", "SPONGEBOB_FAIL", "audio/spongebob-fail.mp3", None),
    ("fun", "ROBLOX_OOF", "audio/roblox-oof.mp3", None),
    ("fun", "SAD_TROMBONE", "audio/sad-trombone.mp3", None),
    ("fun", "BONK", "audio/bonk.mp3", None),
]

TRIM_START = "silenceremove=start_periods=1:start_threshold=-45dB"


def ffmpeg(args, data=None):
    return subprocess.run(["ffmpeg", "-v", "error", *args], input=data,
                          check=True, capture_output=True).stdout


def loudness(path, keep_seconds):
    out = subprocess.run(
        ["ffmpeg", "-hide_banner", "-i", path, "-af", f"{TRIM_START},atrim=0:{keep_seconds or 3600},volumedetect",
         "-f", "null", "-"], capture_output=True, text=True).stderr
    mean = float(re.search(r"mean_volume: (-?[\d.]+) dB", out).group(1))
    peak = float(re.search(r"max_volume: (-?[\d.]+) dB", out).group(1))
    return mean, peak


def encode(path, keep_seconds, gain_db):
    filters = f"{TRIM_START},atrim=0:{keep_seconds or 3600},volume={gain_db}dB"
    if keep_seconds:
        # Fade out instead of stopping with a click where the clip is cut short.
        filters += f",afade=t=out:st={keep_seconds - 0.3}:d=0.3"
    return ffmpeg(["-i", path, "-af", filters, "-ac", "1", "-ar", str(SAMPLE_RATE), "-f", "mulaw", "-"])


def mulaw_table():
    raw = ffmpeg(["-f", "mulaw", "-ar", str(SAMPLE_RATE), "-ac", "1", "-i", "-", "-f", "s16le", "-"],
                 data=bytes(range(256)))
    return struct.unpack("<256h", raw)


def write_group(f, group, table_name):
    names = [name for g, name, *_ in CLIPS if g == group]
    f.write(f"const Sound {table_name}[] = {{\n")
    for name in names:
        f.write(f"  {{SOUND_{name}, sizeof(SOUND_{name})}},\n")
    f.write("};\n")
    f.write(f"const int {table_name}_COUNT = sizeof({table_name}) / sizeof({table_name}[0]);\n\n")


total = 0
with open("BigRedNo/sounds.h", "w") as f:
    f.write("// Made by tools/make_sounds.py; edit that file and rerun it instead of editing this one.\n")
    f.write("#pragma once\n#include <Arduino.h>\n\n")
    f.write(f"const int SOUND_SAMPLE_RATE = {SAMPLE_RATE};\n\n")
    f.write("// Turns each stored mu-law byte back into a 16-bit sample.\n")
    f.write("const int16_t MULAW_TABLE[256] = {\n")
    table = mulaw_table()
    for i in range(0, 256, 16):
        f.write("  " + ", ".join(str(s) for s in table[i:i + 16]) + ",\n")
    f.write("};\n\n")

    for group, name, path, keep in CLIPS:
        mean, peak = loudness(path, keep)
        gain = round(min(TARGET_MEAN_DB - mean, PEAK_LIMIT_DB - peak), 1)
        data = encode(path, keep, gain)
        total += len(data)
        f.write(f"// {path}: {len(data) / SAMPLE_RATE:.2f} seconds, {gain:+} dB\n")
        f.write(f"const uint8_t SOUND_{name}[] PROGMEM = {{\n")
        for i in range(0, len(data), 24):
            f.write("  " + ",".join(str(b) for b in data[i:i + 24]) + ",\n")
        f.write("};\n\n")
        print(f"{group:>3} {name:<20} {len(data) / SAMPLE_RATE:5.2f} s {len(data) // 1024:4} KB  gain {gain:+}")

    f.write("struct Sound { const uint8_t *samples; int length; };\n\n")
    write_group(f, "no", "NO_SOUNDS")
    write_group(f, "fun", "FUN_SOUNDS")
    write_group(f, "yes", "YES_SOUNDS")

print(f"Total: {total // 1024} KB of {SOUND_BUDGET // 1024} KB ({total / SAMPLE_RATE:.1f} s)")
if total > SOUND_BUDGET:
    sys.exit(f"Too big by {(total - SOUND_BUDGET) // 1024} KB: shorten or remove clips.")

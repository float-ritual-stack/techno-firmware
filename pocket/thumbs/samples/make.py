#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""THUMBS' sampled kits, cut from MckAudio/MckSamplePacks (CC0). Writes <kit>/<sound>.wav and kits.json beside this file.
   python3 -I make.py PACKS_DIR [--demo OUT.wav]      needs numpy, scipy, soundfile"""
import json, os, sys
import numpy as np, soundfile as sf
from fractions import Fraction
from scipy.signal import butter, lfilter, resample_poly, sosfilt

HERE, SR = os.path.dirname(os.path.abspath(__file__)), 44100
SLOTS = ["kick", "low", "hats", "voice", "tick", "metal", "air"]
SIT = dict(kick=0, low=-3, voice=-6, drum=-4, tick=-7, metal=-8, hat=-10, air=-11)   # how far under the kick a sound sits, by what it is

# slot (or "spare"), NAME, source, role, seconds at most, then what is done to it:
#   slow: played at this speed   dark: low-pass Hz   drive: into a tanh   grit: held at this rate, 10 bits   choke: one cuts the other
KITS = {
  "808": ("808", [
    ("kick",  "808 KICK",   "TR8/BD/003_808_Bass_Drum_3",            "kick",  1.1, {}),
    ("low",   "808 TOM",    "TR8/TOMS/007_808_Low_Tom_Long",         "low",   .75, {}),
    ("hats",  "808 HAT",    "TR8/HATS/002_808_Closed_HiHat",         "hat",   .12, dict(dark=9000, choke=1)),
    ("voice", "808 CONGA",  "TR8/TOMS/019_808_Low_Conga",            "voice", .55, {}),
    ("tick",  "808 RIM",    "TR8/PERC/008_808_Rim_Shot",             "tick",  .10, {}),
    ("metal", "808 BELL",   "TR8/PERC/033_808_Cowbell",              "metal", .45, dict(dark=5000)),
    ("air",   "808 OPEN",   "TR8/HATS/001_808_Open_HiHat",           "air",   .45, dict(dark=8000, choke=1)),
    ("spare", "808 SNARE",  "TR8/SD/001_808_Snare_Drum_1",           "drum",  .25, dict(dark=7000)),
    ("spare", "808 CLAP",   "TR8/PERC/017_808_Hand_Clap",            "drum",  .30, dict(dark=6000)),
    ("spare", "808 SHAKER", "TR8/PERC/027_808_Maracas_Long",         "hat",   .12, dict(dark=9000)),
  ]),
  "909": ("909", [
    ("kick",  "909 KICK",   "TR8/BD/006_909_Bass_Drum_3",            "kick",  .55, {}),
    ("low",   "909 TOM",    "TR8/TOMS/016_909_Low_Tom_Long",         "low",   .60, {}),
    ("hats",  "909 HAT",    "TR8/HATS/008_909_Closed_HiHat",         "hat",   .16, dict(dark=8500, choke=1)),
    ("voice", "909 HIGH TOM", "TR8/TOMS/015_909_High_Tom_Short",     "voice", .30, {}),
    ("tick",  "909 RIM",    "TR8/PERC/009_909_Rim_Shot",             "tick",  .10, {}),
    ("metal", "909 SNARE",  "TR8/SD/005_909_Snare_Drum_1",           "drum",  .26, dict(dark=7500)),
    ("air",   "909 OPEN",   "TR8/HATS/007_909_Open_HiHat",           "air",   .48, dict(dark=8000, choke=1)),
    ("spare", "909 CLAP",   "TR8/PERC/019_909_Hand_Clap",            "drum",  .25, dict(dark=6500)),
    ("spare", "909 RIDE",   "TR8/HATS/027_909_Ride_Cymbal_Short",    "hat",   .55, dict(dark=7000)),
  ]),
  "dirt": ("DIRT", [
    ("kick",  "MUD KICK",   "TR8/BD/015_606_Bass_Drum_1",            "kick",  .70, dict(drive=3.5, dark=1400)),
    ("low",   "SLOW TOM",   "TR8/TOMS/037_606_Floor_Tom_Long",       "low",   .95, dict(slow=.62, drive=3, dark=900)),
    ("hats",  "DULL HAT",   "RD6/HATS/004",                          "hat",   .20, dict(slow=.70, grit=14700, dark=3600, choke=1)),
    ("voice", "SUNK NOISE", "TR8/TOMS/031_808_NoiseTom_Low",         "voice", .50, dict(slow=.50, drive=2.5, dark=1500)),
    ("tick",  "DEAD SNARE", "TR8/SD/016_606_Snare_Drum_4",           "tick",  .22, dict(slow=.75, drive=3, grit=11025, dark=2600)),
    ("metal", "RUST",       "TR8/HATS/025_606_Cymbal_Short",         "metal", .90, dict(slow=.40, drive=2, grit=14700, dark=2600)),
    ("air",   "WET CLAP",   "TR8/PERC/023_808_Noise_Clap_Long",      "air",   1.1, dict(slow=.55, drive=2, dark=1300)),
  ]),
  "hats": ("ALL HATS", [
    ("kick",  "SHORT KICK", "TR8/BD/001_808_Bass_Drum_1",            "kick",  .38, dict(dark=1200)),
    ("low",   "GIANT HAT",  "TR8/HATS/016_606_Closed_HiHat_Long",    "hat",   .45, dict(slow=.36, dark=3200)),
    ("hats",  "606 HAT",    "TR8/HATS/014_606_Closed_HiHat",         "hat",   .10, dict(dark=7500, choke=1)),
    ("voice", "TIN HAT",    "RD6/HATS/014",                          "hat",   .32, dict(slow=.80, grit=14700, dark=4500)),
    ("tick",  "PIN HAT",    "TR8/HATS/004_808_Closed_HiHat_Short",   "hat",   .05, dict(dark=10000)),
    ("metal", "909 DARK HAT", "TR8/HATS/010_909_Closed_HiHat_Short", "hat",   .16, dict(slow=.60, dark=5000)),
    ("air",   "606 LONG HAT", "TR8/HATS/015_606_Open_HiHat_Long",    "air",   .80, dict(dark=6500, choke=1)),
  ]),
}

# what a sound is, for the mark on its tiles, wherever it sits. Not listed: a kick or a hat
KIND = {
    "808 TOM": "tom", "808 CONGA": "tom", "808 RIM": "tick", "808 BELL": "metal", "808 SNARE": "snare", "808 CLAP": "snare",
    "909 TOM": "tom", "909 HIGH TOM": "tom", "909 RIM": "tick", "909 SNARE": "snare", "909 CLAP": "snare", "909 RIDE": "metal",
    "SLOW TOM": "tom", "SUNK NOISE": "voice", "DEAD SNARE": "snare", "RUST": "metal", "WET CLAP": "air",
}

def loud(x):                                                    # the loudest 100 ms, weighted as BS.1770 does (its two filters, designed at 48 kHz)
    y = resample_poly(np.pad(x, (0, SR // 5)), 160, 147)
    y = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, .73248077421585], y)
    y = lfilter([1, -2, 1], [1, -1.99004745483398, .99007225036621], y)
    return 10 * np.log10(np.convolve(y * y, np.ones(4800) / 4800).max() + 1e-12)

def cut(path, most, slow=1, dark=0, drive=0, grit=0, choke=0):
    x, r = sf.read(path, always_2d=True)
    x = x.mean(1)
    x = x[max(0, int(np.argmax(abs(x) > .01 * abs(x).max())) - 8):]
    f = Fraction(SR / r / slow).limit_denominator(600)
    x = resample_poly(x, f.numerator, f.denominator)
    x = x / abs(x).max()
    if drive: x = np.tanh(drive * x) / np.tanh(drive)
    if grit:                                                    # held samples, 10 bits: the folding is the point
        at = (np.floor(np.arange(len(x)) * grit / SR) * SR / grit).astype(int)
        x = np.round(x[at] * 512) / 512
    if dark: x = sosfilt(butter(2, dark, fs=SR, output="sos"), x)
    x = sosfilt(butter(1, 22, "high", fs=SR, output="sos"), x)
    e = np.convolve(x * x, np.ones(441) / 441, "same")          # ends 55 dB down, or where it is told to
    n = min(int(most * SR), int(np.nonzero(e > e.max() * 10 ** -5.5)[0][-1]) + 1, len(x))
    x, tail = x[:n].copy(), max(220, n // 4)
    x[-tail:] *= .5 + .5 * np.cos(np.linspace(0, np.pi, tail))
    x[:16] *= np.linspace(0, 1, 16)
    return x * 10 ** (-1.5 / 20) / abs(x).max()

def root(x):                                                    # the strongest low partial once the hit is over
    y = x[int(.03 * SR):int(.35 * SR)]
    s = abs(np.fft.rfft(y * np.hanning(len(y)), 1 << 17))
    return round(float(s[:int(700 / SR * (1 << 17))].argmax() * SR / (1 << 17)), 1)

def main():
    packs, out, all_x = sys.argv[1], [], {}
    for kit, (name, rows) in KITS.items():
        os.makedirs(os.path.join(HERE, kit), exist_ok=True)
        sounds = []
        for slot, label, src, role, most, how in rows:
            x = cut(os.path.join(packs, src + ".wav"), most, **how)
            file = f"{kit}/{label.lower().replace(' ', '-')}.wav"
            sf.write(os.path.join(HERE, file), x, SR, subtype="PCM_16")
            s = dict(slot=slot, kind=KIND.get(label, "kick" if role == "kick" else "hats"), name=label, file=file, db=round(-20 + SIT[role] - loud(x), 1), len=round(len(x) / SR, 3))
            if role in ("kick", "low", "voice") and "NOISE" not in label: s["root"] = root(x)
            if how.get("choke"): s["choke"] = how["choke"]
            s["from"] = src + ".wav"
            sounds.append(s); all_x[file] = x
            print(f"{kit:5} {slot:6}{label:13} {s['len']:.2f}s {s['db']:6.1f} dB  root {s.get('root', '-')}  {os.path.getsize(os.path.join(HERE, file)) / 1024:.0f} KB")
        top = max(s["db"] for s in sounds)                      # nothing is turned up: the quietest-by-nature is at 0
        for s in sounds: s["db"] = round(s["db"] - max(0, top), 1)
        out.append(dict(id=kit, name=name, sounds=sounds))
    with open(os.path.join(HERE, "kits.json"), "w") as f:
        f.write('{ "rate": %d, "slots": %s, "kits": [\n' % (SR, json.dumps(SLOTS)) + ",\n".join(
            '  { "id": "%s", "name": "%s", "sounds": [\n' % (k["id"], k["name"]) + ",\n".join("    " + json.dumps(s) for s in k["sounds"]) + " ] }" for k in out) + " ] }\n")
    if "--demo" in sys.argv: demo(out, all_x, sys.argv[sys.argv.index("--demo") + 1])

def demo(kits, xs, path):                                       # one beat, four bars a kit, twice round
    beat = dict(kick="X...X...X...X...", low="..x.......x..x..", hats="..x...x...x...x.", voice="...x......o.....", tick="....x..o....x...", metal="......o.......x.", air="..........x.....")
    step, hit = 60 / 118 / 4, {"X": 1, "x": .8, "o": .45}
    y, t0 = np.zeros(int((32 * 16 * step + 2) * SR)), 0
    for bar in range(32):
        kit = kits[bar // 4 % 4]
        for slot, grid in beat.items():
            s = next(s for s in kit["sounds"] if s["slot"] == slot)
            if bar % 4 == 0 and slot in ("voice", "metal", "air"): continue   # a bar of the plain groove, then the rest
            for i, c in enumerate(grid):
                if c == ".": continue
                x = xs[s["file"]] * 10 ** (s["db"] / 20) * hit[c]
                at = int((t0 + (i + (.18 if i & 1 else 0)) * step) * SR)
                y[at:at + len(x)] += x
        t0 += 16 * step
    sf.write(path, y * .89 / abs(y).max(), SR)

main()

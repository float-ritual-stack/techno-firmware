#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""FLIP's recordings, measured (the standard library alone). measure.py level A.wav | same A.wav B.wav LEVEL (B is A at that level) | alive A.wav FROM TO"""
import array
import math
import sys
import wave


def read(path):
    w = wave.open(path)
    assert w.getsampwidth() == 2 and w.getnchannels() == 2, path
    return array.array("h", w.readframes(w.getnframes()))


def db(x):
    return 20 * math.log10(x / 32768 + 1e-9)


def rms(a):
    return math.sqrt(sum(x * x for x in a) / max(1, len(a)))


def main():
    a = read(sys.argv[2])
    half = 44100                         # half a second of both channels
    if sys.argv[1] == "level":
        peak = max(max(a), -min(a))
        print(f"peak {db(peak):.1f} dBFS; loudness every 4 s, dB rms: " +
              " ".join(f"{db(rms(a[i:i + 8 * half])):.0f}" for i in range(0, len(a) - half, 8 * half)))
    elif sys.argv[1] == "same":          # after the first tenth of a second, in which the level comes up
        b = read(sys.argv[3])
        level = float(sys.argv[4])
        far = max(abs(x * level - y) for x, y in zip(a[8820:], b[8820:]))
        print(f"at {level:g} of its level, largest difference {far:.1f} of 32768 over {min(len(a), len(b)) / 88200:.0f} s, peak {max(max(a), -min(a))}")
        return 0 if far <= 2 and len(a) == len(b) and max(a) > 500 else 1
    else:                                # no half second of a join more than 15 dB under the quieter end of it
        t0, t1 = float(sys.argv[3]), float(sys.argv[4])
        v = [db(rms(a[i:i + half])) for i in range(int(t0 * 2) * half, int(t1 * 2) * half, half)]
        ends = min(sum(v[:4]) / 4, sum(v[-4:]) / 4)
        print(f"{t0:.0f}..{t1:.0f} s: quietest half second {min(v):.1f} dB, loudest {max(v):.1f}, the quieter end {ends:.1f}")
        return 0 if min(v) > ends - 15 else 1
    return 0


sys.exit(main())

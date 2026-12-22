#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""TIME MACHINE - how a render behaves with nobody at it, measured without ears.

    python3 tools/unattended.py OUT.wav [--bars 16] [--bpm 132] [--tsv FILE] [--rows FILE] [--no-table] [--totals]
    python3 tools/unattended.py --median A.rows.tsv B.rows.tsv ... [A-hot.rows.tsv ...] [--against OLD.rows.tsv ...]

"make unattended" does both: six seeds, 2400 s each, as the device is after a factory reset, and the medians, beside
those of the stage before (UBASE=s1) when its rows are in out/.

Reads OUT.wav (16-bit stereo, as tools/render.c writes it) and, when they are beside it, OUT.wav.events.csv and
OUT.wav.state.csv (render without quiet=1) and OUT.report.txt (the renderer's stdout, for the peak before the clamp).
Prints a line per window of --bars musical bars, then totals and a reading of where it stands still and where it jumps.

Stdlib only; the band filters are run by the ffmpeg on the PATH (numpy is on neither Python here). What each figure is:

  rms        10*log10(mean of v*v over both channels), dBFS, as render.c's own "rms" (a full-scale sine is -3.0)
  lo mid hi  the same after two cascaded 2nd-order Butterworths a side (24 dB/oct, -6 dB at the corner):
             under 100 Hz, 100 Hz..2 kHz, over 2 kHz. Channels are squared before they are summed
  cent       power-weighted mean frequency (Hz) of the mean spectrum of FRAMES 2048-sample Hann frames of L+R, placed
             through the window by the golden ratio (on no grid: evenly spaced frames all fell on a kick): SAMPLED,
             4.5 s of every window at 16 bars, not every sample. The kick and the sub hold most of the power, so it
             stays low; "hi" is the figure for the top
  on/bar     onsets a bar: a 10 ms frame where any band rises 6 dB or more over 20 ms and is above -50 dBFS, 50 ms apart
  sim1 sim4  the window's GROOVE against the one before and the one four before: each band's level in the 16
             sixteenths of the bar, averaged over the window's bars (dB, floored at -70); Pearson r a band (so level
             does not count), the mean of the three. 1 = the same bar shape
  ph1        the same against the one before with the bars NOT folded (16 x bars points a band): the whole phrase,
             so a fill, a break or a motif in another bar lowers it
  sil        seconds whose 50 ms frames are under -50 dBFS
  sec        the arranger's section at the window's start (F D P R), from the "sec" events
  ev         what happened in it: s section change, c cast change, d break, w THE WALL, f fit, C call, p phase
  d          distance to the window before (see DIST below): under 1 is "near-identical"
  st st2     the state it was put in (greedy: the first earlier state's first window within distance 1, else a new
             one); st2 the same at distance 2
  abrupt     a bar whose rms moves 6 dB or more against the bar before, or a band 9 dB with that band above -30 dBFS on
             one side; beside each the engine's marks within a bar and a half (C also while a CALL speaks, f through
             the bar of nothing and the tender bars a fit leaves: the floor is out for all of them). A clang is no
             mark (the world's one-shot has no event), but the bars it was struck in are counted (bars.csv, "clang")

The three bands do not add up to the whole (0.8 dB short on the shipped defaults): the filters are -6 dB at 100 Hz and
2 kHz, and the kick's power sits round the first corner. Compare a band with itself across renders, not with rms.
The engine is chaotic in its details: one knob a hundredth off moves a fit by 20 s and the count of states by 3 (see
the numbers for the same seed with the app's boot table). Run two seeds at least and read a change against that spread.

The bar grid is the engine's own: OUT.wav.bars.csv has where every bar began and how long it was (t, len). A bars.csv
from before those columns falls back on the kicks on step 0 in events.csv, bars with no kick filled in evenly; with no
events.csv the windows are --bars bars of --bpm.

From bars.csv too, a bar at a time ("the engine, a bar at a time"): the itch at the bar line, the kicks the itch took or
held back, the hat steps it has eroded, what of the top SOUNDED in the bar (hats and unz, claps, ticks: the engine counts
a hit only when its voice is played above -34 dB, TM_HEARD), and whether the tick's pattern runs while it is cast.

From bars.csv, when it has them: the hats' kept pattern (h_diff: stored thresholds and conditions that are not the bar
before's; a bar inside eight where one moved, with no hand's mutation in the bar before, is counted), and erosion against
the pattern's own steps (h_set). From the report: how far each row of the weather's table moved its knob (the walk rows by
the walks' share, the tension rows by the tension's), against the row's reach.

"calm" windows are those in which no bar began with the itch over 0.05; the states counted among them alone are the
ones the itch did not make (the plan: "more, and none added by the itch alone").

--rows FILE writes the figures the plan's table asks for, a "key<TAB>value" a line; --median reads several of those and
prints each row's median with the least and the most, and with --against the medians of another set of runs beside them
(the stage before). A rows file named X-hot.rows.tsv is the same seed with DEPTH and HEAT at 1 (--totals: levels only),
and is read against X.rows.tsv.
"""
import argparse, array, cmath, math, os, subprocess, sys, threading

SR = 44100
HOP = 441                    # 10 ms
FRAMES = 96                  # spectra a window, for the centroid; placed by the golden ratio, never on the grid
NFFT = 2048
FLOOR = -70.0
SIL_DB = -50.0
# DIST: two windows are "near-identical" when every term is under 1
D_BAND = 3.0                 # dB, any of the three bands
D_CENT = 0.25                # octaves of centroid
D_ONS = 2.0                  # onsets a bar
D_SIM = 0.15                 # 1 - pattern correlation
SEC = "FDPR"


def db(p):
    return 10.0 * math.log10(p + 1e-12)


def band_power(path, chain, out):
    """mean power of both channels in 10 ms frames, after an ffmpeg filter chain"""
    af = (chain + "," if chain else "") + "aeval=0.5*(val(0)*val(0)+val(1)*val(1)):c=mono"
    p = subprocess.Popen(["ffmpeg", "-v", "error", "-i", path, "-af", af, "-f", "f32le", "-ac", "1", "-"],
                         stdout=subprocess.PIPE)
    need = HOP * 4
    buf = b""
    while True:
        chunk = p.stdout.read(need * 2000)
        if not chunk:
            break
        buf += chunk
        n = len(buf) // need * need
        a = array.array("f")
        a.frombytes(buf[:n])
        buf = buf[n:]
        for i in range(0, len(a), HOP):
            out.append(sum(a[i:i + HOP]) / HOP)
    if p.wait():
        raise SystemExit("ffmpeg failed on " + path)


def fft_power(x, tw):
    """|X|^2 of a real block, radix 2, for bins 0..N/2"""
    n = len(x)
    j = 0
    a = list(x)
    for i in range(1, n):
        bit = n >> 1
        while j & bit:
            j ^= bit
            bit >>= 1
        j ^= bit
        if i < j:
            a[i], a[j] = a[j], a[i]
    a = [complex(v) for v in a]
    size = 2
    while size <= n:
        half, step = size >> 1, n // size
        for s in range(0, n, size):
            for k in range(half):
                w = tw[k * step] * a[s + k + half]
                u = a[s + k]
                a[s + k] = u + w
                a[s + k + half] = u - w
        size <<= 1
    return [v.real * v.real + v.imag * v.imag for v in a[:n // 2 + 1]]


def read_csv(path):
    if not os.path.exists(path):
        return None
    rows = [l.rstrip("\n").split(",") for l in open(path)]
    return rows[1:]


def read_table(path):
    """a csv with a header, as a list of dicts; None when it is not there"""
    if not os.path.exists(path):
        return None
    rows = [l.rstrip("\n").split(",") for l in open(path)]
    if not rows:
        return None
    return [dict(zip(rows[0], r)) for r in rows[1:]]


def med(v):
    v = sorted(v)
    return v[len(v) // 2] if len(v) % 2 else 0.5 * (v[len(v) // 2 - 1] + v[len(v) // 2]) if v else float("nan")


# the plan's table (docs/SWING.md, stage 4), a row a line: key in the rows file, what it is, the baseline's shape, the aim
TABLE = (
    ("itch_bars_pct", "bars with the itch over 0.05, %", "37..41", "under 15"),
    ("k_lost", "kicks the itch dropped", "-", "0"),
    ("k_held", "kicks the itch held back a 16th", "-", "-"),
    ("erode_bars", "bars with over half the hat steps eroded", "206 (seed 1)", "0"),
    ("h_inside", "bars inside eight whose stored hat thresholds moved", "no stored pattern", "0"),
    ("notop_pct", "bars with no top percussion sounding, %", "about half", "under 30"),
    ("tick_cast_off", "bars where the tick is cast and its pattern is off", "56..156", "0"),
    ("tick_cast_mute", "bars where the tick is cast and no tick sounded", "-", "-"),
    ("hi_peak_found", "hi band, PEAK less FOUNDATION, dB (windows' medians)", "PEAK not above", "6 or more"),
    ("hi_peak_dev", "hi band, PEAK less DEVELOPMENT, dB (windows' medians)", "-5.5, +1.1", "3 or more"),
    ("hi_peak_found_bar", "the same by the bar: PEAK less FOUNDATION, dB", "-", "-"),
    ("hi_peak_dev_bar", "the same by the bar: PEAK less DEVELOPMENT, dB", "-", "-"),
    ("rms", "whole rms, dBFS", "-7.4", "within 1 dB, no louder"),
    ("hot_rms", "DEPTH 1 and HEAT 1 less the defaults, rms dB", "not there", "within 1.5"),
    ("hot_lo", "DEPTH 1 and HEAT 1 less the defaults, lo band dB", "not there", "within 1"),
    ("states2_per80", "distinct states at twice DIST, per 80 windows", "27..29 of 61", "more"),
    ("states2_calm_per80", "the same among windows with no itch, per 80 of those", "-", "more"),
    ("states2_tone_per80", "the same by band, centroid and onsets (no pattern term)", "-", "more"),
    ("states_per80", "distinct states at DIST, per 80 windows", "47..51 of 61", "-"),
    ("wx_walk_short", "walk rows that moved their knob under half the reach", "no weather", "0"),
    ("wx_walk_least", "the walk row that moved least, of its reach", "no weather", "over 0.5"),
    ("wx_tens_short", "tens rows that moved their knob under half the reach", "no weather", "0"),
    ("wx_tens_least", "the tens row that moved least, of its reach", "no weather", "over 0.5"),
    ("abrupt", "abrupt bars", "13..22 in 30 min", "-"),
    ("abrupt_strict", "abrupt bars not beside a fit, CALL, break or wall", "0", "0"),
    ("abrupt_unmarked", "abrupt bars with no engine mark at all beside them", "0", "0"),
    ("abrupt_clang", "of those, bars a clang was struck in, or the bar after one", "-", "-"),
    ("rail", "samples at the rail", "0", "0"),
    ("clipped", "clipped before the clamp (the renderer's count)", "0", "0"),
    ("nonfinite", "non-finite samples (the renderer's count)", "0", "0"),
    ("guards", "times a guard emptied a filter (the renderer's count)", "not counted", "0"),
    ("peak", "peak in the wav", "0.900", "-"),
    ("fits", "fits", "4 in 30 min", "-"),
    ("sec_F_pct", "FOUNDATION, % of the time", "23, 16", "-"),
    ("sec_D_pct", "DEVELOPMENT, %", "-", "-"),
    ("sec_P_pct", "PEAK, %", "-", "-"),
    ("sec_R_pct", "RELEASE, %", "-", "-"),
    ("off_line", "section changes off a 16-bar line (but a fit's FOUNDATION)", "0", "0"),
    ("found_after_fit_min", "the shortest FOUNDATION after a fit, bars", "13 (seed 1, bar 499)", "16 or more"),
)


def read_rows(files):
    """rows files of several seeds, the -hot ones read against their own seed"""
    runs, hot = {}, {}
    for f in files:
        name = os.path.basename(f).replace(".rows.tsv", "")
        d = {}
        for l in open(f):
            k, _, v = l.rstrip("\n").partition("\t")
            try:
                d[k] = float(v)
            except ValueError:
                pass
        if name.endswith("-hot"):
            hot[name[:-4]] = d
        else:
            runs[name] = d
    for name, d in runs.items():
        h = hot.get(name)
        if h and "rms" in h and "rms" in d:
            d["hot_rms"] = h["rms"] - d["rms"]
            d["hot_lo"] = h["lo"] - d["lo"]
    return runs


def median_mode(files, against=None):
    """the rows files of several seeds: each row's median, least and most; beside them the medians of another set"""
    runs = read_rows(files)
    old = read_rows(against) if against else {}
    names, onames = sorted(runs), sorted(old)
    print("TIME MACHINE, unattended: %d runs (%s), medians. Measured, not heard." % (len(names), ", ".join(names)))
    if names:
        print("each %.0f s; the bar grid and the counts by the bar are the engine's own (bars.csv)" % runs[names[0]].get("seconds", 0))
    if onames:
        print("\"before\" is the median of %d runs of the stage before, the same seeds: %s" % (len(onames), ", ".join(onames)))

    def vals(rs, ns, key):
        return [rs[n][key] for n in ns if key in rs[n] and rs[n][key] == rs[n][key]]

    def num(v):
        return "%9.2f" % v if v == v else "%9s" % "-"
    head = "%-58s %9s %9s %9s %9s   %-18s %s" % ("measure", "before", "median", "least", "most", "the plan's baseline", "aim")
    print(head if onames else head.replace("   before", "         ", 1))
    for key, what, base, aim in TABLE:
        v, o = vals(runs, names, key), vals(old, onames, key)
        print("%-58s %s %s %s %s   %-18s %s" % (what, num(med(o)) if onames else " " * 9, num(med(v)), num(min(v)) if v else num(float("nan")),
                                             num(max(v)) if v else num(float("nan")), base, aim))
    print("a \"-\" under before: the stage before had no such thing to measure (no stored pattern, no weather), or its rows"
          " were written before that row was")
    print("the abrupt bars not beside a mark are listed in each run's measure (\"not beside one\")")
    keys = [k for k, _, _, _ in TABLE]
    for title, rs, ns in (("by run:", runs, names), ("by run, before:", old, onames)):
        if not ns:
            continue
        print("\n" + title)
        print("%-22s" % "key" + "".join("%12s" % n.replace("unattended-", "")[-10:] for n in ns))
        for k in keys:
            if any(k in rs[n] for n in ns):
                print("%-22s" % k + "".join("%12s" % (("%.2f" % rs[n][k]) if k in rs[n] else "-") for n in ns))


def bar_grid(events, total_s, bpm):
    """times (s) of every bar line. From the kicks on step 0; gaps (breaks, fits, the dark) are filled in evenly"""
    nominal = 240.0 / bpm
    k0 = [float(r[0]) for r in (events or []) if r[2] == "kick" and r[4] == "0"]
    if len(k0) < 8:
        n = int(total_s / nominal) + 1
        return [i * nominal for i in range(n + 1)], nominal, 0
    d = sorted(b - a for a, b in zip(k0, k0[1:]))
    bar = d[len(d) // 4]             # a low quartile: most gaps are one bar, some are many
    lines = []
    first = k0[0]
    n0 = int(round(first / bar))
    for i in range(n0):
        lines.append(first - (n0 - i) * (first / n0 if n0 else bar))
    filled = 0
    loc = bar                        # the bar as it runs here: the itch drags it by up to 4%
    for a, b in zip(k0, k0[1:]):
        n = max(1, int(round((b - a) / loc)))
        if n == 1:
            loc = b - a
        filled += n - 1
        for i in range(n):
            lines.append(a + (b - a) * i / n)
    t = k0[-1]
    while t <= total_s + bar:
        lines.append(t)
        t += bar
    return lines, bar, filled


def pearson(a, b):
    n = len(a)
    ma, mb = sum(a) / n, sum(b) / n
    va = sum((x - ma) ** 2 for x in a)
    vb = sum((x - mb) ** 2 for x in b)
    if va < 1e-9 and vb < 1e-9:
        return 1.0
    if va < 1e-9 or vb < 1e-9:
        return 0.0
    return sum((x - ma) * (y - mb) for x, y in zip(a, b)) / math.sqrt(va * vb)


def sim(a, b, key="fold"):
    return sum(pearson(x, y) for x, y in zip(a[key], b[key])) / 3.0


def dist_tone(a, b):
    """the distance without its pattern term: levels, bands, brightness and onsets alone"""
    terms = [abs(a[k] - b[k]) / D_BAND for k in ("lo", "mid", "hi")]
    terms.append(abs(math.log2(a["cent"] / b["cent"])) / D_CENT)
    terms.append(abs(a["ons"] - b["ons"]) / D_ONS)
    return max(terms)


def dist(a, b):
    return max(dist_tone(a, b), (1.0 - sim(a, b)) / D_SIM)


def mmss(t):
    return "%2d:%02d" % (int(t) // 60, int(t) % 60)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("wav", nargs="?")
    ap.add_argument("--median", nargs="+", metavar="ROWS")
    ap.add_argument("--against", nargs="*", metavar="ROWS")
    ap.add_argument("--rows")
    ap.add_argument("--totals", action="store_true")
    ap.add_argument("--bars", type=int, default=16)
    ap.add_argument("--bpm", type=float, default=132.0)
    ap.add_argument("--tsv")
    ap.add_argument("--no-table", action="store_true")
    a_ = ap.parse_args()
    if a_.median:
        return median_mode(a_.median, a_.against)
    if not a_.wav:
        ap.error("a wav, or --median")
    path, wbars, bpm = a_.wav, a_.bars, a_.bpm
    R = {}                           # the rows: what the plan's table asks for
    opt = {}
    if a_.tsv:
        opt["tsv"] = a_.tsv
    if a_.no_table:
        opt["no-table"] = 1

    # ---- the wav itself: exact totals
    raw = open(path, "rb").read()
    at = raw.find(b"data") + 8
    pcm = array.array("h")
    pcm.frombytes(raw[at:at + (len(raw) - at) // 4 * 4])
    del raw
    if sys.byteorder == "big":
        pcm.byteswap()
    nfr = len(pcm) // 2
    total_s = nfr / SR
    peak = max(max(pcm), -min(pcm)) / 32767.0
    at_rail = pcm.count(32767) + pcm.count(-32767) + pcm.count(-32768)
    rms_all = db(math.sumprod(pcm, pcm) / len(pcm) / 32767.0 ** 2)
    R.update(seconds=total_s, rms=rms_all, peak=peak, rail=at_rail)
    rep = os.path.splitext(path)[0] + ".report.txt"
    if os.path.exists(rep):
        for l in open(rep):
            if l.startswith("peak "):
                f = l.split()
                for k, key in (("clipped", "clipped"), ("non-finite", "nonfinite"), ("guards", "guards")):
                    if k in f:
                        R[key] = float(f[f.index(k) + 1])
            for kind in ("walk", "tens"):        # "weather: 21 of 21 walk rows moved ...; the least 1.86 of its reach"
                if l.startswith("weather: ") and " %s rows moved " % kind in l:
                    f = l.split()
                    R["wx_%s_short" % kind] = float(f[3]) - float(f[1])
                    R["wx_%s_least" % kind] = float(f[f.index("least") + 1])

    def write_rows():
        if a_.rows:
            with open(a_.rows, "w") as f:
                for k, v in R.items():
                    f.write("%s\t%.4f\n" % (k, v))

    # ---- band envelopes, by ffmpeg, four at once
    chains = {"full": "", "lo": "lowpass=f=100,lowpass=f=100",
              "mid": "highpass=f=100,highpass=f=100,lowpass=f=2000,lowpass=f=2000", "hi": "highpass=f=2000,highpass=f=2000"}
    env = {k: [] for k in chains}
    th = [threading.Thread(target=band_power, args=(path, c, env[k])) for k, c in chains.items()]
    for t in th:
        t.start()
    for t in th:
        t.join()
    nf = min(len(v) for v in env.values())
    cum = {}
    for k, v in env.items():
        c = [0.0] * (nf + 1)
        s = 0.0
        for i in range(nf):
            s += v[i]
            c[i + 1] = s
        cum[k] = c

    def mean(k, t0, t1):
        a = min(nf - 1, max(0, int(round(t0 * 100))))
        b = min(nf, max(a + 1, int(round(t1 * 100))))
        return (cum[k][b] - cum[k][a]) / (b - a)

    for k in ("lo", "mid", "hi"):
        R[k] = db(mean(k, 0, total_s))
    if a_.totals:                    # levels only: the same seed with a knob turned, read against the full measure
        print("== %s: %.0f s   rms %.1f dBFS   peak %.3f   at the rail %d   lo %.1f  mid %.1f  hi %.1f" %
              (os.path.basename(path), total_s, rms_all, peak, at_rail, R["lo"], R["mid"], R["hi"]))
        write_rows()
        return

    # ---- onsets: any band up 6 dB in 20 ms, above -50, 50 ms apart
    edb = {k: [db(x) for x in env[k][:nf]] for k in ("lo", "mid", "hi")}
    onsets = []
    last = -10
    for i in range(2, nf):
        if i - last < 5:
            continue
        for k in ("lo", "mid", "hi"):
            if edb[k][i] > -50.0 and edb[k][i] - edb[k][i - 2] >= 6.0:
                onsets.append(i * 0.01)
                last = i
                break
    # ---- silence, on 50 ms frames
    sil = [db((cum["full"][min(nf, i + 5)] - cum["full"][i]) / 5.0) < SIL_DB for i in range(0, nf - 4, 5)]

    # ---- the csvs
    events = read_csv(path + ".events.csv")
    state = read_csv(path + ".state.csv")
    brow = read_table(path + ".bars.csv")
    if brow and "len" not in brow[0]:
        brow = None                  # from before the engine's own bars
    if brow:
        lines = [float(r["t"]) for r in brow] + [float(brow[-1]["t"]) + float(brow[-1]["len"])]
        bar_len, filled = med([float(r["len"]) for r in brow]), 0
    else:
        lines, bar_len, filled = bar_grid(events, total_s, bpm)
        lines = [t for t in lines if t < total_s]
    nbar = len(lines) - 1
    marks = []                       # (t, letter)
    calls = []                       # [from, to]: a CALL speaks
    tender = []                      # [from, to]: a fit's bar of nothing and its tender bars
    secs = [(0.0, 0)]                # the arranger starts in FOUNDATION (tm_core.c, tm_init: sc_bars = 16)
    off_line = off_fit = 0
    last_fit = -1e9
    for r in events or []:
        t, e, a, b = float(r[0]), r[2], int(r[3]), int(r[4])
        if e == "sec":
            secs.append((t, a))
            marks.append((t, "s"))
            i = min(range(len(lines)), key=lambda j: abs(lines[j] - t))
            if i % 16 and a == 0 and t - last_fit < 24 * bar_len:
                off_fit += 1             # the FOUNDATION a fit comes back to: where the fit left it, on no line
            elif i % 16:
                off_line += 1
        elif e == "cast":
            marks.append((t, "c"))
        elif e == "drop":
            marks.append((t, "d"))
        elif e == "wall":
            marks.append((t, "w"))
        elif e == "fit":
            marks.append((t, "f"))
            last_fit = t
            tender.append([t, t + (b + 1) * bar_len])
        elif e == "call" and b:
            marks.append((t, "C"))
            calls.append([t, total_s])
        elif e == "phase" and t > 0:
            marks.append((t, "p"))
            if calls and calls[-1][1] == total_s and t > calls[-1][0] + 0.5:
                calls[-1][1] = t         # the phase after CALL: the memory has spoken

    def sec_at(t):
        s = 0
        for ts, a in secs:
            if ts <= t + 0.05:
                s = a
        return s

    # ---- windows
    tw = [cmath.exp(-2j * math.pi * k / NFFT) for k in range(NFFT // 2)]
    hann = [0.5 - 0.5 * math.cos(2 * math.pi * i / NFFT) for i in range(NFFT)]
    spec_all = [0.0] * (NFFT // 2 + 1)
    wins = []
    for w0 in range(0, nbar - wbars + 1, wbars):
        t0, t1 = lines[w0], lines[w0 + wbars]
        w = {"i": len(wins), "bar": w0, "t0": t0, "t1": t1}
        w["rms"] = db(mean("full", t0, t1))
        for k in ("lo", "mid", "hi"):
            w[k] = db(mean(k, t0, t1))
        w["pat"], w["fold"] = [], []
        for k in ("lo", "mid", "hi"):
            v = []
            for b in range(wbars):
                a, z = lines[w0 + b], lines[w0 + b + 1]
                for s in range(16):
                    v.append(max(FLOOR, db(mean(k, a + (z - a) * s / 16.0, a + (z - a) * (s + 1) / 16.0))))
            w["pat"].append(v)
            w["fold"].append([sum(v[s::16]) / wbars for s in range(16)])
        spec = [0.0] * (NFFT // 2 + 1)
        for f in range(FRAMES):
            s = int((t0 + (t1 - t0) * (((f + 0.5) * 0.6180339887) % 1.0)) * SR)
            s = max(0, min(nfr - NFFT, s))
            blk = pcm[2 * s:2 * (s + NFFT)]
            x = [(blk[2 * i] + blk[2 * i + 1]) * hann[i] for i in range(NFFT)]
            for i, p in enumerate(fft_power(x, tw)):
                spec[i] += p
        for i, p in enumerate(spec):
            spec_all[i] += p
        tot = sum(spec[1:])
        w["cent"] = sum(i * SR / NFFT * p for i, p in enumerate(spec) if i) / tot if tot > 0 else 1.0
        w["ons"] = sum(1 for t in onsets if t0 <= t < t1) / wbars
        w["sil"] = sum(0.05 for i, q in enumerate(sil) if q and t0 <= i * 0.05 < t1)
        w["sec"] = sec_at(t0)
        w["ev"] = "".join(m for t, m in marks if t0 - 0.05 <= t < t1 - 0.05)
        wins.append(w)
    nw = len(wins)

    # ---- repetition, states, runs, novelty
    states, states2 = [], []         # index of each state's first window; at DIST and at twice DIST
    new_at = []
    run = best_run = 1
    best_end = 0
    for i, w in enumerate(wins):
        w["sim1"] = sim(w, wins[i - 1]) if i >= 1 else float("nan")
        w["sim4"] = sim(w, wins[i - 4]) if i >= 4 else float("nan")
        w["ph1"] = sim(w, wins[i - 1], "pat") if i >= 1 else float("nan")
        w["d"] = dist(w, wins[i - 1]) if i else float("nan")
        w["dmin"] = min((dist(w, wins[j]) for j in range(i)), default=float("inf"))
        if w["dmin"] >= 1.0:
            new_at.append(i)
        for lim, sts, key in ((1.0, states, "st"), (2.0, states2, "st2")):
            for n, s in enumerate(sts):
                if dist(w, wins[s]) < lim:
                    w[key] = n
                    break
            else:
                w[key] = len(sts)
                sts.append(i)
        if i and w["d"] < 1.0:
            run += 1
            if run > best_run:
                best_run, best_end = run, i
        else:
            run = 1

    name = os.path.basename(path)
    print("== %s: %.0f s, %d bars of %.3f s (%.1f BPM), %d windows of %d bars (%.1f s)" %
          (name, total_s, nbar, bar_len, 240.0 / bar_len, nw, wbars, wbars * bar_len))
    if events is None:
        print("   no events.csv: fixed windows at --bpm, no sections, no marks")
    elif brow:
        print("   bar grid from the engine (bars.csv); %d of %d section changes off a 16-bar line, and %d more that are the FOUNDATION a fit comes back to"
              % (off_line, len(secs) - 1, off_fit))
    else:
        print("   bar grid from %d kicks on step 0; %d bars had none and were filled in evenly; %d of %d section changes off a 16-bar line"
              % (sum(1 for r in events if r[2] == "kick" and r[4] == "0"), filled, off_line, len(secs) - 1))
    if "no-table" not in opt:
        print("  w  bar    at    rms    lo   mid    hi  cent on/bar sim1 sim4  ph1  sil sec st st2    d  ev")
        for w in wins:
            print("%3d %4d %s %6.1f %5.1f %5.1f %5.1f %5.0f %5.1f %5.2f %5.2f %5.2f %4.1f  %s %3d %3d %4.1f  %s" %
                  (w["i"], w["bar"], mmss(w["t0"]), w["rms"], w["lo"], w["mid"], w["hi"], w["cent"], w["ons"], w["sim1"],
                   w["sim4"], w["ph1"], w["sil"], SEC[w["sec"] % 4], w["st"], w["st2"], w["d"], w["ev"]))
    if "tsv" in opt:
        with open(opt["tsv"], "w") as f:
            keys = ["i", "bar", "t0", "rms", "lo", "mid", "hi", "cent", "ons", "sim1", "sim4", "ph1", "sil", "sec", "st", "st2", "d", "dmin", "ev"]
            f.write("\t".join(keys) + "\n")
            for w in wins:
                f.write("\t".join(("%.3f" % w[k]) if isinstance(w[k], float) else str(w[k]) for k in keys) + "\n")

    # ---- totals
    def stat(k, ws=wins):
        v = sorted(w[k] for w in ws if w[k] == w[k])
        return (v[0], v[len(v) // 2], v[-1]) if v else (float("nan"),) * 3

    print("\n-- totals")
    print("rms %.1f dBFS   peak %.3f (in the wav)   samples at the rail %d" % (rms_all, peak, at_rail))
    if os.path.exists(rep):
        for l in open(rep):
            if l.startswith("peak "):
                print("renderer, before its clamp: " + l.strip())
    lo, mid, hi, full = (mean(k, 0, total_s) for k in ("lo", "mid", "hi", "full"))
    print("bands: lo %.1f  mid %.1f  hi %.1f dBFS   (their sum %.1f against the whole %.1f)" %
          (db(lo), db(mid), db(hi), db(lo + mid + hi), db(full)))
    tot = sum(spec_all[1:])
    print("centroid %.0f Hz (sampled)   onsets %.1f a bar (%d)" %
          (sum(i * SR / NFFT * p for i, p in enumerate(spec_all) if i) / tot, len(onsets) / max(1, nbar), len(onsets)))
    for k, lab in (("rms", "rms dB"), ("lo", "lo dB"), ("mid", "mid dB"), ("hi", "hi dB"), ("cent", "centroid Hz"),
                   ("ons", "onsets/bar"), ("sim1", "groove to previous"), ("sim4", "groove to 4 before"), ("ph1", "phrase to previous")):
        a, m, z = stat(k)
        print("  %-18s min %7.2f  median %7.2f  max %7.2f  spread %.2f" % (lab, a, m, z, z - a))
    nsil = sum(sil)
    longest = cur = 0
    long_at = 0
    for i, q in enumerate(sil):
        cur = cur + 1 if q else 0
        if cur > longest:
            longest, long_at = cur, i
    print("silence (< %.0f dBFS, 50 ms frames): %.1f s in all, the longest %.2f s ending %s" %
          (SIL_DB, nsil * 0.05, longest * 0.05, mmss(long_at * 0.05)))
    if events is not None:
        share = [0.0] * 4
        stays = [[] for _ in range(4)]
        for (t, a), (t2, _) in zip(secs, secs[1:] + [(total_s, 0)]):
            share[a % 4] += t2 - t
            stays[a % 4].append(t2 - t)
        print("sections: " + "  ".join("%s %.0f%% (%d times, %.0f s each on average)" %
              (n, 100 * share[i] / total_s, len(stays[i]), share[i] / max(1, len(stays[i])))
              for i, n in enumerate(("FOUNDATION", "DEVELOPMENT", "PEAK", "RELEASE"))))
        for i, n in enumerate("FDPR"):
            R["sec_%s_pct" % n] = 100 * share[i] / total_s
        R["off_line"] = off_line
        after = []                   # how long FOUNDATION lasts when a fit has sent the machine there
        for (t, a), (t2, _) in zip(secs, secs[1:]):
            if a == 0 and any(0 <= t - tf < 24 * bar_len for tf, m in marks if m == "f"):
                after.append((t2 - t) / bar_len)
        if after:
            R["found_after_fit_min"] = min(after)
            print("FOUNDATION after a fit: %s bars" % ", ".join("%.0f" % x for x in after))
        cnt = {}
        for t, m in marks:
            cnt[m] = cnt.get(m, 0) + 1
        R["fits"] = cnt.get("f", 0)
        print("marks: section changes %d, cast changes %d, breaks %d, walls %d, fits %d, calls %d, phase changes %d" %
              tuple(cnt.get(k, 0) for k in "scdwfCp"))
        fits = [t for t, m in marks if m == "f"]
        if fits:
            print("fits at " + ", ".join(mmss(t) for t in fits))
    if state:
        it = [float(r[5]) for r in state]
        print("itch: over 0.5 for %.0f%% of the time, at 0.95 or more for %.0f%%; first at 0.95 at %s" %
              (100 * sum(1 for x in it if x > 0.5) / len(it), 100 * sum(1 for x in it if x >= 0.95) / len(it),
               mmss(next((i for i, x in enumerate(it) if x >= 0.95), 0))))

    print("\n-- stillness and change (DIST: band %.0f dB, centroid %.2f oct, onsets %.0f a bar, pattern 1-r %.2f)" %
          (D_BAND, D_CENT, D_ONS, D_SIM))
    sizes = {}
    for w in wins:
        sizes[w["st"]] = sizes.get(w["st"], 0) + 1
    top = sorted(sizes.items(), key=lambda x: -x[1])[:5]
    print("distinct states: %d in %d windows; the largest: %s" %
          (len(states), nw, ", ".join("st %d x%d (%.0f%%)" % (s, n, 100.0 * n / nw) for s, n in top)))
    sizes2 = {}
    for w in wins:
        sizes2[w["st2"]] = sizes2.get(w["st2"], 0) + 1
    print("at twice DIST (6 dB, half an octave, 4 onsets, 1-r 0.30): %d states; the largest: %s" %
          (len(states2), ", ".join("st2 %d x%d (%.0f%%)" % (s, n, 100.0 * n / nw)
                                   for s, n in sorted(sizes2.items(), key=lambda x: -x[1])[:5])))
    R["states_per80"] = len(states) * 80.0 / max(1, nw)
    R["states2_per80"] = len(states2) * 80.0 / max(1, nw)
    tst = []                         # and what the pattern term does not make: a step that comes and goes by dice is a state to it
    for w in wins:
        if not any(dist_tone(w, c) < 2.0 for c in tst):
            tst.append(w)
    R["states2_tone_per80"] = len(tst) * 80.0 / max(1, nw)
    print("  by band, brightness and onsets alone (no pattern term): %d states at twice DIST (%.1f per 80)" %
          (len(tst), R["states2_tone_per80"]))
    if brow:                         # the states the itch did not make: counted among the windows no bar of which itched
        itch_bar = [float(r["itch"]) for r in brow]
        calm = [w for w in wins if max(itch_bar[w["bar"]:w["bar"] + wbars] or [0.0]) <= 0.05]
        cst = []
        for w in calm:
            if not any(dist(w, c) < 2.0 for c in cst):
                cst.append(w)
        if calm:
            R["states2_calm_per80"] = len(cst) * 80.0 / len(calm)
            print("  among the %d windows no bar of which began with the itch over 0.05: %d states at twice DIST (%.1f per 80)" %
                  (len(calm), len(cst), R["states2_calm_per80"]))
    R["windows"] = nw
    print("  windows within twice DIST of the one before: %d of %d;  of SOME earlier window: %d of %d" %
          (sum(1 for w in wins[1:] if w["d"] < 2.0), nw - 1, sum(1 for w in wins[1:] if w["dmin"] < 2.0), nw - 1))
    print("longest run of near-identical windows: %d (%.1f min), ending with window %d at %s" %
          (best_run, best_run * wbars * bar_len / 60, best_end, mmss(wins[best_end]["t1"]) if wins else "-"))
    near = sum(1 for w in wins[1:] if w["d"] < 1.0)
    print("windows near-identical to the one before: %d of %d;  to SOME earlier window: %d of %d" %
          (near, nw - 1, sum(1 for w in wins[1:] if w["dmin"] < 1.0), nw - 1))
    gaps = [(wins[b]["t0"] - wins[a]["t0"]) / 60 for a, b in zip(new_at, new_at[1:])]
    if gaps:
        g = sorted(gaps)
        print("a window unlike every earlier one: %d times; minutes between them: median %.1f, max %.1f; the last at %s"
              % (len(new_at), g[len(g) // 2], g[-1], mmss(wins[new_at[-1]]["t0"])))
        print("  at: " + " ".join(mmss(wins[i]["t0"]).strip() for i in new_at))
    new2 = [i for i, w in enumerate(wins) if w["dmin"] >= 2.0]
    gaps = sorted((wins[b]["t0"] - wins[a]["t0"]) / 60 for a, b in zip(new2, new2[1:]))
    if gaps:
        print("a window further than twice DIST from every earlier one: %d times; minutes between them: median %.1f, max %.1f"
              % (len(new2), gaps[len(gaps) // 2], gaps[-1]))
        print("  at: " + " ".join(mmss(wins[i]["t0"]).strip() for i in new2))
    if events is not None:
        a = sorted(w["d"] for w in wins[1:] if "s" in w["ev"])
        b = sorted(w["d"] for w in wins[1:] if "s" not in w["ev"])
        if a and b:
            print("distance to the window before: median %.1f with a section change in the window (%d), %.1f without (%d)"
                  % (a[len(a) // 2], len(a), b[len(b) // 2], len(b)))
        print("windows in which the engine marked nothing: %d of %d" % (sum(1 for w in wins if not w["ev"]), nw))
        hi_sec = {}
        for n_, nm in enumerate(("FOUNDATION", "DEVELOPMENT", "PEAK", "RELEASE")):
            ws = [w for w in wins if w["sec"] % 4 == n_]
            if ws:
                hi_sec[n_] = stat("hi", ws)[1]
                print("  windows starting in %-11s %2d: median rms %.1f  lo %.1f  mid %.1f  hi %.1f  centroid %.0f  onsets/bar %.1f" %
                      (nm, len(ws), stat("rms", ws)[1], stat("lo", ws)[1], stat("mid", ws)[1], stat("hi", ws)[1],
                       stat("cent", ws)[1], stat("ons", ws)[1]))
        if 2 in hi_sec and 0 in hi_sec:
            R["hi_peak_found"] = hi_sec[2] - hi_sec[0]
        if 2 in hi_sec and 1 in hi_sec:
            R["hi_peak_dev"] = hi_sec[2] - hi_sec[1]
    third = total_s / 3
    for n in range(3):
        ws = [w for w in wins if n * third <= w["t0"] < (n + 1) * third]
        if ws:
            print("  third %d: rms %.1f  lo %.1f  mid %.1f  hi %.1f  centroid %.0f  onsets/bar %.1f  new windows %d  states seen %d" %
                  (n + 1, stat("rms", ws)[1], stat("lo", ws)[1], stat("mid", ws)[1], stat("hi", ws)[1], stat("cent", ws)[1],
                   stat("ons", ws)[1], sum(1 for w in ws if w["dmin"] >= 1.0), len(set(w["st"] for w in ws))))

    # ---- abrupt: bar against the bar before
    print("\n-- abrupt: a bar whose rms moves 6 dB or more against the bar before, or a band 9 dB (that band above -30 on one side)")
    jumps = []
    prev = None
    for b in range(nbar):
        cur = {k: db(mean(k, lines[b], lines[b + 1])) for k in ("full", "lo", "mid", "hi")}
        if prev:
            dl = {k: cur[k] - prev[k] for k in cur}
            if abs(dl["full"]) >= 6.0 or any(abs(dl[k]) >= 9.0 and max(cur[k], prev[k]) > -30.0 for k in ("lo", "mid", "hi")):
                near_m = set(m for t, m in marks if lines[b] - bar_len * 1.5 <= t <= lines[b] + bar_len * 1.5)
                if any(c0 - bar_len * 1.5 <= lines[b] <= c1 + bar_len * 1.5 for c0, c1 in calls):
                    near_m.add("C")
                if any(c0 - bar_len * 1.5 <= lines[b] <= c1 + bar_len * 1.5 for c0, c1 in tender):
                    near_m.add("f")
                near_m = "".join(sorted(near_m))
                jumps.append((lines[b], b, dl, dl["full"], near_m))
        prev = cur
    unm = [j for j in jumps if not j[4]]
    strict = [j for j in jumps if not set(j[4]) & set("fCdw")]
    R.update(abrupt=len(jumps), abrupt_unmarked=len(unm), abrupt_strict=len(strict))
    clang = None                     # bars a clang was struck in (the renderer counts them from stage 2 on)
    if brow and "clang" in brow[0]:
        clang = [int(r["clang"]) for r in brow]
        rang = lambda b: any(0 <= q < len(clang) and clang[q] for q in (b - 1, b))
        R["abrupt_clang"] = sum(1 for j in unm if rang(j[1]))
    print("%d such bars (%.1f an hour); %d with no engine event within a bar and a half; %d not beside a fit, a CALL, a break or a wall" %
          (len(jumps), len(jumps) * 3600.0 / total_s, len(unm), len(strict)))
    for t, b, dl, sgn, m in strict[:12]:
        print("  not beside one: %s bar %4d  %+6.1f %+6.1f %+6.1f %+6.1f  %s%s" % (mmss(t), b, dl["full"], dl["lo"], dl["mid"], dl["hi"], m or "-",
              "  (a clang)" if clang and rang(b) else ""))
    if clang is not None:
        print("  of the %d with no event beside them, %d are a bar a clang was struck in or the bar after one" % (len(unm), R["abrupt_clang"]))
    by = {}
    for j in jumps:
        key = j[4] or "-"
        by[key] = by.get(key, 0) + 1
    print("  by the marks beside them: " + "  ".join("%s %d" % kv for kv in sorted(by.items(), key=lambda x: -x[1])))
    print("  down %d, up %d (by rms). The largest, as rms / lo / mid / hi dB:" %
          (sum(1 for j in jumps if j[3] < 0), sum(1 for j in jumps if j[3] >= 0)))
    for t, b, dl, sgn, m in sorted(jumps, key=lambda j: -abs(j[3]))[:14]:
        print("  %s bar %4d  %+6.1f %+6.1f %+6.1f %+6.1f  %s" % (mmss(t), b, dl["full"], dl["lo"], dl["mid"], dl["hi"], m))
    wj = sorted(((w["d"], w) for w in wins[1:]), key=lambda x: -x[0])[:8]
    print("the largest window-to-window distances: " + "  ".join("%s %.1f" % (mmss(w["t0"]).strip(), d) for d, w in wj))

    # ---- the engine's own account, a bar at a time
    if brow:
        nb = len(brow)
        B = [{k: float(v) for k, v in r.items()} for r in brow]
        top = [b["hats"] + b["claps"] + b["ticks"] for b in B]
        itchy = sum(1 for b in B if b["itch"] > 0.05)
        notop = [i for i in range(nb) if top[i] == 0]
        tick_cast = [b for b in B if int(b["cast"]) >> 6 & 1]
        t_off = sum(1 for b in tick_cast if not b["tk_on"])
        t_mute = sum(1 for b in tick_cast if b["ticks"] == 0)
        # over half the hat steps: of the pattern's own steps when the bar says how many it has (h_set), else of sixteen
        erode = sum(1 for b in B if (b["erode"] * 2 > b["h_set"] if b.get("h_set", 0) > 0 else b["erode"] > 8))
        k_lost, k_held = sum(b["k_lost"] for b in B), sum(b["k_held"] for b in B)
        print("\n-- the engine, a bar at a time (%d bars that are over; bars.csv)" % nb)
        print("the itch over 0.05 at the bar line: %d bars (%.1f%%); kicks it dropped %d, held back a 16th %d; bars with over half the hat steps eroded %d"
              % (itchy, 100.0 * itchy / nb, k_lost, k_held, erode))
        print("no top percussion sounding (no hat, unz, clap or tick above -34 dB): %d bars (%.1f%%)" % (len(notop), 100.0 * len(notop) / nb))
        for n_, nm in enumerate(("FOUNDATION", "DEVELOPMENT", "PEAK", "RELEASE")):
            inb = [i for i in range(nb) if int(B[i]["sec"]) == n_]
            if inb:
                z = [i for i in inb if top[i] == 0]
                print("  in %-11s %4d bars, %4d with none (%.0f%%); of those in a break %d, tender or hushed %d, under a CALL %d"
                      % (nm, len(inb), len(z), 100.0 * len(z) / len(inb), sum(1 for i in z if B[i]["brk"]),
                         sum(1 for i in z if B[i]["ten"]), sum(1 for i in z if B[i]["call"] >= 0)))
        print("the tick cast: %d bars; its pattern off in %d of them; no tick sounded in %d" % (len(tick_cast), t_off, t_mute))
        if "h_diff" in B[0]:         # the hats' kept pattern: it may move on an 8-bar line only (or under a hand: a "mut" event)
            mut_bars = set(int(r[1]) for r in events or [] if r[2] == "mut")
            inside = [i for i in range(1, nb) if i % 8 and B[i]["h_diff"] > 0 and (i - 1) not in mut_bars and i not in mut_bars]
            on8 = [i for i in range(8, nb, 8)]
            one = sum(1 for i in on8 if B[i]["h_new"] < 20 and B[i]["h_diff"] <= 1)
            allnew = sum(1 for i in on8 if B[i]["h_new"] == 20 and B[i]["h_diff"] > 1)
            print("the hats' stored thresholds: moved inside eight bars in %d bars; on %d 8-bar lines one was drawn again %d times, all of them %d, other %d"
                  % (len(inside), len(on8), one, allnew, len(on8) - one - allnew))
            R["h_inside"] = len(inside)
        hb = {}
        for i in range(min(nb, nbar)):
            hb.setdefault(int(B[i]["sec"]), []).append(db(mean("hi", lines[i], lines[i + 1])))
        print("hi band by the bar, median dBFS: " + "  ".join("%s %.1f (%d)" % (nm, med(hb[n_]), len(hb[n_]))
              for n_, nm in enumerate(("FOUNDATION", "DEVELOPMENT", "PEAK", "RELEASE")) if n_ in hb))
        if 2 in hb and 0 in hb:
            R["hi_peak_found_bar"] = med(hb[2]) - med(hb[0])
        if 2 in hb and 1 in hb:
            R["hi_peak_dev_bar"] = med(hb[2]) - med(hb[1])
        R.update(bars=nb, itch_bars_pct=100.0 * itchy / nb, k_lost=k_lost, k_held=k_held, erode_bars=erode,
                 notop_pct=100.0 * len(notop) / nb, tick_cast_off=t_off, tick_cast_mute=t_mute, tick_cast_bars=len(tick_cast))
    write_rows()


if __name__ == "__main__":
    main()

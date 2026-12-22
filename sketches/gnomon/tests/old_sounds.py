#!/usr/bin/env python3
"""Sounds kept with an older GNOMON must come through a newer one untouched: python3 old_sounds.py GNOMON_HOST

44-values.flash.gz is the FM-1's flash as the build of commit 14715b4 left it (44 values a sound), with sounds saved on keys 2, 6, 9
and 16; 52-values.flash.gz as 8f63287 left it, with sounds on keys 6 and 10. This starts the simulator with it, brings back every kept key, and compares every value with what lies in that
flash; then it saves one more, restarts, and compares them all again. When a value is added, nothing here changes. When a
build with more values has been published, add its flash beside this one (flash_dump in a host script) and to OLD."""
import gzip, pathlib, re, struct, subprocess, sys, tempfile

HERE = pathlib.Path(__file__).resolve().parent
OLD = [("44-values.flash.gz", 44), ("52-values.flash.gz", 52)]
SLOTS, MAGIC = 16, b"GNN1"

names = re.findall(r'^\s*\{ "([a-z.-]+)", "[^"]*", (?:"|SHAPES)', (HERE.parent / "core.c").read_text(), re.M)
host = pathlib.Path(sys.argv[1]).resolve()

for name, n in OLD:
    flash = gzip.decompress((HERE / name).read_bytes())
    at = flash.index(MAGIC, 0xD8000)
    used, last = struct.unpack_from("<Hh", flash, at + 4)
    kept = {k: struct.unpack_from(f"<{n}h", flash, at + 8 + 2 * n * k) for k in range(SLOTS) if used >> k & 1}

    def all_of_them(skip=()):
        for k, v in kept.items():
            if k not in skip:
                yield from (f"tapkey w{k}", "wait 60", f"expect at {k + 1}", "expect edited 0")
                yield from (f"expect {p} {x}" for p, x in zip(names, v))

    empty = next(k for k in range(SLOTS) if k not in kept)
    script = ["wait 600", f"expect at {last + 1}", *all_of_them(), "tap SAVE", "wait 50", f"tapkey w{empty}", "wait 100",
              f"expect at {empty + 1}", "reboot", "wait 600", f"expect at {empty + 1}", *all_of_them(), "expect bad 0"]
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        (d / "flash").write_bytes(flash)
        (d / "script.txt").write_text("\n".join(script) + "\n")
        r = subprocess.run([host, d / "script.txt", d], env={"FM1B_FLASH": str(d / "flash")}, capture_output=True, text=True)
    oks = len(re.findall(r"^  ok .* == ", r.stdout, re.M))
    want = sum(s.startswith("expect") for s in script)
    if r.returncode or oks != want:
        print("\n".join(s for s in r.stdout.splitlines() if not s.startswith("  ok")), r.stderr, sep="\n")
        sys.exit(f"old sounds: {name}: {oks} of {want} FAILED")
    print(f"old sounds: {name}: {len(kept)} kept sounds, {n} values each, untouched, also after another save: ok")

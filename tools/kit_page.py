#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The kit's page: every cut of parts/k_cuts.h, playable, from the same C the FM-1 runs.
    python3 tools/kit_page.py site/kit          writes site/kit/index.html, one file with everything in it
Needs a C compiler, and a clang that knows wasm32 with wasm-ld beside it: the system's, or Emscripten's (.emsdk)."""
import base64, pathlib, shutil, subprocess, sys, tempfile

root = pathlib.Path(__file__).resolve().parent.parent
out = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "site/kit")
sdk = root / ".emsdk" / "upstream" / "bin"
clang = next((c for c in (sdk / "clang", shutil.which("clang")) if c and pathlib.Path(c).exists()), None)
if not clang:
    sys.exit("no clang here, neither the system's nor .emsdk's")
with tempfile.TemporaryDirectory() as d:
    d = pathlib.Path(d)
    subprocess.run([shutil.which("cc") or "gcc", "-O1", "-DKIT_TABLES", f"-I{root}/parts", f"{root}/kit/kit.c", "-lm", "-o", d / "tables"], check=True)
    tables = subprocess.run([d / "tables"], check=True, capture_output=True, text=True).stdout.strip()
    subprocess.run([clang, "--target=wasm32", "-O2", "-std=c99", "-nostdlib", "-ffreestanding", "-Wall", "-Wno-unused-function", "-Wno-empty-body", f"-I{root}/parts",
                    "-Wl,--no-entry", "-Wl,-z,stack-size=65536", f"{root}/kit/kit.c", "-o", d / "kit.wasm"], check=True)
    wasm = base64.b64encode((d / "kit.wasm").read_bytes()).decode()
page = (root / "kit" / "page.html").read_text()
for mark, text in (("/*TABLES*/null", tables), ("WASM_BASE64", wasm)):
    assert page.count(mark) == 1, mark
    page = page.replace(mark, text)
out.mkdir(parents=True, exist_ok=True)
(out / "index.html").write_text(page)
print(f"{out}/index.html: {len(page) // 1024} KB")

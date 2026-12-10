# TIME MACHINE // FM-1
#   make setup     the pinned toolchains (JieLi, AC79 SDK files, Node, Python env, Emscripten): once
#   make test      host simulator + its scripted test, the engine's checks, the emulator under node
#   make web       the browser emulator: build/emu/
#   make fw        the firmware for a real FM-1: build/timemachine.fwsc
#   make preview   build the emulator, render SECS seconds of SEED, publish both to site/ (what the preview URL serves)
#   make m0        the 30-minute render alone: out/m0-seed$(SEED).wav and its csv files
SHELL := /bin/bash
CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wshadow
SECS ?= 1800
SEED ?= 1
PY := fm1-base/.venv/bin/python
NODE := fm1-base/.toolchain/node/bin/node
BUILD := $(PY) fm1-base/tools/build.py .
EMSDK := .emsdk
EMSDK_VERSION := 6.0.10
# as fm1-base's template release workflow pins it
EMSDK_COMMIT := a2b92777574c2feda07994cd4f1079a3dfc151f8
SRC := app.c app.h fm1.toml words.tsv dsp/tm_core.c dsp/tm_core.h

all: test

setup:
	git submodule update --init --recursive
	cd fm1-base && tools/setup_toolchain.sh
	test -d $(EMSDK) || git clone -q https://github.com/emscripten-core/emsdk.git $(EMSDK)
	git -C $(EMSDK) checkout -q $(EMSDK_COMMIT)
	$(EMSDK)/emsdk install $(EMSDK_VERSION) && $(EMSDK)/emsdk activate $(EMSDK_VERSION)

# --- the engine alone, on the desktop
build/render: tools/render.c dsp/tm_core.c dsp/tm_core.h
	@mkdir -p build
	$(CC) $(CFLAGS) -DTM_HOST_TAPS -Idsp dsp/tm_core.c tools/render.c -lm -o $@

m0: build/render
	@mkdir -p out
	build/render out/m0-seed$(SEED).wav $(SECS) $(SEED)

# same seed twice and in other block sizes gives the same audio; another seed does not; the core needs no libm
check: build/render
	@mkdir -p out
	@a=$$(build/render out/chk-a.wav 120 7 256 | tail -1); \
	 b=$$(build/render out/chk-b.wav 120 7 256 | tail -1); \
	 c=$$(build/render out/chk-c.wav 120 7 61 | tail -1); \
	 d=$$(build/render out/chk-d.wav 120 8 256 | tail -1); \
	 echo "seed 7: $$a | again: $$b | block 61: $$c | seed 8: $$d"; \
	 test "$$a" = "$$b" && test "$$a" = "$$c" && test "$$a" != "$$d" && echo "deterministic: ok"
	@$(CC) $(CFLAGS) -fno-stack-protector -Idsp -c dsp/tm_core.c -o build/tm_core.o && \
	 if nm -u build/tm_core.o | grep -q .; then echo "core has undefined symbols:"; nm -u build/tm_core.o; exit 1; \
	 else echo "core links nothing (no libm): ok"; fi
	@for f in a b c d; do rm -f out/chk-$$f.wav out/chk-$$f.wav.events.csv out/chk-$$f.wav.state.csv out/chk-$$f.wav.bars.csv; done

# --- the app: host simulator, browser emulator, firmware
host: build/host/timemachine_host
build/host/timemachine_host: $(SRC)
	@mkdir -p build
	$(BUILD) --host > build/host.log 2>&1 || { tail -40 build/host.log; exit 1; }
	@tail -1 build/host.log

web: build/emu/app.wasm
build/emu/app.wasm: $(SRC)
	@mkdir -p build
	source $(EMSDK)/emsdk_env.sh >/dev/null 2>&1; $(BUILD) --web > build/web.log 2>&1 || { tail -40 build/web.log; exit 1; }
	@tail -1 build/web.log

fw: build/timemachine.fwsc
build/timemachine.fwsc: $(SRC)
	@mkdir -p build
	$(BUILD) > build/fw.log 2>&1 || { tail -60 build/fw.log; exit 1; }
	@grep -E "^  ok|^package|^parts" build/fw.log

test: check host web
	build/host/timemachine_host tests/basic.txt build/host
	$(NODE) tests/emu_test.mjs build/emu

preview: web fw build/render
	tools/preview.sh $(SECS) $(SEED)

.PHONY: all setup m0 check host web fw test preview

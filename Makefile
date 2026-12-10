# TIME MACHINE // FM-1
#   make setup     the pinned toolchains (JieLi, AC79 SDK files, Node, Python env, Emscripten): once
#   make test      host simulator + its scripted test, the engine's checks, the emulator under node
#   make web       the browser emulator: build/emu/
#   make fw        the firmware for a real FM-1: build/timemachine.fwsc
#   make preview   build the emulator, render SECS seconds of SEED, publish both to site/ (what the preview URL serves)
#   make m0        the 30-minute render alone: out/m0-seed$(SEED).wav and its csv files
#   make tour      five and a half minutes with every CALL and the keys in it: out/tour.wav
#   make long      the four-hour check
SHELL := /bin/bash
CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wshadow
SECS ?= 1800
SEED ?= 1
JOBS ?= 8
# make tour: the five CALLs half a minute apart, then keys, the master filter, the swing and a touch
TOUR := call=20:0 call=50:1 call=80:2 call=110:3 call=140:4 agent=180:3:-1 agent=190:2:3 agent=200:1:5 \
	agent=210:1:4 agent=220:4:0 agent=235:3:6 agent=240:3:0 agent=250:2:1 agent=260:0:6 set=270:filter:0.2 \
	set=280:filter:1 set=290:swing:1 touch=300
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

build/checks: tools/checks.c dsp/tm_core.c dsp/tm_core.h
	@mkdir -p build
	$(CC) $(CFLAGS) -DTM_HOST_TAPS -Idsp dsp/tm_core.c tools/checks.c -lm -o $@

# the engine's checks (tools/checks.c), side by side: determinism in any block size, the arc and its itch, the CALLs,
# touches, the keys' agents, knob corners, and for every knob that its two ends differ the way its name says.
# Then: the core needs no libm. "make long" adds the four-hour run.
check: build/render build/checks
	@mkdir -p out/chk
	@build/checks list | xargs -P $(JOBS) -I{} sh -c 'build/checks {} > out/chk/{}.txt 2>&1 || echo {}' > out/chk/failed; \
	 for n in $$(build/checks list); do grep -h "^  " out/chk/$$n.txt | grep -v ": ok$$"; done; \
	 if [ -s out/chk/failed ]; then echo "engine checks FAILED:" $$(cat out/chk/failed); exit 1; fi; \
	 echo "engine checks: $$(build/checks list | wc -l) ok"
	@$(CC) $(CFLAGS) -fno-stack-protector -Idsp -c dsp/tm_core.c -o build/tm_core.o && \
	 if nm -u build/tm_core.o | grep -q .; then echo "core has undefined symbols:"; nm -u build/tm_core.o; exit 1; \
	 else echo "core links nothing (no libm): ok"; fi

long: build/checks
	build/checks long

# every CALL and every kind of key, one after the other: a tour for the ears (out/tour.wav)
tour: build/render
	@mkdir -p out
	build/render out/tour.wav 330 $(SEED) 256 quiet=1 $(TOUR)

# the tour, published beside the renders at /listen/
preview-tour: build/render web
	LABEL=tour EXTRA="256 $(TOUR)" tools/preview.sh 330 $(SEED)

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

.PHONY: all setup m0 check long tour preview-tour host web fw test preview

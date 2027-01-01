# TIME MACHINE // FM-1
#   make setup     the pinned toolchains (JieLi, AC79 SDK files, Node, Python env, Emscripten): once
#   make test      host simulator + its scripted test, the engine's checks, the emulator under node
#   make web       the browser emulator: build/emu/
#   make fw        the firmware for a real FM-1: build/timemachine.fwsc
#   make preview   build the emulator, render SECS seconds of SEED, publish both to site/ (what the preview URL serves)
#   make m0        the 30-minute render alone: out/m0-seed$(SEED).wav and its csv files
#   make tour      five and a half minutes with every CALL and the keys in it: out/tour.wav
#   make vibes     every vibe, forty seconds each, mixed in one after the other: out/vibes.wav
#   make sounds    the voices' knobs, the roll, the rumble and the unz, five and a half minutes: out/sounds.wav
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
	set=280:filter:0.5 set=290:swing:1 touch=300
# make scrunch: half a minute as it is, then SCRUNCH up, JUICE in, SNAP fast and slow, WHO to the top, all of it at once
SCRUNCH := set=30:scrunch:0.4 set=50:scrunch:0.8 set=70:scrunch:1 set=80:scrunch:0.5 set=80:juice:0.6 set=100:juice:1 \
	set=110:snap:1 set=125:snap:0 set=140:snap:0.6 set=140:who:1 set=160:scrunch:1 set=170:scrunch:0 set=170:juice:0
# make sounds: the kick's knobs and its modulator, the rumble, the roll and the unz, then the other voices' knobs
SOUNDS := set=0:unz:0 set=20:kick.tune:0 set=30:kick.tune:1 set=40:kick.tune:0.5 set=40:kick.env:0 set=50:kick.env:1 \
	set=60:kick.env:0.5 set=60:kick.tone:0 set=70:kick.tone:1 set=80:kick.tone:0.5 set=80:kick.target:0.12 \
	set=80:kick.rate:0.7 set=80:kick.depth:1 set=95:kick.shape:0.9 set=110:kick.depth:0 set=110:rumble:1 \
	set=125:roll:0.6 set=125:pluck:0.3 set=140:roll:1 set=140:pluck:0.8 set=155:unz:0.4 set=162:unz:1 set=170:kick.tune:0.6 \
	set=170:kick.env:0.3 set=190:roll:0 set=190:unz:0 set=190:rumble:0.5 set=190:kick.tune:0.5 set=190:kick.env:0.5 \
	set=190:pad.tone:0 set=200:pad.tone:1 set=210:pad.tone:0.5 set=210:pad.tune:0.1 set=220:pad.tune:0.9 \
	set=230:pad.tune:0.5 set=230:chord.level:1 set=230:chord.tone:1 agent=232:2:3 agent=236:2:3 set=240:chord.tune:0.9 \
	agent=242:2:3 agent=246:2:3 set=250:chord.level:0.5 set=250:chord.tone:0.5 set=250:chord.tune:0.5 \
	set=250:bleep.level:1 agent=252:2:4 agent=254:2:4 agent=256:2:4 set=258:bleep.tone:0 set=258:bleep.env:1 \
	agent=260:2:4 agent=262:2:4 agent=264:2:4 set=266:bleep.tune:0.9 agent=267:2:4 agent=268:2:4 \
	set=270:bleep.level:0.5 set=270:bleep.tone:0.5 set=270:bleep.env:0.5 set=270:bleep.tune:0.5 set=270:hats.level:1 \
	set=270:hats.tune:0 agent=271:1:5 agent=275:1:5 set=280:hats.tune:1 agent=281:1:5 agent=285:1:5 \
	set=290:hats.tune:0.5 set=290:hats.env:1 agent=291:1:5 agent=295:1:5 set=300:hats.env:0.5 set=300:hats.level:0.5 \
	set=300:sub.tune:0.9 set=310:sub.tune:0.1 set=320:sub.tune:0.5 set=320:sub.tone:1
PY := fm1-base/.venv/bin/python
NODE := fm1-base/.toolchain/node/bin/node
BUILD := $(PY) fm1-base/tools/build.py .
EMSDK := .emsdk
EMSDK_VERSION := 6.0.10
# as fm1-base's template release workflow pins it
EMSDK_COMMIT := a2b92777574c2feda07994cd4f1079a3dfc151f8
SRC := app.c app.h vibes.h fm1.toml words.tsv dsp/tm_core.c dsp/tm_core.h

all: test

setup:
	git submodule update --init --recursive
	cd fm1-base && tools/setup_toolchain.sh
	test -d $(EMSDK) || git clone -q https://github.com/emscripten-core/emsdk.git $(EMSDK)
	git -C $(EMSDK) checkout -q $(EMSDK_COMMIT)
	$(EMSDK)/emsdk install $(EMSDK_VERSION) && $(EMSDK)/emsdk activate $(EMSDK_VERSION)

# --- the engine alone, on the desktop
build/render: tools/render.c dsp/tm_core.c dsp/tm_core.h vibes.h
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

# every vibe, forty seconds each, mixed in one after the other as the VIBES page does it (out/vibes.wav)
VIBES := vibe=30.3:1 vibe=70.7:2 vibe=110.2:3 vibe=150.9:4 vibe=190.4:5 vibe=230.6:6 vibe=270.1:0
vibes: build/render
	@mkdir -p out
	build/render out/vibes.wav 300 $(SEED) 256 quiet=1 $(VIBES)

preview-vibes: build/render web
	LABEL=vibes EXTRA="256 $(VIBES)" tools/preview.sh 300 $(SEED)

# RITUAL as the app walks it: the five phases bleeding into each other over 16 bars, the temper all the way up
RITUAL := set=0:temper:1 bleed=16 vibe=0.5:7 vibe=75.3:8 vibe=150.7:9 vibe=225.2:10 vibe=300.9:11 vibe=375.4:7
ritual: build/render
	@mkdir -p out
	build/render out/ritual.wav 450 $(SEED) 256 quiet=1 $(RITUAL)

preview-ritual: build/render web
	LABEL=ritual EXTRA="256 $(RITUAL)" tools/preview.sh 450 $(SEED)

# the voices' own knobs, LOW's roll, rumble and unz, one after the other (out/sounds.wav)
sounds: build/render
	@mkdir -p out
	build/render out/sounds.wav 340 $(SEED) 256 quiet=1 $(SOUNDS)

scrunch: build/render
	@mkdir -p out
	build/render out/scrunch.wav 180 $(SEED) 256 quiet=1 $(SCRUNCH)

preview-scrunch: build/render web
	LABEL=scrunch EXTRA="256 $(SCRUNCH)" tools/preview.sh 180 $(SEED)

preview-sounds: build/render web
	LABEL=sounds EXTRA="256 $(SOUNDS)" tools/preview.sh 340 $(SEED)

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

# the sanitizers' flags, for the sketches' and studies' checks
SANFLAGS := -O1 -g -std=c99 -Wall -Wextra -Wshadow -fno-omit-frame-pointer -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all
SANENV := ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1
# the C, the phone pages and the TypeScript against tools/lint/baseline.json: a count may go down, never up (tools/lint/lint.mjs)
LINT_NODE := $(if $(wildcard $(NODE)),$(abspath $(NODE)),node)
tools/lint/node_modules: tools/lint/package-lock.json
	cd tools/lint && PATH="$(dir $(LINT_NODE)):$$PATH" npm ci --no-audit --no-fund
	touch $@
lint: tools/lint/node_modules
	@sketches/device_names.sh
	$(LINT_NODE) tools/lint/lint.mjs
lint-lower: tools/lint/node_modules
	$(LINT_NODE) tools/lint/lint.mjs --lower
.PHONY: lint lint-lower

# the sketches (the restart, 2026-12-14): make sketch S=NAME and the rest, sketches/sketch.mk
include sketches/sketch.mk
# the sound lab: make study S=NAME, study-check, preview-studies (studies/studies.mk)
include studies/studies.mk

.PHONY: all setup m0 check long tour sounds scrunch preview-scrunch vibes preview-sounds preview-tour preview-vibes host web fw test preview

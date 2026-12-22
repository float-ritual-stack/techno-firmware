SHELL := /bin/bash
BASE := ../fm1-base
BUILD := $(BASE)/.venv/bin/python $(BASE)/tools/build.py .
NODE := $(BASE)/.toolchain/node/bin/node
CFLAGS := -O2 -std=c99 -Wall -Wextra -Wshadow -ffp-contract=off -I$(BASE)/include
.PHONY: all host web fw check test preview listen stamp
all: test fw
stamp:
	python3 stamp.py
version.h: core.c core.h app.c app.h fm1.toml web/index.html words.tsv stamp.py
	python3 stamp.py
build/render: core.c core.h version.h render.c
	mkdir -p build
	$(CC) $(CFLAGS) core.c render.c -lm -o $@
build/checks: core.c core.h version.h checks.c
	mkdir -p build
	$(CC) $(CFLAGS) -fsanitize=undefined,address -fno-omit-frame-pointer core.c checks.c -lm -o $@
host: stamp
	$(BUILD) --host > build-host.log 2>&1 || { tail -50 build-host.log; exit 1; }
web: stamp
	source ../.emsdk/emsdk_env.sh >/dev/null 2>&1 && $(BUILD) --web > build-web.log 2>&1 || { tail -50 build-web.log; exit 1; }
fw: stamp
	$(BUILD) > build-fw.log 2>&1 || { tail -70 build-fw.log; exit 1; }
	tail -15 build-fw.log
check: build/checks
	build/checks
test: check host web
	build/host/fetch_host test.txt build/host
	$(NODE) emu_test.mjs
	$(NODE) emu_test.mjs 48000
listen: build/render
	python3 listening.py
preview: web
	mkdir -p build/play
	cp -r build/emu/. build/play/
	python3 stamp.py --preview
	cp -r web/words build/play/words

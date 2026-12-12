SHELL := /bin/bash
BASE := ../fm1-base
BUILD := $(BASE)/.venv/bin/python $(BASE)/tools/build.py .
.NOTPARALLEL:
.PHONY: test host fw web preview check-decks
test: host web check-decks
	$(BASE)/.toolchain/node/bin/node emu_test.mjs
host:
	$(BUILD) --host
	build/host/wiggle_host test.txt build/host
fw:
	$(BUILD)
web:
	source ../.emsdk/emsdk_env.sh >/dev/null 2>&1 && $(BUILD) --web
check-decks:
	mkdir -p build
	$(CC) -O2 -Wall -Wextra -I$(BASE)/include check_decks.c -lm -o build/check_decks
	build/check_decks
	$(CC) -O2 -Wall -Wextra -I$(BASE)/include check_creature.c -lm -o build/check_creature
	build/check_creature
preview: test
	mkdir -p ../site/wiggle/words
	for reel in cuts stack sculpt chew monster calls sugar duvet sock puddle; do ffmpeg -loglevel error -y -f s32le -ar 44100 -ac 2 -i build/$$reel.pcm -af volume=220 -b:a 192k ../site/wiggle/$$reel.mp3 || exit 1; done
	cp -r build/emu/. ../site/wiggle/
	cp web/words/*.json ../site/wiggle/words/
	cp build/host/*.png ../site/wiggle/
	$(BASE)/.venv/bin/python preview.py

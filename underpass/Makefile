SHELL := /bin/bash
BASE := ../fm1-base
BUILD := $(BASE)/.venv/bin/python $(BASE)/tools/build.py .
.NOTPARALLEL:
.PHONY: fw host web test preview bench
fw:
	$(BUILD)
host:
	$(BUILD) --host
	build/host/underpass_host test.txt build/host
web:
	source ../.emsdk/emsdk_env.sh >/dev/null 2>&1 && $(BUILD) --web
test: host web
	$(BASE)/.toolchain/node/bin/node emu_test.mjs
FM1_LIVE ?= fm1-live
bench: fw
	for speed in 100 240; do FM1_BENCH_KEYS='1200:C4,1500:C4^,2100:e3:+8,2600:e6:+12,3200:E4,3600:E4^,4200:HOME,4350:HOME^,5100:HOME,5250:HOME^,6100:ARP,7250:ARP^,7300:e4:+12,7600:e3:+10,8000:FX,8700:FX^,9200:EDIT,9400:EDIT^,9900:SAVE,11200:SAVE^' FM1_BENCH_WAV=build/$$speed.pcm FM1_BENCH_JSON=build/$$speed.json $(FM1_LIVE) --fwsc build/underpass.fwsc --mhz $$speed --bench 12000 || exit 1; done
preview: test
	mkdir -p ../site/underpass/words
	cp -r build/emu/. ../site/underpass/
	cp web/words/*.json ../site/underpass/words/
	$(CC) -O2 -Wall -I$(BASE)/include render.c -lm -o build/render
	build/render 0 >build/underpass.pcm
	build/render 1 >build/half-light.pcm
	build/render 2 >build/crank.pcm
	build/render 3 >build/spin.pcm
	for reel in underpass half-light crank spin; do ffmpeg -loglevel error -y -f s32le -ar 44100 -ac 2 -i build/$$reel.pcm -af 'volume=256,areverse,afade=t=in:d=3,areverse' -b:a 224k ../site/underpass/$$reel.mp3 || exit 1; done
	$(BASE)/.venv/bin/python preview.py

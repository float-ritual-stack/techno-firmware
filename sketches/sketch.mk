# TIME MACHINE sketches (sketches/README.md): small instruments on the same hardware foundation. Included by the Makefile.
#   make sketch S=NAME          host simulator + emulator, then the sketch's host test and the emulator test
#   make sketch-host S=NAME     the host simulator alone: build/sketch/NAME/build/host/NAME_host
#   make sketch-web S=NAME      the browser emulator alone: build/sketch/NAME/build/emu/
#   make sketch-fw S=NAME       the firmware image, under the device linker's checks: build/sketch/NAME/build/NAME.fwsc
#   make sketch-render S=NAME   SK_SECS seconds (180) of the core, its knob script SK_SCRIPT: out/sketch-NAME.wav + report
#   make sketch-check S=NAME    determinism, no NaN, peak under full scale, every knob audible alone, nothing linked, small frames
#   make preview-sketch S=NAME  the emulator at site/sketch/NAME/, a 3-minute render beside it, site/sketch/index.html
#   make sketch-install S=NAME  a release and the web installer for it at site/sketch/NAME/install/ (below; sketch-install-all)
# The build stages the sketch in build/sketch/NAME/ (sketches/common, parts/*.h, then the sketch's own files over them,
# and an fm1.toml from sketches/common/fm1.toml.in unless the sketch has one) and runs fm1-base's build there.
S ?= zero
SK_SECS ?= 180
SK_SEED ?= 1
SK_SCRIPT ?=
SK_AUD_tenement := 64                     # (the generative dials work over eight-bar lines)
SK_AUD_woe := 32                         # (a row is a bar, and the sparse pieces play a few notes in each)
SK_AUD_scab := 40                         # (it heals over some bars, and goes to another now and then)
SK_AUD ?= $(or $(SK_AUD_$(S)),16)                             # seconds each audibility render lasts: longer for a knob on a slow process
SKD := sketches/$(S)
SK_SCENES := $(shell cat $(SKD)/SCENES 2>/dev/null)      # sketches this one holds whole (sketches/flip): staged as folders inside it
SKB := build/sketch/$(S)
SKBUILD := $(PY) fm1-base/tools/build.py $(SKB)
SKNAME := $(shell echo $(S) | tr A-Z a-z)
SK_DEPS := $(wildcard $(SKD)/* $(SKD)/tests/*) $(wildcard sketches/common/*) $(wildcard parts/*.h)
SK_INC := -Isketches/common -Iparts -I$(SKD)
SK_CFLAGS := -O2 -std=c99 -Wall -Wextra -Wshadow $(SK_INC)
SK_CORE_WARN := -Wdouble-promotion -Wfloat-conversion -Werror      # the core: no double anywhere, said or implied

sketch-stage:
	@test -f $(SKD)/core.c -a -f $(SKD)/core.h || { echo "no sketch $(S): sketches/$(S)/core.c and core.h"; exit 1; }
	@case "$(S)" in common|fonts|words|index.html) echo "$(S) is a name the scaffold uses (sketches/common, site/sketch/fonts and words)"; exit 1;; esac
	@mkdir -p $(SKB)
	@find $(SKB) -maxdepth 1 -type f -delete; rm -rf $(SKB)/tests
	@mkdir -p $(SKB)/web && cp -pr sketches/common/web/. $(SKB)/web/
	@cp -p sketches/common/sk.h sketches/common/app.h sketches/common/sk_app.c sketches/common/words.tsv parts/*.h $(SKB)/
	@for n in $(SK_SCENES); do rm -rf $(SKB)/$$n; cp -pr sketches/$$n $(SKB)/$$n; done
	@cp -pr $(SKD)/. $(SKB)/
	@test -f $(SKD)/fm1.toml || sed -e 's/@NAME@/$(SKNAME)/g' -e 's/@TITLE@/$(shell echo $(S) | tr a-z A-Z)/g' \
	  sketches/common/fm1.toml.in > $(SKB)/fm1.toml

sketch-host: sketch-stage
	@$(SKBUILD) --host > $(SKB)/host.log 2>&1 || { tail -40 $(SKB)/host.log; exit 1; }
	@tail -1 $(SKB)/host.log

sketch-web: sketch-stage
	@source $(EMSDK)/emsdk_env.sh >/dev/null 2>&1; $(SKBUILD) --web > $(SKB)/web.log 2>&1 || { tail -40 $(SKB)/web.log; exit 1; }
	@tail -1 $(SKB)/web.log

sketch-fw: sketch-stage
	@$(SKBUILD) > $(SKB)/fw.log 2>&1 || { tail -60 $(SKB)/fw.log; exit 1; }
	@grep -E "^  ok|^  FAIL|^package" $(SKB)/fw.log

sketch: sketch-host sketch-web
	@if [ -f $(SKD)/tests/basic.txt ]; then mkdir -p $(SKB)/build/host-test; $(SKB)/build/host/$(SKNAME)_host $(SKD)/tests/basic.txt $(SKB)/build/host-test \
	   > $(SKB)/host-test.log 2>&1 || { tail -20 $(SKB)/host-test.log; echo "host test FAILED"; exit 1; }; \
	   tail -1 $(SKB)/host-test.log; else echo "(no sketches/$(S)/tests/basic.txt: no host test)"; fi
	@if [ -f $(SKD)/tests/picture_test.c ]; then $(CC) $(SK_CFLAGS) $(SKD)/core.c $(SKD)/tests/picture_test.c -o $(SKB)/picture_test -lm && $(SKB)/picture_test; fi
	@if [ -f $(SKD)/tests/take_test.c ]; then $(CC) $(SK_CFLAGS) $(SKD)/core.c $(SKD)/tests/take_test.c -o $(SKB)/take_test -lm && $(SKB)/take_test; fi   # the take is a hand's: nothing that moves by itself writes in it
	@if [ -f $(SKD)/tests/catch_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/catch_test.c -o $(SKB)/catch_test -lm && $(SKB)/catch_test; fi   # a caught loop is what was heard
	@if [ -f $(SKD)/tests/spot_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/spot_test.c -o $(SKB)/spot_test -lm && $(SKB)/spot_test; fi   # the volume of a place
	@if [ -f $(SKD)/tests/blocks_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/blocks_test.c -o $(SKB)/blocks_test -lm && $(SKB)/blocks_test; fi   # a preset in a loop, bent, is bent there only
	@if [ -f $(SKD)/tests/low_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/low_test.c -o $(SKB)/low_test -lm && $(SKB)/low_test; fi   # Low is still there after a hand on it
	@if [ -f $(SKD)/tests/solo_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/solo_test.c -o $(SKB)/solo_test -lm && $(SKB)/solo_test; fi   # one sound alone is as loud as it was, whatever is done to the others
	@if [ -f $(SKD)/tests/reset_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/reset_test.c -o $(SKB)/reset_test -lm && $(SKB)/reset_test; fi   # one sound as its preset made it, and back
	@if [ -f $(SKD)/tests/now_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/now_test.c -o $(SKB)/now_test -lm && $(SKB)/now_test; fi   # CHANGE NOW brings what FROM has lit
	@if [ -f $(SKD)/tests/who_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/who_test.c -o $(SKB)/who_test -lm && $(SKB)/who_test; fi   # who may move a sound, and what a solo in NOODLE holds
	@if [ -f $(SKD)/tests/steps_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/steps_test.c -o $(SKB)/steps_test -lm && $(SKB)/steps_test; fi   # what is drawn on a pattern's steps
	@if [ -f $(SKD)/tests/throw_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/throw_test.c -o $(SKB)/throw_test -lm && $(SKB)/throw_test; fi   # THROW IT on a pattern, an envelope, an LFO
	@if [ -f $(SKD)/tests/harsh.c ]; then $(CC) $(SK_CFLAGS) $(SKD)/core.c $(SKD)/tests/harsh.c -o $(SKB)/harsh -lm && $(SKB)/harsh; fi   # its pipes do not spit
	@if [ -f $(SKD)/tests/air_test.c ]; then $(CC) $(SK_CFLAGS) -O2 -DTN_ROOMY $(SKD)/core.c $(SKD)/tests/air_test.c -o $(SKB)/air_test -lm && $(SKB)/air_test; fi   # its noise stays behind the rest
	@if [ -f $(SKD)/tests/odd.c ]; then $(CC) $(filter-out -O2 -std=%,$(SK_CFLAGS)) -std=gnu99 -O3 -ffast-math -DTN_ROOMY $(SKD)/tests/odd.c -o $(SKB)/odd -lm && $(SKB)/odd; fi   # no preset and no take far outside the rest
	@$(NODE) tests/sketch_emu_test.mjs $(SKB)/build/emu

# (a sketch that is more than its core.c brings its own renderer and its own check: sketches/flip/tests/render.sh, check.sh)
ifneq ($(wildcard $(SKD)/tests/render.sh),)
$(SKB)/render: sketch-host
	@cp -p $(SKD)/tests/render.sh $@
else
$(SKB)/render: tools/sketch_render.c $(SK_DEPS)
	@mkdir -p $(SKB)
	$(CC) $(SK_CFLAGS) $(SK_CORE_WARN) -c $(SKD)/core.c -o $(SKB)/core-host.o
	$(CC) $(SK_CFLAGS) $(SKB)/core-host.o tools/sketch_render.c -lm -o $@

endif

$(SKB)/render-san: tools/sketch_render.c $(SK_DEPS)
	@mkdir -p $(SKB)
	$(CC) $(SANFLAGS) $(SK_INC) $(SKD)/core.c tools/sketch_render.c -lm -o $@

sketch-render: $(SKB)/render
	@mkdir -p out
	$(SKB)/render render out/sketch-$(S).wav $(SK_SECS) seed=$(SK_SEED) aud=$(SK_AUD) $(SK_SCRIPT)

# the core alone: nothing linked (no libm, no libc: nm -u), the largest stack frame (the audio interrupt's stack is
# 7936 bytes; SK_FRAME_MAX is what a core may take of it), then the renderer's checks, the last of them under the sanitizers
SK_FRAME_MAX ?= 1024
ifneq ($(wildcard $(SKD)/tests/check.sh),)
sketch-check:
	@$(SKD)/tests/check.sh
else
sketch-check: $(SKB)/render $(SKB)/render-san
	@if grep -nE '\((const +)?volatile[^()]*\* *\) *[^ &]' $(SKD)/*.[ch] sketches/common/*.h parts/*.h; then \
	 echo "a cast to a volatile pointer: the device build refuses it (it may only be of an object's own address)"; exit 1; fi
	@$(CC) -O2 -std=c99 -fno-stack-protector -fstack-usage $(SK_INC) -c $(SKD)/core.c -o $(SKB)/core.o
	@if nm -u $(SKB)/core.o | grep -q .; then echo "core links something (no libm, no libc on the FM-1):"; nm -u $(SKB)/core.o; exit 1; \
	 else echo "core links nothing: ok"; fi
	@sort -t'	' -k2 -n -r $(SKB)/core.su | head -1 | awk -F'\t' -v m=$(SK_FRAME_MAX) '{ if ($$2 + 0 > m) { print "largest frame " $$1 " " $$2 " B, over " m ": FAILED"; exit 1 } \
	   else print "largest frame: " $$2 " B (" $$1 "), under " m ": ok" }'
	@$(SKB)/render check seed=$(SK_SEED) aud=$(SK_AUD)
	@$(SANENV) $(SKB)/render-san check seed=$(SK_SEED) aud=$(SK_AUD) > $(SKB)/check-san.txt 2>&1 || { tail -20 $(SKB)/check-san.txt; echo "under the sanitizers FAILED"; exit 1; }; \
	 echo "the whole check again under the sanitizers (bounds, undefined behaviour, float-to-int): ok"
endif

# parts/: each compiles with the core's warnings as errors, links nothing, and runs finite and in range (tools/parts_test.c)
parts-check:
	@mkdir -p build/sketch
	@$(CC) -O2 -std=c99 -Wall -Wextra -Wshadow $(SK_CORE_WARN) -fno-stack-protector -Iparts -DPARTS_OBJ -c tools/parts_test.c -o build/sketch/parts.o
	@if nm -u build/sketch/parts.o | grep -q .; then echo "parts link something:"; nm -u build/sketch/parts.o; exit 1; else echo "parts link nothing: ok"; fi
	@$(CC) -O2 -std=c99 -Wall -Wextra -Wno-missing-field-initializers -Iparts tools/parts_test.c -lm -o build/sketch/parts_test && build/sketch/parts_test

preview-sketch: sketch-web $(SKB)/render
	tools/preview_sketch.sh $(S) $(SKNAME) $(SK_SEED)

# a release and fm1-base's web installer for it, published beside the sketch's page (tools/sketch_install.sh): the dev
# package as make sketch-fw makes it, then build/sketch-rel/NAME (the release's keys in its fm1.toml, a screenshot from the
# host simulator, tools/build.py --release SK_REL under the device linker's checks), make_site into build/sketch-site/NAME,
# its install/ and firmware/ to site/sketch/NAME/, and the page and the index made again with the link
#   make sketch-install S=NAME    one sketch: https://bbs.floatbbs.net/tm/sketch/NAME/install/
#   make sketch-install-all       every sketch in sketches/ (each one's failure said, the rest go on)
SK_REL ?= 0.1
SK_ALL := $(patsubst sketches/%/core.c,%,$(wildcard sketches/*/core.c))
sketch-install: sketch-fw sketch-host sketch-web $(SKB)/render
	tools/sketch_install.sh $(S) $(SKNAME) $(SK_REL)
	tools/preview_sketch.sh $(S) $(SKNAME) $(SK_SEED)

sketch-install-all:
	@bad=""; for n in $(SK_ALL); do echo "== $$n"; $(MAKE) --no-print-directory sketch-install S=$$n || bad="$$bad $$n"; done; \
	 if [ -n "$$bad" ]; then echo "sketch-install refused:$$bad"; exit 1; else echo "sketch-install: all of $(SK_ALL)"; fi

.PHONY: parts-check sketch-stage sketch-host sketch-web sketch-fw sketch sketch-render sketch-check preview-sketch sketch-install sketch-install-all

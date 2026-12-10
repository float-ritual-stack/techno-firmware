# TIME MACHINE // FM-1 - desktop build of the sound core
CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wshadow
SECS ?= 1800
SEED ?= 1

build/render: tools/render.c dsp/tm_core.c dsp/tm_core.h
	@mkdir -p build
	$(CC) $(CFLAGS) -DTM_HOST_TAPS -Idsp dsp/tm_core.c tools/render.c -lm -o $@

# the 30-minute render: out/m0-seed$(SEED).wav and its csv files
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
	@rm -f out/chk-*

clean:
	rm -rf build out

.PHONY: m0 check clean

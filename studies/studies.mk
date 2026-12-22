# studies/studies.mk - the sound lab (studies/README.md): one voice at a time, rendered and measured. Included by the Makefile.
#   make study S=NAME          build the lab for studies/NAME/NAME.h and render what its study.txt asks: out/studies/NAME/
#   make study-check S=NAME    the instrument's selftest; the study compiled as for the device (warnings as errors, nothing
#                              linked, its largest frame); determinism, the ends, the 2x rate; all of it again under sanitizers
#   make preview-studies       every study rendered again where its sources changed, published at site/sketch/studies/
#   ST_STAB=SECS               the stability render's length instead of study.txt's (make study S=sine ST_STAB=60)
ST_DIR := studies/$(S)
ST_B := build/studies/$(S)
ST_O := out/studies/$(S)
ST_U := $(shell echo '$(S)' | tr a-z A-Z)
ST_INC := -Istudies -Iparts
ST_DEF := -DSTUDY=$(S) -DSTUDYU=$(ST_U) -DSTUDY_H='"$(S)/$(S).h"'
ST_DEPS := $(wildcard $(ST_DIR)/*) studies/lab.c studies/obj.c $(wildcard parts/*.h)
ST_WARN := -Wdouble-promotion -Wfloat-conversion -Werror
ST_STAB ?=
ST_FRAME_MAX ?= 1024
ST_LIST := $(patsubst studies/%/study.txt,%,$(wildcard studies/*/study.txt))

study-exists:
	@test -f $(ST_DIR)/$(S).h -a -f $(ST_DIR)/study.txt || { echo "no study '$(S)': want studies/$(S)/$(S).h and studies/$(S)/study.txt (make study S=NAME)"; exit 1; }

$(ST_B)/lab: $(ST_DEPS)
	@mkdir -p $(ST_B)
	$(CC) -O2 -std=c99 -Wall -Wextra -Wshadow $(ST_INC) $(ST_DEF) studies/lab.c -lm -o $@

$(ST_B)/lab-san: $(ST_DEPS)
	@mkdir -p $(ST_B)
	$(CC) $(SANFLAGS) $(ST_INC) $(ST_DEF) studies/lab.c -lm -o $@

study: study-exists $(ST_B)/lab
	@mkdir -p $(ST_O)
	@rm -f $(ST_O)/*.wav $(ST_O)/.done
	$(ST_B)/lab render $(ST_O) $(if $(ST_STAB),stab=$(ST_STAB))
	@ffmpeg -v error -y -i $(ST_O)/sustained.wav -lavfi "showspectrumpic=s=1200x400:legend=0:fscale=log:stop=8000:scale=log" $(ST_O)/sustained.png 2>/dev/null || true
	@touch $(ST_O)/.done

study-check: study-exists $(ST_B)/lab $(ST_B)/lab-san
	@$(ST_B)/lab selftest
	@$(CC) -O2 -std=c99 -Wall -Wextra -Wshadow $(ST_WARN) -fno-stack-protector -fstack-usage $(ST_INC) $(ST_DEF) -c studies/obj.c -o $(ST_B)/obj.o
	@echo "the study compiles as a device core would (no double said or implied, warnings as errors): ok"
	@if nm -u $(ST_B)/obj.o | grep -q .; then echo "the study links something (no libm, no libc on the FM-1): FAILED"; nm -u $(ST_B)/obj.o; exit 1; \
	 else echo "the study links nothing: ok"; fi
	@sort -t'	' -k2 -n -r $(ST_B)/obj.su | head -1 | awk -F'\t' -v m=$(ST_FRAME_MAX) '{ if ($$2 + 0 > m) { print "largest frame " $$1 " " $$2 " B, over " m ": FAILED"; exit 1 } \
	   else print "largest frame: " $$2 " B (" $$1 "), under " m ": ok" }'
	@$(ST_B)/lab check
	@$(SANENV) $(ST_B)/lab-san check quick=1 > $(ST_B)/check-san.txt 2>&1 || { tail -20 $(ST_B)/check-san.txt; echo "under the sanitizers FAILED"; exit 1; }; \
	 echo "the check again under the sanitizers (bounds, undefined behaviour, float-to-int), 10 s a render: ok"

preview-studies:
	@for n in $(ST_LIST); do \
	   if [ ! -f out/studies/$$n/.done ] || [ -n "$$(find studies/$$n studies/lab.c parts -type f -newer out/studies/$$n/.done | head -1)" ]; then \
	     $(MAKE) --no-print-directory study S=$$n || exit 1; else echo "study $$n: up to date"; fi; done
	studies/publish.sh $(ST_LIST)

.PHONY: study-exists study study-check preview-studies

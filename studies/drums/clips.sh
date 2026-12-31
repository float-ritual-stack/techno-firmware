#!/bin/bash
# The before / after clips, into $1. Needs build/drum-clip and ffmpeg. "Before" is the take as it is on the page, "after" the same take with only the drum changed
set -eo pipefail
o=$1; mkdir -p "$o"
c() { n=$1; shift; build/drum-clip "$@" | ffmpeg -v error -y -f f32le -ar 44100 -ac 2 -i - -af "volume=${V:-2.5dB},alimiter=limit=0.95:level=0" -b:a 192k "$o/$n.mp3"; }
P="-4 pick 4 0"
# the five over a plain kick, two bars each, on 2 and 4
c 1-the-five-drums 9 10 17 $P -4 phrase "BACK OF IT" 0 0 cut KNOCK 0 2 cut "LOW TOM" 0 4 cut "OLD SKIN" 0 6 cut "DULL SNARE" 0 8 cut "DIRTY CLAP" 0
# eight bars as it is now, then eight with the drum. Bits: 1 kick 2 low 4 dust 8 voice 16 metal 32 air
c 2-boiler-pipe-then-snare 9 16 31 $P 8 cut "DULL SNARE" 0 8 phrase "HOLD IT" 0
c 3-high-water-pipe-then-skin 0 16 31 $P 8 cut "OLD SKIN" 0 8 phrase HANDS 0
c 4-door-shut-locker-then-tom-and-knock 16 16 23 $P 8 cut "LOW TOM" 0 8 phrase "THREE TOMS" 0 12 cut KNOCK 0 12 phrase HANDS 0
c 5-side-b-locker-then-clap 15 16 31 $P 8 cut "DIRTY CLAP" 0
# every two bars all eight dials are thrown somewhere: the pipe, then the snare, on the same steps
c 6-dials-thrown-pipe-then-snare 9 16 19 $P 0 throw 1 0 2 throw 2 0 4 throw 3 0 6 throw 4 0 8 cut "DULL SNARE" 0 8 throw 1 0 10 throw 2 0 12 throw 3 0 14 throw 4 0
# it has gone wandering: no beat but the kick, the pipe and the drips long. Then the snare holds 2 and 4, and four bars later a skin where the drips were
c 7-energy-back 9 24 27 $P -4 phrase "KNOCK 14" 0 -4 dial 2 260 8 cut "DULL SNARE" 0 8 phrase "BACK OF IT" 0 12 pick 3 0 12 cut "OLD SKIN" 0 12 phrase HANDS 0 16 in 2 0 16 pick 4 0 16 phrase "HOLD IT" 0

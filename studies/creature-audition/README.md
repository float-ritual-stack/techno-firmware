# Creature audition

Eight bodies for the creature, all playing CHITIN's own clicks over LOW BLOW's kick and sub, for choosing by ear.
Made 2026-12-22; no choice has been made yet. These are desktop listening tools, not a lab study: there is no `study.txt`.

- `perf.c` plays CHITIN and writes its stem, the floor and every click as an event.
- `bodies.c` plays those events with FETCH's creature (`fetchbody.c`) or voices built on Felucca-Engines.
- `lev.c`, `match.py`, `meas.py`, `meas2.py` match the loudness and measure the result.
- `page/index.html` is the listening page. Its mp3s and spectrogram strips are renders, so they are not in git.

`bodies.c` needs `fe_tables.h`, `felucca_engine.h`, `dsp.c`, `eng_noise.c` and `eng_phase.c` from
https://github.com/hugelton/Felucca-Engines (MIT, Leo Kuroshita / Hügelton Instruments). They are not copied here.

#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Matched macro takes: endpoints, small middle turns, loudness and PCM change.
Run after make -C fetch build/render. This measures signal changes, not taste.
"""
import array
import json
import math
from pathlib import Path
import re
import subprocess
import tempfile
import wave

root = Path(__file__).resolve().parent
build = re.search(r'FETCH_BUILD "([^"]+)"', (root/'version.h').read_text()).group(1)
report = {'build': build, 'points': [0, .45, .5, .55, 1], 'seconds': 60,
          'events': ['tap=1.8:104', 'tap=2.2:104', 'tap=3.1:104', 'cmd=5:8:3'], 'knobs': {}}
with tempfile.TemporaryDirectory(prefix='fetch-knobs-') as tmp:
    for k, name in enumerate(['WEIGHT', 'POCKET', 'FRICTION', 'DRIFT']):
        previous = None
        results = []
        for value in report['points']:
            path = Path(tmp)/'take.wav'
            subprocess.check_output([str(root/'build/render'), str(path), '60',
                                     f'set=0:{k}:{value}', *report['events']], text=True)
            with wave.open(str(path), 'rb') as wav:
                # Ignore startup/settling. WAV is signed little-endian 16-bit stereo.
                samples = array.array('h', wav.readframes(wav.getnframes()))
            if __import__('sys').byteorder != 'little':
                samples.byteswap()
            samples = samples[2*6*44100::2]
            rms = math.sqrt(sum(x*x for x in samples)/len(samples))/32768
            difference = None if previous is None else math.sqrt(
                sum((x-y)**2 for x, y in zip(samples, previous))/len(samples))/32768
            results.append({'value': value, 'rms_dbfs': 20*math.log10(rms),
                            'difference_from_previous_rms_dbfs': None if difference is None
                            else 20*math.log10(difference) if difference else '-inf'})
            previous = samples
        report['knobs'][name] = results
        print(name, 'middle differences, dBFS:',
              *(round(results[i]['difference_from_previous_rms_dbfs'], 2) for i in [2, 3]), flush=True)
(root/'build/listen').mkdir(parents=True, exist_ok=True)
(root/'build/listen/main-knobs.json').write_text(json.dumps(report, indent=2)+'\n')

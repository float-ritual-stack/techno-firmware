#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Reproducible listening reels; no browser-specific synthesizer or samples."""
import json
import subprocess
from pathlib import Path
root = Path(__file__).resolve().parent
out = root / 'build/listen'
web = root / 'build/play/audio'
out.mkdir(parents=True, exist_ok=True)
web.mkdir(parents=True, exist_ok=True)
taps = ['tap=1.8:104', 'tap=2.2:104', 'tap=3.1:104']
cases = {
    'bones': (180, ['cmd=0:5:0', 'set=0:3:0']),
    'unattended': (600, []),
    'tap-a': (22, taps),
    'tap-b': (22, taps[:2] + ['tap=3.2:104']),
    'hands': (66, taps + ['cmd=5:7:0', 'cmd=5:8:0', 'set=8:4:0.2', 'set=12:4:0.8',
        'set=16:6:0.1', 'set=20:6:0.9', 'cmd=24:7:0', 'cmd=24:8:-1', 'cmd=25:6:3',
        'tap=27:104', 'tap=27.4:104', 'tap=28.3:104', 'cmd=55:6:3']),
}
controls = taps + ['cmd=5:8:3']
for k, normal in enumerate([.55, .58, .48, .65]):
    for j, v in enumerate([0, .45, .5, .55, 1, normal]):
        controls.append(f'set={6+k*12+j*2}:{k}:{v}')
cases['controls'] = (56, controls)
reports = []
for name, (seconds, events) in cases.items():
    args = [str(root/'build/render'), str(out/f'{name}.wav'), str(seconds), *events]
    r = subprocess.run(args, check=True, capture_output=True, text=True)
    print(r.stdout, end='', flush=True)
    reports.append({'name': name, 'seconds': seconds, 'events': events, 'measurements': r.stdout})
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(out/f'{name}.wav'), '-codec:a', 'libmp3lame', '-b:a', '192k', str(web/f'{name}.mp3')], check=True)
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(out/'tap-a.wav'), '-i', str(out/'tap-b.wav'),
    '-filter_complex', '[0:a]apad=pad_dur=1[a];[a][1:a]concat=n=2:v=0:a=1[out]', '-map', '[out]', str(out/'comparison.wav')], check=True)
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(out/'comparison.wav'), '-b:a', '192k', str(web/'comparison.mp3')], check=True)
(out/'renders.json').write_text(json.dumps(reports, indent=2)+'\n')
(out/'measurements.txt').write_text(''.join(x['measurements'] for x in reports))

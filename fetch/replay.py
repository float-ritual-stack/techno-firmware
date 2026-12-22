#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Turn DOWNLOAD GESTURE LOG into an fm1-base host script. Same UI, same core.
Usage: python3 replay.py fetch-gestures.json [--run]
The host reproduces platform millisecond inputs; render.c accepts sample-timed
engine gestures for the controlled listening comparison.
"""
import json
from pathlib import Path
import subprocess
import sys
doc = json.loads(Path(sys.argv[1]).read_text())
buttons = ['FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC','OCT-','OCT+']
encoders = ['SELECT','ALGO','PRESET','K1','K2','K3','K4']
white = [0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26]
black = [1,3,5,8,10,13,15,17,20,22,25]
names = {v:f'w{i}' for i,v in enumerate(white)} | {v:f'b{i}' for i,v in enumerate(black)}
script = [f'# {doc.get("build", "FETCH")}; replayed platform gestures', f'master {doc.get("initialMaster",3072)}']
last = 0
masks = {'b':0, 'k':0}
for t, kind, value in doc['log']:
    if kind not in ['b','k','e','m']:
        continue
    if t > last:
        script.append(f'wait {t-last}')
    last = max(last,t)
    if kind in masks:
        for i in range(len(buttons) if kind=='b' else 27):
            if (value ^ masks[kind]) & (1<<i):
                if kind=='k':
                    script.append(f'key {names[i]} {"down" if value & (1<<i) else "up"}')
                else:
                    script.append(f'{"press" if value & (1<<i) else "release"} {buttons[i]}')
                last += 2
        masks[kind] = value
    elif kind=='e':
        script.append(f'spin {encoders[value[0]]} {value[1]}')
        last += 1
    else:
        script.append(f'master {value}')
        last += 40
script += [f'wait {max(100, doc.get("now",last)-last)}', 'shot replay.png']
path = Path(sys.argv[1]).with_suffix('.txt')
path.write_text('\n'.join(script)+'\n')
print(path)
if '--run' in sys.argv:
    root = Path(__file__).resolve().parent
    subprocess.run([str(root/'build/host/fetch_host'),str(path.resolve()),str(root/'build/host')],check=True)

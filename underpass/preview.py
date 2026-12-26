from pathlib import Path
from shutil import copytree, copyfile
import subprocess
import sys
copytree('guide', '../site/underpass/guide', dirs_exist_ok=True)
page = Path('build/emu/index.html').read_text()
guide = '''<section style="max-width:780px;margin:auto;line-height:1.55">
<h2>03 / Crank</h2>
<p><b>Tap HOME twice from startup.</b> Seven pins against four kicks. <a href="crank.mp3">Two minutes untouched</a> · <a href="spin.mp3">Spin at 0:06, drop at 0:15, five pins at 0:23</a>.</p>
<p>Turn any of the four knobs to wind the wheel. The faster you turn, the more it picks up. <b>CRANK</b> opens the reeds and lifts the chance of a note. <b>GRIND</b> bends the gears out of tune. <b>GRAV</b> trades kick for drone. <b>WASH</b> sends reeds into a metal room and a three-step echo. Watch WIND fall back to 25. Your settings stay put.</p>
<p><b>Hold ARP</b> to spin, <b>hold FX</b> to drop the kick. EDIT changes one pin, LFO cuts a new roll. Hold SAVE one second to anchor the pins and modulation phases in RAM; tap SAVE or REC to recall. SEQ freezes automatic mutation and the long walks. No flash writes.</p>
<h3>One mouse, two buttons</h3>
<p>Scroll the <b>SELECT knob</b> to change pages. Or right-click (Shift-click works too) the small <b>SEL button</b> until it has a blue outline. Click ENV, EDIT, LFO or GLO, then click SEL again to release it.</p>
<a href="guide/mouse.png"><img src="guide/mouse.png" width="1040" height="480" style="width:100%;height:auto" alt="Right-click SEL to hold it, click LFO for Wheel, then click SEL to release. SELECT is a separate knob on the left."></a>
<details><summary>See all four Crank pages</summary><a href="guide/pages.png"><img loading="lazy" src="guide/pages.png" style="width:100%;max-width:620px" alt="SEL and ENV: Crank. EDIT: Voice. LFO: Wheel. GLO: Arc."></a></details>
<p>VOICE: kick punch, drone interval, FM ratio, reed level. WHEEL: 5–8 pins, 0–4× drift, scale, change interval. ARC: optional four-bar kick break every 112 bars, minimum and maximum bite, coast length.</p>
<p>Counting <b>every key from the left</b>, including black keys: 1–12 set the scale root, 13–20 play pins, 21–23 add small, medium and large pushes. Last four: DROP, SPIN, MUTATE and ANCHOR.</p>
<h2>01 + 02 / The tunnel</h2>
<p><b>HOME / PRESETS</b> changes sides. <a href="underpass.mp3">Underpass · 126</a> leaves a gap behind the kick. <a href="half-light.mp3">Half Light · 102</a> carries the low note through it. Each recording runs through four seasons.</p>
<p><b>1 Pulse</b> dry weight · <b>2 Bows</b> strings and the drone under them · <b>3 Dust</b> swung surface noise · <b>4 Cuts</b> fragment level and probability. First four black keys mute these parts. Lit means playing.</p>
<p><b>White keys</b> interrupt the fragment player for about a bar. Keep CUTS up. <b>Other black keys</b> hold a darker or brighter bloom in the bows, fading on release. <b>SELECT</b> changes the seed next bar. <b>SEQ</b> holds the weather and slow movement, not the rhythm. No external samples.</p>
</section>'''
for name in ('room', 'waves', 'matrix', 'marks'):
    copyfile(f'build/host/{name}.png', f'../site/underpass/{name}.png')
page=page.replace('<h1>underpass</h1>', '<h1>UNDERPASS / 04</h1><p><a href="?room=1">Same Room</a> · <a href="#same">Listen</a> · HOME twice from startup for Crank</p>')
page=page.replace('<div class="bar">',Path('room.html').read_text()+'<div class="bar">',1)
page=page.replace('    readerOn();', '''    if (new URLSearchParams(location.search).has('room')) turn(knobs.PRESETS,-1);
    readerOn();''',1)
page=page.replace('</main>',Path('listening.html').read_text()+guide+'</main>')
Path('../site/underpass/index.html').write_text(page)
subprocess.run([sys.executable, '../tools/way_back.py', '../site', '../site/underpass'], check=True)

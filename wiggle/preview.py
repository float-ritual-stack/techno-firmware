# Build the extra touch strip on top of fm1-base's own panel event path.
from pathlib import Path
import subprocess
import sys
page = Path('build/emu/index.html').read_text()
pads = '''
<div id="playbox" aria-label="Wiggle performance strip"></div>
'''
script = '''
{
  const pads = [['HOME / NEXT',6],['GLO / MIX',5],['SEL / SWELL',1],['LFO / GHOST',3],
    ['AGAIN',10],['STAMMER',13],['MOSQUITO',15],['REWIND',17],['BRAKE',20],['PINBALL',22],['OUTSIDE',25],['FX / CHIP',0],['← SELECT',-1],['SELECT →',-2],['PATTERN',9],['EDIT STEP',4]];
  pads.forEach(([label,bit],index)=>{
    const b = document.createElement('button');
    b.textContent = label;
    b.type = 'button';
    const play = id => {
      if (!node) return $('go').focus();
      if (bit < 0) return turn(knobs.SELECT,bit===-1?-1:1);
      holdDown(id,index<4||index>=11?'btn':'key',bit);
    };
    b.onpointerdown = e => {
      e.preventDefault();
      b.setPointerCapture(e.pointerId);
      play('pad'+e.pointerId);
    };
    b.onlostpointercapture = e => letGo('pad'+e.pointerId);
    b.oncontextmenu = e => e.preventDefault();
    b.onclick = e => { if(!e.detail){ play('tap'+index); letGo('tap'+index); } };
    $('playbox').append(b);
  });
}
'''
assert 'function holdDown(' in page and page.count('</script>') == 1
page = page.replace('<h1>wiggle</h1>', '<h1>LITTLE FUCKER WIGGLE</h1><p>07 / SONGBOOK · HOME for Creature · PRESETS one click right for DUVET at 84 BPM</p>')
page = page.replace('<div class="bar">', pads+'<div class="bar">')
page = page.replace('</main>', Path('guide.html').read_text()+'</main>')
page = page.replace('</script>',script+'</script>')
Path('../site/wiggle/index.html').write_text(page)
subprocess.run([sys.executable, '../tools/way_back.py', '../site', '../site/wiggle'], check=True)

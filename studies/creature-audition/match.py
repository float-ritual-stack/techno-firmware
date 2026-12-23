import subprocess as sp,re,json,shutil
from concurrent.futures import ThreadPoolExecutor as P
IN="-f f32le -ar 44100 -ac 2 -ss 3.934 -i".split()
def lufs(p):
    e=sp.run(["ffmpeg","-hide_banner","-nostats",*IN,p,"-af","ebur128","-f","null","-"],capture_output=True,text=True).stderr
    return float(re.findall(r"I:\s+(-?[\d.]+) LUFS",e)[-1])
ref=lufs("out/chitin.f32"); print("chitin",ref,"floor",lufs("out/floor.f32"))
def m(n):
    if n=="chitin": shutil.copy("out/chitin.f32","out/m_chitin.f32"); return n,0,ref
    db=0
    for _ in range(6):
        sp.run(f"./lev {10**(db/20)} < out/{n}.f32 > out/m_{n}.f32",shell=True,check=True); l=lufs(f"out/m_{n}.f32")
        if abs(l-ref)<.1: break
        db+=(ref-l)
    return n,round(db,1),l
with P(4) as p: print(*p.map(m,"chitin feral fetch legs nest strangler purr beast".split()),sep="\n")

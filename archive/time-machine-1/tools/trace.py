"""Replay a session copied from the emulator ("Copy session") in the host simulator and print every gesture:
time, page, knob, parameter, value before -> after, detents, events, seconds.
Usage: python3 tools/trace.py DIR [--before-room]   (DIR holds session.txt; run from the repo root after make host)
--before-room: the session was played before stage 3 (2026-12-14), when a white key alone picked a voice, muted, loaded
a vibe or poked one. The room's firmware has those on SEL and a key (a key alone is a note), so each white key is
replayed with SEL held: the replay sees the pages and voices the player saw."""
import subprocess,re,sys
S=sys.argv[1]
WHITE={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26}
L=[]
for l in open(S+'/session.txt'):
    l=l.rstrip('\n')
    if l.startswith('shot'): continue
    p=l.split()
    if '--before-room' in sys.argv and len(p)==3 and p[0]=='key' and p[1].isdigit() and int(p[1]) in WHITE:
        if p[2]=='down': L+=['press SEL','wait 1',l]
        else: L+=[l,'wait 1','release SEL']
        continue
    L.append(l)
# group consecutive spins of one knob
groups=[];cur=None;t=0
for i,l in enumerate(L):
    p=l.split()
    if p[0]=='wait': t+=int(p[1]); continue
    if p[0]=='#': continue
    if p[0]=='spin':
        if cur and cur['k']==p[1] and t-cur['t1']<1500: cur['n']+=int(p[2]); cur['t1']=t; cur['i1']=i; cur['ev']+=1
        else:
            cur={'kind':'spin','k':p[1],'n':int(p[2]),'t0':t,'t1':t,'i0':i,'i1':i,'ev':1}; groups.append(cur)
    else:
        cur=None
        if (p[0]=='press' and p[1]!='SEL') or (p[0]=='key' and p[2]=='down'):
            groups.append({'kind':p[0],'k':p[1],'t0':t,'i0':i,'i1':i})
def run(ins):
    out=[]
    for i,l in enumerate(L):
        for x in ins.get(('b',i),[]): out.append(x)
        out.append(l)
        for x in ins.get(('a',i),[]): out.append(x)
    open(S+'/t.txt','w').write('\n'.join(out)+'\n')
    r=subprocess.run(['build/host/timemachine_host',S+'/t.txt',S+'/replay'],capture_output=True,text=True)
    return [int(m) for m in re.findall(r'got (-?\d+)',r.stdout+r.stderr)]
ins={}
for g in groups: ins.setdefault(('b',g['i0']),[]).extend(['expect page -1','expect voice -1'])
got=run(ins); assert len(got)==2*len(groups),(len(got),len(groups))
src=open('dsp/tm_core.c').read()
m=re.search(r'static const char \*const N\[TM_NPARAM\] = \{(.*?)\};',src,re.S).group(1)
base=re.findall(r'"([a-z0-9.]+)"',m.split('VN(')[0])
PAGE=[['depth','heat','spin','gravity'],['walk','mutate','symmetry','decay'],['rate1','rate2','rate3','amount'],['density','arc','swing','drops'],['reverb','delay','return','filter'],['roll','pluck','rumble','unz'],['tempo','drive','stab','clap'],['siren','clang','wind','doom'],base[32:36],base[36:40]]
V=['kick','sub','pad','chord','bleep','hats','tick']; VP=['tune','env','tone','level','rate','depth','target','shape','kind']
PN=['ROOM','AGENTS','DRIFT','PATTERN','SPACE','LOW','FLOOR','WORLD','HITS','RATCHET','VOICE','MOD','MIX','SPACE 2','ECHO SENDS','CAVE SENDS','ARP','VIBES','MOTION','BASS','SOUND','SCRUNCH']
STRIP={12:'%s.level',14:'echo.%s',15:'cave.%s'}
XP={13:['time','echo.tone','fx.duck','wet'],16:['arp','arp.rate','arp.range','arp.chance'],17:[None]*4,18:[None]*4,19:['beat','bass','roll','pluck'],
    21:['scrunch','juice','snap','who']}
DP=[['click','snap','drop','fall'],['glide','drive','body','duck'],['attack','release','drift','filter'],['hollow','metal','swell','bite'],['res','grit','sweep','noise'],['grit','width','open','air'],['ratio','index','pan','chirp']]
ins={}
for j,g in enumerate(groups):
    g['page'],g['voice']=got[2*j],got[2*j+1]
    if g['kind']!='spin': continue
    k=g['k']; pg=g['page']; v=V[g['voice']]; name=None
    if k in('K1','K2','K3','K4'):
        n=int(k[1])-1
        name=PAGE[pg][n] if pg<10 else f'{v}.{VP[n]}' if pg==10 else f'{v}.{VP[4+n]}' if pg==11 else f'{v}.{DP[g["voice"]][n]}' if pg==20 else STRIP[pg]%V[3+n] if pg in STRIP else XP[pg][n]
    elif k=='SELECT': name=STRIP[pg]%'kick' if pg in STRIP else f'{v}.kind' if pg in(10,11,20) else 'tend'
    elif k=='PRESET': name=STRIP[pg]%'sub' if pg in STRIP else 'seed'
    elif k=='ALGO': name=STRIP[pg]%'pad' if pg in STRIP else None
    g['name']=name
    if name:
        ins.setdefault(('b',g['i0']),[]).append(f'expect {name} -1')
        ins.setdefault(('a',g['i1']),[]).append(f'expect {name} -1')
got=run(ins); it=iter(got)
for g in groups:
    ts=f"{g['t0']//60000:2d}:{g['t0']//1000%60:02d}"
    if g['kind']=='spin':
        if g.get('name'):
            a=next(it); b=next(it)
            print(f"{ts} {PN[g['page']]:8s} {g['k']:6s} {g['name']:14s} {a:4d} -> {b:4d}  detents {g['n']:+4d} in {g['ev']} ev, {(g['t1']-g['t0'])/1000:.1f}s")
        elif g['page']==18: print(f"{ts} MOTION   {g['k']:6s} {dict(K1='rate',K2='depth',K3='shape',K4='aim',SELECT='hand',ALGO='aim by voice').get(g['k'],'-')} ({g['n']:+d})")
        else: print(f"{ts} {PN[g['page']]:8s} ALGO picks voice ({g['n']:+d}) from {V[g['voice']]}")
    else: print(f"{ts} {PN[g['page']]:8s} {g['kind']} {g['k']}")

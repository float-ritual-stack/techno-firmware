"""How strong each drum is in eight octaves and how loud, beside METAL's own rows in jobs.h: python3 studies/drums/fit.py (needs build/drum-clip).
amp is FIT's band (it agrees with TABLA, BUZZ and CRUSHED from 31 Hz up); UNDER is -22 less the dBA here, which is where those three stand"""
import subprocess, numpy as np, re
sr=44100; bar=240/122*sr
N="KNOCK,LOW TOM,OLD SKIN,DULL SNARE,MAIN PIPE,LOCKER,BIG DUCT,SPRINKLER,BUZZ,CRUSHED,TABLA".split(',')
cmd=["build/drum-clip","9",str(2*len(N)),"16","-4","pick","4","0","-4","phrase","BACK OF IT","0","-4","alone","4","1","-4","set","18","0","-4","set","19","0"]
for i,n in enumerate(N): cmd+=[str(2*i),"cut",n,"0"]
x=np.frombuffer(subprocess.run(cmd,capture_output=True,check=True).stdout,'f4').reshape(-1,2).mean(1)
fit=dict((m[1],int(m[0],16)) for m in re.findall(r'\{ (0x[0-9A-F]+)u, \w+, \d+ \},? +/\* ([A-Z ]+) \*/',open('sketches/tenement/jobs.h').read()))
for i,n in enumerate(N):
    s=x[int((2*i+1)*bar):int((2*i+2)*bar)]; S=np.abs(np.fft.rfft(s))**2; f=np.fft.rfftfreq(len(s),1/sr)
    A=(12194**2*f**4/((f**2+20.6**2)*np.sqrt((f**2+107.7**2)*(f**2+737.9**2))*(f**2+12194**2)+1e-9)*1.2589)**2
    P=S*A; b=[P[(f>=31*2**k)&(f<31*2**(k+1))].sum() for k in range(8)]
    amp=np.sqrt(np.array(b)/max(b)); db=10*np.log10(np.array(b)/max(b)+1e-9)
    e=np.sqrt(np.convolve(s**2,np.ones(441)/441,'same')); occ=(e>e.max()*.1).mean()*16
    print(f"{n:11s} amp {''.join('%X'%round(15*a) for a in amp[::-1])} db2 {''.join('%X'%max(0,round(15+d/2)) for d in db[::-1])} now {fit.get(n,0):08X}  >-20dB {occ:4.1f}/16  {10*np.log10(P.sum()/len(s)**2):.1f} dBA")

"""What each drum is made of, by itself: python3 studies/drums/look.py  (needs build/drum-clip)"""
import subprocess, numpy as np
N="KNOCK,LOW TOM,OLD SKIN,DULL SNARE,DIRTY CLAP,LOCKER,TABLA".split(','); sr=44100; bar=240/122*sr
cmd=["build/drum-clip","9",str(2*len(N)),"16","-4","pick","4","0","-4","phrase","BACK OF IT","0","-4","alone","4","1","-4","set","18","0","-4","set","19","0"]
for i,n in enumerate(N): cmd+=[str(2*i),"cut",n,"0"]
x=np.frombuffer(subprocess.run(cmd,capture_output=True,check=True).stdout,'f4').reshape(-1,2).mean(1)
E=[0,150,300,700,1500,3500,2e4]
f=np.fft.rfftfreq(8820,1/sr); A=(12194**2*f**4/((f**2+20.6**2)*np.sqrt((f**2+107.7**2)*(f**2+737.9**2))*(f**2+12194**2)+1e-9)*1.2589)**2
print("bands Hz: 0 150 300 700 1500 3500, % of the first 100 ms, plain | as an ear has it (A)")
for i,n in enumerate(N):
    s=x[int((2*i+1.25)*bar)+0:][:int(.45*bar)]; e=np.sqrt(np.convolve(s**2,np.ones(220)/220,'same')); p=e.argmax(); on=np.argmax(e>e[p]*.05)
    w=s[on:on+4410]*np.linspace(1,0,4410)**.5; S=np.abs(np.fft.rfft(w,8820))**2
    b=lambda S:' '.join(f"{100*S[(f>=a)&(f<c)].sum()/S.sum():3.0f}" for a,c in zip(E,E[1:]))
    q=lambda r:np.argmax(e[p:]<e[p]*r)/sr*1000
    print(f"{n:11s} peak {abs(s).max():.2f}  -10 dB {q(.316):4.0f} ms  -20 {q(.1):4.0f} ms | {b(S)} | {b(S*A)} | {10*np.log10((S*A).sum()):.1f} dB(A)")

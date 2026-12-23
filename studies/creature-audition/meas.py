import numpy as np,sys
SR=44100;L=5422
def spec(x):
    n=4096;w=np.hanning(n);m=x.mean(1);S=0;c=0
    for i in range(0,len(m)-n,n//2): S=S+abs(np.fft.rfft(m[i:i+n]*w))**2;c+=1
    return S/c,np.fft.rfftfreq(n,1/SR)
print("name        peak  rms  crest centroid  <200 200-500 500-1k 1k-2k 2k-5k >5k (% energy) dc active%")
for n in "chitin feral fetch legs nest strangler purr beast floor".split():
    x=np.fromfile(f"out/{n}.f32",np.float32).reshape(-1,2); x=x[2*16*L:]
    S,f=spec(x);T=S.sum();b=[0,200,500,1000,2000,5000,22051]
    p=abs(x).max();r=np.sqrt((x**2).mean());env=np.sqrt((x.mean(1)[:len(x)//441*441].reshape(-1,441)**2).mean(1))
    print(f"{n:10s} {p:6.3f} {20*np.log10(r):6.1f} {20*np.log10(p/r):5.1f} {(S*f).sum()/T:7.0f} ",*[f"{100*S[(f>=b[i])&(f<b[i+1])].sum()/T:5.1f}" for i in range(6)],f"{x.mean():.5f} {100*(env>env.max()*.05).mean():.0f}")

"""Measure a music take, since the composer cannot listen: level curve, key per section, pulse, brightness, onsets, spectrogram.
usage: env -u PYTHONPATH python3 -I analyse.py take.wav out.png [t0 offset]"""
import sys, subprocess, json
import numpy as np
from scipy import signal
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
path, out = sys.argv[1], sys.argv[2]; off = float(sys.argv[3]) if len(sys.argv) > 3 else 0.
SR = 48000
raw = subprocess.run(["ffmpeg","-v","error","-i",path,"-ac","2","-ar",str(SR),"-f","f32le","-"],capture_output=True,check=True).stdout
x = np.frombuffer(raw, np.float32).reshape(-1,2); m = x.mean(1); D = len(m)/SR
db = lambda v: 20*np.log10(np.maximum(v,1e-6))
W = SR//2
rms = np.array([db(np.sqrt(np.mean(x[i:i+W]**2))) for i in range(0,len(x)-W+1,W)])
NAMES = "C C# D D# E F F# G G# A A# B".split()
maj = np.array([6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88]); mnr = np.array([6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17])
nf = 16384; f,t,S = signal.stft(m, SR, nperseg=nf, noverlap=nf-2400); P = np.abs(S)**2
ok = (f>60)&(f<2500); pc = np.round(12*np.log2(np.maximum(f,1)/440)+9).astype(int)%12
def chroma(a,b):
    s = np.sqrt(P[:,(t>=a)&(t<b)]).mean(1); c = np.array([s[ok&(pc==k)].sum() for k in range(12)]); c -= c.min(); return c/max(c.max(),1e-9)
def key(c):
    r = [(np.corrcoef(np.roll(p,k),c)[0,1], NAMES[k]+n) for k in range(12) for p,n in ((maj,""),(mnr,"m"))]; r.sort(reverse=True); return r[:3]
f2,t2,S2 = signal.stft(m, SR, nperseg=2048, noverlap=2048-480); M2 = np.abs(S2)
flux = np.maximum(np.diff(np.log1p(300*M2),axis=1),0).mean(0); tf = t2[1:]
cen = (f2[:,None]*M2).sum(0)/np.maximum(M2.sum(0),1e-9)
print(f"{path}: {D:.3f}s peak {db(np.abs(x).max()):.1f} dB")
print("sec  rms(1s)  centroid  tops"); 
for s in range(int(D)):
    r = db(np.sqrt(np.mean(x[s*SR:(s+1)*SR]**2))); c = chroma(s,s+1); tops = " ".join(NAMES[k] for k in np.argsort(-c)[:4])
    print(f"{s+off:5.1f} {r:7.1f} {cen[(t2>=s)&(t2<s+1)].mean():7.0f}  {tops:14s} "+"#"*int(max(0,(r+60)/1.2)))
for a in range(0,int(D),5): print(f"key {a+off:.0f}-{a+5+off:.0f}: "+", ".join(f"{n} {v:.2f}" for v,n in key(chroma(a,a+5))))
pk,_ = signal.find_peaks(flux, height=np.median(flux)*2.2, distance=12); hs = flux[pk]; o = np.argsort(-hs)[:24]
print("strong onsets:", " ".join(f"{tf[pk[i]]+off:.2f}({hs[i]/np.median(flux):.1f})" for i in sorted(o)))
ac = signal.correlate(flux-flux.mean(),flux-flux.mean(),"full")[len(flux)-1:]; lag=np.arange(len(ac))*480/SR; sel=(lag>.3)&(lag<2.2); pp,_=signal.find_peaks(ac[sel]); b=sorted(pp,key=lambda i:-ac[sel][i])[:5]
print("pulse periods s:", " ".join(f"{lag[sel][i]:.2f}({ac[sel][i]/ac[0]:.2f})" for i in b))
hi=np.sqrt((signal.sosfilt(signal.butter(4,6000,"hp",fs=SR,output="sos"),m)**2)); print("L/R corr %.2f"%np.corrcoef(x[:,0],x[:,1])[0,1], "HF>6k rms %.1f"%db(np.sqrt(np.mean(hi**2))))
fig,ax = plt.subplots(3,1,figsize=(18,11),sharex=True,gridspec_kw=dict(height_ratios=[3,1,1]))
fm = f<6000; ax[0].pcolormesh(t[::2]+off,f[fm],10*np.log10(P[fm][:,::2]+1e-12),vmin=-95,vmax=-25,cmap="magma",shading="nearest"); ax[0].set_yscale("symlog",linthresh=200); ax[0].set_ylim(30,6000)
ax[1].plot(np.arange(len(rms))*.5+.25+off,rms); ax[1].set_ylim(-60,-5); ax[1].grid(); ax[2].plot(tf+off,flux,lw=.6)
for a in ax:
    for v in (10,18.35,20,30,40,44.4,52,62,64.42,68,72): a.axvline(v,color="c",lw=.6)
ax[2].set_xticks(range(int(off),int(D+off)+1,5)); plt.tight_layout(); plt.savefig(out,dpi=60)

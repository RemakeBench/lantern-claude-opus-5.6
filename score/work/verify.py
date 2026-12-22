"""hit timing, click scan at every edit, tail and head, and a picture of the mix"""
import subprocess,os,re,sys,numpy as np
from scipy import signal
from scipy.ndimage import uniform_filter1d
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
H=os.path.dirname(os.path.abspath(__file__)); SR=48000
L=lambda p: np.frombuffer(subprocess.run(["ffmpeg","-v","error","-i",p,"-ac","2","-f","f32le","-"],capture_output=True,check=True).stdout,np.float32).reshape(-1,2)
s,m,x=L(f"{H}/../score.wav"),L(f"{H}/mix.wav"),L(f"{H}/sfx.wav"); QUIET=len(sys.argv)>1
if QUIET: print=lambda *a,**k: None
print("samples",len(s),len(m),"head/tail abs",np.abs(s[:5]).max(),np.abs(s[-5:]).max(),"last 50 ms %.0f dB"%(20*np.log10(np.abs(s[-2400:]).max()+1e-9)))
mono=s.mean(1); f,t,S=signal.stft(mono,SR,nperseg=1024,noverlap=1024-240); M=np.log1p(200*np.abs(S)); fl=np.maximum(np.diff(M,axis=1),0).sum(0); tf=t[1:]
for name,at,story in [("docking contact",18.35,"latches"),("red bay cut",30.0,""),("hatch opens",44.2,"door leaves its seat 44.25"),("robot looks",47.6,"turn 47.6-48.5"),("cupola cut",52.0,""),("sunrise cut",68.0,""),("title starts",70.9,"fades in 70.9-72.4"),("title resolves",72.0,"")]:
    w=(tf>at-.6)&(tf<at+.6); k=np.argmax(fl[w]); print(f"{name:16s} picture {at:6.2f}  score attack {tf[w][k]:6.2f}  offset {tf[w][k]-at:+.2f} s  ({fl[w][k]/np.median(fl[w]):.1f}x local median) {story}")
r=np.sqrt(uniform_filter1d((mono.astype(float)**2),4800)); a=int(61.9*SR); print("hush: 61.5 s %.1f dB -> 63.0 s %.1f dB -> 64.4 s %.1f -> 67.9 s %.1f -> 68.3 s %.1f"%tuple(20*np.log10(r[int(q*SR)]) for q in (61.5,63,64.4,67.9,68.3)))
hp=signal.sosfiltfilt(signal.butter(4,9000,"hp",fs=SR,output="sos"),s,axis=0); e=np.abs(hp).max(1)[:len(hp)//48*48].reshape(-1,48).max(1); ref=np.array([np.median(e[max(0,i-150):i+150]) for i in range(len(e))])+1e-6
src=open(f"{H}/cues.py").read(); STEP=[]
for l in re.findall(r'^clip\((.*)\)$',src,re.M):
    v=eval(f"dict(zip(('tag','src','a','b','at'),[{l.split(', fi=')[0]}]))"); STEP+= [(v["tag"]+" in",v["at"]),(v["tag"]+" out",v["at"]+v["b"]-v["a"])]
for n,q in sorted(STEP,key=lambda z:z[1]):
    if 0<q<74.9:
        i=int(q*1000); w=e[max(0,i-20):i+20]/ref[max(0,i-20):i+20]; print(f"  edit {q:6.2f} {n:9s} HF spike {w.max():5.1f}x, {20*np.log10(e[max(0,i-20):i+20].max()+1e-9):.0f} dB"+("  <-- look" if w.max()>12 and e[max(0,i-20):i+20].max()>.002 else ""))
sys.exit() if len(sys.argv)<2 else None
fig,ax=plt.subplots(3,1,figsize=(19,11),sharex=True,gridspec_kw=dict(height_ratios=[3,3,1.4]))
for A,y,n in ((ax[0],s,"score"),(ax[1],m,"mix")):
    f,t,S=signal.stft(y.mean(1),SR,nperseg=8192,noverlap=8192-2400); k=f<8000; A.pcolormesh(t,f[k],20*np.log10(np.abs(S[k])+1e-7),vmin=-100,vmax=-25,cmap="magma",shading="nearest"); A.set_yscale("symlog",linthresh=300); A.set_ylim(30,8000); A.set_ylabel(n)
R=lambda y: 20*np.log10(np.sqrt(uniform_filter1d((y.astype(float)**2).mean(1),19200))[::480]+1e-6)
T=np.arange(len(R(s)))*.01; ax[2].plot(T,R(s),label="score.wav"); ax[2].plot(T,R(x),label="film sound",lw=.7); ax[2].plot(T,R(m),label="mix",lw=.9); ax[2].set_ylim(-55,-5); ax[2].legend(loc="lower left"); ax[2].grid(); ax[2].set_xticks(range(0,76,5))
for A in ax:
    for v in (10,18.35,20,30,40,44.2,52,62,64.42,68,70.9,72): A.axvline(v,color="c",lw=.6)
plt.tight_layout(); plt.savefig(sys.argv[1],dpi=65)

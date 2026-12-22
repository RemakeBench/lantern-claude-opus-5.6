"""fine-time note view (short windows, onset strength per semitone). usage: fine.py file a b out.png"""
import sys, subprocess, numpy as np
from scipy import signal
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
p,a,b,out=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),sys.argv[4]; SR=24000
x=np.frombuffer(subprocess.run(["ffmpeg","-v","error","-ss",str(a),"-t",str(b-a),"-i",p,"-ac","1","-ar",str(SR),"-f","f32le","-"],capture_output=True,check=True).stdout,np.float32)
n=np.arange(52,97); hop=120; T=len(x)//hop; C=np.zeros((len(n),T))
for i,k in enumerate(n):
    f=440*2**((k-69)/12); L=int(SR*max(.07,16/f)); w=np.hanning(L)/L*2*np.exp(-2j*np.pi*f*np.arange(L)/SR); C[i]=np.abs(signal.fftconvolve(x,w,"same"))[::hop][:T]
D=20*np.log10(C+1e-6); N="C C# D D# E F F# G G# A A# B".split()
e=C.sum(0); e=e-signal.savgol_filter(e,401,2); ac=np.correlate(e,e,"full")[T-1:]; ac/=ac[0]; pk,_=signal.find_peaks(ac[:600],height=.12); print(p,a,b,"envelope periods:"," ".join(f"{q*hop/SR:.3f}s({ac[q]:.2f})" for q in pk[:10]), "depth %.1f dB"%(20*np.log10(np.percentile(C.sum(0),90)/np.percentile(C.sum(0),10))))
top=np.argsort(-C.mean(1))[:5]
for i in top: s=D[i]; print("  ",N[n[i]%12]+str(n[i]//12-1),"mean %.0f dB, swing p90-p10 %.1f dB"%(s.mean(),np.percentile(s,90)-np.percentile(s,10)))
plt.figure(figsize=(18,8)); plt.imshow(D,origin="lower",aspect="auto",extent=(a,b,n[0]-.5,n[-1]+.5),vmin=D.max()-38,vmax=D.max(),cmap="magma"); plt.yticks(n[::2],[N[k%12]+str(k//12-1) for k in n[::2]],fontsize=7); plt.xticks(np.arange(np.ceil(a),b+.1,.5)); plt.grid(axis="x",alpha=.25); plt.tight_layout(); plt.savefig(out,dpi=60)

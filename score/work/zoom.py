"""zoomed constant-Q style spectrogram to see note movement. usage: zoom.py file a b out.png"""
import sys, subprocess, numpy as np
from scipy import signal
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
p,a,b,out=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),sys.argv[4]; SR=24000
x=np.frombuffer(subprocess.run(["ffmpeg","-v","error","-ss",str(a),"-t",str(b-a),"-i",p,"-ac","1","-ar",str(SR),"-f","f32le","-"],capture_output=True,check=True).stdout,np.float32)
n=np.arange(24,97); hop=SR//50; T=len(x)//hop; C=np.zeros((len(n),T))
for i,k in enumerate(n):
    f=440*2**((k-69)/12); L=int(min(SR*.45,34*SR/f)); w=np.hanning(L)/L*2*np.exp(-2j*np.pi*f*np.arange(L)/SR); y=np.abs(signal.fftconvolve(x,w,"same")); C[i]=y[::hop][:T]
D=20*np.log10(C+1e-6); N="C C# D D# E F F# G G# A A# B".split()
fig=plt.figure(figsize=(18,9)); plt.imshow(D,origin="lower",aspect="auto",extent=(a,b,n[0]-.5,n[-1]+.5),vmin=D.max()-45,vmax=D.max(),cmap="magma"); plt.yticks(n[::2],[N[k%12]+str(k//12-1) for k in n[::2]],fontsize=7); plt.xticks(np.arange(np.ceil(a),b+1)); plt.grid(axis="x",alpha=.25); plt.tight_layout(); plt.savefig(out,dpi=60)

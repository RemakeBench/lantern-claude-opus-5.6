"""delivered files: decoded length, lag against mix.wav, loudness, true peak"""
import subprocess,sys,numpy as np
from scipy import signal
p,ref=sys.argv[1],sys.argv[2]
D=lambda q: np.frombuffer(subprocess.run(["ffmpeg","-v","error","-i",q,"-vn","-ac","2","-ar","48000","-f","f32le","-"],capture_output=True,check=True).stdout,np.float32).reshape(-1,2)
a,b=D(p),D(ref); n=min(len(a),len(b)); u,v=a[:n].mean(1),b[:n].mean(1); s=slice(18*48000,28*48000); c=signal.correlate(u[s],v[s],"full",method="fft"); lag=np.argmax(c)-(s.stop-s.start-1)
e=subprocess.run(["ffmpeg","-hide_banner","-i",p,"-vn","-af","ebur128=peak=true","-f","null","-"],capture_output=True,text=True).stderr; e=" ".join(e[e.rindex("Summary"):].split())
print(p.split("/")[-1],"| decoded",len(a)/48000,"s | lag",lag,"samples | codec error %.0f dB"%(20*np.log10(np.std(u-v)/np.std(v))),"|",e)

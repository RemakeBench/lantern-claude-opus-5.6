import subprocess,numpy as np
from concurrent.futures import ThreadPoolExecutor
def L(p): return np.frombuffer(subprocess.run(["ffmpeg","-v","error","-i",p,"-ac","1","-ar","48000","-f","f32le","-"],capture_output=True,check=True).stdout,np.float32)
def cents(x,a,b,f0):
    y=x[int(a*48000):int(b*48000)]; y=y*np.hanning(len(y)); n=2**20; F=np.abs(np.fft.rfft(y,n)); f=np.fft.rfftfreq(n,1/48000); s=(f>f0*2**(-45/1200))&(f<f0*2**(45/1200)); k=np.argmax(F*s); return 1200*np.log2(f[k]/f0)
def hit(x,a,b):
    y=x[int(a*48000):int(b*48000)]; e=np.sqrt(np.convolve(y**2,np.ones(240)/240,"same"))[::48]; d=np.diff(np.log(e+1e-4),prepend=np.log(e[0]+1e-4)); d=np.convolve(d,np.ones(12),"same"); return a+np.argmax(d)/1000
E4,A4,D5,G4,D4=329.63,440.,587.33,392.,293.66
X=dict(zip("A1 B1 C1 D1 E1 G2 F1".split(),ThreadPoolExecutor(4).map(L,[t+".mp3" for t in "A1 B1 C1 D1 E1 G2 F1".split()])))
for t,a,b,f,n in [("A1",5,15,E4,"E4"),("A1",87,93,D5,"D5"),("B1",17,30,E4,"E4"),("B1",56,66,D4,"D4"),("C1",2,5,D5,"D5"),("C1",17.2,20,G4/2,"G3"),("D1",8,16,E4,"E4"),("E1",5,30,E4,"E4"),("G2",10,24,A4,"A4"),("G2",10,24,D5,"D5"),("F1",12,16,D4,"D4"),("F1",.5,4,G4,"G4")]: print(t,n,"%.1f cents"%cents(X[t],a,b,f))
for t,a,b in [("A1",85.5,86.5),("A1",29.5,30.5),("D1",15.7,16.3),("C1",.8,1.3),("C1",4.8,5.3),("C1",8.8,9.3),("C1",12.8,13.3),("F1",0,1),("F1",4,4.8),("F1",10,10.9),("F1",11,11.9),("B1",31.8,32.6),("B1",47.5,48.4),("B1",55.2,56.2),("G2",15.8,16.3)]: print(t,"attack %.3f"%hit(X[t],a,b))

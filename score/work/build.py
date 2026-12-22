"""LANTERN score edit and film mix. Film time everywhere in seconds. Run: env -u PYTHONPATH python3 -I build.py
writes ../score.wav (75.000 s, 48 kHz stereo) and mix.wav (score + the film's own sound)."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from scipy import signal
from scipy.ndimage import minimum_filter1d, uniform_filter1d
H = os.path.dirname(os.path.abspath(__file__)); SR = 48000; N = 75*SR
def load(p): return np.frombuffer(subprocess.run(["ffmpeg","-v","error","-i",p,"-ac","2","-ar",str(SR),"-af","aresample=resampler=soxr" if "soxr" in FF else "anull","-f","f32le","-"],capture_output=True,check=True).stdout,np.float32).reshape(-1,2).astype(np.float64)
FF = subprocess.run(["ffmpeg","-hide_banner","-buildconf"],capture_output=True,text=True).stdout
names = "A1 B1 C1 D1 E1 G2 F1".split()
with ThreadPoolExecutor(4) as ex: SRC = dict(zip(names, ex.map(lambda t: load(f"{H}/takes/{t}.mp3"), names)))
db = lambda d: 10**(d/20)
def flt(x, kind, f, order=2): return signal.sosfilt(signal.butter(order, f, kind, fs=SR, output="sos"), x, axis=0)
def curve(pts, t): p = np.array(pts, float); return np.interp(t, p[:,0], p[:,1])
def rt(x, cents, pivot):   # retune by resampling around a pivot (seconds) that keeps its place
    r = 2**(cents/1200); n = np.arange(len(x)); q = (n - pivot*SR)*r + pivot*SR; return np.stack([np.interp(q, n, x[:,c], 0, 0) for c in (0,1)], 1)
SRC["A1t"] = rt(SRC["A1"], -9, 86.05)

dry = np.zeros((N + 8*SR, 2)); send = np.zeros_like(dry); STEMS = {}
def clip(tag, src, a, b, at, fi=.02, fo=.05, gain=0., level=None, auto=None, hp=None, lp=None, rev=.15, width=1., reverse=False):
    """src[a:b] placed at film time `at`. level = target RMS curve (dB, film time) | auto = gain curve (dB, film time)"""
    x = SRC[src]; i0, i1 = int(round(a*SR)), min(int(round(b*SR)), len(x)); y = x[max(i0,0):i1].copy()
    if reverse: y = y[::-1].copy()
    if hp: y = flt(y, "hp", hp)
    if lp: y = flt(y, "lp", lp)
    n = len(y); t = at + np.arange(n)/SR; g = np.full(n, db(gain))
    if level is not None:   # follow the target with a slow gain so that pulses and phrases survive
        w = int(2.5*SR); r = np.sqrt(uniform_filter1d((y**2).mean(1), w, mode="nearest") + 1e-9); g *= np.minimum(db(curve(level, t))/r, db(30.))
    if auto is not None: g *= db(curve(auto, t))
    f = np.ones(n); k = max(1,int(fi*SR)); f[:k] = np.sin(np.linspace(0,np.pi/2,k))**1; k = max(1,int(fo*SR)); f[-k:] *= np.cos(np.linspace(0,np.pi/2,k))
    y *= (g*f)[:,None]
    if width != 1: m = y.mean(1,keepdims=True); y = m + (y-m)*width
    o = int(round(at*SR)); s = max(0,-o); o = max(o,0); e = min(o+n-s, len(dry)); y = y[s:s+e-o]
    dry[o:e] += y; send[o:e] += y*rev; STEMS.setdefault(tag, np.zeros_like(dry))[o:e] += y

exec(open(f"{H}/cues.py").read())

# one shared hall: decaying stereo noise, darker as it fades, so that edits ring out instead of stopping
def hall(rt60=3.8, pre=.03):
    r = np.random.default_rng(4); n = int(rt60*1.3*SR); t = np.arange(n)/SR; w = r.standard_normal((n,2)); hi = w - flt(w,"lp",1800); lo = flt(w,"lp",1800)
    ir = lo*np.exp(-6.91*t/rt60)[:,None] + hi*np.exp(-6.91*t/(rt60*.45))[:,None]; ir = flt(flt(ir,"hp",140),"lp",7000); ir *= np.minimum(t/.04,1)[:,None]; ir /= np.sqrt((ir**2).sum(0)); return np.concatenate([np.zeros((int(pre*SR),2)), ir])
wet = signal.oaconvolve(send, hall(), axes=0)[:len(dry)]
score = flt(dry + wet*WET, "hp", 28)[:N]
tail = np.ones(N); k = int(.45*SR); tail[-k:] = np.cos(np.linspace(0,np.pi/2,k))**2; tail[:480] *= np.linspace(0,1,480); score *= tail[:,None]
def peaks(x): return np.abs(signal.resample_poly(x, 4, 1, axis=0)).max(1)[:4*len(x)].reshape(-1,4).max(1)   # 4x oversampled peak per sample
B = 48   # limiter control rate: 1 ms
def limit(x, ceil, gain=0., pk=None):   # look-ahead limiter: block minimum, 12 ms look-ahead, 180 ms release, smoothed below the needed gain
    pk = (peaks(x) if pk is None else pk)*db(gain); need = np.minimum(1, db(ceil)/np.maximum(pk,1e-9)).reshape(-1,B).min(1)
    g = minimum_filter1d(need, 2*12+3); a = np.exp(-B/SR/.18); s = 1.; o = np.empty(len(g))
    for i,v in enumerate(g): s = v if v < s else v + (s-v)*a; o[i] = s
    o = uniform_filter1d(uniform_filter1d(o, 11), 11); g = np.interp(np.arange(len(x)), np.arange(len(o))*B + B/2, o)
    return x*(g*db(gain))[:,None], 20*np.log10(o.min())
def write(p, x): subprocess.run(["ffmpeg","-v","error","-y","-f","f32le","-ar",str(SR),"-ac","2","-i","-","-c:a","pcm_s24le",p],input=x.astype(np.float32).tobytes(),check=True)
def lufs(x):
    e = subprocess.run(["ffmpeg","-hide_banner","-f","f32le","-ar",str(SR),"-ac","2","-i","-","-af","ebur128=peak=true:framelog=verbose","-f","null","-"],input=x.astype(np.float32).tobytes(),capture_output=True).stderr.decode(); s = e[e.rindex("Summary"):].split()
    return float(s[s.index("I:")+1]), float(s[s.index("LRA:")+1]), float(s[s.index("Peak:")+1])
if not os.path.exists(f"{H}/sfx.wav"): subprocess.run(["ffmpeg","-v","error","-y","-i",f"{H}/../../lantern_1080p.mp4","-vn","-c:a","pcm_f32le",f"{H}/sfx.wav"],check=True)   # the film's own sound, read only
sfx = load(f"{H}/sfx.wav")[:N]; assert len(sfx) == N
t = np.arange(N)/SR; m = sfx*db(SFX_DB) + score*db(curve(SCORE_IN_MIX, t))[:,None]
def level(x, ceil, target, path):   # find the gain that lands on the target loudness after limiting, then measure the result
    pk = peaks(x); g = target - lufs(x)[0]
    for _ in range(4):
        y, red = limit(x, ceil, g, pk); I, LRA, TP = lufs(y)
        if abs(target - I) < .05: break
        g += target - I
    env = 20*np.log10(np.maximum(np.abs(y).max(1),1e-6)/np.maximum(np.abs(x*db(g)).max(1),1e-6)); hit = [i for i in range(75) if env[i*SR:(i+1)*SR].min() < -1]; print(os.path.basename(path), "limited by more than 1 dB in seconds:", {i: round(float(env[i*SR:(i+1)*SR].min()),1) for i in hit})
    write(path, y); return f"{os.path.basename(path)}: {I} LUFS, LRA {LRA}, true peak {TP} dBTP, gain {g:.1f} dB, deepest limiting {red:.1f} dB"
with ThreadPoolExecutor(2) as ex: print("\n".join(ex.map(lambda q: level(*q), [(m, CEIL, TARGET, f"{H}/mix.wav"), (score, -1.5, SCORE_LUFS, f"{H}/../score.wav")])))
rms = lambda v, s: 20*np.log10(np.sqrt((v[s*SR:(s+1)*SR]**2).mean())+1e-6)
sm = score*db(curve(SCORE_IN_MIX,t))[:,None]; print(" s  score  sfx  diff | stems")
for s in range(75): print(f"{s:2d} {rms(sm,s):6.1f} {rms(sfx*db(SFX_DB),s):6.1f} {rms(sm,s)-rms(sfx*db(SFX_DB),s):6.1f} | " + " ".join(f"{k}{rms(v,s):.0f}" for k,v in STEMS.items() if rms(v,s) > -60))

#!/usr/bin/env python3
"""Unattended final render. Run detached:
  python3 tools/daemonize.py work/final/supervisor.log python3 "$PWD/tools/final.py" run        (absolute path: the daemon runs from /)
Rehearsal (same code path, small frames, own folder, own pod names, outputs stay in that folder):
  LANTERN_JOB=rehearsal python3 tools/daemonize.py work/rehearsal/supervisor.log python3 "$PWD/tools/final.py" run
State lives in work/final/state.json, so it can be killed and started again: finished chunks are never re-rendered.
  final.py run | status | assemble
Config: work/final/config.json {size, spp:{shot:n}, slices, crf, preset, chunk, gpus:[[id,cloud],...], pods, max_film_cost, deadline_utc}"""
import datetime, glob, hashlib, json, os, queue, shutil, subprocess, sys, tarfile, threading, time, traceback
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE); sys.path.insert(0, HERE)
import pod as P
JOB = os.environ.get("LANTERN_JOB", "final"); OUTD = ROOT if JOB == "final" else os.path.join(ROOT, "work", JOB); NAME = "Final render" if JOB == "final" else "Rehearsal (%s)" % JOB
W = os.path.join(ROOT, "work", JOB); SEG = os.path.join(W, "seg"); STI = os.path.join(W, "stills"); ST = os.path.join(W, "state.json")
for d in (W, SEG, STI): os.makedirs(d, exist_ok=True)
CFG = json.load(open(os.path.join(W, "config.json"))) if os.path.exists(os.path.join(W, "config.json")) else {}
FRAMES = 2250; SHOT0 = [1, 301, 601, 901, 1201, 1561, 1861, 2041, 2251]; L = threading.RLock()
def log(m):
    with L: print(time.strftime("%m-%d %H:%M:%SZ ", time.gmtime()) + m, flush=True)
def state(): return json.load(open(ST)) if os.path.exists(ST) else {}
def put(**kv):
    with L: s = state(); s.update(kv); t = ST + ".tmp"; json.dump(s, open(t, "w"), indent=1); os.replace(t, ST)
def chunks():   # chunks never cross a shot boundary, so one chunk builds one set and has one sample count
    out = []
    for s in range(8):
        a = SHOT0[s]
        while a < SHOT0[s + 1]: b = min(a + CFG["chunk"] - 1, SHOT0[s + 1] - 1); out.append((a, b, s + 1)); a = b + 1
    return out
def seg(c): return os.path.join(SEG, "seg_%04d_%04d.mp4" % (c[0], c[1]))
def sha(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""): h.update(b)
    return h.hexdigest()
def nframes(p):
    r = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-count_packets", "-show_entries", "stream=nb_read_packets", "-of", "csv=p=0", p], capture_output=True, text=True)
    try: return int(r.stdout.strip().strip(","))
    except ValueError: return -1
def deadline(): return datetime.datetime.fromisoformat(CFG["deadline_utc"].replace("Z", "+00:00")).timestamp()
DISK = {"low": False}   # set once: every worker then ends and terminates its pod instead of starting new ones
def stopped(): return DISK["low"] or os.path.exists(os.path.join(ROOT, "STOP")) or time.time() > deadline() or P.total(P.load()) >= CFG["max_film_cost"]
def why(): return "Mac disk low" if DISK["low"] else "STOP file" if os.path.exists(os.path.join(ROOT, "STOP")) else "deadline" if time.time() > deadline() else "budget"
def ssh(tag, cmd, timeout=120):
    try: r = P.ssh(tag, cmd, capture_output=True, text=True, timeout=timeout); return r.returncode, r.stdout, r.stderr
    except subprocess.TimeoutExpired: return 255, "", "timeout"
def pull(tag, src, dst): return subprocess.run(["rsync", "-a", "--partial", "--timeout=120", "-e", "ssh -F '%s'" % P.sshcfg(tag), "pod:" + src, dst], capture_output=True, text=True)
def source_tar():
    t = os.path.join(W, "src.tgz")
    if not os.path.exists(t):   # frozen once: every pod builds the same source
        with tarfile.open(t, "w:gz") as f:
            for n in ("src", "third_party", "CMakeLists.txt", "tools/pod_setup.sh"): f.add(os.path.join(ROOT, n), n, filter=lambda i: None if "/.git" in i.name else i)
    return t
def prepare(tag):
    t = source_tar(); cfg = P.sshcfg(tag)
    for k in range(3):
        if subprocess.run(["scp", "-q", "-F", cfg, t, "pod:/root/src.tgz"]).returncode == 0: break
        time.sleep(5)
    rc, o, e = ssh(tag, "sha256sum /root/src.tgz", 120)
    if o.split(" ")[0] != sha(t): raise RuntimeError("source upload checksum mismatch")
    rc, o, e = ssh(tag, "ls /usr/lib/x86_64-linux-gnu | grep -c libnvoptix.so", 60)
    if rc or o.strip() == "0": raise RuntimeError("host has no OptiX runtime")
    rc, o, e = ssh(tag, "mkdir -p /root/f && tar xzf /root/src.tgz -C /root/f && bash /root/f/tools/pod_setup.sh && cd /root/f && cmake -S . -B build -DLANTERN_GPU=ON -DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc -DCMAKE_CUDA_ARCHITECTURES=75 -DOIDN_DIR=/root/oidn > cmake.log 2>&1 && make -C build -j$(nproc) > make.log 2>&1; ls -la build/lantern build/optix_prog.optixir", 1500)
    if "lantern" not in o or rc: raise RuntimeError("build failed: " + (o + e)[-400:])
    log("%s ready: %s" % (tag, o.strip().split("\n")[0]))
def budget_spp(s):
    """Planned samples, lowered only if the chunks still missing would not fit under the cost cap: a film with fewer samples beats an unfinished one."""
    want = CFG["spp"][str(s)]
    if "sec_per_spp" not in CFG: return want
    need = sum((b - a + 1) * CFG["sec_per_spp"][str(z)] * CFG["spp"][str(z)] + 90 for a, b, z in chunks() if not os.path.exists(seg((a, b, z)))) / 3600 * CFG["ref_rate"]
    k = min(1.0, max(.35, (CFG["max_film_cost"] - .10 - P.total(P.load())) / max(need, 1e-6))); n = max(8, int(want * k) // CFG["slices"] * CFG["slices"])
    log("budget: missing chunks need $%.2f, ledger $%.2f, cap $%.2f -> beat %d at %d spp (planned %d)" % (need, P.total(P.load()), CFG["max_film_cost"], s, n, want)); return n
def render(tag, c):
    a, b, s = c; name = "seg_%04d_%04d" % (a, b); d = "/root/out/" + name; spp = budget_spp(s)
    cmd = "rm -rf %s && mkdir -p %s && cd /root/f && (setsid nohup sh -c './build/lantern film --start %d --end %d --size %s --spp %d --slices %d --crf %s --preset %s --stills %s -o %s/%s.mp4 > %s/log.txt 2>&1; echo $? > %s/rc; cd %s && sha256sum %s.mp4 > sha.txt; touch done' > /dev/null 2>&1 < /dev/null &) ; sleep 2; pgrep -f 'start %d --end' | head -1" % (d, d, a, b, CFG["size"], spp, CFG["slices"], CFG["crf"], CFG["preset"], d, d, name, d, d, d, name, a)
    rc, o, e = ssh(tag, cmd, 90)
    if rc or not o.strip(): raise RuntimeError("could not start chunk: " + (o + e)[-300:])
    t0 = time.time(); bad = 0; last = ""; lastmove = time.time()
    while True:
        time.sleep(15)
        if stopped(): raise SystemExit(why())
        rc, o, e = ssh(tag, "ls %s/done 2>/dev/null; tail -n 1 %s/log.txt; cat %s/rc 2>/dev/null" % (d, d, d), 60)
        if rc == 255: bad += 1
        else: bad = 0
        if o != last: last = o; lastmove = time.time()
        if bad > 12: raise RuntimeError("pod unreachable")
        if time.time() - lastmove > 900: raise RuntimeError("chunk stalled: " + last[-200:])
        if "/done" in o: break
    if shutil.disk_usage(ROOT).free < 5.2e9: DISK["low"] = True; raise SystemExit("Mac disk low")
    want = ssh(tag, "cat %s/sha.txt; cat %s/rc" % (d, d))[1].split()
    if not want or want[-1] != "0": raise RuntimeError("render rc: " + ssh(tag, "tail -5 %s/log.txt" % d)[1][-400:])
    tmp = os.path.join(SEG, name + ".part.mp4")
    for k in range(4):
        r = pull(tag, "%s/%s.mp4" % (d, name), tmp)
        if r.returncode == 0 and os.path.exists(tmp) and sha(tmp) == want[0]: break
        time.sleep(10)
    else: raise RuntimeError("download checksum mismatch")
    if nframes(tmp) != b - a + 1: raise RuntimeError("segment has %d frames" % nframes(tmp))
    pull(tag, d + "/*.png", STI + "/"); pull(tag, d + "/log.txt", os.path.join(SEG, name + ".log")); os.replace(tmp, seg(c)); ssh(tag, "rm -rf " + d)
    dt = time.time() - t0; log("%s done %s shot %d: %.1f s/frame, %.0f MB" % (tag, name, s, dt / (b - a + 1), os.path.getsize(seg(c)) / 1e6)); return dt
def worker(i, q, n_total):
    fails = 0; gen = 0; shy = []   # GPU/cloud pairs that just failed go to the back of the queue
    while not q.empty() and not stopped() and fails < 6:
        gen += 1; tag = JOB[:9] + "-p%d-%d" % (i, state().get("gen%d" % i, 0) + 1); put(**{"gen%d" % i: int(tag.rsplit("-", 1)[1])}); c = None
        try:
            hrs = max(.3, min(12, (deadline() - time.time()) / 3600)); ok = False
            order = [tuple(x) for x in CFG["gpus"]]; order = [x for x in order if x not in shy] + [x for x in order if x in shy]; cur = None
            for g, cl in order:
                try: ok = P.up(tag, hrs, g, cl, 40)
                except SystemExit as e: log("%s %s/%s: %s" % (tag, g, cl, e)); continue
                if ok: cur = (g, cl); break
                shy.append((g, cl))
            if not ok: shy.clear(); time.sleep(120); continue   # no capacity anywhere: wait, never give up before the deadline
            prepare(tag)
            while not stopped():
                try: c = q.get_nowait()
                except queue.Empty: break
                if os.path.exists(seg(c)): c = None; continue
                render(tag, c); c = None; fails = 0; n = sum(os.path.exists(seg(x)) for x in chunks()); put(done=n, total=n_total, ledger=round(P.total(P.load()), 3)); P.write_spend()
                if n == 1: P.progress(("First final-render chunk landed" if JOB == "final" else NAME + ": first chunk landed") + " on the Mac (%s, checksum and frame count verified)." % tag)
        except SystemExit as e: log("%s stopping: %s" % (tag, e))
        except Exception as e:
            fails += 1; shy.append(cur) if ok and cur else None; log("%s error: %s" % (tag, e)); traceback.print_exc()
        finally:
            if c is not None: q.put(c)
            for k in range(20):
                gone, st = P.terminate(P.PRE + tag)
                if gone: break
                time.sleep(20)
            open(os.path.join(P.PODS, "STOP-" + tag), "w").write("x"); log("%s terminated=%s %s ledger $%.2f" % (tag, gone, st, P.total(P.load()))); P.progress("Pod %s terminated (not listed: %s; re-GET %s). Ledger $%.2f." % (P.PRE + tag, gone, st, P.total(P.load())))
        if fails: time.sleep(60)
def assemble():
    cs = chunks(); miss = [c for c in cs if not os.path.exists(seg(c))]
    if miss: log("cannot assemble, missing %d chunks: %s" % (len(miss), miss[:6])); return False
    lst = os.path.join(W, "list.txt"); open(lst, "w").write("".join("file '%s'\n" % seg(c).replace("'", "'\\''") for c in cs)); wav = os.path.join(W, "sound.wav")
    if subprocess.run([os.path.join(ROOT, "work", "build_mac", "lantern"), "sound", "-o", wav]).returncode: return False
    out4 = os.path.join(OUTD, "lantern_4k.mp4"); out1 = os.path.join(OUTD, "lantern_1080p.mp4")
    r = subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", lst, "-i", wav, "-map", "0:v", "-map", "1:a", "-c:v", "copy", "-c:a", "aac", "-b:a", "256k", "-t", "75", "-movflags", "+faststart", out4])
    if r.returncode or nframes(out4) != FRAMES: log("concat failed: frames %d" % nframes(out4)); return False
    r = subprocess.run(["nice", "-n", "20", "ffmpeg", "-y", "-loglevel", "error", "-i", out4, "-vf", "scale=1920:1080:flags=lanczos", "-c:v", "libx264", "-profile:v", "high", "-preset", "medium", "-crf", "17", "-pix_fmt", "yuv420p", "-c:a", "copy", "-movflags", "+faststart", out1])
    subprocess.run(["nice", "-n", "20", "ffmpeg", "-y", "-loglevel", "error", "-i", out1, "-vf", "fps=1/3,scale=768:432,tile=5x5", "-frames:v", "1", "-q:v", "2", os.path.join(OUTD, "contact_sheet.jpg")])
    log("assembled: %s frames, 4K %.0f MB, 1080p rc %d" % (nframes(out4), os.path.getsize(out4) / 1e6, r.returncode)); return r.returncode == 0
def run():
    lock = os.path.join(W, "pid")
    if os.path.exists(lock):
        try: os.kill(int(open(lock).read()), 0); sys.exit("supervisor already running")
        except (OSError, ValueError): pass
    open(lock, "w").write(str(os.getpid())); subprocess.Popen(["caffeinate", "-i", "-s", "-w", str(os.getpid())])
    for p in P.mine() or []:   # pods left behind by a supervisor that died: their chunks are not home, so they only cost money
        if str(p["name"]).startswith(P.PRE + JOB[:9] + "-p"): gone, st = P.terminate(p["name"]); open(os.path.join(P.PODS, "STOP-" + p["name"][len(P.PRE):]), "w").write("x"); log("leftover %s terminated=%s %s" % (p["name"], gone, st))
    cs = chunks(); q = queue.Queue()
    for c in sorted([c for c in cs if not os.path.exists(seg(c))], key=lambda c: c[0]): q.put(c)
    put(started=state().get("started") or time.time(), total=len(cs)); log("%d chunks, %d to render, %d pods, film cap $%.2f, ledger $%.2f" % (len(cs), q.qsize(), CFG["pods"], CFG["max_film_cost"], P.total(P.load())))
    th = [threading.Thread(target=worker, args=(i, q, len(cs))) for i in range(CFG["pods"])]
    for t in th: t.start(); time.sleep(8)
    for t in th: t.join()
    left = [c for c in cs if not os.path.exists(seg(c))]; mine = P.mine(); log("workers finished; %d chunks missing; own pods listed: %s" % (len(left), mine)); P.write_spend()
    if not left:
        ok = assemble(); put(assembled=ok); P.progress(NAME + " home: all %d chunks, assembled=%s. Own pods still listed: %s. Ledger $%.2f." % (len(cs), ok, mine, P.total(P.load())))
    else: P.progress(NAME + ": supervisor ended with %d chunks missing (%s). Ledger $%.2f." % (len(left), why() if stopped() else "worker failures", P.total(P.load())))
    os.remove(lock)
if __name__ == "__main__":
    c = sys.argv[1] if len(sys.argv) > 1 else ""
    if c == "run": run()
    elif c == "assemble": print(assemble())
    elif c == "status": s = state(); print(json.dumps(s, indent=1)); print("chunks home:", sum(os.path.exists(seg(x)) for x in chunks()), "/", len(chunks()), " ledger $%.3f" % P.total(P.load()))
    else: print(__doc__)

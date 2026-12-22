#!/usr/bin/env python3
"""Pod lifecycle for this project. Run with: env -u PYTHONPATH python3 tools/pod.py <cmd>
  up <run-tag> --hours H [--gpu "id1;id2"] [--cloud COMMUNITY|SECURE] [--disk GB]   arm watchdog, create, wait for ssh
  down <run-tag>       terminate, prove it, write the ledger line in SPEND.md
  list                 this project's pods (name starts with o56space-game-)
  ledger               running total
  ssh <run-tag> cmd... | put <run-tag> <src...> <dst> | get <run-tag> <src> <dst>
Pods are always named o56space-game-<run-tag>. The key is read from the Keychain inside this process and never printed."""
import contextlib, datetime, fcntl, json, os, re, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE); sys.path.insert(0, HERE)
import runpod_api
PRE = "o56space-game-"; PODS = os.path.join(ROOT, "pods"); os.makedirs(PODS, exist_ok=True)   # ROOT is game/
KEY = os.path.expanduser("(SSH key, redacted)"); LEDGER = os.path.join(PODS, "ledger.json"); FILM = os.path.join(os.path.dirname(ROOT), "work", "pods", "ledger.json")   # read only: the film phase
IMAGE = "runpod/pytorch:2.4.0-py3.11-cuda12.4.1-devel-ubuntu22.04"; MAXRATE = 0.90; CAP = 9.00; GAMECAP = 0.85   # film plus game, and the game alone

def key():
    r = subprocess.run(["security", "find-generic-password", "-a", "(redacted)", "-s", "(redacted)", "-w"], capture_output=True, text=True)
    if r.returncode or not r.stdout.strip(): sys.exit("no API key readable")
    return r.stdout.strip()
C = runpod_api.Client(key=key)
def log(m): print(time.strftime("%H:%M:%SZ ", time.gmtime()) + m, flush=True)
def progress(m): open(os.path.join(os.path.dirname(ROOT), "PROGRESS.md"), "a").write("- %s %s\n" % (time.strftime("%H:%MZ", time.gmtime()), m))
@contextlib.contextmanager
def ledger():   # exclusive read-modify-write of the ledger across threads and processes
    with open(LEDGER + ".lock", "w") as f:
        fcntl.flock(f, fcntl.LOCK_EX); l = load(); yield l; save(l)
def load(): return json.load(open(LEDGER)) if os.path.exists(LEDGER) else {}
def save(l):
    t = "%s.%d.%d.tmp" % (LEDGER, os.getpid(), time.time_ns()); json.dump(l, open(t, "w"), indent=1); os.replace(t, LEDGER)
def cost(e, now=None): return e["rate"] * ((e.get("end") or now or time.time()) - e["start"]) / 3600.0
def total(l): return sum(cost(e) for e in l.values())
def film(): return total(json.load(open(FILM))) if os.path.exists(FILM) else 0.0
def mine():
    pods, via = C.list_pods()
    if pods is None: return None
    return [p for p in pods if str(p.get("name") or "").startswith(PRE)]
def write_spend():   # the film supervisor rewrites SPEND.md, so the game keeps its own file and re-inserts its section each time
    l = load(); t = 0; f = lambda x: time.strftime("%m-%d %H:%M", time.gmtime(x)) if x else "running"
    L = ["## Game phase (own ledger: game/pods/ledger.json)", "", "| run tag | GPU | cloud | $/hr | start (UTC) | end (UTC) | minutes | cost $ | game total $ | terminated, proof |", "|---|---|---|---|---|---|---|---|---|---|"]
    for n, e in sorted(l.items(), key=lambda kv: kv[1]["start"]):
        c = cost(e); t += c; L.append("| %s | %s | %s | %.3f | %s | %s | %.1f | %.3f | %.3f | %s |" % (n, e["gpu"], e["cloud"], e["rate"], f(e["start"]), f(e.get("end")), ((e.get("end") or time.time()) - e["start"]) / 60, c, t, e.get("proof", "")))
    L += ["", "**Film $%.2f + game $%.2f = $%.2f** of the $10.00 cap (no new pod at $9.00)." % (film(), t, film() + t)]
    sec = "\n".join(L) + "\n"; open(os.path.join(ROOT, "SPEND_GAME.md"), "w").write(sec); p = os.path.join(os.path.dirname(ROOT), "SPEND.md"); old = open(p).read() if os.path.exists(p) else ""
    k = old.find("## Game phase"); open(p, "w").write((old[:k] if k >= 0 else old.rstrip() + "\n\n") + sec)
def terminate(name):
    pods = mine(); ids = [p["id"] for p in (pods or []) if p["name"] == name]; e = load().get(name)
    if e and e["id"] not in ids and not e.get("end"): ids.append(e["id"])
    trail = []
    for pid in ids:
        for _ in range(4):
            ok, tr = C.terminate(pid); trail += tr
            if ok: break
            time.sleep(3)
    for _ in range(10):
        after = mine()
        if after is not None and not any(p["name"] == name for p in after): break
        time.sleep(3)
    gone = after is not None and not any(p["name"] == name for p in after); re_get = [C.rest("GET", "/pods/%s" % i) for i in ids]; st = ",".join("%s:%s" % (r.status, (r.body or {}).get("status") if isinstance(r.body, dict) else "") for r in re_get)
    with ledger() as l:
        if name in l and not l[name].get("end"):
            if gone: l[name]["end"] = time.time()
            l[name]["proof"] = ("list has no such pod; re-GET " + st) if gone else "NOT PROVEN"
    write_spend(); return gone, st
def rec(tag): return json.load(open(os.path.join(PODS, tag + ".json")))
def sshargs(r): return ["-i", KEY, "-o", "StrictHostKeyChecking=no", "-o", "UserKnownHostsFile=" + os.path.join(PODS, "known_hosts").replace(" ", "\\ "), "-o", "LogLevel=ERROR", "-o", "ConnectTimeout=15", "-o", "ServerAliveInterval=20", "-o", "IdentitiesOnly=yes"]
def sshcfg(tag):  # per-pod ssh config so paths with spaces never reach a shell
    r = rec(tag); p = os.path.join(PODS, tag + ".cfg"); open(p, "w").write('Host pod\n HostName %s\n Port %s\n User root\n IdentityFile %s\n IdentitiesOnly yes\n StrictHostKeyChecking no\n UserKnownHostsFile /dev/null\n LogLevel ERROR\n ConnectTimeout 15\n ServerAliveInterval 20\n ControlMaster no\n' % (r["host"], r["port"], KEY)); return p
def ssh(tag, cmd, **kw): return subprocess.run(["ssh", "-F", sshcfg(tag), "pod", cmd], **kw)

def up(tag, hours, gpus, cloud, disk=40, extra_stop=None):
    name = PRE + tag; l = load()
    if os.path.exists(os.path.join(os.path.dirname(ROOT), "STOP")): sys.exit("STOP file present")
    if film() + total(l) >= CAP or total(l) >= GAMECAP: sys.exit("film $%.2f + game $%.2f: no new pods" % (film(), total(l)))
    if name in l and not l[name].get("end"): sys.exit(name + " already running")
    now = time.time(); end = min(now + hours * 3600, datetime.datetime(2026, 12, 22, 21, 50, tzinfo=datetime.timezone.utc).timestamp()); stopf = os.path.join(PODS, "STOP-" + tag)
    if os.path.exists(stopf): os.remove(stopf)
    wl = os.path.join(PODS, "watchdog-" + tag + ".log"); pre = os.path.getsize(wl) if os.path.exists(wl) else 0
    pid = subprocess.run([sys.executable, os.path.join(HERE, "daemonize.py"), wl, sys.executable, os.path.join(HERE, "watchdog.py"), "--tag", name, "--deadline-ts", str(end), "--stopfile", os.path.join(os.path.dirname(ROOT), "STOP"), "--stopfile", stopf], capture_output=True, text=True).stdout.strip()
    for _ in range(40):
        t = open(wl).read()[pre:] if os.path.exists(wl) else ""
        if '"armed"' in t and '"present"' in t: break
        time.sleep(.5)
    else: sys.exit("watchdog did not arm: " + t[-400:])
    log("watchdog armed pid %s, deadline in %.1f h" % (pid, (end - now) / 3600))
    pub = subprocess.run(["ssh-keygen", "-y", "-f", KEY], capture_output=True, text=True).stdout.strip(); body = None; pod = None
    for cl in cloud.split(";"):
        for g in gpus.split(";"):
            body = {"name": name, "image": IMAGE, "cloud": cl, "gpu": {"id": g, "count": 1, "minCudaVersion": "12.4"}, "disk": disk, "ports": ["22/tcp"], "env": {"PUBLIC_KEY": pub, "NVIDIA_DRIVER_CAPABILITIES": "all"}, "stopAt": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(end))}
            r = C.rest("POST", "/pods", body, timeout=90); k = runpod_api.classify_create(r)
            if k == "created":
                pod = r.body; rate = float(pod.get("cost") or 0)
                with ledger() as l: l[name] = {"id": pod["id"], "gpu": g, "cloud": cl, "rate": rate, "start": time.time()}
                write_spend(); log("created %s on %s (%s) at $%.3f/hr" % (pod["id"], g, cl, rate))
                if rate > MAXRATE: terminate(name); log("rate above cap, terminated"); pod = None; continue
                break
            log("%s/%s: %s %s" % (cl, g, k, r.detail()[:160]))
            if k in ("infra", "transient"):   # the request may still have been placed: make sure nothing is orphaned
                time.sleep(5); terminate(name)
        if pod: break
    if not pod: open(stopf, "w").write("x"); sys.exit("no capacity")
    t0 = time.time()
    while time.time() - t0 < 300:   # healthy pods answer in about 10 s
        r = C.rest("GET", "/pods/" + pod["id"]); b = r.body if isinstance(r.body, dict) else {}; d = (b.get("ssh") or {}).get("direct")
        if b.get("status") == "RUNNING" and d:
            json.dump({"id": pod["id"], "host": d["host"], "port": d["port"], "gpu": body["gpu"]["id"], "rate": float(b.get("cost") or 0), "tag": tag, "vcpu": (b.get("gpu") or {}).get("vcpuCount"), "mem": (b.get("gpu") or {}).get("memory"), "cuda": b.get("cudaVersion")}, open(os.path.join(PODS, tag + ".json"), "w"))
            if ssh(tag, "true", capture_output=True).returncode == 0:
                log("ssh ready after %.0fs: %s" % (time.time() - t0, open(os.path.join(PODS, tag + ".json")).read())); progress("Pod %s up: %s, $%.3f/hr, watchdog armed first, deadline %s." % (name, body["gpu"]["id"], float(b.get("cost") or 0), body["stopAt"])); return True
        time.sleep(6)
    log("pod never became reachable; terminating"); terminate(name); open(stopf, "w").write("x"); return False
def down(tag):
    gone, st = terminate(PRE + tag); open(os.path.join(PODS, "STOP-" + tag), "w").write("x"); t = total(load()); log("terminated=%s re-GET=%s ledger=$%.3f" % (gone, st, t)); progress("Pod %s%s terminated (proof: not listed=%s, re-GET %s). Game ledger $%.2f, with film $%.2f." % (PRE, tag, gone, st, t, film() + t))
if __name__ == "__main__":
    a = sys.argv[1:]; cmd = a[0] if a else ""
    def opt(n, d): return a[a.index(n) + 1] if n in a else d
    if cmd == "up": sys.exit(0 if up(a[1], float(opt("--hours", "2")), opt("--gpu", "NVIDIA RTX 4000 Ada Generation;NVIDIA RTX A4500;NVIDIA RTX 2000 Ada Generation;NVIDIA GeForce RTX 3090"), opt("--cloud", "COMMUNITY;SECURE"), int(opt("--disk", "40"))) else 1)
    elif cmd == "down": down(a[1])
    elif cmd == "list": print(mine())
    elif cmd == "ledger": write_spend(); print("total $%.3f" % total(load())); print(open(os.path.join(ROOT, "SPEND_GAME.md")).read())
    elif cmd == "ssh": sys.exit(ssh(a[1], " ".join(a[2:])).returncode)
    elif cmd == "put": sys.exit(subprocess.run(["rsync", "-a", "--delete-excluded", "-e", "ssh -F '" + sshcfg(a[1]) + "'"] + a[2:-1] + ["pod:" + a[-1]]).returncode)
    elif cmd == "get": sys.exit(subprocess.run(["rsync", "-a", "-e", "ssh -F '" + sshcfg(a[1]) + "'", "pod:" + a[2], a[3]]).returncode)
    else: print(__doc__)

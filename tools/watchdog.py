#!/usr/bin/env python3
"""Independent pod reaper for ONE pod tag. Armed BEFORE the first billable call.

  daemonize.py <log> python3 watchdog.py --tag ironbloom-...-p0 --deadline-ts T \
      --stopfile <run>/STOP --stopfile <run>/STOP-p0

* matches pods ONLY by exact name == --tag, so it can never touch another
  project's pods (the account routinely has other people's runs on it);
* re-reads the API key itself (Keychain) at every sweep, so it works after the
  runner that armed it has died; the key is never printed or logged;
* sweeps on the deadline or when ANY of its stopfiles appears, then re-lists to
  PROVE the tag is gone, and keeps retrying if it cannot: through a network outage
  (no HTTP answer on any path -- run 180621 lost the Mac's DNS for the whole night)
  with backoff (30 s doubling to 5 min) for up to 24 h, never exiting with a pod
  still billing just because the network was down for two hours;
* never depends on one host: listing is REST v2 then GraphQL myself.pods, and
  terminating is REST DELETE, then REST action=terminate, then GraphQL
  podTerminate (runpod_api.py). At arm time it logs which paths answer.
* keeps the Mac awake (`caffeinate -i -s -w <own pid>`) while it is armed, so a
  sleeping laptop cannot silently suspend the reaper past the deadline.

Adapted from ~/kimodo-runpod/watchdog.py and ~/surface-pbr/render/pod/watchdog.py.
Test hooks (--api-base/--key-file) are refused unless the API is on localhost.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import runpod_api  # noqa: E402
from runpod_api import GRAPHQL, REST, is_local  # noqa: E402


def log(**kv):
    kv["at"] = round(time.time(), 1)
    kv["utc"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    print(json.dumps(kv), flush=True)


def read_key(a):
    if a.key_file:
        if not (is_local(a.api_base) and is_local(a.graphql_url)):
            return None                         # test hook only, never with the real API
        try:
            return open(a.key_file).read().strip() or None
        except OSError:
            return None
    r = subprocess.run(["security", "find-generic-password", "-a", "(redacted)",
                        "-s", "(redacted)", "-w"],
                       capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 and r.stdout.strip() else None


def client(a, k):
    return runpod_api.Client(a.api_base, a.graphql_url, key=lambda: k, timeout=45)


def list_tagged(c, tag):
    """-> ([ids], trail) with REST->GraphQL fallback, or (None, trail) if both fail."""
    pods, trail = c.list_pods()
    if pods is None:
        return None, trail
    return [p.get("id") for p in pods if p.get("name") == tag], trail


def sweep(a, reason):
    give_up = time.time() + a.give_up_hours * 3600
    attempt, delay = 0, a.retry_base
    while True:
        attempt += 1
        outage = False
        k = read_key(a)
        if not k:
            log(event="sweep-error", tag=a.tag, reason=reason, error="no api key readable")
        else:
            c = client(a, k)
            ids, trail = list_tagged(c, a.tag)
            if ids is None:
                outage = runpod_api.is_outage(trail)
                log(event="sweep-error", tag=a.tag, reason=reason,
                    error="pod list failed on every path", outage=outage, trail=trail)
            else:
                terms = {}
                for pid in ids:
                    for _ in range(3):
                        accepted, ttrail = c.terminate(pid)
                        terms[pid] = ttrail
                        if accepted:
                            break
                        time.sleep(3)
                after, atrail = list_tagged(c, a.tag)
                log(event="sweep", tag=a.tag, reason=reason, attempt=attempt, listed_via=trail,
                    killed=sorted(terms), terminate=terms, remaining_after=after,
                    relisted_via=atrail)
                if after == []:
                    return True
                outage = (after is None and runpod_api.is_outage(atrail)) or any(
                    runpod_api.is_outage(t) for t in terms.values())
        if time.time() > give_up:
            log(event="sweep-gave-up", tag=a.tag, reason=reason, after_hours=a.give_up_hours,
                note="pods may still be billing -- check the RunPod console NOW")
            return False
        wait = min(delay if outage else a.retry_base, max(give_up - time.time(), 0) + 0.1)
        log(event="sweep-retry", tag=a.tag, reason=reason, attempt=attempt, outage=outage,
            in_s=round(wait, 1), give_up_in_h=round((give_up - time.time()) / 3600, 2))
        time.sleep(wait)
        delay = min(delay * 2, a.retry_cap) if outage else a.retry_base


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", required=True)
    ap.add_argument("--deadline-ts", type=float, required=True)
    ap.add_argument("--stopfile", action="append", required=True)
    ap.add_argument("--interval", type=float, default=10.0)
    ap.add_argument("--api-base", default=REST)
    ap.add_argument("--graphql-url", default=GRAPHQL)
    ap.add_argument("--key-file", default=None)
    ap.add_argument("--no-caffeinate", action="store_true")
    # how long a sweep keeps trying, and its pacing through an outage (tests shrink them)
    ap.add_argument("--give-up-hours", type=float, default=24.0)
    ap.add_argument("--retry-base", type=float, default=30.0)
    ap.add_argument("--retry-cap", type=float, default=300.0)
    a = ap.parse_args()

    if (a.key_file or a.api_base != REST or a.graphql_url != GRAPHQL) and not (
            is_local(a.api_base) and is_local(a.graphql_url)):
        log(event="FATAL", tag=a.tag,
            error="--api-base/--graphql-url/--key-file are test hooks; localhost only")
        return 2
    k = read_key(a)
    reach = {}
    if k:
        c = client(a, k)
        reach = {"rest": c.list_pods_rest()[1], "graphql": c.list_pods_gql()[1]}
    log(event="armed", tag=a.tag, pid=os.getpid(), ppid=os.getppid(),
        deadline_ts=a.deadline_ts, deadline_in_min=round((a.deadline_ts - time.time()) / 60, 1),
        stopfiles=a.stopfile, key="present" if k else "MISSING", api=a.api_base,
        graphql=a.graphql_url, reach=reach)
    if not k:
        log(event="FATAL", tag=a.tag, error="no api key readable -- this watchdog cannot reap")
        return 2
    if not a.no_caffeinate and shutil.which("caffeinate"):
        subprocess.Popen(["caffeinate", "-i", "-s", "-w", str(os.getpid())],
                         stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                         stderr=subprocess.DEVNULL)

    last_beat = time.time()
    while True:
        hit = [s for s in a.stopfile if os.path.exists(s)]
        if hit:
            ok = sweep(a, "stopfile:" + os.path.basename(hit[0]))
            log(event="exit", tag=a.tag, reason="stopfile", clean=ok)
            return 0 if ok else 1
        if time.time() > a.deadline_ts:
            ok = sweep(a, "deadline")
            log(event="exit", tag=a.tag, reason="deadline", clean=ok)
            return 0 if ok else 1
        if time.time() - last_beat > 300:
            log(event="alive", tag=a.tag, deadline_in_min=round((a.deadline_ts - time.time()) / 60, 1))
            last_beat = time.time()
        time.sleep(a.interval)


if __name__ == "__main__":
    sys.exit(main())

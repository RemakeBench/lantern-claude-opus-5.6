"""RunPod API client shared by runner.py and watchdog.py (stdlib only).

  REST v2   https://api.runpod.io/v2      primary (create, get, list, terminate, catalog)
  GraphQL   https://api.runpod.io/graphql independent fallback for the two calls that
                                          must never fail: LIST pods, TERMINATE a pod
rest.runpod.io (REST v1) no longer exists (NXDOMAIN, 2026-12-09).

Shapes are taken from the v2 reference (docs.runpod.io/api-reference-v2, read
2026-12-09), not guessed:
  GET    /v2/pods                  -> {"pods": [Pod], "pagination": {"nextCursor", "hasNextPage"}}
  GET    /v2/pods/{id}             -> Pod {id, name, status, cost, ssh{direct{host,port,username}},
                                           runtime{ports[{private, public, type, ip}]}, ...}
  POST   /v2/pods                  -> 201 Pod | 202 QueuedPod (only with `queue`, never sent here)
  DELETE /v2/pods/{id}             -> 204, no body
  POST   /v2/pods/{id}/action      {"action": "terminate"} -> 204
  GET    /v2/catalog/gpus          -> {"gpus": [{id, name, manufacturer, memory, secure,
                                                  price{secure}, maxCount{secure}, availability}]}
  errors: application/problem+json {title, status, detail, code?, errors?}
  GraphQL: mutation { podTerminate(input: {podId: "..."}) }   (returns no fields)
           query { myself { pods { id name desiredStatus costPerHr } } }
For `recover` (docs read 2026-12-10, not exercised live yet):
  POST   /v2/pods/{id}/action      {"action": "start", "stopAt": RFC3339} -> 200 Pod
                                   (EXITED/ERROR only; no gpuCount: the pod keeps its gpu.count;
                                   409 when the account/host has no capacity)
  PATCH  /v2/pods/{id}             {"stopAt": RFC3339} -> 200 Pod ("rejected on a stopped pod";
                                   never restarts the pod)
  GraphQL: mutation { podResume(input: {podId: "...", gpuCount: 1}) { id desiredStatus } }

The key arrives through a callable and is only ever placed in the Authorization
header. It is never part of a URL, an argv, a log line or an exception message.
"""
import http.client
import json
import re
import socket
import ssl
import urllib.error
import urllib.parse
import urllib.request

REST = "https://api.runpod.io/v2"
GRAPHQL = "https://api.runpod.io/graphql"
DEAD_V1 = "https://rest.runpod.io/v1"
# Cloudflare rejects urllib's default agent on api.runpod.io.
UA = ("Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/124.0 Safari/537.36")
LOCAL_HOSTS = ("127.0.0.1", "localhost", "::1")
POD_ID = re.compile(r"^[A-Za-z0-9_-]{1,64}$")
INFRA_KINDS = ("dns", "connect", "timeout", "tls", "other")
# Resp.detail() for "no HTTP answer" reads "<kind> error: ..."; list/terminate trails carry it.
INFRA_TRAIL = re.compile(r"\b(?:dns|connect|timeout|tls|other) error: ")


def is_local(url):
    return urllib.parse.urlparse(url).hostname in LOCAL_HOSTS


def is_outage(trail):
    """True when EVERY path in a list/terminate trail got no HTTP answer at all (DNS, refused,
    reset, timeout, TLS): the network between this Mac and RunPod is down. RunPod answering
    with an error (401, 404, 5xx, a GraphQL error) is not an outage."""
    items = [trail] if isinstance(trail, str) else list(trail or [])
    return bool(items) and all(INFRA_TRAIL.search(str(t)) for t in items)


def classify_exc(e):
    """Transport failure -> 'dns' | 'timeout' | 'tls' | 'connect' | 'other'."""
    cands = [e]
    if isinstance(e, urllib.error.URLError) and not isinstance(e, urllib.error.HTTPError):
        cands.insert(0, e.reason)
    for x in cands:
        if isinstance(x, socket.gaierror):
            return "dns"
        if isinstance(x, (socket.timeout, TimeoutError)):
            return "timeout"
        if isinstance(x, ssl.SSLError):
            return "tls"
        if isinstance(x, (ConnectionError, http.client.HTTPException, OSError)):
            return "connect"
    return "other"


class Resp:
    """status: HTTP status, or None when no HTTP answer arrived (then `kind` says why)."""

    def __init__(self, status=None, body=None, kind=None, error=None, headers=None):
        self.status, self.body, self.kind, self.error = status, body, kind, error
        self.headers = headers or {}

    @property
    def ok(self):
        return self.status is not None and 200 <= self.status < 300

    @property
    def infra(self):
        return self.status is None

    def detail(self):
        """One line for logs: the problem+json detail (or GraphQL error), never headers."""
        if self.status is None:
            return "%s error: %s" % (self.kind, self.error)
        b = self.body
        if isinstance(b, dict):
            if b.get("errors") and isinstance(b["errors"], list) and isinstance(b["errors"][0], dict):
                return "; ".join(str(x.get("message")) for x in b["errors"])[:300]
            parts = [str(b[k]) for k in ("code", "title", "detail") if b.get(k)]
            if b.get("errors"):
                parts.append(str(b["errors"])[:200])
            if parts:
                return " | ".join(parts)[:300]
        return str(b)[:300]

    def __repr__(self):
        return "<HTTP %s %s>" % (self.status, self.detail()[:80])


def _parse(raw):
    if not raw:
        return None
    try:
        return json.loads(raw)
    except ValueError:
        return raw.decode(errors="replace")[:600]


class Client:
    def __init__(self, rest=REST, graphql=GRAPHQL, key=None, timeout=45):
        if rest == DEAD_V1:                     # sessions written before the v2 port
            rest = REST
        self.rest_base, self.graphql_url = rest.rstrip("/"), graphql
        self._key_fn, self.timeout = key, timeout

    # ------------------------------------------------------------ transport
    def _req(self, url, method, body=None, timeout=None):
        data = json.dumps(body).encode() if body is not None else None
        h = {"Authorization": "Bearer " + self._key_fn(), "User-Agent": UA,
             "Accept": "application/json, application/problem+json"}
        if data is not None:
            h["Content-Type"] = "application/json"
        req = urllib.request.Request(url, data=data, method=method, headers=h)
        try:
            with urllib.request.urlopen(req, timeout=timeout or self.timeout) as r:
                return Resp(r.status, _parse(r.read()), headers=dict(r.headers))
        except urllib.error.HTTPError as e:
            try:
                raw = e.read()
            except Exception:                   # noqa: BLE001
                raw = b""
            return Resp(e.code, _parse(raw), headers=dict(e.headers or {}))
        except Exception as e:                  # noqa: BLE001 -- classified, never raised
            return Resp(None, None, classify_exc(e), "%s: %s" % (type(e).__name__, e))

    def rest(self, method, path, body=None, timeout=None):
        return self._req(self.rest_base + path, method, body, timeout)

    def gql(self, query, timeout=None):
        r = self._req(self.graphql_url, "POST", {"query": query}, timeout)
        if r.ok and isinstance(r.body, dict) and r.body.get("errors"):
            r.gql_errors = r.body["errors"]
        return r

    # ------------------------------------------------------------ list
    def list_pods_rest(self):
        out, cursor = [], None
        for _ in range(100):
            q = "?limit=1000" + ("&cursor=" + urllib.parse.quote(cursor, safe="") if cursor else "")
            r = self.rest("GET", "/pods" + q)
            if r.status != 200 or not isinstance(r.body, dict) or not isinstance(r.body.get("pods"), list):
                return None, "rest: %s" % (r.detail() if r.status != 200 else "unexpected body")
            out += [{"id": p.get("id"), "name": p.get("name"), "status": p.get("status"),
                     "cost": p.get("cost")} for p in r.body["pods"] if isinstance(p, dict)]
            pg = r.body.get("pagination") or {}
            if not pg.get("hasNextPage") or not pg.get("nextCursor"):
                return out, "rest"
            cursor = pg["nextCursor"]
        return None, "rest: pagination did not end after 100 pages"

    def list_pods_gql(self):
        r = self.gql("query { myself { pods { id name desiredStatus costPerHr } } }")
        if not r.ok or getattr(r, "gql_errors", None) or not isinstance(r.body, dict):
            return None, "graphql: %s" % r.detail()
        pods = ((r.body.get("data") or {}).get("myself") or {}).get("pods")
        if not isinstance(pods, list):
            return None, "graphql: no myself.pods in the answer"
        return [{"id": p.get("id"), "name": p.get("name"), "status": p.get("desiredStatus"),
                 "cost": p.get("costPerHr")} for p in pods if isinstance(p, dict)], "graphql"

    def list_pods(self):
        """REST first, GraphQL if REST fails. -> (pods | None, trail). TERMINATED pods
        are dropped: they no longer exist or bill."""
        trail = []
        for fn in (self.list_pods_rest, self.list_pods_gql):
            pods, via = fn()
            trail.append(via)
            if pods is not None:
                return [p for p in pods if str(p.get("status") or "").upper() != "TERMINATED"], trail
        return None, trail

    # ------------------------------------------------------------ terminate
    def terminate(self, pod_id):
        """Every path until one says 2xx: REST DELETE, REST action=terminate, GraphQL
        podTerminate. 404 / 'not found' is recorded but NOT trusted on its own (a
        renamed route also 404s), so the next path is still tried. The caller must
        still PROVE termination by re-listing. -> (accepted, trail)."""
        if not POD_ID.match(str(pod_id)):
            return False, ["refused: unsafe pod id %r" % pod_id]
        trail, gone_says = [], 0
        r = self.rest("DELETE", "/pods/%s" % pod_id)
        trail.append("rest DELETE -> %s" % (r.status if r.status is not None else r.detail()))
        if r.ok:
            return True, trail
        gone_says += r.status == 404
        r = self.rest("POST", "/pods/%s/action" % pod_id, {"action": "terminate"})
        trail.append("rest action=terminate -> %s" % (r.status if r.status is not None else r.detail()))
        if r.ok:
            return True, trail
        gone_says += r.status == 404
        r = self.gql('mutation { podTerminate(input: {podId: "%s"}) }' % pod_id)
        errs = getattr(r, "gql_errors", None)
        trail.append("graphql podTerminate -> %s" % (r.status if r.status is not None else r.detail())
                     + (" errors: %s" % r.detail() if errs else ""))
        if r.ok and not errs:
            return True, trail
        if errs and re.search(r"not found|does not exist|no pod", r.detail(), re.I):
            gone_says += 1
        return gone_says > 0, trail

    # ------------------------------------------------------------ one pod (recover)
    def get_pod(self, pod_id):
        """-> (status, Pod | None, via). status: RUNNING / EXITED / ... as RunPod says it,
        "GONE" when GraphQL answers and does not list the pod (or lists it TERMINATED), or
        None when nothing answered. REST GET first; GraphQL myself.pods otherwise."""
        if not POD_ID.match(str(pod_id)):
            return None, None, "refused: unsafe pod id %r" % pod_id
        r = self.rest("GET", "/pods/%s" % pod_id)
        if r.status == 200 and isinstance(r.body, dict) and r.body.get("id") == pod_id:
            return (str(r.body.get("status") or "").upper() or None), r.body, "rest"
        pods, via = self.list_pods_gql()
        if pods is None:
            return None, None, "rest: %s; %s" % (r.detail(), via)
        mine = [p for p in pods if p.get("id") == pod_id]
        st = str(mine[0].get("status") or "").upper() if mine else "TERMINATED"
        return ("GONE" if st == "TERMINATED" else st or None), None, "graphql (rest: %s)" % (
            r.status if r.status is not None else r.detail())

    def start_pod(self, pod_id, stop_at=None):
        """REST v2 start of an EXITED pod, with a fresh server-side stopAt in the same call."""
        if not POD_ID.match(str(pod_id)):
            return Resp(None, None, "other", "refused: unsafe pod id")
        body = {"action": "start"}
        if stop_at:
            body["stopAt"] = stop_at
        return self.rest("POST", "/pods/%s/action" % pod_id, body)

    def resume_pod_gql(self, pod_id, gpu_count=1):
        if not POD_ID.match(str(pod_id)):
            return Resp(None, None, "other", "refused: unsafe pod id")
        return self.gql('mutation { podResume(input: {podId: "%s", gpuCount: %d}) { id desiredStatus } }'
                        % (pod_id, int(gpu_count)))

    def set_stop_at(self, pod_id, stop_at):
        if not POD_ID.match(str(pod_id)):
            return Resp(None, None, "other", "refused: unsafe pod id")
        return self.rest("PATCH", "/pods/%s" % pod_id, {"stopAt": stop_at})

    # ------------------------------------------------------------ catalog
    def gpu_catalog(self, count=1):
        """v2 catalog normalised to the GraphQL gpuTypes shape that rank_offers reads."""
        r = self.rest("GET", "/catalog/gpus?include=AVAILABILITY&product=POD&cloud=SECURE&count=%d"
                      % count)
        if r.status != 200 or not isinstance(r.body, dict) or not isinstance(r.body.get("gpus"), list):
            return None, "rest catalog: %s" % r.detail()
        out = []
        for g in r.body["gpus"]:
            price = (g.get("price") or {}).get("secure")
            avail = g.get("availability")
            maxc = (g.get("maxCount") or {}).get("secure") or 0
            out.append({"id": g.get("id"), "displayName": g.get("name") or g.get("id"),
                        "memoryInGb": g.get("memory"), "secureCloud": bool(g.get("secure")),
                        "manufacturer": g.get("manufacturer"),
                        "lowestPrice": None if price is None else {
                            "uninterruptablePrice": price,
                            "stockStatus": None if avail in (None, "NONE") else str(avail).title(),
                            "availableGpuCounts": list(range(1, int(maxc) + 1))}})
        return out, "rest catalog"


GPU_QUERY = """query { gpuTypes { id displayName memoryInGb secureCloud
  lowestPrice(input:{gpuCount:1, secureCloud:true}) {
    stockStatus uninterruptablePrice availableGpuCounts } } }"""


def gpu_types(client):
    """Pricing: GraphQL gpuTypes (proven), then the v2 catalog. -> (types | None, trail)."""
    trail = []
    r = client.gql(GPU_QUERY)
    types = ((r.body or {}).get("data") or {}).get("gpuTypes") if isinstance(r.body, dict) else None
    if r.ok and not getattr(r, "gql_errors", None) and isinstance(types, list):
        return types, ["graphql gpuTypes"]
    trail.append("graphql gpuTypes: %s" % r.detail())
    types, via = client.gpu_catalog()
    trail.append(via)
    return types, trail


# Create outcome classes (POST /v2/pods), from the v2 create reference:
#   400 "could not be placed" = no capacity (no machine-readable code)   -> next offer / retry
#   402 insufficient balance; 401/403 auth or pool access; 409 concurrency limit;
#   413/422 our body is wrong                                            -> stop the run
#   429 rate limited; 5xx transient                                      -> retry
#   no HTTP answer (DNS, refused, reset, timeout, TLS)                   -> INFRA: stop cleanly
CAPACITY = re.compile(r"could not be placed|capacity|no longer any instances|no instances|"
                      r"not available|unavailable|insufficient (?:gpu|resources|capacity)|"
                      r"out of stock|no (?:gpu|machine)s? (?:is |are )?available", re.I)


def classify_create(r):
    if r.status is None:
        return "infra"
    if r.status == 201 and isinstance(r.body, dict) and r.body.get("id"):
        return "created"
    if r.status == 202:
        return "queued"
    if r.status == 400:
        return "capacity" if CAPACITY.search(r.detail()) else "rejected"
    if r.status == 429:
        return "rate"
    if r.status >= 500:
        return "transient"
    return "fatal"       # 200/201 without an id, 401, 402, 403, 404, 409, 413, 422, ...

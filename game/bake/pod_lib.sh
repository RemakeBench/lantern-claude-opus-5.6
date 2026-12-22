# Shared by run.sh and earth.sh (sourced; runs on the Mac). Every pod action goes through tools/pod.py.
#   pod_begin <name> <hours>    pod_push <local file> <remote file>    pod_pull <remote file> <local file>    R <remote command>
# The pod is always taken down when the script ends, also after an error or Ctrl-C.
#   KEEP_POD=1        leave it running (then take it down yourself: python3 tools/pod.py down <tag>)
#   REUSE_POD=<tag>   use a pod that is already up, and leave it running
# Cards that rent for at most $0.30/hr; a pod that turns out dearer is taken down at once.
GPUS_COMMUNITY=${GPUS_COMMUNITY:-"NVIDIA RTX 4000 Ada Generation;NVIDIA RTX A4500;NVIDIA RTX A5000;NVIDIA GeForce RTX 3090;NVIDIA RTX 2000 Ada Generation;NVIDIA RTX A4000;NVIDIA GeForce RTX 3080 Ti;NVIDIA GeForce RTX 3080;NVIDIA GeForce RTX 3070"}
GPUS_SECURE=${GPUS_SECURE:-"NVIDIA RTX 4000 Ada Generation;NVIDIA RTX A4500;NVIDIA RTX A5000;NVIDIA RTX 2000 Ada Generation;NVIDIA RTX A4000"}
MAX_RATE=0.30
GAME="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; WK="$GAME/work/bake"; mkdir -p "$WK"; POD_TAG=""
P() { env -u PYTHONPATH python3 "$GAME/tools/pod.py" "$@"; }
R() { P ssh "$POD_TAG" "$@"; }
pod_down() { if [ -n "$POD_TAG" ]; then echo "taking pod $POD_TAG down"; P down "$POD_TAG" || P down "$POD_TAG"; POD_TAG=""; fi; }
pod_end() { local c=$?; trap - EXIT INT TERM HUP; if [ -n "$POD_TAG" ] && [ -n "$KEEP_POD" ]; then echo "pod $POD_TAG left running"; else pod_down; fi; exit $c; }
quick_up() {   # pod.py waits 5 minutes for a host that never answers; good ones answer in about 10 s, so 100 s after creation is enough
    [ -n "$2" ] || return 1; local l="$WK/up-$POD_TAG.log" u t=0 r=0; : > "$l"; P up "$POD_TAG" --hours "$1" --gpu "$2" --cloud "$3" --disk 30 > "$l" 2>&1 & u=$!
    while kill -0 $u 2>/dev/null; do sleep 2; grep -q " created " "$l" && t=$((t + 2)); [ $t -lt 100 ] || { kill $u 2>/dev/null; wait $u 2>/dev/null || true; grep -v capacity "$l"; echo "no answer after 100 s"; pod_down_keep_tag; drop_card; rm -f "$l"; return 1; }; done
    wait $u || r=1; grep -v capacity "$l" || true; rm -f "$l"; return $r
}
pod_down_keep_tag() { P down "$POD_TAG" || P down "$POD_TAG"; }
pod_begin() {   # the time is part of the tag, because the ledger keeps one line per tag
    trap pod_end EXIT; trap 'exit 130' INT; trap 'exit 143' TERM HUP
    if [ -n "$REUSE_POD" ]; then POD_TAG=$REUSE_POD; KEEP_POD=1; R true; return; fi
    local round; for round in 1 2 3 4 5 6 7 8; do
        POD_N=$((POD_N + 1)); POD_TAG="$1-$(date -u +%H%M%S)"; [ $POD_N -gt 1 ] && POD_TAG+="b$POD_N"
        quick_up "$2" "$GPUS_COMMUNITY" COMMUNITY && break
        POD_TAG="$POD_TAG-s"; quick_up "$2" "$GPUS_SECURE" SECURE && break
        [ $round -lt 8 ] || { echo "no pod to be had"; return 1; }; echo "nothing usable, asking again in 40 s"; sleep 40
    done
    env -u PYTHONPATH python3 -c 'import json,sys; r=json.load(open(sys.argv[1]))["rate"]; print("rate $%.3f/hr" % r); sys.exit(r > float(sys.argv[2]))' "$GAME/pods/$POD_TAG.json" $MAX_RATE || { echo "this pod costs more than \$$MAX_RATE per hour"; return 1; }
}
sha() { shasum -a 256 "$1" | cut -d' ' -f1; }
pod_push() { local h i r; h=$(sha "$1"); for i in 1 2 3; do R "cat > '$2'" < "$1" || true; r=$(R "sha256sum '$2' | cut -d' ' -f1"); [ "$h" = "$r" ] && { echo "uploaded $(basename "$1") sha256 ${h:0:12} ok"; return 0; }; echo "checksum mismatch, attempt $i"; done; return 1; }
pod_pull() { local h i r; h=$(R "sha256sum '$1' | cut -d' ' -f1"); for i in 1 2 3; do R "cat '$1'" > "$2" || true; r=$(sha "$2"); [ -n "$h" ] && [ "$h" = "$r" ] && { echo "downloaded $(basename "$2") sha256 ${h:0:12} ok"; return 0; }; echo "checksum mismatch, attempt $i"; done; return 1; }
host_ok() {   # OptiX runtime present, and 4 MB up and 12 MB down in 8 s each: some hosts have no ray tracing or a crawling network
    local n; R 'ls /usr/lib/x86_64-linux-gnu | grep -q nvoptix' || { echo "host without OptiX runtime"; return 1; }
    [ -s "$WK/probe.bin" ] || head -c 4000000 /dev/urandom > "$WK/probe.bin"
    R "timeout 8 cat > /root/probe.bin" < "$WK/probe.bin" 2>/dev/null || true; [ "$(R 'stat -c %s /root/probe.bin')" = 4000000 ] || { echo "slow upload"; return 1; }
    n=$(R "timeout 8 head -c 12000000 /dev/urandom" | wc -c); [ $n -eq 12000000 ] || { echo "slow download"; return 1; }
}
drop_card() {   # the same bad host tends to come back: leave its card out for the rest of this run
    local g; g=$(env -u PYTHONPATH python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["o56space-game-" + sys.argv[2]]["gpu"])' "$GAME/pods/ledger.json" "$POD_TAG"); echo "leaving out $g"
    case $POD_TAG in *-s) GPUS_SECURE=$(without "$GPUS_SECURE" "$g");; *) GPUS_COMMUNITY=$(without "$GPUS_COMMUNITY" "$g");; esac
}
without() { env -u PYTHONPATH python3 -c 'import sys; print(";".join(x for x in sys.argv[1].split(";") if x != sys.argv[2]))' "$1" "$2"; }
mtar() { COPYFILE_DISABLE=1 tar --no-xattrs --no-mac-metadata "$@"; }

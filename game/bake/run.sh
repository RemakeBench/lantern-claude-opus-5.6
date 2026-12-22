#!/bin/bash
# Bakes a level on a pod. Run on the Mac from game/:
#   bake/run.sh <level folder> <out folder> [samples = 256] [more options for the baker, e.g. --probe-spp 1024 --view-spp 512]
# The level folder holds level.json, level.bin and the raw albedo files (fields: bake/src/level.h). The pod always goes down at the end.
set -e; HERE="$(cd "$(dirname "$0")" && pwd)"
[ -f "$1/level.json" ] && [ -f "$1/level.bin" ] && [ -n "$2" ] || { sed -n '2,4p' "$0"; exit 2; }
LEVEL="$(cd "$1" && pwd)"; mkdir -p "$2"; OUT="$(cd "$2" && pwd)"; SPP=${3:-256}; [ $# -ge 3 ] && shift 3 || shift $#
OPT=""; for a in "$@"; do OPT+=" $(printf %q "$a")"; done
source "$HERE/pod_lib.sh"; J="$WK/run-$$"; mkdir -p "$J"
SRC=$(cd "$HERE" && cat src/* src/*/* build_pod.sh 2>/dev/null | shasum -a 256 | cut -c1-16)   # an unchanged source is not rebuilt on a reused pod
bash "$HERE/oidn_pack.sh" "$WK/oidn"
mtar -czf "$J/src.tgz" -C "$HERE" src third_party build_pod.sh; mtar -czf "$J/level.tgz" -C "$LEVEL" .
for try in 1 2 3 4 5 6; do
    pod_begin bake ${HOURS:-0.5}; if [ -n "$REUSE_POD" ] || host_ok; then break; fi
    [ $try -lt 6 ] || { echo "six unusable hosts, giving up"; exit 1; }; drop_card; pod_down
done
pod_push "$J/src.tgz" /root/src.tgz; pod_push "$J/level.tgz" /root/level.tgz; [ -n "$REUSE_POD" ] || pod_push "$WK/oidn/oidn_cuda.tgz" /root/oidn_cuda.tgz
R 'MIN=1 bash -s' < "$GAME/tools/pod_setup.sh" > "$J/setup.log" 2>&1 || { tail -5 "$J/setup.log"; exit 1; }
head -3 "$J/setup.log"
R "set -e; mkdir -p /root/bake /root/level /root/out_bake; rm -rf /root/level/* /root/out_bake/*; tar xzf /root/src.tgz -C /root/bake; tar xzf /root/level.tgz -C /root/level; cd /root/bake; [ \"\$(cat build/id 2>/dev/null)\" = $SRC ] || { rm -rf build; bash build_pod.sh; echo $SRC > build/id; }; timeout 1500 build/bake /root/level /root/out_bake --spp $SPP$OPT && cd /root/out_bake && sha256sum * > /root/files.sha && mv /root/files.sha files.sha256 && ls *.bin *.f32 2>/dev/null | xargs -P 8 -n 1 gzip -1 && tar cf /root/out.tar ."
pod_pull /root/out.tar "$J/out.tar"; [ -n "$KEEP_POD" ] || pod_down
tar xf "$J/out.tar" -C "$OUT"; (cd "$OUT" && gunzip -f *.gz && shasum -a 256 -c files.sha256 --quiet) && echo "all files check out in $OUT"; rm -rf "$J"
env -u PYTHONPATH python3 "$GAME/tools/pod.py" ledger | head -1

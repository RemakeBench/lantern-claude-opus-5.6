#!/bin/bash
# Sync the source to a pod, build there, run lantern, bring back what it wrote.
#   tools/gpu.sh <pod run-tag> <workdir name> <local out dir> <lantern args...>     write outputs with -o OUT/<file>
# ("OUT" in the arguments is replaced by the remote output directory; the local out dir is emptied first.)
# ONLY="globs" limits which asset files are compiled; SRCDIR=work/good builds the last-known-good snapshot; TAIL=n lines of output.
set -e; cd "$(dirname "$0")/.."; T=$1; N=$2; D=$3; shift 3; rm -rf "$D"; mkdir -p "$D"; B=${SRCDIR:-.}
CFG="work/pods/$T.cfg"; [ -f "$CFG" ] || env -u PYTHONPATH python3 tools/pod.py ssh $T true
S() { ssh -F "$CFG" pod "$@"; }
S "mkdir -p /root/w/$N"; rsync -aL --delete --exclude build --exclude '.*' -e "ssh -F '$CFG'" $B/src $B/CMakeLists.txt $B/third_party tools pod:/root/w/$N/
A=""; for x in "$@"; do x=${x//OUT/\/root\/out\/$N}; A+=" $(printf %q "$x")"; done
S "cd /root/w/$N && mkdir -p build /root/out/$N && rm -rf /root/out/$N/* && ([ -f build/Makefile ] || cmake -S . -B build -DLANTERN_GPU=ON -DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc -DCMAKE_CUDA_ARCHITECTURES=75 -DOIDN_DIR=/root/oidn '-DONLY=${ONLY}' > build/cmake.log 2>&1 || { tail -30 build/cmake.log; exit 1; }) && { make -C build -j\$(nproc) > build/log.txt 2>&1 || { grep -E -A4 'error|Error' build/log.txt | head -60; exit 1; }; } && [ -n '$A' ] && ./build/lantern $A 2>&1 | tail -${TAIL:-40}"
rsync -a -e "ssh -F '$CFG'" pod:/root/out/$N/ "$D/"

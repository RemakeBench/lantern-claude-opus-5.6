#!/bin/bash
# Bakes the Earth maps on a pod and brings them to bake/out/earth/: bake/earth.sh   (run from game/)
set -e; source "$(dirname "$0")/pod_lib.sh"; cd "$GAME/bake"; OUT="$GAME/bake/out/earth"; mkdir -p "$OUT"
mtar -czf "$WK/earth_src.tgz" src third_party/stb; pod_begin bake-earth 0.3
pod_push "$WK/earth_src.tgz" /root/src.tgz
R "set -e; mkdir -p /root/b/out && cd /root/b && tar xzf ../src.tgz && nvidia-smi -L && /usr/local/cuda/bin/nvcc -std=c++20 -O3 --extended-lambda --use_fast_math -w src/earthmaps.cu -o earthmaps && ./earthmaps out && cd out && ls -la && tar cf /root/earth.tar *.png"
pod_pull /root/earth.tar "$WK/earth.tar"; tar xf "$WK/earth.tar" -C "$OUT"; rm "$WK/earth.tar"; ls -la "$OUT"

#!/bin/bash
# Runs on a fresh pod: toolchain, OIDN, and a check that the OptiX runtime is visible. Exit code 7: this host has no OptiX runtime; 8: its network is too slow.
#   env -u PYTHONPATH python3 tools/pod.py ssh <tag> 'bash -s' < tools/pod_setup.sh            everything (ffmpeg, rsync, cmake, OIDN)
#   env -u PYTHONPATH python3 tools/pod.py ssh <tag> 'MIN=1 bash -s' < tools/pod_setup.sh      only what bake/ needs (OIDN), much faster
set -e; export DEBIAN_FRONTEND=noninteractive; mkdir -p /root/dl /root/out; cd /root/dl
nvidia-smi -L; nvidia-smi --query-gpu=driver_version,memory.total --format=csv,noheader; echo "$(nproc) CPUs"
ls /usr/lib/x86_64-linux-gnu | grep -q nvoptix || { echo "NO-OPTIX-RUNTIME"; exit 7; }
V=2.3.3; # a copy sent ahead by bake/run.sh saves the download
oidn() { [ -d /root/oidn ] && return 0; [ -s /root/oidn_cuda.tgz ] && tar xzf /root/oidn_cuda.tgz && mv oidn-$V.x86_64.linux /root/oidn && return 0; curl -sfL --retry 1 --speed-limit 1500000 --speed-time 15 -o oidn.tgz https://github.com/RenderKit/oidn/releases/download/v$V/oidn-$V.x86_64.linux.tar.gz && tar xzf oidn.tgz && mv oidn-$V.x86_64.linux /root/oidn && rm oidn.tgz; }
oidn & O=$!
if [ -z "$MIN" ]; then
    (apt-get update -qq && apt-get install -y -qq ffmpeg rsync cmake) > apt.log 2>&1 || tail -5 apt.log
    pip install -q "cmake>=3.28" 2>&1 | tail -1; cmake --version | head -1; ffmpeg -version | head -1
fi
wait $O || { echo "SLOW-NETWORK"; exit 8; }; ln -sf /usr/local/cuda/bin/nvcc /usr/local/bin/nvcc; nvcc --version | tail -2 | head -1; ls /root/oidn/lib | grep -i cuda | head -2

#!/bin/bash
# Runs on the pod: toolchain, OIDN, and a check that the OptiX runtime is visible.
set -e; export DEBIAN_FRONTEND=noninteractive; mkdir -p /root/dl /root/out; cd /root/dl
(apt-get update -qq && apt-get install -y -qq ffmpeg rsync cmake) > apt.log 2>&1 || tail -5 apt.log
pip install -q "cmake>=3.28" 2>&1 | tail -1; ln -sf /usr/local/cuda/bin/nvcc /usr/local/bin/nvcc
V=2.3.3; [ -d /root/oidn ] || { curl -sL -o oidn.tgz https://github.com/RenderKit/oidn/releases/download/v$V/oidn-$V.x86_64.linux.tar.gz; tar xzf oidn.tgz; mv oidn-$V.x86_64.linux /root/oidn; }
nvidia-smi -L; nvidia-smi --query-gpu=driver_version,memory.total --format=csv,noheader; nproc; nvcc --version | tail -2 | head -1; cmake --version | head -1; ffmpeg -version | head -1
ls /usr/lib/x86_64-linux-gnu | grep -E "nvoptix|rtcore" || echo "NO-OPTIX-RUNTIME"; ls /usr/share/nvidia 2>/dev/null | head; ls /root/oidn/lib | grep -i cuda | head -2

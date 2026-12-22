#!/bin/bash
# CPU-only test build for the Mac (no denoiser). Result: work/bake/bake_cpu
cd "$(dirname "$0")"; nice -n 20 clang++ -std=c++20 -O2 -fno-math-errno -Wall -Wno-unused-variable -Wno-unused-function -Wno-missing-braces -Wno-deprecated-declarations -Wno-unused-lambda-capture src/bake_main.cpp src/level.cpp src/bake_cpu.cpp src/bake_gpu_stub.cpp -o ../work/bake/bake_cpu

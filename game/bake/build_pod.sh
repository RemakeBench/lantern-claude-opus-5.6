#!/bin/bash
# Runs on the pod after tools/pod_setup.sh. Result: build/bake
set -e; cd "$(dirname "$0")"; mkdir -p build; B=$PWD/build; C=/usr/local/cuda; X="-std=c++20 -O2 -fno-math-errno -Isrc -Ithird_party/optix/include -I$C/include -I/root/oidn/include -DBAKE_IR=\"$B/bake.optixir\""; p=()
$C/bin/nvcc -optix-ir -std=c++20 -O3 --use_fast_math -w -D__OPTIX_DEVICE__ -Isrc -Ithird_party/optix/include src/bake_prog.cu -o $B/bake.optixir & p+=($!)
for f in bake_main level bake_gpu bake_cpu; do g++ $X -c src/$f.cpp -o $B/$f.o & p+=($!); done
for i in "${p[@]}"; do wait $i; done
g++ $B/bake_main.o $B/level.o $B/bake_gpu.o $B/bake_cpu.o -o $B/bake -L$C/lib64 -lcudart -L/root/oidn/lib -lOpenImageDenoise -Wl,-rpath,/root/oidn/lib:$C/lib64 -ldl -lpthread; echo "built $B/bake"

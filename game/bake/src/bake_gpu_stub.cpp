// Stands in for bake_gpu.cpp in the Mac test build.
#include "level.h"
#include <cstdio>
#include <cstdlib>
BakeBackend* makeGpu() { fprintf(stderr, "this build has no GPU backend; use --cpu\n"); exit(5); }

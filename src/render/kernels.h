#pragma once
#include "post.h"
#include "shared.h"
void kResolve(vec3* c, vec3* a, vec3* n, int count, float inv);
void kPost(const PostP& q, vec3* hdr, PostBuf B, uint8_t* out);
struct EarthMaps { uint64_t texA = 0, texB = 0; void* arrA = nullptr; void* arrB = nullptr; int n = 0; int region = -1; };
void kEarthGen(EarthMaps& m, const EarthP& E, int n);
void kEarthEnv(const EarthP& E, vec4* env, int w, int h);

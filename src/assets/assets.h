// Asset registry. Each asset file registers viewable assets so they can be rendered alone:
//   static void demo(Scene& sc) { int id = sc.mesh("bolt"); Pen g = sc.pen(id, M_STEEL); ...; sc.add(id, Xf{}); }
//   REGISTER_ASSET("tug/stick", demo)
#pragma once
#include "../core/kit.h"
#include "../core/mats.h"
#include "../core/scene.h"
#include "../core/ui.h"
struct AssetEntry { std::string name; std::function<void(Scene&)> build; };
std::vector<AssetEntry>& assetRegistry();
struct AssetRegistrar { AssetRegistrar(const std::string& n, std::function<void(Scene&)> f) { assetRegistry().push_back({n, f}); } };
#define ASSET_CAT2(a, b) a##b
#define ASSET_CAT(a, b) ASSET_CAT2(a, b)
#define REGISTER_ASSET(name, fn) static AssetRegistrar ASSET_CAT(assetReg_, __COUNTER__)(name, fn);

#include "models/models.h"
#include <functional>
#include <map>

namespace models {

static std::map<std::string, gfx::MeshSet> g_cache;
static std::map<std::string, bool> g_missing;

const gfx::MeshSet& cached(const std::string& key, const std::function<void(MeshBuilder&)>& build) {
    auto it = g_cache.find(key);
    if (it != g_cache.end()) return it->second;
    MeshBuilder mb;
    build(mb);
    return g_cache[key] = mb.build();
}

const gfx::MeshSet* itemModel(const std::string& name) {
    std::string key = "item:" + name;
    auto it = g_cache.find(key);
    if (it != g_cache.end()) return &it->second;
    if (g_missing.count(key)) return nullptr;
    MeshBuilder mb;
    if (!item(mb, name)) { g_missing[key] = true; return nullptr; }
    return &(g_cache[key] = mb.build());
}

const gfx::MeshSet* furnitureModel(const std::string& name) {
    std::string key = "fur:" + name;
    auto it = g_cache.find(key);
    if (it != g_cache.end()) return &it->second;
    if (g_missing.count(key)) return nullptr;
    MeshBuilder mb;
    if (!furniture(mb, name)) { g_missing[key] = true; return nullptr; }
    return &(g_cache[key] = mb.build());
}

void clearCache() {
    for (auto& [k, m] : g_cache) m.unload();
    g_cache.clear();
    g_missing.clear();
}

void PersonModel::unload() {
    body.unload(); legL.unload(); legR.unload(); armL.unload(); armR.unload();
}

}  // namespace models

// tex/cache.h — on-disk cache of generated PBR maps (internal to src/tex).
#pragma once
#include "tex/pbr.h"
#include <string>
#include <vector>

namespace tex::cache {

// Android: on by default. Desktop: DIGGER_TEX_CACHE=1. DIGGER_TEX_NOCACHE=1 disables.
bool enabled();
// File I/O — call on the main thread only (raylib's Android fopen hook is not thread-safe).
std::vector<unsigned char> readFile(const std::string& name);
bool writeFile(const std::string& name, const std::vector<unsigned char>& data);
// (De)serialisation — thread-safe.
std::vector<unsigned char> encode(const PbrImages& img, uint32_t key);
bool decode(const std::vector<unsigned char>& data, uint32_t key, int size, PbrImages& out);

}  // namespace tex::cache

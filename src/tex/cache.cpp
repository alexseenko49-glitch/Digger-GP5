// Disk cache for generated PBR maps (used on Android, where synthesis is slower).
// File = header + 3 maps, each byte-delta filtered (per channel) and DEFLATE-compressed with
// raylib's bundled sdefl/sinfl. The key is a hash of tiny probe renders of every generator,
// so any change to generator code invalidates the cache automatically.
#include "tex/cache.h"
#include "core/platform.h"
#include "raylib.h"
#include "external/sdefl.h"
#include "external/sinfl.h"
#include <cstdlib>
#include <cstring>

namespace tex::cache {

static const uint32_t kMagic = 0x58544744u;   // "DGTX"

bool enabled() {
    const char* off = getenv("DIGGER_TEX_NOCACHE");
    if (off && *off && *off != '0') return false;
#if defined(DIGGER_ANDROID)
    return true;
#else
    const char* on = getenv("DIGGER_TEX_CACHE");
    return on && *on && *on != '0';
#endif
}

static std::string fileFor(const std::string& name) { return core::savePath("texcache_" + name + ".bin"); }

std::vector<unsigned char> readFile(const std::string& name) {
    std::vector<unsigned char> v;
    std::string p = fileFor(name);
#if !defined(DIGGER_ANDROID)
    if (!FileExists(p.c_str())) return v;
#endif
    int size = 0;
    unsigned char* d = LoadFileData(p.c_str(), &size);
    if (d && size > 0) v.assign(d, d + size);
    if (d) UnloadFileData(d);
    return v;
}

bool writeFile(const std::string& name, const std::vector<unsigned char>& data) {
    if (data.empty()) return false;
    bool ok = SaveFileData(fileFor(name).c_str(), (void*)data.data(), (int)data.size());
    return ok;
}

static void put32(std::vector<unsigned char>& v, uint32_t x) {
    for (int i = 0; i < 4; i++) v.push_back((unsigned char)(x >> (i * 8)));
}
static uint32_t get32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

std::vector<unsigned char> encode(const PbrImages& img, uint32_t key) {
    std::vector<unsigned char> out;
    const int n = img.albedo.width;
    const int bytes = n * n * 4;
    put32(out, kMagic);
    put32(out, key);
    put32(out, (uint32_t)n);
    sdefl* s = (sdefl*)calloc(1, sizeof(sdefl));
    std::vector<unsigned char> filt(bytes);
    std::vector<unsigned char> comp(sdefl_bound(bytes));
    for (const Image* im : {&img.albedo, &img.normal, &img.orm}) {
        const unsigned char* src = (const unsigned char*)im->data;
        for (int i = 0; i < bytes; i++) filt[i] = (unsigned char)(src[i] - (i >= 4 ? src[i - 4] : 0));
        int len = sdeflate(s, comp.data(), filt.data(), bytes, 5);
        put32(out, (uint32_t)len);
        out.insert(out.end(), comp.begin(), comp.begin() + len);
    }
    free(s);
    return out;
}

bool decode(const std::vector<unsigned char>& data, uint32_t key, int size, PbrImages& out) {
    if (data.size() < 12 || get32(&data[0]) != kMagic || get32(&data[4]) != key || (int)get32(&data[8]) != size) return false;
    const int bytes = size * size * 4;
    size_t pos = 12;
    Image* dst[3] = {&out.albedo, &out.normal, &out.orm};
    for (int k = 0; k < 3; k++) {
        if (pos + 4 > data.size()) { out.unload(); return false; }
        uint32_t len = get32(&data[pos]);
        pos += 4;
        if (pos + len > data.size()) { out.unload(); return false; }
        unsigned char* px = (unsigned char*)RL_MALLOC(bytes);
        int got = sinflate(px, bytes, &data[pos], (int)len);
        pos += len;
        if (got != bytes) { RL_FREE(px); out.unload(); return false; }
        for (int i = 4; i < bytes; i++) px[i] = (unsigned char)(px[i] + px[i - 4]);
        *dst[k] = Image{px, size, size, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    }
    return true;
}

}  // namespace tex::cache

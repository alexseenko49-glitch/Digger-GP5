#include "core/i18n.h"
#include "core/platform.h"
#include "core/log.h"
#include "raylib.h"
#include <algorithm>
#include <unordered_map>
#include <vector>

namespace core::i18n {

static Lang g_lang = Lang::RU;
static std::unordered_map<std::string, std::string> g_dict;
static std::unordered_map<std::string, std::string> g_cache;
// keys bucketed by first byte, each bucket sorted by length desc
static std::vector<std::string> g_buckets[256];

static bool isCyrillicAt(const std::string& s, size_t i) {
    // Cyrillic in UTF-8: lead bytes 0xD0..0xD3 (U+0400..U+04FF)
    unsigned char c = (unsigned char)s[i];
    return c >= 0xD0 && c <= 0xD3;
}
// index of the lead byte of the UTF-8 character that ends right before position i
static size_t prevCharStart(const std::string& s, size_t i) {
    size_t j = i - 1;
    while (j > 0 && (((unsigned char)s[j]) & 0xC0) == 0x80) j--;
    return j;
}

static bool hasCyrillic(const std::string& s) {
    for (size_t i = 0; i < s.size(); i++) if (isCyrillicAt(s, i)) return true;
    return false;
}

static void load() {
    g_dict.clear();
    g_cache.clear();
    for (auto& b : g_buckets) b.clear();
    if (g_lang == Lang::RU) return;
    std::string path = assetPath(std::string("i18n/") + langCode() + ".tsv");
    int size = 0;
    unsigned char* data = LoadFileData(path.c_str(), &size);
    if (!data) { LOGW("i18n: cannot load %s", path.c_str()); return; }
    std::string text((const char*)data, size);
    UnloadFileData(data);
    size_t p = 0;
    auto unesc = [](std::string s) {
        size_t k;
        while ((k = s.find("\\n")) != std::string::npos) s.replace(k, 2, "\n");
        return s;
    };
    while (p < text.size()) {
        size_t e = text.find('\n', p);
        if (e == std::string::npos) e = text.size();
        std::string line = text.substr(p, e - p);
        p = e + 1;
        size_t t = line.find('\t');
        if (t == std::string::npos || t == 0) continue;
        std::string k = unesc(line.substr(0, t)), v = unesc(line.substr(t + 1));
        g_dict[k] = v;
        g_buckets[(unsigned char)k[0]].push_back(k);
    }
    for (auto& b : g_buckets)
        std::sort(b.begin(), b.end(), [](const std::string& a, const std::string& c) { return a.size() > c.size(); });
    LOGI("i18n: loaded %d entries for %s", (int)g_dict.size(), langCode());
}

void init() { load(); }
void setLang(Lang l) { if (l != g_lang) { g_lang = l; load(); } }
Lang lang() { return g_lang; }
const char* langCode() { return g_lang == Lang::UK ? "uk" : g_lang == Lang::EN ? "en" : "ru"; }

const std::string& tr(const std::string& s) {
    if (g_lang == Lang::RU || g_dict.empty() || !hasCyrillic(s)) return s;
    auto it = g_cache.find(s);
    if (it != g_cache.end()) return it->second;
    std::string out;
    out.reserve(s.size() + 16);
    size_t i = 0;
    while (i < s.size()) {
        const auto& bucket = g_buckets[(unsigned char)s[i]];
        const std::string* hit = nullptr;
        for (const auto& k : bucket) {
            if (k.size() <= s.size() - i && s.compare(i, k.size(), k) == 0) { hit = &k; break; }
        }
        if (!hit) { out += s[i]; i++; continue; }
        size_t end = i + hit->size();
        bool ok = true;
        // do not translate fragments of a larger Cyrillic word
        if (isCyrillicAt(*hit, 0) && i > 0 && isCyrillicAt(s, prevCharStart(s, i))) ok = false;
        if (ok && isCyrillicAt(*hit, prevCharStart(*hit, hit->size())) && end < s.size() && isCyrillicAt(s, end)) ok = false;
        out += ok ? g_dict[*hit] : *hit;
        i = end;
    }
    if (g_lang == Lang::EN) {
        size_t k;
        while ((k = out.find("«")) != std::string::npos) out.replace(k, 2, "“");
        while ((k = out.find("»")) != std::string::npos) out.replace(k, 2, "”");
    }
    if (g_cache.size() > 4000) g_cache.clear();
    return g_cache[s] = out;
}

}  // namespace core::i18n

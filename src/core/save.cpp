#include "core/save.h"
#include "core/log.h"
#include "raylib.h"
#include <cstdlib>
#include <cstdio>

namespace core {

void KeyValueStore::setFloat(const std::string& k, double v) {
    char b[64];
    snprintf(b, sizeof b, "%.6g", v);
    kv_[k] = b;
}

void KeyValueStore::setList(const std::string& k, const std::vector<std::string>& items) {
    // remove previous entries
    for (auto it = kv_.begin(); it != kv_.end();) {
        if (it->first.rfind(k + ".", 0) == 0) it = kv_.erase(it); else ++it;
    }
    setInt(k + ".n", (long long)items.size());
    for (size_t i = 0; i < items.size(); i++) kv_[k + "." + std::to_string(i)] = items[i];
}

std::string KeyValueStore::get(const std::string& k, const std::string& def) const {
    auto it = kv_.find(k);
    return it == kv_.end() ? def : it->second;
}
long long KeyValueStore::getInt(const std::string& k, long long def) const {
    auto it = kv_.find(k);
    return it == kv_.end() ? def : atoll(it->second.c_str());
}
double KeyValueStore::getFloat(const std::string& k, double def) const {
    auto it = kv_.find(k);
    return it == kv_.end() ? def : atof(it->second.c_str());
}
std::vector<std::string> KeyValueStore::getList(const std::string& k) const {
    std::vector<std::string> out;
    long long n = getInt(k + ".n", 0);
    for (long long i = 0; i < n; i++) out.push_back(get(k + "." + std::to_string(i)));
    return out;
}

std::string KeyValueStore::serialize() const {
    std::string out = "# Digger GP-5 save\n";
    for (auto& [k, v] : kv_) {
        out += k;
        out += '=';
        for (char c : v) {
            if (c == '\n') out += "\\n";
            else if (c == '\\') out += "\\\\";
            else out += c;
        }
        out += '\n';
    }
    return out;
}

void KeyValueStore::deserialize(const std::string& text) {
    kv_.clear();
    size_t p = 0;
    while (p < text.size()) {
        size_t e = text.find('\n', p);
        if (e == std::string::npos) e = text.size();
        std::string line = text.substr(p, e - p);
        p = e + 1;
        if (line.empty() || line[0] == '#') continue;
        size_t q = line.find('=');
        if (q == std::string::npos) continue;
        std::string v;
        for (size_t i = q + 1; i < line.size(); i++) {
            if (line[i] == '\\' && i + 1 < line.size()) {
                i++;
                v += line[i] == 'n' ? '\n' : line[i];
            } else v += line[i];
        }
        kv_[line.substr(0, q)] = v;
    }
}

bool KeyValueStore::saveTo(const std::string& path) const {
    std::string s = serialize();
    bool ok = SaveFileData(path.c_str(), (void*)s.data(), (int)s.size());
    if (!ok) LOGW("save: cannot write %s", path.c_str());
    return ok;
}

bool KeyValueStore::loadFrom(const std::string& path) {
    if (!FileExists(path.c_str())) {
#if !defined(DIGGER_ANDROID)
        return false;
#endif
    }
    int size = 0;
    unsigned char* d = LoadFileData(path.c_str(), &size);
    if (!d) return false;
    deserialize(std::string((const char*)d, size));
    UnloadFileData(d);
    return true;
}

std::vector<std::string> splitStr(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t p = 0;
    while (true) {
        size_t e = s.find(sep, p);
        out.push_back(s.substr(p, e == std::string::npos ? std::string::npos : e - p));
        if (e == std::string::npos) break;
        p = e + 1;
    }
    return out;
}
std::string joinStr(const std::vector<std::string>& v, char sep) {
    std::string o;
    for (size_t i = 0; i < v.size(); i++) { if (i) o += sep; o += v[i]; }
    return o;
}

}  // namespace core

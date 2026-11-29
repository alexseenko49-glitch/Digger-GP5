// core/save.h — tiny key/value persistence used for save games and settings.
//
// File format: UTF-8 text, one "key=value" per line; '\n' and '\\' in values are escaped.
// Lists are stored as numbered keys ("inv.0", "inv.1", ...) with a "<name>.n" count.
#pragma once
#include <map>
#include <string>
#include <vector>

namespace core {

class KeyValueStore {
public:
    void clear() { kv_.clear(); }
    bool has(const std::string& k) const { return kv_.count(k) != 0; }

    void set(const std::string& k, const std::string& v) { kv_[k] = v; }
    void setInt(const std::string& k, long long v) { kv_[k] = std::to_string(v); }
    void setFloat(const std::string& k, double v);
    void setList(const std::string& k, const std::vector<std::string>& items);

    std::string get(const std::string& k, const std::string& def = "") const;
    long long getInt(const std::string& k, long long def = 0) const;
    double getFloat(const std::string& k, double def = 0) const;
    std::vector<std::string> getList(const std::string& k) const;

    // Writes/reads a file at an absolute/platform path (see core::savePath()).
    bool saveTo(const std::string& path) const;
    bool loadFrom(const std::string& path);

    std::string serialize() const;
    void deserialize(const std::string& text);

private:
    std::map<std::string, std::string> kv_;
};

// Split/join helpers for compact list items ("name|cond").
std::vector<std::string> splitStr(const std::string& s, char sep);
std::string joinStr(const std::vector<std::string>& v, char sep);

}  // namespace core

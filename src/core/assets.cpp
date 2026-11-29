#include "core/assets.h"
#include "core/i18n.h"
#include "core/platform.h"
#include "core/log.h"
#include <map>

namespace core {

static Font g_font{}, g_bold{};
static bool g_have = false;
static std::map<std::string, Texture2D> g_tex;
static constexpr int kBaseSize = 48;

static std::vector<int> glyphSet() {
    std::vector<int> cp;
    for (int c = 32; c < 127; c++) cp.push_back(c);
    for (int c = 0xA0; c <= 0xFF; c++) cp.push_back(c);
    for (int c = 0x400; c <= 0x4FF; c++) cp.push_back(c);       // Cyrillic (ru/uk)
    for (int c = 0x2010; c <= 0x2027; c++) cp.push_back(c);     // dashes, quotes, ellipsis, bullet
    int extra[] = {0x2116, 0x2190, 0x2191, 0x2192, 0x2193, 0x2212, 0x00D7, 0x20B4, 0x2715, 0x2713, 0x25B6, 0x25CF,
                   0x2605, 0x2606, 0x221E, 0x2248, 0x2264, 0x2265, 0x00B0, 0x2030, 0x2039, 0x203A,
                   0x26A1, 0x2622, 0x26A0, 0x2665, 0x271A, 0x25C6, 0x25B2, 0x25A0, 0x2620, 0x25C9, 0x2316, 0x25A1};
    for (int e : extra) cp.push_back(e);
    return cp;
}

void assetsInit() {
    auto cps = glyphSet();
    g_font = LoadFontEx(assetPath("fonts/DejaVuSans.ttf").c_str(), kBaseSize, cps.data(), (int)cps.size());
    g_bold = LoadFontEx(assetPath("fonts/DejaVuSans-Bold.ttf").c_str(), kBaseSize, cps.data(), (int)cps.size());
    if (!IsFontValid(g_font) || g_font.texture.id == 0) { LOGW("assets: font missing, using default"); g_font = GetFontDefault(); }
    if (!IsFontValid(g_bold) || g_bold.texture.id == 0) g_bold = g_font;
    SetTextureFilter(g_font.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(g_bold.texture, TEXTURE_FILTER_BILINEAR);
    g_have = true;
}

void assetsShutdown() {
    if (!g_have) return;
    if (g_bold.texture.id != g_font.texture.id) UnloadFont(g_bold);
    if (g_font.texture.id != GetFontDefault().texture.id) UnloadFont(g_font);
    for (auto& [k, t] : g_tex) if (t.id) UnloadTexture(t);
    g_tex.clear();
    g_have = false;
}

const Font& uiFont(bool bold) { return bold ? g_bold : g_font; }

static float spacing(float size) { return size * 0.02f; }

void drawText(const std::string& s, Vector2 pos, float size, Color c, bool bold, bool translate) {
    const std::string& t = translate ? tr(s) : s;
    DrawTextEx(uiFont(bold), t.c_str(), pos, size, spacing(size), c);
}

Vector2 measureText(const std::string& s, float size, bool bold, bool translate) {
    const std::string& t = translate ? tr(s) : s;
    return MeasureTextEx(uiFont(bold), t.c_str(), size, spacing(size));
}

void drawTextCentered(const std::string& s, Rectangle r, float size, Color c, bool bold, bool translate) {
    const std::string& t = translate ? tr(s) : s;
    Vector2 m = MeasureTextEx(uiFont(bold), t.c_str(), size, spacing(size));
    float sz = size;
    if (m.x > r.width && m.x > 0) { sz = size * r.width / m.x; m = MeasureTextEx(uiFont(bold), t.c_str(), sz, spacing(sz)); }
    DrawTextEx(uiFont(bold), t.c_str(), {r.x + (r.width - m.x) / 2, r.y + (r.height - m.y) / 2}, sz, spacing(sz), c);
}

std::vector<std::string> wrapText(const std::string& s, float size, float maxWidth, bool bold, bool translate) {
    const std::string t = translate ? tr(s) : s;
    std::vector<std::string> lines;
    std::string cur, word;
    auto width = [&](const std::string& x) { return MeasureTextEx(uiFont(bold), x.c_str(), size, spacing(size)).x; };
    auto flushWord = [&]() {
        if (word.empty()) return;
        std::string cand = cur.empty() ? word : cur + " " + word;
        if (!cur.empty() && width(cand) > maxWidth) { lines.push_back(cur); cur = word; }
        else cur = cand;
        word.clear();
    };
    for (char ch : t) {
        if (ch == ' ') flushWord();
        else if (ch == '\n') { flushWord(); lines.push_back(cur); cur.clear(); }
        else word += ch;
    }
    flushWord();
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

float drawTextWrapped(const std::string& s, Vector2 pos, float size, float maxWidth, Color c, bool bold, float lineGap) {
    auto lines = wrapText(s, size, maxWidth, bold, true);
    float y = pos.y;
    for (auto& l : lines) {
        DrawTextEx(uiFont(bold), l.c_str(), {pos.x, y}, size, spacing(size), c);
        y += size * lineGap;
    }
    return y - pos.y;
}

const Texture2D* imageTexture(const std::string& rel) {
    auto it = g_tex.find(rel);
    if (it != g_tex.end()) return it->second.id ? &it->second : nullptr;
    Texture2D t{};
    Image img = LoadImage(assetPath(rel).c_str());
    if (img.data) {
        t = LoadTextureFromImage(img);
        GenTextureMipmaps(&t);
        SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
        UnloadImage(img);
    }
    g_tex[rel] = t;
    return t.id ? &g_tex[rel] : nullptr;
}

}  // namespace core

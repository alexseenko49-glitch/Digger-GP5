// Text signs, crate labels, machinery panels (rendered with the Cyrillic UI font).
#include "tex/texgen.h"
#include "tex/tex_common.h"
#include "tex/pbr.h"
#include "core/assets.h"
#include "core/i18n.h"
#include "core/platform.h"
#include <map>
#include <string>

namespace tex {
using namespace detail;

static std::map<std::string, gfx::MatId> g_signCache;

static void drawTextFit(Image& img, const std::string& text, Rectangle box, float size, Color fg, bool bold) {
    const Font& f = core::uiFont(bold);
    const std::string& t = core::tr(text);
    Vector2 m = MeasureTextEx(f, t.c_str(), size, size * 0.02f);
    if (m.x > box.width) { size *= box.width / m.x; m = MeasureTextEx(f, t.c_str(), size, size * 0.02f); }
    ImageDrawTextEx(&img, f, t.c_str(), {box.x + (box.width - m.x) / 2, box.y + (box.height - m.y) / 2}, size, size * 0.02f, fg);
}

Image signImage(const std::string& text, Color bg, Color fg, int w, int h, bool border) {
    Rng r((uint32_t)text.size() * 7919u + w);
    Image img = GenImageColor(w, h, bg);
    // dirt like the original tex(): faint brown/grey blotches
    for (int i = 0; i < 60; i++)
        rect(img, (int)(r.f() * w), (int)(r.f() * h), (int)(w * 0.3f), (int)(h * 0.15f), (i % 2) ? Color{122, 74, 32, 255} : Color{85, 85, 85, 255}, 0.08f);
    if (border) {
        int b = std::max(2, h / 12);
        ImageDrawRectangle(&img, 0, 0, w, b, BLACK);
        ImageDrawRectangle(&img, 0, h - b, w, b, BLACK);
        ImageDrawRectangle(&img, 0, 0, b, h, BLACK);
        ImageDrawRectangle(&img, w - b, 0, b, h, BLACK);
    }
    drawTextFit(img, text, {w * 0.05f, 0, w * 0.9f, (float)h}, h * 0.5f, fg, true);
    return img;
}

gfx::MatId signMaterial(const std::string& text, Color bg, Color fg, int w, int h, bool emissive, bool border) {
    char key[256];
    snprintf(key, sizeof key, "%s|%02x%02x%02x|%02x%02x%02x|%d|%d|%d|%d", text.c_str(), bg.r, bg.g, bg.b, fg.r, fg.g, fg.b, w, h, emissive, border);
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    gfx::MaterialDesc d;
    d.albedo = upload(signImage(text, bg, fg, w, h, border), false);
    d.emissive = emissive ? 0.7f : 0.0f;
    d.uvScale = 1;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

void clearSignCache() { g_signCache.clear(); }

gfx::MatId crateLabelMaterial(const std::string& title, uint32_t seed) {
    std::string key = "crate|" + title + "|" + std::to_string(seed % 8);
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    Rng r(seed);
    Surface sf(256);
    genCrateWood(sf, seed);
    PbrImages pi = bake(sf, BakeOpts{});
    Image img = ImageCopy(pi.albedo);
    pi.unload();
    ImageResize(&img, 512, 256);
    // yellow hazard chevrons top/bottom
    for (int i = 0; i < 512; i += 32) {
        ImageDrawTriangle(&img, {(float)i, 0}, {(float)i - 10, 14}, {(float)i + 16, 0}, Color{200, 160, 40, 255});
        ImageDrawTriangle(&img, {(float)i + 16, 256}, {(float)i - 10, 242}, {(float)i, 256}, Color{200, 160, 40, 255});
    }
    ImageDrawRectangleLines(&img, {60, 60, 392, 130}, 4, Color{232, 226, 192, 255});
    drawTextFit(img, title, {70, 70, 372, 70}, 54, Color{232, 226, 192, 255}, true);
    char serial[96];
    snprintf(serial, sizeof serial, "%s · №%d", core::tr("ГРАЖДАНСКАЯ ОБОРОНА").c_str(), 1000 + (int)(r.f() * 8999));
    drawTextFit(img, serial, {70, 140, 372, 40}, 22, Color{232, 226, 192, 255}, true);
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    d.specular = 0.04f;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

static void gauge(Image& img, int cx, int cy, int rad, const char* label, float v) {
    ImageDrawCircle(&img, cx, cy, rad + 6, Color{26, 26, 26, 255});
    ImageDrawCircle(&img, cx, cy, rad, Color{234, 230, 212, 255});
    for (int i = 0; i <= 10; i++) {
        float a = PI * (0.75f + 1.5f * i / 10);
        ImageDrawLineEx(&img, {cx + cosf(a) * rad * 0.78f, cy + sinf(a) * rad * 0.78f}, {cx + cosf(a) * rad * 0.95f, cy + sinf(a) * rad * 0.95f}, 2, Color{34, 34, 34, 255});
    }
    float a = PI * (0.75f + 1.5f * v);
    ImageDrawLineEx(&img, {(float)cx, (float)cy}, {cx + cosf(a) * rad * 0.8f, cy + sinf(a) * rad * 0.8f}, 3, Color{192, 24, 24, 255});
    ImageDrawCircle(&img, cx, cy, 4, Color{34, 34, 34, 255});
    drawTextFit(img, label, {(float)cx - rad, cy + rad * 0.35f, rad * 2.0f, rad * 0.5f}, rad * 0.3f, Color{34, 34, 34, 255}, true);
}

static void weather(Image& img, uint32_t seed) {
    Rng r(seed);
    int w = img.width, h = img.height;
    for (int y = (int)(h * 0.7f); y < h; y++)
        for (int x = 0; x < w; x++) blend(img, x, y, Color{110, 55, 20, 255}, 0.5f * (y - h * 0.7f) / (h * 0.3f));
    for (int i = 0; i < 14; i++) {
        int x = (int)(r.f() * w), y0 = (int)(r.f() * h * 0.4f), l = 20 + (int)(r.f() * h * 0.5f);
        for (int y = 0; y < l; y++) blend(img, x, y0 + y, Color{20, 12, 6, 255}, 0.35f * (1 - (float)y / l));
    }
    speckle(img, w * h / 20, r, 0.06f, false);
}

gfx::MatId fvuPanelMaterial() {
    auto it = g_signCache.find("#fvu");
    if (it != g_signCache.end()) return it->second;
    Image img = GenImageColor(768, 576, Color{77, 95, 69, 255});
    ImageDrawRectangleLines(&img, {6, 6, 756, 564}, 4, Color{0, 0, 0, 140});
    ImageDrawLineEx(&img, {210, 6}, {210, 430}, 4, Color{0, 0, 0, 140});
    ImageDrawLineEx(&img, {6, 430}, {762, 430}, 4, Color{0, 0, 0, 140});
    ImageDrawLineEx(&img, {540, 6}, {540, 430}, 4, Color{0, 0, 0, 140});
    for (int i = 0; i < 19; i++) ImageDrawRectangle(&img, 28, 34 + i * 20, 160, 9, Color{16, 22, 15, 255});
    gauge(img, 290, 86, 36, "ДАВЛ.", 0.55f);
    gauge(img, 384, 86, 36, "РАСХОД", 0.7f);
    gauge(img, 478, 86, 36, "РАЗРЯЖ.", 0.35f);
    ImageDrawCircle(&img, 384, 224, 74, Color{37, 42, 36, 255});
    ImageDrawCircleLines(&img, 384, 224, 74, Color{119, 119, 119, 255});
    ImageDrawCircle(&img, 650, 170, 72, Color{58, 74, 52, 255});
    ImageDrawRectangle(&img, 612, 162, 76, 16, Color{17, 17, 17, 255});
    const char* lb[3] = {"ВОЗДУХ", "ФИЛЬТР", "РЕЗЕРВ"};
    Color lc[3] = {{42, 154, 58, 255}, {216, 176, 32, 255}, {138, 26, 26, 255}};
    for (int i = 0; i < 3; i++) {
        int y = 290 + i * 46;
        drawTextFit(img, lb[i], {540, (float)y - 12, 130, 28}, 20, Color{216, 210, 176, 255}, true);
        ImageDrawCircle(&img, 700, y, 10, lc[i]);
    }
    drawTextFit(img, "ФВУ-100/50", {220, 460, 520, 90}, 70, Color{232, 226, 192, 255}, true);
    ImageDrawRectangle(&img, 30, 450, 150, 80, Color{184, 184, 176, 255});
    const char* pl[4] = {"ФИЛЬТРОВЕНТИЛЯЦИОННАЯ", "УСТАНОВКА · 100 М³/Ч", "№ 2218 · 1981 г.", "ГО СССР"};
    for (int i = 0; i < 4; i++) drawTextFit(img, pl[i], {34, 455.0f + i * 17, 142, 16}, 12, Color{34, 34, 34, 255}, false);
    for (int i = 0; i < 768; i += 40)
        ImageDrawTriangle(&img, {(float)i, 556}, {(float)i - 10, 576}, {(float)i + 30, 556}, ((i / 40) % 2) ? Color{216, 176, 32, 255} : Color{17, 17, 17, 255});
    weather(img, 77);
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    d.specular = 0.15f;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache["#fvu"] = id;
    return id;
}

gfx::MatId generatorPanelMaterial() {
    auto it = g_signCache.find("#gen");
    if (it != g_signCache.end()) return it->second;
    Image img = GenImageColor(512, 320, Color{63, 90, 60, 255});
    ImageDrawRectangleLines(&img, {5, 5, 502, 310}, 4, Color{0, 0, 0, 140});
    ImageDrawLineEx(&img, {250, 5}, {250, 315}, 4, Color{0, 0, 0, 140});
    for (int i = 0; i < 11; i++) ImageDrawRectangle(&img, 28, 34 + i * 22, 196, 10, Color{20, 28, 22, 255});
    drawTextFit(img, "ДГ-16", {262, 50, 240, 60}, 46, Color{232, 226, 192, 255}, true);
    drawTextFit(img, "16 кВт · 230/400 В · 50 Гц", {262, 105, 240, 24}, 17, Color{232, 226, 192, 255}, true);
    ImageDrawRectangle(&img, 312, 140, 140, 74, Color{184, 184, 176, 255});
    const char* pl[4] = {"ДИЗЕЛЬ-ГЕНЕРАТОР", "№ 0471-83 · 1983 г.", "МАССА 410 КГ", "СДЕЛАНО В СССР"};
    for (int i = 0; i < 4; i++) drawTextFit(img, pl[i], {316, 146.0f + i * 15, 132, 14}, 11, Color{34, 34, 34, 255}, false);
    ImageDrawTriangle(&img, {330, 236}, {290, 300}, {370, 300}, Color{240, 192, 32, 255});
    gauge(img, 120, 280, 26, "V", 0.62f);
    weather(img, 91);
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    d.specular = 0.15f;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache["#gen"] = id;
    return id;
}

gfx::MatId blackboardMaterial(uint32_t seed) {
    std::string key = "#board" + std::to_string(seed % 4);
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    Rng r(seed);
    Image img = GenImageColor(512, 192, Color{31, 58, 44, 255});
    for (int i = 0; i < 40; i++) ImageDrawRectangle(&img, (int)(r.f() * 512), (int)(r.f() * 192), 60, 3, Color{255, 255, 255, 15});
    std::string t = core::tr("Гражданская оборона. Урок №") + std::to_string(3 + (int)(r.f() * 9));
    ImageDrawTextEx(&img, core::uiFont(false), t.c_str(), {24, 20}, 26, 0.5f, Color{230, 230, 220, 255});
    const char* lines[4] = {"Сигнал «Внимание всем!»:", "1. Надеть противогаз", "2. Закрыть окна и двери", "3. Спуститься в убежище"};
    for (int i = 0; i < 4; i++)
        ImageDrawTextEx(&img, core::uiFont(false), core::tr(lines[i]).c_str(), {28, 66.0f + i * 28}, 19, 0.4f, Color{230, 230, 220, 255});
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    d.specular = 0.02f;
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

gfx::MatId imageMaterial(const std::string& rel) {
    std::string key = "#img" + rel;
    auto it = g_signCache.find(key);
    if (it != g_signCache.end()) return it->second;
    Image img = LoadImage(core::assetPath(rel).c_str());
    if (!img.data) img = GenImageColor(4, 4, GRAY);
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    gfx::MaterialDesc d;
    d.albedo = upload(img, false);
    gfx::MatId id = gfx::addMaterial(d);
    g_signCache[key] = id;
    return id;
}

}  // namespace tex

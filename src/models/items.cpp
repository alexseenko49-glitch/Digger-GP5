// Inventory items: gas masks (port of mask3), food, tools, filters, materials.
#include "models/models.h"
#include <cmath>
#include <map>

namespace models {
using gfx::Mat;

struct MaskColors { unsigned rubber, can, metal; };
static const std::map<std::string, MaskColors> kMaskColors = {
    {"ГП-5", {0xb06a10, 0x336600, 0x888888}},  {"ПДФ-6", {0x3a2408, 0x9a6b20, 0xdddddd}},
    {"ГП-7", {0xb87a10, 0x2a2a2a, 0x555555}},  {"ДП-6М", {0x2a2a2a, 0x1d3a14, 0x999999}},
    {"РПГ-67", {0xd8d4c8, 0x6a6a60, 0xcccccc}}, {"ГП-9", {0x2e2e2e, 0x3a4a2a, 0xbbbbbb}},
    {"ПМК-3", {0x4a4a40, 0x2a3a22, 0x999999}},
};

static void filterCan(MeshBuilder& mb, Color can, Color metal) {
    const Color K = hex(0x161616);
    mb.mat(Mat::PaintedMetal);
    mb.cylinder({0, 0, 0}, 0.085f, 0.085f, 0.17f, can, 16);
    mb.mat(Mat::Plain);
    mb.cylinder({0, 0.09f, 0}, 0.092f, 0.092f, 0.02f, metal, 16);
    mb.cylinder({0, -0.09f, 0}, 0.092f, 0.092f, 0.02f, metal, 16);
    for (float q : {-0.04f, 0.0f, 0.04f}) mb.cylinder({0, q, 0}, 0.0865f, 0.0865f, 0.008f, K, 16, false);
    mb.cylinder({0, 0.125f, 0}, 0.035f, 0.035f, 0.05f, metal, 10);
}

void gasMask(MeshBuilder& mb, const std::string& n) {
    auto it = kMaskColors.find(n);
    MaskColors mc = it != kMaskColors.end() ? it->second : MaskColors{0xb06a10, 0x336600, 0x888888};
    Color c = hex(mc.rubber), f = hex(mc.can), g = hex(mc.metal), K = hex(0x161616);
    int V = n == "ГП-7" ? 1 : n == "ПДФ-6" ? 2 : n == "ДП-6М" ? 3 : n == "ГП-9" ? 4 : n == "ПМК-3" ? 5 : n == "РПГ-67" ? 6 : 0;
    float ex = V == 1 ? 1.3f : 1.0f;
    mb.mat(Mat::Plain);
    if (V == 6) {   // respirator RPG-67
        mb.push(); mb.translate(0, 0, 0.05f); mb.scale(1.15f, 0.85f, 0.75f);
        mb.sphere({0, 0, 0}, 0.14f, c, 8, 12);
        mb.pop();
        for (float s : {-1.0f, 1.0f}) {
            mb.push(); mb.translate(s * 0.12f, -0.02f, 0.15f); mb.rotateX(1.5708f);
            mb.cylinder({0, 0, 0}, 0.06f, 0.06f, 0.05f, g, 14);
            mb.cylinder({0, 0.03f, 0}, 0.045f, 0.045f, 0.03f, f, 12);
            mb.pop();
        }
        return;
    }
    // head shell
    mb.push(); mb.scale(1, 1.12f, 0.8f); mb.sphere({0, 0, 0}, 0.2f, c, 10, 16); mb.pop();
    mb.push(); mb.translate(0, -0.13f, 0.07f); mb.scale(1, 0.8f, 0.95f); mb.sphere({0, 0, 0}, 0.112f, c, 8, 12); mb.pop();
    mb.push(); mb.translate(0, 0.02f, 0.158f); mb.scale(1.4f, 0.8f, 0.7f); mb.sphere({0, 0, 0}, 0.05f, c, 6, 8); mb.pop();
    // eyepieces
    for (float s : {-1.0f, 1.0f}) {
        float x = s * 0.085f * (V == 1 ? 1.05f : 1.0f);
        mb.push(); mb.translate(x, 0.05f, 0.15f); mb.scale(ex, 1, 1);
        mb.torus({0, 0, 0}, 0.06f, 0.013f, c, 6, 14);
        mb.mat(Mat::PaintedMetal);
        mb.torus({0, 0, 0.012f}, 0.056f, 0.01f, g, 6, 14);
        mb.mat(Mat::Glass);
        mb.push(); mb.scale(1, 1, 0.32f); mb.sphere({0, 0, 0}, 0.056f, hex(0x24444a, 170), 6, 10); mb.pop();
        mb.mat(Mat::Plain);
        mb.pop();
    }
    if (V != 2) {   // valve box
        mb.mat(Mat::PaintedMetal);
        mb.push(); mb.translate(0, -0.105f, 0.168f); mb.rotateX(1.5708f);
        mb.cylinder({0, 0, 0}, 0.05f, 0.05f, 0.04f, g, 14);
        mb.pop();
        mb.mat(Mat::Plain);
    }
    if (V == 0 || V == 5) {   // corrugated hose to a hanging canister
        float mi = V == 5 ? -1.0f : 1.0f;
        std::vector<Vector3> pts = {{0, -0.2f, 0.13f}, {0.04f * mi, -0.27f, 0.16f}, {0.02f * mi, -0.32f, 0.13f}, {-0.025f * mi, -0.35f, 0.1f}};
        mb.tube(pts, 0.02f, K, 8);
        for (auto& p : pts) mb.sphere(p, 0.027f, K, 4, 6);
        mb.push(); mb.translate(-0.13f * mi, -0.42f, 0.1f); mb.rotateZ(-mi);
        filterCan(mb, f, g);
        mb.pop();
    } else if (V == 1 || V == 4) {   // side-mounted canister
        float s = V == 1 ? -1.0f : 1.0f;
        mb.push(); mb.translate(0.29f * s, -0.1f, 0.07f); mb.rotateZ(-s * 1.5708f);
        filterCan(mb, f, g);
        mb.pop();
    } else {   // front canister (ПДФ-6, ДП-6М)
        mb.push(); mb.translate(0, -0.2f, 0.27f); mb.rotateX(-1.5708f);
        filterCan(mb, f, g);
        mb.pop();
    }
}

static void bottle(MeshBuilder& mb, Color c, Color label, Color cap, unsigned char alpha) {
    mb.mat(Mat::Glass);
    mb.cylinder({0, 0.14f, 0}, 0.07f, 0.07f, 0.28f, Color{c.r, c.g, c.b, alpha}, 14);
    mb.cylinder({0, 0.315f, 0}, 0.03f, 0.07f, 0.07f, Color{c.r, c.g, c.b, alpha}, 14);
    mb.mat(Mat::Plain);
    mb.cylinder({0, 0.375f, 0}, 0.033f, 0.033f, 0.045f, cap, 10);
    mb.cylinder({0, 0.13f, 0}, 0.073f, 0.073f, 0.12f, label, 14, false);
}

bool item(MeshBuilder& mb, const std::string& n) {
    const float PIh = 1.5708f;
    if (kMaskColors.count(n)) {
        mb.push(); mb.translate(0, 0.45f, 0);
        gasMask(mb, n);
        mb.pop();
        return true;
    }
    mb.mat(Mat::Plain);
    if (n == "Хлеб") {
        mb.push(); mb.translate(0, 0.13f, 0); mb.scale(0.34f, 0.16f, 0.18f); mb.sphere({0, 0, 0}, 1, hex(0xc98a3c), 8, 12); mb.pop();
        for (int i = -1; i < 2; i++) { mb.push(); mb.translate(i * 0.12f, 0.285f, 0); mb.rotateY(0.5f); mb.box({0, 0, 0}, {0.05f, 0.012f, 0.2f}, hex(0xe8bd78)); mb.pop(); }
    } else if (n == "Колбаса") {
        mb.push(); mb.translate(0, 0.07f, 0); mb.rotateZ(PIh);
        mb.cylinder({0, 0, 0}, 0.065f, 0.065f, 0.5f, hex(0xa8352f), 14);
        for (float q : {-0.25f, 0.25f}) mb.cylinder({0, q, 0}, 0.05f, 0.05f, 0.015f, hex(0xeee0c8), 12);
        mb.pop();
    } else if (n == "Консервы") {
        mb.mat(Mat::PaintedMetal);
        mb.cylinder({0, 0.1f, 0}, 0.12f, 0.12f, 0.2f, hex(0xb9bec2), 16);
        mb.mat(Mat::Plain);
        mb.cylinder({0, 0.1f, 0}, 0.123f, 0.123f, 0.11f, hex(0xc83a2a), 16, false);
        mb.cylinder({0, 0.21f, 0}, 0.05f, 0.05f, 0.012f, hex(0xe8c030), 10);
    } else if (n == "Шоколад") {
        mb.box({0, 0.025f, 0}, {0.17f, 0.045f, 0.32f}, hex(0xb8281c));
        mb.box({0, 0.026f, 0}, {0.172f, 0.047f, 0.06f}, hex(0xe5b53a));
    } else if (n == "Вода") bottle(mb, hex(0xbfe4ff), hex(0x2a7fd0), hex(0xffffff), 170);
    else if (n == "Лимонад") bottle(mb, hex(0xe3ea4a), hex(0x2a9a3a), hex(0xd42a2a), 205);
    else if (n == "Молоко") {
        mb.box({0, 0.12f, 0}, {0.16f, 0.24f, 0.16f}, hex(0xf6f6f6));
        mb.box({0, 0.065f, 0}, {0.162f, 0.09f, 0.162f}, hex(0x2a6ac0));
        for (float q : {-1.0f, 1.0f}) { mb.push(); mb.translate(q * 0.04f, 0.26f, 0); mb.rotateZ(-q * 0.75f); mb.box({0, 0, 0}, {0.1f, 0.012f, 0.16f}, hex(0xf6f6f6)); mb.pop(); }
    } else if (n == "Чипсы") {
        mb.box({0, 0.19f, 0}, {0.26f, 0.36f, 0.06f}, hex(0xd33a2a));
        mb.box({0, 0.375f, 0}, {0.27f, 0.03f, 0.075f}, hex(0xa82a1c));
        mb.box({0, 0.2f, 0.034f}, {0.17f, 0.17f, 0.01f}, hex(0xffd23a));
    } else if (n == "Гаечный ключ") {
        mb.mat(Mat::PaintedMetal);
        mb.box({0, 0.012f, 0}, {0.035f, 0.016f, 0.3f}, hex(0xc8ccd0));
        for (float z : {-0.17f, 0.17f}) {
            mb.box({0, 0.012f, z}, {0.09f, 0.016f, 0.06f}, hex(0xc8ccd0));
            mb.box({0, 0.013f, z + (z > 0 ? 0.02f : -0.02f)}, {0.034f, 0.018f, 0.04f}, hex(0x222222));
        }
    } else if (n == "Фонарик") {
        mb.push(); mb.translate(0, 0.056f, 0); mb.rotateX(PIh);
        mb.mat(Mat::PaintedMetal);
        mb.cylinder({0, 0.04f, 0}, 0.03f, 0.03f, 0.14f, hex(0xe0a820), 14);
        mb.cylinder({0, -0.065f, 0}, 0.052f, 0.032f, 0.07f, hex(0x2a2a2e), 16);
        mb.mat(Mat::Emissive);
        mb.cylinder({0, -0.102f, 0}, 0.046f, 0.046f, 0.006f, hex(0xfff2b8), 16);
        mb.pop();
    } else if (n == "Фильтр") {
        mb.mat(Mat::PaintedMetal);
        mb.cylinder({0, 0.085f, 0}, 0.085f, 0.085f, 0.17f, hex(0x3d5a3a), 18);
        mb.mat(Mat::Plain);
        mb.cylinder({0, 0.01f, 0}, 0.088f, 0.088f, 0.02f, hex(0x1a1a1a), 18);
        mb.cylinder({0, 0.185f, 0}, 0.074f, 0.074f, 0.03f, hex(0x1a1a1a), 18);
        mb.cylinder({0, 0.22f, 0}, 0.03f, 0.03f, 0.04f, hex(0xb0b4b8), 10);
    } else if (n == "Аптечка") {
        mb.box({0, 0.1f, 0}, {0.32f, 0.2f, 0.14f}, hex(0xf2f2f2));
        mb.box({0, 0.1f, 0.072f}, {0.15f, 0.05f, 0.012f}, hex(0xcc2222));
        mb.box({0, 0.1f, 0.072f}, {0.05f, 0.14f, 0.012f}, hex(0xcc2222));
        mb.box({0, 0.21f, 0}, {0.12f, 0.02f, 0.03f}, hex(0x444444));
    } else if (n == "Молоток") {
        mb.push(); mb.translate(0, 0.03f, 0); mb.rotateZ(PIh);
        mb.mat(Mat::Wood);
        mb.cylinder({0, 0, 0}, 0.018f, 0.018f, 0.32f, hex(0x8a5a2a), 8);
        mb.pop();
        mb.mat(Mat::PaintedMetal);
        mb.box({0.15f, 0.05f, 0}, {0.07f, 0.1f, 0.07f}, hex(0x8a8a8e));
    } else if (n == "Лом") {
        mb.push(); mb.translate(0, 0.03f, 0); mb.rotateZ(PIh);
        mb.mat(Mat::RustMetal);
        mb.cylinder({0, 0, 0}, 0.02f, 0.02f, 0.7f, hex(0x5c5c60), 8);
        mb.mat(Mat::Plain);
        mb.cylinder({0, 0.28f, 0}, 0.022f, 0.022f, 0.14f, hex(0xb02a1a), 8);
        mb.pop();
    } else if (n == "Компас ГО") {
        mb.cylinder({0, 0.02f, 0}, 0.12f, 0.12f, 0.04f, hex(0x4a5a3a), 18);
        mb.cylinder({0, 0.045f, 0}, 0.1f, 0.1f, 0.02f, hex(0xeeeadb), 18);
        mb.box({0, 0.06f, 0}, {0.02f, 0.012f, 0.15f}, hex(0xcc2222));
    } else if (n == "Химсвет") {
        mb.mat(Mat::Emissive);
        mb.push(); mb.translate(0, 0.03f, 0); mb.rotateZ(PIh);
        mb.cylinder({0, 0, 0}, 0.025f, 0.025f, 0.22f, hex(0x66ff66), 10);
        mb.pop();
    } else if (n == "Налобник") {
        mb.push(); mb.translate(0, 0.02f, 0); mb.rotateX(PIh);
        mb.torus({0, 0, 0}, 0.1f, 0.014f, hex(0x222222), 6, 18);
        mb.pop();
        mb.mat(Mat::Emissive);
        mb.push(); mb.translate(0, 0.03f, 0.1f); mb.rotateX(PIh);
        mb.cylinder({0, 0, 0}, 0.04f, 0.04f, 0.05f, hex(0xffe070), 12);
        mb.pop();
    } else if (n == "Счётчик радиации") {
        mb.box({0, 0.02f, 0}, {0.12f, 0.04f, 0.2f}, hex(0x555555));
        mb.mat(Mat::Emissive);
        mb.box({0, 0.042f, -0.03f}, {0.09f, 0.005f, 0.06f}, hex(0x80ff80));
    } else if (n == "Металл") {
        mb.mat(Mat::RustMetal);
        mb.box({0, 0.03f, 0}, {0.35f, 0.04f, 0.2f}, hex(0xa0a0a0));
        mb.push(); mb.translate(0.05f, 0.08f, 0); mb.rotateZ(PIh); mb.cylinder({0, 0, 0}, 0.015f, 0.015f, 0.4f, hex(0x8a6a50), 6); mb.pop();
    } else if (n == "Резина") {
        mb.push(); mb.translate(0, 0.04f, 0); mb.rotateX(PIh); mb.torus({0, 0, 0}, 0.1f, 0.035f, hex(0x222222), 8, 16); mb.pop();
    } else if (n == "Ткань") {
        mb.mat(Mat::Fabric);
        mb.box({0, 0.04f, 0}, {0.3f, 0.08f, 0.25f}, hex(0x6a7a5a));
        mb.box({0.02f, 0.1f, 0.02f}, {0.26f, 0.04f, 0.2f}, hex(0x7a8a6a));
    } else if (n == "Стекло") {
        mb.mat(Mat::Glass);
        for (float s : {-1.0f, 1.0f}) { mb.push(); mb.translate(s * 0.07f, 0.06f, 0); mb.rotateX(PIh); mb.cylinder({0, 0, 0}, 0.06f, 0.06f, 0.012f, hex(0xbfe0e8, 160), 16); mb.pop(); }
    } else if (n == "Активированный уголь") {
        mb.box({0, 0.1f, 0}, {0.2f, 0.2f, 0.14f}, hex(0x2a2a2a));
        mb.box({0, 0.12f, 0.071f}, {0.14f, 0.06f, 0.005f}, hex(0xd0d0c0));
    } else if (n == "Химреагент") {
        mb.mat(Mat::Glass);
        mb.cylinder({0, 0.08f, 0}, 0.05f, 0.05f, 0.16f, hex(0x9a60c0, 190), 12);
        mb.mat(Mat::Plain);
        mb.cylinder({0, 0.18f, 0}, 0.025f, 0.025f, 0.04f, hex(0x333333), 8);
    } else if (n == "Пластик") {
        mb.box({0, 0.08f, 0}, {0.12f, 0.16f, 0.12f}, hex(0xd8d8e8));
        mb.cylinder({0, 0.18f, 0}, 0.03f, 0.03f, 0.04f, hex(0x3a6aaa), 10);
    } else if (n == "Телефон") {
        mb.box({0, 0.008f, 0}, {0.08f, 0.016f, 0.16f}, hex(0x1a1a1a));
        mb.mat(Mat::Emissive);
        mb.box({0, 0.017f, 0}, {0.07f, 0.002f, 0.14f}, hex(0x2a4a8a));
    } else {
        return false;
    }
    return true;
}

}  // namespace models

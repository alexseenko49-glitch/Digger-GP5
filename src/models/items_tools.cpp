// Detailed hand-held tools (first-person close-ups) and the gameplay's extra items/artifacts.
// Orientation conventions match items.cpp (see game/render.cpp drawHand):
//   wrench: flat, length along Z; flashlight: axis Z, lens at -Z; crowbar/hammer: along X,
//   working end at +X; base at y = 0, within ~0.5 m.
#include "models/models.h"
#include <algorithm>
#include "models/detail.h"
#include "tex/texgen.h"
#include <cmath>

namespace models {
using gfx::Mat;
using namespace detail;

namespace {

// C-shaped open jaw polygon (XY), centre (0,0), opening towards +Y
std::vector<Vector2> openJaw(float R, float a, float depth) {
    std::vector<Vector2> p;
    float yR = sqrtf(R * R - a * a);
    float a0 = atan2f(yR, -a), a1 = atan2f(yR, a) + 2 * kPi;
    const int N = 14;
    for (int i = 0; i <= N; i++) {
        float t = a0 + (a1 - a0) * i / N;
        p.push_back({cosf(t) * R, sinf(t) * R});
    }
    p.push_back({a, -depth + a});
    p.push_back({a * 0.5f, -depth});
    p.push_back({-a * 0.5f, -depth});
    p.push_back({-a, -depth + a});
    return p;
}

}  // namespace

void wrenchModel(MeshBuilder& mb) {
    Color steel = hex(0xc8ccd0);
    mb.mat(xmat(XMat::Chrome));
    mb.push();
    mb.translate(0, 0.004f, 0);
    mb.rotateX(-kPi / 2);   // profile XY -> world XZ (local +Y = world -Z), extrusion -> world Y
    // handle (slightly tapered, rounded)
    std::vector<Vector2> handle = {{-0.014f, -0.13f}, {0.014f, -0.13f}, {0.018f, 0.12f}, {-0.018f, 0.12f}};
    mb.extrude(handle, 0.0f, 0.012f, steel, 0.003f, 30);
    // open jaw at local +Y (world -Z), angled 15°
    mb.push(); mb.translate(0, 0.16f, 0); mb.rotateZ(0.26f);
    mb.extrude(openJaw(0.034f, 0.0125f, 0.016f), -0.001f, 0.013f, steel, 0.003f, 40);
    mb.pop();
    // ring end at local -Y (world +Z): washer with a 12-point hole
    mb.push(); mb.translate(0, -0.155f, 0.0065f); mb.rotateX(kPi / 2);
    mb.lathe({{0.017f, -0.0075f}, {0.03f, -0.0075f}, {0.032f, 0.0f}, {0.03f, 0.0075f}, {0.017f, 0.0075f}, {0.016f, 0.0f}, {0.017f, -0.0075f}}, steel, 12, 40);
    mb.pop();
    mb.pop();
    // stamped size marking
    mb.mat(Mat::Plain);
    mb.box({0, 0.0165f, 0.02f}, {0.012f, 0.002f, 0.04f}, hex(0x6a6e72));
}

void flashlightModel(MeshBuilder& mb) {
    Color body = hex(0xe0a820), dark = hex(0x2a2a2e);
    mb.push(); mb.translate(0, 0.056f, 0);
    // profile y runs from the head (-Z) to the tail (+Z)
    mb.mat(Mat::PaintedMetal);
    std::vector<Vector2> p = {{0.0f, -0.104f}, {0.05f, -0.104f}, {0.052f, -0.098f}, {0.052f, -0.07f}, {0.034f, -0.035f}, {0.031f, -0.03f}};
    for (int i = 0; i < 6; i++) {   // knurled grip rings
        float y = -0.025f + i * 0.018f;
        p.push_back({0.031f, y});
        p.push_back({0.0285f, y + 0.008f});
        p.push_back({0.031f, y + 0.012f});
    }
    p.push_back({0.031f, 0.095f});
    p.push_back({0.033f, 0.1f});
    p.push_back({0.033f, 0.115f});
    p.push_back({0.026f, 0.122f});
    p.push_back({0.0f, 0.124f});
    // colour: head dark, body yellow
    std::vector<Vector2> head(p.begin(), p.begin() + 6);
    std::vector<Vector2> rest(p.begin() + 5, p.end());
    latheZ(mb, {0, 0, 0}, head, dark, 18, 40);
    latheZ(mb, {0, 0, 0}, rest, body, 16, 40);
    // bezel + lens + reflector
    mb.mat(xmat(XMat::Chrome));
    mb.push(); mb.translate(0, 0, -0.104f);
    mb.torus({0, 0, 0}, 0.048f, 0.004f, hex(0xd0d0d0), 4, 18);
    mb.pop();
    mb.mat(Mat::Emissive);
    latheZ(mb, {0, 0, 0}, {{0.0f, -0.1045f}, {0.046f, -0.1045f}}, hex(0xfff2b8), 18, 40);
    // switch + lanyard ring
    mb.mat(xmat(XMat::Rubber));
    mb.bevelBox({0, 0.033f, -0.01f}, {0.018f, 0.01f, 0.026f}, 0.004f, hex(0x1a1a1a));
    mb.mat(xmat(XMat::Chrome));
    mb.push(); mb.translate(0, 0, 0.128f); mb.rotateY(kPi / 2);
    mb.torus({0, 0, 0}, 0.01f, 0.0025f, hex(0xb0b0b0), 4, 10);
    mb.pop();
    mb.pop();
}

void crowbarModel(MeshBuilder& mb) {
    // red-painted hex bar with a curved claw (+X) and a flat chisel end (-X)
    Color red = hex(0xb8281c), steel = hex(0x8a8e94);
    mb.push(); mb.translate(0, 0.03f, 0);
    mb.mat(Mat::PaintedMetal);
    mb.pipe({{-0.3f, 0, 0}, {0.22f, 0, 0}}, 0.017f, red, 6, false);
    mb.pipe({{0.22f, 0, 0}, {0.3f, 0.012f, 0}, {0.35f, 0.055f, 0}, {0.345f, 0.11f, 0}, {0.31f, 0.14f, 0}}, 0.017f, red, 6, false, 0.04f);
    // claw tip (steel, split)
    mb.mat(xmat(XMat::Chrome));
    for (float z : {-0.007f, 0.007f}) {
        mb.push(); mb.translate(0.295f, 0.148f, z); mb.rotateZ(0.8f);
        mb.bevelBox({0, 0, 0}, {0.045f, 0.012f, 0.01f}, 0.003f, steel);
        mb.pop();
    }
    // chisel end
    mb.push(); mb.translate(-0.33f, -0.004f, 0); mb.rotateZ(0.12f);
    mb.bevelBox({0, 0, 0}, {0.07f, 0.012f, 0.03f}, 0.004f, steel);
    mb.pop();
    // black rubber grip
    mb.mat(xmat(XMat::Rubber));
    mb.pipe({{-0.24f, 0, 0}, {-0.08f, 0, 0}}, 0.021f, hex(0x161616), 8, true);
    for (int i = 0; i < 5; i++) {
        mb.push(); mb.translate(-0.225f + i * 0.033f, 0, 0); mb.rotateY(kPi / 2);
        mb.torus({0, 0, 0}, 0.021f, 0.003f, hex(0x222222), 3, 10);
        mb.pop();
    }
    mb.pop();
}

void hammerModel(MeshBuilder& mb) {
    Color wood = hex(0x9a6a3a), steel = hex(0x8a8e94);
    mb.push(); mb.translate(0, 0.03f, 0);
    // varnished oval handle
    mb.mat(Mat::Wood);
    mb.push(); mb.scale(1, 1, 0.75f);
    latheX(mb, {-0.17f, 0, 0}, {{0.0f, 0.0f}, {0.016f, 0.0f}, {0.02f, 0.01f}, {0.021f, 0.06f}, {0.017f, 0.16f}, {0.015f, 0.3f}, {0.016f, 0.33f}, {0.0f, 0.335f}},
           wood, 10, 40);
    mb.pop();
    // forged head across Z: striking face at +Z, curved split claw at -Z
    mb.mat(xmat(XMat::Chrome));
    mb.bevelBox({0.15f, 0.02f, 0.0f}, {0.032f, 0.036f, 0.06f}, 0.006f, steel);
    latheZ(mb, {0.15f, 0.02f, 0.03f}, {{0.018f, 0.0f}, {0.016f, 0.03f}, {0.017f, 0.04f}, {0.015f, 0.046f}, {0.0f, 0.047f}}, steel, 12, 40);
    for (float x : {-0.006f, 0.006f}) {
        std::vector<Vector3> claw;
        for (int i = 0; i <= 5; i++) {
            float t = i / 5.0f;
            claw.push_back({0.15f + x * (1 + t), 0.025f - t * t * 0.035f, -0.03f - t * 0.07f});
        }
        mb.pipeTapered(claw, {0.012f, 0.011f, 0.01f, 0.008f, 0.006f, 0.003f}, steel, 5, true);
    }
    // wedge on top of the handle
    mb.mat(Mat::Plain);
    mb.box({0.15f, 0.0385f, 0}, {0.018f, 0.002f, 0.004f}, hex(0x4a4a4a));
    mb.pop();
}

void headlampModel(MeshBuilder& mb) {
    // elastic band (flattened ring), top strap, lamp housing at +Z, battery pack at -Z
    Color band = hex(0x2a3a5a);
    mb.mat(Mat::Fabric);
    mb.push(); mb.translate(0, 0.02f, 0); mb.scale(1, 2.2f, 1); mb.rotateX(kPi / 2);
    mb.torus({0, 0, 0}, 0.095f, 0.008f, band, 4, 24);
    mb.pop();
    mb.push(); mb.translate(0, 0.02f, 0); mb.scale(0.7f, 0.6f, 1); mb.rotateY(kPi / 2);
    mb.torus({0, 0, 0}, 0.095f, 0.006f, band, 3, 14, kPi);
    mb.pop();
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({0, 0.032f, 0.105f}, {0.065f, 0.045f, 0.035f}, 0.01f, hex(0x2a2a2a));
    latheZ(mb, {0, 0.034f, 0.12f}, {{0.0f, 0.0f}, {0.022f, 0.0f}, {0.024f, 0.012f}, {0.02f, 0.02f}}, hex(0x3a3a3a), 14, 40);
    mb.mat(Mat::Emissive);
    latheZ(mb, {0, 0.034f, 0.12f}, {{0.019f, 0.018f}, {0.0f, 0.02f}}, hex(0xffe070), 14, 60);
    mb.mat(xmat(XMat::Rubber));
    mb.bevelBox({0.028f, 0.05f, 0.11f}, {0.012f, 0.008f, 0.012f}, 0.003f, hex(0xc02020));
    mb.mat(Mat::PaintedMetal);
    mb.bevelBox({0, 0.03f, -0.1f}, {0.07f, 0.04f, 0.025f}, 0.008f, hex(0x2a2a2a));
}

bool extraItem(MeshBuilder& mb, const std::string& n) {
    if (n == "Батарейки") {   // two AA cells
        for (float s : {-1.0f, 1.0f}) {
            mb.push(); mb.translate(s * 0.016f, 0.014f, 0); mb.rotateX(kPi / 2);
            mb.mat(Mat::PaintedMetal);
            mb.lathe({{0.0f, -0.025f}, {0.013f, -0.025f}, {0.014f, -0.023f}, {0.014f, 0.024f}, {0.012f, 0.025f}, {0.0f, 0.025f}}, hex(0xd07018), 12, 40);
            mb.lathe({{0.0141f, -0.023f}, {0.0141f, -0.008f}}, hex(0x1a1a1a), 12, 40);
            mb.mat(xmat(XMat::Chrome));
            mb.cylinder({0, 0.027f, 0}, 0.005f, 0.005f, 0.004f, hex(0xc0c0c0), 8);
            mb.pop();
        }
    } else if (n == "Бинт") {
        mb.mat(Mat::Fabric);
        mb.push(); mb.translate(0, 0.04f, 0); mb.rotateZ(kPi / 2);
        mb.lathe({{0.012f, -0.04f}, {0.038f, -0.04f}, {0.04f, -0.036f}, {0.04f, 0.036f}, {0.038f, 0.04f}, {0.012f, 0.04f}, {0.012f, -0.04f}}, hex(0xf4f4ee), 14, 50);
        mb.pop();
        mb.surface({{{-0.04f, 0.004f, 0.06f}, {0.04f, 0.004f, 0.06f}}, {{-0.04f, 0.01f, 0.03f}, {0.04f, 0.01f, 0.03f}}, {{-0.04f, 0.04f, 0.04f}, {0.04f, 0.04f, 0.04f}}}, hex(0xeeeee6), false, 60);
    } else if (n == "Антирад") {
        mb.mat(Mat::Plain);
        mb.bevelBox({0, 0.03f, 0}, {0.14f, 0.06f, 0.09f}, 0.008f, hex(0xf0f0f0));
        mb.mat(tex::signMaterial("☢ АНТИРАД", Color{240, 240, 240, 255}, Color{190, 30, 30, 255}, 192, 64, false, false));
        mb.boxLabel({0, 0.061f, 0}, {0.12f, 0.002f, 0.07f}, WHITE);
        mb.push(); mb.translate(0, 0.0605f, 0); mb.rotateX(-kPi / 2);
        mb.boxLabel({0, 0, 0}, {0.12f, 0.06f, 0.001f}, WHITE);
        mb.pop();
    } else if (n == "Значок ГО" || n == "Золотой значок ГО") {
        bool gold = n.find("Золотой") != std::string::npos;
        mb.push(); mb.translate(0, 0.06f, 0);
        mb.mat(gold ? xmat(XMat::Chrome) : (gfx::MatId)Mat::PaintedMetal);
        latheZ(mb, {0, 0, 0}, {{0.0f, -0.004f}, {0.058f, -0.004f}, {0.06f, 0.0f}, {0.058f, 0.004f}, {0.0f, 0.006f}}, gold ? hex(0xe8b830) : hex(0xe87418), 20, 40);
        mb.mat(Mat::Plain);
        mb.triangle({0, 0.042f, 0.0065f}, {-0.037f, -0.022f, 0.0065f}, {0.037f, -0.022f, 0.0065f}, hex(0x1d4f9c));
        mb.mat(xmat(XMat::Chrome));
        mb.push(); mb.rotateX(kPi / 2);
        mb.torus({0, 0, 0}, 0.06f, 0.003f, gold ? hex(0xf0d060) : hex(0xc8c8c8), 3, 24);
        mb.pop();
        mb.pop();
    } else if (n == "Талоны на еду") {
        mb.mat(tex::signMaterial("ТАЛОН · 1 кг", Color{216, 200, 160, 255}, Color{90, 60, 30, 255}, 192, 96, false, true));
        for (int k = 0; k < 4; k++) {
            mb.push(); mb.translate(k * 0.004f, 0.003f + k * 0.004f, k * 0.003f); mb.rotateY(k * 0.08f); mb.rotateX(-kPi / 2);
            mb.boxLabel({0, 0, 0}, {0.16f, 0.09f, 0.003f}, WHITE);
            mb.pop();
        }
    } else if (n == "Советская открытка") {
        mb.mat(tex::signMaterial("С 1 МАЯ!", Color{220, 60, 50, 255}, Color{255, 230, 120, 255}, 192, 128, false, true));
        mb.push(); mb.translate(0, 0.003f, 0); mb.rotateX(-kPi / 2);
        mb.boxLabel({0, 0, 0}, {0.15f, 0.1f, 0.003f}, WHITE);
        mb.pop();
    } else if (n == "Армейская фляга") {
        mb.mat(Mat::PaintedMetal);
        mb.push(); mb.scale(1, 1, 0.55f);
        mb.lathe({{0.0f, 0.0f}, {0.06f, 0.0f}, {0.075f, 0.03f}, {0.075f, 0.15f}, {0.06f, 0.19f}, {0.02f, 0.21f}, {0.0f, 0.21f}}, hex(0x5a6a3a), 16, 40);
        mb.pop();
        mb.lathe({{0.0f, 0.205f}, {0.02f, 0.205f}, {0.021f, 0.245f}, {0.0f, 0.25f}}, hex(0x3a3a2a), 10, 40);
        mb.mat(Mat::Fabric);
        mb.push(); mb.translate(0, 0.11f, 0); mb.scale(1, 1, 0.6f); mb.rotateX(kPi / 2);
        mb.torus({0, 0, 0}, 0.078f, 0.006f, hex(0x6a5a3a), 3, 20);
        mb.pop();
    } else if (n == "Плакат ГО") {
        mb.mat(tex::signMaterial("ГРАЖДАНСКАЯ ОБОРОНА", Color{224, 216, 192, 255}, Color{180, 30, 20, 255}, 256, 96, false, false));
        mb.push(); mb.translate(0, 0.032f, 0); mb.rotateZ(kPi / 2);
        mb.cylinder({0, 0, 0}, 0.03f, 0.03f, 0.3f, WHITE, 12);
        mb.pop();
        mb.mat(Mat::Fabric);
        for (float x : {-0.08f, 0.08f}) cylX(mb, {x, 0.032f, 0}, 0.0315f, 0.012f, hex(0xa02a1a), 12);
    } else if (n == "Фонарь «Жучок»") {   // hand-dynamo torch
        mb.mat(Mat::PaintedMetal);
        mb.bevelBox({0, 0.05f, 0}, {0.075f, 0.1f, 0.045f}, 0.015f, hex(0x2a2a2a));
        mb.mat(xmat(XMat::Chrome));
        latheZ(mb, {0, 0.06f, 0.022f}, {{0.028f, 0.0f}, {0.03f, 0.008f}, {0.026f, 0.012f}}, hex(0xc0c0c0), 14, 40);
        mb.mat(Mat::Emissive);
        latheZ(mb, {0, 0.06f, 0.022f}, {{0.025f, 0.01f}, {0.0f, 0.012f}}, hex(0xf0f0c0), 14, 40);
        mb.mat(Mat::PaintedMetal);
        mb.push(); mb.translate(0.045f, 0.06f, 0); mb.rotateZ(-0.25f);
        mb.bevelBox({0, 0, 0}, {0.014f, 0.09f, 0.03f}, 0.005f, hex(0x6a6a6a));
        mb.pop();
    } else if (n == "Медаль «За отвагу»") {
        mb.push(); mb.translate(0, 0.07f, 0);
        mb.mat(Mat::Fabric);
        std::vector<Vector2> rib = {{-0.025f, 0.05f}, {0.025f, 0.05f}, {0.025f, 0.015f}, {0.0f, 0.0f}, {-0.025f, 0.015f}};
        mb.extrude(rib, -0.002f, 0.002f, hex(0x8a9ab0), 0, 30);
        mb.mat(xmat(XMat::Chrome));
        latheZ(mb, {0, -0.04f, 0}, {{0.0f, -0.003f}, {0.034f, -0.003f}, {0.036f, 0.0f}, {0.034f, 0.003f}, {0.0f, 0.004f}}, hex(0xc8c8d0), 20, 40);
        mb.mat(tex::signMaterial("ЗА ОТВАГУ", Color{200, 200, 208, 255}, Color{150, 30, 30, 255}, 128, 64, false, false));
        mb.boxLabel({0, -0.04f, 0.0045f}, {0.05f, 0.025f, 0.001f}, WHITE);
        mb.pop();
    } else if (n == "Кассета с эфиром") {
        mb.mat(Mat::Plain);
        mb.bevelBox({0, 0.008f, 0}, {0.1f, 0.016f, 0.064f}, 0.003f, hex(0x1a1a1a));
        mb.mat(tex::signMaterial("ЭФИР 1983", Color{232, 224, 200, 255}, Color{40, 40, 120, 255}, 128, 48, false, false));
        mb.boxLabel({0, 0.0165f, -0.006f}, {0.088f, 0.001f, 0.03f}, WHITE);
        mb.mat(Mat::Plain);
        for (float x : {-0.022f, 0.022f}) mb.cylinder({x, 0.0168f, 0.016f}, 0.008f, 0.008f, 0.001f, hex(0x6a5030), 10);
        mb.box({0, 0.0167f, 0.016f}, {0.03f, 0.001f, 0.008f}, hex(0x3a3a3a));
    } else if (n == "Полевой телефон") {   // field telephone with crank and handset
        mb.mat(Mat::PaintedMetal);
        mb.bevelBox({0, 0.06f, 0}, {0.22f, 0.12f, 0.13f}, 0.012f, hex(0x4a5a3a));
        mb.bevelBox({0, 0.123f, 0}, {0.2f, 0.01f, 0.11f}, 0.004f, shade(hex(0x4a5a3a), 0.85f));
        mb.mat(Mat::Plain);
        mb.pipe({{-0.07f, 0.145f, 0}, {-0.07f, 0.16f, 0}, {0.07f, 0.16f, 0}, {0.07f, 0.145f, 0}}, 0.016f, hex(0x1a1a1a), 8, true, 0.02f);
        for (float x : {-0.07f, 0.07f}) mb.cylinder({x, 0.14f, 0}, 0.025f, 0.025f, 0.02f, hex(0x1a1a1a), 10);
        mb.mat(xmat(XMat::Chrome));
        detail::rod(mb, {0.11f, 0.07f, 0.02f}, {0.13f, 0.07f, 0.02f}, 0.008f, hex(0xb0b0b0));
        detail::rod(mb, {0.13f, 0.07f, 0.02f}, {0.13f, 0.03f, 0.04f}, 0.008f, hex(0xb0b0b0));
        mb.mat(Mat::Plain);
        mb.cylinder({0.13f, 0.03f, 0.055f}, 0.008f, 0.008f, 0.03f, hex(0x1a1a1a), 6);
        for (float x : {-0.05f, 0.05f}) mb.cylinder({x, 0.07f, 0.068f}, 0.008f, 0.008f, 0.01f, hex(0xb02020), 6);
    } else if (n == "Карта тоннелей") {
        mb.mat(tex::signMaterial("СХЕМА ТОННЕЛЕЙ · ОБ.17", Color{232, 220, 184, 255}, Color{176, 32, 32, 255}, 256, 160, false, true));
        for (int k = 0; k < 2; k++) {
            mb.push(); mb.translate(k ? 0.05f : -0.05f, 0.004f + k * 0.004f, 0); mb.rotateZ(k ? -0.06f : 0.06f); mb.rotateX(-kPi / 2);
            mb.boxLabel({0, 0, 0}, {0.1f, 0.14f, 0.003f}, WHITE);
            mb.pop();
        }
    } else if (n == "Дозиметр ДП-5") {
        mb.mat(Mat::PaintedMetal);
        Color g = hex(0x3a4a3a);
        mb.bevelBox({0, 0.06f, 0}, {0.2f, 0.12f, 0.12f}, 0.012f, g);
        mb.mat(xmat(XMat::Ceramic));
        latheZ(mb, {-0.03f, 0.08f, 0.06f}, {{0.032f, 0.0f}, {0.03f, 0.006f}, {0.0f, 0.007f}}, hex(0xe8e4d4), 14, 40);
        mb.mat(Mat::Plain);
        detail::rod(mb, {-0.03f, 0.08f, 0.068f}, {-0.012f, 0.1f, 0.068f}, 0.003f, hex(0x111111));
        for (int i = 0; i < 2; i++) {
            mb.push(); mb.translate(0.05f + i * 0.035f, 0.07f, 0.065f);
            latheZ(mb, {0, 0, 0}, {{0.012f, 0.0f}, {0.012f, 0.012f}, {0.0f, 0.014f}}, hex(0x1a1a1a), 10, 40);
            mb.pop();
        }
        // probe on a cable + carry strap
        mb.mat(Mat::PaintedMetal);
        mb.push(); mb.translate(0.0f, 0.025f, -0.1f); mb.rotateZ(kPi / 2);
        mb.cylinder({0, 0, 0}, 0.018f, 0.018f, 0.16f, hex(0x5a6a5a), 10);
        mb.pop();
        mb.mat(xmat(XMat::Rubber));
        mb.pipe({{-0.1f, 0.04f, -0.04f}, {-0.13f, 0.03f, -0.07f}, {-0.1f, 0.025f, -0.1f}}, 0.005f, hex(0x111111), 5, false, 0.02f);
        mb.mat(Mat::Fabric);
        mb.pipe({{-0.1f, 0.1f, 0}, {-0.08f, 0.17f, 0}, {0.08f, 0.17f, 0}, {0.1f, 0.1f, 0}}, 0.006f, hex(0x5a5a3a), 4, false, 0.04f);
    } else {
        return false;
    }
    return true;
}

// ----------------------------------------------------------------------------- creatures & hazards

void rat(MeshBuilder& mb, bool big) {
    Color fur = big ? hex(0x3a302a) : hex(0x6a5c4e), pink = hex(0xc89088);
    mb.mat(Mat::Fabric);
    // body + head as one lofted, tapered shape along Z (nose at +Z)
    std::vector<std::vector<Vector3>> rings;
    const float zs[] = {-0.2f, -0.16f, -0.08f, 0.02f, 0.1f, 0.16f, 0.22f, 0.28f, 0.31f};
    const float rs[] = {0.02f, 0.07f, 0.1f, 0.1f, 0.08f, 0.06f, 0.05f, 0.025f, 0.008f};
    const float ys[] = {0.08f, 0.09f, 0.1f, 0.1f, 0.1f, 0.11f, 0.115f, 0.11f, 0.105f};
    for (int i = 0; i < 9; i++) {
        std::vector<Vector3> r;
        for (int k = 0; k < 9; k++) {
            float a = 2 * kPi * k / 9;
            // ring CCW seen from +Z (front)
            r.push_back({cosf(a) * rs[i] * 1.15f, ys[i] + sinf(a) * rs[i] * 0.85f, zs[i]});
        }
        rings.push_back(r);
    }
    mb.loft(rings, fur, true, 70, true, true);
    mb.mat(Mat::Plain);
    for (float s : {-1.0f, 1.0f}) {
        mb.push(); mb.translate(s * 0.04f, 0.16f, 0.18f); mb.rotateY(s * 0.5f); mb.scale(1, 1, 0.35f);
        mb.sphere({0, 0, 0}, 0.025f, pink, 4, 8);
        mb.pop();
        mb.sphere({s * 0.03f, 0.13f, 0.245f}, 0.01f, big ? hex(0xff3020) : hex(0x101010), 3, 6);
        for (int w = -1; w <= 1; w++) detail::rod(mb, {s * 0.01f, 0.108f, 0.3f}, {s * 0.07f, 0.11f + w * 0.012f, 0.27f}, 0.0018f, hex(0xd0d0d0));
        for (float z : {-0.1f, 0.12f}) {
            mb.pipe({{s * 0.07f, 0.07f, z}, {s * 0.08f, 0.03f, z + 0.01f}, {s * 0.075f, 0.004f, z + 0.03f}}, 0.012f, z < 0 ? fur : fur, 4, true, 0.02f);
            mb.box({s * 0.075f, 0.004f, z + 0.04f}, {0.025f, 0.008f, 0.03f}, pink);
        }
    }
    mb.sphere({0, 0.105f, 0.312f}, 0.01f, pink, 3, 5);
    std::vector<Vector3> tail = {{0, 0.08f, -0.2f}, {0.03f, 0.05f, -0.3f}, {-0.02f, 0.03f, -0.42f}, {0.04f, 0.015f, -0.52f}, {0.02f, 0.01f, -0.58f}};
    mb.pipeTapered(tail, {0.014f, 0.011f, 0.008f, 0.005f, 0.002f}, pink, 5, true);
    if (big) {   // "rat king": a crown of scars / spiky fur
        mb.mat(Mat::Fabric);
        for (int i = 0; i < 6; i++) {
            float z = -0.12f + i * 0.045f;
            mb.cone({0, 0.2f, z}, 0.02f, 0.06f, shade(fur, 0.8f), 5);
        }
    }
}

void barrelMat(MeshBuilder& mb, Color c, gfx::MatId m);
void radBarrel(MeshBuilder& mb) {
    barrelMat(mb, hex(0xc8a818), (gfx::MatId)Mat::PaintedMetal);
    // trefoil (3 black sectors + hub) as a decal on the front
    mb.mat(Mat::Plain);
    for (int k = 0; k < 3; k++) {
        float a0 = kPi / 2 + k * 2 * kPi / 3 - 0.5f, a1 = a0 + 1.0f;
        std::vector<Vector3> outer, inner;
        for (int i = 0; i <= 5; i++) {
            float a = a0 + (a1 - a0) * i / 5;
            float zo = sqrtf(0.341f * 0.341f - powf(cosf(a) * 0.15f, 2));
            outer.push_back({cosf(a) * 0.15f, 0.55f + sinf(a) * 0.15f, zo + 0.002f});
            float zi = sqrtf(0.341f * 0.341f - powf(cosf(a) * 0.04f, 2));
            inner.push_back({cosf(a) * 0.04f, 0.55f + sinf(a) * 0.04f, zi + 0.002f});
        }
        mb.surface({inner, outer}, hex(0x111111), false, 30, true);
    }
    mb.cylinder({0, 0.55f, 0.34f}, 0.025f, 0.025f, 0.006f, hex(0x111111), 10);   // hub (approx.)
    // dents / rust streak
    mb.mat(Mat::RustMetal);
    mb.box({0.15f, 0.25f, 0.31f}, {0.06f, 0.3f, 0.01f}, hex(0x6a3a1a));
    // glowing puddle (unlit transparent-ish green, slightly lumpy)
    mb.mat(xmat(XMat::Lamp));
    blob(mb, {0.5f, 0.005f, 0.4f}, {0.6f, 0.012f, 0.45f}, hex(0x3a8a20), 21, 3, 12, 0.18f);
}

void floodWater(MeshBuilder& mb, float w, float d) {
    // dark water surface with floating debris along the edges
    mb.mat(Mat::Water);
    mb.box({0, 0, 0}, {w, 0.04f, d}, hex(0x1c2a30));
    Rng r((unsigned)(w * 13 + d * 7));
    int n = std::max(2, (int)(w * d / 6));
    for (int i = 0; i < n; i++) {
        float x = r.range(-w / 2 + 0.3f, w / 2 - 0.3f), z = r.range(-d / 2 + 0.3f, d / 2 - 0.3f);
        if (r.chance(0.5f)) {
            mb.mat(Mat::Wood);
            mb.push(); mb.translate(x, 0.025f, z); mb.rotateY(r.range(0, 3.14f));
            mb.bevelBox({0, 0, 0}, {r.range(0.4f, 0.9f), 0.03f, 0.1f}, 0.008f, hex(0x5a4a38));
            mb.pop();
        } else {
            mb.mat(Mat::Plain);
            blob(mb, {x, 0.02f, z}, {0.12f, 0.03f, 0.1f}, hex(0x4a5a3a), i * 5 + 1, 3, 6, 0.3f);
        }
    }
}

void noticeBoard(MeshBuilder& mb) {
    // wooden frame board with pinned papers (centre at origin, front +Z)
    mb.mat(Mat::Wood);
    mb.bevelBox({0, 0, 0}, {1.6f, 1.0f, 0.04f}, 0.01f, hex(0x6a5a40));
    for (float y : {-0.52f, 0.52f}) mb.bevelBox({0, y, 0.02f}, {1.7f, 0.06f, 0.06f}, 0.015f, hex(0x5a3a22));
    for (float x : {-0.82f, 0.82f}) mb.bevelBox({x, 0, 0.02f}, {0.06f, 1.1f, 0.06f}, 0.015f, hex(0x5a3a22));
    Rng r(17);
    const char* texts[6] = {"ОБЪЯВЛЕНИЕ", "ПРОПАЛ КОТ", "СДАМ ГАРАЖ", "СОБРАНИЕ ЖИЛЬЦОВ", "КУПЛЮ ПРОТИВОГАЗЫ", "ГРАФИК ВОДЫ"};
    for (int k = 0; k < 6; k++) {
        float x = -0.52f + (k % 3) * 0.52f, y = (k < 3 ? 0.22f : -0.22f);
        mb.mat(tex::signMaterial(texts[k], Color{240, 234, 216, 255}, Color{40, 40, 40, 255}, 192, 160, false, false));
        mb.push(); mb.translate(x + r.range(-0.04f, 0.04f), y + r.range(-0.03f, 0.03f), 0.025f); mb.rotateZ(r.range(-0.08f, 0.08f));
        mb.boxLabel({0, 0, 0}, {0.36f, 0.32f, 0.004f}, WHITE);
        mb.mat(Mat::Plain);
        mb.sphere({0, 0.13f, 0.006f}, 0.012f, hex(k % 2 ? 0xc03020 : 0x2050c0), 3, 6);
        mb.pop();
    }
}

}  // namespace models

// Bomb-shelter equipment: crates, FVU, generator, tanks, beds, desks, lockers, doors.
#include "models/models.h"
#include "tex/texgen.h"
#include <cmath>

namespace models {
using gfx::Mat;

void crateBody(MeshBuilder& mb, unsigned seed) {
    gfx::MatId label = tex::crateLabelMaterial("ПРОТИВОГАЗЫ", seed);
    mb.mat(Mat::CrateWood);
    mb.box({0, 0.03f, 0}, {1.4f, 0.06f, 0.8f}, hex(0x8a7a5c));
    mb.mat(label);
    mb.boxLabel({0, 0.2f, 0.375f}, {1.4f, 0.34f, 0.05f}, WHITE);
    mb.boxLabel({0, 0.2f, -0.375f}, {1.4f, 0.34f, 0.05f}, WHITE);
    mb.mat(Mat::CrateWood);
    mb.box({0.675f, 0.2f, 0}, {0.05f, 0.34f, 0.8f}, hex(0xb0b0a0));
    mb.box({-0.675f, 0.2f, 0}, {0.05f, 0.34f, 0.8f}, hex(0xb0b0a0));
    mb.mat(Mat::RustMetal);
    for (float a : {-1.0f, 1.0f})
        for (float b : {-1.0f, 1.0f}) mb.box({a * 0.69f, 0.2f, b * 0.38f}, {0.07f, 0.36f, 0.07f}, hex(0x9a9a9a));
    mb.box({0, 0.3f, 0.4f}, {0.12f, 0.1f, 0.03f}, hex(0x9a9a9a));
    for (float a : {-1.0f, 1.0f}) mb.box({a * 0.72f, 0.25f, 0}, {0.04f, 0.04f, 0.3f}, hex(0x9a9a9a));
}

void crateLid(MeshBuilder& mb, unsigned seed) {
    mb.mat(Mat::CrateWood);
    mb.box({0, 0, 0.4f}, {1.4f, 0.06f, 0.8f}, hex(0xb8b8a8));
    mb.mat(Mat::RustMetal);
    mb.box({0, 0.035f, 0.4f}, {1.42f, 0.02f, 0.06f}, hex(0x8a8a8a));
}

void fvu(MeshBuilder& mb) {
    // main body: painted green with the instrument panel on the front (+Z)
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 0.9f, 0}, {2.4f, 1.8f, 1.0f}, hex(0x56664d));
    mb.mat(tex::fvuPanelMaterial());
    mb.boxLabel({0, 0.9f, 0.505f}, {2.38f, 1.78f, 0.01f}, WHITE);
    // valve wheel (red) — interactable in game
    mb.mat(Mat::PaintedMetal);
    mb.push();
    mb.translate(0, 1.1f, 0.62f);
    mb.torus({0, 0, 0}, 0.25f, 0.03f, hex(0xb02a1a), 8, 20);
    for (int i = 0; i < 3; i++) {
        mb.push();
        mb.rotateZ(i * 1.0472f);
        mb.box({0, 0, 0}, {0.5f, 0.035f, 0.035f}, hex(0xb02a1a));
        mb.pop();
    }
    mb.push();
    mb.rotateX(1.5708f);
    mb.cylinder({0, -0.05f, 0}, 0.06f, 0.06f, 0.1f, hex(0x888888), 12);
    mb.pop();
    mb.pop();
    // filter column + piping to the ceiling
    mb.box({-0.5f, 2.95f, -0.2f}, {0.7f, 2.3f, 0.5f}, hex(0x56664d));
    mb.box({-0.5f, 1.85f, -0.2f}, {0.85f, 0.08f, 0.65f}, hex(0x3a4a33));
    mb.box({-0.5f, 3.9f, -0.2f}, {0.85f, 0.08f, 0.65f}, hex(0x3a4a33));
    mb.mat(Mat::RustMetal);
    mb.cylinder({1.5f, 2.0f, -0.3f}, 0.1f, 0.1f, 3.9f, hex(0x8a8a80), 12);
    // label plate
    mb.mat(tex::signMaterial("ФВУ-100/50", Color{31, 58, 42, 255}, Color{232, 226, 192, 255}, 512, 192, false));
    mb.boxLabel({0, 2.1f, 0.55f}, {2.0f, 0.5f, 0.05f}, WHITE);
}

void generator(MeshBuilder& mb) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 0.5f, 0}, {1.6f, 1.0f, 1.0f}, hex(0x4a6a46));
    mb.mat(tex::generatorPanelMaterial());
    mb.boxLabel({0, 0.5f, 0.505f}, {1.58f, 0.98f, 0.01f}, WHITE);
    mb.mat(Mat::Plain);
    mb.box({0, 0.05f, 0}, {1.8f, 0.1f, 1.2f}, hex(0x1a1a1a));
    mb.mat(Mat::RustMetal);
    mb.cylinder({0.5f, 1.2f, -0.2f}, 0.1f, 0.1f, 0.4f, hex(0x3a3a3a), 14);
    mb.cylinder({0.5f, 1.65f, -0.2f}, 0.04f, 0.04f, 0.5f, hex(0x2a2a2a), 10);
    mb.cylinder({-0.3f, 1.02f, 0.2f}, 0.06f, 0.06f, 0.04f, hex(0xd8b020), 12);
    // start lever (red) on the -X side
    mb.mat(Mat::Plain);
    mb.box({-0.85f, 0.9f, 0}, {0.1f, 0.4f, 0.4f}, hex(0xaa2200));
}

void waterTank(MeshBuilder& mb) {
    mb.mat(Mat::PaintedMetal);
    mb.cylinder({0, 1.3f, 0}, 0.9f, 0.9f, 2.6f, hex(0x6a8a9a), 16);
    mb.mat(Mat::RustMetal);
    for (float y : {0.5f, 1.5f, 2.3f}) mb.cylinder({0, y, 0}, 0.93f, 0.93f, 0.08f, hex(0x4a5a62), 16, false);
    mb.cylinder({0, 3.3f, 0}, 0.08f, 0.08f, 1.4f, hex(0x8a8a80), 8);
    mb.box({0, 0.55f, 0.95f}, {0.14f, 0.14f, 0.4f}, hex(0x8a8a80));   // tap
}

void bunkBed(MeshBuilder& mb, Color linen) {
    mb.mat(Mat::RustMetal);
    for (float a : {-0.42f, 0.42f})
        for (float b : {-0.9f, 0.9f}) mb.box({a, 0.95f, b}, {0.07f, 1.9f, 0.07f}, hex(0x4a4a4a));
    mb.mat(Mat::Fabric);
    mb.box({0, 0.51f, 0}, {0.8f, 0.12f, 1.8f}, linen);
    mb.box({0, 1.31f, 0}, {0.8f, 0.12f, 1.8f}, Color{(unsigned char)(linen.r * 0.85f), (unsigned char)(linen.g * 0.85f), (unsigned char)(linen.b * 0.85f), 255});
}

void schoolDesk(MeshBuilder& mb) {
    mb.mat(Mat::Wood);
    mb.box({0, 0.73f, 0}, {1.1f, 0.06f, 0.5f}, hex(0xb08a5a));
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 0.35f, 0}, {0.9f, 0.7f, 0.4f}, hex(0x5a4c3c));
    mb.mat(Mat::Wood);
    mb.box({0, 0.445f, 0.6f}, {0.4f, 0.05f, 0.4f}, hex(0x8a6a48));
    mb.box({0, 0.67f, 0.8f}, {0.4f, 0.4f, 0.05f}, hex(0x8a6a48));
}

void locker(MeshBuilder& mb) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 0.95f, 0}, {0.5f, 1.9f, 0.5f}, hex(0x6a7a6a));
    mb.mat(Mat::Plain);
    mb.box({0, 0.95f, 0.26f}, {0.02f, 1.8f, 0.01f}, hex(0x222222));
    for (int i = 0; i < 4; i++) mb.box({0, 1.6f - i * 0.04f, 0.26f}, {0.3f, 0.01f, 0.01f}, hex(0x333333));
}

void canShelf(MeshBuilder& mb, unsigned seed) {
    mb.mat(Mat::Wood);
    mb.box({0, 0.8f, 0}, {2.2f, 1.6f, 0.4f}, hex(0x8a6a48));
    mb.mat(Mat::Plain);
    const unsigned cc[4] = {0xaa3322, 0x3a6a3a, 0xaaa030, 0x5a6a8a};
    for (int k = 0; k < 8; k++) {
        seed = seed * 1103515245u + 12345u;
        mb.cylinder({-0.9f + k * 0.25f, (k % 2 ? 0.8f : 1.2f) + 0.06f, 0.15f}, 0.045f, 0.045f, 0.12f, hex(cc[(seed >> 8) % 4]), 8);
    }
}

void toiletStall(MeshBuilder& mb) {
    mb.mat(Mat::WallTiles);
    mb.box({0, 0.2f, 0}, {0.4f, 0.4f, 0.55f}, hex(0xe0e0e0));
    mb.cylinder({0, 0.45f, 0.05f}, 0.17f, 0.17f, 0.1f, hex(0xe0e0e0), 12);
}

void radioStation(MeshBuilder& mb) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 0.4f, 0}, {2.2f, 0.8f, 0.8f}, hex(0x4a4a44));
    mb.box({0, 0.975f, 0}, {1.0f, 0.35f, 0.45f}, hex(0x2a2a2a));
    mb.mat(tex::signMaterial("Р-250", Color{26, 42, 26, 255}, Color{102, 255, 102, 255}, 128, 64, true));
    mb.boxLabel({0, 1.0f, 0.23f}, {0.7f, 0.22f, 0.02f}, WHITE);
}

void workbenchShelter(MeshBuilder& mb) {
    mb.mat(Mat::Wood);
    mb.box({0, 0.45f, 0}, {2.6f, 0.9f, 0.8f}, hex(0x8a7a5a));
    mb.mat(Mat::RustMetal);
    mb.box({0.8f, 1.0f, 0}, {0.3f, 0.2f, 0.3f}, hex(0x555555));
    mb.mat(Mat::Wood);
    mb.box({0, 1.3f, -0.4f}, {2.2f, 1.0f, 0.05f}, hex(0x8a7a62));
}

void hermeticDoor(MeshBuilder& mb) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 1.4f, 0}, {0.25f, 2.8f, 2.6f}, hex(0x5a6a5a));
    mb.push();
    mb.translate(0.18f, 1.3f, 0);
    mb.rotateY(1.5708f);
    mb.torus({0, 0, 0}, 0.25f, 0.04f, hex(0x777770), 8, 16);
    mb.pop();
}

void ladder(MeshBuilder& mb, float height) {
    mb.mat(Mat::RustMetal);
    for (float x : {-0.4f, 0.4f}) mb.box({x, height / 2, 0}, {0.05f, height, 0.05f}, hex(0x77775f));
    for (float y = 1; y < height; y += 1) mb.box({0, y, 0}, {0.8f, 0.05f, 0.05f}, hex(0x77775f));
}

void barrel(MeshBuilder& mb, Color c) {
    mb.mat(Mat::RustMetal);
    mb.cylinder({0, 0.45f, 0}, 0.35f, 0.35f, 0.9f, c, 14);
}

void medBed(MeshBuilder& mb) {
    mb.mat(Mat::Fabric);
    mb.box({0, 0.25f, 0}, {0.9f, 0.5f, 1.9f}, hex(0xdedede));
    mb.box({0, 0.56f, -0.8f}, {0.5f, 0.12f, 0.3f}, hex(0xf4f4f4));
}

void bar(MeshBuilder& mb) {
    mb.mat(Mat::RustMetal);
    mb.box({0, 0, 0}, {0.2f, 1.6f, 0.2f}, hex(0x8b4a2e));
}

void noteOnBox(MeshBuilder& mb) {
    mb.mat(Mat::Wood);
    mb.box({0, 0.25f, 0}, {0.56f, 0.5f, 0.46f}, hex(0x6a5a4c));
    mb.mat(Mat::Emissive);
    mb.push();
    mb.translate(0, 0.52f, 0);
    mb.rotateY(0.45f);
    mb.box({0, 0, 0}, {0.36f, 0.03f, 0.26f}, hex(0xffe9b0));
    mb.pop();
}

}  // namespace models

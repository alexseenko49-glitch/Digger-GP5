// Street furniture: trees, benches, lamps, bus stop, playground, sport grounds, fences.
#include "models/models.h"
#include <cmath>

namespace models {
using gfx::Mat;

static float rnd(unsigned& s) { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; }

void tree(MeshBuilder& mb, float s, unsigned seed) {
    mb.mat(Mat::Wood);
    mb.cylinder({0, 1.5f * s, 0}, 0.16f * s, 0.26f * s, 3 * s, hex(0x6a5040), 8, false);
    mb.mat(Mat::Foliage);
    const unsigned cols[3] = {0x9fc08e, 0xb0cf98, 0x8fb47e};
    for (int i = 0; i < 6; i++) {
        float r = (1.3f + rnd(seed) * 0.7f) * s;
        Vector3 c = {(rnd(seed) - 0.5f) * 2.2f * s, (3.2f + rnd(seed) * 1.8f) * s, (rnd(seed) - 0.5f) * 2.2f * s};
        mb.push();
        mb.translate(c.x, c.y, c.z);
        mb.scale(1, 0.85f, 1);
        mb.sphere({0, 0, 0}, r, hex(cols[i % 3]), 5, 8);
        mb.pop();
    }
}

void bench(MeshBuilder& mb) {
    mb.mat(Mat::Wood);
    mb.box({0, 0.49f, 0}, {2.0f, 0.08f, 0.5f}, hex(0xa07a50));
    mb.box({0, 0.775f, -0.25f}, {2.0f, 0.45f, 0.08f}, hex(0xa07a50));
    mb.mat(Mat::PaintedMetal);
    for (float x : {-0.9f, 0.9f}) mb.box({x, 0.225f, 0}, {0.08f, 0.45f, 0.08f}, hex(0x333333));
}

void streetLamp(MeshBuilder& mb, float side) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 3, 0}, {0.18f, 6, 0.18f}, hex(0x2d3036));
    mb.box({0, 6, -side * 0.8f}, {0.14f, 0.14f, 1.6f}, hex(0x2d3036));
    mb.mat(Mat::Emissive);
    mb.box({0, 5.9f, -side * 1.6f}, {0.5f, 0.16f, 0.3f}, hex(0xfff0c0));
}

void busStop(MeshBuilder& mb) {
    mb.mat(Mat::PaintedMetal);
    for (float x : {-1.4f, 1.4f}) mb.box({x, 1.2f, 0}, {0.1f, 2.4f, 0.1f}, hex(0x445566));
    mb.box({0, 2.45f, 0}, {3.2f, 0.1f, 1.4f}, hex(0x3a6a9a));
    mb.mat(Mat::Glass);
    mb.box({0, 1.5f, -0.6f}, {3.0f, 1.6f, 0.05f}, hex(0x9ec3d8, 120));
    mb.push();
    mb.translate(0, 0, -0.3f);
    bench(mb);
    mb.pop();
}

void trashBin(MeshBuilder& mb) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 0.6f, 0}, {1.8f, 1.2f, 1.1f}, hex(0x2f5a3a));
    mb.box({0, 1.26f, 0}, {1.8f, 0.12f, 1.2f}, hex(0x244a2e));
}

void playground(MeshBuilder& mb) {
    mb.mat(Mat::Dirt);
    mb.box({0, 0.025f, 0}, {20, 0.05f, 16}, hex(0xc89a6a));
    // swings
    mb.mat(Mat::PaintedMetal);
    for (float s : {-1.2f, 1.2f}) {
        mb.box({-6 + s, 1.1f, -0.5f}, {0.08f, 2.2f, 0.08f}, hex(0x3a5a8a));
        mb.box({-6 + s, 1.1f, 0.5f}, {0.08f, 2.2f, 0.08f}, hex(0x3a5a8a));
    }
    mb.box({-6, 2.2f, 0}, {2.6f, 0.08f, 0.08f}, hex(0x3a5a8a));
    for (float s : {-0.5f, 0.5f}) {
        mb.box({-6 + s, 1.4f, 0}, {0.02f, 1.6f, 0.02f}, hex(0x888888));
        mb.box({-6 + s, 0.55f, 0}, {0.4f, 0.05f, 0.25f}, hex(0xccaa33));
    }
    // slide
    mb.box({5, 1.4f, -1.4f}, {0.9f, 0.08f, 0.9f}, hex(0xd03030));
    mb.push();
    mb.translate(5, 0.7f, 0.1f);
    mb.rotateX(0.55f);
    mb.box({0, 0, 0}, {0.7f, 0.06f, 2.6f}, hex(0xd8d8d8));
    mb.pop();
    for (float x : {4.6f, 5.4f}) mb.box({x, 0.7f, -1.7f}, {0.08f, 1.4f, 0.08f}, hex(0x555555));
    // sandbox
    mb.mat(Mat::Wood);
    mb.box({0, 0.125f, 4}, {2.6f, 0.25f, 2.6f}, hex(0xb08a5a));
    mb.mat(Mat::Dirt);
    mb.box({0, 0.135f, 4}, {2.3f, 0.27f, 2.3f}, hex(0xf0dca0));
}

void sportsField(MeshBuilder& mb) {
    mb.mat(Mat::Grass);
    mb.box({0, 0.02f, 0}, {40, 0.04f, 16}, hex(0xa8d898));
    mb.mat(Mat::Plain);
    Color w = hex(0xeeeeee);
    mb.box({0, 0.045f, 0}, {0.2f, 0.01f, 16}, w);
    mb.box({0, 0.045f, -7.9f}, {40, 0.01f, 0.2f}, w);
    mb.box({0, 0.045f, 7.9f}, {40, 0.01f, 0.2f}, w);
    for (float s : {-1.0f, 1.0f}) {
        float gx = s * 19.5f;
        mb.box({s * 19.9f, 0.045f, 0}, {0.2f, 0.01f, 16}, w);
        mb.box({gx, 1.2f, -1.8f}, {0.1f, 2.4f, 0.1f}, w);
        mb.box({gx, 1.2f, 1.8f}, {0.1f, 2.4f, 0.1f}, w);
        mb.box({gx, 2.4f, 0}, {0.1f, 0.1f, 3.7f}, w);
    }
}

void basketballCourt(MeshBuilder& mb) {
    mb.mat(Mat::Asphalt);
    mb.box({0, 0.02f, 0}, {24, 0.04f, 22}, hex(0x9ab0c8));
    mb.mat(Mat::Plain);
    mb.box({0, 0.045f, 0}, {0.2f, 0.01f, 22}, hex(0xeeeeee));
    for (float s : {-1.0f, 1.0f}) {
        float gx = s * 11;
        mb.mat(Mat::PaintedMetal);
        mb.box({gx, 1.6f, 0}, {0.12f, 3.2f, 0.12f}, hex(0x555555));
        mb.box({gx - s * 0.2f, 2.7f, 0}, {0.08f, 1.0f, 1.6f}, hex(0xeeeeee));
        mb.push();
        mb.translate(gx - s * 0.55f, 3.0f, 0);
        mb.rotateX(1.5708f);
        mb.torus({0, 0, 0}, 0.25f, 0.025f, hex(0xff6a2a), 6, 14);
        mb.pop();
    }
}

void fenceSegment(MeshBuilder& mb, float len, Color col) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 0.9f, 0}, {len, 0.06f, 0.06f}, col);
    mb.box({0, 0.3f, 0}, {len, 0.06f, 0.06f}, col);
    for (float x = -len / 2; x <= len / 2 + 0.01f; x += 0.25f) mb.box({x, 0.55f, 0}, {0.03f, 1.1f, 0.03f}, col);
}

void hedge(MeshBuilder& mb, float len) {
    mb.mat(Mat::Foliage);
    mb.box({0, 0.5f, 0}, {len, 1.0f, 0.9f}, hex(0x8fb47e));
}

}  // namespace models

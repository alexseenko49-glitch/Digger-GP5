// Cars and buses.
#include "models/models.h"

namespace models {
using gfx::Mat;

void carBody(MeshBuilder& mb, Color paint) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 0.65f, 0}, {4.3f, 0.75f, 1.8f}, paint);
    mb.box({-0.2f, 1.64f, 0}, {2.1f, 0.06f, 1.5f}, paint);
    // pillars
    for (float x : {-1.2f, 0.8f})
        for (float z : {-0.75f, 0.75f}) mb.box({x, 1.33f, z}, {0.08f, 0.6f, 0.06f}, paint);
    mb.mat(Mat::Glass);
    mb.box({-0.2f, 1.33f, 0}, {2.3f, 0.6f, 1.6f}, hex(0x1a2530, 200));
    // bumpers, lights
    mb.mat(Mat::Plain);
    mb.box({2.17f, 0.45f, 0}, {0.08f, 0.2f, 1.82f}, hex(0x222222));
    mb.box({-2.17f, 0.45f, 0}, {0.08f, 0.2f, 1.82f}, hex(0x222222));
    mb.mat(Mat::Emissive);
    for (float z : {-0.65f, 0.65f}) {
        mb.box({2.16f, 0.75f, z}, {0.04f, 0.16f, 0.32f}, hex(0xfff6d8));
        mb.box({-2.16f, 0.75f, z}, {0.04f, 0.14f, 0.3f}, hex(0x7a1010));
    }
}

void wheel(MeshBuilder& mb) {
    mb.mat(Mat::Plain);
    mb.push();
    mb.rotateX(1.5708f);
    mb.cylinder({0, 0, 0}, 0.36f, 0.36f, 0.25f, hex(0x111111), 14);
    mb.cylinder({0, 0, 0}, 0.2f, 0.2f, 0.27f, hex(0x9a9a9a), 10);
    mb.pop();
}

void car(MeshBuilder& mb, Color paint) {
    carBody(mb, paint);
    for (float x : {-1.4f, 1.4f})
        for (float z : {-0.85f, 0.85f}) {
            mb.push();
            mb.translate(x, 0.36f, z);
            wheel(mb);
            mb.pop();
        }
}

void bus(MeshBuilder& mb, Color paint) {
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 1.7f, 0}, {11, 2.8f, 2.5f}, paint);
    mb.mat(Mat::Glass);
    mb.box({0, 2.2f, 0}, {10.4f, 1.0f, 2.52f}, hex(0x1a2530, 220));
    for (float x : {-3.5f, 3.5f})
        for (float z : {-1.0f, 1.0f}) {
            mb.push();
            mb.translate(x, 0.45f, z * 1.1f);
            mb.scale(1.2f);
            wheel(mb);
            mb.pop();
        }
}

}  // namespace models

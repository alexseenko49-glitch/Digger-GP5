// Residents, shop clerks, grannies, police, diggers (port of the original person()).
#include "models/models.h"
#include <cmath>

namespace models {
using gfx::Mat;

static const Color kSkin = {227, 184, 150, 255};

PersonModel buildPerson(const PersonStyle& st) {
    PersonModel pm;
    MeshBuilder mb;
    mb.mat(Mat::Fabric);
    const bool sit = st.sitting, gr = st.granny;
    const float y0 = sit ? 0.62f : 0.95f, H = gr ? 0.46f : 0.6f, hy = y0 + H + 0.18f;
    const Color cl = st.shirt, pn = gr ? hex(0x4a3a4a) : st.pants;

    if (sit) {
        for (float q : {-1.0f, 1.0f}) {
            mb.cylinder({q * 0.1f, 0.27f, 0.4f}, 0.055f, 0.055f, 0.5f, hex(0x8a8a8a), 10);
            mb.box({q * 0.1f, 0.04f, 0.46f}, {0.11f, 0.07f, 0.2f}, hex(0x2a1a12));
        }
        mb.cylinder({0, 0.72f, 0.02f}, 0.2f, 0.27f, 0.3f, pn, 12);
        mb.box({0, 0.66f, 0.22f}, {0.4f, 0.12f, 0.42f}, pn);
        pm.hasLegs = false;
    }
    // torso + shoulders
    mb.push();
    mb.translate(0, y0 + H / 2, 0);
    mb.scale(1, 1, 0.7f);
    mb.cylinder({0, 0, 0}, 0.2f, 0.18f, H, cl, 12);
    mb.pop();
    mb.push();
    mb.translate(0, y0 + H - 0.03f, 0);
    mb.scale(1, 0.45f, 0.7f);
    mb.sphere({0, 0, 0}, 0.2f, cl, 6, 12);
    mb.pop();
    if (sit) {
        for (float q : {-1.0f, 1.0f}) {
            mb.push();
            mb.translate(q * 0.22f, y0 + H - 0.16f, 0.15f);
            mb.rotateX(-0.9f);
            mb.cylinder({0, 0, 0}, 0.045f, 0.045f, 0.4f, cl, 8);
            mb.pop();
            mb.sphere({q * 0.2f, y0 + H - 0.29f, 0.31f}, 0.045f, kSkin, 5, 8);
        }
    }
    if (gr) {   // cane
        mb.mat(Mat::Wood);
        mb.cylinder({0.2f, 0.45f, 0.33f}, 0.012f, 0.012f, 0.9f, hex(0x5a3a1e), 6);
        mb.mat(Mat::Fabric);
    }
    // neck + head
    mb.mat(Mat::Plain);
    mb.cylinder({0, y0 + H + 0.04f, 0}, 0.05f, 0.05f, 0.1f, kSkin, 8);
    mb.push();
    mb.translate(0, hy, 0);
    mb.scale(0.92f, 1.08f, 0.95f);
    mb.sphere({0, 0, 0}, 0.13f, kSkin, 8, 12);
    mb.pop();
    for (float q : {-1.0f, 1.0f}) {
        mb.sphere({q * 0.045f, hy + 0.02f, 0.12f}, 0.017f, hex(0x151515), 4, 6);
        mb.push();
        mb.translate(q * 0.125f, hy, 0);
        mb.scale(0.5f, 1, 1);
        mb.sphere({0, 0, 0}, 0.03f, kSkin, 4, 6);
        mb.pop();
        if (gr) mb.torus({q * 0.045f, hy + 0.02f, 0.125f}, 0.036f, 0.004f, hex(0x333333), 4, 10);
    }
    mb.sphere({0, hy - 0.02f, 0.13f}, 0.025f, hex(0xd9a888), 4, 6);
    mb.box({0, hy - 0.06f, 0.118f}, {0.05f, 0.01f, 0.01f}, hex(0x8a3a3a));
    // hair / headscarf / cap
    mb.mat(Mat::Fabric);
    if (gr) {
        const unsigned scarves[4] = {0xb03a3a, 0x3a5a9a, 0xc8a030, 0x7a7a7a};
        Color scf = hex(scarves[(unsigned)(st.shirt.r + st.shirt.g) % 4]);
        mb.sphereCap({0, hy + 0.01f, -0.005f}, 0.14f, scf, 0, PI * 0.6f, 5, 12);
        mb.sphere({0, hy - 0.115f, 0.08f}, 0.045f, scf, 4, 6);
    } else if (st.female) {
        mb.sphereCap({0, hy + 0.01f, -0.01f}, 0.138f, hex(0x4a2a14), 0, PI * 0.4f, 4, 12);
        mb.push();
        mb.translate(0, hy - 0.06f, -0.06f);
        mb.scale(0.9f, 1.4f, 0.8f);
        mb.sphere({0, 0, 0}, 0.13f, hex(0x4a2a14), 6, 10);
        mb.pop();
    } else if (st.cop) {
        mb.cylinder({0, hy + 0.13f, 0}, 0.14f, 0.155f, 0.1f, hex(0x14243f), 12);
        mb.box({0, hy + 0.06f, 0.15f}, {0.2f, 0.02f, 0.12f}, hex(0x14243f));
    } else {
        mb.sphereCap({0, hy + 0.01f, 0}, 0.145f, st.digger ? hex(0x3a3a2a) : cl, 0, PI * 0.4f, 4, 12);
        mb.box({0, hy + 0.065f, 0.15f}, {0.2f, 0.015f, 0.12f}, st.digger ? hex(0x3a3a2a) : cl);
    }
    if (!gr && !sit) mb.box({0.08f, y0 + H - 0.15f, 0.135f}, {0.09f, 0.045f, 0.01f}, hex(0xffffff));   // badge
    pm.body = mb.build();

    if (!sit) {
        for (int side = 0; side < 2; side++) {
            MeshBuilder lb;
            lb.mat(Mat::Fabric);
            lb.cylinder({0, -0.43f, 0}, 0.075f, 0.07f, 0.9f, pn, 10);
            lb.mat(Mat::Plain);
            lb.box({0, -0.86f, 0.05f}, {0.12f, 0.07f, 0.26f}, hex(0x1a1a1a));
            (side ? pm.legR : pm.legL) = lb.build();
        }
    }
    for (int side = 0; side < 2; side++) {
        if (sit) break;
        MeshBuilder ab;
        ab.mat(Mat::Fabric);
        ab.cylinder({0, -0.25f, 0}, 0.05f, 0.055f, 0.5f, cl, 8);
        ab.mat(Mat::Plain);
        ab.sphere({0, -0.52f, 0}, 0.05f, kSkin, 4, 8);
        if (st.digger && side == 1) ab.box({0, -0.55f, 0.2f}, {0.03f, 0.03f, 0.35f}, hex(0xcccccc));   // knife/flashlight
        (side ? pm.armR : pm.armL) = ab.build();
    }
    pm.hipL = {-0.1f, 0.9f, 0};
    pm.hipR = {0.1f, 0.9f, 0};
    pm.shoulderL = {-0.25f, y0 + H - 0.05f, 0};
    pm.shoulderR = {0.25f, y0 + H - 0.05f, 0};
    return pm;
}

}  // namespace models

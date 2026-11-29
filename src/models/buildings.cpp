// Buildings: panel blocks, shop pavilions, shelter entrances, garages, hospital.
#include "models/models.h"
#include "tex/texgen.h"
#include <cmath>

namespace models {
using gfx::Mat;

void panelBlock(MeshBuilder& mb, float w, float h, float d, Color wall, bool entrance, unsigned seed) {
    // core volume (plaster ends)
    mb.mat(Mat::Plaster);
    mb.box({0, h / 2, 0}, {w, h, d}, wall);
    // facade panels with windows on both long sides
    mb.mat(Mat::PanelFacade);
    float e = 0.02f, x0 = -w / 2, x1 = w / 2, y0 = 1.2f, y1 = h;
    Color fc = wall;
    mb.quad({x0, y0, d / 2 + e}, {x1, y0, d / 2 + e}, {x1, y1, d / 2 + e}, {x0, y1, d / 2 + e}, fc);
    mb.quad({x1, y0, -d / 2 - e}, {x0, y0, -d / 2 - e}, {x0, y1, -d / 2 - e}, {x1, y1, -d / 2 - e}, fc);
    // plinth, cornice, roof
    mb.mat(Mat::Concrete);
    mb.box({0, 0.6f, 0}, {w + 0.2f, 1.2f, d + 0.1f}, hex(0x6e6a62));
    mb.box({0, h + 0.3f, 0}, {w + 0.8f, 0.6f, d + 0.8f}, hex(0x7a756c));
    mb.mat(Mat::Roof);
    mb.box({0, h + 0.62f, 0}, {w + 0.4f, 0.05f, d + 0.4f}, WHITE);
    // balconies on the back side
    mb.mat(Mat::Concrete);
    for (int fl = 1; fl < (int)(h / 3); fl++)
        for (int b = 0; b < 3; b++) {
            float bx = -w / 2 + w * (b + 0.5f) / 3 + ((seed >> b) & 1 ? 1.2f : -1.2f);
            mb.box({bx, fl * 3.0f + 0.2f, -d / 2 - 0.6f}, {2.4f, 0.15f, 1.2f}, hex(0x9a958a));
            mb.box({bx, fl * 3.0f + 0.75f, -d / 2 - 1.15f}, {2.4f, 1.0f, 0.08f}, hex(0x8a857a));
        }
    if (entrance) {
        // canopy + door + steps
        mb.box({0, 3.5f, d / 2 + 0.9f}, {4.4f, 0.2f, 2.0f}, hex(0x5a5750));
        mb.box({0, 0.1f, d / 2 + 0.8f}, {3.0f, 0.2f, 1.6f}, hex(0x8a8a84));
        mb.mat(Mat::PaintedMetal);
        mb.box({0, 1.4f, d / 2 + 0.1f}, {2.4f, 2.8f, 0.2f}, hex(0x3b2a1e));
        mb.mat(Mat::Plain);
        mb.box({0.8f, 1.3f, d / 2 + 0.22f}, {0.08f, 0.3f, 0.06f}, hex(0xcccccc));
        mb.box({-0.9f, 1.5f, d / 2 + 0.22f}, {0.2f, 0.3f, 0.04f}, hex(0x222222));   // intercom
    }
}

void shopBuilding(MeshBuilder& mb, const std::string& name, Color body, Color awning, unsigned seed) {
    const float W = 14, H = 6, D = 8;
    mb.mat(Mat::Plaster);
    mb.box({0, H / 2, 0}, {W, H, D}, body);
    mb.mat(Mat::Concrete);
    mb.box({0, 0.45f, 0}, {W + 0.3f, 0.9f, D + 0.3f}, hex(0x77736a));
    mb.box({0, H + 0.2f, 0}, {W + 0.9f, 0.45f, D + 0.9f}, hex(0x2a2824));
    float fz = D / 2 + 0.15f;
    Color fr = hex(0xd8d2c4);
    mb.mat(Mat::PaintedMetal);
    for (float q : {-6.8f, 6.8f}) mb.box({q, 2.8f, fz}, {0.5f, 5.6f, 0.5f}, fr);
    // sign board
    mb.mat(Mat::Plain);
    mb.box({0, 5.05f, fz}, {9.4f, 1.9f, 0.35f}, hex(0x15130f));
    mb.mat(tex::signMaterial(name, Color{28, 26, 22, 255}, Color{255, 204, 0, 255}, 704, 128, true));
    mb.boxLabel({0, 5.05f, fz + 0.2f}, {8.8f, 1.5f, 0.05f}, WHITE);
    // shop windows with goods silhouettes
    for (float s : {-4.2f, 4.2f}) {
        mb.mat(Mat::PaintedMetal);
        mb.box({s, 3.2f, fz}, {3.8f, 0.22f, 0.2f}, fr);
        mb.box({s, 0.85f, fz}, {4.0f, 0.28f, 0.32f}, fr);
        for (float q : {-1.9f, 1.9f}) mb.box({s + q, 2.0f, fz}, {0.2f, 2.4f, 0.2f}, fr);
        mb.mat(Mat::Plain);
        mb.box({s, 2.0f, fz - 0.08f}, {3.4f, 2.0f, 0.05f}, hex(0xc89a5a));
        unsigned r = seed * 31 + (s > 0 ? 7 : 3);
        for (int row = 0; row < 3; row++)
            for (int i = 0; i < 9; i++) {
                r = r * 1103515245u + 12345u;
                float hgt = 0.12f + ((r >> 8) % 10) * 0.012f;
                Color cc = hex(0x4a6a8a + ((r >> 4) & 0x7f7f7f));
                mb.box({s - 1.5f + i * 0.37f, 1.25f + row * 0.6f + hgt / 2, fz - 0.03f}, {0.22f, hgt, 0.04f}, cc);
            }
        mb.mat(Mat::Glass);
        mb.box({s, 2.0f, fz + 0.05f}, {3.4f, 2.0f, 0.04f}, hex(0x9ec3d8, 110));
    }
    // door frame and door (the door itself is interactable in game; drawn here)
    mb.mat(Mat::PaintedMetal);
    for (float q : {-1.3f, 1.3f}) mb.box({q, 1.6f, fz}, {0.2f, 3.2f, 0.3f}, fr);
    mb.box({0, 3.1f, fz}, {2.8f, 0.2f, 0.3f}, fr);
    mb.mat(Mat::Wood);
    mb.box({0, 1.5f, fz}, {2.4f, 3.0f, 0.2f}, hex(0x6a5040));
    mb.mat(Mat::Glass);
    mb.box({0, 2.05f, fz + 0.12f}, {1.7f, 1.3f, 0.05f}, hex(0x9ec3d8, 110));
    mb.mat(tex::signMaterial("ОТКРЫТО", Color{34, 34, 34, 255}, Color{102, 255, 102, 255}, 256, 80, true));
    mb.boxLabel({-0.55f, 1.05f, fz + 0.14f}, {0.8f, 0.26f, 0.03f}, WHITE);
    // awning (striped)
    mb.mat(Mat::Fabric);
    mb.push();
    mb.translate(0, 3.9f, fz + 1.0f);
    mb.rotateX(0.28f);
    for (int i = 0; i < 8; i++) mb.box({-W / 2 + 0.2f + (i + 0.5f) * (W - 0.4f) / 8, 0, 0}, {(W - 0.4f) / 8, 0.1f, 2.0f}, (i % 2) ? hex(0xf2ecdf) : awning);
    mb.pop();
    // forecourt + planters
    mb.mat(Mat::Sidewalk);
    mb.box({0, 0.05f, fz + 1.55f}, {W + 0.6f, 0.1f, 3.2f}, WHITE);
    for (float q : {-2.3f, 2.3f}) {
        mb.mat(Mat::Concrete);
        mb.box({q, 0.375f, fz + 0.55f}, {0.5f, 0.55f, 0.5f}, hex(0x9a5a3a));
        mb.mat(Mat::Foliage);
        mb.sphere({q, 1.05f, fz + 0.55f}, 0.36f, hex(0x6fa06a), 6, 10);
        mb.sphere({q + 0.12f, 1.35f, fz + 0.55f}, 0.24f, hex(0x7fb074), 6, 10);
    }
}

void shelterEntrance(MeshBuilder& mb, float w, float h, Color body) {
    mb.mat(Mat::Concrete);
    mb.box({0, h / 2, 0}, {w, h, 3.2f}, body);
    mb.box({0, h + 0.1f, 0}, {w + 0.3f, 0.2f, 3.5f}, hex(0x8c8c8c));
    // hatch opening (black) on +Z, with rusty frame
    mb.mat(Mat::Plain);
    mb.box({0, 0.8f, 1.62f}, {2.8f, 1.6f, 0.06f}, hex(0x050505));
    mb.mat(Mat::RustMetal);
    mb.box({0, 0.12f, 1.8f}, {2.8f, 0.12f, 0.14f}, hex(0x6b3a1e));
    mb.box({0, 1.55f, 1.8f}, {2.8f, 0.12f, 0.14f}, hex(0x6b3a1e));
    // civil defence sign
    mb.mat(tex::signMaterial("ГО", Color{232, 116, 26, 255}, Color{29, 79, 156, 255}, 128, 128, false));
    mb.boxLabel({w / 2 - 0.6f, h - 0.6f, 1.62f}, {0.6f, 0.6f, 0.03f}, WHITE);
}

void garage(MeshBuilder& mb, Color body, Color door) {
    mb.mat(Mat::Concrete);
    mb.box({0, 1.5f, 0}, {5.5f, 3.0f, 4.0f}, body);
    mb.mat(Mat::Roof);
    mb.box({0, 3.05f, 0.1f}, {5.7f, 0.1f, 4.3f}, WHITE);
    mb.mat(Mat::RustMetal);
    mb.box({0, 1.2f, 2.03f}, {4.2f, 2.4f, 0.08f}, door);
    mb.mat(Mat::Plain);
    mb.box({0, 1.2f, 2.08f}, {0.05f, 2.3f, 0.02f}, hex(0x222222));
}

void hospitalBuilding(MeshBuilder& mb) {
    mb.mat(Mat::Plaster);
    mb.box({0, 3, 0}, {14, 6, 8}, hex(0xe6e6e6));
    mb.mat(Mat::Concrete);
    mb.box({0, 6.2f, 0}, {14.3f, 0.5f, 8.3f}, hex(0x999999));
    mb.mat(Mat::Plain);
    mb.box({0, 4.7f, 4.1f}, {2.6f, 0.6f, 0.1f}, hex(0xcc2222));
    mb.box({0, 4.7f, 4.1f}, {0.6f, 2.6f, 0.1f}, hex(0xcc2222));
    mb.mat(tex::signMaterial("БОЛЬНИЦА", Color{238, 238, 238, 255}, Color{204, 34, 34, 255}, 256, 64, false));
    mb.boxLabel({0, 3.3f, 4.1f}, {5, 1, 0.1f}, WHITE);
    mb.mat(Mat::PaintedMetal);
    mb.box({0, 1.1f, 4.08f}, {1.4f, 2.2f, 0.15f}, hex(0x9a2a2a));
    mb.mat(Mat::Glass);
    for (float x : {-4.5f, 4.5f}) mb.box({x, 2.6f, 4.05f}, {3.0f, 1.6f, 0.05f}, hex(0x9ec3d8, 120));
}

}  // namespace models

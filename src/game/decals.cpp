// Decals (graffiti, Soviet civil-defence posters, leaks, cracks, soot) from tex::decalMaterial,
// placed as thin transparent cards 1.5 cm off walls, deterministically per world seed:
// graffiti on garage backs / block end walls / stairwell / rarely in shelters, posters in the
// stairwell and in shelters (ГО poster by the ladder and in the technical room), leaks, cracks
// and soot on shelter corridor walls and ceilings.
#include "game/game.h"
#include "models/models.h"
#include "raymath.h"
#include "tex/texgen.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace game {

static constexpr float kOff = 0.015f;   // gap to the wall (no z-fighting)

// unit card facing +Z, UV 0..1 like MeshBuilder::boxLabel's front face
static const gfx::MeshSet& decalCard(tex::Decal kind, unsigned variant) {
    char key[48];
    snprintf(key, sizeof key, "game_decal_%d_%u", (int)kind, variant);
    return models::cached(key, [kind, variant](models::MeshBuilder& mb) {
        mb.mat(tex::decalMaterial(kind, variant));
        mb.quadUV({-0.5f, -0.5f, 0}, {0.5f, -0.5f, 0}, {0.5f, 0.5f, 0}, {-0.5f, 0.5f, 0}, WHITE, {0, 0}, {1, 1});
    });
}

// facing: direction the decal looks at (wall normal): 0 = +Z, 1 = +X, 2 = -Z, 3 = -X, 4 = down (ceiling)
static void put(Game& g, const std::string& zone, tex::Decal kind, unsigned variant, Vector3 p, float w, float h, int facing, float roll = 0) {
    Matrix m = MatrixMultiply(MatrixScale(w, h, 1), MatrixRotateZ(roll));
    if (facing == 4) m = MatrixMultiply(m, MatrixRotateX(PI / 2));
    else m = MatrixMultiply(m, MatrixRotateY(facing * PI / 2));
    m = MatrixMultiply(m, MatrixTranslate(p.x, p.y, p.z));
    g.world.addProp(zone, &decalCard(kind, variant), m);
}

void Game::placeDecals() {
    std::mt19937 r(seed * 2246822519u + 4242u);
    auto u = [&]() { return std::uniform_real_distribution<float>(0, 1)(r); };
    auto vi = [&](int n) { return (unsigned)std::uniform_int_distribution<int>(0, n - 1)(r); };
    using tex::Decal;

    // ---- city: graffiti on the backs of the garages (wall face z = -54, looking -Z)
    int gi[6] = {0, 1, 2, 3, 4, 5};
    std::shuffle(gi, gi + 6, r);
    for (int k = 0; k < 3; k++)
        put(*this, "out", Decal::Graffiti, vi(8), {60 + gi[k] * 6.0f + (u() - 0.5f) * 1.2f, 1.1f + u() * 0.4f, -54 - kOff}, 2.6f, 1.3f, 2);
    // block end walls (x ± 9, looking ±X): graffiti low, sometimes a «missing person» poster
    const std::pair<float, std::vector<float>> rows[3] = {{-32.f, {-120, -95, -70, -45, -20, 5, 30, 55, 80, 105}},
                                                         {-70.f, {-110, -60, -10, 40, 90}}, {70.f, {-100, -50, 0, 50, 100}}};
    for (auto& [zr, xs] : rows)
        for (float bx : xs) {
            if (u() > 0.4f) continue;
            int side = u() < 0.5f ? -1 : 1;
            float z = zr + (u() - 0.5f) * 5;
            // graffiti on the plinth (it sticks out 7 cm), posters on the wall just above it
            if (u() < 0.75f) put(*this, "out", Decal::Graffiti, vi(8), {bx + side * (9.07f + kOff), 0.62f, z}, 2.2f, 1.1f, side > 0 ? 1 : 3);
            else put(*this, "out", Decal::Poster, 1 + vi(3), {bx + side * (9 + kOff), 1.78f, z}, 0.6f, 0.82f, side > 0 ? 1 : 3);
        }

    // ---- stairwell (walls x = 147.2 / 152.8): ГО poster by the street door, ads, a tag, a crack
    put(*this, "sw", Decal::Poster, 0, {147.2f + kOff, 302.25f, -7.4f}, 0.62f, 0.85f, 1);
    put(*this, "sw", Decal::Poster, 2, {152.8f - kOff, 301.95f, -7.6f}, 0.5f, 0.69f, 3, 0.04f);
    put(*this, "sw", Decal::Graffiti, vi(8), {147.2f + kOff, 305.6f, 6.5f}, 2.2f, 1.1f, 1);
    put(*this, "sw", Decal::Crack, vi(4), {152.8f - kOff, 303.4f, 1.5f}, 1.4f, 1.4f, 3);
    put(*this, "sw", Decal::Leak, vi(4), {147.2f + kOff, 306.9f, 9.5f}, 1.2f, 1.6f, 1);

    // ---- shelters
    constexpr float UY = -50;
    for (auto& S : shelters) {
        Zone* z = world.zone(S.zone);
        if (!z) continue;
        float x0 = z->bounds.x0, x1 = z->bounds.x1;
        float zN = S.z + 0.2f + kOff, zS = S.z + 5.8f - kOff;   // corridor wall faces
        auto nearDoor = [&](float x, char side) {
            for (auto& rm : S.rooms)
                if (rm.side == side && std::fabs(x - (rm.x0 + rm.x1) / 2) < 1.9f) return true;
            return std::fabs(x - S.x) < 2.4f;   // ladder + exit sign
        };
        // civil-defence poster next to the ladder (north corridor wall)
        for (float dx : {2.6f, -2.6f, 3.4f, -3.4f})
            if (!nearDoor(S.x + dx, 'N') || std::fabs(dx) < 3) {
                put(*this, S.zone, Decal::Poster, 0, {S.x + dx, UY + 1.7f, zN}, 0.62f, 0.85f, 0);
                break;
            }
        // ГО poster in the technical room, on the side wall near the FVU
        for (auto& rm : S.rooms)
            if (rm.type == "tech") {
                float wz = rm.side == 'N' ? rm.z0 + 2.2f : rm.z1 - 2.2f;
                put(*this, S.zone, Decal::Poster, 0, {rm.x0 + 0.2f + kOff, UY + 1.8f, wz}, 0.62f, 0.85f, 1);
            }
        // leaks, cracks, soot along the corridor walls, more in dangerous shelters
        int n = 6 + S.tier * 2;
        for (int k = 0; k < n; k++) {
            char side = u() < 0.5f ? 'N' : 'S';
            float x = x0 + 1.5f + u() * (x1 - x0 - 3);
            if (nearDoor(x, side)) continue;
            float wz = side == 'N' ? zN : zS;
            int face = side == 'N' ? 0 : 2;
            float q = u();
            if (q < 0.4f) put(*this, S.zone, Decal::Leak, vi(4), {x, UY + 2.6f, wz}, 1.1f + u() * 0.5f, 1.8f, face);
            else if (q < 0.7f) put(*this, S.zone, Decal::Crack, vi(4), {x, UY + 0.9f + u() * 2, wz}, 1.0f + u() * 0.6f, 1.0f + u() * 0.6f, face, u() * 6.28f);
            else put(*this, S.zone, Decal::Soot, vi(4), {x, UY + 3.0f, wz}, 1.6f, 1.6f, face);
        }
        // soot / leaks on the corridor ceiling (ceiling bottom at UY + 4)
        for (int k = 0; k < 3 + S.tier; k++) {
            float x = x0 + 2 + u() * (x1 - x0 - 4);
            put(*this, S.zone, u() < 0.5f ? Decal::Soot : Decal::Leak, vi(4), {x, UY + 4 - kOff, S.z + 1.5f + u() * 3}, 1.8f, 1.8f, 4, u() * 6.28f);
        }
        // a rival digger's tag in some shelters
        if (u() < 0.5f) {
            float x = x0 + 3 + u() * (x1 - x0 - 6);
            if (!nearDoor(x, 'S')) put(*this, S.zone, Decal::Graffiti, vi(8), {x, UY + 1.5f, zS}, 2.0f, 1.0f, 2);
        }
    }
}

}  // namespace game

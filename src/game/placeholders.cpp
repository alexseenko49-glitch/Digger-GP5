// Placeholder meshes for gameplay objects without a model in src/models (see placeholders.h).
#include "game/placeholders.h"
#include "gfx/material.h"
#include "models/models.h"
#include "raymath.h"
#include <cstdio>
#include <set>

namespace game {
using gfx::Mat;
using models::hex;
using models::MeshBuilder;

static gfx::MatId gasMaterial() {
    static gfx::MatId id = 0;
    static bool made = false;
    if (!made) {
        gfx::MaterialDesc d;
        d.transparent = true;
        d.unlit = true;
        d.doubleSided = true;
        d.castsShadow = false;
        id = gfx::addMaterial(d);
        made = true;
    }
    return id;
}

const gfx::MeshSet& ratMesh(bool big) {
    return models::cached(big ? "game_rat_big" : "game_rat", [big](MeshBuilder& mb) { models::rat(mb, big); });
}

const gfx::MeshSet& radBarrelMesh() {
    return models::cached("game_rad_barrel", [](MeshBuilder& mb) { models::radBarrel(mb); });
}

const gfx::MeshSet& gasCloudMesh(float w, float h, float d) {
    char key[64];
    snprintf(key, sizeof key, "game_gas_%.1f_%.1f_%.1f", w, h, d);
    return models::cached(key, [w, h, d](MeshBuilder& mb) {
        mb.mat(gasMaterial());
        // three stacked layers: dense near the floor, thin under the ceiling
        mb.box({0, h * 0.2f, 0}, {w, h * 0.4f, d}, Color{44, 82, 24, 46});
        mb.box({0, h * 0.55f, 0}, {w * 0.98f, h * 0.3f, d * 0.98f}, Color{48, 78, 28, 30});
        mb.box({0, h * 0.85f, 0}, {w * 0.96f, h * 0.3f, d * 0.96f}, Color{52, 74, 32, 18});
    });
}

const gfx::MeshSet& floodMesh(float w, float d) {
    char key[64];
    snprintf(key, sizeof key, "game_flood_%.1f_%.1f", w, d);
    return models::cached(key, [w, d](MeshBuilder& mb) { models::floodWater(mb, w, d); });
}

const gfx::MeshSet& noticeBoardMesh() {
    return models::cached("game_notice_board", [](MeshBuilder& mb) { models::noticeBoard(mb); });
}

static bool placeholderItem(MeshBuilder& mb, const std::string& n) {
    mb.mat(Mat::Plain);
    if (n == "Батарейки") {
        for (int s : {-1, 1}) {
            mb.cylinder({s * 0.035f, 0.07f, 0}, 0.032f, 0.032f, 0.12f, hex(0xd07018), 12);
            mb.cylinder({s * 0.035f, 0.025f, 0}, 0.033f, 0.033f, 0.04f, hex(0x202020), 12);
            mb.cylinder({s * 0.035f, 0.135f, 0}, 0.01f, 0.01f, 0.012f, hex(0xc0c0c0), 8);
        }
    } else if (n == "Бинт") {
        mb.push();
        mb.rotateZ(PI / 2);
        mb.cylinder({0.05f, 0, 0}, 0.05f, 0.05f, 0.09f, hex(0xf4f4ee), 14);
        mb.pop();
        mb.box({0.0f, 0.1f, 0.03f}, {0.08f, 0.002f, 0.06f}, hex(0xf4f4ee));
    } else if (n == "Антирад") {
        mb.box({0, 0.05f, 0}, {0.14f, 0.1f, 0.06f}, hex(0xf0f0f0));
        mb.box({0, 0.05f, 0.031f}, {0.14f, 0.025f, 0.002f}, hex(0xc02020));
        mb.box({0, 0.05f, 0.032f}, {0.025f, 0.06f, 0.002f}, hex(0xc02020));
    } else if (n == "Значок ГО" || n == "Золотой значок ГО") {
        bool gold = n.find("Золотой") != std::string::npos;
        mb.push();
        mb.rotateX(PI / 2);
        mb.cylinder({0, 0, 0}, 0.06f, 0.06f, 0.012f, gold ? hex(0xe8b830) : hex(0xe87418), 16);
        mb.pop();
        mb.triangle({0, 0.045f, 0.008f}, {-0.04f, -0.025f, 0.008f}, {0.04f, -0.025f, 0.008f}, hex(0x1d4f9c));
    } else if (n == "Талоны на еду") {
        for (int k = 0; k < 4; k++) mb.box({k * 0.004f, 0.005f + k * 0.006f, k * 0.003f}, {0.16f, 0.005f, 0.09f}, hex(k % 2 ? 0xd8c8a0 : 0xe0d4b0));
    } else if (n == "Советская открытка") {
        mb.box({0, 0.003f, 0}, {0.15f, 0.004f, 0.1f}, hex(0xf0e8d8));
        mb.box({-0.03f, 0.006f, 0}, {0.07f, 0.002f, 0.07f}, hex(0xc02828));
    } else if (n == "Армейская фляга") {
        mb.push();
        mb.scale(1, 1, 0.55f);
        mb.cylinder({0, 0.1f, 0}, 0.07f, 0.075f, 0.2f, hex(0x5a6a3a), 14);
        mb.pop();
        mb.cylinder({0, 0.22f, 0}, 0.02f, 0.02f, 0.04f, hex(0x9a9a9a), 8);
    } else if (n == "Плакат ГО") {
        mb.push();
        mb.rotateZ(PI / 2);
        mb.cylinder({0.03f, 0, 0}, 0.03f, 0.03f, 0.3f, hex(0xe0d8c0), 10);
        mb.pop();
        mb.box({0, 0.03f, 0}, {0.012f, 0.062f, 0.062f}, hex(0xc03020));
    } else if (n == "Фонарь «Жучок»") {
        mb.box({0, 0.05f, 0}, {0.08f, 0.1f, 0.05f}, hex(0x2a2a2a));
        mb.cylinder({0, 0.06f, 0.03f}, 0.025f, 0.025f, 0.01f, hex(0xf0f0c0), 10);
        mb.box({0.05f, 0.05f, 0}, {0.02f, 0.08f, 0.03f}, hex(0x606060));
    } else if (n == "Медаль «За отвагу»" ) {
        mb.box({0, 0.12f, 0}, {0.05f, 0.06f, 0.008f}, hex(0x7a8aa0));
        mb.push();
        mb.rotateX(PI / 2);
        mb.cylinder({0, 0, -0.06f}, 0.045f, 0.045f, 0.008f, hex(0xc8c8d0), 16);
        mb.pop();
    } else if (n == "Кассета с эфиром") {
        mb.box({0, 0.008f, 0}, {0.11f, 0.016f, 0.07f}, hex(0x1a1a1a));
        mb.box({0, 0.017f, 0}, {0.09f, 0.002f, 0.035f}, hex(0xe8e0c8));
    } else if (n == "Полевой телефон") {
        mb.box({0, 0.07f, 0}, {0.22f, 0.14f, 0.12f}, hex(0x4a5a3a));
        mb.push();
        mb.rotateZ(PI / 2);
        mb.cylinder({0.16f, 0, 0}, 0.02f, 0.02f, 0.2f, hex(0x1a1a1a), 8);
        mb.pop();
    } else if (n == "Карта тоннелей") {
        mb.box({0, 0.004f, 0}, {0.2f, 0.006f, 0.14f}, hex(0xe8dcb8));
        mb.box({0.02f, 0.008f, 0.01f}, {0.12f, 0.002f, 0.01f}, hex(0xb02020));
        mb.box({-0.03f, 0.008f, -0.02f}, {0.01f, 0.002f, 0.08f}, hex(0xb02020));
    } else if (n == "Дозиметр ДП-5") {
        mb.box({0, 0.06f, 0}, {0.2f, 0.12f, 0.12f}, hex(0x3a4a3a));
        mb.cylinder({0, 0.13f, 0.02f}, 0.03f, 0.03f, 0.02f, hex(0xe0e0d0), 12);
        mb.push();
        mb.rotateZ(PI / 2);
        mb.cylinder({0.03f, -0.18f, 0}, 0.02f, 0.02f, 0.16f, hex(0x707070), 8);
        mb.pop();
    } else {
        return false;
    }
    return true;
}

const gfx::MeshSet* gameItemModel(const std::string& name) {
    if (const gfx::MeshSet* ms = models::itemModel(name)) return ms;
    static const std::set<std::string> known = {"Батарейки", "Бинт", "Антирад", "Значок ГО", "Золотой значок ГО", "Талоны на еду",
                                                 "Советская открытка", "Армейская фляга", "Плакат ГО", "Фонарь «Жучок»", "Медаль «За отвагу»",
                                                 "Кассета с эфиром", "Полевой телефон", "Карта тоннелей", "Дозиметр ДП-5"};
    if (!known.count(name)) return nullptr;
    return &models::cached("game_item_" + name, [name](MeshBuilder& mb) { placeholderItem(mb, name); });
}

}  // namespace game

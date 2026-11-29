// gfx/meshset.h — a renderable object: one GPU mesh per material.
#pragma once
#include "gfx/material.h"
#include "raylib.h"
#include <vector>

namespace gfx {

struct MeshPart {
    Mesh mesh{};
    MatId mat = 0;
};

struct MeshSet {
    std::vector<MeshPart> parts;
    BoundingBox bounds{{0, 0, 0}, {0, 0, 0}};
    bool empty() const { return parts.empty(); }
    void unload();
};

}  // namespace gfx

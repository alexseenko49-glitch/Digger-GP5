// gfx/meshset.h — a renderable object: one GPU mesh per material.
#pragma once
#include "gfx/material.h"
#include "raylib.h"
#include <vector>

namespace gfx {

struct MeshPart {
    Mesh mesh{};
    MatId mat = 0;
    // Optional local-space bounds of this part (spatial chunks of big zone meshes, set by
    // models::MeshBuilder). When non-empty the renderer culls the part with it instead of the
    // whole set's bounds.
    BoundingBox bounds{{0, 0, 0}, {0, 0, 0}};
};

struct MeshSet {
    std::vector<MeshPart> parts;
    BoundingBox bounds{{0, 0, 0}, {0, 0, 0}};
    bool empty() const { return parts.empty(); }
    void unload();
};

}  // namespace gfx

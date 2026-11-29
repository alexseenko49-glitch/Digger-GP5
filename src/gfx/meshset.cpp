#include "gfx/meshset.h"

namespace gfx {

void MeshSet::unload() {
    for (auto& p : parts) UnloadMesh(p.mesh);
    parts.clear();
}

}  // namespace gfx

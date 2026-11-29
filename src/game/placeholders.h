// game/placeholders.h — simple stand-in meshes built inside src/game for gameplay objects that
// have no model in src/models yet (rats, new items, artifacts, hazard markers, the final bunker
// radio). The Models agent can replace them by adding real builders; gameItemModel() prefers
// models::itemModel() whenever it knows the item.
#pragma once
#include "gfx/meshset.h"
#include <string>

namespace game {

const gfx::MeshSet& ratMesh(bool big);
const gfx::MeshSet& radBarrelMesh();
const gfx::MeshSet& gasCloudMesh(float w, float h, float d);   // cached per size
const gfx::MeshSet& floodMesh(float w, float d);
const gfx::MeshSet& noticeBoardMesh();
// item model: models::itemModel() or a placeholder for items added by gameplay (nullptr if none)
const gfx::MeshSet* gameItemModel(const std::string& name);

}  // namespace game

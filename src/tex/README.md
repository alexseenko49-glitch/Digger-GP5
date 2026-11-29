# src/tex — procedural textures (owner: Texture agent)

CPU-generated `Image`s uploaded as textures (mipmaps, trilinear, repeat). No texture files
are shipped except the original's item icons and apartment picture.

| file | contents |
|---|---|
| `texgen.h` | public API: one function per material (`grain, brick, concrete, asphalt, sidewalk, grass, dirt, plaster, panelFacade, floorTiles, wallTiles, wood, parquet, rustMetal, paintedMetal, crateWood, fabric, roof, water, foliage`), `normalFromHeight()`, signs (`signMaterial(text,bg,fg,w,h)`, `crateLabelMaterial`, `fvuPanelMaterial`, `generatorPanelMaterial`, `blackboardMaterial`, `imageMaterial`), `upload()`, `buildLibrary()`. |
| `noise.h/.cpp` | `Rng` (xorshift), `hash2`, tileable `valueNoise`, `fbm`, colour helpers. |
| `tex_common.h` | internal pixel helpers (wrap-around put/get/blend/rect/ellipse/modulate/speckle). |
| `tex_building.cpp` | grain, brick, concrete, plaster, panel facade (alpha = lit-window mask), roof. |
| `tex_ground.cpp` | asphalt, sidewalk, grass, dirt, floor/wall tiles, water. |
| `tex_materials.cpp` | wood, parquet, rust/painted metal, crate boards, fabric, foliage, normal-from-height. |
| `signs.cpp` | text signs with the Cyrillic font (text passes through `core::tr`), machinery panels. Cached by key. |
| `library.cpp` | `buildLibrary()` registers every `gfx::Mat` with its uvScale (repeats per metre) and specular. |

Conventions: albedo maps of materials that are tinted by vertex colour (Grain, Plaster,
Concrete, PaintedMetal, Fabric, WallTiles) should stay light/neutral; "natural" materials
(Brick, Asphalt, Grass, Wood, Parquet, Tiles…) carry their own colour and are used with
WHITE vertex colour. `uvScale` must stay consistent with what `models/` expects
(1/3 for Grain mirrors the original's `uv * size / 3`).

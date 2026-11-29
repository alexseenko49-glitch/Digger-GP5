# src/gfx — renderer (owner: Graphics agent)

Forward PBR renderer on top of raylib 5.5 + rlgl. Shaders are GLSL bodies without `#version`;
`gfx::loadShader()` prepends `#version 330` (desktop GL 3.3) or `#version 300 es` + precision
(Android GLES 3.0), so write them in the common subset (in/out, `texture()`, `out vec4 finalColor`).

## Material slot contract (for src/tex and src/models)

Each `gfx::MaterialDesc` (see `material.h`) has three texture slots plus scalars. Every slot is
optional; the renderer binds a neutral default when `id == 0`.

| slot | texture unit / sampler | content | default when absent |
|---|---|---|---|
| `albedo` | 0 `texture0` | base colour RGB (sRGB-ish 8-bit, as authored). A = opacity for `transparent`, or the lit-window mask when `nightEmissive > 0`. Multiplied by vertex colour and draw tint, so neutral/light detail maps are fine. | white |
| `normal` | 1 `texNormal` | tangent-space normal map, **OpenGL convention (+Y/green = up in UV v direction)**, RGB = n·0.5+0.5. Use `tex::normalFromHeight()`. Tangent frame is reconstructed per pixel from screen-space derivatives of position and UV, so meshes need **no tangent attribute**; UV must not be degenerate on faces that use a normal map. | flat (128,128,255) |
| `orm` | 2 `texOrm` | **R = ambient occlusion, G = roughness, B = metallic** (linear, glTF ORM layout). Same UVs/tiling as albedo. When present, G/B are used directly and the `roughness`/`metallic` scalars are ignored. | AO 1, scalars |

Scalars:

| field | meaning | default |
|---|---|---|
| `roughness` | perceptual GGX roughness 0..1. `< 0` = legacy: derived from `shininess` (`materialRoughness()`). | -1 |
| `metallic` | 0 dielectric .. 1 metal (metal uses albedo as F0) | 0 |
| `normalScale` | normal-map strength multiplier (0 = off) | 1 |
| `aoStrength` | how much of ORM.R is applied (0..1) | 1 |
| `specular` | legacy; scales dielectric F0: `F0 = 0.04 * clamp(specular/0.08, 0.25, 2.5)` | 0.08 |
| `emissive` | constant self-illumination × albedo (HDR, may exceed 1 → bloom) | 0 |
| `nightEmissive` | warm emission × albedo.a × night (lit windows) | 0 |
| `transparent`, `unlit`, `doubleSided` | as before | false |
| `castsShadow` | rendered into the sun / flashlight shadow maps | true (false for Glass/Water/Emissive) |
| `wetable` | darkens and becomes glossy (sky reflections) while it rains — set on roads, pavements, roofs, concrete | true for Asphalt/Sidewalk/Concrete/Tiles/Roof/Dirt/Grain |
| `uvScale` | repeats per metre (mesh builders) | 1 |

Rules of thumb for texture authors: keep albedo free of baked lighting (AO goes into ORM.R);
roughness ~0.85–0.95 for concrete/plaster/asphalt, 0.5–0.7 for painted metal and tiles' grout,
0.15–0.3 for glazed tiles/varnish, 0.3–0.5 + metallic 1 for bare steel, rust ≈ roughness 0.8,
metallic 0.3–0.6. 256² maps with mipmaps (`tex::upload`) are the budget on mobile; prefer
packing everything a material needs into these three textures. Register with
`gfx::setMaterial(m, desc)` (it unloads replaced textures).

Mesh contract (src/models): position, normal, texcoord, colour (RGBA8). Vertex alpha < 255 is
opacity only for transparent materials. No tangents needed.

## Files

| file | API |
|---|---|
| `material.h/.cpp` | `gfx::Mat` built-in ids, `MaterialDesc` (above), `addMaterial()`, `material(id)`, default textures. |
| `meshset.h/.cpp` | `MeshSet` = vector of `MeshPart{Mesh, MatId}` + bounds. Produced by `models::MeshBuilder::build()`. |
| `lighting.h` | `LightEnv` per frame: sun dir/colour, hemisphere ambient, fog, sky colours, `night`, rain, point lights, flashlight spot. Filled by `game/daynight.cpp`. |
| `renderer.h/.cpp` | `gfx::renderer()`: `beginScene(cam, env, time)` → `draw(meshSet, matrix, tint)`… → `endScene()` → `present()`. |
| `shaders.cpp` | GLSL sources. |
| `weather.h/.cpp` | Rain, dust motes. |
| `shader_util.h/.cpp` | `glslPrefix()`, `loadShader()`. |

# src/gfx — renderer (owner: Graphics agent)

Forward PBR renderer on top of raylib 5.5 + rlgl (raw GL for its own render targets/passes, `gl.h`). Shaders are GLSL bodies without `#version`;
`gfx::loadShader()` prepends `#version 330` (desktop GL 3.3) or `#version 300 es` + precision
(Android GLES 3.0), so write them in the common subset (in/out, `texture()`, `out vec4 finalColor`).

## Material slot contract (for src/tex and src/models)

Each `gfx::MaterialDesc` (see `material.h`) has three texture slots plus scalars. Every slot is
optional; the renderer binds a neutral default when `id == 0`.

| slot | texture unit / sampler | content | default when absent |
|---|---|---|---|
| `albedo` | 0 `texture0` | base colour RGB (sRGB-ish 8-bit, as authored). A = opacity for `transparent`, or the lit-window mask when `nightEmissive > 0`. Multiplied by vertex colour and draw tint, so neutral/light detail maps are fine. | white |
| `normal` | 1 `texNormal` | tangent-space normal map, RGB = n·0.5+0.5, **R = +u, G = +v** (v grows with the image row, because raylib uploads row 0 at v = 0 — i.e. green points *down* the image; `tex/pbr.cpp` already does this). Use `tex::normalFromHeight()`. Tangent frame is reconstructed per pixel from screen-space derivatives of position and UV, so meshes need **no tangent attribute**; UV must not be degenerate on faces that use a normal map. | flat (128,128,255) |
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
| `macro` | world-space anti-tiling strength (macro noise modulates albedo ±20 % and roughness); `< 0` = auto: 1 when an ORM map is present, else 0 (signs/labels) | -1 |
| `uvScale` | repeats per metre (mesh builders) | 1 |

Rules of thumb for texture authors: keep albedo free of baked lighting (AO goes into ORM.R);
roughness ~0.85–0.95 for concrete/plaster/asphalt, 0.5–0.7 for painted metal and tiles' grout,
0.15–0.3 for glazed tiles/varnish, 0.3–0.5 + metallic 1 for bare steel, rust ≈ roughness 0.8,
metallic 0.3–0.6. 256² maps with mipmaps (`tex::upload`) are the budget on mobile; prefer
packing everything a material needs into these three textures. Register with
`gfx::setMaterial(m, desc)` (it unloads replaced textures).

Mesh contract (src/models): position, normal, texcoord, colour (RGBA8). Vertex alpha < 255 is
opacity only for transparent materials. No tangents needed.

## Pipeline (per frame)

1. `beginScene` records camera + `LightEnv`, linearises colours (all `LightEnv` colours are
   authored sRGB), picks the nearest 8 point lights (shelter lamps flicker automatically),
   fits the sun shadow box and builds the frustum.
2. `draw()` only queues (opaque / transparent, bounding sphere for culling).
3. `endScene`: sun shadow map (fitted single cascade, texel-snapped, 16-bit depth, hardware
   PCF) → flashlight spot shadow map (high) → 128×64 equirect environment map with mips
   (procedural sky outdoors, hemisphere indoors) → main HDR pass (R11G11B10F / RGBA16F,
   RGBA8 `sqrt(c/8)` fallback): opaque PBR (GGX + Smith + Schlick, split-sum env approx,
   specular occlusion, wet/puddle shading in rain), sky at the far plane, transparent sorted,
   particles (rain streaks + splashes, lit dust motes, lamp glows, headlight flares) →
   half-res volumetric in-scatter (analytic point-light glow + ray-marched flashlight cone,
   shadowed on high) → bloom (Karis prefilter + dual-filter down/up chain).
4. `present`: composite (volumetrics + bloom, exposure, white balance, ACES, lift/gain,
   saturation/contrast, vignette, grain/dither) → FXAA → backbuffer.

Grades (`LightEnv::grade`, Auto by default): Outdoor (warm low sun at dusk, cold blue night,
overcast in rain), Interior (warm), Shelter (murky green, crushed, strong vignette).
The sun is clamped to ≤ 56° elevation for readable shadows.

### Quality levels (`setQuality`, game default 1)

| | low (0) | medium (1) | high (2) |
|---|---|---|---|
| render scale | 0.6 | 0.8 | 1.0 |
| sun shadow | 1024², 28 m, 1 HW-PCF tap | 2048², 40 m, 4 taps | 3072², 55 m, 9 taps |
| flashlight shadow | – | – | 1024² + shadowed light shafts |
| normal maps | off | on | on |
| puddle ripples | – | – | on |
| bloom levels | 4 | 5 | 6 |
| volumetric steps | 5 | 8 | 12 |
| FXAA | – | on | on |
| particles | 600 rain / 200 dust | 1000 / 380 | 1600 / 600 |

### Anti-tiling

`gfx::setMacroTexture(tex::macroTexture())` (called in `game.cpp` after `tex::buildLibrary`). The lit
shader samples it in world space (planar projection picked by the dominant normal axis; 1 tap on
low, 2 scales on medium/high).

### Fog volumes (gas, smoke)

`renderer().drawFogVolume(FogVolume{center, size, color, density, glow, noiseScale})` between
`beginScene` and `endScene` (nearest 4 used). Ray-marched in the half-res volumetric pass
(6/10/16 steps) against scene depth: animated 3D value-noise density, denser near the bottom,
soft box edges, lit by ambient + 4 nearest lamps + flashlight (weak back-scatter), absorbs the
scene behind it (transmittance in the volumetric target's alpha). Used for shelter gas rooms
(`game/render.cpp`).

### Lights

`LightEnv::points` (`flicker` < 0 = auto in shelters, `halo` = in-scatter glow + sprite at
night), `flashlight` (spot 0, optional shadow), `spots` (≤ 2 extra, e.g. car headlights with
`flare`).

### Testing switches (environment variables)

`DIGGER_GFX_QUALITY=0|1|2` (override), `DIGGER_GFX_TIMING=1` (prints ms/frame for scene+post,
glFinish-synchronised, plus draw/shadow/culled counts), `DIGGER_GFX_LDR=1` (force the RGBA8
fallback path), `DIGGER_GFX_RAIN=0..1` (force rain outdoors), `DIGGER_GFX_DEBUG=1..8`
(shadow factor / normals / rough-metal-AO / env specular / albedo / metal / AO / raw ORM).
Screenshot scenes added for gfx checks: `--scene gas_door` (gas room seen from the corridor),
`--scene car --time night [--frames 2]` (headlights).

## Files

| file | API |
|---|---|
| `material.h/.cpp` | `gfx::Mat` built-in ids, `MaterialDesc` (above), `addMaterial()`, `material(id)`, default textures. |
| `meshset.h/.cpp` | `MeshSet` = vector of `MeshPart{Mesh, MatId}` + bounds. Produced by `models::MeshBuilder::build()`. |
| `lighting.h` | `LightEnv` per frame: sun dir/colour, hemisphere ambient, fog, sky colours, `night`, rain, point lights, flashlight spot. Filled by `game/daynight.cpp`. |
| `renderer.h/.cpp` | `gfx::renderer()`: `beginScene(cam, env, time)` → `draw(meshSet, matrix, tint)`… → `endScene()` → `present()`; `renderStandalone()` (LDR, icons). |
| `targets.h/.cpp`, `gl.h` | raw-GL render targets (HDR format probing, depth/shadow textures), fullscreen-triangle passes. |
| `shaders.cpp` | GLSL: common helpers, lit PBR, depth, sky (shared `skyColor()` for dome + env map), env, bloom, volumetric, composite, FXAA, particles. |
| `weather.h/.cpp` | Rain streaks + splashes, lit dust motes, lamp glow sprites, headlight flares. |
| `shader_util.h/.cpp` | `glslPrefix()`, `loadShader()`. |

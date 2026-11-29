# src/gfx — renderer (owner: Graphics agent)

Forward renderer on top of raylib 5.5 + rlgl. One lit "uber" shader, a procedural sky dome,
weather particles and a post-process blit. Shaders are GLSL bodies without `#version`;
`gfx::loadShader()` prepends `#version 330` (desktop GL 3.3) or `#version 300 es` + precision
(Android GLES 3.0), so write them in the common subset (in/out, `texture()`, `out vec4 finalColor`).

| file | API |
|---|---|
| `material.h/.cpp` | `gfx::Mat` built-in material ids, `MaterialDesc` (albedo/normal textures, specular, shininess, emissive, nightEmissive (= albedo.a mask × night: lit windows), transparent, unlit, doubleSided, uvScale), `addMaterial()` for dynamic materials (signs), `material(id)`. Textures are filled in by `tex::buildLibrary()`. |
| `meshset.h/.cpp` | `MeshSet` = vector of `MeshPart{Mesh, MatId}` + bounds. Produced by `models::MeshBuilder::build()`. |
| `lighting.h` | `LightEnv` per frame: sun dir/colour, hemisphere ambient, exp2 fog, sky colours, `night` 0..1, rain, point lights (nearest `kMaxPointLights`=8 used), `flashlight` spot. Filled by `game/daynight.cpp`. |
| `renderer.h/.cpp` | `gfx::renderer()`: `beginScene(cam, env, time)` → `draw(meshSet, matrix, tint)`… → `endScene()` → `present()`. Opaque queue then transparent queue sorted back-to-front. Renders to an offscreen target (quality 0/1/2 = 0.6/0.8/1.0 scale) and post-processes to the screen. |
| `shaders.cpp` | Lit (hemi ambient + sun + 8 point lights + spot flashlight + Blinn specular + ACES + fog), sky (gradient, clouds, sun disc, stars), post (saturation, contrast, vignette, grain). |
| `weather.h/.cpp` | Rain streaks (env.rain) and underground dust (`setDust`). |
| `shader_util.h/.cpp` | `glslPrefix()`, `loadShader()`. |

Hooks / TODO for the Graphics agent: shadow map pass (`Renderer::endScene`, before the opaque
flush), normal mapping (needs tangents from `models::MeshBuilder`), bloom/FXAA in `present()`,
light culling per object, instancing for repeated props.

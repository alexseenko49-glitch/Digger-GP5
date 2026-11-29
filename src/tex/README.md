# src/tex — procedural PBR textures (owner: Texture agent)

Every surface is synthesised on the CPU into a float `tex::Surface` (albedo, height, roughness,
metallic, AO, alpha) and baked into the three maps of the gfx material slot contract
(`src/gfx/README.md`):

| map | RGB | A |
|---|---|---|
| `albedo` | sRGB base colour, no baked lighting except a light cavity term | opacity / lit-window mask (PanelFacade) |
| `normal` | tangent-space normal from the height field (Sobel), frame T=+u, B=+v (row 0 = v 0) | height |
| `orm` | R = AO (material AO × height-cavity AO), G = roughness, B = metallic | 255 |

All maps tile seamlessly (every noise is periodic: `fbmG`, `ridged`, `voronoi` take an integer
period), get mipmaps + trilinear + 8x anisotropic filtering (`tex::upload`).

| file | contents |
|---|---|
| `texgen.h` | public API: `genXxx(Surface&, seed)` generators, `Surf` extra materials + `mat(Surf)`, `Decal` + `decalMaterial()`, signs, `macroTexture()`, `upload()`, `buildLibrary(quality)`. |
| `noise.h/.cpp` | `Rng`, `hashu/hash2`, tileable value / gradient noise, `fbmG`, `ridged`, `voronoi` (F1/F2/cell id). |
| `pbr.h/.cpp` | `Surface`, `bake()` (normal, cavity AO, ORM packing), `lowField()` (cheap low-res layers), `parallelFor()` thread pool, `crackLine()/applyCracks()`, `streaks()`. |
| `tex_building.cpp` | grain, red & silicate brick (multi-row bond, chipped edges, soot, efflorescence), cast concrete (formwork, bug holes, rust drips, seam), plaster (stucco, damp tide lines, rare chips), panel facade (seams, mastic, windows w/ curtains, sills, streaks; alpha = lit windows), bitumen roof, **shelter wall** (oil paint 0–1.6 m + whitewash, peeling, mould, water streaks), **shelter floor** (screed, cracks, glossy puddles). |
| `tex_ground.cpp` | asphalt (aggregate, ravelling, alligator cracks, sealed cracks, repair patches, pothole, oil), sidewalk slabs, grass (tufts + blades + clover, dry/bare areas), dirt (pebbles, dry mud), floor tiles, 150 mm wall tiles, water, linoleum, worn road paint. |
| `tex_materials.cpp` | weathered wood, oak herringbone parquet («ёлочка», exactly periodic), rust metal, painted metal (primer/rust chips, scratches), crate boards, twill fabric, foliage, car paint, glass dirt, cardboard, gas-mask rubber, wallpaper, galvanised steel. |
| `signs.cpp` | signs rendered with a lazily loaded 128 px font (crisp), enamel plates (border, screws, chips, dirt, wear) or emissive light boxes (glow); 2x supersampled up to 512x192; crate labels, FVU/generator panels, blackboard; decals. |
| `cache.h/.cpp` | on-disk cache of baked maps (delta + DEFLATE via raylib's sdefl/sinfl). Key = hash of 32² probe renders of every generator → invalidates itself when generator code changes. |
| `library.cpp` | the material table (generator, size class, seed, uvScale, bake options), multithreaded synthesis, cache, upload, registration. |

## Materials

Built-in `gfx::Mat` ids keep their uvScale (models rely on it). Extra materials are dynamic gfx
materials: `tex::mat(tex::Surf::X)` (valid after `buildLibrary`). Use them with WHITE (or light)
vertex colour unless marked tinted.

| Surf | notes | uvScale |
|---|---|---|
| `SilicateBrick` | white silicate brick (khrushchyovka) | 0.5 |
| `ShelterWall`, `ShelterWallBlue` | v = 0 at the top of a 4 m wall (box faces map v top→bottom); paint band is the lower 1.6 m | 0.25 |
| `ShelterFloor` | dirty screed, puddles have roughness ~0.03 | 0.25 |
| `CarPaint` | tinted, glossy enamel + scratches/blisters | 1 |
| `Cardboard`, `Rubber` (tinted), `Linoleum`, `Wallpaper` (tinted, light), `Galvanized`, `RoadPaint` | | see `library.cpp` |

Tinted (neutral/light albedo, coloured by vertex colour): Grain, Concrete, Plaster, PaintedMetal,
Fabric, WallTiles, CarPaint, Rubber, Wallpaper. Wood is light-warm so brown tints stay natural.

## Decals

`tex::decalMaterial(tex::Decal::{Graffiti, Poster, Leak, Crack, Soot}, variant)` → transparent,
non-shadow-casting material (albedo.a = coverage, uvScale 1, use `boxLabel`-style UVs 0..1).
Graffiti 512x256 (8 tags), Poster 512x704 (4 designs: ГО, «Пропал человек», «Куплю противогазы»,
«Слава труду»), Leak / Crack / Soot 512². Not placed anywhere yet — gameplay/models can put
them on walls (cards 1–3 cm off the wall).

## Resolution tiers, memory, time

`buildLibrary(quality)`: desktop quality ≥1 → tier 2, quality 0 → tier 1; Android quality ≥1 →
tier 1, quality 0 → tier 0. Size classes (big = facade, asphalt, grass, plaster, shelter wall/floor):

| tier | big / medium / small | GPU (3 maps + mips) |
|---|---|---|
| 2 | 1024 / 512 / 256 | ~212 MB |
| 1 | 512 / 256 / 256 | ~53 MB |
| 0 | 256 / 256 / 128 | ~26 MB |

Synthesis runs one material per thread (`hardware_concurrency`, ≤ 8). Measured in the (loaded,
4-core) dev container: tier 2 ≈ 3.2 s on 4 threads / 4.5 s on 1; tier 1 ≈ 0.6 s / 1.1 s; tier 0
≈ 0.25 s / 0.5 s. With the cache (default on Android; desktop `DIGGER_TEX_CACHE=1`): tier 1
first run +compress, then 0.19 s total, 15 MB on disk. Quality changes at runtime do not
regenerate textures (next start).

Debug env: `DIGGER_DUMP_TEXTURES=<dir>` (or `--dump-textures <dir>`) writes every map, sign and
decal as PNG; `DIGGER_TEX_TIER=0..2`, `DIGGER_TEX_THREADS=N`, `DIGGER_TEX_NOCACHE=1`.

## Anti-tiling (needs the renderer)

`tex::macroTexture()` is a 256² tileable RGBA noise (R/G/B = 3 scales, A = voronoi patch id). The
renderer can sample it at world-space `xz * 0.03..0.15` and modulate albedo (±10–15 %) and
roughness to break repetition on ground/walls (not done by the gfx shader yet). Large surfaces
already use large tiles (facade 12 m, asphalt 5 m, grass/shelter 4 m) and `MeshBuilder::box`
offsets UVs per box.

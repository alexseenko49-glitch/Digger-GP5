# src/models — procedural meshes (owner: Models agent)

Everything visible is built from code with `models::MeshBuilder` (no model files).

## MeshBuilder (`mesh_builder.h/.cpp`)

* Transform stack (`push/pop/translate/rotateX|Y|Z/scale`), current material (`mat(gfx::Mat or MatId)`).
* Primitives: `box`, `boxFaces` (only selected faces — hidden faces cost nothing), `boxOnGround`,
  `boxLabel` (texture once per face: signs), `bevelBox` (chamfered edges, 44 tris), `cylinder`
  (three.js arg order: rTop, rBottom, h), `cone`, `sphere`, `sphereCap`, `torus`, `quad/quadUV`,
  `triangle`, `plane`, `polygon` (any simple polygon, ear-clipped).
* Shapes with **crease-angle normals** (smooth below `crease` degrees, hard above) and
  **arc-length UVs** (constant texel density): `surface` (grid, optional per-vertex colours),
  `lathe` (revolve an (r, y) profile), `extrude` (polygon incl. concave, optional chamfer),
  `loft` (rings, optional caps), `pipe` (smooth tube with rounded bends, parallel-transport frames),
  `pipeTapered` (per-point radius/colour: branches, limbs), `tube` (= pipe without caps).
* `worldUV(true)`: planar UVs from world position on the face's dominant axis — used for all
  architecture so wall/roof textures line up across pieces at identical density.
* `build()` welds identical vertices and uploads **indexed** meshes (≤ 65535 vertices per part;
  `mesh.indices` stays allocated so raylib `DrawMesh` uses `glDrawElements`), with **tangents**
  (xyz + handedness, from UVs; `MeshBuilder::generateTangents`). Meshes wider than
  1.5 × `MeshBuilder::chunkSize` (40 m) are split into a spatial grid; every chunk part carries
  `gfx::MeshPart::bounds`, which the renderer uses to frustum- and shadow-cull it (city/shelter zones).
* Helpers: `hex(0xRRGGBB)`, `shade(c, k)`, `mixc(a, b, t)`.

Internal helpers in `detail.h` (Rng, extra materials `xmat(GlassDark|GlassLit|Chrome|Rubber|Skin|Ceramic|Lamp)`
— `GlassLit` glows only at night via `nightEmissive`, `cylX/cylZ`, `latheX/latheZ`, `rod`, `blob`).

## Catalogue (`models.h`)

All functions append to a builder in its current transform; origin = footprint centre on the
ground, front = +Z (cars: front = +X).

* `buildings.cpp`: `panelBlock` (5-storey khrushchevka, some 9-storey; recessed windows with frames,
  sills, ground-floor grilles, lit/dark glass, panel seams, plinth vents, varied balconies — open
  railing / panel / glazed, laundry, boxes — AC units, satellite dishes, drainpipes, parapet with
  flashing, vent shafts, TV antenna, lift room, entrance porch with canopy, door, intercom, lamp,
  house number), `shopBuilding` (storefront with display shelves of goods, aluminium frames,
  shutter boxes, back-lit sign box, striped scalloped awning, planters), `shelterEntrance`
  (recessed hatch opening, angle-iron frame, leaning hatch leaf, signs, vent mushroom),
  `shelterVent`, `garage` (brick, corrugated two-leaf doors, hinges, padlock, number),
  `hospitalBuilding`.
* `props.cpp`: `tree` (birch / linden / poplar by seed: tapered trunk + branches, clustered noisy
  foliage blobs, grass tufts), `bush`, `grassTuft`, `hedge`, `bench`, `streetLamp` (lens glows at
  night), `busStop`, `trashBin` (steel container + bags), `playground` (swings, slide, sandbox,
  climbing dome, spring rider), `sportsField` (goals with nets), `basketballCourt`, `fenceSegment`.
* `vehicles.cpp`: `car` (style picked from the colour), `carStyled(mb, paint, 0..3)` — boxy sedan,
  large sedan, hatchback, "loaf" van; `carBody`/`carBodyStyled` (no wheels), `wheel` (tyre + rim +
  hub, symmetric), constants `kCarWheelX/Y/Z` for the drivable car's wheel placement, `bus`.
* `shelter_props.cpp`: `crateBody`, `crateLid` (hinge at z = 0), `militaryCrate`, `fvu`, `generator`,
  `waterTank`, `bunkBed`, `schoolDesk`, `locker`, `canShelf`, `toiletStall`, `radioStation`,
  `workbenchShelter`, `hermeticDoor` (YZ plane facing +X: wheel, clamps, hinges), `ladder`,
  `barrel`, `medBed`, `bar`, `noteOnBox`, dressing: `cageLamp`, `pipeRun`, `cableTray`, `ventDuct`,
  `gasMaskOnHook`, `hatch`.
* `people.cpp`: `buildPerson(PersonStyle)` → `PersonModel` and `animatePerson()` (see below),
  `appendPerson()` bakes a posed person into a builder.
* `items.cpp` / `items_tools.cpp`: `item(mb, name)` for every inventory item incl. the survival /
  artifact items; detailed first-person tools (wrench, flashlight, red crowbar, hammer, headlamp);
  `gasMask(mb, name)` (7 variants); creatures & hazards: `rat(mb, big)`, `radBarrel`, `floodWater`,
  `noticeBoard` (used by `game/placeholders.cpp`).
* `furniture.cpp`: `furniture(mb, name)`.
* `cache.cpp`: `cached(key, fn)`, `itemModel(name)`, `furnitureModel(name)`.
* `showcase.cpp`: `showcase(mb, what)` line-ups for close-up checks (used by `tools/model_viewer`).

## People animation API

```cpp
models::PersonModel pm = models::buildPerson(style);   // body + thigh/shin + upper arm/forearm meshes
Matrix base = MatrixMultiply(MatrixRotateY(yaw), MatrixTranslate(x, y, z));
models::animatePerson(pm, base, walkPhase, armWave,
                      [&](const gfx::MeshSet& ms, const Matrix& m) { renderer.draw(ms, m); });
```

`walkPhase` advances ~2π per stride (0 = standing still); knees and elbows bend through the cycle;
`armWave` raises the right arm (radians). Pivots (`hipL/R`, `knee`, `shoulderL/R`, `elbow`) are in
the model for custom poses. Seated people have legs/arms baked into `body` (`hasLegs = false`).

## Budgets (DIGGER_STATS=1)

City zone ≈ 261k triangles in ~560 chunk parts (each culled separately; only a fraction is
visible at once), shelters ≈ 55–63k, item models 0.1–1.5k, a person ≈ 2.4k, a parked car ≈ 2.2k.

## Model viewer

`tools/model_viewer` builds a standalone viewer (src/models + gfx + tex + core) that renders a
`showcase()` line-up to a PNG and prints its triangle count — see the comment in its CMakeLists.

Item models are also rendered into inventory icons (`game/ui/icons.cpp`), so improving a model
improves its icon automatically. Keep item models roughly within a 0.5 m box with the base at y=0.

# src/models — procedural meshes (owner: Models agent)

Everything visible is built from code with `models::MeshBuilder` (no model files).

* `mesh_builder.h/.cpp` — `MeshBuilder`: transform stack (`push/pop/translate/rotateX|Y|Z/scale`),
  current material (`mat(gfx::Mat or MatId)`), primitives `box`, `boxOnGround`, `boxLabel`
  (texture mapped once per face: signs, panels), `cylinder` (three.js arg order: rTop, rBottom, h),
  `cone`, `sphere`, `sphereCap`, `torus` (ring in local XY), `quad/quadUV`, `triangle`, `plane`,
  `tube`. UVs are world-scaled by the material's `uvScale` (repeats per metre). `build()` uploads
  one non-indexed GPU mesh per material → `gfx::MeshSet`. `hex(0xRRGGBB)` colour helper.
* `models.h` — the catalogue. All functions append to a builder in its current transform;
  origin = footprint centre on the ground, front = +Z.
  * `buildings.cpp`: `panelBlock`, `shopBuilding`, `shelterEntrance`, `garage`, `hospitalBuilding`
  * `props.cpp`: `tree`, `bench`, `streetLamp`, `busStop`, `trashBin`, `playground`, `sportsField`, `basketballCourt`, `fenceSegment`, `hedge`
  * `vehicles.cpp`: `car`, `carBody`, `wheel`, `bus`
  * `shelter_props.cpp`: `crateBody`, `crateLid` (hinge at z=0), `fvu`, `generator`, `waterTank`, `bunkBed`, `schoolDesk`, `locker`, `canShelf`, `toiletStall`, `radioStation`, `workbenchShelter`, `hermeticDoor`, `ladder`, `barrel`, `medBed`, `bar`, `noteOnBox`
  * `people.cpp`: `buildPerson(PersonStyle)` → `PersonModel` (body + separately pivoted legs/arms for walk animation)
  * `items.cpp`: `item(mb, name)` for every inventory item (Russian names as in `game/items.cpp`), `gasMask(mb, name)` (port of the original `mask3`, 7 variants)
  * `furniture.cpp`: `furniture(mb, name)` — the original furniture table + workbench
  * `cache.cpp`: `cached(key, fn)`, `itemModel(name)`, `furnitureModel(name)` — build once, reuse.

Item models are also rendered into inventory icons (`game/ui/icons.cpp`), so improving a model
improves its icon automatically. Keep item models roughly within a 0.5 m box with the base at y=0.

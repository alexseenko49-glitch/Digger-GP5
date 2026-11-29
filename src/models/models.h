// models/models.h — procedural mesh builders for every object type.
//
// Conventions: each function appends geometry to a MeshBuilder in the builder's CURRENT
// transform (callers push/translate/rotateY/pop). Local origin = centre of the footprint on
// the ground (y = 0). "Front" faces +Z. Units: metres. Colours are three.js-style hex where
// the original game defined them.
#pragma once
#include "models/mesh_builder.h"
#include "gfx/meshset.h"
#include <functional>
#include <string>

namespace models {

// ------------------------------------------------------------------ buildings (buildings.cpp)
// Soviet panel block (original: 18 x 16 x 10). Entrance canopy + door on the +Z side.
void panelBlock(MeshBuilder& mb, float w, float h, float d, Color wall, bool entrance, unsigned seed);
// Shop pavilion 14 x 6 x 8 with shop windows, door, awning and a sign (front +Z).
void shopBuilding(MeshBuilder& mb, const std::string& name, Color body, Color awning, unsigned seed);
// Shelter entrance block above ground (hatch side +Z). Hatch opening is a black panel.
void shelterEntrance(MeshBuilder& mb, float w, float h, Color body);
void garage(MeshBuilder& mb, Color body, Color door);
void hospitalBuilding(MeshBuilder& mb);
// Rooftop/shaft "mushroom" ventilation head of a shelter (also usable standalone, ~1.4 m tall).
void shelterVent(MeshBuilder& mb, Color body);

// ------------------------------------------------------------------ street props (props.cpp)
void tree(MeshBuilder& mb, float scale, unsigned seed);
void bench(MeshBuilder& mb);
void streetLamp(MeshBuilder& mb, float side);      // side = +1/-1: arm direction (towards road = -side on Z)
void busStop(MeshBuilder& mb);
void trashBin(MeshBuilder& mb);
void playground(MeshBuilder& mb);                  // swings, slide, sandbox on a 20x16 pad
void sportsField(MeshBuilder& mb);                 // football field with goals (40x16)
void basketballCourt(MeshBuilder& mb);
void fenceSegment(MeshBuilder& mb, float len, Color col);
void hedge(MeshBuilder& mb, float len);
void bush(MeshBuilder& mb, float scale, unsigned seed);          // ~1.2 m shrub
void grassTuft(MeshBuilder& mb, float scale, unsigned seed);     // a few crossed blades, ~0.3 m

// ------------------------------------------------------------------ vehicles (vehicles.cpp)
// Car along X (front = +X, length <= 4.4, width 1.75). Wheels included. The body style
// (0 sedan "Zhiguli", 1 large sedan "Volga", 2 hatchback, 3 van "Bukhanka") is picked from the
// paint colour so parked cars vary; carStyled() picks it explicitly.
void car(MeshBuilder& mb, Color paint);
void carStyled(MeshBuilder& mb, Color paint, int style);
// Body without wheels (drivable car: wheels drawn separately at x ±1.4, y 0.38, z ±0.88).
void carBody(MeshBuilder& mb, Color paint);
void carBodyStyled(MeshBuilder& mb, Color paint, int style);
void wheel(MeshBuilder& mb);                       // one wheel, axis Z, radius 0.31 (tyre + rim + hub)
// Wheel placement for carBody(): centres at (±kCarWheelX, kCarWheelY, ±kCarWheelZ).
constexpr float kCarWheelX = 1.4f, kCarWheelY = 0.31f, kCarWheelZ = 0.76f;
void bus(MeshBuilder& mb, Color paint);

// ------------------------------------------------------------------ shelter (shelter_props.cpp)
void crateBody(MeshBuilder& mb, unsigned seed);    // 1.4 x 0.4 x 0.8 open-top crate
void crateLid(MeshBuilder& mb, unsigned seed);     // lid, hinge at local z = 0, extends to +Z 0.8
void fvu(MeshBuilder& mb);                          // filter-ventilation unit 2.4 x 1.8 x 1 + piping
void generator(MeshBuilder& mb);                    // diesel generator 1.6 x 1 x 1
void waterTank(MeshBuilder& mb);
void bunkBed(MeshBuilder& mb, Color linen);
void schoolDesk(MeshBuilder& mb);
void locker(MeshBuilder& mb);
void canShelf(MeshBuilder& mb, unsigned seed);
void toiletStall(MeshBuilder& mb);
void radioStation(MeshBuilder& mb);
void workbenchShelter(MeshBuilder& mb);
void hermeticDoor(MeshBuilder& mb);                 // in the local YZ plane facing +X
void ladder(MeshBuilder& mb, float height);
void barrel(MeshBuilder& mb, Color c);
void medBed(MeshBuilder& mb);
void bar(MeshBuilder& mb);                          // one hatch grille bar (0.2 x 1.6 x 0.2)
void noteOnBox(MeshBuilder& mb);                    // grandfather's note on a small box
// extra shelter dressing (origin on the floor/wall as noted; front +Z)
void cageLamp(MeshBuilder& mb, bool lit);           // wall/ceiling bulkhead lamp with a wire cage, mount at origin, lamp below
void pipeRun(MeshBuilder& mb, float len, int count, Color c);  // horizontal pipes along X (centred), with wall brackets at z=0, pipes at +Z
void cableTray(MeshBuilder& mb, float len);         // perforated tray along X with cables, hangs below origin
void ventDuct(MeshBuilder& mb, float len);          // rectangular duct along X with flanges
void gasMaskOnHook(MeshBuilder& mb, unsigned seed); // a ГП-5 hanging from a wall hook (origin on the wall)
void militaryCrate(MeshBuilder& mb, unsigned seed); // closed green ammo-style crate 0.9 x 0.4 x 0.5
void hatch(MeshBuilder& mb, bool open);             // round floor/shaft hatch with wheel, 1.1 m, on the ground

// ------------------------------------------------------------------ creatures & hazards (items_tools.cpp)
void rat(MeshBuilder& mb, bool big);                // ~0.6 m incl. tail, nose +Z, feet at y = 0 ("rat king" when big)
void radBarrel(MeshBuilder& mb);                    // yellow drum with trefoil + glowing puddle
void floodWater(MeshBuilder& mb, float w, float d); // dark water slab (centre at origin) with debris
void noticeBoard(MeshBuilder& mb);                  // 1.6 x 1.0 board, centre at origin, front +Z

// ------------------------------------------------------------------ people (people.cpp)
// Articulated humanoid. Parts are separate meshes with pivots so gameplay can animate them:
//   body (pelvis+torso+head), upper legs at hipL/R, lower legs at kneeL/R (relative to the upper
//   leg pivot), upper arms at shoulderL/R, forearms at elbowL/R (relative to the upper arm).
// animatePerson() poses everything for a walk phase (radians, one stride per 2π) and an arm wave
// and calls draw(meshSet, worldMatrix) for each part — use it instead of hand-placing parts.
struct PersonStyle {
    Color shirt = {58, 90, 138, 255};
    Color pants = {42, 46, 56, 255};
    bool female = false;
    bool granny = false;   // headscarf, cane, glasses
    bool sitting = false;
    bool cop = false;      // cap
    bool digger = false;   // simple hostile/friendly digger
    unsigned seed = 0;     // face/hair/clothes variation (0 = derived from the colours)
};
struct PersonModel {
    gfx::MeshSet body;          // torso, head, (sitting legs)
    gfx::MeshSet legL, legR;    // upper legs (thigh), pivot at hip: local (±0.1, 0.9, 0)
    gfx::MeshSet armL, armR;    // upper arms, pivot at shoulder
    gfx::MeshSet shinL, shinR;  // lower legs + shoes, pivot at knee (offset `knee` from the hip)
    gfx::MeshSet foreL, foreR;  // forearms + hands, pivot at elbow (offset `elbow` from the shoulder)
    Vector3 hipL{-0.1f, 0.9f, 0}, hipR{0.1f, 0.9f, 0};
    Vector3 shoulderL{-0.25f, 1.5f, 0}, shoulderR{0.25f, 1.5f, 0};
    Vector3 knee{0, -0.45f, 0}, elbow{0, -0.27f, 0};
    bool hasLegs = true;
    void unload();
};
PersonModel buildPerson(const PersonStyle& st);
// Pose and submit a person. base = world transform of the feet origin (rotation + position).
// phase: walk cycle (0 = standing), armWave: extra raise of the right arm (radians, 0 = none).
void animatePerson(const PersonModel& pm, const Matrix& base, float phase, float armWave,
                   const std::function<void(const gfx::MeshSet&, const Matrix&)>& draw, float walkAmount = -1);
// Bake a posed person into a builder (static crowds, showcase).
void appendPerson(MeshBuilder& mb, const PersonStyle& st, float phase = 0);

// ------------------------------------------------------------------ items & furniture (items.cpp, furniture.cpp)
// Appends the model of an inventory item (Russian name, see game/items.cpp; also the survival /
// artifact items: Батарейки, Бинт, Антирад, Значок ГО, Золотой значок ГО, Талоны на еду,
// Советская открытка, Армейская фляга, Плакат ГО, Фонарь «Жучок», Медаль «За отвагу»,
// Кассета с эфиром, Полевой телефон, Карта тоннелей, Дозиметр ДП-5). Returns false if unknown.
bool item(MeshBuilder& mb, const std::string& name);
// Gas mask (original mask3): "ГП-5", "ГП-7", "ПДФ-6", "ДП-6М", "ГП-9", "ПМК-3", "РПГ-67"
void gasMask(MeshBuilder& mb, const std::string& name);
bool furniture(MeshBuilder& mb, const std::string& name);

// ------------------------------------------------------------------ showcase (showcase.cpp)
// Line-ups of models for close-up inspection (model viewer / screenshot scene):
// "cars", "car", "block", "block9", "shop", "garage", "entrance", "people", "items", "hand",
// "shelter", "shelter2", "props", "trees", "playground", "masks". Returns false if unknown.
bool showcase(MeshBuilder& mb, const std::string& what);

// ------------------------------------------------------------------ cache (cache.cpp)
// Builds once and keeps the MeshSet for the program lifetime (until clearCache()).
const gfx::MeshSet& cached(const std::string& key, const std::function<void(MeshBuilder&)>& build);
const gfx::MeshSet* itemModel(const std::string& name);        // nullptr if unknown
const gfx::MeshSet* furnitureModel(const std::string& name);
void clearCache();

}  // namespace models

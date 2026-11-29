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

// ------------------------------------------------------------------ vehicles (vehicles.cpp)
// Car body along X (length 4.3). Wheels included.
void car(MeshBuilder& mb, Color paint);
void carBody(MeshBuilder& mb, Color paint);       // without wheels (for the drivable car)
void wheel(MeshBuilder& mb);                       // one wheel, axis Z, radius 0.36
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

// ------------------------------------------------------------------ people (people.cpp)
struct PersonStyle {
    Color shirt = {58, 90, 138, 255};
    Color pants = {42, 46, 56, 255};
    bool female = false;
    bool granny = false;   // headscarf, cane, glasses
    bool sitting = false;
    bool cop = false;      // cap
    bool digger = false;   // simple hostile/friendly digger
};
struct PersonModel {
    gfx::MeshSet body;          // torso, head, (sitting legs)
    gfx::MeshSet legL, legR;    // pivot at hip: local (±0.1, 0.9, 0)
    gfx::MeshSet armL, armR;    // pivot at shoulder
    Vector3 hipL{-0.1f, 0.9f, 0}, hipR{0.1f, 0.9f, 0};
    Vector3 shoulderL{-0.25f, 1.5f, 0}, shoulderR{0.25f, 1.5f, 0};
    bool hasLegs = true;
    void unload();
};
PersonModel buildPerson(const PersonStyle& st);

// ------------------------------------------------------------------ items & furniture (items.cpp, furniture.cpp)
// Appends the model of an inventory item (Russian name, see game/items.cpp). Returns false if unknown.
bool item(MeshBuilder& mb, const std::string& name);
// Gas mask (original mask3): "ГП-5", "ГП-7", "ПДФ-6", "ДП-6М", "ГП-9", "ПМК-3", "РПГ-67"
void gasMask(MeshBuilder& mb, const std::string& name);
bool furniture(MeshBuilder& mb, const std::string& name);

// ------------------------------------------------------------------ cache (cache.cpp)
// Builds once and keeps the MeshSet for the program lifetime (until clearCache()).
const gfx::MeshSet& cached(const std::string& key, const std::function<void(MeshBuilder&)>& build);
const gfx::MeshSet* itemModel(const std::string& name);        // nullptr if unknown
const gfx::MeshSet* furnitureModel(const std::string& name);
void clearCache();

}  // namespace models

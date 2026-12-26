#pragma once
#include "../src/assets.h"
#include <functional>
// Characters are sculpted in code: rounded solids melt into each other, the result is turned into a mesh
// and tied to the rig. Arms and legs are sculpted slightly spread, then folded back to the rig's rest pose.
#include "human.h"
enum Mat : uint8_t { MT_CLOTH, MT_LEATHER, MT_PAINT, MT_METAL, MT_GLASS, MT_SKIN, MT_HAIR, MT_GLOW, MT_DENIM, MT_RUBBER };
enum Surface { SF_BRICK, SF_STONE, SF_ASPHALT, SF_PAVING, SF_GRAVEL, SF_GRASS, SF_LEAF, SF_PANEL };
enum Zone : uint8_t { Z_TORSO, Z_ARM, Z_LEG };      // which spread a solid follows while sculpting
struct Prim {
    enum Kind : uint8_t { Cone, Egg, Block, Ring, Body } kind = Cone; enum Op : uint8_t { Add, Cut, Keep } op = Add; bool turned = false; uint8_t col = 255;
    V3 a, b; float ra = 0, rb = 0, k = .02f, inv = 0; V3 X{1,0,0}, Y{0,1,0}, Z{0,0,1}, lo, hi;
    const Human* who = nullptr; uint8_t less = 0;      // Body: a = offset, ra = scale, rb = how much fatter; less: 1 no head, 2 no hands, 4 no feet, 8 a bare neck stays, 16 head only
    float dist(V3 p) const;
    Prim& cut(int c = 255) { op = Cut; col = uint8_t(c); return *this; }
    Prim& keep() { op = Keep; return *this; }
};
struct Sculpt {                                     // one closed surface with one material
    std::vector<Prim> ps; Zone zone = Z_TORSO; int side = 1, joint = -1; Mat mat = MT_CLOTH; uint8_t col = 0; float cell = .012f, grow = 0, fold = 0, comb = 0, care = 1; bool pinned = false, whole = false; V3 pin; std::function<float(V3)> tint, loose; // fold: depth of cloth creases, comb: depth of hair strands, care: how much detail it keeps, whole: keep hidden surfaces too, tint: skin colour, -1 shadowed to 1 flushed
    Prim& cone(V3 a, V3 b, float ra, float rb, float k = .02f);
    Prim& egg(V3 c, V3 r, float k = .02f, V3 turn = {});
    Prim& block(V3 c, V3 half, float round, float k = .004f, V3 turn = {});
    Prim& ring(V3 c, float R, float r, float k = .004f, V3 turn = {});
    Prim& blade(V3 c, V3 along, V3 across, V3 half, float k = .004f); // a flat leaf: half = {thickness, length, width}
    Prim& body(const Human* h, int less, float fatter = 0, float k = .02f);
    std::vector<V3> rawP, rawN; std::vector<uint32_t> rawT; void skin(const Human& h, const std::function<bool(V3)>& in); void lashes(const Human& h); // a ready-made surface instead of solids
    Sculpt& hang(V3 p) { pinned = true; pin = p; return *this; } // moves in one piece, the way the rig moves this point
    Sculpt& at(Zone z, int s = 1) { zone = z; side = s; return *this; }
private:
    Prim& add(Prim p);
};
float front(const Sculpt& s, float x, float y, float z = .2f); // where a line from the front first meets the surface
struct Prof { float r, y; };                        // lathe outline, top to bottom: radius and height
struct Turned { std::vector<Prof> pr; V3 c, axis; int seg, joint; Mat mat; uint8_t col; Zone zone; int side; };
struct Soup { std::vector<V3> p, n; std::vector<float> bend, edge, care; std::vector<uint8_t> part, col; std::vector<uint32_t> t; }; // per vertex, except col: per triangle
struct Figure {
    std::vector<Sculpt> parts; std::vector<Turned> turned;
    Sculpt& part(Mat m, int col, float cell, int joint = -1) { parts.push_back({}); Sculpt& s = parts.back(); s.mat = m; s.col = uint8_t(col); s.cell = cell; s.joint = joint; return s; }
    void lathe(std::vector<Prof> pr, V3 c, V3 axis, int seg, int joint, Mat m, int col, Zone z = Z_TORSO, int side = 1) { turned.push_back({std::move(pr), c, axis, seg, joint, m, uint8_t(col), z, side}); }
    void finish(const int budget[LEVELS], Model out[LEVELS]); // meshes every part finely, cuts it down per level, then bakes occlusion
};
void reduce(const Soup& in, const int* budget, int levels, Soup* out);
void sculptBody(BodyKind kind, Model out[LEVELS]);
void bakeGrain(std::vector<uint8_t>& px);           // GRAIN^3 RGBA: weave, hide, smudges, brushing
void bakeNormals(std::vector<uint8_t>& px);         // NRM_N layers (stone, asphalt), RGBA: slope across, slope up, how open (0 in a crack), height
void bakeSurfaces(std::vector<uint8_t>& px);        // SURF_N layers, RGBA: shade, height, tint, gloss

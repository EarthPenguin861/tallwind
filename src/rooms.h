// The insides of buildings: solid rooms high above the city, reached through street doors, and the things to find in them.
#pragma once
#include "city.h"
enum Place { PL_FLAT, PL_DEPOT, PL_CANAL, PL_LAUNDRY, PL_SAM, PL_DEN, PL_LAB, PL_RECORDS, PL_WORKSHOP, PL_OFFICE,
    PL_LETTINGS, PL_COLLEGE, PL_CLUB, PL_TRAM, PL_HOLDING, PL_LOCKUP, PL_LIGHT, PL_COLD, PLACE_N };   // new ones go last: saves count on the order
enum RMat { R_PAINT, R_PLANK, R_TILE, R_CLOTH, R_SMOOTH, R_METAL, R_PAPER, R_GLOW, R_VIEW, R_STONE, R_SCREEN, R_STRIPE, R_BRICK, R_WOOD, R_PHOTO, R_GLASS };
enum Thing { T_PAPER, T_FOLDER, T_BOOK, T_PHOTO, T_PHONE, T_BAG, T_CARD, T_MUG, T_PLATE, T_JACKET, T_MOTOR, T_DRUM, T_VALVE, T_DRIVE, T_RECORDER, T_PARCEL, T_KEY, T_JAR, T_NIGHTLIGHT, T_MODEL, T_PLAQUE, T_GLOVES, T_COAT, T_DRAWING, T_SUN, T_UNIFORM, T_LUNCH, T_WHEEL, T_LABPIC, T_ALEXPIC, T_LOCK, T_STRAP, T_NOODLES, T_BIRD, T_TICKETS, T_SPEAKER, T_SISTER, T_TOGETHER, T_HELMET, T_LOOMTOY, T_MEMORIAL, THING_N };
struct RVtx { V3 p; uint32_t n, c, l; V2 uv; uint8_t mat, seed, pad[2]; };   // l: baked lamp light, square root of a quarter
struct Lamp { V3 p, col, n; };                                             // n: facing, zero when it shines all round
struct Range { int first = 0, count = 0; };
struct Room {
    V3 o, size, door, talk; float inYaw = 0, talkYaw = 0; V3 amb{.10f,.10f,.11f}; float expo = 1.1f; bool sky = false;
    std::vector<V3> spawns, ghost; std::vector<Lamp> lamps, windows; std::vector<Box> occ;   // occ: what blocks light, in room space
    std::vector<RVtx> v; std::vector<uint32_t> idx; Range solid, pane, leaf, way; V3 hinge; float ajar = 0; /* the street door on its hinge, 1 = wide open */ V3 leafLo, leafHi, leafSlide; int leafBox = -1; bool open = false; float slide = 0; int baked = -1; V3 bounce;
    std::vector<std::vector<uint16_t>> cells; std::vector<uint16_t> wide; int gw = 0, gd = 0; void sortOcc();   // occ by square metre of floor, so a ray only meets what it passes
    bool lit(V3 a, V3 b) const; V3 lightAt(V3 p, V3 n, int samples = 3) const; void bake(int time);
};
// Something to pick up and read. verb: how it is uncovered, null when it lies in plain sight. back: what is on the other side. gate: behind the room's lock.
struct Find { int place, thing; V3 at; float yaw; const char *name, *verb, *text, *back, *line; bool need, gate; bool wall = false; };   // wall: pinned up, not lying down
struct Lock { const char *name, *code; int key; const char *stuck; V3 at; };        // a four-digit code, or the find that opens it
struct Question { const char *ask, *opt[3]; int right; const char *wrong, *yes; };
struct PlaceInfo { const char *name, *goal; V2 near; Lock lock; Question q; };
extern const PlaceInfo PLACES[PLACE_N]; extern const std::vector<Find> FINDS;
struct Rooms { Room r[PLACE_N]; std::vector<RVtx> tv; std::vector<uint32_t> ti; Range thing[THING_N]; float tall[THING_N] = {}; V3 mid[THING_N]; void build(); void setLock(int i, bool open); };
extern Rooms rooms;
// Used by the room plans in interiors.cpp
struct Plan {
    Room* r = nullptr; std::vector<RVtx>* v; std::vector<uint32_t>* out; V3 at; float yaw = 0; bool shadow = true; float gloss = .15f;
    void put(float x, float y, float z, float deg = 0) { at = {x, y, z}; yaw = deg * PI / 180; }
    V3 w(V3 p) const { float s = sinf(yaw), c = cosf(yaw); return at + V3{p.x * c + p.z * s, p.y, -p.x * s + p.z * c}; } V3 d(V3 p) const { return w(p) - at; }
    void tri(V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, V3 col, int mat, V2 ta = {}, V2 tb = {}, V2 tc = {});
    void quad(V3 a, V3 U, V3 V, V3 n, V3 col, int mat, float step = .5f, V2 uv0 = {}, V2 uv = {-1, -1});   // uv in metres unless given
    void box(V3 lo, V3 hi, V3 col, int mat, float bevel = 0); void cyl(V3 base, float r0, float r1, float h, int sides, V3 col, int mat, bool caps = true); void rod(V3 a, V3 b, float r, V3 col, int mat);
    void hard(V3 lo, V3 hi);                                                // blocks people, from the floor to chest height at least
};
void buildWorld(); void planRooms(Rooms& R); void planMore(Rooms& R); void planThings(Rooms& R);

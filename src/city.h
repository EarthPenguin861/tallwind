#pragma once
#include "base.h"

constexpr int BLOCKS = 12;
constexpr float PITCH = 84, STREET = 22, HALF = BLOCKS * PITCH / 2, SHORE = HALF + 26;

struct Box { V3 lo, hi; bool anchor; };             // anchor: tethers and zips may use it
struct Hit { float t = 1e9f; V3 p, n; int box = -1; };
struct Vtx { V3 p; uint32_t n; uint32_t c; V2 uv; uint8_t mat, seed, ex, ey; };
struct Chunk { V3 lo, hi; int first = 0, count = 0, walls = 0, fine = 0; };  // window walls first in the range, small things nobody sees from afar last
struct Lot { V3 lo, hi; bool top; };                // footprints for the map; roofs for placing things

struct City {
    std::vector<Box> boxes;
    std::vector<Vtx> verts; std::vector<uint32_t> idx; std::vector<Chunk> chunks;
    std::vector<Lot> lots;
    std::vector<V3> lampHeads;                      // what a thread can go over down in the street
    std::vector<V3> perches;                        // clear standing spots on roofs
    V3 spireRoof; std::vector<V3> landmarks;
    void build(); int addBox(V3 lo, V3 hi) { solid(lo, hi, false); return int(boxes.size()) - 1; }
    struct Door { V3 at, out; }; std::vector<Door> doors;   // street doors, one for each place with an inside
    mutable std::vector<uint32_t> stamp;
    Hit ray(V3 o, V3 d, float maxT, bool anchorsOnly = false) const;
    template <class F> void near(V3 lo, V3 hi, F f) const;   // f(const Box&, index)
    bool skin(V3 from, V3 to, float before, float past, V3& at) const;   // the first surface you can see along a line, between so far before its end and so far past it; leaves do not count
    float floorAt(V3 p) const;                      // highest surface at or below p
    bool sees(V3 a, V3 b) const { V3 d = b - a; float l = len(d); return l < .01f || ray(a, d / l, l).box < 0; }
private:
    static constexpr float CELL = 21; static constexpr int GN = 54;
    std::vector<int> grid[GN * GN]; mutable uint32_t tick = 0;
    static int gi(float v) { return std::clamp(int((v + GN * CELL / 2) / CELL), 0, GN - 1); }
    bool round = false, fine = false; void solid(V3 lo, V3 hi, bool anchor);
    void quad(V3 a, V3 b, V3 c, V3 d, V3 n, V3 col, V2 uv, int mat, int seed);
    void box(V3 lo, V3 hi, V3 col, int mat, int seed, V3 roof, bool bottom = false);
    void tube(V3 base, float r0, float r1, float h, int sides, V3 col, int mat);
    void blob(V3 c, float r, float squash, V3 col, Rng& g);
    void building(float x0, float z0, float x1, float z1, float h, Rng& g);
    void streetDoors(); void roofKit(V3 lo, V3 hi, Rng& g);
};
template <class F> void City::near(V3 lo, V3 hi, F f) const {
    ++tick;
    for (int z = gi(lo.z); z <= gi(hi.z); z++) for (int x = gi(lo.x); x <= gi(hi.x); x++)
        for (int i : grid[z * GN + x]) {
            if (stamp[i] == tick) continue;
            stamp[i] = tick; const Box& b = boxes[i];
            if (b.lo.x <= hi.x && b.hi.x >= lo.x && b.lo.y <= hi.y && b.hi.y >= lo.y && b.lo.z <= hi.z && b.hi.z >= lo.z) f(b, i);
        }
}
extern City city;

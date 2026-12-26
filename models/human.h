// Real bodies to dress: shapes made by tools/human.py from MakeHuman's CC0 base mesh, already posed for the sculptor.
#pragma once
#include "../src/base.h"
struct Human {
    std::vector<V3> p, n; float eye[2][4]; V3 mouth;                       // eye: centre and radius, left then right
    static constexpr int NX = 230, NY = 266, NZ = 68; static constexpr float H = .007f; std::vector<float> d; // signed distance on a grid
    float dist(V3 q) const; V3 origin() const { return {-.805f, -.03f, -.21f}; }
};
struct HumanSet { std::vector<uint16_t> quads, lash; std::vector<Human> who; };
const HumanSet& humans();
extern thread_local const Human *BODY, *HEAD;       // who is being sculpted; null for machines, and BODY null for Junie

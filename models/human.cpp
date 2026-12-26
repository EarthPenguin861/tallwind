#include "human.h"
#include <cstdio>
#include <mutex>
thread_local const Human *BODY = nullptr, *HEAD = nullptr;
static float triDist(V3 p, V3 a, V3 b, V3 c, V3& w) { // squared distance to a triangle, and where on it
    V3 ab = b - a, ac = c - a, ap = p - a; float d1 = dot(ab, ap), d2 = dot(ac, ap); auto end = [&](float u, float v) { w = {1 - u - v, u, v}; V3 q = p - (a + ab * u + ac * v); return dot(q, q); };
    if (d1 <= 0 && d2 <= 0) return end(0, 0); V3 bp = p - b; float d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) return end(1, 0); float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return end(d1 / (d1 - d3), 0);
    V3 cp = p - c; float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return end(0, 1); float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return end(0, d2 / (d2 - d6));
    float va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { float t = (d4 - d3) / ((d4 - d3) + (d5 - d6)); return end(1 - t, t); } float k = 1 / (va + vb + vc); return end(vb * k, vc * k);
}
static void build(Human& h, const std::vector<uint16_t>& q) {
    size_t none = 0; for (const V3& v : h.p) none += dot(v, v) == 0; const bool part = none > 100; // only a head and hands: far from them there is no inside
    std::vector<int> t; for (size_t i = 0; i < q.size(); i += 4) for (int k : {0, 1, 2, 0, 2, 3}) t.push_back(q[i + k]); h.n.assign(h.p.size(), {}); std::vector<int> good;
    for (size_t i = 0; i < t.size(); i += 3) { V3 a = h.p[t[i]], b = h.p[t[i + 1]], c = h.p[t[i + 2]], n = cross(b - a, c - a); if (dot(n, n) < 1e-16f) continue; if (dot(a, a) == 0 || dot(b, b) == 0 || dot(c, c) == 0) continue; for (int k = 0; k < 3; k++) h.n[t[i + k]] += n; good.push_back(int(i)); } for (V3& n : h.n) n = norm(n, {0,1,0});
    const int X = Human::NX, Y = Human::NY, Z = Human::NZ; const float S = Human::H; const V3 o = h.origin(); std::vector<float> d(size_t(X) * Y * Z, 1e9f); std::vector<int> id(d.size(), -1); std::vector<int8_t> sg(d.size(), 1); auto at = [&](int x, int y, int z) { return (size_t(z) * Y + y) * X + x; };
    auto tryOn = [&](size_t c, int x, int y, int z, int f) { V3 w, p = o + V3{float(x), float(y), float(z)} * S; float e = triDist(p, h.p[t[f]], h.p[t[f + 1]], h.p[t[f + 2]], w); if (e < d[c]) { d[c] = e; id[c] = f; V3 a = h.p[t[f]] * w.x + h.p[t[f + 1]] * w.y + h.p[t[f + 2]] * w.z, n = h.n[t[f]] * w.x + h.n[t[f + 1]] * w.y + h.n[t[f + 2]] * w.z; sg[c] = dot(p - a, n) < 0 ? -1 : 1; } };
    for (int f : good) { int lo[3], hi[3]; const int N[3] = {X, Y, Z}; for (int a = 0; a < 3; a++) { float l = 9, u = -9; for (int k = 0; k < 3; k++) { float v = ((&h.p[t[f + k]].x)[a] - (&o.x)[a]) / S; l = std::min(l * 1.f, v); u = std::max(u, v); if (!k) l = u = v; } lo[a] = std::max(0, int(l) - 1); hi[a] = std::min(N[a] - 1, int(u) + 2); } for (int z = lo[2]; z <= hi[2]; z++) for (int y = lo[1]; y <= hi[1]; y++) for (int x = lo[0]; x <= hi[0]; x++) tryOn(at(x, y, z), x, y, z, f); }
    for (int pass = 0; pass < 4; pass++) { bool b = pass & 1; for (int k = 0; k < Z; k++) for (int j = 0; j < Y; j++) for (int i = 0; i < X; i++) { int x = b ? X - 1 - i : i, y = b ? Y - 1 - j : j, z = b ? Z - 1 - k : k, s = b ? 1 : -1; size_t c = at(x, y, z); if (id[c] >= 0 && d[c] < S * S * 2.f) continue; const int nb[7][3] = {{s,0,0},{0,s,0},{0,0,s},{s,s,0},{-s,s,0},{0,s,s},{0,-s,s}}; int last = id[c]; for (auto& v : nb) { int a = x + v[0], e = y + v[1], g = z + v[2]; if (a < 0 || e < 0 || g < 0 || a >= X || e >= Y || g >= Z) continue; int f = id[at(a, e, g)]; if (f >= 0 && f != last) { tryOn(c, x, y, z, f); last = f; } } } }
    h.d.resize(d.size()); for (size_t i = 0; i < d.size(); i++) { h.d[i] = sqrtf(d[i]) * sg[i]; if (part && o.y + float(i / X % Y) * S < 1.47f) h.d[i] = fabsf(h.d[i]) + .01f; }
}
float Human::dist(V3 q) const {
    V3 o = origin(), u = (q - o) * (1 / H), c{clampf(u.x, 0, NX - 1.001f), clampf(u.y, 0, NY - 1.001f), clampf(u.z, 0, NZ - 1.001f)}; float out = len(u - c) * H; int x = int(c.x), y = int(c.y), z = int(c.z); float a = c.x - x, b = c.y - y, g = c.z - z; const float* p = &d[(size_t(z) * NY + y) * NX + x]; const size_t Y = NX, Z = size_t(NX) * NY;
    auto row = [&](const float* r) { return r[0] + (r[1] - r[0]) * a; }; float l = mixf(row(p), row(p + Y), b), h = mixf(row(p + Z), row(p + Z + Y), b); return mixf(l, h, g) + out;
}
const HumanSet& humans() {
    static HumanSet s; static std::once_flag once; std::call_once(once, [] {
        FILE* f = fopen("models/human.bin", "rb"); uint32_t h[5]; if (!f || fread(h, 4, 5, f) != 5 || h[0] != 0x324e4d48 || h[1] > 64 || h[2] > 60000 || h[3] > 60000 || h[4] > 60000) { fprintf(stderr, "models/human.bin is missing or old\n"); exit(1); }
        bool ok = true; auto get = [&](void* p, size_t n) { ok &= fread(p, 1, n, f) == n; }; s.quads.resize(h[3] * 4); get(s.quads.data(), s.quads.size() * 2); s.lash.resize(h[4] * 4); get(s.lash.data(), s.lash.size() * 2); s.who.resize(h[1]); std::vector<int16_t> v(h[2] * 3); for (Human& w : s.who) { get(w.eye, 32); get(&w.mouth.x, 12); get(v.data(), v.size() * 2); w.p.resize(h[2]); for (size_t i = 0; i < w.p.size(); i++) w.p[i] = V3{float(v[i * 3]), float(v[i * 3 + 1]), float(v[i * 3 + 2])} * (1 / 17000.f); } fclose(f); if (!ok) { fprintf(stderr, "models/human.bin is cut short\n"); exit(1); }
        for (Human& w : s.who) build(w, s.quads); }); return s;
}

#include <thread>
#include "rooms.h"
#include "render.h"
Rooms rooms;
static uint32_t packLight(V3 l) { return rgba({sqrtf(std::max(0.f, l.x) * .25f), sqrtf(std::max(0.f, l.y) * .25f), sqrtf(std::max(0.f, l.z) * .25f)}); }
void Plan::tri(V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, V3 col, int mat, V2 ta, V2 tb, V2 tc) {
    if (dot(cross(b - a, c - a), na + nb + nc) < 0) { std::swap(b, c); std::swap(nb, nc); std::swap(tb, tc); }
    uint32_t k = uint32_t(v->size()), C = rgba(col, gloss); const V3 o = r ? r->o : V3{}; V3 p[] = {a, b, c}, n[] = {na, nb, nc}; V2 t[] = {ta, tb, tc};
    for (int i = 0; i < 3; i++) { v->push_back({o + w(p[i]), snorm(norm(d(n[i]))), C, 0, t[i], uint8_t(mat), uint8_t(int(at.x * 13 + at.z * 29) & 255), {}}); out->push_back(k + i); }
}
void Plan::quad(V3 a, V3 U, V3 V, V3 n, V3 col, int mat, float step, V2 u0, V2 uv) {
    const bool metres = uv.x < 0; if (mat == R_PAPER || mat == R_SCREEN) { if (n.z < -.5f || n.y > .5f) { u0.x = 1 - u0.x; uv.x = -uv.x; } if (n.y > .5f) { u0.y = 1 - u0.y; uv.y = -uv.y; } } // print reads the right way round from the front
    float lu = len(U), lv = len(V); int nu = std::max(1, int(ceilf(lu / step))), nv = std::max(1, int(ceilf(lv / step))); if (metres) uv = {lu, lv};
    if (dot(cross(U, V), n) < 0) { a += V; V = -V; u0.y += uv.y; uv.y = -uv.y; }
    uint32_t k = uint32_t(v->size()), N = snorm(norm(d(n))), C = rgba(col, gloss); const V3 o = r ? r->o : V3{};
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { float s = float(i) / nu, t = float(j) / nv; v->push_back({o + w(a + U * s + V * t), N, C, 0, {u0.x + uv.x * s, u0.y + uv.y * t}, uint8_t(mat), uint8_t(int(at.x * 13 + at.z * 29) & 255), {}}); }
    for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { uint32_t q = k + j * (nu + 1) + i, z = q + nu + 1; for (uint32_t e : {q, q + 1, z + 1, q, z + 1, z}) out->push_back(e); }
}
static float& ax(V3& v, int i) { return (&v.x)[i]; }
void Plan::box(V3 l, V3 h, V3 col, int mat, float b) {
    b = std::min(b, std::min({h.x - l.x, h.y - l.y, h.z - l.z}) * .45f);
    for (int a = 0; a < 3; a++) for (int s = 0; s < 2; s++) { int u = (a + 1) % 3, q = (a + 2) % 3; V3 c = l, U{}, V{}, n{}; ax(c, a) = s ? ax(h, a) : ax(l, a); ax(n, a) = s ? 1 : -1; ax(c, u) += b; ax(c, q) += b; ax(U, u) = ax(h, u) - ax(l, u) - 2 * b; ax(V, q) = ax(h, q) - ax(l, q) - 2 * b;
        if (u == 1) { std::swap(U, V); } quad(c, U, V, n, col, mat, .6f); } // the second direction runs upwards on the sides
    if (b > 0) {
        for (int a = 0; a < 3; a++) for (int s = 0; s < 4; s++) { // rounded edges
            int u = (a + 1) % 3, q = (a + 2) % 3; float su = s & 1 ? 1 : -1, sq = s & 2 ? 1 : -1; V3 n0{}, n1{}, p0 = l, p1, L{}; ax(n0, u) = su; ax(n1, q) = sq; ax(p0, a) += b; ax(L, a) = ax(h, a) - ax(l, a) - 2 * b; ax(p0, u) = su > 0 ? ax(h, u) : ax(l, u); ax(p0, q) = sq > 0 ? ax(h, q) - b : ax(l, q) + b;
            p1 = p0; ax(p1, u) -= su * b; ax(p1, q) += sq * b; tri(p0, p0 + L, p1 + L, n0, n0, n1, col, mat); tri(p0, p1 + L, p1, n0, n1, n1, col, mat); }
        for (int s = 0; s < 8; s++) { V3 sg{s & 1 ? 1.f : -1.f, s & 2 ? 1.f : -1.f, s & 4 ? 1.f : -1.f}, c{s & 1 ? h.x : l.x, s & 2 ? h.y : l.y, s & 4 ? h.z : l.z}, i = c - sg * b; tri({c.x, i.y, i.z}, {i.x, c.y, i.z}, {i.x, i.y, c.z}, {sg.x,0,0}, {0,sg.y,0}, {0,0,sg.z}, col, mat); }
    }
    if (r && shadow) { V3 a = w(l), c = w(h), e = w({l.x, l.y, h.z}), f = w({h.x, h.y, l.z}); V3 lo{std::min({a.x,c.x,e.x,f.x}), a.y, std::min({a.z,c.z,e.z,f.z})}, hi{std::max({a.x,c.x,e.x,f.x}), c.y, std::max({a.z,c.z,e.z,f.z})}; if (len(hi - lo) > .22f) r->occ.push_back({lo, hi, false}); }
}
void Plan::cyl(V3 b, float r0, float r1, float h, int S, V3 col, int mat, bool caps) {
    for (int i = 0; i < S; i++) { float a = i * 2 * PI / S, c = (i + 1) * 2 * PI / S; V3 p{sinf(a), 0, cosf(a)}, q{sinf(c), 0, cosf(c)}, u{0,h,0}; float sl = (r0 - r1) / std::max(h, .001f); V3 np = norm(p + V3{0,sl,0}), nq = norm(q + V3{0,sl,0}); float ta = float(i) / S * 2 * PI * r0, tb = float(i + 1) / S * 2 * PI * r0;
        tri(b + p * r0, b + q * r0, b + q * r1 + u, np, nq, nq, col, mat, {ta,0}, {tb,0}, {tb,h}); tri(b + p * r0, b + q * r1 + u, b + p * r1 + u, np, nq, np, col, mat, {ta,0}, {tb,h}, {ta,h});
        if (caps) { V3 y{0,1,0}; if (r1 > .001f) tri(b + u, b + p * r1 + u, b + q * r1 + u, y, y, y, col, mat, {0,0}, {p.x*r1,p.z*r1}, {q.x*r1,q.z*r1}); if (r0 > .001f) tri(b, b + p * r0, b + q * r0, -y, -y, -y, col, mat); } }
    float m = std::max(r0, r1) * .72f; if (r && shadow && m > .06f && h > .05f) { V3 c = w(b); r->occ.push_back({c - V3{m,0,m}, c + V3{m,h,m}, false}); }
}
void Plan::rod(V3 a, V3 b, float R, V3 col, int mat) {
    V3 u = norm(b - a), x = norm(cross(u, fabsf(u.y) > .9f ? V3{1,0,0} : V3{0,1,0})), y = cross(u, x); const int S = 7;
    for (int i = 0; i < S; i++) { float p = i * 2 * PI / S, q = (i + 1) * 2 * PI / S; V3 n = x * cosf(p) + y * sinf(p), m = x * cosf(q) + y * sinf(q); tri(a + n * R, a + m * R, b + m * R, n, m, m, col, mat); tri(a + n * R, b + m * R, b + n * R, n, m, n, col, mat); }
}
void Plan::hard(V3 l, V3 h) {
    V3 a = w(l), c = w(h), e = w({l.x, l.y, h.z}), f = w({h.x, h.y, l.z}); V3 lo{std::min({a.x,c.x,e.x,f.x}), a.y, std::min({a.z,c.z,e.z,f.z})}, hi{std::max({a.x,c.x,e.x,f.x}), c.y, std::max({a.z,c.z,e.z,f.z})};
    if (lo.y < 1) { lo.y = -.05f; hi.y = std::max(hi.y, 1.3f); } city.addBox(r->o + lo, r->o + hi);
}
// ---- Light. Every corner of every surface gathers it once, when the room is first entered.
void Room::sortOcc() {
    gw = int(ceilf(size.x)) + 2; gd = int(ceilf(size.z)) + 2; cells.assign(size_t(gw * gd), {}); wide.clear(); for (size_t i = 0; i < occ.size(); i++) { const Box& k = occ[i]; if ((k.hi.x - k.lo.x) * (k.hi.z - k.lo.z) > size.x * size.z * .5f) { wide.push_back(uint16_t(i)); continue; }
        int x0 = std::clamp(int(floorf(k.lo.x + gw * .5f)), 0, gw - 1), x1 = std::clamp(int(floorf(k.hi.x + gw * .5f)), 0, gw - 1), z0 = std::clamp(int(floorf(k.lo.z + gd * .5f)), 0, gd - 1), z1 = std::clamp(int(floorf(k.hi.z + gd * .5f)), 0, gd - 1); for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) cells[size_t(z * gw + x)].push_back(uint16_t(i)); }
}
bool Room::lit(V3 a, V3 b) const {
    V3 d = b - a; V3 inv{1 / (fabsf(d.x) < 1e-6f ? 1e-6f : d.x), 1 / (fabsf(d.y) < 1e-6f ? 1e-6f : d.y), 1 / (fabsf(d.z) < 1e-6f ? 1e-6f : d.z)};
    auto blocks = [&](const Box& k) { float x0 = (k.lo.x - a.x) * inv.x, x1 = (k.hi.x - a.x) * inv.x, y0 = (k.lo.y - a.y) * inv.y, y1 = (k.hi.y - a.y) * inv.y, z0 = (k.lo.z - a.z) * inv.z, z1 = (k.hi.z - a.z) * inv.z; float t0 = std::max({std::min(x0, x1), std::min(y0, y1), std::min(z0, z1)}), t1 = std::min({std::max(x0, x1), std::max(y0, y1), std::max(z0, z1)}); return t0 < t1 && t1 > .0f && t0 < .985f && t0 > -.0f; };
    if (cells.empty()) { for (const Box& k : occ) if (blocks(k)) return false; return true; } for (uint16_t i : wide) if (blocks(occ[i])) return false;
    float fx = a.x + gw * .5f, fz = a.z + gd * .5f; int x = std::clamp(int(floorf(fx)), 0, gw - 1), z = std::clamp(int(floorf(fz)), 0, gd - 1), sx = d.x > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1; float tx = (x + (sx > 0) - fx) * inv.x, tz = (z + (sz > 0) - fz) * inv.z, dx = fabsf(inv.x), dz = fabsf(inv.z);
    for (int n = gw + gd + 2; n > 0; n--) { for (uint16_t i : cells[z * gw + x]) if (blocks(occ[i])) return false; if (std::min(tx, tz) > 1) break; if (tx < tz) { x += sx; tx += dx; if (x < 0 || x >= gw) break; } else { z += sz; tz += dz; if (z < 0 || z >= gd) break; } }
    return true;
}
V3 Room::lightAt(V3 p, V3 n, int S) const {
    static const V3 J[4] = {{.13f,.02f,.07f}, {-.09f,-.03f,.12f}, {-.06f,.04f,-.13f}, {.11f,0,-.09f}}; V3 q = p + n * .025f, sum{};
    auto add = [&](const Lamp& l, float spread, float soft) { V3 to = l.p - q; float d2 = dot(to, to), c = dot(to, n) / sqrtf(d2 + .001f); if (len(l.n) > .5f) c *= std::max(0.f, -dot(to, l.n) / sqrtf(d2 + .001f)); if (c <= 0) return; float k = c / (d2 + soft); if (std::max({l.col.x, l.col.y, l.col.z}) * k < .004f) return; int on = 0; for (int i = 0; i < S; i++) on += lit(q, l.p + J[i] * spread); sum += l.col * (k * on / S); };
    for (const Lamp& l : lamps) add(l, 1, .35f); for (const Lamp& l : windows) add(l, 3.2f, .9f);
    float ao = 0, wt = 0; for (int i = 0; i < 9; i++) { float a = i * 2.4f, y = 1 - (i + .5f) / 9 * 1.0f, s = sqrtf(std::max(0.f, 1 - y * y)); V3 dir{sinf(a) * s, y, cosf(a) * s}; V3 x = norm(cross(fabsf(n.y) > .9f ? V3{1,0,0} : V3{0,1,0}, n)), z = cross(n, x); V3 u = x * dir.x + n * dir.y + z * dir.z; float c = std::max(.05f, dir.y); wt += c; if (lit(q, q + u * .9f)) ao += c; }
    ao /= wt; return sum + (amb + bounce * (n.y < -.5f ? 1.25f : n.y > .5f ? .85f : 1.f)) * (.25f + .75f * ao);
}
void Room::bake(int time) {
    if (cells.empty()) sortOcc(); baked = time; const TimeOfDay& t = TIMES[time]; std::vector<Lamp> keep = windows; for (Lamp& l : windows) l.col = l.col * (t.ambient * 1.5f + t.horizon * .7f + t.sunCol * .10f);
    bounce = {}; V3 avg{}; int n = 0; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) { V3 p{x * size.x * .19f, .05f, z * size.z * .19f}; avg += lightAt(p, {0,1,0}, 1); n++; } bounce = avg * (.30f / n);
    auto part = [&](size_t from, size_t to) { // neighbouring corners often coincide: remember the last few
        struct Seen { V3 p; uint32_t n, l; } seen[64]; for (Seen& s : seen) s.n = 0xffffffffu; for (size_t i = from; i < to; i++) { RVtx& q = v[i]; uint32_t h = (uint32_t(int(q.p.x * 512)) * 73856093u ^ uint32_t(int(q.p.y * 512)) * 19349663u ^ uint32_t(int(q.p.z * 512)) * 83492791u ^ q.n) % 64; Seen& s = seen[h]; if (s.n == q.n && s.p.x == q.p.x && s.p.y == q.p.y && s.p.z == q.p.z) { q.l = s.l; continue; }
            int8_t c[3] = {int8_t(q.n), int8_t(q.n >> 8), int8_t(q.n >> 16)}; q.l = packLight(lightAt(q.p - o, norm({c[0] / 127.f, c[1] / 127.f, c[2] / 127.f}))); s = {q.p, q.n, q.l}; } };
    const int T = std::clamp(int(std::thread::hardware_concurrency()), 1, 4); std::vector<std::thread> crew; for (int i = 1; i < T; i++) crew.emplace_back(part, v.size() * i / T, v.size() * (i + 1) / T); part(0, v.size() / T); for (std::thread& t_ : crew) t_.join(); windows = keep;
}
void Rooms::setLock(int i, bool open) { // a locked door or lid slides away once
    Room& k = r[i]; k.open = open; if (k.leafBox < 0) return; Box& b = city.boxes[k.leafBox]; if (open) { b.lo = b.hi = {k.o.x, -900, k.o.z}; } else { b.lo = k.o + k.leafLo; b.hi = k.o + k.leafHi; k.slide = 0; }
}
// Everything both the Apple TV app and the Pi playtester must do before the renderer starts. Keep it the only way in.
void buildWorld() { city.build(); rooms.build(); }
void Rooms::build() { for (int i = 0; i < PLACE_N; i++) r[i].o = {-405.f + i % 10 * 90, 500, i / 10 * 110.f}; planRooms(*this); planMore(*this); planThings(*this); city.stamp.assign(city.boxes.size(), 0); }

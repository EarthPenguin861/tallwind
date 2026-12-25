// Turns sculpted parts into meshes: distance fields on a sparse grid, one vertex per surface cell.
#include "sculpt.h"
static const float SPREAD[3] = {0, 1.0f, .12f};
static V3 hub(Zone z, float s) { return z == Z_ARM ? V3{.185f * s, 1.42f, 0} : V3{.095f * s, .91f, 0}; }
static V3 roll(V3 d, float a) { float c = cosf(a), s = sinf(a); return {d.x * c - d.y * s, d.x * s + d.y * c, d.z}; }
static V3 spread(V3 p, Zone z, int s) { if (z == Z_TORSO) return p; V3 o = hub(z, float(s)); return o + roll(p - o, SPREAD[z] * s); }
// Where a sculpted point sits on the rig: the joints that move it, and its place in the rest pose.
struct Hold { int j0, j1; float w; V3 p, n; };
static Hold hold(V3 p, V3 n) {
    float s = p.x < 0 ? -1.f : 1.f; int L = s > 0; V3 sh = hub(Z_ARM, s), hp = hub(Z_LEG, s); Hold h{J_CHEST, J_CHEST, 1, p, n};
    float across = (p.x * s - .185f) * .5403f + (p.y - 1.42f) * .8415f, wa = p.y > .90f || fabsf(p.x) > .30f ? smooth(-.05f, .055f, p.x * s - .185f) * std::max(smooth(-.150f, -.090f, across), smooth(.27f, .33f, p.x * s)) : 0, wl = p.y < 1.02f ? smooth(.99f, .84f, p.y) * smooth(-.004f, .03f, p.x * s) : 0;
    auto fold = [&](V3 o, float w, float a) { // undo the blended spread
        float c = 1 - w + w * cosf(a), q = w * sinf(a) * s, det = c * c + q * q; V3 d = p - o; h.p = o + V3{(d.x * c + d.y * q) / det, (d.y * c - d.x * q) / det, d.z}; h.n = norm({n.x * c + n.y * q, n.y * c - n.x * q, n.z * sqrtf(det)}); };
    if (wa > .001f && p.y > .5f) { fold(sh, wa, SPREAD[Z_ARM]); int u = L ? J_UARM_L : J_UARM_R; float y = h.p.y; if (wa < .999f) { h.j0 = u; h.j1 = J_CHEST; h.w = wa; } else if (y > .99f) { h.j0 = u; h.j1 = u + 1; h.w = smooth(1.09f, 1.19f, y); } else { h.j0 = u + 1; h.j1 = u + 2; h.w = smooth(.865f, .915f, y); } return h; }
    if (wl > .001f) { fold(hp, wl, SPREAD[Z_LEG]); int t = L ? J_THIGH_L : J_THIGH_R; float y = h.p.y; if (wl < .999f) { h.j0 = t; h.j1 = J_PELVIS; h.w = wl; } else if (y > .30f) { h.j0 = t; h.j1 = t + 1; h.w = smooth(.445f, .555f, y); } else { h.j0 = t + 1; h.j1 = t + 2; h.w = smooth(.06f, .125f, y); } return h; }
    float y = p.y; if (y < 1.145f) { h.j0 = J_SPINE; h.j1 = J_PELVIS; h.w = smooth(1.0f, 1.11f, y); } else if (y < 1.4f) { h.j0 = J_CHEST; h.j1 = J_SPINE; h.w = smooth(1.15f, 1.29f, y); } else { h.j0 = J_HEAD; h.j1 = J_CHEST; h.w = smooth(1.495f, 1.565f, y) * smooth(.13f, .08f, fabsf(p.x)); if (y > 1.60f) h.w = 1; }
    return h;
}
float Prim::dist(V3 p) const {
    if (kind == Cone) { V3 q = p - a, d = b - a; float h = sat(dot(q, d) * inv); return len(q - d * h) - (ra + (rb - ra) * h); }
    V3 q = p - a; if (turned) q = {dot(q, X), dot(q, Y), dot(q, Z)};
    if (kind == Egg) { V3 u{q.x / b.x, q.y / b.y, q.z / b.z}; float k0 = len(u), k1 = len({u.x / b.x, u.y / b.y, u.z / b.z}); return k1 < 1e-4f ? -std::min(b.x, std::min(b.y, b.z)) : k0 * (k0 - 1) / k1; }
    if (kind == Block) { V3 d{fabsf(q.x) - b.x + ra, fabsf(q.y) - b.y + ra, fabsf(q.z) - b.z + ra}; return len({std::max(d.x, 0.f), std::max(d.y, 0.f), std::max(d.z, 0.f)}) + std::min(std::max(d.x, std::max(d.y, d.z)), 0.f) - ra; }
    float l = hypotf(q.x, q.z) - ra; return hypotf(l, q.y) - rb;
}
Prim& Sculpt::add(Prim p) {
    p.a = spread(p.a, zone, side); if (p.kind == Prim::Cone) p.b = spread(p.b, zone, side);
    if (zone != Z_TORSO) { float a = SPREAD[zone] * side; p.X = roll(p.X, a); p.Y = roll(p.Y, a); p.Z = roll(p.Z, a); if (p.kind != Prim::Cone) p.turned = true; }
    if (p.kind == Prim::Cone) { p.inv = 1 / std::max(dot(p.b - p.a, p.b - p.a), 1e-8f); for (int i = 0; i < 3; i++) { float A = (&p.a.x)[i], B = (&p.b.x)[i]; (&p.lo.x)[i] = std::min(A - p.ra, B - p.rb); (&p.hi.x)[i] = std::max(A + p.ra, B + p.rb); } }
    else { V3 r = p.kind == Prim::Ring ? V3{p.ra + p.rb, p.turned ? p.ra + p.rb : p.rb, p.ra + p.rb} : p.b; if (p.turned && p.kind != Prim::Ring) r = {fabsf(p.X.x) * r.x + fabsf(p.Y.x) * r.y + fabsf(p.Z.x) * r.z, fabsf(p.X.y) * r.x + fabsf(p.Y.y) * r.y + fabsf(p.Z.y) * r.z, fabsf(p.X.z) * r.x + fabsf(p.Y.z) * r.y + fabsf(p.Z.z) * r.z}; p.lo = p.a - r; p.hi = p.a + r; }
    ps.push_back(p); return ps.back();
}
static void turnTo(Prim& p, V3 t) { if (dot(t, t) == 0) return; M4 m = euler(t); p.X = m.dir({1,0,0}); p.Y = m.dir({0,1,0}); p.Z = m.dir({0,0,1}); p.turned = true; }
Prim& Sculpt::cone(V3 a, V3 b, float ra, float rb, float k) { Prim p; p.a = a; p.b = b; p.ra = ra; p.rb = rb; p.k = k; return add(p); }
Prim& Sculpt::egg(V3 c, V3 r, float k, V3 t) { Prim p; p.kind = Prim::Egg; p.a = c; p.b = r; p.k = k; turnTo(p, t); return add(p); }
Prim& Sculpt::block(V3 c, V3 h, float r, float k, V3 t) { Prim p; p.kind = Prim::Block; p.a = c; p.b = h; p.ra = std::min(r, std::min(h.x, std::min(h.y, h.z))); p.k = k; turnTo(p, t); return add(p); }
Prim& Sculpt::blade(V3 c, V3 al, V3 ac, V3 h, float k) { Prim p; p.kind = Prim::Egg; p.a = c; p.b = h; p.k = k; p.Y = norm(al); p.X = norm(cross(p.Y, ac), {1,0,0}); p.Z = cross(p.X, p.Y); p.turned = true; return add(p); }
Prim& Sculpt::ring(V3 c, float R, float r, float k, V3 t) { Prim p; p.kind = Prim::Ring; p.a = c; p.ra = R; p.rb = r; p.k = k; turnTo(p, t); return add(p); }

// Cloth creases gather where a body bends: elbows, knees, hips, waist and armpits.
static float crease(V3 p) {
    float s = p.x < 0 ? -1.f : 1.f, a = 0; auto g = [](float y, float c, float w) { float t = (y - c) / w; return expf(-t * t); }; auto wave = [&](float y, float f, float t, float k) { float v = sinf(y * f + 1.9f * sinf(t + k + s) + 1.1f * sinf(t * 2.3f - k * 2) + .8f * sinf(y * f * .37f + k)); return v * (.55f + .45f * sinf(t * 1.4f + k * 3 + y * 21)); };
    if (p.x * s > .235f && p.y > .5f) { V3 o = hub(Z_ARM, s), q = o + roll(p - o, -SPREAD[Z_ARM] * s); float t = atan2f(q.z, (q.x - o.x) * s); a = g(q.y, 1.145f, .060f) * wave(q.y, 175, t, 1.f) * (.75f + .35f * cosf(t - 1.2f)) + .55f * g(q.y, .955f, .045f) * wave(q.y, 230, t, 2.2f) + .45f * g(q.y, 1.31f, .07f) * wave(q.y, 95, t, .4f); }
    else if (p.y < .90f) { V3 o = hub(Z_LEG, s), q = o + roll(p - o, -SPREAD[Z_LEG] * s); float t = atan2f(q.z, (q.x - o.x) * s); a = .9f * g(q.y, .50f, .075f) * wave(q.y, 130, t, .8f) * (.7f - .35f * sinf(t)) + .7f * g(q.y, .80f, .08f) * wave(q.y, 85, t * 1.5f, 1.7f) + .75f * g(q.y, .15f, .07f) * wave(q.y, 145, t, 3.1f) + .22f * sinf(q.y * 34 + t * 2 + s); }
    else { float t = atan2f(p.z, p.x); a = .75f * g(p.y, 1.06f, .06f) * wave(p.y, 115, t, 2.6f) + .5f * g(p.y, 1.36f, .07f) * smooth(.09f, .17f, p.x * s) * wave(p.y, 90, p.z * 24, .9f) + .22f * sinf(p.y * 40 + t * 2.2f); }
    return a;
}
static float strands(V3 p) { float t = atan2f(p.x, p.z + .030f), r = hypotf(p.x, p.z + .030f), w = smooth(.010f, .050f, r); return w * (.6f * sinf(t * 31 + p.y * 14 + 1.4f * sinf(p.y * 26 + t * 3)) + .4f * sinf(t * 67 + p.y * 9 + 1.7f * sinf(p.y * 41 - t * 2))); }
struct Cells { int n[3]; V3 o; float h; std::vector<float> d; std::vector<int> id; int at(int x, int y, int z) const { return (z * n[1] + y) * n[0] + x; } };
static float field(const Sculpt& s, const std::vector<int>& l, V3 p, uint8_t* col = nullptr) {
    float d = 10; uint8_t c = 255; for (int i : l) { const Prim& q = s.ps[i]; float e = q.dist(p), k = q.k;
        if (q.op == Prim::Add) { if (e < d) c = q.col; float h = std::max(k - fabsf(d - e), 0.f); d = std::min(d, e) - h * h / (4 * k); } else { if (q.op == Prim::Cut) e = -e; if (i && e > d && q.op == Prim::Cut) c = q.col; d -= s.grow; float h = std::max(k - fabsf(d - e), 0.f); d = std::max(d, e) + h * h / (4 * k) + s.grow; } }
    if (s.fold > 0) d -= crease(p) * s.fold; if (s.comb > 0) d -= strands(p) * s.comb; if (col) *col = c == 255 ? s.col : c; return d - s.grow;
}
static V3 slope(const Sculpt& s, const std::vector<int>& l, V3 p, float e) { V3 g{}; for (int i = 0; i < 4; i++) { V3 k{i == 1 || i == 3 ? 1.f : -1.f, i == 2 || i == 3 ? 1.f : -1.f, i == 0 || i == 3 ? 1.f : -1.f}; if (i == 0) k = {-1,-1,1}; if (i == 1) k = {1,-1,-1}; if (i == 2) k = {-1,1,-1}; if (i == 3) k = {1,1,1}; g += k * field(s, l, p + k * e); } return norm(g, {0,1,0}); }
float front(const Sculpt& s, float x, float y, float z) { std::vector<int> l(s.ps.size()); for (size_t i = 0; i < l.size(); i++) l[i] = int(i); for (int i = 0; i < 60; i++) { float d = field(s, l, {x, y, z}); if (d < .0002f) break; z -= std::max(d * .7f, .0003f); if (z < -.2f) return -.2f; } return z; }
struct Raw { V3 p, n; uint8_t col, edge; };
static void mesh(const Sculpt& s, float h, std::vector<Raw>& out, std::vector<uint32_t>& tri) {
    constexpr int B = 8; V3 lo{9,9,9}, hi{-9,-9,-9}; for (const Prim& p : s.ps) if (p.op == Prim::Add) { lo = {std::min(lo.x, p.lo.x), std::min(lo.y, p.lo.y), std::min(lo.z, p.lo.z)}; hi = {std::max(hi.x, p.hi.x), std::max(hi.y, p.hi.y), std::max(hi.z, p.hi.z)}; }
    for (const Prim& p : s.ps) if (p.op == Prim::Keep) { lo = {std::max(lo.x, p.lo.x), std::max(lo.y, p.lo.y), std::max(lo.z, p.lo.z)}; hi = {std::min(hi.x, p.hi.x), std::min(hi.y, p.hi.y), std::min(hi.z, p.hi.z)}; }
    float m = 2.5f * h + s.grow + s.fold + s.comb + .004f; lo -= V3{m,m,m}; hi += V3{m,m,m}; if (hi.x <= lo.x || hi.y <= lo.y || hi.z <= lo.z) return;
    Cells g; g.h = h; g.o = lo; int nb[3]; for (int i = 0; i < 3; i++) { nb[i] = int(((&hi.x)[i] - (&lo.x)[i]) / (h * B)) + 1; g.n[i] = nb[i] * B + 1; } g.d.assign(size_t(g.n[0]) * g.n[1] * g.n[2], 9.f); g.id.assign(g.d.size(), -1);
    std::vector<int> nr; struct Blk { int x, y, z; std::vector<int> l; }; std::vector<Blk> bs; float half = h * B * .866f;
    for (int z = 0; z < nb[2]; z++) for (int y = 0; y < nb[1]; y++) for (int x = 0; x < nb[0]; x++) {
        V3 a = lo + V3{x * h * B, y * h * B, z * h * B}, b = a + V3{h * B, h * B, h * B}; Blk k{x, y, z, {}}; bool any = false; for (size_t i = 0; i < s.ps.size(); i++) { const Prim& p = s.ps[i]; float r = p.k + s.grow + s.fold + 2 * h; if (p.op == Prim::Keep || (p.lo.x - r < b.x && p.hi.x + r > a.x && p.lo.y - r < b.y && p.hi.y + r > a.y && p.lo.z - r < b.z && p.hi.z + r > a.z)) { k.l.push_back(int(i)); any |= p.op == Prim::Add; } }
        if (!any) continue; float dc = field(s, k.l, (a + b) * .5f); if (dc > half * 1.35f + .02f) continue; bool full = dc < -half * 1.35f - .02f; for (int c = 0; c <= B; c++) for (int j = 0; j <= B; j++) for (int i = 0; i <= B; i++) { float& d = g.d[g.at(x * B + i, y * B + j, z * B + c)]; if (d == 9.f) d = full ? -1 : field(s, k.l, a + V3{i * h, j * h, c * h}); } if (!full) bs.push_back(std::move(k)); }
    for (const Blk& k : bs) for (int c = 0; c < B; c++) for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) {
        int x = k.x * B + i, y = k.y * B + j, z = k.z * B + c; float f[8]; int in = 0; for (int q = 0; q < 8; q++) { f[q] = g.d[g.at(x + (q & 1), y + (q >> 1 & 1), z + (q >> 2))]; in += f[q] < 0; } if (!in || in == 8) continue;
        V3 sum{}; int n = 0; for (int e = 0; e < 3; e++) for (int q = 0; q < 8; q++) if (!(q >> e & 1)) { int r = q | 1 << e; if ((f[q] < 0) == (f[r] < 0)) continue; float t = f[q] / (f[q] - f[r]); V3 u{float(q & 1), float(q >> 1 & 1), float(q >> 2)}; (&u.x)[e] = t; sum += u; n++; }
        V3 p = lo + (V3{float(x), float(y), float(z)} + sum / float(n)) * h; { static thread_local std::vector<float> e; e.clear(); float dm = 10, m = 2 * h + .008f + s.fold; for (int i : k.l) { e.push_back(s.ps[i].dist(p)); if (s.ps[i].op == Prim::Add) dm = std::min(dm, e.back()); } nr.clear(); for (size_t i = 0; i < e.size(); i++) { const Prim& q = s.ps[k.l[i]]; if (q.op == Prim::Add ? e[i] < dm + q.k * 1.3f + m : (q.op == Prim::Cut ? -e[i] : e[i]) > -q.k - m) nr.push_back(k.l[i]); } } const std::vector<int>& L = nr; float eps = std::max(.0011f, h * .25f); for (int it = 0; it < 2; it++) { V3 nn = slope(s, L, p, eps); p -= nn * clampf(field(s, L, p), -h * .6f, h * .6f); }
        Raw r; r.p = p; r.n = slope(s, L, p, eps); field(s, L, p, &r.col); float e = std::max(.005f, h * .8f), lap = -6 * field(s, L, p); for (int q = 0; q < 6; q++) { V3 o{}; (&o.x)[q / 2] = q & 1 ? e : -e; lap += field(s, L, p + o); } r.edge = uint8_t(clampf(.5f + (lap / (e * e) - 14) * .0042f, 0, 1) * 255);
        g.id[g.at(x, y, z)] = int(out.size()); out.push_back(r); }
    for (const Blk& k : bs) for (int c = 0; c < B; c++) for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) {
        int x[3] = {k.x * B + i, k.y * B + j, k.z * B + c}; float d0 = g.d[g.at(x[0], x[1], x[2])];
        for (int e = 0; e < 3; e++) { int u = (e + 1) % 3, w = (e + 2) % 3; if (!x[u] || !x[w]) continue; int y[3] = {x[0], x[1], x[2]}; y[e]++; float d1 = g.d[g.at(y[0], y[1], y[2])]; if ((d0 < 0) == (d1 < 0)) continue;
            int q[4]; bool ok = true; for (int t = 0; t < 4; t++) { int z[3] = {x[0], x[1], x[2]}; if (t == 0 || t == 3) z[u]--; if (t < 2) z[w]--; q[t] = g.id[g.at(z[0], z[1], z[2])]; ok &= q[t] >= 0; } if (!ok) continue; if (d0 >= 0) std::swap(q[1], q[3]);
            bool alt = len(out[q[0]].p - out[q[2]].p) > len(out[q[1]].p - out[q[3]].p); if (alt) for (int t : {0, 1, 3, 1, 2, 3}) tri.push_back(uint32_t(q[t])); else for (int t : {0, 1, 2, 0, 2, 3}) tri.push_back(uint32_t(q[t])); } }
}
static float depth(int j) { return j == J_PELVIS ? 0 : j == J_SPINE ? 1 : j == J_CHEST ? 2 : j == J_HEAD ? 3 : j == J_UARM_L || j == J_UARM_R ? 3 : j == J_UARM_L + 1 || j == J_UARM_R + 1 ? 4 : j == J_UARM_L + 2 || j == J_UARM_R + 2 ? 5 : j == J_THIGH_L || j == J_THIGH_R ? -1 : j == J_THIGH_L + 1 || j == J_THIGH_R + 1 ? -2 : -3; }
static Hold tie(V3 p, V3 n, int joint, Zone z, int side, const V3* pin) { // the rest-pose place and joints of a sculpted point
    Hold h = hold(p, n); if (joint < 0 && !pin) return h; if (pin) { Hold k = hold(spread(*pin, z, side), {0,0,1}); h.j0 = k.j0; h.j1 = k.j1; h.w = k.w; } else { h.j0 = h.j1 = joint; h.w = 1; }
    if (z == Z_TORSO) { h.p = p; h.n = n; } else { V3 c = hub(z, float(side)); float a = -SPREAD[z] * side; h.p = c + roll(p - c, a); h.n = roll(n, a); } return h;
}
static void turn(const Turned& q, int level, const std::function<uint8_t(V3, V3)>& open, Model& m) {
    V3 c = spread(q.c, q.zone, q.side), axis = q.zone == Z_TORSO ? q.axis : roll(q.axis, SPREAD[q.zone] * q.side); int seg = level == 0 ? q.seg : level == 1 ? std::max(10, q.seg * 2 / 3) : std::max(6, q.seg / 4); const std::vector<Prof>& pr = q.pr;
    V3 Y = norm(axis), Z = norm(cross({1,0,0}, Y), {0,0,1}), X = cross(Y, Z); if (fabsf(Y.x) > .9f) { X = norm(cross(Y, {0,0,1})); Z = cross(X, Y); }
    auto seg2 = [&](size_t j) { float dr = pr[j + 1].r - pr[j].r, dy = pr[j + 1].y - pr[j].y, l = std::max(hypotf(dr, dy), 1e-6f); return V2{-dy / l, dr / l}; };
    for (size_t j = 0; j + 1 < pr.size(); j++) { V2 n = seg2(j), n0 = n, n1 = n; if (j) { V2 k = seg2(j - 1); if (k.x * n.x + k.y * n.y > .72f) n0 = {n.x + k.x, n.y + k.y}; } if (j + 2 < pr.size()) { V2 k = seg2(j + 1); if (k.x * n.x + k.y * n.y > .72f) n1 = {n.x + k.x, n.y + k.y}; }
        size_t base = m.v.size(); for (int e = 0; e < 2; e++) for (int i = 0; i <= seg; i++) { float a = i * 2 * PI / seg; V3 d = X * sinf(a) + Z * cosf(a); V2 u = e ? n1 : n0; const Prof& f = pr[j + e]; V3 p = c + d * f.r + Y * f.y, nn = norm(d * u.x + Y * u.y); Hold h = tie(p, nn, q.joint, q.zone, q.side, nullptr); m.v.push_back({h.p, snorm(h.n), {uint8_t(h.j0), uint8_t(h.j1)}, uint8_t(h.w * 255), q.col, uint8_t(q.mat), open(p, nn), 128, 0}); }
        for (int i = 0; i < seg; i++) { uint16_t a = uint16_t(base + i), b = uint16_t(a + seg + 1); if (pr[j + 1].r > 1e-5f) for (uint16_t k : {a, b, uint16_t(b + 1)}) m.idx.push_back(k); if (pr[j].r > 1e-5f) for (uint16_t k : {a, uint16_t(b + 1), uint16_t(a + 1)}) m.idx.push_back(k); } }
}
void Figure::finish(const int budget[LEVELS], Model out[LEVELS]) {
    struct Ref { const Prim* p; float g; }; constexpr float C = .10f; const V3 o{-1.f, -.2f, -.6f}; constexpr int NX = 20, NY = 24, NZ = 12; std::vector<std::vector<Ref>> near(NX * NY * NZ); // solids around each spot, for occlusion
    for (const Sculpt& s : parts) { bool cutOut = false; for (const Prim& p : s.ps) cutOut |= p.op == Prim::Keep; if (!cutOut) for (const Prim& p : s.ps) if (p.op == Prim::Add) for (int z = 0; z < NZ; z++) for (int y = 0; y < NY; y++) for (int x = 0; x < NX; x++) { V3 a = o + V3{x * C, y * C, z * C}; float r = .09f; if (p.lo.x - r < a.x + C && p.hi.x + r > a.x && p.lo.y - r < a.y + C && p.hi.y + r > a.y && p.lo.z - r < a.z + C && p.hi.z + r > a.z) near[(z * NY + y) * NX + x].push_back({&p, s.grow}); } }
    auto open = [&](V3 p, V3 n) { float occ = 0, w = 1.05f; for (float h : {.012f, .035f, .08f}) { V3 q = p + n * h; int x = int((q.x - o.x) / C), y = int((q.y - o.y) / C), z = int((q.z - o.z) / C); float d = h; if (x >= 0 && y >= 0 && z >= 0 && x < NX && y < NY && z < NZ) for (const Ref& r : near[(z * NY + y) * NX + x]) d = std::min(d, r.p->dist(q) - r.g); occ += clampf((h - d) / h, 0, 1.2f) * w; w *= .62f; } return uint8_t(clampf(1.04f - occ * .5f, .12f, 1) * 255); };
    struct Core { const Sculpt* s; V3 lo, hi; std::vector<int> all; }; std::vector<Core> cores; for (const Sculpt& s : parts) { Core c{&s, {9,9,9}, {-9,-9,-9}, {}}; for (size_t i = 0; i < s.ps.size(); i++) { const Prim& p = s.ps[i]; c.all.push_back(int(i)); if (p.op == Prim::Add) for (int a = 0; a < 3; a++) { (&c.lo.x)[a] = std::min((&c.lo.x)[a], (&p.lo.x)[a]); (&c.hi.x)[a] = std::max((&c.hi.x)[a], (&p.hi.x)[a]); } } for (const Prim& p : s.ps) if (p.op == Prim::Keep) for (int a = 0; a < 3; a++) { (&c.lo.x)[a] = std::max((&c.lo.x)[a], (&p.lo.x)[a]); (&c.hi.x)[a] = std::min((&c.hi.x)[a], (&p.hi.x)[a]); } cores.push_back(c); }
    Soup all; std::vector<int> l; for (const Sculpt& s : parts) { std::vector<Raw> r; std::vector<uint32_t> t; mesh(s, s.cell, r, t); std::vector<uint8_t> hid(r.size(), 0); float deep = .003f; // surfaces buried inside another part are left out, unless a bending joint could bring them to light
        std::vector<uint8_t> bends(r.size(), 0); if (s.joint < 0 && !s.pinned) for (size_t i = 0; i < r.size(); i++) { float w = hold(r[i].p, r[i].n).w; bends[i] = w > .03f && w < .97f; }
        for (const Core& c : cores) if (c.s != &s && !s.whole && !c.s->whole && (!c.s->pinned || (s.pinned && len(s.pin - c.s->pin) < .001f))) for (size_t i = 0; i < r.size(); i++) { V3 p = r[i].p; if (hid[i] || bends[i] || p.x < c.lo.x || p.y < c.lo.y || p.z < c.lo.z || p.x > c.hi.x || p.y > c.hi.y || p.z > c.hi.z) continue; l.clear(); for (int q : c.all) { const Prim& k = c.s->ps[q]; float m = k.k; if (k.op != Prim::Add || (p.x > k.lo.x - m && p.x < k.hi.x + m && p.y > k.lo.y - m && p.y < k.hi.y + m && p.z > k.lo.z - m && p.z < k.hi.z + m)) l.push_back(q); } if (!l.empty() && c.s->ps[l[0]].op == Prim::Add && field(*c.s, l, p) < -deep) hid[i] = 1; }
        std::vector<int> to(r.size(), -1); size_t v0 = all.p.size(); for (size_t k = 0; k < t.size(); k += 3) { if (hid[t[k]] && hid[t[k + 1]] && hid[t[k + 2]]) continue; uint8_t c[3]; for (int e = 0; e < 3; e++) { uint32_t i = t[k + e]; c[e] = r[i].col; if (to[i] < 0) { to[i] = int(all.p.size()); const Raw& q = r[i]; all.p.push_back(q.p); all.n.push_back(q.n); Hold h = hold(q.p, q.n); all.bend.push_back(s.joint >= 0 || s.pinned ? 0 : h.w * depth(h.j0) + (1 - h.w) * depth(h.j1)); all.edge.push_back(s.tint ? sat(.5f + s.tint(q.p) * .5f) * 4 : q.edge / 255.f); all.care.push_back(s.care); all.part.push_back(uint8_t(&s - parts.data())); } all.t.push_back(uint32_t(to[i])); } all.col.push_back(c[1] == c[2] ? c[1] : c[0]); }
        if (getenv("SCULPT_LOG")) fprintf(stderr, "part %2d mat %d col %d: %6zu of %6zu vertices\n", int(&s - parts.data()), s.mat, s.col, all.p.size() - v0, r.size()); }
    Soup cut[LEVELS]; int room[LEVELS]; for (int i = 0; i < LEVELS; i++) { Model t; for (const Turned& q : turned) turn(q, i, [](V3, V3) { return uint8_t(255); }, t); room[i] = std::max(budget[i] - int(t.idx.size() / 3), budget[i] / 2); } reduce(all, room, LEVELS, cut);
    for (int i = 0; i < LEVELS; i++) { Model& m = out[i]; m = {}; const Soup& c = cut[i]; std::vector<int> to(c.p.size() * 8, -1); for (size_t k = 0; k < c.t.size(); k++) { uint32_t v = c.t[k]; int col = c.col[k / 3] & 7; int& id = to[v * 8 + col]; if (id < 0) { id = int(m.v.size()); const Sculpt& s = parts[c.part[v]]; Hold h = tie(c.p[v], c.n[v], s.joint, s.zone, s.side, s.pinned ? &s.pin : nullptr); m.v.push_back({h.p, snorm(h.n), {uint8_t(h.j0), uint8_t(h.j1)}, uint8_t(h.w * 255), uint8_t(col), uint8_t(s.mat), s.mat == MT_SKIN || s.whole ? uint8_t(std::max(int(open(c.p[v], c.n[v])), 118)) : open(c.p[v], c.n[v]), uint8_t(sat(s.tint ? c.edge[v] / 4 : c.edge[v]) * 255), 0}); } m.idx.push_back(uint16_t(id)); }
        for (const Turned& q : turned) turn(q, i, open, m); if (m.v.size() > 65500) fprintf(stderr, "body too detailed\n"); }
}

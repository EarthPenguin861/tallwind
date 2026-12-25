// Cuts a finely sculpted mesh down to a triangle budget. The cheapest edges collapse first, measured by how far the
// surface, its normals and the way it bends with the rig would drift. Colour borders and open edges are held in place.
#include "sculpt.h"
struct D3 { double x, y, z; };
static D3 operator-(D3 a, D3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static D3 operator+(D3 a, D3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static D3 operator*(D3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
static double dot(D3 a, D3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static D3 cross(D3 a, D3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
constexpr int NA = 5; static const double SCALE[NA] = {.011, .011, .011, .035, .004}; // normal, bend, wear: metres of drift one unit counts as
struct Quad {
    double a[6] = {}, b[3] = {}, c = 0, w = 0, g[NA][4] = {};
    void plane(D3 n, double d, double k) { a[0] += k*n.x*n.x; a[1] += k*n.x*n.y; a[2] += k*n.x*n.z; a[3] += k*n.y*n.y; a[4] += k*n.y*n.z; a[5] += k*n.z*n.z; b[0] += k*d*n.x; b[1] += k*d*n.y; b[2] += k*d*n.z; c += k*d*d; }
    void add(const Quad& q) { for (int i = 0; i < 6; i++) a[i] += q.a[i]; for (int i = 0; i < 3; i++) b[i] += q.b[i]; c += q.c; w += q.w; for (int j = 0; j < NA; j++) for (int i = 0; i < 4; i++) g[j][i] += q.g[j][i]; }
    double best(D3 m, D3 other, D3& p) const { // the best meeting point near m, and what it costs
        double A[6], B[3], C = c; for (int i = 0; i < 6; i++) A[i] = a[i]; for (int i = 0; i < 3; i++) B[i] = b[i];
        if (w > 0) for (int j = 0; j < NA; j++) { const double* q = g[j]; double k = 1 / w; A[0] -= k*q[0]*q[0]; A[1] -= k*q[0]*q[1]; A[2] -= k*q[0]*q[2]; A[3] -= k*q[1]*q[1]; A[4] -= k*q[1]*q[2]; A[5] -= k*q[2]*q[2]; for (int i = 0; i < 3; i++) B[i] -= k*q[3]*q[i]; C -= k*q[3]*q[3]; }
        double e = w * .004 + 1e-14, x = A[0] + e, y = A[3] + e, z = A[5] + e, r0 = e*m.x - B[0], r1 = e*m.y - B[1], r2 = e*m.z - B[2]; double c0 = y*z - A[4]*A[4], c1 = A[2]*A[4] - A[1]*z, c2 = A[1]*A[4] - y*A[2], det = x*c0 + A[1]*c1 + A[2]*c2;
        auto err = [&](D3 q) { return A[0]*q.x*q.x + A[3]*q.y*q.y + A[5]*q.z*q.z + 2*(A[1]*q.x*q.y + A[2]*q.x*q.z + A[4]*q.y*q.z) + 2*(B[0]*q.x + B[1]*q.y + B[2]*q.z) + C; };
        double l = dot(other, other); if (det > 1e-40) { D3 q{(r0*c0 + r1*c1 + r2*c2) / det, (r0*c1 + r1*(x*z - A[2]*A[2]) + r2*(A[1]*A[2] - x*A[4])) / det, (r0*c2 + r1*(A[1]*A[2] - x*A[4]) + r2*(x*y - A[1]*A[1])) / det}; D3 o = q - m; if (dot(o, o) < l * .8) { p = q; return std::max(err(q), 0.); } }
        p = m; double k = err(m); for (double s : {-.5, .5}) { D3 q = m + other * s; double f = err(q); if (f < k) { k = f; p = q; } } return std::max(k, 0.); }
};
struct Edge { float cost; uint32_t a, b, va, vb; bool operator<(const Edge& o) const { return cost > o.cost; } };
void reduce(const Soup& in, const int* budget, int levels, Soup* out) {
    const uint32_t N = uint32_t(in.p.size()), F = uint32_t(in.t.size() / 3); std::vector<D3> p(N); std::vector<Quad> q(N); std::vector<uint32_t> t = in.t, ver(N, 0), next(F * 3, ~0u), head(N, ~0u), tail(N, ~0u), mark(N, 0); std::vector<uint8_t> dead(F, 0), gone(N, 0); uint32_t live = F, stamp = 0;
    for (uint32_t i = 0; i < N; i++) p[i] = {in.p[i].x, in.p[i].y, in.p[i].z};
    struct Half { uint32_t a, b, f; }; std::vector<Half> hs; hs.reserve(F * 3);
    for (uint32_t f = 0; f < F; f++) { const uint32_t* v = &t[f * 3]; D3 e1 = p[v[1]] - p[v[0]], e2 = p[v[2]] - p[v[0]], n = cross(e1, e2); double n2 = dot(n, n), len = sqrt(n2), care = in.care[v[0]]; care *= care;
        for (int k = 0; k < 3; k++) { uint32_t c = f * 3 + k; if (tail[v[k]] == ~0u) head[v[k]] = c; else next[tail[v[k]]] = c; tail[v[k]] = c; uint32_t a = v[k], b = v[(k + 1) % 3]; hs.push_back({std::min(a, b), std::max(a, b), f}); }
        if (len < 1e-14) continue; double area = len * .5 * care; D3 u = n * (1 / len); Quad k; k.plane(u, -dot(u, p[v[0]]), area); k.w = area;
        for (int j = 0; j < NA; j++) { double s[3]; for (int i = 0; i < 3; i++) s[i] = SCALE[j] * (j == 0 ? in.n[v[i]].x : j == 1 ? in.n[v[i]].y : j == 2 ? in.n[v[i]].z : j == 3 ? in.bend[v[i]] : in.edge[v[i]]); D3 g = (cross(e2, n) * (s[1] - s[0]) + cross(n, e1) * (s[2] - s[0])) * (1 / n2); double gl = dot(g, g); if (gl > 100) g = g * (10 / sqrt(gl)); double d = s[0] - dot(g, p[v[0]]); k.plane(g, d, area); k.g[j][0] = area * g.x; k.g[j][1] = area * g.y; k.g[j][2] = area * g.z; k.g[j][3] = area * d; }
        for (int i = 0; i < 3; i++) q[v[i]].add(k); }
    std::sort(hs.begin(), hs.end(), [](const Half& x, const Half& y) { return x.a != y.a ? x.a < y.a : x.b < y.b; }); std::vector<Edge> heap; heap.reserve(F * 3);
    auto push = [&](uint32_t a, uint32_t b, bool sift) { Quad s = q[a]; s.add(q[b]); D3 r, d = p[b] - p[a]; double e = s.best((p[a] + p[b]) * .5, d, r); e = (e + s.w * dot(d, d) * 6e-5) / pow(s.w + 1e-12, .45); heap.push_back({float(e), a, b, ver[a], ver[b]}); if (sift) std::push_heap(heap.begin(), heap.end()); };
    for (size_t i = 0; i < hs.size();) { size_t j = i; while (j < hs.size() && hs[j].a == hs[i].a && hs[j].b == hs[i].b) j++; bool open = j - i == 1, border = !open && in.col[hs[i].f] != in.col[hs[i + 1].f]; if (open || border) for (size_t k = i; k < j; k++) { const uint32_t* v = &t[hs[k].f * 3]; D3 n = cross(p[v[1]] - p[v[0]], p[v[2]] - p[v[0]]), e = p[hs[k].b] - p[hs[k].a], m = cross(e, n); double l = sqrt(dot(m, m)), care = in.care[v[0]]; if (l < 1e-16) continue; m = m * (1 / l); double w = dot(e, e) * (open ? 3 : 1.2) * care * care; q[hs[k].a].plane(m, -dot(m, p[hs[k].a]), w); q[hs[k].b].plane(m, -dot(m, p[hs[k].a]), w); } i = j; }
    for (size_t i = 0; i < hs.size(); i++) if (!i || hs[i].a != hs[i - 1].a || hs[i].b != hs[i - 1].b) push(hs[i].a, hs[i].b, false);
    std::make_heap(heap.begin(), heap.end());
    auto each = [&](uint32_t v, auto fn) { for (uint32_t c = head[v]; c != ~0u; c = next[c]) if (!dead[c / 3]) fn(c / 3); };
    auto emit = [&](Soup& o) { o = {}; std::vector<int> to(N, -1); for (uint32_t f = 0; f < F; f++) if (!dead[f]) { for (int k = 0; k < 3; k++) { uint32_t v = t[f * 3 + k]; if (to[v] < 0) { to[v] = int(o.p.size()); const Quad& s = q[v]; double w = s.w > 0 ? 1 / s.w : 0, a[NA]; for (int j = 0; j < NA; j++) a[j] = (s.g[j][0]*p[v].x + s.g[j][1]*p[v].y + s.g[j][2]*p[v].z + s.g[j][3]) * w / SCALE[j]; o.p.push_back({float(p[v].x), float(p[v].y), float(p[v].z)}); o.n.push_back(norm(V3{float(a[0]), float(a[1]), float(a[2])}, in.n[v])); o.bend.push_back(0); o.edge.push_back(float(a[4])); o.care.push_back(1); o.part.push_back(in.part[v]); } o.t.push_back(uint32_t(to[v])); } o.col.push_back(in.col[f]); } };
    for (int l = 0; l < levels; l++) { while (live > uint32_t(budget[l]) && !heap.empty()) { std::pop_heap(heap.begin(), heap.end()); Edge e = heap.back(); heap.pop_back(); uint32_t a = e.a, b = e.b; if (gone[a] || gone[b] || ver[a] != e.va || ver[b] != e.vb) continue;
            Quad s = q[a]; s.add(q[b]); D3 r; s.best((p[a] + p[b]) * .5, p[b] - p[a], r); bool ok = true; int shared = 0, common = 0; stamp++;
            for (uint32_t v : {a, b}) each(v, [&](uint32_t f) { const uint32_t* k = &t[f * 3]; bool A = k[0] == a || k[1] == a || k[2] == a, B = k[0] == b || k[1] == b || k[2] == b; if (A && B) { shared += v == a; return; } D3 x[3], y[3]; for (int i = 0; i < 3; i++) { x[i] = p[k[i]]; y[i] = k[i] == v ? r : x[i]; } D3 n0 = cross(x[1] - x[0], x[2] - x[0]), n1 = cross(y[1] - y[0], y[2] - y[0]); double l0 = sqrt(dot(n0, n0)), l1 = sqrt(dot(n1, n1)); if (dot(n0, n1) < .30 * l0 * l1 || l1 < 1e-12) ok = false; double m = std::max(dot(y[1] - y[0], y[1] - y[0]), std::max(dot(y[2] - y[0], y[2] - y[0]), dot(y[2] - y[1], y[2] - y[1]))); if (l1 < m * .035 && l1 / m < l0 / std::max(dot(x[1] - x[0], x[1] - x[0]), 1e-12) * .7) ok = false; });
            if (!ok) continue; each(a, [&](uint32_t f) { for (int i = 0; i < 3; i++) mark[t[f * 3 + i]] = stamp; }); uint32_t s2 = ++stamp; each(b, [&](uint32_t f) { for (int i = 0; i < 3; i++) { uint32_t v = t[f * 3 + i]; if (v != a && v != b && mark[v] == s2 - 1) { mark[v] = s2; common++; } } }); if (common > shared || !shared) continue;
            each(b, [&](uint32_t f) { uint32_t* k = &t[f * 3]; bool A = k[0] == a || k[1] == a || k[2] == a; if (A) { dead[f] = 1; live--; } else for (int i = 0; i < 3; i++) if (k[i] == b) k[i] = a; });
            if (head[b] != ~0u) { if (head[a] == ~0u) head[a] = head[b]; else next[tail[a]] = head[b]; tail[a] = tail[b]; } gone[b] = 1; q[a] = s; p[a] = r; ver[a]++; stamp++; uint32_t s3 = stamp; mark[a] = s3; each(a, [&](uint32_t f) { for (int i = 0; i < 3; i++) { uint32_t v = t[f * 3 + i]; if (mark[v] != s3) { mark[v] = s3; push(std::min(a, v), std::max(a, v), true); } } }); }
        emit(out[l]); }
}

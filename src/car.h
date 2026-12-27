#pragma once
#include "base.h"
// One car, made in code: a rounded shell cut out over the wheels, a dark liner inside each arch, a glasshouse with pillars, wheels with spokes.
// Alpha marks body paint (.2), glass (.5), trim (.7), bright metal (.8), lamps (1). fine: close up; otherwise the version for far away.
struct CarVtx { V3 p; uint32_t n, c; };
struct CarShape {
    std::vector<CarVtx> v; bool fine;
    static constexpr float WR = .335f, AR = .405f, WZ = 1.36f, LEN = 2.24f; // wheel, arch, axle, half length
    static float track(const float (*k)[2], int n, float z) { for (int i = 0; i + 1 < n; i++) if (z <= k[i + 1][0]) { float t = sat((z - k[i][0]) / (k[i + 1][0] - k[i][0])); return mixf(k[i][1], k[i + 1][1], t * t * (3 - 2 * t)); } return k[n - 1][1]; }
    static float shoulder(float z) { static const float K[][2] = {{-2.24f,.80f},{-2.05f,.93f},{-1.3f,.985f},{.6f,.965f},{1.25f,.93f},{1.95f,.80f},{2.24f,.66f}}; return track(K, 7, z); }
    static float halfW(float z) { static const float K[][2] = {{-2.24f,.70f},{-2.05f,.83f},{-1.4f,.895f},{.2f,.90f},{1.4f,.895f},{2.02f,.80f},{2.24f,.62f}}; return track(K, 7, z); }
    static float sill(float z) { float y = .235f; for (float c : {-WZ, WZ}) { float d = z - c; if (fabsf(d) < AR) y = std::max(y, WR + sqrtf(AR * AR - d * d)); } return y; }
    static V3 side(float z, float t, float s) { float lo = sill(z), hi = shoulder(z), y = mixf(lo, hi, t), k = sat((y - .235f) / (hi - .235f)), w = halfW(z); float x = w * (1 - .085f * powf(1 - k, 2.2f) - .055f * powf(k, 5)) + .014f * expf(-powf((k - .62f) / .07f, 2)); for (float c : {-WZ, WZ}) { float d = hypotf(z - c, y - WR) - AR; x += .022f * expf(-d * d / .0028f); } return {x * s, y, z}; }
    void tri(V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, uint32_t col) { if (dot(cross(b - a, c - a), na + nb + nc) < 0) { std::swap(b, c); std::swap(nb, nc); } v.push_back({a, snorm(na), col}); v.push_back({b, snorm(nb), col}); v.push_back({c, snorm(nc), col}); }
    // A curved patch; normals come from its own slope, facing the way "out" points.
    template <class F> void patch(int nu, int nv, F f, V3 col, float al, V3 out) {
        std::vector<V3> P(size_t((nu + 1) * (nv + 1))), N(P.size()); const float e = .004f; for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { float u = float(i) / nu, w = float(j) / nv, u0 = std::max(0.f, u - e), u1 = std::min(1.f, u + e), w0 = std::max(0.f, w - e), w1 = std::min(1.f, w + e); V3 n = norm(cross(f(u1, w) - f(u0, w), f(u, w1) - f(u, w0)), out); if (dot(n, out) < 0) n = -n; P[size_t(j * (nu + 1) + i)] = f(u, w); N[size_t(j * (nu + 1) + i)] = n; }
        uint32_t c = rgba(col, al); for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { size_t a = size_t(j * (nu + 1) + i), b = a + 1, d = a + size_t(nu) + 1, q = d + 1; tri(P[a], P[b], P[q], N[a], N[b], N[q], c); tri(P[a], P[q], P[d], N[a], N[q], N[d], c); }
    }
    void slab(V3 c, V3 h, V3 col, float al) { for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) { V3 n{}, u{}, w{}; (&n.x)[a] = float(s); (&u.x)[(a + 1) % 3] = (&h.x)[(a + 1) % 3]; (&w.x)[(a + 2) % 3] = (&h.x)[(a + 2) % 3]; V3 m = c + n * (&h.x)[a]; uint32_t k = rgba(col, al); tri(m - u - w, m + u - w, m + u + w, n, n, n, k); tri(m - u - w, m + u + w, m - u + w, n, n, n, k); } }
    void build() {
        const V3 PAINT{.05f,.07f,.08f}, DARK{.035f,.036f,.04f}, GLASS{.05f,.07f,.08f}, STEEL{.62f,.63f,.65f}; const int NZ = fine ? 74 : 16, NT = fine ? 9 : 2;
        // Stations along the body, with extra ones exactly at the arch edges.
        std::vector<float> zs; for (int i = 0; i <= NZ; i++) zs.push_back(-LEN + 2 * LEN * i / NZ); for (float c : {-WZ, WZ}) for (int i = 0; i <= (fine ? 16 : 6); i++) zs.push_back(c - AR * cosf(PI * i / (fine ? 16 : 6)) * .9999f); std::sort(zs.begin(), zs.end());
        for (int s = -1; s <= 1; s += 2) {
            float o = float(s); auto at = [&](float u) { float x = u * float(zs.size() - 1); size_t i = std::min(size_t(x), zs.size() - 2); return mixf(zs[i], zs[i + 1], x - float(i)); };
            patch(int(zs.size()) - 1, NT, [&](float u, float t) { return side(at(u), t, o); }, PAINT, .2f, {o,0,0});
            // shoulder rolling over into the bonnet, the glasshouse and the boot lid
            patch(NZ, fine ? 5 : 1, [&](float u, float t) { float z = -LEN + 2 * LEN * u, a = t * PI / 2; V3 e = side(z, 1, o); float in = std::fabs(e.x); return V3{o * (in - .16f * (1 - cosf(a)) - .30f * t * t * .0f), e.y + .045f * sinf(a), z}; }, PAINT, .2f, {o * .5f,1,0});
            for (float c : {-WZ, WZ}) { // the arch: a rolled lip, then a deep dark liner
                const int A = fine ? 20 : 6; patch(A, fine ? 2 : 1, [&](float u, float t) { float a = PI * u, y = WR + AR * sinf(a), z = c + AR * cosf(a); V3 e = side(z, 0, o); return V3{e.x - o * .035f * t, std::max(.235f, y) - .012f * sinf(t * PI), z}; }, PAINT, .2f, {0,-1,0});
                patch(A, 1, [&](float u, float t) { float a = PI * u; return V3{o * (.86f - .40f * t), std::max(.235f, WR + AR * sinf(a)), c + AR * cosf(a)}; }, DARK * .5f, .7f, {0,-1,0});
                patch(A, 1, [&](float u, float t) { float a = PI * u; return V3{o * .47f, mixf(.20f, WR + AR * sinf(a), t), c + AR * cosf(a)}; }, DARK * .4f, .7f, {o,0,0}); }
            if (fine) { // door seams, a handle, the sill, a mirror
                for (float z : {-.98f, .02f, .90f}) patch(1, 8, [&](float u, float t) { float zz = z + (u - .5f) * .012f - (z > .5f ? .10f : z < -.5f ? -.06f : 0) * (1 - t); V3 e = side(zz, mixf(.10f, .97f, t), o); e.x += o * .0025f; return e; }, DARK * .4f, .7f, {o,0,0});
                for (float z : {-.80f, .20f}) slab({o * (halfW(z) + .008f), .80f, z}, {.012f,.013f,.075f}, STEEL * .7f, .8f);
                slab({o * .985f, 1.035f, .74f}, {.075f,.052f,.045f}, PAINT, .2f); slab({o * .985f, 1.035f, .692f}, {.062f,.040f,.004f}, GLASS, .5f); slab({o * .82f, .225f, 0}, {.05f,.028f,.92f}, DARK, .7f); }
            // side glass with pillars and roof rail
            auto roofY = [](float z) { static const float K[][2] = {{-1.62f,1.0f},{-1.02f,1.40f},{-.55f,1.475f},{.15f,1.47f},{1.24f,.96f}}; return track(K, 5, z); };
            auto glassAt = [&](float z, float t, float out) { float lo = shoulder(z) + .030f, hi = std::max(roofY(z), lo + .002f), y = mixf(lo, hi, t), w = halfW(z) - .075f; return V3{o * (w - .19f * sat((y - lo) / .50f) + out), y, z}; };
            patch(fine ? 26 : 7, fine ? 4 : 1, [&](float u, float t) { return glassAt(mixf(-1.62f, 1.24f, u), t, 0); }, GLASS, .5f, {o,.3f,0});
            for (V2 r : {V2{-1.10f, -.92f}, V2{-.10f, -.02f}, V2{.60f, 1.22f}}) patch(fine ? 6 : 1, fine ? 3 : 1, [&](float u, float t) { float z = r.y > 1 ? mixf(.50f, 1.24f, t) * 0 + mixf(mixf(1.10f, .20f, t), mixf(1.24f, .34f, t), u) : mixf(r.x, r.y, u) + (r.x < -1 ? .30f * t : 0); V3 q = glassAt(z, r.y > 1 ? 1 : t, .006f); if (r.y > 1) { q.y = std::max(roofY(z) - .004f, shoulder(z) + .03f); } return q; }, r.y > 1 || r.x < -1 ? PAINT : DARK, r.y > 1 || r.x < -1 ? .2f : .7f, {o,.3f,0});
            patch(fine ? 20 : 5, fine ? 2 : 1, [&](float u, float t) { float z = mixf(-1.36f, .34f, u); V3 q = glassAt(z, 1, .004f); return V3{q.x - o * .05f * t, q.y - .035f * (1 - t) + .016f * t, z}; }, PAINT, .2f, {o,.6f,0});
            for (float c : {-WZ, WZ}) wheel(o, c, DARK, STEEL);
        }
        // Middle panels: bonnet, windscreen, roof, rear window, boot.
        auto across = [&](float z0, float z1, int n, float inset, auto y, V3 col, float al, float bow, V3 out) { patch(fine ? 12 : 3, fine ? n : std::max(1, n / 4), [&](float u, float t) { float z = mixf(z0, z1, t), x = u * 2 - 1, w = inset < 0 ? halfW(z) * 1.f - .165f : 0; if (inset >= 0) { float Y = y(z), lo = shoulder(z) + .030f; w = halfW(z) - .075f - .19f * sat((Y - lo) / .50f) - inset; } return V3{x * w, y(z) + bow * (1 - x * x), z}; }, col, al, out); };
        auto deck = [](float z) { return shoulder(z) + .045f; }; auto roof = [](float z) { static const float K[][2] = {{-1.62f,1.0f},{-1.02f,1.40f},{-.55f,1.475f},{.15f,1.47f},{1.24f,.96f}}; return track(K, 5, z); };
        across(1.10f, LEN, 12, -1, deck, PAINT, .2f, .035f, {0,1,.2f}); across(-LEN, -1.50f, 8, -1, deck, PAINT, .2f, .020f, {0,1,-.2f});
        across(.22f, 1.24f, 8, .0f, roof, GLASS, .5f, .030f, {0,1,.8f}); across(-1.04f, .24f, 10, .0f, [&](float z) { return roof(z) + .012f; }, PAINT, .2f, .035f, {0,1,0}); across(-1.62f, -1.02f, 5, .0f, roof, GLASS, .5f, .025f, {0,1,-.8f});
        // Ends: bumpers curve round, with a grille, lamps and plates.
        for (int e = -1; e <= 1; e += 2) { float o = float(e), w = halfW(LEN * o), top = shoulder(LEN * o) + .045f;
            patch(fine ? 14 : 4, fine ? 8 : 2, [&](float u, float t) { float x = u * 2 - 1, y = mixf(.235f, top, t), b = .075f * sinf(PI * std::min(1.f, t * 1.05f)) * (1 - .55f * x * x * x * x); return V3{x * w * mixf(.93f, 1.f, sat(t * 3)), y, o * (LEN + b * (1 - x * x * .35f) - .012f)}; }, PAINT, .2f, {0,0,o});
            slab({0, .315f, o * (LEN + .045f)}, {w * .80f,.050f,.030f}, DARK, .7f);
            if (e > 0) { slab({0, .50f, LEN + .062f}, {.30f,.060f,.012f}, DARK * .6f, .7f); if (fine) for (int i = 0; i < 4; i++) slab({0, .462f + i * .026f, LEN + .074f}, {.285f,.004f,.004f}, STEEL * .8f, .8f); }
            slab({0, e > 0 ? .345f : .56f, o * (LEN + .078f)}, {.24f,.050f,.006f}, {.78f,.77f,.70f}, .7f);
            for (int s = -1; s <= 1; s += 2) { V3 c{s * w * .74f, e > 0 ? .545f : .66f, o * (LEN + .018f)}; slab(c, {.135f,.062f,.045f}, DARK, .7f); slab(c + V3{0,0,o * .012f}, {.122f,.050f,.040f}, e > 0 ? V3{1,.94f,.80f} : V3{.85f,.05f,.03f}, 1); } }
        slab({0, .22f, 0}, {.72f,.02f,2.1f}, DARK * .3f, .7f); // underneath
    }
    // A box lorry: a flat-nosed cab, a tall ribbed body behind it, twin rear axles. Its roof is at TRUCK_TOP.
    static constexpr float TRUCK_TOP = 3.35f;
    void buildTruck() {
        const V3 PAINT{.05f,.07f,.08f}, DARK{.035f,.036f,.04f}, GLASS{.05f,.07f,.08f}, STEEL{.62f,.63f,.65f}, BOX{.60f,.59f,.55f}; const float F = 3.55f, B = -4.15f, C = 1.75f;
        // cab: side profile swept across, with a leaning windscreen
        const V2 pr[] = {{F,.42f},{F + .03f,1.15f},{F - .02f,1.42f},{F - .34f,2.42f},{F - .55f,2.60f},{C,2.64f}}; for (int i = 0; i < 5; i++) { V2 a = pr[i], b = pr[i + 1]; const bool g = i == 2; float w = g ? .98f : 1.08f; V3 n = norm(V3{0, a.x - b.x + .001f, b.y - a.y}); uint32_t c = rgba(g ? GLASS : PAINT, g ? .5f : .2f); V3 p{-w,a.y,a.x}, q{w,a.y,a.x}, r{w,b.y,b.x}, t{-w,b.y,b.x}; tri(p, q, r, n, n, n, c); tri(p, r, t, n, n, n, c);
            if (g) for (int s = -1; s <= 1; s += 2) { V3 u{s * .98f,a.y,a.x + .004f}, v2{s * 1.08f,a.y,a.x + .004f}, x{s * 1.08f,b.y,b.x + .004f}, y{s * .98f,b.y,b.x + .004f}; tri(u, v2, x, n, n, n, rgba(PAINT, .2f)); tri(u, x, y, n, n, n, rgba(PAINT, .2f)); } }
        for (int s = -1; s <= 1; s += 2) { float x = s * 1.08f; V3 n{float(s),0,0}; for (int i = 0; i < 5; i++) { V2 a = pr[i], b = pr[i + 1]; tri({x,a.y,a.x}, {x,b.y,b.x}, {x,1.2f,C}, n, n, n, rgba(PAINT, .2f)); } tri({x,.42f,F}, {x,1.2f,C}, {x,.42f,C}, n, n, n, rgba(PAINT, .2f));
            slab({s * 1.085f, 1.86f, 2.52f}, {.006f,.36f,.46f}, GLASS, .5f); slab({s * 1.10f, 1.22f, 2.05f}, {.014f,.018f,.09f}, STEEL, .8f); slab({s * 1.27f, 1.95f, 3.20f}, {.10f,.22f,.05f}, DARK, .7f); slab({s * 1.02f, .36f, 2.0f}, {.10f,.05f,.24f}, DARK, .7f);
            slab({s * .78f, .80f, F + .035f}, {.17f,.09f,.03f}, {1,.94f,.80f}, 1); slab({s * .92f, .74f, B - .03f}, {.10f,.13f,.03f}, {.85f,.05f,.03f}, 1); slab({s * 1.0f, .62f, -.35f}, {.06f,.14f,1.5f}, DARK, .7f); }
        slab({0, 1.02f, F + .035f}, {.52f,.13f,.02f}, DARK * .6f, .7f); if (fine) for (int i = 0; i < 4; i++) slab({0, .93f + i * .06f, F + .058f}, {.50f,.010f,.006f}, STEEL * .8f, .8f); slab({0, .46f, F + .05f}, {1.08f,.13f,.08f}, DARK, .7f); slab({0, .72f, -.3f}, {.45f,.12f,3.8f}, DARK * .6f, .7f);
        // the box, a painted band low on its sides, ribs, roof rails and two rear doors
        slab({0, (.98f + TRUCK_TOP) / 2, (C - .14f + B) / 2}, {1.22f, (TRUCK_TOP - .98f) / 2, (C - .14f - B) / 2}, BOX, .7f); for (int s = -1; s <= 1; s += 2) { slab({s * 1.225f, 1.30f, (C - .14f + B) / 2}, {.008f,.20f,(C - .2f - B) / 2}, PAINT, .2f); slab({s * 1.20f, TRUCK_TOP - .04f, (C - .14f + B) / 2}, {.05f,.05f,(C - .14f - B) / 2}, STEEL * .7f, .8f); if (fine) { for (int i = 0; i < 11; i++) slab({s * 1.225f, 2.38f, B + .35f + i * .5f}, {.014f,.86f,.022f}, BOX * .8f, .7f); slab({s * .30f, 2.1f, B - .02f}, {.018f,1.05f,.02f}, STEEL, .8f); } }
        slab({0, 2.1f, B - .006f}, {.012f,1.10f,.008f}, DARK, .7f); slab({0, .50f, B - .02f}, {1.1f,.07f,.05f}, DARK, .7f);
        // wheels: the car's, larger and set wider
        for (float z : {2.62f, -1.95f, -3.05f}) for (int s = -1; s <= 1; s += 2) { size_t from = v.size(); wheel(float(s), 0, DARK, STEEL); for (size_t i = from; i < v.size(); i++) { V3& q = v[i].p; q = {q.x + s * .22f, q.y * 1.5f, q.z * 1.5f + z}; } }
    }
    void wheel(float s, float cz, V3 DARK, V3 STEEL) {
        struct Pr { float r, x; V3 c; float a; }; const Pr pr[] = {{WR - .035f,-.105f,DARK,.7f},{WR - .008f,-.095f,DARK,.7f},{WR,-.070f,DARK,.7f},{WR,.055f,DARK,.7f},{WR - .010f,.078f,DARK,.7f},{WR - .075f,.092f,DARK,.7f},{WR - .092f,.086f,DARK,.7f},{WR - .092f,.086f,STEEL,.8f},{WR - .104f,.078f,STEEL,.8f},{WR - .118f,.030f,STEEL * .5f,.8f}};
        const int S = fine ? 28 : 9; const float X = .775f; for (int i = 0; i + 1 < int(sizeof pr / sizeof *pr); i++) { if (i == 6 || (!fine && (i == 0 || i == 2 || i == 5))) if (fine || i == 6) continue; const Pr &a = pr[i], &b = pr[i + 1]; float dr = b.r - a.r, dx = b.x - a.x, l = std::max(hypotf(dr, dx), 1e-5f), nr = dx / l, nx = -dr / l;
            for (int k = 0; k < S; k++) { V3 q[4], n[4]; for (int j = 0; j < 4; j++) { float g = 2 * PI * (k + (j == 1 || j == 2)) / S; const Pr& e = j < 2 ? a : b; V3 d{0, sinf(g), cosf(g)}; q[j] = V3{s * (X + e.x), WR, cz} + d * e.r; n[j] = V3{s * nx,0,0} + d * nr; } uint32_t c = rgba(b.c, b.a); tri(q[0], q[1], q[2], n[0], n[1], n[2], c); tri(q[0], q[2], q[3], n[0], n[2], n[3], c); } }
        V3 out{s,0,0}, m{s * (X + .028f), WR, cz}; for (int k = 0; k < S; k++) { float a = 2 * PI * k / S, b = 2 * PI * (k + 1) / S, r = WR - .11f; tri(m, m + V3{0,sinf(a),cosf(a)} * r, m + V3{0,sinf(b),cosf(b)} * r, out, out, out, rgba(DARK * .5f, .7f)); }
        const int K = fine ? 5 : 0; for (int k = 0; k < K; k++) for (int h = -1; h <= 1; h += 2) { float a = 2 * PI * k / K + .3f, w = .16f; V3 d{0,sinf(a),cosf(a)}, t{0,cosf(a),-sinf(a)}; auto P = [&](float r, float q, float x) { return V3{s * (X + x), WR, cz} + d * r + t * (q * h); }; V3 a0 = P(.03f, .008f, .070f), a1 = P(.03f, .040f, .058f), b0 = P(WR - .100f, .022f, .080f), b1 = P(WR - .100f, .022f + w * .24f, .070f), c1 = P(WR - .100f, .022f + w * .24f, .035f), c0 = P(.03f, .040f, .030f); V3 n1 = norm(out + t * (.35f * h)), n2 = t * float(h); uint32_t c = rgba(STEEL, .8f); tri(a0, a1, b1, out, n1, n1, c); tri(a0, b1, b0, out, n1, out, c); tri(a1, c0, c1, n2, n2, n2, c); tri(a1, c1, b1, n2, n2, n2, c); }
        if (fine) for (int k = 0; k < 12; k++) { float a = 2 * PI * k / 12, b = 2 * PI * (k + 1) / 12; V3 da{0,sinf(a),cosf(a)}, db{0,sinf(b),cosf(b)}, h{s * (X + .078f), WR, cz}, g{s * (X + .066f), WR, cz}; tri(h, h + da * .034f, h + db * .034f, out, norm(out + da * .5f), norm(out + db * .5f), rgba(STEEL * .8f, .8f)); tri(h + da * .034f, g + da * .042f, g + db * .042f, da, da, db, rgba(STEEL * .8f, .8f)); }
    }
};

// New Manhattan: a generated harbour city. Everything solid is an axis-aligned box, which keeps
// ray casts and collision cheap enough to run several times per frame on an A8.
#include "rooms.h"
City city;

// Materials understood by the city shader.
enum { M_FLAT, M_GLASS, M_PUNCHED, M_BRICK, M_RIBBON, M_STREET, M_ROOF, M_GRASS, M_GLOW, M_PAVE, M_LEAF };

void City::solid(V3 lo, V3 hi, bool anchor) {
    int id = int(boxes.size()); boxes.push_back({lo, hi, anchor});
    for (int z = gi(lo.z); z <= gi(hi.z); z++) for (int x = gi(lo.x); x <= gi(hi.x); x++) grid[z * GN + x].push_back(id);
}
void City::quad(V3 a, V3 b, V3 c, V3 d, V3 n, V3 col, V2 uv, int mat, int seed) {
    uint32_t i = uint32_t(verts.size()); uint32_t N = snorm(n), C = rgba(col);
    bool side = false;
    auto v = [&](V3 p, V2 t, int ex, int ey) { verts.push_back({p, N, C, t, uint8_t(mat), uint8_t(seed), uint8_t(fine), 0}); (void)ex; (void)ey; (void)side; };
    v(a, {0, 0}, 0, 0); v(b, {uv.x, 0}, 255, 0); v(c, {uv.x, uv.y}, 255, 255); v(d, {0, uv.y}, 0, 255);
    for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) idx.push_back(i + k);
}
void City::box(V3 l, V3 h, V3 col, int mat, int seed, V3 roof, bool bottom) {
    // Window materials take whole bays and floors, so no window is ever cut at a corner.
    bool win = mat >= M_GLASS && mat <= M_RIBBON;
    float bay = mat == M_GLASS ? 2.2f : mat == M_RIBBON ? 4.2f : 2.7f;
    auto n = [&](float w) { return win ? std::max(1.f, roundf(w / bay)) : w; };
    float ht = win ? std::max(1.f, roundf((h.y - l.y) / 3.2f)) : h.y - l.y, wx = n(h.x - l.x), wz = n(h.z - l.z);
    quad({l.x,l.y,h.z}, {h.x,l.y,h.z}, {h.x,h.y,h.z}, {l.x,h.y,h.z}, {0,0,1}, col, {wx, ht}, mat, seed);
    quad({h.x,l.y,l.z}, {l.x,l.y,l.z}, {l.x,h.y,l.z}, {h.x,h.y,l.z}, {0,0,-1}, col, {wx, ht}, mat, seed + 1);
    quad({h.x,l.y,h.z}, {h.x,l.y,l.z}, {h.x,h.y,l.z}, {h.x,h.y,h.z}, {1,0,0}, col, {wz, ht}, mat, seed + 2);
    quad({l.x,l.y,l.z}, {l.x,l.y,h.z}, {l.x,h.y,h.z}, {l.x,h.y,l.z}, {-1,0,0}, col, {wz, ht}, mat, seed + 3);
    quad({l.x,h.y,h.z}, {h.x,h.y,h.z}, {h.x,h.y,l.z}, {l.x,h.y,l.z}, {0,1,0}, roof, {h.x-l.x, h.z-l.z}, win ? M_ROOF : mat == M_PAVE ? M_PAVE : mat == M_GRASS ? M_GRASS : mat, seed);
    if (bottom) quad({l.x,l.y,l.z}, {h.x,l.y,l.z}, {h.x,l.y,h.z}, {l.x,l.y,h.z}, {0,-1,0}, col, {1,1}, M_FLAT, seed);
}
void City::tube(V3 b, float r0, float r1, float h, int sides, V3 col, int mat) {
    round = true;
    for (int i = 0; i < sides; i++) {
        float a = i * 2 * PI / sides, c = (i + 1) * 2 * PI / sides;
        V3 p{sinf(a), 0, cosf(a)}, q{sinf(c), 0, cosf(c)};
        quad(b + p * r0, b + q * r0, b + q * r1 + V3{0,h,0}, b + p * r1 + V3{0,h,0}, norm(p + q), col, {1, h}, mat, 0);
        if (r1 > .05f) quad(b + V3{0,h,0}, b + p * r1 + V3{0,h,0}, b + q * r1 + V3{0,h,0}, b + V3{0,h,0}, {0,1,0}, col, {1,1}, mat, 0);
    }
    round = false;
}
void City::blob(V3 c, float r, float squash, V3 col, Rng&) { // tree crown: overlapping masses of leaves under one skin
    const int S = 11, R = 7, N = 7; Rng g{uint32_t(fabsf(c.x * 91.7f + c.z * 57.3f) * 16) + 4099}; for (int i = 0; i < 6; i++) g.next(); V3 lobe[N]; float lr[N];
    for (int i = 0; i < N; i++) { float a = i * 2.4f + g.f(0, .9f), q = i ? g.f(.40f, .60f) : .06f; lobe[i] = {sinf(a) * q, i ? g.f(-.32f, .52f) : .10f, cosf(a) * q}; lr[i] = i ? g.f(.40f, .58f) : .66f; }
    uint32_t base = uint32_t(verts.size());
    for (int j = 0; j <= R; j++) for (int i = 0; i <= S; i++) {
        float t = j * PI / R, a = (i % S) * 2 * PI / S + (j & 1) * .28f, best = .2f; V3 n{sinf(t) * sinf(a), cosf(t), sinf(t) * cosf(a)}, m = n;
        for (int k = 0; k < N; k++) { float b = dot(n, lobe[k]), q = lr[k] * lr[k] - dot(lobe[k], lobe[k]) + b * b; if (q > 0 && b + sqrtf(q) > best) { best = b + sqrtf(q); m = norm(n * best - lobe[k]); } }
        float open = sat((best - .55f) / .45f); verts.push_back({c + V3{n.x, n.y * squash, n.z} * (best * r), snorm(m), rgba(col * ((.62f + .38f * open) * (.72f + .28f * (n.y * .5f + .5f)))), {0, 0}, M_LEAF, 0, 0, 0});
    }
    for (int j = 0; j < R; j++) for (int i = 0; i < S; i++) {
        uint32_t a = base + j * (S + 1) + i, b = a + S + 1;
        if (j) { for (uint32_t k : {a, b, a + 1}) idx.push_back(k); } if (j < R - 1) for (uint32_t k : {a + 1, b, b + 1}) idx.push_back(k);
    }
}
void City::roofKit(V3 l, V3 h, Rng& g) {
    float w = h.x - l.x, d = h.z - l.z, y = h.y;
    V3 trim{.68f, .65f, .59f};
    // Parapet: visual only, so running off an edge never catches a foot.
    float t = .35f, ph = .5f;
    box({l.x, y, l.z}, {h.x, y + ph, l.z + t}, trim, M_FLAT, 0, trim);
    box({l.x, y, h.z - t}, {h.x, y + ph, h.z}, trim, M_FLAT, 0, trim);
    box({l.x, y, l.z + t}, {l.x + t, y + ph, h.z - t}, trim, M_FLAT, 0, trim);
    box({h.x - t, y, l.z + t}, {h.x, y + ph, h.z - t}, trim, M_FLAT, 0, trim);
    if (w < 11 || d < 11) return;
    { // small fittings along the parapet: a duct, extractor cowls, a run of pipe
        fine = true; Rng q{uint32_t(fabsf(l.x * 13.7f + l.z * 71.3f) * 16) + 771}; for (int i = 0; i < 6; i++) q.next(); V3 zinc{.60f,.62f,.62f}, dark{.34f,.35f,.36f};
        float a = l.x + q.f(1.2f, 3), e = std::min(h.x - 1.2f, a + q.f(4, 9)), zz = q.i(2) ? l.z + 1.0f : h.z - 1.0f; box({a, y + .12f, zz - .28f}, {e, y + .62f, zz + .28f}, zinc, M_FLAT, 0, zinc); box({a - .1f, y, zz - .36f}, {a + .5f, y + .95f, zz + .36f}, zinc, M_FLAT, 0, zinc);
        for (int i = 0; i < 3; i++) { V3 c{q.i(2) ? l.x + 1.1f : h.x - 1.1f, y, q.f(l.z + 2, h.z - 2)}; tube(c, .15f, .15f, .55f, 6, zinc, M_FLAT); tube(c + V3{0,.5f,0}, .30f, .16f, .22f, 6, dark, M_FLAT); }
        float px = q.i(2) ? l.x + .55f : h.x - .55f; box({px - .07f, y + .10f, l.z + 1.4f}, {px + .07f, y + .24f, h.z - 1.4f}, dark, M_FLAT, 0, dark); fine = false;
    }
    int n = 1 + g.i(3);
    for (int i = 0; i < n; i++) {
        V3 c{g.f(l.x + 4, h.x - 4), y, g.f(l.z + 4, h.z - 4)};
        float k = g.f();
        if (k < .3f && w > 14) { // cistern on legs
            for (int q = 0; q < 4; q++) { V3 o{q & 1 ? 1.1f : -1.1f, 0, q & 2 ? 1.1f : -1.1f}; box(c + o - V3{.1f,0,.1f}, c + o + V3{.1f,2.6f,.1f}, {.25f,.24f,.24f}, M_FLAT, 0, trim); }
            tube(c + V3{0,2.5f,0}, 1.8f, 1.8f, 3, 10, {.56f,.43f,.33f}, M_FLAT);
            tube(c + V3{0,5.5f,0}, 2.f, .1f, 1.1f, 10, {.36f,.35f,.34f}, M_FLAT); for (int k = 0; k < 3; k++) tube(c + V3{0,2.75f + k * 1.15f,0}, 1.84f, 1.84f, .09f, 10, {.30f,.29f,.28f}, M_FLAT);
            solid(c - V3{1.6f,0,1.6f}, c + V3{1.6f,5.8f,1.6f}, true);
        } else if (k < .72f) { // plant room / air handler
            V3 s{g.f(1.2f, 2.6f), g.f(1.4f, 3), g.f(1.2f, 2.6f)};
            box(c - V3{s.x,0,s.z}, c + s, {.74f,.78f,.80f}, M_FLAT, 0, {.58f,.62f,.66f});
            solid(c - V3{s.x,0,s.z}, c + s, true);
        } else { // antenna
            float a = g.f(6, 13);
            tube(c, .12f, .04f, a, 5, {.52f,.50f,.48f}, M_FLAT);
            box(c + V3{-.9f, a * .6f, -.05f}, c + V3{.9f, a * .6f + .1f, .05f}, trim, M_FLAT, 0, trim);
        }
    }
}
void City::building(float x0, float z0, float x1, float z1, float h, Rng& g) {
    static const V3 warm[] = {{.58f,.37f,.31f}, {.71f,.65f,.55f}, {.75f,.72f,.66f}, {.48f,.34f,.30f}, {.68f,.60f,.50f}, {.58f,.59f,.58f}, {.61f,.46f,.38f}};
    static const V3 cool[] = {{.50f,.55f,.58f}, {.37f,.40f,.43f}, {.50f,.48f,.44f}, {.33f,.37f,.41f}};
    int mat = h > 85 ? (g.f() < .55f ? M_GLASS : M_RIBBON) : h > 45 ? (g.f() < .3f ? M_RIBBON : M_PUNCHED) : (g.f() < .55f ? M_BRICK : M_PUNCHED);
    V3 col = mat == M_GLASS ? cool[g.i(4)] : warm[g.i(7)];
    col = col * g.f(.88f, 1.08f);
    int seed = g.i(250), tiers = h > 110 ? 3 : h > 50 ? 1 + g.i(2) : 1;
    float y = .18f; V3 lo{x0, y, z0}, hi{x1, y, z1};
    h = roundf(h / 3.7f) * 3.7f;
    lots.push_back({{x0, 0, z0}, {x1, h, z1}, false});
    for (int t = 0; t < tiers; t++) {
        float top = t == tiers - 1 ? h : roundf(h * (tiers == 2 ? .62f : t ? .8f : .48f) / 3.7f) * 3.7f;
        hi.y = top + .18f;
        V3 roof = V3{.57f,.56f,.54f} * g.f(.8f, 1.15f);
        box(lo, hi, col, mat, seed, roof);
        solid(lo, hi, true);
        if (t == 0 && h < 60 && mat != M_GLASS) { // cornice
            V3 c = col * .82f; box({lo.x - .4f, hi.y - .9f, lo.z - .4f}, {hi.x + .4f, hi.y - .02f, hi.z + .4f}, c, M_FLAT, 0, c, true);
        }
        if (t == tiers - 1) {
            roofKit(lo, hi, g);
            // A clear standing spot: the candidate nearest the middle with nothing built on it.
            if (hi.x - lo.x > 9 && hi.z - lo.z > 9) { V3 c{(lo.x + hi.x) / 2, hi.y, (lo.z + hi.z) / 2}, best; float bd = 1e9f; for (int q = 0; q < 25; q++) { V3 s = c + V3{(q % 5 - 2) * (hi.x - lo.x - 6) / 4, 0, (q / 5 - 2) * (hi.z - lo.z - 6) / 4}; bool free = true;
                for (size_t b = boxes.size(); b-- > 0 && boxes.size() - b < 8;) { const Box& k = boxes[b]; if (k.hi.y > s.y + .2f && k.lo.y < s.y + 2 && s.x > k.lo.x - 1.9f && s.x < k.hi.x + 1.9f && s.z > k.lo.z - 1.9f && s.z < k.hi.z + 1.9f) free = false; } float d = len(s - c); if (free && d < bd) { bd = d; best = s; } } if (bd < 1e8f) perches.push_back(best); }
        }
        float in = std::min(hi.x - lo.x, hi.z - lo.z) * g.f(.10f, .18f);
        lo = {lo.x + in, hi.y, lo.z + in}; hi = {hi.x - in, 0, hi.z - in};
    }
}
void City::build() {
    Rng g{90211};
    auto begin = [&] { Chunk c; c.first = int(idx.size()); chunks.push_back(c); };
    auto end = [&](size_t v0) {
        Chunk& c = chunks.back(); c.count = int(idx.size()) - c.first; c.lo = {1e9f,1e9f,1e9f}; c.hi = {-1e9f,-1e9f,-1e9f};
        auto wall = [&](uint32_t i) { return verts[i].mat >= M_GLASS && verts[i].mat <= M_RIBBON; };  // two shaders, two ranges
        std::vector<uint32_t> a, b, s; for (size_t i = size_t(c.first); i < idx.size(); i += 3) { auto& o = wall(idx[i]) ? a : verts[idx[i]].ex ? s : b; o.insert(o.end(), {idx[i], idx[i + 1], idx[i + 2]}); }
        c.walls = int(a.size()); c.fine = int(s.size()); a.insert(a.end(), b.begin(), b.end()); a.insert(a.end(), s.begin(), s.end()); std::copy(a.begin(), a.end(), idx.begin() + c.first);
        for (size_t i = v0; i < verts.size(); i++) { V3 p = verts[i].p; c.lo = {std::min(c.lo.x,p.x),std::min(c.lo.y,p.y),std::min(c.lo.z,p.z)}; c.hi = {std::max(c.hi.x,p.x),std::max(c.hi.y,p.y),std::max(c.hi.z,p.z)}; }
    };
    // Streets, split so the shading interpolates well.
    size_t v0 = 0; begin();
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) {
        float s = SHORE / 2, x = -SHORE + i * s, z = -SHORE + j * s;
        quad({x,0,z+s}, {x+s,0,z+s}, {x+s,0,z}, {x,0,z}, {0,1,0}, {.46f,.47f,.56f}, {1,1}, M_STREET, 0);
    }
    for (int s = 0; s < 4; s++) { // harbour wall
        V3 a = s < 2 ? V3{-SHORE, -4, s ? SHORE - 1 : -SHORE} : V3{s & 1 ? SHORE - 1 : -SHORE, -4, -SHORE};
        V3 b = s < 2 ? V3{SHORE, .9f, a.z + 1} : V3{a.x + 1, .9f, SHORE};
        box(a, b, {.63f,.58f,.50f}, M_FLAT, 0, {.70f,.65f,.57f});
    }
    solid({-SHORE, -5, -SHORE}, {SHORE, 0, SHORE}, false);
    end(v0);
    V2 mid{40, -50};
    for (int j = 0; j < BLOCKS; j++) for (int i = 0; i < BLOCKS; i++) {
        v0 = verts.size(); begin();
        float x0 = -HALF + i * PITCH + STREET / 2, z0 = -HALF + j * PITCH + STREET / 2, S = PITCH - STREET, x1 = x0 + S, z1 = z0 + S;
        bool park = (i == 3 && j == 3) || (i == 8 && j == 8) || (i == 2 && j == 9) || (i == 9 && j == 2);
        bool spire = i == 6 && j == 5, clock = i == 4 && j == 8;
        box({x0,0,z0}, {x1,.18f,z1}, {.70f,.66f,.62f}, M_PAVE, 0, park ? V3{.45f,.72f,.34f} : V3{.80f,.76f,.70f});
        if (park) quad({x0+4,.2f,z1-4}, {x1-4,.2f,z1-4}, {x1-4,.2f,z0+4}, {x0+4,.2f,z0+4}, {0,1,0}, {.46f,.76f,.34f}, {S-8,S-8}, M_GRASS, 0);
        solid({x0,-1,z0}, {x1,.18f,z1}, false);
        float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, dist = hypotf(cx - mid.x, cz - mid.y);
        float core = expf(-dist * dist / (2 * 170 * 170)), second = expf(-(powf(cx + 260, 2) + powf(cz - 230, 2)) / (2 * 110 * 110));
        auto height = [&] { float k = std::max(core, second * .6f); return 20 + g.f(0, 26) + k * g.f(38, 135); };
        auto tree = [&](float x, float z, float k) {
            float h = g.f(2.6f, 3.8f) * k; tube({x,.18f,z}, .2f * k, .13f * k, h + .6f, 5, {.32f,.24f,.18f}, M_FLAT);
            V3 leaf = mix3({.31f,.43f,.21f}, {.47f,.50f,.24f}, g.f());
            blob({x, h + 1.7f * k, z}, 1.9f * k, .9f, leaf, g);
        };
        if (park) {
            for (int k = 0; k < 26; k++) tree(g.f(x0 + 7, x1 - 7), g.f(z0 + 7, z1 - 7), g.f(1.1f, 2.f));
            // Bandstand in the middle: something to land on.
            box({cx-6,.18f,cz-6}, {cx+6,1.f,cz+6}, {.75f,.70f,.62f}, M_FLAT, 0, {.75f,.70f,.62f}); solid({cx-6,0,cz-6}, {cx+6,1,cz+6}, false);
            for (int q = 0; q < 4; q++) { V3 p{cx + (q&1 ? 5.2f : -5.2f), 1, cz + (q&2 ? 5.2f : -5.2f)}; box(p-V3{.2f,0,.2f}, p+V3{.2f,5,.2f}, {.85f,.8f,.72f}, M_FLAT, 0, {}); solid(p-V3{.2f,0,.2f}, p+V3{.2f,5,.2f}, false); }
            box({cx-7,6,cz-7}, {cx+7,6.6f,cz+7}, {.32f,.45f,.43f}, M_FLAT, 0, {.32f,.45f,.43f}, true); solid({cx-7,6,cz-7}, {cx+7,6.6f,cz+7}, true);
        } else if (clock) { // clock tower on its own square
            V3 c{.62f,.45f,.37f}, t{.71f,.66f,.57f}, iron{.17f,.17f,.18f}; box({cx-7,.18f,cz-7}, {cx+7,70,cz+7}, c, M_BRICK, 40, c); solid({cx-7,0,cz-7}, {cx+7,70,cz+7}, true); box({cx-8.2f,70,cz-8.2f}, {cx+8.2f,84,cz+8.2f}, t, M_FLAT, 0, t, true); solid({cx-8.2f,70,cz-8.2f}, {cx+8.2f,84,cz+8.2f}, true);
            for (int q = 0; q < 4; q++) { V3 o = yawDir(q * PI / 2), r = yawRight(q * PI / 2), m = V3{cx,77,cz} + o * 8.25f; round = true; for (int k = 0; k < 24; k++) { float a = k*2*PI/24, b = (k+1)*2*PI/24; V3 A = m + r*(sinf(a)*5.4f) + V3{0,cosf(a)*5.4f,0}, B = m + r*(sinf(b)*5.4f) + V3{0,cosf(b)*5.4f,0}; quad(m, A, B, m, o, {.80f,.78f,.71f}, {1,1}, M_GLOW, 0); V3 z = m + o * .05f; quad(z + (A - m), z + (A - m) * 1.10f, z + (B - m) * 1.10f, z + (B - m), o, iron, {1,1}, M_FLAT, 0); if (k % 2 == 0) { V3 u = norm(A - m), s = cross(o, u) * (k % 6 ? .13f : .24f); quad(z + u*4.2f + s, z + u*4.2f - s, z + u*5.1f - s, z + u*5.1f + s, o, iron, {1,1}, M_FLAT, 0); } } round = false;
                auto hand = [&](float a, float l, float w) { V3 u = r*sinf(a) + V3{0,cosf(a),0}, s = r*cosf(a) - V3{0,sinf(a),0}, z = m + o*.06f; quad(z + s*w, z - s*w, z - s*w*.5f + u*l, z + s*w*.5f + u*l, o, iron, {1,1}, M_FLAT, 0); }; hand(.8f + q*.07f, 3.f, .35f); hand(2.9f + q*.13f, 4.6f, .22f); }
            box({cx-5,84,cz-5}, {cx+5,85.2f,cz+5}, c, M_FLAT, 0, c); solid({cx-5,84,cz-5}, {cx+5,85.2f,cz+5}, true); lots.push_back({{cx-8,0,cz-8}, {cx+8,84,cz+8}, true}); landmarks.push_back({cx, 85.2f, cz});
        } else if (spire) { // Apex Tower, the landmark you can steer by
            V3 c{.36f,.38f,.41f}; float hw[] = {24, 18, 13}, top[] = {96, 170, 244}; float y = .18f;
            for (int t = 0; t < 3; t++) {
                V3 lo{cx-hw[t],y,cz-hw[t]}, hi{cx+hw[t],top[t],cz+hw[t]};
                box(lo, hi, c, M_GLASS, 7, {.50f,.47f,.42f}); solid(lo, hi, true); y = top[t];
                box({lo.x-.5f,top[t]-1.4f,lo.z-.5f}, {hi.x+.5f,top[t]-.02f,hi.z+.5f}, {.50f,.44f,.35f}, M_FLAT, 0, {.50f,.44f,.35f}, true);
            }
            lots.push_back({{cx-24,0,cz-24}, {cx+24,244,cz+24}, true}); spireRoof = {cx, 244, cz};
            for (int q = 0; q < 4; q++) tube({cx + (q&1 ? 11.5f : -11.5f), 244, cz + (q&2 ? 11.5f : -11.5f)}, .4f, .1f, 26, 6, {.50f,.44f,.35f}, M_FLAT);
        } else {
            float in = 4.5f, X0 = x0 + in, Z0 = z0 + in, X1 = x1 - in, Z1 = z1 - in; float k = g.f();
            if (k < .16f) building(X0 + 4, Z0 + 4, X1 - 4, Z1 - 4, height() * 1.15f, g);
            else {
                float sx = X0 + (X1 - X0) * g.f(.38f, .62f), sz = Z0 + (Z1 - Z0) * g.f(.38f, .62f), a = 2.6f; // alleys
                if (k < .40f) { building(X0, Z0, sx - a, Z1, height(), g); building(sx + a, Z0, X1, Z1, height(), g); }
                else if (k < .60f) { building(X0, Z0, X1, sz - a, height(), g); building(X0, sz + a, sx - a, Z1, height(), g); building(sx + a, sz + a, X1, Z1, height(), g); }
                else { building(X0, Z0, sx - a, sz - a, height(), g); building(sx + a, Z0, X1, sz - a, height(), g); building(X0, sz + a, sx - a, Z1, height(), g); building(sx + a, sz + a, X1, Z1, height(), g); }
            }
        }
        for (int e = 0; e < 4; e++) for (int k = 0; k < 4; k++) { // kerb trees and lamps
            float t = 8 + k * (S - 16) / 3, x = e == 0 ? x0 + t : e == 1 ? x1 - t : e == 2 ? x0 + 1.6f : x1 - 1.6f, z = e == 0 ? z0 + 1.6f : e == 1 ? z1 - 1.6f : e == 2 ? z0 + t : z1 - t;
            if (k & 1) {
                tube({x,.18f,z}, .09f, .06f, 5.6f, 5, {.18f,.22f,.22f}, M_FLAT);
                V3 o = e == 0 ? V3{0,0,-1} : e == 1 ? V3{0,0,1} : e == 2 ? V3{-1,0,0} : V3{1,0,0}; V3 p = V3{x,5.6f,z} + o * .9f; lampHeads.push_back(p);
                box(p - V3{.45f,.05f,.45f}, p + V3{.45f,.12f,.45f}, {1.f,.80f,.50f}, M_GLOW, 0, {.2f,.2f,.2f}, true);
                quad(p + V3{-.4f,-.06f,-.4f}, p + V3{.4f,-.06f,-.4f}, p + V3{.4f,-.06f,.4f}, p + V3{-.4f,-.06f,.4f}, {0,-1,0}, {1.f,.80f,.50f}, {1,1}, M_GLOW, 0);
            } else if (g.f() < .75f) tree(x, z, 1);
        }
        end(v0);
    }
    // The old elevated line, now a walkway above the avenue.
    v0 = verts.size(); begin();
    float vz = -3 * PITCH;
    for (int i = 0; i < BLOCKS; i++) {
        float x = -HALF + i * PITCH; V3 c{.31f,.41f,.39f};
        box({x,10,vz-3.4f}, {x+PITCH,11.2f,vz+3.4f}, c, M_FLAT, 0, {.62f,.55f,.45f}, true);
        for (int s = -1; s <= 1; s += 2) box({x,11.2f,vz+s*3.2f-.1f}, {x+PITCH,12.1f,vz+s*3.2f+.1f}, {.42f,.36f,.31f}, M_FLAT, 0, {.42f,.36f,.31f});
        for (int k = 0; k < 4; k++) { float px = x + 11 + k * 21; box({px-.5f,0,vz-.5f}, {px+.5f,10,vz+.5f}, c * .85f, M_FLAT, 0, c); solid({px-.5f,0,vz-.5f}, {px+.5f,10,vz+.5f}, false);
            blob({px + 9, 11.8f, vz + (k & 1 ? 1.9f : -1.9f)}, 1.f, .8f, {.36f,.44f,.22f}, g); }
    }
    solid({-HALF,10,vz-3.4f}, {HALF,11.2f,vz+3.4f}, true);
    end(v0);
    { // The Old Light, on the corner of the harbour wall
        v0 = verts.size(); begin(); V3 c{SHORE - 13, 0, -SHORE + 13}; box(c - V3{9,0,9}, c + V3{9,3,9}, {.80f,.76f,.72f}, M_FLAT, 0, {.80f,.76f,.72f}); solid(c - V3{9,0,9}, c + V3{9,3,9}, false);
        for (int k = 0; k < 6; k++) tube(c + V3{0,3 + k*7.f,0}, 4.6f - k*.3f, 4.3f - k*.3f, 7, 14, k & 1 ? V3{.86f,.84f,.79f} : V3{.62f,.25f,.21f}, M_FLAT); solid(c - V3{3.2f,0,3.2f}, c + V3{3.2f,45,3.2f}, true);
        tube(c + V3{0,45,0}, 4.4f, 4.4f, .5f, 14, {.22f,.23f,.24f}, M_FLAT); tube(c + V3{0,45.5f,0}, 2.2f, 2.2f, 3.4f, 10, {1.f,.90f,.55f}, M_GLOW); tube(c + V3{0,48.9f,0}, 3.f, 2.6f, .8f, 14, {.62f,.25f,.21f}, M_FLAT); solid(c + V3{-3.6f,45,-3.6f}, c + V3{3.6f,45.5f,3.6f}, true); solid(c + V3{-2.4f,45,-2.4f}, c + V3{2.4f,49.7f,2.4f}, true); landmarks.push_back(c + V3{0,49.7f,0}); end(v0); }
    { // The Big Wheel
        v0 = verts.size(); begin(); V3 c{-SHORE + 12, 31, 60}; V3 red{.60f,.27f,.23f}, wh{.80f,.78f,.74f}; for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 6; k++) { V3 a{c.x + s*3.6f, k*31/6.f, c.z + e*(13 - k*13/6.f)}; box(a - V3{.5f,0,1.4f}, a + V3{.5f,5.3f,1.4f}, wh, M_FLAT, 0, wh, true); solid(a - V3{.5f,0,1.4f}, a + V3{.5f,5.3f,1.4f}, true); }
        box(c - V3{4.2f,1,1}, c + V3{4.2f,1,1}, red, M_FLAT, 0, red, true); const int N = 32; for (int s = -1; s <= 1; s += 2) for (int k = 0; k < N; k++) { float a = k*2*PI/N, b = (k+1)*2*PI/N; for (float R : {25.f, 14.f}) { V3 A = c + V3{s*2.f, cosf(a)*R, sinf(a)*R}, B = c + V3{s*2.f, cosf(b)*R, sinf(b)*R}, o = norm(A - c - V3{s*2.f,0,0}) * .8f; quad(A - o, B - o, B + o, A + o, {float(s),0,0}, red, {1,1}, M_FLAT, 0); quad(B - o, A - o, A + o, B + o, {float(-s),0,0}, red, {1,1}, M_FLAT, 0); } }
        for (int k = 0; k < 12; k++) { float a = k*PI/6; V3 u{0,cosf(a),sinf(a)}, w{0,-sinf(a),cosf(a)}; for (int s = -1; s <= 1; s += 2) { V3 z = c + V3{s*2.02f,0,0}; quad(z - w*.25f, z + w*.25f, z + w*.25f + u*25, z - w*.25f + u*25, {float(s),0,0}, wh, {1,1}, M_FLAT, 0); quad(z + w*.25f, z - w*.25f, z - w*.25f + u*25, z + w*.25f + u*25, {float(-s),0,0}, wh, {1,1}, M_FLAT, 0); }
            V3 g = c + u*25; static const V3 gc[] = {{.74f,.58f,.27f},{.31f,.47f,.46f},{.46f,.40f,.53f}}; box(g - V3{1.7f,2.6f,1.5f}, g + V3{1.7f,.2f,1.5f}, gc[k%3], M_FLAT, 0, gc[k%3], true); solid(g - V3{1.7f,2.6f,1.5f}, g + V3{1.7f,.2f,1.5f}, true); }
        landmarks.push_back(c + V3{0,25.2f,0}); end(v0); }
    // Harbour cranes.
    for (int k = 0; k < 5; k++) {
        v0 = verts.size(); begin(); float x = -330 + k * 165, z = SHORE - 12; V3 c{.68f,.38f,.21f};
        auto part = [&](V3 a, V3 b) { box(a, b, c, M_FLAT, 0, c, true); solid(a, b, true); };
        for (int q = 0; q < 4; q++) { float px = x + (q&1 ? 8 : -9), pz = z + (q&2 ? 7 : -8); part({px,0,pz}, {px+1.2f,38,pz+1.2f}); }
        part({x-9,38,z-8}, {x+9.2f,40,z+8.2f}); part({x-1.5f,40,z-22}, {x+1.5f,42.4f,z+52}); part({x-1,42.4f,z-2}, {x+1,56,z}); part({x-3,40,z-7}, {x+3,45,z-2.5f});
        end(v0);
    }
    landmarks.insert(landmarks.begin(), spireRoof); std::swap(landmarks[1], landmarks[2]); landmarks.push_back({-330 + 2*165 + 1.f, 45, SHORE - 16.5f});
    landmarks.push_back({-HALF + 3*PITCH + PITCH/2, 6.6f, -HALF + 3*PITCH + PITCH/2}); landmarks.push_back({HALF - 3, 11.2f, -3*PITCH}); landmarks.push_back({-HALF + 9*PITCH + PITCH/2, 1.f, -HALF + 2*PITCH + PITCH/2}); stamp.assign(boxes.size(), 0);
    v0 = verts.size(); begin(); streetDoors(); end(v0);
}
void City::streetDoors() { // for every place, the best building front nearby: solid behind, open pavement ahead, a road beyond
    static const V3 paint[] = {{.20f,.34f,.30f},{.34f,.37f,.40f},{.46f,.22f,.17f},{.62f,.58f,.48f},{.24f,.30f,.44f},{.16f,.17f,.20f},{.52f,.53f,.52f},{.36f,.28f,.20f},{.14f,.13f,.15f},{.30f,.31f,.33f},
        {.30f,.24f,.34f},{.38f,.20f,.18f},{.12f,.12f,.14f},{.22f,.34f,.38f},{.40f,.41f,.42f},{.48f,.34f,.16f},{.70f,.68f,.62f},{.26f,.36f,.44f}};
    for (int k = 0; k < PLACE_N; k++) {
        V2 q = PLACES[k].near; float bd = 1e9f; Door best{{q.x, .18f, q.y}, {0,0,1}}; for (const Lot& l : lots) for (int s = 0; s < 4; s++) {
            if (l.top != (k == PL_OFFICE)) continue; V3 o = yawDir(s * PI / 2), c{(l.lo.x + l.hi.x) / 2, .18f, (l.lo.z + l.hi.z) / 2}, f = c + V3{o.x * (l.hi.x - l.lo.x) / 2, 0, o.z * (l.hi.z - l.lo.z) / 2}, a = f + o * 1.5f; float d = hypotf(f.x - q.x, f.z - q.y); if (d >= bd) continue;
            bool ok = floorAt(f + o * (k == PL_OFFICE ? 13.f : 9.f) + V3{0,.5f,0}) < .1f && ray(a + V3{0,1.2f,0}, o, 8).box < 0 && ray(a + V3{0,1.2f,0}, -o, 3).t < 1.8f; for (const Door& e : doors) ok = ok && len(e.at - a) > 30; if (ok) { bd = d; best = {a, o}; } }
        doors.push_back(best); V3 o = best.out, x = cross({0,1,0}, o), f = best.at - o * 1.5f; auto slab = [&](float x0, float x1, float y0, float y1, float d0, float d1, V3 col, int mat) { V3 a = f + x * x0 + o * d0, b = f + x * x1 + o * d1; box({std::min(a.x, b.x), y0, std::min(a.z, b.z)}, {std::max(a.x, b.x), y1, std::max(a.z, b.z)}, col, mat, 0, col, true); };
        V3 c = paint[k], stone{.60f,.57f,.52f}, dark{.13f,.13f,.14f}; slab(-1.05f, -.72f, .18f, 2.75f, 0, .22f, stone, M_FLAT); slab(.72f, 1.05f, .18f, 2.75f, 0, .22f, stone, M_FLAT); slab(-1.05f, 1.05f, 2.50f, 2.85f, 0, .24f, stone, M_FLAT); slab(-.72f, .72f, .18f, 2.5f, 0, .06f, c, M_FLAT); for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) slab(-.58f + j * .62f, -.04f + j * .62f, .45f + i * .98f, 1.25f + i * .98f, .06f, .09f, c * .82f, M_FLAT); slab(.52f, .60f, 1.10f, 1.22f, .06f, .16f, {.70f,.60f,.36f}, M_FLAT);
        slab(-1.2f, 1.2f, .18f, .30f, 0, .75f, stone * .9f, M_FLAT); slab(-1.35f, 1.35f, 2.95f, 3.07f, 0, 1.15f, c * .8f, M_FLAT); slab(-.20f, .20f, 2.88f, 2.95f, .35f, .75f, {1.f,.84f,.56f}, M_GLOW); slab(1.25f, 1.75f, 1.35f, 2.05f, 0, .05f, dark, M_FLAT); slab(1.30f, 1.70f, 1.40f, 2.00f, .05f, .06f, {.80f,.77f,.68f}, M_FLAT); }
}
bool City::skin(V3 from, V3 to, float before, float past, V3& at) const {
    const float l = len(to - from); if (l < .01f) return false; const V3 d = (to - from) / l; const float t0 = std::max(0.f, l - before); float best = l + past; bool ok = false; const V3 a = from + d * t0, b = from + d * best, lo{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}, hi{std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
    for (const Chunk& c : chunks) { if (c.lo.x > hi.x || c.hi.x < lo.x || c.lo.y > hi.y || c.hi.y < lo.y || c.lo.z > hi.z || c.hi.z < lo.z) continue;
        for (size_t i = size_t(c.first), e = i + size_t(c.count); i < e; i += 3) { const Vtx& v = verts[idx[i]]; if (v.mat == M_LEAF) continue; const V3 u = verts[idx[i + 1]].p - v.p, w = verts[idx[i + 2]].p - v.p, q = cross(d, w); const float k = dot(u, q); if (fabsf(k) < 1e-7f) continue;
            const V3 s = from - v.p; const float x = dot(s, q) / k; if (x < 0 || x > 1) continue; const V3 r = cross(s, u); const float y = dot(d, r) / k; if (y < 0 || x + y > 1) continue; const float t = dot(w, r) / k; if (t >= t0 && t < best) { best = t; ok = true; } } }
    if (ok) at = from + d * best; return ok;
}
Hit City::ray(V3 o, V3 d, float maxT, bool anchorsOnly) const {
    Hit h; h.t = maxT; ++tick;
    V3 inv{1 / (fabsf(d.x) < 1e-7f ? 1e-7f : d.x), 1 / (fabsf(d.y) < 1e-7f ? 1e-7f : d.y), 1 / (fabsf(d.z) < 1e-7f ? 1e-7f : d.z)};
    int cx = gi(o.x), cz = gi(o.z), sx = d.x > 0 ? 1 : -1, sz = d.z > 0 ? 1 : -1;
    auto edge = [&](int c, int s) { return (c + (s > 0)) * CELL - GN * CELL / 2; };
    float tx = (edge(cx, sx) - o.x) * inv.x, tz = (edge(cz, sz) - o.z) * inv.z, enter = 0;
    while (cx >= 0 && cz >= 0 && cx < GN && cz < GN && enter <= h.t) {
        for (int i : grid[cz * GN + cx]) {
            if (stamp[i] == tick) continue;
            stamp[i] = tick; const Box& b = boxes[i]; if (anchorsOnly && !b.anchor) continue;
            float ax = (b.lo.x - o.x) * inv.x, bx = (b.hi.x - o.x) * inv.x, ay = (b.lo.y - o.y) * inv.y, by = (b.hi.y - o.y) * inv.y, az = (b.lo.z - o.z) * inv.z, bz = (b.hi.z - o.z) * inv.z;
            float nx = std::min(ax, bx), ny = std::min(ay, by), nz = std::min(az, bz), t0 = std::max(nx, std::max(ny, nz)), t1 = std::min(std::max(ax, bx), std::min(std::max(ay, by), std::max(az, bz)));
            if (t0 > t1 || t0 < 0 || t0 >= h.t) continue;
            h.t = t0; h.box = i; h.n = t0 == nx ? V3{d.x > 0 ? -1.f : 1.f, 0, 0} : t0 == ny ? V3{0, d.y > 0 ? -1.f : 1.f, 0} : V3{0, 0, d.z > 0 ? -1.f : 1.f};
        }
        if (tx < tz) { enter = tx; tx += CELL * fabsf(inv.x); cx += sx; } else { enter = tz; tz += CELL * fabsf(inv.z); cz += sz; }
    }
    h.p = o + d * h.t; return h;
}
float City::floorAt(V3 p) const {
    float y = -6; near({p.x - .3f, -10, p.z - .3f}, {p.x + .3f, p.y + .6f, p.z + .3f}, [&](const Box& b, int) { if (b.hi.y <= p.y + .6f) y = std::max(y, b.hi.y); });
    return y;
}

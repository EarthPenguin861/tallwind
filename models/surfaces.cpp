// Tiling surface textures, painted pixel by pixel.
#include "sculpt.h"
static float hsh(int x, int y, int z, int s) { uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 2147483647u + uint32_t(s) * 1274126177u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xffffff) / 16777216.f; }
static float sm(float t) { return t * t * (3 - 2 * t); }
static float val(float x, float y, float z, int per, int s) { // tiling value noise, per cells across
    int ix = int(floorf(x)), iy = int(floorf(y)), iz = int(floorf(z)); float fx = sm(x - ix), fy = sm(y - iy), fz = sm(z - iz); auto m = [&](int v) { return ((v % per) + per) % per; }; float r = 0;
    for (int k = 0; k < 8; k++) r += hsh(m(ix + (k & 1)), m(iy + (k >> 1 & 1)), m(iz + (k >> 2)), s) * (k & 1 ? fx : 1 - fx) * (k & 2 ? fy : 1 - fy) * (k & 4 ? fz : 1 - fz); return r;
}
static float fbm(float u, float v, float w, int per, int oct, int s) { float a = .5f, t = 0, r = 0; for (int i = 0; i < oct; i++) { r += a * val(u * per, v * per, w * per, per, s + i); t += a; a *= .55f; per *= 2; } return r / t; }
static float cell(float x, float y, float z, int per, int s, float* edge = nullptr, bool flat = false) { // distance to the nearest scattered point
    int ix = int(floorf(x)), iy = int(floorf(y)), iz = int(floorf(z)); float a = 9, b = 9; auto m = [&](int v) { return ((v % per) + per) % per; };
    for (int k = flat ? 0 : -1; k <= (flat ? 0 : 1); k++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int X = m(ix + i), Y = m(iy + j), Z = flat ? 0 : m(iz + k); float dx = ix + i + hsh(X, Y, Z, s) - x, dy = iy + j + hsh(X, Y, Z, s + 1) - y, dz = flat ? 0 : iz + k + hsh(X, Y, Z, s + 2) - z, d = sqrtf(dx*dx + dy*dy + dz*dz); if (d < a) { b = a; a = d; } else b = std::min(b, d); }
    if (edge) *edge = b - a; return a;
}
void bakeGrain(std::vector<uint8_t>& px) {
    const int N = GRAIN; px.resize(size_t(N) * N * N * 4); auto q = [](float v) { return uint8_t(sat(v) * 255 + .5f); };
    for (int z = 0; z < N; z++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { float u = (x + .5f) / N, v = (y + .5f) / N, w = (z + .5f) / N, T = 2 * PI;
        float g = sinf(u * T * 9) * cosf(v * T * 9) + sinf(v * T * 9) * cosf(w * T * 9) + sinf(w * T * 9) * cosf(u * T * 9), e; cell(u * 11, v * 11, w * 11, 11, 40, &e);
        uint8_t* p = &px[(size_t(z) * N * N + size_t(y) * N + x) * 4]; p[0] = q(.5f + g * .30f); p[1] = q(.25f + sat(e * 2.4f) * .55f + fbm(u, v, w, 16, 2, 9) * .2f); p[2] = q((fbm(u, v, w, 4, 4, 70) - .5f) * 2.1f + .5f); p[3] = q((fbm(u * 1, v * .0f + .3f, w, 32, 1, 90) * .75f + fbm(u, v, w, 8, 2, 95) * .25f - .5f) * 1.5f + .5f); }
}
void bakeSurfaces(std::vector<uint8_t>& px) {
    const int N = SURF; px.resize(size_t(N) * N * SURF_N * 4); auto q = [](float v) { return uint8_t(sat(v) * 255 + .5f); };
    for (int l = 0; l < SURF_N; l++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { float u = (x + .5f) / N, v = (y + .5f) / N, sh = .5f, ht = .5f, ti = .5f, gl = .2f; float f4 = fbm(u, v, .5f, 4, 6, l * 20 + 1), f32 = fbm(u, v, .5f, 32, 3, l * 20 + 7);
        if (l == SF_BRICK) { // 8 bricks across, 16 courses
            float cy = v * 16; int row = int(cy); float cx = u * 8 + (row & 1) * .5f; int col = int(floorf(cx)) & 7; float fx = cx - floorf(cx), fy = cy - row, wob = (f32 - .5f) * .05f, ex = std::min(fx, 1 - fx) * 2.f + wob, ey = std::min(fy, 1 - fy) + wob, m = smooth(.05f, .13f, std::min(ex, ey)); float tone = hsh(col, row, 1, 5);
            ht = m * (.75f + .25f * f32); sh = mixf(.80f + .1f * f32, .42f + tone * .28f + (f32 - .5f) * .35f, m); ti = m; gl = .12f; if (tone > .93f) sh *= .72f; }
        else if (l == SF_STONE) { sh = .56f + (f4 - .5f) * .42f + (f32 - .5f) * .22f; ht = f32; float s = val(u * 24, v * 3, .2f, 24, 33); sh -= sat(s - .62f) * .30f; float pit = cell(u * 40, v * 40, 0, 40, 60, nullptr, true); sh -= smooth(.20f, .08f, pit) * .16f; gl = .15f; }
        else if (l == SF_ASPHALT) { float c = cell(u * 60, v * 60, 0, 60, 61, nullptr, true); sh = .44f + (f4 - .5f) * .34f + smooth(.42f, .12f, c) * .16f * hsh(int(u * 60), int(v * 60), 3, 8); ht = c; float e; cell(u * 5, v * 5, 0, 5, 77, &e, true); float crack = smooth(.018f + .03f * (f32 - .4f), 0, e) * smooth(.52f, .64f, f4); sh -= crack * .26f; gl = .1f + .25f * smooth(.45f, .3f, f4); }
        else if (l == SF_PAVING) { float cx = u * 4, cy = v * 4; int ix = int(cx), iy = int(cy); float fx = cx - ix, fy = cy - iy, e = std::min(std::min(fx, 1 - fx), std::min(fy, 1 - fy)); float m = smooth(.004f, .026f, e + (f32 - .5f) * .012f); sh = mixf(.26f, .56f + (hsh(ix, iy, 2, 11) - .5f) * .16f + (f4 - .5f) * .22f + (f32 - .5f) * .16f, m); ht = m; float gum = cell(u * 9, v * 9, 0, 9, 21, nullptr, true); sh -= smooth(.10f, .07f, gum) * .10f; gl = .15f; }
        else if (l == SF_GRAVEL) { float e, c = cell(u * 84, v * 84, 0, 84, 63, &e, true); sh = .44f + smooth(0, .4f, e) * .08f + (f32 - .5f) * .34f + (f4 - .5f) * .30f; ht = 1 - c; ti = f4; gl = .05f; }
        else if (l == SF_GRASS) { float b = fbm(u * 1, v * .35f, .1f, 64, 2, 88), c = fbm(v, u * .35f, .7f, 64, 2, 91); sh = .30f + std::max(b, c) * .42f + (f4 - .5f) * .35f; ti = f4; ht = b; gl = .05f; }
        else if (l == SF_LEAF) { float e, c = cell(u * 13, v * 13, 0, 13, 64, &e, true); sh = .30f + smooth(.55f, .05f, c) * .45f + (f32 - .5f) * .2f; ht = 1 - c; ti = hsh(int(u * 13 + .5f), int(v * 13 + .5f), 5, 10); gl = .25f; }
        else { float e = std::min(std::min(u, 1 - u), std::min(v, 1 - v)); sh = .55f + (f4 - .5f) * .20f + (fbm(u * 1, v * .05f, .4f, 64, 1, 99) - .5f) * .16f; float m = smooth(.004f, .014f, e); sh *= .5f + .5f * m; float r = hypotf(std::min(fmodf(u * 4 + .5f, 1.f), 1.f) - .5f, (std::min(v, 1 - v) - .03f) * 4); sh += smooth(.05f, .03f, r) * .12f; ht = m; gl = .55f; }
        uint8_t* p = &px[(size_t(l) * N * N + size_t(y) * N + x) * 4]; p[0] = q(sh); p[1] = q(ht); p[2] = q(ti); p[3] = q(gl); }
}

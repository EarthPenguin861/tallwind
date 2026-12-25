#include "audio.h"
#include <atomic>
float gMusicVol = .7f, gSfxVol = .9f;
static constexpr float SR = 44100;
static std::vector<float> bank[S_COUNT];
struct Ev { int s; float vol, pitch, pan; };
static Ev ring[64]; static std::atomic<uint32_t> head{0}, tail{0};
static std::atomic<float> tWind{0}, tInt{0}, tDuck{0};
void sfx(Sfx s, float v, float p, float pan) { uint32_t h = head.load(std::memory_order_relaxed); if (h - tail.load(std::memory_order_acquire) >= 64) return; ring[h & 63] = {s, v, p, pan}; head.store(h + 1, std::memory_order_release); }
void audioState(float w, float i, float d) { tWind = w; tInt = i; tDuck = d; }
void audioInit() {
    Rng g{5}; auto noise = [&] { return g.f(-1, 1); };
    auto make = [&](Sfx s, float dur, auto fn) { auto& b = bank[s]; b.resize(size_t(dur * SR)); for (size_t i = 0; i < b.size(); i++) { float t = i / SR; b[i] = fn(t, t / dur) * std::min(1.f, (dur - t) * 200); } };
    float lp = 0, lp2 = 0, ph = 0; auto low = [&](float& s, float x, float hz) { s += (x - s) * (1 - expf(-2 * PI * hz / SR)); return s; };
    auto osc = [&](float hz) { ph += hz / SR; ph -= floorf(ph); return sinf(ph * 2 * PI); };
    make(S_SHOOT, .22f, [&](float t, float u) { return (osc(1500 * expf(-t * 16) + 180) * .35f + low(lp, noise(), 5200) * .6f) * expf(-t * 18) * (1 - u * .2f); });
    make(S_LATCH, .3f, [&](float t, float) { return (sinf(2*PI*820*t) * .3f + sinf(2*PI*1310*t) * .2f + sinf(2*PI*2170*t) * .12f) * expf(-t * 22) + low(lp, noise(), 2400) * expf(-t * 60) * .8f; });
    make(S_RELEASE, .3f, [&](float t, float) { return osc(240 + 420 * t) * expf(-t * 14) * .3f + low(lp, noise(), 3000) * expf(-t * 12) * .35f; });
    make(S_JUMP, .25f, [&](float t, float) { return low(lp, noise(), 900) * expf(-t * 13) * 1.3f; });
    make(S_LAND, .35f, [&](float t, float) { return osc(95 * expf(-t * 9) + 38) * expf(-t * 13) * .9f + low(lp, noise(), 1400) * expf(-t * 24) * .8f; });
    make(S_STEP, .09f, [&](float t, float) { return low(lp, noise(), 1700) * expf(-t * 55) * .9f; });
    make(S_HIT, .24f, [&](float t, float) { return osc(170 * expf(-t * 20) + 55) * expf(-t * 18) * .9f + low(lp, noise(), 3800) * expf(-t * 40) * .9f; });
    make(S_HEAVY, .5f, [&](float t, float) { return tanhf((osc(120 * expf(-t * 9) + 36) * 1.6f + low(lp, noise(), 2600) * expf(-t * 18) * 1.4f) * expf(-t * 7)) * .95f + sinf(2*PI*523*t) * expf(-t * 12) * .12f; });
    make(S_WHOOSH, .3f, [&](float, float u) { return low(lp, noise(), 500 + 2600 * sinf(u * PI)) * sinf(u * PI) * .8f; });
    make(S_HURT, .35f, [&](float t, float) { return tanhf(osc(210 * expf(-t * 5)) * 2) * expf(-t * 11) * .5f + low(lp, noise(), 1200) * expf(-t * 15) * .7f; });
    auto bell = [](float hz, float t, float d) { return t < 0 ? 0.f : sinf(2*PI*hz*t + 1.6f * sinf(2*PI*hz*2.01f*t) * expf(-t * 9)) * expf(-t * d); };
    make(S_PICK, .7f, [&](float t, float) { return (bell(659.3f, t, 6) + bell(987.8f, t - .08f, 6)) * .3f; });
    make(S_RING, .5f, [&](float t, float) { return (bell(587.3f, t, 7) + bell(880, t - .05f, 8)) * .3f; });
    make(S_DONE, 1.6f, [&](float t, float) { return (bell(440, t, 3) + bell(587.3f, t - .13f, 3) + bell(740, t - .26f, 3) + bell(1174.7f, t - .42f, 2.6f)) * .24f; });
    make(S_FAIL, 1.0f, [&](float t, float) { return (bell(311, t, 4) + bell(233, t - .2f, 3.5f)) * .33f; });
    make(S_WARN, .28f, [&](float t, float) { return (sinf(2*PI*1244*t) + sinf(2*PI*1661*t)) * .22f * (t < .1f || t > .14f ? 1 : 0) * expf(-t * 7); });
    make(S_UI, .07f, [&](float t, float) { return sinf(2*PI*760*t) * expf(-t * 60) * .4f; });
    make(S_ZIP, .55f, [&](float, float u) { return osc(320 + 900 * u) * .16f * (1 - u) + low(lp, noise(), 1500 + 3000 * u) * sinf(u * PI) * .7f; });
    make(S_BEAM, .4f, [&](float t, float) { return tanhf(osc(1900 * expf(-t * 10) + 140) * 3) * expf(-t * 10) * .4f + low(lp, noise(), 4000) * expf(-t * 30) * .4f; });
    make(S_SLAM, 1.f, [&](float t, float) { return tanhf(osc(80 * expf(-t * 5) + 28) * expf(-t * 4) * 2.2f) * .9f + low(lp2, noise(), 700) * expf(-t * 6) * 1.1f; });
}
// ---- Music: an original generative piece in D dorian, 100 bpm. Layers enter with the action.
struct Tone { float ph = 0, hz = 0, env = 0, dec = 4, mod = 0; bool on = false; };
struct Voice { int s = -1; float pos = 0, pitch = 1, l = 0, r = 0; };
static Voice voices[24]; static Tone pluck[8], pad[4], bass; static int nextPluck = 0, step = -1; static float clockT = 0, kick = 0, kickPh = 0, hat = 0, snare = 0, wind = 0, inten = 0, duck = 0, w1 = 0, w2 = 0, w3 = 0, hp = 0; static Rng rn{31}; static std::vector<float> echo[2]; static size_t ep = 0;
static float midi(int n) { return 440 * powf(2, (n - 69) / 12.f); }
static void tick(int s) {
    static const int chords[8][4] = {{50,57,60,65},{50,57,62,64},{43,55,59,62},{43,53,59,64},{45,55,60,64},{45,57,60,62},{48,55,59,64},{48,52,60,67}};
    int bar = (s / 16) % 16, q = s % 16; const int* c = chords[bar / 2];
    if (q == 0 && bar % 2 == 0) for (int i = 0; i < 4; i++) { pad[i].hz = midi(c[i] + 12); pad[i].on = true; }
    static const int arp[16] = {0,-1,2,-1,3,-1,1,2,-1,0,-1,3,2,-1,1,-1};
    int a = arp[(q + (bar & 3) * 3) % 16]; bool dense = inten > .35f;
    if (a >= 0 && (dense || q % 4 != 3) && rn.f() < .55f + .4f * inten) { Tone& t = pluck[nextPluck++ & 7]; t.hz = midi(c[a] + 24 + (rn.f() < .18f ? 12 : 0)); t.ph = 0; t.env = .5f + .3f * rn.f(); t.dec = 4.5f; t.on = true; }
    static const int bs[16] = {1,0,0,1,0,0,1,0,0,0,1,0,1,0,0,0};
    if (inten > .15f && bs[q]) { bass.hz = midi(c[0] - 12); bass.env = 1; bass.on = true; }
    if (inten > .28f && (q == 0 || q == 10 || (q == 6 && inten > .7f))) { kick = 1; kickPh = 0; }
    if (inten > .45f && (q == 4 || q == 12)) snare = 1;
    if (inten > .38f && (q % 2 == 0 || inten > .75f)) hat = q % 4 == 2 ? .9f : .5f;
}
void audioMix(float* o, int n) {
    if (echo[0].empty()) for (auto& e : echo) e.assign(size_t(SR * .45f), 0);
    for (uint32_t t = tail.load(std::memory_order_relaxed); t != head.load(std::memory_order_acquire); tail.store(++t, std::memory_order_release)) {
        Ev e = ring[t & 63]; Voice* v = &voices[0]; for (Voice& k : voices) { if (k.s < 0) { v = &k; break; } if (k.pos > v->pos) v = &k; }
        float p = clampf(e.pan, -1, 1) * .7f; *v = {e.s, 0, e.pitch, e.vol * (1 - std::max(p, 0.f)), e.vol * (1 + std::min(p, 0.f))};
    }
    float wT = tWind, iT = tInt, dT = tDuck; const float spb = SR * 60 / 100 / 4;
    for (int i = 0; i < n; i++) {
        wind += (wT - wind) * .0002f; inten += (iT - inten) * .00002f; duck += (dT - duck) * .0003f;
        if ((clockT += 1) >= spb) { clockT -= spb; tick(++step); }
        float L = 0, R = 0;
        for (int k = 0; k < 4; k++) if (pad[k].on) { Tone& t = pad[k]; t.env += (.5f - t.env) * .00003f; t.ph += t.hz / SR; t.ph -= floorf(t.ph); t.mod += t.hz * 1.004f / SR; t.mod -= floorf(t.mod); float a = sinf(2*PI*t.ph), b = sinf(2*PI*t.mod); L += (a + a*a*a*.3f) * t.env * .06f; R += (b + b*b*b*.3f) * t.env * .06f; }
        for (int k = 0; k < 8; k++) if (pluck[k].on) { Tone& t = pluck[k]; t.ph += t.hz / SR; if (t.ph > 4096) t.ph -= 4096; float v = sinf(2*PI*t.ph + sinf(4*PI*t.ph) * t.env * 1.1f) * t.env * .13f; t.env -= t.env * t.dec / SR; if (t.env < .0005f) t.on = false; float p = (k - 3.5f) / 9; L += v * (1 - p); R += v * (1 + p); }
        if (bass.on) { bass.ph += bass.hz / SR; bass.ph -= floorf(bass.ph); float v = tanhf(sinf(2*PI*bass.ph) * 2.f) * bass.env * .20f; bass.env -= bass.env * 5 / SR; L += v; R += v; }
        if (kick > .001f) { kickPh += (44 + 110 * kick * kick) / SR; float v = sinf(2*PI*kickPh) * kick * .42f; kick -= kick * 11 / SR; L += v; R += v; }
        float ns = rn.f(-1, 1);
        if (snare > .001f) { float v = (ns * .7f + sinf(clockT * .026f) * .3f) * snare * .17f; snare -= snare * 16 / SR; L += v; R += v; }
        if (hat > .001f) { float v = (ns - hp) * hat * .055f; hat -= hat * 55 / SR; L += v * .7f; R += v; }
        hp = ns;
        float el = echo[0][ep], er = echo[1][ep]; echo[0][ep] = L * .5f + er * .42f; echo[1][ep] = R * .5f + el * .42f; if (++ep >= echo[0].size()) ep = 0;
        L = (L + el * .45f) * gMusicVol * (1 - duck * .7f); R = (R + er * .45f) * gMusicVol * (1 - duck * .7f);
        float f = .012f + wind * .10f; w1 += (ns - w1) * f; w2 += (w1 - w2) * f; w3 += (rn.f(-1, 1) - w3) * .004f; float wv = w2 * (.35f + wind * 2.1f) * (.10f + wind) + w3 * .25f;
        float sl = wv, sr = wv * .92f + w3 * .08f;
        for (Voice& v : voices) if (v.s >= 0) { const auto& b = bank[v.s]; size_t ix = size_t(v.pos); if (ix + 1 >= b.size()) { v.s = -1; continue; } float t = v.pos - ix, x = b[ix] * (1 - t) + b[ix + 1] * t; sl += x * v.l * .7f; sr += x * v.r * .7f; v.pos += v.pitch; }
        float m = gSfxVol * (1 - duck * .8f); o[i*2] = tanhf(L + sl * m); o[i*2+1] = tanhf(R + sr * m);
    }
}

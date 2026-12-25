#include "audio.h"
#include "assets.h"
#include <atomic>
#include <chrono>
#include <thread>
#include <unordered_map>
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
#include "stb_vorbis.inc"   // Sean Barrett's Ogg Vorbis decoder, public domain or MIT
#undef L
#undef C
#undef R
#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
float gMusicVol = .7f, gSfxVol = .9f, gVoiceVol = 1; bool gAudioInline = false;
static constexpr float SR = 44100;
static std::vector<float> bank[S_COUNT];
struct Ev { int s; float vol, pitch, pan; };
static Ev ring[64]; static std::atomic<uint32_t> head{0}, tail{0};
static std::atomic<float> tWind{0}, tDuck{0}, tMotion{0};
void sfx(Sfx s, float v, float p, float pan) { uint32_t h = head.load(std::memory_order_relaxed); if (h - tail.load(std::memory_order_acquire) >= 64) return; ring[h & 63] = {s, v, p, pan}; head.store(h + 1, std::memory_order_release); }
void audioState(float w, float motion, float d) { tWind = w; tMotion = motion; tDuck = d; }
static void openPack();
void audioInit() {
    openPack();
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
// ---- Music and voices are Ogg Vorbis, decoded a little ahead by a worker so the audio thread only copies.
// A stream passes from hand to hand: the game asks (1), the worker opens it (2), the mixer finishes (3), the worker closes it (0).
struct Stream {
    static constexpr uint32_t N = 1 << 15; std::atomic<int> state{0}; std::atomic<bool> stop{false}; std::atomic<uint32_t> w{0}, r{0}; std::atomic<bool> ended{false};
    const uint8_t* data = nullptr; int size = 0, chans = 1; bool loop = false; uint32_t from = 0; stb_vorbis* v = nullptr; std::vector<float> buf; float vol = 1, pan = 0; int fx = 0; float fade = 1, a = 0, b = 0, c = 0; std::vector<float> slap; size_t sp = 0;
};
static constexpr int MS = 3, VS = 5; static Stream mus[MS][2], vox[VS]; struct Slot { int track = -1; std::atomic<float> want{0}; float gain = 0, motion = 0; std::atomic<uint32_t> at{0}; bool two = false, rolling = false; }; static Slot slot[MS];
static std::vector<uint8_t> pack, tune[M_COUNT][2]; struct Clip { uint32_t off, len; float sec; }; static std::unordered_map<uint32_t, Clip> clips; static uint32_t left_[M_COUNT] = {}, whole[M_COUNT] = {}; static int playing = M_NONE; static std::atomic<float> level{0};
static const char* const TUNE[M_COUNT] = {"", "title", "day", "night", "fight", "chase", "inside", "warm", "dark", "sad", "gadfly", "glitch", "weaver", "loom", "club", "dawn"};
static std::vector<uint8_t> slurp(const std::string& f) { std::vector<uint8_t> d; if (FILE* k = fopen(f.c_str(), "rb")) { fseek(k, 0, SEEK_END); d.resize(size_t(std::max(0l, ftell(k)))); rewind(k); if (fread(d.data(), 1, d.size(), k) != d.size()) d.clear(); fclose(k); } return d; }
static bool pump(Stream& s) { // the worker's share of one stream; true when it did something
    int st = s.state.load(std::memory_order_acquire); if (st == 3) { if (s.v) stb_vorbis_close(s.v); s.v = nullptr; s.state.store(0, std::memory_order_release); return true; }
    if (st == 1) { int e = 0; s.buf.resize(Stream::N * size_t(s.chans)); s.v = stb_vorbis_open_memory(s.data, s.size, &e, nullptr); if (s.v && s.from) stb_vorbis_seek(s.v, s.from); s.w = 0; s.r = 0; s.ended = s.v == nullptr; s.state.store(2, std::memory_order_release); st = 2; }
    if (st != 2 || s.ended) return false; bool did = false;
    while (Stream::N - (s.w.load(std::memory_order_relaxed) - s.r.load(std::memory_order_acquire)) >= 4096) { uint32_t w = s.w.load(std::memory_order_relaxed), at = w & (Stream::N - 1); int room = int(std::min(4096u, Stream::N - at)), n = stb_vorbis_get_samples_float_interleaved(s.v, s.chans, &s.buf[at * size_t(s.chans)], room * s.chans); did = true; if (n <= 0) { if (s.loop) { stb_vorbis_seek_start(s.v); continue; } s.ended = true; break; } s.w.store(w + uint32_t(n), std::memory_order_release); }
    return did;
}
static bool pumpAll() { bool did = false; for (auto& m : mus) for (Stream& s : m) did |= pump(s); for (Stream& s : vox) did |= pump(s); return did; }
static void openPack() {
    pack = slurp(platformAsset("voices.bin")); uint32_t n = 0; if (pack.size() > 8 && !memcmp(pack.data(), "VOX1", 4)) memcpy(&n, &pack[4], 4); else fprintf(stderr, "voices.bin is missing\n");
    for (uint32_t i = 0; i < n && 8 + size_t(i) * 16 + 16 <= pack.size(); i++) { uint32_t e[4]; memcpy(e, &pack[8 + i * 16], 16); if (size_t(e[1]) + e[2] <= pack.size()) clips[e[0]] = {e[1], e[2], e[3] / 1000.f}; }
    for (int i = 1; i < M_COUNT; i++) { std::string f = std::string("music/") + TUNE[i]; tune[i][0] = slurp(platformAsset((f + ".ogg").c_str())); if (tune[i][0].empty()) { tune[i][0] = slurp(platformAsset((f + "-a.ogg").c_str())); tune[i][1] = slurp(platformAsset((f + "-b.ogg").c_str())); } if (tune[i][0].empty()) { fprintf(stderr, "music/%s is missing\n", TUNE[i]); continue; } int e; if (stb_vorbis* v = stb_vorbis_open_memory(tune[i][0].data(), int(tune[i][0].size()), &e, nullptr)) { whole[i] = stb_vorbis_stream_length_in_samples(v); stb_vorbis_close(v); } }
    if (!gAudioInline) std::thread([] { for (;;) if (!pumpAll()) std::this_thread::sleep_for(std::chrono::milliseconds(8)); }).detach();
}
void music(Tune t) {
    if (t == playing) return; int k = -1; for (int i = 0; i < MS; i++) if (slot[i].track < 0 && mus[i][0].state == 0 && mus[i][1].state == 0) k = i; bool have = t != M_NONE && whole[t] > 0; if (have && k < 0) return;   // all busy fading: ask again next frame
    for (int i = 0; i < MS; i++) if (slot[i].track >= 0) { if (slot[i].want > 0) left_[slot[i].track] = slot[i].at; slot[i].want = 0; } playing = t; if (!have) return;
    Slot& s = slot[k]; s.two = !tune[t][1].empty(); s.gain = s.motion = 0; s.rolling = false; uint32_t from = t == M_DAY || t == M_NIGHT || t == M_INSIDE ? left_[t] % whole[t] : 0; s.at = from; s.want = 1;   // the long pieces pick up where they stopped
    for (int i = 0; i < (s.two ? 2 : 1); i++) { Stream& m = mus[k][i]; m.data = tune[t][i].data(); m.size = int(tune[t][i].size()); m.chans = 2; m.loop = true; m.from = from; m.state.store(1, std::memory_order_release); } s.track = t;
}
static uint32_t idOf(const char* who, const std::string& t) { uint32_t h = 2166136261u; auto add = [&](const char* c) { for (; *c; c++) h = (h ^ uint8_t(*c)) * 16777619u; }; add(who); add("|"); add(t.c_str()); return h; }
void voiceStop() { for (Stream& s : vox) if (s.state != 0) s.stop = true; }
float voice(const char* who, const std::string& text, int fx, float vol, float pan) {
    voiceStop(); auto it = clips.find(idOf(who, text)); if (it == clips.end() || gVoiceVol < .01f) return 0;
    for (Stream& s : vox) if (s.state == 0) { s.data = &pack[it->second.off]; s.size = int(it->second.len); s.chans = 1; s.loop = false; s.from = 0; s.vol = vol; s.pan = clampf(pan, -1, 1); s.fx = fx; s.fade = 1; s.a = s.b = s.c = 0; s.stop = false; if (fx & V_PUBLIC) s.slap.assign(size_t(SR * .19f), 0); s.sp = 0; s.state.store(1, std::memory_order_release); break; }
    return it->second.sec;
}
bool voiced(const char* who, const std::string& text) { return clips.count(idOf(who, text)) > 0; }
float voiceLevel() { return level; }
struct Voice { int s = -1; float pos = 0, pitch = 1, l = 0, r = 0; };
static Voice voices[24]; static float wind = 0, duck = 0, talk = 0, w1 = 0, w2 = 0, w3 = 0; static Rng rn{31};
void audioMix(float* o, int n) {
    if (gAudioInline) pumpAll();
    for (uint32_t t = tail.load(std::memory_order_relaxed); t != head.load(std::memory_order_acquire); tail.store(++t, std::memory_order_release)) {
        Ev e = ring[t & 63]; Voice* v = &voices[0]; for (Voice& k : voices) { if (k.s < 0) { v = &k; break; } if (k.pos > v->pos) v = &k; }
        float p = clampf(e.pan, -1, 1) * .7f; *v = {e.s, 0, e.pitch, e.vol * (1 - std::max(p, 0.f)), e.vol * (1 + std::min(p, 0.f))};
    }
    static float M[4096 * 2], S[4096 * 2]; memset(M, 0, sizeof(float) * n * 2); memset(S, 0, sizeof(float) * n * 2); float wT = tWind, dT = tDuck, mT = tMotion; bool talking = false;
    for (int k = 0; k < MS; k++) { Slot& s = slot[k]; if (s.track < 0) continue; Stream *a = &mus[k][0], *b = s.two ? &mus[k][1] : nullptr; if (a->state != 2 || (b && b->state != 2)) continue;
        uint32_t ra = a->r, have = a->w.load(std::memory_order_acquire) - ra; if (b) have = std::min(have, b->w.load(std::memory_order_acquire) - ra); if (!s.rolling && have < 8192) continue; s.rolling = true; int m = int(std::min(uint32_t(n), have)); float want = s.want, up = 1 / (SR * .7f), dn = 1 / (SR * 1.3f);
        for (int i = 0; i < m; i++) { uint32_t q = ((ra + uint32_t(i)) & (Stream::N - 1)) * 2; s.gain = want > s.gain ? std::min(want, s.gain + up) : std::max(want, s.gain - dn); s.motion += (mT - s.motion) * .00003f; float g = s.gain * s.gain * (3 - 2 * s.gain); M[i*2] += a->buf[q] * g; M[i*2+1] += a->buf[q+1] * g; if (b) { float h = g * s.motion; M[i*2] += b->buf[q] * h; M[i*2+1] += b->buf[q+1] * h; } }
        a->r.store(ra + uint32_t(m), std::memory_order_release); if (b) b->r.store(ra + uint32_t(m), std::memory_order_release); s.at = s.at + uint32_t(m); if (want <= 0 && s.gain <= 0) { a->state.store(3, std::memory_order_release); if (b) b->state.store(3, std::memory_order_release); s.track = -1; } }
    float loud = 0;
    for (Stream& s : vox) { if (s.state != 2) continue; uint32_t r = s.r, have = s.w.load(std::memory_order_acquire) - r; int m = int(std::min(uint32_t(n), have)); bool cut = s.stop; if (!cut) talking = true;
        float pl = 1 - std::max(s.pan, 0.f) * .75f, pr = 1 + std::min(s.pan, 0.f) * .75f;
        for (int i = 0; i < m; i++) { float x = s.buf[(r + uint32_t(i)) & (Stream::N - 1)]; if (cut) s.fade = std::max(0.f, s.fade - 1 / (SR * .05f));
            if (s.fx & (V_RADIO | V_PUBLIC)) { s.a += (x - s.a) * .052f; float hi = x - s.a; s.b += (hi - s.b) * .36f; s.c += (s.b - s.c) * .46f; x = tanhf(s.c * 2.6f) * .62f + rn.f(-1, 1) * .0035f; } else if (s.fx & V_TAPE) { s.a += (x - s.a) * .024f; s.b += (x - s.a - s.b) * .26f; x = tanhf(s.b * 1.8f) * .75f + rn.f(-1, 1) * .006f; }
            if (s.fx & V_PUBLIC) { float e = s.slap[s.sp]; s.slap[s.sp] = x * .55f + e * .38f; if (++s.sp >= s.slap.size()) s.sp = 0; x = x * .85f + e * .6f; }
            x *= s.vol * s.fade; S[i*2] += x * pl; S[i*2+1] += x * pr; loud = std::max(loud, fabsf(x)); }
        s.r.store(r + uint32_t(m), std::memory_order_release); if ((cut && s.fade <= 0) || (s.ended && s.w.load(std::memory_order_acquire) == s.r)) s.state.store(3, std::memory_order_release); }
    level = level * .6f + loud * .4f; float vT = talking && gVoiceVol > .01f ? 1.f : 0.f;
    for (int i = 0; i < n; i++) {
        wind += (wT - wind) * .0002f; duck += (dT - duck) * .0003f; talk += (vT - talk) * (vT > talk ? .0004f : .00006f); float gm = gMusicVol * (1 - duck * .5f) * (1 - talk * .5f), L = M[i*2] * gm, R = M[i*2+1] * gm;
        float ns = rn.f(-1, 1), f = .012f + wind * .10f; w1 += (ns - w1) * f; w2 += (w1 - w2) * f; w3 += (rn.f(-1, 1) - w3) * .004f; float wv = w2 * (.35f + wind * 2.1f) * (.10f + wind) + w3 * .25f;
        float sl = wv, sr = wv * .92f + w3 * .08f;
        for (Voice& v : voices) if (v.s >= 0) { const auto& b = bank[v.s]; size_t ix = size_t(v.pos); if (ix + 1 >= b.size()) { v.s = -1; continue; } float t = v.pos - ix, x = b[ix] * (1 - t) + b[ix + 1] * t; sl += x * v.l * .7f; sr += x * v.r * .7f; v.pos += v.pitch; }
        float m = gSfxVol * (1 - duck * .8f) * (1 - talk * .25f); o[i*2] = tanhf(L + sl * m + S[i*2] * gVoiceVol); o[i*2+1] = tanhf(R + sr * m + S[i*2+1] * gVoiceVol);
    }
}

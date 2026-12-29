#include "render.h"
#include "shaders.h"
#include "assets.h"
#include "font_data.h"
#include "car.h"
#include <chrono>
Renderer gfx;
const TimeOfDay TIMES[4] = {
    {"Afternoon", {-.55f,.50f,.65f}, {2.55f,2.10f,1.52f}, {.085f,.22f,.47f}, {.60f,.68f,.74f}, {.40f,.47f,.58f}, .0011f, 0, .82f},
    {"Midday",    {.38f,.80f,.46f},  {2.5f,2.38f,2.12f}, {.07f,.23f,.54f}, {.55f,.70f,.84f}, {.43f,.52f,.64f}, .0009f, 0, .78f},
    {"Sunset",    {-.80f,.20f,.56f}, {2.7f,1.22f,.50f}, {.11f,.13f,.29f}, {.92f,.47f,.28f}, {.33f,.28f,.38f}, .0014f, .55f, .88f},
    {"Night",     {.50f,.62f,-.60f}, {.24f,.33f,.52f},  {.008f,.011f,.036f},{.040f,.052f,.105f},{.060f,.074f,.135f}, .0013f, 1, 1.9f},
};
static std::string gSkip = getenv("TW_SKIP") ? getenv("TW_SKIP") : LEAN; // see LEAN in render.h
static bool skip(char c) {
    return gSkip.find(c) != std::string::npos; // benchmark switches
}
static GLuint compile(const std::string& vs, const std::string& fs) {
    if (const char* dir = getenv("TW_DUMP")) { // the shaders as they are built, for tools/metal.py to translate
        static int n = 0; for (int i = 0; i < 2; i++) if (FILE* f = fopen((std::string(dir) + "/" + std::to_string(n / 2) + (i ? ".frag" : ".vert")).c_str(), "w")) { fputs((GL_HEAD + (i ? fs : vs)).c_str(), f); fclose(f); n++; }
    }
#ifdef __APPLE__
    return metalProgram(GL_HEAD + vs, GL_HEAD + fs);
#else
    GLuint p = glCreateProgram();
    for (int i = 0; i < 2; i++) {
        GLuint s = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); std::string src = GL_HEAD + (i ? fs : vs); const char* c = src.c_str();
        glShaderSource(s, 1, &c, nullptr); glCompileShader(s); GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[2048]; glGetShaderInfoLog(s, 2048, nullptr, log); fprintf(stderr, "shader error: %s\n%.200s\n", log, c); }
        glAttachShader(p, s); glDeleteShader(s);
    }
    glLinkProgram(p); GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char log[2048]; glGetProgramInfoLog(p, 2048, nullptr, log); fprintf(stderr, "link error: %s\n", log); }
    return p;
#endif
}
static GLint loc(GLuint p, const char* n) { return glGetUniformLocation(p, n); }
static void u3(GLuint p, const char* n, V3 v) { glUniform3f(loc(p, n), v.x, v.y, v.z); }
static void um(GLuint p, const char* n, const M4& m) { glUniformMatrix4fv(loc(p, n), 1, GL_FALSE, m.m); }
static void attr(int i, int n, GLenum t, bool nrm, int stride, size_t off) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, n, t, nrm, stride, (void*)off); }
static GLuint texture(int w, int h, GLint ifmt, GLenum fmt, GLenum type, const void* d, GLint filter, GLint wrap) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, d);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap); return t;
}
constexpr int FAR_RES = 4096, NEAR_RES = 1024; // the far map covers the whole city and is drawn once per time of day
static void shadowTarget(int res, GLuint& fbo, GLuint& tex) {
    tex = texture(res, res, METAL ? GL_DEPTH_COMPONENT16 : GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, tex, 0);
    GLenum none = GL_NONE; glDrawBuffers(1, &none); glReadBuffer(GL_NONE);
}
static void colorTarget(int w, int h, GLuint& fbo, GLuint& tex) {
    tex = texture(w, h, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
}
void Renderer::programs() { // everything that is lit; the switches leave out one effect each, to measure it
    auto with = [](const char* leave, const char* add) { std::string d = add; for (auto& o : {std::pair<char, const char*>{'p', "NOPEN"}, {'b', "NOBUMP"}, {'k', "NOGRAIN"}, {'r', "NOMIRROR"}, {'t', "NOTWIN"}, {'f', "NOFINE"}, {'g', "PICK"}, {'z', "TAPS4"}}) if (skip(o.first) && !strchr(leave, o.first)) d += std::string("#define ") + o.second + "\n"; return d + GL_LIT; };
    const std::string near = with("", ""), far = with("bkf", "#define DISTANT\n#define NOBUMP\n#define NOGRAIN\n#define NOFINE\n"), L = with("bft", ""); // only the city has bumps, fine noise and tiling textures
    pWall = compile(CITY_V, "#define WALL\n" + near + CITY_F); pCity = compile(CITY_V, near + CITY_F); pWallFar = compile(CITY_V, "#define WALL\n" + far + CITY_F); pCityFar = compile(CITY_V, far + CITY_F); pBody = compile(BODY_V, L + BODY_F); pCar = compile(CAR_V, L + BODY_F); { std::string D; if (skip('i')) for (const char* n : {"PLAINBODY", "NOGRAIN", "NOMIRROR", "NOPEN"}) if (L.find(std::string("#define ") + n + "\n") == std::string::npos) D += std::string("#define ") + n + "\n"; pTwin = compile(TWIN_V, D + L + BODY_F); } for (GLuint t : {surf, nrm}) if (t && aniso) { glBindTexture(GL_TEXTURE_2D_ARRAY, t); glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84FE, skip('e') ? 2 : 4); } pWater = compile(WATER_V, L + WATER_F); pSky = compile(FULL_V, L + SKY_F); pRoom = compile(ROOM_V, L + ROOM_F);
}
void Renderer::setSkip(const char* s) {
    for (GLuint p : {pWallFar, pCityFar, pWall, pCity, pBody, pCar, pWater, pSky, pRoom, pTwin}) glDeleteProgram(p); gSkip = s; programs();
    GLint ms = 0; glGetIntegerv(GL_MAX_SAMPLES, &ms); ms = std::min(ms, skip('m') ? 0 : 4); glBindRenderbuffer(GL_RENDERBUFFER, msCol); glRenderbufferStorageMultisample(GL_RENDERBUFFER, ms, GL_RGBA8, w, h); glBindRenderbuffer(GL_RENDERBUFFER, msDep); glRenderbufferStorageMultisample(GL_RENDERBUFFER, ms, GL_DEPTH_COMPONENT24, w, h);
}
void Renderer::flush() { glFinish(); }
void Renderer::lap(const char* name) { // waits for everything so far, and books the time under this name
    if (!timing) return;
#ifdef __APPLE__
    metalLap(name); if (name) laps.push_back({name, 0, tris - lapTris}); // the times come later
#else
    static auto last = std::chrono::steady_clock::now(); glFinish(); const auto now = std::chrono::steady_clock::now(); const double ms = std::chrono::duration<double, std::milli>(now - last).count(); last = now; if (name) laps.push_back({name, ms, tris - lapTris});
#endif
    lapTris = tris;
}
std::vector<Renderer::Lap> Renderer::takeLaps() { // the mean of each pass since the last call, in drawing order
    std::vector<Lap> all; std::vector<int> n; auto add = [&](const std::string& name, double ms, int t) { size_t i = 0; while (i < all.size() && all[i].name != name) i++; if (i == all.size()) { all.push_back({name, 0, 0}); n.push_back(0); } all[i].ms += ms; n[i] += ms > 0; all[i].tris = std::max(all[i].tris, t); };
    for (const Lap& l : laps) add(l.name, l.ms, l.tris); laps.clear();
#ifdef __APPLE__
    for (const MetalLap& l : metalLaps()) add(l.name, l.ms, 0);
#endif
    for (size_t i = 0; i < all.size(); i++) all[i].ms /= std::max(1, n[i]); return all;
}
void Renderer::kick() { glFlush(); }
bool Renderer::init(int ow, int oh, float scale) {
    outW = ow; outH = oh; w = int(ow * scale) & ~7; h = int(oh * scale) & ~7;
    programs(); pCityD = compile(DEPTH_V, DEPTH_F); pBodyD = compile(BODYD_V, DEPTH_F);
    pCarD = compile(CARD_V, DEPTH_F);
    pFx = compile(FX_V, FX_F); pUi = compile(UI_V, UI_F); pPost = compile(FULL_V, POST_F); pRoomD = compile(ROOMD_V, DEPTH_F); for (int& t : roomTime) t = -1; pDown = compile(FULL_V, DOWN_F); pBlur = compile(FULL_V, BLUR_F);
    { // tiling fractal noise in two channels
        const int N = 256; std::vector<uint8_t> px(N * N * 2); Rng g{77};
        for (int ch = 0; ch < 2; ch++) {
            std::vector<float> sum(N * N, 0); float amp = .5f, tot = 0;
            for (int cells = 4; cells <= 128; cells *= 2, amp *= .55f) {
                std::vector<float> lat(cells * cells); for (float& v : lat) v = g.f(); tot += amp;
                for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
                    float fx = float(x) * cells / N, fy = float(y) * cells / N; int ix = int(fx), iy = int(fy); float tx = smooth(0, 1, fx - ix), ty = smooth(0, 1, fy - iy);
                    auto l = [&](int a, int b) { return lat[(b % cells) * cells + a % cells]; };
                    sum[y * N + x] += amp * mixf(mixf(l(ix, iy), l(ix + 1, iy), tx), mixf(l(ix, iy + 1), l(ix + 1, iy + 1), tx), ty);
                }
            }
            for (int i = 0; i < N * N; i++) px[i * 2 + ch] = uint8_t(::sat((sum[i] / tot - .5f) * 1.7f + .5f) * 255);
        }
        noise = texture(N, N, GL_RG8, GL_RG, GL_UNSIGNED_BYTE, px.data(), GL_LINEAR_MIPMAP_LINEAR, GL_REPEAT); glGenerateMipmap(GL_TEXTURE_2D);
    }
    { std::vector<uint8_t> px; px.reserve(FONT_W * FONT_H); for (size_t i = 0; i < sizeof FONT_RLE; i += 2) px.insert(px.end(), FONT_RLE[i], FONT_RLE[i + 1]);
      glPixelStorei(GL_UNPACK_ALIGNMENT, 1); fontTex = texture(FONT_W, FONT_H, GL_R8, GL_RED, GL_UNSIGNED_BYTE, px.data(), GL_LINEAR_MIPMAP_LINEAR, GL_CLAMP_TO_EDGE); glGenerateMipmap(GL_TEXTURE_2D); }
    auto buf = [](GLenum t, const void* d, size_t n) { GLuint b; glGenBuffers(1, &b); glBindBuffer(t, b); glBufferData(t, GLsizeiptr(n), d, GL_STATIC_DRAW); return b; };
    auto vao = [] { GLuint v; glGenVertexArrays(1, &v); glBindVertexArray(v); return v; };
    cityVao = vao(); cityVbo = buf(GL_ARRAY_BUFFER, city.verts.data(), city.verts.size() * sizeof(Vtx)); cityIbo = buf(GL_ELEMENT_ARRAY_BUFFER, city.idx.data(), city.idx.size() * 4);
    int S = sizeof(Vtx); attr(0, 3, GL_FLOAT, false, S, 0); attr(1, 4, GL_BYTE, true, S, 12); attr(2, 4, GL_UNSIGNED_BYTE, true, S, 16); attr(3, 2, GL_FLOAT, false, S, 20); attr(4, 4, GL_UNSIGNED_BYTE, false, S, 28);
    auto roomAttr = [&] { const int Z = sizeof(RVtx); attr(0, 3, GL_FLOAT, false, Z, 0); attr(1, 4, GL_BYTE, true, Z, 12); attr(2, 4, GL_UNSIGNED_BYTE, true, Z, 16); attr(5, 4, GL_UNSIGNED_BYTE, true, Z, 20); attr(3, 2, GL_FLOAT, false, Z, 24); attr(4, 4, GL_UNSIGNED_BYTE, false, Z, 32); };
    for (int i = 0; i < PLACE_N; i++) { roomVao[i] = vao(); glGenBuffers(1, &roomVbo[i]); glBindBuffer(GL_ARRAY_BUFFER, roomVbo[i]); roomAttr(); buf(GL_ELEMENT_ARRAY_BUFFER, rooms.r[i].idx.data(), rooms.r[i].idx.size() * 4); }
    thingVao = vao(); buf(GL_ARRAY_BUFFER, rooms.tv.data(), rooms.tv.size() * sizeof(RVtx)); roomAttr(); buf(GL_ELEMENT_ARRAY_BUFFER, rooms.ti.data(), rooms.ti.size() * 4);
    { // models and surfaces, baked when the app was built
        Assets as; if (!as.read(platformAsset("models.bin"))) fprintf(stderr, "models.bin is missing or out of date\n");
        for (int i = 0; i < 8; i++) held[i] = as.model[BODY_G_BIND + i][0];
        for (int k = 0; k < BODY_COUNT; k++) for (int l = 0; l < LEVELS; l++) { const Model& m = as.model[k][l]; bodyN[k][l] = int(m.idx.size()); if (m.idx.empty()) continue; const int Z = sizeof(BodyVtx);
            bodyVao[k][l] = vao(); buf(GL_ARRAY_BUFFER, m.v.data(), m.v.size() * Z); buf(GL_ELEMENT_ARRAY_BUFFER, m.idx.data(), m.idx.size() * 2); attr(0, 3, GL_FLOAT, false, Z, 0); attr(1, 4, GL_BYTE, true, Z, 12); for (int e = 0; e < 2; e++) { glEnableVertexAttribArray(2 + e); glVertexAttribIPointer(2 + e, 4, GL_UNSIGNED_BYTE, Z, (void*)size_t(16 + e * 4)); } }
        auto wrap = [](GLenum t) { glTexParameteri(t, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(t, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(t, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(t, GL_TEXTURE_WRAP_T, GL_REPEAT); glTexParameteri(t, GL_TEXTURE_WRAP_R, GL_REPEAT); };
        const char* ext = (const char*)glGetString(GL_EXTENSIONS); aniso = ext && strstr(ext, "texture_filter_anisotropic");
        glGenTextures(1, &grain); glBindTexture(GL_TEXTURE_3D, grain); if (!as.grain.empty()) { glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, GRAIN, GRAIN, GRAIN, 0, GL_RGBA, GL_UNSIGNED_BYTE, as.grain.data()); glGenerateMipmap(GL_TEXTURE_3D); } wrap(GL_TEXTURE_3D);
        glGenTextures(1, &surf); glBindTexture(GL_TEXTURE_2D_ARRAY, surf); if (!as.surf.empty()) { glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, SURF, SURF, SURF_N, 0, GL_RGBA, GL_UNSIGNED_BYTE, as.surf.data()); glGenerateMipmap(GL_TEXTURE_2D_ARRAY); } wrap(GL_TEXTURE_2D_ARRAY); if (aniso) glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84FE, 4);
        glGenTextures(1, &nrm); glBindTexture(GL_TEXTURE_2D_ARRAY, nrm); if (!as.nrm.empty()) { glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, NRM, NRM, NRM_N, 0, GL_RGBA, GL_UNSIGNED_BYTE, as.nrm.data()); glGenerateMipmap(GL_TEXTURE_2D_ARRAY); } wrap(GL_TEXTURE_2D_ARRAY); if (aniso) glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84FE, 4);
    }
    { // the car, close up and far away, one after the other in one buffer
        std::vector<CarVtx> v; for (int l = 0; l < 4; l++) { CarShape c; c.fine = (l & 1) == 0; if (l < 2) c.build(); else c.buildTruck(); carAt[l] = int(v.size()); carCount[l] = int(c.v.size()); v.insert(v.end(), c.v.begin(), c.v.end()); }
        instVao = vao(); buf(GL_ARRAY_BUFFER, v.data(), v.size() * sizeof(CarVtx)); attr(0, 3, GL_FLOAT, false, 20, 0); attr(1, 4, GL_BYTE, true, 20, 12); attr(2, 4, GL_UNSIGNED_BYTE, true, 20, 16);
        glGenBuffers(1, &instVbo); glBindBuffer(GL_ARRAY_BUFFER, instVbo); attr(5, 4, GL_FLOAT, false, sizeof(Inst), 0); attr(6, 4, GL_FLOAT, false, sizeof(Inst), 16); glVertexAttribDivisor(5, 1); glVertexAttribDivisor(6, 1);
    }
    fxVao = vao(); glGenBuffers(1, &fxVbo); glBindBuffer(GL_ARRAY_BUFFER, fxVbo); attr(0, 3, GL_FLOAT, false, 24, 0); attr(1, 4, GL_UNSIGNED_BYTE, true, 24, 12); attr(2, 2, GL_FLOAT, false, 24, 16);
    uiVao = vao(); glGenBuffers(1, &uiVbo); glBindBuffer(GL_ARRAY_BUFFER, uiVbo); attr(0, 2, GL_FLOAT, false, 20, 0); attr(1, 2, GL_FLOAT, false, 20, 8); attr(2, 4, GL_UNSIGNED_BYTE, true, 20, 16);
    emptyVao = vao(); glBindVertexArray(0);
    shadowTarget(FAR_RES, farFbo, farTex); shadowTarget(NEAR_RES, nearFbo, nearTex); colorTarget(w, h, fbo, tex); colorTarget(w, h, midFbo, midTex); pCopy = compile(FULL_V, COPY_F); pGather = compile(FULL_V, GATHER_F); for (int i = 0; i < 2; i++) colorTarget(int(w * GATHERED), int(h * GATHERED), histFbo[i], histTex[i]);
    for (int i = 0; i < 2; i++) colorTarget(w / 4, h / 4, bloomFbo[i], bloomTex[i]);
    GLint ms = 0; glGetIntegerv(GL_MAX_SAMPLES, &ms); ms = std::min(ms, skip('m') ? 0 : 4);
    pAo = compile(FULL_V, AO_F); pAoB = compile(FULL_V, AOB_F);
    for (int i = 0; i < 2; i++) { aoTex[i] = texture(w / 2, h / 2, GL_RG8, GL_RG, GL_UNSIGNED_BYTE, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE); glGenFramebuffers(1, &aoFbo[i]); glBindFramebuffer(GL_FRAMEBUFFER, aoFbo[i]); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, aoTex[i], 0); aoOk = aoOk && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; }
    depTex = texture(w, h, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr, GL_NEAREST, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenFramebuffers(1, &depFbo); glBindFramebuffer(GL_FRAMEBUFFER, depFbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depTex, 0); { GLenum none = GL_NONE; glDrawBuffers(1, &none); glReadBuffer(GL_NONE); } aoOk = aoOk && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glGenSamplers(1, &rawDepth); glSamplerParameteri(rawDepth, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glSamplerParameteri(rawDepth, GL_TEXTURE_MAG_FILTER, GL_NEAREST); glSamplerParameteri(rawDepth, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glSamplerParameteri(rawDepth, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glSamplerParameteri(rawDepth, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    glGenFramebuffers(1, &oneFbo); glBindFramebuffer(GL_FRAMEBUFFER, oneFbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depTex, 0); if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { fprintf(stderr, "no plain picture\n"); oneFbo = 0; }
    glGenFramebuffers(1, &msFbo); glBindFramebuffer(GL_FRAMEBUFFER, msFbo);
    glGenRenderbuffers(1, &msCol); glBindRenderbuffer(GL_RENDERBUFFER, msCol); glRenderbufferStorageMultisample(GL_RENDERBUFFER, ms, GL_RGBA8, w, h); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msCol);
    glGenRenderbuffers(1, &msDep); glBindRenderbuffer(GL_RENDERBUFFER, msDep); glRenderbufferStorageMultisample(GL_RENDERBUFFER, ms, GL_DEPTH_COMPONENT24, w, h); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msDep);
    if (getenv("TW_DUMP")) { for (const char* v : {LEAN "f", LEAN "b", LEAN "t", LEAN "fbt"}) setSkip(v); setSkip(LEAN); glBindFramebuffer(GL_FRAMEBUFFER, msFbo); } // playtest::tune times the city without these
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; GLenum e = glGetError(); if (e) fprintf(stderr, "gl init error %x\n", e);
    return ok;
}
void Renderer::upload(GLuint vbo, const void* d, size_t n) { glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(n), d, GL_STREAM_DRAW); }
void Renderer::begin(V3 f) { focus = f; bodies.clear(); mirrors.clear(); insts.clear(); things.clear(); fxA.clear(); fxG.clear(); ui.clear(); cmds.clear(); cmds.push_back({0, 0, {}, false}); drawCalls = 0;
    cam.f = norm(cam.at - cam.eye); cam.r = norm(cross(cam.f, cam.up)); cam.u = cross(cam.r, cam.f); cam.view = lookAt(cam.eye, cam.at, cam.up); cam.proj = perspective(cam.fov, 16.f / 9, .15f, 3000); cam.vp = cam.proj * cam.view; }
void Renderer::body(BodyKind k, const Rig& r, const Palette& p) {
    BodyDraw d; d.kind = k; memcpy(d.skin, r.skin, sizeof d.skin); d.pal = p; d.pos = r.pos; d.sway = r.sway; d.head = r.at(J_HEAD, {0,.165f,-.022f}); d.headR = .086f * r.scale; for (V3& c : d.pal.c) c = c * c; bodies.push_back(d);
}
void Renderer::prop(BodyKind k, const M4& at, const Palette& p, V3 pos) { BodyDraw d; d.kind = k; d.pal = p; d.pos = pos; for (V3& c : d.pal.c) c = c * c; memcpy(d.skin, at.m, 64); bodies.push_back(d); } // one piece: only the first joint is used
bool Renderer::visible(V3 lo, V3 hi, const M4& m) const {
    const float* a = m.m;
    for (int i = 0; i < 6; i++) { float s = i & 1 ? -1.f : 1.f; int r = i >> 1; V3 n{a[3]+s*a[r], a[7]+s*a[4+r], a[11]+s*a[8+r]}; float d = a[15]+s*a[12+r];
        if (n.x*(n.x>0?hi.x:lo.x) + n.y*(n.y>0?hi.y:lo.y) + n.z*(n.z>0?hi.z:lo.z) + d < 0) return false; }
    return true;
}
static const float NEAR_BLOCKS = 66; // the near shadow map ends well inside this, and cracks and grain are too small to see beyond it
void Renderer::drawCity(const M4& vp, int part, int far) { // far: 0 any distance, 1 only near blocks, 2 only distant ones. // part 0: everything, 1: window walls, 2: the rest; nearest blocks first
    static std::vector<std::pair<float, int>> order; order.clear();
    for (size_t i = 0; i < city.chunks.size(); i++) { const Chunk& c = city.chunks[i]; if (!visible(c.lo, c.hi, vp)) continue; V3 q{clampf(cam.eye.x, c.lo.x, c.hi.x), 0, clampf(cam.eye.z, c.lo.z, c.hi.z)}; order.push_back({len(q - flat(cam.eye)), int(i)}); }
    if (part) std::sort(order.begin(), order.end());
    glBindVertexArray(cityVao);
    for (auto& o : order) { if (far && (o.first > NEAR_BLOCKS) != (far == 2)) continue; const Chunk& c = city.chunks[o.second]; int skip = o.first > (::skip('v') ? 110 : 230) ? c.fine : 0, first = part == 2 ? c.first + c.walls : c.first, n = part == 1 ? c.walls : (part == 2 ? c.count - c.walls : c.count) - skip; if (n) { glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_INT, (void*)(size_t(first) * 4)); drawCalls++; tris += n / 3; } }
}
void Renderer::drawTwins() { // drawn behind the surface they are seen in, and only as strongly as each pixel of it shines
    GLuint p = pTwin; GLint b = loc(p, "uB"), pal = loc(p, "uPal"), gl = loc(p, "uGlow"), sw = loc(p, "uSway"), hd = loc(p, "uHead"), fl = loc(p, "uFlip");
    glEnable(GL_BLEND); glBlendFuncSeparate(GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_ZERO, GL_ONE); glDepthFunc(GL_GREATER); glDepthMask(GL_FALSE); glFrontFace(GL_CW);
    for (const Mirror& q : mirrors) { if (dot(cam.eye, q.n) - q.d < .02f) continue; const V3 n = q.n; M4 m; const float a[3] = {n.x, n.y, n.z}; for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) m.m[c * 4 + r] = (c == r ? 1.f : 0.f) - 2 * a[c] * a[r]; for (int r = 0; r < 3; r++) m.m[12 + r] = 2 * q.d * a[r]; glUniformMatrix4fv(fl, 1, GL_FALSE, m.m); int left = 5;
        for (const BodyDraw& d : bodies) { if (d.kind >= BODY_DRONE) continue; const float off = dot(d.pos, n) - q.d; if (off < -.4f || off > 12 || len(d.pos - cam.eye) > 26) continue; const V3 t = d.pos - n * (2 * off); if (!visible(t - V3{2,2,2}, t + V3{2,3,2}, cam.vp)) continue; const bool extra = d.kind >= BODY_HAIR; if (!extra && left-- <= 0) break;
            const int l = len(t - cam.eye) * cam.fov < 7 ? 1 : 2; if (!bodyN[d.kind][l]) continue; glBindVertexArray(bodyVao[d.kind][l]); glUniformMatrix4fv(b, J_COUNT, GL_FALSE, d.skin); glUniform3f(sw, d.sway.x, d.sway.y, d.sway.z); glUniform4f(hd, d.head.x, d.head.y, d.head.z, d.headR); glUniform3fv(pal, 8, &d.pal.c[0].x); glUniform1f(gl, d.pal.glow); glDrawElements(GL_TRIANGLES, bodyN[d.kind][l], GL_UNSIGNED_SHORT, nullptr); drawCalls++; } }
    glFrontFace(GL_CCW); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}
void Renderer::drawBodies(GLuint p, bool depth, bool main) {
    GLint b = loc(p, "uB"), pal = loc(p, "uPal"), gl = loc(p, "uGlow"), sw = loc(p, "uSway"), hd = loc(p, "uHead"); int last = -1;
    for (const BodyDraw& d : bodies) {
        if (skip('d')) break; if (!visible(d.pos - V3{2,1,2}, d.pos + V3{2,4,2}, depth && !main ? nearVp : cam.vp)) continue;
        if (!depth && d.kind < BODY_DRONE) { V3 q = cam.eye - d.pos; if (hypotf(q.x, q.z) < .55f && q.y > -.3f && q.y < 2.3f) continue; } // nobody is seen from the inside
        float far = len(d.pos + V3{0,1,0} - cam.eye) * cam.fov; int l = depth ? 2 : far < (d.kind == BODY_HERO ? 5.f : closeUp) ? 0 : far < 17 ? 1 : 2; if (skip('h')) l = std::max(l, 1); if (!bodyN[d.kind][l]) continue; if (d.kind * LEVELS + l != last) glBindVertexArray(bodyVao[d.kind][l]); last = d.kind * LEVELS + l;
        glUniformMatrix4fv(b, d.kind >= BODY_DRONE ? 1 : J_COUNT, GL_FALSE, d.skin); glUniform3f(sw, d.sway.x, d.sway.y, d.sway.z); glUniform4f(hd, d.head.x, d.head.y, d.head.z, d.headR); if (!depth) { glUniform3fv(pal, 8, &d.pal.c[0].x); glUniform1f(gl, d.pal.glow); }
        glDrawElements(GL_TRIANGLES, bodyN[d.kind][l], GL_UNSIGNED_SHORT, nullptr); drawCalls++; tris += bodyN[d.kind][l] / 3;
    }
}
void Renderer::pickCars(const M4& vp) { // the cars this view can see
    shown.clear(); carNear = trucks = 0; for (const Inst& i : insts) { const bool truck = i.kind > 1.5f; const float r = truck ? 8.f : 3.2f; if (!visible(i.p - V3{r,1,r}, i.p + V3{r,5,r}, vp)) continue; shown.push_back(i); if (truck) trucks++; else carNear += len(i.p - cam.eye) < 32; }
    if (!shown.empty()) upload(instVbo, shown.data(), shown.size() * sizeof(Inst));
}
void Renderer::drawCars(GLuint, bool depth) { // the nearest ones come first in the list and get the full model
    if (shown.empty()) return; glBindVertexArray(instVao); glBindBuffer(GL_ARRAY_BUFFER, instVbo); const int all = int(shown.size()), n = all - trucks;
    for (int l = 0; l < 2; l++) { int first = l ? carNear : 0, count = l ? n - carNear : carNear; if (!count) continue; attr(5, 4, GL_FLOAT, false, sizeof(Inst), first * int(sizeof(Inst))); attr(6, 4, GL_FLOAT, false, sizeof(Inst), first * int(sizeof(Inst)) + 16); int m = depth ? 1 : l; glDrawArraysInstanced(GL_TRIANGLES, carAt[m], carCount[m], count); drawCalls++; tris += carCount[m] / 3 * count; }
    if (trucks) { attr(5, 4, GL_FLOAT, false, sizeof(Inst), n * int(sizeof(Inst))); attr(6, 4, GL_FLOAT, false, sizeof(Inst), n * int(sizeof(Inst)) + 16); const int m = depth || len(shown[size_t(n)].p - cam.eye) > 60 ? 3 : 2; glDrawArraysInstanced(GL_TRIANGLES, carAt[m], carCount[m], trucks); drawCalls++; tris += carCount[m] / 3 * trucks; }
}
void Renderer::drawRoom(bool depth) {
    Room& k = rooms.r[room]; GLuint p = depth ? pRoomD : pRoom; const M4 id; GLint um_ = loc(p, "uM"), us = loc(p, "uSelf"), uo = loc(p, "uO"), ug = loc(p, "uGlow"); auto part = [&](const Range& r) { if (r.count) { glDrawElements(GL_TRIANGLES, r.count, GL_UNSIGNED_INT, (void*)(size_t(r.first) * 4)); drawCalls++; } };
    if (!depth && !things.empty()) { glBindVertexArray(thingVao); glUniform3f(uo, 0, 0, 0); for (const ThingDraw& t : things) { glUniformMatrix4fv(um_, 1, GL_FALSE, t.at.m); glUniform4f(us, t.light.x, t.light.y, t.light.z, 1); glUniform1f(ug, std::max(0.f, t.glow)); if (t.glow < 0) glUniform1f(loc(pRoom, "uSunny"), 0); part(rooms.thing[t.kind]); } }
    glBindVertexArray(roomVao[room]); if (!depth) { glUniform3f(uo, k.o.x, k.o.y, k.o.z); glUniform4f(us, 0, 0, 0, 0); glUniform1f(ug, 0); } if (k.slide < 1) { M4 m = translate(k.leafSlide * smooth(0, 1, k.slide)); glUniformMatrix4fv(um_, 1, GL_FALSE, m.m); part(k.leaf); }
    { M4 m = translate(k.hinge) * euler({0, 1.65f * smooth(0, 1, k.ajar), 0}) * translate(-k.hinge); glUniformMatrix4fv(um_, 1, GL_FALSE, m.m); part(k.way); }
    glUniformMatrix4fv(um_, 1, GL_FALSE, id.m); part(k.solid); if (!depth) part(k.pane);
}
void Renderer::common(GLuint p) {
    glUseProgram(p); const TimeOfDay& t = TIMES[timeIndex]; um(p, "uVp", cam.vp); u3(p, "uEye", cam.eye); u3(p, "uSun", norm(t.sun)); u3(p, "uSunCol", t.sunCol); u3(p, "uZen", t.zenith); u3(p, "uHor", t.horizon); u3(p, "uAmb", t.ambient); if (room >= 0 && p == pBody) { u3(p, "uHor", roomLight * .55f); u3(p, "uAmb", roomLight * .50f); if (!rooms.r[room].sky) u3(p, "uSunCol", {}); }
    glUniform1f(loc(p, "uFog"), t.fog); glUniform1f(loc(p, "uLights"), room >= 0 && p == pBody ? 0.f : t.lights * power); glUniform1f(loc(p, "uExp"), room >= 0 ? rooms.r[room].expo : t.exposure * (.62f + .38f * power)); glUniform1f(loc(p, "uClock"), clock); glUniform1f(loc(p, "uKeen"), gather ? .75f * (.15f + .85f * std::min(1.f, res / GATHERED)) : .75f); // how fine a detail may be: gathered pictures hold more than one
    um(p, "uFar", farVp); um(p, "uNear", nearVp); glUniform1i(loc(p, "uFarT"), 0); glUniform1i(loc(p, "uNearT"), 1); glUniform1i(loc(p, "uNoise"), 2); glUniform1i(loc(p, "uSurf"), 3); glUniform1i(loc(p, "uGrain"), 4); glUniform1i(loc(p, "uNrm"), 5); glUniform1i(loc(p, "uNearD"), 6); glUniform2f(loc(p, "uPen"), nearDeep, nearWide);
}
void Renderer::end() {
    const int fullW = w, fullH = h; tris = lapTris = 0; lap(nullptr); w = std::max(64, int(fullW * res) & ~7); h = std::max(36, int(fullH * res) & ~3);
    // First of all: the shadow pass below draws the room too, and the Apple TV crashes on a buffer that is still empty.
    if (room >= 0 && roomTime[room] != timeIndex) { Room& k = rooms.r[room]; k.bake(timeIndex); roomTime[room] = timeIndex; glBindBuffer(GL_ARRAY_BUFFER, roomVbo[room]); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(k.v.size() * sizeof(RVtx)), k.v.data(), GL_STATIC_DRAW); }
    const M4 still = cam.vp; V2 aside{0, 0}; if (gather) { beat = (beat + 1) % 16; auto part = [](int i, int b) { float f = 1, r = 0; while (i > 0) { f /= float(b); r += f * float(i % b); i /= b; } return r - .5f; }; aside = {part(beat + 1, 2), part(beat + 1, 3)}; for (int c = 0; c < 4; c++) { cam.vp.m[c * 4] += 2 * aside.x / w * cam.vp.m[c * 4 + 3]; cam.vp.m[c * 4 + 1] += 2 * aside.y / h * cam.vp.m[c * 4 + 3]; } } // each picture a little aside from the last
    V3 sun = norm(TIMES[timeIndex].sun); GLenum depthAtt = GL_DEPTH_ATTACHMENT;
    std::sort(insts.begin(), insts.end(), [&](const Inst& a, const Inst& b) { V3 p = a.p - cam.eye, q = b.p - cam.eye; return dot(p, p) < dot(q, q); }); std::stable_partition(insts.begin(), insts.end(), [](const Inst& i) { return i.kind < 1.5f; });
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_LEQUAL); glDisable(GL_BLEND); glDisable(GL_SCISSOR_TEST); glEnable(GL_CULL_FACE); glCullFace(GL_BACK);
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 2);
    if (farTime != timeIndex) { // the sun only moves when the time of day changes, so the city-wide map is drawn once
        farTime = timeIndex; farVp = ortho(760, 760, 1, 2400) * lookAt(sun * 1200, {}, {0,1,0});
        glBindFramebuffer(GL_FRAMEBUFFER, farFbo); glViewport(0, 0, FAR_RES, FAR_RES); glClear(GL_DEPTH_BUFFER_BIT); glUseProgram(pCityD); um(pCityD, "uVp", farVp); drawCity(farVp, 0);
    }
    if (!skip('n')) { // near map follows the player, snapped to texels so edges do not crawl
        const Room* in = room >= 0 ? &rooms.r[room] : nullptr; const float R = in ? len(in->size) * .5f / .82f : 34; M4 v = lookAt(sun * 300, {}, {0,1,0}); V3 q = v.point(in ? in->o + V3{0, in->size.y / 2, 0} : focus); float tx = 2 * R / NEAR_RES; q.x = floorf(q.x / tx) * tx; q.y = floorf(q.y / tx) * tx;
        nearVp = (in ? ortho(R, R, 296 - R, 304 + R) : ortho(R, R, -100, 420)) * translate({-q.x, -q.y, -q.z - 300}) * v;
        nearWide = 2 * R; nearDeep = in ? 8 + 2 * R : 520;
        glBindFramebuffer(GL_FRAMEBUFFER, nearFbo); glViewport(0, 0, NEAR_RES, NEAR_RES); glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(pCityD); um(pCityD, "uVp", nearVp); if (room < 0) drawCity(nearVp, 0); else if (rooms.r[room].sky) { glUseProgram(pRoomD); um(pRoomD, "uVp", nearVp); glDisable(GL_CULL_FACE); drawRoom(true); glEnable(GL_CULL_FACE); } glUseProgram(pBodyD); um(pBodyD, "uVp", nearVp); drawBodies(pBodyD, true); pickCars(nearVp); glUseProgram(pCarD); um(pCarD, "uVp", nearVp); drawCars(pCarD, true);
    }
    glDisable(GL_POLYGON_OFFSET_FILL); lap("shadows");
    V3 key{0,1,0}, keyC{}, at[3], col[3]; if (room >= 0) { const Room& k = rooms.r[room]; std::vector<std::pair<float, int>> o; for (size_t i = 0; i < k.lamps.size(); i++) { V3 d = k.lamps[i].p + k.o - focus; o.push_back({-(k.lamps[i].col.x + k.lamps[i].col.y + k.lamps[i].col.z) / (dot(d, d) + 1.f), int(i)}); } std::sort(o.begin(), o.end()); for (int i = 0; i < 3 && i < int(o.size()); i++) { const Lamp& l = k.lamps[o[i].second]; at[i] = l.p + k.o; col[i] = l.col; } if (!o.empty()) { V3 d = at[0] - focus - V3{0,1.2f,0}; key = norm(d); keyC = col[0] / (dot(d, d) + .8f) * .75f; } }
    const bool one = oneFbo && (METAL || skip('x')); glBindFramebuffer(GL_FRAMEBUFFER, one ? oneFbo : msFbo); glViewport(0, 0, w, h); { float k = skip('g') ? .5f : 0; glClearColor(k, k, k, 0); } glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    GLuint texs[] = {farTex, nearTex, noise}; for (int i = 0; i < 3; i++) { glActiveTexture(GL_TEXTURE0 + i); glBindTexture(GL_TEXTURE_2D, texs[i]); } glActiveTexture(GL_TEXTURE6); glBindTexture(GL_TEXTURE_2D, nearTex); glBindSampler(6, rawDepth); glActiveTexture(GL_TEXTURE5); glBindTexture(GL_TEXTURE_2D_ARRAY, nrm); glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D_ARRAY, surf); glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_3D, grain); glActiveTexture(GL_TEXTURE0);
    common(pBody); { const TimeOfDay& t = TIMES[timeIndex]; u3(pBody, "uFill", (t.ambient * 1.15f + t.horizon * .30f) * fill); if (room >= 0) u3(pBody, "uFill", roomLight * (.22f + .45f * fill)); u3(pBody, "uKey", key); u3(pBody, "uKeyC", keyC); } drawBodies(pBody, false); pickCars(cam.vp); common(pCar); if (room < 0) drawCars(pCar, false);
    if (room >= 0) { common(pRoom); glUniform1f(loc(pRoom, "uSunny"), rooms.r[room].sky); glUniform3fv(loc(pRoom, "uLamp"), 3, &at[0].x); glUniform3fv(loc(pRoom, "uLampC"), 3, &col[0].x); u3(pRoom, "uTint", {.55f,.85f,.90f}); float ft[16] = {}; int n = 0; for (const BodyDraw& b : bodies) if (n < 4 && b.kind < BODY_HAIR) { ft[n * 4] = b.pos.x; ft[n * 4 + 1] = b.pos.y; ft[n * 4 + 2] = b.pos.z; ft[n++ * 4 + 3] = 1; } glUniform4fv(loc(pRoom, "uFeet"), 4, ft); drawRoom(false); }
    else if (!skip('c')) { const bool lod = !skip('l'); common(pWall); drawCity(cam.vp, 1, lod); common(pCity); drawCity(cam.vp, 2, lod); if (lod) { common(pWallFar); drawCity(cam.vp, 1, 2); common(pCityFar); drawCity(cam.vp, 2, 2); } }
    if (!mirrors.empty() && !skip('y')) { common(pTwin); { const TimeOfDay& t = TIMES[timeIndex]; u3(pTwin, "uFill", room >= 0 ? roomLight * (.22f + .45f * fill) : (t.ambient * 1.15f + t.horizon * .30f) * fill); u3(pTwin, "uKey", key); u3(pTwin, "uKeyC", keyC); } drawTwins(); }
    glDisable(GL_CULL_FACE); glBindVertexArray(emptyVao); if (room < 0 && !skip('w')) { common(pWater); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
    if (room < 0 && !skip('s')) { common(pSky); u3(pSky, "uF", cam.f); u3(pSky, "uR", cam.r); u3(pSky, "uU", cam.u); float t = tanf(cam.fov / 2); glUniform2f(loc(pSky, "uTan"), t * 16 / 9, t); glDrawArrays(GL_TRIANGLES, 0, 3); } drawCalls += 2;
    glEnable(GL_BLEND); glDepthMask(GL_FALSE);
    size_t nA = fxA.size(); fxA.insert(fxA.end(), fxG.begin(), fxG.end());
    if (!fxA.empty()) { upload(fxVbo, fxA.data(), fxA.size() * sizeof(FxVtx)); glUseProgram(pFx); um(pFx, "uVp", cam.vp); glBindVertexArray(fxVao);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); if (nA) glDrawArrays(GL_TRIANGLES, 0, GLsizei(nA)); glBlendFunc(GL_SRC_ALPHA, GL_ONE); if (fxA.size() > nA) glDrawArrays(GL_TRIANGLES, GLint(nA), GLsizei(fxA.size() - nA)); }
    glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST);
    if (!one) { glBindFramebuffer(GL_READ_FRAMEBUFFER, msFbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo); } if (!one) glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    const bool ao = aoOk && !skip('a');
    if (ao && !one) { // the depth goes along, for the darkening of corners
        if (!aoTried) while (glGetError() != GL_NO_ERROR) {}
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, depFbo); glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        if (!aoTried) { aoTried = true; if (glGetError() != GL_NO_ERROR) aoOk = false; fprintf(stderr, "corner shading %s\n", aoOk ? "on" : "not available here"); }
    }
    GLenum inv[] = {GL_COLOR_ATTACHMENT0, depthAtt}; if (!one) glInvalidateFramebuffer(GL_READ_FRAMEBUFFER, 2, inv); else if (!ao) glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, &depthAtt);
    lap("scene"); glActiveTexture(GL_TEXTURE0); glBindVertexArray(emptyVao); glViewport(0, 0, w / 4, h / 4); float sx = float(w) / fullW, sy = float(h) / fullH;
    auto pass = [&](GLuint p, GLuint dst, GLuint src, float px, float py) { glBindFramebuffer(GL_FRAMEBUFFER, dst); glUseProgram(p); glBindTexture(GL_TEXTURE_2D, src); glUniform1i(loc(p, "uT"), 0); glUniform2f(loc(p, "uPx"), px, py); glUniform2f(loc(p, "uS"), sx, sy); glDrawArrays(GL_TRIANGLES, 0, 3); };
    if (ao && aoOk) { glViewport(0, 0, w / 2, h / 2); glBindFramebuffer(GL_FRAMEBUFFER, aoFbo[0]); glUseProgram(pAo); glBindTexture(GL_TEXTURE_2D, depTex); glUniform1i(loc(pAo, "uD"), 0); glUniform1i(loc(pAo, "uN"), skip('j') ? 4 : 6); glUniform2f(loc(pAo, "uS"), sx, sy); float t = tanf(cam.fov / 2); glUniform2f(loc(pAo, "uTan"), t * 16 / 9, t); glDrawArrays(GL_TRIANGLES, 0, 3);
        pass(pAoB, aoFbo[1], aoTex[0], 2.f / fullW, 2.f / fullH); glViewport(0, 0, w / 4, h / 4); }
    lap("corners"); if (!skip('q')) { pass(pDown, bloomFbo[0], tex, 1.f / fullW, 1.f / fullH); pass(pBlur, bloomFbo[1], bloomTex[0], 5.f / fullW, 0); pass(pBlur, bloomFbo[0], bloomTex[1], 0, 5.f / fullH); }
    lap("glow"); const bool mid = !skip('o'); // finish the picture at the size it was drawn, then enlarge it with a single read per pixel
    glBindFramebuffer(GL_FRAMEBUFFER, mid ? midFbo : target); if (mid) glViewport(0, 0, w, h); else glViewport(0, 0, outW, outH); glClear(GL_COLOR_BUFFER_BIT); glUseProgram(pPost); glBindTexture(GL_TEXTURE_2D, tex); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, bloomTex[0]); glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, aoTex[1]); glActiveTexture(GL_TEXTURE0); glUniform1i(loc(pPost, "uA"), 2); glUniform1f(loc(pPost, "uAo"), ao && aoOk ? .85f : 0);
    glUniform1i(loc(pPost, "uT"), 0); glUniform1i(loc(pPost, "uB"), 1); glUniform2f(loc(pPost, "uFx"), one && !gather ? 1.f / fullW : 0, 1.f / fullH); glUniform1f(loc(pPost, "uBlur"), blur); glUniform1f(loc(pPost, "uCrisp"), skip('u') ? 0.f : .8f); glUniform2f(loc(pPost, "uS"), sx, sy); glUniform1f(loc(pPost, "uDim"), dim); glUniform1f(loc(pPost, "uSat"), sat); glUniform4f(loc(pPost, "uFlash"), flashCol.x, flashCol.y, flashCol.z, flash); glDrawArrays(GL_TRIANGLES, 0, 3);
    lap("finish"); cam.vp = still; GLuint from = midTex; if (gather && mid) { const int to = histAt ^ 1; if (wasPlace != room) histOk = false; const GLuint p = pGather; glBindFramebuffer(GL_FRAMEBUFFER, histFbo[to]); glViewport(0, 0, int(fullW * GATHERED), int(fullH * GATHERED)); glUseProgram(p); glBindTexture(GL_TEXTURE_2D, midTex); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, histTex[histAt]); glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, depTex); glActiveTexture(GL_TEXTURE0);
        glUniform1i(loc(p, "uT"), 0); glUniform1i(loc(p, "uH"), 1); glUniform1i(loc(p, "uD"), 2); glUniform2f(loc(p, "uSize"), float(w), float(h)); glUniform2f(loc(p, "uAside"), aside.x, aside.y); const float t = tanf(cam.fov / 2); glUniform2f(loc(p, "uTan"), t * 16 / 9, t); u3(p, "uEye", cam.eye); u3(p, "uF", cam.f); u3(p, "uR", cam.r); u3(p, "uU", cam.u); u3(p, "uStep", focus - wasFocus); glUniform4f(loc(p, "uHim"), focus.x, focus.y + 1, focus.z, 1.4f); um(p, "uWas", wasVp); glUniform1f(loc(p, "uNew"), histOk && len(focus - wasFocus) < 4 ? 0.f : 1.f); glDrawArrays(GL_TRIANGLES, 0, 3); histAt = to; histOk = true; from = histTex[to]; sx = sy = 1; lap("gather"); } else histOk = false;
    wasVp = still; wasFocus = focus; wasPlace = room; if (mid) { glBindFramebuffer(GL_FRAMEBUFFER, target); glViewport(0, 0, outW, outH); glClear(GL_COLOR_BUFFER_BIT); glUseProgram(pCopy); glBindTexture(GL_TEXTURE_2D, from); glUniform1i(loc(pCopy, "uT"), 0); glUniform2f(loc(pCopy, "uS"), sx, sy); glDrawArrays(GL_TRIANGLES, 0, 3); }
    cmds.back().count = int(ui.size()) - cmds.back().first;
    if (!ui.empty()) { upload(uiVbo, ui.data(), ui.size() * sizeof(UiVtx)); glBindVertexArray(uiVao); glUseProgram(pUi); glBindTexture(GL_TEXTURE_2D, fontTex); glUniform1i(loc(pUi, "uT"), 0); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (const UiCmd& c : cmds) { if (!c.count) continue; if (c.clipped) { float k = outW / 1920.f; glEnable(GL_SCISSOR_TEST); glScissor(int(c.clip[0]*k), int(outH - (c.clip[1]+c.clip[3])*k), int(c.clip[2]*k), int(c.clip[3]*k)); } else glDisable(GL_SCISSOR_TEST); glDrawArrays(GL_TRIANGLES, c.first, c.count); drawCalls++; }
        glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); }
    lap("enlarge, text"); glBindVertexArray(0); w = fullW; h = fullH;
}
// ---- World effects
static void fxQuad(std::vector<FxVtx>& v, V3 a, V3 b, V3 c, V3 d, uint32_t ca, uint32_t cb, V2 ta, V2 tb, V2 tc, V2 td) { v.push_back({a,ca,ta}); v.push_back({b,ca,tb}); v.push_back({c,cb,tc}); v.push_back({a,ca,ta}); v.push_back({c,cb,tc}); v.push_back({d,cb,td}); }
void Renderer::ribbon(V3 a, V3 b, float wa, float wb, V3 col, float aa, float ab, bool glow) {
    V3 s = norm(cross(b - a, cam.eye - (a + b) * .5f)); fxQuad(glow ? fxG : fxA, a - s * wa, a + s * wa, b + s * wb, b - s * wb, rgba(col, aa), rgba(col, ab), {-.7f,0}, {.7f,0}, {.7f,0}, {-.7f,0});
}
void Renderer::cable(V3 a, V3 b, V3 da, V3 db, float r, V3 col) { // a round, lit cable; only the sides that face the camera
    const TimeOfDay& t = TIMES[timeIndex]; const int S = 8; V3 sun = norm(t.sun), hv = norm(sun + norm(cam.eye - (a + b) * .5f)), xa = norm(cross(da, {0,1,0}), {1,0,0}), ya = cross(xa, da), xb = norm(cross(db, {0,1,0}), {1,0,0}), yb = cross(xb, db); float day = t.lights > .9f ? .35f : 1;
    auto lit = [&](V3 n) { float l = std::max(dot(n, sun), 0.f), s = std::max(dot(n, hv), 0.f); s *= s; s *= s; s *= s; return rgba(col * (.75f + .35f * n.y + 2.4f * l * day) + V3{1,.96f,.90f} * (s * s * .26f * day), 1); };
    for (int i = 0; i < S; i++) { float p = i * 2 * PI / S, q = (i + 1) * 2 * PI / S; V3 n0 = xa * cosf(p) + ya * sinf(p), n1 = xa * cosf(q) + ya * sinf(q), m0 = xb * cosf(p) + yb * sinf(p), m1 = xb * cosf(q) + yb * sinf(q); if (dot(n0 + n1, cam.eye - a) <= 0 && dot(m0 + m1, cam.eye - b) <= 0) continue;
        FxVtx v[4] = {{a + n0 * r, lit(n0), {}}, {a + n1 * r, lit(n1), {}}, {b + m1 * r, lit(m1), {}}, {b + m0 * r, lit(m0), {}}}; for (int k : {0, 1, 2, 0, 2, 3}) fxA.push_back(v[k]); }
}
V3 Renderer::hazed(V3 col, V3 at) const { const TimeOfDay& t = TIMES[timeIndex]; return mix3(col, V3{sqrtf(t.horizon.x), sqrtf(t.horizon.y), sqrtf(t.horizon.z)} * .85f, 1 - expf(-len(at - cam.eye) * t.fog)); }
void Renderer::sprite(V3 p, float r, V3 col, float a, bool glow, float rot, float st) {
    V3 x = (cam.r * cosf(rot) + cam.u * sinf(rot)) * r * st, y = (cam.u * cosf(rot) - cam.r * sinf(rot)) * r; uint32_t c = rgba(col, a); fxQuad(glow ? fxG : fxA, p - x - y, p + x - y, p + x + y, p - x + y, c, c, {-1,-1}, {1,-1}, {1,1}, {-1,1});
}
void Renderer::ringFx(V3 c, V3 n, float r, float th, V3 col, float a, bool glow) {
    V3 x = norm(cross(n, fabsf(n.y) > .9f ? V3{1,0,0} : V3{0,1,0})), y = cross(n, x); const int S = 36; uint32_t k = rgba(col, a);
    for (int i = 0; i < S; i++) { float p = i*2*PI/S, q = (i+1)*2*PI/S; V3 d = x*cosf(p) + y*sinf(p), e = x*cosf(q) + y*sinf(q); fxQuad(glow ? fxG : fxA, c+d*(r-th), c+d*(r+th), c+e*(r+th), c+e*(r-th), k, k, {-.7f,0}, {.7f,0}, {.7f,0}, {-.7f,0}); }
}
void Renderer::triFx(V3 a, V3 b, V3 c, V3 col, float al) { uint32_t k = rgba(col, al); fxA.push_back({a,k,{}}); fxA.push_back({b,k,{}}); fxA.push_back({c,k,{}}); }
bool Renderer::project(V3 p, V2& o) const { V4 c = cam.vp.full(p); if (c.w < .1f) return false; o = {(c.x / c.w + 1) * 960, (1 - c.y / c.w) * 540}; return true; }
// ---- Interface
void Renderer::quad2(V2 a, V2 b, V2 c, V2 d, V3 col, float al) { uint32_t k = rgba(col, al); V2 u{-1, 0}; for (V2 p : {a, b, c, a, c, d}) ui.push_back({p, u, k}); }
void Renderer::fade(float x, float y, float w, float h, V3 c, float t, float b) { uint32_t p = rgba(c, t), q = rgba(c, b); V2 u{-1, 0}; ui.push_back({{x,y}, u, p}); ui.push_back({{x+w,y}, u, p}); ui.push_back({{x+w,y+h}, u, q}); ui.push_back({{x,y}, u, p}); ui.push_back({{x+w,y+h}, u, q}); ui.push_back({{x,y+h}, u, q}); }
void Renderer::picture(int i, const Palette& pal, float cx, float cy, float size) { // the real model seen from the side it is worn on, turned a little, far triangles first
    for (const Shape& k : shapes) if (k.i == i && k.size == size && !memcmp(&k.pal, &pal, sizeof pal)) { for (const UiVtx& v : k.v) ui.push_back({{v.p.x + cx, v.p.y + cy}, v.uv, v.c}); return; } // worked out once for each size
    const Model& m = held[i]; if (m.v.empty()) return; Shape made{i, size, pal, {}}; const V3 out = norm({-.8f,0,-.6f}), view = norm(out + V3{.35f,.25f,.35f}), right = norm(cross(V3{0,1,0}, view)), up = cross(view, right); const float tilt = i == 1 || i == 5 ? 0.f : .75f, ct = cosf(tilt), st = sinf(tilt);
    static std::vector<V3> at; at.resize(m.v.size()); V2 lo{1e9f,1e9f}, hi{-1e9f,-1e9f}; for (size_t k = 0; k < m.v.size(); k++) { const V3 q = m.v[k].p; const float x = dot(q, right), y = dot(q, up); at[k] = {x * ct - y * st, x * st + y * ct, dot(q, view)}; }
    static std::vector<std::pair<float, int>> order; order.clear(); for (size_t t = 0; t + 2 < m.idx.size(); t += 3) { const BodyVtx& a = m.v[m.idx[t]]; if (a.mat == 1) continue; /* not the straps */ float d = 0; for (int k = 0; k < 3; k++) { const V3 q = at[m.idx[t + k]]; d += q.z; lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)}; hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)}; } order.push_back({d, int(t)}); }
    if (order.empty()) return; std::sort(order.begin(), order.end()); const float s = size / std::max({hi.x - lo.x, hi.y - lo.y, .01f}), mx = (lo.x + hi.x) / 2, my = (lo.y + hi.y) / 2; const V3 light = norm(view + up * .8f - right * .5f);
    for (auto& o : order) { V2 q[3]; uint32_t c[3]; for (int k = 0; k < 3; k++) { const int v = m.idx[o.second + k]; const BodyVtx& b = m.v[v]; q[k] = {(at[v].x - mx) * s, -(at[v].y - my) * s}; auto part = [&](int sh) { return float(int8_t(b.n >> sh & 255)) / 127; }; const V3 n = norm({part(0), part(8), part(16)}); const float d = std::max(0.f, dot(n, light)), shine = b.mat == 3 ? powf(d, 12) * .35f : 0; V3 col = pal.c[b.color & 7] * (b.mat == 7 && pal.glow > 0 ? 1.15f : .38f + .72f * d) + V3{shine, shine, shine}; c[k] = rgba(col); }
        for (int k = 0; k < 3; k++) made.v.push_back({q[k], {-1, 0}, c[k]}); }
    shapes.push_back(std::move(made)); picture(i, pal, cx, cy, size);
}
void Renderer::rect(float x, float y, float w, float h, V3 c, float a) { quad2({x,y}, {x+w,y}, {x+w,y+h}, {x,y+h}, c, a); }
void Renderer::line2(V2 a, V2 b, float w, V3 c, float al) { float dx = b.x-a.x, dy = b.y-a.y, l = std::max(hypotf(dx, dy), .01f), nx = -dy/l*w/2, ny = dx/l*w/2; quad2({a.x+nx,a.y+ny}, {b.x+nx,b.y+ny}, {b.x-nx,b.y-ny}, {a.x-nx,a.y-ny}, c, al); }
void Renderer::disc2(V2 c, float r, V3 col, float a, float hole) { const int S = 28; for (int i = 0; i < S; i++) { float p = i*2*PI/S, q = (i+1)*2*PI/S; quad2({c.x+cosf(p)*hole,c.y+sinf(p)*hole}, {c.x+cosf(p)*r,c.y+sinf(p)*r}, {c.x+cosf(q)*r,c.y+sinf(q)*r}, {c.x+cosf(q)*hole,c.y+sinf(q)*hole}, col, a); } }
static int glyphIndex(const std::string& s, size_t& i) { // ASCII plus a few two-byte characters
    unsigned char c = (unsigned char)s[i++]; if (c < 128) return c < 32 ? 0 : c - 32;
    if (c == 0xC2 && i < s.size()) { unsigned char d = (unsigned char)s[i++]; return d == 0xB7 ? 95 : d == 0xB0 ? 98 : 0; }
    if (c == 0xC3 && i < s.size()) { unsigned char d = (unsigned char)s[i++]; return d == 0x97 ? 97 : d == 0xA9 ? 99 : 0; }
    if (c == 0xE2) { i += 2; return 96; } return 0;
}
static float glyphAdv(int g, Font f, float size) { float a = FONT_G[g + (f == F_BOLD ? FONT_N : 0)][6]; if (g >= 16 && g <= 25) a = FONT_G[16 + (f == F_BOLD ? FONT_N : 0)][6]; return a * size / FONT_PX; } // digits share one width
float Renderer::textW(float size, const std::string& s, Font f) { float w = 0; for (size_t i = 0; i < s.size();) w += glyphAdv(glyphIndex(s, i), f, size); return w; }
float Renderer::text(float x, float y, float size, const std::string& s, V3 c, float a, Font f, int align, bool shadow) {
    if (shadow) text(x + 1.5f, y + 2, size, s, {.03f,.05f,.06f}, a * .75f, f, align);
    if (align) x -= textW(size, s, f) * (align == 1 ? .5f : 1); float k = size / FONT_PX; uint32_t col = rgba(c, a);
    for (size_t i = 0; i < s.size();) { int g = glyphIndex(s, i); const float* q = FONT_G[g + (f == F_BOLD ? FONT_N : 0)]; float adv = glyphAdv(g, f, size);
        if (q[2] > 0) { float x0 = x + q[4]*k + (adv - q[6]*k) / 2, y0 = y + q[5]*k, x1 = x0 + q[2]*k, y1 = y0 + q[3]*k, u0 = q[0]/FONT_W, v0 = q[1]/FONT_H, u1 = (q[0]+q[2])/FONT_W, v1 = (q[1]+q[3])/FONT_H;
            UiVtx v[] = {{{x0,y0},{u0,v0},col},{{x1,y0},{u1,v0},col},{{x1,y1},{u1,v1},col},{{x0,y0},{u0,v0},col},{{x1,y1},{u1,v1},col},{{x0,y1},{u0,v1},col}}; ui.insert(ui.end(), v, v + 6); }
        x += adv; }
    return x;
}
void Renderer::clip(float x, float y, float w, float h) { cmds.back().count = int(ui.size()) - cmds.back().first; cmds.push_back({int(ui.size()), 0, {x, y, w, h}, true}); }
void Renderer::unclip() { cmds.back().count = int(ui.size()) - cmds.back().first; cmds.push_back({int(ui.size()), 0, {}, false}); }

#pragma once
#ifdef __APPLE__
#include "../metal/gl.h" // the same calls, carried out by Metal
constexpr bool METAL = true;
#else
#include <GLES3/gl3.h>
constexpr bool METAL = false;
#endif
#include "city.h"
#include "actor.h"
#include "assets.h"
#include "rooms.h"
struct Palette { V3 c[8]; float glow = 0; };       // glow lights slot 7
struct Inst { V3 p; float yaw; V3 col; float kind; };  // traffic
struct FxVtx { V3 p; uint32_t c; V2 uv; };
struct Camera { V3 eye, at, up{0,1,0}; float fov = 1.1f; M4 view, proj, vp; V3 f, r, u; };
struct TimeOfDay { const char* name; V3 sun; V3 sunCol, zenith, horizon, ambient; float fog, lights, exposure; };
extern const TimeOfDay TIMES[4];
enum Font { F_REG, F_BOLD };
// The drawing shortcuts the Apple TV HD needs, each timed there and compared by eye: edges smoothed in the final pass (x), one texture copy
// where only one shows (g), fewer taps along soft shadows (z), reflected people without weave or pores (i), lighter filtering (e), lighter corners (j).
#define LEAN "xgziej"
constexpr float GATHERED = .8f; // size of the gathered picture, as a share of the internal size
struct Renderer {
    int outW = 0, outH = 0, w = 0, h = 0; float fill = 0; float res = 1; bool gather = false; // res: share of the internal size in use, .5 to 1; gather: put several small pictures together into a larger one
    GLuint target = 0;
    Camera cam; int timeIndex = 0; float clock = 0, blur = 0, flash = 0; V3 flashCol{1,1,1}; float dim = 0, sat = 1, power = 1, closeUp = 4; // power: the city's own lights, 0 in the blackout
    bool init(int outW, int outH, float scale); void setSkip(const char* s); void flush(); void kick();
    void begin(V3 focus);                           // resets the frame's draw lists
    void body(BodyKind k, const Rig& r, const Palette& p); void prop(BodyKind k, const M4& at, const Palette& p, V3 pos);
    void inst(const Inst& i) { insts.push_back(i); }
    // World-space effects (alpha blended; additive when glow)
    void cable(V3 a, V3 b, V3 da, V3 db, float r, V3 col); V3 hazed(V3 col, V3 at) const; void ribbon(V3 a, V3 b, float wa, float wb, V3 col, float aa, float ab, bool glow = false);
    void sprite(V3 p, float r, V3 col, float a, bool glow = false, float rot = 0, float stretch = 1);
    void ringFx(V3 c, V3 n, float r, float thick, V3 col, float a, bool glow = true);
    void triFx(V3 a, V3 b, V3 c, V3 col, float al);
    void end();                                     // draws the world, then the queued interface
    // Interface, in 1920x1080 units
    void rect(float x, float y, float w, float h, V3 c, float a = 1);
    void quad2(V2 a, V2 b, V2 c, V2 d, V3 col, float al = 1); void fade(float x, float y, float w, float h, V3 c, float top, float bottom);
    void line2(V2 a, V2 b, float w, V3 c, float al = 1);
    void disc2(V2 c, float r, V3 col, float a = 1, float hole = 0);
    float text(float x, float y, float size, const std::string& s, V3 c, float a = 1, Font f = F_REG, int align = 0, bool shadow = false);
    float textW(float size, const std::string& s, Font f = F_REG);
    void clip(float x, float y, float w, float h); void unclip();
    bool project(V3 p, V2& out) const;              // false when behind the camera
    bool visible(V3 lo, V3 hi, const M4& m) const;
    int drawCalls = 0, tris = 0;
    Model held[8]; void picture(int i, const Palette& p, float cx, float cy, float size); // the gadgets, kept to draw as flat shapes in the interface
    bool timing = false; struct Lap { std::string name; double ms; int tris; }; std::vector<Lap> laps, takeLaps(); // what each pass of the last picture cost, when timing is on; it slows drawing down
    int room = -1; V3 roomLight{1,1,1};             // the inside we are in, and the lamp light on the player
    void thing(int kind, const M4& at, V3 light, float glow = 0) { things.push_back({kind, at, light, glow}); }
private:
    struct ThingDraw { int kind; M4 at; V3 light; float glow; }; std::vector<ThingDraw> things; GLuint pRoom = 0, pRoomD = 0, roomVao[PLACE_N] = {}, roomVbo[PLACE_N] = {}, thingVao = 0; int roomTime[PLACE_N]; void drawRoom(bool depth);
    struct BodyDraw { int kind; float skin[J_COUNT * 16]; Palette pal; V3 pos, sway, head; float headR = 0; };
    struct UiVtx { V2 p, uv; uint32_t c; }; struct UiCmd { int first, count; float clip[4]; bool clipped; };
public: struct Mirror { V3 n; float d; }; std::vector<Mirror> mirrors; private: GLuint pTwin = 0; void drawTwins(); /* flat shiny surfaces near him, and the people in them */
    struct Shape { int i; float size; Palette pal; std::vector<UiVtx> v; }; std::vector<Shape> shapes; /* gadget pictures already worked out */ std::vector<BodyDraw> bodies; std::vector<Inst> insts, shown; std::vector<FxVtx> fxA, fxG; std::vector<UiVtx> ui; std::vector<UiCmd> cmds;
    GLuint pGather = 0, histFbo[2] = {}, histTex[2] = {}; int histAt = 0, beat = 0; bool histOk = false; M4 wasVp; V3 wasFocus; int wasPlace = -2; // the pictures before this one
    void lap(const char* name); int lapTris = 0;
    void programs(); GLuint pAo = 0, pAoB = 0, aoFbo[2] = {}, aoTex[2] = {}, depFbo = 0, depTex = 0; bool aoOk = true, aoTried = false; GLuint rawDepth = 0; float nearDeep = 520, nearWide = 68;
    bool aniso = false; GLuint pWallFar = 0, pCityFar = 0, pCopy = 0, midFbo = 0, midTex = 0; /* distant blocks; the finished picture before it is enlarged */ GLuint oneFbo = 0, msFbo = 0, msCol = 0, msDep = 0, fbo = 0, tex = 0, bloomFbo[2] = {}, bloomTex[2] = {}, farFbo = 0, farTex = 0, nearFbo = 0, nearTex = 0;
    GLuint cityVao = 0, cityVbo = 0, cityIbo = 0, bodyVao[BODY_COUNT][3] = {}, grain = 0, surf = 0, nrm = 0, fxVao = 0, fxVbo = 0, uiVao = 0, uiVbo = 0, instVao = 0, instVbo = 0, emptyVao = 0; int bodyN[BODY_COUNT][3] = {}, carN = 0;
    GLuint pCity = 0, pCityD = 0, pBody = 0, pBodyD = 0, pCar = 0, pCarD = 0, pWater = 0, pSky = 0, pFx = 0, pUi = 0, pPost = 0, pDown = 0, pBlur = 0, noise = 0, fontTex = 0;
    V3 focus; M4 farVp, nearVp; int farTime = -1;
    void drawCity(const M4& vp, int part, int far = 0); GLuint pWall = 0; void drawBodies(GLuint p, bool depth, bool main = false); void drawCars(GLuint p, bool depth); void pickCars(const M4& vp); int carAt[4] = {}, carCount[4] = {}, carNear = 0, trucks = 0; /* kind 2, drawn last */ void common(GLuint p); void upload(GLuint vbo, const void* d, size_t n);
};
extern Renderer gfx;

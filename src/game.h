#pragma once
#include "render.h"
#include "audio.h"
#include "barks.h"
#include "story.h"
enum class Move { Ground, Air, Swing, Wall, Zip, Dodge, Attack, Hurt, Down, Line };
struct ZipLine { V3 a, b; float t = 0; V3 at(float k) const { V3 q = a + (b - a) * k; q.y -= sinf(k * PI) * len(b - a) * .018f; return q; } };   // strung by hand, with a little slack
struct Player {
    V3 pos, vel; float yaw = 0; Move move = Move::Air; Rig rig; float hp = 100, maxHp = 100, focusBar = 0;
    float stateT = 0, invuln = 0, coyote = 0, charge = 0, airT = 0, hardLand = 0, regen = 0; bool diving = false, released = true;
    V3 anchor, pivot; float rope = 0, ropeMax = 0, line = 0; int side = 1, chain = 0; bool lowArc = false;
    V3 wallN; float blockT = 0, wallT = 0; V3 zipTo, zipFrom; float zipBoost = 0; bool zipPerch = false;
    float sling = 0, turned = 0, peak = 0, chainT = 0, pullT = 0; int pulls = 2; int onLine = -1; float along = 0, lineV = 0, lineT = 0; V3 anchorTo; // launch charge, turn since the last anchor, pause before the next swing
    int combo = 0; float comboT = 0; bool struck = false; int target = -1; float yankT = 0; V3 yankTo;
    float roll = 0; bool flipping = false; V3 dodgeDir;
};
enum FoeKind { FOE_GUARD, FOE_GUNNER, FOE_SHIELD, FOE_DRONE, FOE_BRUTE, FOE_BOSS, FOE_GADFLY, FOE_WEAVER, FOE_NODE };
inline bool isBoss(FoeKind k) { return k == FOE_BOSS || k == FOE_GADFLY || k == FOE_WEAVER; }   // FOE_BOSS is Glitch's walker; FOE_NODE a Loom anchor
enum Gadget { G_BIND, G_KNOT, G_GUST, G_COUNT };
struct Puck { V3 p, v; float t; bool set; };
struct Foe { FoeKind kind; V3 pos, vel, home; float yaw = 0, hp = 1, maxHp = 1, t = 0, cool = 1, stun = 0, deadT = 0, flash = 0; int act = 0; bool dead = false, air = false, hitDone = false; Rig rig; int strafe = 1; int shield = 0, volley = 0; float tied = 0, stuck = 0; };
struct Particle { V3 p, v, col; float r, life, max, grav; bool glow; };
struct Shot { V3 p, v; float life; bool wave; float r; };
struct Car { int axis, lane; float t, speed, cur; V3 col; float kind; };
struct Walker { V3 pos; float yaw, speed, phase; int edge; Palette pal; Rig rig; };
enum ActKind { A_STORY, A_DELIVERY, A_RUN, A_POST };
struct Activity { ActKind kind; V3 at; std::string name; int best = 0; bool done = false; int data = 0; };
enum class Screen { Title, Play, Pause, Map, Settings, Controls, Scene, Bench, Credits, Look, Ask, Code, Notes, Choose };
enum Use { U_NONE, U_DOOR, U_FIND, U_LOCK };
struct Game {
    Player p; std::vector<Foe> foes; std::vector<Particle> parts; std::vector<Shot> shots; std::vector<Car> cars; std::vector<Walker> walkers; std::vector<Activity> acts;
    Pad pad, prev; float duel = 0; V3 duelAt; float time = 0, camYaw = 0, camPitch = .12f, camDist = 6, camNow = 6, camIdle = 0, fov = 1.1f, shake = 0, slow = 0, hitStop = 0; V3 camAt; bool camInit = false;
    Screen screen = Screen::Title; int menu = 0; float menuT = 0; bool wantExit = false;
    int story = 0, xp = 0, level = 1; std::vector<uint8_t> kites; std::vector<V3> kitePos; int kitesGot = 0;
    int cur = -1, stage = 0, wave = 0; float timer = 0, limit = 0; std::vector<V3> path; int pathAt = 0; V3 goal; bool hasGoal = false; std::string objective; float slowT = 0;
    std::vector<Puck> pucks; std::vector<ZipLine> zipLines; int gadget = 0; float charge[G_COUNT] = {3, 2, 2}; int hits = 0, bestHits = 0; float hitT = 0, xHold = 0; bool launching = false;
    const std::vector<Beat>* scene = nullptr; int beat = 0; float beatT = 0; bool sceneEnd = false; V3 sceneAt; Rig guest, tv; int guestWho = 0, onAir = 0; int stageAt = 0; std::vector<Beat> heard; int picks[CHOICE_N] = {}; bool chose = false; bool picked(int code) const { return code == 0 || picks[code / 10] == code % 10; }   // what the player decided, 0 while undecided
    std::vector<V3> vents; std::vector<uint8_t> cards; bool trouble = false; V3 troubleAt; float troubleT = 25; std::string troubleName; int troubles = 0;
    V3 courierPos; float courierT = 0; bool courierOn = false;
    int up[3] = {}, points = 0, track = 0; bool has(int t, int tier) const { return up[t] >= tier; } int gadgetCap(int i) const { return (i ? 2 : 3) + has(2, 2); } float healthCap() const { return 100.f + (level - 1) * 10 + (has(2, 1) ? 40 : 0); }
    float loom = 0, fallT = 0, ghostT = -1, credT = 0, slingT = 0; bool noPower = false, lost = false; int credit = 0; Rig ghost; std::vector<std::pair<V3, V3>> strands; V3 sling[2];
    std::string toast, toastSub; float toastT = 0; std::string line, who; float lineT = 0; int beatSaid = -1, tapeAt = -1; float beatLen = 0, barkT = 0, roamT = 40, crowdT = 8, bossT = 7, wonT = 0, calmT = 9; float barkWait[BK_COUNT] = {}; int barkLast[BK_COUNT] = {}; bool barking = false, wasAct = false; Rng mouth{77}; void bark(BarkKind k, float chance = 1, const V3* at = nullptr); void stepBarks(float dt, bool act); Tune score() const; void speak(const char* who, const std::string& t, int fx = 0); std::vector<std::pair<std::string,std::string>> lines;
    int inRoom = -1, doorTo = -1, use = U_NONE, useAt = -1, lookAt = 0, askPick = 0, codeAt = 0, notePick = 0, roomLit = -1, findTime = -1; float doorT = 0, senseT = 99, quietT = 0, stillT = 0, lookT = 0, lookYaw = 0, lookPitch = 0, codeBad = 0, ghostDt = 0; char codeTry[4] = {}; bool leaving = false, turnedIt = false, askBad = false, askRight = false, sureT = false, flipIt = false;
    std::vector<uint8_t> found, unlocked, solved, visited; std::vector<V3> findLight;   // finds read, locks opened, questions answered, places entered
    std::string meter; int tut = 0, tutCount = 0; float trauma = 0, warn = 0; V3 lastSafe; V3 scarf[2][9], scarfV[2][9]; V3 zipSpot; bool zipOk = false; float zipA = 0, noAnchor = 0;
    bool invertY = false, easy = false; float sens = 1; int todPick = -1; bool saveDirty = false; float saveT = 0; Rng rng{4242};
    void init(); void frame(const Pad& pad, float dt); void draw(); void reset(V3 at);
    void save(); void load(); void icon() { drawScarf(); }
#ifndef __APPLE__
public: // the playtester calls single moves directly
#else
private:
#endif
    const Stage* stageNow() const { return cur >= 0 && acts[cur].kind == A_STORY && story < int(CHAPTERS.size()) && stageAt < int(CHAPTERS[story].stages.size()) ? &CHAPTERS[story].stages[stageAt] : nullptr; }
    bool inStage(StageKind k) const { const Stage* s = stageNow(); return s && s->kind == k; } bool civvies() const { return story < CH_SUIT && screen != Screen::Title; } V2 held(int thing) const; int needLeft(int place) const; void goThrough(int to); void enterRoom(int i); void leaveRoom(bool drop); void nearThing(); void stepRoom(float dt); bool stepSearchStage(); void stepLook(float dt); void drawThings(); void drawRoomFx(); void drawDoors(); void roomHud(); void drawLook(); void bossLines(); void stepCredits(float dt); void drawCredits(); void hangTails(); void stepTails(float dt, float s); void drawLoom(); void drawCable(V3 a, V3 b, float sag, float r); static Palette lookOf(int body);
    bool hit(bool Pad::*b) const { return pad.*b && !(prev.*b); } bool let(bool Pad::*b) const { return !(pad.*b) && prev.*b; }
    V3 wish() const;
    void stepPlayer(float dt); void collide(V3& pos, V3& vel, float r, float h, V3* wall, bool* ground); void playerInput(float dt); void posePlayer(float dt);
    bool findAnchor(V3& a); void startSwing(); void endSwing(bool clean); void reAnchor(); void launch(); void pull(); bool lineReady() const; bool stringLine(); bool grabLine(); V3 openWay(V3 w, V3 h, float hs) const; void findZip(); void land(float speed);
    void attack(); void strike(Foe& f, float dmg, V3 push, bool heavy); void hurt(float dmg, V3 from); void yank(); int pickFoe(float range, float cosA);
    void stepFoes(float dt); void spawn(FoeKind k, V3 at); void squad(const char* s, V3 at); void useGadget(); void scenery(Foe& f, V3 before, V3 wall); bool wallTold = false; void impact(V3 at, float size, V3 col); void openScene(const std::vector<Beat>& b, bool end); void stepScene(float dt); void drawScene(); void enterStage(); void stepRoam(float dt); void stepCombatFx(float dt); int gadgetsOpen() const { return level >= 5 ? 3 : level >= 3 ? 2 : 1; }
    int alive() const; void killFoe(Foe& f);
    void stepActs(float dt); void startAct(int i); void finishAct(bool ok, const std::string& why = ""); void stepTutorial(float dt); void stepWorld(float dt); void camera(float dt);
    void addXp(int n); void say(const std::string& w, const std::string& t) { lines.push_back({w, t}); } void note(const std::string& a, const std::string& b = "") { toast = a; toastSub = b; toastT = 3.2f; }
    void burst(V3 at, int n, V3 col, float speed, float r, float life, bool glow, float grav = 9); void hud(); void map(float x, float y, float w, float h, V2 c, float scale, float rot, bool full); void menus(float dt); void drawMenus(); void drawWorldFx(); void drawScarf(); int nearestAct(float r);
};
extern Game game;

#pragma once
#include <functional>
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
    V3 wallN; float blockT = 0, wallT = 0, jumpT = 0; bool hopped = false, dodged = false; /* jumpT: still pushing off; hopped, dodged: the second jump and the dodge in the air are used up */ V3 zipTo, zipFrom; int zipKind = 0; V3 zipN; bool clung = false; /* L2: what he is pulled to (0 ledge, 1 flat, 2 wall), and whether he is holding on to a wall with it */ float zipBoost = 0; bool zipPerch = false;
    float sling = 0, peak = 0, chainT = 0; int onLine = -1, ride = -1; bool aboard = false; /* ride: the drone he has hold of */ float along = 0, lineV = 0, lineT = 0; int arm = 0; bool bent = false; V3 bend, hook[2]; float reach = 0, rest = 0, from = 0; // rest: until bare hands have another thread ready; from: how high he was when he left the ground; sling: launch charge; arm: the hand that holds the thread, 0 left; bend: the corner it lies against; hook: where the two threads of a zip hold; reach: how long the thread was when it stuck
    int combo = 0; float comboT = 0; bool struck = false; int target = -1; float yankT = 0; V3 yankTo;
    float useT = 0; V3 useAt; /* his arm is out with a gadget, and towards where */ float roll = 0; bool flipping = false; V3 dodgeDir; bool crouch = false; float low = 0, changeT = 0; /* low: how far down he is, 0 to 1; changeT: busy with the suit */
};
enum FoeKind { FOE_GUARD, FOE_GUNNER, FOE_SHIELD, FOE_DRONE, FOE_BRUTE, FOE_BOSS, FOE_GADFLY, FOE_WEAVER, FOE_NODE };
inline bool isBoss(FoeKind k) { return k == FOE_BOSS || k == FOE_GADFLY || k == FOE_WEAVER; }   // FOE_BOSS is Glitch's walker; FOE_NODE a Loom anchor
enum Gadget { G_BIND, G_KNOT, G_GUST, G_SNAP, G_SHOCK, G_REEL, G_LIFT, G_FLY, G_COUNT };   // in the order they unlock
struct Device { int kind = 0; V3 p, v; float t = 0, cool = 0; int who = -1; bool set = false, done = false; V3 a, b, n{0,1,0}; /* the snap line: its two pins and the surface it is on */ };   // a gadget out in the world, see devices.cpp
struct Arc { V3 a, b; float t; bool trip = false; /* the snap line whipping round someone, not a jolt */ };   // a thread drawn for a moment
const char* gadgetName(int i); const char* gadgetLine(int i); void drawThing(int gadget, V3 at, float turn, float size);
struct Puck { V3 p, v; float t; bool set; };
struct Foe { FoeKind kind; V3 pos, vel, home; float yaw = 0, hp = 1, maxHp = 1, t = 0, cool = 1, stun = 0, deadT = 0, flash = 0; int act = 0; bool dead = false, air = false, hitDone = false; Rig rig; int strafe = 1; int shield = 0, volley = 0; float tied = 0, stuck = 0; bool coming = false; float wait = 0; V3 to; /* on the way in through the door */ bool calm = false, leg = false; float alert = 0; V3 beat; /* walking a beat, nothing noticed yet */ bool duped = false; float knows = 0; /* saw plain Alex do what only Bug-Man can: seconds left */ float eye = 15; /* takes him for a passer-by; how far off it would notice him right now */ float hung = 0, rope = 0, sway = 0, swayV = 0; V3 hook, from, pin; /* strung up on his thread */ float afloat = 0, liftY = 0; /* held up by a lift pod */ };
struct Particle { V3 p, v, col; float r, life, max, grav; bool glow; };
struct Shot { V3 p, v; float life; bool wave; float r; };
struct Car { int axis, lane; float t, speed, cur; V3 col; float kind; };
struct Walker { V3 pos; float yaw, speed, phase; int edge; Palette pal; Rig rig; };
enum ActKind { A_STORY, A_DELIVERY, A_RUN, A_POST, A_CASE };
struct Activity { ActKind kind; V3 at; std::string name; int best = 0; bool done = false; int data = 0; };
enum class Screen { Title, Play, Pause, Map, Settings, Controls, Scene, Bench, Credits, Look, Ask, Code, Notes, Choose, Wardrobe, Cabinet, Switch };
enum Use { U_NONE, U_DOOR, U_FIND, U_LOCK, U_CHANGE, U_SUIT, U_JOB };
struct Spot { V3 at; const char *label, *verb; };   // somewhere to press the button
struct Job { // what is going on in a building, see indoors.cpp
    bool on = false, press = false, busy = false, looking = false, showing = false, busyWire = false; int step = 0, at = 0, said = 0, round = 0, next = 0; char pressed = 0; float t = 0, s = 0, bar = 0, work = 0, hold = 0, hint = 0, eye = 0, wrong = 0; const char* barName = nullptr;
    std::vector<Spot> spots; std::vector<std::vector<V3>> beats; std::vector<int> leg; std::vector<std::pair<V3, V3>> wires; std::string seq; V3 from, hide, last; };
struct Sight { float far, near, slow, fast; };     // how far a calm guard notices him, and how quickly beyond and within "near"
enum Finder { F_KID, F_SCRAP, F_APEX, F_COUNT };   // who can walk off with the suit: a teenager, a scrap dealer, an Apex guard
struct Hunt { // tracking down whoever took it, on foot: from where it lay past a few clues to the finder
    bool on = false; int kind = 0, u = 0, v = 0, clues = 2, step = 0; uint32_t seed = 1;                      // saved; u, v: the street corner the trail starts from
    std::vector<V3> at; V3 pos, last, to; int cu = 0, cv = 0, pu = 0, pv = 0; float yaw = 0, runT = 0, restT = 0, lookT = 0, awayT = 0; bool alarmed = false, beaten = false, going = false; Rig rig, witness; };   // worked out again after loading
struct Strand { int kind; V3 a, b; float k, sag; bool bent = false; V3 via; };   // one thread as it is drawn: from his hand towards the place it holds, k of the way there. 0 swing, 1 and 2 zip, 3 and 4 a drone, 5 a pull on somebody, 6 and 7 the slingshot
struct Extra { int who = 0; /* a cast member, or -1 and -2 for a man or a woman nobody knows */ Rig rig; Palette pal; V3 pos; std::vector<V3> way; float wait = 0; bool low = false, goes = false, held = false; };   // people with something to do: goes, out of the door and away; held, a hostage
struct Light { V3 mid, side, at, from; float phase = 0, on = 0; };   // a searchlight: where it sweeps, what it points at, the drone that holds it
struct Need { V3 pos; float left = 0, full = 1; int who = -1, state = 0; Rig rig; Palette pal; };   // somebody on a burning roof: 0 waiting, 1 out, 2 too late
struct Game {
    // the steps indoors, see indoors.cpp
    Job job; static bool isJob(StageKind k); static int placeOf(const Stage& s); int aheadPlace() const; bool hushed() const; void freshRooms(const Chapter& c, bool all); void enterJob(const Stage& s, V3 from); void beginJob(const Stage& s); bool stepJob(const Stage& s, float dt); bool stepTasks(StageKind kind, int place, bool press, float dt); void retryJob(const char* why);
    V3 dropSpot(int place) const; void openRoom(int place); void guardAt(int place, std::vector<V3> beat); bool walkRounds(); void sendFoe(const Stage& s); void openLook(int i); void tapeOf(int i); void wireAt(int i, V3& a, V3& b) const; bool stepPoint(int place); bool jobGoal(V3& at) const; static int jobSteps(StageKind k, int place);
    void stepCabinet(bool up, bool dn, bool lf, bool rt, bool back, float dt); static float toneOf(char c); void drawCabinet(); void drawJob(); void drawJobFx(); void jobHud();
    // the special mission steps, see missions.cpp
    std::vector<Light> lights; std::vector<Need> needs; std::vector<V3> road; V3 truck, setFrom, cargo, cargoV, grip[2]; float truckYaw = 0, truckV = 0, seen = 0, strain = 0, brakeT = 0, ropeT = 0, stopT = 0, hop = 0, setTotal = 0; int roadAt = 0, riding = 0, caught = 0, brakes = 0, need = 3, setTold = 0, loadWho = -1, tries = 0; bool loadOn = false; Rig loadRig;
    static bool isSet(StageKind k); void clearSet(); void enterSet(const Stage& s, V3 from); bool stepSet(const Stage& s, float dt); void retrySet(const char* why); void shakeLoad(float k); void carryPerson(float dt); float carryT = 0, putT = -1; V3 putAt, stoodAt; bool leftOn = false; int leftWho = 0; /* someone he carries on his back, and where he set them down */ float markAt() const; bool calmFoe(Foe& f, float dt); int quietOne() const; bool takeDown(); void drawSet(); void drawSetFx(); void setHud(const std::function<void(V3, V3, const std::string&)>& mark);
    Player p; std::vector<Foe> foes; std::vector<Particle> parts; std::vector<Shot> shots; std::vector<Car> cars; std::vector<Walker> walkers; std::vector<Activity> acts;
    Pad pad, prev; float duel = 0; V3 duelAt; float time = 0, camYaw = 0, camPitch = .12f, camDist = 6, camNow = 6, camIdle = 0, fov = 1.1f, shake = 0, slow = 0, hitStop = 0; V3 camAt; bool camInit = false;
    float wardT = 0, wardFar = 3, wardTurn = 0, wardZoom = 0; Screen screen = Screen::Title; int menu = 0; float menuT = 0; bool wantExit = false;
    int story = 0, xp = 0, level = 1; std::vector<uint8_t> kites; std::vector<V3> kitePos; int kitesGot = 0;
    int cur = -1, stage = 0, wave = 0; float timer = 0, limit = 0; std::vector<V3> path; int pathAt = 0; V3 goal; bool hasGoal = false; std::string objective; float slowT = 0;
    std::vector<Puck> pucks; std::vector<ZipLine> zipLines; int gadget = 0, fresh = 0; /* gadgets unlocked and not yet announced */ float charge[G_COUNT] = {3, 2, 2, 2, 2, 2, 2, 1}; std::vector<Device> devices; std::vector<Arc> arcs; int gadgetTarget(float range) const; V3 lookSpot(float range, V3* normal = nullptr) const; bool sneakStep() const; bool unaware() const; void hushed(Foe& f); void layLine(Device& k, V3 n); bool turnsToAim() const { return p.move != Move::Swing && p.move != Move::Wall && p.move != Move::Zip && p.move != Move::Line && !loadOn; } void useDevice(); void shock(int first); void zap(Foe& f, float dmg, float stun); void stepDevices(float dt); void clearDevices(); void drawDevices(); int hits = 0, bestHits = 0; float hitT = 0, xHold = 0; bool launching = false;
    const std::vector<Beat>* scene = nullptr; int beat = 0; float beatT = 0; bool sceneEnd = false; V3 sceneAt; Rig guest, tv; int guestWho = 0, onAir = 0; int stageAt = 0; std::vector<Beat> heard; int picks[CHOICE_N] = {}; bool chose = false; bool picked(int code) const { return code == 0 || picks[code / 10] == code % 10; }   // what the player decided, 0 while undecided
    int strung = 0; bool hookFor(const Foe& f, V3& at, V3& pin, float& rope) const; bool stringUp(int i); int dazed(float r) const; void stepHung(Foe& f, float dt);
    std::vector<V3> vents; std::vector<uint8_t> cards; bool trouble = false; V3 troubleAt; float troubleT = 25; std::string troubleName; int troubles = 0;
    V3 courierPos; float courierT = 0; bool courierOn = false;
    int up[3] = {}, points = 0, track = 0; bool has(int t, int tier) const { return up[t] >= tier; } int gadgetCap(int i) const { return (i == G_BIND ? 3 : i == G_FLY ? 1 : 2) + has(2, 2); } float healthCap() const { return 100.f + (level - 1) * 10 + (has(2, 1) ? 40 : 0); }
    int lastAct = -1; bool againT = false; bool canRestart() const { return cur >= 0 || lastAct >= 0; } void restartAct();   // the job being done, or the one that just failed
    std::vector<Extra> extras; bool dressed = false; int walkIn = -1; float heldT = 0, walkT = 0; void stepExtras(float dt); void addExtra(int who, V3 at, float yaw); void fillRoom(); void takeHostages(); int heldNow() const; bool formal() const; const Stage* memorial() const;
    int strandsNow(Strand* out) const; float arriveT = -1, arriveEnd = 0; Rig kid; V3 palAt, palHide; bool palOn = false, hurry = false; /* arrive: guards coming in; kid: Junie; hurry: tests may click through scenes */ bool palHere() const; void stepPal(float dt); void stepArrive(float dt); void arrive();
    float loom = 0, fallT = 0, ghostT = -1, credT = 0, slingT = 0; bool noPower = false, lost = false; int credit = 0; Rig ghost; std::vector<std::pair<V3, V3>> strands; V3 sling[2];
    std::string toast, toastSub; float toastT = 0; std::string line, who; float lineT = 0; int beatSaid = -1, tapeAt = -1; float beatLen = 0, barkT = 0, roamT = 40, crowdT = 8, bossT = 7, wonT = 0, calmT = 9; float barkWait[BK_COUNT] = {}; int barkLast[BK_COUNT] = {}; bool barking = false, wasAct = false; Rng mouth{77}; void bark(BarkKind k, float chance = 1, const V3* at = nullptr); void stepBarks(float dt, bool act); Tune score() const; void speak(const char* who, const std::string& t, int fx = 0); std::vector<std::pair<std::string,std::string>> lines;
    int inRoom = -1, doorTo = -1, use = U_NONE, useAt = -1, lookAt = 0, askPick = 0, codeAt = 0, notePick = 0, roomLit = -1, findTime = -1; float doorT = 0, senseT = 99, quietT = 0, stillT = 0, lookT = 0, lookYaw = 0, lookPitch = 0, codeBad = 0, ghostDt = 0; char codeTry[4] = {}; bool leaving = false, turnedIt = false, askBad = false, askRight = false, sureT = false, flipIt = false;
    std::vector<uint8_t> found, unlocked, solved, visited; std::vector<V3> findLight;   // finds read, locks opened, questions answered, places entered
    std::string meter; int tut = 0, tutCount = 0; float trauma = 0, warn = 0; V3 lastSafe; V3 scarf[2][9], scarfV[2][9]; V3 zipSpot; bool zipOk = false; float zipA = 0, noAnchor = 0;
    int wear[7] = {}; /* see wardrobe.h */ bool invertY = false, easy = false, sharper = false; /* 30 pictures a second, each larger */ float sens = 1; int todPick = -1; bool saveDirty = false; float saveT = 0; Rng rng{4242};
    // the suit left lying somewhere, see suit.cpp
    bool suitOff = false, rolled = false, fetching = false, r3Used = false, freshLoad = false; int suitRoom = -1, fetchIn = -1, rolls = 0, forceLuck = -1; /* tests: 0 never, 1 always */ V3 suitAt; float suitYaw = 0, r3T = 0, spareT = 0, awayT = 0, takeT = 0; Hunt hunt; Rng luck{1};
    bool gone() const { return hunt.on && !(hunt.kind == F_APEX && hunt.step > hunt.clues); } bool pileHere() const { return suitOff && !gone() && suitRoom == inRoom; } bool unnoticed() const; static bool needsSuit(const Stage& s); Sight sightOn(const Foe& f) const; void stepDuped(Foe& f, float dt);
    const char* cantStrip() const; void suitButton(); void suitBack(); void toggleCrouch(); void swapSuit(); void dropSuit(V3 at, int room); void stepSuit(float dt); bool seesPile() const; void rollSuit(); bool huntOk() const; void stealSuit(int kind = -1); void stepHunt(float dt); void stepFinder(float dt); void loseTrail(); void caughtFinder(); std::string huntLine() const; V3 suitMark() const; void wakeBySuit(); void crouchPose(float dt, float speed); void drawSuit(); void drawSuitFx(); void suitHud(const std::function<void(V3, V3, const std::string&)>& mark);
    V3 fetchAt, fetchGoal; uint32_t heldOver = 0; bool noHide = false, showing = false; void stepShown(float dt); /* fetchAt: where the waiting step begins; heldOver: buttons still down since the change; noHide: tests only, crouching hides nothing */ V3 roomFor(V3 at, int room) const; int hangOffer() const;
    struct Tag { V2 at; bool over; }; std::vector<Tag> tags; Tag tagAt(V3 w); // where a marker goes on the screen this frame, clear of those before it
    // which gadget he wears and the row for picking one, see gadgets.cpp
    float padHeld = 0, swT = 0, swPos = 0; int swSel = 0, padDir = 0; bool gadgetsUsable() const; bool gadgetShown() const; void holdSwitch(float dt); void stepSwitch(bool left, bool right, bool ok, bool back, float dt); void drawSwitch(); void drawGadget(); void gadgetPlate(float x, float bottom);
    void init(); void frame(const Pad& pad, float dt); void draw(); void reset(V3 at);
    void save(); std::string record() const; void load(const std::string& s); void icon() { drawScarf(); }
#ifndef __APPLE__
public: // the playtester calls single moves directly
#else
private:
#endif
    const Stage* stageNow() const { return cur >= 0 && (acts[cur].kind == A_CASE || (acts[cur].kind == A_STORY && story < int(CHAPTERS.size()))) && stageAt < int(book(cur).stages.size()) ? &book(cur).stages[stageAt] : nullptr; }
    const Chapter& book(int i) const { return acts[size_t(i)].kind == A_CASE ? CASES[size_t(acts[size_t(i)].data)].c : CHAPTERS[size_t(std::min(story, int(CHAPTERS.size()) - 1))]; } bool ready(const Activity& a) const { return a.kind != A_CASE || story >= CASES[size_t(a.data)].after; } int strungWas = 0;
    bool inStage(StageKind k) const { const Stage* s = stageNow(); return s && s->kind == k; } bool civvies() const { if (screen == Screen::Wardrobe) return menu ? menu >= 4 : wear[0] == 2 || (wear[0] == 0 && story < CH_SUIT); if (screen == Screen::Title) return false; return suitOff || story < CH_SUIT || wear[0] == 2 || formal() || (inStage(ST_TRAY) && job.on); } void drawWearer(); void stepWardrobe(float dt); V2 held(int thing) const; int needLeft(int place) const; void goThrough(int to); void enterRoom(int i); void leaveRoom(bool drop); void nearThing(); void stepRoom(float dt); bool stepSearchStage(); void stepLook(float dt); void drawThings(); void drawRoomFx(); void drawDoors(); void roomHud(); void drawLook(); void bossLines(); void stepCredits(float dt); void drawCredits(); void hangTails(); void stepTails(float dt, float s); void drawLoom(); void drawCable(V3 a, V3 b, float sag, float r); static Palette lookOf(int body);
    bool hit(bool Pad::*b) const { return pad.*b && !(prev.*b); } bool let(bool Pad::*b) const { return !(pad.*b) && prev.*b; }
    V3 wish() const;
    void stepPlayer(float dt); void collide(V3& pos, V3& vel, float r, float h, V3* wall, bool* ground); void playerInput(float dt); void posePlayer(float dt);
    void findPull(); bool pullOk = false; V3 pullSpot, pullTo, pullN; int pullKind = 0; float pullT = 0; /* where L2 would take him */ bool findAnchor(V3& a); float reachNow() const; bool aimAt(V3& at, bool any) const; bool inAim(V3 at, float size) const; void stepAim(); bool lineClear() const; bool aimOn = false, aimOk = false, lineFits = false; V3 aimSpot; /* what the middle of the picture shows, and whether a thread would hold there */ void startSwing(); void dryFire(); bool dry = false; void endSwing(bool clean); void holdThread(); bool farWall(V3& at) const; void launch(); bool brace(); bool lineReady() const; bool stringLine(); bool grabLine(); V3 openWay(V3 w, V3 h, float hs) const; void findZip(); void land(float speed);
    void attack(); void strike(Foe& f, float dmg, V3 push, bool heavy); void hurt(float dmg, V3 from); void yank(); int pickFoe(float range, float cosA);
    void stepFoes(float dt); void spawn(FoeKind k, V3 at); void squad(const char* s, V3 at); void useGadget(); void scenery(Foe& f, V3 before, V3 wall); bool wallTold = false; void impact(V3 at, float size, V3 col); void openScene(const std::vector<Beat>& b, bool end); void stepScene(float dt); void drawScene(); void enterStage(); void stepRoam(float dt); void stepCombatFx(float dt); int gadgetsOpen() const { return level >= 10 ? 8 : level >= 6 ? level - 2 : level >= 5 ? 3 : level >= 3 ? 2 : 1; }
    int alive() const; int pickDrone() const; bool grabDrone(); void rideDrone(float dt); void letGo(bool jump, bool slam); void killFoe(Foe& f);
    void stepActs(float dt); void startAct(int i); void finishAct(bool ok, const std::string& why = ""); void stepTutorial(float dt); void stepWorld(float dt); void camera(float dt);
    void addXp(int n); void say(const std::string& w, const std::string& t) { lines.push_back({w, t}); } void note(const std::string& a, const std::string& b = "") { toast = a; toastSub = b; toastT = 3.2f; }
    void burst(V3 at, int n, V3 col, float speed, float r, float life, bool glow, float grav = 9); void hud(); void map(float x, float y, float w, float h, V2 c, float scale, float rot, bool full); void menus(float dt); void drawMenus(); void drawWorldFx(); void drawScarf(); int nearestAct(float r);
};
V3 roofNear(V3 c, float dist, float ang, float y);
extern Game game;
V3 corner(int u, int v); bool way(int u, int v, int k, int& a, int& b); void nearestCorner(V3 c, int& u, int& v);   // the street corners as a grid, see suit.cpp

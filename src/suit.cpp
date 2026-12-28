// Going unnoticed: crouching, leaving the suit somewhere and walking on as Alex, the spare that a drone brings,
// and now and then somebody who finds the suit first and has to be tracked down on foot.
#include "game.h"
#include "wardrobe.h"
#include <chrono>
static const V3 INK{.06f,.06f,.07f}, PAPER{.95f,.93f,.88f}, AMBER{.95f,.68f,.26f}, RUST{.86f,.30f,.16f}, CYAN{.45f,.90f,.95f}, SILK{.93f,.91f,.85f}, SLATE{.55f,.58f,.57f};
static constexpr float CHANGE = .75f, SPARE = 20, SPARE_LONG = 45, AWAY = 40, UNATTENDED = 20;   // seconds to change, for the spare, for it while somebody has the suit; metres away and seconds alone before the one roll

// ---- Crouching. The legs are worked out from where the feet are, so the soles stay on the ground at every point of a step.
static Pose lowPose(float ph, float walk, float breath, float speed) {
    Pose p; const float L = .41f, S = .58f * (.75f + .25f * speed), sink = mixf(-.41f, -.35f, walk); p.hip = {0, sink + .012f * walk * cosf(2 * ph) + breath * .004f, mixf(-.05f, -.09f, walk)};
    for (int q = 1; q >= -1; q -= 2) {
        float f = ph / (2 * PI) + (q > 0 ? 0 : .5f); f -= floorf(f); float z, up = 0, tip; const float ST = .58f; if (f < ST) { z = S * (.5f - f / ST); tip = .50f * smooth(ST * .62f, ST, f); } else { float u = (f - ST) / (1 - ST); z = S * (-.5f + u * u * (3 - 2 * u)); up = .09f * sinf(u * PI); tip = mixf(.50f, 0, smooth(0, .8f, u)); }
        z = mixf(q > 0 ? .17f : -.19f, z, walk); up *= walk; tip = mixf(q > 0 ? 0.f : .55f, tip, walk); z += .13f - .13f * cosf(tip) + .09f * sinf(tip); // the heel comes up round the toes
        const float ankle = up + .09f * cosf(tip) + .13f * sinf(tip), v = .91f + p.hip.y - ankle, f2 = z - p.hip.z, d = std::min(hypotf(v, f2), 2 * L * .985f), kn = 2 * acosf(d / (2 * L)), th = atan2f(f2, v) + kn / 2;
        const int j = q > 0 ? J_THIGH_L : J_THIGH_R; p.r[j] = {-th, 0, .13f * q}; p.r[j + 1] = {kn, 0, 0}; p.r[j + 2] = {tip + th - kn, 0, 0};
        const float sw = -cosf(f * 2 * PI) * walk; const int a = q > 0 ? J_UARM_L : J_UARM_R; p.r[a] = {-(.50f + sw * .22f), 0, .20f * q}; p.r[a + 1] = {-(1.05f + sw * .12f), 0, 0}; }
    p.r[J_SPINE].x = .42f + breath * .01f; p.r[J_CHEST] = {.16f, .06f * walk * cosf(ph), 0}; p.r[J_HEAD].x = -.50f; return p;
}
void Game::crouchPose(float dt, float speed) {
    Rig& r = p.rig; r.set(Anim::Crouch); const float walk = sat(speed / .9f); const float old = r.phase; r.phase += dt * 2 * PI * speed / (.75f + .25f * speed); if (walk > .3f && int(old / PI) != int(r.phase / PI)) sfx(S_STEP, .07f, .7f);
    r.pose = mixPose(r.pose, lowPose(r.phase, walk, sinf(time * 1.4f), std::max(speed, 1.f)), damp(p.low < .95f ? 13 : 24, dt));
}
void Game::toggleCrouch() {
    if (p.crouch) { p.crouch = false; return; } if (p.move != Move::Ground || riding || noPower || p.changeT > 0 || doorT > 0 || arriveT >= 0 || p.sling > 0) return; p.crouch = true; p.zipPerch = false; p.charge = 0; p.rig.phase = 0; sfx(S_STEP, .2f, .6f);
}

// ---- What a calm guard makes of him. The number for "far" is also how far the light on the ground reaches.
Sight Game::sightOn(const Foe& f) const {
    const bool low = p.crouch && !noHide; if (!suitOff || f.knows > 0) return low ? Sight{9, 3.5f, .42f, 1.1f} : Sight{15, 6, .95f, 2.0f};
    const V3 to = p.pos - f.pos, v = flat(p.vel); const float d = len(flat(to)); if (len(v) > 5 && d < 15 && dot(norm(v), norm(flat(-to))) > .5f) return len(v) > 11 ? Sight{15, 6, 1.6f, 3.2f} : Sight{15, 6, .95f, 2.0f};   // running straight at them
    const bool banned = inStage(ST_SNEAK) ? len(flat(p.pos - goal)) < 16 : hunt.on && len(flat(p.pos - suitAt)) < 7;
    if (banned) return low ? Sight{9, 3.5f, .48f, 1.1f} : Sight{12, 4, .40f, 1.1f}; return low ? Sight{6, 2.5f, .36f, .9f} : Sight{2.5f, 2.5f, .5f, .5f};  // creeping about in ordinary clothes looks odd
}
bool Game::unnoticed() const { if (!suitOff) return false; for (const Foe& f : foes) if (!f.dead && !f.calm && !f.duped) return false; return true; }
void Game::stepShown(float dt) { // clothes only help as long as nobody watches him do what no student can: threads, walls, great leaps, a punch that throws a man
    if (p.move == Move::Ground || p.move == Move::Wall || p.move == Move::Swing) p.from = p.pos.y; showing = suitOff && inRoom < 0 && (p.move == Move::Swing || p.move == Move::Wall || (p.move == Move::Air && p.vel.y > 2 && p.pos.y - p.from > 2.2f)); showing = showing || (suitOff && p.move == Move::Attack && p.struck && p.target >= 0 && p.yankT <= 0 && hitT > 2.6f);
    bool told = false; for (Foe& f : foes) { if (f.dead) continue; if (f.knows > 0) { f.knows -= dt; if (f.knows <= 0 && suitOff && cur < 0 && !f.calm && !f.duped && f.hp >= f.maxHp) { if (len(f.pos - p.pos) > 25) { f.duped = true; f.act = 0; f.alert = 0; } else f.knows = 1; } }
        if (!showing || (!f.calm && !f.duped)) continue; const V3 to = p.pos - f.pos; const float d = len(to); if (d > 45 || (d > 5 && dot(norm(flat(to)), yawDir(f.yaw)) < .25f) || !city.sees(f.pos + V3{0,1.55f,0}, p.pos + V3{0,1.1f,0})) continue; told = told || f.knows <= 0; f.knows = 20; f.duped = false; }
    if (told) { note("They saw that", "To them you're Bug-Man now, suit or not"); sfx(S_WARN, .8f, .8f); }
}
void Game::stepDuped(Foe& f, float dt) { // Sentries out on the street, not guarding anything: a passer-by, unless he runs at them, crowds them or hits one
    const V3 to = p.pos - f.pos, v = flat(p.vel); const float d = len(flat(to)); const bool ran = d < 9 && len(v) > 5 && dot(norm(v), norm(flat(-to))) > .6f, close = d < 2.5f && fabsf(to.y) < 2 && dot(norm(flat(to)), yawDir(f.yaw)) > .2f;
    f.alert = clampf(f.alert + dt * (ran ? 1.2f : close ? .5f : -.4f), 0, 1); if (f.hp < f.maxHp || f.stun > 0 || f.tied > 0 || f.alert >= 1) { for (Foe& o : foes) { o.duped = false; o.alert = 0; } sfx(S_WARN, .8f, .8f); }
}

// ---- Off and on again
const char* Game::cantStrip() const {
    if (story < CH_SUIT) return "There is no suit yet"; if (formal() || inStage(ST_CHANGE)) return "Not with the black jacket over it"; if (riding || loadOn) return "Your hands are full"; if (doorT > 0 || arriveT >= 0 || ghostT >= 0 || walkIn >= 0 || noPower) return "Not right now";
    if (p.move != Move::Ground || len(flat(p.vel)) > 1.5f || p.sling > 0) return "Stand still first"; if (seen > .02f) return "Not in the light"; const V3 eye = p.pos + V3{0,1.1f,0}; for (const Light& l : lights) { if (l.on > 0) return "Not in the light"; }
    for (const Foe& f : foes) if (!f.dead) { const float d = len(f.pos - p.pos); if (!f.calm && !f.duped && (inRoom >= 0 || d < 45)) return "Not in the middle of a fight"; if (f.alert > .05f || (d < 18 && dot(norm(flat(p.pos - f.pos)), yawDir(f.yaw)) > .3f && city.sees(f.pos + V3{0,1.55f,0}, eye))) return "They would see it"; }
    auto near = [&](V3 at, V3 fwd, float r) { return len(at - p.pos) < r && dot(norm(flat(p.pos - at)), fwd) > .6f && city.sees(at + V3{0,1.5f,0}, eye); }; if (inRoom < 0) for (const Walker& w : walkers) if (near(w.pos, yawDir(w.yaw), 3.5f)) return "Somebody is watching";
    for (const Extra& e : extras) if (inRoom >= 0 || len(e.pos - p.pos) < 9) return "Somebody is watching"; if (palOn && palHere() && len(palAt - p.pos) < 12) return "Somebody is watching"; return nullptr;
}
void Game::suitButton() { // hold R3, or the row in the pause menu
    if (p.changeT > 0) return; auto no = [&](const char* a, const char* b = "") { note(a, b); sfx(S_UI, .5f, .6f); };
    if (!suitOff) { if (const char* why = cantStrip()) { no(why); return; } p.changeT = CHANGE; p.vel = {}; sfx(S_UI, .6f, .7f); return; }
    if (spareT > 0) { no("The spare is on its way"); return; } if (pileHere() && len(suitAt - p.pos) < 12) { no("It's right there", pad.remote ? "Press Play beside it" : "Press Y beside it"); return; } if (formal()) { no("Not right now"); return; }
    spareT = hunt.on ? SPARE_LONG : SPARE; note("The spare suit is on its way", hunt.on ? "By drone, in 45 seconds. Or find whoever has the other one" : "By drone, in 20 seconds"); sfx(S_PICK, .7f);
}
void Game::dropSuit(V3 at, int room) {
    suitOff = true; suitAt = {at.x, city.floorAt(at + V3{0,.5f,0}), at.z}; suitAt = roomFor(suitAt, room); suitRoom = room; suitYaw = wrapPi(p.yaw); rolled = false; awayT = takeT = spareT = 0; hunt = Hunt(); for (Foe& f : foes) if (!f.dead && !f.calm) { f.duped = true; f.act = 0; f.alert = 0; } p.flipping = p.diving = false; p.charge = p.sling = 0; zipOk = false; saveDirty = true;
}
void Game::suitBack() { // he has a suit on again, whichever one
    if (!suitOff) return; suitOff = false; rolled = false; awayT = takeT = spareT = 0; hunt = Hunt(); suitRoom = -1; for (Foe& f : foes) f.duped = false; hangTails(); saveDirty = true;
}
V3 Game::roomFor(V3 at, int room) const { // the spot itself, or as little to the side as it takes to leave a door, a lock or something to look at usable
    std::vector<std::pair<V3, float>> keep; if (room < 0) for (int i = 0; i < PLACE_N; i++) { if (len(city.doors[size_t(i)].at - at) < 5) keep.push_back({city.doors[size_t(i)].at, 1.f}); } else { const Room& k = rooms.r[room]; keep.push_back({k.door, 1.f}); if (PLACES[room].lock.name) keep.push_back({k.o + PLACES[room].lock.at, .8f}); for (const Find& f : FINDS) if (f.place == room) keep.push_back({f.at, .6f}); }
    for (float r = 0; r < 2.2f; r += .1f) for (int k = 0; k < (r > 0 ? 16 : 1); k++) { V3 q = at + yawDir(k * PI / 8) * r; bool ok = true; for (auto& o : keep) ok = ok && len(flat(q - o.first)) >= o.second; if (!ok) continue; if (r <= 0) return at; if (fabsf(city.floorAt(q + V3{0,.5f,0}) - at.y) > .06f || !city.sees(at + V3{0,.6f,0}, q + V3{0,.6f,0})) continue; city.near(q + V3{-.22f,.1f,-.22f}, q + V3{.22f,.5f,.22f}, [&](const Box&, int) { ok = false; }); if (ok) return q; } return at;
}
static bool beside(V3 at, float yaw, float away, V3& out) { // a clear bit of the same floor next to a spot, the way he faces if possible
    for (int k = 0; k < 8; k++) { const V3 q = at + yawDir(yaw + (k & 1 ? -1 : 1) * ((k + 1) / 2) * PI / 4) * away; if (fabsf(city.floorAt(q + V3{0,.5f,0}) - at.y) > .15f || !city.sees(at + V3{0,1,0}, q + V3{0,1,0})) continue; bool ok = true; city.near(q + V3{-.4f,.25f,-.4f}, q + V3{.4f,1.7f,.4f}, [&](const Box&, int) { ok = false; }); if (ok) { out = q; return true; } }
    return false;
}
void Game::swapSuit() { // one dark blink, straight from one to the other
    gfx.flash = 1; gfx.flashCol = {.02f,.02f,.03f}; sfx(S_LATCH, .6f, .8f); if (suitOff) { suitBack(); return; } dropSuit(p.pos, inRoom); V3 back; if (len(suitAt - p.pos) < .7f && beside(suitAt, p.yaw + PI, .85f, back)) p.pos = back; /* he steps back from it */ note("The suit stays here", "Your own threads are short and slow, and no gadgets");
}
bool Game::needsSuit(const Stage& s) { const StageKind k = s.kind; return !(k == ST_STREET || k == ST_CHANGE || k == ST_ENTER || k == ST_ROOM || k == ST_SCENE || k == ST_CHOICE || k == ST_SNEAK || (isJob(k) && k != ST_GUARD && k != ST_DROP)); }
bool Game::seesPile() const { if (suitRoom != inRoom) return false; const V3 q = suitAt + V3{0,.35f,0}; return len(q - p.pos) < 160 && (city.sees(p.pos + V3{0,1.5f,0}, q) || city.sees(gfx.cam.eye, q)); }
V3 Game::suitMark() const {
    if (gone()) { if (hunt.at.empty()) return suitRoom >= 0 ? city.doors[size_t(suitRoom)].at : suitAt; return hunt.step <= hunt.clues ? hunt.at[size_t(hunt.step)] : len(hunt.pos - p.pos) < 40 || city.sees(p.pos + V3{0,1.5f,0}, hunt.pos + V3{0,1.5f,0}) ? hunt.pos : hunt.last; } return suitRoom >= 0 && suitRoom != inRoom ? city.doors[size_t(suitRoom)].at : suitAt;
}

// ---- Left alone too long
void Game::rollSuit() { // once for each time he takes it off, and the answer is saved
    if (rolled) return; if (luck.s == 1) { uint64_t t = uint64_t(std::chrono::system_clock::now().time_since_epoch().count()) * 0x9E3779B97F4A7C15ull; luck.s = uint32_t(t >> 32) | 2u; } rolled = true; rolls++; const bool hit_ = forceLuck >= 0 ? forceLuck > 0 : luck.i(1000) < 100; takeT = hit_ ? 10 + luck.f() * 35 : 0; saveDirty = true;
}
bool Game::huntOk() const { // moments in which somebody may walk off with it: never in a fight, a race, a place he is busy in, or the memorial
    if (trouble || doorT > 0 || arriveT >= 0 || screen != Screen::Play || (alive() > 0 && !unnoticed())) return false; if (cur < 0) return true; if (inRoom >= 0 || leaving) return false; return fetching || (!memorial() && (inStage(ST_STREET) || inStage(ST_ENTER) || inStage(ST_ROOM)));
}
// Street corners, as a grid: from one to the next is either along a block or across a road, on the same line the walkers keep to.
V3 corner(int u, int v) { auto at = [](int k) { return float(k >> 1) * PITCH + (k & 1 ? PITCH - STREET / 2 - 2.8f : STREET / 2 + 2.8f); }; V3 q{at(u), 0, at(v)}; q.y = city.floorAt(q + V3{0,1.2f,0}); return q; }
static bool clearSpot(V3 q) { float y = city.floorAt(q + V3{0,1,0}); if (y < -.1f || y > .45f) return false; bool ok = true; city.near(V3{q.x - .4f, y + .5f, q.z - .4f}, V3{q.x + .4f, y + 1.7f, q.z + .4f}, [&](const Box&, int) { ok = false; }); return ok; }
bool way(int u, int v, int k, int& a, int& b) { // k: which of the four ways
    a = u + (k == 0) - (k == 1); b = v + (k == 2) - (k == 3); if (a < -10 || a > 9 || b < -10 || b > 9) return false; V3 p = corner(u, v), q = corner(a, b); const int n = int(len(q - p) / 1.2f) + 1; for (int i = 0; i <= n; i++) if (!clearSpot(mix3(p, q, i / float(n)))) return false; return true;
}
void nearestCorner(V3 c, int& u, int& v) { float best = 1e9f; int x, y; for (int a = -10; a <= 9; a++) for (int b = -10; b <= 9; b++) { float d = len(flat(corner(a, b) - c)); if (d >= best) continue; bool ok = false; for (int k = 0; k < 4 && !ok; k++) ok = way(a, b, k, x, y); if (ok) { best = d; u = a; v = b; } } }
static void layTrail(Hunt& h) { // the same every time from the same start and seed; two corners between one clue and the next
    Rng g{h.seed * 7919u + 13}; int u = h.u, v = h.v, pu = u, pv = v; h.at = {corner(u, v)}; std::vector<std::pair<int, int>> been{{u, v}};
    for (int leg = 0; leg <= h.clues; leg++) { for (int m = 0; m < 2; m++) { int ba = u, bb = v; float best = -1e9f; for (int k = 0; k < 4; k++) { int a, b; const float r = g.f(); if (!way(u, v, k, a, b)) continue; float s = r - (a == pu && b == pv ? 4 : 0); for (auto& o : been) s -= o.first == a && o.second == b ? 2 : 0; if (s > best) { best = s; ba = a; bb = b; } } pu = u; pv = v; u = ba; v = bb; been.push_back({u, v}); } h.at.push_back(corner(u, v)); }
    h.pos = h.last = h.at.back(); h.cu = u; h.cv = v; h.pu = pu; h.pv = pv; h.going = false; h.yaw = yawOf(flat(h.at[h.at.size() - 2] - h.pos)) + 2.4f;
}
void Game::stealSuit(int kind) {
    if (!suitOff) return; const V3 from = suitRoom >= 0 ? city.doors[size_t(suitRoom)].at : suitAt; hunt = Hunt(); hunt.on = true; hunt.kind = kind >= 0 ? kind : luck.i(F_COUNT); hunt.seed = luck.next() & 0xffff; nearestCorner(from, hunt.u, hunt.v); layTrail(hunt); rolled = true; takeT = 0; saveDirty = true;
    note("Somebody took your suit", "Look around where you left it"); toastT = 5; sfx(S_WARN, .8f, .7f);
}
std::string Game::huntLine() const {
    if (!hunt.on) return "Get your suit"; if (hunt.step == 0) return hunt.clues ? "Somebody took your suit. Look where you left it" : "Pick up the trail where you last saw them"; if (hunt.step <= hunt.clues) return "Follow the trail: " + std::to_string(hunt.step) + " of " + std::to_string(hunt.clues);
    return hunt.kind == F_KID ? "Catch the kid with your helmet" : hunt.kind == F_SCRAP ? "Catch up with the scrap dealer" : "Take the suit back from the guard";
}
void Game::stepHunt(float dt) {
    Hunt& h = hunt; if (h.at.empty()) layTrail(h); if (inRoom >= 0 || (cur >= 0 && !fetching)) return; // a mission comes first; whoever has it is in no hurry
    if (h.step <= h.clues) { const V3 q = h.at[size_t(h.step)]; const bool person = h.clues && h.step == 1 + int(h.seed & 1);
        if (person && len(q - p.pos) < 60) { Rig& r = h.witness; const bool him = len(flat(p.pos - q)) < 9; V3 f = him ? norm(flat(p.pos - q)) : norm(flat(h.at[size_t(h.step) + 1] - q)); r.pos = q; r.up = {0,1,0}; r.fwd = norm(mix3(r.fwd, f, damp(5, dt)), f); r.set(Anim::Idle); r.phase += dt * 4; r.update(dt, 0); }
        if (len(flat(p.pos - q)) > 2.6f || fabsf(p.pos.y - q.y) > 2.5f) return; h.step++; saveDirty = true; sfx(S_RING, .7f); const bool end = h.step > h.clues;
        if (person) note(h.kind == F_KID ? "\"Kid in a bug helmet? He's taking pictures of himself\"" : h.kind == F_SCRAP ? "\"The scrap man had it under his arm. He never hurries\"" : "\"An Apex guard has it. He called it evidence\"", "The trail goes on that way"); else if (h.step == 1) note(h.clues ? "Loose silk" : "Silk on the kerb", "It leads away from here"); else note("One of your gloves", "Dropped on the way. The trail goes on"); toastT = 5;
        if (end) { h.pos = h.last = h.at.back(); if (h.kind == F_APEX) { suitAt = h.pos; suitRoom = -1; suitYaw = 0; } } return; }
    if (h.kind != F_APEX) { stepFinder(dt); return; }
    // the guard: his evidence lies beside him. Sneak up to it, or fight him for it
    const float d = len(p.pos - suitAt); if (p.move == Move::Down) { if (p.stateT > 2.3f) { foes.clear(); lastSafe = h.at[h.at.size() - 2]; } return; } if (d > 140) { if (!h.beaten) foes.clear(); return; } if (h.beaten || d > 95) return;
    if (foes.empty()) { spawn(FOE_GUARD, suitAt + V3{1.6f,0,1.0f}); Foe& f = foes.back(); f.duped = false; f.calm = true; f.beat = f.pos; for (int k = 0; k < 8; k++) { V3 e = f.pos + yawDir(k * PI / 4) * 6.5f; if (clearSpot(e) && city.sees(f.pos + V3{0,1,0}, e + V3{0,1,0})) { f.beat = e; break; } } f.yaw = yawOf(flat(f.beat - f.pos)); } else if (alive() == 0) h.beaten = true;
}
void Game::stepFinder(float dt) { // the kid runs and gets out of breath, the dealer trudges on and looks round now and then; neither is faster than Alex
    Hunt& h = hunt; Rig& r = h.rig; const V3 to = p.pos - h.pos; const float d = len(flat(to)); const bool sees = city.sees(h.pos + V3{0,1.5f,0}, p.pos + V3{0, p.crouch ? .75f : 1.3f, 0}), kid = h.kind == F_KID; if (sees || d < 25) h.last = h.pos;
    auto go = [&](float v) { if (!h.going) { float best = -1e9f; int bu = h.cu, bv = h.cv; for (int k = 0; k < 4; k++) { int a, b; if (!way(h.cu, h.cv, k, a, b)) continue; V3 q = corner(a, b), w = norm(flat(q - h.pos)); float s = kid ? len(flat(q - p.pos)) - (d < 30 && dot(w, norm(flat(to))) > .7f ? 60 : 0) : luck.f(); if (a == h.pu && b == h.pv) s -= kid ? 12 : 5; if (s > best) { best = s; bu = a; bv = b; } } if (best < -1e8f) return 0.f; h.pu = h.cu; h.pv = h.cv; h.cu = bu; h.cv = bv; h.to = corner(bu, bv); h.going = true; }
        V3 w = flat(h.to - h.pos); float l = len(w); if (l < v * dt + .05f) { h.pos = h.to; h.going = false; return v; } h.pos += w * (v * dt / l); h.pos.y = city.floorAt(h.pos + V3{0,.8f,0}); h.yaw = wrapPi(h.yaw + wrapPi(yawOf(w) - h.yaw) * damp(9, dt)); return v; };
    float v = 0; Anim a = Anim::Idle; const float ahead = dot(norm(flat(to)), yawDir(h.yaw));
    if (kid) { if (h.restT > 0) { h.restT -= dt; a = Anim::Brace; } else if (h.runT > 0) { h.runT -= dt; v = go(7.0f); a = Anim::Run; if (h.runT <= 0) h.restT = 3.2f; } else { if (sees && (d < (p.crouch ? 7.f : 16.f)) && (ahead > .2f || (!p.crouch && d < 6))) { if (!h.alarmed) { note("He saw you", "Run. He won't last long"); sfx(S_WARN, .7f, 1.2f); } h.alarmed = true; h.runT = 6; } a = h.alarmed ? Anim::Idle : Anim::Talk; } }
    else if (d < 70) { h.lookT += dt; if (h.runT > 0) { h.runT -= dt; v = go(5.2f); a = Anim::Run; } else if (h.lookT > 7) { h.yaw = wrapPi(h.yaw + wrapPi((h.lookT < 7.9f ? yawOf(h.pos - h.to) : yawOf(h.to - h.pos)) - h.yaw) * damp(6, dt)); if (h.lookT > 7.4f && h.lookT < 8.6f && sees && ahead > .55f && d < (p.crouch ? 6.f : 13.f)) { if (!h.alarmed) { note("He saw you", "He can't run for long with that under his arm"); sfx(S_WARN, .7f, .8f); } h.alarmed = true; h.runT = 5; h.lookT = 0; } if (h.lookT > 9) h.lookT = 0; } else { v = go(2.0f); a = Anim::Walk; } }
    r.scale = kid ? .92f : 1.03f; r.pos = h.pos; r.up = {0,1,0}; r.fwd = yawDir(h.yaw); r.set(a); r.phase += dt * (v > 3 ? 2 * PI * v / (1.7f + .24f * v) : v > 0 ? 2 * PI * v / 1.5f : 4); r.update(dt, v, 14); if (!kid) { for (int s = 1; s >= -1; s -= 2) { const int j = s > 0 ? J_UARM_L : J_UARM_R; r.pose.r[j] = {-.62f, -.30f * s, .04f * s}; r.pose.r[j + 1] = {-1.05f, -.35f * s, 0}; } r.solve(); } // both arms round the bundle
    if (d < 1.7f && fabsf(to.y) < 2) { caughtFinder(); return; }
    h.awayT = h.alarmed && !sees && d > 35 ? h.awayT + dt : 0; if (h.awayT > 14 || (d > 90 && (h.alarmed || len(h.pos - h.at.back()) > 20))) loseTrail();
}
void Game::loseTrail() { // the trail is short now: silk where he was last seen, and he is two corners on from there
    Hunt& h = hunt; nearestCorner(h.last, h.u, h.v); const int k = h.kind; const uint32_t s = h.seed + 1; const int u = h.u, v = h.v; h = Hunt(); h.on = true; h.kind = k; h.seed = s; h.u = u; h.v = v; h.clues = 0; layTrail(h); note("You lost him", "Look for the trail where you last saw him"); toastT = 5; sfx(S_FAIL, .6f); saveDirty = true;
}
static Palette clothes(int kind) { Palette q; static const V3 c[4][8] = {
    {{.80f,.52f,.20f},{.24f,.30f,.42f},{.80f,.80f,.78f},{.16f,.11f,.09f},{.56f,.40f,.31f},{.30f,.60f,.58f},{.12f,.11f,.11f},{.9f,.9f,.9f}},      // the kid's yellow top
    {{.34f,.30f,.22f},{.26f,.25f,.24f},{.20f,.15f,.11f},{.55f,.54f,.52f},{.70f,.53f,.44f},{.62f,.26f,.18f},{.12f,.11f,.11f},{.7f,.7f,.66f}},     // the dealer's work coat
    {{.46f,.24f,.30f},{.22f,.22f,.26f},{.2f,.17f,.15f},{.30f,.20f,.13f},{.72f,.52f,.40f},{.75f,.70f,.60f},{.12f,.11f,.11f},{.9f,.9f,.9f}},       // somebody who saw it all
    {} }; for (int i = 0; i < 8; i++) q.c[i] = c[kind][i]; return q; }
void Game::caughtFinder() { // that is enough: he hands it over and goes
    Hunt& h = hunt; const int kind = h.kind; const V3 at = h.pos, away = corner(h.pu, h.pv); addExtra(-1, at, h.yaw); Extra& e = extras.back(); e.pal = clothes(kind); e.rig = h.rig; e.way = {away}; e.goes = true; e.wait = 1.2f; suitAt = at; beside(at, yawOf(flat(p.pos - at)), .8f, suitAt); suitAt.y = city.floorAt(suitAt + V3{0,.5f,0}); suitAt = roomFor(suitAt, -1); suitRoom = -1; suitYaw = wrapPi(h.yaw); hunt = Hunt(); takeT = 0; rolled = true; addXp(60); note("You have your suit back", kind == F_KID ? "\"I was going to give it back! Probably.\"" : "\"Finders keepers. Fine. No keepers.\""); toastT = 5; sfx(S_DONE, .8f); saveDirty = true;
}
void Game::wakeBySuit() { // carrying on from a save: beside it, or on the trail of whoever has it
    freshLoad = false; if (!suitOff) return; V3 at; if (hunt.on) { if (hunt.at.empty()) layTrail(hunt); at = hunt.at[size_t(std::max(0, std::min(hunt.step, hunt.clues + 1) - 1))]; if (hunt.step == 0) at = corner(hunt.u, hunt.v) + V3{0,0,0}; }
    else if (suitRoom >= 0) at = city.doors[size_t(suitRoom)].at; else { at = suitAt; beside(suitAt, suitYaw, 1.3f, at); }
    reset(at); lastSafe = p.pos; p.yaw = camYaw = suitRoom < 0 && !hunt.on ? yawOf(flat(suitAt - at)) : p.yaw; p.rig.fwd = yawDir(p.yaw);
}

// ---- Every frame
void Game::stepSuit(float dt) {
    const bool down = p.move == Move::Ground || (p.move == Move::Air && p.airT < .35f && p.vel.y < 2); if (hit(&Pad::l3)) toggleCrouch(); if (p.crouch && ((hit(&Pad::r2) && !pad.remote) || !down || p.sling > 0 || riding || noPower || p.changeT > 0)) p.crouch = false; p.low = clampf(p.low + (p.crouch ? dt : -dt) / .22f, 0, 1);
    if (pad.r3 && !pad.remote && p.changeT <= 0) { r3T += dt; if (r3T > .5f && !r3Used) { r3Used = true; suitButton(); } } else if (!pad.r3) { r3T = 0; r3Used = false; } // once for each press
    if (p.changeT > 0) { const float was = p.changeT; if (p.move != Move::Ground) p.changeT = 0; else { p.vel = {}; p.changeT -= dt; if (was > CHANGE / 2 && p.changeT <= CHANGE / 2) swapSuit(); } }
    if (cur < 0 && !hunt.on && !foes.empty()) foes.erase(std::remove_if(foes.begin(), foes.end(), [&](const Foe& f) { return f.calm && len(f.pos - p.pos) > 120; }), foes.end()); // a guard who lost his evidence goes home
    if (fetching) { if (!suitOff) { // dressed again: the step begins where it was going to, not where the suit lay
            if (fetchIn >= 0 || (inRoom < 0 && len(flat(p.pos - fetchAt)) < 18 && p.pos.y > fetchAt.y - 14)) { enterStage(); return; } hasGoal = inRoom < 0; goal = fetchAt; objective = inRoom < 0 ? "Go back to where you were needed" : "Go outside"; return; }
         hasGoal = pileHere() || inRoom < 0; goal = suitMark(); objective = inRoom >= 0 && !pileHere() ? "Wait for the spare suit" : spareT > 0 ? "The spare suit is on its way" : huntLine() + (pad.remote ? ", or ask for the spare" : ", or hold R3 for the spare"); }
    if (!suitOff) return; stepShown(dt);
    if (spareT > 0) { spareT = std::max(.01f, spareT - dt); if (spareT <= .01f && p.move == Move::Ground && doorT <= 0 && !riding && arriveT < 0) { V3 at = p.pos; beside(p.pos, p.yaw, 1.3f, at);
            const bool had = rolled; if (hunt.on) foes.erase(std::remove_if(foes.begin(), foes.end(), [](const Foe& f) { return f.calm; }), foes.end()); std::vector<uint8_t> d; for (const Foe& f : foes) d.push_back(f.duped); dropSuit(at, inRoom); for (size_t i = 0; i < foes.size(); i++) foes[i].duped = d[i]; rolled = had; note("The spare suit is here"); sfx(S_LAND, .6f, 1.2f); burst(suitAt + V3{0,.4f,0}, 8, {.62f,.57f,.5f}, 2, .2f, .4f, false); } }
    if (hunt.on) { stepHunt(dt); return; }
    const bool far = suitRoom != inRoom || len(p.pos - suitAt) > AWAY, alone = far && !seesPile(); if (!rolled) { awayT = alone ? awayT + dt : 0; if (awayT > UNATTENDED) rollSuit(); } else if (takeT > 0 && huntOk()) { takeT = std::max(.01f, takeT - dt); if (takeT <= .01f && alone && spareT <= 0) stealSuit(); }
}

// ---- What it looks like. The pile, the glove and the borrowed helmet are the real suit, its parts laid out by hand.
static M4 patch(V3 at, V3 X, V3 Y, V3 Z, V3 mid) { return translate(at) * basis(X, Y, Z) * translate(-mid); }
static void wholeInto(Rig& r, const M4& m) { for (int j = 0; j < J_COUNT; j++) r.skin[j] = m; }
static Rig pileRig(V3 at, float yaw, float s = 1) {
    Rig r; const M4 W = translate(at) * euler({0, yaw, 0}) * scaleM(s); const V3 x{1,0,0}, y{0,1,0}, z{0,0,1}; wholeInto(r, W * patch({0,.13f,-.02f}, x * .02f, y * .02f, z * .02f, {0,1,0}));
    const M4 torso = W * patch({0,.150f,0}, x * -.98f, z * .62f, y * .34f, {0,1.16f,0}); r.skin[J_PELVIS] = r.skin[J_SPINE] = r.skin[J_CHEST] = torso;
    for (int q = 1; q >= -1; q -= 2) { const int t = q > 0 ? J_THIGH_L : J_THIGH_R, a = q > 0 ? J_UARM_L : J_UARM_R; /* the shoulders stay tucked inside */
        r.skin[t] = W * patch({0,.085f,.09f * q}, z, x * .86f, y * .32f, {.095f * q,.70f,0}); r.skin[t + 1] = W * patch({0,.035f,.09f * q}, z, x * .86f, y * .32f, {.095f * q,.32f,0}); // trousers folded across
        r.skin[a + 1] = W * patch({.055f * q,.205f,.13f}, z * -.6f, x * .62f, y * -.36f, {.185f * q,1.02f,0}); }
    r.skin[J_HEAD] = W * translate({-.03f,.20f,-.05f}) * euler({.06f,.95f,.10f}) * translate({0,-1.545f,-.02f}); r.world[J_HEAD] = r.skin[J_HEAD] * translate({0,1.52f,.01f}); r.pos = at; r.scale = s; return r;
}
static Rig gloveRig(V3 at, float yaw) { Rig r; const M4 W = translate(at) * euler({0, yaw, 0}); const V3 mid{.185f,.80f,0}; wholeInto(r, W * patch({0,.04f,.10f}, {.02f,0,0}, {0,.02f,0}, {0,0,.02f}, {.185f,.95f,0})); r.skin[J_HAND_L] = W * patch({0,.045f,0}, {0,2.3f,0}, {0,0,2.3f}, {2.3f,0,0}, mid); r.world[J_HEAD] = translate(at - V3{0,5,0}); r.pos = at; return r; }
static Rig helmetRig(const Rig& w) { Rig r = w; const M4 H = w.skin[J_HEAD] * translate({0,1.6f,0}) * scaleM(1.06f) * translate({0,-1.6f,0}); wholeInto(r, H * patch({0,1.55f,0}, {.02f,0,0}, {0,.02f,0}, {0,0,.02f}, {0,1.3f,0})); r.skin[J_HEAD] = H; return r; }
void Game::drawSuit() {
    if (!suitOff) return; Palette q = SUITS[wear[W_SUIT]].pal; if (wear[W_LENS]) q.c[4] = LENSES[wear[W_LENS]].c; auto parts = [&](const Rig& r, bool feelers) { gfx.body(BODY_HERO, r, q); if (feelers && wear[W_FEELERS] < 2) gfx.body(wear[W_FEELERS] ? BODY_BEETLE : BODY_MOTH, r, q); };
    if (pileHere() && len(suitAt - gfx.cam.eye) < 110) parts(pileRig(suitAt, suitYaw), true); if (screen == Screen::Scene || inRoom >= 0) return;
    if (spareT > 0 && spareT < 4) { const float k = spareT / 4; const V3 d = p.pos + yawDir(p.yaw) * 1.3f + V3{0, 3 + k * k * 26, 0}; gfx.prop(BODY_DRONE, translate(d) * euler({0, time * .5f, 0}) * scaleM(1.3f), lookOf(BODY_DRONE), d); parts(pileRig(d - V3{0,.95f,0}, p.yaw), false); }
    if (!hunt.on || hunt.at.empty() || (cur >= 0 && !fetching)) return; const Hunt& h = hunt; for (int i = std::max(0, h.step - 1); i <= std::min(h.step, h.clues); i++) { const V3 at = h.at[size_t(i)]; if (!i || len(at - p.pos) > 90) continue; if (i == 1 + int(h.seed & 1)) gfx.body(h.seed & 2 ? BODY_MAN : BODY_WOMAN, h.witness, clothes(2)); else { Palette g = q; for (V3& c : g.c) c = mix3(c, {.98f,.60f,.16f}, .72f); gfx.body(BODY_HERO, gloveRig(at, float(i)), g); } } // the lining shows: bright enough to spot on grey paving
    if (h.step <= h.clues || h.kind == F_APEX || len(h.pos - p.pos) > 170) return; gfx.body(BODY_MAN, h.rig, clothes(h.kind)); if (h.kind == F_KID) parts(helmetRig(h.rig), true); else parts(pileRig(h.rig.at(J_CHEST, {0,-.20f,.30f}), h.yaw, .85f), false);
}
void Game::drawSuitFx() {
    if (!suitOff || (cur >= 0 && !fetching && hunt.on)) return; if (pileHere()) { const float d = len(suitAt - p.pos); if (d < 70) gfx.ringFx(suitAt + V3{0,.05f,0}, {0,1,0}, .55f + .02f * sinf(time * 3), .03f, CYAN, .75f * sat((70 - d) / 20)); }
    if (!hunt.on || hunt.at.empty() || inRoom >= 0) return; const Hunt& h = hunt; for (int i = std::max(0, h.step - 1); i <= std::min(h.step, h.clues); i++) { const V3 at = h.at[size_t(i)], w = norm(flat(h.at[size_t(i) + 1] - at)); if (len(at - p.pos) > 80) continue; Rng g{uint32_t(i * 77 + 5) + h.seed * 131u}; // loose silk on the paving, trailing off the right way
        const float day = TIMES[gfx.timeIndex].lights > .9f ? .5f : 1.f; const V3 x = yawRight(yawOf(w)); for (int k = 0; k < (i ? 9 : 16); k++) { V3 q = at + w * g.f(-.4f, i ? 1.6f : 4.5f) + x * g.f(-.5f, .5f), d = norm(w + x * g.f(-.8f, .8f)); V3 last; for (int j = 0; j <= 7; j++) { V3 e = q + d * (j * .13f) + x * (sinf(j * 1.3f + k) * .07f); e.y = city.floorAt(e + V3{0,.5f,0}) + .03f + .015f * sinf(j + k * 2.f); if (j) gfx.ribbon(last, e, .007f, .007f, SILK * day, .95f, .95f); last = e; } }
        if (i == h.step) { const float t = fmodf(time * .5f, 1); gfx.ringFx(at + V3{0,.05f,0}, {0,1,0}, .5f + t * .6f, .035f, RUST, .9f * (1 - t)); } }
}
int Game::hangOffer() const { if (suitOff) return -1; const int k = dazed(9); V3 at, pin; float rope; return k >= 0 && hookFor(foes[size_t(k)], at, pin, rope) ? k : -1; } // whoever the button could hang up right now
Game::Tag Game::tagAt(V3 w) {
    const V3 d = w - gfx.cam.eye; V2 q; const bool front = gfx.project(w, q) && dot(d, gfx.cam.f) > 0; if (!front) q = {dot(d, gfx.cam.r) > 0 ? 1800.f : 120.f, 520}; const V2 was = q; q.x = clampf(q.x, 120, 1800); q.y = clampf(q.y, 130, 820); const bool edge = !front || was.x != q.x || was.y != q.y; bool over = false;
    auto taken_ = [&](V2 a) { for (const Tag& o : tags) if (fabsf(o.at.x - a.x) < 140 && fabsf(o.at.y - a.y) < 64) return true; return false; };
    if (taken_(q)) { if (edge) { for (int k = 1; k < 8; k++) { const V2 a{q.x, q.y + (k & 1 ? 1 : -1) * float((k + 1) / 2) * 66}; if (a.y >= 130 && a.y <= 820 && !taken_(a)) { q = a; break; } } } else over = true; } tags.push_back({q, over}); return tags.back();
}
void Game::suitHud(const std::function<void(V3, V3, const std::string&)>& mark) {
    const bool rm = pad.remote; const float X = 90, B = 1010; auto key = [&](float x, float y, const char* k, const char* what) { float w = std::max(40.f, gfx.textW(24, k, F_BOLD) + 22); gfx.rect(x, y, w, 38, PAPER, .95f); gfx.text(x + w / 2, y + 28, 24, k, INK, 1, F_BOLD, 1); return gfx.text(x + w + 12, y + 28, 26, what, PAPER, 1, F_REG, 0, true) + 30; };
    if (r3T > .08f && !r3Used) { gfx.rect(857, 797, 206, 14, INK, .8f); gfx.rect(860, 800, 200 * sat(r3T / .5f), 8, PAPER); }
    if ((inStage(ST_SNEAK) || inStage(ST_HUNT)) && hasGoal && !fetching && !leaving) { if (rm) gfx.text(X + 22, 214, 24, "Pause menu: crouch, or take off the suit", PAPER, .95f, F_REG, 0, true); else { float x = key(X + 22, 184, "L3", p.crouch ? "Stand up" : "Crouch"); if (!suitOff) key(x, 184, "Hold R3", "Take off the suit"); } }
    if (!suitOff) return; if (hunt.on && cur < 0 && inRoom < 0) { gfx.rect(X, 86, 5, 44, RUST); gfx.text(X + 22, 118, 34, huntLine(), PAPER, 1, F_BOLD, 0, true); }
    if (!(fetching && hasGoal) && !(hunt.on && cur >= 0 && !fetching) && !(inRoom >= 0 && !pileHere())) { const V3 m = suitMark(); const float d = len(m - p.pos); if (hunt.on ? d > 5 : d > 3 && d < 150) mark(m + V3{0, hunt.on ? 2.3f : .9f, 0}, hunt.on ? RUST : CYAN, hunt.on ? "" : ", suit"); }
    const bool by = pileHere() && len(suitAt - p.pos) < 12; const float y = B - 128; if (spareT > 0) { char c[48]; snprintf(c, 48, "Spare suit in 0:%02d", int(ceilf(spareT))); gfx.text(X, y, 24, c, AMBER, .95f, F_BOLD, 0, true); } else { gfx.text(X, y, 24, "No suit: short threads", PAPER, .95f, F_BOLD, 0, true); if (!by && !rm) key(X + gfx.textW(24, "No suit: short threads", F_BOLD) + 18, y - 28, "Hold R3", "Spare suit"); }
}

// New Manhattan's day: Sentries, chapters, jobs, traffic, saving.
#include "game.h"
#include "wardrobe.h"
#include "tapes.h"
Game game;
static const V3 AMBER{.95f,.70f,.32f}, MINT{.45f,.85f,.68f};
#define STORIES int(CHAPTERS.size()) // read at use: the list lives in another file and may be built later
static Palette pal(std::initializer_list<V3> c, float glow = 0) { Palette p; int i = 0; for (V3 v : c) p.c[i++] = v; p.glow = glow; return p; }

static V3 storySpot(int s);
void Game::init() {
    Rng g{17}; audioInit();
    for (int i = 0; i < 90; i++) { static const V3 cc[] = {{.78f,.76f,.72f},{.20f,.22f,.24f},{.55f,.16f,.12f},{.80f,.58f,.16f},{.16f,.32f,.36f},{.45f,.48f,.48f},{.32f,.38f,.26f}}; Car c; c.axis = g.i(2); c.lane = g.i(BLOCKS - 1) - BLOCKS / 2 + 1; c.t = g.f(-HALF, HALF); c.speed = (g.f() < .5f ? 1 : -1) * g.f(8, 13); c.cur = fabsf(c.speed); V3 k = cc[g.i(7)]; c.col = k * k; c.kind = g.f() < .2f; cars.push_back(c); }
    for (int i = 0; i < 26; i++) { Walker w; static const V3 cl[] = {{.62f,.30f,.24f},{.24f,.36f,.44f},{.75f,.70f,.60f},{.30f,.40f,.30f},{.55f,.45f,.62f},{.80f,.62f,.30f},{.18f,.19f,.22f}}, sk[] = {{.90f,.72f,.60f},{.72f,.52f,.40f},{.50f,.34f,.25f},{.34f,.23f,.17f}}, hr[] = {{.12f,.09f,.08f},{.35f,.22f,.13f},{.62f,.48f,.28f},{.55f,.55f,.55f}};
        w.pal = pal({cl[g.i(7)], cl[g.i(7)] * .6f, {.2f,.17f,.15f}, hr[g.i(4)], sk[g.i(4)], cl[g.i(7)], {.12f,.11f,.11f}, {.9f,.9f,.9f}}); w.pos = {1e6f,0,0}; w.speed = g.f(1.1f, 1.8f); w.phase = g.f(0, 6); w.yaw = 0; w.edge = 0; w.rig.scale = g.f(.93f, 1.05f); w.rig.set(Anim::Walk); walkers.push_back(w); }
    std::vector<V3> roofs = city.perches; for (size_t i = roofs.size(); i > 1; i--) std::swap(roofs[i - 1], roofs[g.i(int(i))]);
    auto far = [&](V3 a, float d) { for (Activity& x : acts) if (len(flat(x.at - a)) < d) return false; return true; }; size_t n = 0; auto roof = [&](float lo, float hi, float d) { while (n < roofs.size()) { V3 r = roofs[n++]; if (r.y > lo && r.y < hi && far(r, d)) return r; } return roofs[0]; };
    static const char* dn[] = {"Noodle bar","Print shop","Laundrette","Night bakery","Repair cafe","Flower cart"}; static const char* rn[] = {"Harbour line","Tower line","Viaduct line","Park line","Crane line","Old town line"}; static const char* pn[] = {"East post","Canal post","Uptown post","Market post","Ferry post","South post"};
    acts.push_back({A_STORY, {}, "", 0, false, 0});
    for (int i = 0; i < 6; i++) { acts.push_back({A_DELIVERY, roof(22, 70, 85), dn[i], 0, false, i}); acts.push_back({A_RUN, roof(30, 95, 85), rn[i], 0, false, i}); acts.push_back({A_POST, roof(20, 60, 85), pn[i], 0, false, i}); }
    while (kitePos.size() < 30 && n < roofs.size()) kitePos.push_back(roofs[n++] + V3{0, 1.6f, 0}); kites.assign(kitePos.size(), 0);
    for (int i = 0; i < 26 && n < roofs.size(); i++) vents.push_back(roofs[n++] + V3{3.2f, 0, 2.6f}); cards.assign(LANDMARK_N, 0);
    for (size_t i = 0; i < CASES.size(); i++) { V2 q = CASES[i].c.spot; V3 at; float b = 1e9f; for (V3 r : city.perches) { float d = hypotf(r.x - q.x, r.z - q.y) + fabsf(r.y - 45) * .4f; if (d < b && far(r, 26)) { bool clash = false; for (int k = 0; k < STORIES; k++) clash |= len(flat(storySpot(k) - r)) < 14; if (!clash) { b = d; at = r; } } } acts.push_back({A_CASE, at, CASES[i].c.name, 0, false, int(i)}); }
    found.assign(FINDS.size(), 0); unlocked.assign(PLACE_N, 0); solved.assign(PLACE_N, 0); visited.assign(PLACE_N, 0); load(platformLoad()); p.maxHp = healthCap(); p.hp = p.maxHp;
    for (int i = 0; i < 84; i++) { V3 a = city.perches[(i * 37 + 11) % city.perches.size()]; V3 b = i < 24 ? city.perches[(i * 53 + 5) % city.perches.size()] : city.spireRoof - V3{0, float(i * 29 % 150), 0}; if (i < 24) { float bd = 1e9f; for (V3 q : city.perches) { float d = len(q - a); if (d > 45 && d < bd) { bd = d; b = q; } } } strands.push_back({a, b}); }
    // Begin on a roof with an open view of the tower.
    V3 start = roofs[0]; float b = 1e9f; for (V3 r : city.perches) { V3 to = norm(flat(city.spireRoof - r)); float open = 0; for (int k = -2; k <= 2; k++) open += std::min(city.ray(r + V3{0,2.2f,0}, yawDir(yawOf(to) + k * .16f), 260).t, 260.f) / 5; float d = len(flat(r) - V3{-60, 0, 210}) * .5f + fabsf(r.y - 60) * .5f - open; if (d < b) { b = d; start = r; } } lastSafe = start; reset(start); p.yaw = camYaw = yawOf(flat(city.spireRoof - start)); p.rig.fwd = yawDir(p.yaw);
    if (story > 0) tut = 99; gfx.timeIndex = todPick >= 0 ? todPick : CHAPTERS[std::min(story, STORIES - 1)].tod;
}
static V3 storySpot(int s) {
    if (s >= STORIES) return {1e6f,0,0}; V2 at = CHAPTERS[s].spot; V3 best; float b = 1e9f;
    for (V3 r : city.perches) { float d = hypotf(r.x - at.x, r.z - at.y) + fabsf(r.y - 50) * .4f; if (d < b) { b = d; best = r; } } return best;
}
V3 roofNear(V3 c, float dist, float ang, float y) { V3 want = c + yawDir(ang) * dist; want.x = clampf(want.x, -430, 430); want.z = clampf(want.z, -430, 430); V3 best; float b = 1e9f; for (V3 r : city.perches) { float d = len(flat(r - want)) + fabsf(r.y - y) * .3f; if (d < b && len(flat(r - c)) > 20) { b = d; best = r; } } return best; }

// ---- Saving: a small text record, "key value..." per line.
void Game::save() { platformSave(record()); }
std::string Game::record() const { auto bits = [](const std::vector<uint8_t>& v) { std::string b; for (uint8_t k : v) b += k ? '1' : '0'; return b; }; std::string s = "v 4\nstory " + std::to_string(story) + "\nxp " + std::to_string(xp) + " " + std::to_string(level) + "\nset " + std::to_string(invertY) + " " + std::to_string(easy) + " " + std::to_string(sens) + " " + std::to_string(todPick) + " " + std::to_string(gMusicVol) + " " + std::to_string(gSfxVol) + "\nvox " + std::to_string(gVoiceVol) + "\npic " + std::to_string(sharper) + "\nwear"; for (int k : wear) s += " " + std::to_string(k); s += "\nkites "; for (uint8_t k : kites) s += k ? '1' : '0'; s += "\ncards "; for (uint8_t k : cards) s += k ? '1' : '0'; s += "\nfinds " + bits(found) + "\nlocks " + bits(unlocked) + "\nsolved " + bits(solved) + "\nplaces " + bits(visited) + "\npicks"; for (int k : picks) s += " " + std::to_string(k); s += "\nup " + std::to_string(up[0]) + " " + std::to_string(up[1]) + " " + std::to_string(up[2]) + " " + std::to_string(points); if (suitOff) { char b[200]; snprintf(b, 200, "\nsuit %d %.3f %.3f %.3f %.3f %d %.1f %d %d %d %d %d %d %u", suitRoom, suitAt.x, suitAt.y, suitAt.z, suitYaw, int(rolled), takeT, int(hunt.on), hunt.kind, hunt.u, hunt.v, hunt.clues, hunt.step, hunt.seed); s += b; } s += "\nacts"; for (const Activity& a : acts) s += " " + std::to_string(a.done ? std::max(a.best, 1) : 0); return s + "\n"; }
void Game::load(const std::string& s) {
    size_t at = 0; const bool v2 = s.rfind("v 2", 0) == 0, v3 = s.rfind("v 3", 0) == 0, old = !v2 && !v3 && s.rfind("v 4", 0) != 0; auto bits = [](const std::string& l, const char* k, std::vector<uint8_t>& v) { size_t n = strlen(k); if (l.rfind(k, 0) != 0) return false; for (size_t i = 0; i < v.size() && i + n < l.size(); i++) v[i] = l[i + n] == '1'; return true; }; // saves from before Bug-Man keep only their settings
    while (at < s.size()) { size_t e = s.find('\n', at); if (e == std::string::npos) e = s.size(); std::string l = s.substr(at, e - at); at = e + 1; if (old && l.rfind("set ", 0) != 0) continue; int a = 0, b = 0, c = -1, u = 0; float f = 1, m = .7f, x = .9f;
        if (sscanf(l.c_str(), "story %d", &a) == 1) { static const int moved[] = {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 16}; static const int next[] = {0, 1, 2, 3, 5, 6, 7, 10, 11, 13, 14, 15, 18, 20, 23, 25, 26}; if (v2) a = moved[std::clamp(a, 0, 12)]; if (v2 || v3) a = next[std::clamp(a, 0, 16)]; story = std::clamp(a, 0, STORIES); } /* chapters were added in versions 3 and 4: carry on right after the last one finished */ else if (l.rfind("picks", 0) == 0) { const char* q = l.c_str() + 5; for (int i = 0; i < CHOICE_N; i++) { char* n; long k = strtol(q, &n, 10); if (n == q) break; q = n; picks[i] = std::clamp(int(k), 0, 3); } } else if (bits(l, "finds ", found) || bits(l, "locks ", unlocked) || bits(l, "solved ", solved) || bits(l, "places ", visited)) {} else if (sscanf(l.c_str(), "xp %d %d", &a, &b) == 2) { xp = std::max(a, 0); level = std::clamp(b, 1, 20); }
        else if (sscanf(l.c_str(), "pic %d", &a) == 1) sharper = a;
        else if (sscanf(l.c_str(), "set %d %d %f %d %f %f", &a, &b, &f, &c, &m, &x) == 6) { invertY = a; easy = b; sens = clampf(f, .4f, 2); todPick = std::clamp(c, -1, 3); gMusicVol = sat(m); gSfxVol = sat(x); }
        else if (sscanf(l.c_str(), "up %d %d %d %d", &a, &b, &c, &u) == 4) { up[0] = std::clamp(a, 0, 3); up[1] = std::clamp(b, 0, 3); up[2] = std::clamp(c, 0, 3); points = std::clamp(u, 0, 30); }
        else if (sscanf(l.c_str(), "vox %f", &f) == 1) gVoiceVol = sat(f);
        else if (l.rfind("suit ", 0) == 0) { int r = -1, ro = 0, on = 0, k = 0, hu = 0, hv = 0, cl = 0, st = 0; unsigned sd = 1; V3 q; float y = 0, tk = 0; if (sscanf(l.c_str(), "suit %d %f %f %f %f %d %f %d %d %d %d %d %d %u", &r, &q.x, &q.y, &q.z, &y, &ro, &tk, &on, &k, &hu, &hv, &cl, &st, &sd) == 14 && r >= -1 && r < PLACE_N && fabsf(q.x) < 1e4f && fabsf(q.y) < 1e4f && fabsf(q.z) < 1e4f && fabsf(y) < 10 && fabsf(city.floorAt(q + V3{0,.5f,0}) - q.y) < .3f) { suitOff = freshLoad = true; suitRoom = r; suitAt = q; suitYaw = y; rolled = ro; takeT = clampf(tk, 0, 90); hunt = Hunt(); hunt.on = on; hunt.kind = std::clamp(k, 0, F_COUNT - 1); hunt.u = std::clamp(hu, -12, 11); hunt.v = std::clamp(hv, -12, 11); hunt.clues = std::clamp(cl, 0, 3); hunt.step = std::clamp(st, 0, hunt.clues + 1); hunt.seed = sd; } } // a spot that makes no sense any more: he simply has the suit on
        else if (l.rfind("wear ", 0) == 0) { const char* q = l.c_str() + 5; for (int i = 0; i < WEAR_N; i++) { char* n; long k = strtol(q, &n, 10); if (n == q) break; q = n; wear[i] = std::clamp(int(k), 0, WEAR_COUNT[i] - 1); } }
        else if (l.rfind("kites ", 0) == 0) for (size_t i = 0; i < kites.size() && i + 6 < l.size(); i++) { kites[i] = l[i + 6] == '1'; kitesGot += kites[i]; }
        else if (l.rfind("cards ", 0) == 0) { for (size_t i = 0; i < cards.size() && i + 6 < l.size(); i++) cards[i] = l[i + 6] == '1'; }
        else if (l.rfind("acts", 0) == 0) { const char* q = l.c_str() + 4; for (Activity& k : acts) { char* n; long v = strtol(q, &n, 10); if (n == q) break; q = n; k.done = v > 0; k.best = int(v); } } }
    if (story < CH_SUIT) suitBack();
    for (int i = 0; i < std::min(story, STORIES); i++) for (const Stage& k : CHAPTERS[i].stages) if (k.kind == ST_CHOICE && !picks[int(k.a)]) picks[int(k.a)] = CHOICES[int(k.a)].dflt; // chapters an older save never saw
}
void Game::addXp(int n) { xp += n; while (level < 20 && xp >= level * 300) { xp -= level * 300; const int had = gadgetsOpen(); level++; for (int i = had; i < gadgetsOpen(); i++) fresh |= 1 << i; points++; p.maxHp = healthCap(); p.hp = p.maxHp; note("Level " + std::to_string(level), "One point to spend at the workbench"); sfx(S_DONE, .6f, 1.2f); } saveDirty = true; }
void Game::burst(V3 at, int n, V3 col, float sp, float r, float life, bool glow, float grav) { for (int i = 0; i < n && parts.size() < 400; i++) { V3 d = norm({rng.f(-1, 1), rng.f(-.3f, 1), rng.f(-1, 1)}); parts.push_back({at, d * sp * rng.f(.3f, 1), col, r * rng.f(.6f, 1.2f), life * rng.f(.6f, 1), life, grav, glow}); } }

// ---- Combat
int Game::pickFoe(float range, float cosA) { int b = -1; float bs = 1e9f; V3 w = len(wish()) > .2f ? norm(wish()) : yawDir(p.yaw); for (size_t i = 0; i < foes.size(); i++) { Foe& f = foes[i]; if (f.dead) continue; V3 to = f.pos - p.pos; float d = len(to), c = dot(norm(flat(to)), w); if (d > range || c < cosA) continue; float s = d * (1.6f - c * .8f); if (s < bs) { bs = s; b = int(i); } } return b; }
void Game::squad(const char* s, V3 at) { int i = 0, n = int(strlen(s)); const std::vector<V3>* sp = inRoom >= 0 ? &rooms.r[inRoom].spawns : nullptr; std::vector<V3> pts; if (sp) { pts = *sp; std::sort(pts.begin(), pts.end(), [&](V3 a, V3 b) { return len(a - p.pos) > len(b - p.pos); }); if (pts.empty()) sp = nullptr; } for (; *s; s++, i++) spawn(*s == 'r' ? FOE_GUNNER : *s == 's' ? FOE_SHIELD : *s == 'd' ? FOE_DRONE : *s == 'b' ? FOE_BRUTE : *s == 'n' ? FOE_NODE : *s == 'G' ? FOE_GADFLY : *s == 'X' ? FOE_BOSS : *s == 'W' ? FOE_WEAVER : FOE_GUARD, sp ? pts[i % pts.size()] + yawDir(float(i)) * (i / int(pts.size()) * .8f) : at + yawDir(i * 2 * PI / n + .4f) * 4.2f); }
int Game::alive() const { int n = 0; for (const Foe& f : foes) n += !f.dead; return n; }
void Game::attack() {
    if (p.move == Move::Attack && p.stateT < .2f) return; int t = pickFoe(p.move == Move::Ground || p.move == Move::Attack ? 8.5f : 13, -.4f);
    if (t < 0 && p.move != Move::Ground && p.move != Move::Attack) { if (p.move == Move::Air && !p.flipping && p.airT > .3f) { p.flipping = true; p.roll = 0; p.focusBar = std::min(100.f, p.focusBar + 1.5f); sfx(S_WHOOSH, .5f); } return; } // a somersault for the crowd
    if (t >= 0 && !city.sees(p.pos + V3{0,1.2f,0}, foes[t].pos + V3{0,1.2f,0})) return;
    p.combo++; p.comboT = .9f; p.move = Move::Attack; p.stateT = 0; p.struck = false; p.target = t; p.yankT = 0; sfx(S_WHOOSH, .6f, rng.f(.95f, 1.15f)); if (t < 0) p.vel += yawDir(p.yaw) * 4;
}
void Game::yank() {
    if (stringUp(dazed(9))) return; // Y on one who is already dazed: up he goes
    int t = pickFoe(26, .1f); if (t < 0) t = pickFoe(26, -1); if (t < 0) { if (stringLine()) return; if (noAnchor <= 0) { noAnchor = .4f; sfx(S_UI, .4f, .7f); } return; } Foe& f = foes[t]; V3 to = p.pos - f.pos; if (!city.sees(p.pos + V3{0,1.3f,0}, f.pos + V3{0,1.3f,0})) return;
    p.yaw = yawOf(flat(-to)); p.move = Move::Attack; p.combo = 0; p.stateT = 0; p.struck = true; p.target = t; p.yankT = .34f; p.yankTo = f.pos + V3{0, 1.2f * f.rig.scale, 0}; sfx(S_SHOOT); p.vel = {};
    if (f.kind >= FOE_BRUTE) { p.vel = norm(-to) * std::min(26.f, len(to) * 2.6f) + V3{0,3,0}; f.stun = std::max(f.stun, .3f); } else { float d = len(to); f.vel = norm(to) * clampf(d * 2.7f, 8, 34) + V3{0,5,0}; f.stun = 1.5f; f.air = true; f.act = 0; if (f.shield) { f.shield = 0; } if (f.kind == FOE_DRONE) f.hp = std::min(f.hp, 8.f); } sfx(S_LATCH, .8f);
}
void Game::impact(V3 at, float size, V3 col) { parts.push_back({at, {}, col, size, .10f, .10f, 0, true}); } // a brief flash where something connects
void Game::strike(Foe& f, float dmg, V3 push, bool heavy) {
    if (f.dead) return; V3 at = f.pos + V3{0, (f.kind == FOE_DRONE ? .2f : 1.25f) * f.rig.scale, 0}; bool big = f.kind >= FOE_BRUTE;
    if (f.shield > 0 && f.stun <= 0 && dot(norm(flat(p.pos - f.pos)), yawDir(f.yaw)) > .2f) { // from the front, only heavy hits count, and they cost it the shield
        if (!heavy) { sfx(S_LATCH, .9f, .6f); burst(at + yawDir(f.yaw) * .6f, 5, AMBER, 5, .08f, .3f, true); hitStop = .03f; return; }
        f.shield = 0; f.stun = 1.6f; f.vel = push * .5f; sfx(S_HEAVY); shake = .6f; burst(at, 20, {.6f,.75f,.85f}, 8, .16f, .6f, false); return; }
    hits++; hitT = 2.8f; bestHits = std::max(bestHits, hits); if (heavy && has(2, 3)) dmg *= 1.33f; dmg *= (1 + (level - 1) * .06f) * (1 + std::min(hits, 25) * .015f) * (f.tied > 0 ? 1.25f : 1); f.hp -= dmg; f.flash = 1; bool airborne = p.move == Move::Attack && p.pos.y > city.floorAt(p.pos) + 1.2f;
    if (!big || heavy) { f.vel = big ? push * .25f : push; if (airborne && f.air && !heavy) f.vel = flat(push) * .3f + V3{0, 3.4f, 0}; f.stun = std::max(f.stun, heavy ? 1.f : .5f); if (!big || (f.kind == FOE_BRUTE && f.act == 1)) f.act = 0; if (push.y > 3 && !big) f.air = true; }
    p.focusBar = std::min(100.f, p.focusBar + (heavy ? 7 : 4)); burst(at, heavy ? 12 : 6, AMBER, heavy ? 9 : 6, .09f, .35f, true); sfx(heavy ? S_HEAVY : S_HIT, .9f, rng.f(.9f, 1.12f)); hitStop = heavy ? .075f : .04f; shake = std::max(shake, heavy ? .55f : .28f); impact(at, heavy ? .75f : .42f, {1.f,.90f,.72f}); if (has(1, 3) && hits % 8 == 0) { sfx(S_BEAM, .6f, 1.6f); for (Foe& o : foes) if (&o != &f && !o.dead && len(o.pos - f.pos) < 9) { o.hp -= 16; o.flash = 1; o.stun = std::max(o.stun, .7f); burst(o.pos + V3{0,1.2f,0}, 8, {.62f,.88f,1.f}, 6, .08f, .4f, true); if (o.hp <= 0) killFoe(o); } }
    if (f.hp <= 0) killFoe(f);
}
void Game::useGadget() {
    if (loadOn) { sfx(S_UI, .5f, .6f); return; } // arms full
    if (unaware() && (sneakStep() ? gadget != G_BIND && gadget != G_SNAP : inRoom >= 0)) { sfx(S_UI, .5f, .6f); note("Too loud while sneaking", sneakStep() ? "Thread bind and Snap line are quiet" : "Stay hidden"); return; }
    if (charge[gadget] < 1) { sfx(S_UI, .6f, .6f); return; } if (gadget >= G_SNAP) { useDevice(); return; }
    const int t = gadgetTarget(gadget == G_GUST ? 11.f : 24.f); if (t < 0 && gadget == G_BIND) { sfx(S_UI, .5f, .7f); return; } const V3 hand = p.pos + V3{0,1.3f,0}; V3 d = norm(t >= 0 ? foes[size_t(t)].pos + V3{0,.9f,0} - hand : lookSpot(gadget == G_GUST ? 11.f : 22.f) + V3{0,.9f,0} - hand, yawDir(p.yaw)); if (turnsToAim()) p.yaw = yawOf(flat(d)); p.useT = .35f; p.useAt = hand + d * 8;
    if (gadget == G_BIND) { charge[0]--; shots.push_back({hand, d * 42, .7f, false, -1}); sfx(S_SHOOT, .8f, 1.3f); }
    else if (gadget == G_KNOT) { charge[1]--; pucks.push_back({hand, d * 22 + V3{0,2,0}, 0, false}); sfx(S_ZIP, .6f, 1.3f); }
    else { charge[2]--; sfx(S_SLAM, .7f, 1.7f); shake = .5f; burst(hand + d, 26, {.95f,.95f,.92f}, 15, .4f, .4f, false, 0); for (Foe& f : foes) { V3 to = f.pos + V3{0,.8f,0} - hand; float l = len(to); if (f.dead || l > 11 || dot(norm(flat(to)), norm(flat(d))) < .25f) continue; bool big = f.kind >= FOE_BRUTE; f.shield = 0; f.vel = norm(flat(to)) * (big ? 7.f : 23.f) + V3{0, big ? 2.f : 7.f, 0}; f.stun = 1.4f; f.act = 0; f.air = !big; f.hp -= 6; if (f.hp <= 0) killFoe(f); } if (p.move == Move::Air) p.vel -= d * 9; }
}
void Game::stepCombatFx(float dt) {
    if ((hitT -= dt) < 0) hits = 0; static const float rate[] = {1/7.f, 1/12.f, 1/10.f, 1/14.f, 1/12.f, 1/16.f, 1/18.f, 1/35.f}; for (int i = 0; i < G_COUNT; i++) charge[i] = std::min(float(gadgetCap(i)), charge[i] + rate[i] * dt);
   
    stepDevices(dt);
    for (Puck& k : pucks) { k.t += dt; if (!k.set) { k.v.y -= 9 * dt; V3 q = k.p + k.v * dt; bool stick = city.ray(k.p, norm(k.v), len(k.v) * dt + .1f).box >= 0 || k.t > .8f; for (Foe& f : foes) stick |= !f.dead && len(f.pos + V3{0,.9f,0} - k.p) < 1.3f; if (stick) { k.set = true; k.t = 0; sfx(S_LATCH); } else k.p = q; }
        else { for (Foe& f : foes) if (!f.dead && f.kind < FOE_BOSS) { V3 to = k.p - f.pos - V3{0,.6f,0}; float l = len(to); if (l < 11 && l > .5f) { f.vel += norm(to) * ((f.kind == FOE_BRUTE ? 28.f : 70.f) * dt); f.stun = std::max(f.stun, .25f); f.act = 0; if (f.kind != FOE_BRUTE) f.vel.y += 14 * dt; } }
            if (k.t > 1.3f) { k.t = 99; sfx(S_HEAVY); shake = .6f; burst(k.p, 24, {.75f,.55f,1.f}, 11, .14f, .5f, true); for (Foe& f : foes) if (!f.dead && len(f.pos + V3{0,.6f,0} - k.p) < 4.5f) { strike(f, 20, V3{0,4,0}, true); if (!f.dead && f.kind < FOE_BOSS) f.tied = f.stun = 3.5f; } } } }
    pucks.erase(std::remove_if(pucks.begin(), pucks.end(), [](const Puck& k) { return k.t > 90; }), pucks.end());
    if (p.move == Move::Swing || (p.move == Move::Air && len(p.vel) > 17)) for (Foe& f : foes) if (!f.dead && f.stun <= 0 && len(f.pos + V3{0,.7f,0} - p.pos - V3{0,.6f,0}) < 2.f) { strike(f, 26, flat(p.vel) * .5f + V3{0,6,0}, true); p.vel = p.vel * .85f + V3{0,4,0}; } // boots first
}
void Game::killFoe(Foe& f) { if (f.dead) return; f.dead = true; f.shield = 0; f.tied = 0; f.deadT = 0; f.act = 0; if (len(f.vel) < 5) f.vel = -yawDir(f.yaw) * 6 + V3{0,4,0}; burst(f.pos + V3{0,1.2f,0}, 24, {1.f,.55f,.22f}, 8, .1f, .7f, true); if (f.kind == FOE_NODE) { f.vel = {}; shake = 1; burst(f.pos + V3{0,2,0}, 50, {.70f,.45f,1.f}, 14, .16f, .9f, true); sfx(S_SLAM); } addXp(isBoss(f.kind) ? 400 : f.kind >= FOE_BRUTE ? 40 : 18); sfx(S_BEAM, .6f, .5f); if (alive() == 0) { slow = .7f; if (!isBoss(f.kind) && f.kind != FOE_NODE) wonT = 1.1f; } else if (f.kind < FOE_DRONE) { for (Foe& o : foes) if (!o.dead && o.kind < FOE_DRONE) { bark(BK_DOWN, .25f, &o.pos); break; } } }
// Strung up: a dazed one goes over a lamp, the ceiling, a wall or the edge of the roof, and stays there.
bool Game::hookFor(const Foe& f, V3& at, V3& pin, float& rope) const { // pin: where the thread holds on; at: where it hangs free of the wall
    const V3 c = f.pos + V3{0,1.2f,0}; const float sc = f.rig.scale; auto clear = [&](V3 h, float len_) { for (float x : {-.35f, 0.f, .35f}) for (float z : {-.35f, 0.f, .35f}) if (city.ray(h + V3{x,-.25f,z}, {0,-1,0}, len_ + 1.7f * sc).box >= 0) return false; return true; }; // room for him to hang there
    if (inRoom >= 0) { const Room& k = rooms.r[inRoom]; at = {f.pos.x, k.o.y + k.size.y - .03f, f.pos.z}; rope = std::max(.35f, k.size.y - 2.25f * sc); pin = at; return true; }
    float best = 18; bool ok = false; for (V3 l : city.lampHeads) { float d = len(flat(l - f.pos)); if (d < best && l.y > f.pos.y + 3 && l.y < f.pos.y + 9 && city.sees(c, l - V3{0,.4f,0}) && clear(l - V3{0,.3f,0}, 1.1f)) { best = d; at = l - V3{0,.06f,0}; ok = true; } } if (ok) { rope = 1.5f; pin = at; return true; }
    best = 9; for (int i = 0; i < 12; i++) { V3 d = yawDir(i * PI / 6); Hit h = city.ray(c, d, best); if (h.box < 0 || fabsf(h.n.y) > .3f) continue; float top = 0; for (float y = 2; y <= 6.5f; y += .75f) { Hit u = city.ray(c + V3{0,y,0}, d, h.t + .6f); if (u.box < 0 || fabsf(u.t - h.t) > .5f) break; top = y; } if (top < 4.2f || !clear(h.p + h.n * .75f + V3{0,top,0}, top - 2.6f)) continue; best = h.t; pin = h.p + V3{0,top,0}; { const V3 e = c + V3{0,top,0}; city.skin(e, pin, 1.5f, .6f, pin); } at = h.p + h.n * .75f + V3{0,top,0}; rope = top - 3.0f + .4f; ok = true; } if (ok) return true;
    best = 24; for (int i = 0; i < 12; i++) { V3 d = yawDir(i * PI / 6); for (float r = 1; r < best; r += .5f) { V3 q = f.pos + d * r; if (city.floorAt(q + V3{0,.6f,0}) < f.pos.y - 5.5f) { if (!city.sees(c, q + V3{0,1.2f,0})) break; float a = r - .5f, b = r; for (int k = 0; k < 5; k++) { float m = (a + b) / 2; (city.floorAt(f.pos + d * m + V3{0,.6f,0}) < f.pos.y - 5.5f ? b : a) = m; } V3 lip = f.pos + d * a, out = f.pos + d * (b + .85f), c2 = {out.x, f.pos.y - 1.6f, out.z}; if (city.ray(c2, d, .8f).box >= 0 || !clear({out.x, f.pos.y - .1f, out.z}, 1.3f)) break; best = r; pin = {lip.x, std::max(city.floorAt(lip + V3{0,1.4f,0}), f.pos.y) + .04f, lip.z}; { V3 q; if (city.skin(pin + V3{0,1.2f,0}, pin, 1.2f, .2f, q)) pin = q; } at = {out.x, pin.y - .25f, out.z}; rope = 1.3f; ok = true; break; } } } return ok;
}
int Game::dazed(float r) const { // who can be strung up right now: down and dizzy, near, and not one of the big ones
    int b = -1; for (size_t i = 0; i < foes.size(); i++) { const Foe& f = foes[i]; if (f.dead || f.kind == FOE_DRONE || f.kind == FOE_NODE || isBoss(f.kind) || f.coming || f.stun <= .02f || (f.kind == FOE_BRUTE && f.hp > f.maxHp * .4f)) continue; float d = len(f.pos - p.pos); if (d < r && city.sees(p.pos + V3{0,1.3f,0}, f.pos + V3{0,1.3f,0})) { r = d; b = int(i); } } return b;
}
bool Game::stringUp(int i) {
    if (i < 0) return false; Foe& f = foes[size_t(i)]; V3 at, pin; float rope; if (!hookFor(f, at, pin, rope)) return false;
    p.yaw = yawOf(flat(f.pos - p.pos)); p.move = Move::Attack; p.combo = 0; p.stateT = 0; p.struck = true; p.target = i; p.vel = {}; p.rig.set(Anim::Yank);
    f.from = f.pos; f.vel = {}; killFoe(f); f.vel = {}; f.stuck = 0; f.hook = at; f.pin = pin; f.rope = rope; f.hung = .001f; f.sway = 0; f.swayV = rng.f(.55f, .95f) * (rng.f() < .5f ? 1 : -1); strung++; p.focusBar = std::min(100.f, p.focusBar + 18); hits++; hitT = 2.8f; addXp(8); sfx(S_SHOOT); sfx(S_LATCH, .9f, .8f);
    if (strung == 1) note("Strung up", "He'll keep until somebody comes for him"); return true;
}
void Game::stepHung(Foe& f, float dt) {
    f.hung += dt; f.flash = std::max(0.f, f.flash - dt * 5); f.swayV += (-f.sway * 9.f / std::max(f.rope + 1.2f, 1.f) * 1.6f - f.swayV * .35f) * dt; f.sway += f.swayV * dt; f.sway = clampf(f.sway, -.55f, .55f);
    Rig& r = f.rig; const float sc = r.scale, k = sat(f.hung / .55f), e = k * k * (3 - 2 * k); V3 side = yawDir(f.yaw + PI / 2), up = norm(V3{0,1,0} - side * f.sway * e), end = f.hook - up * (f.rope + 1.42f * sc); V3 q = mix3(f.from, end, e); q.y += sinf(e * PI) * .5f;
    f.pos = q; f.yaw += dt * .35f * sinf(f.hung * .7f); r.set(Anim::Bound); r.up = up; r.fwd = norm(yawDir(f.yaw) - up * dot(yawDir(f.yaw), up)); r.pos = q; r.update(dt, 0, 14);
    if (f.hung > 90 || (f.hung > 3 && len(f.pos - p.pos) > 130)) f.deadT = 7;
}
void Game::hurt(float dmg, V3 from) {
    if (p.invuln > 0 || p.move == Move::Down || p.move == Move::Zip) return; p.hp -= dmg * (easy ? .5f : 1) * (pad.remote ? .55f : 1); /* the remote has no dodge */ p.regen = 0; p.invuln = .5f; shakeLoad(.22f); p.changeT = 0; p.crouch = false; gfx.flash = .5f; gfx.flashCol = {.75f,.16f,.08f}; shake = std::max(shake, .6f); sfx(S_HURT); if (p.hp > 0) bark(p.hp < p.maxHp * .3f ? BK_LOW : BK_HURT, p.hp < p.maxHp * .3f ? .8f : .35f); V3 d = norm(flat(p.pos - from)); if (p.move != Move::Swing) { p.move = Move::Hurt; p.stateT = 0; p.vel = d * 6 + V3{0,3,0}; } if (inStage(ST_LOSE) && p.hp < 22) { p.hp = 22; lost = true; return; } if (p.hp <= 0) { p.hp = 0; p.move = Move::Down; p.stateT = 0; p.vel = d * 7 + V3{0,5,0}; slow = .8f; }
}
void Game::spawn(FoeKind k, V3 at) {
    Foe f; f.kind = k; float g = city.floorAt(at + V3{0,1,0}); f.pos = f.home = {at.x, g, at.z}; static const float hp[] = {42, 34, 46, 24, 120, 620, 860, 900, 130}, sc[] = {1.04f, 1, 1.08f, 1, 1.28f, 1.75f, 1.08f, 1.22f, 1.5f}; if (k == FOE_SHIELD) f.shield = 1; if (k == FOE_DRONE) { float up = inRoom >= 0 ? 1.7f : 4; f.pos.y += up; f.home.y += up; } /* low under a ceiling */ f.hp = f.maxHp = hp[k] * (1 + story * .028f); f.rig.scale = sc[k]; f.yaw = rng.f(-PI, PI); f.cool = rng.f(.6f, 2.2f); f.strafe = rng.f() < .5f ? 1 : -1; f.rig.pos = f.pos; f.rig.fwd = yawDir(f.yaw); f.duped = suitOff && cur < 0; foes.push_back(f); burst(f.pos + V3{0,1,0}, 8, AMBER, 3, .1f, .4f, true, 0);
}
// The street fights too: a hard knock into a wall leaves them hanging there in thread, and one of them thrown into another takes both down.
void Game::scenery(Foe& f, V3 before, V3 wall) {
    float s = len(flat(before)); if (f.dead || f.stuck > 0 || f.stun <= 0 || s < 9 || f.kind >= FOE_BRUTE) return;
    if (len(wall) > .5f && dot(before, wall) < -8) {
        f.hp -= 10 + std::min(s, 30.f); f.flash = 1; f.shield = 0; f.act = 0; f.vel = {}; f.stuck = 2.4f; f.tied = f.stun = 2.6f; f.yaw = yawOf(wall); V3 at = f.pos + V3{0,1.1f,0} - wall * .3f;
        sfx(S_SLAM, .8f, 1.2f); sfx(S_LATCH, .7f); shake = std::max(shake, .45f); hitStop = .05f; burst(at, 16, {.62f,.57f,.50f}, 6, .22f, .5f, false); burst(at, 10, {.92f,.94f,.96f}, 4, .08f, .6f, true, 1); p.focusBar = std::min(100.f, p.focusBar + 6); hits++; hitT = 2.8f;
        if (!wallTold) { wallTold = true; note("Stuck to the wall. Knock them into things."); } if (f.hp <= 0) killFoe(f); return; }
    for (Foe& o : foes) if (&o != &f && !o.dead && o.kind < FOE_BRUTE && o.stuck <= 0 && len(o.pos - f.pos) < 1.35f) {
        V3 d = norm(flat(before)); o.hp -= 14; f.hp -= 8; o.flash = f.flash = 1; o.shield = 0; o.act = 0; o.vel = d * (s * .7f) + V3{0,4.5f,0}; o.stun = 1.4f; o.air = true; f.vel = before * .25f + V3{0,2,0}; sfx(S_HEAVY, .8f, .9f); shake = std::max(shake, .35f); impact(o.pos + V3{0,1.1f,0}, .6f, {1.f,.90f,.72f}); hits++; hitT = 2.8f;
        if (o.hp <= 0) killFoe(o); if (f.hp <= 0) killFoe(f); return; }
}
void Game::stepFoes(float dt) {
    int busy = 0; for (Foe& f : foes) busy += !f.dead && f.act > 0; warn = 0;
    if (inRoom >= 0) { const Room& k = rooms.r[inRoom]; const float x = k.size.x / 2 - .5f, z = k.size.z / 2 - .5f; for (Foe& f : foes) if (!f.coming) { V3 q = f.pos - k.o; f.pos = k.o + V3{clampf(q.x, -x, x), clampf(q.y, 0, k.size.y - .5f), clampf(q.z, -z, z)}; } } // nobody leaves through a wall
    for (Foe& f : foes) {
        f.flash = std::max(0.f, f.flash - dt * 6); if (f.afloat > 0) f.afloat -= dt; /* whatever else it is doing */ V3 to = p.pos - f.pos; float d = len(flat(to)), sc = f.rig.scale; Rig& r = f.rig; bool ground = false; V3 wall{};
        if (f.coming && inRoom >= 0 && !f.dead) { // in through the street door, then to his place
            const Room& k = rooms.r[inRoom]; f.wait -= dt; f.act = 0; r.pos = f.pos; if (f.wait > 0) continue; V3 in = yawDir(k.inYaw), door = k.door + V3{0, f.to.y - k.o.y, 0}; const bool through = dot(f.pos - k.door, in) < -.12f; V3 go = flat((through ? door + in * .3f : f.to) - f.pos); float l = len(go);
            if ((!through && l < .35f) || f.wait < -4.5f) { f.coming = false; f.home = f.pos; f.cool = .7f + .4f * float(&f - &foes[0]); f.vel = {}; continue; }
            f.yaw = wrapPi(f.yaw + wrapPi(yawOf(go) - f.yaw) * damp(9, dt)); f.vel = norm(go) * 3.4f; f.pos += f.vel * dt; if (!through) collide(f.pos, f.vel, .40f * sc, f.kind == FOE_DRONE ? .5f : 1.75f * sc, &wall, &ground); if (f.kind != FOE_DRONE) f.pos.y = k.o.y;
            r.set(Anim::Walk); r.phase += dt * 2 * PI * 3.4f / 1.9f; r.fwd = yawDir(f.yaw); r.up = {0,1,0}; r.pos = f.pos; r.update(dt, 3.4f, 16); continue; }
        if (f.dead && f.hung > 0) { stepHung(f, dt); continue; }
        if (f.dead && f.kind == FOE_DRONE) { if (f.deadT == 0) burst(f.pos, 16, {.45f,.42f,.55f}, 7, .2f, .6f, false); f.deadT = 7; continue; }
        if (f.dead) { f.deadT += dt; f.vel.y -= 24 * dt; f.pos += f.vel * dt; collide(f.pos, f.vel, .4f, .6f, &wall, &ground); if (ground) f.vel = flat(f.vel) * (1 - 5 * dt); r.set(Anim::Down); r.up = norm(mix3({0,1,0}, -yawDir(f.yaw), ::sat(f.deadT * 4)) + V3{0,.02f,0}); r.fwd = f.deadT < .12f ? yawDir(f.yaw) : V3{0,1,0}; r.pos = f.pos - V3{0, .72f * sc * ::sat(f.deadT * 4), 0}; r.update(dt, 0); continue; }
        if (f.calm) { if (calmFoe(f, dt)) continue; }
        if (f.duped) stepDuped(f, dt);
        if (f.tied > 0) { f.tied -= dt; f.stun = std::max(f.stun, .1f); if (has(1, 1)) { f.hp -= 7 * dt; if (rng.f() < dt * 9) burst(f.pos + V3{0,1.1f,0}, 2, {.62f,.88f,1.f}, 4, .07f, .3f, true); if (f.hp <= 0) { killFoe(f); continue; } } }
        if (f.kind == FOE_NODE) { f.pos = f.home; f.vel = {}; f.stun = 0; f.tied = 0; f.t += dt; if (d > 14) f.t = std::min(f.t, 2.f); f.act = f.t > 3.2f; if (f.act) warn = 1; if (f.t > 4.2f) { f.t = 0; shots.push_back({f.pos + V3{0,.2f,0}, {}, 1.f, true, 1}); sfx(S_BEAM, .8f, .5f); } r.pos = f.pos; continue; }
        if (f.kind == FOE_DRONE && p.move == Move::Line && p.aboard && &f - &foes[0] == p.ride) { f.act = 0; f.stun = 0; r.pos = f.pos; continue; } // it goes where he takes it
        if (f.kind == FOE_DRONE) { // hovers, circles and shoots; a yank or a tie brings it down
            f.stun -= dt; f.cool -= dt; f.t += dt; V3 aim = p.pos + V3{0,1.1f,0} - f.pos; float ad = f.duped ? 99.f : len(aim); if (f.afloat > 0) { f.stun = std::max(f.stun, .2f); f.act = 0; f.vel *= 1 - 3 * dt; f.vel.y = (f.liftY - f.pos.y) * 4; } else if (f.stun > 0) { f.vel.y -= (f.tied > 0 ? 24.f : 8.f) * dt; f.vel *= 1 - 1.5f * dt; } else { V3 want = ad < 40 ? p.pos + yawDir(time * .5f * f.strafe + f.home.x) * (inRoom >= 0 ? 3.2f : 7) + V3{0,inRoom >= 0 ? 1.9f : 4.6f,0} : f.home; if (ad < 40 && fabsf(p.pos.y - f.home.y) > 22) want = f.home; f.vel += (norm(want - f.pos) * std::min(len(want - f.pos) * 2, 9.f) - f.vel) * damp(3, dt); f.air = false; if (ad < 40) f.yaw = yawOf(flat(aim)); if (f.act == 0 && f.cool <= 0 && ad < 24 && busy < 2 && city.sees(f.pos, p.pos + V3{0,1.1f,0})) { f.act = 1; f.t = 0; busy++; sfx(S_WARN, .4f, 1.4f); } if (f.act == 1 && f.t > .8f) { shots.push_back({f.pos, norm(aim) * 27, 2, false, 0}); sfx(S_BEAM, .6f, 1.3f); f.act = 0; f.cool = rng.f(1.6f, 3); } }
            f.pos += f.vel * dt; collide(f.pos, f.vel, .45f, .5f, &wall, &ground); r.pos = f.pos; continue; }
        f.stun -= dt; f.cool -= dt; f.t += dt; bool aware = d < 34 && fabsf(to.y) < 14 && !f.duped; V3 want{}; Anim an = Anim::Guard; float ph = r.phase + dt * 5; bool big = f.kind >= FOE_BRUTE;
        if (f.stun > 0) { an = Anim::Hurt; if (f.air || !ground) f.vel.y -= 22 * dt; }
        else {
            f.vel.y -= 24 * dt; if (aware) f.yaw = wrapPi(f.yaw + wrapPi(yawOf(flat(to)) - f.yaw) * damp(f.act ? 5 : 8, dt)); V3 dir = norm(flat(to)), side = cross({0,1,0}, dir) * float(f.strafe);
            if (f.act == 0 && aware && p.move != Move::Down) {
                float ring = f.kind == FOE_GUNNER ? 11 : big ? 2.6f * sc * .6f : (f.cool < .4f && busy < 2 ? 1.6f : 4.2f); float gap = d - ring; want = dir * clampf(gap, -1, 1) * (fabsf(gap) > .5f ? 4.6f : 0) + side * (big ? .5f : 1.5f);
                float reach = 2.1f * sc; bool level = fabsf(to.y) < 2.4f; if (f.cool <= 0 && busy < 2 && ((f.kind == FOE_GUNNER && d < 26 && city.sees(f.pos + V3{0,1.4f,0}, p.pos + V3{0,1.2f,0})) || (f.kind != FOE_GUNNER && d < reach && level))) { f.act = 1; f.t = 0; f.hitDone = false; busy++; sfx(S_WARN, .55f, big ? .7f : 1); }
                else if (f.kind == FOE_BOSS && f.cool <= 0 && d >= reach) { f.act = d > 9 && rng.f() < .5f ? 3 : 2; f.t = 0; f.hitDone = false; busy++; sfx(S_WARN, .7f, .5f); }
                else if (f.kind == FOE_GADFLY && f.cool <= 0 && d >= reach) { f.act = rng.f() < .5f ? 3 : 4; f.t = 0; f.hitDone = false; f.volley = 0; busy++; sfx(S_WARN, .7f, 1.5f); }
                else if (f.kind == FOE_WEAVER && f.cool <= 0 && d >= reach) { float q = rng.f(); f.act = d > 12 || q < .3f ? 5 : q < .65f ? 4 : 2; f.t = 0; f.hitDone = false; f.volley = 0; busy++; sfx(S_WARN, .7f, .7f); }
                if (rng.f() < dt * .3f) f.strafe = -f.strafe;
            } else if (!aware) { V3 h = flat(f.home - f.pos); if (len(h) > 1.5f) { want = norm(h) * 2; f.yaw = yawOf(h); } }
            if (f.act == 1) { // strike or shot, always announced
                float wind = f.kind == FOE_GUNNER ? .85f : big ? .75f : .52f; warn = std::max(warn, d < 14 ? 1.f : .5f);
                if (f.t < wind) { an = f.kind == FOE_GUNNER ? Anim::Aim : Anim::Windup; if (f.kind != FOE_GUNNER && d > 1.4f * sc) want = dir * 2.5f; }
                else { an = f.kind == FOE_GUNNER ? Anim::Aim : Anim::Punch2; ph = (f.t - wind) / .4f + .25f; if (!f.hitDone) { f.hitDone = true; if (f.kind == FOE_GUNNER) { V3 o = r.at(J_HAND_R), a = p.pos + V3{0,1.1f,0}; shots.push_back({o, norm(a - o) * 30, 2, false, 0}); sfx(S_BEAM, .7f); } else { f.vel += dir * 5; sfx(S_WHOOSH, .6f, .8f); if (d < 2.3f * sc && fabsf(to.y) < 2.2f) hurt(f.kind == FOE_BOSS ? 24 : big ? 18 : 10, f.pos); } } if (f.t > wind + .5f) { f.act = 0; f.cool = rng.f(1.1f, 2.6f); } }
            } else if (f.act == 2) { an = f.t < .8f ? Anim::Slam : Anim::Crouch; ph = f.t / .8f; warn = 1; if (f.t > .8f && !f.hitDone) { f.hitDone = true; shots.push_back({f.pos + V3{0,.2f,0}, {}, 1.1f, true, 1}); sfx(S_SLAM); shake = 1; burst(f.pos, 30, {.6f,.55f,.5f}, 9, .4f, .7f, false); } if (f.t > 1.7f) { f.act = 0; f.cool = rng.f(.9f, 1.8f); }
            } else if (f.act == 3) { an = f.t < .7f ? Anim::Windup : Anim::Run; warn = 1; if (f.t > .7f) { V3 q = yawDir(f.yaw); want = q * 19; if (!f.hitDone && d < 2.4f && fabsf(to.y) < 2.5f) { f.hitDone = true; hurt(26, f.pos); } } if (f.t > (f.kind == FOE_GADFLY ? 1.2f : 1.6f)) { f.act = 0; f.cool = f.kind == FOE_GADFLY ? .6f : 1.2f; }
            } else if (f.act == 4) { // rise and fire a short volley
                an = f.kind == FOE_WEAVER ? Anim::Slam : Anim::Aim; ph = 1; warn = 1; f.vel.y = f.t < 1.9f ? (f.home.y + 3.6f - f.pos.y) * 4 : -9; int n = f.kind == FOE_WEAVER ? 5 : 3; if (f.t > .7f + f.volley * (1.2f / n) && f.volley < n) { V3 o = f.pos + V3{0,1.2f,0}, a = p.pos + V3{0,1,0} + p.vel * .12f; f.volley++; shots.push_back({o, norm(a - o) * 29, 2, false, 0}); sfx(S_BEAM, .6f, 1.2f); } if (f.t > 2.2f) { f.act = 0; f.cool = rng.f(.8f, 1.5f); }
            } else if (f.act == 5) { // the Weaver reels himself across the roof
                an = Anim::Zip; if (f.t > .35f && !f.hitDone) { f.hitDone = true; burst(f.pos + V3{0,1,0}, 22, {.70f,.45f,1.f}, 7, .14f, .5f, true); V3 q = p.pos + yawDir(rng.f(-PI, PI)) * 3.6f; if (city.floorAt(q + V3{0,.5f,0}) > f.home.y - .8f) f.pos = {q.x, f.home.y + .1f, q.z}; else f.pos = f.home; f.vel = {}; burst(f.pos + V3{0,1,0}, 22, {.70f,.45f,1.f}, 7, .14f, .5f, true); sfx(S_ZIP, .8f, .6f); } if (f.t > .75f) { f.act = 0; f.cool = .15f; } }
            V3 h = flat(f.vel); V3 nh = h + (want - h) * damp(f.act == 1 && f.t > .5f ? 4 : 9, dt); V3 np = f.pos + nh * .35f; if (city.floorAt(np + V3{0,.5f,0}) < f.pos.y - 1.2f) nh = {}; f.vel = {nh.x, f.vel.y, nh.z}; // never step off a roof on its own
            if (an == Anim::Guard && len(nh) > 1) { an = len(nh) > 3.5f ? Anim::Run : Anim::Walk; ph = r.phase + dt * 2 * PI * len(nh) / (1.3f + .28f * len(nh)); } if (an == Anim::Guard && !aware) an = Anim::Idle;
        }
        for (Foe& o : foes) if (&o != &f && !o.dead) { V3 s = flat(f.pos - o.pos); float l = len(s); if (l < 1.3f && l > .01f) f.pos += s / l * (1.3f - l) * 4 * dt; }
        if (p.move != Move::Zip && p.move != Move::Swing && fabsf(p.pos.y - f.pos.y) < 1.7f * sc) { V3 s = flat(p.pos - f.pos); float l = len(s), room = .40f + .44f * sc; if (l < room) { V3 n = l > .02f ? s / l : yawDir(f.yaw), none{}; float push = (room - l) * damp(22, dt), me = sc > 1.3f ? .85f : .5f; p.pos += n * (push * me); f.pos -= n * (push * (1 - me)); collide(p.pos, none, .40f, 1.7f, nullptr, nullptr); } }
        if (f.stuck > 0) { f.stuck -= dt; f.vel = {}; } if (f.afloat > 0) { f.stun = std::max(f.stun, .2f); f.act = 0; f.air = true; f.vel.x *= 1 - 3 * dt; f.vel.z *= 1 - 3 * dt; f.vel.y = (f.liftY - f.pos.y) * 4; } V3 before = f.vel; f.pos += f.vel * dt; collide(f.pos, f.vel, .42f * sc, 1.75f * sc, &wall, &ground); scenery(f, before, wall); if (f.dead) continue; if (ground) { f.air = false; if (f.stun > 0) f.vel = f.vel * (1 - 4 * dt); }
        if (f.pos.y < f.home.y - 9) { if (isBoss(f.kind)) { f.pos = f.home + V3{0,.2f,0}; f.vel = {}; f.act = 0; f.cool = 1; } else { f.hp = 0; killFoe(f); continue; } }
        if (f.kind == FOE_GADFLY && inStage(ST_LOSE)) f.hp = std::max(f.hp, f.maxHp * .4f);
        r.set(an); r.phase = ph; r.pos = f.pos; r.fwd = yawDir(f.yaw); r.up = {0,1,0}; r.update(dt, len(flat(f.vel)), an == Anim::Punch2 ? 28 : an == Anim::Run || an == Anim::Walk ? 20 : 11);
    }
    foes.erase(std::remove_if(foes.begin(), foes.end(), [&](const Foe& f) { return f.dead && f.deadT > 6; }), foes.end());
    for (Shot& s : shots) { s.life -= dt; if (s.r < 0) { s.p += s.v * dt; for (Foe& f : foes) if (!f.dead && s.life > 0 && len(f.pos + V3{0, f.kind == FOE_DRONE ? 0 : .9f, 0} - s.p) < 1.4f) { if (f.calm && sneakStep() && f.alert <= .75f) { hushed(f); s.life = 0; sfx(S_LATCH); continue; } bool big = f.kind >= FOE_BRUTE; f.tied = f.kind == FOE_NODE ? 0.f : isBoss(f.kind) ? .9f : big ? 2.f : 4.5f; f.stun = f.tied; f.act = 0; f.shield = 0; f.vel = {}; s.life = 0; sfx(S_LATCH); } continue; } if (s.wave) { s.r += 15 * dt; float d = len(flat(p.pos - s.p)); if (fabsf(d - s.r) < .8f && p.pos.y < s.p.y + .9f && p.pos.y > s.p.y - 1.5f) hurt(18, s.p); } else { float l = len(s.v) * dt; if (city.ray(s.p, norm(s.v), l).box >= 0) { s.life = 0; burst(s.p, 6, AMBER, 4, .06f, .25f, true); } s.p += s.v * dt; if (len(p.pos + V3{0,1.f,0} - s.p) < .8f && p.invuln <= 0) { hurt(11, s.p - s.v); s.life = 0; } } }
    shots.erase(std::remove_if(shots.begin(), shots.end(), [](const Shot& s) { return s.life <= 0; }), shots.end());
}
// ---- Jobs
int Game::nearestAct(float r) { int b = -1; for (size_t i = 0; i < acts.size(); i++) { if (!ready(acts[i])) continue; V3 q = acts[i].at - p.pos; float d = hypotf(len(flat(q)), std::max(0.f, fabsf(q.y) - 2.6f)); if (d < r) { r = d; b = int(i); } } return b; } // a little above or below still counts
static std::vector<V3> makeLine(V3 a, int n, uint32_t seed, float reach) { // rings hang over the streets, so the line is swingable
    Rng g{seed * 7919u + 13}; std::vector<V3> out; float ang = g.f(-PI, PI); V3 q = a; int x = int(roundf(q.x / PITCH)), z = int(roundf(q.z / PITCH)); int dx = 0, dz = 0; (void)ang;
    for (int i = 0; i < n; i++) { int nx = x, nz = z, guard = 0; do { nx = x; nz = z; int d = g.i(4); if (i && g.f() < .55f) { nx += dx; nz += dz; } else { nx += d == 0 ? 1 : d == 1 ? -1 : 0; nz += d == 2 ? 1 : d == 3 ? -1 : 0; } } while ((abs(nx) > 4 || abs(nz) > 4 || (i && nx == x - dx && nz == z - dz)) && ++guard < 40);
        V3 from{x * PITCH, 0, z * PITCH}, to{nx * PITCH, 0, nz * PITCH}; dx = nx - x; dz = nz - z; x = nx; z = nz; out.push_back(mix3(from, to, .5f) + V3{0, g.f(22, 30 + reach), 0}); if (i % 2) out.push_back(to + V3{0, g.f(18, 28 + reach), 0}); }
    return out;
}
void Game::startAct(int i) {
    fetching = false; suitBack(); // jobs start in the suit: at a marker the button asks for it first, and starting over brings it back
    cur = i; lastAct = -1; stage = 0; wave = 0; timer = 0; limit = 0; path.clear(); pathAt = 0; hasGoal = false; slowT = 0; leaving = false; foes.clear(); shots.clear(); clearDevices(); leftOn = false; Activity& a = acts[i]; sfx(S_PICK); V3 c = a.at;
    if (a.kind == A_STORY || a.kind == A_CASE) { const Chapter& h = book(i); if (todPick < 0) gfx.timeIndex = h.tod; lines.clear(); lineT = 0; note(h.name, a.kind == A_CASE ? std::string("Side case") : "Chapter " + std::to_string(story + 1)); stageAt = 0; freshRooms(h, false); enterStage(); openScene(h.open, false);
    } else if (a.kind == A_DELIVERY) { Rng g{uint32_t(a.data * 991 + 7)}; goal = roofNear(c, 210 + a.data * 28, g.f(-PI, PI), 40); hasGoal = true; limit = 18 + len(goal - c) / 8.5f; objective = "Deliver to the " + a.name; for (char& ch : objective) (void)ch; note(a.name, "Delivery, paid in cash"); }
    else if (a.kind == A_RUN) { path = makeLine(c, 9 + a.data, uint32_t(a.data + 3), 10); for (V3& q : path) { // a ring hangs only where threads can carry him: lower it until enough walls are in reach
            auto holds = [&](V3 at) { int n = 0; for (int d = 0; d < 16; d++) for (float e : {.4f, .7f, 1.f}) { V3 u = yawDir(d * PI / 8) * cosf(e); u.y = sinf(e); Hit h = city.ray(at - V3{0,8,0}, u, 46, true); if (h.box >= 0 && h.t > 8 && h.p.y > at.y) n++; } return n; };
            const float low = city.floorAt(q) + 15; V3 best = q; int most = holds(q); for (V3 t = q; most < 6 && t.y > low;) { t.y = std::max(low, t.y - 2); int n = holds(t); if (n > most) { most = n; best = t; } } q = best; } limit = 40 + path.size() * 16.f; objective = "Ride through every ring"; note(a.name, "Ring run"); }
    else { objective = "Shut down the Sentries"; note(a.name, "Apex post"); wave = 1; static const char* w1[] = {"ggg","ggr","ggsd","gsrd","gssr","ggsrd"}; squad(w1[a.data % 6], c); }
}
void Game::finishAct(bool ok, const std::string& why) {
    if (cur < 0) return; fetching = false; clearSet(); foes.erase(std::remove_if(foes.begin(), foes.end(), [](const Foe& f) { return f.calm; }), foes.end()); lastAct = ok ? -1 : cur; Activity& a = acts[cur]; for (Foe& f : foes) if (!f.dead) { f.dead = true; f.deadT = 5; } shots.clear(); clearDevices(); courierOn = false; hasGoal = false; path.clear(); if (heldNow() && ok) picks[7] = 1; extras.clear(); walkIn = -1; heldT = 0; dressed = false; cur = -1; objective.clear(); ghostT = -1; noPower = false; askRight = false; gfx.power = 1; if (ok) leaving = false;
    if (!ok) { leaving = false; leaveRoom(true); note("Job failed", why); sfx(S_FAIL); return; } sfx(S_DONE);
    if (a.kind == A_STORY) { const Chapter& h = CHAPTERS[story]; addXp(200 + story * 36); note("Chapter done", h.name); openScene(h.close, true); }
    else if (a.kind == A_CASE) { const bool first = !a.done; if (first) points++; a.done = true; a.best = 1; addXp(first ? 260 : 80); note("Case closed", first ? a.name + ", and a workbench point" : a.name); openScene(CASES[size_t(a.data)].c.close, false); }
    else { int sec = std::max(1, int(timer)); bool best = !a.done || sec < a.best; if (best) a.best = sec; char t[64]; snprintf(t, 64, best ? "%d:%02d, your best time" : "%d:%02d", sec / 60, sec % 60); note("Job done", t); addXp(a.done ? 60 : 140); a.done = true; }
    saveDirty = true;
}
void Game::restartAct() { // from the top, as if it had never been started
    const int i = cur >= 0 ? cur : lastAct; if (i < 0) return; if (cur >= 0) finishAct(false, ""); leaveRoom(true); foes.clear(); shots.clear(); lines.clear(); lineT = 0; voiceStop(); toastT = 0;
    if (acts[size_t(i)].kind == A_CASE || (acts[size_t(i)].kind == A_STORY && story < int(CHAPTERS.size()))) for (const Stage& s : book(i).stages) {
        if (s.kind == ST_CHOICE) { int& k = picks[size_t(s.a)]; if (int(s.a) == 0 && k == 1 && points > 0) points--; k = 0; if (int(s.a) == 6) picks[7] = 0; } }
    if (acts[size_t(i)].kind == A_STORY || acts[size_t(i)].kind == A_CASE) freshRooms(book(i), true);
    reset(acts[size_t(i)].at); lastSafe = p.pos; p.hp = p.maxHp; camInit = false; screen = Screen::Play; p.released = false; p.charge = 0; saveDirty = true; startAct(i);
}
void Game::stepActs(float dt) {
    acts[0].at = storySpot(story); acts[0].name = story < STORIES ? CHAPTERS[story].name : "";
    for (size_t i = 0; i < kitePos.size(); i++) if (!kites[i] && len(kitePos[i] - p.pos - V3{0,1,0}) < 2.6f) { kites[i] = 1; kitesGot++; if (kitesGot % 5 == 0) points++; note("Lost spool", std::to_string(kitesGot) + " of " + std::to_string(kitePos.size()) + (kitesGot % 5 ? "" : ", and a workbench point")); sfx(S_PICK); bark(BK_KITE, .7f); burst(kitePos[i], 16, {.9f,.4f,.25f}, 4, .1f, .6f, true); addXp(25); }
    if (cur < 0) { if (tut >= 4 && p.move == Move::Ground) { int n = nearestAct(2.6f); if (use != U_NONE) n = -1; if (n >= 0 && (hit(&Pad::y) || (pad.remote && p.stateT > 1.2f && hit(&Pad::x)))) { if (suitOff) { note("You need the suit for this", pad.remote ? "Fetch it, or ask for the spare in the pause menu" : "Fetch it, or hold R3 for the spare"); sfx(S_UI, .5f, .6f); } else startAct(n); } } return; }
    Activity& a = acts[cur]; timer += dt; if (limit > 0 && timer > limit && !inStage(ST_LATE) && !(stageNow() && (isSet(stageNow()->kind) || isJob(stageNow()->kind)))) { finishAct(false, "Out of time."); return; } if (hit(&Pad::down) && timer > 1 && inRoom < 0) { finishAct(false, "You called it off."); return; }
    bool there = hasGoal && len(flat(goal - p.pos)) < 6.5f && fabsf(p.pos.y - goal.y) < 4;
    auto rings = [&] { if (pathAt < int(path.size()) && len(p.pos + V3{0,1,0} - path[pathAt]) < 9.f) { pathAt++; sfx(S_RING, .9f, 1 + pathAt % 5 * .06f); p.focusBar = std::min(100.f, p.focusBar + 3); burst(path[pathAt - 1], 14, MINT, 8, .12f, .5f, true, 0); } return pathAt >= int(path.size()); };
    if (a.kind == A_RUN) { if (rings()) finishAct(true); return; } if (a.kind == A_DELIVERY) { if (there) finishAct(true); return; }
    if (a.kind == A_POST) { if (alive() == 0) { if (wave == 1) { wave = 2; static const char* w2[] = {"gsr","bg","bgr","bsd","bbr","bbsd"}; squad(w2[a.data % 6], a.at); } else finishAct(true); } if (len(p.pos - a.at) > 110) finishAct(false, "You left the post."); return; }
    const Chapter& ch = book(cur); const Stage& st = ch.stages[stageAt]; bool next = false;
    if (screen != Screen::Play || leaving || fetching || doorT > 0) return; ghostDt = dt;
    switch (st.kind) {
    case ST_GO: case ST_STREET: case ST_TOWER: case ST_MARK: next = there; break;
    case ST_CHOICE: next = chose; break;
    case ST_HUNT: case ST_SNEAK: case ST_TAIL: case ST_RUNAWAY: case ST_CARRY: case ST_RESCUE: { const int was = tries; next = stepSet(st, dt); if (tries != was) return; if (next) clearSet(); break; }
    case ST_FIGHT: next = alive() == 0; if (len(p.pos - goal) > 120) finishAct(false, "You left the fight."); break;
    case ST_RINGS: case ST_TRAIL: next = rings(); break;
    case ST_HANG: { int n = strung - strungWas; next = n >= int(st.a); objective = std::string(st.goal) + ": " + std::to_string(std::min(n, int(st.a))) + " of " + std::to_string(int(st.a)); if (next) for (Foe& f : foes) if (!f.dead) f.act = 0; if (!next && alive() == 0) squad("gg", goal); if (len(p.pos - goal) > 120) finishAct(false, "You left the fight."); break; } // more turn up until enough are hanging
    case ST_SCENE: if (walkIn == -2) { walkT += dt; if (extras.empty() || walkT > 14) { walkIn = -1; openScene(st.talk, false); } } else if (walkIn >= 0) { walkT += dt; bool here = walkT > 9; for (const Extra& e : extras) if (e.who == walkIn && e.way.empty()) here = true; if (here && arriveT < 0) { for (Extra& e : extras) if (e.who == walkIn) e.way.clear(); walkIn = -1; openScene(st.talk, false); } } else next = true; break;
    case ST_CHANGE: next = dressed; break;
    case ST_ENTER: next = inRoom == int(st.a) && doorT <= 0; break;
    case ST_LOSE: next = lost || timer > 45; if (next) { lines.clear(); lineT = 0; foes.clear(); shots.clear(); p.hp = std::min(p.hp, 30.f); shake = 1; sfx(S_SLAM); sfx(S_BEAM, 1, .4f); p.move = Move::Hurt; p.stateT = 0; p.vel = -yawDir(p.yaw) * 9 + V3{0,8,0}; say("Gadfly", "Stay down. It's cheaper for everyone."); say("Alex", "Okay. Okay! New plan: leave."); } break;
    case ST_LATE: next = timer > limit; if (next) { gfx.flash = .8f; gfx.flashCol = {.02f,.02f,.05f}; shake = .9f; sfx(S_SLAM, 1, .45f); sfx(S_FAIL, .7f, .6f); } break;
    case ST_ROOM: next = stepSearchStage(); break;
    case ST_DROP: case ST_HIDE: case ST_CREEP: case ST_MINGLE: case ST_COAX: case ST_RIG: case ST_GAME: case ST_TRAY: case ST_SWEEP: case ST_WIRES: case ST_FREEZE: case ST_ESCAPE: case ST_GUARD: { const int was = tries; next = stepJob(st, dt); if (tries != was) return; if (next) job = Job(); break; }
    case ST_FALL: {
        fallT += dt; if (fallT < 100) { gfx.power = std::max(0.f, gfx.power - dt * 2); static const float WAKE = 5.2f; if (fallT > 3.4f && fallT - dt <= 3.4f) { say("A voice below", "Hey! HEY! Somebody help him!"); sfx(S_WARN, .5f, 1.6f); }
                bool now = fallT > WAKE && (pad.r2 || pad.a); objective = fallT > WAKE ? "Fire a thread" : ""; if (now || fallT > 8.6f || (fallT > WAKE && p.pos.y < 46)) { noPower = false; p.released = true; p.vel += yawDir(camYaw) * 12; startSwing(); if (V3 to; p.move != Move::Swing && farWall(to)) { V3 f = yawDir(camYaw); p.anchor = to; p.arm = dot(to - p.pos, yawRight(camYaw)) > 0; p.bent = false; p.reach = len(to - p.pos); p.pivot = p.pos + f * 22 + V3{0,38,0}; p.rope = p.ropeMax = len(p.pivot - p.pos - V3{0,1.2f,0}); p.line = 0; p.move = Move::Swing; p.stateT = 0; } fallT = 100; objective = "Come down safely"; slow = 1.1f; shake = .5f; lines.clear(); lineT = 0; sfx(S_SHOOT, 1, .8f); sfx(S_DONE); say("Alex", "That one was mine."); } }
        else { gfx.power = std::min(1.f, gfx.power + dt * .7f); next = fallT > 109 || (fallT > 103 && p.move == Move::Ground); } break; }
    case ST_CHASE: { V3 to = path[std::min(pathAt, int(path.size()) - 1)] - courierPos; float d = len(p.pos - courierPos), v = clampf(30 - (d - 18) * .45f, 12, 32); courierPos += norm(to) * v * dt; if (len(to) < 6) pathAt = (pathAt + 1) % int(path.size()); if (d < 28) courierT += dt; slowT = d > 100 ? slowT + dt : 0; objective = "Stay close to the drone: " + std::to_string(int(std::min(courierT / st.a, 1.f) * 100)) + "%"; if (courierT > st.a) { burst(courierPos, 30, AMBER, 9, .12f, .8f, true); courierOn = false; next = true; } else if (slowT > 9) finishAct(false, "The drone got away."); break; }
    case ST_BOSS: { float h = 0; for (Foe& f : foes) if (isBoss(f.kind) && !f.dead) h = f.hp / f.maxHp; int w0 = wave; if (wave == 0 && h < .66f) wave = 1; if (wave == 1 && h < .33f) wave = 2; if (wave != w0 && h > 0) bossLines(); next = h <= 0; break; }
    }
    if (cur < 0) return; if (next) { stageAt++; if (stageAt >= int(ch.stages.size())) finishAct(true); else { sfx(S_RING); enterStage(); } }
}
static V3 kerbNear(V3 c) { float x = floorf(c.x / PITCH) * PITCH + STREET / 2 + 3, z = floorf(c.z / PITCH) * PITCH + STREET / 2 + 3; return {clampf(x, -HALF + 14, HALF - 70), .18f, clampf(z, -HALF + 14, HALF - 70)}; }
void Game::enterStage() {
    const Stage& s = book(cur).stages[stageAt]; const bool fetched = fetching && !suitOff && fetchIn < 0; if (fetched) goal = fetchGoal; fetching = false;
    if (suitOff && needsSuit(s) && (inRoom < 0 || suitRoom == inRoom || ((s.kind == ST_FIGHT || s.kind == ST_GUARD) && s.b < .5f))) { // the step waits until he has it on again
        fetching = true; fetchIn = inRoom; fetchAt = p.pos; { const float g = city.floorAt(p.pos + V3{0,.5f,0}); if (g > -1) fetchAt.y = g; } fetchGoal = goal; hasGoal = false; limit = 0; path.clear(); clearSet(); foes.clear(); shots.clear(); if (inRoom >= 0 && !pileHere() && spareT <= 0) spareT = 15; return; }
    if (inRoom >= 0 && !(s.kind == ST_SCENE || s.kind == ST_CHOICE || placeOf(s) == inRoom || ((s.kind == ST_FIGHT || s.kind == ST_GUARD) && s.b < .5f))) { leaving = true; hasGoal = false; objective = "Go outside"; limit = 0; path.clear(); return; } objective = s.goal; hasGoal = false; limit = s.limit; timer = 0; wave = 0; pathAt = 0; path.clear(); V3 from = fetched ? fetchAt : stageAt ? p.pos : acts[size_t(cur)].at;
    clearSet(); switch (s.kind) {
    case ST_HUNT: case ST_SNEAK: case ST_TAIL: case ST_RUNAWAY: case ST_CARRY: case ST_RESCUE: setTotal = 0; slowT = 0; enterSet(s, from); break;
    case ST_GO: goal = roofNear(from, s.a, s.b, 45); hasGoal = true; break;
    case ST_FIGHT: if (stageAt == 0 || len(goal - p.pos) > 30) goal = p.pos; squad(s.eased && picked(s.pick) ? s.eased : s.foes, goal); if (memorial() && inRoom < 0) takeHostages(); if (inRoom >= 0 && inRoom != PL_COLD) arrive(); break;
    case ST_HANG: if (stageAt == 0 || len(goal - p.pos) > 30) goal = p.pos; strungWas = strung; squad(s.foes, goal); break;
    case ST_MARK: goal = city.landmarks[size_t(s.a)]; hasGoal = true; break;
    case ST_CHOICE: chose = false; foes.clear(); shots.clear(); clearDevices(); lines.clear(); lineT = 0; p.vel = {}; screen = Screen::Choose; askPick = 0; lookT = 0; askRight = false; sfx(S_WARN, .3f, .6f); break;
    case ST_RINGS: path = makeLine(from, int(s.a), uint32_t(s.b), 12); break;
    case ST_CHASE: path = makeLine(from, 40, uint32_t(s.b), 8); courierOn = true; courierPos = from + V3{0,5,0}; courierT = 0; break;
    case ST_STREET: goal = kerbNear(from + yawDir(s.a * 2.1f) * (s.a > 1.5f ? 110.f : 70.f)); hasGoal = true; break;
    case ST_TOWER: goal = city.spireRoof; hasGoal = true; break;
    case ST_BOSS: case ST_LOSE: { if (s.a > 0) goal = city.spireRoof; else if (stageAt == 0 || len(goal - p.pos) > 25) goal = lastSafe; lost = false; V3 at = goal; float bd = -1; for (int k = 0; k < 12; k++) { V3 q = goal + yawDir(k * PI / 6) * 5.5f; if (fabsf(city.floorAt(q + V3{0,.6f,0}) - goal.y) < .5f && len(q - p.pos) > bd) { bd = len(q - p.pos); at = q; } } squad(s.foes, at - yawDir(.4f) * 4.2f); foes.back().cool = 1.4f; if (s.kind == ST_BOSS && s.foes[0] == 'G' && picked(31)) foes.back().hp *= .72f; if (s.foes[0] == 'W' && picked(82)) foes.back().hp *= .88f; break; } /* his spare armour was smashed */
    case ST_TRAIL: { V3 q = from; float ang = s.b; for (int i = 0; i < int(s.a); i++) { V3 n = roofNear(q, 88, ang, 45); path.push_back(n + V3{0,1.4f,0}); q = n; ang += (i & 1 ? .8f : -.7f); } break; }
    case ST_LATE: goal = roofNear(from, s.a, yawOf(flat(-from)), 45); hasGoal = true; break;
    case ST_DROP: case ST_HIDE: case ST_CREEP: case ST_MINGLE: case ST_COAX: case ST_RIG: case ST_GAME: case ST_TRAY: case ST_SWEEP: case ST_WIRES: case ST_FREEZE: case ST_ESCAPE: case ST_GUARD: enterJob(s, from); break;
    case ST_ROOM: job = Job(); quietT = 0; askRight = false; for (char& c : codeTry) c = 0; if (inRoom != int(s.a)) { goal = city.doors[int(s.a)].at; hasGoal = true; } break;
    case ST_CHANGE: case ST_ENTER: if (inRoom != int(s.a)) { goal = city.doors[int(s.a)].at; hasGoal = true; } break;
    case ST_SCENE: foes.clear(); shots.clear(); lines.clear(); lineT = 0; if (s.b > 1 && inRoom >= 0) { walkIn = -2; walkT = 0; } else if (s.b > 0 && inRoom >= 0) { walkIn = s.talk[0].who; walkT = 0; const Room& k = rooms.r[inRoom]; addExtra(walkIn, k.door - yawDir(k.inYaw) * 1.4f, k.inYaw); V3 at = k.talk + yawDir(k.talkYaw) * 1.9f; extras.back().way = {k.door + yawDir(k.inYaw) * .3f, {k.door.x, k.o.y, at.z}, at}; extras.back().wait = .5f; arriveT = 0; arriveEnd = 2.4f; p.vel = {}; } else openScene(s.talk, false); break; // whoever it is comes in first
    case ST_FALL: { V3 d = yawDir(.9f); foes.clear(); shots.clear(); p.pos = city.spireRoof + d * 40 + V3{0,2,0}; p.vel = d * 5; p.move = Move::Air; p.airT = 1; p.stateT = 0; p.diving = p.flipping = false; p.yaw = camYaw = .9f; camPitch = .55f; camInit = false; noPower = true; fallT = 0; toastT = 0; break; }
    }
}
void Game::bossLines() { // each boss changes the fight twice
    char k = stageNow()->foes[0]; if (k == 'X') { squad(wave == 1 ? "dd" : "gsd", goal); say("Glitch", wave == 1 ? "No fair! Drones! Drones!" : "Do you know how long this took to compile?"); if (wave == 2) say("Alex", "Turn it off and on again."); }
    if (k == 'G') { for (Foe& f : foes) if (f.kind == FOE_GADFLY) f.cool = 0; say(wave == 1 ? "Gadfly" : "Alex", wave == 1 ? "You've been practising." : "I've been losing. It's very educational."); }
    if (k == 'W') { squad(wave == 1 ? "ggr" : "ssd", goal); say("The Weaver", wave == 1 ? "I can feel you decide to move before you move." : "I made you so I would not be the only one."); if (wave == 2) say("Alex", "Then you should've just said hello."); }
}
// ---- Story scenes
void Game::openScene(const std::vector<Beat>& b, bool end) {
    scene = &b; for (const Beat& q : b) if (q.pick) { heard.clear(); for (const Beat& k : b) if (picked(k.pick)) heard.push_back(k); scene = &heard; break; } if (scene->empty()) { scene = nullptr; if (!end) return; } beat = 0; beatT = 0; beatSaid = -1; sceneEnd = end; screen = Screen::Scene; onAir = 0; p.rig.ropeArm[0] = p.rig.ropeArm[1] = guest.ropeArm[0] = guest.ropeArm[1] = false; shots.clear(); clearDevices(); if (end) foes.clear(); sceneAt = p.pos; p.vel = {}; if (p.move != Move::Ground) { float g = city.floorAt(p.pos); if (g > -1) p.pos.y = g; p.move = Move::Ground; } if (inRoom >= 0) { p.pos = rooms.r[inRoom].talk; p.yaw = rooms.r[inRoom].talkYaw; } sceneAt = p.pos; guestWho = 0; for (const Beat& q : *scene) if (q.who != C_ALEX && !q.radio) guestWho = q.who; guest.scale = guestWho == C_JUNIE ? .68f : guestWho == C_WEAVER ? 1.12f : 1; lost = false; gfx.power = 1; p.flipping = p.diving = false; p.rig.flip = 0; p.zipPerch = false; if (inRoom >= 0 || (cur >= 0 && book(cur).stages[0].kind == ST_FIGHT)) return;
    float best = -1; for (int k = 0; k < 8; k++) { float y = p.yaw + k * PI / 4; V3 q = p.pos + yawDir(y) * 2.1f; float c = city.ray(p.pos + V3{0,1.2f,0}, yawDir(y), 9).t - fabsf(city.floorAt(q + V3{0,.4f,0}) - p.pos.y) * 20; if (c > best) { best = c; p.yaw = y; } }
}
void Game::hangTails() { V3 b = -yawDir(p.yaw), x = yawRight(p.yaw); for (int k = 0; k < 2; k++) for (int i = 0; i < 9; i++) { scarf[k][i] = p.pos + V3{0, 1.42f - i * .10f, 0} + b * (.12f + i * .02f) + x * (k ? .05f : -.05f); scarfV[k][i] = {}; } }
void Game::stepTails(float dt, float s) { // two loose tails of thread that trail behind him
    float sd = std::min(dt, .033f); V3 back = -p.rig.world[J_CHEST].dir({0,0,1}); for (int k = 0; k < 2; k++) { V3 root = p.rig.at(J_CHEST, {k ? .05f : -.05f, .24f, -.10f}); scarf[k][0] = root; for (int i = 1; i < 9; i++) { V3& v = scarfV[k][i]; V3 wind = back * 1.5f + V3{sinf(time * 5 + i * .8f + k) * 2.4f, sinf(time * 7.3f + i + k * 2) * 1.4f, cosf(time * 4.4f + i * .7f) * 2.4f} * (.3f + s * .03f); v += (V3{0,-9,0} + wind * 2.f) * sd; v *= 1 - std::min(.9f, 4.5f * sd); V3 old = scarf[k][i]; V3 q = old + v * sd; V3 d = q - scarf[k][i - 1]; float l = len(d); if (l > .105f) q = scarf[k][i - 1] + d * (.105f / l); if (sd > .0001f) v = mix3(v, (q - old) / sd, .5f); if (len(v) > 60) v = norm(v) * 60; scarf[k][i] = q; } }
}
void Game::stepScene(float dt) {
    if (beat == 0 && beatT == 0) hangTails();
    beatT += dt; const Beat& b = (*scene)[beat]; if (beatSaid != beat) { beatSaid = beat; beatLen = voice(CAST_NAME[b.who], b.text, !b.radio ? V_PLAIN : b.who == C_VOSS ? V_PUBLIC : V_RADIO); if (beatLen <= 0) voiceStop(); } const bool talks = beatLen <= 0 || beatT < beatLen; V3 up{0,1,0}, f = yawDir(p.yaw), side = cross(up, f); Rig& w = p.rig; w.pos = sceneAt; w.up = up; w.fwd = guestWho ? f : norm(f + side * .3f); bool me = b.who == C_ALEX; w.set(me && talks && b.shot != 2 ? Anim::Talk : Anim::Idle); w.phase += dt * 4; w.update(dt, 0);
    guest.pos = sceneAt + f * 1.9f; guest.pos.y = std::max(city.floorAt(guest.pos + V3{0,.4f,0}), sceneAt.y - .3f); guest.fwd = -f; guest.up = up; guest.set(!me && talks && !b.radio && b.shot != 2 ? Anim::Talk : Anim::Idle); guest.phase += dt * 4; guest.update(dt, 0);
    bool her = !me && !b.radio; V3 mid = sceneAt + f * (guestWho ? .95f : 0) + V3{0,1.4f,0}, eye, at; float drift = beatT * .05f, s = beat & 1 ? -1.f : 1.f;
    auto frame = [&](float s) {
    if (b.shot == 0) { eye = mid + side * (3.9f - drift) * s - f * .6f + V3{0,.45f,0}; at = mid + V3{0,-.05f,0}; } else if (b.shot == 2) { V3 who = her ? guest.pos : sceneAt, d = her ? -f : f; float tall = her ? guest.scale : 1.f; eye = who + d * (guestWho ? 1.75f : 2.1f) + side * ((guestWho ? 1.45f : 1.2f) * s) + V3{0,.40f,0}; at = who + V3{0,1.45f * tall,0}; } else { V3 h = (her ? guest.pos : sceneAt) + V3{0,1.58f * (her ? guest.scale : 1.f),0}, d = her ? -f : f; eye = h + d * (1.55f - drift * .5f) + side * (.75f * s) + V3{0,.03f,0}; at = h + side * (-.30f * s); }
    float full = len(eye - mid); Hit h = city.ray(mid, norm(eye - mid), full + .2f); if (h.box >= 0) eye = mid + norm(eye - mid) * std::max(.8f, h.t - .3f); return len(eye - mid) / full; };
    { float room = frame(s); if (room < .7f && frame(-s) > room) s = -s; else frame(s); } // a wall in the way: film from the other side
    Camera& c = gfx.cam; c.eye = eye; c.at = at; c.up = norm(up + side * (.05f * s)); c.fov = b.shot == 1 ? .72f : .85f; gfx.blur = 0; stepTails(dt, 0);
    onAir = b.radio && (b.who == C_VOSS || b.who == C_GLITCH) ? int(b.who) : 0; if (onAir) { // seen on the city's screens: a studio shot, lit from the front
        float y = yawOf(flat(norm(TIMES[gfx.timeIndex].sun))) + .5f; V3 q = sceneAt + V3{0, 320, 0}, d = yawDir(y), x = cross(up, d); tv.pos = q; tv.up = up; tv.fwd = d; tv.set(Anim::Talk); tv.phase += dt * 4; tv.update(dt, 0); c.eye = q + d * (1.42f - drift * .3f) + x * .14f + V3{0,1.60f,0}; c.at = q + V3{0,1.53f,0}; c.up = up; c.fov = .62f; }
    const bool aloud = gVoiceVol > .01f && voiced(CAST_NAME[(*scene)[0].who], (*scene)[0].text); // with voices on, a scene plays by itself
    if (hurry && hit(&Pad::a) && beatT > .18f) { beat++; beatT = 0; } else if (beatT > (aloud ? beatLen > 0 ? std::max(beatLen + .45f, 1.1f) : 1.9f : std::max(2.2f, 1.2f + .058f * float(strlen(b.text))))) { beat++; beatT = 0; } // scenes play through; with the voices off, long enough to read
    if (beat >= int(scene->size())) { bool end = sceneEnd; scene = nullptr; voiceStop(); screen = Screen::Play; camInit = false; camYaw = p.yaw; p.released = false; p.charge = 0; p.invuln = 1; if (end) { story++; saveDirty = true; if (story < STORIES) { if (todPick < 0) gfx.timeIndex = CHAPTERS[story].tod; } else { screen = Screen::Credits; credit = 0; credT = 0; toastT = 0; } } }
}
void Game::stepCredits(float dt) { // the title, the file, the voice, the last card
    static const float LEN[] = {7, 13, 6.5f, 5}; float before = credT; credT += dt; if (credit == 2) for (int i = 0; i < 2; i++) { float t = i ? 2.6f : .7f; if (before < t && credT >= t) voice("Someone", LAST_WORDS[i], V_TAPE); } if (credit == 1) for (int i = 0; i < 7; i++) if (before < .8f + i * 1.1f && credT >= .8f + i * 1.1f) sfx(S_UI, .8f, i == 5 ? .5f : 1);
    if (credT > LEN[credit] || (hurry && credT > 1 && hit(&Pad::a))) { credit++; credT = 0; if (credit > 3) { credit = 3; screen = Screen::Play; camInit = false; p.released = false; p.charge = 0; save(); note("The city is still yours", "Jobs, spools and Sentries are all out there"); } }
}
// ---- Roaming: updrafts, landmarks and trouble in the streets
void Game::stepRoam(float dt) {
    if (inRoom >= 0) { trouble = false; troubleT = std::max(troubleT, 15.f); return; }
    for (V3 v : vents) { V3 d = p.pos - v; if (len(flat(d)) < 1.7f && d.y > -.5f && d.y < 7 && p.move != Move::Zip && p.vel.y < 14) { p.vel.y = 29; p.move = Move::Air; p.airT = .1f; p.stateT = 0; p.flipping = true; p.roll = 0; p.charge = 0; sfx(S_ZIP, .8f, .7f); } }
    for (size_t i = 0; i < cards.size(); i++) if (!cards[i] && len(p.pos - city.landmarks[i]) < 5.5f && p.move == Move::Ground) { cards[i] = 1; int n = 0; for (uint8_t c : cards) n += c; note(LANDMARKS[i].name, LANDMARKS[i].text); toastT = 5; sfx(S_DONE, .8f); addXp(80); (void)n; }
    if (hunt.on) troubleT = std::max(troubleT, 20.f); // one thing at a time
    if (tut < 4 || cur >= 0) { if (trouble) { trouble = false; if (cur < 0) foes.clear(); } troubleT = std::max(troubleT, 12.f); return; }
    if (!trouble) { if ((troubleT -= dt) > 0) return; V3 c = kerbNear(p.pos + yawDir(rng.f(-PI, PI)) * rng.f(90, 160)); if (len(flat(c - p.pos)) < 50) return; static const char* where[] = {"Canal Street","Pell Street","Copper Row","Lantern Street","Foundry Lane","Ninth Avenue"}, *who_[] = {"ggg","ggr","gsg","gsrd","bgg","bsdr"}; trouble = true; troubleAt = c; troubleName = where[rng.i(6)]; foes.clear(); squad(who_[std::min(5, rng.i(2 + std::min(4, level / 2)))], c + V3{1.5f,0,1.5f}); sfx(S_WARN, .5f, .8f); note("Sentries on " + troubleName, "Help out, or keep moving"); }
    else if (alive() == 0) { trouble = false; troubleT = rng.f(35, 65); troubles++; for (Walker& w : walkers) if (len(w.pos - p.pos) < 30) { wonT = 0; bark(BK_THANKS, .7f, &w.pos); break; } note(troubleName + " is clear", bestHits > 5 ? "Best combo " + std::to_string(bestHits) : ""); addXp(70); sfx(S_DONE, .8f); p.focusBar = std::min(100.f, p.focusBar + 15); }
    else if (len(p.pos - troubleAt) > 270) { trouble = false; troubleT = 30; foes.clear(); }
}
void Game::stepTutorial(float dt) { // the launch is explained once the basics are done
    (void)dt; if (tut >= 4) return; if (tut == 0) { slowT += len(flat(p.vel)) * dt; if (slowT > 10) { tut = 1; tutCount = 0; sfx(S_RING); } }
    else if (tut == 1 && tutCount > 0) { tut = 2; tutCount = 0; sfx(S_RING); } else if (tut == 2 && tutCount >= 4) { tut = 3; tutCount = 0; sfx(S_RING); } else if (tut == 3 && tutCount > 0) { tut = 4; slowT = 0; sfx(S_DONE); note("Now launch yourself", pad.remote ? "Follow the amber light" : "Hold R2 and L2 on a roof, then let go. It needs firm ground"); toastT = 8; say("Alex", "So I can do that now. Good. Terrifying. Good."); say("Priya", "Alex? Is that you on the roof opposite? Get to the amber light and call me."); }
}
void Game::stepWorld(float dt) {
    bool frozen = cur >= 0 && story >= CH_LOOM && story < STORIES; for (Car& c : cars) { float dir = c.speed > 0 ? 1 : -1, want = frozen ? 0.f : fabsf(c.speed), x = c.t + dir * 6, m = fabsf(x / PITCH - roundf(x / PITCH)) * PITCH; bool red = fmodf(time + (c.axis ? 9 : 0), 18) > 8.2f, toward = (roundf(x / PITCH) * PITCH - x) * dir > 0; if (red && toward && m > 11 && m < 20) want = 0;
        for (Car& o : cars) if (&o != &c && o.axis == c.axis && o.lane == c.lane && (o.speed > 0) == (c.speed > 0)) { float g = (o.t - c.t) * dir; if (g > 0 && g < 9) want = std::min(want, std::max(0.f, (g - 5.5f) * 2)); }
        c.cur += clampf(want - c.cur, -18 * dt, 5 * dt); c.t += dir * c.cur * dt; if (fabsf(c.t) > HALF) c.t = -dir * HALF; }
    for (Walker& w : walkers) { if (len(flat(w.pos - p.pos)) > 60) { // recycle around the player, on the kerb
            if (p.pos.y > 60) { continue; } float bx = floorf((p.pos.x + rng.f(-50, 50)) / PITCH) * PITCH, bz = floorf((p.pos.z + rng.f(-50, 50)) / PITCH) * PITCH, in = STREET / 2 + 2.8f, t = rng.f(in, PITCH - in); int e = rng.i(4); bool f = rng.i(2); if (fabsf(bx + 42) > HALF || fabsf(bz + 42) > HALF) continue; w.pos = e == 0 ? V3{bx+t,.18f,bz+in} : e == 1 ? V3{bx+t,.18f,bz+PITCH-in} : e == 2 ? V3{bx+in,.18f,bz+t} : V3{bx+PITCH-in,.18f,bz+t}; w.yaw = e < 2 ? (f ? PI/2 : -PI/2) : (f ? 0 : PI); }
        V3 n = w.pos + yawDir(w.yaw) * w.speed * dt; float in = STREET / 2 + 2.4f; auto off = [&](float v) { float q = v / PITCH; q = (q - floorf(q)) * PITCH; return q < in || q > PITCH - in; }; if (off(n.x) || off(n.z)) w.yaw = wrapPi(w.yaw + PI / 2); else w.pos = n;
        if (len(w.pos - p.pos) < 45) { w.rig.phase += dt * 2 * PI * w.speed / 1.45f; w.rig.pos = w.pos; w.rig.fwd = norm(mix3(w.rig.fwd, yawDir(w.yaw), damp(8, dt)), yawDir(w.yaw)); w.rig.update(dt, w.speed); } }
    for (Particle& q : parts) { q.life -= dt; q.v.y -= q.grav * dt; q.v *= 1 - 1.5f * dt; q.p += q.v * dt; } parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Particle& q) { return q.life <= 0; }), parts.end());
}
void Game::frame(const Pad& in, float dt) {
    music(score()); prev = pad; pad = in; time += dt; menuT += dt; gfx.clock = time; gfx.flash = std::max(0.f, gfx.flash - dt * 1.6f); toastT -= dt; if (saveDirty && (saveT += dt) > 2) { save(); saveDirty = false; saveT = 0; }
    { bool cut = story == STORIES - 1 && (inStage(ST_FALL) || (screen == Screen::Scene && sceneEnd)); float want = story < CH_FILAMENTS || story >= STORIES || cut || gfx.power < .5f ? 0.f : story < CH_LOOM ? .03f * (story - CH_FILAMENTS + 1) : 1.f; loom += (want - loom) * damp(1.2f, dt); }
    if (screen == Screen::Look || screen == Screen::Ask || screen == Screen::Code || screen == Screen::Notes || screen == Screen::Choose || screen == Screen::Cabinet) { stepLook(dt); audioState(0, 0, .15f); if (screen == Screen::Look) { V3 o = p.pos + V3{0,1.5f,0}, best{0,0,1}; float far = -1; for (int k = 0; k < 8; k++) { V3 d = yawDir(k * PI / 4); float t = city.ray(o, d, 12).t; if (t > far) { far = t; best = d; } } gfx.cam.eye = o; gfx.cam.at = o + best * 4; gfx.cam.up = {0,1,0}; gfx.cam.fov = .75f; } else if (screen == Screen::Play) camInit = false; return; }
    if (screen == Screen::Credits) { stepWorld(dt); stepCredits(dt); audioState(0, .12f, credit == 0 ? .2f : .85f); return; }
    if (screen == Screen::Scene) { stepWorld(dt); stepScene(dt); audioState(.05f, 0, .1f); return; }
    if (screen == Screen::Wardrobe) { menus(dt); audioState(.1f, 0, .6f); if (screen == Screen::Wardrobe) { stepWardrobe(dt); return; } }
    if (screen != Screen::Play) { menus(dt); audioState(.1f, 0, screen == Screen::Title ? 0 : .6f); if (screen == Screen::Title) { stepWorld(dt); camYaw = p.yaw + sinf(time * .12f) * .10f; p.rig.set(Anim::Crouch); p.rig.phase += dt; p.rig.fwd = yawDir(p.yaw + PI - .75f); p.rig.update(dt, 0); V3 f = yawDir(camYaw), r = yawRight(camYaw); gfx.cam.eye = p.pos + V3{0, .95f, 0} - f * 2.7f - r * .95f; gfx.cam.at = gfx.cam.eye + f * 5 + V3{0,.35f,0}; gfx.cam.up = {0,1,0}; gfx.cam.fov = .86f; Hit h = city.ray(p.pos + V3{0,1.6f,0}, norm(gfx.cam.eye - p.pos - V3{0,1.6f,0}), 5.4f); if (h.box >= 0) gfx.cam.eye = h.p + f * .3f; } return; }
    if (inRoom >= 0 || doorT > 0) { pad.r2 = pad.l2 = false; if (doorT > 0 || ghostT >= 0 || arriveT >= 0) { bool r = pad.remote; pad = Pad(); pad.remote = r; } }
    static bool Pad::* const KEYS[] = {&Pad::a, &Pad::b, &Pad::x, &Pad::y, &Pad::l1, &Pad::r1, &Pad::l2, &Pad::r2, &Pad::up, &Pad::down, &Pad::left, &Pad::right, &Pad::menu, &Pad::l3, &Pad::r3}; if (heldOver) for (uint32_t i = 0; i < 15; i++) if (heldOver >> i & 1) { if (pad.*KEYS[i]) pad.*KEYS[i] = false; else heldOver &= ~(1u << i); }
    if (hit(&Pad::menu)) { screen = Screen::Pause; menu = 0; sfx(S_UI); return; }
    if (hit(&Pad::up) && inRoom < 0) { screen = Screen::Map; sfx(S_UI); return; }
    float g = dt; slow = std::max(0.f, slow - dt); if (slow > 0) g *= .38f; if (hitStop > 0) { hitStop -= dt; g *= .06f; }
    stepSuit(dt); if (p.changeT > 0) { for (uint32_t i = 0; i < 15; i++) if (pad.*KEYS[i]) heldOver |= 1u << i; const bool r = pad.remote; pad = Pad(); pad.remote = r; } // whatever is down now counts again once it has been let go
    stepArrive(dt); stepPal(dt); stepExtras(dt);
    if ((inStage(ST_SNEAK) || inStage(ST_CREEP)) && !(pad.remote && use == U_JOB) && hit(&Pad::x) && takeDown()) prev.x = true; // no punch as well
    if (use == U_JOB && (hit(&Pad::y) || (pad.remote && hit(&Pad::x)))) job.press = prev.y = prev.x = true;
    if (riding) { p.move = Move::Ground; p.stateT += g; p.vel = {}; } else { playerInput(g); int n = std::clamp(int(ceilf(g * 200)), 1, 10); for (int i = 0; i < n; i++) stepPlayer(g / n); }
    posePlayer(g); holdThread(); stepFoes(g); stepCombatFx(g); stepRoom(dt); if (screen != Screen::Play) return; stepActs(g); if (screen == Screen::Scene) { stepScene(0); return; } if (screen != Screen::Play) return; stepRoam(g); stepTutorial(g); stepWorld(g); camera(dt); zipA += ((pullOk ? 1.f : 0.f) - zipA) * damp(12, dt);
    if (barking && !lines.empty()) { barking = false; lineT = 0; } if (lineT <= 0 && !lines.empty()) { barking = false; auto l = lines[0]; lines.erase(lines.begin()); speak(l.first.c_str(), l.second, l.first == "Priya" || l.first == "Glitch" ? V_RADIO : V_PLAIN); } else lineT -= dt;
    float s = len(p.vel); const bool un = unnoticed() || hushed(); bool act = !un && pickFoe(20, -1) >= 0; calmT = act || (!un && pickFoe(34, -1) >= 0) ? 0 : calmT + dt; stepBarks(g, act); slingT = std::max(0.f, slingT - dt); if (noPower) { audioState(.9f, 0, 1); act = false; } else if (inRoom >= 0) audioState(0, act ? 1.f : 0.f, 0); else audioState(p.move == Move::Ground ? .08f : clampf((s - 6) / 46, .06f, 1), act ? 1 : clampf(s / 55 + (cur >= 0 ? .3f : 0), .05f, .85f), 0);
    gfx.sat = mixf(gfx.sat, p.hp < p.maxHp * .3f ? .45f : slow > 0 ? .7f : 1, damp(5, dt));
    stepTails(g, s);
    if (inRoom < 0) findZip(); else zipOk = pullOk = false; stepAim();
}

// ---- Voices and music
void Game::speak(const char* w, const std::string& t, int fx) { who = w; line = t; float d = voice(w, t, fx); if (d <= 0) voiceStop(); lineT = d > 0 ? std::max(d + .35f, 1.2f) : 2.2f + t.size() * .052f; }
void Game::bark(BarkKind k, float chance, const V3* at) { // a shout, if nobody is busy saying something that matters
    static const float REST[BK_COUNT] = {20, 9, 25, 14, 14, 0, 6, 0, 18, 12, 0, 0, 0, 0, 0}; if (lineT > 0 || !lines.empty() || barkT > 0 || barkWait[k] > 0 || noPower || screen != Screen::Play || mouth.f() > chance) return;
    int n = 0, pick = -1; for (int i = 0; i < BARK_N; i++) if (BARKS[i].kind == k && i != barkLast[k]) { if (std::string(BARKS[i].text).find("Four against") == 0 && alive() != 4) continue; if (std::string(BARKS[i].text).find("Forty-two") == 0 && (story < 6 || story > CH_LOOM)) continue; if (std::string(BARKS[i].text).find("Sam would") == 0 && story < 11) continue; if (mouth.i(++n) == 0) pick = i; }
    if (pick < 0) return; barkLast[k] = pick; barkWait[k] = REST[k]; barkT = 3; const Bark& b = BARKS[pick]; who = b.who; line = b.text; float vol = 1, pan = 0; if (at) { V3 d = *at - gfx.cam.eye; float l = std::max(1.f, len(d)); vol = clampf(1.15f - l / 60, .35f, 1); pan = -dot(d, yawRight(camYaw)) / l * .8f; pan = -pan; }
    float d = voice(b.who, b.text, k == BK_SEEN || k == BK_DOWN ? V_RADIO : V_PLAIN, vol, pan); lineT = d > 0 ? std::max(d + .3f, 1.f) : 2.2f; barking = true;
}
void Game::stepBarks(float dt, bool act) {
    for (float& w : barkWait) w = std::max(0.f, w - dt); if (lineT <= 0) barkT -= dt; const bool boss = stageNow() && stageNow()->kind == ST_BOSS && alive() > 0; int near = -1; float best = 26; for (size_t i = 0; i < foes.size(); i++) if (!foes[i].dead && foes[i].kind < FOE_DRONE && len(foes[i].pos - p.pos) < best) { best = len(foes[i].pos - p.pos); near = int(i); }
    if (act && !wasAct && !boss && !inStage(ST_LOSE)) { if (near >= 0 && mouth.f() < .5f) bark(BK_SEEN, 1, &foes[size_t(near)].pos); else if (near >= 0) bark(BK_FIGHT, .9f); } wasAct = act;
    if (wonT > 0 && (wonT -= dt) <= 0 && alive() == 0) bark(BK_WON, .6f);
    if (boss && (bossT -= dt) <= 0) { char c = stageNow()->foes[0]; bark(c == 'G' ? BK_GADFLY : c == 'X' ? BK_GLITCH : BK_WEAVER); bossT = mouth.f(8, 13); }
    if (suitOff) return; // nobody shouts at Alex
    if (cur < 0 && inRoom < 0 && !act && tut >= 4 && len(p.vel) > 6 && (roamT -= dt) <= 0) { bark(BK_ROAM); roamT = mouth.f(50, 95); }
    if (inRoom < 0 && !act && story > CH_SUIT && story < STORIES + 1 && p.pos.y < 14 && !(cur >= 0 && story >= CH_LOOM) && (crowdT -= dt) <= 0) for (Walker& w : walkers) if (len(w.pos - p.pos) < 15) { bark(story > 11 && story < CH_LOOM && mouth.f() < .6f ? BK_WANTED : BK_CROWD, 1, &w.pos); crowdT = mouth.f(18, 34); break; }
}
Tune Game::score() const { // what the band should be playing
    if (screen == Screen::Title) return M_TITLE; if (screen == Screen::Credits) return credit == 0 ? M_DAWN : M_NONE; if (noPower) return M_NONE;
    if (screen == Screen::Scene && scene) { if (story >= STORIES - 1 && sceneEnd) return M_DAWN; if ((story == 10 && sceneEnd) || story == 11) return M_SAD; bool dark = false, sad = false; for (const Beat& b : *scene) { dark |= b.who == C_WEAVER || b.who == C_VOSS || b.who == C_GADFLY; sad |= b.who == C_PARK || b.who == C_HALE; } if (inRoom == PL_CLUB) return M_CLUB; return story == CH_LOOM && cur >= 0 ? M_LOOM : dark ? M_DARK : sad ? M_SAD : M_WARM; }
    const Stage* s = stageNow(); bool night = gfx.timeIndex >= 2; if (s && s->kind == ST_BOSS && !foes.empty()) return s->foes[0] == 'G' ? M_GADFLY : s->foes[0] == 'X' ? M_GLITCH : M_WEAVER; if (s && s->kind == ST_LOSE) return M_GADFLY;
    if (calmT < 4.5f && alive() > 0) return M_FIGHT; if (inRoom >= 0) return inRoom == PL_CLUB ? M_CLUB : inRoom == PL_SAM || inRoom == PL_COLLEGE || inRoom == PL_HOLDING ? M_SAD : M_INSIDE;
    if (calmT < 2.5f) return M_FIGHT; if (s && s->kind == ST_TOWER) return M_LOOM; if (cur >= 0 && (limit > 0 || inStage(ST_CHASE) || inStage(ST_LATE) || acts[size_t(cur)].kind == A_RUN)) return M_CHASE; if (story == CH_LOOM && cur >= 0) return M_LOOM; return night ? M_NIGHT : M_DAY;
}

void Game::stepWardrobe(float dt) { // he turns to face us, somewhere with room for the camera
    V3 o = p.pos + V3{0, 1.2f, 0}; static float yaw = 0; if (wardT <= 0) { float far = -1; for (int k = 0; k < 12; k++) { float a = camYaw + PI + k * PI / 6 * (k & 1 ? 1 : -1); float t = inRoom >= 0 ? city.ray(o, yawDir(a), 6).t : city.ray(o, yawDir(a), 9).t; if (t > far + .4f) { far = t; yaw = a; } } wardFar = clampf(far - .5f, 1.5f, 3.3f); }
    wardT += dt; Rig& r = p.rig; r.ropeArm[0] = r.ropeArm[1] = false; r.flip = 0; r.pos = p.pos; r.set(Anim::Idle); r.phase += dt * 2; r.up = {0,1,0}; wardTurn += (pad.rx * 2.4f) * dt; r.fwd = yawDir(yaw + .38f + wardTurn); r.update(dt, 0);
    bool head = menu == 2 || menu == 3 || menu == 4 || menu == 5; wardZoom += ((head ? 1.f : 0.f) - wardZoom) * damp(6, dt); float d = mixf(wardFar, std::min(wardFar, 1.25f), wardZoom); V3 side = yawRight(yaw + PI), at = p.pos + V3{0, mixf(1.0f, 1.62f, wardZoom), 0};
    gfx.cam.eye = at + yawDir(yaw) * d + V3{0, .08f, 0}; gfx.cam.at = at; V3 shift = side * (-d * .26f); gfx.cam.eye += shift; gfx.cam.at += shift; gfx.cam.up = {0,1,0}; gfx.cam.fov = .74f;
}

// ---- Company indoors
bool Game::palHere() const { // Junie, in the launderette and then in its doorway
    if (cur < 0 || acts[size_t(cur)].kind != A_STORY || story >= int(CHAPTERS.size())) return false; const auto& st = CHAPTERS[size_t(story)].stages; return st[0].kind == ST_ENTER && int(st[0].a) == PL_LAUNDRY && inRoom == PL_LAUNDRY;
}
void Game::arrive() { // the squad comes in off the street, one after another
    if (inRoom < 0 || foes.empty()) return; const Room& k = rooms.r[inRoom]; int i = 0; for (Foe& f : foes) if (!f.dead) { f.to = f.pos; f.coming = true; f.wait = .55f + .70f * i++; f.pos = k.door - yawDir(k.inYaw) * 1.5f + V3{0, f.to.y - k.o.y, 0}; f.yaw = k.inYaw; f.vel = {}; f.rig.pos = f.pos; } arriveT = 0; arriveEnd = std::min(1.5f + .70f * i, 3.6f); p.vel = {};
}
void Game::stepArrive(float dt) {
    if (inRoom < 0) { arriveT = -1; return; } Room& k = rooms.r[inRoom]; bool open = false; for (const Foe& f : foes) open |= !f.dead && f.coming && f.wait < .35f && dot(f.pos - k.door, yawDir(k.inYaw)) < .7f; for (const Extra& e : extras) open |= !e.way.empty() && e.wait < .3f && len(flat(e.pos - k.door)) < 1.5f; if (open && k.ajar <= 0) { sfx(S_SLAM, .5f, 1.3f); sfx(S_LATCH, 1, .6f); } k.ajar = clampf(k.ajar + (open ? 3.4f : -2.2f) * dt, 0, 1);
    if (arriveT < 0) return; arriveT += dt; p.invuln = std::max(p.invuln, .5f); if (arriveT > arriveEnd) { arriveT = -1; camInit = false; p.yaw = camYaw = yawOf(flat(k.door - p.pos)); camPitch = .12f; }
}
void Game::stepPal(float dt) {
    const bool on = palHere(); if (!on) { palOn = false; return; } kid.scale = .68f; kid.up = {0,1,0}; V3 to; bool low = false; const Room& k = rooms.r[PL_LAUNDRY];
    if (inRoom < 0) { const City::Door& d = city.doors[PL_LAUNDRY]; palAt = d.at + d.out * -.35f; palAt.y = city.floorAt(d.at + V3{0,.5f,0}); if (!palOn) kid.fwd = d.out; to = palAt; low = alive() > 0; }
    else {
        if (!palOn) { float best = -1; palHide = k.o + V3{5.6f,0,-3.2f}; for (float x = 3.0f; x < 6.1f; x += .25f) for (float z = -3.9f; z < 3.95f; z += .25f) { V3 q = k.o + V3{x,0,z}; bool free = len(flat(q - k.o - V3{4.4f,0,.9f})) > 1.5f; city.near(q + V3{-.3f,.2f,-.3f}, q + V3{.3f,1.2f,.3f}, [&](const Box&, int) { free = false; }); float far = len(flat(q - k.o - V3{2.3f,0,.4f})); if (free && far > best) { best = far; palHide = q; } } palAt = stageAt >= 4 && scene == nullptr && len(guest.pos - k.o) < 9 ? guest.pos : palHide; palAt.y = k.o.y; kid.fwd = norm(flat(k.o + V3{2.3f,0,.4f} - palHide)); }
        const bool follow = stageAt >= 4 && alive() == 0; to = follow ? p.pos : palHide; low = !follow && !(inStage(ST_COAX) && job.bar > .5f);
        float side = palAt.x - k.o.x, want = to.x - k.o.x; if ((side < 2.9f) != (want < 2.9f)) to = k.o + (side < 2.9f ? (side < 1.75f && fabsf(palAt.z - k.o.z - .4f) > .35f ? V3{1.6f,0,.4f} : V3{3.1f,0,.4f}) : V3{1.4f,0,.4f}); else if (follow && len(flat(p.pos - palAt)) < 1.5f) to = palAt;
        if (stageAt <= 2) to = palAt = palHide; }
    V3 go = flat(to - palAt); float l = len(go); if (l > .25f) { V3 v = norm(go) * std::min(4.3f, l * 5), wall{}; palAt += v * dt; collide(palAt, v, .22f, 1.15f, nullptr, nullptr); (void)wall; if (inRoom >= 0) palAt.y = k.o.y; kid.set(Anim::Run); kid.phase += dt * 2 * PI * 4.3f / 1.9f; kid.fwd = norm(mix3(kid.fwd, norm(go), damp(9, dt)), norm(go)); }
    else { V3 see = flat(p.pos - palAt); if (len(see) > .4f) kid.fwd = norm(mix3(kid.fwd, norm(see), damp(4, dt)), norm(see)); kid.set(low ? Anim::Crouch : Anim::Idle); kid.phase += dt * 4; }
    kid.pos = palAt; kid.update(dt, l > .25f ? 4.3f : 0, 10); palOn = true;
}

// ---- People with something to do
const Stage* Game::memorial() const { return cur >= 0 && acts[size_t(cur)].kind == A_STORY && story < int(CHAPTERS.size()) && CHAPTERS[size_t(story)].stages[0].kind == ST_CHANGE ? &CHAPTERS[size_t(story)].stages[size_t(std::min(stageAt, int(CHAPTERS[size_t(story)].stages.size()) - 1))] : nullptr; }
bool Game::formal() const { const Stage* s = memorial(); return s && dressed && !(s->kind == ST_FIGHT && inRoom < 0); } // the other suit is underneath
int Game::heldNow() const { int n = 0; for (const Extra& e : extras) n += e.held; return n; }
void Game::addExtra(int who, V3 at, float yaw) {
    Extra e; e.who = who; e.pos = at; e.rig.pos = at; e.rig.fwd = yawDir(yaw); e.rig.up = {0,1,0}; e.rig.scale = 1; e.rig.phase = rng.f(0, 6); if (who >= 0) e.pal = CAST_PAL[who]; else { e.pal = CAST_PAL[C_TESS]; static const V3 hair[] = {{.10f,.08f,.07f},{.30f,.20f,.13f},{.48f,.46f,.44f},{.17f,.12f,.09f}}, skin[] = {{.42f,.30f,.24f},{.70f,.53f,.44f},{.56f,.40f,.31f},{.66f,.49f,.40f}}, coat[] = {{.09f,.09f,.11f},{.14f,.14f,.18f},{.16f,.13f,.13f}}; const size_t i = extras.size(); e.pal.c[0] = coat[i % 3]; e.pal.c[3] = hair[i % 4]; e.pal.c[4] = skin[(i * 3 + 1) % 4]; e.pal.c[5] = i & 1 ? V3{.62f,.61f,.58f} : V3{.22f,.22f,.27f}; }
    extras.push_back(e);
}
void Game::fillRoom() { // the hall before the speeches: some are there, two come in behind him
    extras.clear(); const Stage* s = memorial(); if (!s || inRoom != PL_COLLEGE || stageAt > 2) return; const Room& k = rooms.r[inRoom]; const V3 o = k.o, g = k.talk + yawDir(k.talkYaw) * 1.9f;
    addExtra(C_TESS, g + V3{.5f,0,-1.6f}, 2.4f); addExtra(-1, o + V3{-.1f,0,2.35f}, 0); addExtra(-2, o + V3{.9f,0,2.45f}, -.3f); addExtra(-2, o + V3{-3.9f,0,.6f}, 1.2f); addExtra(-1, o + V3{-3.0f,0,1.0f}, -1.9f);
    for (int i = 0; i < 2; i++) { addExtra(-1 - i, k.door - yawDir(k.inYaw) * (1.3f + i), k.inYaw); Extra& e = extras.back(); e.wait = 2.2f + i * 1.1f; e.way = {k.door + yawDir(k.inYaw) * .4f, {k.door.x, o.y, o.z + (i ? -2.2f : -3.4f)}}; }
}
void Game::takeHostages() { // what he told Tess decides who is standing outside when the vans come
    heldT = 0; const int n = picks[6] == 2 ? 1 : picks[6] == 3 ? 3 : 0; if (!n) return; V3 c = goal; int put = 0; for (int ring = 0; ring < 3 && put < n; ring++) for (int k = 0; k < 10 && put < n; k++) { V3 q = goal + yawDir(p.yaw + (k & 1 ? -1 : 1) * (k + 1) / 2 * .62f) * (6.5f + ring * 2); float y = city.floorAt(q + V3{0,.6f,0}); bool free = fabsf(y - goal.y) < .5f; q.y = y; city.near(q + V3{-.4f,.3f,-.4f}, q + V3{.4f,1.5f,.4f}, [&](const Box&, int) { free = false; }); for (const Extra& e : extras) free = free && len(e.pos - q) > 1.1f; if (!free) continue; addExtra(put ? -1 - put % 2 : int(C_TESS), q, yawOf(flat(c - q))); extras.back().held = extras.back().low = true; put++; }
    if (put) { heldT = 50; objective = put > 1 ? "Free them before the van comes" : "Free Tess before the van comes"; if (put > 1) say("Sentry", "Load all of them. They've seen his face."); else say("Sentry", "Take the girl. She knows him."); }
}
void Game::stepExtras(float dt) {
    if (screen != Screen::Play) return; if (inRoom == PL_COLLEGE && memorial() && extras.empty() && stageAt <= 2 && doorT <= 0) fillRoom();
    if (heldT > 0 && heldNow()) { heldT -= dt; if (alive() == 0) { picks[7] = 1; heldT = 0; for (Extra& e : extras) e.held = e.low = false; saveDirty = true; addXp(80); } else if (heldT <= 0) { picks[7] = 2; saveDirty = true; for (Extra& e : extras) if (e.held) e.goes = true; extras.erase(std::remove_if(extras.begin(), extras.end(), [](const Extra& e) { return e.held; }), extras.end()); gfx.flash = .5f; gfx.flashCol = {.02f,.02f,.05f}; sfx(S_SLAM, 1, .5f); sfx(S_FAIL, .7f); objective = "Apex has come to pay its respects"; note("They were taken", "You weren't quick enough"); say("Alex", "No. No! Bring them back!"); } }
    for (size_t i = 0; i < extras.size(); i++) { Extra& e = extras[i]; e.wait -= dt; Rig& r = e.rig; r.up = {0,1,0}; r.phase += dt * 4; if (e.wait <= 0 && !e.way.empty()) {
            V3 go = flat(e.way[0] - e.pos); float l = len(go); if (l < .16f) { e.way.erase(e.way.begin()); if (e.way.empty() && e.goes) { extras.erase(extras.begin() + long(i--)); continue; } } else { e.pos += norm(go) * std::min(1.55f * dt, l); if (inRoom >= 0) e.pos.y = rooms.r[inRoom].o.y; for (const Extra& o : extras) if (&o != &e && !e.goes && len(flat(o.pos - e.pos)) < .55f) e.pos += norm(flat(e.pos - o.pos), {1,0,0}) * dt; r.fwd = norm(mix3(r.fwd, norm(go), damp(8, dt)), norm(go)); r.set(Anim::Walk); r.phase += dt * (2 * PI * 1.55f / 1.5f - 4); r.pos = e.pos; r.update(dt, 1.55f); continue; } }
        V3 see = flat(p.pos - e.pos); float d = len(see); if (d > .3f && (e.who >= 0 || d < 2.6f)) r.fwd = norm(mix3(r.fwd, norm(see), damp(e.who >= 0 ? 4 : 2.2f, dt)), norm(see)); // the ones who know him watch him; the rest look twice when he is close
        if (!e.low && d < .62f && inRoom >= 0) { V3 n = norm(see, {1,0,0}), none{}; p.pos += n * ((.62f - d) * damp(14, dt)); collide(p.pos, none, .40f, 1.7f, nullptr, nullptr); }
        r.set(e.low ? Anim::Crouch : Anim::Idle); r.pos = e.pos; r.update(dt, 0); }
    // after a scene: where people go
    static int was = -1; if (stageAt == was) return; was = stageAt; const Stage* s = memorial(); if (!s || inRoom != PL_COLLEGE) return; const Room& k = rooms.r[inRoom]; const std::vector<V3> out = {{k.door.x, k.o.y, k.o.z - .6f}, k.door + yawDir(k.inYaw) * .3f, k.door - yawDir(k.inYaw) * 1.5f};
    if (s->kind == ST_SCENE && s->b > 1) { int n = 0; for (Extra& e : extras) { e.way = out; if (e.pos.z - k.o.z > 1.5f || e.pos.x - k.o.x < -1) e.way.insert(e.way.begin(), V3{k.o.x + .6f, k.o.y, k.o.z + .7f}); e.goes = true; e.wait = .3f + .65f * n++; } } // everyone goes out for the speeches
    if (s->kind == ST_FIGHT) for (Extra& e : extras) if (e.who == C_HALE) { e.way = {k.o + (picked(12) ? V3{2.6f,0,.6f} : V3{4.4f,0,-1.9f})}; e.wait = .6f; } // Hale stays until he has gone
}

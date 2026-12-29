// Six kinds of mission step that are not "go there" or "beat them up": searchlights, sneaking, tailing a van, stopping a runaway truck,
// carrying something that must not be shaken, and several people in trouble at once. Failing one starts that step again, not the chapter.
#include "game.h"
#include <algorithm>
#include <cmath>
#include <cstring>

static const V3 LAMP{1.f,.93f,.74f}, AMBER{.95f,.62f,.20f}, RUST{.86f,.30f,.16f}, PAPER{.95f,.93f,.88f}, SILK{.97f,.93f,.80f}, INK{.06f,.06f,.07f};
static constexpr float TOP = 3.37f, LANE = 5.6f;   // a truck's roof; the outer lane, clear of the traffic

static M4 face(V3 at, float yaw, V3 up = {0,1,0}) { V3 z = yawDir(yaw), y = norm(up), x = norm(cross(y, z)); return translate(at) * basis(x, y, cross(x, y)); }
bool Game::isSet(StageKind k) { return k >= ST_HUNT && k <= ST_RESCUE; }
void Game::clearSet() { lights.clear(); needs.clear(); road.clear(); riding = 0; seen = strain = 0; caught = brakes = 0; brakeT = ropeT = stopT = hop = 0; loadOn = false; carryT = 0; putT = -1; roadAt = 0; job = Job(); truckV = 0; setTold = 0; }
static V3 lane(V3 d) { return V3{d.z, 0, -d.x} * LANE; }   // the side of the road a car drives on

// A route over the crossings, by way of one corner, with the two ends of every block in the right lane.
static std::vector<V3> route(V3 from, V3 to, uint32_t seed, int least) {
    const int M = 5; auto cell = [&](float v) { return std::clamp(int(roundf(v / PITCH)), -M, M); }; Rng g{seed * 7919 + 13}; int x = cell(from.x), z = cell(from.z); const int ex = cell(to.x), ez = cell(to.z); std::vector<std::pair<int, int>> c{{x, z}};
    auto go = [&](int tx, int tz, bool first) { for (int part = 0; part < 2; part++) if ((part == 0) == first) while (x != tx) { x += tx > x ? 1 : -1; c.push_back({x, z}); } else while (z != tz) { z += tz > z ? 1 : -1; c.push_back({x, z}); } };
    int vx = x, vz = z; for (int k = 0; k < 60; k++) { int a = std::clamp(x + g.i(7) - 3, -M, M), b = std::clamp(z + g.i(7) - 3, -M, M); int n = abs(a - x) + abs(b - z) + abs(a - ex) + abs(b - ez); if (a != x && b != z && n >= least && n <= least + 2) { vx = a; vz = b; break; } }
    go(vx, vz, g.f() < .5f); go(ex, ez, g.f() < .5f);
    std::vector<V3> p; for (size_t i = 0; i + 1 < c.size(); i++) { if (i && c[i + 1] == c[i - 1]) continue; V3 a{c[i].first * PITCH, 0, c[i].second * PITCH}, b{c[i + 1].first * PITCH, 0, c[i + 1].second * PITCH}, d = norm(b - a); p.push_back(a + d * 13 + lane(d)); p.push_back(b - d * 13 + lane(d)); }
    return p;
}

void Game::enterSet(const Stage& s, V3 from) {
    clearSet(); setFrom = p.pos; static const int FIRST[] = {0, 13, 4, 3, 1, 9}; const bool again = story > FIRST[s.kind - ST_HUNT]; const bool easier = s.pick && picked(s.pick);
    switch (s.kind) {
    case ST_HUNT: {
        goal = roofNear(from, s.a, s.b, 45); hasGoal = true; V3 way = flat(goal - from), d = norm(way), side{d.z, 0, -d.x}; const int n = easier ? 3 : 5;
        for (int i = 0; i < n; i++) { Light l; l.mid = from + way * ((i + 1.f) / (n + 1.f)); l.side = side; l.phase = i * 2.1f; l.at = l.mid; l.at.y = std::max(from.y, goal.y); lights.push_back(l); }
        say("Priya", again ? "Searchlights again. Go around the beams, not through them." : "They've got searchlights up. Stay out of the beams."); break; }
    case ST_SNEAK: {
        goal = city.doors[size_t(s.a)].at; hasGoal = true; foes.clear(); int put = 0; const int n = int(strlen(s.foes)); std::vector<V3> spots;
        for (float r : {8.f, 11.f, 14.f, 6.f}) for (int k = 0; k < 14 && put < n; k++) { V3 q = goal + yawDir(k * 2 * PI / 14 + r) * r; q.y = city.floorAt(q + V3{0,.8f,0}); bool free = fabsf(q.y - goal.y) < .5f; city.near(q + V3{-.6f,.3f,-.6f}, q + V3{.6f,1.6f,.6f}, [&](const Box&, int) { free = false; }); for (V3 o : spots) free = free && len(o - q) > 6; if (!free || !city.sees(q + V3{0,1.4f,0}, goal + V3{0,1.4f,0})) continue; spots.push_back(q); char one[2] = {s.foes[put], 0}; const size_t at = foes.size(); squad(one, q); if (foes.size() <= at) continue;
                Foe& f = foes.back(); f.pos = f.home = q; f.calm = true; f.beat = q; for (int j = 0; j < 8; j++) { V3 e = q + yawDir(k + j * PI / 4) * 7.5f; if (fabsf(city.floorAt(e + V3{0,.8f,0}) - q.y) < .4f && city.sees(q + V3{0,1,0}, e + V3{0,1,0}) && len(e - goal) > 3.5f) { f.beat = e; break; } } f.yaw = yawOf(flat(f.beat - q)); put++; }
        say("Alex", again ? "Quiet feet. Quiet hands. Quiet mouth, ideally." : "Quiet. I can do quiet."); break; }
    case ST_TAIL: {
        V3 to = from; if (aheadPlace() >= 0) to = city.doors[size_t(aheadPlace())].at; else to = from + yawDir(s.b) * 300;
        road = route(from, to, uint32_t(s.b * 10) + 3, int(s.a)); if (road.size() < 2) road = {from, from + V3{0,0,40}}; truck = road[0]; truckYaw = yawOf(road[1] - road[0]); roadAt = 1; say("Alex", again ? "There's the van. Stay high, stay back." : "Follow that van. I've always wanted to say that."); break; }
    case ST_RUNAWAY: { // straight down the avenue, towards the far end of the city
        const float x = std::clamp(roundf(from.x / PITCH), -5.f, 5.f) * PITCH, dir = from.z > 0 ? -1.f : 1.f; V3 d{0, 0, dir}; truck = V3{x, 0, clampf(from.z + dir * 48, -HALF + 60, HALF - 60)} + lane(d); truckYaw = yawOf(d); road = {truck, V3{x, 0, dir * (HALF - 34)} + lane(d)}; roadAt = 1; need = std::max(1, int(s.a) - (easier ? 1 : 0)); say("Alex", again ? "Another one with no brakes. I'm starting to see a pattern." : "That truck has no brakes. Why does nothing here have brakes?"); break; }
    case ST_CARRY: {
        goal = roofNear(from, s.a, s.b, 45); hasGoal = true; loadOn = true; loadWho = *s.foes == 'I' ? int(C_ILSE) : *s.foes == 'J' ? int(C_JUNIE) : -1; cargo = p.pos - yawDir(p.yaw) * 1.1f; cargoV = {}; loadRig.scale = loadWho == C_JUNIE ? .68f : 1; loadRig.fwd = yawDir(p.yaw); loadRig.up = {0,1,0}; carryT = 0; putT = -1; leftOn = false; if (loadWho >= 0) { stoodAt = cargo; stoodAt.y = std::max(city.floorAt(cargo + V3{0,.9f,0}), p.pos.y - .5f); if (!city.sees(p.pos + V3{0,.9f,0}, stoodAt + V3{0,.9f,0})) stoodAt = p.pos; loadRig.ropeArm[0] = loadRig.ropeArm[1] = false; loadRig.set(Anim::Idle); loadRig.pos = stoodAt; loadRig.update(0, 0); } if (loadWho == C_JUNIE) say("Alex", "Hold on tight. If you feel sick, shout, and I'll fly nicer."); else say("Alex", loadWho >= 0 ? "Hold still. This is my first day as a bus." : "Don't drop it. Don't drop it. Don't drop it."); break; }
    case ST_RESCUE: {
        Rng g{uint32_t(s.a * 131 + s.b * 17 + story * 29 + 5)}; for (int pass = 0; pass < 300 && int(needs.size()) < int(s.a); pass++) { V3 q = roofNear(from, g.f(60, 150), g.f(-PI, PI), 40); bool ok = len(flat(q - from)) < 190 && (pass > 200 || q.y - from.y < 45); for (const Need& o : needs) ok = ok && len(o.pos - q) > 42; if (!ok) continue; Need n; n.pos = q; n.who = needs.size() & 1 ? -2 : -1; n.full = n.left = 34 + needs.size() * 17.f + len(flat(q - from)) / 11 + std::max(0.f, q.y - from.y) / 5; addExtra(n.who, q, 0); n.rig = extras.back().rig; n.pal = extras.back().pal; extras.pop_back(); needs.push_back(n); }
        say("Priya", "Fires on the roofs. You can't be everywhere at once, so pick."); break; }
    default: break;
    }
}
void Game::retrySet(const char* why) { // the same step again, from where it began
    note(why, "Try that part again"); sfx(S_FAIL, .8f); gfx.flash = .6f; gfx.flashCol = {.02f,.02f,.05f}; foes.clear(); shots.clear(); clearDevices(); lines.clear(); lineT = 0; V3 back = setFrom; riding = 0; p.pos = back; p.vel = {}; p.move = Move::Air; p.stateT = p.airT = 0; p.diving = p.flipping = false; p.ride = -1; p.aboard = false; p.hp = p.maxHp; p.released = false; camInit = false; tries++; suitBack(); enterStage();
}
float Game::markAt() const { static const float AT[] = {.60f, .42f, .74f, .34f, .66f, .50f}; return AT[brakes % 6]; } // where on the bar the next thread will hold
void Game::shakeLoad(float k) { if (loadOn && k > 0) { strain += k; if (k > .08f) { sfx(S_WARN, .5f, .8f); shake = std::max(shake, .25f); } } }

// ---- Sentries who have not noticed anything yet
bool Game::calmFoe(Foe& f, float dt) {
    if (f.hp < f.maxHp || f.stun > 0 || f.tied > 0) f.alert = 1;
    V3 to = p.pos - f.pos, eye = yawDir(f.yaw); float d = len(flat(to)); const Sight look = sightOn(f); f.eye += (look.far - f.eye) * damp(10, dt); const bool close = d < 2.0f && fabsf(to.y) < 2 && len(flat(p.vel)) > 5, seesHim = close || (d < f.eye && fabsf(to.y) < 6 && dot(norm(flat(to)), eye) > .84f && city.sees(f.pos + V3{0,1.55f,0}, p.pos + V3{0, p.crouch && !noHide ? .75f : 1.1f, 0})); // down low, anything waist-high hides him
    f.alert = seesHim ? f.alert + dt * (d < look.near ? look.fast : look.slow) : std::max(0.f, f.alert - dt * .4f);
    if (f.alert >= 1) { for (Foe& o : foes) if (o.calm) { o.calm = false; o.alert = 0; o.cool = .6f + .3f * float(&o - &foes[0]); } sfx(S_WARN, .9f, .8f); if (inStage(ST_SNEAK)) { objective = "They saw you. Deal with them"; hasGoal = false; goal = p.pos; lines.clear(); say("Sentry", "There! By the door!"); } return false; }
    V3 aim = f.leg ? f.home : f.beat, go = flat(aim - f.pos); float l = len(go); Rig& r = f.rig; float v = 0; f.vel = {};
    if (f.alert > .25f) f.yaw = wrapPi(f.yaw + wrapPi(yawOf(flat(to)) - f.yaw) * damp(2.2f, dt)); // looks round at whatever that was
    else if (f.wait > 0) { f.wait -= dt; f.yaw += sinf(time * .9f + f.home.x) * dt * .5f; } else if (l < .3f) { f.leg = !f.leg; f.wait = 2.0f; } else { f.yaw = wrapPi(f.yaw + wrapPi(yawOf(go) - f.yaw) * damp(4, dt)); if (dot(norm(go), yawDir(f.yaw)) > .5f) { v = 1.5f; f.pos += norm(go) * std::min(v * dt, l); f.pos.y = city.floorAt(f.pos + V3{0,.6f,0}); } }
    r.set(v > 0 ? Anim::Walk : Anim::Idle); r.phase += dt * (v > 0 ? 2 * PI * v / 1.5f : 2); r.fwd = yawDir(f.yaw); r.up = {0,1,0}; r.pos = f.pos; r.update(dt, v); return true;
}
int Game::quietOne() const { if (suitOff) return -1; /* it takes thread */ int best = -1; float bd = 3.6f; for (size_t i = 0; i < foes.size(); i++) { const Foe& f = foes[i]; if (f.dead || !f.calm || f.alert > .75f) continue; float d = len(flat(f.pos - p.pos)), up = p.pos.y - f.pos.y; if (d < bd && up > -1 && up < 11) { bd = d; best = int(i); } } return best; }
bool Game::takeDown() { // a thread round the mouth, one round the knees
    int i = quietOne(); if (i < 0) return false; Foe& f = foes[size_t(i)]; f.calm = false; f.vel = {}; killFoe(f); f.vel = {0, 1, 0}; slow = 0; wonT = 0; burst(f.pos + V3{0,1.1f,0}, 22, SILK, 3, .07f, .7f, true, 2); sfx(S_LATCH, .8f, 1.1f); p.focusBar = std::min(100.f, p.focusBar + 22); p.yaw = yawOf(flat(f.pos - p.pos)); if (setTold < 3 && lineT <= 0) { say("Alex", setTold ? "Nothing to see. Nobody to see it." : "Shh. Nap time."); setTold += 1; } return true;
}

// ---- Every frame
static float along(V3& at, float& yaw, const std::vector<V3>& r, int& i, float step, float dt) { // drives on; returns what is left of the road
    while (i < int(r.size()) && step > 0) { V3 d = r[size_t(i)] - at; float l = len(d); if (l <= step) { at = r[size_t(i)]; step -= l; i++; } else { at += d * (step / l); step = 0; yaw = wrapPi(yaw + wrapPi(yawOf(d) - yaw) * damp(4.5f, dt)); } }
    float left = 0; V3 q = at; for (int k = i; k < int(r.size()); k++) { left += len(r[size_t(k)] - q); q = r[size_t(k)]; } return left;
}
bool Game::stepSet(const Stage& s, float dt) {
    const V3 me = p.pos + V3{0,1,0}; const bool there = hasGoal && len(flat(goal - p.pos)) < 6.5f && fabsf(p.pos.y - goal.y) < 4; if (hop > 0) hop -= dt; if (ropeT > 0) ropeT -= dt;
    if (p.move == Move::Down && p.stateT > 1.6f) { retrySet("You went down."); return false; }
    switch (s.kind) {
    case ST_HUNT: {
        bool lit = false; for (Light& l : lights) {
            V3 want = l.mid + l.side * (sinf(time * .62f + l.phase) * 46); want.y = clampf(p.pos.y, 2, 90); if (l.on > 0) { want = p.pos; l.on -= dt; } V3 go = want - l.at; float n = len(go); l.at += n > .01f ? go * std::min(1.f, (l.on > 0 ? 15.f : 40.f) * dt / n) : V3{}; l.from = l.at + V3{0, 58, 0} - l.side * 16;
            V3 ax = norm(l.at - l.from), to = me - l.from; float t = dot(to, ax), off = len(to - ax * t); if (hop <= 0 && t > 0 && off < 7.f * t / 60 + .5f && city.sees(l.from, me)) { lit = true; if (!suitOff || showing || seen > .5f) l.on = 1.3f; } } // the light only stays on what it is looking for
        seen = clampf(seen + (lit ? dt / (suitOff && !showing ? 4.f : p.crouch ? 1.7f : 1.15f) : -dt * .45f), 0, 1);
        if (seen >= 1) { seen = 0; hop = 5; caught++; for (Light& l : lights) l.on = 0; if (caught >= 3) { retrySet("They followed the light to you."); return false; } sfx(S_WARN, .9f, .7f); lines.clear(); say("Alex", caught == 1 ? "They've seen me. Great. Fantastic." : "Again? I'm wearing dark colours!"); if (alive() < 4) for (int i = 0; i < 2; i++) { spawn(FOE_DRONE, p.pos + yawDir(camYaw + i * 2 - 1.f) * 9); Foe& f = foes.back(); f.pos.y = f.home.y = p.pos.y + 6; f.cool = 1.5f; } }
        objective = std::string(s.goal) + (caught ? ". Seen " + std::to_string(caught) + " of 3" : ""); if (there) { foes.clear(); shots.clear(); return true; } return false; }
    case ST_SNEAK: { bool calm = false; for (const Foe& f : foes) calm = calm || (f.calm && !f.dead); if (alive() == 0) return true; if (len(flat(p.pos - goal)) > 150 && !hasGoal) { retrySet("You left them to it."); return false; } return calm && there && p.move == Move::Ground && len(flat(goal - p.pos)) < 3.6f; }
    case ST_TAIL: {
        float d = len(p.pos - truck); if (truckV <= 0 && d > 85) { objective = "Get close to the van"; return false; } V3 next = roadAt < int(road.size()) ? road[size_t(roadAt)] : truck; float want = len(next - truck) < 15 ? 7.5f : 12.5f; if (d > 95) want *= .55f; truckV += (want - truckV) * damp(1.6f, dt); float left = along(truck, truckYaw, road, roadAt, truckV * dt, dt);
        const bool near_ = d < 19 || (p.pos.y < 5 && d < 34); seen = clampf(seen + (near_ ? dt * .62f : -dt * .3f), 0, 1); slowT = d > 135 ? slowT + dt : std::max(0.f, slowT - dt); if (near_ && !(setTold & 1)) { setTold |= 1; say("Alex", "Too close. Back off."); }
        if (setTotal < 1) setTotal = left; objective = d > 105 ? "You're losing it. Catch up" : near_ ? "Too close. Back off" : std::string(s.goal) + ": " + std::to_string(int(100 * (1 - left / std::max(setTotal, 1.f)))) + "%";
        if (seen >= 1) { retrySet("The driver saw you."); return false; } if (slowT > 9) { retrySet("You lost the van."); return false; } if (left < 1) { truckV = 0; return true; } return false; }
    case ST_RUNAWAY: {
        V3 top = truck + V3{0, TOP, 0}, d = yawDir(truckYaw); float far = len(p.pos - top); if (truckV <= 0 && stopT <= 0) { if (far > 62) { objective = "Get to the truck"; return false; } truckV = 5; }
        if (stopT > 0) { stopT -= dt; truckV = std::max(0.f, truckV - 12 * dt); } else if (truckV < 17 - brakes * 2.2f) truckV += 3.4f * dt; else truckV -= 9 * dt; float left = along(truck, truckYaw, road, roadAt, truckV * dt, dt); top = truck + V3{0, TOP, 0};
        if (riding == 0 && !suitOff && hop <= 0 && (far < 3.4f || (hit(&Pad::l2) && far < 46 && inAim(top, 4) && city.sees(me, top + V3{0,.5f,0})))) { riding = 1; p.ride = -1; p.aboard = false; sfx(S_SHOOT, .8f); }
        if (riding == 1) { V3 go = top - p.pos; float l = len(go), v = std::max(34.f, truckV + 22) * dt; p.yaw = yawOf(flat(go)); if (l < v + .3f) { riding = 2; brakeT = 0; shake = .4f; sfx(S_LAND, .8f); say("Alex", "Okay. I'm on. Now what?"); } else p.pos += go * (v / l); p.vel = {}; }
        if (riding == 2) {
            p.pos = top; p.vel = {}; p.yaw = truckYaw; if (stopT <= 0) { brakeT += dt / 1.55f; if (brakeT > 1) brakeT -= 1;
                if (hit(&Pad::r2) || (pad.remote && hit(&Pad::x))) { if (brakeT > markAt() && brakeT < markAt() + .20f) { brakes++; ropeT = .9f; brakeT = 0; shake = .8f; sfx(S_LATCH, 1); sfx(S_SLAM, .5f, 1.3f); for (int k = -1; k <= 1; k += 2) { V3 o = truck + V3{0,1,0}, r = yawRight(truckYaw) * float(k); Hit h = city.ray(o + V3{0,3,0}, norm(r + d * -.5f + V3{0,.25f,0}), 60); V3 to = h.p; if (h.box < 0) { to = o + r * 9; to.y = city.floorAt(to) + .02f; } /* nothing beside the road: into the road */ grip[k > 0] = to; if (h.box >= 0) city.skin(o + V3{0,3,0}, h.p, 3, .8f, grip[k > 0]); } burst(truck, 26, {1.f,.72f,.34f}, 9, .1f, .6f, true); if (brakes >= need) stopT = 2.4f; } else { brakeT = 0; sfx(S_FAIL, .5f, 1.4f); truckV += 1; } }
                if (hit(&Pad::a) && !pad.remote) { riding = 0; hop = .8f; p.move = Move::Air; p.stateT = p.airT = 0; p.vel = d * truckV * .8f + V3{0,11,0}; } } }
        objective = stopT > 0 ? "Hold on" : riding == 2 ? "Stop it: " + std::to_string(brakes) + " of " + std::to_string(need) + " threads" : "Get onto the truck";
        if (stopT > 0 && truckV <= .01f && stopT < 1.2f) { riding = 0; hop = 1; stopT = 0; p.move = Move::Air; p.stateT = p.airT = 0; p.vel = d * 3 + V3{0,6,0}; say("Alex", "And... parked."); addXp(60); return true; }
        if (left < 2) { retrySet("It got to the crossing."); return false; } if (riding != 2 && far > 170) { retrySet("It got away from you."); return false; } return false; }
    case ST_CARRY: {
        const bool air = p.move != Move::Ground; V3 want = air ? p.pos + V3{0,-2.7f,0} - p.vel * .035f : p.pos - yawDir(p.yaw) * 1.15f; cargoV += (want - cargo) * (55 * dt) - cargoV * std::min(1.f, 9 * dt); cargo += cargoV * dt; if (len(cargo - want) > 3) cargo = want + norm(cargo - want) * 3; if (!air) { float y = city.floorAt(cargo + V3{0,.9f,0}); if (fabsf(y - p.pos.y) < 1) cargo.y = std::max(cargo.y, y); }
        if (loadWho >= 0) { carryPerson(dt); if (putT >= 0) { if (putT < 1.3f) return false; loadOn = false; leftOn = true; leftWho = loadWho; addXp(strain < .3f ? 60 : 30); if (strain < .3f) note("Not a scratch"); return true; } if (there && p.move == Move::Ground) { putT = 0; putAt = p.pos - yawDir(p.yaw) * .8f; if (!city.sees(p.pos + V3{0,.9f,0}, putAt + V3{0,.9f,0}) || fabsf(city.floorAt(putAt + V3{0,.6f,0}) - p.pos.y) > .5f) putAt = p.pos + yawDir(p.yaw) * .8f; putAt.y = city.floorAt(putAt + V3{0,.6f,0}); if (fabsf(putAt.y - p.pos.y) > .5f) putAt = p.pos; sfx(S_LAND, .25f, 1.4f); } }
        if (putT < 0 && len(p.vel) > 31) strain += dt * .16f; strain = std::max(0.f, strain - dt * .035f); if (strain >= 1) { retrySet(loadWho >= 0 ? "That was too rough for them." : "It didn't survive that."); return false; } if (s.limit > 0 && timer > s.limit) { retrySet("Too slow."); return false; }
        if (loadWho < 0 && there && p.move == Move::Ground) { loadOn = false; addXp(strain < .3f ? 60 : 30); if (strain < .3f) note("Not a scratch"); return true; } return false; }
    case ST_RESCUE: {
        int wait = 0, lost_ = 0, safe = 0; for (Need& n : needs) { n.rig.phase += dt * 5; if (n.state == 0) { n.left -= dt; if (len(p.pos - n.pos) < 5.2f) { n.state = 1; sfx(S_DONE, .8f); burst(n.pos + V3{0,1,0}, 30, SILK, 6, .09f, .8f, true, 3); addXp(30); note("One out", ""); } else if (n.left <= 0) { n.state = 2; sfx(S_FAIL, .8f, .7f); gfx.flash = .4f; gfx.flashCol = {.10f,.03f,.02f}; note("Too late for one of them"); } } n.rig.up = {0,1,0}; V3 see = flat(p.pos - n.pos); if (len(see) > .5f) n.rig.fwd = norm(see); n.rig.pos = n.pos; n.rig.set(n.state == 0 ? (n.left < 12 ? Anim::Crouch : Anim::Brace) : Anim::Idle); if (len(see) < 160) n.rig.update(dt, 0); wait += n.state == 0; lost_ += n.state == 2; safe += n.state == 1; }
        objective = std::string(s.goal) + ": " + std::to_string(safe) + " of " + std::to_string(needs.size()); if (lost_ > int(s.b)) { retrySet("You couldn't get to enough of them."); return false; } if (!wait) { say("Alex", lost_ ? "I wasn't fast enough. I'm never fast enough." : "Everyone's out. Everyone."); return true; } return false; }
    default: return true;
    }
}

// Somebody carried rides on his back, arms round his shoulders and knees at his sides, and follows him through every pose.
// Picking them up and setting them down is the same path, run one way and then the other.
void Game::carryPerson(float dt) {
    const Rig& me = p.rig; const M4& chest = me.world[J_CHEST]; const float s = loadRig.scale;
    carryT = std::min(1.f, carryT + dt / .8f); if (putT >= 0) putT += dt;
    float k = putT >= 0 ? 1 - sat(putT / .9f) : carryT; k = k * k * (3 - 2 * k);
    const V3 seat = me.at(J_SPINE, {0, -.04f, -.29f - (s - .68f) * .16f}), foot = putT >= 0 ? putAt : stoodAt;
    loadRig.up = norm(mix3({0,1,0}, norm(chest.dir({0,1,0})), k), {0,1,0}); loadRig.fwd = norm(mix3(yawDir(p.yaw), norm(chest.dir({0,0,1})), k), {0,0,1});
    loadRig.pos = mix3(foot, seat - V3{0, .95f * s, 0}, k) + V3{0, sinf(k * PI) * .25f, 0};
    loadRig.set(k > .45f ? Anim::Ride : Anim::Idle); loadRig.phase += dt * 2; loadRig.ropeArm[0] = loadRig.ropeArm[1] = k > .7f; loadRig.ropeTo = me.at(J_CHEST, {0, .27f, .17f});
    loadRig.update(dt, 0, 14); cargo = loadRig.pos;
}

// ---- What it looks like (the light on the ground is exactly what a guard can see)
void Game::drawSet() { // in the world, with the solid things
    auto truckAt = [&](V3 at, V3 col) { Inst i; i.p = at; i.yaw = truckYaw; i.col = col; i.kind = 2; gfx.inst(i); };
    if (inStage(ST_TAIL) && !road.empty()) truckAt(truck, {.10f,.12f,.14f});
    if (inStage(ST_RUNAWAY) && !road.empty()) { truckAt(truck, {.60f,.30f,.05f}); }
    for (const Light& l : lights) gfx.prop(BODY_DRONE, face(l.from, time * .3f + l.phase) * scaleM(2.4f), lookOf(BODY_DRONE), l.from);
    if (loadOn) { if (loadWho >= 0) gfx.body(loadWho == C_JUNIE ? BODY_JUNIE : BODY_WOMAN, loadRig, CAST_PAL[loadWho]); else gfx.prop(BODY_SPOOL, face(cargo + V3{0,.45f,0}, p.yaw) * scaleM(2.2f), lookOf(BODY_SPOOL), cargo); }
    else if (leftOn && len(p.pos - loadRig.pos) < 30) gfx.body(leftWho == C_JUNIE ? BODY_JUNIE : BODY_WOMAN, loadRig, CAST_PAL[leftWho]); // set down, and still standing there
    for (const Need& n : needs) if (n.state != 2 && len(n.pos - p.pos) < 220) gfx.body(n.who == -1 ? BODY_MAN : BODY_WOMAN, n.rig, n.pal);
}
void Game::drawSetFx() {
    auto thread = [&](V3 a, V3 b, float sag) { V3 q = a; for (int i = 1; i <= 8; i++) { float t = i / 8.f; V3 r = mix3(a, b, t); r.y -= sinf(t * PI) * sag; float w = .016f + len(r - gfx.cam.eye) * .0010f; gfx.ribbon(q, r, w, w, SILK, .95f, .95f); q = r; } };
    for (const Light& l : lights) { V3 ax = norm(l.at - l.from), end = l.from + ax * std::min(city.ray(l.from, ax, 130).t, 130.f); float R = 7.f * len(end - l.from) / 60; V3 c = l.on > 0 ? RUST : LAMP; gfx.ribbon(l.from, end, .35f, R, c, .13f, .035f, true); gfx.ribbon(l.from, end, .15f, R * .5f, c, .10f, .02f, true); gfx.ringFx(end + V3{0,.12f,0}, {0,1,0}, R, .28f, c, .75f); gfx.sprite(l.from, 2.2f, c, .9f, true); gfx.sprite(end + V3{0,.5f,0}, R * 1.1f, c, .16f, true); }
    for (const Foe& f : foes) if (f.calm && !f.dead && len(f.pos - p.pos) < 90) { V3 o = f.pos + V3{0,.10f,0}, c = mix3(AMBER, RUST, sat(f.alert * 1.4f)); const int N = 8; for (int i = 0; i < N; i++) { float a = -.57f + 1.14f * i / N, b = -.57f + 1.14f * (i + 1) / N; gfx.triFx(o, o + yawDir(f.yaw + a) * f.eye, o + yawDir(f.yaw + b) * f.eye, c, .26f + .24f * sat(f.alert)); } { V3 l = o + yawDir(f.yaw - .57f) * f.eye, e = o + yawDir(f.yaw + .57f) * f.eye, q = l; gfx.ribbon(o, l, .02f, .05f, c, .9f, .55f); gfx.ribbon(o, e, .02f, .05f, c, .9f, .55f); for (int i = 1; i <= N; i++) { V3 k = o + yawDir(f.yaw - .57f + 1.14f * i / N) * f.eye; gfx.ribbon(q, k, .05f, .05f, c, .55f, .55f); q = k; } } if (f.alert > .05f) gfx.sprite(f.pos + V3{0,2.35f,0}, .16f + .14f * f.alert, c, 1, true); }
    if (inStage(ST_RUNAWAY)) { if (riding == 1) thread(p.rig.at(J_HAND_L, {0,-.08f,0}), truck + V3{0,TOP,0}, 0); if (ropeT > 0) for (int k = 0; k < 2; k++) thread(truck + V3{0,TOP + .8f,0}, grip[k], .2f); if (truckV > 3) for (int k = 0; k < 2; k++) gfx.sprite(truck - yawDir(truckYaw) * (7.5f + k * 1.5f) + V3{0,.4f,0}, .8f + k * .5f, {.35f,.33f,.30f}, .25f); }
    if (loadOn && loadWho < 0 && p.move != Move::Ground) { thread(p.rig.at(J_PELVIS), cargo + V3{0, .7f, 0}, 0); }
    for (const Need& n : needs) if (n.state != 1) { Rng g{uint32_t(n.full * 100)}; const float k = n.state == 2 ? .5f : 1; for (int i = 0; i < 9; i++) { float t = fmodf(time * .16f + i / 9.f, 1), a = g.f(0, 2 * PI); V3 q = n.pos + yawDir(a) * 2.6f + V3{sinf(time * .7f + i) * 1.2f * t + t * 6, .5f + t * 24, t * 2}; gfx.sprite(q, 1.0f + t * 4.2f, {.13f,.12f,.12f}, (1 - t) * .42f * k); } if (n.state == 0) for (int i = 0; i < 6; i++) { V3 q = n.pos + yawDir(i * 1.05f + .4f) * 2.5f; gfx.sprite(q + V3{0,.35f,0}, .85f, {1.f,.34f,.07f}, .16f, true); for (int k = 0; k < 4; k++) { float ph = time * (6.5f + k) + i * 2.3f + k * 1.7f, tall = (.75f + .45f * sinf(ph)) * (1.25f - k * .17f); V3 b = q + yawDir(k * 1.6f + i) * (.13f * k), m = b + V3{sinf(ph * .7f) * .10f, tall * .5f, cosf(ph * .6f) * .10f}, t = b + V3{sinf(ph * .9f) * .22f, tall, cosf(ph * .8f) * .22f}; gfx.ribbon(b, m, .15f, .13f, {1.f,.40f,.09f}, .42f, .40f, true); gfx.ribbon(m, t, .13f, .01f, {1.f,.40f,.09f}, .40f, .02f, true); gfx.ribbon(b, m, .06f, .05f, {1.f,.72f,.28f}, .5f, .15f, true); } } }
}
void Game::setHud(const std::function<void(V3, V3, const std::string&)>& mark) {
    const Stage* s = stageNow(); if (!s || !isSet(s->kind) || leaving || fetching) return; const bool rm = pad.remote; const float X = 90 + 22;
    auto bar = [&](float y, const char* what, float v) { gfx.rect(X - 3, y - 3, 306, 18, INK, .72f); gfx.rect(X, y, 300 * sat(v), 12, v > .66f ? RUST : v > .33f ? AMBER : PAPER); gfx.text(X + 318, y + 13, 24, what, PAPER, .95f, F_REG, 0, true); };
    auto key = [&](float x, float y, const char* k, const char* what) { float w = std::max(40.f, gfx.textW(24, k, F_BOLD) + 22); gfx.rect(x, y, w, 38, PAPER, .95f); gfx.text(x + w / 2, y + 28, 24, k, INK, 1, F_BOLD, 1); gfx.text(x + w + 12, y + 28, 26, what, PAPER, 1, F_BOLD, 0, true); };
    if (s->kind == ST_HUNT && (seen > .01f || !lights.empty())) bar(152, "In the light", seen);
    if (s->kind == ST_SNEAK) { float a = 0; for (const Foe& f : foes) if (f.calm && !f.dead) a = std::max(a, f.alert); if (hasGoal) bar(152, "Noticed", a); int k = quietOne(); V2 q; if (k >= 0 && gfx.project(foes[size_t(k)].pos + V3{0,2.5f,0}, q)) key(q.x - 70, q.y - 40, rm ? "Play" : "X", "Quietly"); }
    if (s->kind == ST_TAIL) { bar(152, "Noticed", seen); mark(truck + V3{0,4,0}, AMBER, ""); }
    if (s->kind == ST_CARRY) bar(s->limit > 0 ? 190 : 152, "Shaken", strain);
    if (s->kind == ST_RUNAWAY) { if (riding != 2) { mark(truck + V3{0,4.5f,0}, AMBER, ""); V2 q; if (len(p.pos - truck) < 46 && gfx.project(truck + V3{0,3.4f,0}, q)) key(q.x - 60, q.y - 90, rm ? "Swipe" : "L2", "Grab on"); }
        else if (stopT <= 0) { const float x = 660, y = 740, w = 600; gfx.rect(x - 4, y - 4, w + 8, 34, INK, .8f); gfx.rect(x + w * markAt(), y, w * .20f, 26, AMBER, .9f); gfx.rect(x + w * brakeT - 4, y - 10, 8, 46, PAPER); key(x + w / 2 - 110, y + 48, rm ? "Play" : "R2", "Fire in the marked part"); } }
    if (s->kind == ST_RESCUE) for (const Need& n : needs) if (n.state == 0) { int t = int(std::max(0.f, n.left)); char c[24]; snprintf(c, 24, ", %d:%02d", t / 60, t % 60); mark(n.pos + V3{0,3,0}, n.left < 12 ? RUST : AMBER, c); }
}

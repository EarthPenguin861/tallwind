// Picking who a gadget is for, and the five gadgets that stay out in the world: the snap line, the shock thread, the gather reel, the lift pod and the firefly.
#include "game.h"
static const V3 SILK{.93f,.91f,.85f};
static const float SNAP_HALF = 2.4f, SNAP_GROUND = .9f, SNAP_WALL = 1.6f, REEL_R = 8, LIFT_R = 4.5f, FLOAT_S = 4, FLY_S = 15;
static int weight(const Foe& f) { return isBoss(f.kind) || f.kind == FOE_NODE ? 2 : f.kind == FOE_BRUTE ? 1 : 0; }   // 0 goes where the thread says, 1 resists partly, 2 cannot be moved
static V3 chest(const Foe& f) { return f.pos + V3{0, f.kind == FOE_DRONE ? 0.f : 1.1f * f.rig.scale, 0}; }

// ---- Sneaking. Thread bind and the snap line take one unaware guard out quietly on a sneaking step; the rest are too loud there.
bool Game::sneakStep() const { return inStage(ST_SNEAK) || inStage(ST_CREEP); }
bool Game::unaware() const { for (const Foe& f : foes) if (!f.dead && f.calm) return true; return false; }
void Game::hushed(Foe& f) { f.calm = false; f.vel = {}; killFoe(f); f.vel = {0,1,0}; slow = 0; wonT = 0; } // nobody else hears
// ---- Who it is for. Anybody fresh comes before anybody tied, floating or stunned; among equals the one the left stick points at,
// else the one nearest the middle of the picture, else the nearest, behind too. Never through a wall or out of range.
int Game::gadgetTarget(float range) const {
    const V3 eye = p.pos + V3{0,1.3f,0}, w = wish(); const bool steered = len(w) > .2f; const V3 ahead = norm(gfx.cam.at - gfx.cam.eye); int best = -1, bestTier = 9; float bestScore = 1e9f;
    for (size_t i = 0; i < foes.size(); i++) { const Foe& f = foes[i]; if (f.dead || f.coming || f.duped) continue; const V3 to = f.pos - p.pos; const float d = len(to); if (d > range || !city.sees(eye, chest(f))) continue;
        const bool busy = f.tied > 0 || f.afloat > 0 || f.stun > 0; int tier; float score;
        const float stick = steered ? dot(norm(flat(to)), norm(flat(w))) : -1, view = dot(norm(chest(f) - gfx.cam.eye), ahead);
        if (steered && stick > .7f) { tier = 0; score = (1 - stick) * 30 + d * .2f; }
        else if (view > .85f) { tier = 1; score = 1 - view; }
        else { tier = 2; score = d; }
        if (busy) tier += 3;
        if (tier < bestTier || (tier == bestTier && score < bestScore)) { best = int(i); bestTier = tier; bestScore = score; } }
    return best;
}
V3 Game::lookSpot(float range, V3* normal) const { // where the middle of the picture meets the city, no farther from him than this; else the ground ahead
    const V3 eye = gfx.cam.eye, f = norm(gfx.cam.at - gfx.cam.eye), hand = p.pos + V3{0,1.3f,0}; const float from = std::max(0.f, dot(hand - eye, f)); const Hit h = city.ray(eye + f * from, f, range);
    if (normal) *normal = {0,1,0};
    if (h.box >= 0 && city.sees(hand, h.p + h.n * .1f)) { if (normal) *normal = h.n; return h.p + h.n * .08f; }
    V3 d = norm(flat(f), yawDir(p.yaw)); float far = std::min(8.f, range); const Hit w = city.ray(hand, d, far); if (w.box >= 0) far = std::max(.5f, w.t - .3f); V3 q = p.pos + d * far; q.y = city.floorAt(q + V3{0,1.5f,0}) + .08f; return q;
}

// ---- The snap line: one straight thread between two pins, across the ground or along a wall, as long as there is surface for it
void Game::layLine(Device& k, V3 n) {
    const bool wall = fabsf(n.y) < .5f; V3 along;
    if (wall) { n = norm(flat(n)); along = cross({0,1,0}, n); const float g = city.floorAt(k.p + n * .2f); if (k.p.y - g > 2) { V3 low{k.p.x, g + 1.1f, k.p.z}; if (city.ray(low, -n, .3f).box >= 0) k.p = low; } }
    else { n = {0,1,0}; along = cross({0,1,0}, norm(flat(k.p - p.pos), yawDir(p.yaw))); k.p.y = city.floorAt(k.p + V3{0,.5f,0}) + .28f; }
    auto reach = [&](float side) { V3 end = k.p; for (float s = .2f; s <= SNAP_HALF + .01f; s += .2f) { const V3 q = k.p + along * (side * s); if (!city.sees(k.p, q)) break; if (wall ? city.ray(q, -n, .3f).box < 0 : fabsf(city.floorAt(q + V3{0,.3f,0}) + .28f - k.p.y) > .35f) break; end = q; } return end; };
    k.a = reach(-1); k.b = reach(1); k.n = n; k.set = true;
}
static float fromThread(const Device& k, V3 q) { const V3 ab = flat(k.b - k.a), aq = flat(q - k.a); const float l = dot(ab, ab), t = l > .01f ? clampf(dot(aq, ab) / l, 0, 1) : 0; return len(aq - ab * t); }

// ---- Using one of the five. Those that need somebody keep their charge when there is nobody.
void Game::useDevice() {
    const V3 hand = p.pos + V3{0,1.3f,0}; V3 at, n{0,1,0}; int t = -1;
    if (gadget == G_SHOCK) { t = gadgetTarget(20); if (t < 0) { sfx(S_UI, .5f, .7f); return; } at = chest(foes[size_t(t)]); }
    else if (gadget == G_SNAP) at = lookSpot(22, &n);
    else if (gadget == G_REEL || gadget == G_LIFT) { t = gadgetTarget(22); at = t >= 0 ? foes[size_t(t)].pos + V3{0,.9f,0} : lookSpot(22); }
    else at = p.pos + yawDir(p.yaw) * 1.2f + V3{0,2.2f,0};
    charge[gadget]--; const V3 d = norm(at - hand, yawDir(p.yaw)); if (turnsToAim() && gadget != G_FLY) p.yaw = yawOf(flat(d)); p.useT = .35f; p.useAt = hand + d * 8;
    if (gadget == G_SHOCK) { shock(t); return; }
    const int most = gadget == G_SNAP ? 2 : 1; int out = 0; for (const Device& k : devices) out += k.kind == gadget; for (size_t i = 0; i < devices.size() && out >= most;) if (devices[i].kind == gadget) { devices.erase(devices.begin() + long(i)); out--; } else i++; // the oldest makes room
    Device k; k.kind = gadget; k.p = hand;
    if (gadget == G_SNAP) { k.p = at; layLine(k, n); sfx(S_ZIP, .7f, .9f); sfx(S_LATCH, .6f, 1.4f); }
    else if (gadget == G_FLY) { k.p = at; k.set = true; sfx(S_RING, .5f, 1.9f); }
    else { const float T = clampf(len(at - hand) / 24, .1f, .75f); k.v = (at - hand) / T + V3{0, 4.5f * T, 0}; sfx(S_ZIP, .6f, gadget == G_REEL ? .8f : 1.1f); }
    devices.push_back(k);
}
void Game::zap(Foe& f, float dmg, float stun) { // a light hurt that leaves shields where they are
    f.hp -= dmg; f.flash = 1; if (stun > 0) f.stun = std::max(f.stun, stun); if (weight(f) < 2 && stun > 0) f.act = 0; if (f.hp <= 0) killFoe(f);
}
void Game::shock(int first) { // to one, then on to the nearest not yet touched, three times at most
    std::vector<int> done; V3 from = p.pos + V3{0,1.3f,0};
    for (int i = first; i >= 0 && done.size() < 4;) {
        Foe& f = foes[size_t(i)]; const V3 at = chest(f); arcs.push_back({from, at, .3f}); done.push_back(i); burst(at, 6, {.62f,.88f,1.f}, 4, .06f, .22f, true, 0); const int w = weight(f); zap(f, isBoss(f.kind) ? 4.f : 8.f, w == 2 ? .3f : w ? .5f : 1.3f); from = at; i = -1; float near = 6.5f;
        for (size_t k = 0; k < foes.size(); k++) { const Foe& o = foes[k]; if (o.dead || o.coming || o.duped || std::find(done.begin(), done.end(), int(k)) != done.end()) continue; const float d = len(chest(o) - from); if (d < near && city.sees(from, chest(o))) { near = d; i = int(k); } } }
    sfx(S_BEAM, .7f, 1.9f); sfx(S_LATCH, .7f, 1.6f); shake = std::max(shake, .2f);
}

// ---- What is out in the world, every frame
void Game::clearDevices() { devices.clear(); arcs.clear(); pucks.clear(); for (Foe& f : foes) f.afloat = 0; }
void Game::stepDevices(float dt) {
    if (suitOff || noPower) { if (!devices.empty() || !pucks.empty() || !arcs.empty()) clearDevices(); }
    else if (p.move == Move::Down && !devices.empty()) { devices.clear(); for (Foe& f : foes) f.afloat = 0; } // a knot bomb already thrown still goes off
    if (fresh && toastT <= 0 && screen == Screen::Play) for (int i = 0; i < G_COUNT; i++) if (fresh >> i & 1) { fresh &= ~(1 << i); note(std::string("New gadget: ") + gadgetName(i), std::string(gadgetLine(i)) + ". Hold the D-pad to choose it"); sfx(S_DONE, .6f, 1.2f); break; }
    gadget = std::min(gadget, gadgetsOpen() - 1);
    for (Arc& a : arcs) a.t -= dt; arcs.erase(std::remove_if(arcs.begin(), arcs.end(), [](const Arc& a) { return a.t <= 0; }), arcs.end());
    for (Device& k : devices) { k.t += dt;
        if (!k.set) { k.v.y -= 9 * dt; const float l = len(k.v) * dt; const Hit h = city.ray(k.p, norm(k.v), l + .12f); bool stick = h.box >= 0 || k.t > .8f; for (const Foe& f : foes) stick = stick || (!f.dead && len(f.pos + V3{0,.9f,0} - k.p) < 1.3f);
            if (!stick) { k.p += k.v * dt; continue; }
            if (h.box >= 0) k.p = h.p + h.n * .1f; const float g = city.floorAt(k.p + V3{0,.3f,0}); if (k.p.y - g < 2.5f) k.p.y = g + .15f; k.set = true; k.t = 0; sfx(S_LATCH, .8f);
            if (k.kind == G_LIFT) { sfx(S_BEAM, .8f, .55f); burst(k.p, 16, {.66f,1.f,.62f}, 3, .1f, .8f, true, -3);
                for (Foe& f : foes) { if (f.dead || f.coming || f.duped || f.kind == FOE_NODE || len(flat(f.pos - k.p)) > LIFT_R || fabsf(f.pos.y - k.p.y) > 6 || !city.sees(k.p + V3{0,.4f,0}, chest(f))) continue; if (isBoss(f.kind)) { zap(f, 0, .4f); continue; }
                    const bool big = f.kind == FOE_BRUTE; f.afloat = big ? 1.2f : FLOAT_S; f.liftY = f.kind == FOE_DRONE ? f.pos.y : f.pos.y + (big ? .5f : inRoom >= 0 ? 1.f : 1.7f); f.stun = std::max(f.stun, .2f); f.act = 0; f.air = true; } }
            continue; }
        if (k.kind == G_SNAP) { for (Foe& f : foes) { if (f.dead || f.kind == FOE_NODE || f.coming || f.duped || (f.calm && !sneakStep() && inRoom >= 0)) continue; const V3 to = k.p - f.pos; if (fromThread(k, f.pos) > (k.n.y > .5f ? SNAP_GROUND : SNAP_WALL) || to.y > (f.kind == FOE_DRONE ? 3.f : 2.5f) || to.y < -5) continue; if (!city.sees(k.p + V3{0,.2f,0}, chest(f)) && !city.sees(k.p + V3{0,1,0}, chest(f))) continue;
                    arcs.push_back({k.a, chest(f), .45f, true}); arcs.push_back({k.b, chest(f), .45f, true}); sfx(S_LATCH, .9f, .9f); sfx(S_ZIP, .6f, 1.5f); burst(chest(f), 10, SILK, 3, .07f, .5f, true, 2); k.done = true;
                    if (f.calm && sneakStep() && f.alert <= .75f) { hushed(f); break; } // on the quiet it takes one out
                    const int w = weight(f); if (w == 0) { V3 go = flat(to); const float d = len(go); if (d > .6f) f.vel = go / d * std::min((d - .5f) * 4, 8.5f) + V3{0,2,0}; f.shield = 0; } f.tied = f.stun = isBoss(f.kind) ? .8f : w ? 2.f : 4.5f; if (!isBoss(f.kind)) f.act = 0; break; } }
        else if (k.kind == G_REEL) { const bool last = k.t > 1.6f; for (Foe& f : foes) { if (f.dead || f.coming || f.duped || f.kind == FOE_NODE) continue; V3 to = k.p + V3{0, f.kind == FOE_DRONE ? 1.f : 0.f, 0} - f.pos; if (len(flat(to)) > REEL_R || fabsf(to.y) > 8 || !city.sees(k.p + V3{0,.6f,0}, chest(f))) continue;
                    if (isBoss(f.kind)) { if (last) zap(f, 0, .4f); continue; } const float d = len(flat(to)), most = f.kind == FOE_BRUTE ? 3.f : 8.5f; V3 go = d > .7f ? norm(flat(to)) * std::min((d - .6f) * 4, most) : V3{}; f.vel.x = go.x; f.vel.z = go.z; if (f.kind == FOE_DRONE) f.vel.y = clampf(to.y * 3, -6, 6); f.stun = std::max(f.stun, last ? (f.kind == FOE_BRUTE ? .5f : 1.3f) : .25f); f.act = 0; }
            if (last) { k.done = true; sfx(S_RELEASE, .9f, .7f); burst(k.p + V3{0,.5f,0}, 14, SILK, 4, .08f, .5f, true, 3); } }
        else if (k.kind == G_LIFT) k.done = k.t > FLOAT_S;
        else if (k.kind == G_FLY) { // round his shoulder, and out to sting
            k.cool -= dt; if (k.who >= int(foes.size()) || (k.who >= 0 && foes[size_t(k.who)].dead)) k.who = -1;
            if (k.who < 0 && k.cool <= 0 && k.t < FLY_S) { float near = 14; for (size_t i = 0; i < foes.size(); i++) { const Foe& f = foes[i]; if (f.dead || f.calm || f.duped || f.coming) continue; const float d = len(f.pos - p.pos); if (d < near && city.sees(k.p, chest(f))) { near = d; k.who = int(i); } } }
            V3 want = p.pos + V3{cosf(k.t * 2.6f) * .8f, 2.1f + sinf(k.t * 5) * .12f, sinf(k.t * 2.6f) * .8f}; if (k.who >= 0) want = chest(foes[size_t(k.who)]) + V3{0,.35f,0};
            const V3 to = want - k.p; const float d = len(to), step = (k.who >= 0 ? 17.f : 11.f) * dt; k.v = norm(to, yawDir(p.yaw)); if (d <= step) k.p = want; else k.p += to * (step / d); if (d > 40) k.p = want;
            if (k.who >= 0 && d < .5f) { Foe& f = foes[size_t(k.who)]; const int w = weight(f); zap(f, isBoss(f.kind) ? 3.f : 6.f, w == 2 ? 0.f : w ? .15f : .35f); sfx(S_HIT, .35f, 2.f); burst(chest(f), 5, {1.f,.95f,.45f}, 3, .05f, .25f, true, 0); k.who = -1; k.cool = 1.3f; }
            if (k.t > FLY_S) { k.done = true; burst(k.p, 8, {.75f,1.f,.45f}, 2, .05f, .4f, true, 0); } } }
    devices.erase(std::remove_if(devices.begin(), devices.end(), [](const Device& k) { return k.done; }), devices.end());
}

// ---- How it all looks out there: the thing itself, and the threads it works with
void Game::drawDevices() {
    auto thread = [&](V3 a, V3 b, float w, V3 col, float al) { gfx.ribbon(a, b, w + len(a - gfx.cam.eye) * .0007f, w + len(b - gfx.cam.eye) * .0007f, col, al, al); };
    for (const Device& k : devices) {
        const float turn = k.kind == G_FLY ? yawOf(flat(k.v)) : k.kind == G_REEL && k.set ? k.t * 9 : k.t * 3; if (k.kind == G_SNAP) { // two pins and one taut thread: dark underneath and round it, so it shows on pale stone as well as on tarmac
            const bool wall = k.n.y < .5f; const V3 back = wall ? k.n * -.06f : V3{0,-.26f,0};
            thread(k.a + back, k.b + back, .030f, {.03f,.03f,.04f}, .65f); thread(k.a, k.b, .040f, {.05f,.04f,.04f}, .95f); thread(k.a, k.b, .020f, {1.f,.74f,.16f}, 1);
            for (V3 e : {k.a, k.b}) drawThing(G_SNAP, e + (wall ? V3{} : V3{0,-.06f,0}), yawOf(flat(k.b - k.a)), 2.6f);
            continue; }
        drawThing(k.kind, k.p + V3{0, k.set && k.kind != G_FLY ? .22f : 0.f, 0}, turn, k.kind == G_FLY ? 1.6f : 2.4f);
        if (!k.set) { thread(k.p, k.p - norm(k.v) * 1.2f, .012f, SILK, .8f); continue; }
        if (k.kind == G_REEL) gfx.ringFx(k.p + V3{0,.05f,0}, {0,1,0}, std::max(.4f, REEL_R * (1 - k.t / 1.6f)), .09f, {.36f,.86f,.80f}, .8f, false); // one ring closing in, no spokes
        else if (k.kind == G_LIFT) for (int i = 0; i < 3; i++) { const float u = fmodf(k.t * .8f + i / 3.f, 1); gfx.ringFx(k.p + V3{0, u * 2.4f, 0}, {0,1,0}, LIFT_R * (1 - u * .5f), .035f, {.62f,.94f,.58f}, .6f * (1 - u), false); }
        else if (k.kind == G_FLY) { const float beat = sinf(time * 55) * .5f; const V3 side = norm(cross({0,1,0}, k.v), {1,0,0}); for (int q : {-1, 1}) gfx.triFx(k.p, k.p + side * (q * .30f) + V3{0, .14f + beat * .14f, 0}, k.p + side * (q * .24f) - k.v * .16f, {.80f,.90f,.95f}, .55f); gfx.sprite(k.p - k.v * .14f, .11f, {.82f,1.f,.40f}, .9f, true); }
    }
    for (const Foe& f : foes) if (!f.dead && f.afloat > 0) gfx.ringFx(f.pos + V3{0, f.kind == FOE_DRONE ? -.2f : .1f, 0}, {0,1,0}, .55f * f.rig.scale, .04f, {.62f,.94f,.58f}, .9f, false);
    for (const Arc& a : arcs) { const float al = sat(a.t * 6); if (a.trip) { thread(a.a, a.b, .040f, {.05f,.04f,.04f}, al * .95f); thread(a.a, a.b, .020f, {1.f,.74f,.16f}, al); continue; } thread(a.a, a.b, .014f, {.86f,.95f,1.f}, al); gfx.sprite(a.b, .22f, {.70f,.90f,1.f}, al * .8f, true); }
}

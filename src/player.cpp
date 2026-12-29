// Movement: running, tethers, walls, zips. Units are metres and seconds.
#include "game.h"
constexpr float GRAV = 22, RAD = .42f, TALL = 1.75f, TOP_SPEED = 33;
static V3 rotY(V3 v, float a) { float s = sinf(a), c = cosf(a); return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c}; }

V3 Game::wish() const {
    V3 w = yawDir(camYaw) * pad.ly + yawRight(camYaw) * pad.lx; float l = len(w);
    return l < .18f ? V3{} : w * (std::min(l, 1.f) / l);
}
void Game::collide(V3& pos, V3& vel, float r, float h, V3* wall, bool* ground) {
    for (int it = 0; it < 3; it++) {
        bool any = false;
        city.near(pos - V3{r, 0, r}, pos + V3{r, h, r}, [&](const Box& b, int) {
            float dx0 = pos.x + r - b.lo.x, dx1 = b.hi.x - pos.x + r, dz0 = pos.z + r - b.lo.z, dz1 = b.hi.z - pos.z + r, up = b.hi.y - pos.y, dn = pos.y + h - b.lo.y;
            if (dx0 <= 0 || dx1 <= 0 || dz0 <= 0 || dz1 <= 0 || up <= 0 || dn <= 0) return;
            float mx = std::min(dx0, dx1), mz = std::min(dz0, dz1), step = vel.y <= 1 ? .62f : .15f;
            if (up < step || (up < std::min(mx, mz) && up < 1.2f)) { pos.y = b.hi.y; if (vel.y < 0) { vel.y = 0; if (ground) *ground = true; } }
            else if (dn < std::min(mx, mz)) { pos.y = b.lo.y - h; vel.y = std::min(vel.y, 0.f); }
            else if (mx < mz) { float s = dx0 < dx1 ? -1.f : 1.f; pos.x += s * mx; if (vel.x * s < 0) vel.x = 0; if (wall) *wall = {s, 0, 0}; }
            else { float s = dz0 < dz1 ? -1.f : 1.f; pos.z += s * mz; if (vel.z * s < 0) vel.z = 0; if (wall) *wall = {0, 0, s}; }
            any = true;
        });
        if (!any) break;
    }
}
// ---- Aim. A thread goes where he looks: to what the middle of the picture shows, or to the nearest thing within HELP of it. Never anywhere else.
static constexpr float HELP = 8 * PI / 180, REST = 1, SLOW = 17;   // REST and SLOW: without the suit, seconds between threads and the speed a swing settles at
float Game::reachNow() const { const float r = inStage(ST_FALL) ? 110.f : has(0, 1) ? 58.f : 46.f; return suitOff ? r * .5f : r; } // metres: a thread goes to a wall you can see it hit
bool Game::aimAt(V3& at, bool any) const { // any: the ground and things below him will do as well, for bracing against
    const V3 e = gfx.cam.eye, f = gfx.cam.f, o = p.pos + V3{0,1.4f,0}, x = norm(cross(f, V3{0,1,0}), {1,0,0}), y = cross(x, f); const float reach = reachNow(), start = std::max(0.f, dot(o - e, f)) + .5f;
    auto good = [&](V3 d, V3& q) { const float s = start / std::max(dot(d, f), .5f); const Hit h = city.ray(e + d * s, d, reach + 4); if (h.box < 0 || (!any && !city.boxes[size_t(h.box)].anchor)) return false; q = h.p; const float l = len(q - o); return l <= reach && l >= (any ? 4.f : 5.f) && (any || q.y > o.y + 1.5f || (fabsf(h.n.y) < .5f && q.y > o.y - 12)) && /* walls hold beside and below him too, roofs and streets below do not */ city.ray(o, (q - o) / l, l - .45f).box < 0; };
    auto dir = [&](float a, int k) { const float w = k * PI / 6; return norm(f + (x * cosf(w) + y * sinf(w)) * tanf(a)); }; V3 q; bool ok = good(f, q);
    if (!ok) { int best = -1; float a1 = 0; const float step = HELP * .97f / 3; for (int r = 1; r <= 3 && best < 0; r++) for (int k = 0; k < 12 && best < 0; k++) if (good(dir(step * r, k), q)) { best = k; a1 = step * r; } if (best < 0) return false; float a0 = a1 - step; V3 m; for (int i = 0; i < 5; i++) { const float a = (a0 + a1) / 2; if (good(dir(a, best), m)) { a1 = a; q = m; } else a0 = a; } } // as near the middle as it goes
    return city.skin(e, q, 3, .8f, at) && len(at - o) > 3.5f;
}
bool Game::inAim(V3 at, float size) const { if (dot(at - p.pos - V3{0,1.4f,0}, gfx.cam.f) <= 0) return false; /* between him and the camera is still behind him */ if (pad.remote) return dot(norm(at - gfx.cam.eye), gfx.cam.f) > .5f; const V3 d = at - gfx.cam.eye; const float l = len(d); return dot(d / std::max(l, .01f), gfx.cam.f) >= cosf(HELP + atanf(size / std::max(l, .5f))); }
void Game::stepAim() { // what the mark in the middle shows this frame
    aimOn = inRoom < 0 && !noPower && !pad.remote && !riding && p.changeT <= 0 && p.move != Move::Down && p.move != Move::Zip && p.move != Move::Line && !(suitOff && p.move == Move::Ground); aimOk = aimOn && p.rest <= 0 && aimAt(aimSpot, p.move == Move::Ground);
}
// The Siri Remote has no camera to aim with: look for real masonry ahead, above and to the side, as long as it is in front of the camera. No building in reach means no swing.
bool Game::findAnchor(V3& best) {
    V3 w = wish(), v = flat(p.vel), h = len(w) > .3f ? norm(w) : len(v) > 4 ? norm(v) : yawDir(camYaw); if (len(w) > .3f && len(v) > 8) h = norm(norm(v) * .3f + h);
    const float reach = reachNow(); auto front = [&](V3 q) { return dot(norm(q - gfx.cam.eye), gfx.cam.f) > .5f; };
    V3 o = p.pos + V3{0, 1.4f, 0}; float ground = city.floorAt(p.pos);
    // The best few, best first; the one that wins is moved onto the wall as it is drawn, for ledges and round things stand out from the plain boxes.
    struct { V3 at; float sc; } top[6]; int n = 0; auto offer = [&](V3 at, float sc) { if (n == 6 && top[5].sc >= sc) return; int i = n < 6 ? n++ : 5; while (i > 0 && top[i - 1].sc < sc) { top[i] = top[i - 1]; i--; } top[i] = {at, sc}; };
    auto pick = [&] { for (int i = 0; i < n; i++) { V3 q; if (city.skin(o, top[i].at, 3, .8f, q) && len(q - o) > 5) { best = q; return true; } } n = 0; return false; };
    const float yaws[] = {.22f, .45f, .7f, 1.0f, 1.3f}, pitches[] = {.42f, .66f, .9f, 1.12f};
    for (int s = -1; s <= 1; s += 2) for (float y : yaws) for (float q : pitches) {
        V3 d = rotY(h, y * s) * cosf(q); d.y = sinf(q); Hit k = city.ray(o, d, reach, true);
        if (k.box < 0 || k.p.y < o.y + 7 || k.t < 8 || !front(k.p)) continue;
        V3 to = k.p - o; float fwd = dot(to, h), low = k.p.y - ground;
        float sc = -fabsf(k.t - 27) * .045f + fwd * .035f - fabsf(y - .55f) * .5f + (s == p.side ? .8f : 0) + std::min(low, 45.f) * .02f;
        offer(k.p, sc);
    }
    if (pick()) return true;
    // Nothing straight ahead: try the upper edges of anything close, and be less picky when the street is coming up fast.
    bool low = p.vel.y < -6 && o.y - ground < 34;
    city.near(o - V3{62, 0, 62}, o + V3{62, 90, 62}, [&](const Box& b, int) {
        if (!b.anchor || b.hi.y < o.y + (low ? 3.5f : 7.f)) return;
        V3 q{clampf(o.x + h.x * 26, b.lo.x, b.hi.x), std::min(b.hi.y - .1f, o.y + 42), clampf(o.z + h.z * 26, b.lo.z, b.hi.z)}; if (q.y < b.lo.y) return;
        float d = len(q - o), f = dot(q - o, h); if (d > (low ? reach + 6 : reach) || d < 6 || f < (low ? -30.f : -6.f)) return; float sc = f * .05f - d * .03f;
        if (city.ray(o, (q - o) / d, d - .6f).box < 0 && front(q)) offer(q, sc);
    });
    return pick();
}
bool Game::farWall(V3& at) const { // the fall from the tower: whatever stands anywhere near, above him if possible
    const V3 o = p.pos + V3{0,1.4f,0}; float bs = -1e9f; for (int i = 0; i < 24; i++) for (float q : {.9f, .6f, .3f, 0.f, -.3f}) { V3 d = yawDir(camYaw + i * PI / 12) * cosf(q); d.y = sinf(q); const Hit h = city.ray(o, d, 260, true); if (h.box < 0 || h.t < 8) continue; const float sc = q * 60 - h.t * .4f + dot(d, yawDir(camYaw)) * 30; V3 s; if (sc > bs && city.skin(o, h.p, 3, .8f, s)) { bs = sc; at = s; } } return bs > -1e8f;
}
// A hard turn into a building waits for the corner: run along the face until the way is open, then the turn happens by itself.
V3 Game::openWay(V3 w, V3 h, float hs) const {
    V3 o = p.pos + V3{0, 1, 0} + h * std::min(hs * .10f, 4.f); float look = clampf(hs * .8f, 13, 30); Hit k = city.ray(o, w, look); if (k.box < 0 || fabsf(k.n.y) > .5f) return w;
    if (dot(h, k.n) < -.86f && dot(w, k.n) < -.86f) return w;                                   // straight at it on purpose: that is a wall run
    V3 al = w - k.n * dot(w, k.n); if (len(al) < .45f) al = h - k.n * dot(h, k.n); if (len(al) < .1f) return w;
    float gap = -dot(k.p - o, k.n); return norm(norm(al) + k.n * clampf(1 - gap / 6, 0, .7f));
}
// ---- Drones: catch one, hang from it and steer. Its motor was never meant to carry two.
static const float HOLD = 2.18f, MOTOR = 7;   // the drone above his feet, and how long it lasts
int Game::pickDrone() const { // the one he looks at
    if (noPower || suitOff || inRoom >= 0) return -1; int at = -1; float best = -1; V3 o = p.pos + V3{0,1.4f,0};
    for (size_t i = 0; i < foes.size(); i++) { const Foe& f = foes[i]; if (f.dead || f.kind != FOE_DRONE || f.tied > 0) continue; float d = len(f.pos - o); if (d > 34 || !inAim(f.pos, .7f)) continue; float k = dot(norm(f.pos - gfx.cam.eye), gfx.cam.f); if (k > best && city.sees(o, f.pos)) { best = k; at = int(i); } } return at;
}
bool Game::grabDrone() {
    int i = pickDrone(); if (i < 0) return false; p.ride = i; p.aboard = false; p.onLine = -1; p.move = Move::Line; p.stateT = 0; p.diving = p.flipping = false; p.charge = p.sling = 0; p.chain = 0; p.released = false; foes[i].act = 0; sfx(S_SHOOT, .8f, 1.1f); return true;
}
void Game::letGo(bool jump, bool slam) {
    int i = p.ride; bool was = p.aboard; p.ride = -1; p.aboard = false; p.move = Move::Air; p.airT = .15f; p.stateT = 0; p.lineT = .6f; p.released = !pad.r2; if (i < 0 || i >= int(foes.size()) || foes[i].dead) return;
    if (jump && was) p.vel.y = std::max(p.vel.y, 0.f) + 10.5f; sfx(jump && was ? S_JUMP : S_RELEASE); if (!was) return; /* he has to be hanging from it to push off it */ foes[i].stun = .8f;
    if (slam) { int t = -1; float best = 20; for (size_t k = 0; k < foes.size(); k++) if (!foes[k].dead && foes[k].kind != FOE_DRONE) { float d = len(foes[k].pos - p.pos); if (d < best && city.sees(foes[i].pos, foes[k].pos + V3{0,1.2f,0})) { best = d; t = int(k); } }
        p.vel.y = 9; if (t >= 0) { V3 d = norm(flat(foes[t].pos - p.pos), yawDir(p.yaw)); foes[i].pos = foes[t].pos + V3{0,1.4f,0}; strike(foes[t], 32, d * 9 + V3{0,5,0}, true); } sfx(S_SLAM, .8f, 1.2f); shake = std::max(shake, .5f); killFoe(foes[i]); }
    else foes[i].hp = std::max(1.f, foes[i].hp - 8);
}
void Game::rideDrone(float dt) {
    if (p.ride >= int(foes.size()) || foes[p.ride].kind != FOE_DRONE || foes[p.ride].dead || (p.aboard && len(foes[p.ride].pos - p.pos - V3{0,HOLD,0}) > 2)) { int at = -1; if (p.aboard) for (size_t i = 0; i < foes.size(); i++) if (!foes[i].dead && foes[i].kind == FOE_DRONE && len(foes[i].pos - p.pos - V3{0,HOLD,0}) < 1) at = int(i); if (at < 0) { p.ride = -1; letGo(false, false); return; } p.ride = at; } // the list closed up behind a fallen one
    Foe& f = foes[p.ride]; V3 w = wish(), to = f.pos - V3{0,HOLD,0} - p.pos, wall{}; bool ground = false; float d = len(to);
    if (!p.aboard) { V3 v = norm(to) * std::min(14 + p.stateT * 60, 32.f); p.yaw = yawOf(flat(to)); if (d < len(v) * dt + .35f) { p.aboard = true; p.stateT = 0; p.pos += to; p.vel = p.vel * .3f; f.vel = {}; sfx(S_LATCH, .9f); shake = std::max(shake, .2f); } else { p.vel = v; p.pos += v * dt; collide(p.pos, p.vel, RAD, TALL, &wall, &ground); if (p.stateT > 1.6f) letGo(false, false); } return; }
    float t = p.stateT, lift = t < MOTOR * .6f ? 3.2f : mixf(3.2f, -5.f, smooth(MOTOR * .6f, MOTOR, t)); V3 want = w * 14 + V3{0, lift, 0}; p.vel += (want - p.vel) * damp(2.2f, dt); if (len(flat(p.vel)) > 1.5f) p.yaw = wrapPi(p.yaw + wrapPi(yawOf(flat(p.vel)) - p.yaw) * damp(5, dt));
    p.pos += p.vel * dt; collide(p.pos, p.vel, RAD, TALL, &wall, &ground); V3 top = p.pos + V3{0,HOLD,0}, tv = p.vel; collide(top, tv, .45f, .4f, &wall, nullptr); p.pos = top - V3{0,HOLD,0}; f.pos = top; f.vel = p.vel; f.yaw = p.yaw;
    if (t > MOTOR * .5f && rng.f() < dt * 14) burst(f.pos, 2, {1.f,.6f,.25f}, 3, .06f, .35f, true); if (int(t * 6) != int((t - dt) * 6)) sfx(S_RING, .07f, 1.5f - .5f * t / MOTOR);
    if (t > MOTOR) { letGo(false, false); killFoe(f); return; } if (ground && t > .4f && lift < 0) { letGo(false, false); p.move = Move::Ground; }
}
void Game::dryFire() { if (dry) return; dry = true; sfx(S_UI, .5f, .6f); } // once for each press
void Game::startSwing() {
    V3 a; if (grabDrone()) return; if (pad.remote ? !findAnchor(a) : !aimAt(a, false)) { dryFire(); return; }
    V3 o = p.pos + V3{0, 1.2f, 0}, v = flat(p.vel), h = len(v) > 5 ? norm(v) : len(wish()) > .2f ? norm(wish()) : yawDir(camYaw), r = cross(h, {0,1,0}), to = a - o; { const V3 t = norm(flat(to), h); const float k = dot(t, h); if (k < .5f) h = norm(h * .5f + t, t); r = cross(h, {0,1,0}); } // a thread well off to one side takes him that way
    // The line is drawn to the wall, but the arc hangs from a point pulled in over our path, so a swing carries us down the street and not into the building.
    float lat = dot(to, r), fwd = clampf(dot(to, h), std::min(14.f, std::max(8.f, to.y)), 27), up = to.y < 1.5f ? clampf(to.y + 5.5f, 3, 7) : clampf(to.y, 7, 34); /* a low hold is a short, flat swing, one below him a drop with little lift */ p.anchor = a; p.arm = lat > 0 ? 1 : 0; p.bent = false; p.reach = len(to); p.side = lat > 0 ? -1 : 1;              // next time prefer the other side
    p.pivot = o + h * fwd + V3{0, up, 0} + r * clampf(lat * .25f, -7, 7);
    p.ropeMax = up + 14; p.rope = std::max(len(p.pivot - o), p.ropeMax); p.line = 0; p.move = Move::Swing; p.stateT = 0; p.diving = false; p.flipping = false; p.chain++; p.lowArc = false; p.peak = 0; p.sling = 0;
    if (len(v) < 14 && !suitOff) p.vel += h * (14 - len(v)) * .6f; sfx(S_SHOOT, .8f, rng.f(.92f, 1.08f)); if (tut >= 2) tutCount++;
}
void Game::endSwing(bool clean) {
    V3 h = norm(flat(p.vel), yawDir(p.yaw)); float s = len(p.vel); p.move = Move::Air; p.stateT = 0; p.airT = 0; p.chainT = .26f; if (suitOff) clean = false; /* no push without the spools */
    if (clean) { p.vel += (norm(p.vel, h) * 2.5f + V3{0, 2.5f, 0}) * (has(0, 2) ? 1.5f : 1.f); if (p.vel.y > 9 && s > 18) { p.vel += h * 1.5f; p.focusBar = std::min(100.f, p.focusBar + 2.5f); p.flipping = rng.f() < .6f; p.roll = 0; } sfx(S_RELEASE, .6f, rng.f(.95f, 1.1f)); }
    float l = len(p.vel); if (l > TOP_SPEED + 2) p.vel *= (TOP_SPEED + 2) / l;
}
// The end stays where it stuck until he lets go. With a corner between him and it the thread lies against that corner; if that is not enough, or it would have to stretch, it comes loose.
void Game::holdThread() {
    if (p.move != Move::Swing) return; const V3 o = p.rig.at(p.arm ? J_HAND_R : J_HAND_L, {0,-.08f,0}), a = p.anchor; p.bent = false; float l = len(a - o); auto open = [&](V3 u, V3 v) { const float d = len(v - u); if (d < .5f) return true; const V3 k = (v - u) / d; return city.ray(u, k, d - .45f).box < 0; };
    bool in = false; city.near(o, o, [&](const Box& b, int) { const V3 d = (a - o) / l; auto out = [](float v, float x, float lo, float hi) { return fabsf(v) < 1e-5f ? 1e9f : ((v > 0 ? hi : lo) - x) / v; }; in = in || std::min({out(d.x, o.x, b.lo.x, b.hi.x), out(d.y, o.y, b.lo.y, b.hi.y), out(d.z, o.z, b.lo.z, b.hi.z)}) > .4f; }); if (in) { endSwing(false); return; } /* his hand is in the brick and the thread would have to go through it */ if (!open(o, a)) { const Hit h = city.ray(o, (a - o) / l, l); float best = 1e9f; if (h.box >= 0) { const Box& b = city.boxes[size_t(h.box)];
            for (int i = 0; i < 8; i++) { V3 c; if (i < 4) { c = {i & 1 ? b.hi.x + .06f : b.lo.x - .06f, 0, i & 2 ? b.hi.z + .06f : b.lo.z - .06f}; const float u = len(flat(c - o)), v = len(flat(a - c)); c.y = mixf(o.y, a.y, u / std::max(u + v, .01f)); if (c.y > b.hi.y || c.y < b.lo.y) continue; }   /* round an upright edge */
                else { const bool x = i & 1; const float e = x ? (i & 2 ? b.hi.x + .06f : b.lo.x - .06f) : (i & 2 ? b.hi.z + .06f : b.lo.z - .06f), u = x ? (e - o.x) / (fabsf(a.x - o.x) < .01f ? .01f : a.x - o.x) : (e - o.z) / (fabsf(a.z - o.z) < .01f ? .01f : a.z - o.z); if (u < 0 || u > 1) continue; c = mix3(o, a, u); (x ? c.x : c.z) = e; c.y = b.hi.y + .06f; }   /* over the edge of a roof */
                const float d = len(c - o) + len(a - c); if (d < best && open(o, c) && open(a, c)) { best = d; p.bend = c; p.bent = true; } } }
        if (!p.bent) { endSwing(p.stateT > .25f && p.line >= 1); return; } l = best; }
    if (l > p.reach + 14) endSwing(p.stateT > .25f);
}
void Game::launch() { // both threads taut, then let go: aims where the camera looks
    float k = sat(p.sling), up = clampf(.62f - camPitch * .8f, .26f, 1.15f), s = mixf(20, 36, k); const float ahead = yawOf(flat((sling[0] + sling[1]) * .5f - p.pos)), yaw = ahead + clampf(wrapPi(camYaw - ahead), -1.2f, 1.2f); V3 f = yawDir(yaw); /* the threads pull forwards */ bark(BK_LAUNCH, .3f + .3f * k); p.vel = f * (cosf(up) * s) + V3{0, sinf(up) * s, 0} + flat(p.vel) * .2f; p.yaw = yaw; p.pos.y += .1f; p.move = Move::Air; p.airT = .1f; p.stateT = 0; p.charge = 0; p.sling = 0; p.hardLand = 0; p.chainT = .35f; p.released = true; slingT = .22f;
    shake = .25f + .3f * k; sfx(S_ZIP, .9f, 1.1f - .3f * k); sfx(S_RELEASE); burst(p.pos, 8 + int(k * 10), {.62f,.57f,.5f}, 5, .3f, .5f, false);
}
bool Game::brace() { // both threads out to what he looks at, a wall or the ground, one a little to each side; they stay there until he lets go
    V3 at; if (!aimAt(at, true)) return false; const V3 e = gfx.cam.eye, o = p.pos + V3{0,1.4f,0}, x = norm(cross(gfx.cam.f, V3{0,1,0}), {1,0,0});
    for (int s = 0; s < 2; s++) { V3 q; const V3 to = at + x * (s ? 1.1f : -1.1f); sling[s] = city.skin(e, to, 2, 2, q) && inAim(q, .1f) && city.sees(o, q + norm(o - q) * .3f) ? q : at; } return true;
}
static const float HANG = 2.2f;   // the line above his feet
bool Game::lineReady() const { return inRoom < 0 && !pad.remote && !noPower && !suitOff && p.move == Move::Ground && zipOk && p.pos.y > 4 && len(flat(zipSpot - p.pos)) > 12 && lineFits; }   // across, not straight down
bool Game::lineClear() const { // his whole width has to fit all the way along
    ZipLine l; l.a = p.pos + V3{0, HANG, 0}; l.b = zipSpot + V3{0, HANG, 0}; const V3 feet{0, .4f - HANG, 0};
    for (int i = 0; i < 4; i++) { const V3 u = l.at(i / 4.f), v = l.at((i + 1) / 4.f), s = norm(cross(v - u, {0,1,0})) * (RAD + .25f); if (!city.sees(u, v)) return false; for (int k = -1; k <= 1; k++) for (float h : {1.f, .5f}) if (!city.sees(u + feet * h + s * float(k), v + feet * h + s * float(k))) return false; }
    return true;
}
bool Game::stringLine() { // on a roof: tie a line across to the marked ledge and ride it
    if (!lineReady()) return false; ZipLine l; l.a = p.pos + V3{0, HANG, 0}; l.b = zipSpot + V3{0, HANG, 0};
    if (zipLines.size() >= 3) zipLines.erase(zipLines.begin()); zipLines.push_back(l); p.onLine = int(zipLines.size()) - 1; p.ride = -1; p.along = 0; p.lineV = 9; p.move = Move::Line; p.stateT = 0; p.charge = 0; p.sling = 0; p.chain = 0; p.diving = p.flipping = false; sfx(S_SHOOT); sfx(S_LATCH, .8f); return true;
}
bool Game::grabLine() { // falling past a line: catch it and carry on along it
    if (inRoom >= 0 || suitOff || p.lineT > 0 || p.diving || p.vel.y > 3) return false;
    for (size_t i = 0; i < zipLines.size(); i++) { const ZipLine& l = zipLines[i]; V3 d = l.b - l.a, h = p.pos + V3{0, HANG, 0}; float L = len(d), k = dot(h - l.a, d) / (L * L); if (k < .02f || k > .98f || len(l.at(k) - h) > 1.3f) continue;
        float v = dot(p.vel, d / L); if (fabsf(v) < 3) v = dot(yawDir(p.yaw), d) > 0 ? 6.f : -6.f; p.onLine = int(i); p.ride = -1; p.along = k; p.lineV = v; p.move = Move::Line; p.stateT = 0; p.chain = 0; p.flipping = false; sfx(S_LATCH, .9f); shake = std::max(shake, .15f); return true; }
    return false;
}
void Game::findZip() { // the ledge closest to the middle of the view
    zipOk = lineFits = pullOk = false; if (suitOff || p.move == Move::Zip || p.move == Move::Down) return;
    V3 o = p.pos + V3{0, 1.4f, 0}; float bs = pad.remote ? .86f : -1; const float cone = cosf(HELP); V3 f = gfx.cam.f, e = gfx.cam.eye;
    city.near(o - V3{70, 45, 70}, o + V3{70, 60, 70}, [&](const Box& b, int) {
        if (b.hi.y < 4 || b.hi.x - b.lo.x < 1.5f || b.hi.z - b.lo.z < 1.5f) return;
        float t = clampf(dot(V3{(b.lo.x+b.hi.x)/2, b.hi.y, (b.lo.z+b.hi.z)/2} - e, f), 8, 70); V3 q = e + f * t;
        auto fit = [](float v, float lo, float hi) { return hi - lo < 1.6f ? (lo + hi) / 2 : clampf(v, lo + .7f, hi - .7f); };
        V3 c{fit(q.x, b.lo.x, b.hi.x), b.hi.y, fit(q.z, b.lo.z, b.hi.z)};
        float ex = std::min(c.x - b.lo.x, b.hi.x - c.x), ez = std::min(c.z - b.lo.z, b.hi.z - c.z);           // slide out to the rim facing us
        if (ex > 1.5f && ez > 1.5f) { if (fabsf(o.x - c.x) > fabsf(o.z - c.z)) c.x = o.x < c.x ? b.lo.x + .7f : b.hi.x - .7f; else c.z = o.z < c.z ? b.lo.z + .7f : b.hi.z - .7f; }
        if (!pad.remote) { // the bit of rim nearest to what he looks at
            const float ix = std::min(.7f, (b.hi.x - b.lo.x) / 2), iz = std::min(.7f, (b.hi.z - b.lo.z) / 2), y = b.hi.y + 1; const V3 q0{b.lo.x + ix, y, b.lo.z + iz}, q1{b.hi.x - ix, y, b.hi.z - iz}; float top = -1; for (int i = 0; i < 4; i++) { const V3 a = i == 0 || i == 2 ? q0 : i == 1 ? V3{q0.x, y, q1.z} : V3{q1.x, y, q0.z}, z = i < 1 ? V3{q1.x, y, q0.z} : i == 1 ? q1 : i == 2 ? V3{q0.x, y, q1.z} : q1; const V3 u = z - a, w = a - e; const float uu = dot(u, u), uf = dot(u, f), det = uu - uf * uf; const float s = det < 1e-4f ? 0 : clampf((uf * dot(w, f) - dot(w, u)) / det, 0, 1); const V3 m = a + u * s; const float g = dot(norm(m - e), f); if (g > top) { top = g; c = m - V3{0,1,0}; } } if (top < cone) return; }
        V3 to = c - o; float d = len(to); if (d < 7 || d > 50) return; float k = dot(norm(c + V3{0,1,0} - e), f) - d * .0006f; if (k < bs || !inAim(c + V3{0,.5f,0}, .5f)) return;
        if (city.floorAt(c + V3{0,.3f,0}) > c.y + .2f || !city.sees(o, c + V3{0, 1.3f, 0})) return;
        bs = k; zipSpot = c; zipOk = true;
    });
    lineFits = zipOk && !pad.remote && p.move == Move::Ground && p.pos.y > 4 && lineClear(); // never offers a line that cannot be strung
    findPull();
}
// Where L2 takes him: the ledge if there is one near the middle of the view (above), and else whatever real surface is in the middle of it:
// a wall, which he holds on to, a roof or the ground, which he lands on. Never through anything: the way there must be clear for all of him.
void Game::findPull() {
    if (zipOk) { pullOk = true; pullKind = 0; pullSpot = pullTo = zipSpot; return; }
    if (pad.remote || noPower) return;
    const V3 o = p.pos + V3{0,1.4f,0}, e = gfx.cam.eye, f = gfx.cam.f; const Hit h = city.ray(e + f * (std::max(0.f, dot(o - e, f)) + .5f), f, 60);
    if (h.box < 0) return; const float d = len(h.p - o); if (d < 6 || d > 50 || !city.sees(o, h.p + h.n * .15f)) return;
    V3 seen; if (!city.skin(e, h.p, 2, 1.5f, seen) || len(seen - h.p) > 1) return; // there is something drawn there to hold
    const Box& b = city.boxes[size_t(h.box)]; V3 to = h.p; int kind = 1;
    auto onTop = [&](V3 q) { const float ix = std::min(.45f, (b.hi.x - b.lo.x) / 2), iz = std::min(.45f, (b.hi.z - b.lo.z) / 2); to = {clampf(q.x, b.lo.x + ix, b.hi.x - ix), b.hi.y, clampf(q.z, b.lo.z + iz, b.hi.z - iz)}; kind = b.hi.y > 4 && std::min({to.x - b.lo.x, b.hi.x - to.x, to.z - b.lo.z, b.hi.z - to.z}) < .8f ? 0 : 1; };
    auto clear = [&](V3 q) { bool free = true; city.near(q + V3{-RAD * .9f, .1f, -RAD * .9f}, q + V3{RAD * .9f, 1.7f, RAD * .9f}, [&](const Box&, int) { free = false; }); if (!free) return false; const V3 side = norm(cross(flat(q - p.pos), {0,1,0}), {1,0,0}) * (RAD * .8f); for (int k = -1; k <= 1; k++) for (float up : {.45f, 1.5f}) if (!city.sees(p.pos + side * float(k) + V3{0,up,0}, q + side * float(k) + V3{0,up,0})) return false; return true; };
    if (h.n.y > .5f) { if (b.hi.x - b.lo.x < 1.2f || b.hi.z - b.lo.z < 1.2f) return; onTop(h.p); }
    else if (h.n.y > -.5f) {
        const float wide = fabsf(h.n.x) > .5f ? b.hi.z - b.lo.z : b.hi.x - b.lo.x; if (!b.anchor || wide < 1.2f || b.hi.y - b.lo.y < 2) return;
        bool up = false; if (b.hi.y - h.p.y < 1.3f) { onTop(h.p - h.n * .6f); up = clear(to); } // just under the edge of a roof: up on to it, if the way over the edge is open
        if (!up) { kind = 1; to = h.p + h.n * (RAD + .02f); to.y = h.p.y - 1; const float g = city.floorAt(to + V3{0,.3f,0}); if (to.y < g + .3f) to.y = g; else kind = 2; }
    } else return; // nothing to hold on the underside of things
    if (!clear(to)) return;
    pullOk = true; pullKind = kind; pullSpot = seen; pullTo = to; pullN = h.n;
}
void Game::land(float s) {
    shakeLoad((s - 16) * .024f);
    if (p.diving && s > 20) { bool any = false; for (Foe& f : foes) if (!f.dead && len(f.pos - p.pos) < 6.5f) { any = true; f.shield = 0; strike(f, 30, norm(flat(f.pos - p.pos)) * 10 + V3{0,8,0}, true); } if (any) { slow = .35f; sfx(S_SLAM); shake = 1; shots.push_back({p.pos, {}, 0, true, 1}); } }
    p.move = Move::Ground; p.stateT = 0; p.chain = 0; p.flipping = false; p.diving = false; sfx(s > 14 ? S_LAND : S_STEP, clampf(s / 25, .25f, 1), rng.f(.9f, 1.1f));
    if (s > 17) { p.hardLand = len(flat(p.vel)) > 7 ? .38f : .5f; burst(p.pos, 14, {.62f,.57f,.50f}, 4, .35f, .6f, false, 1); shake = std::min(1.f, s / 50); }
    if (len(flat(p.vel)) > 7) p.roll = s > 17 ? .01f : 0;
}
void Game::playerInput(float dt) {
    V3 w = wish(); bool onG = p.move == Move::Ground; V3 look = yawDir(camYaw); bool tether = (pad.r2 && !noPower) || (fallT >= 100 && fallT < 102.4f && inStage(ST_FALL)); bool jump = hit(&Pad::a), zip = hit(&Pad::l2), atk = hit(&Pad::x), dodge = hit(&Pad::b);
    if (inRoom >= 0) tether = false;
    if (pad.remote) { // two-button layout: click = jump on the ground, thread in the air; play = zip, or strike near a Sentry
        tether = tether || (pad.a && !noPower && !onG && inRoom < 0 && p.move != Move::Zip); bool near = pickFoe(7, -1) >= 0; atk = hit(&Pad::x) && near; zip = hit(&Pad::x) && !near && !(onG && (use != U_NONE || (cur < 0 && nearestAct(3.2f) >= 0))); dodge = false; if (!onG && p.move != Move::Wall) jump = false;
    }
    if (hit(&Pad::r2) || zip || (pad.remote && hit(&Pad::a))) dry = false;
    if (!tether) p.released = true; // one press, one thread: the next needs a new press
    if (p.move == Move::Down || p.move == Move::Hurt) return;
    holdSwitch(dt); if (screen != Screen::Play) return; if (hit(&Pad::r1) && !pad.remote) { if (gadgetsUsable()) useGadget(); else { if (suitOff) note("No gadgets without the suit", "Put it back on to use them"); sfx(S_UI, .5f, .6f); } }
    xHold = pad.x ? xHold + dt : 0;
    if (xHold > .20f && xHold < .6f && p.move == Move::Attack && !launching && p.yankT <= 0 && p.pos.y < city.floorAt(p.pos) + .6f) { launching = true; p.combo = 4; p.stateT = .02f; p.struck = false; sfx(S_WHOOSH, .7f, .8f); } // keep holding: launch
    if (!onG) p.sling = 0; /* a charge is only good for the ground it was made on */ if (onG || p.move == Move::Wall || p.move == Move::Zip || (p.move == Move::Line && (p.ride < 0 || p.aboard)) || (p.move == Move::Swing && p.stateT > .5f)) p.hopped = p.dodged = false; // something real to push off again
    if (jump && onG && (noPower || (inRoom >= 0 && alive() == 0))) { p.vel.y = inRoom >= 0 ? 3.9f : 5.6f; p.move = Move::Air; p.airT = p.stateT = 0; p.coyote = p.jumpT = 0; p.hopped = true; p.released = false; sfx(S_JUMP, .5f, 1.15f); return; } // an ordinary hop
    if (noPower) return; if (inRoom >= 0 && alive() == 0) return;
    if (hit(&Pad::l1) && !suitOff && !(p.focusBar >= 100 && pickFoe(14, -1) >= 0) && p.focusBar >= 35 && p.hp < p.maxHp) { p.focusBar -= 35; p.hp = std::min(p.maxHp, p.hp + 40); sfx(S_PICK, .7f, .8f); burst(p.pos + V3{0,1,0}, 18, {.45f,.85f,.65f}, 3, .12f, .7f, true, -2); }
    if (dodge && p.move != Move::Dodge && p.move != Move::Swing && p.move != Move::Wall && p.move != Move::Zip && p.move != Move::Line) {
        if (onG || (!p.dodged && !suitOff && (p.airT < .5f || pickFoe(12, -1) >= 0))) { if (!onG) p.dodged = true; p.dodgeDir = len(w) > .2f ? norm(w) : -yawDir(p.yaw); bool perfect = false;
            for (Foe& f : foes) if (!f.dead && f.act == 1 && len(f.pos - p.pos) < 6 && f.t > .18f) perfect = true;
            for (Shot& s : shots) if (!s.wave && len(s.p - p.pos) < 7) perfect = true;
            p.move = Move::Dodge; p.stateT = 0; p.invuln = .42f; p.vel = p.dodgeDir * 13.f + V3{0, onG ? 2.5f : 3.f, 0}; sfx(S_WHOOSH, .7f, 1.2f);
            if (perfect) { slow = .9f; p.focusBar = std::min(100.f, p.focusBar + 12); sfx(S_WARN, .4f, .6f); }
            return; }
    }
    if (atk) { attack(); return; }
    if (!suitOff) { // everything here goes through the spools
    if (pad.remote && atk && p.combo >= 2) { int k = dazed(3.2f); if (k >= 0 && foes[size_t(k)].hp < foes[size_t(k)].maxHp * .45f && stringUp(k)) return; }
    if (hit(&Pad::y) && use == U_NONE && !(onG && cur < 0 && tut >= 4 && nearestAct(2.6f) >= 0)) { yank(); return; }
    if (hit(&Pad::l1) && p.focusBar >= 100) { int i = pickFoe(14, -1); if (i >= 0) { p.focusBar = 0; for (size_t k = 0; k < foes.size(); k++) if (!foes[k].dead && len(foes[k].pos - p.pos) < (has(1, 2) ? 13.5f : 9.f)) strike(foes[k], 90, norm(flat(foes[k].pos - p.pos)) * 13 + V3{0,7,0}, true); shake = 1; slow = .5f; sfx(S_SLAM); for (int k = 1; k < 4; k++) burst(p.pos + V3{0,.4f,0}, 20, {.95f,.72f,.35f}, 5.f * k, .16f, .6f, true, 3); return; } }
    if (onG && !pad.remote && pad.l2 && (pad.r2 || p.sling > 0)) { // hold both triggers to brace, let go to launch
        if (p.sling > 0 || brace()) { pullT = 0; p.sling = std::min(1.f, p.sling + dt / .75f); p.yaw = wrapPi(p.yaw + wrapPi(camYaw - p.yaw) * damp(14, dt)); p.charge = 0; return; } dryFire(); }
    if (onG && p.sling > 0) { if (p.sling > .12f) { launch(); return; } p.sling = 0; }
    if (zip && p.move != Move::Zip && p.move != Move::Line && grabDrone()) return;
    bool pull = zip && pullOk && p.move != Move::Zip; if (zip && !pullOk && p.move != Move::Zip) dryFire(); // nothing there to hold: thin air takes no thread
    if (pull && onG && !zipOk) { pullT = .12f; pull = false; } // on the ground, a moment for R2 to join it and make a launch instead
    if (pullT > 0) { if (!onG || pad.r2 || !pullOk) pullT = 0; else if ((pullT -= dt) <= 0) { pullT = 0; pull = true; } }
    if (pull) {
        p.zipKind = pullKind; p.zipN = pullN; p.clung = false; p.move = Move::Zip; p.stateT = 0; p.zipFrom = p.pos; p.zipTo = pullTo; const V3 o = p.pos + V3{0,1.4f,0}; if (!pullKind) { const V3 x = norm(cross(flat(p.zipTo - o), {0,1,0}), {1,0,0}) * .25f; for (int i = 0; i < 2; i++) { const V3 q = p.zipTo + (i ? x : -x); if (!city.skin(o, q, 3, .1f, p.hook[i]) && !city.skin(q + V3{0,1.5f,0}, q, 1.5f, .3f, p.hook[i])) p.hook[i] = q; } } /* the wall or the ledge he sees, one for each hand */
        else { const V3 x = norm(fabsf(pullN.y) > .5f ? cross(flat(pullSpot - p.pos), {0,1,0}) : cross({0,1,0}, pullN), {1,0,0}) * .25f; for (int i = 0; i < 2; i++) { const V3 q = pullSpot + (i ? x : -x); if (!city.skin(q + pullN, q, .9f, .3f, p.hook[i]) || !city.sees(o, p.hook[i] + norm(o - p.hook[i]) * .3f)) p.hook[i] = pullSpot; } } /* both ends on the very surface in the middle */ p.zipBoost = 0; p.diving = false; p.flipping = false; p.vel = {}; sfx(S_ZIP); sfx(S_SHOOT, .6f, 1.3f); if (tut == 3) tutCount++; return;
    }
    } else if (zip) dryFire();
    switch (p.move) {
    case Move::Ground:
        if (jump) { // up at once; holding the button keeps pushing
            p.vel.y = 8.8f; p.jumpT = .30f; p.vel += norm(flat(p.vel), {0,0,0}) * 2.5f; p.charge = 0; p.move = Move::Air; p.airT = 0; p.stateT = 0; p.coyote = 0; p.hardLand = 0; p.released = !pad.remote && !pad.r2; p.chainT = .35f; sfx(S_JUMP, .8f); burst(p.pos + V3{0,.1f,0}, 5, {.6f,.56f,.5f}, 1.8f, .18f, .35f, false); if (tut == 1) tutCount++;
        } break;
    case Move::Air: case Move::Attack:
        if (jump && p.coyote > 0) { p.vel.y = 9.5f; p.jumpT = .22f; p.coyote = 0; sfx(S_JUMP); break; }
        if (jump && !pad.remote && !p.hopped && p.move == Move::Air && p.airT > .10f && p.vel.y < 5) { p.hopped = true; p.diving = false; p.vel.y = std::max(p.vel.y, 6.5f); p.jumpT = 0; p.flipping = true; p.roll = 0; sfx(S_JUMP, .7f, 1.25f); break; } // once more in the air, and only a little
        if (!pad.a) p.jumpT = 0;
        p.diving = pad.b && p.airT > .45f && p.move == Move::Air && !pad.remote; if (p.diving) p.flipping = false;
        if (tether && p.released && p.move == Move::Air && p.chainT <= 0 && p.airT > .12f && p.rest <= 0) { startSwing(); if (p.move == Move::Swing) p.released = false; else p.chainT = .10f; } break; // nothing in reach yet: this press keeps looking
    case Move::Swing: if (!tether) endSwing(p.stateT > .25f); else if (jump) { const bool held = p.stateT > .25f && !suitOff; endSwing(held); if (held) p.vel.y += 4; } break;
    case Move::Wall:
        if (jump || (pad.remote && hit(&Pad::a))) { V3 out = p.wallN; p.vel = out * 9 + V3{0, 10.5f, 0} + w * 7 + flat(p.vel) * .55f; p.move = Move::Air; p.airT = .2f; p.released = false; p.chainT = .4f; p.stateT = 0; p.wallT = -.35f; sfx(S_JUMP); burst(p.pos + V3{0,.6f,0}, 6, {.6f,.55f,.5f}, 2, .2f, .4f, false); }
        else if (tether && !pad.remote && p.stateT > .18f && len(w) > .5f && dot(norm(w), p.wallN) > .3f) { float s = std::max(len(p.vel) * .95f, 17.f); p.vel = norm(norm(w) + p.wallN * .5f) * s + V3{0, 7.5f, 0}; p.move = Move::Air; p.airT = .2f; p.released = false; p.chainT = .2f; p.stateT = 0; p.wallT = -.35f; sfx(S_JUMP); }
        else if ((!tether && !pad.remote && (!p.clung || noPower)) || (p.clung && hit(&Pad::b))) { p.clung = false; p.vel = p.vel * .7f + p.wallN * 2.5f; p.move = Move::Air; p.airT = .1f; p.stateT = 0; p.wallT = -.25f; } break;
    case Move::Zip: if (jump) p.zipBoost = .35f; break;
    case Move::Line: if (p.ride >= 0) { if (jump || dodge || atk || (pad.remote && (hit(&Pad::a) || hit(&Pad::x)))) letGo(jump || (pad.remote && hit(&Pad::a)), atk || (pad.remote && hit(&Pad::x))); break; } if (jump || dodge) { p.vel += V3{0, jump ? 11.f : 0.f, 0}; p.move = Move::Air; p.airT = .15f; p.stateT = 0; p.lineT = .6f; p.released = !pad.r2; sfx(jump ? S_JUMP : S_RELEASE); } break;
    default: break;
    }
    (void)look;
}
void Game::stepPlayer(float dt) {
    if (p.move != Move::Wall) p.clung = false;
    V3 w = wish(); float in = len(w); p.stateT += dt; p.airT += dt; p.invuln -= dt; p.coyote -= dt; p.hardLand -= dt; p.comboT -= dt; p.regen += dt; p.zipBoost -= dt; p.chainT -= dt; p.lineT -= dt; p.rest -= dt; if (p.jumpT > 0) { p.jumpT -= dt; if (p.move == Move::Air) p.vel.y += 35 * dt; } noAnchor -= dt; p.line = std::min(1.f, p.line + dt * 9);
    if (p.wallT < 0) p.wallT = std::min(0.f, p.wallT + dt);
    if (p.regen > 7 && p.hp > 0) p.hp = std::min(p.maxHp, p.hp + dt * 6);
    if (p.comboT <= 0 && p.move != Move::Attack) p.combo = 0;
    bool ground = false; V3 wall{}; const float vy0 = p.vel.y; V3 v0 = p.vel;
    auto turn = [&](float rate) { if (in > .1f) p.yaw = wrapPi(p.yaw + wrapPi(yawOf(w) - p.yaw) * damp(rate, dt)); };
    switch (p.move) {
    case Move::Ground: {
        bool sprint = (pad.r2 && !pad.remote) || (pad.remote && in > .85f); float top = (sprint ? 15.5f : 8.5f) * in * (p.hardLand > 0 && len(flat(p.vel)) < 7 ? .15f : 1) * (p.charge > .1f ? .8f : 1); if (inRoom >= 0) top = (alive() ? 6.5f : 3.3f) * in; else if (suitOff && !sprint) top = 4.5f * in; /* walks like anybody else unless he means it */ if (p.crouch) top = (inRoom >= 0 ? 1.7f : 2.6f) * in;
        V3 h = flat(p.vel), t = w * (in > .01f ? top / in : 0); float hs = len(h); if (p.sling > 0) t = {};
        if (hs > top + 1.5f && p.sling <= 0) { V3 dir = in > .1f ? rotY(h / hs, clampf(wrapPi(yawOf(w) - yawOf(h)), -2.8f * dt, 2.8f * dt)) : h / hs; float n = std::max(top, hs - ((hs - top) * 6 + (in > .1f ? 9.f : 24.f)) * dt); p.vel = {dir.x * n, p.vel.y, dir.z * n}; }
        else p.vel += (t - h) * damp(len(t) > hs ? 7.f : 9.f, dt);
        turn(11); p.vel.y -= GRAV * dt; p.vel.y = std::max(p.vel.y, -4.f); break; }
    case Move::Air: {
        float g = p.vel.y < 0 ? GRAV * 1.05f : GRAV; if (p.diving) g = GRAV * 1.75f; p.vel.y -= g * dt; p.vel.y = std::max(p.vel.y, noPower ? -21.f : p.diving ? -46.f : -36.f); if (has(0, 3) && !suitOff && pad.a && !pad.remote && !p.diving && p.airT > .5f && p.vel.y < -6) { p.vel.y += (-6 - p.vel.y) * damp(7, dt); p.vel += yawDir(p.yaw) * (len(flat(p.vel)) < 19 ? 9 * dt : 0); }
        V3 h = flat(p.vel); float s = len(h);
        if (in > .1f) { if (s > 11) { float a = wrapPi(yawOf(w) - yawOf(h)); V3 nh = rotY(h, clampf(a, -1, 1) * 2.3f * dt); if (fabsf(a) > 2.2f) nh *= 1 - .9f * dt; p.vel = {nh.x, p.vel.y, nh.z}; } else { V3 t = w * 11; p.vel += (t - h) * damp(2.6f, dt); } turn(6); }
        if (s > 8) p.yaw = wrapPi(p.yaw + wrapPi(yawOf(h) - p.yaw) * damp(8, dt)); if (s > 28) { p.vel.x *= 1 - .35f * dt; p.vel.z *= 1 - .35f * dt; } break; }
    case Move::Swing: {
        if (suitOff) p.rest = REST; /* counts from the moment it is gone, however it ended */ V3 o = p.pos + V3{0, 1.2f, 0}, d = o - p.pivot; float l = std::max(len(d), .1f); V3 n = d / l; p.vel.y -= 26 * dt;
        V3 h = norm(flat(p.vel), yawDir(p.yaw)); float s = len(p.vel);
        if (in > .1f) { // steer: the whole arc turns with us, pivot included, so even a hard turn stays one swing
            float a = wrapPi(yawOf(openWay(w / in, h, len(flat(p.vel)))) - yawOf(h)), rate = mixf(1.35f, 3.3f, sat((fabsf(a) - .3f) / 1.1f)), k = clampf(a * 3 * dt, -rate * dt, rate * dt); p.vel = rotY(p.vel, k) * (1 - .07f * fabsf(k)); p.pivot = o + rotY(p.pivot - o, k); }
        // The thread pulls from the moment it lands, so the drop bends into the arc instead of snapping tight.
        h = norm(flat(p.vel), yawDir(p.yaw)); if (suitOff && len(p.vel) > SLOW) p.vel *= mixf(1, SLOW / len(p.vel), damp(2, dt)); float drive = (in > .1f || pad.remote ? 1.f : .5f) * (suitOff ? .35f : 1); if (dot(o - p.pivot, h) < 2) p.vel -= n * (10 * std::max(0.f, 1 - s / 33) * dt); p.vel += norm(p.vel, h) * (8 * drive * std::max(0.f, 1 - s / 32) * dt);
        // Length: keep the bottom of the arc clear of whatever is below and just ahead, and take up slack once we are past the pivot.
        float fl = std::max(city.floorAt(p.pos + V3{0, .5f, 0}), city.floorAt(p.pos + h * (s * .3f) + V3{0, 2, 0})), want = std::max(9.f, std::min(p.ropeMax, p.pivot.y - fl - 4.8f));
        if (p.rope > want) { float r0 = p.rope; p.rope = std::max(want, p.rope - (10 + s * .55f) * dt); p.lowArc = true; if (s < 28) p.vel *= 1 + (r0 / p.rope - 1) * .3f; }
        if (dot(o - p.pivot, h) > 0) p.rope = std::min(p.rope, std::max(l + 1.5f, 10.f));
        if (p.pos.y < fl + 2.2f && p.vel.y < 0) { p.vel.y *= 1 - 9 * dt; p.vel += h * 5 * dt; }
        p.pos += p.vel * dt; o = p.pos + V3{0, 1.2f, 0}; d = o - p.pivot; l = std::max(len(d), .1f); n = d / l;
        if (l > p.rope) p.pos -= n * std::min(l - p.rope, 26 * dt);
        { float rad = dot(p.vel, n), most = l >= p.rope ? 0 : sqrtf(2 * 38 * (p.rope - l)); if (rad > most) { float before = len(p.vel); p.vel -= n * (rad - most); float now = len(p.vel); if (now > .5f) p.vel *= mixf(1, before / now, .95f); } }
        p.yaw = wrapPi(p.yaw + wrapPi(yawOf(h) - p.yaw) * damp(9, dt));
        float ahead = dot(o - p.pivot, h), below = p.pivot.y - o.y;
        // Held to the top of the arc, the thread lets go by itself. The next one waits for a new press.
        p.peak = std::max(p.peak, len(p.vel)); bool top = ahead > 0 && p.vel.y > 0 && (atan2f(ahead, std::max(below, .01f)) > .72f || (p.stateT > .5f && len(p.vel) < std::max(14.f, p.peak * .62f))); if (top || p.stateT > 6) { endSwing(top); }
        break; }
    case Move::Wall: {
        p.wallT += dt; V3 n = p.wallN, up{0,1,0}, side = cross(up, n); float vert = 0, hor = 0;
        if (in > .1f) { vert = -dot(w, n); hor = dot(w, side); if (vert < -.5f && fabsf(hor) < .4f) vert = -1; } else if (pad.remote) vert = 1;
        float carry = len(p.vel); V3 t = up * vert * std::max(19.f, carry * .97f) + side * hor * std::max(21.f, carry * .97f); if (pad.r2) p.clung = false; if (in < .1f && !pad.remote) t = up * (p.clung ? 0.f : -1.f); p.vel += (t - p.vel) * damp(carry > 21 ? 2.4f : 5.f, dt); p.vel -= n * 3;
        if (len(p.vel) > 2) p.yaw = yawOf(fabsf(hor) > .3f ? side * hor : -n);
        break; }
    case Move::Zip: {
        V3 to = p.zipTo + V3{0, .25f, 0} - p.pos; float d = len(to), s = std::min(16 + p.stateT * 110, 36.f); V3 u = norm(to); p.yaw = yawOf(flat(to));
        if (p.zipKind && p.stateT > 2.5f) { p.move = Move::Air; p.airT = .1f; p.stateT = 0; p.vel = u * 4; return; } /* only a ledge is sure enough to be jumped to */
        if (p.zipKind == 2 && d <= s * dt + .3f) { p.pos = p.zipTo; p.vel = {}; p.move = Move::Wall; p.wallN = p.zipN; p.wallT = 0; p.stateT = 0; p.clung = true; p.released = false; p.diving = p.flipping = false; sfx(S_LAND, .6f, 1.3f); return; } // on a wall he holds on, and there is no leaping off the end of the pull
        if (d <= s * dt + .3f || p.stateT > 2.5f) { p.pos = p.zipTo + V3{0, .02f, 0}; V3 f = norm(flat(p.zipTo - p.zipFrom), yawDir(p.yaw));
            if (p.zipBoost > 0 || (pad.a && !pad.remote)) { p.vel = f * 27 + V3{0, 13, 0}; p.move = Move::Air; p.airT = .1f; p.flipping = true; p.roll = 0; sfx(S_JUMP, 1, .8f); sfx(S_RELEASE); shake = .3f; burst(p.pos, 10, {.62f,.57f,.5f}, 4, .3f, .5f, false); }
            else { p.vel = {}; p.move = Move::Ground; p.zipPerch = p.zipKind == 0; p.airT = 0; sfx(S_LAND, .5f, 1.3f); } p.stateT = 0; return; }
        p.vel = u * s; p.pos += p.vel * dt; return; }
    case Move::Line: {
        if (p.ride >= 0) { rideDrone(dt); return; }
        if (p.onLine < 0 || p.onLine >= int(zipLines.size()) || noPower) { p.move = Move::Air; p.stateT = 0; return; }
        const ZipLine& l = zipLines[p.onLine]; V3 d = l.b - l.a; float L = len(d), way = p.lineV < 0 ? -1.f : 1.f, fall = -d.y / L * way, sp = fabsf(p.lineV);
        sp += (GRAV * .6f * fall + 5 - sp * .16f) * dt; sp = clampf(sp, 8, 36);                                      // downhill he slides, uphill he hauls himself along
        p.lineV = sp * way; p.along += p.lineV * dt / L; V3 u = d / L * way; p.yaw = yawOf(flat(u)); p.vel = u * sp; if (int(p.stateT * 5) != int((p.stateT - dt) * 5)) burst(p.pos + V3{0, HANG, 0}, 1, {.95f,.72f,.35f}, 2, .05f, .25f, true);
        if (p.along >= 1 || p.along <= 0) { V3 e = (p.along >= 1 ? l.b : l.a) - V3{0, HANG - .02f, 0}; p.pos = e; p.lineT = .6f; p.stateT = 0; if (sp > 16) { p.vel = flat(u) * sp * .8f + V3{0, 7, 0}; p.move = Move::Air; p.airT = .1f; sfx(S_RELEASE); } else { p.vel = flat(u) * 4; p.move = Move::Ground; p.airT = 0; sfx(S_LAND, .5f, 1.2f); } return; }
        p.pos = l.at(p.along) - V3{0, HANG, 0}; return; }
    case Move::Dodge: p.vel.y -= GRAV * dt; p.vel = V3{p.vel.x * (1 - 1.8f * dt), p.vel.y, p.vel.z * (1 - 1.8f * dt)}; if (p.stateT > .40f) { p.move = Move::Air; p.airT = .3f; } break;
    case Move::Attack: {
        if (p.target >= 0 && p.target < int(foes.size()) && !foes[p.target].dead && !p.struck) { V3 to = foes[p.target].pos - p.pos; float d = len(to), reach = foes[p.target].rig.scale > 1.3f ? 1.75f : 1.10f; p.yaw = yawOf(flat(to)); p.vel = d > reach ? norm(to) * std::min(24.f, (d - reach) / .09f) : norm(flat(to)) * ((d - reach) / .12f); }
        else { p.vel = p.vel * (1 - 7 * dt); p.vel.y -= GRAV * .35f * dt; }
        float dur = .36f; if (p.stateT > .15f && !p.struck) { bool any = false; int c = (p.combo - 1) & 3; V3 f = yawDir(p.yaw);
            for (Foe& k : foes) if (!k.dead) { V3 to = k.pos - p.pos; float d = len(to); if (d < (k.rig.scale > 1.3f ? 3.1f : 2.4f) && (d < 1.2f || dot(norm(flat(to)), f) > .3f)) { strike(k, c == 3 ? 24 : 13, f * (c == 3 ? 11 : 2.6f) + V3{0, c == 3 ? 6.f : 1, 0}, c == 3); any = true; if (launching && k.kind < FOE_BRUTE && !k.dead) { k.vel = V3{0,12.5f,0} + f * 1.5f; k.air = true; k.stun = 1.6f; } if (c != 3) break; } }
            if (any && launching) { p.vel = {0, 12.5f, 0}; p.pos.y += .1f; p.move = Move::Air; p.airT = .2f; p.stateT = 0; p.struck = true; launching = false; break; } if (any && p.pos.y > city.floorAt(p.pos) + 1.2f) p.vel.y = 3.2f;
            if (any || p.stateT > .24f) p.struck = true; }
        if (p.stateT > dur) { launching = false; p.move = Move::Air; p.airT = .2f; p.stateT = 0; } break; }
    case Move::Hurt: p.vel.y -= GRAV * dt; if (p.stateT > .45f) { p.move = Move::Air; p.airT = .3f; } break;
    case Move::Down: p.vel = V3{p.vel.x * (1 - 3 * dt), p.vel.y - GRAV * dt, p.vel.z * (1 - 3 * dt)}; if (p.stateT > 2.6f) { if (cur >= 0) finishAct(false, "You were knocked out."); p.hp = p.maxHp; reset(lastSafe); return; } break;
    }
    if (p.move == Move::Swing || (p.move == Move::Air && !(pad.r2 && !p.released && false))) { // flow: ease the path around a building instead of into it
        V3 h = flat(p.vel); float hs = len(h); if (hs > 9) { h = h / hs; float look = hs * .85f + 4; V3 o = p.pos + V3{0, 1, 0}; V3 side = cross({0,1,0}, h); Hit c = city.ray(o, h, look);
            bool meant = in > .5f && c.box >= 0 && dot(norm(w), c.n) < -.86f && dot(h, c.n) < -.86f && c.t < hs * .45f;   // running straight at it on purpose
            if (c.box >= 0 && fabsf(c.n.y) < .5f && !meant) { Hit a = city.ray(o, norm(h + side * .7f), look * 1.6f), b = city.ray(o, norm(h - side * .7f), look * 1.6f); float da = a.t, db = b.t; if (fabsf(da - db) < 2) { float t = dot(cross(c.n, {0,1,0}), h); (void)t; da += dot(side, w) * 6; }
                float ask = in > .3f ? wrapPi(yawOf(openWay(norm(w), h, hs)) - yawOf(h)) : 0, urge = clampf(1.6f - c.t / look, .3f, 1.6f) * clampf(hs / 16, .8f, 2.2f), k = (fabsf(ask) > .4f ? (ask > 0 ? 1.f : -1.f) : da > db ? 1.f : -1.f) * urge * 1.7f * dt; p.vel = rotY(p.vel, k); if (p.move == Move::Swing) { V3 o2 = p.pos + V3{0,1.2f,0}; p.pivot = o2 + rotY(p.pivot - o2, k); } }
        } }
    if (p.move == Move::Air && !zipLines.empty() && grabLine()) return;
    if (p.move == Move::Swing || (p.move == Move::Air && !p.diving)) { float l = len(p.vel); if (l > TOP_SPEED + 2) p.vel *= mixf(1, (TOP_SPEED + 2) / l, damp(14, dt)); } // a long dive still turns into a fast swing, for a moment
    const float yWas = p.pos.y, rise = p.vel.y; if (p.move != Move::Swing) p.pos += p.vel * dt;
    bool wasGround = p.move == Move::Ground; collide(p.pos, p.vel, RAD, TALL, &wall, &ground);
    if (p.move == Move::Wall && rise > .12f && p.pos.y - yWas < rise * dt * .3f) { p.blockT += dt; if (p.blockT > .12f) { p.blockT = 0; float out = 0; while (out < 1.6f && city.ray(p.pos + p.wallN * (out - RAD) + V3{0, TALL - .2f, 0}, {0,1,0}, 2.6f).box >= 0) out += .1f; const bool round = out < 1.6f; if (round) p.pos += p.wallN * (out + .06f); p.vel = p.wallN * (round ? 1.2f : 7.5f) + V3{0, round ? 13.f : 9.5f, 0}; p.move = Move::Air; p.airT = .1f; p.stateT = 0; p.wallT = -.45f; sfx(S_JUMP, .7f); } } else p.blockT = 0; // an awning or ledge overhead: hop out and round it
    if (p.move == Move::Wall) {
        V3 c = p.pos + V3{0, .9f, 0}; Hit h = city.ray(c, -p.wallN, 1.3f);
        if (h.box < 0) { // ran past the edge: vault onto the roof, or carry on through the air
            if (v0.y > 4) { p.vel = {0, 6 + v0.y * .42f, 0}; p.vel -= p.wallN * (5 + v0.y * .62f); } p.move = Move::Air; p.airT = .15f; p.wallT = -.2f; p.stateT = 0; p.released = false; p.chainT = .45f; }
        else if (ground) { p.move = Move::Ground; p.stateT = 0; }
        return;
    }
    if (len(wall) > .5f && !ground && (p.move == Move::Swing || p.move == Move::Air) && len(flat(v0)) > 7) {
        float top = city.floorAt(p.pos - wall * .9f + V3{0, 1.7f, 0});
        if (top > p.pos.y - .1f && top - p.pos.y < 2.2f) { p.pos.y = top + .06f; p.pos -= wall * .25f; p.vel = V3{v0.x, 0, v0.z} * .97f + V3{0, std::max(v0.y, 3.5f), 0}; sfx(S_STEP, .5f, 1.2f); return; }   // over a ledge at knee or chest height
        V3 hd = norm(flat(v0)); bool meant = dot(hd, wall) < -.80f && (in < .4f || dot(norm(w), wall) < -.80f);
        if (!meant && (p.move == Move::Swing || pad.r2 || pad.remote)) { // brushing a building turns us along it, whichever way the stick leans
            V3 al = in > .4f ? w - wall * dot(w, wall) : V3{}; if (len(al) < .3f) al = hd - wall * dot(hd, wall); al = norm(al); float hs = len(flat(v0)), bend = fabsf(wrapPi(yawOf(al) - yawOf(hd))), k = wrapPi(yawOf(al) - yawOf(hd));
            p.vel = al * (hs * (1 - .10f * std::min(bend, 1.6f))) + wall * 2.5f + V3{0, v0.y, 0}; if (p.move == Move::Swing) { V3 o = p.pos + V3{0,1.2f,0}; p.pivot = o + rotY(p.pivot - o, k) + wall * 1.2f; }
            if (bend > .5f) { sfx(S_LAND, .6f, 1.2f); burst(p.pos + V3{0,.6f,0} - wall * .4f, 8, {.62f,.57f,.5f}, 3, .22f, .4f, false); shake = std::max(shake, .22f); } return; }
    }
    bool hold = !noPower && (pad.remote ? true : pad.r2);
    if (len(wall) > .5f && !ground && hold && p.wallT >= 0 && (p.move == Move::Air || p.move == Move::Swing || (wasGround && pad.r2 && in > .4f && dot(w, wall) < -.5f)) && city.ray(p.pos + V3{0, 1.3f, 0}, -wall, 1.4f).box >= 0) {
        float s = len(v0); p.move = Move::Wall; p.wallN = wall; p.wallT = 0; p.stateT = 0; p.diving = false; p.flipping = false; V3 along = v0 - wall * dot(v0, wall); p.vel = along * .9f + V3{0, clampf(s * .6f, 7, 25), 0}; p.released = false; sfx(S_LAND, .6f, 1.3f); shake = std::max(shake, .2f); return; }
    if (wasGround && ground && len(wall) > .5f && hold && pad.r2 && in > .4f && dot(w, wall) < -.6f && city.ray(p.pos + V3{0, 1.6f, 0}, -wall, 1.2f).box >= 0) { p.move = Move::Wall; p.wallN = wall; p.wallT = 0; p.stateT = 0; p.vel = {0, std::max(12.f, len(flat(v0)) * .85f), 0}; p.pos.y += .3f; return; }
    if (ground) {
        if (p.move == Move::Air || p.move == Move::Swing) land(-vy0);
        if (p.move == Move::Ground) { p.coyote = .12f; if (p.pos.y > .1f) lastSafe = p.pos; }
    } else if (p.move == Move::Ground && city.floorAt(p.pos) < p.pos.y - .35f) { p.move = Move::Air; p.airT = 0; p.stateT = 0; p.charge = 0; if (pad.r2 && !pad.remote) { p.released = false; p.chainT = .4f; } }
    if (p.pos.y < -1.8f) { burst({p.pos.x, -2.5f, p.pos.z}, 40, {.75f,.85f,.88f}, 9, .4f, 1, false); sfx(S_SLAM, .7f, 1.5f); note("Fished out of the harbour"); reset(lastSafe); }
}
void Game::reset(V3 at) { clearDevices(); leftOn = false; p.pos = at + V3{0, .05f, 0}; p.vel = {}; p.move = Move::Ground; p.stateT = 0; p.charge = 0; p.rig.pos = p.pos; p.rig.up = {0,1,0}; p.flipping = p.diving = false; p.crouch = false; p.low = p.changeT = 0; camInit = false; p.invuln = 1.5f; for (auto& s : scarf) for (V3& q : s) q = p.pos + V3{0,1.5f,0}; for (auto& s : scarfV) for (V3& q : s) q = {}; }

void Game::posePlayer(float dt) {
    Rig& r = p.rig; float s = len(p.vel), hs = len(flat(p.vel)); V3 up{0,1,0}, f = yawDir(p.yaw); float blend = 12; r.ropeArm[0] = r.ropeArm[1] = false; float old = r.phase;
    float flip = 0;
    switch (p.move) {
    case Move::Ground:
        if (p.zipPerch && hs < 1 && len(wish()) < .1f) r.set(Anim::Crouch); else { p.zipPerch = false;
            if (p.roll > 0) { p.roll += dt * 2.6f; r.set(Anim::Tuck); flip = p.roll * 2 * PI; blend = 20; if (p.roll >= 1) p.roll = 0; }
            else if (p.charge > .12f && hs < 3) r.set(Anim::Crouch); else if (p.sling > 0) { r.set(Anim::Brace); blend = 16; r.ropeArm[0] = r.ropeArm[1] = true; r.ropeTo = (sling[0] + sling[1]) * .5f; } else if (p.hardLand > 0 && hs < 6) { r.set(Anim::Crouch); blend = 25; }
            else if (p.changeT > 0) { r.set(Anim::Crouch); blend = 14; } else if (p.crouch) { crouchPose(dt, hs); break; }
            else if (inRoom >= 0 && hs > .35f && hs < 4) { r.set(Anim::Walk); blend = 14; r.phase += dt * 2 * PI * hs / (1.05f + .22f * hs); if (int(old / PI) != int(r.phase / PI)) sfx(S_STEP, .14f, rng.f(.7f, .85f)); }
            else if (hs > .8f) { r.set(Anim::Run); blend = 30; r.phase += dt * 2 * PI * hs / (1.7f + .24f * std::min(hs, 18.f)); if (int(old / PI) != int(r.phase / PI)) sfx(S_STEP, clampf(hs / 26, .15f, .5f), rng.f(.85f, 1.15f)); }
            else { r.set(foes.empty() || unnoticed() || pickFoe(12, -1) < 0 ? Anim::Idle : Anim::Guard); r.phase += dt * 4; } }
        { float turnRate = wrapPi(yawOf(len(wish()) > .2f ? wish() : f) - p.yaw); up = norm(V3{0,1,0} + cross(f, V3{0,1,0}) * -turnRate * hs * .012f); } break;
    case Move::Air:
        if (noPower && inStage(ST_FALL)) { r.set(Anim::Limp); up = norm(yawDir(camYaw + .35f * sinf(fallT * .8f)) + V3{0,-.22f,0}); f = norm(V3{0,1,0} - up * up.y); blend = 5; break; }
        if (p.flipping) { p.roll += dt * 1.75f; r.set(Anim::Tuck); flip = p.roll * 2 * PI; if (p.roll >= 1) { p.flipping = false; p.roll = 0; } }
        else if (p.diving) { r.set(Anim::Dive); r.phase += dt * 14; V3 d = norm(p.vel); up = d; f = norm(cross(cross(f, {0,1,0}), d) * -1.f); if (dot(f, V3{0,-1,0}) < 0) f = -f; blend = 8; }
        else { r.set(p.vel.y > (inRoom >= 0 ? .5f : 3) ? Anim::Rise : Anim::Fall); r.phase += dt * 9; up = norm(V3{0,1,0} + f * clampf(hs * .012f, 0, .45f)); blend = p.airT < .3f ? 18 : 7; } break;
    case Move::Swing: {
        V3 o = p.pos + V3{0,1.2f,0}, rope = norm(p.pivot - o), h = norm(flat(p.vel), f); float ph = sat(.5f + dot(o - p.pivot, h) / std::max(p.rope, 1.f) * .75f); r.set(Anim::Swing); r.phase = ph; up = norm(rope + V3{0,.35f,0}); f = norm(h - up * dot(h, up)); blend = 8;
        r.ropeArm[p.arm] = true; r.ropeTo = p.bent ? p.bend : p.anchor; break; }
    case Move::Wall: {
        r.set(Anim::WallRun); blend = 24; r.phase += dt * 2 * PI * s / (1.6f + .28f * std::min(s, 20.f)); if (int(old / PI) != int(r.phase / PI)) sfx(S_STEP, .45f, rng.f(1.1f, 1.4f)); V3 v = p.vel - p.wallN * dot(p.vel, p.wallN); up = norm(p.wallN + V3{0,.12f,0}); f = len(v) > 1.5f ? norm(v) : V3{0,1,0}; if (len(v) < 1.5f) { r.set(Anim::Crouch); if (loadOn && loadWho >= 0) { r.set(Anim::Zip); up = {0,1,0}; f = -p.wallN; } /* upright against the wall, so that whoever is on his back sits as they should */ } break; }
    case Move::Zip: { r.set(Anim::Zip); V3 d = norm(p.vel); up = norm(V3{0,1,0} * .55f + d * .8f); r.ropeArm[0] = r.ropeArm[1] = true; r.ropeTo = p.zipTo; blend = 16; break; }
    case Move::Line: { r.set(Anim::Zip); V3 d = norm(p.vel, f); up = norm(V3{0,1,0} - flat(d) * .28f); f = norm(flat(d), f); r.ropeArm[0] = r.ropeArm[1] = true; r.ropeTo = p.ride >= 0 && p.ride < int(foes.size()) ? foes[p.ride].pos : p.pos + V3{0, HANG, 0} + d * .25f; blend = 14; break; }
    case Move::Dodge: r.set(Anim::Dodge); flip = p.stateT / .40f * 2 * PI * (dot(p.dodgeDir, f) >= -.1f ? 1 : -1); blend = 22; break;
    case Move::Attack: { static const Anim a[] = {Anim::Punch1, Anim::Punch2, Anim::Kick, Anim::Upper}; r.set(p.yankT > 0 ? Anim::Yank : a[(p.combo - 1) & 3]); r.phase = p.stateT / .36f; blend = 26; break; }
    case Move::Hurt: r.set(Anim::Hurt); blend = 20; break;
    case Move::Down: r.set(Anim::Down); up = norm(mix3({0,1,0}, -f, sat(p.stateT * 3)) + V3{0,.02f,0}); f = V3{0,1,0}; if (p.stateT < .15f) f = yawDir(p.yaw); break;
    }
    if (p.yankT > 0) { p.yankT -= dt; }
    if (p.useT > 0) { p.useT -= dt; if (p.move == Move::Ground || p.move == Move::Air || p.move == Move::Attack) { r.ropeArm[1] = true; r.ropeTo = p.useAt; } } // the arm with the gadget goes out
    float k = damp(p.move == Move::Dodge || p.move == Move::Attack ? 25 : 13, dt); r.up = norm(mix3(r.up, up, k), up); r.fwd = norm(mix3(r.fwd, f, k), f); if (fabsf(dot(r.up, r.fwd)) > .98f) r.fwd = f;
    r.flip = flip; r.pos = p.pos;
    if (p.move == Move::Wall || (p.move == Move::Air && p.airT < .7f)) { V3 n = p.wallN; r.pos += n * std::max(0.f, .97f * dot(r.up, n) - RAD); } // the further he leans out from a wall, the further his hips are from it: soles on the brick, never through it
    if (p.move == Move::Down) r.pos.y -= .75f * sat(p.stateT * 3); if (r.cur == Anim::Limp) r.pos = p.pos + V3{0,1.3f,0} - r.up * .95f;
    if (p.crouch && p.move == Move::Ground && r.cur == Anim::Crouch && p.changeT <= 0 && p.roll <= 0 && p.hardLand <= 0) { r.time += dt; r.solve(); r.swing(dt); } else r.update(dt, hs, blend); // crouchPose has already bent him
    float brick = RAD; if (p.move != Move::Wall) { brick = -1; if (p.move == Move::Air && p.airT < 1.f && len(p.wallN) > .5f) { Hit h = city.ray(p.pos + V3{0,.9f,0}, -p.wallN, 1.3f); if (h.box >= 0) brick = h.t; } }
    if (brick > 0) { // whatever still pokes into the brick pushes the whole of him out
        float in = 0; auto part = [&](Joint j, V3 off) { in = std::max(in, .02f - brick - dot(r.at(j, off) - p.pos, p.wallN)); }; for (Joint j : {J_FOOT_L, J_FOOT_R}) { part(j, {0,-.07f,.17f}); part(j, {0,-.07f,-.06f}); } for (Joint j : {J_HAND_L, J_HAND_R}) { part(j, {0,-.14f,0}); part(j, {}); } for (Joint j : {J_FARM_L, J_FARM_R}) part(j, {}); for (Joint j : {J_SHIN_L, J_SHIN_R}) part(j, {}); for (Joint j : {J_SHIN_L, J_SHIN_R}) part(j, {0,0,.07f}); part(J_HEAD, {0,.24f,.05f}); part(J_HEAD, {0,.08f,.15f}); part(J_PELVIS, {0,0,-.14f});
        if (in > 0) { r.pos += p.wallN * in; r.solve(); } }
    if (p.move == Move::Air || p.move == Move::Wall || p.move == Move::Swing) { float most = .02f; V3 away; for (Joint j : {J_HAND_L, J_HAND_R, J_FARM_L, J_FARM_R}) { V3 q = r.world[j].pos(); city.near(q, q, [&](const Box& b, int) { const float d[6] = {q.x - b.lo.x, b.hi.x - q.x, q.y - b.lo.y, b.hi.y - q.y, q.z - b.lo.z, b.hi.z - q.z}; int k = 0; for (int i = 1; i < 6; i++) if (d[i] < d[k]) k = i; if (d[k] > most && d[k] < .6f) { most = d[k]; away = k == 0 ? V3{-1,0,0} : k == 1 ? V3{1,0,0} : k == 2 ? V3{0,-1,0} : k == 3 ? V3{0,1,0} : k == 4 ? V3{0,0,-1} : V3{0,0,1}; } }); } if (most > .02f) { r.pos += away * most; r.solve(); } } // an arm that brushes a corner
}
void Game::camera(float dt) {
    float s = len(p.vel), hs = len(flat(p.vel)); bool air = p.move != Move::Ground && p.move != Move::Attack && p.move != Move::Dodge && p.move != Move::Hurt; float rx = pad.rx, ry = pad.ry * (invertY ? -1 : 1);
    if (fabsf(rx) + fabsf(ry) > .12f) { camIdle = 0; camYaw = wrapPi(camYaw - rx * fabsf(rx) * 3.4f * sens * dt); camPitch = clampf(camPitch - ry * fabsf(ry) * 2.3f * sens * dt, -1.05f, 1.25f); } else camIdle += dt;
    if (p.move == Move::Wall && (pad.remote || (camIdle > .8f && p.vel.y > 4)) && fabsf(p.vel.y) > hs) { float d = wrapPi(yawOf(-p.wallN) - camYaw); camYaw = wrapPi(camYaw + d * damp(pad.remote ? 4.f : 1.6f, dt)); } // face the building being climbed
    if ((camIdle > (air ? 1.6f : .8f) || pad.remote) && hs > 5) { // settle behind the direction of travel
        float d = wrapPi(yawOf(flat(p.vel)) - camYaw), rate = (air ? 1.9f : .9f) * (pad.remote ? 1.5f : 1); if (fabsf(d) < 2.5f) camYaw = wrapPi(camYaw + d * damp(rate, dt));
        float want = p.move == Move::Wall ? -.35f : p.diving ? .75f : air && !pad.remote ? clampf(-.17f - p.vel.y * .003f, -.24f, -.08f) : air ? clampf(.10f - p.vel.y * .009f, -.12f, .5f) : .14f; /* a little upwards in the air: that is where threads hold */ camPitch += (want - camPitch) * damp(1.5f, dt); }
    int foe = unnoticed() ? -1 : pickFoe(14, -1); { bool on = foe >= 0 && foe < int(foes.size()) && !air; duel += ((on ? 1.f : 0.f) - duel) * damp(on ? 3.f : 2.f, dt); if (on) { V3 to = foes[foe].pos - p.pos; to.y = clampf(to.y, -1, 1); float l = len(to); if (l > 6) to = to * (6 / l); duelAt += (to - duelAt) * damp(4, dt); if (camIdle > .8f) camPitch += (.27f - camPitch) * damp(1.6f, dt); } } float want = inRoom >= 0 ? (foe >= 0 ? 3.7f : 2.35f) : noPower && inStage(ST_FALL) ? 3.5f + fallT * .25f : foe >= 0 && !air ? (foes[foe].rig.scale > 1.3f ? 7.0f : alive() > 1 ? 6.4f : 5.5f) : air ? 6.6f + s * .055f : 5.4f + hs * .07f; 
    if (p.low > 0 && foe < 0 && inRoom < 0) want -= .7f * p.low; camDist += (want - camDist) * damp(3, dt);
    V3 focus = p.pos + V3{0, 1.45f - .45f * p.low, 0}; if (p.move == Move::Wall) focus += p.wallN * .8f; if (!camInit) { camAt = focus; camInit = true; }
    V3 lag = focus - camAt; if (noPower && inStage(ST_FALL)) { camIdle = 0; camPitch += (.98f - camPitch) * damp(1.4f, dt); } camAt += lag * damp(noPower ? 45 : air ? 11 : 14, dt); if (len(focus - camAt) > 4) camAt = focus - norm(focus - camAt) * 4;
    V3 f = yawDir(camYaw) * cosf(camPitch) - V3{0, sinf(camPitch), 0}; V3 look = camAt + duelAt * (.32f * duel) + yawRight(camYaw) * mixf(air ? 0 : inRoom >= 0 ? .42f : .35f, inRoom >= 0 ? .8f : 1.25f, duel); 
    // The whole front of the camera has to fit, not just its middle: lines to the centre and four corners. First from the hero to the point looked past, then back to the eye.
    V3 cr = yawRight(camYaw), cu = cross(cr, f); auto room = [&](V3 from, V3 to, float half) { V3 dir = to - from; float best = 1; for (int i = 0; i < 5; i++) { V3 e = i ? to + cr * ((i & 1 ? 1 : -1) * half) + cu * ((i & 2 ? 1 : -1) * half * .7f) : to, v = e - from; float l = len(v); if (l < .01f) continue; Hit h = city.ray(from, v / l, l + .12f); if (h.box >= 0) best = std::min(best, std::max(0.f, h.t - .12f) / l); } (void)dir; return best; };
    V3 safe = p.pos + V3{0, 1.35f - .35f * p.low, 0}; if (p.move == Move::Wall) safe += p.wallN * .45f; look = safe + (look - safe) * room(safe, look, .20f);
    float d = camDist * room(look, look - f * camDist, .26f); if (d < camNow || camNow < .1f) camNow = d; else camNow += (d - camNow) * damp(6, dt); d = std::max(.12f, camNow); // in at once, out again gently
    shake = std::max(0.f, shake - dt * 2.2f); float q = shake * shake * .22f; V3 j{sinf(time * 71) * q, sinf(time * 83 + 1) * q, sinf(time * 67 + 2) * q};
    Camera& c = gfx.cam; c.eye = look - f * d + j; c.at = look + f * 6 + j; if (inRoom >= 0) { const Room& k = rooms.r[inRoom]; c.eye.y = clampf(c.eye.y, k.o.y + .3f, k.o.y + k.size.y - .28f); } else { float ground = city.floorAt(c.eye + V3{0, .8f, 0}); if (c.eye.y < ground + .3f) c.eye.y = ground + .3f; }
    if (inRoom >= 0 && arriveT >= 0) { const Room& k = rooms.r[inRoom]; V3 d = k.door + V3{0,1.25f,0}, in = yawDir(k.inYaw), sd = yawRight(k.inYaw); float best = -1; for (float s : {.75f, -.75f, .35f, -.35f, 0.f}) { V3 v = norm(in + sd * s); float t = std::min(city.ray(d, v, 5).t - .35f, 4.2f); if (t > best + .2f) { best = t; c.eye = d + v * std::max(t, .9f) + V3{0,.35f,0}; } } c.at = k.door + V3{0,1.05f,0}; c.up = {0,1,0}; } // watch the street door
    if (inRoom >= 0 && ghostT >= 0) { const Room& k = rooms.r[inRoom]; float best = -1e9f; V3 eye = c.eye; for (int i = 0; i < 4; i++) { V3 e = k.o + V3{(i & 1 ? 1 : -1) * (k.size.x / 2 - .5f), std::min(k.size.y - .4f, 2.35f), (i & 2 ? 1 : -1) * (k.size.z / 2 - .5f)}; float s = 0; for (V3 g : k.ghost) { float l = len(g - e); s += (city.sees(e, g + V3{0,1.3f,0}) ? 4 : 0) - fabsf(l - 4.5f) * .5f; } if (s > best) { best = s; eye = e; } } c.eye = eye; c.at = ghost.pos + V3{0,1.05f,0}; } // the replay is watched from a corner of the room
    c.f = norm(c.at - c.eye);
    float lean = 0; if (p.move == Move::Swing) lean = clampf(dot(p.pivot - p.pos, yawRight(camYaw)) * .006f, -.12f, .12f); static float ln = 0; ln += (lean - ln) * damp(3, dt); c.up = norm(V3{0,1,0} + yawRight(camYaw) * ln);
    fov += ((.98f + clampf((s - 10) / 45, 0, 1) * .42f) - fov) * damp(3.5f, dt); c.fov = fov; gfx.blur = clampf((s - 26) / 30, 0, 1);
}
int Game::strandsNow(Strand* out) const { // every thread in his hands, for the drawing and for the tests
    int n = 0; const Rig& r = p.rig; const V3 palm{0,-.08f,0}; auto add = [&](int kind, V3 a, V3 b, float k, float sag) { out[n++] = {kind, a, b, k, sag}; };
    if (p.move == Move::Swing) { add(0, r.at(p.arm ? J_HAND_R : J_HAND_L, palm), p.anchor, p.line, (1 - p.line) * 2); out[0].bent = p.bent; out[0].via = p.bend; }
    if (p.move == Move::Zip) { const float k = sat(p.stateT * 9); add(1, r.at(J_HAND_L, palm), p.hook[0], k, 0); add(2, r.at(J_HAND_R, palm), p.hook[1], k, 0); }
    if (p.move == Move::Line && p.ride >= 0 && p.ride < int(foes.size()) && !p.aboard) for (int i = 0; i < 2; i++) add(3 + i, r.at(i ? J_HAND_R : J_HAND_L, palm), foes[p.ride].pos, sat(p.stateT * 10), 0);
    if (p.yankT > 0 && p.target >= 0 && p.target < int(foes.size())) add(5, r.at(J_HAND_L, palm), foes[p.target].rig.at(J_CHEST, {0,.15f,0}), sat((.34f - p.yankT) * 14), 0);
    if (slingT > 0 || p.sling > 0) for (int i = 0; i < 2; i++) add(6 + i, r.at(i ? J_HAND_R : J_HAND_L), sling[i], p.sling > 0 ? sat(p.sling * 8) : 1, .15f);
    return n;
}

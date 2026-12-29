#include "actor.h"
static const int parentOf[J_COUNT] = {-1, 0, 1, 2, 2, 4, 5, 2, 7, 8, 0, 10, 11, 0, 13, 14};
static const V3 bind[J_COUNT] = {{0,.95f,0},{0,1.07f,0},{0,1.24f,0},{0,1.52f,.01f},{.185f,1.42f,0},{.185f,1.14f,0},{.185f,.89f,0},{-.185f,1.42f,0},{-.185f,1.14f,0},{-.185f,.89f,0},
    {.095f,.91f,0},{.095f,.50f,0},{.095f,.09f,0},{-.095f,.91f,0},{-.095f,.50f,0},{-.095f,.09f,0}};

Pose mixPose(const Pose& a, const Pose& b, float t) {
    Pose p; for (int i = 0; i < J_COUNT; i++) p.r[i] = mix3(a.r[i], b.r[i], t);
    p.hip = mix3(a.hip, b.hip, t); return p;
}
// Limb helper: s = +1 left, -1 right. Negative x raises a limb forward; out lifts it sideways.
static void arm(Pose& p, int s, float fwd, float out, float bend, float twist = 0) {
    int j = s > 0 ? J_UARM_L : J_UARM_R; p.r[j] = {-fwd, twist * s, out * s}; p.r[j + 1] = {-bend, 0, 0};
}
static void leg(Pose& p, int s, float fwd, float out, float bend, float foot = 0) {
    int j = s > 0 ? J_THIGH_L : J_THIGH_R; p.r[j] = {-fwd, 0, out * s}; p.r[j + 1] = {bend, 0, 0}; p.r[j + 2] = {foot, 0, 0};
}
static float cyc(const float* k, float ph) { // eight keys in degrees round a cycle, smoothly joined
    float t = ph / (2 * PI); t = (t - floorf(t)) * 8; int i = int(t) & 7; float f = t - floorf(t), a = k[(i + 7) & 7], b = k[i], c = k[(i + 1) & 7], d = k[(i + 2) & 7];
    return (b + .5f * f * (c - a + f * (2*a - 5*b + 4*c - d + f * (3*(b - c) + d - a)))) * (PI / 180);
}
// A run: on the ground for a quarter of the cycle per leg, so between strides both feet are in the air.
//                                 contact, under, toe-off, trail, fold, drive, knee high, reach
static const float RUN_T[8] = {32, 2, -30, -24, 14, 50, 64, 52}, RUN_K[8] = {20, 32, 12, 62, 114, 110, 82, 38}, RUN_F[8] = {15, -26, 20, 24, 16, 8, 4, 8};
static const float WALK_T[8] = {24, 14, 2, -12, -15, 6, 25, 29}, WALK_K[8] = {4, 14, 8, 10, 38, 58, 38, 8}, WALK_F[8] = {9, 0, -6, -2, 12, 6, 0, 4};
Pose animPose(Anim a, float ph, float speed) {
    Pose p; float s = sinf(ph), c = cosf(ph);
    switch (a) {
    case Anim::Idle: {
        float b = sinf(ph * .35f);
        p.r[J_SPINE].x = .04f + b * .015f; p.r[J_HEAD] = {-.04f, sinf(ph * .11f) * .25f, 0}; p.hip.y = -.02f + b * .004f;
        arm(p, 1, .05f, .16f + b * .02f, .3f); arm(p, -1, .1f, .16f + b * .02f, .35f); leg(p, 1, .1f, .1f, .12f, -.02f); leg(p, -1, -.04f, .09f, .06f); break; }
    case Anim::Guard:
        p.r[J_PELVIS].y = -.35f; p.r[J_SPINE].x = .2f; p.r[J_HEAD] = {-.15f, .3f, 0}; p.hip.y = -.09f + s * .012f;
        arm(p, 1, .95f, .15f, 1.75f); arm(p, -1, .7f, .2f, 1.9f); leg(p, 1, .55f, .12f, .7f, -.15f); leg(p, -1, -.25f, .16f, .55f, -.2f); break;
    case Anim::Walk: case Anim::Run: {
        float run = a == Anim::Walk ? 0 : smooth(2.5f, 6, speed), fast = smooth(9, 15, speed), C = cosf(ph), low = 0;
        auto stand = [&](float f) { float th = cyc(RUN_T, f) * (1 + .12f * fast), kn = cyc(RUN_K, f), ft = cyc(RUN_F, f); return .41f * cosf(th) + .41f * cosf(th - kn) + .13f * std::max(0.f, sinf(kn - th + ft)); }; // hip height over a planted foot, up on its toes at the end
        for (int q = 1; q >= -1; q -= 2) {
            float f = ph + (q > 0 ? 0 : PI), wt = cyc(WALK_T, f), wk = cyc(WALK_K, f), th = mixf(wt, cyc(RUN_T, f) * (1 + .12f * fast), run), kn = mixf(wk, cyc(RUN_K, f), run), ft = mixf(cyc(WALK_F, f), cyc(RUN_F, f), run);
            leg(p, q, th, .015f, kn, ft); low = std::max(low, .41f * cosf(wt) + .41f * cosf(wt - wk));
            float sw = -cosf(f + .40f * run - .15f * (1 - run)), A = mixf(.38f, .98f, run) + .24f * fast; // each arm works against the leg on its own side
            arm(p, q, sw * A - .10f - .08f * run, mixf(.10f, .15f, run), mixf(.30f, 1.62f, run) + sw * .30f * run, -.22f * run * std::max(sw, 0.f));
        }
        float half = ph / PI; half -= floorf(half); float u = sat(half * 2 - 1), up = half < .5f ? stand(half * PI) : mixf(stand(PI * .5f), stand(0), u) + 4 * u * (1 - u) * (.065f + .045f * fast); // planted, then a real leap
        p.hip.y = mixf(low, up, run) - .82f; float yaw = mixf(.07f, .17f, run) + .05f * fast, lean = .20f * run + .14f * fast;
        p.r[J_PELVIS] = {.06f * run, -C * yaw, sinf(ph) * .045f}; p.r[J_SPINE] = {.04f + lean, C * yaw, -sinf(ph) * .04f}; p.r[J_CHEST] = {.07f * run, C * yaw * 1.7f, 0}; p.r[J_HEAD] = {-(.03f + lean * .95f + .08f * run), -C * yaw * 1.7f, 0};
        break; }
    case Anim::Fall:
        p.r[J_SPINE].x = .18f; p.r[J_HEAD].x = .1f;
        arm(p, 1, .25f, 1.25f + s * .08f, .45f); arm(p, -1, .1f, 1.15f - s * .08f, .5f); leg(p, 1, .75f, .14f, 1.1f, .3f); leg(p, -1, -.15f, .16f, .75f, .4f); break;
    case Anim::Rise:
        p.r[J_SPINE].x = -.12f; p.r[J_HEAD].x = -.2f;
        arm(p, 1, 2.2f, .35f, .35f); arm(p, -1, -.5f, .35f, .3f); leg(p, 1, 1.0f, .08f, 1.45f, .4f); leg(p, -1, -.35f, .06f, .45f, .6f); break;
    case Anim::Dive:
        p.r[J_HEAD].x = -.45f; p.r[J_SPINE].x = -.05f;
        arm(p, 1, -.35f, .28f + s * .02f, .1f); arm(p, -1, -.35f, .28f - s * .02f, .1f); leg(p, 1, -.05f, .05f, .12f, .7f); leg(p, -1, -.16f, .05f, .3f, .7f); break;
    case Anim::Swing: {                                                       // phase: 0 at the back of the arc, 1 at the front
        float t = sat(ph);
        p.r[J_SPINE].x = mixf(-.3f, .3f, t); p.r[J_HEAD].x = mixf(.1f, -.35f, t); p.r[J_CHEST].y = .25f;
        arm(p, 1, 2.9f, .1f, .1f); arm(p, -1, mixf(-.7f, .5f, t), .55f, .45f);
        leg(p, 1, mixf(-.55f, 1.35f, t), .06f, mixf(.75f, .55f, t), .5f); leg(p, -1, mixf(-.25f, .75f, t), .08f, mixf(1.35f, 1.1f, t), .5f); break; }
    case Anim::WallRun: p = animPose(Anim::Run, ph, 12); p.r[J_SPINE].x += .15f; break;
    case Anim::Zip:
        p.r[J_SPINE].x = .15f; p.r[J_HEAD].x = -.55f; arm(p, 1, 2.6f, .15f, .2f); arm(p, -1, 2.6f, .15f, .2f); leg(p, 1, .2f, .06f, .8f, .6f); leg(p, -1, -.3f, .06f, .4f, .6f); break;
    case Anim::Crouch:
        p.hip.y = -.46f; p.r[J_SPINE].x = .55f; p.r[J_HEAD].x = -.5f; arm(p, 1, .55f, .25f, .35f); arm(p, -1, .1f, .5f, .9f); leg(p, 1, 1.75f, .35f, 2.05f, -.3f); leg(p, -1, 1.1f, .25f, 2.2f, .4f); break;
    case Anim::Punch1: case Anim::Punch2: {
        int q = a == Anim::Punch1 ? 1 : -1; float k = ph < .3f ? -ph / .3f * .4f : smooth(.3f, .5f, ph) * (1 - smooth(.7f, 1, ph) * .6f);
        p.r[J_SPINE] = {.25f, 0, 0}; p.r[J_CHEST].y = -q * .7f * k; p.r[J_PELVIS].y = -q * .35f * k; p.hip.y = -.1f;
        arm(p, q, .8f + .75f * std::max(k, 0.f), .1f, mixf(1.9f, .08f, sat(k))); arm(p, -q, .6f, .25f, 1.9f); leg(p, -q, .7f, .08f, .75f, -.1f); leg(p, q, -.5f, .1f, .35f, .3f); break; }
    case Anim::Kick: {
        float k = smooth(.15f, .45f, ph) * (1 - smooth(.7f, 1, ph));
        p.r[J_PELVIS] = {-.35f * k, -.5f * k, 0}; p.r[J_SPINE].x = -.15f * k; arm(p, 1, .3f, .9f, .9f); arm(p, -1, -.2f, .8f, .9f); leg(p, -1, 1.55f * k, .12f, mixf(1.4f, .05f, k), -.1f); leg(p, 1, .1f, .05f, .3f); break; }
    case Anim::Upper: {
        float k = smooth(.2f, .5f, ph); p.r[J_SPINE].x = mixf(.6f, -.25f, k); p.hip.y = mixf(-.35f, .05f, k); arm(p, -1, mixf(-.5f, 2.7f, k), .1f, mixf(1.3f, .3f, k)); arm(p, 1, .2f, .4f, 1); leg(p, 1, mixf(1, .1f, k), .1f, mixf(1.5f, .2f, k)); leg(p, -1, mixf(.4f, -.2f, k), .1f, mixf(1.3f, .3f, k)); break; }
    case Anim::Talk: p = animPose(Anim::Idle, ph, 0); arm(p, -1, .75f + s * .18f, .22f, 1.35f + c * .2f); p.r[J_HEAD] = {sinf(ph * 1.7f) * .06f, sinf(ph * .6f) * .1f, sinf(ph * .9f) * .05f}; p.r[J_CHEST].y = sinf(ph * .5f) * .08f; break;
    case Anim::Dodge: case Anim::Tuck:
        p.r[J_SPINE].x = .8f; p.r[J_CHEST].x = .4f; p.r[J_HEAD].x = .5f; arm(p, 1, 1.f, .2f, 1.7f); arm(p, -1, 1.f, .2f, 1.7f); leg(p, 1, 2.f, .1f, 2.1f, .3f); leg(p, -1, 1.8f, .1f, 2.2f, .3f); break;
    case Anim::Spin: arm(p, 1, 0, 1.5f, .1f); arm(p, -1, 0, 1.5f, .1f); leg(p, 1, -.2f, .1f, .2f, .6f); leg(p, -1, .5f, .15f, 1.2f, .6f); p.r[J_SPINE].x = -.2f; break;
    case Anim::Hurt: p.r[J_SPINE].x = -.45f; p.r[J_HEAD].x = -.3f; arm(p, 1, .4f, .8f, .8f); arm(p, -1, .2f, .9f, .7f); leg(p, 1, .4f, .15f, .7f); leg(p, -1, -.3f, .15f, .6f); p.hip.y = -.08f; break;
    case Anim::Limp: p.r[J_SPINE].x = -.22f; p.r[J_HEAD].x = -.35f; p.r[J_HEAD].y = .25f; arm(p, 1, 1.30f, .55f, .35f); arm(p, -1, 1.05f, .70f, .55f); leg(p, 1, .75f, .16f, .60f); leg(p, -1, .45f, .22f, .85f); break; // on his back, limbs trailing upward
    case Anim::Bound: p.r[J_SPINE].x = .10f; p.r[J_HEAD].x = .42f; p.r[J_HEAD].y = .18f; arm(p, 1, .10f, .03f, .30f); arm(p, -1, .06f, .03f, .42f); leg(p, 1, .16f, .03f, .34f); leg(p, -1, .05f, .03f, .22f); break; // strung up
    case Anim::Down: p.r[J_HEAD].y = .7f; arm(p, 1, 0, 1.0f, .5f); arm(p, -1, .1f, .6f, .9f); leg(p, 1, .1f, .25f, .4f); leg(p, -1, .3f, .1f, .8f); break;
    case Anim::Aim: p.r[J_SPINE].x = .08f; p.r[J_PELVIS].y = .5f; p.r[J_HEAD].y = -.4f; arm(p, -1, 1.5f, -.35f, .05f); arm(p, 1, 1.3f, -.4f, .6f); leg(p, 1, -.25f, .12f, .25f); leg(p, -1, .35f, .1f, .35f); p.hip.y = -.05f; break;
    case Anim::Windup: p.r[J_SPINE] = {-.15f, 0, 0}; p.r[J_CHEST].y = .75f; arm(p, -1, -.7f, .7f, 1.7f); arm(p, 1, .9f, .2f, 1.4f); leg(p, 1, .5f, .1f, .6f); leg(p, -1, -.4f, .15f, .5f); p.hip.y = -.1f; break;
    case Anim::Slam: { float k = smooth(.0f, .5f, ph); arm(p, 1, 2.9f, .2f, .3f + .3f * k); arm(p, -1, 2.9f, .2f, .3f + .3f * k); p.r[J_SPINE].x = -.4f * k; leg(p, 1, .3f, .2f, .5f); leg(p, -1, -.2f, .2f, .4f); p.hip.y = -.08f; break; }
    case Anim::Ride: // carried on his back: knees at his sides, shins hanging back, head up and a little to one side
        p.r[J_SPINE].x = .16f; p.r[J_HEAD] = {-.06f, .22f, .10f}; arm(p, 1, 1.4f, .1f, .35f); arm(p, -1, 1.4f, .1f, .35f); leg(p, 1, 1.45f, .62f, 1.55f, .3f); leg(p, -1, 1.45f, .62f, 1.55f, .3f); break;
    case Anim::Brace: p.hip.y = -.26f; p.r[J_SPINE].x = -.16f; p.r[J_CHEST].x = -.10f; p.r[J_HEAD].x = .12f; arm(p, 1, 1.5f, .30f, .12f); arm(p, -1, 1.5f, .30f, .12f); leg(p, 1, 1.15f, .16f, 1.05f, -.05f); leg(p, -1, .18f, .16f, 1.05f, .1f); break;
    case Anim::Yank: { float k = smooth(.1f, .5f, ph); p.r[J_CHEST].y = mixf(.4f, -.7f, k); p.r[J_SPINE].x = mixf(.2f, -.2f, k); arm(p, 1, mixf(1.6f, .3f, k), .1f, mixf(.05f, 1.8f, k)); arm(p, -1, mixf(1.3f, -.4f, k), .1f, mixf(.4f, 1.7f, k)); leg(p, 1, .6f, .1f, .7f); leg(p, -1, -.5f, .1f, .4f); p.hip.y = -.14f; break; }
    }
    return p;
}
void Rig::update(float dt, float speed, float blend) {
    time += dt; pose = mixPose(pose, animPose(cur, phase, speed), damp(blend, dt)); solve(); swing(dt);
}
// Hair is a pendulum hung from the head: it lags when the head sets off, streams back at speed, lifts in a fall and swings past when the head stops.
void Rig::swing(float dt) {
    if (dt <= 0) return; V3 h = at(J_HEAD, {0,.06f,-.07f}); if (!swayOn || len(h - headWas) > 2.5f) { swayOn = true; headWas = h; headV = swayV = sway = {}; gust = pos.x * 1.7f + pos.z; return; }
    V3 v = (h - headWas) * (1 / dt), jolt = v - headV; headWas = h; headV = v; gust += dt; if (float l = len(jolt); l > 12) jolt = jolt * (12 / l); swayV -= jolt * .30f;
    V3 want = v * -.0060f + V3{sinf(gust * 1.3f) + .5f * sinf(gust * 3.1f), 0, cosf(gust * 1.1f) + .5f * sinf(gust * 2.7f)} * .0045f; if (float l = len(want); l > .10f) want = want * (.10f / l);
    int n = std::max(1, int(ceilf(dt * 120))); float e = dt / n; for (int i = 0; i < n; i++) { swayV += ((want - sway) * 120 - swayV * 7.5f) * e; sway += swayV * e; } sway.y = clampf(sway.y, -.03f, .06f); if (float l = len(sway); l > .12f) { V3 d = sway / l; sway = d * .12f; float out = dot(swayV, d); if (out > 0) swayV -= d * out; }
}
void Rig::solve() {
    V3 y = norm(up, {0,1,0}), x = norm(cross(y, fwd), {1,0,0}), z = cross(x, y);
    V3 mid{0, .95f, 0};
    M4 root = translate(pos) * scaleM(scale) * translate(mid) * basis(x, y, z) * euler({flip, 0, 0}) * translate(-mid);
    for (int i = 0; i < J_COUNT; i++) {
        int p = parentOf[i]; V3 off = p < 0 ? bind[0] + pose.hip : bind[i] - bind[p];
        const M4& P = p < 0 ? root : world[p];
        M4 R = euler(pose.r[i]); int side = i == J_UARM_L ? 0 : i == J_UARM_R ? 1 : -1;
        if (side >= 0 && ropeArm[side]) {                                     // point the arm straight down the tether
            M4 L = P * translate(off); V3 d = norm(L.invDir(ropeTo - L.pos())), Y = -d, X = norm(cross(Y, {0,0,1}), {1,0,0});
            R = basis(X, Y, cross(X, Y));
        }
        if (i == J_FARM_L && ropeArm[0]) R = euler({-.08f,0,0});
        if (i == J_FARM_R && ropeArm[1]) R = euler({-.08f,0,0});
        world[i] = P * translate(off) * R; skin[i] = world[i] * translate(-bind[i]);
    }
}

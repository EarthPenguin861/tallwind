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
//                                 contact, loaded, under, toe-off, tuck, fold, drive, reach
static const float RUN_T[8] = {30, 20, 0, -21, -14, 18, 50, 46}, RUN_K[8] = {16, 36, 28, 14, 58, 104, 88, 32}, RUN_F[8] = {11, -15, -24, 20, 20, 12, 2, 4};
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
        float run = a == Anim::Walk ? 0 : smooth(2.5f, 7, speed), fast = smooth(9, 16, speed), C = cosf(ph), low = 0;
        for (int q = 1; q >= -1; q -= 2) {
            float f = ph + (q > 0 ? 0 : PI), th = mixf(cyc(WALK_T, f), cyc(RUN_T, f), run) * (1 + .20f * fast), kn = mixf(cyc(WALK_K, f), cyc(RUN_K, f), run) * (1 + .08f * fast), ft = mixf(cyc(WALK_F, f), cyc(RUN_F, f), run);
            leg(p, q, th, .015f, kn, ft); low = std::max(low, .41f * cosf(th) + .41f * cosf(th - kn));
            float sw = -cosf(f - .15f), A = mixf(.38f, .80f, run) + .22f * fast; // each arm works against the leg on its own side
            arm(p, q, sw * A - .06f, mixf(.10f, .16f, run), mixf(.30f, 1.45f, run) + sw * .34f * run, -.18f * run * std::max(sw, 0.f));
        }
        float half = ph / PI; half -= floorf(half); float air = half > .74f ? sinf((half - .74f) / .26f * PI) * (.055f + .03f * fast) * run : 0; // both feet off the ground between strides
        p.hip.y = low - .82f + air; float yaw = mixf(.07f, .13f, run) + .05f * fast; p.r[J_PELVIS] = {0, -C * yaw, sinf(ph) * .035f}; p.r[J_SPINE] = {mixf(.04f, .14f, run) + .10f * fast, C * yaw, -sinf(ph) * .03f}; p.r[J_CHEST] = {.05f * run, C * yaw * 1.9f, 0}; p.r[J_HEAD] = {-(mixf(.03f, .15f, run) + .10f * fast), -C * yaw * 1.9f, 0};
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
    case Anim::Down: p.r[J_HEAD].y = .7f; arm(p, 1, 0, 1.0f, .5f); arm(p, -1, .1f, .6f, .9f); leg(p, 1, .1f, .25f, .4f); leg(p, -1, .3f, .1f, .8f); break;
    case Anim::Aim: p.r[J_SPINE].x = .08f; p.r[J_PELVIS].y = .5f; p.r[J_HEAD].y = -.4f; arm(p, -1, 1.5f, -.35f, .05f); arm(p, 1, 1.3f, -.4f, .6f); leg(p, 1, -.25f, .12f, .25f); leg(p, -1, .35f, .1f, .35f); p.hip.y = -.05f; break;
    case Anim::Windup: p.r[J_SPINE] = {-.15f, 0, 0}; p.r[J_CHEST].y = .75f; arm(p, -1, -.7f, .7f, 1.7f); arm(p, 1, .9f, .2f, 1.4f); leg(p, 1, .5f, .1f, .6f); leg(p, -1, -.4f, .15f, .5f); p.hip.y = -.1f; break;
    case Anim::Slam: { float k = smooth(.0f, .5f, ph); arm(p, 1, 2.9f, .2f, .3f + .3f * k); arm(p, -1, 2.9f, .2f, .3f + .3f * k); p.r[J_SPINE].x = -.4f * k; leg(p, 1, .3f, .2f, .5f); leg(p, -1, -.2f, .2f, .4f); p.hip.y = -.08f; break; }
    case Anim::Brace: p.hip.y = -.26f; p.r[J_SPINE].x = -.16f; p.r[J_CHEST].x = -.10f; p.r[J_HEAD].x = .12f; arm(p, 1, 1.5f, .30f, .12f); arm(p, -1, 1.5f, .30f, .12f); leg(p, 1, 1.15f, .16f, 1.05f, -.05f); leg(p, -1, .18f, .16f, 1.05f, .1f); break;
    case Anim::Yank: { float k = smooth(.1f, .5f, ph); p.r[J_CHEST].y = mixf(.4f, -.7f, k); p.r[J_SPINE].x = mixf(.2f, -.2f, k); arm(p, 1, mixf(1.6f, .3f, k), .1f, mixf(.05f, 1.8f, k)); arm(p, -1, mixf(1.3f, -.4f, k), .1f, mixf(.4f, 1.7f, k)); leg(p, 1, .6f, .1f, .7f); leg(p, -1, -.5f, .1f, .4f); p.hip.y = -.14f; break; }
    }
    return p;
}
void Rig::update(float dt, float speed, float blend) {
    time += dt; pose = mixPose(pose, animPose(cur, phase, speed), damp(blend, dt)); solve();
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

// ---- Bodies. Each part is a loft of rounded-box rings; limbs blend across two or three joints.
struct Ring { float y, rx, rz, ox, oz; int j0, j1; float w; int col; };
struct Mesher {
    std::vector<BodyVtx>& v; std::vector<uint16_t>& idx;
    void loft(const std::vector<Ring>& rs, int S, float square, bool capTop = true, bool capBot = true) {
        uint16_t base = uint16_t(v.size()); int R = int(rs.size());
        for (int j = 0; j < R; j++) for (int i = 0; i <= S; i++) {
            const Ring& r = rs[j]; float a = i * 2 * PI / S, s = sinf(a), c = cosf(a);
            auto sq = [&](float t) { return copysignf(powf(fabsf(t), square), t); };
            V3 p{r.ox + r.rx * sq(s), r.y, r.oz + r.rz * sq(c)};
            int up = std::min(j + 1, R - 1), dn = std::max(j - 1, 0); float dy = rs[up].y - rs[dn].y, dr = (rs[up].rx + rs[up].rz - rs[dn].rx - rs[dn].rz) / 2;
            float sg = dy < 0 ? -1.f : 1.f; V3 n = norm({s / std::max(r.rx, .01f) * .1f, -dr * sg / std::max(fabsf(dy), .01f) * .8f, c / std::max(r.rz, .01f) * .1f});
            v.push_back({p, snorm(n), {uint8_t(r.j0), uint8_t(r.j1)}, uint8_t(r.w * 255), uint8_t(r.col)});
        }
        bool down = rs[0].y > rs[R - 1].y;
        for (int j = 0; j < R - 1; j++) for (int i = 0; i < S; i++) {
            uint16_t a = uint16_t(base + j * (S + 1) + i), b = uint16_t(a + S + 1), a1 = uint16_t(a + 1), b1 = uint16_t(b + 1);
            if (down) for (uint16_t k : {a, b, b1, a, b1, a1}) idx.push_back(k); else for (uint16_t k : {a, a1, b1, a, b1, b}) idx.push_back(k);
        }
        for (int e = 0; e < 2; e++) {
            if (!(e ? capTop : capBot)) continue;
            int j = e ? R - 1 : 0; const Ring& r = rs[j]; bool upFace = (e == 1) != down; uint16_t c = uint16_t(v.size());
            V3 n{0, upFace ? 1.f : -1.f, 0}; v.push_back({{r.ox, r.y, r.oz}, snorm(n), {uint8_t(r.j0), uint8_t(r.j1)}, uint8_t(r.w * 255), uint8_t(r.col)});
            for (int i = 0; i < S; i++) { uint16_t a = uint16_t(base + j * (S + 1) + i), b = uint16_t(a + 1); if (upFace) for (uint16_t k : {c, a, b}) idx.push_back(k); else for (uint16_t k : {c, b, a}) idx.push_back(k); }
        }
    }
    void lump(V3 c, V3 r, int joint, int col, int S = 10, int R = 6, float square = 1) {
        std::vector<Ring> rs; for (int j = 0; j <= R; j++) { float t = j * PI / R, k = powf(std::max(sinf(t), .02f), square); rs.push_back({c.y - r.y * cosf(t), r.x * k, r.z * k, c.x, c.z, joint, joint, 1, col}); }
        loft(rs, S, square);
    }
    void slab(V3 c, V3 r, int joint, int col) { // bevelled box
        float b = std::min(r.y, .02f); loft({{c.y-r.y, r.x-b, r.z-b, c.x, c.z, joint, joint, 1, col}, {c.y-r.y+b, r.x, r.z, c.x, c.z, joint, joint, 1, col}, {c.y+r.y-b, r.x, r.z, c.x, c.z, joint, joint, 1, col}, {c.y+r.y, r.x-b, r.z-b, c.x, c.z, joint, joint, 1, col}}, 12, .3f);
    }
};
// Palette slots: 0 jacket, 1 trousers, 2 boots and gloves, 3 helmet or hair, 4 visor or skin, 5 accent, 6 dark, 7 light
void buildBody(BodyKind kind, std::vector<BodyVtx>& v, std::vector<uint16_t>& idx) {
    Mesher m{v, idx}; bool H = kind == BODY_HERO, W = kind == BODY_SENTRY, K = kind == BODY_CAST, C = kind == BODY_CITIZEN || K; int S = C && !K ? 7 : 12; float sq = W ? .55f : .85f, g = W ? 1.32f : 1;
    float waist = W ? .15f : .125f, chest = W ? .23f : .165f;
    m.loft({{.86f, .10f*g, .085f*g, 0,0, J_PELVIS,J_PELVIS,1, 1}, {.93f, .150f*g, .112f*g, 0,0, J_PELVIS,J_PELVIS,1, 1}, {1.01f, .142f*g, .108f*g, 0,0, J_PELVIS,J_SPINE,.6f, 1}, {1.02f, .150f*g, .114f*g, 0,0, J_PELVIS,J_SPINE,.5f, 6}, {1.055f, .150f*g, .114f*g, 0,0, J_PELVIS,J_SPINE,.4f, 6},
            {1.06f, waist+.02f, .108f*g, 0,0, J_PELVIS,J_SPINE,.3f, 0}, {1.14f, waist+.012f, .102f*g, 0,0, J_SPINE,J_CHEST,.7f, 0}, {1.25f, chest-.01f, .118f*g, 0,.005f, J_SPINE,J_CHEST,.2f, 0}, {1.36f, chest+.012f, .125f*g, 0,.005f, J_CHEST,J_CHEST,1, 0}, {1.43f, chest-.012f, .105f*g, 0,0, J_CHEST,J_CHEST,1, 0},
            {1.475f, .085f*g, .075f*g, 0,0, J_CHEST,J_CHEST,1, 0}, {1.51f, .062f*g, .062f*g, 0,0, J_CHEST,J_HEAD,.6f, C ? 4 : 6}, {1.56f, .055f, .06f, 0,.005f, J_HEAD,J_HEAD,1, C ? 4 : 6}}, S + 2, sq);
    for (int s = 1; s >= -1; s -= 2) {
        int a = s > 0 ? J_UARM_L : J_UARM_R, l = s > 0 ? J_THIGH_L : J_THIGH_R; float x = .185f * s * (W ? 1.18f : 1), h = .095f * s, t = W ? 1.45f : 1, sleeve = C && !K ? 4 : 0;
        if (H) m.loft({{1.485f, .03f, .035f, x-.02f*s,0, J_CHEST,a,.5f, 0}, {1.46f, .058f, .066f, x,0, J_CHEST,a,.3f, 0}, {1.40f, .062f, .066f, x,0, J_CHEST,a,.05f, 0}, {1.28f, .053f, .055f, x,0, a,a,1, 0}, {1.18f, .046f, .049f, x,0, a,a+1,.8f, 0}, {1.14f, .046f, .050f, x,0, a,a+1,.5f, 0}, {1.115f, .047f, .050f, x,0, a,a+1,.25f, 0},
                {1.11f, .054f, .056f, x,0, a,a+1,.2f, 7}, {1.05f, .052f, .055f, x,0, a+1,a+1,1, 7}, {.955f, .041f, .045f, x,0, a+1,a+1,1, 7}, {.95f, .038f, .042f, x,0, a+1,a+1,1, 6}, {.905f, .037f, .042f, x,0, a+1,a+2,.5f, 6}, {.86f, .031f, .050f, x,.004f, a+2,a+2,1, 6}, {.80f, .028f, .043f, x,.012f, a+2,a+2,1, 6}, {.775f, .014f, .022f, x,.014f, a+2,a+2,1, 6}}, S, .9f);
        else
        m.loft({{1.485f, .03f*t, .035f*t, x-.02f*s,0, J_CHEST,a,.5f, 0}, {1.46f, .058f*t, .066f*t, x,0, J_CHEST,a,.3f, 0}, {1.40f, .063f*t, .068f*t, x,0, J_CHEST,a,.05f, 0}, {1.28f, .054f*t, .056f*t, x,0, a,a,1, 0}, {1.18f, .047f*t, .050f*t, x,0, a,a+1,.8f, 0}, {1.14f, .046f*t, .050f*t, x,0, a,a+1,.5f, int(sleeve)}, {1.10f, .046f*t, .048f*t, x,0, a,a+1,.2f, int(sleeve)},
                {1.03f, .043f*t, .046f*t, x,0, a+1,a+1,1, int(sleeve)}, {.965f, .038f*t, .042f*t, x,0, a+1,a+1,1, int(sleeve)}, {.96f, .047f*t, .050f*t, x,0, a+1,a+1,1, C ? 4 : 2}, {.905f, .037f*t, .042f*t, x,0, a+1,a+2,.5f, C ? 4 : 2}, {.86f, .030f*t, .050f*t, x,.004f, a+2,a+2,1, C ? 4 : 2}, {.80f, .027f*t, .043f*t, x,.012f, a+2,a+2,1, C ? 4 : 2}, {.775f, .014f*t, .022f*t, x,.014f, a+2,a+2,1, C ? 4 : 2}}, S, .9f);
        float k = W ? 1.3f : 1;
        m.loft({{.95f, .06f*k, .07f*k, h,0, J_PELVIS,l,.6f, 1}, {.89f, .083f*k, .094f*k, h,0, J_PELVIS,l,.3f, 1}, {.78f, .080f*k, .089f*k, h,0, l,l,1, 1}, {.62f, .064f*k, .070f*k, h,.004f, l,l,1, 1}, {.54f, .057f*k, .063f*k, h,.006f, l,l+1,.75f, 1}, {.50f, .055f*k, .062f*k, h,.006f, l,l+1,.5f, 1}, {.45f, .054f*k, .058f*k, h,0, l,l+1,.2f, 1},
                {.38f, .055f*k, .064f*k, h,-.012f, l+1,l+1,1, 1}, {.30f, .050f*k, .057f*k, h,-.01f, l+1,l+1,1, 1}, {.295f, .060f*k, .066f*k, h,-.01f, l+1,l+1,1, H ? 7 : 2}, {.18f, .046f*k, .050f*k, h,0, l+1,l+1,1, H ? 7 : 2}, {.09f, .042f*k, .050f*k, h,0, l+1,l+2,.4f, H ? 7 : 2}}, S, .9f);
        m.loft({{.0f, .044f*k, .125f*k, h,.055f, l+2,l+2,1, 6}, {.022f, .050f*k, .135f*k, h,.055f, l+2,l+2,1, 6}, {.026f, .047f*k, .128f*k, h,.055f, l+2,l+2,1, H ? 5 : 2}, {.065f, .043f*k, .10f*k, h,.035f, l+2,l+2,1, H ? 5 : 2}, {.115f, .036f*k, .052f*k, h,.0f, l+2,l+2,1, H ? 6 : 2}}, S, .7f);
        if (H) { // the spools: a drum of pale thread between two amber flanges on each forearm
            m.loft({{1.045f,.066f,.068f,x,0,a+1,a+1,1,5},{1.027f,.066f,.068f,x,0,a+1,a+1,1,5},{1.026f,.053f,.055f,x,0,a+1,a+1,1,7},{.986f,.053f,.055f,x,0,a+1,a+1,1,7},{.985f,.064f,.066f,x,0,a+1,a+1,1,5},{.967f,.064f,.066f,x,0,a+1,a+1,1,5}}, 12, 1);
            m.slab({x + .058f * s, 1.005f, 0}, {.012f, .045f, .022f}, a + 1, 6);
            m.lump({x + .014f * s, 1.452f, 0}, {.088f, .066f, .092f}, a, 5, 12, 6, .7f);          // shoulder guard
            m.slab({h, .505f, .060f}, {.040f, .058f, .018f}, l + 1, 5); m.slab({h, .24f, .056f}, {.020f, .10f, .010f}, l + 1, 5);
            m.slab({.152f * s, .975f, .02f}, {.026f, .050f, .050f}, J_PELVIS, 5); m.slab({.085f * s, 1.035f, .118f}, {.030f, .034f, .016f}, J_PELVIS, 5);
        } else if (!C) { // motor housing on each forearm
            m.slab({x + .045f * s * t, 1.03f, 0}, {.018f*t, .05f, .032f}, a + 1, W ? 6 : 5);
            m.slab({h, .50f, .062f * k}, {.040f*k, .052f, .016f}, l + 1, W ? 0 : 6);
        }
        if (W) m.lump({x + .01f * s, 1.45f, 0}, {.115f, .085f, .12f}, a, 0, 10, 5, .6f);
    }
    if (H) { // a silk moth in a builder's helmet
        m.lump({0,1.665f,-.004f}, {.114f,.132f,.136f}, J_HEAD, 3, 16, 10, .92f);                   // helmet
        m.lump({0,1.585f,.022f}, {.083f,.066f,.108f}, J_HEAD, 6, 14, 6, .85f);                     // breather
        m.slab({0,1.640f,.036f}, {.107f,.016f,.100f}, J_HEAD, 6);                                  // goggle strap
        for (int s = -1; s <= 1; s += 2) {
            m.lump({.053f*s,1.652f,.108f}, {.050f,.047f,.034f}, J_HEAD, 6, 12, 7); m.lump({.055f*s,1.653f,.126f}, {.037f,.035f,.027f}, J_HEAD, 4, 12, 7);     // round goggles
            m.lump({.116f*s,1.655f,-.02f}, {.018f,.040f,.040f}, J_HEAD, 5, 10, 5);
            // Feathered antennae, swept back like a silk moth's.
            m.loft({{1.765f,.010f,.012f,.060f*s,.030f,J_HEAD,J_HEAD,1,6},{1.800f,.008f,.026f,.074f*s,.010f,J_HEAD,J_HEAD,1,3},{1.850f,.007f,.042f,.098f*s,-.030f,J_HEAD,J_HEAD,1,3},{1.900f,.007f,.038f,.126f*s,-.082f,J_HEAD,J_HEAD,1,3},{1.935f,.006f,.022f,.148f*s,-.128f,J_HEAD,J_HEAD,1,3},{1.955f,.003f,.005f,.160f*s,-.158f,J_HEAD,J_HEAD,1,3}}, 8, .8f);
            m.slab({.070f*s,1.365f,.118f}, {.050f,.050f,.018f}, J_CHEST, 7); m.slab({.112f*s,1.235f,.088f}, {.018f,.080f,.030f}, J_SPINE, 5);                   // chest plates
            // Folded wing cases on the back, one amber spot on each.
            m.loft({{1.440f,.052f,.018f,.060f*s,-.118f,J_CHEST,J_CHEST,1,7},{1.340f,.076f,.024f,.080f*s,-.142f,J_CHEST,J_CHEST,1,7},{1.200f,.074f,.022f,.086f*s,-.146f,J_CHEST,J_SPINE,.6f,7},{1.060f,.052f,.018f,.086f*s,-.144f,J_SPINE,J_PELVIS,.6f,7},{.965f,.014f,.010f,.082f*s,-.140f,J_PELVIS,J_PELVIS,1,7}}, 10, .8f);
            m.lump({.086f*s,1.300f,-.158f}, {.034f,.034f,.014f}, J_CHEST, 6, 10, 5); m.lump({.086f*s,1.300f,-.166f}, {.021f,.021f,.012f}, J_CHEST, 5, 10, 5);
        }
        m.slab({0,1.795f,-.015f}, {.013f,.010f,.085f}, J_HEAD, 6); m.slab({0,1.255f,.118f}, {.052f,.050f,.012f}, J_SPINE, 2);
        m.loft({{1.435f,.128f,.112f,0,-.004f,J_CHEST,J_CHEST,1,6},{1.475f,.146f,.130f,0,-.004f,J_CHEST,J_CHEST,1,6},{1.515f,.130f,.122f,0,-.004f,J_CHEST,J_HEAD,.7f,6},{1.545f,.098f,.100f,0,-.002f,J_CHEST,J_HEAD,.5f,6}}, 14, 1); // rolled hood
    } else if (kind == BODY_GADFLY) { // green armour, copper joints, big amber eyes, four stiff wings
        m.lump({0,1.655f,0}, {.112f,.130f,.130f}, J_HEAD, 3, 14, 8, .9f); m.slab({0,1.590f,.112f}, {.026f,.040f,.040f}, J_HEAD, 5); m.slab({0,1.545f,.140f}, {.010f,.046f,.012f}, J_HEAD, 5);
        m.slab({0,1.38f,.125f}, {.105f,.055f,.022f}, J_CHEST, 5); m.slab({0,1.28f,.120f}, {.080f,.030f,.018f}, J_SPINE, 3); m.slab({0,1.20f,.112f}, {.070f,.028f,.018f}, J_SPINE, 3); m.lump({0,1.30f,-.150f}, {.090f,.150f,.070f}, J_CHEST, 6, 10, 6, .7f);
        for (int s = -1; s <= 1; s += 2) { m.lump({.066f*s,1.680f,.062f}, {.056f,.066f,.066f}, J_HEAD, 7, 12, 7); m.lump({.200f*s,1.455f,0}, {.100f,.066f,.100f}, s > 0 ? J_UARM_L : J_UARM_R, 5, 12, 5, .6f);
            m.loft({{1.50f,.012f,.010f,.040f*s,-.170f,J_CHEST,J_CHEST,1,7},{1.62f,.075f,.006f,.150f*s,-.230f,J_CHEST,J_CHEST,1,7},{1.86f,.085f,.005f,.330f*s,-.330f,J_CHEST,J_CHEST,1,7},{1.98f,.020f,.004f,.420f*s,-.370f,J_CHEST,J_CHEST,1,7}}, 8, .8f);
            m.loft({{1.34f,.012f,.010f,.050f*s,-.190f,J_CHEST,J_CHEST,1,7},{1.22f,.060f,.006f,.170f*s,-.260f,J_CHEST,J_CHEST,1,7},{1.00f,.060f,.005f,.300f*s,-.330f,J_CHEST,J_CHEST,1,7},{.90f,.014f,.004f,.350f*s,-.350f,J_CHEST,J_CHEST,1,7}}, 8, .8f); }
        m.loft({{1.02f,.030f,.030f,-.185f,.045f,J_FARM_R,J_FARM_R,1,6},{.86f,.022f,.022f,-.185f,.055f,J_FARM_R,J_FARM_R,1,5},{.60f,.007f,.007f,-.185f,.060f,J_FARM_R,J_FARM_R,1,7}}, 8, 1); // stinger
    } else if (kind == BODY_WEAVER) { // a hooded coat that is mostly filament
        m.lump({0,1.640f,.010f}, {.085f,.115f,.100f}, J_HEAD, 4, 12, 8); m.lump({0,1.672f,-.030f}, {.132f,.158f,.142f}, J_HEAD, 3, 14, 9, .9f); m.slab({0,1.790f,.050f}, {.080f,.022f,.060f}, J_HEAD, 3);
        for (int s = -1; s <= 1; s += 2) { m.lump({.040f*s,1.655f,.112f}, {.022f,.009f,.012f}, J_HEAD, 7, 8, 5); m.slab({.112f*s,1.620f,.070f}, {.020f,.100f,.040f}, J_HEAD, 3);
            for (int k = 0; k < 3; k++) m.loft({{1.42f,.008f,.008f,(.05f+k*.05f)*s,-.13f,J_CHEST,J_CHEST,1,5},{1.10f,.007f,.007f,(.10f+k*.09f)*s,-.24f-k*.02f,J_CHEST,J_SPINE,.7f,5},{.70f,.006f,.006f,(.13f+k*.13f)*s,-.34f+k*.03f,J_SPINE,J_PELVIS,.6f,5},{.30f+k*.12f,.003f,.003f,(.12f+k*.16f)*s,-.40f+k*.05f,J_PELVIS,J_PELVIS,1,7}}, 6, 1); }
        m.loft({{1.545f,.090f,.090f,0,0,J_CHEST,J_HEAD,.6f,3},{1.490f,.190f,.135f,0,0,J_CHEST,J_CHEST,1,3},{1.400f,.255f,.160f,0,0,J_CHEST,J_CHEST,1,3},{1.330f,.262f,.165f,0,0,J_CHEST,J_CHEST,1,0}}, 16, .9f, true, false);
        m.loft({{1.10f,.150f,.118f,0,0,J_SPINE,J_PELVIS,.5f,0},{.92f,.178f,.150f,0,0,J_PELVIS,J_PELVIS,1,0},{.60f,.215f,.190f,0,-.01f,J_PELVIS,J_PELVIS,1,0},{.26f,.255f,.230f,0,-.02f,J_PELVIS,J_PELVIS,1,0}}, 16, .9f, false, false);
        m.slab({0,1.075f,.128f}, {.030f,.030f,.010f}, J_SPINE, 7);
    } else if (W) {
        m.slab({0,1.655f,.0f}, {.095f,.105f,.105f}, J_HEAD, 3); m.slab({0,1.67f,.098f}, {.075f,.014f,.014f}, J_HEAD, 7); // slot eye
        m.slab({0,1.37f,.155f}, {.05f,.05f,.02f}, J_CHEST, 7); m.slab({0,1.33f,-.18f}, {.13f,.12f,.06f}, J_CHEST, 6);
        m.slab({0,1.44f,.02f}, {.20f,.03f,.16f}, J_CHEST, 0);
    } else {
        m.lump({0,1.64f,.01f}, {.082f,.115f,.098f}, J_HEAD, 4, K ? 14 : 9, K ? 9 : 6); m.lump({0,1.675f,-.014f}, {.092f,.105f,.104f}, J_HEAD, 3, K ? 14 : 9, K ? 8 : 5);
        if (K) { // a face you can read from across a panel
            for (int s = -1; s <= 1; s += 2) { m.lump({.033f*s,1.647f,.097f}, {.014f,.020f,.010f}, J_HEAD, 6, 8, 5); m.slab({.034f*s,1.683f,.100f}, {.020f,.005f,.008f}, J_HEAD, 6); m.lump({.084f*s,1.64f,.0f}, {.012f,.024f,.018f}, J_HEAD, 4, 6, 4); m.slab({.05f*s,1.40f,.128f}, {.034f,.05f,.008f}, J_CHEST, 5); }
            m.lump({0,1.620f,.108f}, {.013f,.018f,.016f}, J_HEAD, 4, 6, 4); m.slab({0,1.583f,.094f}, {.022f,.004f,.008f}, J_HEAD, 6); m.lump({0,1.70f,.05f}, {.085f,.045f,.07f}, J_HEAD, 3, 12, 5); }
    }
}

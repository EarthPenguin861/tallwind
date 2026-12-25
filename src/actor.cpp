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
        float k = a == Anim::Walk ? .45f : clampf(speed / 11, .55f, 1.15f);
        p.r[J_SPINE] = {.12f + .2f * k * k, s * .12f, 0}; p.r[J_CHEST].y = -s * .3f * k; p.r[J_HEAD] = {-.2f * k, s * .15f * k, 0}; p.r[J_PELVIS].y = s * .16f * k;
        p.hip.y = -.03f - .05f * k + fabsf(c) * .07f * k;
        for (int q = 1; q >= -1; q -= 2) {
            float t = s * q, u = c * q;                                       // thigh swing, shin lift while recovering
            leg(p, q, .15f * k + t * .85f * k, .02f, .15f + std::max(0.f, u) * 1.75f * k, -.15f * t);
            arm(p, q, -t * .95f * k, .14f, .5f + .95f * k);
        } break; }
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
    Mesher m{v, idx}; bool W = kind == BODY_WARDEN, K = kind == BODY_CAST, C = kind == BODY_CITIZEN || K; int S = C && !K ? 7 : 12; float sq = W ? .55f : .85f, g = W ? 1.32f : 1;
    float waist = W ? .15f : .125f, chest = W ? .23f : .165f;
    m.loft({{.86f, .10f*g, .085f*g, 0,0, J_PELVIS,J_PELVIS,1, 1}, {.93f, .150f*g, .112f*g, 0,0, J_PELVIS,J_PELVIS,1, 1}, {1.01f, .142f*g, .108f*g, 0,0, J_PELVIS,J_SPINE,.6f, 1}, {1.02f, .150f*g, .114f*g, 0,0, J_PELVIS,J_SPINE,.5f, 6}, {1.055f, .150f*g, .114f*g, 0,0, J_PELVIS,J_SPINE,.4f, 6},
            {1.06f, waist+.02f, .108f*g, 0,0, J_PELVIS,J_SPINE,.3f, 0}, {1.14f, waist+.012f, .102f*g, 0,0, J_SPINE,J_CHEST,.7f, 0}, {1.25f, chest-.01f, .118f*g, 0,.005f, J_SPINE,J_CHEST,.2f, 0}, {1.36f, chest+.012f, .125f*g, 0,.005f, J_CHEST,J_CHEST,1, 0}, {1.43f, chest-.012f, .105f*g, 0,0, J_CHEST,J_CHEST,1, 0},
            {1.475f, .085f*g, .075f*g, 0,0, J_CHEST,J_CHEST,1, 0}, {1.51f, .062f*g, .062f*g, 0,0, J_CHEST,J_HEAD,.6f, W ? 6 : C ? 4 : 5}, {1.56f, .055f, .06f, 0,.005f, J_HEAD,J_HEAD,1, C ? 4 : 6}}, S + 2, sq);
    for (int s = 1; s >= -1; s -= 2) {
        int a = s > 0 ? J_UARM_L : J_UARM_R, l = s > 0 ? J_THIGH_L : J_THIGH_R; float x = .185f * s * (W ? 1.18f : 1), h = .095f * s, t = W ? 1.45f : 1, sleeve = C && !K ? 4 : 0;
        m.loft({{1.485f, .03f*t, .035f*t, x-.02f*s,0, J_CHEST,a,.5f, 0}, {1.46f, .058f*t, .066f*t, x,0, J_CHEST,a,.3f, 0}, {1.40f, .063f*t, .068f*t, x,0, J_CHEST,a,.05f, 0}, {1.28f, .054f*t, .056f*t, x,0, a,a,1, 0}, {1.18f, .047f*t, .050f*t, x,0, a,a+1,.8f, 0}, {1.14f, .046f*t, .050f*t, x,0, a,a+1,.5f, int(sleeve)}, {1.10f, .046f*t, .048f*t, x,0, a,a+1,.2f, int(sleeve)},
                {1.03f, .043f*t, .046f*t, x,0, a+1,a+1,1, int(sleeve)}, {.965f, .038f*t, .042f*t, x,0, a+1,a+1,1, int(sleeve)}, {.96f, .047f*t, .050f*t, x,0, a+1,a+1,1, C ? 4 : 2}, {.905f, .037f*t, .042f*t, x,0, a+1,a+2,.5f, C ? 4 : 2}, {.86f, .030f*t, .050f*t, x,.004f, a+2,a+2,1, C ? 4 : 2}, {.80f, .027f*t, .043f*t, x,.012f, a+2,a+2,1, C ? 4 : 2}, {.775f, .014f*t, .022f*t, x,.014f, a+2,a+2,1, C ? 4 : 2}}, S, .9f);
        float k = W ? 1.3f : 1;
        m.loft({{.95f, .06f*k, .07f*k, h,0, J_PELVIS,l,.6f, 1}, {.89f, .083f*k, .094f*k, h,0, J_PELVIS,l,.3f, 1}, {.78f, .080f*k, .089f*k, h,0, l,l,1, 1}, {.62f, .064f*k, .070f*k, h,.004f, l,l,1, 1}, {.54f, .057f*k, .063f*k, h,.006f, l,l+1,.75f, 1}, {.50f, .055f*k, .062f*k, h,.006f, l,l+1,.5f, 1}, {.45f, .054f*k, .058f*k, h,0, l,l+1,.2f, 1},
                {.38f, .055f*k, .064f*k, h,-.012f, l+1,l+1,1, 1}, {.30f, .050f*k, .057f*k, h,-.01f, l+1,l+1,1, 1}, {.295f, .060f*k, .066f*k, h,-.01f, l+1,l+1,1, 2}, {.18f, .046f*k, .050f*k, h,0, l+1,l+1,1, 2}, {.09f, .042f*k, .050f*k, h,0, l+1,l+2,.4f, 2}}, S, .9f);
        m.loft({{.0f, .044f*k, .125f*k, h,.055f, l+2,l+2,1, 6}, {.022f, .050f*k, .135f*k, h,.055f, l+2,l+2,1, 6}, {.026f, .047f*k, .128f*k, h,.055f, l+2,l+2,1, 2}, {.065f, .043f*k, .10f*k, h,.035f, l+2,l+2,1, 2}, {.115f, .036f*k, .052f*k, h,.0f, l+2,l+2,1, 2}}, S, .7f);
        if (!C) { // winch housing on each forearm
            m.slab({x + .045f * s * t, 1.03f, 0}, {.018f*t, .05f, .032f}, a + 1, W ? 6 : 5);
            m.slab({h, .50f, .062f * k}, {.040f*k, .052f, .016f}, l + 1, W ? 0 : 6);
        }
        if (W) m.lump({x + .01f * s, 1.45f, 0}, {.115f, .085f, .12f}, a, 0, 10, 5, .6f);
    }
    if (kind == BODY_WREN) {
        m.lump({0,1.655f,.0f}, {.118f,.138f,.138f}, J_HEAD, 3, 16, 10, .92f);                      // helmet
        m.lump({0,1.650f,.040f}, {.106f,.052f,.112f}, J_HEAD, 4, 16, 6, .8f);                      // visor band
        m.slab({0,1.785f,-.02f}, {.012f,.014f,.09f}, J_HEAD, 5);                                   // crest
        for (int s = -1; s <= 1; s += 2) m.lump({.115f*s,1.64f,-.015f}, {.018f,.036f,.036f}, J_HEAD, 5, 8, 4);
        m.slab({0,1.30f,-.165f}, {.105f,.125f,.055f}, J_CHEST, 5); m.slab({0,1.375f,-.225f}, {.085f,.035f,.016f}, J_CHEST, 7); // courier pack
        for (int s = -1; s <= 1; s += 2) m.slab({.085f*s,1.36f,.128f}, {.014f,.085f,.012f}, J_CHEST, 6);
        m.slab({0,1.25f,.132f}, {.10f,.010f,.010f}, J_CHEST, 6); m.slab({.155f,.98f,.0f}, {.022f,.05f,.05f}, J_PELVIS, 6); m.slab({-.155f,.98f,.0f}, {.022f,.05f,.05f}, J_PELVIS, 6);
        m.loft({{1.455f,.10f,.095f,0,.0f,J_CHEST,J_CHEST,1,5},{1.49f,.108f,.102f,0,.004f,J_CHEST,J_HEAD,.8f,5},{1.525f,.088f,.088f,0,.004f,J_CHEST,J_HEAD,.5f,5}}, 14, 1); // scarf collar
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

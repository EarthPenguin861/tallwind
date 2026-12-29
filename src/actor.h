#pragma once
#include "base.h"
// One 16-joint rig, posed entirely in code.
enum Joint { J_PELVIS, J_SPINE, J_CHEST, J_HEAD, J_UARM_L, J_FARM_L, J_HAND_L, J_UARM_R, J_FARM_R, J_HAND_R, J_THIGH_L, J_SHIN_L, J_FOOT_L, J_THIGH_R, J_SHIN_R, J_FOOT_R, J_COUNT };
struct Pose { V3 r[J_COUNT]; V3 hip; };             // joint angles and hip offset
Pose mixPose(const Pose& a, const Pose& b, float t);

enum class Anim { Idle, Run, Fall, Rise, Dive, Swing, WallRun, Zip, Crouch, Punch1, Punch2, Kick, Upper, Dodge, Hurt, Down, Aim, Windup, Slam, Tuck, Spin, Walk, Guard, Yank, Talk, Brace, Limp, Bound, Ride };
Pose animPose(Anim a, float phase, float speed);

struct Rig {
    Pose pose; Anim cur = Anim::Idle; float phase = 0, time = 0;
    V3 pos, fwd{0,0,1}, up{0,1,0}; float scale = 1, flip = 0;
    M4 world[J_COUNT], skin[J_COUNT];
    bool ropeArm[2] = {false, false}; V3 ropeTo;    // arm aimed at the tether, [0] left
    V3 sway, swayV, headWas, headV; bool swayOn = false; float gust = 0;    // how far the tips of the hair trail behind the head, in metres
    void swing(float dt); void set(Anim a) { if (a != cur) { cur = a; time = 0; } }
    void update(float dt, float speed, float blend = 12);
    void solve();
    V3 at(Joint j, V3 off = {}) const { return world[j].point(off); }
};
struct BodyVtx { V3 p; uint32_t n; uint8_t joint[2], weight, color, mat, open, edge, loose; }; // loose: how freely it swings (hair)
enum BodyKind { BODY_HERO, BODY_ALEX, BODY_PRIYA, BODY_DEZ, BODY_SAM, BODY_JUNIE, BODY_VOSS, BODY_WEAVER, BODY_GADFLY, BODY_GLITCH, BODY_MAN, BODY_WOMAN, BODY_SENTRY, BODY_BRUTE, BODY_FORMAL, BODY_HAIR, BODY_HAIR_CROP, BODY_HAIR_BACK, BODY_HAIR_CURLS, BODY_HAIR_BUZZ, BODY_HAIR_AFRO, BODY_HAIR_BRAIDS, BODY_HAIR_BUN, BODY_HAIR_TAIL, BODY_HAIR_LONG, BODY_MOTH, BODY_BEETLE, BODY_DRONE, BODY_SHIELD, BODY_NODE, BODY_SPOOL, BODY_G_BIND, BODY_G_KNOT, BODY_G_GUST, BODY_G_SNAP, BODY_G_SHOCK, BODY_G_REEL, BODY_G_LIFT, BODY_G_FLY, BODY_G_STRAP, BODY_COUNT }; // cast in story order; from BODY_DRONE on, props in one piece

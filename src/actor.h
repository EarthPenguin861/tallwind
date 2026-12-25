#pragma once
#include "base.h"
// One 16-joint rig, posed entirely in code.
enum Joint { J_PELVIS, J_SPINE, J_CHEST, J_HEAD, J_UARM_L, J_FARM_L, J_HAND_L, J_UARM_R, J_FARM_R, J_HAND_R, J_THIGH_L, J_SHIN_L, J_FOOT_L, J_THIGH_R, J_SHIN_R, J_FOOT_R, J_COUNT };
struct Pose { V3 r[J_COUNT]; V3 hip; };             // joint angles and hip offset
Pose mixPose(const Pose& a, const Pose& b, float t);

enum class Anim { Idle, Run, Fall, Rise, Dive, Swing, WallRun, Zip, Crouch, Punch1, Punch2, Kick, Upper, Dodge, Hurt, Down, Aim, Windup, Slam, Tuck, Spin, Walk, Guard, Yank, Talk, Brace };
Pose animPose(Anim a, float phase, float speed);

struct Rig {
    Pose pose; Anim cur = Anim::Idle; float phase = 0, time = 0;
    V3 pos, fwd{0,0,1}, up{0,1,0}; float scale = 1, flip = 0;
    M4 world[J_COUNT], skin[J_COUNT];
    bool ropeArm[2] = {false, false}; V3 ropeTo;    // arm aimed at the tether, [0] left
    void set(Anim a) { if (a != cur) { cur = a; time = 0; } }
    void update(float dt, float speed, float blend = 12);
    void solve();
    V3 at(Joint j, V3 off = {}) const { return world[j].point(off); }
};
struct BodyVtx { V3 p; uint32_t n; uint8_t joint[2], weight, color; };
enum BodyKind { BODY_HERO, BODY_SENTRY, BODY_CITIZEN, BODY_CAST, BODY_GADFLY, BODY_WEAVER, BODY_COUNT };
void buildBody(BodyKind kind, std::vector<BodyVtx>& v, std::vector<uint16_t>& idx);

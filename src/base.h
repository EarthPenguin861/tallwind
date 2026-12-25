// Tallwind - shared maths, platform hooks and small helpers.
#pragma once
#ifdef __APPLE__
#include <OpenGLES/ES3/gl.h>
#else
#include <GLES3/gl3.h>
#endif
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

constexpr float PI = 3.14159265f;
struct V2 { float x = 0, y = 0; };
struct V3 {
    float x = 0, y = 0, z = 0;
    V3 operator+(V3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    V3 operator-(V3 b) const { return {x - b.x, y - b.y, z - b.z}; }
    V3 operator*(float s) const { return {x * s, y * s, z * s}; }
    V3 operator*(V3 b) const { return {x * b.x, y * b.y, z * b.z}; }
    V3 operator/(float s) const { return *this * (1 / s); }
    V3 operator-() const { return {-x, -y, -z}; }
    V3& operator+=(V3 b) { return *this = *this + b; }
    V3& operator-=(V3 b) { return *this = *this - b; }
    V3& operator*=(float s) { return *this = *this * s; }
};
struct V4 { float x = 0, y = 0, z = 0, w = 0; };
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a, V3 fallback = {0, 0, 1}) { float l = len(a); return l > 1e-5f ? a / l : fallback; }
inline V3 flat(V3 a) { return {a.x, 0, a.z}; }
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float sat(float v) { return clampf(v, 0, 1); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
inline V3 mix3(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float v) { float t = sat((v - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float damp(float rate, float dt) { return 1 - std::exp(-rate * dt); }
inline float wrapPi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
// yaw 0 looks along +z; the character's left hand is +x.
inline V3 yawDir(float y) { return {std::sin(y), 0, std::cos(y)}; }
inline V3 yawRight(float y) { return {-std::cos(y), 0, std::sin(y)}; }
inline float yawOf(V3 d) { return std::atan2(d.x, d.z); }

struct M4 {
    float m[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    M4 operator*(const M4& b) const {
        M4 r;
        for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++)
            r.m[c*4+i] = m[i]*b.m[c*4] + m[4+i]*b.m[c*4+1] + m[8+i]*b.m[c*4+2] + m[12+i]*b.m[c*4+3];
        return r;
    }
    V3 point(V3 p) const { return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12], m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13], m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]}; }
    V3 dir(V3 p) const { return {m[0]*p.x+m[4]*p.y+m[8]*p.z, m[1]*p.x+m[5]*p.y+m[9]*p.z, m[2]*p.x+m[6]*p.y+m[10]*p.z}; }
    V3 invDir(V3 p) const { return {m[0]*p.x+m[1]*p.y+m[2]*p.z, m[4]*p.x+m[5]*p.y+m[6]*p.z, m[8]*p.x+m[9]*p.y+m[10]*p.z}; }
    V4 full(V3 p) const { return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12], m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13], m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14], m[3]*p.x+m[7]*p.y+m[11]*p.z+m[15]}; }
    V3 pos() const { return {m[12], m[13], m[14]}; }
};
inline M4 translate(V3 t) { M4 r; r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
inline M4 scaleM(float s) { M4 r; r.m[0] = r.m[5] = r.m[10] = s; return r; }
inline M4 basis(V3 x, V3 y, V3 z) { M4 r; float v[] = {x.x,x.y,x.z,0, y.x,y.y,y.z,0, z.x,z.y,z.z,0, 0,0,0,1}; memcpy(r.m, v, 64); return r; }
inline M4 euler(V3 e) { // Ry * Rx * Rz
    float cx = cosf(e.x), sx = sinf(e.x), cy = cosf(e.y), sy = sinf(e.y), cz = cosf(e.z), sz = sinf(e.z);
    M4 X = basis({1,0,0}, {0,cx,sx}, {0,-sx,cx}), Y = basis({cy,0,-sy}, {0,1,0}, {sy,0,cy}), Z = basis({cz,sz,0}, {-sz,cz,0}, {0,0,1});
    return Y * X * Z;
}
inline M4 perspective(float fovy, float aspect, float n, float f) {
    M4 r; float t = 1 / tanf(fovy / 2); memset(r.m, 0, 64);
    r.m[0] = t / aspect; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f); return r;
}
inline M4 ortho(float hw, float hh, float n, float f) {
    M4 r; r.m[0] = 1 / hw; r.m[5] = 1 / hh; r.m[10] = -2 / (f - n); r.m[14] = -(f + n) / (f - n); return r;
}
inline M4 lookAt(V3 e, V3 at, V3 up) {
    V3 f = norm(at - e), s = norm(cross(f, up), {1,0,0}), u = cross(s, f);
    M4 r; float v[] = {s.x,u.x,-f.x,0, s.y,u.y,-f.y,0, s.z,u.z,-f.z,0, -dot(s,e),-dot(u,e),dot(f,e),1}; memcpy(r.m, v, 64); return r;
}
struct Rng {
    uint32_t s = 1;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() & 0xffffff) / 16777216.f; }
    float f(float a, float b) { return a + (b - a) * f(); }
    int i(int n) { return int(next() % uint32_t(n)); }
};
inline uint32_t rgba(V3 c, float a = 1) {
    auto b = [](float v) { return uint32_t(sat(v) * 255 + .5f); };
    return b(c.x) | b(c.y) << 8 | b(c.z) << 16 | b(a) << 24;
}
inline uint32_t snorm(V3 n, float w = 0) {
    auto b = [](float v) { return uint32_t(uint8_t(int8_t(clampf(v, -1, 1) * 127))); };
    return b(n.x) | b(n.y) << 8 | b(n.z) << 16 | b(w) << 24;
}

// What the platform layer fills in once a frame.
struct Pad {
    float lx = 0, ly = 0, rx = 0, ry = 0;          // sticks, up and right positive
    bool a = false, b = false, x = false, y = false;
    bool l1 = false, r1 = false, l2 = false, r2 = false;
    bool up = false, down = false, left = false, right = false, menu = false;
    bool remote = false;                           // Siri Remote: a = click, x = play/pause
};
// Persistent storage, implemented per platform.
std::string platformLoad();
void platformSave(const std::string& data);

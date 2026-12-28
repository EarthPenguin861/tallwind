#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float uAo;
    float uCrisp;
    float uBlur;
    float uDim;
    float uSat;
    float2 uS;
    float2 uFx;
    float4 uFlash;
};

struct f_8ecb41bd6b11cc54_out
{
    float4 o [[color(0)]];
};

struct f_8ecb41bd6b11cc54_in
{
    float2 vUv [[user(locn0)]];
};

static inline __attribute__((always_inline))
float3 smoothed(thread const float2& u, thread const float2& lim, thread const float3& m, texture2d<float> uT, sampler uTSmplr, constant U& _28)
{
    float a = dot(uT.sample(uTSmplr, fast::min(u + (_28.uFx * float2(-0.5)), lim)).xyz, float3(0.300000011920928955078125, 0.589999973773956298828125, 0.10999999940395355224609375));
    float b = dot(uT.sample(uTSmplr, fast::min(u + (_28.uFx * float2(0.5, -0.5)), lim)).xyz, float3(0.300000011920928955078125, 0.589999973773956298828125, 0.10999999940395355224609375));
    float c = dot(uT.sample(uTSmplr, fast::min(u + (_28.uFx * float2(-0.5, 0.5)), lim)).xyz, float3(0.300000011920928955078125, 0.589999973773956298828125, 0.10999999940395355224609375));
    float d = dot(uT.sample(uTSmplr, fast::min(u + (_28.uFx * float2(0.5)), lim)).xyz, float3(0.300000011920928955078125, 0.589999973773956298828125, 0.10999999940395355224609375));
    float e = dot(m, float3(0.300000011920928955078125, 0.589999973773956298828125, 0.10999999940395355224609375));
    float lo = fast::min(e, fast::min(fast::min(a, b), fast::min(c, d)));
    float hi = fast::max(e, fast::max(fast::max(a, b), fast::max(c, d)));
    float grain = e - ((((a + b) + c) + d) * 0.25);
    if ((hi - lo) < fast::max(0.02999999932944774627685546875, hi * 0.100000001490116119384765625))
    {
        return m + float3(grain * _28.uCrisp);
    }
    float2 g = float2(((c + d) - a) - b, ((a + c) - b) - d);
    g = float2(g.x, -g.y);
    g *= (1.0 / (fast::min(abs(g.x), abs(g.y)) + fast::max((((a + b) + c) + d) * 0.02999999932944774627685546875, 0.008000000379979610443115234375)));
    g = fast::clamp(float2(g.x, -g.y), float2(-6.0), float2(6.0)) * _28.uFx;
    float3 p = (uT.sample(uTSmplr, fast::min(u - (g * 0.166999995708465576171875), lim)).xyz + uT.sample(uTSmplr, fast::min(u + (g * 0.166999995708465576171875), lim)).xyz) * 0.5;
    float3 q = (p * 0.5) + ((uT.sample(uTSmplr, fast::min(u - (g * 0.5), lim)).xyz + uT.sample(uTSmplr, fast::min(u + (g * 0.5), lim)).xyz) * 0.25);
    float k = dot(q, float3(0.300000011920928955078125, 0.589999973773956298828125, 0.10999999940395355224609375));
    float back = fast::clamp(k + ((grain * _28.uCrisp) * 0.20000000298023223876953125), lo, hi) - k;
    float3 _275;
    if ((k < lo) || (k > hi))
    {
        _275 = p;
    }
    else
    {
        _275 = q + float3(back);
    }
    return _275;
}

fragment f_8ecb41bd6b11cc54_out f_8ecb41bd6b11cc54(f_8ecb41bd6b11cc54_in in [[stage_in]], constant U& _28 [[buffer(0)]], texture2d<float> uT [[texture(0)]], texture2d<float> uB [[texture(1)]], texture2d<float> uA [[texture(2)]], sampler uTSmplr [[sampler(0)]], sampler uBSmplr [[sampler(1)]], sampler uASmplr [[sampler(2)]])
{
    f_8ecb41bd6b11cc54_out out = {};
    float2 p = in.vUv - float2(0.5);
    float r = dot(p, p);
    float2 lim = _28.uS - float2(0.00120000005699694156646728515625, 0.00200000009499490261077880859375);
    float3 c = uT.sample(uTSmplr, fast::min(in.vUv * _28.uS, lim)).xyz;
    if (_28.uFx.x > 0.0)
    {
        float2 param = in.vUv * _28.uS;
        float2 param_1 = lim;
        float3 param_2 = c;
        c = smoothed(param, param_1, param_2, uT, uTSmplr, _28);
    }
    if (_28.uBlur > 0.00999999977648258209228515625)
    {
        float2 s = (((p * _28.uBlur) * r) * r) * 0.085000000894069671630859375;
        for (int i = 1; i < 4; i++)
        {
            c += uT.sample(uTSmplr, fast::min((in.vUv - (s * float(i))) * _28.uS, lim)).xyz;
        }
        c *= 0.25;
    }
    float a = uA.sample(uASmplr, fast::min(in.vUv * _28.uS, lim)).x;
    float b = dot(c, float3(0.300000011920928955078125, 0.589999973773956298828125, 0.10999999940395355224609375));
    a = mix(1.0, a, _28.uAo * (1.0 - (0.64999997615814208984375 * smoothstep(0.449999988079071044921875, 0.949999988079071044921875, b))));
    c *= float3(a, mix(a, 1.0, 0.02999999932944774627685546875), mix(a, 1.0, 0.070000000298023223876953125));
    c += (uB.sample(uBSmplr, fast::min(in.vUv * _28.uS, _28.uS - float2(0.0040000001899898052215576171875, 0.007000000216066837310791015625))).xyz * 0.23999999463558197021484375);
    float l = dot(c, float3(0.300000011920928955078125, 0.589999973773956298828125, 0.10999999940395355224609375));
    c = mix(float3(l), c, float3(_28.uSat));
    c = mix(c, (c * c) * (float3(3.0) - (c * 2.0)), float3(0.14000000059604644775390625));
    c *= (1.0 - (r * 0.300000011920928955078125));
    c = mix(c, _28.uFlash.xyz, float3(_28.uFlash.w * smoothstep(0.0500000007450580596923828125, 0.5, r)));
    out.o = float4(c * (1.0 - _28.uDim), 1.0);
    return out;
}


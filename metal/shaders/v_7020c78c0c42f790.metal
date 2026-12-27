#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    float4x4 uB[16];
    float3 uSway;
    float4 uHead;
    float3 uPal[8];
    float uGlow;
    float4x4 uFlip;
    float uMetalY;
};

struct v_7020c78c0c42f790_out
{
    float3 vP [[user(locn0)]];
    float3 vN [[user(locn1)]];
    float3 vC [[user(locn2)]];
    float3 vB [[user(locn3)]];
    float2 vA [[user(locn4)]];
    float vG [[user(locn5)]];
    int vM [[user(locn6)]];
    float4 gl_Position [[position]];
};

struct v_7020c78c0c42f790_in
{
    float3 aP [[attribute(0)]];
    float4 aN [[attribute(1)]];
    uint4 aJ [[attribute(2)]];
    uint4 aX [[attribute(3)]];
};

static inline __attribute__((always_inline))
float4x4 sk(thread uint4& aJ, constant U& _39)
{
    float w = float(aJ.z) / 255.0;
    float4x4 _49 = _39.uB[aJ.x] * w;
    float4x4 _58 = _39.uB[aJ.y] * (1.0 - w);
    return float4x4(_49[0] + _58[0], _49[1] + _58[1], _49[2] + _58[2], _49[3] + _58[3]);
}

static inline __attribute__((always_inline))
float3 hang(thread float3& p, constant U& _39, thread uint4& aX, thread float3& aP)
{
    float k = float(aX.w) / 255.0;
    if (k > 0.0)
    {
        float a = (k * k) * (3.0 - (2.0 * k));
        p += ((_39.uSway * a) * (1.0 + ((0.1599999964237213134765625 * sin((aP.x * 47.0) + 1.0)) * sin((aP.z * 39.0) + (aP.x * 21.0)))));
        float2 f = p.xz - _39.uHead.xz;
        float3 _156 = p;
        float2 _158 = _156.xz + ((((f / float2(fast::max(length(f), 0.0199999995529651641845703125))) * fast::max(_39.uSway.y, 0.0)) * a) * 1.10000002384185791015625);
        p.x = _158.x;
        p.z = _158.y;
        float3 d = p - _39.uHead.xyz;
        float l = length(d);
        if (l < _39.uHead.w)
        {
            p = _39.uHead.xyz + (d * (_39.uHead.w / fast::max(l, 0.001000000047497451305389404296875)));
        }
    }
    return p;
}

static inline __attribute__((always_inline))
void main_(thread uint4& aJ, constant U& _39, thread uint4& aX, thread float3& aP, thread float3& vP, thread float3& vN, thread float4& aN, thread float3& vC, thread float3& vB, thread float2& vA, thread int& vM, thread float& vG, thread float4& gl_Position)
{
    float4x4 m = sk(aJ, _39);
    float4 p = m * float4(aP, 1.0);
    float3 param = p.xyz;
    float3 _208 = hang(param, _39, aX, aP);
    p.x = _208.x;
    p.y = _208.y;
    p.z = _208.z;
    p = _39.uFlip * p;
    vP = p.xyz;
    vN = float3x3(_39.uFlip[0].xyz, _39.uFlip[1].xyz, _39.uFlip[2].xyz) * (float3x3(m[0].xyz, m[1].xyz, m[2].xyz) * aN.xyz);
    vC = _39.uPal[aJ.w];
    vB = aP;
    vA = float2(aX.yz) / float2(255.0);
    vM = int(aX.x);
    float _275;
    if (vM == 7)
    {
        _275 = _39.uGlow;
    }
    else
    {
        _275 = 0.0;
    }
    vG = _275;
    gl_Position = _39.uVp * p;
}

vertex v_7020c78c0c42f790_out v_7020c78c0c42f790(v_7020c78c0c42f790_in in [[stage_in]], constant U& _39 [[buffer(0)]])
{
    v_7020c78c0c42f790_out out = {};
    main_(in.aJ, _39, in.aX, in.aP, out.vP, out.vN, in.aN, out.vC, out.vB, out.vA, out.vM, out.vG, out.gl_Position);
    out.gl_Position.y *= _39.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


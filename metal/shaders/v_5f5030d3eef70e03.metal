#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    float uMetalY;
};

struct v_5f5030d3eef70e03_out
{
    float4 gl_Position [[position]];
};

struct v_5f5030d3eef70e03_in
{
    float3 aP [[attribute(0)]];
    float4 iP [[attribute(5)]];
    float4 iC [[attribute(6)]];
};

static inline __attribute__((always_inline))
float3 rt(thread const float3& p, thread float4& iP)
{
    float s = sin(iP.w);
    float c = cos(iP.w);
    return float3((p.x * c) + (p.z * s), p.y, ((-p.x) * s) + (p.z * c));
}

static inline __attribute__((always_inline))
void main_(thread float4& iP, thread float3& aP, thread float4& iC, thread float4& gl_Position, constant U& _96)
{
    float3 p = aP;
    bool _66 = iC.w > 0.5;
    bool _73;
    if (_66)
    {
        _73 = iC.w < 1.5;
    }
    else
    {
        _73 = _66;
    }
    bool _80;
    if (_73)
    {
        _80 = p.y > 1.0;
    }
    else
    {
        _80 = _73;
    }
    if (_80)
    {
        p.y *= 1.35000002384185791015625;
    }
    float3 param = p;
    gl_Position = _96.uVp * float4(rt(param, iP) + iP.xyz, 1.0);
}

vertex v_5f5030d3eef70e03_out v_5f5030d3eef70e03(v_5f5030d3eef70e03_in in [[stage_in]], constant U& _96 [[buffer(0)]])
{
    v_5f5030d3eef70e03_out out = {};
    main_(in.iP, in.aP, in.iC, out.gl_Position, _96);
    out.gl_Position.y *= _96.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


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
    float uMetalY;
};

struct v_6bcfbf0e50bc7850_out
{
    float4 gl_Position [[position]];
};

struct v_6bcfbf0e50bc7850_in
{
    float3 aP [[attribute(0)]];
    uint4 aJ [[attribute(2)]];
    uint4 aX [[attribute(3)]];
};

static inline __attribute__((always_inline))
float4x4 sk(thread uint4& aJ, constant U& _37)
{
    float w = float(aJ.z) / 255.0;
    float4x4 _47 = _37.uB[aJ.x] * w;
    float4x4 _56 = _37.uB[aJ.y] * (1.0 - w);
    return float4x4(_47[0] + _56[0], _47[1] + _56[1], _47[2] + _56[2], _47[3] + _56[3]);
}

static inline __attribute__((always_inline))
float3 hang(thread float3& p, constant U& _37, thread uint4& aX, thread float3& aP)
{
    float k = float(aX.w) / 255.0;
    if (k > 0.0)
    {
        float a = (k * k) * (3.0 - (2.0 * k));
        p += ((_37.uSway * a) * (1.0 + ((0.1599999964237213134765625 * sin((aP.x * 47.0) + 1.0)) * sin((aP.z * 39.0) + (aP.x * 21.0)))));
        float2 f = p.xz - _37.uHead.xz;
        float3 _154 = p;
        float2 _156 = _154.xz + ((((f / float2(fast::max(length(f), 0.0199999995529651641845703125))) * fast::max(_37.uSway.y, 0.0)) * a) * 1.10000002384185791015625);
        p.x = _156.x;
        p.z = _156.y;
        float3 d = p - _37.uHead.xyz;
        float l = length(d);
        if (l < _37.uHead.w)
        {
            p = _37.uHead.xyz + (d * (_37.uHead.w / fast::max(l, 0.001000000047497451305389404296875)));
        }
    }
    return p;
}

static inline __attribute__((always_inline))
void main_(thread uint4& aJ, constant U& _37, thread uint4& aX, thread float3& aP, thread float4& gl_Position)
{
    float3 param = (sk(aJ, _37) * float4(aP, 1.0)).xyz;
    float3 _206 = hang(param, _37, aX, aP);
    gl_Position = _37.uVp * float4(_206, 1.0);
}

vertex v_6bcfbf0e50bc7850_out v_6bcfbf0e50bc7850(v_6bcfbf0e50bc7850_in in [[stage_in]], constant U& _37 [[buffer(0)]])
{
    v_6bcfbf0e50bc7850_out out = {};
    main_(in.aJ, _37, in.aX, in.aP, out.gl_Position);
    out.gl_Position.y *= _37.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    float4x4 uM;
    float uMetalY;
};

struct v_16c127957ce50160_out
{
    float4 gl_Position [[position]];
};

struct v_16c127957ce50160_in
{
    float3 aP [[attribute(0)]];
};

static inline __attribute__((always_inline))
void main_(thread float4& gl_Position, constant U& _18, thread float3& aP)
{
    gl_Position = _18.uVp * (_18.uM * float4(aP, 1.0));
}

vertex v_16c127957ce50160_out v_16c127957ce50160(v_16c127957ce50160_in in [[stage_in]], constant U& _18 [[buffer(0)]])
{
    v_16c127957ce50160_out out = {};
    main_(out.gl_Position, _18, in.aP);
    out.gl_Position.y *= _18.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


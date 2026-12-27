#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    float uMetalY;
};

struct v_2a26c0c2b7225941_out
{
    float4 gl_Position [[position]];
};

struct v_2a26c0c2b7225941_in
{
    float3 aP [[attribute(0)]];
};

static inline __attribute__((always_inline))
void main_(thread float4& gl_Position, constant U& _18, thread float3& aP)
{
    gl_Position = _18.uVp * float4(aP, 1.0);
}

vertex v_2a26c0c2b7225941_out v_2a26c0c2b7225941(v_2a26c0c2b7225941_in in [[stage_in]], constant U& _18 [[buffer(0)]])
{
    v_2a26c0c2b7225941_out out = {};
    main_(out.gl_Position, _18, in.aP);
    out.gl_Position.y *= _18.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


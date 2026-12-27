#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    float uMetalY;
};

struct v_9ca27b1fade7a44e_out
{
    float4 vC [[user(locn0)]];
    float2 vUv [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct v_9ca27b1fade7a44e_in
{
    float3 aP [[attribute(0)]];
    float4 aC [[attribute(1)]];
    float2 aUv [[attribute(2)]];
};

static inline __attribute__((always_inline))
void main_(thread float4& vC, thread float4& aC, thread float2& vUv, thread float2& aUv, thread float4& gl_Position, constant U& _29, thread float3& aP)
{
    vC = aC;
    vUv = aUv;
    gl_Position = _29.uVp * float4(aP, 1.0);
}

vertex v_9ca27b1fade7a44e_out v_9ca27b1fade7a44e(v_9ca27b1fade7a44e_in in [[stage_in]], constant U& _29 [[buffer(0)]])
{
    v_9ca27b1fade7a44e_out out = {};
    main_(out.vC, in.aC, out.vUv, in.aUv, out.gl_Position, _29, in.aP);
    out.gl_Position.y *= _29.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


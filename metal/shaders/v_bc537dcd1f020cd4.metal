#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float uMetalY;
};

struct v_bc537dcd1f020cd4_out
{
    float4 vC [[user(locn0)]];
    float2 vUv [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct v_bc537dcd1f020cd4_in
{
    float2 aP [[attribute(0)]];
    float2 aUv [[attribute(1)]];
    float4 aC [[attribute(2)]];
};

static inline __attribute__((always_inline))
void main_(thread float4& vC, thread float4& aC, thread float2& vUv, thread float2& aUv, thread float4& gl_Position, thread float2& aP)
{
    vC = aC;
    vUv = aUv;
    gl_Position = float4((aP.x / 960.0) - 1.0, 1.0 - (aP.y / 540.0), 0.0, 1.0);
}

vertex v_bc537dcd1f020cd4_out v_bc537dcd1f020cd4(v_bc537dcd1f020cd4_in in [[stage_in]], constant U& _48 [[buffer(0)]])
{
    v_bc537dcd1f020cd4_out out = {};
    main_(out.vC, in.aC, out.vUv, in.aUv, out.gl_Position, in.aP);
    out.gl_Position.y *= _48.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    float uMetalY;
};

struct v_6bdba970a0f35f1c_out
{
    float3 vP [[user(locn0)]];
    float3 vN [[user(locn1)]];
    float3 vC [[user(locn2)]];
    float2 vUv [[user(locn3)]];
    int2 vM [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct v_6bdba970a0f35f1c_in
{
    float3 aP [[attribute(0)]];
    float4 aN [[attribute(1)]];
    float4 aC [[attribute(2)]];
    float2 aUv [[attribute(3)]];
    float4 aM [[attribute(4)]];
};

static inline __attribute__((always_inline))
void main_(thread float3& vP, thread float3& aP, thread float3& vN, thread float4& aN, thread float3& vC, thread float4& aC, thread float2& vUv, thread float2& aUv, thread int2& vM, thread float4& aM, thread float4& gl_Position, constant U& _54)
{
    vP = aP;
    vN = aN.xyz;
    vC = aC.xyz * aC.xyz;
    vUv = aUv;
    vM = int2((aM.xy * 255.0) + float2(0.5));
    gl_Position = _54.uVp * float4(aP, 1.0);
}

vertex v_6bdba970a0f35f1c_out v_6bdba970a0f35f1c(v_6bdba970a0f35f1c_in in [[stage_in]], constant U& _54 [[buffer(0)]])
{
    v_6bdba970a0f35f1c_out out = {};
    main_(out.vP, in.aP, out.vN, in.aN, out.vC, in.aC, out.vUv, in.aUv, out.vM, in.aM, out.gl_Position, _54);
    out.gl_Position.y *= _54.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


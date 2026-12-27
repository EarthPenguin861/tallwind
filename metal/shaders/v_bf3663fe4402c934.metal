#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    float4x4 uM;
    float4 uSelf;
    packed_float3 uO;
    float uMetalY;
};

struct v_bf3663fe4402c934_out
{
    float3 vP [[user(locn0)]];
    float3 vN [[user(locn1)]];
    float3 vC [[user(locn2)]];
    float3 vL [[user(locn3)]];
    float3 vQ [[user(locn4)]];
    float2 vUv [[user(locn5)]];
    float vG [[user(locn6)]];
    int2 vM [[user(locn7)]];
    float4 gl_Position [[position]];
};

struct v_bf3663fe4402c934_in
{
    float3 aP [[attribute(0)]];
    float4 aN [[attribute(1)]];
    float4 aC [[attribute(2)]];
    float2 aUv [[attribute(3)]];
    float4 aM [[attribute(4)]];
    float4 aL [[attribute(5)]];
};

static inline __attribute__((always_inline))
void main_(constant U& _16, thread float3& aP, thread float3& vP, thread float3& vN, thread float4& aN, thread float3& vC, thread float4& aC, thread float& vG, thread float3& vQ, thread float2& vUv, thread float2& aUv, thread int2& vM, thread float4& aM, thread float3& vL, thread float4& aL, thread float4& gl_Position)
{
    float4 p = _16.uM * float4(aP, 1.0);
    vP = p.xyz;
    vN = float3x3(_16.uM[0].xyz, _16.uM[1].xyz, _16.uM[2].xyz) * aN.xyz;
    vC = aC.xyz * aC.xyz;
    vG = aC.w;
    vQ = aP - float3(_16.uO);
    vUv = aUv;
    vM = int2((aM.xy * 255.0) + float2(0.5));
    float3 _99;
    if (_16.uSelf.w > 0.0)
    {
        _99 = _16.uSelf.xyz * (0.660000026226043701171875 + (0.3400000035762786865234375 * fast::normalize(vN).y));
    }
    else
    {
        _99 = (aL.xyz * aL.xyz) * 4.0;
    }
    vL = _99;
    gl_Position = _16.uVp * p;
}

vertex v_bf3663fe4402c934_out v_bf3663fe4402c934(v_bf3663fe4402c934_in in [[stage_in]], constant U& _16 [[buffer(0)]])
{
    v_bf3663fe4402c934_out out = {};
    main_(_16, in.aP, out.vP, out.vN, in.aN, out.vC, in.aC, out.vG, out.vQ, out.vUv, in.aUv, out.vM, in.aM, out.vL, in.aL, out.gl_Position);
    out.gl_Position.y *= _16.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


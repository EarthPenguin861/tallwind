#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    float uLights;
    float uMetalY;
};

struct v_ee33ef52f8b3d839_out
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

struct v_ee33ef52f8b3d839_in
{
    float3 aP [[attribute(0)]];
    float4 aN [[attribute(1)]];
    float4 aC [[attribute(2)]];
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
void main_(thread float4& iP, thread float3& aP, thread float4& iC, thread float3& vP, thread float3& vN, thread float4& aN, thread float3& vC, thread float4& aC, thread float3& vB, thread float2& vA, thread float& vG, constant U& _148, thread int& vM, thread float4& gl_Position)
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
    vP = rt(param, iP) + iP.xyz;
    float3 param_1 = aN.xyz;
    vN = rt(param_1, iP);
    float3 _108;
    if (aC.w < 0.4000000059604644775390625)
    {
        _108 = iC.xyz;
    }
    else
    {
        _108 = aC.xyz;
    }
    vC = _108;
    vB = (p * 0.300000011920928955078125) + (iC.xyz * 5.0);
    vA = float2(mix(0.449999988079071044921875, 1.0, smoothstep(0.100000001490116119384765625, 0.89999997615814208984375, p.y)), 0.5);
    float _142;
    if (aC.w > 0.89999997615814208984375)
    {
        _142 = (_148.uLights * 1.2000000476837158203125) + 0.07999999821186065673828125;
    }
    else
    {
        _142 = 0.0;
    }
    vG = _142;
    int _167;
    if (aC.w < 0.4000000059604644775390625)
    {
        _167 = 2;
    }
    else
    {
        int _176;
        if (aC.w < 0.60000002384185791015625)
        {
            _176 = 4;
        }
        else
        {
            int _184;
            if (aC.w > 0.89999997615814208984375)
            {
                _184 = 7;
            }
            else
            {
                _184 = (aC.w > 0.75) ? 3 : 9;
            }
            _176 = _184;
        }
        _167 = _176;
    }
    vM = _167;
    gl_Position = _148.uVp * float4(vP, 1.0);
}

vertex v_ee33ef52f8b3d839_out v_ee33ef52f8b3d839(v_ee33ef52f8b3d839_in in [[stage_in]], constant U& _148 [[buffer(0)]])
{
    v_ee33ef52f8b3d839_out out = {};
    main_(in.iP, in.aP, in.iC, out.vP, out.vN, in.aN, out.vC, in.aC, out.vB, out.vA, out.vG, _148, out.vM, out.gl_Position);
    out.gl_Position.y *= _148.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


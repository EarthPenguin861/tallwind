#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float2 uPx;
    float2 uS;
};

struct f_2305319966d24a08_out
{
    float4 o [[color(0)]];
};

struct f_2305319966d24a08_in
{
    float2 vUv [[user(locn0)]];
};

fragment f_2305319966d24a08_out f_2305319966d24a08(f_2305319966d24a08_in in [[stage_in]], constant U& _15 [[buffer(0)]], texture2d<float> uT [[texture(0)]], sampler uTSmplr [[sampler(0)]])
{
    f_2305319966d24a08_out out = {};
    float2 u = in.vUv * _15.uS;
    float3 c = (((uT.sample(uTSmplr, (u + (_15.uPx * float2(-1.0)))).xyz + uT.sample(uTSmplr, (u + (_15.uPx * float2(1.0, -1.0)))).xyz) + uT.sample(uTSmplr, (u + (_15.uPx * float2(-1.0, 1.0)))).xyz) + uT.sample(uTSmplr, (u + _15.uPx)).xyz) * 0.25;
    float l = fast::max(c.x, fast::max(c.y, c.z));
    out.o = float4(c * smoothstep(0.819999992847442626953125, 1.0, l), 1.0);
    return out;
}


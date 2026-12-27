#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float2 uPx;
    float2 uS;
};

struct f_7b233a125937c35b_out
{
    float4 o [[color(0)]];
};

struct f_7b233a125937c35b_in
{
    float2 vUv [[user(locn0)]];
};

fragment f_7b233a125937c35b_out f_7b233a125937c35b(f_7b233a125937c35b_in in [[stage_in]], constant U& _15 [[buffer(0)]], texture2d<float> uT [[texture(0)]], sampler uTSmplr [[sampler(0)]])
{
    f_7b233a125937c35b_out out = {};
    float2 u = in.vUv * _15.uS;
    float2 lim = _15.uS - _15.uPx;
    float g = uT.sample(uTSmplr, u).y;
    float s = 0.0;
    float w = 0.0;
    for (int i = 0; i < 4; i++)
    {
        float2 t = uT.sample(uTSmplr, fast::min(u + (_15.uPx * ((float2(float(i & 1), float(i >> 1)) * 2.0) - float2(1.5))), lim)).xy;
        float k = 1.0 / (0.0199999995529651641845703125 + abs(t.y - g));
        s += (t.x * k);
        w += k;
    }
    out.o = float4(s / w, g, 0.0, 1.0);
    return out;
}


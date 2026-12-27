#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct f_3484fde0ddb21a89_out
{
    float4 o [[color(0)]];
};

struct f_3484fde0ddb21a89_in
{
    float4 vC [[user(locn0)]];
    float2 vUv [[user(locn1)]];
};

fragment f_3484fde0ddb21a89_out f_3484fde0ddb21a89(f_3484fde0ddb21a89_in in [[stage_in]], texture2d<float> uT [[texture(0)]], sampler uTSmplr [[sampler(0)]])
{
    f_3484fde0ddb21a89_out out = {};
    float a = 1.0;
    if (in.vUv.x >= 0.0)
    {
        float d = uT.sample(uTSmplr, in.vUv).x;
        float w = fast::max(fwidth(d) * 0.699999988079071044921875, 0.0040000001899898052215576171875);
        a = smoothstep(0.5 - w, 0.5 + w, d);
    }
    out.o = float4(in.vC.xyz, in.vC.w * a);
    return out;
}


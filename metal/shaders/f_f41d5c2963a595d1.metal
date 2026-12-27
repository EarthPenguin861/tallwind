#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float2 uS;
};

struct f_f41d5c2963a595d1_out
{
    float4 o [[color(0)]];
};

struct f_f41d5c2963a595d1_in
{
    float2 vUv [[user(locn0)]];
};

fragment f_f41d5c2963a595d1_out f_f41d5c2963a595d1(f_f41d5c2963a595d1_in in [[stage_in]], constant U& _21 [[buffer(0)]], texture2d<float> uT [[texture(0)]], sampler uTSmplr [[sampler(0)]])
{
    f_f41d5c2963a595d1_out out = {};
    out.o = float4(uT.sample(uTSmplr, fast::min(in.vUv * _21.uS, _21.uS - float2(0.00039999998989515006542205810546875, 0.00069999997504055500030517578125))).xyz, 1.0);
    return out;
}


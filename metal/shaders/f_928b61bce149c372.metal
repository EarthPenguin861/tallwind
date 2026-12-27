#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float2 uPx;
    float2 uS;
};

struct f_928b61bce149c372_out
{
    float4 o [[color(0)]];
};

struct f_928b61bce149c372_in
{
    float2 vUv [[user(locn0)]];
};

fragment f_928b61bce149c372_out f_928b61bce149c372(f_928b61bce149c372_in in [[stage_in]], constant U& _15 [[buffer(0)]], texture2d<float> uT [[texture(0)]], sampler uTSmplr [[sampler(0)]])
{
    f_928b61bce149c372_out out = {};
    float2 u = in.vUv * _15.uS;
    float3 c = uT.sample(uTSmplr, u).xyz * 0.2269999980926513671875;
    c += ((uT.sample(uTSmplr, (u + (_15.uPx * 1.3849999904632568359375))).xyz + uT.sample(uTSmplr, (u - (_15.uPx * 1.3849999904632568359375))).xyz) * 0.3160000145435333251953125);
    c += ((uT.sample(uTSmplr, (u + (_15.uPx * 3.230000019073486328125))).xyz + uT.sample(uTSmplr, (u - (_15.uPx * 3.230000019073486328125))).xyz) * 0.07029999792575836181640625);
    out.o = float4(c, 1.0);
    return out;
}


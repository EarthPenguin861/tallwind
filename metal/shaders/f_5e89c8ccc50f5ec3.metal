#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct f_5e89c8ccc50f5ec3_out
{
    float4 o [[color(0)]];
};

struct f_5e89c8ccc50f5ec3_in
{
    float4 vC [[user(locn0)]];
    float2 vUv [[user(locn1)]];
};

fragment f_5e89c8ccc50f5ec3_out f_5e89c8ccc50f5ec3(f_5e89c8ccc50f5ec3_in in [[stage_in]])
{
    f_5e89c8ccc50f5ec3_out out = {};
    float r = dot(in.vUv, in.vUv);
    float a = in.vC.w * (1.0 - smoothstep(0.100000001490116119384765625, 1.0, r));
    out.o = float4(in.vC.xyz, a);
    return out;
}


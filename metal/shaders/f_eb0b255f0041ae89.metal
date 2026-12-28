#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float2 uSize;
    float2 uAside;
    float2 uTan;
    float3 uEye;
    float3 uF;
    float3 uR;
    float3 uU;
    float3 uStep;
    float4 uHim;
    float4x4 uWas;
    float uNew;
};

struct f_eb0b255f0041ae89_out
{
    float4 o [[color(0)]];
};

struct f_eb0b255f0041ae89_in
{
    float2 vUv [[user(locn0)]];
};

fragment f_eb0b255f0041ae89_out f_eb0b255f0041ae89(f_eb0b255f0041ae89_in in [[stage_in]], constant U& _18 [[buffer(0)]], texture2d<float> uT [[texture(0)]], texture2d<float> uH [[texture(1)]], texture2d<float> uD [[texture(2)]], sampler uTSmplr [[sampler(0)]], sampler uHSmplr [[sampler(1)]], sampler uDSmplr [[sampler(2)]])
{
    f_eb0b255f0041ae89_out out = {};
    float2 q = (in.vUv * _18.uSize) + _18.uAside;
    float2 c = fast::clamp(floor(q), float2(0.0), _18.uSize - float2(1.0));
    float2 e = (c + float2(0.5)) - q;
    int2 i = int2(c);
    int2 m = int2(_18.uSize) - int2(1);
    int2 x = int2(1, 0);
    int2 y = int2(0, 1);
    float3 a = uT.read(uint2(i), 0).xyz;
    float3 b = uT.read(uint2(min((i + x), m)), 0).xyz;
    float3 d = uT.read(uint2(max((i - x), int2(0))), 0).xyz;
    float3 g = uT.read(uint2(min((i + y), m)), 0).xyz;
    float3 h = uT.read(uint2(max((i - y), int2(0))), 0).xyz;
    float3 lo = fast::min(a, fast::min(fast::min(b, d), fast::min(g, h)));
    float3 hi = fast::max(a, fast::max(fast::max(b, d), fast::max(g, h)));
    float3 now = (a + ((select(d, b, bool3(e.x < 0.0)) - a) * abs(e.x))) + ((select(h, g, bool3(e.y < 0.0)) - a) * abs(e.y));
    float3 t = hi - lo;
    float busy = fast::max(t.x, fast::max(t.y, t.z));
    a = fast::clamp(a + ((((((a * 4.0) - b) - d) - g) - h) * 0.1500000059604644775390625), lo - (t * 0.100000001490116119384765625), hi + (t * 0.100000001490116119384765625));
    float z = uD.read(uint2(i), 0).x;
    if (busy > 0.070000000298023223876953125)
    {
        z = fast::min(z, fast::min(fast::min(uD.read(uint2(min((i + x), m)), 0).x, uD.read(uint2(max((i - x), int2(0))), 0).x), fast::min(uD.read(uint2(min((i + y), m)), 0).x, uD.read(uint2(max((i - y), int2(0))), 0).x)));
    }
    z = 450.0 / (3000.0 - (z * 2999.85009765625));
    float2 s = (in.vUv * 2.0) - float2(1.0);
    float3 p = _18.uEye + (((_18.uF + ((_18.uR * s.x) * _18.uTan.x)) + ((_18.uU * s.y) * _18.uTan.y)) * z);
    float k = 0.02999999932944774627685546875 + (0.17000000178813934326171875 * exp((-dot(e, e)) * 4.0));
    bool _326 = length(p - _18.uHim.xyz) < _18.uHim.w;
    bool _336;
    if (_326)
    {
        _336 = p.y > (_18.uHim.y - 0.939999997615814208984375);
    }
    else
    {
        _336 = _326;
    }
    if (_336)
    {
        p -= _18.uStep;
        k = fast::max(k, 0.4000000059604644775390625);
    }
    float4 w = _18.uWas * float4(p, 1.0);
    float2 u = ((w.xy / float2(w.w)) * 0.5) + float2(0.5);
    bool _372 = _18.uNew > 0.5;
    bool _379;
    if (!_372)
    {
        _379 = w.w < 0.100000001490116119384765625;
    }
    else
    {
        _379 = _372;
    }
    bool _387;
    if (!_379)
    {
        _387 = any(u < float2(0.0));
    }
    else
    {
        _387 = _379;
    }
    bool _395;
    if (!_387)
    {
        _395 = any(u > float2(1.0));
    }
    else
    {
        _395 = _387;
    }
    if (_395)
    {
        out.o = float4(now, 1.0);
        return out;
    }
    float3 was = uH.sample(uHSmplr, u).xyz;
    if (busy > 0.070000000298023223876953125)
    {
        float2 S = float2(int2(uH.get_width(), uH.get_height()));
        float2 j = (u * S) - float2(0.5);
        float2 k_1 = floor(j);
        float2 f = j - k_1;
        float2 r = float2(1.0) - f;
        float2 w0 = ((f * (-0.5)) * r) * r;
        float2 w3 = ((f * (-0.5)) * f) * r;
        float2 w2 = ((((f * (-1.5)) + float2(2.0)) * f) + float2(0.5)) * f;
        float2 v = (float2(1.0) - w0) - w3;
        float2 M = ((k_1 + float2(0.5)) + (w2 / v)) / S;
        float2 A = (k_1 - float2(0.5)) / S;
        float2 B = (k_1 + float2(2.5)) / S;
        float n0 = v.x * v.y;
        float n1 = w0.x * v.y;
        float n2 = w3.x * v.y;
        float n3 = v.x * w0.y;
        float n4 = v.x * w3.y;
        was = (((((uH.sample(uHSmplr, M).xyz * n0) + (uH.sample(uHSmplr, float2(A.x, M.y)).xyz * n1)) + (uH.sample(uHSmplr, float2(B.x, M.y)).xyz * n2)) + (uH.sample(uHSmplr, float2(M.x, A.y)).xyz * n3)) + (uH.sample(uHSmplr, float2(M.x, B.y)).xyz * n4)) / float3((((n0 + n1) + n2) + n3) + n4);
    }
    float3 fit = fast::clamp(was, (lo - (t * 0.119999997317790985107421875)) - float3(0.008000000379979610443115234375), (hi + (t * 0.119999997317790985107421875)) + float3(0.008000000379979610443115234375));
    was = abs(was - fit);
    float wrong = smoothstep(0.0199999995529651641845703125, 0.14000000059604644775390625, fast::max(was.x, fast::max(was.y, was.z)));
    out.o = float4(mix(mix(fit, mix(a, now, float3(step(0.38999998569488525390625, k))), float3(k)), now, float3(wrong)), 1.0);
    return out;
}


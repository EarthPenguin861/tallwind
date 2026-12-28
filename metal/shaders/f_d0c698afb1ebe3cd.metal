#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;
constexpr sampler uNearTSmplr(coord::normalized, filter::linear, address::clamp_to_edge, compare_func::less_equal);
constexpr sampler uFarTSmplr(coord::normalized, filter::linear, address::clamp_to_edge, compare_func::less_equal);

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

struct U
{
    float3 uEye;
    float3 uSun;
    float3 uSunCol;
    float3 uZen;
    float3 uHor;
    packed_float3 uAmb;
    float uFog;
    float uLights;
    float uExp;
    float uClock;
    float uKeen;
    float4x4 uFar;
    float4x4 uNear;
    float2 uPen;
    float3 uFill;
    float3 uKey;
    float3 uKeyC;
};

constant spvUnsafeArray<float4, 10> _677 = spvUnsafeArray<float4, 10>({ float4(0.1500000059604644775390625, 0.0003000000142492353916168212890625, 14.0, 0.100000001490116119384765625), float4(0.100000001490116119384765625, 0.0003000000142492353916168212890625, 26.0, 0.2199999988079071044921875), float4(0.100000001490116119384765625, 0.0, 80.0, 0.550000011920928955078125), float4(0.23999999463558197021484375, 0.00019999999494757503271102905273438, 46.0, 1.10000002384185791015625), float4(0.0, 0.0, 320.0, 2.599999904632568359375), float4(0.0350000001490116119384765625, 9.9999997473787516355514526367188e-05, 18.0, 0.12999999523162841796875), float4(0.4600000083446502685546875, 0.00039999998989515006542205810546875, 9.0, 0.054999999701976776123046875), float4(0.0, 0.0, 10.0, 0.0), float4(0.2599999904632568359375, 0.000600000028498470783233642578125, 9.0, 0.0500000007450580596923828125), float4(0.119999997317790985107421875, 0.00039999998989515006542205810546875, 26.0, 0.2199999988079071044921875) });
constant spvUnsafeArray<float4, 10> _721 = spvUnsafeArray<float4, 10>({ float4(1.0, 0.0, 0.25, 0.0), float4(0.0, 1.0, 0.300000011920928955078125, 0.0), float4(0.0, 0.0, 0.5, 0.119999997317790985107421875), float4(0.0, 0.0, 0.4000000059604644775390625, 0.800000011920928955078125), float4(0.0), float4(0.0, 0.25, 0.3499999940395355224609375, 0.0), float4(0.0, 0.0, 0.20000000298023223876953125, 1.0), float4(0.0), float4(0.75, 0.0, 0.60000002384185791015625, 0.300000011920928955078125), float4(0.3499999940395355224609375, 0.550000011920928955078125, 0.20000000298023223876953125, 0.0) });
constant spvUnsafeArray<float, 10> _1093 = spvUnsafeArray<float, 10>({ 0.014999999664723873138427734375, 0.0500000007450580596923828125, 0.17000000178813934326171875, 0.62000000476837158203125, 0.1599999964237213134765625, 0.02500000037252902984619140625, 0.02999999932944774627685546875, 0.0, 0.00999999977648258209228515625, 0.0500000007450580596923828125 });

struct f_d0c698afb1ebe3cd_out
{
    float4 o [[color(0)]];
};

struct f_d0c698afb1ebe3cd_in
{
    float3 vP [[user(locn0)]];
    float3 vN [[user(locn1)]];
    float3 vC [[user(locn2)]];
    float3 vB [[user(locn3)]];
    float2 vA [[user(locn4)]];
    float vG [[user(locn5), flat]];
    int vM [[user(locn6)]];
};

static inline __attribute__((always_inline))
float3 mottle3(thread const float3& c, thread const float3& p, thread const float& k)
{
    return c;
}

static inline __attribute__((always_inline))
float shade(thread const float3& p, thread const float3& n, constant U& _58, depth2d<float> uFarT, depth2d<float> uNearT)
{
    float3 q = ((_58.uNear * float4(p + (n * 0.04500000178813934326171875), 1.0)).xyz * 0.5) + float3(0.5);
    float2 e = abs(q.xy - float2(0.5));
    float m = fast::max(e.x, e.y);
    float f = 1.0;
    if (m > 0.4199999868869781494140625)
    {
        float3 r = ((_58.uFar * float4(p + (n * 0.699999988079071044921875), 1.0)).xyz * 0.5) + float3(0.5);
        float3 _398 = float3(r.xy, r.z - 0.000600000028498470783233642578125);
        f = uFarT.sample_compare(uFarTSmplr, _398.xy, _398.z);
    }
    if (m < 0.5)
    {
        float k = 1.0;
        float2 o = float2(0.054999999701976776123046875, 0.0320000015199184417724609375) / float2(_58.uPen.y);
        float3 _427 = float3(q.xy + o, q.z - 0.000899999984540045261383056640625);
        float3 _440 = float3(q.xy - o, q.z - 0.000899999984540045261383056640625);
        k = (uNearT.sample_compare(uNearTSmplr, _427.xy, _427.z) + uNearT.sample_compare(uNearTSmplr, _440.xy, _440.z)) * 0.5;
        f = mix(k, f, smoothstep(0.4199999868869781494140625, 0.5, m));
    }
    return f;
}

static inline __attribute__((always_inline))
float3 around(thread const float3& r, thread const float& soft, constant U& _58)
{
    float3 g = (_58.uHor * 0.1599999964237213134765625) + (float3(_58.uAmb) * 0.100000001490116119384765625);
    float3 c = mix(g, mix(_58.uHor, _58.uZen, float3(1.0 - exp((-fast::max(r.y, 0.0)) * 2.599999904632568359375))), float3(smoothstep(-soft, soft + 0.039999999105930328369140625, r.y)));
    return c;
}

static inline __attribute__((always_inline))
float3 mirror(thread const float3& r, thread const float3& p, thread const float& rough, constant U& _58)
{
    float3 param = r;
    float param_1 = 0.25;
    return around(param, param_1, _58);
}

static inline __attribute__((always_inline))
float3 fogit(thread const float3& c, thread const float3& p, constant U& _58)
{
    float3 v = p - _58.uEye;
    float d = length(v);
    v /= float3(d);
    float f = 1.0 - exp(((-d) * _58.uFog) * exp((-fast::max(p.y, 0.0)) * 0.0040000001899898052215576171875));
    float s = fast::max(dot(v, _58.uSun), 0.0);
    return mix(c, (_58.uHor * 0.920000016689300537109375) + (_58.uSunCol * (((0.119999997317790985107421875 * s) * s) * s)), float3(f));
}

static inline __attribute__((always_inline))
float4 tone(thread float3& c, constant U& _58)
{
    c *= _58.uExp;
    c = (c * ((c * 2.5099999904632568359375) + float3(0.02999999932944774627685546875))) / ((c * ((c * 2.4300000667572021484375) + float3(0.589999973773956298828125))) + float3(0.14000000059604644775390625));
    return float4(sqrt(fast::clamp(c, float3(0.0), float3(1.0))), 0.0);
}

fragment f_d0c698afb1ebe3cd_out f_d0c698afb1ebe3cd(f_d0c698afb1ebe3cd_in in [[stage_in]], constant U& _58 [[buffer(0)]], depth2d<float> uFarT [[texture(0)]], depth2d<float> uNearT [[texture(1)]])
{
    f_d0c698afb1ebe3cd_out out = {};
    float3 n = fast::normalize(in.vN);
    float3 v = fast::normalize(in.vP - _58.uEye);
    float3 c = in.vC;
    float4 s = _677[in.vM];
    float _688;
    if (in.vM == 6)
    {
        _688 = mix(1.0, in.vA.x, 0.550000011920928955078125);
    }
    else
    {
        _688 = in.vA.x;
    }
    float open = _688;
    float edge = in.vA.y;
    float4 g = float4(0.5);
    float h = 0.5;
    float big = 0.5;
    c *= (1.0 + ((s.x * ((dot(g, _721[in.vM]) / fast::max(dot(_721[in.vM], float4(1.0)), 0.00999999977648258209228515625)) - 0.5)) * 2.0));
    float _744;
    if (in.vM == 4)
    {
        _744 = 1.0;
    }
    else
    {
        _744 = mix((in.vM == 2) ? 0.89999997615814208984375 : 0.88999998569488525390625, (in.vM == 2) ? 1.0299999713897705078125 : 1.0499999523162841796875, smoothstep(0.25, 0.62000000476837158203125, big + ((g.z - 0.5) * 0.3499999940395355224609375)));
    }
    c *= _744;
    bool _770 = in.vM != 4;
    bool _775;
    if (_770)
    {
        _775 = in.vM != 7;
    }
    else
    {
        _775 = _770;
    }
    if (_775)
    {
        float _784;
        if (in.vM == 5)
        {
            _784 = 0.2199999988079071044921875;
        }
        else
        {
            float _790;
            if (in.vM == 6)
            {
                _790 = 0.3499999940395355224609375;
            }
            else
            {
                _790 = (in.vM == 2) ? 0.4199999868869781494140625 : 0.60000002384185791015625;
            }
            _784 = _790;
        }
        float3 param = c;
        float3 param_1 = in.vB * 1.89999997615814208984375;
        float param_2 = _784;
        c = mottle3(param, param_1, param_2);
    }
    if (in.vM == 5)
    {
        float t = (edge * 2.0) - 1.0;
        float3 _814;
        if (t > 0.0)
        {
            _814 = mix(c, c * float3(0.89999997615814208984375, 0.579999983310699462890625, 0.550000011920928955078125), float3(t));
        }
        else
        {
            _814 = mix(c, c * float3(0.2199999988079071044921875, 0.20000000298023223876953125, 0.20999999344348907470703125), float3(-t));
        }
        c = _814;
    }
    bool _837 = in.vM == 2;
    bool _843;
    if (!_837)
    {
        _843 = in.vM == 3;
    }
    else
    {
        _843 = _837;
    }
    bool _849;
    if (!_843)
    {
        _849 = in.vM == 1;
    }
    else
    {
        _849 = _843;
    }
    if (_849)
    {
        float worn = smoothstep(0.60000002384185791015625, 0.86000001430511474609375, edge + ((g.z - 0.5) * 0.3499999940395355224609375));
        c = mix(c, (c * 1.14999997615814208984375) + (float3(0.100000001490116119384765625, 0.100000001490116119384765625, 0.0949999988079071044921875) * ((in.vM == 1) ? 0.3499999940395355224609375 : 1.0)), float3(worn * 0.550000011920928955078125));
        c *= mix(0.550000011920928955078125, 1.0, smoothstep(0.100000001490116119384765625, 0.439999997615814208984375, edge));
    }
    float d = dot(n, _58.uSun);
    float nl = fast::max(d, 0.0);
    if (in.vM == 5)
    {
        nl = fast::max((d + 0.2800000011920928955078125) / 1.2799999713897705078125, 0.0);
    }
    if (in.vM == 6)
    {
        nl = fast::max((d + 0.20000000298023223876953125) / 1.2000000476837158203125, 0.0);
    }
    float _913;
    if (nl > 0.001000000047497451305389404296875)
    {
        float3 param_3 = in.vP;
        float3 param_4 = fast::normalize(in.vN);
        _913 = shade(param_3, param_4, _58, uFarT, uNearT);
    }
    else
    {
        _913 = 0.0;
    }
    float sh = _913;
    sh *= smoothstep(0.100000001490116119384765625, 0.550000011920928955078125, open);
    float3 amb = (mix(((_58.uHor * 0.2599999904632568359375) + (float3(_58.uAmb) * 0.2599999904632568359375)) + (_58.uSunCol * 0.0500000007450580596923828125), float3(_58.uAmb), float3((n.y * 0.5) + 0.5)) * open) * open;
    float ndv = fast::max(dot(-v, n), 0.0);
    float3 lo = c * (((_58.uSunCol * nl) * sh) + amb);
    if (in.vM == 5)
    {
        lo += ((((((c * float3(0.550000011920928955078125, 0.1599999964237213134765625, 0.0900000035762786865234375)) * _58.uSunCol) * sh) * smoothstep(0.0, 0.25, nl)) * smoothstep(0.449999988079071044921875, 0.100000001490116119384765625, nl)) * 0.3499999940395355224609375);
    }
    float3 hv = fast::normalize(_58.uSun - v);
    float sp = powr(fast::max(dot(n, hv), 0.0), s.z) * s.w;
    if (in.vM == 6)
    {
        sp = (powr(1.0 - abs(dot(fast::normalize(float3(0.0, 1.0, 0.0) + ((n * (h - 0.5)) * 0.60000002384185791015625)), hv)), 2.0) * 0.0) + sp;
    }
    float3 _1031;
    if (in.vM == 3)
    {
        _1031 = mix(float3(1.0), c * 2.2000000476837158203125, float3(0.699999988079071044921875));
    }
    else
    {
        _1031 = float3(1.0);
    }
    float3 tint = _1031;
    float3 r = reflect(v, n);
    float fr = powr(1.0 - ndv, 5.0);
    float3 _1056;
    if (_58.uPen.x < 300.0)
    {
        float3 param_5 = r;
        float param_6 = 0.25;
        _1056 = around(param_5, param_6, _58);
    }
    else
    {
        float _1066;
        if (in.vM == 4)
        {
            _1066 = 0.0199999995529651641845703125;
        }
        else
        {
            float _1072;
            if (in.vM == 3)
            {
                _1072 = 0.14000000059604644775390625;
            }
            else
            {
                _1072 = (in.vM == 2) ? 0.1599999964237213134765625 : 0.550000011920928955078125;
            }
            _1066 = _1072;
        }
        float3 param_7 = r;
        float3 param_8 = in.vP;
        float param_9 = _1066;
        _1056 = mirror(param_7, param_8, param_9, _58);
    }
    float3 env = _1056;
    float k = _1093[in.vM];
    float _1107;
    if (in.vM == 4)
    {
        _1107 = 0.89999997615814208984375;
    }
    else
    {
        bool _1112 = in.vM == 2;
        bool _1118;
        if (!_1112)
        {
            _1118 = in.vM == 3;
        }
        else
        {
            _1118 = _1112;
        }
        float _1119;
        if (_1118)
        {
            _1119 = 0.75;
        }
        else
        {
            bool _1124 = in.vM == 1;
            bool _1131;
            if (!_1124)
            {
                _1131 = in.vM == 9;
            }
            else
            {
                _1131 = _1124;
            }
            _1119 = _1131 ? 0.300000011920928955078125 : 0.119999997317790985107421875;
        }
        _1107 = _1119;
    }
    float mir = k + (((1.0 - k) * fr) * _1107);
    mir *= open;
    float3 _1143;
    if (in.vM == 3)
    {
        _1143 = lo * 0.449999988079071044921875;
    }
    else
    {
        float3 _1151;
        if (in.vM == 4)
        {
            _1151 = (lo * 0.75) + ((c * 0.100000001490116119384765625) * float3(_58.uAmb));
        }
        else
        {
            _1151 = lo;
        }
        _1143 = _1151;
    }
    float3 col = _1143;
    col = mix(col, env * tint, float3(mir)) + (((_58.uSunCol * sp) * sh) * tint);
    col += (((c * _58.uKeyC) * (fast::max(dot(n, _58.uKey), 0.0) + ((powr(fast::max(dot(n, fast::normalize(_58.uKey - v)), 0.0), s.z) * s.w) * 1.5))) * open);
    col += (((c * _58.uFill) * (0.25 + (0.75 * ndv))) * open);
    float rim = powr(1.0 - ndv, 3.0);
    col += ((((((_58.uHor * 0.3400000035762786865234375) + (float3(_58.uAmb) * 0.2199999988079071044921875)) * rim) * open) * (0.3499999940395355224609375 + (0.64999997615814208984375 * smoothstep(-0.300000011920928955078125, 0.699999988079071044921875, n.y)))) * ((c * 0.60000002384185791015625) + float3(0.100000001490116119384765625)));
    col += (((((c * float3(1.0, 0.63999998569488525390625, 0.36000001430511474609375)) * _58.uLights) * 0.4000000059604644775390625) * exp((-in.vP.y) * 0.0500000007450580596923828125)) * open);
    col += (((c * float3(0.2599999904632568359375, 0.300000011920928955078125, 0.4199999868869781494140625)) * fast::max(_58.uLights - 0.60000002384185791015625, 0.0)) * open);
    float3 param_10 = col + ((in.vC * in.vG) * 1.25);
    float3 param_11 = in.vP;
    float3 param_12 = fogit(param_10, param_11, _58);
    float4 _1303 = tone(param_12, _58);
    out.o = _1303;
    return out;
}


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

constant spvUnsafeArray<float4, 10> _879 = spvUnsafeArray<float4, 10>({ float4(0.1500000059604644775390625, 0.0003000000142492353916168212890625, 14.0, 0.100000001490116119384765625), float4(0.100000001490116119384765625, 0.0003000000142492353916168212890625, 26.0, 0.2199999988079071044921875), float4(0.100000001490116119384765625, 0.0, 80.0, 0.550000011920928955078125), float4(0.23999999463558197021484375, 0.00019999999494757503271102905273438, 46.0, 1.10000002384185791015625), float4(0.0, 0.0, 320.0, 2.599999904632568359375), float4(0.0350000001490116119384765625, 9.9999997473787516355514526367188e-05, 18.0, 0.12999999523162841796875), float4(0.4600000083446502685546875, 0.00039999998989515006542205810546875, 9.0, 0.054999999701976776123046875), float4(0.0, 0.0, 10.0, 0.0), float4(0.2599999904632568359375, 0.000600000028498470783233642578125, 9.0, 0.0500000007450580596923828125), float4(0.119999997317790985107421875, 0.00039999998989515006542205810546875, 26.0, 0.2199999988079071044921875) });
constant spvUnsafeArray<float4, 10> _981 = spvUnsafeArray<float4, 10>({ float4(1.0, 0.0, 0.25, 0.0), float4(0.0, 1.0, 0.300000011920928955078125, 0.0), float4(0.0, 0.0, 0.5, 0.119999997317790985107421875), float4(0.0, 0.0, 0.4000000059604644775390625, 0.800000011920928955078125), float4(0.0), float4(0.0, 0.25, 0.3499999940395355224609375, 0.0), float4(0.0, 0.0, 0.20000000298023223876953125, 1.0), float4(0.0), float4(0.75, 0.0, 0.60000002384185791015625, 0.300000011920928955078125), float4(0.3499999940395355224609375, 0.550000011920928955078125, 0.20000000298023223876953125, 0.0) });
constant spvUnsafeArray<float, 10> _1508 = spvUnsafeArray<float, 10>({ 0.014999999664723873138427734375, 0.0500000007450580596923828125, 0.17000000178813934326171875, 0.62000000476837158203125, 0.1599999964237213134765625, 0.02500000037252902984619140625, 0.02999999932944774627685546875, 0.0, 0.00999999977648258209228515625, 0.0500000007450580596923828125 });

struct f_35b3c8210cf48e0f_out
{
    float4 o [[color(0)]];
};

struct f_35b3c8210cf48e0f_in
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
float3 mottle(thread const float3& c, thread const float2& big, thread const float& g, thread const float& k)
{
    return (c * fast::max(1.0 + (k * ((big.x * 0.62000000476837158203125) + (g * 0.4600000083446502685546875))), 0.20000000298023223876953125)) * (float3(1.0) + (float3(0.1599999964237213134765625, 0.00999999977648258209228515625, -0.17000000178813934326171875) * (k * big.y)));
}

static inline __attribute__((always_inline))
float3 mottle3(thread const float3& c, thread const float3& p, thread const float& k, texture3d<float> uGrain, sampler uGrainSmplr)
{
    float3 q = float3(dot(p, float3(0.800000011920928955078125, 0.36000001430511474609375, 0.4799999892711639404296875)), dot(p, float3(-0.60000002384185791015625, 0.4799999892711639404296875, 0.63999998569488525390625)), dot(p, float3(0.0, -0.800000011920928955078125, 0.60000002384185791015625)));
    float4 a = uGrain.sample(uGrainSmplr, (q * 0.1870000064373016357421875));
    float g = uGrain.sample(uGrainSmplr, (q.yzx * 2.900000095367431640625)).z - 0.5;
    float3 param = c;
    float2 param_1 = float2(a.z, (a.w * 0.5) + 0.25) - float2(0.5);
    float param_2 = g;
    float param_3 = k;
    return mottle(param, param_1, param_2, param_3);
}

static inline __attribute__((always_inline))
float shade(thread const float3& p, thread const float3& n, constant U& _58, depth2d<float> uFarT, texture2d<float> uNearD, sampler uNearDSmplr, depth2d<float> uNearT)
{
    float3 q = ((_58.uNear * float4(p + (n * 0.04500000178813934326171875), 1.0)).xyz * 0.5) + float3(0.5);
    float2 e = abs(q.xy - float2(0.5));
    float m = fast::max(e.x, e.y);
    float f = 1.0;
    if (m > 0.4199999868869781494140625)
    {
        float3 r = ((_58.uFar * float4(p + (n * 0.699999988079071044921875), 1.0)).xyz * 0.5) + float3(0.5);
        float3 _393 = float3(r.xy, r.z - 0.000600000028498470783233642578125);
        f = uFarT.sample_compare(uFarTSmplr, _393.xy, _393.z);
    }
    if (m < 0.5)
    {
        float k = 1.0;
        float2 o = float2(0.054999999701976776123046875, 0.0320000015199184417724609375) / float2(_58.uPen.y);
        if (m < 0.36000001430511474609375)
        {
            float s = 0.0;
            float c = 0.0;
            float2 g = float2(0.20999999344348907470703125, 0.12999999523162841796875) / float2(_58.uPen.y);
            float2 _444;
            for (int i = 0; i < 4; i++)
            {
                if (i < 2)
                {
                    _444 = g;
                }
                else
                {
                    _444 = float2(-g.y, g.x);
                }
                float z = uNearD.sample(uNearDSmplr, (q.xy + (_444 * ((float(i & 1) * 2.0) - 1.0)))).x;
                if (z < (q.z - 0.00120000005699694156646728515625))
                {
                    s += z;
                    c += 1.0;
                }
            }
            if (c < 0.5)
            {
                k = 1.0;
            }
            else
            {
                bool _488 = c > 3.5;
                bool _506;
                if (_488)
                {
                    float3 _501 = float3(q.xy, q.z - 0.001599999959580600261688232421875);
                    _506 = uNearT.sample_compare(uNearTSmplr, _501.xy, _501.z) < 0.00999999977648258209228515625;
                }
                else
                {
                    _506 = _488;
                }
                if (_506)
                {
                    k = 0.0;
                }
                else
                {
                    float w = fast::clamp(((q.z - (s / c)) * _58.uPen.x) * 0.034000001847743988037109375, 0.02999999932944774627685546875, 0.3400000035762786865234375) / _58.uPen.y;
                    float b = 0.000899999984540045261383056640625 + ((w * _58.uPen.y) * 0.0010999999940395355224609375);
                    float3 _545 = float3(q.xy, q.z - b);
                    k = uNearT.sample_compare(uNearTSmplr, _545.xy, _545.z) * 0.1599999964237213134765625;
                    float2 e1 = float2(0.829999983310699462890625, 0.550000011920928955078125) * w;
                    float2 e2 = float2(-0.3400000035762786865234375, 0.519999980926513671875) * w;
                    float3 _574 = float3(q.xy + e1, q.z - b);
                    float3 _588 = float3(q.xy - e1, q.z - b);
                    float3 _603 = float3(q.xy + e2, q.z - b);
                    float3 _618 = float3(q.xy - e2, q.z - b);
                    k = (k * 1.25) + (0.20000000298023223876953125 * (((uNearT.sample_compare(uNearTSmplr, _574.xy, _574.z) + uNearT.sample_compare(uNearTSmplr, _588.xy, _588.z)) + uNearT.sample_compare(uNearTSmplr, _603.xy, _603.z)) + uNearT.sample_compare(uNearTSmplr, _618.xy, _618.z)));
                }
            }
        }
        else
        {
            float3 _635 = float3(q.xy + o, q.z - 0.000899999984540045261383056640625);
            float3 _648 = float3(q.xy - o, q.z - 0.000899999984540045261383056640625);
            k = (uNearT.sample_compare(uNearTSmplr, _635.xy, _635.z) + uNearT.sample_compare(uNearTSmplr, _648.xy, _648.z)) * 0.5;
        }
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
float h1(thread const float& n)
{
    return fract(sin(n * 12.98980045318603515625) * 43758.546875);
}

static inline __attribute__((always_inline))
float3 mirror(thread const float3& r, thread const float3& p, thread const float& rough, constant U& _58)
{
    float a = ((precise::atan2(r.x, r.z) * 3.2000000476837158203125) + floor(p.x * 0.0240000002086162567138671875)) + (floor(p.z * 0.0240000002086162567138671875) * 0.699999988079071044921875);
    float id = floor(a);
    float f = fract(a);
    float param = id;
    float h = 0.119999997317790985107421875 + (0.5 * h1(param));
    float param_1 = id + 1.0;
    float h2 = 0.119999997317790985107421875 + (0.5 * h1(param_1));
    h = mix(h, h2, smoothstep((1.0 - (rough * 0.800000011920928955078125)) - 0.0199999995529651641845703125, 1.0, f));
    float e = 0.01200000010430812835693359375 + (rough * 0.4199999868869781494140625);
    float3 sky = mix(_58.uHor, _58.uZen, float3(1.0 - exp((-fast::max(r.y, 0.0)) * 2.599999904632568359375))) + (_58.uSunCol * (powr(fast::max(dot(r, _58.uSun), 0.0), mix(60.0, 6.0, rough)) * mix(0.550000011920928955078125, 0.14000000059604644775390625, rough)));
    float param_2 = id + 7.0;
    float3 wall = mix((_58.uHor * 0.20000000298023223876953125) + (float3(_58.uAmb) * 0.1599999964237213134765625), (_58.uHor * 0.3400000035762786865234375) + (float3(_58.uAmb) * 0.100000001490116119384765625), float3(h1(param_2)));
    float win = step(0.3499999940395355224609375, fract(a * 6.0)) * step(0.4199999868869781494140625, fract(r.y * 22.0));
    wall *= mix(1.0 + (0.75 * (win - 0.4000000059604644775390625)), 1.0, smoothstep(0.0199999995529651641845703125, 0.25, rough));
    float param_3 = floor(a * 6.0) + (floor(r.y * 22.0) * 31.0);
    wall += (((((float3(1.0, 0.699999988079071044921875, 0.36000001430511474609375) * win) * step(0.550000011920928955078125, h1(param_3))) * _58.uLights) * 0.3499999940395355224609375) * (1.0 - rough));
    float3 c = mix(wall, sky, float3(smoothstep(h - e, h + e, r.y)));
    return mix((_58.uHor * 0.10999999940395355224609375) + (float3(_58.uAmb) * 0.0900000035762786865234375), c, float3(smoothstep((-0.02999999932944774627685546875) - e, 0.0199999995529651641845703125 + (e * 0.5), r.y)));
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

fragment f_35b3c8210cf48e0f_out f_35b3c8210cf48e0f(f_35b3c8210cf48e0f_in in [[stage_in]], constant U& _58 [[buffer(0)]], depth2d<float> uFarT [[texture(0)]], depth2d<float> uNearT [[texture(1)]], texture2d<float> uNearD [[texture(2)]], texture3d<float> uGrain [[texture(6)]], sampler uNearDSmplr [[sampler(2)]], sampler uGrainSmplr [[sampler(6)]])
{
    f_35b3c8210cf48e0f_out out = {};
    float3 n = fast::normalize(in.vN);
    float3 v = fast::normalize(in.vP - _58.uEye);
    float3 c = in.vC;
    float4 s = _879[in.vM];
    float _890;
    if (in.vM == 6)
    {
        _890 = mix(1.0, in.vA.x, 0.550000011920928955078125);
    }
    else
    {
        _890 = in.vA.x;
    }
    float open = _890;
    float edge = in.vA.y;
    float _911;
    if (in.vM == 0)
    {
        _911 = 74.0;
    }
    else
    {
        float _918;
        if (in.vM == 8)
        {
            _918 = 62.0;
        }
        else
        {
            float _925;
            if (in.vM == 5)
            {
                _925 = 46.0;
            }
            else
            {
                _925 = (in.vM == 1) ? 26.0 : 15.0;
            }
            _918 = _925;
        }
        _911 = _918;
    }
    float3 gu = in.vB * _911;
    if (in.vM == 6)
    {
        gu = float3(in.vB.x * 58.0, in.vB.y * 9.0, in.vB.z * 34.0);
    }
    float far = smoothstep(0.550000011920928955078125, 0.0599999986588954925537109375, fast::max(length(dfdx(gu)), length(dfdy(gu))) * 12.0);
    float4 g = uGrain.sample(uGrainSmplr, gu);
    float h = dot(g, _981[in.vM]) / fast::max(dot(_981[in.vM], float4(1.0)), 0.00999999977648258209228515625);
    float big = uGrain.sample(uGrainSmplr, ((in.vB * 1.7000000476837158203125) + float3(0.300000011920928955078125))).z;
    bool _1005 = in.vM == 0;
    bool _1011;
    if (!_1005)
    {
        _1011 = in.vM == 8;
    }
    else
    {
        _1011 = _1005;
    }
    bool _1017;
    if (!_1011)
    {
        _1017 = in.vM == 1;
    }
    else
    {
        _1017 = _1011;
    }
    if (_1017)
    {
        float w = uGrain.sample(uGrainSmplr, ((in.vB * float3(7.0, 3.599999904632568359375, 7.0)) + float3(0.17000000178813934326171875))).z + (0.5 * uGrain.sample(uGrainSmplr, (in.vB * float3(15.0, 9.0, 15.0))).z);
        h += (w * ((in.vM == 1) ? 0.699999988079071044921875 : 3.2000000476837158203125));
    }
    if (s.y > 0.0)
    {
        float3 dx = dfdx(in.vP);
        float3 dy = dfdy(in.vP);
        float hx = dfdx(h);
        float hy = dfdy(h);
        float3 r1 = cross(dy, n);
        float3 r2 = cross(n, dx);
        float det = dot(dx, r1);
        bool _1082 = in.vM == 0;
        bool _1088;
        if (!_1082)
        {
            _1088 = in.vM == 8;
        }
        else
        {
            _1088 = _1082;
        }
        float _1089;
        if (_1088)
        {
            _1089 = 3.2000000476837158203125;
        }
        else
        {
            _1089 = (in.vM == 5) ? 1.60000002384185791015625 : 4.0;
        }
        n = fast::normalize(((n * abs(det)) - (((r1 * hx) + (r2 * hy)) * (((s.y * _1089) * (0.1500000059604644775390625 + (0.85000002384185791015625 * far))) * sign(det)))) + (n * 9.999999717180685365747194737196e-10));
    }
    c *= (1.0 + ((s.x * ((dot(g, _981[in.vM]) / fast::max(dot(_981[in.vM], float4(1.0)), 0.00999999977648258209228515625)) - 0.5)) * 2.0));
    float _1145;
    if (in.vM == 4)
    {
        _1145 = 1.0;
    }
    else
    {
        _1145 = mix((in.vM == 2) ? 0.89999997615814208984375 : 0.88999998569488525390625, (in.vM == 2) ? 1.0299999713897705078125 : 1.0499999523162841796875, smoothstep(0.25, 0.62000000476837158203125, big + ((g.z - 0.5) * 0.3499999940395355224609375)));
    }
    c *= _1145;
    bool _1171 = in.vM != 4;
    bool _1176;
    if (_1171)
    {
        _1176 = in.vM != 7;
    }
    else
    {
        _1176 = _1171;
    }
    if (_1176)
    {
        float _1184;
        if (in.vM == 5)
        {
            _1184 = 0.2199999988079071044921875;
        }
        else
        {
            float _1190;
            if (in.vM == 6)
            {
                _1190 = 0.3499999940395355224609375;
            }
            else
            {
                _1190 = (in.vM == 2) ? 0.4199999868869781494140625 : 0.60000002384185791015625;
            }
            _1184 = _1190;
        }
        float3 param = c;
        float3 param_1 = in.vB * 1.89999997615814208984375;
        float param_2 = _1184;
        c = mottle3(param, param_1, param_2, uGrain, uGrainSmplr);
    }
    if (in.vM == 5)
    {
        c *= mix(float3(1.0499999523162841796875, 0.949999988079071044921875, 0.920000016689300537109375), float3(0.9700000286102294921875, 1.0099999904632568359375, 1.0099999904632568359375), float3(smoothstep(0.300000011920928955078125, 0.64999997615814208984375, uGrain.sample(uGrainSmplr, (in.vB * 4.30000019073486328125)).z)));
        float t = (edge * 2.0) - 1.0;
        float3 _1231;
        if (t > 0.0)
        {
            _1231 = mix(c, c * float3(0.89999997615814208984375, 0.579999983310699462890625, 0.550000011920928955078125), float3(t));
        }
        else
        {
            _1231 = mix(c, c * float3(0.2199999988079071044921875, 0.20000000298023223876953125, 0.20999999344348907470703125), float3(-t));
        }
        c = _1231;
    }
    bool _1253 = in.vM == 2;
    bool _1259;
    if (!_1253)
    {
        _1259 = in.vM == 3;
    }
    else
    {
        _1259 = _1253;
    }
    bool _1265;
    if (!_1259)
    {
        _1265 = in.vM == 1;
    }
    else
    {
        _1265 = _1259;
    }
    if (_1265)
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
    float _1329;
    if (nl > 0.001000000047497451305389404296875)
    {
        float3 param_3 = in.vP;
        float3 param_4 = fast::normalize(in.vN);
        _1329 = shade(param_3, param_4, _58, uFarT, uNearD, uNearDSmplr, uNearT);
    }
    else
    {
        _1329 = 0.0;
    }
    float sh = _1329;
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
    float3 _1447;
    if (in.vM == 3)
    {
        _1447 = mix(float3(1.0), c * 2.2000000476837158203125, float3(0.699999988079071044921875));
    }
    else
    {
        _1447 = float3(1.0);
    }
    float3 tint = _1447;
    float3 r = reflect(v, n);
    float fr = powr(1.0 - ndv, 5.0);
    float3 _1472;
    if (_58.uPen.x < 300.0)
    {
        float3 param_5 = r;
        float param_6 = 0.25;
        _1472 = around(param_5, param_6, _58);
    }
    else
    {
        float _1482;
        if (in.vM == 4)
        {
            _1482 = 0.0199999995529651641845703125;
        }
        else
        {
            float _1488;
            if (in.vM == 3)
            {
                _1488 = 0.14000000059604644775390625;
            }
            else
            {
                _1488 = (in.vM == 2) ? 0.1599999964237213134765625 : 0.550000011920928955078125;
            }
            _1482 = _1488;
        }
        float3 param_7 = r;
        float3 param_8 = in.vP;
        float param_9 = _1482;
        _1472 = mirror(param_7, param_8, param_9, _58);
    }
    float3 env = _1472;
    float k = _1508[in.vM];
    float _1522;
    if (in.vM == 4)
    {
        _1522 = 0.89999997615814208984375;
    }
    else
    {
        bool _1527 = in.vM == 2;
        bool _1533;
        if (!_1527)
        {
            _1533 = in.vM == 3;
        }
        else
        {
            _1533 = _1527;
        }
        float _1534;
        if (_1533)
        {
            _1534 = 0.75;
        }
        else
        {
            bool _1539 = in.vM == 1;
            bool _1546;
            if (!_1539)
            {
                _1546 = in.vM == 9;
            }
            else
            {
                _1546 = _1539;
            }
            _1534 = _1546 ? 0.300000011920928955078125 : 0.119999997317790985107421875;
        }
        _1522 = _1534;
    }
    float mir = k + (((1.0 - k) * fr) * _1522);
    mir *= open;
    float3 _1558;
    if (in.vM == 3)
    {
        _1558 = lo * 0.449999988079071044921875;
    }
    else
    {
        float3 _1566;
        if (in.vM == 4)
        {
            _1566 = (lo * 0.75) + ((c * 0.100000001490116119384765625) * float3(_58.uAmb));
        }
        else
        {
            _1566 = lo;
        }
        _1558 = _1566;
    }
    float3 col = _1558;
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
    float4 _1716 = tone(param_12, _58);
    out.o = _1716;
    return out;
}


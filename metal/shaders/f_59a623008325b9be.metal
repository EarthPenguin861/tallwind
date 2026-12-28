#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;
constexpr sampler uNearTSmplr(coord::normalized, filter::linear, address::clamp_to_edge, compare_func::less_equal);
constexpr sampler uFarTSmplr(coord::normalized, filter::linear, address::clamp_to_edge, compare_func::less_equal);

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
    float3 uLamp[3];
    float3 uLampC[3];
    float3 uTint;
    float4 uFeet[4];
    float uSunny;
    float uGlow;
};

struct f_59a623008325b9be_out
{
    float4 o [[color(0)]];
};

struct f_59a623008325b9be_in
{
    float3 vP [[user(locn0)]];
    float3 vN [[user(locn1)]];
    float3 vC [[user(locn2)]];
    float3 vL [[user(locn3)]];
    float3 vQ [[user(locn4)]];
    float2 vUv [[user(locn5)]];
    float vG [[user(locn6)]];
    int2 vM [[user(locn7)]];
};

static inline __attribute__((always_inline))
float4 tone(thread float3& c, constant U& _59)
{
    c *= _59.uExp;
    c = (c * ((c * 2.5099999904632568359375) + float3(0.02999999932944774627685546875))) / ((c * ((c * 2.4300000667572021484375) + float3(0.589999973773956298828125))) + float3(0.14000000059604644775390625));
    return float4(sqrt(fast::clamp(c, float3(0.0), float3(1.0))), 0.0);
}

static inline __attribute__((always_inline))
float3 skyc(thread const float3& d, constant U& _59)
{
    float h = fast::max(d.y, 0.0);
    float3 c = mix(_59.uHor, _59.uZen, float3(1.0 - exp((-h) * 3.400000095367431640625)));
    float s = fast::max(dot(d, _59.uSun), 0.0);
    return c + (_59.uSunCol * ((powr(s, 5.0) * 0.070000000298023223876953125) + (powr(s, 48.0) * 0.1599999964237213134765625)));
}

static inline __attribute__((always_inline))
float h21(thread float2& p)
{
    p = fract(p * float2(0.103100001811981201171875, 0.112999998033046722412109375));
    p += float2(dot(p, p.yx + float2(33.3300018310546875)));
    return fract((p.x + p.y) * p.x);
}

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
float shade(thread const float3& p, thread const float3& n, constant U& _59, depth2d<float> uFarT, texture2d<float> uNearD, sampler uNearDSmplr, depth2d<float> uNearT)
{
    float3 q = ((_59.uNear * float4(p + (n * 0.04500000178813934326171875), 1.0)).xyz * 0.5) + float3(0.5);
    float2 e = abs(q.xy - float2(0.5));
    float m = fast::max(e.x, e.y);
    float f = 1.0;
    if (m > 0.4199999868869781494140625)
    {
        float3 r = ((_59.uFar * float4(p + (n * 0.699999988079071044921875), 1.0)).xyz * 0.5) + float3(0.5);
        float3 _175 = float3(r.xy, r.z - 0.000600000028498470783233642578125);
        f = uFarT.sample_compare(uFarTSmplr, _175.xy, _175.z);
    }
    if (m < 0.5)
    {
        float k = 1.0;
        float2 o = float2(0.054999999701976776123046875, 0.0320000015199184417724609375) / float2(_59.uPen.y);
        if (m < 0.36000001430511474609375)
        {
            float s = 0.0;
            float c = 0.0;
            float2 g = float2(0.20999999344348907470703125, 0.12999999523162841796875) / float2(_59.uPen.y);
            float2 _228;
            for (int i = 0; i < 4; i++)
            {
                if (i < 2)
                {
                    _228 = g;
                }
                else
                {
                    _228 = float2(-g.y, g.x);
                }
                float z = uNearD.sample(uNearDSmplr, (q.xy + (_228 * ((float(i & 1) * 2.0) - 1.0)))).x;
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
                bool _272 = c > 3.5;
                bool _290;
                if (_272)
                {
                    float3 _285 = float3(q.xy, q.z - 0.001599999959580600261688232421875);
                    _290 = uNearT.sample_compare(uNearTSmplr, _285.xy, _285.z) < 0.00999999977648258209228515625;
                }
                else
                {
                    _290 = _272;
                }
                if (_290)
                {
                    k = 0.0;
                }
                else
                {
                    float w = fast::clamp(((q.z - (s / c)) * _59.uPen.x) * 0.034000001847743988037109375, 0.02999999932944774627685546875, 0.3400000035762786865234375) / _59.uPen.y;
                    float b = 0.000899999984540045261383056640625 + ((w * _59.uPen.y) * 0.0010999999940395355224609375);
                    float3 _330 = float3(q.xy, q.z - b);
                    k = uNearT.sample_compare(uNearTSmplr, _330.xy, _330.z) * 0.1599999964237213134765625;
                    float2 e1 = float2(0.829999983310699462890625, 0.550000011920928955078125) * w;
                    float2 e2 = float2(-0.3400000035762786865234375, 0.519999980926513671875) * w;
                    float3 _361 = float3(q.xy + e1, q.z - b);
                    float3 _375 = float3(q.xy - e1, q.z - b);
                    float3 _390 = float3(q.xy + e2, q.z - b);
                    float3 _405 = float3(q.xy - e2, q.z - b);
                    k = (k * 1.25) + (0.20000000298023223876953125 * (((uNearT.sample_compare(uNearTSmplr, _361.xy, _361.z) + uNearT.sample_compare(uNearTSmplr, _375.xy, _375.z)) + uNearT.sample_compare(uNearTSmplr, _390.xy, _390.z)) + uNearT.sample_compare(uNearTSmplr, _405.xy, _405.z)));
                }
            }
        }
        else
        {
            float3 _422 = float3(q.xy + o, q.z - 0.000899999984540045261383056640625);
            float3 _435 = float3(q.xy - o, q.z - 0.000899999984540045261383056640625);
            k = (uNearT.sample_compare(uNearTSmplr, _422.xy, _422.z) + uNearT.sample_compare(uNearTSmplr, _435.xy, _435.z)) * 0.5;
        }
        f = mix(k, f, smoothstep(0.4199999868869781494140625, 0.5, m));
    }
    return f;
}

fragment f_59a623008325b9be_out f_59a623008325b9be(f_59a623008325b9be_in in [[stage_in]], constant U& _59 [[buffer(0)]], depth2d<float> uFarT [[texture(0)]], depth2d<float> uNearT [[texture(1)]], texture2d<float> uNearD [[texture(2)]], texture2d<float> uNoise [[texture(3)]], texture2d_array<float> uSurf [[texture(4)]], texture3d<float> uGrain [[texture(6)]], sampler uNearDSmplr [[sampler(2)]], sampler uNoiseSmplr [[sampler(3)]], sampler uSurfSmplr [[sampler(4)]], sampler uGrainSmplr [[sampler(6)]])
{
    f_59a623008325b9be_out out = {};
    float3 n = fast::normalize(in.vN);
    float3 v = fast::normalize(in.vP - _59.uEye);
    float3 c = in.vC;
    float3 em = float3(0.0);
    float gl = in.vG;
    int m = in.vM.x;
    float seed = float(in.vM.y);
    if (m == 7)
    {
        if (in.vG < 0.25)
        {
            float f = abs(dot(v, n));
            float2 q = float2(precise::atan2(n.x, n.z) * 0.550000011920928955078125, in.vQ.y * 0.300000011920928955078125);
            float s = uNoise.sample(uNoiseSmplr, (q - float2(0.0, _59.uClock * 0.01200000010430812835693359375))).x;
            float t = uNoise.sample(uNoiseSmplr, ((q * 3.2999999523162841796875) + float2(_59.uClock * 0.006000000052154064178466796875, 0.0))).y;
            float3 param = ((((c * in.vG) * (0.5 + ((5.5 * s) * s))) * (0.1599999964237213134765625 + ((1.0499999523162841796875 * f) * f))) * (0.550000011920928955078125 + (0.800000011920928955078125 * t))) + (in.vL * 0.0500000007450580596923828125);
            float4 _707 = tone(param, _59);
            out.o = _707;
            return out;
        }
        float3 param_1 = ((c * in.vG) * 5.0) + (c * 0.119999997317790985107421875);
        float4 _718 = tone(param_1, _59);
        out.o = _718;
        return out;
    }
    if (m == 8)
    {
        float3 param_2 = v;
        float3 s_1 = skyc(param_2, _59);
        float e = v.y / fast::max(length(v.xz), 0.0500000007450580596923828125);
        float az = precise::atan2(v.x, v.z) + (seed * 0.0500000007450580596923828125);
        float _756;
        float _793;
        float _806;
        float _876;
        float _898;
        float _913;
        for (int i = 0; i < 3; i++)
        {
            if (i == 0)
            {
                _756 = 19.0;
            }
            else
            {
                _756 = (i == 1) ? 11.0 : 6.0;
            }
            float w = _756;
            float a = (az * w) + (float(i) * 3.7000000476837158203125);
            float k = floor(a);
            float2 param_3 = float2(k, seed + (float(i) * 9.0));
            float _789 = h21(param_3);
            float r = _789;
            if (i == 0)
            {
                _793 = (-0.0199999995529651641845703125) + ((0.23999999463558197021484375 * r) * r);
            }
            else
            {
                if (i == 1)
                {
                    _806 = (-0.100000001490116119384765625) + (0.2599999904632568359375 * r);
                }
                else
                {
                    _806 = (-0.3400000035762786865234375) + (0.36000001430511474609375 * r);
                }
                _793 = _806;
            }
            float h = _793;
            float x = fract(a);
            float2 param_4 = float2(k, 31.0 + float(i));
            float _833 = h21(param_4);
            float ed = 0.100000001490116119384765625 + (0.2199999988079071044921875 * _833);
            float in_ = (smoothstep((ed * 0.5) - 0.00999999977648258209228515625, (ed * 0.5) + 0.00999999977648258209228515625, x) * smoothstep(1.00499999523162841796875 - (ed * 0.5), 0.98500001430511474609375 - (ed * 0.5), x)) * smoothstep(h + 0.0030000000260770320892333984375, h - 0.0030000000260770320892333984375, e);
            if (i == 0)
            {
                _876 = 0.800000011920928955078125;
            }
            else
            {
                _876 = (i == 1) ? 0.4600000083446502685546875 : 0.1599999964237213134765625;
            }
            float2 param_5 = float2(k, 5.0);
            float _890 = h21(param_5);
            float3 b = mix((float3(_59.uAmb) * 0.300000011920928955078125) + float3(0.01200000010430812835693359375), _59.uHor * 0.62000000476837158203125, float3(_876)) * (0.819999992847442626953125 + (0.36000001430511474609375 * _890));
            if (i == 2)
            {
                _898 = 13.0;
            }
            else
            {
                _898 = (i == 1) ? 9.0 : 6.0;
            }
            if (i == 2)
            {
                _913 = 46.0;
            }
            else
            {
                _913 = (i == 1) ? 80.0 : 130.0;
            }
            float2 g = float2(x * _898, (h - e) * _913);
            float2 param_6 = floor(g) + float2(k);
            float _933 = h21(param_6);
            float id = _933;
            float pane = (step(0.2800000011920928955078125, fract(g.x)) * step(0.3400000035762786865234375, fract(g.y))) * step(0.60000002384185791015625, g.y);
            b = mix(b, (b * 0.62000000476837158203125) + ((_59.uHor * 0.100000001490116119384765625) * id), float3(pane * ((i == 0) ? 0.3499999940395355224609375 : 0.800000011920928955078125)));
            b += ((((float3(1.0, 0.699999988079071044921875, 0.36000001430511474609375) * pane) * step(0.62000000476837158203125, id)) * _59.uLights) * ((i == 0) ? 0.3499999940395355224609375 : 0.800000011920928955078125));
            s_1 = mix(s_1, b, float3(in_));
        }
        float str = uNoise.sample(uNoiseSmplr, (in.vUv * 0.60000002384185791015625)).x;
        s_1 = (s_1 * (0.930000007152557373046875 + (0.119999997317790985107421875 * str))) + (in.vL * 0.0199999995529651641845703125);
        float3 param_7 = s_1 * 0.920000016689300537109375;
        float4 _1010 = tone(param_7, _59);
        out.o = _1010;
        return out;
    }
    if (m == 10)
    {
        float2 q_1 = in.vUv;
        float r_1 = floor(q_1.y * 15.0);
        float2 param_8 = float2(r_1, seed + floor(_59.uClock * 0.4000000059604644775390625));
        float _1036 = h21(param_8);
        float l = _1036;
        float2 param_9 = float2(floor(q_1.x * 34.0), r_1 + seed);
        float _1066 = h21(param_9);
        float t_1 = (((step(0.180000007152557373046875, fract(q_1.y * 15.0)) * step(0.100000001490116119384765625, q_1.x)) * step(q_1.x, 0.1599999964237213134765625 + (l * 0.7200000286102294921875))) * step(0.2199999988079071044921875, _1066)) * step(q_1.y, 0.920000016689300537109375);
        float gx = (step(0.86000001430511474609375, l) * step(abs(fract(q_1.y * 15.0) - 0.5), 0.319999992847442626953125)) * step(q_1.x, 0.100000001490116119384765625 + (l * 0.5));
        em = (((c * ((0.100000001490116119384765625 + (0.949999988079071044921875 * t_1)) + (0.5 * gx))) * in.vG) * 2.400000095367431640625) * (0.939999997615814208984375 + (0.0599999986588954925537109375 * sin(q_1.y * 300.0)));
        float3 param_10 = em + float3(0.00999999977648258209228515625);
        float4 _1120 = tone(param_10, _59);
        out.o = _1120;
        return out;
    }
    if (m == 0)
    {
        float3 _1136 = float3(in.vUv * 0.5, 1.0);
        float a_1 = uSurf.sample(uSurfSmplr, _1136.xy, uint(rint(_1136.z))).x;
        float b_1 = uNoise.sample(uNoiseSmplr, ((in.vUv * 0.10999999940395355224609375) + float2(seed * 0.02999999932944774627685546875))).x;
        float w_1 = uNoise.sample(uNoiseSmplr, (in.vUv * float2(0.5, 0.070000000298023223876953125))).y;
        c *= (((0.86000001430511474609375 + (0.2199999988079071044921875 * a_1)) * (0.839999973773956298828125 + (0.2800000011920928955078125 * b_1))) * (1.0 - (0.100000001490116119384765625 * smoothstep(0.550000011920928955078125, 0.85000002384185791015625, w_1))));
    }
    else
    {
        if (m == 1)
        {
            float b_2 = floor(in.vUv.x / 0.14499999582767486572265625);
            float2 param_11 = float2(b_2, 3.0);
            float _1189 = h21(param_11);
            float off = _1189 * 3.0;
            float e_1 = floor((in.vUv.y + off) / 1.5);
            float2 param_12 = float2(b_2, e_1);
            float _1204 = h21(param_12);
            float t_2 = _1204;
            float2 f_1 = float2(fract(in.vUv.x / 0.14499999582767486572265625), fract((in.vUv.y + off) / 1.5));
            float g_1 = uNoise.sample(uNoiseSmplr, float2((in.vUv.x * 1.89999997615814208984375) + (t_2 * 5.0), (in.vUv.y * 0.1599999964237213134765625) + t_2)).x;
            float g2 = uNoise.sample(uNoiseSmplr, float2((in.vUv.x * 7.0) + t_2, in.vUv.y * 0.3499999940395355224609375)).y;
            c *= ((0.7200000286102294921875 + (0.4600000083446502685546875 * t_2)) * ((0.60000002384185791015625 + (0.4600000083446502685546875 * g_1)) + (0.36000001430511474609375 * g2)));
            float wx = fwidth(in.vUv.x / 0.14499999582767486572265625);
            float wy = fwidth(in.vUv.y / 1.5);
            float gap = 1.0 - ((1.0 - (smoothstep(0.0, fast::max(0.0350000001490116119384765625, wx * 1.39999997615814208984375), fast::min(f_1.x, 1.0 - f_1.x)) * smoothstep(0.0, fast::max(0.0035000001080334186553955078125, wy * 1.39999997615814208984375), fast::min(f_1.y, 1.0 - f_1.y)))) * fast::min(1.0, 0.0599999986588954925537109375 / fast::max(wx, 0.001000000047497451305389404296875)));
            c *= mix(0.300000011920928955078125, 1.0, gap);
            gl *= ((0.550000011920928955078125 + (0.699999988079071044921875 * g_1)) * gap);
        }
        else
        {
            if (m == 13)
            {
                float a_2 = uNoise.sample(uNoiseSmplr, ((float2((in.vQ.x * 0.89999997615814208984375) + (in.vQ.z * 0.89999997615814208984375), in.vQ.y * 0.10999999940395355224609375) * 2.2000000476837158203125) + float2(seed * 0.0130000002682209014892578125))).x;
                float b_3 = uNoise.sample(uNoiseSmplr, (float2((in.vQ.x + in.vQ.z) * 6.0, (in.vQ.y * 0.5) + ((in.vQ.x - in.vQ.z) * 0.2199999988079071044921875)) + float2(seed * 0.0199999995529651641845703125))).y;
                c *= ((0.60000002384185791015625 + (0.37999999523162841796875 * a_2)) + (0.4199999868869781494140625 * b_3));
            }
            else
            {
                if (m == 2)
                {
                    bool fl = abs(n.y) > 0.5;
                    float2 z = select(float2(0.20999999344348907470703125, 0.104999996721744537353515625), float2(0.300000011920928955078125), bool2(fl));
                    float2 q_2 = in.vUv / z;
                    float2 w_2 = fwidth(q_2);
                    if (!fl)
                    {
                        q_2.x += (0.5 * floor(q_2.y));
                    }
                    float2 f_2 = abs(fract(q_2) - float2(0.5));
                    float2 hw = float2(0.5) - (float2(0.002799999900162220001220703125) / z);
                    float2 e_2 = smoothstep(hw - w_2, hw + (w_2 * 0.60000002384185791015625), f_2) * fast::min(float2(1.0), (float2(0.0074999998323619365692138671875) / z) / fast::max(w_2, float2(0.001000000047497451305389404296875)));
                    float r_2 = fast::max(e_2.x, e_2.y);
                    float2 param_13 = floor(q_2);
                    float _1458 = h21(param_13);
                    float t_3 = _1458;
                    float d = uNoise.sample(uNoiseSmplr, (in.vUv * 0.23000000417232513427734375)).x;
                    c = mix((c * (0.89999997615814208984375 + (0.1500000059604644775390625 * t_3))) * (0.819999992847442626953125 + (0.300000011920928955078125 * d)), (c * 0.2199999988079071044921875) + float3(0.0199999995529651641845703125), float3(r_2 * 0.85000002384185791015625));
                    gl *= (1.0 - r_2);
                    gl *= (0.699999988079071044921875 + (0.5 * d));
                    float2 param_14 = floor(q_2) + float2(3.0);
                    float _1501 = h21(param_14);
                    n = fast::normalize(n + ((float3(t_3 - 0.5, 0.0, _1501 - 0.5) * 0.017999999225139617919921875) * (1.0 - r_2)));
                }
                else
                {
                    if (m == 3)
                    {
                        float4 g_2 = uGrain.sample(uGrainSmplr, (in.vQ * 11.0));
                        float4 b_4 = uGrain.sample(uGrainSmplr, (in.vQ * 1.10000002384185791015625));
                        c *= ((0.660000026226043701171875 + (0.62000000476837158203125 * g_2.x)) * (0.800000011920928955078125 + (0.4000000059604644775390625 * b_4.z)));
                        gl = 0.0;
                    }
                    else
                    {
                        if (m == 4)
                        {
                            float4 g_3 = uGrain.sample(uGrainSmplr, (in.vQ * 3.0));
                            c *= (0.89999997615814208984375 + (0.180000007152557373046875 * g_3.z));
                        }
                        else
                        {
                            if (m == 5)
                            {
                                float4 g_4 = uGrain.sample(uGrainSmplr, (in.vQ * 2.2999999523162841796875));
                                float w_3 = uGrain.sample(uGrainSmplr, (in.vQ * 0.89999997615814208984375)).z;
                                float k_1 = uGrain.sample(uGrainSmplr, (in.vQ * 9.0)).w;
                                c *= (((0.87999999523162841796875 + (0.100000001490116119384765625 * g_4.w)) + (0.100000001490116119384765625 * k_1)) * (0.7400000095367431640625 + (0.4600000083446502685546875 * w_3)));
                                gl *= (0.75 + (0.5 * w_3));
                            }
                            else
                            {
                                if (m == 6)
                                {
                                    float2 q_3 = in.vUv;
                                    float r_3 = floor(q_3.y * 17.0);
                                    float2 param_15 = float2(floor(q_3.x * 26.0), r_3 + seed);
                                    float _1624 = h21(param_15);
                                    float k_2 = _1624;
                                    float2 param_16 = float2(r_3, seed);
                                    float _1630 = h21(param_16);
                                    float e_3 = 0.550000011920928955078125 + (0.4000000059604644775390625 * _1630);
                                    float t_4 = ((((step(0.4199999868869781494140625, fract(q_3.y * 17.0)) * step(0.119999997317790985107421875, q_3.x)) * step(q_3.x, e_3)) * step(0.1599999964237213134765625, k_2)) * step(q_3.y, 0.839999973773956298828125)) * step(0.100000001490116119384765625, q_3.y);
                                    float hd = ((step(0.86000001430511474609375, q_3.y) * step(q_3.y, 0.915000021457672119140625)) * step(0.119999997317790985107421875, q_3.x)) * step(q_3.x, 0.62000000476837158203125);
                                    c *= (0.89999997615814208984375 + (0.14000000059604644775390625 * uNoise.sample(uNoiseSmplr, (q_3 * 0.60000002384185791015625)).x));
                                    c = mix(c, float3(0.0500000007450580596923828125, 0.0500000007450580596923828125, 0.070000000298023223876953125), float3(fast::max(t_4 * 0.62000000476837158203125, hd * 0.85000002384185791015625)));
                                }
                                else
                                {
                                    if (m == 9)
                                    {
                                        float3 _1705 = float3(in.vUv * 0.36000001430511474609375, 1.0);
                                        float4 t_5 = uSurf.sample(uSurfSmplr, _1705.xy, uint(rint(_1705.z)));
                                        float b_5 = uNoise.sample(uNoiseSmplr, (in.vUv * 0.070000000298023223876953125)).x;
                                        float k_3 = uNoise.sample(uNoiseSmplr, (in.vUv * 0.89999997615814208984375)).y;
                                        c *= (((0.519999980926513671875 + (0.800000011920928955078125 * t_5.x)) * (0.660000026226043701171875 + (0.540000021457672119140625 * b_5))) * (0.89999997615814208984375 + (0.180000007152557373046875 * k_3)));
                                        float2 j = abs(fract(in.vUv / float2(3.400000095367431640625)) - float2(0.5));
                                        if (abs(n.y) > 0.5)
                                        {
                                            c *= (1.0 - (0.449999988079071044921875 * smoothstep(0.4964999854564666748046875, 0.49849998950958251953125, fast::max(j.x, j.y))));
                                        }
                                        gl *= (0.5 + b_5);
                                    }
                                    else
                                    {
                                        if (m == 11)
                                        {
                                            float s_2 = smoothstep(0.4000000059604644775390625, 0.439999997615814208984375, abs(fract(in.vUv.x / 0.2199999988079071044921875) - 0.5));
                                            float l_1 = smoothstep(0.48500001430511474609375, 0.49500000476837158203125, abs(fract(in.vUv.x / 0.054999999701976776123046875) - 0.5));
                                            float2 q_4 = float2(fract(in.vUv.x / 0.2199999988079071044921875) - 0.5, fract(in.vUv.y / 0.300000011920928955078125) - 0.5);
                                            float w_4 = 1.0 - smoothstep(0.100000001490116119384765625, 0.12999999523162841796875, (abs(q_4.x) * 1.39999997615814208984375) + (abs(q_4.y) * 0.60000002384185791015625));
                                            c *= ((((0.89999997615814208984375 + (0.1599999964237213134765625 * s_2)) - (0.0500000007450580596923828125 * l_1)) * (1.0 - (0.1599999964237213134765625 * w_4))) * (0.839999973773956298828125 + (0.2800000011920928955078125 * uNoise.sample(uNoiseSmplr, (in.vUv * 0.119999997317790985107421875)).x)));
                                        }
                                        else
                                        {
                                            if (m == 12)
                                            {
                                                float3 _1845 = float3(in.vUv * float2(0.550000011920928955078125), 0.0);
                                                float4 t_6 = uSurf.sample(uSurfSmplr, _1845.xy, uint(rint(_1845.z)));
                                                float b_6 = uNoise.sample(uNoiseSmplr, (in.vUv * 0.0900000035762786865234375)).x;
                                                c *= ((0.4199999868869781494140625 + (1.0499999523162841796875 * t_6.x)) * (0.7200000286102294921875 + (0.4600000083446502685546875 * b_6)));
                                                gl *= t_6.w;
                                            }
                                            else
                                            {
                                                if (m == 14)
                                                {
                                                    float2 q_5 = fract(in.vUv);
                                                    float2 p = q_5 - float2(0.5, 0.62000000476837158203125);
                                                    float a_3 = step(0.4199999868869781494140625, fract(in.vUv.x)) * 0.0;
                                                    float h_1 = smoothstep(0.13500000536441802978515625, 0.119999997317790985107421875, length(p * float2(1.0, 0.85000002384185791015625)));
                                                    float b_7 = smoothstep(0.300000011920928955078125, 0.2700000107288360595703125, length((q_5 - float2(0.5, 0.1599999964237213134765625)) * float2(1.0, 0.75)));
                                                    float s_3 = uNoise.sample(uNoiseSmplr, ((in.vUv * 0.3499999940395355224609375) + c.xy)).x;
                                                    c = mix((c * (0.64999997615814208984375 + (0.699999988079071044921875 * s_3))) * (1.10000002384185791015625 - (0.5 * q_5.y)), c * 0.2199999988079071044921875, float3((fast::max(h_1, b_7) * step(0.5, fract((seed * 0.37000000476837158203125) + (c.x * 9.0)))) + a_3));
                                                    c *= (((smoothstep(0.0, 0.039999999105930328369140625, q_5.x) * smoothstep(1.0, 0.959999978542327880859375, q_5.x)) * 0.300000011920928955078125) + 0.699999988079071044921875);
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    float3 param_17 = c;
    float3 param_18 = in.vQ + float3(seed * 0.37000000476837158203125);
    float param_19 = (m == 6) ? 0.3499999940395355224609375 : 0.85000002384185791015625;
    c = mottle3(param_17, param_18, param_19, uGrain, uGrainSmplr);
    float3 L = in.vL;
    if (n.y > 0.5)
    {
        for (int i_1 = 0; i_1 < 4; i_1++)
        {
            float3 d_1 = in.vP - _59.uFeet[i_1].xyz;
            d_1.y *= 2.0;
            L *= (1.0 - ((_59.uFeet[i_1].w * 0.62000000476837158203125) * exp((-dot(d_1, d_1)) * 5.5)));
        }
    }
    float3 col = c * L;
    float ndv = fast::max(dot(-v, n), 0.0);
    if (_59.uSunny > 0.5)
    {
        float nl = dot(n, _59.uSun);
        if (nl > 0.0)
        {
            float3 param_20 = in.vP;
            float3 param_21 = n;
            float s_4 = shade(param_20, param_21, _59, uFarT, uNearD, uNearDSmplr, uNearT);
            col += ((((c * _59.uSunCol) * nl) * s_4) * 0.89999997615814208984375);
        }
    }
    if (gl > 0.0199999995529651641845703125)
    {
        float b_8 = dot(L, float3(0.3300000131130218505859375));
        float sp = 0.0;
        float3 sc = float3(0.0);
        for (int i_2 = 0; i_2 < 3; i_2++)
        {
            float3 l_2 = _59.uLamp[i_2] - in.vP;
            float d2 = dot(l_2, l_2);
            float3 hv = fast::normalize((l_2 * rsqrt(d2)) - v);
            float s_5 = fast::max(dot(n, hv), 0.0);
            s_5 = powr(s_5, mix(14.0, 130.0, gl * gl));
            sc += (_59.uLampC[i_2] * (s_5 / (d2 + 1.2000000476837158203125)));
            sp += s_5;
        }
        float3 _2122;
        if (m == 5)
        {
            _2122 = c * 2.0;
        }
        else
        {
            _2122 = float3(1.0);
        }
        col += ((((_2122 * sc) * gl) * fast::min(b_8 * 3.0, 1.0)) * (0.25 + (gl * 1.10000002384185791015625)));
        float3 _2156;
        if (m == 5)
        {
            _2156 = (c * 1.60000002384185791015625) + float3(0.0500000007450580596923828125);
        }
        else
        {
            _2156 = float3(0.550000011920928955078125);
        }
        col += (((L * gl) * (0.0500000007450580596923828125 + (0.550000011920928955078125 * powr(1.0 - ndv, 4.0)))) * _2156);
    }
    col += ((_59.uTint * _59.uGlow) * (0.100000001490116119384765625 + (0.89999997615814208984375 * powr(1.0 - ndv, 2.0))));
    float3 param_22 = col;
    float4 _2187 = tone(param_22, _59);
    out.o = _2187;
    bool _2189 = gl > 0.0199999995529651641845703125;
    bool _2195;
    if (_2189)
    {
        _2195 = n.y > 0.5;
    }
    else
    {
        _2195 = _2189;
    }
    bool _2201;
    if (_2195)
    {
        _2201 = in.vQ.y < 0.0500000007450580596923828125;
    }
    else
    {
        _2201 = _2195;
    }
    if (_2201)
    {
        out.o.w = fast::min(gl * (0.1599999964237213134765625 + (0.75 * powr(1.0 - ndv, 3.0))), 0.699999988079071044921875);
    }
    return out;
}


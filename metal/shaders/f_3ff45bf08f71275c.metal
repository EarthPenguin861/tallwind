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
};

struct f_3ff45bf08f71275c_out
{
    float4 o [[color(0)]];
};

struct f_3ff45bf08f71275c_in
{
    float3 vP [[user(locn0)]];
    float3 vN [[user(locn1)]];
    float3 vC [[user(locn2)]];
    float2 vUv [[user(locn3)]];
    int2 vM [[user(locn4)]];
};

static inline __attribute__((always_inline))
float2 patches(thread const float2& p, texture2d<float> uNoise, sampler uNoiseSmplr)
{
    float2 a = uNoise.sample(uNoiseSmplr, ((float2x2(float2(0.800000011920928955078125, 0.60000002384185791015625), float2(-0.60000002384185791015625, 0.800000011920928955078125)) * p) * 0.0212999992072582244873046875)).xy;
    float2 b = uNoise.sample(uNoiseSmplr, (((float2x2(float2(0.3846000134944915771484375, 0.923099994659423828125), float2(-0.923099994659423828125, 0.3846000134944915771484375)) * p) * 0.008709999732673168182373046875) + float2(0.37000000476837158203125))).xy;
    return float2((a.x * 0.550000011920928955078125) + (b.y * 0.449999988079071044921875), (a.y * 0.5) + (b.x * 0.5)) - float2(0.5);
}

static inline __attribute__((always_inline))
float fine(thread const float2& p, texture2d<float> uNoise, sampler uNoiseSmplr, thread float4& gl_FragCoord)
{
    float g = (uNoise.sample(uNoiseSmplr, ((float2x2(float2(0.3846000134944915771484375, 0.923099994659423828125), float2(-0.923099994659423828125, 0.3846000134944915771484375)) * p) * 0.2709999978542327880859375)).x * 0.5) - 0.25;
    float k = smoothstep(0.02199999988079071044921875, 0.02999999932944774627685546875, gl_FragCoord.w);
    if (k > 0.0)
    {
        g += (((uNoise.sample(uNoiseSmplr, ((float2x2(float2(0.800000011920928955078125, 0.60000002384185791015625), float2(-0.60000002384185791015625, 0.800000011920928955078125)) * p) * 1.37000000476837158203125)).y * 0.5) - 0.25) * k);
    }
    return g;
}

static inline __attribute__((always_inline))
float h21(thread float2& p)
{
    p = fract(p * float2(0.103100001811981201171875, 0.112999998033046722412109375));
    p += float2(dot(p, p.yx + float2(33.3300018310546875)));
    return fract((p.x + p.y) * p.x);
}

static inline __attribute__((always_inline))
float4 twin(thread const float2& u, thread const float& k, thread float& n, thread float& w)
{
    n *= 9.0;
    float e = floor((n * 0.5) + 0.5) * 2.0;
    float o = (floor(n * 0.5) * 2.0) + 1.0;
    w = smoothstep(0.300000011920928955078125, 0.699999988079071044921875, abs(n - e));
    return float4(u + (floor(fract((float2(0.381900012493133544921875, 0.617999970912933349609375) * e) + float2(0.100000001490116119384765625)) * k) / float2(k)), u + (floor(fract((float2(0.754800021648406982421875, 0.56980001926422119140625) * o) + float2(0.300000011920928955078125)) * k) / float2(k)));
}

static inline __attribute__((always_inline))
float4 surf(thread const float2& u, thread const float& l, thread const float& n, texture2d_array<float> uSurf, sampler uSurfSmplr)
{
    float2 param = u;
    float param_1 = (l == 3.0) ? 4.0 : 8.0;
    float param_2 = n;
    float param_3;
    float4 _507 = twin(param, param_1, param_2, param_3);
    float w = param_3;
    float4 q = _507;
    if (w < 0.0040000001899898052215576171875)
    {
        float3 _523 = float3(q.xy, l);
        float4 _525 = uSurf.sample(uSurfSmplr, _523.xy, uint(rint(_523.z)));
        return _525;
    }
    if (w > 0.995999991893768310546875)
    {
        float3 _539 = float3(q.zw, l);
        float4 _541 = uSurf.sample(uSurfSmplr, _539.xy, uint(rint(_539.z)));
        return _541;
    }
    float3 _550 = float3(q.xy, l);
    float3 _558 = float3(q.zw, l);
    return mix(uSurf.sample(uSurfSmplr, _550.xy, uint(rint(_550.z))), uSurf.sample(uSurfSmplr, _558.xy, uint(rint(_558.z))), float4(w));
}

static inline __attribute__((always_inline))
float bx(thread const float2& p, thread const float2& a, thread const float2& b, thread float2& iw)
{
    float2 s = fast::clamp(((p - a) * iw) + float2(0.5), float2(0.0), float2(1.0)) * fast::clamp(((b - p) * iw) + float2(0.5), float2(0.0), float2(1.0));
    return s.x * s.y;
}

static inline __attribute__((always_inline))
float3 relief(thread const float2& u, thread const float& l, thread const float2& big, thread float4& gl_FragCoord, texture2d_array<float> uNrm, sampler uNrmSmplr)
{
    float near = smoothstep(0.0240000002086162567138671875, 0.034000001847743988037109375, gl_FragCoord.w);
    if (near <= 0.0)
    {
        return float3(0.0, 0.0, 0.930000007152557373046875);
    }
    float n = big.y + 0.5;
    float k = smoothstep(0.0199999995529651641845703125, 0.17000000178813934326171875, (big.x * 0.60000002384185791015625) - (big.y * 0.800000011920928955078125));
    float2 param = u;
    float param_1 = 8.0;
    float param_2 = n;
    float param_3;
    float4 _601 = twin(param, param_1, param_2, param_3);
    float w = param_3;
    float4 q = _601;
    float3 t;
    if (w < 0.0040000001899898052215576171875)
    {
        float3 _615 = float3(q.xy, l);
        t = uNrm.sample(uNrmSmplr, _615.xy, uint(rint(_615.z))).xyz;
    }
    else
    {
        if (w > 0.995999991893768310546875)
        {
            float3 _629 = float3(q.zw, l);
            t = uNrm.sample(uNrmSmplr, _629.xy, uint(rint(_629.z))).xyz;
        }
        else
        {
            float3 _639 = float3(q.xy, l);
            float3 _648 = float3(q.zw, l);
            t = mix(uNrm.sample(uNrmSmplr, _639.xy, uint(rint(_639.z))).xyz, uNrm.sample(uNrmSmplr, _648.xy, uint(rint(_648.z))).xyz, float3(w));
        }
    }
    return float3((((t.xy * 2.0) - float2(1.0)) * mix(0.37999999523162841796875, 1.0, k)) * near, mix(0.930000007152557373046875, mix(1.0, t.z, 0.180000007152557373046875 + (0.819999992847442626953125 * k)), near));
}

static inline __attribute__((always_inline))
float3 mottle(thread const float3& c, thread const float2& big, thread const float& g, thread const float& k)
{
    return (c * fast::max(1.0 + (k * ((big.x * 0.62000000476837158203125) + (g * 0.4600000083446502685546875))), 0.20000000298023223876953125)) * (float3(1.0) + (float3(0.1599999964237213134765625, 0.00999999977648258209228515625, -0.17000000178813934326171875) * (k * big.y)));
}

static inline __attribute__((always_inline))
float shade(thread const float3& p, thread const float3& n, constant U& _74, depth2d<float> uFarT, depth2d<float> uNearT)
{
    float3 q = ((_74.uNear * float4(p + (n * 0.04500000178813934326171875), 1.0)).xyz * 0.5) + float3(0.5);
    float2 e = abs(q.xy - float2(0.5));
    float m = fast::max(e.x, e.y);
    float f = 1.0;
    if (m > 0.4199999868869781494140625)
    {
        float3 r = ((_74.uFar * float4(p + (n * 0.699999988079071044921875), 1.0)).xyz * 0.5) + float3(0.5);
        float3 _150 = float3(r.xy, r.z - 0.000600000028498470783233642578125);
        f = uFarT.sample_compare(uFarTSmplr, _150.xy, _150.z);
    }
    if (m < 0.5)
    {
        float k = 1.0;
        float2 o = float2(0.054999999701976776123046875, 0.0320000015199184417724609375) / float2(_74.uPen.y);
        float3 _180 = float3(q.xy + o, q.z - 0.000899999984540045261383056640625);
        float3 _193 = float3(q.xy - o, q.z - 0.000899999984540045261383056640625);
        k = (uNearT.sample_compare(uNearTSmplr, _180.xy, _180.z) + uNearT.sample_compare(uNearTSmplr, _193.xy, _193.z)) * 0.5;
        f = mix(k, f, smoothstep(0.4199999868869781494140625, 0.5, m));
    }
    return f;
}

static inline __attribute__((always_inline))
float3 fogit(thread const float3& c, thread const float3& p, constant U& _74)
{
    float3 v = p - _74.uEye;
    float d = length(v);
    v /= float3(d);
    float f = 1.0 - exp(((-d) * _74.uFog) * exp((-fast::max(p.y, 0.0)) * 0.0040000001899898052215576171875));
    float s = fast::max(dot(v, _74.uSun), 0.0);
    return mix(c, (_74.uHor * 0.920000016689300537109375) + (_74.uSunCol * (((0.119999997317790985107421875 * s) * s) * s)), float3(f));
}

static inline __attribute__((always_inline))
float4 tone(thread float3& c, constant U& _74)
{
    c *= _74.uExp;
    c = (c * ((c * 2.5099999904632568359375) + float3(0.02999999932944774627685546875))) / ((c * ((c * 2.4300000667572021484375) + float3(0.589999973773956298828125))) + float3(0.14000000059604644775390625));
    return float4(sqrt(fast::clamp(c, float3(0.0), float3(1.0))), 0.0);
}

fragment f_3ff45bf08f71275c_out f_3ff45bf08f71275c(f_3ff45bf08f71275c_in in [[stage_in]], constant U& _74 [[buffer(0)]], depth2d<float> uFarT [[texture(0)]], depth2d<float> uNearT [[texture(1)]], texture2d<float> uNoise [[texture(3)]], texture2d_array<float> uSurf [[texture(4)]], texture2d_array<float> uNrm [[texture(5)]], sampler uNoiseSmplr [[sampler(3)]], sampler uSurfSmplr [[sampler(4)]], sampler uNrmSmplr [[sampler(5)]], float4 gl_FragCoord [[position]])
{
    f_3ff45bf08f71275c_out out = {};
    float3 n = fast::normalize(in.vN);
    float3 c = in.vC;
    float3 v = in.vP - _74.uEye;
    float dist = length(v);
    v /= float3(dist);
    int m = in.vM.x;
    float3 glow = float3(0.0);
    float3 add = float3(0.0);
    float3 bump = float3(0.0);
    float ao = 1.0;
    float gloss = 0.100000001490116119384765625;
    float lit_ = 1.0;
    float2 iw;
    float2 _779;
    if (abs(n.y) > 0.5)
    {
        _779 = in.vP.xz;
    }
    else
    {
        float _789;
        if (abs(n.x) > 0.5)
        {
            _789 = in.vP.z + (in.vP.x * 0.37000000476837158203125);
        }
        else
        {
            _789 = in.vP.x + (in.vP.z * 0.37000000476837158203125);
        }
        _779 = float2(_789, in.vP.y);
    }
    float2 at = _779;
    float2 param = at;
    float2 big = patches(param, uNoise, uNoiseSmplr);
    float grime = fast::clamp(big.x + 0.5, 0.0, 1.0);
    float2 param_1 = at;
    float gr = fine(param_1, uNoise, uNoiseSmplr, gl_FragCoord);
    bool zx = abs(n.x) > 0.5;
    float _831;
    if (zx)
    {
        _831 = in.vP.z;
    }
    else
    {
        _831 = in.vP.x;
    }
    float along = _831;
    float _842;
    if (zx)
    {
        _842 = v.z;
    }
    else
    {
        _842 = v.x;
    }
    float vt = _842;
    float vn = fast::max(-dot(v, n), 0.119999997317790985107421875);
    float2 st = float2(along, in.vP.y);
    float2 id = floor(in.vUv);
    float2 f = in.vUv - id;
    float2 w = fast::clamp(fwidth(in.vUv) * _74.uKeen, float2(0.001000000047497451305389404296875), float2(0.5));
    iw = float2(0.5) / w;
    float seed = float(in.vM.y);
    float wm = fast::max(w.x, w.y);
    float2 param_2 = id + float2(seed * 7.13000011444091796875);
    float _903 = h21(param_2);
    float r = _903;
    float r2 = fract(r * 57.310001373291015625);
    float near = 1.0 - smoothstep(0.100000001490116119384765625, 0.37999999523162841796875, wm);
    float fine_1 = 1.0 - smoothstep(0.02999999932944774627685546875, 0.085000000894069671630859375, wm);
    bool shop = (id.y < 0.5) && (m != 1);
    float2 a;
    float2 b;
    if (shop)
    {
        a = float2(0.0599999986588954925537109375, 0.100000001490116119384765625);
        b = float2(0.939999997615814208984375, 0.699999988079071044921875);
    }
    else
    {
        if (m == 1)
        {
            a = float2(0.026000000536441802978515625, 0.189999997615814208984375);
            b = float2(0.97399997711181640625, 0.98500001430511474609375);
        }
        else
        {
            if (m == 2)
            {
                a = float2(0.23999999463558197021484375);
                b = float2(0.7599999904632568359375, 0.819999992847442626953125);
            }
            else
            {
                if (m == 3)
                {
                    a = float2(0.310000002384185791015625, 0.23999999463558197021484375);
                    b = float2(0.689999997615814208984375, 0.800000011920928955078125);
                }
                else
                {
                    a = float2(0.0199999995529651641845703125, 0.36000001430511474609375);
                    b = float2(0.980000019073486328125, 0.87999999523162841796875);
                }
            }
        }
    }
    float4 _973;
    if (m == 1)
    {
        _973 = float4(0.36000001430511474609375, 0.5, 0.5, 0.5);
    }
    else
    {
        float4 _980;
        if (m == 3)
        {
            float2 param_3 = st * float2(0.3449999988079071044921875, 0.513000011444091796875);
            float param_4 = 0.0;
            float param_5 = big.y + 0.5;
            _980 = surf(param_3, param_4, param_5, uSurf, uSurfSmplr);
        }
        else
        {
            float4 _998;
            if (m == 4)
            {
                float3 _1008 = float3(st * 0.4000000059604644775390625, 7.0);
                _998 = uSurf.sample(uSurfSmplr, _1008.xy, uint(rint(_1008.z)));
            }
            else
            {
                float2 param_6 = st * 0.189999997615814208984375;
                float param_7 = 1.0;
                float param_8 = big.y + 0.5;
                _998 = surf(param_6, param_7, param_8, uSurf, uSurfSmplr);
            }
            _980 = _998;
        }
        _973 = _980;
    }
    float4 tx = _973;
    float3 wall = c * (0.4199999868869781494140625 + (1.14999997615814208984375 * tx.x));
    if (m == 3)
    {
        wall = mix(float3(0.300000011920928955078125, 0.2700000107288360595703125, 0.23499999940395355224609375) * (0.60000002384185791015625 + (0.800000011920928955078125 * tx.x)), wall, float3(tx.z));
    }
    float streak = uNoise.sample(uNoiseSmplr, float2(along * 0.10999999940395355224609375, in.vP.y * 0.010999999940395355224609375)).y;
    wall *= ((1.0 - ((0.3400000035762786865234375 * smoothstep(0.5, 0.819999992847442626953125, streak)) * (1.0 - (0.5 * tx.y)))) * (0.86000001430511474609375 + (0.2599999904632568359375 * grime)));
    if ((m != 1) && (fine_1 > 0.0))
    {
        if ((!shop) && (m != 4))
        {
            float2 param_9 = f;
            float2 param_10 = float2(a.x - 0.0500000007450580596923828125, a.y - 0.054999999701976776123046875);
            float2 param_11 = float2(b.x + 0.0500000007450580596923828125, a.y);
            float2 param_12 = f;
            float2 param_13 = float2(a.x - 0.0500000007450580596923828125, b.y);
            float2 param_14 = float2(b.x + 0.0500000007450580596923828125, b.y + 0.054999999701976776123046875);
            wall = mix(wall, mix(float3(0.4600000083446502685546875, 0.430000007152557373046875, 0.37999999523162841796875), c, float3(0.3499999940395355224609375)) * (0.75 + (0.5 * tx.x)), float3(fast::max(bx(param_9, param_10, param_11, iw), bx(param_12, param_13, param_14, iw)) * fine_1));
        }
        float2 param_15 = f;
        float2 param_16 = float2(a.x - 0.039999999105930328369140625, a.y - 0.1599999964237213134765625);
        float2 param_17 = float2(b.x + 0.039999999105930328369140625, a.y - 0.054999999701976776123046875);
        wall *= (1.0 - ((0.3400000035762786865234375 * bx(param_15, param_16, param_17, iw)) * fine_1));
    }
    if (shop && (r2 > 0.25))
    {
        float2 param_18 = f;
        float2 param_19 = float2(0.02999999932944774627685546875, 0.699999988079071044921875);
        float2 param_20 = float2(0.9700000286102294921875, 0.89999997615814208984375);
        float aw = bx(param_18, param_19, param_20, iw);
        float3 _1193;
        if (r < 0.3300000131130218505859375)
        {
            _1193 = float3(0.20000000298023223876953125, 0.054999999701976776123046875, 0.04500000178813934326171875);
        }
        else
        {
            _1193 = select(float3(0.1599999964237213134765625, 0.12999999523162841796875, 0.0900000035762786865234375), float3(0.04500000178813934326171875, 0.100000001490116119384765625, 0.085000000894069671630859375), bool3(r < 0.660000026226043701171875));
        }
        float3 ac = _1193;
        wall = mix(wall, ac * (0.75 + ((f.y - 0.699999988079071044921875) * 2.5)), float3(aw));
        if (_74.uLights > 0.00999999977648258209228515625)
        {
            float2 param_21 = f;
            float2 param_22 = float2(0.20000000298023223876953125, 0.7599999904632568359375);
            float2 param_23 = float2(0.800000011920928955078125, 0.85000002384185791015625);
            glow += (((((ac * 2.2000000476837158203125) * aw) * _74.uLights) * bx(param_21, param_22, param_23, iw)) * near);
        }
    }
    if (((m != 1) && (m != 3)) && (m != 4))
    {
        float2 param_24 = st * 0.189999997615814208984375;
        float param_25 = 0.0;
        float2 param_26 = big;
        float3 r_ = relief(param_24, param_25, param_26, gl_FragCoord, uNrm, uNrmSmplr);
        wall *= mix(0.4199999868869781494140625, 1.0, r_.z);
        float3 _1272;
        if (zx)
        {
            _1272 = float3(0.0, r_.y, r_.x);
        }
        else
        {
            _1272 = float3(r_.xy, 0.0);
        }
        bump = _1272 * 0.89999997615814208984375;
    }
    float3 param_27 = wall;
    float2 param_28 = big;
    float param_29 = gr * 1.60000002384185791015625;
    float param_30 = 0.800000011920928955078125;
    wall = mottle(param_27, param_28, param_29, param_30);
    float2 slope = float2(vt, v.y) / float2(vn);
    float _1309;
    if (m == 1)
    {
        _1309 = 2.2000000476837158203125;
    }
    else
    {
        _1309 = (m == 4) ? 4.19999980926513671875 : 2.7000000476837158203125;
    }
    float2 size = float2(_1309, 3.2000000476837158203125);
    float2 f2 = f + ((slope * (((m == 1) ? 0.070000000298023223876953125 : 0.2199999988079071044921875) * fine_1)) / size);
    float2 param_31 = f;
    float2 param_32 = a;
    float2 param_33 = b;
    float hole = bx(param_31, param_32, param_33, iw);
    float pane = hole;
    if (fine_1 > 0.0)
    {
        float2 param_34 = f2;
        float2 param_35 = a;
        float2 param_36 = b;
        pane *= bx(param_34, param_35, param_36, iw);
    }
    float fk = smoothstep(0.2199999988079071044921875, 0.5, wm);
    if (fk > 0.0)
    {
        float avg = (b.x - a.x) * (b.y - a.y);
        hole = mix(hole, avg, fk);
        pane = mix(pane, avg * 0.939999997615814208984375, fk);
    }
    float reveal = fast::clamp(hole - pane, 0.0, 1.0);
    c = wall * (1.0 - (0.449999988079071044921875 * reveal));
    if (pane > 0.0040000001899898052215576171875)
    {
        float bar = 0.0;
        if (fine_1 > 0.0)
        {
            float my = mix(a.y, b.y, 0.550000011920928955078125);
            float2 param_37 = f2;
            float2 param_38 = a + float2(0.02999999932944774627685546875, 0.02199999988079071044921875);
            float2 param_39 = b - float2(0.02999999932944774627685546875, 0.02199999988079071044921875);
            bar = 1.0 - bx(param_37, param_38, param_39, iw);
            if (m != 1)
            {
                float2 param_40 = f2;
                float2 param_41 = float2(0.486999988555908203125, a.y);
                float2 param_42 = float2(0.513000011444091796875, b.y);
                bar = fast::max(bar, bx(param_40, param_41, param_42, iw));
                if (!shop)
                {
                    float2 param_43 = f2;
                    float2 param_44 = float2(a.x, my - 0.00999999977648258209228515625);
                    float2 param_45 = float2(b.x, my + 0.00999999977648258209228515625);
                    bar = fast::max(bar, bx(param_43, param_44, param_45, iw));
                }
            }
            bar *= (pane * fine_1);
        }
        float3 rd = reflect(v, n + ((float3(r - 0.5, r2 - 0.5, r - r2) * 0.02199999988079071044921875) * near));
        float fr = 1.0 - vn;
        fr *= fr;
        fr = 0.070000000298023223876953125 + ((0.7799999713897705078125 * fr) * fr);
        if (m == 1)
        {
            fr += 0.310000002384185791015625;
        }
        else
        {
            fr += 0.02999999932944774627685546875;
        }
        float ang = (((rd.x / (abs(rd.z) + 0.1500000059604644775390625)) * 3.099999904632568359375) + (rd.z * 2.7000000476837158203125)) + seed;
        float sil = 0.100000001490116119384765625 + (0.4199999868869781494140625 * fract((floor(ang) * 0.617999970912933349609375) + (seed * 0.3170000016689300537109375)));
        float over = smoothstep(sil - 0.014999999664723873138427734375, sil + 0.014999999664723873138427734375, rd.y + ((grime - 0.5) * 0.0199999995529651641845703125));
        float q = fast::max(dot(rd, _74.uSun), 0.0);
        float q4 = ((q * q) * q) * q;
        bool _1570 = fract(ang * 5.0) > 0.449999988079071044921875;
        bool _1579;
        if (_1570)
        {
            _1579 = fract(rd.y * 26.0) > 0.4000000059604644775390625;
        }
        else
        {
            _1579 = _1570;
        }
        float3 mir = mix(mix(_74.uHor, float3(_74.uAmb), float3(0.4000000059604644775390625)) * (_1579 ? 0.36000001430511474609375 : 0.20000000298023223876953125), mix(_74.uHor, _74.uZen, float3(1.0 - exp((-fast::max(rd.y, 0.0)) * 3.400000095367431640625))) + ((_74.uSunCol * q4) * (0.070000000298023223876953125 + ((0.1599999964237213134765625 * q4) * q4))), float3(over));
        float3 room = float3(0.0500000007450580596923828125);
        if (fine_1 > 0.0)
        {
            float2 rs = b - a;
            float2 p = (f2 - a) / rs;
            float3 d = float3((slope / size) / rs, 0.4199999868869781494140625);
            float _1636 = d.x;
            float _1642 = d.y;
            float3 _1646 = d;
            float2 _1648 = _1646.xy + float2((_1636 < 0.0) ? (-0.00200000009499490261077880859375) : 0.00200000009499490261077880859375, (_1642 < 0.0) ? (-0.00200000009499490261077880859375) : 0.00200000009499490261077880859375);
            d.x = _1648.x;
            d.y = _1648.y;
            float2 tt = (float2((d.x > 0.0) ? 1.25 : (-0.25), (d.y > 0.0) ? 1.08000004291534423828125 : (-0.119999997317790985107421875)) - p) / d.xy;
            float t = fast::min(fast::min(tt.x, tt.y), 2.381000041961669921875);
            float hz = t * 0.4199999868869781494140625;
            float2 hp = p + (d.xy * t);
            float _1694;
            if (t > 2.38000011444091796875)
            {
                _1694 = 1.0;
            }
            else
            {
                float _1702;
                if (t == tt.x)
                {
                    _1702 = 0.7200000286102294921875;
                }
                else
                {
                    _1702 = (d.y > 0.0) ? 1.25 : 0.4199999868869781494140625;
                }
                _1694 = _1702;
            }
            float wl = _1694;
            bool _1714 = t > 2.38000011444091796875;
            bool _1731;
            if (_1714)
            {
                _1731 = hp.y < (0.300000011920928955078125 + (0.2199999988079071044921875 * fract((floor(hp.x * 3.0) * 0.617999970912933349609375) + (r * 7.0))));
            }
            else
            {
                _1731 = _1714;
            }
            if (_1731)
            {
                wl *= 0.449999988079071044921875;
            }
            room = (mix(float3(0.300000011920928955078125, 0.2700000107288360595703125, 0.23000000417232513427734375), float3(0.20000000298023223876953125, 0.23999999463558197021484375, 0.2700000107288360595703125), float3(r2)) * wl) * (1.0 - (0.449999988079071044921875 * hz));
            bool _1749 = r > 0.62000000476837158203125;
            bool _1757;
            if (_1749)
            {
                _1757 = p.y > mix(0.89999997615814208984375, 0.3499999940395355224609375, r2);
            }
            else
            {
                _1757 = _1749;
            }
            if (_1757)
            {
                room = mix(room, float3(0.4199999868869781494140625, 0.4000000059604644775390625, 0.36000001430511474609375) * ((fract(p.y * 14.0) > 0.5) ? 1.0 : 0.800000011920928955078125), float3(0.800000011920928955078125));
            }
            room = mix(float3(0.0500000007450580596923828125), room, float3(fine_1));
        }
        float clear = pane * (1.0 - bar);
        bool _1783 = _74.uLights > 0.00999999977648258209228515625;
        bool _1798;
        if (_1783)
        {
            _1798 = fract(r * 191.6999969482421875) > (1.0 - (_74.uLights * (shop ? 0.949999988079071044921875 : 0.4000000059604644775390625)));
        }
        else
        {
            _1798 = _1783;
        }
        if (_1798)
        {
            glow += ((((room * clear) * select(float3(1.0, 0.660000026226043701171875, 0.36000001430511474609375), float3(0.800000011920928955078125, 0.89999997615814208984375, 1.0), bool3(r > 0.800000011920928955078125))) * smoothstep(0.0, 0.300000011920928955078125, _74.uLights)) * (shop ? 3.599999904632568359375 : 2.5));
        }
        float3 _1830;
        if (m == 1)
        {
            _1830 = c * 0.1599999964237213134765625;
        }
        else
        {
            _1830 = float3(0.01200000010430812835693359375);
        }
        add = mix((room * ((float3(_74.uAmb) * 0.2199999988079071044921875) + float3(0.0199999995529651641845703125))) + (_1830 * (float3(_74.uAmb) + (_74.uSunCol * 0.20000000298023223876953125))), mir, float3(fast::min(fr, 0.920000016689300537109375))) * clear;
        if (q > 0.949999988079071044921875)
        {
            add += (((_74.uSunCol * powr(q, 220.0)) * 3.0) * clear);
        }
        float3 _1872;
        if (m == 1)
        {
            _1872 = (in.vC * 0.439999997615814208984375) + float3(0.02999999932944774627685546875);
        }
        else
        {
            _1872 = select(float3(0.100000001490116119384765625, 0.09600000083446502685546875, 0.087999999523162841796875), float3(0.37999999523162841796875, 0.37000000476837158203125, 0.3400000035762786865234375), bool3(fract(seed * 0.37000000476837158203125) > 0.5));
        }
        c = mix(c, _1872, float3(bar));
        lit_ = 1.0 - clear;
    }
    ao = mix(0.579999983310699462890625, 1.0, smoothstep(0.0, 16.0, in.vP.y)) * (1.0 - (0.20000000298023223876953125 * reveal));
    float refl = 0.0;
    float3 n0 = n;
    n = fast::normalize(n + (bump * lit_));
    float d_ = dot(n, _74.uSun);
    float nl = fast::max(d_, 0.0);
    if (m == 10)
    {
        nl = (nl * 0.64999997615814208984375) + 0.2800000011920928955078125;
    }
    float _1936;
    if (nl > 0.001000000047497451305389404296875)
    {
        float3 param_46 = in.vP;
        float3 param_47 = fast::normalize(in.vN);
        _1936 = shade(param_46, param_47, _74, uFarT, uNearT);
    }
    else
    {
        _1936 = 0.0;
    }
    float sh = _1936;
    float3 amb = mix(((_74.uHor * 0.300000011920928955078125) + (float3(_74.uAmb) * 0.300000011920928955078125)) + (_74.uSunCol * 0.04500000178813934326171875), float3(_74.uAmb), float3((n.y * 0.5) + 0.5)) * ao;
    amb *= fast::max(1.0 + (1.10000002384185791015625 * dot(n - n0, fast::normalize(float3(_74.uSun.x, 0.25, _74.uSun.z)))), 0.300000011920928955078125);
    float3 col = c * (((_74.uSunCol * nl) * sh) + amb);
    col = (col * lit_) + (add * (0.3499999940395355224609375 + (0.64999997615814208984375 * fast::max(sh, 0.550000011920928955078125))));
    refl = (1.0 - lit_) * (0.20000000298023223876953125 + (0.699999988079071044921875 * powr(1.0 - fast::max(dot(-v, fast::normalize(in.vN)), 0.0), 2.0)));
    bool _2021 = _74.uLights > 0.00999999977648258209228515625;
    bool _2027;
    if (_2021)
    {
        _2027 = in.vP.y < 14.0;
    }
    else
    {
        _2027 = _2021;
    }
    if (_2027 && (m != 8))
    {
        float2 b_1 = (fract((in.vP.xz / float2(84.0)) + float2(0.5)) - float2(0.5)) * 84.0;
        float2 e = abs(abs(b_1) - float2(11.0));
        float lp = exp((-fast::min(e.x, e.y)) * 0.20000000298023223876953125) * exp((-in.vP.y) * 0.20000000298023223876953125);
        float _2073;
        if (e.x < e.y)
        {
            _2073 = in.vP.z;
        }
        else
        {
            _2073 = in.vP.x;
        }
        float spot = 0.449999988079071044921875 + (0.550000011920928955078125 * smoothstep(0.89999997615814208984375, 0.100000001490116119384765625, abs(fract((_2073 / 28.0) + 0.1500000059604644775390625) - 0.5) * 2.0));
        col += (((((c * float3(1.0, 0.63999998569488525390625, 0.3400000035762786865234375)) * lp) * spot) * _74.uLights) * 1.5);
    }
    col += glow;
    float3 param_48 = col;
    float3 param_49 = in.vP;
    float3 param_50 = fogit(param_48, param_49, _74);
    float4 _2118 = tone(param_50, _74);
    out.o = _2118;
    out.o.w = refl;
    return out;
}


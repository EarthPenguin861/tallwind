#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;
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
    float4x4 uFar;
    float4x4 uNear;
    float2 uPen;
};

struct f_f7ecd4ea0653c570_out
{
    float4 o [[color(0)]];
};

struct f_f7ecd4ea0653c570_in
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
float fine(thread const float2& p)
{
    return 0.0;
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
    float4 _404 = twin(param, param_1, param_2, param_3);
    float w = param_3;
    float4 q = _404;
    if (w < 0.0040000001899898052215576171875)
    {
        float3 _420 = float3(q.xy, l);
        float4 _422 = uSurf.sample(uSurfSmplr, _420.xy, uint(rint(_420.z)));
        return _422;
    }
    if (w > 0.995999991893768310546875)
    {
        float3 _436 = float3(q.zw, l);
        float4 _438 = uSurf.sample(uSurfSmplr, _436.xy, uint(rint(_436.z)));
        return _438;
    }
    float3 _447 = float3(q.xy, l);
    float3 _455 = float3(q.zw, l);
    return mix(uSurf.sample(uSurfSmplr, _447.xy, uint(rint(_447.z))), uSurf.sample(uSurfSmplr, _455.xy, uint(rint(_455.z))), float4(w));
}

static inline __attribute__((always_inline))
float bx(thread const float2& p, thread const float2& a, thread const float2& b, thread float2& iw)
{
    float2 s = fast::clamp(((p - a) * iw) + float2(0.5), float2(0.0), float2(1.0)) * fast::clamp(((b - p) * iw) + float2(0.5), float2(0.0), float2(1.0));
    return s.x * s.y;
}

static inline __attribute__((always_inline))
float3 relief(thread const float2& u, thread const float& l, thread const float2& big)
{
    return float3(0.0, 0.0, 0.930000007152557373046875);
}

static inline __attribute__((always_inline))
float3 mottle(thread const float3& c, thread const float2& big, thread const float& g, thread const float& k)
{
    return (c * fast::max(1.0 + (k * ((big.x * 0.62000000476837158203125) + (g * 0.4600000083446502685546875))), 0.20000000298023223876953125)) * (float3(1.0) + (float3(0.1599999964237213134765625, 0.00999999977648258209228515625, -0.17000000178813934326171875) * (k * big.y)));
}

static inline __attribute__((always_inline))
float shade(thread const float3& p, thread const float3& n, constant U& _74, depth2d<float> uFarT)
{
    float3 r = ((_74.uFar * float4(p + (n * 0.699999988079071044921875), 1.0)).xyz * 0.5) + float3(0.5);
    float3 _111 = float3(r.xy, r.z - 0.000600000028498470783233642578125);
    return uFarT.sample_compare(uFarTSmplr, _111.xy, _111.z);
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

fragment f_f7ecd4ea0653c570_out f_f7ecd4ea0653c570(f_f7ecd4ea0653c570_in in [[stage_in]], constant U& _74 [[buffer(0)]], depth2d<float> uFarT [[texture(0)]], texture2d<float> uNoise [[texture(3)]], texture2d_array<float> uSurf [[texture(4)]], sampler uNoiseSmplr [[sampler(3)]], sampler uSurfSmplr [[sampler(4)]])
{
    f_f7ecd4ea0653c570_out out = {};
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
    float2 _662;
    if (abs(n.y) > 0.5)
    {
        _662 = in.vP.xz;
    }
    else
    {
        float _672;
        if (abs(n.x) > 0.5)
        {
            _672 = in.vP.z + (in.vP.x * 0.37000000476837158203125);
        }
        else
        {
            _672 = in.vP.x + (in.vP.z * 0.37000000476837158203125);
        }
        _662 = float2(_672, in.vP.y);
    }
    float2 at = _662;
    float2 param = at;
    float2 big = patches(param, uNoise, uNoiseSmplr);
    float grime = fast::clamp(big.x + 0.5, 0.0, 1.0);
    float2 param_1 = at;
    float gr = fine(param_1);
    bool zx = abs(n.x) > 0.5;
    float _715;
    if (zx)
    {
        _715 = in.vP.z;
    }
    else
    {
        _715 = in.vP.x;
    }
    float along = _715;
    float _726;
    if (zx)
    {
        _726 = v.z;
    }
    else
    {
        _726 = v.x;
    }
    float vt = _726;
    float vn = fast::max(-dot(v, n), 0.119999997317790985107421875);
    float2 st = float2(along, in.vP.y);
    float2 id = floor(in.vUv);
    float2 f = in.vUv - id;
    float2 w = fast::clamp(fwidth(in.vUv) * 0.75, float2(0.001000000047497451305389404296875), float2(0.5));
    iw = float2(0.5) / w;
    float seed = float(in.vM.y);
    float wm = fast::max(w.x, w.y);
    float2 param_2 = id + float2(seed * 7.13000011444091796875);
    float _785 = h21(param_2);
    float r = _785;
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
    float4 _855;
    if (m == 1)
    {
        _855 = float4(0.36000001430511474609375, 0.5, 0.5, 0.5);
    }
    else
    {
        float4 _862;
        if (m == 3)
        {
            float2 param_3 = st * float2(0.3449999988079071044921875, 0.513000011444091796875);
            float param_4 = 0.0;
            float param_5 = big.y + 0.5;
            _862 = surf(param_3, param_4, param_5, uSurf, uSurfSmplr);
        }
        else
        {
            float4 _880;
            if (m == 4)
            {
                float3 _890 = float3(st * 0.4000000059604644775390625, 7.0);
                _880 = uSurf.sample(uSurfSmplr, _890.xy, uint(rint(_890.z)));
            }
            else
            {
                float2 param_6 = st * 0.189999997615814208984375;
                float param_7 = 1.0;
                float param_8 = big.y + 0.5;
                _880 = surf(param_6, param_7, param_8, uSurf, uSurfSmplr);
            }
            _862 = _880;
        }
        _855 = _862;
    }
    float4 tx = _855;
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
        float3 _1077;
        if (r < 0.3300000131130218505859375)
        {
            _1077 = float3(0.20000000298023223876953125, 0.054999999701976776123046875, 0.04500000178813934326171875);
        }
        else
        {
            _1077 = select(float3(0.1599999964237213134765625, 0.12999999523162841796875, 0.0900000035762786865234375), float3(0.04500000178813934326171875, 0.100000001490116119384765625, 0.085000000894069671630859375), bool3(r < 0.660000026226043701171875));
        }
        float3 ac = _1077;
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
        float3 r_ = relief(param_24, param_25, param_26);
        wall *= mix(0.4199999868869781494140625, 1.0, r_.z);
        float3 _1157;
        if (zx)
        {
            _1157 = float3(0.0, r_.y, r_.x);
        }
        else
        {
            _1157 = float3(r_.xy, 0.0);
        }
        bump = _1157 * 0.89999997615814208984375;
    }
    float3 param_27 = wall;
    float2 param_28 = big;
    float param_29 = gr * 1.60000002384185791015625;
    float param_30 = 0.800000011920928955078125;
    wall = mottle(param_27, param_28, param_29, param_30);
    float2 slope = float2(vt, v.y) / float2(vn);
    float _1194;
    if (m == 1)
    {
        _1194 = 2.2000000476837158203125;
    }
    else
    {
        _1194 = (m == 4) ? 4.19999980926513671875 : 2.7000000476837158203125;
    }
    float2 size = float2(_1194, 3.2000000476837158203125);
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
        bool _1456 = fract(ang * 5.0) > 0.449999988079071044921875;
        bool _1465;
        if (_1456)
        {
            _1465 = fract(rd.y * 26.0) > 0.4000000059604644775390625;
        }
        else
        {
            _1465 = _1456;
        }
        float3 mir = mix(mix(_74.uHor, float3(_74.uAmb), float3(0.4000000059604644775390625)) * (_1465 ? 0.36000001430511474609375 : 0.20000000298023223876953125), mix(_74.uHor, _74.uZen, float3(1.0 - exp((-fast::max(rd.y, 0.0)) * 3.400000095367431640625))) + ((_74.uSunCol * q4) * (0.070000000298023223876953125 + ((0.1599999964237213134765625 * q4) * q4))), float3(over));
        float3 room = float3(0.0500000007450580596923828125);
        if (fine_1 > 0.0)
        {
            float2 rs = b - a;
            float2 p = (f2 - a) / rs;
            float3 d = float3((slope / size) / rs, 0.4199999868869781494140625);
            float _1522 = d.x;
            float _1528 = d.y;
            float3 _1532 = d;
            float2 _1534 = _1532.xy + float2((_1522 < 0.0) ? (-0.00200000009499490261077880859375) : 0.00200000009499490261077880859375, (_1528 < 0.0) ? (-0.00200000009499490261077880859375) : 0.00200000009499490261077880859375);
            d.x = _1534.x;
            d.y = _1534.y;
            float2 tt = (float2((d.x > 0.0) ? 1.25 : (-0.25), (d.y > 0.0) ? 1.08000004291534423828125 : (-0.119999997317790985107421875)) - p) / d.xy;
            float t = fast::min(fast::min(tt.x, tt.y), 2.381000041961669921875);
            float hz = t * 0.4199999868869781494140625;
            float2 hp = p + (d.xy * t);
            float _1580;
            if (t > 2.38000011444091796875)
            {
                _1580 = 1.0;
            }
            else
            {
                float _1588;
                if (t == tt.x)
                {
                    _1588 = 0.7200000286102294921875;
                }
                else
                {
                    _1588 = (d.y > 0.0) ? 1.25 : 0.4199999868869781494140625;
                }
                _1580 = _1588;
            }
            float wl = _1580;
            bool _1600 = t > 2.38000011444091796875;
            bool _1617;
            if (_1600)
            {
                _1617 = hp.y < (0.300000011920928955078125 + (0.2199999988079071044921875 * fract((floor(hp.x * 3.0) * 0.617999970912933349609375) + (r * 7.0))));
            }
            else
            {
                _1617 = _1600;
            }
            if (_1617)
            {
                wl *= 0.449999988079071044921875;
            }
            room = (mix(float3(0.300000011920928955078125, 0.2700000107288360595703125, 0.23000000417232513427734375), float3(0.20000000298023223876953125, 0.23999999463558197021484375, 0.2700000107288360595703125), float3(r2)) * wl) * (1.0 - (0.449999988079071044921875 * hz));
            bool _1635 = r > 0.62000000476837158203125;
            bool _1643;
            if (_1635)
            {
                _1643 = p.y > mix(0.89999997615814208984375, 0.3499999940395355224609375, r2);
            }
            else
            {
                _1643 = _1635;
            }
            if (_1643)
            {
                room = mix(room, float3(0.4199999868869781494140625, 0.4000000059604644775390625, 0.36000001430511474609375) * ((fract(p.y * 14.0) > 0.5) ? 1.0 : 0.800000011920928955078125), float3(0.800000011920928955078125));
            }
            room = mix(float3(0.0500000007450580596923828125), room, float3(fine_1));
        }
        float clear = pane * (1.0 - bar);
        bool _1669 = _74.uLights > 0.00999999977648258209228515625;
        bool _1684;
        if (_1669)
        {
            _1684 = fract(r * 191.6999969482421875) > (1.0 - (_74.uLights * (shop ? 0.949999988079071044921875 : 0.4000000059604644775390625)));
        }
        else
        {
            _1684 = _1669;
        }
        if (_1684)
        {
            glow += ((((room * clear) * select(float3(1.0, 0.660000026226043701171875, 0.36000001430511474609375), float3(0.800000011920928955078125, 0.89999997615814208984375, 1.0), bool3(r > 0.800000011920928955078125))) * smoothstep(0.0, 0.300000011920928955078125, _74.uLights)) * (shop ? 3.599999904632568359375 : 2.5));
        }
        float3 _1716;
        if (m == 1)
        {
            _1716 = c * 0.1599999964237213134765625;
        }
        else
        {
            _1716 = float3(0.01200000010430812835693359375);
        }
        add = mix((room * ((float3(_74.uAmb) * 0.2199999988079071044921875) + float3(0.0199999995529651641845703125))) + (_1716 * (float3(_74.uAmb) + (_74.uSunCol * 0.20000000298023223876953125))), mir, float3(fast::min(fr, 0.920000016689300537109375))) * clear;
        if (q > 0.949999988079071044921875)
        {
            add += (((_74.uSunCol * powr(q, 220.0)) * 3.0) * clear);
        }
        float3 _1758;
        if (m == 1)
        {
            _1758 = (in.vC * 0.439999997615814208984375) + float3(0.02999999932944774627685546875);
        }
        else
        {
            _1758 = select(float3(0.100000001490116119384765625, 0.09600000083446502685546875, 0.087999999523162841796875), float3(0.37999999523162841796875, 0.37000000476837158203125, 0.3400000035762786865234375), bool3(fract(seed * 0.37000000476837158203125) > 0.5));
        }
        c = mix(c, _1758, float3(bar));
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
    float _1822;
    if (nl > 0.001000000047497451305389404296875)
    {
        float3 param_46 = in.vP;
        float3 param_47 = fast::normalize(in.vN);
        _1822 = shade(param_46, param_47, _74, uFarT);
    }
    else
    {
        _1822 = 0.0;
    }
    float sh = _1822;
    float3 amb = mix(((_74.uHor * 0.300000011920928955078125) + (float3(_74.uAmb) * 0.300000011920928955078125)) + (_74.uSunCol * 0.04500000178813934326171875), float3(_74.uAmb), float3((n.y * 0.5) + 0.5)) * ao;
    amb *= fast::max(1.0 + (1.10000002384185791015625 * dot(n - n0, fast::normalize(float3(_74.uSun.x, 0.25, _74.uSun.z)))), 0.300000011920928955078125);
    float3 col = c * (((_74.uSunCol * nl) * sh) + amb);
    col = (col * lit_) + (add * (0.3499999940395355224609375 + (0.64999997615814208984375 * fast::max(sh, 0.550000011920928955078125))));
    refl = (1.0 - lit_) * (0.20000000298023223876953125 + (0.699999988079071044921875 * powr(1.0 - fast::max(dot(-v, fast::normalize(in.vN)), 0.0), 2.0)));
    bool _1907 = _74.uLights > 0.00999999977648258209228515625;
    bool _1913;
    if (_1907)
    {
        _1913 = in.vP.y < 14.0;
    }
    else
    {
        _1913 = _1907;
    }
    if (_1913 && (m != 8))
    {
        float2 b_1 = (fract((in.vP.xz / float2(84.0)) + float2(0.5)) - float2(0.5)) * 84.0;
        float2 e = abs(abs(b_1) - float2(11.0));
        float lp = exp((-fast::min(e.x, e.y)) * 0.20000000298023223876953125) * exp((-in.vP.y) * 0.20000000298023223876953125);
        float _1959;
        if (e.x < e.y)
        {
            _1959 = in.vP.z;
        }
        else
        {
            _1959 = in.vP.x;
        }
        float spot = 0.449999988079071044921875 + (0.550000011920928955078125 * smoothstep(0.89999997615814208984375, 0.100000001490116119384765625, abs(fract((_1959 / 28.0) + 0.1500000059604644775390625) - 0.5) * 2.0));
        col += (((((c * float3(1.0, 0.63999998569488525390625, 0.3400000035762786865234375)) * lp) * spot) * _74.uLights) * 1.5);
    }
    col += glow;
    float3 param_48 = col;
    float3 param_49 = in.vP;
    float3 param_50 = fogit(param_48, param_49, _74);
    float4 _2004 = tone(param_50, _74);
    out.o = _2004;
    out.o.w = refl;
    return out;
}


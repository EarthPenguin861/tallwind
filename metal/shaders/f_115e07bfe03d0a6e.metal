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

struct f_115e07bfe03d0a6e_out
{
    float4 o [[color(0)]];
};

struct f_115e07bfe03d0a6e_in
{
    float3 vP [[user(locn0)]];
    float3 vN [[user(locn1)]];
    float3 vC [[user(locn2)]];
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
    float4 _706 = twin(param, param_1, param_2, param_3);
    float w = param_3;
    float4 q = _706;
    if (w < 0.0040000001899898052215576171875)
    {
        float3 _722 = float3(q.xy, l);
        float4 _724 = uSurf.sample(uSurfSmplr, _722.xy, uint(rint(_722.z)));
        return _724;
    }
    if (w > 0.995999991893768310546875)
    {
        float3 _738 = float3(q.zw, l);
        float4 _740 = uSurf.sample(uSurfSmplr, _738.xy, uint(rint(_738.z)));
        return _740;
    }
    float3 _749 = float3(q.xy, l);
    float3 _757 = float3(q.zw, l);
    return mix(uSurf.sample(uSurfSmplr, _749.xy, uint(rint(_749.z))), uSurf.sample(uSurfSmplr, _757.xy, uint(rint(_757.z))), float4(w));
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
    float4 _799 = twin(param, param_1, param_2, param_3);
    float w = param_3;
    float4 q = _799;
    float3 t;
    if (w < 0.0040000001899898052215576171875)
    {
        float3 _813 = float3(q.xy, l);
        t = uNrm.sample(uNrmSmplr, _813.xy, uint(rint(_813.z))).xyz;
    }
    else
    {
        if (w > 0.995999991893768310546875)
        {
            float3 _827 = float3(q.zw, l);
            t = uNrm.sample(uNrmSmplr, _827.xy, uint(rint(_827.z))).xyz;
        }
        else
        {
            float3 _837 = float3(q.xy, l);
            float3 _846 = float3(q.zw, l);
            t = mix(uNrm.sample(uNrmSmplr, _837.xy, uint(rint(_837.z))).xyz, uNrm.sample(uNrmSmplr, _846.xy, uint(rint(_846.z))).xyz, float3(w));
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
float shade(thread const float3& p, thread const float3& n, constant U& _65, depth2d<float> uFarT, texture2d<float> uNearD, sampler uNearDSmplr, depth2d<float> uNearT)
{
    float3 q = ((_65.uNear * float4(p + (n * 0.04500000178813934326171875), 1.0)).xyz * 0.5) + float3(0.5);
    float2 e = abs(q.xy - float2(0.5));
    float m = fast::max(e.x, e.y);
    float f = 1.0;
    if (m > 0.4199999868869781494140625)
    {
        float3 r = ((_65.uFar * float4(p + (n * 0.699999988079071044921875), 1.0)).xyz * 0.5) + float3(0.5);
        float3 _141 = float3(r.xy, r.z - 0.000600000028498470783233642578125);
        f = uFarT.sample_compare(uFarTSmplr, _141.xy, _141.z);
    }
    if (m < 0.5)
    {
        float k = 1.0;
        float2 o = float2(0.054999999701976776123046875, 0.0320000015199184417724609375) / float2(_65.uPen.y);
        if (m < 0.36000001430511474609375)
        {
            float s = 0.0;
            float c = 0.0;
            float2 g = float2(0.20999999344348907470703125, 0.12999999523162841796875) / float2(_65.uPen.y);
            float2 _197;
            for (int i = 0; i < 4; i++)
            {
                if (i < 2)
                {
                    _197 = g;
                }
                else
                {
                    _197 = float2(-g.y, g.x);
                }
                float z = uNearD.sample(uNearDSmplr, (q.xy + (_197 * ((float(i & 1) * 2.0) - 1.0)))).x;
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
                bool _242 = c > 3.5;
                bool _260;
                if (_242)
                {
                    float3 _255 = float3(q.xy, q.z - 0.001599999959580600261688232421875);
                    _260 = uNearT.sample_compare(uNearTSmplr, _255.xy, _255.z) < 0.00999999977648258209228515625;
                }
                else
                {
                    _260 = _242;
                }
                if (_260)
                {
                    k = 0.0;
                }
                else
                {
                    float w = fast::clamp(((q.z - (s / c)) * _65.uPen.x) * 0.034000001847743988037109375, 0.02999999932944774627685546875, 0.3400000035762786865234375) / _65.uPen.y;
                    float b = 0.000899999984540045261383056640625 + ((w * _65.uPen.y) * 0.0010999999940395355224609375);
                    float3 _300 = float3(q.xy, q.z - b);
                    k = uNearT.sample_compare(uNearTSmplr, _300.xy, _300.z) * 0.1599999964237213134765625;
                    float2 e1 = float2(0.829999983310699462890625, 0.550000011920928955078125) * w;
                    float2 e2 = float2(-0.3400000035762786865234375, 0.519999980926513671875) * w;
                    float3 _332 = float3(q.xy + e1, q.z - b);
                    float3 _346 = float3(q.xy - e1, q.z - b);
                    float3 _361 = float3(q.xy + e2, q.z - b);
                    float3 _376 = float3(q.xy - e2, q.z - b);
                    k = (k * 1.25) + (0.20000000298023223876953125 * (((uNearT.sample_compare(uNearTSmplr, _332.xy, _332.z) + uNearT.sample_compare(uNearTSmplr, _346.xy, _346.z)) + uNearT.sample_compare(uNearTSmplr, _361.xy, _361.z)) + uNearT.sample_compare(uNearTSmplr, _376.xy, _376.z)));
                }
            }
        }
        else
        {
            float3 _393 = float3(q.xy + o, q.z - 0.000899999984540045261383056640625);
            float3 _406 = float3(q.xy - o, q.z - 0.000899999984540045261383056640625);
            k = (uNearT.sample_compare(uNearTSmplr, _393.xy, _393.z) + uNearT.sample_compare(uNearTSmplr, _406.xy, _406.z)) * 0.5;
        }
        f = mix(k, f, smoothstep(0.4199999868869781494140625, 0.5, m));
    }
    return f;
}

static inline __attribute__((always_inline))
float3 fogit(thread const float3& c, thread const float3& p, constant U& _65)
{
    float3 v = p - _65.uEye;
    float d = length(v);
    v /= float3(d);
    float f = 1.0 - exp(((-d) * _65.uFog) * exp((-fast::max(p.y, 0.0)) * 0.0040000001899898052215576171875));
    float s = fast::max(dot(v, _65.uSun), 0.0);
    return mix(c, (_65.uHor * 0.920000016689300537109375) + (_65.uSunCol * (((0.119999997317790985107421875 * s) * s) * s)), float3(f));
}

static inline __attribute__((always_inline))
float4 tone(thread float3& c, constant U& _65)
{
    c *= _65.uExp;
    c = (c * ((c * 2.5099999904632568359375) + float3(0.02999999932944774627685546875))) / ((c * ((c * 2.4300000667572021484375) + float3(0.589999973773956298828125))) + float3(0.14000000059604644775390625));
    return float4(sqrt(fast::clamp(c, float3(0.0), float3(1.0))), 0.0);
}

fragment f_115e07bfe03d0a6e_out f_115e07bfe03d0a6e(f_115e07bfe03d0a6e_in in [[stage_in]], constant U& _65 [[buffer(0)]], depth2d<float> uFarT [[texture(0)]], depth2d<float> uNearT [[texture(1)]], texture2d<float> uNearD [[texture(2)]], texture2d<float> uNoise [[texture(3)]], texture2d_array<float> uSurf [[texture(4)]], texture2d_array<float> uNrm [[texture(5)]], texture3d<float> uGrain [[texture(6)]], sampler uNearDSmplr [[sampler(2)]], sampler uNoiseSmplr [[sampler(3)]], sampler uSurfSmplr [[sampler(4)]], sampler uNrmSmplr [[sampler(5)]], sampler uGrainSmplr [[sampler(6)]], float4 gl_FragCoord [[position]])
{
    f_115e07bfe03d0a6e_out out = {};
    float3 n = fast::normalize(in.vN);
    float3 c = in.vC;
    float3 v = in.vP - _65.uEye;
    float dist = length(v);
    v /= float3(dist);
    int m = in.vM.x;
    float3 glow = float3(0.0);
    float3 add = float3(0.0);
    float3 bump = float3(0.0);
    float ao = 1.0;
    float gloss = 0.100000001490116119384765625;
    float lit_ = 1.0;
    float2 _918;
    float2 iw;
    if (abs(n.y) > 0.5)
    {
        _918 = in.vP.xz;
    }
    else
    {
        float _928;
        if (abs(n.x) > 0.5)
        {
            _928 = in.vP.z + (in.vP.x * 0.37000000476837158203125);
        }
        else
        {
            _928 = in.vP.x + (in.vP.z * 0.37000000476837158203125);
        }
        _918 = float2(_928, in.vP.y);
    }
    float2 at = _918;
    float2 param = at;
    float2 big = patches(param, uNoise, uNoiseSmplr);
    float grime = fast::clamp(big.x + 0.5, 0.0, 1.0);
    float2 param_1 = at;
    float gr = fine(param_1, uNoise, uNoiseSmplr, gl_FragCoord);
    if (m == 5)
    {
        float2 q = in.vP.xz / float2(84.0);
        float2 d = (fract(q + float2(0.5)) - float2(0.5)) * 84.0;
        float2 ad = abs(d);
        float fw = fast::max(dist * 0.00120000005699694156646728515625, 0.0199999995529651641845703125);
        bool out_ = fast::max(abs(in.vP.x), abs(in.vP.z)) > 516.0;
        float2 param_2 = in.vP.xz * 0.1550000011920928955078125;
        float param_3 = 2.0;
        float param_4 = big.y + 0.5;
        float4 tx = surf(param_2, param_3, param_4, uSurf, uSurfSmplr);
        float wear = uNoise.sample(uNoiseSmplr, (in.vP.xz * 0.10999999940395355224609375)).x;
        c = (float3(0.14499999582767486572265625, 0.14300000667572021484375, 0.14200000464916229248046875) * (0.3499999940395355224609375 + (1.35000002384185791015625 * tx.x))) * (0.7799999713897705078125 + (0.439999997615814208984375 * grime));
        gloss = tx.w;
        float2 param_5 = in.vP.xz * 0.1550000011920928955078125;
        float param_6 = 1.0;
        float2 param_7 = big;
        float3 r_ = relief(param_5, param_6, param_7, gl_FragCoord, uNrm, uNrmSmplr);
        bump = float3(r_.x, 0.0, r_.y);
        if (!out_)
        {
            float inter = step(ad.x, 11.0) * step(ad.y, 11.0);
            float3 paint = float3(0.579999983310699462890625, 0.569999992847442626953125, 0.5299999713897705078125);
            float vis = 1.0 - smoothstep(160.0, 320.0, dist);
            float _1087;
            float _1099;
            float _1111;
            for (int i = 0; i < 2; i++)
            {
                if (i == 0)
                {
                    _1087 = ad.x;
                }
                else
                {
                    _1087 = ad.y;
                }
                float a = _1087;
                if (i == 0)
                {
                    _1099 = ad.y;
                }
                else
                {
                    _1099 = ad.x;
                }
                float b = _1099;
                if (i == 0)
                {
                    _1111 = in.vP.z;
                }
                else
                {
                    _1111 = in.vP.x;
                }
                float l = _1111;
                if ((a < 11.0) && (inter < 0.5))
                {
                    c *= (1.0 - ((0.1599999964237213134765625 * (smoothstep(0.89999997615814208984375, 0.20000000298023223876953125, abs(a - 1.25)) + smoothstep(0.89999997615814208984375, 0.20000000298023223876953125, abs(a - 2.900000095367431640625)))) * step(a, 3.7000000476837158203125)));
                    float dash = smoothstep(0.4799999892711639404296875, 0.519999980926513671875, abs(fract(l / 6.0) - 0.5) * 2.0);
                    float s = (1.0 - smoothstep(0.070000000298023223876953125, 0.070000000298023223876953125 + fw, abs(a - 3.7000000476837158203125))) * dash;
                    s = fast::max(s, (1.0 - smoothstep(0.0599999986588954925537109375, 0.0599999986588954925537109375 + fw, abs(a - 0.1599999964237213134765625))) * 1.0);
                    float cw = (step(b, 16.0) * step(12.19999980926513671875, b)) * smoothstep(0.20000000298023223876953125, 0.300000011920928955078125, abs(fract(a / 1.2999999523162841796875) - 0.5));
                    cw *= step(a, 7.599999904632568359375);
                    s = fast::max(s, cw);
                    float3 pc = select(paint, float3(0.550000011920928955078125, 0.36000001430511474609375, 0.07999999821186065673828125), bool3((a < 0.4000000059604644775390625) && (cw < 0.5)));
                    c = mix(c, pc * (0.550000011920928955078125 + (0.60000002384185791015625 * tx.x)), float3((s * vis) * smoothstep(0.2199999988079071044921875, 0.550000011920928955078125, wear + 0.119999997317790985107421875)));
                    c *= (1.0 - (0.300000011920928955078125 * smoothstep(9.6000003814697265625, 11.0, a)));
                }
            }
            float2 mh = abs(fract((in.vP.xz / float2(21.0, 28.0)) + float2(0.25)) - float2(0.5)) * float2(21.0, 28.0);
            float md = length(mh);
            c = mix(c, float3(0.054999999701976776123046875) * (1.0 + (0.5 * step(0.5, fract(precise::atan2(mh.x, mh.y) * 3.0)))), float3((1.0 - smoothstep(0.4000000059604644775390625, 0.4000000059604644775390625 + fw, md)) * vis));
        }
        else
        {
            c = (float3(0.300000011920928955078125, 0.2849999964237213134765625, 0.2599999904632568359375) * (0.449999988079071044921875 + (1.10000002384185791015625 * tx.x))) * (0.800000011920928955078125 + (0.300000011920928955078125 * grime));
        }
        c *= mix(0.3400000035762786865234375, 1.0, r_.z);
        gloss *= r_.z;
        ao = 0.89999997615814208984375;
    }
    else
    {
        if (m == 6)
        {
            float2 param_8 = in.vP.xz * 0.2800000011920928955078125;
            float param_9 = 4.0;
            float param_10 = big.y + 0.5;
            float4 tx_1 = surf(param_8, param_9, param_10, uSurf, uSurfSmplr);
            c = (mix(c, float3(dot(c, float3(0.3300000131130218505859375))), float3(0.300000011920928955078125)) * (0.319999992847442626953125 + (1.2200000286102294921875 * tx_1.x))) * (0.660000026226043701171875 + (0.439999997615814208984375 * grime));
            c *= mix(0.7400000095367431640625, 1.03999996185302734375, smoothstep(0.36000001430511474609375, 0.60000002384185791015625, uNoise.sample(uNoiseSmplr, (in.vP.xz * 0.0130000002682209014892578125)).y));
            float2 sm = abs(fract(in.vP.xz / float2(7.0, 3.599999904632568359375)) - float2(0.5));
            c *= (1.0 - ((0.180000007152557373046875 * smoothstep(0.48500001430511474609375, 0.4970000088214874267578125, fast::max(sm.x, sm.y))) * (1.0 - smoothstep(40.0, 90.0, dist))));
            float2 param_11 = in.vP.xz * 0.14900000393390655517578125;
            float param_12 = 0.0;
            float2 param_13 = big;
            float3 r_1 = relief(param_11, param_12, param_13, gl_FragCoord, uNrm, uNrmSmplr);
            c *= mix(0.550000011920928955078125, 1.0, r_1.z);
            bump = float3(r_1.x, 0.0, r_1.y) * 0.800000011920928955078125;
        }
        else
        {
            if (m == 9)
            {
                float2 param_14 = in.vP.xz * 0.166999995708465576171875;
                float param_15 = 3.0;
                float param_16 = big.y + 0.5;
                float4 tx_2 = surf(param_14, param_15, param_16, uSurf, uSurfSmplr);
                c = (mix(c, float3(0.3400000035762786865234375, 0.3300000131130218505859375, 0.310000002384185791015625), float3(0.550000011920928955078125)) * (0.300000011920928955078125 + (1.32000005245208740234375 * tx_2.x))) * (0.819999992847442626953125 + (0.319999992847442626953125 * grime));
                ao = 0.939999997615814208984375;
                gloss = tx_2.w;
                float2 param_17 = in.vP.xz * 0.166999995708465576171875;
                float param_18 = 0.0;
                float2 param_19 = big;
                float3 r_2 = relief(param_17, param_18, param_19, gl_FragCoord, uNrm, uNrmSmplr);
                c *= mix(0.519999980926513671875, 1.0, r_2.z);
                bump = float3(r_2.x, 0.0, r_2.y) * 0.75;
            }
            else
            {
                if (m == 7)
                {
                    float2 param_20 = in.vP.xz * 0.2700000107288360595703125;
                    float param_21 = 5.0;
                    float param_22 = big.y + 0.5;
                    float4 tx_3 = surf(param_20, param_21, param_22, uSurf, uSurfSmplr);
                    c = mix(float3(0.085000000894069671630859375, 0.13500000536441802978515625, 0.039999999105930328369140625), float3(0.17000000178813934326171875, 0.16500000655651092529296875, 0.061999998986721038818359375), float3((tx_3.z * 0.699999988079071044921875) + (grime * 0.25))) * (0.4000000059604644775390625 + (1.35000002384185791015625 * tx_3.x));
                }
                else
                {
                    if (m == 10)
                    {
                        float3 a_1 = uGrain.sample(uGrainSmplr, (in.vP * 0.1599999964237213134765625)).xyz;
                        float3 b_1 = uGrain.sample(uGrainSmplr, ((in.vP * 0.4699999988079071044921875) + float3(0.300000011920928955078125))).xyz;
                        float k = fast::clamp(((a_1.y * 0.5) + (b_1.y * 0.699999988079071044921875)) - 0.100000001490116119384765625, 0.0, 1.0);
                        c *= (0.300000011920928955078125 + (1.4500000476837158203125 * k));
                        c = mix(c, c * float3(1.35000002384185791015625, 1.14999997615814208984375, 0.60000002384185791015625), float3(b_1.z * 0.3499999940395355224609375));
                        ao = 0.3499999940395355224609375 + (0.800000011920928955078125 * k);
                        n = fast::normalize(n + ((float3(a_1.z, b_1.z, b_1.y) - float3(0.5)) * 1.2000000476837158203125));
                    }
                    else
                    {
                        if (m == 8)
                        {
                            glow = (c * _65.uLights) * 2.599999904632568359375;
                        }
                        else
                        {
                            float2 _1584;
                            if (abs(n.y) > 0.5)
                            {
                                _1584 = in.vP.xz;
                            }
                            else
                            {
                                float _1594;
                                if (abs(n.x) > 0.5)
                                {
                                    _1594 = in.vP.z;
                                }
                                else
                                {
                                    _1594 = in.vP.x;
                                }
                                _1584 = float2(_1594, in.vP.y);
                            }
                            float2 st = _1584;
                            float2 param_23 = st * 0.20999999344348907470703125;
                            float param_24 = 1.0;
                            float param_25 = big.y + 0.5;
                            float4 tx_4 = surf(param_23, param_24, param_25, uSurf, uSurfSmplr);
                            float streak = uNoise.sample(uNoiseSmplr, float2((st.x + (st.y * 0.0)) * 0.17000000178813934326171875, in.vP.y * 0.0199999995529651641845703125)).y;
                            c *= ((0.449999988079071044921875 + (1.08000004291534423828125 * tx_4.x)) * (0.800000011920928955078125 + (0.36000001430511474609375 * grime)));
                            if (abs(n.y) < 0.5)
                            {
                                c *= (1.0 - (0.2599999904632568359375 * smoothstep(0.5, 0.800000011920928955078125, streak)));
                            }
                            gloss = 0.1599999964237213134765625;
                            float2 param_26 = st * 0.20999999344348907470703125;
                            float param_27 = 0.0;
                            float2 param_28 = big;
                            float3 r_3 = relief(param_26, param_27, param_28, gl_FragCoord, uNrm, uNrmSmplr);
                            c *= mix(0.4199999868869781494140625, 1.0, r_3.z);
                            float3 _1672;
                            if (abs(n.y) > 0.5)
                            {
                                _1672 = float3(r_3.x, 0.0, r_3.y);
                            }
                            else
                            {
                                float3 _1685;
                                if (abs(n.x) > 0.5)
                                {
                                    _1685 = float3(0.0, r_3.y, r_3.x);
                                }
                                else
                                {
                                    _1685 = float3(r_3.xy, 0.0);
                                }
                                _1672 = _1685;
                            }
                            bump = _1672 * 0.89999997615814208984375;
                        }
                    }
                }
            }
        }
    }
    if ((m != 8) && (m != 10))
    {
        float3 param_29 = c;
        float2 param_30 = big;
        float param_31 = gr * 1.7000000476837158203125;
        float param_32 = (m == 5) ? 0.60000002384185791015625 : 0.75;
        c = mottle(param_29, param_30, param_31, param_32);
    }
    float refl = 0.0;
    float3 n0 = n;
    n = fast::normalize(n + (bump * lit_));
    float d_ = dot(n, _65.uSun);
    float nl = fast::max(d_, 0.0);
    if (m == 10)
    {
        nl = (nl * 0.64999997615814208984375) + 0.2800000011920928955078125;
    }
    float _1751;
    if (nl > 0.001000000047497451305389404296875)
    {
        float3 param_33 = in.vP;
        float3 param_34 = fast::normalize(in.vN);
        _1751 = shade(param_33, param_34, _65, uFarT, uNearD, uNearDSmplr, uNearT);
    }
    else
    {
        _1751 = 0.0;
    }
    float sh = _1751;
    float3 amb = mix(((_65.uHor * 0.300000011920928955078125) + (float3(_65.uAmb) * 0.300000011920928955078125)) + (_65.uSunCol * 0.04500000178813934326171875), float3(_65.uAmb), float3((n.y * 0.5) + 0.5)) * ao;
    amb *= fast::max(1.0 + (1.10000002384185791015625 * dot(n - n0, fast::normalize(float3(_65.uSun.x, 0.25, _65.uSun.z)))), 0.300000011920928955078125);
    float3 col = c * (((_65.uSunCol * nl) * sh) + amb);
    if ((m == 5) || (m == 9))
    {
        float fr = powr(1.0 - fast::max(dot(-v, fast::normalize(in.vN)), 0.0), 3.0);
        float wet = smoothstep((_65.uLights > 0.00999999977648258209228515625) ? 0.5 : 0.60000002384185791015625, (_65.uLights > 0.00999999977648258209228515625) ? 0.62000000476837158203125 : 0.680000007152557373046875, uNoise.sample(uNoiseSmplr, (in.vP.xz * 0.0309999994933605194091796875)).y) * ((m == 5) ? 1.0 : 0.60000002384185791015625);
        c *= (1.0 - (0.449999988079071044921875 * wet));
        col *= (1.0 - (0.3499999940395355224609375 * wet));
        refl = (wet * (0.1599999964237213134765625 + (0.63999998569488525390625 * fr))) + ((gloss * fr) * 0.25);
        if (wet > 0.00999999977648258209228515625)
        {
            col += ((mix(_65.uHor, _65.uZen, float3(0.4000000059604644775390625)) * wet) * (0.02999999932944774627685546875 + (0.300000011920928955078125 * fr)));
        }
    }
    else
    {
        if (((m != 8) && (m != 7)) && (m != 10))
        {
            refl = (gloss * 0.119999997317790985107421875) * powr(1.0 - fast::max(dot(-v, fast::normalize(in.vN)), 0.0), 3.0);
        }
    }
    float3 hv = fast::normalize(_65.uSun - v);
    float sp = fast::max(dot(n, hv), 0.0);
    sp *= sp;
    sp *= sp;
    sp *= sp;
    col += ((((((_65.uSunCol * sh) * sp) * sp) * sp) * gloss) * 0.3499999940395355224609375);
    bool _1947 = _65.uLights > 0.00999999977648258209228515625;
    bool _1954;
    if (_1947)
    {
        _1954 = in.vP.y < 14.0;
    }
    else
    {
        _1954 = _1947;
    }
    if (_1954 && (m != 8))
    {
        float2 b_2 = (fract((in.vP.xz / float2(84.0)) + float2(0.5)) - float2(0.5)) * 84.0;
        float2 e = abs(abs(b_2) - float2(11.0));
        float lp = exp((-fast::min(e.x, e.y)) * 0.20000000298023223876953125) * exp((-in.vP.y) * 0.20000000298023223876953125);
        float _1998;
        if (e.x < e.y)
        {
            _1998 = in.vP.z;
        }
        else
        {
            _1998 = in.vP.x;
        }
        float spot = 0.449999988079071044921875 + (0.550000011920928955078125 * smoothstep(0.89999997615814208984375, 0.100000001490116119384765625, abs(fract((_1998 / 28.0) + 0.1500000059604644775390625) - 0.5) * 2.0));
        col += (((((c * float3(1.0, 0.63999998569488525390625, 0.3400000035762786865234375)) * lp) * spot) * _65.uLights) * 1.5);
    }
    col += glow;
    float3 param_35 = col;
    float3 param_36 = in.vP;
    float3 param_37 = fogit(param_35, param_36, _65);
    float4 _2042 = tone(param_37, _65);
    out.o = _2042;
    out.o.w = refl;
    return out;
}


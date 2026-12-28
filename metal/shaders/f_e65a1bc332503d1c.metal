#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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
    float3 uF;
    float3 uR;
    float3 uU;
    float2 uTan;
};

struct f_e65a1bc332503d1c_out
{
    float4 o [[color(0)]];
};

struct f_e65a1bc332503d1c_in
{
    float2 vUv [[user(locn0)]];
};

static inline __attribute__((always_inline))
float3 skyc(thread const float3& d, constant U& _36)
{
    float h = fast::max(d.y, 0.0);
    float3 c = mix(_36.uHor, _36.uZen, float3(1.0 - exp((-h) * 3.400000095367431640625)));
    float s = fast::max(dot(d, _36.uSun), 0.0);
    return c + (_36.uSunCol * ((powr(s, 5.0) * 0.070000000298023223876953125) + (powr(s, 48.0) * 0.1599999964237213134765625)));
}

static inline __attribute__((always_inline))
float h21(thread float2& p)
{
    p = fract(p * float2(0.103100001811981201171875, 0.112999998033046722412109375));
    p += float2(dot(p, p.yx + float2(33.3300018310546875)));
    return fract((p.x + p.y) * p.x);
}

static inline __attribute__((always_inline))
float4 tone(thread float3& c, constant U& _36)
{
    c *= _36.uExp;
    c = (c * ((c * 2.5099999904632568359375) + float3(0.02999999932944774627685546875))) / ((c * ((c * 2.4300000667572021484375) + float3(0.589999973773956298828125))) + float3(0.14000000059604644775390625));
    return float4(sqrt(fast::clamp(c, float3(0.0), float3(1.0))), 0.0);
}

fragment f_e65a1bc332503d1c_out f_e65a1bc332503d1c(f_e65a1bc332503d1c_in in [[stage_in]], constant U& _36 [[buffer(0)]], texture2d<float> uNoise [[texture(3)]], sampler uNoiseSmplr [[sampler(3)]], float4 gl_FragCoord [[position]])
{
    f_e65a1bc332503d1c_out out = {};
    float2 p = (in.vUv * 2.0) - float2(1.0);
    float3 d = fast::normalize((_36.uF + ((_36.uR * p.x) * _36.uTan.x)) + ((_36.uU * p.y) * _36.uTan.y));
    float3 param = d;
    float3 c = skyc(param, _36);
    float s = dot(d, _36.uSun);
    c += (((_36.uSunCol * 4.0) * smoothstep(0.99954998493194580078125, 0.999800026416778564453125, s)) + ((_36.uSunCol * 0.3499999940395355224609375) * powr(fast::max(s, 0.0), 420.0)));
    if (d.y > 0.00999999977648258209228515625)
    {
        float2 q = d.xz / float2(d.y + 0.20000000298023223876953125);
        float2 dr = float2(_36.uClock * 0.00069999997504055500030517578125, _36.uClock * 0.0003000000142492353916168212890625);
        float n = ((uNoise.sample(uNoiseSmplr, ((q * 0.034000001847743988037109375) + dr)).x * 0.60000002384185791015625) + (uNoise.sample(uNoiseSmplr, ((q * 0.0949999988079071044921875) - (dr * 0.60000002384185791015625))).y * 0.2700000107288360595703125)) + (uNoise.sample(uNoiseSmplr, ((q * 0.310000002384185791015625) + (dr * 0.4000000059604644775390625))).x * 0.12999999523162841796875);
        float n2 = (uNoise.sample(uNoiseSmplr, (((q + (_36.uSun.xz * 0.550000011920928955078125)) * 0.034000001847743988037109375) + dr)).x * 0.62000000476837158203125) + (uNoise.sample(uNoiseSmplr, (((q + (_36.uSun.xz * 0.3499999940395355224609375)) * 0.0949999988079071044921875) - (dr * 0.60000002384185791015625))).y * 0.37999999523162841796875);
        float e = smoothstep(0.014999999664723873138427734375, 0.2199999988079071044921875, d.y);
        float cl = smoothstep(0.5, 0.7200000286102294921875, n);
        float thick = smoothstep(0.519999980926513671875, 0.86000001430511474609375, n);
        float inner = fast::clamp(0.5 + ((n - n2) * 2.599999904632568359375), 0.0, 1.0);
        float3 shadeC = (float3(_36.uAmb) * 0.62000000476837158203125) + (_36.uHor * 0.300000011920928955078125);
        float3 lit = ((float3(_36.uAmb) * 0.550000011920928955078125) + (_36.uSunCol * 0.4199999868869781494140625)) + (_36.uHor * 0.1500000059604644775390625);
        float3 cc = mix(shadeC, lit, float3(inner * (1.0 - (0.449999988079071044921875 * thick))));
        cc += (((_36.uSunCol * 0.300000011920928955078125) * powr(fast::max(s, 0.0), 14.0)) * (1.0 - thick));
        c = mix(c, cc, float3((cl * e) * 0.920000016689300537109375));
        float ci = uNoise.sample(uNoiseSmplr, ((q * float2(0.0500000007450580596923828125, 0.01200000010430812835693359375)) + (dr * 1.60000002384185791015625))).y;
        c = mix(c, lit, float3(((smoothstep(0.560000002384185791015625, 0.89999997615814208984375, ci) * 0.20000000298023223876953125) * e) * (1.0 - cl)));
        if (_36.uLights > 0.60000002384185791015625)
        {
            float2 g = floor((d.xz / float2(d.y + 0.4000000059604644775390625)) * 160.0);
            float2 param_1 = g;
            float _437 = h21(param_1);
            float st = step(0.9965000152587890625, _437);
            c += ((((float3(0.699999988079071044921875, 0.800000011920928955078125, 1.0) * st) * (1.0 - cl)) * (_36.uLights - 0.60000002384185791015625)) * 1.2999999523162841796875);
        }
    }
    float3 param_2 = c;
    float4 _459 = tone(param_2, _36);
    out.o = _459;
    float2 param_3 = gl_FragCoord.xy;
    float _465 = h21(param_3);
    float4 _469 = out.o;
    float3 _472 = _469.xyz + float3((_465 - 0.5) * 0.007000000216066837310791015625);
    out.o.x = _472.x;
    out.o.y = _472.y;
    out.o.z = _472.z;
    return out;
}


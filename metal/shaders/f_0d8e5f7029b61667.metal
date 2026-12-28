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
};

struct f_0d8e5f7029b61667_out
{
    float4 o [[color(0)]];
};

struct f_0d8e5f7029b61667_in
{
    float3 vP [[user(locn0)]];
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
float3 fogit(thread const float3& c, thread const float3& p, constant U& _36)
{
    float3 v = p - _36.uEye;
    float d = length(v);
    v /= float3(d);
    float f = 1.0 - exp(((-d) * _36.uFog) * exp((-fast::max(p.y, 0.0)) * 0.0040000001899898052215576171875));
    float s = fast::max(dot(v, _36.uSun), 0.0);
    return mix(c, (_36.uHor * 0.920000016689300537109375) + (_36.uSunCol * (((0.119999997317790985107421875 * s) * s) * s)), float3(f));
}

static inline __attribute__((always_inline))
float4 tone(thread float3& c, constant U& _36)
{
    c *= _36.uExp;
    c = (c * ((c * 2.5099999904632568359375) + float3(0.02999999932944774627685546875))) / ((c * ((c * 2.4300000667572021484375) + float3(0.589999973773956298828125))) + float3(0.14000000059604644775390625));
    return float4(sqrt(fast::clamp(c, float3(0.0), float3(1.0))), 0.0);
}

fragment f_0d8e5f7029b61667_out f_0d8e5f7029b61667(f_0d8e5f7029b61667_in in [[stage_in]], constant U& _36 [[buffer(0)]], texture2d<float> uNoise [[texture(3)]], sampler uNoiseSmplr [[sampler(3)]])
{
    f_0d8e5f7029b61667_out out = {};
    float3 v = in.vP - _36.uEye;
    float d = length(v);
    v /= float3(d);
    float t = _36.uClock;
    float2 a = uNoise.sample(uNoiseSmplr, ((in.vP.xz * 0.012500000186264514923095703125) + float2(t * 0.00999999977648258209228515625))).xy - float2(0.5);
    float2 b = uNoise.sample(uNoiseSmplr, ((in.vP.zx * 0.05099999904632568359375) - float2(t * 0.017999999225139617919921875))).xy - float2(0.5);
    float2 e = uNoise.sample(uNoiseSmplr, ((in.vP.xz * 0.189999997615814208984375) + float2(t * 0.02999999932944774627685546875))).xy - float2(0.5);
    float near = 1.0 - smoothstep(60.0, 700.0, d);
    float2 w = ((a * 0.12999999523162841796875) + ((b * 0.2199999988079071044921875) * near)) + (((e * 0.1599999964237213134765625) * near) * near);
    float3 n = fast::normalize(float3(w.x, 1.0, w.y));
    float f = 0.02999999932944774627685546875 + (0.9700000286102294921875 * powr(1.0 - fast::max(dot(-v, n), 0.0), 5.0));
    float3 r = reflect(v, n);
    r.y = abs(r.y);
    float3 deep = (float3(0.017999999225139617919921875, 0.0599999986588954925537109375, 0.0719999969005584716796875) * ((float3(_36.uAmb) * 1.60000002384185791015625) + (_36.uSunCol * 0.3499999940395355224609375))) + ((float3(0.0199999995529651641845703125, 0.0599999986588954925537109375, 0.0599999986588954925537109375) * fast::max(w.x, 0.0)) * _36.uSunCol);
    float3 param = r;
    float3 c = mix(deep, skyc(param, _36), float3(fast::clamp(f, 0.0, 0.89999997615814208984375)));
    c += ((_36.uSunCol * powr(fast::max(dot(r, _36.uSun), 0.0), 180.0)) * 2.2000000476837158203125);
    float3 param_1 = c;
    float3 param_2 = in.vP;
    float3 param_3 = fogit(param_1, param_2, _36);
    float4 _349 = tone(param_3, _36);
    out.o = _349;
    return out;
}


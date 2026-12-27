#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float2 uS;
    float2 uTan;
    int uN;
};

struct f_4d4515c02ca1ffff_out
{
    float4 o [[color(0)]];
};

fragment f_4d4515c02ca1ffff_out f_4d4515c02ca1ffff(constant U& _104 [[buffer(0)]], texture2d<float> uD [[texture(0)]], sampler uDSmplr [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    f_4d4515c02ca1ffff_out out = {};
    int2 at = int2(gl_FragCoord.xy) * int2(2);
    int2 size = int2(uD.get_width(), uD.get_height());
    float d = uD.read(uint2(at), 0).x;
    float z = 450.0 / (3000.0 - (d * 2999.85009765625));
    if (z > 170.0)
    {
        out.o = float4(1.0, 0.0, 0.0, 1.0);
        return out;
    }
    int2 c = int2(gl_FragCoord.xy) & int2(3);
    float j = float((((c.x * 4) + c.y) * 7) & 15) / 16.0;
    float R = 0.85000002384185791015625 + (z * 0.01200000010430812835693359375);
    float sum = 0.0;
    float k = (z * z) / 0.1500000059604644775390625;
    float2 r = float2(R) / (_104.uTan * (2.0 * z));
    r *= ((_104.uS * fast::min(1.0, 0.10999999940395355224609375 / r.y)) * float2(size));
    int2 lim = int2(_104.uS * float2(size)) - int2(1);
    for (int i = 0; i < _104.uN; i++)
    {
        float a = (float(i) + j) * 2.618000030517578125;
        float l = ((float(i) + 0.3499999940395355224609375) + (j * 0.60000002384185791015625)) / float(_104.uN);
        l = 0.0599999986588954925537109375 + ((0.939999997615814208984375 * l) * l);
        int2 e = int2(round((float2(cos(a), sin(a)) * r) * l));
        int2 A = at + e;
        int2 B = at - e;
        bool _198 = any(min(A, B) < int2(0));
        bool _208;
        if (!_198)
        {
            _208 = any(max(A, B) > lim);
        }
        else
        {
            _208 = _198;
        }
        if (_208)
        {
            continue;
        }
        float p = (d - uD.read(uint2(A), 0).x) * k;
        float q = (d - uD.read(uint2(B), 0).x) * k;
        float s = R * l;
        float in_ = ((p + q) * 0.5) / s;
        float near = fast::max(p, q) / R;
        sum += (fast::clamp((in_ - 0.070000000298023223876953125) * 1.25, 0.0, 1.0) * (1.0 - smoothstep(0.800000011920928955078125, 1.7000000476837158203125, near)));
    }
    float a_1 = 1.0 - (sum / float(_104.uN));
    a_1 = mix(a_1 * (0.449999988079071044921875 + (0.550000011920928955078125 * a_1)), 1.0, smoothstep(70.0, 165.0, z));
    out.o = float4(a_1, 1.0 / (1.0 + (z * 0.119999997317790985107421875)), 0.0, 1.0);
    return out;
}


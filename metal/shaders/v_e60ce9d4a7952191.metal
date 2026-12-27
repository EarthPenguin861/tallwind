#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float4x4 uVp;
    packed_float3 uEye;
    float uMetalY;
};

struct v_e60ce9d4a7952191_out
{
    float3 vP [[user(locn0)]];
    float4 gl_Position [[position]];
};

static inline __attribute__((always_inline))
void main_(thread uint& gl_VertexID, thread float3& vP, thread float4& gl_Position, constant U& _52)
{
    float2 q = (float2(float(gl_VertexID & 1), float(gl_VertexID >> 1)) * 2.0) - float2(1.0);
    vP = float3(q.x * 3200.0, -2.599999904632568359375, q.y * 3200.0);
    gl_Position = _52.uVp * float4(vP, 1.0);
}

vertex v_e60ce9d4a7952191_out v_e60ce9d4a7952191(constant U& _52 [[buffer(0)]], uint gl_VertexID [[vertex_id]])
{
    v_e60ce9d4a7952191_out out = {};
    main_(gl_VertexID, out.vP, out.gl_Position, _52);
    out.gl_Position.y *= _52.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct U
{
    float uMetalY;
};

struct v_e50832e96df27bd0_out
{
    float2 vUv [[user(locn0)]];
    float4 gl_Position [[position]];
};

static inline __attribute__((always_inline))
void main_(thread float2& vUv, thread uint& gl_VertexID, thread float4& gl_Position)
{
    vUv = float2(float(gl_VertexID & 1), float(gl_VertexID >> 1)) * 2.0;
    gl_Position = float4((vUv * 2.0) - float2(1.0), 1.0, 1.0);
}

vertex v_e50832e96df27bd0_out v_e50832e96df27bd0(constant U& _43 [[buffer(0)]], uint gl_VertexID [[vertex_id]])
{
    v_e50832e96df27bd0_out out = {};
    main_(out.vUv, gl_VertexID, out.gl_Position);
    out.gl_Position.y *= _43.uMetalY;
    out.gl_Position.z = (out.gl_Position.z + out.gl_Position.w) * 0.5;
    return out;
}


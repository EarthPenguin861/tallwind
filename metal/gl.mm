#include "gl.h"
#include <vector>
#include <map>
#include <array>
#include <atomic>
#include <mutex>
#include <algorithm>
#include <unordered_map>
#include <cstring>
#include "table.h"
// Metal differs from OpenGL in three ways that matter here. Pictures are stored top row first, so everything drawn into a texture is
// turned upside down in the vertex shader (uMetalY) and lies in memory exactly as the shaders expect. Depth runs from 0 to 1, which the
// translated shaders take care of. And work is recorded in passes that say up front what is loaded and what is kept.
namespace {
constexpr int FRAMES = 3, SLOTS = 20; // vertex buffers start at slot 20, uniforms are in slot 0
struct Buf { id<MTLBuffer> b; size_t off = 0; };
struct Sampling { GLenum min = GL_LINEAR, mag = GL_LINEAR, wrap = GL_REPEAT; int aniso = 1; };
struct Tex { id<MTLTexture> t; Sampling s; };
struct Attr { bool on = false, norm = false, whole = false; int n = 0; GLenum type = 0; int stride = 0; size_t off = 0; GLuint buf = 0; int div = 0; };
struct Vao { Attr a[8]; GLuint ebo = 0; };
struct Fbo { GLuint color = 0, depth = 0; bool clearC = false, clearD = false, drop = false, begun = false, screen = false; float bg[4] = {}; };
struct Loc { std::string name; int type = 0, count = 0, v = -1, f = -1, unit = 0; };
struct Prog { const MFunc *v = nullptr, *f = nullptr; id<MTLFunction> vf, ff; std::vector<uint8_t> vb, fb; bool vd = true, fd = true; std::vector<Loc> loc; std::unordered_map<std::string, int> at; int flip = -1; struct Use { int at, loc; bool sampler; }; std::vector<Use> tex; }; // slot in the shader, uniform that names its unit
id<MTLDevice> dev; id<MTLLibrary> lib; id<MTLCommandQueue> queue; id<MTLCommandBuffer> cb, last; id<MTLRenderCommandEncoder> enc; dispatch_semaphore_t slots; MTLPixelFormat screenFmt;
id<MTLTexture> (^nextScreen)(void); id<MTLTexture> screenTex; std::atomic<int> errors{0};
std::atomic<double> busy{0}; std::mutex clockLock; double lastEnd = 0; std::vector<MetalLap> passes; // how long the chip worked, by its own clock
std::vector<Buf> bufs(1); std::vector<Tex> texs(1); std::vector<Sampling> samps(1); std::vector<Vao> vaos(1); std::vector<Fbo> fbos(1); std::vector<Prog> progs(1);
GLuint cur = 0, encFbo = 0, prog = 0, vao = 0, arrayBuf = 0, units[16] = {}, unitSamp[16] = {}; int unit = 0;
struct State { bool depthTest = false, depthWrite = true, blend = false, scissor = false, cull = false, offset = false; GLenum depthFunc = GL_LEQUAL, sc = GL_ONE, dc = GL_ZERO, sa = GL_ONE, da = GL_ZERO, front = GL_CCW; float factor = 0, amount = 0; int vp[4] = {}, sr[4] = {}; float bg[4] = {}; } st;
// What the running pass already has, so nothing is set twice.
struct Bound { __unsafe_unretained id pipe, depth, tex[16], samp[16], vb[4]; size_t vo[4]; GLuint prog; int cull, front, offset, vp[4], sr[4]; } has;
struct Ring { std::vector<id<MTLBuffer>> chunk; size_t at = 0, used = 0; } rings[FRAMES]; int frame = 0; constexpr size_t CHUNK = 4 << 20;
void start() { if (cb) return; dispatch_semaphore_wait(slots, DISPATCH_TIME_FOREVER); frame = (frame + 1) % FRAMES; rings[frame].at = rings[frame].used = 0; cb = [queue commandBuffer]; for (Fbo& f : fbos) f.begun = false; screenTex = nil; }
Buf take(size_t n) { // memory for this picture only
    start(); Ring& r = rings[frame]; n = (n + 255) & ~size_t(255);
    if (r.at < r.chunk.size() && r.used + n > r.chunk[r.at].length) { r.at++; r.used = 0; }
    while (r.at < r.chunk.size() && r.chunk[r.at].length < n) r.at++;
    if (r.at >= r.chunk.size()) { r.chunk.push_back([dev newBufferWithLength:std::max(n, CHUNK) options:MTLResourceStorageModeShared]); r.at = r.chunk.size() - 1; r.used = 0; }
    Buf b{r.chunk[r.at], r.used}; r.used += n; return b;
}
void stop() { if (!enc) return; Fbo& f = fbos[encFbo]; if (f.depth) [enc setDepthStoreAction:f.drop ? MTLStoreActionDontCare : MTLStoreActionStore]; f.drop = false; [enc endEncoding]; enc = nil; }
bool begin() { // the pass for the bound framebuffer
    if (enc && encFbo == cur) return true;
    stop(); start(); Fbo& f = fbos[cur]; MTLRenderPassDescriptor* d = [MTLRenderPassDescriptor renderPassDescriptor];
    id<MTLTexture> c = nil; if (f.screen) { if (!screenTex) screenTex = nextScreen ? nextScreen() : nil; c = screenTex; if (!c) return false; } else if (f.color) c = texs[f.color].t;
    if (c) { auto a = d.colorAttachments[0]; a.texture = c; a.loadAction = f.clearC ? MTLLoadActionClear : f.begun ? MTLLoadActionLoad : MTLLoadActionDontCare; a.storeAction = MTLStoreActionStore; a.clearColor = MTLClearColorMake(f.bg[0], f.bg[1], f.bg[2], f.bg[3]); }
    if (f.depth) { auto a = d.depthAttachment; a.texture = texs[f.depth].t; a.loadAction = f.clearD ? MTLLoadActionClear : f.begun ? MTLLoadActionLoad : MTLLoadActionDontCare; a.storeAction = MTLStoreActionUnknown; a.clearDepth = 1; }
    f.clearC = f.clearD = f.drop = false; f.begun = true; encFbo = cur; enc = [cb renderCommandEncoderWithDescriptor:d]; memset((void*)&has, 0, sizeof has); has.cull = has.front = has.offset = -1; has.vp[2] = has.sr[2] = -1; return enc != nil;
}
void settle() { Fbo& f = fbos[cur]; if (f.clearC || f.clearD) begin(); } // a clear that nothing was drawn on still has to happen
double worked(id<MTLCommandBuffer> b) { // milliseconds, not counting what overlaps with the work before it
    std::lock_guard<std::mutex> l(clockLock); const double from = std::max(b.GPUStartTime, lastEnd), ms = std::max(0., b.GPUEndTime - from) * 1000; lastEnd = std::max(lastEnd, b.GPUEndTime); return ms;
}
void send(id<MTLDrawable> d) {
    if (!cb) return; stop(); if (d) [cb presentDrawable:d]; dispatch_semaphore_t s = slots;
    [cb addCompletedHandler:^(id<MTLCommandBuffer> b) { if (b.error) { errors++; NSLog(@"Bug-Man: Metal: %@", b.error); } const double ms = worked(b); if (ms > 0) busy = ms; dispatch_semaphore_signal(s); }];
    [cb commit]; last = cb; cb = nil;
}
MTLBlendFactor factor(GLenum f) { switch (f) { case GL_ZERO: return MTLBlendFactorZero; case GL_SRC_ALPHA: return MTLBlendFactorSourceAlpha; case GL_ONE_MINUS_SRC_ALPHA: return MTLBlendFactorOneMinusSourceAlpha; case GL_DST_ALPHA: return MTLBlendFactorDestinationAlpha; case GL_ONE_MINUS_DST_ALPHA: return MTLBlendFactorOneMinusDestinationAlpha; default: return MTLBlendFactorOne; } }
id<MTLSamplerState> sampler(const Sampling& s) {
    static std::map<std::array<int, 4>, id<MTLSamplerState>> all; auto& r = all[{int(s.min), int(s.mag), int(s.wrap), s.aniso}]; if (r) return r;
    MTLSamplerDescriptor* d = [MTLSamplerDescriptor new]; d.minFilter = s.min == GL_NEAREST ? MTLSamplerMinMagFilterNearest : MTLSamplerMinMagFilterLinear; d.magFilter = s.mag == GL_NEAREST ? MTLSamplerMinMagFilterNearest : MTLSamplerMinMagFilterLinear;
    d.mipFilter = s.min == GL_LINEAR_MIPMAP_LINEAR ? MTLSamplerMipFilterLinear : MTLSamplerMipFilterNotMipmapped; d.sAddressMode = d.tAddressMode = d.rAddressMode = s.wrap == GL_REPEAT ? MTLSamplerAddressModeRepeat : MTLSamplerAddressModeClampToEdge; d.maxAnisotropy = NSUInteger(std::max(1, s.aniso));
    return r = [dev newSamplerStateWithDescriptor:d];
}
id<MTLDepthStencilState> depthState(bool on) {
    static std::map<int, id<MTLDepthStencilState>> all; const bool test = on && st.depthTest; auto& r = all[test ? 2 + (st.depthFunc == GL_GREATER) * 2 + st.depthWrite : 0]; if (r) return r;
    MTLDepthStencilDescriptor* d = [MTLDepthStencilDescriptor new]; d.depthCompareFunction = !test ? MTLCompareFunctionAlways : st.depthFunc == GL_GREATER ? MTLCompareFunctionGreater : MTLCompareFunctionLessEqual; d.depthWriteEnabled = test && st.depthWrite;
    return r = [dev newDepthStencilStateWithDescriptor:d];
}
struct Layout { int n = 0; GLuint buf[4]; int stride[4], div[4]; size_t base[4]; }; // the vertex buffers of a vertex array; offsets count from the first attribute in each
Layout layout(const Vao& v) {
    Layout l; for (const Attr& a : v.a) if (a.on) { int k = 0; while (k < l.n && (l.buf[k] != a.buf || l.div[k] != a.div)) k++; if (k == 4) continue; if (k == l.n) { l.n++; l.buf[k] = a.buf; l.stride[k] = a.stride; l.div[k] = a.div; l.base[k] = a.off; } else l.base[k] = std::min(l.base[k], a.off); }
    return l;
}
MTLVertexFormat format(const Attr& a) {
    if (a.type == GL_FLOAT) return a.n == 2 ? MTLVertexFormatFloat2 : a.n == 3 ? MTLVertexFormatFloat3 : MTLVertexFormatFloat4;
    return a.type == GL_BYTE ? MTLVertexFormatChar4Normalized : a.whole ? MTLVertexFormatUChar4 : MTLVertexFormatUChar4Normalized; // plain bytes for a float are scaled back in the shader
}
id<MTLRenderPipelineState> pipeline(const Layout& l) {
    static std::map<std::vector<uint32_t>, id<MTLRenderPipelineState>> all; const Fbo& f = fbos[cur]; const Vao& v = vaos[vao]; Prog& p = progs[prog];
    const MTLPixelFormat c = f.screen ? screenFmt : f.color ? texs[f.color].t.pixelFormat : MTLPixelFormatInvalid, z = f.depth ? texs[f.depth].t.pixelFormat : MTLPixelFormatInvalid;
    static std::vector<uint32_t> key; key.clear(); key.insert(key.end(), {prog, uint32_t(c), uint32_t(z), st.blend ? st.sc : 0, st.blend ? st.dc : 0, st.blend ? st.sa : 0, st.blend ? st.da : 0});
    for (int i = 0; i < 8; i++) { const Attr& a = v.a[i]; if (!a.on) continue; int k = 0; while (k < l.n && (l.buf[k] != a.buf || l.div[k] != a.div)) k++; key.insert(key.end(), {uint32_t(i | k << 4 | a.div << 6), uint32_t(format(a)), uint32_t(a.off - l.base[k]), uint32_t(a.stride)}); }
    auto& r = all[key]; if (r) return r;
    MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new]; d.vertexFunction = p.vf; d.fragmentFunction = c == MTLPixelFormatInvalid ? nil : p.ff; d.depthAttachmentPixelFormat = z; auto a0 = d.colorAttachments[0]; a0.pixelFormat = c; d.label = [NSString stringWithFormat:@"%s %s", p.v->name, p.f->name];
    if (c != MTLPixelFormatInvalid && st.blend) { a0.blendingEnabled = YES; a0.sourceRGBBlendFactor = factor(st.sc); a0.destinationRGBBlendFactor = factor(st.dc); a0.sourceAlphaBlendFactor = factor(st.sa); a0.destinationAlphaBlendFactor = factor(st.da); }
    if (l.n) { MTLVertexDescriptor* q = [MTLVertexDescriptor vertexDescriptor];
        for (int i = 0; i < 8; i++) { const Attr& a = v.a[i]; if (!a.on) continue; int k = 0; while (k < l.n && (l.buf[k] != a.buf || l.div[k] != a.div)) k++; q.attributes[i].format = format(a); q.attributes[i].offset = a.off - l.base[k]; q.attributes[i].bufferIndex = SLOTS + k; }
        for (int k = 0; k < l.n; k++) { q.layouts[SLOTS + k].stride = NSUInteger(l.stride[k]); q.layouts[SLOTS + k].stepFunction = l.div[k] ? MTLVertexStepFunctionPerInstance : MTLVertexStepFunctionPerVertex; q.layouts[SLOTS + k].stepRate = 1; } d.vertexDescriptor = q; }
    NSError* e = nil; r = [dev newRenderPipelineStateWithDescriptor:d error:&e]; if (!r) { errors++; NSLog(@"Bug-Man: Metal pipeline %@: %@", d.label, e); } return r;
}
void put(GLint at, const void* d, int count, int size) { // one value or a row of them, into both halves of the program
    if (at < 0 || !prog) return; Prog& p = progs[prog]; Loc& l = p.loc[size_t(at)]; if (l.type == 6) { l.unit = *(const int*)d; return; }
    const int step = l.count ? std::max(16, size) : size; count = std::min(count, std::max(1, l.count));
    for (int s = 0; s < 2; s++) { const int off = s ? l.f : l.v; if (off < 0) continue; uint8_t* to = (s ? p.fb : p.vb).data() + off; bool diff = false; for (int i = 0; i < count; i++) { const uint8_t* from = (const uint8_t*)d + i * size; if (memcmp(to + i * step, from, size_t(size))) { memcpy(to + i * step, from, size_t(size)); diff = true; } } if (diff) (s ? p.fd : p.vd) = true; }
}
bool ready() { // everything that must be in place before a draw
    if (!prog || !begin()) return false;
    Prog& p = progs[prog]; const Fbo& f = fbos[cur]; const Layout l = layout(vaos[vao]); id<MTLRenderPipelineState> r = pipeline(l); if (!r) return false;
    if (has.pipe != r) { [enc setRenderPipelineState:r]; has.pipe = r; }
    id<MTLDepthStencilState> z = depthState(f.depth != 0); if (has.depth != z) { [enc setDepthStencilState:z]; has.depth = z; }
    const float y = f.screen ? 1 : -1; put(p.flip, &y, 1, 4);
    if (p.v->size && (p.vd || has.prog != prog)) { Buf b = take(size_t(p.v->size)); memcpy((uint8_t*)b.b.contents + b.off, p.vb.data(), size_t(p.v->size)); [enc setVertexBuffer:b.b offset:b.off atIndex:0]; p.vd = false; }
    if (p.f->size && (p.fd || has.prog != prog)) { Buf b = take(size_t(p.f->size)); memcpy((uint8_t*)b.b.contents + b.off, p.fb.data(), size_t(p.f->size)); [enc setFragmentBuffer:b.b offset:b.off atIndex:0]; p.fd = false; }
    has.prog = prog;
    if (f.color || f.screen) for (auto& t : p.tex) { const int u = p.loc[size_t(t.loc)].unit; const Tex& x = texs[units[u]]; if (has.tex[t.at] != x.t) { [enc setFragmentTexture:x.t atIndex:NSUInteger(t.at)]; has.tex[t.at] = x.t; } if (!t.sampler) continue; id<MTLSamplerState> s = sampler(unitSamp[u] ? samps[unitSamp[u]] : x.s); if (has.samp[t.at] != s) { [enc setFragmentSamplerState:s atIndex:NSUInteger(t.at)]; has.samp[t.at] = s; } }
    for (int k = 0; k < l.n; k++) { const Buf& b = bufs[l.buf[k]]; if (!b.b) return false; const size_t off = b.off + l.base[k]; if (has.vb[k] != b.b) [enc setVertexBuffer:b.b offset:off atIndex:NSUInteger(SLOTS + k)]; else if (has.vo[k] != off) [enc setVertexBufferOffset:off atIndex:NSUInteger(SLOTS + k)]; has.vb[k] = b.b; has.vo[k] = off; }
    const int front = (st.front == GL_CCW) == f.screen, cull = st.cull, offset = st.offset; // drawn upside down, front and back change places
    if (has.front != front) { [enc setFrontFacingWinding:front ? MTLWindingCounterClockwise : MTLWindingClockwise]; has.front = front; } if (has.cull != cull) { [enc setCullMode:cull ? MTLCullModeBack : MTLCullModeNone]; has.cull = cull; }
    if (has.offset != offset) { [enc setDepthBias:offset ? st.amount : 0 slopeScale:offset ? st.factor : 0 clamp:0]; has.offset = offset; }
    id<MTLTexture> to = f.screen ? screenTex : texs[f.color ? f.color : f.depth].t; const int W = int(to.width), H = int(to.height);
    if (memcmp(has.vp, st.vp, sizeof st.vp)) { [enc setViewport:(MTLViewport){double(st.vp[0]), double(f.screen ? H - st.vp[1] - st.vp[3] : st.vp[1]), double(st.vp[2]), double(st.vp[3]), 0, 1}]; memcpy(has.vp, st.vp, sizeof st.vp); }
    int s[4] = {0, 0, W, H}; if (st.scissor) { const int y0 = f.screen ? H - st.sr[1] - st.sr[3] : st.sr[1]; s[0] = std::clamp(st.sr[0], 0, W); s[1] = std::clamp(y0, 0, H); s[2] = std::clamp(st.sr[0] + st.sr[2], 0, W) - s[0]; s[3] = std::clamp(y0 + st.sr[3], 0, H) - s[1]; if (s[2] <= 0 || s[3] <= 0) return false; }
    if (memcmp(has.sr, s, sizeof s)) { [enc setScissorRect:(MTLScissorRect){NSUInteger(s[0]), NSUInteger(s[1]), NSUInteger(s[2]), NSUInteger(s[3])}]; memcpy(has.sr, s, sizeof s); }
    return true;
}
MTLPrimitiveType shape(GLenum m) { return m == GL_TRIANGLE_STRIP ? MTLPrimitiveTypeTriangleStrip : MTLPrimitiveTypeTriangle; }
template <class T> void gen(std::vector<T>& v, GLsizei n, GLuint* out) { for (int i = 0; i < n; i++) { out[i] = GLuint(v.size()); v.emplace_back(); } }
Tex& bound() { return texs[units[unit]]; }
void parameter(Sampling& s, GLenum k, GLint v) { if (k == GL_TEXTURE_MIN_FILTER) s.min = GLenum(v); else if (k == GL_TEXTURE_MAG_FILTER) s.mag = GLenum(v); else if (k == GL_TEXTURE_WRAP_S) s.wrap = GLenum(v); else if (k == 0x84FE) s.aniso = v; }
void image(MTLTextureType type, GLint fmt, int w, int h, int d, const void* px) {
    MTLTextureDescriptor* t = [MTLTextureDescriptor new]; t.textureType = type; const int bytes = fmt == GL_R8 ? 1 : fmt == GL_RG8 ? 2 : 4;
    t.pixelFormat = fmt == GL_DEPTH_COMPONENT24 ? MTLPixelFormatDepth32Float : fmt == GL_DEPTH_COMPONENT16 ? MTLPixelFormatDepth16Unorm : fmt == GL_R8 ? MTLPixelFormatR8Unorm : fmt == GL_RG8 ? MTLPixelFormatRG8Unorm : MTLPixelFormatRGBA8Unorm;
    t.width = NSUInteger(w); t.height = NSUInteger(h); if (type == MTLTextureType3D) t.depth = NSUInteger(d); else if (type == MTLTextureType2DArray) t.arrayLength = NSUInteger(d);
    if (px) { int m = std::max(w, std::max(h, type == MTLTextureType3D ? d : 1)), n = 1; while (m > 1) { m /= 2; n++; } t.mipmapLevelCount = NSUInteger(n); t.storageMode = MTLStorageModeShared; t.usage = MTLTextureUsageShaderRead; }
    else { t.storageMode = MTLStorageModePrivate; t.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget; }
    id<MTLTexture> x = [dev newTextureWithDescriptor:t]; if (!x) { errors++; NSLog(@"Bug-Man: no texture %dx%dx%d", w, h, d); }
    if (px) for (int i = 0; i < d; i++) { const bool vol = type == MTLTextureType3D; [x replaceRegion:MTLRegionMake3D(0, 0, vol ? NSUInteger(i) : 0, NSUInteger(w), NSUInteger(h), 1) mipmapLevel:0 slice:vol ? 0 : NSUInteger(i) withBytes:(const uint8_t*)px + size_t(i) * w * h * bytes bytesPerRow:NSUInteger(w * bytes) bytesPerImage:NSUInteger(w * h * bytes)]; }
    bound().t = x;
}
const MFunc* find(const std::string& s) { unsigned long long h = 0xcbf29ce484222325ull; for (char c : s) h = (h ^ (unsigned char)c) * 0x100000001b3ull; for (const MFunc& f : MFUNCS) if (f.hash == h) return &f; return nullptr; }
}
bool metalInit(id<MTLDevice> d, id<MTLLibrary> l, MTLPixelFormat screen) { dev = d; lib = l; screenFmt = screen; queue = [dev newCommandQueue]; slots = dispatch_semaphore_create(FRAMES); return dev && lib && queue; }
GLuint metalScreen(id<MTLTexture> (^next)(void)) { nextScreen = next; GLuint f; glGenFramebuffers(1, &f); fbos[f].screen = true; return f; }
void metalPresent(id<MTLDrawable> d) { send(d); }
double metalBusy() { return busy; }
void metalLap(const char* name) { // everything since the last call becomes a piece of work of its own, timed without waiting for it; the picture goes on in the next piece
    if (!cb) return; settle(); stop(); const std::string n = name ? name : "";
    [cb addCompletedHandler:^(id<MTLCommandBuffer> b) { if (b.error) errors++; const double ms = worked(b); if (n.size()) { std::lock_guard<std::mutex> l(clockLock); passes.push_back({n, ms}); } }];
    [cb commit]; last = cb; cb = [queue commandBuffer];
}
std::vector<MetalLap> metalLaps() { std::lock_guard<std::mutex> l(clockLock); std::vector<MetalLap> v; v.swap(passes); return v; }
GLuint metalProgram(const std::string& vs, const std::string& fs) {
    Prog p; p.v = find(vs); p.f = find(fs); if (!p.v || !p.f) { errors++; NSLog(@"Bug-Man: a shader is missing from the Metal set, run tools/metal.py: %.120s", (p.v ? fs : vs).c_str()); return 0; }
    p.vf = [lib newFunctionWithName:@(p.v->name)]; p.ff = [lib newFunctionWithName:@(p.f->name)]; if (!p.vf || !p.ff) { errors++; NSLog(@"Bug-Man: %s or %s is not in the library", p.v->name, p.f->name); return 0; }
    p.vb.resize(size_t(p.v->size)); p.fb.resize(size_t(p.f->size)); auto loc = [&](const char* n) -> Loc& { auto i = p.at.find(n); if (i != p.at.end()) return p.loc[size_t(i->second)]; p.at[n] = int(p.loc.size()); p.loc.push_back({}); p.loc.back().name = n; return p.loc.back(); };
    for (int s = 0; s < 2; s++) for (const MUni& u : (s ? p.f : p.v)->uni) { Loc& q = loc(u.name); q.type = u.type; q.count = u.count; (s ? q.f : q.v) = u.off; } p.flip = p.at.count("uMetalY") ? p.at["uMetalY"] : -1;
    for (const MTex& t : p.f->tex) { loc(t.name).type = 6; const std::string n = t.name; p.tex.push_back({t.at, p.at[n], n != "uFarT" && n != "uNearT" && n != "uD"}); }
    progs.push_back(p); return GLuint(progs.size() - 1);
}
void glDeleteProgram(GLuint p) { if (p && p < progs.size()) progs[p] = Prog(); }
void glUseProgram(GLuint p) { prog = p; }
GLint glGetUniformLocation(GLuint p, const char* n) { auto i = progs[p].at.find(n); return i == progs[p].at.end() ? -1 : i->second; }
void glUniform1i(GLint l, GLint v) { put(l, &v, 1, 4); } void glUniform1f(GLint l, float v) { put(l, &v, 1, 4); }
void glUniform2f(GLint l, float x, float y) { float v[] = {x, y}; put(l, v, 1, 8); } void glUniform3f(GLint l, float x, float y, float z) { float v[] = {x, y, z}; put(l, v, 1, 12); } void glUniform4f(GLint l, float x, float y, float z, float w) { float v[] = {x, y, z, w}; put(l, v, 1, 16); }
void glUniform3fv(GLint l, GLsizei n, const float* v) { put(l, v, n, 12); } void glUniform4fv(GLint l, GLsizei n, const float* v) { put(l, v, n, 16); } void glUniformMatrix4fv(GLint l, GLsizei n, GLboolean, const float* v) { put(l, v, n, 64); }
void glGenBuffers(GLsizei n, GLuint* b) { gen(bufs, n, b); } void glBindBuffer(GLenum t, GLuint b) { if (t == GL_ELEMENT_ARRAY_BUFFER) vaos[vao].ebo = b; else arrayBuf = b; }
void glBufferData(GLenum t, GLsizeiptr n, const void* d, GLenum use) {
    Buf& b = bufs[t == GL_ELEMENT_ARRAY_BUFFER ? vaos[vao].ebo : arrayBuf]; if (n <= 0) { b = Buf(); return; }
    if (use == GL_STREAM_DRAW) { b = take(size_t(n)); memcpy((uint8_t*)b.b.contents + b.off, d, size_t(n)); } else b = {[dev newBufferWithBytes:d length:NSUInteger(n) options:MTLResourceStorageModeShared], 0};
}
void glGenVertexArrays(GLsizei n, GLuint* v) { gen(vaos, n, v); } void glBindVertexArray(GLuint v) { vao = v; } void glEnableVertexAttribArray(GLuint i) { vaos[vao].a[i].on = true; } void glVertexAttribDivisor(GLuint i, GLuint d) { vaos[vao].a[i].div = int(d); }
void glVertexAttribPointer(GLuint i, GLint n, GLenum t, GLboolean norm, GLsizei stride, const void* off) { Attr& a = vaos[vao].a[i]; a.n = n; a.type = t; a.norm = norm; a.whole = false; a.stride = stride; a.off = size_t(off); a.buf = arrayBuf; }
void glVertexAttribIPointer(GLuint i, GLint n, GLenum t, GLsizei stride, const void* off) { glVertexAttribPointer(i, n, t, false, stride, off); vaos[vao].a[i].whole = true; }
void glGenTextures(GLsizei n, GLuint* t) { gen(texs, n, t); } void glActiveTexture(GLenum u) { unit = int(u - GL_TEXTURE0); } void glBindTexture(GLenum, GLuint t) { units[unit] = t; }
void glTexImage2D(GLenum, GLint, GLint f, GLsizei w, GLsizei h, GLint, GLenum, GLenum, const void* d) { image(MTLTextureType2D, f, w, h, 1, d); }
void glTexImage3D(GLenum t, GLint, GLint f, GLsizei w, GLsizei h, GLsizei n, GLint, GLenum, GLenum, const void* d) { image(t == GL_TEXTURE_3D ? MTLTextureType3D : MTLTextureType2DArray, f, w, h, n, d); }
void glTexParameteri(GLenum, GLenum k, GLint v) { parameter(bound().s, k, v); } void glTexParameterf(GLenum, GLenum k, float v) { parameter(bound().s, k, int(v)); } void glPixelStorei(GLenum, GLint) {}
void glGenerateMipmap(GLenum) { id<MTLTexture> t = bound().t; if (!t || t.mipmapLevelCount < 2) return; stop(); start(); id<MTLBlitCommandEncoder> b = [cb blitCommandEncoder]; [b generateMipmapsForTexture:t]; [b endEncoding]; }
void glGenSamplers(GLsizei n, GLuint* s) { gen(samps, n, s); } void glSamplerParameteri(GLuint s, GLenum k, GLint v) { parameter(samps[s], k, v); } void glBindSampler(GLuint u, GLuint s) { unitSamp[u] = s; }
void glGenFramebuffers(GLsizei n, GLuint* f) { gen(fbos, n, f); } void glBindFramebuffer(GLenum, GLuint f) { if (f == cur) return; settle(); cur = f; }
void glFramebufferTexture2D(GLenum, GLenum a, GLenum, GLuint t, GLint) { (a == GL_DEPTH_ATTACHMENT ? fbos[cur].depth : fbos[cur].color) = t; }
GLenum glCheckFramebufferStatus(GLenum) { return GL_FRAMEBUFFER_COMPLETE; } void glInvalidateFramebuffer(GLenum, GLsizei n, const GLenum* a) { for (int i = 0; i < n; i++) if (a[i] == GL_DEPTH_ATTACHMENT) fbos[cur].drop = true; }
static void toggle(GLenum c, bool on) { (c == GL_DEPTH_TEST ? st.depthTest : c == GL_BLEND ? st.blend : c == GL_SCISSOR_TEST ? st.scissor : c == GL_CULL_FACE ? st.cull : st.offset) = on; }
void glEnable(GLenum c) { toggle(c, true); } void glDisable(GLenum c) { toggle(c, false); } void glDepthMask(GLboolean m) { st.depthWrite = m; } void glDepthFunc(GLenum f) { st.depthFunc = f; } void glCullFace(GLenum) {} void glFrontFace(GLenum f) { st.front = f; }
void glBlendFuncSeparate(GLenum a, GLenum b, GLenum c, GLenum d) { st.sc = a; st.dc = b; st.sa = c; st.da = d; } void glBlendFunc(GLenum a, GLenum b) { glBlendFuncSeparate(a, b, a, b); } void glPolygonOffset(float f, float u) { st.factor = f; st.amount = u; }
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) { st.vp[0] = x; st.vp[1] = y; st.vp[2] = w; st.vp[3] = h; } void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) { st.sr[0] = x; st.sr[1] = y; st.sr[2] = w; st.sr[3] = h; }
void glClearColor(float r, float g, float b, float a) { st.bg[0] = r; st.bg[1] = g; st.bg[2] = b; st.bg[3] = a; }
void glClear(GLbitfield m) { if (enc && encFbo == cur) stop(); Fbo& f = fbos[cur]; if (m & GL_COLOR_BUFFER_BIT) { f.clearC = true; memcpy(f.bg, st.bg, sizeof f.bg); } if (m & GL_DEPTH_BUFFER_BIT) f.clearD = f.depth != 0; }
void glDrawArrays(GLenum m, GLint first, GLsizei n) { if (n > 0 && ready()) [enc drawPrimitives:shape(m) vertexStart:NSUInteger(first) vertexCount:NSUInteger(n)]; }
void glDrawArraysInstanced(GLenum m, GLint first, GLsizei n, GLsizei count) { if (n > 0 && count > 0 && ready()) [enc drawPrimitives:shape(m) vertexStart:NSUInteger(first) vertexCount:NSUInteger(n) instanceCount:NSUInteger(count)]; }
void glDrawElements(GLenum m, GLsizei n, GLenum t, const void* off) { const Buf& b = bufs[vaos[vao].ebo]; if (n > 0 && b.b && ready()) [enc drawIndexedPrimitives:shape(m) indexCount:NSUInteger(n) indexType:t == GL_UNSIGNED_SHORT ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32 indexBuffer:b.b indexBufferOffset:b.off + size_t(off)]; }
void glReadPixels(GLint, GLint, GLsizei w, GLsizei h, GLenum, GLenum, void* out) { // the last picture on the screen, bottom row first as OpenGL has it
    id<MTLTexture> t = screenTex; if (!t) return; stop(); start(); const NSUInteger row = NSUInteger((w * 4 + 255) & ~255); id<MTLBuffer> b = [dev newBufferWithLength:row * NSUInteger(h) options:MTLResourceStorageModeShared];
    id<MTLBlitCommandEncoder> e = [cb blitCommandEncoder]; [e copyFromTexture:t sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(NSUInteger(w), NSUInteger(h), 1) toBuffer:b destinationOffset:0 destinationBytesPerRow:row destinationBytesPerImage:row * NSUInteger(h)]; [e endEncoding]; glFinish();
    for (int y = 0; y < h; y++) { const uint8_t* s = (const uint8_t*)b.contents + size_t(y) * row; uint8_t* d = (uint8_t*)out + size_t(h - 1 - y) * size_t(w) * 4; memcpy(d, s, size_t(w) * 4); if (t.pixelFormat == MTLPixelFormatBGRA8Unorm) for (int x = 0; x < w; x++) std::swap(d[x * 4], d[x * 4 + 2]); }
}
void glFinish() { settle(); send(nil); [last waitUntilCompleted]; } void glFlush() {} GLenum glGetError() { return GLenum(errors.exchange(0)); } void glGetIntegerv(GLenum, GLint* v) { *v = 0; }
const GLubyte* glGetString(GLenum n) { static std::string s; s = n == GL_EXTENSIONS ? "texture_filter_anisotropic" : std::string("Metal on ") + (dev ? dev.name.UTF8String : "nothing"); return (const GLubyte*)s.c_str(); }

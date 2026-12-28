#pragma once
// The small part of OpenGL ES 3 the renderer speaks, carried out by Metal (gl.mm). The app does not link OpenGL ES.
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
typedef unsigned GLuint, GLenum, GLbitfield; typedef int GLint, GLsizei; typedef float GLfloat; typedef unsigned char GLubyte, GLboolean; typedef char GLchar; typedef ptrdiff_t GLsizeiptr;
enum : GLenum { GL_FALSE = 0, GL_TRUE = 1, GL_NONE = 0, GL_ZERO = 0, GL_ONE = 1, GL_NO_ERROR = 0, GL_TRIANGLES = 4, GL_TRIANGLE_STRIP = 5, GL_DEPTH_BUFFER_BIT = 0x100, GL_COLOR_BUFFER_BIT = 0x4000,
    GL_LEQUAL = 0x203, GL_GREATER = 0x204, GL_SRC_ALPHA = 0x302, GL_ONE_MINUS_SRC_ALPHA = 0x303, GL_DST_ALPHA = 0x304, GL_ONE_MINUS_DST_ALPHA = 0x305, GL_BACK = 0x405, GL_CW = 0x900, GL_CCW = 0x901,
    GL_CULL_FACE = 0xB44, GL_DEPTH_TEST = 0xB71, GL_BLEND = 0xBE2, GL_SCISSOR_TEST = 0xC11, GL_UNPACK_ALIGNMENT = 0xCF5, GL_TEXTURE_2D = 0xDE1, GL_POLYGON_OFFSET_FILL = 0x8037, GL_TEXTURE_3D = 0x806F, GL_TEXTURE_2D_ARRAY = 0x8C1A,
    GL_BYTE = 0x1400, GL_UNSIGNED_BYTE = 0x1401, GL_UNSIGNED_SHORT = 0x1403, GL_UNSIGNED_INT = 0x1405, GL_FLOAT = 0x1406, GL_DEPTH_COMPONENT = 0x1902, GL_RED = 0x1903, GL_RGBA = 0x1908, GL_RENDERER = 0x1F01, GL_EXTENSIONS = 0x1F03,
    GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_LINEAR_MIPMAP_LINEAR = 0x2703, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803, GL_TEXTURE_WRAP_R = 0x8072, GL_REPEAT = 0x2901, GL_CLAMP_TO_EDGE = 0x812F,
    GL_RGBA8 = 0x8058, GL_R8 = 0x8229, GL_RG8 = 0x822B, GL_RG = 0x8227, GL_DEPTH_COMPONENT16 = 0x81A5, GL_DEPTH_COMPONENT24 = 0x81A6, GL_TEXTURE0 = 0x84C0, GL_TEXTURE1, GL_TEXTURE2, GL_TEXTURE3, GL_TEXTURE4, GL_TEXTURE5, GL_TEXTURE6,
    GL_TEXTURE_COMPARE_MODE = 0x884C, GL_TEXTURE_COMPARE_FUNC = 0x884D, GL_COMPARE_REF_TO_TEXTURE = 0x884E, GL_ARRAY_BUFFER = 0x8892, GL_ELEMENT_ARRAY_BUFFER = 0x8893, GL_STREAM_DRAW = 0x88E0, GL_STATIC_DRAW = 0x88E4,
    GL_READ_FRAMEBUFFER = 0x8CA8, GL_DRAW_FRAMEBUFFER = 0x8CA9, GL_FRAMEBUFFER_COMPLETE = 0x8CD5, GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_DEPTH_ATTACHMENT = 0x8D00, GL_FRAMEBUFFER = 0x8D40, GL_RENDERBUFFER = 0x8D41, GL_MAX_SAMPLES = 0x8D57 };
GLuint metalProgram(const std::string& vs, const std::string& fs); // finds the Metal copies of two shaders by their original text
struct MetalLap { std::string name; double ms; }; void metalLap(const char* name); std::vector<MetalLap> metalLaps(); // times the passes of a picture
double metalBusy(); // milliseconds the chip worked on the newest finished picture, 0 before the first
void glDeleteProgram(GLuint); void glUseProgram(GLuint); GLint glGetUniformLocation(GLuint, const char*);
void glUniform1i(GLint, GLint); void glUniform1f(GLint, float); void glUniform2f(GLint, float, float); void glUniform3f(GLint, float, float, float); void glUniform4f(GLint, float, float, float, float);
void glUniform3fv(GLint, GLsizei, const float*); void glUniform4fv(GLint, GLsizei, const float*); void glUniformMatrix4fv(GLint, GLsizei, GLboolean, const float*);
void glGenBuffers(GLsizei, GLuint*); void glBindBuffer(GLenum, GLuint); void glBufferData(GLenum, GLsizeiptr, const void*, GLenum);
void glGenVertexArrays(GLsizei, GLuint*); void glBindVertexArray(GLuint); void glEnableVertexAttribArray(GLuint); void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*); void glVertexAttribIPointer(GLuint, GLint, GLenum, GLsizei, const void*); void glVertexAttribDivisor(GLuint, GLuint);
void glGenTextures(GLsizei, GLuint*); void glActiveTexture(GLenum); void glBindTexture(GLenum, GLuint); void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*); void glTexImage3D(GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
void glTexParameteri(GLenum, GLenum, GLint); void glTexParameterf(GLenum, GLenum, float); void glGenerateMipmap(GLenum); void glPixelStorei(GLenum, GLint); void glGenSamplers(GLsizei, GLuint*); void glSamplerParameteri(GLuint, GLenum, GLint); void glBindSampler(GLuint, GLuint);
void glGenFramebuffers(GLsizei, GLuint*); void glBindFramebuffer(GLenum, GLuint); void glFramebufferTexture2D(GLenum, GLenum, GLenum, GLuint, GLint); GLenum glCheckFramebufferStatus(GLenum); void glInvalidateFramebuffer(GLenum, GLsizei, const GLenum*);
void glEnable(GLenum); void glDisable(GLenum); void glDepthMask(GLboolean); void glDepthFunc(GLenum); void glCullFace(GLenum); void glFrontFace(GLenum); void glBlendFunc(GLenum, GLenum); void glBlendFuncSeparate(GLenum, GLenum, GLenum, GLenum); void glPolygonOffset(float, float);
void glViewport(GLint, GLint, GLsizei, GLsizei); void glScissor(GLint, GLint, GLsizei, GLsizei); void glClearColor(float, float, float, float); void glClear(GLbitfield);
void glDrawArrays(GLenum, GLint, GLsizei); void glDrawArraysInstanced(GLenum, GLint, GLsizei, GLsizei); void glDrawElements(GLenum, GLsizei, GLenum, const void*);
void glReadPixels(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*); void glFinish(); void glFlush(); GLenum glGetError(); void glGetIntegerv(GLenum, GLint*); const GLubyte* glGetString(GLenum);
// Only the smoothing by several samples needs these; with Metal the edges are always smoothed in the final pass.
inline void glGenRenderbuffers(GLsizei, GLuint* b) { *b = 0; } inline void glBindRenderbuffer(GLenum, GLuint) {} inline void glRenderbufferStorageMultisample(GLenum, GLsizei, GLenum, GLsizei, GLsizei) {} inline void glFramebufferRenderbuffer(GLenum, GLenum, GLenum, GLuint) {}
inline void glBlitFramebuffer(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum) {} inline void glDrawBuffers(GLsizei, const GLenum*) {} inline void glReadBuffer(GLenum) {}
#ifdef __OBJC__
#import <Metal/Metal.h>
bool metalInit(id<MTLDevice> device, id<MTLLibrary> library, MTLPixelFormat screen);
GLuint metalScreen(id<MTLTexture> (^next)(void));   // the framebuffer that stands for the screen; next is asked once per picture
void metalPresent(id<MTLDrawable> drawable);        // sends the picture off; nil just sends it
#endif

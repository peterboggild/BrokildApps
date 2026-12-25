/* OpenGL ES 3 through EGL, looked up when the program runs: ANGLE's libEGL.dll on Windows (the same translator the browser draws with),
   the system's own on Linux. Only what is used here, so no headers or import libraries are needed. */
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <filesystem>

#ifdef _WIN32
#define GLAPI_ __stdcall
#else
#define GLAPI_
#endif

typedef unsigned GLenum, GLuint, GLbitfield; typedef int GLint, GLsizei; typedef float GLfloat; typedef unsigned char GLubyte, GLboolean; typedef char GLchar;
typedef ptrdiff_t GLsizeiptr, GLintptr;

enum : GLenum {
  GL_TRIANGLES = 4, GL_BLEND = 0x0BE2, GL_SCISSOR_TEST = 0x0C11, GL_TEXTURE_2D = 0x0DE1, GL_UNSIGNED_BYTE = 0x1401, GL_UNSIGNED_SHORT = 0x1403, GL_FLOAT = 0x1406, GL_HALF_FLOAT = 0x140B,
  GL_RGBA = 0x1908, GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803, GL_CLAMP_TO_EDGE = 0x812F,
  GL_RGBA8 = 0x8058, GL_RGBA16F = 0x881A, GL_R8UI = 0x8232, GL_R16UI = 0x8234, GL_RG8UI = 0x8238, GL_RG16UI = 0x823A, GL_RED_INTEGER = 0x8D94, GL_RG_INTEGER = 0x8228, GL_TEXTURE0 = 0x84C0, GL_FRAMEBUFFER = 0x8D40,
  GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_FRAMEBUFFER_COMPLETE = 0x8CD5, GL_COLOR_BUFFER_BIT = 0x4000, GL_VERTEX_SHADER = 0x8B31, GL_FRAGMENT_SHADER = 0x8B30, GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82,
  GL_PIXEL_PACK_BUFFER = 0x88EB, GL_STREAM_READ = 0x88E1, GL_MAP_READ_BIT = 1, GL_UNPACK_ALIGNMENT = 0x0CF5, GL_PACK_ALIGNMENT = 0x0D05, GL_UNPACK_ROW_LENGTH = 0x0CF2, GL_RENDERER = 0x1F01, GL_VERSION_ = 0x1F02,
  GL_EXTENSIONS = 0x1F03, GL_MAX_TEXTURE_SIZE = 0x0D33, GL_CONTEXT_LOST = 0x0507, GL_OUT_OF_MEMORY = 0x0505
};

#define GL_LIST(X) \
  X(void, ActiveTexture, (GLenum)) X(void, AttachShader, (GLuint, GLuint)) X(void, BindBuffer, (GLenum, GLuint)) X(void, BindFramebuffer, (GLenum, GLuint)) X(void, BindTexture, (GLenum, GLuint)) \
  X(void, BindVertexArray, (GLuint)) X(void, BlendColor, (GLfloat, GLfloat, GLfloat, GLfloat)) X(void, BlendFunc, (GLenum, GLenum)) X(void, BufferData, (GLenum, GLsizeiptr, const void*, GLenum)) \
  X(GLenum, CheckFramebufferStatus, (GLenum)) X(void, Clear, (GLbitfield)) X(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) X(void, CompileShader, (GLuint)) X(GLuint, CreateProgram, (void)) X(GLuint, CreateShader, (GLenum)) \
  X(void, DeleteBuffers, (GLsizei, const GLuint*)) X(void, DeleteFramebuffers, (GLsizei, const GLuint*)) X(void, DeleteProgram, (GLuint)) X(void, DeleteShader, (GLuint)) X(void, DeleteTextures, (GLsizei, const GLuint*)) \
  X(void, Disable, (GLenum)) X(void, DrawArrays, (GLenum, GLint, GLsizei)) X(void, Enable, (GLenum)) X(void, Finish, (void)) X(void, Flush, (void)) X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
  X(void, GenBuffers, (GLsizei, GLuint*)) X(void, GenFramebuffers, (GLsizei, GLuint*)) X(void, GenTextures, (GLsizei, GLuint*)) X(void, GenVertexArrays, (GLsizei, GLuint*)) X(void, GenerateMipmap, (GLenum)) \
  X(GLenum, GetError, (void)) X(void, GetIntegerv, (GLenum, GLint*)) X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*)) X(void, GetProgramiv, (GLuint, GLenum, GLint*)) \
  X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*)) X(void, GetShaderiv, (GLuint, GLenum, GLint*)) X(const GLubyte*, GetString, (GLenum)) X(GLint, GetUniformLocation, (GLuint, const GLchar*)) \
  X(void, LinkProgram, (GLuint)) X(void, GetProgramBinary, (GLuint, GLsizei, GLsizei*, GLenum*, void*)) X(void, ProgramBinary, (GLuint, GLenum, const void*, GLsizei)) X(void, ProgramParameteri, (GLuint, GLenum, GLint)) X(void*, MapBufferRange, (GLenum, GLintptr, GLsizeiptr, GLbitfield)) X(void, PixelStorei, (GLenum, GLint)) X(void, ReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*)) \
  X(void, Scissor, (GLint, GLint, GLsizei, GLsizei)) X(void, ShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*)) X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)) \
  X(void, TexParameteri, (GLenum, GLenum, GLint)) X(void, TexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*)) X(void, Uniform1f, (GLint, GLfloat)) X(void, Uniform1fv, (GLint, GLsizei, const GLfloat*)) X(void, Uniform1i, (GLint, GLint)) \
  X(void, Uniform2f, (GLint, GLfloat, GLfloat)) X(void, Uniform2i, (GLint, GLint, GLint)) X(void, Uniform3fv, (GLint, GLsizei, const GLfloat*)) X(void, UniformMatrix3fv, (GLint, GLsizei, GLboolean, const GLfloat*)) \
  X(GLboolean, UnmapBuffer, (GLenum)) X(void, UseProgram, (GLuint)) X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))

struct GL {
#define X(r, n, a) r (GLAPI_ *n) a = nullptr;
  GL_LIST(X)
#undef X
  std::string renderer; bool software = false, deep = false; int most = 0; std::filesystem::path kept; // finished effects from earlier renders
  void open();  // on the thread that will draw; throws std::runtime_error
  void close();
private:
  void *lib = nullptr, *lib2 = nullptr, *dpy = nullptr, *ctx = nullptr, *surf = nullptr;
};

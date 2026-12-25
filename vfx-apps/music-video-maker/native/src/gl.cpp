#include "gl.h"
#include <stdexcept>
#include <cstring>
#include <vector>
#ifdef _WIN32
#include <windows.h>
static void* load(const char* n) { return (void*)LoadLibraryExA(n, nullptr, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32); }
static void* find(void* l, const char* n) { return (void*)GetProcAddress((HMODULE)l, n); }
static const char *EGL_LIB = "libEGL.dll", *GLES_LIB = "libGLESv2.dll";
// laptops with two graphics chips: the quick one, please
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; }
#else
#include <dlfcn.h>
static void* load(const char* n) { return dlopen(n, RTLD_NOW | RTLD_LOCAL); }
static void* find(void* l, const char* n) { return dlsym(l, n); }
static const char *EGL_LIB = "libEGL.so.1", *GLES_LIB = "libGLESv2.so.2";
#endif

typedef void* (GLAPI_ *Proc)(const char*); typedef void* (GLAPI_ *GetPlat)(unsigned, void*, const int*); typedef unsigned (GLAPI_ *Init)(void*, int*, int*); typedef unsigned (GLAPI_ *Choose)(void*, const int*, void**, int, int*);
typedef void* (GLAPI_ *Ctx)(void*, void*, void*, const int*); typedef void* (GLAPI_ *Pbuf)(void*, void*, const int*); typedef unsigned (GLAPI_ *Cur)(void*, void*, void*, void*); typedef unsigned (GLAPI_ *Two)(void*, void*); typedef unsigned (GLAPI_ *One)(void*); typedef void* (GLAPI_ *GetD)(void*);

void GL::open() {
  lib2 = load(GLES_LIB); lib = load(EGL_LIB);
  if (!lib) throw std::runtime_error("The graphics library is missing: install the render module again");
  auto proc = (Proc)find(lib, "eglGetProcAddress"); auto plat = (GetPlat)proc("eglGetPlatformDisplayEXT"); auto init = (Init)find(lib, "eglInitialize");
  // how to ask for a graphics chip, best first; the last ones draw with the processor and are slow, but they draw
  struct Try { unsigned platform; std::vector<int> attrs; };
  std::vector<Try> tries;
#ifdef _WIN32
  const int TYPE = 0x3203, D3D11 = 0x3208, DEVICE = 0x3209, HW = 0x320A, WARP = 0x320B, NONE = 0x3038;
  tries = { { 0x3202, { TYPE, D3D11, DEVICE, HW, NONE } }, { 0x3202, { TYPE, D3D11, DEVICE, WARP, NONE } } };
#else
  tries = { { 0x31DD, { 0x3038 } }, { 0, {} } };
#endif
  std::string why = "no display";
  for (auto& t : tries) {
    void* d = t.platform && plat ? plat(t.platform, nullptr, t.attrs.data()) : ((GetD)find(lib, "eglGetDisplay"))(nullptr);
    if (!d || !init(d, nullptr, nullptr)) { why = "it did not start"; continue; }
    const int want[] = { 0x3033, 0x0001, 0x3040, 0x0040, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3038 }; void* cfg = nullptr; int n = 0; // pbuffer, ES3, 8 bits each
    ((Choose)find(lib, "eglChooseConfig"))(d, want, &cfg, 1, &n); if (n < 1) { why = "no way of drawing"; continue; }
    const int es3[] = { 0x3098, 3, 0x3038 }, small[] = { 0x3057, 4, 0x3056, 4, 0x3038 };
    void* c = ((Ctx)find(lib, "eglCreateContext"))(d, cfg, nullptr, es3); void* s = ((Pbuf)find(lib, "eglCreatePbufferSurface"))(d, cfg, small);
    if (!c || !((Cur)find(lib, "eglMakeCurrent"))(d, s, s, c)) { why = "no OpenGL ES 3"; continue; }
    dpy = d; ctx = c; surf = s; break;
  }
  if (!ctx) throw std::runtime_error("The graphics chip cannot be used: " + why);
#define X(r, n, a) n = (r (GLAPI_*) a)proc("gl" #n); if (!n && lib2) n = (r (GLAPI_*) a)find(lib2, "gl" #n); if (!n) throw std::runtime_error("The graphics library lacks gl" #n);
  GL_LIST(X)
#undef X
  renderer = (const char*)GetString(GL_RENDERER);
  for (const char* s : { "llvmpipe", "SwiftShader", "Basic Render", "softpipe" }) if (renderer.find(s) != std::string::npos) software = true;
  std::string ext = std::string(" ") + (const char*)GetString(GL_EXTENSIONS) + " ";
  deep = ext.find(" GL_EXT_color_buffer_float ") != std::string::npos || ext.find(" GL_EXT_color_buffer_half_float ") != std::string::npos;
  GetIntegerv(GL_MAX_TEXTURE_SIZE, &most);
  GLuint v; GenVertexArrays(1, &v); BindVertexArray(v); PixelStorei(GL_UNPACK_ALIGNMENT, 1); PixelStorei(GL_PACK_ALIGNMENT, 1);
}
void GL::close() {
  if (!dpy) return;
  ((Cur)find(lib, "eglMakeCurrent"))(dpy, nullptr, nullptr, nullptr); ((Two)find(lib, "eglDestroyContext"))(dpy, ctx); ((Two)find(lib, "eglDestroySurface"))(dpy, surf); ((One)find(lib, "eglTerminate"))(dpy);
  dpy = ctx = surf = nullptr;
}

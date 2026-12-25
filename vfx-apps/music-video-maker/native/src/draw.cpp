#include "draw.h"
#include <cstring>
#include <cmath>
#include <fstream>
#include <cstdio>
using nlohmann::json;

static const char* VERT = R"(#version 300 es
void main(){ gl_Position=vec4(vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.-1.,0.,1.); })";

/* A decoded picture to red, green and blue, upright, its top row first. HDR as filmed by a phone (HLG) stays as it is, for the page's own
   shader turns it down; the other kind (PQ) is made into it first. */
static const char* FILM = R"(#version 300 es
precision highp float; precision highp int; precision highp usampler2D; out vec4 o;
uniform usampler2D a,b,c; uniform ivec2 size,csize; uniform int nv,turn,mirror,full,deep,matrix,pq;
vec2 uvAt(ivec2 p){ p=clamp(p,ivec2(0),csize-1); return nv==1?vec2(texelFetch(b,p,0).rg):vec2(texelFetch(b,p,0).r,texelFetch(c,p,0).r); }
float pqTo(float v){ float p=pow(max(v,0.),1./78.84375); return pow(max(p-.8359375,0.)/(18.8515625-18.6875*p),1./.1593017578125); }
void main(){
  ivec2 q=ivec2(gl_FragCoord.xy),up=turn%180==0?size:size.yx; if(mirror==1) q.x=up.x-1-q.x;
  ivec2 p=turn==90?ivec2(q.y,size.y-1-q.x):turn==180?size-1-q:turn==270?ivec2(size.x-1-q.y,q.x):q;
  vec2 r=vec2(size)/vec2(csize); r=vec2(r.x>1.5?2.:1.,r.y>1.5?2.:1.);
  vec2 s=vec2(r.x>1.?float(p.x)*.5:float(p.x),(float(p.y)+.5)/r.y-.5); ivec2 i=ivec2(floor(s)); vec2 f=s-vec2(i);
  vec2 uv=mix(mix(uvAt(i),uvAt(i+ivec2(1,0)),f.x),mix(uvAt(i+ivec2(0,1)),uvAt(i+1),f.x),f.y); float y=float(texelFetch(a,p,0).r);
  float k=deep==0?1.:deep==1?.25:1./256.; y*=k; uv*=k; // 8 bits; 10 bits; 10 bits held high in 16
  if(full==1){ y/=255.*(deep==0?1.:1023./1020.); uv=(uv-128.)/255.; } else { y=(y-16.)/219.; uv=(uv-128.)/224.; }
  vec3 m=matrix==1?vec3(.299,.587,.114):matrix==2?vec3(.2627,.678,.0593):vec3(.2126,.7152,.0722);
  float R=y+uv.y*2.*(1.-m.x),B=y+uv.x*2.*(1.-m.z); vec3 v=vec3(R,(y-m.x*R-m.z*B)/m.y,B);
  if(pq==1){ vec3 l=vec3(pqTo(v.r),pqTo(v.g),pqTo(v.b))*10.; float Y=dot(l,vec3(.2627,.678,.0593)); l=min(l*pow(max(Y,1e-5),-1./6.),1.)*12.; v=mix(.5*sqrt(l),.17883277*log(max(l-.28466892,1e-5))+.55991073,step(1.,l)); }
  o=vec4(clamp(v,0.,1.),1.);
})";

/* The finished picture to the encoder's own way of storing colours, four bytes in each point, so that every graphics chip can hand it back. */
static const char* PACK = R"(#version 300 es
precision highp float; precision highp int; precision highp sampler2D; out vec4 o;
uniform sampler2D s; uniform ivec2 size,sub; uniform int comp,wide,high;
vec3 at(int x,int y){ return texelFetch(s,ivec2(clamp(x,0,size.x-1),size.y-1-clamp(y,0,size.y-1)),0).rgb; }
float luma(vec3 c){ return dot(c,vec3(.2126,.7152,.0722)); }
float value(int n,int row){ // the n-th number of this row
  if(comp==0) return 16.+219.*luma(at(n,row));
  int which=comp==3?n&1:comp-1,x=(comp==3?n>>1:n)*sub.x; vec3 c=vec3(0.);
  for(int j=0;j<sub.y;j++) c+=(at(x-1,row*sub.y+j)+2.*at(x,row*sub.y+j)+at(x+1,row*sub.y+j))*.25; // it lies on every other point, as players expect
  c/=float(sub.y); float y=luma(c); return 128.+224.*(which==0?(c.b-y)/1.8556:(c.r-y)/1.5748);
}
void main(){
  ivec2 p=ivec2(gl_FragCoord.xy); vec4 v;
  if(wide==0) for(int i=0;i<4;i++) v[i]=floor(clamp(value(p.x*4+i,p.y),0.,255.)+.5);
  else for(int i=0;i<2;i++){ int n=int(clamp(value(p.x*2+i,p.y)*4.,0.,1023.)+.5)<<high; v[i*2]=float(n&255); v[i*2+1]=float(n>>8); }
  o=v/255.;
})";

Draw::Draw(GL& g, int w, int h, bool d, AVPixelFormat px, Halt& ht) : gl(g), W(w), H(h), deep(d && g.deep), out(px), halt(ht) {
  while (gl.GetError()) { }
  if (w > g.most || h > g.most) throw std::runtime_error("The graphics chip cannot draw a picture this large");
  auto sheet = [&](GLuint& t, GLuint& f, int a, int b, bool dp) {
    gl.GenTextures(1, &t); gl.BindTexture(GL_TEXTURE_2D, t); gl.TexImage2D(GL_TEXTURE_2D, 0, dp ? GL_RGBA16F : GL_RGBA8, a, b, 0, GL_RGBA, dp ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.GenFramebuffers(1, &f); gl.BindFramebuffer(GL_FRAMEBUFFER, f); gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
    if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) throw std::runtime_error("The graphics chip cannot draw at this size");
  };
  sheet(outTex, outFb, w, h, deep); gl.GenFramebuffers(1, &filmFb); filmProg = program(VERT, FILM); packProg = program(VERT, PACK);
  int bps = av_pix_fmt_desc_get(out)->comp[0].depth > 8 ? 2 : 1; bool nv = out == AV_PIX_FMT_NV12 || out == AV_PIX_FMT_P010LE; int sx = 2, sy = out == AV_PIX_FMT_YUV422P10LE ? 1 : 2;
  auto plane = [&](int comp, int samples, int rows) { Plane p; p.comp = comp; p.row = samples * bps; p.w = (p.row + 3) / 4; p.h = rows; p.at = bytes; sheet(p.tex, p.fb, p.w, p.h, false); bytes += p.w * 4 * p.h; pack.push_back(p); };
  plane(0, w, h); if (nv) plane(3, (w + 1) / 2 * 2, (h + 1) / 2); else { plane(1, (w + sx - 1) / sx, (h + sy - 1) / sy); plane(2, (w + sx - 1) / sx, (h + sy - 1) / sy); }
  for (int i = 0; i < 4; i++) { GLuint b; gl.GenBuffers(1, &b); gl.BindBuffer(GL_PIXEL_PACK_BUFFER, b); gl.BufferData(GL_PIXEL_PACK_BUFFER, bytes, nullptr, GL_STREAM_READ); ring.push_back({ b, false }); }
  gl.BindBuffer(GL_PIXEL_PACK_BUFFER, 0); gl.GenTextures(3, planes);
  for (GLuint t : planes) { gl.BindTexture(GL_TEXTURE_2D, t); for (GLenum k : { GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER }) gl.TexParameteri(GL_TEXTURE_2D, k, GL_NEAREST); for (GLenum k : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T }) gl.TexParameteri(GL_TEXTURE_2D, k, GL_CLAMP_TO_EDGE); }
  check("getting ready");
}
Draw::~Draw() {
  while (!fresh.empty()) keep(fresh.begin()->first);
  gl.Finish(); for (auto& [k, t] : tex) gl.DeleteTextures(1, &t); for (auto& [k, f] : fb) gl.DeleteFramebuffers(1, &f); for (auto& [k, p] : prog) gl.DeleteProgram(p);
  for (auto& p : pack) { gl.DeleteTextures(1, &p.tex); gl.DeleteFramebuffers(1, &p.fb); } for (auto& r : ring) gl.DeleteBuffers(1, &r.buf);
  gl.DeleteTextures(3, planes); gl.DeleteTextures(1, &outTex); gl.DeleteFramebuffers(1, &outFb); gl.DeleteFramebuffers(1, &filmFb); gl.DeleteProgram(filmProg); gl.DeleteProgram(packProg);
}
void Draw::check(const char* where) { if (GLenum e = gl.GetError()) throw std::runtime_error(e == GL_CONTEXT_LOST ? "The graphics driver started anew in the middle of the render" : e == GL_OUT_OF_MEMORY ? "The graphics chip ran out of memory: try a smaller size" : std::string("The graphics chip refused a step (") + where + ", " + std::to_string(e) + ")"); }

GLuint Draw::program(const std::string& vs, const std::string& fs) {
  // Windows can take half a minute to translate a fractal for the graphics chip, so what it made is kept for the next render
  auto t0 = std::chrono::steady_clock::now(); uint64_t h1 = 14695981039346656037ull, h2 = 1099511628211ull; for (const std::string* x : { (const std::string*)&gl.renderer, &vs, &fs }) for (unsigned char c : *x + '\n') { h1 = (h1 ^ c) * 1099511628211ull; h2 = (h2 + c) * 6364136223846793005ull + 1442695040888963407ull; }
  char id[40]; snprintf(id, sizeof id, "%016llx%016llx", (unsigned long long)h1, (unsigned long long)h2); auto file = gl.kept / id; GLuint p = gl.CreateProgram(); std::string log; char b[2000] = {}; std::error_code e;
  if (!gl.kept.empty() && std::filesystem::exists(file, e)) {
    std::ifstream in(file, std::ios::binary); std::string d((std::istreambuf_iterator<char>(in)), {}); GLenum kind = 0; GLint good = 0;
    if (d.size() > sizeof kind) { memcpy(&kind, d.data(), sizeof kind); gl.ProgramBinary(p, kind, d.data() + sizeof kind, (GLsizei)(d.size() - sizeof kind)); gl.GetProgramiv(p, GL_LINK_STATUS, &good); while (gl.GetError()) { } }
    if (good) { std::filesystem::last_write_time(file, std::filesystem::file_time_type::clock::now(), e); return p; }
    gl.DeleteProgram(p); p = gl.CreateProgram(); // another driver since then: made anew
  }
  gl.ProgramParameteri(p, 0x8257, 1); // GL_PROGRAM_BINARY_RETRIEVABLE_HINT
  for (auto [type, src] : { std::pair{ GL_VERTEX_SHADER, &vs }, std::pair{ GL_FRAGMENT_SHADER, &fs } }) { GLuint s = gl.CreateShader(type); const char* c = src->c_str(); gl.ShaderSource(s, 1, &c, nullptr); gl.CompileShader(s); GLint ok; gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok); if (!ok) { gl.GetShaderInfoLog(s, sizeof b, nullptr, b); log += b; } gl.AttachShader(p, s); gl.DeleteShader(s); }
  gl.LinkProgram(p); GLint ok; gl.GetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { gl.GetProgramInfoLog(p, sizeof b, nullptr, b); throw std::runtime_error("An effect did not compile: " + log + b); }
  double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); if (took > 1) fprintf(stderr, "    an effect was made ready in %.1f s\n", took);
  if (!gl.kept.empty()) fresh[p] = file; return p;
}
/* Kept once it has been used, for some of the work is only done then. */
void Draw::keep(GLuint p) {
  auto it = fresh.find(p); if (it == fresh.end()) return; auto file = it->second; fresh.erase(it); GLint n = 0; gl.GetProgramiv(p, 0x8741 /* GL_PROGRAM_BINARY_LENGTH */, &n); if (n <= 0) { while (gl.GetError()) { } return; }
  std::string d(sizeof(GLenum) + n, 0); GLenum kind = 0; GLsizei got = 0; gl.GetProgramBinary(p, n, &got, &kind, d.data() + sizeof kind); if (gl.GetError() || got <= 0) return;
  memcpy(d.data(), &kind, sizeof kind); d.resize(sizeof kind + got); std::error_code e; std::filesystem::create_directories(gl.kept, e); auto part = file; part += ".part"; { std::ofstream o(part, std::ios::binary); o.write(d.data(), (std::streamsize)d.size()); if (!o) return; } std::filesystem::rename(part, file, e);
}

void Draw::film(const AVFrame* f, int turn, bool mirror, GLuint into, int unit) {
  auto* d = av_pix_fmt_desc_get((AVPixelFormat)f->format); int w = f->width, h = f->height, cw = -((-w) >> d->log2_chroma_w), ch = -((-h) >> d->log2_chroma_h), bps = d->comp[0].depth > 8 ? 2 : 1; bool nv = d->nb_components > 1 && d->comp[1].plane == d->comp[2].plane;
  int uw = turn % 180 ? h : w, uh = turn % 180 ? w : h;
  for (int i = 0; i < (nv ? 2 : 3); i++) {
    bool two = nv && i == 1; int a = i ? cw : w, b = i ? ch : h, size = bps * (two ? 2 : 1), key = a * 70000 + b * 8 + size; GLenum fmt = two ? GL_RG_INTEGER : GL_RED_INTEGER, type = bps == 2 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_BYTE;
    gl.ActiveTexture(GL_TEXTURE0 + i); gl.BindTexture(GL_TEXTURE_2D, planes[i]);
    if (planeKey[i] != key) { gl.TexImage2D(GL_TEXTURE_2D, 0, two ? bps == 2 ? GL_RG16UI : GL_RG8UI : bps == 2 ? GL_R16UI : GL_R8UI, a, b, 0, fmt, type, nullptr); planeKey[i] = key; }
    gl.PixelStorei(GL_UNPACK_ROW_LENGTH, f->linesize[i] / size); gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, a, b, fmt, type, f->data[i]);
  }
  gl.PixelStorei(GL_UNPACK_ROW_LENGTH, 0); if (nv) { gl.ActiveTexture(GL_TEXTURE0 + 2); gl.BindTexture(GL_TEXTURE_2D, planes[0]); }
  gl.ActiveTexture(GL_TEXTURE0 + 3); gl.BindTexture(GL_TEXTURE_2D, into);
  if (auto& s = filmSize[into]; s != std::pair{ uw, uh }) { gl.TexImage2D(GL_TEXTURE_2D, 0, deep ? GL_RGBA16F : GL_RGBA8, uw, uh, 0, GL_RGBA, deep ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr); s = { uw, uh }; }
  gl.BindFramebuffer(GL_FRAMEBUFFER, filmFb); gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, into, 0); gl.BindTexture(GL_TEXTURE_2D, 0);
  gl.UseProgram(filmProg); gl.Viewport(0, 0, uw, uh);
  auto i1 = [&](const char* n, int v) { gl.Uniform1i(gl.GetUniformLocation(filmProg, n), v); };
  i1("a", 0); i1("b", 1); i1("c", 2); gl.Uniform2i(gl.GetUniformLocation(filmProg, "size"), w, h); gl.Uniform2i(gl.GetUniformLocation(filmProg, "csize"), cw, ch); i1("nv", nv); i1("turn", turn); i1("mirror", mirror);
  bool jpeg = f->format == AV_PIX_FMT_YUVJ420P || f->format == AV_PIX_FMT_YUVJ422P || f->format == AV_PIX_FMT_YUVJ444P; i1("full", jpeg || f->color_range == AVCOL_RANGE_JPEG); i1("deep", bps == 1 ? 0 : f->format == AV_PIX_FMT_P010LE ? 2 : 1);
  int m = 0; switch (f->colorspace) { case AVCOL_SPC_BT470BG: case AVCOL_SPC_SMPTE170M: m = 1; break; case AVCOL_SPC_BT2020_NCL: case AVCOL_SPC_BT2020_CL: m = 2; break; case AVCOL_SPC_UNSPECIFIED: m = h < 720 && w < 1280 ? 1 : 0; break; default: break; } i1("matrix", m);
  i1("pq", f->color_trc == AVCOL_TRC_SMPTE2084); gl.DrawArrays(GL_TRIANGLES, 0, 3);
  for (int i = 0; i < 4; i++) { gl.ActiveTexture(GL_TEXTURE0 + i); gl.BindTexture(GL_TEXTURE_2D, bound[i]); }
  gl.ActiveTexture(GL_TEXTURE0 + unit); gl.UseProgram(using_); // as the steps had it
}

void Draw::frame(const json& steps, std::vector<std::pair<Reader*, std::shared_future<Pic>>>& films, std::function<Image(int)> image) {
  int unit = 0; size_t nth = 0; auto num = [](const json& v) { return v.is_number() ? v.get<float>() : 0.f; }; std::vector<float> list; memset(bound, 0, sizeof bound);
  for (int i = 0; i < 8; i++) { gl.ActiveTexture(GL_TEXTURE0 + i); gl.BindTexture(GL_TEXTURE_2D, 0); } gl.ActiveTexture(GL_TEXTURE0); gl.UseProgram(using_);
  auto tx = [&](const json& v) { int i = v.get<int>(); return i ? tex.at(i) : 0u; };
  for (auto& s : steps) {
    const std::string& op = s.at(0).get_ref<const std::string&>(); auto I = [&](int i) { return s.at(i).get<int>(); }; auto F = [&](int i) { return num(s.at(i)); };
    auto floats = [&](int i) { list.clear(); for (auto& v : s.at(i)) list.push_back(num(v)); return (GLsizei)list.size(); };
    if (op == "1f") gl.Uniform1f(loc.at(I(1)), F(2)); else if (op == "2f") gl.Uniform2f(loc.at(I(1)), F(2), F(3)); else if (op == "1i") gl.Uniform1i(loc.at(I(1)), I(2));
    else if (op == "fv") { auto n = floats(2); gl.Uniform1fv(loc.at(I(1)), n, list.data()); } else if (op == "3v") { auto n = floats(2); gl.Uniform3fv(loc.at(I(1)), n / 3, list.data()); } else if (op == "m3") { auto n = floats(2); gl.UniformMatrix3fv(loc.at(I(1)), n / 9, 0, list.data()); }
    else if (op == "u") { unit = I(1); if (unit < 0 || unit > 15) throw std::runtime_error("bad step"); gl.ActiveTexture(GL_TEXTURE0 + unit); } else if (op == "b") { GLuint t = tx(s.at(1)); bound[unit] = t; gl.BindTexture(GL_TEXTURE_2D, t); }
    else if (op == "B") { int f = I(1); gl.BindFramebuffer(GL_FRAMEBUFFER, f ? fb.at(f) : outFb); } else if (op == "V") gl.Viewport(I(1), I(2), I(3), I(4)); else if (op == "d") gl.DrawArrays(GL_TRIANGLES, 0, 3); else if (op == "U") gl.UseProgram(using_ = prog.at(I(1)));
    else if (op == "p") gl.TexParameteri(GL_TEXTURE_2D, I(1), I(2)); else if (op == "m") gl.GenerateMipmap(GL_TEXTURE_2D);
    else if (op == "t") { GLuint t; gl.GenTextures(1, &t); tex[I(1)] = t; } else if (op == "T") { GLuint t = tx(s.at(1)); filmSize.erase(t); gl.DeleteTextures(1, &t); tex.erase(I(1)); }
    else if (op == "f") { GLuint f; gl.GenFramebuffers(1, &f); fb[I(1)] = f; } else if (op == "F") { GLuint f = fb.at(I(1)); gl.DeleteFramebuffers(1, &f); fb.erase(I(1)); }
    else if (op == "A") gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tx(s.at(1)), 0);
    else if (op == "s") gl.TexImage2D(GL_TEXTURE_2D, 0, deep ? GL_RGBA16F : GL_RGBA8, I(1), I(2), 0, GL_RGBA, deep ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);
    else if (op == "i") {
      Image im = image(I(1)); if (I(2)) for (size_t k = 0; k + 3 < im.px.size(); k += 4) { int a = im.px[k + 3]; for (int c = 0; c < 3; c++) im.px[k + c] = (uint8_t)((im.px[k + c] * a + 127) / 255); }
      gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, im.w, im.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, im.px.data());
    }
    else if (op == "v") { auto& [r, fut] = films.at(nth++); while (fut.wait_for(std::chrono::milliseconds(50)) != std::future_status::ready) halt.check(); Pic p = fut.get(); film(p.get(), r->turn, r->mirror, bound[unit], unit); }
    else if (op == "P") prog[I(1)] = program(s.at(2).get<std::string>(), s.at(3).get<std::string>()); else if (op == "D") { if (using_ == prog.at(I(1))) using_ = 0; keep(prog.at(I(1))); gl.DeleteProgram(prog.at(I(1))); prog.erase(I(1)); }
    else if (op == "l") loc[I(1)] = gl.GetUniformLocation(prog.at(I(2)), s.at(3).get<std::string>().c_str());
    else if (op == "c") gl.ClearColor(F(1), F(2), F(3), F(4)); else if (op == "C") gl.Clear(GL_COLOR_BUFFER_BIT); else if (op == "e") gl.Enable(I(1)); else if (op == "E") gl.Disable(I(1));
    else if (op == "x") gl.Scissor(I(1), I(2), I(3), I(4)); else if (op == "y") gl.BlendColor(F(1), F(2), F(3), F(4)); else if (op == "z") gl.BlendFunc(I(1), I(2)); else if (op == "g") { gl.Flush(); halt.check(); } else if (op == "q") { }
    else throw std::runtime_error("This render module is too old for this Syn: get the new one");
  }
  check("drawing");
}

void Draw::fetch(const std::function<Pic()>& blank, const std::function<void(Pic)>& done, bool all) {
  auto one = [&] {
    auto& r = ring[tail]; gl.BindBuffer(GL_PIXEL_PACK_BUFFER, r.buf); auto* m = (const uint8_t*)gl.MapBufferRange(GL_PIXEL_PACK_BUFFER, 0, bytes, GL_MAP_READ_BIT); if (!m) { check("reading back"); throw std::runtime_error("The picture could not be read back"); }
    Pic f = blank(); for (size_t i = 0; i < pack.size(); i++) { auto& p = pack[i]; for (int y = 0; y < p.h; y++) memcpy(f->data[i] + (ptrdiff_t)y * f->linesize[i], m + p.at + (size_t)y * p.w * 4, p.row); }
    gl.UnmapBuffer(GL_PIXEL_PACK_BUFFER); gl.BindBuffer(GL_PIXEL_PACK_BUFFER, 0); tail = (tail + 1) % ring.size(); flying--; done(f);
  };
  if (all) { while (flying) one(); return; }
  if (flying == ring.size()) one();
  gl.UseProgram(packProg); gl.ActiveTexture(GL_TEXTURE0); gl.BindTexture(GL_TEXTURE_2D, outTex); auto at = [&](const char* n) { return gl.GetUniformLocation(packProg, n); };
  bool wide = av_pix_fmt_desc_get(out)->comp[0].depth > 8; gl.Uniform1i(at("s"), 0); gl.Uniform2i(at("size"), W, H); gl.Uniform1i(at("wide"), wide); gl.Uniform1i(at("high"), out == AV_PIX_FMT_P010LE ? 6 : 0); gl.Uniform2i(at("sub"), 2, out == AV_PIX_FMT_YUV422P10LE ? 1 : 2);
  gl.BindBuffer(GL_PIXEL_PACK_BUFFER, ring[head].buf);
  for (auto& p : pack) { gl.BindFramebuffer(GL_FRAMEBUFFER, p.fb); gl.Viewport(0, 0, p.w, p.h); gl.Uniform1i(at("comp"), p.comp); gl.DrawArrays(GL_TRIANGLES, 0, 3); gl.ReadPixels(0, 0, p.w, p.h, GL_RGBA, GL_UNSIGNED_BYTE, (void*)(intptr_t)p.at); }
  gl.BindBuffer(GL_PIXEL_PACK_BUFFER, 0); gl.Flush(); head = (head + 1) % ring.size(); flying++; check("reading back");
}

/* Plays the drawing steps Syn's page wrote down (js/native.js): the page works out what to draw, this draws it. No effect is known here, so
   new ones need no new render module. */
#pragma once
#include <map>
#include <unordered_map>
#include <functional>
#include <nlohmann/json.hpp>
#include "gl.h"
#include "media.h"

struct Image { int w = 0, h = 0; std::vector<uint8_t> px; };

class Draw {
public:
  Draw(GL& g, int w, int h, bool deep, AVPixelFormat out, Halt& halt);
  ~Draw();
  /* One frame: its steps, the clips' pictures in the order the steps ask for them, and stills by number. */
  void frame(const nlohmann::json& steps, std::vector<std::pair<Reader*, std::shared_future<Pic>>>& films, std::function<Image(int)> image);
  /* Take the finished picture back from the graphics chip. A few are on their way at a time; done() gets them in order. */
  void fetch(const std::function<Pic()>& blank, const std::function<void(Pic)>& done, bool all = false);
private:
  struct Plane { GLuint tex, fb; int w, h, at, comp, row; };
  GLuint program(const std::string& vs, const std::string& fs); void keep(GLuint p); std::map<GLuint, std::filesystem::path> fresh; void film(const AVFrame* f, int turn, bool mirror, GLuint into, int unit); void check(const char* where);
  GL& gl; int W, H; bool deep; AVPixelFormat out; Halt& halt;
  std::unordered_map<int, GLuint> tex, fb, prog; std::unordered_map<int, GLint> loc; GLuint outTex = 0, outFb = 0, filmFb = 0, filmProg = 0, packProg = 0, planes[3] = {}; int planeKey[3] = {};
  std::map<GLuint, std::pair<int, int>> filmSize; std::vector<Plane> pack; int bytes = 0; struct Wait { GLuint buf; bool full; }; std::vector<Wait> ring; size_t head = 0, tail = 0, flying = 0; GLuint bound[32] = {}, using_ = 0;
};

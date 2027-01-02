/* Reading clips and writing the finished video, with FFmpeg. */
#pragma once
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/opt.h>
#include <libavutil/imgutils.h>
#include <libavutil/display.h>
#include <libavutil/hwcontext.h>
#include <libavutil/pixdesc.h>
#include <libavutil/channel_layout.h>
#include <libavutil/spherical.h>
#include <libavutil/stereo3d.h>
#include <libswscale/swscale.h>
}
#include <functional>
#include <future>
#include <memory>
#include <thread>
#include <vector>
#include "util.h"

using Pic = std::shared_ptr<AVFrame>;

/* One clip, read on a thread of its own: it is told well ahead which moments are wanted, in order, and has them ready. */
class Reader {
public:
  Reader(std::string path, Halt& h);
  ~Reader();
  std::shared_future<Pic> want(double t); // seconds from the clip's first picture
  void end() { asks.end(); }              // no more is wanted: let go of the decoder when all is delivered
  int turn = 0; bool mirror = false;      // clockwise, known once the first picture is there
private:
  struct Ask { double t; std::promise<Pic> p; };
  void run(); void open(bool hardware); void shut(); Pic at(double t); Pic next(); bool feed(); double time(const AVFrame*) const;
  std::string path; Halt& halt; Row<std::shared_ptr<Ask>> asks; std::thread th;
  AVFormatContext* in = nullptr; AVCodecContext* dec = nullptr; AVBufferRef* hw = nullptr; AVPacket* pkt = nullptr; SwsContext* sws = nullptr;
  int stream = -1; double first = 0; Pic now, then; bool drained = false, over = false, hard = false;
};

struct Way { const char *encoder; AVPixelFormat pix; };
struct Format { const char *id, *name, *ext; bool deep; bool rate; std::vector<Way> ways; const Way* found = nullptr; };
/* All formats, with the quickest encoder that works on this PC in each. */
std::vector<Format>& formats();
void lookForEncoders();

struct Sound { int rate = 0; std::mutex m; std::condition_variable cv; std::vector<float> data; bool done = true; }; // left, right, left, ...

class Writer {
public:
  Writer(const std::string& path, const Format& f, int w, int h, int fps, int64_t bitrate, Sound& s, Halt& halt, const std::string& vr = ""); // vr: "360" all round, "360tb" the same with the left eye above the right, "180lr" the front half with the left eye beside the right
  ~Writer();
  Pic blank(); void write(Pic p); void finish();
  AVPixelFormat pix; std::string encoder;
private:
  void send(AVCodecContext* c, AVStream* s, AVFrame* f); void feedSound(double until);
  AVFormatContext* out = nullptr; AVCodecContext *v = nullptr, *a = nullptr; AVStream *vs = nullptr, *as = nullptr; AVPacket* pkt = nullptr; Sound& sound; Halt& halt; int64_t heard = 0, seen = 0;
};
std::string fault(int e);

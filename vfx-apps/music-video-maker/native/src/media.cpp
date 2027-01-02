#include "media.h"
#include <cmath>
#include <algorithm>
#include <cstring>

std::string fault(int e) { char b[128] = {}; av_strerror(e, b, sizeof b); return b; }
static void must(int e, const char* what) { if (e < 0) throw std::runtime_error(std::string(what) + ": " + fault(e)); }
static Pic pic() { return Pic(av_frame_alloc(), [](AVFrame* f) { av_frame_free(&f); }); }

// ---------- reading ----------
Reader::Reader(std::string p, Halt& h) : path(std::move(p)), halt(h), asks(100000, h), th([this] { run(); }) {}
Reader::~Reader() { asks.end(); if (th.joinable()) th.join(); }
std::shared_future<Pic> Reader::want(double t) { auto a = std::make_shared<Ask>(); a->t = t; auto f = a->p.get_future().share(); asks.push(a); return f; }

static AVPixelFormat pickHard(AVCodecContext*, const AVPixelFormat* list) {
  for (auto* p = list; *p != AV_PIX_FMT_NONE; ++p) if (*p == AV_PIX_FMT_D3D11) return *p;
  return AV_PIX_FMT_NONE; // the next try is without
}
void Reader::shut() { now = then = nullptr; avcodec_free_context(&dec); avformat_close_input(&in); av_buffer_unref(&hw); av_packet_free(&pkt); sws_freeContext(sws); sws = nullptr; drained = over = false; }
void Reader::open(bool hardware) {
  shut(); hard = false; pkt = av_packet_alloc();
  must(avformat_open_input(&in, path.c_str(), nullptr, nullptr), "The clip cannot be opened"); must(avformat_find_stream_info(in, nullptr), "The clip cannot be read");
  const AVCodec* c = nullptr; stream = av_find_best_stream(in, AVMEDIA_TYPE_VIDEO, -1, -1, &c, 0); must(stream, "There is no picture in the clip");
  AVStream* s = in->streams[stream]; for (unsigned i = 0; i < in->nb_streams; i++) if ((int)i != stream) in->streams[i]->discard = AVDISCARD_ALL;
  dec = avcodec_alloc_context3(c); must(avcodec_parameters_to_context(dec, s->codecpar), "The clip cannot be read"); dec->pkt_timebase = s->time_base;
#ifdef _WIN32
  if (hardware) for (int i = 0; auto* h = avcodec_get_hw_config(c, i); i++) if (h->device_type == AV_HWDEVICE_TYPE_D3D11VA && (h->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX)) {
    if (av_hwdevice_ctx_create(&hw, AV_HWDEVICE_TYPE_D3D11VA, nullptr, nullptr, 0) >= 0) { dec->hw_device_ctx = av_buffer_ref(hw); dec->get_format = pickHard; dec->extra_hw_frames = 4; hard = true; }
    break;
  }
#else
  (void)hardware; (void)pickHard;
#endif
  if (!hard) { dec->thread_count = 0; dec->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE; }
  must(avcodec_open2(dec, c, nullptr), "The clip cannot be decoded");
  const int32_t* m = nullptr;
#if LIBAVFORMAT_VERSION_MAJOR >= 61
  if (auto* d = av_packet_side_data_get(s->codecpar->coded_side_data, s->codecpar->nb_coded_side_data, AV_PKT_DATA_DISPLAYMATRIX)) m = (const int32_t*)d->data;
#else
  m = (const int32_t*)av_stream_get_side_data(s, AV_PKT_DATA_DISPLAYMATRIX, nullptr);
#endif
  turn = 0; mirror = false;
  if (m) { int32_t k[9]; memcpy(k, m, sizeof k); if ((double)k[0] * k[4] - (double)k[1] * k[3] < 0) { mirror = true; av_display_matrix_flip(k, 1, 0); } double r = av_display_rotation_get(k); if (!std::isnan(r)) turn = (((int)std::lround(-r / 90) % 4) + 4) % 4 * 90; }
  then = next(); if (!then) throw std::runtime_error("No picture could be decoded"); first = time(then.get());
  if (s->start_time != AV_NOPTS_VALUE) { double b = s->start_time * av_q2d(s->time_base); if (b < first) first = b; }
}
double Reader::time(const AVFrame* f) const { return (f->best_effort_timestamp == AV_NOPTS_VALUE ? f->pts : f->best_effort_timestamp) * av_q2d(in->streams[stream]->time_base); }
bool Reader::feed() {
  for (;;) {
    halt.check(); int e = av_read_frame(in, pkt);
    if (e < 0) { if (drained) return false; drained = true; avcodec_send_packet(dec, nullptr); return true; }
    if (pkt->stream_index != stream) { av_packet_unref(pkt); continue; }
    e = avcodec_send_packet(dec, pkt); av_packet_unref(pkt); if (e < 0 && e != AVERROR_INVALIDDATA && hard) throw std::runtime_error(fault(e)); return true;
  }
}
Pic Reader::next() {
  for (;;) {
    auto f = pic(); int e = avcodec_receive_frame(dec, f.get());
    if (e == AVERROR(EAGAIN)) { if (!feed()) return nullptr; continue; }
    if (e == AVERROR_EOF) return nullptr;
    must(e, "The clip cannot be decoded");
    if (f->hw_frames_ctx) { auto g = pic(); must(av_hwframe_transfer_data(g.get(), f.get(), 0), "The clip cannot be decoded"); av_frame_copy_props(g.get(), f.get()); f = g; }
    // the drawing knows the usual ways of storing colours; the rest is brought to one of them
    switch (f->format) {
      case AV_PIX_FMT_YUV420P: case AV_PIX_FMT_YUVJ420P: case AV_PIX_FMT_YUV422P: case AV_PIX_FMT_YUVJ422P: case AV_PIX_FMT_YUV444P: case AV_PIX_FMT_YUVJ444P: case AV_PIX_FMT_NV12: case AV_PIX_FMT_P010LE: case AV_PIX_FMT_YUV420P10LE: case AV_PIX_FMT_YUV422P10LE: case AV_PIX_FMT_YUV444P10LE: return f;
      default: {
        auto g = pic(); g->format = AV_PIX_FMT_YUV444P10LE; g->width = f->width; g->height = f->height; must(av_frame_get_buffer(g.get(), 0), "Out of memory");
        sws = sws_getCachedContext(sws, f->width, f->height, (AVPixelFormat)f->format, f->width, f->height, AV_PIX_FMT_YUV444P10LE, SWS_BILINEAR, nullptr, nullptr, nullptr); if (!sws) throw std::runtime_error("The clip's colours cannot be read");
        bool rgb = av_pix_fmt_desc_get((AVPixelFormat)f->format)->flags & AV_PIX_FMT_FLAG_RGB; int full = f->color_range == AVCOL_RANGE_JPEG; const int* c = sws_getCoefficients(rgb ? SWS_CS_ITU709 : SWS_CS_DEFAULT); sws_setColorspaceDetails(sws, c, full, c, full, 0, 1 << 16, 1 << 16);
        sws_scale(sws, f->data, f->linesize, 0, f->height, g->data, g->linesize); av_frame_copy_props(g.get(), f.get()); if (rgb) g->colorspace = AVCOL_SPC_BT709; return g;
      }
    }
  }
}
/* The last picture not after t. */
Pic Reader::at(double t) {
  t += first + 1e-6;
  double seen = now ? time(now.get()) : -1e18;
  if ((now && t < seen) || (then && t > time(then.get()) + 2)) {
    int64_t ts = (int64_t)std::floor(t / av_q2d(in->streams[stream]->time_base));
    if (av_seek_frame(in, stream, ts, AVSEEK_FLAG_BACKWARD) >= 0) { avcodec_flush_buffers(dec); drained = over = false; now = nullptr; then = next(); if (!then) over = true; }
  }
  while (!over && then && time(then.get()) <= t) { now = then; then = next(); if (!then) over = true; }
  return now ? now : then;
}
void Reader::run() {
  std::shared_ptr<Ask> a;
  try {
    bool ready = false;
    for (;;) {
      auto x = asks.pop(); if (!x) break; a = *x;
      if (!ready) { try { open(true); } catch (Stopped&) { throw; } catch (std::exception&) { open(false); } ready = true; }
      Pic p; try { p = at(a->t); } catch (Stopped&) { throw; } catch (std::exception&) { if (!hard) throw; open(false); p = at(a->t); }
      if (!p) throw std::runtime_error("No picture could be decoded");
      a->p.set_value(p); a = nullptr;
    }
  } catch (Stopped&) { } catch (std::exception& e) { halt.fail(e.what()); }
  if (a) try { a->p.set_exception(std::make_exception_ptr(Stopped())); } catch (...) { }
  shut();
}

// ---------- writing ----------
std::vector<Format>& formats() {
  const auto N = AV_PIX_FMT_NV12, P = AV_PIX_FMT_P010LE, Y = AV_PIX_FMT_YUV420P, Y10 = AV_PIX_FMT_YUV420P10LE, Y2 = AV_PIX_FMT_YUV422P10LE;
  static std::vector<Format> f = {
    { "h264", "H.264", "mp4", false, true, { { "h264_nvenc", N }, { "h264_amf", N }, { "h264_qsv", N }, { "libx264", Y } } },
    { "hevc", "HEVC", "mp4", false, true, { { "hevc_nvenc", N }, { "hevc_amf", N }, { "hevc_qsv", N }, { "libx265", Y } } },
    { "hevc10", "HEVC 10-bit", "mp4", true, true, { { "hevc_nvenc", P }, { "hevc_amf", P }, { "hevc_qsv", P }, { "libx265", Y10 } } },
    { "av1", "AV1 10-bit", "mp4", true, true, { { "av1_nvenc", P }, { "av1_amf", P }, { "av1_qsv", P }, { "libsvtav1", Y10 } } },
    { "prores", "ProRes 422 HQ", "mov", true, false, { { "prores_ks", Y2 } } },
    { "dnxhr", "DNxHR HQX", "mov", true, false, { { "dnxhd", Y2 } } },
  };
  return f;
}
static AVCodecContext* tryOpen(const Way& w, const std::string& id, int W, int H, int fps, int64_t bits, bool header, int* err) {
  const AVCodec* c = avcodec_find_encoder_by_name(w.encoder); if (!c) { *err = AVERROR_ENCODER_NOT_FOUND; return nullptr; }
  AVCodecContext* v = avcodec_alloc_context3(c); std::string e = w.encoder; auto set = [&](const char* k, const char* x) { av_opt_set(v->priv_data, k, x, 0); };
  v->width = W; v->height = H; v->pix_fmt = w.pix; v->time_base = { 1, fps }; v->framerate = { fps, 1 }; v->sample_aspect_ratio = { 1, 1 }; v->thread_count = 0;
  v->color_primaries = AVCOL_PRI_BT709; v->color_trc = AVCOL_TRC_BT709; v->colorspace = AVCOL_SPC_BT709; v->color_range = AVCOL_RANGE_MPEG; if (header) v->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
  if (id == "prores") { set("profile", "hq"); set("vendor", "apl0"); } else if (id == "dnxhr") set("profile", "dnxhr_hqx");
  else {
    v->bit_rate = bits; v->rc_max_rate = bits * 3 / 2; v->rc_buffer_size = (int)std::min<int64_t>(bits * 2, 1000000000); v->gop_size = fps * 2;
    if (e.find("nvenc") != std::string::npos) { set("preset", "p5"); set("tune", "hq"); set("rc", "vbr"); set("spatial-aq", "1"); if (id == "hevc10") set("profile", "main10"); }
    else if (e.find("amf") != std::string::npos) { set("quality", "quality"); set("rc", "vbr_peak"); if (id == "hevc10") { set("bitdepth", "10"); set("profile", "main10"); } }
    else if (e.find("qsv") != std::string::npos) { set("preset", "slow"); if (id == "hevc10") set("profile", "main10"); }
    else if (e == "libx264") set("preset", "medium"); else if (e == "libx265") { set("preset", "fast"); set("x265-params", "log-level=error"); }
    else if (e == "libsvtav1") { set("preset", "8"); v->rc_max_rate = 0; v->rc_buffer_size = 0; }
    if (id.rfind("hevc", 0) == 0) v->codec_tag = MKTAG('h', 'v', 'c', '1');
  }
  *err = avcodec_open2(v, c, nullptr); if (*err < 0) avcodec_free_context(&v);
  return v;
}
void lookForEncoders() { for (auto& f : formats()) { f.found = nullptr; for (auto& w : f.ways) { int e; if (auto* v = tryOpen(w, f.id, 1920, 1080, 30, 20000000, true, &e)) { avcodec_free_context(&v); f.found = &w; break; } } } }

Writer::Writer(const std::string& path, const Format& f, int w, int h, int fps, int64_t bits, Sound& s, Halt& ht, const std::string& vr) : sound(s), halt(ht) {
  must(avformat_alloc_output_context2(&out, nullptr, f.ext, path.c_str()), "The file cannot be made"); bool gh = out->oformat->flags & AVFMT_GLOBALHEADER;
  int e = 0; const Way* used = nullptr; bool from = false; // one that works at 1080p may refuse this size: then the next
  for (auto& x : f.ways) { if (&x == f.found) from = true; if (from && (v = tryOpen(x, f.id, w, h, fps, bits, gh, &e))) { used = &x; break; } }
  if (!v) throw std::runtime_error(std::string("This PC cannot make ") + f.name + " at this size: " + fault(e));
  pix = used->pix; encoder = used->encoder;
  vs = avformat_new_stream(out, nullptr); must(avcodec_parameters_from_context(vs->codecpar, v), "The file cannot be made"); vs->time_base = v->time_base; vs->avg_frame_rate = v->framerate;
  if (vr == "360" || vr == "360tb" || vr == "180lr") {
    // what YouTube and headset players read to know the picture is a sphere (the boxes sv3d and st3d; FFmpeg writes them in MP4 only, and only when allowed to)
    out->strict_std_compliance = FF_COMPLIANCE_UNOFFICIAL; auto* par = vs->codecpar; size_t n = 0;
    if (auto* sp = av_spherical_alloc(&n)) {
      sp->projection = AV_SPHERICAL_EQUIRECTANGULAR; if (vr == "180lr") { sp->projection = AV_SPHERICAL_EQUIRECTANGULAR_TILE; sp->bound_left = sp->bound_right = 0x40000000; } // the front half: a quarter of the way round is left out on each side
      if (!av_packet_side_data_add(&par->coded_side_data, &par->nb_coded_side_data, AV_PKT_DATA_SPHERICAL, sp, n, 0)) av_free(sp);
    }
    if (vr != "360") if (auto* st = av_stereo3d_alloc_size(&n)) {
      st->type = vr == "360tb" ? AV_STEREO3D_TOPBOTTOM : AV_STEREO3D_SIDEBYSIDE; // the left eye is above, or to the left
      if (!av_packet_side_data_add(&par->coded_side_data, &par->nb_coded_side_data, AV_PKT_DATA_STEREO3D, st, n, 0)) av_free(st);
    }
  }
  if (sound.rate) {
    bool raw = !strcmp(f.ext, "mov"); const AVCodec* c = avcodec_find_encoder(raw ? AV_CODEC_ID_PCM_S24LE : AV_CODEC_ID_AAC); a = avcodec_alloc_context3(c);
    a->sample_rate = sound.rate; a->sample_fmt = raw ? AV_SAMPLE_FMT_S32 : AV_SAMPLE_FMT_FLTP; av_channel_layout_default(&a->ch_layout, 2); a->time_base = { 1, sound.rate }; if (!raw) a->bit_rate = 320000; if (gh) a->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    must(avcodec_open2(a, c, nullptr), "The sound cannot be written"); as = avformat_new_stream(out, nullptr); must(avcodec_parameters_from_context(as->codecpar, a), "The sound cannot be written"); as->time_base = a->time_base;
  }
  must(avio_open(&out->pb, path.c_str(), AVIO_FLAG_WRITE), "The file cannot be made");
  AVDictionary* o = nullptr; av_dict_set(&o, "movflags", "+faststart+write_colr", 0); e = avformat_write_header(out, &o); av_dict_free(&o); must(e, "The file cannot be made"); pkt = av_packet_alloc();
}
Writer::~Writer() { avcodec_free_context(&v); avcodec_free_context(&a); av_packet_free(&pkt); if (out) { if (out->pb) avio_closep(&out->pb); avformat_free_context(out); } }
Pic Writer::blank() { auto f = pic(); f->format = pix; f->width = v->width; f->height = v->height; must(av_frame_get_buffer(f.get(), 0), "Out of memory"); f->colorspace = v->colorspace; f->color_range = v->color_range; f->color_primaries = v->color_primaries; f->color_trc = v->color_trc; return f; }
void Writer::send(AVCodecContext* c, AVStream* s, AVFrame* f) {
  must(avcodec_send_frame(c, f), "The encoder stopped");
  for (;;) { int e = avcodec_receive_packet(c, pkt); if (e == AVERROR(EAGAIN) || e == AVERROR_EOF) return; must(e, "The encoder stopped"); pkt->stream_index = s->index; if (c == v && !pkt->duration) pkt->duration = 1; av_packet_rescale_ts(pkt, c->time_base, s->time_base); must(av_interleaved_write_frame(out, pkt), "The file cannot be written (is the disk full?)"); }
}
void Writer::feedSound(double until) {
  if (!a) return;
  const int n = a->frame_size ? a->frame_size : 4096;
  while ((double)heard / a->sample_rate < until) {
    auto f = pic(); f->format = a->sample_fmt; f->sample_rate = a->sample_rate; av_channel_layout_copy(&f->ch_layout, &a->ch_layout); int k;
    {
      std::unique_lock<std::mutex> l(sound.m); while (!sound.done && (int64_t)sound.data.size() / 2 < heard + n) { halt.check(); sound.cv.wait_for(l, std::chrono::milliseconds(50)); }
      k = (int)std::min<int64_t>(n, (int64_t)sound.data.size() / 2 - heard); if (k <= 0) return; f->nb_samples = k; must(av_frame_get_buffer(f.get(), 0), "Out of memory"); const float* d = sound.data.data() + heard * 2;
      if (a->sample_fmt == AV_SAMPLE_FMT_S32) { auto* q = (int32_t*)f->data[0]; for (int i = 0; i < 2 * k; i++) q[i] = (int32_t)std::lround(std::clamp((double)d[i], -1.0, 1.0) * 2147483392.0); }
      else for (int i = 0; i < k; i++) { ((float*)f->data[0])[i] = d[2 * i]; ((float*)f->data[1])[i] = d[2 * i + 1]; }
    }
    f->pts = heard; heard += k; send(a, as, f.get());
  }
}
void Writer::write(Pic p) { p->pts = seen; feedSound((double)(seen + 1) * v->time_base.num / v->time_base.den); send(v, vs, p.get()); seen++; }
void Writer::finish() { feedSound(1e18); send(v, vs, nullptr); if (a) send(a, as, nullptr); must(av_write_trailer(out), "The file cannot be finished (is the disk full?)"); must(avio_closep(&out->pb), "The file cannot be finished (is the disk full?)"); }

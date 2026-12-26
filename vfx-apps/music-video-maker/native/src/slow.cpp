/* Smoother slow motion. The wanted part of the clip is written as pictures, RIFE makes those in between, and the row is written as a new clip
   with the pictures as close in time as the old ones were: so it is `factor` times as long, and played `factor` times as fast it is the old part.

   Phones that cannot keep up fill the film with copies of the picture before. A copy stands for a picture that was never taken, so going
   through it gives a halt and then a jump. Copies are found (far less change than around them) and made anew from their true neighbours. */
#include "slow.h"
#include "job.h"
#include "media.h"
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstring>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <spawn.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/wait.h>
extern char** environ;
#endif
namespace fs = std::filesystem;

static void must(int e, const char* what) { if (e < 0) throw std::runtime_error(std::string(what) + ": " + fault(e)); }
static Pic pic() { return Pic(av_frame_alloc(), [](AVFrame* f) { av_frame_free(&f); }); }

fs::path rifeProgram(const fs::path& folder) {
  std::error_code e; fs::path p = folder /
#ifdef _WIN32
    "rife-ncnn-vulkan.exe";
#else
    "rife-ncnn-vulkan";
#endif
  return fs::exists(p, e) && fs::exists(folder / "rife-v4.26" / "flownet.bin", e) ? p : fs::path();
}

/* Runs a program without a window until it ends or the work is stopped. What it says goes to `log`. Its exit code. */
static int runProgram(const fs::path& exe, const std::vector<std::string>& args, const fs::path& log, Halt& halt) {
#ifdef _WIN32
  auto wide = [](const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n); return w; };
  std::wstring line = L"\"" + exe.wstring() + L"\""; for (auto& a : args) { std::wstring w = wide(a); if (!w.empty() && w.back() == L'\\') w += L'\\'; line += L" \"" + w + L"\""; }
  SECURITY_ATTRIBUTES sa{ sizeof sa, nullptr, TRUE }; HANDLE out = CreateFileW(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr), nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
  STARTUPINFOW si{}; si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = nul; si.hStdOutput = out; si.hStdError = out; PROCESS_INFORMATION pi{};
  SetLastError(0); BOOL ok = CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, exe.parent_path().c_str(), &si, &pi); CloseHandle(out); CloseHandle(nul);
  if (!ok) throw std::runtime_error(GetLastError() == 4551 ? "Windows (Smart App Control) does not let the program that makes the pictures in between start" : "The program that makes the pictures in between could not be started");
  DWORD code = 1; for (;;) { if (WaitForSingleObject(pi.hProcess, 100) == WAIT_OBJECT_0) break; if (halt.on) { TerminateProcess(pi.hProcess, 1); WaitForSingleObject(pi.hProcess, 5000); break; } }
  GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); halt.check(); return (int)code;
#else
  std::vector<std::string> all = { exe.string() }; all.insert(all.end(), args.begin(), args.end()); std::vector<char*> v; for (auto& a : all) v.push_back(a.data()); v.push_back(nullptr);
  posix_spawn_file_actions_t fa; posix_spawn_file_actions_init(&fa); posix_spawn_file_actions_addopen(&fa, 1, log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644); posix_spawn_file_actions_adddup2(&fa, 1, 2);
  pid_t pid; int e = posix_spawn(&pid, exe.c_str(), &fa, nullptr, v.data(), environ); posix_spawn_file_actions_destroy(&fa); if (e) throw std::runtime_error("The program that makes the pictures in between could not be started");
  int st = 0; for (;;) { if (waitpid(pid, &st, WNOHANG) == pid) break; if (halt.on) { kill(pid, SIGKILL); waitpid(pid, &st, 0); break; } std::this_thread::sleep_for(std::chrono::milliseconds(100)); }
  halt.check(); return WIFEXITED(st) ? WEXITSTATUS(st) : 1;
#endif
}
static std::string lastLines(const fs::path& log) { std::ifstream f(log, std::ios::binary); std::string s((std::istreambuf_iterator<char>(f)), {}); while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back(); size_t at = s.rfind('\n'); s = at == std::string::npos ? s : s.substr(at + 1); if (s.size() > 200) s.resize(200); return s; }

/* Pictures as PNG files, to RIFE and back. */
struct Png {
  AVCodecContext* enc = nullptr; AVCodecContext* dec = nullptr; AVPacket* pkt = av_packet_alloc();
  ~Png() { avcodec_free_context(&enc); avcodec_free_context(&dec); av_packet_free(&pkt); }
  void write(const fs::path& to, const uint8_t* rgb, int w, int h) {
    if (!enc) { const AVCodec* c = avcodec_find_encoder(AV_CODEC_ID_PNG); if (!c) throw std::runtime_error("This FFmpeg cannot write pictures"); enc = avcodec_alloc_context3(c); enc->width = w; enc->height = h; enc->pix_fmt = AV_PIX_FMT_RGB24; enc->time_base = { 1, 25 }; enc->compression_level = 1; must(avcodec_open2(enc, c, nullptr), "The pictures cannot be written"); }
    auto f = pic(); f->format = AV_PIX_FMT_RGB24; f->width = w; f->height = h; must(av_frame_get_buffer(f.get(), 0), "Out of memory"); for (int y = 0; y < h; y++) memcpy(f->data[0] + (size_t)y * f->linesize[0], rgb + (size_t)y * w * 3, (size_t)w * 3);
    must(avcodec_send_frame(enc, f.get()), "The pictures cannot be written"); must(avcodec_receive_packet(enc, pkt), "The pictures cannot be written");
    std::ofstream o(to, std::ios::binary); o.write((const char*)pkt->data, pkt->size); o.close(); av_packet_unref(pkt); if (!o) throw std::runtime_error("The pictures cannot be written (is the disk full?)");
  }
  Pic read(const fs::path& from) {
    std::ifstream i(from, std::ios::binary); std::string d((std::istreambuf_iterator<char>(i)), {}); if (d.empty()) throw std::runtime_error("A picture in between is missing");
    if (!dec) { const AVCodec* c = avcodec_find_decoder(AV_CODEC_ID_PNG); if (!c) throw std::runtime_error("This FFmpeg cannot read pictures"); dec = avcodec_alloc_context3(c); must(avcodec_open2(dec, c, nullptr), "The pictures cannot be read"); }
    must(av_new_packet(pkt, (int)d.size()), "Out of memory"); memcpy(pkt->data, d.data(), d.size()); int e = avcodec_send_packet(dec, pkt); av_packet_unref(pkt); must(e, "A picture in between cannot be read");
    auto f = pic(); must(avcodec_receive_frame(dec, f.get()), "A picture in between cannot be read"); return f;
  }
};

static std::string number(int64_t n) { char b[32]; snprintf(b, sizeof b, "%08lld.png", (long long)n); return b; }

void Slow::run(const fs::path& rife, const fs::path& work, const fs::path& folder) {
  auto t0 = std::chrono::steady_clock::now(); std::error_code ec; fs::path inD = work / "in", outD = work / "out", log = work / "rife.txt", part;
  auto say = [&](const std::string& s, int64_t of = 1) { std::lock_guard<std::mutex> l(m); stage = s; done = 0; total = std::max<int64_t>(1, of); };
  AVFormatContext* in = nullptr; AVCodecContext* dec = nullptr; AVPacket* pkt = nullptr; SwsContext* sws = nullptr, *small = nullptr, *back = nullptr; AVFormatContext* of = nullptr; AVCodecContext* enc = nullptr;
  try {
    fs::remove_all(work, ec); fs::create_directories(inD); fs::create_directories(outD);
    fs::path exe = rifeProgram(rife); if (exe.empty()) throw std::runtime_error("The part that makes the pictures in between is missing: install Syn++ again");
    std::string model = utf8(rife / "rife-v4.26");

    // ---------- 1. the wanted pictures, upright, no larger than asked ----------
    must(avformat_open_input(&in, utf8(file).c_str(), nullptr, nullptr), "The clip cannot be opened"); must(avformat_find_stream_info(in, nullptr), "The clip cannot be read");
    const AVCodec* c = nullptr; int stream = av_find_best_stream(in, AVMEDIA_TYPE_VIDEO, -1, -1, &c, 0); must(stream, "There is no picture in the clip");
    AVStream* s = in->streams[stream]; for (unsigned i = 0; i < in->nb_streams; i++) if ((int)i != stream) in->streams[i]->discard = AVDISCARD_ALL;
    dec = avcodec_alloc_context3(c); must(avcodec_parameters_to_context(dec, s->codecpar), "The clip cannot be read"); dec->pkt_timebase = s->time_base; dec->thread_count = 0; dec->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE; must(avcodec_open2(dec, c, nullptr), "The clip cannot be decoded");
    AVRational rate = s->avg_frame_rate.num > 0 && s->avg_frame_rate.den > 0 ? s->avg_frame_rate : s->r_frame_rate; if (rate.num <= 0 || rate.den <= 0) throw std::runtime_error("The clip does not say how fast it was filmed");
    double f = av_q2d(rate), tb = av_q2d(s->time_base); int turn = 0; bool mirror = false; const int32_t* dm = nullptr;
#if LIBAVFORMAT_VERSION_MAJOR >= 61
    if (auto* d = av_packet_side_data_get(s->codecpar->coded_side_data, s->codecpar->nb_coded_side_data, AV_PKT_DATA_DISPLAYMATRIX)) dm = (const int32_t*)d->data;
#else
    dm = (const int32_t*)av_stream_get_side_data(s, AV_PKT_DATA_DISPLAYMATRIX, nullptr);
#endif
    if (dm) { int32_t k[9]; memcpy(k, dm, sizeof k); if ((double)k[0] * k[4] - (double)k[1] * k[3] < 0) { mirror = true; av_display_matrix_flip(k, 1, 0); } double r = av_display_rotation_get(k); if (!std::isnan(r)) turn = (((int)std::lround(-r / 90) % 4) + 4) % 4 * 90; }
    int64_t f0 = std::max<int64_t>(0, std::llround(start * f)), want = std::llround(end * f) - f0; if (want < 2) throw std::runtime_error("This part is too short"); if (want * factor > 40000) throw std::runtime_error("This part is too long");
    double first = s->start_time != AV_NOPTS_VALUE ? s->start_time * tb : 0, from0 = first + f0 / f; // file time of the first wanted picture
    pkt = av_packet_alloc(); av_seek_frame(in, stream, (int64_t)std::floor((from0 - 0.001) / tb), AVSEEK_FLAG_BACKWARD);
    int w = 0, h = 0, W = 0, H = 0, tw = 96, th = 0; std::vector<uint8_t> flat, up, grey, before; std::vector<double> diffs; Png png; int64_t n = 0; bool drained = false, got = false; say("Reading the clip", want);
    while (n < want) {
      halt.check(); auto fr = pic(); int e = avcodec_receive_frame(dec, fr.get());
      if (e == AVERROR(EAGAIN)) { if (drained) break; int r = av_read_frame(in, pkt); if (r < 0) { drained = true; avcodec_send_packet(dec, nullptr); continue; } if (pkt->stream_index == stream) avcodec_send_packet(dec, pkt); av_packet_unref(pkt); continue; }
      if (e == AVERROR_EOF) break; must(e, "The clip cannot be decoded");
      double t = (fr->best_effort_timestamp == AV_NOPTS_VALUE ? fr->pts : fr->best_effort_timestamp) * tb; if (t < from0 - 0.5 / f) continue;
      if (!got) {
        got = true; { std::lock_guard<std::mutex> l(m); from = std::max(0.0, t - first); fps = f; }
        w = fr->width; h = fr->height; int sm = std::min(w, h); double k = shortSide > 0 && sm > shortSide ? (double)shortSide / sm : 1; w = std::max(2, (int)std::lround(w * k / 2) * 2); h = std::max(2, (int)std::lround(h * k / 2) * 2);
        W = turn % 180 ? h : w; H = turn % 180 ? w : h; th = std::max(2, (int)std::lround((double)tw * h / w / 2) * 2); flat.resize((size_t)w * h * 3); up.resize((size_t)W * H * 3); grey.resize((size_t)tw * th); before.resize(grey.size());
      }
      auto fmt = (AVPixelFormat)fr->format; bool rgb = av_pix_fmt_desc_get(fmt)->flags & AV_PIX_FMT_FLAG_RGB; int full = fr->color_range == AVCOL_RANGE_JPEG;
      int cs = fr->colorspace == AVCOL_SPC_BT470BG || fr->colorspace == AVCOL_SPC_SMPTE170M ? SWS_CS_ITU601 : fr->colorspace == AVCOL_SPC_BT2020_NCL ? SWS_CS_BT2020 : fr->colorspace == AVCOL_SPC_UNSPECIFIED && fr->height < 720 ? SWS_CS_ITU601 : SWS_CS_ITU709;
      sws = sws_getCachedContext(sws, fr->width, fr->height, fmt, w, h, AV_PIX_FMT_RGB24, SWS_LANCZOS | SWS_ACCURATE_RND | SWS_FULL_CHR_H_INT, nullptr, nullptr, nullptr); if (!sws) throw std::runtime_error("The clip's colours cannot be read");
      if (!rgb) sws_setColorspaceDetails(sws, sws_getCoefficients(cs), full, sws_getCoefficients(SWS_CS_ITU709), 1, 0, 1 << 16, 1 << 16);
      uint8_t* dst[4] = { flat.data(), nullptr, nullptr, nullptr }; int ls[4] = { w * 3, 0, 0, 0 }; sws_scale(sws, fr->data, fr->linesize, 0, fr->height, dst, ls);
      // how much it changed since the picture before, on a small grey copy
      small = sws_getCachedContext(small, w, h, AV_PIX_FMT_RGB24, tw, th, AV_PIX_FMT_GRAY8, SWS_AREA, nullptr, nullptr, nullptr); uint8_t* gd[4] = { grey.data(), nullptr, nullptr, nullptr }; int gl[4] = { tw, 0, 0, 0 }; const uint8_t* src[4] = { flat.data(), nullptr, nullptr, nullptr };
      sws_scale(small, src, ls, 0, h, gd, gl); double d = 0; if (n) { for (size_t i = 0; i < grey.size(); i++) d += std::abs((int)grey[i] - (int)before[i]); d /= grey.size(); } diffs.push_back(d); before = grey;
      const uint8_t* px = flat.data();
      if (turn || mirror) { // out(x, y) of the upright picture, from the lying one
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int q = mirror ? W - 1 - x : x, sx = turn == 90 ? y : turn == 180 ? w - 1 - q : turn == 270 ? w - 1 - y : q, sy = turn == 90 ? h - 1 - q : turn == 180 ? h - 1 - y : turn == 270 ? q : y; memcpy(&up[((size_t)y * W + x) * 3], &flat[((size_t)sy * w + sx) * 3], 3); }
        px = up.data();
      }
      png.write(inD / number(n + 1), px, W, H); n++; done = n;
    }
    avcodec_free_context(&dec); avformat_close_input(&in); if (n < 2) throw std::runtime_error("There are fewer than two pictures in this part");

    // ---------- 2. copies of the picture before: made anew from their true neighbours ----------
    auto rifeRun = [&](std::vector<std::string> a) {
      static std::atomic<bool> noChip{ false }; // a PC without a graphics chip RIFE can use: slowly, with the processor
      if (!noChip && !runProgram(exe, a, log, halt)) return; std::string why = noChip ? "" : lastLines(log);
      a.push_back("-g"); a.push_back("-1"); if (!runProgram(exe, a, log, halt)) { noChip = true; return; } if (why.empty()) why = lastLines(log);
      throw std::runtime_error("The pictures in between could not be made: " + why);
    };
    std::vector<double> sorted(diffs.begin() + 1, diffs.end()); std::sort(sorted.begin(), sorted.end()); double med = sorted[(n - 1) / 2]; std::vector<char> copy(n, 0); int64_t copies = 0;
    if (med >= 0.05) for (int64_t i = 1; i < n; i++) { std::vector<double> loc(diffs.begin() + std::max<int64_t>(1, i - 6), diffs.begin() + std::min<int64_t>(n, i + 7)); std::sort(loc.begin(), loc.end()); if (diffs[i] < std::max({ 0.02, 0.25 * loc[loc.size() / 2], 0.04 * med })) { copy[i] = 1; copies++; } }
    int fixed = 0; if (copies) say("Replacing pictures the camera repeated", copies);
    for (int64_t i = 1; i < n && copies; i++) {
      if (!copy[i] || copy[i - 1]) continue; int64_t j = i; while (j + 1 < n && copy[j + 1]) j++; int64_t a = i - 1, b = j + 1, d = j - i + 1; if (b >= n) break;
      for (int64_t k = 0; k < d; k++) { char at[32]; snprintf(at, sizeof at, "%.4f", (double)(k + 1) / (d + 1)); fs::path tmp = work / "one.png"; rifeRun({ "-0", utf8(inD / number(a + 1)), "-1", utf8(inD / number(b + 1)), "-o", utf8(tmp), "-s", at, "-m", model }); fs::rename(tmp, inD / number(i + k + 1)); fixed++; done = fixed; }
    }
    { std::lock_guard<std::mutex> l(m); repaired = fixed; }

    // ---------- 3. the pictures in between ----------
    int64_t target = n * factor, keep = (n - 1) * factor + 1; bool big = (double)W * H > 2.5e6; // several large pictures at a time are too much for a graphics card
    say("Making the pictures in between", target);
    std::atomic<bool> over{ false }; std::thread count([&] { while (!over) { int64_t k = 0; std::error_code e; for (auto it = fs::directory_iterator(outD, e); !e && it != fs::directory_iterator(); it.increment(e)) k++; done = std::min(k, target); for (int i = 0; i < 5 && !over; i++) std::this_thread::sleep_for(std::chrono::milliseconds(100)); } });
    try { std::vector<std::string> a = { "-i", utf8(inD), "-o", utf8(outD), "-n", std::to_string(target), "-m", model, "-f", "%08d.png", "-j", big ? "1:1:2" : "2:4:4" }; if (big) a.push_back("-u"); rifeRun(a); } catch (...) { over = true; count.join(); throw; }
    over = true; count.join(); fs::remove_all(inD, ec);

    // ---------- 4. the new clip: as many pictures a second as the old one ----------
    say("Writing the new clip", keep);
    std::string base = name; if (size_t dot = base.rfind('.'); dot != std::string::npos && dot) base.resize(dot); char span[64]; snprintf(span, sizeof span, " - %.1f-%.1fs x%d smooth", start, end, factor);
    fs::create_directories(folder); fs::path to; for (int k = 1; ; k++) { to = folder / path8(base + span + (k > 1 ? " (" + std::to_string(k) + ")" : "") + ".mp4"); part = to; part += ".part"; if (!fs::exists(to) && !fs::exists(part)) break; }
    must(avformat_alloc_output_context2(&of, nullptr, "mp4", utf8(part).c_str()), "The file cannot be made"); bool gh = of->oformat->flags & AVFMT_GLOBALHEADER; const Format* h264 = nullptr; for (auto& x : formats()) if (!strcmp(x.id, "h264")) h264 = &x;
    std::vector<Way> ways = { { "libx264", AV_PIX_FMT_YUV420P } }; if (h264 && h264->found) ways.push_back(*h264->found); int err = 0;
    for (auto& way : ways) {
      const AVCodec* ec2 = avcodec_find_encoder_by_name(way.encoder); if (!ec2) { err = AVERROR_ENCODER_NOT_FOUND; continue; }
      enc = avcodec_alloc_context3(ec2); enc->width = W; enc->height = H; enc->pix_fmt = way.pix; enc->time_base = av_inv_q(rate); enc->framerate = rate; enc->sample_aspect_ratio = { 1, 1 }; enc->thread_count = 0; enc->gop_size = std::max(1, (int)std::lround(f)); if (gh) enc->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
      enc->color_primaries = AVCOL_PRI_BT709; enc->color_trc = AVCOL_TRC_BT709; enc->colorspace = AVCOL_SPC_BT709; enc->color_range = AVCOL_RANGE_MPEG;
      if (!strcmp(way.encoder, "libx264")) { av_opt_set(enc->priv_data, "preset", "medium", 0); av_opt_set(enc->priv_data, "crf", "14", 0); } else { enc->bit_rate = (int64_t)std::clamp((double)W * H * f * 0.5, 8e6, 4e8); enc->rc_max_rate = enc->bit_rate * 3 / 2; enc->rc_buffer_size = (int)std::min<int64_t>(enc->bit_rate * 2, 1000000000); }
      err = avcodec_open2(enc, ec2, nullptr); if (err >= 0) break; avcodec_free_context(&enc);
    }
    if (!enc) throw std::runtime_error("This PC cannot write the new clip: " + fault(err));
    AVStream* vs = avformat_new_stream(of, nullptr); must(avcodec_parameters_from_context(vs->codecpar, enc), "The file cannot be made"); vs->time_base = enc->time_base; vs->avg_frame_rate = rate;
    must(avio_open(&of->pb, utf8(part).c_str(), AVIO_FLAG_WRITE), "The file cannot be made"); AVDictionary* o = nullptr; av_dict_set(&o, "movflags", "+faststart+write_colr", 0); int he = avformat_write_header(of, &o); av_dict_free(&o); must(he, "The file cannot be made");
    pkt = av_packet_alloc(); auto send = [&](AVFrame* fr) { must(avcodec_send_frame(enc, fr), "The encoder stopped"); for (;;) { int e = avcodec_receive_packet(enc, pkt); if (e == AVERROR(EAGAIN) || e == AVERROR_EOF) return; must(e, "The encoder stopped"); pkt->stream_index = vs->index; if (!pkt->duration) pkt->duration = 1; av_packet_rescale_ts(pkt, enc->time_base, vs->time_base); must(av_interleaved_write_frame(of, pkt), "The file cannot be written (is the disk full?)"); } };
    for (int64_t i = 0; i < keep; i++) {
      halt.check(); Pic p = png.read(outD / number(i + 1)); if (p->width != W || p->height != H) throw std::runtime_error("A picture in between has the wrong size");
      auto y = pic(); y->format = enc->pix_fmt; y->width = W; y->height = H; must(av_frame_get_buffer(y.get(), 0), "Out of memory"); y->colorspace = enc->colorspace; y->color_range = enc->color_range; y->color_primaries = enc->color_primaries; y->color_trc = enc->color_trc;
      back = sws_getCachedContext(back, W, H, (AVPixelFormat)p->format, W, H, enc->pix_fmt, SWS_BICUBIC | SWS_ACCURATE_RND | SWS_FULL_CHR_H_INP, nullptr, nullptr, nullptr); if (!back) throw std::runtime_error("The new clip cannot be written");
      sws_setColorspaceDetails(back, sws_getCoefficients(SWS_CS_ITU709), 1, sws_getCoefficients(SWS_CS_ITU709), 0, 0, 1 << 16, 1 << 16); sws_scale(back, p->data, p->linesize, 0, H, y->data, y->linesize);
      y->pts = i; send(y.get()); done = i + 1;
    }
    send(nullptr); must(av_write_trailer(of), "The file cannot be finished (is the disk full?)"); must(avio_closep(&of->pb), "The file cannot be finished (is the disk full?)");
    fs::rename(part, to); { std::lock_guard<std::mutex> l(m); out = to; stage = "Done"; }
  } catch (Stopped&) { } catch (std::exception& e) { halt.fail(e.what()); }
  avcodec_free_context(&dec); avformat_close_input(&in); av_packet_free(&pkt); sws_freeContext(sws); sws_freeContext(small); sws_freeContext(back); avcodec_free_context(&enc); if (of) { if (of->pb) avio_closep(&of->pb); avformat_free_context(of); }
  fs::remove_all(work, ec); { std::lock_guard<std::mutex> l(m); if (out.empty() && !part.empty()) fs::remove(part, ec); }
  seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); finished = true;
}

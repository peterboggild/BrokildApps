#pragma once
#include <filesystem>
#include "draw.h"

struct Job {
  std::string id, format, name, vr; /* vr: "", or the kind of headset movie ("360", "360tb", "180lr"), written into the file */ int w = 0, h = 0, fps = 30; int64_t frames = 0, bitrate = 20000000; Halt halt; Sound sound; std::map<std::string, std::filesystem::path> files; // what the page calls a clip -> where it lies
  std::mutex m; std::condition_variable cv; std::deque<std::string> batches; bool ended = false; std::map<int, Image> images;
  std::atomic<int64_t> done{ 0 }; std::atomic<bool> finished{ false }; std::filesystem::path out; std::string encoder; std::atomic<double> seconds{ 0 }; std::atomic<int64_t> touched{ 0 };
  void run(GL& gl, const std::filesystem::path& folder); // on the thread that draws; sets finished, and halt.why if it went wrong
};
std::string utf8(const std::filesystem::path& p); std::filesystem::path path8(const std::string& s);

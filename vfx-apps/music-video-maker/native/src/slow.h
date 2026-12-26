/* Smoother slow motion: a part of a clip with the pictures in between made by RIFE (rife-ncnn-vulkan, a program of its own that comes along). */
#pragma once
#include <filesystem>
#include <string>
#include "util.h"

struct Slow {
  std::string id, name; std::filesystem::path file; double start = 0, end = 0; int factor = 4, shortSide = 0; // what was asked
  Halt halt; std::mutex m; std::string stage = "Reading the clip"; std::filesystem::path out; double from = 0, fps = 0; int repaired = 0; // under m
  std::atomic<int64_t> done{ 0 }, total{ 1 }; std::atomic<bool> finished{ false }; std::atomic<double> seconds{ 0 };
  /* rife: the folder with the program and its model; work: a folder of its own for the pictures; folder: where the new clip goes. Sets finished. */
  void run(const std::filesystem::path& rife, const std::filesystem::path& work, const std::filesystem::path& folder);
};
std::filesystem::path rifeProgram(const std::filesystem::path& folder); // empty if it is not there

#pragma once
#include <mutex>
#include <condition_variable>
#include <deque>
#include <atomic>
#include <string>
#include <optional>
#include <stdexcept>
#include <chrono>

struct Stopped : std::runtime_error { Stopped() : std::runtime_error("stopped") {} };

/* What all threads of one job look at: the first fault wins and stops the others. */
struct Halt {
  std::atomic<bool> on{ false }; std::mutex m; std::string why;
  void fail(const std::string& s) { std::lock_guard<std::mutex> l(m); if (!on) why = s; on = true; }
  void check() const { if (on) throw Stopped(); }
};

/* A row of things from one thread to another, never longer than `most`. */
template <class T> class Row {
  std::deque<T> q; std::mutex m; std::condition_variable cv; size_t most; bool shut = false; Halt& halt;
  template <class F> void wait(std::unique_lock<std::mutex>& l, F ok) { while (!ok()) { halt.check(); cv.wait_for(l, std::chrono::milliseconds(50)); } halt.check(); }
public:
  Row(size_t n, Halt& h) : most(n), halt(h) {}
  void push(T x) { std::unique_lock<std::mutex> l(m); wait(l, [&] { return q.size() < most; }); q.push_back(std::move(x)); cv.notify_all(); }
  std::optional<T> pop() { std::unique_lock<std::mutex> l(m); wait(l, [&] { return shut || !q.empty(); }); if (q.empty()) return std::nullopt; T x = std::move(q.front()); q.pop_front(); cv.notify_all(); return x; }
  void end() { std::lock_guard<std::mutex> l(m); shut = true; cv.notify_all(); }
};

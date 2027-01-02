#include "job.h"
namespace fs = std::filesystem; using nlohmann::json;
std::string utf8(const fs::path& p) { auto s = p.u8string(); return std::string(s.begin(), s.end()); }
fs::path path8(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

struct Shot { json steps; std::vector<std::pair<Reader*, std::shared_future<Pic>>> films; };

void Job::run(GL& gl, const fs::path& folder) {
  auto t0 = std::chrono::steady_clock::now(); fs::path part; std::thread parser, encoding;
  std::map<int, std::unique_ptr<Reader>> readers; Row<Shot> shots(6, halt); Row<Pic> ready(4, halt);
  try {
    const Format* f = nullptr; for (auto& x : formats()) if (format == x.id) f = &x;
    if (!f || !f->found) throw std::runtime_error("This PC cannot make this kind of file");
    fs::create_directories(folder); fs::path to; for (int n = 1; ; n++) { to = folder / path8(name + (n > 1 ? " (" + std::to_string(n) + ")" : "") + "." + f->ext); part = to; part += ".part"; if (!fs::exists(to) && !fs::exists(part)) break; }
    Writer writer(utf8(part), *f, w, h, fps, bitrate, sound, halt, vr); { std::lock_guard<std::mutex> l(m); encoder = writer.encoder; }
    try {
    Draw draw(gl, w, h, f->deep, writer.pix, halt);
    // ahead of the drawing: what each frame needs is read, and the clips are told which moments are coming
    parser = std::thread([&] {
      try {
        for (;;) {
          std::string b; { std::unique_lock<std::mutex> l(m); while (batches.empty() && !ended) { halt.check(); cv.wait_for(l, std::chrono::milliseconds(50)); } halt.check(); if (batches.empty()) break; b = std::move(batches.front()); batches.pop_front(); }
          json j = json::parse(b); b.clear();
          for (auto& r : j.at("readers")) readers[r.at(0).get<int>()] = std::make_unique<Reader>(utf8(files.at(r.at(1).get<std::string>())), halt);
          for (auto& fr : j.at("frames")) { Shot s; s.steps = std::move(fr); for (auto& st : s.steps) if (st.at(0) == "v") { auto* r = readers.at(st.at(1).get<int>()).get(); s.films.emplace_back(r, r->want(st.at(2).get<double>())); } else if (st.at(0) == "q") readers.at(st.at(1).get<int>())->end(); shots.push(std::move(s)); }
        }
        shots.end();
      } catch (Stopped&) { } catch (std::exception& e) { halt.fail(std::string("The render plan could not be read: ") + e.what()); }
    });
    encoding = std::thread([&] { try { while (auto p = ready.pop()) { writer.write(*p); done++; } writer.finish(); } catch (Stopped&) { } catch (std::exception& e) { halt.fail(e.what()); } });
    auto image = [&](int n) { std::lock_guard<std::mutex> l(m); return images.at(n); }; auto blank = [&] { return writer.blank(); }; auto give = [&](Pic p) { ready.push(p); };
    int64_t drawn = 0; while (auto s = shots.pop()) { draw.frame(s->steps, s->films, image); draw.fetch(blank, give); drawn++; }
    draw.fetch(blank, give, true); ready.end(); encoding.join(); halt.check();
    if (drawn != frames) throw std::runtime_error("The render plan was not whole");
    } catch (Stopped&) { } catch (std::exception& e) { halt.fail(e.what()); }
    // the threads use what is declared above, so they end before it goes
    if (encoding.joinable()) encoding.join(); if (parser.joinable()) parser.join();
    if (!halt.on) { fs::rename(part, to); std::lock_guard<std::mutex> l(m); out = to; }
  } catch (Stopped&) { } catch (std::exception& e) { halt.fail(e.what()); }
  readers.clear(); { std::lock_guard<std::mutex> l(m); images.clear(); batches.clear(); } { std::lock_guard<std::mutex> l(sound.m); sound.data = {}; }
  if (out.empty() && !part.empty()) { std::error_code e; fs::remove(part, e); }
  seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); finished = true;
}

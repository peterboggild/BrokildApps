/* Syn++: what Syn (the music video editor, a web page) has this PC do itself, in C++. It makes the finished video instead of the browser, and it
   makes slow motion smoother (slow.cpp). It waits on this computer only (127.0.0.1), answers only Syn's own page, and writes only finished videos
   and clips to Videos\Syn and the clips it was sent to a folder of its own. */
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#endif
#include "httplib.h" // before windows.h
#include "job.h"
#include "slow.h"
#include <fstream>
#include <iostream>
#include <random>
#include <set>
extern "C" {
#include <libavutil/sha.h>
#include <libavutil/mem.h>
}
#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commctrl.h>
#endif
namespace fs = std::filesystem; using nlohmann::json;
#ifndef VERSION
#define VERSION "0"
#endif
static int PORT = 47810; static const int SPEAKS = 1; // SPEAKS: goes up when the page and this can no longer understand each other

static std::set<std::string> origins = { "https://peterboggild.github.io" };
static fs::path videos, cache; static std::mutex jm; static std::shared_ptr<Job> job; static std::condition_variable jcv; static std::atomic<bool> quit{ false }, ready{ false }; static std::string trouble, chip; static bool slow = false; static int most = 0;
static fs::path rife, pictures; static std::shared_ptr<Slow> smooth; static std::thread smoothing; // slow motion: one at a time, and not while a video is made
static int64_t now() { return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static void places() {
#ifdef _WIN32
  auto known = [](REFKNOWNFOLDERID k) { PWSTR p = nullptr; fs::path r; if (SUCCEEDED(SHGetKnownFolderPath(k, 0, nullptr, &p))) r = p; CoTaskMemFree(p); return r; };
  videos = known(FOLDERID_Videos) / "Syn"; cache = known(FOLDERID_LocalAppData) / "Syn++" / "clips"; wchar_t me[32768]; GetModuleFileNameW(nullptr, me, 32768); rife = fs::path(me).parent_path() / "rife";
#else
  fs::path home = getenv("HOME") ? getenv("HOME") : "."; videos = home / "Videos" / "Syn"; cache = home / ".cache" / "syn++" / "clips"; rife = home / ".local" / "share" / "syn++" / "rife";
#endif
}
static bool plain(const std::string& s, size_t n) { return !s.empty() && s.size() <= n && s.find_first_not_of("0123456789abcdef") == std::string::npos; }

/* Clips are read where they lie on the disk. The page cannot say where that is (a browser never tells), only the file's name, size and a
   fingerprint of its beginning and end: so the file is looked for, first in the folders where clips were found before. Not found: the page
   sends a copy, as it always did. Only "found" or "not found" goes back to the page, never where. */
struct Link { fs::path path; uint64_t size = 0; int64_t stamp = 0; };
static std::mutex lm; static std::map<std::string, Link> links; static fs::path linkFile; static std::vector<fs::path> lookIn;
static int64_t stampOf(const fs::path& p) { std::error_code e; return (int64_t)fs::last_write_time(p, e).time_since_epoch().count(); }
static void loadLinks() { try { std::ifstream f(linkFile); if (!f) return; json j = json::parse(f); for (auto& [k, v] : j.items()) links[k] = { path8(v.at(0).get<std::string>()), v.at(1).get<uint64_t>(), v.at(2).get<int64_t>() }; } catch (...) { links.clear(); } }
static void saveLinks() { json j = json::object(); for (auto& [k, v] : links) j[k] = { utf8(v.path), v.size, v.stamp }; std::error_code e; fs::create_directories(linkFile.parent_path(), e); auto part = linkFile; part += ".part"; { std::ofstream f(part); f << j.dump(-1, ' ', false, json::error_handler_t::replace); } fs::rename(part, linkFile, e); }
/* Where the clip with this mark is read: the file itself while it is unchanged, else the copy. Empty: neither is there. */
static fs::path clipAt(const std::string& key) {
  std::error_code e; { std::lock_guard<std::mutex> l(lm); auto it = links.find(key); if (it != links.end()) { auto& k = it->second; if (fs::is_regular_file(k.path, e) && fs::file_size(k.path, e) == k.size && stampOf(k.path) == k.stamp) return k.path; } }
  auto p = cache / key; return fs::exists(p, e) ? p : fs::path();
}
/* The same fingerprint as the page makes (js/native.js, markOf). */
static std::string markOf(const fs::path& p, const std::string& name, uint64_t size, const std::string& modified) {
  std::ifstream f(p, std::ios::binary); if (!f) return ""; size_t n = (size_t)std::min<uint64_t>(size, 65536); std::string a(n, 0), b(n, 0); f.read(a.data(), (std::streamsize)n); f.seekg((std::streamoff)(size - n)); f.read(b.data(), (std::streamsize)n); if (!f) return "";
  std::string head = name + "\n" + std::to_string(size) + "\n" + modified; uint8_t d[32]; AVSHA* s = av_sha_alloc(); av_sha_init(s, 256);
  av_sha_update(s, (const uint8_t*)head.data(), head.size()); av_sha_update(s, (const uint8_t*)a.data(), n); av_sha_update(s, (const uint8_t*)b.data(), n); av_sha_final(s, d); av_free(s);
  std::string hex; char two[3]; for (uint8_t x : d) { snprintf(two, sizeof two, "%02x", x); hex += two; } return hex;
}
static fs::path lookOnDisk(const std::string& name, uint64_t size, const std::function<bool(const fs::path&)>& same) {
  auto until = std::chrono::steady_clock::now() + std::chrono::seconds(5); std::deque<fs::path> q; std::set<fs::path> seen; fs::path want = path8(name);
  auto add = [&](const fs::path& p) { if (!p.empty() && seen.insert(p).second) q.push_back(p); };
  { std::lock_guard<std::mutex> l(lm); for (auto& [k, v] : links) add(v.path.parent_path()); } for (auto& p : lookIn) add(p);
#ifdef _WIN32
  auto known = [](REFKNOWNFOLDERID k) { PWSTR p = nullptr; fs::path r; if (SUCCEEDED(SHGetKnownFolderPath(k, 0, nullptr, &p))) r = p; CoTaskMemFree(p); return r; };
  for (auto* k : { &FOLDERID_Videos, &FOLDERID_Pictures, &FOLDERID_Desktop, &FOLDERID_Downloads, &FOLDERID_Documents, &FOLDERID_Profile }) add(known(*k));
  DWORD drives = GetLogicalDrives(); for (int i = 0; i < 26; i++) if (drives & (1u << i)) { wchar_t r[] = { (wchar_t)(L'A' + i), L':', L'\\', 0 }; UINT t = GetDriveTypeW(r); if (t == DRIVE_FIXED || t == DRIVE_REMOVABLE) add(r); }
  auto alike = [](const fs::path& a, const fs::path& b) { return _wcsicmp(a.c_str(), b.c_str()) == 0; };
#else
  if (getenv("HOME")) add(getenv("HOME")); auto alike = [](const fs::path& a, const fs::path& b) { return a == b; };
#endif
  static const std::set<std::string> skip = { "AppData", "node_modules", "Windows", "Program Files", "Program Files (x86)", "ProgramData", "System Volume Information" };
  while (!q.empty() && std::chrono::steady_clock::now() < until) {
    fs::path d = q.front(); q.pop_front(); std::error_code e;
    for (auto it = fs::directory_iterator(d, fs::directory_options::skip_permission_denied, e); !e && it != fs::directory_iterator(); it.increment(e)) {
      const fs::path& p = it->path(); std::error_code x;
      if (it->is_directory(x)) { std::string n = utf8(p.filename()); if (n.empty() || n[0] == '.' || n[0] == '$' || skip.count(n) || it->is_symlink(x)) continue; add(p); }
      else if (alike(p.filename(), want) && it->file_size(x) == size && !x && same(p)) return p;
    }
  }
  return {};
}
/* The copies of clips go when they were not used for three days, and the oldest when they fill more than 60 GB. Only files this program made. */
static void tidy(uint64_t room = 60ull << 30) {
  std::error_code e; fs::create_directories(cache, e); std::vector<std::pair<fs::file_time_type, fs::path>> all; uint64_t sum = 0;
  for (auto& f : fs::directory_iterator(cache, e)) { if (!f.is_regular_file(e) || !plain(f.path().stem().string(), 64)) continue; all.push_back({ f.last_write_time(e), f.path() }); sum += f.file_size(e); }
  std::sort(all.begin(), all.end()); auto old = fs::file_time_type::clock::now() - std::chrono::hours(72);
  for (auto& [t, p] : all) if (t < old || sum > room) { uint64_t n = fs::file_size(p, e); if (fs::remove(p, e)) sum -= n; }
}
static std::string clean(std::string s) {
  std::string o; for (unsigned char c : s) if (c >= 32 && !strchr("<>:\"/\\|?*", c)) o += (char)c; while (!o.empty() && (o.back() == '.' || o.back() == ' ')) o.pop_back(); while (!o.empty() && (o[0] == '.' || o[0] == ' ')) o.erase(0, 1);
  size_t n = std::min<size_t>(o.size(), 120); while (n && n < o.size() && ((unsigned char)o[n] & 0xC0) == 0x80) n--; o.resize(n); return o.empty() ? "Video" : "Syn " + o; // "Syn ": no name Windows keeps for itself
}
static std::shared_ptr<Job> find(const httplib::Request& q) { std::lock_guard<std::mutex> l(jm); if (!job || job->id != q.matches[1].str()) return nullptr; job->touched = now(); return job; }
static void say(httplib::Response& r, const json& j, int status = 200) { r.status = status; r.set_content(j.dump(-1, ' ', false, json::error_handler_t::replace), "application/json"); }
static void no(httplib::Response& r, int status, const std::string& why) { say(r, { { "error", why } }, status); }

static void serve(httplib::Server& s) {
  s.set_payload_max_length(std::numeric_limits<size_t>::max()); s.set_read_timeout(60); s.set_write_timeout(60); s.set_tcp_nodelay(true); s.new_task_queue = [] { return new httplib::ThreadPool(12); };
  s.set_pre_routing_handler([](const httplib::Request& q, httplib::Response& r) {
    std::string host = q.get_header_value("Host"), from = q.get_header_value("Origin"), port = ":" + std::to_string(PORT); r.set_header("Vary", "Origin");
    if ((host != "127.0.0.1" + port && host != "localhost" + port) || !origins.count(from)) { no(r, 403, "Syn++ only works for Syn"); return httplib::Server::HandlerResponse::Handled; }
    r.set_header("Access-Control-Allow-Origin", from); r.set_header("Cache-Control", "no-store");
    if (q.method == "OPTIONS") { r.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE"); r.set_header("Access-Control-Allow-Headers", "Content-Type"); r.set_header("Access-Control-Allow-Private-Network", "true"); r.set_header("Access-Control-Allow-Local-Network", "true"); r.set_header("Access-Control-Max-Age", "600"); r.status = 204; return httplib::Server::HandlerResponse::Handled; }
    return httplib::Server::HandlerResponse::Unhandled;
  });
  s.set_exception_handler([](const httplib::Request&, httplib::Response& r, std::exception_ptr e) { std::string w = "went wrong"; try { std::rethrow_exception(e); } catch (std::exception& x) { w = x.what(); } catch (...) { } no(r, 500, w); });

  s.Get("/hello", [](const httplib::Request&, httplib::Response& r) {
    json f = json::array(); if (ready) for (auto& x : formats()) if (x.found) f.push_back({ { "id", x.id }, { "name", x.name }, { "ext", x.ext }, { "encoder", x.found->encoder }, { "rate", x.rate } });
    say(r, { { "app", "syn++" }, { "version", VERSION }, { "smooth", !rifeProgram(rife).empty() }, { "speaks", SPEAKS }, { "vr", true }, { "ready", (bool)ready }, { "trouble", trouble }, { "chip", chip }, { "slow", slow }, { "most", most }, { "folder", utf8(videos) }, { "formats", f } });
  });
  s.Get(R"(/clip/([0-9a-f]{64}))", [](const httplib::Request& q, httplib::Response& r) { std::error_code e; auto p = cache / q.matches[1].str(); bool have = !clipAt(q.matches[1].str()).empty(); if (fs::exists(p, e)) fs::last_write_time(p, fs::file_time_type::clock::now(), e); say(r, { { "have", have } }); });
  s.Post("/find", [](const httplib::Request& q, httplib::Response& r) {
    json j = json::parse(q.body); std::string key = j.at("mark"), name = j.at("name"), modified = std::to_string(j.at("modified").get<int64_t>()); uint64_t size = j.at("size").get<uint64_t>();
    if (!plain(key, 64) || key.size() != 64 || name.empty() || name.size() > 255 || name.find_first_of("/\\") != std::string::npos) { no(r, 400, "bad name"); return; }
    if (!clipAt(key).empty()) { say(r, { { "have", true } }); return; }
    static std::mutex one; std::lock_guard<std::mutex> g(one); fs::path p = lookOnDisk(name, size, [&](const fs::path& x) { return markOf(x, name, size, modified) == key; });
    if (!p.empty()) { std::lock_guard<std::mutex> l(lm); links[key] = { p, size, stampOf(p) }; saveLinks(); } say(r, { { "have", !p.empty() } });
  });
  s.Put(R"(/clip/([0-9a-f]{64}))", [](const httplib::Request& q, httplib::Response& r, const httplib::ContentReader& read) {
    static std::atomic<int> n{ 0 }; std::error_code e; fs::create_directories(cache, e); auto to = cache / q.matches[1].str(), part = to; part += "." + std::to_string(++n); uint64_t size = strtoull(q.get_header_value("Content-Length").c_str(), nullptr, 10);
    tidy(); if (auto sp = fs::space(cache, e); !e && sp.available < size + (4ull << 30)) { no(r, 507, "There is not enough room on the disk for a copy of the clips"); return; }
    uint64_t got = 0; bool ok; { std::ofstream f(part, std::ios::binary); ok = f && read([&](const char* d, size_t k) { got += k; f.write(d, k); return (bool)f; }); f.close(); ok = ok && f; }
    if (!ok || got != size) { fs::remove(part, e); no(r, 500, "A clip could not be copied"); return; }
    fs::rename(part, to, e); if (e) { fs::remove(part, e); if (!fs::exists(to)) { no(r, 500, "A clip could not be copied"); return; } } say(r, { { "have", true } });
  });
  s.Post("/job", [](const httplib::Request& q, httplib::Response& r) {
    json j = json::parse(q.body); auto x = std::make_shared<Job>(); std::random_device d; char b[33]; snprintf(b, sizeof b, "%08x%08x%08x%08x", d(), d(), d(), d()); x->id = b;
    x->w = j.at("w"); x->h = j.at("h"); x->fps = j.at("fps"); x->frames = j.at("frames"); x->bitrate = j.at("bitrate"); x->format = j.at("format"); x->name = clean(j.at("name")); x->vr = j.value("vr", ""); x->sound.rate = j.at("rate"); x->sound.done = !x->sound.rate;
    if (x->w < 16 || x->h < 16 || x->w > 8192 || x->h > 8192 || x->w % 2 || x->h % 2 || x->fps < 1 || x->fps > 240 || x->frames < 1 || x->bitrate < 100000 || x->bitrate > 1000000000 || (x->sound.rate && (x->sound.rate < 8000 || x->sound.rate > 192000))) { no(r, 400, "This size cannot be made"); return; }
    for (auto& [k, v] : j.at("clips").items()) { std::string key = v; fs::path at = plain(key, 64) ? clipAt(key) : fs::path(); if (at.empty()) { no(r, 409, "A clip is missing"); return; } x->files[k] = at; }
    x->touched = now(); std::lock_guard<std::mutex> l(jm); if ((job && !job->finished) || (smooth && !smooth->finished)) { no(r, 423, "Syn++ is busy with something else"); return; } job = x; jcv.notify_all(); say(r, { { "id", x->id } });
  });
  s.Put(R"(/job/([0-9a-f]{32})/sound)", [](const httplib::Request& q, httplib::Response& r) {
    auto x = find(q); if (!x) { no(r, 404, "gone"); return; } { std::lock_guard<std::mutex> l(x->sound.m); size_t n = q.body.size() / 8 * 2, at = x->sound.data.size(); x->sound.data.resize(at + n); memcpy(x->sound.data.data() + at, q.body.data(), n * 4); if (q.has_param("end")) x->sound.done = true; } x->sound.cv.notify_all(); say(r, json::object());
  });
  s.Put(R"(/job/([0-9a-f]{32})/image)", [](const httplib::Request& q, httplib::Response& r) {
    auto x = find(q); if (!x) { no(r, 404, "gone"); return; } Image i; i.w = std::stoi(q.get_param_value("w")); i.h = std::stoi(q.get_param_value("h")); if (i.w < 1 || i.h < 1 || i.w > 16384 || i.h > 16384 || q.body.size() != (size_t)i.w * i.h * 4) { no(r, 400, "bad picture"); return; }
    i.px.assign(q.body.begin(), q.body.end()); std::lock_guard<std::mutex> l(x->m); x->images[std::stoi(q.get_param_value("n"))] = std::move(i); say(r, json::object());
  });
  s.Post(R"(/job/([0-9a-f]{32})/frames)", [](const httplib::Request& q, httplib::Response& r) { auto x = find(q); if (!x) { no(r, 404, "gone"); return; } { std::lock_guard<std::mutex> l(x->m); if (!q.body.empty()) x->batches.push_back(q.body); if (q.has_param("end")) x->ended = true; } x->cv.notify_all(); say(r, json::object()); });
  s.Get(R"(/job/([0-9a-f]{32}))", [](const httplib::Request& q, httplib::Response& r) {
    auto x = find(q); if (!x) { no(r, 404, "gone"); return; } std::string why; if (x->halt.on) { std::lock_guard<std::mutex> l(x->halt.m); why = x->halt.why; } std::lock_guard<std::mutex> l(x->m);
    say(r, { { "done", (int64_t)x->done }, { "frames", x->frames }, { "finished", (bool)x->finished }, { "error", why }, { "stopped", (bool)x->halt.on }, { "file", utf8(x->out) }, { "seconds", (double)x->seconds }, { "encoder", x->encoder } });
  });
  s.Delete(R"(/job/([0-9a-f]{32}))", [](const httplib::Request& q, httplib::Response& r) { auto x = find(q); if (!x) { no(r, 404, "gone"); return; } if (!x->finished) x->halt.fail(""); say(r, json::object()); });
  // slow motion made smoother: a part of a clip that was sent before
  s.Post("/slow", [](const httplib::Request& q, httplib::Response& r) {
    json j = json::parse(q.body); auto x = std::make_shared<Slow>(); std::random_device d; char b[33]; snprintf(b, sizeof b, "%08x%08x%08x%08x", d(), d(), d(), d()); x->id = b;
    std::string key = j.at("clip"); x->name = clean(j.at("name")).substr(4); x->start = j.at("start"); x->end = j.at("end"); x->factor = j.at("factor"); x->shortSide = j.value("short", 0);
    if (rifeProgram(rife).empty()) { no(r, 501, "This Syn++ cannot make slow motion smoother"); return; } fs::path at = plain(key, 64) ? clipAt(key) : fs::path(); if (at.empty()) { no(r, 409, "The clip is missing"); return; }
    if ((x->factor != 2 && x->factor != 4 && x->factor != 8) || !(x->start >= 0) || !(x->end > x->start) || x->end - x->start > 120 || x->shortSide < 0 || x->shortSide > 4320) { no(r, 400, "This cannot be made"); return; }
    x->file = at; std::lock_guard<std::mutex> l(jm); if ((job && !job->finished) || (smooth && !smooth->finished)) { no(r, 423, "Syn++ is busy with something else"); return; }
    if (smoothing.joinable()) smoothing.join(); smooth = x; say(r, { { "id", x->id } });
    smoothing = std::thread([x] {
#ifdef _WIN32
      SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);
#endif
      x->run(rife, pictures / x->id, videos / "Slow motion");
    });
  });
  auto slowOf = [](const httplib::Request& q) { std::lock_guard<std::mutex> l(jm); return smooth && smooth->id == q.matches[1].str() ? smooth : nullptr; };
  s.Get(R"(/slow/([0-9a-f]{32}))", [slowOf](const httplib::Request& q, httplib::Response& r) {
    auto x = slowOf(q); if (!x) { no(r, 404, "gone"); return; } std::string why; if (x->halt.on) { std::lock_guard<std::mutex> l(x->halt.m); why = x->halt.why; } std::lock_guard<std::mutex> l(x->m);
    say(r, { { "stage", x->stage }, { "done", (int64_t)x->done }, { "total", (int64_t)x->total }, { "finished", (bool)x->finished }, { "error", why }, { "stopped", (bool)x->halt.on }, { "file", utf8(x->out) }, { "name", utf8(x->out.filename()) }, { "from", x->from }, { "fps", x->fps }, { "repaired", x->repaired }, { "seconds", (double)x->seconds } });
  });
  s.Get(R"(/slow/([0-9a-f]{32})/file)", [slowOf](const httplib::Request& q, httplib::Response& r) {
    auto x = slowOf(q); fs::path p; if (x) { std::lock_guard<std::mutex> l(x->m); p = x->out; } std::error_code e; auto size = p.empty() ? 0 : fs::file_size(p, e); if (p.empty() || e) { no(r, 404, "gone"); return; }
    auto f = std::make_shared<std::ifstream>(p, std::ios::binary);
    r.set_content_provider((size_t)size, "video/mp4", [f](size_t at, size_t n, httplib::DataSink& sink) { char b[1 << 16]; f->clear(); f->seekg((std::streamoff)at); f->read(b, (std::streamsize)std::min(n, sizeof b)); auto k = f->gcount(); if (k <= 0) return false; return sink.write(b, (size_t)k); });
  });
  s.Delete(R"(/slow/([0-9a-f]{32}))", [slowOf](const httplib::Request& q, httplib::Response& r) { auto x = slowOf(q); if (!x) { no(r, 404, "gone"); return; } if (!x->finished) x->halt.fail(""); say(r, json::object()); });
  s.Post(R"(/job/([0-9a-f]{32})/show)", [](const httplib::Request& q, httplib::Response& r) {
    auto x = find(q); fs::path p; if (x) { std::lock_guard<std::mutex> l(x->m); p = x->out; } if (p.empty()) { no(r, 404, "gone"); return; }
#ifdef _WIN32
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); if (auto* i = ILCreateFromPathW(p.c_str())) { SHOpenFolderAndSelectItems(i, 0, nullptr, 0); ILFree(i); } CoUninitialize();
#endif
    say(r, json::object());
  });
}

/* The thread that owns the graphics chip: one video at a time. */
static void work() {
  GL gl; try { gl.open(); lookForEncoders(); chip = gl.renderer; slow = gl.software; most = gl.most; } catch (std::exception& e) { trouble = e.what(); } ready = true; if (!trouble.empty()) return;
  gl.kept = cache / "effects"; { std::error_code e; auto old = fs::file_time_type::clock::now() - std::chrono::hours(24 * 90); std::vector<fs::path> gone; for (auto& f : fs::directory_iterator(gl.kept, e)) if (f.is_regular_file(e) && f.last_write_time(e) < old) gone.push_back(f.path()); for (auto& p : gone) fs::remove(p, e); }
  std::shared_ptr<Job> last;
  while (!quit) {
    std::shared_ptr<Job> x; { std::unique_lock<std::mutex> l(jm); jcv.wait_for(l, std::chrono::milliseconds(200)); if (job && job != last && !job->finished) x = job; } if (!x) continue;
    std::atomic<bool> over{ false }; std::thread watch([&] { while (!over) { if (quit) x->halt.fail(""); bool all; { std::lock_guard<std::mutex> l(x->m); std::lock_guard<std::mutex> k(x->sound.m); all = x->ended && x->sound.done; } if (!all && now() - x->touched > 120) x->halt.fail("Syn's page was closed before everything was sent"); std::this_thread::sleep_for(std::chrono::milliseconds(200)); } });
#ifdef _WIN32
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);
#endif
    x->run(gl, videos); over = true; watch.join(); last = x;
#ifdef _WIN32
    SetThreadExecutionState(ES_CONTINUOUS);
#endif
    // after a fault in the driver nothing drawn with it is right any more
    if (x->halt.why.find("driver") != std::string::npos) try { gl.close(); gl = GL(); gl.open(); } catch (std::exception& e) { trouble = e.what(); return; }
  }
  gl.close();
}

static httplib::Server server;
#ifdef _WIN32
static HWND win, line1, line2, bar, folder;
static std::wstring wide(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n); return w; }
static void put(HWND h, const std::wstring& s) { wchar_t b[1000]; GetWindowTextW(h, b, 1000); if (s != b) SetWindowTextW(h, s.c_str()); }
static bool working() { std::lock_guard<std::mutex> l(jm); return (job && !job->finished) || (smooth && !smooth->finished); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_TIMER) {
    std::shared_ptr<Job> x; std::shared_ptr<Slow> y; { std::lock_guard<std::mutex> g(jm); x = job; y = smooth; } int at = 0; std::wstring a, b;
    if (!ready) a = L"Getting ready"; else if (!trouble.empty()) { a = L"Syn++ cannot work on this PC"; b = wide(trouble); }
    else if (y && !y->finished) { std::lock_guard<std::mutex> g(y->m); at = (int)(1000 * y->done / std::max<int64_t>(1, y->total)); a = L"Smoother slow motion: " + wide(y->stage) + L" " + std::to_wstring(at / 10) + L" %"; b = wide(y->name); }
    else if (x && !x->finished) { at = (int)(1000 * x->done / x->frames); a = L"Rendering " + std::to_wstring(at / 10) + L" %"; b = wide(x->name); }
    else { a = L"Ready. Syn finds it by itself."; if (x) { std::lock_guard<std::mutex> g(x->m); b = !x->out.empty() ? L"Done: " + x->out.filename().wstring() : wide("Stopped. " + x->halt.why); } else b = slow ? L"No graphics chip found: it works, but slowly" : wide(chip); }
    put(line1, a); put(line2, b); SendMessageW(bar, PBM_SETPOS, at, 0); return 0;
  }
  if (m == WM_COMMAND && (HWND)l == folder) { std::error_code e; fs::create_directories(videos, e); ShellExecuteW(h, L"open", videos.c_str(), nullptr, nullptr, SW_SHOWNORMAL); return 0; }
  if (m == WM_CLOSE) { if (working() && MessageBoxW(h, L"Syn++ is in the middle of something. Stop it?", L"Syn++", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0; DestroyWindow(h); return 0; }
  if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
  return DefWindowProcW(h, m, w, l);
}
static void window() {
  INITCOMMONCONTROLSEX i{ sizeof i, ICC_PROGRESS_CLASS }; InitCommonControlsEx(&i); SetProcessDPIAware(); HINSTANCE me = GetModuleHandleW(nullptr); int dpi = GetDpiForSystem(); auto d = [&](int v) { return MulDiv(v, dpi, 96); };
  WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = me; c.lpszClassName = L"SynPP"; c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); c.hCursor = LoadCursor(nullptr, IDC_ARROW); c.hIcon = LoadIconW(me, MAKEINTRESOURCEW(1)); RegisterClassW(&c);
  RECT r{ 0, 0, d(420), d(142) }; DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX; AdjustWindowRect(&r, style, FALSE);
  win = CreateWindowW(L"SynPP", L"Syn++ " VERSION, style, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, me, nullptr);
  auto kid = [&](const wchar_t* k, const wchar_t* t, DWORD s, int x, int y, int w, int h) { return CreateWindowW(k, t, WS_CHILD | WS_VISIBLE | s, d(x), d(y), d(w), d(h), win, nullptr, me, nullptr); };
  line1 = kid(L"STATIC", L"", SS_NOPREFIX, 16, 14, 388, 20); line2 = kid(L"STATIC", L"", SS_NOPREFIX | SS_ENDELLIPSIS, 16, 36, 388, 20); bar = kid(PROGRESS_CLASSW, L"", 0, 16, 66, 388, 14); folder = kid(L"BUTTON", L"Open the folder", WS_TABSTOP, 16, 98, 130, 28);
  HFONT f = CreateFontW(-d(13), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); for (HWND h : { line1, line2, folder }) SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE); SendMessageW(bar, PBM_SETRANGE32, 0, 1000);
  SetTimer(win, 1, 250, nullptr); ShowWindow(win, SW_SHOW); MSG g; while (GetMessageW(&g, nullptr, 0, 0) > 0) if (!IsDialogMessageW(win, &g)) { TranslateMessage(&g); DispatchMessageW(&g); }
}
#endif

int main(int argc, char** argv) {
  bool bare = false; places(); av_log_set_level(AV_LOG_ERROR);
  for (int i = 1; i < argc; i++) { std::string a = argv[i]; auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : ""; }; if (a == "--headless") bare = true; else if (a == "--origin") origins.insert(next()); else if (a == "--videos") videos = path8(next()); else if (a == "--cache") cache = path8(next()); else if (a == "--rife") rife = path8(next()); else if (a == "--port") PORT = atoi(next().c_str()); else if (a == "--look") lookIn.push_back(path8(next())); }
  linkFile = cache.parent_path() / "found.json"; loadLinks();
  pictures = cache.parent_path() / "work"; { std::error_code e; fs::remove_all(pictures, e); } // pictures left by slow motion that was cut short
#ifdef _WIN32
  if (!bare) { CreateMutexW(nullptr, FALSE, L"SynPPRunning"); if (GetLastError() == ERROR_ALREADY_EXISTS) { if (HWND h = FindWindowW(L"SynPP", nullptr)) { ShowWindow(h, SW_RESTORE); SetForegroundWindow(h); } return 0; } }
#endif
  serve(server); if (!server.bind_to_port("127.0.0.1", PORT)) {
#ifdef _WIN32
    if (!bare) MessageBoxW(nullptr, L"Another program uses the connection Syn++ needs. If Syn Render is open, close it. Otherwise start the PC again.", L"Syn++", MB_ICONERROR);
#endif
    std::cerr << "port " << PORT << " is taken\n"; return 1; }
  tidy(); std::thread worker(work), net([] { server.listen_after_bind(); });
#ifdef _WIN32
  if (!bare) { window(); quit = true; server.stop(); }
#endif
  if (bare) { while (!ready) std::this_thread::sleep_for(std::chrono::milliseconds(20)); std::cout << "ready: " << (trouble.empty() ? chip : trouble) << std::endl << "  smoother slow motion: " << (rifeProgram(rife).empty() ? "-" : "yes") << std::endl; for (auto& f : formats()) std::cout << "  " << f.name << ": " << (f.found ? f.found->encoder : "-") << std::endl; }
  net.join(); quit = true; worker.join(); { std::shared_ptr<Slow> y; { std::lock_guard<std::mutex> l(jm); y = smooth; } if (y) y->halt.fail(""); if (smoothing.joinable()) smoothing.join(); } return 0;
}
#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) { int n; LPWSTR* w = CommandLineToArgvW(GetCommandLineW(), &n); std::vector<std::string> s; std::vector<char*> v; for (int i = 0; i < n; i++) { s.push_back(utf8(fs::path(w[i]))); } for (auto& x : s) v.push_back(x.data()); return main(n, v.data()); }
#endif

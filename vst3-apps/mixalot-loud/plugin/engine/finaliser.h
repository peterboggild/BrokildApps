// COPIED from Spor by its tools/sync-loud.mjs: change it there, not here.
// Match EQ and the Finaliser (owner, entries 787, 792-793, 1045-1051): the two effects that learn. Apart from the other stock
// effects because Mixalot: Loud is made of the same code (BrokildApps/vst3-apps/mixalot-loud; tools/sync-loud.mjs copies it).
#pragma once
#include "effect.h"
#include "tidespor/dsp/matcheq.h"
#include "tidespor/dsp/maximiser.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <mutex>
#if !defined(__EMSCRIPTEN__)
#include <thread>
#endif

namespace tidespor::render {

inline bool on(double v) { return v >= 0.5; }

// Match EQ (owner, entries 787, 792-793). The filter for a curve takes a few milliseconds to work out, so it is worked
// out on a thread of its own (never on the audio thread) and handed over when ready; rendering a file (setOffline) it
// is worked out on the spot, so the file is the same every time. The two learned spectra come from the song
// (setData); learning happens here, on what comes in ("src") or what the engine feeds it from a track or the master
// ("ref"), while the song plays.
struct MatchEffect : Effect {
    std::vector<Param> list;
    MatchEffect() {
        const dsp::MatchSettings d;
        list = {{"on", 1.0}, {"amount", d.amount}, {"smoothing", d.smoothing}, {"maxBoost", d.maxBoost}, {"maxCut", d.maxCut}, {"linear", 0.0}};
    }
    ~MatchEffect() override {
#if !defined(__EMSCRIPTEN__)
        quit = true;
        if (worker.joinable()) worker.join();
#endif
    }
    const std::vector<Param> &params() const override { return list; }

    void setOffline(bool o) override { offline = o; }
    void prepare(double r) override {
        rate = r;
        eq.prepare(r);
        { const std::lock_guard<std::mutex> l(lsrcLock); lsrc.prepare(r); }
        { const std::lock_guard<std::mutex> l(lrefLock); lref.prepare(r); }
        seen = false; builtSync = 0;
        wantSeq.fetch_add(1);
#if !defined(__EMSCRIPTEN__)
        if (!offline && !worker.joinable()) worker = std::thread([this] { work(); });
#endif
    }
    int latency(const double *v) const override { return dsp::matchLatency(rate.load(), on(v[5])); }

    void process(const double *v, float *l, float *r, int n) override {
        // the settings: when one has changed, the worker makes a new filter
        const double a = std::clamp(v[1], 0.0, 1.0), sm = std::clamp(v[2], 1.0 / 48.0, 2.0), b = std::clamp(v[3], 0.0, 24.0), c = std::clamp(v[4], 0.0, 24.0);
        const bool lin = on(v[5]);
        if (!seen || a != cur[0] || sm != cur[1] || b != cur[2] || c != cur[3] || lin != curLin) {
            cur[0] = a; cur[1] = sm; cur[2] = b; cur[3] = c; curLin = lin; seen = true;
            wAmount = a; wSmooth = sm; wBoost = b; wCut = c; wLinear = lin ? 1 : 0;
            wantSeq.fetch_add(1);
        }
#if defined(__EMSCRIPTEN__)
        const bool here = true;
#else
        const bool here = offline || !worker.joinable();
#endif
        if (here) { const uint64_t s = wantSeq.load(); if (s != builtSync) { builtSync = s; build(); } }
        if (slotLock.try_lock()) {
            if (haveReady) { eq.setKernel(ready); ready = {}; haveReady = false; }
            slotLock.unlock();
        }
        if (learningSrc.load(std::memory_order_relaxed) && lsrcLock.try_lock()) { lsrc.add(l, r, n); lsrcLock.unlock(); }
        dsp::MatchParams p;
        p.on = on(v[0]);
        float *ch[2] = {l, r};
        eq.process(p, ch, 2, n);
        nowLatency = eq.latency();
        // filters no longer used: let go of on the worker's thread
        while (auto k = eq.takeRetired()) {
            if (graveLock.try_lock()) { if (grave.size() < grave.capacity()) grave.push_back(std::move(k)); graveLock.unlock(); }
            if (k) for (auto &h : held) if (!h) { h = std::move(k); break; }
        }
        if (graveLock.try_lock()) {
            for (auto &h : held) if (h && grave.size() < grave.capacity()) grave.push_back(std::move(h));
            graveLock.unlock();
        }
    }

    void setData(const std::string &name, const std::vector<float> &values) override {
        if (name != "ref" && name != "src") return;
        dsp::MatchSpectrum s;
        if (int(values.size()) == dsp::kMatchPoints) { s.db = values; s.seconds = 1.0; }
        const std::lock_guard<std::mutex> l(dataLock);
        dsp::MatchSpectrum &d = name == "ref" ? refSpec : srcSpec;
        if (d.db == s.db) return;
        d = std::move(s);
        wantSeq.fetch_add(1);
    }
    void learn(const std::string &which, bool start) override {
        const bool isRef = which == "ref";
        if (!isRef && which != "src") return;
        std::atomic<bool> &flag = isRef ? learningRef : learningSrc;
        std::mutex &lk = isRef ? lrefLock : lsrcLock;
        dsp::SpectrumLearner &ln = isRef ? lref : lsrc;
        if (start) {
            flag = false;
            { const std::lock_guard<std::mutex> l(lk); ln.reset(); }
            { const std::lock_guard<std::mutex> l(dataLock); last = {}; lastWhich.clear(); }
            flag = true;
        } else {
            if (!flag.load()) return;
            flag = false;
            dsp::MatchSpectrum s;
            { const std::lock_guard<std::mutex> l(lk); s = ln.result(); }
            const std::lock_guard<std::mutex> l(dataLock);
            last = std::move(s); lastWhich = which;
        }
    }
    void feed(const std::string &which, const float *l, const float *r, int n) override {
        if (which != "ref" || !learningRef.load(std::memory_order_relaxed)) return;
        if (lrefLock.try_lock()) { lref.add(l, r, n); lrefLock.unlock(); }
    }
    std::string report() const override {
        std::string o = "{";
        auto arr = [&](const char *key, const std::vector<float> &v, int digits) {
            o += "\""; o += key; o += "\":[";
            char b[32];
            for (size_t i = 0; i < v.size(); ++i) { std::snprintf(b, sizeof b, i ? ",%.*f" : "%.*f", digits, std::isfinite(v[i]) ? double(v[i]) : -300.0); o += b; }
            o += "],";
        };
        auto numKey = [&](const char *key, double x) { char b[64]; std::snprintf(b, sizeof b, "\"%s\":%.4f,", key, std::isfinite(x) ? x : 0.0); o += b; };
        const char *which = learningSrc.load() ? "src" : learningRef.load() ? "ref" : "";
        o += "\"learning\":\""; o += which; o += "\",";
        if (*which) {
            const bool isRef = which[0] == 'r';
            dsp::MatchSpectrum s;
            { const std::lock_guard<std::mutex> l(isRef ? lrefLock : lsrcLock); s = (isRef ? lref : lsrc).result(); s.heard = (isRef ? lref : lsrc).secondsHeard(); }
            numKey("heard", s.heard); numKey("seconds", s.seconds);
            if (s.valid()) arr("live", dsp::smoothSpectrum(s, wSmooth.load()), 2);
        }
        {
            const std::lock_guard<std::mutex> l(dataLock);
            if (!refDraw.empty()) arr("ref", refDraw, 2);
            if (!srcDraw.empty()) arr("src", srcDraw, 2);
            if (!curve.empty()) arr("curve", curve, 2);
            if (!lastWhich.empty()) {
                o += "\"last\":{\"which\":\"" + lastWhich + "\",";
                numKey("seconds", last.seconds); numKey("heard", last.heard); numKey("loudness", last.loudness);
                if (last.valid()) arr("db", last.db, 3);
                o.back() = '}'; o += ",";
            }
        }
        numKey("latency", double(nowLatency.load()));
        more(numKey);
        o.back() = '}';
        return o;
    }

  protected:
    /** What one built on this one has to say besides (the Finaliser: its levels) */
    virtual void more(const std::function<void(const char *, double)> &) const {}
  private:
    dsp::MatchEq eq;
    std::atomic<double> rate{48000.0};
    bool offline = false, seen = false, curLin = false;
    double cur[4] = {0, 0, 0, 0};
    std::atomic<double> wAmount{1.0}, wSmooth{1.0 / 3.0}, wBoost{12.0}, wCut{12.0};
    std::atomic<int> wLinear{0}, nowLatency{0};
    std::atomic<uint64_t> wantSeq{1};
    uint64_t builtSync = 0;
    // the spectra from the song, and what is drawn of them
    mutable std::mutex dataLock;
    dsp::MatchSpectrum refSpec, srcSpec, last;
    std::string lastWhich;
    std::vector<float> curve, refDraw, srcDraw;
    // a new filter, ready to be handed to the sound
    std::mutex slotLock;
    dsp::MatchKernel ready;
    bool haveReady = false;
    // filters no longer used, let go of away from the audio thread
    std::mutex graveLock;
    std::vector<std::shared_ptr<const dsp::ConvKernel>> grave = [] { std::vector<std::shared_ptr<const dsp::ConvKernel>> g; g.reserve(64); return g; }();
    std::array<std::shared_ptr<const dsp::ConvKernel>, 16> held;
    // learning
    mutable std::mutex lsrcLock, lrefLock;
    dsp::SpectrumLearner lsrc, lref;
    std::atomic<bool> learningSrc{false}, learningRef{false};
#if !defined(__EMSCRIPTEN__)
    std::thread worker;
    std::atomic<bool> quit{false};
    void work() {
        uint64_t built = 0;
        while (!quit.load()) {
            const uint64_t s = wantSeq.load();
            if (s != built) { built = s; build(); }
            std::vector<std::shared_ptr<const dsp::ConvKernel>> gone;
            { const std::lock_guard<std::mutex> l(graveLock); gone.assign(grave.begin(), grave.end()); grave.clear(); }
            gone.clear();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
#endif
    // the curve and its filter, from the spectra and the settings as they are now
    void build() {
        dsp::MatchSettings set;
        set.amount = wAmount.load(); set.smoothing = wSmooth.load(); set.maxBoost = wBoost.load(); set.maxCut = wCut.load();
        const bool lin = wLinear.load() != 0;
        dsp::MatchSpectrum r, s;
        { const std::lock_guard<std::mutex> l(dataLock); r = refSpec; s = srcSpec; }
        auto c = dsp::matchCurve(r, s, set);
        dsp::MatchKernel k = dsp::makeMatchKernel(c, rate.load(), lin);
        auto rd = dsp::smoothSpectrum(r, set.smoothing), sd = dsp::smoothSpectrum(s, set.smoothing);
        {
            const std::lock_guard<std::mutex> l(dataLock);
            curve = (r.valid() && s.valid()) ? std::move(c) : std::vector<float>();
            refDraw = std::move(rd); srcDraw = std::move(sd);
        }
        const std::lock_guard<std::mutex> l(slotLock);
        ready = std::move(k); haveReady = true;
    }
};

// The Finaliser (owner, entries 1045-1051): the last effect on the master. Match EQ, and after it the maximiser, each with a
// switch of its own. It learns as Match EQ does; the source is what comes in, before both.
struct FinaliserEffect : MatchEffect {
    dsp::Maximiser maxi;
    dsp::LoudnessMeter meter;
    std::atomic<float> gr{0.0f}, tip{0.0f}, nowLufs{-100.0f}, allLufs{-100.0f}, top{0.0f};
    std::atomic<bool> again{false};
    FinaliserEffect() {
        // (a match to another song is a hint, not a law: half of it, broadly, and no more than 6 dB, until it is turned up)
        list = {{"on", 1.0}, {"amount", 0.5}, {"smoothing", 0.5}, {"maxBoost", 6.0}, {"maxCut", 6.0}, {"linear", 0.0}, {"eqOn", 1.0},
                {"maxOn", 1.0}, {"gain", 0.0}, {"ceiling", -0.5}, {"character", 1.0}, {"speed", 0.5}};
    }
    void prepare(double r) override { MatchEffect::prepare(r); maxi.prepare(r); meter.prepare(r); rateHz = r; }
    int latency(const double *v) const override { return MatchEffect::latency(v) + dsp::maximiserLatency(rateHz); }
    void process(const double *v, float *l, float *r, int n) override {
        double first[6]; std::copy(v, v + 6, first); first[0] = on(v[0]) && on(v[6]) ? 1.0 : 0.0;
        MatchEffect::process(first, l, r, n);
        dsp::MaximiserParams p;
        p.on = on(v[0]) && on(v[7]); p.gain = v[8]; p.ceiling = v[9]; p.character = int(v[10] + 0.5); p.speed = v[11];
        maxi.process(p, l, r, n);
        if (again.exchange(false)) meter.reset();
        meter.add(l, r, n);
        float t = 0; for (int i = 0; i < n; ++i) t = std::max({t, std::fabs(l[i]), std::fabs(r[i])});
        const float fall = std::exp(-float(n) / (0.3f * float(rateHz))), g = float(maxi.gainReductionDb());
        gr = std::min(g, gr.load() * fall); top = std::max(t, top.load() * fall);
        nowLufs = float(meter.shortTerm());
        if ((sinceAll += n) >= int(rateHz / 4)) { sinceAll = 0; allLufs = float(meter.integrated()); }
    }
    /** "loudness" starts the measuring afresh; else as Match EQ */
    void learn(const std::string &which, bool start) override { if (which == "loudness") again = true; else MatchEffect::learn(which, start); }
  protected:
    void more(const std::function<void(const char *, double)> &say) const override {
        say("gr", gr.load()); say("lufs", nowLufs.load()); say("lufsAll", allLufs.load()); say("top", 20.0 * std::log10(std::max(1e-5f, top.load())));
    }
  private:
    double rateHz = 48000.0;
    int sinceAll = 0;
};

}  // namespace tidespor::render

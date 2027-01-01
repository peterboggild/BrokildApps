/*  The reproductions of the check of 261231.3 (C:\Users\peter\b\_build\Syre\audit\REPORT.md), each as a yes or no.  This file is
    compiled twice: for the engine as it is (namespace sy) and for the engine as published in 261231.3 (sy3, test/legacy3), so
    that sytest can show that every one of them is a fault there and right here.  AUDIT_NS and AUDIT_OLD are set by audit.cpp. */
namespace AUDIT_NS {
namespace audit {
typedef std::vector<std::pair<int, float>> Set;
struct Out { std::vector<float> L, R; };
static const double SR = 48000;
inline std::unique_ptr<Engine> eng (const Set& s = {})
{
    auto e = std::make_unique<Engine>(); e->prepare (SR);
    for (auto& x : Set { { p_cutoff, .38f }, { p_reso, .68f }, { p_envmod, .55f }, { p_accent, .7f } }) e->setParamValue (x.first, x.second);
    for (auto& x : s) e->setParamValue (x.first, x.second); return e;
}
inline void run (Engine& e, long n, Out* o = nullptr) { std::vector<float> L ((size_t) n), R ((size_t) n); for (long a = 0; a < n; a += 32) e.process (L.data() + a, R.data() + a, (int) std::min<long> (32, n - a)); if (o) { o->L.insert (o->L.end(), L.begin(), L.end()); o->R.insert (o->R.end(), R.begin(), R.end()); } }
inline double rmsDb (const Out& o, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b && i < o.L.size(); ++i) s += 0.5 * ((double) o.L[i] * o.L[i] + (double) o.R[i] * o.R[i]); return 10 * std::log10 (std::max (1e-20, s / std::max<size_t> (1, b - a))); }
inline double loudestDb (const Out& o) { double best = -200; const size_t w = 9600; for (size_t a = 0; a + w <= o.L.size(); a += 480) best = std::max (best, rmsDb (o, a, a + w)); return best; }
inline Out line (Engine& e, int notes, int len = 3000) { Out o; for (int k = 0; k < notes; ++k) { const int n = 33 + 5 * (k % 3); e.noteOn (n, k % 4 == 2 ? 1.f : .6f); run (e, len, &o); e.noteOff (n); run (e, len, &o); } return o; }
inline double apartDb (const Out& a, const Out& b) { double d = 0, s = 0; for (size_t i = 0; i < a.L.size() && i < b.L.size(); ++i) { d += std::pow ((double) a.L[i] - b.L[i], 2) + std::pow ((double) a.R[i] - b.R[i], 2); s += (double) a.L[i] * a.L[i] + (double) a.R[i] * a.R[i]; } return 10 * std::log10 (std::max (1e-20, d) / std::max (1e-20, s)); }

struct Result { const char* id; const char* what; bool right; std::string numbers; };
inline std::string fmt (const char* f, ...) { char b[300]; va_list a; va_start (a, f); std::vsnprintf (b, sizeof b, f, a); va_end (a); return b; }

inline std::vector<Result> all()
{
    std::vector<Result> R;
    //  F1  RESTART in a loop, and when the song is started again
    {   bool ok = true; std::string s;
        for (int loop : { 1, 2, 4 }) { auto e = eng ({ { p_restart, 4 } }); e->lane (L_ACCENT).len = 32; const double s16 = 15.0 / 120 * SR; long at = -1;
            for (int pass = 0; pass < 2; ++pass) for (int k = 0; k < loop * 16; ++k) { e->setTransport (120, k * .25, true); e->noteOn (36, .6f); run (*e, (long) (s16 * .5)); if (pass == 1 && k == 0) at = e->meter().noteCount; e->noteOff (36); run (*e, (long) (s16 * .5)); }
            ok = ok && at == 1; s += fmt (" %d", (int) at); }
        auto e = eng ({ { p_restart, 4 } }); for (int k = 0; k < 7; ++k) { e->setTransport (120, k * .25, true); e->noteOn (36, .6f); run (*e, 3000); e->noteOff (36); run (*e, 3000); }
        e->setTransport (120, 1.75, false); run (*e, (long) (SR * 5)); e->setTransport (120, 0, true); e->noteOn (36, .6f); run (*e, 100); const long again = e->meter().noteCount;
        R.push_back ({ "F1", "RESTART 4 BARS: a loop of 1, 2 or 4 bars restarts the lanes on each pass, and so does playing from the start again", ok && again == 1, "first note of the second pass is number" + s + "; after stop and play " + std::to_string (again) }); }
    //  F3  RESONANCE near 0
    {   auto lev = [] (float r, double& pk) { auto e = eng ({ { p_reso, r } }); Out o = line (*e, 8); pk = 0; for (float x : o.L) pk = std::max (pk, (double) std::fabs (x)); return loudestDb (o); }; double p0, p6; const double a = lev (0, p0), b = lev (.6f, p6);
        R.push_back ({ "F3", "RESONANCE at 0 is not far louder than at 60 % and does not reach the ceiling", a - b < 8.0 && p0 < 0.9, fmt ("%.1f dB over 60 %%, highest sample %.2f", a - b, p0) }); }
    //  F4  ROOM works from its first step at any DISTANCE
    {   auto out = [] (float room) { auto e = eng ({ { p_lx_amt, 1 }, { p_lp_amt, 1 }, { p_room, room } }); return line (*e, 8); }; const double d = apartDb (out (0), out (.3f)), d2 = apartDb (out (0), out (.05f));
        R.push_back ({ "F4", "with DISTANCE at 100 %, ROOM at 5 % and at 30 % are heard", d > -60 && d2 > -80, fmt ("ROOM 30 %% against 0: %.0f dB, 5 %%: %.0f dB", d, d2) }); }
    //  F5  DIRT at 0 % is clean
    {   //  the clean sound through the same split: a drive that has faded away under the note (WARP FOLD for one note, then none), against a drive at 0 %
        auto top = [] (const Out& o) { double hp = 0, z1 = 0, z2 = 0; const double a = std::exp (-2 * 3.14159265 * 3000 / SR); for (size_t i = 0; i < o.L.size(); ++i) { const double x = o.L[i]; z1 = a * z1 + (1 - a) * x; z2 = a * z2 + (1 - a) * z1; hp += (x - z2) * (x - z2); } return 10 * std::log10 (std::max (1e-20, hp)); };
        double worst = 0; std::string s;
        for (int en : { 2, 5, 8 }) { auto a = eng ({ { p_engine, (float) en }, { p_drive, 0 } }), b = eng ({ { p_engine, 0 } }); const Out x = line (*a, 8), y = line (*b, 8); const double d = std::max (std::fabs (top (x) - top (y)), std::fabs (loudestDb (x) - loudestDb (y))); worst = std::max (worst, d); s += fmt (" %.2f", d); }
        R.push_back ({ "F5", "a drive with DIRT at 0 % is the clean sound: level and the part above 3 kHz within a tenth of a dB of no drive", worst < 0.1, "ION DRIVE, RAZOR WING, SUPERNOVA at 0 %, dB from clean:" + s }); }
    //  F6  FILTER lane AMOUNT is no switch
    {   auto count = [] (float amt) { auto e = eng ({ { p_lf_amt, amt } }); LaneData& l = e->lane (L_FILTER); l.len = 1; l.a[0] = 3; int n = 0; for (int k = 0; k < 64; ++k) { e->noteOn (36, .6f); run (*e, 600); n += e->meter().filter == 2; e->noteOff (36); run (*e, 600); } return n; };
        const int lo = count (.001f), mid = count (.2f), hi = count (.4f);
        R.push_back ({ "F6", "FILTER lane AMOUNT: hardly any step takes its own filter at 0.1 %, about half at 20 %, all from 40 %", lo <= 3 && mid > 16 && mid < 48 && hi == 64, fmt ("%d, %d and %d of 64 notes", lo, mid, hi) }); }
    //  F7  every reply comes
    {   auto e = eng ({ { p_reply, 1 }, { p_replytime, 5 }, { p_replies, 3 }, { p_replygap, 1 }, { p_soft, 0 } }); int got = 0; bool low = true; const int notes = 48, total = notes + 70;
        for (int k = 0; k < total; ++k) { e->setTransport (120, k * .25, true); if (k < notes) e->noteOn (36, .6f); for (int j = 0; j < 375; ++j) { run (*e, 16); const double a = e->meter().replyAmp; if (a > 2e-3 && low) { ++got; low = false; } if (a < 1e-3) low = true; if (j == 94 && k < notes) e->noteOff (36); } }
        R.push_back ({ "F7", "REPLY AFTER 1 BAR x 3 on 48 sixteenths: all 80 sixteenths that should carry a reply do", got >= 80, fmt ("%d of 80", got) }); }
    //  F9  CLEAN is clean of GRUDGE too
    {   auto e = eng ({ { p_grudge, 1 } }); for (int k = 0; k < 12; ++k) { e->noteOn (36, 1); run (*e, 3000); e->noteOff (36); run (*e, 3000); } e->noteOn (6, 1); e->noteOn (36, .6f); run (*e, 2000);
        R.push_back ({ "F9", "GRUDGE at 100 %, twelve accents, then a note under CLEAN: no drive and no anger", e->meter().engine == 0 && e->meter().anger < 0.01f, fmt ("drive %d, anger %.2f", e->meter().engine, e->meter().anger) }); }
    //  F13  a control thrown under a note does not click
    {   struct T { const char* n; int p; float a, b; }; double worst = 0; std::string s;
        for (const T& t : { T { "SUB", p_sub, 0, .5f }, T { "VOLUME", p_volume, 0, -12 }, T { "CUTOFF", p_cutoff, .38f, 1 }, T { "RESONANCE", p_reso, .68f, 0 } }) { double w = 0;
            for (int ph = 0; ph < 6; ++ph) { auto e = eng ({ { t.p, t.a } }); e->noteOn (36, 1); Out o; run (*e, 12000 + ph * 97, &o); const size_t at = o.L.size(); e->setParamValue (t.p, t.b); run (*e, 4800, &o);
                auto corner = [&] (size_t a, size_t b) { double m = 0; for (size_t i = a + 2; i < b; ++i) m = std::max (m, std::fabs ((double) o.L[i] - 2.0 * o.L[i - 1] + o.L[i - 2])); return m; };
                w = std::max (w, corner (at - 8, at + 144) / std::max (1e-9, std::max (corner (at - 4800, at - 8), corner (at + 2400, at + 4800)))); }
            worst = std::max (worst, w); s += fmt (" %s %.1f", t.n, w); }
        R.push_back ({ "F13", "SUB, VOLUME, CUTOFF or RESONANCE thrown under a sounding note: no corner sharper than three times the note's own", worst < 3.0, "sharpest corner against the note's own:" + s }); }
    //  F16  the pedal gives the held key back
    {   auto e = eng(); e->noteOn (36, .6f); run (*e, 2400); e->sustain (true); e->noteOn (48, .6f); run (*e, 2400); e->noteOff (48); run (*e, 2400); e->sustain (false); run (*e, 2400); const int a = e->meter().note; const bool g = e->meter().gate;
        auto f = eng(); f->sustain (true); f->noteOn (36, .6f); run (*f, 2400); f->noteOn (48, .6f); run (*f, 2400); f->noteOff (36); run (*f, 2400); f->sustain (false); run (*f, 2400); const int b = f->meter().note;     // 48 still held and sounding: nothing moves
        auto h = eng(); h->noteOn (36, .6f); run (*h, 2400); h->sustain (true); h->noteOff (36); run (*h, 2400); h->sustain (false); run (*h, 24000);
        R.push_back ({ "F16", "36 held, pedal down, 48 played and let go, pedal up: 36 sounds; a key still sounding stays; no key left: silence", a == 36 && g && b == 48 && ! h->meter().gate && h->meter().amp < 1e-4f, fmt ("sounding %d (gate %d), %d, then amp %.5f", a, (int) g, b, h->meter().amp) }); }
    //  F17  REPLY NOW answers whatever is sounding
    {   auto e = eng ({ { p_replygap, 0 } }); double mx = 0; e->noteOn (7, 1); e->noteOn (36, .6f); e->noteOff (7); for (int k = 0; k < 800; ++k) { run (*e, 32); mx = std::max (mx, (double) e->meter().replyAmp); }
        auto f = eng ({ { p_replygap, 0 }, { p_reply, 1 } }); double mg = 0; f->noteOn (36, .6f); for (int k = 0; k < 800; ++k) { run (*f, 32); mg = std::max (mg, (double) f->meter().replyAmp); }       // without the key, IN THE GAPS still holds
        R.push_back ({ "F17", "REPLY NOW on a held note with REPLY WHEN at IN THE GAPS: the reply comes (and without the key it still waits)", mx > 0.05 && mg < 1e-4, fmt ("loudest reply %.3f; without the key %.3f", mx, mg) }); }
    //  R9  GRUDGE from its first steps
    {   auto eng10 = [] (float g) { auto e = eng ({ { p_grudge, g } }); for (int k = 0; k < 12; ++k) { e->noteOn (36, 1); run (*e, 3000); e->noteOff (36); run (*e, 3000); } e->noteOn (36, 1); run (*e, 1000); return e->meter().engine; };
        const int a = eng10 (.1f), b = eng10 (1);
        R.push_back ({ "R9", "GRUDGE at 10 %, a note hit and accented twelve times: the drive has come in, as at 100 %", a > 0 && b > 0, fmt ("drive %d at 10 %%, %d at 100 %%", a, b) }); }
    //  R8  VOLUME at its lowest is off
    {   auto e = eng ({ { p_volume, -36 } }); Out o = line (*e, 4); double pk = 0; for (float x : o.L) pk = std::max (pk, (double) std::fabs (x));
        R.push_back ({ "R8", "VOLUME at its lowest is silent", pk == 0.0, fmt ("highest sample %.5f", pk) }); }
    //  R1, R6, R7, R8 as they read
    {   const std::string d = formatValue (p_decay, spec (p_decay).def), t = formatValue (p_tune, 0.48f), b = formatValue (p_bendrange, 2.f), v = formatValue (p_volume, -36.f);
        R.push_back ({ "R1", "DECAY and ACCENT DECAY are 60 to 2000 ms and read in ms", spec (p_decay).kind == K_MS && spec (p_decay).lo == 60.f && spec (p_accdecay).hi == 2000.f && d.find ("ms") != std::string::npos, "DECAY reads " + d });
        R.push_back ({ "R6", "TUNE shows what it holds: +0.48 st, and whole semitones plainly", t == "+0.48 st" && formatValue (p_tune, -4.f) == "-4 st" && formatValue (p_tune, 0.f) == "+0 st", "0.48 reads " + t });
        R.push_back ({ "R7", "BEND RANGE is whole semitones, without a sign", b == "2 st" && normToValue (p_bendrange, 0.1f) == std::floor (normToValue (p_bendrange, 0.1f)), "2 reads " + b });
        R.push_back ({ "R8b", "VOLUME at its lowest reads OFF", v == "OFF", "it reads " + v }); }
    //  F8, F12 and the texts that told it wrong
    {   const std::string a = spec (p_legato).hint, b = spec (p_slidet).hint, c = spec (p_room).hint, d = spec (p_lf_amt).hint;
        R.push_back ({ "F8", "SLIDE BY OVERLAP says that it needs NOTE LENGTH AS PLAYED", a.find ("AS PLAYED") != std::string::npos, a.substr (0, 60) });
        R.push_back ({ "F12", "SLIDE TIME says what the time is: two thirds of the way", b.find ("two thirds") != std::string::npos, b.substr (0, 60) });
        R.push_back ({ "R4b", "ROOM says that it needs PLACE or DISTANCE, FILTER lane AMOUNT how it grows", c.find ("DISTANCE") != std::string::npos && d.find ("40 %") != std::string::npos, c.substr (0, 50) }); }
    return R;
}
//  what one step of a MIDI controller (1/127 of the travel) changes, at its worst place: the level above 2 kHz and overall, in dB
inline double ccStep (int p, const Set& base, std::string* where = nullptr)
{
    double worst = 0; int at = 0;
    for (int k = 0; k < 127; k += 3) { double lv[2][2];
        for (int h = 0; h < 2; ++h) { Set s = base; auto e = eng (s); e->setParam (p, (float) (k + h) / 127.f); Out o = line (*e, 6, 4000);
            double hp = 0, z1 = 0, z2 = 0, all = 0; const double a = std::exp (-2 * 3.14159265 * 2000 / SR); for (size_t i = 0; i < o.L.size(); ++i) { const double x = o.L[i]; z1 = a * z1 + (1 - a) * x; z2 = a * z2 + (1 - a) * z1; const double y = x - z2; hp += y * y; all += x * x; }
            lv[h][0] = 10 * std::log10 (std::max (1e-20, hp)); lv[h][1] = 10 * std::log10 (std::max (1e-20, all)); }
        const double d = std::max (std::fabs (lv[1][0] - lv[0][0]), std::fabs (lv[1][1] - lv[0][1])); if (d > worst) { worst = d; at = k; } }
    if (where) *where = std::to_string (at); return worst;
}
}}

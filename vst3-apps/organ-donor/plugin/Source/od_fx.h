#pragma once
#include <vector>
/*  ORGAN DONOR - the signal path after the generators: the scanner vibrato / chorus, the preamp drive, the Leslie.
    Design: BrokildApps/ORGAN-DONOR-DESIGN.md section 3 (scanner, drive, Leslie).

    SCANNER: the B-3's vibrato is a delay line (an LC ladder, after Werner & Dunkel) read by a rotating capacitive
    scanner. The read point sweeps out along the line and back, so the delay follows a rounded triangle and the pitch a
    rounded square wave - the Hammond "throb". Further down the line is darker (the ladder is a low-pass). V1/V2/V3
    scan a third, two thirds, all of the line; C1/C2/C3 mix the scanned signal with the dry one (a moving comb).
    DRIVE: the organ preamp and the Leslie's valve amplifier: an asymmetric valve curve at 4x oversampling. GAIN NEUTRAL
    (the owner, 2026-12-11): the output is held to the loudness of the input, measured over a sliding window, so DRIVE
    changes the colour and never the level, at any registration, swell or volume (within 0.6 dB, driveprobe).
    LESLIE (after Smith, Serafin, Abel & Berners 2002): an 800 Hz crossover; the horn is a rotating source 15 cm off
    the axis, so each microphone hears it through a delay that follows the distance (doppler), brighter and louder
    when the mouth faces it, plus two cabinet reflections; the drum is mostly amplitude modulation with a little
    doppler. Horn and drum spin up and down with their own inertia; STOP brakes them.                               */

#include "od_dsp.h"
#include "../../../../BrokildWorldFX/src/bwfx_dsp.h"

namespace od {

class Scanner
{
public:
    void prepare (double fs);
    void reset();
    /** mode 0..5 = V1 V2 V3 C1 C2 C3 */
    void setMode (int m) { mode = m; }
    void process (float* x, int n);
    float position() const { return pos; }    // 0..1 along the line, for the panel
private:
    double fs = 48000, phase = 0, inc = 0;
    int mode = 2;
    float depthNow = 1, mixNow = 0, lp = 0, pos = 0;
    bool  primed = false;
    SincDelay line;
};

class Drive
{
public:
    void prepare (double fs);
    void reset();
    void setDrive (float d);
    void process (float* x, int n);
private:
    inline float shape (float x) const { return (float) (std::tanh (g * x + bias) - tb) * makeup; }
    bwfx::HalfBand up1, up2, dn1, dn2;
    float g = 1, bias = 0, tb = 0, makeup = 1, amt = 0;
    double dcx = 0, dcy = 0, dcR = 0.999;
    //  gain neutrality: the output is held to the loudness of the input, measured. The input is read through a
    //  delay equal to the oversampling chain's own latency (measured at prepare), so the two loudnesses line up.
    //  loudness = mean square over a sliding window (exact, no long memory: a released chord is forgotten one
    //  window later, where an exponential average would keep the match where the chord needed it)
    std::vector<double> sqIn, sqOut; double sumIn = 0, sumOut = 0; int win = 720, wPos = 0, wCount = 0;
    //  and a short window beside it: the match takes whichever asks for LESS gain, so the boost a loud chord
    //  needed never stays on the quiet note left when it is released
    std::vector<double> qIn, qOut; double qsIn = 0, qsOut = 0; int qwin = 144, qPos = 0, qCount = 0;
    double comp = 1, compA = 0.999;
    float dly[64] = {}; int dlyW = 0, lat = 0;
};

struct LeslieParams
{
    bool  on = true;
    int   speed = 0;          // 0 slow (chorale), 1 fast (tremolo), 2 stop (brake)
    float balance = 0;        // -1 drum only .. +1 horn only
    float spread = 0.8f;      // 0 the two mics together (mono) .. 1 opposite sides of the cabinet
};

class Leslie
{
public:
    void prepare (double fs);
    void reset();
    void setParams (const LeslieParams& p) { P = p; }
    /** mono in, stereo out (L and R written) */
    void process (const float* in, float* L, float* R, int n);
    double hornHz() const { return hornSpeed; }
    double drumHz() const { return drumSpeed; }
    double hornAngle() const { return hornTh; }
    double drumAngle() const { return drumTh; }
private:
    double fs = 48000;
    LeslieParams P;
    Biquad lp1, lp2, hp1, hp2, hornPeak, hornTop, drumBody;
    SincDelay hornLine, drumLine;
    double hornTh = 0.3, drumTh = 1.9, hornSpeed = 0.83, drumSpeed = 0.67;
    float pathLp[2][3] = {}, drumLp[2] = {};
    float onMix = 1, spreadNow = 0.8f, balNow = 0;
    bool  primed = false;           // the first block starts where the parameters are, it does not glide there
};

/*  SPRING: the amplifier's spring reverb (the Vox and Farfisa were played through amps that had one; the Hammond A-100
    and M-series had one built in). Three springs, each a delay loop with a long cascade of first-order allpasses in it:
    a helical spring is stiffness-dominated, high frequencies travel faster, and every reflection arrives as a downward
    chirp - the "boing" is the dispersion, not an EQ. Ported from Black Rider. Stereo in, stereo out.               */
class SpringReverb
{
public:
    void prepare (double fs);
    void reset();
    /** dwell 0..1 = how long the springs ring, tone 0..1 = 1.5..7 kHz, mix 0..1 */
    void setParams (float dwell, float tone, float mix);
    void process (float* L, float* R, int n);
    bool idle() const { return mixNow < 1e-4f && std::fabs (tail) < 1e-6f; }
private:
    struct Line { std::vector<float> b; int w = 0;
        void prepare (int n) { b.assign ((size_t) std::max (16, n + 8), 0.0f); w = 0; }
        void reset() { std::fill (b.begin(), b.end(), 0.0f); w = 0; }
        void push (float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
        float read (int d) const { int r = w - 1 - d; while (r < 0) r += (int) b.size(); return b[(size_t) r]; } };
    struct Spring
    {
        static constexpr int MAX_AP = 256;
        Line line; float apz[MAX_AP] = {}; int nAp = 60, delay = 1000; float apA = 0.75f;
        float lpZ = 0, lpA = 0.3f, hpZ = 0, hpA = 0.01f, last = 0;
        void prepare (double fs, float ms, int stagesAt48k, float coef);
        void reset();
        float tick (float x, float fb);
    };
    double fs = 48000;
    Spring sp[3];
    Line dif1, dif2;
    int d1 = 178, d2 = 283;
    float dwell = 0.5f, toneHz = 3500, mixT = 0, mixNow = 0, tail = 0;
};

} // namespace od

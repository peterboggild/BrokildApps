#pragma once
/*  ORGAN DONOR - the signal path after the generators: the scanner vibrato / chorus, the preamp drive, the Leslie.
    Design: BrokildApps/ORGAN-DONOR-DESIGN.md section 3 (scanner, drive, Leslie).

    SCANNER: the B-3's vibrato is a delay line (an LC ladder, after Werner & Dunkel) read by a rotating capacitive
    scanner. The read point sweeps out along the line and back, so the delay follows a rounded triangle and the pitch a
    rounded square wave - the Hammond "throb". Further down the line is darker (the ladder is a low-pass). V1/V2/V3
    scan a third, two thirds, all of the line; C1/C2/C3 mix the scanned signal with the dry one (a moving comb).
    DRIVE: the organ preamp and the Leslie's valve amplifier: an asymmetric valve curve at 4x oversampling, level
    matched at a reference amplitude so DRIVE changes the colour more than the loudness.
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

} // namespace od

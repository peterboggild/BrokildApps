#pragma once
/*  The standard riff: what the panel's DEMO plays (never sent to the host), and what the factory sounds are levelled on
    (sytest, section "sounds").  Sixteen sixteenths; a rest is note -1.  Two accents by velocity, two slides by overlap. */
namespace sy {
struct RiffStep { int note; float vel; bool slide; };
static const RiffStep DEMO_RIFF[16] = {
    { 33, 0.6f, false }, { 33, 0.6f, false }, { 45, 1.0f, false }, { 33, 0.6f, false },
    { 36, 0.6f, true  }, { 33, 0.6f, false }, { 31, 0.6f, false }, { 33, 0.6f, false },
    { -1, 0.0f, false }, { 40, 1.0f, false }, { 33, 0.6f, false }, { 33, 0.6f, false },
    { 38, 0.6f, true  }, { 33, 0.6f, false }, { 43, 0.6f, false }, { 33, 0.6f, false } };
static const double DEMO_BPM = 126.0;
static const double DEMO_GATE = 0.5, DEMO_SLIDE_GATE = 1.12;      // of a sixteenth
}

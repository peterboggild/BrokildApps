// COPIED from Spor by its tools/sync-loud.mjs: change it there, not here.
// What every stock effect and instrument is, to whoever runs it (the renderer, the engine, the browser, Mixalot: Loud).
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace tidespor::render {

/** A note for an instrument, at a sample of the block: on (with its velocity) or off; key 255 off: every note off */
struct Note { int at = 0; bool on = false; uint8_t key = 0, vel = 0; };
/** A sample an instrument plays: its sound (not owned: `keep` holds it) at its own rate; r == l for mono */
struct Sample { std::shared_ptr<const void> keep; const float *l = nullptr, *r = nullptr; int64_t frames = 0; double rate = 48000; };

struct Param {
    std::string name;
    double fallback;                 // the effect's own default, used when the session does not have the parameter
};

struct Effect {
    virtual ~Effect() = default;
    /** The parameters this effect has, in the order `process` wants their values. */
    virtual const std::vector<Param> &params() const = 0;
    virtual void prepare(double sampleRate) = 0;
    /** After prepare, before it is first heard, with the parameter values it starts with: what takes long to work out for
        them is worked out now (the Reverb's space), so it is there from the first note. Not on the audio thread. */
    virtual void begin(const double * /*value*/) {}
    /** The song's tempo, for effects that keep time. */
    virtual void setTempo(double /*bpm*/) {}
    /** How many samples late the output is with these parameter values (as they are at the start).
        The renderer moves the track back by this much. */
    virtual int latency(const double * /*value*/) const { return 0; }
    // its look-ahead is read once, at the start (so the sound never moves in time while it plays): a new one needs the
    // effect made afresh, which the application does when the setting changes
    virtual bool latencyAtStart() const { return false; }
    /** Process n samples of stereo in place, with the parameter values as they are now. */
    virtual void process(const double *value, float *left, float *right, int n) = 0;
    /** The same, listening to another channel's sound (keyL, keyR: these n samples of it); null: that channel cannot be had,
        and the effect hears silence (a compressor lets the sound through, a gate stays open). Only for effects that take one. */
    virtual void processKeyed(const double *value, float *left, float *right, int n, const float * /*keyL*/, const float * /*keyR*/) { process(value, left, right, n); }
    /** An instrument (Spor's samplers): plays these notes (in order) on its samples, ADDING its sound to the block */
    virtual bool isInstrument() const { return false; }
    virtual void play(const double * /*value*/, float * /*left*/, float * /*right*/, int /*n*/, const Note * /*notes*/, int /*numNotes*/,
                      const Sample * /*samples*/, int /*numSamples*/) {}
    /** What a Mixalot shows on its meters, in the order its window reads them (mixalot_fx.h); the count written, 0: none.
        Read while it plays, from another thread: a picture, not exact. */
    virtual int meters(float * /*out*/, int /*max*/) const { return 0; }
    /** The last n mono samples before it and after it (a Mixalot's spectrum), n at most 8192; false: none */
    virtual bool ring(float * /*pre*/, float * /*post*/, int /*n*/) const { return false; }

    // ---- what Match EQ needs besides numbers (owner, entries 792-793); the others ignore these ----
    /** It renders a file, not live: anything it works out on another thread is worked out on the spot instead. */
    virtual void setOffline(bool /*offline*/) {}
    /** Data saved with the song beside the parameters, by name (Match EQ: "ref" and "src", its learned spectra in dB at
        its grid's 241 points; empty: none). Called from the message thread. */
    virtual void setData(const std::string & /*name*/, const std::vector<float> & /*values*/) {}
    /** Start (true) or stop (false) learning: "src" what comes into it, "ref" what is fed to it (feed). Message thread. */
    virtual void learn(const std::string & /*which*/, bool /*on*/) {}
    /** Sound for a learner from somewhere else in the song (the engine's tap on a track or the master). Audio thread. */
    virtual void feed(const std::string & /*which*/, const float * /*left*/, const float * /*right*/, int /*n*/) {}
    /** How it is: learning, what it has learned, what it draws, as JSON text ("" if it has nothing to say). Message thread. */
    virtual std::string report() const { return {}; }
};

}  // namespace tidespor::render

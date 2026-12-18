#pragma once

/*  MIXALOT - THE LINK. Every Bus Strip and the Mix Master in a session share
    one small named block of memory ("Local\\BrokildMixalot3", a Windows file
    mapping in the login session - the mechanism DrumEQ's kit uses, KitLink.h).
    Compiled into both plug-ins; header only.

    WHAT IS IN IT
      * one slot per BUS STRIP: who it is, its bus type, its track's name, its
        locks, its live output loudness, a heartbeat (older than 2.5 s = gone),
        a snapshot of its settings (for the MIX file), and its side of LISTEN ALL;
      * the MASTER's word: a LISTEN ALL generation ("start listening"), a stop
        generation ("stop now and work it out"), and per bus an OUT command
        ("set your OUT to this" - the balance) and a SETTINGS command ("take
        all of these": every value, the preset name, the locks - what LOAD MIX,
        MASTER mode and UNDO LISTEN ALL send), each answered by the bus.

    LISTEN ALL, step by step
      1. the master bumps listenGen; every live bus whose listenAck differs
         starts its own capture and answers listenAck = listenGen, state LISTENING;
      2. the master bumps stopGen (after the passage); each bus analyses its own
         capture exactly as its own LISTEN does (locks respected) and publishes
         state DONE with what it measured, among it the loudness its output now
         has over that passage (lufsAfter) - or FAILED;
      3. the master computes the balance and sends each bus an OUT command; the
         bus takes it (unless OUT is locked) and answers outAck.
    Every bus hears the SAME passage, at the same time.

    THREADS. Everything runs on the message thread (processor-side timers),
    never the audio thread. The settings snapshot is a seqlock.

    VERSIONING. A new layout gets a new name (the DrumEQ rule), so an old
    instance never misreads a new block. Elsewhere than Windows the link is
    inert and every call is harmless. */

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>

#if defined(_WIN32)
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#endif

namespace mixlink
{
constexpr uint32_t kMagic   = 0x584C4D42u;   // 'BMLX'
constexpr uint32_t kVersion = 3;            // 2: the SETTINGS command (MIX file, MASTER mode, undo); 3: heard time
constexpr int      kBuses   = 32;
constexpr int      kVals    = 64;
constexpr int      kNameW   = 8;             // 32 characters, packed in words
constexpr uint64_t kStaleMs = 2500;
//  signed: a heartbeat written after "now" was read must count as fresh, not
//  wrap around to an age of 584 million years
inline bool stale (uint64_t now, uint64_t beat) { return (int64_t) (now - beat) > (int64_t) kStaleMs; }

//  the bus's locks: a set bit = LISTEN (its own and LISTEN ALL) leaves that
//  part alone. A locked compressor does not lock INPUT (MIXALOT-DESIGN.md 5).
enum LockBit : uint32_t
{
    L_INPUT = 1u << 0, L_EQ = 1u << 1, L_COMP = 1u << 2, L_TRANS = 1u << 3,
    L_SAT = 1u << 4, L_DS = 1u << 5, L_OUT = 1u << 6
};
constexpr uint32_t kAllLocks = 0x7Fu;

enum ListenState : int32_t { S_IDLE = 0, S_LISTENING = 1, S_ANALYSING = 2, S_DONE = 3, S_FAILED = 4 };

struct Bus
{
    std::atomic<uint64_t> id, beatMs;
    std::atomic<int32_t>  busType;          // bs::BusType
    std::atomic<uint32_t> locks;            // LockBit set
    std::atomic<uint32_t> name[kNameW];     // the track's name, as the host gave it
    std::atomic<float>    lufsM, lufsS;     // the bus's OUTPUT, live
    std::atomic<float>    out;              // its OUT now (dB)

    //  LISTEN ALL, the bus's side
    std::atomic<uint32_t> listenAck;        // the listenGen it answered
    std::atomic<uint32_t> stopAck;          // the stopGen it answered
    std::atomic<int32_t>  listenState;      // ListenState
    std::atomic<float>    lisSec, lisLufsRaw, lisInDelta, lisLufsAfter;
    std::atomic<float>    lisHeardS;        // how much of the passage the bus was heard for (s)
    std::atomic<uint32_t> lisReport[24];    // the bus's own report line, 96 characters

    //  the balance: the master writes outValue then bumps outSeq; the bus takes
    //  it and answers outAck = outSeq (with outTaken = 0 if OUT was locked)
    std::atomic<uint32_t> outSeq, outAck;
    std::atomic<float>    outValue;
    std::atomic<int32_t>  outTaken;

    //  the settings snapshot (for the MIX file), a seqlock
    std::atomic<uint32_t> seq, count;
    std::atomic<float>    v[kVals];
    std::atomic<uint32_t> preset[kNameW];

    //  the SETTINGS command: the master fills it (as a seqlock), then bumps
    //  setSeq; the bus takes every value and answers setAck = setSeq. Values are
    //  in the parameter table's order (bs_params.cpp - it only ever grows at
    //  its end, so both sides agree on every index they both have).
    std::atomic<uint32_t> setSeq, setAck, setWrite, setCount, setLocks, setHasLocks;
    std::atomic<float>    sv[kVals];
    std::atomic<uint32_t> setPreset[kNameW];
};

struct Block
{
    std::atomic<uint32_t> magic, version, size, pad_;
    std::atomic<uint64_t> masterId, masterBeatMs;
    std::atomic<uint32_t> listenGen, stopGen;
    std::atomic<int32_t>  listenKeep;       // KEEP BUS LEVEL for this LISTEN ALL
    std::atomic<int32_t>  exportClean;      // EXPORT CLEAN: the master asks every bus to step out
                                            // (was padding: the layout did not change, so v3 stays)
    Bus bus[kBuses];
};

static_assert (std::atomic<uint64_t>::is_always_lock_free, "the link needs lock-free atomics");

//  the block's name. TESTS MUST SET THEIR OWN before any instance opens: the
//  block is session-wide, and a test master on the default name would send
//  LISTEN ALL to the Bus Strips in a DAW that happens to be open.
inline std::wstring& blockName() { static std::wstring n = L"Local\\BrokildMixalot3"; return n; }

inline uint64_t nowMs()
{
   #if defined(_WIN32)
    return (uint64_t) GetTickCount64();
   #else
    return 0;
   #endif
}

inline void packText (std::atomic<uint32_t>* dst, int words, const std::string& s)
{
    char buf[24 * 4 + 1] = {};
    std::memcpy (buf, s.c_str(), std::min (s.size(), (size_t) words * 4 - 1));     // the rest stays 0
    for (int i = 0; i < words; ++i) { uint32_t w; std::memcpy (&w, buf + i * 4, 4); dst[i].store (w, std::memory_order_relaxed); }
}

inline std::string unpackText (const std::atomic<uint32_t>* src, int words)
{
    char buf[24 * 4 + 1] = {};
    for (int i = 0; i < words; ++i) { const uint32_t w = src[i].load (std::memory_order_relaxed); std::memcpy (buf + i * 4, &w, 4); }
    buf[words * 4 - 1] = 0;
    return std::string (buf);
}

//==============================================================================
//  the mapping itself; BusLink and MasterLink below are its two users
class Mapping
{
public:
    ~Mapping() { detach(); }

    bool attach()
    {
       #if defined(_WIN32)
        if (blk != nullptr) return true;
        map = CreateFileMappingW (INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, (DWORD) sizeof (Block),
                                  blockName().c_str());
        if (map == nullptr) return false;
        const bool creator = GetLastError() != ERROR_ALREADY_EXISTS;
        blk = (Block*) MapViewOfFile (map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof (Block));
        if (blk == nullptr) { CloseHandle (map); map = nullptr; return false; }
        if (creator)
        {
            //  a fresh mapping is zero-filled; the magic goes LAST with release
            //  semantics, so a joiner never sees a half-written block
            blk->version.store (kVersion);
            blk->size.store ((uint32_t) sizeof (Block));
            blk->magic.store (kMagic, std::memory_order_release);
        }
        else
        {
            for (int i = 0; i < 200 && blk->magic.load (std::memory_order_acquire) != kMagic; ++i) Sleep (1);
            if (blk->magic.load (std::memory_order_acquire) != kMagic || blk->version.load() != kVersion
                || blk->size.load() != (uint32_t) sizeof (Block))
            { detach(); return false; }
        }
        return true;
       #else
        return false;
       #endif
    }

    void detach()
    {
       #if defined(_WIN32)
        if (blk != nullptr) UnmapViewOfFile (blk);
        if (map != nullptr) CloseHandle (map);
       #endif
        blk = nullptr; map = nullptr;
    }

    Block* block() const { return blk; }

    static uint64_t makeId (const void* self)
    {
       #if defined(_WIN32)
        uint64_t id = ((uint64_t) GetCurrentProcessId() << 40) ^ ((uint64_t) GetTickCount64() << 8) ^ (uint64_t) (uintptr_t) self;
       #else
        uint64_t id = (uint64_t) (uintptr_t) self;
       #endif
        return id == 0 ? 1 : id;
    }

private:
    Block* blk = nullptr;
   #if defined(_WIN32)
    HANDLE map = nullptr;
   #else
    void* map = nullptr;
   #endif
};

//==============================================================================
//  A TRACK's end of the link (Mixalot: Drum, Mixalot: Guitar, DrumEQ): it only
//  reads - the master's EXPORT CLEAN. It takes no bus slot.
class TrackLink
{
public:
    bool open() { return m.attach(); }
    //  atomics only: safe on the audio thread. A master that has gone leaves no track clean.
    bool exportClean() const
    {
        auto* b = m.block();
        if (b == nullptr || b->exportClean.load (std::memory_order_relaxed) == 0 || b->masterId.load() == 0) return false;
        return ! stale (nowMs(), b->masterBeatMs.load());
    }
private:
    Mapping m;
};

//==============================================================================
//  A BUS STRIP's end of the link
class BusLink
{
public:
    ~BusLink() { close(); }

    bool open() { if (! m.attach()) return false; id = Mapping::makeId (this); return true; }
    void close()
    {
        if (auto* b = m.block(); b != nullptr && slot >= 0) { b->bus[slot].beatMs.store (0); b->bus[slot].id.store (0); }
        slot = -1;
        m.detach();
    }
    bool isOpen() const { return m.block() != nullptr; }

    //  every tick: presence, type, name, locks, the live meters
    void beat (int busType, const std::string& trackName, uint32_t locks, float lufsM, float lufsS, float out)
    {
        auto* b = m.block();
        if (b == nullptr) return;
        if (! claim()) return;
        auto& s = b->bus[slot];
        s.busType.store (busType);
        s.locks.store (locks);
        s.lufsM.store (lufsM); s.lufsS.store (lufsS); s.out.store (out);
        if (trackName != lastName) { packText (s.name, kNameW, trackName); lastName = trackName; }
        s.beatMs.store (nowMs(), std::memory_order_release);
    }

    //  the settings snapshot, written when they change
    void publish (const float* v, int n, const std::string& presetName)
    {
        auto* b = m.block();
        if (b == nullptr || slot < 0) return;
        auto& s = b->bus[slot];
        n = n < kVals ? n : kVals;
        const uint32_t q = s.seq.load();
        s.seq.store (q | 1u);
        std::atomic_thread_fence (std::memory_order_release);     // the data cannot move ahead of the odd mark
        for (int i = 0; i < n; ++i) s.v[i].store (v[i], std::memory_order_relaxed);
        s.count.store ((uint32_t) n, std::memory_order_relaxed);
        packText (s.preset, kNameW, presetName);
        s.seq.store ((q | 1u) + 1u, std::memory_order_release);
    }

    //  ---- LISTEN ALL ----------------------------------------------------------
    //  true once per new LISTEN ALL from a live master: start listening
    bool listenRequested (bool& keepLevel)
    {
        auto* b = m.block();
        if (b == nullptr || slot < 0 || ! masterAlive()) return false;
        auto& s = b->bus[slot];
        const uint32_t g = b->listenGen.load (std::memory_order_acquire);
        if (g == 0 || g == s.listenAck.load()) return false;
        s.listenAck.store (g);
        s.stopAck.store (b->stopGen.load());       // an old stop is not this LISTEN's stop
        keepLevel = b->listenKeep.load() != 0;
        return true;
    }
    //  true once when the master says "stop now"
    bool stopRequested()
    {
        auto* b = m.block();
        if (b == nullptr || slot < 0) return false;
        auto& s = b->bus[slot];
        const uint32_t g = b->stopGen.load (std::memory_order_acquire);
        if (g == s.stopAck.load()) return false;
        s.stopAck.store (g);
        return true;
    }
    void setListenState (int st) { if (auto* b = m.block(); b != nullptr && slot >= 0) b->bus[slot].listenState.store (st); }
    void setListenResult (float sec, float lufsRaw, float inDelta, float lufsAfter, float heardS, const std::string& report)
    {
        auto* b = m.block();
        if (b == nullptr || slot < 0) return;
        auto& s = b->bus[slot];
        s.lisSec.store (sec); s.lisLufsRaw.store (lufsRaw); s.lisInDelta.store (inDelta); s.lisLufsAfter.store (lufsAfter);
        s.lisHeardS.store (heardS);
        packText (s.lisReport, 24, report);
    }

    //  ---- the balance -----------------------------------------------------------
    //  a new OUT from the master; the caller answers with answerOut()
    bool outCommand (float& outDb)
    {
        auto* b = m.block();
        if (b == nullptr || slot < 0) return false;
        auto& s = b->bus[slot];
        const uint32_t q = s.outSeq.load (std::memory_order_acquire);
        if (q == s.outAck.load()) return false;
        outDb = s.outValue.load();
        pendingOut = q;
        return true;
    }
    void answerOut (bool taken)
    {
        auto* b = m.block();
        if (b == nullptr || slot < 0) return;
        b->bus[slot].outTaken.store (taken ? 1 : 0);
        b->bus[slot].outAck.store (pendingOut, std::memory_order_release);
    }

    //  ---- the SETTINGS command --------------------------------------------------------
    //  a new set from the master: values (n of them), the preset name, and the
    //  locks if it carries them. The caller applies it, REPUBLISHES its snapshot,
    //  and only then answers (answerSettings) - so the master never sees the
    //  answer next to the old snapshot and takes that for a change on the bus.
    bool settingsCommand (float* v, int& n, std::string& presetName, bool& hasLocks, uint32_t& lockBits)
    {
        auto* b = m.block();
        if (b == nullptr || slot < 0) return false;
        auto& s = b->bus[slot];
        const uint32_t q = s.setSeq.load (std::memory_order_acquire);
        if (q == s.setAck.load()) return false;
        for (int tries = 0; tries < 8; ++tries)
        {
            const uint32_t w0 = s.setWrite.load (std::memory_order_acquire);
            if (w0 & 1u) continue;
            n = (int) s.setCount.load (std::memory_order_relaxed);
            n = n < kVals ? n : kVals;
            for (int i = 0; i < n; ++i) v[i] = s.sv[i].load (std::memory_order_relaxed);
            presetName = unpackText (s.setPreset, kNameW);
            hasLocks = s.setHasLocks.load() != 0;
            lockBits = s.setLocks.load();
            std::atomic_thread_fence (std::memory_order_acquire);
            if (s.setWrite.load (std::memory_order_acquire) == w0) { pendingSet = q; return true; }
        }
        return false;      // torn: try again next tick
    }
    void answerSettings()
    {
        auto* b = m.block();
        if (b != nullptr && slot >= 0 && pendingSet != 0) b->bus[slot].setAck.store (pendingSet, std::memory_order_release);
        pendingSet = 0;
    }

    bool masterAlive() const
    {
        auto* b = m.block();
        if (b == nullptr || b->masterId.load() == 0) return false;
        return ! stale (nowMs(), b->masterBeatMs.load());
    }
    int slotIndex() const { return slot; }

    //  EXPORT CLEAN as the live master asks it. Atomics only: safe on the
    //  audio thread. A master that has gone leaves no bus clean.
    bool exportClean() const
    {
        auto* b = m.block();
        return b != nullptr && b->exportClean.load (std::memory_order_relaxed) != 0 && masterAlive();
    }

private:
    bool claim()
    {
        auto* b = m.block();
        if (slot >= 0 && b->bus[slot].id.load() == id) return true;
        slot = -1;
        const uint64_t now = nowMs();
        for (int i = 0; i < kBuses && slot < 0; ++i)
        {
            auto& s = b->bus[i];
            uint64_t cur = s.id.load();
            const bool free = cur == 0 || stale (now, s.beatMs.load());
            if (free && s.id.compare_exchange_strong (cur, id))
            {
                slot = i;
                //  a reused slot: start clean, and do not answer an old LISTEN
                s.listenState.store (S_IDLE);
                s.listenAck.store (b->listenGen.load());
                s.stopAck.store (b->stopGen.load());
                s.outAck.store (s.outSeq.load());
                s.setAck.store (s.setSeq.load());
                lastName.clear();
            }
        }
        return slot >= 0;
    }

    Mapping m;
    uint64_t id = 0;
    int slot = -1;
    uint32_t pendingOut = 0, pendingSet = 0;
    std::string lastName = "\x01";
};

//==============================================================================
//  the MIX MASTER's end
struct BusView
{
    int slot = -1;
    int busType = 0;
    std::string name, report;
    uint32_t locks = 0;
    float lufsM = -70, lufsS = -70, out = 0;
    int listenState = 0;
    bool answered = false;            // answered THIS LISTEN ALL
    float sec = 0, lufsRaw = -200, inDelta = 0, lufsAfter = -200, heardS = 0;
    bool outPending = false;          // an OUT command not yet answered
    bool outTaken = false;
    bool setPending = false;          // a SETTINGS command not yet taken
    std::string preset;               // its preset's name (from the snapshot)
};

class MasterLink
{
public:
    ~MasterLink() { close(); }

    bool open() { if (! m.attach()) return false; id = Mapping::makeId (this); return true; }
    void close()
    {
        if (auto* b = m.block(); b != nullptr && b->masterId.load() == id) { b->exportClean.store (0); b->masterId.store (0); }
        m.detach();
    }
    bool isOpen() const { return m.block() != nullptr; }

    //  every tick. false = another live master holds the role (one per session)
    bool beat()
    {
        auto* b = m.block();
        if (b == nullptr) return false;
        uint64_t cur = b->masterId.load();
        const uint64_t now = nowMs();
        if (cur != id)
        {
            const bool free = cur == 0 || stale (now, b->masterBeatMs.load());
            if (! free || ! b->masterId.compare_exchange_strong (cur, id)) return false;
        }
        b->masterBeatMs.store (now, std::memory_order_release);
        return true;
    }
    bool isMaster() const { auto* b = m.block(); return b != nullptr && b->masterId.load() == id; }
    //  the heartbeat from the AUDIO thread (atomics only): while the host runs
    //  the master's audio - an offline export with the message thread busy -
    //  the buses still see a live master, and EXPORT CLEAN holds
    void audioBeat()
    {
        if (auto* b = m.block(); b != nullptr && b->masterId.load (std::memory_order_relaxed) == id)
            b->masterBeatMs.store (nowMs(), std::memory_order_release);
    }
    //  EXPORT CLEAN for every bus; only the master that holds the role writes it
    void setClean (bool on)
    {
        if (auto* b = m.block(); b != nullptr && b->masterId.load() == id)
            b->exportClean.store (on ? 1 : 0, std::memory_order_relaxed);
    }

    //  the live buses
    int buses (BusView* out, int max) const
    {
        auto* b = m.block();
        if (b == nullptr) return 0;
        const uint64_t now = nowMs();
        const uint32_t g = b->listenGen.load();
        int n = 0;
        for (int i = 0; i < kBuses && n < max; ++i)
        {
            const auto& s = b->bus[i];
            if (s.id.load() == 0 || stale (now, s.beatMs.load())) continue;
            BusView& v = out[n++];
            v = BusView {};
            v.slot = i;
            v.busType = s.busType.load();
            v.name = unpackText (s.name, kNameW);
            v.locks = s.locks.load();
            v.lufsM = s.lufsM.load(); v.lufsS = s.lufsS.load(); v.out = s.out.load();
            v.answered = g != 0 && s.listenAck.load() == g;
            v.listenState = v.answered ? s.listenState.load() : S_IDLE;
            v.sec = s.lisSec.load(); v.lufsRaw = s.lisLufsRaw.load(); v.inDelta = s.lisInDelta.load(); v.lufsAfter = s.lisLufsAfter.load(); v.heardS = s.lisHeardS.load();
            v.report = unpackText (s.lisReport, 24);
            v.outPending = s.outSeq.load() != s.outAck.load();
            v.outTaken = s.outTaken.load() != 0;
            v.setPending = s.setSeq.load() != s.setAck.load();
            v.preset = unpackText (s.preset, kNameW);
        }
        return n;
    }

    //  LISTEN ALL
    void startListen (bool keepLevel)
    {
        if (auto* b = m.block(); b != nullptr && isMaster())
        {
            b->listenKeep.store (keepLevel ? 1 : 0);
            b->listenGen.fetch_add (1, std::memory_order_release);
        }
    }
    void stopListen() { if (auto* b = m.block(); b != nullptr && isMaster()) b->stopGen.fetch_add (1, std::memory_order_release); }

    //  the balance: one bus, one OUT
    void sendOut (int slot, float outDb)
    {
        auto* b = m.block();
        if (b == nullptr || ! isMaster() || slot < 0 || slot >= kBuses) return;
        b->bus[slot].outValue.store (outDb);
        b->bus[slot].outSeq.fetch_add (1, std::memory_order_release);
    }

    //  the SETTINGS command: every value, the preset name, and (withLocks) the locks
    void sendSettings (int slot, const float* v, int n, const std::string& presetName, bool withLocks, uint32_t lockBits)
    {
        auto* b = m.block();
        if (b == nullptr || ! isMaster() || slot < 0 || slot >= kBuses) return;
        auto& s = b->bus[slot];
        n = n < kVals ? n : kVals;
        const uint32_t w = s.setWrite.load();
        s.setWrite.store (w | 1u);
        std::atomic_thread_fence (std::memory_order_release);
        for (int i = 0; i < n; ++i) s.sv[i].store (v[i], std::memory_order_relaxed);
        s.setCount.store ((uint32_t) n, std::memory_order_relaxed);
        packText (s.setPreset, kNameW, presetName);
        s.setHasLocks.store (withLocks ? 1u : 0u);
        s.setLocks.store (lockBits);
        s.setWrite.store ((w | 1u) + 1u, std::memory_order_release);
        s.setSeq.fetch_add (1, std::memory_order_release);
    }

    //  a bus's settings snapshot (for the MIX file); false if torn or empty
    bool readSettings (int slot, float* v, int& n, std::string& preset) const
    {
        auto* b = m.block();
        if (b == nullptr || slot < 0 || slot >= kBuses) return false;
        const auto& s = b->bus[slot];
        for (int tries = 0; tries < 8; ++tries)
        {
            const uint32_t q0 = s.seq.load (std::memory_order_acquire);
            if (q0 & 1u) continue;
            n = (int) s.count.load (std::memory_order_relaxed);
            for (int i = 0; i < n && i < kVals; ++i) v[i] = s.v[i].load (std::memory_order_relaxed);
            preset = unpackText (s.preset, kNameW);
            std::atomic_thread_fence (std::memory_order_acquire);   // the data reads cannot sink past the check
            if (s.seq.load (std::memory_order_acquire) == q0) return n > 0;
        }
        return false;
    }

private:
    Mapping m;
    uint64_t id = 0;
};
}

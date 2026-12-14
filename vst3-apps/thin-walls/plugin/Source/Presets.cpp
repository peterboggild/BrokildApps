//  THIN WALLS - the factory presets. See Presets.h.
//
//  The apartment (Engine.cpp ROOMS / DOORS):
//    LARGE  x 0..6,  y 0..5,   2.8 m high   - "the room"
//    SMALL  x 3..6,  y 5..8.5, 2.5 m high   - "the booth"
//    GIANT  x 6..18, y 0..9,   5.0 m high   - "the hall"
//    door 1 SMALL-LARGE on y = 5 at x 4.05..4.95, door 2 LARGE-GIANT and door 3 SMALL-GIANT on x = 6
//    (y 2.05..2.95 and 6.05..6.95).
//  Yaw: degrees counter-clockwise from +x, as the sources and the listener use it.
//
//  Every preset plays a stereo track faithfully: two PURE sources, the left fed MAIN L and placed on the
//  listener's left, the right fed MAIN R on the right, both facing the listener (the owner: "for stereo room
//  effects, a pure source should be set to L and R"). Sources 3 and 4 are off. The OUTPUT of each is set by
//  test/presetprobe.cpp so that pink noise comes out as loud as it went in, where the room allows it.
#include "Presets.h"
#include <cmath>
#include <algorithm>

namespace tw {

namespace {

enum { ABSORBING = 0, FURNISHED, PLASTER, TILED, STUDIO };            // the materials, as the choice lists them
enum { LARGE = 0, SMALL = 1, GIANT = 2 };
enum { IN_OFF_ = 0, IN_ML = 1, IN_MR = 2 };
constexpr float PI_F = 3.14159265358979f;
/*  +1: counter-clockwise of the facing is the listener's LEFT. Measured, not assumed: presetprobe feeds MAIN L
    alone and requires the left ear louder for every preset. */
constexpr float LEFT = 1.0f;

struct B
{
    std::vector<float>& raw;
    std::vector<FurnItem>& furn;
    std::string bad;
    float lx = 4.5f, ly = 2.5f, lyaw = 180.0f;

    int idx (const std::string& id) const
    {
        const auto& s = twSpecs();
        for (size_t k = 0; k < s.size(); ++k) if (s[k].id == id) return (int) k;
        return -1;
    }
    void set (const std::string& id, float v) { const int k = idx (id); if (k < 0) { bad += id + " "; return; } raw[(size_t) k] = v; }
    static float c01 (float v) { return std::min (1.0f, std::max (0.0f, v)); }
    static float dbRaw (float db) { return c01 ((db + 24.0f) / 30.0f); }
    static float yawRaw (float deg) { float d = std::fmod (deg, 360.0f); if (d < 0) d += 360.0f; return d / 360.0f; }

    void source (int n, float x, float y, float z, float yaw, float dir, int input, float db)
    {
        const std::string p = "s" + std::to_string (n + 1);
        set (p + "x", c01 (x / APARTMENT_W)); set (p + "y", c01 (y / APARTMENT_D));
        set (p + "z", c01 ((z - 0.2f) / 2.2f)); set (p + "yaw", yawRaw (yaw));
        set (p + "type", 0.0f);                       // PURE
        set (p + "dir", c01 (dir)); set (p + "in", (float) input); set (p + "lvl", dbRaw (db));
    }
    void listener (float x, float y, float yaw)
    {
        lx = x; ly = y; lyaw = yaw;
        set ("lisx", c01 (x / APARTMENT_W)); set ("lisy", c01 (y / APARTMENT_D)); set ("lisyaw", yawRaw (yaw));
    }
    /*  The stereo pair around a centre (cx, cy): spread metres apart across the LISTENER's facing (so the left
        source is on the left even when the pair stands behind or in another room), each facing the listener. */
    void pairAt (float cx, float cy, float spread, float z, float dir, float db)
    {
        const float a = (lyaw + 90.0f * LEFT) * PI_F / 180.0f;
        const float lxv = std::cos (a), lyv = std::sin (a);
        const float pts[2][2] = { { cx + lxv * spread / 2, cy + lyv * spread / 2 }, { cx - lxv * spread / 2, cy - lyv * spread / 2 } };
        for (int n = 0; n < 2; ++n)
        {
            const float yaw = std::atan2 (ly - pts[n][1], lx - pts[n][0]) * 180.0f / PI_F;
            source (n, pts[n][0], pts[n][1], z, yaw, dir, n == 0 ? IN_ML : IN_MR, db);
        }
        for (int n = 2; n < MAX_SOURCES; ++n) set ("s" + std::to_string (n + 1) + "in", (float) IN_OFF_);
    }
    //  in front of the listener: dist metres away, each source half degrees either side
    void pair (float dist, float half, float z, float dir, float db = 0.0f)
    {
        const float a = lyaw * PI_F / 180.0f;
        const float cx = lx + std::cos (a) * dist, cy = ly + std::sin (a) * dist;
        pairAt (cx, cy, 2.0f * dist * std::tan (half * PI_F / 180.0f), z, dir, db);
    }
    void doors (float d1, float d2, float d3) { set ("door1", c01 (d1)); set ("door2", c01 (d2)); set ("door3", c01 (d3)); }
    //  -1 for the floor or the ceiling = AS WALLS
    void room (int r, int walls, int floor = -1, int ceil = -1)
    {
        const std::string n = std::to_string (r + 1);
        set ("mat" + n, (float) walls); set ("flr" + n, (float) (floor + 1)); set ("cel" + n, (float) (ceil + 1));
    }
    //  break wall k (0 = A, 1 = B) of room r: push metres out of the room (+-0.6), where along it (0.15 .. 0.85)
    void fold (int r, int k, float push, float along)
    {
        const std::string n = std::to_string (r + 1) + (k == 0 ? "a" : "b");
        set ("fold" + n, c01 (push / 1.2f + 0.5f)); set ("foldp" + n, c01 ((along - 0.15f) / 0.7f));
    }
    void levels (float direct, float early, float reverb, float output)
    {
        set ("direct", dbRaw (direct)); set ("early", dbRaw (early)); set ("reverb", dbRaw (reverb)); set ("output", dbRaw (output));
    }
    void piece (const char* id, float x, float y, float yaw)
    {
        int t = -1; for (int k = 0; k < NUM_FURN_TYPES; ++k) if (std::string (FURN[k].id) == id) t = k;
        if (t < 0) { bad += std::string ("furniture:") + id + " "; return; }
        FurnItem it; it.type = t; it.x = x; it.y = y; it.yaw = yaw; furn.push_back (it);
    }
};

struct Def { const char* name; const char* group; const char* note; void (*make) (B&); };

const Def kPresets[] = {
    // ------------------------------------------------------------------------------------------ CLOSE AND DRY
    { "VOCAL BOOTH", "CLOSE AND DRY", "A treated booth, the voice a step away: presence without a room.",
      [] (B& b) {
          b.room (SMALL, STUDIO, FURNISHED, -1); b.doors (0, 0, 0);
          b.listener (4.5f, 7.6f, 270.0f); b.pair (0.9f, 25.0f, 1.6f, 0.4f);
          b.piece ("rug", 4.5f, 7.0f, 90.0f); b.piece ("curtain", 4.5f, 8.35f, 0.0f);
          b.levels (0, 0, 0, -9.9f); } },
    { "DRUM BOOTH", "CLOSE AND DRY", "Dead walls, a hard floor under a rug: tight drums with a little body.",
      [] (B& b) {
          b.room (SMALL, STUDIO, PLASTER, ABSORBING); b.doors (0, 0, 0);
          b.listener (4.5f, 7.9f, 270.0f); b.pair (1.6f, 35.0f, 1.3f, 0.5f);
          b.piece ("rug", 4.5f, 6.4f, 0.0f);
          b.levels (0, 0, 0, -8.6f); } },
    { "CONTROL ROOM", "CLOSE AND DRY", "Monitors in an equilateral triangle in a treated room: the mix as it was made.",
      [] (B& b) {
          b.room (LARGE, STUDIO, FURNISHED, ABSORBING); b.doors (0, 0, 0);
          b.listener (4.2f, 2.5f, 180.0f); b.pair (1.8f, 30.0f, 1.3f, 0.5f);
          b.piece ("sofa", 5.45f, 2.5f, 90.0f); b.piece ("rug", 3.4f, 2.5f, 90.0f); b.piece ("bookcase", 5.0f, 0.25f, 0.0f);
          b.levels (0, 0, 0, -3.8f); } },
    { "TIGHT ROOM", "CLOSE AND DRY", "A small absorbent room over a wooden floor: a hint of space, nothing more.",
      [] (B& b) {
          b.room (LARGE, ABSORBING, PLASTER, FURNISHED); b.doors (0, 0, 0);
          b.listener (4.0f, 2.5f, 180.0f); b.pair (2.2f, 30.0f, 1.5f, 0.3f);
          b.piece ("armchair", 5.2f, 0.9f, 135.0f); b.piece ("bookcase", 0.25f, 4.0f, 90.0f);
          b.levels (0, 0, 0, -5.1f); } },
    // ------------------------------------------------------------------------------------------ ROOMS
    { "LIVING ROOM", "ROOMS", "A furnished living room from the sofa: sofa, rug, books, curtains.",
      [] (B& b) {
          b.room (LARGE, FURNISHED); b.doors (0.3f, 0, 0);
          b.listener (4.6f, 2.5f, 180.0f); b.pair (2.5f, 25.0f, 1.2f, 0.3f);
          b.piece ("sofa", 5.5f, 2.5f, 90.0f); b.piece ("rug", 3.1f, 2.5f, 0.0f); b.piece ("armchair", 1.0f, 4.3f, 300.0f);
          b.piece ("bookcase", 0.25f, 1.0f, 90.0f); b.piece ("curtain", 2.7f, 0.1f, 0.0f);
          b.levels (0, 0, 0, -6.0f); } },
    { "STUDIO LIVE ROOM", "ROOMS", "Treated walls, a wooden floor, a grand piano and a player: a recording room.",
      [] (B& b) {
          b.room (LARGE, STUDIO, PLASTER, -1); b.doors (0, 0, 0);
          b.listener (4.3f, 2.5f, 180.0f); b.pair (2.0f, 32.0f, 1.5f, 0.4f);
          b.piece ("piano", 3.6f, 4.25f, 0.0f); b.piece ("bookcase", 2.6f, 0.2f, 0.0f); b.piece ("person", 1.0f, 1.0f, 45.0f);
          b.levels (0, 0, 0, -4.4f); } },
    { "DRUM ROOM", "ROOMS", "Hard walls and floor, the microphones high in the far corner: bright room ambience.",
      [] (B& b) {
          b.room (LARGE, PLASTER, PLASTER, ABSORBING); b.doors (0, 0, 0);
          b.listener (5.4f, 2.5f, 180.0f); b.pair (3.0f, 32.0f, 1.8f, 0.3f);
          b.piece ("rug", 1.8f, 2.5f, 90.0f);
          b.levels (0, 0, 0, -7.1f); } },
    { "BATHROOM", "ROOMS", "Tiles everywhere and a shower curtain, close up: the small, bright room everyone sings in.",
      [] (B& b) {
          b.room (SMALL, TILED); b.doors (0, 0, 0);
          b.listener (4.5f, 7.4f, 270.0f); b.pair (1.0f, 35.0f, 1.5f, 0.4f);
          b.piece ("curtain", 4.5f, 8.35f, 0.0f);
          b.levels (0, 0, 0, -12.6f); } },
    // ------------------------------------------------------------------------------------------ HALLS
    { "CLUB", "HALLS", "A stage at the end of a dark club, a crowd in between, a bar at the back.",
      [] (B& b) {
          b.room (GIANT, FURNISHED, PLASTER, ABSORBING); b.doors (0, 0, 0);
          b.listener (12.5f, 4.5f, 180.0f); b.pair (5.0f, 22.0f, 1.8f, 0.4f);
          b.piece ("person", 9.6f, 4.5f, 0); b.piece ("person", 10.8f, 1.5f, 0); b.piece ("person", 10.8f, 7.5f, 0);
          b.piece ("person", 11.0f, 4.5f, 0); b.piece ("person", 13.6f, 2.6f, 0); b.piece ("person", 13.6f, 6.4f, 0);
          b.piece ("person", 14.6f, 4.6f, 0); b.piece ("table", 16.8f, 2.0f, 90.0f); b.piece ("table", 16.8f, 7.0f, 90.0f);
          b.levels (0, 0, 0, 1.7f); } },
    { "CHAMBER HALL", "HALLS", "A small hall, panelled walls and a wooden floor, a seated audience: warm and close.",
      [] (B& b) {
          b.room (GIANT, FURNISHED, PLASTER, -1); b.doors (0, 0, 0);
          b.listener (12.0f, 4.5f, 180.0f); b.pair (4.5f, 25.0f, 1.6f, 0.3f);
          b.piece ("person", 11.0f, 1.6f, 180); b.piece ("person", 11.0f, 7.4f, 180); b.piece ("person", 13.5f, 2.2f, 180);
          b.piece ("person", 13.5f, 6.8f, 180); b.piece ("person", 14.8f, 4.5f, 180); b.piece ("rug", 8.2f, 4.5f, 90.0f);
          b.levels (0, 0, 0, -1.5f); } },
    { "CONCERT HALL", "HALLS", "Plaster all round, a piano on the stage, an audience, a seat in the middle of the hall.",
      [] (B& b) {
          b.room (GIANT, PLASTER, FURNISHED, PLASTER); b.doors (0, 0, 0);
          b.listener (12.5f, 4.5f, 180.0f); b.pair (4.5f, 30.0f, 1.8f, 0.4f);
          b.piece ("piano", 7.2f, 8.1f, 0.0f);
          b.piece ("person", 10.5f, 1.5f, 180); b.piece ("person", 10.5f, 7.5f, 180); b.piece ("person", 12.5f, 1.4f, 180);
          b.piece ("person", 12.5f, 7.6f, 180); b.piece ("person", 14.0f, 2.6f, 180); b.piece ("person", 14.0f, 6.4f, 180);
          b.levels (5.0f, 0, 1.5f, -3.9f); } },
    { "WIDE STAGE", "HALLS", "A big treated stage, the pair spread very wide: size and width without a long tail.",
      [] (B& b) {
          b.room (GIANT, STUDIO, PLASTER, -1); b.doors (0, 0, 0);
          b.listener (11.0f, 4.5f, 180.0f); b.pair (4.0f, 45.0f, 1.6f, 0.3f);
          b.piece ("bookcase", 17.8f, 3.0f, 90.0f); b.piece ("bookcase", 17.8f, 6.0f, 90.0f);
          b.levels (3.0f, 0, 0, -0.1f); } },
    // ------------------------------------------------------------------------------------------ BEYOND THE WALL
    { "FROM THE NEXT ROOM", "BEYOND THE WALL", "The band in the hall, heard from the living room through the open door.",
      [] (B& b) {
          b.room (LARGE, FURNISHED); b.room (GIANT, PLASTER); b.doors (0, 1, 0);
          b.listener (3.0f, 2.5f, 0.0f); b.pairAt (8.8f, 2.5f, 2.4f, 1.6f, 0.3f, 3.0f);
          b.piece ("sofa", 1.2f, 2.5f, 90.0f); b.piece ("rug", 2.6f, 2.5f, 90.0f);
          b.levels (0, 0, 0, 3.0f); } },
    { "BEHIND YOU", "BEYOND THE WALL", "The pair behind the listener in a furnished room: everything over the shoulder.",
      [] (B& b) {
          b.room (LARGE, FURNISHED); b.doors (0, 0, 0);
          b.listener (2.5f, 2.5f, 180.0f); b.pairAt (4.6f, 2.5f, 3.0f, 1.5f, 0.4f, 0.0f);
          b.piece ("rug", 2.5f, 2.5f, 0.0f); b.piece ("bookcase", 0.25f, 2.5f, 90.0f);
          b.levels (0, 0, 0, -6.3f); } },
    { "PARTY NEXT DOOR", "BEYOND THE WALL", "A party in the small room behind a closed door, heard from the sofa.",
      [] (B& b) {
          b.room (LARGE, FURNISHED); b.room (SMALL, PLASTER, PLASTER, -1); b.doors (0, 0, 0);
          b.listener (2.6f, 2.6f, 60.0f); b.pairAt (4.5f, 7.0f, 1.8f, 1.5f, 0.2f, 6.0f);
          b.piece ("sofa", 2.2f, 1.3f, 0.0f); b.piece ("rug", 2.6f, 2.8f, 0.0f);
          b.piece ("person", 3.8f, 6.0f, 0); b.piece ("person", 5.3f, 7.9f, 0); b.piece ("person", 3.6f, 8.0f, 0);
          b.levels (0, 0, 0, 6.0f); } },
    { "THIN WALLS", "BEYOND THE WALL", "The neighbours' gig in the hall, through the party wall of the small room.",
      [] (B& b) {
          b.room (SMALL, FURNISHED); b.room (GIANT, PLASTER); b.doors (0, 0, 0);
          b.listener (5.2f, 6.6f, 0.0f); b.pairAt (10.5f, 6.5f, 3.0f, 1.6f, 0.3f, 6.0f);
          b.piece ("bed", 3.85f, 7.4f, 90.0f); b.piece ("wardrobe", 3.4f, 5.6f, 90.0f);
          b.levels (0, 0, 0, 6.0f); } },
    // ------------------------------------------------------------------------------------------ DRAMATIC
    { "WAREHOUSE", "DRAMATIC", "An empty concrete warehouse, the listener far down the floor.",
      [] (B& b) {
          b.room (GIANT, PLASTER, TILED, PLASTER); b.doors (0, 0, 0);
          b.listener (16.5f, 7.5f, 200.0f); b.pair (9.0f, 12.0f, 1.8f, 0.4f);
          b.piece ("wardrobe", 11.0f, 8.5f, 0.0f); b.piece ("wardrobe", 14.5f, 0.5f, 0.0f); b.piece ("table", 12.5f, 4.5f, 30.0f);
          b.levels (0, 0, 2.0f, -6.7f); } },
    { "DOWN THE CORRIDOR", "DRAMATIC", "The band in the small room, heard from across the hall through one door.",
      [] (B& b) {
          b.room (SMALL, PLASTER); b.room (GIANT, PLASTER, TILED, PLASTER); b.doors (0, 0, 1);
          b.listener (13.0f, 6.5f, 180.0f); b.pairAt (4.4f, 6.8f, 1.6f, 1.5f, 0.3f, 6.0f);
          b.levels (0, 0, 2.0f, -6.8f); } },
    { "CATHEDRAL", "DRAMATIC", "Stone and tiles five metres high, the walls broken, pews, the seat at the back: a very long tail.",
      [] (B& b) {
          b.room (GIANT, TILED, TILED, PLASTER); b.doors (0, 0, 0);
          b.fold (GIANT, 0, 0.6f, 0.3f); b.fold (GIANT, 1, 0.6f, 0.7f);
          b.listener (16.0f, 4.5f, 180.0f); b.pair (7.5f, 18.0f, 2.2f, 0.4f);
          b.piece ("table", 12.0f, 2.6f, 90.0f); b.piece ("table", 12.0f, 6.4f, 90.0f);
          b.piece ("table", 14.0f, 2.6f, 90.0f); b.piece ("table", 14.0f, 6.4f, 90.0f);
          b.levels (0, 0, 3.0f, -8.8f); } },
    { "THE TILED HOUSE", "DRAMATIC", "Every room tiled, every door open, the band at the far end of the apartment.",
      [] (B& b) {
          b.room (LARGE, TILED); b.room (SMALL, TILED); b.room (GIANT, TILED); b.doors (1, 1, 1);
          b.listener (16.5f, 1.5f, 160.0f); b.pairAt (4.5f, 7.2f, 1.8f, 1.5f, 0.3f, 6.0f);
          b.levels (0, 2.0f, 4.0f, -10.4f); } },
};
constexpr int kN = (int) (sizeof (kPresets) / sizeof (kPresets[0]));

} // namespace

int numFactory() { return kN; }
const char* factoryName (int i)  { return (i >= 0 && i < kN) ? kPresets[i].name : ""; }
const char* factoryGroup (int i) { return (i >= 0 && i < kN) ? kPresets[i].group : ""; }
const char* factoryNote (int i)  { return (i >= 0 && i < kN) ? kPresets[i].note : ""; }

std::string factoryPreset (int i, std::vector<float>& raw, std::vector<FurnItem>& furn)
{
    const auto& specs = twSpecs();
    raw.assign (specs.size(), 0.0f);
    for (size_t k = 0; k < specs.size(); ++k)
    {
        const PSpec& s = specs[k];
        raw[k] = s.stepped ? (float) std::lround (s.def * (float) (s.steps - 1)) : s.def;
    }
    furn.clear();
    if (i < 0 || i >= kN) return "no such preset";
    B b { raw, furn, {} };
    kPresets[i].make (b);
    return b.bad;
}

} // namespace tw

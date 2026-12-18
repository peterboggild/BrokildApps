# DrumEQ - ideas and faults, collected (build only on Peter's go)

## 1. MASTER: tune the whole kit from one panel (Peter, 2026-11-20) - BUILT 261120.2 (see DRUMEQ-DESIGN.md)

Peter: "as long as LINK is pressed [any instance] can be nominated as MASTER. As long as its master, its panel get
another color, i.e. blue, and then changing to a different source does not change the source for that track, but
allow adjustments for that track ... I don't have 11 identical panels floating around, but can tune them all from
one VST3 panel."

Verdict: doable, and it fits the existing kit block (`Local\BrokildDrumEQKit`), which already holds one slot per
drum. The master edits those slots; each track playing that drum takes its slot. About a day of work.

**Behaviour**
- MASTER button beside LINK, only enabled while LINK is on. One master per session: nominating a second demotes the
  first. Turning LINK off, removing the track, or the master going stale (heartbeat > 2.5 s) clears the role.
- Master panel turns blue (frame, accents, the SOURCE row). The master's own drum is marked HOME on the SOURCE row;
  the drum being edited is lit blue. Clicking a drum edits it; clicking HOME returns to this track's own controls.
  The master's own audio always stays its own drum.
- Editing a remote drum: knobs, EQ nodes, presets and LOAD/SAVE preset act on that drum's slot. Every LINKED track on
  that drum (two OH tracks, say) follows within ~30 ms, through the normal 20 ms knob smoothing. Unlinked tracks ignore
  it, as they ignore kit loads.
- A drum with no track can still be edited: it is stored in the kit and picked up when a track joins. Its lamp says so.
- Followers write what they receive into their OWN parameters, so each track's project state holds its own settings.
  Reopening the set, freezing, bouncing or removing the master changes nothing - the master is an editor, never a
  dependency.
- A follower's own panel, if opened, shows the master's changes live, and edits made there go back to the master's
  view (last writer wins).

**What the master panel needs from the follower** (published to the block at ~20 Hz)
- the follower's input and output spectra (decimated, ~256 bins each) and its meters, so the EQ display and the gate
  /compressor meters show the drum actually being tuned, not the master's kick;
- FIND DRUM on a remote drum = a command flag in the slot: the follower captures and finds, the master sees the
  result. (Could ship first with FIND only on HOME.)

**Implementation notes**
- Block: `masterId`, per-slot `editSeq` + `editor` id (a follower applies when `editSeq` moves and `editor != self`),
  per-slot spectrum/meter area, per-slot FIND request/answer. Version the block (a new layout must not be misread by
  an older instance still loaded) - bump the mapping name.
- Timer to 30 Hz (10 Hz would step audibly while a knob is dragged).
- Editor: knobs bound to the APVTS for HOME, to a local mirror of the slot for a remote drum (attachments swapped on
  target change).
- After applying a remote edit, record it as already published (the kit-load rule), or the follower re-publishes and
  fights the master.
- Caveats to tell the user: host automation on a follower's parameter overrides the master on that track; the
  follower's parameter changes reach the host as plug-in changes (Ableton may add undo steps on that track, and
  will record automation if that track is armed for automation).

**Gates to add**: dehost - three instances, one master: master edits SNARE TOP's band 2 -> snare track's APVTS holds
it within one tick, kick track untouched, unlinked snare untouched; master removed -> followers keep values; a second
master demotes the first; save/reload of a follower without the master. deshot - blue panel, HOME mark, remote
target, nothing overlapping.

## 2. FIND DRUM also sets the levels (Peter's question, 2026-11-20) - BUILT 261120.2 (see DRUMEQ-DESIGN.md)

Today FIND DRUM only moves the body band's frequency (`finishFind()`); it changes no level. The capture already holds
what a level setting needs: the strokes and the bleed between them.

REVISED after Peter's point (most tracks are recorded quiet, and not in proportion to each other): **set the INPUT,
not the thresholds.** Thresholds chased down to a quiet track end at the bottom of their knobs and every preset's
numbers stop meaning anything; normalising the input makes every track arrive at the same level, so gate, EQ drive and
compressor work as the preset was written and stay tuneable by small moves.

From the same few hits:
- **IN trim** so the median stroke peaks at a fixed target (about -12 dBFS). Widen IN to -24..+36 dB (a mic peaking at
  -45 dBFS needs +33). Old projects keep their stored value, so widening the range must keep the dB value, not the
  normalised 0-1.
- Thresholds then stay as the preset has them; only a nudge if the measured hits sit far off the preset's assumption.
- **Gate THRESHOLD** between the bleed floor and the quietest stroke, measured after the new trim in the gate's own key
  band, only if the gate is on (bleed relative to hits differs per recording, so this one really is per track).
- **OUT**: leave the kit normalised by default (the recorded proportions were accidental; balance belongs on the
  faders). Option "keep track level": OUT takes back what IN added, so the fader balance the user already has stays.
- Applies to the kit too: with MASTER, FIND on each drum normalises each track, so the kit arrives in proportion.

Use the median stroke, not the loudest, so one rimshot does not set it. Report it on the status line ("BODY 82 Hz,
IN +18.5 dB, gate above bleed"). Gate: dehost plays the same strokes at -40 and at -6 dBFS and must land the same
post-trim level and the same compressor reduction on the hits.

## 3. LISTEN ALL: set up the whole kit in one go (Peter, 2026-11-20) - LISTEN ALL + UNDO ALL BUILT 261121.3 (see DRUMEQ-DESIGN.md); steps 2-4 (ring, balance, polarity) awaiting go

Peter: "can it run listen on all tracks at the same time, or one by one? I.e. set levels and EQ for the whole kit in
one go? Autosetup gain and EQ?"

Today: one track at a time (on the track, or from the MASTER panel one target drum at a time).

**Proposal: LISTEN ALL on the MASTER panel; every linked track listens AT THE SAME TIME.** Simultaneous is better than
one by one: every track hears the same passage of the song, it takes 6 s instead of a minute, and it is no harder - each
track has its own audio and its own capture already. The kit block already carries a find request per drum; the master
sets them all at once and shows a row of results (drum, note found, IN change, gate).
- Drums with no track are skipped and listed as such.
- KEEP TRACK LEVEL applies to all of them (one switch on the master).
- One UNDO for the whole run: each track keeps its values from before, and the master can send "restore".

**What "auto EQ" would honestly mean** (in rising order of ambition):
1. Already there: the body band goes on the drum's note (kick, snare, toms) and the levels/gate are set.
2. Ring and box: find a narrow resonance that sustains after the hit (tom ring, snare ring, kick boxiness 250-500 Hz)
   and put a narrow cut on it in the band meant for it. Measurable from the same capture (a peak that decays slower
   than its neighbours).
3. Kit balance: after every track arrives at -12 dBFS, set each OUT to a common starting balance (kick and snare
   forward, toms a little under, OH/room lower). A starting point, not a mix.
4. Polarity: Kick In vs Kick Out, Snare Top vs Snare Bottom, close mics vs OH - only possible with all tracks listening
   at once, because it compares the tracks against each other. Needs a short piece of each track's audio in the shared
   block (about 1 MB per drum). Flips POLARITY where the pair cancels. (Time alignment needs a delay, which DrumEQ does
   not have.)

Recommendation: 1 + LISTEN ALL first, then 4 (polarity, cheap and clearly right or wrong), then 2; 3 only as an option.

**Rule (Peter, 2026-11-21): the SOURCE is always the user's choice.** "I would like to manually set source type; I don't
want the VST3 to decide this." Nothing in DrumEQ changes a track's SOURCE today (checked: only that track's own source
row does). LISTEN ALL, FIND and any auto EQ work INSIDE the drum the user chose - they never guess what is on the track.

## 4. Meter readouts print many decimals and get cut off (found 2026-11-21 building the Bus Strip panel) - awaiting go

`juce::String (x, 0)` does NOT mean "no decimals" - in JUCE, 0 means "as many decimals as needed", so the IN and OUT
readouts under the meters can print `-24.2562` and get cut off by their box. Same call on the GATE readout and on the
gate threshold in FIND's status line ("Gate -37.4182 dB"). Places: `plugin/src/PluginEditor.cpp` lines 561, 562, 564
(meters) and 688 (FIND report). Fix: `juce::String (juce::roundToInt (x))` for whole dB, as the Bus Strip panel does.
deshot should then check each readout's text fits its box. A one-line fix per place; needs a rebuild + re-install.

## 5. Harder compression for modern "snap", transient control (Peter, 2026-11-21) - A + TRANSIENT BUILT 261121.2 (see DRUMEQ-DESIGN.md); CLIP and C awaiting go

Peter: "some preset options with more hard compression overall, i.e. the snap that modern snares make in metal, pop and
other genres ... Transient control might be helpful as well. What can be done within the framework, and which will
require additional features of substantial character?"

What the compressor already is (checked in `de_engine.cpp`): peak detector, ballistics on the GAIN, ratio to 20:1,
attack 0.05-100 ms, makeup to +24 dB, parallel MIX, key HPF, gate BEFORE the compressor. Every setting below fits it.

**The point to get right:** lowering the threshold and adding makeup does NOT make snap by itself. With a fast attack
it flattens the hit and pulls up the ring, the body and the bleed (a "fat"/"crushed" sound). Snap comes from the
ATTACK WINDOW: the first 5-25 ms of the hit pass untouched, then the gain comes down hard on the body, a fast release
lets it recover before the next hit, and the makeup lifts the whole - so the crack stands out from what follows it.

**A - presets only (no new code; appended at the END of each drum's list so no saved index moves):**
- Snare top SNAP: `cthr=-30 crat=8 catk=12 crel=50 cknee=3 cmake=10 csc=150 b1f=200 b1g=3 b2f=500 b2g=-4 b3f=5000 b3g=4`
  (about 10-12 dB of reduction on the hits; KEY HPF keeps kick bleed out of the detector).
- Snare top SMASH (parallel): `cthr=-40 crat=20 catk=0.5 crel=60 cknee=0 cmake=18 cmix=0.35` - the dry hit keeps the
  crack, the smashed copy lifts body and room under it.
- Kick in PUNCH: `cthr=-28 crat=8 catk=15 crel=60 cmake=8 csc=30`.
- Toms SNAP: `cthr=-28 crat=6 catk=15 crel=90 cmake=7` with the gate on (makeup lifts bleed otherwise).
- To verify by measurement before shipping: crest factor and reduction on the hits per preset on the reference kits,
  and the presets' OUT set so the hit lands where STANDARD lands (no "better because louder").

**B - modest new blocks, within the framework (appended params, zero latency, bench checks):**
- TRANSIENT: ATTACK and SUSTAIN (each +-), the classic difference of a fast and a slow envelope, so it acts on the
  shape of the hit whatever its level - no threshold to chase. The direct "make it pop" knob; also SUSTAIN minus is
  the quickest way to kill ring.
- CLIP: a soft clipper last in the chain, oversampled (the Battlestar/limiter code exists). Much of a modern metal
  snare's loudness is clipping, not compression; it shaves the top 2-4 dB of the crack so the drum can sit louder.

**C - substantial (new character, not a preset):**
- Sample reinforcement: trigger a Kickstart / Snare Tactics hit on each detected drum hit and blend it in. The engines
  exist (Beetmachine hosts them), but hit detection, timing alignment and the blend are real work.
- Kit-level parallel SMASH: one compressed copy of the whole kit under the dry kit - belongs on Mixalot: Bus (DRUMS),
  not in one drum's track.
- Dynamic EQ / ring control: cut the ring only in the decay, leave the hit untouched - per-band envelopes.

## 6. The BUS sets up its tracks, not a sibling track (Peter's question, 2026-12-01) - awaiting go

Today any linked DrumEQ (and Mixalot: Guitar with SHARE) can be the MASTER: it edits its siblings, and LISTEN ALL
runs from it. Peter asked whether it would be more consistent if the bus did that. Answer given: yes - it matches
the hierarchy the suite is built on (tracks into a group into the master; each layer sets up the layer below, the
way Mixalot: Master already sets up the buses).

What it would mean:
- Mixalot: Bus (DRUMS) joins the kit block as its master: a KIT page on the bus lists the drum tracks with their
  SOURCE (still the user's choice), runs LISTEN ALL over them, then listens to itself (it hears their result, so the
  tracks go first), and carries the kit edits (MASTER mode moves from the track to the bus). GUITAR the same for the rig.
- Mixalot: Master's LISTEN ALL then walks the whole tree: tracks, buses, master balance, one undo.
- Open: keep the track-side MASTER as a fallback when a session has no bus plug-in on the drum group (recommended,
  so nothing breaks in existing projects), or drop it.
- Mix Audition is built this way from the start (all instances run in one engine there), so it can serve as the
  test of the idea before the VST3s change.

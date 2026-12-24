# Mixalot Suite — design note

Status: DESIGN ONLY (2026-11-21). Nothing is built. Build in stages, each on Peter's go.
Read `DRUMEQ-DESIGN.md` first: the suite grows out of DrumEQ and reuses its engine, its kit block and its MASTER mode.

## 1. The brief (Peter, 2026-11-21)

- A **drum bus strip** that collects the drum tracks and finishes them with EQ, compressor and transient control,
  that can **listen** and set gain, EQ and compression, has presets, and saves its settings **as part of a bigger
  mix preset**.
- The same kind of **listening bus strip** for the other buses "we almost always use": guitar, bass, synth and
  vocal, each with a handful of presets suited to that bus. Vocal has a **de-esser**. Synth is **simpler**.
- A **master channel** plug-in that controls them all: pressing LISTEN on it activates all five buses and sets gain
  and bus settings for all of them, giving **a starting-point mix in a fresh project**. Using the same setup across
  Ableton projects makes it faster and easier to get a **consistent sound**.
- "The sound has to be studio grade."
- Later in the same conversation: **guitar track EQs** with the same structure as DrumEQ (CLEAN, GAIN/CRUNCH,
  FUZZ ...). Name for the whole: **Mixalot Suite** (DrumEQ + the rest).
- Standing rule carried over from DrumEQ: **the SOURCE / BUS type is always the user's choice.** Nothing in the
  suite guesses what is on a track.

## 2. The suite at a glance

Three layers, matching how a mix is built in Ableton (tracks into group tracks into the master):

| Layer | Plug-in | Where it goes | What it does |
|---|---|---|---|
| TRACK | **DrumEQ** (exists) | each drum track | per-mic EQ, gate, compressor; shared KIT; MASTER; FIND |
| TRACK | **GuitarEQ** (new) | each guitar track | per-tone EQ, gate, compressor; shared RIG; MASTER; SET LEVEL |
| BUS | **Bus Strip** (new) | each group track | BUS switch: DRUMS / BASS / GUITAR / SYNTH / VOCAL |
| MIX | **Mix Master** (new, name open) | the master track | LISTEN ALL, balance, glue, limiter, loudness, MIX file |

All of them share one engine library and talk through shared memory, the way the DrumEQ tracks already do.

## 3. Decisions taken, and why

1. **One Bus Strip with a BUS switch, not five plug-ins.** Same reasoning as DrumEQ's SOURCE switch: one install,
   one engine, one bench; the switch relabels and re-ranges the bands, swaps the presets and picks the chain.
2. **GuitarEQ shares DrumEQ's engine but is its own product** (recommended; see open question Q1). The engine files
   (filters, gate, compressor, FIND/levels, kit block, MASTER) are compiled into both, the way Beetmachine compiles
   the drums' own sources. Two products keep each SOURCE row and preset list short and readable in Ableton's
   browser; a drummer's kit and a guitarist's rig are different things to save.
3. **Listening is a one-off action, never continuous.** Settings that keep adjusting themselves fight the faders and
   the user. Every listen is undoable as one step.
4. **Every automatic step can be kept, undone or switched off.** The goal is a starting mix, not a finished one;
   the risk to manage is that every song comes out alike.
5. **Zero latency on every TRACK and BUS plug-in.** Only the master's limiter uses look-ahead (a few ms, reported
   to the host and compensated by Ableton).
6. **Nothing touches the host's own faders or routing.** The suite works through its own IN / OUT trims, so the
   mixer stays the user's.

## 4. Bus Strip

### 4.1 Chain per bus type

| BUS | Chain (in order) |
|---|---|
| DRUMS | IN → HPF/LPF → EQ (4 bands) → glue compressor → transient shaper → saturation → OUT |
| BASS | IN → HPF/LPF → EQ → compressor → saturation (harmonics, for small speakers) → OUT |
| GUITAR | IN → HPF/LPF → EQ → compressor → OUT |
| SYNTH | IN → HPF/LPF → EQ → light compressor → OUT (the simplest strip) |
| VOCAL | IN → HPF → EQ → compressor → de-esser → OUT |

One engine holds every block; a bus type switches blocks in or out and sets their ranges and band names (as
DrumEQ's sources do). A switched-out block costs nothing.

### 4.2 The blocks (studio grade)

- **EQ:** DrumEQ's matched-pole design as is (≤ 0.83 dB from the analogue curve on typical bands at 44.1 kHz,
  0.25 dB at 96 kHz; cuts as inverted boosts). Neutral is bit-exact.
- **Compressor:** feed-forward, soft knee, sidechain high-pass (bass must not pump the bus), program-dependent
  auto release, parallel MIX, make-up. A glue character for DRUMS (slow attack, fast-ish release, ratio 2–4).
- **Transient shaper (DRUMS):** two envelope followers (fast and slow), ATTACK and SUSTAIN bipolar; the gain
  smoothed so it cannot ripple at the bass's own frequency (Hats Off's shaper reads its own envelopes; here there
  is only audio, so the smoothing has to be measured — see §8).
- **Saturation (DRUMS, BASS):** odd/even balance, with anti-derivative anti-aliasing (ADAA) and 2× oversampling
  only on this block. Level-matched across DRIVE so it changes tone, not loudness (Battlestar lesson: trim measured
  at prepare, never a signal-chasing auto-gain).
- **De-esser (VOCAL) - BUILT 2026-11-21 (Fable), zero latency; Q4 is answered: no look-ahead was needed.**
  A first-order dynamic high shelf in parallel form, `y = g x + (1 - g) LP1(x)`, which is exactly
  `(1 + g jw)/(1 + jw)`: minimum phase, monotone, never above unity, and its only moving part is the gain (no
  coefficient modulation, so no zipper); `g = 1` is the input itself. LP1 is a trapezoidal one-pole at 0.45 x
  FREQUENCY (70 % of the cut in dB is reached at FREQUENCY, all of it above). Detection is RELATIVE: the peak level
  above FREQUENCY (24 dB/oct, so a bright vowel's third formant does not read as an "s") against the whole voice,
  2 dB of cut per dB over THRESHOLD up to RANGE; gain 0.3 ms down, 10 ms back. **The lesson the bench taught:** with
  equal attack times on both envelopes, the first samples of ANY sound starting from silence read as an "s" (an
  onset is broadband for an instant) - 0.4 dB off every vowel onset. The whole-voice envelope must lead (0.1 ms
  against 1 ms for the band). Measured: an ess-free male and female voice untouched to the sample; esses cut the
  same at -12 / 0 / +12 dB in (5.12 dB of energy above FREQUENCY for RANGE 6); a steady 7 kHz tone cut 6.000 dB with
  no ripple; the vowel after an "s" +-0.00 dB; switched mid-"s" 0.4-0.8x the steady broadband energy. LISTEN finds
  the esses (10 ms frames with at least half their energy above 4 kHz; the log-centre of their third-octave
  energy: 6.2 kHz on the male judge, 7.1 kHz on the female) and bisects THRESHOLD against the engine until the
  median "s" is cut by the preset's target (4.00 dB for 4). A take with no esses leaves it alone.
  Original plan, for the record: split-band dynamic EQ (dips only the sibilant band, 4–10 kHz, auto-finding the band on
  listen), not a wide-band compressor keyed by highs. Optional 1–2 ms look-ahead is the one exception to "zero
  latency" on the buses; Peter decides (Q4).

### 4.3 Controls and presets

- IN, OUT, the EQ (4 bands, band names per bus), HPF/LPF, the compressor, plus the bus's own blocks.
- **LISTEN** (like DrumEQ's SET LEVEL): sets IN so the bus arrives at a reference loudness, then EQ moves only
  inside the bus type's safe ranges (e.g. low-mid mud on GUITAR, boxiness on DRUMS) and the compressor threshold
  relative to the measured level, so the preset's ratio and character keep their meaning. **KEEP BUS LEVEL**
  (OUT gives back what IN took) exists here too.
- Five presets per bus to start, written from common practice: STANDARD, ROCK, METAL, POP/CLEAN, VINTAGE (names
  per bus may differ). Level-matched by measurement.
- **EQ AMOUNT (Peter, 2026-11-21, collected, not built - awaiting go).** One knob scaling every bell and shelf
  gain together, 0 % = flat, 100 % = as set, up to ~150 %; frequencies, Q and the high/low-pass untouched. An
  established professional control (FabFilter Pro-Q "Gain Scale": a 6 dB cut becomes 3 dB at 50 %; AMEK EQ 250 Gain
  Scale; iZotope Neutron's Amount; soothe2 Depth - see MIXALOT-EQ-RESEARCH.md section 6). The research's strongest
  argument for it: engineers' average EQ per instrument is not significantly different from zero (De Man et al.) -
  factory EQ is a starting point to be scaled, and once LISTEN suggests EQ, AMOUNT is how a suggestion is taken
  halfway. Cheap: the bands are redesigned with scaled gains (no extra filters). Append the parameter at the end of
  the table (default 100 %, so every saved project is unchanged).

## 5. Mix Master (master track)

- **LISTEN ALL:** all present buses listen to the same passage at the same time (each has its own audio, so it is
  simultaneous and costs the same as one). Order inside one press: (1) optionally the TRACK plug-ins
  (DrumEQ/GuitarEQ SET LEVEL), (2) the buses, (3) the balance between them. Each step finishes before the next
  starts, because a bus hears what its tracks now send.
- **Balance:** a MIX PRESET states the buses' loudness relative to each other in LUFS (ITU-R BS.1770, K-weighted),
  e.g. ROCK: drums 0, bass −2, guitar −1, vocal +1, synth −4. The master sets each bus's OUT to land there.
  Absent buses are skipped and listed.
- **MASTER mode, as in DrumEQ:** the master's panel can edit any bus (bus row instead of drum row); the bus takes
  the edit into its own parameters, so removing the master changes nothing.
- **The master's own chain:** EQ (tilt + 4 bands), glue compressor, a true-peak limiter (oversampled detection,
  catches peaks between samples), loudness meter (momentary, short-term, integrated, true peak).
- **MIX file** (`.mixalot`): every bus's settings, the master's, the balance preset, and optionally the DrumEQ kit
  and the GuitarEQ rig. LOAD MIX sends each part where it belongs (the LOAD KIT mechanism one level up). This is
  what gives the same sound across projects.
- **LOCKS (Peter, 2026-11-21, collected, not built).** Any part of any plug-in can be locked so a global LISTEN /
  auto-setup leaves it alone. Workflow: place the plug-ins → in the master, LOAD a Project Mix Setup or start
  cold → LISTEN ALL sets everything that is not locked.
  - **Per section, not per knob:** a padlock on each block LISTEN can touch (INPUT, EQ, COMPRESSOR, TRANSIENT,
    SATURATION, OUT) and one in the header for the whole plug-in. On DrumEQ: INPUT, GATE, EQ, COMP. On the master:
    one per bus in the balance, plus its own chain.
  - **A locked compressor does not lock INPUT.** A threshold is only meaningful at a known input level; INPUT still
    brings the bus to its reference loudness, so a locked compressor keeps working as it did when it was set. Locking
    INPUT as well is allowed, and the panel says the compressor may then work differently.
  - **Locked parts are still heard.** LISTEN ALL runs tracks → buses → balance; a locked track still feeds its bus,
    and the bus tunes to what that track really sends.
  - **Locks travel in the MIX file**, so a loaded setup keeps what was locked then; LISTEN then tunes only the rest
    to the new song.
  - **After LISTEN ALL a report** lists what moved, by how much, and what was skipped as locked; ONE undo takes the
    whole setup back.
  - Locks are plug-in state (saved with the project), not host parameters. A parameter the DAW automates is not
    the plug-in's to keep anyway; the host wins, and the report says so if it can tell.
  - Matters most once auto-EQ exists (DrumEQ BUGLIST 3): today the Bus Strip's LISTEN changes only INPUT, the
    compressor's threshold and makeup, and OUT with KEEP BUS LEVEL. Design the lock bits into the parameter tables and
    the shared block from stage 1 so nothing has to be migrated later.
- **Later, not in the first build: CLASH.** The master sees every bus's spectrum at once, so it can find where two
  buses fight (bass vs kick, guitars vs vocal presence) and **suggest** a cut. Suggestions only, shown on the panel,
  applied by a click.

### 5.1 Stage 3, as built so far (2026-11-21, Opus)

- **The link** `vst3-apps/bus-strip/plugin/src/MixLink.h` (`Local\BrokildMixalot1`, header only, compiled into both
  plug-ins): a slot per Bus Strip (type, the host's track name, locks, live loudness, OUT, a settings snapshot for
  the MIX file, its side of LISTEN ALL) and the master's word (listenGen / stopGen, an OUT command per bus, each
  answered). **Tests set `mixlink::blockName()` to a private name first** - the block is session-wide, and a test
  master on the default name would command the Bus Strips in an open DAW.
- **LOCKS built** in Bus Strip (bits in MixLink.h, plug-in state): `bs::listen (..., locks)` leaves a locked part
  exactly as it was; a locked INPUT still gets its compressor set at the level the bus really has; COMP locked does
  not lock INPUT. A preset loaded after LISTEN is not re-tuned when COMP is locked.
- **Mix Master** `vst3-apps/mix-master/plugin` (code `MxMs`, provisional name - Q2): passes the master bus through
  (the Bus Strip engine in its neutral state: bit for bit but for OUT) with loudness meters; LISTEN ALL as a state
  machine (listening for PASSAGE 6-10 s, stop early after 3 s -> analysing until every taking-part bus answered or
  left, 120 s at most -> balancing, OUTs sent and acknowledged -> a report line per bus).
- **The balance** `engine/mm_balance.{h,cpp}` - PROVISIONAL, for Fable to review: each bus's own output loudness
  over the same passage (`lufsAfter`, BS.1770 integrated, after its LISTEN), `target = anchor + offset[type]`, the
  anchor the mean (least total OUT movement) or the locked buses' mean. Five genre presets (ROCK, POP, METAL,
  ELECTRONIC, SINGER) from the design note's example and De Man et al. - Peter's taste to tune (Q3).
- Gates: bshost 79 (three REAL Bus Strips + the master's end of the link + the balance: material 37 dB apart all
  near -18 LUFS, then drums/bass within 0.17 LU of ROCK around a locked vocal that refused a +5 dB command), mmhost
  20 (the state machine against simulated buses: silent bus, locked OUT, a bus removed mid-listen, one master per
  session). Bus Strip bench 316 (locks proven).
- **Part 2 (same day): the MIX file, MASTER mode, UNDO.** The link became v2 (`Local\BrokildMixalot2`, new name by
  the versioning rule) with a SETTINGS command (every value in table order, the preset name, the locks); the bus
  applies it, REPUBLISHES its snapshot, and only then answers - otherwise the master could see the answer beside the
  old snapshot and take it for a change made on the bus.
  - **UNDO LISTEN ALL:** every bus's settings kept at LISTEN ALL; UNDO sends them back to the same bus only (slot,
    name and type must match - never to an instance that reused the slot). One step for the whole setup.
  - **MIX file** `.mixalot` in `Documents\Brokild patches\Mix Master`: every bus's settings by parameter NAME, its
    locks, preset and track name, and the master's settings. LOAD matches by track name, then by bus type; the
    report names what found no bus and which buses were left as they are.
  - **MASTER mode:** the master holds a stand-in Bus Strip (`BusStripProcessor (ProxyTag)`: no link, no timer, no
    LISTEN) and shows the real Bus Strip panel; the Mix Master target compiles the Bus Strip sources (its factory
    renamed; its build id read from its own CMakeLists). Synced both ways, compared within a parameter's rounding;
    a change on the bus does not come back while the master's own edit is pending.
  - mmhost 40: real Bus Strips - UNDO exact, MIX save/load exact (values, locks, preset), matched by type in a session
    with other names, MASTER mode both ways and settling.
- **Part 3 (same day, Fable): THE TRUE-PEAK LIMITER + the balance review.**
  - `mix-master/plugin/engine/mm_limiter.h`, header only, its bench `test/limbench.cpp` (`mmlimtest`, 16 checks;
    `--break` detunes look-ahead to 1 sample and hold to 1 ms and MUST fail - it does, on the burst and the three
    bass checks). Four guarantees, each by construction: (1) TRUE PEAK - a 4x Kaiser-sinc reconstruction (65 taps,
    phase 0 = the sample itself 8 late), the largest of four phases on either channel; (2) THE GAIN IS THERE FIRST -
    need (dB) through a sliding max over W = L + H + 1, a release, and a moving average of length L over the linear
    gain, the audio delayed D = 8 + L: every value the average sees when a peak leaves the delay comes from a
    window containing that peak, so the gain there is never above what the peak needs, and it arrives as an L-long
    ramp; (3) BASS CANNOT MODULATE IT - H = 22 ms > half a period of 25 Hz, so on a sustained low note the max never
    lets go between peaks (the Bus Strip compressor's held detector again); (4) CONSTANT LATENCY, D = 152 samples at
    48 kHz (3.17 ms), reported on, off or untouched - so a host never re-compensates and EXPORT CLEAN can switch it
    out without moving anything. Measured: inter-sample peaks 1-12 dB over ceilings of -0.3/-1/-3 dBTP land at
    +0.000 dB of the ceiling (sample-peak detection on the same: +3.01 over); 30/40/60 Hz 10 dB over the ceiling,
    2nd/3rd harmonic below -170 dB, output exactly -1.00 dBTP; off or untouched = the input delayed D, bit for bit;
    block size 1 and 1024 identical; 0.44 % of a core. The 4x detector reads +0.11 dB on a 0 dBTP fs/4 tone (BS.1770
    allows +0.55/-0.4) - the safe direction. Stereo-linked. In the master: LIMITER on/off, CEILING -6..0 dBTP,
    GAIN 0..+12, RELEASE 20-1000 ms, after OUT; meters `limiterGrDb()`, `truePeakOutDb()`.
  - **The balance, reviewed: the method stands.** Each bus's gated integrated loudness over the shared passage is
    the right statistic even for a bus that plays part of it (the -70 absolute and -10 relative gates measure it
    over what it plays, which is what a mixer balances against); the anchor as the mean (least total OUT movement)
    is right because the mix's LEVEL belongs to the limiter's GAIN, not to the balance; the genre offsets are
    plausible against De Man et al. (vocal -2.7 LU against the whole mix is about +1 against drums alone) and are
    Peter's to tune (Q3). ONE change: a bus heard for under **1.5 s** of the passage (`heardS`, the time above the
    absolute gate, now measured by `integratedLoudness` and carried in the link) is skipped with "heard too briefly
    to balance" and does not move the anchor - a loudness over one shout is not a level. The link became v3
    (`Local\BrokildMixalot3`, the house rule: a new layout, a new name).
- **Part 4 - "ride it home" (Opus, same day): Bus Strip / Mixalot: Bus 261121.8, Mix Master / Mixalot: Master
  261121.5.**
  - **THE MASTER CHAIN** is the Bus Strip engine itself (no new DSP at the last step): HIGH-PASS, a four-band EQ and a
    GLUE compressor, host parameters `m_<bus id>` (27, generated from the Bus Strip's own table: ranges, units, texts),
    everything OFF by default (bit for bit), glue defaults 2:1 / 30 ms / 300 ms auto / key HPF 100 Hz, the engine run
    as SYNTH (40 ms detector hold - a full mix's lowest notes). Order: IN > HIGH-PASS > EQ > GLUE > OUT > LIMITER.
    Measured in the real wrapper: EQ +6 dB at 3 kHz = +6.00; 24 dB HPF at 40 Hz takes 15 Hz down 34 dB; glue 2:1
    at -30 on a loud tone 11.4 dB, meter equal. The MIX file now carries every master setting but `clean`.
  - **The output meters read what LEAVES** (a neutral engine after the limiter, bit for bit): before, OUT and the
    LUFS read the chain, i.e. before the limiter's gain (found by the panel agent: OUT -11 against -1.0 dBTP).
  - **EXPORT CLEAN** - see 11a.
  - **END TO END (mmhost):** four real Bus Strips, LISTEN ALL through the master's own state machine in real time,
    the balance (all four within 0.08 LU of ROCK), the sum through glue, EQ and limiter (+9 dB): -14.6 -> -9.6 LUFS,
    **-0.98 dBTP measured independently** (8x Blackman sinc) against the -1.0 ceiling - the limiter's 4x detector is
    the BS.1770 rate; a finer meter can read a few hundredths more.
  - **An independent review** (agent, read-only) found, and this part fixes: (1) EXPORT CLEAN would DROP mid-export -
    the master's heartbeat came only from its message-thread timer, and Live can hold that thread for seconds while
    rendering; the master's audio thread now beats too (`MasterLink::audioBeat`), proven by a 3.5 s timer stall with
    the bus staying clean; (2) the clean trim is never re-measured or changed during an offline render
    (`isNonRealtime()`); (3) a bus that lost its slot could take another bus's SETTINGS command and never republish -
    it now claims its slot before reading commands and republishes on a new slot; (4) a LISTEN ALL result could be
    lost under a preset retune (a result not yet applied now counts as busy), and a stop during a retune is kept (the
    capture stops at once, the analysis follows); (5) a capture re-armed while a block was in flight could get its
    length overwritten (compare-exchange); (6) link staleness compared signed (a beat written after "now" was read
    wrapped to 584 million years); (7) seqlock fences. Left as is, deliberately: a clean switch AUTOMATED to the very
    first sample of a render lands one block late on the buses (they are processed before the master) - switch it on
    before exporting; a SAT-on bus has ~7 samples of unreported phase delay that clean removes; track names are cut
    at 31 bytes (can split a UTF-8 letter; MIX-file name matching may then miss).
  - Gates: bstest 316, mmlimtest 16, bshost 96, mmhost 82, bsshot/bsshotmx 463/464+, mmshot/mmshotmx 155/156+.
- **Not yet:** live meters and spectra of the edited bus in MASTER mode, DrumEQ/GuitarEQ tracks inside LISTEN ALL,
  EXPORT CLEAN and the MIX file; Mixalot: Guitar.

## 6. GuitarEQ (second track family)

- SOURCE row: CLEAN, CRUNCH, HIGH GAIN, FUZZ, ACOUSTIC, LEAD (start with the first four).
- **SUPERSEDED by Peter (2026-11-21): the SOURCE list is CLEAN, CRUNCH, GAIN, FUZZ, ACOUSTIC, BASS CLEAN, BASS
  DRIVE, BASS DISTORTION** - his guitars are organised in clean, gain and fuzz channels, each needing its own
  settings; bass tracks live here too (per track, before the BASS bus). No LEAD. All eight from the start; the
  list is fixed in this order (a choice parameter's stored value is a fraction of its list - never grow it in the
  middle). Bass sources need their own bands and ranges (sub/fundamental 40-100 Hz, growl 600 Hz-1.2 kHz, string
  click 2-5 kHz; the drive/distortion ones a fizz cut and a low end kept clean under the dirt).
- **SHARING IS A SETTING (Peter, 2026-11-21), and his usual workflow needs none of it.** He will mostly put ONE
  Mixalot: Guitar on a GROUP / sub-bus (e.g. all the gain guitars, recorded with one gain structure and needing one
  EQ), so double-tracked guitars get the same sound because they go through the same instance. The track-by-track
  workflow must stay possible beside it. So:
  - **SHARE: OFF** (default) - the instance stands alone, exactly like a Bus Strip. Nothing is published.
  - **SHARE: ON + a SHARE GROUP name** (default = the source's name, so all GAIN tracks share without typing
    anything; renameable, e.g. "GAIN L/R", "FUZZ SOLO"). Every instance with SHARE on in the same group holds the
    same TONE: INPUT trim, HPF/LPF, EQ, dynamics, de-fizz/drive-related settings, source. Moving a knob on one moves
    it on all (the DrumEQ KIT/MASTER mechanism: a block on the session, followers take edits into their OWN
    parameters, so automation and saved state stay per instance and a project opens right even alone).
  - **Always per track, even when shared:** OUT level, pan/width, bypass, the LISTEN capture and its measured
    input level (two takes of a double are never the same loudness - the shared settings sit AFTER each track's own
    level match, so the doubles land on the same tone at the same loudness).
  - Leaving a group keeps the current settings (a copy, not a reset). Joining a group whose members disagree with
    you: you take the group's settings, said in the readout ("joined GAIN: took its settings from 2 tracks").
  - SAVE GROUP / LOAD GROUP to a file (`.guitarrig`), the drum KIT's SAVE KIT / LOAD KIT.
  - Test isolation as for the drum kit: every harness sets a private block name first.
  - The bus path is unaffected: an instance on a group bus with SHARE off is the main case and must be the
    cheapest, simplest one (no link block opened at all).
- Typical moves the presets encode: CLEAN gentle HPF, mud, sparkle; CRUNCH/HIGH GAIN tighter HPF, low-mid cut,
  presence, a fizz cut at 6–10 kHz (a narrow cut or the LPF); FUZZ fizz and low-end bloom control.
- Gate kept (useful on high gain); FIND's note search dropped (chords); SET LEVEL kept.
- **PAIR:** double-tracked left/right guitars move together (LINK already does this for the two OH tracks; a pair
  makes it explicit and can mirror the pan).
- Shared RIG block (`.guitarrig`) like the drum KIT; MASTER mode as in DrumEQ.

## 7. How the pieces talk

- **Shared memory**, as DrumEQ's kit: a new versioned block `Local\BrokildMixalot` (one slot per bus, one per
  master, heartbeats, the edit counters, the listen requests and answers, and a live view per bus for the master's
  display). The DrumEQ kit block stays as it is; the master reads it to include the kit in a MIX file.
- **Versioning rule from DrumEQ:** a new layout gets a new name, so an old instance never misreads it.
- Works inside one host process (Ableton runs plug-ins in one process; a sandboxing host would split them —
  check before claiming support for Bitwig).

## 8. Known problems and the rule for each

| Problem | Rule |
|---|---|
| A bus hears whatever its tracks send, so order matters | LISTEN ALL runs tracks → buses → balance, each finishing first |
| "The right level" is taste | balance comes from a named MIX PRESET in LUFS; tune it by ear, not by code |
| Auto settings fighting the user | listening is one-off, undoable as one step; no continuous adjustment |
| Every song sounds alike | every automatic step can be kept, undone or switched off; KEEP LEVEL options |
| Missing buses (no synth this song) | skipped and listed, like a drum with no track |
| Automation on a bus | automation wins on that bus (same caveat as DrumEQ MASTER) |
| Master edits appear as undo steps on the bus | said in the manual, as for DrumEQ |
| Look-ahead adds latency | buses at zero; only the limiter (and optionally the de-esser) look ahead, reported to the host |
| Measuring loudness on a short passage | at least 6 s; the master warns when the passage is quiet or too short |
| Sandboxed hosts split shared memory | Ableton first; test others before promising them |

## 9. CPU budget

Reference: eleven DrumEQs with everything on = about 3 % of one core. Budget for the suite (48 kHz):

- Bus Strip, no saturation: < 0.5 % of a core each.
- With 2× oversampled saturation (DRUMS, BASS): < 1.5 % each.
- Mix Master with oversampled true-peak limiter and loudness meter: < 2 %.
- Whole suite (11 DrumEQs, 4 GuitarEQs, 5 buses, master): **under 10 % of one core.** A bench gate holds it.
- Listening analyses a captured buffer when the button is pressed: no cost while playing.

## 10. Studio-grade gates (benches, each must fail when the fault is put back)

- EQ: the DrumEQ accuracy table, unchanged.
- Neutral bit-exact on every plug-in (memcmp).
- Compressor: static curve within 0.1 dB of the formula; attack/release times within 10 %; no pumping from the
  sidechain HPF region on a bass test signal.
- Transient shaper: gain ripple at 40–80 Hz below a stated bound (measured on a bass + kick signal).
- Saturation: aliasing below −90 dB at full drive (ADAA + 2×), level match within 1 dB across DRIVE.
- De-esser: a synthetic "s" is reduced by its set amount while the vowel below 4 kHz moves less than 0.5 dB.
- Limiter: no true peak above the ceiling on a 4× oversampled check; no audible distortion on a sine below ceiling.
- Loudness meter: matches the EBU Tech 3341 test signals within 0.1 LU.
- LISTEN: the same material recorded 30 dB apart lands at the same bus loudness (as DrumEQ's −9.0 dBFS test).
- Host tests: four or more instances in one process, the master editing a bus, a MIX file round trip, removing the
  master leaves every bus unchanged.

## 11. Who builds what

- **Fable 5.2 first (method, written down, then handed over):**
  (a) the master's balancing and loudness method, and the later CLASH analysis;
  (b) the limiter (true-peak) and de-esser cores.
- **Opus 5.5 (high) for the rest:** plug-in plumbing, panels, presets, shared memory, MIX file, benches,
  manuals and pages. Most of it follows DrumEQ's proven patterns.

## 12. Build order (each a stage, each on Peter's go)

1. **Bus Strip, DRUMS only:** chain, LISTEN, presets, save; bench and host test.
2. **The other four bus types** (BASS, GUITAR, SYNTH, VOCAL with the de-esser).
3. **Mix Master:** shared block, LISTEN ALL, balance presets, MASTER mode over buses, glue + limiter + meter,
   MIX file including the DrumEQ kit.
4. **GuitarEQ** on the DrumEQ engine (CLEAN, CRUNCH, HIGH GAIN, FUZZ; PAIR; RIG).
5. **Later:** CLASH suggestions; more track families (bass DI/amp, vocals lead/backing) if wanted.

DrumEQ's own waiting list (LISTEN ALL across the kit, ALL target, auto EQ) fits naturally before or inside stage 3.

## 11a. EXPORT CLEAN (Peter, 2026-11-21; BUILT the same day, see the end of this section)

"An Export clean option in the master: all processing off except the LUFS adjustment per bus - for saving tracks for a
mix/master engineer."
- One switch on the master (a host parameter, so it can be automated or left on for an export) sends every bus a CLEAN
  command through the link: filters, EQ, compressor, transient, saturation and de-esser crossfade out; **INPUT and OUT
  stay** - LISTEN's level and the balance. Because every preset's OUT is measured so a bus after LISTEN is as loud as the
  bare bus (+-0.5 LU, +-1 on the filter-heavy presets), the clean stems keep the mix's loudness relation. The master's
  own chain goes out too. A CLEAN lamp on every bus and on the master, so it is never left on by accident.
- Latency: a clean bus is a pure gain - no delay of any kind (the saturation's ~7 samples of unreported phase delay are
  gone with it). Once the limiter reports look-ahead latency, clean mode must report the SAME latency (the dry path
  delayed to match) so Ableton never re-compensates mid-session; Ableton compensates reported latency in export.
- Open: DrumEQ / Mixalot: Drum tracks clean too (when they join the link), or kept as they are? Clean as a bus setting
  saved in the MIX file, or never saved (a one-off)?
- **BUILT 2026-11-21 (Opus, "ride it home") with the safe answers:** the master's host parameter `clean` (automatable,
  saved with the project, NEVER written to or read from a MIX file - a session state, not a mix's); the flag travels in
  the link's former padding word (`Block::exportClean`, layout unchanged so the name stays `BrokildMixalot3`); a bus
  reads it IN processBlock (so it holds from the first block of a render) and only while the master is alive (a master
  that goes leaves no bus clean). Drum tracks keep their processing until DrumEQ joins the link. LISTEN ALL refuses to
  start while CLEAN is on.
  **One thing the note above got wrong, found by measuring:** "INPUT and OUT stay" does NOT keep a bus's loudness - the
  compressor's makeup, the EQ and the saturation's trims all move it (+1.98 dB on the test drum bus). So a clean bus
  carries a **trim**: the loudness of the processed bus minus that of the clean bus, over the bus's kept LISTEN capture
  (both rendered by the engine itself, in the background, whenever the settings have settled 0.4 s). Measured: clean
  -16.33 LUFS against processed -16.28; the clean output is the input times INPUT + OUT + trim to 6e-8 of the peak;
  latency 0 both ways. The trim is saved with the project together with the settings it was measured for (the capture
  is not), so after reopening it is "matched" while the settings are unchanged, "from earlier settings" when they
  moved, "not matched - LISTEN first" when there never was a passage. The master under CLEAN: chain and limiter out,
  the input D = 152 samples late bit for bit (EQ, glue and limiter all on beforehand). Gates: bshost (EXPORT CLEAN),
  mmhost (THE MASTER CHAIN, EXPORT CLEAN).

## 12a. NAMES (Peter, 2026-11-21 - answers Q1 and Q2; collected, awaiting go)

| shown in the host (PLUGIN_NAME) | file (PRODUCT_NAME; no ':' in a Windows file name) | built from | replaces (kept installed) |
|---|---|---|---|
| **Mixalot: Drum** | `Mixalot Drum.vst3` | DrumEQ's source | DrumEQ |
| **Mixalot: Guitar** | `Mixalot Guitar.vst3` | NEW - DrumEQ's engine, guitar SOURCEs (stage 4) | - |
| **Mixalot: Bus** | `Mixalot Bus.vst3` | Bus Strip's source | Bus Strip |
| **Mixalot: Master** | `Mixalot Master.vst3` | Mix Master's source | Mix Master |

- **Keep the old ones** (Peter: "I already used them in a couple of projects"): new PLUGIN_CODEs, so each Mixalot plug-in is a
  separate plug-in and old projects keep loading DrumEQ / Bus Strip / Mix Master untouched. One source per pair (a CMake
  target per name), so a fix lands in both. Patch folders follow the new product names, the old ones in `formerNames`
  (copied, never moved). Old and new share the link and the kit block (the same layouts).
- Mixalot: Guitar is for individual guitar tracks (or a double-tracked PAIR); on a guitar GROUP, Mixalot: Bus (GUITAR) -
  both on one group would double the EQ and compressor.
- Order proposed: the renaming (Opus) BEFORE the limiter (Fable), so the limiter lands in Mixalot: Master.

## 13. Open questions for Peter

- **Q1:** GuitarEQ as its own plug-in on DrumEQ's engine (recommended), or one "Track EQ" plug-in with a FAMILY
  switch (drums / guitars)?
- **Q2:** name of the master plug-in (Mix Master? Mixalot Master?) and of the bus plug-in (Bus Strip?).
- **Q3:** the starting MIX PRESETS (genres) and their bus balances; a first proposal will be measured on real
  multitracks, which only Peter has.
- **Q4:** may the vocal de-esser use 1–2 ms look-ahead (cleaner) or must every bus stay at zero latency?
- **Q5:** collection: a new Mixalot collection (like Beetmachine), or into the Brokild Collection?
- **Q6:** "Mixalot" is a well-known pop-culture reference; check for an existing audio product of that name before
  publishing.

## Built 2026-11-21 (late): Mixalot: Guitar, and EXPORT CLEAN on the tracks

- **Section 6 BUILT as Mixalot: Guitar 261121.4** from DrumEQ's source (DE_FAMILY 1): the eight sounds, SHARE (group =
  the sound; named groups not built), SAVE/LOAD RIG, LISTEN ALL from a guitar master, SET LEVEL for parts. PAIR not built.
- **Section 11a's open question answered by Peter: the tracks go clean too.** DrumEQ / Mixalot: Drum / Mixalot: Guitar
  261121.5 follow the master's EXPORT CLEAN (gain only, polarity kept, a running K-weighted trim keeps the loudness).
- Not yet: Mixalot: Drum / Guitar in LISTEN ALL from the Mix Master and in the MIX file.
- Details and numbers: DRUMEQ-DESIGN.md, last section.

## 14. MASTERING: EQ -> compressor -> EQ -> maximiser (Peter, 2026-12-01; collected, awaiting go)

STATUS 2026-12-01 evening: the ENGINE is built (`vst3-apps/mix-master/plugin/engine/mm_mastering.{h,cpp}`, not wired
into the VST3 - Peter: "lets wait building the VST3") and runs in Mix Audition's WebAssembly bench
(`Mix Audition/wasm/test-mastering.js`, ALL CLEAR). Its place in Mix Audition's desk (master slot, panel, LISTEN ALL
tracks -> buses -> balance -> mastering) comes next, after Mixalot on single tracks and sub-groups (done the same
evening in Mix Audition: Mixalot: Drum / Guitar per track and per guitar/bass sub-group, the bus LISTEN leading its
tracks - see `Mix Audition/HANDOVER.md` 7c item 6).

Peter: "a great mastering addition to the Mixalot series, with EQ, compressor, EQ, and maximiser".

**What exists already.** Mixalot: Master's chain (5.1 part 4) is HIGH-PASS -> 4-band EQ -> GLUE -> OUT -> true-peak
limiter. So the pieces are built and benched: the magnitude-matched EQ bands (de_filters), the held-detector glue
compressor (bs_engine), and the true-peak limiter (mm_limiter.h: 4x Kaiser-sinc detection, lands +0.000 dB of the
ceiling, 152 samples latency, bit-exact when untouched). What is missing for mastering is the second EQ, a real
MAXIMISER (driven by a loudness target, not just a gain knob), and the tools a mastering engineer judges by.

**Decision for Peter: (A) a fifth plug-in, or (B) grow Mix Master.** Recommended: **(A)**. Mixalot: Master is about
the MIX (LISTEN ALL, balance, MIX files, locks); mastering is usually done on the rendered stereo mix, in its own
session or after the master, and wants a calm panel of its own. Name to be chosen (Q7): "Mixalot: Mastering" is the
plain one; "Mixalot: Finish" avoids two names starting MASTER.

**The chain** (zero latency except the maximiser's look-ahead, reported and the same on or off):
1. **INPUT** trim + **EQ 1, corrective:** HPF (6/12/24), 5 bands (low shelf, 3 bells, high shelf), each switchable to
   STEREO / MID / SIDE (M/S is what makes a mastering EQ: tame a wide low end, lift the middle's voice).
2. **COMPRESSOR, glue:** the Bus Strip glue engine (soft knee, key HPF, auto release, parallel MIX), ratio 1.2-4:1,
   with a gain-reduction history strip, not just a needle.
3. **EQ 2, tone:** after the compressor, where boosts do not drive it: low shelf, one bell, high shelf, AIR (a gentle
   wide shelf at 10-20 kHz), plus TILT. Small ranges (+/-6 dB): this EQ colours, EQ 1 corrects.
4. **MAXIMISER:** the true-peak limiter with a **TARGET** (LUFS integrated: e.g. -14 streaming, -11 loud, -9 very
   loud, or OFF) and a **CEILING** (dBTP, default -1). LISTEN plays/reads the loudest part and sets the gain that
   lands the target, then REPORTS what it costs (gain reduction on the peaks, PLR). If the target needs more than a
   set amount of limiting it says so rather than crushing silently. Two characters: TRANSPARENT and PUNCH (slower
   release follows the music).
5. **OUT** + **DITHER** for 16-bit export (TPDF; noise-shaped optional; OFF at 24/32-bit).

**What makes it great rather than just complete (the mastering tools):**
- **Level-matched COMPARE:** one button A/Bs the whole chain against the input AT THE SAME LOUDNESS (measured, not
  guessed). Louder always sounds better; without this every decision is biased. Most important feature of all.
- **Meters:** momentary / short-term / integrated LUFS, LRA, true peak (max held), PLR, and a stereo correlation
  meter; a running "loudness target reached" lamp.
- **Reference:** load a reference track (a commercial master) into the same compare, loudness-matched.
- **Presets** by genre and by destination (Streaming, CD, Vinyl-safe), and the house rule: a preset is a sound, the
  TARGET and CEILING are the delivery - loading a preset keeps them.
- **Panel** in the Mixalot family look (plates, knobs, tape), with one big EQ display carrying both EQs' curves.

**Gates (benches that must fail when the fault is put back):** everything neutral = bit for bit; true peak never
above CEILING by an independent 8x meter (programme, sine sweeps, clipped square); LISTEN lands TARGET within 0.2 LU
on 5 reference programmes; COMPARE level-match within 0.3 LU; M/S EQ at 0 dB = stereo exact; aliasing of the
maximiser below -110 dB; dither only when switched on; CPU < 3 % of a core.

**Build order on go:** the engine and bench first (reusing de_filters / bs_engine / mm_limiter unchanged), then the
panel, then manual + release like the rest of the suite.

**Mix Audition ties in for free:** its master slot ("basic mastering" in the band's original brief) can run this same
compiled engine, so one build serves the plug-in and the band app.

**Amendment, same day (Peter): "the mastering Mixalot should be able to send LISTEN commands to all minion Mixalots,
i.e. tracks -> buses -> mastering order".** That makes the mastering stage the TOP of the tree, which is the place
Mixalot: Master already holds (it alone talks to every bus through the link, and 7 already orders LISTEN ALL as
tracks -> buses -> balance). Two plug-ins both claiming the top would need a rule for who commands whom. So the
recommendation flips to **(B): grow Mixalot: Master into the mastering stage** - one plug-in on the master track:
- **LISTEN ALL** walks the whole tree in order, each step finishing before the next starts, because each layer hears
  what the one below now sends: (1) the track Mixalots (Drum / Guitar) set their levels and gates, (2) the buses
  LISTEN (they now hear the set-up tracks), (3) the master balances the buses (MIX PRESET, in LUFS), (4) the mastering
  chain LISTENs last: the compressor's threshold for its target GR, then the MAXIMISER's gain for the TARGET loudness.
  Locks are respected at every level; one report lists what moved where; ONE undo takes the whole tree back.
- Per DrumEQ BUGLIST 6 (also Peter, today) each bus orders its own tracks, so the master asks each bus "set up your
  tracks, then yourself" rather than reaching past it - the hierarchy stays one layer talking to the next.
- The chain grows from HIGH-PASS -> EQ -> GLUE -> OUT -> limiter to EQ 1 (M/S) -> COMPRESSOR -> EQ 2 -> MAXIMISER
  (TARGET + CEILING) -> OUT -> DITHER, with COMPARE, the meters and the reference track above. Every new block starts
  OFF, so existing projects sound exactly as before (the Kemper rule; parameters appended at the end of the table).
- On a session with no buses (a rendered stereo mix on one track) it is simply the mastering chain; LISTEN ALL then has
  only step 4. So (A)'s use case is covered without a fifth plug-in.
- Mix Audition: its master slot becomes this engine, and its LISTEN ALL button walks the same order (it already runs
  every instance in one processor, so the order is a loop, not a link protocol).

## Published (2026-12-18, build 261218.1)

- Peter: "drop DrumEQ as a product. Keep it as code, of course." and "please publish Mixalot". DrumEQ's page is now a
  pointer to Mixalot; its source stays in vst3-apps/drumeq/plugin (it still builds DrumEQ, Mixalot: Drum and Mixalot:
  Guitar). The installed DrumEQ bundles are in AudioDev\Quarantine\drumeq-retired-261218.
- **Q5, decided when publishing (Peter can move it):** Mixalot takes DrumEQ's place in the Brokild Collection, as one folder holding the four plug-ins,
  their standalones and the manual (build-collection.ps1 now accepts such a suite).
- **Q6 answered:** no audio product named Mixalot was found (web search, 2026-12-18).
- Page vst3-apps/mixalot/ (made by tools/make-landing.js), 11-page manual, one zip with all four (tools/make-zip.ps1
  proves every DLL and standalone identical to the build). Gates before release: detest 152, dehost 78, ghost 84,
  bstest 316, bshost 96, mmlimtest 16, mmhost 82, deshotmx 22, gshot 22, bsshotmx 480, mmshotmx 172, all clear.

## One build, four names (2026-12-24, build 261224.1)

- Peter: nobody has used Mixalot yet, so backward compatibility does not count ("No compromises!"). The sections above
  are the record of how it grew; this one says how it stands.
- **The products are Mixalot: Drum, Mixalot: Guitar, Mixalot: Bus and Mixalot: Mix Master.** DrumEQ, Bus Strip and Mix
  Master are only the names of the source folders. No `MIXALOT_BRAND`: each source builds its Mixalot and nothing else.
- Settings stand in working order in the tables (TRANSIENT before OUT, EQ AMOUNT with the EQ, the de-esser before
  TRANSIENT, the three-band compressor beside the compressor), presets in listening order, kits name their presets.
  Settings are still saved by name, never by place, so the order may change again without harm.
- One name per link (`Local\BrokildMixalot`, `BrokildMixalotDrum`, `BrokildMixalotGuitar`), one tag per file
  (`mixalot-drum`, `mixalot-guitar`, `mixalot-bus`, `mixalot-mix-master`), one folder per plug-in in Documents\Brokild
  patches, with no search for older ones.
- Kept on purpose: the four plug-in codes and the state's own tags (DRUMEQ, BUSSTRIP, MIXMASTER), so a Live set with a
  Mixalot in it still opens and Tidespor's Ableton import still reads it.
- The sound is untouched: all 138 presets and the mastering chain give the same samples as 261223.1, bit for bit.

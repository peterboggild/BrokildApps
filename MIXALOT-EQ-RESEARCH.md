# Mixalot - bus EQ / dynamics research (BASS, GUITAR, SYNTH, VOCAL)

Research for the factory settings of the Mixalot bus strip. Compiled 2026-11-21 from pages that were actually read
(Sound On Sound, iZotope, FabFilter, oeksound, Waves, Nail The Mix / URM, AES/ISMIR papers). Every number carries its source.

**Read this first - three caveats that apply to everything below**

1. **Almost all published guidance is for a TRACK, not a BUS.** Where a source speaks about group/bus processing it says so; otherwise
   treat the figure as a track-level starting point. On a bus the same moves are normally gentler (see the bus-compression notes).
2. **"Heuristic" vs "measured".** Only three sources below are measurements (Pestana et al. 2013, De Man et al. 2014, Mastering The Mix 2023).
   Everything else is practitioner advice. Practitioner ranges overlap but disagree at the edges; disagreements are flagged with **[DISAGREE]**.
3. **The research says equalisation is source-dependent.** De Man et al. found "the average relative change in energies is not significantly
   different from zero (no bands are consistently boosted or cut for certain instruments)", but that engineers largely agree per song on
   treating spectral anomalies ([De Man et al., ISMIR 2014](https://archives.ismir.net/ismir2014/paper/000293.pdf)). Factory EQ curves should
   therefore be mild and an EQ AMOUNT control is well justified (section 6).

---

## 0. Measured reference data (all buses)

### 0.1 Average spectrum of commercial mixes
- **Pestana, Ma, Reiss, Barbosa, Black, "Spectral Characteristics of Popular Commercial Recordings 1950-2010", AES 135th Convention 2013**
  ([PDF](https://joshreiss.github.io/documents/2013/Pestana%20Ma%20Reiss%20-%20AES135.pdf)), 772 UK/US number-one singles:
  - Conclusion: spectra "can roughly be described as a linearly decaying distribution of around **5 dB per octave between 100 and 4000 Hz**,
    becoming gradually steeper with higher frequencies, and a **severe low-cut around 60 Hz**." Apart from the artificial low-end boost this
    matches acoustic-ensemble spectra.
  - Trends over decades: extended low end with a lower resonant peak in recent years; the presence region (1.5-4 kHz) slope became shallower
    (more definition); spectra became flatter, partly due to compression.
  - Genre table (log-log regression slope 100 Hz-10 kHz; spectral centroid): Pop -0.943 / 868 Hz; Rock -0.979 / 858 Hz; Electronic -0.746 / 845 Hz;
    Hip-hop -0.814 / 662 Hz; Jazz -1.293 / 785 Hz; Folk -1.182 / 603 Hz; Disco -0.804 / 963 Hz; R&B -1.034 / 811 Hz; Soul -1.030 / 760 Hz.
    Top-end differences between genres "in excess of 10 dB"; the only region without confidence-interval overlap between genres is the low end.
- **De Man, Leonard, King, Reiss, "An analysis and evaluation of audio features for multitrack music mixtures", ISMIR 2014**
  ([PDF](https://archives.ismir.net/ismir2014/paper/000293.pdf)), 8 songs x 8 mixing engineers: the measured average mix spectrum lies within one
  standard deviation of Pestana's "after 2000" curve (except the highest band). Engineers consistently REDUCED low-frequency energy on every
  instrument and increased crest factor (i.e. their processing did not reduce short-term dynamics on average).
- **iZotope Tonal Balance Control** target curves were "created by analyzing the spectral characteristics of numerous tracks across different
  genres/styles" and are displayed as ranges of typical variation; TBC2 has 12 curves (Orchestral, Bass-heavy, Modern + 9 genre curves); iZotope's own
  analysis found genre labels "not terribly important" for tonal-balance differences
  ([iZotope TBC2 docs](https://s3.amazonaws.com/izotopedownloads/docs/tbc2/en/targets-and-views/index.html),
  [Why iZotope created TBC](https://www.izotope.com/en/learn/why-izotope-created-the-tonal-balance-control-plug-in.html)). Exact curve values are not published.

### 0.2 Relative loudness of elements (measured)
| element (track loudness relative to whole-mix loudness, BS.1770-based) | value | source |
|---|---|---|
| Lead vocal | **-2.7 +/- 1.6 LU** ("agreement on a target loudness of about -3 LU relative to the overall mix") | De Man et al. ISMIR 2014 (text) |
| Bass | approx **-9.5 LU** | De Man et al. ISMIR 2014, Table 2 (assignment of the -9.50 column to bass inferred from the text, which identifies -2.65 as the vocal) |
| Kick / snare / rest of drums | -13.2 / -16.8 / -12.7 LU | De Man et al. ISMIR 2014, Table 2 (drum figures affected by mic crosstalk - the authors say so) |
| Lead vocal (finished commercial songs) | **-4.5 LU** average vs the full track; recommended 3-6 LU below; 21 of 25 songs within +/-1.5 dB of each other | [Mastering The Mix, "The Perfect Vocal Loudness (With Data)"](https://www.masteringthemix.com/blogs/learn/the-perfect-vocal-loudness-with-data) - Spotify top 25 of 2023, measurement method not stated |

**[DISAGREE]** -2.7 LU (multitrack study, trained engineers, the vocal TRACK alone) vs -4.5 LU (commercial songs, method undisclosed).
Both say the vocal is the loudest single element and sits roughly 3-5 LU below the full mix. No credible source quantifies guitar-bus or
synth-bus loudness. Bass and other elements other than the vocal did not differ significantly from each other in De Man's data.

---

## 1. BASS bus

### 1.1 EQ
| move | value | source |
|---|---|---|
| HPF (safety) | **20-30 Hz** alongside any low-shelf boost | [Mike Senior, "Mixing Bass", SOS Sep 2012](https://www.soundonsound.com/techniques/mixing-bass) |
| HPF | **30 Hz, 12 or 18 dB/oct** (DI bass) | [Dave Lockwood, "Mixing DI Bass Guitar", SOS Aug 2022](https://www.soundonsound.com/techniques/mixing-di-bass-guitar) |
| HPF (acoustic/upright) | ~35 Hz so the kick owns the bottom octave | Senior 2012 |
| HPF (synth bass) | 30 Hz, gentle slope (heuristic, non-SOS) | [Mastering The Mix, How to mix bass synth](https://www.masteringthemix.com/blogs/learn/how-to-mix-bass-synth) |
| Bottom/weight | 60-80 Hz "bottom"; keep 40-80 Hz room for depth; low E fundamental 41 Hz | [White & Houghton, "What's The Frequency?", SOS Dec 2008](https://www.soundonsound.com/techniques/whats-frequency); Senior 2012; Lockwood 2022 |
| Bass bump | **+4 dB, Q ~0.3, 100-120 Hz** (sweep 90-150) | Lockwood 2022 |
| Sub resonances | narrow cut, start Q 8 and narrow further, below 100 Hz | Senior 2012 |
| Warmth/mud | below ~300 Hz; compensating bell cut 200-400 Hz after a low shelf; work in half-dB steps in the low mids | Senior 2012 |
| Low-mid / "woof" | **up to -8 dB at ~500 Hz, Q 0.2** (DI); second cut ~-4 dB at 1 kHz; with amp/IR: -6 dB at ~1 kHz Q 0.3 | Lockwood 2022 |
| Audibility on small speakers | work in **250 Hz-1 kHz** | [Paul White, "Bass Guitars In The Mix", SOS Feb 2010](https://www.soundonsound.com/techniques/bass-guitars-mix) |
| Attack / pluck / growl | 700 Hz-1 kHz attack, 2.5 kHz "pop"; **+3 dB at 4-5 kHz, Q 0.7** for articulation; boost 1 kHz for cut-through | White & Houghton 2008; Lockwood 2022; Senior 2012 |
| Top | high shelf **-3 dB from ~3 kHz**; LPF ~2-3 kHz if noise intrudes; watch 3-6 kHz (presence/harshness) | Lockwood 2022; Senior 2012 |

**[DISAGREE]** whether to cut ~500 Hz (Lockwood, deep wide cut) or treat 250 Hz-1 kHz as the region that makes bass AUDIBLE (White). Both
are right for different sources - Lockwood's cut is for a woolly DI, White's point is translation to small speakers. A factory BASS curve should
not cut 500 Hz deeply by default.

### 1.2 Compression
| item | value | source |
|---|---|---|
| Ratio | 2:1 start, lower threshold until regular peaks get **< 4-5 dB GR** | Lockwood 2022 |
| Ratio / GR | "medium ratios of around **5:1**", ~**8 dB GR on peaks** as a start | White 2010 |
| Ratio | **4:1 or higher common for chart work**; acoustic bass: avoid more than ~9 dB | Senior 2012 |
| Ratio / window | up to **5:1**, most notes inside a **4-6 dB window**, attack ~**10 ms**, release ~**250 ms** | [Hugh Robjohns, "How & When To Use Mix Compression", SOS Jun 1999](https://www.soundonsound.com/node/4924662) |
| Attack | **1-30 ms** is the useful range in modern productions; 10-20 ms start | Senior 2012; Lockwood 2022 |
| Release | auto, or ~100 ms | Lockwood 2022 |
| Metal example | 4-5 dB of soft-knee 5:1 (ReaComp) on the bass | [Senior, Mix Rescue: Mixing Metal, SOS Jan 2011](https://www.soundonsound.com/techniques/mix-rescue-mixing-metal-media) |
| Parallel | 6:1-8:1, ~10 dB GR, fast attack and release, blended | Lockwood 2022 |
| Group/bus (generic) | 2:1, ~2-3 dB GR | Lockwood 2022 |
| Multiband "salvage" low band | 8:1, attack ~5 ms, release ~80 ms, 8-12 dB GR on normal notes | Senior 2012 |
| Kick ducking | max **2-3 dB** per kick hit before it sounds odd | Senior 2012 |
| Low-band only | heavily compress below ~100 Hz (multiband) | [Nail The Mix, different types of bass](https://nailthemix.com/different-types-of-bass) (heuristic) |

**[DISAGREE]** gain reduction: Lockwood < 4-5 dB vs White ~8 dB on peaks vs Senior 8-12 dB in a multiband salvage. On a BUS that already holds a
compressed bass track, the lower end (2:1-4:1, 3-5 dB) is the safer factory value.

### 1.3 Saturation
- Distortion **in parallel**, HPF ~100 Hz before it and LPF ~2 kHz after it (Lockwood 2022); Senior also prefers parallel distortion with heavy EQ on
  the return and warns about phase (Senior 2012).
- Metal bass split: clean low track LPF **200-300 Hz**, distorted track HPF **200-250 Hz**; optional sine sub LPF 80-100 Hz with the DI HPF at the same
  point; clank/grit band ~800 Hz-2 kHz ([Nail The Mix](https://nailthemix.com/different-types-of-bass)); Lockwood's two-band split uses 24 dB/oct at
  300 Hz (low) / 400 Hz (high).
- Michael Brauer (Coldplay "Violet Hill"): a Dbx 160 crushing heavily with the bottom end removed, plus an overdriven sampler for distortion, blended
  with the clean low path ([SOS, Secrets of the Mix Engineers: Michael Brauer](https://www.soundonsound.com/techniques/secrets-mix-engineers-michael-brauer)).

### 1.4 Preset variants worth having
- **Rock pick bass**: more 1-5 kHz articulation retained, moderate compression (4:1-5:1, 10-20 ms attack). Sources do not separate pick from fingerstyle
  numerically (Nail The Mix states it does not); this split is a heuristic.
- **Fingerstyle / round**: less top (shelf -3 dB from 3 kHz per Lockwood), bump at 100-120 Hz.
- **Metal / distorted bass**: split-band parallel drive above ~200-250 Hz, low band kept clean and compressed hard.
- **Synth bass**: HPF ~30 Hz, little compression needed (envelopes already fixed - see synth section), kick ducking optional.

---

## 2. GUITAR bus

### 2.1 EQ
| move | value | source |
|---|---|---|
| HPF | **80 Hz with a steep slope** clears unwanted lows "without much effect" | SOS via White & Houghton 2008 / SOS EQ pieces |
| HPF | 60-100 Hz "or somewhat higher" | [Trevor Spencer, "How to EQ Guitars in Your Mix", iZotope Feb 2022](https://www.izotope.com/en/learn/how-to-eq-guitars-in-your-mix) |
| HPF (metal rhythm) | "80Hz, 100Hz, even **120Hz** or higher isn't uncommon"; outer quad pair 120-150 Hz | [Nail The Mix, EQing modern metal guitars](https://nailthemix.com/low-mean-eqing-modern-metal-guitars-for-max-impact) |
| HPF (examples from real mixes) | 40 Hz on a metal track; 90 Hz (+LPF 3.5 kHz) on one rhythm section; 30 Hz + LPF 6 kHz on another | SOS Mix Rescues (Senior), e.g. [Mixing Metal 2011](https://www.soundonsound.com/techniques/mix-rescue-mixing-metal-media), [Generals & Majors](https://www.soundonsound.com/techniques/mix-rescue-generals-majors) |
| Body / tubby | 160-300 Hz; fullness ~240 Hz | iZotope 2022; White & Houghton 2008 |
| Mud | 200-300 Hz (SOS); **200-500 Hz, narrow Q, "a few dB"** (NTM); example cut ~350 Hz on rhythm guitars | SOS EQ guide; Nail The Mix; Senior, Generals & Majors |
| Woolly / nasal | ~400 Hz woolly, 500-800 Hz nasal; 800 Hz-2 kHz ringing | SOS EQ guide; iZotope 2022 |
| Harsh / abrasive | **2.5-4 kHz** (SOS); **1.5-4 kHz** (iZotope); find the peak by sweeping 3-5 kHz then cut (NTM) | SOS; iZotope 2022; Nail The Mix |
| Vocal space | cuts in **3-5 kHz** on rhythm guitars (example 3.8 kHz; 2.5 kHz in another mix) to unmask the lead vocal | Senior, Mixing Metal 2011; Senior, Generals & Majors |
| Bite (do not remove all) | 2-4 kHz is what gives guitars bite; 2.5 kHz "bite" | [Senior, Q: epic guitars, SOS May 2019](https://www.soundonsound.com/sound-advice/q-how-do-make-guitars-sound-more-epic); White & Houghton 2008 |
| Boosts | 1-3 dB boosts "go a long way"; metal: 2-4 dB medium-Q test at 2-3 kHz, presence 5-8 kHz, grind 700 Hz-1.5 kHz | iZotope 2022; Nail The Mix |
| Ringing notches | narrow, "maybe 10 dB or more" on ringing harmonics; distorted guitars have resonances at many frequencies, favour narrow cuts | iZotope 2022; Senior (SOS cuts-vs-boosts, [node/4918912](https://www.soundonsound.com/node/4918912)) |
| Top / fizz | cabs produce little above ~6 kHz (an LPF there is a reasonable start); fizz "7 kHz and above"; LPF 10-12 kHz or lower, or a gentle **high-shelf cut from 8-10 kHz**; -1.5 dB shelf above 4 kHz (metal room mics example); cut >10 kHz for noise | SOS; Nail The Mix; Senior Mixing Metal 2011; iZotope 2022 |

**[DISAGREE]** HPF: 40 Hz (Senior's metal remix) through 80 Hz (SOS) to 120-150 Hz (NTM, layered metal). **[DISAGREE]** top: LPF at ~6 kHz (SOS, cab
argument) vs 10-12 kHz (NTM); a shelf rather than a filter is recommended by NTM because a broad LPF dulls guitars. Peak frequencies in this band
are source-specific - a factory preset can only place mild, wide moves.

### 2.2 Compression
- **Distorted rhythm guitars usually need no compression**: "Quite often, I see people compressing overdriven electric guitars - but it's really not
  necessary most of the time", overdrive already restricts dynamics ([Senior, SOS May 2019](https://www.soundonsound.com/sound-advice/q-how-do-make-guitars-sound-more-epic));
  another SOS piece: "many producers/mix engineers, myself included, don't compress the rhythm guitars" ([SOS node/4920131](https://www.soundonsound.com/node/4920131)).
- Bus glue when used: VCA-style, "just kissing the needle (**1-2 dB** of gain reduction)" ([Nail The Mix](https://nailthemix.com/low-mean-eqing-modern-metal-guitars-for-max-impact)).
- Lead guitar / keys: ~**2:1 with a fairly high threshold** (Robjohns 1999).
- Clean/mildly distorted guitar (tracking-era advice): 6:1, 50 ms attack, 0.5 s release, 10-15 dB GR on peaks for sustain - a SUSTAIN effect, not bus glue
  ([Paul White, "Compress And Sustain", SOS Jan 1994](https://www.soundonsound.com/techniques/compress-and-sustain)). Too heavy for a bus factory default.
- Michael Brauer runs guitars through a tube limiter bus ("C", Pendulum ES8), compressor before EQ, "eighty percent of my compressors are used strictly for
  tone" (SOS Brauer article). No numbers given.

### 2.3 Saturation / transient
- Senior on one mix drove a clipper hard, filtered it at 650 Hz and blended it at 25 % ([SOS node/4911987](https://www.soundonsound.com/node/4911987)). For
  already-distorted guitar bus saturation is rarely useful; for clean guitars subtle saturation is a common heuristic, not quantified by the sources read.

### 2.4 Preset variants
- **High-gain metal**: HPF 80-120 Hz, narrow mud cut 200-500 Hz, harshness cut 3-5 kHz, shelf cut from 8-10 kHz, compression off or 1-2 dB.
- **Rock crunch**: HPF ~80 Hz, mud 250-350 Hz, light vocal-space dip 2.5-4 kHz, 1-2 dB glue.
- **Indie / clean**: HPF 60-100 Hz, body control 160-300 Hz, gentle high shelf 3-6 kHz (iZotope's usual shelf range), 2:1 levelling (heuristic).

---

## 3. SYNTH bus

The weakest-sourced bus: no SOS, FabFilter or UA article found gives numeric synth-bus settings. Values below are practitioner heuristics.

### 3.1 EQ
| move | value | source |
|---|---|---|
| HPF pads / leads / plucks | "you can often filter out some low end"; example HPF **430 Hz** on a pad in context | [URM Academy, Mixing Secrets Vol.5: Synths (2017)](https://urm.academy/mixing-secrets-volume-5-synths); [Nick Messitte, "5 Tips for Mixing Pads", iZotope Apr 2022](https://www.izotope.com/en/learn/5-tips-for-mixing-pads) |
| HPF method | start high (400 Hz-1 kHz) and drag down until the sound's integrity returns; 150-200 Hz steep when synths share space with guitars | third-party guides found via search (heuristic, e.g. [Soundtrap guide](https://blog.soundtrap.com/how-to-process-synths/)) |
| Pads | confine to a narrower band with HPF and LPF in busy mixes | White & Houghton, SOS Dec 2008 |
| Mud | ~200-250 Hz, carve "but don't remove too much"; wide scoop ~500 Hz for guitars/drums | URM 2017 |
| Nasal | cut ~800 Hz (boosting it can work on synth bass) | URM 2017 |
| Presence / harshness | boost 1-2 kHz for leads; cut ~2.5 kHz for vocal space (keep for solos) | URM 2017 |
| Fizz | steep 24+ dB/oct LPF above ~8 kHz on distorted/saturated synths | URM 2017 |
| Mid/side | HPF the sides only (low end to centre); bell cut in presence on the centre for the vocal; gentle high shelf on the sides | URM 2017 |
| Snare clash | dynamic cut 300-500 Hz on the pad keyed from the snare | iZotope pads 2022 |

### 3.2 Compression
- Synths often have fixed dynamics from their own envelopes; compression is mainly glue or pluck emphasis; some mixers rarely compress synths at all
  (third-party guides; heuristic). Robjohns (1999): lead instruments ~2:1 with a high threshold.
- Sidechain ducking from the kick is common on pads/arps/bass in dance styles; SOS stresses attack and release must match the kick (too fast distorts, too slow
  misses it) and that not everything should be ducked ([SOS, side-chain compression in Reason](https://www.soundonsound.com/techniques/side-chain-compression-reason)).
  No credible source gives standard ms values; "release so the pad recovers just before the next kick" is a heuristic.

### 3.3 Preset variants
- **Pads / beds**: HPF 150-430 Hz, LPF above the band in dense mixes, mid/side side-HPF, little or no compression.
- **Leads / arps**: HPF 100-200 Hz, presence 1-2 kHz, 2:1 light.
- **Synth bass**: use the BASS bus instead (URM: treat synth bass "like a bass guitar").

---

## 4. VOCAL bus (lead vocal)

### 4.1 EQ
| move | value | source |
|---|---|---|
| HPF | ~**100 Hz** (higher for backing vocals) | [John Walden, "Vocal Processing", SOS Dec 2008](https://www.soundonsound.com/techniques/vocal-processing) (summary mislabelled it "low-pass"; context is a high-pass) |
| HPF | around 100 Hz tames plosive pops | [Mike Senior, "Mixing Pop Vocals", SOS Nov 2025](https://www.soundonsound.com/techniques/mixing-pop-vocals) |
| HPF | raise from 20 Hz until it touches the vocal; example **90 Hz at 48 dB/oct**; rumble below 80-100 Hz | [Chris Wainwright, "How to EQ vocals", iZotope](https://www.izotope.com/en/learn/how-to-eq-vocals) |
| Fullness / boom | fullness ~120 Hz; boom 200-240 Hz | White & Houghton 2008 |
| Mud | 100-400 Hz boom/mud (iZotope example cuts 185 and 370 Hz, wide-ish); FAQ: 200-500 Hz narrow | iZotope |
| Boxy / nasal | cut "a few dB" in 200 Hz-1.5 kHz; boxy 400-800 Hz, nasal 800 Hz-1.5 kHz | Walden 2008; iZotope |
| Presence | boost in **2-7 kHz**; presence ~5 kHz; 1.5-5 kHz moves of **no more than 1-2 dB** are common | Walden 2008; White & Houghton 2008; iZotope |
| Sparkle / air | shelf from ~10 kHz (Walden); +1.5 dB wide at ~9 kHz, high shelf **+3 dB from 12 kHz** (dark recording) or 16 kHz (bright) | Walden 2008; iZotope |
| Low-Q, small gains | keep gain changes small and Q low for a natural result | Walden 2008 |

### 4.2 Compression
| item | value | source |
|---|---|---|
| Single stage | **3:1**, moderately low threshold, release ~**160 ms** | Robjohns, SOS 1999 |
| Serial stage 1 | ~4:1, soft knee, fast attack, release ~250 ms, max ~**6 dB** GR | Walden, SOS 2008 |
| Serial stage 2 | ~8:1, high threshold, peaks only | Walden, SOS 2008 |
| Serial (alt) | stage 1 peak catcher 8:1, 2 ms / 10 ms, 3-6 dB on peaks; stage 2 ~3:1, 20 ms / 100 ms, 1-3 (max 3-6) dB; "aim for a maximum of 3-6 dB of gain reduction" per compressor | [Walden, "Stacking Different Compressors", SOS Jul 2018](https://www.soundonsound.com/techniques/cubase-vocals-stacking-different-compressors) |
| Multiband (pop) | proximity band below ~300 Hz with ~10 ms attack / 40 ms release; air band above ~5 kHz with ~1 ms / 1 ms | Senior, SOS Nov 2025 |
| Extreme up-front | Chris Lord-Alge: LA-3A "maybe pummel it with 20dB of compression" | SOS interview (search result, [node/4913644](https://www.soundonsound.com/node/4913644)) - an outlier, not a default |
| Parallel | Michael Brauer: Distressor insert feeding five parallel compressors blended on the desk | SOS Brauer; [Senior, "Advanced Vocal Compression", SOS Apr 2009](https://www.soundonsound.com/techniques/advanced-vocal-compression) |
| Duck the backing | backing instruments down ~1-2 dB while the vocal is present | Walden 2008 |

Genre: pop uses compression "to increase the average vocal energy" so the voice stays on top of a busy backing, aiming bright, airy and up-front without harshness
(SOS pop-vocal pieces, Senior 2025); rock vocals can sit further back and often use slower attacks so transients poke through (third-party, heuristic).

### 4.3 De-essing
**Sibilance frequency**
| range | source |
|---|---|
| **4-10 kHz** (sibilance focus) | [Mike Senior, "Techniques For Vocal De-essing", SOS May 2009](https://www.soundonsound.com/techniques/techniques-vocal-de-essing) |
| most energy **3-6 kHz**, some voices much higher; many mics add a ~5 kHz boost | [Matt Houghton, "Managing Sibilance", SOS Sep 2020](https://www.soundonsound.com/techniques/managing-sibilance) |
| 7.5-10 kHz | White & Houghton 2008 |
| centre **~6 kHz male, ~7 kHz female** | Walden, SOS 2008 |
| "around 8 to 10 kHz" typical; detector band selectable 2-20 kHz | [FabFilter Pro-DS help, basic controls](https://www.fabfilter.com/help/pro-ds/using/basiccontrols) |
| 5-8 kHz sibilance band; de-esser start 4.4 kHz | iZotope vocal EQ |

Female esses sit higher than male (Senior 2009 via SOS; Houghton 2020); no source gives a measured male/female split - Walden's 6/7 kHz is the only numeric one.
**[DISAGREE]** on the centre: 3-6 kHz (Houghton) vs 8-10 kHz (FabFilter). A factory de-esser should cover ~4-10 kHz with a selectable centre or auto-detection.

**Detector / timing**
- Detector: HPF the side-chain at ~4 kHz, add a peak ~7.5 kHz if needed; threshold so only sibilance triggers (Senior 2009).
- Attack **< 1 ms** where possible; release **~10 ms** (longer releases cause "unmusical level lurches"); look-ahead for problem sibilance (Senior 2009).
- Pro-DS look-ahead up to 15 ms, "about 10 ms is optimal" for vocals ([Pro-DS advanced controls](https://www.fabfilter.com/help/pro-ds/using/advancedcontrols)).
- Reduction depth: no SOS source gives dB ("norms vary with different musical styles", Senior 2009); Walden: start low, "less is more".
  Waves Renaissance DeEsser exposes Range = maximum gain reduction, threshold 0..-80 dB default -6 dB ([Waves DeEsser guide](https://manualmachine.com/wavesaudio/renaissancedeesser/6487313-user-guide)).

**Split-band vs wideband**
- Wideband ducks the whole signal, split-band only content above a crossover (Houghton 2020). FabFilter: for single vocals "the Wide Band option often gives you great
  results already"; split band attenuates only high frequencies, split point set automatically from the side-chain HPF, adds a little latency (Pro-DS help).

**Placement** **[DISAGREE]**: Senior (2009) de-esses AFTER compression and EQ so the detector hears the final tone, and puts distortion enhancers after the de-esser;
Houghton (2020) addresses sibilance "at the beginning of the signal chain" and re-tunes after later processing. Both suggest de-essed sends to reverb/delay; Houghton
also suggests two de-essers in series.

**How modern de-essers work**
- Most de-essers are a compressor with a tuned side-chain filter (Houghton 2020).
- **FabFilter Pro-DS**: "Single Vocal" mode uses a detection algorithm that separates sibilance from non-sibilance; "Allround" triggers only on band + threshold; look-ahead;
  wide or split band; audition of the trigger/delta (Pro-DS help).
- **Waves Sibilance**: marketed as identifying sibilance automatically ("Organic ReSynthesis"), still has a Detection Width (frequency range) and threshold -80..0 dB
  ([Waves Sibilance manual](https://images.equipboard.com/uploads/item/manual/71554/waves-sibilance-manual.pdf), [Waves tutorial](https://waves.com/how-to-de-ess-vocals-sibilance-plugin-tutorial)).
- **oeksound soothe2**: a "dynamic resonance suppressor" that analyses the signal and applies reduction automatically; Depth = amount (up to 60 dB notches at the
  extreme), Sharpness ~ Q, Selectivity = broad vs individual resonances; Soft/Hard modes ([soothe2 manual](https://oeksound.com/manuals/soothe2/)).

### 4.4 Saturation
- Subtle tube saturation for presence (Walden 2008, no amount). Senior (2009): put distortion enhancers AFTER the de-esser so sibilants saturate less.

### 4.5 Preset variants
- **Pop up-front**: HPF ~100 Hz, gentle mud dip, air shelf +2-3 dB from 10-12 kHz, two-stage compression (peaks + 3-6 dB levelling), de-esser always on.
- **Rock**: HPF 90-100 Hz, presence 2-5 kHz by 1-2 dB, slower attack to keep transients, more saturation, vocal can sit lower.
- **Natural / acoustic**: one stage 3:1, release ~160 ms, minimal EQ.

---

## 5. Bus compression - general numbers
- Group compression of sections is normal; overall bus: very low ratio 1.5:1-2:1, low threshold, **4-8 dB at most** (stereo mix); harder sound 3:1-5:1 with a much higher
  threshold (Robjohns, SOS 1999).
- Generic group/bus: 2:1, ~2-3 dB GR (Lockwood, SOS 2022). SSL bus emulation "no more than a couple of dB" in a Senior Mix Rescue (search result).
- Common practitioner glue settings (non-SOS): slow attack 10-30 ms, release 100-300 ms or auto, 2-4 dB GR (UA, iZotope and others; heuristic).
- Brauer's ABCD system: colour/tone compressors per bus, compressor before EQ, minimal 2-bus compression (~2 dB, "even that gets squashed to 0.5dB") (SOS Brauer).

No credible source gives a sidechain-HPF value for instrument buses; on bass it would defeat the purpose, on guitar/synth/vocal buses an SC-HPF of ~80-150 Hz is a
common heuristic (not sourced).

---

## 6. Is an "EQ AMOUNT / depth" control a professional feature? - Yes
| product | control | what it does | source |
|---|---|---|---|
| FabFilter Pro-Q 3/4 | **Gain Scale** (output section) | "scale the effect of the gain settings of all curves"; acts on Bell, Shelf and Flat Tilt bands, not HP/LP; useful to automate the overall effect; a 6 dB cut becomes 3 dB at 50 %, 1.5 dB at 25 % (FabFilter staff, forum) | [Pro-Q help: output](https://fabfilter.com/help/pro-q/using/output); [FabFilter forum topic 6784](https://prod.fabfilter.com/forum/topic/6784/does-gain-scale-adjust-the-range-of-dynamic-bands-or-does-it-adjust-input-trim) |
| Plugin Alliance AMEK EQ 250 | **Gain Scale** | scales all five bands by a common factor, 100 % = as set | [AMEK EQ 250 manual](https://manuals.plus/plugin-alliance/amek-eq-250-parametric-equalizer-plugin-manual.pdf) |
| Sound Forge Dynamic Equalizer | **Global Scale** | boost or attenuate the gain values of all bands together | [Boris FX docs](https://cdn.borisfx.com/borisfx/Documentation/soundforge/2026/en/content/proonly/dynamic%20equalizer.htm) |
| iZotope Neutron 4 | **Tone Match** slider (drives Assistant Pre-EQ + Sculptor **Amount**) | amount of static EQ matching and Sculptor processing; Neutron 3 Mix Assistant had an Amount control | [Neutron 4 Assistant docs](https://s3.amazonaws.com/izotopedownloads/docs/neutron4/en/assistant/index.html); [SOS Neutron 3 review](https://www.soundonsound.com/node/4920523) |
| iZotope Dialogue Match / Ozone matching EQ | **Amount** | how much EQ processing is applied | [Dialogue Match EQ docs](https://s3.amazonaws.com/izotopedownloads/docs/dialogue-match/en/eq/index.html) |
| oeksound soothe2 | **Depth** | overall amount of (dynamic) reduction | soothe2 manual |

Pro-Q's Gain Scale is the closest model for Mixalot: proportional scaling of bell/shelf gains, filters untouched, allowing values above and below 100 %.
(Exact percentage range of Pro-Q's slider was not stated on the help page read.)

---

## 7. Synthesis - suggested factory starting points (MY DERIVATION, not a source)
Mild, wide moves chosen inside the overlap of the sources above; every value is a heuristic to be judged by ear and measured against the loudness/spectrum
data in section 0.

| bus | HPF | band 1 | band 2 | band 3 | band 4 | LPF | comp | extras |
|---|---|---|---|---|---|---|---|---|
| BASS | 30 Hz, 12-18 dB/oct | bell +2..+3 dB 100 Hz Q 0.4 (or low shelf) | bell -2 dB 250-400 Hz Q 1 | bell +1.5 dB 1 kHz Q 1 (growl) | shelf -2 dB from 3-4 kHz | off (opt. 5-8 kHz) | 3:1-4:1, att 15 ms, rel 100 ms/auto, 3-5 dB | parallel drive above ~200 Hz (metal) |
| GUITAR (heavy) | 90-100 Hz, 18-24 dB/oct | bell -2..-3 dB 300 Hz Q 1.5 | bell -1.5 dB 3.5 kHz Q 1.5 (vocal space) | bell +1.5 dB 1.5-2 kHz Q 1 | shelf -2 dB from 9 kHz | 12 kHz, 12 dB/oct | off or 2:1, 20-30 ms, auto, 1-2 dB | no saturation |
| GUITAR (clean) | 70-80 Hz | bell -2 dB 200-250 Hz Q 1 | bell -1 dB 2.5-3 kHz | bell +1 dB 5 kHz | shelf +1.5 dB from 8 kHz | off | 2:1, 20 ms, 150 ms, 2-3 dB | light saturation |
| SYNTH (pad/lead) | 150-250 Hz | bell -1.5 dB 250 Hz | bell -1.5 dB 500 Hz wide | bell -1 dB 2.5 kHz | shelf +1 dB from 10 kHz (sides only if M/S) | 12-14 kHz, 24 dB/oct | 2:1, 30 ms, auto, 1-2 dB | optional kick-keyed ducking |
| VOCAL | 90-100 Hz, 18-24 dB/oct | bell -2 dB 250-300 Hz Q 1 | bell -1.5 dB 500-800 Hz Q 1.5 (boxy) | bell +1..+2 dB 3-5 kHz Q 1 | shelf +2..+3 dB from 10-12 kHz | off (opt. 18 kHz) | 3:1-4:1, att 5-10 ms, rel 100-160 ms, 3-6 dB (+ fast peak stage) | de-esser 5-8 kHz split-band, att < 1 ms, rel ~10 ms, look-ahead ~10 ms, 3-6 dB max |

Level targets for a LISTEN-ALL balance, if one is wanted: lead vocal ~3-4.5 LU below the whole mix, bass ~9-10 LU below (De Man et al.; Mastering The Mix); no
source supports numeric targets for guitar or synth buses.

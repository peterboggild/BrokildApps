# Danish on the Brokild panels: the translation manual

Started 2027-01-01 with Angst, Syre and Pocket Dimension. For whoever gives another instrument or effect its Danish side.

**What is Danish:** the panel, its tooltips, its messages and the descriptions of its sounds.
**What stays English:** names of sounds, patches and kits (for now); the names a host shows for automation; the manuals; the product's name.

Words marked **P** were chosen by Peter. They are fixed. The others are in use and can be discussed. *Proposed* ones have not been on a panel yet.

---

## 1. Choose the word by what the control does

Ask in this order:

1. **What does it do here?** Read its tooltip and the engine, not only its name. *CLEAN* can be a noise-free setting, a mode without effects, or a button that empties something.
2. **Is there a Danish word a musician would say?** Use it: RESONANS, STØJ, HALVTONER.
3. **If not, say what is heard or what moves:** GENFÆRD for AFTERIMAGE, OVERLØB for CARRY. An image is good when the English name is one.
4. **Is the English word what Danish musicians say?** Keep it: LFO, MIDI, DRIVE, FEEDBACK, UNISON, SUSTAIN, LEGATO, GATE.
5. **Does the word already stand on this panel for something else?** Then change the less important of the two. Two controls never share a name: in Angst HIT is SLAG, so the beat became TAKT.
6. **Does it fit?** A shorter word is better than smaller type.

## 2. The same English word, different Danish

| English | When it is ... | Danish |
|---|---|---|
| ATTACK | an envelope's first stage | ANSATS |
| | Angst's red button, a fit of panic | ANSLAG **P** |
| | a compressor's reaction | *proposed:* REAKTION |
| DECAY | an envelope falling to its sustain | HENFALD **P** |
| | a room or reverb dying out | EFTERKLANG in text, HENFALD on a knob |
| | a drum's whole length | *proposed:* LÆNGDE |
| RELEASE | a note let go | SLIP |
| | a compressor or limiter letting go | *proposed:* SLIP |
| | a version of a program | udgave |
| HIT | the punch at the start of a note | SLAG **P** |
| BEAT | the song's beat | SLAG; TAKT where SLAG is taken |
| | two tones beating | svævning |
| PITCH | a knob or path with room for it | TONEHØJDE |
| | narrow places, under a wheel | TONE |
| TONE | brightness | *proposed:* KLANG |
| NOTE | what sounds | tone |
| | what is drawn in a clip | node |
| KEY | the key on the keyboard | TANGENT |
| | the song's key | TONEART |
| | a computer key | tast |
| | a sidechain's key input | *proposed:* NØGLE |
| PLAIN / CLEAN / DRY | the bare instrument | RÅ **P** |
| | no dirt | REN |
| | without room or echo | TØR |
| PLACE | where in the stereo picture, or round the head | PLADS |
| | before or after the filter | PLACERING |
| SPACE / ROOM | a reverb | RUM |
| | the space bar | MELLEMRUM |
| LEVEL | any level | NIVEAU |
| VOLUME | the last knob, the player's own | STYRKE **P** |
| VELOCITY | how hard a key is played | KRAFT |
| RISE | a path that goes up | STIG |
| | the time something takes to come | STIGNING |
| DRIVE | the effect, and the amount of it | DRIVE (*et* drive, drivet) |
| DIRT | our own knob for it | SNAVS **P** |
| KEEP | put a sound in the folder | GEM |
| | protect from being changed | BEHOLD |
| CLOSE | a button | LUK |
| | near | NÆR |
| OPEN | a file | ÅBN |
| | an open hi-hat, an open filter | ÅBEN |
| CLEAR | empty a field or a lane | RYD |
| RESET | back to where it began | NULSTIL |
| BEND | the wheel | BØJ, BØJNING |
| | the curve of a path | KRUMNING |
| SCREAM, GROWL | filters | SKRIG **P**, KNURREN |
| LENGTH | time from start to end | LÆNGDE |
| SIZE | a window, a room | STØRRELSE |
| PATCH / SOUND / PRESET | something one can load | LYD |
| | a cable in a patch bay | *proposed:* KABEL |

## 3. The word list

**Peter's own (P):** CUTOFF AFSKÆRING · DECAY HENFALD · ACCENT ACCENT · ENV MOD KONTUR · MORPH OMFORM · DIRT SNAVS · VOLUME STYRKE · ALL OFF SLUK ALT · HINTS TIPS · PLAIN RÅ · CARRY OVERLØB · GRUDGE NAG · BEYOND HINSIDES · AFTERIMAGE GENFÆRD · NOTE LANES NODESPOR · HIT SLAG · MENACE ONDSKAB · FLINCH SPJÆT · CHOKE KVÆL · DISSOCIATE OPLØSNING · INTRUSIVE THOUGHT TVANGSTANKE · ATTACK (button) ANSLAG · LADDER STIGE · SCREAM SKRIG · COMB KAM · THROAT SVÆLG · GLUE LIM · STRANGE SÆRHED · KINSHIP SLÆGT · LAND LANDING · ONE SHOT 1 SKUD · CLING KLYNG · RIFT REVNE

**What his choices show:** exact and physical words before soft ones (AFSKÆRING, HENFALD, not ÅBNING, UDKLANG); short and strong ones (KVÆL, NAG, RÅ); a real Danish noun before an explanation; English kept where it is the musician's word (ACCENT).

**In use on all panels:** RESONANCE RESONANS · LENGTH LÆNGDE · WIDTH BREDDE · WAVE BØLGE · SHAPE FORM · AMOUNT MÆNGDE · FILTER ENV FILTERKONTUR · DETUNE FORSTEMNING · TUNE STEMNING · OCTAVE OKTAV · GLIDE, SLIDE GLID · MODE SPILLEMÅDE · RETRIGGER GENSTART · NOISE STØJ · SINE SINUS · SAW SAVTAK · SQUARE FIRKANT · TRIANGLE TREKANT · PULSE PULS · RANDOM TILFÆLDIG · SYNC SYNK · FREE FRI · TUBE RØR · CLIP KLIP · RECTIFY ENSRET · CRUSH KNUS · ECHO EKKO · GRAIN KORN · BODY KROP · SEED FRØ · WILD VILD · RESTART FORFRA · DISTANCE AFSTAND · ON TIL · OFF FRA · NONE INGEN · NEVER ALDRIG · ALWAYS ALTID · BARS TAKTER · SAVE GEM · DELETE SLET · CLOSE LUK · REPLACE ERSTAT · NEW NY · SETTINGS INDSTILLINGER · SIZE STØRRELSE · WINDOW VINDUE · UNDO FORTRYD · REDO GENTAG · SOUNDS LYDE · YOURS DINE · LANGUAGE SPROG · MORE MERE · MIDI learn MIDI-lær · host musikprogram

`node shared/test/words.js all` prints every word as it stands on the panels now; without `all`, only those that differ between two panels.

**Proposed for the other instruments** (words they share, not chosen yet): INPUT IND · OUTPUT UD · MIX BLANDING · DRY/WET TØR/VÅD · RATE HASTIGHED · DEPTH DYBDE · SPREAD SPREDNING · PAN PANORERING · LOW / HIGH BAS / DISKANT · CEILING LOFT · VOICE(S) STEMME(R) · VOICE MODE STEMMER · MONO, POLY as they are · KEY TRACK FØLG TANGENT · FINE FINSTEMNING · SPLIT DELING · LOAD HENT · RESET NULSTIL · CANCEL FORTRYD VALG · PANIC SLUK ALT · USER DINE · DRIFT DRIV · AGE ALDER · VINTAGE PATINA · CHARACTER KARAKTER · QUALITY KVALITET · OVERSAMPLING OVERSAMPLING · CIRCUIT KREDSLØB · RING MOD RINGMOD · S&H TRINVIS TILFÆLDIG · DRONE DRONE · TAPE BÅND · WOW WOW · SPRING FJEDER · DWELL OPHOLD · HALL SAL · LOOP LØKKE · SPEED FART · POSITION POSITION · SMOOTH BLØD · LIGHT LYS · LIMITER LIMITER · BAND BÅND (TAPE and BAND on one panel: TAPE stays) · MASS MASSE · CHAOS KAOS · GLASS GLAS · ORGAN ORGEL · KICK STORTROMME · SNARE LILLETROMME · HAT HIHAT · TOM TAM · CRASH CRASH · RIDE RIDE · CLAP KLAP

## 4. How the sentences are written

- As a Danish musician talks: short, *du*, present tense. No sales language.
- Not word for word. *"Takes the resonance past where the original stops, until the filter sings by itself"* is *"Fører resonansen længere ud, end originalen går, til filteret synger af sig selv"*.
- Compounds in one word: *filterkontur, sekstendedel, hovedtelefoner*. A control's name inside a compound keeps its capitals and takes a hyphen: *SNAVS-sporet*.
- Other controls are called by their Danish name, as it stands on **this** panel.
- After a colon, a whole sentence begins with a capital; a list or a fragment does not.
- Commas round every subordinate clause.
- Numbers keep the decimal point, as in the host. *st* is *ht*, *oct* is *okt*; %, Hz, ms, dB, cents stay.
- *low* about a pitch is *dyb*, about a level *svag*; *high* is *høj* and *kraftig*. *the line* in the song is *slaget* or *takten*. *partials* are *deltoner*. *squelch* is *svup*.
- Say the same as the English text. If the English is wrong or unclear, correct that first.

## 5. Giving a panel its Danish side

1. `shared/panel-lang.js` does the work: texts are looked up on their way to the screen, the page itself goes on in English, and the host sees nothing. Read its head.
2. Wire it as in Syre: `lang.js` and `da.js` in the CMake binary data and the editor's resource list, the two script tags before the page's own script, `PanelLang.use (S.lang)` before the page is built, ENGLISH / DANSK in the settings (kept with the player's own choices, then the page loads again), `PanelLang.back ()` where a typed value is read and `PanelLang.tr ()` where the field is filled.
3. `node shared/test/words.js new <the panel's data or a list>` prints the words that have no Danish on any panel yet. Choose those by section 1. **Ask Peter about every one in doubt, in a numbered list with a suggestion first.**
4. Write `Source/ui/da.js`: `words` for whole texts, `rules` for composed ones, `blocks` for long ones with markup, `back` for typed ones, `raw` for what is never translated (sound names!).
5. `node shared/test/lang.js <plug-in> [folder]` must end with 0 faults, and with `en` too. It finds texts without Danish, texts too wide and texts on top of each other. Add the plug-in's height and page object at its top.
6. Look at every picture, and read every sentence aloud once.
7. Write what was new into sections 2 and 3 here.

Panels drawn by JUCE itself (the drums, the Mixalots, Legion, Rite of Passage) have no page to translate: they need the same look-up in C++ where the text is drawn. Not built yet.

## 6. Places that have gone wrong

- Positions measured while the page is built: measure `PanelLang.tr (name)`, or Danish tabs run into each other.
- A sound called like a control was translated: put its element in `raw`.
- One English text with two meanings on one panel (CLOSE, BEND): give one of them its own key or its own line in the page.
- A label beside a moving part (Pocket Dimension's LYNLÅS) must fit at every position.

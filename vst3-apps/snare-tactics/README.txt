SNARE TACTICS - the snare drum synthesiser (VST3 + standalone)
================================================================

Build 261219.5. Free. Every snare is synthesised; there are no samples in it.


INSTALL
-------

Copy the folder

    Snare Tactics.vst3

into

    C:\Program Files\Common Files\VST3\

and rescan plug-ins in your DAW. It shows up as an instrument (Brokild,
Snare Tactics). Snare Tactics.exe is the same instrument as a standalone
application: click the HIT pad (the chrome hoop is a rim shot), press space,
R, X or C, or play it from a MIDI keyboard.


WHAT IS IN HERE
---------------

    Snare Tactics.vst3          the plug-in
    Snare Tactics.exe           the standalone application
    Snare-Tactics-Manual.pdf    the manual, 18 pages
    README.txt                  this file


THE CONTROLS
------------

    HEAD       TUNE, DROP, BEND, DECAY, WAVE, SKIN, RING, BODY,
               RESO, BLOOM, OVERTONE, OT TUNE, OT RING, STRETCH, MODES, SIDE, REACH,
               SETTLE, AT
    WIRES      WIRES, SIZZLE, TENSION, AIR, LAG, HOLD
    HIT        STRIKE, STICK, CLAP, SPREAD, CONTACT, SMACK, LENGTH,
               THUMP, LOW, LENGTH
    ERA        GRIT, ROOM, GATE
    ECHO       ECHO, TIME (synced to the host tempo)
    TRANSIENT  ATTACK, SUSTAIN
    DRIVE      ENGINE (IDLE BURN, HYPERDRIVE, RAZOR WING, SUPERNOVA),
               DRIVE, COLOUR
    COMP       COMP, SPEED
    OUT        LEVEL, VELO, KEYS

SIMPLE shows the eighteen controls a basic snare needs, ADVANCED all of them.
It is only a view: switching never changes the sound.

Hover over any control for a one-line explanation. The manual has the rest.

KEYS decides what a MIDI note means:
    FIXED      every note is the snare
    GM KIT     38 snare, 40 rim shot, 37 cross-stick, 39 clap (the default)
    CHROMATIC  the note tunes the head, D1 (38) = TUNE

User patches are saved to  Documents\Brokild patches\Snare Tactics.


PRESETS
-------

45 factory presets in eight banks, plus Init: ACOUSTIC, MACHINES (in the
spirit of the 808, 909, 707, LinnDrum, DMX, SP-1200, MPC60, CR-78 and the
Simmons SDS-V), TECHNO, DUB, INDUSTRIAL, HARDCORE, MODERN and FREDEDRUMS
(Metal Snare, fitted to a recorded metal snare). The machine
names belong to their makers; the snares are synthesised here from scratch.


LICENCE
-------

AGPLv3. The corresponding source for this binary is at

    https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/snare-tactics/plugin

and the full terms are in LICENSE and LICENSING.md at the repository root.

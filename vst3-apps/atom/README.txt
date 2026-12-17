ATOM - the tom-tom synthesiser (VST3 + standalone)
==================================================

Build 261217.4. Free. Every tom is synthesised; there are no samples in it.
Six drums in one instance, from a 10-inch rack tom down to an 18-inch floor
tom.


INSTALL
-------

Copy the folder

    ATom.vst3

into

    C:\Program Files\Common Files\VST3\

and rescan plug-ins in your DAW. It shows up as an instrument (Brokild,
ATom). ATom.exe is the same instrument as a standalone application: press
the six buttons (10" to 18"), click the drum (the hoop is a rim shot), press
1 to 6, space or R, or play it from a MIDI keyboard.


WHAT IS IN HERE
---------------

    ATom.vst3              the plug-in
    ATom.exe               the standalone application
    ATom-Manual.pdf        the manual, 13 pages
    README.txt             this file


THE CONTROLS
------------

    HEAD       TUNE, DROP, BEND, TENSION, OT BEND, DECAY, WAVE, SKIN, RING, BODY
    RESO       RESO, BLOOM, OVERTONE, SPLIT, OT TUNE, SHELL, BUZZ
    KIT        TOM (the six buttons), SPREAD
    HIT        STRIKE, STICK, CONTACT, HIGHS, NOISE
    ERA        GRIT, ROOM, GATE
    ECHO       ECHO, TIME (synced to the host tempo)
    TRANSIENT  ATTACK, SUSTAIN
    DRIVE      ENGINE (IDLE BURN, HYPERDRIVE, RAZOR WING, SUPERNOVA),
               DRIVE, COLOUR
    COMP       COMP, SPEED
    OUT        LEVEL, VELO, KEYS

SIMPLE (top right) shows the fourteen controls a basic tom needs, ADVANCED all
of them. Only the view changes: hidden controls keep their settings. In SIMPLE, a
lamp counts hidden controls changed since the sound was loaded; click it to put
them back (click again to undo).

Hover over any control for a one-line explanation. The manual has the rest.

KEYS decides what a MIDI note means:
    GM KIT     50 48 47 45 43 41 are the six drums, high to low; any other
               note plays TOM (the default)
    FIXED      every note plays TOM
    CHROMATIC  TOM, tuned by the note, A1 (45) at its own pitch

User patches are saved to  Documents\Brokild patches\ATom.

In Beetmachine, ATom is a slot type: one slot is one tom, and its TOM
buttons pick which drum. The kits ROCK TOMS, 808 TOMS and SIMMONS bring
three toms each.


PRESETS
-------

26 factory presets in seven banks, plus Init: ACOUSTIC (studio, rock, jazz,
seventies, concert, floor, mallets, rototoms, a buzzing kit), EIGHTIES
(gated, big room, in the spirit of the Simmons SDS-V, LinnDrum and DMX),
MACHINES (in the spirit of the 808, 909, Syndrum and SP-1200), DUB,
INDUSTRIAL, MODERN and FREDEDRUMS (TAMA SCB: a TAMA Starclassic Bubinga kit,
fitted to recordings of it). The machine and drum names belong to their
makers; the toms are synthesised here from scratch.


LICENCE
-------

AGPLv3. The corresponding source for this binary is at

    https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/atom/plugin

and the full terms are in LICENSE and LICENSING.md at the repository root.

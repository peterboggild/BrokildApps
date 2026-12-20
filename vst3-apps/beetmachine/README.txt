BEETMACHINE - the kit that plays the four drum synthesisers (VST3 + standalone)
===============================================================================

Build 261220.2. Free. Every hit is synthesised; there are no samples in it.


INSTALL
-------

Copy the folder

    Beetmachine.vst3

into

    C:\Program Files\Common Files\VST3\

and rescan plug-ins in your DAW. It shows up as an instrument (Brokild,
Beetmachine). Beetmachine.exe is the same instrument as a standalone
application.

Kickstart, Snare Tactics, Hats Off and ATom are built INTO Beetmachine: you do not
need to install them separately to use it.


WHAT IS IN HERE
---------------

    Beetmachine.vst3          the plug-in
    Beetmachine.exe           the standalone application
    Beetmachine-Manual.pdf    the manual
    README.txt                this file


HOW IT WORKS
------------

Nine slots. Each is empty (and costs nothing) or holds a Kickstart, a Snare
Tactics, a Hats Off or an ATom. Click a slot and that drum's own full panel
opens underneath. By convention the kicks sit in slots 1-2, the snares in 3-4
and the hats and cymbals in 5-8 (the kits with toms put ATom in 2, 4 and 7),
but any slot can hold any drum. An ATom slot is one tom: its six buttons pick
which, from the 10-inch to the 18-inch floor tom.

NOTES     C1 upwards (Ableton's C1 = MIDI 36): slot 1 on C1 ... slot 9 on G#1.
          A project saved on the old C3 row keeps its notes; click C1 to move it.
          GM switches to the General MIDI drum notes. LEARN takes a key.
CHOKE     each slot's CHOKED BY row: a hit on a lit slot silences this one.
          In every kit the closed hat (5) chokes the open hat (6).
OUT       MIX (the stereo mix), OWN (the slot's own output pair), BOTH.
          Stereo is the default; enable the extra outputs in your DAW.
KITS      STUDIO, 808, 909, EIGHTIES, BOOM BAP, TECHNO, DUB, INDUSTRIAL,
          TRAP, LO-FI, DUB SPACE, DNB ROLLER, DNB NEURO, AMEN BREAKS,
          BIG BEAT, DOOM, BLACK METAL, FACTORY, EBM, JAZZ CLUB, IDM,
          DOWNTEMPO, DUB TECHNO, HARD TECHNO, ROCK TOMS, 808 TOMS,
          SIMMONS, FREDEDRUMS, FREDEDRUMS V2. A kit sets the sounds and
          the BWFX rack, never your notes or routing.
BWFX      the Brokild World FX rack on the main mix (FX + SPECTRA, five
          automatable macros). A slot sent to its OWN output goes round it.
STOP      the red emergency stop: every slot fades out at once.

Hover over any control for a one-line explanation. The manual has the rest.


LICENCE
-------

AGPLv3. The corresponding source for this binary is at

    https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/beetmachine/plugin

(the four drums' sources are beside it, in vst3-apps/kickstart,
vst3-apps/snare-tactics, vst3-apps/hats-off and vst3-apps/atom) and the full
terms are in
LICENSE and LICENSING.md at the repository root.

MIXALOT - a mixing suite in five plug-ins (VST3 + standalone)
=============================================================

Build 261225.1 (Loud), 261224.2 (the other four). Free.

Drum and guitar tracks, the group buses and the master, each with a plug-in
that knows what it is on. Press LISTEN and they set themselves up from the
song; press LISTEN ALL on the master and the whole mix gets a starting
balance. Every automatic step can be kept, undone or locked out.


INSTALL
-------

Copy the five folders

    Mixalot Drum.vst3
    Mixalot Guitar.vst3
    Mixalot Bus.vst3
    Mixalot Mix Master.vst3
    Mixalot Loud.vst3

into

    C:\Program Files\Common Files\VST3\

and rescan plug-ins in your DAW. They show up as effects (Brokild,
Mixalot: Drum, Mixalot: Guitar, Mixalot: Bus, Mixalot: Mix Master,
Mixalot: Loud). Each .exe is the same plug-in as a standalone application.


WHAT IS IN HERE
---------------

    Mixalot Drum.vst3     each acoustic drum mic (kick, snare, toms, cymbals,
    Mixalot Drum.exe      room, overheads); the instances share a kit
    Mixalot Guitar.vst3   each guitar or bass track: eight sounds from CLEAN
    Mixalot Guitar.exe    to BASS DISTORTION; the instances can share a rig
    Mixalot Bus.vst3      each group bus: DRUMS, BASS, GUITAR, SYNTH, VOCAL,
    Mixalot Bus.exe       or NEUTRAL for anything else
    Mixalot Mix Master.vst3   the master: LISTEN ALL, the balance, mix files,
    Mixalot Mix Master.exe    the master chain and a true-peak limiter
    Mixalot Loud.vst3     last on the master: Match EQ towards a reference song,
    Mixalot Loud.exe      and a maximiser
    Mixalot-Manual.pdf    the manual
    README.txt            this file


QUICK START
-----------

1. Put Mixalot: Drum on each drum mic, Mixalot: Guitar on each guitar or bass
   track, Mixalot: Bus on each group track and Mixalot: Mix Master on the master.
2. Say what each one is on: the drum, the sound or the bus type on the top
   row of its panel. A plug-in never decides that for you.
3. On a drum track press MASTER, then LISTEN ALL while the song plays: every
   linked drum track sets its own input level and gate.
4. On the master pick a balance (ROCK, POP, METAL, ELECTRONIC, SINGER) and
   press LISTEN ALL while the song plays. Every bus sets itself from the same
   passage, then the master sets the buses' levels against each other.
   UNDO LISTEN ALL puts it all back in one step.
5. SAVE MIX on the master stores every bus in one .mixalot file; LOAD MIX
   in the next song gives the same sound.
6. Mixalot: Loud goes last. OPEN FILE and pick a finished song you like, press
   LEARN and play your own, then turn AMOUNT. For level, start from a preset or
   turn GAIN until GAIN REDUCTION reads 3-4 dB in the loud parts. Leave the
   Mix Master's limiter off: Loud does that work. EXPORT CLEAN does not reach
   Loud: press its BYPASS for stems.

The plug-ins talk to each other inside one host process. Hosts that run each
plug-in in its own sandbox keep them apart.

User presets:  Documents\Brokild patches\Mixalot Drum (Guitar, Bus, Master)


LICENCE
-------

AGPLv3. The corresponding source for these binaries is at

    https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/drumeq/plugin
    https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/bus-strip/plugin
    https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/mix-master/plugin
    https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/mixalot-loud/plugin

and the full terms are in LICENSE and LICENSING.md at the repository root.

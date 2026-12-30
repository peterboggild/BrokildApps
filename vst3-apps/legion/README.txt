LEGION, a vocal effect (VST3 and standalone for Windows)
========================================================

Adds up to four voices to a vocal, each with its own pitch and its own body
size. Build 261230.2. The manual is Legion-Manual.pdf.


INSTALL
-------

Plug-in:     copy the folder  Legion.vst3  into
                 C:\Program Files\Common Files\VST3\
             and let your DAW scan for plug-ins.

Standalone:  Legion.exe  runs where it is. OPEN TAKE or drop a recorded vocal
             on the window, space bar to play, SAVE for the result. With no
             take open it listens to the microphone, which starts muted
             (Options in the title bar).

The builds are not signed, so Windows may ask before it runs them.


THE CONTROLS
------------

Each voice:  ON, M (mute), S (solo, without the lead), PITCH, FINE, FORMANT
             (the size of the body), FOLLOW (how much the body moves with the
             pitch), LEVEL, PAN, DELAY
Shared:      MIX, SINGERS (how different they are), HUMANISE (how much each
             wanders), SIBILANTS (how much s and t they sing), NOISE STAYS
             (the noise of a scream: 0 moves with the note, 100 stays), OUTPUT
DETAIL:      FAST 21 ms, NORMAL 43 ms, BEST 85 ms of delay. Low voices and
             growls need BEST. TOO LOW lights when the setting is too short.
LEVELLER:    TOP, RATIO, LIFT, FLOOR, SPEED
BWFX:        the effects rack, on the added voices (HARMONY) or on everything
             (MASTER)


COMING FROM AN EARLIER BUILD
----------------------------

The sound engine is new in 261230. Projects made with an earlier build open,
but sound different.


LICENCE
-------

AGPLv3, free, as it is and without support. The source for this build is at

    https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/legion/plugin

and the full terms are in LICENSE and LICENSING.md at the repository root.


                                                          Brokild - 2026

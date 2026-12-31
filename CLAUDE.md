# BrokildApps

Many small projects in one repo, served by GitHub Pages at `https://peterboggild.github.io/BrokildApps/`.
A push to `main` deploys the site (a Pages workflow, about two minutes).

**An installable app needs an id of its own**: in its web manifest, `"id": "/BrokildApps/<its folder>/"`. Never `"./"`:
that means the whole site, and Chrome then replaces one installed app by another (it happened to the owner's Snit twice).
Do not change the id, name or address of an app he has installed without telling him. `tools/check-links.js` checks the ids.

## Working on Syn, the music video editor (`vfx-apps/music-video-maker/`)

Read `HANDOVER.md` there first: state, the open problem on the owner's iPhone, his rules, and how to check.

## Working on the VR apps (`vr-apps/`)

**Planet Studio** (a new VR/PC app, not started): the specification and handover is `PLANET-STUDIO-DESIGN.md`.

Read `BROKILD-VR-HANDOVER.md` (the full handover: state, history, controls, open questions) and
`vr-apps/CLAUDE.md` before touching anything there. Together they hold the owner's working rules, how to test
without a headset, how the apps are built, and the mistakes already made once.

The short version of the rules, which the owner set by how he works:

- Reply in Danish, in plain language. He is not a programmer by trade here; explain what a thing does, not how.
- Work on a branch, open a pull request, and **merge only when he says so**. After a merge, check that the Pages
  deploy went through and tell him it is live.
- Tell him when a piece of work is finished (he asked for a notification, not silence).
- Always say what was tested only on a flat screen and what could not be tested in the headset. Nothing here can
  be tested in a headset from a cloud session; he tests on a Quest 3 and reports back.

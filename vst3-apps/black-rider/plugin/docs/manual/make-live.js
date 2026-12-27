#!/usr/bin/env node
/*  Black Rider Live's handbook = the stage part below + Black Rider's own
    manual, so the synth is described in one place only. Writes
    live-manual.html beside this file (not kept in git); print that to
    vst3-apps/black-rider-live/Black-Rider-Live-Manual.pdf. */
"use strict";
const fs = require("fs"), path = require("path");
let s = fs.readFileSync(path.join(__dirname, "manual.html"), "utf8").replace(/\r\n/g, "\n");
const IMG = "../../../../black-rider-live/img/";
const swap = (a, b) => { if (s.split(a).length !== 2) throw new Error("not exactly once: " + a); s = s.replace(a, () => b); };
const sec = (num, title, sub, body) => `<div class="sec">
  <div class="sec-head"><span class="num">${num}</span><h2>${title}</h2><span class="sub">${sub}</span></div>
${body}
</div>
`;
const plate = (f, cap) => `<div class="plate wide"><img src="${IMG}${f}" alt="" style="max-height:88mm"><div class="cap">${cap}</div></div>`;

swap("<title>Black Rider — Owner's Manual</title>", "<title>Black Rider Live — Owner's Manual</title>");
swap("<h1>BLACK&nbsp;RIDER</h1>", "<h1>BLACK&nbsp;RIDER LIVE</h1>");
s = s.replace(/<div class="tag">[\s\S]*?<\/div>/, `<div class="tag">The performer version. The sound is made; now play it.</div>`);
swap(`<div class="shot"><img src="img/panel.jpg" alt="The Black Rider front panel"></div>`, `<div class="shot"><img src="${IMG}perform.jpg" alt="The performance panel"></div>`);
swap("<div><b>BLACK RIDER</b>two VCO &middot; scream / ladder &middot; patch bay &middot; spring &middot; tape &middot; chorus &middot; drive</div>",
     "<div><b>BLACK RIDER LIVE</b>set of eight &middot; X/Y pad &middot; locks &middot; MIDI map &middot; the whole Black Rider behind one switch</div>");

const live = sec("L1", "The panel for the stage", "perform", `
  <p>Black Rider Live is Black Rider with a second, smaller panel. The synth, the 200 seeds and the 12 signature patches are the
  same, and <b>SAVE</b> and <b>LOAD</b> use the same folder, so a patch saved in one opens in the other. Both can be installed,
  and used in the same project.</p>
  ${plate("perform.jpg", "PERFORM &mdash; the set, the controls you play with, and the pad.")}
  <h3>PERFORM and PROGRAM</h3>
  <p><b>PERFORM</b> is the small panel. <b>PROGRAM</b> shows the full Black Rider panel with the patch bay, which chapters 01 to 12
  describe. The locks, the set and the pad carry over.</p>
  <h3>The set</h3>
  <p>Eight patches, kept in the project. <b>Right-click</b> a slot to store the sound you have. <b>Click</b> it to bring all of it
  back. A pad on the keyboard, Program Change 1 to 8, or the control called <b>SET</b> in the DAW does the same.</p>
  <h3>The pad</h3>
  <p>X and Y each move one or two controls. Choose them under the pad. The two handles on each line set the range; cross them to
  turn it round. When you let go the sound stays where it is, or springs back: that is a switch beside the pad. What the pad moves
  is saved with a patch.</p>`)
+ sec("L2", "Locks", "no accidents", `
  <p><b>LOCK</b> freezes the controls of both panels. <b>Right-click</b> the ones you need to open them, and right-click again to
  shut them. <b>PANIC</b>, the PERFORM / PROGRAM switch and a few view buttons always work.</p>
  ${plate("locked.jpg", "Locked, with six things opened: cutoff, peak, LFO rate, LFO to cutoff, the pad and the set.")}
  <p>Locks are for the mouse and the finger. Keyboard knobs and automation still move a locked control. The locks are saved with
  the project.</p>
  <h3>PANIC</h3>
  <p>Stops every note, clears the echo and the spring, and brings the mod wheel, the bend, the pressure and the pedal home.</p>
  <div class="callout"><b>A vibrato that will not go away?</b> The factory patches let the mod wheel bring in vibrato. If the wheel is not
  quite down you hear it, and the LFO field says <b>WHEEL UP</b>. Bring the wheel down, or turn the WHEEL knob to zero to
  disconnect it.</div>`)
+ sec("L3", "The knobs on your keyboard", "midi", `
  <h3>In Ableton Live's own MIDI map</h3>
  <p>Live shows a plug-in's controls on the device by itself only when there are 64 or fewer. Black Rider Live offers 62, the stage
  controls first. The rest are on the PROGRAM panel, and can be mapped inside the plug-in.</p>
  <p><b>1.</b> Unfold the device with the small triangle in its title bar. <b>2.</b> Press Ctrl+M, click a slider, turn a knob on the
  keyboard, press Ctrl+M again. <b>3.</b> In Live's Link/Tempo/MIDI settings, set Takeover Mode to Pick-Up, so a knob does not jump
  after a change of patch.</p>
  <h3>In the plug-in</h3>
  <p>Press <b>MIDI</b>, click a control, turn a knob. The map is remembered for every new Black Rider Live. A knob waits until it
  passes the value the sound has, unless you switch that off. If the display stays dark when you turn a knob, Live is keeping the
  knob to itself: arm the track, or use the first way.</p>
  ${plate("midi.jpg", "The MIDI map, with the filter drive waiting for a knob.")}
  <h3>If something goes wrong</h3>
  <p>The panel runs apart from the sound. If it stops answering it is opened again while you play on. A fault in the sound is muted
  and the sound rebuilt. No plug-in can promise never to crash, so for a concert, keep a recorded copy of the parts you cannot do
  without.</p>`);
swap("<!-- ═══════════════════ 1 · THE IDEA ═══════════════════ -->", live + "<!-- 1 · THE IDEA -->");
swap("its own MIDI learn (right-click) reaches the knobs.", "its own MIDI map reaches the rest.");
fs.writeFileSync(path.join(__dirname, "live-manual.html"), s);
console.log("live-manual.html written");

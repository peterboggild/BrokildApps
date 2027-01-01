/*  Every slider of the page that can be seen, taken with a real mouse and drawn along: the ones that stay where they were.
    A page that stops the mouse for its own knobs easily stops it for its sliders too; setting .value does not show that. */
'use strict';
module.exports = async (p, within) => {
  const list = await p.evaluate(w => [...document.querySelectorAll(w + ' input[type=range]')].filter(e => e.offsetParent && ! e.disabled).map((e, i) => { e.dataset.slideTest = i; const r = e.getBoundingClientRect(); return [i, r.left, r.top + r.height / 2, r.width, +e.value, +e.min, +e.max]; }).filter(r => r[3] > 20 && r[2] < innerHeight), within);
  const stuck = [];
  for (const [i, x, y, w, v, lo, hi] of list) {
    const f = (v - lo) / (hi - lo || 1), to = x + w * (f > .5 ? .2 : .8);
    await p.mouse.move(x + 7 + f * (w - 14), y); await p.mouse.down(); await p.mouse.move((x + to) / 2 + w / 4, y, { steps: 3 }); await p.mouse.move(to, y, { steps: 3 }); await p.mouse.up(); await new Promise(r => setTimeout(r, 60));
    const now = await p.evaluate(i => { const e = document.querySelector('[data-slide-test="' + i + '"]'); return e && +e.value; }, i);
    if (now !== null && Math.abs(now - v) < 1e-6) stuck.push(i);
  }
  return { seen: list.length, stuck: stuck.length };
};

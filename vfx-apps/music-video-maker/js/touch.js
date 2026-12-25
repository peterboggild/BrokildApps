/* The page itself stands still under the fingers: it never zooms or slides, only what is on it does. An iPhone would otherwise zoom it at two quick
   taps or a pinch on the panel (and the timeline, which takes the fingers for itself, leaves no way back), slide it sideways, or go a page back. */
const CANVAS = '#line,#screen,.keylane,#speed,#whole', EDGE = 28, OWN = 'input[type=range],textarea';

/* Is there something here that can be scrolled this way? */
export function rolls(n, sideways) {
  for (; n && n !== document.body; n = n.parentElement) {
    const s = getComputedStyle(n); if (sideways ? n.scrollWidth > n.clientWidth + 1 && /auto|scroll/.test(s.overflowX) : n.scrollHeight > n.clientHeight + 1 && /auto|scroll/.test(s.overflowY)) return true;
  }
  return false;
}
export function standStill() {
  let from = null, may = null; const on = (n, f) => document.addEventListener(n, f, { passive: false }), stop = (e) => { if (e.cancelable) e.preventDefault(); };
  on('touchstart', (e) => {
    const t = e.touches[0]; if (e.touches.length === 1) { from = [t.clientX, t.clientY]; may = null; }
    // from the very edge a swipe means "back" to the browser; on the picture and in the lanes it is ours
    if ((t.clientX < EDGE || t.clientX > innerWidth - EDGE) && e.target.closest && e.target.closest(CANVAS) && !e.target.closest('button')) stop(e);
  });
  on('touchmove', (e) => {
    if (e.touches.length > 1) { stop(e); return; }
    if (!from || (e.target.closest && e.target.closest(OWN))) return;
    if (may === null) { const t = e.touches[0], x = Math.abs(t.clientX - from[0]), y = Math.abs(t.clientY - from[1]); if (!x && !y) return; may = rolls(e.target, x > y); }
    if (!may) stop(e);
  });
  // A tap there is answered at once, and the panel may move under the finger. The click the browser sends after it would land on whatever lies there by then.
  on('touchend', (e) => { if (!e.target.closest || !e.target.closest(CANVAS) || e.target.closest('button')) return; stop(e); const t = document.activeElement; if (t && t.matches('input,textarea')) t.blur(); });
  document.addEventListener('wheel', (e) => { if (e.ctrlKey || e.metaKey) stop(e); }, { passive: false }); // the browser never zooms the page
  for (const n of ['gesturestart', 'gesturechange']) on(n, stop); // Safari's own pinch
  // the keyboard pushes the page up, and does not always let it down again
  const home = () => { if (scrollX || scrollY) scrollTo(0, 0); };
  document.addEventListener('focusout', () => setTimeout(() => { if (!document.activeElement || !document.activeElement.matches('input,textarea')) home(); }, 60));
}

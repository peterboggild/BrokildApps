// The page stands still under the fingers, as Syn's does (owner, entry 1132): it never zooms, slides sideways, or goes a page back by a
// stray swipe; only what is on it moves. (An iPhone zooms at a pinch or two quick taps, and takes a swipe from the edge as "back".)
const EDGE = 28, OWN = 'input[type=range],input[type=text],input[type=email],input[type=password],input[type=number],textarea,select', PRESS = 'button,a,label,' + OWN;
/** is there something here that can be scrolled this way? The page itself, up and down, only when no window lies over it */
function rolls(n, sideways) {
  const over = n.closest?.('dialog');
  for (; n && n !== document.body && n !== over; n = n.parentElement) { const s = getComputedStyle(n); if (sideways ? n.scrollWidth > n.clientWidth + 1 && /auto|scroll/.test(s.overflowX) : n.scrollHeight > n.clientHeight + 1 && /auto|scroll/.test(s.overflowY)) return true; }
  return !sideways && !over && document.documentElement.scrollHeight > innerHeight + 1;
}
/** `held()`: a song is on the page, so a touch at the very edge is never the browser's */
export function standStill(held) {
  let from = null, may = null; const on = (n, f) => document.addEventListener(n, f, { passive: false }), stop = e => { if (e.cancelable) e.preventDefault(); };
  on('touchstart', e => { const t = e.touches[0]; if (e.touches.length === 1) { from = [t.clientX, t.clientY]; may = null; } if (held() && (t.clientX < EDGE || t.clientX > innerWidth - EDGE) && !e.target.closest?.(PRESS)) stop(e); });
  on('touchmove', e => {
    if (e.touches.length > 1) return stop(e); if (!from || e.target.closest?.(OWN)) return;
    if (may === null) { const t = e.touches[0], x = Math.abs(t.clientX - from[0]), y = Math.abs(t.clientY - from[1]); if (!x && !y) return; may = rolls(e.target, x > y); }
    if (!may) stop(e);
  });
  document.addEventListener('wheel', e => { if (e.ctrlKey || e.metaKey) stop(e); }, { passive: false }); for (const n of ['gesturestart', 'gesturechange']) on(n, stop);      // (a trackpad's pinch; Safari's own)
}

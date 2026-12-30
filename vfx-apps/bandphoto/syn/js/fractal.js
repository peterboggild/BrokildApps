/* Bandphoto's own stand-in for Syn's fractal.js, of which effects.js wants a few names for settings that change over time
   or follow the music. Nothing moves in a photo, so here they do nothing. (The other files in this folder are plain copies.) */
export const SOURCES = [];
export const baseOf = (e, id) => (id === 'strength' || id === 'amount' ? e[id] : e.p[id]);
export function setBase(e, id, v) { if (id === 'strength' || id === 'amount') e[id] = v; else e.p[id] = v; }
export const keyed = () => 0;
export const valueAt = (e, id) => baseOf(e, id);
export const cleanMoves = (m) => m;

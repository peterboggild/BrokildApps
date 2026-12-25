// Øv: small things both pages use: building elements, windows over the page, words for times and sizes, what is said at the bottom.
export const $ = q => document.querySelector(q);
export const h = (tag, p = {}, ...kids) => {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(p ?? {})) {
    if (v == null || v === false) continue;
    if (k.startsWith('on')) e.addEventListener(k.slice(2), v); else if (k === 'class') e.className = v; else if (k === 'style') e.style.cssText = v;
    else if (k in e && typeof v !== 'string') e[k] = v; else e.setAttribute(k, v === true ? '' : v);
  }
  e.append(...kids.flat(9).filter(x => x != null && x !== false)); return e;
};
export const mmss = s => `${Math.floor(s / 60)}:${String(Math.floor(s % 60)).padStart(2, '0')}`;
export const size = b => b > 1e9 ? (b / 1e9).toFixed(1) + ' GB' : Math.max(1, Math.round(b / 1e6)) + ' MB';
export const secs = x => x.frames / x.rate;
export const plural = (n, w) => `${n} ${w}${n === 1 ? '' : 's'}`;
export const coarse = () => matchMedia('(pointer:coarse)').matches;
export const here = () => coarse() ? 'phone' : 'computer';

let saysT = 0;
export function say(t, stay) { const e = $('#says'), over = [...document.querySelectorAll('dialog[open]')].at(-1) ?? document.body; if (e.parentNode !== over) over.append(e); e.textContent = t;      // (in the window that is open, or it would lie behind it)
  e.classList.toggle('on', !!t); clearTimeout(saysT); if (t && !stay) saysT = setTimeout(() => e.classList.remove('on'), 5000); }

export function sheet(title, body, foot) {
  const close = () => { const s = d.querySelector('#says'); if (s) document.body.append(s); d.close(); d.remove(); };
  const d = h('dialog', { class: 'sheet', 'aria-label': title, onclick: e => { if (e.target === d) close(); }, oncancel: e => { e.preventDefault(); close(); } },
    h('div', { class: 'in' }, h('header', {}, h('h2', {}, title), h('button', { class: 'round', 'aria-label': 'Close', onclick: close }, '×')), h('div', { class: 'body' }, body), foot && h('footer', {}, foot)));
  document.body.append(d); d.showModal(); d.shut = close; if ($('#says')?.classList.contains('on')) d.append($('#says')); return d;
}
/** `items`: [label, what it does, warn] */
export const menu = (title, items) => { const d = sheet(title, items.filter(Boolean).map(([label, act, warn]) => h('button', { class: 'item' + (warn ? ' warn' : ''), onclick: () => { d.shut(); act(); } }, label))); };
export const sure = (title, text, yes) => new Promise(ok => {
  const d = sheet(title, h('p', {}, text), [h('button', { onclick: () => { d.shut(); ok(false); } }, 'Cancel'), h('button', { class: 'go warn', onclick: () => { d.shut(); ok(true); } }, yes)]);
  d.addEventListener('close', () => ok(false));
});
export const ask = (title, label, value = '', yes = 'OK', type = 'text', other = null) => new Promise(ok => {
  const i = h('input', { type: type === 'code' ? 'text' : type, inputmode: type === 'code' ? 'numeric' : null, autocomplete: { password: 'current-password', email: 'email', code: 'one-time-code' }[type] ?? 'off', 'aria-label': label }), go = () => { if (!i.value.trim()) return i.focus(); ok(i.value.trim()); d.shut(); };
  i.value = value; i.addEventListener('keydown', e => { if (e.key === 'Enter') { e.preventDefault(); go(); } });       // (else the key goes on to the button that opened this, and opens it again)
  const d = sheet(title, h('label', { class: 'field' }, h('span', {}, label), i), [other ? h('button', { class: 'other', onclick: () => { ok(other[1]); d.shut(); } }, other[0]) : h('button', { onclick: () => d.shut() }, 'Cancel'), h('button', { class: 'go', onclick: go }, yes)]);
  d.addEventListener('close', () => ok(null)); i.focus(); i.select();
});

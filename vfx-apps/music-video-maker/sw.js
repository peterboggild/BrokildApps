/* Keeps the app working without internet. The network comes first, asked whether anything is newer (the browser's own memory of a file may be ten minutes old), so a new version arrives by itself; the kept copy is
   used only when there is no answer. The other apps on this address have their own caches: leave them alone. */
const CACHE = 'video-editor-files', FILES = [
  './',
  'style.css',
  'manifest.webmanifest',
  'icon-32.png',
  'icon-180.png',
  'icon-192.png',
  'icon-512.png',
  'js/app.js',
  'js/beat.js',
  'js/compositor.js',
  'js/effects.js',
  'js/effects-cinema.js',
  'js/effects-film.js',
  'js/effects-dark.js',
  'js/effects-drawn.js',
  'js/effects-blow.js',
  'js/area.js',
  'js/example.js',
  'js/fractal.js',
  'js/help.js',
  'js/key-view.js',
  'js/layers.js',
  'js/media.js',
  'js/player.js',
  'js/project.js',
  'js/sound.js',
  'js/speed.js',
  'js/speed-view.js',
  'js/touch.js',
  'js/time-view.js',
  'js/native.js',
  'js/slowmo.js',
  'js/render.js',
  'js/storage.js',
  'js/timeline-view.js',
  'js/timeline.js',
  'combos.jpg',
  'fractals.jpg',
  'vendor/fractal/evaluator.js',
  'vendor/fractal/formulas.js',
  'vendor/fractal/palettes.js',
  'vendor/fractal/schema.js',
  'vendor/mediabunny.min.js'
];
self.addEventListener('install', (e) => e.waitUntil(caches.open(CACHE).then((c) => c.addAll(FILES)).then(() => self.skipWaiting())));
self.addEventListener('activate', (e) => e.waitUntil(self.clients.claim()));
self.addEventListener('fetch', (e) => {
  const u = new URL(e.request.url);
  if (e.request.method !== 'GET' || !u.href.startsWith(self.registration.scope)) return;
  e.respondWith((async () => {
    const c = await caches.open(CACHE);
    try { const r = await fetch(e.request, { cache: 'no-cache' }); if (r.ok && r.status === 200 && !u.search) e.waitUntil(c.put(e.request, r.clone())); return r; } catch (err) { const r = await c.match(e.request, { ignoreSearch: true }); if (r) return r; throw err; }
  })());
});

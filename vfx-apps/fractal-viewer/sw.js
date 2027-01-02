/* Keeps the app for use without a network: the network first, the copy when there is none. */
const NAME = 'fractalviewer-21';
const FILES = ['./', 'index.html', 'style.css', 'manifest.webmanifest', 'js/app.js', 'js/engine.js', 'js/movie.js', 'js/effects-more.js', 'js/shapes-more.js', 'js/film.js', 'js/native.js', 'js/sky.js', 'syn/vendor/mediabunny.min.js', 'icon-180.png', 'shapes.jpg', 'syn/combos.jpg',
  ...['fractal', 'effects', 'effects-dark', 'effects-drawn', 'effects-cinema', 'effects-film', 'effects-blow', 'area', 'compositor', 'timeline', 'layers', 'speed'].map((n) => `syn/js/${n}.js`),
  ...['formulas', 'palettes', 'schema', 'evaluator'].map((n) => `syn/vendor/fractal/${n}.js`)];
self.addEventListener('install', (e) => e.waitUntil(caches.open(NAME).then((c) => c.addAll(FILES)).then(() => self.skipWaiting())));
self.addEventListener('activate', (e) => e.waitUntil(caches.keys().then((k) => Promise.all(k.filter((n) => n.startsWith('fractalviewer-') && n !== NAME).map((n) => caches.delete(n)))).then(() => self.clients.claim())));
self.addEventListener('fetch', (e) => {
  if (e.request.method !== 'GET') return;
  e.respondWith(fetch(e.request).then((r) => { if (r.ok) { const c = r.clone(); caches.open(NAME).then((x) => x.put(e.request, c)); } return r; }).catch(() => caches.match(e.request, { ignoreSearch: true })));
});

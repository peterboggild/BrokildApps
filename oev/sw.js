// Øv without internet: the app itself is kept here (the songs are in IndexedDB, store.js). Network first, so updates arrive;
// after 2.5 seconds without an answer (a rehearsal room with one bar of signal) the kept copy.
const CACHE = 'oev-1', FILES = ['./', './index.html', './app.css', './app.js', './engine.js', './store.js', './bars.js', './cloud.js', './play.js', './ui.js', './guard.js', './schemes.js', './worker.js', './mp3.wasm', './manifest.webmanifest', './icon-180.png', './icon-192.png', './icon-512.png'];
self.addEventListener('install', e => e.waitUntil(caches.open(CACHE).then(c => c.addAll(FILES)).then(() => self.skipWaiting())));
self.addEventListener('activate', e => e.waitUntil(caches.keys().then(ks => Promise.all(ks.filter(k => /^o(e?)v-/.test(k) && k !== CACHE).map(k => caches.delete(k)))).then(() => self.clients.claim())));
self.addEventListener('fetch', e => {
  const u = new URL(e.request.url); if (e.request.method !== 'GET' || u.origin !== location.origin) return;
  const kept = () => caches.match(e.request, { ignoreSearch: true });
  const net = fetch(e.request).then(r => { if (r.ok) { const copy = r.clone(); caches.open(CACHE).then(c => c.put(u.origin + u.pathname, copy)); } return r; });
  e.respondWith(Promise.race([net, new Promise(ok => setTimeout(ok, 2500))]).then(r => r ?? kept()).then(r => r ?? net).catch(() => kept()));
});

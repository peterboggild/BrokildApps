/* Keeps the app for use without a network: the network first, the copy when there is none. */
const NAME = 'skud-3';
const FILES = ['./', 'index.html', 'style.css', 'manifest.webmanifest', 'icon-32.png', 'icon-180.png', 'icon-192.png',
  ...['app', 'engine', 'recipe', 'tools', 'doom', 'heal', 'png16', 'tiff'].map((n) => `js/${n}.js`),
  ...['effects', 'effects-dark', 'effects-drawn', 'effects-cinema', 'effects-film', 'effects-blow', 'area', 'fractal'].map((n) => `syn/js/${n}.js`)];
self.addEventListener('install', (e) => e.waitUntil(caches.open(NAME).then((c) => c.addAll(FILES)).then(() => self.skipWaiting())));
self.addEventListener('activate', (e) => e.waitUntil(caches.keys().then((k) => Promise.all(k.filter((n) => n.startsWith('skud-') && n !== NAME).map((n) => caches.delete(n)))).then(() => self.clients.claim())));
self.addEventListener('fetch', (e) => {
  if (e.request.method !== 'GET') return;
  e.respondWith(fetch(e.request).then((r) => { if (r.ok) { const c = r.clone(); caches.open(NAME).then((x) => x.put(e.request, c)); } return r; }).catch(() => caches.match(e.request, { ignoreSearch: true })));
});

// Tidesnip is now Snit, at ../snit/. This takes away the old offline copy, so an installed Tidesnip is sent on too.
self.addEventListener('install', () => self.skipWaiting());
self.addEventListener('activate', e => e.waitUntil((async () => {
  for (const k of await caches.keys()) if (k.startsWith('tidesnip')) await caches.delete(k);
  await self.registration.unregister();
  for (const c of await self.clients.matchAll({ type: 'window' })) c.navigate('../snit/index.html').catch(() => {});
})()));

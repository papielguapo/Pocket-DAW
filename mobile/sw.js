const name='pocket-daw-simple-28';
const list=['./','./index.html','./binjgb.js','./binjgb.wasm','./pocket-daw.gb','./mobile.js','./icon192.png','./icon512.png','./app.webmanifest','./binjgb-LICENSE.txt'];
self.addEventListener('install',e=>e.waitUntil(caches.open(name).then(c=>c.addAll(list)).then(()=>self.skipWaiting())));
self.addEventListener('activate',e=>e.waitUntil(caches.keys().then(keys=>Promise.all(keys.filter(k=>k.startsWith('pocket-daw-')&&k!==name).map(k=>caches.delete(k)))).then(()=>self.clients.claim())));
self.addEventListener('fetch',e=>{if(e.request.method==='GET'&&e.request.url.startsWith(self.registration.scope))e.respondWith(caches.open(name).then(c=>c.match(e.request)).then(r=>r||fetch(e.request)))});

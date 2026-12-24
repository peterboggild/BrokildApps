/* Random edits and presses on Play in WebKit, Safari's relative, where faults show that Chrome never has. Says where Play got stuck.
     node scripts/check-webkit.cjs [film files…]      SECS=40 SEED=5 may be set; the same seed gives the same edits
   Needs, on Ubuntu: apt-get install -y --no-install-recommends webkit2gtk-driver xvfb dbus-x11 ffmpeg \
     gstreamer1.0-libav gstreamer1.0-plugins-good gstreamer1.0-plugins-bad gstreamer1.0-gl
   There is no sound card there, so the audio clock is replaced: sound itself is not checked. */
const http = require('http'), fs = require('fs'), path = require('path'), os = require('os'), { spawn, execFileSync } = require('child_process'), root = path.join(__dirname, '..'), port = 4400 + process.pid % 1000, files = process.argv.slice(2), T = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.webmanifest': 'application/json', '.svg': 'image/svg+xml' };
if (!files.length) { // like an iPhone's: HEVC, ten bits, HDR; and one plain
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'webkit-')), make = (n, ...a) => { const f = path.join(dir, n); execFileSync('ffmpeg', ['-v', 'error', '-y', '-f', 'lavfi', '-i', 'testsrc2=s=1920x1080:r=30:d=6', ...a, f]); files.push(f); };
  make('hevc.mov', '-c:v', 'libx265', '-preset', 'ultrafast', '-x265-params', 'log-level=none:keyint=30:bframes=3:colorprim=bt2020:transfer=arib-std-b67:colormatrix=bt2020nc', '-pix_fmt', 'yuv420p10le', '-tag:v', 'hvc1');
  make('plain.mov', '-c:v', 'libx264', '-preset', 'fast', '-g', '30', '-bf', '2', '-pix_fmt', 'yuv420p');
}
const s = http.createServer((q, r) => { const u = q.url.split('?')[0], f = u.startsWith('/mov/') ? files.find((x) => path.basename(x) === u.slice(5)) : path.join(root, u.replace(/\/$/, '/index.html')); if (!f || !fs.existsSync(f)) { r.statusCode = 404; return r.end(); } r.setHeader('content-type', T[path.extname(f)] || 'video/quicktime'); r.end(fs.readFileSync(f)); }).listen(0);
const X = spawn('Xvfb', [':' + port, '-screen', '0', '1000x900x24'], { stdio: 'ignore' });
const D = spawn('dbus-run-session', ['WebKitWebDriver', '--port=' + port], { stdio: ['ignore', 'ignore', process.env.V ? 'inherit' : 'ignore'], detached: true, env: { ...process.env, DISPLAY: ':' + port, LIBGL_ALWAYS_SOFTWARE: '1', http_proxy: '', https_proxy: '', no_proxy: '*' } });
const call = (m, p, b) => new Promise((ok, no) => { const q = http.request({ port, host: '127.0.0.1', method: m, path: p, headers: { 'content-type': 'application/json' } }, (r) => { let t = ''; r.on('data', (d) => { t += d; }); r.on('end', () => { const v = JSON.parse(t).value; r.statusCode === 200 ? ok(v) : no(new Error(JSON.stringify(v).slice(0, 600))); }); }); q.on('error', no); q.end(b ? JSON.stringify(b) : undefined); });
let bad = 1;
const wait = (n) => new Promise((r) => setTimeout(r, n));
(async () => {
  await wait(1500);
  for (const f of [files[0]]) {
    const v = await call('POST', '/session', { capabilities: { alwaysMatch: { 'webkitgtk:browserOptions': { binary: '/usr/lib/x86_64-linux-gnu/webkit2gtk-4.1/MiniBrowser', args: ['--automation'] } } } }), id = '/session/' + v.sessionId;
    await call('POST', id + '/timeouts', { script: 100000 });
    await call('POST', id + '/url', { url: `http://localhost:${s.address().port}/` });
    const r = await call('POST', id + '/execute/async', { args: [files.map((x) => path.basename(x)), +process.env.SECS || 40, +process.env.SEED || 5], script: 'window.FAKECLOCK = true;' + fs.readFileSync(__dirname + '/stress-in-page.js', 'utf8') }).catch((e) => String(e));
    console.log(JSON.stringify(r, null, 1)); if (r.plays && !r.stuck.length) { bad = 0; console.log('ok  Play never got stuck'); } else console.log('FAILED'); await call('DELETE', id).catch(() => {});
  }
})().catch((e) => console.log('ERR', e.message)).finally(() => { try { process.kill(-D.pid); } catch {} X.kill(); s.close(); process.exit(bad); });

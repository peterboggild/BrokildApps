// Screenshooter: press the hotkey, drag a rectangle, paste.
const {
  app, BrowserWindow, globalShortcut, desktopCapturer, screen,
  clipboard, ClipboardItem, Tray, Menu, nativeImage, ipcMain,
} = require('electron');
const path = require('path');
const fs = require('fs');
const { spawn } = require('child_process');

const SELFTEST = process.argv.includes('--selftest');
const OUTDIR = (process.argv.find(a => a.startsWith('--out=')) || '').slice(6);

if (!SELFTEST && !app.requestSingleInstanceLock()) { app.quit(); }

const DRAWTEST = process.argv.includes('--draw');

// Two keys: one copies the area at once, the other opens it in a window to
// draw arrows and freehand lines on first.
const HOTKEYS = ['Alt+Shift+S', 'Ctrl+Shift+Alt+S', 'PrintScreen'];
const DRAWKEYS = ['Ctrl+Alt+S', 'Ctrl+Shift+Alt+S', 'Off'];
const settingsFile = () => path.join(app.getPath('userData'), 'settings.json');
let settings = { hotkey: HOTKEYS[0], drawKey: DRAWKEYS[0], firstRun: true };

function loadSettings() {
  try { settings = Object.assign(settings, JSON.parse(fs.readFileSync(settingsFile(), 'utf8'))); } catch (e) {}
}
function saveSettings() {
  try { fs.mkdirSync(path.dirname(settingsFile()), { recursive: true }); fs.writeFileSync(settingsFile(), JSON.stringify(settings, null, 2)); } catch (e) {}
}

// ---------------------------------------------------------------- overlays
// One hidden window per display, made in advance so the hotkey only has to
// grab the screen and show them.
let overlays = new Map();   // display id (string) -> { win, display, image, ready }
let active = false;
let pendingReady = 0;
let tShow = 0;

function makeOverlays() {
  for (const o of overlays.values()) o.win.destroy();
  overlays = new Map();
  for (const d of screen.getAllDisplays()) {
    const b = d.bounds;
    const win = new BrowserWindow({
      x: b.x, y: b.y, width: b.width, height: b.height,
      show: false, frame: false, resizable: false, movable: false,
      minimizable: false, maximizable: false, fullscreenable: false,
      skipTaskbar: true, alwaysOnTop: true, hasShadow: false,
      enableLargerThanScreen: true, backgroundColor: '#000000',
      paintWhenInitiallyHidden: true,
      webPreferences: { preload: path.join(__dirname, 'preload.js'), backgroundThrottling: false, spellcheck: false },
    });
    win.setAlwaysOnTop(true, 'screen-saver');
    win.setMenu(null);
    win.loadFile(path.join(__dirname, 'overlay.html'), { query: { id: String(d.id) } });
    overlays.set(String(d.id), { win, display: d, image: null });
  }
}

let mode = 'copy';   // 'copy' or 'draw'

async function capture(how) {
  if (active) return;
  active = true;
  mode = how === 'draw' ? 'draw' : 'copy';
  const t0 = Date.now();
  try {
    const displays = screen.getAllDisplays();
    const images = (await grabFast(displays)) || (await grabElectron(displays));
    const t1 = Date.now();
    pendingReady = 0;
    displays.forEach((d, i) => {
      const o = overlays.get(String(d.id));
      if (!o || !images[i]) return;
      o.image = images[i];
      o.display = d;
      pendingReady++;
      o.win.webContents.send('show', { src: 'data:image/jpeg;base64,' + o.image.toJPEG(92).toString('base64'), scale: d.scaleFactor });
    });
    tShow = Date.now();
    if (SELFTEST) console.log(`grab ${t1 - t0} ms (${lastGrabWay}), encode ${tShow - t1} ms`);
    if (!pendingReady) finish();
  } catch (e) {
    log('capture failed: ' + (e && e.stack || e));
    finish();
  }
}

// ---------------------------------------------------------------- grabbing
// The fast way: a PowerShell helper kept idle in the background copies the
// whole desktop with BitBlt (~50 ms). Electron's own desktopCapturer takes
// ~450 ms, so it is only the fallback.
let grabber = null, grabWaiter = null, grabFails = 0, lastGrabWay = '';
let gHdr = Buffer.alloc(16), gHn = 0, gBody = null, gBn = 0;

function startGrabber() {
  if (grabber || grabFails > 3) return;
  const ps = path.join(process.env.SystemRoot || 'C:\\Windows', 'System32', 'WindowsPowerShell', 'v1.0', 'powershell.exe');
  const p = spawn(ps, ['-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-File', path.join(__dirname, 'grab.ps1')],
    { stdio: ['pipe', 'pipe', 'pipe'], windowsHide: true });
  grabber = p;
  gHn = 0; gBody = null;
  p.stdout.on('data', (c) => {
    let i = 0;
    while (i < c.length) {
      if (gHn < 16) {
        const k = Math.min(16 - gHn, c.length - i); c.copy(gHdr, gHn, i, i + k); gHn += k; i += k;
        if (gHn === 16) { gBody = Buffer.allocUnsafe(gHdr.readInt32LE(8) * gHdr.readInt32LE(12) * 4); gBn = 0; }
        continue;
      }
      const k = Math.min(gBody.length - gBn, c.length - i); c.copy(gBody, gBn, i, i + k); gBn += k; i += k;
      if (gBn === gBody.length) {
        gHn = 0;
        const w = grabWaiter; grabWaiter = null;
        if (w) w({ x: gHdr.readInt32LE(0), y: gHdr.readInt32LE(4), w: gHdr.readInt32LE(8), h: gHdr.readInt32LE(12), buf: gBody });
      }
    }
  });
  p.stderr.on('data', (d) => log('grabber: ' + d));
  p.on('exit', (code) => {
    if (grabber === p) grabber = null;
    if (grabWaiter) { const w = grabWaiter; grabWaiter = null; w(null); }
    if (!quitting) { grabFails++; log('grabber exited ' + code); setTimeout(startGrabber, 1000); }
  });
}

function grabFast(displays) {
  if (!grabber) return Promise.resolve(null);
  return new Promise((resolve) => {
    const timer = setTimeout(() => { if (grabWaiter) { grabWaiter = null; resolve(null); } }, 1500);
    grabWaiter = (g) => {
      clearTimeout(timer);
      if (!g) return resolve(null);
      const full = nativeImage.createFromBitmap(g.buf, { width: g.w, height: g.h });
      lastGrabWay = 'bitblt';
      resolve(displays.map((d) => {
        const r = screen.dipToScreenRect(null, d.bounds);
        return full.crop({ x: r.x - g.x, y: r.y - g.y, width: r.width, height: r.height });
      }));
    };
    grabber.stdin.write('g\n');
  });
}

async function grabElectron(displays) {
  let mw = 0, mh = 0;
  for (const d of displays) {
    mw = Math.max(mw, Math.round(d.bounds.width * d.scaleFactor));
    mh = Math.max(mh, Math.round(d.bounds.height * d.scaleFactor));
  }
  const sources = await desktopCapturer.getSources({ types: ['screen'], thumbnailSize: { width: mw, height: mh } });
  lastGrabWay = 'desktopCapturer';
  return displays.map((d, i) => {
    const src = sources.find(s => s.display_id === String(d.id)) || sources[i];
    return src ? src.thumbnail : null;
  });
}

ipcMain.on('ready', () => {
  if (!active || --pendingReady > 0) return;
  // Show at opacity 0 first so a stale frame from last time never flashes.
  const cursor = screen.getCursorScreenPoint();
  let focusWin = null;
  for (const o of overlays.values()) {
    if (!o.image) continue;
    o.win.setOpacity(0);
    o.win.setBounds(o.display.bounds);
    o.win.show();
    o.win.setBounds(o.display.bounds);
    const b = o.display.bounds;
    if (cursor.x >= b.x && cursor.x < b.x + b.width && cursor.y >= b.y && cursor.y < b.y + b.height) focusWin = o.win;
  }
  setTimeout(() => {
    for (const o of overlays.values()) if (o.image) o.win.setOpacity(1);
    if (focusWin) { focusWin.moveTop(); focusWin.focus(); }
    if (SELFTEST) console.log(`shown ${Date.now() - tShow} ms after encode`);
    try { globalShortcut.register('Escape', finish); } catch (e) {}
    if (SELFTEST) selftestSelect();
  }, 34);
});

ipcMain.on('done', (_e, id, r) => {
  const o = overlays.get(String(id));
  if (!o || !o.image) { finish(); return; }
  const img = o.image;
  const size = img.getSize();
  const sx = size.width / o.display.bounds.width;
  const sy = size.height / o.display.bounds.height;
  const crop = {
    x: Math.max(0, Math.round(r.x * sx)),
    y: Math.max(0, Math.round(r.y * sy)),
    width: Math.round(r.w * sx),
    height: Math.round(r.h * sy),
  };
  crop.width = Math.min(crop.width, size.width - crop.x);
  crop.height = Math.min(crop.height, size.height - crop.y);
  hideAll();
  let out = img.crop(crop);
  const want = Math.round(r.w * o.display.scaleFactor);
  if (Math.abs(out.getSize().width - want) > 1) out = out.resize({ width: want, quality: 'best' });
  if (mode === 'draw') {
    if (SELFTEST) selftestState = 'editing';
    openEditor(out, o.display, r);
    finish();
    return;
  }
  // Electron 45's clipboard is the async W3C one; on Windows a PNG written
  // here also lands as an ordinary bitmap, so every program can paste it.
  const t = Date.now();
  clipboard.write([new ClipboardItem({ 'image/png': new Blob([out.toPNG()], { type: 'image/png' }) })])
    .catch(e => log('clipboard write failed: ' + e))
    .finally(() => { if (SELFTEST) console.log(`copied in ${Date.now() - t} ms`); finish(); });
});

ipcMain.on('cancel', () => finish());

// ---------------------------------------------------------------- drawing window
// The clip opens where it was on the screen, in a normal window with a small
// bar under it: A arrow, F freehand, Ctrl+Z undo, Ctrl+C copy, Esc close.
const BAR = 30, MINW = 380;

function openEditor(img, display, r) {
  const wa = display.workArea;
  const cw = Math.min(Math.max(Math.round(r.w), MINW), wa.width - 16);
  const ch = Math.min(Math.round(r.h) + BAR, wa.height - 48);
  const win = new BrowserWindow({
    width: cw, height: ch, useContentSize: true, show: false,
    title: 'Screenshooter', backgroundColor: '#202124', icon: path.join(__dirname, 'icon.ico'),
    autoHideMenuBar: true,
    webPreferences: { preload: path.join(__dirname, 'preload.js'), spellcheck: false },
  });
  win.setMenu(null);
  // Image where the selection was; then kept inside the work area.
  let x = Math.round(display.bounds.x + r.x - (cw - r.w) / 2), y = Math.round(display.bounds.y + r.y);
  win.setContentBounds({ x, y, width: cw, height: ch });
  const b = win.getBounds();
  const nx = Math.min(Math.max(b.x, wa.x), wa.x + wa.width - b.width);
  const ny = Math.min(Math.max(b.y, wa.y), wa.y + wa.height - b.height);
  if (nx !== b.x || ny !== b.y) win.setBounds({ x: nx, y: ny, width: b.width, height: b.height });
  win.loadFile(path.join(__dirname, 'editor.html'));
  win.webContents.once('did-finish-load', () => {
    win.webContents.send('image', { src: img.toDataURL(), scale: display.scaleFactor });
  });
}

ipcMain.on('editor-ready', (e) => {
  const win = BrowserWindow.fromWebContents(e.sender);
  if (!win) return;
  win.show(); win.focus();
  if (SELFTEST) selftestEditor(win);
});

ipcMain.on('editor-close', (e) => {
  const win = BrowserWindow.fromWebContents(e.sender);
  if (win) win.close();
});

ipcMain.on('copy', (e, dataUrl) => {
  const png = nativeImage.createFromDataURL(dataUrl).toPNG();
  clipboard.write([new ClipboardItem({ 'image/png': new Blob([png], { type: 'image/png' }) })])
    .then(() => { if (!e.sender.isDestroyed()) e.sender.send('copied', true); if (SELFTEST) selftestReport(); })
    .catch((err) => { log('clipboard write failed: ' + err); if (!e.sender.isDestroyed()) e.sender.send('copied', false); });
});

function hideAll() {
  for (const o of overlays.values()) { o.win.setOpacity(0); o.win.hide(); }
}

function finish() {
  hideAll();
  for (const o of overlays.values()) { o.image = null; o.win.webContents.send('clear'); }
  try { globalShortcut.unregister('Escape'); } catch (e) {}
  active = false;
  if (SELFTEST && selftestState === 'selected') selftestReport();
}

// ---------------------------------------------------------------- tray
let tray = null;

function trayIcon() {
  // 32x32 drawn by hand: corner brackets around a red dot.
  const N = 32, buf = Buffer.alloc(N * N * 4);
  const px = (x, y, r, g, b, a = 255) => { const i = (y * N + x) * 4; buf[i] = b; buf[i + 1] = g; buf[i + 2] = r; buf[i + 3] = a; };
  for (let k = 2; k < 12; k++) for (let t = 0; t < 3; t++) {
    for (const [x, y] of [[k, 2 + t], [2 + t, k], [29 - k, 2 + t], [29 - t, k], [k, 29 - t], [2 + t, 29 - k], [29 - k, 29 - t], [29 - t, 29 - k]]) px(x, y, 255, 255, 255);
  }
  for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) {
    const d = Math.hypot(x - 15.5, y - 15.5);
    if (d < 6) px(x, y, 230, 40, 40, Math.round(255 * Math.min(1, 6 - d)));
  }
  return nativeImage.createFromBitmap(buf, { width: N, height: N });
}

function registerHotkey() {
  globalShortcut.unregisterAll();
  if (!HOTKEYS.includes(settings.hotkey)) settings.hotkey = HOTKEYS[0];
  if (!DRAWKEYS.includes(settings.drawKey)) settings.drawKey = DRAWKEYS[0];
  let ok = false, okDraw = true;
  try { ok = globalShortcut.register(settings.hotkey, () => capture('copy')); } catch (e) {}
  if (!ok) log('could not register ' + settings.hotkey);
  if (settings.drawKey !== 'Off' && settings.drawKey !== settings.hotkey) {
    okDraw = false;
    try { okDraw = globalShortcut.register(settings.drawKey, () => capture('draw')); } catch (e) {}
    if (!okDraw) log('could not register ' + settings.drawKey);
  }
  return { ok, okDraw };
}

function buildMenu({ ok, okDraw }) {
  const login = app.getLoginItemSettings().openAtLogin;
  const drawOn = settings.drawKey !== 'Off';
  const menu = Menu.buildFromTemplate([
    { label: `Capture  (${settings.hotkey})`, click: () => setTimeout(() => capture('copy'), 250) },
    { label: `Capture and draw  (${drawOn ? settings.drawKey : 'no key'})`, click: () => setTimeout(() => capture('draw'), 250) },
    ...(ok ? [] : [{ label: `${settings.hotkey} is taken by another program`, enabled: false }]),
    ...(okDraw ? [] : [{ label: `${settings.drawKey} is taken by another program`, enabled: false }]),
    { type: 'separator' },
    { label: 'Hotkey', submenu: HOTKEYS.map(h => ({
      label: h, type: 'radio', checked: settings.hotkey === h, enabled: h !== settings.drawKey,
      click: () => { settings.hotkey = h; saveSettings(); refreshTray(); },
    })) },
    { label: 'Draw hotkey', submenu: DRAWKEYS.map(h => ({
      label: h, type: 'radio', checked: settings.drawKey === h, enabled: h !== settings.hotkey,
      click: () => { settings.drawKey = h; saveSettings(); refreshTray(); },
    })) },
    { label: 'Start with Windows', type: 'checkbox', checked: login, click: (m) => setLogin(m.checked) },
    { type: 'separator' },
    { label: 'Quit Screenshooter', click: () => app.quit() },
  ]);
  tray.setContextMenu(menu);
  tray.setToolTip(`Screenshooter: ${settings.hotkey} copy` + (drawOn ? `, ${settings.drawKey} draw` : ''));
}

function refreshTray() { buildMenu(registerHotkey()); }

function setLogin(on) {
  app.setLoginItemSettings({ openAtLogin: on, path: process.execPath, args: app.isPackaged ? [] : [app.getAppPath()] });
}

function log(s) {
  try { fs.appendFileSync(path.join(app.getPath('userData'), 'screenshooter.log'), new Date().toISOString() + ' ' + s + '\n'); } catch (e) {}
  if (SELFTEST) console.log(s);
}

// ---------------------------------------------------------------- self test
let selftestState = '';
function selftestSelect() {
  const o = [...overlays.values()].find(v => v.image && v.display.id === screen.getPrimaryDisplay().id) || [...overlays.values()].find(v => v.image);
  selftestState = 'selected';
  o.win.capturePage().then(p => {
    if (OUTDIR) fs.writeFileSync(path.join(OUTDIR, 'overlay.png'), p.toPNG());
    // A drag through the page's own mouse handlers, sent in one script so a
    // real mouse over the screen cannot interleave with it.
    const wc = o.win.webContents;
    const ev = (t, x, y) => `dispatchEvent(new MouseEvent('${t}',{clientX:${x},clientY:${y},button:0,bubbles:true}));`;
    let js = ev('mousedown', 100, 120);
    for (let i = 1; i <= 10; i++) js += ev('mousemove', 100 + i * 40, 120 + i * 30);
    wc.executeJavaScript(js + "document.getElementById('sel').style.display + ' ' + document.getElementById('lab').textContent").then((res) => { console.log('after drag:', res); setTimeout(() => {
      o.win.capturePage().then(p2 => {
        if (OUTDIR) fs.writeFileSync(path.join(OUTDIR, 'dragging.png'), p2.toPNG());
        wc.executeJavaScript(ev('mouseup', 500, 420));
      });
    }, 100); });
  });
}
// Draw mode: press F and draw a zigzag, press A and draw an arrow, undo-test,
// then Ctrl+C; counts white pixels on the canvas before and after.
function selftestEditor(win) {
  const wc = win.webContents;
  const js = `(async () => {
    const cv = document.getElementById('cv');
    const ctx = cv.getContext('2d');
    const white = () => { const d = ctx.getImageData(0, 0, cv.width, cv.height).data; let n = 0; for (let i = 0; i < d.length; i += 4) if (d[i] > 250 && d[i+1] > 250 && d[i+2] > 250) n++; return n; };
    const r = cv.getBoundingClientRect();
    const key = (k, ctrl) => dispatchEvent(new KeyboardEvent('keydown', { key: k, ctrlKey: !!ctrl, bubbles: true }));
    const pe = (t, x, y) => cv.dispatchEvent(new PointerEvent(t, { clientX: r.left + x, clientY: r.top + y, button: 0, pointerId: 1, bubbles: true }));
    const before = white();
    key('f');
    pe('pointerdown', 30, 40); for (let i = 1; i <= 12; i++) pe('pointermove', 30 + i * 20, 40 + (i % 2 ? 60 : 0)); pe('pointerup', 270, 40);
    const afterFree = white();
    key('a');
    pe('pointerdown', 40, 250); pe('pointermove', 200, 200); pe('pointermove', 340, 150); pe('pointerup', 340, 150);
    const afterArrow = white();
    key('a'); pe('pointerdown', 10, 10); pe('pointermove', 100, 100); pe('pointerup', 100, 100);  // tool off: draws nothing
    const strokes = window.__ed.strokes();
    key('z', true); const afterUndo = window.__ed.strokes(); key('a');
    pe('pointerdown', 40, 250); pe('pointermove', 340, 150); pe('pointerup', 340, 150);
    const beforeText = white();
    key('t'); pe('pointerdown', 60, 120); for (const ch of 'Hej @') key(ch); key('ArrowDown'); key('ArrowDown');
    const font = window.__ed.font(); key('ArrowUp'); key('ArrowUp');  // leave the remembered font as it was
    key('c', true);
    const txt = window.__ed.last();
    return { canvas: window.__ed.size(), css: [r.width, r.height], before, afterFree, afterArrow, strokes, afterUndo, beforeText, font, text: txt && txt.lines, afterText: white(), final: window.__ed.strokes() };
  })()`;
  setTimeout(() => wc.executeJavaScript(js).then(res => {
    console.log('editor: ' + JSON.stringify(res));
    if (!win.isDestroyed()) console.log('window content ' + JSON.stringify(win.getContentBounds()));
    win.once('closed', () => console.log('editor closed after copy'));
    setTimeout(() => !win.isDestroyed() && win.capturePage().then(p => { if (OUTDIR) fs.writeFileSync(path.join(OUTDIR, 'editor.png'), p.toPNG()); }), 150);
  }), 300);
}

async function selftestReport() {
  const items = await clipboard.read();
  const blob = await items[0].getType('image/png');
  const im = nativeImage.createFromBuffer(Buffer.from(await blob.arrayBuffer()));
  const s = im.getSize();
  const d = screen.getPrimaryDisplay();
  console.log(`clipboard ${s.width} x ${s.height} (expected ${Math.round(400 * d.scaleFactor)} x ${Math.round(300 * d.scaleFactor)}, scale ${d.scaleFactor})`);
  if (OUTDIR) fs.writeFileSync(path.join(OUTDIR, 'clipboard.png'), im.toPNG());
  console.log('overlays hidden: ' + [...overlays.values()].every(o => !o.win.isVisible()));
  setTimeout(() => app.exit(0), DRAWTEST ? 900 : 100);
}

// ---------------------------------------------------------------- start
app.on('second-instance', () => capture());
app.on('window-all-closed', (e) => e.preventDefault());
let quitting = false;
app.on('will-quit', () => {
  quitting = true;
  globalShortcut.unregisterAll();
  if (grabber) { try { grabber.stdin.write('q\n'); grabber.kill(); } catch (e) {} }
});

app.whenReady().then(() => {
  app.setAppUserModelId('dk.brokild.screenshooter');
  loadSettings();
  if (settings.firstRun && app.isPackaged && !SELFTEST) { setLogin(true); settings.firstRun = false; saveSettings(); }
  makeOverlays();
  if (!process.argv.includes('--no-fast')) startGrabber();
  let t = null;
  const rebuild = () => { clearTimeout(t); t = setTimeout(() => { if (!active) makeOverlays(); }, 500); };
  screen.on('display-added', rebuild);
  screen.on('display-removed', rebuild);
  screen.on('display-metrics-changed', rebuild);
  if (SELFTEST) {
    const all = [...overlays.values()];
    let loaded = 0;
    all.forEach(o => o.win.webContents.once('did-finish-load', () => { if (++loaded === all.length) setTimeout(() => capture(DRAWTEST ? 'draw' : 'copy'), 1500); }));
    return;
  }
  tray = new Tray(trayIcon());
  tray.on('click', () => setTimeout(capture, 150));
  refreshTray();
});

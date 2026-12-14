// Installs Screenshooter into %LOCALAPPDATA%\Screenshooter as a standalone
// Screenshooter.exe (the Electron runtime with this app in resources\app),
// adds a Start menu shortcut and starts it. Re-run after changing app/.
//   node install.js [path-to-electron-dist]
const fs = require('fs');
const path = require('path');
const { execFileSync, spawn } = require('child_process');

const LA = process.env.LOCALAPPDATA;
const dist = process.argv.slice(2).find(a => !a.startsWith('--')) || path.join(LA, 'screenshooter-deps', 'node_modules', 'electron', 'dist');
const dest = path.join(LA, 'Screenshooter');
const exe = path.join(dest, 'Screenshooter.exe');

if (!fs.existsSync(path.join(dist, 'electron.exe'))) {
  console.error('Electron not found at ' + dist + '\nInstall it with: npm install electron (in ' + path.join(LA, 'screenshooter-deps') + ')');
  process.exit(1);
}

// Stop a running copy, or its files cannot be replaced.
try { execFileSync('taskkill', ['/F', '/IM', 'Screenshooter.exe'], { stdio: 'ignore' }); } catch (e) {}
const sleep = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
sleep(600);

fs.mkdirSync(dest, { recursive: true });
fs.cpSync(dist, dest, { recursive: true, force: true });
fs.renameSync(path.join(dest, 'electron.exe'), exe);
fs.rmSync(path.join(dest, 'resources', 'default_app.asar'), { force: true });
const appDest = path.join(dest, 'resources', 'app');
fs.rmSync(appDest, { recursive: true, force: true });
fs.cpSync(path.join(__dirname, 'app'), appDest, { recursive: true });
try { fs.rmSync(path.join(dest, 'electron.exe'), { force: true }); } catch (e) {}

// Start menu and desktop shortcuts (the desktop folder may be moved to
// OneDrive, so ask Windows where it is). Opening a shortcut while the app is
// already running takes a shot.
const q = (s) => s.replace(/'/g, "''");
const ico = path.join(appDest, 'icon.ico');
const startLnk = path.join(process.env.APPDATA, 'Microsoft', 'Windows', 'Start Menu', 'Programs', 'Screenshooter.lnk');
const ps = `$w=New-Object -ComObject WScript.Shell;` +
  `foreach($l in @('${q(startLnk)}', (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Screenshooter.lnk'))){` +
  `$s=$w.CreateShortcut($l);$s.TargetPath='${q(exe)}';$s.WorkingDirectory='${q(dest)}';` +
  `$s.IconLocation='${q(ico)},0';$s.Description='Screenshooter: hotkey, drag a rectangle, paste';$s.Save();$l}`;
execFileSync('powershell.exe', ['-NoProfile', '-NonInteractive', '-Command', ps], { stdio: 'inherit' });

console.log('Installed ' + exe);
if (!process.argv.includes('--no-start')) {
  spawn(exe, [], { detached: true, stdio: 'ignore' }).unref();
  console.log('Started.');
}

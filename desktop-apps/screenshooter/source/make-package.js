// Builds Screenshooter-win64.zip for installing on another PC:
//   Screenshooter\  (Electron runtime renamed Screenshooter.exe, this app in resources\app)
//   Install Screenshooter.cmd / install.ps1, Uninstall Screenshooter.cmd / uninstall.ps1, README.txt
//   node make-package.js [out-folder]     (default %LOCALAPPDATA%\screenshooter-package)
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const LA = process.env.LOCALAPPDATA;
const dist = path.join(LA, 'screenshooter-deps', 'node_modules', 'electron', 'dist');
const out = process.argv[2] || path.join(LA, 'screenshooter-package');
const stage = path.join(out, 'stage');
const zip = path.join(out, 'Screenshooter-win64.zip');
const KEEP_LOCALES = ['en-US.pak', 'en-GB.pak', 'da.pak', 'de.pak', 'sv.pak', 'nb.pak'];

fs.rmSync(stage, { recursive: true, force: true });
fs.rmSync(zip, { force: true });
const app = path.join(stage, 'Screenshooter');
fs.mkdirSync(app, { recursive: true });
fs.cpSync(dist, app, { recursive: true });
fs.renameSync(path.join(app, 'electron.exe'), path.join(app, 'Screenshooter.exe'));
fs.rmSync(path.join(app, 'resources', 'default_app.asar'), { force: true });
for (const f of fs.readdirSync(path.join(app, 'locales'))) if (!KEEP_LOCALES.includes(f)) fs.rmSync(path.join(app, 'locales', f));
fs.cpSync(path.join(__dirname, 'app'), path.join(app, 'resources', 'app'), { recursive: true });
for (const f of fs.readdirSync(path.join(__dirname, 'package'))) fs.copyFileSync(path.join(__dirname, 'package', f), path.join(stage, f));

// Windows' own tar writes a proper zip (forward slashes in the names).
execFileSync(path.join(process.env.SystemRoot, 'System32', 'tar.exe'), ['-a', '-c', '-f', zip, '-C', stage, ...fs.readdirSync(stage)], { stdio: 'inherit' });
console.log(zip + '  ' + (fs.statSync(zip).size / 1048576).toFixed(1) + ' MB');

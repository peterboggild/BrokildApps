/*  Writes the build id, the size of the download and the number of pages of the manual where the texts state them.

        node tools/stamp-release.js            the id from CMakeLists.txt; the size if the zip is there
        node tools/stamp-release.js --check    changes nothing, fails if something is out of date                        */
'use strict';
const fs = require('fs'), path = require('path'), ROOT = path.resolve(__dirname, '..'), SITE = path.resolve(ROOT, '..'), check = process.argv.includes('--check');
const id = /PD_BUILD_ID "([^"]+)"/.exec(fs.readFileSync(path.join(ROOT, 'CMakeLists.txt'), 'utf8'))[1], ID = /\b2[6-9]\d{4}\.\d+\b/g;
const zip = path.join(SITE, 'Pocket-Dimension-VST3-win64.zip'), pdf = path.join(SITE, 'Pocket-Dimension-Manual.pdf');
const pages = fs.existsSync(pdf) ? (fs.readFileSync(pdf, 'latin1').match(/\/Type\s*\/Page\b/g) || []).length : 0;
let stale = 0;
for (const f of ['index.html', 'app.json', 'README.txt', 'plugin/docs/manual/manual.html']) {
  const p = path.join(SITE, f), was = fs.readFileSync(p, 'utf8'); if (! was.match(ID)) throw new Error('no build id in ' + f);
  let s = was.replace(ID, id);
  if (fs.existsSync(zip)) s = s.replace(/(<small data-size>)[^<]*/g, '$1' + (fs.statSync(zip).size / 1048576).toFixed(1) + ' MB');
  if (pages) s = s.replace(/(<small data-pages>)[^<]*/g, '$1PDF, ' + pages + ' pages');
  if (s !== was) { stale++; if (! check) fs.writeFileSync(p, s); console.log((check ? 'out of date  ' : 'written  ') + f); }
}
console.log(`build ${id}, manual ${pages} pages, ${fs.existsSync(zip) ? 'zip ' + fs.statSync(zip).size + ' bytes' : 'no zip here'}`); if (check && stale) process.exit(1);

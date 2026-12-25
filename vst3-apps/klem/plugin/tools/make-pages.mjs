// Klem's landing page (../../index.html) and its handbook (../docs/manual.html, then Klem-Manual.pdf), in the shells of Snare
// Tactics: the same bar, type and sheets. The controls, ratios and presets are read from the plug-in's source, so they cannot
// differ from it.   node plugin/tools/make-pages.mjs        (then plugin/tools/make-zip.ps1)
import { readFileSync, writeFileSync } from 'node:fs'; import { execFileSync } from 'node:child_process'; import path from 'node:path'; import { fileURLToPath, pathToFileURL } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), site = path.join(here, '../..'), snare = path.join(site, '../snare-tactics'), rd = f => readFileSync(f, 'utf8').replace(/\r\n/g, '\n');
const ed = rd(path.join(here, '../src/PluginEditor.cpp')), pr = rd(path.join(here, '../src/PluginProcessor.cpp')), id = rd(path.join(here, '../CMakeLists.txt')).match(/BUILD_ID "([\d.]+)"/)[1];
const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;'), strs = (n) => [...ed.match(new RegExp(`${n}\\[\\] = \\{([\\s\\S]*?)\\};`))[1].matchAll(/"([^"]*)"/g)].map(m => m[1]);
const ctl = [...ed.matchAll(/add(Knob|Toggle) \((\w+), "(\w+)", "([^"]+)", \w+, "([^"]+)"\)/g)].map(m => ({ kind: m[1], id: m[3], name: m[4], tip: m[5] })), ratios = strs('rn').map((n, i) => [n, strs('rt')[i]]), colours = strs('cn').map((n, i) => [n, strs('ct')[i]]);
const presets = [...pr.matchAll(/\{ "([^"]+)",\s+"([^"]+)",\s+(\d+)/g)].map(m => [m[1], m[2], +m[3]]); if (ctl.length !== 10 || ratios.length !== 8 || presets.length !== 13) throw new Error(`read ${ctl.length} controls, ${ratios.length} ratios, ${presets.length} presets`);
const knobs = ctl.filter(c => c.kind === 'Knob'), sw = ctl.filter(c => c.kind === 'Toggle'), R = { input: '-12 to +36 dB', output: '-36 to +24 dB', attack: '0.05 to 30 ms', release: '50 ms to 3.5 s', mix: '0 to 100 %' }, title = s => s[0] + s.slice(1).toLowerCase();
const ZIP = 'https://github.com/peterboggild/BrokildApps/releases/download/downloads/Klem-VST3-win64.zip', honest = 'Written from the published behaviour of the Empirical Labs Distressor, not from its circuit. Klem is not made, approved or endorsed by Empirical Labs; Distressor is their trademark.';
const desc = 'Klem is a free Windows VST3 compressor with character, in the manner of the Distressor: one INPUT knob, eight ratios that each bend and let go in their own way, two kinds of harmonics, Nuke and a British mode. Thirteen presets, almost no latency.';

// ---- the page
let s = rd(path.join(snare, 'index.html')); const cut = (a, b) => s.slice(s.indexOf(a), s.indexOf(b)), css = cut('<style>', '</style>') + '</style>', bar = cut('<div class="topbar">', '<header class="hero">');
const play = (t, f, d) => `<div class="play"><div class="t">${t}</div><audio controls preload="none" src="audio/klem-${f}.mp3"></audio><p>${d}</p></div>`, card = (n, h, p) => `<div class="c"><div class="n">${n}</div><h4>${esc(h)}</h4><p>${esc(p)}.</p></div>`;
const page = `<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <link rel="preconnect" href="https://fonts.googleapis.com">
  <link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
  <link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Orbitron:wght@500;700;900&family=IBM+Plex+Mono:wght@400;500;600&display=swap">
  <title>Klem &mdash; VST3 compressor with character | BrokildApps</title>
  <meta name="description" content="${desc}" />
  ${css}
</head>
<body>
${bar}<header class="hero">
  <div class="wrap">
    <div class="kicker">Brokild &middot; VST3 effect &middot; compressor</div>
    <h1>KLEM</h1>
    <hr class="snarebar" />
    <p class="tagline">Turn one knob until it holds. Then choose how it lets go.</p>
    <p class="lede">A compressor with character, in the manner of the Distressor. The threshold stands still and INPUT decides how hard you go into it. Each of the eight ratios has a bend and a release of its own, from a soft 2:1 that nobody hears to NUKE for the room microphones, and the harmonics grow the harder it works. <b>Klem</b> is Danish for a squeeze.</p>
    <div class="btnrow">
      <a class="btn btn-primary" href="${ZIP}" download>Download for Windows <small>VST3 + standalone + manual</small></a>
      <a class="btn btn-ghost" href="Klem-Manual.pdf">Manual <small>PDF</small></a>
      <a class="btn btn-ghost" href="https://github.com/peterboggild/BrokildApps/tree/main/vst3-apps/klem/plugin" target="_blank" rel="noopener">Source code</a>
    </div>
    <p class="smallnote">Windows VST3 + standalone &middot; free download &middot; source included &middot; build ${id}</p>
    <figure class="hero-shot"><img style="height:auto" src="img/panel-vocal.jpg" width="1350" height="723" alt="Klem's panel: five knobs, eight ratios, lamps for how much it takes down, and the curve with the sound's place on it" /></figure>
  </div>
</header>
<section class="block"><div class="wrap">
  <h2>Listen</h2>
  <p class="sub">Every clip is equally loud, so what you hear is the compressor and not the volume. The drums are Beetmachine, the bass is 1984.</p>
  <div class="plays">
    ${play('Drums, as they were', 'drums-0', 'The STUDIO kit, straight.')}
    ${play('Drum bus, glue', 'drums-glue', 'A dB or three: they hang together.')}
    ${play('Room mics, Nuke', 'drums-nuke', 'The room breathes between the hits.')}
    ${play('Room mics, British', 'drums-british', 'All the buttons in, pumping and dirty.')}
    ${play('Bass, as it was', 'bass-0', 'Vintage bass.')}
    ${play('Bass, even', 'bass-even', 'The opto way: every note as loud as the next.')}
    ${play('Bass, growl', 'bass-growl', 'The third harmonic, for small speakers.')}
  </div>
</div></section>
<section class="block"><div class="wrap">
  <h2>The ratios</h2>
  <p class="sub">On most compressors a ratio is a number. Here each is a compressor of its own.</p>
  <div class="cards">${ratios.map(([n, t]) => card('Ratio', n, t)).join('\n    ')}</div>
</div></section>
<section class="block"><div class="wrap">
  <h2>The controls</h2>
  <p class="sub">MATCH LEVEL sets OUTPUT from what it has just heard, so that Klem on is as loud as Klem off. Then the ear judges the sound.</p>
  <div class="cards">${[...knobs.map(c => card(R[c.id].replace(/-/g, '−'), c.name, c.tip)), ...colours.slice(1).map(([n, t]) => card('Colour', n + ' harmonic', t)), ...sw.filter(c => c.id !== 'bypass').map(c => card('Switch', c.name, c.tip))].join('\n    ')}</div>
</div></section>
<section class="block"><div class="wrap">
  <h2>Presets</h2>
  <p class="sub">Thirteen places to start. Load one, then turn INPUT to taste.</p>
  <table class="artic"><tbody>${presets.map(([n, h]) => `<tr><td><b>${esc(n)}</b></td><td>${esc(h)}</td></tr>`).join('')}</tbody></table>
</div></section>
<section class="block"><div class="wrap">
  <h2>Measured</h2>
  <div class="facts">
    <div class="fact"><div class="v">4 samples</div><div class="l">late, reported to the host: under a tenth of a millisecond</div></div>
    <div class="fact"><div class="v">1.6 %</div><div class="l">of one CPU core, with everything on</div></div>
    <div class="fact"><div class="v">4&times;</div><div class="l">oversampled, with anti-aliasing in the colour stage itself</div></div>
  </div>
  <h3>Install</h3>
  <p>Unzip, copy <code>Klem.vst3</code> into <code>C:\\Program Files\\Common Files\\VST3\\</code> and rescan in your DAW. <code>Klem.exe</code> is the same as a program of its own. Neither is signed, so Windows may ask before it runs the first time.</p>
  <p class="sub" style="margin-top:1.4rem">${honest}</p>
</div></section>
<footer><div class="wrap"><p>Klem &mdash; a native VST3 compressor by Brokild. Free, as it is.</p></div></footer>
</body>
</html>
`;
const has = new Set([...css.matchAll(/\.([a-z][\w-]*)/g)].map(m => m[1])), used = new Set([...page.slice(page.indexOf('<body>')).matchAll(/class="([^"]+)"/g)].flatMap(m => m[1].split(' '))); const lost = [...used].filter(c => !has.has(c)); if (lost.length) console.log('classes the style does not have: ' + lost); if (/snare tactics/i.test(page.slice(page.indexOf('<body>')))) throw new Error('text left from the shell');
writeFileSync(path.join(site, 'index.html'), page);

// ---- the handbook: six sheets
let m = rd(path.join(snare, 'plugin/docs/manual/manual.html')); const mcss = m.slice(m.indexOf('<style>'), m.indexOf('</style>') + 8).replace(/\/\* =+[\s\S]*?=+ \*\//, ''); let pg = 0;
const sheet = (kick, h, body) => `<section class="page"><div class="pad"><p class="kick">${kick}</p><h2 class="display">${h}</h2><hr class="rule" />${body}</div>${++pg && ''}<div style="position:absolute;right:16mm;bottom:8mm;font:8pt Consolas,monospace;color:var(--dim)">KLEM &nbsp; ${pg + 1}</div></section>`;
const kn = (n, r, t) => `<div class="knob"><h3>${esc(n)}${r ? `<span class="rng">${r}</span>` : ''}</h3><p>${esc(t)}.</p></div>`, img = (f, c) => `<figure><img class="shot" src="../../img/${f}.jpg"><figcaption>${c}</figcaption></figure>`;
const man = `<!DOCTYPE html><html lang="en"><head><meta charset="UTF-8" /><title>Klem &mdash; Manual</title>${mcss}<style>body{font-size:13pt}.knob p,.box p{font-size:12.4pt}.knob h3{font-size:13pt}.knob{margin-bottom:7mm}table{font-size:11.6pt}figcaption{font-size:10pt}</style></head><body>
<section class="page"><div class="pad"><p class="kick">Brokild &middot; VST3 compressor</p><h1 class="display">KLEM</h1><p class="sub">Turn one knob until it holds. Then choose how it lets go.</p><hr class="rule" /><img class="shot" style="max-height:112mm;width:auto" src="../../img/panel-vocal.jpg"><p class="mono" style="margin-top:4mm">Handbook &nbsp; build ${id}</p></div></section>
${sheet('Start here', 'A minute with Klem', `<div class="cols"><div><p><b>1.</b> Put it on a track, a group or the whole drum kit. Press <b>PRESETS</b> and pick the nearest thing.</p><p><b>2.</b> Turn <b>INPUT</b> while it plays. The threshold does not move, so INPUT is how much it compresses: the lamps along the top show how far it takes the sound down.</p><p><b>3.</b> Press <b>MATCH LEVEL</b>. It sets OUTPUT so that Klem on is as loud as Klem off, from the last seconds played. Now press <b>BYPASS</b> on and off: what is left is the sound itself.</p><p><b>4.</b> Try the <b>ratios</b>. They are not one compressor with eight numbers but eight compressors. Then <b>ATTACK</b>: slower lets the hits through.</p></div><div class="box"><h4>READING THE PANEL</h4><p>The <b>lamps</b> show how many dB it takes the sound down at this moment.</p><p>The <b>curve</b> on the right shows loud against louder: the straight line is nothing done, the bend is the ratio you chose, and the dot is where the sound is now.</p><p>Double-click a knob: back to its default.</p></div></div>`)}
${sheet('The knobs', 'Five knobs', `<div class="grid2">${knobs.map(c => kn(c.name, R[c.id].replace(/-/g, '−'), c.tip)).join('')}</div><div class="box" style="margin-top:4mm"><h4>ATTACK AND RELEASE TOGETHER</h4><p>A slow attack and a quick release make a drum hit harder: the stroke gets through and what follows is held, then let go before the next. A quick attack and a slow release make a voice calm. If the bass begins to buzz, the release is too quick for it.</p></div>`)}
${sheet('The ratios', 'Eight ways to hold', `<div class="grid2">${ratios.map(([n, t]) => kn(n, '', t)).join('')}</div>`)}
${sheet('Colour and what it hears', 'Colour, switches', `<div class="cols"><div>${colours.map(([n, t]) => kn(n === 'CLEAN' ? n : n + ' HARMONIC', '', t)).join('')}${kn('BRITISH', '', sw.find(c => c.id === 'british').tip)}</div><div>${sw.filter(c => c.id !== 'british').map(c => kn(c.name, '', c.tip)).join('')}</div></div>`)}
${sheet('Presets', 'Thirteen places to start', `<table><tr><th>Preset</th><th>What it does</th><th>Input</th></tr>${presets.map(([n, h, i]) => `<tr><td>${esc(n)}</td><td>${esc(h)}</td><td class="num">+${i} dB</td></tr>`).join('')}</table><p style="margin-top:4mm">They are set for a track whose peaks are about &minus;8 dBFS. If yours is quieter, turn INPUT up.</p>`)}
${sheet('Facts', 'Installing, and the facts', `<div class="cols"><div><p>Copy <span class="mono">Klem.vst3</span> into <span class="mono">C:\\Program Files\\Common Files\\VST3\\</span> and rescan in your DAW. <span class="mono">Klem.exe</span> is the same as a program of its own. Neither is signed: Windows may ask the first time.</p><table><tr><td>Formats</td><td>VST3 and standalone, Windows 64-bit</td></tr><tr><td>Channels</td><td>mono or stereo</td></tr><tr><td>Latency</td><td>4 samples, reported to the host</td></tr><tr><td>Threshold</td><td>&minus;20 dBFS, peaks, fixed</td></tr><tr><td>Processor</td><td>about 1.6 % of one core</td></tr><tr><td>Oversampling</td><td>4 times, for the gain and the colour</td></tr></table></div><div>${img('panel-british', '<b>Room mics, British</b>, with 60 % of it mixed in.')}<p style="margin-top:4mm">${honest}</p></div></div>`)}
</body></html>`;
const mf = path.join(here, '../docs/manual.html'); writeFileSync(mf, man);
const chrome = 'C:/Program Files/Google/Chrome/Application/chrome.exe'; execFileSync(chrome, ['--headless=new', '--no-pdf-header-footer', `--user-data-dir=${path.join(process.env.TEMP, 'klem-pdf')}`, `--print-to-pdf=${path.join(site, 'Klem-Manual.pdf')}`, pathToFileURL(mf).href], { stdio: 'ignore' });
writeFileSync(path.join(site, 'README.txt'), `KLEM - a compressor with character (VST3 + standalone)
======================================================

Build ${id}. Free, as it is.

INSTALL
Copy the folder Klem.vst3 into C:\\Program Files\\Common Files\\VST3\\ and
rescan plug-ins in your DAW. Klem.exe is the same as a program of its own.

WHAT IS IN HERE
    Klem.vst3          the plug-in
    Klem.exe           the standalone application
    Klem-Manual.pdf    the manual
    README.txt         this file

${honest.replace('not from its circuit. ', 'not from its\ncircuit. ')}
`.replace(/\n/g, '\r\n'));
console.log('index.html, Klem-Manual.pdf, README.txt', id);

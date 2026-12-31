/*  docs/PANEL-PARTS.md from the panel's own tables (GEO, PIC, LIVE_PICS, SKINS):  node tools/make-parts.js  */
const { open } = require('../test/panelpage.js'), fs = require('fs'), path = require('path');
(async () => {
  const o = await open(), t = await o.pg.evaluate(() => ({ GEO: __SY.GEO, PIC: __SY.PIC, LIVE: __SY.LIVE_PICS, SKIN: __SY.SKINS.copper })); await o.close();
  const hex = c => '#' + c.split(' ').map(x => (+x).toString(16).padStart(2, '0')).join('');
  let s = `# Syre: the panel's parts\n\nWritten by \`node tools/make-parts.js\` from the tables in \`Source/ui/ui.html\`. Do not edit by hand.\n\nThe plate is 1400 x 900 and is shown at 0.6 to 2 times that size, in proportion. Everything is placed from ONE table\n(\`GEO\`), every colour is a named token in ONE table (\`SKINS\`), and every picture the page draws has a name.\n\n`;
  s += `## Pictures that a file can replace\n\nPut \`<name>.png\` in \`Source/ui/decals/\`, run cmake again and build: the page then uses the file instead of its own drawing.\nDraw at twice the size given (the plate is shown at up to 2x). Transparent where the plate should show through.\n\n| name | size at 100 % | what it is |\n|---|---|---|\n`;
  for (const n in t.PIC) s += `| \`${n}\` | ${t.PIC[n][0]} x ${t.PIC[n][1]} | ${t.PIC[n][2]} |\n`;
  s += `\nThese are the fixed plate. What follows is LIVE: it turns, moves or lights up with the sound or the hand, and stays drawn by the page:\n\n` + t.LIVE.map(x => `- ${x}\n`).join('');
  s += `\nThe corrosion is never decoration. The crest is eaten as far as lanes and extras are turned up (PLAIN shows the clean\nplate); GRUDGE corrodes the keys that are leant on; BATTERY DRAIN dims every lamp and lets readouts falter on a note.\nNothing moves in silence: the page has no animation loop and draws only when a message or a pointer arrives.\n\n`;
  s += `## Where everything is (\`GEO\`)\n\nx, y, width, height on the 1400 x 900 plate. Rows of knobs give the first centre, the y of the centres and the pitch;\nthe lanes give x and y of the first strip and the width; windows that open over the plate are placed the same way.\n\n| part | x | y | w | h |\n|---|---|---|---|---|\n`;
  for (const n in t.GEO) { const g = t.GEO[n]; s += `| \`${n}\` | ${g[0]} | ${g[1]} | ${g[2] == null ? '' : g[2]} | ${g[3] == null ? '' : g[3]} |\n`; }
  s += `\n## Colours and materials (\`SKINS.copper\`)\n\nDrawings ask \`ink(name, opacity)\`, the style sheet \`rgb(var(--k-name) / opacity)\`. A second skin is a second table.\n\n| token | colour | used for |\n|---|---|---|\n`;
  const use = { page: 'behind the plate', dark: 'shadows (with an opacity)', plate: 'the copper plate', plateHi: 'its lighter top, raised edges, buttons', plateLo: 'its darker foot, the frames\' ground', shade: 'outlines and shadows', well: 'sunk windows: lanes, readouts, lists',
    etch: 'the lit edge of an engraved line', etchLo: 'its groove', brass: 'titles, value arcs, the ends of lanes', bone: 'lettering, pointers', soft: 'secondary lettering', hover: 'lettering under the pointer',
    value: 'values (pale verdigris)', verd: 'verdigris: corrosion, steps that WILD has taken', verdHi: 'its pale powder', verdLo: 'its dark start', bare: 'bare metal where acid has been',
    cap: 'knob caps: bare copper', capHi: 'their highlight', capLo: 'their shade', capEdge: 'their rim', lit: 'what is lit: the step now playing, lamps', step: 'a step that is set', warn: 'ALL OFF, the level at the ceiling',
    key: 'the white keys: bone', keyHi: 'their light', keyLo: 'their shade', keyText: 'the lettering on them' };
  for (const n in t.SKIN) s += `| \`${n}\` | ${hex(t.SKIN[n])} | ${use[n] || ''} |\n`;
  s += `\nType: Bahnschrift (condensed) for names and values, Palatino Linotype for the name, the titles and the crest; never under 12 px at 100 %.\n`;
  fs.mkdirSync(path.join(__dirname, '../docs'), { recursive: true }); fs.writeFileSync(path.join(__dirname, '../docs/PANEL-PARTS.md'), s); console.log('docs/PANEL-PARTS.md: ' + Object.keys(t.PIC).length + ' pictures, ' + Object.keys(t.GEO).length + ' places, ' + Object.keys(t.SKIN).length + ' colours');
})();

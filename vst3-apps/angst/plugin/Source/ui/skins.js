"use strict";
/* ================================================================== the skins
   Every colour, light and material on the panel, by its part in it, as red, green, blue.  Nothing else in the page names
   a colour of its own: drawings ask ink(name, opacity), the style sheet rgb(var(--k-...) / opacity).
   This file: the tables, how one skin replaces another, the cracks, and the settings window.
   It is read before the page's own script and uses that script's functions only when they are called.              */
const SKINS = (() => {
  const black = {
    //  what is printed on the plate, the light line above it, and what a hand lights up
    bright: [255, 253, 242], text: [220, 216, 203], text2: [169, 167, 156], soft: [207, 204, 192], text3: [141, 142, 134],
    value: [167, 194, 182], group: [143, 167, 156], relief: [0, 0, 0], hoverText: [214, 234, 225],
    mark: [220, 216, 203], tick: [190, 205, 197],
    //  the plate, its lines, and the dark that closes in under ATTACK
    page: [7, 8, 8], plateTop: [23, 26, 25], plateUp: [17, 20, 19], plateMid: [12, 14, 13], plateLow: [9, 10, 10],
    line: [42, 47, 44], ruleDark: [0, 0, 0], ruleLight: [190, 205, 197], nearIn: [5, 6, 6], nearOut: [0, 0, 0],
    //  recesses, and what is written in them
    well: [5, 6, 6], wellText: [169, 167, 156], wellOn: [255, 253, 242], wellOff: [93, 96, 90], wellValue: [167, 194, 182],
    trace: [220, 216, 203], glassText: [141, 142, 134], glassText2: [169, 167, 156],
    //  buttons: up, pressed or chosen, the large one, and what is written on them
    keyTop: [35, 39, 38], keyMid: [24, 27, 26], keyLow: [15, 17, 16], litTop: [27, 36, 32], litMid: [43, 58, 52],
    litLow: [53, 71, 63], pickTop: [34, 48, 42], pickLow: [50, 68, 60], btnTop: [43, 46, 45], btnUp: [29, 32, 31],
    btnMid: [18, 20, 19], btnLow: [12, 13, 13], faceText: [169, 167, 156], faceSoft: [207, 204, 192], faceOn: [255, 253, 242],
    faceOff: [93, 96, 90], btnText: [220, 216, 203],
    //  knobs: the dish, its turned rim, the ribs, the pointer, the shadow they throw
    capLow: [18, 21, 20], capMid: [25, 29, 27], capTop: [42, 48, 45], capRim: [13, 15, 15], ribDark: [13, 16, 14],
    ribLight: [75, 78, 76], pointer: [220, 216, 203], cast: [0, 0, 0],
    //  wheels
    whlEnd: [16, 18, 17], whlUp: [43, 47, 45], whlMid: [54, 60, 57], whlLow: [34, 38, 37],
    //  the display
    frameTop: [11, 13, 12], frameLow: [29, 33, 32], glassMid: [13, 19, 17], glassOut: [8, 11, 10],
    //  piano keys
    ivory0: [75, 75, 70], ivory1: [125, 123, 113], ivory2: [152, 149, 136], ivory3: [170, 166, 152], ivory4: [113, 111, 101],
    ivory5: [84, 83, 76], ivoryOn0: [76, 90, 83], ivoryOn1: [135, 160, 149], ivoryOn2: [169, 200, 187], ivoryPrint: [52, 51, 47],
    ebony0: [14, 16, 15], ebony1: [31, 35, 34], ebony2: [55, 61, 58], ebonyOn0: [28, 37, 33], ebonyOn1: [79, 99, 90],
    //  hint, menu, list of sounds, settings
    sheetTop: [23, 27, 26], sheetLow: [16, 19, 18], edge: [57, 64, 60], hover: [34, 41, 39],
    //  the tube above, its reflections, and shadow
    light: [214, 234, 225], tube: [176, 205, 192], shade: [0, 0, 0],
    //  the sound
    core: [238, 234, 220], upper: [186, 206, 196], gauge: [190, 205, 197],
    //  DANGER: ATTACK, what PANIC does, clipping. Its own tokens, never the colour of anything else
    danger: [207, 27, 34], dangerLit: [232, 52, 58], dangerText: [224, 119, 123], dangerPale: [255, 176, 178],
    dangerDim: [156, 80, 84], dangerDeep: [52, 9, 12], dangerDark: [28, 10, 11], hollow: [28, 10, 11],
    btnDanger: [224, 119, 123], onDanger: [214, 234, 225], onDangerSub: [255, 176, 178],
    //  what shows of this skin in the cracks of another; the rack's own colour
    show: [70, 84, 78], rack: [63, 224, 208]
  };
  const of = o => Object.assign({}, black, o);
  return {
    black,
    //  oxblood enamel; danger is amber here
    red: of({
      bright: [255, 246, 236], text: [246, 226, 214], text2: [224, 184, 172], soft: [240, 214, 202], text3: [214, 168, 156],
      value: [250, 200, 164], group: [230, 162, 146], relief: [30, 2, 4], hoverText: [255, 255, 250], mark: [250, 228, 214], tick: [236, 170, 156],
      page: [22, 4, 5], plateTop: [104, 22, 23], plateUp: [88, 16, 18], plateMid: [68, 11, 14], plateLow: [46, 7, 10],
      line: [126, 40, 40], ruleDark: [22, 2, 4], ruleLight: [255, 190, 176], nearIn: [18, 2, 3], nearOut: [6, 0, 1],
      well: [12, 5, 5], wellText: [206, 176, 166], wellOn: [255, 246, 236], wellOff: [120, 92, 86], wellValue: [250, 200, 164], trace: [246, 226, 214],
      glassText: [184, 146, 138], glassText2: [214, 180, 170],
      keyTop: [46, 30, 29], keyMid: [31, 19, 19], keyLow: [19, 11, 11], litTop: [92, 32, 28], litMid: [124, 44, 38], litLow: [146, 56, 47],
      pickTop: [98, 34, 30], pickLow: [136, 50, 42], btnTop: [54, 38, 37], btnUp: [38, 24, 23], btnMid: [24, 14, 14], btnLow: [16, 9, 9],
      faceText: [212, 182, 172], faceSoft: [236, 212, 202], faceOn: [255, 246, 236], faceOff: [122, 94, 88], btnText: [246, 226, 214],
      capLow: [20, 13, 13], capMid: [30, 20, 20], capTop: [54, 38, 37], capRim: [16, 9, 9], ribDark: [17, 10, 10], ribLight: [96, 76, 73], pointer: [250, 232, 220], cast: [18, 0, 2],
      whlEnd: [20, 12, 12], whlUp: [54, 40, 39], whlMid: [70, 52, 50], whlLow: [42, 30, 29],
      frameTop: [18, 9, 9], frameLow: [44, 24, 23], glassMid: [23, 11, 11], glassOut: [14, 7, 7],
      ivory0: [84, 74, 67], ivory1: [140, 126, 114], ivory2: [174, 160, 145], ivory3: [194, 180, 164], ivory4: [128, 114, 102], ivory5: [94, 82, 73],
      ivoryOn0: [104, 64, 50], ivoryOn1: [196, 128, 100], ivoryOn2: [232, 168, 134], ivoryPrint: [62, 44, 38],
      ebony0: [18, 11, 11], ebony1: [38, 25, 24], ebony2: [66, 46, 44], ebonyOn0: [54, 26, 22], ebonyOn1: [142, 74, 58],
      sheetTop: [44, 16, 17], sheetLow: [32, 10, 12], edge: [122, 54, 50], hover: [70, 26, 26],
      light: [255, 226, 214], tube: [255, 176, 156], core: [252, 238, 222], upper: [236, 150, 130], gauge: [236, 184, 172],
      danger: [236, 164, 22], dangerLit: [255, 196, 54], dangerText: [255, 204, 104], dangerPale: [255, 236, 190], dangerDim: [214, 160, 84], dangerDeep: [150, 92, 6], dangerDark: [44, 27, 4], hollow: [48, 8, 10],
      btnDanger: [255, 204, 104], onDanger: [26, 13, 2], onDangerSub: [44, 24, 4], show: [184, 34, 34]
    }),
    //  copper gone green
    green: of({
      bright: [246, 255, 244], text: [222, 234, 218], text2: [184, 208, 192], soft: [208, 226, 210], text3: [168, 196, 180],
      value: [170, 236, 198], group: [146, 208, 178], relief: [3, 14, 10], hoverText: [250, 255, 250], mark: [224, 238, 222], tick: [156, 206, 182],
      page: [6, 16, 12], plateTop: [31, 70, 57], plateUp: [26, 60, 49], plateMid: [20, 47, 39], plateLow: [13, 33, 27],
      line: [56, 100, 82], ruleDark: [3, 14, 10], ruleLight: [170, 232, 204], nearIn: [3, 12, 9], nearOut: [0, 4, 3],
      well: [4, 10, 8], wellText: [160, 188, 172], wellOn: [246, 255, 244], wellOff: [84, 108, 96], wellValue: [150, 220, 182], trace: [216, 232, 216],
      glassText: [130, 160, 144], glassText2: [160, 190, 174],
      keyTop: [30, 43, 37], keyMid: [20, 30, 25], keyLow: [12, 19, 16], litTop: [28, 70, 53], litMid: [38, 90, 69], litLow: [47, 104, 81],
      pickTop: [32, 76, 58], pickLow: [44, 99, 76], btnTop: [38, 52, 45], btnUp: [25, 36, 31], btnMid: [15, 23, 19], btnLow: [10, 16, 13],
      faceText: [172, 196, 180], faceSoft: [206, 224, 210], faceOn: [246, 255, 244], faceOff: [88, 110, 98], btnText: [222, 234, 218],
      capLow: [13, 20, 17], capMid: [20, 30, 25], capTop: [38, 54, 46], capRim: [9, 15, 12], ribDark: [10, 17, 14], ribLight: [74, 94, 84], pointer: [226, 238, 222], cast: [0, 8, 5],
      whlEnd: [12, 19, 16], whlUp: [38, 52, 45], whlMid: [50, 68, 59], whlLow: [29, 41, 35],
      frameTop: [8, 16, 13], frameLow: [24, 42, 34], glassMid: [9, 24, 18], glassOut: [6, 14, 11],
      ivory0: [70, 80, 72], ivory1: [118, 132, 119], ivory2: [148, 160, 145], ivory3: [168, 180, 162], ivory4: [106, 120, 107], ivory5: [78, 90, 80],
      ivoryOn0: [54, 98, 76], ivoryOn1: [104, 184, 144], ivoryOn2: [140, 224, 180], ivoryPrint: [38, 52, 44],
      ebony0: [10, 17, 14], ebony1: [24, 36, 30], ebony2: [46, 64, 55], ebonyOn0: [20, 48, 36], ebonyOn1: [58, 118, 90],
      sheetTop: [17, 40, 32], sheetLow: [11, 29, 23], edge: [62, 104, 86], hover: [30, 64, 52],
      light: [214, 246, 230], tube: [158, 226, 194], core: [240, 246, 228], upper: [132, 214, 172], gauge: [164, 214, 190],
      danger: [214, 30, 34], dangerLit: [255, 84, 78], dangerText: [255, 160, 152], dangerPale: [255, 204, 198], dangerDim: [212, 122, 116], dangerDeep: [60, 9, 12], dangerDark: [32, 10, 11], hollow: [14, 32, 26],
      btnDanger: [244, 134, 130], onDanger: [255, 246, 240], onDangerSub: [255, 196, 190], show: [66, 150, 116]
    }),
    //  a pale, matt plate; the hardware stays dark
    bone: of({
      bright: [18, 17, 15], text: [34, 32, 28], text2: [60, 57, 50], soft: [48, 45, 40], text3: [54, 51, 44],
      value: [22, 66, 56], group: [36, 52, 45], relief: [232, 226, 212], hoverText: [0, 0, 0], mark: [36, 34, 30], tick: [44, 40, 32],
      page: [164, 158, 143], plateTop: [230, 224, 209], plateUp: [222, 215, 199], plateMid: [212, 204, 187], plateLow: [198, 190, 172],
      line: [160, 152, 134], ruleDark: [136, 128, 110], ruleLight: [255, 255, 250], nearIn: [202, 184, 162], nearOut: [188, 168, 147],
      well: [14, 15, 14], wellText: [178, 175, 164], wellOff: [98, 99, 92], frameTop: [18, 20, 19], frameLow: [58, 60, 56],
      keyTop: [52, 54, 51], keyMid: [38, 40, 38], keyLow: [27, 29, 27], litTop: [48, 72, 63], litMid: [62, 90, 79], litLow: [72, 102, 90],
      pickTop: [44, 66, 57], pickLow: [62, 88, 77], btnTop: [58, 60, 57], btnUp: [42, 44, 42], btnMid: [30, 32, 30], btnLow: [22, 24, 22],
      faceText: [190, 187, 175], faceSoft: [216, 212, 200], faceOff: [116, 116, 108],
      capLow: [24, 26, 24], capMid: [33, 36, 34], capTop: [58, 62, 58], capRim: [18, 20, 19], ribDark: [20, 22, 20], ribLight: [104, 105, 99], cast: [74, 58, 40],
      ivory0: [150, 146, 134], ivory1: [208, 204, 192], ivory2: [233, 229, 217], ivory3: [245, 242, 232], ivory4: [186, 180, 166], ivory5: [140, 134, 120],
      ivoryOn0: [98, 124, 112], ivoryOn1: [142, 180, 164], ivoryOn2: [170, 210, 194], ivoryPrint: [70, 67, 58],
      ebony0: [22, 24, 22], ebony1: [42, 45, 42], ebony2: [72, 76, 71],
      sheetTop: [236, 231, 218], sheetLow: [222, 216, 200], edge: [146, 138, 118], hover: [206, 199, 181],
      light: [255, 255, 250], tube: [255, 255, 248],
      danger: [190, 20, 27], dangerLit: [198, 24, 31], dangerText: [140, 12, 20], dangerPale: [92, 4, 12], dangerDim: [150, 62, 62], hollow: [214, 206, 190],
      btnDanger: [240, 128, 130], onDanger: [255, 250, 244], onDangerSub: [255, 204, 200], show: [214, 207, 190]
    }),
    //  brushed steel under cold light
    steel: of({
      bright: [250, 253, 255], text: [232, 238, 243], text2: [212, 221, 228], soft: [220, 228, 234], text3: [204, 213, 220],
      value: [178, 224, 248], group: [204, 230, 244], relief: [16, 20, 25], hoverText: [255, 255, 255], mark: [236, 242, 247], tick: [186, 206, 220],
      page: [20, 24, 28], plateTop: [77, 86, 94], plateUp: [67, 76, 84], plateMid: [56, 64, 71], plateLow: [42, 49, 55],
      line: [104, 116, 126], ruleDark: [18, 22, 27], ruleLight: [222, 238, 250], nearIn: [12, 16, 20], nearOut: [4, 6, 9],
      well: [8, 11, 14], wellText: [170, 182, 192], wellOn: [250, 253, 255], wellOff: [92, 102, 112], wellValue: [160, 208, 234], trace: [224, 232, 238],
      glassText: [140, 154, 166], glassText2: [172, 186, 198],
      keyTop: [40, 46, 52], keyMid: [28, 33, 38], keyLow: [18, 22, 26], litTop: [38, 68, 88], litMid: [50, 86, 110], litLow: [58, 98, 124],
      pickTop: [42, 72, 92], pickLow: [56, 94, 118], btnTop: [48, 54, 60], btnUp: [34, 39, 45], btnMid: [22, 26, 31], btnLow: [15, 18, 22],
      faceText: [184, 195, 204], faceSoft: [214, 223, 230], faceOn: [250, 253, 255], faceOff: [98, 108, 118], btnText: [232, 238, 243],
      capLow: [20, 24, 28], capMid: [29, 34, 39], capTop: [52, 60, 67], capRim: [14, 17, 21], ribDark: [16, 19, 23], ribLight: [98, 108, 117], pointer: [236, 242, 247], cast: [6, 9, 13],
      whlEnd: [18, 22, 26], whlUp: [48, 55, 62], whlMid: [62, 71, 79], whlLow: [38, 44, 50],
      frameTop: [13, 17, 21], frameLow: [40, 48, 55], glassMid: [13, 21, 28], glassOut: [8, 13, 18],
      ivory0: [84, 90, 95], ivory1: [140, 147, 153], ivory2: [176, 183, 188], ivory3: [198, 204, 209], ivory4: [126, 134, 141], ivory5: [92, 99, 106],
      ivoryOn0: [68, 104, 128], ivoryOn1: [118, 172, 206], ivoryOn2: [154, 210, 240], ivoryPrint: [48, 55, 62],
      ebony0: [16, 20, 24], ebony1: [34, 40, 46], ebony2: [60, 69, 77], ebonyOn0: [28, 50, 66], ebonyOn1: [72, 118, 146],
      sheetTop: [46, 53, 60], sheetLow: [35, 41, 47], edge: [108, 122, 134], hover: [66, 76, 85],
      light: [224, 240, 252], tube: [204, 228, 246], core: [242, 247, 250], upper: [150, 200, 230], gauge: [184, 208, 224],
      danger: [212, 34, 28], dangerLit: [255, 98, 82], dangerText: [255, 172, 158], dangerPale: [255, 212, 204], dangerDim: [222, 140, 130], dangerDeep: [60, 10, 9], dangerDark: [32, 11, 11], hollow: [38, 44, 50],
      btnDanger: [250, 142, 130], onDanger: [255, 250, 248], onDangerSub: [255, 204, 198], show: [150, 176, 194]
    })
  };
})();
//  what a skin is made of (drawGround), how it arrives, and what the settings say about it
const SKIN_WAYS = {
  black: { stuff: "lacquer", way: "rot", says: "grows from below" },
  red:   { stuff: "enamel", way: "paint", says: "runs down like paint" },
  green: { stuff: "patina", way: "corrode", says: "eats in from the edges" },
  bone:  { stuff: "matt", way: "fade", says: "fades in" },
  steel: { stuff: "brushed", way: "glitch", says: "breaks in, slice by slice" }
};
const SKIN_LIST = Object.keys(SKINS);
let SKIN = SKINS.black, picImg = {};
const PICS = {};                                        // skin -> { img, url }: its drawn parts
const ink = (name, a) => a === undefined ? `rgb(${SKIN[name]})` : `rgba(${SKIN[name]},${a})`;
const skinName = t => SKIN_LIST.find(n => SKINS[n] === t);
function withSkin (name, f) { const a = SKIN, b = picImg; SKIN = SKINS[name]; if (PICS[name]) picImg = PICS[name].img; try { return f(); } finally { SKIN = a; picImg = b; } }

/* ---- chance that can be repeated ---- */
const dice = s => () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
function noiseOf (seed) {                               // smooth value noise, 0..1, repeating every 256
  const r = dice(seed), T = new Float32Array(65536).map(r), at = (x, y) => T[(y & 255) << 8 | x & 255];
  const n = (x, y) => { const X = Math.floor(x), Y = Math.floor(y); let u = x - X, v = y - Y; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); const a = at(X, Y), b = at(X + 1, Y), c = at(X, Y + 1), d = at(X + 1, Y + 1); return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v; };
  n.sum = (x, y) => (n(x, y) * 4 + n(x * 2.1 + 9, y * 2.1) * 2 + n(x * 4.3, y * 4.3 + 5)) / 7; return n;
}
//  the surface itself, drawn into the plate and nowhere else: restrained, and never under a tenth of the colour's weight
const TILE = {};
function tileOf (kind, light, dark) {
  const id = kind + light + dark; if (TILE[id]) return TILE[id];
  const fine = kind === "brushed", w = fine ? 1400 : 700, h = fine ? 980 : 490, c = document.createElement("canvas"); c.width = w; c.height = h; const x = c.getContext("2d"), im = x.createImageData(w, h), D = im.data, N = noiseOf(kind.length * 77), r = dice(5);
  let run = 0; for (let j = 0; j < h; ++j) { const row = r(); for (let i = 0; i < w; ++i) { let v;
    if (kind === "brushed") { run += (r() - .5 - run) * .06; v = (row - .5) * .5 + run * 1.6 + (N(i / 90, j / 1.1) - .5) * .9; }
    else if (kind === "patina") v = (N.sum(i / 38, j / 38 + 60) - .5) * 1.7 + Math.max(0, N(i / 2.6, j / 2.6) - .74) * 1.6 + (r() - .5) * .20;
    else if (kind === "enamel") v = (N.sum(i / 5, j / 5) - .5) * .8;
    else v = (r() - .5) * .9 + (N.sum(i / 44, j / 44) - .5) * .6;
    const k = (j * w + i) * 4, col = v > 0 ? light : dark; D[k] = col[0]; D[k + 1] = col[1]; D[k + 2] = col[2]; D[k + 3] = Math.min(255, Math.abs(v) * 255); } }
  x.putImageData(im, 0, 0); return TILE[id] = c;
}
function surface (c, w, h) {
  const m = SKIN_WAYS[skinName(SKIN)].stuff; if (m === "lacquer") return;
  const t = tileOf(m, SKIN.light, SKIN.shade), A = { brushed: .10, patina: .125, enamel: .05, matt: .07 }[m]; c.save(); c.globalAlpha = A; c.drawImage(t, 0, 0, w, h); c.restore();   // one sheet for the whole plate: nothing repeats
}

/* ================================================================== the parts of a skin, drawn */
function paintSet (name, sc) {
  return withSkin(name, () => { const was = SC, img = {}; SC = sc; for (const n in PIC) { const [w, h, f] = PIC[n];
    if (decals.has(n) && DECAL[n]) { img[n] = DECAL[n]; continue; }
    const cv = document.createElement("canvas"), q = w > 1000 ? Math.min(sc, 1.6) : sc; cv.width = Math.ceil(w * q); cv.height = Math.ceil(h * q); const c = cv.getContext("2d"); c.scale(cv.width / w, cv.height / h); f(c, w, h); img[n] = cv; }
    SC = was; return img; });
}
const DECAL = {};
const loadDecals = () => Promise.all([...decals].filter(n => PIC[n] && ! DECAL[n]).map(n => new Promise(ok => { const im = new Image(); im.onload = () => { DECAL[n] = im; ok(); }; im.onerror = ok; im.src = "decals/" + n + ".png"; })));
async function dress (name) {                           // all parts of one skin, ready to be used by drawings and by the page
  if (PICS[name] && PICS[name].sc === SC) return PICS[name].ready;
  const old = PICS[name], p = PICS[name] = { sc: SC, img: paintSet(name, SC), url: {}, keep: [] };
  p.ready = Promise.all(Object.keys(PIC).filter(n => n !== "panel-ground").map(async n => {
    if (decals.has(n)) p.url[n] = "decals/" + n + ".png"; else p.url[n] = URL.createObjectURL(await new Promise(ok => p.img[n].toBlob(ok)));
    const im = new Image(); im.src = p.url[n]; p.keep.push(im); await im.decode().catch(() => {}); }));
  await p.ready; if (old) setTimeout(() => undress(old), 2000); return p.ready;
}
const undress = p => { for (const n in p.url) if (/^blob/.test(p.url[n])) URL.revokeObjectURL(p.url[n]); };
//  the same tokens for the style sheet: the page wears one skin, any part of it may already wear another
const skinSheet = document.head.appendChild(document.createElement("style"));
const varsOf = name => Object.entries(SKINS[name]).map(([n, v]) => `--k-${n}:${v.join(" ")}`).join(";") +
  ";--bone:rgb(var(--k-text));--bone2:rgb(var(--k-text2));--cold:rgb(var(--k-value));--edge:rgb(var(--k-edge));--dim:rgb(var(--k-text3));--sheet:linear-gradient(180deg,rgb(var(--k-sheetTop)),rgb(var(--k-sheetLow)))" +
  (PICS[name] ? Object.entries(PICS[name].url).map(([n, u]) => `;--g-${n}:url(${u})`).join("") : "");
function wearing (base, ...more) { skinSheet.textContent = `:root{${varsOf(base)}}` + [...new Set(more)].map(n => `.sk-${n}{${varsOf(n)}}`).join(""); }

/* ================================================================== when a skin reaches each place
   One picture of arrival times, 280 x 196 cells of 5 units, 0..1.  The graphics card compares it with how far the change
   has come; the page asks the same picture when a name, a value or a pointer shall take the new colours.               */
const FW = 280, FH = 196, FC = 5;
function flood (T, V, seeds) {                          // the soonest arrival from any seed, through ground of uneven speed
  const H = [], push = (t, i) => { let k = H.length; H.push(null); while (k) { const q = k - 1 >> 1; if (H[q][0] <= t) break; H[k] = H[q]; k = q; } H[k] = [t, i]; };
  const pop = () => { const a = H[0], b = H.pop(); if (H.length) { let k = 0; for (;;) { let q = 2 * k + 1; if (q >= H.length) break; if (q + 1 < H.length && H[q + 1][0] < H[q][0]) ++q; if (H[q][0] >= b[0]) break; H[k] = H[q]; k = q; } H[k] = b; } return a; };
  T.fill(1e9); for (const [t, i] of seeds) if (t < T[i]) { T[i] = t; push(t, i); }
  while (H.length) { const [t, i] = pop(); if (t > T[i]) continue; const x = i % FW, y = (i / FW) | 0;
    for (let dy = -1; dy <= 1; ++dy) for (let dx = -1; dx <= 1; ++dx) { const X = x + dx, Y = y + dy; if (! (dx || dy) || X < 0 || Y < 0 || X >= FW || Y >= FH) continue; const j = Y * FW + X, u = Math.fround(t + (dx && dy ? 1.41421 : 1) / (.5 * (V[i] + V[j]))); if (u < T[j]) { T[j] = u; push(u, j); } } }
}
function blur (T, n, only) { const U = new Float32Array(T.length); while (n--) { for (let y = 0; y < FH; ++y) for (let x = 0; x < FW; ++x) { const i = y * FW + x, l = x ? i - 1 : i, r = x < FW - 1 ? i + 1 : i, u = ! only && y ? i - FW : i, d = ! only && y < FH - 1 ? i + FW : i; U[i] = (T[l] + T[r] + T[u] + T[d] + 2 * T[i]) / 6; } T.set(U); } }
function arrival (way, places, cracks, seed) {
  const T = new Float32Array(FW * FH), r = dice(seed), N = noiseOf(seed ^ 991), V = new Float32Array(FW * FH), cell = (x, y) => clamp(y / FC | 0, 0, FH - 1) * FW + clamp(x / FC | 0, 0, FW - 1), seeds = cracks.map(([x, y]) => [0, cell(x, y)]);
  if (way === "paint") {
    //  each strip of the front has its own weight; a rim holds it back a little and then lets go
    const D = []; for (let k = 0; k < 21; ++k) D.push([r() * FW, 1.6 + r() * r() * 4.6, .22 + r() * .62, r() * 99]);
    V.fill(1); for (const [x, y, w, h, round] of places) for (let j = Math.max(0, (y / FC | 0) - 2); j < Math.min(FH, (y + h) / FC); ++j) for (let i = Math.max(0, x / FC | 0); i < Math.min(FW, (x + w) / FC); ++i) {
      const px = (i + .5) * FC, py = (j + .5) * FC, d = round ? Math.hypot(px - x - w / 2, py - y - h / 2) - w / 2 : y - py; if (d > -4 && d < 7 && py < y + h / 2) V[j * FW + i] = .30; else if (d <= -4) V[j * FW + i] = .86; }
    for (let x = 0; x < FW; ++x) { let t = 0; for (let y = 0; y < FH; ++y) { let v = .80 + .34 * N(x / 17, 3 + y / 190); for (const [c, w, g, q] of D) { const d = (x + (N(q, y / 16) - .5) * 2.2 - c) / w; if (d * d < 1) v = Math.max(v, .92 + g * (1 - d * d)); } t += 1 / (v * V[y * FW + x]); T[y * FW + x] = t; } }
    blur(T, 1, true);
  } else if (way === "rot" || way === "corrode") {
    const rot = way === "rot"; for (let y = 0; y < FH; ++y) for (let x = 0; x < FW; ++x) { const a = N.sum(x / (rot ? 15 : 8), y / (rot ? 15 : 8)); V[y * FW + x] = rot ? .20 + 2.4 * a * a * a * 2 : .16 + 3.4 * a * a * a * 1.6; }
    if (rot) { for (let k = 0; k < 34; ++k) seeds.push([r() * 30, (FH - 1) * FW + (r() * FW | 0)]); for (let k = 0; k < 46; ++k) { const y = r(); seeds.push([(1 - y) * 300 + 25 + r() * 60, (y * (FH - 1) | 0) * FW + (r() * FW | 0)]); } }
    else { for (let k = 0; k < 64; ++k) { const e = r() * 4 | 0, u = r(); seeds.push([r() * 95, e === 0 ? u * FW | 0 : e === 1 ? (FH - 1) * FW + (u * FW | 0) : (u * FH | 0) * FW + (e === 2 ? 0 : FW - 1)]); }
      for (const y of RULES) for (let k = 0; k < 9; ++k) seeds.push([10 + r() * 120, cell(44 + r() * 1312, y)]);
      for (const [x, y, w, h, round] of places) if (r() < .55) { const a = r() * 6.283; seeds.push([18 + r() * 130, round ? cell(x + w / 2 + Math.cos(a) * w * .56, y + h / 2 + Math.sin(a) * h * .56) : cell(x + (r() < .5 ? 0 : w), y + (r() < .5 ? 0 : h))]); } }
    flood(T, V, seeds); blur(T, 1);
  } else if (way === "glitch") {
    for (let y = 0; y < FH;) { const h = 1 + (r() * r() * 9 | 0), cuts = [0, ...Array.from({ length: r() * 3 | 0 }, () => r() * FW | 0).sort((a, b) => a - b), FW]; for (let k = 0; k + 1 < cuts.length; ++k) { const t = r() * .42 + N(7, y / 13) * .58; for (let j = y; j < Math.min(FH, y + h); ++j) for (let x = cuts[k]; x < cuts[k + 1]; ++x) T[j * FW + x] = t; } y += h; }
  } else T.fill(1);
  let lo = 1e9, hi = -1e9; for (const t of T) { if (t < lo) lo = t; if (t > hi) hi = t; } const s = hi > lo ? (way === "glitch" ? .98 : 1) / (hi - lo) : 1; if (way !== "fade") for (let i = 0; i < T.length; ++i) T[i] = (T[i] - lo) * s;
  if (way !== "fade" && way !== "glitch") { const q = Float32Array.from(T).sort(), top = q[q.length * .995 | 0], G = new Float32Array(1025); for (let k = 0, i = 0; k <= 1024; ++k) { while (i < q.length && q[i] <= k / 1024) ++i; G[k] = i / q.length; }
    for (let i = 0; i < T.length; ++i) { const t = T[i], k = t * 1024 | 0, g = G[k] + (G[Math.min(1024, k + 1)] - G[k]) * (t * 1024 - k); T[i] = .4 * Math.min(1, t / top) + .6 * g; } }      // the covered part grows evenly, and no lonely last island
  if (way !== "rot" && way !== "corrode") for (const [x, y] of cracks) { const X = x / FC | 0, Y = y / FC | 0; for (let j = -5; j <= 5; ++j) for (let i = -5; i <= 5; ++i) { const a = X + i, b = Y + j, d = Math.hypot(i, j); if (a < 0 || b < 0 || a >= FW || b >= FH || d > 5) continue; const k = b * FW + a; T[k] = Math.min(T[k], .01 + d * d * (way === "fade" ? .04 : .010)); } }
  return { way, T, at: (x, y) => way === "fade" ? .56 : T[cell(x, y)] };
}
//  a name or a number is taken in one piece: the front halts at its edge and then has all of it
function pieces () {                                    // a control's name and its number are one piece, and so is a list
  const out = new Map(); for (const e of seen(TEXTS)) { const k = e.matches(".opt") ? e.parentNode : e.matches(".nm,.vl,.depth") ? e.closest("[data-id]") || e : e, [x, y, w, h] = placed(e), o = out.get(k); out.set(k, o ? [Math.min(o[0], x), Math.min(o[1], y), Math.max(o[2], x + w), Math.max(o[3], y + h)] : [x, y, x + w, y + h]); }
  return [...out.values()].map(([a, b, c, d]) => [a, b, c - a, d - b]);
}
//  a fade has no front: the lettering turns over when the new one reads as well as the old one
const lumOf = c => c.map(v => (v /= 255) <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4).reduce((s, v, i) => s + v * [.2126, .7152, .0722][i], 0), ratio = (a, b) => (Math.max(a, b) + .05) / (Math.min(a, b) + .05);
function turnOf (from, to, even) { const A = SKINS[from], B = SKINS[to], a = lumOf(A.bright), b = lumOf(B.bright); if (ratio(a, b) < 3) return .5;
  for (let p = .1; p < .95; p += .01) { const q = even ? p : clamp((p - .12) / .88, 0, 1), m = even ? q : q * q * (3 - 2 * q), g = lumOf(A.plateMid.map((v, i) => v + (B.plateMid[i] - v) * m)); if (ratio(b, g) >= ratio(a, g)) return p; } return .5; }
const turning = () => deck.classList.contains("turn"), turnText = on => { deck.classList.toggle("turn", on); CANV.forEach(o => { if (o.cv.closest("#meter")) o.go(); }); };
function settle (F, texts, seed) {
  if (F.way === "fade") return; const T = F.T, grown = F.way === "rot" || F.way === "corrode", Q = grown && noiseOf(seed ^ 313), best = new Float32Array(T.length), to = new Float32Array(T.length);
  for (const [x, y, w, h] of texts) { const a = Math.max(0, x / FC - 2 | 0), b = Math.min(FW - 1, (x + w) / FC + 2 | 0), c = Math.max(0, y / FC - 2 | 0), d = Math.min(FH - 1, (y + h) / FC + 2 | 0); let s = 0, n = 0, lo = 1;
    for (let j = c + 2; j <= d - 2; ++j) for (let i = a + 2; i <= b - 2; ++i) { s += T[j * FW + i]; lo = Math.min(lo, T[j * FW + i]); ++n; } if (! n) continue; s /= n; if (grown) { for (let j = Math.max(0, c - 5); j <= Math.min(FH - 1, d + 5); ++j) for (let i = Math.max(0, a - 5); i <= Math.min(FW - 1, b + 5); ++i) lo = Math.min(lo, T[j * FW + i]); s = lo; }      // growth takes a name as soon as it comes near: nothing is left standing round it
    const M = F.way === "glitch" ? 0 : grown ? 12 : 5, x0 = x / FC - .5, x1 = (x + w) / FC - .5, y0 = y / FC - .5, y1 = (y + h) / FC - .5;
    for (let j = Math.max(0, c - M); j <= Math.min(FH - 1, d + M); ++j) for (let i = Math.max(0, a - M); i <= Math.min(FW - 1, b + M); ++i) { const u = Math.hypot(Math.max(0, x0 - i, i - x1), Math.max(0, y0 - j, j - y1)), q = M ? clamp(1 - (u - 1) / (grown && u > 1 ? .8 + M * 1.5 * Math.pow(Q(i / 4.3, j / 4.3), 1.6) + 1.6 * Q(i / 1.3, j / 1.3) : M), 0, 1) : u < 1.6 ? 1 : 0; if (q > best[j * FW + i]) { best[j * FW + i] = q; to[j * FW + i] = s; } } }
  for (let i = 0; i < T.length; ++i) { const q = best[i]; if (q) T[i] += (to[i] - T[i]) * q * q * (3 - 2 * q); }
}

/* ================================================================== the graphics card's part */
const SHADER = `#version 300 es
precision highp float; uniform sampler2D A, B, F, N; uniform float p, up; uniform int way; uniform vec2 res; uniform vec3 crust; out vec4 o;
const vec2 S = vec2(1400., 980.); const vec2 L = vec2(-.37, -.93);
float n(vec2 q) { return texture(N, q / 256.).r; }
float sum(vec2 q) { return (n(q) * 4. + n(q * 2.1 + 9.) * 2. + n(q * 4.3 + 5.)) / 7.; }
void main() {
  vec2 v = gl_FragCoord.xy / res; if (up > .5) v.y = 1. - v.y; vec2 u = v * S;
  if (way == 3) { float C = texture(F, v).r, q = clamp((p - .12 * C) / .88, 0., 1.); o = vec4(mix(texture(A, v).rgb, texture(B, v).rgb, q * q * (3. - 2. * q)), 1.); return; }
  if (way == 4) { float T = texelFetch(F, ivec2(v * vec2(280., 196.)), 0).r, d = p - T, k = 0.; if (abs(d) < .016) { float step = floor(p * 160.); k = (n(vec2(T * 977., step * 7.)) - .5) * 34.; }
    vec2 w = vec2(clamp(v.x + k / S.x, 0., 1.), v.y); vec3 c = d > 0. ? texture(B, w).rgb : texture(A, w).rgb; if (k != 0.) c *= mod(floor(u.y), 3.) < 1. ? .86 : 1.; o = vec4(c, 1.); return; }
  float e = 5., T = texture(F, v).r; vec2 g = vec2(texture(F, v + vec2(e, 0.) / S).r - texture(F, v - vec2(e, 0.) / S).r, texture(F, v + vec2(0., e) / S).r - texture(F, v - vec2(0., e) / S).r) / (2. * e);
  float f = smoothstep(.00008, .0007, length(g)); if (way == 1) T += (sum(u / 6.) - .5) * .028 * f; if (way == 2) T += (sum(u / 3.6) - .5) * .040 * f; T = max(T, .0005); float h = smoothstep(0., .04, p) * (1. - smoothstep(.95, 1.01, p)); f *= h; float s = max(length(g), .00035); vec2 out_ = g / s; float d = clamp((p - T) / s, -90., 90.);
  float soon = h * smoothstep(.05, .0, T - p) * (1. - .85 * smoothstep(.002, .006, length(g))); vec3 a = texture(A, v).rgb, b = texture(B, v).rgb;      // near in place and in time
  if (way == 0) { float lit = dot(out_, L); a *= 1. - .42 * soon * exp(min(d, 0.) / 4.5) * step(d, .5) * (.55 - .45 * lit);
    float bead = h * exp(-max(d, 0.) / 5.), spec = h * exp(-pow((d - 4.2) / 1.9, 2.)); b *= 1. + bead * lit * .30; b += (crust + .25) * spec * (.03 + .17 * max(0., lit)); b += b * h * .10 * exp(-max(d, 0.) / 46.); o = vec4(mix(a, b, smoothstep(-.7, .7, d)), 1.); }
  else if (way == 1) { a *= 1. - .58 * f * soon * exp(min(d, 0.) / 15.) * smoothstep(.25, .75, sum(u / 4.) + .12); float y = h * exp(-max(d, 0.) / 38.); b *= 1. + (sum(u / 2.6) - .55) * .9 * y; b += crust * .10 * y * smoothstep(.62, .8, n(u / 1.9)); o = vec4(mix(a, b, smoothstep(-1.4, 1.4, d)), 1.); }
  else { d += (n(u / 1.35) - .5) * 11.; float c = exp(-abs(d) / 4.2) * smoothstep(.34, .72, n(u / 1.7 + 31.)); a *= 1. - .30 * f * soon * exp(min(d, 0.) / 9.); b *= 1. + (sum(u / 2.2) - .52) * .8 * h * exp(-max(d, 0.) / 44.); o = vec4(mix(mix(a, b, smoothstep(-.9, .9, d)), crust, c * .50 * f * mix(soon, 1., step(0., d))), 1.); }
}`;
const WAY_NR = { paint: 0, rot: 1, corrode: 2, fade: 3, glitch: 4 };
function cardOf (cv) {                                  // null without a graphics card's help; then the change is a plain fade
  const gl = Skins.noCard ? null : cv.getContext("webgl2", { alpha: false, antialias: false, depth: false, powerPreference: "low-power" }); if (! gl) return null;
  const sh = (t, s) => { const x = gl.createShader(t); gl.shaderSource(x, s); gl.compileShader(x); if (! gl.getShaderParameter(x, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(x)); return x; };
  const pr = gl.createProgram(); gl.attachShader(pr, sh(gl.VERTEX_SHADER, "#version 300 es\nvoid main() { gl_Position = vec4(vec2(gl_VertexID & 1, gl_VertexID >> 1) * 4. - 1., 0., 1.); }")); gl.attachShader(pr, sh(gl.FRAGMENT_SHADER, SHADER)); gl.linkProgram(pr); if (! gl.getProgramParameter(pr, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(pr)); gl.useProgram(pr);
  const U = {}; for (const n of ["A", "B", "F", "N", "p", "up", "way", "res", "crust"]) U[n] = gl.getUniformLocation(pr, n); ["A", "B", "F", "N"].forEach((n, i) => gl.uniform1i(U[n], i));
  const tex = (put, near, wrap) => { const t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t); const f = near ? gl.NEAREST : gl.LINEAR, w = wrap ? gl.REPEAT : gl.CLAMP_TO_EDGE; for (const [k, x] of [[gl.TEXTURE_MIN_FILTER, f], [gl.TEXTURE_MAG_FILTER, f], [gl.TEXTURE_WRAP_S, w], [gl.TEXTURE_WRAP_T, w]]) gl.texParameteri(gl.TEXTURE_2D, k, x); put(); return t; };
  const r = dice(3), grain = tex(() => gl.texImage2D(gl.TEXTURE_2D, 0, gl.R8, 256, 256, 0, gl.RED, gl.UNSIGNED_BYTE, new Uint8Array(65536).map(() => r() * 256)), false, true);
  return { gl, bare: 0,
    plate: c => tex(() => gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, c)),
    field: F => tex(() => gl.texImage2D(gl.TEXTURE_2D, 0, gl.R16F, FW, FH, 0, gl.RED, gl.FLOAT, F.T)),
    page (w, h) { const t = tex(() => gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null)), b = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, b); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, t, 0); gl.bindFramebuffer(gl.FRAMEBUFFER, null); return { t, b }; },
    drop: t => gl.deleteTexture(t),
    mix (from, to, F, p, way, crust, into) { gl.bindFramebuffer(gl.FRAMEBUFFER, into ? into.b : null); gl.viewport(0, 0, cv.width, cv.height); [from, to, F, grain].forEach((t, i) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, t); });
      gl.uniform1f(U.p, p); gl.uniform1f(U.up, into ? 0 : 1); gl.uniform1i(U.way, WAY_NR[way]); gl.uniform2f(U.res, cv.width, cv.height); gl.uniform3f(U.crust, crust[0] / 255, crust[1] / 255, crust[2] / 255); gl.drawArrays(gl.TRIANGLES, 0, 3); },
    end () { const x = gl.getExtension("WEBGL_lose_context"); if (x) x.loseContext(); } };
}

/* ================================================================== the whole plate as one picture
   For the time of a change everything that does not turn, move or light up is one picture per skin, and the page's own
   parts of that kind are transparent (class "changing").                                                            */
const PLATE_PARTS = "[data-layer=plate],.keyc,.well,.opt,.draw,.box,.grp,#keys";
const TEXTS = ".nm,.vl,.opt,.keyc,.tab,.grp,.t,.depth,.box,#note,#build,#snd,#attackBtn .word,#attackBtn .sub", LIVES = ".ptr,.hov,.grip,.wheel .cap,[data-pic=attack-down],[data-pic=display-gloss]";
const placed = e => { const r = e.getBoundingClientRect(), d = deck.getBoundingClientRect(), own = /-body$/.test(e.dataset.pic || ""), s = v => own ? v / scl : Math.round(v / scl * SC) / SC; return [s(r.left - d.left), s(r.top - d.top), s(r.width), s(r.height)]; };
const seen = q => [...deck.querySelectorAll(q)].filter(e => e.offsetParent && ! e.closest(".over"));
function bake (name, cracks, sc = SC) {
  return withSkin(name, () => {
    const cv = document.createElement("canvas"); cv.width = Math.ceil(W * sc); cv.height = Math.ceil(H * sc); const c = cv.getContext("2d", { alpha: false }), I = picImg; c.scale(sc, sc); c.drawImage(I["panel-ground"], 0, 0, W, H); if (cracks) drawCracks(c, cracks);
    for (const e of seen(PLATE_PARTS)) { const n = e.dataset.pic; if (n === "panel-ground" || n === "display-gloss") continue; const [x, y, w, h] = placed(e), k = e.classList; c.globalAlpha = e.closest(".dim") ? (k.contains("well") ? .5 : n ? .45 : 1) : 1;
      if (e.id === "keys") { c.save(); c.translate(x, y); c.beginPath(); c.rect(0, 0, w, h); c.clip(); paintKeys(c, w, h, "bare"); c.restore(); }
      else if (n) c.drawImage(I[n], x, y, w, h);
      else if (k.contains("keyc")) c.drawImage(I[k.contains("on") ? "key-down" : "key-up"], x, y, w, h);
      else if (k.contains("box")) c.drawImage(I["key-up"], x, y, w, h);
      else if (k.contains("grp")) { c.fillStyle = ink("line"); c.fillRect(x, y, w, 1); }
      else if (k.contains("opt")) { if (e.previousElementSibling) { c.fillStyle = ink("light", .045); c.fillRect(x, y - 1, w, 1); } if (k.contains("on")) { rr(c, x, y, w, h, 2); c.fillStyle = grad(c, 0, y, 0, y + h, [0, ink("pickTop")], [1, ink("pickLow")]); c.fill(); c.fillStyle = ink("shade", .45); c.fillRect(x + 1, y, w - 2, 1); c.fillStyle = ink("wellValue", .30); c.fillRect(x + 1, y + h - 1, w - 2, 1); } }
      else if (e.dataset.draw !== "curve-end") { rr(c, x - 1, y - 1, w + 2, h + 2, 4); c.fillStyle = ink("shade"); c.fill(); c.fillStyle = ink("light", .11); c.fillRect(x + 2, y + h, w - 4, 1); rr(c, x, y, w, h, 3); c.fillStyle = ink("well"); c.fill(); } }
    c.globalAlpha = 1; return cv; });
}
//  a small true picture: the plate, everything that is drawn live, the pointers and the words
function portrait (name, w) {
  const sc = w / W * (devicePixelRatio || 1) * 2, had = PICS[name]; PICS[name] = { img: paintSet(name, sc) };
  try { const cv = bake(name, null, sc); withSkin(name, () => { const c = cv.getContext("2d"), d = deck.getBoundingClientRect(); c.setTransform(sc, 0, 0, sc, 0, 0);
    for (const o of CANV) { if (o.plate || o === keysC || ! o.cv.offsetParent || o.cv.closest(".over")) continue; const r = o.cv.getBoundingClientRect(); c.save(); c.translate((r.left - d.left) / scl, (r.top - d.top) / scl); o.draw(c, o.w, o.h); c.restore(); }
    for (const e of seen(".ptr")) { const b = placed(e.previousElementSibling), a = /rotate\(([-\d.]+)/.exec(e.style.transform); c.save(); c.translate(b[0] + b[2] / 2, b[1] + b[3] / 2); c.rotate((a ? +a[1] : 0) * Math.PI / 180); c.drawImage(picImg[e.dataset.pic], -b[2] / 2, -b[3] / 2, b[2], b[3]); c.restore(); }
    c.raw = true; for (const [q, t] of [[".nm", "text"], [".vl", "value"], [".tab", "text2"], [".keyc", "faceText"], ["#attackBtn .word", "btnText"], ["#snd .n", "bright"]]) for (const e of seen(q)) { const [x, y, ww, h] = placed(e); c.font = `400 ${getComputedStyle(e).fontSize} Bahnschrift`; c.fontStretch = "semi-condensed"; c.letterSpacing = "1px"; c.textAlign = "center"; c.textBaseline = "middle"; c.fillStyle = ink(e.classList.contains("on") && t === "faceText" ? "faceOn" : t); c.fillText(e.textContent, x + ww / 2, y + h / 2, ww + 4); } }); return cv; }
  finally { if (had) PICS[name] = had; else delete PICS[name]; }
}

/* ================================================================== cracks
   They run through the free plate, along the way that gives way most easily, from an edge to far places, and branch where
   two ways part.  Never under a control, a name or a number: those cells are closed to them.                         */
function crackNet (seed) {
  const r = dice(seed), N = noiseOf(seed ^ 77), shut = new Uint8Array(FW * FH), V = new Float32Array(FW * FH), T = new Float32Array(FW * FH), P = [];
  const each = (x, y, w, h, f) => { for (let j = Math.max(0, y / FC | 0); j <= Math.min(FH - 1, (y + h) / FC | 0); ++j) for (let i = Math.max(0, x / FC | 0); i <= Math.min(FW - 1, (x + w) / FC | 0); ++i) if (! f || f((i + .5) * FC, (j + .5) * FC)) shut[j * FW + i] = 1; };
  const box = (x, y, w, h, m) => each(x - m, y - m, w + 2 * m, h + 2 * m);
  for (const e of seen(".dial")) { const [x, y, w, h] = placed(e), R = w / 2 + 8; each(x - 12, y - 12, w + 24, w + 24, (a, b) => Math.hypot(a - x - w / 2, b - y - w / 2) < R); }
  for (const e of seen(".nm,.vl")) { const [x, y, w, h] = placed(e), k = e.matches(".vl") ? Math.max(w, 62) : w; box(x + w / 2 - k / 2, y, k, h, 7); }     // a number may grow longer
  for (const e of seen("[data-id]:not(.dial),.depth,.keyc,.tab,.t,#display,#snd,#meter,#wordmark,#build,#attackBtn")) box(...placed(e), 8);
  box(...GEO.notice, 4); box(36, 696, 1328, 278, 0);                    // the drawer: every tab has something else there
  const open_ = (x, y) => x > 0 && y > 0 && x < W && y < H && ! shut[(y / FC | 0) * FW + (x / FC | 0)], at = i => [(i % FW + .5) * FC, ((i / FW | 0) + .5) * FC];
  for (let y = 0; y < FH; ++y) for (let x = 0; x < FW; ++x) { const n = N(x / 3.2, y / 3.2), m = N(x / 11, y / 11); V[y * FW + x] = shut[y * FW + x] ? 1e-7 : (.12 + 1.6 * n * n + .7 * m * m) * (Math.min(x, FW - 1 - x, y * 1.6, (FH - 1 - y) * 1.6) < 7 ? .34 : 1); }      // not along the rim
  const used = new Int16Array(FW * FH), when = new Map(), roots = [[1, 240 + r() * 180, 0], [W - 2, 250 + r() * 200, .06], [300 + r() * 60, 1, .20], [W - 2, 560 + r() * 120, .30], [1, 610 + r() * 70, .16]];
  roots.forEach(([rx, ry, late], k) => {
    let root = -1, best = 1e9; for (let i = 0; i < shut.length; ++i) if (! shut[i]) { const [x, y] = at(i), d = Math.hypot(x - rx, y - ry) + (rx < 9 ? x : rx > W - 9 ? W - x : y) * 2; if (d < best) { best = d; root = i; } }
    flood(T, V, [[0, root]]); const far = new Set([root]), goals = []; const [ox, oy] = at(root);
    for (let t = 0; t < 900 && goals.length < 7; ++t) { const i = r() * T.length | 0; if (shut[i] || used[i] || T[i] > 1e6) continue; const [x, y] = at(i), d = Math.hypot(x - ox, y - oy); if (d < 120 || d > 620 || goals.some(g => Math.hypot(x - g[1], y - g[2]) < 130)) continue; goals.push([i, x, y]); }
    goals.sort((a, b) => T[b[0]] - T[a[0]]).forEach(([g], n) => { const way = []; let i = g; while (! far.has(i) && way.length < 2000 && (! used[i] || used[i] === k + 1)) { way.push(i); let b = i; for (let dy = -1; dy <= 1; ++dy) for (let dx = -1; dx <= 1; ++dx) { const x = i % FW + dx, y = (i / FW | 0) + dy; if (x < 0 || y < 0 || x >= FW || y >= FH) continue; const q = y * FW + x; if (T[q] < T[b]) b = q; } if (b === i) break; i = b; }
      if (way.length < 7) return; way.push(i); let g0 = when.has(i) ? when.get(i) : late; if (! far.has(i)) { let near = 99, to = -1; for (let v = -4; v <= 4; ++v) for (let u = -4; u <= 4; ++u) { const q = i + v * FW + u; if (i % FW + u >= 0 && i % FW + u < FW && when.has(q) && Math.hypot(u, v) < near) { near = Math.hypot(u, v); to = q; } } if (to < 0) return; way.push(to); g0 = when.get(to); }      // it opens where another has come to
      way.reverse(); g0 = Math.min(.88, g0 + .01); way.forEach((c, m) => { far.add(c); if (! when.has(c)) when.set(c, g0 + (1 - g0) * m / way.length / 1.5); const cx = c % FW, cy = c / FW | 0; for (let v = -3; v <= 3; ++v) for (let u = -3; u <= 3; ++u) { const x = cx + u, y = cy + v; if (x >= 0 && y >= 0 && x < FW && y < FH && ! used[y * FW + x]) { used[y * FW + x] = k + 1; } } });
      const pts = []; for (let m = 0; m < way.length; m += m && m < way.length - 4 ? 2 + (r() * 3 | 0) : way.length > 4 ? 3 : 1) { const [x, y] = at(way[m]), X = x + (r() - .5) * 6, Y = y + (r() - .5) * 6; pts.push(m && open_(X, Y) ? [X, Y] : [x, y]); }
      P.push({ pts, wide: n ? 1.5 + r() * .5 : 2.5 + r() * .5, g0 }); }); });
  //  short side cracks
  for (const p of P.slice()) for (let k = 2; k < p.pts.length - 1; ++k) if (r() < .34) { let [x, y] = p.pts[k], a = Math.atan2(y - p.pts[k - 1][1], x - p.pts[k - 1][0]) + (r() < .5 ? -1 : 1) * (.6 + r() * .6); const q = [[x, y]]; for (let n = 2 + r() * 5; n > 0; --n) { a += (r() - .5) * .7; const s = 7 + r() * 9, X = x + Math.cos(a) * s, Y = y + Math.sin(a) * s; if (! open_(X, Y) || ! open_((x + X) / 2, (y + Y) / 2)) break; q.push([x = X, y = Y]); } if (q.length > 2) P.push({ pts: q, wide: .95, g0: Math.min(.93, p.g0 + (1 - p.g0) * .66 * k / p.pts.length + .05) }); }
  return { P, points: a => P.flatMap(c => c.pts.slice(0, Math.ceil(c.pts.length * clamp((a - c.g0) / (1 - c.g0) * 1.5, 0, 1)))) };
}
//  a gap with depth: the edge away from the light is lit, the other in shadow, and at the bottom the next skin
function drawCracks (c, k) {                            // k = { net, a, next }
  const pale = plateDark() < .5, S = k.next && SKINS[k.next].show; c.save(); c.lineCap = "round"; c.lineJoin = "round";
  for (const [dx, dy, col, more] of [[-.5, -.7, ink("shade", pale ? .16 : .5), 1.8], [1.0, 1.25, ink("light", pale ? .95 : SKIN === SKINS.black ? .52 : .38), .6], [0, 0, ink("shade", pale ? .78 : 1), .3], [.15, .2, S && `rgb(${S})`, -1.0]]) { if (! col) continue; c.strokeStyle = col;
    for (const p of k.net.P) { const m = p.pts.length * clamp((k.a - p.g0) / (1 - p.g0) * 1.5, 0, 1), n = Math.floor(m); if (n < 2) continue; for (let i = 1; i < n; ++i) { const w = p.wide * (.86 + .34 * k.a) * Math.pow(1 - i / (n + 1), .42) * (.78 + .44 * ((i * 7919 % 13) / 13)) + more; if (w < .3) continue; c.lineWidth = w; c.beginPath(); c.moveTo(p.pts[i - 1][0] + dx, p.pts[i - 1][1] + dy); c.lineTo(p.pts[i][0] + dx, p.pts[i][1] + dy); c.stroke(); } } }
  c.restore();
}

/* ================================================================== who wears what, and when */
const Skins = (() => {
  const REDUCED = matchMedia("(prefers-reduced-motion: reduce)"), DEFAULTS = { skin: "black", wander: true, every: 4, part: SKIN_LIST.slice(), slow: null, secs: 20, cracks: null, hints: true, lang: "en", at: 0 };      // at: when the skin last changed, so that wandering goes on from one opening of the window to the next
  const P = Object.assign({}, DEFAULTS); let cur = "black", target = "black", ch = null, job = 0, seed = (Math.random() * 1e9) | 0, bag = [], next = null, wanderT = 0, healT = 0, held = null;
  const me = { P, noCard: false, get cur () { return cur; }, get target () { return target; }, get next () { return next; }, get changing () { return !! ch; }, get way () { return ch && ch.layers[ch.layers.length - 1].F.way; }, get p () { return ch ? ch.layers[ch.layers.length - 1].p : 0; }, REDUCED };
  const slow = me.slow = () => P.slow === null ? ! REDUCED.matches : P.slow, cracksOn = me.cracksOn = () => P.cracks === null ? ! REDUCED.matches : P.cracks;
  const save = () => NB.send({ k: "prefs", v: JSON.stringify(P) });

  me.load = text => { let o = {}; try { o = JSON.parse(text || "{}") || {}; } catch (e) {} for (const k in DEFAULTS) if (k in o) P[k] = o[k];
    P.part = Array.isArray(P.part) ? P.part.filter(n => SKINS[n]) : SKIN_LIST.slice(); P.every = clamp(+P.every || 4, 1, 30); P.secs = clamp(+P.secs || 20, 3, 120); P.at = Math.min(Date.now(), +P.at || 0); if (! SKINS[P.skin]) P.skin = "black"; cur = target = P.skin; SKIN = SKINS[cur]; draw(); wearing(cur); };
  function draw () { next = null; const can = P.part.filter(n => n !== target); if (! P.wander || ! can.length) return; bag = bag.filter(n => can.includes(n)); if (! bag.length) bag = can.slice(); next = bag.splice(Math.random() * bag.length | 0, 1)[0]; }

  /* ---- the page's own parts, one after another ---- */
  const plate = o => { o.plate = true; return o; };
  me.build = () => { const g = $("ground"); me.ground = plate(canvas(g, 0, 0, W, H, c => { if (picImg["panel-ground"]) c.drawImage(picImg["panel-ground"], 0, 0, W, H); })); me.cracked = plate(canvas(g, 0, 0, W, H, c => { if (C.a > 0 && C.net) drawCracks(c, { net: C.net, a: C.a, next }); }));
    const cv = me.stage = document.createElement("canvas"); cv.id = "stage"; cv.hidden = true; g.appendChild(cv); };
  me.repaint = async () => { const n = cur, all = ch ? [...new Set(ch.layers.map(l => l.skin))] : []; for (const a of all) if (a !== n) dress(a); const p = dress(n); picImg = PICS[n].img; CANV.forEach(o => { o.at = 0; o.go(); }); await p; if (cur === n) wearing(n, ...all); if (ch) me.dirty(true); };
  function strip () { deck.querySelectorAll("[class*=sk-]").forEach(e => { for (const n of SKIN_LIST) e.classList.remove("sk-" + n); }); CANV.forEach(o => o.skin = null); }
  const put = (e, n) => { for (const q of SKIN_LIST) if (q !== n) e.classList.remove("sk-" + q); e.classList.add("sk-" + n); };
  function arrive (n) { cur = target = n; SKIN = SKINS[n]; picImg = PICS[n].img; wearing(n); strip(); deck.classList.remove("changing", "turn"); C.a = 0; C.net = null; const old = ch; ch = null; CANV.forEach(o => { if (o.cv.offsetParent || o.plate) o.go(); });      // no longer changing, or the keyboard draws its pressed keys only
    if (old) { clearTimeout(old.timer); setTimeout(() => { if (! ch) me.stage.hidden = true; if (old.card && (! ch || ch.card !== old.card)) { old.card.end(); if (! ch) freshStage(); } }, 300); }
    for (const q in PICS) if (q !== n) { undress(PICS[q]); delete PICS[q]; } if (me.onArrive) me.onArrive(n); }
  function freshStage () { const n = document.createElement("canvas"); n.id = "stage"; n.hidden = true; me.stage.replaceWith(n); me.stage = n; }

  function items (L) {                                  // what is still to be reached, soonest first
    const out = [], n = L.skin, add = (e, t, f) => out.push([t + .0003, f, e]), mid = e => { const [x, y, w, h] = placed(e); return L.F.at(x + w / 2, y + h / 2); };
    for (const e of seen(TEXTS + "," + LIVES)) { const src = e.matches(".ptr") ? e.previousElementSibling : e; add(e, mid(src), () => put(e, n)); }
    for (const o of CANV) if (! o.plate && o.cv.offsetParent && ! o.cv.closest(".over")) add(o, o.w > 1000 ? .5 : mid(o.cv), () => { o.skin = n; o.go(); });
    if (keysC) for (let i = 0; i < KB.cnt; ++i) add({ skin: "" }, L.F.at(GEO.keys[0] + (i + .5) * GEO.keys[2] / KB.cnt, GEO.keys[1] + GEO.keys[3] * .8), drawKeys);
    if (L.F.turn) { add({ skin: "" }, L.F.turn - .24, () => turnText(true)); add({ skin: "" }, L.F.turn + .24, () => turnText(false)); }
    for (const e of [$("narrow"), $("redlight"), $("hint"), $("chart"), $("settings")]) if (e) add(e, .5, () => put(e, n));
    return out.filter(([, , e]) => ! (e.classList ? e.classList.contains("sk-" + n) : e.skin === n)).sort((a, b) => a[0] - b[0]);
  }
  me.skinAt = (x, y) => { if (! ch) return cur; for (let i = ch.layers.length - 1; i > 0; --i) if (ch.layers[i].p >= ch.layers[i].F.at(x, y)) return ch.layers[i].skin; return ch.layers[0].skin; };
  //  buttons were pressed, a tab was opened, the window has another size: the pictures are taken again
  let dirtyT = 0;
  me.dirty = now => { if (! ch || ! ch.card) return; clearTimeout(dirtyT); const f = () => { if (! ch || ! ch.card) return; expose(); reach(); show(); }; if (now) f(); else dirtyT = setTimeout(f, 40); };
  function expose () {
    const k = ch.card, cv = me.stage; cv.width = Math.ceil(W * SC); cv.height = Math.ceil(H * SC); for (const q in ch.tex) k.drop(ch.tex[q]); ch.tex = {}; (ch.pages || []).forEach(p => k.drop(p.t)); ch.pages = [];
    for (const [i, l] of ch.layers.entries()) { const id = i ? l.skin : "base"; if (! ch.tex[id]) ch.tex[id] = k.plate(bake(l.skin, i ? null : ch.cracks)); if (i && ! l.tex) l.tex = k.field(l.F); }
    let from = ch.tex.base; for (let i = 1; i < ch.layers.length - 1; ++i) { const l = ch.layers[i], pg = k.page(cv.width, cv.height); k.mix(from, ch.tex[l.skin], l.tex, l.p, l.F.way, crust(l.skin), pg); ch.pages.push(pg); from = pg.t; } ch.from = from; ch.items = items(ch.layers[ch.layers.length - 1]);
  }
  const crust = n => SKINS[n].show;
  function reach () { const p = me.p; while (ch.items.length && ch.items[0][0] <= p) ch.items.shift()[1](); }
  function show () { const l = ch.layers[ch.layers.length - 1]; ch.card.mix(ch.from, ch.tex[l.skin], l.tex, l.p, l.F.way, crust(l.skin)); }
  const rate = () => P.secs < 6 ? 60 : P.secs < 12 ? 30 : SKIN_WAYS[target].way === "fade" ? 11 : 15;
  function step (now) {
    if (! ch) return; const l = ch.layers[ch.layers.length - 1], dt = Math.min(.25, (now - ch.last) / 1000); ch.last = now; if (held === null) l.p += dt / P.secs * 1.04; else l.p = held;
    if (l.p >= 1.02) { arrive(l.skin); return; }
    if (ch.card) show(); reach(); ch.timer = setTimeout(() => requestAnimationFrame(step), held !== null ? 200 : Math.max(0, 1000 / rate() - 9));
  }

  async function begin (n) {
    const my = ++job; target = n; await loadDecals(); await dress(n); if (my !== job) return; await new Promise(r => setTimeout(r, 0)); if (my !== job) return;
    const places = seen("[data-pic$=-body],.keyc,#attackBtn,[data-pic=display-bezel],.well,.draw,#keys").map(e => [...placed(e), /-body$/.test(e.dataset.pic || "")]), cr = C.a > 0 && C.net ? { net: C.net, a: C.a, next } : null;
    const F = arrival(SKIN_WAYS[n].way, places, cr ? cr.net.points(cr.a) : [], ++seed); if (F.way === "fade") { const t = F.turn = turnOf(cur, n); F.at = () => t; } settle(F, pieces(), seed); const L = { skin: n, F, p: 0 };
    if (! ch) { let card = null; try { card = cardOf(me.stage); } catch (e) { me.trouble = String(e); } if (! card) return plain(n);
      ch = { card, layers: [{ skin: cur }], tex: {}, cracks: cr, last: 0 }; me.stage.addEventListener("webglcontextlost", e => { if (ch && ch.card === card) { ++job; e.preventDefault(); const t = target; clearTimeout(ch.timer); ch.card = null; plain(t); } });
    } else { clearTimeout(ch.timer); if (! ch.card) return plain(n); if (ch.layers.length > 4) ch.layers.splice(0, 2, { skin: ch.layers[1].skin }); }
    wearing(cur, ...ch.layers.map(l => l.skin), n); ch.layers.push(L); expose(); show(); reach(); me.stage.hidden = false; deck.classList.add("changing"); C.a = 0; C.net = null; me.cracked.go(); drawKeys();
    ch.last = performance.now(); requestAnimationFrame(step);
  }
  //  no graphics card: the new plate comes up over the old one, by the page itself
  function plain (n) {
    const cv = bake(n, null); cv.id = "stage"; cv.style.cssText = `opacity:0;transition:opacity ${P.secs}s linear`; const base = ch ? me.skinAt(1, 1) : cur, turn = turnOf(base, n, true), F = { way: "fade", at: () => turn }; me.stage.replaceWith(cv); me.stage = cv;
    ch = { card: null, layers: [{ skin: base }, { skin: n, F, p: 0 }], last: performance.now() }; wearing(cur, ...SKIN_LIST.filter(q => PICS[q])); const u = bake(base, null); u.id = "under"; const g = $("ground"), was = $("under"); if (was) was.remove(); g.insertBefore(u, cv); deck.classList.add("changing", "turn"); C.a = 0; C.net = null; me.cracked.go(); drawKeys(); ch.items = items(ch.layers[1]);
    void cv.offsetWidth; cv.style.opacity = 1; const my = job; ch.timer = setTimeout(() => { if (my !== job || ! ch) return; ch.layers[1].p = turn + .01; ch.items.forEach(i => i[1]()); ch.items = []; ch.timer = setTimeout(() => { if (my !== job) return; arrive(n); setTimeout(() => { u.remove(); if (! ch) freshStage(); }, 320); }, P.secs * 1000 * (1 - turn) + 60); }, P.secs * 1000 * turn);
  }
  me.to = async (n, now) => {
    if (! SKINS[n] || n === target && (ch || cur === n)) return; P.skin = n; P.at = Date.now(); save(); clearTimeout(healT);
    if (now || ! slow()) { const my = ++job; target = n; await loadDecals(); await dress(n); if (my === job) { arrive(n); after_(); } return; }
    await begin(n); after_();
  };
  function after_ () { draw(); arm(); if (me.onArrive) me.onArrive(target); }

  /* ---- wandering: one timer, minutes long, and only while there is a window to look at ---- */
  function arm () { clearTimeout(wanderT); wanderT = 0; if (! P.wander || document.hidden || ! next) return; wanderT = setTimeout(() => { if (next) me.to(next); else arm(); }, due()); }
  const due = () => { const min = me.minute || 60000, all = P.every * min; return Math.max(Math.min(all, min / 3), all - (P.at ? Date.now() - P.at : 0)); };      // not in the first moments after the window opens
  me.start = () => { arm(); if (! P.at) { const t = Date.now(); setTimeout(() => { if (! P.at) { P.at = t; save(); arm(); } }, 30000); } document.addEventListener("visibilitychange", arm); REDUCED.addEventListener("change", () => { if (me.onArrive) me.onArrive(cur); }); };

  //  only those that are ticked: with one it goes there and stays, with two it goes to and fro.  Switched on with none ticked,
  //  all take part; and the first change comes soon, so that it is seen to work
  me.pref = o => { const was = P.wander; for (const k in o) if (k in DEFAULTS) P[k] = o[k];
    if (! was && P.wander) { if (! P.part.length) o.part = P.part = SKIN_LIST.slice(); P.at = Date.now() - 31 * 60000; } P.every = clamp(P.every, 1, 30); P.secs = clamp(P.secs, 3, 120); save(); if ("wander" in o || "part" in o) { draw(); if (C.a) me.cracked.go(); } if ("cracks" in o && ! cracksOn() && C.a) { C.a = 0; C.net = null; me.cracked.go(); }
    if (was && ! P.wander) me.to("black"); arm(); heal(); if (me.onArrive) me.onArrive(cur); };
  me.calm = () => { for (const k of ["wander", "slow", "cracks"]) P[k] = false; next = null; C.a = 0; C.net = null; me.cracked.go(); clearTimeout(wanderT); clearTimeout(healT); save(); if (target !== "black" || ch) me.to("black", true); if (me.onArrive) me.onArrive("black"); };
  me.isCalm = () => ! P.wander && ! slow() && ! cracksOn();
  me.hold = p => { held = p; if (ch && p !== null) { ch.layers[ch.layers.length - 1].p = p; if (ch.card) show(); reach(); } };   // for pictures of a change

  /* ---- loudness: half a minute of it, never one hit ---- */
  const C = me.C = { loud: 0, a: 0, drawn: 0, net: null, t: 0 }, FULL = 300;     // seconds at full loudness until no more cracks come
  me.hear = (pk, now) => { const dt = Math.min(60, (now - (C.t || now)) / 1000); C.t = now; C.loud *= dt > 1 ? Math.exp(-dt / 30) : 1; C.loud += (Math.min(1, pk) - C.loud) * Math.min(1, Math.min(dt, .2) / 30); if (ch || ! cracksOn() || C.loud < .30) return;
    C.due = (C.due || 0) + Math.min(dt, .2) * (C.loud - .30) / .7 / FULL; if (C.due >= .03) { C.due = 0; me.crack(C.a + .03); } };
  me.crack = a => { if (! C.net) C.net = crackNet(++seed); C.a = clamp(a, 0, 1); me.cracked.go(); heal(); };
  function heal () { clearTimeout(healT); if (! C.a || P.wander) return; healT = setTimeout(() => { if (! ch && performance.now() - C.t > 15000 || C.loud < .12) { C.a = C.a <= .03 ? 0 : C.a - .03; if (! C.a) C.net = null; me.cracked.go(); } heal(); }, me.minute ? me.minute / 3 : 20000); }
  return me;
})();

/* ================================================================== the settings window */
function buildSettings () {
  const w = put(el("over", deck), [214, 80, 972, 372]); w.id = "settings"; w.hidden = true; const at_ = (d, x, y, ww, h) => put(d, [x, y, ww, h]), U = [];
  const flow = (p, text, f, h) => { const b = document.createElement("button"); b.className = "keyc sm pic"; b.textContent = text; b.onclick = f; if (h) b.dataset.h = h; b.style.backgroundImage = "var(--g-key-up)"; p.appendChild(b); return b; };
  const lit = (b, on) => { b.classList.toggle("on", on); b.style.backgroundImage = `var(--g-key-${on ? "down" : "up"})`; b.setAttribute("aria-pressed", on); };
  const word = (p, cls, t, x, y) => { const d = el(cls, p, t); d.style.left = x + "px"; d.style.top = y + "px"; return d; };
  const page = {}, tabs = {}; let shown_ = "skins", stale = true;
  [["skins", "SKINS", 28], ["window", "WINDOW", 124]].forEach(([id, t, x]) => { const p = page[id] = at_(el("", w), 0, 44, 972, 330); p.dataset.page = id; p.className = "page"; const b = document.createElement("button"); b.className = "tab"; b.innerHTML = t + "<i></i>"; b.dataset.h = "set-" + id; b.style.cssText = `left:${x}px;top:16px;height:26px;padding-bottom:7px`; b.onclick = () => turn(id); w.appendChild(b); tabs[id] = b; });
  const turn = id => { shown_ = id; hideHint(); for (const t in page) { page[t].hidden = t !== id; tabs[t].classList.toggle("on", t === id); } if (id === "skins") looks(); };
  at_(flow(w, "CLOSE", () => settings(false), "set-close"), 872, 13, 72, 28);
  /* ---- skins ---- */
  const S1 = page.skins, card = {}; SKIN_LIST.forEach((n, i) => { const x = 28 + i * 186, c = document.createElement("button"); c.className = "look"; c.dataset.h = "set-look"; c.dataset.skin = n; at_(c, x, 8, 172, 120); c.onclick = () => { Skins.to(n); show(); }; S1.appendChild(c);
    word(S1, "lab", n.toUpperCase(), x, 137); const t = document.createElement("button"); t.className = "tickb"; t.dataset.h = "set-part"; t.innerHTML = "<i></i>TAKES PART"; t.style.cssText = `left:${x - 4}px;top:172px`; t.onclick = () => { const q = Skins.P.part; Skins.pref({ part: SKIN_LIST.filter(m => m === n ? ! q.includes(n) : q.includes(m)) }); }; S1.appendChild(t); card[n] = [c, t]; });
  const bar = (x, h, lo, hi, st, get, set, text) => { const i = document.createElement("input"); i.type = "range"; i.className = "sld"; i.min = lo; i.max = hi; i.step = st; i.dataset.h = h; i.setAttribute("aria-label", h); at_(i, x, 268, 170, 18); S1.appendChild(i); const v = word(S1, "say", "", x, 292); i.oninput = () => { v.textContent = text(+i.value); }; i.onchange = () => { set(+i.value); i.blur(); }; U.push(() => { if (document.activeElement !== i) i.value = get(); v.textContent = text(+i.value); }); return i; };
  const sw = (x, t, h, get, set) => { word(S1, "lab", t, x, 232); const b = at_(flow(S1, "", () => set(! get()), h), x + 118, 224, 52, 28); U.push(() => { lit(b, get()); b.textContent = get() ? "ON" : "OFF"; }); return b; };
  const ln = at_(el("cut", S1), 28, 208, 916, 1);
  sw(28, "WANDER", "set-wander", () => Skins.P.wander, v => Skins.pref({ wander: v })); const b1 = bar(28, "set-every", 1, 30, 1, () => Skins.P.every, v => Skins.pref(Skins.P.wander ? { every: v } : { every: v, wander: true }), v => v + " min");
  sw(262, "SLOW CHANGE", "set-slow", Skins.slow, v => Skins.pref({ slow: v })); const b2 = bar(262, "set-secs", 3, 120, 1, () => Skins.P.secs, v => Skins.pref(Skins.slow() ? { secs: v } : { secs: v, slow: true }), v => v < 60 ? v + " s" : Math.floor(v / 60) + " min" + (v % 60 ? " " + v % 60 + " s" : ""));
  sw(496, "CRACKS", "set-cracks", Skins.cracksOn, v => Skins.pref({ cracks: v })); 
  const cb = at_(flow(S1, "CALM", () => Skins.calm(), "set-calm"), 772, 224, 172, 28);
  U.push(() => { lit(cb, Skins.isCalm()); b1.classList.toggle("idle", ! Skins.P.wander); b2.classList.toggle("idle", ! Skins.slow()); for (const n of SKIN_LIST) { card[n][0].classList.toggle("on", n === Skins.target); card[n][1].classList.toggle("on", Skins.P.part.includes(n)); card[n][1].setAttribute("aria-pressed", Skins.P.part.includes(n)); } });
  /* ---- window ---- */
  const S2 = page.window; word(S2, "lab", "HINTS", 28, 24); const hb = at_(flow(S2, "", () => { S.hints = ! S.hints; Skins.pref({ hints: S.hints }); hideHint(); }, "set-hints"), 146, 16, 52, 28); U.push(() => { lit(hb, S.hints); hb.textContent = S.hints ? "ON" : "OFF"; });
  word(S2, "lab", "SIZE", 28, 72); const sz = [60, 80, 100, 125, 150, 200].map((v, i) => [v, at_(flow(S2, v + " %", () => NB.send({ k: "size", w: Math.round(W * v / 100) }), "set-size"), 146 + i * 72, 64, 66, 28)]); U.push(() => sz.forEach(([v, b]) => lit(b, Math.abs(innerWidth / W * 100 - v) < 1.5)));
  word(S2, "lab", "LANGUAGE", 28, 120); [["ENGLISH", "en", 146], ["DANSK", "da", 240]].forEach(([t, v, x]) => { const b = at_(flow(S2, t, () => { if (Skins.P.lang === v) return; Skins.pref({ lang: v }); setTimeout(() => location.reload(), 150); }, "set-lang"), x, 112, 88, 28); b.dataset.raw = "1"; U.push(() => lit(b, Skins.P.lang === v)); });
  const show = () => { if (! w.hidden) U.forEach(f => f()); }; Skins.onArrive = show; addEventListener("resize", () => setTimeout(show, 200));
  //  the pictures are taken when somebody looks, one at a time
  let round = 0; const looks = () => { const my = ++round, todo = SKIN_LIST.slice(), one = () => { const n = todo.shift(); if (! n || my !== round || w.hidden) return; const p = portrait(n, 172); p.className = "face"; const c = card[n][0], old = c.querySelector(".face"); if (old) old.remove(); c.appendChild(p); setTimeout(one, 0); }; setTimeout(one, 30); };
  settings = on => { hideHint(); closeMenu(); if (on) chart(false); w.hidden = ! on; $("gear").classList.toggle("on", on); $("gear").style.backgroundImage = `var(--g-key-${on ? "down" : "up"})`; Skins.dirty(); if (on) { turn(shown_); show(); } else if (document.activeElement) document.activeElement.blur(); };
}
let settings = () => {};

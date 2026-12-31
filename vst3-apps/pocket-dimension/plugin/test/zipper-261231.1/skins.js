/*  POCKET DIMENSION - every colour and every number that makes a material.  The drawings and the style sheet take them from
    here and nowhere else: ink(name, opacity) in a drawing, the variable of that name in the style sheet.  A second skin is a
    second table with the same names.                                                                                 */
const SKINS = {
  violet: {
    page: [16, 14, 21], shade: [4, 3, 9], light: [255, 238, 228],
    // cloth: the colour, its raised threads, the holes between them
    cloth: [38, 34, 47], clothUp: [58, 52, 70], clothLow: [21, 18, 28], fold: [12, 10, 17],
    // sewing thread
    thread: [206, 164, 144], threadUp: [246, 208, 188], threadLow: [104, 74, 68], threadOff: [70, 62, 82],
    // what the pocket opens onto
    deep: [29, 27, 74], deepest: [8, 7, 22], haze: [96, 84, 196], lining: [146, 134, 224], lamp: [242, 184, 160], far: [124, 108, 232], near: [255, 236, 222],
    // zip, snaps, wheels: one dark nickel
    metalTop: [196, 186, 190], metalUp: [132, 124, 132], metalMid: [74, 69, 78], metalLow: [34, 31, 38], metalEdge: [236, 226, 224],
    // recesses and small parts sewn on
    well: [13, 11, 20], wellUp: [23, 20, 34], patchTop: [54, 48, 66], patchLow: [40, 36, 50], patchOn: [242, 184, 160], patchOnLow: [220, 152, 130], onText: [30, 20, 28],
    text: [240, 230, 226], text2: [198, 186, 194], text3: [170, 158, 172], value: [246, 194, 172], grid: [150, 140, 200], other: [128, 116, 206], over: [255, 120, 104],
    key0: [236, 226, 220], key1: [212, 200, 196], key2: [160, 148, 150], keyOn0: [250, 206, 186], keyOn1: [236, 170, 146], keyInk: [58, 46, 56],
    blk0: [54, 48, 60], blk1: [24, 21, 30], blkOn0: [206, 146, 126], blkOn1: [150, 98, 86], overlay: [30, 27, 38],
    rack: [64, 224, 208]                                // the shared effects rack keeps its own colour
  }
};
//  numbers of the materials: size of the weave in panel units, how uneven it is, how strongly the light catches it
const MATERIAL = { weave: 3, uneven: .34, relief: .62, stitch: 7.4, gap: 3.1, tooth: 8.4 };

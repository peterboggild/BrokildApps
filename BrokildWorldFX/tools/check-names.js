/*  One product, one name.

    Every Brokild plugin's patch folder must be named EXACTLY what the DAW
    calls the plugin — its PRODUCT_NAME — because that is the only name a user
    ever sees. When the two drift apart, the user's question is "where did my
    presets go", and the answer is a folder named something they have never
    been shown. Photo-Synth shipped as "Photo-Synth2" and kept its patches in
    "Photo-Synth 2"; nothing else disagreed, which is precisely how a single
    exception survives.

        node tools/check-names.js

    Exits non-zero if any plugin's patchFolder() name differs from its
    PRODUCT_NAME, or if a patch folder exists on disk that no plugin claims.  */
"use strict";
const fs = require("fs");
const path = require("path");

const B = "C:/Users/peter/b";
const DOCS = "C:/Users/peter/Documents/Brokild patches";
/*  A bare string is a tree under b\. An object carries its own root, for the two
    plugins whose source lives in the WEBSITE repo instead - without them the
    checker cannot read their PRODUCT_NAME and calls their patch folders
    unclaimed, which is the checker not knowing where to look rather than a
    naming fault. */
const SITE = "C:/Users/peter/Dropbox/ACTIVITIES/00 VSCODE/BrokildApps";
const DIRS = ["ArtefactB2311_1", "ArtefactB2311", "ArtefactB2311_67", "ArtefactB2311_104",
              { name: "BlackRider", root: SITE + "/vst3-apps/black-rider/plugin" }, "BladeRuiner",
              "EscapeRoom", "FullMetalRacket", "Hairfryer",
              "MarsWars", "PhotoSynth", "HighTide", "BrainScan", "ThinWalls", "Nineteen84", "ThirtyThousandYears",
              { name: "CloneWars(site)",    root: SITE + "/vst3-apps/clone-wars/plugin" },
              { name: "Legion",             root: SITE + "/vst3-apps/legion/plugin" },
              { name: "RiteOfPassage",      root: SITE + "/vst3-apps/rite-of-passage/plugin" },
              { name: "Kickstart",          root: SITE + "/vst3-apps/kickstart/plugin" },
              { name: "SnareTactics",       root: SITE + "/vst3-apps/snare-tactics/plugin" },
              { name: "HatsOff",            root: SITE + "/vst3-apps/hats-off/plugin" },
              { name: "ATom",               root: SITE + "/vst3-apps/atom/plugin" },
    { name: "GravityWell",        root: SITE + "/vst3-apps/gravity-well/plugin" },
    { name: "PocketDimension",    root: SITE + "/vst3-apps/pocket-dimension/plugin" },
    { name: "Angst",              root: SITE + "/vst3-apps/angst/plugin" },
    { name: "Syre",               root: SITE + "/vst3-apps/syre/plugin" },
    { name: "OrganDonor",         root: SITE + "/vst3-apps/organ-donor/plugin" },
    { name: "MixalotTracks",      root: SITE + "/vst3-apps/drumeq/plugin" },
    { name: "MixalotBus",         root: SITE + "/vst3-apps/bus-strip/plugin" },
    { name: "MixalotMixMaster",   root: SITE + "/vst3-apps/mix-master/plugin" },
    { name: "MixalotLoud",        root: SITE + "/vst3-apps/mixalot-loud/plugin" },
  { name: "Beetmachine",        root: SITE + "/vst3-apps/beetmachine/plugin" }];

/*  Black Rider Live plays Black Rider's own patches, on purpose (Peter: "it
    should have the same presets"), so it has no folder of its own name. */
const SHARES = { "Black Rider Live": "Black Rider" };

let bad = 0;
const claimed = new Set();

for (const entry of DIRS) {
  const d = typeof entry === "string" ? entry : entry.name;
  const root = typeof entry === "string" ? path.join(B, d) : entry.root;
  const cml = path.join(root, "CMakeLists.txt");
  if (!fs.existsSync(cml)) { console.log("  " + d.padEnd(18) + "no CMakeLists"); continue; }
  //  one CMakeLists can make SEVERAL products (Mixalot: Drum and Mixalot: Guitar
  //  from one source) - every PRODUCT_NAME must have its own
  //  patch folder of the same name, and every patch folder its product
  const products = [...fs.readFileSync(cml, "utf8").matchAll(/PRODUCT_NAME\s+"([^"]+)"/g)].map(m => m[1]);
  if (products.length > 1) {
    const folders = new Set(), formerAll = new Set();
    for (const srcDir of [path.join(root, "Source"), path.join(root, "src")]) {
      if (!fs.existsSync(srcDir)) continue;
      for (const f of fs.readdirSync(srcDir)) {
        if (!/\.(cpp|h)$/.test(f)) continue;
        const t = fs.readFileSync(path.join(srcDir, f), "utf8");
        for (const m of t.matchAll(/(?:p|houseP)atchFolder\s*\(\s*"([^"]+)"/g)) folders.add(m[1]);
        for (const fm of t.matchAll(/patchFolder\s*\([^;]*?\{\s*("(?:[^"\\]|\\.)*"(?:\s*,\s*"(?:[^"\\]|\\.)*")*)\s*\}\s*\)\s*;/gs))
          for (const p of (fm[1].match(/"(?:[^"\\]|\\.)*"/g) || [])) formerAll.add(p.slice(1, -1));
      }
    }
    folders.forEach(x => claimed.add(x)); formerAll.forEach(x => claimed.add(x));
    for (const product of products) {
      const ok = folders.has(SHARES[product] || product);
      const extra = [...folders].filter(x => !products.includes(x));
      if (!ok || extra.length) bad++;
      console.log("  " + d.padEnd(18) + product.padEnd(22) + ("patches: " + (ok ? SHARES[product] || product : "(none)")).padEnd(34)
        + (ok && !extra.length ? "ok" : "*** MISMATCH ***" + (extra.length ? " (folder " + extra.join(", ") + " has no product)" : "")));
    }
    continue;
  }
  const product = products.length ? products[0] : null;

  let folder = null, former = [];
  // Source/ in most trees, src/ in the ones written in the website repo
  for (const srcDir of [path.join(root, "Source"), path.join(root, "src")]) {
    if (!fs.existsSync(srcDir)) continue;
    for (const f of fs.readdirSync(srcDir)) {
      if (!/\.(cpp|h)$/.test(f)) continue;
      const t = fs.readFileSync(path.join(srcDir, f), "utf8");
      const m = t.match(/(?:p|houseP)atchFolder\s*\(\s*"([^"]+)"/);
      if (m && !folder) folder = m[1];
      //  former names live in the 4th argument, as a brace list of strings
      const fm = t.match(/patchFolder\s*\([^;]*?\{\s*("(?:[^"\\]|\\.)*"(?:\s*,\s*"(?:[^"\\]|\\.)*")*)\s*\}\s*\)\s*;/s);
      if (fm && !former.length) {
        const parts = fm[1].match(/"(?:[^"\\]|\\.)*"/g) || [];
        former = parts.map(p => p.slice(1, -1)).filter(p => !p.startsWith("\\\""));
      }
    }
  }
  if (folder) claimed.add(folder);
  for (const f of former) claimed.add(f);

  const ok = product && folder && product === folder;
  if (!ok && folder) bad++;
  console.log("  " + d.padEnd(18)
    + (product || "?").padEnd(22)
    + (folder ? ("patches: " + folder) : "no patchFolder call").padEnd(34)
    + (folder ? (ok ? "ok" : "*** MISMATCH ***") : ""));
}

if (fs.existsSync(DOCS)) {
  const orphans = fs.readdirSync(DOCS, { withFileTypes: true })
    .filter(e => e.isDirectory() && !claimed.has(e.name)).map(e => e.name);
  if (orphans.length) {
    console.log("\n  patch folders on disk that no plugin claims:");
    orphans.forEach(o => console.log("      " + o));
    bad += orphans.length;
  }
}
console.log(bad ? "\n" + bad + " problem(s)" : "\nall names consistent");
process.exit(bad ? 1 : 0);

/* Web-Tick P61-P76 (Patch 320, Reparatur von 310): 310s
   Glow-Schreiblisten-Cache und Puls-Memo werden nicht
   uebernommen (flache Marke fuer tiefen Tausch blind;
   korrekte Vollvalidierung und Memo-Funktionsaufruf im
   Benchmark langsamer als Original-Traverse bzw. direktes
   Math.sin, s. BERICHT.md). src/hesepe_world.js bleibt daher
   die Vorlage unveraendert. Geprueft werden: (1) Nur-Patch-
   Invarianten mit absoluten Formeln; (2) Mutations-Tests je
   Pfeiler gegen eine unabhaengige Traverse-Simulation im
   Test: Blatt-/Unterbaumtausch bei gleicher Kinderzahl per
   normalem remove/add, neu markierte/entmarkierte Meshes,
   Materialtausch (auch nicht-emissiv -> emissiv), Add/Remove
   - ohne jedes Bypass-Flag muss das Ergebnis der Simulation
   (Original-Semantik) entsprechen, inkl. Sentinel-Negativ-
   kontrollen (abgetrennte Materialien/Knoten bleiben
   ungeschrieben, neue Flaechen vorher ungeschrieben). Diese
   Faelle schlagen gegen den 310-Cache fehl;
   (3) Rad-/Segel-Fallback, Capture-Tausch und spaete
   wheelGroup/sailsGroup; (4) optionaler Differenzialvergleich
   gegen das Original (nur ueber ASYLHEIM_ORIGINAL, kein
   fester Pfad); (5) Traverse-Zaehlung (Patch traversiert wie
   das Original, kein Cache) und Benchmark nur als Anzeige
   (keine Zeit-Assertion).
   Alle Pfade sind relativ zum Paket (../src, ../vendor).
   Lauf: node _test/webtick_p61_p76.test.mjs (aus 320-webtick/
   bzw. der eingebauten App-Wurzel). */
import { existsSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import * as THREE from '../vendor/three.module.min.js';
import * as Patched from '../src/hesepe_world.js';

let passed = 0;
let failed = 0;
function check(name, cond) {
  if (cond) { passed++; console.log(`PASS ${name}`); }
  else { failed++; console.log(`FAIL ${name}`); }
}
function sameValue(a, b) {
  if (Object.is(a, b)) return true;
  if (typeof a !== 'object' || typeof b !== 'object' || !a || !b) return false;
  const ka = Object.keys(a);
  const kb = Object.keys(b);
  if (ka.length !== kb.length) return false;
  return ka.every((k) => Object.hasOwn(b, k) && sameValue(a[k], b[k]));
}

const originalPath = process.env.ASYLHEIM_ORIGINAL || null;
let Original = null;
if (originalPath && existsSync(originalPath)) {
  Original = await import(pathToFileURL(originalPath).href);
} else {
  console.log('HINWEIS ASYLHEIM_ORIGINAL nicht gesetzt/gefunden; Differenzialteil uebersprungen, Mutations-Oracle (Traverse-Simulation) greift');
}

const zeroH = () => 0;
/* [id, create, update, kind, glowFlags, captureFlag] */
const PILLARS = [
  ['P61', 'createWatermillP61', 'updateWatermillP61', 'dt', ['isWatermillP61Window', 'isWatermillP61Reflector'], 'isWatermillP61Wheel'],
  ['P62', 'createFarmShopP62', 'updateFarmShopP62', 'none', ['isFarmShopP62Sign', 'isFarmShopP62Window', 'isFarmShopP62LanternHead'], null],
  ['P63', 'createBlacksmithP63', 'updateBlacksmithP63', 'none', ['isBlacksmithP63Sign', 'isBlacksmithP63LanternHead', 'isBlacksmithP63ForgeFire'], null],
  ['P64', 'createStellwerkP64', 'updateStellwerkP64', 'step', ['isStellwerkP64Glow', 'isStellwerkP64RedGlow'], null],
  ['P65', 'createWasserturmP65', 'updateWasserturmP65', 'step', ['isWasserturmP65Glow'], null],
  ['P66', 'createBauhofP66', 'updateBauhofP66', 'step', ['isBauhofP66Glow'], null],
  ['P67', 'createWindmuehleP67', 'updateWindmuehleP67', 'dt', ['isWindmuehleP67Glow'], 'isWindmuehleP67Sails'],
  ['P68', 'createFreibadP68', 'updateFreibadP68', 'step', ['isFreibadP68Glow'], null],
  ['P69', 'createZiegeleiP69', 'updateZiegeleiP69', 'step', ['isZiegeleiP69Glow'], null],
  ['P70', 'createMolkereiP70', 'updateMolkereiP70', 'step', ['isMolkereiP70Glow'], null],
  ['P71', 'createReitstallP71', 'updateReitstallP71', 'step', ['isReitstallP71Glow'], null],
  ['P72', 'createSaegewerkP72', 'updateSaegewerkP72', 'step', ['isSaegewerkP72Glow'], null],
  ['P73', 'createGaertnereiP73', 'updateGaertnereiP73', 'step', ['isGaertnereiP73Glow'], null],
  ['P74', 'createImkereiP74', 'updateImkereiP74', 'step', ['isImkereiP74Glow'], null],
  ['P75', 'createMostereiP75', 'updateMostereiP75', 'step', ['isMostereiP75Glow'], null],
  ['P76', 'createToepfereiP76', 'updateToepfereiP76', 'step', ['isToepfereiP76Glow'], null]
];
function callUpdate(mod, pillar, root, dt, hour, elapsed) {
  const fn = mod[pillar[2]];
  if (pillar[3] === 'none') return fn(root, hour, elapsed);
  return fn(root, dt, hour, elapsed);
}
function totalFaces(r) {
  return Object.entries(r).filter(([k]) => k.endsWith('Faces') || k === 'lanternHeads')
    .reduce((s, [, v]) => s + v, 0);
}
function isEmissiveMat(m) {
  return !!(m && ('emissiveIntensity' in m));
}
function isGlowNode(o, flags) {
  return !!(o && o.userData && o.material && isEmissiveMat(o.material)
    && flags.some((f) => o.userData[f]));
}
/* Pre-order-Walk ueber .children mit Tiefe (Wurzel = 0). */
function walk(root, cb) {
  const rec = (node, parent, depth) => {
    if (!node || (typeof node !== 'object' && typeof node !== 'function')) return;
    cb(node, parent, depth);
    const kids = Array.isArray(node.children) ? node.children : [];
    for (let i = 0; i < kids.length; i++) rec(kids[i], node, depth + 1);
  };
  rec(root, null, 0);
}
function glowValues(root, flags) {
  const vals = [];
  root.traverse((o) => {
    if (isGlowNode(o, flags)) vals.push(o.material.emissiveIntensity);
  });
  return vals;
}
function glowEntries(root, flags) {
  const out = [];
  walk(root, (node, parent, depth) => {
    if (isGlowNode(node, flags)) out.push({ node, parent, depth });
  });
  return out;
}
function deepestGlow(root, flags, soleFlag) {
  let best = null;
  for (const e of glowEntries(root, flags)) {
    if (!e.parent) continue;
    if (soleFlag) {
      const on = flags.filter((f) => e.node.userData[f]);
      if (on.length !== 1 || on[0] !== soleFlag) continue;
    }
    if (!best || e.depth > best.depth) best = e;
  }
  return best;
}
function remainingGlowMats(tree, flags) {
  const mats = new Set();
  walk(tree, (node) => {
    if (isGlowNode(node, flags)) mats.add(node.material);
  });
  return mats;
}

/* ---- Mutations-Oracle: unabhaengige Simulation der Vorlage ----
   Die Intensitaet je Flag-Kategorie stammt aus dem Warmup-
   Rueckgabewert (mutationenunabhaengig, gleiche Argumente);
   Zaehler und finale Materialwerte werden hier durch einen
   eigenen Traverse-Lauf nach Original-Schreibreihenfolge
   simuliert und mit dem Ergebnis des Patch-Aufrufs verglichen. */
const MUT_DT = 0.016, MUT_HOUR = 22, MUT_ELAPSED = 1.37;
function pillarValues(pillar, ret) {
  const g = ret.glowIntensity;
  switch (pillar[0]) {
    case 'P61': return [g, g];
    case 'P62': return [g, ret.windowIntensity, g];
    case 'P63': return [g, g, ret.fireIntensity];
    case 'P64': return [g, g];
    default: return [g];
  }
}
function countFields(pillar) {
  switch (pillar[0]) {
    case 'P61': return ['windowFaces', 'reflectorFaces'];
    case 'P62': return ['signFaces', 'windowFaces', 'lanternHeads'];
    case 'P63': return ['signFaces', 'lanternHeads', 'fireFaces'];
    case 'P64': return ['glowFaces', 'redFaces'];
    default: return ['glowFaces'];
  }
}
function oracleSim(tree, pillar, values) {
  const flags = pillar[4];
  const counts = new Array(flags.length).fill(0);
  const matValues = new Map();
  tree.traverse((o) => {
    if (!o || !o.userData || !o.material || !isEmissiveMat(o.material)) return;
    for (let j = 0; j < flags.length; j++) {
      if (o.userData[flags[j]]) {
        counts[j]++;
        matValues.set(o.material, values[j]);
      }
    }
  });
  return { counts, matValues };
}
function matsMatchSim(tree, pillar, sim) {
  const flags = pillar[4];
  const actual = new Map();
  tree.traverse((o) => {
    if (isGlowNode(o, flags)) actual.set(o.material, o.material.emissiveIntensity);
  });
  if (actual.size !== sim.matValues.size) return false;
  for (const [mat, v] of sim.matValues) {
    if (!actual.has(mat) || !Object.is(actual.get(mat), v)) return false;
  }
  return true;
}
function mutationCase(pillar, name, mutate) {
  const [id, createName, , , flags] = pillar;
  const tree = Patched[createName](zeroH);
  const warm = callUpdate(Patched, pillar, tree, MUT_DT, MUT_HOUR, MUT_ELAPSED);
  const totalBefore = totalFaces(warm);
  const values = pillarValues(pillar, warm);
  const info = mutate(tree, pillar, totalBefore);
  const sim = oracleSim(tree, pillar, values);
  const r = callUpdate(Patched, pillar, tree, MUT_DT, MUT_HOUR, MUT_ELAPSED);
  let verifyOff = null;
  if (info && typeof info.verifyOff === 'function') {
    try { verifyOff = info.verifyOff(tree, r); } catch { verifyOff = false; }
  }
  const fields = countFields(pillar);
  const countsOk = fields.every((f, j) => r[f] === sim.counts[j]);
  const ok = countsOk && matsMatchSim(tree, pillar, sim);
  check(`${id} ${name}: Ergebnis=Vorlage-Simulation ohne Bypass`, ok);
  if (!ok) {
    console.log(`  Detail r=${JSON.stringify(r)} simCounts=${JSON.stringify(sim.counts)}`);
  }
  if (info && info.preOk !== null && info.preOk !== undefined) {
    check(`${id} ${name}: Negativkontrolle Vorzustand ungeschrieben`, info.preOk === true);
  }
  if (verifyOff !== null && verifyOff !== undefined) {
    check(`${id} ${name}: Negativkontrolle Sentinel nach Tick`, verifyOff === true);
  }
  return { tree, r, totalBefore };
}
function newGlowMesh(flag, sentinel = -9) {
  const mat = new THREE.MeshStandardMaterial({ emissiveIntensity: sentinel });
  const mesh = new THREE.Mesh(new THREE.BoxGeometry(1, 1, 1), mat);
  mesh.userData = { [flag]: true };
  return { mesh, mat };
}
/* Blatt-Tausch tief im Baum bei gleicher Kinderzahl (remove+add). */
function mutLeafSwap(tree, pillar) {
  const flags = pillar[4];
  const primary = flags[0];
  const target = deepestGlow(tree, flags, null);
  if (!target) return { preOk: null, verifyOff: null };
  const { node, parent } = target;
  const oldMat = node.material;
  oldMat.emissiveIntensity = -9;
  parent.remove(node);
  const { mesh, mat } = newGlowMesh(primary);
  parent.add(mesh);
  const preOk = Object.is(mat.emissiveIntensity, -9);
  const oldShared = remainingGlowMats(tree, flags).has(oldMat);
  return {
    preOk,
    verifyOff: (_t, r) => Object.is(mat.emissiveIntensity, r.glowIntensity)
      && (oldShared || Object.is(oldMat.emissiveIntensity, -9))
  };
}
/* Unterbaum-Tausch: Knoten auf Tiefe 2 (Elternteil Ebene 1)
   wird durch neue Gruppe mit einer Leuchtflaeche ersetzt;
   Kinderzahlen auf Ebene 1/2 bleiben netto gleich. */
function mutSubtreeSwap(tree, pillar) {
  const flags = pillar[4];
  const primary = flags[0];
  const captureFlag = pillar[5];
  const candidates = [];
  walk(tree, (node, parent, depth) => {
    if (depth !== 2 || !parent || parent === tree) return;
    let glowCount = 0;
    let hasCapture = false;
    walk(node, (sub) => {
      if (isGlowNode(sub, flags)) glowCount++;
      if (captureFlag && sub.userData && sub.userData[captureFlag]) hasCapture = true;
    });
    if (glowCount >= 1) candidates.push({ node, parent, glowCount, hasCapture });
  });
  const pick = candidates.find((c) => !c.hasCapture && c.glowCount !== 1)
    || candidates.find((c) => !c.hasCapture)
    || candidates[0] || null;
  if (!pick) return { preOk: null, verifyOff: null };
  const detachedMats = [];
  walk(pick.node, (sub) => {
    if (isGlowNode(sub, flags)) {
      sub.material.emissiveIntensity = -9;
      if (!detachedMats.includes(sub.material)) detachedMats.push(sub.material);
    }
  });
  pick.parent.remove(pick.node);
  const group = new THREE.Group();
  group.userData = {};
  const { mesh, mat } = newGlowMesh(primary);
  group.add(mesh);
  const plain = new THREE.Mesh(new THREE.BoxGeometry(1, 1, 1),
    new THREE.MeshStandardMaterial({ emissiveIntensity: 0.123 }));
  plain.userData = {};
  group.add(plain);
  pick.parent.add(group);
  const preOk = Object.is(mat.emissiveIntensity, -9);
  return {
    preOk,
    verifyOff: (t, r) => {
      if (!Object.is(mat.emissiveIntensity, r.glowIntensity)) return false;
      const used = remainingGlowMats(t, flags);
      return detachedMats.every((m) => used.has(m) || Object.is(m.emissiveIntensity, -9));
    }
  };
}
/* Vorhandenes emissives Mesh wird neu markiert. */
function mutFlagOn(tree, pillar, totalBefore) {
  const flags = pillar[4];
  const primary = flags[0];
  const captureFlag = pillar[5];
  let best = null;
  walk(tree, (node, parent, depth) => {
    if (!node.userData || !node.material || !isEmissiveMat(node.material)) return;
    if (flags.some((f) => node.userData[f])) return;
    if (captureFlag && node.userData[captureFlag]) return;
    if (!best || depth > best.depth) best = { node, depth };
  });
  if (!best) return { preOk: null, verifyOff: null };
  best.node.userData[primary] = true;
  return {
    preOk: null,
    verifyOff: (_t, r) => totalFaces(r) === totalBefore + 1
  };
}
/* Vorhandene Leuchtflaeche wird entmarkiert. */
function mutFlagOff(tree, pillar, totalBefore) {
  const flags = pillar[4];
  const target = deepestGlow(tree, flags, flags[0]);
  if (!target) return { preOk: null, verifyOff: null };
  const oldMat = target.node.material;
  oldMat.emissiveIntensity = -9;
  target.node.userData[flags[0]] = false;
  const oldShared = remainingGlowMats(tree, flags).has(oldMat);
  return {
    preOk: null,
    verifyOff: (t, r) => totalFaces(r) === totalBefore - 1
      && (remainingGlowMats(t, flags).has(oldMat) || oldShared
        || Object.is(oldMat.emissiveIntensity, -9))
  };
}
/* Materialtausch an einer Leuchtflaeche (neues Material). */
function mutMaterialSwap(tree, pillar, totalBefore) {
  const flags = pillar[4];
  const target = deepestGlow(tree, flags, flags[0]);
  if (!target) return { preOk: null, verifyOff: null };
  const newMat = new THREE.MeshStandardMaterial({ emissiveIntensity: -7 });
  target.node.material = newMat;
  return {
    preOk: Object.is(newMat.emissiveIntensity, -7),
    verifyOff: (_t, r) => Object.is(newMat.emissiveIntensity, r.glowIntensity)
      && totalFaces(r) === totalBefore
  };
}
/* Neues markiertes Mesh tief im Baum hinzufuegen. */
function mutAddDeep(tree, pillar, totalBefore) {
  const flags = pillar[4];
  let best = null;
  walk(tree, (node, _parent, depth) => {
    if (!Array.isArray(node.children)) return;
    if (!best || depth > best.depth) best = { node, depth };
  });
  if (!best) return { preOk: null, verifyOff: null };
  const { mesh, mat } = newGlowMesh(flags[0]);
  best.node.add(mesh);
  return {
    preOk: Object.is(mat.emissiveIntensity, -9),
    verifyOff: (_t, r) => Object.is(mat.emissiveIntensity, r.glowIntensity)
      && totalFaces(r) === totalBefore + 1
  };
}
/* Tiefes markiertes Mesh entfernen (ohne Ersatz). */
function mutRemoveDeep(tree, pillar, totalBefore) {
  const flags = pillar[4];
  const target = deepestGlow(tree, flags, flags[0]);
  if (!target) return { preOk: null, verifyOff: null };
  const oldMat = target.node.material;
  oldMat.emissiveIntensity = -9;
  target.parent.remove(target.node);
  const oldShared = remainingGlowMats(tree, flags).has(oldMat);
  return {
    preOk: null,
    verifyOff: (t, r) => totalFaces(r) === totalBefore - 1
      && (oldShared || remainingGlowMats(t, flags).has(oldMat)
        || Object.is(oldMat.emissiveIntensity, -9))
  };
}

/* ---- Alle Mutationen je Pfeiler (Bypass bleibt aus) ---- */
for (const pillar of PILLARS) {
  mutationCase(pillar, 'Blatt-Tausch gleiche Kinderzahl', mutLeafSwap);
  mutationCase(pillar, 'Unterbaum-Tausch Tiefe 2', mutSubtreeSwap);
  mutationCase(pillar, 'neu markiertes Mesh', mutFlagOn);
  mutationCase(pillar, 'entmarkertes Mesh', mutFlagOff);
  mutationCase(pillar, 'Materialtausch Leuchtflaeche', mutMaterialSwap);
  mutationCase(pillar, 'Add tiefes Mesh', mutAddDeep);
  mutationCase(pillar, 'Remove tiefes Mesh', mutRemoveDeep);
}

/* ---- Markiert, aber nicht-emissiv -> emissives Material ---- */
function materialGainCase(pillar) {
  const [id, createName, , , flags] = pillar;
  const primary = flags[0];
  const captureFlag = pillar[5];
  const tree = Patched[createName](zeroH);
  callUpdate(Patched, pillar, tree, MUT_DT, MUT_HOUR, MUT_ELAPSED);
  let plain = null;
  walk(tree, (node, _parent, depth) => {
    if (!node.userData || !node.material || typeof node.material !== 'object') return;
    if (flags.some((f) => node.userData[f])) return;
    if (captureFlag && node.userData[captureFlag]) return;
    if (!plain || depth > plain.depth) plain = { node, depth };
  });
  if (!plain) { check(`${id} Material-Gain: Testziel vorhanden`, false); return; }
  const basic = new THREE.MeshBasicMaterial({ color: 0xffffff });
  check(`${id} Material-Gain: MeshBasicMaterial ohne emissiveIntensity (Negativkontrolle)`,
    !('emissiveIntensity' in basic));
  const warmRet = callUpdate(Patched, pillar, tree, MUT_DT, MUT_HOUR, MUT_ELAPSED);
  const values = pillarValues(pillar, warmRet);
  plain.node.userData[primary] = true;
  plain.node.material = basic;
  const rMid = callUpdate(Patched, pillar, tree, MUT_DT, MUT_HOUR, MUT_ELAPSED);
  const totalMid = totalFaces(rMid);
  const newStd = new THREE.MeshStandardMaterial({ emissiveIntensity: -7 });
  plain.node.material = newStd;
  const preOk = Object.is(newStd.emissiveIntensity, -7);
  const sim = oracleSim(tree, pillar, values);
  const r = callUpdate(Patched, pillar, tree, MUT_DT, MUT_HOUR, MUT_ELAPSED);
  const written = newStd.emissiveIntensity;
  const fields = countFields(pillar);
  const countsOk = fields.every((f, j) => r[f] === sim.counts[j]);
  const ok = countsOk && matsMatchSim(tree, pillar, sim);
  check(`${id} Material-Gain nicht-emissiv->emissiv: Ergebnis=Vorlage-Simulation ohne Bypass`, ok);
  check(`${id} Material-Gain: Negativkontrolle Vorzustand ungeschrieben`, preOk === true);
  check(`${id} Material-Gain: neues emissives Material wird geschrieben`,
    Object.is(written, r.glowIntensity) && totalFaces(r) === totalMid + 1);
}
for (const pillar of PILLARS) materialGainCase(pillar);

/* ---- Altes Bypass-Flag ist wirkungslos (kein Cache) ---- */
{
  const pillar = PILLARS.find((p) => p[0] === 'P66');
  const tree = Patched.createBauhofP66(zeroH);
  tree.userData.webTickGlowCacheBypass = true;
  const warm = callUpdate(Patched, pillar, tree, MUT_DT, MUT_HOUR, MUT_ELAPSED);
  const info = mutLeafSwap(tree, pillar, totalFaces(warm));
  const r = callUpdate(Patched, pillar, tree, MUT_DT, MUT_HOUR, MUT_ELAPSED);
  check('P66 aelteres Bypass-Flag: Blatt-Tausch trotzdem gefunden (Negativkontrolle)',
    totalFaces(r) === totalFaces(warm)
    && (!info || typeof info.verifyOff !== 'function' || info.verifyOff(tree, r) === true));
  delete tree.userData.webTickGlowCacheBypass;
}

/* ---- Rad-/Segel-Capture bei tiefem Tausch ohne Shortcut ---- */
{
  const tree = Patched.createWatermillP61(zeroH);
  const pillar61 = PILLARS[0];
  delete tree.userData.wheelGroup;
  callUpdate(Patched, pillar61, tree, 0.1, 12, 0);
  let wheelEntry = null;
  walk(tree, (node, parent, depth) => {
    if (!wheelEntry && node.userData && node.userData.isWatermillP61Wheel) {
      wheelEntry = { node, parent, depth };
    }
  });
  check('P61 Capture-Tausch: Radknoten gefunden', !!wheelEntry && !!wheelEntry.parent);
  if (wheelEntry) {
    const oldWheel = wheelEntry.node;
    oldWheel.rotation.x = -999;
    wheelEntry.parent.remove(oldWheel);
    const newWheel = new THREE.Group();
    newWheel.userData = { isWatermillP61Wheel: true };
    newWheel.rotation.x = -999;
    wheelEntry.parent.add(newWheel);
    const r = callUpdate(Patched, pillar61, tree, 0.1, 12, 0.1);
    check('P61 Capture-Tausch: neues Rad dreht (ohne Bypass-Flag)', r.wheels === 1
      && Object.is(newWheel.rotation.x, r.wheelAngle));
    check('P61 Capture-Tausch: abgetrenntes Rad unberuehrt (Negativkontrolle)',
      Object.is(oldWheel.rotation.x, -999));
  }
}
{
  const tree = Patched.createWindmuehleP67(zeroH);
  const pillar67 = PILLARS.find((p) => p[0] === 'P67');
  delete tree.userData.sailsGroup;
  callUpdate(Patched, pillar67, tree, 0.1, 12, 0);
  let sailEntry = null;
  walk(tree, (node, parent, depth) => {
    if (!sailEntry && node.userData && node.userData.isWindmuehleP67Sails) {
      sailEntry = { node, parent, depth };
    }
  });
  check('P67 Capture-Tausch: Segelknoten gefunden', !!sailEntry && !!sailEntry.parent);
  if (sailEntry) {
    const oldSails = sailEntry.node;
    oldSails.rotation.z = -999;
    sailEntry.parent.remove(oldSails);
    const newSails = new THREE.Group();
    newSails.userData = { isWindmuehleP67Sails: true };
    newSails.rotation.z = -999;
    sailEntry.parent.add(newSails);
    const r = callUpdate(Patched, pillar67, tree, 0.1, 12, 0.1);
    check('P67 Capture-Tausch: neue Segel drehen (ohne Bypass-Flag)', r.sailsRotated === 1
      && Object.is(newSails.rotation.z, r.sailAngle));
    check('P67 Capture-Tausch: abgetrennte Segel unberuehrt (Negativkontrolle)',
      Object.is(oldSails.rotation.z, -999));
  }
}

/* ---- Spaete wheelGroup/sailsGroup werden uebernommen ---- */
{
  const tree = Patched.createWatermillP61(zeroH);
  const saved = tree.userData.wheelGroup;
  delete tree.userData.wheelGroup;
  const r1 = Patched.updateWatermillP61(tree, 0.1, 12, 0);
  check('P61 Fallback-Rad ohne wheelGroup dreht', r1.wheels === 1);
  const late = new THREE.Group();
  tree.userData.wheelGroup = late;
  const r2 = Patched.updateWatermillP61(tree, 0.1, 12, 0.1);
  check('P61 spaete wheelGroup wird uebernommen', Object.is(late.rotation.x, r2.wheelAngle));
  tree.userData.wheelGroup = saved;
}
{
  const tree = Patched.createWindmuehleP67(zeroH);
  const saved = tree.userData.sailsGroup;
  delete tree.userData.sailsGroup;
  const r1 = Patched.updateWindmuehleP67(tree, 0.1, 12, 0);
  check('P67 Fallback-Segel ohne sailsGroup drehen', r1.sailsRotated === 1);
  const late = new THREE.Group();
  tree.userData.sailsGroup = late;
  const r2 = Patched.updateWindmuehleP67(tree, 0.1, 12, 0.1);
  check('P67 spaete sailsGroup wird uebernommen', Object.is(late.rotation.z, r2.sailAngle));
  tree.userData.sailsGroup = saved;
}

/* ---- (0) Nur-Patch-Invarianten, unabhaengig vom Original ---- */
{
  const tree = Patched.createSaegewerkP72(zeroH);
  const night = Patched.updateSaegewerkP72(tree, 0.016, 22, 1.37);
  const expectNight = Math.max(0, 2.2 + 0.15 * Math.sin(1.37 * 2.1));
  check('P72 Nachtformel exakt (2,2 + Puls)', Object.is(night.glowIntensity, expectNight));
  const day = Patched.updateSaegewerkP72(tree, 0.016, 12, 1.37);
  check('P72 Tagformel exakt (0,35 + Puls)', Object.is(day.glowIntensity, Math.max(0, 0.35 + 0.15 * Math.sin(1.37 * 2.1))));
  check('P72 Zaehler positiv', night.glowFaces > 0 && day.glowFaces === night.glowFaces);
  const p61 = Patched.updateWatermillP61(null, 0.016, 22, 0);
  check('P61 null: Werte wie frueher', p61.glowIntensity === 2.2 && p61.windowFaces === 0 && p61.wheels === 0);
  const p62 = Patched.updateFarmShopP62({}, 22, 0);
  check('P62 ohne traverse: Zaehler 0', p62.signFaces === 0 && p62.windowFaces === 0 && p62.lanternHeads === 0);
}

/* ---- (1) Differenzial gegen das Original (nur mit ASYLHEIM_ORIGINAL) ---- */
const CASES = [
  [0.016, 12, 0], [0.016, 12, 0.016], [0.05, 22, 1.37], [0, 18.999, 2.5],
  [0.016, 19, 3.14159], [0.016, 19.001, 3.1577], [NaN, 5.999, -5],
  [-1, 6, NaN], [0.1, 6.001, 100.5], [0.016, 0, 100000.25],
  [0.016, 23.999, 7.77], [0.016, 24, 8.88], [0.016, -1, 9.99],
  [0.016, 25.5, 10.01], [0.016, NaN, 11.11], [0.016, 12, 0],
  [0.016, 22, -0], [0.016, 22, 0]
];
if (Original) {
  for (const pillar of PILLARS) {
    const [id, createName, , , flags] = pillar;
    const treeO = Original[createName](zeroH);
    const treeP = Patched[createName](zeroH);
    let ok = true;
    let detail = '';
    for (let i = 0; i < CASES.length; i++) {
      const [dt, hour, elapsed] = CASES[i];
      const rO = callUpdate(Original, pillar, treeO, dt, hour, elapsed);
      const rP = callUpdate(Patched, pillar, treeP, dt, hour, elapsed);
      if (!sameValue(rO, rP)) { ok = false; detail = ` Schritt ${i} Rueckgabe ${JSON.stringify(rO)} != ${JSON.stringify(rP)}`; break; }
      const vO = glowValues(treeO, flags);
      const vP = glowValues(treeP, flags);
      if (vO.length !== vP.length || !vO.every((v, j) => Object.is(v, vP[j]))) {
        ok = false; detail = ` Schritt ${i} Materialwerte`; break;
      }
    }
    check(`${id} Differenzial ${CASES.length} Schritte bitidentisch`, ok);
    if (!ok) console.log(`  Detail:${detail}`);
    if (id === 'P61') {
      check('P61 Muehlrad-Winkel identisch',
        Object.is(treeO.userData.wheelGroup.rotation.x, treeP.userData.wheelGroup.rotation.x));
    }
    if (id === 'P67') {
      check('P67 Segel-Winkel identisch',
        Object.is(treeO.userData.sailsGroup.rotation.z, treeP.userData.sailsGroup.rotation.z));
    }
    const nullO = callUpdate(Original, pillar, null, 0.016, 22, 1.0);
    const nullP = callUpdate(Patched, pillar, null, 0.016, 22, 1.0);
    check(`${id} null-Root identisch`, sameValue(nullO, nullP));
    const emptyO = callUpdate(Original, pillar, {}, 0.016, 22, 1.0);
    const emptyP = callUpdate(Patched, pillar, {}, 0.016, 22, 1.0);
    check(`${id} leeres Objekt identisch`, sameValue(emptyO, emptyP));
  }
} else {
  for (const pillar of PILLARS) {
    const tree = Patched[pillar[1]](zeroH);
    const r = callUpdate(Patched, pillar, tree, 0.016, 22, 1.37);
    check(`${pillar[0]} Nur-Patch: Leuchtflaechen gezaehlt (${totalFaces(r)})`, totalFaces(r) > 0);
  }
}

/* ---- (4) Traverse-Zaehler: Patch traversiert wie Vorlage ---- */
function countTraverseVisits(mod, createName, updateName, kind) {
  const tree = mod[createName](zeroH);
  const call = () => (kind === 'none'
    ? mod[updateName](tree, 22, 1.0)
    : mod[updateName](tree, 0.016, 22, 1.0));
  call(); call(); call();
  let walkCount = 0;
  walk(tree, () => { walkCount++; });
  let traverseCount = 0;
  tree.traverse(() => { traverseCount++; });
  check(`Kontrolle ${updateName}: manuelle Knotenzahl == Traverse (${walkCount})`,
    walkCount === traverseCount && walkCount > 0);
  const origTraverse = tree.traverse.bind(tree);
  let visits = 0;
  tree.traverse = (cb) => origTraverse((o) => { visits++; cb(o); });
  for (let i = 0; i < 50; i++) call();
  tree.traverse = origTraverse;
  return { visits, nodes: traverseCount };
}
{
  const p = countTraverseVisits(Patched, 'createBauhofP66', 'updateBauhofP66', 'step');
  check(`Patch P66: ${p.nodes * 50} Traverse-Besuche in 50 Ticks wie Vorlage (kein Cache, Negativkontrolle)`,
    p.visits === p.nodes * 50);
  const p61c = countTraverseVisits(Patched, 'createWatermillP61', 'updateWatermillP61', 'dt');
  check(`Patch P61: ${p61c.nodes * 50} Traverse-Besuche in 50 Ticks wie Vorlage (kein Cache, Negativkontrolle)`,
    p61c.visits === p61c.nodes * 50);
  if (Original) {
    const o = countTraverseVisits(Original, 'createBauhofP66', 'updateBauhofP66', 'step');
    check(`Original P66: ${o.nodes * 50} Traverse-Besuche in 50 Ticks (Negativkontrolle)`,
      o.visits === o.nodes * 50);
  }
}

/* ---- (5) Benchmark: nur Anzeige, keine Zeit-Assertion ---- */
function benchModule(mod, trees, rounds) {
  const times = [];
  for (let run = 0; run < 5; run++) {
    const t0 = performance.now();
    for (let i = 0; i < rounds; i++) {
      const elapsed = i * 0.0167;
      const hour = 21 + (i % 7) * 0.01;
      for (const pillar of PILLARS) callUpdate(mod, pillar, trees[pillar[0]], 0.0167, hour, elapsed);
    }
    times.push(performance.now() - t0);
  }
  times.sort((a, b) => a - b);
  return times[2];
}
{
  const rounds = 200;
  const treesP = {};
  let totalNodes = 0;
  for (const pillar of PILLARS) {
    treesP[pillar[0]] = Patched[pillar[1]](zeroH);
    let n = 0;
    treesP[pillar[0]].traverse(() => { n++; });
    totalNodes += n;
  }
  const medP = benchModule(Patched, treesP, rounds);
  console.log(`BENCH Patch:  Median ${medP.toFixed(2)} ms fuer ${rounds} Runden x 16 Updates (${totalNodes} Knoten gesamt)`);
  if (Original) {
    const treesO = {};
    for (const pillar of PILLARS) treesO[pillar[0]] = Original[pillar[1]](zeroH);
    const medO = benchModule(Original, treesO, rounds);
    const factor = medO / medP;
    console.log(`BENCH Original: Median ${medO.toFixed(2)} ms fuer gleichen Lauf`);
    console.log(`BENCH Faktor: ${factor.toFixed(2)}x (Patch/Original nur Anzeige, keine Assertion)`);
  }
  check('Benchmark laeuft (nur Anzeige, keine Zeit-Assertion)', Number.isFinite(medP) && medP > 0);
}

console.log(`\nErgebnis: ${passed} PASS, ${failed} FAIL`);
process.exit(failed > 0 ? 1 : 0);

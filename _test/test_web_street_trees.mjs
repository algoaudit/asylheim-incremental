/* 336 Strassenbaeume (Ersatz fuer 327): verjuengte Staemme mit
   Verzweigung (148 Dreiecke), organische Kronen mit Blattlicht-Gradient
   (180 Dreiecke), Schatten und Wind in der Hesepe-Welt
   (src/hesepe_world.js + src/street_trees.js) sowie Campus-Baeume in
   src/main.js (nur Textpruefung, main.js braucht DOM). Neu gegenueber
   327: Entfernungsauswahl fuer die 790 Weltbaeume (hoechstens 250
   naechste innerhalb 430 m, gedrosselt ohne Allokationen im Dauerlauf)
   und Campus-Windzeit aus main.js (photoEffectiveElapsed).
   Geprueft werden: Geometrie-Masse (Stamm 0,46->0,145 m auf 4,6 m,
   5 Aeste, Krone 6 Wolken, 148+180 Dreiecke), Blattlicht (oben heller
   als unten), Determinismus je Seed, exakte Instanztransforms wie
   generateTrees VOR dem ersten tick (Positionen erhalten, Mesh-Budget
   353/27/3985), danach die Auswahl aus mehreren echten Kamerapositionen
   (LAB, Kirche, Bahnhof, B68-Bruecke, Gewerbe, Waldgebiete) gegen eine
   unabhaengige Nachrechnung der gedrawten Dreiecke (<= 82.160),
   Drossel/Allokations-Stabilitaet der Auswahl, Kollision unveraendert
   (keine Obstacles an Weltbaeumen) und 0 PointLights. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  buildHesepeWorld, generateHouses, generateTrees
} from '../src/hesepe_world.js';
import {
  STREET_TREE_CFG, STREET_TREE_CULL_CFG, buildStreetTrunkGeometry,
  buildStreetCrownGeometry, buildStreetTreeMaterials,
  streetTreeInstanceJitter, updateStreetTreeWind, createStreetTreeCulling
} from '../src/street_trees.js';

let passed = 0;
let failed = 0;
function check(name, cond) {
  if (cond) { passed++; console.log(`PASS ${name}`); }
  else { failed++; console.log(`FAIL ${name}`); }
}
const near = (a, b, tol = 1e-4) => Math.abs(a - b) <= tol;
function findAll(root, pred) {
  const out = [];
  root.traverse((o) => { if (pred(o)) out.push(o); });
  return out;
}
const byName = (root, name) => findAll(root, (o) => o.name === name)[0] || null;
function trisOf(geo) {
  const g = geo.index ? geo.toNonIndexed() : geo;
  return g.attributes.position.count / 3;
}
function maxRAt(geo, y0, y1) {
  const p = geo.attributes.position;
  let m = 0;
  for (let i = 0; i < p.count; i++) {
    const y = p.getY(i);
    if (y >= y0 && y <= y1) m = Math.max(m, Math.hypot(p.getX(i), p.getZ(i)));
  }
  return m;
}
function meanLum(geo, pred) {
  const p = geo.attributes.position;
  const c = geo.attributes.color;
  let s = 0;
  let n = 0;
  for (let i = 0; i < p.count; i++) {
    if (pred(p.getX(i), p.getY(i), p.getZ(i))) { s += c.getX(i) + c.getY(i) + c.getZ(i); n++; }
  }
  return n ? s / n : 0;
}
const PER_TREE_TRIS = 148 + 180; // Stamm + Krone (336)

/* ---------- CFG: Altmasse als Referenz ---------- */
check('CFG: Stammhoehe 4,6 m (alt)', STREET_TREE_CFG.trunkTopY === 4.6);
check('CFG: Stamm-Basisradius alt 0,42 m', STREET_TREE_CFG.trunkBaseR === 0.42);
check('CFG: Kronenmitte y=5,9 / Radius 2,3 (alt)',
  STREET_TREE_CFG.crownCenterY === 5.9 && STREET_TREE_CFG.crownRadius === 2.3);
check('CFG: 5 Aeste, Wind-Amplitude > 0',
  STREET_TREE_CFG.branchCount === 5 && STREET_TREE_CFG.windAmplitude > 0);
check('CULL-CFG: Deckel 250 x 328 = 82.000 <= Alt-Budget 82.160',
  STREET_TREE_CULL_CFG.maxTrees === 250
  && STREET_TREE_CULL_CFG.maxTrees * PER_TREE_TRIS === 82000
  && STREET_TREE_CULL_CFG.maxTrees * PER_TREE_TRIS <= 82160
  && STREET_TREE_CULL_CFG.radius === 430);

/* ---------- Stamm: Verjuengung + Verzweigung ---------- */
const trunkGeo = buildStreetTrunkGeometry({ seed: 327 });
trunkGeo.computeBoundingBox();
const tb = trunkGeo.boundingBox;
check('Stamm: 148 Dreiecke (Achse 48 + 5 Aeste x 20)', trisOf(trunkGeo) === 148);
check('Stamm: Basis bei y=0, Wurzelanlauf 0,43..0,49 m',
  near(tb.min.y, 0, 0.01) && maxRAt(trunkGeo, -0.01, 0.08) >= 0.43 && maxRAt(trunkGeo, -0.01, 0.08) <= 0.49);
check('Stamm: verjuengt (Radius bei 0,55 m < 0,82x Basis)',
  maxRAt(trunkGeo, 0.45, 0.65) < 0.82 * maxRAt(trunkGeo, -0.01, 0.08));
check('Stamm: schlank bei 1,8 m (0,24..0,35 m, keine Aeste darunter)',
  maxRAt(trunkGeo, 1.7, 1.9) >= 0.24 && maxRAt(trunkGeo, 1.7, 1.9) <= 0.35);
{
  const p = trunkGeo.attributes.position;
  let topRing = 0;
  for (let i = 0; i < p.count; i++) {
    if (p.getY(i) > 4.55 && p.getY(i) < 4.65 && Math.hypot(p.getX(i), p.getZ(i)) < 0.25) topRing++;
  }
  check('Stamm: oberstes Ring bei 4,6 m nahe Achse (6 Ecken, r~0,145 m)', topRing >= 6);
}
{
  const p = trunkGeo.attributes.position;
  let branchVerts = 0;
  for (let i = 0; i < p.count; i++) {
    if (p.getY(i) > 3.4 && Math.hypot(p.getX(i), p.getZ(i)) > 0.9) branchVerts++;
  }
  check('Stamm: Aeste erreichen y>3,4 m und Radius >0,9 m (>=80 Ecken, 336: radial 4)',
    branchVerts >= 80);
}
check('Stamm: Astspitzen uebersteigen Krone nicht nach aussen (maxR < 2,0)',
  Math.max(Math.abs(tb.min.x), Math.abs(tb.max.x)) < 2.0
  && Math.max(Math.abs(tb.min.z), Math.abs(tb.max.z)) < 2.0);
check('Stamm: Vertexfarben vorhanden, Basis dunkler als oberer Stamm',
  !!trunkGeo.attributes.color
  && meanLum(trunkGeo, (x, y) => y < 0.4) < meanLum(trunkGeo, (x, y, z) => y > 4.4 && y < 4.65 && Math.hypot(x, z) < 0.3));
check('Stamm: deterministisch je Seed (gleich = gleich, anderer Seed !=)',
  Buffer.from(buildStreetTrunkGeometry({ seed: 327 }).attributes.position.array)
    .equals(Buffer.from(trunkGeo.attributes.position.array))
  && !Buffer.from(buildStreetTrunkGeometry({ seed: 328 }).attributes.position.array)
    .equals(Buffer.from(trunkGeo.attributes.position.array)));

/* ---------- Krone: organische Wolken + Blattlicht ---------- */
const crownGeo = buildStreetCrownGeometry({ seed: 327 });
crownGeo.computeBoundingBox();
const cb = crownGeo.boundingBox;
check('Krone: 180 Dreiecke (6 Wolken: 1x80 + 5x20)', trisOf(crownGeo) === 180);
check('Krone: Unterseite 4,1..4,5 m (Alt 3,6 m, Stamm bleibt sichtbar)',
  cb.min.y >= 4.1 && cb.min.y <= 4.5);
check('Krone: Oberkante 7,8..8,3 m (Alt 8,2 m)', cb.max.y >= 7.8 && cb.max.y <= 8.3);
check('Krone: Breite/Tiefe begrenzt (|x|<=2,35, |z|<=2,25 lokal)',
  Math.max(Math.abs(cb.min.x), Math.abs(cb.max.x)) <= 2.35
  && Math.max(Math.abs(cb.min.z), Math.abs(cb.max.z)) <= 2.25);
{
  const centers = [
    [0, 5.95, 0, 1.5], [0.22, 7.05, -0.12, 1.02], [-1.12, 5.2, 0.42, 1.12],
    [1.15, 5.65, -0.5, 1.15], [0.45, 4.95, 1.1, 0.82], [-0.55, 6.6, -1.0, 0.78]
  ];
  const p = crownGeo.attributes.position;
  const ratios = [];
  for (let i = 0; i < p.count; i++) {
    const x = p.getX(i); const y = p.getY(i); const z = p.getZ(i);
    let best = Infinity;
    for (const [cx, cy, cz, r] of centers) {
      best = Math.min(best, Math.hypot(x - cx, y - cy, z - cz) / r);
    }
    ratios.push(best);
  }
  ratios.sort((a, b) => a - b);
  const spread = ratios[Math.floor(ratios.length * 0.9)] - ratios[Math.floor(ratios.length * 0.1)];
  check('Krone: verformte Wolken statt Kugel (Radien-Verteilung breit)',
    ratios[0] < 0.85 && ratios[ratios.length - 1] > 1.1 && spread > 0.3);
}
{
  const topLum = meanLum(crownGeo, (x, y) => y > 7.0);
  const botLum = meanLum(crownGeo, (x, y) => y < 4.7);
  check('Krone: Blattlicht (Oberkante >=1,5x heller als Unterseite)',
    topLum > 0 && botLum > 0 && topLum >= 1.5 * botLum);
}
check('Krone: deterministisch je Seed',
  Buffer.from(buildStreetCrownGeometry({ seed: 327 }).attributes.position.array)
    .equals(Buffer.from(crownGeo.attributes.position.array))
  && !Buffer.from(buildStreetCrownGeometry({ seed: 329 }).attributes.position.array)
    .equals(Buffer.from(crownGeo.attributes.position.array)));

/* ---------- Materialien + Wind ---------- */
const mats = buildStreetTreeMaterials();
check('Materialien: Vertexfarben + flache Facetten + rau',
  mats.trunkMat.vertexColors === true && mats.crownMat.vertexColors === true
  && mats.trunkMat.flatShading === true && mats.crownMat.flatShading === true
  && mats.crownMat.roughness >= 0.9);
check('Materialien: Wind-Uniform geteilt, onBeforeCompile + Cache-Key',
  mats.crownMat.userData.windTime === mats.windTime
  && typeof mats.crownMat.onBeforeCompile === 'function'
  && String(mats.crownMat.customProgramCacheKey()).includes('street-tree'));
updateStreetTreeWind(mats, 2.5);
check('Wind: updateStreetTreeWind setzt Zeit; null/undefined sicher',
  mats.windTime.value === 2.5 && (() => { updateStreetTreeWind(null, 1); return true; })());
{
  let ok = true;
  for (let x = -400; x <= 400 && ok; x += 37) {
    for (let z = -400; z <= 400; z += 41) {
      const j = streetTreeInstanceJitter(x, z);
      if (!(j.ax >= 0.93 && j.ax <= 1.07 && j.az >= 0.93 && j.az <= 1.07 && j.ay >= 0.95 && j.ay <= 1.05)) ok = false;
    }
  }
  const j1 = streetTreeInstanceJitter(10, 20);
  const j2 = streetTreeInstanceJitter(10, 20);
  check('Jitter: Faktoren in Grenzen und deterministisch', ok && j1.ax === j2.ax && j1.az === j2.az);
}

/* ---------- Entfernungsauswahl: Drossel + keine Allokationsflut ---------- */
const treesExpected = generateTrees(generateHouses());
function expectedVisible(x, z) {
  let n = 0;
  for (const t of treesExpected) {
    if (Math.hypot(t.x - x, t.z - z) <= STREET_TREE_CULL_CFG.radius) n++;
  }
  return Math.min(STREET_TREE_CULL_CFG.maxTrees, n);
}
{
  const dummyTrunk = new THREE.InstancedMesh(new THREE.BoxGeometry(1, 1, 1), new THREE.MeshBasicMaterial(), treesExpected.length);
  const dummyCrown = new THREE.InstancedMesh(new THREE.BoxGeometry(1, 1, 1), new THREE.MeshBasicMaterial(), treesExpected.length);
  dummyTrunk.name = 'dummy-trunks';
  dummyCrown.name = 'dummy-crowns';
  const cull = createStreetTreeCulling({ trees: treesExpected, trunkMesh: dummyTrunk, crownMesh: dummyCrown });
  check('Culling: cfg gedeckelt (250 / 430 m / 790 gesamt)',
    cull.cfg.maxTrees === 250 && cull.cfg.radius === 430 && cull.cfg.total === 790);
  check('Culling: vor erstem update volle Kapazitaet sichtbar (790)',
    cull.visibleCount() === 790 && dummyTrunk.count === 790 && dummyCrown.count === 790);
  const ran1 = cull.update(0, 0, 0);
  const expLab = expectedVisible(0, 0);
  check('Culling: erster update laeuft und waehlt LAB-Naehe (Oracle)',
    ran1 === true && cull.visibleCount() === expLab
    && dummyTrunk.count === expLab && dummyCrown.count === expLab);
  const arrTrunk = dummyTrunk.instanceMatrix.array;
  const arrCrown = dummyCrown.instanceMatrix.array;
  const snapTrunk = Float32Array.from(arrTrunk);
  const snapCrown = Float32Array.from(arrCrown);
  const sameBytes = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
  check('Culling: tick ohne Bewegung/Zeit schreibt nichts (false, Bytes gleich)',
    cull.update(0, 0, 0.1) === false && sameBytes(arrTrunk, snapTrunk) && sameBytes(arrCrown, snapCrown));
  check('Culling: kleine Bewegung <12 m ohne Zeitablauf schreibt nichts',
    cull.update(5, 0, 0.2) === false && sameBytes(arrTrunk, snapTrunk));
  check('Culling: Bewegung >=12 m loest Neuauswahl aus',
    cull.update(20, 0, 0.3) === true && cull.visibleCount() === expectedVisible(20, 0));
  const snap2 = Float32Array.from(arrTrunk);
  check('Culling: fehlender Fokus + Zeitablauf schreibt bei gleichem Fokus nichts',
    cull.update(undefined, undefined, 5) === false && sameBytes(arrTrunk, snap2));
  let stable = true;
  for (let i = 0; i < 200; i++) {
    if (cull.update(20, 0, 5 + i * 0.01) !== false) stable = false;
  }
  check('Culling: 200 Dauer-ticks ohne Fokuswechsel alle no-op, Puffer-Referenzen stabil',
    stable && dummyTrunk.instanceMatrix.array === arrTrunk
    && dummyCrown.instanceMatrix.array === arrCrown
    && sameBytes(arrTrunk, snap2));
  /* Praefix = naechste Baeume aufsteigend nach Distanz, Positionen echt. */
  const m4 = new THREE.Matrix4();
  const v3 = new THREE.Vector3();
  const qt = new THREE.Quaternion();
  const sc = new THREE.Vector3();
  let ordered = true;
  let prevD = -1;
  const treeSet = new Set(treesExpected.map((t) => `${t.x}|${t.z}`));
  for (let k = 0; k < dummyTrunk.count; k++) {
    dummyTrunk.getMatrixAt(k, m4);
    m4.decompose(v3, qt, sc);
    if (!treeSet.has(`${Math.round(v3.x * 10) / 10}|${Math.round(v3.z * 10) / 10}`)) ordered = false;
    const d = Math.hypot(v3.x - 20, v3.z - 0);
    if (d < prevD - 1e-6) ordered = false;
    prevD = d;
  }
  check('Culling: Praefix aufsteigend nach Distanz, nur echte Baumpositionen', ordered);
  check('Culling: leere Baumliste sicher (kein Wurf, false)',
    (() => {
      const e = createStreetTreeCulling({ trees: [], trunkMesh: dummyTrunk, crownMesh: dummyCrown });
      return e.update(0, 0, 0) === false && e.visibleCount() === 0;
    })());
}

/* ---------- Welt-Integration: Positionen/Kollision/Budget VOR tick ---------- */
const obstacles = [];
const world = buildHesepeWorld({ addObstacle: (x, z, r) => obstacles.push({ x, z, r }) });
check('Welt: counts.trees == generateTrees(generateHouses()).laenge (790)',
  world.counts.trees === treesExpected.length && treesExpected.length === 790);
check('Welt: statisches Mesh-Budget unveraendert (353/27/3985)',
  world.stats.meshes === 353 && world.stats.instancedMeshes === 27 && world.stats.instances === 3985);
const trunkMeshes = findAll(world.group, (o) => o.isInstancedMesh === true && o.name === 'hesepe-trunks');
const crownMeshes = findAll(world.group, (o) => o.isInstancedMesh === true && o.name === 'hesepe-crowns');
check('Welt: genau 1x hesepe-trunks + 1x hesepe-crowns, je trees Instanzen (Kapazitaet)',
  trunkMeshes.length === 1 && crownMeshes.length === 1
  && trunkMeshes[0].count === treesExpected.length
  && crownMeshes[0].count === treesExpected.length);
const trunkMesh = trunkMeshes[0];
const crownMesh = crownMeshes[0];
check('Welt: Stamm + Krone werfen und empfangen Schatten (wie 327)',
  trunkMesh.castShadow === true && crownMesh.castShadow === true
  && trunkMesh.receiveShadow === true && crownMesh.receiveShadow === true);
check('Welt: Kronenmaterial mit Vertexfarben + Wind-Uniform',
  crownMesh.material.vertexColors === true
  && !!crownMesh.material.userData.windTime);
{
  const m4 = new THREE.Matrix4();
  const v3 = new THREE.Vector3();
  const qt = new THREE.Quaternion();
  const sc = new THREE.Vector3();
  let ok = true;
  for (const i of [0, 1, 2, 17, 123, treesExpected.length - 1]) {
    const t = treesExpected[i];
    trunkMesh.getMatrixAt(i, m4);
    m4.decompose(v3, qt, sc);
    if (!near(v3.x, t.x, 1e-3) || !near(v3.z, t.z, 1e-3) || !near(v3.y, 0, 1e-3)) ok = false;
    if (!near(sc.x, t.s, 1e-4) || !near(sc.z, t.s, 1e-4)) ok = false;
    if (!near(sc.y, t.s * (t.pine ? 1.2 : 1), 1e-4)) ok = false;
    const jit = streetTreeInstanceJitter(t.x, t.z);
    crownMesh.getMatrixAt(i, m4);
    m4.decompose(v3, qt, sc);
    if (!near(v3.x, t.x, 1e-3) || !near(v3.z, t.z, 1e-3)) ok = false;
    const baseX = t.pine ? t.s * 0.66 : t.s * 1.18;
    const baseY = t.pine ? t.s * 1.25 : t.s;
    if (!near(sc.x / baseX, jit.ax, 1e-4) || !near(sc.z / baseX, jit.az, 1e-4)) ok = false;
    if (!near(sc.y / baseY, jit.ay, 1e-4)) ok = false;
  }
  check('Welt: Instanzpositionen/Skalierung exakt wie Alt (Stamm) bzw. Alt x Jitter (Krone)', ok);
}
check('Welt: keine Kollision an Weltbaeumen (wie Alt: 0 Obstacles <1 m)',
  obstacles.every((o) => !treesExpected.some((t) => Math.hypot(t.x - o.x, t.z - o.z) < 1.0)));
check('Welt: 0 PointLights', findAll(world.group, (o) => o.isPointLight === true).length === 0);
{
  const perTree = trisOf(trunkMesh.geometry) + trisOf(crownMesh.geometry);
  const total = perTree * treesExpected.length;
  console.log(`BUDGET trees=${treesExpected.length} trunkTris=${trisOf(trunkMesh.geometry)} crownTris=${trisOf(crownMesh.geometry)} perTree=${perTree} fullTotal=${total} (alt 82160, 327: 343650) drawnCap=${STREET_TREE_CULL_CFG.maxTrees * perTree} meshes=353 instanced=27 instances=3985`);
  check('Welt: Geometrie 328/Baum, Vollauswahl dokumentiert, Zeichen-Deckel <=82.160',
    perTree === PER_TREE_TRIS && total === 259120
    && STREET_TREE_CULL_CFG.maxTrees * perTree <= 82160);
}

/* ---------- Kamera-Kosten: Auswahl aus echten Positionen (via tick) ---------- */
{
  const spots = [
    ['LAB', 0, 0], ['LAB-Sued', 0, 120], ['Kirche', 250, 58],
    ['Bahnhof', 360, 90], ['B68-Bruecke', 180, 140], ['Gewerbe', 248, -28],
    ['Wald-NW', -315, -205], ['Nordwald', 40, -405],
    ['Ostfeld', 565, -240], ['SO-Block', 500, 400], ['SW-Block', -470, 405]
  ];
  let allOk = true;
  let worst = 0;
  spots.forEach(([name, x, z], idx) => {
    world.tick(0.016, { elapsed: 10 + idx * 10, focusX: x, focusZ: z, hour: 12 });
    const exp = expectedVisible(x, z);
    const drawn = crownMesh.count * PER_TREE_TRIS;
    worst = Math.max(worst, drawn);
    const ok = trunkMesh.count === exp && crownMesh.count === exp && drawn <= 82160;
    if (!ok) allOk = false;
    console.log(`CAMERA ${name} x=${x} z=${z} visible=${crownMesh.count} drawnTris=${drawn} (alt alle 790: 82160, 327 alle: 343650) ${ok ? 'OK' : 'FAIL erwartet=' + exp}`);
  });
  check('Kamera: Auswahl == Oracle (min(250, <=430m)) und <=82.160 Dreiecke an 11 Positionen', allOk);
  check('Kamera: Hoechste gemessene Zeichenzahl <=82.160 (Schatten-Pass gleich gedeckelt)',
    worst <= 82160);
  console.log(`CAMERA-WORST drawnTris=${worst} cap=${STREET_TREE_CULL_CFG.maxTrees * PER_TREE_TRIS}`);
}

/* ---------- Wind ueber tick ---------- */
world.tick(0.016, { elapsed: 3.25, hour: 12 });
check('Welt: tick() treibt Wind-Zeit (elapsed 3,25)',
  crownMesh.material.userData.windTime.value === 3.25);
world.tick(0.016, {});
check('Welt: tick() ohne ctx.elapsed sicher (Wind 0)',
  crownMesh.material.userData.windTime.value === 0);

/* ---------- main.js: Campus-Baeume + Wind (Textpruefung) ---------- */
const mainSrc = readFileSync(new URL('../src/main.js', import.meta.url), 'utf8');
check('main.js: Import aus street_trees.js inkl. updateStreetTreeWind',
  mainSrc.includes("from './street_trees.js'")
  && mainSrc.includes('updateStreetTreeWind'));
check('main.js: Campus-Windzeit aus photoEffectiveElapsed vor hesepeWorld.tick',
  mainSrc.includes('updateStreetTreeWind(streetTreeMatsMain, photoEffectiveElapsed());'));
check('main.js: alte Kegel-/Kugel-Kronen entfernt',
  !mainSrc.includes('ConeGeometry(2.1 * s') && !mainSrc.includes('SphereGeometry(br * s'));
check('main.js: neue Geo-Builder genutzt (Cache je Seed)',
  mainSrc.includes('buildStreetTrunkGeometry({ seed })')
  && mainSrc.includes('buildStreetCrownGeometry({ seed })')
  && mainSrc.includes('streetTreeGeosMain(327)')
  && mainSrc.includes('streetTreeGeosMain(329)'));
check('main.js: alle 6 tree()-Aufrufe erhalten',
  ['tree(-19, 11, 1.2);', 'tree(19, 12, 1.35);', 'tree(-21, -6, 1.1);',
   'tree(21, -5, 1.2);', 'tree(16, 14, 0.9);', 'tree(-16, 14, 0.9);']
    .every((s) => mainSrc.includes(s)));
check('main.js: alle 9 treeCluster()-Aufrufe erhalten (10x inkl. Definition)',
  (mainSrc.match(/treeCluster\(/g) || []).length === 10);
check('main.js: streetLamp unveraendert vorhanden',
  mainSrc.includes('function streetLamp(x, z) {'));

console.log(`\n${passed}/${passed + failed} PASS`);
if (failed > 0) process.exit(1);

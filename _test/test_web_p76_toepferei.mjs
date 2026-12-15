/* Web-Grafik-Pfeiler 76: Toepferei mit gestuftem
   Brennofen (Abzug 4,95 m, leuchtendes Feuerloch),
   Drehscheibe mit Topf, 2 Trockengestellen mit
   Topfreihen, Marktstand mit Vordach und Haenge-
   schild, Tonhaufen, Brennholz, Werkhuette mit
   Leuchtfenster, Zaun mit Tor und 2 Hofleuchten
   (src/hesepe_world.js, Gruppe hesepe-toepferei-p76).
   Geprueft werden: genau 46 Boxen exakt nach
   gta_ps2_gfx_toepferei_p76.h (Masse, Hoehenmitten ab
   Untergruppen-Boden, Farben, glow), alle Teile exakt
   auf heightAt(x, z) (Standard groundHeightAt, dazu
   eigene Schraege), Leucht-Tick Tag/Nacht plus Puls
   ueber elapsed, Zaehler in Gruppe/Statistik,
   0 PointLights und Abstand zu Fahrbahnmitten/
   Gleisachse/Bestands-Punkten aus den exportierten
   Daten (keine festen Nachbarn). */
import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, TOEPFEREI_P76_CFG,
  TOEPFEREI_P76_LAYOUT, buildHesepeWorld, createToepfereiP76,
  groundHeightAt, toepfereiP76GlowAt, updateToepfereiP76
} from '../src/hesepe_world.js';

let passed = 0;
let failed = 0;
function check(name, cond) {
  if (cond) { passed++; console.log(`PASS ${name}`); }
  else { failed++; console.log(`FAIL ${name}`); }
}
const near = (a, b, tol = 1e-4) => Math.abs(a - b) <= tol;
const dist = (ax, az, bx, bz) => Math.hypot(ax - bx, az - bz);
function findAll(root, pred) {
  const out = [];
  root.traverse((o) => { if (pred(o)) out.push(o); });
  return out;
}
function distToSegment(px, pz, x0, z0, x1, z1) {
  const dx = x1 - x0;
  const dz = z1 - z0;
  const len2 = dx * dx + dz * dz || 1;
  const t = Math.max(0, Math.min(1, ((px - x0) * dx + (pz - z0) * dz) / len2));
  return dist(px, pz, x0 + dx * t, z0 + dz * t);
}
function rectPtDist(r, px, pz) {
  const dx = Math.max(r.x0 - px, 0, px - r.x1);
  const dz = Math.max(r.z0 - pz, 0, pz - r.z1);
  return Math.hypot(dx, dz);
}
function segCrossesRect(x0, z0, x1, z1, r) {
  const dx = x1 - x0;
  const dz = z1 - z0;
  let t0 = 0, t1 = 1;
  const clip = (p, q) => {
    if (Math.abs(p) < 1e-12) return q >= 0;
    const t = q / p;
    if (p < 0) { if (t > t1) return false; if (t > t0) t0 = t; }
    else { if (t < t0) return false; if (t < t1) t1 = t; }
    return true;
  };
  return clip(-dx, x0 - r.x0) && clip(dx, r.x1 - x0)
    && clip(-dz, z0 - r.z0) && clip(dz, r.z1 - z0);
}
function segRectDist(r, s) {
  if (segCrossesRect(s.x0, s.z0, s.x1, s.z1, r)) return 0;
  let d = Math.min(rectPtDist(r, s.x0, s.z0), rectPtDist(r, s.x1, s.z1));
  for (const [cx, cz] of [[r.x0, r.z0], [r.x1, r.z0], [r.x0, r.z1], [r.x1, r.z1]]) {
    d = Math.min(d, distToSegment(cx, cz, s.x0, s.z0, s.x1, s.z1));
  }
  const edges = [
    [r.x0, r.z0, r.x1, r.z0], [r.x1, r.z0, r.x1, r.z1],
    [r.x1, r.z1, r.x0, r.z1], [r.x0, r.z1, r.x0, r.z0]
  ];
  for (const [ex0, ez0, ex1, ez1] of edges) {
    d = Math.min(d, distToSegment(s.x0, s.z0, ex0, ez0, ex1, ez1));
  }
  return d;
}
function rectRectDist(a, b) {
  const dx = Math.max(b.x0 - a.x1, a.x0 - b.x1, 0);
  const dz = Math.max(b.z0 - a.z1, a.z0 - b.z1, 0);
  return Math.hypot(dx, dz);
}
const boxWorld = (mesh) => new THREE.Box3().setFromObject(mesh);
const L = TOEPFEREI_P76_LAYOUT;
const C = TOEPFEREI_P76_CFG;

/* Erwartung exakt aus gta_ps2_gfx_toepferei_p76.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow]. */
const EXPECTED = [
  ['toepferei-p76-brennofen-plinthe', 72, -208, 0.1, 6.8, 0.2, 6.8, 0x96928a, 0],
  ['toepferei-p76-brennofen-koerper-unten', 72, -208, 0.95, 5.2, 1.5, 5.2, 0xa86048, 0],
  ['toepferei-p76-brennofen-koerper-mitte', 72, -208, 2.2, 4.2, 1, 4.2, 0xba7054, 0],
  ['toepferei-p76-brennofen-eisenring', 72, -208, 2.75, 4.32, 0.1, 4.32, 0x3e4044, 0],
  ['toepferei-p76-brennofen-koerper-oben', 72, -208, 3.2, 3.2, 0.8, 3.2, 0xc67c5c, 0],
  ['toepferei-p76-brennofen-kuppelkappe', 72, -208, 3.825, 2.4, 0.45, 2.4, 0x60544c, 0],
  ['toepferei-p76-brennofen-abzug', 72.6, -207.4, 4.5, 0.7, 0.9, 0.7, 0x9e5442, 0],
  ['toepferei-p76-brennofen-feuerloch', 72, -210.66, 0.95, 1.8, 1.1, 0.12, 0xff8c28, 1],
  ['toepferei-p76-brennofen-vortritt', 72, -212.5, 0.15, 3.6, 0.3, 2.2, 0x96928a, 0],
  ['toepferei-p76-drehscheibe-arbeitstisch', 84, -210, 0.45, 3.2, 0.9, 2, 0x96744e, 0],
  ['toepferei-p76-drehscheibe-scheibe', 84, -210, 0.975, 1.1, 0.15, 1.1, 0x8c9096, 0],
  ['toepferei-p76-drehscheibe-topf-unten', 84, -210, 1.2, 0.7, 0.3, 0.7, 0xbe6846, 0],
  ['toepferei-p76-drehscheibe-topf-oben', 84, -210, 1.5, 0.54, 0.3, 0.54, 0xd28058, 0],
  ['toepferei-p76-drehscheibe-hocker', 84, -212.3, 0.275, 1, 0.55, 1, 0x6e5236, 0],
  ['toepferei-p76-trockengestell-1-seitenwand-west', 90.1, -203, 1, 0.16, 2, 1.8, 0x785c3e, 0],
  ['toepferei-p76-trockengestell-1-seitenwand-ost', 93.9, -203, 1, 0.16, 2, 1.8, 0x785c3e, 0],
  ['toepferei-p76-trockengestell-1-boden-unten', 92, -203, 0.625, 3.48, 0.15, 1.7, 0xc4a470, 0],
  ['toepferei-p76-trockengestell-1-boden-oben', 92, -203, 1.525, 3.48, 0.15, 1.7, 0xd0b27e, 0],
  ['toepferei-p76-trockengestell-1-topfreihe', 92, -203, 1.775, 3.4, 0.35, 1.2, 0xc46e4c, 0],
  ['toepferei-p76-trockengestell-2-seitenwand-west', 100.1, -203, 1, 0.16, 2, 1.8, 0x785c3e, 0],
  ['toepferei-p76-trockengestell-2-seitenwand-ost', 103.9, -203, 1, 0.16, 2, 1.8, 0x785c3e, 0],
  ['toepferei-p76-trockengestell-2-boden-unten', 102, -203, 0.625, 3.48, 0.15, 1.7, 0xc4a470, 0],
  ['toepferei-p76-trockengestell-2-boden-oben', 102, -203, 1.525, 3.48, 0.15, 1.7, 0xd0b27e, 0],
  ['toepferei-p76-trockengestell-2-topfreihe', 102, -203, 1.775, 3.4, 0.35, 1.2, 0xc46e4c, 0],
  ['toepferei-p76-marktstand-theke', 96, -218, 0.55, 6.4, 1.1, 2.2, 0x96744e, 0],
  ['toepferei-p76-marktstand-rueckwand', 96, -216.82, 1.2, 6.4, 2.4, 0.16, 0x785c3e, 0],
  ['toepferei-p76-marktstand-pfosten-west', 92.9, -219.25, 1.25, 0.18, 2.5, 0.18, 0x604a32, 0],
  ['toepferei-p76-marktstand-pfosten-ost', 99.1, -219.25, 1.25, 0.18, 2.5, 0.18, 0x604a32, 0],
  ['toepferei-p76-marktstand-vordach-unten', 96, -218, 2.575, 7.2, 0.15, 3.4, 0xa84036, 0],
  ['toepferei-p76-marktstand-vordach-oben', 96, -218, 2.75, 6.4, 0.2, 2.6, 0xbc5446, 0],
  ['toepferei-p76-marktstand-ware', 96, -218, 1.3, 5.6, 0.4, 1.4, 0xca7652, 0],
  ['toepferei-p76-marktstand-haengeschild', 96, -219.2, 1.95, 3.6, 0.4, 0.1, 0xffeec8, 1],
  ['toepferei-p76-tonhaufen-stufe-unten', 82, -223, 0.3, 4.4, 0.6, 3.2, 0x948068, 0],
  ['toepferei-p76-tonhaufen-stufe-oben', 82, -223, 0.85, 2.8, 0.5, 2, 0xac987c, 0],
  ['toepferei-p76-brennholzstapel', 79, -214.5, 0.45, 3.6, 0.9, 1.6, 0x805e3a, 0],
  ['toepferei-p76-werkhuette-koerper', 70, -222, 1.3, 5, 2.6, 4, 0xe8dcc6, 0],
  ['toepferei-p76-werkhuette-dach', 70, -222, 2.75, 5.6, 0.3, 4.6, 0x484c54, 0],
  ['toepferei-p76-werkhuette-fenster', 70, -224.06, 1.7, 1.6, 0.9, 0.12, 0xffeec8, 1],
  ['toepferei-p76-zaun-sued-west', 73, -228.95, 0.8, 16, 1.6, 0.1, 0x60686e, 0],
  ['toepferei-p76-zaun-tor', 83, -228.95, 0.8, 4, 1.6, 0.1, 0x346096, 0],
  ['toepferei-p76-zaun-sued-ost', 95, -228.95, 0.8, 20, 1.6, 0.1, 0x60686e, 0],
  ['toepferei-p76-zaun-ost', 104.95, -214.95, 0.8, 0.1, 1.6, 27.9, 0x60686e, 0],
  ['toepferei-p76-leuchte-1-mast', 66.5, -228, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['toepferei-p76-leuchte-1-kopf', 66.5, -228, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['toepferei-p76-leuchte-2-mast', 104, -202, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['toepferei-p76-leuchte-2-kopf', 104, -202, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
] ;
const webX = (ps2x) => L.site.x + (ps2x - 85);
const webZ = (ps2y) => L.site.z - (ps2y + 215);
const allDefs = [L.site, L.kiln, L.wheel, ...L.dryingRacks, L.stall, L.clay, L.wood, L.hut, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 46 Boxen (P76_BOX_COUNT)', EXPECTED.length === 46);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25);
check('CFG: Brennofen Abzug 4,95 m, Koerper bis 3,60 m',
  C.kiln.flueTopY === 4.95 && C.kiln.bodyTopY === 3.6 && C.kiln.capTopY === 4.05);
check('CFG: Drehscheibe Topf bis 1,65 m, Gestelle 2,00 m',
  C.wheel.potTopY === 1.65 && C.racks.count === 2 && C.racks.topY === 2.0);
check('CFG: Marktstand Vordach 2,85 m, Huette Dach 2,90 m',
  C.stall.canopyTopY === 2.85 && C.hut.roofTopY === 2.9);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('CFG: Boxen 46 gesamt, 5 glow', C.boxes.total === 46 && C.boxes.glow === 5);
check('Layout: 2 Trockengestelle, 2 Hofleuchten',
  L.dryingRacks.length === 2 && L.lamps.length === 2);
check('Layout: 11 Gruppen-Defs (Site/Ofen/Scheibe/Gestelle/Stand/Haufen/Holz/Huette/Leuchten)',
  allDefs.length === 11);
check('Layout: Site ist suedostlich (x>0, z>0)',
  L.site.x === 135 && L.site.z === 205 && L.site.x > 0 && L.site.z > 0);
for (const def of allDefs) {
  const roadLive = Math.min(...HESEPE_ROADS.map((s) => distToSegment(def.x, def.z, s.x0, s.z0, s.x1, s.z1)));
  const trackLive = Math.abs(HESEPE_WORLD.railX - def.x);
  check(`Layout ${def.id}: roadDistM/trackDistM live gerechnet`,
    near(def.roadDistM, roadLive, 0.15) && near(def.trackDistM, trackLive, 0.15));
  check(`Layout ${def.id}: footprintR = hypot(hw,hd)`,
    near(def.footprintR, Math.hypot(def.footprint.hw, def.footprint.hd), 0.02));
  check(`Layout ${def.id}: in der 1400-m-Welt mit Fussabdruck`,
    Math.abs(def.x) + def.footprint.hw <= HESEPE_WORLD.half
    && Math.abs(def.z) + def.footprint.hd <= HESEPE_WORLD.half);
}

/* ---------- Gruppe & Grundgeruest ---------- */
const root = createToepfereiP76();
check('Gruppenname ist hesepe-toepferei-p76', root.name === 'hesepe-toepferei-p76');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 11 Untergruppen', root.children.length === 11 && root.userData.groupCount === 11);
check('userData: 46 Boxen, 5 Leuchtflaechen',
  root.userData.boxCount === 46 && root.userData.glowCount === 5);
check('userData: Ofen/Scheibe/Stand/Haufen/Holz/Huette je 1, Gestelle 2',
  root.userData.kilnCount === 1 && root.userData.wheelStationCount === 1
  && root.userData.dryingRackCount === 2 && root.userData.marketStallCount === 1
  && root.userData.clayHeapCount === 1 && root.userData.woodStackCount === 1
  && root.userData.workHutCount === 1);
check('userData: Zaun/Tor je 1, Leuchten 2',
  root.userData.fenceCount === 1 && root.userData.gateCount === 1
  && root.userData.lampCount === 2);
check('2 Glow-Materialien (warm + Feuerloch-orange)',
  root.userData.glowMaterials.length === 2
  && root.userData.mouthMaterials[0] === root.userData.glowMaterials[1]);
check('0 PointLights und 0 Lichter in der Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0
  && findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Nachkomme ist isDynamicEffect',
  findAll(root, (o) => o !== root && o.userData.isDynamicEffect !== true).length === 0);
const subs = root.children;
for (const g of subs) {
  const defHit = allDefs.find((d) => d.id === g.userData.id);
  check(`Untergruppe ${g.name}: Def, groundY auf groundHeightAt, Lage relativ zur Site`,
    !!defHit && g.userData.isToepfereiP76 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Ofen-Oberkante bei ground + 4,95 (Abzug)',
  near(subById(L.kiln.id).userData.topY, groundHeightAt(L.kiln.x, L.kiln.z) + 4.95));
check('Drehscheiben-Oberkante bei ground + 1,65 (Topf)',
  near(subById(L.wheel.id).userData.topY, groundHeightAt(L.wheel.x, L.wheel.z) + 1.65));
check('Stand-Oberkante bei ground + 2,85, Huette bei ground + 2,90',
  near(subById(L.stall.id).userData.topY, groundHeightAt(L.stall.x, L.stall.z) + 2.85)
  && near(subById(L.hut.id).userData.topY, groundHeightAt(L.hut.x, L.hut.z) + 2.9));
for (const def of L.dryingRacks) {
  check(`Gestell ${def.id}: Oberkante bei ground + 2,00`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 2.0));
}
check('Tonhaufen bei ground + 1,10, Brennholz bei ground + 0,90',
  near(subById(L.clay.id).userData.topY, groundHeightAt(L.clay.x, L.clay.z) + 1.1)
  && near(subById(L.wood.id).userData.topY, groundHeightAt(L.wood.x, L.wood.z) + 0.9));
for (const def of L.lamps) {
  check(`Leuchte ${def.id}: Oberkante bei ground + 3,42`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 3.42));
}
check('Zaun-Oberkante bei Site-ground + 1,60',
  near(subById(L.site.id).userData.topY, groundHeightAt(L.site.x, L.site.z) + 1.6));

/* ---------- Alle 46 Boxen exakt (Standard-Terrain) ---------- */
root.updateMatrixWorld(true);
const meshByName = new Map();
for (const o of findAll(root, (n) => n.isMesh === true)) meshByName.set(o.name, o);
check('genau 46 benannte Toepferei-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('toepferei-p76-')).length === 46);
let geoOk = true, colOk = true, posOk = true, glowOk = true;
for (const [name, ps2x, ps2y, cz, w, h, d, hex, glow] of EXPECTED) {
  const mesh = meshByName.get(name);
  if (!mesh) { geoOk = false; continue; }
  const gp = mesh.geometry.parameters || {};
  if (!(near(gp.width, w) && near(gp.height, h) && near(gp.depth, d))) geoOk = false;
  if (!mesh.material || mesh.material.color.getHex() !== hex) colOk = false;
  const bb = boxWorld(mesh);
  const ctr = bb.getCenter(new THREE.Vector3());
  const gySub = mesh.parent && mesh.parent.userData ? mesh.parent.userData.groundY : NaN;
  if (!(near(ctr.x, webX(ps2x), 1e-3) && near(ctr.z, webZ(ps2y), 1e-3)
    && near(ctr.y, gySub + cz, 1e-3)
    && near(bb.max.x - bb.min.x, w, 1e-3) && near(bb.max.z - bb.min.z, d, 1e-3)
    && near(bb.max.y - bb.min.y, h, 1e-3))) posOk = false;
  const isGlow = mesh.userData.isToepfereiP76Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== hex) glowOk = false;
}
check('alle 46 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 46 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 46 Boxen: Weltmitten exakt (PS2->Web ueber Site-Mitte, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 5 Header-glow-Boxen leuchten (Feuerloch/Schild/Fenster/2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isToepfereiP76Glow === true).length === 5);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 46 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createToepfereiP76(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.each === undefined
  && slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const flue = slopeMesh.get('toepferei-p76-brennofen-abzug');
check('Schraege: Abzug-Oberkante bei heightAt(Ofen) + 4,95',
  !!flue && near(boxWorld(flue).max.y, slope(L.kiln.x, L.kiln.z) + 4.95, 1e-3));
const mouth = slopeMesh.get('toepferei-p76-brennofen-feuerloch');
check('Schraege: Feuerloch-Mitte bei heightAt(Ofen) + 0,95',
  !!mouth && near(boxWorld(mouth).getCenter(new THREE.Vector3()).y, slope(L.kiln.x, L.kiln.z) + 0.95, 1e-3));
const lampHead1 = slopeMesh.get('toepferei-p76-leuchte-1-kopf');
check('Schraege: Leuchtenkopf-Mitte bei heightAt(Leuchte 1) + 3,31',
  !!lampHead1 && near(boxWorld(lampHead1).getCenter(new THREE.Vector3()).y, slope(L.lamps[0].x, L.lamps[0].z) + 3.31, 1e-3));
const gateMesh = slopeMesh.get('toepferei-p76-zaun-tor');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!gateMesh && near(boxWorld(gateMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createToepfereiP76(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.kilnGroundY, groundHeightAt(L.kiln.x, L.kiln.z)));

/* ---------- Leucht-Tick ---------- */
check('toepfereiP76GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  toepfereiP76GlowAt(12) === 0.35 && toepfereiP76GlowAt(21) === 2.2 && toepfereiP76GlowAt(3) === 2.2);
check('toepfereiP76GlowAt: NaN faellt auf Tag zurueck', toepfereiP76GlowAt(NaN) === 0.35);
const tickRoot = createToepfereiP76();
const t0 = updateToepfereiP76(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 5 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 5);
check('Tick Tag: beide Glow-Materialien exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35)
  && near(tickRoot.userData.glowMaterials[1].emissiveIntensity, 0.35));
const t1 = updateToepfereiP76(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 5
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity)
  && near(tickRoot.userData.glowMaterials[1].emissiveIntensity, t1.glowIntensity));
const tNull = updateToepfereiP76(null, NaN, NaN, NaN);
check('Tick ohne Baum/ungueltig: Zaehler 0, Tag-Regel als reine Regel',
  tNull.glowFaces === 0 && tNull.baseIntensity === 0.35 && tNull.pulse === 0);

/* ---------- Abstände live (ohne feste Nachbarn) ---------- */
const worldRects = EXPECTED.map(([name]) => {
  const bb = boxWorld(meshByName.get(name));
  return { name, x0: bb.min.x, x1: bb.max.x, z0: bb.min.z, z1: bb.max.z };
});
const allRoadSegs = [...HESEPE_ROADS, ...RESIDENTIAL_STREETS];
let minRoadEdge = Infinity;
let minRoadWhat = '';
for (const r of worldRects) {
  for (const s of allRoadSegs) {
    const d = segRectDist(r, s);
    if (d < minRoadEdge) { minRoadEdge = d; minRoadWhat = r.name + ' zu ' + s.id; }
  }
}
check(`jede Box-Kante >= 4,5 m ab jeder Fahrbahn-Mittellinie (Minimum ${minRoadEdge.toFixed(2)} m: ${minRoadWhat})`,
  minRoadEdge >= 4.5);
const railX = HESEPE_WORLD.railX;
let minRailEdge = Infinity;
for (const r of worldRects) {
  const d = r.x1 < railX ? railX - r.x1 : (r.x0 > railX ? r.x0 - railX : 0);
  minRailEdge = Math.min(minRailEdge, d);
}
check(`jede Box-Kante >= 11 m ab Gleisachse x=${railX} (Minimum ${minRailEdge.toFixed(1)} m)`,
  minRailEdge >= 11);
const neighborPoints = [];
const neighborRects = [];
function collectNeighbors(obj, depth) {
  if (!obj || typeof obj !== 'object' || depth > 6) return;
  if (Number.isFinite(obj.x) && Number.isFinite(obj.z)) {
    neighborPoints.push({ x: obj.x, z: obj.z });
    if (obj.footprint && Number.isFinite(obj.footprint.hw) && Number.isFinite(obj.footprint.hd)) {
      neighborRects.push({
        x0: obj.x - obj.footprint.hw, x1: obj.x + obj.footprint.hw,
        z0: obj.z - obj.footprint.hd, z1: obj.z + obj.footprint.hd
      });
    }
  }
  for (const v of Object.values(obj)) if (v && typeof v === 'object') collectNeighbors(v, depth + 1);
}
for (const [k, v] of Object.entries(WORLD)) {
  if (/_LAYOUT$/.test(k) && k !== 'TOEPFEREI_P76_LAYOUT') collectNeighbors(v, 0);
}
check('Nachbar-Erfassung aus allen anderen Layouts ist aktiv',
  neighborPoints.length > 50 && neighborRects.length > 20);
const minCenterDist = neighborPoints.reduce((m, p) => Math.min(m, dist(L.site.x, L.site.z, p.x, p.z)), Infinity);
check(`Site-Mitte >= 25 m ab jedem Bestands-Punkt (Minimum ${minCenterDist.toFixed(1)} m)`,
  minCenterDist >= 25);
const minNeighborRect = neighborRects.reduce((m, r) => Math.min(m, rectRectDist(siteRect, r)), Infinity);
check(`Site-Fussabdruck >= 3 m ab jedem Bestands-Fussabdruck (Minimum ${minNeighborRect.toFixed(2)} m)`,
  minNeighborRect >= 3);

/* ---------- Welt-Integration ---------- */
const obstacleCalls = [];
const blockerCalls = [];
const world = buildHesepeWorld({
  addObstacle: (x, z, r) => obstacleCalls.push([x, z, r]),
  addBulliBlocker: (x, z, r) => blockerCalls.push([x, z, r])
});
check('Welt exportiert die Toepferei-Gruppe unter hesepe-world',
  !!world.toepfereiP76 && world.toepfereiP76.name === 'hesepe-toepferei-p76'
  && world.toepfereiP76.parent !== null && world.toepfereiP76.parent.name === 'hesepe-world');
check('Statistik P76: Gruppe/Ofen/Scheibe/Gestelle/Stand/Haufen/Holz/Huette/Zaun/Tor/Boxen/Glow',
  world.counts.toepfereiP76 === 1 && world.counts.kilnsP76 === 1
  && world.counts.wheelStationsP76 === 1 && world.counts.dryingRacksP76 === 2
  && world.counts.marketStallsP76 === 1 && world.counts.clayHeapsP76 === 1
  && world.counts.woodStacksP76 === 1 && world.counts.workHutsP76 === 1
  && world.counts.fencesP76 === 1 && world.counts.gatesP76 === 1
  && world.counts.yardLampsP76 === 2 && world.counts.toepfereiBoxesP76 === 46
  && world.counts.glowBoxesP76 === 5);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p76ObstacleDefs = [L.kiln, L.wheel, ...L.dryingRacks, L.stall, L.clay, L.wood, L.hut, ...L.lamps];
check('jede P76-Untergruppe (ausser Zaun) meldet Hindernis + Bulli-Blocker',
  p76ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P76-Untergruppe',
  findAll(world.toepfereiP76, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.toepfereiP76.userData.glowMaterials[0];
const mouthMatWorld = world.toepfereiP76.userData.glowMaterials[1];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
const dayMouth = mouthMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
const nightMouth = mouthMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P76-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);
check(`Welt-Tick schaltet Feuerloch mit (Tag ${dayMouth.toFixed(2)}, Nacht ${nightMouth.toFixed(2)})`,
  dayMouth < 0.6 && nightMouth > dayMouth + 1.0);

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

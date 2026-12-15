/* Web-Grafik-Pfeiler 73: Gaertnerei mit Gewaechshaus
   (Grundmauern bis 0,90 m, Glaswaende bis 2,70 m, First
   3,35 m), 2 Pflanztischen mit Anzucht-Schalen und
   Setzlingen, 2 Anzuchtbeeten, Geraeteschuppen,
   Wassertank, Komposthaufen, Wegeplatten, Topfstapel,
   Zaun mit Tor und 2 Hofleuchten
   (src/hesepe_world.js, Gruppe hesepe-gaertnerei-p73).
   Geprueft werden: genau 45 Boxen exakt nach
   gta_ps2_gfx_gaertnerei_p73.h (Masse, Hoehenmitten ab
   Untergruppen-Boden, Farben, glow), alle Teile exakt auf
   heightAt(x, z) (Standard groundHeightAt, dazu eigene
   Schraege), Leucht-Tick Tag/Nacht plus Puls ueber
   elapsed, Zaehler in Gruppe/Statistik, 0 PointLights und
   Abstand zu Fahrbahnmitten/Gleisachse/Bestands-Punkten
   aus den exportierten Daten (keine festen Nachbarn). */
import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, GAERTNEREI_P73_CFG,
  GAERTNEREI_P73_LAYOUT, buildHesepeWorld, createGaertnereiP73,
  groundHeightAt, gaertnereiP73GlowAt, updateGaertnereiP73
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
  let t0 = 0, t1 = 1;
  const dx = x1 - x0, dz = z1 - z0;
  const clip = (p, q) => {
    if (Math.abs(p) < 1e-12) return q >= 0;
    const t = q / p;
    if (p < 0) { if (t > t1) return false; if (t < t0) t0 = t; }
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
    d = Math.min(d, distToSegment(s.x1, s.z1, ex0, ez0, ex1, ez1));
  }
  return d;
}
function rectRectDist(a, b) {
  const dx = Math.max(b.x0 - a.x1, a.x0 - b.x1, 0);
  const dz = Math.max(b.z0 - a.z1, a.z0 - b.z1, 0);
  return Math.hypot(dx, dz);
}
const boxWorld = (mesh) => new THREE.Box3().setFromObject(mesh);
const L = GAERTNEREI_P73_LAYOUT;
const C = GAERTNEREI_P73_CFG;

/* Erwartung exakt aus gta_ps2_gfx_gaertnerei_p73.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow]. */
const EXPECTED = [
  ['gaertnerei-p73-gewaechshaus-boden', -246, 209, 0.075, 16.4, 0.15, 8.4, 0x96928a, 0],
  ['gaertnerei-p73-gewaechshaus-grundmauer-nord', -246, 212.8, 0.525, 16, 0.75, 0.4, 0xceccbe, 0],
  ['gaertnerei-p73-gewaechshaus-grundmauer-sued', -246, 205.2, 0.525, 16, 0.75, 0.4, 0xceccbe, 0],
  ['gaertnerei-p73-gewaechshaus-grundmauer-west', -253.8, 209, 0.525, 0.4, 0.75, 7.2, 0xceccbe, 0],
  ['gaertnerei-p73-gewaechshaus-grundmauer-ost', -238.2, 209, 0.525, 0.4, 0.75, 7.2, 0xceccbe, 0],
  ['gaertnerei-p73-gewaechshaus-glaswand-nord', -246, 212.8, 1.8, 16, 1.8, 0.4, 0xa8d6d0, 0],
  ['gaertnerei-p73-gewaechshaus-glaswand-sued-west', -250.35, 205.2, 1.8, 7.3, 1.8, 0.4, 0xa8d6d0, 0],
  ['gaertnerei-p73-gewaechshaus-glaswand-sued-ost', -241.65, 205.2, 1.8, 7.3, 1.8, 0.4, 0xa8d6d0, 0],
  ['gaertnerei-p73-gewaechshaus-glaswand-west', -253.8, 209, 1.8, 0.4, 1.8, 7.2, 0xa8d6d0, 0],
  ['gaertnerei-p73-gewaechshaus-glaswand-ost', -238.2, 209, 1.8, 0.4, 1.8, 7.2, 0xa8d6d0, 0],
  ['gaertnerei-p73-gewaechshaus-tuer', -246, 204.96, 1.425, 1.4, 2.55, 0.08, 0x54786e, 0],
  ['gaertnerei-p73-gewaechshaus-dach', -246, 209, 2.85, 16.8, 0.3, 8.8, 0x96c4c0, 0],
  ['gaertnerei-p73-gewaechshaus-firstbalken', -246, 209, 3.175, 16.4, 0.35, 3, 0x5a6e68, 0],
  ['gaertnerei-p73-pflanztisch-1-bein-west', -253.7, 200, 0.375, 0.15, 0.75, 1.5, 0x6e5436, 0],
  ['gaertnerei-p73-pflanztisch-1-bein-ost', -248.3, 200, 0.375, 0.15, 0.75, 1.5, 0x6e5436, 0],
  ['gaertnerei-p73-pflanztisch-1-platte', -251, 200, 0.825, 6, 0.15, 1.7, 0x96744a, 0],
  ['gaertnerei-p73-pflanztisch-2-bein-west', -245.7, 200, 0.375, 0.15, 0.75, 1.5, 0x6e5436, 0],
  ['gaertnerei-p73-pflanztisch-2-bein-ost', -240.3, 200, 0.375, 0.15, 0.75, 1.5, 0x6e5436, 0],
  ['gaertnerei-p73-pflanztisch-2-platte', -243, 200, 0.825, 6, 0.15, 1.7, 0x96744a, 0],
  ['gaertnerei-p73-anzucht-1-erdschale', -251, 200, 0.97, 5, 0.14, 1.2, 0x4a3a28, 0],
  ['gaertnerei-p73-anzucht-1-setzlinge', -251, 200, 1.18, 4.6, 0.28, 0.95, 0x56a848, 0],
  ['gaertnerei-p73-anzucht-2-erdschale', -243, 200, 0.97, 5, 0.14, 1.2, 0x4a3a28, 0],
  ['gaertnerei-p73-anzucht-2-setzlinge', -243, 200, 1.18, 4.6, 0.28, 0.95, 0x56a848, 0],
  ['gaertnerei-p73-beet-1-rahmen', -233, 202, 0.225, 5, 0.45, 1.4, 0x80603c, 0],
  ['gaertnerei-p73-beet-1-gruenreihe', -233, 202, 0.565, 4.6, 0.23, 1.1, 0x609646, 0],
  ['gaertnerei-p73-beet-2-rahmen', -233, 207, 0.225, 5, 0.45, 1.4, 0x80603c, 0],
  ['gaertnerei-p73-beet-2-gruenreihe', -233, 207, 0.565, 4.6, 0.23, 1.1, 0x609646, 0],
  ['gaertnerei-p73-schuppen-koerper', -229, 212, 1.2, 5, 2.4, 3.5, 0x968460, 0],
  ['gaertnerei-p73-schuppen-dach', -229, 212, 2.525, 5.4, 0.25, 3.9, 0x545860, 0],
  ['gaertnerei-p73-schuppen-tuer', -229, 210.21, 1.05, 1.2, 1.9, 0.08, 0x60482e, 0],
  ['gaertnerei-p73-tank-rahmen', -227, 199, 0.25, 2.5, 0.5, 2.5, 0x60646a, 0],
  ['gaertnerei-p73-tank-koerper', -227, 199, 1.225, 2.1, 1.45, 2.1, 0xd2e0e8, 0],
  ['gaertnerei-p73-kompost-stufe-unten', -257, 214, 0.3, 3.5, 0.6, 2.5, 0x5c5434, 0],
  ['gaertnerei-p73-kompost-stufe-oben', -257, 214, 0.825, 2.3, 0.45, 1.7, 0x68603a, 0],
  ['gaertnerei-p73-wege-platte-west', -248, 195.5, 0.04, 7, 0.08, 1.8, 0xa8a08e, 0],
  ['gaertnerei-p73-wege-platte-ost', -240, 195.5, 0.04, 7, 0.08, 1.8, 0xa8a08e, 0],
  ['gaertnerei-p73-topfstapel-stapel', -226, 196.5, 0.55, 1.4, 1.1, 1.4, 0xb06648, 0],
  ['gaertnerei-p73-zaun-sued-west', -251, 193.05, 0.85, 16, 1.7, 0.1, 0x60686e, 0],
  ['gaertnerei-p73-zaun-tor', -241, 193.05, 0.85, 4, 1.7, 0.1, 0x346096, 0],
  ['gaertnerei-p73-zaun-sued-ost', -230, 193.05, 0.85, 18, 1.7, 0.1, 0x60686e, 0],
  ['gaertnerei-p73-zaun-ost', -221.05, 205.05, 0.85, 0.1, 1.7, 23.9, 0x60686e, 0],
  ['gaertnerei-p73-leuchte-1-mast', -258.4, 197, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['gaertnerei-p73-leuchte-1-kopf', -258.4, 197, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['gaertnerei-p73-leuchte-2-mast', -222, 215, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['gaertnerei-p73-leuchte-2-kopf', -222, 215, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
];
const webX = (ps2x) => ps2x;
const webZ = (ps2y) => -ps2y;
const allDefs = [L.site, L.greenhouse, ...L.plantingTables, ...L.seedlingTrays,
  ...L.coldFrames, L.shed, L.tank, L.compost, L.ways, L.potStack, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 45 Boxen (P73_BOX_COUNT)', EXPECTED.length === 45);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25);
check('CFG: Gewaechshaus First 3,35 m, Glas bis 2,70 m',
  C.greenhouse.ridgeTopY === 3.35 && C.greenhouse.glassTopY === 2.7 && C.greenhouse.baseTopY === 0.9);
check('CFG: Pflanztisch-Platte 0,90 m, Schale bis 1,32 m, Beet 0,68 m',
  C.tables.topY === 0.9 && C.tables.trayTopY === 1.32 && C.coldFrames.topY === 0.68);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('Layout: 2 Tische, 2 Schalen, 2 Beete, 2 Hofleuchten',
  L.plantingTables.length === 2 && L.seedlingTrays.length === 2
  && L.coldFrames.length === 2 && L.lamps.length === 2);
check('Layout: 15 Gruppen-Defs (Site/GH/Tische/Schalen/Beete/Schuppen/Tank/Kompost/Wege/Topf/Leuchten)',
  allDefs.length === 15);
const allRoadSegsLive = [...HESEPE_ROADS, ...RESIDENTIAL_STREETS];
for (const def of allDefs) {
  const roadLive = Math.min(...allRoadSegsLive.map((s) => distToSegment(def.x, def.z, s.x0, s.z0, s.x1, s.z1)));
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
const root = createGaertnereiP73();
check('Gruppenname ist hesepe-gaertnerei-p73', root.name === 'hesepe-gaertnerei-p73');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 15 Untergruppen', root.children.length === 15 && root.userData.groupCount === 15);
check('userData: 45 Boxen, 2 Leuchtflaechen',
  root.userData.boxCount === 45 && root.userData.glowCount === 2);
check('userData: Gewaechshaus 1, Tische 2, Schalen 2, Beete 2',
  root.userData.greenhouseCount === 1 && root.userData.plantingTableCount === 2
  && root.userData.seedlingTrayCount === 2 && root.userData.coldFrameCount === 2);
check('userData: Schuppen/Tank/Kompost/Topf/Zaun/Tor je 1, Leuchten 2',
  root.userData.shedCount === 1 && root.userData.tankCount === 1
  && root.userData.compostCount === 1 && root.userData.potStackCount === 1
  && root.userData.fenceCount === 1 && root.userData.gateCount === 1 && root.userData.lampCount === 2);
check('0 PointLights und 0 Lichter in der Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0
  && findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Nachkomme ist isDynamicEffect',
  findAll(root, (o) => o !== root && o.userData.isDynamicEffect !== true).length === 0);
const subs = root.children;
for (const g of subs) {
  const defHit = allDefs.find((d) => d.id === g.userData.id);
  check(`Untergruppe ${g.name}: Def, groundY auf groundHeightAt, Lage relativ zur Site`,
    !!defHit && g.userData.isGaertnereiP73 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Gewaechshaus-Oberkante bei ground + 3,35 (First, nicht mittlere Dachstufe)',
  near(subById(L.greenhouse.id).userData.topY, groundHeightAt(L.greenhouse.x, L.greenhouse.z) + 3.35));
check('Schuppen-Oberkante bei ground + 2,65, Tank bei ground + 1,95',
  near(subById(L.shed.id).userData.topY, groundHeightAt(L.shed.x, L.shed.z) + 2.65)
  && near(subById(L.tank.id).userData.topY, groundHeightAt(L.tank.x, L.tank.z) + 1.95));
for (const def of L.lamps) {
  check(`Leuchte ${def.id}: Oberkante bei ground + 3,42`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 3.42));
}
check('Zaun-Oberkante bei Site-ground + 1,70',
  near(subById(L.site.id).userData.topY, groundHeightAt(L.site.x, L.site.z) + 1.7));

/* ---------- Alle 45 Boxen exakt (Standard-Terrain) ---------- */
root.updateMatrixWorld(true);
const meshByName = new Map();
for (const o of findAll(root, (n) => n.isMesh === true)) meshByName.set(o.name, o);
check('genau 45 benannte Gaertnerei-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('gaertnerei-p73-')).length === 45);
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
  const isGlow = mesh.userData.isGaertnereiP73Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== 0xffeec8) glowOk = false;
}
check('alle 45 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 45 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 45 Boxen: Weltmitten exakt (Web x = PS2 x, Web z = -PS2 y, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 2 Header-glow-Boxen leuchten (2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isGaertnereiP73Glow === true).length === 2);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 45 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createGaertnereiP73(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.each === undefined
  && slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const ridge = slopeMesh.get('gaertnerei-p73-gewaechshaus-firstbalken');
check('Schraege: Firstbalken-Oberkante bei heightAt(Gewaechshaus) + 3,35',
  !!ridge && near(boxWorld(ridge).max.y, slope(L.greenhouse.x, L.greenhouse.z) + 3.35, 1e-3));
const tray = slopeMesh.get('gaertnerei-p73-anzucht-1-setzlinge');
check('Schraege: Setzlingsreihe-Oberkante bei heightAt(Schale 1) + 1,32',
  !!tray && near(boxWorld(tray).max.y, slope(L.seedlingTrays[0].x, L.seedlingTrays[0].z) + 1.32, 1e-3));
const lampHead1 = slopeMesh.get('gaertnerei-p73-leuchte-1-kopf');
check('Schraege: Leuchtenkopf-Mitte bei heightAt(Leuchte 1) + 3,31',
  !!lampHead1 && near(boxWorld(lampHead1).getCenter(new THREE.Vector3()).y, slope(L.lamps[0].x, L.lamps[0].z) + 3.31, 1e-3));
const gateMesh = slopeMesh.get('gaertnerei-p73-zaun-tor');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!gateMesh && near(boxWorld(gateMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createGaertnereiP73(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.greenhouseGroundY, groundHeightAt(L.greenhouse.x, L.greenhouse.z)));

/* ---------- Leucht-Tick ---------- */
check('gaertnereiP73GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  gaertnereiP73GlowAt(12) === 0.35 && gaertnereiP73GlowAt(21) === 2.2 && gaertnereiP73GlowAt(3) === 2.2);
check('gaertnereiP73GlowAt: NaN faellt auf Tag zurueck', gaertnereiP73GlowAt(NaN) === 0.35);
const tickRoot = createGaertnereiP73();
const t0 = updateGaertnereiP73(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 2 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 2);
check('Tick Tag: Material-Intensitaet exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35));
const t1 = updateGaertnereiP73(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 2
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity));
const tNull = updateGaertnereiP73(null, NaN, NaN, NaN);
check('Tick ohne Baum/ungueltig: Zaehler 0, Tag-Regel als reine Regel',
  tNull.glowFaces === 0 && tNull.baseIntensity === 0.35 && tNull.pulse === 0);

/* ---------- Abstaende live (ohne feste Nachbarn) ---------- */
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
  if (/_LAYOUT$/.test(k) && k !== 'GAERTNEREI_P73_LAYOUT') collectNeighbors(v, 0);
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
check('Welt exportiert die Gaertnerei-Gruppe unter hesepe-world',
  !!world.gaertnereiP73 && world.gaertnereiP73.name === 'hesepe-gaertnerei-p73'
  && world.gaertnereiP73.parent !== null && world.gaertnereiP73.parent.name === 'hesepe-world');
check('Statistik P73: Gruppe/GH/Tische/Schalen/Beete/Schuppen/Tank/Kompost/Topf/Zaun/Tor/Boxen',
  world.counts.gaertnereiP73 === 1 && world.counts.greenhousesP73 === 1
  && world.counts.plantingTablesP73 === 2 && world.counts.seedlingTraysP73 === 2
  && world.counts.coldFramesP73 === 2 && world.counts.shedsP73 === 1
  && world.counts.tanksP73 === 1 && world.counts.compostHeapsP73 === 1
  && world.counts.potStacksP73 === 1 && world.counts.fencesP73 === 1
  && world.counts.gatesP73 === 1 && world.counts.yardLampsP73 === 2
  && world.counts.gaertnereiBoxesP73 === 45);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p73ObstacleDefs = [L.greenhouse, ...L.plantingTables, ...L.coldFrames,
  L.shed, L.tank, L.compost, L.potStack, ...L.lamps];
check('jede P73-Untergruppe (ausser Zaun/Schalen/Wege) meldet Hindernis + Bulli-Blocker',
  p73ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P73-Untergruppe',
  findAll(world.gaertnereiP73, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.gaertnereiP73.userData.glowMaterials[0];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P73-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

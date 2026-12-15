/* Web-Grafik-Pfeiler 78: Offenes Dorfbackhaus mit
   rechteckigem Steinofen (Ofenmaul glow, Eisensturz,
   Schornstein 3,80 m), offenem Pfostendach ohne
   Waende, Brotschieber mit Laib, Backtisch mit
   Teigmulde, Verkaufstisch mit Brotware und
   Haengeschild, Holzlager mit Hackklotz, Mehlplatz,
   Zaun mit Tor und 2 Hofleuchten
   (src/hesepe_world.js, Gruppe hesepe-dorfbackhaus-p78).
   Geprueft werden: genau 46 Boxen exakt nach
   gta_ps2_gfx_dorfbackhaus_p78.h (Masse, Hoehenmitten
   ab Untergruppen-Boden, Farben, glow), alle Teile
   exakt auf heightAt(x, z) (Standard groundHeightAt,
   dazu eigene Schraege), Leucht-Tick Tag/Nacht plus
   Puls ueber elapsed, Zaehler in Gruppe/Statistik,
   0 PointLights, Nordost-Lage (Web: x positiv,
   z negativ, Fussabdruck ueber 30 m zu beiden Achsen)
   und Abstand zu Fahrbahnmitten/Gleisachse/Bestands-
   Punkten aus den exportierten Daten (keine festen
   Nachbarn). */
import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, BACKHAUS_P78_CFG,
  BACKHAUS_P78_LAYOUT, buildHesepeWorld, createBackhausP78,
  groundHeightAt, backhausP78GlowAt, updateBackhausP78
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
    else { if (t < t1) t1 = t; }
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
const L = BACKHAUS_P78_LAYOUT;
const C = BACKHAUS_P78_CFG;

/* Erwartung exakt aus gta_ps2_gfx_dorfbackhaus_p78.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow]. */
const EXPECTED = [
  ['backhaus-p78-steinofen-plinthe', 410, 186, 0.1, 7.8, 0.2, 5.8, 0x96928a, 0],
  ['backhaus-p78-steinofen-koerper-unten', 410, 186, 0.95, 7.2, 1.5, 5.2, 0xac664e, 0],
  ['backhaus-p78-steinofen-koerper-oben', 410, 186, 2.05, 6.4, 0.7, 4.4, 0xbc765a, 0],
  ['backhaus-p78-steinofen-deckplatte', 410, 186, 2.55, 7, 0.3, 5, 0x68605a, 0],
  ['backhaus-p78-steinofen-schornstein', 412.8, 188.2, 3.15, 0.9, 0.9, 0.9, 0x964c3a, 0],
  ['backhaus-p78-steinofen-schornsteinkappe', 412.8, 188.2, 3.7, 1.24, 0.2, 1.24, 0x46484e, 0],
  ['backhaus-p78-steinofen-ofenmaul', 410, 183.34, 1, 2.2, 1.1, 0.12, 0xff8c28, 1],
  ['backhaus-p78-steinofen-eisensturz', 410, 183.33, 1.725, 2.7, 0.35, 0.14, 0x3e4044, 0],
  ['backhaus-p78-steinofen-vortritt', 410, 181.3, 0.15, 4.8, 0.3, 2.6, 0x96928a, 0],
  ['backhaus-p78-steinofen-waermestufe', 408.2, 187, 2.85, 2.6, 0.3, 2.2, 0x9e5442, 0],
  ['backhaus-p78-pfostendach-pfosten-suedwest', 402.2, 171.2, 1.55, 0.24, 3.1, 0.24, 0x604a32, 0],
  ['backhaus-p78-pfostendach-pfosten-suedost', 419.8, 171.2, 1.55, 0.24, 3.1, 0.24, 0x604a32, 0],
  ['backhaus-p78-pfostendach-pfosten-nordwest', 402.2, 180.5, 1.55, 0.24, 3.1, 0.24, 0x604a32, 0],
  ['backhaus-p78-pfostendach-pfosten-nordost', 419.8, 180.5, 1.55, 0.24, 3.1, 0.24, 0x604a32, 0],
  ['backhaus-p78-pfostendach-dach-unten', 411, 175.85, 3.225, 19.2, 0.25, 10.3, 0x86623e, 0],
  ['backhaus-p78-pfostendach-dach-oben', 411, 175.85, 3.45, 17.2, 0.2, 8.3, 0x6e5032, 0],
  ['backhaus-p78-brotschieber-blatt', 410, 181.2, 1, 1.1, 0.1, 3.8, 0xc4a470, 0],
  ['backhaus-p78-brotschieber-griff', 410, 178.55, 1.02, 0.18, 0.1, 1.5, 0x6e5236, 0],
  ['backhaus-p78-brotschieber-laib', 410, 182.2, 1.2, 0.9, 0.3, 1.3, 0xd8a460, 0],
  ['backhaus-p78-backtisch', 410, 174.5, 0.475, 5.6, 0.95, 2.4, 0x96744e, 0],
  ['backhaus-p78-backplatz-teigmulde', 410, 174.5, 1.1, 4.4, 0.3, 1.7, 0xe8d6b2, 0],
  ['backhaus-p78-backplatz-hocker', 410, 172.4, 0.275, 1, 0.55, 1, 0x6e5236, 0],
  ['backhaus-p78-verkaufstisch-theke', 431, 176, 0.55, 9.6, 1.1, 2.2, 0x96744e, 0],
  ['backhaus-p78-verkaufstisch-rueckbrett', 431, 177.35, 1.1, 9.6, 2.2, 0.16, 0x785c3e, 0],
  ['backhaus-p78-verkaufstisch-brotware', 431, 176.2, 1.28, 8.4, 0.36, 1.3, 0xd8a460, 0],
  ['backhaus-p78-verkaufstisch-haengeschild', 431, 177.21, 1.85, 3.6, 0.4, 0.12, 0xffeec8, 1],
  ['backhaus-p78-verkaufstisch-pfosten-west', 426.7, 174.6, 1.35, 0.18, 2.7, 0.18, 0x604a32, 0],
  ['backhaus-p78-verkaufstisch-pfosten-ost', 435.3, 174.6, 1.35, 0.18, 2.7, 0.18, 0x604a32, 0],
  ['backhaus-p78-verkaufstisch-vordach-unten', 431, 176, 2.825, 10.8, 0.25, 3.8, 0xe2d6b6, 0],
  ['backhaus-p78-verkaufstisch-vordach-oben', 431, 176, 3.075, 9.2, 0.25, 2.6, 0x7a8e68, 0],
  ['backhaus-p78-verkaufstisch-kistenkorb', 425.4, 176, 0.35, 1.4, 0.7, 1.8, 0x947046, 0],
  ['backhaus-p78-holzlager-stapel-unten', 433, 190, 0.35, 6.8, 0.7, 3, 0x805e3a, 0],
  ['backhaus-p78-holzlager-stapel-oben', 433, 190, 0.95, 6, 0.5, 2.5, 0x947046, 0],
  ['backhaus-p78-holzlager-deckbohle', 433, 190, 1.32, 6.6, 0.24, 2.8, 0x604a32, 0],
  ['backhaus-p78-holzlager-hackklotz', 428.2, 190, 0.3, 1.6, 0.6, 1.6, 0xc4a87c, 0],
  ['backhaus-p78-mehlplatz-sack-unten', 430, 168.5, 0.35, 2.2, 0.7, 1.8, 0xd8caa8, 0],
  ['backhaus-p78-mehlplatz-sack-oben', 430, 168.5, 0.92, 1.7, 0.44, 1.4, 0xe6dabc, 0],
  ['backhaus-p78-mehlplatz-teigmulde', 436.5, 168.5, 0.45, 3.2, 0.9, 1.9, 0x6e5236, 0],
  ['backhaus-p78-zaun-sued-west', 407, 165.6, 0.8, 16, 1.6, 0.1, 0x60686e, 0],
  ['backhaus-p78-zaun-tor', 417, 165.6, 0.8, 4, 1.6, 0.1, 0x346096, 0],
  ['backhaus-p78-zaun-sued-ost', 430, 165.6, 0.8, 22, 1.6, 0.1, 0x60686e, 0],
  ['backhaus-p78-zaun-ost', 441.4, 178, 0.8, 0.1, 1.6, 24.8, 0x60686e, 0],
  ['backhaus-p78-leuchte-1-mast', 400.5, 167.5, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['backhaus-p78-leuchte-1-kopf', 400.5, 167.5, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['backhaus-p78-leuchte-2-mast', 439.5, 193, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['backhaus-p78-leuchte-2-kopf', 439.5, 193, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],];
const webX = (ps2x) => L.site.x + (ps2x - 420);
const webZ = (ps2y) => L.site.z - (ps2y - 180);
const allDefs = [L.site, L.oven, L.canopy, L.work, L.stall, L.wood, L.flour, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 46 Boxen (P78_BOX_COUNT)', EXPECTED.length === 46);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25);
check('CFG: Steinofen Schornstein 3,80 m, Koerper bis 2,40, Maul 0,45..1,55',
  C.oven.chimneyTopY === 3.8 && C.oven.bodyTopY === 2.4 && C.oven.slabTopY === 2.7
  && C.oven.mouthY0 === 0.45 && C.oven.mouthY1 === 1.55 && C.oven.lintelTopY === 1.9);
check('CFG: Pfostendach 4 Pfosten bis 3,10, Dach bis 3,55',
  C.canopy.posts === 4 && C.canopy.postTopY === 3.1 && C.canopy.roofTopY === 3.55);
check('CFG: Brotschieber Blatt 0,95..1,05, Laib 1,35, Mulde 1,25',
  C.work.peelY0 === 0.95 && C.work.peelY1 === 1.05 && C.work.loafTopY === 1.35
  && C.work.tableTopY === 0.95 && C.work.troughTopY === 1.25);
check('CFG: Verkaufstisch Theke 1,10, Ware 1,46, Vordach 3,20, Schild 1,65..2,05',
  C.stall.counterTopY === 1.1 && C.stall.wareTopY === 1.46
  && C.stall.canopyTopY === 3.2 && C.stall.signY0 === 1.65 && C.stall.signY1 === 2.05);
check('CFG: Holzlager 1,44, Mehlplatz Sack 1,14, Zaun 1,60',
  C.wood.topY === 1.44 && C.flour.topY === 1.14 && C.fence.height === 1.6);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('CFG: Boxen 46 gesamt, 4 glow', C.boxes.total === 46 && C.boxes.glow === 4);
check('Layout: 2 Hofleuchten', L.lamps.length === 2);
check('Layout: 9 Gruppen-Defs (Site/Ofen/Dach/Backplatz/Tisch/Lager/Platz/Leuchten)',
  allDefs.length === 9);
check('Layout: Site ist nordostlich (x>0, z<0) mit Fussabdruck ueber 30 m zu beiden Achsen',
  L.site.x === 415 && L.site.z === -160 && L.site.x > 0 && L.site.z < 0
  && L.site.x - L.site.footprint.hw > 30 && L.site.z + L.site.footprint.hd < -30);
for (const def of allDefs) {
  const roadLive = Math.min(...HESEPE_ROADS.map((s) => distToSegment(def.x, def.z, s.x0, s.z0, s.x1, s.z1)));
  const trackLive = Math.abs(HESEPE_WORLD.railX - def.x);
  check(`Layout ${def.id}: roadDistM/trackDistM live gerechnet`,
    near(def.roadDistM, roadLive, 0.15) && near(def.trackDistM, trackLive, 0.15));
  check(`Layout ${def.id}: footprintR = hypot(hw,hd)`,
    near(def.footprintR, Math.hypot(def.footprint.hw, def.footprint.hd), 0.02));
  check(`Layout ${def.id}: in der 1400-m-Welt mit Fussabdruck, NE-Achsenabstand >30 m`,
    Math.abs(def.x) + def.footprint.hw <= HESEPE_WORLD.half
    && Math.abs(def.z) + def.footprint.hd <= HESEPE_WORLD.half
    && def.x - def.footprint.hw > 30 && def.z + def.footprint.hd < -30);
}

/* ---------- Gruppe & Grundgeruest ---------- */
const root = createBackhausP78();
check('Gruppenname ist hesepe-dorfbackhaus-p78', root.name === 'hesepe-dorfbackhaus-p78');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 9 Untergruppen', root.children.length === 9 && root.userData.groupCount === 9);
check('userData: 46 Boxen, 4 Leuchtflaechen',
  root.userData.boxCount === 46 && root.userData.glowCount === 4);
check('userData: Ofen/Dach/Backplatz/Tisch/Lager/Platz je 1',
  root.userData.ovenCount === 1 && root.userData.canopyCount === 1
  && root.userData.workStationCount === 1 && root.userData.salesTableCount === 1
  && root.userData.woodStoreCount === 1 && root.userData.flourPlaceCount === 1);
check('userData: Zaun/Tor je 1, Leuchten 2',
  root.userData.fenceCount === 1 && root.userData.gateCount === 1
  && root.userData.lampCount === 2);
check('2 Glow-Materialien (warm + Ofenmaul-orange)',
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
    !!defHit && g.userData.isBackhausP78 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Ofen-Oberkante bei ground + 3,80 (Schornsteinkappe)',
  near(subById(L.oven.id).userData.topY, groundHeightAt(L.oven.x, L.oven.z) + 3.8));
check('Dach-Oberkante bei ground + 3,55, Backplatz-Laib bei ground + 1,35',
  near(subById(L.canopy.id).userData.topY, groundHeightAt(L.canopy.x, L.canopy.z) + 3.55)
  && near(subById(L.work.id).userData.topY, groundHeightAt(L.work.x, L.work.z) + 1.35));
check('Verkaufstisch-Oberkante bei ground + 3,20, Holzlager/Mehlplatz bei +1,44/+1,14',
  near(subById(L.stall.id).userData.topY, groundHeightAt(L.stall.x, L.stall.z) + 3.2)
  && near(subById(L.wood.id).userData.topY, groundHeightAt(L.wood.x, L.wood.z) + 1.44)
  && near(subById(L.flour.id).userData.topY, groundHeightAt(L.flour.x, L.flour.z) + 1.14));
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
check('genau 46 benannte Backhaus-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('backhaus-p78-')).length === 46);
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
  const isGlow = mesh.userData.isBackhausP78Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== hex) glowOk = false;
}
check('alle 46 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 46 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 46 Boxen: Weltmitten exakt (PS2->Web ueber Site-Mitte, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 4 Header-glow-Boxen leuchten (Ofenmaul/Schild/2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isBackhausP78Glow === true).length === 4);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 46 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createBackhausP78(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const capMesh = slopeMesh.get('backhaus-p78-steinofen-schornsteinkappe');
check('Schraege: Schornsteinkappen-Oberkante bei heightAt(Ofen) + 3,80',
  !!capMesh && near(boxWorld(capMesh).max.y, slope(L.oven.x, L.oven.z) + 3.8, 1e-3));
const mouthMesh = slopeMesh.get('backhaus-p78-steinofen-ofenmaul');
check('Schraege: Ofenmaul-Mitte bei heightAt(Ofen) + 1,00',
  !!mouthMesh && near(boxWorld(mouthMesh).getCenter(new THREE.Vector3()).y, slope(L.oven.x, L.oven.z) + 1.0, 1e-3));
const lampHead1 = slopeMesh.get('backhaus-p78-leuchte-1-kopf');
check('Schraege: Leuchtenkopf-Mitte bei heightAt(Leuchte 1) + 3,31',
  !!lampHead1 && near(boxWorld(lampHead1).getCenter(new THREE.Vector3()).y, slope(L.lamps[0].x, L.lamps[0].z) + 3.31, 1e-3));
const gateMesh = slopeMesh.get('backhaus-p78-zaun-tor');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!gateMesh && near(boxWorld(gateMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createBackhausP78(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.ovenGroundY, groundHeightAt(L.oven.x, L.oven.z)));

/* ---------- Leucht-Tick ---------- */
check('backhausP78GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  backhausP78GlowAt(12) === 0.35 && backhausP78GlowAt(21) === 2.2 && backhausP78GlowAt(3) === 2.2);
check('backhausP78GlowAt: NaN faellt auf Tag zurueck', backhausP78GlowAt(NaN) === 0.35);
const tickRoot = createBackhausP78();
const t0 = updateBackhausP78(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 4 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 4);
check('Tick Tag: beide Glow-Materialien exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35)
  && near(tickRoot.userData.glowMaterials[1].emissiveIntensity, 0.35));
const t1 = updateBackhausP78(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 4
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity)
  && near(tickRoot.userData.glowMaterials[1].emissiveIntensity, t1.glowIntensity));
const tNull = updateBackhausP78(null, NaN, NaN, NaN);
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
  if (/_LAYOUT$/.test(k) && k !== 'BACKHAUS_P78_LAYOUT') collectNeighbors(v, 0);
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
check('Welt exportiert die Backhaus-Gruppe unter hesepe-world',
  !!world.backhausP78 && world.backhausP78.name === 'hesepe-dorfbackhaus-p78'
  && world.backhausP78.parent !== null && world.backhausP78.parent.name === 'hesepe-world');
check('Statistik P78: Gruppe/Ofen/Dach/Backplatz/Tisch/Lager/Platz/Zaun/Tor/Boxen/Glow',
  world.counts.backhausP78 === 1 && world.counts.stoneOvensP78 === 1
  && world.counts.canopiesP78 === 1 && world.counts.workStationsP78 === 1
  && world.counts.salesTablesP78 === 1 && world.counts.woodStoresP78 === 1
  && world.counts.flourPlacesP78 === 1 && world.counts.fencesP78 === 1
  && world.counts.gatesP78 === 1 && world.counts.yardLampsP78 === 2
  && world.counts.backhausBoxesP78 === 46 && world.counts.glowBoxesP78 === 4);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p78ObstacleDefs = [L.oven, L.canopy, L.work, L.stall, L.wood, L.flour, ...L.lamps];
check('jede P78-Untergruppe (ausser Zaun) meldet Hindernis + Bulli-Blocker',
  p78ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P78-Untergruppe',
  findAll(world.backhausP78, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.backhausP78.userData.glowMaterials[0];
const mouthMatWorld = world.backhausP78.userData.glowMaterials[1];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
const dayMouth = mouthMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
const nightMouth = mouthMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P78-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);
check(`Welt-Tick schaltet Ofenmaul mit (Tag ${dayMouth.toFixed(2)}, Nacht ${nightMouth.toFixed(2)})`,
  dayMouth < 0.6 && nightMouth > dayMouth + 1.0);

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

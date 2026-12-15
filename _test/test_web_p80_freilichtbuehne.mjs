/* Web-Grafik-Pfeiler 80: Freilichtbuehne mit Podest
   und Portalbalken (4,95 m), rotem Vorhang (2 Bahnen
   plus Behang) vor bemalter Kulisse (Himmel bis
   4,90 m), 4 offenen Sitzreihen mit Bankbrettern,
   2 Scheinwerfermasten plus 2 Portal-Scheinwerfern,
   Kassenhaeuschen mit Leuchtfenster/-schild am
   offenen Tor, Zaun mit Torluecke und 2
   Hofleuchten (src/hesepe_world.js, Gruppe
   hesepe-freilichtbuehne-p80). Geprueft werden:
   genau 42 Boxen exakt nach
   gta_ps2_gfx_freilichtbuehne_p80.h (Masse,
   Hoehenmitten ab Untergruppen-Boden, Farben,
   glow), alle Teile exakt auf heightAt(x, z)
   (Standard groundHeightAt, dazu eigene Schraege),
   Leucht-Tick Tag/Nacht plus Puls ueber elapsed,
   Zaehler in Gruppe/Statistik, 0 PointLights und
   Abstand zu beiden Achsen (>30 m), Fahrbahnmitten/
   Gleisachse/Bestands-Punkten aus den exportierten
   Daten (keine festen Nachbarn). */
import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, FREILICHTBUEHNE_P80_CFG,
  FREILICHTBUEHNE_P80_LAYOUT, buildHesepeWorld, createFreilichtbuehneP80,
  groundHeightAt, freilichtbuehneP80GlowAt, updateFreilichtbuehneP80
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
const L = FREILICHTBUEHNE_P80_LAYOUT;
const C = FREILICHTBUEHNE_P80_CFG;

/* Erwartung exakt aus gta_ps2_gfx_freilichtbuehne_p80.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow]. */
const EXPECTED = [
  ['freilichtbuehne-p80-buehne-plinthe', 70, -141.5, 0.125, 16, 0.25, 6, 0x96928a, 0],
  ['freilichtbuehne-p80-buehne-koerper', 70, -141.5, 0.675, 14, 0.85, 5, 0x96744e, 0],
  ['freilichtbuehne-p80-buehne-vortritt', 70, -145.1, 0.35, 12, 0.7, 1.2, 0x805e3a, 0],
  ['freilichtbuehne-p80-buehne-stufe-west', 62.2, -145.3, 0.175, 1.6, 0.35, 1.1, 0x96928a, 0],
  ['freilichtbuehne-p80-buehne-pfosten-west', 63, -144.3, 2.375, 0.5, 4.25, 0.5, 0x3e4044, 0],
  ['freilichtbuehne-p80-buehne-pfosten-ost', 77, -144.3, 2.375, 0.5, 4.25, 0.5, 0x3e4044, 0],
  ['freilichtbuehne-p80-buehne-balken', 70, -144.3, 4.725, 15, 0.45, 0.6, 0x464a50, 0],
  ['freilichtbuehne-p80-buehne-stufe-ost', 77.8, -145.3, 0.175, 1.6, 0.35, 1.1, 0x96928a, 0],
  ['freilichtbuehne-p80-vorhang-west', 65.5, -144.75, 2.8, 5, 3.4, 0.2, 0x8a202a, 0],
  ['freilichtbuehne-p80-vorhang-ost', 74.5, -144.75, 2.8, 5, 3.4, 0.2, 0x8a202a, 0],
  ['freilichtbuehne-p80-vorhang-behang', 70, -144.95, 4.2, 14.4, 0.6, 0.2, 0x761a24, 0],
  ['freilichtbuehne-p80-scheinwerfer-portal-west', 66.5, -145.05, 3.45, 0.6, 0.3, 0.3, 0xffeec8, 1],
  ['freilichtbuehne-p80-scheinwerfer-portal-ost', 73.5, -145.05, 3.45, 0.6, 0.3, 0.3, 0xffeec8, 1],
  ['freilichtbuehne-p80-kulisse-himmel', 70, -138.4, 3, 13, 3.8, 0.25, 0xa8c4e0, 0],
  ['freilichtbuehne-p80-kulisse-huegel', 70, -138.65, 1.55, 12, 0.9, 0.15, 0x608c54, 0],
  ['freilichtbuehne-p80-kulisse-seite-west', 63.2, -141.5, 2.35, 0.25, 2.5, 5, 0x789660, 0],
  ['freilichtbuehne-p80-kulisse-seite-ost', 76.8, -141.5, 2.35, 0.25, 2.5, 5, 0x789660, 0],
  ['freilichtbuehne-p80-sitzreihe-1-unterbau', 70, -148.5, 0.15, 12, 0.3, 1, 0xa8a49c, 0],
  ['freilichtbuehne-p80-sitzreihe-1-bankbrett', 70, -148.5, 0.375, 12.4, 0.15, 1.1, 0x96744e, 0],
  ['freilichtbuehne-p80-sitzreihe-2-unterbau', 70, -150.2, 0.375, 12, 0.75, 1, 0xa8a49c, 0],
  ['freilichtbuehne-p80-sitzreihe-2-bankbrett', 70, -150.2, 0.825, 12.4, 0.15, 1.1, 0x96744e, 0],
  ['freilichtbuehne-p80-sitzreihe-3-unterbau', 70, -151.9, 0.6, 12, 1.2, 1, 0xa8a49c, 0],
  ['freilichtbuehne-p80-sitzreihe-3-bankbrett', 70, -151.9, 1.275, 12.4, 0.15, 1.1, 0x96744e, 0],
  ['freilichtbuehne-p80-sitzreihe-4-unterbau', 70, -153.6, 0.825, 12, 1.65, 1, 0xa8a49c, 0],
  ['freilichtbuehne-p80-sitzreihe-4-bankbrett', 70, -153.6, 1.725, 12.4, 0.15, 1.1, 0x96744e, 0],
  ['freilichtbuehne-p80-scheinwerfer-1-mast', 60.5, -146.5, 2.15, 0.24, 4.3, 0.24, 0x60646a, 0],
  ['freilichtbuehne-p80-scheinwerfer-1-kopf', 60.5, -146.5, 4.45, 0.7, 0.3, 0.5, 0xffeec8, 1],
  ['freilichtbuehne-p80-scheinwerfer-2-mast', 79.5, -146.5, 2.15, 0.24, 4.3, 0.24, 0x60646a, 0],
  ['freilichtbuehne-p80-scheinwerfer-2-kopf', 79.5, -146.5, 4.45, 0.7, 0.3, 0.5, 0xffeec8, 1],
  ['freilichtbuehne-p80-kassenhaus-koerper', 81.5, -156, 1.3, 3, 2.6, 2.5, 0xe8dcc6, 0],
  ['freilichtbuehne-p80-kassenhaus-dach', 81.5, -156, 2.75, 3.4, 0.3, 2.9, 0x484c54, 0],
  ['freilichtbuehne-p80-kassenhaus-fenster', 81.5, -157.31, 1.7, 1.6, 0.9, 0.12, 0xffeec8, 1],
  ['freilichtbuehne-p80-kassenhaus-schild', 81.5, -157.31, 2.425, 2.2, 0.25, 0.12, 0xffeec8, 1],
  ['freilichtbuehne-p80-kassenhaus-tuer', 83.06, -156, 1, 0.12, 2, 1, 0x346096, 0],
  ['freilichtbuehne-p80-zaun-sued-west', 66.75, -159, 0.8, 23.5, 1.6, 0.1, 0x60686e, 0],
  ['freilichtbuehne-p80-zaun-sued-ost', 84.25, -159, 0.8, 1.5, 1.6, 0.1, 0x60686e, 0],
  ['freilichtbuehne-p80-zaun-west', 55, -148, 0.8, 0.1, 1.6, 21.9, 0x60686e, 0],
  ['freilichtbuehne-p80-zaun-ost', 85, -148, 0.8, 0.1, 1.6, 21.9, 0x60686e, 0],
  ['freilichtbuehne-p80-leuchte-1-mast', 56.5, -157.5, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['freilichtbuehne-p80-leuchte-1-kopf', 56.5, -157.5, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['freilichtbuehne-p80-leuchte-2-mast', 56.5, -138.5, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['freilichtbuehne-p80-leuchte-2-kopf', 56.5, -138.5, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
];
const webX = (ps2x) => L.site.x + (ps2x - 70);
const webZ = (ps2y) => L.site.z - (ps2y + 148);
const allDefs = [L.site, L.stage, L.curtain, L.backdrop, ...L.seatRows,
  ...L.spotMasts, L.booth, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 42 Boxen (P80_BOX_COUNT)', EXPECTED.length === 42);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25, Achsen 30',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25
  && C.clearance.minAxisClearM === 30);
check('CFG: Buehne Portalbalken 4,95 m, Koerper bis 1,10 m',
  C.stage.portalTopY === 4.95 && C.stage.bodyTopY === 1.1
  && C.stage.beamY0 === 4.5 && C.stage.plinthTopY === 0.25);
check('CFG: Vorhang 1,10..4,50 m, Behang 3,90..4,50 m, Kulisse Himmel 4,90 m',
  C.curtain.bottomY === 1.1 && C.curtain.topY === 4.5
  && C.curtain.valanceY0 === 3.9 && C.curtain.valanceTopY === 4.5
  && C.backdrop.skyTopY === 4.9 && C.backdrop.hillTopY === 2.0);
check('CFG: 4 Sitzreihen 0,45..1,80 m, Scheinwerfer Kopf 4,30..4,60 m',
  C.seats.count === 4 && C.seats.frontTopY === 0.45 && C.seats.topY === 1.8
  && C.spots.shaftTopY === 4.3 && C.spots.headTopY === 4.6
  && C.spots.portalSpotY0 === 3.3 && C.spots.portalSpotTopY === 3.6);
check('CFG: Kassenhaus Dach 2,90 m, Fenster 1,25..2,15 m, Zaun 1,60 m, Tor 5 m',
  C.booth.roofTopY === 2.9 && C.booth.windowY0 === 1.25
  && C.booth.windowY1 === 2.15 && C.fence.height === 1.6
  && C.fence.gateWidth === 5);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('CFG: Boxen 42 gesamt, 8 glow', C.boxes.total === 42 && C.boxes.glow === 8);
check('Layout: 4 Sitzreihen, 2 Scheinwerfermasten, 2 Hofleuchten',
  L.seatRows.length === 4 && L.spotMasts.length === 2 && L.lamps.length === 2);
check('Layout: 13 Gruppen-Defs (Site/Buehne/Vorhang/Kulisse/Reihen/Masten/Kasse/Leuchten)',
  allDefs.length === 13);
check('Layout: Site ist suedostlich (x>0, z>0) und >30 m ab beiden Achsen',
  L.site.x === 75 && L.site.z === 220 && L.site.x > 0 && L.site.z > 0
  && L.site.x - L.site.footprint.hw > 30 && L.site.z - L.site.footprint.hd > 30);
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
const root = createFreilichtbuehneP80();
check('Gruppenname ist hesepe-freilichtbuehne-p80', root.name === 'hesepe-freilichtbuehne-p80');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 13 Untergruppen', root.children.length === 13 && root.userData.groupCount === 13);
check('userData: 42 Boxen, 8 Leuchtflaechen',
  root.userData.boxCount === 42 && root.userData.glowCount === 8);
check('userData: Buehne/Vorhang/Kulisse/Kasse je 1, Reihen 4, Masten 2',
  root.userData.stageCount === 1 && root.userData.curtainCount === 1
  && root.userData.backdropCount === 1 && root.userData.seatRowCount === 4
  && root.userData.spotMastCount === 2 && root.userData.ticketBoothCount === 1);
check('userData: Zaun/Tor je 1, Leuchten 2',
  root.userData.fenceCount === 1 && root.userData.gateCount === 1
  && root.userData.lampCount === 2);
check('1 Glow-Material (warm) fuer alle Leuchtflaechen',
  root.userData.glowMaterials.length === 1
  && root.userData.lampMaterials[0] === root.userData.glowMaterials[0]
  && root.userData.spotMaterials[0] === root.userData.glowMaterials[0]
  && root.userData.windowMaterials[0] === root.userData.glowMaterials[0]
  && root.userData.signMaterials[0] === root.userData.glowMaterials[0]);
check('0 PointLights und 0 Lichter in der Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0
  && findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Nachkomme ist isDynamicEffect',
  findAll(root, (o) => o !== root && o.userData.isDynamicEffect !== true).length === 0);
const subs = root.children;
for (const g of subs) {
  const defHit = allDefs.find((d) => d.id === g.userData.id);
  check(`Untergruppe ${g.name}: Def, groundY auf groundHeightAt, Lage relativ zur Site`,
    !!defHit && g.userData.isFreilichtbuehneP80 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Buehnen-Oberkante bei ground + 4,95 (Portalbalken)',
  near(subById(L.stage.id).userData.topY, groundHeightAt(L.stage.x, L.stage.z) + 4.95));
check('Vorhang-Oberkante bei ground + 4,50 (Behang)',
  near(subById(L.curtain.id).userData.topY, groundHeightAt(L.curtain.x, L.curtain.z) + 4.5));
check('Kulissen-Oberkante bei ground + 4,90 (Himmel)',
  near(subById(L.backdrop.id).userData.topY, groundHeightAt(L.backdrop.x, L.backdrop.z) + 4.9));
const seatTops = [0.45, 0.9, 1.35, 1.8];
L.seatRows.forEach((def, i) => {
  check(`Sitzreihe ${def.id}: Oberkante bei ground + ${seatTops[i]}`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + seatTops[i]));
});
for (const def of L.spotMasts) {
  check(`Scheinwerfermast ${def.id}: Oberkante bei ground + 4,60`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 4.6));
}
check('Kassenhaus-Oberkante bei ground + 2,90 (Dach)',
  near(subById(L.booth.id).userData.topY, groundHeightAt(L.booth.x, L.booth.z) + 2.9));
for (const def of L.lamps) {
  check(`Leuchte ${def.id}: Oberkante bei ground + 3,42`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 3.42));
}
check('Zaun-Oberkante bei Site-ground + 1,60',
  near(subById(L.site.id).userData.topY, groundHeightAt(L.site.x, L.site.z) + 1.6));

/* ---------- Alle 42 Boxen exakt (Standard-Terrain) ---------- */
root.updateMatrixWorld(true);
const meshByName = new Map();
for (const o of findAll(root, (n) => n.isMesh === true)) meshByName.set(o.name, o);
check('genau 42 benannte Freilichtbuehne-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('freilichtbuehne-p80-')).length === 42);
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
  const isGlow = mesh.userData.isFreilichtbuehneP80Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== hex) glowOk = false;
}
check('alle 42 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 42 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 42 Boxen: Weltmitten exakt (PS2->Web ueber Site-Mitte, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 8 Header-glow-Boxen leuchten (2 Mastkoepfe, 2 Portal-Spots, Fenster, Schild, 2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isFreilichtbuehneP80Glow === true).length === 8);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 42 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));
check(`Site-Fussabdruck >30 m ab beiden Achsen (x0=${siteRect.x0.toFixed(2)}, z0=${siteRect.z0.toFixed(2)})`,
  siteRect.x0 > 30 && siteRect.z0 > 30);

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createFreilichtbuehneP80(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.each === undefined
  && slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const beam = slopeMesh.get('freilichtbuehne-p80-buehne-balken');
check('Schraege: Balken-Oberkante bei heightAt(Buehne) + 4,95',
  !!beam && near(boxWorld(beam).max.y, slope(L.stage.x, L.stage.z) + 4.95, 1e-3));
const curtainW = slopeMesh.get('freilichtbuehne-p80-vorhang-west');
check('Schraege: Vorhang-Mitte bei heightAt(Vorhang) + 2,80',
  !!curtainW && near(boxWorld(curtainW).getCenter(new THREE.Vector3()).y, slope(L.curtain.x, L.curtain.z) + 2.8, 1e-3));
const spotHead1 = slopeMesh.get('freilichtbuehne-p80-scheinwerfer-1-kopf');
check('Schraege: Scheinwerferkopf-Mitte bei heightAt(Mast 1) + 4,45',
  !!spotHead1 && near(boxWorld(spotHead1).getCenter(new THREE.Vector3()).y, slope(L.spotMasts[0].x, L.spotMasts[0].z) + 4.45, 1e-3));
const fenceMesh = slopeMesh.get('freilichtbuehne-p80-zaun-sued-west');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!fenceMesh && near(boxWorld(fenceMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createFreilichtbuehneP80(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.stageGroundY, groundHeightAt(L.stage.x, L.stage.z)));

/* ---------- Leucht-Tick ---------- */
check('freilichtbuehneP80GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  freilichtbuehneP80GlowAt(12) === 0.35 && freilichtbuehneP80GlowAt(21) === 2.2 && freilichtbuehneP80GlowAt(3) === 2.2);
check('freilichtbuehneP80GlowAt: NaN faellt auf Tag zurueck', freilichtbuehneP80GlowAt(NaN) === 0.35);
const tickRoot = createFreilichtbuehneP80();
const t0 = updateFreilichtbuehneP80(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 8 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 8);
check('Tick Tag: das Glow-Material ist exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35));
const t1 = updateFreilichtbuehneP80(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 8
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity));
const tNull = updateFreilichtbuehneP80(null, NaN, NaN, NaN);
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
  if (/_LAYOUT$/.test(k) && k !== 'FREILICHTBUEHNE_P80_LAYOUT') collectNeighbors(v, 0);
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
check('Welt exportiert die Freilichtbuehne-Gruppe unter hesepe-world',
  !!world.freilichtbuehneP80 && world.freilichtbuehneP80.name === 'hesepe-freilichtbuehne-p80'
  && world.freilichtbuehneP80.parent !== null && world.freilichtbuehneP80.parent.name === 'hesepe-world');
check('Statistik P80: Gruppe/Buehne/Vorhang/Kulisse/Reihen/Masten/Kasse/Zaun/Tor/Boxen/Glow',
  world.counts.freilichtbuehneP80 === 1 && world.counts.stagesP80 === 1
  && world.counts.curtainsP80 === 1 && world.counts.backdropsP80 === 1
  && world.counts.seatRowsP80 === 4 && world.counts.spotMastsP80 === 2
  && world.counts.ticketBoothsP80 === 1 && world.counts.fencesP80 === 1
  && world.counts.gatesP80 === 1 && world.counts.yardLampsP80 === 2
  && world.counts.freilichtbuehneBoxesP80 === 42
  && world.counts.glowBoxesP80 === 8);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p80ObstacleDefs = [L.stage, L.curtain, L.backdrop, ...L.seatRows,
  ...L.spotMasts, L.booth, ...L.lamps];
check('jede P80-Untergruppe (ausser Zaun) meldet Hindernis + Bulli-Blocker',
  p80ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P80-Untergruppe',
  findAll(world.freilichtbuehneP80, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.freilichtbuehneP80.userData.glowMaterials[0];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P80-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

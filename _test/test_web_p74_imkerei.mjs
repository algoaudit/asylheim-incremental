/* Web-Grafik-Pfeiler 74: Imkerei mit Schleuderhaus
   (Waende 3,00 m, First 4,30 m), 4 farbigen Bienen-
   stoecken (blau/weiss/gruen/gelb, 1,66 m), Wabenregal
   (2,00 m), Bienen-Tranke (0,74 m), Honigschleuder
   (1,50 m), Zaun mit Tor und 2 Hofleuchten
   (src/hesepe_world.js, Gruppe hesepe-imkerei-p74).
   Geprueft werden: genau 46 Boxen exakt nach
   gta_ps2_gfx_imkerei_p74.h (Masse, Hoehenmitten ab
   Untergruppen-Boden, Farben, glow), alle Teile exakt
   auf heightAt(x, z) (Standard groundHeightAt, dazu
   eigene Schraege), Leucht-Tick Tag/Nacht plus Puls
   ueber elapsed, Zaehler in Gruppe/Statistik,
   0 PointLights, Nordost-Lage (Web x positiv, z
   negativ) und Abstand zu Fahrbahnmitten/Gleisachse/
   Bestands-Punkten aus den exportierten Daten
   (keine festen Nachbarn). */
import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, IMKEREI_P74_CFG, IMKEREI_P74_LAYOUT,
  RESIDENTIAL_STREETS, buildHesepeWorld, createImkereiP74,
  groundHeightAt, imkereiP74GlowAt, updateImkereiP74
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
const L = IMKEREI_P74_LAYOUT;
const C = IMKEREI_P74_CFG;

/* Erwartung exakt aus gta_ps2_gfx_imkerei_p74.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow]. */
const EXPECTED = [
  ['imkerei-p74-haus-boden', 411, 255, 0.075, 10, 0.15, 6, 0x96928a, 0],
  ['imkerei-p74-haus-rueckwand', 411, 257.8, 1.575, 9.2, 2.85, 0.4, 0xd6b678, 0],
  ['imkerei-p74-haus-wand-west', 406.2, 255, 1.575, 0.4, 2.85, 6, 0xccac6e, 0],
  ['imkerei-p74-haus-wand-ost', 415.8, 255, 1.575, 0.4, 2.85, 6, 0xccac6e, 0],
  ['imkerei-p74-haus-dach-1', 411, 255, 3.3, 11.2, 0.6, 6.8, 0x4e545e, 0],
  ['imkerei-p74-haus-dach-first', 411, 255, 3.95, 10.8, 0.7, 3.2, 0x444a54, 0],
  ['imkerei-p74-haus-schild', 411, 251.55, 2.7, 4.8, 0.7, 0.1, 0xffeec8, 1],
  ['imkerei-p74-stock-1-stand', 405.5, 245, 0.25, 1.7, 0.5, 1.3, 0x6e5234, 0],
  ['imkerei-p74-stock-1-koerper-unten', 405.5, 245, 0.76, 1.6, 0.52, 1.2, 0x3e6cb6, 0],
  ['imkerei-p74-stock-1-koerper-oben', 405.5, 245, 1.24, 1.48, 0.44, 1.1, 0x5080c8, 0],
  ['imkerei-p74-stock-1-deckel', 405.5, 245, 1.56, 1.76, 0.2, 1.32, 0xc4ccd2, 0],
  ['imkerei-p74-stock-1-flugbrett', 405.5, 244.05, 0.56, 1.4, 0.12, 0.7, 0xc4a470, 0],
  ['imkerei-p74-stock-2-stand', 414, 245, 0.25, 1.7, 0.5, 1.3, 0x6e5234, 0],
  ['imkerei-p74-stock-2-koerper-unten', 414, 245, 0.76, 1.6, 0.52, 1.2, 0xeeece4, 0],
  ['imkerei-p74-stock-2-koerper-oben', 414, 245, 1.24, 1.48, 0.44, 1.1, 0xf6f4ee, 0],
  ['imkerei-p74-stock-2-deckel', 414, 245, 1.56, 1.76, 0.2, 1.32, 0x969ca2, 0],
  ['imkerei-p74-stock-2-flugbrett', 414, 244.05, 0.56, 1.4, 0.12, 0.7, 0xc4a470, 0],
  ['imkerei-p74-stock-3-stand', 422.5, 245, 0.25, 1.7, 0.5, 1.3, 0x6e5234, 0],
  ['imkerei-p74-stock-3-koerper-unten', 422.5, 245, 0.76, 1.6, 0.52, 1.2, 0x4e9252, 0],
  ['imkerei-p74-stock-3-koerper-oben', 422.5, 245, 1.24, 1.48, 0.44, 1.1, 0x5ea260, 0],
  ['imkerei-p74-stock-3-deckel', 422.5, 245, 1.56, 1.76, 0.2, 1.32, 0xc4ccd2, 0],
  ['imkerei-p74-stock-3-flugbrett', 422.5, 244.05, 0.56, 1.4, 0.12, 0.7, 0xc4a470, 0],
  ['imkerei-p74-stock-4-stand', 431, 245, 0.25, 1.7, 0.5, 1.3, 0x6e5234, 0],
  ['imkerei-p74-stock-4-koerper-unten', 431, 245, 0.76, 1.6, 0.52, 1.2, 0xe6b834, 0],
  ['imkerei-p74-stock-4-koerper-oben', 431, 245, 1.24, 1.48, 0.44, 1.1, 0xf2c848, 0],
  ['imkerei-p74-stock-4-deckel', 431, 245, 1.56, 1.76, 0.2, 1.32, 0xbe962c, 0],
  ['imkerei-p74-stock-4-flugbrett', 431, 244.05, 0.56, 1.4, 0.12, 0.7, 0xc4a470, 0],
  ['imkerei-p74-wabenregal-seitenwand-sued', 434.5, 252.6, 1, 0.8, 2, 0.16, 0x6e5234, 0],
  ['imkerei-p74-wabenregal-seitenwand-nord', 434.5, 257.4, 1, 0.8, 2, 0.16, 0x6e5234, 0],
  ['imkerei-p74-wabenregal-platte-unten', 434.5, 255, 0.5, 0.9, 0.2, 4.64, 0xc4a470, 0],
  ['imkerei-p74-wabenregal-platte-oben', 434.5, 255, 1.3, 0.9, 0.2, 4.64, 0xc4a470, 0],
  ['imkerei-p74-wabenregal-waben-unten', 434.5, 255, 0.9, 0.56, 0.6, 4.6, 0xf0b43c, 0],
  ['imkerei-p74-wabenregal-waben-oben', 434.5, 255, 1.7, 0.56, 0.6, 4.6, 0xf8c454, 0],
  ['imkerei-p74-traenke-koerper', 420, 240.5, 0.435, 6, 0.37, 0.9, 0x78684e, 0],
  ['imkerei-p74-traenke-wasser', 420, 240.5, 0.68, 5.6, 0.12, 0.64, 0x78bee6, 0],
  ['imkerei-p74-traenke-stuetze', 420, 240.5, 0.125, 0.5, 0.25, 1, 0x6e5234, 0],
  ['imkerei-p74-schleuder-trommel', 411, 248.5, 0.6, 1.1, 1.2, 1.1, 0xb0b6bc, 0],
  ['imkerei-p74-schleuder-deckel', 411, 248.5, 1.28, 1.24, 0.16, 1.24, 0x60646a, 0],
  ['imkerei-p74-schleuder-kurbel', 411.45, 248.5, 1.43, 1, 0.14, 0.14, 0x3e4044, 0],
  ['imkerei-p74-zaun-sued-west', 408, 239, 0.8, 12, 1.6, 0.1, 0x60686e, 0],
  ['imkerei-p74-zaun-tor', 416, 239, 0.8, 4, 1.6, 0.1, 0x346096, 0],
  ['imkerei-p74-zaun-sued-ost', 428, 239, 0.8, 20, 1.6, 0.1, 0x60686e, 0],
  ['imkerei-p74-leuchte-1-mast', 404, 241, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['imkerei-p74-leuchte-1-kopf', 404, 241, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['imkerei-p74-leuchte-2-mast', 436, 259, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['imkerei-p74-leuchte-2-kopf', 436, 259, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
];
const webX = (ps2x) => L.site.x + (ps2x - 420);
const webZ = (ps2y) => L.site.z - (ps2y - 250);
const allDefs = [L.site, L.house, ...L.hives, L.shelf, L.trough, L.extractor, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 46 Boxen (P74_BOX_COUNT)', EXPECTED.length === 46);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25);
check('CFG: Haus First 4,30 m, Waende 3,00 m', C.house.ridgeTopY === 4.3 && C.house.wallH === 3.0);
check('CFG: Stoecke bis 1,66 m, Regal bis 2,00 m, Tranke bis 0,74 m, Kurbel bis 1,50 m',
  C.hives.topY === 1.66 && C.shelf.topY === 2.0 && C.trough.topY === 0.74
  && C.extractor.crankTopY === 1.5);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('Layout: 4 Bienenstoecke, 2 Hofleuchten', L.hives.length === 4 && L.lamps.length === 2);
check('Layout: 11 Gruppen-Defs (Site/Haus/Stoecke/Regal/Tranke/Schleuder/Leuchten)',
  allDefs.length === 11);
check('Nordost: Site und alle Defs Web x>0, z<0 (PS2 x+/y+ gespiegelt)',
  L.site.x > 0 && L.site.z < 0 && allDefs.every((d) => d.x > 0 && d.z < 0));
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
const root = createImkereiP74();
check('Gruppenname ist hesepe-imkerei-p74', root.name === 'hesepe-imkerei-p74');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 11 Untergruppen', root.children.length === 11 && root.userData.groupCount === 11);
check('userData: 46 Boxen, 3 Leuchtflaechen',
  root.userData.boxCount === 46 && root.userData.glowCount === 3);
check('userData: Haus 1, Stoecke 4, Regal 1, Tranke 1',
  root.userData.houseCount === 1 && root.userData.hiveCount === 4
  && root.userData.shelfCount === 1 && root.userData.troughCount === 1);
check('userData: Schleuder/Zaun/Tor je 1, Leuchten 2',
  root.userData.extractorCount === 1 && root.userData.fenceCount === 1
  && root.userData.gateCount === 1 && root.userData.lampCount === 2);
check('0 PointLights und 0 Lichter in der Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0
  && findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Nachkomme ist isDynamicEffect',
  findAll(root, (o) => o !== root && o.userData.isDynamicEffect !== true).length === 0);
const subs = root.children;
for (const g of subs) {
  const defHit = allDefs.find((d) => d.id === g.userData.id);
  check(`Untergruppe ${g.name}: Def, groundY auf groundHeightAt, Lage relativ zur Site`,
    !!defHit && g.userData.isImkereiP74 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Haus-Oberkante bei ground + 4,30 (First)',
  near(subById(L.house.id).userData.topY, groundHeightAt(L.house.x, L.house.z) + 4.3));
check('Regal-Oberkante bei ground + 2,00, Schleuder bei ground + 1,50',
  near(subById(L.shelf.id).userData.topY, groundHeightAt(L.shelf.x, L.shelf.z) + 2.0)
  && near(subById(L.extractor.id).userData.topY, groundHeightAt(L.extractor.x, L.extractor.z) + 1.5));
check('Tranke-Oberkante bei ground + 0,74',
  near(subById(L.trough.id).userData.topY, groundHeightAt(L.trough.x, L.trough.z) + 0.74));
for (const def of L.hives) {
  check(`Stock ${def.id}: Oberkante bei ground + 1,66`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 1.66));
}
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
check('genau 46 benannte Imkerei-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('imkerei-p74-')).length === 46);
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
  const isGlow = mesh.userData.isImkereiP74Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== 0xffeec8) glowOk = false;
}
check('alle 46 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 46 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 46 Boxen: Weltmitten exakt (PS2->Web ueber Site-Mitte, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 3 Header-glow-Boxen leuchten (Haus-Schild + 2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isImkereiP74Glow === true).length === 3);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 46 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createImkereiP74(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.each === undefined
  && slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const ridge = slopeMesh.get('imkerei-p74-haus-dach-first');
check('Schraege: First-Oberkante bei heightAt(Haus) + 4,30',
  !!ridge && near(boxWorld(ridge).max.y, slope(L.house.x, L.house.z) + 4.3, 1e-3));
const combTop = slopeMesh.get('imkerei-p74-wabenregal-waben-oben');
check('Schraege: Waben-Oberkante bei heightAt(Regal) + 2,00',
  !!combTop && near(boxWorld(combTop).max.y, slope(L.shelf.x, L.shelf.z) + 2.0, 1e-3));
const waterMesh = slopeMesh.get('imkerei-p74-traenke-wasser');
check('Schraege: Wasser-Mitte bei heightAt(Tranke) + 0,68',
  !!waterMesh && near(boxWorld(waterMesh).getCenter(new THREE.Vector3()).y, slope(L.trough.x, L.trough.z) + 0.68, 1e-3));
const gateMesh = slopeMesh.get('imkerei-p74-zaun-tor');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!gateMesh && near(boxWorld(gateMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createImkereiP74(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.houseGroundY, groundHeightAt(L.house.x, L.house.z)));

/* ---------- Leucht-Tick ---------- */
check('imkereiP74GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  imkereiP74GlowAt(12) === 0.35 && imkereiP74GlowAt(21) === 2.2 && imkereiP74GlowAt(3) === 2.2);
check('imkereiP74GlowAt: NaN faellt auf Tag zurueck', imkereiP74GlowAt(NaN) === 0.35);
const tickRoot = createImkereiP74();
const t0 = updateImkereiP74(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 3 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 3);
check('Tick Tag: Material-Intensitaet exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35));
const t1 = updateImkereiP74(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 3
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity));
const tNull = updateImkereiP74(null, NaN, NaN, NaN);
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
  if (/_LAYOUT$/.test(k) && k !== 'IMKEREI_P74_LAYOUT') collectNeighbors(v, 0);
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
check('Welt exportiert die Imkerei-Gruppe unter hesepe-world',
  !!world.imkereiP74 && world.imkereiP74.name === 'hesepe-imkerei-p74'
  && world.imkereiP74.parent !== null && world.imkereiP74.parent.name === 'hesepe-world');
check('Statistik P74: Gruppe/Haus/Stoecke/Regal/Tranke/Schleuder/Zaun/Tor/Boxen',
  world.counts.imkereiP74 === 1 && world.counts.beeHousesP74 === 1
  && world.counts.hivesP74 === 4 && world.counts.combShelvesP74 === 1
  && world.counts.troughsP74 === 1 && world.counts.extractorsP74 === 1
  && world.counts.fencesP74 === 1 && world.counts.gatesP74 === 1
  && world.counts.yardLampsP74 === 2 && world.counts.imkereiBoxesP74 === 46);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p74ObstacleDefs = [L.house, ...L.hives, L.shelf, L.trough, L.extractor, ...L.lamps];
check('jede P74-Untergruppe (ausser Zaun) meldet Hindernis + Bulli-Blocker',
  p74ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P74-Untergruppe',
  findAll(world.imkereiP74, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.imkereiP74.userData.glowMaterials[0];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P74-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

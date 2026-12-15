/* Web-Grafik-Pfeiler 72: Saegewerk mit offener Saegehalle
   (Waende 4,00 m, First 6,00 m), 3 gestuften Stammstapeln,
   Bandsaege-Anbau mit Schornstein bis 7,50 m, 2 Bretter-
   stapeln, Saegemehlhaufen, Stapler mit Mast, Buerohuette
   mit Leuchtschild, Zaun mit Tor und 2 Hofleuchten
   (src/hesepe_world.js, Gruppe hesepe-saegewerk-p72).
   Geprueft werden: genau 46 Boxen exakt nach
   gta_ps2_gfx_saegewerk_p72.h (Masse, Hoehenmitten ab
   Untergruppen-Boden, Farben, glow), alle Teile exakt auf
   heightAt(x, z) (Standard groundHeightAt, dazu eigene
   Schraege), Leucht-Tick Tag/Nacht plus Puls ueber
   elapsed, Zaehler in Gruppe/Statistik, 0 PointLights und
   Abstand zu Fahrbahnmitten/Gleisachse/Bestands-Punkten
   aus den exportierten Daten (keine festen Nachbarn). */
import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, SAEGEWERK_P72_CFG,
  SAEGEWERK_P72_LAYOUT, buildHesepeWorld, createSaegewerkP72,
  groundHeightAt, saegewerkP72GlowAt, updateSaegewerkP72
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
const L = SAEGEWERK_P72_LAYOUT;
const C = SAEGEWERK_P72_CFG;

/* Erwartung exakt aus gta_ps2_gfx_saegewerk_p72.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow]. */
const EXPECTED = [
  ['saegewerk-p72-halle-boden', 27, -102.2, 0.075, 15.2, 0.15, 7.6, 0x96928a, 0],
  ['saegewerk-p72-halle-rueckwand', 27, -98.2, 2, 15.2, 4, 0.4, 0x785c3e, 0],
  ['saegewerk-p72-halle-wand-west', 19.2, -102, 2, 0.4, 4, 8, 0x70563a, 0],
  ['saegewerk-p72-halle-wand-ost', 34.8, -102, 2, 0.4, 4, 8, 0x70563a, 0],
  ['saegewerk-p72-halle-dach-1', 27, -102, 4.3, 16.8, 0.6, 8.8, 0x545860, 0],
  ['saegewerk-p72-halle-dach-2', 27, -102, 4.95, 16.4, 0.7, 5.6, 0x4c5058, 0],
  ['saegewerk-p72-halle-dach-first', 27, -102, 5.65, 16, 0.7, 2.4, 0x444850, 0],
  ['saegewerk-p72-halle-traversenbalken', 27, -106, 3.55, 15.2, 0.6, 0.5, 0x604c32, 0],
  ['saegewerk-p72-halle-saegetisch', 27, -102, 0.6, 6, 0.9, 1.6, 0x464a50, 0],
  ['saegewerk-p72-stammstapel-1-reihe-unten', 22, -110, 0.35, 6, 0.7, 2.2, 0x684c30, 0],
  ['saegewerk-p72-stammstapel-1-reihe-mitte', 22, -110, 0.975, 6, 0.55, 1.7, 0x765838, 0],
  ['saegewerk-p72-stammstapel-1-reihe-oben', 22, -110, 1.5, 6, 0.5, 1.2, 0x846440, 0],
  ['saegewerk-p72-stammstapel-1-stirnplatte', 25.04, -110, 0.875, 0.08, 1.75, 2.2, 0xdec496, 0],
  ['saegewerk-p72-stammstapel-2-reihe-unten', 28.5, -110, 0.35, 6, 0.7, 2.2, 0x684c30, 0],
  ['saegewerk-p72-stammstapel-2-reihe-mitte', 28.5, -110, 0.975, 6, 0.55, 1.7, 0x765838, 0],
  ['saegewerk-p72-stammstapel-2-reihe-oben', 28.5, -110, 1.5, 6, 0.5, 1.2, 0x846440, 0],
  ['saegewerk-p72-stammstapel-2-stirnplatte', 31.54, -110, 0.875, 0.08, 1.75, 2.2, 0xdec496, 0],
  ['saegewerk-p72-stammstapel-3-reihe-unten', 35, -110, 0.35, 6, 0.7, 2.2, 0x684c30, 0],
  ['saegewerk-p72-stammstapel-3-reihe-mitte', 35, -110, 0.975, 6, 0.55, 1.7, 0x765838, 0],
  ['saegewerk-p72-stammstapel-3-reihe-oben', 35, -110, 1.5, 6, 0.5, 1.2, 0x846440, 0],
  ['saegewerk-p72-stammstapel-3-stirnplatte', 38.04, -110, 0.875, 0.08, 1.75, 2.2, 0xdec496, 0],
  ['saegewerk-p72-anbau-koerper', 40, -101.5, 1.5, 6, 3, 5, 0x806242, 0],
  ['saegewerk-p72-anbau-dach', 40, -101.5, 3.15, 6.4, 0.3, 5.4, 0x545860, 0],
  ['saegewerk-p72-anbau-schornstein', 42, -100, 5.4, 0.8, 4.2, 0.8, 0x9e5442, 0],
  ['saegewerk-p72-bretterstapel-1-lage-unten', 48, -109, 0.175, 6, 0.35, 4, 0xc4a470, 0],
  ['saegewerk-p72-bretterstapel-1-lage-oben', 48, -109, 0.525, 5.6, 0.35, 3.6, 0xd4b680, 0],
  ['saegewerk-p72-bretterstapel-2-lage-unten', 48, -115, 0.175, 6, 0.35, 4, 0xba9868, 0],
  ['saegewerk-p72-bretterstapel-2-lage-oben', 48, -115, 0.525, 5.6, 0.35, 3.6, 0xccac76, 0],
  ['saegewerk-p72-saegemehl-stufe-unten', 48, -119.5, 0.3, 4, 0.6, 4, 0xe4ce9c, 0],
  ['saegewerk-p72-saegemehl-stufe-oben', 48, -119.5, 0.9, 2.2, 0.6, 2.2, 0xeedcb0, 0],
  ['saegewerk-p72-stapler-koerper', 40.5, -114, 0.75, 4, 1.5, 2.2, 0xde9e26, 0],
  ['saegewerk-p72-stapler-kabine', 39.6, -114, 2, 2, 1, 1.8, 0x2c3e4e, 0],
  ['saegewerk-p72-stapler-mast', 42.7, -114, 1.6, 0.4, 3.2, 2, 0x60646a, 0],
  ['saegewerk-p72-stapler-gabel-1', 43.9, -113.4, 0.12, 2, 0.24, 0.36, 0x3e4044, 0],
  ['saegewerk-p72-stapler-gabel-2', 43.9, -114.6, 0.12, 2, 0.24, 0.36, 0x3e4044, 0],
  ['saegewerk-p72-buero-koerper', 18.5, -119.5, 1.3, 5, 2.6, 4, 0xe8e4d6, 0],
  ['saegewerk-p72-buero-dach', 18.5, -119.5, 2.75, 5.4, 0.3, 4.4, 0x484c54, 0],
  ['saegewerk-p72-buero-schild', 18.5, -121.56, 2, 3.6, 0.7, 0.12, 0xffeec8, 1],
  ['saegewerk-p72-zaun-sued-west', 21.5, -122, 0.85, 11, 1.7, 0.1, 0x60686e, 0],
  ['saegewerk-p72-zaun-tor', 29, -122, 0.85, 4, 1.7, 0.1, 0x346096, 0],
  ['saegewerk-p72-zaun-sued-ost', 42.5, -122, 0.85, 23, 1.7, 0.1, 0x60686e, 0],
  ['saegewerk-p72-zaun-ost', 54, -115.975, 0.85, 0.1, 1.7, 11.95, 0x60686e, 0],
  ['saegewerk-p72-leuchte-1-mast', 25, -120.5, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['saegewerk-p72-leuchte-1-kopf', 25, -120.5, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['saegewerk-p72-leuchte-2-mast', 53, -99, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['saegewerk-p72-leuchte-2-kopf', 53, -99, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1]
];
const webX = (ps2x) => L.site.x + (ps2x - 35);
const webZ = (ps2y) => L.site.z - (ps2y + 110);
const allDefs = [L.site, L.hall, ...L.logStacks, L.annex, ...L.plankStacks, L.sawdust, L.loader, L.office, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 46 Boxen (P72_BOX_COUNT)', EXPECTED.length === 46);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25);
check('CFG: Halle First 6,00 m, Waende 4,00 m', C.hall.ridgeTopY === 6.0 && C.hall.wallH === 4.0);
check('CFG: Schornstein bis 7,50 m', C.annex.chimneyTopY === 7.5);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('Layout: 3 Stammstapel, 2 Bretterstapel, 2 Hofleuchten',
  L.logStacks.length === 3 && L.plankStacks.length === 2 && L.lamps.length === 2);
check('Layout: 13 Gruppen-Defs (Site/Halle/Stapel/Anbau/Haufen/Stapler/Buero/Leuchten)',
  allDefs.length === 13);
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
const root = createSaegewerkP72();
check('Gruppenname ist hesepe-saegewerk-p72', root.name === 'hesepe-saegewerk-p72');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 13 Untergruppen', root.children.length === 13 && root.userData.groupCount === 13);
check('userData: 46 Boxen, 3 Leuchtflaechen',
  root.userData.boxCount === 46 && root.userData.glowCount === 3);
check('userData: Halle 1, Stammstapel 3, Anbau 1, Bretterstapel 2',
  root.userData.hallCount === 1 && root.userData.logStackCount === 3
  && root.userData.annexCount === 1 && root.userData.plankStackCount === 2);
check('userData: Haufen/Stapler/Buero/Zaun/Tor je 1, Leuchten 2',
  root.userData.sawdustHeapCount === 1 && root.userData.loaderCount === 1
  && root.userData.officeHutCount === 1 && root.userData.fenceCount === 1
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
    !!defHit && g.userData.isSaegewerkP72 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Hallen-Oberkante bei ground + 6,00 (First)',
  near(subById(L.hall.id).userData.topY, groundHeightAt(L.hall.x, L.hall.z) + 6.0));
check('Anbau-Oberkante bei ground + 7,50 (Schornstein)',
  near(subById(L.annex.id).userData.topY, groundHeightAt(L.annex.x, L.annex.z) + 7.5));
check('Buero-Oberkante bei ground + 2,90, Stapler bei ground + 3,20',
  near(subById(L.office.id).userData.topY, groundHeightAt(L.office.x, L.office.z) + 2.9)
  && near(subById(L.loader.id).userData.topY, groundHeightAt(L.loader.x, L.loader.z) + 3.2));
for (const def of L.lamps) {
  check(`Leuchte ${def.id}: Oberkante bei ground + 3,42`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 3.42));
}
check('Zaun-Oberkante bei Site-ground + 1,70',
  near(subById(L.site.id).userData.topY, groundHeightAt(L.site.x, L.site.z) + 1.7));

/* ---------- Alle 46 Boxen exakt (Standard-Terrain) ---------- */
root.updateMatrixWorld(true);
const meshByName = new Map();
for (const o of findAll(root, (n) => n.isMesh === true)) meshByName.set(o.name, o);
check('genau 46 benannte Saegewerk-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('saegewerk-p72-')).length === 46);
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
  const isGlow = mesh.userData.isSaegewerkP72Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== 0xffeec8) glowOk = false;
}
check('alle 46 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 46 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 46 Boxen: Weltmitten exakt (PS2->Web ueber Site-Mitte, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 3 Header-glow-Boxen leuchten (Buero-Schild + 2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isSaegewerkP72Glow === true).length === 3);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 46 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createSaegewerkP72(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.each === undefined
  && slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const ridge = slopeMesh.get('saegewerk-p72-halle-dach-first');
check('Schraege: First-Oberkante bei heightAt(Halle) + 6,00',
  !!ridge && near(boxWorld(ridge).max.y, slope(L.hall.x, L.hall.z) + 6.0, 1e-3));
const chimney = slopeMesh.get('saegewerk-p72-anbau-schornstein');
check('Schraege: Schornstein-Oberkante bei heightAt(Anbau) + 7,50',
  !!chimney && near(boxWorld(chimney).max.y, slope(L.annex.x, L.annex.z) + 7.5, 1e-3));
const lampHead1 = slopeMesh.get('saegewerk-p72-leuchte-1-kopf');
check('Schraege: Leuchtenkopf-Mitte bei heightAt(Leuchte 1) + 3,31',
  !!lampHead1 && near(boxWorld(lampHead1).getCenter(new THREE.Vector3()).y, slope(L.lamps[0].x, L.lamps[0].z) + 3.31, 1e-3));
const gateMesh = slopeMesh.get('saegewerk-p72-zaun-tor');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!gateMesh && near(boxWorld(gateMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createSaegewerkP72(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.hallGroundY, groundHeightAt(L.hall.x, L.hall.z)));

/* ---------- Leucht-Tick ---------- */
check('saegewerkP72GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  saegewerkP72GlowAt(12) === 0.35 && saegewerkP72GlowAt(21) === 2.2 && saegewerkP72GlowAt(3) === 2.2);
check('saegewerkP72GlowAt: NaN faellt auf Tag zurueck', saegewerkP72GlowAt(NaN) === 0.35);
const tickRoot = createSaegewerkP72();
const t0 = updateSaegewerkP72(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 3 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 3);
check('Tick Tag: Material-Intensitaet exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35));
const t1 = updateSaegewerkP72(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 3
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity));
const tNull = updateSaegewerkP72(null, NaN, NaN, NaN);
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
  if (/_LAYOUT$/.test(k) && k !== 'SAEGEWERK_P72_LAYOUT') collectNeighbors(v, 0);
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
check('Welt exportiert die Saegewerk-Gruppe unter hesepe-world',
  !!world.saegewerkP72 && world.saegewerkP72.name === 'hesepe-saegewerk-p72'
  && world.saegewerkP72.parent !== null && world.saegewerkP72.parent.name === 'hesepe-world');
check('Statistik P72: Gruppe/Halle/Stapel/Anbau/Haufen/Stapler/Buero/Zaun/Tor/Boxen',
  world.counts.saegewerkP72 === 1 && world.counts.sawHallsP72 === 1
  && world.counts.logStacksP72 === 3 && world.counts.annexesP72 === 1
  && world.counts.plankStacksP72 === 2 && world.counts.sawdustHeapsP72 === 1
  && world.counts.loadersP72 === 1 && world.counts.officeHutsP72 === 1
  && world.counts.fencesP72 === 1 && world.counts.gatesP72 === 1
  && world.counts.yardLampsP72 === 2 && world.counts.saegewerkBoxesP72 === 46);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p72ObstacleDefs = [L.hall, ...L.logStacks, L.annex, ...L.plankStacks, L.sawdust, L.loader, L.office, ...L.lamps];
check('jede P72-Untergruppe (ausser Zaun) meldet Hindernis + Bulli-Blocker',
  p72ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P72-Untergruppe',
  findAll(world.saegewerkP72, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.saegewerkP72.userData.glowMaterials[0];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P72-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

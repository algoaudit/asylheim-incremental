/* Web-Grafik-Pfeiler 77: Fahrradwerkstatt mit
   Werkhuette (Fenster/Schild glow, Ersatzrad),
   Montagestaender mit eingespanntem Fahrrad,
   angelehntem Zweitrad, Werkbank,
   Ersatzteilregal mit 3 Boeden und Teilekisten,
   Luftpumpe, Reifenstapel mit Werkzeugkiste,
   Zaun mit Tor und 2 Hofleuchten
   (src/hesepe_world.js, Gruppe
   hesepe-fahrradwerkstatt-p77).
   Geprueft werden: genau 44 Boxen exakt nach
   gta_ps2_gfx_fahrradwerkstatt_p77.h (Masse, Hoehenmitten
   ab Untergruppen-Boden, Farben, glow), alle Teile
   exakt auf heightAt(x, z) (Standard groundHeightAt,
   dazu eigene Schraege), Leucht-Tick Tag/Nacht plus Puls
   ueber elapsed, Zaehler in Gruppe/Statistik,
   0 PointLights und Abstand zu Fahrbahnmitten/
   Gleisachse/Bestands-Punkten aus den exportierten
   Daten (keine festen Nachbarn). */
import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, FAHRRADWERKSTATT_P77_CFG,
  FAHRRADWERKSTATT_P77_LAYOUT, buildHesepeWorld, createFahrradwerkstattP77,
  groundHeightAt, fahrradwerkstattP77GlowAt, updateFahrradwerkstattP77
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
const L = FAHRRADWERKSTATT_P77_LAYOUT;
const C = FAHRRADWERKSTATT_P77_CFG;

/* Erwartung exakt aus gta_ps2_gfx_fahrradwerkstatt_p77.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow]. */
const EXPECTED = [
  ['fahrradwerkstatt-p77-huette-koerper', -163, 317, 1.3, 5, 2.6, 4, 0xe8dcc6, 0],
  ['fahrradwerkstatt-p77-huette-dach', -163, 317, 2.75, 5.6, 0.3, 4.6, 0x484c54, 0],
  ['fahrradwerkstatt-p77-huette-tuer', -163, 314.94, 1.05, 1.1, 1.9, 0.12, 0x60482e, 0],
  ['fahrradwerkstatt-p77-huette-fenster', -164.5, 314.94, 1.7, 1.4, 0.9, 0.12, 0xffeec8, 1],
  ['fahrradwerkstatt-p77-huette-schild', -163, 314.95, 2.35, 2.8, 0.34, 0.1, 0xffeec8, 1],
  ['fahrradwerkstatt-p77-huette-ersatzrad', -160.46, 317, 0.35, 0.07, 0.7, 0.68, 0x26262a, 0],
  ['fahrradwerkstatt-p77-montagestaender-basis', -153, 318, 0.06, 1.8, 0.12, 1, 0x464a50, 0],
  ['fahrradwerkstatt-p77-montagestaender-pfosten', -153, 318, 0.35, 0.14, 0.46, 0.14, 0x60646a, 0],
  ['fahrradwerkstatt-p77-montagestaender-klemme', -153, 318.12, 0.66, 0.44, 0.08, 0.12, 0x3e4044, 0],
  ['fahrradwerkstatt-p77-montagerad-hinterrad', -153.55, 318, 0.89, 0.68, 0.7, 0.07, 0x26262a, 0],
  ['fahrradwerkstatt-p77-montagerad-vorderrad', -152.45, 318, 0.89, 0.68, 0.7, 0.07, 0x26262a, 0],
  ['fahrradwerkstatt-p77-montagerad-oberrohr', -153, 318, 1.18, 0.42, 0.12, 0.1, 0xb2342c, 0],
  ['fahrradwerkstatt-p77-montagerad-unterrohr', -152.95, 318, 0.95, 0.12, 0.34, 0.1, 0xb2342c, 0],
  ['fahrradwerkstatt-p77-montagerad-sattel', -153.15, 318, 1.3, 0.32, 0.12, 0.18, 0x463224, 0],
  ['fahrradwerkstatt-p77-montagerad-lenker', -152.79, 318, 1.3, 0.12, 0.12, 0.56, 0x969aa0, 0],
  ['fahrradwerkstatt-p77-montagerad-kurbel', -153, 318, 0.68, 0.24, 0.2, 0.08, 0x3e4044, 0],
  ['fahrradwerkstatt-p77-rad-hinterrad', -145.55, 318, 0.35, 0.68, 0.7, 0.07, 0x26262a, 0],
  ['fahrradwerkstatt-p77-rad-vorderrad', -144.45, 318, 0.35, 0.68, 0.7, 0.07, 0x26262a, 0],
  ['fahrradwerkstatt-p77-rad-rahmenrohr', -145, 318, 0.64, 0.42, 0.12, 0.1, 0x2c5496, 0],
  ['fahrradwerkstatt-p77-rad-sattel', -145.15, 318, 0.76, 0.32, 0.12, 0.18, 0x463224, 0],
  ['fahrradwerkstatt-p77-rad-lenker', -144.79, 318, 0.76, 0.12, 0.12, 0.56, 0x969aa0, 0],
  ['fahrradwerkstatt-p77-werkbank-bein-west', -162.4, 308, 0.4, 0.16, 0.8, 1.4, 0x6e5236, 0],
  ['fahrradwerkstatt-p77-werkbank-bein-ost', -159.6, 308, 0.4, 0.16, 0.8, 1.4, 0x6e5236, 0],
  ['fahrradwerkstatt-p77-werkbank-platte', -161, 308, 0.875, 3.2, 0.15, 1.7, 0x96744e, 0],
  ['fahrradwerkstatt-p77-regal-seitenwand-west', -141, 317, 1, 0.16, 2, 0.9, 0x785c3e, 0],
  ['fahrradwerkstatt-p77-regal-seitenwand-ost', -137, 317, 1, 0.16, 2, 0.9, 0x785c3e, 0],
  ['fahrradwerkstatt-p77-regal-boden-unten', -139, 317, 0.45, 3.84, 0.15, 0.9, 0xc4a470, 0],
  ['fahrradwerkstatt-p77-regal-boden-mitte', -139, 317, 1.05, 3.84, 0.15, 0.9, 0xcaaa76, 0],
  ['fahrradwerkstatt-p77-regal-boden-oben', -139, 317, 1.65, 3.84, 0.15, 0.9, 0xd0b27e, 0],
  ['fahrradwerkstatt-p77-regal-ersatzteile', -139, 317, 1.85, 3.6, 0.25, 0.76, 0x8c9096, 0],
  ['fahrradwerkstatt-p77-luftpumpe-fuss', -156, 311, 0.05, 0.7, 0.1, 0.5, 0x3e4044, 0],
  ['fahrradwerkstatt-p77-luftpumpe-zylinder', -156, 311, 0.42, 0.14, 0.64, 0.14, 0xbe3c30, 0],
  ['fahrradwerkstatt-p77-luftpumpe-griff', -156, 311, 0.78, 0.56, 0.08, 0.1, 0x604a32, 0],
  ['fahrradwerkstatt-p77-reifenstapel-unten', -140.2, 307, 0.12, 0.7, 0.24, 0.7, 0x28282c, 0],
  ['fahrradwerkstatt-p77-reifenstapel-oben', -140.2, 307, 0.36, 0.7, 0.24, 0.7, 0x303034, 0],
  ['fahrradwerkstatt-p77-werkzeugkiste', -137.8, 307, 0.25, 1.1, 0.5, 0.6, 0xaa322c, 0],
  ['fahrradwerkstatt-p77-zaun-sued-west', -162, 296.05, 0.8, 16, 1.6, 0.1, 0x60686e, 0],
  ['fahrradwerkstatt-p77-zaun-tor', -152, 296.05, 0.8, 4, 1.6, 0.1, 0x346096, 0],
  ['fahrradwerkstatt-p77-zaun-sued-ost', -140, 296.05, 0.8, 20, 1.6, 0.1, 0x60686e, 0],
  ['fahrradwerkstatt-p77-zaun-ost', -130.05, 310.05, 0.8, 0.1, 1.6, 27.9, 0x60686e, 0],
  ['fahrradwerkstatt-p77-leuchte-1-mast', -168.5, 298, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['fahrradwerkstatt-p77-leuchte-1-kopf', -168.5, 298, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['fahrradwerkstatt-p77-leuchte-2-mast', -131, 322, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['fahrradwerkstatt-p77-leuchte-2-kopf', -131, 322, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],

] ;
const webX = (ps2x) => ps2x;
const webZ = (ps2y) => -ps2y;
const allDefs = [L.site, L.hut, L.stand, L.bike, L.bench, L.shelf, L.pump, L.yard, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 44 Boxen (P77_BOX_COUNT)', EXPECTED.length === 44);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25);
check('CFG: Werkhuette Dach 2,90 m, Fenster/Schild 1,25..2,52',
  C.hut.roofTopY === 2.9 && C.hut.bodyTopY === 2.6 && C.hut.windowY0 === 1.25 && C.hut.signY1 === 2.52);
check('CFG: Montagestaender Rad 0,54..1,36, Zweitrad bis 0,82',
  C.stand.wheelTopY === 1.24 && C.stand.handleTopY === 1.36 && C.bike.seatTopY === 0.82);
check('CFG: Werkbank 0,95 m, Regal 2,00 m, Pumpe 0,82 m',
  C.bench.topY === 0.95 && C.shelf.topY === 2.0 && C.pump.topY === 0.82);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('CFG: Boxen 44 gesamt, 4 glow', C.boxes.total === 44 && C.boxes.glow === 4);
check('Layout: 2 Hofleuchten',
  L.lamps.length === 2);
check('Layout: 10 Gruppen-Defs (Site/Huette/Staender/Rad/Bank/Regal/Pumpe/Stapel/Leuchten)',
  allDefs.length === 10);
check('Layout: Site ist nordwestlich (x<0, z<0), reine Spiegelung',
  L.site.x === -150 && L.site.z === -310 && L.site.x < 0 && L.site.z < 0);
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
const root = createFahrradwerkstattP77();
check('Gruppenname ist hesepe-fahrradwerkstatt-p77', root.name === 'hesepe-fahrradwerkstatt-p77');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 10 Untergruppen', root.children.length === 10 && root.userData.groupCount === 10);
check('userData: 44 Boxen, 4 Leuchtflaechen',
  root.userData.boxCount === 44 && root.userData.glowCount === 4);
check('userData: Huette/Staender/Rad/Bank/Regal/Pumpe/Stapel je 1',
  root.userData.workHutCount === 1 && root.userData.mountingStandCount === 1
  && root.userData.bicycleCount === 1 && root.userData.workbenchCount === 1
  && root.userData.partsShelfCount === 1 && root.userData.pumpCount === 1
  && root.userData.tireStackCount === 1);
check('userData: Zaun/Tor je 1, Leuchten 2',
  root.userData.fenceCount === 1 && root.userData.gateCount === 1
  && root.userData.lampCount === 2);
check('1 Glow-Material (warm)',
  root.userData.glowMaterials.length === 1
  && root.userData.lampMaterials[0] === root.userData.glowMaterials[0]
  && root.userData.signMaterials[0] === root.userData.glowMaterials[0]
  && root.userData.windowMaterials[0] === root.userData.glowMaterials[0]);
check('0 PointLights und 0 Lichter in der Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0
  && findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Nachkomme ist isDynamicEffect',
  findAll(root, (o) => o !== root && o.userData.isDynamicEffect !== true).length === 0);
const subs = root.children;
for (const g of subs) {
  const defHit = allDefs.find((d) => d.id === g.userData.id);
  check(`Untergruppe ${g.name}: Def, groundY auf groundHeightAt, Lage relativ zur Site`,
    !!defHit && g.userData.isFahrradwerkstattP77 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Huette-Oberkante bei ground + 2,90 (Dach)',
  near(subById(L.hut.id).userData.topY, groundHeightAt(L.hut.x, L.hut.z) + 2.9));
check('Staender-Oberkante bei ground + 1,36 (Lenker)',
  near(subById(L.stand.id).userData.topY, groundHeightAt(L.stand.x, L.stand.z) + 1.36));
check('Zweitrad-Oberkante bei ground + 0,82, Werkbank bei ground + 0,95',
  near(subById(L.bike.id).userData.topY, groundHeightAt(L.bike.x, L.bike.z) + 0.82)
  && near(subById(L.bench.id).userData.topY, groundHeightAt(L.bench.x, L.bench.z) + 0.95));
check('Regal-Oberkante bei ground + 2,00, Pumpe bei ground + 0,82',
  near(subById(L.shelf.id).userData.topY, groundHeightAt(L.shelf.x, L.shelf.z) + 2.0)
  && near(subById(L.pump.id).userData.topY, groundHeightAt(L.pump.x, L.pump.z) + 0.82));
check('Reifenstapel-Oberkante bei ground + 0,48 (Kiste 0,50 im selben Def)',
  near(subById(L.yard.id).userData.topY, groundHeightAt(L.yard.x, L.yard.z) + 0.5));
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
check('genau 44 benannte Werkstatt-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('fahrradwerkstatt-p77-')).length === 44);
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
  const isGlow = mesh.userData.isFahrradwerkstattP77Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== hex) glowOk = false;
}
check('alle 44 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 44 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 44 Boxen: Weltmitten exakt (PS2->Web reine Spiegelung, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 4 Header-glow-Boxen leuchten (Fenster/Schild/2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isFahrradwerkstattP77Glow === true).length === 4);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 44 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createFahrradwerkstattP77(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.each === undefined
  && slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const handle = slopeMesh.get('fahrradwerkstatt-p77-montagerad-lenker');
check('Schraege: Lenker-Oberkante bei heightAt(Staender) + 1,36',
  !!handle && near(boxWorld(handle).max.y, slope(L.stand.x, L.stand.z) + 1.36, 1e-3));
const win = slopeMesh.get('fahrradwerkstatt-p77-huette-fenster');
check('Schraege: Fenster-Mitte bei heightAt(Huette) + 1,70',
  !!win && near(boxWorld(win).getCenter(new THREE.Vector3()).y, slope(L.hut.x, L.hut.z) + 1.7, 1e-3));
const lampHead1 = slopeMesh.get('fahrradwerkstatt-p77-leuchte-1-kopf');
check('Schraege: Leuchtenkopf-Mitte bei heightAt(Leuchte 1) + 3,31',
  !!lampHead1 && near(boxWorld(lampHead1).getCenter(new THREE.Vector3()).y, slope(L.lamps[0].x, L.lamps[0].z) + 3.31, 1e-3));
const gateMesh = slopeMesh.get('fahrradwerkstatt-p77-zaun-tor');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!gateMesh && near(boxWorld(gateMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createFahrradwerkstattP77(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.hutGroundY, groundHeightAt(L.hut.x, L.hut.z)));

/* ---------- Leucht-Tick ---------- */
check('fahrradwerkstattP77GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  fahrradwerkstattP77GlowAt(12) === 0.35 && fahrradwerkstattP77GlowAt(21) === 2.2 && fahrradwerkstattP77GlowAt(3) === 2.2);
check('fahrradwerkstattP77GlowAt: NaN faellt auf Tag zurueck', fahrradwerkstattP77GlowAt(NaN) === 0.35);
const tickRoot = createFahrradwerkstattP77();
const t0 = updateFahrradwerkstattP77(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 4 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 4);
check('Tick Tag: Glow-Material exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35));
const t1 = updateFahrradwerkstattP77(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 4
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity));
const tNull = updateFahrradwerkstattP77(null, NaN, NaN, NaN);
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
  if (/_LAYOUT$/.test(k) && k !== 'FAHRRADWERKSTATT_P77_LAYOUT') collectNeighbors(v, 0);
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
check('Welt exportiert die Fahrradwerkstatt-Gruppe unter hesepe-world',
  !!world.fahrradwerkstattP77 && world.fahrradwerkstattP77.name === 'hesepe-fahrradwerkstatt-p77'
  && world.fahrradwerkstattP77.parent !== null && world.fahrradwerkstattP77.parent.name === 'hesepe-world');
check('Statistik P77: Gruppe/Huette/Staender/Rad/Bank/Regal/Pumpe/Stapel/Zaun/Tor/Boxen/Glow',
  world.counts.fahrradwerkstattP77 === 1 && world.counts.workHutsP77 === 1
  && world.counts.mountingStandsP77 === 1 && world.counts.bicyclesP77 === 1
  && world.counts.workbenchesP77 === 1 && world.counts.partsShelvesP77 === 1
  && world.counts.pumpsP77 === 1 && world.counts.tireStacksP77 === 1
  && world.counts.fencesP77 === 1 && world.counts.gatesP77 === 1
  && world.counts.yardLampsP77 === 2 && world.counts.fahrradwerkstattBoxesP77 === 44
  && world.counts.glowBoxesP77 === 4);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p77ObstacleDefs = [L.hut, L.stand, L.bike, L.bench, L.shelf, L.pump, L.yard, ...L.lamps];
check('jede P77-Untergruppe (ausser Zaun) meldet Hindernis + Bulli-Blocker',
  p77ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P77-Untergruppe',
  findAll(world.fahrradwerkstattP77, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.fahrradwerkstattP77.userData.glowMaterials[0];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P77-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

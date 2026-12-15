/* Web-Grafik-Pfeiler 79: Wetterstation mit schlankem
   Messmast (Stufen bis 9,55 m, 2 Querausleger, rote
   Signalleuchte), Windmesser-Drehkopf mit Windarm,
   2 Schalen (9,92 m), Windfahne und Sensorbox,
   Regenmesser mit Trichter (1,32 m), weisser
   Messhuette auf Beinen (2,52 m), Solarfeld mit
   2 Modulen, Wechselrichter und Speicher,
   Technikschrank mit Kontrollleuchte, Zaun mit Tor
   und 2 Hofleuchten (src/hesepe_world.js, Gruppe
   hesepe-wetterstation-p79).
   Geprueft werden: genau 44 Boxen exakt nach
   gta_ps2_gfx_wetterstation_p79.h (Masse, Hoehenmitten
   ab Untergruppen-Boden, Farben, glow), alle Teile
   exakt auf heightAt(x, z) (Standard groundHeightAt,
   dazu eigene Schraege), Leucht-Tick Tag/Nacht plus
   Puls ueber elapsed, Zaehler in Gruppe/Statistik,
   0 PointLights und Abstand zu Fahrbahnmitten/
   Gleisachse/Bestands-Punkten aus den exportierten
   Daten (keine festen Nachbarn). */

import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, WETTERSTATION_P79_CFG,
  WETTERSTATION_P79_LAYOUT, buildHesepeWorld, createWetterstationP79,
  groundHeightAt, wetterstationP79GlowAt, updateWetterstationP79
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
const L = WETTERSTATION_P79_LAYOUT;
const C = WETTERSTATION_P79_CFG;

/* Erwartung exakt aus gta_ps2_gfx_wetterstation_p79.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow]. */
const EXPECTED = [
  ['wetterstation-p79-messmast-plinthe', -362, -83, 0.15, 3.4, 0.3, 3.4, 0x96928a, 0],
  ['wetterstation-p79-messmast-stufe-unten', -362, -83, 1.9, 0.56, 3.2, 0.56, 0x686c72, 0],
  ['wetterstation-p79-messmast-stufe-mitte', -362, -83, 5, 0.44, 3, 0.44, 0x70747a, 0],
  ['wetterstation-p79-messmast-stufe-oben', -362, -83, 7.95, 0.34, 2.9, 0.34, 0x787c82, 0],
  ['wetterstation-p79-messmast-spitze', -362, -83, 9.475, 0.18, 0.15, 0.18, 0x8c9096, 0],
  ['wetterstation-p79-messmast-querausleger-unten', -362, -82.65, 3, 2.8, 0.14, 0.14, 0x585c62, 0],
  ['wetterstation-p79-messmast-querausleger-oben', -362, -82.77, 8.6, 2.2, 0.12, 0.12, 0x585c62, 0],
  ['wetterstation-p79-messmast-signalleuchte', -362, -83.23, 7.5, 0.24, 0.24, 0.12, 0xe62828, 1],
  ['wetterstation-p79-windmesser-drehkopf', -362, -83, 9.675, 0.32, 0.25, 0.32, 0x969aa0, 0],
  ['wetterstation-p79-windmesser-windarm', -362, -83, 9.86, 1.72, 0.12, 0.1, 0x60646a, 0],
  ['wetterstation-p79-windmesser-schale-ost', -361, -83, 9.86, 0.28, 0.12, 0.28, 0xc45428, 0],
  ['wetterstation-p79-windmesser-schale-west', -363, -83, 9.86, 0.28, 0.12, 0.28, 0xc45428, 0],
  ['wetterstation-p79-windmesser-fahnenbalken', -362, -81.98, 9.05, 0.12, 0.12, 1.7, 0x8c9096, 0],
  ['wetterstation-p79-windmesser-fahnenblatt', -362, -81.09, 9.05, 0.76, 0.64, 0.08, 0xd66024, 0],
  ['wetterstation-p79-windmesser-sensorbox', -361.2, -82.77, 8.85, 0.36, 0.38, 0.24, 0xe8e4da, 0],
  ['wetterstation-p79-regenmesser-sockel', -338, -83, 0.1, 1.3, 0.2, 1.3, 0x96928a, 0],
  ['wetterstation-p79-regenmesser-sammelgefaess', -338, -83, 0.55, 0.64, 0.7, 0.64, 0xe2e0d8, 0],
  ['wetterstation-p79-regenmesser-trichter', -338, -83, 1.05, 0.96, 0.3, 0.96, 0xbec2c6, 0],
  ['wetterstation-p79-regenmesser-trichterrand', -338, -83, 1.26, 1.1, 0.12, 1.1, 0x464a50, 0],
  ['wetterstation-p79-messhuette-bein-west', -341.9, -93, 0.45, 0.14, 0.9, 1, 0x787c80, 0],
  ['wetterstation-p79-messhuette-bein-ost', -340.1, -93, 0.45, 0.14, 0.9, 1, 0x787c80, 0],
  ['wetterstation-p79-messhuette-boden', -341, -93, 0.96, 2.3, 0.12, 1.3, 0xd6d6d0, 0],
  ['wetterstation-p79-messhuette-korpus-unten', -341, -93, 1.47, 2.1, 0.9, 1.2, 0xf0f0ec, 0],
  ['wetterstation-p79-messhuette-korpus-oben', -341, -93, 2.07, 1.9, 0.3, 1.1, 0xe4e4de, 0],
  ['wetterstation-p79-messhuette-dach-unten', -341, -93, 2.33, 2.5, 0.22, 1.5, 0xd2d4d0, 0],
  ['wetterstation-p79-messhuette-dach-oben', -341, -93, 2.48, 2, 0.08, 1.24, 0xc4c6c2, 0],
  ['wetterstation-p79-messhuette-ostblende', -339.89, -93, 1.47, 0.12, 0.64, 1, 0xe0e0da, 0],
  ['wetterstation-p79-solarfeld-pfosten-west', -363.5, -98, 0.45, 0.14, 0.9, 0.14, 0x585c62, 0],
  ['wetterstation-p79-solarfeld-pfosten-ost', -358.5, -98, 0.45, 0.14, 0.9, 0.14, 0x585c62, 0],
  ['wetterstation-p79-solarfeld-modul-west', -362.8, -98, 0.97, 3.5, 0.14, 2.2, 0x1c3460, 0],
  ['wetterstation-p79-solarfeld-modul-ost', -359.2, -98, 0.97, 3.5, 0.14, 2.2, 0x1c3460, 0],
  ['wetterstation-p79-solarfeld-wechselrichter', -356.8, -98, 0.5, 1, 1, 0.7, 0xa8aaa6, 0],
  ['wetterstation-p79-solarfeld-batteriespeicher', -356.8, -99.8, 0.35, 1.1, 0.7, 0.8, 0x3c4046, 0],
  ['wetterstation-p79-technikschrank-koerper', -336, -93, 0.85, 1.3, 1.7, 0.9, 0x808a84, 0],
  ['wetterstation-p79-technikschrank-dach', -336, -93, 1.76, 1.5, 0.12, 1.1, 0x464c50, 0],
  ['wetterstation-p79-technikschrank-kontrollleuchte', -336, -93.51, 1.45, 0.6, 0.24, 0.12, 0xffeec8, 1],
  ['wetterstation-p79-zaun-sued-west', -359.5, -103.95, 0.8, 17, 1.6, 0.1, 0x60686e, 0],
  ['wetterstation-p79-zaun-tor', -349, -103.95, 0.8, 4, 1.6, 0.1, 0x346096, 0],
  ['wetterstation-p79-zaun-sued-ost', -339.5, -103.95, 0.8, 15, 1.6, 0.1, 0x60686e, 0],
  ['wetterstation-p79-zaun-ost', -332.05, -89.95, 0.8, 0.1, 1.6, 27.9, 0x60686e, 0],
  ['wetterstation-p79-leuchte-1-mast', -367, -102, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['wetterstation-p79-leuchte-1-kopf', -367, -102, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['wetterstation-p79-leuchte-2-mast', -333, -79, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['wetterstation-p79-leuchte-2-kopf', -333, -79, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
];
const webX = (ps2x) => L.site.x + (ps2x + 350);
const webZ = (ps2y) => L.site.z - (ps2y + 90);
const allDefs = [L.site, L.mast, L.wind, L.rain, L.screen, L.solar, L.tech, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 44 Boxen (P79_BOX_COUNT)', EXPECTED.length === 44);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25);
check('CFG: Messmast Spitze 9,55 m, Querausleger 3,00 / 8,60 m',
  C.mast.topY === 9.55 && C.mast.armLowY === 3.0 && C.mast.armHighY === 8.6
  && C.mast.plinthTopY === 0.3);
check('CFG: Signalleuchte 7,38..7,62 m',
  C.mast.beaconY0 === 7.38 && C.mast.beaconY1 === 7.62);
check('CFG: Windmesser Drehkopf 9,80 m, Rotor/Schalen 9,92 m, Fahne 8,73..9,37 m',
  C.wind.hubTopY === 9.8 && C.wind.rotorTopY === 9.92 && C.wind.cupTopY === 9.92
  && C.wind.vaneY0 === 8.73 && C.wind.vaneY1 === 9.37);
check('CFG: Regenmesser 1,32 m, Messhuette 2,52 m (Koerper 2,22 m)',
  C.rain.topY === 1.32 && C.screen.topY === 2.52 && C.screen.bodyTopY === 2.22);
check('CFG: Solarfeld Module 1,04 m, Technikschrank 1,82 m, Pilot 1,33..1,57 m',
  C.solar.panelTopY === 1.04 && C.solar.postTopY === 0.9
  && C.tech.topY === 1.82 && C.tech.pilotY0 === 1.33 && C.tech.pilotY1 === 1.57);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('CFG: Boxen 44 gesamt, 4 glow', C.boxes.total === 44 && C.boxes.glow === 4);
check('Layout: 2 Hofleuchten', L.lamps.length === 2);
check('Layout: 9 Gruppen-Defs (Site/Mast/Wind/Regen/Huette/Solar/Schrank/Leuchten)',
  allDefs.length === 9);
check('Layout: Site ist suedwestlich (x<0, z>0, Web-Spiegel von PS2)',
  L.site.x === -350 && L.site.z === 90 && L.site.x < 0 && L.site.z > 0);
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
const root = createWetterstationP79();
check('Gruppenname ist hesepe-wetterstation-p79', root.name === 'hesepe-wetterstation-p79');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 9 Untergruppen', root.children.length === 9 && root.userData.groupCount === 9);
check('userData: 44 Boxen, 4 Leuchtflaechen',
  root.userData.boxCount === 44 && root.userData.glowCount === 4);
check('userData: Mast/Wind/Regen/Huette/Solar/Schrank je 1',
  root.userData.mastCount === 1 && root.userData.windGaugeCount === 1
  && root.userData.rainGaugeCount === 1 && root.userData.weatherScreenCount === 1
  && root.userData.solarFieldCount === 1 && root.userData.techCabinetCount === 1);
check('userData: Zaun/Tor je 1, Leuchten 2',
  root.userData.fenceCount === 1 && root.userData.gateCount === 1
  && root.userData.lampCount === 2);
check('2 Glow-Materialien (warm + Signalleuchten-rot)',
  root.userData.glowMaterials.length === 2
  && root.userData.beaconMaterials[0] === root.userData.glowMaterials[1]
  && root.userData.pilotMaterials[0] === root.userData.glowMaterials[0]
  && root.userData.lampMaterials[0] === root.userData.glowMaterials[0]);
check('0 PointLights und 0 Lichter in der Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0
  && findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Nachkomme ist isDynamicEffect',
  findAll(root, (o) => o !== root && o.userData.isDynamicEffect !== true).length === 0);
const subs = root.children;
for (const g of subs) {
  const defHit = allDefs.find((d) => d.id === g.userData.id);
  check(`Untergruppe ${g.name}: Def, groundY auf groundHeightAt, Lage relativ zur Site`,
    !!defHit && g.userData.isWetterstationP79 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Mast-Oberkante bei ground + 9,55 (Spitze)',
  near(subById(L.mast.id).userData.topY, groundHeightAt(L.mast.x, L.mast.z) + 9.55));
check('Windmesser-Oberkante bei ground + 9,92 (Schalen)',
  near(subById(L.wind.id).userData.topY, groundHeightAt(L.wind.x, L.wind.z) + 9.92));
check('Regenmesser bei ground + 1,32, Messhuette bei ground + 2,52',
  near(subById(L.rain.id).userData.topY, groundHeightAt(L.rain.x, L.rain.z) + 1.32)
  && near(subById(L.screen.id).userData.topY, groundHeightAt(L.screen.x, L.screen.z) + 2.52));
check('Solarfeld bei ground + 1,04, Technikschrank bei ground + 1,82',
  near(subById(L.solar.id).userData.topY, groundHeightAt(L.solar.x, L.solar.z) + 1.04)
  && near(subById(L.tech.id).userData.topY, groundHeightAt(L.tech.x, L.tech.z) + 1.82));
for (const def of L.lamps) {
  check(`Leuchte ${def.id}: Oberkante bei ground + 3,42`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 3.42));
}
check('Zaun-Oberkante bei Site-ground + 1,60',
  near(subById(L.site.id).userData.topY, groundHeightAt(L.site.x, L.site.z) + 1.6));


/* ---------- Alle 44 Boxen exakt (Standard-Terrain) ---------- */
root.updateMatrixWorld(true);
const meshByName = new Map();
for (const o of findAll(root, (n) => n.isMesh === true)) meshByName.set(o.name, o);
check('genau 44 benannte Wetterstation-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('wetterstation-p79-')).length === 44);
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
  const isGlow = mesh.userData.isWetterstationP79Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== hex) glowOk = false;
}
check('alle 44 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 44 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 44 Boxen: Weltmitten exakt (PS2->Web ueber Site-Mitte, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 4 Header-glow-Boxen leuchten (Signalleuchte/Kontrollleuchte/2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isWetterstationP79Glow === true).length === 4);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 44 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createWetterstationP79(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.each === undefined
  && slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const cupEast = slopeMesh.get('wetterstation-p79-windmesser-schale-ost');
check('Schraege: Windschale-Oberkante bei heightAt(Mast) + 9,92',
  !!cupEast && near(boxWorld(cupEast).max.y, slope(L.mast.x, L.mast.z) + 9.92, 1e-3));
const beaconMesh = slopeMesh.get('wetterstation-p79-messmast-signalleuchte');
check('Schraege: Signalleuchte-Mitte bei heightAt(Mast) + 7,50',
  !!beaconMesh && near(boxWorld(beaconMesh).getCenter(new THREE.Vector3()).y, slope(L.mast.x, L.mast.z) + 7.5, 1e-3));
const lampHead1 = slopeMesh.get('wetterstation-p79-leuchte-1-kopf');
check('Schraege: Leuchtenkopf-Mitte bei heightAt(Leuchte 1) + 3,31',
  !!lampHead1 && near(boxWorld(lampHead1).getCenter(new THREE.Vector3()).y, slope(L.lamps[0].x, L.lamps[0].z) + 3.31, 1e-3));
const gateMesh = slopeMesh.get('wetterstation-p79-zaun-tor');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!gateMesh && near(boxWorld(gateMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createWetterstationP79(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.mastGroundY, groundHeightAt(L.mast.x, L.mast.z)));


/* ---------- Leucht-Tick ---------- */
check('wetterstationP79GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  wetterstationP79GlowAt(12) === 0.35 && wetterstationP79GlowAt(21) === 2.2 && wetterstationP79GlowAt(3) === 2.2);
check('wetterstationP79GlowAt: NaN faellt auf Tag zurueck', wetterstationP79GlowAt(NaN) === 0.35);
const tickRoot = createWetterstationP79();
const t0 = updateWetterstationP79(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 4 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 4);
check('Tick Tag: beide Glow-Materialien exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35)
  && near(tickRoot.userData.glowMaterials[1].emissiveIntensity, 0.35));
const t1 = updateWetterstationP79(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 4
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity)
  && near(tickRoot.userData.glowMaterials[1].emissiveIntensity, t1.glowIntensity));
const tNull = updateWetterstationP79(null, NaN, NaN, NaN);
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
  if (/_LAYOUT$/.test(k) && k !== 'WETTERSTATION_P79_LAYOUT') collectNeighbors(v, 0);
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
check('Welt exportiert die Wetterstations-Gruppe unter hesepe-world',
  !!world.wetterstationP79 && world.wetterstationP79.name === 'hesepe-wetterstation-p79'
  && world.wetterstationP79.parent !== null && world.wetterstationP79.parent.name === 'hesepe-world');
check('Statistik P79: Gruppe/Mast/Wind/Regen/Huette/Solar/Schrank/Zaun/Tor/Boxen/Glow',
  world.counts.wetterstationP79 === 1 && world.counts.measuringMastsP79 === 1
  && world.counts.windGaugesP79 === 1 && world.counts.rainGaugesP79 === 1
  && world.counts.weatherScreensP79 === 1 && world.counts.solarFieldsP79 === 1
  && world.counts.techCabinetsP79 === 1 && world.counts.fencesP79 === 1
  && world.counts.gatesP79 === 1 && world.counts.yardLampsP79 === 2
  && world.counts.wetterstationBoxesP79 === 44 && world.counts.glowBoxesP79 === 4);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p79ObstacleDefs = [L.mast, L.rain, L.screen, L.solar, L.tech, ...L.lamps];
check('jede P79-Untergruppe (ausser Zaun/Wind am Mast) meldet Hindernis + Bulli-Blocker',
  p79ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P79-Untergruppe',
  findAll(world.wetterstationP79, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.wetterstationP79.userData.glowMaterials[0];
const beaconMatWorld = world.wetterstationP79.userData.glowMaterials[1];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
const dayBeacon = beaconMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
const nightBeacon = beaconMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P79-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);
check(`Welt-Tick schaltet Signalleuchte mit (Tag ${dayBeacon.toFixed(2)}, Nacht ${nightBeacon.toFixed(2)})`,
  dayBeacon < 0.6 && nightBeacon > dayBeacon + 1.0);


console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

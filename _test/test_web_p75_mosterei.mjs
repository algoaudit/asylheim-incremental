/* Web-Grafik-Pfeiler 75: Mosterei mit offenem Kelter-
   Presshaus (Waende 3,60 m, First 5,40 m) und sichtbarer
   Schraubenkelter (Sockel/Korb/Spindel/Druckbalken bis
   3,45 m), Apfelannahme mit Vordach/Theke/Leuchtschild,
   3 Obstkistenstapeln mit Aepfel-Oberlagen, 3 gedeckelten
   Faessern, Lageranbau, Holz-Zaun mit Tor und 2 Hofleuchten
   (src/hesepe_world.js, Gruppe hesepe-mosterei-p75).
   Geprueft werden: genau 45 Boxen exakt nach
   gta_ps2_gfx_mosterei_p75.h (Masse, Hoehenmitten ab
   Untergruppen-Boden, Farben, glow), alle Teile exakt auf
   heightAt(x, z) (Standard groundHeightAt, dazu eigene
   Schraege), Leucht-Tick Tag/Nacht plus Puls ueber
   elapsed, Zaehler in Gruppe/Statistik, 0 PointLights und
   Abstand zu Fahrbahnmitten/Gleisachse/Bestands-Punkten
   aus den exportierten Daten (keine festen Nachbarn). */
import * as THREE from '../vendor/three.module.min.js';
import * as WORLD from '../src/hesepe_world.js';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, MOSTEREI_P75_CFG,
  MOSTEREI_P75_LAYOUT, buildHesepeWorld, createMostereiP75,
  groundHeightAt, mostereiP75GlowAt, updateMostereiP75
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
const L = MOSTEREI_P75_LAYOUT;
const C = MOSTEREI_P75_CFG;

/* Erwartung exakt aus gta_ps2_gfx_mosterei_p75.h:
   [Name, PS2-x, PS2-y, Hoehenmitte cz, Breite, Hoehe,
   Tiefe (volle Masse = 2 x Halbmass), Farbe, glow].
   Web-Abbildung (identisch zur PS2-Lage gespiegelt):
   Web-x = PS2-x, Web-z = -PS2-y. */
const EXPECTED = [
  ['mosterei-p75-presshaus-boden', -245, -228.2, 0.075, 13.2, 0.15, 7.6, 0x96928a, 0],
  ['mosterei-p75-presshaus-rueckwand', -245, -224.2, 1.8, 13.2, 3.6, 0.4, 0x785c3e, 0],
  ['mosterei-p75-presshaus-wand-west', -251.8, -228, 1.8, 0.4, 3.6, 8, 0x70563a, 0],
  ['mosterei-p75-presshaus-wand-ost', -238.2, -228, 1.8, 0.4, 3.6, 8, 0x70563a, 0],
  ['mosterei-p75-presshaus-dach-1', -245, -228, 3.775, 15.2, 0.35, 8.8, 0x545860, 0],
  ['mosterei-p75-presshaus-dach-2', -245, -228, 4.3, 14.8, 0.7, 5.6, 0x4c5058, 0],
  ['mosterei-p75-presshaus-dach-first', -245, -228, 5.025, 14.4, 0.75, 2.4, 0x444850, 0],
  ['mosterei-p75-presshaus-sturzbalken', -245, -231.8, 3.2, 13.2, 0.8, 0.4, 0x604c32, 0],
  ['mosterei-p75-kelter-sockel', -247, -230, 0.55, 3, 0.8, 3, 0x96928a, 0],
  ['mosterei-p75-kelter-korb', -247, -230, 1.55, 2, 1.2, 2, 0x966e42, 0],
  ['mosterei-p75-kelter-spindel', -247, -230, 2.6, 0.4, 0.9, 0.4, 0x3e4044, 0],
  ['mosterei-p75-kelter-druckbalken', -247, -230, 3.25, 3.4, 0.4, 0.6, 0x604c32, 0],
  ['mosterei-p75-annahme-buehne', -226, -240, 0.175, 8, 0.35, 4, 0xaaa498, 0],
  ['mosterei-p75-annahme-dach', -226, -240, 3.15, 8.6, 0.3, 4.6, 0x545860, 0],
  ['mosterei-p75-annahme-pfosten-1', -229.5, -241.5, 1.675, 0.24, 2.65, 0.24, 0x60646a, 0],
  ['mosterei-p75-annahme-pfosten-2', -222.5, -241.5, 1.675, 0.24, 2.65, 0.24, 0x60646a, 0],
  ['mosterei-p75-annahme-theke', -226, -241, 0.85, 3.6, 1, 0.9, 0xb49664, 0],
  ['mosterei-p75-annahme-schild', -226, -242.36, 2.65, 3.6, 0.7, 0.12, 0xffeec8, 1],
  ['mosterei-p75-obstkisten-1-kiste-unten', -228, -239, 0.575, 2.4, 0.45, 1.6, 0xceb074, 0],
  ['mosterei-p75-obstkisten-1-kiste-oben', -228, -239, 1.025, 2.1, 0.45, 1.4, 0xdabc80, 0],
  ['mosterei-p75-obstkisten-1-aepfel', -228, -239, 1.35, 2.2, 0.2, 1.5, 0xc03e2c, 0],
  ['mosterei-p75-obstkisten-2-kiste-unten', -233, -236, 0.225, 2.4, 0.45, 1.6, 0xc6a86c, 0],
  ['mosterei-p75-obstkisten-2-kiste-oben', -233, -236, 0.675, 2.1, 0.45, 1.4, 0xd2b478, 0],
  ['mosterei-p75-obstkisten-2-aepfel', -233, -236, 1.0, 2.2, 0.2, 1.5, 0xceb648, 0],
  ['mosterei-p75-obstkisten-3-kiste-unten', -220, -234, 0.225, 2.4, 0.45, 1.6, 0xbea064, 0],
  ['mosterei-p75-obstkisten-3-kiste-oben', -220, -234, 0.675, 2.1, 0.45, 1.4, 0xcaac70, 0],
  ['mosterei-p75-obstkisten-3-aepfel', -220, -234, 1.0, 2.2, 0.2, 1.5, 0xc6783c, 0],
  ['mosterei-p75-fass-1-koerper', -243, -235, 0.625, 0.96, 1.25, 0.96, 0x8c663e, 0],
  ['mosterei-p75-fass-1-deckel', -243, -235, 1.31, 1.04, 0.12, 1.04, 0xb48c5c, 0],
  ['mosterei-p75-fass-2-koerper', -241.8, -235, 0.625, 0.96, 1.25, 0.96, 0x8c663e, 0],
  ['mosterei-p75-fass-2-deckel', -241.8, -235, 1.31, 1.04, 0.12, 1.04, 0xb48c5c, 0],
  ['mosterei-p75-fass-3-koerper', -240.6, -235, 0.625, 0.96, 1.25, 0.96, 0x8c663e, 0],
  ['mosterei-p75-fass-3-deckel', -240.6, -235, 1.31, 1.04, 0.12, 1.04, 0xb48c5c, 0],
  ['mosterei-p75-lager-koerper', -222, -227, 1.4, 8, 2.8, 6, 0xe8e4d6, 0],
  ['mosterei-p75-lager-dach', -222, -227, 2.925, 8.4, 0.25, 6.4, 0x484c54, 0],
  ['mosterei-p75-lager-tuer', -222, -230.06, 1.0, 1.2, 2, 0.12, 0x4a3a2c, 0],
  ['mosterei-p75-lager-fenster', -224, -230.06, 1.7, 1, 0.9, 0.12, 0x2c3e4e, 0],
  ['mosterei-p75-zaun-sued-west', -243, -248, 0.75, 14, 1.5, 0.1, 0x6e583a, 0],
  ['mosterei-p75-zaun-tor', -232, -248, 0.75, 4, 1.5, 0.1, 0x346e50, 0],
  ['mosterei-p75-zaun-sued-ost', -222.5, -248, 0.75, 15, 1.5, 0.1, 0x6e583a, 0],
  ['mosterei-p75-zaun-ost', -215, -241.975, 0.75, 0.1, 1.5, 11.95, 0x6e583a, 0],
  ['mosterei-p75-leuchte-1-mast', -253, -246, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['mosterei-p75-leuchte-1-kopf', -253, -246, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1],
  ['mosterei-p75-leuchte-2-mast', -217, -224, 1.6, 0.14, 3.2, 0.14, 0x60646a, 0],
  ['mosterei-p75-leuchte-2-kopf', -217, -224, 3.31, 0.44, 0.22, 0.44, 0xffeec8, 1]
];
const webX = (ps2x) => ps2x;
const webZ = (ps2y) => -ps2y;
const allDefs = [L.site, L.presshaus, L.annahme, ...L.crateStacks, L.barrels, L.storage, ...L.lamps];

/* ---------- CFG & Layout ---------- */
check('Erwartungstabelle hat genau 45 Boxen (P75_BOX_COUNT)', EXPECTED.length === 45);
check('CFG: Spieler 1,75 m und Freigaben 4,5 / 11 / 25',
  C.reference.playerH === 1.75 && C.clearance.minRoadClearM === 4.5
  && C.clearance.minRailClearM === 11 && C.clearance.minPillarCenterM === 25);
check('CFG: Presshaus First 5,40 m, Waende 3,60 m, Sturz 2,80..3,60',
  C.presshaus.ridgeTopY === 5.4 && C.presshaus.wallH === 3.6
  && C.presshaus.lintelY0 === 2.8 && C.presshaus.lintelY1 === 3.6);
check('CFG: Kelter bis 3,45 m (Sockel 0,95, Korb 2,15, Spindel 3,05)',
  C.press.baseTopY === 0.95 && C.press.basketTopY === 2.15
  && C.press.spindleTopY === 3.05 && C.press.beamTopY === 3.45);
check('CFG: Annahme Buehne 0,35 m, Vordach bis 3,30 m, Theke 1,35 m',
  C.annahme.platformTopY === 0.35 && C.annahme.canopyTopY === 3.3
  && C.annahme.counterTopY === 1.35);
check('CFG: Kisten bis 1,45 m (3 Stapel), Faesser Deckel 1,37 m',
  C.crates.count === 3 && C.crates.topY === 1.45
  && C.barrels.count === 3 && C.barrels.lidTopY === 1.37);
check('CFG: Leuchten Kopf 3,20..3,42 m, Tag 0,35 / Nacht 2,2',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('Layout: 3 Kistenstapel, Fassreihe, 2 Hofleuchten',
  L.crateStacks.length === 3 && !!L.barrels && L.lamps.length === 2);
check('Layout: 10 Gruppen-Defs (Site/Presshaus/Annahme/Stapel/Faesser/Lager/Leuchten)',
  allDefs.length === 10);
check('Layout: PS2-Lage suedwestlich (x<0, y<0), Web z positiv (Identitaets-Abbildung)',
  L.site.x < 0 && L.presshaus.x < 0 && L.site.z > 0
  && near(webX(L.site.x), L.site.x) && near(webZ(-L.site.z), L.site.z));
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
const root = createMostereiP75();
check('Gruppenname ist hesepe-mosterei-p75', root.name === 'hesepe-mosterei-p75');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 10 Untergruppen', root.children.length === 10 && root.userData.groupCount === 10);
check('userData: 45 Boxen, 3 Leuchtflaechen',
  root.userData.boxCount === 45 && root.userData.glowCount === 3);
check('userData: Presshaus/Annahme/Fassreihe/Lager je 1, Kistenstapel 3',
  root.userData.pressHouseCount === 1 && root.userData.receptionCount === 1
  && root.userData.crateStackCount === 3 && root.userData.barrelRowCount === 1
  && root.userData.storageCount === 1);
check('userData: Zaun/Tor je 1, Leuchten 2',
  root.userData.fenceCount === 1 && root.userData.gateCount === 1
  && root.userData.lampCount === 2);
check('0 PointLights und 0 Lichter in der Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0
  && findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Nachkomme ist isDynamicEffect',
  findAll(root, (o) => o !== root && o.userData.isDynamicEffect !== true).length === 0);
const subs = root.children;
for (const g of subs) {
  const defHit = allDefs.find((d) => d.id === g.userData.id);
  check(`Untergruppe ${g.name}: Def, groundY auf groundHeightAt, Lage relativ zur Site`,
    !!defHit && g.userData.isMostereiP75 === true
    && near(g.userData.x, defHit.x) && near(g.userData.z, defHit.z)
    && near(g.userData.groundY, groundHeightAt(defHit.x, defHit.z))
    && near(g.position.x, defHit.x - L.site.x)
    && near(g.position.z, defHit.z - L.site.z));
}
const subById = (id) => subs.find((g) => g.userData.id === id);
check('Presshaus-Oberkante bei ground + 5,40 (First)',
  near(subById(L.presshaus.id).userData.topY, groundHeightAt(L.presshaus.x, L.presshaus.z) + 5.4));
check('Annahme-Oberkante bei ground + 3,30 (Vordach), Lager bei ground + 3,05',
  near(subById(L.annahme.id).userData.topY, groundHeightAt(L.annahme.x, L.annahme.z) + 3.3)
  && near(subById(L.storage.id).userData.topY, groundHeightAt(L.storage.x, L.storage.z) + 3.05));
check('Kistenstapel-Oberkanten bei ground + 1,45 / + 1,10 / + 1,10',
  near(subById(L.crateStacks[0].id).userData.topY, groundHeightAt(L.crateStacks[0].x, L.crateStacks[0].z) + 1.45)
  && near(subById(L.crateStacks[1].id).userData.topY, groundHeightAt(L.crateStacks[1].x, L.crateStacks[1].z) + 1.1)
  && near(subById(L.crateStacks[2].id).userData.topY, groundHeightAt(L.crateStacks[2].x, L.crateStacks[2].z) + 1.1));
check('Fassreihen-Oberkante bei ground + 1,37 (Deckel)',
  near(subById(L.barrels.id).userData.topY, groundHeightAt(L.barrels.x, L.barrels.z) + 1.37));
for (const def of L.lamps) {
  check(`Leuchte ${def.id}: Oberkante bei ground + 3,42`,
    near(subById(def.id).userData.topY, groundHeightAt(def.x, def.z) + 3.42));
}
check('Zaun-Oberkante bei Site-ground + 1,50',
  near(subById(L.site.id).userData.topY, groundHeightAt(L.site.x, L.site.z) + 1.5));

/* ---------- Alle 45 Boxen exakt (Standard-Terrain) ---------- */
root.updateMatrixWorld(true);
const meshByName = new Map();
for (const o of findAll(root, (n) => n.isMesh === true)) meshByName.set(o.name, o);
check('genau 45 benannte Mosterei-Boxen im Baum',
  findAll(root, (o) => o.isMesh === true && String(o.name).startsWith('mosterei-p75-')).length === 45);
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
  const isGlow = mesh.userData.isMostereiP75Glow === true;
  if (isGlow !== (glow === 1)) glowOk = false;
  if (glow === 1 && mesh.material.emissive.getHex() !== 0xffeec8) glowOk = false;
}
check('alle 45 Boxen: Geometrie-Masse exakt wie Header (2 x Halbmass)', geoOk);
check('alle 45 Boxen: Materialfarben exakt wie Header-RGB', colOk);
check('alle 45 Boxen: Weltmitten exakt (PS2->Web identisch gespiegelt, Hoehe ab Untergruppen-groundY)', posOk);
check('genau die 3 Header-glow-Boxen leuchten (Annahmeschild + 2 Leuchtenkoepfe)',
  glowOk && findAll(root, (o) => o.userData.isMostereiP75Glow === true).length === 3);
const siteRect = { x0: L.site.x - L.site.footprint.hw, x1: L.site.x + L.site.footprint.hw, z0: L.site.z - L.site.footprint.hd, z1: L.site.z + L.site.footprint.hd };
check('Site-Fussabdruck umschliesst alle 45 Welt-Boxen',
  EXPECTED.every(([name]) => {
    const bb = boxWorld(meshByName.get(name));
    return bb.min.x >= siteRect.x0 - 1e-3 && bb.max.x <= siteRect.x1 + 1e-3
      && bb.min.z >= siteRect.z0 - 1e-3 && bb.max.z <= siteRect.z1 + 1e-3;
  }));

/* ---------- Terrain: eigene Schraege und Faelle ---------- */
const slope = (x, z) => 2.5 + x * 0.01 - z * 0.005;
const slopeRoot = createMostereiP75(slope);
slopeRoot.updateMatrixWorld(true);
const slopeMesh = new Map();
for (const o of findAll(slopeRoot, (n) => n.isMesh === true)) slopeMesh.set(o.name, o);
check('Schraege: Wurzel exakt auf heightAt(Site-Mitte)', near(slopeRoot.position.y, slope(L.site.x, L.site.z)));
check('Schraege: jede Untergruppe exakt auf heightAt(x,z)',
  slopeRoot.children.each === undefined
  && slopeRoot.children.every((g) => near(g.userData.groundY, slope(g.userData.x, g.userData.z))));
const ridge = slopeMesh.get('mosterei-p75-presshaus-dach-first');
check('Schraege: First-Oberkante bei heightAt(Presshaus) + 5,40',
  !!ridge && near(boxWorld(ridge).max.y, slope(L.presshaus.x, L.presshaus.z) + 5.4, 1e-3));
const lagerRoof = slopeMesh.get('mosterei-p75-lager-dach');
check('Schraege: Lager-Dach-Oberkante bei heightAt(Lager) + 3,05',
  !!lagerRoof && near(boxWorld(lagerRoof).max.y, slope(L.storage.x, L.storage.z) + 3.05, 1e-3));
const lampHead1 = slopeMesh.get('mosterei-p75-leuchte-1-kopf');
check('Schraege: Leuchtenkopf-Mitte bei heightAt(Leuchte 1) + 3,31',
  !!lampHead1 && near(boxWorld(lampHead1).getCenter(new THREE.Vector3()).y, slope(L.lamps[0].x, L.lamps[0].z) + 3.31, 1e-3));
const gateMesh = slopeMesh.get('mosterei-p75-zaun-tor');
check('Schraege: Zaun-Unterkante bei heightAt(Site-Mitte) + 0,00',
  !!gateMesh && near(boxWorld(gateMesh).min.y, slope(L.site.x, L.site.z), 1e-3));
const fallbackRoot = createMostereiP75(null);
check('heightAt=null faellt auf groundHeightAt zurueck',
  near(fallbackRoot.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(fallbackRoot.userData.pressHouseGroundY, groundHeightAt(L.presshaus.x, L.presshaus.z)));

/* ---------- Leucht-Tick ---------- */
check('mostereiP75GlowAt: Tag 12:00 = 0,35, Nacht 21:00/3:00 = 2,2',
  mostereiP75GlowAt(12) === 0.35 && mostereiP75GlowAt(21) === 2.2 && mostereiP75GlowAt(3) === 2.2);
check('mostereiP75GlowAt: NaN faellt auf Tag zurueck', mostereiP75GlowAt(NaN) === 0.35);
const tickRoot = createMostereiP75();
const t0 = updateMostereiP75(tickRoot, 0.016, 12, 0);
check('Tick Tag elapsed 0: Basis 0,35 ohne Puls, 3 Leuchtflaechen gesetzt',
  t0.baseIntensity === 0.35 && t0.pulse === 0 && near(t0.glowIntensity, 0.35) && t0.glowFaces === 3);
check('Tick Tag: Material-Intensitaet exakt 0,35',
  near(tickRoot.userData.glowMaterials[0].emissiveIntensity, 0.35));
const t1 = updateMostereiP75(tickRoot, 0.016, 21, 1);
check('Tick Nacht elapsed 1: Basis 2,2 plus Puls 0,15*sin(2,1)',
  t1.baseIntensity === 2.2 && near(t1.pulse, 0.15 * Math.sin(2.1), 1e-12) && t1.glowFaces === 3
  && near(tickRoot.userData.glowMaterials[0].emissiveIntensity, t1.glowIntensity));
const tNull = updateMostereiP75(null, NaN, NaN, NaN);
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
  if (/_LAYOUT$/.test(k) && k !== 'MOSTEREI_P75_LAYOUT') collectNeighbors(v, 0);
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
check('Welt exportiert die Mosterei-Gruppe unter hesepe-world',
  !!world.mostereiP75 && world.mostereiP75.name === 'hesepe-mosterei-p75'
  && world.mostereiP75.parent !== null && world.mostereiP75.parent.name === 'hesepe-world');
check('Statistik P75: Gruppe/Presshaus/Annahme/Kisten/Faesser/Lager/Zaun/Tor/Boxen',
  world.counts.mostereiP75 === 1 && world.counts.pressHousesP75 === 1
  && world.counts.receptionCanopiesP75 === 1 && world.counts.crateStacksP75 === 3
  && world.counts.barrelRowsP75 === 1 && world.counts.storageAnnexesP75 === 1
  && world.counts.fencesP75 === 1 && world.counts.gatesP75 === 1
  && world.counts.yardLampsP75 === 2 && world.counts.mostereiBoxesP75 === 45);
const hasCall = (list, x, z) => list.some(([cx, cz]) => near(cx, x, 1e-9) && near(cz, z, 1e-9));
const p75ObstacleDefs = [L.presshaus, L.annahme, ...L.crateStacks, L.barrels, L.storage, ...L.lamps];
check('jede P75-Untergruppe (ausser Zaun) meldet Hindernis + Bulli-Blocker',
  p75ObstacleDefs.every((d) => hasCall(obstacleCalls, d.x, d.z) && hasCall(blockerCalls, d.x, d.z)));
check('Welt-Gruppe bleibt 0 PointLights in der P75-Untergruppe',
  findAll(world.mostereiP75, (o) => o.isLight === true).length === 0);
const glowMatWorld = world.mostereiP75.userData.glowMaterials[0];
world.tick(0.016, { hour: 12 });
const dayWorld = glowMatWorld.emissiveIntensity;
world.tick(0.016, { hour: 23 });
const nightWorld = glowMatWorld.emissiveIntensity;
check(`Welt-Tick schaltet P75-Leuchten Tag/Nacht (Tag ${dayWorld.toFixed(2)}, Nacht ${nightWorld.toFixed(2)})`,
  dayWorld < 0.6 && nightWorld > dayWorld + 1.0);

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exit(1);

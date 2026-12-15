/* Web-Grafik-Pfeiler 62: Bio-Hofladen und Obstscheune
   BIO-HOF HESEPE (Waende 3,40 m, Holztor 2,60 m, Satteldach
   bis 5,20 m, Vordach 2,70 m ueber der Obstkisten-Auslage,
   Hofladen-Schild 2,85..3,25 m), Traktor-Brueckenwaage
   (Stahlplattform 0,12 m, 7,5 x 3,2 m, gelb-schwarze
   Randmarkierungen) mit Wiegehaeuschen (Waende 2,85 m,
   Pultdach bis 3,15 m, Ablesefenster 1,10..1,95 m),
   SB-Honig- und Kartoffelhuette (Waende 2,25 m, Satteldach
   bis 2,65 m, Auslagebrett 0,92 m mit 3 Kisten und roter
   Kasse des Vertrauens) und 4 Obstwiesen-Hofleuchten
   (3,35 m, Leuchtkopf 3,10..3,35 m) als EINE Gruppe
   `hesepe-farm-shop-p62` (src/hesepe_world.js). Geprueft
   werden: Mengen, exakte 1:1-Hoehen (Spieler 1,75 m),
   Strassenabstaende >= 4,5 m, Tag/Nacht-Emissive mit
   Fenster-Flackern, 0 PointLights, unveraendertes
   statisches Budget (353/27/3985), NaN-Sicherheit und
   Disjunktheit zu Haeusern, Baeumen, Feldern und allen
   Pfeilern P19 bis P59. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  BAHNHOF_P34_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, BUECHERZELLE_P46_LAYOUT,
  BUS_SHELTER_LAYOUT, CAMPUS_GATE_P29_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT,
  CANAL_BIERGARTEN_P22_LAYOUT, CANAL_BOATHOUSE_P56_LAYOUT, CANAL_LOCK_P30_LAYOUT,
  CEMETERY_BELFRY_P57_LAYOUT, CHURCH_ARCH_P51_LAYOUT, COMMERCIAL_HUB_P27_LAYOUT,
  COURTYARD_PROP_LAYOUT, DORFGASSTHOF_HOF_P59_LAYOUT, FARM_SHOP_P62_CFG,
  FARM_SHOP_P62_LAYOUT, FIRE_TRAINING_P58_LAYOUT, GANTRY_POND_P35_LAYOUT,
  HESEPE_BUS_STOPS, HESEPE_EARS, HESEPE_FASTTRAVEL_STOPS, HESEPE_ROADS,
  HESEPE_WORLD, HALL_ARCH_P32_LAYOUT, KLEINGAERTEN_P26_LAYOUT,
  MAIBAUM_P43_LAYOUT, MILESTONE_P50_LAYOUT, PARK_KIOSKS_P24_LAYOUT,
  RADIO_MAST_P45_LAYOUT, RESIDENTIAL_STREETS, RURAL_FARM_P20_LAYOUT,
  SCHOOLYARD_P38_LAYOUT, SOUNDWALL_CHAPEL_P28_LAYOUT,
  SPORTHEIM_TENNIS_P55_LAYOUT, SPORT_FEUERWEHR_P23_LAYOUT,
  STREETLIFE_P19_LAYOUT, TRADE_TOTEMS_P47_LAYOUT, TRAFOTURM_P44_LAYOUT,
  UPPER_FACADES_P31_LAYOUT, VILLAGE_CHARM_LAYOUT, VILLAGE_CORE_P36_LAYOUT,
  VILLAGE_CRAFTS_P33_LAYOUT, WATCHTOWER_P52_LAYOUT, WELLHOUSE_P49_LAYOUT,
  WINDMILL_MILL_P25_LAYOUT, WOCHENMARKT_P53_LAYOUT, buildHesepeWorld,
  createFarmShopP62, farmShopP62GlowAt, generateFields, generateHouses,
  generateTrees, groundHeightAt, updateFarmShopP62
} from '../src/hesepe_world.js';

let passed = 0;
let failed = 0;
function check(name, cond) {
  if (cond) { passed++; console.log(`PASS ${name}`); }
  else { failed++; console.log(`FAIL ${name}`); }
}
const dist = (ax, az, bx, bz) => Math.hypot(ax - bx, az - bz);
function distToSegment(px, pz, x0, z0, x1, z1) {
  const dx = x1 - x0;
  const dz = z1 - z0;
  const len2 = dx * dx + dz * dz || 1;
  const t = Math.max(0, Math.min(1, ((px - x0) * dx + (pz - z0) * dz) / len2));
  return dist(px, pz, x0 + dx * t, z0 + dz * t);
}
function findAll(root, pred) {
  const out = [];
  root.traverse((o) => { if (pred(o)) out.push(o); });
  return out;
}
const byName = (root, name) => findAll(root, (o) => o.name === name)[0] || null;
const near = (a, b, tol = 1e-4) => Math.abs(a - b) <= tol;
function worldBox(mesh) {
  mesh.updateWorldMatrix(true, false);
  return new THREE.Box3().setFromObject(mesh);
}
function rectOf(cx, cz, hw, hd) {
  return { x0: cx - hw, x1: cx + hw, z0: cz - hd, z1: cz + hd };
}
function rectsDisjoint(a, b) {
  return a.x1 <= b.x0 || b.x1 <= a.x0 || a.z1 <= b.z0 || b.z1 <= a.z0;
}
function rectPointDist(r, px, pz) {
  const dx = Math.max(r.x0 - px, 0, px - r.x1);
  const dz = Math.max(r.z0 - pz, 0, pz - r.z1);
  return Math.hypot(dx, dz);
}
function rectSegDist(r, s) {
  const corners = [[r.x0, r.z0], [r.x1, r.z0], [r.x0, r.z1], [r.x1, r.z1]];
  let m = Infinity;
  for (const [cx, cz] of corners) m = Math.min(m, distToSegment(cx, cz, s.x0, s.z0, s.x1, s.z1));
  m = Math.min(m, rectPointDist(r, s.x0, s.z0), rectPointDist(r, s.x1, s.z1));
  return m;
}
function allFiniteNumbers(obj) {
  if (typeof obj === 'number') return Number.isFinite(obj);
  if (Array.isArray(obj)) return obj.every((v) => allFiniteNumbers(v));
  if (obj && typeof obj === 'object') return Object.values(obj).every((v) => allFiniteNumbers(v));
  return true;
}
function collectPointsR(obj, out) {
  if (!obj || typeof obj !== 'object') return;
  if (Array.isArray(obj)) { obj.forEach((v) => collectPointsR(v, out)); return; }
  if (typeof obj.x === 'number' && typeof obj.z === 'number') {
    out.push({
      x: obj.x, z: obj.z,
      r: typeof obj.footprintR === 'number' ? obj.footprintR
        : (typeof obj.obstacleR === 'number' ? obj.obstacleR : 0.4)
    });
  }
  for (const v of Object.values(obj)) collectPointsR(v, out);
}

/* ---------- Exporte, CFG & Layout ---------- */
const C = FARM_SHOP_P62_CFG;
const L = FARM_SHOP_P62_LAYOUT;
check('Exporte: createFarmShopP62 ist Funktion', typeof createFarmShopP62 === 'function');
check('Exporte: updateFarmShopP62 ist Funktion', typeof updateFarmShopP62 === 'function');
check('Exporte: farmShopP62GlowAt ist Funktion', typeof farmShopP62GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m', C.reference.playerH === 1.75);
check('CFG Abstand: Strasse >= 4,5 m', C.clearance.minRoadClearM === 4.5);
check('CFG Scheune: Waende exakt 3,40 (9,0 x 6,0, Sockel 0,50)',
  C.barn.wallH === 3.4 && C.barn.wallTopY === 3.4
  && C.barn.wallW === 9.0 && C.barn.wallD === 6.0 && C.barn.baseH === 0.5);
check('CFG Scheune: Holztor exakt 2,60 hoch (3,2 breit, Boden 0)',
  C.barn.gateH === 2.6 && C.barn.gateTopY === 2.6 && C.barn.gateBottomY === 0
  && C.barn.gateW === 3.2 && C.barn.gateX === -1.4);
check('CFG Scheune: Satteldach bis exakt 5,20 (First 5,20, Traufe 3,40, Anstieg 1,80)',
  C.barn.roofTopY === 5.2 && C.barn.roofEaveY === 3.4
  && C.barn.roofRise === 1.8 && C.barn.roofRun === 3.6 && C.barn.roofThick === 0.12
  && near(C.barn.roofTopY - C.barn.roofEaveY, C.barn.roofRise));
check('CFG Scheune: Vordach exakt 2,58..2,70 (7,0 breit, 2,2 tief, Pfosten bis 2,58)',
  C.barn.canopy.topY === 2.7 && C.barn.canopy.bottomY === 2.58
  && near(C.barn.canopy.topY - C.barn.canopy.bottomY, C.barn.canopy.thick)
  && C.barn.canopy.width === 7.0 && C.barn.canopy.depth === 2.2
  && C.barn.canopy.postTopY === 2.58 && C.barn.canopy.postX === 3.3
  && near(C.barn.canopy.frontZ, C.barn.wallD / 2 + C.barn.canopy.depth));
check('CFG Scheune: Obstkisten-Auslage 3 Kisten, Brett-Oberkante exakt 0,90 (0,82..0,90)',
  C.barn.crates.count === 3 && C.barn.crates.shelfTopY === 0.9
  && C.barn.crates.shelfY0 === 0.82 && C.barn.crates.shelfThick === 0.08
  && C.barn.crates.shelfW === 6.0 && C.barn.crates.crateH === 0.34);
check('CFG Scheune: Schild BIO-HOF HESEPE exakt 2,85..3,25 (0,40 hoch), Tag 0,35 / Nacht 2,2',
  C.barn.sign.text === 'BIO-HOF HESEPE' && C.barn.sign.panelY0 === 2.85
  && C.barn.sign.panelY1 === 3.25 && C.barn.sign.panelH === 0.4
  && near(C.barn.sign.panelY1 - C.barn.sign.panelY0, C.barn.sign.panelH)
  && C.barn.sign.dayIntensity === 0.35 && C.barn.sign.nightIntensity === 2.2);
check('CFG Waage: Plattform exakt 0,12 hoch (7,5 x 3,2), Zufahrtsplatten 0,12',
  C.weighbridge.platformH === 0.12 && C.weighbridge.platformTopY === 0.12
  && C.weighbridge.platformLen === 7.5 && C.weighbridge.platformW === 3.2
  && C.weighbridge.plateLen === 1.4 && C.weighbridge.plateTopY === 0.12);
check('CFG Waage: Randmarkierungen exakt 0,12..0,14 (8 je Seite, 0,28 breit)',
  C.weighbridge.markY0 === 0.12 && C.weighbridge.markTopY === 0.14
  && C.weighbridge.markH === 0.02 && C.weighbridge.markW === 0.28
  && C.weighbridge.markLen === 0.92 && C.weighbridge.markCountPerSide === 8);
check('CFG Wiegehaus: Waende exakt 2,85 (3,2 x 2,6), Pultdach bis exakt 3,15 (Anstieg 0,30)',
  C.weighCabin.wallH === 2.85 && C.weighCabin.wallTopY === 2.85
  && C.weighCabin.wallW === 3.2 && C.weighCabin.wallD === 2.6
  && C.weighCabin.roofTopY === 3.15 && C.weighCabin.roofRise === 0.3
  && C.weighCabin.roofRun === 3.0 && C.weighCabin.roofThick === 0.12);
check('CFG Wiegehaus: Ablesefenster exakt 1,10..1,95 (0,85 hoch, 1,6 breit), Flacker 0,06',
  C.weighCabin.window.winY0 === 1.1 && C.weighCabin.window.winY1 === 1.95
  && C.weighCabin.window.winH === 0.85 && C.weighCabin.window.winW === 1.6
  && near(C.weighCabin.window.winY1 - C.weighCabin.window.winY0, C.weighCabin.window.winH)
  && C.weighCabin.window.dayIntensity === 0.35
  && C.weighCabin.window.nightIntensity === 2.2
  && C.weighCabin.window.flickerAmp === 0.06);
check('CFG Wiegehaus: Tuer exakt 2,10 hoch (0,95 breit)',
  C.weighCabin.doorH === 2.1 && C.weighCabin.doorW === 0.95);
check('CFG SB-Huette: Waende exakt 2,25 (2,6 x 2,0), Satteldach bis exakt 2,65 (Traufe 2,25)',
  C.selfServiceHut.wallH === 2.25 && C.selfServiceHut.wallTopY === 2.25
  && C.selfServiceHut.wallW === 2.6 && C.selfServiceHut.wallD === 2.0
  && C.selfServiceHut.roofTopY === 2.65 && C.selfServiceHut.roofEaveY === 2.25
  && C.selfServiceHut.roofRise === 0.4 && C.selfServiceHut.roofRun === 1.3
  && near(C.selfServiceHut.roofTopY - C.selfServiceHut.roofEaveY, C.selfServiceHut.roofRise));
check('CFG SB-Huette: Auslagebrett exakt 0,84..0,92 (Oberkante 0,92, 2,2 breit)',
  C.selfServiceHut.board.topY === 0.92 && C.selfServiceHut.board.y0 === 0.84
  && C.selfServiceHut.board.thick === 0.08 && C.selfServiceHut.board.width === 2.2
  && C.selfServiceHut.board.depth === 0.5
  && near(C.selfServiceHut.board.topY - C.selfServiceHut.board.y0, C.selfServiceHut.board.thick));
check('CFG SB-Huette: 3 Kisten (2 Honig, 1 Kartoffel), Kiste exakt 0,22 hoch',
  C.selfServiceHut.crates.count === 3 && C.selfServiceHut.crates.honeyCount === 2
  && C.selfServiceHut.crates.potatoCount === 1 && C.selfServiceHut.crates.crateH === 0.22
  && C.selfServiceHut.crates.crateW === 0.55 && C.selfServiceHut.crates.crateD === 0.4);
check('CFG SB-Huette: Rote Kasse des Vertrauens exakt 0,45 x 0,35 x 0,35',
  C.selfServiceHut.cashBox.w === 0.45 && C.selfServiceHut.cashBox.h === 0.35
  && C.selfServiceHut.cashBox.d === 0.35 && C.selfServiceHut.cashBox.color === 0xb02828);
check('CFG SB-Huette: Schild exakt 1,55..1,90 (0,35 hoch)',
  C.selfServiceHut.sign.panelY0 === 1.55 && C.selfServiceHut.sign.panelY1 === 1.9
  && C.selfServiceHut.sign.panelH === 0.35
  && near(C.selfServiceHut.sign.panelY1 - C.selfServiceHut.sign.panelY0, C.selfServiceHut.sign.panelH));
check('CFG Obstwiesen-Leuchten: 4 Laternen exakt 3,35 hoch, Leuchtkopf 3,10..3,35 (0,25 hoch)',
  C.lanterns.count === 4 && C.lanterns.totalH === 3.35
  && C.lanterns.headY0 === 3.1 && C.lanterns.headY1 === 3.35
  && C.lanterns.headH === 0.25 && C.lanterns.shaftTopY === 3.1
  && C.lanterns.dayIntensity === 0.35 && C.lanterns.nightIntensity === 2.2);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Scheune bei (-148, -30) mit Fussabdruck hw 5,15 / hd 5,35',
  L.barn.x === -148 && L.barn.z === -30
  && L.barn.footprint.hw === 5.15 && L.barn.footprint.hd === 5.35);
check('Layout: Brueckenwaage bei (-132, -28) mit Fussabdruck hw 5,2 / hd 1,65',
  L.weighbridge.x === -132 && L.weighbridge.z === -28
  && L.weighbridge.footprint.hw === 5.2 && L.weighbridge.footprint.hd === 1.65);
check('Layout: Wiegehaus bei (-132, -32,2) mit Fussabdruck hw 2,2 / hd 1,65',
  L.weighCabin.x === -132 && L.weighCabin.z === -32.2
  && L.weighCabin.footprint.hw === 2.2 && L.weighCabin.footprint.hd === 1.65);
check('Layout: SB-Huette bei (-159, -24) mit Fussabdruck hw 1,65 / hd 1,65',
  L.selfServiceHut.x === -159 && L.selfServiceHut.z === -24
  && L.selfServiceHut.footprint.hw === 1.65 && L.selfServiceHut.footprint.hd === 1.65);
check('Layout: 4 Obstwiesen-Leuchten bei (-152,5/-143,5, -23,5), (-128, -32), (-157, -20,5)',
  L.lanterns.length === 4
  && L.lanterns.map((t) => t.id).join(',')
    === 'obstwiesen-leuchte-1,obstwiesen-leuchte-2,obstwiesen-leuchte-3,obstwiesen-leuchte-4'
  && L.lanterns.map((t) => `${t.x}/${t.z}`).join(',')
    === '-152.5/-23.5,-143.5/-23.5,-128/-32,-157/-20.5');
check('Layout: CFG-Zahlen und Layout-Zahlen sind konsistent (3/3/2/1/4)',
  C.barn.crates.count === 3 && C.selfServiceHut.crates.count === 3
  && C.selfServiceHut.crates.honeyCount === 2 && C.selfServiceHut.crates.potatoCount === 1
  && C.lanterns.count === L.lanterns.length
  && C.weighbridge.markCountPerSide * 2 === 16);

/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createFarmShopP62();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-farm-shop-p62', root.name === 'hesepe-farm-shop-p62');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 8 Kinder (Scheune, Waage, Wiegehaus, SB-Huette, 4 Leuchten)', root.children.length === 8);
check('Kinder-Reihenfolge: Scheune, Waage, Wiegehaus, SB-Huette, Leuchten 1-4',
  root.children.map((c) => c.name).join(',')
  === 'bio-hofladen-obstscheune,traktor-brueckenwaage,wiegehaeuschen,sb-honig-kartoffelhuette,obstwiesen-leuchte-1,obstwiesen-leuchte-2,obstwiesen-leuchte-3,obstwiesen-leuchte-4');
check('userData: barnCount 1 / fruitStallCount 1 / fruitCrateCount 3 / weighbridgeCount 1',
  root.userData.barnCount === 1 && root.userData.fruitStallCount === 1
  && root.userData.fruitCrateCount === 3 && root.userData.weighbridgeCount === 1);
check('userData: weighCabinCount 1 / selfServiceHutCount 1 / sbCrateCount 3 / lanternCount 4 / groupCount 8',
  root.userData.weighCabinCount === 1 && root.userData.selfServiceHutCount === 1
  && root.userData.sbCrateCount === 3 && root.userData.lanternCount === 4
  && root.userData.honeyCrateCount === 2 && root.userData.potatoCrateCount === 1
  && root.userData.groupCount === 8);
check('userData: Material-Listen je 1 geteilte Emissive-Flaeche (Schild/Fenster/Laterne)',
  root.userData.signMaterials.length === 1 && root.userData.windowMaterials.length === 1
  && root.userData.lanternMaterials.length === 1);
check('userData: Bodenhoehen-Listen fuer Leuchten (4) vorhanden',
  Array.isArray(root.userData.lanternGroundY) && root.userData.lanternGroundY.length === 4);
check('0 PointLights in der P62-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
const neededNames = [
  'farm-shop-p62-scheune-klinkersockel', 'farm-shop-p62-scheune-waende',
  'farm-shop-p62-scheune-traufbalken-sued', 'farm-shop-p62-scheune-traufbalken-nord',
  'farm-shop-p62-scheune-tor', 'farm-shop-p62-scheune-tor-sturz',
  'farm-shop-p62-scheune-tor-pfosten-west', 'farm-shop-p62-scheune-tor-pfosten-ost',
  'farm-shop-p62-scheune-torgriff',
  'farm-shop-p62-scheune-dach-sued', 'farm-shop-p62-scheune-dach-nord',
  'farm-shop-p62-scheune-dach-firstbalken',
  'farm-shop-p62-scheune-vordach', 'farm-shop-p62-scheune-vordach-kante',
  'farm-shop-p62-scheune-vordach-pfosten-west', 'farm-shop-p62-scheune-vordach-pfosten-ost',
  'farm-shop-p62-scheune-vordach-pfostenfuss-west', 'farm-shop-p62-scheune-vordach-pfostenfuss-ost',
  'farm-shop-p62-auslage-brett',
  'farm-shop-p62-scheune-schild-traeger', 'farm-shop-p62-scheune-schild-bio-hof-hesepe',
  'farm-shop-p62-waage-plattform', 'farm-shop-p62-waage-zufahrt-west',
  'farm-shop-p62-waage-zufahrt-ost',
  'farm-shop-p62-wiegehaeuschen-sockel', 'farm-shop-p62-wiegehaeuschen-waende',
  'farm-shop-p62-wiegehaeuschen-dach', 'farm-shop-p62-wiegehaeuschen-fensterrahmen',
  'farm-shop-p62-wiegehaeuschen-fenster', 'farm-shop-p62-wiegehaeuschen-fenstersteg',
  'farm-shop-p62-wiegehaeuschen-fensterbank', 'farm-shop-p62-wiegehaeuschen-tuer',
  'farm-shop-p62-wiegehaeuschen-tuergriff', 'farm-shop-p62-wiegehaeuschen-tuerstufe',
  'farm-shop-p62-sb-huette-waende', 'farm-shop-p62-sb-huette-traufbalken',
  'farm-shop-p62-sb-huette-dach-sued', 'farm-shop-p62-sb-huette-dach-nord',
  'farm-shop-p62-sb-huette-dach-firstbalken', 'farm-shop-p62-sb-auslagebrett',
  'farm-shop-p62-sb-kiste-honig-1', 'farm-shop-p62-sb-kiste-honig-2',
  'farm-shop-p62-sb-kiste-kartoffel-1', 'farm-shop-p62-sb-kasse',
  'farm-shop-p62-sb-kasse-schlitz', 'farm-shop-p62-sb-kasse-schild',
  'farm-shop-p62-sb-huette-schild-traeger', 'farm-shop-p62-sb-huette-schild-sb-honig'
];
for (const n of neededNames) check(`Mesh vorhanden: ${n}`, !!byName(root, n));
for (let bi = 0; bi < 3; bi++) {
  check(`Mesh vorhanden: scheune-torbalken-${bi}`,
    !!byName(root, `farm-shop-p62-scheune-torbalken-${bi}`));
}
for (let hi = 0; hi < 2; hi++) {
  check(`Mesh vorhanden: scheune-torbeschlag-${hi}`,
    !!byName(root, `farm-shop-p62-scheune-torbeschlag-${hi}`));
}
for (const tag of ['west-nord', 'west-sued', 'ost-nord', 'ost-sued']) {
  check(`Mesh vorhanden: auslage-bein-${tag}`,
    !!byName(root, `farm-shop-p62-auslage-bein-${tag}`));
}
for (let ci = 0; ci < 3; ci++) {
  check(`Mesh vorhanden: obstkiste-${ci}`, !!byName(root, `farm-shop-p62-obstkiste-${ci}`));
  check(`Mesh vorhanden: obstkiste-${ci}-rand`, !!byName(root, `farm-shop-p62-obstkiste-${ci}-rand`));
  for (let fi = 0; fi < 6; fi++) {
    check(`Mesh vorhanden: obst-${ci}-frucht-${fi}`,
      !!byName(root, `farm-shop-p62-obst-${ci}-frucht-${fi}`));
  }
}
for (let hi2 = 0; hi2 < 2; hi2++) {
  check(`Mesh vorhanden: scheune-schild-halter (${hi2})`,
    findAll(root, (o) => o.name === 'farm-shop-p62-scheune-schild-halter').length === 2);
  break;
}
for (const mtag of ['nord', 'sued']) {
  for (let mi = 0; mi < 8; mi++) {
    check(`Mesh vorhanden: waage-markierung-${mtag}-${mi}`,
      !!byName(root, `farm-shop-p62-waage-markierung-${mtag}-${mi}`));
  }
}
for (let bi = 0; bi < 4; bi++) {
  check(`Mesh vorhanden: waage-bolzen-${bi}`, !!byName(root, `farm-shop-p62-waage-bolzen-${bi}`));
}
for (const ctag of ['west', 'ost']) {
  check(`Mesh vorhanden: wiegehaeuschen-eckpfosten-${ctag}`,
    !!byName(root, `farm-shop-p62-wiegehaeuschen-eckpfosten-${ctag}`));
}
for (const ptag of ['west-nord', 'west-sued', 'ost-nord', 'ost-sued']) {
  check(`Mesh vorhanden: sb-huette-eckpfosten-${ptag}`,
    !!byName(root, `farm-shop-p62-sb-huette-eckpfosten-${ptag}`));
}
for (const btag of ['west', 'ost']) {
  check(`Mesh vorhanden: sb-auslage-bein-${btag}`,
    !!byName(root, `farm-shop-p62-sb-auslage-bein-${btag}`));
}
for (const tag of ['honig-1', 'honig-2', 'kartoffel-1']) {
  check(`Mesh vorhanden: sb-kiste-${tag}-latte`,
    !!byName(root, `farm-shop-p62-sb-kiste-${tag}-latte`));
}
for (const tag of ['honig-1', 'honig-2']) {
  for (let ji = 0; ji < 4; ji++) {
    check(`Mesh vorhanden: sb-honigglas-${tag}-${ji}`,
      !!byName(root, `farm-shop-p62-sb-honigglas-${tag}-${ji}`));
    check(`Mesh vorhanden: sb-honigglas-${tag}-${ji}-deckel`,
      !!byName(root, `farm-shop-p62-sb-honigglas-${tag}-${ji}-deckel`));
  }
}
for (let pi = 0; pi < 5; pi++) {
  check(`Mesh vorhanden: sb-kartoffel-${pi}`, !!byName(root, `farm-shop-p62-sb-kartoffel-${pi}`));
}
for (const def of L.lanterns) {
  for (const suffix of ['sockel', 'schaft', 'kragen', 'kopfboden', 'leuchtkopf', 'kopfkappe', 'kopfspitze']) {
    check(`Mesh vorhanden: laterne-${def.id}-${suffix}`,
      !!byName(root, `farm-shop-p62-laterne-${def.id}-${suffix}`));
  }
}
check('genau 8 Fachwerk-Stiele an der Scheune (4 je Langseite)',
  findAll(root, (o) => o.name.includes('scheune-fachwerk-')).length === 8);
check('genau 2 Traufbalken, 3 Torbalken, 2 Torbeschlaege am Scheunentor',
  findAll(root, (o) => o.name.startsWith('farm-shop-p62-scheune-traufbalken-')).length === 2
  && findAll(root, (o) => o.name.startsWith('farm-shop-p62-scheune-torbalken-')).length === 3
  && findAll(root, (o) => o.name.startsWith('farm-shop-p62-scheune-torbeschlag-')).length === 2);
check('genau 4 Auslage-Beine und 3 Obstkisten mit je 6 Fruechten',
  findAll(root, (o) => o.name.startsWith('farm-shop-p62-auslage-bein-')).length === 4
  && findAll(root, (o) => /^farm-shop-p62-obstkiste-\d$/.test(o.name)).length === 3
  && findAll(root, (o) => o.name.includes('-frucht-')).length === 18);
check('genau 16 Waage-Markierungen (8 je Seite) und 4 Bolzen',
  findAll(root, (o) => o.name.includes('-waage-markierung-')).length === 16
  && findAll(root, (o) => o.name.includes('-waage-bolzen-')).length === 4);
check('genau 1 Schild-Flaeche (Flag Sign), 1 Ablesefenster (Flag Window), 4 Leuchtkopfe (Flag LanternHead)',
  findAll(root, (o) => o.userData && o.userData.isFarmShopP62Sign === true).length === 1
  && findAll(root, (o) => o.userData && o.userData.isFarmShopP62Window === true).length === 1
  && findAll(root, (o) => o.userData && o.userData.isFarmShopP62LanternHead === true).length === 4);
check('genau 3 SB-Kisten, 8 Honigglases mit Deckeln und 5 Kartoffeln',
  findAll(root, (o) => /^farm-shop-p62-sb-kiste-(honig|kartoffel)-\d$/.test(o.name)).length === 3
  && findAll(root, (o) => /^farm-shop-p62-sb-honigglas-(honig-\d)-\d$/.test(o.name)).length === 8
  && findAll(root, (o) => o.name.includes('-deckel')).length === 8
  && findAll(root, (o) => /^farm-shop-p62-sb-kartoffel-\d$/.test(o.name)).length === 5);
check('genau 4 SB-Eckpfosten, 2 Wiegehaus-Eckpfosten und 16 Laternen-Kopfstreben',
  findAll(root, (o) => o.name.includes('sb-huette-eckpfosten-')).length === 4
  && findAll(root, (o) => o.name.includes('wiegehaeuschen-eckpfosten-')).length === 2
  && findAll(root, (o) => o.name.endsWith('-kopfstrebe')).length === 16);
/* ---------- Exakte 1:1-Hoehen: Obstscheune ---------- */
const barnGy = groundHeightAt(L.barn.x, L.barn.z);
const barnGroup = byName(root, 'bio-hofladen-obstscheune');
check('Scheune: Gruppe auf groundHeightAt, Waende 3,40 / Dach 5,20 / Tor 2,60 / Vordach 2,70 / Schild 2,85..3,25 in userData',
  near(barnGroup.position.y, barnGy) && near(barnGroup.userData.groundY, barnGy)
  && near(barnGroup.userData.wallTopY, barnGy + 3.4)
  && near(barnGroup.userData.roofTopY, barnGy + 5.2)
  && near(barnGroup.userData.gateTopY, barnGy + 2.6)
  && near(barnGroup.userData.canopyTopY, barnGy + 2.7)
  && near(barnGroup.userData.signBottomY, barnGy + 2.85)
  && near(barnGroup.userData.signTopY, barnGy + 3.25)
  && barnGroup.userData.crateCount === 3);
const barnWallsBox = worldBox(byName(root, 'farm-shop-p62-scheune-waende'));
check('Scheune: Klinker-Waende exakt 0..3,40 (9,0 x 6,0)',
  near(barnWallsBox.min.y, barnGy, 1e-3) && near(barnWallsBox.max.y - barnGy, 3.4, 1e-3)
  && near(barnWallsBox.max.x - barnWallsBox.min.x, 9.0, 1e-3)
  && near(barnWallsBox.max.z - barnWallsBox.min.z, 6.0, 1e-3)
  && byName(root, 'farm-shop-p62-scheune-waende').material.color.getHex() === C.barn.brickColor);
const barnBaseBox = worldBox(byName(root, 'farm-shop-p62-scheune-klinkersockel'));
check('Scheune: Klinker-Sockel exakt 0..0,50, laeuft 0,24 ueber die Waende',
  near(barnBaseBox.min.y, barnGy, 1e-3) && near(barnBaseBox.max.y - barnGy, 0.5, 1e-3)
  && near(barnBaseBox.max.x - barnBaseBox.min.x, 9.24, 1e-3));
const barnFachBox = worldBox(byName(root, 'farm-shop-p62-scheune-fachwerk-sued'));
check('Scheune: Fachwerk-Stiel exakt 0..3,40 im Wandband',
  near(barnFachBox.min.y, barnGy, 1e-3) && near(barnFachBox.max.y - barnGy, 3.4, 1e-3));
const barnTraufBox = worldBox(byName(root, 'farm-shop-p62-scheune-traufbalken-sued'));
check('Scheune: Traufbalken exakt 3,18..3,40 an der Wandoberkante',
  near(barnTraufBox.min.y - barnGy, 3.18, 1e-3) && near(barnTraufBox.max.y - barnGy, 3.4, 1e-3));
const gateBox = worldBox(byName(root, 'farm-shop-p62-scheune-tor'));
check('Scheune: Holztor exakt 0..2,60 (3,2 breit)',
  near(gateBox.min.y, barnGy, 1e-3) && near(gateBox.max.y - barnGy, 2.6, 1e-3)
  && near(gateBox.max.x - gateBox.min.x, 3.2, 1e-3)
  && byName(root, 'farm-shop-p62-scheune-tor').material.color.getHex() === C.barn.gateColor);
const sturzBox = worldBox(byName(root, 'farm-shop-p62-scheune-tor-sturz'));
check('Scheune: Torsturz exakt 2,60..2,78 ueber dem Tor',
  near(sturzBox.min.y - barnGy, 2.6, 1e-3) && near(sturzBox.max.y - barnGy, 2.78, 1e-3));
const torBalkenBox = worldBox(byName(root, 'farm-shop-p62-scheune-torbalken-1'));
check('Scheune: Mittelbalken exakt 1,22..1,38 auf dem Torblatt',
  near(torBalkenBox.min.y - barnGy, 1.22, 1e-3) && near(torBalkenBox.max.y - barnGy, 1.38, 1e-3)
  && torBalkenBox.max.y - barnGy < 2.6);
for (const side of ['sued', 'nord']) {
  const slabBox = worldBox(byName(root, `farm-shop-p62-scheune-dach-${side}`));
  check(`Scheune: Satteldach-Fluegel ${side} Oberkante exakt 5,20 (Firsthoehe)`,
    near(slabBox.max.y - barnGy, 5.2, 1e-3) && slabBox.min.y - barnGy > 3.2);
}
const barnRidgeBox = worldBox(byName(root, 'farm-shop-p62-scheune-dach-firstbalken'));
check('Scheune: Firstbalken exakt 5,08..5,20 (Oberkante 5,20)',
  near(barnRidgeBox.min.y - barnGy, 5.08, 1e-3) && near(barnRidgeBox.max.y - barnGy, 5.2, 1e-3));
const canopyBox = worldBox(byName(root, 'farm-shop-p62-scheune-vordach'));
check('Scheune: Vordach exakt 2,58..2,70 (7,0 breit, 2,2 tief vor der Suedwand)',
  near(canopyBox.min.y - barnGy, 2.58, 1e-3) && near(canopyBox.max.y - barnGy, 2.7, 1e-3)
  && near(canopyBox.max.x - canopyBox.min.x, 7.0, 1e-3)
  && near(canopyBox.max.z - canopyBox.min.z, 2.2, 1e-3)
  && near(canopyBox.min.z, L.barn.z + C.barn.wallD / 2, 1e-3));
const canopyEdgeBox = worldBox(byName(root, 'farm-shop-p62-scheune-vordach-kante'));
check('Scheune: Vordach-Kante exakt 2,44..2,58 unter der Platte',
  near(canopyEdgeBox.min.y - barnGy, 2.44, 1e-3) && near(canopyEdgeBox.max.y - barnGy, 2.58, 1e-3));
for (const ptag of ['west', 'ost']) {
  const cpBox = worldBox(byName(root, `farm-shop-p62-scheune-vordach-pfosten-${ptag}`));
  check(`Scheune: Vordach-Pfosten ${ptag} exakt 0..2,58`,
    near(cpBox.min.y, barnGy, 1e-3) && near(cpBox.max.y - barnGy, 2.58, 1e-3));
  const cfBox = worldBox(byName(root, `farm-shop-p62-scheune-vordach-pfostenfuss-${ptag}`));
  check(`Scheune: Vordach-Pfostenfuss ${ptag} exakt 0..0,16 (Stein)`,
    near(cfBox.min.y, barnGy, 1e-3) && near(cfBox.max.y - barnGy, 0.16, 1e-3));
}
const auslageBrettBox = worldBox(byName(root, 'farm-shop-p62-auslage-brett'));
check('Auslage: Brett exakt 0,82..0,90 (Oberkante 0,90, 6,0 breit) unter dem Vordach',
  near(auslageBrettBox.min.y - barnGy, 0.82, 1e-3)
  && near(auslageBrettBox.max.y - barnGy, 0.9, 1e-3)
  && near(auslageBrettBox.max.x - auslageBrettBox.min.x, 6.0, 1e-3)
  && auslageBrettBox.max.z > L.barn.z + C.barn.wallD / 2
  && auslageBrettBox.max.y - barnGy < C.barn.canopy.bottomY);
const auslageGroup = byName(root, 'obstkisten-auslage');
check('Auslage: Gruppe auf groundHeightAt, Brett-Oberkante 0,90 in userData',
  near(auslageGroup.userData.groundY, barnGy)
  && near(auslageGroup.userData.topY, barnGy + 0.9)
  && auslageGroup.userData.crateCount === 3);
const obst0Box = worldBox(byName(root, 'farm-shop-p62-obstkiste-0'));
check('Auslage: Obstkiste 0 exakt 0,90..1,24 auf dem Brett',
  near(obst0Box.min.y - barnGy, 0.9, 1e-3) && near(obst0Box.max.y - barnGy, 1.24, 1e-3)
  && near(obst0Box.max.x - obst0Box.min.x, 1.1, 1e-3));
const obstRandBox = worldBox(byName(root, 'farm-shop-p62-obstkiste-2-rand'));
check('Auslage: Kistenrand 2 Oberkante exakt 1,24, nicht hoeher als die Kiste',
  near(obstRandBox.max.y - barnGy, 1.24, 1e-3) && near(obstRandBox.min.y - barnGy, 1.18, 1e-3));
const obst1Box = worldBox(byName(root, 'farm-shop-p62-obstkiste-1'));
check('Auslage: Obstkiste 1 exakt 0,90..1,24 (Mitte der Auslage)',
  near(obst1Box.min.y - barnGy, 0.9, 1e-3) && near(obst1Box.max.y - barnGy, 1.24, 1e-3)
  && near((obst1Box.min.x + obst1Box.max.x) / 2, L.barn.x, 1e-3));
const fruchtBox = worldBox(byName(root, 'farm-shop-p62-obst-0-frucht-0'));
check('Auslage: Frucht 0 Durchmesser 0,23, Unterkante 1,185 in der Kiste',
  near(fruchtBox.max.y - fruchtBox.min.y, 0.23, 1e-3)
  && near(fruchtBox.min.y - barnGy, 1.185, 1e-3)
  && near(fruchtBox.max.y - barnGy, 1.415, 1e-3));
for (let ci = 0; ci < 3; ci++) {
  check(`Auslage: Frucht-Farbe Kiste ${ci} folgt CFG fruitColors`,
    byName(root, `farm-shop-p62-obst-${ci}-frucht-0`).material.color.getHex()
      === C.barn.fruitColors[ci]);
}
const barnSignBox = worldBox(byName(root, 'farm-shop-p62-scheune-schild-bio-hof-hesepe'));
check('Scheune: Hofladen-Schild BIO-HOF HESEPE exakt 2,85..3,25 (Mitte 3,05, 4,6 breit)',
  near(barnSignBox.min.y - barnGy, 2.85, 1e-3) && near(barnSignBox.max.y - barnGy, 3.25, 1e-3)
  && near((barnSignBox.min.y + barnSignBox.max.y) / 2 - barnGy, 3.05, 1e-3)
  && near(barnSignBox.max.x - barnSignBox.min.x, 4.6, 1e-3));
const barnSignCarrierBox = worldBox(byName(root, 'farm-shop-p62-scheune-schild-traeger'));
check('Scheune: Schild-Traeger exakt 2,85..3,25 hinter der Flaeche',
  near(barnSignCarrierBox.min.y - barnGy, 2.85, 1e-3)
  && near(barnSignCarrierBox.max.y - barnGy, 3.25, 1e-3)
  && barnSignCarrierBox.max.z < barnSignBox.max.z + 0.001);
const barnWholeBox = worldBox(barnGroup);
check('Scheune: Gesamt-AABB exakt Boden..5,20 (Dach-First)',
  near(barnWholeBox.min.y, barnGy, 1e-3) && near(barnWholeBox.max.y - barnGy, 5.2, 1e-3));
/* ---------- Exakte 1:1-Hoehen: Brueckenwaage & Wiegehaus ---------- */
const weighGy = groundHeightAt(L.weighbridge.x, L.weighbridge.z);
const weighGroup = byName(root, 'traktor-brueckenwaage');
check('Waage: Gruppe auf groundHeightAt, Plattform 0,12 / Markierung 0,14 in userData',
  near(weighGroup.position.y, weighGy) && near(weighGroup.userData.groundY, weighGy)
  && near(weighGroup.userData.platformTopY, weighGy + 0.12)
  && near(weighGroup.userData.markTopY, weighGy + 0.14)
  && weighGroup.userData.platformLen === 7.5 && weighGroup.userData.platformW === 3.2
  && weighGroup.userData.markCount === 16);
const platformBox = worldBox(byName(root, 'farm-shop-p62-waage-plattform'));
check('Waage: Stahlplattform exakt 0..0,12 (7,5 x 3,2)',
  near(platformBox.min.y, weighGy, 1e-3) && near(platformBox.max.y - weighGy, 0.12, 1e-3)
  && near(platformBox.max.x - platformBox.min.x, 7.5, 1e-3)
  && near(platformBox.max.z - platformBox.min.z, 3.2, 1e-3)
  && byName(root, 'farm-shop-p62-waage-plattform').material.color.getHex() === C.weighbridge.steelColor);
for (const ptag of ['west', 'ost']) {
  const plateBox = worldBox(byName(root, `farm-shop-p62-waage-zufahrt-${ptag}`));
  check(`Waage: Zufahrtsplatte ${ptag} exakt 0..0,12 (1,4 lang, buendig zur Plattform)`,
    near(plateBox.min.y, weighGy, 1e-3) && near(plateBox.max.y - weighGy, 0.12, 1e-3)
    && near(plateBox.max.x - plateBox.min.x, 1.4, 1e-3)
    && near(plateBox.max.z - plateBox.min.z, 3.2, 1e-3));
}
const mark0Box = worldBox(byName(root, 'farm-shop-p62-waage-markierung-sued-0'));
check('Waage: Markierung sued-0 exakt 0,12..0,14 (gelb, 0,92 lang, an der Kante)',
  near(mark0Box.min.y - weighGy, 0.12, 1e-3) && near(mark0Box.max.y - weighGy, 0.14, 1e-3)
  && near(mark0Box.max.x - mark0Box.min.x, 0.92, 1e-3)
  && near(mark0Box.max.z, L.weighbridge.z + 1.6, 1e-3)
  && byName(root, 'farm-shop-p62-waage-markierung-sued-0').material.color.getHex()
    === C.weighbridge.yellowColor);
const mark1Box = worldBox(byName(root, 'farm-shop-p62-waage-markierung-sued-1'));
check('Waage: Markierung sued-1 exakt 0,12..0,14 (schwarz, Wechsel der Randmarkierung)',
  near(mark1Box.min.y - weighGy, 0.12, 1e-3) && near(mark1Box.max.y - weighGy, 0.14, 1e-3)
  && byName(root, 'farm-shop-p62-waage-markierung-sued-1').material.color.getHex()
    === C.weighbridge.blackColor
  && mark1Box.min.x > mark0Box.max.x);
const markNordBox = worldBox(byName(root, 'farm-shop-p62-waage-markierung-nord-7'));
check('Waage: Markierung nord-7 exakt 0,12..0,14 an der Nordkante (schwarz)',
  near(markNordBox.min.y - weighGy, 0.12, 1e-3) && near(markNordBox.max.y - weighGy, 0.14, 1e-3)
  && near(markNordBox.min.z, L.weighbridge.z - 1.6, 1e-3)
  && byName(root, 'farm-shop-p62-waage-markierung-nord-7').material.color.getHex()
    === C.weighbridge.blackColor);
const boltBox = worldBox(byName(root, 'farm-shop-p62-waage-bolzen-0'));
check('Waage: Bolzen 0 exakt 0,12..0,18 auf der Plattform',
  near(boltBox.min.y - weighGy, 0.12, 1e-3) && near(boltBox.max.y - weighGy, 0.18, 1e-3));
const weighWholeBox = worldBox(weighGroup);
check('Waage: Gesamt-AABB exakt Boden..0,18 (Bolzen-Oberkante), Plattform 0,12 darunter',
  near(weighWholeBox.min.y, weighGy, 1e-3) && near(weighWholeBox.max.y - weighGy, 0.18, 1e-3)
  && C.weighbridge.platformTopY < C.weighbridge.markTopY);
const cabinGy = groundHeightAt(L.weighCabin.x, L.weighCabin.z);
const cabinGroup = byName(root, 'wiegehaeuschen');
check('Wiegehaus: Gruppe auf groundHeightAt, Waende 2,85 / Dach 3,15 / Fenster 1,10..1,95 in userData',
  near(cabinGroup.position.y, cabinGy) && near(cabinGroup.userData.groundY, cabinGy)
  && near(cabinGroup.userData.wallTopY, cabinGy + 2.85)
  && near(cabinGroup.userData.roofTopY, cabinGy + 3.15)
  && near(cabinGroup.userData.windowBottomY, cabinGy + 1.1)
  && near(cabinGroup.userData.windowTopY, cabinGy + 1.95));
const cabinWallsBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-waende'));
check('Wiegehaus: Klinker-Waende exakt 0..2,85 (3,2 x 2,6)',
  near(cabinWallsBox.min.y, cabinGy, 1e-3) && near(cabinWallsBox.max.y - cabinGy, 2.85, 1e-3)
  && near(cabinWallsBox.max.x - cabinWallsBox.min.x, 3.2, 1e-3)
  && near(cabinWallsBox.max.z - cabinWallsBox.min.z, 2.6, 1e-3)
  && byName(root, 'farm-shop-p62-wiegehaeuschen-waende').material.color.getHex()
    === C.weighCabin.brickColor);
const cabinBaseBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-sockel'));
check('Wiegehaus: Sockel exakt 0..0,30, laeuft 0,20 ueber die Waende',
  near(cabinBaseBox.min.y, cabinGy, 1e-3) && near(cabinBaseBox.max.y - cabinGy, 0.3, 1e-3)
  && near(cabinBaseBox.max.x - cabinBaseBox.min.x, 3.4, 1e-3));
const cabinFachBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-eckpfosten-west'));
check('Wiegehaus: Eckpfosten exakt 0..2,85 an der Suedwand',
  near(cabinFachBox.min.y, cabinGy, 1e-3) && near(cabinFachBox.max.y - cabinGy, 2.85, 1e-3));
const cabinRoofBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-dach'));
check('Wiegehaus: Pultdach Oberkante exakt 3,15 (Suedseite hoch), Unterkante ueber den Waenden',
  near(cabinRoofBox.max.y - cabinGy, 3.15, 1e-3) && cabinRoofBox.min.y - cabinGy > 2.7
  && near(cabinRoofBox.max.x - cabinRoofBox.min.x, 3.8, 1e-3));
const winFrameBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-fensterrahmen'));
check('Wiegehaus: Fensterrahmen exakt 1,02..2,03 umschliesst das Ablesefenster',
  near(winFrameBox.min.y - cabinGy, 1.02, 1e-3) && near(winFrameBox.max.y - cabinGy, 2.03, 1e-3));
const winGlassBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-fenster'));
check('Wiegehaus: warmes Ablesefenster exakt 1,10..1,95 (Mitte 1,525, 1,6 breit)',
  near(winGlassBox.min.y - cabinGy, 1.1, 1e-3) && near(winGlassBox.max.y - cabinGy, 1.95, 1e-3)
  && near((winGlassBox.min.y + winGlassBox.max.y) / 2 - cabinGy, 1.525, 1e-3)
  && near(winGlassBox.max.x - winGlassBox.min.x, 1.6, 1e-3));
const winStegBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-fenstersteg'));
check('Wiegehaus: Fenstersteg exakt 1,10..1,95 in der Fenstermitte',
  near(winStegBox.min.y - cabinGy, 1.1, 1e-3) && near(winStegBox.max.y - cabinGy, 1.95, 1e-3));
const winBankBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-fensterbank'));
check('Wiegehaus: Fensterbank exakt 0,95..1,02 unter dem Fenster',
  near(winBankBox.min.y - cabinGy, 0.95, 1e-3) && near(winBankBox.max.y - cabinGy, 1.02, 1e-3));
const cabinDoorBox = worldBox(byName(root, 'farm-shop-p62-wiegehaeuschen-tuer'));
check('Wiegehaus: Tuer exakt 0..2,10 (0,95 breit) in der Ostwand',
  near(cabinDoorBox.min.y, cabinGy, 1e-3) && near(cabinDoorBox.max.y - cabinGy, 2.1, 1e-3)
  && near(cabinDoorBox.max.z - cabinDoorBox.min.z, 0.95, 1e-3));
const cabinWholeBox = worldBox(cabinGroup);
check('Wiegehaus: Gesamt-AABB exakt Boden..3,15 (Pultdach-Oberkante)',
  near(cabinWholeBox.min.y, cabinGy, 1e-3) && near(cabinWholeBox.max.y - cabinGy, 3.15, 1e-3));
/* ---------- Exakte 1:1-Hoehen: SB-Huette ---------- */
const hutGy = groundHeightAt(L.selfServiceHut.x, L.selfServiceHut.z);
const hutGroup = byName(root, 'sb-honig-kartoffelhuette');
check('SB-Huette: Gruppe auf groundHeightAt, Waende 2,25 / Dach 2,65 / Brett 0,92 / Kasse 1,27 in userData',
  near(hutGroup.position.y, hutGy) && near(hutGroup.userData.groundY, hutGy)
  && near(hutGroup.userData.wallTopY, hutGy + 2.25)
  && near(hutGroup.userData.roofTopY, hutGy + 2.65)
  && near(hutGroup.userData.boardTopY, hutGy + 0.92)
  && near(hutGroup.userData.cashTopY, hutGy + 1.27)
  && hutGroup.userData.crateCount === 3 && hutGroup.userData.honeyCrateCount === 2
  && hutGroup.userData.potatoCrateCount === 1);
const hutWallsBox = worldBox(byName(root, 'farm-shop-p62-sb-huette-waende'));
check('SB-Huette: Holz-Waende exakt 0..2,25 (2,6 x 2,0)',
  near(hutWallsBox.min.y, hutGy, 1e-3) && near(hutWallsBox.max.y - hutGy, 2.25, 1e-3)
  && near(hutWallsBox.max.x - hutWallsBox.min.x, 2.6, 1e-3)
  && near(hutWallsBox.max.z - hutWallsBox.min.z, 2.0, 1e-3)
  && byName(root, 'farm-shop-p62-sb-huette-waende').material.color.getHex() === C.selfServiceHut.woodColor);
const hutPfostenBox = worldBox(byName(root, 'farm-shop-p62-sb-huette-eckpfosten-west-sued'));
check('SB-Huette: Eckpfosten exakt 0..2,25',
  near(hutPfostenBox.min.y, hutGy, 1e-3) && near(hutPfostenBox.max.y - hutGy, 2.25, 1e-3));
const hutTraufBox = worldBox(byName(root, 'farm-shop-p62-sb-huette-traufbalken'));
check('SB-Huette: Traufbalken exakt 2,07..2,25 an der Suedwand',
  near(hutTraufBox.min.y - hutGy, 2.07, 1e-3) && near(hutTraufBox.max.y - hutGy, 2.25, 1e-3));
for (const side of ['sued', 'nord']) {
  const hutSlabBox = worldBox(byName(root, `farm-shop-p62-sb-huette-dach-${side}`));
  check(`SB-Huette: Satteldach-Fluegel ${side} Oberkante exakt 2,65 (Firsthoehe)`,
    near(hutSlabBox.max.y - hutGy, 2.65, 1e-3) && hutSlabBox.min.y - hutGy > 2.0);
}
const hutRidgeBox = worldBox(byName(root, 'farm-shop-p62-sb-huette-dach-firstbalken'));
check('SB-Huette: Firstbalken exakt 2,53..2,65 (Oberkante 2,65)',
  near(hutRidgeBox.min.y - hutGy, 2.53, 1e-3) && near(hutRidgeBox.max.y - hutGy, 2.65, 1e-3));
const boardBox = worldBox(byName(root, 'farm-shop-p62-sb-auslagebrett'));
check('SB-Huette: Auslagebrett exakt 0,84..0,92 (Oberkante 0,92, 2,2 breit, vor der Suedwand)',
  near(boardBox.min.y - hutGy, 0.84, 1e-3) && near(boardBox.max.y - hutGy, 0.92, 1e-3)
  && near(boardBox.max.x - boardBox.min.x, 2.2, 1e-3)
  && near(boardBox.min.z, L.selfServiceHut.z + C.selfServiceHut.wallD / 2, 1e-3));
const boardGroup = byName(root, 'sb-auslagebrett');
check('SB-Huette: Auslage-Gruppe auf groundHeightAt, Brett-Oberkante 0,92 in userData',
  near(boardGroup.userData.groundY, hutGy)
  && near(boardGroup.userData.topY, hutGy + 0.92)
  && boardGroup.userData.crateCount === 3);
const boardLegBox = worldBox(byName(root, 'farm-shop-p62-sb-auslage-bein-west'));
check('SB-Huette: Auslage-Bein exakt 0..0,84 unter dem Brett',
  near(boardLegBox.min.y, hutGy, 1e-3) && near(boardLegBox.max.y - hutGy, 0.84, 1e-3));
const sbHonigBox = worldBox(byName(root, 'farm-shop-p62-sb-kiste-honig-1'));
check('SB-Huette: Honigkiste 1 exakt 0,92..1,14 auf dem Brett',
  near(sbHonigBox.min.y - hutGy, 0.92, 1e-3) && near(sbHonigBox.max.y - hutGy, 1.14, 1e-3)
  && near(sbHonigBox.max.x - sbHonigBox.min.x, 0.55, 1e-3));
const sbKartoffelBox = worldBox(byName(root, 'farm-shop-p62-sb-kiste-kartoffel-1'));
check('SB-Huette: Kartoffelkiste exakt 0,92..1,14 auf dem Brett',
  near(sbKartoffelBox.min.y - hutGy, 0.92, 1e-3) && near(sbKartoffelBox.max.y - hutGy, 1.14, 1e-3));
const sbLatteBox = worldBox(byName(root, 'farm-shop-p62-sb-kiste-honig-1-latte'));
check('SB-Huette: Kistenlatte exakt 1,045..1,115 an der Kistenfront',
  near(sbLatteBox.min.y - hutGy, 1.045, 1e-3) && near(sbLatteBox.max.y - hutGy, 1.115, 1e-3));
const jarBox = worldBox(byName(root, 'farm-shop-p62-sb-honigglas-honig-1-0'));
check('SB-Huette: Honigglas 0 exakt 1,14..1,30 in der Honigkiste (Bernstein)',
  near(jarBox.min.y - hutGy, 1.14, 1e-3) && near(jarBox.max.y - hutGy, 1.3, 1e-3)
  && byName(root, 'farm-shop-p62-sb-honigglas-honig-1-0').material.color.getHex()
    === C.selfServiceHut.honeyColor);
const jarLidBox = worldBox(byName(root, 'farm-shop-p62-sb-honigglas-honig-2-3-deckel'));
check('SB-Huette: Honigglas-Deckel exakt 1,30..1,33 auf dem letzten Glas',
  near(jarLidBox.min.y - hutGy, 1.3, 1e-3) && near(jarLidBox.max.y - hutGy, 1.33, 1e-3));
const kartoffelBox = worldBox(byName(root, 'farm-shop-p62-sb-kartoffel-0'));
check('SB-Huette: Kartoffel 0 Durchmesser 0,17, Unterkante 1,115 in der Kiste',
  near(kartoffelBox.max.y - kartoffelBox.min.y, 0.17, 1e-3)
  && near(kartoffelBox.min.y - hutGy, 1.115, 1e-3)
  && near(kartoffelBox.max.y - hutGy, 1.285, 1e-3));
const cashBox = worldBox(byName(root, 'farm-shop-p62-sb-kasse'));
check('SB-Huette: Rote Kasse exakt 0,92..1,27 auf dem Brett (0,45 breit)',
  near(cashBox.min.y - hutGy, 0.92, 1e-3) && near(cashBox.max.y - hutGy, 1.27, 1e-3)
  && near(cashBox.max.x - cashBox.min.x, 0.45, 1e-3)
  && byName(root, 'farm-shop-p62-sb-kasse').material.color.getHex() === C.selfServiceHut.cashBox.color);
const cashSlotBox = worldBox(byName(root, 'farm-shop-p62-sb-kasse-schlitz'));
check('SB-Huette: Kassenschlitz exakt 1,27..1,295 auf der Kasse',
  near(cashSlotBox.min.y - hutGy, 1.27, 1e-3) && near(cashSlotBox.max.y - hutGy, 1.295, 1e-3));
const hutSignBox = worldBox(byName(root, 'farm-shop-p62-sb-huette-schild-sb-honig'));
check('SB-Huette: SB-Schild exakt 1,55..1,90 (Mitte 1,725) an der Suedwand',
  near(hutSignBox.min.y - hutGy, 1.55, 1e-3) && near(hutSignBox.max.y - hutGy, 1.9, 1e-3)
  && near((hutSignBox.min.y + hutSignBox.max.y) / 2 - hutGy, 1.725, 1e-3));
const hutWholeBox = worldBox(hutGroup);
check('SB-Huette: Gesamt-AABB exakt Boden..2,65 (Dach-First)',
  near(hutWholeBox.min.y, hutGy, 1e-3) && near(hutWholeBox.max.y - hutGy, 2.65, 1e-3));
/* ---------- Exakte 1:1-Hoehen: Obstwiesen-Leuchten ---------- */
for (const def of L.lanterns) {
  const gy = groundHeightAt(def.x, def.z);
  const lg = byName(root, def.id);
  check(`Leuchte ${def.id}: Gruppe auf groundHeightAt, 3,35 / Kopf 3,10..3,35 in userData`,
    near(lg.position.y, gy) && near(lg.userData.groundY, gy)
    && near(lg.userData.topY, gy + 3.35)
    && near(lg.userData.headBottomY, gy + 3.1)
    && near(lg.userData.headTopY, gy + 3.35));
  const baseBox = worldBox(byName(root, `farm-shop-p62-laterne-${def.id}-sockel`));
  check(`Leuchte ${def.id}: Sockel exakt 0..0,25 (0,5 x 0,5)`,
    near(baseBox.min.y, gy, 1e-3) && near(baseBox.max.y - gy, 0.25, 1e-3)
    && near(baseBox.max.x - baseBox.min.x, 0.5, 1e-3));
  const shaftBox = worldBox(byName(root, `farm-shop-p62-laterne-${def.id}-schaft`));
  check(`Leuchte ${def.id}: Schaft exakt 0,25..3,10`,
    near(shaftBox.min.y - gy, 0.25, 1e-3) && near(shaftBox.max.y - gy, 3.1, 1e-3));
  const collarBox = worldBox(byName(root, `farm-shop-p62-laterne-${def.id}-kragen`));
  check(`Leuchte ${def.id}: Kragen exakt 3,02..3,10`,
    near(collarBox.min.y - gy, 3.02, 1e-3) && near(collarBox.max.y - gy, 3.1, 1e-3));
  const glassBox = worldBox(byName(root, `farm-shop-p62-laterne-${def.id}-leuchtkopf`));
  check(`Leuchte ${def.id}: warmer Lampenschirm exakt 3,10..3,35`,
    near(glassBox.min.y - gy, 3.1, 1e-3) && near(glassBox.max.y - gy, 3.35, 1e-3)
    && byName(root, `farm-shop-p62-laterne-${def.id}-leuchtkopf`).material.color.getHex()
      === C.lanterns.glassColor);
  const headBox = worldBox(byName(root, `leuchtkopf-${def.id}`));
  check(`Leuchte ${def.id}: Leuchtkopf-Gruppe exakt 3,10..3,35`,
    near(headBox.min.y - gy, 3.1, 1e-3) && near(headBox.max.y - gy, 3.35, 1e-3));
  const capBox = worldBox(byName(root, `farm-shop-p62-laterne-${def.id}-kopfkappe`));
  check(`Leuchte ${def.id}: Kopfkappe Oberkante exakt 3,35`,
    near(capBox.max.y - gy, 3.35, 1e-3) && near(capBox.min.y - gy, 3.25, 1e-3));
  const wholeBox = worldBox(lg);
  check(`Leuchte ${def.id}: Gesamt-AABB exakt Boden..3,35`,
    near(wholeBox.min.y, gy, 1e-3) && near(wholeBox.max.y - gy, 3.35, 1e-3));
}
/* ---------- Tag/Nacht-Glow & Fenster-Flackern ---------- */
const windowFlickerAt = (e) => C.weighCabin.window.flickerAmp * Math.sin(e * 9.3 + 0.4);
check('Regel Glow: 12:00 Tag 0,35 / 22:00 Nacht 2,2',
  farmShopP62GlowAt(12) === 0.35 && farmShopP62GlowAt(22) === 2.2);
check('Regel Glow: 18:59 Tag / 19:00 Nacht / 05:59 Nacht / 06:00 Tag',
  farmShopP62GlowAt(18.99) === 0.35 && farmShopP62GlowAt(19) === 2.2
  && farmShopP62GlowAt(5.99) === 2.2 && farmShopP62GlowAt(6) === 0.35);
check('Regel Glow: 00:00 Nacht, NaN/undefined faellt auf Tag 0,35, 36:00 = 12:00 Tag, -1 = 23:00 Nacht',
  farmShopP62GlowAt(0) === 2.2 && farmShopP62GlowAt(NaN) === 0.35
  && farmShopP62GlowAt(undefined) === 0.35 && farmShopP62GlowAt(36) === 0.35
  && farmShopP62GlowAt(-1) === 2.2);
check('CFG Glow einheitlich: Schild/Fenster/Laterne je Tag 0,35 / Nacht 2,2',
  C.barn.sign.dayIntensity === 0.35 && C.weighCabin.window.dayIntensity === 0.35
  && C.lanterns.dayIntensity === 0.35 && C.barn.sign.nightIntensity === 2.2
  && C.weighCabin.window.nightIntensity === 2.2 && C.lanterns.nightIntensity === 2.2);
const updDay = updateFarmShopP62(root, 12, 0);
check('Update Tag (elapsed 0): 1 Schild / 1 Fenster / 4 Laternenkoepfe',
  updDay.signFaces === 1 && updDay.windowFaces === 1 && updDay.lanternHeads === 4);
check('Update Tag: Glow 0,35, Fenster 0,35 plus Flacker-Phase bei 0 s',
  updDay.glowIntensity === 0.35 && near(updDay.windowFlicker, windowFlickerAt(0), 1e-12)
  && near(updDay.windowIntensity, 0.35 + windowFlickerAt(0), 1e-12));
check('Update Tag: Materialien exakt gesetzt (Schild/Laterne 0,35, Fenster mit Flackern)',
  root.userData.signMaterials.every((m) => m.emissiveIntensity === 0.35)
  && root.userData.lanternMaterials.every((m) => m.emissiveIntensity === 0.35)
  && root.userData.windowMaterials.every(
    (m) => near(m.emissiveIntensity, 0.35 + windowFlickerAt(0), 1e-12)));
const updNight = updateFarmShopP62(root, 22, 0.5);
check('Update Nacht: Glow 2,2, Fenster 2,2 plus Flackern bei elapsed 0,5',
  updNight.glowIntensity === 2.2
  && near(updNight.windowFlicker, windowFlickerAt(0.5), 1e-12)
  && near(updNight.windowIntensity, 2.2 + windowFlickerAt(0.5), 1e-12)
  && root.userData.signMaterials.every((m) => m.emissiveIntensity === 2.2)
  && root.userData.lanternMaterials.every((m) => m.emissiveIntensity === 2.2)
  && root.userData.windowMaterials.every(
    (m) => near(m.emissiveIntensity, 2.2 + windowFlickerAt(0.5), 1e-12)));
const updFlickerA = updateFarmShopP62(root, 12, 1.7);
const updFlickerB = updateFarmShopP62(root, 12, 1.7);
check('Update Flackern ist deterministisch (gleiche Zeit, gleiche Intensitaeten)',
  updFlickerA.windowIntensity === updFlickerB.windowIntensity
  && updFlickerA.windowIntensity !== updDay.windowIntensity
  && updFlickerA.glowIntensity === updDay.glowIntensity);
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateFarmShopP62(root, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, alle Intensitaeten endlich (Rule 12:00 / 0 s)',
  !updNaNThrew && updNaN.glowIntensity === 0.35
  && near(updNaN.windowIntensity, 0.35 + windowFlickerAt(0), 1e-12)
  && [updNaN.glowIntensity, updNaN.windowIntensity, updNaN.windowFlicker].every(Number.isFinite));
const updNull = updateFarmShopP62(null, 22, 0.5);
check('Update ohne Baum: Zaehler 0, Nacht-Regeln (2,2 / Fenster-Pegel) trotzdem zurueckgegeben',
  updNull.signFaces === 0 && updNull.windowFaces === 0 && updNull.lanternHeads === 0
  && updNull.glowIntensity === 2.2
  && near(updNull.windowIntensity, 2.2 + windowFlickerAt(0.5), 1e-12));
const updUndef = updateFarmShopP62(undefined, undefined, undefined);
check('Update undefined: NaN-sicher ohne Wurf, Tag 0,35',
  updUndef.signFaces === 0 && updUndef.windowFaces === 0
  && updUndef.glowIntensity === 0.35
  && near(updUndef.windowIntensity, 0.35 + windowFlickerAt(0), 1e-12));

/* ---------- Disjunktheit: Fahrbahnen, Haeuser, Baeume, Felder ---------- */
const roads = [];
for (const r of HESEPE_ROADS) roads.push({ id: r.id, x0: r.x0, z0: r.z0, x1: r.x1, z1: r.z1, hw: r.width / 2 });
for (const st of RESIDENTIAL_STREETS) {
  if (st.id.startsWith('reh') || st.id.startsWith('ort-') || st.id === 'bahnhofstr') {
    roads.push({ id: st.id, x0: st.x0, z0: st.z0, x1: st.x1, z1: st.z1, hw: 3.5 });
  }
}
for (const ear of HESEPE_EARS) for (const lk of ear.links) roads.push({ id: `ear-${ear.id}`, x0: lk.x0, z0: lk.z0, x1: lk.x1, z1: lk.z1, hw: 3.5 });
const rectItems = [
  ['Obstscheune', rectOf(L.barn.x, L.barn.z, L.barn.footprint.hw, L.barn.footprint.hd)],
  ['Brueckenwaage', rectOf(L.weighbridge.x, L.weighbridge.z, L.weighbridge.footprint.hw, L.weighbridge.footprint.hd)],
  ['Wiegehaus', rectOf(L.weighCabin.x, L.weighCabin.z, L.weighCabin.footprint.hw, L.weighCabin.footprint.hd)],
  ['SB-Huette', rectOf(L.selfServiceHut.x, L.selfServiceHut.z, L.selfServiceHut.footprint.hw, L.selfServiceHut.footprint.hd)],
  ...L.lanterns.map((t) => [`Obstwiesen-Leuchte ${t.id}`, rectOf(t.x, t.z, t.footprint.hw, t.footprint.hd)])
];
function minRoadEdge(r) {
  let m = Infinity;
  for (const rd of roads) m = Math.min(m, rectSegDist(r, rd) - rd.hw);
  return m;
}
for (const [label, r] of rectItems) {
  check(`Fahrbahnen frei: ${label} >= 4,5 m ab jeder Fahrbahn-Mittellinie (Kante)`,
    rectItems.length > 0 && roads.every((rd) => rectSegDist(r, rd) >= C.clearance.minRoadClearM)
    && minRoadEdge(r) >= 0.2);
}
for (const [label, def] of [
  ['Obstscheune', L.barn], ['Brueckenwaage', L.weighbridge],
  ['Wiegehaus', L.weighCabin], ['SB-Huette', L.selfServiceHut],
  ...L.lanterns.map((t) => [`Obstwiesen-Leuchte ${t.id}`, t])
]) {
  let minCentre = Infinity;
  for (const rd of roads) minCentre = Math.min(minCentre, distToSegment(def.x, def.z, rd.x0, rd.z0, rd.x1, rd.z1));
  check(`${label}: Mitte >= 4,5 m zu JEDER Fahrbahnmitte (Ist ${minCentre.toFixed(1)} m)`,
    minCentre >= C.clearance.minRoadClearM);
}
const houses = generateHouses();
const trees = generateTrees(houses);
const fields = generateFields();
check('Welt-Bestand unveraendert: 280 Haeuser / 790 Baeume',
  houses.length === 280 && trees.length === 790);
function houseRect(h) {
  const rot = Math.abs(Math.sin(h.ry)) > 0.7;
  const hw = (rot ? 4.05 : 5.05) * h.s;
  const hd = (rot ? 5.05 : 4.05) * h.s;
  return rectOf(h.x, h.z, hw, hd);
}
const houseRects = houses.map(houseRect);
for (const [label, r] of rectItems) {
  check(`Haeuser frei: ${label} ueberlappt kein Wohnhaus`,
    houseRects.every((hr) => rectsDisjoint(r, hr)));
}
check('Baeume frei: kein Stamm im Umkreis der P62-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P62-Fussabdruck auf einem Acker',
  rectItems.every(([, r]) => fields.every((f) => rectsDisjoint(r, rectOf(f.x, f.z, f.w / 2, f.d / 2)))));
/* ---------- Disjunktheit: Bestands-Pfeiler P19 bis P59 ---------- */
const pillarPoints = [];
for (const layout of [
  STREETLIFE_P19_LAYOUT, RURAL_FARM_P20_LAYOUT, CANAL_BIERGARTEN_P22_LAYOUT,
  SPORT_FEUERWEHR_P23_LAYOUT, PARK_KIOSKS_P24_LAYOUT, WINDMILL_MILL_P25_LAYOUT,
  KLEINGAERTEN_P26_LAYOUT, COMMERCIAL_HUB_P27_LAYOUT, SOUNDWALL_CHAPEL_P28_LAYOUT,
  CAMPUS_GATE_P29_LAYOUT, CANAL_LOCK_P30_LAYOUT, UPPER_FACADES_P31_LAYOUT,
  HALL_ARCH_P32_LAYOUT, VILLAGE_CRAFTS_P33_LAYOUT, BAHNHOF_P34_LAYOUT,
  GANTRY_POND_P35_LAYOUT, VILLAGE_CORE_P36_LAYOUT, SCHOOLYARD_P38_LAYOUT,
  MAIBAUM_P43_LAYOUT, TRAFOTURM_P44_LAYOUT, RADIO_MAST_P45_LAYOUT,
  BUECHERZELLE_P46_LAYOUT, TRADE_TOTEMS_P47_LAYOUT, WELLHOUSE_P49_LAYOUT,
  MILESTONE_P50_LAYOUT, CHURCH_ARCH_P51_LAYOUT, WATCHTOWER_P52_LAYOUT,
  WOCHENMARKT_P53_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, SPORTHEIM_TENNIS_P55_LAYOUT,
  CANAL_BOATHOUSE_P56_LAYOUT, CEMETERY_BELFRY_P57_LAYOUT, FIRE_TRAINING_P58_LAYOUT,
  DORFGASSTHOF_HOF_P59_LAYOUT, VILLAGE_CHARM_LAYOUT, BUS_SHELTER_LAYOUT,
  COURTYARD_PROP_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT, HESEPE_BUS_STOPS,
  HESEPE_FASTTRAVEL_STOPS
]) collectPointsR(layout, pillarPoints);
check('Pfeiler-Punktinventar P19-P59 gesammelt (> 300 Punkte)', pillarPoints.length > 300);
for (const [label, r] of rectItems) {
  check(`P19-P59 frei: ${label} ausserhalb aller Alt-Pfeiler-Fussradien`,
    pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r));
}
check('P62 intern: alle 8 Haupt-Fussabdruecke paarweise disjunkt',
  rectItems.every(([, a], i, arr) => arr.every(([, b], j) => i >= j || rectsDisjoint(a, b))));
const p59Points = [];
collectPointsR(DORFGASSTHOF_HOF_P59_LAYOUT, p59Points);
check('P59 frei: alle P62-Teile weit abseits (> 10 m) des Dorfgasthof-Hofgartens',
  rectItems.every(([, r]) => p59Points.every(
    (p) => rectPointDist(r, p.x, p.z) > p.r + 10)));
const p55Points = [];
collectPointsR(SPORTHEIM_TENNIS_P55_LAYOUT, p55Points);
check('P55 frei: alle P62-Teile weit abseits (> 10 m) des Sportparks',
  rectItems.every(([, r]) => p55Points.every(
    (p) => rectPointDist(r, p.x, p.z) > p.r + 10)));
const p20Points = [];
collectPointsR(RURAL_FARM_P20_LAYOUT, p20Points);
check('P20 frei: Obstscheune abseits (> 10 m) aller Bestands-Hofstellen',
  p20Points.every((p) => rectPointDist(rectItems[0][1], p.x, p.z) > p.r + 10));

/* ---------- Benutzerdefinierte Hoehenfunktion ---------- */
const flat = createFarmShopP62(() => 2.5);
flat.updateMatrixWorld(true);
const flatBarn = byName(flat, 'bio-hofladen-obstscheune');
check('heightAt benutzerdefiniert: Scheune auf 2,50',
  flatBarn && near(flatBarn.position.y, 2.5) && near(flatBarn.userData.groundY, 2.5));
const flatWallsBox = worldBox(byName(flat, 'farm-shop-p62-scheune-waende'));
check('heightAt benutzerdefiniert: Scheunen-Waende folgen (2,50..5,90)',
  near(flatWallsBox.min.y, 2.5, 1e-3) && near(flatWallsBox.max.y, 5.9, 1e-3));
const flatSignBox = worldBox(byName(flat, 'farm-shop-p62-scheune-schild-bio-hof-hesepe'));
check('heightAt benutzerdefiniert: Hofladen-Schild folgt (5,35..5,75)',
  near(flatSignBox.min.y, 5.35, 1e-3) && near(flatSignBox.max.y, 5.75, 1e-3));
const flatPlatformBox = worldBox(byName(flat, 'farm-shop-p62-waage-plattform'));
check('heightAt benutzerdefiniert: Waageplattform folgt (2,50..2,62)',
  near(flatPlatformBox.min.y, 2.5, 1e-3) && near(flatPlatformBox.max.y, 2.62, 1e-3));
const flatCabinRoofBox = worldBox(byName(flat, 'farm-shop-p62-wiegehaeuschen-dach'));
check('heightAt benutzerdefiniert: Pultdach-Oberkante folgt (5,65)',
  near(flatCabinRoofBox.max.y, 5.65, 1e-3));
const flatWindowBox = worldBox(byName(flat, 'farm-shop-p62-wiegehaeuschen-fenster'));
check('heightAt benutzerdefiniert: Ablesefenster folgt (3,60..4,45)',
  near(flatWindowBox.min.y, 3.6, 1e-3) && near(flatWindowBox.max.y, 4.45, 1e-3));
const flatHutRoofBox = worldBox(byName(flat, 'farm-shop-p62-sb-huette-dach-sued'));
check('heightAt benutzerdefiniert: SB-Dach folgt (Oberkante 5,15)',
  near(flatHutRoofBox.max.y, 5.15, 1e-3));
const flatBoardBox = worldBox(byName(flat, 'farm-shop-p62-sb-auslagebrett'));
check('heightAt benutzerdefiniert: SB-Auslagebrett folgt (3,34..3,42)',
  near(flatBoardBox.min.y, 3.34, 1e-3) && near(flatBoardBox.max.y, 3.42, 1e-3));
const flatCashBox = worldBox(byName(flat, 'farm-shop-p62-sb-kasse'));
check('heightAt benutzerdefiniert: SB-Kasse folgt (3,42..3,77)',
  near(flatCashBox.min.y, 3.42, 1e-3) && near(flatCashBox.max.y, 3.77, 1e-3));
const flatGlassBox = worldBox(byName(flat, 'farm-shop-p62-laterne-obstwiesen-leuchte-2-leuchtkopf'));
check('heightAt benutzerdefiniert: Leuchtenkopf folgt (5,60..5,85)',
  near(flatGlassBox.min.y, 5.6, 1e-3) && near(flatGlassBox.max.y, 5.85, 1e-3));
const fallback = createFarmShopP62(null);
check('heightAt null faellt auf groundHeightAt zurueck',
  near(byName(fallback, 'bio-hofladen-obstscheune').position.y, groundHeightAt(-148, -30)));
/* ---------- Einbindung in buildHesepeWorld, Tick & Budget ---------- */
const obstacles = [];
const blockers = [];
const world = buildHesepeWorld({
  addObstacle: (x, z, r) => obstacles.push({ x, z, r }),
  addBulliBlocker: (x, z, r) => blockers.push({ x, z, r })
});
check('Budget unveraendert: 353 Meshes / 27 InstancedMeshes / 3985 Instanzen',
  world.stats.meshes === 353 && world.stats.instancedMeshes === 27 && world.stats.instances === 3985);
check('counts: houses 280 / trees 790 unveraendert',
  world.counts.houses === 280 && world.counts.trees === 790);
check('counts.farmShopP62 === 1 / farmBarnsP62 === 1 / fruitStallsP62 === 1',
  world.counts.farmShopP62 === 1 && world.counts.farmBarnsP62 === 1
  && world.counts.fruitStallsP62 === 1);
check('counts.fruitCratesP62 === 3 / weighbridgesP62 === 1 / weighCabinsP62 === 1',
  world.counts.fruitCratesP62 === 3 && world.counts.weighbridgesP62 === 1
  && world.counts.weighCabinsP62 === 1);
check('counts.selfServiceHutsP62 === 1 / honeyCratesP62 === 2 / potatoCratesP62 === 1',
  world.counts.selfServiceHutsP62 === 1 && world.counts.honeyCratesP62 === 2
  && world.counts.potatoCratesP62 === 1);
check('counts.orchardLanternsP62 === 4',
  world.counts.orchardLanternsP62 === 4);
check('Return-Objekt: farmShopP62 ist die gebaute Gruppe',
  !!world.farmShopP62 && world.farmShopP62.name === 'hesepe-farm-shop-p62');
check('Weltgruppe enthaelt die P62-Gruppe als Kind',
  world.group.children.includes(world.farmShopP62));
check('Weltgruppe: P62 ohne PointLights',
  findAll(world.farmShopP62, (o) => o.isPointLight === true).length === 0);
check('Hindernis-Kreise: Scheune, Vordach-Pfosten, Auslage, Wiegehaus, SB-Huette, Leuchten registriert',
  obstacles.some((o) => dist(o.x, o.z, -148, -30) < 0.01 && o.r === 4.4)
  && obstacles.some((o) => dist(o.x, o.z, -151.3, -24.92) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, -144.7, -24.92) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, -148, -25.9) < 0.01 && o.r === 1.8)
  && obstacles.some((o) => dist(o.x, o.z, -132, -32.2) < 0.01 && o.r === 2.0)
  && obstacles.some((o) => dist(o.x, o.z, -159, -24) < 0.01 && o.r === 1.5)
  && obstacles.some((o) => dist(o.x, o.z, -152.5, -23.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, -128, -32) < 0.01));
check('Waageplattform bleibt befahrbar: kein Hindernis-Kreis auf der Plattformmitte',
  !obstacles.some((o) => dist(o.x, o.z, -132, -28) < 1.0)
  && !blockers.some((o) => dist(o.x, o.z, -132, -28) < 1.0));
check('Bulli-Hindernisse: Scheune, Wiegehaus, SB-Huette und Leuchten registriert',
  blockers.some((o) => dist(o.x, o.z, -148, -30) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, -132, -32.2) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, -159, -24) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, -157, -20.5) < 0.01));
world.tick(0.016, { hour: 12, elapsed: 0 });
check('Tick Tag: Schild/Laterne 0,35 (elapsed 0), Fenster mit Flacker-Nullphase',
  world.farmShopP62.userData.signMaterials.every((m) => near(m.emissiveIntensity, 0.35))
  && world.farmShopP62.userData.lanternMaterials.every((m) => near(m.emissiveIntensity, 0.35))
  && world.farmShopP62.userData.windowMaterials.every(
    (m) => near(m.emissiveIntensity, 0.35 + windowFlickerAt(0), 1e-12)));
world.tick(0.016, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: Schild/Laterne 2,2, Fenster 2,2 plus Laufzeit-Flackern bei 0,5 s',
  world.farmShopP62.userData.signMaterials.every((m) => near(m.emissiveIntensity, 2.2))
  && world.farmShopP62.userData.lanternMaterials.every((m) => near(m.emissiveIntensity, 2.2))
  && world.farmShopP62.userData.windowMaterials.every(
    (m) => near(m.emissiveIntensity, 2.2 + windowFlickerAt(0.5), 1e-12)));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf und bleibt endlich',
  tickNaNOk
  && world.farmShopP62.userData.signMaterials.every((m) => Number.isFinite(m.emissiveIntensity))
  && world.farmShopP62.userData.windowMaterials.every((m) => Number.isFinite(m.emissiveIntensity))
  && world.farmShopP62.userData.lanternMaterials.every((m) => Number.isFinite(m.emissiveIntensity)));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p62Start = src.indexOf('Grafik-Detail Pfeiler 62');
const p62Next = src.indexOf('Grafik-Detail Pfeiler', p62Start + 1);
const p62Build = src.indexOf('export function buildHesepeWorld');
const p62EndCandidates = [p62Next, p62Build].filter((idx) => idx > p62Start);
const p62End = p62EndCandidates.length > 0 ? Math.min(...p62EndCandidates) : -1;
const p62Section = p62Start >= 0 && p62End > p62Start ? src.slice(p62Start, p62End) : '';
check('Quelle: P62-Abschnitt gefunden', p62Section.length > 8000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P62-Abschnitt',
  !p62Section.includes(badMark1) && !p62Section.includes(badMark2));
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P62-Exporte im Quelltext vorhanden',
  /export const FARM_SHOP_P62_CFG/.test(src)
  && /export const FARM_SHOP_P62_LAYOUT/.test(src)
  && /export function createFarmShopP62\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateFarmShopP62\(p62, hour, elapsed\)/.test(src)
  && /export function farmShopP62GlowAt\(hour\)/.test(src));
const p62ReturnLines = src.split('\n').map((line) => line.trim());
const p62PredIdx = p62ReturnLines.indexOf('dorfgasthofHofP59,');
const p62OwnIdx = p62ReturnLines.indexOf('farmShopP62,');
check('Quelle: Tick-Einbindung und Return-Einbindung vorhanden',
  src.includes('updateFarmShopP62(farmShopP62, ctx.hour, elapsed)')
  && p62PredIdx >= 0 && p62OwnIdx > p62PredIdx
  && p62ReturnLines.filter((line) => line === 'farmShopP62,').length === 1);
check('Quelle: Bau-Einbindung und counts-Einbindung vorhanden',
  src.includes('createFarmShopP62(groundHeightAt)')
  && src.includes('farmShopP62: 1,')
  && src.includes('fruitCratesP62: FARM_SHOP_P62_CFG.barn.crates.count')
  && src.includes('orchardLanternsP62: FARM_SHOP_P62_LAYOUT.lanterns.length'));

console.log(`\nErgebnis P62: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;









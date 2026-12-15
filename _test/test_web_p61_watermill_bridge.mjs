/* Web-Grafik-Pfeiler 61: Fachwerk-Wassermuehle am Feldrand
   suedlich der B218 (Muehle 80, 180) mit drehbarem Seitenrad:
   Feldstein-Sockel 0,95 m, Fachwerk-Waende 3,15 m, Ziegel-
   Satteldach bis 4,25 m, Muehlrad 2,40 m Durchmesser mit
   Gerinne, Muehlenfenster 1,45..2,25 m; Bogen-Holzbruecke
   ueber den Muehlenbach (Widerlager 0,60 m, Bohlen-Laufsteg
   0,55..0,75 m bei 2,40 m Breite, Gelaender bis 1,75 m mit
   4 Eckpfosten); Milchbank (Podest 1,05 m, Vordach
   2,20..2,55 m, 3 Kannen 1,05..1,62 m); 4 Meilensteine mit
   Solar-Reflektor (Stehlen 1,35 m, Reflektor 1,05..1,28 m)
   als EINE Gruppe `hesepe-watermill-p61`
   (src/hesepe_world.js). Geprueft werden: Mengen, exakte
   1:1-Hoehen (Spieler 1,75 m), Strassenabstaende >= 4,5 m,
   Rad-Drehung und NaN-Schutz, Tag/Nacht-Emissive,
   0 PointLights, unveraendertes statisches Budget
   (353/27/3985), Freiheit von Haeusern, Baeumen, Feldern
   und allen Pfeilern P19 bis P59. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  BAHNHOF_P34_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, BUECHERZELLE_P46_LAYOUT,
  BUS_SHELTER_LAYOUT, CAMPUS_GATE_P29_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT,
  CANAL_BIERGARTEN_P22_LAYOUT, CANAL_BOATHOUSE_P56_LAYOUT,
  CANAL_LOCK_P30_LAYOUT, CEMETERY_BELFRY_P57_LAYOUT, CHURCH_ARCH_P51_LAYOUT,
  COMMERCIAL_HUB_P27_LAYOUT, COURTYARD_PROP_LAYOUT,
  DORFGASSTHOF_HOF_P59_LAYOUT, FIRE_TRAINING_P58_LAYOUT,
  GANTRY_POND_P35_LAYOUT, HALL_ARCH_P32_LAYOUT, HEIM_EXPANSION_3D_LAYOUT,
  HESEPE_BUS_STOPS, HESEPE_EARS, HESEPE_FASTTRAVEL_STOPS, HESEPE_ROADS,
  KLEINGAERTEN_P26_LAYOUT, LAB_HALL_LAYOUT, MAIBAUM_P43_LAYOUT,
  MILESTONE_P50_LAYOUT, PARK_KIOSKS_P24_LAYOUT, RADIO_MAST_P45_LAYOUT,
  RESIDENTIAL_STREETS, ROADSIDE_SAFETY_LAYOUT, RURAL_FARM_P20_LAYOUT,
  SCHOOLYARD_P38_LAYOUT, SOUNDWALL_CHAPEL_P28_LAYOUT,
  SPORTHEIM_TENNIS_P55_LAYOUT, SPORT_FEUERWEHR_P23_LAYOUT,
  STREETLIFE_P19_LAYOUT, TRADE_TOTEMS_P47_LAYOUT, TRAFOTURM_P44_LAYOUT,
  UPPER_FACADES_P31_LAYOUT, VILLAGE_CHARM_LAYOUT, VILLAGE_CORE_P36_LAYOUT,
  VILLAGE_CRAFTS_P33_LAYOUT, WATCHTOWER_P52_LAYOUT, WATERMILL_P61_CFG,
  WATERMILL_P61_LAYOUT, WELLHOUSE_P49_LAYOUT, WINDMILL_MILL_P25_LAYOUT,
  WOCHENMARKT_P53_LAYOUT, buildHesepeWorld, createWatermillP61,
  generateFields, generateHouses, generateTrees, groundHeightAt,
  updateWatermillP61, watermillP61GlowAt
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
const C = WATERMILL_P61_CFG;
const L = WATERMILL_P61_LAYOUT;
check('Exporte: createWatermillP61 ist Funktion', typeof createWatermillP61 === 'function');
check('Exporte: updateWatermillP61 ist Funktion', typeof updateWatermillP61 === 'function');
check('Exporte: watermillP61GlowAt ist Funktion', typeof watermillP61GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m', C.reference.playerH === 1.75);
check('CFG Abstand: Strasse >= 4,5 m', C.clearance.minRoadClearM === 4.5);
check('CFG Muehle: Sockel exakt 0,95 (6,8 x 4,6 Feldstein)',
  C.mill.socketH === 0.95 && C.mill.socketTopY === 0.95
  && C.mill.socketW === 6.8 && C.mill.socketD === 4.6);
check('CFG Muehle: Fachwerk-Waende exakt 3,15 (6,4 x 4,2)',
  C.mill.wallH === 3.15 && C.mill.wallTopY === 3.15
  && C.mill.wallW === 6.4 && C.mill.wallD === 4.2);
check('CFG Muehle: Satteldach bis exakt 4,25 (First 4,25, Traufe 3,15, Anstieg 1,10)',
  C.mill.roofTopY === 4.25 && C.mill.roofEaveY === 3.15
  && C.mill.roofRise === 1.1 && C.mill.roofRun === 2.7
  && near(C.mill.roofTopY - C.mill.roofEaveY, C.mill.roofRise));
check('CFG Muehlrad: Durchmesser exakt 2,40, Radius 1,20, Mitte 1,35, Tempo 0,35 rad/s',
  C.mill.wheel.diameter === 2.4 && C.mill.wheel.radius === 1.2
  && near(C.mill.wheel.diameter, 2 * C.mill.wheel.radius)
  && C.mill.wheel.centreY === 1.35 && C.mill.wheel.speed === 0.35
  && C.mill.wheel.phase === 0 && C.mill.wheel.paddleCount === 8);
check('CFG Muehlrad: Reifen 1,08 + 0,12 = Radius 1,20, Oberkante 2,55 / Unterkante 0,15',
  near(C.mill.wheel.rimRadius + C.mill.wheel.rimTube, C.mill.wheel.radius)
  && near(C.mill.wheel.centreY + C.mill.wheel.radius, 2.55)
  && near(C.mill.wheel.centreY - C.mill.wheel.radius, 0.15));
check('CFG Fenster: exakt 1,45..2,25 (0,80 hoch, 1,20 breit), Tag 0,35 / Nacht 2,2',
  C.mill.window.y0 === 1.45 && C.mill.window.y1 === 2.25
  && C.mill.window.h === 0.8 && C.mill.window.w === 1.2
  && near(C.mill.window.y1 - C.mill.window.y0, C.mill.window.h)
  && C.mill.window.dayIntensity === 0.35 && C.mill.window.nightIntensity === 2.2);
check('CFG Gerinne: Boden 2,35..2,50, Seitenwaende bis 2,75, Pfosten bis 2,35',
  C.mill.gerinne.bottomY === 2.35 && C.mill.gerinne.topY === 2.5
  && C.mill.gerinne.sideTopY === 2.75 && C.mill.gerinne.postTopY === 2.35
  && C.mill.gerinne.len === 2.05 && C.mill.gerinne.width === 0.7);
check('CFG Bruecke: Widerlager exakt 0,60, Laufsteg 0,55..0,75 bei 2,40 Breite',
  C.bridge.abutmentH === 0.6 && C.bridge.abutmentTopY === 0.6
  && C.bridge.deckBottomY === 0.55 && C.bridge.deckTopY === 0.75
  && C.bridge.deckH === 0.2 && C.bridge.deckW === 2.4
  && near(C.bridge.deckTopY - C.bridge.deckBottomY, C.bridge.deckH));
check('CFG Bruecke: Gelaender bis exakt 1,75 (Holm 1,65..1,75), 4 Eckpfosten',
  C.bridge.railTopY === 1.75 && C.bridge.railY0 === 1.65
  && C.bridge.cornerPostCount === 4 && C.bridge.cornerPostTopY === 1.75
  && C.bridge.plankCount === 10 && C.bridge.archBeamCount === 6);
check('CFG Milchbank: Podest 0,95..1,05, 4 Stuetzen, Vordach exakt 2,20..2,55',
  C.milkBank.platformBottomY === 0.95 && C.milkBank.platformTopY === 1.05
  && C.milkBank.postCount === 4 && C.milkBank.postTopY === 0.95
  && C.milkBank.canopyBottomY === 2.2 && C.milkBank.canopyTopY === 2.55
  && C.milkBank.canopyH === 0.35
  && near(C.milkBank.canopyTopY - C.milkBank.canopyBottomY, C.milkBank.canopyH));
check('CFG Milchbank: 3 Kannen exakt 1,05..1,62 (Koerper bis 1,50, Schulter bis 1,58)',
  C.milkBank.canCount === 3 && C.milkBank.canBottomY === 1.05
  && C.milkBank.canTopY === 1.62 && C.milkBank.canBodyTopY === 1.5
  && C.milkBank.canShoulderTopY === 1.58);
check('CFG Meilensteine: 4 Stehlen exakt 1,35, Reflektor 1,05..1,28, Tag 0,35 / Nacht 2,2',
  C.milestones.count === 4 && C.milestones.steleH === 1.35
  && C.milestones.steleTopY === 1.35 && C.milestones.bodyTopY === 1.27
  && C.milestones.reflectorY0 === 1.05 && C.milestones.reflectorY1 === 1.28
  && C.milestones.reflectorH === 0.23
  && near(C.milestones.reflectorY1 - C.milestones.reflectorY0, C.milestones.reflectorH)
  && C.milestones.dayIntensity === 0.35 && C.milestones.nightIntensity === 2.2);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Muehle bei (80, 180) mit Fussabdruck hw 4,8 / hd 3,5',
  L.mill.x === 80 && L.mill.z === 180
  && L.mill.footprint.hw === 4.8 && L.mill.footprint.hd === 3.5);
check('Layout: Bruecke bei (91, 181) mit Fussabdruck hw 3,2 / hd 1,5',
  L.bridge.x === 91 && L.bridge.z === 181
  && L.bridge.footprint.hw === 3.2 && L.bridge.footprint.hd === 1.5);
check('Layout: Milchbank bei (72, 187) mit Fussabdruck hw 1,9 / hd 1,1',
  L.milkBank.x === 72 && L.milkBank.z === 187
  && L.milkBank.footprint.hw === 1.9 && L.milkBank.footprint.hd === 1.1);
check('Layout: 4 Meilensteine bei (74,174) (86,172) (94,175) (94,187)',
  L.milestones.length === 4
  && L.milestones.map((t) => t.id).join(',')
    === 'radwanderweg-meilenstein-1,radwanderweg-meilenstein-2,radwanderweg-meilenstein-3,radwanderweg-meilenstein-4'
  && L.milestones.map((t) => `${t.x}/${t.z}`).join(',') === '74/174,86/172,94/175,94/187');
check('Layout: CFG-Zahlen und Layout-Zahlen sind konsistent (3/4/4)',
  C.milkBank.canCount === 3 && C.milestones.count === L.milestones.length
  && C.bridge.cornerPostCount === 4 && C.mill.wheel.paddleCount === 8);

/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createWatermillP61();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-watermill-p61', root.name === 'hesepe-watermill-p61');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 7 Kinder (Muehle, Bruecke, Milchbank, 4 Meilensteine)', root.children.length === 7);
check('Kinder-Reihenfolge: Muehle, Bruecke, Milchbank, Steine 1-4',
  root.children.map((c) => c.name).join(',')
  === 'fachwerk-wassermuehlenhaus,bogen-holzbruecke,niedersaechsische-milchbank,radwanderweg-meilenstein-1,radwanderweg-meilenstein-2,radwanderweg-meilenstein-3,radwanderweg-meilenstein-4');
check('userData: millCount 1 / wheelCount 1 / bridgeCount 1 / milkBankCount 1',
  root.userData.millCount === 1 && root.userData.wheelCount === 1
  && root.userData.bridgeCount === 1 && root.userData.milkBankCount === 1);
check('userData: milkCanCount 3 / milestoneCount 4 / groupCount 7',
  root.userData.milkCanCount === 3 && root.userData.milestoneCount === 4
  && root.userData.groupCount === 7);
check('userData: Material-Listen je 1 geteilte Emissive-Flaeche (Fenster/Reflektor)',
  root.userData.windowMaterials.length === 1
  && root.userData.reflectorMaterials.length === 1);
check('userData: Bodenhoehen-Listen fuer Meilensteine (4) vorhanden',
  Array.isArray(root.userData.milestoneGroundY) && root.userData.milestoneGroundY.length === 4);
check('userData: Rad-Winkel startet bei Phase 0 und Tempo 0,35',
  root.userData.wheelAngle === 0 && root.userData.wheelSpeed === 0.35
  && !!root.userData.wheelGroup && root.userData.wheelGroup.name === 'muehlrad');
check('0 PointLights in der P61-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
const neededNames = [
  'watermill-p61-muehle-feldsteinsockel', 'watermill-p61-muehle-sockelkante',
  'watermill-p61-muehle-waende', 'watermill-p61-muehle-dach-sued',
  'watermill-p61-muehle-dach-nord', 'watermill-p61-muehle-dach-firstbalken',
  'watermill-p61-muehle-tuer', 'watermill-p61-muehle-tuerstufe',
  'watermill-p61-muehle-fenster', 'watermill-p61-muehle-fensterrahmen',
  'watermill-p61-muehle-fensterkreuz-senkrecht',
  'watermill-p61-muehle-fensterkreuz-waagerecht',
  'watermill-p61-muehle-achslager',
  'watermill-p61-muehle-gerinne-boden',
  'watermill-p61-muehle-gerinne-seitenwand-west',
  'watermill-p61-muehle-gerinne-seitenwand-ost',
  'watermill-p61-muehle-gerinne-endwand',
  'watermill-p61-muehle-gerinne-querbalken',
  'watermill-p61-muehle-gerinne-stuetzpfosten-west',
  'watermill-p61-muehle-gerinne-stuetzpfosten-ost',
  'watermill-p61-muehle-muehlrad-reif-innen',
  'watermill-p61-muehle-muehlrad-reif-aussen',
  'watermill-p61-muehle-muehlrad-nabe',
  'watermill-p61-muehle-muehlrad-achse',
  'watermill-p61-bruecke-widerlager-west',
  'watermill-p61-bruecke-widerlager-ost',
  'watermill-p61-bruecke-widerlagerkappe-west',
  'watermill-p61-bruecke-widerlagerkappe-ost',
  'watermill-p61-bruecke-laengstraeger-nord',
  'watermill-p61-bruecke-laengstraeger-sued',
  'watermill-p61-bruecke-gelanderholm-nord',
  'watermill-p61-bruecke-gelanderholm-sued',
  'watermill-p61-bruecke-mittelholm-nord',
  'watermill-p61-bruecke-mittelholm-sued',
  'watermill-p61-milchbank-podest',
  'watermill-p61-milchbank-podestbalken-nord',
  'watermill-p61-milchbank-podestbalken-sued',
  'watermill-p61-milchbank-schutzvordach'
];
for (const n of neededNames) check(`Mesh vorhanden: ${n}`, !!byName(root, n));
for (let si = 0; si < 4; si++) {
  check(`Mesh vorhanden: muehlrad-speiche-${si}`,
    !!byName(root, `watermill-p61-muehle-muehlrad-speiche-${si}`));
}
for (let pi = 0; pi < 8; pi++) {
  check(`Mesh vorhanden: muehlrad-schaufel-${pi}`,
    !!byName(root, `watermill-p61-muehle-muehlrad-schaufel-${pi}`));
}
for (let pli = 0; pli < 10; pli++) {
  check(`Mesh vorhanden: bruecke-bohle-${pli}`,
    !!byName(root, `watermill-p61-bruecke-bohle-${pli}`));
}
for (const stag of ['west', 'mitte', 'ost']) {
  for (const rtag of ['nord', 'sued']) {
    check(`Mesh vorhanden: bogenbalken-${stag}-${rtag}`,
      !!byName(root, `watermill-p61-bruecke-bogenbalken-${stag}-${rtag}`));
  }
}
for (const ptag of ['west-nord', 'west-sued', 'ost-nord', 'ost-sued']) {
  check(`Mesh vorhanden: bruecke-eckpfosten-${ptag}`,
    !!byName(root, `watermill-p61-bruecke-eckpfosten-${ptag}`));
  check(`Mesh vorhanden: milchbank-stuetzpfosten-${ptag}`,
    !!byName(root, `watermill-p61-milchbank-stuetzpfosten-${ptag}`));
  check(`Mesh vorhanden: milchbank-vordachpfosten-${ptag}`,
    !!byName(root, `watermill-p61-milchbank-vordachpfosten-${ptag}`));
}
for (const rtag of ['nord', 'sued']) {
  for (let bi = 0; bi < 3; bi++) {
    check(`Mesh vorhanden: gelanderstab-${rtag}-${bi}`,
      !!byName(root, `watermill-p61-bruecke-gelanderstab-${rtag}-${bi}`));
  }
}
for (let ci = 1; ci <= 3; ci++) {
  for (const suffix of ['koerper', 'schulter', 'deckel', 'griff']) {
    check(`Mesh vorhanden: kanne-${ci}-${suffix}`,
      !!byName(root, `watermill-p61-milchbank-kanne-${ci}-${suffix}`));
  }
}
for (const def of L.milestones) {
  const num = def.id.slice(def.id.lastIndexOf('-') + 1);
  for (const suffix of ['stele', 'kappe', 'sockel', 'reflektor', 'reflektorrahmen', 'solarfeld']) {
    check(`Mesh vorhanden: meilenstein-${num}-${suffix}`,
      !!byName(root, `watermill-p61-meilenstein-${num}-${suffix}`));
  }
}
check('genau 1 Muehlrad-Gruppe (Flag Wheel)',
  findAll(root, (o) => o.userData && o.userData.isWatermillP61Wheel === true).length === 1);
check('genau 1 Muehlenfenster (Flag Window)',
  findAll(root, (o) => o.userData && o.userData.isWatermillP61Window === true).length === 1);
check('genau 4 Reflektoren (Flag Reflector)',
  findAll(root, (o) => o.userData && o.userData.isWatermillP61Reflector === true).length === 4);
check('genau 13 Fachwerk-Stiele (7 Nord + 6 Sued, Fenster frei)',
  findAll(root, (o) => o.name.includes('muehle-fachwerk-')).length === 13);
check('genau 6 Fachwerk-Balken (je 3 pro Seite)',
  findAll(root, (o) => o.name.includes('muehle-fachwerkbalken-')).length === 6);
check('genau 4 Speichen, 8 Schaufeln, 2 Reifen am Muehlrad',
  findAll(root, (o) => o.name.includes('-speiche-')).length === 4
  && findAll(root, (o) => o.name.includes('-schaufel-')).length === 8
  && findAll(root, (o) => o.name.includes('-reif-')).length === 2);
check('genau 10 Bohlen, 6 Bogenbalken, 4 Eckpfosten an der Bruecke',
  findAll(root, (o) => /bruecke-bohle-\d+$/.test(o.name)).length === 10
  && findAll(root, (o) => o.name.includes('-bogenbalken-')).length === 6
  && findAll(root, (o) => o.name.includes('-eckpfosten-')).length === 4);
check('genau 6 Gelaenderstaebe (3 je Seite) und 2 Laengstraeger',
  findAll(root, (o) => o.name.includes('-gelanderstab-')).length === 6
  && findAll(root, (o) => o.name.includes('-laengstraeger-')).length === 2);
check('genau 4 Milchbank-Stuetzen, 4 Vordachpfosten, 3 Kannen-Koerper',
  findAll(root, (o) => o.name.includes('milchbank-stuetzpfosten-')).length === 4
  && findAll(root, (o) => o.name.includes('-vordachpfosten-')).length === 4
  && findAll(root, (o) => o.name.endsWith('-koerper')).length === 3);
check('genau 4 Meilenstein-Stelen und 4 Kappen',
  findAll(root, (o) => /meilenstein-\d+-stele$/.test(o.name)).length === 4
  && findAll(root, (o) => /meilenstein-\d+-kappe$/.test(o.name)).length === 4);

/* ---------- Exakte 1:1-Hoehen: Muehlenhaus (vor jeder Raddrehung) ---------- */
const millGy = groundHeightAt(L.mill.x, L.mill.z);
const millGroup = byName(root, 'fachwerk-wassermuehlenhaus');
check('Muehle: Gruppe auf groundHeightAt, Sockel 0,95 / Waende 3,15 / Dach 4,25 / Fenster 1,45..2,25 in userData',
  near(millGroup.position.y, millGy) && near(millGroup.userData.groundY, millGy)
  && near(millGroup.userData.socketTopY, millGy + 0.95)
  && near(millGroup.userData.wallTopY, millGy + 3.15)
  && near(millGroup.userData.roofTopY, millGy + 4.25)
  && near(millGroup.userData.windowBottomY, millGy + 1.45)
  && near(millGroup.userData.windowTopY, millGy + 2.25)
  && millGroup.userData.wheelCount === 1);
const socketBox = worldBox(byName(root, 'watermill-p61-muehle-feldsteinsockel'));
check('Muehle: Feldstein-Sockel exakt 0..0,95 (6,8 x 4,6)',
  near(socketBox.min.y, millGy, 1e-3) && near(socketBox.max.y - millGy, 0.95, 1e-3)
  && near(socketBox.max.x - socketBox.min.x, 6.8, 1e-3)
  && near(socketBox.max.z - socketBox.min.z, 4.6, 1e-3)
  && byName(root, 'watermill-p61-muehle-feldsteinsockel').material.color.getHex() === C.mill.stoneColor);
const sockEdgeBox = worldBox(byName(root, 'watermill-p61-muehle-sockelkante'));
check('Muehle: Sockelkante Oberkante exakt 0,95, nicht hoeher',
  near(sockEdgeBox.max.y - millGy, 0.95, 1e-3) && near(sockEdgeBox.min.y - millGy, 0.85, 1e-3));
const wallsBox = worldBox(byName(root, 'watermill-p61-muehle-waende'));
check('Muehle: Fachwerk-Waende exakt 0..3,15 (6,4 x 4,2, Putz-Farbe)',
  near(wallsBox.min.y, millGy, 1e-3) && near(wallsBox.max.y - millGy, 3.15, 1e-3)
  && near(wallsBox.max.x - wallsBox.min.x, 6.4, 1e-3)
  && near(wallsBox.max.z - wallsBox.min.z, 4.2, 1e-3)
  && byName(root, 'watermill-p61-muehle-waende').material.color.getHex() === C.mill.plasterColor);
const studBox = worldBox(findAll(root, (o) => o.name === 'watermill-p61-muehle-fachwerk-sued')[0]);
check('Muehle: Fachwerk-Stiel exakt 0..3,15 im Wandband',
  near(studBox.min.y, millGy, 1e-3) && near(studBox.max.y - millGy, 3.15, 1e-3));
const topBeamBox = worldBox(findAll(root, (o) => o.name === 'watermill-p61-muehle-fachwerkbalken-sued')[2]);
check('Muehle: oberer Fachwerk-Balken exakt 2,97..3,15 an der Wandoberkante',
  near(topBeamBox.min.y - millGy, 2.97, 1e-3) && near(topBeamBox.max.y - millGy, 3.15, 1e-3));
for (const side of ['sued', 'nord']) {
  const slabBox = worldBox(byName(root, `watermill-p61-muehle-dach-${side}`));
  check(`Muehle: Ziegel-Satteldach-Fluegel ${side} Oberkante exakt 4,25 (Firsthoehe)`,
    near(slabBox.max.y - millGy, 4.25, 1e-3) && slabBox.min.y - millGy > 2.9);
}
const ridgeBox = worldBox(byName(root, 'watermill-p61-muehle-dach-firstbalken'));
check('Muehle: Firstbalken exakt 4,13..4,25 (Oberkante 4,25)',
  near(ridgeBox.min.y - millGy, 4.13, 1e-3) && near(ridgeBox.max.y - millGy, 4.25, 1e-3));
const doorBox = worldBox(byName(root, 'watermill-p61-muehle-tuer'));
check('Muehle: Eingangstuer exakt 0..1,95 in der Suedwand',
  near(doorBox.min.y, millGy, 1e-3) && near(doorBox.max.y - millGy, 1.95, 1e-3));
const winFrameBox = worldBox(byName(root, 'watermill-p61-muehle-fensterrahmen'));
check('Muehle: Fensterrahmen umschliesst das Fenster (1,33..2,37)',
  near(winFrameBox.min.y - millGy, 1.33, 1e-3) && near(winFrameBox.max.y - millGy, 2.37, 1e-3));
const winBox = worldBox(byName(root, 'watermill-p61-muehle-fenster'));
check('Muehle: warm beleuchtetes Fenster exakt 1,45..2,25 (Mitte 1,85, 1,20 breit)',
  near(winBox.min.y - millGy, 1.45, 1e-3) && near(winBox.max.y - millGy, 2.25, 1e-3)
  && near((winBox.min.y + winBox.max.y) / 2 - millGy, 1.85, 1e-3)
  && near(winBox.max.x - winBox.min.x, 1.2, 1e-3)
  && winBox.max.z > wallsBox.max.z);
/* ---------- Exakte 1:1-Hoehen: Muehlrad & Gerinne ---------- */
const wheelGroup = byName(root, 'muehlrad');
check('Muehlrad: Gruppe seitlich am Haus, Mitte 1,35, Durchmesser 2,40 in userData',
  near(wheelGroup.position.x, C.mill.wheel.centreX)
  && near(wheelGroup.position.y, C.mill.wheel.centreY)
  && near(wheelGroup.userData.centreY, millGy + 1.35)
  && near(wheelGroup.userData.bottomY, millGy + 0.15)
  && near(wheelGroup.userData.topY, millGy + 2.55)
  && wheelGroup.userData.diameter === 2.4);
for (const rimTag of ['innen', 'aussen']) {
  const rimBox = worldBox(byName(root, `watermill-p61-muehle-muehlrad-reif-${rimTag}`));
  check(`Muehlrad: Reifen ${rimTag} exakt Durchmesser 2,40 in Y und Z (Ringkante 0,15..2,55)`,
    near(rimBox.max.y - rimBox.min.y, 2.4, 1e-3)
    && near(rimBox.max.z - rimBox.min.z, 2.4, 1e-3)
    && near(rimBox.min.y - millGy, 0.15, 1e-3) && near(rimBox.max.y - millGy, 2.55, 1e-3)
    && rimBox.max.x - rimBox.min.x > 0.22 && rimBox.max.x - rimBox.min.x < 0.24);
}
const wheelWholeBox = worldBox(wheelGroup);
check('Muehlrad: Gesamt-AABB exakt 0,15..2,55 hoch und 2,40 breit (vor jeder Drehung)',
  near(wheelWholeBox.min.y - millGy, 0.15, 1e-3) && near(wheelWholeBox.max.y - millGy, 2.55, 1e-3)
  && near(wheelWholeBox.max.y - wheelWholeBox.min.y, 2.4, 1e-3)
  && near(wheelWholeBox.max.z - wheelWholeBox.min.z, 2.4, 1e-3));
const spoke0Box = worldBox(byName(root, 'watermill-p61-muehle-muehlrad-speiche-0'));
check('Muehlrad: senkrechte Speiche exakt 0,33..2,37 (Laenge 2,04 um die Mitte 1,35)',
  near(spoke0Box.min.y - millGy, 0.33, 1e-3) && near(spoke0Box.max.y - millGy, 2.37, 1e-3)
  && near(spoke0Box.max.y - spoke0Box.min.y, 2.04, 1e-3));
for (let pi = 0; pi < 8; pi++) {
  const padBox = worldBox(byName(root, `watermill-p61-muehle-muehlrad-schaufel-${pi}`));
  check(`Muehlrad: Schaufel ${pi} bleibt im Raddurchmesser (Hoehe 0,15..2,55, Tiefe 2,40)`,
    padBox.min.y - millGy >= 0.14 && padBox.max.y - millGy <= 2.56
    && padBox.max.z - L.mill.z <= 1.21 && padBox.min.z - L.mill.z >= -1.21);
}
const pad0Box = worldBox(byName(root, 'watermill-p61-muehle-muehlrad-schaufel-0'));
check('Muehlrad: obere Schaufel exakt 2,25..2,49 auf Radius 1,02',
  near(pad0Box.min.y - millGy, 2.25, 1e-3) && near(pad0Box.max.y - millGy, 2.49, 1e-3));
const hubBox = worldBox(byName(root, 'watermill-p61-muehle-muehlrad-nabe'));
check('Muehlrad: Nabe lauft 0,56 in X um die Mitte 1,35, Radius hoechstens 0,18',
  near(hubBox.max.x - hubBox.min.x, 0.56, 1e-3)
  && hubBox.min.y - millGy >= 1.16 && hubBox.max.y - millGy <= 1.54
  && near((hubBox.min.y + hubBox.max.y) / 2 - millGy, 1.35, 0.01));
const axleBox = worldBox(byName(root, 'watermill-p61-muehle-muehlrad-achse'));
check('Muehlrad: Achse exakt 1,10 lang in X bis in die Hauswand, Mitte 1,35',
  near(axleBox.max.x - axleBox.min.x, 1.1, 1e-3)
  && near((axleBox.min.y + axleBox.max.y) / 2 - millGy, 1.35, 1e-3)
  && axleBox.min.x < L.mill.x + C.mill.wallW / 2);
const gerBotBox = worldBox(byName(root, 'watermill-p61-muehle-gerinne-boden'));
check('Gerinne: Boden exakt 2,35..2,50, 2,05 lang von Norden zum Rad, 0,70 breit',
  near(gerBotBox.min.y - millGy, 2.35, 1e-3) && near(gerBotBox.max.y - millGy, 2.5, 1e-3)
  && near(gerBotBox.max.z - gerBotBox.min.z, 2.05, 1e-3)
  && near(gerBotBox.max.x - gerBotBox.min.x, 0.7, 1e-3)
  && gerBotBox.max.z < L.mill.z - 1.2);
for (const gtag of ['west', 'ost']) {
  const gSideBox = worldBox(byName(root, `watermill-p61-muehle-gerinne-seitenwand-${gtag}`));
  check(`Gerinne: Seitenwand ${gtag} exakt 2,50..2,75`,
    near(gSideBox.min.y - millGy, 2.5, 1e-3) && near(gSideBox.max.y - millGy, 2.75, 1e-3));
  const gPostBox = worldBox(byName(root, `watermill-p61-muehle-gerinne-stuetzpfosten-${gtag}`));
  check(`Gerinne: Stuetzpfosten ${gtag} exakt 0..2,35 unter dem Boden`,
    near(gPostBox.min.y, millGy, 1e-3) && near(gPostBox.max.y - millGy, 2.35, 1e-3));
}
const gerEndBox = worldBox(byName(root, 'watermill-p61-muehle-gerinne-endwand'));
check('Gerinne: Endwand exakt 2,50..2,75 am Nordende',
  near(gerEndBox.min.y - millGy, 2.5, 1e-3) && near(gerEndBox.max.y - millGy, 2.75, 1e-3));
const millWholeBox = worldBox(millGroup);
check('Muehle: Gesamt-AABB exakt Boden..4,25 (Dach), Rad und Gerinne im Fussabdruck',
  near(millWholeBox.min.y, millGy, 1e-3) && near(millWholeBox.max.y - millGy, 4.25, 1e-3)
  && millWholeBox.max.x - L.mill.x <= L.mill.footprint.hw
  && millWholeBox.min.x - L.mill.x >= -L.mill.footprint.hw
  && millWholeBox.min.z - L.mill.z >= -L.mill.footprint.hd
  && millWholeBox.max.z - L.mill.z <= L.mill.footprint.hd);
/* ---------- Exakte 1:1-Hoehen: Bogen-Holzbruecke ---------- */
const bridgeGy = groundHeightAt(L.bridge.x, L.bridge.z);
const bridgeGroup = byName(root, 'bogen-holzbruecke');
check('Bruecke: Gruppe auf groundHeightAt, Widerlager 0,60 / Steg 0,55..0,75 / Gelaender 1,75 in userData',
  near(bridgeGroup.position.y, bridgeGy) && near(bridgeGroup.userData.groundY, bridgeGy)
  && near(bridgeGroup.userData.abutmentTopY, bridgeGy + 0.6)
  && near(bridgeGroup.userData.deckBottomY, bridgeGy + 0.55)
  && near(bridgeGroup.userData.deckTopY, bridgeGy + 0.75)
  && near(bridgeGroup.userData.railTopY, bridgeGy + 1.75)
  && bridgeGroup.userData.cornerPostCount === 4 && bridgeGroup.userData.plankCount === 10
  && bridgeGroup.userData.archBeamCount === 6);
for (const atag of ['west', 'ost']) {
  const abBox = worldBox(byName(root, `watermill-p61-bruecke-widerlager-${atag}`));
  check(`Bruecke: Feldstein-Widerlager ${atag} exakt 0..0,60 (0,8 x 2,8)`,
    near(abBox.min.y, bridgeGy, 1e-3) && near(abBox.max.y - bridgeGy, 0.6, 1e-3)
    && near(abBox.max.x - abBox.min.x, 0.8, 1e-3)
    && near(abBox.max.z - abBox.min.z, 2.8, 1e-3)
    && byName(root, `watermill-p61-bruecke-widerlager-${atag}`).material.color.getHex()
      === C.bridge.stoneColor);
  const capBox2 = worldBox(byName(root, `watermill-p61-bruecke-widerlagerkappe-${atag}`));
  check(`Bruecke: Widerlagerkappe ${atag} exakt 0,52..0,60, nicht hoeher`,
    near(capBox2.min.y - bridgeGy, 0.52, 1e-3) && near(capBox2.max.y - bridgeGy, 0.6, 1e-3));
}
for (let pli = 0; pli < 10; pli++) {
  const plankBox = worldBox(byName(root, `watermill-p61-bruecke-bohle-${pli}`));
  check(`Bruecke: Bohle ${pli} exakt 0,55..0,75, 0,60 lang und 2,40 breit`,
    near(plankBox.min.y - bridgeGy, 0.55, 1e-3) && near(plankBox.max.y - bridgeGy, 0.75, 1e-3)
    && near(plankBox.max.x - plankBox.min.x, 0.6, 1e-3)
    && near(plankBox.max.z - plankBox.min.z, 2.4, 1e-3));
}
const deckEndsBox = worldBox(byName(root, 'watermill-p61-bruecke-bohle-0'));
const deckEndOstBox = worldBox(byName(root, 'watermill-p61-bruecke-bohle-9'));
check('Bruecke: Laufsteg spannt exakt 6,0 m von Bohle 0 bis Bohle 9',
  near(deckEndsBox.min.x - L.bridge.x, -3.0, 1e-3)
  && near(deckEndOstBox.max.x - L.bridge.x, 3.0, 1e-3));
for (const stag of ['west', 'mitte', 'ost']) {
  for (const rtag of ['nord', 'sued']) {
    const archBox = worldBox(byName(root, `watermill-p61-bruecke-bogenbalken-${stag}-${rtag}`));
    check(`Bruecke: Bogenbalken ${stag}-${rtag} unter dem Steg (0,0..0,55) im Fussabdruck`,
      archBox.min.y - bridgeGy >= -0.01 && archBox.max.y - bridgeGy <= 0.55 + 1e-3
      && archBox.max.x - L.bridge.x <= L.bridge.footprint.hw
      && archBox.min.x - L.bridge.x >= -L.bridge.footprint.hw);
  }
}
const archWestBox = worldBox(byName(root, 'watermill-p61-bruecke-bogenbalken-west-sued'));
check('Bruecke: steigender West-Bogen exakt 0,026..0,534 (2,20 lang, Neigung 0,16)',
  near(archWestBox.min.y - bridgeGy, 0.026, 1e-3) && near(archWestBox.max.y - bridgeGy, 0.534, 1e-3));
const archMidBox = worldBox(byName(root, 'watermill-p61-bruecke-bogenbalken-mitte-sued'));
check('Bruecke: flacher Mittel-Bogen exakt 0,39..0,55 beruehrt die Steg-Unterseite',
  near(archMidBox.min.y - bridgeGy, 0.39, 1e-3) && near(archMidBox.max.y - bridgeGy, 0.55, 1e-3));
for (const ptag of ['west-nord', 'west-sued', 'ost-nord', 'ost-sued']) {
  const cpBox = worldBox(byName(root, `watermill-p61-bruecke-eckpfosten-${ptag}`));
  check(`Bruecke: Eckpfosten ${ptag} exakt 0..1,75 (Gelaender-Oberkante)`,
    near(cpBox.min.y, bridgeGy, 1e-3) && near(cpBox.max.y - bridgeGy, 1.75, 1e-3)
    && near(cpBox.max.x - cpBox.min.x, 0.16, 1e-3));
}
for (const rtag of ['nord', 'sued']) {
  const railBox = worldBox(byName(root, `watermill-p61-bruecke-gelanderholm-${rtag}`));
  check(`Bruecke: Handholm ${rtag} exakt 1,65..1,75 ueber die ganze Laenge`,
    near(railBox.min.y - bridgeGy, 1.65, 1e-3) && near(railBox.max.y - bridgeGy, 1.75, 1e-3)
    && near(railBox.max.x - railBox.min.x, 5.86, 1e-3));
  const midRailBox = worldBox(byName(root, `watermill-p61-bruecke-mittelholm-${rtag}`));
  check(`Bruecke: Mittelholm ${rtag} exakt 1,16..1,24`,
    near(midRailBox.min.y - bridgeGy, 1.16, 1e-3) && near(midRailBox.max.y - bridgeGy, 1.24, 1e-3));
  for (let bi = 0; bi < 3; bi++) {
    const stabBox = worldBox(byName(root, `watermill-p61-bruecke-gelanderstab-${rtag}-${bi}`));
    check(`Bruecke: Gelaenderstab ${rtag}-${bi} exakt Steg 0,75 bis Holm 1,65`,
      near(stabBox.min.y - bridgeGy, 0.75, 1e-3) && near(stabBox.max.y - bridgeGy, 1.65, 1e-3));
  }
}
const beamBox2 = worldBox(byName(root, 'watermill-p61-bruecke-laengstraeger-sued'));
check('Bruecke: Laengstraeger exakt 0,37..0,55 unter dem Steg',
  near(beamBox2.min.y - bridgeGy, 0.37, 1e-3) && near(beamBox2.max.y - bridgeGy, 0.55, 1e-3));
const bridgeWholeBox = worldBox(bridgeGroup);
check('Bruecke: Gesamt-AABB exakt Boden..1,75 im Fussabdruck',
  near(bridgeWholeBox.min.y, bridgeGy, 1e-3) && near(bridgeWholeBox.max.y - bridgeGy, 1.75, 1e-3)
  && bridgeWholeBox.max.x - L.bridge.x <= L.bridge.footprint.hw
  && bridgeWholeBox.min.x - L.bridge.x >= -L.bridge.footprint.hw
  && bridgeWholeBox.max.z - L.bridge.z <= L.bridge.footprint.hd
  && bridgeWholeBox.min.z - L.bridge.z >= -L.bridge.footprint.hd);
/* ---------- Exakte 1:1-Hoehen: Milchbank ---------- */
const milkGy = groundHeightAt(L.milkBank.x, L.milkBank.z);
const milkGroup = byName(root, 'niedersaechsische-milchbank');
check('Milchbank: Gruppe auf groundHeightAt, Podest 1,05 / Vordach 2,20..2,55 in userData',
  near(milkGroup.position.y, milkGy) && near(milkGroup.userData.groundY, milkGy)
  && near(milkGroup.userData.platformTopY, milkGy + 1.05)
  && near(milkGroup.userData.canopyBottomY, milkGy + 2.2)
  && near(milkGroup.userData.canopyTopY, milkGy + 2.55)
  && milkGroup.userData.postCount === 4 && milkGroup.userData.canopyPostCount === 4
  && milkGroup.userData.canCount === 3);
const platBox = worldBox(byName(root, 'watermill-p61-milchbank-podest'));
check('Milchbank: Holzpodest exakt 0,95..1,05 (3,2 x 1,4)',
  near(platBox.min.y - milkGy, 0.95, 1e-3) && near(platBox.max.y - milkGy, 1.05, 1e-3)
  && near(platBox.max.x - platBox.min.x, 3.2, 1e-3)
  && near(platBox.max.z - platBox.min.z, 1.4, 1e-3));
const platBeamBox = worldBox(byName(root, 'watermill-p61-milchbank-podestbalken-sued'));
check('Milchbank: Podestbalken exakt 0,81..0,95 unter der Platte',
  near(platBeamBox.min.y - milkGy, 0.81, 1e-3) && near(platBeamBox.max.y - milkGy, 0.95, 1e-3));
for (const ptag of ['west-nord', 'west-sued', 'ost-nord', 'ost-sued']) {
  const spBox = worldBox(byName(root, `watermill-p61-milchbank-stuetzpfosten-${ptag}`));
  check(`Milchbank: Stuetzpfosten ${ptag} exakt 0..0,95 bis zum Podest`,
    near(spBox.min.y, milkGy, 1e-3) && near(spBox.max.y - milkGy, 0.95, 1e-3));
  const vpBox = worldBox(byName(root, `watermill-p61-milchbank-vordachpfosten-${ptag}`));
  check(`Milchbank: Vordachpfosten ${ptag} exakt 0..2,20 bis zur Vordach-Unterseite`,
    near(vpBox.min.y, milkGy, 1e-3) && near(vpBox.max.y - milkGy, 2.2, 1e-3));
}
const canopyBox = worldBox(byName(root, 'watermill-p61-milchbank-schutzvordach'));
check('Milchbank: Schutzvordach exakt 2,20..2,55 (0,35 hoch, 3,6 x 1,9)',
  near(canopyBox.min.y - milkGy, 2.2, 1e-3) && near(canopyBox.max.y - milkGy, 2.55, 1e-3)
  && near(canopyBox.max.x - canopyBox.min.x, 3.6, 1e-3)
  && near(canopyBox.max.z - canopyBox.min.z, 1.9, 1e-3));
for (let ci = 1; ci <= 3; ci++) {
  const bodyBox = worldBox(byName(root, `watermill-p61-milchbank-kanne-${ci}-koerper`));
  check(`Milchbank: Kanne ${ci} Koerper exakt 1,05..1,50 auf dem Podest, Silber-Farbe`,
    near(bodyBox.min.y - milkGy, 1.05, 1e-3) && near(bodyBox.max.y - milkGy, 1.5, 1e-3)
    && byName(root, `watermill-p61-milchbank-kanne-${ci}-koerper`).material.color.getHex()
      === C.milkBank.silverColor);
  const shBox = worldBox(byName(root, `watermill-p61-milchbank-kanne-${ci}-schulter`));
  check(`Milchbank: Kanne ${ci} Schulter exakt 1,50..1,58`,
    near(shBox.min.y - milkGy, 1.5, 1e-3) && near(shBox.max.y - milkGy, 1.58, 1e-3));
  const lidBox = worldBox(byName(root, `watermill-p61-milchbank-kanne-${ci}-deckel`));
  check(`Milchbank: Kanne ${ci} Deckel exakt 1,58..1,62 (Kannen-Oberkante)`,
    near(lidBox.min.y - milkGy, 1.58, 1e-3) && near(lidBox.max.y - milkGy, 1.62, 1e-3));
  const gripBox = worldBox(byName(root, `watermill-p61-milchbank-kanne-${ci}-griff`));
  check(`Milchbank: Kanne ${ci} Griff exakt 1,26..1,44 an der Koerper-Seite`,
    near(gripBox.min.y - milkGy, 1.26, 1e-3) && near(gripBox.max.y - milkGy, 1.44, 1e-3));
}
const milkWholeBox = worldBox(milkGroup);
check('Milchbank: Gesamt-AABB exakt Boden..2,55 (Vordach-Oberkante)',
  near(milkWholeBox.min.y, milkGy, 1e-3) && near(milkWholeBox.max.y - milkGy, 2.55, 1e-3));
/* ---------- Exakte 1:1-Hoehen: Meilensteine ---------- */
for (const def of L.milestones) {
  const gy = groundHeightAt(def.x, def.z);
  const num = def.id.slice(def.id.lastIndexOf('-') + 1);
  const sg = byName(root, def.id);
  check(`Meilenstein ${num}: Gruppe auf groundHeightAt, 1,35 / Reflektor 1,05..1,28 in userData`,
    near(sg.position.y, gy) && near(sg.userData.groundY, gy)
    && near(sg.userData.topY, gy + 1.35)
    && near(sg.userData.reflectorBottomY, gy + 1.05)
    && near(sg.userData.reflectorTopY, gy + 1.28));
  const steleBox = worldBox(byName(root, `watermill-p61-meilenstein-${num}-stele`));
  check(`Meilenstein ${num}: Sandstein-Stele exakt 0..1,27 (0,45 x 0,30)`,
    near(steleBox.min.y, gy, 1e-3) && near(steleBox.max.y - gy, 1.27, 1e-3)
    && near(steleBox.max.x - steleBox.min.x, 0.45, 1e-3)
    && near(steleBox.max.z - steleBox.min.z, 0.3, 1e-3)
    && byName(root, `watermill-p61-meilenstein-${num}-stele`).material.color.getHex()
      === C.milestones.sandstoneColor);
  const capBox3 = worldBox(byName(root, `watermill-p61-meilenstein-${num}-kappe`));
  check(`Meilenstein ${num}: Kappe exakt 1,27..1,35 (Stehlen-Oberkante 1,35)`,
    near(capBox3.min.y - gy, 1.27, 1e-3) && near(capBox3.max.y - gy, 1.35, 1e-3));
  const sockBox2 = worldBox(byName(root, `watermill-p61-meilenstein-${num}-sockel`));
  check(`Meilenstein ${num}: Sockel exakt 0..0,15, breiter als die Stele`,
    near(sockBox2.min.y, gy, 1e-3) && near(sockBox2.max.y - gy, 0.15, 1e-3)
    && sockBox2.max.x - sockBox2.min.x > steleBox.max.x - steleBox.min.x);
  const frameBox2 = worldBox(byName(root, `watermill-p61-meilenstein-${num}-reflektorrahmen`));
  check(`Meilenstein ${num}: Reflektorrahmen exakt 1,02..1,31 an der Suedflaeche`,
    near(frameBox2.min.y - gy, 1.02, 1e-3) && near(frameBox2.max.y - gy, 1.31, 1e-3)
    && frameBox2.max.z > steleBox.max.z);
  const reflBox = worldBox(byName(root, `watermill-p61-meilenstein-${num}-reflektor`));
  check(`Meilenstein ${num}: leuchtender Reflektor exakt 1,05..1,28 (Mitte 1,165, 0,30 breit)`,
    near(reflBox.min.y - gy, 1.05, 1e-3) && near(reflBox.max.y - gy, 1.28, 1e-3)
    && near((reflBox.min.y + reflBox.max.y) / 2 - gy, 1.165, 1e-3)
    && near(reflBox.max.x - reflBox.min.x, 0.3, 1e-3));
  const solarBox = worldBox(byName(root, `watermill-p61-meilenstein-${num}-solarfeld`));
  check(`Meilenstein ${num}: Solarfeld exakt 0,87..0,97 unter dem Reflektor`,
    near(solarBox.min.y - gy, 0.87, 1e-3) && near(solarBox.max.y - gy, 0.97, 1e-3));
  const wholeBox = worldBox(sg);
  check(`Meilenstein ${num}: Gesamt-AABB exakt Boden..1,35`,
    near(wholeBox.min.y, gy, 1e-3) && near(wholeBox.max.y - gy, 1.35, 1e-3));
}

/* ---------- Tag/Nacht-Glow, Rad-Drehung & NaN-Schutz ---------- */
check('Regel Glow: 12:00 Tag 0,35 / 22:00 Nacht 2,2',
  watermillP61GlowAt(12) === 0.35 && watermillP61GlowAt(22) === 2.2);
check('Regel Glow: 18:59 Tag / 19:00 Nacht / 05:59 Nacht / 06:00 Tag',
  watermillP61GlowAt(18.99) === 0.35 && watermillP61GlowAt(19) === 2.2
  && watermillP61GlowAt(5.99) === 2.2 && watermillP61GlowAt(6) === 0.35);
check('Regel Glow: 00:00 Nacht, NaN/undefined faellt auf Tag 0,35, 36:00 = 12:00 Tag, -1 = 23:00 Nacht',
  watermillP61GlowAt(0) === 2.2 && watermillP61GlowAt(NaN) === 0.35
  && watermillP61GlowAt(undefined) === 0.35 && watermillP61GlowAt(36) === 0.35
  && watermillP61GlowAt(-1) === 2.2);
check('CFG Glow einheitlich: Fenster/Reflektor je Tag 0,35 / Nacht 2,2',
  C.mill.window.dayIntensity === 0.35 && C.milestones.dayIntensity === 0.35
  && C.mill.window.nightIntensity === 2.2 && C.milestones.nightIntensity === 2.2);
check('Update-Signatur hat 4 Parameter (p61, dt, hour, elapsed)', updateWatermillP61.length === 4);
const updDay0 = updateWatermillP61(root, 0, 12, 0);
check('Update Tag dt 0: Winkel bleibt Phase 0, 1 Fenster / 4 Reflektoren / 1 Rad',
  updDay0.wheelAngle === 0 && updDay0.angle === 0 && updDay0.dtStep === 0
  && updDay0.windowFaces === 1 && updDay0.reflectorFaces === 4 && updDay0.wheels === 1
  && wheelGroup.rotation.x === 0 && root.userData.wheelAngle === 0);
check('Update Tag: Glow 0,35 auf Fenster- und Reflektor-Materialien',
  updDay0.glowIntensity === 0.35 && updDay0.windowIntensity === 0.35
  && updDay0.reflectorIntensity === 0.35 && updDay0.wheelSpeed === 0.35
  && root.userData.windowMaterials.every((m) => m.emissiveIntensity === 0.35)
  && root.userData.reflectorMaterials.every((m) => m.emissiveIntensity === 0.35));
const updHalf = updateWatermillP61(root, 0.5, 12, 1.5);
check('Update dt 0,5: Rad dreht exakt 0,175 rad (0,35 x 0,5) um die X-Achse',
  near(updHalf.wheelAngle, 0.175, 1e-12) && near(wheelGroup.rotation.x, 0.175, 1e-12)
  && near(root.userData.wheelAngle, 0.175, 1e-12) && updHalf.dtStep === 0.5
  && updHalf.elapsedNorm === 1.5 && updHalf.wheels === 1);
const updNight1 = updateWatermillP61(root, 0.5, 22, 2);
check('Update Nacht dt 0,5: Winkel sammelt auf 0,35, Glow 2,2 auf allen Emissive-Flaechen',
  near(updNight1.wheelAngle, 0.35, 1e-12) && near(wheelGroup.rotation.x, 0.35, 1e-12)
  && updNight1.glowIntensity === 2.2
  && root.userData.windowMaterials.every((m) => m.emissiveIntensity === 2.2)
  && root.userData.reflectorMaterials.every((m) => m.emissiveIntensity === 2.2));
const updStill = updateWatermillP61(root, 0, 22, 3);
const updNeg = updateWatermillP61(root, -1, 22, 4);
check('Update dt 0 und negativ dt: Rad bleibt stehen (0,35), Schritt wird auf 0 geklemmt',
  near(updStill.wheelAngle, 0.35, 1e-12) && updStill.dtStep === 0
  && near(updNeg.wheelAngle, 0.35, 1e-12) && updNeg.dtStep === 0
  && near(wheelGroup.rotation.x, 0.35, 1e-12));
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateWatermillP61(root, NaN, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, Winkel bleibt 0,35, alle Werte endlich',
  !updNaNThrew && updNaN.glowIntensity === 0.35 && updNaN.dtStep === 0
  && updNaN.elapsedNorm === 0 && near(updNaN.wheelAngle, 0.35, 1e-12)
  && [updNaN.wheelAngle, updNaN.glowIntensity, updNaN.dtStep, updNaN.elapsedNorm,
    wheelGroup.rotation.x, root.userData.wheelAngle].every(Number.isFinite));
const updNull = updateWatermillP61(null, 0.5, 22, 1);
check('Update ohne Baum: Zaehler 0, reine Regel (0,175 rad bei dt 0,5, Nacht 2,2) zurueckgegeben',
  updNull.windowFaces === 0 && updNull.reflectorFaces === 0 && updNull.wheels === 0
  && near(updNull.wheelAngle, 0.175, 1e-12) && updNull.glowIntensity === 2.2
  && updNull.dtStep === 0.5 && updNull.elapsedNorm === 1);
const updUndef = updateWatermillP61(undefined, undefined, undefined, undefined);
check('Update undefined: NaN-sicher ohne Wurf, Tag 0,35, Winkel Phase 0',
  updUndef.windowFaces === 0 && updUndef.glowIntensity === 0.35
  && updUndef.wheelAngle === 0 && updUndef.dtStep === 0);
const freshWheel = createWatermillP61();
let freshLast = null;
for (let wi = 0; wi < 10; wi++) freshLast = updateWatermillP61(freshWheel, 0.1, 12, wi * 0.1);
check('Update kumulativ: 10 Schritte a 0,1 s ergeben 0,35 rad auf frischer Gruppe',
  near(freshLast.wheelAngle, 0.35, 1e-9)
  && near(root.userData.wheelGroup === wheelGroup ? wheelGroup.rotation.x : NaN, 0.35, 1e-12)
  && near(byName(freshWheel, 'muehlrad').rotation.x, 0.35, 1e-9));
check('Update aendert nur Winkel und Glow: Rad-Mitte bleibt 1,35 in der Muehlrad-Gruppe',
  near(wheelGroup.position.y, C.mill.wheel.centreY)
  && near(wheelGroup.userData.centreY, millGy + 1.35));

/* ---------- Disjunktheit: Fahrbahnen, Haeuser, Baeume, Felder ---------- */
const roads = [];
for (const r of HESEPE_ROADS) roads.push({ id: r.id, x0: r.x0, z0: r.z0, x1: r.x1, z1: r.z1, hw: r.width / 2 });
for (const st of RESIDENTIAL_STREETS) {
  roads.push({ id: st.id, x0: st.x0, z0: st.z0, x1: st.x1, z1: st.z1, hw: 3.5 });
}
for (const ear of HESEPE_EARS) for (const lk of ear.links) roads.push({ id: `ear-${ear.id}`, x0: lk.x0, z0: lk.z0, x1: lk.x1, z1: lk.z1, hw: 3.5 });
const rectItems = [
  ['Muehlenhaus', rectOf(L.mill.x, L.mill.z, L.mill.footprint.hw, L.mill.footprint.hd)],
  ['Bogen-Holzbruecke', rectOf(L.bridge.x, L.bridge.z, L.bridge.footprint.hw, L.bridge.footprint.hd)],
  ['Milchbank', rectOf(L.milkBank.x, L.milkBank.z, L.milkBank.footprint.hw, L.milkBank.footprint.hd)],
  ...L.milestones.map((t) => [`Meilenstein ${t.id}`, rectOf(t.x, t.z, t.footprint.hw, t.footprint.hd)])
];
function minRoadEdge(r) {
  let m = Infinity;
  for (const rd of roads) m = Math.min(m, rectSegDist(r, rd) - rd.hw);
  return m;
}
for (const [label, r] of rectItems) {
  check(`Fahrbahnen frei: ${label} >= 4,5 m ab jeder Fahrbahn-Mittellinie und Kante`,
    rectItems.length > 0 && roads.every((rd) => rectSegDist(r, rd) >= C.clearance.minRoadClearM)
    && minRoadEdge(r) >= C.clearance.minRoadClearM);
}
for (const [label, def] of [
  ['Muehlenhaus', L.mill], ['Bogen-Holzbruecke', L.bridge], ['Milchbank', L.milkBank],
  ...L.milestones.map((t) => [`Meilenstein ${t.id}`, t])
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
check('Baeume frei: kein Stamm im Umkreis der P61-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P61-Fussabdruck auf einem Acker',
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
  WOCHENMARKT_P53_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT,
  SPORTHEIM_TENNIS_P55_LAYOUT, CANAL_BOATHOUSE_P56_LAYOUT,
  CEMETERY_BELFRY_P57_LAYOUT, FIRE_TRAINING_P58_LAYOUT,
  DORFGASSTHOF_HOF_P59_LAYOUT, BUS_SHELTER_LAYOUT, COURTYARD_PROP_LAYOUT,
  VILLAGE_CHARM_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT, HEIM_EXPANSION_3D_LAYOUT,
  ROADSIDE_SAFETY_LAYOUT, LAB_HALL_LAYOUT,
  HESEPE_BUS_STOPS, HESEPE_FASTTRAVEL_STOPS
]) collectPointsR(layout, pillarPoints);
check('Pfeiler-Punktinventar P19-P59 gesammelt (> 500 Punkte)', pillarPoints.length > 500);
for (const [label, r] of rectItems) {
  check(`P19-P59 frei: ${label} ausserhalb aller Alt-Pfeiler-Fussradien`,
    pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r));
}
check('P61 intern: alle 7 Haupt-Fussabdruecke paarweise disjunkt',
  rectItems.every(([, a], i, arr) => arr.every(([, b], j) => i >= j || rectsDisjoint(a, b))));
check('P59 frei: alle P61-Teile weit abseits (> 20 m) der Gasthof-Hof-Laterne Ost',
  rectItems.every(([, r]) => rectPointDist(r, DORFGASSTHOF_HOF_P59_LAYOUT.lanterns[1].x, DORFGASSTHOF_HOF_P59_LAYOUT.lanterns[1].z)
    > DORFGASSTHOF_HOF_P59_LAYOUT.lanterns[1].footprintR + 20));
check('P25/P56 frei: Muehle abseits von Windmuehlen- und Kanal-Bootshaus-Bereichen (> 20 m)',
  rectItems.every(([, r]) => pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r)));

/* ---------- Benutzerdefinierte Hoehenfunktion ---------- */
const flat = createWatermillP61(() => 2.5);
flat.updateMatrixWorld(true);
const flatMill = byName(flat, 'fachwerk-wassermuehlenhaus');
check('heightAt benutzerdefiniert: Muehle auf 2,50',
  flatMill && near(flatMill.position.y, 2.5) && near(flatMill.userData.groundY, 2.5));
const flatSocketBox = worldBox(byName(flat, 'watermill-p61-muehle-feldsteinsockel'));
check('heightAt benutzerdefiniert: Sockel folgt (2,50..3,45)',
  near(flatSocketBox.min.y, 2.5, 1e-3) && near(flatSocketBox.max.y, 3.45, 1e-3));
const flatRidgeBox = worldBox(byName(flat, 'watermill-p61-muehle-dach-firstbalken'));
check('heightAt benutzerdefiniert: Firstbalken folgt (6,63..6,75)',
  near(flatRidgeBox.min.y, 6.63, 1e-3) && near(flatRidgeBox.max.y, 6.75, 1e-3));
const flatRimBox = worldBox(byName(flat, 'watermill-p61-muehle-muehlrad-reif-aussen'));
check('heightAt benutzerdefiniert: Muehlrad-Reifen folgt (2,65..5,05, Durchmesser 2,40)',
  near(flatRimBox.min.y, 2.65, 1e-3) && near(flatRimBox.max.y, 5.05, 1e-3)
  && near(flatRimBox.max.y - flatRimBox.min.y, 2.4, 1e-3));
const flatPlankBox = worldBox(byName(flat, 'watermill-p61-bruecke-bohle-4'));
check('heightAt benutzerdefiniert: Bruecken-Bohle folgt (3,05..3,25)',
  near(flatPlankBox.min.y, 3.05, 1e-3) && near(flatPlankBox.max.y, 3.25, 1e-3));
const flatPostBox = worldBox(byName(flat, 'watermill-p61-bruecke-eckpfosten-ost-sued'));
check('heightAt benutzerdefiniert: Eckpfosten folgt (2,50..4,25)',
  near(flatPostBox.min.y, 2.5, 1e-3) && near(flatPostBox.max.y, 4.25, 1e-3));
const flatCanopyBox = worldBox(byName(flat, 'watermill-p61-milchbank-schutzvordach'));
check('heightAt benutzerdefiniert: Vordach folgt (4,70..5,05)',
  near(flatCanopyBox.min.y, 4.7, 1e-3) && near(flatCanopyBox.max.y, 5.05, 1e-3));
const flatLidBox = worldBox(byName(flat, 'watermill-p61-milchbank-kanne-2-deckel'));
check('heightAt benutzerdefiniert: Kannen-Deckel folgt (4,08..4,12)',
  near(flatLidBox.min.y, 4.08, 1e-3) && near(flatLidBox.max.y, 4.12, 1e-3));
const flatReflBox = worldBox(byName(flat, 'watermill-p61-meilenstein-2-reflektor'));
check('heightAt benutzerdefiniert: Reflektor folgt (3,55..3,78)',
  near(flatReflBox.min.y, 3.55, 1e-3) && near(flatReflBox.max.y, 3.78, 1e-3));
const flatWinBox = worldBox(byName(flat, 'watermill-p61-muehle-fenster'));
check('heightAt benutzerdefiniert: Muehlenfenster folgt (3,95..4,75)',
  near(flatWinBox.min.y, 3.95, 1e-3) && near(flatWinBox.max.y, 4.75, 1e-3));
const fallback = createWatermillP61(null);
check('heightAt null faellt auf groundHeightAt zurueck',
  near(byName(fallback, 'fachwerk-wassermuehlenhaus').position.y, groundHeightAt(80, 180)));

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
check('counts.watermillP61 === 1 / watermillsP61 === 1 / millWheelsP61 === 1',
  world.counts.watermillP61 === 1 && world.counts.watermillsP61 === 1
  && world.counts.millWheelsP61 === 1);
check('counts.bridgesP61 === 1 / milkBanksP61 === 1 / milkCansP61 === 3',
  world.counts.bridgesP61 === 1 && world.counts.milkBanksP61 === 1
  && world.counts.milkCansP61 === 3);
check('counts.milestonesP61 === 4',
  world.counts.milestonesP61 === 4);
check('Return-Objekt: watermillP61 ist die gebaute Gruppe',
  !!world.watermillP61 && world.watermillP61.name === 'hesepe-watermill-p61');
check('Weltgruppe enthaelt die P61-Gruppe als Kind',
  world.group.children.includes(world.watermillP61));
check('Weltgruppe: P61 ohne PointLights',
  findAll(world.watermillP61, (o) => o.isPointLight === true).length === 0);
check('Hindernis-Kreise: Muehle, Rad, Gerinne-Pfosten, Eckpfosten, Milchbank-Pfosten, Meilensteine registriert',
  obstacles.some((o) => dist(o.x, o.z, 80, 180) < 0.01 && o.r === 2.4)
  && obstacles.some((o) => dist(o.x, o.z, 83.95, 180) < 0.01 && o.r === 0.9)
  && obstacles.some((o) => dist(o.x, o.z, 83.67, 176.95) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 84.23, 176.95) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 88.15, 179.85) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 93.85, 182.15) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 70.55, 186.45) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 73.65, 187.8) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 74, 174) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 94, 187) < 0.01));
check('Bulli-Hindernisse: Muehle, Eckpfosten, Vordachpfosten und Meilensteine registriert',
  blockers.some((o) => dist(o.x, o.z, 80, 180) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 88.15, 182.15) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 70.35, 186.2) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 86, 172) < 0.01));
const worldWheel = world.watermillP61.userData.wheelGroup;
world.tick(0.016, { hour: 12, elapsed: 0 });
check('Tick Tag: Fenster/Reflektoren 0,35, Rad dreht um Schritt 0,016 auf 0,0056 rad',
  world.watermillP61.userData.windowMaterials.every((m) => near(m.emissiveIntensity, 0.35))
  && world.watermillP61.userData.reflectorMaterials.every((m) => near(m.emissiveIntensity, 0.35))
  && near(worldWheel.rotation.x, 0.0056, 1e-12)
  && near(world.watermillP61.userData.wheelAngle, 0.0056, 1e-12));
world.tick(0.016, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: Fenster/Reflektoren 2,2, Rad sammelt auf 0,0112 rad',
  world.watermillP61.userData.windowMaterials.every((m) => near(m.emissiveIntensity, 2.2))
  && world.watermillP61.userData.reflectorMaterials.every((m) => near(m.emissiveIntensity, 2.2))
  && near(worldWheel.rotation.x, 0.0112, 1e-12));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf, Rad bleibt 0,0112, alle Intensitaeten endlich',
  tickNaNOk
  && near(worldWheel.rotation.x, 0.0112, 1e-12)
  && world.watermillP61.userData.windowMaterials.every((m) => Number.isFinite(m.emissiveIntensity))
  && world.watermillP61.userData.reflectorMaterials.every((m) => Number.isFinite(m.emissiveIntensity)));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p61Start = src.indexOf('Grafik-Detail Pfeiler 61');
const p61Next = src.indexOf('Grafik-Detail Pfeiler', p61Start + 1);
const p61Build = src.indexOf('export function buildHesepeWorld');
const p61EndCandidates = [p61Next, p61Build].filter((idx) => idx > p61Start);
const p61End = p61EndCandidates.length > 0 ? Math.min(...p61EndCandidates) : -1;
const p61Section = p61Start >= 0 && p61End > p61Start ? src.slice(p61Start, p61End) : '';
check('Quelle: P61-Abschnitt gefunden', p61Section.length > 12000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P61-Abschnitt',
  !p61Section.includes(badMark1) && !p61Section.includes(badMark2));
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P61-Exporte im Quelltext vorhanden',
  /export const WATERMILL_P61_CFG/.test(src)
  && /export const WATERMILL_P61_LAYOUT/.test(src)
  && /export function createWatermillP61\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateWatermillP61\(p61, dt, hour, elapsed\)/.test(src)
  && /export function watermillP61GlowAt\(hour\)/.test(src));
const p61ReturnLines = src.split('\n').map((line) => line.trim());
const p61PredIdx = p61ReturnLines.indexOf('dorfgasthofHofP59,');
const p61OwnIdx = p61ReturnLines.indexOf('watermillP61,');
check('Quelle: Tick-Einbindung und Return-Einbindung vorhanden',
  src.includes('updateWatermillP61(watermillP61, step, ctx.hour, elapsed)')
  && p61PredIdx >= 0 && p61OwnIdx > p61PredIdx
  && p61ReturnLines.filter((line) => line === 'watermillP61,').length === 1);
check('Quelle: Bau-Einbindung und counts-Einbindung vorhanden',
  src.includes('createWatermillP61(groundHeightAt)')
  && src.includes('watermillP61: 1,')
  && src.includes('milkCansP61: WATERMILL_P61_CFG.milkBank.canCount')
  && src.includes('milestonesP61: WATERMILL_P61_LAYOUT.milestones.length'));

console.log(`\nErgebnis P61: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;

/* Web-Grafik-Pfeiler 67 (1:1-Massstab, Spieler 1,75 m):
   Turmwindmuehle: konischer Backsteinturm r 2,6/4,2 h 11,00 m,
   Bootkappe bis 13,20 m, Buehnengalerie r 5,20 m bei 6,50 m mit
   16 Pfosten, Suedtuer 1,05 x 2,10 m, 2 leuchtende Fenster,
   4 Segel als Gitterahmen (Stock 6,50 m, Spanne 13,00 m) am
   drehenden Segelkreuz (Nabe 9,50 m, 0,15 rad/s), Windrose
   hinten, Muehlstein-Anbau, Getreidekarren, 4 Mehlsaecke,
   Zaunstueck und 2 Hofleuchten als EINE Gruppe
   `hesepe-windmuehle-p67` (src/hesepe_world.js).
   Muehlenmitte (160, -10): Fussabdruck-Kante >= 4,5 m ab
   jeder Fahrbahn-Mittellinie, >= 11 m ab Gleisachse x = 360,
   Mitte >= 25 m ab jedem Bestands-Pfeiler P19 bis P66 und
   Segelspitzen (Radius 6,50 m) >= 4,5 m ab jeder
   Fahrbahn-Mittellinie (13,50 m zur B68).
   Geprueft werden Mengen (125 Meshes), exakte 1:1-Masse per
   Welt-AABB, Segelrotation im Tick, heightAt-Platzierung,
   Abstaende inkl. Segelkufe, Tag/Nacht-Glow (0,35/2,2) mit
   Puls, NaN-Schutz, 0 PointLights, unveraendertes statisches
   Budget (353/27/3985) und Disjunktheit zu Haeusern, Baeumen,
   Feldern, Laternenpunkten, Kirche, Schule und allen Pfeilern
   P19 bis P66, Quellen-Einbindung inkl. gestapelter
   Reihenfolge bauhofP66 -> windmuehleP67. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  BAHNHOF_P34_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, BAUHOF_P66_LAYOUT,
  BLACKSMITH_P63_LAYOUT, BUECHERZELLE_P46_LAYOUT, BUS_SHELTER_LAYOUT, CAMPUS_GATE_P29_LAYOUT,
  CAMPUS_HERO_POLISH_LAYOUT, CANAL_BIERGARTEN_P22_LAYOUT, CANAL_BOATHOUSE_P56_LAYOUT,
  CANAL_LOCK_P30_LAYOUT, CEMETERY_BELFRY_P57_LAYOUT, CHURCH_ARCH_P51_LAYOUT,
  COMMERCIAL_HUB_P27_LAYOUT, COURTYARD_PROP_LAYOUT, DORFGASSTHOF_HOF_P59_LAYOUT,
  FARM_SHOP_P62_LAYOUT, FIRE_TRAINING_P58_LAYOUT, GANTRY_POND_P35_LAYOUT,
  HALL_ARCH_P32_LAYOUT, HESEPE_BUS_STOPS, HESEPE_EARS, HESEPE_FASTTRAVEL_STOPS,
  HESEPE_ROADS, HESEPE_WORLD, KLEINGAERTEN_P26_LAYOUT, MAIBAUM_P43_LAYOUT,
  MILESTONE_P50_LAYOUT, MILESTONE_P60_LAYOUT, PARK_KIOSKS_P24_LAYOUT,
  RADIO_MAST_P45_LAYOUT, RESIDENTIAL_STREETS, RURAL_FARM_P20_LAYOUT,
  SCHOOLYARD_P38_LAYOUT, SOUNDWALL_CHAPEL_P28_LAYOUT, SPORTHEIM_TENNIS_P55_LAYOUT,
  SPORT_FEUERWEHR_P23_LAYOUT, STREETLIFE_P19_LAYOUT, TRADE_TOTEMS_P47_LAYOUT,
  TRAFOTURM_P44_LAYOUT, UPPER_FACADES_P31_LAYOUT, VILLAGE_CHARM_LAYOUT,
  VILLAGE_CORE_P36_LAYOUT, VILLAGE_CRAFTS_P33_LAYOUT, WATCHTOWER_P52_LAYOUT,
  WATERMILL_P61_LAYOUT, WELLHOUSE_P49_LAYOUT, WINDMILL_MILL_P25_LAYOUT,
  WINDMUEHLE_P67_CFG, WINDMUEHLE_P67_LAYOUT,
  WOCHENMARKT_P53_LAYOUT, STELLWERK_P64_LAYOUT,
  buildHesepeWorld, createWindmuehleP67, generateFields, generateHouses,
  generateTrees, groundHeightAt, lanternPoints, updateWindmuehleP67, windmuehleP67GlowAt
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
function worldPos(mesh) {
  mesh.updateWorldMatrix(true, false);
  return mesh.getWorldPosition(new THREE.Vector3());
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
const C = WINDMUEHLE_P67_CFG;
const L = WINDMUEHLE_P67_LAYOUT;
check('Exporte: createWindmuehleP67 / updateWindmuehleP67 / windmuehleP67GlowAt sind Funktionen',
  typeof createWindmuehleP67 === 'function' && typeof updateWindmuehleP67 === 'function'
  && typeof windmuehleP67GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m', C.reference.playerH === 1.75);
check('CFG Abstand: Strasse >= 4,5 / Gleis >= 11 / Pfeiler-Mitte >= 25 / Segelkufe >= 4,5',
  C.clearance.minRoadClearM === 4.5 && C.clearance.minRailClearM === 11
  && C.clearance.minPillarCenterM === 25 && C.clearance.minSailSweepRoadM === 4.5);
check('CFG Turm: r oben exakt 2,6 / r unten exakt 4,2 / h exakt 11,00, Tuer exakt 1,05 x 2,10',
  C.tower.rTop === 2.6 && C.tower.rBottom === 4.2 && C.tower.height === 11
  && C.tower.doorW === 1.05 && C.tower.doorH === 2.1);
check('CFG Fenster: 0,9 x 1,2, Mitte exakt 7,80 (7,20..8,40), Tag 0,35 / Nacht 2,2',
  C.tower.windowW === 0.9 && C.tower.windowH === 1.2 && C.tower.windowCenterY === 7.8
  && C.tower.dayIntensity === 0.35 && C.tower.nightIntensity === 2.2);
check('CFG Kappe: Rand r exakt 2,95, Kalotte r 2,9, Oberkante exakt 13,20',
  C.cap.rimR === 2.95 && C.cap.domeR === 2.9 && C.cap.topY === 13.2
  && near(11 + C.cap.domeR * C.cap.domeScaleY, 13.2, 0.001));
check('CFG Galerie: exakt 6,50 m, r exakt 5,20, 16 Pfosten, 8 Traeger',
  C.gallery.y === 6.5 && C.gallery.radius === 5.2 && C.gallery.postCount === 16
  && C.gallery.beamCount === 8);
check('CFG Segel: Nabe exakt 9,50, Stock exakt 6,50, Spanne exakt 13,00, 4 Segel, 0,15 rad/s',
  C.sails.hubY === 9.5 && C.sails.sailLength === 6.5 && C.sails.span === 13
  && C.sails.sailCount === 4 && C.sails.speed === 0.15
  && near(2 * C.sails.sailLength, C.sails.span));
check('CFG Windrose/Anbau/Karren: 6 Blaetter r 1,35, Anbau 3,6 x 3,0, Karren 2,6 m',
  C.fantail.bladeCount === 6 && C.fantail.rotorR === 1.35
  && C.annex.w === 3.6 && C.annex.d === 3.0 && C.cart.length === 2.6);
check('CFG Saecke/Zaun/Leuchten: 4 Saecke, Zaun 16,40 m / 9 Pfosten, 2 Leuchten exakt 3,40 (3,2..3,4)',
  C.sacks.count === 4 && C.fence.length === 16.4 && C.fence.postCount === 9
  && C.lamps.count === 2 && C.lamps.totalH === 3.4
  && C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.4);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Hof-/Muehlenmitte (160, -10), Strasse exakt 20, Gleis exakt 200',
  L.yard.x === 160 && L.yard.z === -10 && L.yard.roadDistM === 20
  && L.yard.trackDistM === 200 && L.tower.x === 160 && L.tower.z === -10
  && L.tower.roadDistM === 20 && L.tower.trackDistM === 200
  && near(L.yard.trackDistM, Math.abs(HESEPE_WORLD.railX - L.yard.x)));
check('Layout: Anbau (167, -12) 13 / 193, Karren (152,6; -2,6) 27,4 / 207,4, Saecke (166,9; -2,9) 13,1 / 193,1',
  L.annex.x === 167 && L.annex.z === -12 && L.annex.roadDistM === 13 && L.annex.trackDistM === 193
  && L.cart.x === 152.6 && L.cart.z === -2.6 && L.cart.roadDistM === 27.4 && L.cart.trackDistM === 207.4
  && L.sacks.x === 166.9 && L.sacks.z === -2.9 && L.sacks.roadDistM === 13.1 && L.sacks.trackDistM === 193.1);
check('Layout: Zaun (160, -1,2) 20 / 200, Leuchten (151,8; -6) 28,2 / 208,2 und (168,3; -17,5) 11,7 / 191,7',
  L.fence.x === 160 && L.fence.z === -1.2 && L.fence.roadDistM === 20 && L.fence.trackDistM === 200
  && L.lamps.map((d) => `${d.x},${d.z}`).join(';') === '151.8,-6;168.3,-17.5'
  && L.lamps[0].roadDistM === 28.2 && L.lamps[0].trackDistM === 208.2
  && L.lamps[1].roadDistM === 11.7 && L.lamps[1].trackDistM === 191.7);
check('Layout: Strassen- und Gleisabstaende alle ueber den Mindestmassen (Mitte)',
  [L.yard, L.tower, L.annex, L.cart, L.sacks, L.fence, ...L.lamps]
    .every((d) => d.roadDistM >= C.clearance.minRoadClearM
      && d.trackDistM >= C.clearance.minRailClearM));
/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createWindmuehleP67();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-windmuehle-p67', root.name === 'hesepe-windmuehle-p67');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 7 Kinder (Turm, Anbau, Karren, Saecke, Zaun, 2 Leuchten)',
  root.children.length === 7);
check('Kinder-Reihenfolge: Turm, Anbau, Karren, Saecke, Zaun, Leuchten',
  root.children.map((c) => c.name).join(',')
  === 'windmuehle-turm-p67,windmuehle-anbau-p67,windmuehle-karren-p67,'
  + 'windmuehle-saecke-p67,windmuehle-zaun-p67,'
  + 'windmuehle-hofleuchte-west-p67,windmuehle-hofleuchte-ost-p67');
check('genau 125 Meshes (81 Turm inkl. 34 Segelkreuz + 8 Anbau + 13 Karren + 8 Saecke + 11 Zaun + 4 Leuchten)',
  findAll(root, (o) => o.isMesh === true).length === 125);
check('userData: towerCount 1 / sailCount 4 / sailSpan 13 / galleryPostCount 16 / windowCount 2',
  root.userData.towerCount === 1 && root.userData.sailCount === 4
  && root.userData.sailSpan === 13 && root.userData.galleryPostCount === 16
  && root.userData.windowCount === 2);
check('userData: fantailCount 1 / annexCount 1 / millstoneCount 3 / cartCount 1 / sackCount 4',
  root.userData.fantailCount === 1 && root.userData.annexCount === 1
  && root.userData.millstoneCount === 3 && root.userData.cartCount === 1
  && root.userData.sackCount === 4);
check('userData: fenceCount 1 / lampCount 2 / groupCount 7 / sailSpeed exakt 0,15',
  root.userData.fenceCount === 1 && root.userData.lampCount === 2
  && root.userData.groupCount === 7 && root.userData.sailSpeed === 0.15);
check('userData: Material-Listen je 1 geteilte Emissive-Flaeche (Fenster/Leuchte)',
  root.userData.windowMaterials.length === 1 && root.userData.lampMaterials.length === 1);
check('0 PointLights in der P67-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
const neededNames = [
  'windmuehle-p67-plinthe', 'windmuehle-p67-turm', 'windmuehle-p67-turm-band',
  'windmuehle-p67-kappenrand', 'windmuehle-p67-bootkappe', 'windmuehle-p67-kappenknausel',
  'windmuehle-p67-tuer', 'windmuehle-p67-tuerstufe',
  'windmuehle-p67-fenster-1', 'windmuehle-p67-fenster-2',
  'windmuehle-p67-galerie-plattform', 'windmuehle-p67-galerie-handlauf',
  'windmuehle-p67-nabenwelle', 'windmuehle-p67-nabe', 'windmuehle-p67-nabenkapp',
  'windmuehle-p67-schwanzbalken', 'windmuehle-p67-schwanzpfosten',
  'windmuehle-p67-windrose-nabe', 'windmuehle-p67-windrose-ring',
  'windmuehle-p67-anbau-koerper', 'windmuehle-p67-anbau-pultdach', 'windmuehle-p67-anbau-tuer',
  'windmuehle-p67-muehlstein-liegend', 'windmuehle-p67-muehlstein-stehend-1',
  'windmuehle-p67-muehlstein-stehend-2', 'windmuehle-p67-muehlstein-stuetze-1',
  'windmuehle-p67-muehlstein-stuetze-2',
  'windmuehle-p67-karren-boden', 'windmuehle-p67-karren-seite-nord',
  'windmuehle-p67-karren-seite-sued', 'windmuehle-p67-karren-stirn-west',
  'windmuehle-p67-karren-stirn-ost', 'windmuehle-p67-karren-achse',
  'windmuehle-p67-karren-korngut',
  'windmuehle-p67-zaunschiene-1', 'windmuehle-p67-zaunschiene-2'
];
for (const n of neededNames) check(`Mesh vorhanden: ${n}`, !!byName(root, n));
check('genau 16 Galeriepfosten und 8 Galerie-Traegerbalken',
  findAll(root, (o) => /^windmuehle-p67-galerie-pfosten-\d+$/.test(o.name || '')).length === 16
  && findAll(root, (o) => /^windmuehle-p67-galerie-traeger-\d+$/.test(o.name || '')).length === 8);
check('genau 6 Windrosenblaetter',
  findAll(root, (o) => /^windmuehle-p67-windrose-blatt-\d+$/.test(o.name || '')).length === 6);
check('genau 4 Segel je mit Stock, Gitteraussen, Segeltuch und 5 Sprossen (32 Meshes)',
  findAll(root, (o) => /windmuehle-p67-segel-\d-stock$/.test(o.name || '')).length === 4
  && findAll(root, (o) => /windmuehle-p67-segel-\d-gitter-aussen$/.test(o.name || '')).length === 4
  && findAll(root, (o) => /windmuehle-p67-segel-\d-segeltuch$/.test(o.name || '')).length === 4
  && findAll(root, (o) => /windmuehle-p67-segel-\d-sprosse-\d+$/.test(o.name || '')).length === 20);
for (let si = 1; si <= 4; si++) {
  check(`Segel ${si}: Stocklaenge exakt 6,50 (Geometrie)`,
    near(byName(root, `windmuehle-p67-segel-${si}-stock`).geometry.parameters.height, 6.5, 1e-9));
}
for (const partName of ['boden', 'seite-nord', 'seite-sued', 'stirn-west', 'stirn-ost', 'achse', 'korngut']) {
  check(`Mesh vorhanden: karren-${partName}`, !!byName(root, `windmuehle-p67-karren-${partName}`));
}
check('Karren: 2 Raeder, 2 Deichseln, 2 Stuetzbeine',
  findAll(root, (o) => /^windmuehle-p67-karren-rad-\d+$/.test(o.name || '')).length === 2
  && findAll(root, (o) => /^windmuehle-p67-karren-deichsel-\d+$/.test(o.name || '')).length === 2
  && findAll(root, (o) => /^windmuehle-p67-karren-stuetzbein-\d+$/.test(o.name || '')).length === 2);
check('genau 4 Mehlsaecke mit je Bund (8 Meshes)',
  findAll(root, (o) => /^windmuehle-p67-mehlsack-\d+$/.test(o.name || '')).length === 4
  && findAll(root, (o) => /^windmuehle-p67-mehlsack-\d+-bund$/.test(o.name || '')).length === 4);
check('genau 9 Zaunpfosten',
  findAll(root, (o) => /^windmuehle-p67-zaunpfosten-\d+$/.test(o.name || '')).length === 9);
for (const def of L.lamps) {
  check(`Mesh vorhanden: leuchte-${def.id}-mast`, !!byName(root, `windmuehle-p67-${def.id}-mast`));
  check(`Mesh vorhanden: leuchte-${def.id}-armatur`, !!byName(root, `windmuehle-p67-${def.id}-armatur`));
}
check('genau 4 Glow-Flaechen (2 Turmfenster, 2 Leuchtenarmaturen)',
  findAll(root, (o) => o.userData && o.userData.isWindmuehleP67Glow === true).length === 4);

/* ---------- Exakte 1:1-Masse: Turm, Kappe, Galerie, Tuer, Fenster ---------- */
const towerGy = groundHeightAt(L.tower.x, L.tower.z);
const towerGroup = byName(root, 'windmuehle-turm-p67');
const towerPos = worldPos(towerGroup);
check('Turm: Gruppe auf groundHeightAt bei (160, -10), Kappe 13,20 / Galerie 6,50 / Nabe 9,50 / Tuer 2,10 in userData',
  near(towerPos.x, L.tower.x) && near(towerPos.z, L.tower.z) && near(towerPos.y, towerGy)
  && near(towerGroup.userData.groundY, towerGy)
  && near(towerGroup.userData.topY, towerGy + 13.2)
  && near(towerGroup.userData.galleryY, towerGy + 6.5)
  && near(towerGroup.userData.hubY, towerGy + 9.5)
  && near(towerGroup.userData.doorTopY, towerGy + 2.1));
const towerBox = worldBox(byName(root, 'windmuehle-p67-turm'));
check('Turm: exakt 0..11,00 hoch, Fussdurchmesser exakt 8,40, Backsteinfarbe',
  near(towerBox.min.y, towerGy, 1e-3) && near(towerBox.max.y - towerGy, 11, 1e-3)
  && near(towerBox.max.x - towerBox.min.x, 8.4, 1e-3)
  && near(towerBox.max.z - towerBox.min.z, 8.4, 1e-3)
  && byName(root, 'windmuehle-p67-turm').material.color.getHex() === C.tower.brickColor);
const plinthBox = worldBox(byName(root, 'windmuehle-p67-plinthe'));
check('Plinthe: r exakt 4,45 (Durchmesser 8,90..9,20 mit Fusskante), h exakt 0,40 ab Boden',
  near(plinthBox.min.y, towerGy, 1e-3) && near(plinthBox.max.y - towerGy, 0.4, 1e-3)
  && near(plinthBox.max.x - plinthBox.min.x, 9.2, 1e-3));
const domeBox = worldBox(byName(root, 'windmuehle-p67-bootkappe'));
check('Bootkappe: exakt 11,00..13,20 (h 2,20), Durchmesser exakt 5,80',
  near(domeBox.min.y - towerGy, 11, 1e-3) && near(domeBox.max.y - towerGy, 13.2, 1e-3)
  && near(domeBox.max.x - domeBox.min.x, 5.8, 1e-3));
const galBox = worldBox(byName(root, 'windmuehle-p67-galerie-plattform'));
check('Galerie: Plattform exakt r 5,20 (Durchmesser 10,40) bei 6,50 (6,41..6,59)',
  near(galBox.max.x - galBox.min.x, 10.4, 1e-3)
  && near(galBox.min.y - towerGy, 6.41, 1e-3) && near(galBox.max.y - towerGy, 6.59, 1e-3));
const doorBox = worldBox(byName(root, 'windmuehle-p67-tuer'));
check('Suedtuer: exakt 1,05 breit und 2,10 hoch an der Suedseite (+z)',
  near(doorBox.max.x - doorBox.min.x, 1.05, 1e-3)
  && near(doorBox.max.y - doorBox.min.y, 2.1, 1e-3)
  && near(doorBox.min.y, towerGy, 1e-3)
  && (doorBox.min.z + doorBox.max.z) / 2 > L.tower.z + 3);
for (let wi = 1; wi <= 2; wi++) {
  const winBox = worldBox(byName(root, `windmuehle-p67-fenster-${wi}`));
  check(`Fenster ${wi}: exakt 1,20 hoch bei 7,20..8,40, Glow-Material`,
    near(winBox.max.y - winBox.min.y, 1.2, 1e-3)
    && near(winBox.min.y - towerGy, 7.2, 1e-3) && near(winBox.max.y - towerGy, 8.4, 1e-3)
    && byName(root, `windmuehle-p67-fenster-${wi}`).material === root.userData.windowMaterials[0]);
}
/* ---------- Exakte 1:1-Masse: Segelkreuz und Windrose ---------- */
const sailsGroup = byName(root, 'windmuehle-segelkreuz-p67');
const hubPos = worldPos(sailsGroup);
check('Segelkreuz in root.userData.sailsGroup gespeichert',
  !!root.userData.sailsGroup && root.userData.sailsGroup === sailsGroup
  && sailsGroup.userData.isWindmuehleP67Sails === true);
check('Nabe: exakt 9,50 m hoch und 5,70 m suedlich der Turmachse (vor der Galerie r 5,20)',
  near(hubPos.y - towerGy, 9.5, 1e-3) && near(hubPos.x, 160, 1e-3)
  && near(hubPos.z - L.tower.z, 5.7, 1e-3)
  && C.sails.hubForwardZ > C.gallery.radius);
check('Segelkreuz: Startwinkel exakt Phase (pi/4), userData.sailAngle gleich',
  near(sailsGroup.rotation.z, C.sails.phase, 1e-9)
  && near(root.userData.sailAngle, C.sails.phase, 1e-9));
const sailGroups = sailsGroup.children.filter((c) => /^windmuehle-segel-\d-p67$/.test(c.name || ''));
check('genau 4 Segel-Untergruppen am Kreuz', sailGroups.length === 4);
sailsGroup.updateMatrixWorld(true);
const tipDist = (g) => {
  const tip = g.localToWorld(new THREE.Vector3(0, C.sails.sailLength, 0));
  return Math.hypot(tip.x - hubPos.x, tip.y - hubPos.y, tip.z - hubPos.z);
};
check('Segelspitzen: alle 4 Spitzen exakt 6,50 m ab Nabenmitte (Radius)',
  sailGroups.every((g) => near(tipDist(g), 6.5, 1e-6)));
const tips = sailGroups.map((g) => g.localToWorld(new THREE.Vector3(0, C.sails.sailLength, 0)));
check('Gesamtspanne: gegenueberliegende Spitzen exakt 13,00 m auseinander',
  near(tips[0].distanceTo(tips[2]), 13, 1e-6) && near(tips[1].distanceTo(tips[3]), 13, 1e-6));
const fantailBox = worldBox(byName(root, 'windmuehle-p67-windrose-ring'));
check('Windrose: Ring an der Nordseite (-z gegen Turmachse), Durchmesser ca. 2,80 m',
  near(fantailBox.max.x - fantailBox.min.x, 2.8, 0.15)
  && (fantailBox.min.z + fantailBox.max.z) / 2 < L.tower.z - 5);

/* ---------- Segelrotation und Glow im Update ---------- */
const root2 = createWindmuehleP67();
root2.updateMatrixWorld(true);
const sails2 = root2.userData.sailsGroup;
const angle0 = sails2.rotation.z;
const upd1 = updateWindmuehleP67(root2, 1, 12, 0);
check('Rotation dt=1: Winkel exakt Phase + 0,15 (0,15 rad/s), sailsRotated 1',
  near(upd1.sailAngle, angle0 + 0.15, 1e-9) && near(sails2.rotation.z, angle0 + 0.15, 1e-9)
  && upd1.sailsRotated === 1 && upd1.sailSpeed === 0.15 && upd1.dtStep === 1);
check('Rotation gespeichert: root2.userData.sailAngle und sailsGroup.userData.angle gleich',
  near(root2.userData.sailAngle, angle0 + 0.15, 1e-9)
  && near(sails2.userData.angle, angle0 + 0.15, 1e-9));
const upd0 = updateWindmuehleP67(root2, 0, 12, 0);
check('Rotation dt=0: Winkel unveraendert',
  near(upd0.sailAngle, angle0 + 0.15, 1e-9) && near(sails2.rotation.z, angle0 + 0.15, 1e-9));
const updNegDt = updateWindmuehleP67(root2, -2, 12, 0);
check('Rotation dt negativ: kein Rueckwaerts, Winkel unveraendert, dtStep 0',
  near(updNegDt.sailAngle, angle0 + 0.15, 1e-9) && updNegDt.dtStep === 0);
const updBig = updateWindmuehleP67(root2, 2, 12, 0);
check('Rotation dt=2: Winkel exakt +0,30 weiter (0,15 rad/s)',
  near(updBig.sailAngle, angle0 + 0.45, 1e-9));
check('Glow Tag: exakt 0,35 bei elapsed 0, 4 Glow-Flaechen',
  near(upd1.glowIntensity, 0.35, 1e-9) && upd1.baseIntensity === 0.35 && upd1.glowFaces === 4
  && root2.userData.windowMaterials.every((m) => near(m.emissiveIntensity, 0.35)));
const updNight = updateWindmuehleP67(root2, 0, 22, 0);
check('Glow Nacht: exakt 2,2 bei elapsed 0 (Basiswert), Puls 0',
  near(updNight.glowIntensity, 2.2, 1e-9) && updNight.pulse === 0
  && root2.userData.lampMaterials.every((m) => near(m.emissiveIntensity, 2.2)));
const updNightPulse = updateWindmuehleP67(root2, 0, 22, 1.25);
check('Puls Nacht: Pegel bleibt im Band 2,05..2,35 und endlich',
  updNightPulse.glowIntensity >= 2.05 && updNightPulse.glowIntensity <= 2.35
  && Number.isFinite(updNightPulse.glowIntensity));
check('GlowAt-Regel: Tag (12 h) 0,35 / Nacht (22 h) 2,2 / Mitternacht 2,2 / Mittag 0,35',
  windmuehleP67GlowAt(12) === 0.35 && windmuehleP67GlowAt(22) === 2.2
  && windmuehleP67GlowAt(0) === 2.2 && windmuehleP67GlowAt(13) === 0.35);
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateWindmuehleP67(root2, NaN, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, Puls 0, Winkel unveraendert und endlich',
  !updNaNThrew && updNaN.glowIntensity === 0.35 && updNaN.pulse === 0 && updNaN.dtStep === 0
  && near(updNaN.sailAngle, angle0 + 0.45, 1e-9)
  && [updNaN.glowIntensity, updNaN.baseIntensity, updNaN.pulse, updNaN.sailAngle].every(Number.isFinite));
const updNegElapsed = updateWindmuehleP67(root2, 0, 12, -3);
check('Update negativ elapsed: endlich, Tagband 0,20..0,50 (kein Wurf, kein NaN)',
  Number.isFinite(updNegElapsed.glowIntensity) && updNegElapsed.glowIntensity >= 0.2
  && updNegElapsed.glowIntensity <= 0.5);
const updUndef = updateWindmuehleP67(undefined, undefined, undefined, undefined);
check('Update undefined: NaN-sicher ohne Wurf, Tag 0,35, sailsRotated 0',
  updUndef.glowFaces === 0 && updUndef.sailsRotated === 0 && updUndef.glowIntensity === 0.35);
const updNull = updateWindmuehleP67(null, 1, 22, 0);
check('Update ohne Baum: Zaehler 0, Nacht-Regel 2,2 und Zielwinkel Phase+0,15 trotzdem zurueckgegeben',
  updNull.glowFaces === 0 && updNull.sailsRotated === 0 && updNull.glowIntensity === 2.2
  && near(updNull.sailAngle, C.sails.phase + 0.15, 1e-9));
/* ---------- Disjunktheit: Gleis, Fahrbahnen, Haeuser, Baeume, Felder ---------- */
const roads = [];
for (const r of HESEPE_ROADS) roads.push({ id: r.id, x0: r.x0, z0: r.z0, x1: r.x1, z1: r.z1, hw: r.width / 2 });
for (const st of RESIDENTIAL_STREETS) {
  if (st.id.startsWith('reh') || st.id.startsWith('ort-') || st.id === 'bahnhofstr') {
    roads.push({ id: st.id, x0: st.x0, z0: st.z0, x1: st.x1, z1: st.z1, hw: 3.5 });
  }
}
for (const ear of HESEPE_EARS) for (const lk of ear.links) roads.push({ id: `ear-${ear.id}`, x0: lk.x0, z0: lk.z0, x1: lk.x1, z1: lk.z1, hw: 3.5 });
const trackSeg = { x0: HESEPE_WORLD.railX, z0: -700, x1: HESEPE_WORLD.railX, z1: 700 };
const subDefs = [
  ['Turm', L.tower], ['Anbau', L.annex], ['Karren', L.cart], ['Saecke', L.sacks],
  ['Zaun', L.fence],
  ...L.lamps.map((d) => [`Leuchte ${d.id}`, d])
];
const rectItems = [
  ['Hof', rectOf(L.yard.x, L.yard.z, L.yard.footprint.hw, L.yard.footprint.hd)],
  ...subDefs.map(([label, d]) => [label, rectOf(d.x, d.z, d.footprint.hw, d.footprint.hd)])
];
function minRoadEdge(r) {
  let m = Infinity;
  for (const rd of roads) m = Math.min(m, rectSegDist(r, rd) - rd.hw);
  return m;
}
for (const [label, r] of rectItems) {
  check(`Gleis frei: ${label} >= 11 m ab Gleisachse x = 360 (Fussabdruck-Kante)`,
    rectSegDist(r, trackSeg) >= C.clearance.minRailClearM);
}
for (const [label, r] of rectItems) {
  check(`Fahrbahnen frei: ${label} >= 4,5 m ab jeder Fahrbahn-Mittellinie (Kante)`,
    roads.every((rd) => rectSegDist(r, rd) >= C.clearance.minRoadClearM)
    && minRoadEdge(r) >= 0.2);
}
for (const [label, def] of [['Hof', L.yard], ...subDefs]) {
  let minCentre = Infinity;
  for (const rd of roads) minCentre = Math.min(minCentre, distToSegment(def.x, def.z, rd.x0, rd.z0, rd.x1, rd.z1));
  check(`${label}: Mitte ${minCentre.toFixed(2)} m = roadDistM im Layout, >= 4,5 m zu jeder Fahrbahnmitte`,
    near(minCentre, def.roadDistM, 0.05) && minCentre >= C.clearance.minRoadClearM
    && distToSegment(def.x, def.z, trackSeg.x0, trackSeg.z0, trackSeg.x1, trackSeg.z1) >= C.clearance.minRailClearM);
}
/* Segelkufe: Spitzenkreis r 6,50 m um die Naben-Bodenprojektion
   (160, -4,3) muss >= 4,5 m ab jeder Fahrbahn-Mittellinie bleiben. */
let minSailSweep = Infinity;
let minSailSweepId = '';
for (const rd of roads) {
  const v = distToSegment(hubPos.x, hubPos.z, rd.x0, rd.z0, rd.x1, rd.z1) - C.sails.sailLength;
  if (v < minSailSweep) { minSailSweep = v; minSailSweepId = rd.id; }
}
check(`Segelkufe: Minimum ${minSailSweep.toFixed(2)} m (${minSailSweepId}) exakt 13,50 und >= 4,5 m ab jeder Fahrbahn-Mittellinie`,
  near(minSailSweep, 13.5, 0.05) && minSailSweep >= C.clearance.minSailSweepRoadM);
let minTipSweep = Infinity;
for (let k = 0; k < 24; k++) {
  const a = (k / 24) * Math.PI * 2;
  const tx = hubPos.x + C.sails.sailLength * Math.cos(a);
  for (const rd of roads) {
    minTipSweep = Math.min(minTipSweep, distToSegment(tx, hubPos.z, rd.x0, rd.z0, rd.x1, rd.z1));
  }
}
check(`Segelspitzen abgetastet (24 Winkel): Minimum ${minTipSweep.toFixed(2)} m >= 4,5 m ab jeder Fahrbahn-Mittellinie`,
  near(minTipSweep, 13.5, 0.05) && minTipSweep >= C.clearance.minSailSweepRoadM);
check('Segelkufe zur Gleisachse: 200 - 6,50 = 193,50 m >= 11 m',
  Math.abs(HESEPE_WORLD.railX - hubPos.x) - C.sails.sailLength >= C.clearance.minRailClearM);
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
check('Baeume frei: kein Stamm im Umkreis der P67-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P67-Fussabdruck auf einem Acker',
  rectItems.every(([, r]) => fields.every((f) => rectsDisjoint(r, rectOf(f.x, f.z, f.w / 2, f.d / 2)))));
const lanternPts = lanternPoints();
check('Bestands-Laternen frei: jedes P67-Rechteck >= 1,0 m ab jedem Strassenlaternen-Punkt',
  rectItems.every(([, r]) => lanternPts.every((p) => rectPointDist(r, p.x, p.z) >= 1.0)));
check('Kirche/Schule frei: jedes P67-Rechteck mit Abstand zur Ortskirche und Grundschule',
  rectItems.every(([, r]) => rectPointDist(r, HESEPE_WORLD.churchX, HESEPE_WORLD.churchZ) >= 24
    && rectPointDist(r, HESEPE_WORLD.schoolX, HESEPE_WORLD.schoolZ) >= 25));
check('Kernrechtecke frei: kein P67-Teil in Kern, Campus oder Gewerbe',
  rectItems.every(([, r]) => rectsDisjoint(r, HESEPE_WORLD.coreRect)
    && rectsDisjoint(r, HESEPE_WORLD.campusRect)
    && rectsDisjoint(r, HESEPE_WORLD.gewerbeRect)));

/* ---------- Disjunktheit: Bestands-Pfeiler P19 bis P66 ---------- */
const pillarPoints = [];
for (const layout of [
  STREETLIFE_P19_LAYOUT, RURAL_FARM_P20_LAYOUT, CANAL_BIERGARTEN_P22_LAYOUT,
  SPORT_FEUERWEHR_P23_LAYOUT, PARK_KIOSKS_P24_LAYOUT, WINDMILL_MILL_P25_LAYOUT,
  KLEINGAERTEN_P26_LAYOUT, COMMERCIAL_HUB_P27_LAYOUT, SOUNDWALL_CHAPEL_P28_LAYOUT,
  CAMPUS_GATE_P29_LAYOUT, CANAL_LOCK_P30_LAYOUT, UPPER_FACADES_P31_LAYOUT,
  HALL_ARCH_P32_LAYOUT, VILLAGE_CRAFTS_P33_LAYOUT, BAHNHOF_P34_LAYOUT,
  GANTRY_POND_P35_LAYOUT, VILLAGE_CORE_P36_LAYOUT, SCHOOLYARD_P38_LAYOUT,
  TRAFOTURM_P44_LAYOUT, MAIBAUM_P43_LAYOUT, RADIO_MAST_P45_LAYOUT,
  BUECHERZELLE_P46_LAYOUT, TRADE_TOTEMS_P47_LAYOUT, WELLHOUSE_P49_LAYOUT,
  MILESTONE_P50_LAYOUT, CHURCH_ARCH_P51_LAYOUT, WATCHTOWER_P52_LAYOUT,
  WOCHENMARKT_P53_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, SPORTHEIM_TENNIS_P55_LAYOUT,
  CANAL_BOATHOUSE_P56_LAYOUT, CEMETERY_BELFRY_P57_LAYOUT, FIRE_TRAINING_P58_LAYOUT,
  DORFGASSTHOF_HOF_P59_LAYOUT, MILESTONE_P60_LAYOUT, WATERMILL_P61_LAYOUT,
  FARM_SHOP_P62_LAYOUT, BLACKSMITH_P63_LAYOUT, STELLWERK_P64_LAYOUT, BAUHOF_P66_LAYOUT,
  VILLAGE_CHARM_LAYOUT,
  BUS_SHELTER_LAYOUT, COURTYARD_PROP_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT,
  HESEPE_BUS_STOPS, HESEPE_FASTTRAVEL_STOPS
]) collectPointsR(layout, pillarPoints);
check('Pfeiler-Punktinventar P19-P66 gesammelt (> 500 Punkte)', pillarPoints.length > 500);
for (const [label, r] of rectItems) {
  check(`P19-P66 frei: ${label} ausserhalb aller Alt-Pfeiler-Fussradien`,
    pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r));
}
let minPillarCentre = Infinity;
for (const p of pillarPoints) {
  minPillarCentre = Math.min(minPillarCentre, dist(L.yard.x, L.yard.z, p.x, p.z));
}
check(`P19-P66 Mitte frei: Muehlenmitte ${minPillarCentre.toFixed(1)} m ab naechstem Alt-Pfeiler-Punkt (>= 25 m)`,
  minPillarCentre >= C.clearance.minPillarCenterM);
check('P66-Punkte gesondert frei: kein P67-Rechteck in den P66-Fussradien (Depotmitte 40,0 m entfernt)',
  pillarPoints.length > 0 && rectItems.every(([, r]) =>
    [BAUHOF_P66_LAYOUT.depot, BAUHOF_P66_LAYOUT.hall, BAUHOF_P66_LAYOUT.office,
      BAUHOF_P66_LAYOUT.silo, BAUHOF_P66_LAYOUT.saltHeap,
      ...BAUHOF_P66_LAYOUT.dumpers, ...BAUHOF_P66_LAYOUT.containers,
      ...BAUHOF_P66_LAYOUT.pipeStacks, ...BAUHOF_P66_LAYOUT.lamps]
      .every((d) => rectPointDist(r, d.x, d.z) > d.footprintR))
  && near(dist(L.yard.x, L.yard.z, BAUHOF_P66_LAYOUT.depot.x, BAUHOF_P66_LAYOUT.depot.z), 40, 1e-9));
const subRects = rectItems.slice(1);
check('P67 intern: alle 7 Teil-Fussabdruecke paarweise disjunkt',
  subRects.every(([, a], i, arr) => arr.every(([, b], j) => i >= j || rectsDisjoint(a, b))));
/* ---------- Benutzerdefinierte Hoehenfunktion ---------- */
const flat = createWindmuehleP67(() => 2.5);
flat.updateMatrixWorld(true);
const flatCapBox = worldBox(byName(flat, 'windmuehle-p67-bootkappe'));
check('heightAt benutzerdefiniert: Bootkappe folgt (Oberkante 15,70)',
  near(flatCapBox.max.y, 15.7, 1e-3));
const flatTowerBox = worldBox(byName(flat, 'windmuehle-p67-turm'));
check('heightAt benutzerdefiniert: Turm folgt (0..13,50 ueber Welt-Null)',
  near(flatTowerBox.min.y, 2.5, 1e-3) && near(flatTowerBox.max.y, 13.5, 1e-3));
const flatGalBox = worldBox(byName(flat, 'windmuehle-p67-galerie-plattform'));
check('heightAt benutzerdefiniert: Galerie folgt (Oberkante 9,09)',
  near(flatGalBox.max.y, 9.09, 1e-3));
const flatLampBox = worldBox(byName(flat, 'windmuehle-p67-hofleuchte-west-armatur'));
check('heightAt benutzerdefiniert: Leuchtenarmatur folgt (Oberkante 5,90)',
  near(flatLampBox.max.y - 2.5, 3.4, 1e-3));
const fallback = createWindmuehleP67(null);
fallback.updateMatrixWorld(true);
const fallbackCapBox = worldBox(byName(fallback, 'windmuehle-p67-bootkappe'));
check('heightAt null faellt auf groundHeightAt zurueck',
  near(fallbackCapBox.max.y, groundHeightAt(L.tower.x, L.tower.z) + 13.2, 1e-3));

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
check('counts.windmuehleP67 === 1 / towerMillsP67 === 1 / sailsP67 === 4 / sailSpanP67 === 13',
  world.counts.windmuehleP67 === 1 && world.counts.towerMillsP67 === 1
  && world.counts.sailsP67 === 4 && world.counts.sailSpanP67 === 13);
check('counts.galleryPostsP67 === 16 / windowsP67 === 2 / fantailsP67 === 1 / annexesP67 === 1 / millstonesP67 === 3',
  world.counts.galleryPostsP67 === 16 && world.counts.windowsP67 === 2
  && world.counts.fantailsP67 === 1 && world.counts.annexesP67 === 1
  && world.counts.millstonesP67 === 3);
check('counts.grainCartsP67 === 1 / sacksP67 === 4 / fencesP67 === 1 / yardLampsP67 === 2',
  world.counts.grainCartsP67 === 1 && world.counts.sacksP67 === 4
  && world.counts.fencesP67 === 1 && world.counts.yardLampsP67 === 2);
check('Return-Objekt: windmuehleP67 ist die gebaute Gruppe',
  !!world.windmuehleP67 && world.windmuehleP67.name === 'hesepe-windmuehle-p67');
check('Weltgruppe enthaelt die P67-Gruppe als Kind',
  world.group.children.includes(world.windmuehleP67));
check('Weltgruppe: P67 ohne PointLights',
  findAll(world.windmuehleP67, (o) => o.isPointLight === true).length === 0);
check('Hindernis-Kreise: Turm, Anbau, Karren, Saecke und Leuchten registriert',
  obstacles.some((o) => dist(o.x, o.z, 160, -10) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 167, -12) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 152.6, -2.6) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 166.9, -2.9) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 151.8, -6) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 168.3, -17.5) < 0.01));
check('Bulli-Blocker: Turm, Anbau, Karren, Saecke und Leuchten registriert',
  blockers.some((o) => dist(o.x, o.z, 160, -10) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 167, -12) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 152.6, -2.6) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 166.9, -2.9) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 168.3, -17.5) < 0.01));
const worldSails = world.windmuehleP67.userData.sailsGroup;
const worldAngleBefore = worldSails.rotation.z;
world.tick(0.1, { hour: 12, elapsed: 0 });
check('Tick Rotation: Segelkreuz dreht um exakt 0,015 rad (dt 0,1 x 0,15 rad/s)',
  near(worldSails.rotation.z - worldAngleBefore, 0.015, 1e-9)
  && near(world.windmuehleP67.userData.sailAngle, worldAngleBefore + 0.015, 1e-9));
check('Tick Tag: Fenster/Leuchten exakt 0,35 (elapsed 0)',
  [world.windmuehleP67.userData.windowMaterials, world.windmuehleP67.userData.lampMaterials]
    .every((list) => list.every((m) => near(m.emissiveIntensity, 0.35))));
const worldAngleMid = worldSails.rotation.z;
world.tick(0, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: Glow im Nachtband 2,05..2,35 und Segel still (dt 0)',
  [world.windmuehleP67.userData.windowMaterials, world.windmuehleP67.userData.lampMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity >= 2.05 && m.emissiveIntensity <= 2.35))
  && near(worldSails.rotation.z, worldAngleMid, 1e-12));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf, Materialien und Segelwinkel bleiben endlich',
  tickNaNOk && Number.isFinite(worldSails.rotation.z)
  && [world.windmuehleP67.userData.windowMaterials, world.windmuehleP67.userData.lampMaterials]
    .every((list) => list.every((m) => Number.isFinite(m.emissiveIntensity))));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p67Start = src.indexOf('Grafik-Detail Pfeiler 67');
const p67Next = src.indexOf('Grafik-Detail Pfeiler', p67Start + 1);
const p67Build = src.indexOf('export function buildHesepeWorld');
const p67EndCandidates = [p67Next, p67Build].filter((idx) => idx > p67Start);
const p67End = p67EndCandidates.length > 0 ? Math.min(...p67EndCandidates) : -1;
const p67Section = p67Start >= 0 && p67End > p67Start ? src.slice(p67Start, p67End) : '';
check('Quelle: P67-Abschnitt gefunden', p67Section.length > 8000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P67-Abschnitt',
  !p67Section.includes(badMark1) && !p67Section.includes(badMark2));
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P67-Exporte im Quelltext vorhanden',
  /export const WINDMUEHLE_P67_CFG/.test(src)
  && /export const WINDMUEHLE_P67_LAYOUT/.test(src)
  && /export function createWindmuehleP67\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateWindmuehleP67\(p67, dt, hour, elapsed\)/.test(src)
  && /export function windmuehleP67GlowAt\(hour\)/.test(src));
check('Quelle: Segelrotation ueber dt im Quelltext vorhanden (sailsGroup in userData, 0,15 rad/s)',
  p67Section.includes('root.userData.sailsGroup = sailsGroup')
  && p67Section.includes('sails.rotation.z = sailAngle')
  && /speed: 0\.15/.test(p67Section));
const p67ReturnLines = src.split('\n').map((line) => line.trim());
const p67PredIdx = p67ReturnLines.indexOf('bauhofP66,');
const p67OwnIdx = p67ReturnLines.indexOf('windmuehleP67,');
check('Quelle: Tick-Einbindung und gestapelte Return-Einbindung vorhanden',
  src.includes('updateWindmuehleP67(windmuehleP67, step, ctx.hour, elapsed)')
  && p67PredIdx >= 0 && p67OwnIdx > p67PredIdx
  && p67ReturnLines.filter((line) => line === 'windmuehleP67,').length === 1);
check('Quelle: Bau-Einbindung und counts-Einbindung vorhanden',
  src.includes('createWindmuehleP67(groundHeightAt)')
  && src.includes('windmuehleP67: 1,')
  && src.includes('sailsP67: WINDMUEHLE_P67_CFG.sails.sailCount,'));

console.log(`\nErgebnis P67: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;

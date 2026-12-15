/* Web-Grafik-Pfeiler 68 (1:1-Massstab, Spieler 1,75 m):
   Freibad: Becken 20 x 10 m (Rand 0,45 m hoch, 0,40 m stark),
   Wasser 19,2 x 9,2 m bei 0,32 m, 4 Bahnenlinien,
   3 Startbloecke 0,5 x 0,6 m und 0,75 m hoch, Sprungturm
   mit Plattform bei 3,00 m, Brett 2,50 m und Leiter,
   Rettungsschwimmerstuhl mit Sitz bei 2,20 m, 3 Kabinen
   1,2 x 1,2 m und 2,30 m hoch mit Tueren, Dusche als
   Rohrbogen, Beachvolleyball auf Sandplatz (Pfosten 2,24 m),
   Sonnendeck-Platten, Zaun 1,80 m als Umfang 34 x 28 m mit
   Torluecke, Eingangsschild und 3 Badleuchten (Koepfe bis
   3,00 m) als EINE Gruppe `hesepe-freibad-p68`
   (src/hesepe_world.js). Anlage bei (55, 105):
   Fussabdruck-Kante >= 4,5 m ab jeder Fahrbahn-Mittellinie,
   >= 11 m ab Gleisachse x = 360, Mitte >= 25 m ab jedem
   Bestands-Pfeiler-Punkt P19 bis P66. Geprueft werden
   Mengen (102 Meshes), exakte 1:1-Masse per Welt-AABB,
   heightAt-Platzierung, Abstaende, Tag/Nacht-Glow
   (0,35/2,2) mit Puls, NaN-Schutz, 0 PointLights,
   unveraendertes statisches Budget (353/27/3985) und
   Disjunktheit zu Haeusern, Baeumen, Feldern,
   Laternenpunkten, Kirche, Schule und allen Pfeilern
   P19 bis P66, Quellen-Einbindung inkl. gestapelter
   Reihenfolge bauhofP66 -> freibadP68. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  BAHNHOF_P34_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, BAUHOF_P66_LAYOUT,
  BLACKSMITH_P63_LAYOUT, BUECHERZELLE_P46_LAYOUT, BUS_SHELTER_LAYOUT, CAMPUS_GATE_P29_LAYOUT,
  CAMPUS_HERO_POLISH_LAYOUT, CANAL_BIERGARTEN_P22_LAYOUT, CANAL_BOATHOUSE_P56_LAYOUT,
  CANAL_LOCK_P30_LAYOUT, CEMETERY_BELFRY_P57_LAYOUT, CHURCH_ARCH_P51_LAYOUT,
  COMMERCIAL_HUB_P27_LAYOUT, COURTYARD_PROP_LAYOUT, DORFGASSTHOF_HOF_P59_LAYOUT,
  FARM_SHOP_P62_LAYOUT, FIRE_TRAINING_P58_LAYOUT, FREIBAD_P68_CFG, FREIBAD_P68_LAYOUT,
  GANTRY_POND_P35_LAYOUT, HALL_ARCH_P32_LAYOUT, HESEPE_BUS_STOPS, HESEPE_EARS, HESEPE_FASTTRAVEL_STOPS,
  HESEPE_ROADS, HESEPE_WORLD, KLEINGAERTEN_P26_LAYOUT, MAIBAUM_P43_LAYOUT,
  MILESTONE_P50_LAYOUT, MILESTONE_P60_LAYOUT, PARK_KIOSKS_P24_LAYOUT,
  RADIO_MAST_P45_LAYOUT, RESIDENTIAL_STREETS, RURAL_FARM_P20_LAYOUT,
  SCHOOLYARD_P38_LAYOUT, SOUNDWALL_CHAPEL_P28_LAYOUT, SPORTHEIM_TENNIS_P55_LAYOUT,
  SPORT_FEUERWEHR_P23_LAYOUT, STREETLIFE_P19_LAYOUT, TRADE_TOTEMS_P47_LAYOUT,
  TRAFOTURM_P44_LAYOUT, UPPER_FACADES_P31_LAYOUT, VILLAGE_CHARM_LAYOUT,
  VILLAGE_CORE_P36_LAYOUT, VILLAGE_CRAFTS_P33_LAYOUT, WATCHTOWER_P52_LAYOUT,
  WATERMILL_P61_LAYOUT, WELLHOUSE_P49_LAYOUT, WINDMILL_MILL_P25_LAYOUT,
  WOCHENMARKT_P53_LAYOUT, STELLWERK_P64_LAYOUT,
  buildHesepeWorld, createFreibadP68, freibadP68GlowAt, generateFields, generateHouses,
  generateTrees, groundHeightAt, lanternPoints, updateFreibadP68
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
const C = FREIBAD_P68_CFG;
const L = FREIBAD_P68_LAYOUT;
check('Exporte: createFreibadP68 ist Funktion', typeof createFreibadP68 === 'function');
check('Exporte: updateFreibadP68 ist Funktion', typeof updateFreibadP68 === 'function');
check('Exporte: freibadP68GlowAt ist Funktion', typeof freibadP68GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m', C.reference.playerH === 1.75);
check('CFG Abstand: Strasse >= 4,5 / Gleis >= 11 / Pfeiler-Mitte >= 25',
  C.clearance.minRoadClearM === 4.5 && C.clearance.minRailClearM === 11
  && C.clearance.minPillarCenterM === 25);
check('CFG Becken: 20 x 10, Rand exakt 0,45 hoch und 0,40 stark, Wasser exakt 19,2 x 9,2 bei 0,32, 4 Bahnenlinien',
  C.pool.w === 20 && C.pool.d === 10 && C.pool.rimH === 0.45 && C.pool.rimTopY === 0.45
  && C.pool.rimT === 0.4 && C.pool.waterW === 19.2 && C.pool.waterD === 9.2
  && C.pool.waterTopY === 0.32 && C.pool.waterBottomY === 0.26
  && C.pool.laneCount === 4 && C.pool.laneLength === 18 && C.pool.laneTopY === 0.35);
check('CFG Startbloecke: 3 Stueck, exakt 0,5 x 0,6, exakt 0,75 hoch',
  C.startingBlock.count === 3 && C.startingBlock.sizeX === 0.5
  && C.startingBlock.sizeZ === 0.6 && C.startingBlock.height === 0.75);
check('CFG Sprungturm: Plattform exakt 3,00, Brett exakt 2,50 lang, 5 Leiterstufen',
  C.divingTower.platformY === 3.0 && C.divingTower.platformSize === 1.8
  && C.divingTower.boardLength === 2.5 && C.divingTower.boardWidth === 0.5
  && C.divingTower.boardBottomY === 3.0 && C.divingTower.boardTopY === 3.08
  && C.divingTower.stepCount === 5);
check('CFG Stuhl/Kabinen: Sitz exakt 2,20, 3 Kabinen exakt 1,2 x 1,2 und 2,30 hoch, Tuer 0,7 x 1,9',
  C.lifeguardChair.seatY === 2.2 && C.lifeguardChair.seatW === 1.2
  && C.cabin.count === 3 && C.cabin.size === 1.2 && C.cabin.height === 2.3
  && C.cabin.bodyH === 2.2 && C.cabin.roofTopY === 2.3
  && C.cabin.doorW === 0.7 && C.cabin.doorH === 1.9);
check('CFG Volleyball/Zaun: Pfosten exakt 2,24, Abstand 9, Netz 1,39..2,24, Zaun 34 x 28 (hw 17 / hd 14), Hoehe 1,80, Tor 3,0',
  C.volleyball.postH === 2.24 && C.volleyball.postSpacing === 9
  && C.volleyball.netTopY === 2.24 && C.volleyball.netBottomY === 1.39
  && Math.abs(C.volleyball.netTopY - C.volleyball.netBottomY - C.volleyball.netH) <= 1e-9
  && C.fence.hw === 17 && C.fence.hd === 14 && C.fence.height === 1.8
  && C.fence.gateW === 3.0 && C.fence.gateX1 - C.fence.gateX0 === 3.0);
check('CFG Schild/Leuchten: Tafel 3,0 breit, 1,6..2,5, 3 Leuchten exakt 3,00, Kopf 2,8..3,0, Tag 0,35 / Nacht 2,2',
  C.entranceSign.panelW === 3.0 && C.entranceSign.panelBottomY === 1.6
  && C.entranceSign.panelTopY === 2.5 && C.entranceSign.panelH === 0.9
  && C.lamps.count === 3 && C.lamps.totalH === 3.0
  && C.lamps.headY0 === 2.8 && C.lamps.headY1 === 3.0 && C.lamps.shaftTopY === 2.8
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Anlage (55, 105), Strasse 35, Gleis 305, Zaun 34 x 28',
  L.site.x === 55 && L.site.z === 105 && L.site.roadDistM === 35
  && L.site.trackDistM === 305
  && near(L.site.trackDistM, Math.abs(HESEPE_WORLD.railX - L.site.x))
  && L.site.footprint.hw * 2 === 34 && L.site.footprint.hd * 2 === 28);
check('Layout: Becken (53, 102) 38 / 307, Turm (65,5; 102) 38 / 294,5, Stuhl (48, 110) 30 / 312',
  L.pool.x === 53 && L.pool.z === 102 && L.pool.roadDistM === 38 && L.pool.trackDistM === 307
  && L.divingTower.x === 65.5 && L.divingTower.z === 102
  && L.divingTower.roadDistM === 38 && L.divingTower.trackDistM === 294.5
  && L.lifeguardChair.x === 48 && L.lifeguardChair.z === 110
  && L.lifeguardChair.roadDistM === 30 && L.lifeguardChair.trackDistM === 312);
check('Layout: 3 Startbloecke (42,1; 99/102/105), 3 Kabinen (47/48,6/50,2; 93,5), Dusche (43,5; 94,5)',
  L.startingBlocks.map((d) => `${d.x},${d.z}`).join(';') === '42.1,99;42.1,102;42.1,105'
  && L.cabins.map((d) => `${d.x},${d.z}`).join(';') === '47,93.5;48.6,93.5;50.2,93.5'
  && `${L.shower.x},${L.shower.z}` === '43.5,94.5');
check('Layout: Volleyball (59; 113,5), Schild (43; 117,5), 3 Leuchten (40; 93) / (70; 93) / (70; 117)',
  L.volleyball.x === 59 && L.volleyball.z === 113.5 && L.volleyball.roadDistM === 26.5
  && L.entranceSign.x === 43 && L.entranceSign.z === 117.5 && L.entranceSign.roadDistM === 22.5
  && L.lamps.map((d) => `${d.x},${d.z}`).join(';') === '40,93;70,93;70,117');
check('Layout: Strassen- und Gleisabstaende alle ueber den Mindestmassen (Mitte)',
  [L.site, L.pool, ...L.startingBlocks, L.divingTower, L.lifeguardChair, ...L.cabins,
    L.shower, L.volleyball, L.entranceSign, ...L.lamps]
    .every((d) => d.roadDistM >= C.clearance.minRoadClearM
      && d.trackDistM >= C.clearance.minRailClearM
      && near(d.trackDistM, Math.abs(HESEPE_WORLD.railX - d.x), 0.05)));

/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createFreibadP68();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-freibad-p68', root.name === 'hesepe-freibad-p68');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 16 Kinder (Becken, 3 Bloecke, Turm, Stuhl, 3 Kabinen, Dusche, Volleyball, Zaun, Schild, 3 Leuchten)',
  root.children.length === 16);
check('Kinder-Reihenfolge: Becken, Bloecke, Turm, Stuhl, Kabinen, Dusche, Volleyball, Zaun, Schild, Leuchten',
  root.children.map((c) => c.name).join(',')
  === 'freibad-becken-p68,freibad-startblock-1-p68,freibad-startblock-2-p68,freibad-startblock-3-p68,'
  + 'freibad-sprungturm-p68,freibad-rettungsschwimmerstuhl-p68,'
  + 'freibad-umkleidekabine-1-p68,freibad-umkleidekabine-2-p68,freibad-umkleidekabine-3-p68,'
  + 'freibad-dusche-p68,freibad-beachvolleyball-p68,freibad-zaun-p68,freibad-eingangsschild-p68,'
  + 'freibad-badleuchte-1-p68,freibad-badleuchte-2-p68,freibad-badleuchte-3-p68');
check('genau 102 Meshes (12 Becken + 6 Bloecke + 13 Turm + 10 Stuhl + 9 Kabinen + 5 Dusche + 4 Volleyball + 33 Zaun + 4 Schild + 6 Leuchten)',
  findAll(root, (o) => o.isMesh === true).length === 102);
check('userData: poolCount 1 / startingBlockCount 3 / laneLineCount 4 / divingTowerCount 1 / lifeguardChairCount 1',
  root.userData.poolCount === 1 && root.userData.startingBlockCount === 3
  && root.userData.laneLineCount === 4 && root.userData.divingTowerCount === 1
  && root.userData.lifeguardChairCount === 1);
check('userData: cabinCount 3 / showerCount 1 / volleyballCount 1 / fenceCount 1 / gateCount 1 / entranceSignCount 1 / lampCount 3 / groupCount 16',
  root.userData.cabinCount === 3 && root.userData.showerCount === 1
  && root.userData.volleyballCount === 1 && root.userData.fenceCount === 1
  && root.userData.gateCount === 1 && root.userData.entranceSignCount === 1
  && root.userData.lampCount === 3 && root.userData.groupCount === 16);
check('userData: Material-Listen je 1 geteilte Emissive-Flaeche (Schild/Leuchte)',
  root.userData.signMaterials.length === 1 && root.userData.lampMaterials.length === 1);
check('0 PointLights in der P68-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
const neededNames = [
  'freibad-p68-beckenrand-nord', 'freibad-p68-beckenrand-sued', 'freibad-p68-beckenrand-west',
  'freibad-p68-beckenrand-ost', 'freibad-p68-wasser',
  'freibad-p68-bahnlinie-1', 'freibad-p68-bahnlinie-2', 'freibad-p68-bahnlinie-3', 'freibad-p68-bahnlinie-4',
  'freibad-p68-sonnendeck-sued', 'freibad-p68-sonnendeck-nord', 'freibad-p68-sonnendeck-ost',
  'freibad-p68-sprungturm-plattform', 'freibad-p68-sprungturm-brett',
  'freibad-p68-rettungsstuhl-sitz', 'freibad-p68-rettungsstuhl-lehne', 'freibad-p68-rettungsstuhl-fussauflage',
  'freibad-p68-dusche-sockel', 'freibad-p68-dusche-rohr-links', 'freibad-p68-dusche-rohr-rechts',
  'freibad-p68-dusche-rohr-quer', 'freibad-p68-dusche-kopf',
  'freibad-p68-volleyball-sandplatz', 'freibad-p68-volleyball-pfosten-1', 'freibad-p68-volleyball-pfosten-2',
  'freibad-p68-volleyball-netzband',
  'freibad-p68-zaun-nord', 'freibad-p68-zaun-west', 'freibad-p68-zaun-ost',
  'freibad-p68-zaun-sued-west', 'freibad-p68-zaun-sued-ost', 'freibad-p68-zaun-tor',
  'freibad-p68-schild-tafel', 'freibad-p68-schild-leuchtstreifen',
  'freibad-p68-schild-pfosten-1', 'freibad-p68-schild-pfosten-2'
];
for (const n of neededNames) check(`Mesh vorhanden: ${n}`, !!byName(root, n));
for (const def of L.startingBlocks) {
  check(`Mesh vorhanden: ${def.id}-koerper`, !!byName(root, `freibad-p68-${def.id}-koerper`));
  check(`Mesh vorhanden: ${def.id}-platte`, !!byName(root, `freibad-p68-${def.id}-platte`));
}
for (const partName of ['bein-1', 'bein-2', 'bein-3', 'bein-4', 'sprosse-1', 'sprosse-2', 'sprosse-3']) {
  check(`Mesh vorhanden: rettungsstuhl-${partName}`, !!byName(root, `freibad-p68-rettungsstuhl-${partName}`));
}
for (const partName of ['bein-1', 'bein-2', 'bein-3', 'bein-4',
  'leiter-schiene-1', 'leiter-schiene-2',
  'leiter-stufe-1', 'leiter-stufe-2', 'leiter-stufe-3', 'leiter-stufe-4', 'leiter-stufe-5']) {
  check(`Mesh vorhanden: sprungturm-${partName}`, !!byName(root, `freibad-p68-sprungturm-${partName}`));
}
for (const def of L.cabins) {
  for (const partName of ['koerper', 'dach', 'tuer']) {
    check(`Mesh vorhanden: ${def.id}-${partName}`, !!byName(root, `freibad-p68-${def.id}-${partName}`));
  }
}
for (const def of L.lamps) {
  check(`Mesh vorhanden: leuchte-${def.id}-mast`, !!byName(root, `freibad-p68-${def.id}-mast`));
  check(`Mesh vorhanden: leuchte-${def.id}-armatur`, !!byName(root, `freibad-p68-${def.id}-armatur`));
}
check('genau 27 Zaunpfosten',
  findAll(root, (o) => /^freibad-p68-zaun-pfosten-\d+$/.test(o.name || '')).length === 27);
check('genau 4 Glow-Flaechen (Schildstreifen, 3 Leuchtenarmaturen)',
  findAll(root, (o) => o.userData && o.userData.isFreibadP68Glow === true).length === 4);

/* ---------- Exakte 1:1-Masse: Becken, Bloecke, Turm ---------- */
const poolGy = groundHeightAt(L.pool.x, L.pool.z);
const poolGroup = byName(root, 'freibad-becken-p68');
const poolPos = worldPos(poolGroup);
check('Becken: Gruppe auf groundHeightAt bei (53, 102), Rand 0,45 / Wasser 0,32 in userData',
  near(poolPos.x, L.pool.x) && near(poolPos.z, L.pool.z) && near(poolPos.y, poolGy)
  && near(poolGroup.userData.groundY, poolGy)
  && near(poolGroup.userData.rimTopY, poolGy + 0.45)
  && near(poolGroup.userData.waterTopY, poolGy + 0.32)
  && near(poolGroup.userData.waterBottomY, poolGy + 0.26)
  && near(poolGroup.userData.laneTopY, poolGy + 0.35));
const rimNorthBox = worldBox(byName(root, 'freibad-p68-beckenrand-nord'));
check('Beckenrand Nord: exakt 20,0 lang, 0,40 stark, exakt 0..0,45 (blasser Beton)',
  near(rimNorthBox.max.x - rimNorthBox.min.x, 20, 1e-3)
  && near(rimNorthBox.max.z - rimNorthBox.min.z, 0.4, 1e-3)
  && near(rimNorthBox.min.y, poolGy, 1e-3) && near(rimNorthBox.max.y - poolGy, 0.45, 1e-3)
  && byName(root, 'freibad-p68-beckenrand-nord').material.color.getHex() === C.pool.rimColor);
const rimWestBox = worldBox(byName(root, 'freibad-p68-beckenrand-west'));
check('Beckenrand West: exakt 0,40 stark, 9,20 lang zwischen den Laengswaenden, exakt 0..0,45',
  near(rimWestBox.max.x - rimWestBox.min.x, 0.4, 1e-3)
  && near(rimWestBox.max.z - rimWestBox.min.z, 9.2, 1e-3)
  && near(rimWestBox.min.y, poolGy, 1e-3) && near(rimWestBox.max.y - poolGy, 0.45, 1e-3));
const waterBox = worldBox(byName(root, 'freibad-p68-wasser'));
check('Wasser: exakt 19,2 x 9,2, Oberflaeche exakt 0,32 (blau)',
  near(waterBox.max.x - waterBox.min.x, 19.2, 1e-3)
  && near(waterBox.max.z - waterBox.min.z, 9.2, 1e-3)
  && near(waterBox.max.y - poolGy, 0.32, 1e-3) && near(waterBox.min.y - poolGy, 0.26, 1e-3)
  && byName(root, 'freibad-p68-wasser').material.color.getHex() === C.pool.waterColor);
for (let li = 1; li <= 4; li++) {
  const laneBox = worldBox(byName(root, `freibad-p68-bahnlinie-${li}`));
  check(`Bahnlinie ${li}: exakt 18,0 lang, 0,18 breit, exakt auf dem Wasser (0,32..0,35, dunkel)`,
    near(laneBox.max.x - laneBox.min.x, 18, 1e-3)
    && near(laneBox.max.z - laneBox.min.z, 0.18, 1e-3)
    && near(laneBox.min.y - poolGy, 0.32, 1e-3) && near(laneBox.max.y - poolGy, 0.35, 1e-3)
    && byName(root, `freibad-p68-bahnlinie-${li}`).material.color.getHex() === C.pool.laneColor);
}
const deckSuedBox = worldBox(byName(root, 'freibad-p68-sonnendeck-sued'));
check('Sonnendeck Sued: exakt 19,0 x 1,8, exakt 0..0,08 hinter dem Beckenrand',
  near(deckSuedBox.max.x - deckSuedBox.min.x, 19, 1e-3)
  && near(deckSuedBox.max.z - deckSuedBox.min.z, 1.8, 1e-3)
  && near(deckSuedBox.min.y, poolGy, 1e-3) && near(deckSuedBox.max.y - poolGy, 0.08, 1e-3)
  && deckSuedBox.min.z >= L.pool.z + 5);
for (const def of L.startingBlocks) {
  const gy = groundHeightAt(def.x, def.z);
  const grp = byName(root, `freibad-${def.id}-p68`);
  const bodyBox = worldBox(byName(root, `freibad-p68-${def.id}-koerper`));
  const topBox = worldBox(byName(root, `freibad-p68-${def.id}-platte`));
  check(`Startblock ${def.id}: Gruppe auf (${def.x}, ${def.z}), Koerper exakt 0,5 x 0,6 ab Boden`,
    grp && near(grp.userData.groundY, gy) && near(grp.userData.topY, gy + 0.75)
    && near(bodyBox.max.x - bodyBox.min.x, 0.5, 1e-3)
    && near(bodyBox.max.z - bodyBox.min.z, 0.6, 1e-3)
    && near(bodyBox.min.y, gy, 1e-3) && near(bodyBox.max.y - gy, 0.67, 1e-3));
  check(`Startblock ${def.id}: Platte exakt bis 0,75 (Gesamthoehe)`,
    near(topBox.min.y - gy, 0.67, 1e-3) && near(topBox.max.y - gy, 0.75, 1e-3)
    && byName(root, `freibad-p68-${def.id}-platte`).material.color.getHex() === C.startingBlock.topColor);
}
const towerGy = groundHeightAt(L.divingTower.x, L.divingTower.z);
const towerGroup = byName(root, 'freibad-sprungturm-p68');
const towerPos = worldPos(towerGroup);
check('Sprungturm: Gruppe auf groundHeightAt bei (65,5; 102), Plattform 3,00 / Brettoberseite 3,08 in userData',
  near(towerPos.x, L.divingTower.x) && near(towerPos.z, L.divingTower.z) && near(towerPos.y, towerGy)
  && near(towerGroup.userData.groundY, towerGy)
  && near(towerGroup.userData.platformY, towerGy + 3.0)
  && near(towerGroup.userData.boardBottomY, towerGy + 3.0)
  && near(towerGroup.userData.boardTopY, towerGy + 3.08));
const platformBox = worldBox(byName(root, 'freibad-p68-sprungturm-plattform'));
check('Sprungturm: Plattform exakt 1,8 x 1,8, Oberkante exakt 3,00',
  near(platformBox.max.x - platformBox.min.x, 1.8, 1e-3)
  && near(platformBox.max.z - platformBox.min.z, 1.8, 1e-3)
  && near(platformBox.max.y - towerGy, 3.0, 1e-3) && near(platformBox.min.y - towerGy, 2.85, 1e-3));
const boardBox = worldBox(byName(root, 'freibad-p68-sprungturm-brett'));
check('Sprungturm: Brett exakt 2,50 lang und 0,50 breit, 3,00..3,08, Spitze ueber dem Wasser',
  near(boardBox.max.x - boardBox.min.x, 2.5, 1e-3)
  && near(boardBox.max.z - boardBox.min.z, 0.5, 1e-3)
  && near(boardBox.min.y - towerGy, 3.0, 1e-3) && near(boardBox.max.y - towerGy, 3.08, 1e-3)
  && boardBox.min.x < L.pool.x + 9.6
  && byName(root, 'freibad-p68-sprungturm-brett').material.color.getHex() === C.divingTower.boardColor);
const towerLegBox = worldBox(byName(root, 'freibad-p68-sprungturm-bein-1'));
check('Sprungturm: Bein exakt 0..3,00 unter der Plattform',
  near(towerLegBox.min.y, towerGy, 1e-3) && near(towerLegBox.max.y - towerGy, 3.0, 1e-3));
for (let si = 1; si <= 5; si++) {
  const stepBox = worldBox(byName(root, `freibad-p68-sprungturm-leiter-stufe-${si}`));
  check(`Sprungturm: Leiterstufe ${si} exakt bei ${0.5 + (si - 1) * 0.5} m an der Ostseite`,
    near(stepBox.min.y - towerGy, 0.5 + (si - 1) * 0.5 - 0.03, 1e-3)
    && near(stepBox.max.y - towerGy, 0.5 + (si - 1) * 0.5 + 0.03, 1e-3)
    && stepBox.min.x > L.divingTower.x + 0.9);
}

/* ---------- Exakte 1:1-Masse: Stuhl, Kabinen, Dusche, Volleyball ---------- */
const guardGy = groundHeightAt(L.lifeguardChair.x, L.lifeguardChair.z);
const guardGroup = byName(root, 'freibad-rettungsschwimmerstuhl-p68');
check('Rettungsstuhl: Gruppe auf groundHeightAt bei (48, 110), Sitz 2,20 in userData',
  guardGroup && near(guardGroup.userData.groundY, guardGy)
  && near(guardGroup.userData.seatY, guardGy + 2.2)
  && near(worldPos(guardGroup).x, L.lifeguardChair.x) && near(worldPos(guardGroup).z, L.lifeguardChair.z));
const seatBox = worldBox(byName(root, 'freibad-p68-rettungsstuhl-sitz'));
check('Rettungsstuhl: Sitz exakt 1,2 x 0,8, Oberkante exakt 2,20',
  near(seatBox.max.x - seatBox.min.x, 1.2, 1e-3)
  && near(seatBox.max.z - seatBox.min.z, 0.8, 1e-3)
  && near(seatBox.max.y - guardGy, 2.2, 1e-3) && near(seatBox.min.y - guardGy, 2.12, 1e-3));
const guardLegBox = worldBox(byName(root, 'freibad-p68-rettungsstuhl-bein-1'));
check('Rettungsstuhl: Bein exakt 0..2,20 am Boden',
  near(guardLegBox.min.y, guardGy, 1e-3) && near(guardLegBox.max.y - guardGy, 2.2, 1e-3));
const guardWholeBox = worldBox(guardGroup);
check('Rettungsstuhl: Gesamt-AABB Boden..2,90 (Sitz plus Lehne)',
  near(guardWholeBox.min.y, guardGy, 1e-3) && near(guardWholeBox.max.y - guardGy, 2.9, 1e-3));
for (const def of L.cabins) {
  const gy = groundHeightAt(def.x, def.z);
  const grp = byName(root, `freibad-${def.id}-p68`);
  const bodyBox = worldBox(byName(root, `freibad-p68-${def.id}-koerper`));
  const roofBox = worldBox(byName(root, `freibad-p68-${def.id}-dach`));
  const doorBox = worldBox(byName(root, `freibad-p68-${def.id}-tuer`));
  check(`Kabine ${def.id}: exakt 1,2 x 1,2, Koerper 0..2,20, Dach bis exakt 2,30 bei (${def.x}, ${def.z})`,
    grp && near(grp.userData.groundY, gy) && near(grp.userData.topY, gy + 2.3)
    && near(bodyBox.max.x - bodyBox.min.x, 1.2, 1e-3)
    && near(bodyBox.max.z - bodyBox.min.z, 1.2, 1e-3)
    && near(bodyBox.min.y, gy, 1e-3) && near(bodyBox.max.y - gy, 2.2, 1e-3)
    && near(roofBox.max.y - gy, 2.3, 1e-3));
  check(`Kabine ${def.id}: Tuer exakt 0,70 breit und 1,90 hoch an der Suedseite`,
    near(doorBox.max.x - doorBox.min.x, 0.7, 1e-3)
    && near(doorBox.min.y, gy, 1e-3) && near(doorBox.max.y - gy, 1.9, 1e-3)
    && doorBox.max.z > def.z + 0.6
    && byName(root, `freibad-p68-${def.id}-tuer`).material.color.getHex() === C.cabin.doorColor);
}
const showerGy = groundHeightAt(L.shower.x, L.shower.z);
const showerPipeL = byName(root, 'freibad-p68-dusche-rohr-links');
const showerPipeLBox = worldBox(showerPipeL);
check('Dusche: Standrohr r exakt 0,05, exakt 0..2,20',
  showerPipeL.geometry.parameters.radiusTop === 0.05 && showerPipeL.geometry.parameters.height === 2.2
  && near(showerPipeLBox.min.y, showerGy, 1e-3) && near(showerPipeLBox.max.y - showerGy, 2.2, 1e-3));
const showerTopPipe = byName(root, 'freibad-p68-dusche-rohr-quer');
const showerTopBox = worldBox(showerTopPipe);
check('Dusche: Querrohr exakt 1,60 lang bei 2,20 (Rohrbogen-Oberkante 2,25)',
  showerTopPipe.geometry.parameters.height === 1.6
  && near(showerTopBox.max.x - showerTopBox.min.x, 1.6, 1e-3)
  && near(showerTopBox.max.y - showerGy, 2.25, 0.01));
const showerHead = byName(root, 'freibad-p68-dusche-kopf');
check('Dusche: Brausekopf r exakt 0,18 unter dem Querrohr',
  showerHead.geometry.parameters.radiusTop === 0.18
  && near(worldBox(showerHead).max.y - showerGy, 2.15, 1e-3));
const volleyGy = groundHeightAt(L.volleyball.x, L.volleyball.z);
const sandBox = worldBox(byName(root, 'freibad-p68-volleyball-sandplatz'));
check('Volleyball: Sandplatz exakt 14,0 x 7,0, exakt 0..0,10',
  near(sandBox.max.x - sandBox.min.x, 14, 1e-3)
  && near(sandBox.max.z - sandBox.min.z, 7, 1e-3)
  && near(sandBox.min.y, volleyGy, 1e-3) && near(sandBox.max.y - volleyGy, 0.1, 1e-3)
  && byName(root, 'freibad-p68-volleyball-sandplatz').material.color.getHex() === C.volleyball.sandColor);
const post1 = byName(root, 'freibad-p68-volleyball-pfosten-1');
const post2 = byName(root, 'freibad-p68-volleyball-pfosten-2');
const post1Box = worldBox(post1);
const post2Box = worldBox(post2);
const post1Pos = worldPos(post1);
const post2Pos = worldPos(post2);
check('Volleyball: 2 Pfosten exakt 2,24 hoch, exakt 9,0 auseinander',
  post1.geometry.parameters.height === 2.24 && post2.geometry.parameters.height === 2.24
  && near(post1Box.min.y, volleyGy, 1e-3) && near(post1Box.max.y - volleyGy, 2.24, 1e-3)
  && near(Math.abs(post2Pos.x - post1Pos.x), 9, 1e-3) && near(post1Pos.z, post2Pos.z, 1e-3));
const netBox = worldBox(byName(root, 'freibad-p68-volleyball-netzband'));
check('Volleyball: Netzband exakt 9,0 lang, exakt 1,39..2,24 zwischen den Pfosten',
  near(netBox.max.x - netBox.min.x, 9, 1e-3)
  && near(netBox.min.y - volleyGy, 1.39, 1e-3) && near(netBox.max.y - volleyGy, 2.24, 1e-3)
  && netBox.min.x >= post1Box.min.x - 0.1 && netBox.max.x <= post2Box.max.x + 0.1);

/* ---------- Zaun, Tor, Schild und Badleuchten ---------- */
const fenceGroup = byName(root, 'freibad-zaun-p68');
const siteGy = groundHeightAt(L.site.x, L.site.z);
const fenceNorthBox = worldBox(byName(root, 'freibad-p68-zaun-nord'));
check('Zaun: Nordpanel exakt 34,0 lang und 1,80 hoch an z = 91',
  near(fenceNorthBox.max.x - fenceNorthBox.min.x, 34, 1e-3)
  && near(fenceNorthBox.max.y - siteGy, 1.8, 1e-3)
  && near(fenceNorthBox.min.y, siteGy, 1e-3)
  && near(fenceNorthBox.min.z, L.site.z - 14, 0.1));
const southWestBox = worldBox(byName(root, 'freibad-p68-zaun-sued-west'));
const southEastBox = worldBox(byName(root, 'freibad-p68-zaun-sued-ost'));
check('Zaun: Suedseite mit 3,0 m Torluecke (Westpanel bis x 41,5, Ostpanel ab x 44,5)',
  near(southWestBox.max.x, 41.5, 1e-3)
  && near(southEastBox.min.x, 44.5, 1e-3)
  && near(southEastBox.min.x - southWestBox.max.x, C.fence.gateW, 1e-3));
const gateMesh = byName(root, 'freibad-p68-zaun-tor');
const gateBox = worldBox(gateMesh);
check('Zaun: Torpanel 3,0 breit, geoeffnet gedreht an der Suedluecke',
  gateMesh && gateMesh.rotation.y !== 0
  && near(gateMesh.geometry.parameters.width, 3.0, 1e-3)
  && gateBox.min.z > L.site.z + 12 && gateBox.max.z < L.site.z + 18);
const fenceWholeBox = worldBox(fenceGroup);
check('Zaun: Gesamt-AABB 34,0 x 28,0 um die Anlagenmitte (ohne Torfluegel)',
  near(fenceWholeBox.max.x - fenceWholeBox.min.x, 34, 0.2)
  && near(fenceWholeBox.min.x, L.site.x - 17, 0.1)
  && near(fenceWholeBox.max.x, L.site.x + 17, 0.1)
  && fenceWholeBox.min.z <= L.site.z - 14 + 0.1 && fenceWholeBox.max.z >= L.site.z + 14 - 0.1);
const signGy = groundHeightAt(L.entranceSign.x, L.entranceSign.z);
const signGroup = byName(root, 'freibad-eingangsschild-p68');
check('Schild: Gruppe auf groundHeightAt bei (43, 117,5), Tafel 1,6..2,5 in userData',
  signGroup && near(signGroup.userData.groundY, signGy)
  && near(signGroup.userData.panelBottomY, signGy + 1.6)
  && near(signGroup.userData.panelTopY, signGy + 2.5)
  && near(worldPos(signGroup).x, L.entranceSign.x) && near(worldPos(signGroup).z, L.entranceSign.z));
const signPanelBox = worldBox(byName(root, 'freibad-p68-schild-tafel'));
check('Schild: Tafel exakt 3,0 breit, exakt 1,60..2,50 (blau)',
  near(signPanelBox.max.x - signPanelBox.min.x, 3.0, 1e-3)
  && near(signPanelBox.min.y - signGy, 1.6, 1e-3) && near(signPanelBox.max.y - signGy, 2.5, 1e-3)
  && byName(root, 'freibad-p68-schild-tafel').material.color.getHex() === C.entranceSign.panelColor);
const signStripeBox = worldBox(byName(root, 'freibad-p68-schild-leuchtstreifen'));
check('Schild: Leuchtstreifen exakt 2,21..2,39 auf der Tafel, warme Farbe',
  near(signStripeBox.min.y - signGy, 2.21, 1e-3) && near(signStripeBox.max.y - signGy, 2.39, 1e-3)
  && byName(root, 'freibad-p68-schild-leuchtstreifen').material.color.getHex() === C.entranceSign.stripeColor);
for (const def of L.lamps) {
  const gy = groundHeightAt(def.x, def.z);
  const grp = byName(root, `freibad-${def.id}-p68`);
  check(`Leuchte ${def.id}: Gruppe auf (${def.x}, ${def.z}) groundHeightAt, Spitze 3,00 in userData`,
    grp && near(grp.userData.groundY, gy) && near(grp.position.x, def.x - L.site.x)
    && near(grp.position.z, def.z - L.site.z)
    && near(grp.userData.topY, gy + 3.0)
    && near(grp.userData.headBottomY, gy + 2.8) && near(grp.userData.headTopY, gy + 3.0));
  const mastBox = worldBox(byName(root, `freibad-p68-${def.id}-mast`));
  check(`Leuchte ${def.id}: Mast exakt 0..2,80 (0,16 stark, Stahlgrau)`,
    near(mastBox.min.y, gy, 1e-3) && near(mastBox.max.y - gy, 2.8, 1e-3)
    && byName(root, `freibad-p68-${def.id}-mast`).material.color.getHex() === C.lamps.postColor);
  const headBox = worldBox(byName(root, `freibad-p68-${def.id}-armatur`));
  check(`Leuchte ${def.id}: Warme Armatur exakt 2,80..3,00 (Gesamtspitze 3,00)`,
    near(headBox.min.y - gy, 2.8, 1e-3) && near(headBox.max.y - gy, 3.0, 1e-3)
    && byName(root, `freibad-p68-${def.id}-armatur`).material.color.getHex() === C.lamps.headColor);
  const wholeBox = worldBox(grp);
  check(`Leuchte ${def.id}: Gesamt-AABB exakt Boden..3,00`,
    near(wholeBox.min.y, gy, 1e-3) && near(wholeBox.max.y - gy, 3.0, 1e-3));
}

/* ---------- Tag/Nacht-Glow mit feinem Puls ---------- */
check('Regel Glow: 12:00 Tag 0,35 / 22:00 Nacht 2,2',
  freibadP68GlowAt(12) === 0.35 && freibadP68GlowAt(22) === 2.2);
check('Regel Glow: 18:59 Tag / 19:00 Nacht / 00:00 Nacht / 06:00 Tag',
  freibadP68GlowAt(18.99) === 0.35 && freibadP68GlowAt(19) === 2.2
  && freibadP68GlowAt(0) === 2.2 && freibadP68GlowAt(6) === 0.35);
check('Regel Glow: NaN/undefined faellt auf Tag 0,35, 36:00 = 12:00 Tag, -1 = 23:00 Nacht',
  freibadP68GlowAt(NaN) === 0.35 && freibadP68GlowAt(undefined) === 0.35
  && freibadP68GlowAt(36) === 0.35 && freibadP68GlowAt(-1) === 2.2);
check('CFG Glow einheitlich: Schild und Leuchten Tag 0,35 / Nacht 2,2 / Puls 0,15',
  [C.entranceSign, C.lamps].every((g) => g.dayIntensity === 0.35
    && g.nightIntensity === 2.2 && g.pulseAmp === 0.15));
const root2 = createFreibadP68();
const updDay = updateFreibadP68(root2, 0.016, 12, 0);
check('Update Tag (elapsed 0): 4 Glow-Flaechen, Glow exakt 0,35, Puls 0',
  updDay.glowFaces === 4 && updDay.glowIntensity === 0.35
  && updDay.baseIntensity === 0.35 && updDay.pulse === 0);
check('Update Tag: alle Material-Listen exakt 0,35',
  [root2.userData.signMaterials, root2.userData.lampMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity === 0.35)));
const updPulse = updateFreibadP68(root2, 0.016, 12, 0.5);
check('Puls: elapsed 0,5 s aendert den Pegel im Tagband 0,20..0,50 (Basis 0,35 +- 0,15)',
  updPulse.glowIntensity !== updDay.glowIntensity
  && updPulse.glowIntensity >= 0.2 && updPulse.glowIntensity <= 0.5
  && Math.abs(updPulse.pulse) <= 0.15 && Number.isFinite(updPulse.glowIntensity));
const updNight = updateFreibadP68(root2, 0.016, 22, 0);
check('Update Nacht (elapsed 0): Glow exakt 2,2 auf allen Listen',
  updNight.glowIntensity === 2.2 && updNight.glowFaces === 4
  && [root2.userData.signMaterials, root2.userData.lampMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity === 2.2)));
const updNightPulse = updateFreibadP68(root2, 0.016, 22, 1.25);
check('Puls Nacht: Pegel bleibt im Band 2,05..2,35 und endlich',
  updNightPulse.glowIntensity >= 2.05 && updNightPulse.glowIntensity <= 2.35
  && Number.isFinite(updNightPulse.glowIntensity));
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateFreibadP68(root2, NaN, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, Puls 0 und endlich',
  !updNaNThrew && updNaN.glowIntensity === 0.35 && updNaN.pulse === 0
  && [updNaN.glowIntensity, updNaN.baseIntensity, updNaN.pulse].every(Number.isFinite));
const updNeg = updateFreibadP68(root2, 0.016, 12, -3);
check('Update negativ elapsed: endlich, Tagband 0,20..0,50 (kein Wurf, kein NaN)',
  Number.isFinite(updNeg.glowIntensity) && updNeg.glowIntensity >= 0.2 && updNeg.glowIntensity <= 0.5);
const updNull = updateFreibadP68(null, 0.016, 22, 0);
check('Update ohne Baum: Zaehler 0, Nacht-Regel 2,2 trotzdem zurueckgegeben',
  updNull.glowFaces === 0 && updNull.glowIntensity === 2.2);
const updUndef = updateFreibadP68(undefined, undefined, undefined, undefined);
check('Update undefined: NaN-sicher ohne Wurf, Tag 0,35',
  updUndef.glowFaces === 0 && updUndef.glowIntensity === 0.35);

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
  ['Becken', L.pool], ...L.startingBlocks.map((d) => [`Startblock ${d.id}`, d]),
  ['Sprungturm', L.divingTower], ['Rettungsstuhl', L.lifeguardChair],
  ...L.cabins.map((d) => [`Kabine ${d.id}`, d]),
  ['Dusche', L.shower], ['Volleyball', L.volleyball], ['Schild', L.entranceSign],
  ...L.lamps.map((d) => [`Leuchte ${d.id}`, d])
];
const rectItems = [
  ['Anlagen-Zaun', rectOf(L.site.x, L.site.z, L.site.footprint.hw, L.site.footprint.hd)],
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
for (const [label, def] of [['Anlage', L.site], ...subDefs]) {
  let minCentre = Infinity;
  for (const rd of roads) minCentre = Math.min(minCentre, distToSegment(def.x, def.z, rd.x0, rd.z0, rd.x1, rd.z1));
  check(`${label}: Mitte ${minCentre.toFixed(2)} m = roadDistM im Layout, >= 4,5 m zu jeder Fahrbahnmitte`,
    near(minCentre, def.roadDistM, 0.05) && minCentre >= C.clearance.minRoadClearM
    && distToSegment(def.x, def.z, trackSeg.x0, trackSeg.z0, trackSeg.x1, trackSeg.z1) >= C.clearance.minRailClearM);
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
check('Baeume frei: kein Stamm im Umkreis der P68-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P68-Fussabdruck auf einem Acker',
  rectItems.every(([, r]) => fields.every((f) => rectsDisjoint(r, rectOf(f.x, f.z, f.w / 2, f.d / 2)))));
const lanternPts = lanternPoints();
check('Bestands-Laternen frei: jedes P68-Rechteck >= 1,0 m ab jedem Strassenlaternen-Punkt',
  rectItems.every(([, r]) => lanternPts.every((p) => rectPointDist(r, p.x, p.z) >= 1.0)));
check('Kirche/Schule frei: jedes P68-Rechteck mit Abstand zur Ortskirche und Grundschule',
  rectItems.every(([, r]) => rectPointDist(r, HESEPE_WORLD.churchX, HESEPE_WORLD.churchZ) >= 24
    && rectPointDist(r, HESEPE_WORLD.schoolX, HESEPE_WORLD.schoolZ) >= 25));
check('Kernrechtecke frei: kein P68-Teil in Kern, Campus oder Gewerbe',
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
  VILLAGE_CHARM_LAYOUT, BUS_SHELTER_LAYOUT, COURTYARD_PROP_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT,
  HESEPE_BUS_STOPS, HESEPE_FASTTRAVEL_STOPS
]) collectPointsR(layout, pillarPoints);
check('Pfeiler-Punktinventar P19-P66 gesammelt (> 500 Punkte)', pillarPoints.length > 500);
for (const [label, r] of rectItems) {
  check(`P19-P66 frei: ${label} ausserhalb aller Alt-Pfeiler-Fussradien`,
    pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r));
}
let minPillarCentre = Infinity;
for (const p of pillarPoints) {
  minPillarCentre = Math.min(minPillarCentre, dist(L.site.x, L.site.z, p.x, p.z));
}
check(`P19-P66 Mitte frei: Anlagenmitte ${minPillarCentre.toFixed(1)} m ab naechstem Alt-Pfeiler-Punkt (>= 25 m)`,
  minPillarCentre >= C.clearance.minPillarCenterM);
check('Bauhof-Mitte frei: Anlagenmitte >= 25 m ab Bauhof bei (120, -10)',
  dist(L.site.x, L.site.z, BAUHOF_P66_LAYOUT.depot.x, BAUHOF_P66_LAYOUT.depot.z) >= C.clearance.minPillarCenterM);
const subRects = rectItems.slice(1);
check('P68 intern: alle 15 Teil-Fussabdruecke paarweise disjunkt',
  subRects.every(([, a], i, arr) => arr.every(([, b], j) => i >= j || rectsDisjoint(a, b))));

/* ---------- Benutzerdefinierte Hoehenfunktion ---------- */
const flat = createFreibadP68(() => 2.5);
flat.updateMatrixWorld(true);
const flatPlatformBox = worldBox(byName(flat, 'freibad-p68-sprungturm-plattform'));
check('heightAt benutzerdefiniert: Sprungplattform folgt (Oberkante 5,50)',
  near(flatPlatformBox.max.y, 5.5, 1e-3));
const flatWaterBox = worldBox(byName(flat, 'freibad-p68-wasser'));
check('heightAt benutzerdefiniert: Wasser folgt (Oberkante 2,82)',
  near(flatWaterBox.max.y, 2.82, 1e-3));
const flatLampBox = worldBox(byName(flat, 'freibad-p68-badleuchte-1-armatur'));
check('heightAt benutzerdefiniert: Leuchtenarmatur folgt (Oberkante 5,50)',
  near(flatLampBox.max.y, 5.5, 1e-3));
const flatCabinBox = worldBox(byName(flat, 'freibad-p68-umkleidekabine-1-dach'));
check('heightAt benutzerdefiniert: Kabinendach folgt (Oberkante 4,80)',
  near(flatCabinBox.max.y, 4.8, 1e-3));
const fallback = createFreibadP68(null);
fallback.updateMatrixWorld(true);
const fallbackPlatformBox = worldBox(byName(fallback, 'freibad-p68-sprungturm-plattform'));
check('heightAt null faellt auf groundHeightAt zurueck',
  near(fallbackPlatformBox.max.y, groundHeightAt(L.divingTower.x, L.divingTower.z) + 3.0, 1e-3));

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
check('counts.freibadP68 === 1 / poolsP68 === 1 / startingBlocksP68 === 3 / divingTowersP68 === 1 / lifeguardChairsP68 === 1',
  world.counts.freibadP68 === 1 && world.counts.poolsP68 === 1
  && world.counts.startingBlocksP68 === 3 && world.counts.divingTowersP68 === 1
  && world.counts.lifeguardChairsP68 === 1);
check('counts.cabinsP68 === 3 / showersP68 === 1 / volleyballCourtsP68 === 1 / fencesP68 === 1 / gatesP68 === 1 / entranceSignsP68 === 1 / bathLampsP68 === 3',
  world.counts.cabinsP68 === 3 && world.counts.showersP68 === 1
  && world.counts.volleyballCourtsP68 === 1 && world.counts.fencesP68 === 1
  && world.counts.gatesP68 === 1 && world.counts.entranceSignsP68 === 1
  && world.counts.bathLampsP68 === 3);
check('Return-Objekt: freibadP68 ist die gebaute Gruppe',
  !!world.freibadP68 && world.freibadP68.name === 'hesepe-freibad-p68');
check('Weltgruppe enthaelt die P68-Gruppe als Kind',
  world.group.children.includes(world.freibadP68));
check('Weltgruppe: P68 ohne PointLights',
  findAll(world.freibadP68, (o) => o.isPointLight === true).length === 0);
check('Hindernis-Kreise: Becken, Bloecke, Turm, Stuhl, Kabinen, Dusche, Volleyball, Schild und Leuchten registriert',
  obstacles.some((o) => dist(o.x, o.z, 53, 102) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 42.1, 99) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 65.5, 102) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 48, 110) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 47, 93.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 48.6, 93.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 43.5, 94.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 59, 113.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 43, 117.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 70, 117) < 0.01));
check('Bulli-Blocker: Becken, Turm, Stuhl, Kabinen und Leuchten registriert',
  blockers.some((o) => dist(o.x, o.z, 53, 102) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 65.5, 102) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 48, 110) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 50.2, 93.5) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 40, 93) < 0.01));
world.tick(0.016, { hour: 12, elapsed: 0 });
check('Tick Tag: Schildstreifen/Leuchten exakt 0,35 (elapsed 0)',
  [world.freibadP68.userData.signMaterials, world.freibadP68.userData.lampMaterials]
    .every((list) => list.every((m) => near(m.emissiveIntensity, 0.35))));
world.tick(0, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: alle Glow-Listen im Nachtband 2,05..2,35',
  [world.freibadP68.userData.signMaterials, world.freibadP68.userData.lampMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity >= 2.05 && m.emissiveIntensity <= 2.35)));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf, Materialien bleiben endlich',
  tickNaNOk
  && [world.freibadP68.userData.signMaterials, world.freibadP68.userData.lampMaterials]
    .every((list) => list.every((m) => Number.isFinite(m.emissiveIntensity))));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p68Start = src.indexOf('Grafik-Detail Pfeiler 68');
const p68Next = src.indexOf('Grafik-Detail Pfeiler', p68Start + 1);
const p68Build = src.indexOf('export function buildHesepeWorld');
const p68EndCandidates = [p68Next, p68Build].filter((idx) => idx > p68Start);
const p68End = p68EndCandidates.length > 0 ? Math.min(...p68EndCandidates) : -1;
const p68Section = p68Start >= 0 && p68End > p68Start ? src.slice(p68Start, p68End) : '';
check('Quelle: P68-Abschnitt gefunden', p68Section.length > 8000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P68-Abschnitt',
  !p68Section.includes(badMark1) && !p68Section.includes(badMark2));
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P68-Exporte im Quelltext vorhanden',
  /export const FREIBAD_P68_CFG/.test(src)
  && /export const FREIBAD_P68_LAYOUT/.test(src)
  && /export function createFreibadP68\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateFreibadP68\(p68, step, hour, elapsed\)/.test(src)
  && /export function freibadP68GlowAt\(hour\)/.test(src));
const p68ReturnLines = src.split('\n').map((line) => line.trim());
const p68PredIdx = p68ReturnLines.indexOf('bauhofP66,');
const p68OwnIdx = p68ReturnLines.indexOf('freibadP68,');
check('Quelle: Tick-Einbindung und gestapelte Return-Einbindung vorhanden',
  src.includes('updateFreibadP68(freibadP68, step, ctx.hour, elapsed)')
  && p68PredIdx >= 0 && p68OwnIdx > p68PredIdx
  && p68ReturnLines.filter((line) => line === 'freibadP68,').length === 1);
check('Quelle: Bau-Einbindung und counts-Einbindung vorhanden',
  src.includes('createFreibadP68(groundHeightAt)')
  && src.includes('freibadP68: 1,')
  && src.includes('bathLampsP68: FREIBAD_P68_LAYOUT.lamps.length'));

console.log(`\nErgebnis P68: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;



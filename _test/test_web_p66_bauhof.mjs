/* Web-Grafik-Pfeiler 66 (1:1-Massstab, Spieler 1,75 m):
   Kommunaler Bauhof: Lagerhalle 14 x 8 m (Waende bis 4,20 m,
   First 5,80 m, Rolltor 3,4 x 3,2 m), Buero-Anbau 4 x 3 m
   (Waende 3,00 m, Tuer + leuchtendes Fenster), Silo r 1,6 m
   mit Kegeldach (7,50 m), Salzhaufen r 2,2 m / h 1,6 m,
   2 Dumper (3,4 m), 2 Container 6,0 x 2,4 x 2,6 m,
   2 Rohrstapel, Maschendrahtzaun 30 x 22 m mit Tor und
   2 Hofleuchten (4,60 m) als EINE Gruppe
   `hesepe-bauhof-p66` (src/hesepe_world.js).
   Depotmitte (120, -10): Fussabdruck-Kante >= 4,5 m ab
   jeder Fahrbahn-Mittellinie, >= 11 m ab Gleisachse x = 360,
   Mitte >= 25 m ab jedem Bestands-Pfeiler P19 bis P64.
   Geprueft werden Mengen (83 Meshes), exakte 1:1-Masse per
   Welt-AABB, heightAt-Platzierung, Abstände, Tag/Nacht-Glow
   (0,35/2,2) mit Puls, NaN-Schutz, 0 PointLights,
   unveraendertes statisches Budget (353/27/3985) und
   Disjunktheit zu Haeusern, Baeumen, Feldern,
   Laternenpunkten, Kirche, Schule und allen Pfeilern
   P19 bis P64, Quellen-Einbindung inkl. gestapelter
   Reihenfolge stellwerkP64 -> bauhofP66. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  BAHNHOF_P34_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, BAUHOF_P66_CFG, BAUHOF_P66_LAYOUT,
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
  WOCHENMARKT_P53_LAYOUT, STELLWERK_P64_LAYOUT,
  bauhofP66GlowAt, buildHesepeWorld, createBauhofP66, generateFields, generateHouses,
  generateTrees, groundHeightAt, lanternPoints, updateBauhofP66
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
const C = BAUHOF_P66_CFG;
const L = BAUHOF_P66_LAYOUT;
check('Exporte: createBauhofP66 ist Funktion', typeof createBauhofP66 === 'function');
check('Exporte: updateBauhofP66 ist Funktion', typeof updateBauhofP66 === 'function');
check('Exporte: bauhofP66GlowAt ist Funktion', typeof bauhofP66GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m', C.reference.playerH === 1.75);
check('CFG Abstand: Strasse >= 4,5 / Gleis >= 11 / Pfeiler-Mitte >= 25',
  C.clearance.minRoadClearM === 4.5 && C.clearance.minRailClearM === 11
  && C.clearance.minPillarCenterM === 25);
check('CFG Halle: 14 x 8, Waende exakt 4,20, First exakt 5,80, Rolltor exakt 3,4 x 3,2',
  C.hall.w === 14 && C.hall.d === 8 && C.hall.wallTopY === 4.2
  && C.hall.ridgeY === 5.8 && C.hall.roofTopY === 5.8
  && C.hall.rollerDoorW === 3.4 && C.hall.rollerDoorH === 3.2
  && C.hall.rollerDoorTopY === 3.2);
check('CFG Buero: 4 x 3, Waende exakt 3,00, Tuer 0,9 x 2,0, Fenster exakt 1,4..2,3, Tag 0,35 / Nacht 2,2',
  C.office.w === 4 && C.office.d === 3 && C.office.wallTopY === 3.0
  && C.office.doorW === 0.9 && C.office.doorH === 2.0
  && C.office.windowY0 === 1.4 && C.office.windowY1 === 2.3
  && C.office.dayIntensity === 0.35 && C.office.nightIntensity === 2.2
  && C.office.pulseAmp === 0.15);
check('CFG Silo: r exakt 1,6, Koerper 6,0 + Kegel 1,5 = Gesamt exakt 7,5',
  C.silo.radius === 1.6 && C.silo.bodyH === 6.0 && C.silo.coneH === 1.5
  && C.silo.totalH === 7.5 && near(C.silo.bodyH + C.silo.coneH, C.silo.totalH));
check('CFG Salz: Kegel r exakt 2,2, h exakt 1,6, blass',
  C.saltHeap.radius === 2.2 && C.saltHeap.height === 1.6
  && C.saltHeap.color === 0xe9e3d3);
check('CFG Dumper/Container: 2 Dumper 3,4 m lang, 2 Container exakt 6,0 x 2,4 x 2,6',
  C.dumper.count === 2 && C.dumper.length === 3.4
  && C.container.count === 2 && C.container.length === 6.0
  && C.container.width === 2.4 && C.container.height === 2.6);
check('CFG Zaun/Leuchten: Umfang 30 x 22 (hw 15 / hd 11), Tor 4,0, 2 Leuchten exakt 4,60, Armatur 4,4..4,6',
  C.fence.hw === 15 && C.fence.hd === 11 && C.fence.gateW === 4.0
  && C.lamps.count === 2 && C.lamps.totalH === 4.6
  && C.lamps.headY0 === 4.4 && C.lamps.headY1 === 4.6 && C.lamps.shaftTopY === 4.4
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Depotmitte (120, -10), Strasse 42, Gleis 240, Zaun 30 x 22',
  L.depot.x === 120 && L.depot.z === -10 && L.depot.roadDistM === 42
  && L.depot.trackDistM === 240
  && near(L.depot.trackDistM, Math.abs(HESEPE_WORLD.railX - L.depot.x))
  && L.depot.footprint.hw * 2 === 30 && L.depot.footprint.hd * 2 === 22);
check('Layout: Halle (114, -14) Strasse 46 / Gleis 246, Buero (123,4; -15,5) 47,5 / 236,6',
  L.hall.x === 114 && L.hall.z === -14 && L.hall.roadDistM === 46 && L.hall.trackDistM === 246
  && L.office.x === 123.4 && L.office.z === -15.5 && L.office.roadDistM === 47.5
  && L.office.trackDistM === 236.6);
check('Layout: Silo (130, -16) 48 / 230, Salz (132, -4) 36 / 228',
  L.silo.x === 130 && L.silo.z === -16 && L.silo.roadDistM === 48 && L.silo.trackDistM === 230
  && L.saltHeap.x === 132 && L.saltHeap.z === -4 && L.saltHeap.roadDistM === 36
  && L.saltHeap.trackDistM === 228);
check('Layout: 2 Dumper / 2 Container / 2 Rohrstapel / 2 Leuchten mit exakten Mitten',
  L.dumpers.map((d) => `${d.x},${d.z}`).join(';') === '116,-7;123,-7'
  && L.containers.map((d) => `${d.x},${d.z}`).join(';') === '112,-1.5;119,-1.5'
  && L.pipeStacks.map((d) => `${d.x},${d.z}`).join(';') === '128,-10;128,-7.5'
  && L.lamps.map((d) => `${d.x},${d.z}`).join(';') === '107,-1;133,-19');
check('Layout: Strassen- und Gleisabstaende alle ueber den Mindestmassen (Mitte)',
  [L.depot, L.hall, L.office, L.silo, L.saltHeap, ...L.dumpers, ...L.containers,
    ...L.pipeStacks, ...L.lamps]
    .every((d) => d.roadDistM >= C.clearance.minRoadClearM
      && d.trackDistM >= C.clearance.minRailClearM));

/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createBauhofP66();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-bauhof-p66', root.name === 'hesepe-bauhof-p66');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 13 Kinder (Halle, Buero, Silo, Salz, 2 Dumper, 2 Container, 2 Rohrstapel, Zaun, 2 Leuchten)',
  root.children.length === 13);
check('Kinder-Reihenfolge: Halle, Buero, Silo, Salz, Dumper, Container, Rohrstapel, Zaun, Leuchten',
  root.children.map((c) => c.name).join(',')
  === 'bauhof-halle-p66,bauhof-buero-p66,bauhof-silo-p66,bauhof-salz-p66,'
  + 'bauhof-dumper-1-p66,bauhof-dumper-2-p66,'
  + 'bauhof-container-rost-p66,bauhof-container-rot-p66,'
  + 'bauhof-rohrstapel-1-p66,bauhof-rohrstapel-2-p66,'
  + 'bauhof-zaun-p66,bauhof-hofleuchte-1-p66,bauhof-hofleuchte-2-p66');
check('genau 83 Meshes (10 Halle + 4 Buero + 4 Silo + 2 Salz + 18 Dumper + 6 Container + 8 Rohre + 27 Zaun + 4 Leuchten)',
  findAll(root, (o) => o.isMesh === true).length === 83);
check('userData: hallCount 1 / officeCount 1 / siloCount 1 / saltHeapCount 1 / dumperCount 2',
  root.userData.hallCount === 1 && root.userData.officeCount === 1
  && root.userData.siloCount === 1 && root.userData.saltHeapCount === 1
  && root.userData.dumperCount === 2);
check('userData: containerCount 2 / pipeStackCount 2 / fenceCount 1 / gateCount 1 / lampCount 2 / groupCount 13',
  root.userData.containerCount === 2 && root.userData.pipeStackCount === 2
  && root.userData.fenceCount === 1 && root.userData.gateCount === 1
  && root.userData.lampCount === 2 && root.userData.groupCount === 13);
check('userData: Material-Listen je 1 geteilte Emissive-Flaeche (Fenster/Leuchte)',
  root.userData.windowMaterials.length === 1 && root.userData.lampMaterials.length === 1);
check('0 PointLights in der P66-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
const neededNames = [
  'bauhof-p66-halle-plinthe', 'bauhof-p66-halle-waende', 'bauhof-p66-halle-dachtraufe',
  'bauhof-p66-halle-dachfirst', 'bauhof-p66-halle-rolltor',
  'bauhof-p66-halle-rolltor-lamelle-1', 'bauhof-p66-halle-rolltor-lamelle-2',
  'bauhof-p66-halle-rolltor-lamelle-3',
  'bauhof-p66-halle-fenster-nord-1', 'bauhof-p66-halle-fenster-nord-2',
  'bauhof-p66-buero-waende', 'bauhof-p66-buero-dach', 'bauhof-p66-buero-tuer',
  'bauhof-p66-buero-fenster',
  'bauhof-p66-silo-sockel', 'bauhof-p66-silo-koerper', 'bauhof-p66-silo-kegel',
  'bauhof-p66-silo-leiter',
  'bauhof-p66-salz-sockel', 'bauhof-p66-salzhaufen',
  'bauhof-p66-zaun-nord', 'bauhof-p66-zaun-west', 'bauhof-p66-zaun-ost',
  'bauhof-p66-zaun-sued-west', 'bauhof-p66-zaun-sued-ost', 'bauhof-p66-zaun-tor'
];
for (const n of neededNames) check(`Mesh vorhanden: ${n}`, !!byName(root, n));
for (const def of L.dumpers) {
  for (const partName of ['fahrgestell', 'kabine', 'kabinenfenster', 'mulde', 'auspuffrohr',
    'rad-1', 'rad-2', 'rad-3', 'rad-4']) {
    check(`Mesh vorhanden: ${def.id}-${partName}`, !!byName(root, `bauhof-p66-${def.id}-${partName}`));
  }
}
for (const def of L.containers) {
  for (const partName of ['koerper', 'tuer', 'deckschiene']) {
    check(`Mesh vorhanden: ${def.id}-${partName}`, !!byName(root, `bauhof-p66-${def.id}-${partName}`));
  }
}
for (const def of L.pipeStacks) {
  for (const partName of ['traeger', 'rohr-1', 'rohr-2', 'rohr-3']) {
    check(`Mesh vorhanden: ${def.id}-${partName}`, !!byName(root, `bauhof-p66-${def.id}-${partName}`));
  }
}
for (const def of L.lamps) {
  check(`Mesh vorhanden: leuchte-${def.id}-mast`, !!byName(root, `bauhof-p66-${def.id}-mast`));
  check(`Mesh vorhanden: leuchte-${def.id}-armatur`, !!byName(root, `bauhof-p66-${def.id}-armatur`));
}
check('genau 21 Zaunpfosten',
  findAll(root, (o) => /^bauhof-p66-zaun-pfosten-\d+$/.test(o.name || '')).length === 21);
check('genau 3 Glow-Flaechen (Buero-Fenster, 2 Leuchtenarmaturen)',
  findAll(root, (o) => o.userData && o.userData.isBauhofP66Glow === true).length === 3);

/* ---------- Exakte 1:1-Masse: Halle und Buero ---------- */
const hallGy = groundHeightAt(L.hall.x, L.hall.z);
const hallGroup = byName(root, 'bauhof-halle-p66');
const hallPos = worldPos(hallGroup);
check('Halle: Gruppe auf groundHeightAt bei (114, -14), First 5,80 / Waende 4,20 / Rolltor 3,20 in userData',
  near(hallPos.x, L.hall.x) && near(hallPos.z, L.hall.z) && near(hallPos.y, hallGy)
  && near(hallGroup.userData.groundY, hallGy)
  && near(hallGroup.userData.topY, hallGy + 5.8) && near(hallGroup.userData.ridgeY, hallGy + 5.8)
  && near(hallGroup.userData.wallTopY, hallGy + 4.2)
  && near(hallGroup.userData.rollerDoorTopY, hallGy + 3.2));
const hallWallBox = worldBox(byName(root, 'bauhof-p66-halle-waende'));
check('Halle: Waende exakt 0..4,20 (14,0 x 8,0, Hallfarbe)',
  near(hallWallBox.min.y, hallGy, 1e-3) && near(hallWallBox.max.y - hallGy, 4.2, 1e-3)
  && near(hallWallBox.max.x - hallWallBox.min.x, 14, 1e-3)
  && near(hallWallBox.max.z - hallWallBox.min.z, 8, 1e-3)
  && byName(root, 'bauhof-p66-halle-waende').material.color.getHex() === C.hall.wallColor);
const ridgeBox = worldBox(byName(root, 'bauhof-p66-halle-dachfirst'));
check('Halle: Dachfirst exakt 4,50..5,80 (Gebaeudespitze 5,80)',
  near(ridgeBox.min.y - hallGy, 4.5, 1e-3) && near(ridgeBox.max.y - hallGy, 5.8, 1e-3));
const rollerBox = worldBox(byName(root, 'bauhof-p66-halle-rolltor'));
check('Halle: Rolltor exakt 0..3,20 und 3,40 breit an der Suedseite',
  near(rollerBox.min.y, hallGy, 1e-3) && near(rollerBox.max.y - hallGy, 3.2, 1e-3)
  && near(rollerBox.max.x - rollerBox.min.x, 3.4, 1e-3)
  && rollerBox.max.z > L.hall.z + 4.0
  && byName(root, 'bauhof-p66-halle-rolltor').material.color.getHex() === C.hall.rollerColor);
const hallWholeBox = worldBox(hallGroup);
check('Halle: Gesamt-AABB exakt Boden..5,80 (Plinthe bis Dachfirst)',
  near(hallWholeBox.min.y, hallGy, 1e-3) && near(hallWholeBox.max.y - hallGy, 5.8, 1e-3));
const officeGy = groundHeightAt(L.office.x, L.office.z);
const officeGroup = byName(root, 'bauhof-buero-p66');
const officePos = worldPos(officeGroup);
check('Buero: Gruppe auf groundHeightAt bei (123,4; -15,5), Waende 3,00 / Fenster 1,4..2,3 in userData',
  near(officePos.x, L.office.x) && near(officePos.z, L.office.z) && near(officePos.y, officeGy)
  && near(officeGroup.userData.groundY, officeGy)
  && near(officeGroup.userData.wallTopY, officeGy + 3.0)
  && near(officeGroup.userData.windowBottomY, officeGy + 1.4)
  && near(officeGroup.userData.windowTopY, officeGy + 2.3));
const officeWallBox = worldBox(byName(root, 'bauhof-p66-buero-waende'));
check('Buero: Waende exakt 0..3,00 (4,0 x 3,0)',
  near(officeWallBox.min.y, officeGy, 1e-3) && near(officeWallBox.max.y - officeGy, 3.0, 1e-3)
  && near(officeWallBox.max.x - officeWallBox.min.x, 4, 1e-3)
  && near(officeWallBox.max.z - officeWallBox.min.z, 3, 1e-3));
const officeDoorBox = worldBox(byName(root, 'bauhof-p66-buero-tuer'));
check('Buero: Tuer exakt 0..2,00 und 0,90 breit an der Suedseite',
  near(officeDoorBox.min.y, officeGy, 1e-3) && near(officeDoorBox.max.y - officeGy, 2.0, 1e-3)
  && near(officeDoorBox.max.x - officeDoorBox.min.x, 0.9, 1e-3)
  && officeDoorBox.max.z > L.office.z + 1.5);
const officeWinBox = worldBox(byName(root, 'bauhof-p66-buero-fenster'));
check('Buero: Fenster exakt 1,40..2,30 mit warmem Glow',
  near(officeWinBox.min.y - officeGy, 1.4, 1e-3) && near(officeWinBox.max.y - officeGy, 2.3, 1e-3)
  && officeWinBox.max.z > L.office.z + 1.5
  && byName(root, 'bauhof-p66-buero-fenster').material.color.getHex() === C.office.windowColor);

/* ---------- Exakte 1:1-Masse: Silo, Salz, Dumper, Container, Rohre ---------- */
const siloGy = groundHeightAt(L.silo.x, L.silo.z);
const siloGroup = byName(root, 'bauhof-silo-p66');
const siloBody = byName(root, 'bauhof-p66-silo-koerper');
const siloBodyBox = worldBox(siloBody);
check('Silo: Koerper-Zylinder r exakt 1,6, exakt 0..6,00',
  siloBody.geometry.parameters.radiusTop === 1.6 && siloBody.geometry.parameters.radiusBottom === 1.6
  && near(siloBodyBox.min.y, siloGy, 1e-3) && near(siloBodyBox.max.y - siloGy, 6.0, 1e-3)
  && siloBody.material.color.getHex() === C.silo.bodyColor);
const siloCone = byName(root, 'bauhof-p66-silo-kegel');
const siloConeBox = worldBox(siloCone);
check('Silo: Kegeldach r exakt 1,8, exakt 6,00..7,50 (Gesamtspitze 7,50)',
  siloCone.geometry.parameters.radius === 1.8 && siloCone.geometry.parameters.height === 1.5
  && near(siloConeBox.min.y - siloGy, 6.0, 1e-3) && near(siloConeBox.max.y - siloGy, 7.5, 1e-3));
const siloWholeBox = worldBox(siloGroup);
check('Silo: Gesamt-AABB exakt Boden..7,50, Koerperbreite 3,20',
  near(siloWholeBox.min.y, siloGy, 1e-3) && near(siloWholeBox.max.y - siloGy, 7.5, 1e-3)
  && near(siloBodyBox.max.x - siloBodyBox.min.x, 3.2, 0.05));
const saltGy = groundHeightAt(L.saltHeap.x, L.saltHeap.z);
const saltCone = byName(root, 'bauhof-p66-salzhaufen');
const saltBox = worldBox(saltCone);
check('Salzhaufen: Kegel r exakt 2,2, exakt 0..1,60, blasse Farbe',
  saltCone.geometry.parameters.radius === 2.2 && saltCone.geometry.parameters.height === 1.6
  && near(saltBox.min.y, saltGy, 1e-3) && near(saltBox.max.y - saltGy, 1.6, 1e-3)
  && saltCone.material.color.getHex() === C.saltHeap.color);
for (const def of L.dumpers) {
  const gy = groundHeightAt(def.x, def.z);
  const chassisBox = worldBox(byName(root, `bauhof-p66-${def.id}-fahrgestell`));
  check(`Dumper ${def.id}: Fahrgestell exakt 3,40 lang (Gesamtlaenge) bei (${def.x}, ${def.z})`,
    near(chassisBox.max.x - chassisBox.min.x, 3.4, 1e-3)
    && near(chassisBox.min.y - gy, 0.3, 1e-3));
  const cabBox = worldBox(byName(root, `bauhof-p66-${def.id}-kabine`));
  const bedBox = worldBox(byName(root, `bauhof-p66-${def.id}-mulde`));
  check(`Dumper ${def.id}: Kabine vorn (orange) und Mulde hinten getrennt`,
    cabBox.min.x > bedBox.max.x
    && byName(root, `bauhof-p66-${def.id}-kabine`).material.color.getHex() === C.dumper.cabColor);
  const wheelBox = worldBox(byName(root, `bauhof-p66-${def.id}-rad-1`));
  check(`Dumper ${def.id}: Rad 1 exakt 0..0,60 am Boden`,
    near(wheelBox.min.y, gy, 1e-3) && near(wheelBox.max.y - gy, 0.6, 1e-3));
  const wholeBox = worldBox(byName(root, `bauhof-${def.id}-p66`));
  check(`Dumper ${def.id}: Gesamt-AABB 3,40 lang ab Boden`,
    near(wholeBox.max.x - wholeBox.min.x, 3.4, 1e-3) && near(wholeBox.min.y, gy, 1e-3));
}
for (const [idx, def] of L.containers.entries()) {
  const gy = groundHeightAt(def.x, def.z);
  const bodyBox = worldBox(byName(root, `bauhof-p66-${def.id}-koerper`));
  const expectColor = idx === 0 ? C.container.rustColor : C.container.redColor;
  check(`Container ${def.id}: Koerper exakt 6,0 x 2,6 x 2,4 ab Boden (${idx === 0 ? 'Rost' : 'Rot'})`,
    near(bodyBox.max.x - bodyBox.min.x, 6.0, 1e-3)
    && near(bodyBox.max.z - bodyBox.min.z, 2.4, 1e-3)
    && near(bodyBox.min.y, gy, 1e-3) && near(bodyBox.max.y - gy, 2.6, 1e-3)
    && byName(root, `bauhof-p66-${def.id}-koerper`).material.color.getHex() === expectColor);
}
for (const def of L.pipeStacks) {
  const gy = groundHeightAt(def.x, def.z);
  const pipe1 = byName(root, `bauhof-p66-${def.id}-rohr-1`);
  const pipe1Box = worldBox(pipe1);
  check(`Rohrstapel ${def.id}: Rohr r exakt 0,28, Laenge exakt 4,0 laengs x, auf Traeger`,
    pipe1.geometry.parameters.radiusTop === 0.28 && pipe1.geometry.parameters.height === 4.0
    && near(pipe1Box.max.x - pipe1Box.min.x, 4.0, 1e-3)
    && pipe1Box.min.y - gy >= 0.18 - 1e-3 && pipe1Box.min.y - gy < 0.3);
  const wholeBox = worldBox(byName(root, `bauhof-${def.id}-p66`));
  check(`Rohrstapel ${def.id}: Gesamt-AABB exakt Boden..1,22 (oberstes Rohr, Segment-AABB)`,
    near(wholeBox.min.y, gy, 1e-3) && near(wholeBox.max.y - gy, 1.22, 0.02));
}

/* ---------- Zaun, Tor und Hofleuchten ---------- */
const fenceGroup = byName(root, 'bauhof-zaun-p66');
const depotGy = groundHeightAt(L.depot.x, L.depot.z);
const fenceNorthBox = worldBox(byName(root, 'bauhof-p66-zaun-nord'));
check('Zaun: Nordpanel exakt 30,0 lang und 1,80 hoch an z = -21',
  near(fenceNorthBox.max.x - fenceNorthBox.min.x, 30, 1e-3)
  && near(fenceNorthBox.max.y - depotGy, 1.8, 1e-3)
  && near(fenceNorthBox.min.y, depotGy, 1e-3)
  && near(fenceNorthBox.min.z, L.depot.z - 11, 0.1));
const southWestBox = worldBox(byName(root, 'bauhof-p66-zaun-sued-west'));
const southEastBox = worldBox(byName(root, 'bauhof-p66-zaun-sued-ost'));
check('Zaun: Suedseite mit 4,0 m Torluecke (Westpanel bis x 118, Ostpanel ab x 122)',
  near(southWestBox.max.x, L.depot.x - 2, 1e-3)
  && near(southEastBox.min.x, L.depot.x + 2, 1e-3)
  && near(southEastBox.min.x - southWestBox.max.x, C.fence.gateW, 1e-3));
const gateMesh = byName(root, 'bauhof-p66-zaun-tor');
const gateBox = worldBox(gateMesh);
check('Zaun: Torpanel 4,0 breit, geoeffnet gedreht an der Suedluecke',
  gateMesh && gateMesh.rotation.y !== 0
  && near(gateMesh.geometry.parameters.width, 4.0, 1e-3)
  && gateBox.min.z > L.depot.z + 9 && gateBox.max.z < L.depot.z + 16);
const fenceWholeBox = worldBox(fenceGroup);
check('Zaun: Gesamt-AABB 30,0 x 22,0 um die Depotmitte (ohne Torfluegel)',
  near(fenceWholeBox.max.x - fenceWholeBox.min.x, 30, 0.2)
  && near(fenceWholeBox.min.x, L.depot.x - 15, 0.1)
  && near(fenceWholeBox.max.x, L.depot.x + 15, 0.1));
for (const def of L.lamps) {
  const gy = groundHeightAt(def.x, def.z);
  const grp = byName(root, `bauhof-${def.id}-p66`);
  check(`Leuchte ${def.id}: Gruppe auf (${def.x}, ${def.z}) groundHeightAt, Spitze 4,60 in userData`,
    grp && near(grp.userData.groundY, gy) && near(grp.position.x, def.x - L.depot.x)
    && near(grp.position.z, def.z - L.depot.z)
    && near(grp.userData.topY, gy + 4.6)
    && near(grp.userData.headBottomY, gy + 4.4) && near(grp.userData.headTopY, gy + 4.6));
  const mastBox = worldBox(byName(root, `bauhof-p66-${def.id}-mast`));
  check(`Leuchte ${def.id}: Mast exakt 0..4,40 (0,18 stark, Stahlgrau)`,
    near(mastBox.min.y, gy, 1e-3) && near(mastBox.max.y - gy, 4.4, 1e-3)
    && byName(root, `bauhof-p66-${def.id}-mast`).material.color.getHex() === C.lamps.postColor);
  const headBox = worldBox(byName(root, `bauhof-p66-${def.id}-armatur`));
  check(`Leuchte ${def.id}: Warme Armatur exakt 4,40..4,60 (Gesamtspitze 4,60)`,
    near(headBox.min.y - gy, 4.4, 1e-3) && near(headBox.max.y - gy, 4.6, 1e-3)
    && byName(root, `bauhof-p66-${def.id}-armatur`).material.color.getHex() === C.lamps.headColor);
  const wholeBox = worldBox(grp);
  check(`Leuchte ${def.id}: Gesamt-AABB exakt Boden..4,60`,
    near(wholeBox.min.y, gy, 1e-3) && near(wholeBox.max.y - gy, 4.6, 1e-3));
}

/* ---------- Tag/Nacht-Glow mit feinem Puls ---------- */
check('Regel Glow: 12:00 Tag 0,35 / 22:00 Nacht 2,2',
  bauhofP66GlowAt(12) === 0.35 && bauhofP66GlowAt(22) === 2.2);
check('Regel Glow: 18:59 Tag / 19:00 Nacht / 00:00 Nacht / 06:00 Tag',
  bauhofP66GlowAt(18.99) === 0.35 && bauhofP66GlowAt(19) === 2.2
  && bauhofP66GlowAt(0) === 2.2 && bauhofP66GlowAt(6) === 0.35);
check('Regel Glow: NaN/undefined faellt auf Tag 0,35, 36:00 = 12:00 Tag, -1 = 23:00 Nacht',
  bauhofP66GlowAt(NaN) === 0.35 && bauhofP66GlowAt(undefined) === 0.35
  && bauhofP66GlowAt(36) === 0.35 && bauhofP66GlowAt(-1) === 2.2);
check('CFG Glow einheitlich: Buero und Leuchten Tag 0,35 / Nacht 2,2 / Puls 0,15',
  [C.office, C.lamps].every((g) => g.dayIntensity === 0.35
    && g.nightIntensity === 2.2 && g.pulseAmp === 0.15));
const root2 = createBauhofP66();
const updDay = updateBauhofP66(root2, 0.016, 12, 0);
check('Update Tag (elapsed 0): 3 Glow-Flaechen, Glow exakt 0,35, Puls 0',
  updDay.glowFaces === 3 && updDay.glowIntensity === 0.35
  && updDay.baseIntensity === 0.35 && updDay.pulse === 0);
check('Update Tag: alle Material-Listen exakt 0,35',
  [root2.userData.windowMaterials, root2.userData.lampMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity === 0.35)));
const updPulse = updateBauhofP66(root2, 0.016, 12, 0.5);
check('Puls: elapsed 0,5 s aendert den Pegel im Tagband 0,20..0,50 (Basis 0,35 +- 0,15)',
  updPulse.glowIntensity !== updDay.glowIntensity
  && updPulse.glowIntensity >= 0.2 && updPulse.glowIntensity <= 0.5
  && Math.abs(updPulse.pulse) <= 0.15 && Number.isFinite(updPulse.glowIntensity));
const updNight = updateBauhofP66(root2, 0.016, 22, 0);
check('Update Nacht (elapsed 0): Glow exakt 2,2 auf allen Listen',
  updNight.glowIntensity === 2.2 && updNight.glowFaces === 3
  && [root2.userData.windowMaterials, root2.userData.lampMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity === 2.2)));
const updNightPulse = updateBauhofP66(root2, 0.016, 22, 1.25);
check('Puls Nacht: Pegel bleibt im Band 2,05..2,35 und endlich',
  updNightPulse.glowIntensity >= 2.05 && updNightPulse.glowIntensity <= 2.35
  && Number.isFinite(updNightPulse.glowIntensity));
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateBauhofP66(root2, NaN, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, Puls 0 und endlich',
  !updNaNThrew && updNaN.glowIntensity === 0.35 && updNaN.pulse === 0
  && [updNaN.glowIntensity, updNaN.baseIntensity, updNaN.pulse].every(Number.isFinite));
const updNeg = updateBauhofP66(root2, 0.016, 12, -3);
check('Update negativ elapsed: endlich, Tagband 0,20..0,50 (kein Wurf, kein NaN)',
  Number.isFinite(updNeg.glowIntensity) && updNeg.glowIntensity >= 0.2 && updNeg.glowIntensity <= 0.5);
const updNull = updateBauhofP66(null, 0.016, 22, 0);
check('Update ohne Baum: Zaehler 0, Nacht-Regel 2,2 trotzdem zurueckgegeben',
  updNull.glowFaces === 0 && updNull.glowIntensity === 2.2);
const updUndef = updateBauhofP66(undefined, undefined, undefined, undefined);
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
  ['Halle', L.hall], ['Buero', L.office], ['Silo', L.silo], ['Salzhaufen', L.saltHeap],
  ...L.dumpers.map((d) => [`Dumper ${d.id}`, d]),
  ...L.containers.map((d) => [`Container ${d.id}`, d]),
  ...L.pipeStacks.map((d) => [`Rohrstapel ${d.id}`, d]),
  ...L.lamps.map((d) => [`Leuchte ${d.id}`, d])
];
const rectItems = [
  ['Depot-Zaun', rectOf(L.depot.x, L.depot.z, L.depot.footprint.hw, L.depot.footprint.hd)],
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
for (const [label, def] of [['Depot', L.depot], ...subDefs]) {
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
check('Baeume frei: kein Stamm im Umkreis der P66-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P66-Fussabdruck auf einem Acker',
  rectItems.every(([, r]) => fields.every((f) => rectsDisjoint(r, rectOf(f.x, f.z, f.w / 2, f.d / 2)))));
const lanternPts = lanternPoints();
check('Bestands-Laternen frei: jedes P66-Rechteck >= 1,0 m ab jedem Strassenlaternen-Punkt',
  rectItems.every(([, r]) => lanternPts.every((p) => rectPointDist(r, p.x, p.z) >= 1.0)));
check('Kirche/Schule frei: jedes P66-Rechteck mit Abstand zur Ortskirche und Grundschule',
  rectItems.every(([, r]) => rectPointDist(r, HESEPE_WORLD.churchX, HESEPE_WORLD.churchZ) >= 24
    && rectPointDist(r, HESEPE_WORLD.schoolX, HESEPE_WORLD.schoolZ) >= 25));
check('Kernrechtecke frei: kein P66-Teil in Kern, Campus oder Gewerbe',
  rectItems.every(([, r]) => rectsDisjoint(r, HESEPE_WORLD.coreRect)
    && rectsDisjoint(r, HESEPE_WORLD.campusRect)
    && rectsDisjoint(r, HESEPE_WORLD.gewerbeRect)));

/* ---------- Disjunktheit: Bestands-Pfeiler P19 bis P64 ---------- */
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
  FARM_SHOP_P62_LAYOUT, BLACKSMITH_P63_LAYOUT, STELLWERK_P64_LAYOUT, VILLAGE_CHARM_LAYOUT,
  BUS_SHELTER_LAYOUT, COURTYARD_PROP_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT,
  HESEPE_BUS_STOPS, HESEPE_FASTTRAVEL_STOPS
]) collectPointsR(layout, pillarPoints);
check('Pfeiler-Punktinventar P19-P64 gesammelt (> 500 Punkte)', pillarPoints.length > 500);
for (const [label, r] of rectItems) {
  check(`P19-P64 frei: ${label} ausserhalb aller Alt-Pfeiler-Fussradien`,
    pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r));
}
let minPillarCentre = Infinity;
for (const p of pillarPoints) {
  minPillarCentre = Math.min(minPillarCentre, dist(L.depot.x, L.depot.z, p.x, p.z));
}
check(`P19-P64 Mitte frei: Depotmitte ${minPillarCentre.toFixed(1)} m ab naechstem Alt-Pfeiler-Punkt (>= 25 m)`,
  minPillarCentre >= C.clearance.minPillarCenterM);
check('P64-Punkte gesondert frei: kein P66-Rechteck in den P64-Fussradien',
  pillarPoints.length > 0 && rectItems.every(([, r]) =>
    [STELLWERK_P64_LAYOUT.stellwerk, STELLWERK_P64_LAYOUT.watercrane, STELLWERK_P64_LAYOUT.buffer,
      ...STELLWERK_P64_LAYOUT.lamps]
      .every((d) => rectPointDist(r, d.x, d.z) > d.footprintR)));
const subRects = rectItems.slice(1);
check('P66 intern: alle 11 Teil-Fussabdruecke paarweise disjunkt',
  subRects.every(([, a], i, arr) => arr.every(([, b], j) => i >= j || rectsDisjoint(a, b))));

/* ---------- Benutzerdefinierte Hoehenfunktion ---------- */
const flat = createBauhofP66(() => 2.5);
flat.updateMatrixWorld(true);
const flatRidgeBox = worldBox(byName(flat, 'bauhof-p66-halle-dachfirst'));
check('heightAt benutzerdefiniert: Hallenfirst folgt (Oberkante 8,30)',
  near(flatRidgeBox.max.y, 8.3, 1e-3));
const flatSiloBox = worldBox(byName(flat, 'bauhof-p66-silo-kegel'));
check('heightAt benutzerdefiniert: Silokegel folgt (Oberkante 10,00)',
  near(flatSiloBox.max.y, 10.0, 1e-3));
const flatLampBox = worldBox(byName(flat, 'bauhof-p66-hofleuchte-1-armatur'));
check('heightAt benutzerdefiniert: Leuchtenarmatur folgt (Oberkante 7,10)',
  near(flatLampBox.max.y, 7.1, 1e-3));
const flatOfficeWinBox = worldBox(byName(flat, 'bauhof-p66-buero-fenster'));
check('heightAt benutzerdefiniert: Buero-Fenster folgt (3,90..4,80)',
  near(flatOfficeWinBox.min.y, 3.9, 1e-3) && near(flatOfficeWinBox.max.y, 4.8, 1e-3));
const fallback = createBauhofP66(null);
fallback.updateMatrixWorld(true);
const fallbackRidgeBox = worldBox(byName(fallback, 'bauhof-p66-halle-dachfirst'));
check('heightAt null faellt auf groundHeightAt zurueck',
  near(fallbackRidgeBox.max.y, groundHeightAt(L.hall.x, L.hall.z) + 5.8, 1e-3));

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
check('counts.bauhofP66 === 1 / depotHallsP66 === 1 / officeAnnexesP66 === 1 / silosP66 === 1 / saltHeapsP66 === 1',
  world.counts.bauhofP66 === 1 && world.counts.depotHallsP66 === 1
  && world.counts.officeAnnexesP66 === 1 && world.counts.silosP66 === 1
  && world.counts.saltHeapsP66 === 1);
check('counts.dumpersP66 === 2 / containersP66 === 2 / pipeStacksP66 === 2 / fencesP66 === 1 / gatesP66 === 1 / yardLampsP66 === 2',
  world.counts.dumpersP66 === 2 && world.counts.containersP66 === 2
  && world.counts.pipeStacksP66 === 2 && world.counts.fencesP66 === 1
  && world.counts.gatesP66 === 1 && world.counts.yardLampsP66 === 2);
check('Return-Objekt: bauhofP66 ist die gebaute Gruppe',
  !!world.bauhofP66 && world.bauhofP66.name === 'hesepe-bauhof-p66');
check('Weltgruppe enthaelt die P66-Gruppe als Kind',
  world.group.children.includes(world.bauhofP66));
check('Weltgruppe: P66 ohne PointLights',
  findAll(world.bauhofP66, (o) => o.isPointLight === true).length === 0);
check('Hindernis-Kreise: Halle, Buero, Silo, Salz, Dumper, Container, Rohre und Leuchten registriert',
  obstacles.some((o) => dist(o.x, o.z, 114, -14) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 123.4, -15.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 130, -16) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 132, -4) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 116, -7) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 119, -1.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 128, -7.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 133, -19) < 0.01));
check('Bulli-Blocker: Halle, Silo, Salz, Dumper, Container und Leuchten registriert',
  blockers.some((o) => dist(o.x, o.z, 114, -14) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 130, -16) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 123, -7) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 112, -1.5) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 107, -1) < 0.01));
world.tick(0.016, { hour: 12, elapsed: 0 });
check('Tick Tag: Buero-Fenster/Leuchten exakt 0,35 (elapsed 0)',
  [world.bauhofP66.userData.windowMaterials, world.bauhofP66.userData.lampMaterials]
    .every((list) => list.every((m) => near(m.emissiveIntensity, 0.35))));
world.tick(0, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: alle Glow-Listen im Nachtband 2,05..2,35',
  [world.bauhofP66.userData.windowMaterials, world.bauhofP66.userData.lampMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity >= 2.05 && m.emissiveIntensity <= 2.35)));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf, Materialien bleiben endlich',
  tickNaNOk
  && [world.bauhofP66.userData.windowMaterials, world.bauhofP66.userData.lampMaterials]
    .every((list) => list.every((m) => Number.isFinite(m.emissiveIntensity))));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p66Start = src.indexOf('Grafik-Detail Pfeiler 66');
const p66Next = src.indexOf('Grafik-Detail Pfeiler', p66Start + 1);
const p66Build = src.indexOf('export function buildHesepeWorld');
const p66EndCandidates = [p66Next, p66Build].filter((idx) => idx > p66Start);
const p66End = p66EndCandidates.length > 0 ? Math.min(...p66EndCandidates) : -1;
const p66Section = p66Start >= 0 && p66End > p66Start ? src.slice(p66Start, p66End) : '';
check('Quelle: P66-Abschnitt gefunden', p66Section.length > 8000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P66-Abschnitt',
  !p66Section.includes(badMark1) && !p66Section.includes(badMark2));
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P66-Exporte im Quelltext vorhanden',
  /export const BAUHOF_P66_CFG/.test(src)
  && /export const BAUHOF_P66_LAYOUT/.test(src)
  && /export function createBauhofP66\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateBauhofP66\(p66, step, hour, elapsed\)/.test(src)
  && /export function bauhofP66GlowAt\(hour\)/.test(src));
const p66ReturnLines = src.split('\n').map((line) => line.trim());
const p66PredIdx = p66ReturnLines.indexOf('stellwerkP64,');
const p66OwnIdx = p66ReturnLines.indexOf('bauhofP66,');
check('Quelle: Tick-Einbindung und gestapelte Return-Einbindung vorhanden',
  src.includes('updateBauhofP66(bauhofP66, step, ctx.hour, elapsed)')
  && p66PredIdx >= 0 && p66OwnIdx > p66PredIdx
  && p66ReturnLines.filter((line) => line === 'bauhofP66,').length === 1);
check('Quelle: Bau-Einbindung und counts-Einbindung vorhanden',
  src.includes('createBauhofP66(groundHeightAt)')
  && src.includes('bauhofP66: 1,')
  && src.includes('yardLampsP66: BAUHOF_P66_LAYOUT.lamps.length'));

console.log(`\nErgebnis P66: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;




/* Web-Grafik-Pfeiler 65 (1:1-Massstab, Spieler 1,75 m):
   Wasserturm: 4 geneigte Gitterbeine (Fuss 2,8 m halbe
   Breite, oben 1,9 m) bis zur Tankplattform 13,50 m,
   Kreuzverbaende auf 2 Ebenen (16 Streben), Tankzylinder
   r 3,20 m von 14,50 bis 18,60 m, Kegeldach bis 20,20 m,
   zentrales Steigrohr r 0,35 m, Leiter mit Schutzkorb an
   einem Bein, Ventilhaeuschen 3,0 x 2,0 m (Waende 2,80 m,
   Tuer 0,9 x 2,0 m), Spiel-Schildtafel und 2 Hofleuchten
   (Koepfe 3,00 m, nur emissive) als EINE Gruppe
   `hesepe-wasserturm-p65` (src/hesepe_world.js).
   Turmmitte (80, -40): Fussabdruck-Kante >= 4,5 m ab
   jeder Fahrbahn-Mittellinie, >= 11 m ab Gleisachse x = 360,
   Mitte >= 25 m ab jedem Bestands-Pfeiler P19 bis P66.
   Geprueft werden Mengen (66 Meshes), exakte 1:1-Masse per
   Welt-AABB, heightAt-Platzierung, Abstände, Tag/Nacht-Glow
   (0,35/2,2) mit Puls, NaN-Schutz, 0 PointLights,
   unveraendertes statisches Budget (353/27/3985) und
   Disjunktheit zu Haeusern, Baeumen, Feldern,
   Laternenpunkten, Kirche, Schule und allen Pfeilern
   P19 bis P66, Quellen-Einbindung inkl. gestapelter
   Reihenfolge bauhofP66 -> wasserturmP65. */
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
  WOCHENMARKT_P53_LAYOUT, STELLWERK_P64_LAYOUT,
  WASSERTURM_P65_CFG, WASSERTURM_P65_LAYOUT,
  wasserturmP65GlowAt, buildHesepeWorld, createWasserturmP65, generateFields, generateHouses,
  generateTrees, groundHeightAt, lanternPoints, updateWasserturmP65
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
const C = WASSERTURM_P65_CFG;
const L = WASSERTURM_P65_LAYOUT;
check('Exporte: createWasserturmP65 ist Funktion', typeof createWasserturmP65 === 'function');
check('Exporte: updateWasserturmP65 ist Funktion', typeof updateWasserturmP65 === 'function');
check('Exporte: wasserturmP65GlowAt ist Funktion', typeof wasserturmP65GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m', C.reference.playerH === 1.75);
check('CFG Abstand: Strasse >= 4,5 / Gleis >= 11 / Pfeiler-Mitte >= 25',
  C.clearance.minRoadClearM === 4.5 && C.clearance.minRailClearM === 11
  && C.clearance.minPillarCenterM === 25);
check('CFG Turm: Beine 2,8 auf 1,9 halbe Breite, Plattform exakt 13,50, Staerke 0,28',
  C.tower.legBottomHalf === 2.8 && C.tower.legTopHalf === 1.9
  && C.tower.platformY === 13.5 && C.tower.legThickness === 0.28);
check('CFG Verbaende: 2 Ebenen exakt 3,50..6,50 und 8,00..11,00 (je 4 Flaechen x 2 = 16)',
  C.tower.braceLevels.length === 2
  && C.tower.braceLevels[0].y0 === 3.5 && C.tower.braceLevels[0].y1 === 6.5
  && C.tower.braceLevels[1].y0 === 8.0 && C.tower.braceLevels[1].y1 === 11.0);
check('CFG Tank: r exakt 3,20, 14,50..18,60 (Hoehe 4,10), Kegel bis exakt 20,20',
  C.tower.tankRadius === 3.2 && C.tower.tankBottomY === 14.5
  && C.tower.tankTopY === 18.6 && C.tower.coneH === 1.6
  && near(C.tower.tankTopY + C.tower.coneH, C.tower.roofTopY)
  && C.tower.roofTopY === 20.2 && C.tower.coneRadius === 3.6);
check('CFG Steigrohr: r exakt 0,35, bis exakt 14,50 (Tankboden)',
  C.tower.riserRadius === 0.35 && C.tower.riserTopY === 14.5);
check('CFG Ventilhaus: 3,0 x 2,0, Waende exakt 2,80, Dach 2,98, Tuer 0,9 x 2,0',
  C.valveHouse.w === 3.0 && C.valveHouse.d === 2.0 && C.valveHouse.wallTopY === 2.8
  && C.valveHouse.roofTopY === 2.98 && C.valveHouse.doorW === 0.9
  && C.valveHouse.doorH === 2.0);
check('CFG Schild/Leuchten: Tafel 1,8 x 1,0 bei 1,90, 2 Leuchten Koepfe exakt 2,80..3,00, Tag 0,35 / Nacht 2,2',
  C.sign.panelW === 1.8 && C.sign.panelH === 1.0 && C.sign.panelCenterY === 1.9
  && C.lamps.count === 2 && C.lamps.totalH === 3.0
  && C.lamps.headY0 === 2.8 && C.lamps.headY1 === 3.0 && C.lamps.shaftTopY === 2.8
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2
  && C.lamps.pulseAmp === 0.15);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Turmmitte (80, -40), Strasse 24, Gleis 280, Hof 7,2 x 6,2 halbe Breite',
  L.tower.x === 80 && L.tower.z === -40 && L.tower.roadDistM === 24
  && L.tower.trackDistM === 280
  && near(L.tower.trackDistM, Math.abs(HESEPE_WORLD.railX - L.tower.x))
  && L.yard.footprint.hw === 7.2 && L.yard.footprint.hd === 6.2);
check('Layout: Ventilhaus (85, -39,5) Strasse 24,5 / Gleis 275, Schild (75,4; -36,2) 27,8 / 284,6',
  L.valveHouse.x === 85 && L.valveHouse.z === -39.5 && L.valveHouse.roadDistM === 24.5
  && L.valveHouse.trackDistM === 275
  && L.sign.x === 75.4 && L.sign.z === -36.2 && L.sign.roadDistM === 27.8
  && near(L.sign.trackDistM, 284.6));
check('Layout: 2 Hofleuchten mit exakten Mitten (74,5; -45) und (86,8; -44,5)',
  L.lamps.map((d) => `${d.x},${d.z}`).join(';') === '74.5,-45;86.8,-44.5'
  && L.lamps[0].roadDistM === 19 && L.lamps[0].trackDistM === 285.5
  && L.lamps[1].roadDistM === 19.5 && near(L.lamps[1].trackDistM, 273.2));
check('Layout: Strassen- und Gleisabstaende alle ueber den Mindestmassen (Mitte)',
  [L.yard, L.tower, L.valveHouse, L.sign, ...L.lamps]
    .every((d) => d.roadDistM >= C.clearance.minRoadClearM
      && d.trackDistM >= C.clearance.minRailClearM));

/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createWasserturmP65();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-wasserturm-p65', root.name === 'hesepe-wasserturm-p65');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 5 Kinder (Turm, Ventilhaus, Schild, 2 Hofleuchten)',
  root.children.length === 5);
check('Kinder-Reihenfolge: Turm, Ventilhaus, Schild, Leuchten',
  root.children.map((c) => c.name).join(',')
  === 'wasserturm-turm-p65,wasserturm-ventilhaus-p65,wasserturm-schild-p65,'
  + 'wasserturm-hofleuchte-1-p65,wasserturm-hofleuchte-2-p65');
check('genau 66 Meshes (50 Turm + 6 Ventilhaus + 4 Schild + 6 Leuchten)',
  findAll(root, (o) => o.isMesh === true).length === 66);
check('userData: towerCount 1 / legCount 4 / braceCount 16 / ladderRungCount 10',
  root.userData.towerCount === 1 && root.userData.legCount === 4
  && root.userData.braceCount === 16 && root.userData.ladderRungCount === 10);
check('userData: valveHouseCount 1 / signCount 1 / lampCount 2 / groupCount 5',
  root.userData.valveHouseCount === 1 && root.userData.signCount === 1
  && root.userData.lampCount === 2 && root.userData.groupCount === 5);
check('userData: Material-Listen je 1 geteilte Emissive-Flaeche (Leuchte)',
  root.userData.lampMaterials.length === 1);
check('0 PointLights in der P65-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
const neededNames = [
  'wasserturm-p65-bein-1', 'wasserturm-p65-bein-2', 'wasserturm-p65-bein-3',
  'wasserturm-p65-bein-4', 'wasserturm-p65-bein-fundament-1',
  'wasserturm-p65-tankplattform', 'wasserturm-p65-tank',
  'wasserturm-p65-tankband-1', 'wasserturm-p65-tankband-2',
  'wasserturm-p65-kegeldach', 'wasserturm-p65-steigrohr',
  'wasserturm-p65-steigrohr-flansch', 'wasserturm-p65-zuleitung',
  'wasserturm-p65-leiter-holm-1', 'wasserturm-p65-leiter-holm-2',
  'wasserturm-p65-ventilhaus-plinthe', 'wasserturm-p65-ventilhaus-waende',
  'wasserturm-p65-ventilhaus-dach', 'wasserturm-p65-ventilhaus-tuer',
  'wasserturm-p65-ventilhaus-tuergriff', 'wasserturm-p65-ventilhaus-fenster',
  'wasserturm-p65-schild-pfosten-1', 'wasserturm-p65-schild-pfosten-2',
  'wasserturm-p65-schild-ruecken', 'wasserturm-p65-schild-tafel'
];
for (const n of neededNames) check(`Mesh vorhanden: ${n}`, !!byName(root, n));
for (const def of L.lamps) {
  check(`Mesh vorhanden: leuchte-${def.id}-sockel`, !!byName(root, `wasserturm-p65-${def.id}-sockel`));
  check(`Mesh vorhanden: leuchte-${def.id}-mast`, !!byName(root, `wasserturm-p65-${def.id}-mast`));
  check(`Mesh vorhanden: leuchte-${def.id}-armatur`, !!byName(root, `wasserturm-p65-${def.id}-armatur`));
}
check('genau 4 Beine und 4 Fundamente',
  findAll(root, (o) => /^wasserturm-p65-bein-\d$/.test(o.name || '')).length === 4
  && findAll(root, (o) => /^wasserturm-p65-bein-fundament-\d$/.test(o.name || '')).length === 4);
check('genau 16 Verbandstreben (2 Ebenen x 4 Flaechen x 2 Diagonalen)',
  findAll(root, (o) => /^wasserturm-p65-verband-\d+-[ab]$/.test(o.name || '')).length === 16);
check('genau 10 Leitersprossen und 6 Schutzkorb-Streben (3 Boegen)',
  findAll(root, (o) => /^wasserturm-p65-leiter-sprosse-\d+$/.test(o.name || '')).length === 10
  && findAll(root, (o) => /^wasserturm-p65-leiter-korb-\d+-[ab]$/.test(o.name || '')).length === 6);
check('genau 2 Glow-Flaechen (2 Hofleuchtenarmaturen)',
  findAll(root, (o) => o.userData && o.userData.isWasserturmP65Glow === true).length === 2);

/* ---------- Exakte 1:1-Masse: Turm, Tank, Rohr, Leiter ---------- */
const towerGy = groundHeightAt(L.tower.x, L.tower.z);
const towerGroup = byName(root, 'wasserturm-turm-p65');
const towerPos = worldPos(towerGroup);
check('Turm: Gruppe auf groundHeightAt bei (80, -40), Spitze 20,20 / Plattform 13,50 / Tank 14,50..18,60 in userData',
  near(towerPos.x, L.tower.x) && near(towerPos.z, L.tower.z) && near(towerPos.y, towerGy)
  && near(towerGroup.userData.groundY, towerGy)
  && near(towerGroup.userData.topY, towerGy + 20.2)
  && near(towerGroup.userData.platformY, towerGy + 13.5)
  && near(towerGroup.userData.tankBottomY, towerGy + 14.5)
  && near(towerGroup.userData.tankTopY, towerGy + 18.6)
  && near(towerGroup.userData.riserTopY, towerGy + 14.5));
for (let i = 1; i <= 4; i++) {
  const legBox = worldBox(byName(root, `wasserturm-p65-bein-${i}`));
  check(`Bein ${i}: geneigte Strebe vom Fuss (ca. 0) bis zur Plattform (ca. 13,50)`,
    legBox.min.y - towerGy >= 0 && legBox.min.y - towerGy < 0.5
    && legBox.max.y - towerGy >= 13.5 && legBox.max.y - towerGy < 13.65);
}
const deckBox = worldBox(byName(root, 'wasserturm-p65-tankplattform'));
check('Plattform: Platte exakt 7,0 x 7,0, Oberkante exakt 13,50',
  near(deckBox.max.x - deckBox.min.x, 7.0, 1e-3)
  && near(deckBox.max.z - deckBox.min.z, 7.0, 1e-3)
  && near(deckBox.max.y - towerGy, 13.5, 1e-3));
const tankMesh = byName(root, 'wasserturm-p65-tank');
const tankBox = worldBox(tankMesh);
check('Tank: Zylinder r exakt 3,20, exakt 14,50..18,60',
  tankMesh.geometry.parameters.radiusTop === 3.2
  && tankMesh.geometry.parameters.radiusBottom === 3.2
  && near(tankBox.min.y - towerGy, 14.5, 1e-3) && near(tankBox.max.y - towerGy, 18.6, 1e-3)
  && near(tankBox.max.x - tankBox.min.x, 6.4, 0.05)
  && tankMesh.material.color.getHex() === C.tower.tankColor);
const coneMesh = byName(root, 'wasserturm-p65-kegeldach');
const coneBox = worldBox(coneMesh);
check('Kegeldach: Kegel r exakt 3,60, h exakt 1,60, exakt 18,60..20,20 (Gebaeudespitze)',
  coneMesh.geometry.parameters.radius === 3.6 && coneMesh.geometry.parameters.height === 1.6
  && near(coneBox.min.y - towerGy, 18.6, 1e-3) && near(coneBox.max.y - towerGy, 20.2, 1e-3));
const riserMesh = byName(root, 'wasserturm-p65-steigrohr');
const riserBox = worldBox(riserMesh);
check('Steigrohr: Zylinder r exakt 0,35, exakt 0..14,50 zentral',
  riserMesh.geometry.parameters.radiusTop === 0.35
  && riserMesh.geometry.parameters.radiusBottom === 0.35
  && riserMesh.geometry.parameters.height === 14.5
  && near(riserBox.min.y, towerGy, 1e-3) && near(riserBox.max.y - towerGy, 14.5, 1e-3)
  && near((riserBox.min.x + riserBox.max.x) / 2, L.tower.x, 1e-3)
  && near((riserBox.min.z + riserBox.max.z) / 2, L.tower.z, 1e-3));
const towerWholeBox = worldBox(towerGroup);
check('Turm: Gesamt-AABB exakt Boden..20,20 (Fundament bis Kegeldachspitze)',
  near(towerWholeBox.min.y, towerGy, 1e-3) && near(towerWholeBox.max.y - towerGy, 20.2, 1e-3));
const railBox = worldBox(byName(root, 'wasserturm-p65-leiter-holm-1'));
check('Leiter: Holm 1 folgt dem Suedost-Bein bis ca. 13,40 und steht aussen (x/z > Turmmitte + 1,9)',
  railBox.max.y - towerGy >= 13.3 && railBox.max.y - towerGy < 13.55
  && railBox.min.x > L.tower.x + 1.9 && railBox.min.z > L.tower.z + 1.9);

/* ---------- Ventilhaus, Schildtafel und Hofleuchten ---------- */
const valveGy = groundHeightAt(L.valveHouse.x, L.valveHouse.z);
const valveGroup = byName(root, 'wasserturm-ventilhaus-p65');
check('Ventilhaus: Gruppe auf groundHeightAt bei (85, -39,5), Waende 2,80 / Dach 2,98 in userData',
  near(valveGroup.userData.groundY, valveGy)
  && near(valveGroup.userData.wallTopY, valveGy + 2.8)
  && near(valveGroup.userData.topY, valveGy + 2.98));
const valveWallBox = worldBox(byName(root, 'wasserturm-p65-ventilhaus-waende'));
check('Ventilhaus: Waende exakt 0..2,80 (3,0 x 2,0)',
  near(valveWallBox.min.y, valveGy, 1e-3) && near(valveWallBox.max.y - valveGy, 2.8, 1e-3)
  && near(valveWallBox.max.x - valveWallBox.min.x, 3.0, 1e-3)
  && near(valveWallBox.max.z - valveWallBox.min.z, 2.0, 1e-3));
const valveDoorBox = worldBox(byName(root, 'wasserturm-p65-ventilhaus-tuer'));
check('Ventilhaus: Tuer exakt 0..2,00 und 0,90 breit an der Suedseite',
  near(valveDoorBox.min.y, valveGy, 1e-3) && near(valveDoorBox.max.y - valveGy, 2.0, 1e-3)
  && near(valveDoorBox.max.x - valveDoorBox.min.x, 0.9, 1e-3)
  && valveDoorBox.max.z > L.valveHouse.z + 1.0);
const valveWholeBox = worldBox(valveGroup);
check('Ventilhaus: Gesamt-AABB exakt Boden..2,98 (Dachoberkante)',
  near(valveWholeBox.min.y, valveGy, 1e-3) && near(valveWholeBox.max.y - valveGy, 2.98, 1e-3));
const signGy = groundHeightAt(L.sign.x, L.sign.z);
const signGroup = byName(root, 'wasserturm-schild-p65');
const signPanelMesh = byName(root, 'wasserturm-p65-schild-tafel');
const signPanelBox = worldBox(signPanelMesh);
check('Schildtafel: Tafel exakt 1,8 x 1,0, Mitte 1,90, an der Suedseite der Gruppe, Gruppe auf groundHeightAt',
  near(signGroup.userData.groundY, signGy)
  && near(signPanelMesh.geometry.parameters.width, 1.8, 1e-6)
  && near(signPanelMesh.geometry.parameters.height, 1.0, 1e-6)
  && near(signPanelBox.max.y - signPanelBox.min.y, 1.0, 1e-3)
  && near((signPanelBox.min.y + signPanelBox.max.y) / 2 - signGy, 1.9, 1e-3)
  && signPanelBox.max.z > L.sign.z);
for (const def of L.lamps) {
  const gy = groundHeightAt(def.x, def.z);
  const grp = byName(root, `wasserturm-${def.id}-p65`);
  check(`Leuchte ${def.id}: Gruppe auf (${def.x}, ${def.z}) groundHeightAt, Spitze 3,00 in userData`,
    grp && near(grp.userData.groundY, gy) && near(grp.position.x, def.x - L.yard.x)
    && near(grp.position.z, def.z - L.yard.z)
    && near(grp.userData.topY, gy + 3.0)
    && near(grp.userData.headBottomY, gy + 2.8) && near(grp.userData.headTopY, gy + 3.0));
  const mastBox = worldBox(byName(root, `wasserturm-p65-${def.id}-mast`));
  check(`Leuchte ${def.id}: Mast exakt 0..2,80 (Stahlgrau)`,
    near(mastBox.min.y, gy, 1e-3) && near(mastBox.max.y - gy, 2.8, 1e-3)
    && byName(root, `wasserturm-p65-${def.id}-mast`).material.color.getHex() === C.lamps.postColor);
  const headBox = worldBox(byName(root, `wasserturm-p65-${def.id}-armatur`));
  check(`Leuchte ${def.id}: Warme Armatur exakt 2,80..3,00 (Gesamtspitze 3,00)`,
    near(headBox.min.y - gy, 2.8, 1e-3) && near(headBox.max.y - gy, 3.0, 1e-3)
    && byName(root, `wasserturm-p65-${def.id}-armatur`).material.color.getHex() === C.lamps.headColor);
  const wholeBox = worldBox(grp);
  check(`Leuchte ${def.id}: Gesamt-AABB exakt Boden..3,00`,
    near(wholeBox.min.y, gy, 1e-3) && near(wholeBox.max.y - gy, 3.0, 1e-3));
}

/* ---------- Tag/Nacht-Glow mit feinem Puls ---------- */
check('Regel Glow: 12:00 Tag 0,35 / 22:00 Nacht 2,2',
  wasserturmP65GlowAt(12) === 0.35 && wasserturmP65GlowAt(22) === 2.2);
check('Regel Glow: 18:59 Tag / 19:00 Nacht / 00:00 Nacht / 06:00 Tag',
  wasserturmP65GlowAt(18.99) === 0.35 && wasserturmP65GlowAt(19) === 2.2
  && wasserturmP65GlowAt(0) === 2.2 && wasserturmP65GlowAt(6) === 0.35);
check('Regel Glow: NaN/undefined faellt auf Tag 0,35, 36:00 = 12:00 Tag, -1 = 23:00 Nacht',
  wasserturmP65GlowAt(NaN) === 0.35 && wasserturmP65GlowAt(undefined) === 0.35
  && wasserturmP65GlowAt(36) === 0.35 && wasserturmP65GlowAt(-1) === 2.2);
const root2 = createWasserturmP65();
const updDay = updateWasserturmP65(root2, 0.016, 12, 0);
check('Update Tag (elapsed 0): 2 Glow-Flaechen, Glow exakt 0,35, Puls 0',
  updDay.glowFaces === 2 && updDay.glowIntensity === 0.35
  && updDay.baseIntensity === 0.35 && updDay.pulse === 0);
check('Update Tag: Material-Liste exakt 0,35',
  root2.userData.lampMaterials.every((m) => m.emissiveIntensity === 0.35));
const updPulse = updateWasserturmP65(root2, 0.016, 12, 0.5);
check('Puls: elapsed 0,5 s aendert den Pegel im Tagband 0,20..0,50 (Basis 0,35 +- 0,15)',
  updPulse.glowIntensity !== updDay.glowIntensity
  && updPulse.glowIntensity >= 0.2 && updPulse.glowIntensity <= 0.5
  && Math.abs(updPulse.pulse) <= 0.15 && Number.isFinite(updPulse.glowIntensity));
const updNight = updateWasserturmP65(root2, 0.016, 22, 0);
check('Update Nacht (elapsed 0): Glow exakt 2,2 auf der Liste',
  updNight.glowIntensity === 2.2 && updNight.glowFaces === 2
  && root2.userData.lampMaterials.every((m) => m.emissiveIntensity === 2.2));
const updNightPulse = updateWasserturmP65(root2, 0.016, 22, 1.25);
check('Puls Nacht: Pegel bleibt im Band 2,05..2,35 und endlich',
  updNightPulse.glowIntensity >= 2.05 && updNightPulse.glowIntensity <= 2.35
  && Number.isFinite(updNightPulse.glowIntensity));
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateWasserturmP65(root2, NaN, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, Puls 0 und endlich',
  !updNaNThrew && updNaN.glowIntensity === 0.35 && updNaN.pulse === 0
  && [updNaN.glowIntensity, updNaN.baseIntensity, updNaN.pulse].every(Number.isFinite));
const updNeg = updateWasserturmP65(root2, 0.016, 12, -3);
check('Update negativ elapsed: endlich, Tagband 0,20..0,50 (kein Wurf, kein NaN)',
  Number.isFinite(updNeg.glowIntensity) && updNeg.glowIntensity >= 0.2 && updNeg.glowIntensity <= 0.5);
const updNull = updateWasserturmP65(null, 0.016, 22, 0);
check('Update ohne Baum: Zaehler 0, Nacht-Regel 2,2 trotzdem zurueckgegeben',
  updNull.glowFaces === 0 && updNull.glowIntensity === 2.2);
const updUndef = updateWasserturmP65(undefined, undefined, undefined, undefined);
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
  ['Turm', L.tower], ['Ventilhaus', L.valveHouse], ['Schildtafel', L.sign],
  ...L.lamps.map((d) => [`Leuchte ${d.id}`, d])
];
const rectItems = [
  ['Hofgelaende', rectOf(L.yard.x, L.yard.z, L.yard.footprint.hw, L.yard.footprint.hd)],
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
check('Baeume frei: kein Stamm im Umkreis der P65-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P65-Fussabdruck auf einem Acker',
  rectItems.every(([, r]) => fields.every((f) => rectsDisjoint(r, rectOf(f.x, f.z, f.w / 2, f.d / 2)))));
const lanternPts = lanternPoints();
check('Bestands-Laternen frei: jedes P65-Rechteck >= 1,0 m ab jedem Strassenlaternen-Punkt',
  rectItems.every(([, r]) => lanternPts.every((p) => rectPointDist(r, p.x, p.z) >= 1.0)));
check('Kirche/Schule frei: jedes P65-Rechteck mit Abstand zur Ortskirche und Grundschule',
  rectItems.every(([, r]) => rectPointDist(r, HESEPE_WORLD.churchX, HESEPE_WORLD.churchZ) >= 24
    && rectPointDist(r, HESEPE_WORLD.schoolX, HESEPE_WORLD.schoolZ) >= 25));
check('Kernrechtecke frei: kein P65-Teil in Kern, Campus oder Gewerbe',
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
  VILLAGE_CHARM_LAYOUT, BUS_SHELTER_LAYOUT, COURTYARD_PROP_LAYOUT,
  CAMPUS_HERO_POLISH_LAYOUT, HESEPE_BUS_STOPS, HESEPE_FASTTRAVEL_STOPS
]) collectPointsR(layout, pillarPoints);
check('Pfeiler-Punktinventar P19-P66 gesammelt (> 500 Punkte)', pillarPoints.length > 500);
for (const [label, r] of rectItems) {
  check(`P19-P66 frei: ${label} ausserhalb aller Alt-Pfeiler-Fussradien`,
    pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r));
}
let minPillarCentre = Infinity;
for (const p of pillarPoints) {
  minPillarCentre = Math.min(minPillarCentre, dist(L.tower.x, L.tower.z, p.x, p.z));
}
check(`P19-P66 Mitte frei: Turmmitte ${minPillarCentre.toFixed(1)} m ab naechstem Alt-Pfeiler-Punkt (>= 25 m)`,
  minPillarCentre >= C.clearance.minPillarCenterM);
check('P66-Bauhof gesondert frei: Bauhofmitte (120, -10) ist 50,0 m von der Turmmitte, kein P65-Rechteck im Bauhof',
  near(dist(L.tower.x, L.tower.z, BAUHOF_P66_LAYOUT.depot.x, BAUHOF_P66_LAYOUT.depot.z), 50, 1e-9)
  && rectItems.every(([, r]) => rectPointDist(r, BAUHOF_P66_LAYOUT.depot.x, BAUHOF_P66_LAYOUT.depot.z) > BAUHOF_P66_LAYOUT.depot.footprintR));
const subRects = rectItems.slice(1);
check('P65 intern: alle 5 Teil-Fussabdruecke paarweise disjunkt',
  subRects.every(([, a], i, arr) => arr.every(([, b], j) => i >= j || rectsDisjoint(a, b))));

/* ---------- Benutzerdefinierte Hoehenfunktion ---------- */
const flat = createWasserturmP65(() => 2.5);
flat.updateMatrixWorld(true);
const flatConeBox = worldBox(byName(flat, 'wasserturm-p65-kegeldach'));
check('heightAt benutzerdefiniert: Kegeldachspitze folgt (Oberkante 22,70)',
  near(flatConeBox.max.y, 22.7, 1e-3));
const flatTankBox = worldBox(byName(flat, 'wasserturm-p65-tank'));
check('heightAt benutzerdefiniert: Tank folgt (17,00..21,10)',
  near(flatTankBox.min.y, 17.0, 1e-3) && near(flatTankBox.max.y, 21.1, 1e-3));
const flatLampBox = worldBox(byName(flat, 'wasserturm-p65-hofleuchte-1-armatur'));
check('heightAt benutzerdefiniert: Leuchtenarmatur folgt (Oberkante 5,50)',
  near(flatLampBox.max.y, 5.5, 1e-3));
const flatValveBox = worldBox(byName(flat, 'wasserturm-p65-ventilhaus-waende'));
check('heightAt benutzerdefiniert: Ventilhauswaende folgen (Oberkante 5,30)',
  near(flatValveBox.max.y, 5.3, 1e-3));
const fallback = createWasserturmP65(null);
fallback.updateMatrixWorld(true);
const fallbackConeBox = worldBox(byName(fallback, 'wasserturm-p65-kegeldach'));
check('heightAt null faellt auf groundHeightAt zurueck',
  near(fallbackConeBox.max.y, groundHeightAt(L.tower.x, L.tower.z) + 20.2, 1e-3));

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
check('counts.wasserturmP65 === 1 / waterTowersP65 === 1 / towerLegsP65 === 4 / crossBracesP65 === 16',
  world.counts.wasserturmP65 === 1 && world.counts.waterTowersP65 === 1
  && world.counts.towerLegsP65 === 4 && world.counts.crossBracesP65 === 16);
check('counts.valveHousesP65 === 1 / signBoardsP65 === 1 / yardLampsP65 === 2',
  world.counts.valveHousesP65 === 1 && world.counts.signBoardsP65 === 1
  && world.counts.yardLampsP65 === 2);
check('Return-Objekt: wasserturmP65 ist die gebaute Gruppe',
  !!world.wasserturmP65 && world.wasserturmP65.name === 'hesepe-wasserturm-p65');
check('Weltgruppe enthaelt die P65-Gruppe als Kind',
  world.group.children.includes(world.wasserturmP65));
check('Weltgruppe: P65 ohne PointLights',
  findAll(world.wasserturmP65, (o) => o.isPointLight === true).length === 0);
check('Hindernis-Kreise: Turm, Ventilhaus, Schild und Leuchten registriert',
  obstacles.some((o) => dist(o.x, o.z, 80, -40) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 85, -39.5) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 75.4, -36.2) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 74.5, -45) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 86.8, -44.5) < 0.01));
check('Bulli-Blocker: Turm, Ventilhaus, Schild und Leuchten registriert',
  blockers.some((o) => dist(o.x, o.z, 80, -40) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 85, -39.5) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 75.4, -36.2) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 86.8, -44.5) < 0.01));
world.tick(0.016, { hour: 12, elapsed: 0 });
check('Tick Tag: Hofleuchten exakt 0,35 (elapsed 0)',
  world.wasserturmP65.userData.lampMaterials
    .every((m) => near(m.emissiveIntensity, 0.35)));
world.tick(0, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: Glow-Liste im Nachtband 2,05..2,35',
  world.wasserturmP65.userData.lampMaterials
    .every((m) => m.emissiveIntensity >= 2.05 && m.emissiveIntensity <= 2.35));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf, Materialien bleiben endlich',
  tickNaNOk
  && world.wasserturmP65.userData.lampMaterials
    .every((m) => Number.isFinite(m.emissiveIntensity)));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p65Start = src.indexOf('Grafik-Detail Pfeiler 65');
const p65Next = src.indexOf('Grafik-Detail Pfeiler', p65Start + 1);
const p65Build = src.indexOf('export function buildHesepeWorld');
const p65EndCandidates = [p65Next, p65Build].filter((idx) => idx > p65Start);
const p65End = p65EndCandidates.length > 0 ? Math.min(...p65EndCandidates) : -1;
const p65Section = p65Start >= 0 && p65End > p65Start ? src.slice(p65Start, p65End) : '';
check('Quelle: P65-Abschnitt gefunden', p65Section.length > 8000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P65-Abschnitt',
  !sectionHasBadMark(p65Section, badMark1, badMark2));
function sectionHasBadMark(section, m1, m2) { return section.includes(m1) || section.includes(m2); }
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P65-Exporte im Quelltext vorhanden',
  /export const WASSERTURM_P65_CFG/.test(src)
  && /export const WASSERTURM_P65_LAYOUT/.test(src)
  && /export function createWasserturmP65\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateWasserturmP65\(p65, step, hour, elapsed\)/.test(src)
  && /export function wasserturmP65GlowAt\(hour\)/.test(src));
const p65ReturnLines = src.split('\n').map((line) => line.trim());
const p65PredIdx = p65ReturnLines.indexOf('bauhofP66,');
const p65OwnIdx = p65ReturnLines.indexOf('wasserturmP65,');
check('Quelle: Tick-Einbindung und gestapelte Return-Einbindung vorhanden',
  src.includes('updateWasserturmP65(wasserturmP65, step, ctx.hour, elapsed)')
  && p65PredIdx >= 0 && p65OwnIdx > p65PredIdx
  && p65ReturnLines.filter((line) => line === 'wasserturmP65,').length === 1);
check('Quelle: Bau-Einbindung und counts-Einbindung vorhanden',
  src.includes('createWasserturmP65(groundHeightAt)')
  && src.includes('wasserturmP65: 1,')
  && src.includes('yardLampsP65: WASSERTURM_P65_LAYOUT.lamps.length'));
check('Quelle: gestapelte Reihenfolge bauhofP66 vor wasserturmP65 (Bau, Tick, Return)',
  src.indexOf('createBauhofP66(groundHeightAt)') >= 0
  && src.indexOf('createBauhofP66(groundHeightAt)') < src.indexOf('createWasserturmP65(groundHeightAt)')
  && src.indexOf('updateBauhofP66(bauhofP66, step, ctx.hour, elapsed)') >= 0
  && src.indexOf('updateBauhofP66(bauhofP66, step, ctx.hour, elapsed)')
    < src.indexOf('updateWasserturmP65(wasserturmP65, step, ctx.hour, elapsed)')
  && p65PredIdx >= 0 && p65OwnIdx > p65PredIdx);

console.log(`\nErgebnis P65: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;

/* Web-Grafik-Pfeiler 64 (1:1-Massstab, Spieler 1,75 m):
   Spiegel des PS2-Pfeilers 64 (46 Boxen): Klinker-Stellwerk HF
   (Unterbau bis 3,00 m, Fensterband 3,55..4,65 m, Walmdach bis
   6,20 m, HF-Schild 2,27..2,83 m), Eisenbahn-Wasserkran
   (Standrohr bis 3,60 m, Warnlaterne 4,15..4,45 m), Prellbock
   mit rot-weiss-roter Pufferbohle (0,95..1,35 m) und Sh0-Kopf
   (1,45..1,85 m) sowie 4 Bahngelande-Leuchten (4,60 m) als
   EINE Gruppe `hesepe-stellwerk-p64` (src/hesepe_world.js).
   Web-Lage westlich der Gleisachse x = 360 am suedlichen
   Bahndamm mit den PS2-Relativabstaenden zur Gleisachse.
   Geprueft werden: Mengen (46 Boxen), exakte 1:1-Hoehen per
   Welt-AABB, heightAt-Platzierung, Gleis-/Strassenabstaende
   >= 4,5 m, Tag/Nacht-Glow (0,35/2,2) mit Puls, NaN-Schutz,
   0 PointLights, unveraendertes statisches Budget
   (353/27/3985) und Disjunktheit zu Haeusern, Baeumen, Feldern,
   Laternenpunkten, Kirche, Schule und allen Pfeilern P19 bis
   P63, Quellen-Einbindung inkl. gestapelter Reihenfolge
   blacksmithP63 -> stellwerkP64. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  BAHNHOF_P34_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, BLACKSMITH_P63_LAYOUT,
  BUECHERZELLE_P46_LAYOUT, BUS_SHELTER_LAYOUT, CAMPUS_GATE_P29_LAYOUT,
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
  WOCHENMARKT_P53_LAYOUT, STELLWERK_P64_CFG, STELLWERK_P64_LAYOUT,
  buildHesepeWorld, createStellwerkP64, generateFields, generateHouses,
  generateTrees, groundHeightAt, lanternPoints, stellwerkP64GlowAt,
  updateStellwerkP64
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
const C = STELLWERK_P64_CFG;
const L = STELLWERK_P64_LAYOUT;
check('Exporte: createStellwerkP64 ist Funktion', typeof createStellwerkP64 === 'function');
check('Exporte: updateStellwerkP64 ist Funktion', typeof updateStellwerkP64 === 'function');
check('Exporte: stellwerkP64GlowAt ist Funktion', typeof stellwerkP64GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m', C.reference.playerH === 1.75);
check('CFG Abstand: Strasse und Gleis je >= 4,5 m',
  C.clearance.minRoadClearM === 4.5 && C.clearance.minTrackClearM === 4.5);
check('CFG Stellwerk: Gesamt exakt 6,20, Unterbau bis 3,00, Band exakt 3,55..4,65',
  C.stellwerk.totalH === 6.2 && C.stellwerk.roofTopY === 6.2
  && C.stellwerk.baseTopY === 3.0 && C.stellwerk.bandY0 === 3.55
  && C.stellwerk.bandY1 === 4.65 && near(C.stellwerk.bandY1 - C.stellwerk.bandY0, C.stellwerk.bandH));
check('CFG Stellwerk: Gesims 5,05..5,20, HF-Schild exakt 2,27..2,83, Tag 0,35 / Nacht 2,2, Puls 0,15',
  C.stellwerk.corniceY0 === 5.05 && C.stellwerk.corniceY1 === 5.2
  && C.stellwerk.signY0 === 2.27 && C.stellwerk.signY1 === 2.83
  && C.stellwerk.dayIntensity === 0.35 && C.stellwerk.nightIntensity === 2.2
  && C.stellwerk.pulseAmp === 0.15);
check('CFG Wasserkran: Gesamt exakt 4,45, Standrohr bis 3,60, Laterne exakt 4,15..4,45',
  C.watercrane.totalH === 4.45 && C.watercrane.riserTopY === 3.6
  && C.watercrane.lanternY0 === 4.15 && C.watercrane.lanternY1 === 4.45);
check('CFG Prellbock: Gesamt exakt 1,85, Bohle exakt 0,95..1,35, Sh0-Kopf exakt 1,45..1,85',
  C.buffer.totalH === 1.85 && C.buffer.beamY0 === 0.95 && C.buffer.beamY1 === 1.35
  && C.buffer.signalY0 === 1.45 && C.buffer.signalY1 === 1.85
  && C.buffer.bedTopY === 0.25);
check('CFG Leuchten: 4 Stueck exakt 4,60, Armatur exakt 4,40..4,60, Tag 0,35 / Nacht 2,2',
  C.lamps.count === 4 && C.lamps.totalH === 4.6
  && C.lamps.headY0 === 4.4 && C.lamps.headY1 === 4.6 && C.lamps.shaftTopY === 4.4
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Stellwerk bei (344,7; 165), Gleis 15,3 m, Strasse 25,0 m',
  L.stellwerk.x === 344.7 && L.stellwerk.z === 165 && L.stellwerk.roadDistM === 25
  && L.stellwerk.trackDistM === 15.3 && near(L.stellwerk.trackDistM, Math.abs(HESEPE_WORLD.railX - L.stellwerk.x)));
check('Layout: Wasserkran bei (351,7; 190), Gleis 8,3 m, Strasse 50,0 m',
  L.watercrane.x === 351.7 && L.watercrane.z === 190 && L.watercrane.roadDistM === 50
  && L.watercrane.trackDistM === 8.3 && near(L.watercrane.trackDistM, Math.abs(HESEPE_WORLD.railX - L.watercrane.x)));
check('Layout: Prellbock bei (351,7; 217), Gleis 8,3 m, Strasse 77,0 m',
  L.buffer.x === 351.7 && L.buffer.z === 217 && L.buffer.roadDistM === 77
  && L.buffer.trackDistM === 8.3 && near(L.buffer.trackDistM, Math.abs(HESEPE_WORLD.railX - L.buffer.x)));
check('Layout: 4 Leuchten bei x = 339,7 (149/180/211/242), Gleis je 20,3 m',
  L.lamps.length === 4
  && L.lamps.map((k) => `${k.x},${k.z},${k.roadDistM}`).join(';')
  === '339.7,149,9;339.7,180,40;339.7,211,71;339.7,242,102'
  && L.lamps.every((k) => k.trackDistM === 20.3
    && near(k.trackDistM, Math.abs(HESEPE_WORLD.railX - k.x))));
check('Layout: Relativabstaende wie PS2 (Kran 25 m suedlich Stellwerk, Prellbock 27 m suedlich Kran, Leuchten-Raster 31 m)',
  L.watercrane.z - L.stellwerk.z === 25 && L.buffer.z - L.watercrane.z === 27
  && L.lamps[1].z - L.lamps[0].z === 31 && L.lamps[2].z - L.lamps[1].z === 31
  && L.lamps[3].z - L.lamps[2].z === 31
  && near(L.stellwerk.x - L.lamps[0].x, 5) && near(L.watercrane.x - L.stellwerk.x, 7));
check('Layout: Strassen- und Gleisabstaende alle >= 4,5 (CFG-Mindestabstand)',
  [L.stellwerk, L.watercrane, L.buffer, ...L.lamps].every((d) => d.roadDistM >= C.clearance.minRoadClearM
    && d.trackDistM >= C.clearance.minTrackClearM));

/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createStellwerkP64();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-stellwerk-p64', root.name === 'hesepe-stellwerk-p64');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 7 Kinder (Stellwerk, Wasserkran, Prellbock, 4 Leuchten)', root.children.length === 7);
check('Kinder-Reihenfolge: Stellwerk, Wasserkran, Prellbock, Leuchten 1-4',
  root.children.map((c) => c.name).join(',')
  === 'stellwerk-hf-p64,wasserkran-p64,prellbock-p64,'
  + 'bahnleuchte-bahnleuchte-1,bahnleuchte-bahnleuchte-2,'
  + 'bahnleuchte-bahnleuchte-3,bahnleuchte-bahnleuchte-4');
check('genau 46 Meshes wie die PS2-Tabelle (20 + 10 + 8 + 8)',
  findAll(root, (o) => o.isMesh === true).length === 46);
check('userData: stellwerkCount 1 / windowBandCount 4 / signCount 1 / watercraneCount 1',
  root.userData.stellwerkCount === 1 && root.userData.windowBandCount === 4
  && root.userData.signCount === 1 && root.userData.watercraneCount === 1);
check('userData: craneLanternCount 1 / bufferStopCount 1 / signalHeadCount 1 / lampCount 4 / groupCount 7',
  root.userData.craneLanternCount === 1 && root.userData.bufferStopCount === 1
  && root.userData.signalHeadCount === 1 && root.userData.lampCount === 4
  && root.userData.groupCount === 7);
check('userData: Material-Listen je 1 geteilte Emissive-Flaeche (Band/Schild/Leuchte/Laterne/Signal)',
  root.userData.windowMaterials.length === 1 && root.userData.signMaterials.length === 1
  && root.userData.lampMaterials.length === 1 && root.userData.lanternMaterials.length === 1
  && root.userData.signalMaterials.length === 1);
check('0 PointLights in der P64-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
const neededNames = [
  'stellwerk-p64-plinthe', 'stellwerk-p64-unterbau', 'stellwerk-p64-tuer-erdgeschoss',
  'stellwerk-p64-oberkern', 'stellwerk-p64-fensterband-ost', 'stellwerk-p64-fensterband-west',
  'stellwerk-p64-fensterband-nord', 'stellwerk-p64-fensterband-sued', 'stellwerk-p64-gesims',
  'stellwerk-p64-dachtraufe', 'stellwerk-p64-dachfirst', 'stellwerk-p64-treppe-a',
  'stellwerk-p64-treppe-b', 'stellwerk-p64-treppe-c', 'stellwerk-p64-podest',
  'stellwerk-p64-gelaenderplatte', 'stellwerk-p64-handlauf', 'stellwerk-p64-tuer-obergeschoss',
  'stellwerk-p64-schild-panel', 'stellwerk-p64-schild-leuchtband',
  'wasserkran-p64-sockel', 'wasserkran-p64-flansch', 'wasserkran-p64-standrohr',
  'wasserkran-p64-drehkranz', 'wasserkran-p64-kopfstueck', 'wasserkran-p64-auslegerarm',
  'wasserkran-p64-gegenarm', 'wasserkran-p64-fuellschlauch', 'wasserkran-p64-warnlaterne',
  'wasserkran-p64-ventilhandrad',
  'prellbock-p64-schwellenbett', 'prellbock-p64-bockstuetze-west', 'prellbock-p64-bockstuetze-ost',
  'prellbock-p64-pufferbohle-west', 'prellbock-p64-pufferbohle-mitte', 'prellbock-p64-pufferbohle-ost',
  'prellbock-p64-sh0-mast', 'prellbock-p64-sh0-kopf'
];
for (const n of neededNames) check(`Mesh vorhanden: ${n}`, !!byName(root, n));
for (const def of L.lamps) {
  check(`Mesh vorhanden: leuchte-${def.id}-mast`, !!byName(root, `stellwerk-p64-leuchte-${def.id}-mast`));
  check(`Mesh vorhanden: leuchte-${def.id}-armatur`, !!byName(root, `stellwerk-p64-leuchte-${def.id}-armatur`));
}
check('genau 9 warme Glow-Flaechen (4 Fensterbaender, HF-Band, 4 Leuchtenarmaturen)',
  findAll(root, (o) => o.userData && o.userData.isStellwerkP64Glow === true).length === 9);
check('genau 2 rote Glow-Flaechen (Warnlaterne, Sh0-Kopf)',
  findAll(root, (o) => o.userData && o.userData.isStellwerkP64RedGlow === true).length === 2);

/* ---------- Exakte 1:1-Hoehen: Stellwerk ---------- */
const swGy = groundHeightAt(L.stellwerk.x, L.stellwerk.z);
const swGroup = byName(root, 'stellwerk-hf-p64');
check('Stellwerk: Gruppe auf groundHeightAt, Dach 6,20 / Unterbau 3,00 / Band 3,55..4,65 in userData',
  near(swGroup.position.y, swGy) && near(swGroup.userData.groundY, swGy)
  && near(swGroup.userData.topY, swGy + 6.2) && near(swGroup.userData.roofTopY, swGy + 6.2)
  && near(swGroup.userData.baseTopY, swGy + 3.0)
  && near(swGroup.userData.bandBottomY, swGy + 3.55) && near(swGroup.userData.bandTopY, swGy + 4.65)
  && near(swGroup.position.x, L.stellwerk.x) && near(swGroup.position.z, L.stellwerk.z));
const plinthBox = worldBox(byName(root, 'stellwerk-p64-plinthe'));
check('Stellwerk: Plinthe exakt 0..0,30 (7,20 x 5,20, Steinfarbe)',
  near(plinthBox.min.y, swGy, 1e-3) && near(plinthBox.max.y - swGy, 0.3, 1e-3)
  && near(plinthBox.max.x - plinthBox.min.x, 7.2, 1e-3)
  && byName(root, 'stellwerk-p64-plinthe').material.color.getHex() === C.stellwerk.plinthColor);
const baseBox = worldBox(byName(root, 'stellwerk-p64-unterbau'));
check('Stellwerk: Klinker-Unterbau exakt 0,30..3,00 (7,00 x 5,00, Klinkerfarbe)',
  near(baseBox.min.y - swGy, 0.3, 1e-3) && near(baseBox.max.y - swGy, 3.0, 1e-3)
  && near(baseBox.max.x - baseBox.min.x, 7.0, 1e-3)
  && byName(root, 'stellwerk-p64-unterbau').material.color.getHex() === C.stellwerk.clinkerColor);
const bandOstBox = worldBox(byName(root, 'stellwerk-p64-fensterband-ost'));
check('Stellwerk: Fensterband Ost exakt 3,55..4,65 an der Ostkante, warmes Glow',
  near(bandOstBox.min.y - swGy, 3.55, 1e-3) && near(bandOstBox.max.y - swGy, 4.65, 1e-3)
  && bandOstBox.max.x > L.stellwerk.x + 3.0
  && byName(root, 'stellwerk-p64-fensterband-ost').material.color.getHex() === C.stellwerk.bandColor);
for (const btag of ['west', 'nord', 'sued']) {
  const bb = worldBox(byName(root, `stellwerk-p64-fensterband-${btag}`));
  check(`Stellwerk: Fensterband ${btag} exakt 3,55..4,65`,
    near(bb.min.y - swGy, 3.55, 1e-3) && near(bb.max.y - swGy, 4.65, 1e-3));
}
const corniceBox = worldBox(byName(root, 'stellwerk-p64-gesims'));
check('Stellwerk: Gesims exakt 5,05..5,20 ueber dem Obergeschoss',
  near(corniceBox.min.y - swGy, 5.05, 1e-3) && near(corniceBox.max.y - swGy, 5.2, 1e-3));
const roofTopBox = worldBox(byName(root, 'stellwerk-p64-dachfirst'));
check('Stellwerk: Dachfirststufe exakt 5,70..6,20 (Gebaeudespitze 6,20)',
  near(roofTopBox.min.y - swGy, 5.7, 1e-3) && near(roofTopBox.max.y - swGy, 6.2, 1e-3));
const stairCBox = worldBox(byName(root, 'stellwerk-p64-treppe-c'));
check('Stellwerk: oberste Treppenstufe exakt 0..3,00 am West-Podest',
  near(stairCBox.min.y, swGy, 1e-3) && near(stairCBox.max.y - swGy, 3.0, 1e-3)
  && stairCBox.max.x < L.stellwerk.x - 3.0);
const handrailBox = worldBox(byName(root, 'stellwerk-p64-handlauf'));
check('Stellwerk: Handlauf exakt 3,95..4,03 ueber dem Podest (2,85..3,00)',
  near(handrailBox.min.y - swGy, 3.95, 1e-3) && near(handrailBox.max.y - swGy, 4.03, 1e-3));
const signPanelBox = worldBox(byName(root, 'stellwerk-p64-schild-panel'));
check('Stellwerk: HF-Schild-Panel exakt 2,27..2,83 an der Ostseite (blau)',
  near(signPanelBox.min.y - swGy, 2.27, 1e-3) && near(signPanelBox.max.y - swGy, 2.83, 1e-3)
  && byName(root, 'stellwerk-p64-schild-panel').material.color.getHex() === C.stellwerk.signPanelColor);
const signBandBox = worldBox(byName(root, 'stellwerk-p64-schild-leuchtband'));
check('Stellwerk: HF-Leuchtband exakt 2,39..2,71 im Schild-Panel, helles Glow',
  near(signBandBox.min.y - swGy, 2.39, 1e-3) && near(signBandBox.max.y - swGy, 2.71, 1e-3)
  && byName(root, 'stellwerk-p64-schild-leuchtband').material.color.getHex() === C.stellwerk.signBandColor);
const swWholeBox = worldBox(swGroup);
check('Stellwerk: Gesamt-AABB exakt Boden..6,20 (Plinthe bis Dachfirst)',
  near(swWholeBox.min.y, swGy, 1e-3) && near(swWholeBox.max.y - swGy, 6.2, 1e-3));

/* ---------- Exakte 1:1-Hoehen: Wasserkran ---------- */
const wcGy = groundHeightAt(L.watercrane.x, L.watercrane.z);
const wcGroup = byName(root, 'wasserkran-p64');
check('Kran: Gruppe auf groundHeightAt, Spitze 4,45 / Standrohr 3,60 / Laterne 4,15..4,45 in userData',
  near(wcGroup.position.y, wcGy) && near(wcGroup.userData.groundY, wcGy)
  && near(wcGroup.userData.topY, wcGy + 4.45) && near(wcGroup.userData.riserTopY, wcGy + 3.6)
  && near(wcGroup.userData.lanternBottomY, wcGy + 4.15) && near(wcGroup.userData.lanternTopY, wcGy + 4.45)
  && near(wcGroup.position.x, L.watercrane.x) && near(wcGroup.position.z, L.watercrane.z));
const pedestalBox = worldBox(byName(root, 'wasserkran-p64-sockel'));
check('Kran: Gusseisen-Sockel exakt 0..0,75 (1,10 stark)',
  near(pedestalBox.min.y, wcGy, 1e-3) && near(pedestalBox.max.y - wcGy, 0.75, 1e-3)
  && near(pedestalBox.max.x - pedestalBox.min.x, 1.1, 1e-3));
const riserBox = worldBox(byName(root, 'wasserkran-p64-standrohr'));
check('Kran: Standrohr exakt 0,85..3,60 (Flansch darunter 0,75..0,85)',
  near(riserBox.min.y - wcGy, 0.85, 1e-3) && near(riserBox.max.y - wcGy, 3.6, 1e-3)
  && byName(root, 'wasserkran-p64-standrohr').material.color.getHex() === C.watercrane.riserColor);
const armBox = worldBox(byName(root, 'wasserkran-p64-auslegerarm'));
check('Kran: Auslegerarm exakt 3,75..4,05 nach Osten, Spitze 5,49 m ab Gleisachse >= 4,5',
  near(armBox.min.y - wcGy, 3.75, 1e-3) && near(armBox.max.y - wcGy, 4.05, 1e-3)
  && near(HESEPE_WORLD.railX - armBox.max.x, 5.49, 1e-3)
  && HESEPE_WORLD.railX - armBox.max.x >= C.clearance.minTrackClearM
  && near(wcGroup.userData.armTipTrackDistM, HESEPE_WORLD.railX - armBox.max.x, 1e-3));
const hoseBox = worldBox(byName(root, 'wasserkran-p64-fuellschlauch'));
check('Kran: Fuellschlauch exakt 2,45..3,75 am Armende',
  near(hoseBox.min.y - wcGy, 2.45, 1e-3) && near(hoseBox.max.y - wcGy, 3.75, 1e-3)
  && near(hoseBox.max.x, armBox.max.x - 0.17, 1e-3));
const lanternCraneBox = worldBox(byName(root, 'wasserkran-p64-warnlaterne'));
check('Kran: Rote Warnlaterne exakt 4,15..4,45 auf dem Kopf (Gesamtspitze)',
  near(lanternCraneBox.min.y - wcGy, 4.15, 1e-3) && near(lanternCraneBox.max.y - wcGy, 4.45, 1e-3)
  && byName(root, 'wasserkran-p64-warnlaterne').material.color.getHex() === C.watercrane.lanternColor);
const wcWholeBox = worldBox(wcGroup);
check('Kran: Gesamt-AABB exakt Boden..4,45 (Sockel bis Warnlaterne)',
  near(wcWholeBox.min.y, wcGy, 1e-3) && near(wcWholeBox.max.y - wcGy, 4.45, 1e-3));

/* ---------- Exakte 1:1-Hoehen: Prellbock und Leuchten ---------- */
const bfGy = groundHeightAt(L.buffer.x, L.buffer.z);
const bfGroup = byName(root, 'prellbock-p64');
check('Prellbock: Gruppe auf groundHeightAt, Spitze 1,85 / Bohle 0,95..1,35 / Sh0 1,45..1,85 in userData',
  near(bfGroup.position.y, bfGy) && near(bfGroup.userData.groundY, bfGy)
  && near(bfGroup.userData.topY, bfGy + 1.85)
  && near(bfGroup.userData.beamBottomY, bfGy + 0.95) && near(bfGroup.userData.beamTopY, bfGy + 1.35)
  && near(bfGroup.userData.signalBottomY, bfGy + 1.45) && near(bfGroup.userData.signalTopY, bfGy + 1.85)
  && near(bfGroup.position.x, L.buffer.x) && near(bfGroup.position.z, L.buffer.z));
const bedBox = worldBox(byName(root, 'prellbock-p64-schwellenbett'));
check('Prellbock: Schwellenbett exakt 0..0,25 (2,80 x 5,20)',
  near(bedBox.min.y, bfGy, 1e-3) && near(bedBox.max.y - bfGy, 0.25, 1e-3)
  && near(bedBox.max.z - bedBox.min.z, 5.2, 1e-3));
const beamWestBox = worldBox(byName(root, 'prellbock-p64-pufferbohle-west'));
check('Prellbock: Pufferbohle West (rot) exakt 0,95..1,35',
  near(beamWestBox.min.y - bfGy, 0.95, 1e-3) && near(beamWestBox.max.y - bfGy, 1.35, 1e-3)
  && byName(root, 'prellbock-p64-pufferbohle-west').material.color.getHex() === C.buffer.beamRedColor);
const beamMidBox = worldBox(byName(root, 'prellbock-p64-pufferbohle-mitte'));
check('Prellbock: Pufferbohle Mitte (weiss) exakt 0,95..1,35, rot-weiss-rot in Reihe',
  near(beamMidBox.min.y - bfGy, 0.95, 1e-3) && near(beamMidBox.max.y - bfGy, 1.35, 1e-3)
  && byName(root, 'prellbock-p64-pufferbohle-mitte').material.color.getHex() === C.buffer.beamWhiteColor
  && beamWestBox.max.x <= beamMidBox.min.x + 1e-3
  && worldBox(byName(root, 'prellbock-p64-pufferbohle-ost')).min.x >= beamMidBox.max.x - 1e-3);
const signalPostBox = worldBox(byName(root, 'prellbock-p64-sh0-mast'));
check('Prellbock: Sh0-Mast exakt 0..1,45 oestlich der Bohle',
  near(signalPostBox.min.y, bfGy, 1e-3) && near(signalPostBox.max.y - bfGy, 1.45, 1e-3)
  && signalPostBox.min.x > beamMidBox.max.x);
const signalHeadBox = worldBox(byName(root, 'prellbock-p64-sh0-kopf'));
check('Prellbock: Sh0-Kopf exakt 1,45..1,85, leuchtendes Rot (Gesamtspitze)',
  near(signalHeadBox.min.y - bfGy, 1.45, 1e-3) && near(signalHeadBox.max.y - bfGy, 1.85, 1e-3)
  && byName(root, 'prellbock-p64-sh0-kopf').material.color.getHex() === C.buffer.signalColor);
const bfWholeBox = worldBox(bfGroup);
check('Prellbock: Gesamt-AABB exakt Boden..1,85 (Bett bis Signalkopf)',
  near(bfWholeBox.min.y, bfGy, 1e-3) && near(bfWholeBox.max.y - bfGy, 1.85, 1e-3));
for (const def of L.lamps) {
  const gy = groundHeightAt(def.x, def.z);
  const grp = byName(root, `bahnleuchte-${def.id}`);
  check(`Leuchte ${def.id}: Gruppe auf (${def.x}, ${def.z}) groundHeightAt, Spitze 4,60 in userData`,
    grp && near(grp.position.x, def.x) && near(grp.position.z, def.z)
    && near(grp.position.y, gy) && near(grp.userData.groundY, gy)
    && near(grp.userData.topY, gy + 4.6)
    && near(grp.userData.headBottomY, gy + 4.4) && near(grp.userData.headTopY, gy + 4.6));
  const mastBox = worldBox(byName(root, `stellwerk-p64-leuchte-${def.id}-mast`));
  check(`Leuchte ${def.id}: Mast exakt 0..4,40 (0,18 stark, Stahlgrau)`,
    near(mastBox.min.y, gy, 1e-3) && near(mastBox.max.y - gy, 4.4, 1e-3)
    && byName(root, `stellwerk-p64-leuchte-${def.id}-mast`).material.color.getHex() === C.lamps.postColor);
  const headBox = worldBox(byName(root, `stellwerk-p64-leuchte-${def.id}-armatur`));
  check(`Leuchte ${def.id}: Warme Armatur exakt 4,40..4,60 (Gesamtspitze 4,60)`,
    near(headBox.min.y - gy, 4.4, 1e-3) && near(headBox.max.y - gy, 4.6, 1e-3)
    && byName(root, `stellwerk-p64-leuchte-${def.id}-armatur`).material.color.getHex() === C.lamps.headColor);
  const wholeBox = worldBox(grp);
  check(`Leuchte ${def.id}: Gesamt-AABB exakt Boden..4,60`,
    near(wholeBox.min.y, gy, 1e-3) && near(wholeBox.max.y - gy, 4.6, 1e-3));
}

/* ---------- Tag/Nacht-Glow mit feinem Puls ---------- */
check('Regel Glow: 12:00 Tag 0,35 / 22:00 Nacht 2,2',
  stellwerkP64GlowAt(12) === 0.35 && stellwerkP64GlowAt(22) === 2.2);
check('Regel Glow: 18:59 Tag / 19:00 Nacht / 00:00 Nacht / 06:00 Tag',
  stellwerkP64GlowAt(18.99) === 0.35 && stellwerkP64GlowAt(19) === 2.2
  && stellwerkP64GlowAt(0) === 2.2 && stellwerkP64GlowAt(6) === 0.35);
check('Regel Glow: NaN/undefined faellt auf Tag 0,35, 36:00 = 12:00 Tag, -1 = 23:00 Nacht',
  stellwerkP64GlowAt(NaN) === 0.35 && stellwerkP64GlowAt(undefined) === 0.35
  && stellwerkP64GlowAt(36) === 0.35 && stellwerkP64GlowAt(-1) === 2.2);
check('CFG Glow einheitlich: alle 4 Gruppen Tag 0,35 / Nacht 2,2 / Puls 0,15',
  [C.stellwerk, C.watercrane, C.buffer, C.lamps].every((g) => g.dayIntensity === 0.35
    && g.nightIntensity === 2.2 && g.pulseAmp === 0.15));
const root2 = createStellwerkP64();
const updDay = updateStellwerkP64(root2, 0.016, 12, 0);
check('Update Tag (elapsed 0): 9 warme + 2 rote Flaechen, Glow exakt 0,35, Puls 0',
  updDay.glowFaces === 9 && updDay.redFaces === 2 && updDay.glowIntensity === 0.35
  && updDay.baseIntensity === 0.35 && updDay.pulse === 0);
check('Update Tag: alle Material-Listen exakt 0,35',
  [root2.userData.windowMaterials, root2.userData.signMaterials, root2.userData.lampMaterials,
    root2.userData.lanternMaterials, root2.userData.signalMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity === 0.35)));
const updPulse = updateStellwerkP64(root2, 0.016, 12, 0.5);
check('Puls: elapsed 0,5 s aendert den Pegel im Tagband 0,20..0,50 (Basis 0,35 +- 0,15)',
  updPulse.glowIntensity !== updDay.glowIntensity
  && updPulse.glowIntensity >= 0.2 && updPulse.glowIntensity <= 0.5
  && Math.abs(updPulse.pulse) <= 0.15 && Number.isFinite(updPulse.glowIntensity));
const updNight = updateStellwerkP64(root2, 0.016, 22, 0);
check('Update Nacht (elapsed 0): Glow exakt 2,2 auf allen Listen',
  updNight.glowIntensity === 2.2 && updNight.glowFaces === 9 && updNight.redFaces === 2
  && [root2.userData.windowMaterials, root2.userData.signMaterials, root2.userData.lampMaterials,
    root2.userData.lanternMaterials, root2.userData.signalMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity === 2.2)));
const updNightPulse = updateStellwerkP64(root2, 0.016, 22, 1.25);
check('Puls Nacht: Pegel bleibt im Band 2,05..2,35 und endlich',
  updNightPulse.glowIntensity >= 2.05 && updNightPulse.glowIntensity <= 2.35
  && Number.isFinite(updNightPulse.glowIntensity));
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateStellwerkP64(root2, NaN, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, Puls 0 und endlich',
  !updNaNThrew && updNaN.glowIntensity === 0.35 && updNaN.pulse === 0
  && [updNaN.glowIntensity, updNaN.baseIntensity, updNaN.pulse].every(Number.isFinite));
const updNeg = updateStellwerkP64(root2, 0.016, 12, -3);
check('Update negativ elapsed: endlich, Tagband 0,20..0,50 (kein Wurf, kein NaN)',
  Number.isFinite(updNeg.glowIntensity) && updNeg.glowIntensity >= 0.2 && updNeg.glowIntensity <= 0.5);
const updNull = updateStellwerkP64(null, 0.016, 22, 0);
check('Update ohne Baum: Zaehler 0, Nacht-Regel 2,2 trotzdem zurueckgegeben',
  updNull.glowFaces === 0 && updNull.redFaces === 0 && updNull.glowIntensity === 2.2);
const updUndef = updateStellwerkP64(undefined, undefined, undefined, undefined);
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
const rectItems = [
  ['Stellwerk', rectOf(L.stellwerk.x, L.stellwerk.z, L.stellwerk.footprint.hw, L.stellwerk.footprint.hd)],
  ['Wasserkran', rectOf(L.watercrane.x, L.watercrane.z, L.watercrane.footprint.hw, L.watercrane.footprint.hd)],
  ['Prellbock', rectOf(L.buffer.x, L.buffer.z, L.buffer.footprint.hw, L.buffer.footprint.hd)],
  ...L.lamps.map((k) => [`Leuchte ${k.id}`, rectOf(k.x, k.z, k.footprint.hw, k.footprint.hd)])
];
function minRoadEdge(r) {
  let m = Infinity;
  for (const rd of roads) m = Math.min(m, rectSegDist(r, rd) - rd.hw);
  return m;
}
for (const [label, r] of rectItems) {
  check(`Gleis frei: ${label} >= 4,5 m ab Gleisachse x = 360 (Fussabdruck-Kante)`,
    rectSegDist(r, trackSeg) >= C.clearance.minTrackClearM);
}
for (const [label, r] of rectItems) {
  check(`Fahrbahnen frei: ${label} >= 4,5 m ab jeder Fahrbahn-Mittellinie (Kante)`,
    rectItems.length > 0 && roads.every((rd) => rectSegDist(r, rd) >= C.clearance.minRoadClearM)
    && minRoadEdge(r) >= 0.2);
}
for (const [label, def] of [
  ['Stellwerk', L.stellwerk], ['Wasserkran', L.watercrane], ['Prellbock', L.buffer],
  ...L.lamps.map((k) => [`Leuchte ${k.id}`, k])
]) {
  let minCentre = Infinity;
  for (const rd of roads) minCentre = Math.min(minCentre, distToSegment(def.x, def.z, rd.x0, rd.z0, rd.x1, rd.z1));
  check(`${label}: Mitte ${minCentre.toFixed(2)} m = roadDistM im Layout, >= 4,5 m zu jeder Fahrbahnmitte`,
    near(minCentre, def.roadDistM, 0.05) && minCentre >= C.clearance.minRoadClearM
    && distToSegment(def.x, def.z, trackSeg.x0, trackSeg.z0, trackSeg.x1, trackSeg.z1) >= C.clearance.minTrackClearM);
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
check('Baeume frei: kein Stamm im Umkreis der P64-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P64-Fussabdruck auf einem Acker',
  rectItems.every(([, r]) => fields.every((f) => rectsDisjoint(r, rectOf(f.x, f.z, f.w / 2, f.d / 2)))));
const lanternPts = lanternPoints();
check('Bestands-Laternen frei: jedes P64-Rechteck >= 1,0 m ab jedem Strassenlaternen-Punkt',
  rectItems.every(([, r]) => lanternPts.every((p) => rectPointDist(r, p.x, p.z) >= 1.0)));
check('Kirche/Schule frei: jedes P64-Rechteck mit Abstand zur Ortskirche und Grundschule',
  rectItems.every(([, r]) => rectPointDist(r, HESEPE_WORLD.churchX, HESEPE_WORLD.churchZ) >= 24
    && rectPointDist(r, HESEPE_WORLD.schoolX, HESEPE_WORLD.schoolZ) >= 25));
check('Kernrechtecke frei: kein P64-Teil in Kern, Campus oder Gewerbe',
  rectItems.every(([, r]) => rectsDisjoint(r, HESEPE_WORLD.coreRect)
    && rectsDisjoint(r, HESEPE_WORLD.campusRect)
    && rectsDisjoint(r, HESEPE_WORLD.gewerbeRect)));

/* ---------- Disjunktheit: Bestands-Pfeiler P19 bis P63 ---------- */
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
  FARM_SHOP_P62_LAYOUT, BLACKSMITH_P63_LAYOUT, VILLAGE_CHARM_LAYOUT,
  BUS_SHELTER_LAYOUT, COURTYARD_PROP_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT,
  HESEPE_BUS_STOPS, HESEPE_FASTTRAVEL_STOPS
]) collectPointsR(layout, pillarPoints);
check('Pfeiler-Punktinventar P19-P63 gesammelt (> 500 Punkte)', pillarPoints.length > 500);
for (const [label, r] of rectItems) {
  check(`P19-P63 frei: ${label} ausserhalb aller Alt-Pfeiler-Fussradien`,
    pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r));
}
check('P63-Punkte gesondert frei: kein P64-Rechteck in den P63-Fussradien',
  pillarPoints.length > 0 && rectItems.every(([, r]) =>
    [BLACKSMITH_P63_LAYOUT.forge, BLACKSMITH_P63_LAYOUT.yard, BLACKSMITH_P63_LAYOUT.gate,
      BLACKSMITH_P63_LAYOUT.bunker, ...BLACKSMITH_P63_LAYOUT.lanterns]
      .every((d) => rectPointDist(r, d.x, d.z) > d.footprintR)));
check('P64 intern: alle 7 Haupt-Fussabdruecke paarweise disjunkt',
  rectItems.every(([, a], i, arr) => arr.every(([, b], j) => i >= j || rectsDisjoint(a, b))));

/* ---------- Benutzerdefinierte Hoehenfunktion ---------- */
const flat = createStellwerkP64(() => 2.5);
flat.updateMatrixWorld(true);
const flatRoofBox = worldBox(byName(flat, 'stellwerk-p64-dachfirst'));
check('heightAt benutzerdefiniert: Stellwerk-Dach folgt (Oberkante 8,70)',
  near(flatRoofBox.max.y, 8.7, 1e-3));
const flatBandBox = worldBox(byName(flat, 'stellwerk-p64-fensterband-ost'));
check('heightAt benutzerdefiniert: Fensterband folgt (6,05..7,15)',
  near(flatBandBox.min.y, 6.05, 1e-3) && near(flatBandBox.max.y, 7.15, 1e-3));
const flatLanternBox = worldBox(byName(flat, 'wasserkran-p64-warnlaterne'));
check('heightAt benutzerdefiniert: Kranlaterne folgt (Oberkante 6,95)',
  near(flatLanternBox.max.y, 6.95, 1e-3));
const flatSignalBox = worldBox(byName(flat, 'prellbock-p64-sh0-kopf'));
check('heightAt benutzerdefiniert: Sh0-Kopf folgt (Oberkante 4,35)',
  near(flatSignalBox.max.y, 4.35, 1e-3));
const flatLampBox = worldBox(byName(flat, 'stellwerk-p64-leuchte-bahnleuchte-2-armatur'));
check('heightAt benutzerdefiniert: Leuchtenarmatur folgt (Oberkante 7,10)',
  near(flatLampBox.max.y, 7.1, 1e-3));
const fallback = createStellwerkP64(null);
check('heightAt null faellt auf groundHeightAt zurueck',
  near(byName(fallback, 'stellwerk-hf-p64').position.y, groundHeightAt(344.7, 165)));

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
check('counts.stellwerkP64 === 1 / signalBoxesP64 === 1 / windowBandsP64 === 4 / hfSignsP64 === 1',
  world.counts.stellwerkP64 === 1 && world.counts.signalBoxesP64 === 1
  && world.counts.windowBandsP64 === 4 && world.counts.hfSignsP64 === 1);
check('counts.waterCranesP64 === 1 / craneLanternsP64 === 1 / bufferStopsP64 === 1 / sh0SignalsP64 === 1 / trackLampsP64 === 4',
  world.counts.waterCranesP64 === 1 && world.counts.craneLanternsP64 === 1
  && world.counts.bufferStopsP64 === 1 && world.counts.sh0SignalsP64 === 1
  && world.counts.trackLampsP64 === 4);
check('Return-Objekt: stellwerkP64 ist die gebaute Gruppe',
  !!world.stellwerkP64 && world.stellwerkP64.name === 'hesepe-stellwerk-p64');
check('Weltgruppe enthaelt die P64-Gruppe als Kind',
  world.group.children.includes(world.stellwerkP64));
check('Weltgruppe: P64 ohne PointLights',
  findAll(world.stellwerkP64, (o) => o.isPointLight === true).length === 0);
check('Hindernis-Kreise: Stellwerk, Wasserkran, Prellbock und Leuchten registriert',
  obstacles.some((o) => dist(o.x, o.z, 344.7, 165) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 351.7, 190) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 351.7, 217) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 339.7, 149) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 339.7, 242) < 0.01));
check('Bulli-Blocker: Stellwerk, Wasserkran, Prellbock und Leuchten registriert',
  blockers.some((o) => dist(o.x, o.z, 344.7, 165) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 351.7, 190) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 351.7, 217) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 339.7, 180) < 0.01));
world.tick(0.016, { hour: 12, elapsed: 0 });
check('Tick Tag: Fenster/Schild/Leuchten/Laternen/Signal exakt 0,35 (elapsed 0)',
  [world.stellwerkP64.userData.windowMaterials, world.stellwerkP64.userData.signMaterials,
    world.stellwerkP64.userData.lampMaterials, world.stellwerkP64.userData.lanternMaterials,
    world.stellwerkP64.userData.signalMaterials]
    .every((list) => list.every((m) => near(m.emissiveIntensity, 0.35))));
world.tick(0, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: alle Glow-Listen im Nachtband 2,05..2,35',
  [world.stellwerkP64.userData.windowMaterials, world.stellwerkP64.userData.signMaterials,
    world.stellwerkP64.userData.lampMaterials, world.stellwerkP64.userData.lanternMaterials,
    world.stellwerkP64.userData.signalMaterials]
    .every((list) => list.every((m) => m.emissiveIntensity >= 2.05 && m.emissiveIntensity <= 2.35)));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf, Materialien bleiben endlich',
  tickNaNOk
  && [world.stellwerkP64.userData.windowMaterials, world.stellwerkP64.userData.lampMaterials,
    world.stellwerkP64.userData.lanternMaterials, world.stellwerkP64.userData.signalMaterials]
    .every((list) => list.every((m) => Number.isFinite(m.emissiveIntensity))));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p64Start = src.indexOf('Grafik-Detail Pfeiler 64');
const p64Next = src.indexOf('Grafik-Detail Pfeiler', p64Start + 1);
const p64Build = src.indexOf('export function buildHesepeWorld');
const p64EndCandidates = [p64Next, p64Build].filter((idx) => idx > p64Start);
const p64End = p64EndCandidates.length > 0 ? Math.min(...p64EndCandidates) : -1;
const p64Section = p64Start >= 0 && p64End > p64Start ? src.slice(p64Start, p64End) : '';
check('Quelle: P64-Abschnitt gefunden', p64Section.length > 8000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P64-Abschnitt',
  !p64Section.includes(badMark1) && !p64Section.includes(badMark2));
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P64-Exporte im Quelltext vorhanden',
  /export const STELLWERK_P64_CFG/.test(src)
  && /export const STELLWERK_P64_LAYOUT/.test(src)
  && /export function createStellwerkP64\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateStellwerkP64\(p64, step, hour, elapsed\)/.test(src)
  && /export function stellwerkP64GlowAt\(hour\)/.test(src));
const p64ReturnLines = src.split('\n').map((line) => line.trim());
const p64PredIdx = p64ReturnLines.indexOf('blacksmithP63,');
const p64OwnIdx = p64ReturnLines.indexOf('stellwerkP64,');
check('Quelle: Tick-Einbindung und gestapelte Return-Einbindung vorhanden',
  src.includes('updateStellwerkP64(stellwerkP64, step, ctx.hour, elapsed)')
  && p64PredIdx >= 0 && p64OwnIdx > p64PredIdx
  && p64ReturnLines.filter((line) => line === 'stellwerkP64,').length === 1);
check('Quelle: Bau-Einbindung und counts-Einbindung vorhanden',
  src.includes('createStellwerkP64(groundHeightAt)')
  && src.includes('stellwerkP64: 1,')
  && src.includes('trackLampsP64: STELLWERK_P64_LAYOUT.lamps.length'));

console.log(`\nErgebnis P64: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;




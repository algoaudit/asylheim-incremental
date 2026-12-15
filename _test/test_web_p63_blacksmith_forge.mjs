/* Web-Grafik-Pfeiler 63 (1:1-Massstab, Spieler 1,75 m):
   Historische Klinker-Dorfschmiede "ALTE SCHMIEDE HESEPE"
   (Klinker-Waende 3,25 m, offener Torbogen 2,55 m, Satteldach
   bis 4,40 m, Schmiede-Schornstein bis 5,60 m, flackerndes
   Schmiedefeuer 0,85..1,45 m, Schmiedeschild 2,65..3,05 m),
   ueberdachter Amboss- und Beschlag-Vorplatz (Holzvordach
   2,85 m auf 4 Pfosten, Eichen-Ambossklotz mit Stahl-Amboss
   0,95 m, Wasser-Loeschtrog 0,72 m, Werkzeug-Staender 1,55 m),
   schmiedeeisernes Einfahrtstor (2 Klinker-Pfeiler 2,35 m,
   Durchfahrt 3,65 m, Torfluegel 1,85 m) mit ueberdachtem
   Kohlenbunker (1,45 m) und 4 schmiedeeisernen Hof-Laternen
   (3,20 m, Laternenkopf 2,95..3,20 m) als EINE Gruppe
   `hesepe-blacksmith-p63` (src/hesepe_world.js).
   Geprueft werden: Mengen, exakte 1:1-Hoehen per Welt-AABB,
   Strassenabstaende >= 4,5 m, Glut-Flackern & NaN-Schutz,
   Tag/Nacht-Glow (0,35/2,2), 0 PointLights, unveraendertes
   statisches Budget (353/27/3985) und Disjunktheit zu
   Haeusern, Baeumen, Feldern, Laternenpunkten, Kirche, Schule
   und allen Pfeilern P19 bis P60. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  BAHNHOF_P34_LAYOUT, BAHNHOF_PLATFORM_P54_LAYOUT, BUECHERZELLE_P46_LAYOUT,
  BUS_SHELTER_LAYOUT, CAMPUS_GATE_P29_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT,
  CANAL_BIERGARTEN_P22_LAYOUT, CANAL_BOATHOUSE_P56_LAYOUT, CANAL_LOCK_P30_LAYOUT,
  CEMETERY_BELFRY_P57_LAYOUT, CHURCH_ARCH_P51_LAYOUT, COMMERCIAL_HUB_P27_LAYOUT,
  COURTYARD_PROP_LAYOUT, DORFGASSTHOF_HOF_P59_LAYOUT, FIRE_TRAINING_P58_LAYOUT,
  GANTRY_POND_P35_LAYOUT, HALL_ARCH_P32_LAYOUT, HESEPE_BUS_STOPS, HESEPE_EARS, HESEPE_FASTTRAVEL_STOPS,
  HESEPE_ROADS, HESEPE_WORLD, KLEINGAERTEN_P26_LAYOUT, MAIBAUM_P43_LAYOUT,
  MILESTONE_P50_LAYOUT, MILESTONE_P60_LAYOUT, PARK_KIOSKS_P24_LAYOUT,
  RADIO_MAST_P45_LAYOUT, RESIDENTIAL_STREETS, RURAL_FARM_P20_LAYOUT,
  SCHOOLYARD_P38_LAYOUT, SOUNDWALL_CHAPEL_P28_LAYOUT, SPORTHEIM_TENNIS_P55_LAYOUT,
  SPORT_FEUERWEHR_P23_LAYOUT, STREETLIFE_P19_LAYOUT, TRADE_TOTEMS_P47_LAYOUT,
  TRAFOTURM_P44_LAYOUT, UPPER_FACADES_P31_LAYOUT, VILLAGE_CHARM_LAYOUT,
  VILLAGE_CORE_P36_LAYOUT, VILLAGE_CRAFTS_P33_LAYOUT, WELLHOUSE_P49_LAYOUT,
  WATCHTOWER_P52_LAYOUT, WINDMILL_MILL_P25_LAYOUT, WOCHENMARKT_P53_LAYOUT,
  BLACKSMITH_P63_CFG, BLACKSMITH_P63_LAYOUT, blacksmithP63GlowAt,
  buildHesepeWorld, createBlacksmithP63, generateFields, generateHouses,
  generateTrees, groundHeightAt, lanternPoints, updateBlacksmithP63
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
const C = BLACKSMITH_P63_CFG;
const L = BLACKSMITH_P63_LAYOUT;
check('Exporte: createBlacksmithP63 ist Funktion', typeof createBlacksmithP63 === 'function');
check('Exporte: updateBlacksmithP63 ist Funktion', typeof updateBlacksmithP63 === 'function');
check('Exporte: blacksmithP63GlowAt ist Funktion', typeof blacksmithP63GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m', C.reference.playerH === 1.75);
check('CFG Abstand: Strasse und Gleis je >= 4,5 m',
  C.clearance.minRoadClearM === 4.5 && C.clearance.minTrackClearM === 4.5);
check('CFG Schmiede: Klinker-Waende exakt 3,25 (8,60 x 5,20), Torbogen exakt 2,55 x 2,60',
  C.forge.wallH === 3.25 && C.forge.wallTopY === 3.25
  && C.forge.wallW === 8.6 && C.forge.wallD === 5.2
  && C.forge.archH === 2.55 && C.forge.archW === 2.6);
check('CFG Schmiede: Satteldach bis exakt 4,40 (9,30 breit, Anstieg 1,15 ab 3,25)',
  C.forge.roofTopY === 4.4 && C.forge.roofW === 9.3
  && near(C.forge.roofTopY - C.forge.roofEaveY, C.forge.roofRise)
  && C.forge.gableBaseY === 3.25 && C.forge.gableH === 1.15);
check('CFG Schmiede: Schornstein bis exakt 5,60 (Schaft bis 5,52, Kappe 0,08)',
  C.forge.chimneyTopY === 5.6 && C.forge.shaftTopY === 5.52 && C.forge.capH === 0.08
  && near(C.forge.shaftTopY + C.forge.capH, C.forge.chimneyTopY));
check('CFG Schmiede: Feuerband exakt 0,85..1,45, Tag 1,4 / Nacht 2,6, Flackern 0,30',
  C.forge.fire.y0 === 0.85 && C.forge.fire.y1 === 1.45 && C.forge.fire.w === 1.4
  && C.forge.fire.dayIntensity === 1.4 && C.forge.fire.nightIntensity === 2.6
  && C.forge.fire.flickerAmp === 0.3);
check('CFG Schmiede: Schild ALTE SCHMIEDE HESEPE exakt 2,65..3,05, Tag 0,35 / Nacht 2,2',
  C.forge.sign.text === 'ALTE SCHMIEDE HESEPE'
  && C.forge.sign.panelY0 === 2.65 && C.forge.sign.panelY1 === 3.05
  && C.forge.sign.dayIntensity === 0.35 && C.forge.sign.nightIntensity === 2.2);
check('CFG Vorplatz: Vordach exakt bis 2,85 auf Pfosten bis 2,73, 4 Pfosten',
  C.yard.canopyTopY === 2.85 && C.yard.canopyPostTopY === 2.73
  && near(C.yard.canopyPostTopY + C.yard.canopyThick, C.yard.canopyTopY));
check('CFG Vorplatz: Amboss exakt 0,95 auf Klotz 0,55, Trog exakt 0,72, Staender exakt 1,55',
  C.yard.anvil.topY === 0.95 && C.yard.anvil.stumpH === 0.55
  && C.yard.trough.topY === 0.72 && C.yard.toolStand.topY === 1.55);
check('CFG Tor: Pfeiler exakt 2,35 (Schaft 2,15 + Kappe 0,20), Durchfahrt exakt 3,65',
  C.gate.pillarH === 2.35 && C.gate.pillarShaftTopY === 2.15 && C.gate.capH === 0.2
  && C.gate.clearW === 3.65 && C.gate.clearW >= 3.2
  && near(C.gate.pillarX - C.gate.pillarSize / 2, C.gate.clearW / 2));
check('CFG Tor: 2 Fluegel exakt bis 1,85, Laenge je 1,72',
  C.gate.wingCount === 2 && C.gate.wingTopY === 1.85 && C.gate.wingLen === 1.72);
check('CFG Bunker: Dachoberkante exakt 1,45 (Wand 1,33 + Dach 0,12)',
  C.bunker.topY === 1.45 && C.bunker.wallTopY === 1.33 && C.bunker.roofThick === 0.12
  && near(C.bunker.wallTopY + C.bunker.roofThick, C.bunker.topY));
check('CFG Laternen: 4 Stueck exakt 3,20, Kopf exakt 2,95..3,20, Tag 0,35 / Nacht 2,2',
  C.lanterns.count === 4 && C.lanterns.totalH === 3.2
  && C.lanterns.headY0 === 2.95 && C.lanterns.headY1 === 3.2
  && C.lanterns.dayIntensity === 0.35 && C.lanterns.nightIntensity === 2.2);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Schmiede bei (120, 56), Strasse 24,0 m, Gleis 240,0 m',
  L.forge.x === 120 && L.forge.z === 56 && L.forge.roadDistM === 24
  && L.forge.trackDistM === 240 && near(L.forge.trackDistM, Math.abs(HESEPE_WORLD.railX - L.forge.x)));
check('Layout: Vorplatz bei (120, 61,8), Strasse 29,8 m, Gleis 240,0 m',
  L.yard.x === 120 && L.yard.z === 61.8 && L.yard.roadDistM === 29.8
  && L.yard.trackDistM === 240 && near(L.yard.trackDistM, Math.abs(HESEPE_WORLD.railX - L.yard.x)));
check('Layout: Tor bei (120, 67), Strasse 35,0 m, Gleis 240,0 m; Bunker (127, 61,8), Gleis 233 m',
  L.gate.x === 120 && L.gate.z === 67 && L.gate.roadDistM === 35 && L.gate.trackDistM === 240
  && L.bunker.x === 127 && L.bunker.z === 61.8 && L.bunker.trackDistM === 233
  && near(L.bunker.trackDistM, Math.abs(HESEPE_WORLD.railX - L.bunker.x)));
check('Layout: 4 Laternen an den Hofecken (114/126, 54/66), Strasse 22/34 m',
  L.lanterns.length === 4
  && L.lanterns.map((k) => `${k.x},${k.z},${k.roadDistM}`).join(';')
  === '114,54,22;126,54,22;114,66,34;126,66,34'
  && L.lanterns.every((k) => near(k.trackDistM, Math.abs(HESEPE_WORLD.railX - k.x))));
check('Layout: Strassen- und Gleisabstaende alle >= 4,5 (CFG-Mindestabstand)',
  [L.forge, L.yard, L.gate, L.bunker, ...L.lanterns].every((d) => d.roadDistM >= C.clearance.minRoadClearM
    && d.trackDistM >= C.clearance.minTrackClearM));

/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createBlacksmithP63();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-blacksmith-p63', root.name === 'hesepe-blacksmith-p63');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 7 Kinder (Schmiede, Vorplatz, Tor, 4 Laternen)', root.children.length === 7);
check('Kinder-Reihenfolge: Schmiede, Vorplatz, Tor, Laternen 1-4',
  root.children.map((c) => c.name).join(',')
  === 'alte-schmiede-p63,amboss-vorplatz-p63,einfahrtstor-p63,'
  + 'hoflaterne-schmiede-laterne-1,hoflaterne-schmiede-laterne-2,'
  + 'hoflaterne-schmiede-laterne-3,hoflaterne-schmiede-laterne-4');
check('userData: forgeCount 1 / forgeFireCount 1 / smithSignCount 1 / yardCount 1',
  root.userData.forgeCount === 1 && root.userData.forgeFireCount === 1
  && root.userData.smithSignCount === 1 && root.userData.yardCount === 1);
check('userData: anvilCount 1 / troughCount 1 / toolStandCount 1 / canopyPostCount 4',
  root.userData.anvilCount === 1 && root.userData.troughCount === 1
  && root.userData.toolStandCount === 1 && root.userData.canopyPostCount === 4);
check('userData: gateCount 1 / gatePillarCount 2 / gateWingCount 2 / bunkerCount 1',
  root.userData.gateCount === 1 && root.userData.gatePillarCount === 2
  && root.userData.gateWingCount === 2 && root.userData.bunkerCount === 1);
check('userData: lanternCount 4 / groupCount 7',
  root.userData.lanternCount === 4 && root.userData.groupCount === 7);
check('userData: Material-Listen je 1 geteilte Emissive-Flaeche (Schild/Feuer/Laterne)',
  root.userData.signMaterials.length === 1 && root.userData.fireMaterials.length === 1
  && root.userData.lanternMaterials.length === 1);
check('0 PointLights in der P63-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
const neededNames = [
  'blacksmith-p63-forge-boden', 'blacksmith-p63-forge-wand-back',
  'blacksmith-p63-forge-wand-west', 'blacksmith-p63-forge-wand-ost',
  'blacksmith-p63-forge-wand-front-west', 'blacksmith-p63-forge-wand-front-ost',
  'blacksmith-p63-forge-sockel-back', 'blacksmith-p63-forge-sockel-west',
  'blacksmith-p63-forge-sockel-ost', 'blacksmith-p63-forge-sockel-front-west',
  'blacksmith-p63-forge-sockel-front-ost',
  'blacksmith-p63-forge-fenster-front-west', 'blacksmith-p63-forge-fenster-front-ost',
  'blacksmith-p63-forge-fenster-west', 'blacksmith-p63-forge-fenster-ost',
  'blacksmith-p63-forge-fensterkreuz-west-waagerecht', 'blacksmith-p63-forge-fensterkreuz-ost-senkrecht',
  'blacksmith-p63-forge-torbogen-sturz', 'blacksmith-p63-forge-torbogen-pfosten-west',
  'blacksmith-p63-forge-torbogen-pfosten-ost', 'blacksmith-p63-forge-torbogen-balken',
  'blacksmith-p63-forge-giebel', 'blacksmith-p63-forge-dach-sued',
  'blacksmith-p63-forge-dach-nord', 'blacksmith-p63-forge-dach-firstbalken',
  'blacksmith-p63-forge-schornstein', 'blacksmith-p63-forge-schornsteinkappe',
  'blacksmith-p63-forge-herd-block', 'blacksmith-p63-forge-herd-platte',
  'blacksmith-p63-forge-feuer-glut', 'blacksmith-p63-forge-feuer-kohlebett',
  'blacksmith-p63-forge-herd-haube', 'blacksmith-p63-forge-herd-abzug',
  'blacksmith-p63-forge-blasebalg-brett-unten', 'blacksmith-p63-forge-blasebalg-brett-oben',
  'blacksmith-p63-forge-blasebalg-leder', 'blacksmith-p63-forge-schild-traeger',
  'blacksmith-p63-forge-schild-alte-schmiede',
  'blacksmith-p63-vorplatz-dach', 'blacksmith-p63-amboss-klotz',
  'blacksmith-p63-amboss-klotz-band', 'blacksmith-p63-amboss-fuss',
  'blacksmith-p63-amboss-taillenstueck', 'blacksmith-p63-amboss-platte',
  'blacksmith-p63-amboss-horn', 'blacksmith-p63-amboss-ambossende',
  'blacksmith-p63-loeschtrog-boden', 'blacksmith-p63-loeschtrog-wasser',
  'blacksmith-p63-loeschtrog-wanne-nord', 'blacksmith-p63-loeschtrog-wanne-sued',
  'blacksmith-p63-loeschtrog-wanne-west', 'blacksmith-p63-loeschtrog-wanne-ost',
  'blacksmith-p63-werkzeugstaender-querbalken-oben',
  'blacksmith-p63-werkzeugstaender-querbalken-mitte',
  'blacksmith-p63-torpfeiler-west', 'blacksmith-p63-torpfeiler-ost',
  'blacksmith-p63-torpfeiler-west-sockel', 'blacksmith-p63-torpfeiler-ost-sockel',
  'blacksmith-p63-torpfeiler-west-kappe', 'blacksmith-p63-torpfeiler-ost-kappe',
  'blacksmith-p63-kohlenbunker-wand-back', 'blacksmith-p63-kohlenbunker-wand-west',
  'blacksmith-p63-kohlenbunker-wand-ost', 'blacksmith-p63-kohlenbunker-wand-front-niedrig',
  'blacksmith-p63-kohlenbunker-dach', 'blacksmith-p63-kohlenbunker-kohlebett'
];
for (const n of neededNames) check(`Mesh vorhanden: ${n}`, !!byName(root, n));
for (let ci = 0; ci < 3; ci++) {
  check(`Mesh vorhanden: forge-feuer-kohle-${ci}`, !!byName(root, `blacksmith-p63-forge-feuer-kohle-${ci}`));
}
for (const btag of ['west', 'ost']) {
  check(`Mesh vorhanden: blasebalg-bein-${btag}`, !!byName(root, `blacksmith-p63-forge-blasebalg-bein-${btag}`));
}
for (const ptag of ['nordwest', 'nordost', 'suedwest', 'suedost']) {
  check(`Mesh vorhanden: vorplatz-pfosten-${ptag}`, !!byName(root, `blacksmith-p63-vorplatz-pfosten-${ptag}`));
  check(`Mesh vorhanden: vorplatz-pfostenfuss-${ptag}`, !!byName(root, `blacksmith-p63-vorplatz-pfostenfuss-${ptag}`));
}
for (const btag of ['nord', 'sued', 'west', 'ost']) {
  check(`Mesh vorhanden: vorplatz-balken-${btag}`, !!byName(root, `blacksmith-p63-vorplatz-balken-${btag}`));
}
for (const ltag of ['nordwest', 'nordost', 'suedwest', 'suedost']) {
  check(`Mesh vorhanden: loeschtrog-bein-${ltag}`, !!byName(root, `blacksmith-p63-loeschtrog-bein-${ltag}`));
}
for (const stag of ['west', 'ost']) {
  check(`Mesh vorhanden: werkzeugstaender-pfosten-${stag}`, !!byName(root, `blacksmith-p63-werkzeugstaender-pfosten-${stag}`));
  check(`Mesh vorhanden: werkzeugstaender-fuss-${stag}`, !!byName(root, `blacksmith-p63-werkzeugstaender-fuss-${stag}`));
}
for (let hi = 0; hi < 3; hi++) {
  check(`Mesh vorhanden: werkzeug-${hi}-stiel`, !!byName(root, `blacksmith-p63-werkzeug-${hi}-stiel`));
  check(`Mesh vorhanden: werkzeug-${hi}-kopf`, !!byName(root, `blacksmith-p63-werkzeug-${hi}-kopf`));
}
for (let ti = 0; ti < 2; ti++) {
  check(`Mesh vorhanden: werkzeug-zange-${ti}-links`, !!byName(root, `blacksmith-p63-werkzeug-zange-${ti}-links`));
  check(`Mesh vorhanden: werkzeug-zange-${ti}-rechts`, !!byName(root, `blacksmith-p63-werkzeug-zange-${ti}-rechts`));
}
for (const wtag of ['west', 'ost']) {
  for (const suffix of ['pfosten', 'schiene-oben', 'schiene-mitte', 'schiene-unten', 'endpfosten']) {
    check(`Mesh vorhanden: torfluegel-${wtag}-${suffix}`, !!byName(root, `blacksmith-p63-torfluegel-${wtag}-${suffix}`));
  }
  for (let pi = 0; pi < 6; pi++) {
    check(`Mesh vorhanden: torfluegel-${wtag}-stab-${pi}`, !!byName(root, `blacksmith-p63-torfluegel-${wtag}-stab-${pi}`));
  }
}
for (const stag of ['west', 'ost']) {
  check(`Mesh vorhanden: kohlenbunker-pfosten-${stag}`, !!byName(root, `blacksmith-p63-kohlenbunker-pfosten-${stag}`));
}
for (const ctag of ['west', 'ost', 'mitte']) {
  check(`Mesh vorhanden: kohlenbunker-kohle-${ctag}`, !!byName(root, `blacksmith-p63-kohlenbunker-kohle-${ctag}`));
}
for (const def of L.lanterns) {
  for (const suffix of ['sockel', 'schaft', 'kragen', 'kopfboden', 'leuchtkopf', 'kopfkappe', 'kopfspitze']) {
    check(`Mesh vorhanden: laterne-${def.id}-${suffix}`,
      !!byName(root, `blacksmith-p63-laterne-${def.id}-${suffix}`));
  }
}
check('genau 4 Vorplatz-Pfosten und 4 Pfostenfuesse',
  findAll(root, (o) => /vorplatz-pfosten-/.test(o.name) && !/pfostenfuss/.test(o.name)).length === 4
  && findAll(root, (o) => /vorplatz-pfostenfuss-/.test(o.name)).length === 4);
check('genau 5 Feuer-Teile (Glut, Kohlebett, 3 Kohlen, alle Flag ForgeFire)',
  findAll(root, (o) => o.userData && o.userData.isBlacksmithP63ForgeFire === true).length === 5);
check('genau 1 Schmiedeschild (Flag Sign) und 4 Laternenkoepfe (Flag LanternHead)',
  findAll(root, (o) => o.userData && o.userData.isBlacksmithP63Sign === true).length === 1
  && findAll(root, (o) => o.userData && o.userData.isBlacksmithP63LanternHead === true).length === 4);
check('genau 2 Torpfeiler-Schaefte, 2 Kappen, 2 Fluegel-Pfosten',
  findAll(root, (o) => /^blacksmith-p63-torpfeiler-(west|ost)$/.test(o.name)).length === 2
  && findAll(root, (o) => /torpfeiler-.*-kappe$/.test(o.name)).length === 2
  && findAll(root, (o) => /torfluegel-.*-pfosten$/.test(o.name) && !/endpfosten/.test(o.name)).length === 2);
check('genau 6 Schienen, 12 Staebe und 3 Hammerkoepfe',
  findAll(root, (o) => /torfluegel-.*-schiene-/.test(o.name)).length === 6
  && findAll(root, (o) => /torfluegel-.*-stab-/.test(o.name)).length === 12
  && findAll(root, (o) => /werkzeug-\d-kopf$/.test(o.name)).length === 3);
check('genau 16 Kopfstreben (4 je Laterne)',
  findAll(root, (o) => /kopfstrebe$/.test(o.name)).length === 16);
check('genau 3 Bunker-Kohlehaufen plus Kohlebett',
  findAll(root, (o) => /kohlenbunker-kohle-/.test(o.name)).length === 3
  && findAll(root, (o) => o.name === 'blacksmith-p63-kohlenbunker-kohlebett').length === 1);

/* ---------- Exakte 1:1-Hoehen: Dorfschmiede ---------- */
const forgeGy = groundHeightAt(L.forge.x, L.forge.z);
const forgeGroup = byName(root, 'alte-schmiede-p63');
check('Schmiede: Gruppe auf groundHeightAt, Wand 3,25 / Bogen 2,55 / Dach 4,40 / Schornstein 5,60',
  near(forgeGroup.position.y, forgeGy) && near(forgeGroup.userData.groundY, forgeGy)
  && near(forgeGroup.userData.wallTopY, forgeGy + 3.25)
  && near(forgeGroup.userData.archTopY, forgeGy + 2.55)
  && near(forgeGroup.userData.roofTopY, forgeGy + 4.4)
  && near(forgeGroup.userData.chimneyTopY, forgeGy + 5.6));
const wandBackBox = worldBox(byName(root, 'blacksmith-p63-forge-wand-back'));
check('Schmiede: Rueckwand exakt 0..3,25 (Laenge 8,60, Klinkerfarbe)',
  near(wandBackBox.min.y, forgeGy, 1e-3) && near(wandBackBox.max.y - forgeGy, 3.25, 1e-3)
  && near(wandBackBox.max.x - wandBackBox.min.x, 8.6, 1e-3)
  && byName(root, 'blacksmith-p63-forge-wand-back').material.color.getHex() === C.forge.clinkerColor);
const wandFrontBox = worldBox(byName(root, 'blacksmith-p63-forge-wand-front-west'));
check('Schmiede: Vorderwand West exakt 0..3,25, endet an der Bogenkante x 118,70',
  near(wandFrontBox.min.y, forgeGy, 1e-3) && near(wandFrontBox.max.y - forgeGy, 3.25, 1e-3)
  && near(wandFrontBox.max.x, L.forge.x - C.forge.archW / 2, 1e-3));
const lintelBox = worldBox(byName(root, 'blacksmith-p63-forge-torbogen-sturz'));
check('Schmiede: Torbogen-Sturz exakt 2,55..3,25 ueber der Oeffnung (lichte Hoehe 2,55)',
  near(lintelBox.min.y - forgeGy, 2.55, 1e-3) && near(lintelBox.max.y - forgeGy, 3.25, 1e-3)
  && near(lintelBox.max.x - lintelBox.min.x, 2.6, 1e-3));
const archBeamBox = worldBox(byName(root, 'blacksmith-p63-forge-torbogen-balken'));
check('Schmiede: Torbalken exakt 2,55..2,73 auf den Bogenpfosten (Unterkante 2,55)',
  near(archBeamBox.min.y - forgeGy, 2.55, 1e-3) && near(archBeamBox.max.y - forgeGy, 2.73, 1e-3));
const gableBox = worldBox(byName(root, 'blacksmith-p63-forge-giebel'));
check('Schmiede: Giebel exakt 3,25..4,40 ueber der Wandlaenge (8,60)',
  near(gableBox.min.y - forgeGy, 3.25, 1e-3) && near(gableBox.max.y - forgeGy, 4.4, 1e-3)
  && near(gableBox.max.x - gableBox.min.x, 8.6, 1e-3));
const roofSlabBox = worldBox(byName(root, 'blacksmith-p63-forge-dach-sued'));
check('Schmiede: Dachplatte Sued Oberkante exakt 4,40 (Firstlinie)',
  near(roofSlabBox.max.y - forgeGy, 4.4, 1e-3) && roofSlabBox.min.y - forgeGy > 3.0
  && byName(root, 'blacksmith-p63-forge-dach-sued').material.color.getHex() === C.forge.roofColor);
const ridgeBox = worldBox(byName(root, 'blacksmith-p63-forge-dach-firstbalken'));
check('Schmiede: Firstbalken exakt 4,28..4,40 (Dachspitze 4,40)',
  near(ridgeBox.min.y - forgeGy, 4.28, 1e-3) && near(ridgeBox.max.y - forgeGy, 4.4, 1e-3));
const shaftBox = worldBox(byName(root, 'blacksmith-p63-forge-schornstein'));
check('Schmiede: Schornsteinschaft exakt 2,20..5,52 (0,70 stark, Klinker)',
  near(shaftBox.min.y - forgeGy, 2.2, 1e-3) && near(shaftBox.max.y - forgeGy, 5.52, 1e-3)
  && near(shaftBox.max.x - shaftBox.min.x, 0.7, 1e-3)
  && byName(root, 'blacksmith-p63-forge-schornstein').material.color.getHex() === C.forge.clinkerColor);
const capBox = worldBox(byName(root, 'blacksmith-p63-forge-schornsteinkappe'));
check('Schmiede: Schornsteinkappe exakt 5,52..5,60 (Gebaeudespitze 5,60)',
  near(capBox.min.y - forgeGy, 5.52, 1e-3) && near(capBox.max.y - forgeGy, 5.6, 1e-3));
const fireBox = worldBox(byName(root, 'blacksmith-p63-forge-feuer-glut'));
check('Schmiede: Glutflaechen exakt 0,85..1,45 (1,40 breit) hinter dem Torbogen',
  near(fireBox.min.y - forgeGy, 0.85, 1e-3) && near(fireBox.max.y - forgeGy, 1.45, 1e-3)
  && near(fireBox.max.x - fireBox.min.x, 1.4, 1e-3)
  && fireBox.min.z > L.forge.z && fireBox.max.z < L.forge.z + 2.6);
const bedBox = worldBox(byName(root, 'blacksmith-p63-forge-feuer-kohlebett'));
check('Schmiede: Kohlebett exakt 0,77..0,85 unter der Glut',
  near(bedBox.min.y - forgeGy, 0.77, 1e-3) && near(bedBox.max.y - forgeGy, 0.85, 1e-3));
const signBox = worldBox(byName(root, 'blacksmith-p63-forge-schild-alte-schmiede'));
check('Schmiede: Schildflaeche exakt 2,65..3,05 (3,40 breit) ueber dem Torbogen',
  near(signBox.min.y - forgeGy, 2.65, 1e-3) && near(signBox.max.y - forgeGy, 3.05, 1e-3)
  && near(signBox.max.x - signBox.min.x, 3.4, 1e-3));
const hallBox = worldBox(byName(root, 'blacksmith-p63-forge-herd-abzug'));
check('Schmiede: Herdabzug im Wandband (2,12..3,12), unter der Wandoberkante 3,25',
  near(hallBox.min.y - forgeGy, 2.12, 1e-3) && near(hallBox.max.y - forgeGy, 3.12, 1e-3));
const forgeWholeBox = worldBox(forgeGroup);
check('Schmiede: Gesamt-AABB exakt Boden..5,60 (Sockel bis Schornsteinkappe)',
  near(forgeWholeBox.min.y, forgeGy, 1e-3) && near(forgeWholeBox.max.y - forgeGy, 5.6, 1e-3));

/* ---------- Exakte 1:1-Hoehen: Amboss-Vorplatz ---------- */
const yardGy = groundHeightAt(L.yard.x, L.yard.z);
const yardGroup = byName(root, 'amboss-vorplatz-p63');
check('Vorplatz: Gruppe auf groundHeightAt, Dach 2,85 / Amboss 0,95 / Trog 0,72 / Staender 1,55',
  near(yardGroup.position.y, yardGy) && near(yardGroup.userData.groundY, yardGy)
  && near(yardGroup.userData.canopyTopY, yardGy + 2.85)
  && near(yardGroup.userData.postTopY, yardGy + 2.73)
  && near(yardGroup.userData.anvilTopY, yardGy + 0.95)
  && near(yardGroup.userData.troughTopY, yardGy + 0.72)
  && near(yardGroup.userData.toolStandTopY, yardGy + 1.55)
  && yardGroup.userData.postCount === 4);
for (const ptag of ['nordwest', 'nordost', 'suedwest', 'suedost']) {
  const postBox = worldBox(byName(root, `blacksmith-p63-vorplatz-pfosten-${ptag}`));
  check(`Vorplatz: Pfosten ${ptag} exakt 0..2,73 (0,16 stark)`,
    near(postBox.min.y, yardGy, 1e-3) && near(postBox.max.y - yardGy, 2.73, 1e-3)
    && near(postBox.max.x - postBox.min.x, 0.16, 1e-3));
}
const yardBeamBox = worldBox(byName(root, 'blacksmith-p63-vorplatz-balken-sued'));
check('Vorplatz: Traegbalken Sued exakt 2,55..2,73 unter dem Dach',
  near(yardBeamBox.min.y - yardGy, 2.55, 1e-3) && near(yardBeamBox.max.y - yardGy, 2.73, 1e-3));
const yardRoofBox = worldBox(byName(root, 'blacksmith-p63-vorplatz-dach'));
check('Vorplatz: Holzvordach exakt 2,73..2,85 (6,80 x 3,80)',
  near(yardRoofBox.min.y - yardGy, 2.73, 1e-3) && near(yardRoofBox.max.y - yardGy, 2.85, 1e-3)
  && near(yardRoofBox.max.x - yardRoofBox.min.x, 6.8, 1e-3)
  && near(yardRoofBox.max.z - yardRoofBox.min.z, 3.8, 1e-3));
const stumpBox = worldBox(byName(root, 'blacksmith-p63-amboss-klotz'));
check('Amboss: Eichen-Ambossklotz exakt 0..0,55 (R unten 0,28)',
  near(stumpBox.min.y, yardGy, 1e-3) && near(stumpBox.max.y - yardGy, 0.55, 1e-3)
  && byName(root, 'blacksmith-p63-amboss-klotz').material.color.getHex() === C.yard.oakColor);
const anvilBaseBox = worldBox(byName(root, 'blacksmith-p63-amboss-fuss'));
check('Amboss: Stahlfuss exakt 0,55..0,67 auf dem Klotz',
  near(anvilBaseBox.min.y - yardGy, 0.55, 1e-3) && near(anvilBaseBox.max.y - yardGy, 0.67, 1e-3));
const anvilTopBox = worldBox(byName(root, 'blacksmith-p63-amboss-platte'));
check('Amboss: Stahlplatte exakt 0,80..0,95 (Oberkante 0,95, 0,66 lang)',
  near(anvilTopBox.min.y - yardGy, 0.8, 1e-3) && near(anvilTopBox.max.y - yardGy, 0.95, 1e-3)
  && near(anvilTopBox.max.x - anvilTopBox.min.x, 0.66, 1e-3)
  && byName(root, 'blacksmith-p63-amboss-platte').material.color.getHex() === C.yard.steelColor);
const hornBox = worldBox(byName(root, 'blacksmith-p63-amboss-horn'));
check('Amboss: Horn im Band 0,80..0,95, ragt nach Osten aus der Platte',
  hornBox.min.y - yardGy >= 0.79 && hornBox.max.y - yardGy <= 0.951
  && hornBox.max.x > anvilTopBox.max.x);
const anvilGroupBox = worldBox(byName(root, 'amboss-station'));
check('Amboss: Stations-AABB exakt 0..0,95 (Klotz bis Ambossoberkante)',
  near(anvilGroupBox.min.y, yardGy, 1e-3) && near(anvilGroupBox.max.y - yardGy, 0.95, 1e-3));
const troughSideBox = worldBox(byName(root, 'blacksmith-p63-loeschtrog-wanne-sued'));
check('Loeschtrog: Wannenwand Sued exakt 0,45..0,72 (Oberkante 0,72)',
  near(troughSideBox.min.y - yardGy, 0.45, 1e-3) && near(troughSideBox.max.y - yardGy, 0.72, 1e-3));
const troughWaterBox = worldBox(byName(root, 'blacksmith-p63-loeschtrog-wasser'));
check('Loeschtrog: Wasserflaeche exakt 0,63..0,66 in der Wanne',
  near(troughWaterBox.min.y - yardGy, 0.63, 1e-3) && near(troughWaterBox.max.y - yardGy, 0.66, 1e-3));
const troughGroupBox = worldBox(byName(root, 'loeschtrog-station'));
check('Loeschtrog: Stations-AABB exakt 0..0,72 (Beine bis Wannenoberkante)',
  near(troughGroupBox.min.y, yardGy, 1e-3) && near(troughGroupBox.max.y - yardGy, 0.72, 1e-3));
const standPostBox = worldBox(byName(root, 'blacksmith-p63-werkzeugstaender-pfosten-west'));
check('Werkzeug-Staender: Pfosten exakt 0..1,55',
  near(standPostBox.min.y, yardGy, 1e-3) && near(standPostBox.max.y - yardGy, 1.55, 1e-3));
const standBarBox = worldBox(byName(root, 'blacksmith-p63-werkzeugstaender-querbalken-oben'));
check('Werkzeug-Staender: Oberer Querbalken exakt 1,43..1,55 (Oberkante 1,55)',
  near(standBarBox.min.y - yardGy, 1.43, 1e-3) && near(standBarBox.max.y - yardGy, 1.55, 1e-3));
const standGroupBox = worldBox(byName(root, 'werkzeug-staender'));
check('Werkzeug-Staender: Stations-AABB exakt 0..1,55 (Werkzeug haengt darunter)',
  near(standGroupBox.min.y, yardGy, 1e-3) && near(standGroupBox.max.y - yardGy, 1.55, 1e-3));
const yardWholeBox = worldBox(yardGroup);
check('Vorplatz: Gesamt-AABB exakt Boden..2,85 (Pfosten bis Vordach)',
  near(yardWholeBox.min.y, yardGy, 1e-3) && near(yardWholeBox.max.y - yardGy, 2.85, 1e-3));

/* ---------- Exakte 1:1-Hoehen: Einfahrtstor und Kohlenbunker ---------- */
const gateGy = groundHeightAt(L.gate.x, L.gate.z);
const gateGroup = byName(root, 'einfahrtstor-p63');
check('Tor: Gruppe auf groundHeightAt, Pfeiler 2,35 / Fluegel 1,85 in userData',
  near(gateGroup.position.y, gateGy) && near(gateGroup.userData.groundY, gateGy)
  && near(gateGroup.userData.pillarTopY, gateGy + 2.35)
  && near(gateGroup.userData.wingTopY, gateGy + 1.85)
  && gateGroup.userData.pillarCount === 2 && gateGroup.userData.wingCount === 2
  && gateGroup.userData.clearW === 3.65);
for (const stag of ['west', 'ost']) {
  const shaftGBox = worldBox(byName(root, `blacksmith-p63-torpfeiler-${stag}`));
  check(`Tor: Pfeilerschaft ${stag} exakt 0..2,15 (0,55 stark, Klinker)`,
    near(shaftGBox.min.y, gateGy, 1e-3) && near(shaftGBox.max.y - gateGy, 2.15, 1e-3)
    && near(shaftGBox.max.x - shaftGBox.min.x, 0.55, 1e-3)
    && byName(root, `blacksmith-p63-torpfeiler-${stag}`).material.color.getHex() === C.gate.clinkerColor);
  const capGBox = worldBox(byName(root, `blacksmith-p63-torpfeiler-${stag}-kappe`));
  check(`Tor: Pfeilerkappe ${stag} exakt 2,15..2,35 (Oberkante 2,35)`,
    near(capGBox.min.y - gateGy, 2.15, 1e-3) && near(capGBox.max.y - gateGy, 2.35, 1e-3));
  const railBox = worldBox(byName(root, `blacksmith-p63-torfluegel-${stag}-schiene-oben`));
  check(`Tor: Fluegel ${stag} Oberschiene exakt 1,76..1,85 (Oberkante 1,85)`,
    near(railBox.min.y - gateGy, 1.76, 1e-3) && near(railBox.max.y - gateGy, 1.85, 1e-3));
  const wingBox = worldBox(byName(root, `torfluegel-${stag}`));
  check(`Tor: Fluegel ${stag} Gesamt-AABB exakt 0..1,85`,
    near(wingBox.min.y, gateGy, 1e-3) && near(wingBox.max.y - gateGy, 1.85, 1e-3));
}
const pillarWestBox = worldBox(byName(root, 'blacksmith-p63-torpfeiler-west'));
const pillarEastBox = worldBox(byName(root, 'blacksmith-p63-torpfeiler-ost'));
check('Tor: Lichte Durchfahrt exakt 3,65 >= 3,20 (Innenkante zu Innenkante)',
  near(pillarEastBox.min.x - pillarWestBox.max.x, 3.65, 1e-3)
  && pillarEastBox.min.x - pillarWestBox.max.x >= 3.2
  && near(pillarWestBox.min.x, L.gate.x - C.gate.pillarX - C.gate.pillarSize / 2, 1e-3));
const bunkerGy = groundHeightAt(L.bunker.x, L.bunker.z);
const bunkerGroup = byName(root, 'kohlenbunker-p63');
check('Bunker: Gruppe auf groundHeightAt, Dach 1,45 / Wand 1,33 in userData',
  near(bunkerGroup.userData.groundY, bunkerGy)
  && near(bunkerGroup.userData.topY, bunkerGy + 1.45)
  && near(bunkerGroup.userData.wallTopY, bunkerGy + 1.33));
const bunkerBackBox = worldBox(byName(root, 'blacksmith-p63-kohlenbunker-wand-back'));
check('Bunker: Rueckwand exakt 0..1,33 (3,40 lang)',
  near(bunkerBackBox.min.y, bunkerGy, 1e-3) && near(bunkerBackBox.max.y - bunkerGy, 1.33, 1e-3)
  && near(bunkerBackBox.max.x - bunkerBackBox.min.x, 3.4, 1e-3));
const bunkerRoofBox = worldBox(byName(root, 'blacksmith-p63-kohlenbunker-dach'));
check('Bunker: Dach exakt 1,33..1,45 (Oberkante 1,45, auskragend)',
  near(bunkerRoofBox.min.y - bunkerGy, 1.33, 1e-3) && near(bunkerRoofBox.max.y - bunkerGy, 1.45, 1e-3)
  && bunkerRoofBox.max.x - bunkerRoofBox.min.x > C.bunker.w);
const bunkerFrontBox = worldBox(byName(root, 'blacksmith-p63-kohlenbunker-wand-front-niedrig'));
check('Bunker: Niedrige Vorderwand exakt 0..0,55 (Kohle sichtbar darueber)',
  near(bunkerFrontBox.min.y, bunkerGy, 1e-3) && near(bunkerFrontBox.max.y - bunkerGy, 0.55, 1e-3));
const bunkerWholeBox = worldBox(bunkerGroup);
check('Bunker: Gesamt-AABB exakt Boden..1,45 (Wand bis Dachoberkante)',
  near(bunkerWholeBox.min.y, bunkerGy, 1e-3) && near(bunkerWholeBox.max.y - bunkerGy, 1.45, 1e-3));
const gateWholeBox = worldBox(gateGroup);
check('Tor: Gesamt-AABB exakt Boden..2,35 (Pfeilerkappen als Spitze)',
  near(gateWholeBox.min.y, gateGy, 1e-3) && near(gateWholeBox.max.y - gateGy, 2.35, 1e-3));

/* ---------- Exakte 1:1-Hoehen: Hof-Laternen ---------- */
for (const def of L.lanterns) {
  const gy = groundHeightAt(def.x, def.z);
  const grp = byName(root, `hoflaterne-${def.id}`);
  check(`Laterne ${def.id}: Gruppe auf (${def.x}, ${def.z}) groundHeightAt, Spitze 3,20 in userData`,
    grp && near(grp.position.x, def.x) && near(grp.position.z, def.z)
    && near(grp.position.y, gy) && near(grp.userData.groundY, gy)
    && near(grp.userData.topY, gy + 3.2)
    && near(grp.userData.headBottomY, gy + 2.95)
    && near(grp.userData.headTopY, gy + 3.2));
  const baseBox = worldBox(byName(root, `blacksmith-p63-laterne-${def.id}-sockel`));
  check(`Laterne ${def.id}: Sockel exakt 0..0,25 (dunkles Eisen)`,
    near(baseBox.min.y, gy, 1e-3) && near(baseBox.max.y - gy, 0.25, 1e-3)
    && byName(root, `blacksmith-p63-laterne-${def.id}-sockel`).material.color.getHex() === C.lanterns.ironColor);
  const shaftBox2 = worldBox(byName(root, `blacksmith-p63-laterne-${def.id}-schaft`));
  check(`Laterne ${def.id}: Schaft exakt 0,25..2,95`,
    near(shaftBox2.min.y - gy, 0.25, 1e-3) && near(shaftBox2.max.y - gy, 2.95, 1e-3));
  const glassBox = worldBox(byName(root, `blacksmith-p63-laterne-${def.id}-leuchtkopf`));
  check(`Laterne ${def.id}: Warmer Laternenkopf exakt 2,95..3,20 (im Kopfband)`,
    near(glassBox.min.y - gy, 2.95, 1e-3) && near(glassBox.max.y - gy, 3.2, 1e-3)
    && byName(root, `blacksmith-p63-laterne-${def.id}-leuchtkopf`).material.color.getHex() === C.lanterns.glassColor);
  const capLanBox = worldBox(byName(root, `blacksmith-p63-laterne-${def.id}-kopfkappe`));
  check(`Laterne ${def.id}: Kopfkappe exakt bis 3,20 (Oberkante 3,20)`,
    near(capLanBox.max.y - gy, 3.2, 1e-3) && capLanBox.min.y - gy >= 3.05);
  const wholeLanBox = worldBox(grp);
  check(`Laterne ${def.id}: Gesamt-AABB exakt Boden..3,20`,
    near(wholeLanBox.min.y, gy, 1e-3) && near(wholeLanBox.max.y - gy, 3.2, 1e-3));
}

/* ---------- Tag/Nacht-Glow & Schmiedefeuer-Flackern ---------- */
check('Regel Glow: 12:00 Tag 0,35 / 22:00 Nacht 2,2',
  blacksmithP63GlowAt(12) === 0.35 && blacksmithP63GlowAt(22) === 2.2);
check('Regel Glow: 18:59 Tag / 19:00 Nacht / 00:00 Nacht / 06:00 Tag',
  blacksmithP63GlowAt(18.99) === 0.35 && blacksmithP63GlowAt(19) === 2.2
  && blacksmithP63GlowAt(0) === 2.2 && blacksmithP63GlowAt(6) === 0.35);
check('Regel Glow: NaN/undefined faellt auf Tag 0,35, 36:00 = 12:00 Tag, -1 = 23:00 Nacht',
  blacksmithP63GlowAt(NaN) === 0.35 && blacksmithP63GlowAt(undefined) === 0.35
  && blacksmithP63GlowAt(36) === 0.35 && blacksmithP63GlowAt(-1) === 2.2);
check('CFG Glow einheitlich: Schild/Laternen je Tag 0,35 / Nacht 2,2',
  C.forge.sign.dayIntensity === 0.35 && C.lanterns.dayIntensity === 0.35
  && C.forge.sign.nightIntensity === 2.2 && C.lanterns.nightIntensity === 2.2);
const root2 = createBlacksmithP63();
const updDay = updateBlacksmithP63(root2, 12, 0);
check('Update Tag (elapsed 0): 1 Schild / 4 Laternen / 5 Feuer-Teile, Glow 0,35',
  updDay.signFaces === 1 && updDay.lanternHeads === 4 && updDay.fireFaces === 5
  && updDay.glowIntensity === 0.35);
check('Update Tag: Feuerpegel exakt 1,515627 (Basis 1,4 + Flackern bei 0 s)',
  near(updDay.fireIntensity, 1.515627, 1e-6) && near(updDay.fireFlicker, 0.115627, 1e-6));
check('Update Tag: Materialien exakt 0,35 (Schild/Laternen), Feuer auf der Liste',
  root2.userData.signMaterials.every((m) => m.emissiveIntensity === 0.35)
  && root2.userData.lanternMaterials.every((m) => m.emissiveIntensity === 0.35)
  && root2.userData.fireMaterials.every((m) => near(m.emissiveIntensity, updDay.fireIntensity, 1e-12)));
const updDay2 = updateBlacksmithP63(root2, 12, 0.5);
check('Feuer-Flackern: elapsed 0,5 s aendert den Pegel (Tagband 1,1..1,7)',
  updDay2.fireIntensity !== updDay.fireIntensity
  && updDay2.fireIntensity >= 1.1 && updDay2.fireIntensity <= 1.7
  && Number.isFinite(updDay2.fireFlicker));
const updNight = updateBlacksmithP63(root2, 22, 0);
check('Update Nacht (elapsed 0): Glow 2,2, Feuer exakt 2,715627 auf allen Listen',
  updNight.glowIntensity === 2.2 && near(updNight.fireIntensity, 2.715627, 1e-6)
  && root2.userData.signMaterials.every((m) => m.emissiveIntensity === 2.2)
  && root2.userData.lanternMaterials.every((m) => m.emissiveIntensity === 2.2)
  && root2.userData.fireMaterials.every((m) => near(m.emissiveIntensity, 2.715627, 1e-6)));
const updNight2 = updateBlacksmithP63(root2, 22, 1.25);
check('Feuer-Flackern Nacht: Pegel bleibt im Band 2,3..2,9 und endlich',
  updNight2.fireIntensity >= 2.3 && updNight2.fireIntensity <= 2.9
  && Number.isFinite(updNight2.fireIntensity) && Number.isFinite(updNight2.fireFlicker));
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateBlacksmithP63(root2, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, Feuer wie bei elapsed 0 und endlich',
  !updNaNThrew && updNaN.glowIntensity === 0.35
  && near(updNaN.fireIntensity, 1.515627, 1e-6)
  && [updNaN.fireIntensity, updNaN.fireFlicker, updNaN.glowIntensity].every(Number.isFinite)
  && root2.userData.fireMaterials.every((m) => Number.isFinite(m.emissiveIntensity))
  && root2.userData.lanternMaterials.every((m) => Number.isFinite(m.emissiveIntensity)));
const updNeg = updateBlacksmithP63(root2, 12, -3);
check('Update negativ elapsed: endlich, Tagband 1,1..1,7 (kein Wurf, kein NaN)',
  Number.isFinite(updNeg.fireIntensity) && updNeg.fireIntensity >= 1.1 && updNeg.fireIntensity <= 1.7);
const updNull = updateBlacksmithP63(null, 22, 0);
check('Update ohne Baum: Zaehler 0, Nacht-Regeln 2,2 und 2,715627 trotzdem zurueckgegeben',
  updNull.signFaces === 0 && updNull.lanternHeads === 0 && updNull.fireFaces === 0
  && updNull.glowIntensity === 2.2 && near(updNull.fireIntensity, 2.715627, 1e-6));
const updUndef = updateBlacksmithP63(undefined, undefined, undefined);
check('Update undefined: NaN-sicher ohne Wurf, Tag 0,35, Feuerregel bei 0 s',
  updUndef.signFaces === 0 && updUndef.glowIntensity === 0.35
  && near(updUndef.fireIntensity, 1.515627, 1e-6));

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
  ['Schmiede', rectOf(L.forge.x, L.forge.z, L.forge.footprint.hw, L.forge.footprint.hd)],
  ['Amboss-Vorplatz', rectOf(L.yard.x, L.yard.z, L.yard.footprint.hw, L.yard.footprint.hd)],
  ['Einfahrtstor', rectOf(L.gate.x, L.gate.z, L.gate.footprint.hw, L.gate.footprint.hd)],
  ['Kohlenbunker', rectOf(L.bunker.x, L.bunker.z, L.bunker.footprint.hw, L.bunker.footprint.hd)],
  ...L.lanterns.map((k) => [`Laterne ${k.id}`, rectOf(k.x, k.z, k.footprint.hw, k.footprint.hd)])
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
  ['Schmiede', L.forge], ['Amboss-Vorplatz', L.yard], ['Einfahrtstor', L.gate], ['Kohlenbunker', L.bunker],
  ...L.lanterns.map((k) => [`Laterne ${k.id}`, k])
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
check('Baeume frei: kein Stamm im Umkreis der P63-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P63-Fussabdruck auf einem Acker',
  rectItems.every(([, r]) => fields.every((f) => rectsDisjoint(r, rectOf(f.x, f.z, f.w / 2, f.d / 2)))));
const lanternPts = lanternPoints();
check('Bestands-Laternen frei: jedes P63-Rechteck >= 1,0 m ab jedem Strassenlaternen-Punkt',
  rectItems.every(([, r]) => lanternPts.every((p) => rectPointDist(r, p.x, p.z) >= 1.0)));
check('Kirche/Schule frei: jedes P63-Rechteck mit Abstand zur Ortskirche und Grundschule',
  rectItems.every(([, r]) => rectPointDist(r, HESEPE_WORLD.churchX, HESEPE_WORLD.churchZ) >= 24
    && rectPointDist(r, HESEPE_WORLD.schoolX, HESEPE_WORLD.schoolZ) >= 25));
check('Kernrechtecke frei: kein P63-Teil in Kern, Campus oder Gewerbe',
  rectItems.every(([, r]) => rectsDisjoint(r, HESEPE_WORLD.coreRect)
    && rectsDisjoint(r, HESEPE_WORLD.campusRect)
    && rectsDisjoint(r, HESEPE_WORLD.gewerbeRect)));

/* ---------- Disjunktheit: Bestands-Pfeiler P19 bis P60 ---------- */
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
  DORFGASSTHOF_HOF_P59_LAYOUT, MILESTONE_P60_LAYOUT, VILLAGE_CHARM_LAYOUT,
  BUS_SHELTER_LAYOUT, COURTYARD_PROP_LAYOUT, CAMPUS_HERO_POLISH_LAYOUT,
  HESEPE_BUS_STOPS, HESEPE_FASTTRAVEL_STOPS
]) collectPointsR(layout, pillarPoints);
check('Pfeiler-Punktinventar P19-P60 gesammelt (> 500 Punkte)', pillarPoints.length > 500);
for (const [label, r] of rectItems) {
  check(`P19-P60 frei: ${label} ausserhalb aller Alt-Pfeiler-Fussradien`,
    pillarPoints.every((p) => rectPointDist(r, p.x, p.z) > p.r));
}
check('P60-Punkte gesondert frei: kein P63-Rechteck in den P60-Fussradien',
  pillarPoints.length > 0 && rectItems.every(([, r]) =>
    [MILESTONE_P60_LAYOUT.pumpmill, MILESTONE_P60_LAYOUT.obelisk, MILESTONE_P60_LAYOUT.shelter, ...MILESTONE_P60_LAYOUT.kandelaber]
      .every((d) => rectPointDist(r, d.x, d.z) > d.footprintR)));
check('P63 intern: alle 8 Haupt-Fussabdruecke paarweise disjunkt',
  rectItems.every(([, a], i, arr) => arr.every(([, b], j) => i >= j || rectsDisjoint(a, b))));

/* ---------- Benutzerdefinierte Hoehenfunktion ---------- */
const flat = createBlacksmithP63(() => 2.5);
flat.updateMatrixWorld(true);
const flatWallBox = worldBox(byName(flat, 'blacksmith-p63-forge-wand-back'));
check('heightAt benutzerdefiniert: Schmiedewand folgt (2,50..5,75)',
  near(flatWallBox.min.y, 2.5, 1e-3) && near(flatWallBox.max.y, 5.75, 1e-3));
const flatCapFlatBox = worldBox(byName(flat, 'blacksmith-p63-forge-schornsteinkappe'));
check('heightAt benutzerdefiniert: Schornsteinspitze folgt (Oberkante 8,10)',
  near(flatCapFlatBox.max.y, 8.1, 1e-3));
const flatFireBox = worldBox(byName(flat, 'blacksmith-p63-forge-feuer-glut'));
check('heightAt benutzerdefiniert: Glut folgt (3,35..3,95)',
  near(flatFireBox.min.y, 3.35, 1e-3) && near(flatFireBox.max.y, 3.95, 1e-3));
const flatAnvilBox = worldBox(byName(flat, 'blacksmith-p63-amboss-platte'));
check('heightAt benutzerdefiniert: Amboss folgt (Oberkante 3,45)',
  near(flatAnvilBox.max.y, 3.45, 1e-3));
const flatLanBox = worldBox(byName(flat, 'blacksmith-p63-laterne-schmiede-laterne-2-kopfkappe'));
check('heightAt benutzerdefiniert: Laternenkappe folgt (Oberkante 5,70)',
  near(flatLanBox.max.y, 5.7, 1e-3));
const fallback = createBlacksmithP63(null);
check('heightAt null faellt auf groundHeightAt zurueck',
  near(byName(fallback, 'alte-schmiede-p63').position.y, groundHeightAt(120, 56)));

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
check('counts.blacksmithP63 === 1 / blacksmithForgesP63 === 1 / forgeFiresP63 === 1 / smithSignsP63 === 1',
  world.counts.blacksmithP63 === 1 && world.counts.blacksmithForgesP63 === 1
  && world.counts.forgeFiresP63 === 1 && world.counts.smithSignsP63 === 1);
check('counts.anvilStationsP63 === 1 / quenchTroughsP63 === 1 / toolStandsP63 === 1 / canopyPostsP63 === 4',
  world.counts.anvilStationsP63 === 1 && world.counts.quenchTroughsP63 === 1
  && world.counts.toolStandsP63 === 1 && world.counts.canopyPostsP63 === 4);
check('counts.gatePillarsP63 === 2 / gateWingsP63 === 2 / coalBunkersP63 === 1 / smithLanternsP63 === 4',
  world.counts.gatePillarsP63 === 2 && world.counts.gateWingsP63 === 2
  && world.counts.coalBunkersP63 === 1 && world.counts.smithLanternsP63 === 4);
check('Return-Objekt: blacksmithP63 ist die gebaute Gruppe',
  !!world.blacksmithP63 && world.blacksmithP63.name === 'hesepe-blacksmith-p63');
check('Weltgruppe enthaelt die P63-Gruppe als Kind',
  world.group.children.includes(world.blacksmithP63));
check('Weltgruppe: P63 ohne PointLights',
  findAll(world.blacksmithP63, (o) => o.isPointLight === true).length === 0);
check('Hindernis-Kreise: Schmiede, Vorplatz-Pfosten, Amboss, Trog und Torpfeiler registriert',
  obstacles.some((o) => dist(o.x, o.z, 120, 56) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 117.1, 63.3) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 118.4, 62.2) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 121.3, 62.4) < 0.01)
  && obstacles.some((o) => dist(o.x, o.z, 117.9, 67) < 0.01));
check('Bulli-Blocker: Schmiede, Vorplatz-Pfosten, Torpfeiler, Bunker und Laternen registriert',
  blockers.some((o) => dist(o.x, o.z, 120, 56) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 122.9, 63.3) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 122.1, 67) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 127, 61.8) < 0.01)
  && blockers.some((o) => dist(o.x, o.z, 126, 54) < 0.01));
world.tick(0.016, { hour: 12, elapsed: 0 });
check('Tick Tag: Schild/Laternen 0,35, Feuer 1,515627 (elapsed 0)',
  world.blacksmithP63.userData.signMaterials.every((m) => near(m.emissiveIntensity, 0.35))
  && world.blacksmithP63.userData.lanternMaterials.every((m) => near(m.emissiveIntensity, 0.35))
  && world.blacksmithP63.userData.fireMaterials.every((m) => near(m.emissiveIntensity, 1.515627, 1e-6)));
world.tick(0, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: Schild/Laternen 2,2, Feuer im Nachtband 2,3..2,9',
  world.blacksmithP63.userData.signMaterials.every((m) => near(m.emissiveIntensity, 2.2))
  && world.blacksmithP63.userData.lanternMaterials.every((m) => near(m.emissiveIntensity, 2.2))
  && world.blacksmithP63.userData.fireMaterials.every((m) => m.emissiveIntensity >= 2.3 && m.emissiveIntensity <= 2.9));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf, Materialien bleiben endlich',
  tickNaNOk
  && world.blacksmithP63.userData.fireMaterials.every((m) => Number.isFinite(m.emissiveIntensity))
  && world.blacksmithP63.userData.lanternMaterials.every((m) => Number.isFinite(m.emissiveIntensity))
  && world.blacksmithP63.userData.signMaterials.every((m) => Number.isFinite(m.emissiveIntensity)));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p63Start = src.indexOf('Grafik-Detail Pfeiler 63');
const p63Next = src.indexOf('Grafik-Detail Pfeiler', p63Start + 1);
const p63Build = src.indexOf('export function buildHesepeWorld');
const p63EndCandidates = [p63Next, p63Build].filter((idx) => idx > p63Start);
const p63End = p63EndCandidates.length > 0 ? Math.min(...p63EndCandidates) : -1;
const p63Section = p63Start >= 0 && p63End > p63Start ? src.slice(p63Start, p63End) : '';
check('Quelle: P63-Abschnitt gefunden', p63Section.length > 8000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P63-Abschnitt',
  !p63Section.includes(badMark1) && !p63Section.includes(badMark2));
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P63-Exporte im Quelltext vorhanden',
  /export const BLACKSMITH_P63_CFG/.test(src)
  && /export const BLACKSMITH_P63_LAYOUT/.test(src)
  && /export function createBlacksmithP63\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateBlacksmithP63\(p63, hour, elapsed\)/.test(src)
  && /export function blacksmithP63GlowAt\(hour\)/.test(src));
const p63ReturnLines = src.split('\n').map((line) => line.trim());
const p63PredIdx = p63ReturnLines.indexOf('milestoneP60,');
const p63OwnIdx = p63ReturnLines.indexOf('blacksmithP63,');
check('Quelle: Tick-Einbindung und Return-Einbindung vorhanden',
  src.includes('updateBlacksmithP63(blacksmithP63, ctx.hour, elapsed)')
  && p63PredIdx >= 0 && p63OwnIdx > p63PredIdx
  && p63ReturnLines.filter((line) => line === 'blacksmithP63,').length === 1);
check('Quelle: Bau-Einbindung und counts-Einbindung vorhanden',
  src.includes('createBlacksmithP63(groundHeightAt)')
  && src.includes('blacksmithP63: 1,')
  && src.includes('smithLanternsP63: BLACKSMITH_P63_LAYOUT.lanterns.length'));

console.log(`\nErgebnis P63: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;

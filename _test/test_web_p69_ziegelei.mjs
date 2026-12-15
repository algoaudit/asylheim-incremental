/* Web-Grafik-Pfeiler 69: Ziegelei exakt nach
   gta_ps2_gfx_ziegelei_p69.h (46 Boxen) in src/hesepe_world.js.
   Geprueft werden: alle 46 Boxen mit echten Massen, Farben und
   Glow aus der PS2-Tabelle (Web-Abbildung wx = PS2-x - 46,
   wz = 6 - PS2-y gegenueber der PS2-Mitte (150,-250)), exakte
   Terrain-Anbindung ueber heightAt (Standard und geneigte
   Testflaeche), Gruppen-/Boxen-Zaehler, Tick-Verhalten der
   Hofleuchten (Tag 0,35 / Nacht 2,2, Puls, Ausbau-Faelle),
   0 PointLights in der P69-Gruppe und in ihrem Quellblock,
   Abstand zu Fahrbahnen/Gleis/Hallen-Ausschluss aus den
   exportierten Real-Daten sowie die Einbindung in
   buildHesepeWorld (Zaehler-Schluessel und Hindernis-Punkte
   der Ziegelei selbst). Bewusst ohne feste Nachbar-Zaehler:
   Gesamt-Statistiken anderer Pfeiler werden nicht geprueft,
   nur P69-eigene Zaehler und Punktmengen. */
import { readFileSync } from 'node:fs';
import {
  HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS, ZIEGELEI_P69_CFG,
  ZIEGELEI_P69_LAYOUT, buildHesepeWorld, createZiegeleiP69,
  groundHeightAt, updateZiegeleiP69, ziegeleiP69GlowAt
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
const wp = (o) => { const v = new o.position.constructor(); o.getWorldPosition(v); return v; };
const close = (a, b, eps = 1e-6) => Math.abs(a - b) <= eps;

/* ---------- PS2-Tabelle als unabhaengiger Massstab ----------
   [Mesh-Suffix, PS2-x, PS2-y, cz, hx, hy, hz, r, g, b, glow] */
const P69_TABLE = [
  ['ofenhalle-nordwand', 138, -237.2, 2.1, 8.0, 0.2, 2.1, 158, 88, 68, 0],
  ['ofenhalle-westwand', 130.2, -242.1, 2.1, 0.2, 4.7, 2.1, 158, 88, 68, 0],
  ['ofenhalle-ostwand', 145.8, -242.1, 2.1, 0.2, 4.7, 2.1, 162, 92, 70, 0],
  ['ofenhalle-pfeiler-west', 131.5, -247.0, 2.1, 1.5, 0.2, 2.1, 150, 82, 62, 0],
  ['ofenhalle-pfeiler-ost', 144.5, -247.0, 2.1, 1.5, 0.2, 2.1, 150, 82, 62, 0],
  ['ofenhalle-traufe', 138, -242, 4.7, 8.6, 5.6, 0.5, 72, 74, 82, 0],
  ['ofenhalle-giebel', 138, -242, 5.85, 4.0, 2.8, 0.65, 82, 84, 92, 0],
  ['schornstein-stufe-a', 149, -240, 2.0, 1.5, 1.5, 2.0, 166, 94, 72, 0],
  ['schornstein-stufe-b', 149, -240, 6.0, 1.25, 1.25, 2.0, 160, 90, 70, 0],
  ['schornstein-stufe-c', 149, -240, 9.7, 1.0, 1.0, 1.7, 154, 86, 66, 0],
  ['schornstein-kopfring', 149, -240, 11.7, 1.18, 1.18, 0.3, 120, 112, 104, 0],
  ['stapel-a-basis', 136, -252, 0.525, 2.3, 1.45, 0.525, 172, 96, 64, 0],
  ['stapel-a-oberstufe', 136, -252, 1.35, 1.8, 1.05, 0.3, 184, 106, 72, 0],
  ['stapel-b-basis', 144, -253.5, 0.525, 2.3, 1.45, 0.525, 166, 90, 60, 0],
  ['stapel-b-oberstufe', 144, -253.5, 1.35, 1.8, 1.05, 0.3, 178, 100, 68, 0],
  ['stapel-c-basis', 152, -252, 0.525, 2.3, 1.45, 0.525, 176, 102, 70, 0],
  ['stapel-c-oberstufe', 152, -252, 1.35, 1.8, 1.05, 0.3, 186, 110, 76, 0],
  ['tongrube-flaeche', 163, -259, 0.09, 6.0, 3.5, 0.09, 214, 198, 162, 0],
  ['tongrube-wall-nord', 163, -255.2, 0.325, 6.6, 0.3, 0.325, 150, 124, 88, 0],
  ['tongrube-wall-sued', 163, -262.8, 0.325, 6.6, 0.3, 0.325, 150, 124, 88, 0],
  ['tongrube-wall-west', 156.7, -259, 0.325, 0.3, 3.5, 0.325, 144, 118, 82, 0],
  ['tongrube-wall-ost', 169.3, -259, 0.325, 0.3, 3.5, 0.325, 144, 118, 82, 0],
  ['gestell-a-pfosten-west', 154.2, -239, 1.15, 0.09, 0.09, 1.15, 128, 102, 70, 0],
  ['gestell-a-pfosten-ost', 159.8, -239, 1.15, 0.09, 0.09, 1.15, 128, 102, 70, 0],
  ['gestell-a-lattenrost', 157, -239, 1.225, 2.71, 0.55, 0.075, 168, 138, 96, 0],
  ['gestell-b-pfosten-west', 154.2, -243.5, 1.15, 0.09, 0.09, 1.15, 128, 102, 70, 0],
  ['gestell-b-pfosten-ost', 159.8, -243.5, 1.15, 0.09, 0.09, 1.15, 128, 102, 70, 0],
  ['gestell-b-lattenrost', 157, -243.5, 1.225, 2.71, 0.55, 0.075, 168, 138, 96, 0],
  ['schiene-nord', 144.5, -255.65, 0.18, 11.5, 0.09, 0.06, 96, 98, 104, 0],
  ['schiene-sued', 144.5, -256.35, 0.18, 11.5, 0.09, 0.06, 96, 98, 104, 0],
  ['kippwagen-wanne', 139, -256, 0.425, 1.6, 0.85, 0.175, 88, 90, 96, 0],
  ['kippwagen-wand-nord', 139, -255.19, 0.825, 1.6, 0.08, 0.225, 104, 62, 44, 0],
  ['kippwagen-wand-sued', 139, -256.81, 0.825, 1.6, 0.08, 0.225, 104, 62, 44, 0],
  ['buerohuette-koerper', 166, -241, 1.3, 2.6, 1.9, 1.3, 176, 150, 112, 0],
  ['buerohuette-dach', 166, -241, 2.825, 2.9, 2.2, 0.225, 78, 80, 88, 0],
  ['buerohuette-tuer', 166, -242.95, 1.15, 0.5, 0.05, 0.9, 52, 74, 58, 0],
  ['zaun-nord', 150, -235.1, 0.8, 21.9, 0.06, 0.8, 104, 112, 118, 0],
  ['zaun-sued-west', 141.05, -264.9, 0.8, 12.95, 0.06, 0.8, 104, 112, 118, 0],
  ['zaun-sued-ost', 164.45, -264.9, 0.8, 7.45, 0.06, 0.8, 104, 112, 118, 0],
  ['zaun-ost', 171.9, -250, 0.8, 0.06, 14.84, 0.8, 104, 112, 118, 0],
  ['zaun-west', 128.1, -250, 0.8, 0.06, 14.84, 0.8, 104, 112, 118, 0],
  ['tor', 155.5, -264.9, 0.8, 1.5, 0.06, 0.8, 62, 96, 150, 0],
  ['hoflampe-1-mast', 131, -262, 1.7, 0.07, 0.07, 1.7, 96, 100, 106, 0],
  ['hoflampe-1-kopf', 131, -262, 3.51, 0.24, 0.24, 0.11, 255, 238, 200, 1],
  ['hoflampe-2-mast', 155, -263.5, 1.7, 0.07, 0.07, 1.7, 96, 100, 106, 0],
  ['hoflampe-2-kopf', 155, -263.5, 3.51, 0.24, 0.24, 0.11, 255, 238, 200, 1]
];
const webX = (ps2x) => ps2x - 46;
const webZ = (ps2y) => 6 - ps2y;

/* ---------- CFG & Layout ---------- */
check('PS2-Massstab hat genau 46 Zeilen', P69_TABLE.length === 46);
check('CFG: Schornstein-Spitze 12,00 m', ZIEGELEI_P69_CFG.chimney.topY === 12);
check('CFG: Ofenhalle Waende 4,20 m / Giebel 6,50 m',
  ZIEGELEI_P69_CFG.kilnHall.wallH === 4.2 && ZIEGELEI_P69_CFG.kilnHall.topY === 6.5);
check('CFG: Leuchten Tag 0,35 / Nacht 2,2 / Puls 0,15',
  ZIEGELEI_P69_CFG.lamps.dayIntensity === 0.35
  && ZIEGELEI_P69_CFG.lamps.nightIntensity === 2.2
  && ZIEGELEI_P69_CFG.lamps.pulseAmp === 0.15);
check('LAYOUT: 3 Stapel, 2 Gestelle, 2 Leuchten',
  ZIEGELEI_P69_LAYOUT.stacks.length === 3
  && ZIEGELEI_P69_LAYOUT.dryingRacks.length === 2
  && ZIEGELEI_P69_LAYOUT.lamps.length === 2);
check('LAYOUT: site bei (104, 256)', ZIEGELEI_P69_LAYOUT.site.x === 104 && ZIEGELEI_P69_LAYOUT.site.z === 256);

/* ---------- Gruppe, Zaehler, Lichter ---------- */
const root = createZiegeleiP69();
check('Gruppenname ist hesepe-ziegelei-p69', root.name === 'hesepe-ziegelei-p69');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('13 Untergruppen', root.children.length === 13);
check('userData.groupCount ist 13', root.userData.groupCount === 13);
check('userData.boxCount ist 46', root.userData.boxCount === 46);
check('genau 46 Meshes im Baum', findAll(root, (o) => o.isMesh === true).length === 46);
check('alle Meshes isDynamicEffect',
  findAll(root, (o) => o.isMesh === true).every((o) => o.userData.isDynamicEffect === true));
check('0 Lichter im Baum (keine PointLights)',
  findAll(root, (o) => o.isLight === true).length === 0
  && findAll(root, (o) => o.isPointLight === true).length === 0);
check('genau 2 Glow-Koepfe', findAll(root, (o) => o.userData.isZiegeleiP69Glow === true).length === 2);
check('userData-Zaehler der Teile',
  root.userData.kilnHallCount === 1 && root.userData.chimneyCount === 1
  && root.userData.brickStackCount === 3 && root.userData.clayPitCount === 1
  && root.userData.dryingRackCount === 2 && root.userData.narrowTrackCount === 1
  && root.userData.wagonCount === 1 && root.userData.officeHutCount === 1
  && root.userData.fenceCount === 1 && root.userData.gateCount === 1
  && root.userData.yardLampCount === 2);

/* ---------- Echte Masse: jede PS2-Box im Weltbaum ---------- */
root.updateMatrixWorld(true);
for (const row of P69_TABLE) {
  const [suffix, px, py, cz, hx, hy, hz, r, g, b, glow] = row;
  const m = byName(root, `ziegelei-p69-${suffix}`);
  const okMesh = !!m && m.isMesh === true
    && close(m.geometry.parameters.width, hx * 2)
    && close(m.geometry.parameters.height, hz * 2)
    && close(m.geometry.parameters.depth, hy * 2)
    && m.material.color.getHex() === ((r << 16) | (g << 8) | b)
    && ((m.userData.isZiegeleiP69Glow === true) === (glow === 1));
  check(`Box ${suffix}: Masse/Farbe/Glow der PS2-Tabelle`, okMesh);
  if (!m) continue;
  const p = wp(m);
  const wx = webX(px);
  const wz = webZ(py);
  const gy = groundHeightAt(wx, wz);
  check(`Box ${suffix}: Weltmitte == Tabelle (x/z/hoehe)`,
    close(p.x, wx) && close(p.z, wz) && close(p.y, gy + cz));
}

/* ---------- Untergruppen auf dem Terrain ---------- */
const subDefs = [
  ['ziegelei-ofenhalle-p69', ZIEGELEI_P69_LAYOUT.kilnHall, 6.5],
  ['ziegelei-schornstein-p69', ZIEGELEI_P69_LAYOUT.chimney, 12.0],
  ['ziegelei-tongrube-p69', ZIEGELEI_P69_LAYOUT.clayPit, 0.65],
  ['ziegelei-buerohuette-p69', ZIEGELEI_P69_LAYOUT.officeHut, 3.05]
];
for (const [name, def, top] of subDefs) {
  const g = byName(root, name);
  const gy = groundHeightAt(def.x, def.z);
  check(`${name}: vorhanden, groundY exakt`, !!g && g.userData.groundY === gy);
  check(`${name}: userData x/z/id == Layout`,
    !!g && g.userData.x === def.x && g.userData.z === def.z && g.userData.id === def.id);
  check(`${name}: topY == groundY + ${top}`, !!g && g.userData.topY === gy + top);
}
check('Schornstein erreicht 12,00 m ueber Terrain',
  byName(root, 'ziegelei-schornstein-p69').userData.topY
  === groundHeightAt(103, 246) + 12);

/* Geneigte Testflaeche: jede Box folgt heightAt(Boxmitte). */
const slope = (x, z) => x * 0.01 + z * 0.005;
const rootSlope = createZiegeleiP69(slope);
rootSlope.updateMatrixWorld(true);
let slopeOk = true;
for (const row of P69_TABLE) {
  const [suffix, px, py, cz] = row;
  const m = byName(rootSlope, `ziegelei-p69-${suffix}`);
  if (!m) { slopeOk = false; break; }
  const p = wp(m);
  if (!(close(p.y, slope(webX(px), webZ(py)) + cz) && close(p.x, webX(px)) && close(p.z, webZ(py)))) {
    slopeOk = false;
  }
}
check('geneigtes Terrain: alle 46 Boxen exakt auf heightAt', slopeOk);
check('geneigtes Terrain: siteGroundY == slope(104,256)',
  rootSlope.userData.siteGroundY === slope(104, 256));

/* ---------- Abstände aus den Real-Daten (keine Nachbarn) ---------- */
const allDefs = [
  ZIEGELEI_P69_LAYOUT.site, ZIEGELEI_P69_LAYOUT.kilnHall, ZIEGELEI_P69_LAYOUT.chimney,
  ...ZIEGELEI_P69_LAYOUT.stacks, ZIEGELEI_P69_LAYOUT.clayPit,
  ...ZIEGELEI_P69_LAYOUT.dryingRacks, ZIEGELEI_P69_LAYOUT.narrowTrack,
  ZIEGELEI_P69_LAYOUT.officeHut, ...ZIEGELEI_P69_LAYOUT.lamps
];
let roadOk = true;
let distOk = true;
let railOk = true;
for (const def of allDefs) {
  let best = Infinity;
  for (const r of HESEPE_ROADS) best = Math.min(best, distToSegment(def.x, def.z, r.x0, r.z0, r.x1, r.z1) - (r.width || 7) / 2);
  for (const r of RESIDENTIAL_STREETS) best = Math.min(best, distToSegment(def.x, def.z, r.x0, r.z0, r.x1, r.z1) - 3.5);
  if (!(best >= ZIEGELEI_P69_CFG.clearance.minRoadClearM)) roadOk = false;
  let centerBest = Infinity;
  for (const r of HESEPE_ROADS) centerBest = Math.min(centerBest, distToSegment(def.x, def.z, r.x0, r.z0, r.x1, r.z1));
  for (const r of RESIDENTIAL_STREETS) centerBest = Math.min(centerBest, distToSegment(def.x, def.z, r.x0, r.z0, r.x1, r.z1));
  if (Math.abs(centerBest - def.roadDistM) > 1.5) distOk = false;
  const railEdge = Math.abs(def.x - HESEPE_WORLD.railX) - def.footprint.hw;
  if (!(railEdge >= 5.5)) railOk = false;
  if (Math.abs(Math.abs(def.x - HESEPE_WORLD.railX) - def.trackDistM) > 1.5) distOk = false;
}
check('alle Punkte >= 4,5 m (Kante) ab jeder Fahrbahnmitte', roadOk);
check('gespeicherte roadDistM/trackDistM stimmen mit Real-Daten (<=1,5 m)', distOk);
check('alle Punkte >= 5,5 m (Kante) ab der Gleisachse x=360', railOk);
{
  const s = ZIEGELEI_P69_LAYOUT.site;
  const hallFree = s.x - s.footprint.hw > 45 || s.x + s.footprint.hw < -45
    || s.z - s.footprint.hd > 45 || s.z + s.footprint.hd < -45;
  check('Anlage ausserhalb der Hallen-Ausschlusszone [-45,45]^2', hallFree);
}

/* ---------- Glow-Regel und Tick ---------- */
check('Glow 12:00 = 0,35 (Tag)', ziegeleiP69GlowAt(12) === 0.35);
check('Glow 18:59 = 0,35', ziegeleiP69GlowAt(18.99) === 0.35);
check('Glow 19:00 = 2,2 (Abend)', ziegeleiP69GlowAt(19) === 2.2);
check('Glow 05:59 = 2,2 (Nacht)', ziegeleiP69GlowAt(5.99) === 2.2);
check('Glow 06:00 = 0,35', ziegeleiP69GlowAt(6) === 0.35);
check('Glow NaN/undefined = 0,35 (Tag-Ausfall)', ziegeleiP69GlowAt(NaN) === 0.35 && ziegeleiP69GlowAt(undefined) === 0.35);

const tickRoot = createZiegeleiP69();
let res = updateZiegeleiP69(tickRoot, 0.016, 12, 0);
check('update Tag: glowFaces 2, Intensitaet 0,35', res.glowFaces === 2 && res.glowIntensity === 0.35);
check('update Tag: Koepfe auf 0,35 gestellt',
  tickRoot.userData.lampMaterials.every((m) => m.emissiveIntensity === 0.35));
res = updateZiegeleiP69(tickRoot, 0.016, 20, 0);
check('update Nacht: Intensitaet 2,2', res.glowIntensity === 2.2 && res.baseIntensity === 2.2);
check('update Nacht: Koepfe auf 2,2 gestellt',
  tickRoot.userData.lampMaterials.every((m) => m.emissiveIntensity === 2.2));
res = updateZiegeleiP69(tickRoot, 0.016, 12, Math.PI / (2 * 2.1));
check('update Puls: elapsed=pi/4.2 -> +0,15 auf 0,5', close(res.pulse, 0.15, 1e-9) && close(res.glowIntensity, 0.5, 1e-9));
res = updateZiegeleiP69(null, 0.016, 12, 0);
check('update ohne Baum: Zaehler 0, Regeln intakt', res.glowFaces === 0 && res.glowIntensity === 0.35);
res = updateZiegeleiP69(tickRoot, 0.016, NaN, NaN);
check('update nicht-finit: Tag ohne Puls', res.baseIntensity === 0.35 && res.pulse === 0);

/* ---------- Quell-Hygiene: keine neuen PointLights im P69-Block ---------- */
{
  const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
  const a = src.indexOf('export const ZIEGELEI_P69_CFG');
  const b = src.indexOf('export function buildHesepeWorld');
  const segment = a >= 0 && b > a ? src.slice(a, b) : '';
  check('P69-Quellblock vorhanden', segment.length > 1000);
  check('kein THREE.PointLight im P69-Quellblock', !/new THREE\.PointLight/.test(segment));
  check('kein THREE.SpotLight im P69-Quellblock', !/new THREE\.SpotLight/.test(segment));
}

/* ---------- Einbindung in buildHesepeWorld ---------- */
const obstacles = [];
const blockers = [];
const world = buildHesepeWorld({
  addObstacle: (x, z, r) => obstacles.push({ x, z, r }),
  addBulliBlocker: (x, z, r) => blockers.push({ x, z, r })
});
check('world.ziegeleiP69 vorhanden', !!world.ziegeleiP69 && world.ziegeleiP69.name === 'hesepe-ziegelei-p69');
let inGroup = false;
world.group.traverse((o) => { if (o === world.ziegeleiP69) inGroup = true; });
check('Ziegelei in der Weltgruppe', inGroup);
check('0 PointLights in der eingebauten Ziegelei',
  findAll(world.ziegeleiP69, (o) => o.isPointLight === true).length === 0);
check('counts: eigene P69-Schluessel',
  world.counts.ziegeleiP69 === 1 && world.counts.kilnHallsP69 === 1
  && world.counts.chimneysP69 === 1 && world.counts.brickStacksP69 === 3
  && world.counts.clayPitsP69 === 1 && world.counts.dryingRacksP69 === 2
  && world.counts.narrowTracksP69 === 1 && world.counts.wagonsP69 === 1
  && world.counts.officeHutsP69 === 1 && world.counts.fencesP69 === 1
  && world.counts.gatesP69 === 1 && world.counts.yardLampsP69 === 2);
{
  const has = (list, x, z) => list.some((o) => o.x === x && o.z === z);
  check('Hindernisse: Halle/Schornstein/Huette/Leuchten als Punkte enthalten',
    has(obstacles, 92, 248) && has(obstacles, 103, 246)
    && has(obstacles, 120, 247) && has(obstacles, 85, 268) && has(obstacles, 109, 269.5));
  check('Bulli-Blocker: Halle/Schornstein/Huette enthalten',
    has(blockers, 92, 248) && has(blockers, 103, 246) && has(blockers, 120, 247));
}
world.tick(0.016, { hour: 12 });
check('Welt-Tick 12:00 -> Leuchtenkoepfe 0,35',
  world.ziegeleiP69.userData.lampMaterials.every((m) => m.emissiveIntensity === 0.35));
world.tick(0.016, { hour: 20 });
check('Welt-Tick 20:00 -> Leuchtenkoepfe 2,2',
  world.ziegeleiP69.userData.lampMaterials.every((m) => m.emissiveIntensity === 2.2));

console.log(`\n${passed} passed, ${failed} failed`);
if (failed > 0) process.exitCode = 1;

/* Task 130 — Web 3D Grafik-Detail Pfeiler 13: sichtbare
   3D-Upgrade-Anbauteile am Heim-Bulli (Dachgepaecktraeger,
   Vorratskisten, Chrom-Bullbar, Twin-Auspuff, Zusatz-Reservetank,
   blinkender Amber-Dach-Warnbalken). Rein lokal, ohne DOM.
   Erwartung: 0 neue PointLights, statisches Welt-Budget
   unveraendert (353/27/3985), Bulli-Masse aus main.js
   (1,9 x 4,25 m, Front +Z, Dachoberkante y 2,14). */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  BULLI_UPGRADE_CFG as CFG, BULLI_UPGRADE_PARTS as PARTS,
  bulliUpgradeVisibility as visOf, createBulliUpgradeParts, syncBulliUpgradeParts,
  buildHesepeWorld
} from '../src/hesepe_world.js';

const results = [];
function check(name, ok, detail) { results.push({ name, ok: !!ok, detail: detail || '' }); }
const approx = (a, b, eps = 0.011) => Math.abs(a - b) <= eps;
const ids = PARTS.map((p) => p.id);
const V = (levels, cargo, contract) => visOf(levels, cargo, contract);

/* --- Konfiguration: genau 8 Anbauteile --- */
check('CFG: genau 8 Anbauteile mit eindeutigen IDs',
  PARTS.length === 8 && new Set(ids).size === 8, ids.join(','));
check('CFG: Part-IDs sind roofRack/supplyCrateA/supplyCrateB/bullbar/twinExhaust/sideTank/amberBeaconLeft/amberBeaconRight',
  ids.join('|') === 'roofRack|supplyCrateA|supplyCrateB|bullbar|twinExhaust|sideTank|amberBeaconLeft|amberBeaconRight');
check('CFG: Bulli-Masse und Amber-Farbe aus Vorgabe (1,9 x 4,25, Dach 2,14, #ffb022)',
  CFG.bulliWidth === 1.9 && CFG.bulliLength === 4.25 && approx(CFG.roofTopY, 2.14) && CFG.amberColor === 0xffb022);
check('CFG: Blinkperioden 0,45 s stehend / 0,3 s fahrend, Intensitaeten ein/aus',
  CFG.blinkPeriodSec === 0.45 && CFG.blinkPeriodDrivingSec === 0.3 && CFG.amberOnIntensity > CFG.amberOffIntensity && CFG.amberOffIntensity > 0);

/* --- Reine Sichtbarkeit: Stufe 0 blendet alles aus --- */
{
  const v = V({ motor: 0, tank: 0, cargo: 0 }, 0, false);
  check('VIS Lv0/0/0 ohne Auftrag/Cargo: alle 8 Anbauteile ausgeblendet',
    ids.every((id) => v[id] === false) && Object.keys(v).length === 8, JSON.stringify(v));
}
check('VIS: leere/null/undefined-Levels = Stufe 0 (alles aus)',
  ids.every((id) => V(null, 0, false)[id] === false) && ids.every((id) => V(undefined, undefined, undefined)[id] === false));

/* --- Cargo: Dachgepaecktraeger + Vorratskisten --- */
{
  const v = V({ cargo: 1 }, 0, false);
  check('CARGO Lv1: Dachgepaecktraeger + Kiste A sichtbar, Kiste B noch nicht',
    v.roofRack && v.supplyCrateA && !v.supplyCrateB);
  const v2 = V({ cargo: 2 }, 0, false);
  check('CARGO Lv2: auch Kiste B sichtbar', v2.roofRack && v2.supplyCrateA && v2.supplyCrateB);
  check('CARGO Lv0 mit 1 geladener Kiste: Traeger + Kiste A sichtbar, B nicht',
    (() => { const x = V({ cargo: 0 }, 1, false); return x.roofRack && x.supplyCrateA && !x.supplyCrateB; })());
  check('CARGO Lv0 mit 3 geladenen Kisten: Traeger + beide Kisten sichtbar',
    (() => { const x = V({ cargo: 0 }, 3, false); return x.roofRack && x.supplyCrateA && x.supplyCrateB; })());
  check('CARGO: Cargo-Zaehler 2,7 wird abgerundet gewertet (Kiste B an)',
    V({ cargo: 0 }, 2.7, false).supplyCrateB === true);
}

/* --- Motor: Bullbar + Twin-Auspuff, Warnbalken ab Stufe 2 --- */
{
  const v1 = V({ motor: 1 }, 0, false);
  check('MOTOR Lv1: Chrom-Bullbar + Twin-Auspuff sichtbar, Warnbalken noch aus',
    v1.bullbar && v1.twinExhaust && !v1.amberBeaconLeft && !v1.sideTank);
  const v2 = V({ motor: 2 }, 0, false);
  check('MOTOR Lv2: Amber-Warnbalken links+rechts sichtbar', v2.amberBeaconLeft && v2.amberBeaconRight);
  check('MOTOR: Alias turbo/bulliTurboLv wird als motor gelesen',
    V({ turbo: 1 }, 0, false).bullbar && V({ bulliTurboLv: 2 }, 0, false).amberBeaconRight);
}

/* --- Tank: Zusatz-Reservetank, Warnbalken ab Stufe 2 --- */
{
  const v1 = V({ tank: 1 }, 0, false);
  check('TANK Lv1: Zusatz-Reservetank sichtbar, Warnbalken noch aus',
    v1.sideTank && !v1.amberBeaconLeft && !v1.bullbar);
  check('TANK Lv2: Amber-Warnbalken sichtbar', V({ tank: 2 }, 0, false).amberBeaconLeft);
  check('TANK: Alias bulliTankLv wird als tank gelesen', V({ bulliTankLv: 1 }, 0, false).sideTank);
}

/* --- Aktiver Auftrag schaltet den Warnbalken immer an --- */
{
  const v = V({ motor: 0, tank: 0, cargo: 0 }, 0, true);
  check('AUFTRAG aktiv bei Lv0/0/0: Warnbalken an, alle anderen Teile aus',
    v.amberBeaconLeft && v.amberBeaconRight && !v.roofRack && !v.bullbar && !v.sideTank && !v.twinExhaust);
  check('AUFTRAG inaktiv (0/null): Warnbalken bei Lv0 aus',
    !V({}, 0, 0).amberBeaconLeft && !V({}, 0, null).amberBeaconLeft);
}

/* --- NaN-Schutz und Klemmung der reinen Logik --- */
check('NAN: NaN-Levels/Cargo fallen auf Stufe 0 zurueck (alles aus)',
  ids.every((id) => V({ motor: NaN, tank: NaN, cargo: NaN }, NaN, false)[id] === false));
check('NAN: Text-/Infinity-Werte fallen auf Stufe 0 zurueck',
  ids.every((id) => V({ motor: 'turbo', tank: Infinity, cargo: undefined }, 'x', false)[id] === false));
check('CLAMP: Stufe 99 wird auf 3 geklemmt (Bullbar + Warnbalken an)',
  (() => { const v = V({ motor: 99 }, 0, false); return v.bullbar && v.amberBeaconLeft; })());
check('CLAMP: negative Stufen werden auf 0 geklemmt (alles aus)',
  ids.every((id) => V({ motor: -2, tank: -1, cargo: -5 }, -3, false)[id] === false));
check('CLAMP: Bruchstufe 1,9 wird auf 1 abgerundet (Bullbar an, Warnbalken aus)',
  (() => { const v = V({ motor: 1.9 }, 0, false); return v.bullbar && !v.amberBeaconLeft; })());

/* --- 3D-Gruppe: Struktur, isDynamicEffect, 0 Lichter --- */
const parts = createBulliUpgradeParts();
check('3D: Gruppe heisst bulli-upgrade-parts und ist isDynamicEffect',
  parts.name === 'bulli-upgrade-parts' && parts.userData.isDynamicEffect === true);
check('3D: userData.parts enthaelt alle 8 Teile, partCount = 8',
  parts.userData.partCount === 8 && ids.every((id) => !!parts.userData.parts[id]));
check('3D: alle 8 Teilgruppen tragen isDynamicEffect + partId und starten unsichtbar',
  ids.every((id) => { const g = parts.userData.parts[id]; return g.userData.isDynamicEffect === true && g.userData.partId === id && g.visible === false; }));
{
  let meshes = 0; let dynMeshes = 0; let pointLights = 0; let anyLight = 0;
  parts.traverse((o) => {
    if (o.isMesh) { meshes++; if (o.userData.isDynamicEffect === true) dynMeshes++; }
    if (o.isPointLight) pointLights++;
    if (o.isLight) anyLight++;
  });
  check('3D: jedes Mesh traegt isDynamicEffect (Budget-neutral)', meshes > 20 && dynMeshes === meshes, `meshes=${meshes}/${dynMeshes}`);
  check('3D: 0 neue PointLights und 0 Lichter ueberhaupt in den Anbauteilen', pointLights === 0 && anyLight === 0);
}
function boxOf(name) {
  const o = parts.getObjectByName(name);
  if (!o) return null;
  o.updateWorldMatrix(true, false);
  return new THREE.Box3().setFromObject(o);
}
function partBox(id) { return boxOf(`bulli-upgrade-${id}`); }
{
  const rackBox = partBox('roofRack');
  check('3D DACH: Traeger-Schienen auf Dachoberkante y 2,14 (Box-Boden 2,1..2,2, Oberkante < 2,4)',
    !!rackBox && rackBox.min.y >= 2.08 && rackBox.min.y <= 2.22 && rackBox.max.y < 2.4,
    rackBox ? `y=${rackBox.min.y.toFixed(2)}..${rackBox.max.y.toFixed(2)}` : 'fehlt');
  check('3D DACH: Traeger bleibt in der Bulli-Breite (x +-0,8 gegen Karosserie +-0,95)',
    !!rackBox && rackBox.min.x >= -0.8 && rackBox.max.x <= 0.8);
  const a = partBox('supplyCrateA'); const b = partBox('supplyCrateB');
  check('3D KISTEN: beide Vorratskisten sitzen auf dem Dach (y > 2,3) am Vorderabschnitt (z 0,5..1,2)',
    !!a && !!b && a.min.y > 2.3 && b.min.y > 2.3 && a.min.z >= 0.5 && a.max.z <= 1.2 && b.min.z >= 0.5 && b.max.z <= 1.2);
  check('3D KISTEN: Kiste A links (x < 0), Kiste B rechts (x > 0), nebeneinander ohne Ueberlappung',
    !!a && !!b && a.max.x < 0 && b.min.x > 0 && a.max.x <= b.min.x + 0.001);
  /* Ladekisten aus main.js (Zeile 2361): 0,95 x 0,5 x 1,1 bei
     (-0,45, 2,4, -1,2), (0,45, 2,4, -1,2), (-0,45, 2,4, 0). */
  const existing = [[-0.45, 2.4, -1.2], [0.45, 2.4, -1.2], [-0.45, 2.4, 0]].map(([x, y, z]) =>
    new THREE.Box3(new THREE.Vector3(x - 0.475, y - 0.25, z - 0.55), new THREE.Vector3(x + 0.475, y + 0.25, z + 0.55)));
  check('3D KISTEN: keine Ueberlappung mit den 3 Ladekisten aus main.js',
    !!a && !!b && existing.every((e) => !a.intersectsBox(e) && !b.intersectsBox(e)));
}
{
  const bb = partBox('bullbar');
  check('3D BULLBAR: Chrom-Rammchutz liegt vor der Front (Box z 2,0..2,5, Frontflaeche bei 2,14)',
    !!bb && bb.min.z > 2.0 && bb.max.z > 2.4 && bb.max.z < 2.55,
    bb ? `z=${bb.min.z.toFixed(2)}..${bb.max.z.toFixed(2)}` : 'fehlt');
  let chromeTubes = 0;
  parts.userData.parts.bullbar.traverse((o) => {
    if (o.isMesh && o.geometry && o.geometry.type === 'CylinderGeometry' && o.material && o.material.metalness >= 0.8) chromeTubes++;
  });
  check('3D BULLBAR: 4 Chrom-Zylinderrohre (2 quer, 2 senkrecht, metalness >= 0,8)', chromeTubes === 4, `n=${chromeTubes}`);
  const ex = partBox('twinExhaust');
  check('3D AUSPUFF: Endrohre ragen am Heck heraus (Box z < -2,5 Spitze, vor -2,0)',
    !!ex && ex.min.z < -2.5 && ex.max.z < -2.0, ex ? `z=${ex.min.z.toFixed(2)}..${ex.max.z.toFixed(2)}` : 'fehlt');
  let pipes = 0;
  parts.userData.parts.twinExhaust.traverse((o) => { if (o.isMesh && /rohr[LR]$/.test(o.name)) pipes++; });
  check('3D AUSPUFF: genau 2 Twin-Endrohre (rohrL + rohrR)', pipes === 2, `n=${pipes}`);
  const tank = partBox('sideTank');
  check('3D TANK: Reservetank ragt rechts aus der Karosserie (x 0,85..1,4 gegen Wand 0,95)',
    !!tank && tank.min.x >= 0.85 && tank.max.x > 1.3, tank ? `x=${tank.min.x.toFixed(2)}..${tank.max.x.toFixed(2)}` : 'fehlt');
  check('3D TANK: Tank sitzt tief zwischen den Raedern (z -1,02..0,45 frei vor Vorder-/Hinterrad)',
    !!tank && tank.min.z >= -1.02 && tank.max.z <= 0.45 && tank.max.y < 0.95,
    tank ? `z=${tank.min.z.toFixed(2)}..${tank.max.z.toFixed(2)} ybis=${tank.max.y.toFixed(2)}` : 'fehlt');
  let tankCyl = false;
  parts.userData.parts.sideTank.traverse((o) => {
    if (o.isMesh && o.geometry && o.geometry.type === 'CylinderGeometry' && o.name.endsWith('koerper')) tankCyl = true;
  });
  check('3D TANK: Koerper ist ein Zylinder (Laengsachse entlang der Karosserie)', tankCyl);
  const bl = partBox('amberBeaconLeft'); const br = partBox('amberBeaconRight');
  check('3D WARNBALKEN: Module links/rechts ueber der Scheibe (y 1,75..2,15, z 1,85..2,1, x mittel)',
    !!bl && !!br && bl.min.y > 1.75 && br.max.y < 2.15 && bl.min.z > 1.85 && bl.max.z < 2.12 && bl.max.x < 0 && br.min.x > 0);
  const matsL = parts.userData.amberMats.L; const matsR = parts.userData.amberMats.R;
  check('3D WARNBALKEN: 2 getrennte emissive-Materialien, beide #ffb022',
    !!matsL && !!matsR && matsL !== matsR && matsL.emissive.getHex() === 0xffb022 && matsR.emissive.getHex() === 0xffb022);
  let lensCount = 0;
  parts.traverse((o) => { if (o.isMesh && o.userData.amberLens) lensCount++; });
  check('3D WARNBALKEN: genau 2 Amber-Linsen (userData.amberLens)', lensCount === 2, `n=${lensCount}`);
}

/* --- syncBulliUpgradeParts: Sichtbarkeit + Blinkwechsel --- */
const P = (id) => parts.userData.parts[id];
const ON = CFG.amberOnIntensity; const OFF = CFG.amberOffIntensity;
{
  syncBulliUpgradeParts(parts, { motor: 0, tank: 0, cargo: 0 }, 0, false, 0, false);
  check('SYNC Lv0: alle 8 Teilgruppen unsichtbar', ids.every((id) => P(id).visible === false));
  check('SYNC Lv0: Amber-Intensitaeten beide auf Aus-Wert', approx(parts.userData.amberMats.L.emissiveIntensity, OFF) && approx(parts.userData.amberMats.R.emissiveIntensity, OFF));
  syncBulliUpgradeParts(parts, { cargo: 1 }, 0, false, 0, false);
  check('SYNC Cargo1: Traeger + Kiste A sichtbar, B und Rest aus',
    P('roofRack').visible && P('supplyCrateA').visible && !P('supplyCrateB').visible && !P('bullbar').visible && !P('sideTank').visible);
  syncBulliUpgradeParts(parts, { cargo: 0 }, 4, false, 0, false);
  check('SYNC Lv0 mit 4 Kisten Ladung: Traeger + beide Kisten sichtbar (geladene Vorraete)',
    P('roofRack').visible && P('supplyCrateA').visible && P('supplyCrateB').visible);
  syncBulliUpgradeParts(parts, { motor: 1 }, 0, false, 0, false);
  check('SYNC Motor1: Bullbar + Twin-Auspuff sichtbar, Warnbalken aus',
    P('bullbar').visible && P('twinExhaust').visible && !P('amberBeaconLeft').visible);
  syncBulliUpgradeParts(parts, { tank: 1 }, 0, false, 0, false);
  check('SYNC Tank1: Zusatz-Reservetank sichtbar, Rest aus',
    P('sideTank').visible && !P('bullbar').visible && !P('roofRack').visible);
}
{
  syncBulliUpgradeParts(parts, { motor: 2 }, 0, false, 0, false);
  check('BLINK t=0 stehend: links EIN (2,6), rechts AUS (0,22)',
    approx(parts.userData.amberMats.L.emissiveIntensity, ON) && approx(parts.userData.amberMats.R.emissiveIntensity, OFF),
    `L=${parts.userData.amberMats.L.emissiveIntensity} R=${parts.userData.amberMats.R.emissiveIntensity}`);
  syncBulliUpgradeParts(parts, { motor: 2 }, 0, false, 0.5, false);
  check('BLINK t=0,5 (Phase 1): links AUS, rechts EIN (Wechsel)',
    approx(parts.userData.amberMats.L.emissiveIntensity, OFF) && approx(parts.userData.amberMats.R.emissiveIntensity, ON));
  syncBulliUpgradeParts(parts, { motor: 2 }, 0, false, 0.95, false);
  check('BLINK t=0,95 (Phase 2): wieder links EIN',
    approx(parts.userData.amberMats.L.emissiveIntensity, ON) && approx(parts.userData.amberMats.R.emissiveIntensity, OFF));
  syncBulliUpgradeParts(parts, { motor: 2 }, 0, false, 0.35, true);
  check('BLINK fahrend t=0,35 (Periode 0,3): schon rechts EIN',
    approx(parts.userData.amberMats.R.emissiveIntensity, ON) && approx(parts.userData.amberMats.L.emissiveIntensity, OFF));
  syncBulliUpgradeParts(parts, { motor: 2 }, 0, false, 0.35, false);
  check('BLINK stehend t=0,35 (Periode 0,45): noch links EIN',
    approx(parts.userData.amberMats.L.emissiveIntensity, ON) && approx(parts.userData.amberMats.R.emissiveIntensity, OFF));
  syncBulliUpgradeParts(parts, { motor: 0, tank: 0, cargo: 0 }, 0, true, 0.5, false);
  check('BLINK aktiver Auftrag bei Lv0: Balken sichtbar und rechts EIN (t=0,5)',
    P('amberBeaconLeft').visible && P('amberBeaconRight').visible && approx(parts.userData.amberMats.R.emissiveIntensity, ON));
  syncBulliUpgradeParts(parts, { tank: 2 }, 0, false, 0, false);
  check('BLINK Tank-Lv2 allein schaltet Warnbalken ein (links EIN bei t=0)',
    P('amberBeaconLeft').visible && approx(parts.userData.amberMats.L.emissiveIntensity, ON));
}
{
  const v = syncBulliUpgradeParts(parts, { motor: NaN, tank: undefined, cargo: 'x' }, NaN, false, NaN, false);
  check('SYNC NAN: keine Ausnahme, alles aus, Intensitaeten endlich (Phase 0 = Aus bei unsichtbar)',
    ids.every((id) => !P(id).visible) && Number.isFinite(parts.userData.amberMats.L.emissiveIntensity)
    && approx(parts.userData.amberMats.L.emissiveIntensity, OFF));
  const v2 = syncBulliUpgradeParts(parts, { motor: 2 }, 0, false, NaN, false);
  check('SYNC NAN-elapsed mit Warnbalken an: Phase 0, links EIN, kein NaN',
    approx(parts.userData.amberMats.L.emissiveIntensity, ON) && Number.isFinite(v2.amberBeaconLeft ? 1 : 0));
  let threw = false; let v3 = null;
  try { v3 = syncBulliUpgradeParts(null, { motor: 1 }, 0, false, 0, false); } catch { threw = true; }
  check('SYNC parts=null: keine Ausnahme, reine Sichtbarkeits-Map wird zurueckgegeben',
    !threw && !!v3 && v3.bullbar === true && v3.twinExhaust === true);
  const expected = visOf({ motor: 1, tank: 1, cargo: 1 }, 2, false);
  const got = syncBulliUpgradeParts(parts, { motor: 1, tank: 1, cargo: 1 }, 2, false, 0, false);
  check('SYNC: Rueckgabe entspricht bulliUpgradeVisibility exakt',
    ids.every((id) => got[id] === expected[id]));
  syncBulliUpgradeParts(parts, { motor: 3, tank: 3, cargo: 3 }, 9, true, 0, true);
  const allOn = ids.every((id) => P(id).visible);
  syncBulliUpgradeParts(parts, { motor: 3, tank: 3, cargo: 3 }, 9, true, 0, true);
  check('SYNC idempotent: Max-Ausbau + Auftrag + Ladung = alle 8 sichtbar, zweiter Aufruf gleich',
    allOn && ids.every((id) => P(id).visible));
}

/* --- Welt-Integration: statisches Budget unveraendert --- */
const world = buildHesepeWorld({});
check('WELT: statisches Budget unveraendert (353 Meshes / 27 Instanced / 3985 Instanzen)',
  world.stats.meshes === 353 && world.stats.instancedMeshes === 27 && world.stats.instances === 3985,
  JSON.stringify(world.stats));
{
  let pts = 0; let inWorld = false;
  world.group.traverse((o) => { if (o.isPointLight) pts++; if (o === parts) inWorld = true; });
  check('WELT: 0 PointLights in der gesamten Hesepe-Welt', pts === 0);
  check('WELT: Anbauteile haengen NICHT in der Weltgruppe (sie gehoeren an den Bulli in main.js)', !inWorld);
}

/* --- main.js-Verdrahtung: minimaler Hook (1x create, 1x sync) --- */
const mainSrc = readFileSync(new URL('../src/main.js', import.meta.url), 'utf8');
const countOf = (needle) => mainSrc.split(needle).length - 1;
check('MAIN: Import von createBulliUpgradeParts + syncBulliUpgradeParts aus hesepe_world.js',
  mainSrc.includes("from './hesepe_world.js'") && mainSrc.includes('createBulliUpgradeParts') && mainSrc.includes('syncBulliUpgradeParts'));
check('MAIN: genau 1x createBulliUpgradeParts() und genau 1x bulliGroup.add(bulliUpgradeParts)',
  countOf('createBulliUpgradeParts()') === 1 && countOf('bulliGroup.add(bulliUpgradeParts)') === 1,
  `create=${countOf('createBulliUpgradeParts()')} add=${countOf('bulliGroup.add(bulliUpgradeParts)')}`);
check('MAIN: genau 1x syncBulliUpgradeParts(...) im Frame-Tick',
  countOf('syncBulliUpgradeParts(') === 1, `n=${countOf('syncBulliUpgradeParts(')}`);
check('MAIN: Sync-Argumente sind Turbo/Tank/Cargo-Stufen, B.cargo, snap.active, elapsedGlobal, B.driving',
  mainSrc.includes('syncBulliUpgradeParts(bulliUpgradeParts, { motor: S.bulliTurboLv, tank: S.bulliTankLv, cargo: S.bulliCargoLv }, B.cargo, !!snap.active, elapsedGlobal, B.driving)'));
{
  const hudAt = mainSrc.indexOf('function updateBusContractsHud');
  const syncAt = mainSrc.indexOf('syncBulliUpgradeParts(');
  const nextFnAt = mainSrc.indexOf('function ', hudAt + 10);
  check('MAIN: Sync-Aufruf liegt in updateBusContractsHud (Frame-Tick aus animate)',
    hudAt >= 0 && syncAt > hudAt && (nextFnAt < 0 || syncAt < nextFnAt));
}
check('MAIN: Bulli-Gruppe bleibt die tragende Gruppe (bulliGroup an Szene + syncBulliMesh unveraendert vorhanden)',
  mainSrc.includes('scene.add(bulliGroup)') && mainSrc.includes('function syncBulliMesh()'));

const failed = results.filter((r) => !r.ok);
for (const r of results) {
  if (!r.ok) console.log(`FAIL ${r.name}${r.detail ? ' — ' + r.detail : ''}`);
}
console.log(`PASS ${results.length - failed.length}/${results.length}`);
if (failed.length > 0) process.exit(1);

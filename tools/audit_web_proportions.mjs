#!/usr/bin/env node
/* Automatischer 1:1-Architektur- und Proportions-Waechter fuer die
   Web-3D-Welt (src/main.js + src/hesepe_world.js).
   Referenz ist der Spieler mit PLAYER_H = 1,75 m; alle Soll-Werte
   sind echte deutsche Bau- und Strassenmasse:
     LAB-Halle:        Aussenwaende >= 5,80 m, niedrigste Innen-
                       Trennwand >= 2,80 m (sofortiger Alarm bei
                       <= 1,50 m Stummelwaenden), Hallentueren
                       >= 2,45 m, Eingangs-Tor >= 3,40 m, Hallendecke
                       >= 5,80 m, Solardach >= 6,40 m.
     Portal-Raeume:    Decke >= 4,20 m, Tueren >= 2,45 m.
     Dorf/Kirche:      Laeden >= 5,00 m, Wohnhaeuser/Bank >= 6,80 m,
                       St.-Martin-Kirche Schiff >= 9,00 m, Kirchturm
                       >= 24,00 m.
     Ausstattung:      Baeume >= 8,00 m, Strassenlaternen >= 6,50 m,
                       Campus-Zaun >= 2,10 m, Kamera-Abstand >= 5,50 m,
                       Bulli-Dachhoehe >= 2,05 m, 0 PointLights in
                       src/hesepe_world.js.
   Status je Pruefung: PASS (Ist >= Soll), WARN (Ist >= 90 % des
   Soll, also knapp darunter) oder FAIL (deutlich darunter oder
   keine Daten gefunden). --strict macht schon WARN zum Fehler
   (Exit-Code 1); Exit 0 gibt es nur bei 100 % PASS. Ohne --strict
   ist der Exit-Code immer 0 und der Bericht reine Anzeige.
   --json gibt nur maschinenlesbares JSON aus. --self-test baut
   synthetische Gut/Schlecht-Baeume in einem Temp-Verzeichnis und
   beweist, dass der Waechter korrekte 1:1-Masse als PASS und den
   alten bc807fb-Stand (1,15-m-Hallenwaende, 0,95-m-Trennwaende,
   2,7-m-Laeden, 3,2-m-Decke) als FAIL erkennt.
   Reines Node-ESM ohne externe Pakete. Aufruf:
     node tools/audit_web_proportions.mjs [--root <Repo-Wurzel>]
       [--json] [--strict] [--self-test]
   Ohne --root wird die Repo-Wurzel ueber dieser tools/-Mappe
   genommen. --root darf auch der src/-Ordner selbst sein. */

import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

export const PLAYER_H = 1.75;
export const WARN_FRACTION = 0.9;

/* ---------- kleine Lese-Helfer ---------- */

function readText(p) {
  return existsSync(p) ? readFileSync(p, 'utf8') : '';
}

function num(text, re) {
  const m = text.match(re);
  return m ? Number(m[1]) : null;
}

function sliceBetween(text, startMarker, endMarker, fallbackLen = 4000) {
  const a = text.indexOf(startMarker);
  if (a < 0) return '';
  let b = endMarker ? text.indexOf(endMarker, a + startMarker.length) : -1;
  if (b < 0) b = a + fallbackLen;
  return text.slice(a, b);
}

/* Funktionsrumpf ab "function name(" klammer-balanciert ausschneiden. */
function fnBody(text, name) {
  const start = text.indexOf(`function ${name}(`);
  if (start < 0) return '';
  const open = text.indexOf('{', start);
  if (open < 0) return '';
  let depth = 0;
  for (let i = open; i < text.length; i++) {
    if (text[i] === '{') depth++;
    else if (text[i] === '}' && --depth === 0) return text.slice(open, i + 1);
  }
  return text.slice(open);
}

function countMatches(text, re) {
  return [...text.matchAll(re)].length;
}

/* ---------- Status ---------- */

export function statusMin(ist, soll) {
  if (ist === null || ist === undefined || Number.isNaN(ist)) return 'FAIL';
  if (ist >= soll) return 'PASS';
  if (ist >= soll * WARN_FRACTION) return 'WARN';
  return 'FAIL';
}

function check(id, group, label, soll, ist, source, detail, forceStatus = null) {
  let status;
  if (forceStatus) status = forceStatus;
  else if (typeof soll === 'number') status = statusMin(ist, soll);
  else status = soll._status || 'FAIL';
  const sollOut = typeof soll === 'number' ? { min_m: soll } : soll;
  return {
    id, group, label, soll: sollOut,
    ist_m: ist === null || ist === undefined ? null : Math.round(ist * 10000) / 10000,
    status, source, detail,
  };
}

const f2 = (v) => (v === null || v === undefined ? '---' : `${Number(v).toFixed(2)} m`);

/* ---------- Wurzel aufloesen ---------- */

export function resolveWebRoot(root) {
  const r = resolve(root);
  if (existsSync(join(r, 'src', 'main.js'))) return r;
  if (existsSync(join(r, 'main.js'))) return dirname(r);
  return r;
}

/* ---------- Kern-Audit ---------- */

export function runAudit(rootInput) {
  const root = resolveWebRoot(rootInput);
  const main = readText(join(root, 'src', 'main.js'));
  const hes = readText(join(root, 'src', 'hesepe_world.js'));
  const scanned = [];
  if (existsSync(join(root, 'src', 'main.js'))) scanned.push('src/main.js');
  if (existsSync(join(root, 'src', 'hesepe_world.js'))) scanned.push('src/hesepe_world.js');

  const checks = [];

  /* ----- LAB-Halle (main.js) ----- */
  const hallBlock = sliceBetween(main, 'function wall(', 'function tree(');
  let outerWalls = num(main, /const LAB_HALL_H = ([\d.]+);/);
  let outerSrc = 'src/main.js LAB_HALL_H';
  if (outerWalls === null) {
    outerWalls = num(main, /function wall\(w, d, x, z, h = ([\d.]+)\)/);
    outerSrc = 'src/main.js wall()-Defaulthoehe';
  }
  checks.push(check('hall_outer_walls', 'LAB-Halle', 'Aussenwaende (Defaulthoehe)',
    5.8, outerWalls, outerSrc,
    `Soll >= 5,80 m bei 1,75-m-Spieler; bc807fb-Ist war 1,15 m.`));

  let partMin = num(main, /const LAB_PART_H = ([\d.]+);/);
  let partSrc = 'src/main.js LAB_PART_H';
  let partDetail = partMin !== null ? `Trennwand-Hoehe ${f2(partMin)} (partitionWall mit Tuer + Sturz).` : '';
  if (partMin === null) {
    const hs = [...hallBlock.matchAll(/wall\(([^)]*)\)/g)]
      .map((m) => m[1].split(',').map((s) => s.trim()))
      .filter((args) => args.length === 5)
      .map((args) => Number(args[4]))
      .filter((v) => Number.isFinite(v));
    if (hs.length) {
      partMin = Math.min(...hs);
      partSrc = 'src/main.js wall(...)-Trennwaende im Hallenblock';
      partDetail = `Explizite Trennwand-Hoehen: ${hs.map(f2).join(', ')}.`;
    } else {
      partDetail = 'keine Innen-Trennwaende gefunden';
    }
  }
  const stummel = partMin !== null && partMin <= 1.5;
  checks.push(check('hall_partition_min', 'LAB-Halle', 'niedrigste Innen-Trennwand',
    2.8, partMin, partSrc,
    partDetail + (stummel ? ' STUMMELWAND-ALARM: <= 1,50 m ist keine Raumwand!' : ' (Alarm bei <= 1,50 m).'),
    stummel ? 'FAIL' : null));

  const hallDoor = num(main, /const LAB_DOOR_H = ([\d.]+);/);
  checks.push(check('hall_doors', 'LAB-Halle', 'physische Hallentueren',
    2.45, hallDoor, hallDoor !== null ? 'src/main.js LAB_DOOR_H' : 'src/main.js partitionWall',
    hallDoor !== null
      ? 'Oeffnungshoehe der partitionWall-Tueren (2,55 m im 1:1-Stand).'
      : 'keine partitionWall-Tueroeffnungen gefunden (Alt-Stand: durchgehende 0,95-m-Trennwaende).'));

  let gate = num(main, /LAB_HALL_H - ([\d.]+)/);
  let gateSrc = 'src/main.js Eingangs-Sturz (LAB_HALL_H - Torhoehe)';
  if (gate === null) {
    gate = num(main, /box\(scene,\s*0\.\d+,\s*([\d.]+),\s*0\.\d+,[^)]*FLOOR_Y \+ [\d.]+,\s*7\.9\)/);
    gateSrc = 'src/main.js Torpfosten am Eingang (z = 7,9)';
  }
  checks.push(check('hall_gate', 'LAB-Halle', 'Eingangstor (lichte Hoehe)',
    3.4, gate, gateSrc,
    `Soll >= 3,40 m (Tor fuer Bulli-Einfahrt); bc807fb-Ist war 2,20 m.`));

  const ceilingY = num(hes, /hall:\s*\{[^}]*ceilingY:\s*([\d.]+)/);
  checks.push(check('hall_ceiling', 'LAB-Halle', 'Hallendecke (Plattenhoehe)',
    5.8, ceilingY !== null ? ceilingY : outerWalls,
    ceilingY !== null ? 'src/hesepe_world.js hall.ceilingY' : 'src/main.js LAB_HALL_H',
    `Decken-Unterkante/Platte ueber der Halle; bc807fb-Ist war 3,20 m.`));

  const panelY = num(hes, /solardach:\s*\{[\s\S]{0,300}?panelY:\s*([\d.]+)/);
  const solarOk = panelY !== null && ceilingY !== null && panelY > ceilingY && panelY >= 6.4;
  checks.push(check('hall_solar_roof', 'LAB-Halle', 'Solardach ueber Hallendecke',
    { _status: solarOk ? 'PASS' : 'FAIL', min_m: 6.4, above_ceiling_m: ceilingY },
    panelY, 'src/hesepe_world.js solardach.panelY',
    solarOk
      ? `Modul-Mitte ${f2(panelY)} liegt ueber der Decke (${f2(ceilingY)}).`
      : `Solardach muss ueber der Hallendecke bei >= 6,40 m liegen (bc807fb: panelY 3,65 m auf 3,20-m-Decke).`));

  /* ----- Portal-Raeume (main.js ROOM_CFG) ----- */
  const roomBlock = sliceBetween(main, 'const ROOM_CFG = {', '};', 400);
  const roomH = num(roomBlock, /\bh:\s*([\d.]+)/);
  checks.push(check('portal_ceiling', 'Portal-Raeume', 'Portal-Raumdecke (ROOM_CFG.h)',
    4.2, roomH, 'src/main.js ROOM_CFG.h',
    `Innenraum-Decke der Portal-Raeume; bc807fb-Ist war 3,20 m.`));

  let portalDoor = num(roomBlock, /doorH:\s*([\d.]+)/);
  let portalDoorDetail = 'ROOM_CFG.doorH (echte Oeffnungshoehe).';
  if (portalDoor === null && roomH !== null) {
    const lintel = num(main, /box\(g, ROOM_CFG\.doorHalf \* 2,\s*([\d.]+),\s*ROOM_CFG\.wallT/);
    if (lintel !== null) {
      portalDoor = roomH - lintel;
      portalDoorDetail = `abgeleitet: Decke ${f2(roomH)} minus Sturz ${f2(lintel)} (kein doorH im Alt-Stand).`;
    }
  }
  checks.push(check('portal_doors', 'Portal-Raeume', 'Portal-Tueren (lichte Hoehe)',
    2.45, portalDoor, 'src/main.js ROOM_CFG doorH/Sturz',
    portalDoorDetail));

  /* ----- Dorf / Kirche (main.js villageBuilding) ----- */
  const villageWallAlt = num(main, /box\(g, w,\s*([\d.]+),\s*d,\s*wallMat/);
  const shopWall = num(main, /shop && id !== 'bank' \? ([\d.]+)/);
  checks.push(check('village_shops', 'Dorf/Kirche', 'Dorf-Laeden (Wandhoehe)',
    5.0, shopWall !== null ? shopWall : villageWallAlt,
    shopWall !== null ? "src/main.js wallH-Zaweig 'shop && bank!=shop'" : 'src/main.js villageBuilding box(g,w,H,d)',
    `Begehbare Laeden (Baumarkt, Nahversorger, Tankstelle); bc807fb-Ist war 2,70 m.`));

  const wallHSlice = sliceBetween(main, 'const wallH =', 'const roofH', 500);
  const houseElse = num(wallHSlice, /:\s*([\d.]+);/);
  const houseBank = houseElse !== null ? houseElse : villageWallAlt;
  checks.push(check('village_houses_bank', 'Dorf/Kirche', 'Wohnhaeuser/Bank (Wandhoehe)',
    6.8, houseBank,
    houseElse !== null ? 'src/main.js wallH-Elsezweig (Bank faellt hierher, 7,4 m)' : 'src/main.js villageBuilding',
    `2-geschossige Wohnhaeuser und Bank; bc807fb-Ist war 2,70 m.`));

  const kircheWall = num(wallHSlice, /id === 'kirche' \? ([\d.]+)/);
  checks.push(check('church_nave', 'Dorf/Kirche', 'St.-Martin-Kirche Schiff',
    9.0, kircheWall !== null ? kircheWall : villageWallAlt,
    kircheWall !== null ? "src/main.js wallH 'kirche'" : 'src/main.js villageBuilding (Kirche wie Wohnhaus)',
    `Schiff-Wandhoehe der Dorfkirche; bc807fb-Ist war 2,70 m.`));

  const kircheBlock = sliceBetween(main, "if (id === 'kirche') {", 'scene.add(g);', 2500);
  let towerTop = null;
  if (kircheBlock) {
    for (const m of kircheBlock.matchAll(/box\(g,\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*[\w.$]+,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)\s*,/g)) {
      const w = Number(m[1]); const h = Number(m[2]); const d = Number(m[3]); const y = Number(m[5]);
      if (w >= 1 && d >= 1) towerTop = Math.max(towerTop ?? -Infinity, y + h / 2);
    }
    if (towerTop !== null && !Number.isFinite(towerTop)) towerTop = null;
  }
  checks.push(check('church_tower', 'Dorf/Kirche', 'Kirchturm (Schaft-Oberkante)',
    24.0, towerTop, 'src/main.js villageBuilding Kirche box (Schaft)',
    `Oberkante des Turmschafts (ohne Spitzhelm/Kreuz); bc807fb-Ist war 6,30 m.`));

  /* ----- Ausstattung & Umwelt ----- */
  const treeFn = fnBody(main, 'tree');
  const clusterFn = fnBody(main, 'treeCluster');
  const treeTops = [];
  const conePos = num(treeFn, /c1\.position\.y = ([\d.]+) \* s/);
  const coneH = num(treeFn, /ConeGeometry\([^,]+,\s*([\d.]+) \* s/);
  const treeScales = [...main.matchAll(/(?<![\w.])tree\((-?[\d.]+),\s*(-?[\d.]+),\s*([\d.]+)\)/g)].map((m) => Number(m[3]));
  if (conePos !== null && coneH !== null && treeScales.length) {
    treeTops.push((conePos + coneH / 2) * Math.min(...treeScales));
  }
  const blobM = clusterFn.match(/const blobs = \[\[0,\s*([\d.]+),\s*0,\s*([\d.]+)\]/);
  const clusterScales = [...main.matchAll(/treeCluster\((-?[\d.]+),\s*(-?[\d.]+),\s*([\d.]+)\)/g)].map((m) => Number(m[3]));
  if (blobM && clusterScales.length) {
    treeTops.push((Number(blobM[1]) + Number(blobM[2])) * Math.min(...clusterScales));
  }
  const treeMin = treeTops.length ? Math.min(...treeTops) : null;
  checks.push(check('trees', 'Ausstattung', 'Baeume (kleinste Spitze)',
    8.0, treeMin, 'src/main.js tree()/treeCluster() skaliert',
    treeMin !== null
      ? `Niedrigster Baum aus ${treeScales.length} LAB-Baeumen + ${clusterScales.length} Baumgruppen (jeweils kleinste Skala); bc807fb-Ist war 3,33 m.`
      : 'keine tree()/treeCluster()-Geometrie gefunden.'));

  const lampFn = fnBody(main, 'streetLamp');
  let lampTop = null;
  if (lampFn) {
    const tops = [];
    const cylM = lampFn.match(/cyl\(g,\s*[\d.]+,\s*[\d.]+,\s*([\d.]+),[^)]*,\s*0,\s*([\d.]+),\s*0\)/);
    if (cylM) tops.push(Number(cylM[2]) + Number(cylM[1]) / 2);
    const headY = num(lampFn, /head\.position\.y = ([\d.]+)/);
    const headR = num(lampFn, /SphereGeometry\(([\d.]+),/);
    if (headY !== null) tops.push(headY + (headR ?? 0));
    for (const m of lampFn.matchAll(/box\(g,\s*[\w.$]+,\s*([\d.]+),\s*[\w.$]+,\s*[\w.$]+,\s*0,\s*([\d.]+),\s*0\)/g)) {
      tops.push(Number(m[2]) + Number(m[1]) / 2);
    }
    if (tops.length) lampTop = Math.max(...tops);
  }
  checks.push(check('street_lamps', 'Ausstattung', 'Strassenlaternen (Oberkante)',
    6.5, lampTop, 'src/main.js streetLamp()',
    `Hoechste Laternen-Komponente (Mast/Kopf/Kappe); bc807fb-Ist war 3,72 m.`));

  const fenceH = num(hes, /fenceMesh = new THREE\.InstancedMesh\(new THREE\.CylinderGeometry\(0\.07, 0\.07,\s*([\d.]+),\s*6\)/);
  checks.push(check('campus_fence', 'Ausstattung', 'Campus-Zaun (Pfostenhoehe)',
    2.1, fenceH, 'src/hesepe_world.js fenceMesh (LAB-Campus)',
    fenceH !== null
      ? `Zaunpfosten des LAB-Campus-Zauns; 1:1-Stand 2,40 m.`
      : 'kein fenceMesh-Campus-Zaun gefunden (Alt-Stand ohne erhoehten Campus-Zaun).'));

  let camDist = num(main, /THIRD_PERSON_CAM = \{\s*dist:\s*([\d.]+)/);
  let camSrc = 'src/main.js THIRD_PERSON_CAM.dist';
  if (camDist === null) {
    camDist = num(main, /if \(optThirdPerson\) \{\s*const dist = ([\d.]+)/);
    camSrc = 'src/main.js 3rd-Person dist (inline)';
  }
  checks.push(check('camera_distance', 'Ausstattung', 'Kamera-Abstand (3. Person)',
    5.5, camDist, camSrc,
    `Folgeabstand der 3rd-Person-Kamera; bc807fb-Ist war 4,50 m.`));

  const bulliSlice = main.slice(main.indexOf('const bulliGroup'), main.indexOf('const bulliGroup') + 3500);
  let bulliTop = null;
  for (const m of bulliSlice.matchAll(/box\(bulliGroup,\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*[\w.$]+,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)\s*,/g)) {
    const top = Number(m[5]) + Number(m[2]) / 2;
    bulliTop = Math.max(bulliTop ?? -Infinity, top);
  }
  if (bulliTop !== null && !Number.isFinite(bulliTop)) bulliTop = null;
  checks.push(check('bulli_roof', 'Ausstattung', 'Bulli-Dachhoehe (Oberkante)',
    2.05, bulliTop, 'src/main.js bulliGroup box()',
    `Hoechste Bulli-Karosserie-Box (Dach); in beiden Staenden 2,14 m.`));

  const plCount = countMatches(hes, /new THREE\.PointLight/g);
  checks.push(check('pointlights_hesepe', 'Ausstattung', 'PointLights in hesepe_world.js',
    { _status: plCount === 0 ? 'PASS' : 'FAIL', exact: 0 },
    plCount, 'src/hesepe_world.js new THREE.PointLight',
    `Zaehler der PointLight-Konstruktoren; Soll exakt 0 (nur emissive). Gefunden: ${plCount}.`,
    plCount === 0 ? 'PASS' : 'FAIL'));

  const summary = { pass: 0, warn: 0, fail: 0 };
  for (const c of checks) summary[c.status.toLowerCase()]++;
  return {
    tool: 'audit_web_proportions.mjs',
    player_h_m: PLAYER_H,
    root,
    files_scanned: scanned,
    checks,
    summary,
  };
}

/* ---------- Tabelle ---------- */

function sollText(soll) {
  if (soll && typeof soll.min_m === 'number') return `>= ${soll.min_m.toFixed(2)} m`;
  if (soll && typeof soll.exact === 'number') return `== ${soll.exact}`;
  return '?';
}

export function printTable(report) {
  console.log(`WEB-PROPORTIONS-AUDIT  Referenz: Spieler ${PLAYER_H.toFixed(2)} m`);
  console.log(`Root: ${report.root}  Dateien: ${report.files_scanned.length}`);
  console.log('-'.repeat(118));
  console.log(`${'Gruppe'.padEnd(16)} ${'Pruefung'.padEnd(38)} ${'Ist'.padStart(9)} ${'Soll'.padStart(16)} ${'Status'.padEnd(6)} Quelle`);
  for (const c of report.checks) {
    const ist = c.ist_m === null ? '---'
      : c.id === 'pointlights_hesepe' ? String(c.ist_m)
      : `${c.ist_m.toFixed(2)} m`;
    console.log(`${c.group.padEnd(16)} ${c.label.padEnd(38)} ${ist.padStart(9)} ${sollText(c.soll).padStart(16)} ${c.status.padEnd(6)} ${c.source}`);
    if (c.status !== 'PASS') console.log(`${''.padEnd(16)}   -> ${c.detail}`);
  }
  console.log('-'.repeat(118));
  const s = report.summary;
  const verdict = s.fail === 0 && s.warn === 0 ? 'PASS' : s.fail === 0 ? 'WARN' : 'FAIL';
  console.log(`ERGEBNIS: ${verdict}  (PASS ${s.pass}, WARN ${s.warn}, FAIL ${s.fail} von ${report.checks.length} Pruefungen)`);
}

/* ---------- Self-Test: synthetische Gut/Schlecht-Baeume ---------- */

function fixtureMain(v) {
  return [
    `const LAB_HALL_H = ${v.hallH};`,
    `const LAB_PART_H = ${v.partH};`,
    `const LAB_DOOR_H = ${v.hallDoor};`,
    `function wall(w, d, x, z, h = LAB_HALL_H) { return box(scene, w, h, d, 0xd8d0bd, x, FLOOR_Y + h / 2, z); }`,
    `wall(28.4, 0.35, 0, -8.15);`,
    `box(scene, 3.4, LAB_HALL_H - ${v.gateH}, 0.35, 0xd8d0bd, 0, FLOOR_Y + ${v.gateH}, 8.15);`,
    `function partitionWall(len, thick, cx, cz, alongX, doorOff) {}`,
    `function tree(x, z, s = 1) {`,
    `  cyl(g, 0.24 * s, 0.34 * s, 3.8 * s, 0x6b4f2a, 0, 1.9 * s, 0);`,
    `  const c1 = new THREE.Mesh(new THREE.ConeGeometry(2.1 * s, ${v.coneH} * s, 10), mat(0x4d6b3c));`,
    `  c1.position.y = ${v.coneY} * s;`,
    `}`,
    `tree(-19, 11, 1.2); tree(16, 14, 0.9);`,
    `function streetLamp(x, z) {`,
    `  cyl(g, 0.09, 0.13, ${v.lampPoleH}, GTA_MAT.pole, 0, ${v.lampPoleY}, 0);`,
    `  const head = new THREE.Mesh(new THREE.SphereGeometry(0.26, 12, 10), GTA_MAT.lampGlow);`,
    `  head.position.y = ${v.lampHeadY};`,
    `  box(g, 0.56, 0.08, 0.56, GTA_MAT.pole, 0, ${v.lampCapY}, 0);`,
    `}`,
    `function treeCluster(x, z, s = 1) {`,
    `  const blobs = [[0, ${v.blobY}, 0, ${v.blobR}], [-1.4, 4.9, 0.5, 1.7]];`,
    `}`,
    `treeCluster(-14, 36.8, 1.1); treeCluster(-8, 18, 0.95);`,
    `function villageBuilding(id, x, z, w, d, door) {`,
    `  const wallH = id === 'kirche' ? ${v.kircheWall}`,
    `    : id === 'schule' ? 7.6`,
    `    : id === 'bahnhof' ? 6.4`,
    `    : shop && id !== 'bank' ? ${v.shopWall}`,
    `    : ${v.houseWall};`,
    `  const roofH = 2.6;`,
    `  box(g, w, wallH, d, wallMat, 0, wallBaseY + wallH / 2, 0);`,
    `  if (id === 'kirche') {`,
    `    box(g, 3.4, ${v.towerShaftH}, 3.4, GTA_MAT.plaster, 0, ${v.towerShaftY}, towerZ);`,
    `  }`,
    `}`,
    `const bulliGroup = new THREE.Group();`,
    `box(bulliGroup, 1.9, 0.6, 4.25, cream, 0, 1.5, 0);`,
    `box(bulliGroup, 1.84, 0.34, 3.2, cream, 0, 1.97, -0.3);`,
    `const ROOM_CFG = { w: 14, d: 10, h: ${v.roomH}, wallT: 0.35, doorHalf: 0.9, doorH: ${v.portalDoor} };`,
    `box(g, ROOM_CFG.doorHalf * 2, ROOM_CFG.h - ROOM_CFG.doorH, ROOM_CFG.wallT, wallColor, 0, 3, ROOM_CFG.d/2);`,
    `const THIRD_PERSON_CAM = { dist: ${v.camDist}, yOff: 1.15 };`,
    ``,
  ].join('\n');
}

function fixtureHes(v) {
  return [
    `export const HEIM_EXPANSION_3D_LAYOUT = {`,
    `  hall: { cx: 0, cz: 0, outerX: 14.2, outerZ: 8.2, ceilingY: ${v.ceilingY} },`,
    `  solardach: { id: 'solardach', panelW: 3.2, panelD: 2.4, panelY: ${v.panelY} },`,
    `};`,
    `const fenceMesh = new THREE.InstancedMesh(new THREE.CylinderGeometry(0.07, 0.07, ${v.fenceH}, 6), HM.guard, fencePts.length);`,
    ``,
  ].join('\n');
}

const GOOD = {
  hallH: '6.0', partH: '3.1', hallDoor: '2.55', gateH: '3.6',
  coneY: '6.2', coneH: '6.0', blobY: '6.1', blobR: '2.4',
  lampPoleH: '7.0', lampPoleY: '3.5', lampHeadY: '7.15', lampCapY: '7.4',
  kircheWall: '10.0', shopWall: '5.6', houseWall: '7.4',
  towerShaftH: '26', towerShaftY: '13.3',
  roomH: '4.5', portalDoor: '2.55', camDist: '6.8',
  ceilingY: '6.3', panelY: '6.75', fenceH: '2.4',
};

const BAD = {
  hallH: '1.15', partH: '0.95', hallDoor: '1.9', gateH: '2.2',
  coneY: '2.5', coneH: '2.4', blobY: '2.9', blobR: '1.35',
  lampPoleH: '3.4', lampPoleY: '1.7', lampHeadY: '3.5', lampCapY: '3.68',
  kircheWall: '2.7', shopWall: '2.7', houseWall: '2.7',
  towerShaftH: '3.4', towerShaftY: '4.6',
  roomH: '3.2', portalDoor: '2.3', camDist: '4.5',
  ceilingY: '3.2', panelY: '3.65', fenceH: '0.8',
};

export function selfTest() {
  const failures = [];
  const expect = (cond, msg) => { if (!cond) failures.push(msg); return cond; };
  const tmp = mkdtempSync(join(tmpdir(), 'web-audit-selftest-'));
  try {
    for (const [tag, vals] of [['good', GOOD], ['bad', BAD]]) {
      const srcDir = join(tmp, tag, 'src');
      mkdirSync(srcDir, { recursive: true });
      writeFileSync(join(srcDir, 'main.js'), fixtureMain(vals), 'utf8');
      writeFileSync(join(srcDir, 'hesepe_world.js'), fixtureHes(vals), 'utf8');
    }
    const good = Object.fromEntries(runAudit(join(tmp, 'good')).checks.map((c) => [c.id, c]));
    const bad = Object.fromEntries(runAudit(join(tmp, 'bad')).checks.map((c) => [c.id, c]));
    for (const [id, c] of Object.entries(good)) {
      expect(c.status === 'PASS', `good/${id} sollte PASS sein, ist ${c.status} (Ist ${c.ist_m})`);
    }
    const badFail = (id, ist) =>
      expect(bad[id].status === 'FAIL' && Math.abs(bad[id].ist_m - ist) < 1e-9,
        `bad/${id} muss ${ist} m FAIL erkennen, ist ${bad[id].status} (Ist ${bad[id].ist_m})`);
    badFail('hall_outer_walls', 1.15);
    badFail('hall_partition_min', 0.95);
    badFail('hall_doors', 1.9);
    badFail('hall_gate', 2.2);
    badFail('hall_ceiling', 3.2);
    badFail('hall_solar_roof', 3.65);
    badFail('portal_ceiling', 3.2);
    badFail('village_shops', 2.7);
    badFail('village_houses_bank', 2.7);
    badFail('church_nave', 2.7);
    badFail('church_tower', 6.3);
    badFail('camera_distance', 4.5);
    expect(bad.trees.status === 'FAIL', `bad/trees muss FAIL sein, ist ${bad.trees.status} (Ist ${bad.trees.ist_m})`);
    expect(bad.street_lamps.status === 'FAIL', `bad/street_lamps muss FAIL sein, ist ${bad.street_lamps.status} (Ist ${bad.street_lamps.ist_m})`);
    expect(bad.campus_fence.status === 'FAIL', `bad/campus_fence muss FAIL sein, ist ${bad.campus_fence.status} (Ist ${bad.campus_fence.ist_m})`);
    expect(bad.portal_doors.status !== 'PASS', `bad/portal_doors muss nicht PASS sein (2,30 m), ist ${bad.portal_doors.status}`);
    expect(good.pointlights_hesepe.status === 'PASS' && bad.pointlights_hesepe.status === 'PASS',
      'pointlights_hesepe muss in beiden Fixtures PASS (0) sein');
    expect(Math.abs(good.bulli_roof.ist_m - 2.14) < 1e-9 && good.bulli_roof.status === 'PASS',
      `good/bulli_roof muss 2,14 m PASS sein, ist ${good.bulli_roof.ist_m}`);
  } finally {
    rmSync(tmp, { recursive: true, force: true });
  }
  return failures;
}

/* ---------- CLI ---------- */

function parseArgs(argv) {
  const out = { root: null, json: false, strict: false, selfTest: false };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--json') out.json = true;
    else if (a === '--strict') out.strict = true;
    else if (a === '--self-test') out.selfTest = true;
    else if (a === '--root') out.root = argv[++i] ?? null;
    else if (a.startsWith('--root=')) out.root = a.slice('--root='.length);
    else if (a === '--help' || a === '-h') out.help = true;
    else throw new Error(`unbekannte Option: ${a}`);
  }
  return out;
}

function main(argv = process.argv.slice(2)) {
  let args;
  try {
    args = parseArgs(argv);
  } catch (e) {
    console.error(e.message);
    console.error('Aufruf: node tools/audit_web_proportions.mjs [--root <dir>] [--json] [--strict] [--self-test]');
    return 2;
  }
  if (args.help) {
    console.log('Web 3D Proportions-Auditor (Referenz Spieler 1,75 m)');
    console.log('  --root <dir>   Repo-Wurzel oder src/-Ordner (Default: Ordner ueber tools/)');
    console.log('  --json         nur JSON ausgeben');
    console.log('  --strict       Exit 1 bei FAIL/WARN; Exit 0 nur bei 100% PASS');
    console.log('  --self-test    synthetische Gut/Schlecht-Baeume pruefen');
    return 0;
  }
  if (args.selfTest) {
    const failures = selfTest();
    if (args.json) {
      console.log(JSON.stringify({ self_test: true, pass: failures.length === 0, failures }, null, 2));
    } else if (failures.length) {
      console.log(`SELF-TEST FAIL: ${failures.length} Fehler`);
      for (const f of failures) console.log(`  - ${f}`);
    } else {
      console.log('SELF-TEST PASS: Gut-Baum komplett PASS, Schlecht-Baum (1,15-m-Waende, 0,95-m-Trennwaende, 2,7-m-Laeden, 3,2-m-Decke) korrekt FAIL.');
    }
    return failures.length ? 1 : 0;
  }
  const root = args.root ? resolve(args.root) : dirname(dirname(fileURLToPath(import.meta.url)));
  const report = runAudit(root);
  if (args.json) console.log(JSON.stringify(report, null, 2));
  else printTable(report);
  if (args.strict && (report.summary.fail > 0 || report.summary.warn > 0)) return 1;
  return 0;
}

const isMain = process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href;
if (isMain) process.exit(main());



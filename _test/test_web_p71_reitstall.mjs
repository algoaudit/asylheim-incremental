/* Web-Grafik-Pfeiler 71 (1:1-Massstab, Spieler 1,75 m):
   Spiegel des PS2-Pfeilers 71 (46 Boxen): Stallgebaeude bis
   5,20 m mit 3 offenen Boxtoren (je 2,20 m), Paddock-Zaun und
   Corral (Schienen bis 1,29 m), Sand-Reitplatz mit Sprung
   (Staender bis 1,52 m), Aufstiegshilfe, 2 Traenken,
   Sattelkammer-Schuppen (2,40 m), Misthaufen und 2 Hofleuchten
   (3,22 m) als EINE Gruppe `hesepe-reitstall-p71`
   (src/hesepe_world.js). Geprueft werden: Mengen (46 Boxen,
   11 Untergruppen), exakte 1:1-Masse und Farben je Box per
   Welt-AABB gegen die PS2-Tabelle (Web-x = PS2-x,
   Web-z = -PS2-y), heightAt-Platzierung, Gleis-/Strassen-
   abstaende >= 4,5 m (live aus den Basisdaten gerechnet),
   Tag/Nacht-Glow (0,35/2,2) mit Puls, NaN-Schutz,
   0 PointLights, eigene counts/Tick-Einbindung. Bewusst
   ohne feste Nachbarn: keine Gesamtbudgets, keine Zaehlungen
   fremder Pfeiler und keine Nachbar-Listen. */
import { readFileSync } from 'node:fs';
import * as THREE from '../vendor/three.module.min.js';
import {
  HESEPE_EARS, HESEPE_ROADS, HESEPE_WORLD, RESIDENTIAL_STREETS,
  REITSTALL_P71_CFG, REITSTALL_P71_LAYOUT, buildHesepeWorld,
  createReitstallP71, generateFields, generateHouses, generateTrees,
  groundHeightAt, reitstallP71GlowAt, updateReitstallP71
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
const roads = [];
for (const r of HESEPE_ROADS) roads.push({ id: r.id, x0: r.x0, z0: r.z0, x1: r.x1, z1: r.z1, hw: r.width / 2 });
for (const st of RESIDENTIAL_STREETS) roads.push({ id: st.id, x0: st.x0, z0: st.z0, x1: st.x1, z1: st.z1, hw: 3.5 });
for (const ear of HESEPE_EARS) for (const lk of ear.links) roads.push({ id: `ear-${ear.id}`, x0: lk.x0, z0: lk.z0, x1: lk.x1, z1: lk.z1, hw: 3.5 });
const trackSeg = { x0: HESEPE_WORLD.railX, z0: -700, x1: HESEPE_WORLD.railX, z1: 700 };
const C = REITSTALL_P71_CFG;
const L = REITSTALL_P71_LAYOUT;
const allDefs = [L.site, L.stable, L.paddock, L.corral, L.arena, L.mountingBlock,
  ...L.troughs, L.shed, L.manureHeap, ...L.lamps];

/* ---------- Exporte, CFG & Layout ---------- */
check('Exporte: createReitstallP71 ist Funktion', typeof createReitstallP71 === 'function');
check('Exporte: updateReitstallP71 ist Funktion', typeof updateReitstallP71 === 'function');
check('Exporte: reitstallP71GlowAt ist Funktion', typeof reitstallP71GlowAt === 'function');
check('CFG Referenz: Spieler exakt 1,75 m, 46 Boxen',
  C.reference.playerH === 1.75 && C.boxes === 46);
check('CFG Abstand: Strasse und Gleis je >= 4,5 m',
  C.clearance.minRoadClearM === 4.5 && C.clearance.minTrackClearM === 4.5);
check('CFG Stall: Gesamt 5,20, Waende bis 3,40, Dach 3,40..4,40, First 4,40..5,20',
  C.stable.totalH === 5.2 && C.stable.wallTopY === 3.4 && C.stable.roofMainY0 === 3.4
  && C.stable.roofMainY1 === 4.4 && C.stable.ridgeY0 === 4.4 && C.stable.ridgeY1 === 5.2);
check('CFG Stall: Klappe 2,20..3,20, Tuer 0,10..2,00, Heuballen 0,90, Tor-Oeffnung 2,20',
  C.stable.loftDoorY0 === 2.2 && C.stable.loftDoorY1 === 3.2
  && C.stable.stallDoorY0 === 0.1 && C.stable.stallDoorY1 === 2.0
  && C.stable.hayTopY === 0.9 && C.stable.gateOpeningW === 2.2);
check('CFG Zaun: Schiene oben 1,15..1,29, unten 0,55..0,69, Pfosten 1,36, Corral 1,00..1,14',
  C.paddock.railTopY0 === 1.15 && C.paddock.railTopY1 === 1.29
  && C.paddock.railLowY0 === 0.55 && C.paddock.railLowY1 === 0.69
  && C.paddock.postTopY === 1.36 && C.corral.railY0 === 1.0 && C.corral.railY1 === 1.14);
check('CFG Reitplatz: Platte 0,12, Rand 0,12..0,32, Staender 0,12..1,52, Stangen 1,18..1,30 und 0,62..0,74',
  C.arena.slabTopY === 0.12 && C.arena.borderY0 === 0.12 && C.arena.borderY1 === 0.32
  && C.arena.standY0 === 0.12 && C.arena.standY1 === 1.52
  && C.arena.poleUpY0 === 1.18 && C.arena.poleUpY1 === 1.3
  && C.arena.poleLoY0 === 0.62 && C.arena.poleLoY1 === 0.74);
check('CFG Hof: Aufstieg 0,44/0,78, Traenke 0,50, Schuppen 2,20/2,20..2,40/Tuer 0,15..1,85, Mist 0,50/0,96',
  C.yard.mountLoTopY === 0.44 && C.yard.mountTopY === 0.78 && C.yard.troughTopY === 0.5
  && C.yard.shedBodyTopY === 2.2 && C.yard.shedRoofY0 === 2.2 && C.yard.shedRoofY1 === 2.4
  && C.yard.shedDoorY0 === 0.15 && C.yard.shedDoorY1 === 1.85
  && C.yard.manureLoTopY === 0.5 && C.yard.manureTopY === 0.96);
check('CFG Leuchten: 2 Stueck exakt 3,22, Kopf 3,00..3,22, Tag 0,35 / Nacht 2,2, Puls 0,15',
  C.lamps.count === 2 && C.lamps.totalH === 3.22 && C.lamps.headY0 === 3.0
  && C.lamps.headY1 === 3.22 && C.lamps.shaftTopY === 3.0
  && C.lamps.dayIntensity === 0.35 && C.lamps.nightIntensity === 2.2 && C.lamps.pulseAmp === 0.15);
check('CFG: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(C));
check('Layout: alle Zahlen endlich (NaN-frei)', allFiniteNumbers(L));
check('Layout: Anlage bei (-140,97; 178,3), Fussabdruck 18,03 x 12,70',
  L.site.x === -140.97 && L.site.z === 178.3
  && L.site.footprint.hw === 18.03 && L.site.footprint.hd === 12.7);
check('Layout: Teilmitten exakt (Stall/Paddock/Corral/Reitplatz/Schuppen/Leuchten)',
  L.stable.x === -140 && L.stable.z === 169 && L.paddock.x === -140 && L.paddock.z === 176
  && L.corral.x === -126 && L.corral.z === 175 && L.arena.x === -154 && L.arena.z === 187
  && L.shed.x === -126 && L.shed.z === 182.5
  && L.lamps[0].x === -146.4 && L.lamps[0].z === 180.6
  && L.lamps[1].x === -148.4 && L.lamps[1].z === 182.2
  && L.troughs.length === 2 && L.lamps.length === 2);
for (const def of allDefs) {
  let minCentre = Infinity;
  for (const rd of roads) minCentre = Math.min(minCentre, distToSegment(def.x, def.z, rd.x0, rd.z0, rd.x1, rd.z1));
  check(`Layout ${def.id}: roadDistM == live Mittellinien-Abstand, trackDistM == |railX - x|, beide >= 4,5`,
    near(minCentre, def.roadDistM, 0.06) && minCentre >= C.clearance.minRoadClearM
    && near(def.trackDistM, Math.abs(HESEPE_WORLD.railX - def.x), 1e-9)
    && def.trackDistM >= C.clearance.minTrackClearM);
}

/* ---------- Gruppe: Struktur, Zaehlung, Lichter ---------- */
const root = createReitstallP71();
root.updateMatrixWorld(true);
check('Gruppenname ist hesepe-reitstall-p71', root.name === 'hesepe-reitstall-p71');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 11 Kinder (Stall, Paddock, Corral, Reitplatz, Aufstieg, 2 Traenken, Schuppen, Mist, 2 Leuchten)',
  root.children.length === 11);
check('Kinder-Reihenfolge: Stall, Paddock, Corral, Reitplatz, Aufstieg, Traenken, Schuppen, Mist, Leuchten',
  root.children.map((c) => c.name).join(',')
  === 'reitstall-stall-p71,reitstall-paddock-p71,reitstall-corral-p71,reitstall-arena-p71,'
  + 'reitstall-aufstieg-p71,reitstall-traenke-1-p71,reitstall-traenke-2-p71,'
  + 'reitstall-sattelkammer-p71,reitstall-misthaufen-p71,'
  + 'reitstall-hofleuchte-1-p71,reitstall-hofleuchte-2-p71');
check('genau 46 Meshes wie die PS2-Tabelle (12 + 9 + 3 + 9 + 2 + 1 + 1 + 3 + 2 + 2 + 2)',
  findAll(root, (o) => o.isMesh === true).length === 46);
check('Meshes je Untergruppe: Stall 12 / Paddock 9 / Corral 3 / Reitplatz 9 / Aufstieg 2 / Schuppen 3 / Mist 2',
  findAll(byName(root, 'reitstall-stall-p71'), (o) => o.isMesh === true).length === 12
  && findAll(byName(root, 'reitstall-paddock-p71'), (o) => o.isMesh === true).length === 9
  && findAll(byName(root, 'reitstall-corral-p71'), (o) => o.isMesh === true).length === 3
  && findAll(byName(root, 'reitstall-arena-p71'), (o) => o.isMesh === true).length === 9
  && findAll(byName(root, 'reitstall-aufstieg-p71'), (o) => o.isMesh === true).length === 2
  && findAll(byName(root, 'reitstall-sattelkammer-p71'), (o) => o.isMesh === true).length === 3
  && findAll(byName(root, 'reitstall-misthaufen-p71'), (o) => o.isMesh === true).length === 2);
check('userData: boxCount 46 / groupCount 11 / lampCount 2 / troughCount 2',
  root.userData.boxCount === 46 && root.userData.groupCount === 11
  && root.userData.lampCount === 2 && root.userData.troughCount === 2);
check('userData: stable/paddock/corral/arena/mount/shed/manure je 1',
  root.userData.stableCount === 1 && root.userData.paddockCount === 1
  && root.userData.corralCount === 1 && root.userData.arenaCount === 1
  && root.userData.mountingBlockCount === 1 && root.userData.shedCount === 1
  && root.userData.manureHeapCount === 1);
check('userData: genau 1 geteilte Leuchten-Emissive-Flaeche',
  root.userData.lampMaterials.length === 1);
check('0 PointLights in der P71-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('jeder Knoten traegt isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData && o.userData.isDynamicEffect === true));
check('genau 2 Glow-Koepfe (Leuchten 1 und 2)',
  findAll(root, (o) => o.userData && o.userData.isReitstallP71Glow === true).length === 2);

/* ---------- Exakte 1:1-Masse je Box (PS2-Tabelle, Web-z gespiegelt) ---------- */
/* Zeilen: [Name, Web-x, Web-z, cz, hx, hy, hz, Farbe aus r/g/b der PS2-Tabelle]. */
const EXPECTED = [
  ['reitstall-p71-rueckwand-nord', -140, 166.15, 1.7, 7, 0.15, 1.7, 0x966c44],
  ['reitstall-p71-giebel-west', -146.85, 169.15, 1.7, 0.15, 2.85, 1.7, 0x8e643e],
  ['reitstall-p71-giebel-ost', -133.15, 169.15, 1.7, 0.15, 2.85, 1.7, 0x8e643e],
  ['reitstall-p71-front-west', -145.7, 171.85, 1.7, 1, 0.15, 1.7, 0x9e744a],
  ['reitstall-p71-front-mitte-west', -141.8, 171.85, 1.7, 0.7, 0.15, 1.7, 0x9e744a],
  ['reitstall-p71-front-mitte-ost', -138.2, 171.85, 1.7, 0.7, 0.15, 1.7, 0x9e744a],
  ['reitstall-p71-front-ost', -134.3, 171.85, 1.7, 1, 0.15, 1.7, 0x9e744a],
  ['reitstall-p71-dach-haupt', -140, 169, 3.9, 7.4, 3.4, 0.5, 0x605448],
  ['reitstall-p71-dach-first', -140, 169, 4.8, 7, 2.2, 0.4, 0x544a40],
  ['reitstall-p71-heubodenklappe', -147.06, 169, 2.7, 0.06, 0.9, 0.5, 0x2e241a],
  ['reitstall-p71-boxtuer-offen', -145.7, 172.23, 1.05, 1, 0.05, 0.95, 0x785432],
  ['reitstall-p71-heuballen', -143.6, 168.5, 0.45, 0.9, 0.6, 0.45, 0xccac5c],
  ['reitstall-p71-schiene-west-oben', -147, 176, 1.22, 0.06, 4, 0.07, 0x966e48],
  ['reitstall-p71-schiene-west-unten', -147, 176, 0.62, 0.06, 4, 0.07, 0x966e48],
  ['reitstall-p71-schiene-sued-oben', -140, 180, 1.22, 6.94, 0.06, 0.07, 0x966e48],
  ['reitstall-p71-schiene-sued-unten', -140, 180, 0.62, 6.94, 0.06, 0.07, 0x966e48],
  ['reitstall-p71-schiene-ost-oben', -133, 176, 1.22, 0.06, 4, 0.07, 0x966e48],
  ['reitstall-p71-schiene-ost-unten', -133, 176, 0.62, 0.06, 4, 0.07, 0x966e48],
  ['reitstall-p71-pfosten-suedwest', -147.15, 180.15, 0.68, 0.09, 0.09, 0.68, 0x825e3c],
  ['reitstall-p71-pfosten-suedmitte', -140, 180.15, 0.68, 0.09, 0.09, 0.68, 0x825e3c],
  ['reitstall-p71-pfosten-suedost', -132.85, 180.15, 0.68, 0.09, 0.09, 0.68, 0x825e3c],
  ['reitstall-p71-corral-schiene-sued', -126, 178, 1.07, 2.97, 0.06, 0.07, 0x966e48],
  ['reitstall-p71-corral-schiene-ost', -123, 174.97, 1.07, 0.06, 2.97, 0.07, 0x966e48],
  ['reitstall-p71-corral-schiene-nord', -126.03, 172, 1.07, 2.97, 0.06, 0.07, 0x966e48],
  ['reitstall-p71-sandplatte', -154, 187, 0.06, 5, 4, 0.06, 0xd8c8a0],
  ['reitstall-p71-randbrett-nord', -154, 183.08, 0.22, 5, 0.08, 0.1, 0xf0f0ee],
  ['reitstall-p71-randbrett-sued', -154, 190.92, 0.22, 5, 0.08, 0.1, 0xf0f0ee],
  ['reitstall-p71-randbrett-west', -158.92, 187, 0.22, 0.08, 3.84, 0.1, 0xf0f0ee],
  ['reitstall-p71-randbrett-ost', -149.08, 187, 0.22, 0.08, 3.84, 0.1, 0xf0f0ee],
  ['reitstall-p71-sprungstaender-sued', -154, 188.5, 0.82, 0.15, 0.15, 0.7, 0xb83e2a],
  ['reitstall-p71-sprungstaender-nord', -154, 185.5, 0.82, 0.15, 0.15, 0.7, 0xb83e2a],
  ['reitstall-p71-stange-oben', -154, 187, 1.24, 0.07, 1.35, 0.06, 0xcc5438],
  ['reitstall-p71-stange-unten', -154, 187, 0.68, 0.07, 1.35, 0.06, 0xeeeeea],
  ['reitstall-p71-aufstieg-unten', -130.5, 182, 0.22, 0.9, 0.6, 0.22, 0xbcbcb8],
  ['reitstall-p71-aufstieg-oben', -130.5, 182, 0.61, 0.6, 0.45, 0.17, 0xc4c4c0],
  ['reitstall-p71-traenke-1', -145.5, 178.8, 0.25, 1.1, 0.35, 0.25, 0x66706a],
  ['reitstall-p71-traenke-2', -126, 176.8, 0.25, 1.1, 0.35, 0.25, 0x66706a],
  ['reitstall-p71-schuppen-koerper', -126, 182.5, 1.1, 2, 1.5, 1.1, 0x987048],
  ['reitstall-p71-schuppen-dach', -126, 182.5, 2.3, 2.3, 1.8, 0.1, 0x5c5044],
  ['reitstall-p71-schuppen-tuer', -126, 184.06, 1.0, 0.5, 0.05, 0.85, 0x6e4e30],
  ['reitstall-p71-mist-unten', -150.5, 170, 0.25, 1.8, 1.4, 0.25, 0x5c482e],
  ['reitstall-p71-mist-oben', -150.5, 170, 0.73, 1.1, 0.9, 0.23, 0x685436],
  ['reitstall-p71-hofleuchte-1-mast', -146.4, 180.6, 1.5, 0.07, 0.07, 1.5, 0x60646a],
  ['reitstall-p71-hofleuchte-1-kopf', -146.4, 180.6, 3.11, 0.22, 0.22, 0.11, 0xffeec8],
  ['reitstall-p71-hofleuchte-2-mast', -148.4, 182.2, 1.5, 0.07, 0.07, 1.5, 0x60646a],
  ['reitstall-p71-hofleuchte-2-kopf', -148.4, 182.2, 3.11, 0.22, 0.22, 0.11, 0xffeec8]
];
check('Erwartungstabelle hat genau 46 Zeilen', EXPECTED.length === 46);
for (const [name, wx, wz, cz, hx, hy, hz, hex] of EXPECTED) {
  const m = byName(root, name);
  check(`Box ${name}: vorhanden`, !!m);
  if (!m) continue;
  const b = worldBox(m);
  const gy = m.parent.userData.groundY;
  check(`Box ${name}: exakt Mitte/Masse/Hoehe/Farbe`,
    near((b.min.x + b.max.x) / 2, wx, 1e-3) && near((b.min.z + b.max.z) / 2, wz, 1e-3)
    && near(b.max.x - b.min.x, hx * 2, 1e-3) && near(b.max.z - b.min.z, hy * 2, 1e-3)
    && near(b.min.y - gy, cz - hz, 1e-3) && near(b.max.y - gy, cz + hz, 1e-3)
    && m.material.color.getHex() === hex);
}
const centreZ = (name) => { const b = worldBox(byName(root, name)); return (b.min.z + b.max.z) / 2; };
check('Spiegelung Nord/Sued: Rueckwand noerdlich, Front und Boxtuer suedlich davon',
  centreZ('reitstall-p71-rueckwand-nord') < L.stable.z
  && centreZ('reitstall-p71-front-west') > centreZ('reitstall-p71-rueckwand-nord')
  && centreZ('reitstall-p71-boxtuer-offen') > centreZ('reitstall-p71-front-west'));
check('3 offene Boxtore je exakt 2,20 m Luecke zwischen den Frontsegmenten',
  near(worldBox(byName(root, 'reitstall-p71-front-mitte-west')).min.x
    - worldBox(byName(root, 'reitstall-p71-front-west')).max.x, 2.2, 1e-3)
  && near(worldBox(byName(root, 'reitstall-p71-front-mitte-ost')).min.x
    - worldBox(byName(root, 'reitstall-p71-front-mitte-west')).max.x, 2.2, 1e-3)
  && near(worldBox(byName(root, 'reitstall-p71-front-ost')).min.x
    - worldBox(byName(root, 'reitstall-p71-front-mitte-ost')).max.x, 2.2, 1e-3));
check('Paddock: Suedpfosten suedlich der Westschiene, Nordseite offen (keine Schiene noerdlich der Mitte)',
  centreZ('reitstall-p71-pfosten-suedmitte') > centreZ('reitstall-p71-schiene-west-oben')
  && findAll(byName(root, 'reitstall-paddock-p71'), (o) => o.isMesh === true)
    .every((m) => { const b = worldBox(m); return b.min.z >= 172 - 1e-3; }));
check('Corral: Nordschiene noerdlich, Suedschiene suedlich der Corral-Mitte, Westseite offen',
  centreZ('reitstall-p71-corral-schiene-nord') < L.corral.z
  && centreZ('reitstall-p71-corral-schiene-sued') > L.corral.z
  && worldBox(byName(root, 'reitstall-p71-corral-schiene-sued')).min.x >= -129);
check('Reitplatz: Rand Nord noerdlich, Rand Sued suedlich, Sprungstaender Sued hinter Nord',
  centreZ('reitstall-p71-randbrett-nord') < L.arena.z
  && centreZ('reitstall-p71-randbrett-sued') > L.arena.z
  && centreZ('reitstall-p71-sprungstaender-sued') > centreZ('reitstall-p71-sprungstaender-nord'));
const stableWhole = worldBox(byName(root, 'reitstall-stall-p71'));
const stableGy0 = byName(root, 'reitstall-stall-p71').userData.groundY;
check('Stall gesamt: AABB exakt Boden..5,20 (Firstspitze)',
  near(stableWhole.max.y - stableGy0, 5.2, 1e-3));
const lampWhole = worldBox(byName(root, 'reitstall-hofleuchte-1-p71'));
const lampGy0 = byName(root, 'reitstall-hofleuchte-1-p71').userData.groundY;
check('Leuchte 1 gesamt: AABB exakt Boden..3,22 (Leuchtkopf-Spitze)',
  near(lampWhole.min.y, lampGy0, 1e-3) && near(lampWhole.max.y - lampGy0, 3.22, 1e-3));

/* ---------- Terrain: groundHeightAt, Custom-heightAt, Fallback ---------- */
check('Wurzel steht exakt auf groundHeightAt der Anlagenmitte',
  near(root.position.x, L.site.x) && near(root.position.z, L.site.z)
  && near(root.position.y, groundHeightAt(L.site.x, L.site.z))
  && near(root.userData.siteGroundY, groundHeightAt(L.site.x, L.site.z)));
for (const child of root.children) {
  const gy = groundHeightAt(child.userData.x, child.userData.z);
  const wp = new THREE.Vector3();
  child.getWorldPosition(wp);
  check(`Terrain ${child.name}: groundY und Welt-Y == groundHeightAt`,
    near(child.userData.groundY, gy) && near(wp.y, gy)
    && near(wp.x, child.userData.x) && near(wp.z, child.userData.z));
}
check('Stall: userData topY == Boden + 5,20, wallTopY == Boden + 3,40',
  near(byName(root, 'reitstall-stall-p71').userData.topY, stableGy0 + 5.2)
  && near(byName(root, 'reitstall-stall-p71').userData.wallTopY, stableGy0 + 3.4));
check('Reitplatz: userData topY == Boden + 1,52, slabTopY == Boden + 0,12',
  near(byName(root, 'reitstall-arena-p71').userData.topY,
    byName(root, 'reitstall-arena-p71').userData.groundY + 1.52)
  && near(byName(root, 'reitstall-arena-p71').userData.slabTopY,
    byName(root, 'reitstall-arena-p71').userData.groundY + 0.12));
check('Leuchte: userData Kopf exakt Boden + 3,00..3,22',
  near(byName(root, 'reitstall-hofleuchte-2-p71').userData.headBottomY, lampGy0 + 3.0, 1e-3)
  || near(byName(root, 'reitstall-hofleuchte-2-p71').userData.headTopY,
    byName(root, 'reitstall-hofleuchte-2-p71').userData.groundY + 3.22));
const raised = createReitstallP71(() => 7);
raised.updateMatrixWorld(true);
check('heightAt benutzerdefiniert: alle Untergruppen auf y = 7',
  raised.children.every((c) => near(c.userData.groundY, 7)));
check('heightAt benutzerdefiniert: Dachfirst folgt (Oberkante 12,20)',
  near(worldBox(byName(raised, 'reitstall-p71-dach-first')).max.y, 12.2, 1e-3));
check('heightAt benutzerdefiniert: Leuchtenkopf folgt (Oberkante 10,22)',
  near(worldBox(byName(raised, 'reitstall-p71-hofleuchte-2-kopf')).max.y, 10.22, 1e-3));
check('heightAt benutzerdefiniert: Rueckwand-Unterkante folgt (7,00)',
  near(worldBox(byName(raised, 'reitstall-p71-rueckwand-nord')).min.y, 7, 1e-3));
const fallback = createReitstallP71('keine-funktion');
check('Nicht-Funktion heightAt faellt auf groundHeightAt zurueck',
  fallback.children.every((c) => near(c.userData.groundY, groundHeightAt(c.userData.x, c.userData.z))));

/* ---------- Tag/Nacht-Glow mit feinem Puls ---------- */
check('Regel Glow: 12:00 Tag 0,35 / 22:00 Nacht 2,2',
  reitstallP71GlowAt(12) === 0.35 && reitstallP71GlowAt(22) === 2.2);
check('Regel Glow: 18:59 Tag / 19:00 Nacht / 00:00 Nacht / 06:00 Tag',
  reitstallP71GlowAt(18.99) === 0.35 && reitstallP71GlowAt(19) === 2.2
  && reitstallP71GlowAt(0) === 2.2 && reitstallP71GlowAt(6) === 0.35);
check('Regel Glow: NaN/undefined faellt auf Tag 0,35, 36:00 = 12:00 Tag, -1 = 23:00 Nacht',
  reitstallP71GlowAt(NaN) === 0.35 && reitstallP71GlowAt(undefined) === 0.35
  && reitstallP71GlowAt(36) === 0.35 && reitstallP71GlowAt(-1) === 2.2);
const root2 = createReitstallP71();
const updDay = updateReitstallP71(root2, 0.016, 12, 0);
check('Update Tag (elapsed 0): 2 Glow-Flaechen, Glow exakt 0,35, Puls 0',
  updDay.glowFaces === 2 && updDay.glowIntensity === 0.35
  && updDay.baseIntensity === 0.35 && updDay.pulse === 0);
check('Update Tag: Leuchten-Material exakt 0,35',
  root2.userData.lampMaterials.every((m) => m.emissiveIntensity === 0.35));
const updPulse = updateReitstallP71(root2, 0.016, 12, 0.5);
check('Puls: elapsed 0,5 s aendert den Pegel im Tagband 0,20..0,50 (Basis 0,35 +- 0,15)',
  updPulse.glowIntensity !== updDay.glowIntensity
  && updPulse.glowIntensity >= 0.2 && updPulse.glowIntensity <= 0.5
  && Math.abs(updPulse.pulse) <= 0.15 && Number.isFinite(updPulse.glowIntensity));
const updNight = updateReitstallP71(root2, 0.016, 22, 0);
check('Update Nacht (elapsed 0): Glow exakt 2,2 auf der Leuchten-Liste',
  updNight.glowIntensity === 2.2 && updNight.glowFaces === 2
  && root2.userData.lampMaterials.every((m) => m.emissiveIntensity === 2.2));
const updNightPulse = updateReitstallP71(root2, 0.016, 22, 1.25);
check('Puls Nacht: Pegel bleibt im Band 2,05..2,35 und endlich',
  updNightPulse.glowIntensity >= 2.05 && updNightPulse.glowIntensity <= 2.35
  && Number.isFinite(updNightPulse.glowIntensity));
let updNaN = null;
let updNaNThrew = false;
try { updNaN = updateReitstallP71(root2, NaN, NaN, NaN); } catch { updNaNThrew = true; }
check('Update NaN: ohne Wurf, Tag-Glow 0,35, Puls 0 und endlich',
  !updNaNThrew && updNaN.glowIntensity === 0.35 && updNaN.pulse === 0
  && [updNaN.glowIntensity, updNaN.baseIntensity, updNaN.pulse].every(Number.isFinite));
const updNeg = updateReitstallP71(root2, 0.016, 12, -3);
check('Update negativ elapsed: endlich, Tagband 0,20..0,50 (kein Wurf, kein NaN)',
  Number.isFinite(updNeg.glowIntensity) && updNeg.glowIntensity >= 0.2 && updNeg.glowIntensity <= 0.5);
const updNull = updateReitstallP71(null, 0.016, 22, 0);
check('Update ohne Baum: Zaehler 0, Nacht-Regel 2,2 trotzdem zurueckgegeben',
  updNull.glowFaces === 0 && updNull.glowIntensity === 2.2);
const updUndef = updateReitstallP71(undefined, undefined, undefined, undefined);
check('Update undefined: NaN-sicher ohne Wurf, Tag 0,35',
  updUndef.glowFaces === 0 && updUndef.glowIntensity === 0.35);

/* ---------- Disjunktheit: Gleis, Fahrbahnen, Haeuser, Baeume, Felder (live) ---------- */
const rectItems = allDefs.map((d) => [d.id, rectOf(d.x, d.z, d.footprint.hw, d.footprint.hd)]);
for (const [label, r] of rectItems) {
  check(`Gleis frei: ${label} >= 4,5 m ab Gleisachse (Fussabdruck-Kante)`,
    rectSegDist(r, trackSeg) >= C.clearance.minTrackClearM);
}
for (const [label, r] of rectItems) {
  check(`Fahrbahnen frei: ${label} >= 4,5 m ab jeder Fahrbahn-Mittellinie (Kante)`,
    roads.length > 0 && roads.every((rd) => rectSegDist(r, rd) >= C.clearance.minRoadClearM));
}
const houses = generateHouses();
const trees = generateTrees(houses);
const fields = generateFields();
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
check('Baeume frei: kein Stamm im Umkreis der P71-Fussabdruecke (>= 2,0 m)',
  rectItems.every(([, r]) => trees.every((t) => rectPointDist(r, t.x, t.z) >= 2.0)));
check('Felder frei: kein P71-Fussabdruck auf einem Acker',
  rectItems.every(([, r]) => fields.every((f) => rectsDisjoint(r, rectOf(f.x, f.z, f.w / 2, f.d / 2)))));
check('Kernrechtecke frei: Anlage nicht in Kern, Campus oder Gewerbe',
  rectsDisjoint(rectItems[0][1], HESEPE_WORLD.coreRect)
  && rectsDisjoint(rectItems[0][1], HESEPE_WORLD.campusRect)
  && rectsDisjoint(rectItems[0][1], HESEPE_WORLD.gewerbeRect));

/* ---------- Einbindung in buildHesepeWorld, Tick & eigene counts ---------- */
const obstacles = [];
const blockers = [];
const world = buildHesepeWorld({
  addObstacle: (x, z, r) => obstacles.push({ x, z, r }),
  addBulliBlocker: (x, z, r) => blockers.push({ x, z, r })
});
check('Return-Objekt: reitstallP71 ist die gebaute Gruppe',
  !!world.reitstallP71 && world.reitstallP71.name === 'hesepe-reitstall-p71');
check('Weltgruppe enthaelt die P71-Gruppe als Kind',
  world.group.children.includes(world.reitstallP71));
check('Welt-P71-Gruppe: 11 Kinder, 46 Meshes, isDynamicEffect',
  world.reitstallP71.children.length === 11
  && findAll(world.reitstallP71, (o) => o.isMesh === true).length === 46
  && world.reitstallP71.userData.isDynamicEffect === true);
check('Weltgruppe: P71 ohne PointLights',
  findAll(world.reitstallP71, (o) => o.isPointLight === true).length === 0);
check('counts (nur eigene): reitstallP71/stables/paddockFences/corrals/arenas/mountingBlocks/saddleSheds/manureHeaps je 1',
  world.counts.reitstallP71 === 1 && world.counts.stablesP71 === 1
  && world.counts.paddockFencesP71 === 1 && world.counts.corralsP71 === 1
  && world.counts.arenasP71 === 1 && world.counts.mountingBlocksP71 === 1
  && world.counts.saddleShedsP71 === 1 && world.counts.manureHeapsP71 === 1);
check('counts (nur eigene): troughs 2 / yardLamps 2 / boxes 46',
  world.counts.troughsP71 === 2 && world.counts.yardLampsP71 === 2
  && world.counts.reitstallBoxesP71 === 46);
check('Hindernis-Kreise: Stall, Schuppen und beide Leuchten registriert',
  obstacles.some((o) => dist(o.x, o.z, L.stable.x, L.stable.z) < 0.01 && o.r === 3.5)
  && obstacles.some((o) => dist(o.x, o.z, L.shed.x, L.shed.z) < 0.01 && o.r === 1.8)
  && L.lamps.every((d) => obstacles.some((o) => dist(o.x, o.z, d.x, d.z) < 0.01 && o.r === 0.3)));
check('Bulli-Blocker: Stall, Schuppen und beide Leuchten registriert',
  blockers.some((o) => dist(o.x, o.z, L.stable.x, L.stable.z) < 0.01 && o.r === 3.7)
  && blockers.some((o) => dist(o.x, o.z, L.shed.x, L.shed.z) < 0.01 && o.r === 2.0)
  && L.lamps.every((d) => blockers.some((o) => dist(o.x, o.z, d.x, d.z) < 0.01 && o.r === 0.5)));
world.tick(0.016, { hour: 12, elapsed: 0 });
check('Tick Tag: Leuchtenkoepfe exakt 0,35 (elapsed 0)',
  world.reitstallP71.userData.lampMaterials.every((m) => near(m.emissiveIntensity, 0.35)));
world.tick(0, { hour: 22, elapsed: 0.5 });
check('Tick Nacht: Leuchtenkoepfe im Nachtband 2,05..2,35',
  world.reitstallP71.userData.lampMaterials.every(
    (m) => m.emissiveIntensity >= 2.05 && m.emissiveIntensity <= 2.35));
let tickNaNOk = true;
try { world.tick(NaN, { hour: NaN, elapsed: NaN }); } catch { tickNaNOk = false; }
check('Tick NaN: laeuft ohne Wurf, Materialien bleiben endlich',
  tickNaNOk
  && world.reitstallP71.userData.lampMaterials.every((m) => Number.isFinite(m.emissiveIntensity)));

/* ---------- Quellen-Hygiene (LF, keine internen Markierungen) ---------- */
const src = readFileSync(new URL('../src/hesepe_world.js', import.meta.url), 'utf8');
const p71Start = src.indexOf('Grafik-Detail Pfeiler 71');
const p71End = src.indexOf('export function buildHesepeWorld');
const p71Section = p71Start >= 0 && p71End > p71Start ? src.slice(p71Start, p71End) : '';
check('Quelle: P71-Abschnitt gefunden', p71Section.length > 8000);
check('Quelle: reine LF-Zeilenenden in der Quelldatei', !src.includes('\r\n') && !src.includes('\r'));
const badMark1 = ['l', 'o', 'c', '-'].join('');
const badMark2 = ['w', 't', '-'].join('');
check('Quelle: keine internen Orts-/Zweig-Markierungen im P71-Abschnitt',
  !p71Section.includes(badMark1) && !p71Section.includes(badMark2));
check('Quelle: 0 PointLight-Konstruktoren in hesepe_world.js',
  (src.match(/new THREE\.PointLight/g) || []).length === 0);
check('Quelle: P71-Exporte im Quelltext vorhanden',
  /export const REITSTALL_P71_CFG/.test(src)
  && /export const REITSTALL_P71_LAYOUT/.test(src)
  && /export function createReitstallP71\(heightAt = groundHeightAt\)/.test(src)
  && /export function updateReitstallP71\(p71, step, hour, elapsed\)/.test(src)
  && /export function reitstallP71GlowAt\(hour\)/.test(src));
check('Quelle: Tick-Einbindung vorhanden',
  src.includes('updateReitstallP71(reitstallP71, step, ctx.hour, elapsed)'));
check('Quelle: Bau-, counts- und Return-Einbindung vorhanden',
  src.includes('createReitstallP71(groundHeightAt)')
  && src.includes('reitstallP71: 1,')
  && src.includes('yardLampsP71: REITSTALL_P71_LAYOUT.lamps.length')
  && src.includes('reitstallBoxesP71: REITSTALL_P71_CFG.boxes')
  && src.includes('reitstallP71,'));

console.log(`\nErgebnis P71: ${passed} PASS, ${failed} FAIL`);
if (failed > 0) process.exitCode = 1;

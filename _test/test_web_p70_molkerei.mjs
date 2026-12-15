/* Web-Grafik-Pfeiler 70: Molkerei (src/hesepe_world.js), exakt nach
   gta_ps2_gfx_molkerei_p70.h (46 Boxen: 10 Halle, 9 Rampe,
   3 Tankbucht, 3 Kessel, 5 Buero, 16 Hof). Geprueft werden:
   Masse, Mitten und Farben jeder Box gegen die Header-Tabelle
   (Web-x = PS2-x, Web-z = -PS2-y), Terrain (groundHeightAt und
   eigene heightAt-Funktionen), Glow-Schaltung Tag/Nacht mit
   elapsed-Puls, 0 neue PointLights sowie die Welt-Integration
   (Tick, counts, Hindernis-Kreise).
   Robust gebaut: keine festen Nachbarn. Der Test behauptet
   weder Abstände zu einzelnen Nachbar-Pfeilern noch
   Welt-Gesamtbudgets (Mesh-/Hindernis-Zaehler aller Pfeiler);
   Abstände rechnet er aus den exportierten Strassen- und
   Gleisdaten derselben Datei und vergleicht sie nur mit den
   Schwellen der eigenen CFG. */
import {
  HESEPE_ROADS, HESEPE_WORLD, MOLKEREI_P70_CFG, MOLKEREI_P70_LAYOUT,
  RESIDENTIAL_STREETS, buildHesepeWorld, createMolkereiP70,
  groundHeightAt, molkereiP70GlowAt, updateMolkereiP70
} from '../src/hesepe_world.js';

let passed = 0;
let failed = 0;
function check(name, cond) {
  if (cond) { passed++; console.log(`PASS ${name}`); }
  else { failed++; console.log(`FAIL ${name}`); }
}
const approx = (a, b, eps = 1e-6) => Math.abs(a - b) <= eps;
const dist = (ax, az, bx, bz) => Math.hypot(ax - bx, az - bz);
function distToSegment(px, pz, x0, z0, x1, z1) {
  const dx = x1 - x0;
  const dz = z1 - z0;
  const len2 = dx * dx + dz * dz || 1;
  const t = Math.max(0, Math.min(1, ((px - x0) * dx + (pz - z0) * dz) / len2));
  return dist(px, pz, x0 + dx * t, z0 + dz * t);
}
function distPointToRect(px, pz, r) {
  const dx = Math.max(r.x0 - px, 0, px - r.x1);
  const dz = Math.max(r.z0 - pz, 0, pz - r.z1);
  return Math.hypot(dx, dz);
}
function rectsOverlap(a, b) {
  return a.x0 <= b.x1 && a.x1 >= b.x0 && a.z0 <= b.z1 && a.z1 >= b.z0;
}
function segSegDist(x0, z0, x1, z1, x2, z2, x3, z3) {
  const orient = (ax, az, bx, bz, cx, cz) => (bx - ax) * (cz - az) - (bz - az) * (cx - ax);
  const d1 = orient(x2, z2, x3, z3, x0, z0);
  const d2 = orient(x2, z2, x3, z3, x1, z1);
  const d3 = orient(x0, z0, x1, z1, x2, z2);
  const d4 = orient(x0, z0, x1, z1, x3, z3);
  if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0))) return 0;
  return Math.min(
    distToSegment(x0, z0, x2, z2, x3, z3), distToSegment(x1, z1, x2, z2, x3, z3),
    distToSegment(x2, z2, x0, z0, x1, z1), distToSegment(x3, z3, x0, z0, x1, z1));
}
function distRectToSegment(r, x0, z0, x1, z1) {
  if (distPointToRect(x0, z0, r) === 0 || distPointToRect(x1, z1, r) === 0) return 0;
  const edges = [
    [r.x0, r.z0, r.x1, r.z0], [r.x1, r.z0, r.x1, r.z1],
    [r.x1, r.z1, r.x0, r.z1], [r.x0, r.z1, r.x0, r.z0]
  ];
  let m = Infinity;
  for (const [ex0, ez0, ex1, ez1] of edges) m = Math.min(m, segSegDist(x0, z0, x1, z1, ex0, ez0, ex1, ez1));
  return m;
}
function findAll(root, pred) {
  const out = [];
  root.traverse((o) => { if (pred(o)) out.push(o); });
  return out;
}
const byName = (root, name) => findAll(root, (o) => o.name === name)[0] || null;
const hexOf = (r, g, b) => ((r << 16) + (g << 8) + b);

/* ---------- CFG-Sollwerte (Header-Budget) ---------- */
const C = MOLKEREI_P70_CFG;
check('CFG: genau 46 Boxen (10/9/3/3/5/16, Glow 4)',
  C.boxes.total === 46 && C.boxes.hall === 10 && C.boxes.ramp === 9
  && C.boxes.tanker === 3 && C.boxes.boiler === 3 && C.boxes.office === 5
  && C.boxes.yard === 16 && C.boxes.glow === 4);
check('CFG: 6 Milchkanne, 6 Kisten, 5 Zaunfelder, 2 Leuchten',
  C.ramp.canCount === 6 && C.yard.crateCount === 6
  && C.yard.fencePanelCount === 5 && C.lamps.count === 2);
check('CFG: Spieler-Referenz 1,75 m', C.reference.playerH === 1.75);
check('CFG: Schornstein-Kappe Oberkante genau 6,50 m',
  C.boiler.capTopY === 6.5 && C.boiler.totalH === 6.5);
check('CFG: Leuchtenkopf 3,20..3,42 m',
  C.lamps.headY0 === 3.2 && C.lamps.headY1 === 3.42 && C.lamps.totalH === 3.42);
check('CFG: Buero-Fenster 1,40..2,40 m, Schild 2,45..2,75 m',
  C.office.windowBottomY === 1.4 && C.office.windowTopY === 2.4
  && C.office.signBottomY === 2.45 && C.office.signTopY === 2.75);
check('CFG: Abstands-Schwellen 4,5 m / 11 m / 25 m',
  C.clearance.minRoadClearM === 4.5 && C.clearance.minRailClearM === 11
  && C.clearance.minPillarCenterM === 25);

/* ---------- Soll-Tabelle aus dem PS2-Header ----------
   [Name, Untergruppe, w,h,d, dx,cy,dz, r,g,b, glow]
   dx/dz gegen die Gruppenmitte (Web-z gespiegelt). */
const EXPECTED = [
  ['molkerei-p70-sockel', 'molkerei-haupthalle-p70', 14.6, 0.3, 10.6, 0, 0.15, 0, 168, 166, 158, 0],
  ['molkerei-p70-koerper', 'molkerei-haupthalle-p70', 14, 4.2, 10, 0, 2.4, 0, 238, 236, 228, 0],
  ['molkerei-p70-dachplatte', 'molkerei-haupthalle-p70', 14.8, 0.3, 10.8, 0, 4.65, 0, 96, 104, 116, 0],
  ['molkerei-p70-laderampe', 'molkerei-haupthalle-p70', 10, 1.0, 1.7, 0, 0.5, 6.15, 196, 198, 192, 0],
  ['molkerei-p70-vordach', 'molkerei-haupthalle-p70', 10.8, 0.15, 2.8, 0, 3.125, 6.4, 150, 168, 150, 0],
  ['molkerei-p70-vordach-stuetze-west', 'molkerei-haupthalle-p70', 0.18, 2.05, 0.18, -4.6, 2.025, 6.6, 90, 96, 102, 0],
  ['molkerei-p70-vordach-stuetze-ost', 'molkerei-haupthalle-p70', 0.18, 2.05, 0.18, 4.6, 2.025, 6.6, 90, 96, 102, 0],
  ['molkerei-p70-schiebetor', 'molkerei-haupthalle-p70', 4.4, 1.5, 0.16, 0, 1.75, 5.08, 70, 96, 120, 0],
  ['molkerei-p70-laufschiene', 'molkerei-haupthalle-p70', 5.2, 0.15, 0.12, 0, 2.575, 5.1, 60, 64, 70, 0],
  ['molkerei-p70-fensterband', 'molkerei-haupthalle-p70', 2, 1.0, 0.16, 5.5, 2.1, 5.08, 180, 220, 230, 0],
  ['molkerei-p70-stufe-1', 'molkerei-milchkanne-rampe-p70', 6, 0.75, 1, 0, 0.375, -0.5, 188, 190, 184, 0],
  ['molkerei-p70-stufe-2', 'molkerei-milchkanne-rampe-p70', 6, 0.5, 1, 0, 0.25, 0.5, 196, 198, 192, 0],
  ['molkerei-p70-stufe-3', 'molkerei-milchkanne-rampe-p70', 6, 0.25, 1, 0, 0.125, 1.5, 204, 206, 200, 0],
  ['molkerei-p70-milchkanne-1', 'molkerei-milchkanne-rampe-p70', 0.52, 0.85, 0.52, -2, 1.425, -2.2, 190, 195, 200, 0],
  ['molkerei-p70-milchkanne-2', 'molkerei-milchkanne-rampe-p70', 0.52, 0.85, 0.52, 2, 1.425, -2.2, 205, 210, 215, 0],
  ['molkerei-p70-milchkanne-3', 'molkerei-milchkanne-rampe-p70', 0.52, 0.85, 0.52, -1.5, 1.175, -0.5, 190, 195, 200, 0],
  ['molkerei-p70-milchkanne-4', 'molkerei-milchkanne-rampe-p70', 0.52, 0.85, 0.52, 1.5, 1.175, -0.5, 205, 210, 215, 0],
  ['molkerei-p70-milchkanne-5', 'molkerei-milchkanne-rampe-p70', 0.52, 0.85, 0.52, 0, 0.925, 0.5, 190, 195, 200, 0],
  ['molkerei-p70-milchkanne-6', 'molkerei-milchkanne-rampe-p70', 0.52, 0.85, 0.52, 0, 0.675, 1.5, 205, 210, 215, 0],
  ['molkerei-p70-tankplatte', 'molkerei-tankwagen-bucht-p70', 13, 0.12, 8, 0, 0.06, 0, 196, 198, 192, 0],
  ['molkerei-p70-puffer-west', 'molkerei-tankwagen-bucht-p70', 0.36, 1.0, 0.36, -4, 0.62, 3.2, 230, 190, 40, 0],
  ['molkerei-p70-puffer-ost', 'molkerei-tankwagen-bucht-p70', 0.36, 1.0, 0.36, 4, 0.62, 3.2, 230, 190, 40, 0],
  ['molkerei-p70-kesselkoerper', 'molkerei-kessel-p70', 4, 2.6, 3.6, 0, 1.3, 0.5, 150, 110, 90, 0],
  ['molkerei-p70-schornstein', 'molkerei-kessel-p70', 0.9, 3.6, 0.9, 0, 4.4, -0.5, 170, 90, 70, 0],
  ['molkerei-p70-schornstein-kappe', 'molkerei-kessel-p70', 1.2, 0.3, 1.2, 0, 6.35, -0.5, 60, 60, 64, 0],
  ['molkerei-p70-buero-koerper', 'molkerei-buero-p70', 6, 2.8, 4.4, 0, 1.4, 0, 232, 224, 200, 0],
  ['molkerei-p70-buero-dach', 'molkerei-buero-p70', 6.4, 0.2, 4.8, 0, 2.9, 0, 80, 84, 90, 0],
  ['molkerei-p70-buero-tuer', 'molkerei-buero-p70', 1.1, 1.8, 0.16, 1.2, 1.1, 2.28, 120, 84, 50, 0],
  ['molkerei-p70-buero-fenster', 'molkerei-buero-p70', 2.2, 1.0, 0.16, -1.6, 1.9, 2.28, 255, 220, 150, 1],
  ['molkerei-p70-buero-schild', 'molkerei-buero-p70', 2.8, 0.3, 0.16, -1.6, 2.6, 2.28, 255, 200, 90, 1],
  ['molkerei-p70-kiste-a-unten', 'molkerei-hof-p70', 1.8, 0.7, 1.4, -14, 0.35, 6.5, 170, 130, 80, 0],
  ['molkerei-p70-kiste-a-oben', 'molkerei-hof-p70', 1.6, 0.7, 1.24, -14, 1.05, 6.5, 184, 144, 94, 0],
  ['molkerei-p70-kiste-b-unten', 'molkerei-hof-p70', 1.8, 0.7, 1.4, 10, 0.47, 7.5, 170, 130, 80, 0],
  ['molkerei-p70-kiste-b-oben', 'molkerei-hof-p70', 1.6, 0.7, 1.24, 10, 1.17, 7.5, 184, 144, 94, 0],
  ['molkerei-p70-kiste-c-unten', 'molkerei-hof-p70', 1.8, 0.7, 1.4, -17, 0.35, -2, 170, 130, 80, 0],
  ['molkerei-p70-kiste-c-oben', 'molkerei-hof-p70', 1.6, 0.7, 1.24, -17, 1.05, -2, 184, 144, 94, 0],
  ['molkerei-p70-zaun-nord', 'molkerei-hof-p70', 38, 1.7, 0.08, 0, 0.85, -14, 96, 110, 104, 0],
  ['molkerei-p70-zaun-sued-west', 'molkerei-hof-p70', 17, 1.7, 0.08, -10.5, 0.85, 14, 96, 110, 104, 0],
  ['molkerei-p70-zaun-sued-ost', 'molkerei-hof-p70', 17, 1.7, 0.08, 10.5, 0.85, 14, 96, 110, 104, 0],
  ['molkerei-p70-zaun-ost', 'molkerei-hof-p70', 0.08, 1.7, 27.92, 19, 0.85, 0, 96, 110, 104, 0],
  ['molkerei-p70-zaun-west', 'molkerei-hof-p70', 0.08, 1.7, 27.92, -19, 0.85, 0, 96, 110, 104, 0],
  ['molkerei-p70-tor', 'molkerei-hof-p70', 4, 1.7, 0.08, 0, 0.85, 14, 52, 96, 150, 0],
  ['molkerei-p70-hofleuchte-1-mast', 'molkerei-hofleuchte-1-p70', 0.14, 3.2, 0.14, 0, 1.6, 0, 70, 74, 80, 0],
  ['molkerei-p70-hofleuchte-1-armatur', 'molkerei-hofleuchte-1-p70', 0.44, 0.22, 0.44, 0, 3.31, 0, 255, 238, 200, 1],
  ['molkerei-p70-hofleuchte-2-mast', 'molkerei-hofleuchte-2-p70', 0.14, 3.2, 0.14, 0, 1.6, 0, 70, 74, 80, 0],
  ['molkerei-p70-hofleuchte-2-armatur', 'molkerei-hofleuchte-2-p70', 0.44, 0.22, 0.44, 0, 3.31, 0, 255, 238, 200, 1]
];
check('Soll-Tabelle hat genau 46 Zeilen', EXPECTED.length === 46);

/* ---------- Gruppe, Zaehlung und Box-Geometrie ---------- */
const root = createMolkereiP70();
check('Gruppenname ist hesepe-molkerei-p70', root.name === 'hesepe-molkerei-p70');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 8 Untergruppen', root.children.length === 8);
check('userData.boxCount ist 46', root.userData.boxCount === 46);
check('userData.groupCount stimmt mit Kindern ueberein',
  root.userData.groupCount === root.children.length);
check('Tankbucht-Zaehler im userData (10/9/3/3/5/12)',
  root.userData.hallBoxCount === 10 && root.userData.rampBoxCount === 9
  && root.userData.tankerBoxCount === 3 && root.userData.boilerBoxCount === 3
  && root.userData.officeBoxCount === 5 && root.userData.yardBoxCount === 12);
check('userData: 6 Kannen, 6 Kisten, 5 Zaunfelder, 1 Tor, 2 Leuchten, 4 Glow',
  root.userData.milkCanCount === 6 && root.userData.crateCount === 6
  && root.userData.fencePanelCount === 5 && root.userData.gateCount === 1
  && root.userData.lampCount === 2 && root.userData.glowBoxCount === 4);
const p70Boxes = findAll(root, (o) => o.isMesh && o.name.startsWith('molkerei-p70-'));
check('genau 46 benannte Box-Meshes im Baum', p70Boxes.length === 46);
check('Summe der Untergruppen-Kinder ist 46',
  root.children.reduce((n, g) => n + g.children.length, 0) === 46);
check('keine weiteren Meshes in der Gruppe (keine Zusatz-Boxen)',
  findAll(root, (o) => o.isMesh).length === 46);
check('0 PointLights in der Molkerei-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt sind keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
check('genau 4 Glow-Boxen markiert',
  findAll(root, (o) => o.userData && o.userData.isMolkereiP70Glow === true).length === 4);
check('alle Knoten sind isDynamicEffect',
  findAll(root, () => true).every((o) => o.userData.isDynamicEffect === true));

/* ---------- Jede Box gegen die Header-Tabelle ---------- */
for (const [name, subName, w, h, d, dx, cy, dz, r, g, b, glow] of EXPECTED) {
  const m = byName(root, name);
  check(`${name}: vorhanden`, !!m);
  if (!m) continue;
  const gp = m.geometry && m.geometry.parameters ? m.geometry.parameters : {};
  check(`${name}: Masse ${w} x ${h} x ${d} m`,
    approx(gp.width, w, 1e-9) && approx(gp.height, h, 1e-9) && approx(gp.depth, d, 1e-9));
  check(`${name}: Mitte dx=${dx} cy=${cy} dz=${dz} in ${subName}`,
    m.parent && m.parent.name === subName
    && approx(m.position.x, dx, 1e-9) && approx(m.position.y, cy, 1e-9) && approx(m.position.z, dz, 1e-9));
  check(`${name}: Farbe rgb(${r},${g},${b}), Glow=${glow}`,
    !!m.material && m.material.color && m.material.color.getHex() === hexOf(r, g, b)
    && (m.userData.isMolkereiP70Glow === true) === (glow === 1));
  if (glow === 1) {
    check(`${name}: Glow-Hoehenfenster unten/oben`,
      approx(m.userData.bottomY, cy - h / 2, 1e-9) && approx(m.userData.topY, cy + h / 2, 1e-9)
      && m.castShadow === false);
  }
}
const capBox = byName(root, 'molkerei-p70-schornstein-kappe');
check('Schornstein-Kappe: Oberkante exakt 6,50 m ueber Grund',
  !!capBox && approx(capBox.position.y + capBox.geometry.parameters.height / 2, 6.5, 1e-9));
const owBox = byName(root, 'molkerei-p70-buero-fenster');
check('Buero-Fenster: userData 1,40..2,40 m',
  !!owBox && approx(owBox.userData.bottomY, 1.4, 1e-9) && approx(owBox.userData.topY, 2.4, 1e-9));
const osBox = byName(root, 'molkerei-p70-buero-schild');
check('Buero-Schild: userData 2,45..2,75 m',
  !!osBox && approx(osBox.userData.bottomY, 2.45, 1e-9) && approx(osBox.userData.topY, 2.75, 1e-9));

/* ---------- Untergruppen-userData gegen das Layout ---------- */
const L = MOLKEREI_P70_LAYOUT;
const subDefs = [
  ['molkerei-haupthalle-p70', L.hall], ['molkerei-milchkanne-rampe-p70', L.ramp],
  ['molkerei-tankwagen-bucht-p70', L.tanker], ['molkerei-kessel-p70', L.boiler],
  ['molkerei-buero-p70', L.office], ['molkerei-hof-p70', L.site],
  ['molkerei-hofleuchte-1-p70', L.lamps[0]], ['molkerei-hofleuchte-2-p70', L.lamps[1]]
];
for (const [gname, def] of subDefs) {
  const g = byName(root, gname);
  check(`${gname}: Untergruppe vorhanden`, !!g);
  if (!g) continue;
  check(`${gname}: userData id/x/z/ry aus Layout`,
    g.userData.id === def.id && g.userData.x === def.x && g.userData.z === def.z
    && g.userData.ry === def.ry && g.userData.isMolkereiP70 === true
    && typeof g.userData.kind === 'string' && typeof g.userData.label === 'string');
  check(`${gname}: userData.groundY == groundHeightAt`,
    g.userData.groundY === groundHeightAt(def.x, def.z));
  check(`${gname}: Fussabdruck hw/hd und footprintR aus Layout`,
    g.userData.footprint && g.userData.footprint.hw === def.footprint.hw
    && g.userData.footprint.hd === def.footprint.hd
    && g.userData.footprintR === def.footprintR
    && approx(def.footprintR, Math.hypot(def.footprint.hw, def.footprint.hd), 0.03));
}

/* ---------- Terrain: echte groundHeightAt und eigene Funktionen ---------- */
check('Wurzel steht auf groundHeightAt der Anlagenmitte',
  root.position.y === groundHeightAt(L.site.x, L.site.z));
check('alle Untergruppen-Welt-Y == groundHeightAt(def)',
  subDefs.every(([gname, def]) => {
    const g = byName(root, gname);
    return !!g && g.getWorldPosition(new g.position.constructor()).y === groundHeightAt(def.x, def.z);
  }));
const raised = createMolkereiP70(() => 7);
check('konstante heightAt 7: Wurzel und alle Untergruppen auf y = 7',
  raised.position.y === 7 && raised.children.every((g) => {
    const v = new g.position.constructor();
    raised.updateMatrixWorld(true);
    g.getWorldPosition(v);
    return Math.abs(v.y - 7) < 1e-9;
  }));
check('konstante heightAt 7: Kessel-Oberkante bei 13,50 m welt',
  (() => {
    const cap = byName(raised, 'molkerei-p70-schornstein-kappe');
    const v = new cap.position.constructor();
    raised.updateMatrixWorld(true);
    cap.getWorldPosition(v);
    return Math.abs(v.y + 0.15 - 13.5) < 1e-9;
  })());
const slopeAt = (x, z) => x * 0.01 + z * 0.001;
const sloped = createMolkereiP70(slopeAt);
check('geneigte heightAt: jede Untergruppe exakt auf slopeAt(def)',
  sloped.children.every((g) => {
    const v = new g.position.constructor();
    sloped.updateMatrixWorld(true);
    g.getWorldPosition(v);
    return Math.abs(v.y - slopeAt(g.userData.x, g.userData.z)) < 1e-9
      && Math.abs(g.userData.groundY - slopeAt(g.userData.x, g.userData.z)) < 1e-12;
  }));
const fallback = createMolkereiP70('keine-funktion');
check('Nicht-Funktion heightAt faellt auf groundHeightAt zurueck',
  fallback.children.every((g) => g.userData.groundY === groundHeightAt(g.userData.x, g.userData.z)));

/* ---------- Abstände aus den Weltdaten (keine festen Nachbarn) ---------- */
const rectOf = (def) => ({
  x0: def.x - def.footprint.hw, x1: def.x + def.footprint.hw,
  z0: def.z - def.footprint.hd, z1: def.z + def.footprint.hd
});
const allDefs = [L.site, L.hall, L.ramp, L.tanker, L.boiler, L.office, ...L.lamps];
for (const def of allDefs) {
  let minRoad = Infinity;
  for (const r of HESEPE_ROADS) minRoad = Math.min(minRoad, distToSegment(def.x, def.z, r.x0, r.z0, r.x1, r.z1));
  check(`${def.id}: roadDistM stimmt mit HESEPE_ROADS (tol 0,6)`,
    Math.abs(minRoad - def.roadDistM) <= 0.6);
  check(`${def.id}: trackDistM == |x - railX| (tol 0,6)`,
    Math.abs(Math.abs(def.x - HESEPE_WORLD.railX) - def.trackDistM) <= 0.6);
  const rect = rectOf(def);
  let minEdgeRoad = Infinity;
  for (const r of HESEPE_ROADS) minEdgeRoad = Math.min(minEdgeRoad, distRectToSegment(rect, r.x0, r.z0, r.x1, r.z1));
  let minEdgeRes = Infinity;
  for (const r of RESIDENTIAL_STREETS) minEdgeRes = Math.min(minEdgeRes, distRectToSegment(rect, r.x0, r.z0, r.x1, r.z1));
  check(`${def.id}: Fussabdruck-Kante >= 4,5 m ab jeder Fahrbahnmitte`,
    minEdgeRoad >= C.clearance.minRoadClearM && minEdgeRes >= C.clearance.minRoadClearM);
  const railEdge = HESEPE_WORLD.railX < rect.x0 ? rect.x0 - HESEPE_WORLD.railX : HESEPE_WORLD.railX - rect.x1;
  check(`${def.id}: Fussabdruck-Kante >= 11 m ab Gleisachse`,
    railEdge >= C.clearance.minRailClearM);
}
const siteRect = rectOf(L.site);
check('Anlagen-Rechteck liegt ausserhalb der LAB-Kernflaeche (coreRect)',
  !rectsOverlap(siteRect, HESEPE_WORLD.coreRect));
check('alle Untergruppen-Rechtecke liegen im Anlagen-Rechteck',
  allDefs.slice(1).every((def) => {
    const r = rectOf(def);
    return r.x0 >= siteRect.x0 - 1e-9 && r.x1 <= siteRect.x1 + 1e-9
      && r.z0 >= siteRect.z0 - 1e-9 && r.z1 <= siteRect.z1 + 1e-9;
  }));

/* ---------- Glow-Schaltung Tag / Nacht mit elapsed-Puls ---------- */
check('GlowAt 12:00 ist Tag (0,35)', molkereiP70GlowAt(12) === 0.35);
check('GlowAt 18:59 ist noch Tag (0,35)', molkereiP70GlowAt(18.99) === 0.35);
check('GlowAt 19:00 ist Nacht (2,2)', molkereiP70GlowAt(19) === 2.2);
check('GlowAt 3:00 ist Nacht (2,2)', molkereiP70GlowAt(3) === 2.2);
check('GlowAt 6:00 ist Tag (0,35)', molkereiP70GlowAt(6) === 0.35);
check('GlowAt ohne Stunde ist Tag (0,35)', molkereiP70GlowAt(undefined) === 0.35);
check('GlowAt NaN ist Tag (0,35)', molkereiP70GlowAt(NaN) === 0.35);
const glowMats = () => [
  ...root.userData.windowMaterials,
  ...root.userData.signMaterials,
  ...root.userData.lampMaterials
];
let upd = updateMolkereiP70(root, 0.016, 12, 0);
check('update(12, elapsed 0) schaltet 4 Glow-Boxen auf 0,35',
  upd.glowFaces === 4 && upd.baseIntensity === 0.35 && upd.pulse === 0
  && approx(upd.glowIntensity, 0.35, 1e-12)
  && glowMats().every((m) => m.emissiveIntensity === 0.35));
upd = updateMolkereiP70(root, 999, 20, 0);
check('update(20, elapsed 0) schaltet 4 Glow-Boxen auf 2,2 (step egal)',
  upd.glowFaces === 4 && upd.baseIntensity === 2.2 && approx(upd.glowIntensity, 2.2, 1e-12)
  && glowMats().every((m) => m.emissiveIntensity === 2.2));
upd = updateMolkereiP70(root, 0.016, 12, Math.PI / 2 / 2.1);
check('update-Puls bei elapsed=pi/4,2 ist Basis + 0,15',
  approx(upd.pulse, 0.15, 1e-9) && approx(upd.glowIntensity, 0.5, 1e-9)
  && glowMats().every((m) => Math.abs(m.emissiveIntensity - 0.5) < 1e-9));
upd = updateMolkereiP70(root, 0.016, undefined, undefined);
check('update ohne Stunde/elapsed faellt auf Tag 0,35 zurueck',
  upd.glowFaces === 4 && approx(upd.glowIntensity, 0.35, 1e-12));
upd = updateMolkereiP70(null, 0.016, 20, 0);
check('update(null) zaehlt 0, liefert aber die Nacht-Regel 2,2',
  upd.glowFaces === 0 && upd.baseIntensity === 2.2 && approx(upd.glowIntensity, 2.2, 1e-12));
upd = updateMolkereiP70(undefined, 0.016, 12, 0);
check('update(undefined) zaehlt 0, liefert die Tag-Regel 0,35',
  upd.glowFaces === 0 && approx(upd.glowIntensity, 0.35, 1e-12));

/* ---------- Welt-Integration (nur eigene counts, keine Gesamtbudgets) ---------- */
const obstacles = [];
const world = buildHesepeWorld({
  addObstacle: (x, z, r) => obstacles.push({ x, z, r })
});
check('Return enthaelt molkereiP70', !!world.molkereiP70);
check('Welt-Molkerei: Name + 8 Untergruppen + 46 Boxen',
  world.molkereiP70.name === 'hesepe-molkerei-p70'
  && world.molkereiP70.children.length === 8
  && findAll(world.molkereiP70, (o) => o.isMesh).length === 46);
check('Welt-Molkerei ist isDynamicEffect', world.molkereiP70.userData.isDynamicEffect === true);
check('0 PointLights in der Welt-Molkerei',
  findAll(world.molkereiP70, (o) => o.isPointLight === true).length === 0);
let inWorldGroup = false;
world.group.traverse((o) => { if (o === world.molkereiP70) inWorldGroup = true; });
check('Molkereigruppe haengt in der Weltgruppe', inWorldGroup);
check('counts: molkereiP70 und Gruppen-Zaehlung',
  world.counts.molkereiP70 === 1 && world.counts.dairyHallsP70 === 1
  && world.counts.milkCanRampsP70 === 1 && world.counts.milkCansP70 === 6
  && world.counts.tankerBaysP70 === 1 && world.counts.boilersP70 === 1
  && world.counts.officeAnnexesP70 === 1 && world.counts.yardsP70 === 1
  && world.counts.cratesP70 === 6 && world.counts.fencesP70 === 1
  && world.counts.gatesP70 === 1 && world.counts.yardLampsP70 === 2
  && world.counts.molkereiBoxesP70 === 46 && world.counts.glowBoxesP70 === 4);
const hasObs = (def, r) => obstacles.some((o) => o.x === def.x && o.z === def.z && o.r === r);
check('Hindernis-Kreise der eigenen Gruppen vorhanden',
  hasObs(L.hall, 5.0) && hasObs(L.ramp, 2.0) && hasObs(L.tanker, 3.0)
  && hasObs(L.boiler, 2.0) && hasObs(L.office, 2.5)
  && L.lamps.every((def) => hasObs(def, 0.3)));

/* Tick schaltet die Glow-Boxen ueber ctx.hour (elapsed fest 0). */
world.tick(0.016, { hour: 12, elapsed: 0 });
check('tick 12:00 -> Glow-Materialien 0,35',
  world.molkereiP70.userData.windowMaterials.every((m) => m.emissiveIntensity === 0.35)
  && world.molkereiP70.userData.signMaterials.every((m) => m.emissiveIntensity === 0.35)
  && world.molkereiP70.userData.lampMaterials.every((m) => m.emissiveIntensity === 0.35));
world.tick(0.016, { hour: 20, elapsed: 0 });
check('tick 20:00 -> Glow-Materialien 2,2',
  world.molkereiP70.userData.windowMaterials.every((m) => m.emissiveIntensity === 2.2)
  && world.molkereiP70.userData.signMaterials.every((m) => m.emissiveIntensity === 2.2)
  && world.molkereiP70.userData.lampMaterials.every((m) => m.emissiveIntensity === 2.2));
world.tick(0.016, { hour: 3, elapsed: 0 });
check('tick 3:00 -> Glow-Materialien 2,2',
  world.molkereiP70.userData.lampMaterials.every((m) => m.emissiveIntensity === 2.2));
world.tick(0.016, { hour: 12, elapsed: 0 });
check('tick 12:00 zurueck -> Glow-Materialien 0,35',
  world.molkereiP70.userData.lampMaterials.every((m) => m.emissiveIntensity === 0.35));

console.log(`\n${passed}/${passed + failed} PASS`);
if (failed > 0) process.exit(1);

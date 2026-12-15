/* Regressionstest P77-P80 (Paritaet PS2 <-> Web) mit Bestand P69-P76.
   Analog zu test_web_p69_p76_parity.mjs, erweitert auf die Pfeiler
   69..80: geprueft werden je Pfeiler echte PS2-Header-Tabellen
   (Sollzahl aus dem BOX_COUNT-define des Headers selbst), die echten
   Web-create*-Funktionen aus src/hesepe_world.js und je Bauteil
   Masse, Farbe, Glow, XZ-Lage unter einer einzigen je Pfeiler per
   Stimmenabgabe ermittelten Abbildung Web-x = PS2-x + ox,
   Web-z = -PS2-y + oz sowie die Hoehe ueber dem Terrain. Fuer die
   Hoehe werden zwei Modelle gegeneinander getestet und dasjenige
   gewaehlt, das alle Boxen exakt trifft: (a) groundHeightAt je Box
   (P69-P76) oder (b) Untergruppen-Boden groundY des naechsten
   Vorfahren mit userData.groundY (P77 ff.), dessen groundY dann
   zusaetzlich gegen groundHeightAt an seiner Weltposition geprueft
   wird. Danach Kreuzvergleich aller Orte untereinander (P77-P80
   gegenseitig und gegen P69-P76) auf beiden Plattformen: keine
   3D-Ueberlappung zwischen Boxen verschiedener Pfeiler, weder in
   den PS2-AABBs noch in den Web-Welt-AABBs. Zusaetzlich
   Welt-Integration ueber buildHesepeWorld (Handle in der
   Weltgruppe, alle Meshes, Tick ohne Fehler).
   Dynamische Erkennung (keine festen Namen fuer die neuen Pfeiler):
   - PS2-Header: Scan von renderware/poc-ps2 nach *_p<nn>.h; ein
     Kandidat gilt nur, wenn P<nn>_BOX_COUNT > 0, die Tabelle
     kP<nn>* genau so viele Zeilen hat und alle Makros aufloesen.
   - Web-Funktion: Exporte /^create\w*P<nn>$/ werden ausprobiert;
     benutzt wird der erste Kandidat mit genau BOX_COUNT Meshes.
   - Welt-Handle: Schluessel von buildHesepeWorlds Rueckgabe, die
     auf P<nn> enden und ein Objekt mit traverse sind; benutzt wird
     der erste Kandidat mit BOX_COUNT Meshes in der Weltgruppe.
   Bekannte Namen (P69-P77, P79) haben nur Vorrang, sie sind keine
   Voraussetzung. Fehlende Zielorte P77-P80 (oder Bestand P69-P76)
   sind im Standardlauf harte FAILs mit Exit-Code 1.
   Aufloesung der Quellen (nur relativ/env, keine festen Pfade):
   1. $env:ASYLHEIM_WT, sonst das Repo um diesen _test-Ordner
      (../src/hesepe_world.js + ../renderware/poc-ps2).
   Auswahl: Standard alle Pfeiler 69..80. Mit --pillars=<Spec>
   (z. B. 69-76 oder 77,79) oder $env:ASYLHEIM_PILLARS laesst sich
   eine Teilmenge laufen (Fixture-Nachweis, bevor P77-P80 fertig
   gemergt sind); Vollstaendigkeits- und Kreuzchecks beziehen sich
   dann auf diese Teilmenge. Start nach dem Merge:
   node _test/test_web_p77_p80_parity.mjs
   (kein Browser, kein VPS, kein Git noetig; nur Node + vendor/). */
import { readFileSync, readdirSync, existsSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

let passed = 0;
let failed = 0;
function check(name, cond) {
  if (cond) { passed++; console.log(`PASS ${name}`); }
  else { failed++; console.log(`FAIL ${name}`); }
}
function info(name, msg) { console.log(`INFO ${name}: ${msg}`); }
function fmtDev(v) { return Number.isFinite(v) ? v.toExponential(3) : String(v); }

const BASE_NN = ['69', '70', '71', '72', '73', '74', '75', '76'];
const TARGET_NN = ['77', '78', '79', '80'];
const ALL_NN = [...BASE_NN, ...TARGET_NN];
/* Nur Vorrang-Namen; alles darf durch die dynamische Erkennung
   ersetzt werden. P78/P80 sind bewusst leer (Namen im Entstehen). */
const PREFERRED = {
  '69': { label: 'P69 Ziegelei', header: 'gta_ps2_gfx_ziegelei_p69.h', createFn: 'createZiegeleiP69', handle: 'ziegeleiP69' },
  '70': { label: 'P70 Molkerei', header: 'gta_ps2_gfx_molkerei_p70.h', createFn: 'createMolkereiP70', handle: 'molkereiP70' },
  '71': { label: 'P71 Reitstall', header: 'gta_ps2_gfx_reitstall_p71.h', createFn: 'createReitstallP71', handle: 'reitstallP71' },
  '72': { label: 'P72 Saegewerk', header: 'gta_ps2_gfx_saegewerk_p72.h', createFn: 'createSaegewerkP72', handle: 'saegewerkP72' },
  '73': { label: 'P73 Gaertnerei', header: 'gta_ps2_gfx_gaertnerei_p73.h', createFn: 'createGaertnereiP73', handle: 'gaertnereiP73' },
  '74': { label: 'P74 Imkerei', header: 'gta_ps2_gfx_imkerei_p74.h', createFn: 'createImkereiP74', handle: 'imkereiP74' },
  '75': { label: 'P75 Mosterei', header: 'gta_ps2_gfx_mosterei_p75.h', createFn: 'createMostereiP75', handle: 'mostereiP75' },
  '76': { label: 'P76 Toepferei', header: 'gta_ps2_gfx_toepferei_p76.h', createFn: 'createToepfereiP76', handle: 'toepfereiP76' },
  '77': { label: 'P77 Fahrradwerkstatt', header: 'gta_ps2_gfx_fahrradwerkstatt_p77.h', createFn: 'createFahrradwerkstattP77', handle: 'fahrradwerkstattP77' },
  '78': { label: 'P78 Dorfbackhaus' },
  '79': { label: 'P79 Wetterstation', header: 'gta_ps2_gfx_wetterstation_p79.h', createFn: 'createWetterstationP79', handle: 'wetterstationP79' },
  '80': { label: 'P80 Freilichtbuehne' }
};
const EPS = 1e-3;
const testDir = path.dirname(fileURLToPath(import.meta.url));

function parsePillarSpec(spec) {
  const out = [];
  for (const part of String(spec).split(',')) {
    const t = part.trim();
    if (!t) continue;
    const range = t.match(/^(\d{1,2})\s*-\s*(\d{1,2})$/);
    if (range) {
      const a = parseInt(range[1], 10);
      const b = parseInt(range[2], 10);
      for (let n = Math.min(a, b); n <= Math.max(a, b); n++) out.push(String(n).padStart(2, '0'));
    } else if (/^\d{1,2}$/.test(t)) {
      out.push(t.padStart(2, '0'));
    }
  }
  return [...new Set(out)].filter((nn) => ALL_NN.includes(nn));
}
function selectedPillars() {
  let spec = null;
  for (const a of process.argv.slice(2)) {
    const m = a.match(/^--(?:pillars|only|filter)=(.+)$/);
    if (m) spec = m[1];
  }
  if (!spec && process.env.ASYLHEIM_PILLARS) spec = process.env.ASYLHEIM_PILLARS;
  if (spec) {
    const sel = parsePillarSpec(spec);
    if (sel.length) return { list: sel, spec, filtered: true };
    info('Pfeiler-Auswahl', 'Spec "' + spec + '" ohne gueltige Nummer, nehme alle 69-80');
  }
  return { list: [...ALL_NN], spec: null, filtered: false };
}
const SELECTION = selectedPillars();

function resolveWtRoot() {
  const candidates = [];
  if (process.env.ASYLHEIM_WT) candidates.push(process.env.ASYLHEIM_WT);
  candidates.push(path.resolve(testDir, '..'));
  for (const c of candidates) {
    if (c && existsSync(path.join(c, 'src', 'hesepe_world.js'))) return c;
  }
  return null;
}
const WT = resolveWtRoot();
check('WT-Wurzel gefunden (src/hesepe_world.js)', !!WT);
if (WT) info('WT', WT + (SELECTION.filtered ? ' [Teilmenge: ' + SELECTION.spec + ']' : ''));

/* ---------- PS2-Header lesen und Tabelle parsen ---------- */
function parseNum(token) {
  return parseFloat(String(token).trim().replace(/f$/, ''));
}
function parsePS2(text, nn) {
  const defines = new Map();
  for (const line of text.split(/\r?\n/)) {
    const t = line.trim();
    if (!t.startsWith('#define ')) continue;
    const rest = t.slice('#define '.length).trim();
    const sp = rest.search(/[\s]/);
    if (sp < 0) continue;
    const name = rest.slice(0, sp);
    let value = rest.slice(sp).trim().split('//')[0].trim();
    if (value.startsWith('(') && value.endsWith(')')) value = value.slice(1, -1).trim();
    defines.set(name, value);
  }
  const numOf = (token) => {
    const t = String(token).trim();
    if (defines.has(t)) return parseNum(defines.get(t));
    return parseNum(t);
  };
  /* Alle kP<nn>-Tabellen einsammeln; die zur Nummer passende
     gewinnt (ein Header darf keine fremde Tabelle zuerst haben). */
  const tables = [];
  let searchFrom = 0;
  while (true) {
    const at = text.indexOf('static const', searchFrom);
    if (at < 0) break;
    const bracket = text.indexOf('[', at);
    const declEnd = bracket > at ? bracket : at + 80;
    const nameMatch = text.slice(at, declEnd).match(/kP[0-9][0-9]\w*/);
    if (!nameMatch) { searchFrom = at + 12; continue; }
    const open = text.indexOf('{', bracket > at ? bracket : at);
    if (open < 0) break;
    const end = text.indexOf('};', open);
    tables.push({ tableName: nameMatch[0], body: text.slice(open + 1, end < 0 ? undefined : end) });
    searchFrom = (end < 0 ? text.length : end + 2);
  }
  const want = 'kP' + nn;
  const picked = tables.find((t) => t.tableName === want || t.tableName.startsWith(want + '_') || t.tableName.startsWith(want))
    || tables[0] || null;
  const rows = [];
  if (picked && picked.body) {
    const noComments = picked.body.split(/\r?\n/).filter((l) => !l.trim().startsWith('//')).join('\n');
    for (const m of noComments.matchAll(/\{([^{}]+)\}/g)) {
      const f = m[1].split(',').map((s) => s.trim());
      if (f.length !== 13) continue;
      rows.push({
        kindName: f[0], partName: f[1],
        kind: numOf(f[0]), part: numOf(f[1]),
        x: parseNum(f[2]), y: parseNum(f[3]), cz: parseNum(f[4]),
        hx: parseNum(f[5]), hy: parseNum(f[6]), hz: parseNum(f[7]),
        r: numOf(f[8]), g: numOf(f[9]), b: numOf(f[10]),
        texName: f[11], tex: numOf(f[11]), glow: numOf(f[12])
      });
    }
  }
  const cleaned = text.split(/\r?\n/).map((l) => l.replace(/^\s*\/\/\s?/, '')).join('\n');
  let mitte = null;
  let fromMitte = 0;
  while (!mitte) {
    const mi = cleaned.indexOf('Mitte', fromMitte);
    if (mi < 0) break;
    fromMitte = mi + 5;
    const paren = cleaned.slice(mi, mi + 40).match(/\(([^)]*)\)/);
    if (!paren) continue;
    const parts = paren[1].split(',');
    if (parts.length !== 2) continue;
    const mx = parseFloat(parts[0]);
    const my = parseFloat(parts[1]);
    if (Number.isFinite(mx) && Number.isFinite(my)) mitte = { x: mx, y: my };
  }
  return { defines, tableName: picked ? picked.tableName : null, rows, mitte };
}
function headerUsable(ps2, nn) {
  const n = parseInt(ps2.defines.get('P' + nn + '_BOX_COUNT') || '', 10);
  if (!Number.isFinite(n) || n <= 0) return { ok: false, boxDefine: n, reason: 'BOX_COUNT fehlt/ungueltig' };
  if (!ps2.tableName || !ps2.tableName.startsWith('kP' + nn)) return { ok: false, boxDefine: n, reason: 'Tabelle ' + (ps2.tableName || '?') + ' passt nicht zu kP' + nn };
  if (ps2.rows.length !== n) return { ok: false, boxDefine: n, reason: 'Zeilen ' + ps2.rows.length + ' != BOX_COUNT ' + n };
  const rowsOk = ps2.rows.every((r) => [r.x, r.y, r.cz, r.hx, r.hy, r.hz, r.kind, r.part, r.r, r.g, r.b, r.glow]
    .every((v) => Number.isFinite(v)) && r.hx > 0 && r.hy > 0 && r.hz > 0);
  if (!rowsOk) return { ok: false, boxDefine: n, reason: 'Zeilen nicht endlich, Halbmase <= 0 oder Makros unaufgeloest' };
  return { ok: true, boxDefine: n, reason: '' };
}
function discoverHeader(nn) {
  const dir = WT ? path.join(WT, 'renderware', 'poc-ps2') : null;
  const pref = PREFERRED[nn] && PREFERRED[nn].header;
  let names = [];
  if (dir && existsSync(dir)) {
    const suffix = new RegExp('_p' + nn + '\\.h$', 'i');
    try { names = readdirSync(dir).filter((f) => suffix.test(f)).sort(); }
    catch (e) { names = []; }
  }
  if (pref && names.includes(pref)) names = [pref, ...names.filter((f) => f !== pref)];
  const tried = [];
  for (const name of names) {
    const hp = path.join(dir, name);
    let text = null;
    try { text = readFileSync(hp, 'utf8'); } catch (e) { text = null; }
    if (!text) { tried.push(name + ': nicht lesbar'); continue; }
    const ps2 = parsePS2(text, nn);
    const verdict = headerUsable(ps2, nn);
    tried.push(name + ': ' + (verdict.ok ? 'brauchbar' : verdict.reason));
    if (verdict.ok) return { hp, ps2, boxDefine: verdict.boxDefine, tried };
  }
  return { hp: null, ps2: null, boxDefine: NaN, tried };
}

/* ---------- Web-Baum vermessen ---------- */
function collectMeshes(root) {
  const out = [];
  if (root && typeof root.traverse === 'function') {
    root.traverse((o) => { if (o.isMesh === true) out.push(o); });
  }
  return out;
}
function worldAABB(mesh) {
  mesh.updateWorldMatrix(true, false);
  const geo = mesh.geometry;
  if (!geo) return null;
  if (geo.boundingBox == null && geo.computeBoundingBox) geo.computeBoundingBox();
  const bb = geo.boundingBox;
  if (!bb) return null;
  const e = mesh.matrixWorld.elements;
  const mn = [Infinity, Infinity, Infinity];
  const mx = [-Infinity, -Infinity, -Infinity];
  for (const cx of [bb.min.x, bb.max.x]) for (const cy of [bb.min.y, bb.max.y]) for (const cz of [bb.min.z, bb.max.z]) {
    const x = e[0] * cx + e[4] * cy + e[8] * cz + e[12];
    const y = e[1] * cx + e[5] * cy + e[9] * cz + e[13];
    const z = e[2] * cx + e[6] * cy + e[10] * cz + e[14];
    mn[0] = Math.min(mn[0], x); mn[1] = Math.min(mn[1], y); mn[2] = Math.min(mn[2], z);
    mx[0] = Math.max(mx[0], x); mx[1] = Math.max(mx[1], y); mx[2] = Math.max(mx[2], z);
  }
  return { minX: mn[0], maxX: mx[0], minY: mn[1], maxY: mx[1], minZ: mn[2], maxZ: mx[2] };
}
/* Naechster Vorfahr mit numerischem userData.groundY (Untergruppen-
   Boden der neueren Pfeiler). Weltposition kommt aus matrixWorld,
   damit ohne THREE-Abhängigkeit geprueft werden kann. */
function ancestorFloor(mesh) {
  let o = mesh.parent || null;
  while (o) {
    const gy = o.userData ? o.userData.groundY : undefined;
    if (typeof gy === 'number' && Number.isFinite(gy)) {
      o.updateWorldMatrix(true, false);
      const e = o.matrixWorld ? o.matrixWorld.elements : null;
      return {
        floorY: gy,
        floorName: o.name || '(ohne Name)',
        floorX: e ? e[12] : NaN,
        floorZ: e ? e[14] : NaN
      };
    }
    o = o.parent || null;
  }
  return null;
}
function meshInfo(mesh) {
  const aabb = worldAABB(mesh);
  const center = aabb ? {
    x: (aabb.minX + aabb.maxX) / 2, y: (aabb.minY + aabb.maxY) / 2, z: (aabb.minZ + aabb.maxZ) / 2
  } : null;
  const gp = mesh.geometry && mesh.geometry.parameters;
  const w = gp && gp.width != null ? gp.width : (aabb ? aabb.maxX - aabb.minX : NaN);
  const h = gp && gp.height != null ? gp.height : (aabb ? aabb.maxY - aabb.minY : NaN);
  const d = gp && gp.depth != null ? gp.depth : (aabb ? aabb.maxZ - aabb.minZ : NaN);
  let colorHex = null;
  try {
    const c = mesh.material && mesh.material.color;
    if (c && c.getHex) colorHex = c.getHex();
  } catch (e) { colorHex = null; }
  let glow = false;
  for (const [k, v] of Object.entries(mesh.userData || {})) {
    if (k.toLowerCase().includes('glow') && v === true) glow = true;
  }
  const fl = ancestorFloor(mesh);
  return {
    name: mesh.name || '(ohne Name)', aabb, center, w, h, d, colorHex, glow, mesh,
    floorY: fl ? fl.floorY : null,
    floorName: fl ? fl.floorName : null,
    floorX: fl ? fl.floorX : NaN,
    floorZ: fl ? fl.floorZ : NaN
  };
}
function ps2Key(r) {
  return [2 * r.hx, 2 * r.hz, 2 * r.hy].map((v) => v.toFixed(4)).join('|')
    + '|' + ((r.r << 16) | (r.g << 8) | r.b) + '|' + (r.glow === 1 ? 1 : 0);
}
function webKey(w) {
  return [w.w, w.h, w.d].map((v) => Number(v).toFixed(4)).join('|')
    + '|' + w.colorHex + '|' + (w.glow ? 1 : 0);
}
function findTransform(ps2rows, webs) {
  const votes = new Map();
  const byKey = new Map();
  for (const w of webs) {
    const k = webKey(w);
    if (!byKey.has(k)) byKey.set(k, []);
    byKey.get(k).push(w);
  }
  for (const r of ps2rows) {
    const cands = byKey.get(ps2Key(r)) || [];
    for (const w of cands) {
      if (!w.center) continue;
      const ox = Math.round((w.center.x - r.x) * 1000) / 1000;
      const oz = Math.round((w.center.z + r.y) * 1000) / 1000;
      const key = ox.toFixed(3) + '|' + oz.toFixed(3);
      const cur = votes.get(key) || { ox, oz, count: 0 };
      cur.count++;
      votes.set(key, cur);
    }
  }
  const sorted = [...votes.values()].sort((a, b) => b.count - a.count);
  return { best: sorted[0] || null, second: sorted[1] || null, candidates: sorted.slice(0, 3) };
}
/* Zuordnung unter einem Hoehenmodell. 'ground': Hoehenmitte =
   groundHeightAt(Box-XZ) + cz. 'floor': Hoehenmitte =
   Untergruppen-groundY + cz (nur Meshes mit groundY-Vorfahr). */
function assignFor(ps2rows, webs, cand, yModel, groundFn) {
  const triples = [];
  webs.forEach((w, j) => {
    ps2rows.forEach((r, i) => {
      if (ps2Key(r) !== webKey(w) || !w.center) return;
      const px = r.x + cand.ox;
      const pz = -r.y + cand.oz;
      let py = null;
      if (yModel === 'ground') py = groundFn(px, pz) + r.cz;
      else if (w.floorY != null) py = w.floorY + r.cz;
      if (py == null || !Number.isFinite(py)) return;
      const dist = Math.max(Math.abs(w.center.x - px), Math.abs(w.center.z - pz), Math.abs(w.center.y - py));
      if (dist <= EPS) triples.push({ i, j, dist });
    });
  });
  triples.sort((a, b) => a.dist - b.dist);
  const usedI = new Set();
  const usedJ = new Set();
  const pairs = [];
  for (const t of triples) {
    if (usedI.has(t.i) || usedJ.has(t.j)) continue;
    usedI.add(t.i); usedJ.add(t.j); pairs.push(t);
  }
  let maxSizeDev = 0;
  let maxXzDev = 0;
  let maxYDev = 0;
  const yDevs = [];
  for (const t of pairs) {
    const r = ps2rows[t.i];
    const w = webs[t.j];
    maxSizeDev = Math.max(maxSizeDev, Math.abs(w.w - 2 * r.hx), Math.abs(w.h - 2 * r.hz), Math.abs(w.d - 2 * r.hy));
    maxXzDev = Math.max(maxXzDev, Math.abs(w.center.x - (r.x + cand.ox)), Math.abs(w.center.z - (-r.y + cand.oz)));
    const py = yModel === 'ground'
      ? groundFn(r.x + cand.ox, -r.y + cand.oz) + r.cz
      : w.floorY + r.cz;
    const yDev = Math.abs(w.center.y - py);
    maxYDev = Math.max(maxYDev, yDev);
    yDevs.push({ name: w.name, ps2: r.kindName + '/' + r.partName, yDev });
  }
  yDevs.sort((a, b) => b.yDev - a.yDev);
  return { cand, yModel, pairs, usedI, usedJ, maxSizeDev, maxXzDev, maxYDev, worstY: yDevs.slice(0, 3) };
}

/* ---------- Kreuzkollisionen zwischen zwei Ort-Boxenlisten ---------- */
function gapBetween(a, b) {
  const overlaps = [0, 1, 2].map((i) => Math.min(a.max[i], b.max[i]) - Math.max(a.min[i], b.min[i]));
  if (overlaps.every((v) => v > 1e-6)) return -Math.min(...overlaps);
  const seps = [0, 1, 2].map((i) => Math.max(0, Math.max(a.min[i] - b.max[i], b.min[i] - a.max[i])));
  return Math.hypot(...seps);
}
function crossCheck(listA, listB, label) {
  let collisions = 0;
  let minGap = Infinity;
  let minPair = '';
  for (const a of listA) for (const b of listB) {
    const gap = gapBetween(a.box, b.box);
    if (gap < 0) collisions++;
    if (gap < minGap) { minGap = gap; minPair = a.name + ' <-> ' + b.name; }
  }
  check(label + ': 0 Kreuzkollisionen', collisions === 0);
  info(label + ' kleinster Abstand', minGap.toFixed(3) + ' m (' + minPair + '), Kollisionen=' + collisions);
  return { collisions, minGap, minPair };
}
function ps2Box(r) {
  return { min: [r.x - r.hx, r.y - r.hy, r.cz - r.hz], max: [r.x + r.hx, r.y + r.hy, r.cz + r.hz] };
}
function webBox(w) {
  return { min: [w.aabb.minX, w.aabb.minZ, w.aabb.minY], max: [w.aabb.maxX, w.aabb.maxZ, w.aabb.maxY] };
}

/* ---------- Web-Funktion dynamisch erkennen ---------- */
function discoverWeb(mod, nn, groundFn, expectedMeshes) {
  const pref = PREFERRED[nn] && PREFERRED[nn].createFn;
  const suffixRe = new RegExp('^create\\w*P' + nn + '$');
  const names = Object.keys(mod).filter((k) => suffixRe.test(k)).sort();
  const ordered = [];
  if (pref && typeof mod[pref] === 'function') ordered.push(pref);
  for (const n of names) if (!ordered.includes(n)) ordered.push(n);
  const tried = [];
  let fallback = null;
  for (const name of ordered) {
    const fn = mod[name];
    if (typeof fn !== 'function') continue;
    let root = null;
    let err = null;
    try { root = fn(); } catch (e) { err = e; }
    if (!root) {
      try { root = fn(groundFn); err = null; } catch (e2) { err = e2; }
    }
    if (!root) { tried.push(name + ': Fehler (' + (err && err.message ? err.message : err) + ')'); continue; }
    const count = collectMeshes(root).length;
    tried.push(name + ': ' + count + ' Meshes');
    const cand = { name, root, count };
    if (!fallback) fallback = cand;
    if (count === expectedMeshes) return { ...cand, tried, exact: true };
  }
  return { ...(fallback || { name: null, root: null, count: 0 }), tried, exact: false };
}

async function main() {
  const mergedFile = WT ? path.join(WT, 'src', 'hesepe_world.js') : null;
  let mod = null;
  if (mergedFile && existsSync(mergedFile)) {
    try { mod = await import(pathToFileURL(mergedFile).href); }
    catch (e) { console.log('  Import-Fehler: ' + (e && e.message ? e.message : e)); }
  }
  check('Web-Modul src/hesepe_world.js geladen', !!mod);
  const groundFn = mod && typeof mod.groundHeightAt === 'function' ? mod.groundHeightAt : null;
  check('groundHeightAt vorhanden', !!groundFn);
  if (!mod || !groundFn) return;

  const results = [];
  const missing = [];
  for (const nn of SELECTION.list) {
    const pref = PREFERRED[nn] || {};
    const L = pref.label || ('P' + nn);
    const disc = discoverHeader(nn);
    check(L + ': PS2-Header brauchbar gefunden (BOX_COUNT/Tabelle/Zeilen)',
      !!disc.ps2);
    if (!disc.ps2) {
      missing.push(nn);
      console.log('  FEHLEND ' + L + ': kein brauchbarer Header *_p' + nn + '.h in renderware/poc-ps2; versucht: '
        + (disc.tried.length ? disc.tried.join('; ') : '(keine Datei gefunden)'));
      continue;
    }
    const ps2 = disc.ps2;
    const N = disc.boxDefine;
    check(L + ': PS2 BOX_COUNT definiert (Wert ' + N + ')', Number.isFinite(N) && N > 0);
    check(L + ': PS2-Tabelle ' + (ps2.tableName || '?') + ' Zeilen == BOX_COUNT (' + N + ')', ps2.rows.length === N);
    const glowPs2 = ps2.rows.filter((r) => r.glow === 1).length;
    info(L + ' PS2', 'Quelle ' + path.basename(disc.hp) + ', Mitte '
      + (ps2.mitte ? '(' + ps2.mitte.x + ',' + ps2.mitte.y + ')' : '?') + ', Glow=' + glowPs2
      + '; Header-Versuche: ' + disc.tried.join('; '));

    const webDisc = discoverWeb(mod, nn, groundFn, N);
    check(L + ': Web-create*-Funktion mit genau ' + N + ' Meshes dynamisch erkannt ('
      + (webDisc.name || 'keine') + ')', !!webDisc.root && webDisc.exact);
    if (!webDisc.root) {
      missing.push(nn);
      console.log('  FEHLEND ' + L + ': keine create*P' + nn + '-Funktion lieferte eine Gruppe; versucht: '
        + (webDisc.tried.length ? webDisc.tried.join('; ') : '(kein Export create*P' + nn + ')'));
      continue;
    }
    info(L + ' Web-Erkennung', 'Versuche: ' + (webDisc.tried.length ? webDisc.tried.join('; ') : '(keine)'));
    const root = webDisc.root;
    const meshes = collectMeshes(root);
    check(L + ': Web-Gruppe \'' + (root.name || '?') + '\' hat genau ' + N + ' Meshes', meshes.length === N);
    const webs = meshes.map(meshInfo);
    const badWeb = webs.filter((w) => !w.center || !w.aabb || w.colorHex == null
      || ![w.w, w.h, w.d].every((v) => Number.isFinite(v)));
    check(L + ': alle Web-Meshes vermessen (Mitte/Mass/Farbe)', badWeb.length === 0);
    for (const w of badWeb.slice(0, 5)) console.log('  ohne Mass: ' + w.name);

    const tf = findTransform(ps2.rows, webs);
    check(L + ': Transformation mit mind. ' + N + ' Stimmen gefunden', !!tf.best && tf.best.count >= N);
    info(L + ' Stimmen', tf.candidates.map((c) => '(' + c.ox + ',' + c.oz + ')=' + c.count).join(' ')
      || '(keine)');
    if (!tf.candidates.length) { missing.push(nn); continue; }
    let chosen = null;
    for (const cand of tf.candidates) {
      for (const yModel of ['ground', 'floor']) {
        const candResult = assignFor(ps2.rows, webs, cand, yModel, groundFn);
        if (!chosen || candResult.pairs.length > chosen.pairs.length) chosen = candResult;
        if (chosen.pairs.length === N && chosen.yModel === yModel && chosen.cand === cand) break;
      }
      if (chosen.pairs.length === N) break;
    }
    const best = chosen.cand;
    info(L + ' Transformation', 'Web-x = PS2-x + (' + best.ox + '), Web-z = -PS2-y + (' + best.oz
      + '); Hoehenmodell: ' + chosen.yModel);
    const usedI = chosen.usedI;
    const usedJ = chosen.usedJ;
    check(L + ': alle ' + N + ' PS2-Boxen im Web zugeordnet', usedI.size === N);
    check(L + ': alle ' + N + ' Web-Meshes der PS2-Tabelle zugeordnet', usedJ.size === N);
    info(L + ' Abweichungen', 'Masse max ' + fmtDev(chosen.maxSizeDev) + ' m, XZ max '
      + fmtDev(chosen.maxXzDev) + ' m, Hoehe max ' + fmtDev(chosen.maxYDev) + ' m (' + chosen.yModel + ')');
    if (chosen.maxYDev > EPS) {
      for (const wd of chosen.worstY) {
        console.log('  Hoehen-Abweichung ' + wd.yDev.toFixed(6) + ' m: Web ' + wd.name + ' <-> PS2 ' + wd.ps2);
      }
    }
    check(L + ': Masse/Farbe/Glow/Lage aller zugeordneten Boxen exakt',
      chosen.pairs.length === N && chosen.maxSizeDev <= EPS && chosen.maxXzDev <= EPS && chosen.maxYDev <= EPS);
    /* Terrain ausdruecklich: beim ground-Modell ist die Hoehe gegen
       groundHeightAt je Box geprueft; beim floor-Modell muss jeder
       benutzte Untergruppen-Boden selbst groundHeightAt an seiner
       Weltposition sein. */
    if (chosen.yModel === 'floor') {
      const floors = new Map();
      for (const t of chosen.pairs) {
        const w = webs[t.j];
        if (w.floorY != null && Number.isFinite(w.floorX) && Number.isFinite(w.floorZ)) {
          floors.set(w.floorName + '@' + w.floorX.toFixed(3) + ',' + w.floorZ.toFixed(3),
            { name: w.floorName, x: w.floorX, z: w.floorZ, y: w.floorY });
        }
      }
      let worstFloorDev = 0;
      let worstFloor = '';
      for (const f of floors.values()) {
        const dev = Math.abs(f.y - groundFn(f.x, f.z));
        if (dev > worstFloorDev) { worstFloorDev = dev; worstFloor = f.name; }
      }
      check(L + ': Terrain-Boden je Untergruppe == groundHeightAt(Weltpos) (' + floors.size + ' Boeden)',
        floors.size > 0 && worstFloorDev <= EPS);
      info(L + ' Terrain-Boeden', 'max Abweichung ' + fmtDev(worstFloorDev) + ' m'
        + (worstFloor ? ' (' + worstFloor + ')' : ''));
    } else {
      check(L + ': Terrain-Hoehe folgt groundHeightAt(Box-XZ) exakt', chosen.maxYDev <= EPS);
    }
    const glowWeb = webs.filter((w) => w.glow).length;
    check(L + ': Glow-Anzahl gleich (PS2=' + glowPs2 + ', Web=' + glowWeb + ')', glowWeb === glowPs2);
    ps2.rows.forEach((r, i) => {
      if (!usedI.has(i)) console.log('  PS2 ohne Web: ' + r.kindName + '/' + r.partName
        + ' x=' + r.x + ' y=' + r.y + ' cz=' + r.cz + ' h=(' + r.hx + ',' + r.hy + ',' + r.hz + ') rgb=('
        + r.r + ',' + r.g + ',' + r.b + ') glow=' + r.glow);
    });
    webs.forEach((w, j) => {
      if (!usedJ.has(j)) console.log('  Web ohne PS2: ' + w.name + ' mitte=('
        + (w.center ? w.center.x.toFixed(3) + ',' + w.center.y.toFixed(3) + ',' + w.center.z.toFixed(3) : '?')
        + ') mass=(' + w.w + ',' + w.h + ',' + w.d + ') hex=' + w.colorHex + ' glow=' + w.glow
        + ' floorY=' + w.floorY + ')');
    });
    let minX = Infinity, maxX = -Infinity, minZ = Infinity, maxZ = -Infinity;
    for (const w of webs) {
      if (!w.aabb) continue;
      minX = Math.min(minX, w.aabb.minX); maxX = Math.max(maxX, w.aabb.maxX);
      minZ = Math.min(minZ, w.aabb.minZ); maxZ = Math.max(maxZ, w.aabb.maxZ);
    }
    info(L + ' Web-Lage', 'BBox-Mitte (' + ((minX + maxX) / 2).toFixed(2) + ', '
      + ((minZ + maxZ) / 2).toFixed(2) + '), Fussabdruck x[' + minX.toFixed(2) + '..' + maxX.toFixed(2)
      + '] z[' + minZ.toFixed(2) + '..' + maxZ.toFixed(2) + ']');
    if (usedI.size === N && usedJ.size === N && chosen.maxYDev <= EPS) {
      results.push({ nn, pillar: pref, ps2rows: ps2.rows, webs, transform: best, count: N, yModel: chosen.yModel });
    }
  }

  const gotNn = new Set(results.map((r) => r.nn));
  const selectedMissing = SELECTION.list.filter((nn) => !gotNn.has(nn));
  check('Auswahl vollstaendig geprueft (' + results.length + '/' + SELECTION.list.length + ' Orte: '
    + SELECTION.list.join(',') + ')', selectedMissing.length === 0);
  if (!SELECTION.filtered) {
    const targetMissing = TARGET_NN.filter((nn) => !gotNn.has(nn));
    const baseMissing = BASE_NN.filter((nn) => !gotNn.has(nn));
    check('Zielorte P77-P80 vollstaendig vorhanden', targetMissing.length === 0);
    check('Bestand P69-P76 vollstaendig vorhanden', baseMissing.length === 0);
    if (targetMissing.length || baseMissing.length) {
      console.log('  FEHLENDE ORTE (hart): '
        + [...targetMissing.map((nn) => 'P' + nn), ...baseMissing.map((nn) => 'P' + nn)].join(', ')
        + ' - Header/Web/Paritaet nicht vollstaendig, Kreuzvergleich unvollstaendig.');
    }
  } else if (selectedMissing.length) {
    console.log('  FEHLENDE ORTE in Auswahl (hart): ' + selectedMissing.map((nn) => 'P' + nn).join(', '));
  }

  /* ---------- Welt-Integration (ein Bau fuer alle Pfeiler) ---------- */
  check('buildHesepeWorld vorhanden', typeof mod.buildHesepeWorld === 'function');
  if (typeof mod.buildHesepeWorld === 'function' && results.length) {
    let world = null;
    try {
      world = mod.buildHesepeWorld({ addObstacle: () => {}, addBulliBlocker: () => {} });
    } catch (e) {
      console.log('  buildHesepeWorld-Fehler: ' + (e && e.message ? e.message : e));
    }
    check('buildHesepeWorld ohne Fehler gebaut', !!world);
    const inWorld = new Set();
    if (world && world.group) world.group.traverse((o) => inWorld.add(o));
    for (const r of results) {
      const prefHandle = r.pillar && r.pillar.handle;
      const suffixRe = new RegExp('P' + r.nn + '$', 'i');
      const keys = world ? Object.keys(world) : [];
      const candKeys = [];
      if (prefHandle && keys.includes(prefHandle)) candKeys.push(prefHandle);
      for (const k of keys.filter((k2) => suffixRe.test(k2) && k2 !== prefHandle).sort()) candKeys.push(k);
      let handle = null;
      let handleName = null;
      const tried = [];
      for (const k of candKeys) {
        const v = world[k];
        if (!v || typeof v.traverse !== 'function') { tried.push(k + ': kein Objekt'); continue; }
        const cnt = collectMeshes(v).length;
        tried.push(k + ': ' + cnt + ' Meshes, inWelt=' + inWorld.has(v));
        if (!handle && inWorld.has(v) && cnt === r.count) { handle = v; handleName = k; break; }
        if (!handle && inWorld.has(v)) { handle = v; handleName = k; }
      }
      check('Welt-Handle P' + r.nn + ' dynamisch erkannt (' + (handleName || 'keines') + ')', !!handle);
      if (!handle) {
        console.log('  FEHLEND Welt-Handle P' + r.nn + ' (' + (r.pillar.label || '') + '); versucht: '
          + (tried.length ? tried.join('; ') : '(kein Schluessel auf P' + r.nn + ')'));
        continue;
      }
      info('P' + r.nn + ' Welt-Handle', handleName + '; Versuche: ' + tried.join('; '));
      check('Handle ' + handleName + ' in der Weltgruppe', inWorld.has(handle));
      check('Handle ' + handleName + ' hat ' + r.count + ' Meshes', collectMeshes(handle).length === r.count);
    }
    let tickOk = false;
    try {
      if (world && typeof world.tick === 'function') {
        world.tick(0.016, { hour: 12 });
        world.tick(0.016, { hour: 20 });
        tickOk = true;
      }
    } catch (e) {
      console.log('  Tick-Fehler: ' + (e && e.message ? e.message : e));
    }
    check('Welt-Tick (12:00 und 20:00) ohne Fehler', tickOk);
  }

  /* ---------- Kreuzkollisionen aller geprueften Orte ---------- */
  check('Kreuzvergleich: alle ausgewählten Orte vorhanden (' + results.length + '/' + SELECTION.list.length + ')',
    selectedMissing.length === 0);
  const byNn = new Map(results.map((r) => [r.nn, r]));
  const order = SELECTION.list.filter((nn) => byNn.has(nn));
  let globalMin = Infinity;
  let globalPair = '';
  let globalKind = '';
  for (let a = 0; a < order.length; a++) {
    for (let b = a + 1; b < order.length; b++) {
      const ra = byNn.get(order[a]);
      const rb = byNn.get(order[b]);
      const pair = 'P' + order[a] + 'xP' + order[b];
      const rPs2 = crossCheck(
        ra.ps2rows.map((r) => ({ box: ps2Box(r), name: 'P' + order[a] + ' ' + r.kindName + '/' + r.partName })),
        rb.ps2rows.map((r) => ({ box: ps2Box(r), name: 'P' + order[b] + ' ' + r.kindName + '/' + r.partName })),
        pair + ' PS2'
      );
      const rWeb = crossCheck(
        ra.webs.filter((w) => w.aabb).map((w) => ({ box: webBox(w), name: 'P' + order[a] + ' ' + w.name })),
        rb.webs.filter((w) => w.aabb).map((w) => ({ box: webBox(w), name: 'P' + order[b] + ' ' + w.name })),
        pair + ' Web'
      );
      for (const [res, kind] of [[rPs2, 'PS2'], [rWeb, 'Web']]) {
        if (res.minGap < globalMin) { globalMin = res.minGap; globalPair = pair + ' ' + kind; globalKind = res.minPair; }
      }
    }
  }
  if (Number.isFinite(globalMin)) {
    info('Kleinster Abstand gesamt', globalMin.toFixed(3) + ' m (' + globalPair + ': ' + globalKind + ')');
  }
  const totalRows = results.reduce((s, r) => s + r.ps2rows.length, 0);
  info('Summe', totalRows + ' PS2-Boxen gegen Web vermessen; fehlend: '
    + (selectedMissing.length ? selectedMissing.map((nn) => 'P' + nn).join(',') : 'keine'));
}

try {
  await main();
} catch (e) {
  failed++;
  console.log('FAIL Ausnahme: ' + (e && e.stack ? e.stack : e));
}
console.log('\n' + passed + ' passed, ' + failed + ' failed');
process.exitCode = failed > 0 ? 1 : 0;

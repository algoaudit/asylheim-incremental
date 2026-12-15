/* Regressionstest P69-P76 (Paritaet PS2 <-> Web, Kreuzkollisionen).
   Echter Lauf gegen die wirklichen Quellen, keine Kopie der Sollwerte:
   - PS2-Seite: die 8 Header-Tabellen (kP69..kP76) werden zur Laufzeit
     aus <Repo>/renderware/poc-ps2/gta_ps2_gfx_*_p7[0-9].h gelesen.
     Die Sollzahl je Pfeiler kommt aus dem BOX_COUNT-define des Headers
     selbst (P69/P70/P71/P72/P74/P76: 46, P73/P75: 45).
   - Web-Seite: die echten create*-Funktionen aus src/hesepe_world.js
     werden ausgefuehrt, der THREE-Baum jeder Anlage wird vermessen
     (Welt-AABB, Box-Masse, Farbe, Glow-Markierung je Mesh).
   Geprueft werden je Pfeiler alle Bauteile: Masse (2hx/2hz/2hy),
   Farbe (r,g,b), Glow (PS2 glow==1 gegen Web-Glow-Meshes) und die
   Lage. Die Web-Lage darf von der PS2-Lage abweichen (versetzte
   Web-Standorte sind erlaubt); der Test ermittelt je Pfeiler die
   Abbildung Web-x = PS2-x + ox, Web-z = -PS2-y + oz selbst
   (Stimmenabgabe ueber alle Boxen) und verlangt dann, dass alle
   Boxen exakt unter dieser einen Abbildung liegen, Hoehe ueber
   groundHeightAt(wx,wz)+cz inklusive. Echte Abweichungen werden
   mit Maximalwert und den schlechtesten Boxen benannt.
   Danach Kreuzvergleich der acht Orte untereinander: keine
   3D-Ueberlappung zwischen Boxen verschiedener Pfeiler, weder in
   den PS2-AABBs noch in den Web-Welt-AABBs (Beruehren auf einer
   Flaeche zaehlt nicht). Kleinste Abstaende je Pfeilerpaar werden
   als INFO ausgegeben. Zusaetzlich Welt-Integration: jeder
   Pfeiler muss ueber buildHesepeWorld erreichbar sein (Handle in
   der Weltgruppe, alle Meshes, Tick ohne Fehler).
   Aufloesung der Quellen (ausschliesslich relativ zum Repo, keine
   Fallback-Pfade, keine Downloads):
   1. $env:ASYLHEIM_WT, sonst das Repo um diesen _test-Ordner
      (../src/hesepe_world.js + ../renderware/poc-ps2).
   Start im Repo-Baum nach dem Merge: node _test/test_web_p69_p76_parity.mjs
   (kein Browser, kein VPS, kein Git noetig; nur Node + vendor/). */
import { readFileSync, existsSync } from 'node:fs';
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

const PILLARS = [
  { nn: '69', label: 'P69 Ziegelei', header: 'gta_ps2_gfx_ziegelei_p69.h',
    createFn: 'createZiegeleiP69', handle: 'ziegeleiP69' },
  { nn: '70', label: 'P70 Molkerei', header: 'gta_ps2_gfx_molkerei_p70.h',
    createFn: 'createMolkereiP70', handle: 'molkereiP70' },
  { nn: '71', label: 'P71 Reitstall', header: 'gta_ps2_gfx_reitstall_p71.h',
    createFn: 'createReitstallP71', handle: 'reitstallP71' },
  { nn: '72', label: 'P72 Saegewerk', header: 'gta_ps2_gfx_saegewerk_p72.h',
    createFn: 'createSaegewerkP72', handle: 'saegewerkP72' },
  { nn: '73', label: 'P73 Gaertnerei', header: 'gta_ps2_gfx_gaertnerei_p73.h',
    createFn: 'createGaertnereiP73', handle: 'gaertnereiP73' },
  { nn: '74', label: 'P74 Imkerei', header: 'gta_ps2_gfx_imkerei_p74.h',
    createFn: 'createImkereiP74', handle: 'imkereiP74' },
  { nn: '75', label: 'P75 Mosterei', header: 'gta_ps2_gfx_mosterei_p75.h',
    createFn: 'createMostereiP75', handle: 'mostereiP75' },
  { nn: '76', label: 'P76 Toepferei', header: 'gta_ps2_gfx_toepferei_p76.h',
    createFn: 'createToepfereiP76', handle: 'toepfereiP76' }
];
const EPS = 1e-3;
const testDir = path.dirname(fileURLToPath(import.meta.url));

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
if (WT) info('WT', WT);

/* ---------- PS2-Header lesen und Tabelle parsen ---------- */
function parseNum(token) {
  return parseFloat(String(token).trim().replace(/f$/, ''));
}
function parsePS2(text) {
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
  let body = '';
  let tableName = null;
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
    tableName = nameMatch[0];
    body = text.slice(open + 1, end < 0 ? undefined : end);
    break;
  }
  const rows = [];
  if (body) {
    const noComments = body.split(/\r?\n/).filter((l) => !l.trim().startsWith('//')).join('\n');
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
  return { defines, tableName, rows, mitte };
}

/* ---------- Web-Baum vermessen ---------- */
function collectMeshes(root) {
  const out = [];
  root.traverse((o) => { if (o.isMesh === true) out.push(o); });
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
  return { name: mesh.name || '(ohne Name)', aabb, center, w, h, d, colorHex, glow, mesh };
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
  for (const pillar of PILLARS) {
    const L = pillar.label;
    const hp = WT ? path.join(WT, 'renderware', 'poc-ps2', pillar.header) : null;
    const text = hp && existsSync(hp) ? readFileSync(hp, 'utf8') : null;
    check(L + ': PS2-Header gefunden', !!text);
    if (!text) continue;
    const ps2 = parsePS2(text);
    const boxDefine = parseInt(ps2.defines.get('P' + pillar.nn + '_BOX_COUNT') || '', 10);
    check(L + ': PS2 BOX_COUNT definiert (Wert ' + boxDefine + ')', Number.isFinite(boxDefine) && boxDefine > 0);
    const N = boxDefine;
    check(L + ': PS2-Tabelle ' + (ps2.tableName || '?') + ' Zeilen == BOX_COUNT (' + N + ')', ps2.rows.length === N);
    const rowsOk = ps2.rows.every((r) => [r.x, r.y, r.cz, r.hx, r.hy, r.hz, r.kind, r.part]
      .every((v) => Number.isFinite(v)) && r.hx > 0 && r.hy > 0 && r.hz > 0);
    check(L + ': PS2-Zeilen endlich, Halbmase > 0, Makros aufgeloest', rowsOk);
    const glowPs2 = ps2.rows.filter((r) => r.glow === 1).length;
    info(L + ' PS2', 'Quelle ' + hp + ', Mitte '
      + (ps2.mitte ? '(' + ps2.mitte.x + ',' + ps2.mitte.y + ')' : '?') + ', Glow=' + glowPs2);

    check(L + ': Web-Modul exportiert ' + pillar.createFn, typeof mod[pillar.createFn] === 'function');
    if (typeof mod[pillar.createFn] !== 'function') continue;
    const root = mod[pillar.createFn]();
    const meshes = collectMeshes(root);
    check(L + ': Web-Gruppe \'' + root.name + '\' hat genau ' + N + ' Meshes', meshes.length === N);
    const webs = meshes.map(meshInfo);
    const badWeb = webs.filter((w) => !w.center || !w.aabb || w.colorHex == null
      || ![w.w, w.h, w.d].every((v) => Number.isFinite(v)));
    check(L + ': alle Web-Meshes vermessen (Mitte/Mass/Farbe)', badWeb.length === 0);
    for (const w of badWeb.slice(0, 5)) console.log('  ohne Mass: ' + w.name);

    const tf = findTransform(ps2.rows, webs);
    check(L + ': Transformation mit mind. ' + N + ' Stimmen gefunden', !!tf.best && tf.best.count >= N);
    info(L + ' Stimmen', tf.candidates.map((c) => '(' + c.ox + ',' + c.oz + ')=' + c.count).join(' ')
      || '(keine)');
    if (!tf.candidates.length) continue;
    function assignFor(cand) {
      const triples = [];
      webs.forEach((w, j) => {
        ps2.rows.forEach((r, i) => {
          if (ps2Key(r) !== webKey(w) || !w.center) return;
          const px = r.x + cand.ox;
          const pz = -r.y + cand.oz;
          const py = groundFn(px, pz) + r.cz;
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
        const r = ps2.rows[t.i];
        const w = webs[t.j];
        maxSizeDev = Math.max(maxSizeDev, Math.abs(w.w - 2 * r.hx), Math.abs(w.h - 2 * r.hz), Math.abs(w.d - 2 * r.hy));
        maxXzDev = Math.max(maxXzDev, Math.abs(w.center.x - (r.x + cand.ox)), Math.abs(w.center.z - (-r.y + cand.oz)));
        const yDev = Math.abs(w.center.y - (groundFn(r.x + cand.ox, -r.y + cand.oz) + r.cz));
        maxYDev = Math.max(maxYDev, yDev);
        yDevs.push({ name: w.name, ps2: r.kindName + '/' + r.partName, yDev });
      }
      yDevs.sort((a, b) => b.yDev - a.yDev);
      return { cand, pairs, usedI, usedJ, maxSizeDev, maxXzDev, maxYDev, worstY: yDevs.slice(0, 3) };
    }
    let chosen = null;
    for (const cand of tf.candidates) {
      const candResult = assignFor(cand);
      if (!chosen || candResult.pairs.length > chosen.pairs.length) chosen = candResult;
      if (candResult.pairs.length === N) break;
    }
    const best = chosen.cand;
    info(L + ' Transformation', 'Web-x = PS2-x + (' + best.ox + '), Web-z = -PS2-y + (' + best.oz + ')');
    const pairs = chosen.pairs;
    const usedI = chosen.usedI;
    const usedJ = chosen.usedJ;
    const maxSizeDev = chosen.maxSizeDev;
    const maxXzDev = chosen.maxXzDev;
    const maxYDev = chosen.maxYDev;
    check(L + ': alle ' + N + ' PS2-Boxen im Web zugeordnet', usedI.size === N);
    check(L + ': alle ' + N + ' Web-Meshes der PS2-Tabelle zugeordnet', usedJ.size === N);
    info(L + ' Abweichungen', 'Masse max ' + fmtDev(maxSizeDev) + ' m, XZ max '
      + fmtDev(maxXzDev) + ' m, Hoehe max ' + fmtDev(maxYDev) + ' m');
    if (maxYDev > EPS) {
      for (const wd of chosen.worstY) {
        console.log('  Hoehen-Abweichung ' + wd.yDev.toFixed(6) + ' m: Web ' + wd.name + ' <-> PS2 ' + wd.ps2);
      }
    }
    check(L + ': Masse/Farbe/Glow/Lage aller zugeordneten Boxen exakt', pairs.length === N && maxSizeDev <= EPS && maxXzDev <= EPS && maxYDev <= EPS);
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
        + ') mass=(' + w.w + ',' + w.h + ',' + w.d + ') hex=' + w.colorHex + ' glow=' + w.glow);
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
    results.push({ pillar, ps2rows: ps2.rows, webs, transform: best, count: N });
  }

  /* ---------- Welt-Integration (ein Bau fuer alle Pfeiler) ---------- */
  check('buildHesepeWorld vorhanden', typeof mod.buildHesepeWorld === 'function');
  if (typeof mod.buildHesepeWorld === 'function' && results.length) {
    const world = mod.buildHesepeWorld({ addObstacle: () => {}, addBulliBlocker: () => {} });
    const inWorld = new Set();
    if (world && world.group) world.group.traverse((o) => inWorld.add(o));
    for (const r of results) {
      const handle = world ? world[r.pillar.handle] : null;
      check('Welt-Handle ' + r.pillar.handle + ' vorhanden', !!handle);
      if (!handle) continue;
      check('Handle ' + r.pillar.handle + ' in der Weltgruppe', inWorld.has(handle));
      check('Handle ' + r.pillar.handle + ' hat ' + r.count + ' Meshes', collectMeshes(handle).length === r.count);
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

  /* ---------- Kreuzkollisionen der acht Orte untereinander ---------- */
  check('Kreuzvergleich: alle 8 Orte vorhanden', results.length === 8);
  const byNn = new Map(results.map((r) => [r.pillar.nn, r]));
  const order = PILLARS.map((p) => p.nn);
  let globalMin = Infinity;
  let globalPair = '';
  let globalKind = '';
  for (let a = 0; a < order.length; a++) {
    for (let b = a + 1; b < order.length; b++) {
      const ra = byNn.get(order[a]);
      const rb = byNn.get(order[b]);
      if (!ra || !rb) continue;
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
  info('Summe', totalRows + ' PS2-Boxen gegen Web vermessen');
}

try {
  await main();
} catch (e) {
  failed++;
  console.log('FAIL Ausnahme: ' + (e && e.stack ? e.stack : e));
}
console.log('\n' + passed + ' passed, ' + failed + ' failed');
process.exitCode = failed > 0 ? 1 : 0;

import { fileURLToPath } from 'node:url';
import { readFileSync, existsSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import {
  REAL_GRASS, REAL_FIELD_PALETTE, REAL_WORLD_GROUND,
  WORLD_GROUND_TILE_M, WORLD_GROUND_PX, WORLD_GROUND_SEGMENTS, FIELD_PX, FIELD_FURROWS,
  generateGrassPixels, generateWorldGroundPixels, generateFieldPixels,
  worldGroundTintAt, createWorldGroundMaterial, createFieldMaterial,
  paintGrassPattern, paintFieldPattern, addWorldGroundTint
} from '../src/boden-surface.js';

let passed = 0, failed = 0, skipped = 0;
function check(name, cond) {
  if (cond) { passed++; console.log(`PASS ${name}`); }
  else { failed++; console.log(`FAIL ${name}`); }
}
function skip(name, why) { skipped++; console.log(`SKIP ${name} (${why})`); }

const releaseDir = fileURLToPath(new URL('../', import.meta.url));
const mainJs = join(releaseDir, 'src', 'main.js');
const worldJs = join(releaseDir, 'src', 'hesepe_world.js');
if (existsSync(mainJs) && existsSync(worldJs)) {
  const mainText = readFileSync(mainJs, 'utf8');
  const worldText = readFileSync(worldJs, 'utf8');
  const fnSlice = (text, marker) => {
    const i = text.indexOf(marker);
    const j = text.indexOf('\n}', i);
    return i < 0 ? '' : text.slice(i, j < 0 ? i + 4000 : j);
  };
  const grassFn = fnSlice(mainText, 'function drawGrassPattern');
  check('Gras wird gezeichnet',grassFn.includes('paintGrassPattern(g, w, h)'));
  check('Grasfarben', [REAL_GRASS.base,REAL_GRASS.light,REAL_GRASS.dark].join(',') === '#5d7a44,#6b8a4f,#4c6838');
  check('Feldmaterial',worldText.includes('createFieldMaterial(THREE,'));
  const fieldsFn = fnSlice(worldText, 'export function generateFields');
  const m = fieldsFn.match(/const palette\s*=\s*\[([^\]]+)\]/);
  const pal = m ? [...m[1].matchAll(/0x[0-9a-fA-F]+/g)].map((x) => parseInt(x[0], 16)) : [];
  check('provenienz feldpalette', pal.join(',') === REAL_FIELD_PALETTE.join(','));
  const g = worldText.match(/ground:\s*stdMat\((0x[0-9a-fA-F]+)\)/);
  check('provenienz weltboden-hex', !!g && parseInt(g[1], 16) === REAL_WORLD_GROUND);
} else {
  throw Error('Missing sources');
}

/* --- Helfer --- */
function meanAbsNeighborDiff(gen) {
  const { data, width: w, height: h } = gen;
  let s = 0, n = 0;
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w - 1; x++) {
      const o = (y * w + x) * 4;
      s += Math.abs(data[o + 1] - data[o + 4]); n++;
    }
  }
  return s / n;
}
function seamDiff(gen) {
  const { data, width: w, height: h } = gen;
  let sx = 0, sy = 0;
  for (let y = 0; y < h; y++) {
    sx += Math.abs(data[(y * w + w - 1) * 4 + 1] - data[(y * w) * 4 + 1]);
  }
  for (let x = 0; x < w; x++) {
    sy += Math.abs(data[((h - 1) * w + x) * 4 + 1] - data[x * 4 + 1]);
  }
  return { x: sx / h, y: sy / w };
}
function blockStd(gen, block) {
  const { data, width: w, height: h } = gen;
  const vals = [];
  for (let by = 0; by + block <= h; by += block) {
    for (let bx = 0; bx + block <= w; bx += block) {
      let s = 0, n = 0;
      for (let y = by; y < by + block; y++) {
        for (let x = bx; x < bx + block; x++) { s += data[(y * w + x) * 4 + 1]; n++; }
      }
      vals.push(s / n);
    }
  }
  const mean = vals.reduce((a, b) => a + b, 0) / vals.length;
  return Math.sqrt(vals.reduce((a, v) => a + (v - mean) ** 2, 0) / vals.length);
}
function sameBytes(a, b) {
  if (a.length !== b.length) return false;
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false;
  return true;
}

/* --- Generatoren: Determinismus, Massstaebe, Naehte, Mittelfarben --- */
const grass = generateGrassPixels({});
const grass2 = generateGrassPixels({});
check('gras deterministisch', sameBytes(grass.data, grass2.data));
check('gras anderer seed weicht ab', !sameBytes(grass.data, generateGrassPixels({ seed: 99 }).data));
check('gras groesse-alpha', grass.width === 256 && grass.height === 256 && grass.data[3] === 255);
const baseRgb = [0x5d, 0x7a, 0x44];
check('gras mittel nahe basis', grass.mean.every((v, i) => Math.abs(v - baseRgb[i]) <= 12));
check('gras mehrskalig flecken', blockStd(grass, 32) > 4);
check('gras mehrskalig korn', meanAbsNeighborDiff(grass) > 1.1);
{
  const seam = seamDiff(grass), inner = meanAbsNeighborDiff(grass);
  check('gras nahtschluss-x', seam.x <= inner * 2.2 + 2.5);
  check('gras nahtschluss-y', seam.y <= inner * 2.2 + 2.5);
}

const world = generateWorldGroundPixels({ tileM: WORLD_GROUND_TILE_M });
check('welt deterministisch', sameBytes(world.data, generateWorldGroundPixels({}).data));
check('welt kachel-72m-512px', world.width === WORLD_GROUND_PX && world.tileM === 72);
const worldBase = [0x66, 0x78, 0x4c];
check('welt mittel nahe HM-ground', world.mean.every((v, i) => Math.abs(v - worldBase[i]) <= 14));
check('welt mehrskalig flecken', blockStd(world, 64) > 3.5);
check('welt mehrskalig korn', meanAbsNeighborDiff(world) > 0.9);
{
  const seam = seamDiff(world), inner = meanAbsNeighborDiff(world);
  check('welt nahtschluss-x', seam.x <= inner * 2.2 + 2.5);
  check('welt nahtschluss-y', seam.y <= inner * 2.2 + 2.5);
}

const field = generateFieldPixels({});
check('feld deterministisch', sameBytes(field.data, generateFieldPixels({}).data));
check('feld groesse-luminanz', field.width === FIELD_PX && field.mean[0] > 190 && field.mean[0] < 250);
{
  /* Furchen: Spaltenprofil in der Feldmitte, Peaks zaehlen + Kontrast. */
  const { data, width: w, height: h } = field;
  const prof = new Float32Array(w);
  const y0 = Math.floor(h * 0.4), y1 = Math.floor(h * 0.6);
  for (let x = 0; x < w; x++) {
    let s = 0;
    for (let y = y0; y < y1; y++) s += data[(y * w + x) * 4];
    prof[x] = s / (y1 - y0);
  }
  const sorted = [...prof].sort((a, b) => a - b);
  const contrast = sorted[Math.floor(w * 0.95)] - sorted[Math.floor(w * 0.05)];
  check('feld furchen-kontrast', contrast > 10);
  let peaks = 0, lastPeak = -100;
  for (let x = 2; x < w - 2; x++) {
    if (prof[x] >= prof[x - 1] && prof[x] >= prof[x + 1] && prof[x] > prof[x - 2] && prof[x] > prof[x + 2]
      && x - lastPeak >= 8) { peaks++; lastPeak = x; }
  }
  check(`feld furchen-zahl (${peaks} statt ~${FIELD_FURROWS})`, peaks >= FIELD_FURROWS - 6 && peaks <= FIELD_FURROWS + 7);
  /* Weicher Rand: Rahmen aussen dunkler als die Mitte. */
  let rimSum = 0, rimN = 0, midSum = 0, midN = 0;
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      const v = data[(y * w + x) * 4];
      const dEdge = Math.min(x, y, w - 1 - x, h - 1 - y);
      if (dEdge < 10) { rimSum += v; rimN++; }
      else if (x > w * 0.35 && x < w * 0.65 && y > h * 0.35 && y < h * 0.65) { midSum += v; midN++; }
    }
  }
  check('feld weicher-rand', rimSum / rimN < (midSum / midN) * 0.97);
}

/* --- Welt-Tint --- */
{
  const vals = [];
  let ok = true;
  for (let x = -700; x <= 700; x += 35) {
    for (let z = -700; z <= 700; z += 35) {
      const t = worldGroundTintAt(x, z);
      vals.push(t[1]);
      for (const c of t) if (c < 0.8 || c > 1.16) ok = false;
    }
  }
  const mean = vals.reduce((a, b) => a + b, 0) / vals.length;
  const std = Math.sqrt(vals.reduce((a, v) => a + (v - mean) ** 2, 0) / vals.length);
  check('welt-tint bereich-dezent', ok);
  check('welt-tint variation-weltmass', std > 0.02);
  const a1 = worldGroundTintAt(123.4, -456.7), a2 = worldGroundTintAt(123.4, -456.7);
  check('welt-tint deterministisch', a1.every((v, i) => v === a2[i]));
}
check('kosten teile', WORLD_GROUND_PX === 512 && FIELD_PX === 512
  && WORLD_GROUND_SEGMENTS === 64 && (WORLD_GROUND_SEGMENTS + 1) ** 2 === 4225);

/* --- Maler mit Canvas-Stub --- */
function fakeCtx() {
  return {
    last: null, fillStyle: '', fillCount: 0,
    createImageData(w, h) { return { data: new Uint8ClampedArray(w * h * 4), width: w, height: h }; },
    putImageData(img) { this.last = img; },
    fillRect() { this.fillCount++; }
  };
}
{
  const ctx = fakeCtx();
  paintGrassPattern(ctx, 64, 64);
  check('maler gras putImageData', !!ctx.last && ctx.last.data.length === 64 * 64 * 4 && ctx.last.data[3] === 255);
  const ctx2 = fakeCtx();
  paintFieldPattern(ctx2, 64, 64);
  check('maler feld putImageData', !!ctx2.last && ctx2.last.data[0] > 150);
  const ctx3 = fakeCtx();
  ctx3.putImageData = null;
  paintGrassPattern(ctx3, 32, 32);
  check('maler fallback-vollflaeche', ctx3.fillCount > 0 && ctx3.fillStyle === REAL_GRASS.base);
}

/* --- THREE-Adapter: Fallback ohne Canvas, Texturen mit Stub --- */
const threeUrl = join(releaseDir, 'vendor', 'three.module.min.js');
if (existsSync(threeUrl)) {
  const THREE = await import(pathToFileURL(threeUrl).href);
  const wFallback = createWorldGroundMaterial(THREE, null);
  check('adapter welt-fallback-farbe',
    wFallback.userData.bodenFallback === true && wFallback.color.getHex() === REAL_WORLD_GROUND
    && wFallback.vertexColors === true && !wFallback.map);
  const fFallback = createFieldMaterial(THREE, null);
  check('adapter feld-fallback-weiss',
    fFallback.userData.bodenFallback === true && fFallback.color.getHex() === 0xffffff && !fFallback.map);
  const geo = new THREE.PlaneGeometry(1400, 1400, WORLD_GROUND_SEGMENTS, WORLD_GROUND_SEGMENTS);
  const n = addWorldGroundTint(geo, THREE);
  const colAttr = geo.getAttribute('color');
  check('adapter welt-tint-4225', n === 4225 && !!colAttr && colAttr.count === 4225 && colAttr.itemSize === 3);
  let tintOk = !!colAttr;
  if (colAttr) {
    for (let i = 0; i < colAttr.array.length; i++) {
      const v = colAttr.array[i];
      if (!(v >= 0.8 && v <= 1.16)) { tintOk = false; break; }
    }
  }
  check('adapter welt-tint-werte', tintOk);

  /* Zweite THREE-Instanz (Query), damit der Cache die Stub-Texturen
     nicht mit dem Fallback verwechselt. */
  const THREE2 = await import(pathToFileURL(threeUrl).href + '?boden328');
  const stubCtx = fakeCtx();
  const stubDoc = {
    createElement() {
      return { width: 0, height: 0, getContext() { return stubCtx; } };
    }
  };
  const wMat = createWorldGroundMaterial(THREE2, stubDoc);
  check('adapter welt-textur-repeat',
    !!wMat.map && Math.abs(wMat.map.repeat.x - 1400 / WORLD_GROUND_TILE_M) < 1e-9
    && wMat.map.wrapS === THREE2.RepeatWrapping && wMat.vertexColors === true);
  const fMat = createFieldMaterial(THREE2, stubDoc);
  check('adapter feld-textur-clamp',
    !!fMat.map && fMat.map.wrapS === THREE2.ClampToEdgeWrapping && fMat.color.getHex() === 0xffffff);
  check('adapter cache-stabil',
    createWorldGroundMaterial(THREE2, stubDoc) === wMat
    && createFieldMaterial(THREE2, stubDoc) === fMat);
} else {
  skip('adapter-three', `vendor three fehlt unter ${releaseDir}`);
}

console.log(`\n328-boden surface: ${passed} PASS, ${failed} FAIL, ${skipped} SKIP`);
process.exit(failed ? 1 : 0);

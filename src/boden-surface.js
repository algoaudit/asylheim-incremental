/* 328-boden: glaubwuerdige Bodenflaechen fuer Asylheim Web (Gras, Erde,
   Felder). Nur Oberflaechen-Textur und Welt-Tint, keine Geometrie ausser
   der Weltboden-Unterteilung fuer Vertex-Tint, keine Strassen, keine
   Baeume, keine neuen Draw-Calls (bestehende Meshes behalten ihre
   Instanzen und Farben).
   Reine Pixel-Generatoren + duennes THREE-Adapter-Stueck. Keine Imports:
   THREE und document werden vom Aufrufer durchgereicht, damit dieselbe
   Datei im Browser und in Node-Tests laeuft (Muster wie 325-asphalt).
   Alle Texturen sind seed-deterministisch. Gras- und Weltboden-Textur
   kacheln in beiden Achsen lueckenlos (umlaufende Wertgitter, umlaufende
   Tupfer-Stempel). Die Feldtextur spannt exakt eine Feldflaeche
   (U = Breite, V = Tiefe, einmal pro Instanz) und kachelt nicht: ihre
   weichen Raender sind der gewollte Uebergang zum umgebenden Gras.
   Die Feldrichtung laeuft entlang U (Welt-X), passend zu den
   achsparallelen Feldboxen aus generateFields() (Rotation 0).

   Farben stammen 1:1 aus release14 (keine fremden Assets):
   - Gras (main.js drawGrassPattern): Basis #5d7a44, Tupfer #6b8a4f/#4c6838.
   - Felder (hesepe_world.js generateFields): REAL_FIELD_PALETTE.
   - Weltboden (hesepe_world.js HM.ground): 0x66784c.
   Die Tests pruefen diese Gleichheit gegen die Quelldateien.

   Speicher/Kosten: Weltboden 512x512 + Feld 512x512 (zwei Canvas-
   Texturen), LAB-Gras bleibt die bestehende 256x256-Leinwand mit
   neuem Inhalt. 64x64 Segmente auf der Weltboden-Ebene nur fuer den
   Welt-Tint (4225 Vertices, ein Draw-Call wie bisher). */

export const BODEN_SEED = 328001;
export const WORLD_GROUND_TILE_M = 72;
export const WORLD_GROUND_PX = 512;
export const WORLD_GROUND_SEGMENTS = 64;
export const FIELD_PX = 512;
export const FIELD_FURROWS = 26;
export const GRASS_PX = 256;

/* Farben exakt aus release14 (Tests gleichen sie mit den Quellen ab). */
export const REAL_GRASS = { base: '#5d7a44', light: '#6b8a4f', dark: '#4c6838' };
export const REAL_FIELD_PALETTE = [
  0x6b8a4f, 0x7da05c, 0x5d7a44, 0x8aa864, 0x8a6f4d,
  0x77603f, 0xa08b62, 0xa9b36a, 0x74945a
];
export const REAL_WORLD_GROUND = 0x66784c;
/* Trockene/erdige Zieltoene fuer die weichen Flecken in Gras und
   Weltboden: ebenfalls release14-Werte (Stroh/Erde aus der
   Feldpalette), keine neue Farbe. */
export const EARTH438 = '#8a6f4d';
export const STRAW_A9 = '#a9b36a';

export function mulberry32(seed) {
  let a = seed >>> 0;
  return function next() {
    a = (a + 0x6d2b79f5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

function hash01(ix, iy, seed) {
  let h = (seed | 0) ^ Math.imul(ix | 0, 374761393) ^ Math.imul(iy | 0, 668265263);
  h = Math.imul(h ^ (h >>> 13), 1274126177);
  return ((h ^ (h >>> 16)) >>> 0) / 4294967296;
}

function clamp01(v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
function lerp(a, b, t) { return a + (b - a) * t; }
function smoothstep(a, b, x) {
  const t = clamp01((x - a) / (b - a));
  return t * t * (3 - 2 * t);
}
function hexToRgb(hex) {
  const n = typeof hex === 'number' ? hex : parseInt(String(hex).slice(1), 16);
  return [n >> 16 & 255, n >> 8 & 255, n & 255];
}

/* Umlaufendes Wertgitter: bilineare Interpolation mit Modulschachtelung,
   exakt periodisch mit der Gitterausdehnung in beiden Achsen. */
function makeLayer(nx, ny, seed) {
  const data = new Float32Array(nx * ny);
  for (let j = 0; j < ny; j++) {
    for (let i = 0; i < nx; i++) data[j * nx + i] = hash01(i, j, seed);
  }
  return { nx, ny, data };
}
function sampleLayer(layer, u, v) {
  const { nx, ny, data } = layer;
  const x = u * nx;
  const y = v * ny;
  const x0 = Math.floor(x);
  const y0 = Math.floor(y);
  let fx = x - x0;
  let fy = y - y0;
  fx = fx * fx * (3 - 2 * fx);
  fy = fy * fy * (3 - 2 * fy);
  const ix0 = ((x0 % nx) + nx) % nx;
  const ix1 = (ix0 + 1) % nx;
  const iy0 = ((y0 % ny) + ny) % ny;
  const iy1 = (iy0 + 1) % ny;
  const a = data[iy0 * nx + ix0];
  const b = data[iy0 * nx + ix1];
  const c = data[iy1 * nx + ix0];
  const d = data[iy1 * nx + ix1];
  return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

/* Nicht-periodisches Welt-Wertgitter fuer den Welt-Tint: Knoten in
   Weltmetern, glatte Interpolation, kein Kacheln ueber 1400 m. */
function worldNoise(x, z, cellM, seed) {
  const gx = x / cellM;
  const gz = z / cellM;
  const x0 = Math.floor(gx);
  const z0 = Math.floor(gz);
  let fx = gx - x0;
  let fz = gz - z0;
  fx = fx * fx * (3 - 2 * fx);
  fz = fz * fz * (3 - 2 * fz);
  const a = hash01(x0, z0, seed);
  const b = hash01(x0 + 1, z0, seed);
  const c = hash01(x0, z0 + 1, seed);
  const d = hash01(x0 + 1, z0 + 1, seed);
  return a + (b - a) * fx + (c - a) * fz + (a - b - c + d) * fx * fz;
}

/* Kurze Tupfer (Halme, Strohhaecksel, Erdkrumen) an umlaufender
   Position: jeder Stempel wird bei Ueberlauf an der gegenueberliegenden
   Kante nachgezeichnet, damit die Kachel geschlossen bleibt. */
function stampSpeckles(rnd, data, w, h, count, colors, tallPx, strength = 0.82) {
  const oob = (x, y) => x < 0 || y < 0 || x >= w || y >= h;
  const put = (x, y, rgb) => {
    if (oob(x, y)) return;
    const o = (y * w + x) * 4;
    data[o] = Math.round(lerp(data[o], rgb[0], strength));
    data[o + 1] = Math.round(lerp(data[o + 1], rgb[1], strength));
    data[o + 2] = Math.round(lerp(data[o + 2], rgb[2], strength));
  };
  for (let i = 0; i < count; i++) {
    const cx = Math.floor(rnd() * w);
    const cy = Math.floor(rnd() * h);
    const wide = rnd() < 0.35 ? 2 : 1;
    const tall = 1 + Math.floor(rnd() * tallPx);
    const rgb = colors[Math.floor(rnd() * colors.length) % colors.length];
    for (const [ox, oy] of [[0, 0], [-w, 0], [w, 0], [0, -h], [0, h]]) {
      for (let dy = 0; dy < tall; dy++) {
        for (let dx = 0; dx < wide; dx++) put(cx + dx + ox, cy + dy + oy, rgb);
      }
    }
  }
}

function meanRgb(data) {
  let r = 0, g = 0, b = 0;
  const n = data.length / 4;
  for (let o = 0; o < data.length; o += 4) { r += data[o]; g += data[o + 1]; b += data[o + 2]; }
  return [Math.round(r / n), Math.round(g / n), Math.round(b / n)];
}

/* Mehrskaliges Gras fuer die LAB-Flaeche (256 px wie bisher).
   Drei Skalen: grosse weiche Flecken (hell/dunkel/trocken), mittlere
   Wolken und feines Korn plus Halm-Tupfer in den release14-Gruentoenen.
   Mittelwert bleibt nahe der bisherigen Basis #5d7a44. */
export function generateGrassPixels(opts = {}) {
  const seed = (opts.seed === undefined ? BODEN_SEED : opts.seed) | 0;
  const w = Math.max(16, Math.round(opts.width || GRASS_PX));
  const h = Math.max(16, Math.round(opts.height || GRASS_PX));
  const rnd = mulberry32(seed ^ 0x77);
  const base = hexToRgb(REAL_GRASS.base);
  const light = hexToRgb(REAL_GRASS.light);
  const dark = hexToRgb(REAL_GRASS.dark);
  const straw = hexToRgb(STRAW_A9);
  const earth = hexToRgb(EARTH438);
  const blotch = makeLayer(5, 5, seed ^ 0x11);
  const cloud = makeLayer(18, 18, seed ^ 0x22);
  const dryness = makeLayer(7, 7, seed ^ 0x33);
  const data = new Uint8ClampedArray(w * h * 4);
  for (let py = 0; py < h; py++) {
    const v = (py + 0.5) / h;
    for (let px = 0; px < w; px++) {
      const u = (px + 0.5) / w;
      const bl = sampleLayer(blotch, u, v);
      const cl = sampleLayer(cloud, u, v);
      const dry = sampleLayer(dryness, u, v);
      const fine = hash01(px, py, seed ^ 0x51);
      let r, g, b;
      if (bl < 0.42) { const t = bl / 0.42; r = lerp(dark[0], base[0], t); g = lerp(dark[1], base[1], t); b = lerp(dark[2], base[2], t); }
      else if (bl > 0.62) { const t = (bl - 0.62) / 0.38; r = lerp(base[0], light[0], t); g = lerp(base[1], light[1], t); b = lerp(base[2], light[2], t); }
      else { r = base[0]; g = base[1]; b = base[2]; }
      const lum = 1 + (cl - 0.5) * 0.16 + (fine - 0.5) * 0.09;
      r *= lum; g *= lum; b *= lum;
      const dryAmt = smoothstep(0.62, 0.88, dry) * 0.55;
      const dryTo = dry > 0.5 ? straw : earth;
      r = lerp(r, dryTo[0], dryAmt); g = lerp(g, dryTo[1], dryAmt); b = lerp(b, dryTo[2], dryAmt);
      const o = (py * w + px) * 4;
      data[o] = r; data[o + 1] = g; data[o + 2] = b; data[o + 3] = 255;
    }
  }
  stampSpeckles(rnd, data, w, h, Math.round(w * h / 38), [light, dark, light], 3, 0.7);
  stampSpeckles(rnd, data, w, h, Math.round(w * h / 1400), [straw, earth], 2, 0.65);
  return { width: w, height: h, data, seed, mean: meanRgb(data) };
}

/* Weltboden-Kachel (72 m): Gras mit weichen Erd- und Trockenflecken,
   drei Skalen wie das Gras, Basis exakt das bisherige HM.ground-Gruen.
   Eine Kachel in 512 px ergibt rund 7 px/m; das feine Korn traegt der
   Halm-Kruemel-Stempel, die grosse Lesbarkeit die Flecken. */
export function generateWorldGroundPixels(opts = {}) {
  const seed = (opts.seed === undefined ? BODEN_SEED + 7 : opts.seed) | 0;
  const w = Math.max(16, Math.round(opts.width || WORLD_GROUND_PX));
  const h = Math.max(16, Math.round(opts.height || WORLD_GROUND_PX));
  const rnd = mulberry32(seed ^ 0x77);
  const base = hexToRgb(REAL_WORLD_GROUND);
  const grassLight = hexToRgb(REAL_GRASS.light);
  const grassDark = hexToRgb(REAL_GRASS.dark);
  const earth = hexToRgb(EARTH438);
  const earthDark = hexToRgb('#77603f');
  const straw = hexToRgb(STRAW_A9);
  const large = makeLayer(4, 4, seed ^ 0x11);
  const medium = makeLayer(14, 14, seed ^ 0x22);
  const patch = makeLayer(6, 6, seed ^ 0x33);
  const data = new Uint8ClampedArray(w * h * 4);
  for (let py = 0; py < h; py++) {
    const v = (py + 0.5) / h;
    for (let px = 0; px < w; px++) {
      const u = (px + 0.5) / w;
      const lg = sampleLayer(large, u, v);
      const md = sampleLayer(medium, u, v);
      const pa = sampleLayer(patch, u, v);
      const fine = hash01(px, py, seed ^ 0x51);
      let r = base[0], g = base[1], b = base[2];
      const toLight = smoothstep(0.5, 0.9, lg) * 0.42;
      r = lerp(r, grassLight[0], toLight); g = lerp(g, grassLight[1], toLight); b = lerp(b, grassLight[2], toLight);
      const toDark = smoothstep(0.45, 0.15, lg) * 0.4;
      r = lerp(r, grassDark[0], toDark); g = lerp(g, grassDark[1], toDark); b = lerp(b, grassDark[2], toDark);
      const earthAmt = smoothstep(0.52, 0.95, pa) * 0.48;
      const earthTo = lg > 0.5 ? earth : earthDark;
      r = lerp(r, earthTo[0], earthAmt); g = lerp(g, earthTo[1], earthAmt); b = lerp(b, earthTo[2], earthAmt);
      const strawAmt = smoothstep(0.68, 0.95, md) * 0.22;
      r = lerp(r, straw[0], strawAmt); g = lerp(g, straw[1], strawAmt); b = lerp(b, straw[2], strawAmt);
      const lum = 1 + (md - 0.5) * 0.14 + (fine - 0.5) * 0.08;
      const o = (py * w + px) * 4;
      data[o] = r * lum; data[o + 1] = g * lum; data[o + 2] = b * lum; data[o + 3] = 255;
    }
  }
  stampSpeckles(rnd, data, w, h, Math.round(w * h / 95), [grassLight, grassDark], 3, 0.55);
  stampSpeckles(rnd, data, w, h, Math.round(w * h / 480), [earth, straw], 2, 0.55);
  return { width: w, height: h, data, seed, tileM: opts.tileM || WORLD_GROUND_TILE_M, mean: meanRgb(data) };
}

/* Feld-Oberseite als helle Luminanz-Textur zum Multiplizieren mit der
   bestehenden Instanzfarbe (Palette aus generateFields bleibt die
   sichtbare Farbe, nichts wird umgefärbt). Furchen laufen entlang V
   (Zeilen in U-Richtung), mit leichter Wellenlage statt Linealstrich;
   ein weicher, waermerer Rand (Vorgewende) laesst die Boxkante zum
   Gras auslaufen. Spannt einmal die Feldflaeche (kein Kacheln). */
export function generateFieldPixels(opts = {}) {
  const seed = (opts.seed === undefined ? BODEN_SEED + 13 : opts.seed) | 0;
  const w = Math.max(16, Math.round(opts.width || FIELD_PX));
  const h = Math.max(16, Math.round(opts.height || FIELD_PX));
  const furrows = Math.max(4, Math.round(opts.furrows || FIELD_FURROWS));
  const rnd = mulberry32(seed ^ 0x77);
  const mottle = makeLayer(10, 10, seed ^ 0x22);
  const streaks = makeLayer(48, 6, seed ^ 0x44);
  const wobble = makeLayer(1, 10, seed ^ 0x55);
  const data = new Uint8ClampedArray(w * h * 4);
  const edgePx = Math.max(6, Math.round(w * 0.045));
  for (let py = 0; py < h; py++) {
    const v = (py + 0.5) / h;
    const wob = (sampleLayer(wobble, 0.25, v) - 0.5) * 0.5
      + Math.sin(v * Math.PI * 2 * 3 + seed) * 0.08;
    for (let px = 0; px < w; px++) {
      const u = (px + 0.5) / w;
      const phase = (u * furrows + wob) % 1;
      const prof = 0.5 + 0.5 * Math.cos(phase * Math.PI * 2);
      const shaped = Math.pow(prof, 1.35);
      const mo = sampleLayer(mottle, u, v);
      const st = sampleLayer(streaks, u, v);
      const fine = hash01(px, py, seed ^ 0x51);
      let lum = 232 + (mo - 0.5) * 26 + (st - 0.5) * 14 + (fine - 0.5) * 11;
      lum *= 0.92 + 0.13 * shaped;
      const edgeDist = Math.min(px + 0.5, py + 0.5, w - px - 0.5, h - py - 0.5);
      const rim = smoothstep(0, edgePx, edgeDist);
      lum *= 0.88 + 0.12 * rim;
      const o = (py * w + px) * 4;
      const warm = (1 - rim) * 5 + (mo - 0.5) * 4;
      data[o] = lum + warm;
      data[o + 1] = lum;
      data[o + 2] = lum - warm * 0.8;
      data[o + 3] = 255;
    }
  }
  stampSpeckles(rnd, data, w, h, Math.round(w * h / 520), [[246, 240, 214], [196, 182, 150]], 2);
  return { width: w, height: h, data, seed, furrows, mean: meanRgb(data) };
}

/* Leichte, unregelmaessige Variation im Weltmassstab: zwei nicht-
   periodische Rauschen in Weltmetern (rund 230 m und 90 m) ergeben
   Helligkeit und einen Hauch Trocken-Waerme pro Punkt. Die Werte
   bleiben bewusst klein (Lesbarkeit wie bisher, nur lebendiger). */
export function worldGroundTintAt(x, z) {
  const large = worldNoise(x, z, 230, BODEN_SEED ^ 0x71);
  const small = worldNoise(x, z, 90, BODEN_SEED ^ 0x72);
  const lum = 1 + (large - 0.5) * 0.13 + (small - 0.5) * 0.07;
  const dry = clamp01((small - 0.55) * 1.6) * 0.5 + clamp01((large - 0.6) * 1.4) * 0.5;
  return [
    Math.min(1.14, Math.max(0.84, lum * (1 + dry * 0.045))),
    Math.min(1.1, Math.max(0.86, lum)),
    Math.min(1.08, Math.max(0.82, lum * (1 - dry * 0.06)))
  ];
}

export function computeWorldTintColors(positions) {
  const out = new Float32Array((positions.length / 2) * 3);
  for (let i = 0; i < positions.length / 2; i++) {
    const t = worldGroundTintAt(positions[i * 2], positions[i * 2 + 1]);
    out[i * 3] = t[0]; out[i * 3 + 1] = t[1]; out[i * 3 + 2] = t[2];
  }
  return out;
}

/* Vertex-Tint auf die Weltboden-Ebene schreiben (xy = lokale Ebene,
   nach der Drehung Welt-X/Z, Vorzeichen egal fuer Rauschen). */
export function addWorldGroundTint(geometry, THREE) {
  if (!geometry || !geometry.getAttribute) return 0;
  const pos = geometry.getAttribute('position');
  if (!pos) return 0;
  let xy;
  if (pos.array && pos.count && pos.array.length >= pos.count * 3) {
    xy = new Float32Array(pos.count * 2);
    for (let i = 0; i < pos.count; i++) { xy[i * 2] = pos.array[i * 3]; xy[i * 2 + 1] = pos.array[i * 3 + 1]; }
  } else if (pos.array && pos.count && pos.array.length >= pos.count * 2) {
    xy = Float32Array.from(pos.array);
  } else return 0;
  const colors = computeWorldTintColors(xy);
  geometry.setAttribute('color', new THREE.BufferAttribute(colors, 3));
  return pos.count;
}

function putPixels(g, w, h, gen, fillHex) {
  let done = false;
  try {
    if (g && g.putImageData) {
      const img = typeof ImageData !== 'undefined'
        ? new ImageData(new Uint8ClampedArray(gen.data), gen.width, gen.height)
        : null;
      if (img) { g.putImageData(img, 0, 0); done = true; }
      else if (g.createImageData) {
        const im2 = g.createImageData(w, h);
        im2.data.set(gen.data);
        g.putImageData(im2, 0, 0);
        done = true;
      }
    }
  } catch { done = false; }
  if (!done) {
    g.fillStyle = fillHex;
    g.fillRect(0, 0, w, h);
  }
}

/* Canvas-Maler mit denselben Signaturen wie drawGrassPattern in main.js. */
export function paintGrassPattern(g, w, h) {
  putPixels(g, w, h, generateGrassPixels({ width: w, height: h }), REAL_GRASS.base);
}
export function paintWorldGroundPattern(g, w, h) {
  putPixels(g, w, h, generateWorldGroundPixels({ width: w, height: h }), '#66784c');
}
export function paintFieldPattern(g, w, h) {
  putPixels(g, w, h, generateFieldPixels({ width: w, height: h }), '#e8e2cc');
}

function canvasTexture(THREE, doc, gen, wrap) {
  const canvas = doc.createElement('canvas');
  canvas.width = gen.width;
  canvas.height = gen.height;
  const g = canvas.getContext('2d');
  if (!g) return null;
  putPixels(g, gen.width, gen.height, gen, '#66784c');
  const tex = new THREE.CanvasTexture(canvas);
  tex.colorSpace = THREE.SRGBColorSpace;
  tex.wrapS = wrap;
  tex.wrapT = wrap;
  tex.anisotropy = 4;
  return tex;
}
function canvas2dAvailable(doc) {
  try {
    if (!doc || !doc.createElement) return false;
    const c = doc.createElement('canvas');
    return !!(c && c.getContext && c.getContext('2d'));
  } catch { return false; }
}

const worldMatCache = new WeakMap();
const fieldMatCache = new WeakMap();

/* Weltboden-Material: bisherige Farbe als Basis (Textur traegt sie),
   Vertex-Tint fuer die Weltvariation, eine Textur 512 px auf 72 m.
   Ohne Canvas (Node-Tests) gleiches Verhalten wie HM.ground bisher:
   reine Farbe 0x66784c, roughness 0.92, metalness 0.02. */
export function createWorldGroundMaterial(THREE, doc, opts = {}) {
  if (!THREE) throw new Error('boden-surface: THREE erforderlich');
  const cached = worldMatCache.get(THREE);
  if (cached) return cached;
  let mat;
  if (canvas2dAvailable(doc)) {
    const worldSizeM = opts.worldSizeM || 1400;
    const tileM = opts.tileM || WORLD_GROUND_TILE_M;
    const gen = generateWorldGroundPixels({ seed: opts.seed, tileM });
    const tex = canvasTexture(THREE, doc, gen, THREE.RepeatWrapping);
    tex.repeat.set(worldSizeM / tileM, worldSizeM / tileM);
    mat = new THREE.MeshStandardMaterial({
      map: tex, color: 0xffffff, roughness: 1.0, metalness: 0.0, vertexColors: true
    });
    mat.userData.bodenGen = gen;
  } else {
    mat = new THREE.MeshStandardMaterial({
      color: REAL_WORLD_GROUND, roughness: 0.92, metalness: 0.02, vertexColors: true
    });
    mat.userData.bodenFallback = true;
  }
  worldMatCache.set(THREE, mat);
  return mat;
}

/* Feld-Material: weisse Luminanz-Textur, die Instanzfarbe aus
   generateFields multipliziert wie bisher. Ohne Canvas exakt das
   bisherige stdMat(0xffffff) (roughness 0.92, metalness 0.02). */
export function createFieldMaterial(THREE, doc, opts = {}) {
  if (!THREE) throw new Error('boden-surface: THREE erforderlich');
  const cached = fieldMatCache.get(THREE);
  if (cached) return cached;
  let mat;
  if (canvas2dAvailable(doc)) {
    const gen = generateFieldPixels({ seed: opts.seed });
    const tex = canvasTexture(THREE, doc, gen, THREE.ClampToEdgeWrapping);
    mat = new THREE.MeshStandardMaterial({
      map: tex, color: 0xffffff, roughness: 0.96, metalness: 0.0
    });
    mat.userData.bodenGen = gen;
  } else {
    mat = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: 0.92, metalness: 0.02 });
    mat.userData.bodenFallback = true;
  }
  fieldMatCache.set(THREE, mat);
  return mat;
}

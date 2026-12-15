/* 325-asphalt: prozedurale, reproduzierbare Asphalt-Oberflaechen fuer
   Asylheim Web (nur Fahrbahnoberflaeche, keine Deko-Geometrie).
   Reine Pixel-Generatoren + UV-Helfer + duennes THREE-Adapter-Stueck.
   Keine Imports: THREE und document werden vom Aufrufer durchgereicht,
   damit dieselbe Datei im Browser und in Node-Tests laeuft.
   Alle Texturen sind seed-deterministisch. Die Fuell-Textur kachelt in
   beiden Achsen lueckenlos (umlaufende Wertgitter). Die Querschnitt-
   Textur spannt exakt eine Fahrbahnbreite (U = quer, 0..1 Rand zu
   Rand, mit auslaufenden Raendern) und kachelt nur laengs (V, peridoisch
   mit CROSS_TILE_LEN_M). Markierungen bleiben Sache der bestehenden
   InstancedMeshes; in den Texturen wird kein Strich gemalt. */

export const PX_PER_M = 64;
export const FILL_TILE_M = 8;
export const CROSS_TILE_LEN_M = 10;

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
function smoothstep(a, b, x) {
  const t = clamp01((x - a) / (b - a));
  return t * t * (3 - 2 * t);
}
function gauss(d, sigma) {
  const q = d / sigma;
  return Math.exp(-0.5 * q * q);
}

/* Umlaufendes Wertgitter: Gitterwerte sind Hash-Zufall an den Knoten,
   Sampling ist bilineare Interpolation mit Modulschachtelung, also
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
  const fx = x - x0;
  const fy = y - y0;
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

/* Riss-Maske: Polylinien mit 1-px-Stempeln, in V (und bei Bedarf U)
   um die Kachelbreite versetzt nachgezeichnet, damit Risse ueber die
   Naht hinweg geschlossen bleiben. */
function stampCracks(mask, w, h, points, radius, wrapX, wrapY) {
  const r = Math.max(1, Math.round(radius));
  const draw = (ox, oy) => {
    for (let s = 0; s + 1 < points.length; s++) {
      const [x0, y0] = points[s];
      const [x1, y1] = points[s + 1];
      const steps = Math.max(1, Math.ceil(Math.hypot(x1 - x0, y1 - y0)));
      for (let k = 0; k <= steps; k++) {
        const cx = Math.round(x0 + ((x1 - x0) * k) / steps) + ox;
        const cy = Math.round(y0 + ((y1 - y0) * k) / steps) + oy;
        for (let dy = -r; dy <= r; dy++) {
          for (let dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy > r * r + 0.5) continue;
            const px = cx + dx;
            const py = cy + dy;
            let wx = px;
            let wy = py;
            if (wrapX) wx = ((px % w) + w) % w;
            if (wrapY) wy = ((py % h) + h) % h;
            if (wx < 0 || wy < 0 || wx >= w || wy >= h) continue;
            const fall = 1 - Math.hypot(dx, dy) / (r + 0.6);
            const idx = wy * w + wx;
            const val = Math.max(mask[idx], 0.35 + 0.65 * fall);
            mask[idx] = val;
          }
        }
      }
    }
  };
  draw(0, 0);
  if (wrapX) { draw(-w, 0); draw(w, 0); }
  if (wrapY) { draw(0, -h); draw(0, h); }
  if (wrapX && wrapY) { draw(-w, -h); draw(w, -h); draw(-w, h); draw(w, h); }
}

/* Abgerundetes Rechteck (SDF in Pixeln/Metern, je nach Aufruf). */
function roundedRectSdf(dx, dy, hw, hh, r) {
  const qx = Math.abs(dx) - hw + r;
  const qy = Math.abs(dy) - hh + r;
  const ax = Math.max(qx, 0);
  const ay = Math.max(qy, 0);
  return Math.hypot(ax, ay) + Math.min(Math.max(qx, qy), 0) - r;
}

function wrapDelta(d, period) {
  return d - period * Math.round(d / period);
}

export function generateFillAsphalt(opts = {}) {
  const seed = (opts.seed === undefined ? 325002 : opts.seed) | 0;
  const size = Math.max(64, Math.round(opts.sizePx || FILL_TILE_M * PX_PER_M));
  const tileM = opts.tileM || FILL_TILE_M;
  const rnd = mulberry32(seed);
  const coarse = makeLayer(6, 6, seed ^ 0x11);
  const medium = makeLayer(24, 24, seed ^ 0x22);
  const warm = makeLayer(4, 4, seed ^ 0x33);

  const patches = [];
  for (let i = 0; i < 2; i++) {
    let cx = rnd() * size;
    let cy = rnd() * size;
    for (let tries = 0; tries < 8 && patches.length; tries++) {
      const ok = patches.every((p) => Math.hypot(wrapDelta(cx - p.cx, size), wrapDelta(cy - p.cy, size)) > 2.4 * (size / tileM));
      if (ok) break;
      cx = rnd() * size;
      cy = rnd() * size;
    }
    patches.push({
      cx,
      cy,
      hw: (0.55 + rnd() * 0.9) * (size / tileM),
      hh: (0.4 + rnd() * 0.65) * (size / tileM),
      r: (0.25 + rnd() * 0.3) * (size / tileM)
    });
  }
  const crackMask = new Float32Array(size * size);
  for (let c = 0; c < 2; c++) {
    const pts = randomWalk(rnd, rnd() * size, rnd() * size, 26, size / 46);
    stampCracks(crackMask, size, size, pts, 1.15, true, true);
  }

  const color = new Uint8ClampedArray(size * size * 4);
  const roughness = new Uint8ClampedArray(size * size * 4);
  let lumSum = 0;
  for (let py = 0; py < size; py++) {
    const v = (py + 0.5) / size;
    for (let px = 0; px < size; px++) {
      const u = (px + 0.5) / size;
      const idx = py * size + px;
      const co = sampleLayer(coarse, u, v);
      const me = sampleLayer(medium, u, v);
      const wa = sampleLayer(warm, u, v);
      const fine = hash01(px, py, seed ^ 0x51);
      const fleck = hash01(px >> 1, py >> 1, seed ^ 0x62);
      let lum = 69 + (co - 0.5) * 30 + (me - 0.5) * 20 + (fine - 0.5) * 13;
      if (fleck > 0.97) lum += 15;
      else if (fleck < 0.03) lum -= 11;

      let patchStr = 0;
      let seamStr = 0;
      for (const p of patches) {
        const dx = wrapDelta(px + 0.5 - p.cx, size);
        const dy = wrapDelta(py + 0.5 - p.cy, size);
        const d = roundedRectSdf(dx, dy, p.hw, p.hh, p.r) + (me - 0.5) * size * 0.02;
        patchStr = Math.max(patchStr, smoothstep(10, -10, d));
        seamStr = Math.max(seamStr, gauss(d, 1.1) * (1 - smoothstep(0, 4, -d)) * (0.4 + 0.6 * me));
      }
      const crack = crackMask[idx];
      lum *= 1 - 0.14 * patchStr - 0.15 * seamStr - 0.4 * crack;
      lum += patchStr * (me - 0.5) * 16;

      const warmAmt = (wa - 0.5) * 7;
      const o = idx * 4;
      color[o] = lum * 0.98 + warmAmt;
      color[o + 1] = lum;
      color[o + 2] = lum * 1.07 - warmAmt * 0.7 + patchStr * 1;
      color[o + 3] = 255;

      let rgh = 240 - (co - 0.5) * 16 - patchStr * 26 - seamStr * 10 + (fine - 0.5) * 12;
      rgh = Math.max(196, Math.min(252, rgh));
      roughness[o] = rgh;
      roughness[o + 1] = rgh;
      roughness[o + 2] = rgh;
      roughness[o + 3] = 255;
      lumSum += lum;
    }
  }
  return {
    width: size,
    height: size,
    color,
    roughness,
    seed,
    tileM,
    patches: patches.map((p) => ({
      cxM: p.cx / size * tileM, cyM: p.cy / size * tileM,
      hwM: p.hw / size * tileM, hhM: p.hh / size * tileM
    })),
    meanLum: lumSum / (size * size)
  };
}

function randomWalk(rnd, startX, startY, steps, stepLen) {
  const pts = [[startX, startY]];
  let x = startX;
  let y = startY;
  let ang = rnd() * Math.PI * 2;
  for (let i = 0; i < steps; i++) {
    ang += (rnd() - 0.5) * 1.6;
    x += Math.cos(ang) * stepLen;
    y += Math.sin(ang) * stepLen;
    pts.push([x, y]);
  }
  return pts;
}

/* Querschnitt-Textur fuer eine Fahrbahn fester Breite:
   U quer (Metermass ab Fahrbahnmitte), V laengs, periodisch ueber
   tileLenM. Spurlaeufe (Radspuren) sitzen auf den Spurmitten der
   jeweiligen Breite, die Raender laufen in Kies/Splitt aus. */
export function generateRoadCross(opts = {}) {
  const seed = (opts.seed === undefined ? 325001 : opts.seed) | 0;
  const widthM = Math.max(3, opts.widthM || 8);
  const tileLenM = opts.tileLenM || CROSS_TILE_LEN_M;
  const pxPerM = opts.pxPerM || PX_PER_M;
  const W = Math.max(64, Math.round(widthM * pxPerM));
  const H = Math.max(64, Math.round(tileLenM * pxPerM));
  const rnd = mulberry32(seed);

  const laneCentreM = widthM >= 12 ? 1.9 : Math.max(1.0, widthM * 0.24);
  const trackOffsetM = 0.78;
  const shoulderStartM = widthM >= 12 ? 3.8 : widthM / 2;

  const coarse = makeLayer(Math.max(4, Math.round(widthM / 1.4)), Math.max(4, Math.round(tileLenM / 1.4)), seed ^ 0x11);
  const medium = makeLayer(Math.max(8, Math.round(widthM / 0.35)), Math.max(8, Math.round(tileLenM / 0.35)), seed ^ 0x22);
  const streak = makeLayer(Math.max(8, Math.round(widthM / 0.8)), Math.max(8, Math.round(tileLenM / 3.2)), seed ^ 0x44);
  const gravelN = makeLayer(Math.max(8, Math.round(widthM / 0.5)), Math.max(8, Math.round(tileLenM / 0.5)), seed ^ 0x55);
  const warm = makeLayer(4, 4, seed ^ 0x33);

  const patches = [];
  for (let i = 0; i < 2; i++) {
    let cxM = (rnd() - 0.5) * widthM * 0.45;
    let cyM = rnd() * tileLenM;
    for (let tries = 0; tries < 8 && patches.length; tries++) {
      const ok = patches.every((p) => Math.abs(wrapDelta(cyM - p.cyM, tileLenM)) > 3.2);
      if (ok) break;
      cxM = (rnd() - 0.5) * widthM * 0.45;
      cyM = rnd() * tileLenM;
    }
    patches.push({
      cxM,
      cyM,
      hwM: 0.9 + rnd() * 1.3,
      hhM: 0.8 + rnd() * 1.4,
      rM: 0.3 + rnd() * 0.3
    });
  }
  const crackMask = new Float32Array(W * H);
  {
    const pts = randomWalk(rnd, rnd() * W, rnd() * H, 30, W / 38);
    stampCracks(crackMask, W, H, pts, 1.15, false, true);
  }
  const sealX0 = (rnd() - 0.5) * widthM * 0.5;
  const sealPh1 = rnd() * Math.PI * 2;
  const sealPh2 = rnd() * Math.PI * 2;

  const color = new Uint8ClampedArray(W * H * 4);
  const roughness = new Uint8ClampedArray(W * H * 4);
  const halfM = widthM / 2;
  for (let py = 0; py < H; py++) {
    const yM = ((py + 0.5) / H) * tileLenM;
    const v = (py + 0.5) / H;
    for (let px = 0; px < W; px++) {
      const xM = ((px + 0.5) / W) * widthM - halfM;
      const u = (px + 0.5) / W;
      const idx = py * W + px;
      const co = sampleLayer(coarse, u, v);
      const me = sampleLayer(medium, u, v);
      const st = sampleLayer(streak, u, v);
      const wa = sampleLayer(warm, u, v);
      const fine = hash01(px, py % H, seed ^ 0x51);
      const fleck = hash01(px >> 1, (py >> 1) % (H >> 1), seed ^ 0x62);

      const ax = Math.abs(xM);
      const trackA = gauss(ax - (laneCentreM - trackOffsetM), 0.34);
      const trackB = gauss(ax - (laneCentreM + trackOffsetM), 0.34);
      const track = Math.min(1, (trackA + trackB) * (0.62 + 0.55 * st));
      const oil = gauss(ax - laneCentreM, 0.3);
      const shoulder = smoothstep(shoulderStartM, shoulderStartM + 0.7, ax) * (1 - smoothstep(halfM - 0.55, halfM, ax));
      const edgeDist = halfM - ax;
      const damp = gauss(edgeDist - 0.24, 0.13);
      const fade = smoothstep(0.62, 0.02, edgeDist);
      const gravelMask = Math.max(
        clamp01(fade * (0.28 + 1.1 * sampleLayer(gravelN, u, v))),
        smoothstep(0.1, 0.0, edgeDist) * 0.85
      );

      let patchStr = 0;
      let seamStr = 0;
      for (const p of patches) {
        const dx = xM - p.cxM;
        const dy = wrapDelta(yM - p.cyM, tileLenM);
        const d = roundedRectSdf(dx, dy, p.hwM, p.hhM, p.rM) + (me - 0.5) * 0.24;
        patchStr = Math.max(patchStr, smoothstep(0.22, -0.22, d));
        seamStr = Math.max(seamStr, gauss(d, 0.025) * (1 - smoothstep(0, 0.06, -d)) * (0.4 + 0.6 * st));
      }
      const sealX = sealX0 + 0.17 * Math.sin((2 * Math.PI * 2 * yM) / tileLenM + sealPh1)
        + 0.09 * Math.sin((2 * Math.PI * 5 * yM) / tileLenM + sealPh2)
        + 0.045 * Math.sin((2 * Math.PI * 13 * yM) / tileLenM + sealPh1 * 2.7);
      const seal = gauss(xM - sealX, 0.022) * (0.45 + 0.55 * st);

      let lum = 69 + (co - 0.5) * 30 + (me - 0.5) * 20 + (fine - 0.5) * 13;
      if (fleck > 0.97) lum += 15;
      else if (fleck < 0.03) lum -= 11;
      lum += shoulder * (5 + (me - 0.5) * 10);
      lum *= 1 - 0.24 * track - 0.06 * oil - 0.14 * patchStr - 0.15 * seamStr
        - 0.2 * seal - 0.4 * crackMask[idx] - 0.22 * damp;
      lum += patchStr * (me - 0.5) * 16;
      const gravelLum = 112 + (sampleLayer(gravelN, u, v) - 0.5) * 34 + (fine - 0.5) * 16;
      const warmAmt = (wa - 0.5) * 7;
      const rA = lum * 0.98 + warmAmt;
      const gA = lum;
      const bA = lum * 1.07 - warmAmt * 0.7 + patchStr * 1;
      const rG = gravelLum * 1.08;
      const gG = gravelLum * 0.99;
      const bG = gravelLum * 0.82;
      const o = idx * 4;
      color[o] = rA + (rG - rA) * gravelMask;
      color[o + 1] = gA + (gG - gA) * gravelMask;
      color[o + 2] = bA + (bG - bA) * gravelMask;
      color[o + 3] = 255;

      let rgh = 242 - (co - 0.5) * 14 - track * 40 - oil * 16 - patchStr * 24 - seal * 18 + gravelMask * 14 + shoulder * 6;
      rgh = Math.max(188, Math.min(254, rgh));
      roughness[o] = rgh;
      roughness[o + 1] = rgh;
      roughness[o + 2] = rgh;
      roughness[o + 3] = 255;
    }
  }
  return {
    width: W,
    height: H,
    color,
    roughness,
    seed,
    widthM,
    tileLenM,
    pxPerM,
    laneCentreM,
    trackOffsetM,
    patches: patches.map((p) => ({ cxM: p.cxM, cyM: p.cyM, hwM: p.hwM, hhM: p.hhM }))
  };
}

/* ---- UV-Helfer (arbeiten auf dem uv-Attribut einer Geometrie) ---- */

function uvAttr(geometry) {
  const attr = geometry && geometry.attributes && geometry.attributes.uv;
  if (!attr) throw new Error('asphalt-surface: Geometrie ohne uv-Attribut');
  return attr;
}

export function applyFillUVs(geometry, widthM, depthM, tileM) {
  const tile = tileM || FILL_TILE_M;
  const attr = uvAttr(geometry);
  const su = widthM / tile;
  const sv = depthM / tile;
  for (let i = 0; i < attr.count; i++) {
    attr.setXY(i, attr.getX(i) * su, attr.getY(i) * sv);
  }
  attr.needsUpdate = true;
  return geometry;
}

/* Querschnitt: Geometrie-U (0..1) ist die Fahrbahnbreite und bleibt;
   die Laengsachse wird auf tileLenM-Kacheln gestreckt.
   alongAxis 'v': Laenge laeuft entlang Geometrie-V (uv unvertauscht).
   alongAxis 'u': Laenge laeuft entlang Geometrie-U, Breite entlang V;
   dann werden U/V getauscht (neues U = altes V = Breite). */
export function applyCrossUVs(geometry, alongM, tileLenM, alongAxis) {
  const tile = tileLenM || CROSS_TILE_LEN_M;
  const attr = uvAttr(geometry);
  const reps = Math.max(0.0001, alongM / tile);
  for (let i = 0; i < attr.count; i++) {
    const u = attr.getX(i);
    const v = attr.getY(i);
    if (alongAxis === 'u') attr.setXY(i, v, u * reps);
    else attr.setXY(i, u, v * reps);
  }
  attr.needsUpdate = true;
  return geometry;
}

/* Obere Flaeche (+Y-Normale) einer Box auf Meterdichte skalieren;
   die uebrigen Flaechen bleiben unveraendert. */
export function applyBoxTopUVs(geometry, widthM, depthM, tileM) {
  const tile = tileM || FILL_TILE_M;
  const attr = uvAttr(geometry);
  const nrm = geometry.attributes.normal;
  if (!nrm) throw new Error('asphalt-surface: Geometrie ohne Normalen');
  const su = widthM / tile;
  const sv = depthM / tile;
  for (let i = 0; i < attr.count; i++) {
    if (nrm.getY(i) > 0.9) attr.setXY(i, attr.getX(i) * su, attr.getY(i) * sv);
  }
  attr.needsUpdate = true;
  return geometry;
}

export function applyPlanarUVs(geometry, scale) {
  const attr = uvAttr(geometry);
  for (let i = 0; i < attr.count; i++) {
    attr.setXY(i, attr.getX(i) * scale, attr.getY(i) * scale);
  }
  attr.needsUpdate = true;
  return geometry;
}

/* ---- THREE-Adapter (Browser): Canvas-Texturen + Materialien ---- */

const surfaceSets = new WeakMap();

function canvasTexture(THREE, doc, data, w, h, srgb) {
  const canvas = doc.createElement('canvas');
  canvas.width = w;
  canvas.height = h;
  const ctx = canvas.getContext('2d');
  const img = new ImageData(Uint8ClampedArray.from(data), w, h);
  ctx.putImageData(img, 0, 0);
  const tex = new THREE.CanvasTexture(canvas);
  tex.wrapS = THREE.RepeatWrapping;
  tex.wrapT = THREE.RepeatWrapping;
  tex.anisotropy = 8;
  if (srgb) tex.colorSpace = THREE.SRGBColorSpace;
  return tex;
}

export function createAsphaltSurfaceSet(THREE, doc) {
  if (!THREE || !doc || !doc.createElement) {
    throw new Error('asphalt-surface: THREE und document erforderlich');
  }
  const cached = surfaceSets.get(THREE);
  if (cached) return cached;

  const fillGen = generateFillAsphalt({ seed: 325002 });
  const fillMap = canvasTexture(THREE, doc, fillGen.color, fillGen.width, fillGen.height, true);
  const fillRough = canvasTexture(THREE, doc, fillGen.roughness, fillGen.width, fillGen.height, false);
  let fillMat = null;
  const crossCache = new Map();

  const set = {
    fillGen,
    fillTextures: { map: fillMap, roughnessMap: fillRough, bumpMap: fillRough },
    fillMaterial() {
      if (!fillMat) {
        fillMat = new THREE.MeshStandardMaterial({
          map: fillMap, roughnessMap: fillRough, bumpMap: fillRough,
          bumpScale: 0.18, roughness: 1.0, metalness: 0.0
        });
      }
      return fillMat;
    },
    crossTextures(widthM) {
      const key = Math.round(widthM * 2) / 2;
      let entry = crossCache.get(key);
      if (!entry) {
        const seed = (325001 + Math.round(key * 10) * 7919) | 0;
        const gen = generateRoadCross({ seed, widthM: key });
        const map = canvasTexture(THREE, doc, gen.color, gen.width, gen.height, true);
        const rough = canvasTexture(THREE, doc, gen.roughness, gen.width, gen.height, false);
        entry = { gen, map, roughnessMap: rough, bumpMap: rough, material: null };
        crossCache.set(key, entry);
      }
      return entry;
    },
    crossMaterial(widthM) {
      const entry = this.crossTextures(widthM);
      if (!entry.material) {
        entry.material = new THREE.MeshStandardMaterial({
          map: entry.map, roughnessMap: entry.roughnessMap, bumpMap: entry.bumpMap,
          bumpScale: 0.18, roughness: 1.0, metalness: 0.0
        });
      }
      return entry.material;
    }
  };
  surfaceSets.set(THREE, set);
  return set;
}


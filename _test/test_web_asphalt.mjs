import { existsSync } from 'node:fs';
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
const appRoot = resolve(dirname(fileURLToPath(import.meta.url)), '..');
import {
  generateFillAsphalt, generateRoadCross,
  applyFillUVs, applyCrossUVs, applyBoxTopUVs, applyPlanarUVs,
  PX_PER_M, FILL_TILE_M, CROSS_TILE_LEN_M
} from '../src/asphalt-surface.js';
export function sampleBilinear(data, W, H, fx, fy, wrapY) {
  let x0 = Math.floor(fx);
  let y0 = Math.floor(fy);
  const tx = fx - x0;
  const ty = fy - y0;
  const x1 = x0 + 1;
  let y1 = y0 + 1;
  if (wrapY) {
    y0 = ((y0 % H) + H) % H;
    y1 = ((y1 % H) + H) % H;
  } else {
    y0 = Math.max(0, Math.min(H - 1, y0));
    y1 = Math.max(0, Math.min(H - 1, y1));
  }
  const cx0 = Math.max(0, Math.min(W - 1, x0));
  const cx1 = Math.max(0, Math.min(W - 1, x1));
  const at = (xx, yy) => {
    const o = (yy * W + xx) * 4;
    return [data[o], data[o + 1], data[o + 2]];
  };
  const a = at(cx0, y0);
  const b = at(cx1, y0);
  const c = at(cx0, y1);
  const d = at(cx1, y1);
  return [
    a[0] + (b[0] - a[0]) * tx + (c[0] - a[0]) * ty + (a[0] - b[0] - c[0] + d[0]) * tx * ty,
    a[1] + (b[1] - a[1]) * tx + (c[1] - a[1]) * ty + (a[1] - b[1] - c[1] + d[1]) * tx * ty,
    a[2] + (b[2] - a[2]) * tx + (c[2] - a[2]) * ty + (a[2] - b[2] - c[2] + d[2]) * tx * ty
  ];
}

export function sampleCross(tex, xM, yM, channel) {
  const fx = ((xM + tex.widthM / 2) / tex.widthM) * tex.width - 0.5;
  const fy = (yM / tex.tileLenM) * tex.height - 0.5;
  return sampleBilinear(channel === 'roughness' ? tex.roughness : tex.color, tex.width, tex.height, fx, fy, true);
}

function pix(data, W, x, y) {
  const o = (y * W + x) * 4;
  return [data[o], data[o + 1], data[o + 2]];
}
function lum(c) { return (c[0] + c[1] + c[2]) / 3; }
function hashOf(buf) { return createHash('sha256').update(buf).digest('hex'); }

test('Generator ist seed-deterministisch und seed-abhaengig', () => {
  const a = generateFillAsphalt({ seed: 777 });
  const b = generateFillAsphalt({ seed: 777 });
  const c = generateFillAsphalt({ seed: 778 });
  assert.equal(hashOf(a.color), hashOf(b.color));
  assert.equal(hashOf(a.roughness), hashOf(b.roughness));
  assert.notEqual(hashOf(a.color), hashOf(c.color));
  assert.equal(a.width, FILL_TILE_M * PX_PER_M);
  assert.equal(a.height, FILL_TILE_M * PX_PER_M);
  for (let i = 3; i < a.color.length; i += 4) assert.equal(a.color[i], 255);
  const x1 = generateRoadCross({ seed: 99, widthM: 8 });
  const x2 = generateRoadCross({ seed: 99, widthM: 8 });
  assert.equal(hashOf(x1.color), hashOf(x2.color));
  assert.equal(x1.width, 8 * PX_PER_M);
  assert.equal(x1.height, CROSS_TILE_LEN_M * PX_PER_M);
});

test('Meterdichte der Texturen ist konstant 64 px/m', () => {
  for (const wdt of [15, 13, 9, 8, 7, 5]) {
    const g = generateRoadCross({ seed: 5, widthM: wdt });
    assert.ok(Math.abs(g.width / g.widthM - PX_PER_M) < 0.6, `Breite ${wdt}`);
    assert.ok(Math.abs(g.height / g.tileLenM - PX_PER_M) < 0.6, `Laenge ${wdt}`);
  }
  const f = generateFillAsphalt({ seed: 5 });
  assert.ok(Math.abs(f.width / f.tileM - PX_PER_M) < 0.6);
});

test('Fuell-Textur kachelt ohne sichtbare Naht (beide Achsen)', () => {
  const g = generateFillAsphalt({ seed: 325002 });
  const W = g.width;
  const H = g.height;
  let seamDX = 0;
  let seamDY = 0;
  let inDX = 0;
  let inDY = 0;
  let n = 0;
  for (let y = 20; y < H - 20; y += 7) {
    seamDX += Math.abs(lum(pix(g.color, W, 0, y)) - lum(pix(g.color, W, W - 1, y)));
    inDX += Math.abs(lum(pix(g.color, W, 200, y)) - lum(pix(g.color, W, 199, y)));
    n++;
  }
  for (let x = 20; x < W - 20; x += 7) {
    seamDY += Math.abs(lum(pix(g.color, W, x, 0)) - lum(pix(g.color, W, x, H - 1)));
    inDY += Math.abs(lum(pix(g.color, W, x, 200)) - lum(pix(g.color, W, x, 199)));
    n++;
  }
  const ratioX = (seamDX / n) / Math.max(0.001, inDX / n);
  const ratioY = (seamDY / n) / Math.max(0.001, inDY / n);
  assert.ok(ratioX < 1.7, `X-Naht ${ratioX.toFixed(2)}`);
  assert.ok(ratioY < 1.7, `Y-Naht ${ratioY.toFixed(2)}`);
});

test('Querschnitt kachelt laengs ohne Naht', () => {
  const g = generateRoadCross({ seed: 4242, widthM: 8 });
  const W = g.width;
  const H = g.height;
  let seam = 0;
  let inner = 0;
  let n = 0;
  for (let x = 10; x < W - 10; x += 5) {
    seam += Math.abs(lum(pix(g.color, W, x, 0)) - lum(pix(g.color, W, x, H - 1)));
    inner += Math.abs(lum(pix(g.color, W, x, 320)) - lum(pix(g.color, W, x, 319)));
    n++;
  }
  const ratio = (seam / n) / Math.max(0.001, inner / n);
  assert.ok(ratio < 1.7, `V-Naht ${ratio.toFixed(2)}`);
});

test('Radspuren sind dunkler und glatter als die Spurmitte', () => {
  for (const wdt of [15, 8, 7]) {
    const g = generateRoadCross({ seed: 1000 + wdt, widthM: wdt });
    let track = 0;
    let between = 0;
    let trackR = 0;
    let betweenR = 0;
    let n = 0;
    for (let yM = 0.4; yM < g.tileLenM; yM += 0.31) {
      for (const sgn of [1, -1]) {
        track += lum(sampleCross(g, sgn * (g.laneCentreM + g.trackOffsetM), yM, 'color'));
        between += lum(sampleCross(g, sgn * g.laneCentreM, yM, 'color'));
        trackR += sampleCross(g, sgn * (g.laneCentreM + g.trackOffsetM), yM, 'roughness')[0];
        betweenR += sampleCross(g, sgn * g.laneCentreM, yM, 'roughness')[0];
        n++;
      }
    }
    assert.ok(track / n < between / n - 1.5, `Breite ${wdt}: Spur ${(track / n).toFixed(1)} vs Mitte ${(between / n).toFixed(1)}`);
    assert.ok(trackR / n < betweenR / n - 4, `Breite ${wdt}: Rauheit Spur ${(trackR / n).toFixed(0)} vs Mitte ${(betweenR / n).toFixed(0)}`);
  }
});

test('Raender laufen in Kies aus (heller, naeher am Kiesfarbton)', () => {
  const g = generateRoadCross({ seed: 2024, widthM: 8 });
  const gravel = [121, 111, 92];
  const dist = (c) => Math.hypot(c[0] - gravel[0], c[1] - gravel[1], c[2] - gravel[2]);
  let edgeD = 0;
  let insetD = 0;
  let edgeL = 0;
  let centreL = 0;
  let n = 0;
  for (let y = 8; y < g.height - 8; y += 11) {
    const e1 = pix(g.color, g.width, 1, y);
    const e2 = pix(g.color, g.width, g.width - 2, y);
    const i1 = pix(g.color, g.width, Math.round(g.width * 0.1), y);
    const c1 = pix(g.color, g.width, g.width >> 1, y);
    edgeD += (dist(e1) + dist(e2)) / 2;
    insetD += dist(i1);
    edgeL += (lum(e1) + lum(e2)) / 2;
    centreL += lum(c1);
    n++;
  }
  assert.ok(edgeD / n < (insetD / n) * 0.85, `Rand ${((edgeD / n)).toFixed(1)} vs 10% innen ${(insetD / n).toFixed(1)}`);
  assert.ok(edgeL / n > centreL / n + 4, `Rand heller: ${(edgeL / n).toFixed(1)} vs Mitte ${(centreL / n).toFixed(1)}`);
});

test('Flicken sind vorhanden und lokal dunkler', () => {
  const g = generateFillAsphalt({ seed: 325002 });
  assert.ok(g.patches.length >= 2);
  const pxM = PX_PER_M;
  for (const p of g.patches) {
    let inside = 0;
    let outside = 0;
    let ni = 0;
    let no = 0;
    for (let a = -0.7; a <= 0.7; a += 0.35) {
      for (let b = -0.7; b <= 0.7; b += 0.35) {
        const x = Math.round(p.cxM * pxM + a * p.hwM * pxM) % g.width;
        const y = Math.round(p.cyM * pxM + b * p.hhM * pxM) % g.height;
        const xx = ((x % g.width) + g.width) % g.width;
        const yy = ((y % g.height) + g.height) % g.height;
        inside += lum(pix(g.color, g.width, xx, yy));
        ni++;
      }
    }
    for (const sgn of [-1, 1]) {
      for (const f of [1.35, 1.8]) {
        const ox = Math.round(p.cxM * pxM + sgn * f * (p.hwM + 0.3) * pxM);
        const oy = Math.round(p.cyM * pxM);
        const xx = ((ox % g.width) + g.width) % g.width;
        const yy = ((oy % g.height) + g.height) % g.height;
        outside += lum(pix(g.color, g.width, xx, yy));
        no++;
        const ox2 = Math.round(p.cxM * pxM);
        const oy2 = Math.round(p.cyM * pxM + sgn * f * (p.hhM + 0.3) * pxM);
        const xx2 = ((ox2 % g.width) + g.width) % g.width;
        const yy2 = ((oy2 % g.height) + g.height) % g.height;
        outside += lum(pix(g.color, g.width, xx2, yy2));
        no++;
      }
    }
    assert.ok(inside / ni < outside / no - 0.8, `Flicken ${p.cxM.toFixed(1)}/${p.cyM.toFixed(1)}: innen ${(inside / ni).toFixed(1)} vs aussen ${(outside / no).toFixed(1)}`);
  }
  const cross = generateRoadCross({ seed: 3141, widthM: 8 });
  assert.ok(cross.patches.length >= 2);
});

test('Keine gemalte Mittellinie in der Querschnitt-Textur', () => {
  for (const wdt of [15, 8, 5]) {
    const g = generateRoadCross({ seed: 600 + wdt, widthM: wdt });
    let white = 0;
    let centreSum = 0;
    let centreN = 0;
    const cx = g.width >> 1;
    for (let y = 0; y < g.height; y += 3) {
      centreSum += lum(pix(g.color, g.width, cx, y));
      centreN++;
      for (let x = 0; x < g.width; x += 3) {
        const c = pix(g.color, g.width, x, y);
        if (c[0] > 195 && c[1] > 195 && c[2] > 185) white++;
      }
    }
    const total = Math.ceil(g.width / 3) * Math.ceil(g.height / 3);
    assert.ok(white / total < 0.002, `Breite ${wdt}: Weissanteil ${(100 * white / total).toFixed(3)}%`);
    assert.ok(centreSum / centreN < 125, `Breite ${wdt}: Mitte ${(centreSum / centreN).toFixed(1)} zu hell`);
  }
});

test('UV-Helfer stellen Meterdichte und Achsen korrekt ein', async () => {
  assert.ok(existsSync(appRoot), 'App-Wurzel fehlt: ' + appRoot);
  const THREE = await import(pathToFileURL(join(appRoot, 'vendor', 'three.module.min.js')).href);
  const span = (geo) => {
    const uv = geo.attributes.uv;
    let umin = 1e9;
    let umax = -1e9;
    let vmin = 1e9;
    let vmax = -1e9;
    for (let i = 0; i < uv.count; i++) {
      umin = Math.min(umin, uv.getX(i));
      umax = Math.max(umax, uv.getX(i));
      vmin = Math.min(vmin, uv.getY(i));
      vmax = Math.max(vmax, uv.getY(i));
    }
    return [umax - umin, vmax - vmin];
  };
  const fill = applyFillUVs(new THREE.PlaneGeometry(20, 12), 20, 12, FILL_TILE_M);
  const [fu, fv] = span(fill);
  assert.ok(Math.abs(fu - 20 / FILL_TILE_M) < 1e-6);
  assert.ok(Math.abs(fv - 12 / FILL_TILE_M) < 1e-6);

  const crossV = applyCrossUVs(new THREE.PlaneGeometry(8, 1400), 1400, CROSS_TILE_LEN_M, 'v');
  const [cu, cv] = span(crossV);
  assert.ok(Math.abs(cu - 1) < 1e-6, 'Querschnitt U muss 0..1 bleiben');
  assert.ok(Math.abs(cv - 1400 / CROSS_TILE_LEN_M) < 1e-6);

  const crossU = applyCrossUVs(new THREE.PlaneGeometry(76, 5), 76, CROSS_TILE_LEN_M, 'u');
  const [du, dv] = span(crossU);
  assert.ok(Math.abs(du - 1) < 1e-6, 'Getauscht: U = Breite 0..1');
  assert.ok(Math.abs(dv - 76 / CROSS_TILE_LEN_M) < 1e-6, 'Getauscht: V = Laenge/Kachel');

  const box = applyBoxTopUVs(new THREE.BoxGeometry(15, 0.35, 32), 15, 32, FILL_TILE_M);
  const uv = box.attributes.uv;
  const nrm = box.attributes.normal;
  let topScaled = 0;
  let sideTouched = 0;
  for (let i = 0; i < uv.count; i++) {
    if (nrm.getY(i) > 0.9) {
      if (Math.abs(uv.getX(i)) > 1.01 || Math.abs(uv.getY(i)) > 1.01) topScaled++;
    } else if (Math.abs(uv.getX(i)) > 1.01 || Math.abs(uv.getY(i)) > 1.01) {
      sideTouched++;
    }
  }
  assert.ok(topScaled >= 2, 'Obenflaeche skaliert');
  assert.equal(sideTouched, 0, 'Seiten unveraendert');

  const ring = applyPlanarUVs(new THREE.RingGeometry(9.5, 17, 12), 34 / FILL_TILE_M);
  const [ru, rv] = span(ring);
  assert.ok(Math.abs(ru - 34 / FILL_TILE_M) < 0.01);
  assert.ok(Math.abs(rv - 34 / FILL_TILE_M) < 0.01);
});


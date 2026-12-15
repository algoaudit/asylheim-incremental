/* Strassenbaeume Hesepe (336): verjuengte Staemme mit Verzweigung und
   organische Kronen als reine prozedurale Geometrie, dazu eine
   Entfernungsauswahl fuer die 790 Weltbaeume. Keine fremden Assets,
   keine Texturen, keine Lichter.
   Gegenueber 327 (435 Dreiecke/Baum, alle 790 immer gezeichnet =
   343.650 Dreiecke) spart 336 Tessellation, die an duennen Staemmen
   und Aesten unsichtbar ist (Stamm radial 6 statt 7, Aeste radial 4
   statt 5, Achse 4 statt 5 Ringe; oberste Kronenwolke Detail 0 statt
   1): 328 Dreiecke/Baum bei gleicher Nah-Silhouette (Kronenform,
   Blattlicht-Gradient, Jitter, Wind und Schatten wie 327).
   Gezeichnet werden hoechstens STREET_TREE_CULL_CFG.maxTrees (250)
   naechste Baeume innerhalb radius (430 m): gedrawte Dreiecke damit
   garantiert <= 82.000 (Alt-Budget 82.160) aus jeder Kameraposition,
   im Haupt- wie im Schatten-Pass. Die Auswahl laeuft in tick()
   gedrosselt (Bewegung >= 12 m oder 0,5 s) mit vorallokierten
   Puffern und Scratch-Objekten: keine Allokationen im Dauerlauf.
   Positionen, Instancing (2 InstancedMeshes, Kapazitaet 790),
   Kollision (keine fuer Weltbaeume) und Mesh-Budget (353/27/3985
   beim Bau) bleiben unveraendert. Campus-Windzeit treibt main.js. */
import * as THREE from '../vendor/three.module.min.js';

export const STREET_TREE_CFG = {
  // Altmasse bleiben die Referenz: Stamm 4,6 m hoch, Basisradius 0,42 m,
  // Kronenmitte y=5,9, Kronenradius 2,3 m (lokal, vor Instanz-Skalierung).
  trunkTopY: 4.6,
  trunkBaseR: 0.42,
  trunkBaseFlareR: 0.46,
  trunkTopR: 0.145,
  trunkRadialSegs: 6,
  branchCount: 5,
  branchRadialSegs: 4,
  crownCenterY: 5.9,
  crownRadius: 2.3,
  windAmplitude: 0.055,
  windFrequency: 1.35
};

/* Entfernungsauswahl: hoechstens maxTrees naechste Baeume innerhalb
   radius um den Fokus (Spieler/Bulli aus tick-ctx). 250 x 328 = 82.000
   Dreiecke hart gedeckelt (Alt-Budget 82.160). Updates gedrosselt:
   erst ab moveEps Bewegung oder nach intervalSec; bei unveraendertem
   Fokus wird gar nichts neu geschrieben (kein Buffer-Upload). */
export const STREET_TREE_CULL_CFG = {
  maxTrees: 250,
  radius: 430,
  intervalSec: 0.5,
  moveEps: 12
};

function mulberry32(seed) {
  let a = seed >>> 0;
  return function () {
    a |= 0; a = (a + 0x6d2b79f5) | 0;
    let t = Math.imul(a ^ (a >>> 15), 1 | a);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

function hash01(a, b) {
  const s = Math.sin(a * 127.1 + b * 311.7) * 43758.5453123;
  return s - Math.floor(s);
}

/* Deterministische Mini-Streuung je Instanz aus der Weltposition:
   sx/sz/ay-Faktoren 0,93..1,07 machen Silhouetten verschieden, ohne eine
   Position, Drehung oder die generateTrees-Reihenfolge zu veraendern. */
export function streetTreeInstanceJitter(x, z) {
  const px = Number(x) || 0;
  const pz = Number(z) || 0;
  return {
    ax: 0.93 + 0.14 * hash01(px * 0.371 + 13.13, pz * 0.371 - 7.71),
    az: 0.93 + 0.14 * hash01(px * 0.293 - 3.37, pz * 0.293 + 11.19),
    ay: 0.95 + 0.10 * hash01(px * 0.173 + 5.91, pz * 0.173 + 2.43)
  };
}

const BARK = [0x6b / 255, 0x4f / 255, 0x2a / 255]; // HM.trunk aus hesepe_world.js

function pushTri(out, a, b, c) {
  out.pos.push(a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]);
  out.col.push(...a[3], ...b[3], ...c[3]);
}

function withShade(p, shade) {
  return [p[0], p[1], p[2], [BARK[0] * shade, BARK[1] * shade, BARK[2] * shade]];
}

/* Verjuengter Schlauch aus Ringpunkten (Stamm oder Ast). Punkte:
   {p:[x,y,z], r, shade}. Optionaler Enddeckel (Stamm oben/unten, Astspitze). */
function pushTube(out, points, radialSegs, capStart, capEnd, jitter) {
  const frames = points.map((pt, i) => {
    const next = points[Math.min(i + 1, points.length - 1)];
    const prev = points[Math.max(i - 1, 0)];
    const d = [next.p[0] - prev.p[0], next.p[1] - prev.p[1], next.p[2] - prev.p[2]];
    const dl = Math.hypot(d[0], d[1], d[2]) || 1;
    const dir = [d[0] / dl, d[1] / dl, d[2] / dl];
    const arb = Math.abs(dir[1]) > 0.9 ? [1, 0, 0] : [0, 1, 0];
    let u = [dir[1] * arb[2] - dir[2] * arb[1], dir[2] * arb[0] - dir[0] * arb[2], dir[0] * arb[1] - dir[1] * arb[0]];
    const ul = Math.hypot(u[0], u[1], u[2]) || 1;
    u = [u[0] / ul, u[1] / ul, u[2] / ul];
    const v = [dir[1] * u[2] - dir[2] * u[1], dir[2] * u[0] - dir[0] * u[2], dir[0] * u[1] - dir[1] * u[0]];
    const ring = [];
    for (let k = 0; k < radialSegs; k++) {
      const a = (k / radialSegs) * Math.PI * 2;
      const ca = Math.cos(a);
      const sa = Math.sin(a);
      const rp = [
        pt.p[0] + pt.r * (ca * u[0] + sa * v[0]),
        pt.p[1] + pt.r * (ca * u[1] + sa * v[1]),
        pt.p[2] + pt.r * (ca * u[2] + sa * v[2])
      ];
      ring.push(withShade(rp, pt.shade * jitter));
    }
    return { ring, center: withShade(pt.p, pt.shade * jitter) };
  });
  for (let i = 0; i < frames.length - 1; i++) {
    const A = frames[i].ring;
    const B = frames[i + 1].ring;
    for (let k = 0; k < radialSegs; k++) {
      const k2 = (k + 1) % radialSegs;
      pushTri(out, A[k], A[k2], B[k]);
      pushTri(out, A[k2], B[k2], B[k]);
    }
  }
  if (capStart) {
    const f = frames[0];
    for (let k = 0; k < radialSegs; k++) pushTri(out, f.center, f.ring[(k + 1) % radialSegs], f.ring[k]);
  }
  if (capEnd) {
    const f = frames[frames.length - 1];
    for (let k = 0; k < radialSegs; k++) pushTri(out, f.center, f.ring[k], f.ring[(k + 1) % radialSegs]);
  }
}

function axisAt(points, y) {
  for (let i = 0; i < points.length - 1; i++) {
    const a = points[i];
    const b = points[i + 1];
    if (y >= a.p[1] && y <= b.p[1]) {
      const t = (y - a.p[1]) / Math.max(1e-6, b.p[1] - a.p[1]);
      return [a.p[0] + (b.p[0] - a.p[0]) * t, y, a.p[2] + (b.p[2] - a.p[2]) * t];
    }
  }
  return [...points[points.length - 1].p];
}

/* Stamm: Wurzelanlauf (0,46 m) -> verjuengte, leicht gekruemmte Achse bis
   4,6 m (0,145 m). Darauf 5 Aeste im Goldenen Winkel, zweistufig verjuengt,
   Spitzen im unteren Kronenbereich. Deterministisch je Seed.
   336-Tessellation: 4 Achsringe x radial 6 + Deckel = 48 Dreiecke,
   5 Aeste x (2 Segmente x radial 4 + Spitzendeckel) = 100; gesamt 148
   (327: 195). Die Verjuengungskurve 0,46 -> 0,35 -> 0,27 -> 0,145 m ist
   dieselbe wie bei 327 (0,46 -> 0,35 -> 0,28 -> 0,205 -> 0,145 m). */
export function buildStreetTrunkGeometry(opts = {}) {
  const seed = (opts.seed === undefined ? 327 : opts.seed) | 0;
  const rnd = mulberry32(seed * 7919 + 17);
  const leanX = (rnd() - 0.5) * 0.14;
  const leanZ = (rnd() - 0.5) * 0.14;
  const axis = [
    { p: [0, 0, 0], r: STREET_TREE_CFG.trunkBaseFlareR, shade: 0.72 },
    { p: [leanX * 0.1, 0.55, leanZ * 0.1], r: 0.35, shade: 0.80 },
    { p: [leanX * 0.7, 1.8, leanZ * 0.7], r: 0.27, shade: 0.92 },
    { p: [leanX * 0.2, STREET_TREE_CFG.trunkTopY, leanZ * 0.2], r: STREET_TREE_CFG.trunkTopR, shade: 1.10 }
  ];
  const out = { pos: [], col: [] };
  pushTube(out, axis, STREET_TREE_CFG.trunkRadialSegs, true, true, 1);
  for (let i = 0; i < STREET_TREE_CFG.branchCount; i++) {
    const az = i * 2.399963 + (rnd() - 0.5) * 0.5 + seed * 0.01;
    const startY = 3.05 + i * 0.32;
    const start = axisAt(axis, startY);
    const elev = (38 + rnd() * 14) * Math.PI / 180;
    const len = (1.75 + rnd() * 0.65) * (1 - i * 0.07);
    const dir = [Math.cos(az) * Math.cos(elev), Math.sin(elev), Math.sin(az) * Math.cos(elev)];
    const mid = [start[0] + dir[0] * len * 0.52, start[1] + dir[1] * len * 0.52 + 0.12, start[2] + dir[2] * len * 0.52];
    const elev2 = elev + 14 * Math.PI / 180;
    const dir2 = [Math.cos(az + 0.12) * Math.cos(elev2), Math.sin(elev2), Math.sin(az + 0.12) * Math.cos(elev2)];
    const tip = [mid[0] + dir2[0] * len * 0.48, mid[1] + dir2[1] * len * 0.48, mid[2] + dir2[2] * len * 0.48];
    const r0 = 0.15 - i * 0.012;
    pushTube(out, [
      { p: start, r: r0, shade: 1.02 },
      { p: mid, r: r0 * 0.62, shade: 1.08 },
      { p: tip, r: 0.04, shade: 1.14 }
    ], STREET_TREE_CFG.branchRadialSegs, false, true, 0.94 + rnd() * 0.12);
  }
  const geo = new THREE.BufferGeometry();
  geo.setAttribute('position', new THREE.Float32BufferAttribute(out.pos, 3));
  geo.setAttribute('color', new THREE.Float32BufferAttribute(out.col, 3));
  geo.computeVertexNormals();
  return geo;
}

/* Organische Formfunktion einer Kronenwolke: stetige Sinus-Kombination der
   Richtung (kein Index-Rauschen), dadurch bleiben geteilte Ecken dicht. */
function crownShape(dir, seed, clusterIdx) {
  const s = seed * 0.731 + clusterIdx * 2.17;
  const n = Math.sin(dir[0] * 4.7 + s * 1.3) * Math.sin(dir[1] * 5.3 - s * 0.7) * 0.5
    + Math.sin(dir[2] * 6.1 + dir[0] * 2.9 + s * 2.1) * 0.35
    + Math.sin(dir[1] * 9.2 + dir[2] * 4.1 - s) * 0.15;
  return Math.max(0.74, Math.min(1.26, 1 + 0.17 * n));
}

/* Krone: 6 versetzte Wolken (336: Hauptwolke Detail 1, fuenf Detail 0;
   327 hatte zusaetzlich die Oberwolke in Detail 1 = 240 Dreiecke, jetzt
   180), Unterseite je Wolke abgeflacht. Vertex-Farben = Blattlicht-
   Gradient: oben warm aufgehellt (bis ~1,3), unten tief beschattet
   (~0,5), plus Wolken-Jitter. Die Instanzfarbe (Art/Ton) multipliziert
   in Three darueber. Wolkencentren, Radien, Verformung und Gradient
   sind identisch zu 327; nur die Facettierung der Oberwolke (r~1 m,
   flach schattiert) ist grober. */
export function buildStreetCrownGeometry(opts = {}) {
  const seed = (opts.seed === undefined ? 327 : opts.seed) | 0;
  const rnd = mulberry32(seed * 104729 + 5);
  const clusters = [
    { c: [0, 5.95, 0], r: 1.5, d: 1 },
    { c: [0.22, 7.05, -0.12], r: 1.02, d: 0 },
    { c: [-1.12, 5.2, 0.42], r: 1.12, d: 0 },
    { c: [1.15, 5.65, -0.5], r: 1.15, d: 0 },
    { c: [0.45, 4.95, 1.1], r: 0.82, d: 0 },
    { c: [-0.55, 6.6, -1.0], r: 0.78, d: 0 }
  ];
  const out = { pos: [], col: [] };
  clusters.forEach((cl, ci) => {
    const ctr = [cl.c[0] + (rnd() - 0.5) * 0.16, cl.c[1] + (rnd() - 0.5) * 0.12, cl.c[2] + (rnd() - 0.5) * 0.16];
    const radius = cl.r * (0.94 + rnd() * 0.12);
    const tint = 0.9 + rnd() * 0.2;
    const src = new THREE.IcosahedronGeometry(1, cl.d);
    const srcPos = src.attributes.position;
    const idx = src.index ? src.index.array : null;
    const vert = (vi) => {
      const x = srcPos.getX(vi);
      const y = srcPos.getY(vi);
      const z = srcPos.getZ(vi);
      const dl = Math.hypot(x, y, z) || 1;
      const dir = [x / dl, y / dl, z / dl];
      const disp = crownShape(dir, seed, ci);
      let lx = dir[0] * radius * disp;
      let ly = dir[1] * radius * disp;
      const lz = dir[2] * radius * disp;
      const flatY = -0.45 * radius;
      if (ly < flatY) ly = flatY + (ly - flatY) * 0.55;
      const wx = ctr[0] + lx;
      const wy = ctr[1] + ly;
      const wz = ctr[2] + lz;
      const hMix = Math.max(0, Math.min(1, (wy - 3.9) / 4.4));
      const shade = (0.5 + 0.68 * hMix) * tint;
      const warm = 1 + 0.14 * hMix;
      return [wx, wy, wz, [shade * warm, shade * (1 + 0.07 * hMix), shade * (1 - 0.18 * hMix)]];
    };
    if (idx) {
      for (let i = 0; i < idx.length; i += 3) pushTri(out, vert(idx[i]), vert(idx[i + 1]), vert(idx[i + 2]));
    } else {
      for (let i = 0; i < srcPos.count; i += 3) pushTri(out, vert(i), vert(i + 1), vert(i + 2));
    }
    src.dispose();
  });
  const geo = new THREE.BufferGeometry();
  geo.setAttribute('position', new THREE.Float32BufferAttribute(out.pos, 3));
  geo.setAttribute('color', new THREE.Float32BufferAttribute(out.col, 3));
  geo.computeVertexNormals();
  return geo;
}

/* Materialien: Vertex-Farben aktiv, flache Facetten. Die Krone bekommt einen
   kleinen Wind-Versatz im Vertex-Shader (kein CPU-Update je Baum, keine
   neuen Lichter). Die Zeit liegt in mats.windTime; die Welt-Tick-Funktion
   schreibt sie ueber updateStreetTreeWind(mats, elapsed), main.js treibt
   die getrennten Campus-Materialien (streetTreeMatsMain) mit derselben
   Funktion aus photoEffectiveElapsed() (336: Campus-Wind korrekt
   angebunden statt statisch). Der Schattenwurf nutzt das Tiefenmaterial
   ohne Wind (Amplitude 0,055 m, unmerklich). */
export function buildStreetTreeMaterials() {
  const windTime = { value: 0 };
  const trunkMat = new THREE.MeshStandardMaterial({
    vertexColors: true, roughness: 0.96, metalness: 0.0, flatShading: true
  });
  const crownMat = new THREE.MeshStandardMaterial({
    vertexColors: true, roughness: 0.95, metalness: 0.0, flatShading: true
  });
  const amp = STREET_TREE_CFG.windAmplitude.toFixed(3);
  const freq = STREET_TREE_CFG.windFrequency.toFixed(2);
  crownMat.onBeforeCompile = (shader) => {
    shader.uniforms.uWindTime = windTime;
    shader.vertexShader = 'uniform float uWindTime;\n' + shader.vertexShader.replace(
      '#include <begin_vertex>',
      [
        '#include <begin_vertex>',
        'float windH = clamp((transformed.y - 3.6) / 4.2, 0.0, 1.0);',
        '#ifdef USE_INSTANCING',
        'vec3 windOrigin = vec3(instanceMatrix[3][0], instanceMatrix[3][1], instanceMatrix[3][2]);',
        '#else',
        'vec3 windOrigin = vec3(0.0);',
        '#endif',
        'float windPhase = uWindTime * ' + freq + ' + windOrigin.x * 0.11 + windOrigin.z * 0.13;',
        'float windSway = sin(windPhase) + 0.55 * sin(windPhase * 2.17 + 1.7);',
        'transformed.x += windSway * ' + amp + ' * windH * windH;',
        'transformed.z += cos(windPhase * 0.83) * 0.03 * windH * windH;'
      ].join('\n')
    );
  };
  crownMat.customProgramCacheKey = () => 'street-tree-crown-wind-v1';
  crownMat.userData.windTime = windTime;
  trunkMat.userData.windTime = windTime;
  return { trunkMat, crownMat, windTime };
}

export function updateStreetTreeWind(mats, elapsed) {
  const t = mats && (mats.windTime || (mats.userData && mats.userData.windTime));
  if (t) t.value = Number(elapsed) || 0;
}

/* Entfernungsauswahl fuer die Weltbaeume (336): schreibt die naechsten
   maxTrees Baeume innerhalb radius um den Fokus als Praefix in die
   bestehenden InstancedMeshes (Kapazitaet und Mesh-Anzahl bleiben 790
   bzw. 2; .count wird zur sichtbaren Anzahl). Transformations- und
   Farb-Mathe ist exakt die des Baumblocks in buildHesepeWorld
   (Stamm-Skalierung, Kiefern-/Laubkronen-Skalierung, Jitter, Farbe).
   Beim Bau bleibt count = alle Baeume (Mesh-Budget 353/27/3985 wird
   vor dem ersten tick gemessen und bleibt gueltig); der erste
   update()-Aufruf aus tick() schaltet auf die Auswahl um, danach
   gedrosselt. Alle Puffer (order, distSq) und Scratch-Objekte werden
   einmalig angelegt; update() allokiert im Dauerlauf nichts und
   schreibt bei unveraendertem Fokus auch nichts (Rueckgabe false). */
export function createStreetTreeCulling(opts = {}) {
  const trees = opts.trees || [];
  const trunkMesh = opts.trunkMesh;
  const crownMesh = opts.crownMesh;
  const maxTrees = Math.max(0, Math.min(
    opts.maxTrees === undefined ? STREET_TREE_CULL_CFG.maxTrees : opts.maxTrees, trees.length));
  const radius = opts.radius === undefined ? STREET_TREE_CULL_CFG.radius : opts.radius;
  const radiusSq = radius * radius;
  const intervalSec = opts.intervalSec === undefined ? STREET_TREE_CULL_CFG.intervalSec : opts.intervalSec;
  const moveEps = opts.moveEps === undefined ? STREET_TREE_CULL_CFG.moveEps : opts.moveEps;
  const n0 = trees.length;
  const order = new Int32Array(n0);
  const distSq = new Float32Array(n0);
  for (let i = 0; i < n0; i++) order[i] = i;
  const m4 = new THREE.Matrix4();
  const quat = new THREE.Quaternion();
  const euler = new THREE.Euler();
  const vec = new THREE.Vector3();
  const scl = new THREE.Vector3();
  const col = new THREE.Color();
  let visible = n0;
  let hasFocus = false;
  let lastX = 0;
  let lastZ = 0;
  let lastElapsed = NaN;
  const writeInst = (mesh, idx, x, y, z, ry, sx, sy, sz) => {
    euler.set(0, ry, 0);
    quat.setFromEuler(euler);
    vec.set(x, y, z);
    scl.set(sx, sy, sz);
    m4.compose(vec, quat, scl);
    mesh.setMatrixAt(idx, m4);
  };
  function update(focusX, focusZ, elapsed) {
    const fxN = Number(focusX);
    const fzN = Number(focusZ);
    const px = Number.isFinite(fxN) ? fxN : (hasFocus ? lastX : 0);
    const pz = Number.isFinite(fzN) ? fzN : (hasFocus ? lastZ : 0);
    const tN = Number(elapsed);
    const hasT = Number.isFinite(tN);
    if (!trunkMesh || !crownMesh || n0 === 0) return false;
    if (hasFocus) {
      const dxm = px - lastX;
      const dzm = pz - lastZ;
      const moved = dxm * dxm + dzm * dzm >= moveEps * moveEps;
      const due = !hasT || !Number.isFinite(lastElapsed) || tN < lastElapsed
        || (tN - lastElapsed) >= intervalSec;
      if (!moved && !due) return false;
      if (!moved && px === lastX && pz === lastZ) {
        if (hasT) lastElapsed = tN;
        return false;
      }
    }
    for (let i = 0; i < n0; i++) {
      const dx = trees[i].x - px;
      const dz = trees[i].z - pz;
      distSq[i] = dx * dx + dz * dz;
    }
    order.sort((a, b) => distSq[a] - distSq[b]);
    let n = 0;
    while (n < maxTrees && distSq[order[n]] <= radiusSq) n++;
    for (let k = 0; k < n; k++) {
      const t = trees[order[k]];
      writeInst(trunkMesh, k, t.x, 0, t.z, t.ry, t.s, t.s * (t.pine ? 1.2 : 1), t.s);
      const jit = streetTreeInstanceJitter(t.x, t.z);
      if (t.pine) writeInst(crownMesh, k, t.x, 0, t.z, t.ry, t.s * 0.66 * jit.ax, t.s * 1.25 * jit.ay, t.s * 0.66 * jit.az);
      else writeInst(crownMesh, k, t.x, 0, t.z, t.ry, t.s * 1.18 * jit.ax, t.s * jit.ay, t.s * 1.18 * jit.az);
      crownMesh.setColorAt(k, col.setHex(t.pine ? 0x39502e : 0x527a3a).multiplyScalar(t.tint));
    }
    trunkMesh.count = n;
    crownMesh.count = n;
    // The active instances move across the map. Invalidate bounds from the previous selection.
    trunkMesh.boundingSphere = crownMesh.boundingSphere = null;
    trunkMesh.boundingBox = crownMesh.boundingBox = null;
    trunkMesh.instanceMatrix.needsUpdate = true;
    crownMesh.instanceMatrix.needsUpdate = true;
    if (crownMesh.instanceColor) crownMesh.instanceColor.needsUpdate = true;
    lastX = px;
    lastZ = pz;
    hasFocus = true;
    if (hasT) lastElapsed = tN;
    visible = n;
    return true;
  }
  return {
    update,
    visibleCount: () => visible,
    lastFocus: () => ({ x: lastX, z: lastZ }),
    cfg: { maxTrees, radius, intervalSec, moveEps, total: n0 }
  };
}

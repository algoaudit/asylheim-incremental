/* Bramsche-Hesepe 1:1 — Makro-Landschaft rund um das LAB.
   Das LAB-Asylheim bleibt am Ursprung (0,0). Daran schliesst sich die
   echte Geografie an: Wohngebiet Im Rehhagen, B68/B218 mit
   Anschlussstelle, Gewerbegebiet, Hesepe-Ortskern, Bahnhof Hesepe,
   Stichkanal und Felder/Waelder. Alles auf 1400 m x 1400 m,
   InstancedMesh fuer Haeuser, Baeume, Felder und Highway-Verkehr.
   Reine Daten- und Tick-Funktionen sind ohne DOM pruefbar. */
import * as THREE from '../vendor/three.module.min.js';

export const HESEPE_CAMERA_FAR = 950;
export const HESEPE_FOG = { near: 220, far: 780, cloudyNear: 150, cloudyFar: 620, rainNear: 60, rainFar: 330 };

/* Grafik- & Sichtweiten-Kern (reine Funktionen, ohne DOM/THREE):
   Drei Sichtweiten-Stufen fuer die 1400-m-Welt, Aufloesungs-Deckel und
   Wetter-Schalter. `weit` ist der bisherige Standard (950 m, Nebel
   220..780) und bleibt Default; `nah` schont schwache Geraete, `ultra`
   zeigt die volle Panoramasicht LAB -> B68/Kirche -> Bahnhof/Stichkanal.
   Bewölkt/Regen leiten ihren Nebel aus dem Preset ab (weit = die alten
   HESEPE_FOG-Werte). Innenraeume bekommen einen engen Interieur-Nebel
   und eine gekappte Kamerareichweite; draussen wird der Preset exakt
   wiederhergestellt. Persistenz: localStorage `asylheim_gfx_v1`. */
export const GFX_STORAGE_KEY = 'asylheim_gfx_v1';
export const GFX_VIEW_ORDER = ['nah', 'weit', 'ultra'];
export const GFX_VIEW_PRESETS = {
  nah: {
    id: 'nah', label: 'Nah · 550 m', cameraFar: 550,
    fogNear: 160, fogFar: 520, cloudyNear: 110, cloudyFar: 410, rainNear: 45, rainFar: 220,
    hint: 'Für schwächere Handys und Laptops — Dorfkern scharf, Ferne im Nebel.'
  },
  weit: {
    id: 'weit', label: 'Weit · 950 m', cameraFar: 950,
    fogNear: 220, fogFar: 780, cloudyNear: 150, cloudyFar: 620, rainNear: 60, rainFar: 330,
    hint: 'Bisheriger Standard — gute Weitsicht vom LAB bis in den Ortskern.'
  },
  ultra: {
    id: 'ultra', label: 'Ultra · 1250 m', cameraFar: 1250,
    fogNear: 360, fogFar: 1180, cloudyNear: 240, cloudyFar: 930, rainNear: 100, rainFar: 500,
    hint: 'Volle Panoramasicht — vom LAB über B68 und Kirche bis Bahnhof und Stichkanal.'
  }
};
export const GFX_DEFAULT_SETTINGS = {
  viewRange: 'weit', pixelRatioCap: 1.5, cloudsOn: true, rainFxOn: true, perfHudOn: false
};
export const GFX_PIXEL_RATIO_CAPS = [1, 1.5, 2];
export const GFX_INTERIOR_FOG = { near: 4, far: 55, cameraFarCap: 300 };
export function gfxPresetFor(viewRange) {
  const key = typeof viewRange === 'string' ? viewRange.trim().toLowerCase() : '';
  return GFX_VIEW_PRESETS[key] || GFX_VIEW_PRESETS.weit;
}
export function normalizePixelRatioCap(value) {
  if (value === null || value === undefined || value === '' || typeof value === 'boolean') {
    return GFX_DEFAULT_SETTINGS.pixelRatioCap;
  }
  const n = Number(value);
  if (!Number.isFinite(n)) return GFX_DEFAULT_SETTINGS.pixelRatioCap;
  const clamped = Math.max(1, Math.min(2, n));
  if (clamped < 1.25) return 1;
  if (clamped < 1.75) return 1.5;
  return 2;
}
export function normalizeGfxSettings(raw) {
  let obj = raw;
  if (typeof raw === 'string') {
    try { obj = JSON.parse(raw); } catch { obj = null; }
  }
  if (!obj || typeof obj !== 'object' || Array.isArray(obj)) return { ...GFX_DEFAULT_SETTINGS };
  const boolOr = (v, dflt) => (typeof v === 'boolean' ? v : dflt);
  return {
    viewRange: gfxPresetFor(obj.viewRange).id,
    pixelRatioCap: normalizePixelRatioCap(obj.pixelRatioCap),
    cloudsOn: boolOr(obj.cloudsOn, GFX_DEFAULT_SETTINGS.cloudsOn),
    rainFxOn: boolOr(obj.rainFxOn, GFX_DEFAULT_SETTINGS.rainFxOn),
    perfHudOn: boolOr(obj.perfHudOn, GFX_DEFAULT_SETTINGS.perfHudOn)
  };
}
export function fogRangeForPreset(viewRange, weatherKind, inInterior) {
  const preset = gfxPresetFor(viewRange);
  if (inInterior) {
    return {
      viewRange: preset.id,
      cameraFar: Math.min(preset.cameraFar, GFX_INTERIOR_FOG.cameraFarCap),
      fogNear: GFX_INTERIOR_FOG.near, fogFar: GFX_INTERIOR_FOG.far
    };
  }
  if (weatherKind === 'Bewölkt') {
    return { viewRange: preset.id, cameraFar: preset.cameraFar, fogNear: preset.cloudyNear, fogFar: preset.cloudyFar };
  }
  if (weatherKind === 'Regen') {
    return { viewRange: preset.id, cameraFar: preset.cameraFar, fogNear: preset.rainNear, fogFar: preset.rainFar };
  }
  return { viewRange: preset.id, cameraFar: preset.cameraFar, fogNear: preset.fogNear, fogFar: preset.fogFar };
}
export function effectiveViewForSettings(settings, weatherKind, inInterior) {
  const s = normalizeGfxSettings(settings);
  return { ...s, ...fogRangeForPreset(s.viewRange, weatherKind, inInterior) };
}
export function pixelRatioForCap(cap, devicePixelRatio) {
  const dpr = Number(devicePixelRatio);
  const base = Number.isFinite(dpr) && dpr > 0 ? dpr : 1;
  return Math.min(base, normalizePixelRatioCap(cap));
}
/* Wendet die Grafik-Einstellungen auf duck-typed Bausteine an (Kamera,
   Szene mit Nebel, Renderer, Wolken-/Regen-Mesh). Fehlende Bausteine
   werden uebersprungen. Wolken folgen dem Schalter direkt; der Regen
   wird nur versteckt, wenn der Schalter aus ist (im Klarwetter bleibt
   er unsichtbar und wird vom Tick bei Regen wieder gezeigt). */
export function applyHesepeGfxSettings(env, settings, opts) {
  const e = env || {};
  const o = opts || {};
  const s = normalizeGfxSettings(settings);
  const view = fogRangeForPreset(s.viewRange, o.weatherKind, o.inInterior);
  if (e.camera) {
    e.camera.far = view.cameraFar;
    if (typeof e.camera.updateProjectionMatrix === 'function') e.camera.updateProjectionMatrix();
  }
  if (e.scene && e.scene.fog) {
    e.scene.fog.near = view.fogNear;
    e.scene.fog.far = view.fogFar;
  }
  const pixelRatio = pixelRatioForCap(s.pixelRatioCap, o.devicePixelRatio);
  if (e.renderer && typeof e.renderer.setPixelRatio === 'function') {
    e.renderer.setPixelRatio(pixelRatio);
  }
  if (e.cloudMesh) e.cloudMesh.visible = s.cloudsOn;
  if (!s.rainFxOn && e.rainMesh) e.rainMesh.visible = false;
  return { ...s, ...view, pixelRatio };
}
export function formatPerfHudText(input) {
  const v = input || {};
  const fps = Math.max(0, Math.round(Number(v.fps) || 0));
  const far = Math.max(0, Math.round(Number(v.cameraFar) || 0));
  const calls = Math.max(0, Math.floor(Number(v.calls) || 0));
  const tris = Math.max(0, Math.floor(Number(v.tris) || 0));
  return `${fps} FPS · Sicht ${far}m · ${calls} Calls · ${tris} Tris`;
}
export const HESEPE_WORLD = {
  size: 1400, half: 700,
  b68X: 180, b218Z: 140,
  bridgeH: 2.4, bridgeDeckHalfZ: 18, bridgeRampZ: 34,
  railX: 360, stationZ: 90, canalX: 460,
  churchX: 250, churchZ: 58, schoolX: 285, schoolZ: 128,
  gewerbeX: 248, gewerbeZ: -28,
  labStopX: 6, labStopZ: 17,
  coreRect: { x0: -68, x1: 68, z0: -18, z1: 68 },
  campusRect: { x0: -168, x1: -34, z0: -138, z1: -22 },
  gewerbeRect: { x0: 203, x1: 338, z0: -98, z1: 18 },
  /* Echter Hesepe-Ortskern: oestlich der B68, zwischen B218 (Sued) und
     Gewerbegebiet (Nord), westlich vom Bahnhof Hesepe. */
  ortskernRect: { x0: 192, x1: 348, z0: 24, z1: 132 }
};

/* Zonen fuer das Bezirks-Banner, von eng nach weit priorisiert. */
export const HESEPE_ZONES = [
  { id: 'lab', label: 'LAB BRAMSCHE-HESEPE', cx: -8, cz: -6, rx: 72, rz: 48 },
  { id: 'bahnhof', label: 'BAHNHOF HESEPE', cx: 360, cz: 92, r: 88 },
  { id: 'anschluss', label: 'B68/B218 ANSCHLUSSSTELLE', cx: 180, cz: 140, r: 102 },
  /* Ortskern-Ellipse: vom spielbaren Dorf am LAB bis zum echten Kern
     oestlich der B68 (Kirche/Grundschule), vor dem Gewerbe prueft. */
  { id: 'ortskern', label: 'HESEPE ORTSKERN', cx: 118, cz: 52, rx: 158, rz: 92 },
  { id: 'gewerbe', label: 'B68 GEWERBEGEBIET', cx: 248, cz: -40, r: 85 },
  { id: 'rehhagen', label: 'IM REHHAGEN', cx: -80, cz: -50, r: 210 }
];
export function zoneAt(x, z) {
  const px = Number(x) || 0;
  const pz = Number(z) || 0;
  for (const zn of HESEPE_ZONES) {
    if (zn.rx) {
      const dx = (px - zn.cx) / zn.rx;
      const dz = (pz - zn.cz) / zn.rz;
      if (dx * dx + dz * dz <= 1) return zn;
    } else if (Math.hypot(px - zn.cx, pz - zn.cz) <= zn.r) return zn;
  }
  let best = HESEPE_ZONES[0];
  let bestRatio = Infinity;
  for (const zn of HESEPE_ZONES) {
    const r = zn.rx ? Math.max(zn.rx, zn.rz) : zn.r;
    const ratio = Math.hypot(px - zn.cx, pz - zn.cz) / r;
    if (ratio < bestRatio) { bestRatio = ratio; best = zn; }
  }
  return best;
}

/* GTA-Strassenname an einer Position (reine Funktion, ohne DOM).
   Prioritaet von eng nach weit: Innenraum, Anschlussstelle B68/B218,
   B68-/B218-Korridor, Stichkanal, Haupt-/Bahnhofstrasse (z = 32),
   Gewerbe, Ortskern, LAB-Campus, Im Rehhagen, sonst Felder. */
export const STREET_NAMES = [
  'LAB CAMPUS', 'IM REHHAGEN', 'B68 BRAMSCHE', 'B218 ANSCHLUSS',
  'HAUPTSTRASSE', 'BAHNHOFSTRASSE', 'GEWERBE B68', 'ORTSKERN HESEPE',
  'STICHKANAL-WEG', 'FELDER HESEPE'
];
export const INTERIOR_STREET_NAMES = {
  bank: 'SPARKASSE HESEPE',
  baumarkt: 'BAUMARKT HESEPE',
  nahversorger: 'NAHVERSORGER HESEPE',
  tankstelle: 'TANKSTELLE HESEPE',
  privathaus: 'PRIVATHAUS HESEPE'
};
export function streetNameAt(x, z, interiorId) {
  if (interiorId) {
    const named = INTERIOR_STREET_NAMES[String(interiorId).toLowerCase()];
    return named || 'INNENRAUM HESEPE';
  }
  const px = Number(x) || 0;
  const pz = Number(z) || 0;
  const W = HESEPE_WORLD;
  /* Anschlussstelle: die 2-Ohren-Kreuzung selbst (B68-Brücke B218). */
  if (Math.hypot(px - W.b68X, pz - W.b218Z) <= 48) return 'B218 ANSCHLUSS';
  if (Math.abs(px - W.b68X) <= 9) return 'B68 BRAMSCHE';
  if (Math.abs(pz - W.b218Z) <= 8) {
    /* Der bespielte B218-Abschnitt ist der Anschluss-Korridor. */
    return (px >= -350 && px <= 450) ? 'B218 ANSCHLUSS' : 'B218';
  }
  if (Math.abs(px - W.canalX) <= 12) return 'STICHKANAL-WEG';
  /* Hauptstrasse durchs Dorf (West), Bahnhofstrasse zum Bahnhof (Ost). */
  if (Math.abs(pz - 32) <= 5) {
    if (px >= 70 && px <= 365) return 'BAHNHOFSTRASSE';
    if (px > -70 && px < 70) return 'HAUPTSTRASSE';
  }
  /* Bahnhofsgelaende am Ende der Bahnhofstrasse (vor dem Stichkanal). */
  if (px >= 348 && px <= 430 && pz >= 18 && pz <= 175) return 'BAHNHOFSTRASSE';
  if (inRect(px, pz, W.gewerbeRect, 8)) return 'GEWERBE B68';
  if (inRect(px, pz, W.ortskernRect, 4)) return 'ORTSKERN HESEPE';
  const lab = HESEPE_ZONES[0];
  const ldx = (px - lab.cx) / lab.rx;
  const ldz = (pz - lab.cz) / lab.rz;
  if (ldx * ldx + ldz * ldz <= 1 || inRect(px, pz, W.campusRect, 12)) return 'LAB CAMPUS';
  /* Wohngebiet Im Rehhagen: Westen und die Nordstrassen-Reihen. */
  if (px < -70 && pz > -215 && pz < 70) return 'IM REHHAGEN';
  if (pz >= -190 && pz <= -55 && px >= -25 && px <= 160) return 'IM REHHAGEN';
  return 'FELDER HESEPE';
}

/* Bulli-Digitaltacho (reine Funktion): 0..95 km/h, Gang R/N/1-4 und
   Balken-Farbe gruen 0-50, gold 51-75, orange 76-95. Die Skala ist auf
   95 gedeckelt; Orange erreicht der Bulli mit Turbo auf B68/B218. */
export const TACHO_CFG = {
  maxKmh: 95, greenMaxKmh: 50, goldMaxKmh: 75,
  colors: { green: '#3ddc68', gold: '#f2b705', orange: '#ff7a1a' }
};
export function tachoForSpeed(speedMs) {
  const ms = Number(speedMs) || 0;
  const kmh = Math.round(Math.min(TACHO_CFG.maxKmh, Math.abs(ms) * 3.6));
  let gear = 'N';
  if (ms < -0.15) gear = 'R';
  else if (kmh >= 1) gear = kmh <= 18 ? '1' : kmh <= 38 ? '2' : kmh <= 62 ? '3' : '4';
  const band = kmh <= TACHO_CFG.greenMaxKmh ? 'green'
    : kmh <= TACHO_CFG.goldMaxKmh ? 'gold' : 'orange';
  return {
    kmh, gear, band,
    color: TACHO_CFG.colors[band],
    pct: Math.round((kmh / TACHO_CFG.maxKmh) * 1000) / 10
  };
}

/* 3D-Regen-Finish + Wetterleuchten (reine Regeln, ohne DOM):
   EIN ultraleichtes InstancedMesh mit 160 feinen Regenstreifen um den
   Spieler (nur bei Regen draussen, nie im Innenraum). Die Schraegstellung
   waechst sanft mit dem Bulli-Tempo (Skala 0..95 km/h wie der Tacho).
   Wetterleuchten: alle 28-45 s bei Regen ein kurzer, dezenter
   Himmels-Aufhellungs-Impuls (Glow 0..1, Abklang ~0,4 s) plus weiches
   WebAudio-Donnergrollen (playHesepeThunder), wenn Ton an ist. */
export const RAIN_CFG = {
  count: 160, radius: 22, height: 18,
  baseSlantRad: 0.06, maxSlantRad: 0.52, maxSpeedKmh: 95,
  lightningMinSec: 28, lightningMaxSec: 45, lightningDecayPerSec: 2.4,
  thunderPeak: 0.14, thunderFilterHz: 160, thunderSec: 1.7
};
export function rainSlantAt(speedMs) {
  const kmh = Math.max(0, Math.min(RAIN_CFG.maxSpeedKmh, Math.abs(Number(speedMs) || 0) * 3.6));
  const t = kmh / RAIN_CFG.maxSpeedKmh;
  return RAIN_CFG.baseSlantRad + (RAIN_CFG.maxSlantRad - RAIN_CFG.baseSlantRad) * t;
}
export function rainVisibleFor(raining, inInterior) {
  return !!raining && !inInterior;
}
export function createLightningState(rng) {
  const r = typeof rng === 'function' ? rng : Math.random;
  const span = RAIN_CFG.lightningMaxSec - RAIN_CFG.lightningMinSec;
  return {
    nextIn: RAIN_CFG.lightningMinSec + r() * span,
    glow: 0, strikes: 0, thunders: 0
  };
}
export function lightningStep(state, dt, raining, rng) {
  if (!state) return { glow: 0, fired: false, nextIn: 0 };
  const step = Math.max(0, Number(dt) || 0);
  if (state.glow > 0) {
    state.glow = Math.max(0, state.glow - step * RAIN_CFG.lightningDecayPerSec);
  }
  let fired = false;
  if (raining) {
    state.nextIn -= step;
    if (state.nextIn <= 0) {
      const r = typeof rng === 'function' ? rng : Math.random;
      const span = RAIN_CFG.lightningMaxSec - RAIN_CFG.lightningMinSec;
      state.glow = 1;
      state.strikes++;
      state.nextIn = RAIN_CFG.lightningMinSec + r() * span;
      fired = true;
    }
  }
  return { glow: state.glow, fired, nextIn: state.nextIn };
}
/* Weiches Donnergrollen: gefiltertes Rauschen (1,7 s), sanfter Anstieg
   und langer Abklang. Nur wenn ein laufender AudioContext vorliegt und
   der Aufrufer Ton-freigibt; Fehler werden vom Aufrufer geschluckt. */
export function playHesepeThunder(ctx, sfxVol, state) {
  if (!ctx || ctx.state === 'suspended' || ctx.state === 'interrupted') return false;
  const peak = RAIN_CFG.thunderPeak * zoneAudioSfxNorm(sfxVol === undefined ? 1 : sfxVol);
  if (peak <= 0.0005) return false;
  const dur = RAIN_CFG.thunderSec;
  const len = Math.max(1, Math.floor(ctx.sampleRate * dur));
  const buf = ctx.createBuffer(1, len, ctx.sampleRate);
  const data = buf.getChannelData(0);
  let lp = 0;
  let seed = 7331;
  for (let i = 0; i < len; i++) {
    seed = (seed * 1103515245 + 12345) & 0x7fffffff;
    const white = seed / 0x3fffffff - 1;
    lp += 0.018 * (white - lp);
    const env = Math.min(1, i / (len * 0.06)) * Math.exp(-2.4 * (i / len));
    data[i] = (white * 0.35 + lp * 0.85) * env;
  }
  const src = ctx.createBufferSource();
  src.buffer = buf;
  const filter = ctx.createBiquadFilter();
  filter.type = 'lowpass';
  filter.frequency.value = RAIN_CFG.thunderFilterHz;
  const gain = ctx.createGain();
  const t = ctx.currentTime;
  gain.gain.setValueAtTime(0.0001, t);
  gain.gain.exponentialRampToValueAtTime(Math.max(0.0002, peak), t + 0.09);
  gain.gain.exponentialRampToValueAtTime(0.001, t + dur);
  src.connect(filter);
  filter.connect(gain);
  gain.connect(ctx.destination);
  src.start(t);
  src.stop(t + dur + 0.05);
  if (state) state.thunders++;
  return true;
}

/* Grafik-FX Pfeiler 4+7 (reine Regeln, ohne DOM/THREE): Bulli-Auspuff
   und Brems-/Reifenstaub, warmgoldene Abend-Gluehwuermchen und
   glaenzende Regen-Pfuetzen. Jedes System ist EIN InstancedMesh
   (12/12/14 Slots), laeuft ueber eine reine Schritt-Funktion und
   kostet 0 neue PointLights. dt wird immer geschuetzt (NaN/0 = Stillstand). */
function fxStepSec(dt) {
  const n = Number(dt);
  return Number.isFinite(n) ? Math.max(0, Math.min(0.5, n)) : 0;
}
function fxJitter(seed) {
  const v = Math.sin(Number(seed || 0) * 127.1 + 311.7) * 43758.5453;
  return v - Math.floor(v);
}
export const BULLI_PARTICLE_CFG = {
  count: 12, spawnSec: 0.14, lifeSec: 0.75,
  minSpeedMs: 1.2, dustSpeedMs: 7.0, rearOffsetM: 2.2,
  exhaustY: 0.35, dustY: 0.16, exhaustRise: 0.85, dustRise: 0.35,
  exhaustSize0: 0.22, exhaustSize1: 0.72, dustSize0: 0.16, dustSize1: 0.5
};
export function createBulliParticles() {
  const C = BULLI_PARTICLE_CFG;
  return {
    slots: Array.from({ length: C.count }, () => ({
      active: false, kind: 'exhaust', x: 0, y: 0, z: 0, vx: 0, vy: 0, vz: 0, age: 0, life: C.lifeSec, size: 0
    })),
    spawnAcc: 0, cursor: 0, seed: 1, spawned: 0, time: 0
  };
}
export function stepBulliParticles(state, dt, env) {
  const C = BULLI_PARTICLE_CFG;
  const e = env || {};
  const step = fxStepSec(dt);
  if (!state || !Array.isArray(state.slots)) state = createBulliParticles();
  state.time = (Number(state.time) || 0) + step;
  for (const s of state.slots) {
    if (!s.active) continue;
    s.age += step;
    if (s.age >= s.life) { s.active = false; s.size = 0; continue; }
    s.x += s.vx * step; s.y += s.vy * step; s.z += s.vz * step;
    const t = s.age / s.life;
    const isDust = s.kind === 'dust';
    s.size = (isDust ? C.dustSize0 : C.exhaustSize0)
      + ((isDust ? C.dustSize1 : C.exhaustSize1) - (isDust ? C.dustSize0 : C.exhaustSize0)) * t;
  }
  const driving = e.drivingBulli !== undefined ? !!e.drivingBulli : !!e.driving;
  const interior = !!e.interior;
  const speed = Math.abs(Number(e.bulliSpeed) || 0);
  const canSpawn = driving && !interior && speed > C.minSpeedMs;
  let spawnedExhaust = 0;
  let spawnedDust = 0;
  if (canSpawn) {
    state.spawnAcc = (Number(state.spawnAcc) || 0) + step;
    const bx = Number(e.bulliX) || 0;
    const bz = Number(e.bulliZ) || 0;
    const yaw = Number(e.bulliYaw !== undefined ? e.bulliYaw : e.focusYaw) || 0;
    const fwdX = Math.sin(yaw);
    const fwdZ = Math.cos(yaw);
    const groundY = groundHeightAt(bx, bz);
    const spawnOne = (kind) => {
      for (let tries = 0; tries < C.count; tries++) {
        const idx = state.cursor % C.count;
        state.cursor++;
        const s = state.slots[idx];
        if (s.active) continue;
        const j1 = fxJitter(state.seed * 3 + idx + 1) - 0.5;
        const j2 = fxJitter(state.seed * 5 + idx + 7) - 0.5;
        const isDust = kind === 'dust';
        s.active = true; s.kind = kind; s.age = 0; s.life = C.lifeSec;
        s.x = bx - fwdX * C.rearOffsetM + (-fwdZ) * j1 * 0.5;
        s.z = bz - fwdZ * C.rearOffsetM + fwdX * j1 * 0.5;
        s.y = groundY + (isDust ? C.dustY : C.exhaustY) + Math.abs(j2) * 0.08;
        s.vx = -fwdX * 0.45 + j1 * 0.25;
        s.vz = -fwdZ * 0.45 + j2 * 0.25;
        s.vy = (isDust ? C.dustRise : C.exhaustRise) * (0.8 + fxJitter(state.seed + idx) * 0.4);
        s.size = isDust ? C.dustSize0 : C.exhaustSize0;
        state.seed++;
        state.spawned++;
        if (isDust) spawnedDust++; else spawnedExhaust++;
        return true;
      }
      return false;
    };
    let guard = 0;
    while (state.spawnAcc >= C.spawnSec && guard++ < C.count) {
      state.spawnAcc -= C.spawnSec;
      spawnOne('exhaust');
      if (speed > C.dustSpeedMs) spawnOne('dust');
    }
  } else {
    state.spawnAcc = 0;
  }
  let active = 0;
  let exhaust = 0;
  let dust = 0;
  for (const s of state.slots) {
    if (!s.active) continue;
    active++;
    if (s.kind === 'dust') dust++; else exhaust++;
  }
  return {
    visible: driving && !interior && active > 0,
    activeCount: active, exhaustCount: exhaust, dustCount: dust,
    spawnedExhaust, spawnedDust, slots: state.slots
  };
}
export const FIREFLY_CFG = {
  count: 12, nightStartHour: 19, nightEndHour: 6,
  minHeight: 1.2, maxHeight: 2.8
};
export function isFireflyHour(hour) {
  const n = Number(hour);
  if (!Number.isFinite(n)) return false;
  const h = ((n % 24) + 24) % 24;
  return h >= FIREFLY_CFG.nightStartHour || h < FIREFLY_CFG.nightEndHour;
}
export function createFireflies() {
  const flies = [];
  for (let i = 0; i < FIREFLY_CFG.count; i++) {
    flies.push({
      phase: i * 0.83 + fxJitter(i + 3) * 0.6,
      speed: 0.35 + fxJitter(i + 1) * 0.3,
      rx: 3 + fxJitter(i + 11) * 4,
      rz: 2 + fxJitter(i + 23) * 3,
      baseY: 1.5 + fxJitter(i + 37) * 0.8,
      amp: 0.35 + fxJitter(i + 53) * 0.4
    });
  }
  return {
    flies, time: 0,
    positions: flies.map((f) => fireflyPosAt(f, 0, 0, 0))
  };
}
export function fireflyPosAt(fly, time, focusX, focusZ) {
  const C = FIREFLY_CFG;
  const f = fly || {};
  const t = (Number(time) || 0) * (Number(f.speed) || 0.4) + (Number(f.phase) || 0);
  const fx = Number(focusX) || 0;
  const fz = Number(focusZ) || 0;
  const x = fx + Math.sin(t) * (Number(f.rx) || 4);
  const z = fz + Math.sin(2 * t) * (Number(f.rz) || 3) * 0.6;
  let y = (Number(f.baseY) || 2) + Math.sin(t * 1.7 + (Number(f.phase) || 0)) * (Number(f.amp) || 0.4);
  y = Math.max(C.minHeight, Math.min(C.maxHeight, y));
  return { x, y, z };
}
export function stepFireflies(state, dt, env) {
  const e = env || {};
  const step = fxStepSec(dt);
  if (!state || !Array.isArray(state.flies)) state = createFireflies();
  state.time = (Number(state.time) || 0) + step;
  const fx = Number(e.focusX) || 0;
  const fz = Number(e.focusZ) || 0;
  state.positions = state.flies.map((f) => fireflyPosAt(f, state.time, fx, fz));
  const visible = !e.interior && isFireflyHour(e.hour);
  return { visible, count: state.flies.length, time: state.time, positions: state.positions };
}
/* 14 glaenzende Regen-Pfuetzen auf Hof, Im Rehhagen und der B68.
   Sie liegen flach auf groundHeightAt + 0.055 und trocknen nach
   Regenende in 12 s ab (wetness 1 -> 0). */
export const RAIN_PUDDLE_CFG = { count: 14, drySec: 12, yOffset: 0.055 };
export const RAIN_PUDDLE_SPOTS = [
  { id: 'hof-1', area: 'hof', x: 2, z: 14, sx: 3.2, sz: 2.1, ry: 0.4 },
  { id: 'hof-2', area: 'hof', x: -5, z: 20, sx: 2.6, sz: 1.8, ry: 1.1 },
  { id: 'hof-3', area: 'hof', x: 7, z: 22, sx: 2.2, sz: 1.6, ry: 2.0 },
  { id: 'hof-4', area: 'hof', x: -2, z: 8, sx: 1.9, sz: 1.4, ry: 0.8 },
  { id: 'reh-1', area: 'rehhagen', x: -140, z: -120, sx: 3.6, sz: 2.2, ry: 0.2 },
  { id: 'reh-2', area: 'rehhagen', x: -260, z: -78, sx: 3.0, sz: 2.0, ry: 1.4 },
  { id: 'reh-3', area: 'rehhagen', x: -200, z: 6, sx: 2.8, sz: 1.9, ry: 2.6 },
  { id: 'reh-4', area: 'rehhagen', x: 60, z: -138, sx: 3.3, sz: 2.1, ry: 0.9 },
  { id: 'reh-5', area: 'rehhagen', x: 130, z: -101, sx: 2.7, sz: 1.8, ry: 1.9 },
  { id: 'b68-1', area: 'b68', x: HESEPE_WORLD.b68X, z: -40, sx: 4.2, sz: 2.6, ry: 0 },
  { id: 'b68-2', area: 'b68', x: HESEPE_WORLD.b68X, z: 140, sx: 4.6, sz: 2.8, ry: 0 },
  { id: 'b68-3', area: 'b68', x: HESEPE_WORLD.b68X, z: 240, sx: 4.0, sz: 2.5, ry: 0 },
  { id: 'b68-4', area: 'b68', x: HESEPE_WORLD.b68X, z: 32, sx: 3.8, sz: 2.4, ry: 0 },
  { id: 'b68-5', area: 'b68', x: HESEPE_WORLD.b68X, z: 90, sx: 3.9, sz: 2.4, ry: 0 }
];
export function rainPuddleYAt(x, z) {
  return groundHeightAt(x, z) + RAIN_PUDDLE_CFG.yOffset;
}
export function createRainPuddles() {
  return {
    wetness: 0, time: 0,
    spots: RAIN_PUDDLE_SPOTS.map((s) => ({ ...s }))
  };
}
export function stepRainPuddles(state, dt, env) {
  const e = env || {};
  const step = fxStepSec(dt);
  if (!state || !Array.isArray(state.spots)) state = createRainPuddles();
  state.time = (Number(state.time) || 0) + step;
  const raining = !!e.raining;
  const fxOn = e.rainFxOn !== false;
  const interior = !!e.interior;
  if (raining && fxOn && !interior) {
    state.wetness = 1;
  } else if (!interior) {
    state.wetness = Math.max(0, (Number(state.wetness) || 0) - step / RAIN_PUDDLE_CFG.drySec);
  }
  const rawWetness = Math.max(0, Math.min(1, Number(state.wetness) || 0));
  const wetness = rawWetness < 0.001 ? 0 : rawWetness;
  state.wetness = wetness;
  return {
    visible: !interior && fxOn && wetness > 0,
    wetness, scale: wetness, count: state.spots.length
  };
}

/* Orte und Wegweiser der echten Hesepe-Geografie. */
export const HESEPE_POIS = [
  { id: 'lab', label: 'LAB Bramsche-Hesepe', x: 0, z: 0 },
  { id: 'lab-stop', label: 'Bushaltestelle HESEPE LAB', x: HESEPE_WORLD.labStopX, z: HESEPE_WORLD.labStopZ },
  { id: 'kirche', label: 'Kirche Hesepe', x: HESEPE_WORLD.churchX, z: HESEPE_WORLD.churchZ },
  { id: 'grundschule', label: 'Grundschule Hesepe', x: HESEPE_WORLD.schoolX, z: HESEPE_WORLD.schoolZ },
  { id: 'bahnhof', label: 'Bahnhof Hesepe', x: HESEPE_WORLD.railX, z: HESEPE_WORLD.stationZ },
  { id: 'sonderposten', label: 'Sonderpostenhalle (rotes Dach)', x: HESEPE_WORLD.gewerbeX, z: HESEPE_WORLD.gewerbeZ },
  { id: 'anschlussstelle', label: 'Anschlussstelle B68/B218', x: 180, z: 140 },
  { id: 'rehhagen', label: 'Wohngebiet Im Rehhagen', x: -260, z: -60 }
];
export const HESEPE_ROAD_SIGNS = [
  { text: 'B68 BRAMSCHE', x: 168, z: 196, ry: Math.PI },
  { text: 'B68 OSNABRÜCK', x: 192, z: 84, ry: 0 },
  { text: 'B218 FÜRSTENAU', x: 104, z: 151, ry: -Math.PI / 2 },
  { text: 'B218 / B68', x: 258, z: 152, ry: Math.PI / 2 },
  { text: 'HESEPE', x: -64, z: 24, ry: Math.PI / 2 },
  { text: 'HESEPE', x: 74, z: 41, ry: -Math.PI / 2 },
  { text: 'BAHNHOF HESEPE', x: 330, z: 24, ry: -Math.PI / 2 }
];
export const HESEPE_ROADS = [
  { id: 'B68', name: 'Bundesstraße B68', x0: 180, z0: -700, x1: 180, z1: 700, width: 15 },
  { id: 'B218', name: 'Bundesstraße B218', x0: -700, z0: 140, x1: 700, z1: 140, width: 13 },
  { id: 'bahnhofstrasse', name: 'Bahnhofstraße Hesepe', x0: -345, z0: 32, x1: 358, z1: 32, width: 8 },
  { id: 'lab-zufahrt', name: 'LAB-Zufahrt', x0: 0, z0: 32, x1: 0, z1: 10, width: 7 },
  { id: 'gewerbe-ring', name: 'Gewerbe-Ringstraße', x0: 198, z0: -92, x1: 198, z1: 32, width: 8 }
];
/* Echte 2-Ohren-Anschlussstelle B68/B218 wie auf dem Satellitenbild:
   eine Schleife im Suedwesten, eine im Nordosten, die B68 faehrt auf der
   Bruecke darueber. Jede Schleife haengt mit zwei Verbindungsrampen an
   B68 und B218. */
export const HESEPE_EARS = [
  {
    id: 'ear-sw', cx: 154, cz: 166,
    links: [
      { x0: 166, z0: 158, x1: 179, z1: 150 },
      { x0: 158, z0: 154, x1: 158, z1: 141 }
    ]
  },
  {
    id: 'ear-ne', cx: 206, cz: 114,
    links: [
      { x0: 194, z0: 122, x1: 181, z1: 130 },
      { x0: 202, z0: 126, x1: 202, z1: 139 }
    ]
  }
];
export const HESEPE_RAMPS = HESEPE_EARS;
export const RESIDENTIAL_STREETS = [
  { id: 'reh-west-1', x0: -345, z0: -120, x1: -185, z1: -120 },
  { id: 'reh-west-2', x0: -345, z0: -78, x1: -185, z1: -78 },
  { id: 'reh-west-3', x0: -345, z0: -36, x1: -185, z1: -36 },
  { id: 'reh-west-4', x0: -345, z0: 6, x1: -185, z1: 6 },
  { id: 'reh-nord-1', x0: -25, z0: -175, x1: 150, z1: -175 },
  { id: 'reh-nord-2', x0: -25, z0: -138, x1: 150, z1: -138 },
  { id: 'reh-nord-3', x0: -25, z0: -101, x1: 150, z1: -101 },
  { id: 'reh-nord-4', x0: -25, z0: -64, x1: 150, z1: -64 },
  { id: 'bahnhofstr', x0: 72, z0: 32, x1: 340, z1: 32 },
  { id: 'b218-nord', x0: -320, z0: 140, x1: -90, z1: 140 },
  { id: 'b218-sued', x0: 230, z0: 140, x1: 408, z1: 140 },
  /* Echter Ortskern oestlich der B68: Hauptstrasse (Bahnhofstrasse, oben),
     drei Ost-West-Nebenstrassen und vier Nord-Sued-Strassen rund um
     Kirche (250,58) und Grundschule (285,128). */
  { id: 'ort-nord', x0: 198, z0: 58, x1: 340, z1: 58, step: 11 },
  { id: 'ort-mitte', x0: 198, z0: 84, x1: 340, z1: 84, step: 11 },
  { id: 'ort-sued', x0: 198, z0: 110, x1: 340, z1: 110, step: 11 },
  { id: 'ort-west', x0: 214, z0: 32, x1: 214, z1: 128, step: 11 },
  { id: 'ort-kirche', x0: 262, z0: 32, x1: 262, z1: 128, step: 11 },
  { id: 'ort-schule', x0: 308, z0: 32, x1: 308, z1: 128, step: 11 },
  { id: 'ort-bahnhof', x0: 335, z0: 32, x1: 335, z1: 100, step: 11 },
  { id: 'ort-zwischen-1', x0: 198, z0: 45, x1: 340, z1: 45, step: 11 },
  { id: 'ort-zwischen-2', x0: 198, z0: 97, x1: 340, z1: 97, step: 11 },
  { id: 'ort-dorfmitte', x0: 286, z0: 32, x1: 286, z1: 128, step: 11 }
];

/* Zwei niedersaechsische Windraeder auf den weiten Feldern suedwestlich
   der B218 (Nord ist -Z): klar abseits aller Strassen (190 bzw. 355 m zur
   B218) und Haeuser (215 bzw. 343 m). 34-m-Turm, Gondel, 3 Blaetter. */
export const WIND_TURBINE_CFG = {
  towerH: 34, hubH: 32.8, rotorRadius: 10.5, bladeRoot: 0.9,
  nacelleLen: 6.4, nacelleW: 2.3, nacelleH: 2.5,
  towerBaseR: 2.3, towerTopR: 1.05, keepOutR: 16
};
export const HESEPE_WIND_TURBINES = [
  { id: 'hesepe-sw-1', x: -430, z: 330, yaw: 0.62, rotorSpeed: 0.42, phase: 0.4 },
  { id: 'hesepe-sw-2', x: -285, z: 495, yaw: 0.95, rotorSpeed: 0.36, phase: 2.1 }
];

/* Deterministischer Zufall, damit Layout und Test identisch bleiben. */
export function mulberry32(seed) {
  let a = seed >>> 0;
  return function next() {
    a = (a + 0x6D2B79F5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}
function inRect(x, z, r, pad = 0) {
  return x >= r.x0 - pad && x <= r.x1 + pad && z >= r.z0 - pad && z <= r.z1 + pad;
}
function housePlotOk(x, z) {
  const W = HESEPE_WORLD;
  if (Math.abs(x) > 660 || Math.abs(z) > 660) return false;
  if (inRect(x, z, W.coreRect, 4)) return false;
  if (inRect(x, z, W.campusRect, 6)) return false;
  if (inRect(x, z, W.gewerbeRect, 2)) return false;
  if (Math.abs(x - W.b68X) < 16) return false;
  if (Math.abs(z - W.b218Z) < 10.5) return false;
  if (Math.abs(x - W.railX) < 15) return false;
  if (Math.abs(x - W.canalX) < 19) return false;
  if (Math.hypot(x - W.churchX, z - W.churchZ) < 24) return false;
  if (Math.hypot(x - W.schoolX, z - W.schoolZ) < 25) return false;
  if (Math.abs(x - W.railX) < 22 && z > 18 && z < 175) return false;
  for (const ear of HESEPE_EARS) {
    if (Math.hypot(x - ear.cx, z - ear.cz) < 25) return false;
  }
  for (const t of HESEPE_WIND_TURBINES) {
    if (Math.hypot(x - t.x, z - t.z) < WIND_TURBINE_CFG.keepOutR + 4) return false;
  }
  return true;
}

/* Einfamilienhäuser mit Satteldach entlang der Wohnstraßen.
   Jedes Haus bekommt eine Hecke an der Straßenseite. */
export function generateHouses() {
  const rnd = mulberry32(20261215);
  const houses = [];
  const wallTones = [0xe8e0cc, 0xdcc7a8, 0xcbb59a, 0xe3d5bd, 0xd8c2ae, 0xe6e2d4];
  const roofTones = [0x8a3b2e, 0x74402e, 0x5d4a3a, 0x9a4a34, 0x6e3a30];
  for (const st of RESIDENTIAL_STREETS) {
    const dx = st.x1 - st.x0;
    const dz = st.z1 - st.z0;
    const len = Math.hypot(dx, dz);
    const ux = dx / len;
    const uz = dz / len;
    const align = Math.atan2(-uz, ux);
    for (let d = 9; d < len - 6; d += (st.step || 15) + rnd() * 3) {
      for (const side of [-1, 1]) {
        const along = d + (side > 0 ? 2.5 : -1) + (rnd() - 0.5) * 2;
        const off = (11.5 + rnd() * 1.5) * side;
        const x = st.x0 + ux * along - uz * off;
        const z = st.z0 + uz * along + ux * off;
        if (!housePlotOk(x, z)) continue;
        /* An Strassenkreuzungen im Ortskern keine Doppelhaeuser stapeln. */
        const rx0 = Math.round(x * 10) / 10;
        const rz0 = Math.round(z * 10) / 10;
        if (houses.some((h) => Math.hypot(h.x - rx0, h.z - rz0) < 6.5)) continue;
        const ry = align + (side > 0 ? Math.PI : 0) + (rnd() - 0.5) * 0.05;
        const fx = Math.sin(ry);
        const fz = Math.cos(ry);
        houses.push({
          x: Math.round(x * 10) / 10, z: Math.round(z * 10) / 10, ry,
          s: 0.9 + rnd() * 0.25,
          wall: wallTones[Math.floor(rnd() * wallTones.length)],
          roof: roofTones[Math.floor(rnd() * roofTones.length)],
          hedge: { x: Math.round((x + fx * 4.6) * 10) / 10, z: Math.round((z + fz * 4.6) * 10) / 10, ry }
        });
      }
    }
  }
  return houses;
}

/* Windschutz-Hecken und Waldstücke entlang der Felder (Pass 2):
   organische Linien an Feldrändern statt eines eckigen Baumpakets. */
export const HEDGE_LINES = [
  [-60, -262, 150, -262],
  [-196, 26, -196, 122],
  [58, 196, 58, 430],
  [238, 214, 238, 436],
  [432, -170, 432, 40],
  [-430, 186, -180, 186],
  [-330, -296, -120, -296],
  [130, -296, 330, -296],
  [-560, -120, -430, -120],
  [96, -60, 96, 90],
  [492, -300, 492, -60],
  [-120, 300, 140, 300]
];
/* Bäume (Pass 2): dichter Waldgürtel rund um den LAB-Campus (NW/N/W),
   organische Waldblöcke mit Ellipsen-Abfall und Hecken an den Feldern.
   Werden als zwei InstancedMeshes gezeichnet (Stämme + Kronen). */
export function generateTrees(houses) {
  const W = HESEPE_WORLD;
  const rnd = mulberry32(987654321);
  const trees = [];
  const nearHouse = (x, z) => (houses || []).some((h) => Math.hypot(h.x - x, h.z - z) < 8.5);
  const plotOk = (x, z) => {
    if (Math.abs(x) > 665 || Math.abs(z) > 665) return false;
    if (inRect(x, z, W.coreRect, 3)) return false;
    if (inRect(x, z, W.campusRect, 4)) return false;
    if (Math.abs(x - W.b68X) < 13 || Math.abs(z - W.b218Z) < 11) return false;
    if (Math.abs(x - W.railX) < 10 || Math.abs(x - W.canalX) < 9.5) return false;
    if (Math.abs(z - 32) < 9 && x > 55) return false;
    if (inRect(x, z, W.gewerbeRect, 6)) return false;
    if (Math.hypot(x - W.churchX, z - W.churchZ) < 21) return false;
    if (Math.hypot(x - W.schoolX, z - W.schoolZ) < 19) return false;
    if (Math.abs(x - W.railX) < 20 && z > 15 && z < 178) return false;
    if (Math.hypot(x - 180, z - 140) < 42) return false;
    for (const ear of HESEPE_EARS) {
      if (Math.hypot(x - ear.cx, z - ear.cz) < 22) return false;
    }
    for (const t of HESEPE_WIND_TURBINES) {
      if (Math.hypot(x - t.x, z - t.z) < WIND_TURBINE_CFG.keepOutR) return false;
    }
    if (nearHouse(x, z)) return false;
    return true;
  };
  const push = (x, z, pine) => {
    trees.push({
      x: Math.round(x * 10) / 10, z: Math.round(z * 10) / 10,
      s: 1.05 + rnd() * 0.75, ry: rnd() * Math.PI * 2, pine: !!pine,
      tint: 0.82 + rnd() * 0.36
    });
  };
  // 1) Waldgürtel um den LAB-Campus: Ringband mit Abfall nach außen,
  //    im Osten zum LAB-Gelände hin dünner. Überwiegend Kiefern.
  {
    const C = W.campusRect;
    let placed = 0;
    for (let i = 0; i < 1400 && placed < 175; i++) {
      const x = C.x0 - 62 + rnd() * (C.x1 - C.x0 + 96);
      const z = C.z0 - 62 + rnd() * (C.z1 - C.z0 + 82);
      if (inRect(x, z, C, 5)) continue;
      const dx = Math.max(C.x0 - x, 0, x - C.x1);
      const dz = Math.max(C.z0 - z, 0, z - C.z1);
      const dist = Math.hypot(dx, dz);
      let accept = 1 - (dist / 96) * 0.5;
      if (x > C.x1 && z > C.z0) accept *= 0.35;
      if (rnd() > accept) continue;
      if (plotOk(x, z)) { push(x, z, rnd() < 0.72); placed++; }
    }
  }
  // 2) Windschutz-Hecken: Bäume in lockeren Reihen entlang der Feldränder.
  for (const [x0, z0, x1, z1] of HEDGE_LINES) {
    const len = Math.hypot(x1 - x0, z1 - z0);
    const ux = (x1 - x0) / len;
    const uz = (z1 - z0) / len;
    for (let d = 4; d < len - 3; d += 6.5 + rnd() * 3.5) {
      const jx = -uz * (rnd() - 0.5) * 5;
      const jz = ux * (rnd() - 0.5) * 5;
      const x = x0 + ux * d + jx;
      const z = z0 + uz * d + jz;
      if (plotOk(x, z)) push(x, z, rnd() < 0.38);
    }
  }
  // 3) Organische Waldblöcke: Ellipsen mit Dichte-Abfall zum Rand,
  //    keine Rechtecke. NW-Block schließt an den Campus-Gürtel an.
  const blobs = [
    { cx: -315, cz: -205, rx: 250, rz: 155, cap: 110, pine: 0.45 },
    { cx: 40, cz: -405, rx: 430, rz: 135, cap: 90, pine: 0.3 },
    { cx: -520, cz: -40, rx: 120, rz: 200, cap: 45, pine: 0.4 },
    { cx: 565, cz: -240, rx: 105, rz: 290, cap: 60, pine: 0.35 },
    { cx: 500, cz: 400, rx: 170, rz: 165, cap: 55, pine: 0.32 },
    { cx: -470, cz: 405, rx: 205, rz: 165, cap: 55, pine: 0.3 }
  ];
  for (const b of blobs) {
    let placed = 0;
    for (let i = 0; i < 2200 && placed < b.cap && trees.length < 790; i++) {
      const x = b.cx + (rnd() * 2 - 1) * b.rx;
      const z = b.cz + (rnd() * 2 - 1) * b.rz;
      const d2 = ((x - b.cx) / b.rx) ** 2 + ((z - b.cz) / b.rz) ** 2;
      if (d2 > 1 || rnd() > 1 - d2 * 0.62) continue;
      if (plotOk(x, z)) { push(x, z, rnd() < b.pine); placed++; }
    }
  }
  // 4) Streu-Bäume als Auffüllung, aber nicht mitten auf den Äckern:
  //    Punkte im Feldinneren werden fast immer verworfen.
  const fields = generateFields();
  const insideField = (x, z) => fields.some(
    (f) => Math.abs(x - f.x) < f.w / 2 - 4 && Math.abs(z - f.z) < f.d / 2 - 4
  );
  let guard = 0;
  while (trees.length < 725 && guard < 12000) {
    guard++;
    const x = -665 + rnd() * 1330;
    const z = -665 + rnd() * 1330;
    if (!plotOk(x, z)) continue;
    if (insideField(x, z) && rnd() < 0.88) continue;
    push(x, z, rnd() < 0.3);
  }
  return trees;
}

/* Niedersachsen-Äcker: grüne und braune Fluren im Raster. */
export function generateFields() {
  const W = HESEPE_WORLD;
  const rnd = mulberry32(13579);
  const palette = [0x6b8a4f, 0x7da05c, 0x5d7a44, 0x8aa864, 0x8a6f4d, 0x77603f, 0xa08b62, 0xa9b36a, 0x74945a];
  const fields = [];
  const blocked = (x, z) => {
    if (inRect(x, z, W.coreRect, 26)) return true;
    if (inRect(x, z, W.campusRect, 14)) return true;
    if (inRect(x, z, W.gewerbeRect, 14)) return true;
    if (Math.abs(x - W.b68X) < 26 || Math.abs(z - W.b218Z) < 24) return true;
    if (Math.abs(x - W.railX) < 24 || Math.abs(x - W.canalX) < 28) return true;
    if (Math.abs(z - 32) < 20 && x > 40) return true;
    if (x > -370 && x < -160 && z > -155 && z < 35) return true;
    if (x > -55 && x < 180 && z > -210 && z < -40) return true;
    if (Math.hypot(x - W.churchX, z - W.churchZ) < 42) return true;
    if (Math.hypot(x - W.schoolX, z - W.schoolZ) < 40) return true;
    return false;
  };
  for (let gx = -700; gx < 700; gx += 92) {
    for (let gz = -700; gz < 700; gz += 74) {
      const cx = gx + 46 + (rnd() - 0.5) * 10;
      const cz = gz + 37 + (rnd() - 0.5) * 10;
      if (rnd() < 0.16 || blocked(cx, cz)) continue;
      fields.push({
        x: Math.round(cx * 10) / 10, z: Math.round(cz * 10) / 10,
        w: Math.round((68 + rnd() * 20) * 10) / 10,
        d: Math.round((52 + rnd() * 16) * 10) / 10,
        color: palette[Math.floor(rnd() * palette.length)]
      });
    }
  }
  return fields;
}

/* Brückenhöhe der B68 über die B218: Rampe, Deck, Rampe. */
export function groundHeightAt(x, z) {
  const W = HESEPE_WORLD;
  if (Math.abs(Number(x) - W.b68X) > 9) return 0;
  const d = Math.abs(Number(z) - W.b218Z);
  if (d >= W.bridgeRampZ) return 0;
  if (d <= W.bridgeDeckHalfZ) return W.bridgeH;
  return W.bridgeH * (W.bridgeRampZ - d) / (W.bridgeRampZ - W.bridgeDeckHalfZ);
}

/* Highway-Verkehr auf B68 und B218: 55–80 km/h, endlose Schleife. */
export function highwayCarsInit() {
  const cars = [];
  const b68 = [
    { u: -620, dir: 1, cruise: 21.5 }, { u: -260, dir: 1, cruise: 17.5 },
    { u: 90, dir: 1, cruise: 19.8 }, { u: 430, dir: 1, cruise: 15.5 },
    { u: -450, dir: -1, cruise: 20.4 }, { u: -60, dir: -1, cruise: 16.8 }
  ];
  const b218 = [
    { u: -560, dir: 1, cruise: 18.4 }, { u: -120, dir: 1, cruise: 15.8 },
    { u: 180, dir: -1, cruise: 20.8 }, { u: 520, dir: -1, cruise: 17.2 }
  ];
  const colors = [0xc8ccd2, 0x8a3324, 0x33526b, 0x7a7f6a, 0xe8e2cc, 0x4a5d23, 0x96406e, 0x5a6b7a, 0xb23a2e, 0x2e5a3a];
  let i = 0;
  for (const s of b68) cars.push({ road: 'B68', u: s.u, dir: s.dir, speed: s.cruise * 0.8, cruise: s.cruise, color: colors[i++ % colors.length], wheelSpin: 0, braking: false });
  for (const s of b218) cars.push({ road: 'B218', u: s.u, dir: s.dir, speed: s.cruise * 0.8, cruise: s.cruise, color: colors[i++ % colors.length], wheelSpin: 0, braking: false });
  return cars;
}
export function highwayCarPos(car) {
  const W = HESEPE_WORLD;
  if (car.road === 'B68') {
    return { x: W.b68X - car.dir * 3.4, z: car.u, y: groundHeightAt(W.b68X - car.dir * 3.4, car.u), yaw: car.dir > 0 ? 0 : Math.PI };
  }
  return { x: car.u, z: W.b218Z + car.dir * 3.4, y: 0, yaw: car.dir > 0 ? Math.PI / 2 : -Math.PI / 2 };
}
export function highwayCarStep(car, dt, blockers) {
  const step = Math.max(0, Number(dt) || 0);
  let target = car.cruise;
  for (const b of blockers || []) {
    const p = highwayCarPos(car);
    const dx = Number(b.x) - p.x;
    const dz = Number(b.z) - p.z;
    const hx = Math.sin(p.yaw);
    const hz = Math.cos(p.yaw);
    const fwd = dx * hx + dz * hz;
    const lat = Math.abs(dx * hz - dz * hx);
    if (fwd > 0 && fwd < 26 && lat < 3.2) {
      const f = Math.max(0, Math.min(1, (fwd - 3) / 18));
      target = Math.min(target, car.cruise * f * f);
    }
  }
  car.braking = target < car.cruise * 0.99;
  car.speed += (target - car.speed) * Math.min(1, step * (target < car.speed ? 2.2 : 0.9));
  car.u += car.dir * car.speed * step;
  car.wheelSpin = (car.wheelSpin || 0) + car.speed * step / 0.34;
  if (car.u > 692) car.u = -692;
  if (car.u < -692) car.u = 692;
  return car;
}

/* LAB-Linienbus: Bahnhof Hesepe (Halt 10 s) zum LAB-Tor (Halt 10 s). */
export const BUS_ROUTE = [
  { x: 338, z: 52 }, { x: 338, z: 32 }, { x: 8, z: 32 }, { x: 4, z: 19 }, { x: HESEPE_WORLD.labStopX, z: HESEPE_WORLD.labStopZ }
];
export const BUS_DWELL_SEC = 10;
export const BUS_SPEED = 11;
function busRouteLengths() {
  const cum = [0];
  for (let i = 1; i < BUS_ROUTE.length; i++) {
    cum.push(cum[i - 1] + Math.hypot(BUS_ROUTE[i].x - BUS_ROUTE[i - 1].x, BUS_ROUTE[i].z - BUS_ROUTE[i - 1].z));
  }
  return cum;
}
export function busPosAt(s) {
  const cum = busRouteLengths();
  const total = cum[cum.length - 1];
  const clamped = Math.max(0, Math.min(total, Number(s) || 0));
  let i = 1;
  while (i < cum.length - 1 && cum[i] < clamped) i++;
  const segLen = Math.max(0.001, cum[i] - cum[i - 1]);
  const t = (clamped - cum[i - 1]) / segLen;
  const a = BUS_ROUTE[i - 1];
  const b = BUS_ROUTE[i];
  return {
    x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t,
    yaw: Math.atan2(b.x - a.x, b.z - a.z), total
  };
}
export function busInit() {
  const total = busRouteLengths().pop();
  return { s: 0, dir: 1, x: BUS_ROUTE[0].x, z: BUS_ROUTE[0].z, yaw: 0, dwellT: BUS_DWELL_SEC, dwellAt: 'bahnhof', total, speed: BUS_SPEED, moving: false };
}
export function busStep(state, dt) {
  const step = Math.max(0, Number(dt) || 0);
  if (state.dwellT > 0) {
    state.dwellT = Math.max(0, state.dwellT - step);
    state.moving = false;
    if (state.dwellT <= 0) state.dir = state.s >= state.total - 0.01 ? -1 : 1;
    return state;
  }
  state.moving = true;
  state.s += state.dir * state.speed * step;
  if (state.s >= state.total) {
    state.s = state.total;
    state.dwellT = BUS_DWELL_SEC;
    state.dwellAt = 'lab';
  } else if (state.s <= 0) {
    state.s = 0;
    state.dwellT = BUS_DWELL_SEC;
    state.dwellAt = 'bahnhof';
  }
  const p = busPosAt(state.s);
  state.x = p.x;
  state.z = p.z;
  state.yaw = state.dir > 0 ? p.yaw : p.yaw + Math.PI;
  return state;
}

/* Regionalzug RB18: Nord–Süd am Bahnhof Hesepe, Halt 8 s. */
export const TRAIN_CFG = { x: HESEPE_WORLD.railX, stopZ: 102, dwellSec: 8, cruise: 24, minZ: -700, maxZ: 730 };
export function trainInit() {
  return { z: -640, speed: TRAIN_CFG.cruise * 0.6, mode: 'run', dwellT: 0, passedStop: false, wheelSpin: 0 };
}
export function trainStep(state, dt) {
  const step = Math.max(0, Number(dt) || 0);
  if (state.mode === 'dwell') {
    state.speed = 0;
    state.dwellT = Math.max(0, state.dwellT - step);
    if (state.dwellT <= 0) { state.mode = 'run'; state.passedStop = true; }
    return state;
  }
  const dist = TRAIN_CFG.stopZ - state.z;
  let target = TRAIN_CFG.cruise;
  if (!state.passedStop) {
    if (dist > 240) target = TRAIN_CFG.cruise;
    else if (dist > 70) target = 13;
    else if (dist > 16) target = 5.5;
    else if (dist > 0.8) target = 2;
    else target = 0;
  }
  const rate = target < state.speed ? 1.4 : 0.55;
  state.speed += (target - state.speed) * Math.min(1, step * rate);
  if (!state.passedStop && dist <= 0.8 && state.z <= TRAIN_CFG.stopZ + 1) {
    state.z = TRAIN_CFG.stopZ;
    state.speed = 0;
    state.mode = 'dwell';
    state.dwellT = TRAIN_CFG.dwellSec;
    return state;
  }
  state.z += state.speed * step;
  state.wheelSpin = (state.wheelSpin || 0) + state.speed * step / 0.45;
  if (state.z > TRAIN_CFG.maxZ) {
    state.z = TRAIN_CFG.minZ;
    state.passedStop = false;
    state.speed = TRAIN_CFG.cruise * 0.6;
  }
  return state;
}

/* Grafik-FX Pfeiler 9 (Web): leuchtende Abend-/Nacht-Scheinwerfer
   (warmweiss) und tiefrote Ruecklichter fuer alle fahrenden Fahrzeuge
   (Highway-Autos B68/B218, LAB-Linienbus, RB18-Zug). Genau 2 kompakte
   InstancedMeshes (Front/Rear), 0 neue PointLights, nur emissive.
   Aktiv nur abends/nachts (hour >= 19 || hour < 6) und draussen;
   tagsueber oder drinnen unsichtbar (0 GPU-Last). */
export const TRAFFIC_LIGHT_CFG = {
  nightStartHour: 19, nightEndHour: 6,
  frontColor: 0xfff4c8, rearColor: 0xf52a24,
  frontEmissiveIntensity: 2.4, rearEmissiveIntensity: 2.2,
  vehicleDims: {
    car: { halfLength: 2.25, frontOffset: 2.31, rearOffset: 2.31, width: 1.5, height: 0.22, depth: 0.08, frontY: 0.95, rearY: 0.95 },
    bus: { halfLength: 5.25, frontOffset: 5.31, rearOffset: 5.31, width: 2.0, height: 0.28, depth: 0.1, frontY: 1.25, rearY: 1.25 },
    train: { halfLength: 21.0, frontOffset: 21.06, rearOffset: 21.06, width: 2.4, height: 0.36, depth: 0.12, frontY: 2.1, rearY: 2.1 }
  }
};
export function trafficNightLightActive(hour, interior) {
  if (interior) return false;
  const n = Number(hour);
  if (!Number.isFinite(n)) return false;
  const h = ((n % 24) + 24) % 24;
  return h >= TRAFFIC_LIGHT_CFG.nightStartHour || h < TRAFFIC_LIGHT_CFG.nightEndHour;
}
function trafficVehicleKind(v) {
  const k = String((v && (v.kind || v.type || v.vehicleKind)) || '').toLowerCase();
  if (k.includes('bus') || k === 'linienbus') return 'bus';
  if (k.includes('train') || k.includes('rb18') || k.includes('zug')) return 'train';
  return 'car';
}
export function trafficVehicleDims(kind) {
  return TRAFFIC_LIGHT_CFG.vehicleDims[trafficVehicleKind({ kind })] || TRAFFIC_LIGHT_CFG.vehicleDims.car;
}
export function computeVehicleLightTransforms(vehicles) {
  if (!Array.isArray(vehicles)) return [];
  const out = [];
  vehicles.forEach((v, idx) => {
    if (!v || typeof v !== 'object') return;
    const kind = trafficVehicleKind(v);
    const dims = trafficVehicleDims(kind);
    let x = Number(v.x); let z = Number(v.z); let y = Number(v.y); let yaw = Number(v.yaw);
    if ((!Number.isFinite(x) || !Number.isFinite(z)) && v.road && Number.isFinite(Number(v.u))) {
      const p = highwayCarPos(v);
      x = p.x; z = p.z; y = p.y; yaw = p.yaw;
    }
    if (kind === 'train' && !Number.isFinite(x)) x = TRAIN_CFG.x;
    if (kind === 'train' && Number.isFinite(z) && v.isTrainState) z -= 21.5;
    if (!Number.isFinite(x)) x = 0;
    if (!Number.isFinite(z)) z = 0;
    if (!Number.isFinite(y)) y = kind === 'train' ? 0.35 : 0;
    if (!Number.isFinite(yaw)) yaw = 0;
    const frontOffset = Number.isFinite(Number(v.frontOffset)) ? Number(v.frontOffset) : dims.frontOffset;
    const rearOffset = Number.isFinite(Number(v.rearOffset)) ? Number(v.rearOffset) : dims.rearOffset;
    const width = Number.isFinite(Number(v.width)) ? Number(v.width) : dims.width;
    const height = Number.isFinite(Number(v.height)) ? Number(v.height) : dims.height;
    const depth = Number.isFinite(Number(v.depth)) ? Number(v.depth) : dims.depth;
    const frontY = Number.isFinite(Number(v.frontY)) ? Number(v.frontY) : dims.frontY;
    const rearY = Number.isFinite(Number(v.rearY)) ? Number(v.rearY) : dims.rearY;
    const sy = Math.sin(yaw); const cy = Math.cos(yaw);
    const front = { x: x + frontOffset * sy, y: y + frontY, z: z + frontOffset * cy, yaw, width, height, depth, offset: frontOffset };
    const rear = { x: x - rearOffset * sy, y: y + rearY, z: z - rearOffset * cy, yaw, width, height, depth, offset: rearOffset };
    out.push({
      id: v.id !== undefined ? v.id : (kind === 'bus' ? 'bus' : kind === 'train' ? 'train' : `car-${idx}`),
      kind, x, y, z, yaw, width, height, depth,
      halfLength: Number.isFinite(Number(v.halfLength)) ? Number(v.halfLength) : dims.halfLength,
      front, rear
    });
  });
  return out;
}
export function createTrafficNightLights(totalVehicles) {
  const count = Math.max(1, Math.floor(Number(totalVehicles) || 0)) || 1;
  const group = new THREE.Group();
  group.name = 'hesepe-traffic-night-lights';
  group.userData.isDynamicEffect = true;
  const frontMat = new THREE.MeshStandardMaterial({
    color: TRAFFIC_LIGHT_CFG.frontColor, emissive: TRAFFIC_LIGHT_CFG.frontColor,
    emissiveIntensity: TRAFFIC_LIGHT_CFG.frontEmissiveIntensity, roughness: 0.4, metalness: 0
  });
  const rearMat = new THREE.MeshStandardMaterial({
    color: TRAFFIC_LIGHT_CFG.rearColor, emissive: TRAFFIC_LIGHT_CFG.rearColor,
    emissiveIntensity: TRAFFIC_LIGHT_CFG.rearEmissiveIntensity, roughness: 0.4, metalness: 0
  });
  const frontMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(1, 1, 1), frontMat, count);
  frontMesh.name = 'hesepe-traffic-headlights';
  const rearMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(1, 1, 1), rearMat, count);
  rearMesh.name = 'hesepe-traffic-taillights';
  for (const m of [frontMesh, rearMesh]) {
    m.userData.isDynamicEffect = true;
    m.frustumCulled = false;
    m.castShadow = false;
    m.receiveShadow = false;
    m.visible = false;
    group.add(m);
  }
  group.userData.vehicleCount = count;
  return { group, frontMesh, headlightMesh: frontMesh, rearMesh, taillightMesh: rearMesh, frontMat, rearMat, headlightMat: frontMat, taillightMat: rearMat, count };
}
export function stepTrafficNightLights(hour, interior, vehicles) {
  const active = trafficNightLightActive(hour, interior);
  const transforms = computeVehicleLightTransforms(vehicles);
  return { active, visible: active, transforms, count: transforms.length, frontCount: transforms.length, rearCount: transforms.length };
}
export function syncTrafficNightLights(lights, hour, interior, vehicles) {
  const step = stepTrafficNightLights(hour, interior, vehicles);
  if (!lights || !lights.frontMesh || !lights.rearMesh) return step;
  const active = step.active;
  lights.frontMesh.visible = active;
  lights.rearMesh.visible = active;
  if (lights.group) lights.group.visible = active;
  if (!active) return step;
  const dummy = new THREE.Object3D();
  const apply = (mesh, key) => {
    const n = Math.min(mesh.count, step.transforms.length);
    for (let i = 0; i < mesh.count; i++) {
      if (i < n) {
        const t = step.transforms[i][key];
        dummy.position.set(t.x, t.y, t.z);
        dummy.rotation.set(0, t.yaw, 0);
        dummy.scale.set(t.width, t.height, t.depth);
      } else {
        dummy.position.set(0, -10, 0);
        dummy.rotation.set(0, 0, 0);
        dummy.scale.set(0.0001, 0.0001, 0.0001);
      }
      dummy.updateMatrix();
      mesh.setMatrixAt(i, dummy.matrix);
    }
    mesh.instanceMatrix.needsUpdate = true;
  };
  apply(lights.frontMesh, 'front');
  apply(lights.rearMesh, 'rear');
  return step;
}

/* Kreisende Vögel über drei Thermiken, nur am Tageshimmel sichtbar. */
export const BIRD_CENTERS = [
  { x: 180, z: 30, r: 55, h: 46 },
  { x: -40, z: -30, r: 38, h: 38 },
  { x: 330, z: 90, r: 48, h: 42 },
  { x: -240, z: -60, r: 62, h: 52 }
];
export function birdsInit() {
  const rnd = mulberry32(424242);
  const birds = [];
  for (let i = 0; i < 14; i++) {
    const c = BIRD_CENTERS[i % BIRD_CENTERS.length];
    birds.push({
      cx: c.x, cz: c.z, r: c.r * (0.55 + rnd() * 0.7), h: c.h + (rnd() - 0.5) * 10,
      phase: rnd() * Math.PI * 2, speed: (0.11 + rnd() * 0.1) * (i % 2 ? 1 : -1),
      wing: 2.2 + rnd() * 1.1, x: c.x, y: c.h, z: c.z, heading: 0, flap: 0
    });
  }
  return birds;
}
export function birdsStep(birds, t) {
  const time = Number(t) || 0;
  for (const b of birds) {
    const a = b.phase + time * b.speed;
    b.x = b.cx + Math.cos(a) * b.r;
    b.z = b.cz + Math.sin(a) * b.r;
    b.y = b.h + Math.sin(time * 0.8 + b.phase * 3) * 1.7;
    b.heading = Math.atan2(Math.cos(a) * Math.sign(b.speed), -Math.sin(a) * Math.sign(b.speed));
    b.flap = Math.sin(time * 6.5 + b.phase * 5) * 0.85;
  }
  return birds;
}

/* ---- Lebendige laendliche Welt: Stichkanal-Binnenschiff, Feld-Traktor
   mit Anhaenger und kreisende Stoerche. Reine, dt-basierte Simulationen
   (dt geclampt [0, 0.1], NaN-sicher, deterministisch ohne DOM); die
   3D-Bauten in buildHesepeWorld spiegeln nur den Zustand. 0 neue
   PointLights: Positions- und Scheinwerferlicht laufen nur ueber
   emissiveIntensity, abends bei hour >= 19 || hour < 6. ---- */
function ruralClampDt(dt) {
  const d = Number(dt);
  return Number.isFinite(d) ? Math.max(0, Math.min(0.1, d)) : 0;
}
export function ruralLightOnAt(hour) {
  const h = Number(hour);
  if (!Number.isFinite(h)) return false;
  const hh = ((h % 24) + 24) % 24;
  return hh >= 19 || hh < 6;
}
function ruralAngleLerp(a, b, t) {
  let d = (Number(b) - Number(a)) % (Math.PI * 2);
  if (!Number.isFinite(d)) return Number(a) || 0;
  if (d > Math.PI) d -= Math.PI * 2;
  if (d < -Math.PI) d += Math.PI * 2;
  return a + d * Math.max(0, Math.min(1, Number(t) || 0));
}

/* ---- Grafik-Detail Pfeiler 2 & 5 (reine Funktionen, ohne DOM):
   Deutsche Fahrbahnmarkierungen als EIN InstancedMesh (gestrichelte
   Mittellinien auf B68, B218, Haupt-/Bahnhofstrasse und der
   Nordstrasse Im Rehhagen plus 2 Zebrastreifen zu je 5 Streifen),
   exakt 0,06 m ueber groundHeightAt. Dazu 3 wehende Fahnenmasten
   (je 2 dt-basierte Segmente, NaN-sicher, Pause im Innenraum) und
   5 Laden-Leuchtreklamen ueber reines emissive (0 neue PointLights,
   tags dezent, abends bei hour >= 19 || hour < 6 warm leuchtend). ---- */
export const ROAD_MARKING_CFG = {
  liftM: 0.06, dashLen: 2.6, dashW: 0.18, thickness: 0.03, dashStep: 9,
  /* Nordstrasse Im Rehhagen (RESIDENTIAL_STREETS reh-nord-4, z = -64):
     ostwaerts vom LAB-Tor Richtung B68 (x = 180). */
  rehNordZ: -64, rehNordX0: -20, rehNordX1: 150,
  /* Zebrastreifen: 5 laengs zur Fahrbahn ausgerichtete Balken je
     Ueberweg (Streifenlaenge 2,8 m, Breite 0,6 m, Raster 1,25 m). */
  zebraStripes: 5, zebraStripeLen: 2.8, zebraStripeW: 0.6, zebraStripePitch: 1.25,
  zebras: [
    /* Vor dem LAB-Haupteingang ueber der Hauptstrasse (z = 32). */
    { id: 'lab', cx: 6, cz: 32 },
    /* Am Ortskern vor der Kirche Hesepe (250, 58) ueber der
       Nordstrasse des Ortskerns (z = 58). */
    { id: 'kirche', cx: 236, cz: 58 }
  ]
};
export function createRoadMarkings() {
  const W = HESEPE_WORLD;
  const C = ROAD_MARKING_CFG;
  const out = [];
  const push = (kind, road, x, z, ry, sx, sz) => {
    out.push({
      kind, road, x, z,
      y: groundHeightAt(x, z) + C.liftM,
      ry, sx, sy: C.thickness, sz
    });
  };
  /* B68 (Nord-Sued, x = 180) inkl. Gewerbe/Sonderposten und Bruecke. */
  for (let z = -690; z <= 690; z += C.dashStep) push('dash', 'B68', W.b68X, z, Math.PI / 2, C.dashLen, C.dashW);
  /* B218 (Ost-West, z = 140) wie bisher. */
  for (let x = -690; x <= 690; x += C.dashStep) push('dash', 'B218', x, W.b218Z, 0, C.dashLen, C.dashW);
  /* Haupt-/Bahnhofstrasse (z = 32): vom LAB ostwaerts zur B68 und
     weiter zum Bahnhof, wie bisher. */
  for (let x = -340; x <= 350; x += 10) push('dash', 'hauptstrasse', x, 32, 0, C.dashLen, C.dashW);
  /* Im Rehhagen: Nordstrasse vom LAB-Tor ostwaerts Richtung B68. */
  for (let x = C.rehNordX0; x <= C.rehNordX1; x += C.dashStep) push('dash', 'rehhagen', x, C.rehNordZ, 0, C.dashLen, C.dashW);
  /* 2 Zebrastreifen zu je 5 weissen Streifen. */
  for (const zb of C.zebras) {
    for (let i = 0; i < C.zebraStripes; i++) {
      const off = (i - (C.zebraStripes - 1) / 2) * C.zebraStripePitch;
      push('zebra', zb.id, zb.cx, zb.cz + off, 0, C.zebraStripeLen, C.zebraStripeW);
    }
  }
  return out;
}

export const FLAG_CFG = {
  poleH: 9, segLen: 1.5, segH: 0.95,
  poles: [
    /* 2 Masten vor dem LAB-Tor (Bushaltestelle HESEPE LAB, 6, 17),
       die LAB-Zufahrt (x = 0) flankierend. */
    { id: 'lab-rot-weiss', label: 'LAB-Tor rot-weiss', x: -7, z: 13, yaw: 0.35, colors: [0xd92b1f, 0xf3e9cf] },
    { id: 'lab-gold-blau', label: 'LAB-Tor gold-blau', x: 12, z: 13, yaw: -0.25, colors: [0xe8b400, 0x2456a6] },
    /* Roter Werbemast vor der Sonderpostenhalle an der B68
       (Halle 248, -28, Westfassade x = 224). */
    { id: 'sonderposten-rot', label: 'Sonderposten Werbeflagge', x: 214, z: -16, yaw: 0.9, colors: [0xd92b1f, 0xb23a2e] }
  ]
};
export function createWavingFlags() {
  return {
    t: 0,
    poles: FLAG_CFG.poles.map((p, pi) => ({
      id: p.id, label: p.label, x: p.x, z: p.z, yaw: p.yaw || 0,
      colors: [...p.colors],
      segments: p.colors.map((color, si) => ({
        si, color,
        phase: pi * 1.7 + si * 0.9,
        rotY: 0, tilt: 0
      }))
    }))
  };
}
/* Sanftes Wiegen: dt-basiert mit geklemmtem Schritt (ruralClampDt,
   NaN-sicher), das aeussere Segment schwingt groesser und mit Versatz
   nach. Im Innenraum pausiert alles (Zustand bleibt unveraendert). */
export function stepWavingFlags(state, dt, inInterior) {
  if (!state || !Array.isArray(state.poles)) return state;
  if (inInterior) return state;
  const step = ruralClampDt(dt);
  if (step === 0) return state;
  state.t = (Number(state.t) || 0) + step;
  for (const p of state.poles) {
    for (const s of p.segments) {
      const amp = s.si === 0 ? 0.16 : 0.3;
      s.rotY = Math.sin(state.t * 2.1 + s.phase) * amp
        + Math.sin(state.t * 3.7 + s.phase * 1.3) * amp * 0.35;
      s.tilt = Math.sin(state.t * 1.6 + s.phase) * 0.06 * (s.si + 1);
    }
  }
  return state;
}

export const SHOP_NEON_CFG = {
  dayIntensity: 0.25, eveningIntensity: 2.4,
  /* Je 1 Leuchtschild-Balken: Sonderposten (Rot, Westfassade der
     Halle), Bank (Gold), Baumarkt (Orange) und Nahversorger (Gruen)
     an den Dorf-Hauptstrassen-Fassaden (z = 32, Fronten z ~ 36,5)
     sowie die Tankstelle (Cyan, Front suedlich z = 28,1). */
  bars: [
    { id: 'sonderposten', label: 'Sonderposten', x: 223.6, y: 6.6, z: -28, w: 0.3, h: 0.9, d: 16, color: 0xff2a1e },
    { id: 'bank', label: 'Sparkasse', x: -19, y: 2.8, z: 36.28, w: 9, h: 0.7, d: 0.3, color: 0xffb400 },
    { id: 'baumarkt', label: 'Baumarkt', x: -5.5, y: 2.8, z: 36.28, w: 10, h: 0.7, d: 0.3, color: 0xff7300 },
    { id: 'nahversorger', label: 'Nahversorger', x: 8, y: 2.8, z: 36.28, w: 9, h: 0.7, d: 0.3, color: 0x2bff5e },
    { id: 'tankstelle', label: 'Tankstelle', x: 20, y: 2.8, z: 28.32, w: 8, h: 0.7, d: 0.3, color: 0x00e5ff }
  ]
};
export function shopNeonIntensityAt(hour) {
  return ruralLightOnAt(hour) ? SHOP_NEON_CFG.eveningIntensity : SHOP_NEON_CFG.dayIntensity;
}
export function createShopNeonBars() {
  return SHOP_NEON_CFG.bars.map((b) => ({ ...b, intensity: SHOP_NEON_CFG.dayIntensity }));
}
/* Setzt nur emissiveIntensity (0 neue PointLights). Traegt ein Eintrag
   ein THREE-Material (.material), wird es direkt gesteuert. */
export function updateShopNeonBars(bars, hour) {
  const intensity = shopNeonIntensityAt(hour);
  for (const b of bars || []) {
    b.intensity = intensity;
    if (b.material) b.material.emissiveIntensity = intensity;
  }
  return intensity;
}

/* ---- LAB-Hof- & Eingangs-Details (Pfeiler 6, reine Layout-Daten):
   4 Beton-Pflanzkuebel mit Bueschen & Blueten, 3 Holzbaenke mit
   dunklen Stahlfuessen, 2 Schaukaesten am LAB-Tor, 2 Fahrradstaender
   und 6 rot-weisse Poller am Gehwegrand der Hauptstrasse (z = 32,
   Nordkante z = 28). Die LAB-Zufahrt (x = 0, 7 m breit, z 9,5..32)
   und die Bulli-Parkzone (GTA_PARK 4,5 / 13,5, r = 4,2 in main.js)
   bleiben vollstaendig frei; die Bushaltestelle HESEPE LAB (6, 17)
   mit ihrem Unterstand (6,6 / 17) wird nicht beruehrt. ---- */
export const COURTYARD_PROP_LAYOUT = {
  axisX: 0, axisLabel: 'LAB-Zufahrt / Tuerachse x = 0',
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  busStop: { x: HESEPE_WORLD.labStopX, z: HESEPE_WORLD.labStopZ },
  shelter: { x: HESEPE_WORLD.labStopX + 0.6, z: HESEPE_WORLD.labStopZ },
  roadZ: 32, roadNorthEdgeZ: 28,
  minAxisClearanceM: 2.5, minBulliClearanceM: 2.5,
  planters: [
    { id: 'gate-west', label: 'Pflanzkuebel LAB-Tor West', x: -6.2, z: 10.5, ry: 0.15, footprintR: 1.1 },
    { id: 'gate-east', label: 'Pflanzkuebel LAB-Tor Ost', x: 11.2, z: 10.5, ry: -0.12, footprintR: 1.1 },
    { id: 'court-west', label: 'Pflanzkuebel Hof Westrand', x: -9.5, z: 21, ry: -0.2, footprintR: 1.1 },
    { id: 'stop-east', label: 'Pflanzkuebel Haltestelle Ost', x: 13.5, z: 24, ry: 0.1, footprintR: 1.1 }
  ],
  benches: [
    { id: 'court-west', label: 'Holzbank Hof West (Blick zum Hof)', x: -8.5, z: 16.5, ry: Math.PI / 2, footprintR: 1.15 },
    { id: 'stop', label: 'Holzbank Bushaltestelle HESEPE LAB', x: 8.8, z: 24.5, ry: 0.15, footprintR: 1.15 },
    { id: 'court-east', label: 'Holzbank Hof Ost (Blick zum Hof)', x: 14.5, z: 15, ry: -Math.PI / 2, footprintR: 1.15 }
  ],
  infoBoards: [
    { id: 'gate-west', label: 'Schaukasten LAB-Tor West', title: 'LAB HESEPE', sub: 'Eingang · Hof · Bushaltestelle', x: -4.8, z: 18.5, ry: 0.3, footprintR: 0.95 },
    { id: 'gate-east', label: 'Schaukasten LAB-Tor Ost', title: 'HESEPE LAB', sub: 'Bus HESEPE LAB · Abfahrt am Hof', x: 15.5, z: 20, ry: -0.35, footprintR: 0.95 }
  ],
  bikeRacks: [
    { id: 'west', label: 'Fahrradstaender Gehweg West', x: -5.5, z: 25.5, ry: 0.12, footprintR: 1 },
    { id: 'east', label: 'Fahrradstaender Gehweg Ost', x: 16.5, z: 25.5, ry: -0.1, footprintR: 1 }
  ],
  bollards: [
    { id: 'w3', label: 'Eingangs-Poller West 3', x: -9, z: 26.8, ry: 0, footprintR: 0.16 },
    { id: 'w2', label: 'Eingangs-Poller West 2', x: -6.5, z: 26.8, ry: 0, footprintR: 0.16 },
    { id: 'w1', label: 'Eingangs-Poller West 1', x: -4.2, z: 26.8, ry: 0, footprintR: 0.16 },
    { id: 'e1', label: 'Eingangs-Poller Ost 1', x: 4.2, z: 26.8, ry: 0, footprintR: 0.16 },
    { id: 'e2', label: 'Eingangs-Poller Ost 2', x: 6.5, z: 26.8, ry: 0, footprintR: 0.16 },
    { id: 'e3', label: 'Eingangs-Poller Ost 3', x: 9, z: 26.8, ry: 0, footprintR: 0.16 }
  ]
};
/* Alle 17 Hof-Props als EINE Gruppe `hesepe-courtyard-props`
   (userData.isDynamicEffect = true, 0 neue PointLights): jedes Prop
   steht exakt auf heightAt(x, z) (Standard: groundHeightAt), die
   Untergruppe traegt kind/id/x/z/ry/groundY in ihren userData. */
export function createCourtyardProps(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const L = COURTYARD_PROP_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-courtyard-props';
  root.userData.isDynamicEffect = true;
  const steel = stdMat(0x2f3437, 0.5, 0.6);
  const soilMat = stdMat(0x4a3826, 1, 0);
  const leafMats = [stdMat(0x3f6b2e), stdMat(0x527a3a), stdMat(0x2f5a28)].map((m) => { m.roughness = 0.95; return m; });
  const flowerMats = [0xff5a7a, 0xffd23f, 0xf3e9cf, 0xff7a1a].map((c) => stdMat(c, 0.6, 0));
  const greenFrame = stdMat(0x1f4630, 0.55, 0.25);
  const gold = stdMat(0xc9a227, 0.35, 0.7);
  const redMat = stdMat(0xc23b2a, 0.5, 0.1);
  const whiteMat = stdMat(0xf0ead8, 0.7, 0);
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 10) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  const propGroup = (kind, def, prefix) => {
    const g = new THREE.Group();
    g.name = `${prefix}-${def.id}`;
    const gy = hAt(def.x, def.z);
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = { isCourtyardProp: true, kind, id: def.id, x: def.x, z: def.z, ry: def.ry || 0, groundY: gy };
    root.add(g);
    return g;
  };
  const bushGeo = new THREE.IcosahedronGeometry(0.44, 1);
  const flowerGeo = new THREE.SphereGeometry(0.09, 8, 6);
  L.planters.forEach((def, idx) => {
    const g = propGroup('planter', def, 'courtyard-planter');
    part(g, 1.9, 0.55, 0.95, HM.concrete, 0, 0.275, 0).name = `courtyard-planter-${def.id}-pot`;
    part(g, 2.02, 0.1, 1.07, HM.concreteDark, 0, 0.59, 0).name = `courtyard-planter-${def.id}-rim`;
    part(g, 1.72, 0.07, 0.78, soilMat, 0, 0.63, 0).name = `courtyard-planter-${def.id}-soil`;
    [-0.55, 0, 0.55].forEach((bx, bi) => {
      const bush = new THREE.Mesh(bushGeo, leafMats[(idx + bi) % leafMats.length]);
      bush.name = `courtyard-planter-${def.id}-bush${bi}`;
      bush.position.set(bx, 0.92, (bi - 1) * 0.08);
      bush.scale.set(1, 0.82, 1);
      bush.castShadow = true;
      g.add(bush);
    });
    for (let f = 0; f < 6; f++) {
      const fl = new THREE.Mesh(flowerGeo, flowerMats[(idx + f) % flowerMats.length]);
      fl.name = `courtyard-planter-${def.id}-flower${f}`;
      fl.position.set(-0.7 + f * 0.28, 1.12 + ((f + idx) % 2) * 0.12, (((f * 37 + idx * 13) % 5) - 2) * 0.11);
      g.add(fl);
    }
  });
  L.benches.forEach((def) => {
    const g = propGroup('bench', def, 'courtyard-bench');
    [-0.16, 0, 0.16].forEach((sz, si) => {
      part(g, 2, 0.05, 0.13, HM.wood, 0, 0.45, sz).name = `courtyard-bench-${def.id}-seat${si}`;
    });
    [0.74, 0.94].forEach((by, bi) => {
      const back = part(g, 2, 0.14, 0.05, HM.wood, 0, by, -0.3);
      back.rotation.x = -0.1;
      back.name = `courtyard-bench-${def.id}-back${bi}`;
    });
    for (const sx of [-0.85, 0.85]) {
      for (const sz of [-0.22, 0.22]) {
        part(g, 0.08, 0.45, 0.08, steel, sx, 0.225, sz).name = `courtyard-bench-${def.id}-leg`;
      }
      part(g, 0.1, 0.06, 0.62, steel, sx, 0.03, 0).name = `courtyard-bench-${def.id}-foot`;
      const post = part(g, 0.08, 0.55, 0.08, steel, sx, 0.72, -0.3);
      post.rotation.x = -0.1;
      post.name = `courtyard-bench-${def.id}-backpost`;
    }
  });
  L.infoBoards.forEach((def) => {
    const g = propGroup('infoBoard', def, 'courtyard-board');
    for (const sx of [-0.68, 0.68]) {
      part(g, 0.09, 1.5, 0.09, greenFrame, sx, 0.75, 0).name = `courtyard-board-${def.id}-post`;
    }
    part(g, 1.7, 1.15, 0.07, greenFrame, 0, 1.62, 0).name = `courtyard-board-${def.id}-frame`;
    part(g, 1.8, 0.1, 0.1, gold, 0, 2.22, 0).name = `courtyard-board-${def.id}-trim-top`;
    part(g, 1.8, 0.08, 0.1, gold, 0, 1.02, 0).name = `courtyard-board-${def.id}-trim-bottom`;
    const cap = part(g, 1.84, 0.07, 0.26, greenFrame, 0, 2.32, 0.02);
    cap.rotation.x = 0.18;
    cap.name = `courtyard-board-${def.id}-cap`;
    const sheet = canvasPanel(1.45, 0.88, 512, 320, 0xf3ecd8, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#f3ecd8';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.fillStyle = '#1f4630';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.font = '900 64px "Red Hat Display", Arial, sans-serif';
      ctx.fillText(def.title, Wp / 2, 78);
      ctx.fillStyle = '#c9a227';
      ctx.fillRect(56, 122, Wp - 112, 8);
      ctx.fillStyle = '#6b5a33';
      ctx.font = '700 34px "Red Hat Text", Arial, sans-serif';
      ctx.fillText(def.sub, Wp / 2, 168);
      ctx.fillStyle = '#b8ab84';
      for (let li = 0; li < 3; li++) ctx.fillRect(64, 212 + li * 32, Wp - 128 - li * 60, 12);
    });
    sheet.name = `courtyard-board-${def.id}-sheet`;
    sheet.position.set(0, 1.62, 0.045);
    g.add(sheet);
  });
  const hoopGeo = new THREE.TorusGeometry(0.55, 0.045, 8, 20, Math.PI);
  const railGeo = new THREE.CylinderGeometry(0.035, 0.035, 2, 8);
  L.bikeRacks.forEach((def) => {
    const g = propGroup('bikeRack', def, 'courtyard-rack');
    [-0.7, 0, 0.7].forEach((hx, hi) => {
      const hoop = new THREE.Mesh(hoopGeo, HM.guard);
      hoop.name = `courtyard-rack-${def.id}-hoop${hi}`;
      hoop.rotation.y = Math.PI / 2;
      hoop.position.set(hx, 0.02, 0);
      hoop.castShadow = true;
      g.add(hoop);
    });
    for (const sz of [-0.55, 0.55]) {
      const rail = new THREE.Mesh(railGeo, steel);
      rail.name = `courtyard-rack-${def.id}-rail`;
      rail.rotation.z = Math.PI / 2;
      rail.position.set(0, 0.04, sz);
      g.add(rail);
    }
  });
  L.bollards.forEach((def) => {
    const g = propGroup('bollard', def, 'courtyard-bollard');
    cyl(g, 0.13, 0.15, 0.09, steel, 0, 0.045, 0).name = `courtyard-bollard-${def.id}-base`;
    cyl(g, 0.09, 0.09, 0.8, whiteMat, 0, 0.49, 0, 12).name = `courtyard-bollard-${def.id}-body`;
    cyl(g, 0.096, 0.096, 0.24, redMat, 0, 0.66, 0, 12).name = `courtyard-bollard-${def.id}-band`;
    const capTop = new THREE.Mesh(new THREE.SphereGeometry(0.095, 10, 8), steel);
    capTop.name = `courtyard-bollard-${def.id}-cap`;
    capTop.position.set(0, 0.9, 0);
    capTop.scale.set(1, 0.6, 1);
    capTop.castShadow = true;
    g.add(capTop);
  });
  root.userData.propCount = root.children.length;
  return root;
}

/* Grafik-Detail Pfeiler 10+11 (Web): rustikale Niedersachsen-Weidezaeune
   und Wallhecken auf den Ackerfluren (Nord/Sued neben Im Rehhagen und
   dem LAB-Campus) plus liebevolle LAB-Hallen-Innenraum-Details (Decken-
   Lichtbaender, Wand-Aushangtafeln, Bodenlaeufer, Zimmerpflanzen).
   Draussen genau 2 kompakte InstancedMeshes (Holzpfosten/Querbalken,
   Heckenbloecke); jede Gruppe traegt userData.isDynamicEffect = true,
   damit das statische Mesh-Budget unveraendert bleibt. 0 neue
   PointLights — die Deckenbaender leuchten nur ueber emissive #fff6dc.
   Die Hallen-Masse stammen aus main.js (buildWorld: Boden 28,4 x 16,4 m,
   FLOOR_Y 0,12, Fliesen 0,172, Waende x +-14,15 / z -8,15, Spawn 0/5,4). */
export const RURAL_FENCE_CFG = {
  fenceCount: 24, hedgeCount: 12,
  segLen: 12, postsPerSeg: 4, postH: 1.25, postSinkM: 0.15,
  railHeights: [0.55, 0.95],
  hedgeLen: 26, hedgeH: 1.15, hedgeW: 1.5, hedgeSinkM: 0.15,
  hedgeCrownH: 0.5, hedgeCrownW: 1.05,
  minRoadClearM: 6, minBuildingClearM: 6
};
/* 24 rustikale Holz-Weidezaun-Segmente (je 12 m): Nordflur z = -215
   noerdlich der Rehhagen-Nordstrassen (12), Suedwest-Flur z = 64 (6)
   und Sued-Flur z = 95 (6) — alle exakt auf groundHeightAt und mit
   >= 6 m Abstand zu Fahrbahnen und Gebaeuden. */
export const PASTURE_FENCE_SEGMENTS = [
  ...[-165, -135, -105, -75, -45, -15, 15, 45, 75, 105, 135, 155].map((x, i) => ({
    id: `nord-${i + 1}`, label: `Weidezaun Nordflur ${i + 1}`, x, z: -215, ry: 0, len: RURAL_FENCE_CFG.segLen
  })),
  ...[-315, -285, -255, -225, -195, -165].map((x, i) => ({
    id: `suedwest-${i + 1}`, label: `Weidezaun Suedwest-Flur ${i + 1}`, x, z: 64, ry: 0, len: RURAL_FENCE_CFG.segLen
  })),
  ...[-120, -90, -60, -30, 0, 30].map((x, i) => ({
    id: `sued-${i + 1}`, label: `Weidezaun Suedflur ${i + 1}`, x, z: 95, ry: 0, len: RURAL_FENCE_CFG.segLen
  }))
];
/* 12 niedersaechsische Wallhecken-Abschnitte (je 26 m) entlang der
   Feld- und Grundstuecksgrenzen: Nordflur z = -250 (5), Westgrenze
   x = -360 (3), Suedgrenze z = 185 (3) und Ostflur x = 420 (1). */
export const WALL_HEDGE_SECTIONS = [
  { id: 'nord-1', label: 'Wallhecke Nordflur West', x: -200, z: -250, ry: 0, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'nord-2', label: 'Wallhecke Nordflur -120', x: -120, z: -250, ry: 0, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'nord-3', label: 'Wallhecke Nordflur -40', x: -40, z: -250, ry: 0, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'nord-4', label: 'Wallhecke Nordflur 40', x: 40, z: -250, ry: 0, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'nord-5', label: 'Wallhecke Nordflur Ost', x: 120, z: -250, ry: 0, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'west-1', label: 'Wallhecke Westgrenze Nord', x: -360, z: -100, ry: Math.PI / 2, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'west-2', label: 'Wallhecke Westgrenze Mitte', x: -360, z: -20, ry: Math.PI / 2, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'west-3', label: 'Wallhecke Westgrenze Sued', x: -360, z: 60, ry: Math.PI / 2, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'sued-1', label: 'Wallhecke Suedgrenze West', x: -200, z: 185, ry: 0, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'sued-2', label: 'Wallhecke Suedgrenze Mitte', x: -80, z: 185, ry: 0, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'sued-3', label: 'Wallhecke Suedgrenze Ost', x: 40, z: 185, ry: 0, len: RURAL_FENCE_CFG.hedgeLen },
  { id: 'ost-1', label: 'Wallhecke Ostflur', x: 420, z: -40, ry: Math.PI / 2, len: RURAL_FENCE_CFG.hedgeLen }
];
/* Zaun-Holz und Heckenbloecke als genau 2 kompakte InstancedMeshes in
   EINER Gruppe `hesepe-rural-fences-hedges` (isDynamicEffect): je
   Weidezaun-Segment 4 Pfosten + 2 Querbalken (6 Instanzen), je
   Wallhecke Wallbank + Heckenkrone (2 Instanzen). Jedes Teil steht
   exakt auf heightAt (Standard: groundHeightAt). */
export function createRuralFencesAndHedges(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = RURAL_FENCE_CFG;
  const root = new THREE.Group();
  root.name = 'hesepe-rural-fences-hedges';
  root.userData.isDynamicEffect = true;
  const dummy = new THREE.Object3D();
  const woodMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(1, 1, 1),
    stdMat(0x7a5a38, 0.95, 0),
    PASTURE_FENCE_SEGMENTS.length * (C.postsPerSeg + C.railHeights.length)
  );
  woodMesh.name = 'hesepe-pasture-fences';
  woodMesh.userData.isDynamicEffect = true;
  woodMesh.frustumCulled = false;
  woodMesh.castShadow = true;
  woodMesh.receiveShadow = true;
  let idx = 0;
  const fenceGroundY = [];
  for (const seg of PASTURE_FENCE_SEGMENTS) {
    const gy = hAt(seg.x, seg.z);
    fenceGroundY.push(gy);
    const ux = Math.cos(seg.ry);
    const uz = -Math.sin(seg.ry);
    for (let p = 0; p < C.postsPerSeg; p++) {
      const lx = -seg.len / 2 + (seg.len * p) / (C.postsPerSeg - 1);
      dummy.position.set(seg.x + ux * lx, gy + C.postH / 2 - C.postSinkM, seg.z + uz * lx);
      dummy.rotation.set(0, seg.ry, 0);
      dummy.scale.set(0.14, C.postH, 0.14);
      dummy.updateMatrix();
      woodMesh.setMatrixAt(idx++, dummy.matrix);
    }
    for (const rh of C.railHeights) {
      dummy.position.set(seg.x, gy + rh, seg.z);
      dummy.rotation.set(0, seg.ry, 0);
      dummy.scale.set(seg.len + 0.3, 0.09, 0.05);
      dummy.updateMatrix();
      woodMesh.setMatrixAt(idx++, dummy.matrix);
    }
  }
  woodMesh.instanceMatrix.needsUpdate = true;
  const hedgeMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(1, 1, 1),
    stdMat(0xffffff, 0.95, 0),
    WALL_HEDGE_SECTIONS.length * 2
  );
  hedgeMesh.name = 'hesepe-wall-hedges';
  hedgeMesh.userData.isDynamicEffect = true;
  hedgeMesh.frustumCulled = false;
  hedgeMesh.castShadow = true;
  hedgeMesh.receiveShadow = true;
  const bankGreens = [0x3f5a2e, 0x496636, 0x35502a, 0x52703c].map((c) => new THREE.Color(c));
  const crownGreens = [0x527a3a, 0x5d8342, 0x496636, 0x638c46].map((c) => new THREE.Color(c));
  const hedgeGroundY = [];
  WALL_HEDGE_SECTIONS.forEach((sec, i) => {
    const gy = hAt(sec.x, sec.z);
    hedgeGroundY.push(gy);
    dummy.position.set(sec.x, gy + C.hedgeH / 2 - C.hedgeSinkM, sec.z);
    dummy.rotation.set(0, sec.ry, 0);
    dummy.scale.set(sec.len, C.hedgeH, C.hedgeW);
    dummy.updateMatrix();
    hedgeMesh.setMatrixAt(i * 2, dummy.matrix);
    hedgeMesh.setColorAt(i * 2, bankGreens[i % bankGreens.length]);
    dummy.position.set(sec.x, gy + (C.hedgeH - C.hedgeSinkM) + C.hedgeCrownH / 2 - 0.08, sec.z);
    dummy.rotation.set(0, sec.ry, 0);
    dummy.scale.set(sec.len * 0.94, C.hedgeCrownH, C.hedgeCrownW);
    dummy.updateMatrix();
    hedgeMesh.setMatrixAt(i * 2 + 1, dummy.matrix);
    hedgeMesh.setColorAt(i * 2 + 1, crownGreens[i % crownGreens.length]);
  });
  hedgeMesh.instanceMatrix.needsUpdate = true;
  if (hedgeMesh.instanceColor) hedgeMesh.instanceColor.needsUpdate = true;
  root.add(woodMesh);
  root.add(hedgeMesh);
  root.userData.fenceSegments = PASTURE_FENCE_SEGMENTS.length;
  root.userData.hedgeSections = WALL_HEDGE_SECTIONS.length;
  root.userData.woodInstances = woodMesh.count;
  root.userData.hedgeInstances = hedgeMesh.count;
  root.userData.fenceGroundY = fenceGroundY;
  root.userData.hedgeGroundY = hedgeGroundY;
  return root;
}

/* Grafik-Detail Pfeiler 12 (Web): 6 deutsche Glasdach-Bushaltestellen-
   Haeuschen an den 6 Schnellreise-Haltestellen
   (HESEPE_FASTTRAVEL_STOPS) als EINE Gruppe `hesepe-bus-shelters`
   (userData.isDynamicEffect = true, 0 neue PointLights): leicht
   blaeulich getoentes Glasdach (y = ground + 2,55 m) und
   Glas-Rueckwand, 3 Anthrazit-Stahlpfosten, warme Holz-Sitzbank,
   gelb-gruener H-Haltestellenmast mit weissem Fahrplan-Kasten und
   gelbem H-Schild. Das Schild leuchtet nur ueber emissive (tags
   dezent 0,25, abends bei hour >= 19 || hour < 6 kraeftig 2,2) und
   strahlt nachts aus der Ferne sichtbarer als jede Tafel.
   5 Haeuschen stehen 4,5..5,2 m abseits ihres Stop-Punktes, frei von
   Fahrbahn, LAB-Zufahrt und Bulli-Parkzone (4,5 / 13,5, r = 4,2).
   Ausnahme sonderposten: der Stop-Punkt (248, -24) liegt in der
   48 x 26 m grossen Sonderpostenhalle (248, -28), in deren
   8-m-Umkreis kein freier Platz existiert — das Haeuschen steht
   deshalb an der freien Nordseite der Halle (248, -13,2), 10,8 m
   vom Stop-Punkt und 1 m vor der Hallenwand. */
export const BUS_SHELTER_CFG = {
  roofY: 2.55, width: 4.4, depth: 1.6,
  postColor: 0x2e3236, glassColor: 0x9fc4d8, glassOpacity: 0.42,
  benchColor: 0x9a6a3d, mastColor: 0xb7c93a, signColor: 0xffd800,
  dayIntensity: 0.25, nightIntensity: 2.2,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 }
};
export const BUS_SHELTER_LAYOUT = [
  { id: 'lab', stopId: 'lab', label: 'HESEPE LAB', x: 14.5, z: 21, ry: 0, offsetM: 4.5, roadLabel: 'Bahnhofstrasse z = 32' },
  { id: 'rehhagen', stopId: 'rehhagen', label: 'IM REHHAGEN', x: -260, z: -83.2, ry: 0, offsetM: 5.2, roadLabel: 'Rehhagen-Weststrasse z = -78' },
  { id: 'sonderposten', stopId: 'sonderposten', label: 'B68 SONDERPOSTEN', x: 248, z: -13.2, ry: Math.PI, offsetM: 10.8, roadLabel: 'Sonderpostenhalle Nordseite' },
  { id: 'anschluss', stopId: 'anschluss', label: 'B68/B218 ANSCHLUSS', x: 202.5, z: 152, ry: Math.PI, offsetM: 4.5, roadLabel: 'B218 z = 140' },
  { id: 'kirche', stopId: 'kirche', label: 'HESEPE KIRCHE', x: 239.5, z: 51.5, ry: -Math.PI / 2, offsetM: 4.53, roadLabel: 'Ortskern Weststrasse x = 214' },
  { id: 'bahnhof', stopId: 'bahnhof', label: 'BAHNHOF HESEPE', x: 345.5, z: 44, ry: -Math.PI / 2, offsetM: 4.5, roadLabel: 'Bahnhofstrasse x = 335' }
];
export function busShelterSignIntensityAt(hour) {
  return ruralLightOnAt(hour) ? BUS_SHELTER_CFG.nightIntensity : BUS_SHELTER_CFG.dayIntensity;
}
/* Alle 6 Haeuschen als EINE Gruppe `hesepe-bus-shelters`
   (userData.isDynamicEffect = true, 0 neue PointLights): jedes
   Haeuschen steht exakt auf heightAt(x, z) (Standard:
   groundHeightAt), das Glasdach liegt bei groundY + 2,55 m, die
   Untergruppe traegt id/stopId/x/z/ry/groundY/roofY/offsetM in
   ihren userData. Das gelbe H-Schild ist ein MeshStandardMaterial
   mit emissive (Canvas-H-Textur, wenn DOM vorhanden) — die
   Intensitaet setzt updateBusShelterSigns. */
export function createGermanBusShelters(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = BUS_SHELTER_CFG;
  const root = new THREE.Group();
  root.name = 'hesepe-bus-shelters';
  root.userData.isDynamicEffect = true;
  const steel = stdMat(C.postColor, 0.45, 0.6);
  const benchWood = stdMat(C.benchColor, 0.8, 0);
  const mastMat = stdMat(C.mastColor, 0.5, 0.25);
  const whiteMat = stdMat(0xf4f1e6, 0.6, 0);
  const glassMat = new THREE.MeshStandardMaterial({
    color: C.glassColor, roughness: 0.12, metalness: 0.1,
    transparent: true, opacity: C.glassOpacity, side: THREE.DoubleSide
  });
  const makeSignMat = () => {
    let map = null;
    if (typeof document !== 'undefined' && document.createElement) {
      const c = document.createElement('canvas');
      c.width = 256;
      c.height = 256;
      const g2 = c.getContext('2d');
      g2.fillStyle = '#ffd800';
      g2.fillRect(0, 0, 256, 256);
      g2.strokeStyle = '#111111';
      g2.lineWidth = 10;
      g2.strokeRect(8, 8, 240, 240);
      g2.fillStyle = '#111111';
      g2.font = '900 185px "Red Hat Display", Arial, sans-serif';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.fillText('H', 128, 140);
      map = new THREE.CanvasTexture(c);
      map.colorSpace = THREE.SRGBColorSpace;
      map.anisotropy = 4;
    }
    const params = {
      color: map ? 0xffffff : C.signColor,
      emissive: new THREE.Color(C.signColor),
      emissiveIntensity: C.dayIntensity, roughness: 0.4, metalness: 0
    };
    if (map) { params.map = map; params.emissiveMap = map; }
    return new THREE.MeshStandardMaterial(params);
  };
  const signMats = [];
  for (const def of BUS_SHELTER_LAYOUT) {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = `bus-shelter-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry;
    const signMat = makeSignMat();
    signMats.push(signMat);
    g.userData = {
      isBusShelter: true, kind: 'busShelter', id: def.id, stopId: def.stopId,
      label: def.label, x: def.x, z: def.z, ry: def.ry, groundY: gy,
      roofY: gy + C.roofY, offsetM: def.offsetM, signMaterial: signMat
    };
    /* 3 Anthrazit-Stahlpfosten an der Rueckwand + Dachbalken. */
    [-2.05, 0, 2.05].forEach((px, pi) => {
      boxMesh(g, 0.12, C.roofY, 0.12, steel, px, C.roofY / 2, -0.7)
        .name = `bus-shelter-${def.id}-post${pi}`;
    });
    for (const sx of [-2.05, 2.05]) {
      boxMesh(g, 0.1, 0.1, 1.75, steel, sx, C.roofY - 0.05, 0.05)
        .name = `bus-shelter-${def.id}-beam`;
    }
    boxMesh(g, 4.6, 0.09, 0.12, steel, 0, C.roofY - 0.08, 0.85)
      .name = `bus-shelter-${def.id}-rail-front`;
    boxMesh(g, 4.6, 0.09, 0.12, steel, 0, C.roofY - 0.08, -0.7)
      .name = `bus-shelter-${def.id}-rail-back`;
    /* Leicht blaeulich getoentes Glasdach (Mitte y = ground + 2,55)
       und Glas-Rueckwand. */
    const roof = boxMesh(g, 4.6, 0.06, 1.9, glassMat, 0, C.roofY, 0.05);
    roof.name = `bus-shelter-${def.id}-roof`;
    roof.castShadow = false;
    const backGlass = boxMesh(g, 4.3, 1.9, 0.05, glassMat, 0, 1.3, -0.75);
    backGlass.name = `bus-shelter-${def.id}-backglass`;
    backGlass.castShadow = false;
    /* Warme Holz-Sitzbank an der Rueckwand. */
    boxMesh(g, 3.4, 0.07, 0.52, benchWood, 0, 0.45, -0.38)
      .name = `bus-shelter-${def.id}-bench-seat`;
    const benchBack = boxMesh(g, 3.4, 0.42, 0.05, benchWood, 0, 0.84, -0.64);
    benchBack.rotation.x = -0.12;
    benchBack.name = `bus-shelter-${def.id}-bench-back`;
    for (const lx of [-1.5, 1.5]) {
      boxMesh(g, 0.09, 0.45, 0.5, steel, lx, 0.225, -0.38)
        .name = `bus-shelter-${def.id}-bench-leg`;
    }
    /* Weisser Fahrplan-Kasten an der Rueckwand (rechte Seite). */
    boxMesh(g, 0.66, 0.94, 0.07, whiteMat, 1.55, 1.55, -0.66)
      .name = `bus-shelter-${def.id}-timetable-case`;
    const sheet = canvasPanel(0.54, 0.82, 256, 384, 0xf4f1e6, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#f4f1e6';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.fillStyle = '#1d7a52';
      ctx.fillRect(0, 0, Wp, 64);
      ctx.fillStyle = '#ffffff';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.font = '900 34px "Red Hat Display", Arial, sans-serif';
      ctx.fillText('FAHRPLAN', Wp / 2, 34);
      ctx.fillStyle = '#111111';
      ctx.font = '800 30px "Red Hat Display", Arial, sans-serif';
      ctx.fillText(def.label, Wp / 2, 102);
      ctx.fillStyle = '#b8ab84';
      for (let li = 0; li < 6; li++) ctx.fillRect(28, 150 + li * 34, Wp - 56 - (li % 3) * 36, 10);
      ctx.fillStyle = '#1d7a52';
      ctx.font = '700 22px "Red Hat Text", Arial, sans-serif';
      ctx.fillText('B · Schnellreise', Wp / 2, Hp - 24);
    });
    sheet.name = `bus-shelter-${def.id}-timetable-sheet`;
    sheet.position.set(1.55, 1.55, -0.615);
    g.add(sheet);
    /* Gelb-gruener H-Haltestellenmast vorn rechts am Haeuschen. */
    boxMesh(g, 0.3, 0.12, 0.3, steel, 2.75, 0.06, 0.55)
      .name = `bus-shelter-${def.id}-mast-base`;
    const mast = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.06, 3.1, 10), mastMat);
    mast.name = `bus-shelter-${def.id}-mast`;
    mast.position.set(2.75, 1.55, 0.55);
    mast.castShadow = true;
    g.add(mast);
    /* Gelbes H-Schild (emissive) oben auf dem Mast. */
    const sign = boxMesh(g, 0.85, 0.85, 0.05, signMat, 2.75, 2.55, 0.55);
    sign.name = `bus-shelter-${def.id}-hsign`;
    sign.castShadow = false;
    sign.userData = { isBusShelterSign: true, kind: 'hsign', id: def.id, stopId: def.stopId };
    root.add(g);
  }
  root.userData.shelterCount = BUS_SHELTER_LAYOUT.length;
  root.userData.signCount = signMats.length;
  root.userData.signMaterials = signMats;
  return root;
}
/* Schaltet alle H-Schilder eines Haeuschen-Baums (Gruppe, Array oder
   Einzel-Haeuschen) auf Tag (0,25) oder Abend/Nacht (2,2) um.
   Rueckgabe: Anzahl umgeschalteter Schilder. Ohne Baum: 0. */
export function updateBusShelterSigns(shelters, hour) {
  const intensity = busShelterSignIntensityAt(hour);
  let updated = 0;
  const apply = (o) => {
    if (o && o.userData && o.userData.isBusShelterSign && o.material
      && 'emissiveIntensity' in o.material) {
      o.material.emissiveIntensity = intensity;
      updated++;
    }
  };
  if (Array.isArray(shelters)) {
    for (const s of shelters) if (s && typeof s.traverse === 'function') s.traverse(apply);
  } else if (shelters && typeof shelters.traverse === 'function') {
    shelters.traverse(apply);
  }
  return updated;
}

/* ---- Grafik-Detail Pfeiler 14 (Web): deutsche Strassenrand-Sicherheit
   als EINE Gruppe `hesepe-roadside-safety` (userData.isDynamicEffect
   = true, 0 neue PointLights): 20 verzinkte Stahl-Leitplanken-Segmente
   (1 InstancedMesh inkl. je 2 Pfosten) beidseits der B68-Bruecke an den
   Rampen (x = 180 +- 8,2 m, bündig zu den vorhandenen Ansatz-Leitplanken
   bei +- 8,2 m, Mitte exakt auf groundHeightAt + 0,72 m, auf den Rampen
   dem Hoehenprofil geneigt), 20 klassische Leitpfosten entlang Im
   Rehhagen (Nordstrasse z = -64, je 10 links/rechts bei +- 4,6 m) mit
   20 Reflektor-Kappen (weiss suedseitig, amber nordseitig; emissive
   tags dezent 0,2, abends bei hour >= 19 || hour < 6 kraeftig 2,0) und
   6 gelb-schwarze Kurven-Richtungstafeln an der Einmuendung
   Im Rehhagen / B68 sowie an den 4 Rampen der 2-Ohren-Anschlussstelle
   B68/B218 (HESEPE_EARS). Alles steht exakt auf heightAt (Standard:
   groundHeightAt) und abseits von Fahrbahnmitten, LAB-Zufahrt
   (x = 0, z 10..32) und Bulli-Parkzone (4,5 / 13,5, r = 4,2). ---- */
export const ROADSIDE_SAFETY_CFG = {
  railY: 0.72, railLen: 3.2, railH: 0.32, railThick: 0.09, railOffsetM: 8.2,
  railColor: 0xb9bfc6, railRoughness: 0.38, railMetalness: 0.85,
  postOffsetM: 4.6, rehNordZ: -64, postH: 1.05, postW: 0.18, bandH: 0.2, bandY: 0.84,
  postColor: 0xf2f0e6, bandColor: 0x1d1d20,
  reflectorWhite: 0xffffff, reflectorAmber: 0xffb020, reflectorY: 0.97,
  dayIntensity: 0.2, nightIntensity: 2.0,
  signPostH: 2.6, signPanelW: 1.7, signPanelH: 0.92, signPanelY: 2.05,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 }
};
const roadsideRailSegs = [];
for (const side of [-1, 1]) {
  const sideId = side < 0 ? 'west' : 'ost';
  const rx = 180 + side * ROADSIDE_SAFETY_CFG.railOffsetM;
  for (let i = 0; i < 5; i++) {
    roadsideRailSegs.push({
      id: `${sideId}-rampe-nord-${i + 1}`, label: `B68-Leitplanke Rampe Nord ${sideId} ${i + 1}`,
      x: rx, z: 107.6 + i * ROADSIDE_SAFETY_CFG.railLen, ry: Math.PI / 2,
      len: ROADSIDE_SAFETY_CFG.railLen, side: sideId, ramp: 'nord'
    });
  }
  for (let i = 0; i < 5; i++) {
    roadsideRailSegs.push({
      id: `${sideId}-rampe-sued-${i + 1}`, label: `B68-Leitplanke Rampe Sued ${sideId} ${i + 1}`,
      x: rx, z: 159.6 + i * ROADSIDE_SAFETY_CFG.railLen, ry: Math.PI / 2,
      len: ROADSIDE_SAFETY_CFG.railLen, side: sideId, ramp: 'sued'
    });
  }
}
const roadsideDelineatorPosts = [];
for (let i = 0; i < 10; i++) {
  const x = -12 + i * 16;
  roadsideDelineatorPosts.push({
    id: `nord-${i + 1}`, label: `Leitpfosten Im Rehhagen Nord ${i + 1}`,
    x, z: ROADSIDE_SAFETY_CFG.rehNordZ - ROADSIDE_SAFETY_CFG.postOffsetM,
    side: 'nord', reflector: 'amber'
  });
}
for (let i = 0; i < 10; i++) {
  const x = -12 + i * 16;
  roadsideDelineatorPosts.push({
    id: `sued-${i + 1}`, label: `Leitpfosten Im Rehhagen Sued ${i + 1}`,
    x, z: ROADSIDE_SAFETY_CFG.rehNordZ + ROADSIDE_SAFETY_CFG.postOffsetM,
    side: 'sued', reflector: 'weiss'
  });
}
export const ROADSIDE_SAFETY_LAYOUT = {
  guardrails: roadsideRailSegs,
  posts: roadsideDelineatorPosts,
  signs: [
    { id: 'rehhagen-nord', label: 'Kurve Im Rehhagen / B68 Nord', x: 164, z: -70.6, ry: 0.88, chevrons: 'rechts' },
    { id: 'rehhagen-sued', label: 'Kurve Im Rehhagen / B68 Sued', x: 164, z: -57.4, ry: 2.26, chevrons: 'links' },
    { id: 'ear-sw-1', label: 'Kurve Anschlussstelle Suedwest Rampe B68', x: 163, z: 164, ry: 2.38, chevrons: 'rechts' },
    { id: 'ear-sw-2', label: 'Kurve Anschlussstelle Suedwest Rampe B218', x: 150.5, z: 148, ry: 1.64, chevrons: 'links' },
    { id: 'ear-ne-1', label: 'Kurve Anschlussstelle Nordost Rampe B68', x: 196, z: 116, ry: -0.7, chevrons: 'links' },
    { id: 'ear-ne-2', label: 'Kurve Anschlussstelle Nordost Rampe B218', x: 209.5, z: 132.5, ry: -Math.PI / 2, chevrons: 'rechts' }
  ]
};
export function roadsideReflectorIntensityAt(hour) {
  return ruralLightOnAt(hour) ? ROADSIDE_SAFETY_CFG.nightIntensity : ROADSIDE_SAFETY_CFG.dayIntensity;
}
/* Alle Teile als EINE Gruppe `hesepe-roadside-safety`
   (userData.isDynamicEffect = true, 0 neue PointLights): die 20
   Leitplanken-Segmente mit ihren 40 Pfosten in EINEM InstancedMesh
   (Mitte je Segment exakt bei heightAt + 0,72, geneigt wie die Rampe),
   die 20 Leitpfosten-Koerper + Schwarzbaender in einem weiteren
   InstancedMesh (instanceColor) und die 20 Reflektor-Kappen als 2
   InstancedMeshes mit geteilter Emissive-Intensitaet (weiss/amber).
   Die 6 Richtungstafeln sind je eine Untergruppe mit Galvanik-Pfosten
   und gelb-schwarzer Chevron-Tafel (Canvas, ohne DOM Fallback-Gelb). */
export function createGermanRoadsideSafety(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = ROADSIDE_SAFETY_CFG;
  const root = new THREE.Group();
  root.name = 'hesepe-roadside-safety';
  root.userData.isDynamicEffect = true;
  const dummy = new THREE.Object3D();
  dummy.rotation.order = 'YXZ';
  /* 20 verzinkte Leitplanken-Segmente + 40 Pfosten, 1 InstancedMesh. */
  const guardrails = ROADSIDE_SAFETY_LAYOUT.guardrails;
  const railMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(1, 1, 1),
    stdMat(C.railColor, C.railRoughness, C.railMetalness),
    guardrails.length * 3
  );
  railMesh.name = 'hesepe-guardrails';
  railMesh.userData.isDynamicEffect = true;
  railMesh.userData.isRoadsideGuardrail = true;
  railMesh.frustumCulled = false;
  railMesh.castShadow = true;
  railMesh.receiveShadow = true;
  const guardGroundY = [];
  let rIdx = 0;
  for (const seg of guardrails) {
    const gy = hAt(seg.x, seg.z);
    guardGroundY.push(gy);
    const grade = hAt(seg.x, seg.z + 0.5) - hAt(seg.x, seg.z - 0.5);
    dummy.position.set(seg.x, gy + C.railY, seg.z);
    dummy.rotation.set(0, seg.ry, -Math.atan(grade));
    dummy.scale.set(seg.len, C.railH, C.railThick);
    dummy.updateMatrix();
    railMesh.setMatrixAt(rIdx++, dummy.matrix);
    for (const lz of [-1, 1]) {
      const pz = seg.z + lz * (seg.len / 2 - 0.25);
      dummy.position.set(seg.x, hAt(seg.x, pz) + C.railY / 2, pz);
      dummy.rotation.set(0, seg.ry, 0);
      dummy.scale.set(0.14, C.railY, 0.14);
      dummy.updateMatrix();
      railMesh.setMatrixAt(rIdx++, dummy.matrix);
    }
  }
  railMesh.instanceMatrix.needsUpdate = true;
  root.add(railMesh);
  /* 20 Leitpfosten-Koerper + Schwarzbaender, 1 InstancedMesh. */
  const delineators = ROADSIDE_SAFETY_LAYOUT.posts;
  const postMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(1, 1, 1),
    stdMat(0xffffff, 0.6, 0.05),
    delineators.length * 2
  );
  postMesh.name = 'hesepe-leitpfosten';
  postMesh.userData.isDynamicEffect = true;
  postMesh.userData.isRoadsideDelineator = true;
  postMesh.frustumCulled = false;
  postMesh.castShadow = true;
  postMesh.receiveShadow = true;
  const postWhite = new THREE.Color(C.postColor);
  const bandBlack = new THREE.Color(C.bandColor);
  const postGroundY = [];
  let pIdx = 0;
  for (const def of delineators) {
    const gy = hAt(def.x, def.z);
    postGroundY.push(gy);
    dummy.position.set(def.x, gy + C.postH / 2, def.z);
    dummy.rotation.set(0, 0, 0);
    dummy.scale.set(C.postW, C.postH, C.postW);
    dummy.updateMatrix();
    postMesh.setMatrixAt(pIdx, dummy.matrix);
    postMesh.setColorAt(pIdx, postWhite);
    pIdx++;
    dummy.position.set(def.x, gy + C.bandY, def.z);
    dummy.scale.set(C.postW + 0.01, C.bandH, C.postW + 0.01);
    dummy.updateMatrix();
    postMesh.setMatrixAt(pIdx, dummy.matrix);
    postMesh.setColorAt(pIdx, bandBlack);
    pIdx++;
  }
  postMesh.instanceMatrix.needsUpdate = true;
  if (postMesh.instanceColor) postMesh.instanceColor.needsUpdate = true;
  root.add(postMesh);
  /* 20 Reflektor-Kappen: weiss (suedseitig, 10) und amber
     (nordseitig, 10), je ein InstancedMesh mit geteiltem Material. */
  const makeReflectorMat = (hex) => new THREE.MeshStandardMaterial({
    color: hex, emissive: new THREE.Color(hex),
    emissiveIntensity: C.dayIntensity, roughness: 0.35, metalness: 0
  });
  const reflectorWhiteMat = makeReflectorMat(C.reflectorWhite);
  const reflectorAmberMat = makeReflectorMat(C.reflectorAmber);
  const capMeshes = {};
  for (const kind of ['weiss', 'amber']) {
    const defs = delineators.filter((d) => d.reflector === kind);
    const capMesh = new THREE.InstancedMesh(
      new THREE.BoxGeometry(1, 1, 1),
      kind === 'weiss' ? reflectorWhiteMat : reflectorAmberMat,
      defs.length
    );
    capMesh.name = kind === 'weiss' ? 'hesepe-reflectors-white' : 'hesepe-reflectors-amber';
    capMesh.userData.isDynamicEffect = true;
    capMesh.userData.isRoadsideReflector = true;
    capMesh.userData.reflectorKind = kind;
    capMesh.frustumCulled = false;
    capMesh.receiveShadow = false;
    defs.forEach((def, i) => {
      const gy = hAt(def.x, def.z);
      const towardRoad = def.side === 'sued' ? -1 : 1;
      dummy.position.set(def.x, gy + C.reflectorY, def.z + towardRoad * (C.postW / 2 + 0.035));
      dummy.rotation.set(0, 0, 0);
      dummy.scale.set(0.2, 0.17, 0.07);
      dummy.updateMatrix();
      capMesh.setMatrixAt(i, dummy.matrix);
    });
    capMesh.instanceMatrix.needsUpdate = true;
    capMeshes[kind] = capMesh;
    root.add(capMesh);
  }
  /* 6 gelb-schwarze Kurven-Richtungstafeln. */
  const galvMat = stdMat(0xa8adb5, 0.45, 0.6);
  const backMat = stdMat(0x2b2f2c, 0.6, 0.3);
  const signGroundY = [];
  for (const def of ROADSIDE_SAFETY_LAYOUT.signs) {
    const gy = hAt(def.x, def.z);
    signGroundY.push(gy);
    const g = new THREE.Group();
    g.name = `roadside-sign-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry;
    g.userData = {
      isRoadsideSign: true, kind: 'directionSign', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry, groundY: gy, chevrons: def.chevrons
    };
    const post = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.06, C.signPostH, 10), galvMat);
    post.name = `roadside-sign-${def.id}-post`;
    post.position.y = C.signPostH / 2;
    post.castShadow = true;
    g.add(post);
    boxMesh(g, C.signPanelW + 0.12, C.signPanelH + 0.12, 0.06, backMat, 0, C.signPanelY, 0)
      .name = `roadside-sign-${def.id}-back`;
    const panel = canvasPanel(C.signPanelW, C.signPanelH, 512, 280, 0xffd800, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#ffd800';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.strokeStyle = '#111111';
      ctx.lineWidth = 14;
      ctx.strokeRect(10, 10, Wp - 20, Hp - 20);
      ctx.fillStyle = '#111111';
      ctx.strokeStyle = '#111111';
      ctx.lineWidth = 34;
      ctx.lineCap = 'square';
      const dirSign = def.chevrons === 'links' ? -1 : 1;
      for (let ci = 0; ci < 3; ci++) {
        const cxp = Wp * (0.28 + ci * 0.23);
        const cyp = Hp / 2;
        ctx.beginPath();
        ctx.moveTo(cxp - dirSign * 42, cyp - 62);
        ctx.lineTo(cxp + dirSign * 42, cyp);
        ctx.lineTo(cxp - dirSign * 42, cyp + 62);
        ctx.stroke();
      }
    });
    panel.name = `roadside-sign-${def.id}-panel`;
    panel.position.set(0, C.signPanelY, 0.045);
    panel.castShadow = false;
    panel.userData = { isRoadsideSignPanel: true, kind: 'chevronPanel', id: def.id };
    g.add(panel);
    root.add(g);
  }
  root.userData.guardrailCount = guardrails.length;
  root.userData.postCount = delineators.length;
  root.userData.reflectorCount = capMeshes.weiss.count + capMeshes.amber.count;
  root.userData.signCount = ROADSIDE_SAFETY_LAYOUT.signs.length;
  root.userData.railInstances = railMesh.count;
  root.userData.postInstances = postMesh.count;
  root.userData.guardrailGroundY = guardGroundY;
  root.userData.postGroundY = postGroundY;
  root.userData.signGroundY = signGroundY;
  root.userData.reflectorMaterials = [reflectorWhiteMat, reflectorAmberMat];
  root.userData.reflectorWhiteMaterial = reflectorWhiteMat;
  root.userData.reflectorAmberMaterial = reflectorAmberMat;
  return root;
}
/* Schaltet alle Reflektor-Kappen eines Safety-Baums (Gruppe, Array,
   Einzel-Mesh oder Teilbaum) auf Tag (0,2) oder Abend/Nacht (2,0) um.
   Rueckgabe: Anzahl umgeschalteter Kappen (Instanzen). Ohne Baum: 0. */
export function updateRoadsideReflectors(safety, hour) {
  const intensity = roadsideReflectorIntensityAt(hour);
  let updated = 0;
  const apply = (o) => {
    if (o && o.userData && o.userData.isRoadsideReflector && o.material
      && 'emissiveIntensity' in o.material) {
      o.material.emissiveIntensity = intensity;
      updated += typeof o.count === 'number' ? o.count : 1;
    }
  };
  if (Array.isArray(safety)) {
    for (const s of safety) if (s && typeof s.traverse === 'function') s.traverse(apply);
  } else if (safety && typeof safety.traverse === 'function') {
    safety.traverse(apply);
  }
  return updated;
}
/* Grafik-Detail Pfeiler 15 (Web-Spiegel): Sichtbare 3D-Heim-Ausbaustufen
   auf dem LAB-Campus als EINE Gruppe `hesepe-heim-expansions-3d`
   (userData.isDynamicEffect = true, 0 neue PointLights). Der Spielstand
   fuehrt die Ausbauten in main.js unter `S.facilities`
   (FACILITY_DEFS: solardach/sprachkurs/garten/wallbox) — die Web-Welt
   spiegelt sie 1:1 ueber eine 4-Bit-Maske (0x1 solardach, 0x2
   sprachkurs, 0x4 garten, 0x8 wallbox), die main.js im
   `hesepeWorld.tick`-Kontext als `expansionsMask` mitgibt:
   - solardach: 4 tiefblaue PV-Module + 2 Silberschienen auf dem Dach
     der LAB-Halle (Boden 28,4 x 16,4 m bei (0,0), Aussenmasse
     +-14,2 / +-8,2 m, Decke 3,2 m aus LAB_HALL_LAYOUT unten).
   - sprachkurs: offener Holz-Lernpavillon mit weisser Lehrtafel am
     freien Ost-Hof (21, 18) — abseits von Tuerachse (x = 0),
     Bulli-Parkzone (4,5 / 13,5, r = 4,2) und Fahrbahnen.
   - garten: 3 Holz-Hochbeete mit Gruenreihen am freien West-Hof
     (-20, 15 / 19 / 23), ebenfalls frei von Achse, Parkzone, Strassen.
   - wallbox: dunkelgraue Ladesaeule mit 2 leuchtend gruenen
     Emissive-LEDs (#2eeb70, 0 PointLights) neben dem Bulli-Parkplatz
     (11,5, 13,5): 7,0 m von der Bulli-Mitte (4,5 / 13,5), also
     2,8 m Luft zur Parkzone (r = 4,2), frei von Zufahrt und Tuer. */
export const HEIM_EXPANSION_3D_LAYOUT = {
  axisX: 0, axisLabel: 'LAB-Zufahrt / Tuerachse x = 0',
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  roadZ: 32, roadNorthEdgeZ: 28,
  hall: { cx: 0, cz: 0, outerX: 14.2, outerZ: 8.2, ceilingY: 6.3 },
  solardach: {
    id: 'solardach', bit: 0x1, x: 0, z: 0, ry: 0, footprintR: 6.2,
    panelColor: 0x1a3a6b, railColor: 0xb8bcc2, panelW: 3.2, panelD: 2.4, panelY: 6.75,
    panels: [
      { id: 'west-nord', x: -3.6, z: -2.4 }, { id: 'ost-nord', x: 3.6, z: -2.4 },
      { id: 'west-sued', x: -3.6, z: 1.8 }, { id: 'ost-sued', x: 3.6, z: 1.8 }
    ]
  },
  sprachkurs: { id: 'sprachkurs', bit: 0x2, x: 21, z: 18, ry: -Math.PI / 2, footprintR: 2.7 },
  garten: {
    id: 'garten', bit: 0x4, x: -20, z: 19, ry: 0, footprintR: 5.5,
    beds: [
      { id: 'nord', x: -20, z: 15 }, { id: 'mitte', x: -20, z: 19 }, { id: 'sued', x: -20, z: 23 }
    ]
  },
  wallbox: {
    id: 'wallbox', bit: 0x8, x: 11.5, z: 13.5, ry: -Math.PI / 2, footprintR: 0.55,
    bodyColor: 0x3c4148, ledColor: 0x2eeb70, ledIntensity: 2.2
  }
};
const HEIM_EXPANSION_BITS = { solardach: 0x1, sprachkurs: 0x2, garten: 0x4, wallbox: 0x8 };
const HEIM_EXPANSION_ALIASES = {
  solardach: 'solardach', solar: 'solardach',
  sprachkurs: 'sprachkurs', 'sprachkurs-raum': 'sprachkurs', sprachraum: 'sprachkurs',
  garten: 'garten', gemeinschaftsgarten: 'garten',
  wallbox: 'wallbox', 'heim-wallbox': 'wallbox'
};
function heimExpansionBitForId(id) {
  const canon = HEIM_EXPANSION_ALIASES[String(id || '').trim().toLowerCase()];
  return canon ? HEIM_EXPANSION_BITS[canon] : 0;
}
/* Spielstand -> 4-Bit-Maske. Eingaben: Zahl (Maske, auf 0xF gekappt),
   ID-String, Objekt wie `S.facilities` aus main.js (inkl. Alias-Namen
   und verschachtelt unter facilities/expansions), Array aus IDs,
   Bits (1/2/4/8) oder booleschen Werten je Position, oder null/leer. */
export function expansionMaskFromState(expState) {
  if (expState === null || expState === undefined) return 0;
  if (typeof expState === 'number') {
    return Number.isFinite(expState) ? (Math.floor(expState) & 0xF) : 0;
  }
  if (typeof expState === 'string') return heimExpansionBitForId(expState);
  if (Array.isArray(expState)) {
    let m = 0;
    expState.forEach((e, i) => {
      if (typeof e === 'string') m |= heimExpansionBitForId(e);
      else if (typeof e === 'number' && Number.isFinite(e)) {
        if (e === 1 || e === 2 || e === 4 || e === 8) m |= e;
      } else if (e === true && i < 4) m |= (1 << i);
    });
    return m & 0xF;
  }
  if (typeof expState === 'object') {
    const nested = expState.facilities || expState.expansions || expState.heimExpansions;
    if (nested && typeof nested === 'object' && nested !== expState) {
      return expansionMaskFromState(nested);
    }
    if (typeof expState.expansionsMask === 'number') return expansionMaskFromState(expState.expansionsMask);
    if (typeof expState.mask === 'number') return expansionMaskFromState(expState.mask);
    let m = 0;
    for (const key of Object.keys(expState)) {
      const bit = heimExpansionBitForId(key);
      if (bit && expState[key]) m |= bit;
    }
    return m & 0xF;
  }
  return 0;
}
/* Alle 4 Ausbaustufen als EINE Gruppe `hesepe-heim-expansions-3d`
   (userData.isDynamicEffect = true, 0 neue PointLights): je Ausbau
   genau eine benannte Untergruppe in der Reihenfolge solardach,
   sprachkurs, garten, wallbox. Hof-Teile stehen exakt auf
   heightAt(x, z) (Standard: groundHeightAt), das Solardach liegt auf
   der LAB-Hallendecke (Mitte groundY + 6,75 m, Decke 6,3 m). Alle
   Untergruppen starten unsichtbar — syncHeimExpansions3D schaltet sie
   exakt nach der Maske (bei Maske 0 ist alles unsichtbar). */
export function createHeimExpansions3D(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const L = HEIM_EXPANSION_3D_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-heim-expansions-3d';
  root.userData.isDynamicEffect = true;
  root.userData.mask = 0;
  const panelMat = stdMat(L.solardach.panelColor, 0.3, 0.45);
  const railMat = stdMat(L.solardach.railColor, 0.3, 0.85);
  const woodDark = stdMat(0x6b4f2a, 0.85, 0);
  const boardWhite = stdMat(0xf2f0e4, 0.6, 0);
  const soilMat = stdMat(0x4a3826, 1, 0);
  const bedWood = stdMat(0x7a5a35, 0.9, 0);
  const leafMats = [stdMat(0x4d7a32), stdMat(0x5d8a3c), stdMat(0x3f6b2e)]
    .map((m) => { m.roughness = 0.95; return m; });
  const bodyMat = stdMat(L.wallbox.bodyColor, 0.45, 0.3);
  const cableMat = stdMat(0x22242a, 0.8, 0.1);
  const ledMat = new THREE.MeshStandardMaterial({
    color: L.wallbox.ledColor, emissive: L.wallbox.ledColor,
    emissiveIntensity: L.wallbox.ledIntensity, roughness: 0.4, metalness: 0
  });
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const expGroup = (def) => {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = def.id;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.visible = false;
    g.userData = {
      isHeimExpansion: true, kind: 'heimExpansion', id: def.id, bit: def.bit,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy, footprintR: def.footprintR || 0
    };
    root.add(g);
    return g;
  };
  /* Solardach: 4 tiefblaue Module (2 x 2) + 2 Silberschienen laengs x
     unter den Modulreihen, sauber ueber der Hallendecke. */
  {
    const S = L.solardach;
    const g = expGroup(S);
    g.userData.roofY = g.userData.groundY + L.hall.ceilingY;
    for (const p of S.panels) {
      const panel = part(g, S.panelW, 0.09, S.panelD, panelMat, p.x, S.panelY, p.z);
      panel.rotation.x = -0.16;
      panel.name = `heim-expansion-solardach-panel-${p.id}`;
    }
    [-2.4, 1.8].forEach((rz, ri) => {
      part(g, 8.8, 0.08, 0.18, railMat, 0, S.panelY - 0.14, rz)
        .name = `heim-expansion-solardach-rail${ri}`;
    });
  }
  /* Sprachkurs-Lernpavillon am Ost-Hof: Dach, 4 Pfosten, Tisch, Bank
     und weisse Lehrtafel an der Rueckwand, Front zeigt nach Westen. */
  {
    const g = expGroup(L.sprachkurs);
    for (const pz of [-1.4, 1.4]) {
      part(g, 4.2, 0.1, 0.12, woodDark, 0, 2.48, pz)
        .name = `heim-expansion-sprachkurs-beam${pz > 0 ? '-front' : '-back'}`;
    }
    part(g, 4.4, 0.12, 3.2, HM.wood, 0, 2.6, 0).name = 'heim-expansion-sprachkurs-roof';
    [[-2, -1.4], [2, -1.4], [-2, 1.4], [2, 1.4]].forEach(([px, pz], pi) => {
      part(g, 0.14, 2.6, 0.14, woodDark, px, 1.3, pz)
        .name = `heim-expansion-sprachkurs-post${pi}`;
    });
    part(g, 2.4, 0.09, 1.1, HM.wood, 0, 0.78, 0.2).name = 'heim-expansion-sprachkurs-table-top';
    for (const lx of [-1.05, 1.05]) {
      part(g, 0.12, 0.75, 0.9, woodDark, lx, 0.39, 0.2)
        .name = 'heim-expansion-sprachkurs-table-leg';
    }
    part(g, 2.2, 0.07, 0.45, HM.wood, 0, 0.45, 1.05).name = 'heim-expansion-sprachkurs-bench-seat';
    for (const lx of [-0.95, 0.95]) {
      part(g, 0.1, 0.45, 0.4, woodDark, lx, 0.225, 1.05)
        .name = 'heim-expansion-sprachkurs-bench-leg';
    }
    part(g, 2.3, 1.2, 0.06, woodDark, 0, 1.55, -1.5).name = 'heim-expansion-sprachkurs-board-frame';
    part(g, 2.1, 1.0, 0.05, boardWhite, 0, 1.55, -1.46).name = 'heim-expansion-sprachkurs-board';
  }
  /* Gemeinschaftsgarten am West-Hof: genau 3 Holz-Hochbeete, je mit
     Erde und 3 grünen Gemüse-/Kräuterpflanzen in einer Reihe. */
  {
    const G = L.garten;
    const g = expGroup(G);
    const plantGeo = new THREE.ConeGeometry(0.24, 0.55, 8);
    G.beds.forEach((bed, bi) => {
      const bg = new THREE.Group();
      bg.name = `heim-expansion-garten-bed-${bed.id}`;
      bg.position.set(bed.x - G.x, 0, bed.z - G.z);
      bg.userData = {
        isHeimExpansionBed: true, kind: 'heimExpansionBed', id: bed.id,
        x: bed.x, z: bed.z, groundY: hAt(bed.x, bed.z), footprintR: 1.5
      };
      part(bg, 2.6, 0.42, 1.1, bedWood, 0, 0.21, 0).name = `heim-expansion-garten-bed-${bed.id}-frame`;
      part(bg, 2.72, 0.08, 1.22, HM.wood, 0, 0.44, 0).name = `heim-expansion-garten-bed-${bed.id}-rim`;
      part(bg, 2.4, 0.06, 0.9, soilMat, 0, 0.45, 0).name = `heim-expansion-garten-bed-${bed.id}-soil`;
      [-0.8, 0, 0.8].forEach((ox, pi) => {
        const plant = new THREE.Mesh(plantGeo, leafMats[(bi + pi) % leafMats.length]);
        plant.name = `heim-expansion-garten-bed-${bed.id}-plant${pi}`;
        plant.position.set(ox, 0.72, 0);
        plant.castShadow = true;
        bg.add(plant);
      });
      g.add(bg);
    });
    g.userData.bedCount = G.beds.length;
  }
  /* Heim-Wallbox neben dem Bulli-Parkplatz: dunkelgraue Ladesaeule
     auf Betonsockel, 2 leuchtend gruene Emissive-LED-Streifen vorn
     (#2eeb70, nur Material-Emissive, 0 PointLights) und Kabelring. */
  {
    const g = expGroup(L.wallbox);
    part(g, 0.7, 0.12, 0.55, HM.concrete, 0, 0.06, 0).name = 'heim-expansion-wallbox-base';
    part(g, 0.55, 1.25, 0.4, bodyMat, 0, 0.745, 0).name = 'heim-expansion-wallbox-body';
    part(g, 0.62, 0.1, 0.47, cableMat, 0, 1.42, 0).name = 'heim-expansion-wallbox-cap';
    [1.12, 0.95].forEach((ly, li) => {
      const led = part(g, 0.34, 0.07, 0.03, ledMat, 0, ly, 0.215);
      led.name = `heim-expansion-wallbox-led${li}`;
      led.castShadow = false;
      led.userData = { isWallboxLed: true, kind: 'wallboxLed', id: 'wallbox' };
    });
    const cable = new THREE.Mesh(new THREE.TorusGeometry(0.24, 0.045, 8, 20), cableMat);
    cable.name = 'heim-expansion-wallbox-cable';
    cable.position.set(0.18, 0.58, 0.24);
    cable.castShadow = true;
    g.add(cable);
    g.userData.ledCount = 2;
  }
  root.userData.expansionCount = root.children.length;
  root.userData.panelCount = L.solardach.panels.length;
  root.userData.railCount = 2;
  root.userData.bedCount = L.garten.beds.length;
  root.userData.ledCount = 2;
  return root;
}
/* Schaltet jede Ausbau-Untergruppe exakt nach Maske ein/aus:
   `visible = ((mask & bit) !== 0)` je Untergruppe — bei Maske 0 sind
   alle 4 unsichtbar. Maske darf Zahl, Objekt (`S.facilities`),
   Array oder null sein (expansionMaskFromState). Rueckgabe: Anzahl
   sichtbarer Untergruppen; ohne Gruppe 0. */
export function syncHeimExpansions3D(expGroup, expMask) {
  if (!expGroup || (typeof expGroup !== 'object')) return 0;
  const mask = expansionMaskFromState(expMask);
  const candidates = [];
  if (Array.isArray(expGroup)) candidates.push(...expGroup);
  else if (expGroup.userData && expGroup.userData.isHeimExpansion) candidates.push(expGroup);
  else if (Array.isArray(expGroup.children)) candidates.push(...expGroup.children);
  let visibleCount = 0;
  for (const child of candidates) {
    if (!child || !child.userData || !child.userData.isHeimExpansion) continue;
    child.visible = ((mask & child.userData.bit) !== 0);
    if (child.visible) visibleCount++;
  }
  if (!Array.isArray(expGroup) && expGroup.userData
    && !expGroup.userData.isHeimExpansion) {
    expGroup.userData.mask = mask;
  }
  return visibleCount;
}
/* Web 3D Niedersachsen-Dorfcharme (Pfeiler 13): 4 gelbe deutsche
   Ortseingangsschilder HESEPE an den Dorfzufahrten, Hesepe Dorfbrunnen
   am Kirchplatz bei der St.-Martin-Kirche, 7 Geranien-Blumenkaesten
   (3 an der LAB-Suedfassade, 4 an Dorfhaeusern) und 2 Post-Punkte
   (gelber Briefkasten Ortskern, gelb-graue DHL-Paketstation am
   Bahnhof Hesepe) als EINE Gruppe `hesepe-village-charm`
   (userData.isDynamicEffect = true, 0 neue PointLights): das
   statische Mesh-Budget bleibt unveraendert (353/27/3985). Jedes
   Teil steht exakt auf heightAt(x, z) (Standard: groundHeightAt),
   alle Teile >= 4,5 m abseits jeder Fahrbahnmitte, die LAB-Kaesten
   >= 2,5 m abseits der Tuerachse x = 0 und ausserhalb der
   Bulli-Parkzone. Das Brunnenwasser schimmert im Tick
   (updateVillageCharm: Hoehenbob + emissive-Puls, nachts heller). */
export const VILLAGE_CHARM_CFG = {
  minRoadClearM: 4.5,
  axisX: 0, minLabDoorClearM: 2.5,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  church: { x: HESEPE_WORLD.churchX, z: HESEPE_WORLD.churchZ },
  churchObstacleR: 12.5,
  station: { x: HESEPE_WORLD.railX, z: HESEPE_WORLD.stationZ },
  signPanelW: 5.4, signPanelH: 2.15, signPanelY: 3.0, signPostH: 2.6,
  signText: 'HESEPE', signSub: 'Stadt Bramsche', signSub2: 'Landkreis Osnabrueck',
  signYellow: 0xffd800, postYellow: 0xffd800, dhlYellow: 0xffcc00, dhlGrey: 0x9aa0a3,
  sandstone: 0xb8a888, bronze: 0x8a6a3d,
  troughWood: 0x4a3520,
  flowerRed: 0xe0342b, flowerYellow: 0xffd23f,
  waterColor: 0x3d7b8a, waterEmissive: 0x1a4a5a,
  waterBobAmp: 0.035, waterBobFreq: 1.9,
  waterEmissiveDay: 0.35, waterEmissiveNight: 0.9, waterPulseAmp: 0.18
};
export const VILLAGE_CHARM_LAYOUT = {
  signs: [
    { id: 'b68-nord', label: 'Ortsschild HESEPE B68 Nord', x: 166, z: -60, ry: Math.PI / 2, footprintR: 2.9 },
    { id: 'b68-sued', label: 'Ortsschild HESEPE B68 Sued', x: 194, z: 230, ry: -Math.PI / 2, footprintR: 2.9 },
    { id: 'rehhagen', label: 'Ortsschild HESEPE Im Rehhagen', x: -172, z: -84, ry: 0, footprintR: 2.9 },
    { id: 'bahnhofstr-ost', label: 'Ortsschild HESEPE Bahnhofstrasse Ost', x: 352, z: 44, ry: 0, footprintR: 2.9 }
  ],
  fountain: { id: 'kirchplatz', label: 'Hesepe Dorfbrunnen am Kirchplatz', x: 238, z: 70, ry: 0.4, footprintR: 2.6 },
  flowerBoxes: [
    { id: 'lab-west-1', label: 'Geranienkasten LAB-Suedfassade West 1', spot: 'lab', x: -12, z: 9.0, ry: 0, footprintR: 1.05 },
    { id: 'lab-west-2', label: 'Geranienkasten LAB-Suedfassade West 2', spot: 'lab', x: -8.5, z: 9.0, ry: 0, footprintR: 1.05 },
    { id: 'lab-ost', label: 'Geranienkasten LAB-Suedfassade Ost', spot: 'lab', x: 9.8, z: 8.9, ry: 0, footprintR: 1.05 },
    { id: 'haus1', label: 'Geranienkasten Dorfhaus 1 (Bank-Reihe)', spot: 'dorf', x: -32, z: 37.6, ry: 0, footprintR: 1.05 },
    { id: 'haus6', label: 'Geranienkasten Dorfhaus 6', spot: 'dorf', x: 26, z: 37.6, ry: 0, footprintR: 1.05 },
    { id: 'haus12', label: 'Geranienkasten Dorfhaus 12', spot: 'dorf', x: 45, z: 37.6, ry: 0, footprintR: 1.05 },
    { id: 'haus26', label: 'Geranienkasten Dorfhaus 26 (Suedseite)', spot: 'dorf', x: -46, z: 15.9, ry: 0, footprintR: 1.05 }
  ],
  postPoints: [
    { id: 'briefkasten', label: 'Gelber Briefkasten Ortskern', x: 279, z: 64, ry: Math.PI, footprintR: 0.55 },
    { id: 'dhl-paketstation', label: 'DHL-Paketstation Bahnhof Hesepe', x: 348, z: 58, ry: -Math.PI / 2, footprintR: 1.15 }
  ]
};
function villageSignPanel(C) {
  return canvasPanel(C.signPanelW, C.signPanelH, 1024, 408, C.signYellow, (g, Wp, Hp) => {
    g.fillStyle = '#ffd800';
    g.fillRect(0, 0, Wp, Hp);
    g.strokeStyle = '#111111';
    g.lineWidth = 16;
    g.strokeRect(10, 10, Wp - 20, Hp - 20);
    g.fillStyle = '#111111';
    g.textAlign = 'center';
    g.textBaseline = 'middle';
    g.font = '900 168px "Red Hat Display", Arial, sans-serif';
    g.fillText(C.signText, Wp / 2, 105);
    g.font = '800 76px "Red Hat Display", Arial, sans-serif';
    g.fillText(C.signSub, Wp / 2, 250);
    g.font = '700 56px "Red Hat Text", Arial, sans-serif';
    g.fillText(C.signSub2, Wp / 2, 340);
  });
}
/* Alle 14 Dorfcharme-Teile als EINE Gruppe `hesepe-village-charm`
   (userData.isDynamicEffect = true, 0 neue PointLights): jedes Teil
   steht exakt auf heightAt(x, z) (Standard: groundHeightAt), die
   Untergruppe traegt kind/id/label/x/z/ry/groundY/footprintR in
   ihren userData. Das Brunnenwasser haengt als fountainWater /
   fountainWaterMat in root.userData (updateVillageCharm). */
export function createVillageCharm(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = VILLAGE_CHARM_CFG;
  const L = VILLAGE_CHARM_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-village-charm';
  root.userData.isDynamicEffect = true;
  const steel = stdMat(0x3a4046, 0.45, 0.65);
  const sand = stdMat(C.sandstone, 0.9, 0.02);
  const sandDark = stdMat(0xa2937a, 0.95, 0.02);
  const bronze = stdMat(C.bronze, 0.35, 0.85);
  const troughMat = stdMat(C.troughWood, 0.9, 0);
  const soilMat = stdMat(0x3d2c1c, 1, 0);
  const leafMats = [stdMat(0x3f6b2e), stdMat(0x527a3a), stdMat(0x2f5a28)].map((m) => { m.roughness = 0.95; return m; });
  const redMat = stdMat(C.flowerRed, 0.55, 0);
  const yellowMat = stdMat(C.flowerYellow, 0.55, 0);
  const postMat = stdMat(C.postYellow, 0.45, 0.15);
  const dhlGreyMat = stdMat(C.dhlGrey, 0.5, 0.3);
  const dhlYellowMat = stdMat(C.dhlYellow, 0.45, 0.15);
  const darkMat = stdMat(0x23272b, 0.6, 0.2);
  const whiteMat = stdMat(0xf4f1e6, 0.6, 0);
  let fountainWater = null;
  let fountainWaterMat = null;
  const itemGroup = (kind, def, prefix) => {
    const g = new THREE.Group();
    g.name = prefix + '-' + def.id;
    const gy = hAt(def.x, def.z);
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isVillageCharm: true, kind, id: def.id, label: def.label || '',
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy,
      footprintR: def.footprintR || 1
    };
    root.add(g);
    return g;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 14) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    m.receiveShadow = true;
    parent.add(m);
    return m;
  };
  /* 4 gelbe Ortseingangsschilder HESEPE auf je 2 Stahlpfosten. */
  for (const def of L.signs) {
    const g = itemGroup('sign', def, 'village-sign');
    for (const pz of [-1.9, 1.9]) {
      cyl(g, 0.055, 0.065, C.signPostH, steel, 0, C.signPostH / 2, pz, 10)
        .name = 'village-sign-' + def.id + '-post';
      boxMesh(g, 0.34, 0.08, 0.34, HM.concreteDark, 0, 0.04, pz)
        .name = 'village-sign-' + def.id + '-foot';
    }
    boxMesh(g, 0.09, 0.09, 4.1, steel, 0, 2.05, 0).name = 'village-sign-' + def.id + '-rail';
    boxMesh(g, 0.07, C.signPanelH + 0.08, C.signPanelW + 0.08, steel, -0.045, C.signPanelY, 0)
      .name = 'village-sign-' + def.id + '-backing';
    const panel = villageSignPanel(C);
    panel.name = 'village-sign-' + def.id + '-panel';
    panel.position.set(0.01, C.signPanelY, 0);
    panel.rotation.y = Math.PI / 2;
    panel.userData = { isVillageSignPanel: true, kind: 'signPanel', id: def.id };
    g.add(panel);
  }
  /* Hesepe Dorfbrunnen am Kirchplatz: Sandstein-Becken, schimmerndes
     Wasser und Bronze-Saeule mit Kugel. */
  {
    const def = L.fountain;
    const g = itemGroup('fountain', def, 'village-fountain');
    cyl(g, 2.3, 2.45, 0.85, sand, 0, 0.425, 0, 20).name = 'village-fountain-' + def.id + '-basin';
    cyl(g, 2.75, 2.9, 0.18, sandDark, 0, 0.09, 0, 20).name = 'village-fountain-' + def.id + '-plinth-ring';
    const rim = new THREE.Mesh(new THREE.TorusGeometry(2.32, 0.15, 10, 28), sandDark);
    rim.name = 'village-fountain-' + def.id + '-rim';
    rim.rotation.x = Math.PI / 2;
    rim.position.y = 0.88;
    rim.castShadow = true;
    rim.receiveShadow = true;
    g.add(rim);
    fountainWaterMat = new THREE.MeshStandardMaterial({
      color: C.waterColor, roughness: 0.15, metalness: 0.1,
      transparent: true, opacity: 0.92,
      emissive: new THREE.Color(C.waterEmissive), emissiveIntensity: C.waterEmissiveDay
    });
    fountainWater = cyl(g, 2.02, 2.02, 0.08, fountainWaterMat, 0, 0.8, 0, 20);
    fountainWater.name = 'village-fountain-' + def.id + '-water';
    fountainWater.castShadow = false;
    fountainWater.userData = { isFountainWater: true, kind: 'fountainWater', id: def.id, baseY: 0.8 };
    cyl(g, 0.8, 0.95, 0.5, sandDark, 0, 0.3, 0, 14).name = 'village-fountain-' + def.id + '-sockel';
    cyl(g, 0.15, 0.2, 1.6, bronze, 0, 1.45, 0, 12).name = 'village-fountain-' + def.id + '-column';
    boxMesh(g, 0.52, 0.14, 0.52, bronze, 0, 2.28, 0).name = 'village-fountain-' + def.id + '-capital';
    const ball = new THREE.Mesh(new THREE.SphereGeometry(0.34, 16, 12), bronze);
    ball.name = 'village-fountain-' + def.id + '-ball';
    ball.position.y = 2.68;
    ball.castShadow = true;
    g.add(ball);
    cyl(g, 0.02, 0.05, 0.34, bronze, 0, 3.12, 0, 8).name = 'village-fountain-' + def.id + '-finial';
  }
  /* 7 Geranien-Blumenkaesten: dunkler Holztrog, rote/gelbe Blueten. */
  const bushGeo = new THREE.IcosahedronGeometry(0.3, 1);
  const flowerGeo = new THREE.SphereGeometry(0.085, 8, 6);
  L.flowerBoxes.forEach((def, idx) => {
    const g = itemGroup('flowerBox', def, 'village-flowerbox');
    boxMesh(g, 2.0, 0.42, 0.55, troughMat, 0, 0.35, 0).name = 'village-flowerbox-' + def.id + '-trough';
    boxMesh(g, 2.12, 0.09, 0.66, troughMat, 0, 0.6, 0).name = 'village-flowerbox-' + def.id + '-rim';
    boxMesh(g, 1.86, 0.07, 0.44, soilMat, 0, 0.64, 0).name = 'village-flowerbox-' + def.id + '-soil';
    for (const fx of [-0.95, 0.95]) {
      boxMesh(g, 0.09, 0.14, 0.5, darkMat, fx, 0.07, 0).name = 'village-flowerbox-' + def.id + '-foot';
    }
    [-0.6, 0, 0.6].forEach((bx, bi) => {
      const bush = new THREE.Mesh(bushGeo, leafMats[(idx + bi) % leafMats.length]);
      bush.name = 'village-flowerbox-' + def.id + '-leaf' + bi;
      bush.position.set(bx, 0.9, (bi + idx) % 2 ? 0.07 : -0.07);
      bush.scale.set(1.15, 0.75, 1);
      bush.castShadow = true;
      g.add(bush);
    });
    for (let f = 0; f < 8; f++) {
      const fl = new THREE.Mesh(flowerGeo, f % 4 === 3 ? yellowMat : redMat);
      fl.name = 'village-flowerbox-' + def.id + '-flower' + f;
      fl.position.set(
        -0.84 + f * 0.24,
        1.08 + ((f * 31 + idx * 17) % 3) * 0.07,
        (((f * 37 + idx * 13) % 5) - 2) * 0.09
      );
      g.add(fl);
    }
  });
  /* 2 Post-Punkte: gelber Briefkasten + gelb-graue DHL-Paketstation. */
  for (const def of L.postPoints) {
    const g = itemGroup('postPoint', def, 'village-post');
    if (def.id === 'briefkasten') {
      for (const lx of [-0.18, 0.18]) {
        boxMesh(g, 0.08, 0.18, 0.08, darkMat, lx, 0.09, 0.14).name = 'village-post-' + def.id + '-leg';
      }
      boxMesh(g, 0.56, 1.05, 0.46, postMat, 0, 0.7, 0).name = 'village-post-' + def.id + '-body';
      boxMesh(g, 0.64, 0.09, 0.54, dhlYellowMat, 0, 1.27, 0).name = 'village-post-' + def.id + '-cap';
      boxMesh(g, 0.42, 0.07, 0.04, darkMat, 0, 1.08, 0.245).name = 'village-post-' + def.id + '-slot';
      boxMesh(g, 0.46, 0.2, 0.03, whiteMat, 0, 0.82, 0.24).name = 'village-post-' + def.id + '-label';
      boxMesh(g, 0.5, 0.1, 0.03, darkMat, 0, 0.3, 0.24).name = 'village-post-' + def.id + '-footer';
    } else {
      boxMesh(g, 2.0, 0.14, 0.9, HM.concreteDark, 0, 0.07, 0).name = 'village-post-' + def.id + '-plinth';
      boxMesh(g, 1.9, 1.05, 0.8, dhlGreyMat, 0, 0.66, 0).name = 'village-post-' + def.id + '-body';
      boxMesh(g, 1.96, 0.3, 0.86, dhlYellowMat, 0, 1.33, 0).name = 'village-post-' + def.id + '-header';
      for (const dx of [-0.46, 0.46]) {
        boxMesh(g, 0.82, 0.82, 0.05, darkMat, dx, 0.62, 0.42).name = 'village-post-' + def.id + '-door';
        boxMesh(g, 0.2, 0.05, 0.05, steel, dx + (dx < 0 ? 0.28 : -0.28), 0.62, 0.46).name = 'village-post-' + def.id + '-handle';
      }
      boxMesh(g, 0.6, 0.14, 0.04, whiteMat, 0, 1.33, 0.44).name = 'village-post-' + def.id + '-label';
    }
  }
  root.userData.signCount = L.signs.length;
  root.userData.fountainCount = 1;
  root.userData.flowerBoxCount = L.flowerBoxes.length;
  root.userData.postPointCount = L.postPoints.length;
  root.userData.itemCount = root.children.length;
  root.userData.fountainWater = fountainWater;
  root.userData.fountainWaterMat = fountainWaterMat;
  root.userData.waterBaseY = fountainWater ? fountainWater.userData.baseY : 0.8;
  return root;
}
/* Laesst das Brunnenwasser schimmern: kleiner Hoehenbob plus
   emissive-Puls ueber elapsed, nachts heller (ruralLightOnAt).
   Rueckgabe: 1 bei animiertem Wasser, sonst 0. */
export function updateVillageCharm(charm, elapsed, hour) {
  if (!charm || typeof charm.traverse !== 'function') return 0;
  const C = VILLAGE_CHARM_CFG;
  const t = Number(elapsed) || 0;
  let water = (charm.userData && charm.userData.fountainWater) || null;
  let mat = (charm.userData && charm.userData.fountainWaterMat) || null;
  if (!water || !mat) {
    charm.traverse((o) => {
      if (!water && o.userData && o.userData.isFountainWater) water = o;
      if (!mat && water && o.material && 'emissiveIntensity' in o.material) mat = o.material;
    });
  }
  if (!water || !mat) return 0;
  const baseY = Number(water.userData && water.userData.baseY);
  const y0 = Number.isFinite(baseY) ? baseY : water.position.y;
  water.position.y = y0 + C.waterBobAmp * Math.sin(t * C.waterBobFreq);
  const base = ruralLightOnAt(hour) ? C.waterEmissiveNight : C.waterEmissiveDay;
  mat.emissiveIntensity = base + C.waterPulseAmp * Math.sin(t * 2.6 + 1.3);
  return 1;
}

/* Web 3D Campus- & Ortskern-Hero-Polish (Pfeiler 18, Web-Spiegel):
   Nahbereichs-Veredelung am LAB-Campus und an den Hauptkreuzungen
   Hesepe als EINE Gruppe `hesepe-campus-hero-polish`
   (userData.isDynamicEffect = true, 0 neue PointLights): das
   statische Mesh-Budget bleibt unveraendert (353/27/3985).
   - 2 Parkplatz-Markierungen mit weissen Linien: Bulli-Stellplatz
     (4,5 / 13,5, Parkzone aus COURTYARD_PROP_LAYOUT) und ein
     Besucherparkplatz am LAB-Nordhof (-8, -16, hinter der Halle).
   - 3 deutsche Wertstoff-Glascontainer (Braunglas, Gruenglas,
     Weissglas) am West-Hofrand (-26, 8 / 9,4 / 10,8) - frei von
     Tuerachse x = 0, Bulli-Parkzone (4,5 / 13,5, r = 4,2) und allen
     Fahrbahnen.
   - 4 weisse deutsche Strassennamens-Schilder an den
     Hauptkreuzungen (Im Rehhagen / LAB, Im Rehhagen / B68,
     Bahnhofstrasse, Kirchplatz), alle >= 4,2 m abseits jeder
     Fahrbahnmitte (Ansatz minus Footprint).
   - 3 Kaminholz-Stapel an den Hofraendern (17/-17, -4 / -2 / 6) und
     3 LAB-Dach-Lueftungshauben auf der Hallendecke (6,3 m) - die
     Hauben stehen an den Dachraendern und bleiben frei von den
     Solardach-Modulen aus HEIM_EXPANSION_3D_LAYOUT. */
export const CAMPUS_HERO_POLISH_CFG = {
  axisX: 0, minAxisClearM: 2.5, minRoadClearM: 4.2,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  lineColor: 0xf5f5f0, lineW: 0.14, lineY: 0.05,
  glassBrown: 0x7a4a26, glassGreen: 0x2e7d32, glassWhite: 0xe8e6df,
  glassDark: 0x23272b, concreteDark: 0x7d786a,
  signPostColor: 0x3a4046, logColor: 0x8a6a3d, logPostColor: 0x6b4f2a,
  ventColor: 0x9aa0a3, ventDark: 0x35383b,
  hall: { outerX: 14.2, outerZ: 8.2, ceilingY: 6.3 }
};
export const CAMPUS_HERO_POLISH_LAYOUT = {
  parkings: [
    { id: 'bulli', label: 'Parkplatz-Markierung Bulli-Stellplatz', x: 4.5, z: 13.5, ry: 0, footprintR: 3.2, bayW: 3.2, bayL: 6.0 },
    { id: 'besucher', label: 'Parkplatz-Markierung Besucherparkplatz LAB-Nordhof', x: -8, z: -16, ry: 0, footprintR: 6.5, bayW: 14.0, bayL: 6.0 }
  ],
  glassContainers: [
    { id: 'braun', glass: 'braunglas', label: 'Wertstoff-Glascontainer Braunglas', x: -26, z: 8, ry: 0, footprintR: 0.8, color: 0x7a4a26 },
    { id: 'gruen', glass: 'gruenglas', label: 'Wertstoff-Glascontainer Gruenglas', x: -26, z: 9.4, ry: 0, footprintR: 0.8, color: 0x2e7d32 },
    { id: 'weiss', glass: 'weissglas', label: 'Wertstoff-Glascontainer Weissglas', x: -26, z: 10.8, ry: 0, footprintR: 0.8, color: 0xe8e6df }
  ],
  streetSigns: [
    { id: 'rehhagen-lab', text: 'Im Rehhagen / LAB', label: 'Strassenschild Im Rehhagen / LAB', x: -32, z: -71, ry: 0.6, footprintR: 1.1 },
    { id: 'rehhagen-b68', text: 'Im Rehhagen / B68', label: 'Strassenschild Im Rehhagen / B68', x: 170, z: -55, ry: -0.5, footprintR: 1.1 },
    { id: 'bahnhofstrasse', text: 'Bahnhofstrasse', label: 'Strassenschild Bahnhofstrasse', x: 348, z: 41, ry: Math.PI, footprintR: 1.1 },
    { id: 'kirchplatz', text: 'Kirchplatz', label: 'Strassenschild Kirchplatz', x: 268, z: 51, ry: 0.4, footprintR: 1.1 }
  ],
  firewoodStacks: [
    { id: 'ost-nord', label: 'Kaminholz-Stapel Ost-Nord', x: 17, z: -4, ry: 0, footprintR: 1.3 },
    { id: 'west', label: 'Kaminholz-Stapel West', x: -17, z: -2, ry: Math.PI / 2, footprintR: 1.3 },
    { id: 'ost-sued', label: 'Kaminholz-Stapel Ost-Sued', x: 17, z: 6, ry: 0, footprintR: 1.3 }
  ],
  roofVents: [
    { id: 'nord-west', label: 'LAB-Dach-Lueftungshaube Nord-West', x: -10, z: -6.3, ry: 0, footprintR: 0.9 },
    { id: 'nord-ost', label: 'LAB-Dach-Lueftungshaube Nord-Ost', x: 10, z: -6.3, ry: 0, footprintR: 0.9 },
    { id: 'sued-ost', label: 'LAB-Dach-Lueftungshaube Sued-Ost', x: 11.5, z: 6.3, ry: 0, footprintR: 0.9 }
  ]
};
/* Alle 15 Hero-Polish-Teile als EINE Gruppe
   `hesepe-campus-hero-polish` (userData.isDynamicEffect = true,
   0 neue PointLights): jedes Teil steht exakt auf
   heightAt(x, z) (Standard: groundHeightAt), die Untergruppe
   traegt kind/id/label/x/z/ry/groundY/footprintR in userData.
   Dachhauben sitzen zusaetzlich auf der Hallendecke (groundY +
   3,2 m) und ausserhalb der Solardach-Modulrechtecke. */
export function createCampusHeroPolish(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = CAMPUS_HERO_POLISH_CFG;
  const L = CAMPUS_HERO_POLISH_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-campus-hero-polish';
  root.userData.isDynamicEffect = true;
  const lineMat = stdMat(C.lineColor, 0.9, 0);
  const glassDarkMat = stdMat(C.glassDark, 0.6, 0.2);
  const labelMat = stdMat(0xf4f1e6, 0.6, 0);
  const plinthMat = stdMat(C.concreteDark, 0.95, 0);
  const steelMat = stdMat(C.signPostColor, 0.45, 0.65);
  const logMat = stdMat(C.logColor, 0.9, 0);
  const logPostMat = stdMat(C.logPostColor, 0.9, 0);
  const ventMat = stdMat(C.ventColor, 0.4, 0.7);
  const ventDarkMat = stdMat(C.ventDark, 0.55, 0.4);
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 14, rx = 0, rz = 0) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.rotation.x = rx;
    m.rotation.z = rz;
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  const itemGroup = (kind, def, prefix, extra) => {
    const g = new THREE.Group();
    g.name = prefix + '-' + def.id;
    const gy = hAt(def.x, def.z);
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = Object.assign({
      isCampusHeroPolishItem: true, kind, id: def.id, label: def.label || '',
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy,
      footprintR: def.footprintR || 1
    }, extra || {});
    root.add(g);
    return g;
  };
  /* Parkplatz-Markierungslinien: Bulli-Stellplatz als 3 Linien um
     die Parkzone (Seiten + Ende), Besucherparkplatz mit 4 Linien
     (Aussen + Mittelteiler fuer 2 Buchten) am LAB-Nordhof. */
  let parkingLineCount = 0;
  for (const def of L.parkings) {
    const g = itemGroup('parking', def, 'hero-parking');
    const addLine = (name, w, d, x, z) => {
      parkingLineCount++;
      const m = boxMesh(g, w, 0.05, d, lineMat, x, C.lineY, z);
      m.castShadow = false;
      m.name = name;
      return m;
    };
    if (def.id === 'bulli') {
      addLine('hero-parking-bulli-line-west', C.lineW, def.bayL, -def.bayW / 2, 0);
      addLine('hero-parking-bulli-line-east', C.lineW, def.bayL, def.bayW / 2, 0);
      addLine('hero-parking-bulli-line-back', def.bayW, C.lineW, 0, def.bayL / 2);
    } else {
      addLine('hero-parking-besucher-line-west', C.lineW, def.bayL, -def.bayW / 2, 0);
      addLine('hero-parking-besucher-line-east', C.lineW, def.bayL, def.bayW / 2, 0);
      addLine('hero-parking-besucher-line-middle', C.lineW, def.bayL, 0, 0);
      addLine('hero-parking-besucher-line-back', def.bayW, C.lineW, 0, def.bayL / 2);
    }
  }
  /* 3 Wertstoff-Glascontainer am West-Hofrand: braun, gruen, weiss
     mit dunklem Deckel, Einwurfschlitz und weissem Etikett. */
  for (const def of L.glassContainers) {
    const g = itemGroup('glassContainer', def, 'hero-glass', { glass: def.glass, color: def.color });
    const bodyMat = stdMat(def.color, 0.55, 0.15);
    boxMesh(g, 1.3, 0.12, 1.2, plinthMat, 0, 0.06, 0).name = 'hero-glass-' + def.id + '-plinth';
    boxMesh(g, 1.15, 1.3, 1.1, bodyMat, 0, 0.77, 0).name = 'hero-glass-' + def.id + '-body';
    boxMesh(g, 1.25, 0.12, 1.2, glassDarkMat, 0, 1.48, 0).name = 'hero-glass-' + def.id + '-lid';
    boxMesh(g, 0.5, 0.18, 0.05, glassDarkMat, 0, 1.15, 0.56).name = 'hero-glass-' + def.id + '-opening';
    boxMesh(g, 0.6, 0.3, 0.03, labelMat, 0, 0.85, 0.56).name = 'hero-glass-' + def.id + '-label';
  }
  /* 4 weisse deutsche Strassennamens-Schilder: dunkler Pfosten,
     Betonfuss, dunkle Rueckplatte und weisse Tafel mit schwarzem
     Text und schwarzem Rahmen (Canvas, ohne DOM Weiss-Fallback). */
  for (const def of L.streetSigns) {
    const g = itemGroup('streetSign', def, 'hero-streetsign', { text: def.text });
    cyl(g, 0.05, 0.06, 2.6, steelMat, 0, 1.3, 0, 10).name = 'hero-streetsign-' + def.id + '-post';
    boxMesh(g, 0.5, 0.12, 0.5, plinthMat, 0, 0.06, 0).name = 'hero-streetsign-' + def.id + '-foot';
    boxMesh(g, 2.66, 0.61, 0.05, glassDarkMat, 0, 2.3, -0.01).name = 'hero-streetsign-' + def.id + '-backing';
    const panel = canvasPanel(2.6, 0.55, 1024, 214, 0xffffff, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#ffffff';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.strokeStyle = '#111111';
      ctx.lineWidth = 14;
      ctx.strokeRect(10, 10, Wp - 20, Hp - 20);
      ctx.fillStyle = '#111111';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.font = '800 92px "Red Hat Display", Arial, sans-serif';
      ctx.fillText(def.text, Wp / 2, Hp / 2 + 4);
    });
    panel.name = 'hero-streetsign-' + def.id + '-panel';
    panel.position.set(0, 2.3, 0.06);
    panel.userData = { isHeroStreetSignPanel: true, kind: 'streetSignPanel', id: def.id, text: def.text };
    g.add(panel);
  }
  /* 3 Kaminholz-Stapel an den Hofraendern: liegende Staemme in
     Pyramide (4/3/2) zwischen zwei Holzpfosten. */
  for (const def of L.firewoodStacks) {
    const g = itemGroup('firewoodStack', def, 'hero-firewood');
    boxMesh(g, 0.1, 0.95, 0.85, logPostMat, -0.92, 0.48, 0).name = 'hero-firewood-' + def.id + '-post-west';
    boxMesh(g, 0.1, 0.95, 0.85, logPostMat, 0.92, 0.48, 0).name = 'hero-firewood-' + def.id + '-post-east';
    const rows = [{ y: 0.18, count: 4 }, { y: 0.47, count: 3 }, { y: 0.76, count: 2 }];
    let logIdx = 0;
    for (const row of rows) {
      for (let i = 0; i < row.count; i++) {
        const z = (i - (row.count - 1) / 2) * 0.28;
        cyl(g, 0.13, 0.13, 1.7, logMat, 0, row.y, z, 10, 0, Math.PI / 2)
          .name = 'hero-firewood-' + def.id + '-log-' + logIdx;
        logIdx++;
      }
    }
    g.userData.logCount = logIdx;
  }
  /* 3 LAB-Dach-Lueftungshauben an den Dachraendern: flache
     Ausnahmeplatte, Rohr mit Kragen und kegelfoermige Haube auf
     der Hallendecke - mit Abstand zu allen Solardach-Modulen. */
  for (const def of L.roofVents) {
    const g = itemGroup('roofVent', def, 'hero-roofvent');
    const roofY = C.hall.ceilingY;
    g.userData.roofY = g.userData.groundY + roofY;
    boxMesh(g, 0.9, 0.08, 0.9, ventDarkMat, 0, roofY + 0.04, 0).name = 'hero-roofvent-' + def.id + '-base';
    cyl(g, 0.3, 0.34, 0.16, ventMat, 0, roofY + 0.16, 0, 16).name = 'hero-roofvent-' + def.id + '-collar';
    cyl(g, 0.2, 0.22, 1.05, ventMat, 0, roofY + 0.66, 0, 16).name = 'hero-roofvent-' + def.id + '-pipe';
    const hood = new THREE.Mesh(new THREE.ConeGeometry(0.48, 0.4, 16), ventDarkMat);
    hood.position.set(0, roofY + 1.38, 0);
    hood.castShadow = true;
    hood.name = 'hero-roofvent-' + def.id + '-hood';
    g.add(hood);
  }
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  root.userData.parkingCount = L.parkings.length;
  root.userData.parkingLineCount = parkingLineCount;
  root.userData.glassContainerCount = L.glassContainers.length;
  root.userData.streetSignCount = L.streetSigns.length;
  root.userData.firewoodCount = L.firewoodStacks.length;
  root.userData.roofVentCount = L.roofVents.length;
  root.userData.itemCount = root.children.length;
  return root;
}

/* ---- Grafik-Detail Pfeiler 19 (Web): Strassenleben als EINE Gruppe
   `hesepe-streetlife-p19` (userData.isDynamicEffect = true, 0 neue
   PointLights, statisches Welt-Budget unveraendert): 16 flache
   Granit-Bordstein-Segmente (helles Granitgrau, Mitte exakt bei
   groundHeightAt + 0,09 m) entlang der LAB-Zufahrt und an den
   Ortskern-Strassenraendern, 6 deutsche Verkehrs- und Wegweiser-
   schilder (gelbe B68-/B218-Wegweiser, Tempo-30 am LAB-Campus und
   im Ortskern, blaues P-Schild am LAB-Hof, Bahnuebergang-Vorsignal),
   6 warme Schaufenster-Fronten mit farbigen Streifen-Markisen an den
   echten Geschaeften (Nahversorger, Bank, Baumarkt, Tankstelle,
   Sonderposten, Bahnhof-Kiosk) sowie 4 graue Stromverteilerkaesten
   und 2 Picknick-Sitzgruppen. Die Schaufenster leuchten rein ueber
   emissive (tags sanft 0,25, abends bei hour >= 19 || hour < 6
   warmgold 1,9). Alle Teile stehen exakt auf heightAt (Standard:
   groundHeightAt) und abseits von Fahrbahnmitten, LAB-Tuerachse und
   Bulli-Parkzone (4,5 / 13,5, r = 4,2). ---- */
export const STREETLIFE_P19_CFG = {
  curbLiftM: 0.09, curbLen: 3, curbW: 0.35, curbH: 0.18, curbColor: 0xc9c2ae,
  dayIntensity: 0.25, nightIntensity: 1.9, windowEmissive: 0xffc46b,
  signMinRoadClearM: 4.2,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  doorAxis: { x0: 0, z0: 10, x1: 0, z1: 32 }
};
export const STREETLIFE_P19_LAYOUT = {
  /* 16 Granit-Bordsteine: LAB-Zufahrt (x = 0, 7 m breit) Westrand
     x = -4,3 (4) und Ostrand x = 4,3 (3, Bulli-Parkzone bei
     4,5 / 13,5 ausgespart), Ortskern-Nordstrasse Suedrand z = 53,7
     (4), Kirche-Weststrasse Westrand x = 257,7 (3) und
     Suedstrasse Nordrand z = 114,3 (2). */
  curbs: [
    { id: 'lab-west-1', label: 'Granit-Bordstein LAB-Zufahrt West 1', x: -4.3, z: 11.5, ry: Math.PI / 2, road: 'lab-zufahrt-west' },
    { id: 'lab-west-2', label: 'Granit-Bordstein LAB-Zufahrt West 2', x: -4.3, z: 15.5, ry: Math.PI / 2, road: 'lab-zufahrt-west' },
    { id: 'lab-west-3', label: 'Granit-Bordstein LAB-Zufahrt West 3', x: -4.3, z: 19.5, ry: Math.PI / 2, road: 'lab-zufahrt-west' },
    { id: 'lab-west-4', label: 'Granit-Bordstein LAB-Zufahrt West 4', x: -4.3, z: 23.5, ry: Math.PI / 2, road: 'lab-zufahrt-west' },
    { id: 'lab-ost-1', label: 'Granit-Bordstein LAB-Zufahrt Ost 1', x: 4.3, z: 20.5, ry: Math.PI / 2, road: 'lab-zufahrt-ost' },
    { id: 'lab-ost-2', label: 'Granit-Bordstein LAB-Zufahrt Ost 2', x: 4.3, z: 23, ry: Math.PI / 2, road: 'lab-zufahrt-ost' },
    { id: 'lab-ost-3', label: 'Granit-Bordstein LAB-Zufahrt Ost 3', x: 4.3, z: 25.5, ry: Math.PI / 2, road: 'lab-zufahrt-ost' },
    { id: 'ort-nord-1', label: 'Granit-Bordstein Ortskern Nordstrasse 1', x: 220, z: 53.7, ry: 0, road: 'ort-nord-suedrand' },
    { id: 'ort-nord-2', label: 'Granit-Bordstein Ortskern Nordstrasse 2', x: 240, z: 53.7, ry: 0, road: 'ort-nord-suedrand' },
    { id: 'ort-nord-3', label: 'Granit-Bordstein Ortskern Nordstrasse 3', x: 280, z: 53.7, ry: 0, road: 'ort-nord-suedrand' },
    { id: 'ort-nord-4', label: 'Granit-Bordstein Ortskern Nordstrasse 4', x: 320, z: 53.7, ry: 0, road: 'ort-nord-suedrand' },
    { id: 'ort-kirche-1', label: 'Granit-Bordstein Ortskern Kirche-West 1', x: 257.7, z: 66, ry: Math.PI / 2, road: 'ort-kirche-westrand' },
    { id: 'ort-kirche-2', label: 'Granit-Bordstein Ortskern Kirche-West 2', x: 257.7, z: 74, ry: Math.PI / 2, road: 'ort-kirche-westrand' },
    { id: 'ort-kirche-3', label: 'Granit-Bordstein Ortskern Kirche-West 3', x: 257.7, z: 103, ry: Math.PI / 2, road: 'ort-kirche-westrand' },
    { id: 'ort-sued-1', label: 'Granit-Bordstein Ortskern Suedstrasse 1', x: 240, z: 114.3, ry: 0, road: 'ort-sued-nordrand' },
    { id: 'ort-sued-2', label: 'Granit-Bordstein Ortskern Suedstrasse 2', x: 300, z: 114.3, ry: 0, road: 'ort-sued-nordrand' }
  ],
  /* 6 Verkehrs- und Wegweiserschilder, alle >= 4,2 m abseits jeder
     Fahrbahnmitte, frei von Tuerachse (x = 0, z 10..32) und
     Bulli-Parkzone. */
  signs: [
    { id: 'wegweiser-b68', label: 'Wegweiser B68 Osnabrueck / Bramsche', kind: 'wegweiser', x: 189.5, z: 70, ry: -Math.PI / 2, lines: ['B68 OSNABRÜCK', 'BRAMSCHE'] },
    { id: 'wegweiser-b218', label: 'Wegweiser B218 Fuerstenau', kind: 'wegweiser', x: 100, z: 149.5, ry: Math.PI, lines: ['B218 FÜRSTENAU'] },
    { id: 'tempo30-lab', label: 'Tempo 30 LAB-Campus', kind: 'tempo30', x: -30, z: -59, ry: Math.PI, lines: ['30'] },
    { id: 'tempo30-ortskern', label: 'Tempo 30 Ortskern', kind: 'tempo30', x: 205, z: 51, ry: 0, lines: ['30'] },
    { id: 'parkplatz-lab', label: 'Parkplatz LAB-Hof', kind: 'parkplatz', x: 18, z: 8, ry: -Math.PI / 2, lines: ['P'] },
    { id: 'bahn-vorsignal', label: 'Bahnuebergang-Vorsignal', kind: 'bahnvorsignal', x: 352, z: 39, ry: -Math.PI / 2, lines: ['BAHN'] }
  ],
  /* 6 Schaufenster-Fronten an den echten Geschaeften: Dorf-Fassaden
     an der Hauptstrasse (Fronten z = 36,5, Tankstelle suedlich
     z = 28,1), Sonderpostenhalle Westfassade (x = 224) und
     Bahnhofhaus Westfassade (x = 366,5). */
  shopfronts: [
    { id: 'bank', label: 'Sparkasse Hesepe', x: -19, z: 36.45, ry: Math.PI, width: 7, awningColor: 0xb23a2e },
    { id: 'baumarkt', label: 'Baumarkt', x: -5.5, z: 36.45, ry: Math.PI, width: 8, awningColor: 0xff7300 },
    { id: 'nahversorger', label: 'Nahversorger', x: 8, z: 36.45, ry: Math.PI, width: 7, awningColor: 0x2e7a3a },
    { id: 'tankstelle', label: 'Tankstelle', x: 20, z: 28.15, ry: 0, width: 6, awningColor: 0x2456a6 },
    { id: 'sonderposten', label: 'Sonderposten-Markt', x: 223.9, z: -28, ry: -Math.PI / 2, width: 12, awningColor: 0x8a2a1e },
    { id: 'bahnhof-kiosk', label: 'Bahnhof-Kiosk', x: 366.45, z: 90, ry: -Math.PI / 2, width: 6, awningColor: 0x1f7a7a }
  ],
  utilityBoxes: [
    { id: 'strom-lab-west', label: 'Stromverteiler LAB West', x: -16, z: 24, ry: 0 },
    { id: 'strom-rehhagen-b68', label: 'Stromverteiler Im Rehhagen / B68', x: 150, z: -70.6, ry: Math.PI },
    { id: 'strom-ortskern', label: 'Stromverteiler Ortskern', x: 222, z: 52, ry: -Math.PI / 2 },
    { id: 'strom-gewerbe', label: 'Stromverteiler Gewerbegebiet', x: 338, z: -20, ry: Math.PI / 2 }
  ],
  picnicGroups: [
    { id: 'picknick-lab-west', label: 'Picknick-Sitzgruppe LAB-West', x: -24, z: 2, ry: 0.3 },
    { id: 'picknick-ortskern', label: 'Picknick-Sitzgruppe Ortskern', x: 238, z: 68, ry: -0.4 }
  ]
};
export function streetlifeP19WindowIntensityAt(hour) {
  return ruralLightOnAt(hour) ? STREETLIFE_P19_CFG.nightIntensity : STREETLIFE_P19_CFG.dayIntensity;
}

/* Alle Teile als EINE Gruppe `hesepe-streetlife-p19`
   (userData.isDynamicEffect = true, 0 neue PointLights): die 16
   Granit-Bordsteine als EIN InstancedMesh (Mitte je Segment exakt
   bei heightAt + 0,09), die 6 Schilder und 6 Schaufenster-Fronten
   als Untergruppen mit Pfosten/Tafel bzw. Fenster/Rahmen/Markise,
   die 4 Stromverteilerkaesten und 2 Picknick-Sitzgruppen als
   Untergruppen. Jedes Teil steht exakt auf heightAt (Standard:
   groundHeightAt). */
export function createStreetlifeP19(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = STREETLIFE_P19_CFG;
  const L = STREETLIFE_P19_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-streetlife-p19';
  root.userData.isDynamicEffect = true;
  const dummy = new THREE.Object3D();
  /* 16 Granit-Bordsteine als EIN InstancedMesh (flach auf der Verge,
     Mitte exakt bei heightAt + 0,09). */
  const curbMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(1, 1, 1),
    stdMat(C.curbColor, 0.9, 0.02),
    L.curbs.length
  );
  curbMesh.name = 'hesepe-granit-bordsteine';
  curbMesh.userData.isDynamicEffect = true;
  curbMesh.userData.isStreetlifeCurb = true;
  curbMesh.frustumCulled = false;
  curbMesh.receiveShadow = true;
  const curbGroundY = [];
  L.curbs.forEach((def, i) => {
    const gy = hAt(def.x, def.z);
    curbGroundY.push(gy);
    dummy.position.set(def.x, gy + C.curbLiftM, def.z);
    dummy.rotation.set(0, def.ry || 0, 0);
    dummy.scale.set(C.curbLen, C.curbH, C.curbW);
    dummy.updateMatrix();
    curbMesh.setMatrixAt(i, dummy.matrix);
  });
  curbMesh.instanceMatrix.needsUpdate = true;
  root.add(curbMesh);
  /* 6 Verkehrs- und Wegweiserschilder: je ein Pfosten mit Tafel
     (Canvas, ohne DOM Fallback-Farbe je Schildart). */
  const galvMat = stdMat(0xa8adb5, 0.45, 0.6);
  const signBackMat = stdMat(0x2b2f2c, 0.6, 0.3);
  const signGroundY = [];
  for (const def of L.signs) {
    const gy = hAt(def.x, def.z);
    signGroundY.push(gy);
    const big = def.kind === 'wegweiser';
    const panelW = big ? 2.8 : (def.kind === 'bahnvorsignal' ? 1.05 : 0.95);
    const panelH = big ? 1.15 : (def.kind === 'bahnvorsignal' ? 1.35 : 0.95);
    const panelY = big ? 2.55 : 2.3;
    const g = new THREE.Group();
    g.name = `streetlife-sign-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isStreetlifeSign: true, kind: 'trafficSign', signKind: def.kind, id: def.id,
      label: def.label, x: def.x, z: def.z, ry: def.ry || 0, groundY: gy
    };
    const post = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.06, 3.2, 10), galvMat);
    post.name = `streetlife-sign-${def.id}-post`;
    post.position.y = 1.6;
    post.castShadow = true;
    g.add(post);
    boxMesh(g, panelW + 0.12, panelH + 0.12, 0.06, signBackMat, 0, panelY, 0)
      .name = `streetlife-sign-${def.id}-back`;
    const fallback = def.kind === 'wegweiser' ? 0xffd800 : (def.kind === 'parkplatz' ? 0x1a4f9c : 0xf2f0e6);
    const panel = canvasPanel(panelW, panelH, 512, Math.round(512 * panelH / panelW), fallback, (ctx, Wp, Hp) => {
      if (def.kind === 'wegweiser') {
        ctx.fillStyle = '#ffd800';
        ctx.fillRect(0, 0, Wp, Hp);
        ctx.strokeStyle = '#111111';
        ctx.lineWidth = 12;
        ctx.strokeRect(9, 9, Wp - 18, Hp - 18);
        ctx.fillStyle = '#111111';
        ctx.textAlign = 'left';
        ctx.textBaseline = 'middle';
        def.lines.forEach((ln, li) => {
          ctx.font = `900 ${def.lines.length > 1 ? 74 : 92}px "Red Hat Display", Arial, sans-serif`;
          ctx.fillText(ln, 34, def.lines.length > 1 ? Hp * (0.32 + li * 0.4) : Hp / 2 + 4);
        });
        ctx.beginPath();
        ctx.moveTo(Wp - 150, Hp * 0.32);
        ctx.lineTo(Wp - 58, Hp / 2);
        ctx.lineTo(Wp - 150, Hp * 0.68);
        ctx.closePath();
        ctx.fill();
      } else if (def.kind === 'tempo30') {
        ctx.fillStyle = '#f4f1e6';
        ctx.fillRect(0, 0, Wp, Hp);
        ctx.strokeStyle = '#d92323';
        ctx.lineWidth = 34;
        ctx.beginPath();
        ctx.arc(Wp / 2, Hp / 2, Math.min(Wp, Hp) * 0.36, 0, Math.PI * 2);
        ctx.stroke();
        ctx.fillStyle = '#111111';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.font = `900 ${Math.round(Hp * 0.42)}px "Red Hat Display", Arial, sans-serif`;
        ctx.fillText('30', Wp / 2, Hp / 2 + 4);
      } else if (def.kind === 'parkplatz') {
        ctx.fillStyle = '#1a4f9c';
        ctx.fillRect(0, 0, Wp, Hp);
        ctx.strokeStyle = '#ffffff';
        ctx.lineWidth = 12;
        ctx.strokeRect(9, 9, Wp - 18, Hp - 18);
        ctx.fillStyle = '#ffffff';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.font = `900 ${Math.round(Hp * 0.62)}px "Red Hat Display", Arial, sans-serif`;
        ctx.fillText('P', Wp / 2, Hp / 2 + 4);
      } else {
        ctx.fillStyle = '#f4f1e6';
        ctx.fillRect(0, 0, Wp, Hp);
        ctx.strokeStyle = '#d92323';
        ctx.lineWidth = 16;
        ctx.strokeRect(10, 10, Wp - 20, Hp - 20);
        ctx.strokeStyle = '#111111';
        ctx.lineWidth = 26;
        ctx.beginPath();
        ctx.moveTo(Wp * 0.3, Hp * 0.22);
        ctx.lineTo(Wp * 0.7, Hp * 0.62);
        ctx.moveTo(Wp * 0.7, Hp * 0.22);
        ctx.lineTo(Wp * 0.3, Hp * 0.62);
        ctx.stroke();
        ctx.fillStyle = '#111111';
        ctx.textAlign = 'center';
        ctx.font = `900 ${Math.round(Hp * 0.16)}px "Red Hat Display", Arial, sans-serif`;
        ctx.fillText('BAHN', Wp / 2, Hp * 0.86);
      }
    });
    panel.name = `streetlife-sign-${def.id}-panel`;
    panel.position.set(0, panelY, 0.045);
    panel.castShadow = false;
    panel.userData = { isStreetlifeSignPanel: true, kind: 'trafficPanel', signKind: def.kind, id: def.id };
    g.add(panel);
    root.add(g);
  }

  /* 6 Schaufenster-Fronten mit Streifen-Markisen: EIN geteiltes
     Warmgold-Emissive-Material fuer alle Fenster (tags 0,25, abends
     warmgold 1,9 ueber updateStreetlifeP19, 0 PointLights). */
  const windowMat = new THREE.MeshStandardMaterial({
    color: 0x3a3325, emissive: new THREE.Color(C.windowEmissive),
    emissiveIntensity: C.dayIntensity, roughness: 0.25, metalness: 0.1
  });
  const frameMat = stdMat(0x3a3226, 0.6, 0.3);
  const whiteStripeMat = stdMat(0xf4f1e6, 0.85, 0);
  const shopfrontGroundY = [];
  for (const def of L.shopfronts) {
    const gy = hAt(def.x, def.z);
    shopfrontGroundY.push(gy);
    const g = new THREE.Group();
    g.name = `streetlife-shopfront-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isStreetlifeShopfront: true, kind: 'shopfront', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy, width: def.width
    };
    const win = boxMesh(g, def.width, 2.3, 0.08, windowMat, 0, 1.75, 0.02);
    win.name = `streetlife-shopfront-${def.id}-window`;
    win.castShadow = false;
    win.userData = { isStreetlifeWindow: true, kind: 'shopWindow', id: def.id, label: def.label };
    boxMesh(g, def.width + 0.16, 0.14, 0.14, frameMat, 0, 3.0, 0.03)
      .name = `streetlife-shopfront-${def.id}-frame-top`;
    boxMesh(g, def.width + 0.16, 0.14, 0.14, frameMat, 0, 0.55, 0.03)
      .name = `streetlife-shopfront-${def.id}-frame-bottom`;
    for (const sx of [-1, 1]) {
      boxMesh(g, 0.14, 2.58, 0.14, frameMat, sx * (def.width / 2 + 0.01), 1.75, 0.03)
        .name = `streetlife-shopfront-${def.id}-frame-side`;
    }
    for (const mx of [-def.width / 6, def.width / 6]) {
      boxMesh(g, 0.09, 2.3, 0.05, frameMat, mx, 1.75, 0.07)
        .name = `streetlife-shopfront-${def.id}-mullion`;
    }
    boxMesh(g, def.width + 0.3, 0.1, 0.3, HM.concrete, 0, 0.55, 0.08)
      .name = `streetlife-shopfront-${def.id}-sill`;
    /* Farbige Streifen-Markise: 5 abwechselnde Bahnen (Farbe/Weiss)
       auf geneigter Platte mit Front-Valance. */
    const awning = new THREE.Group();
    awning.name = `streetlife-shopfront-${def.id}-awning`;
    awning.position.set(0, 3.4, 0.05);
    awning.rotation.x = 0.38;
    awning.userData = { isStreetlifeAwning: true, kind: 'awning', id: def.id };
    g.add(awning);
    const awningMat = stdMat(def.awningColor, 0.85, 0);
    const stripeW = (def.width + 0.5) / 5;
    for (let si = 0; si < 5; si++) {
      const stripe = boxMesh(awning, stripeW - 0.02, 0.06, 1.15, si % 2 === 0 ? awningMat : whiteStripeMat,
        -((def.width + 0.5) / 2) + stripeW * (si + 0.5), 0, 0.55);
      stripe.name = `streetlife-shopfront-${def.id}-awning-stripe${si}`;
      stripe.castShadow = true;
    }
    boxMesh(awning, def.width + 0.5, 0.28, 0.05, awningMat, 0, -0.12, 1.1)
      .name = `streetlife-shopfront-${def.id}-awning-valance`;
    root.add(g);
  }
  /* 4 graue Stromverteilerkaesten mit Tuer, Griff und Lueftung. */
  const boxGreyMat = stdMat(0x9aa0a3, 0.55, 0.35);
  const boxDoorMat = stdMat(0xaeb5b8, 0.5, 0.35);
  const boxDarkMat = stdMat(0x3c4144, 0.6, 0.3);
  const utilityBoxGroundY = [];
  for (const def of L.utilityBoxes) {
    const gy = hAt(def.x, def.z);
    utilityBoxGroundY.push(gy);
    const g = new THREE.Group();
    g.name = `streetlife-utilitybox-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isStreetlifeUtilityBox: true, kind: 'utilityBox', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy
    };
    boxMesh(g, 0.74, 0.14, 0.52, HM.concrete, 0, 0.07, 0)
      .name = `streetlife-utilitybox-${def.id}-plinth`;
    const body = boxMesh(g, 0.56, 1.05, 0.36, boxGreyMat, 0, 0.665, 0);
    body.name = `streetlife-utilitybox-${def.id}-body`;
    body.castShadow = true;
    boxMesh(g, 0.64, 0.08, 0.44, boxGreyMat, 0, 1.23, 0)
      .name = `streetlife-utilitybox-${def.id}-cap`;
    boxMesh(g, 0.46, 0.9, 0.03, boxDoorMat, 0, 0.66, 0.195)
      .name = `streetlife-utilitybox-${def.id}-door`;
    boxMesh(g, 0.04, 0.16, 0.04, boxDarkMat, 0.16, 0.66, 0.225)
      .name = `streetlife-utilitybox-${def.id}-handle`;
    for (let vi = 0; vi < 3; vi++) {
      boxMesh(g, 0.3, 0.03, 0.02, boxDarkMat, 0, 0.33 + vi * 0.07, 0.2)
        .name = `streetlife-utilitybox-${def.id}-vent${vi}`;
    }
    root.add(g);
  }
  /* 2 Picknick-Sitzgruppen: Holztisch mit 2 Baenken. */
  const picnicGroundY = [];
  for (const def of L.picnicGroups) {
    const gy = hAt(def.x, def.z);
    picnicGroundY.push(gy);
    const g = new THREE.Group();
    g.name = `streetlife-picnic-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isStreetlifePicnic: true, kind: 'picnicGroup', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy
    };
    const top = boxMesh(g, 1.8, 0.06, 0.9, HM.wood, 0, 0.74, 0);
    top.name = `streetlife-picnic-${def.id}-table`;
    top.castShadow = true;
    for (const lx of [-0.75, 0.75]) {
      boxMesh(g, 0.08, 0.74, 0.8, boxDarkMat, lx, 0.37, 0)
        .name = `streetlife-picnic-${def.id}-table-leg`;
    }
    for (const sz of [-0.68, 0.68]) {
      const seat = boxMesh(g, 1.8, 0.05, 0.32, HM.wood, 0, 0.45, sz);
      seat.name = `streetlife-picnic-${def.id}-bench`;
      seat.castShadow = true;
      for (const lx of [-0.75, 0.75]) {
        boxMesh(g, 0.08, 0.45, 0.28, boxDarkMat, lx, 0.225, sz)
          .name = `streetlife-picnic-${def.id}-bench-leg`;
      }
    }
    root.add(g);
  }
  root.userData.curbCount = L.curbs.length;
  root.userData.signCount = L.signs.length;
  root.userData.shopfrontCount = L.shopfronts.length;
  root.userData.utilityBoxCount = L.utilityBoxes.length;
  root.userData.picnicGroupCount = L.picnicGroups.length;
  root.userData.curbGroundY = curbGroundY;
  root.userData.signGroundY = signGroundY;
  root.userData.shopfrontGroundY = shopfrontGroundY;
  root.userData.utilityBoxGroundY = utilityBoxGroundY;
  root.userData.picnicGroundY = picnicGroundY;
  root.userData.windowMaterial = windowMat;
  root.userData.windowMaterials = [windowMat];
  return root;
}
/* Schaltet alle Schaufenster eines Streetlife-Baums (Gruppe, Array
   oder Einzel-Front) auf Tag (0,25) oder Abend/Nacht (1,9) um.
   Rueckgabe: Anzahl umgeschalteter Fenster. Ohne Baum: 0. */
export function updateStreetlifeP19(streetlife, hour) {
  const intensity = streetlifeP19WindowIntensityAt(hour);
  let updated = 0;
  const apply = (o) => {
    if (o && o.userData && o.userData.isStreetlifeWindow && o.material
      && 'emissiveIntensity' in o.material) {
      o.material.emissiveIntensity = intensity;
      updated++;
    }
  };
  if (Array.isArray(streetlife)) {
    for (const s of streetlife) if (s && typeof s.traverse === 'function') s.traverse(apply);
  } else if (streetlife && typeof streetlife.traverse === 'function') {
    streetlife.traverse(apply);
  }
  return updated;
}


/* ---- Grafik-Detail Pfeiler 20 (Web): Niedersachsen-Bauernhof auf den
   freien Feldern (Nordflur z = -278 noerdlich von Im Rehhagen und
   Ostflur (408, 238) suedlich der B218 Richtung Stichkanal): 2 rote
   Klinker-Feldscheunen mit dunklem Satteldach und Holztor (je >= 10 m
   von jeder Fahrbahnmitte in HESEPE_ROADS, frei von LAB-Campus,
   Dorfhaeusern und Windraedern), je 1 verzinktes Getreidesilo direkt
   daneben (Zylinder + Kegeldach + Leiter, metalness 0,78), 16 goldene
   Strohballen in 2er-/3er-Clustern auf den offenen Feldern (alle
   >= 6 m von jeder Fahrbahnmitte, gut sichtbar von Im Rehhagen und
   der B68) und 2 Weide-Unterstaende mit Holzpfosten, schraegem Dach
   und Metall-Traenke auf den Weideflaechen. Alles als EINE Gruppe
   `hesepe-rural-farm-p20` (userData.isDynamicEffect = true, 0 neue
   PointLights), damit das statische Mesh-Budget (353 / 27 / 3985)
   unveraendert bleibt. Jede Untergruppe steht exakt auf
   heightAt(x, z) (Standard: groundHeightAt). ---- */
export const RURAL_FARM_P20_CFG = {
  barnCount: 2, siloCount: 2, strawBaleCount: 16, shelterCount: 2,
  barnW: 12, barnD: 7, barnWallH: 3.8, barnRoofH: 2.2,
  brickColor: 0xa34a36, roofColor: 0x40382f, gateColor: 0x6e5133, gatePlankColor: 0x8a6a42,
  barnRoadClearM: 10, baleRoadClearM: 6, shelterRoadClearM: 10, siloRoadClearM: 10,
  siloR: 1.7, siloH: 7.5, siloRoofH: 1.8,
  siloColor: 0xc8ccd2, siloRoofColor: 0xaeb4bc, siloMetalness: 0.78, troughMetalness: 0.78,
  baleRoundR: 0.75, baleRoundLen: 1.2, baleRectW: 1.2, baleRectH: 0.55, baleRectD: 0.55,
  strawColors: [0xd9a441, 0xe3b04b, 0xc98f2e, 0xe8c25e], strawStrapColor: 0xb57f26,
  shelterRoofColor: 0x707880, shelterPostColor: 0x7a5a38, troughColor: 0x9aa0a8,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 }
};
export const RURAL_FARM_P20_LAYOUT = {
  barns: [
    { id: 'nord', label: 'Klinker-Feldscheune Nordflur', x: -95, z: -278, ry: 0.06, footprintR: 6.95 },
    { id: 'kanal', label: 'Klinker-Feldscheune Stichkanal', x: 408, z: 238, ry: -0.08, footprintR: 6.95 }
  ],
  silos: [
    { id: 'nord', label: 'Getreidesilo Nordflur', barnId: 'nord', x: -84.5, z: -276, ry: 0, offsetM: 10.69, footprintR: 2 },
    { id: 'kanal', label: 'Getreidesilo Stichkanal', barnId: 'kanal', x: 418.5, z: 240, ry: 0, offsetM: 10.69, footprintR: 2 }
  ],
  strawBales: [
    { id: 'nw-1', cluster: 'nord-west', x: -162.2, z: -233.5, ry: 0.4, shape: 'round', tone: 0, footprintR: 1 },
    { id: 'nw-2', cluster: 'nord-west', x: -158.6, z: -231.2, ry: 1.2, shape: 'round', tone: 1, footprintR: 1 },
    { id: 'nw-3', cluster: 'nord-west', x: -160.4, z: -228.6, ry: -0.3, shape: 'rect', tone: 2, footprintR: 0.85 },
    { id: 'no-1', cluster: 'nord-ost', x: 147.8, z: -231.8, ry: 0.9, shape: 'round', tone: 3, footprintR: 1 },
    { id: 'no-2', cluster: 'nord-ost', x: 151.5, z: -228.6, ry: 0.2, shape: 'rect', tone: 0, footprintR: 0.85 },
    { id: 'no-3', cluster: 'nord-ost', x: 149.9, z: -226.2, ry: 1.7, shape: 'round', tone: 1, footprintR: 1 },
    { id: 'sw-1', cluster: 'sued-west', x: -240.5, z: 80.3, ry: 0.3, shape: 'round', tone: 2, footprintR: 1 },
    { id: 'sw-2', cluster: 'sued-west', x: -235.8, z: 83.9, ry: 2, shape: 'round', tone: 3, footprintR: 1 },
    { id: 'sw-3', cluster: 'sued-west', x: -237.2, z: 86.6, ry: -0.5, shape: 'rect', tone: 1, footprintR: 0.85 },
    { id: 'sm-1', cluster: 'sued-mitte', x: -47.3, z: 110.8, ry: 0.8, shape: 'round', tone: 0, footprintR: 1 },
    { id: 'sm-2', cluster: 'sued-mitte', x: -43.6, z: 113.4, ry: 0.1, shape: 'rect', tone: 3, footprintR: 0.85 },
    { id: 'ks-1', cluster: 'kanal-sued', x: 299.8, z: 210.4, ry: 0.5, shape: 'round', tone: 1, footprintR: 1 },
    { id: 'ks-2', cluster: 'kanal-sued', x: 303.9, z: 213.8, ry: -0.2, shape: 'rect', tone: 2, footprintR: 0.85 },
    { id: 'ks-3', cluster: 'kanal-sued', x: 301.5, z: 216.9, ry: 1.4, shape: 'round', tone: 3, footprintR: 1 },
    { id: 'kn-1', cluster: 'kanal-nord', x: 292.7, z: -186.8, ry: 0.7, shape: 'round', tone: 2, footprintR: 1 },
    { id: 'kn-2', cluster: 'kanal-nord', x: 296.4, z: -183.5, ry: -0.4, shape: 'round', tone: 0, footprintR: 1 }
  ],
  shelters: [
    { id: 'nord-weide', label: 'Weide-Unterstand Nordflur', x: -175, z: -228, ry: 0.12, footprintR: 3.1 },
    { id: 'sued-weide', label: 'Weide-Unterstand Suedweide', x: -380, z: 95, ry: -0.08, footprintR: 3.1 }
  ]
};

export function createRuralFarmP20(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = RURAL_FARM_P20_CFG;
  const L = RURAL_FARM_P20_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-rural-farm-p20';
  root.userData.isDynamicEffect = true;
  const brickMat = stdMat(C.brickColor, 0.92, 0.02);
  const roofMat = stdMat(C.roofColor, 0.9, 0.05);
  const gateMat = stdMat(C.gateColor, 0.85, 0);
  const gatePlankMat = stdMat(C.gatePlankColor, 0.9, 0);
  const postMat = stdMat(C.shelterPostColor, 0.95, 0);
  const siloMat = stdMat(C.siloColor, 0.35, C.siloMetalness);
  const siloRoofMat = stdMat(C.siloRoofColor, 0.45, C.siloMetalness);
  const ladderMat = stdMat(0x8f959d, 0.4, C.siloMetalness);
  const troughMat = stdMat(C.troughColor, 0.4, C.troughMetalness);
  const shelterRoofMat = stdMat(C.shelterRoofColor, 0.5, 0.6);
  const waterMat = stdMat(0x3d6b6e, 0.25, 0.3);
  const windowMat = stdMat(0x2b3438, 0.35, 0.2);
  const strawMats = C.strawColors.map((c) => stdMat(c, 0.95, 0));
  const strapMat = stdMat(C.strawStrapColor, 0.95, 0);
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 16) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  const farmGroup = (kind, def, prefix) => {
    const g = new THREE.Group();
    g.name = `${prefix}-${def.id}`;
    const gy = hAt(def.x, def.z);
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = { isRuralFarmP20: true, kind, id: def.id, label: def.label || def.id, x: def.x, z: def.z, ry: def.ry || 0, groundY: gy, footprintR: def.footprintR || 1 };
    root.add(g);
    return g;
  };
  /* 2 Klinker-Feldscheunen: Plinthsockel, Mauerwerk, Giebel-Dreiecke,
     dunkle Satteldach-Haelften mit Firstbalken, grosses Holztor mit
     Querriegeln an der Laengsseite und kleiner Lofttuer im Ostgiebel. */
  for (const def of L.barns) {
    const g = farmGroup('barn', def, 'rural-barn');
    part(g, C.barnW + 0.3, 0.5, C.barnD + 0.3, HM.concreteDark, 0, 0.25, 0).name = `rural-barn-${def.id}-plinth`;
    part(g, C.barnW, C.barnWallH, C.barnD, brickMat, 0, C.barnWallH / 2, 0).name = `rural-barn-${def.id}-walls`;
    const wallTop = C.barnWallH;
    const ridgeY = wallTop + C.barnRoofH;
    const hw = C.barnW / 2;
    const hd = C.barnD / 2;
    const gablePos = [];
    for (const sx of [-hw, hw]) {
      gablePos.push(sx, wallTop, -hd, sx, wallTop, hd, sx, ridgeY, 0);
    }
    const gableGeo = new THREE.BufferGeometry();
    gableGeo.setAttribute('position', new THREE.Float32BufferAttribute(gablePos, 3));
    gableGeo.computeVertexNormals();
    const gable = new THREE.Mesh(gableGeo, new THREE.MeshStandardMaterial({ color: C.brickColor, roughness: 0.92, metalness: 0.02, side: THREE.DoubleSide }));
    gable.name = `rural-barn-${def.id}-gables`;
    gable.castShadow = true;
    g.add(gable);
    const slopeLen = Math.hypot(hd + 0.45, C.barnRoofH + 0.18);
    const roofAng = Math.atan2(C.barnRoofH + 0.18, hd + 0.45);
    const roofY = (ridgeY + wallTop - 0.15) / 2;
    const roofS = part(g, C.barnW + 0.8, 0.16, slopeLen, roofMat, 0, roofY, hd / 2 + 0.22);
    roofS.rotation.x = roofAng;
    roofS.name = `rural-barn-${def.id}-roof-sued`;
    const roofN = part(g, C.barnW + 0.8, 0.16, slopeLen, roofMat, 0, roofY, -(hd / 2 + 0.22));
    roofN.rotation.x = -roofAng;
    roofN.name = `rural-barn-${def.id}-roof-nord`;
    part(g, C.barnW + 0.7, 0.18, 0.3, roofMat, 0, ridgeY + 0.02, 0).name = `rural-barn-${def.id}-ridge`;
    part(g, 3.8, 2.9, 0.14, gateMat, -0.8, 1.55, hd + 0.07).name = `rural-barn-${def.id}-gate`;
    part(g, 3.8, 0.22, 0.05, gatePlankMat, -0.8, 0.9, hd + 0.16).name = `rural-barn-${def.id}-gate-plank0`;
    part(g, 3.8, 0.22, 0.05, gatePlankMat, -0.8, 2.2, hd + 0.16).name = `rural-barn-${def.id}-gate-plank1`;
    part(g, 0.24, 2.9, 0.05, gatePlankMat, -0.8, 1.55, hd + 0.16).name = `rural-barn-${def.id}-gate-strip`;
    part(g, 4.2, 0.25, 0.2, gateMat, -0.8, 3.08, hd + 0.1).name = `rural-barn-${def.id}-gate-beam`;
    part(g, 0.1, 1.1, 1.2, gateMat, hw + 0.05, wallTop + 0.95, 0).name = `rural-barn-${def.id}-loft-door`;
    let wi = 0;
    for (const sz of [-1, 1]) {
      for (const sx of [-3.4, 3.4]) {
        part(g, 1.1, 0.9, 0.08, windowMat, sx, 2.2, sz * (hd + 0.04)).name = `rural-barn-${def.id}-window${wi++}`;
      }
    }
  }
  /* 2 Getreidesilos direkt neben den Scheunen: verzinkter Zylinder
     (metalness 0,78) auf Betonsockel, 2 Ringbaender, Kegeldach mit
     Kappe und Leiterstreifen mit 10 Sprossen an der Suedseite. */
  for (const def of L.silos) {
    const g = farmGroup('silo', def, 'rural-silo');
    g.userData.barnId = def.barnId;
    g.userData.offsetM = def.offsetM;
    cyl(g, C.siloR + 0.2, C.siloR + 0.25, 0.4, HM.concrete, 0, 0.2, 0, 18).name = `rural-silo-${def.id}-base`;
    cyl(g, C.siloR, C.siloR, C.siloH, siloMat, 0, 0.4 + C.siloH / 2, 0, 18).name = `rural-silo-${def.id}-body`;
    [2.9, 5.4].forEach((by, bi) => {
      cyl(g, C.siloR + 0.04, C.siloR + 0.04, 0.14, ladderMat, 0, by, 0, 18).name = `rural-silo-${def.id}-band${bi}`;
    });
    const cone = new THREE.Mesh(new THREE.ConeGeometry(C.siloR + 0.28, C.siloRoofH, 18), siloRoofMat);
    cone.name = `rural-silo-${def.id}-roof`;
    cone.position.set(0, 0.4 + C.siloH + C.siloRoofH / 2, 0);
    cone.castShadow = true;
    g.add(cone);
    cyl(g, 0.32, 0.38, 0.4, siloRoofMat, 0, 0.4 + C.siloH + C.siloRoofH + 0.12, 0, 12).name = `rural-silo-${def.id}-cap`;
    part(g, 0.5, C.siloH, 0.1, ladderMat, 0, 0.4 + C.siloH / 2, C.siloR - 0.04).name = `rural-silo-${def.id}-ladder`;
    for (let r = 0; r < 10; r++) {
      part(g, 0.44, 0.07, 0.06, ladderMat, 0, 0.9 + r * 0.72, C.siloR + 0.04).name = `rural-silo-${def.id}-ladder-rung${r}`;
    }
  }
  /* 16 Strohballen in 2er-/3er-Clustern: runde Ballen als liegender
     Zylinder (R 0,75, Laenge 1,2) mit 2 Bindebaendern, eckige Ballen
     als Quader (1,2 x 0,55 x 0,55) mit 2 Bindebaendern, in warmen
     Strohtoenen aus RURAL_FARM_P20_CFG.strawColors. */
  let roundCount = 0;
  let rectCount = 0;
  for (const def of L.strawBales) {
    const g = farmGroup('strawBale', def, 'rural-bale');
    g.userData.cluster = def.cluster;
    g.userData.shape = def.shape;
    g.userData.tone = def.tone;
    const mat = strawMats[((def.tone % strawMats.length) + strawMats.length) % strawMats.length];
    if (def.shape === 'round') {
      roundCount++;
      const body = new THREE.Mesh(new THREE.CylinderGeometry(C.baleRoundR, C.baleRoundR, C.baleRoundLen, 14), mat);
      body.name = `rural-bale-${def.id}-body`;
      body.rotation.z = Math.PI / 2;
      body.position.set(0, C.baleRoundR, 0);
      body.castShadow = true;
      g.add(body);
      for (const bx of [-0.35, 0.35]) {
        const band = new THREE.Mesh(new THREE.CylinderGeometry(C.baleRoundR + 0.02, C.baleRoundR + 0.02, 0.1, 14), strapMat);
        band.name = `rural-bale-${def.id}-band`;
        band.rotation.z = Math.PI / 2;
        band.position.set(bx, C.baleRoundR, 0);
        g.add(band);
      }
    } else {
      rectCount++;
      part(g, C.baleRectW, C.baleRectH, C.baleRectD, mat, 0, C.baleRectH / 2, 0).name = `rural-bale-${def.id}-body`;
      for (const bx of [-0.3, 0.3]) {
        part(g, 0.14, C.baleRectH + 0.06, C.baleRectD + 0.06, strapMat, bx, C.baleRectH / 2, 0).name = `rural-bale-${def.id}-strap`;
      }
    }
  }
  /* 2 Weide-Unterstaende: 4 Holzpfosten (Rueckseite hoeher), schraeges
     Dach, Rueck- und Seitenplanken, Metall-Traenke mit Wasser auf
     Beinen und ein Heu-Haufen aus Stroh. */
  for (const def of L.shelters) {
    const g = farmGroup('pastureShelter', def, 'rural-shelter');
    const posts = [[-2.2, -1.35, 2.75], [2.2, -1.35, 2.75], [-2.2, 1.35, 2.2], [2.2, 1.35, 2.2]];
    posts.forEach(([px, pz, ph], pi) => {
      part(g, 0.16, ph, 0.16, postMat, px, ph / 2, pz).name = `rural-shelter-${def.id}-post${pi}`;
    });
    const roof = part(g, 5.6, 0.1, 3.8, shelterRoofMat, 0, 2.62, 0);
    roof.rotation.x = 0.16;
    roof.name = `rural-shelter-${def.id}-roof`;
    part(g, 4.8, 0.14, 0.14, postMat, 0, 2.68, -1.35).name = `rural-shelter-${def.id}-beam-back`;
    [0.95, 1.35, 1.75].forEach((py, pi) => {
      part(g, 4.7, 0.3, 0.07, postMat, 0, py, -1.35).name = `rural-shelter-${def.id}-backplank${pi}`;
    });
    [1.15, 1.55].forEach((py, pi) => {
      part(g, 0.07, 0.3, 2.7, postMat, -2.2, py, 0).name = `rural-shelter-${def.id}-sideplank${pi}`;
    });
    for (const lx of [-0.9, 0.9]) {
      part(g, 0.12, 0.3, 0.5, postMat, lx, 0.15, 0.95).name = `rural-shelter-${def.id}-trough-leg`;
    }
    part(g, 2.3, 0.42, 0.62, troughMat, 0, 0.42, 0.95).name = `rural-shelter-${def.id}-trough`;
    part(g, 2.42, 0.08, 0.72, troughMat, 0, 0.65, 0.95).name = `rural-shelter-${def.id}-trough-rim`;
    part(g, 2.1, 0.05, 0.44, waterMat, 0, 0.64, 0.95).name = `rural-shelter-${def.id}-trough-water`;
    part(g, 1.3, 0.35, 0.85, strawMats[0], -1.2, 0.18, -0.4).name = `rural-shelter-${def.id}-hay`;
  }
  root.userData.barnCount = L.barns.length;
  root.userData.siloCount = L.silos.length;
  root.userData.strawBaleCount = L.strawBales.length;
  root.userData.shelterCount = L.shelters.length;
  root.userData.roundBaleCount = roundCount;
  root.userData.rectBaleCount = rectCount;
  return root;
}

/* ---- Grafik-Detail Pfeiler 22 (Web): Stichkanal-Anleger mit
   Holzsteg/Pollern, 2 deutsche Eisenbahn-Lichtsignale am Bahnhof
   Hesepe und Dorf-Biergarten mit Lichterketten im Ortskern als EINE
   Gruppe `hesepe-canal-biergarten-p22` (userData.isDynamicEffect =
   true, 0 neue PointLights): Holz-Anlegesteg am Westufer des
   Stichkanals (canalX = 460, Steg bei z = 78, weit abseits der
   B218-Bruecke bei z = 140) mit 4 anthrazitfarbenen
   Festmacher-Pollern, rot-weissem Rettungsring-Pfosten und
   blau-weissem Kanal-Kilometerschild; 2 graue Signalmasten mit
   schwarz-weissem Signalschirm, gruenem/rotem Signallicht
   (emissiveIntensity) und weiss-rotem Mastschild-Streifen an der
   RB18-Strecke (railX = 360, >= 4,5 m von der Gleismitte und
   >= 4,5 m abseits aller Strassen); Biergarten-Terrasse im
   Ortskern (225, 122) mit 3 Biertisch-Garnituren, 2 bunten
   Sonnenschirmen und 4 warmgoldenen Lichterketten-Lampen auf
   Holzpfosten (tags 0,2, abends/nachts ab 19:00 bzw. vor 06:00
   warmgold 2,2 ueber updateCanalBiergartenP22, 0 PointLights),
   frei von Gebaeuden, Tueren und Fahrbahnen; dazu 2
   Kanal-Radweg-Rastplaetze mit Holz-Infotafel
   "STICHKANAL-RADWEG BRAMSCHE", Rastbank und Papierkorb an der
   Westseite des Stichkanals. Alles steht exakt auf
   heightAt(x, z) (Standard: groundHeightAt). ---- */
export const CANAL_BIERGARTEN_P22_CFG = {
  woodColor: 0x8a6a3d, woodDarkColor: 0x6b4f2a, benchWoodColor: 0xb08a54,
  deckY: 0.55, deckLen: 6.0, deckW: 3.4,
  pollerColor: 0x2e3236, pollerH: 0.85,
  lifebuoyRed: 0xc23b2a, lifebuoyWhite: 0xf2f0e6,
  kmSignBlue: '#1d4e89', kmSignText: 'STICHKANAL km 12,4',
  signalMastH: 3.8, signalMastColor: 0x8a9096,
  signalScreenW: 0.66, signalScreenH: 1.15,
  signalGreen: 0x18c95e, signalRed: 0xe02a1e,
  signalOnIntensity: 2.6, signalOffIntensity: 0.15,
  signalMinTrackDistM: 3.2, signalMinRoadDistM: 4.5,
  lampColor: 0xffc65c, lampPostH: 2.6, lampPostColor: 0x6b4f2a,
  dayIntensity: 0.2, nightIntensity: 2.2,
  umbrellaColors: [0xb23a2e, 0x2e7a3a],
  tableWoodColor: 0xb08a54,
  boardTitle: 'STICHKANAL-RADWEG BRAMSCHE'
};
export const CANAL_BIERGARTEN_P22_LAYOUT = {
  jetty: { id: 'stichkanal-anleger', label: 'Stichkanal-Anleger Hesepe', x: 451.2, z: 78, ry: 0 },
  bollards: [
    { id: 'poller-1', label: 'Festmacher-Poller 1', x: 450.8, z: 72 },
    { id: 'poller-2', label: 'Festmacher-Poller 2', x: 450.8, z: 75.5 },
    { id: 'poller-3', label: 'Festmacher-Poller 3', x: 450.8, z: 80.5 },
    { id: 'poller-4', label: 'Festmacher-Poller 4', x: 450.8, z: 84 }
  ],
  lifebuoy: { id: 'rettungsring', label: 'Rettungsring-Pfosten', x: 449.4, z: 78, ry: -Math.PI / 2 },
  kmSign: { id: 'kanal-kilometerschild', label: 'Kanal-Kilometerschild', x: 449.4, z: 65.5, ry: -Math.PI / 2 },
  signals: [
    { id: 'signal-nord', label: 'Eisenbahn-Signal Nord', x: 355.5, z: 62, ry: 0, aspect: 'green' },
    { id: 'signal-sued', label: 'Eisenbahn-Signal Sued', x: 355.5, z: 118, ry: Math.PI, aspect: 'red' }
  ],
  biergarten: { id: 'dorf-biergarten', label: 'Dorf-Biergarten Hesepe', x: 225, z: 122, ry: 0 },
  garnituren: [
    { id: 'garnitur-1', label: 'Biertisch-Garnitur 1', x: 221.8, z: 120.2, ry: 0.12 },
    { id: 'garnitur-2', label: 'Biertisch-Garnitur 2', x: 228.2, z: 120.8, ry: -0.08 },
    { id: 'garnitur-3', label: 'Biertisch-Garnitur 3', x: 225, z: 124.6, ry: 0.3 }
  ],
  umbrellas: [
    { id: 'schirm-1', label: 'Sonnenschirm Rot', x: 221.8, z: 120.2, color: 0xb23a2e },
    { id: 'schirm-2', label: 'Sonnenschirm Gruen', x: 228.2, z: 120.8, color: 0x2e7a3a }
  ],
  lampPosts: [
    { id: 'lampe-nw', label: 'Lichterketten-Lampe Nordwest', x: 221, z: 119 },
    { id: 'lampe-no', label: 'Lichterketten-Lampe Nordost', x: 229, z: 119 },
    { id: 'lampe-sw', label: 'Lichterketten-Lampe Suedwest', x: 221, z: 125 },
    { id: 'lampe-so', label: 'Lichterketten-Lampe Suedost', x: 229, z: 125 }
  ],
  restPlaces: [
    { id: 'rast-nord', label: 'Kanal-Radweg-Rastplatz Nord', x: 448.5, z: -40, ry: -Math.PI / 2 },
    { id: 'rast-sued', label: 'Kanal-Radweg-Rastplatz Sued', x: 448.5, z: 200, ry: -Math.PI / 2 }
  ]
};
export function canalBiergartenLampIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? CANAL_BIERGARTEN_P22_CFG.nightIntensity
    : CANAL_BIERGARTEN_P22_CFG.dayIntensity;
}
/* Alle Teile als EINE Gruppe `hesepe-canal-biergarten-p22`
   (userData.isDynamicEffect = true, 0 neue PointLights): Anleger
   mit Holzsteg (Planken+TEX-Holzton), 4 Pollern, Rettungsring und
   Kilometerschild, 2 Bahn-Signale (Lichter nur emissive), der
   Biergarten (3 Garnituren, 2 Schirme, 4 Lichterketten-Lampen mit
   geteilter Emissive-Intensitaet plus 4 Ketten-Boegen) und die 2
   Radweg-Rastplaetze (Infotafel, Bank, Papierkorb). Jede
   Untergruppe steht exakt auf heightAt(x, z). */
export function createCanalBiergartenP22(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = CANAL_BIERGARTEN_P22_CFG;
  const L = CANAL_BIERGARTEN_P22_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-canal-biergarten-p22';
  root.userData.isDynamicEffect = true;
  const woodMat = stdMat(C.woodColor, 0.85, 0);
  const woodDarkMat = stdMat(C.woodDarkColor, 0.9, 0);
  const benchWoodMat = stdMat(C.benchWoodColor, 0.8, 0);
  const tableWoodMat = stdMat(C.tableWoodColor, 0.75, 0);
  const anthraciteMat = stdMat(C.pollerColor, 0.5, 0.5);
  const whiteMat = stdMat(0xf2f0e6, 0.55, 0);
  /* Steg-Planken mit feiner Holzmaserung (TEX), ohne DOM Fallback. */
  const deckMat = (() => {
    if (typeof document !== 'undefined' && document.createElement) {
      const c = document.createElement('canvas');
      c.width = 256;
      c.height = 256;
      const g2 = c.getContext('2d');
      g2.fillStyle = '#8a6a3d';
      g2.fillRect(0, 0, 256, 256);
      for (let i = 0; i < 46; i++) {
        g2.fillStyle = i % 2 ? 'rgba(90,64,34,0.35)' : 'rgba(176,138,84,0.35)';
        g2.fillRect(0, (i * 37) % 256, 256, 2 + (i % 3));
      }
      const tex = new THREE.CanvasTexture(c);
      tex.colorSpace = THREE.SRGBColorSpace;
      tex.wrapS = THREE.RepeatWrapping;
      tex.wrapT = THREE.RepeatWrapping;
      tex.anisotropy = 4;
      return new THREE.MeshStandardMaterial({ map: tex, roughness: 0.85, metalness: 0 });
    }
    return stdMat(C.woodColor, 0.85, 0);
  })();
  /* ---- Stichkanal-Anleger am Westufer (Hesepe-Seite) ---- */
  const jettyDef = L.jetty;
  const jettyGY = hAt(jettyDef.x, jettyDef.z);
  const jetty = new THREE.Group();
  jetty.name = 'canal-jetty-' + jettyDef.id;
  jetty.position.set(jettyDef.x, jettyGY, jettyDef.z);
  jetty.rotation.y = jettyDef.ry;
  jetty.userData = {
    isCanalBiergartenP22Part: true, kind: 'jetty', id: jettyDef.id,
    label: jettyDef.label, x: jettyDef.x, z: jettyDef.z, ry: jettyDef.ry,
    groundY: jettyGY, deckY: jettyGY + C.deckY
  };
  for (let i = 0; i < 8; i++) {
    const px = -C.deckLen / 2 + 0.375 + i * 0.75;
    boxMesh(jetty, 0.62, 0.1, C.deckW, deckMat, px, 0.5, 0)
      .name = 'canal-jetty-' + jettyDef.id + '-plank' + (i + 1);
  }
  for (const bz of [-1.25, 1.25]) {
    boxMesh(jetty, C.deckLen, 0.16, 0.2, woodDarkMat, 0, 0.37, bz)
      .name = 'canal-jetty-' + jettyDef.id + '-beam';
    boxMesh(jetty, C.deckLen, 0.14, 0.06, woodDarkMat, 0, 0.48, bz > 0 ? 1.68 : -1.68)
      .name = 'canal-jetty-' + jettyDef.id + '-trim';
  }
  for (const [px, pz] of [[-2.7, -1.35], [-2.7, 1.35], [2.7, -1.35], [2.7, 1.35]]) {
    const pile = new THREE.Mesh(new THREE.CylinderGeometry(0.11, 0.13, 1.3, 10), woodDarkMat);
    pile.name = 'canal-jetty-' + jettyDef.id + '-pile';
    pile.position.set(px, -0.1, pz);
    pile.castShadow = true;
    jetty.add(pile);
  }
  for (const def of L.bollards) {
    const gy = hAt(def.x, def.z);
    const bg = new THREE.Group();
    bg.name = 'canal-bollard-' + def.id;
    bg.position.set(def.x - jettyDef.x, gy - jettyGY, def.z - jettyDef.z);
    bg.userData = {
      isCanalBiergartenP22Part: true, kind: 'bollard', id: def.id,
      label: def.label, x: def.x, z: def.z, groundY: gy
    };
    const body = new THREE.Mesh(new THREE.CylinderGeometry(0.13, 0.17, C.pollerH, 12), anthraciteMat);
    body.name = 'canal-bollard-' + def.id + '-body';
    body.position.y = C.pollerH / 2;
    body.castShadow = true;
    bg.add(body);
    const band = new THREE.Mesh(new THREE.CylinderGeometry(0.145, 0.145, 0.09, 12), whiteMat);
    band.name = 'canal-bollard-' + def.id + '-band';
    band.position.y = 0.62;
    bg.add(band);
    const cap = new THREE.Mesh(new THREE.CylinderGeometry(0.19, 0.19, 0.08, 12), anthraciteMat);
    cap.name = 'canal-bollard-' + def.id + '-cap';
    cap.position.y = C.pollerH + 0.04;
    cap.castShadow = true;
    bg.add(cap);
    jetty.add(bg);
  }
  root.add(jetty);
  /* Rettungsring-Pfosten (rot-weiss) am Anleger. */
  {
    const def = L.lifebuoy;
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = 'canal-lifebuoy-' + def.id;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry;
    g.userData = {
      isCanalBiergartenP22Part: true, kind: 'lifebuoyPost', id: def.id,
      label: def.label, x: def.x, z: def.z, ry: def.ry, groundY: gy
    };
    const post = new THREE.Mesh(new THREE.CylinderGeometry(0.06, 0.08, 1.7, 10), whiteMat);
    post.name = 'canal-lifebuoy-' + def.id + '-post';
    post.position.set(0, 0.85, -0.1);
    post.castShadow = true;
    g.add(post);
    const ring = new THREE.Mesh(
      new THREE.TorusGeometry(0.34, 0.1, 10, 24),
      stdMat(C.lifebuoyRed, 0.5, 0)
    );
    ring.name = 'canal-lifebuoy-' + def.id + '-ring';
    ring.position.set(0, 1.25, 0.02);
    ring.castShadow = true;
    g.add(ring);
    for (const [sx, sy] of [[0, 0.34], [0, -0.34], [0.34, 0], [-0.34, 0]]) {
      boxMesh(g, 0.16, 0.16, 0.22, whiteMat, sx, 1.25 + sy, 0.02)
        .name = 'canal-lifebuoy-' + def.id + '-strap';
    }
    root.add(g);
  }
  /* Blau-weisses Kanal-Kilometerschild am Uferweg. */
  {
    const def = L.kmSign;
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = 'canal-kmsign-' + def.id;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry;
    g.userData = {
      isCanalBiergartenP22Part: true, kind: 'kmSign', id: def.id,
      label: def.label, x: def.x, z: def.z, ry: def.ry, groundY: gy, text: C.kmSignText
    };
    const post = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.07, 1.9, 10), anthraciteMat);
    post.name = 'canal-kmsign-' + def.id + '-post';
    post.position.y = 0.95;
    post.castShadow = true;
    g.add(post);
    boxMesh(g, 1.24, 0.74, 0.06, anthraciteMat, 0, 1.55, 0)
      .name = 'canal-kmsign-' + def.id + '-back';
    const panel = canvasPanel(1.12, 0.62, 512, 288, 0x1d4e89, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#1d4e89';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.strokeStyle = '#ffffff';
      ctx.lineWidth = 10;
      ctx.strokeRect(10, 10, Wp - 20, Hp - 20);
      ctx.fillStyle = '#ffffff';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.font = '900 74px "Red Hat Display", Arial, sans-serif';
      ctx.fillText('STICHKANAL', Wp / 2, 104);
      ctx.font = '800 58px "Red Hat Text", Arial, sans-serif';
      ctx.fillText('km 12,4', Wp / 2, 196);
    });
    panel.name = 'canal-kmsign-' + def.id + '-panel';
    panel.position.set(0, 1.55, 0.045);
    panel.castShadow = false;
    g.add(panel);
    root.add(g);
  }
  /* ---- 2 deutsche Eisenbahn-Lichtsignale am Bahnhof Hesepe ---- */
  const mastMat = stdMat(C.signalMastColor, 0.45, 0.6);
  const screenBlackMat = stdMat(0x1d1d20, 0.55, 0.2);
  const screenWhiteMat = stdMat(0xf2f0e6, 0.55, 0);
  const signalLampMats = {};
  for (const def of L.signals) {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = 'rail-signal-' + def.id;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry;
    const greenMat = new THREE.MeshStandardMaterial({
      color: C.signalGreen, emissive: new THREE.Color(C.signalGreen),
      emissiveIntensity: def.aspect === 'green' ? C.signalOnIntensity : C.signalOffIntensity,
      roughness: 0.35, metalness: 0
    });
    const redMat = new THREE.MeshStandardMaterial({
      color: C.signalRed, emissive: new THREE.Color(C.signalRed),
      emissiveIntensity: def.aspect === 'red' ? C.signalOnIntensity : C.signalOffIntensity,
      roughness: 0.35, metalness: 0
    });
    signalLampMats[def.id] = { green: greenMat, red: redMat };
    g.userData = {
      isCanalBiergartenP22Part: true, kind: 'railSignal', id: def.id,
      label: def.label, x: def.x, z: def.z, ry: def.ry, groundY: gy,
      aspect: def.aspect, greenMaterial: greenMat, redMaterial: redMat
    };
    boxMesh(g, 0.5, 0.3, 0.5, mastMat, 0, 0.15, 0)
      .name = 'rail-signal-' + def.id + '-base';
    const mast = new THREE.Mesh(
      new THREE.CylinderGeometry(0.06, 0.09, C.signalMastH, 12), mastMat
    );
    mast.name = 'rail-signal-' + def.id + '-mast';
    mast.position.y = C.signalMastH / 2;
    mast.castShadow = true;
    g.add(mast);
    boxMesh(g, C.signalScreenW, C.signalScreenH, 0.08, screenWhiteMat, 0, 3.15, -0.02)
      .name = 'rail-signal-' + def.id + '-screen-back';
    boxMesh(g, C.signalScreenW - 0.12, C.signalScreenH - 0.12, 0.06, screenBlackMat, 0, 3.15, 0.03)
      .name = 'rail-signal-' + def.id + '-screen';
    const mkLamp = (kind, mat, ly) => {
      const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.14, 12, 10), mat);
      lamp.name = 'rail-signal-' + def.id + '-lamp-' + kind;
      lamp.position.set(0, ly, 0.1);
      lamp.castShadow = false;
      lamp.userData = {
        isSignalLamp: true, kind: 'signalLamp', lampKind: kind,
        id: def.id, signalId: def.id
      };
      g.add(lamp);
      return lamp;
    };
    mkLamp('green', greenMat, 3.45);
    mkLamp('red', redMat, 2.85);
    boxMesh(g, 0.3, 0.55, 0.04, screenWhiteMat, 0, 1.5, 0.09)
      .name = 'rail-signal-' + def.id + '-mastschild-back';
    const shield = canvasPanel(0.26, 0.5, 128, 256, 0xf2f0e6, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#f2f0e6';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.fillStyle = '#c23b2a';
      ctx.fillRect(0, 18, Wp, 30);
      ctx.fillRect(0, Hp - 48, Wp, 30);
      ctx.fillRect(0, Hp / 2 - 14, Wp, 28);
      ctx.strokeStyle = '#1d1d20';
      ctx.lineWidth = 8;
      ctx.strokeRect(4, 4, Wp - 8, Hp - 8);
    });
    shield.name = 'rail-signal-' + def.id + '-mastschild';
    shield.position.set(0, 1.5, 0.115);
    shield.castShadow = false;
    g.add(shield);
    root.add(g);
  }
  /* ---- Dorf-Biergarten / Imbiss-Terrasse im Ortskern ---- */
  const lampMat = new THREE.MeshStandardMaterial({
    color: 0x8a6a2a, emissive: new THREE.Color(C.lampColor),
    emissiveIntensity: C.dayIntensity, roughness: 0.4, metalness: 0.05
  });
  const biergartenDef = L.biergarten;
  const biergartenGY = hAt(biergartenDef.x, biergartenDef.z);
  const biergarten = new THREE.Group();
  biergarten.name = 'biergarten-' + biergartenDef.id;
  biergarten.position.set(biergartenDef.x, biergartenGY, biergartenDef.z);
  biergarten.rotation.y = biergartenDef.ry;
  biergarten.userData = {
    isCanalBiergartenP22Part: true, kind: 'biergarten', id: biergartenDef.id,
    label: biergartenDef.label, x: biergartenDef.x, z: biergartenDef.z,
    ry: biergartenDef.ry, groundY: biergartenGY
  };
  const localOf = (def) => ({
    x: def.x - biergartenDef.x, z: def.z - biergartenDef.z
  });
  for (const def of L.garnituren) {
    const gy = hAt(def.x, def.z);
    const loff = localOf(def);
    const g = new THREE.Group();
    g.name = 'biergarten-' + def.id;
    g.position.set(loff.x, gy - biergartenGY, loff.z);
    g.rotation.y = def.ry;
    g.userData = {
      isCanalBiergartenP22Part: true, kind: 'biertischGarnitur', id: def.id,
      label: def.label, x: def.x, z: def.z, ry: def.ry, groundY: gy
    };
    boxMesh(g, 2.2, 0.07, 0.95, tableWoodMat, 0, 0.74, 0)
      .name = 'biergarten-' + def.id + '-tabletop';
    for (const lx of [-0.95, 0.95]) {
      boxMesh(g, 0.08, 0.7, 0.8, woodDarkMat, lx, 0.37, 0)
        .name = 'biergarten-' + def.id + '-leg';
    }
    for (const side of [-1, 1]) {
      const stag = side < 0 ? 'n' : 's';
      boxMesh(g, 2.2, 0.06, 0.34, benchWoodMat, 0, 0.46, side * 0.88)
        .name = 'biergarten-' + def.id + '-bench-seat-' + stag;
      for (const lx of [-0.9, 0.9]) {
        boxMesh(g, 0.08, 0.43, 0.3, woodDarkMat, lx, 0.215, side * 0.88)
          .name = 'biergarten-' + def.id + '-bench-leg-' + stag;
      }
    }
    biergarten.add(g);
  }
  for (const def of L.umbrellas) {
    const gy = hAt(def.x, def.z);
    const loff = localOf(def);
    const g = new THREE.Group();
    g.name = 'biergarten-' + def.id;
    g.position.set(loff.x, gy - biergartenGY, loff.z);
    g.userData = {
      isCanalBiergartenP22Part: true, kind: 'umbrella', id: def.id,
      label: def.label, x: def.x, z: def.z, groundY: gy, color: def.color
    };
    const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.035, 0.045, 2.35, 10), woodDarkMat);
    pole.name = 'biergarten-' + def.id + '-pole';
    pole.position.y = 1.175;
    pole.castShadow = true;
    g.add(pole);
    const canopy = new THREE.Mesh(
      new THREE.ConeGeometry(1.75, 0.6, 10),
      stdMat(def.color, 0.85, 0)
    );
    canopy.name = 'biergarten-' + def.id + '-canopy';
    canopy.position.y = 2.2;
    canopy.castShadow = true;
    g.add(canopy);
    const tip = new THREE.Mesh(new THREE.SphereGeometry(0.07, 10, 8), woodDarkMat);
    tip.name = 'biergarten-' + def.id + '-tip';
    tip.position.y = 2.55;
    g.add(tip);
    biergarten.add(g);
  }
  const lampLocalTops = [];
  for (const def of L.lampPosts) {
    const gy = hAt(def.x, def.z);
    const loff = localOf(def);
    const g = new THREE.Group();
    g.name = 'biergarten-' + def.id;
    g.position.set(loff.x, gy - biergartenGY, loff.z);
    g.userData = {
      isCanalBiergartenP22Part: true, kind: 'lampPost', id: def.id,
      label: def.label, x: def.x, z: def.z, groundY: gy
    };
    boxMesh(g, 0.13, C.lampPostH, 0.13, woodDarkMat, 0, C.lampPostH / 2, 0)
      .name = 'biergarten-' + def.id + '-post';
    boxMesh(g, 0.2, 0.07, 0.2, woodDarkMat, 0, C.lampPostH + 0.035, 0)
      .name = 'biergarten-' + def.id + '-cap';
    const hanger = new THREE.Mesh(new THREE.CylinderGeometry(0.02, 0.02, 0.18, 6), anthraciteMat);
    hanger.name = 'biergarten-' + def.id + '-hanger';
    hanger.position.y = C.lampPostH - 0.09;
    g.add(hanger);
    const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.15, 12, 10), lampMat);
    lamp.name = 'biergarten-' + def.id + '-lamp';
    lamp.position.y = C.lampPostH - 0.28;
    lamp.castShadow = false;
    lamp.userData = {
      isBiergartenLamp: true, kind: 'biergartenLamp', id: def.id, lampPostId: def.id
    };
    g.add(lamp);
    biergarten.add(g);
    lampLocalTops.push({ x: loff.x, z: loff.z });
  }
  const chainMat = stdMat(0x2b2b2b, 0.6, 0.3);
  for (let i = 0; i < lampLocalTops.length; i++) {
    const a = lampLocalTops[i];
    const b = lampLocalTops[(i + 1) % lampLocalTops.length];
    const topY = C.lampPostH + 0.02;
    const curve = new THREE.QuadraticBezierCurve3(
      new THREE.Vector3(a.x, topY, a.z),
      new THREE.Vector3((a.x + b.x) / 2, topY - 0.42, (a.z + b.z) / 2),
      new THREE.Vector3(b.x, topY, b.z)
    );
    const chain = new THREE.Mesh(new THREE.TubeGeometry(curve, 20, 0.018, 6), chainMat);
    chain.name = 'biergarten-kette-' + (i + 1);
    chain.castShadow = false;
    biergarten.add(chain);
  }
  root.add(biergarten);
  /* ---- 2 Kanal-Radweg-Rastplaetze am Westufer ---- */
  const rotY = (lx, lz, ry) => ({
    x: lx * Math.cos(ry) + lz * Math.sin(ry),
    z: -lx * Math.sin(ry) + lz * Math.cos(ry)
  });
  for (const def of L.restPlaces) {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = 'canal-rest-' + def.id;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry;
    g.userData = {
      isCanalBiergartenP22Part: true, kind: 'restPlace', id: def.id,
      label: def.label, x: def.x, z: def.z, ry: def.ry, groundY: gy
    };
    const subAbs = (lx, lz) => {
      const off = rotY(lx, lz, def.ry);
      return { x: def.x + off.x, z: def.z + off.z };
    };
    /* Holz-Infotafel "STICHKANAL-RADWEG BRAMSCHE". */
    {
      const abs = subAbs(0, 0);
      const sgy = hAt(abs.x, abs.z);
      const bg = new THREE.Group();
      bg.name = 'canal-rest-' + def.id + '-board';
      bg.position.set(0, sgy - gy, 0);
      bg.userData = {
        isCanalBiergartenP22Part: true, kind: 'infoBoard', id: def.id + '-tafel',
        label: def.label + ' Infotafel', x: abs.x, z: abs.z, groundY: sgy,
        title: C.boardTitle, restPlaceId: def.id
      };
      for (const px of [-0.8, 0.8]) {
        const post = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.06, 1.7, 10), woodDarkMat);
        post.name = 'canal-rest-' + def.id + '-board-post';
        post.position.set(px, 0.85, -0.05);
        post.castShadow = true;
        bg.add(post);
      }
      boxMesh(bg, 2.0, 1.05, 0.06, woodDarkMat, 0, 1.35, 0)
        .name = 'canal-rest-' + def.id + '-board-frame';
      const sheet = canvasPanel(1.8, 0.88, 1024, 512, 0xf3ecd8, (ctx, Wp, Hp) => {
        ctx.fillStyle = '#f3ecd8';
        ctx.fillRect(0, 0, Wp, Hp);
        ctx.fillStyle = '#2e5a3a';
        ctx.fillRect(0, 0, Wp, 150);
        ctx.fillStyle = '#ffffff';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.font = '900 64px "Red Hat Display", Arial, sans-serif';
        ctx.fillText('STICHKANAL-RADWEG', Wp / 2, 58);
        ctx.fillText('BRAMSCHE', Wp / 2, 118);
        ctx.fillStyle = '#3a2e1c';
        ctx.font = '800 44px "Red Hat Text", Arial, sans-serif';
        ctx.fillText('Hesepe - Anleger - Stichkanal', Wp / 2, 218);
        ctx.fillStyle = '#b8ab84';
        for (let li = 0; li < 4; li++) ctx.fillRect(90, 300 + li * 44, Wp - 180 - (li % 2) * 140, 16);
        ctx.fillStyle = '#2e5a3a';
        ctx.font = '700 34px "Red Hat Text", Arial, sans-serif';
        ctx.fillText('Bitte auf dem Radweg bleiben', Wp / 2, Hp - 38);
      });
      sheet.name = 'canal-rest-' + def.id + '-board-sheet';
      sheet.position.set(0, 1.35, 0.045);
      sheet.castShadow = false;
      bg.add(sheet);
      g.add(bg);
    }
    /* Rastbank hinter der Tafel. */
    {
      const abs = subAbs(0, 1.15);
      const sgy = hAt(abs.x, abs.z);
      const bg = new THREE.Group();
      bg.name = 'canal-rest-' + def.id + '-bench';
      bg.position.set(0, sgy - gy, 1.15);
      bg.rotation.y = Math.PI;
      bg.userData = {
        isCanalBiergartenP22Part: true, kind: 'restBench', id: def.id + '-bank',
        label: def.label + ' Rastbank', x: abs.x, z: abs.z, groundY: sgy,
        restPlaceId: def.id
      };
      boxMesh(bg, 1.8, 0.06, 0.45, benchWoodMat, 0, 0.46, 0)
        .name = 'canal-rest-' + def.id + '-bench-seat';
      const back = boxMesh(bg, 1.8, 0.4, 0.05, benchWoodMat, 0, 0.8, 0.24);
      back.rotation.x = 0.14;
      back.name = 'canal-rest-' + def.id + '-bench-back';
      for (const lx of [-0.75, 0.75]) {
        boxMesh(bg, 0.08, 0.44, 0.4, woodDarkMat, lx, 0.22, 0)
          .name = 'canal-rest-' + def.id + '-bench-leg';
      }
      g.add(bg);
    }
    /* Papierkorb neben der Tafel. */
    {
      const abs = subAbs(1.45, 0.55);
      const sgy = hAt(abs.x, abs.z);
      const bg = new THREE.Group();
      bg.name = 'canal-rest-' + def.id + '-bin';
      bg.position.set(1.45, sgy - gy, 0.55);
      bg.userData = {
        isCanalBiergartenP22Part: true, kind: 'litterBin', id: def.id + '-korb',
        label: def.label + ' Papierkorb', x: abs.x, z: abs.z, groundY: sgy,
        restPlaceId: def.id
      };
      const binMat = stdMat(0x2e4a34, 0.6, 0.3);
      const body = new THREE.Mesh(new THREE.CylinderGeometry(0.24, 0.28, 0.68, 14), binMat);
      body.name = 'canal-rest-' + def.id + '-bin-body';
      body.position.y = 0.34;
      body.castShadow = true;
      bg.add(body);
      const rim = new THREE.Mesh(new THREE.CylinderGeometry(0.3, 0.3, 0.07, 14), anthraciteMat);
      rim.name = 'canal-rest-' + def.id + '-bin-rim';
      rim.position.y = 0.7;
      bg.add(rim);
      const lid = new THREE.Mesh(new THREE.CylinderGeometry(0.2, 0.24, 0.05, 14), stdMat(0x1d1d20, 0.6, 0.2));
      lid.name = 'canal-rest-' + def.id + '-bin-lid';
      lid.position.y = 0.76;
      bg.add(lid);
      g.add(bg);
    }
    root.add(g);
  }
  root.userData.jettyCount = 1;
  root.userData.bollardCount = L.bollards.length;
  root.userData.signalCount = L.signals.length;
  root.userData.garniturCount = L.garnituren.length;
  root.userData.umbrellaCount = L.umbrellas.length;
  root.userData.lampCount = L.lampPosts.length;
  root.userData.restPlaceCount = L.restPlaces.length;
  root.userData.lampMaterial = lampMat;
  root.userData.signalLampMaterials = signalLampMats;
  root.userData.deckMaterial = deckMat;
  return root;
}
/* Schaltet die 4 Biergarten-Lichterketten-Lampen eines P22-Baums
   (Gruppe, Array oder Teilbaum) auf Tag (0,2) oder Abend/Nacht
   (2,2, ab 19:00 bzw. vor 06:00) um. Rueckgabe: Anzahl
   umgeschalteter Lampen. Ohne Baum: 0. 0 neue PointLights. */
export function updateCanalBiergartenP22(p22, hour) {
  const intensity = canalBiergartenLampIntensityAt(hour);
  let updated = 0;
  const apply = (o) => {
    if (o && o.userData && o.userData.isBiergartenLamp && o.material
      && 'emissiveIntensity' in o.material) {
      o.material.emissiveIntensity = intensity;
      updated++;
    }
  };
  if (Array.isArray(p22)) {
    for (const s of p22) if (s && typeof s.traverse === 'function') s.traverse(apply);
  } else if (p22 && typeof p22.traverse === 'function') {
    p22.traverse(apply);
  }
  return updated;
}

/* ---- Grafik-Detail Pfeiler 24 (Web): Hesepe Dorf-Spielplatz,
   Park-Pavillon & Gedenkstein-Platz und 4 deutsche Litfasssaeulen
   als EINE Gruppe `hesepe-park-kiosks-p24`
   (userData.isDynamicEffect = true, 0 neue PointLights, statisches
   Welt-Mesh-Budget unveraendert 353 / 27 / 3985):
   - Dorf-Spielplatz auf freier Ortskern-Gruenflaeche (238, 71)
     zwischen ort-nord (z = 58) und ort-mitte (z = 84): Holz-Spielturm
     mit buntem Pyramidendach, Rutsche und Leiter, Schaukelgestell
     mit 2 roten Sitzen, Sandkasten mit Holzrand und hellem Sand,
     Wippe und Eltern-Parkbank.
   - Park-Pavillon & Gedenkstein-Platz am SW-Ortskern: offener
     Holz-Pavillon (4 Pfosten, Pyramidendach, runde Bank) plus
     Sandstein-Gedenkstein "BRAMSCHE-HESEPE" auf Pflastersockel und
     2 Zierstraeucher (201..207, 121..128).
   - 4 klassische deutsche Litfasssaeulen an markanten Ortskern-Ecken
     (220, 40), (329, 79), (342, 115), (202, 104): dunkler Sockel,
     heller Plakatzylinder mit farbigen Plakaten, dunkle Dachkappe.
   Alle Teile stehen exakt auf heightAt(x, z) (Standard:
   groundHeightAt), der Spielplatz >= 8 m und die Litfasssaeulen
   >= 4,5 m abseits jeder Fahrbahnmitte, frei von LAB-Campus,
   Dorfhaeusern, Kirche/Schule, Biergarten (225, 122) und
   Bushaltestellen. */
export const PARK_KIOSKS_P24_CFG = {
  minPlaygroundRoadM: 8, minLitfassRoadM: 4.5,
  biergarten: { x: 225, z: 122 },
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  tower: { platformY: 1.5, platformSize: 1.9, roofY: 3.35 },
  swing: { topBarY: 2.35, seatY: 0.48 },
  sandbox: { sizeM: 2.7, sandTopY: 0.28 },
  pavilion: { postH: 2.6, postSpreadM: 3.2, roofY: 3.15, floorR: 2.7, benchRingY: 0.52 },
  memorial: { stoneH: 1.75, plaqueText: 'BRAMSCHE-HESEPE' },
  litfass: {
    footR: 0.95, columnR: 0.62, columnBottomY: 0.68, columnH: 2.7,
    posterY: 1.95, posterH: 1.35, capCenterY: 3.72, totalH: 4.15
  },
  colors: {
    towerRoof: 0xd94f30, slide: 0xf2b705, swingSeat: 0xc23b2a,
    sand: 0xe8d9ae, pavilionRoof: 0x5d4a3a, memorialStone: 0xcbb59a,
    litfassBase: 0x2b2f2c, litfassCap: 0x1f3a2e, litfassColumn: 0xf0ead8
  }
};
export const PARK_KIOSKS_P24_LAYOUT = {
  playground: {
    id: 'dorf', label: 'Hesepe Dorf-Spielplatz', x: 238, z: 71, ry: 0,
    elements: {
      tower: { id: 'turm', label: 'Spielturm mit Rutsche', x: 235, z: 69, ry: 0.5 },
      swing: { id: 'schaukel', label: 'Schaukelgestell', x: 242, z: 74, ry: -0.18 },
      sandbox: { id: 'sandkasten', label: 'Sandkasten', x: 241, z: 67, ry: 0.22 },
      seesaw: { id: 'wippe', label: 'Wippe', x: 236, z: 75, ry: 0.85 },
      bench: { id: 'elternbank', label: 'Eltern-Parkbank', x: 239, z: 75.5, ry: Math.PI }
    }
  },
  pavilion: { id: 'pavillon', label: 'Park-Pavillon', x: 201, z: 125, ry: 0.3 },
  memorial: { id: 'gedenkstein', label: 'Gedenkstein BRAMSCHE-HESEPE', x: 207, z: 122, ry: -0.5 },
  shrubs: [
    { id: 'nord', label: 'Zierstrauch Nord', x: 198, z: 121, ry: 0.4 },
    { id: 'sued', label: 'Zierstrauch Sued', x: 204, z: 128, ry: 1.2 }
  ],
  litfass: [
    { id: 'nordwest', label: 'Litfasssaeule Bahnhofstrasse-West', x: 220, z: 40, ry: 0.4 },
    { id: 'nordost', label: 'Litfasssaeule Ost-Mitte', x: 329, z: 79, ry: 1.1 },
    { id: 'suedost', label: 'Litfasssaeule Bahnhof-Sued', x: 342, z: 115, ry: 2.0 },
    { id: 'suedwest', label: 'Litfasssaeule West-Sued', x: 202, z: 104, ry: 2.8 }
  ]
};
/* Alle P24-Objekte als EINE Gruppe `hesepe-park-kiosks-p24`
   (userData.isDynamicEffect = true, 0 neue PointLights): jede
   Untergruppe steht exakt auf heightAt(x, z) (Standard:
   groundHeightAt) und traegt kind/id/label/x/z/ry/groundY in ihren
   userData. Die Spielplatz-Elemente sind Kinder der Spielplatz-
   Gruppe (lokale Offsets, Welt-Y exakt heightAt des Elements). */
export function createParkKiosksP24(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = PARK_KIOSKS_P24_CFG;
  const L = PARK_KIOSKS_P24_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-park-kiosks-p24';
  root.userData.isDynamicEffect = true;
  const woodDark = stdMat(0x7a5a38, 0.9, 0);
  const woodLight = stdMat(0x9a6a3d, 0.85, 0);
  const steel = stdMat(0x2f3437, 0.5, 0.6);
  const frameGreen = stdMat(0x2e5a3a, 0.5, 0.4);
  const redMat = stdMat(C.colors.swingSeat, 0.5, 0.1);
  const sandMat = stdMat(C.colors.sand, 1, 0);
  const towerRoofMat = stdMat(C.colors.towerRoof, 0.6, 0.05);
  const slideMat = stdMat(C.colors.slide, 0.45, 0.05);
  const pavilionRoofMat = stdMat(C.colors.pavilionRoof, 0.9, 0);
  const sandstoneMat = stdMat(C.colors.memorialStone, 0.95, 0);
  const pflasterMat = stdMat(0x8f8a7a, 0.95, 0);
  const goldMat = stdMat(0xc9a227, 0.35, 0.7);
  const shrubMats = [0x3f6b2e, 0x527a3a, 0x2f5a28].map((c) => stdMat(c, 0.95, 0));
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    m.receiveShadow = true;
    parent.add(m);
    return m;
  };
  /* Untergruppe anlegen: Eltern-relative Lage, absolute Daten in
     userData. baseY = groundY der Eltern-Gruppe (0 bei der Wurzel). */
  const subGroup = (parent, name, kind, def, baseX, baseZ, baseY) => {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = name;
    g.position.set(def.x - baseX, gy - baseY, def.z - baseZ);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isParkKioskP24: true, kind, id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy
    };
    parent.add(g);
    return g;
  };
  /* ---------- Dorf-Spielplatz (238, 71) ---------- */
  const pg = L.playground;
  const playground = subGroup(root, 'hesepe-dorf-spielplatz', 'playground', pg, 0, 0, 0);
  const pgY = playground.userData.groundY;
  /* Spielturm mit buntem Pyramidendach, Rutsche, Leiter, Gelaender. */
  {
    const def = pg.elements.tower;
    const g = subGroup(playground, 'spielplatz-turm', 'playgroundTower', def, pg.x, pg.z, pgY);
    const T = C.tower;
    [[-0.8, -0.8], [0.8, -0.8], [-0.8, 0.8], [0.8, 0.8]].forEach(([lx, lz], i) => {
      part(g, 0.14, 2.85, 0.14, woodDark, lx, 1.425, lz).name = `spielplatz-turm-${def.id}-bein${i}`;
    });
    part(g, T.platformSize, 0.12, T.platformSize, woodLight, 0, T.platformY, 0)
      .name = `spielplatz-turm-${def.id}-podest`;
    for (const bx of [-0.8, 0.8]) {
      part(g, 0.1, 0.14, T.platformSize, woodDark, bx, T.platformY - 0.13, 0)
        .name = `spielplatz-turm-${def.id}-traeger`;
    }
    const roof = cyl(g, 0.08, 1.78, 1.15, towerRoofMat, 0, T.roofY, 0, 4);
    roof.rotation.y = Math.PI / 4;
    roof.name = `spielplatz-turm-${def.id}-dach`;
    cyl(g, 0.13, 0.16, 0.16, woodDark, 0, T.roofY + 0.62, 0, 10)
      .name = `spielplatz-turm-${def.id}-first`;
    cyl(g, 0.025, 0.025, 0.72, steel, 0, T.roofY + 0.95, 0, 8)
      .name = `spielplatz-turm-${def.id}-fahnenmast`;
    part(g, 0.55, 0.3, 0.03, stdMat(0x2e7ab8, 0.7, 0), 0.3, T.roofY + 1.12, 0)
      .name = `spielplatz-turm-${def.id}-fahne`;
    /* Gelaender an Nord- und Westseite (Sued offen zur Rutsche). */
    part(g, T.platformSize, 0.07, 0.07, woodDark, 0, 2.28, -0.9)
      .name = `spielplatz-turm-${def.id}-gelaender-nord`;
    part(g, T.platformSize, 0.06, 0.06, woodDark, 0, 1.92, -0.9)
      .name = `spielplatz-turm-${def.id}-gelaender-nord-mitte`;
    part(g, 0.07, 0.07, T.platformSize, woodDark, -0.9, 2.28, 0)
      .name = `spielplatz-turm-${def.id}-gelaender-west`;
    part(g, 0.06, 0.06, T.platformSize, woodDark, -0.9, 1.92, 0)
      .name = `spielplatz-turm-${def.id}-gelaender-west-mitte`;
    /* Rutsche nach Sued: glatte gelbe Bahn mit Seitenwangen. */
    const slide = part(g, 0.72, 0.07, 3.1, slideMat, 0, 0.8, 2.05);
    slide.rotation.x = 0.47;
    slide.name = `spielplatz-turm-${def.id}-rutsche`;
    for (const sx of [-0.36, 0.36]) {
      const rail = part(g, 0.07, 0.17, 3.1, slideMat, sx, 0.87, 2.05);
      rail.rotation.x = 0.47;
      rail.name = `spielplatz-turm-${def.id}-rutschenrand`;
    }
    /* Leiter an der Nordseite zur Plattform. */
    for (const sx of [-0.3, 0.3]) {
      const rail = part(g, 0.07, 1.65, 0.07, steel, sx, 0.8, -1.08);
      rail.rotation.x = -0.14;
      rail.name = `spielplatz-turm-${def.id}-leiterholm`;
    }
    for (let i = 0; i < 4; i++) {
      const rung = cyl(g, 0.035, 0.035, 0.6, steel, 0, 0.38 + i * 0.34, -1.13 - i * 0.04, 8);
      rung.rotation.z = Math.PI / 2;
      rung.name = `spielplatz-turm-${def.id}-sprosse${i}`;
    }
  }
  /* Schaukelgestell mit 2 roten Sitzen an Ketten. */
  {
    const def = pg.elements.swing;
    const g = subGroup(playground, 'spielplatz-schaukel', 'playgroundSwing', def, pg.x, pg.z, pgY);
    const bar = cyl(g, 0.06, 0.06, 4.4, frameGreen, 0, C.swing.topBarY, 0, 10);
    bar.rotation.z = Math.PI / 2;
    bar.name = `spielplatz-schaukel-${def.id}-querbalken`;
    for (const sx of [-1.95, 1.95]) {
      for (const sgn of [-1, 1]) {
        const leg = cyl(g, 0.055, 0.065, 2.62, frameGreen, sx, 1.18, sgn * 0.4, 10);
        leg.rotation.x = -sgn * 0.32;
        leg.name = `spielplatz-schaukel-${def.id}-bein`;
      }
      part(g, 0.1, 0.07, 1.72, frameGreen, sx, 0.05, 0)
        .name = `spielplatz-schaukel-${def.id}-fuss`;
    }
    [-1.05, 1.05].forEach((sx, si) => {
      part(g, 0.58, 0.06, 0.24, redMat, sx, C.swing.seatY, 0)
        .name = `spielplatz-schaukel-${def.id}-sitz${si}`;
      for (const cx of [-0.24, 0.24]) {
        cyl(g, 0.018, 0.018, C.swing.topBarY - C.swing.seatY, steel, sx + cx, (C.swing.topBarY + C.swing.seatY) / 2, 0, 6)
          .name = `spielplatz-schaukel-${def.id}-kette${si}`;
      }
    });
  }
  /* Sandkasten mit Holzrand, hellem Sand und Eck-Sitzen. */
  {
    const def = pg.elements.sandbox;
    const g = subGroup(playground, 'spielplatz-sandkasten', 'playgroundSandbox', def, pg.x, pg.z, pgY);
    const S = C.sandbox.sizeM;
    for (const sz of [-1, 1]) {
      part(g, S, 0.32, 0.28, woodDark, 0, 0.16, sz * (S / 2 - 0.14))
        .name = `spielplatz-sandkasten-${def.id}-rand`;
    }
    for (const sx of [-1, 1]) {
      part(g, 0.28, 0.32, S - 0.56, woodDark, sx * (S / 2 - 0.14), 0.16, 0)
        .name = `spielplatz-sandkasten-${def.id}-rand-seite`;
    }
    const sandTop = C.sandbox.sandTopY;
    part(g, S - 0.56, 0.24, S - 0.56, sandMat, 0, sandTop - 0.12, 0)
      .name = `spielplatz-sandkasten-${def.id}-sand`;
    for (const cx of [-1, 1]) {
      for (const cz of [-1, 1]) {
        part(g, 0.52, 0.06, 0.52, woodLight, cx * (S / 2 - 0.14), 0.35, cz * (S / 2 - 0.14))
          .name = `spielplatz-sandkasten-${def.id}-ecksitz`;
      }
    }
  }
  /* Wippe mit Drehpunkt, geneigtem Balken, Sitzen und Griffen. */
  {
    const def = pg.elements.seesaw;
    const g = subGroup(playground, 'spielplatz-wippe', 'playgroundSeesaw', def, pg.x, pg.z, pgY);
    part(g, 0.95, 0.08, 0.52, steel, 0, 0.04, 0).name = `spielplatz-wippe-${def.id}-fuss`;
    part(g, 0.5, 0.58, 0.4, frameGreen, 0, 0.37, 0).name = `spielplatz-wippe-${def.id}-bock`;
    const axle = cyl(g, 0.06, 0.06, 0.72, steel, 0, 0.68, 0, 10);
    axle.rotation.x = Math.PI / 2;
    axle.name = `spielplatz-wippe-${def.id}-achse`;
    const plankG = new THREE.Group();
    plankG.name = `spielplatz-wippe-${def.id}-balken-gruppe`;
    plankG.position.set(0, 0.68, 0);
    plankG.rotation.z = 0.16;
    plankG.userData = { isParkKioskP24Part: true, kind: 'seesawPlank', id: def.id };
    g.add(plankG);
    part(plankG, 3.2, 0.09, 0.34, woodLight, 0, 0.1, 0).name = `spielplatz-wippe-${def.id}-balken`;
    for (const sx of [-1.35, 1.35]) {
      part(plankG, 0.44, 0.06, 0.3, redMat, sx, 0.18, 0).name = `spielplatz-wippe-${def.id}-sitz`;
      part(plankG, 0.06, 0.3, 0.06, steel, sx * 0.78, 0.28, 0).name = `spielplatz-wippe-${def.id}-griffpfosten`;
      const grip = cyl(plankG, 0.03, 0.03, 0.44, steel, sx * 0.78, 0.44, 0, 8);
      grip.rotation.x = Math.PI / 2;
      grip.name = `spielplatz-wippe-${def.id}-griff`;
    }
  }
  /* Eltern-Parkbank mit Holzlatten und gruenem Stahlrahmen. */
  {
    const def = pg.elements.bench;
    const g = subGroup(playground, 'spielplatz-elternbank', 'playgroundBench', def, pg.x, pg.z, pgY);
    [-0.16, 0, 0.16].forEach((sz, si) => {
      part(g, 2, 0.05, 0.13, woodLight, 0, 0.45, sz).name = `spielplatz-elternbank-${def.id}-sitz${si}`;
    });
    [0.74, 0.94].forEach((by, bi) => {
      const back = part(g, 2, 0.14, 0.05, woodLight, 0, by, -0.3);
      back.rotation.x = -0.1;
      back.name = `spielplatz-elternbank-${def.id}-lehne${bi}`;
    });
    for (const sx of [-0.85, 0.85]) {
      for (const sz of [-0.22, 0.22]) {
        part(g, 0.08, 0.45, 0.08, frameGreen, sx, 0.225, sz).name = `spielplatz-elternbank-${def.id}-bein`;
      }
      part(g, 0.1, 0.06, 0.62, frameGreen, sx, 0.03, 0).name = `spielplatz-elternbank-${def.id}-fuss`;
      const post = part(g, 0.08, 0.55, 0.08, frameGreen, sx, 0.72, -0.3);
      post.rotation.x = -0.1;
      post.name = `spielplatz-elternbank-${def.id}-lehnenpfosten`;
    }
  }
  /* ---------- Park-Pavillon (201, 125) ---------- */
  {
    const def = L.pavilion;
    const g = subGroup(root, 'park-pavillon', 'pavilion', def, 0, 0, 0);
    const P = C.pavilion;
    const floor = cyl(g, P.floorR, P.floorR + 0.08, 0.1, pflasterMat, 0, 0.05, 0, 24);
    floor.castShadow = false;
    floor.name = `park-pavillon-${def.id}-boden`;
    const half = P.postSpreadM / 2;
    [[-half, -half], [half, -half], [-half, half], [half, half]].forEach(([px, pz], i) => {
      part(g, 0.16, P.postH, 0.16, woodDark, px, P.postH / 2 + 0.08, pz)
        .name = `park-pavillon-${def.id}-pfosten${i}`;
    });
    for (const sz of [-half, half]) {
      part(g, P.postSpreadM + 0.3, 0.14, 0.12, woodDark, 0, P.postH - 0.02, sz)
        .name = `park-pavillon-${def.id}-balken`;
    }
    for (const sx of [-half, half]) {
      part(g, 0.12, 0.14, P.postSpreadM + 0.3, woodDark, sx, P.postH - 0.02, 0)
        .name = `park-pavillon-${def.id}-balken-seite`;
    }
    const roof = cyl(g, 0.12, 2.95, 1.15, pavilionRoofMat, 0, P.roofY, 0, 4);
    roof.rotation.y = Math.PI / 4;
    roof.name = `park-pavillon-${def.id}-dach`;
    g.userData.roofY = g.userData.groundY + P.roofY;
    cyl(g, 0.17, 0.2, 0.18, woodDark, 0, P.roofY + 0.62, 0, 10)
      .name = `park-pavillon-${def.id}-first`;
    const finial = new THREE.Mesh(new THREE.SphereGeometry(0.2, 12, 10), goldMat);
    finial.name = `park-pavillon-${def.id}-knauf`;
    finial.position.set(0, P.roofY + 0.82, 0);
    finial.castShadow = true;
    g.add(finial);
    /* Runde Bank um den Mittelkern. */
    cyl(g, 0.36, 0.4, 0.46, pflasterMat, 0, 0.33, 0, 14).name = `park-pavillon-${def.id}-bankkern`;
    const ring = new THREE.Mesh(new THREE.TorusGeometry(1.25, 0.17, 10, 28), woodLight);
    ring.name = `park-pavillon-${def.id}-rundbank`;
    ring.position.set(0, P.benchRingY, 0);
    ring.rotation.x = Math.PI / 2;
    ring.scale.set(1, 1, 0.55);
    ring.castShadow = true;
    ring.receiveShadow = true;
    g.add(ring);
    for (let i = 0; i < 4; i++) {
      const a = (i * Math.PI) / 2 + Math.PI / 4;
      part(g, 0.95, 0.07, 0.1, woodDark, Math.cos(a) * 0.82, 0.34, -Math.sin(a) * 0.82, -a)
        .name = `park-pavillon-${def.id}-bankstrebe${i}`;
    }
  }
  /* ---------- Gedenkstein "BRAMSCHE-HESEPE" (207, 122) ---------- */
  {
    const def = L.memorial;
    const g = subGroup(root, 'park-gedenkstein', 'memorial', def, 0, 0, 0);
    part(g, 3.0, 0.14, 2.2, pflasterMat, 0, 0.07, 0).name = `park-gedenkstein-${def.id}-platte`;
    part(g, 2.0, 0.42, 1.3, HM.concrete, 0, 0.35, 0).name = `park-gedenkstein-${def.id}-sockel`;
    part(g, 2.15, 0.1, 1.45, HM.concreteDark, 0, 0.61, 0).name = `park-gedenkstein-${def.id}-kranz`;
    const stoneY = 0.66 + C.memorial.stoneH / 2;
    part(g, 1.15, C.memorial.stoneH, 0.38, sandstoneMat, 0, stoneY, 0)
      .name = `park-gedenkstein-${def.id}-stein`;
    part(g, 1.35, 0.14, 0.55, sandstoneMat, 0, stoneY + C.memorial.stoneH / 2 + 0.07, 0)
      .name = `park-gedenkstein-${def.id}-kappe`;
    for (const sx of [-1.08, 1.08]) {
      part(g, 0.36, 0.3, 0.3, sandstoneMat, sx, 0.29, 0.72).name = `park-gedenkstein-${def.id}-nebenstein`;
    }
    const plaque = canvasPanel(0.95, 0.62, 512, 340, C.colors.memorialStone, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#cbb59a';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.strokeStyle = '#6e5a3a';
      ctx.lineWidth = 10;
      ctx.strokeRect(14, 14, Wp - 28, Hp - 28);
      ctx.fillStyle = '#2b2f2c';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.font = '900 84px "Red Hat Display", Arial, sans-serif';
      ctx.fillText('BRAMSCHE-', Wp / 2, 118);
      ctx.fillText('HESEPE', Wp / 2, 212);
      ctx.fillStyle = '#c9a227';
      ctx.fillRect(96, 262, Wp - 192, 8);
      ctx.fillStyle = '#6e5a3a';
      ctx.font = '700 34px "Red Hat Text", Arial, sans-serif';
      ctx.fillText('Stadt Bramsche', Wp / 2, 302);
    });
    plaque.name = `park-gedenkstein-${def.id}-tafel`;
    plaque.position.set(0, stoneY + 0.05, 0.2);
    plaque.userData = { isParkKioskP24Part: true, kind: 'memorialPlaque', id: def.id, text: C.memorial.plaqueText };
    g.add(plaque);
    g.userData.plaqueText = C.memorial.plaqueText;
    g.userData.stoneTopY = g.userData.groundY + stoneY + C.memorial.stoneH / 2;
  }
  /* ---------- 2 Zierstraeucher am Gedenkstein-Platz ---------- */
  for (const def of L.shrubs) {
    const g = subGroup(root, `park-zierstrauch-${def.id}`, 'shrub', def, 0, 0, 0);
    cyl(g, 0.055, 0.075, 0.36, HM.trunk, 0, 0.18, 0, 8).name = `park-zierstrauch-${def.id}-stamm`;
    [[0, 0.82, 0, 0.58], [-0.34, 0.66, 0.12, 0.44], [0.36, 0.7, -0.1, 0.48]].forEach(([cx, cy, cz, r], i) => {
      const crown = new THREE.Mesh(new THREE.IcosahedronGeometry(r, 1), shrubMats[(i + (def.id === 'sued' ? 1 : 0)) % shrubMats.length]);
      crown.name = `park-zierstrauch-${def.id}-krone${i}`;
      crown.position.set(cx, cy, cz);
      crown.scale.set(1, 0.82, 1);
      crown.castShadow = true;
      crown.receiveShadow = true;
      g.add(crown);
    });
  }
  /* ---------- 4 Litfasssaeulen an den Ortskern-Ecken ---------- */
  const posterPalette = ['#d94f30', '#f2b705', '#2e7ab8', '#3f9e5f'];
  const posterWords = ['DORFFEST', 'FEUERWEHR', 'SPORTCLUB', 'KIRCHE'];
  const makePosterMat = (colIdx, posterIdx) => {
    const bg = posterPalette[(colIdx + posterIdx) % posterPalette.length];
    let map = null;
    if (typeof document !== 'undefined' && document.createElement) {
      const c = document.createElement('canvas');
      c.width = 256;
      c.height = 384;
      const g2 = c.getContext('2d');
      g2.fillStyle = bg;
      g2.fillRect(0, 0, 256, 384);
      g2.fillStyle = '#f4f1e6';
      g2.fillRect(0, 0, 256, 92);
      g2.fillStyle = '#2b2f2c';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.font = '900 44px "Red Hat Display", Arial, sans-serif';
      g2.fillText('HESEPE', 128, 48);
      g2.fillStyle = '#ffffff';
      g2.font = '900 40px "Red Hat Display", Arial, sans-serif';
      g2.fillText(posterWords[(colIdx + posterIdx) % posterWords.length], 128, 150);
      g2.fillStyle = 'rgba(43,47,44,0.55)';
      for (let li = 0; li < 4; li++) g2.fillRect(28, 205 + li * 34, 200 - (li % 3) * 42, 11);
      g2.fillStyle = '#f4f1e6';
      g2.font = '800 27px "Red Hat Display", Arial, sans-serif';
      g2.fillText('DORF-INFO', 128, 352);
      map = new THREE.CanvasTexture(c);
      map.colorSpace = THREE.SRGBColorSpace;
      map.anisotropy = 4;
    }
    if (map) return new THREE.MeshBasicMaterial({ map, side: THREE.DoubleSide });
    return new THREE.MeshBasicMaterial({ color: new THREE.Color(bg), side: THREE.DoubleSide });
  };
  L.litfass.forEach((def, colIdx) => {
    const g = subGroup(root, `litfass-${def.id}`, 'litfass', def, 0, 0, 0);
    const K = C.litfass;
    const baseMat = stdMat(C.colors.litfassBase, 0.6, 0.2);
    const capMat = stdMat(C.colors.litfassCap, 0.55, 0.25);
    const columnMat = stdMat(C.colors.litfassColumn, 0.85, 0);
    cyl(g, K.footR, K.footR + 0.06, 0.18, baseMat, 0, 0.09, 0, 20).name = `litfass-${def.id}-fuss`;
    cyl(g, 0.78, 0.85, 0.5, baseMat, 0, 0.43, 0, 20).name = `litfass-${def.id}-sockel`;
    cyl(g, K.columnR, K.columnR + 0.02, K.columnH, columnMat, 0, K.columnBottomY + K.columnH / 2, 0, 24)
      .name = `litfass-${def.id}-saeule`;
    for (let i = 0; i < 3; i++) {
      const theta = (i * (Math.PI * 2)) / 3 + 0.5;
      const poster = new THREE.Mesh(
        new THREE.CylinderGeometry(K.columnR + 0.02, K.columnR + 0.02, K.posterH, 12, 1, true, theta - 0.52, 1.04),
        makePosterMat(colIdx, i)
      );
      poster.name = `litfass-${def.id}-plakat${i}`;
      poster.position.set(0, K.posterY, 0);
      poster.userData = { isLitfassPoster: true, kind: 'poster', id: def.id, index: i };
      g.add(poster);
    }
    const crown = new THREE.Mesh(new THREE.TorusGeometry(K.columnR + 0.03, 0.07, 10, 24), capMat);
    crown.name = `litfass-${def.id}-kranz`;
    crown.position.set(0, K.columnBottomY + K.columnH + 0.02, 0);
    crown.rotation.x = Math.PI / 2;
    crown.castShadow = true;
    g.add(crown);
    cyl(g, 0.14, 0.88, 0.6, capMat, 0, K.capCenterY, 0, 20).name = `litfass-${def.id}-kappe`;
    const finial = new THREE.Mesh(new THREE.SphereGeometry(0.14, 12, 10), goldMat);
    finial.name = `litfass-${def.id}-knauf`;
    finial.position.set(0, K.capCenterY + 0.38, 0);
    finial.castShadow = true;
    g.add(finial);
    g.userData.posterY = g.userData.groundY + K.posterY;
    g.userData.capY = g.userData.groundY + K.capCenterY;
    g.userData.totalH = K.totalH;
  });
  root.userData.playgroundCount = 1;
  root.userData.playgroundElementCount = Object.keys(L.playground.elements).length;
  root.userData.pavilionCount = 1;
  root.userData.memorialCount = 1;
  root.userData.shrubCount = L.shrubs.length;
  root.userData.litfassCount = L.litfass.length;
  root.userData.parkKioskChildCount = root.children.length;
  return root;
}

/* ---- Grafik-Detail Pfeiler 28 (Web): B68-Laermschutzwaende
   (echte 1:1-Hoehe 3,8 m), B218-/Stichkanal-Bruecken-
   Stuetzpfeiler, Widerlager & Stahlgelaender und historische
   Kirchhofmauer mit Friedhofs-Kapelle (Wandhoehe 5,4 m,
   First 6,8 m, Tuer 2,50 m) als EINE Gruppe
   `hesepe-soundwall-chapel-p28`
   (userData.isDynamicEffect = true, 0 neue PointLights,
   statisches Welt-Mesh-Budget unveraendert 353 / 27 / 3985):
   - 9 gruen-graue Akustikpaneele (3,8 m hoch inkl. Betonsockel)
     mit 10 Stahlpfosten entlang der B68-Wohnsiedlungs-Kante
     (Westseite x = 169,5, also 10,5 m neben der Fahrbahnmitte
     x = 180), frei von Querstrassen (Bahnhofstrasse z = 32,
     B218 z = 140) und Leitplanken (x = 171,8 erst ab z = 107,6).
   - 6 massive Beton-Stuetzpfeiler (Kopfbalken-Oberkante exakt
     2,40 m = Brueckenhoehe), 4 Widerlager und 2 Stahlgelaender
     an der B68-Bruecke ueber die B218 (z = 140) und an der
     B218-Bruecke ueber den Stichkanal (x = 460), sauber neben
     Bruecke/Rampe und >= 5,5 m abseits aller Fahrbahnmitten.
   - Historische Sandstein-Kirchhofmauer (1,4 m) mit Eckpfosten,
     Eisentor und 4 Grabsteinen plus Friedhofs-Kapelle
     (6,0 m x 7,0 m, Wandoberkante 5,4 m, First 6,8 m, Holztuer
     2,50 m hoch) und Gedenkkreuz auf freier Gruenflaeche am
     Ostrand des Ortskerns (343, 125), >= 8 m abseits aller
     Strassen und direkt angrenzender Haeuser, frei von Kirche
     (250, 58), Spielplatz (238, 71), Biergarten (225, 122),
     Schule und LAB.
   Alle Teile stehen exakt auf heightAt(x, z) (Standard:
   groundHeightAt). ---- */
export const SOUNDWALL_CHAPEL_P28_CFG = {
  minSoundwallRoadM: 7.5, minBridgeRoadM: 5.5, minChapelRoadM: 8,
  church: { x: 250, z: 58 }, playground: { x: 238, z: 71 },
  biergarten: { x: 225, z: 122 }, school: { x: 285, z: 128 },
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  panel: { h: 3.8, len: 4.0, thick: 0.24, spacingM: 4.15, footH: 0.35, capH: 0.1, capW: 0.34 },
  post: { w: 0.24, h: 4.05, baseW: 0.42, baseH: 0.08 },
  pier: {
    footSize: 2.4, footH: 0.45, colSize: 1.7, colH: 1.6,
    capLen: 3.2, capH: 0.35, capW: 1.9, capOffM: 0.75, topM: 2.4
  },
  abutment: { len: 3.2, h: 1.3, thick: 1.4, slabLen: 3.5, slabH: 0.25, slabThick: 1.7, baseH: 0.3, topM: 1.85 },
  rail: { postH: 1.1, postW: 0.09, len: 6.8, topY: 1.12, midY: 0.62 },
  churchyard: { w: 15, d: 11, wallH: 1.4, wallThick: 0.35, copingH: 0.14, cornerH: 1.62, gateW: 1.8 },
  chapel: {
    w: 6.0, d: 7.0, plinthH: 0.45, wallTopM: 5.4, ridgeM: 6.8,
    doorW: 1.2, doorH: 2.5, wallThick: 0.35, roofThick: 0.16, roofLen: 7.9
  },
  cross: { step1: 1.5, step2: 1.1, baseH: 0.5, topM: 2.74 },
  colors: {
    panelA: 0x5f6f5e, panelB: 0x77806f, panelCap: 0x3f4a3e,
    foot: 0x8f8a7a, postSteel: 0x6b7178,
    sandstone: 0xcbb59a, sandstoneDark: 0xa8906c,
    chapelWall: 0xd3ba8e, doorWood: 0x5d3f26, roof: 0x4a4238,
    windowGlass: 0x2e3d46, gravel: 0xb8a888
  }
};
export const SOUNDWALL_CHAPEL_P28_LAYOUT = {
  panels: [
    { id: 'paneel-1', label: 'B68-Akustikpaneel 1', x: 169.5, z: 54.08, ry: 0 },
    { id: 'paneel-2', label: 'B68-Akustikpaneel 2', x: 169.5, z: 58.23, ry: 0 },
    { id: 'paneel-3', label: 'B68-Akustikpaneel 3', x: 169.5, z: 62.38, ry: 0 },
    { id: 'paneel-4', label: 'B68-Akustikpaneel 4', x: 169.5, z: 66.53, ry: 0 },
    { id: 'paneel-5', label: 'B68-Akustikpaneel 5', x: 169.5, z: 70.68, ry: 0 },
    { id: 'paneel-6', label: 'B68-Akustikpaneel 6', x: 169.5, z: 74.83, ry: 0 },
    { id: 'paneel-7', label: 'B68-Akustikpaneel 7', x: 169.5, z: 78.98, ry: 0 },
    { id: 'paneel-8', label: 'B68-Akustikpaneel 8', x: 169.5, z: 83.13, ry: 0 },
    { id: 'paneel-9', label: 'B68-Akustikpaneel 9', x: 169.5, z: 87.28, ry: 0 }
  ],
  posts: [
    { id: 'pfosten-1', label: 'B68-Stahlpfosten 1', x: 169.2, z: 52, ry: 0 },
    { id: 'pfosten-2', label: 'B68-Stahlpfosten 2', x: 169.2, z: 56.15, ry: 0 },
    { id: 'pfosten-3', label: 'B68-Stahlpfosten 3', x: 169.2, z: 60.3, ry: 0 },
    { id: 'pfosten-4', label: 'B68-Stahlpfosten 4', x: 169.2, z: 64.45, ry: 0 },
    { id: 'pfosten-5', label: 'B68-Stahlpfosten 5', x: 169.2, z: 68.6, ry: 0 },
    { id: 'pfosten-6', label: 'B68-Stahlpfosten 6', x: 169.2, z: 72.75, ry: 0 },
    { id: 'pfosten-7', label: 'B68-Stahlpfosten 7', x: 169.2, z: 76.9, ry: 0 },
    { id: 'pfosten-8', label: 'B68-Stahlpfosten 8', x: 169.2, z: 81.05, ry: 0 },
    { id: 'pfosten-9', label: 'B68-Stahlpfosten 9', x: 169.2, z: 85.2, ry: 0 },
    { id: 'pfosten-10', label: 'B68-Stahlpfosten 10', x: 169.2, z: 89.35, ry: 0 }
  ],
  piers: [
    { id: 'bruecke-west-nord', label: 'B68-Brueckenpfeiler West-Nord', x: 169.5, z: 131, ry: 0 },
    { id: 'bruecke-ost-nord', label: 'B68-Brueckenpfeiler Ost-Nord', x: 190.5, z: 131, ry: Math.PI },
    { id: 'bruecke-west-sued', label: 'B68-Brueckenpfeiler West-Sued', x: 169.5, z: 149, ry: 0 },
    { id: 'bruecke-ost-sued', label: 'B68-Brueckenpfeiler Ost-Sued', x: 190.5, z: 149, ry: Math.PI },
    { id: 'kanal-west', label: 'Stichkanal-Brueckenpfeiler West', x: 449, z: 131, ry: -Math.PI / 2 },
    { id: 'kanal-ost', label: 'Stichkanal-Brueckenpfeiler Ost', x: 471, z: 149, ry: Math.PI / 2 }
  ],
  abutments: [
    { id: 'bruecke-nordwest', label: 'B68-Widerlager Nordwest', x: 169.5, z: 118, ry: Math.PI / 2 },
    { id: 'bruecke-suedost', label: 'B68-Widerlager Suedost', x: 190.5, z: 162, ry: Math.PI / 2 },
    { id: 'kanal-west', label: 'Stichkanal-Widerlager West', x: 449, z: 149, ry: 0 },
    { id: 'kanal-ost', label: 'Stichkanal-Widerlager Ost', x: 471, z: 131, ry: 0 }
  ],
  rails: [
    { id: 'kanal-nord', label: 'Stahlgelaender Stichkanal-Bruecke Nord', x: 460, z: 132.5, ry: 0, variant: 'canal' },
    { id: 'widerlager-nordwest', label: 'Stahlgelaender Widerlager Nordwest', x: 169.5, z: 118, ry: Math.PI / 2, variant: 'abutment' }
  ],
  churchyard: { id: 'kirchhof', label: 'Historischer Friedhof Hesepe', x: 343, z: 125, ry: 0 },
  chapel: { id: 'friedhofskapelle', label: 'Friedhofs-Kapelle Hesepe', x: 343, z: 123.5, ry: 0 },
  memorialCross: { id: 'gedenkkreuz', label: 'Friedhofs-Gedenkkreuz', x: 343, z: 128.8, ry: 0 },
  gravestones: [
    { id: 'grab-1', label: 'Grabstein 1', x: 338.2, z: 122.5, ry: 0.06 },
    { id: 'grab-2', label: 'Grabstein 2', x: 338.6, z: 125.8, ry: -0.05 },
    { id: 'grab-3', label: 'Grabstein 3', x: 347.8, z: 122.2, ry: -0.08 },
    { id: 'grab-4', label: 'Grabstein 4', x: 347.4, z: 126.0, ry: 0.04 }
  ]
};
/* Alle P28-Objekte als EINE Gruppe `hesepe-soundwall-chapel-p28`
   (userData.isDynamicEffect = true, 0 neue PointLights): jede
   Untergruppe steht exakt auf heightAt(x, z) (Standard:
   groundHeightAt) und traegt kind/id/label/x/z/ry/groundY in
   ihren userData. Paneele sind 3,8 m hoch (Oberkante exakt
   groundY + CFG.panel.h), Pfeiler-Kopfbalken enden exakt auf
   groundY + 2,40 m, Kapellen-Waende auf groundY + 5,4 m mit
   First bei groundY + 6,8 m und Tuerhoehe 2,50 m. */
export function createSoundwallChapelP28(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = SOUNDWALL_CHAPEL_P28_CFG;
  const L = SOUNDWALL_CHAPEL_P28_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-soundwall-chapel-p28';
  root.userData.isDynamicEffect = true;
  const sandMat = stdMat(C.colors.sandstone, 0.95, 0);
  const sandDarkMat = stdMat(C.colors.sandstoneDark, 0.95, 0);
  const chapelWallMat = stdMat(C.colors.chapelWall, 0.9, 0);
  const doorMat = stdMat(C.colors.doorWood, 0.85, 0);
  const roofMat = stdMat(C.colors.roof, 0.9, 0);
  const glassMat = stdMat(C.colors.windowGlass, 0.25, 0.3);
  const panelMatA = stdMat(C.colors.panelA, 0.85, 0);
  const panelMatB = stdMat(C.colors.panelB, 0.85, 0);
  const panelCapMat = stdMat(C.colors.panelCap, 0.7, 0.2);
  const footMat = stdMat(C.colors.foot, 0.95, 0);
  const postMat = stdMat(C.colors.postSteel, 0.45, 0.65);
  const gravelMat = stdMat(C.colors.gravel, 1, 0);
  const steelDarkMat = stdMat(0x2b2f2c, 0.5, 0.6);
  const goldMat = stdMat(0xc9a227, 0.35, 0.7);
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    m.receiveShadow = true;
    parent.add(m);
    return m;
  };
  const subGroup = (parent, name, kind, def, baseX, baseZ, baseY) => {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = name;
    g.position.set(def.x - baseX, gy - baseY, def.z - baseZ);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isSoundwallChapelP28: true, kind, id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy
    };
    parent.add(g);
    return g;
  };
  /* ---------- B68-Laermschutzwaende: 9 Paneele, 3,8 m hoch ---------- */
  const panelBodyH = C.panel.h - C.panel.footH;
  L.panels.forEach((def, idx) => {
    const g = subGroup(root, `laermpaneel-${def.id}`, 'soundwallPanel', def, 0, 0, 0);
    const mat = idx % 2 === 0 ? panelMatA : panelMatB;
    part(g, C.panel.thick + 0.2, C.panel.footH, C.panel.len, footMat, 0, C.panel.footH / 2, 0)
      .name = `laermpaneel-${def.id}-sockel`;
    const body = part(g, C.panel.thick, panelBodyH, C.panel.len, mat, 0, C.panel.footH + panelBodyH / 2, 0);
    body.name = `laermpaneel-${def.id}-paneel`;
    part(g, C.panel.capW, C.panel.capH, C.panel.len + 0.02, panelCapMat, 0, C.panel.h - C.panel.capH / 2, 0)
      .name = `laermpaneel-${def.id}-kappe`;
    g.userData.panelTopY = g.userData.groundY + C.panel.h;
    g.userData.panelIndex = idx;
  });
  /* ---------- 10 Stahlpfosten hinter den Paneelen ---------- */
  for (const def of L.posts) {
    const g = subGroup(root, `stahlpfosten-${def.id}`, 'soundwallPost', def, 0, 0, 0);
    part(g, C.post.baseW, C.post.baseH, C.post.baseW, postMat, 0, C.post.baseH / 2, 0)
      .name = `stahlpfosten-${def.id}-fundamentplatte`;
    part(g, C.post.w, C.post.h, C.post.w, postMat, 0, C.post.h / 2, 0)
      .name = `stahlpfosten-${def.id}-pfosten`;
    g.userData.postTopY = g.userData.groundY + C.post.h;
  }
  /* ---------- 6 Beton-Stuetzpfeiler mit Kopfbalken ---------- */
  const P = C.pier;
  const pierColCY = P.footH + P.colH / 2;
  const pierCapCY = P.footH + P.colH + P.capH / 2;
  for (const def of L.piers) {
    const g = subGroup(root, `brueckenpfeiler-${def.id}`, 'bridgePier', def, 0, 0, 0);
    part(g, P.footSize, P.footH, P.footSize, HM.concreteDark, 0, P.footH / 2, 0)
      .name = `brueckenpfeiler-${def.id}-fundament`;
    part(g, P.colSize, P.colH, P.colSize, HM.concrete, 0, pierColCY, 0)
      .name = `brueckenpfeiler-${def.id}-saeule`;
    part(g, P.capLen, P.capH, P.capW, HM.concreteDark, P.capOffM, pierCapCY, 0)
      .name = `brueckenpfeiler-${def.id}-kopfbalken`;
    g.userData.pierTopY = g.userData.groundY + P.topM;
  }
  /* ---------- 4 Widerlager mit Sockel, Block und Deckplatte ---------- */
  const AB = C.abutment;
  for (const def of L.abutments) {
    const g = subGroup(root, `brueckenwiderlager-${def.id}`, 'bridgeAbutment', def, 0, 0, 0);
    part(g, AB.slabLen, AB.baseH, AB.slabThick, HM.concreteDark, 0, AB.baseH / 2, 0)
      .name = `brueckenwiderlager-${def.id}-sockel`;
    part(g, AB.len, AB.h, AB.thick, HM.concrete, 0, AB.baseH + AB.h / 2, 0)
      .name = `brueckenwiderlager-${def.id}-block`;
    part(g, AB.slabLen, AB.slabH, AB.slabThick, HM.concreteDark, 0, AB.baseH + AB.h + AB.slabH / 2, 0)
      .name = `brueckenwiderlager-${def.id}-platte`;
    g.userData.abutmentTopY = g.userData.groundY + AB.topM;
  }
  /* ---------- 2 Stahlgelaender-Akzente ---------- */
  for (const def of L.rails) {
    const g = subGroup(root, `stahlgelaender-${def.id}`, 'bridgeRail', def, 0, 0, 0);
    if (def.variant === 'abutment') {
      const baseY = AB.topM;
      for (const px of [-1.4, 0, 1.4]) {
        part(g, C.rail.postW, 1.0, C.rail.postW, HM.guard, px, baseY + 0.5, 0)
          .name = `stahlgelaender-${def.id}-pfosten-${px}`;
      }
      part(g, 3.0, 0.1, 0.14, HM.guard, 0, baseY + 1.05, 0).name = `stahlgelaender-${def.id}-holm-oben`;
      part(g, 3.0, 0.08, 0.1, HM.guard, 0, baseY + 0.58, 0).name = `stahlgelaender-${def.id}-holm-mitte`;
      g.userData.railTopY = g.userData.groundY + baseY + 1.1;
      g.userData.railBaseY = g.userData.groundY + baseY;
    } else {
      for (const px of [-3.2, -1.6, 0, 1.6, 3.2]) {
        part(g, C.rail.postW, C.rail.postH, C.rail.postW, HM.guard, px, C.rail.postH / 2, 0)
          .name = `stahlgelaender-${def.id}-pfosten-${px}`;
      }
      part(g, C.rail.len, 0.1, 0.14, HM.guard, 0, C.rail.topY, 0).name = `stahlgelaender-${def.id}-holm-oben`;
      part(g, C.rail.len, 0.08, 0.1, HM.guard, 0, C.rail.midY, 0).name = `stahlgelaender-${def.id}-holm-mitte`;
      g.userData.railTopY = g.userData.groundY + C.rail.topY + 0.05;
      g.userData.railBaseY = g.userData.groundY;
    }
  }
  /* ---------- Sandstein-Kirchhofmauer (1,4 m) mit Tor, Ecken, Grabsteinen ---------- */
  {
    const def = L.churchyard;
    const CY = C.churchyard;
    const g = subGroup(root, 'kirchhof-mauer', 'churchyard', def, 0, 0, 0);
    const wallCY = CY.wallH / 2;
    const copY = CY.wallH + CY.copingH / 2;
    const segLen = (CY.w - CY.gateW) / 2;
    const segCX = CY.gateW / 2 + segLen / 2;
    part(g, CY.w, CY.wallH, CY.wallThick, sandMat, 0, wallCY, -(CY.d / 2 - CY.wallThick / 2))
      .name = 'kirchhof-mauer-nord';
    part(g, CY.w + 0.3, CY.copingH, CY.wallThick + 0.17, sandDarkMat, 0, copY, -(CY.d / 2 - CY.wallThick / 2))
      .name = 'kirchhof-abdeckung-nord';
    for (const sx of [-1, 1]) {
      const side = sx < 0 ? 'west' : 'ost';
      part(g, segLen, CY.wallH, CY.wallThick, sandMat, sx * segCX, wallCY, CY.d / 2 - CY.wallThick / 2)
        .name = `kirchhof-mauer-sued-${side}`;
      part(g, segLen + 0.3, CY.copingH, CY.wallThick + 0.17, sandDarkMat, sx * segCX, copY, CY.d / 2 - CY.wallThick / 2)
        .name = `kirchhof-abdeckung-sued-${side}`;
      part(g, CY.wallThick, CY.wallH, CY.d - 2 * CY.wallThick, sandMat, sx * (CY.w / 2 - CY.wallThick / 2), wallCY, 0)
        .name = `kirchhof-mauer-${side}`;
      part(g, CY.wallThick + 0.17, CY.copingH, CY.d - 0.4, sandDarkMat, sx * (CY.w / 2 - CY.wallThick / 2), copY, 0)
        .name = `kirchhof-abdeckung-${side}`;
    }
    const cornerDefs = [[-1, -1, 'nordwest'], [1, -1, 'nordost'], [-1, 1, 'suedwest'], [1, 1, 'suedost']];
    for (const [sx, sz, cname] of cornerDefs) {
      const cx = sx * (CY.w / 2 - CY.wallThick / 2);
      const cz = sz * (CY.d / 2 - CY.wallThick / 2);
      part(g, 0.55, CY.cornerH, 0.55, sandDarkMat, cx, CY.cornerH / 2, cz)
        .name = `kirchhof-eckpfosten-${cname}`;
      const cap = cyl(g, 0.1, 0.52, 0.32, sandDarkMat, cx, CY.cornerH + 0.16, cz, 4);
      cap.rotation.y = Math.PI / 4;
      cap.name = `kirchhof-eckpfosten-${cname}-kappe`;
    }
    for (const sx of [-1, 1]) {
      const side = sx < 0 ? 'west' : 'ost';
      const px = sx * (CY.gateW / 2 + 0.15);
      const pz = CY.d / 2 - CY.wallThick / 2;
      part(g, 0.45, 1.55, 0.45, sandDarkMat, px, 0.775, pz).name = `kirchhof-torpfosten-${side}`;
      const ball = new THREE.Mesh(new THREE.SphereGeometry(0.17, 12, 10), sandDarkMat);
      ball.name = `kirchhof-torpfosten-${side}-kugel`;
      ball.position.set(px, 1.72, pz);
      ball.castShadow = true;
      g.add(ball);
    }
    const leaf = new THREE.Group();
    leaf.name = 'kirchhof-torfluegel';
    leaf.position.set(CY.gateW / 2 + 0.15, 0, CY.d / 2 - CY.wallThick / 2);
    leaf.rotation.y = -2.25;
    g.add(leaf);
    for (let i = 0; i < 5; i++) {
      part(leaf, 0.05, 1.15, 0.05, steelDarkMat, 0.28 + i * 0.34, 0.72, 0)
        .name = `kirchhof-torfluegel-stab${i}`;
    }
    part(leaf, 1.75, 0.08, 0.04, steelDarkMat, 0.92, 1.22, 0).name = 'kirchhof-torfluegel-holm-oben';
    part(leaf, 1.75, 0.08, 0.04, steelDarkMat, 0.92, 0.32, 0).name = 'kirchhof-torfluegel-holm-unten';
    part(g, 1.9, 0.07, 3.6, gravelMat, 0, 0.035, 3.55).name = 'kirchhof-weg';
    for (const stoneDef of L.gravestones) {
      const lx = stoneDef.x - def.x;
      const lz = stoneDef.z - def.z;
      part(g, 0.8, 0.18, 0.3, sandDarkMat, lx, 0.09, lz, stoneDef.ry).name = `grabstein-${stoneDef.id}-sockel`;
      part(g, 0.62, 0.92, 0.12, sandMat, lx, 0.64, lz, stoneDef.ry).name = `grabstein-${stoneDef.id}-stein`;
      const helm = cyl(g, 0.08, 0.44, 0.24, sandDarkMat, lx, 1.22, lz, 4);
      helm.rotation.y = (stoneDef.ry || 0) + Math.PI / 4;
      helm.name = `grabstein-${stoneDef.id}-helm`;
    }
    g.userData.wallTopY = g.userData.groundY + CY.wallH;
    g.userData.gravestoneCount = L.gravestones.length;
  }
  /* ---------- Friedhofs-Kapelle: Waende 5,4 m, First 6,8 m, Tuer 2,50 m ---------- */
  {
    const def = L.chapel;
    const CH = C.chapel;
    const g = subGroup(root, 'friedhofskapelle', 'chapel', def, 0, 0, 0);
    const wallHgt = CH.wallTopM - CH.plinthH;
    const wallCY = CH.plinthH + wallHgt / 2;
    const innerW = CH.w - 2 * CH.wallThick;
    part(g, CH.w + 0.6, CH.plinthH, CH.d + 0.6, sandDarkMat, 0, CH.plinthH / 2, 0)
      .name = 'kapelle-plinthe';
    part(g, CH.doorW + 0.6, 0.18, 0.7, sandDarkMat, 0, CH.plinthH + 0.09, CH.d / 2 + 0.65)
      .name = 'kapelle-tuerstufe';
    part(g, CH.wallThick, wallHgt, CH.d, chapelWallMat, -(CH.w / 2 - CH.wallThick / 2), wallCY, 0)
      .name = 'kapelle-wand-west';
    part(g, CH.wallThick, wallHgt, CH.d, chapelWallMat, CH.w / 2 - CH.wallThick / 2, wallCY, 0)
      .name = 'kapelle-wand-ost';
    part(g, innerW, wallHgt, CH.wallThick, chapelWallMat, 0, wallCY, -(CH.d / 2 - CH.wallThick / 2))
      .name = 'kapelle-wand-nord';
    const segW = (innerW - CH.doorW) / 2;
    const segCX = CH.doorW / 2 + segW / 2;
    for (const sx of [-1, 1]) {
      part(g, segW, wallHgt, CH.wallThick, chapelWallMat, sx * segCX, wallCY, CH.d / 2 - CH.wallThick / 2)
        .name = sx < 0 ? 'kapelle-wand-sued-links' : 'kapelle-wand-sued-rechts';
    }
    const lintelH = CH.wallTopM - (CH.plinthH + CH.doorH);
    part(g, CH.doorW, lintelH, CH.wallThick, chapelWallMat, 0, CH.plinthH + CH.doorH + lintelH / 2, CH.d / 2 - CH.wallThick / 2)
      .name = 'kapelle-wand-sued-sturz';
    part(g, CH.doorW, CH.doorH, 0.1, doorMat, 0, CH.plinthH + CH.doorH / 2, CH.d / 2 - 0.05)
      .name = 'kapelle-tuer';
    const handle = new THREE.Mesh(new THREE.SphereGeometry(0.06, 10, 8), goldMat);
    handle.name = 'kapelle-tuergriff';
    handle.position.set(0.42, CH.plinthH + 1.05, CH.d / 2 + 0.06);
    g.add(handle);
    const gableShape = new THREE.Shape();
    gableShape.moveTo(-innerW / 2, CH.wallTopM);
    gableShape.lineTo(innerW / 2, CH.wallTopM);
    gableShape.lineTo(0, CH.ridgeM);
    gableShape.closePath();
    const gableGeo = new THREE.ExtrudeGeometry(gableShape, { depth: CH.wallThick, bevelEnabled: false });
    for (const [gz, gname] of [[CH.d / 2 - CH.wallThick, 'kapelle-giebel-sued'], [-CH.d / 2, 'kapelle-giebel-nord']]) {
      const gable = new THREE.Mesh(gableGeo, chapelWallMat);
      gable.name = gname;
      gable.position.set(0, 0, gz);
      gable.castShadow = true;
      gable.receiveShadow = true;
      g.add(gable);
    }
    for (const sx of [-1, 1]) {
      const side = sx < 0 ? 'west' : 'ost';
      for (const wz of [-1.75, 1.75]) {
        const wname = `kapelle-fenster-${side}-${wz < 0 ? 'nord' : 'sued'}`;
        part(g, 0.08, 1.7, 0.95, glassMat, sx * (CH.w / 2 + 0.02), 3.0, wz).name = wname;
        part(g, 0.16, 0.12, 1.2, sandDarkMat, sx * (CH.w / 2 + 0.04), 2.09, wz).name = `${wname}-sims`;
      }
    }
    const slopeLen = Math.hypot(3.45, CH.ridgeM - 5.2);
    const slopeAng = Math.atan2(CH.ridgeM - 5.2, 3.45);
    const roofOst = part(g, slopeLen, CH.roofThick, CH.roofLen, roofMat, 1.76, 6.08, 0);
    roofOst.rotation.z = -slopeAng;
    roofOst.name = 'kapelle-dach-ost';
    const roofWest = part(g, slopeLen, CH.roofThick, CH.roofLen, roofMat, -1.76, 6.08, 0);
    roofWest.rotation.z = slopeAng;
    roofWest.name = 'kapelle-dach-west';
    part(g, 0.34, 0.24, CH.roofLen, HM.trunk, 0, 6.86, 0).name = 'kapelle-firstbalken';
    part(g, 0.07, 0.85, 0.07, HM.guard, 0, 7.35, 3.8).name = 'kapelle-firstkreuz-schaft';
    part(g, 0.5, 0.07, 0.07, HM.guard, 0, 7.52, 3.8).name = 'kapelle-firstkreuz-arm';
    g.userData.wallTopY = g.userData.groundY + CH.wallTopM;
    g.userData.ridgeY = g.userData.groundY + CH.ridgeM;
    g.userData.doorBottomY = g.userData.groundY + CH.plinthH;
    g.userData.doorTopY = g.userData.groundY + CH.plinthH + CH.doorH;
    g.userData.doorH = CH.doorH;
    g.userData.wallH = CH.wallTopM;
    g.userData.ridgeH = CH.ridgeM;
  }
  /* ---------- Gedenkkreuz vor der Kapelle ---------- */
  {
    const def = L.memorialCross;
    const g = subGroup(root, 'gedenkkreuz', 'memorialCross', def, 0, 0, 0);
    const stepH = 0.22;
    part(g, C.cross.step1, stepH, C.cross.step1, sandDarkMat, 0, stepH / 2, 0)
      .name = 'gedenkkreuz-stufe1';
    part(g, C.cross.step2, stepH, C.cross.step2, sandDarkMat, 0, stepH + stepH / 2, 0)
      .name = 'gedenkkreuz-stufe2';
    const shaftBase = 2 * stepH;
    part(g, 0.62, C.cross.baseH, 0.62, sandMat, 0, shaftBase + C.cross.baseH / 2, 0)
      .name = 'gedenkkreuz-sockel';
    const shaftH = 2.3;
    part(g, 0.26, shaftH, 0.26, sandMat, 0, shaftBase + shaftH / 2, 0)
      .name = 'gedenkkreuz-schaft';
    part(g, 1.15, 0.24, 0.24, sandMat, 0, shaftBase + 1.61, 0)
      .name = 'gedenkkreuz-querbalken';
    g.userData.crossTopY = g.userData.groundY + C.cross.topM;
  }
  root.userData.panelCount = L.panels.length;
  root.userData.postCount = L.posts.length;
  root.userData.pierCount = L.piers.length;
  root.userData.abutmentCount = L.abutments.length;
  root.userData.railCount = L.rails.length;
  root.userData.churchyardCount = 1;
  root.userData.chapelCount = 1;
  root.userData.memorialCrossCount = 1;
  root.userData.gravestoneCount = L.gravestones.length;
  root.userData.soundwallChapelChildCount = root.children.length;
  return root;
}
/* LAB-Haupthalle (Masse aus main.js buildWorld): Boden 28,4 x 16,4 m


   bei (0, 0), FLOOR_Y 0,12, Fliesenebene 0,172; Innenwaende x +-13,975
   und z -7,975 (Wandstaerke 0,35 bei x +-14,15 / z -8,15). Spieler-Spawn
   (0, 5,4) und die acht Stationen bleiben vollstaendig frei. */
export const LAB_HALL_LAYOUT = {
  floorY: 0.12, tileY: 0.172,
  innerX: 13.975, innerZ: 7.975, outerX: 14.2, outerZ: 8.2,
  ceilingY: 6.3, lightBandY: 5.8, lightBandColor: 0xfff6dc,
  runnerYOffset: 0.025, runnerH: 0.04,
  spawn: { x: 0, z: 5.4 },
  stations: {
    desk: { x: -8, z: 4.5 }, beds: { x: -8, z: -4 }, kitchen: { x: 8, z: -4.5 },
    shower: { x: 11, z: -0.5 }, office: { x: 9, z: 4.5 }, police: { x: -11, z: 5 },
    workshop: { x: 0, z: -6 }, entrance: { x: 0, z: 7.5 }
  },
  lightBands: [
    { id: 'nw', x: -9, z: -4.2 }, { id: 'n', x: 0, z: -4.2 }, { id: 'ne', x: 9, z: -4.2 },
    { id: 'sw', x: -9, z: 4.2 }, { id: 's', x: 0, z: 4.2 }, { id: 'se', x: 9, z: 4.2 }
  ],
  wallBoards: [
    { id: 'hausordnung', title: 'Hausordnung', sub: 'Ruhe · Sauberkeit · Respekt', x: -13.94, z: -1.5, ry: Math.PI / 2 },
    { id: 'essensplan', title: 'Essensplan', sub: 'Kueche · Ausgabezeiten an der Tafel', x: 8, z: -7.94, ry: 0 },
    { id: 'deutschkurs', title: 'Deutschkurs', sub: 'Kurse im Beratungstrakt · Anmeldung', x: 13.94, z: -1.5, ry: -Math.PI / 2 }
  ],
  runners: [
    { id: 'desk', label: 'Leitmatte Anmeldung', x: -8, z: 1.9, w: 1.5, d: 2.6, color: 0x7a4a3a, innerColor: 0x9a6a54 },
    { id: 'kitchen', label: 'Leitmatte Kueche', x: 8, z: -1.7, w: 1.5, d: 2.6, color: 0x3f6b6b, innerColor: 0x63908c },
    { id: 'beds', label: 'Leitmatte Schlafraum', x: -8, z: -1.9, w: 1.5, d: 2.6, color: 0x4a5a8a, innerColor: 0x7183b3 },
    { id: 'office', label: 'Leitmatte Beratung', x: 9, z: 1.9, w: 1.5, d: 2.6, color: 0x5a6b3f, innerColor: 0x7d9160 }
  ],
  plants: [
    { id: 'nw', label: 'Zimmerpflanze Ecke Nordwest', x: -13, z: -7.25, footprintR: 0.55 },
    { id: 'ne', label: 'Zimmerpflanze Ecke Nordost', x: 13, z: -7.25, footprintR: 0.55 },
    { id: 'sw', label: 'Zimmerpflanze Ecke Suedwest', x: -13, z: 7.25, footprintR: 0.55 },
    { id: 'se', label: 'Zimmerpflanze Ecke Suedost', x: 13, z: 7.25, footprintR: 0.55 }
  ]
};
/* Alle Hallen-Details als EINE Gruppe `lab-hall-interior-details`
   (userData.isDynamicEffect = true, 0 neue PointLights): 6 emissive
   Decken-Lichtbaender #fff6dc unter der Decke (y 5,8, Decke 6,3),
   3 gerahmte Wandtafeln buendig an den Innenwaenden, 4 flache
   Bodenlaeufer (Mitte 0,025 ueber der Fliesenebene) und 4
   Terrakotta-Zimmerpflanzen in den freien Hallenecken. */
export function createHallInteriorDetails(opts = {}) {
  const o = opts || {};
  const L = LAB_HALL_LAYOUT;
  const tileY = Number.isFinite(Number(o.tileY)) ? Number(o.tileY) : L.tileY;
  const root = new THREE.Group();
  root.name = 'lab-hall-interior-details';
  root.userData.isDynamicEffect = true;
  const housingMat = stdMat(0x3a3d40, 0.5, 0.4);
  const lightMat = new THREE.MeshStandardMaterial({
    color: L.lightBandColor, emissive: L.lightBandColor,
    emissiveIntensity: 1.7, roughness: 0.4, metalness: 0
  });
  const frameMat = stdMat(0x5a4630, 0.7, 0);
  const terraMat = stdMat(0xb0603c, 0.85, 0);
  const soilMat = stdMat(0x4a3826, 1, 0);
  const leafMats = [stdMat(0x3f6b2e), stdMat(0x527a3a), stdMat(0x2f5a28)].map((m) => { m.roughness = 0.95; return m; });
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  for (const def of L.lightBands) {
    const g = new THREE.Group();
    g.name = `hall-light-${def.id}`;
    g.position.set(def.x, L.lightBandY, def.z);
    g.userData = { isHallDetail: true, kind: 'ceilingLight', id: def.id, x: def.x, z: def.z, y: L.lightBandY };
    boxMesh(g, 2.6, 0.08, 0.38, housingMat, 0, 0, 0).name = `hall-light-${def.id}-housing`;
    const diffuser = boxMesh(g, 2.45, 0.05, 0.28, lightMat, 0, -0.055, 0);
    diffuser.name = `hall-light-${def.id}-diffuser`;
    diffuser.castShadow = false;
    for (const rx of [-0.9, 0.9]) {
      cyl(g, 0.02, 0.02, 0.34, housingMat, rx, 0.2, 0, 6).name = `hall-light-${def.id}-rod`;
    }
    root.add(g);
  }
  for (const def of L.wallBoards) {
    const g = new THREE.Group();
    g.name = `hall-board-${def.id}`;
    g.position.set(def.x, L.floorY + 1.55, def.z);
    g.rotation.y = def.ry;
    g.userData = { isHallDetail: true, kind: 'wallBoard', id: def.id, title: def.title, x: def.x, z: def.z, ry: def.ry };
    boxMesh(g, 1.56, 0.84, 0.06, frameMat, 0, 0, 0).name = `hall-board-${def.id}-frame`;
    const sheet = canvasPanel(1.38, 0.66, 512, 256, 0xf3ecd8, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#f3ecd8';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.fillStyle = '#1f4630';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.font = '900 54px "Red Hat Display", Arial, sans-serif';
      ctx.fillText(def.title, Wp / 2, 52);
      ctx.fillStyle = '#c9a227';
      ctx.fillRect(48, 92, Wp - 96, 7);
      ctx.fillStyle = '#6b5a33';
      ctx.font = '700 30px "Red Hat Text", Arial, sans-serif';
      ctx.fillText(def.sub, Wp / 2, 132);
      ctx.fillStyle = '#b8ab84';
      for (let li = 0; li < 3; li++) ctx.fillRect(56, 176 + li * 24, Wp - 112 - li * 70, 10);
    });
    sheet.name = `hall-board-${def.id}-sheet`;
    sheet.position.set(0, 0, 0.04);
    g.add(sheet);
    root.add(g);
  }
  for (const def of L.runners) {
    const g = new THREE.Group();
    g.name = `hall-runner-${def.id}`;
    g.position.set(def.x, tileY, def.z);
    g.userData = {
      isHallDetail: true, kind: 'floorRunner', id: def.id,
      x: def.x, z: def.z, w: def.w, d: def.d, yOffset: L.runnerYOffset, groundY: tileY
    };
    const base = boxMesh(g, def.w, L.runnerH, def.d, stdMat(def.color, 0.95, 0), 0, L.runnerYOffset, 0);
    base.name = `hall-runner-${def.id}-base`;
    base.castShadow = false;
    const inset = boxMesh(g, def.w - 0.26, 0.014, def.d - 0.26, stdMat(def.innerColor, 0.95, 0), 0, L.runnerYOffset + L.runnerH / 2 + 0.007, 0);
    inset.name = `hall-runner-${def.id}-inset`;
    inset.castShadow = false;
    root.add(g);
  }
  const leafGeo = new THREE.IcosahedronGeometry(0.34, 1);
  L.plants.forEach((def, i) => {
    const g = new THREE.Group();
    g.name = `hall-plant-${def.id}`;
    g.position.set(def.x, tileY, def.z);
    g.rotation.y = i * 0.7;
    g.userData = {
      isHallDetail: true, kind: 'hallPlant', id: def.id,
      x: def.x, z: def.z, footprintR: def.footprintR, groundY: tileY
    };
    cyl(g, 0.27, 0.2, 0.44, terraMat, 0, 0.22, 0).name = `hall-plant-${def.id}-pot`;
    cyl(g, 0.29, 0.29, 0.09, terraMat, 0, 0.45, 0).name = `hall-plant-${def.id}-rim`;
    cyl(g, 0.24, 0.24, 0.04, soilMat, 0, 0.49, 0).name = `hall-plant-${def.id}-soil`;
    cyl(g, 0.035, 0.05, 0.5, HM.trunk, 0, 0.72, 0, 8).name = `hall-plant-${def.id}-trunk`;
    [[0, 1.08, 0], [0.22, 0.9, 0.1], [-0.2, 0.94, -0.08]].forEach((p, pi) => {
      const leaf = new THREE.Mesh(leafGeo, leafMats[(i + pi) % leafMats.length]);
      leaf.name = `hall-plant-${def.id}-leaf${pi}`;
      leaf.position.set(p[0], p[1], p[2]);
      leaf.scale.set(1, 0.85, 1);
      leaf.castShadow = true;
      g.add(leaf);
    });
    root.add(g);
  });
  root.userData.lightBandCount = L.lightBands.length;
  root.userData.wallBoardCount = L.wallBoards.length;
  root.userData.runnerCount = L.runners.length;
  root.userData.plantCount = L.plants.length;
  return root;
}
/* Haengt die Hallen-Details sauber in eine vorhandene Szene ein
   (main.js ruft dies nach dem Hallenbau auf). Ohne Szene: kein Effekt. */
export function addHallInteriorDetails(scene) {
  if (!scene || typeof scene.add !== 'function') return null;
  const g = createHallInteriorDetails();
  scene.add(g);
  return g;
}

/* Grafik-Detail Pfeiler 13 (Web-Spiegelung des PS2-Bulli-Ausbaus):
   sichtbare 3D-Upgrades am Heim-Bulli aus main.js (Breite 1,9 m,
   Laenge 4,25 m, Front +Z, Dachoberkante y 2,14). Alle Teile haengen
   als EINE Kindgruppe direkt an der bulliGroup und tragen
   userData.isDynamicEffect = true (statisches Welt-Budget bleibt
   unveraendert). 0 neue PointLights: der Amber-Warnbalken leuchtet
   nur ueber 2 getrennte emissive-Materialien (#ffb022). */
export const BULLI_UPGRADE_CFG = {
  bulliWidth: 1.9, bulliLength: 4.25, roofTopY: 2.14,
  amberColor: 0xffb022, blinkPeriodSec: 0.45, blinkPeriodDrivingSec: 0.3,
  amberOnIntensity: 2.6, amberOffIntensity: 0.22
};
export const BULLI_UPGRADE_PARTS = [
  { id: 'roofRack', label: 'Dachgepaecktraeger', upgrade: 'cargo' },
  { id: 'supplyCrateA', label: 'Vorratskiste A', upgrade: 'cargo' },
  { id: 'supplyCrateB', label: 'Vorratskiste B', upgrade: 'cargo' },
  { id: 'bullbar', label: 'Chrom-Frontrammschutz', upgrade: 'motor' },
  { id: 'twinExhaust', label: 'Twin-Auspuff', upgrade: 'motor' },
  { id: 'sideTank', label: 'Zusatz-Reservetank', upgrade: 'tank' },
  { id: 'amberBeaconLeft', label: 'Amber-Warnbalken links', upgrade: 'beacon' },
  { id: 'amberBeaconRight', label: 'Amber-Warnbalken rechts', upgrade: 'beacon' }
];
function bulliUpgradeLv(raw) {
  const n = Number(raw);
  if (!Number.isFinite(n)) return 0;
  return Math.max(0, Math.min(3, Math.floor(n)));
}
function bulliCargoN(raw) {
  const n = Number(raw);
  if (!Number.isFinite(n)) return 0;
  return Math.max(0, Math.floor(n));
}
/* Reine Sichtbarkeit der 8 Anbauteile. levels akzeptiert die
   main.js-Feldnamen (motor/turbo/bulliTurboLv, tank/bulliTankLv,
   cargo/bulliCargoLv) und klemmt jeden Wert NaN-sicher auf 0..3. */
export function bulliUpgradeVisibility(levels, cargoCount, contractActive) {
  const L = levels && typeof levels === 'object' ? levels : {};
  const motor = bulliUpgradeLv(L.motor !== undefined ? L.motor : (L.turbo !== undefined ? L.turbo : L.bulliTurboLv));
  const tank = bulliUpgradeLv(L.tank !== undefined ? L.tank : L.bulliTankLv);
  const cargo = bulliUpgradeLv(L.cargo !== undefined ? L.cargo : L.bulliCargoLv);
  const cargoN = bulliCargoN(cargoCount);
  const rack = cargo >= 1 || cargoN >= 1;
  const beacon = motor >= 2 || tank >= 2 || !!contractActive;
  return {
    roofRack: rack,
    supplyCrateA: rack,
    supplyCrateB: cargo >= 2 || cargoN >= 2,
    bullbar: motor >= 1,
    twinExhaust: motor >= 1,
    sideTank: tank >= 1,
    amberBeaconLeft: beacon,
    amberBeaconRight: beacon
  };
}
/* Alle 8 Anbauteile als eine Gruppe in Bulli-Lokalachsen (Front +Z):
   Dachgepaecktraeger auf der Dachoberkante (y 2,14) mit 2 Vorrats-
   kisten am vorderen Dachabschnitt (z 0,85, frei vor den Ladekisten
   aus main.js), Chrom-Bullbar vor der Front (z > 2,14), Twin-Auspuff
   am Heck (z < -2,14), Reservetank tief an der rechten Seite
   (x 1,13, y 0,58, unter dem HEIM-BULLI-Schriftzug und zwischen den
   Raedern) und Amber-Warnbalken ueber der Windschutzscheibe
   (z 1,98, auf der Creme-Dachkante y 1,8). Start: alles unsichtbar. */
export function createBulliUpgradeParts() {
  const C = BULLI_UPGRADE_CFG;
  const root = new THREE.Group();
  root.name = 'bulli-upgrade-parts';
  root.userData.isDynamicEffect = true;
  const chromeMat = stdMat(0xd8dee6, 0.28, 0.9);
  const steelMat = stdMat(0x3c4148, 0.5, 0.6);
  const darkMat = stdMat(0x1c1e22, 0.6, 0.3);
  const crateMat = stdMat(0x8a6a3d, 0.9, 0);
  const crateLidMat = stdMat(0x6e5636, 0.9, 0);
  const tankMat = stdMat(0xb8bcc2, 0.35, 0.85);
  const capMat = stdMat(0xa83c2a, 0.6, 0.1);
  const amberMats = {};
  const partOf = (id) => {
    const def = BULLI_UPGRADE_PARTS.find((p) => p.id === id) || { id, label: id, upgrade: '' };
    const g = new THREE.Group();
    g.name = `bulli-upgrade-${id}`;
    g.userData = { isDynamicEffect: true, isBulliUpgradePart: true, partId: id, label: def.label, upgrade: def.upgrade };
    g.visible = false;
    root.add(g);
    return g;
  };
  const mkBox = (parent, w, h, d, mat, x, y, z, name) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z);
    m.name = name;
    m.castShadow = true;
    m.userData.isDynamicEffect = true;
    return m;
  };
  const mkCyl = (parent, rTop, rBot, h, mat, x, y, z, name, seg = 14) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.name = name;
    m.position.set(x, y, z);
    m.castShadow = true;
    m.userData.isDynamicEffect = true;
    parent.add(m);
    return m;
  };
  /* Dachgepaecktraeger: 2 Laengsschienen, 5 Querstaebe, 4 Fuesse. */
  const rack = partOf('roofRack');
  for (const sx of [-1, 1]) {
    mkBox(rack, 0.07, 0.06, 2.9, steelMat, sx * 0.68, C.roofTopY + 0.18, -0.2, `bulli-upgrade-roofRack-rail${sx < 0 ? 'L' : 'R'}`);
    for (const lz of [-1.55, 1.15]) {
      mkBox(rack, 0.07, 0.16, 0.07, steelMat, sx * 0.68, C.roofTopY + 0.08, lz, `bulli-upgrade-roofRack-leg${sx < 0 ? 'L' : 'R'}${lz < 0 ? 'Rear' : 'Front'}`);
    }
  }
  for (const cz of [-1.55, -0.85, -0.15, 0.55, 1.15]) {
    mkBox(rack, 1.42, 0.05, 0.08, steelMat, 0, C.roofTopY + 0.16, cz, `bulli-upgrade-roofRack-cross${cz}`);
  }
  /* 2 Vorratskisten nebeneinander auf dem vorderen Dachabschnitt. */
  const mkCrate = (id, cx) => {
    const g = partOf(id);
    mkBox(g, 0.72, 0.44, 0.52, crateMat, cx, C.roofTopY + 0.43, 0.85, `bulli-upgrade-${id}-body`);
    mkBox(g, 0.78, 0.07, 0.58, crateLidMat, cx, C.roofTopY + 0.68, 0.85, `bulli-upgrade-${id}-lid`);
    for (const sx of [-0.22, 0.22]) {
      mkBox(g, 0.06, 0.46, 0.54, steelMat, cx + sx, C.roofTopY + 0.43, 0.85, `bulli-upgrade-${id}-strap${sx < 0 ? 'L' : 'R'}`);
    }
    return g;
  };
  mkCrate('supplyCrateA', -0.4);
  mkCrate('supplyCrateB', 0.4);
  /* Chrom-Bullbar: 2 Querrohre, 2 Senkrechte, 2 Halter zur Front. */
  const bullbar = partOf('bullbar');
  for (const [by, nm] of [[0.72, 'quer-unten'], [1.08, 'quer-oben']]) {
    const tube = mkCyl(bullbar, 0.055, 0.055, 1.7, chromeMat, 0, by, 2.38, `bulli-upgrade-bullbar-${nm}`, 12);
    tube.rotation.z = Math.PI / 2;
  }
  for (const sx of [-1, 1]) {
    mkCyl(bullbar, 0.05, 0.05, 0.94, chromeMat, sx * 0.62, 0.9, 2.38, `bulli-upgrade-bullbar-senkr${sx < 0 ? 'L' : 'R'}`, 12);
    mkBox(bullbar, 0.09, 0.09, 0.32, chromeMat, sx * 0.62, 0.72, 2.24, `bulli-upgrade-bullbar-halter${sx < 0 ? 'L' : 'R'}`);
  }
  /* Twin-Auspuff: 2 Chrom-Endrohre mit dunkler Innenhuelse am Heck. */
  const exhaust = partOf('twinExhaust');
  for (const [ex, side] of [[0.42, 'L'], [0.66, 'R']]) {
    const pipe = mkCyl(exhaust, 0.07, 0.07, 0.52, chromeMat, ex, 0.38, -2.34, `bulli-upgrade-twinExhaust-rohr${side}`, 12);
    pipe.rotation.x = Math.PI / 2;
    const tip = mkCyl(exhaust, 0.052, 0.052, 0.08, darkMat, ex, 0.38, -2.58, `bulli-upgrade-twinExhaust-spitze${side}`, 12);
    tip.rotation.x = Math.PI / 2;
  }
  /* Zusatz-Reservetank: Laengszylinder mit 2 Baendern und Fuelleinsatz. */
  const sideTank = partOf('sideTank');
  const tankBody = mkCyl(sideTank, 0.23, 0.23, 1.3, tankMat, 1.13, 0.58, -0.35, 'bulli-upgrade-sideTank-koerper', 18);
  tankBody.rotation.x = Math.PI / 2;
  for (const bz of [-0.85, 0.15]) {
    const band = mkCyl(sideTank, 0.245, 0.245, 0.09, steelMat, 1.13, 0.58, bz, `bulli-upgrade-sideTank-band${bz}`, 18);
    band.rotation.x = Math.PI / 2;
  }
  mkCyl(sideTank, 0.06, 0.06, 0.1, capMat, 1.13, 0.82, -0.85, 'bulli-upgrade-sideTank-einsatz', 10);
  mkBox(sideTank, 0.24, 0.1, 0.5, steelMat, 1.02, 0.58, -0.35, 'bulli-upgrade-sideTank-halter');
  /* Amber-Warnbalken ueber der Scheibe: je Haelfte Gehaeuse-Teil,
     Fuss, eigenes emissive-Modul (#ffb022) und Kappe. 0 PointLights. */
  for (const [id, mx, side] of [['amberBeaconLeft', -0.32, 'L'], ['amberBeaconRight', 0.32, 'R']]) {
    const g = partOf(id);
    mkBox(g, 0.48, 0.07, 0.22, steelMat, mx * 0.75, 1.835, 1.98, `bulli-upgrade-${id}-gehaeuse`);
    mkBox(g, 0.1, 0.08, 0.12, steelMat, mx, 1.89, 1.98, `bulli-upgrade-${id}-fuss`);
    const lensMat = new THREE.MeshStandardMaterial({
      color: C.amberColor, emissive: C.amberColor,
      emissiveIntensity: C.amberOffIntensity, roughness: 0.35, metalness: 0
    });
    const lens = mkBox(g, 0.3, 0.13, 0.16, lensMat, mx, 1.995, 1.98, `bulli-upgrade-${id}-modul`);
    lens.castShadow = false;
    lens.userData.amberLens = true;
    amberMats[side] = lensMat;
    mkBox(g, 0.32, 0.04, 0.18, steelMat, mx, 2.08, 1.98, `bulli-upgrade-${id}-kappe`);
  }
  const parts = {};
  for (const def of BULLI_UPGRADE_PARTS) {
    parts[def.id] = root.children.find((k) => k.userData && k.userData.partId === def.id) || null;
  }
  root.userData.partCount = BULLI_UPGRADE_PARTS.length;
  root.userData.parts = parts;
  root.userData.amberMats = amberMats;
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  return root;
}
/* Haengt die 8 Anbauteile je nach Ausbaustufe ein oder aus und
   laesst die 2 Amber-Module abwechselnd blinken (nur emissive,
   0 neue PointLights). Blinkperiode 0,45 s, fahrend 0,3 s.
   NaN bei elapsed/Levels faellt auf Phase 0 bzw. Stufe 0 zurueck.
   Gibt die reine Sichtbarkeits-Map zurueck (auch ohne parts). */
export function syncBulliUpgradeParts(parts, levels, cargoCount, contractActive, elapsed, driving) {
  const C = BULLI_UPGRADE_CFG;
  const vis = bulliUpgradeVisibility(levels, cargoCount, contractActive);
  const t = Number(elapsed);
  const period = driving ? C.blinkPeriodDrivingSec : C.blinkPeriodSec;
  const phase = Number.isFinite(t) ? Math.floor(Math.abs(t) / period) % 2 : 0;
  const mats = parts && parts.userData ? parts.userData.amberMats : null;
  if (mats) {
    const beaconOn = vis.amberBeaconLeft;
    if (mats.L) mats.L.emissiveIntensity = beaconOn ? (phase === 0 ? C.amberOnIntensity : C.amberOffIntensity) : C.amberOffIntensity;
    if (mats.R) mats.R.emissiveIntensity = beaconOn ? (phase === 1 ? C.amberOnIntensity : C.amberOffIntensity) : C.amberOffIntensity;
  }
  if (!parts || typeof parts.getObjectByName !== 'function') return vis;
  const map = parts.userData && parts.userData.parts ? parts.userData.parts : {};
  for (const def of BULLI_UPGRADE_PARTS) {
    const node = map[def.id] || parts.getObjectByName(`bulli-upgrade-${def.id}`);
    if (node) node.visible = !!vis[def.id];
  }
  return vis;
}

/* Binnenschiff auf dem Stichkanal (x = canalX, Wasser 13 m breit):
   ruhige Fahrt mit ~2.4 m/s zwischen zMin und zMax noerdlich der
   B218-Brücke (z = 140), sanftes Abbremsen und Wenden an den Enden. */
export const CANAL_BARGE_CFG = {
  x: HESEPE_WORLD.canalX, zMin: -560, zMax: 92, cruise: 2.4,
  hullW: 5.6, hullL: 28, turnZone: 52
};
export function createCanalBarge() {
  return {
    x: CANAL_BARGE_CFG.x, z: -420, dir: 1, speed: 0, yaw: 0,
    turns: 0, lightOn: false, wake: 0
  };
}
export function canalBargeLightAt(hour) { return ruralLightOnAt(hour); }
export function stepCanalBarge(state, dt, hour) {
  const step = ruralClampDt(dt);
  const C = CANAL_BARGE_CFG;
  if (hour !== undefined) state.lightOn = ruralLightOnAt(hour);
  const distToEnd = state.dir > 0 ? C.zMax - state.z : state.z - C.zMin;
  const zone = Math.max(0, Math.min(1, distToEnd / C.turnZone));
  const ease = 0.22 + 0.78 * (zone * zone * (3 - 2 * zone));
  const target = C.cruise * ease;
  state.speed += (target - state.speed) * Math.min(1, step * 0.8);
  state.z += state.dir * state.speed * step;
  if (state.dir > 0 && state.z >= C.zMax) {
    state.z = C.zMax; state.dir = -1; state.turns++;
  } else if (state.dir < 0 && state.z <= C.zMin) {
    state.z = C.zMin; state.dir = 1; state.turns++;
  }
  state.yaw = ruralAngleLerp(state.yaw, state.dir > 0 ? 0 : Math.PI, Math.min(1, step * 2.2));
  state.x = C.x;
  state.wake = Math.max(0, Math.min(1, state.speed / C.cruise));
  return state;
}

/* Grafik-FX Pfeiler 5 & 8 (Web-Spiegel der PS2-Wasser-/Himmelspfeiler):
   Animierter Stichkanal-Wasserglanz: 8 flache Glanzstreifen exakt auf
   der Wasserflaeche (x = canalX = 460, y = waterY + 0,05, z-Band
   -540..+85), ruhige Drift 1,3 m/s + sanftes Flimmern. Tagsueber
   kuehles Silberblau, abends/nachts (hour >= 19 || hour < 6)
   warmgoldener Mond-Reflex. Dazu funkelnder Nachthimmel: 48 Sterne
   in y = 260..340 m Kuppelhoehe + 1 Mond-Halo, nur draussen, bei
   Nacht (hour >= 20 || hour < 5,5) und ohne Regen sichtbar.
   Alles userData.isDynamicEffect = true, 0 neue PointLights;
   unsichtbar = 0 GPU-Last (visible = false aufs ganze System). */
export const CANAL_WATER_SHIMMER_CFG = {
  count: 8, x: HESEPE_WORLD.canalX, waterY: 0.03, yOffset: 0.05,
  zMin: -540, zMax: 85, driftSpeed: 1.3,
  dayColor: 0xa8d4f0, nightColor: 0xffd98a,
  dayOpacity: 0.45, nightOpacity: 0.62
};
/* Die Stichkanal-Wasserbox ist 0,06 m hoch bei y = 0: Oberflaeche bei
   0,03 m, die Glanzstreifen liegen 0,05 m darueber (y = 0,08). */
export function canalShimmerYAt() {
  return CANAL_WATER_SHIMMER_CFG.waterY + CANAL_WATER_SHIMMER_CFG.yOffset;
}
export function canalShimmerColorAt(hour) {
  return ruralLightOnAt(hour)
    ? CANAL_WATER_SHIMMER_CFG.nightColor
    : CANAL_WATER_SHIMMER_CFG.dayColor;
}
function canalShimmerStateOf(target) {
  if (!target || typeof target !== 'object') return null;
  if (target.state && Array.isArray(target.state.slots)) return target.state;
  if (Array.isArray(target.slots)) return target;
  return null;
}
function syncCanalWaterShimmerMesh(shimmer) {
  const dummy = new THREE.Object3D();
  shimmer.state.slots.forEach((s, i) => {
    dummy.position.set(s.x, s.y, s.z);
    dummy.rotation.set(0, 0, 0);
    dummy.scale.set(
      s.w * s.flicker, 1,
      s.len * (0.9 + 0.15 * Math.sin(shimmer.state.time * 1.3 + s.phase))
    );
    dummy.updateMatrix();
    shimmer.mesh.setMatrixAt(i, dummy.matrix);
  });
  shimmer.mesh.instanceMatrix.needsUpdate = true;
}
export function createCanalWaterShimmer() {
  const C = CANAL_WATER_SHIMMER_CFG;
  const range = C.zMax - C.zMin;
  const slots = Array.from({ length: C.count }, (_, i) => ({
    i, x: C.x, y: canalShimmerYAt(),
    z: C.zMin + ((i + 0.5) * range) / C.count,
    w: 3.5 + fxJitter(i + 101) * 3.5,
    len: 6 + fxJitter(i + 211) * 8,
    phase: fxJitter(i + 307) * Math.PI * 2,
    flicker: 1
  }));
  const state = { slots, time: 0, color: C.dayColor, night: false, visible: true };
  const group = new THREE.Group();
  group.name = 'hesepe-canal-water-shimmer';
  group.userData.isDynamicEffect = true;
  const mat = new THREE.MeshBasicMaterial({
    color: C.dayColor, transparent: true, opacity: C.dayOpacity, depthWrite: false
  });
  const geo = new THREE.PlaneGeometry(1, 1);
  geo.rotateX(-Math.PI / 2);
  const mesh = new THREE.InstancedMesh(geo, mat, C.count);
  mesh.name = 'hesepe-canal-shimmer-strips';
  mesh.userData.isDynamicEffect = true;
  mesh.frustumCulled = false;
  mesh.castShadow = false;
  mesh.receiveShadow = false;
  mesh.visible = false;
  group.add(mesh);
  const shimmer = { group, mesh, mat, material: mat, slots, state, count: C.count };
  syncCanalWaterShimmerMesh(shimmer);
  return shimmer;
}
/* Reine Drift-/Flimmer-Simulation (dt via fxStepSec geschuetzt:
   dt = 0 / NaN = Stillstand, Innenraum pausiert komplett). Wird das
   Gesamtobjekt aus createCanalWaterShimmer uebergeben, werden Mesh,
   Farbe und Sichtbarkeit gleich mit synchronisiert; ein reiner
   Zustand ({ slots }) laeuft ohne THREE aus. */
export function stepCanalWaterShimmer(target, dt, env) {
  const C = CANAL_WATER_SHIMMER_CFG;
  const e = env || {};
  let bundle = target && target.mesh && target.mat ? target : null;
  let state = canalShimmerStateOf(target);
  if (!state) {
    const fresh = createCanalWaterShimmer();
    bundle = fresh;
    state = fresh.state;
  }
  const stepSec = fxStepSec(dt);
  const interior = !!e.interior;
  if (!interior) {
    state.time = (Number(state.time) || 0) + stepSec;
    const range = C.zMax - C.zMin;
    for (const s of state.slots) {
      s.x = C.x;
      s.y = canalShimmerYAt();
      const z = (Number(s.z) || C.zMin) + C.driftSpeed * stepSec;
      s.z = C.zMin + (((z - C.zMin) % range) + range) % range;
      s.flicker = 0.82 + 0.28 * Math.sin(state.time * 1.9 + s.phase);
    }
  } else {
    for (const s of state.slots) { s.x = C.x; s.y = canalShimmerYAt(); }
  }
  state.night = ruralLightOnAt(e.hour);
  state.color = canalShimmerColorAt(e.hour);
  state.visible = !interior;
  if (bundle) {
    bundle.mesh.visible = state.visible;
    if (bundle.group) bundle.group.visible = state.visible;
    bundle.mat.color.setHex(state.color);
    bundle.mat.opacity = state.night ? C.nightOpacity : C.dayOpacity;
    if (state.visible) syncCanalWaterShimmerMesh(bundle);
  }
  return {
    visible: state.visible, active: state.visible, night: state.night,
    color: state.color, count: state.slots.length, time: state.time,
    slots: state.slots, strips: state.slots, shimmer: bundle || target
  };
}

export const NIGHT_STARFIELD_CFG = {
  count: 48, nightStartHour: 20, nightEndHour: 5.5,
  minY: 260, maxY: 340, distMin: 430, distMax: 680,
  starSizeMin: 1.1, starSizeMax: 2.9,
  haloOffset: { x: -340, y: 302, z: -500 }, haloRadius: 24,
  haloColor: 0xfff2c8, starColors: [0xffffff, 0xdfeaff, 0xfff3d6]
};
export function nightStarsVisible(hour, interior, raining) {
  if (interior || raining) return false;
  const n = Number(hour);
  if (!Number.isFinite(n)) return false;
  const h = ((n % 24) + 24) % 24;
  return h >= NIGHT_STARFIELD_CFG.nightStartHour || h < NIGHT_STARFIELD_CFG.nightEndHour;
}
function nightStarfieldStateOf(target) {
  if (!target || typeof target !== 'object') return null;
  if (target.state && Array.isArray(target.state.stars)) return target.state;
  if (Array.isArray(target.stars)) return target;
  return null;
}
function syncNightStarfieldMesh(field) {
  const dummy = new THREE.Object3D();
  field.state.stars.forEach((s, i) => {
    dummy.position.set(s.x, s.y, s.z);
    dummy.rotation.set(0, 0, 0);
    dummy.scale.setScalar(Math.max(0.05, s.scale));
    dummy.updateMatrix();
    field.starMesh.setMatrixAt(i, dummy.matrix);
  });
  field.starMesh.instanceMatrix.needsUpdate = true;
  const h = field.state.halo;
  field.haloMesh.position.set(h.x, h.y, h.z);
  field.haloMesh.lookAt(
    h.x - NIGHT_STARFIELD_CFG.haloOffset.x, h.y,
    h.z - NIGHT_STARFIELD_CFG.haloOffset.z
  );
}
export function createNightStarfield() {
  const C = NIGHT_STARFIELD_CFG;
  const stars = Array.from({ length: C.count }, (_, i) => {
    const az = i * 2.399963 + (fxJitter(i + 401) - 0.5) * 0.6;
    const dist = C.distMin + fxJitter(i + 503) * (C.distMax - C.distMin);
    const phase = fxJitter(i + 809) * Math.PI * 2;
    const size = C.starSizeMin + fxJitter(i + 701) * (C.starSizeMax - C.starSizeMin);
    return {
      i, dx: Math.cos(az) * dist, dz: Math.sin(az) * dist,
      alt: C.minY + 2 + fxJitter(i + 607) * (C.maxY - C.minY - 4),
      size, phase, freq: 0.7 + fxJitter(i + 907) * 1.7,
      tint: C.starColors[i % C.starColors.length],
      x: 0, y: 0, z: 0, twinkle: 1, scale: size
    };
  });
  for (const s of stars) {
    s.x = s.dx; s.y = s.alt; s.z = s.dz;
    s.twinkle = 0.72 + 0.38 * Math.sin(s.phase);
    s.scale = s.size * Math.max(0.35, s.twinkle);
  }
  const state = {
    stars, time: 0, elapsed: 0, visible: false,
    halo: { x: C.haloOffset.x, y: C.haloOffset.y, z: C.haloOffset.z },
    haloVisible: false
  };
  const group = new THREE.Group();
  group.name = 'hesepe-night-starfield';
  group.userData.isDynamicEffect = true;
  const mat = new THREE.MeshBasicMaterial({
    color: 0xffffff, fog: false, transparent: true, opacity: 0.95, depthWrite: false
  });
  const starMesh = new THREE.InstancedMesh(new THREE.SphereGeometry(1, 6, 5), mat, C.count);
  starMesh.name = 'hesepe-night-stars';
  starMesh.userData.isDynamicEffect = true;
  starMesh.frustumCulled = false;
  starMesh.castShadow = false;
  starMesh.receiveShadow = false;
  starMesh.visible = false;
  const col = new THREE.Color();
  stars.forEach((s, i) => starMesh.setColorAt(i, col.setHex(s.tint)));
  if (starMesh.instanceColor) starMesh.instanceColor.needsUpdate = true;
  const haloMat = new THREE.MeshBasicMaterial({
    color: C.haloColor, fog: false, transparent: true, opacity: 0.22,
    depthWrite: false, side: THREE.DoubleSide
  });
  const haloMesh = new THREE.Mesh(new THREE.CircleGeometry(C.haloRadius, 28), haloMat);
  haloMesh.name = 'hesepe-moon-halo';
  haloMesh.userData.isDynamicEffect = true;
  haloMesh.frustumCulled = false;
  haloMesh.castShadow = false;
  haloMesh.receiveShadow = false;
  haloMesh.visible = false;
  group.add(starMesh);
  group.add(haloMesh);
  const field = {
    group, starMesh, mesh: starMesh, mat, material: mat,
    haloMesh, haloMat, stars, state, count: C.count
  };
  syncNightStarfieldMesh(field);
  return field;
}
/* Funkeln deterministisch ueber elapsed (env.elapsed, sonst die
   akkumulierte Zeit): twinkle = 0,72 + 0,38 * sin(elapsed * freq +
   phase). Die Sterne haengen an der Kuppel um (focusX, focusZ) wie
   der Himmelsdom in tick(); draussen/nachts/trocken sichtbar, sonst
   visible = false. Wird das Gesamtobjekt aus createNightStarfield
   uebergeben, werden Meshes und Halo gleich mit synchronisiert. */
export function stepNightStarfield(target, dt, env) {
  const C = NIGHT_STARFIELD_CFG;
  const e = env || {};
  let bundle = target && target.starMesh ? target : null;
  let state = nightStarfieldStateOf(target);
  if (!state) {
    const fresh = createNightStarfield();
    bundle = fresh;
    state = fresh.state;
  }
  state.time = (Number(state.time) || 0) + fxStepSec(dt);
  const rawElapsed = Number(e.elapsed);
  const elapsed = e.elapsed !== undefined && Number.isFinite(rawElapsed)
    ? rawElapsed
    : state.time;
  state.elapsed = elapsed;
  const fx = Number(e.focusX) || 0;
  const fz = Number(e.focusZ) || 0;
  for (const s of state.stars) {
    s.twinkle = 0.72 + 0.38 * Math.sin(elapsed * s.freq + s.phase);
    s.scale = s.size * Math.max(0.35, s.twinkle);
    s.x = fx + s.dx;
    s.y = s.alt;
    s.z = fz + s.dz;
  }
  state.halo = { x: fx + C.haloOffset.x, y: C.haloOffset.y, z: fz + C.haloOffset.z };
  state.visible = nightStarsVisible(e.hour, e.interior, e.raining);
  state.haloVisible = state.visible;
  if (bundle) {
    bundle.starMesh.visible = state.visible;
    bundle.haloMesh.visible = state.visible;
    if (bundle.group) bundle.group.visible = state.visible;
    if (state.visible) {
      syncNightStarfieldMesh(bundle);
    } else {
      bundle.haloMesh.position.set(state.halo.x, state.halo.y, state.halo.z);
    }
  }
  return {
    visible: state.visible, active: state.visible, count: state.stars.length,
    stars: state.stars, positions: state.stars,
    halo: state.halo, haloVisible: state.haloVisible,
    elapsed, time: state.time, field: bundle || target
  };
}

/* Niedersachsen-Traktor auf geschlossener Feldschleife im Norden:
   Rechteck (-30,-244)-(120,-244)-(120,-214)-(-30,-214) mit Catmull-Rom-
   Rundung (Kanten woelben ~5 m aus), abseits B68, LAB-Zaun, Haeusern
   und Heckenbaeumen, exakt auf groundHeightAt. */
export const FARM_TRACTOR_LOOP = [
  { x: -30, z: -244 }, { x: 120, z: -244 }, { x: 120, z: -214 }, { x: -30, z: -214 }
];
export const FARM_TRACTOR_CFG = { speed: 4.2 };
let farmTractorPathCache = null;
function farmTractorPath() {
  if (farmTractorPathCache) return farmTractorPathCache;
  const pts = FARM_TRACTOR_LOOP;
  const n = pts.length;
  const dense = [];
  const per = 24;
  for (let i = 0; i < n; i++) {
    const p0 = pts[(i - 1 + n) % n];
    const p1 = pts[i];
    const p2 = pts[(i + 1) % n];
    const p3 = pts[(i + 2) % n];
    for (let j = 0; j < per; j++) {
      const t = j / per;
      const t2 = t * t;
      const t3 = t2 * t;
      dense.push({
        x: 0.5 * (2 * p1.x + (-p0.x + p2.x) * t + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * t2 + (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * t3),
        z: 0.5 * (2 * p1.z + (-p0.z + p2.z) * t + (2 * p0.z - 5 * p1.z + 4 * p2.z - p3.z) * t2 + (-p0.z + 3 * p1.z - 3 * p2.z + p3.z) * t3)
      });
    }
  }
  const cum = [0];
  for (let i = 0; i < dense.length; i++) {
    const a = dense[i];
    const b = dense[(i + 1) % dense.length];
    cum.push(cum[i] + Math.hypot(b.x - a.x, b.z - a.z));
  }
  farmTractorPathCache = { pts: dense, cum, total: cum[cum.length - 1] };
  return farmTractorPathCache;
}
export function farmTractorLoopLength() {
  return Math.round(farmTractorPath().total * 100) / 100;
}
export function farmTractorPosAt(s) {
  const path = farmTractorPath();
  const total = path.total;
  let d = Number(s) || 0;
  d = ((d % total) + total) % total;
  let i = 0;
  while (i < path.cum.length - 2 && path.cum[i + 1] <= d) i++;
  const a = path.pts[i % path.pts.length];
  const b = path.pts[(i + 1) % path.pts.length];
  const segLen = Math.max(0.001, path.cum[i + 1] - path.cum[i]);
  const t = Math.max(0, Math.min(1, (d - path.cum[i]) / segLen));
  return {
    x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t,
    yaw: Math.atan2(b.x - a.x, b.z - a.z), total
  };
}
export function createFarmTractor() {
  const p = farmTractorPosAt(0);
  return {
    s: 0, x: p.x, z: p.z, yaw: p.yaw, y: groundHeightAt(p.x, p.z),
    wheelSpin: 0, lightOn: false
  };
}
export function farmTractorLightAt(hour) { return ruralLightOnAt(hour); }
export function stepFarmTractor(state, dt, hour) {
  const step = ruralClampDt(dt);
  if (hour !== undefined) state.lightOn = ruralLightOnAt(hour);
  const path = farmTractorPath();
  state.s = (((Number(state.s) || 0) + FARM_TRACTOR_CFG.speed * step) % path.total + path.total) % path.total;
  const p = farmTractorPosAt(state.s);
  state.x = p.x;
  state.z = p.z;
  state.yaw = ruralAngleLerp(state.yaw, p.yaw, Math.min(1, step * 3.5));
  state.y = groundHeightAt(p.x, p.z);
  state.wheelSpin = (state.wheelSpin || 0) + FARM_TRACTOR_CFG.speed * step / 0.55;
  return state;
}

/* Sechs kreisende Stoerche ueber Hesepe-Ackerfluren und Stichkanal:
   weite Ellipse (x 60..570 kreuzt den Kanal bei 460), 26..38 m hoch,
   leichter Fluegelschlag. Die Ellipsenmitte kreuzt Kanal und Felder. */
export const STORK_FLOCK_CFG = {
  count: 6, cx: 315, cz: -95, rx: 255, rz: 148, omega: 0.055, minY: 26, maxY: 38
};
export function createBirdFlock() {
  const C = STORK_FLOCK_CFG;
  const birds = [];
  for (let i = 0; i < C.count; i++) {
    birds.push({
      phase: i * 0.42, rScale: 0.9 + i * 0.035, hBase: 29.5 + (i % 3) * 2.2,
      flapPhase: i * 1.7, flapFreq: 3.4 + (i % 3) * 0.5,
      x: C.cx, y: 30, z: C.cz, heading: 0, flap: 0
    });
  }
  const state = { birds, elapsed: 0 };
  stepBirdFlock(state, 0);
  return state;
}
export function stepBirdFlock(state, dt) {
  const step = ruralClampDt(dt);
  const C = STORK_FLOCK_CFG;
  state.elapsed = (Number(state.elapsed) || 0) + step;
  const t = state.elapsed;
  for (const b of state.birds || []) {
    const a = b.phase + t * C.omega;
    const rx = C.rx * b.rScale;
    const rz = C.rz * b.rScale;
    b.x = C.cx + Math.cos(a) * rx;
    b.z = C.cz + Math.sin(a) * rz;
    b.y = b.hBase + Math.sin(t * 0.55 + b.phase * 3) * 1.7;
    b.heading = Math.atan2(-Math.sin(a) * rx, Math.cos(a) * rz);
    b.flapPhase += step * b.flapFreq;
    b.flap = Math.sin(b.flapPhase) * 0.8;
  }
  return state;
}

/* ---- Lebendige Welt: Wolken, deutsche Schilder, Bahnuebergang,
   Laternen-Gluehen und GPS-Wegpunkt. Alle Funktionen rein und ohne
   DOM pruefbar; die 3D-Bauten unten nutzen InstancedMesh. ---- */

/* Ziehende Wolken: 14 weiche Cluster bei 115..160 m, langsamer Wind
   von West nach Ost, Wrap am Weltrand. Abendrot golden/rosa, nachts
   dunkel (Farbe folgt dayElev, sonst der Uhrzeit). */
export const CLOUD_CFG = { count: 14, minY: 115, maxY: 160, wind: 2.4, wrapX: 730 };
export function cloudsInit(seed = 555777) {
  const rnd = mulberry32(seed);
  const clusters = [];
  for (let i = 0; i < CLOUD_CFG.count; i++) {
    const puffs = [];
    for (let p = 0; p < 3; p++) {
      puffs.push({
        ox: Math.round(((rnd() - 0.5) * 26) * 10) / 10,
        oy: Math.round(((rnd() - 0.5) * 3) * 10) / 10,
        oz: Math.round(((rnd() - 0.5) * 12) * 10) / 10,
        sx: Math.round((16 + rnd() * 18) * 10) / 10,
        sy: Math.round((3.2 + rnd() * 1.8) * 10) / 10,
        sz: Math.round((9 + rnd() * 8) * 10) / 10
      });
    }
    clusters.push({
      x: Math.round((-680 + rnd() * 1360) * 10) / 10,
      z: Math.round((-680 + rnd() * 1360) * 10) / 10,
      y: Math.round((CLOUD_CFG.minY + rnd() * (CLOUD_CFG.maxY - CLOUD_CFG.minY)) * 10) / 10,
      speed: Math.round(CLOUD_CFG.wind * (0.7 + rnd() * 0.6) * 100) / 100,
      puffs
    });
  }
  return clusters;
}
export function cloudsStep(clusters, dt) {
  const step = Math.max(0, Number(dt) || 0);
  const span = CLOUD_CFG.wrapX * 2;
  for (const c of clusters || []) {
    c.x += c.speed * step;
    if (c.x > CLOUD_CFG.wrapX) c.x -= span;
    if (c.x < -CLOUD_CFG.wrapX) c.x += span;
  }
  return clusters;
}
const CLOUD_DAY = new THREE.Color(0xffffff);
const CLOUD_DUSK = new THREE.Color(0xffc39a);
const CLOUD_NIGHT = new THREE.Color(0x323b52);
export function cloudColorAt(dayElev, hour) {
  let elev = Number(dayElev);
  if (!Number.isFinite(elev)) {
    const h = Number(hour);
    elev = Number.isFinite(h) ? Math.sin((((h - 6) % 24) + 24) % 24 / 24 * Math.PI * 2) : 1;
  }
  const t = new THREE.Color();
  if (elev >= 0.32) {
    t.lerpColors(CLOUD_DUSK, CLOUD_DAY, Math.max(0, Math.min(1, (elev - 0.32) / 0.45)));
  } else if (elev >= -0.06) {
    t.lerpColors(CLOUD_DUSK, CLOUD_DAY, Math.max(0, Math.min(1, (elev + 0.06) / 0.38)) * 0.55);
  } else {
    t.lerpColors(CLOUD_NIGHT, CLOUD_DUSK, Math.max(0, Math.min(1, (elev + 0.38) / 0.32)));
  }
  return t.getHex();
}

/* Echte deutsche Beschilderung: gelbe Ortsschilder an den Zufahrten,
   gelbe B68/B218-Wegweiser an der Anschlussstelle und gruene
   H-Haltestellenschilder an vier Haltestellen. */
export const HESEPE_TOWN_SIGNS = [
  { id: 'west', text: 'HESEPE', sub: 'Stadt Bramsche', x: -78, z: 37.5, ry: -Math.PI / 2 },
  { id: 'ost', text: 'HESEPE', sub: 'Stadt Bramsche', x: 196, z: 26.5, ry: Math.PI / 2 }
];
export const HESEPE_DIRECTION_SIGNS = [
  { text: 'B68 Bramsche', x: 171, z: 104, ry: 0 },
  { text: 'B68 Osnabrück', x: 189, z: 176, ry: Math.PI },
  { text: 'B218 Fürstenau', x: 104, z: 129, ry: -Math.PI / 2 },
  { text: 'B218 Hesepe', x: 262, z: 151, ry: Math.PI / 2 }
];
export const HESEPE_BUS_STOPS = [
  { id: 'lab', label: 'HESEPE LAB', x: 10, z: 21, ry: -Math.PI / 2 },
  { id: 'bahnhof', label: 'BAHNHOF HESEPE', x: 341, z: 44, ry: Math.PI / 2 },
  { id: 'kirche', label: 'KIRCHE HESEPE', x: 244, z: 52, ry: -Math.PI / 2 },
  { id: 'schule', label: 'GRUNDSCHULE', x: 298, z: 122, ry: Math.PI / 2 }
];

/* Blinkender Bahnuebergang an der Bahnhofstrasse (x=360, z=32):
   Andreaskreuze blinken im Wechsel, sobald der RB18 sich dem
   Bahnhof Hesepe naehert, und bleiben im Halt an. */
export const CROSSING_CFG = {
  x: HESEPE_WORLD.railX, roadZ: 32, stopZ: TRAIN_CFG.stopZ,
  triggerDist: 320, clearAfter: 130
};
export const CROSSING_LAMP_ON = 0xff2a1a;
export const CROSSING_LAMP_OFF = 0x47120e;
export function crossingActiveAt(trainZ, mode) {
  const z = Number(trainZ);
  if (!Number.isFinite(z)) return false;
  if (mode === 'dwell') return true;
  return z >= CROSSING_CFG.stopZ - CROSSING_CFG.triggerDist
    && z <= CROSSING_CFG.stopZ + CROSSING_CFG.clearAfter;
}
export function crossingBlinkAt(elapsed) {
  return Math.floor(Math.max(0, Number(elapsed) || 0) * 1.5) % 2;
}
export function crossingLampColorsAt(trainZ, mode, elapsed) {
  const active = crossingActiveAt(trainZ, mode);
  const phase = active ? crossingBlinkAt(elapsed) : 0;
  return {
    active, phase,
    lampA: active ? (phase === 0 ? CROSSING_LAMP_ON : CROSSING_LAMP_OFF) : CROSSING_LAMP_OFF,
    lampB: active ? (phase === 1 ? CROSSING_LAMP_ON : CROSSING_LAMP_OFF) : CROSSING_LAMP_OFF
  };
}

/* ---- Animierte Bahnuebergang-Schranken & Kirchturm-Uhr ----
   2 rot-weiss gestreifte Schrankenbaeume am bestehenden Blinkuebergang
   Bahnhofstrasse x RB18-Gleis (360, 32), ergaenzend zu den bestehenden
   Andreaskreuzen/Wechselblinkern (die bleiben unveraendert): ein Baum
   auf der Suedseite westlich der Gleise, einer auf der Nordseite
   oestlich der Gleise, beide abseits der Fahrbahnmitte am Fahrbahnrand
   verankert. Zielwinkel aus der echten Distanz zum RB18-Zug entlang
   des Gleises (x = railX = 360 in beiden Faellen, Distanz daher
   |trainZ - roadZ|): <= 95 m -> 0 rad (waagerecht, geschlossen),
   > 95 m -> 80 Grad (hochgeklappt, offen). Nicht-finite trainZ-Werte
   gelten wie bei crossingActiveAt als "nicht aktiv" (offen).
   St.-Martin-Kirchturm (250, 58; Turmmitte z -14,5, Turm 4,6 x 4,6 m,
   bestehendes rundes West-Zifferblatt bei y = 21): helles
   quadratisches Zifferblatt mit dunklem Rahmen auf West- und
   Ostseite, nachts (ab 19:00 / vor 06:00, ruralLightOnAt) warm
   beleuchtet nur ueber emissiveIntensity. Stunden- und
   Minutenzeiger folgen exakt der Spieluhrzeit hour (0..24):
   minAngle = -(hour % 1) * 2*PI,
   hourAngle = -((hour % 12) / 12) * 2*PI.
   Alle Gruppen tragen userData.isDynamicEffect = true (statisches
   Welt-Mesh-Budget unveraendert), 0 neue PointLights. */
export const CROSSING_BARRIER_CFG = {
  closeDistM: 95,
  openAngleRad: 80 * Math.PI / 180,
  openAngleDeg: 80,
  closedAngleRad: 0,
  lowerRateRadPerSec: 0.55,
  raiseRateRadPerSec: 0.45,
  pivotHeightM: 1.15,
  armLengthM: 4.8,
  armSegments: 6,
  stripeRed: 0xd92323,
  stripeWhite: 0xf5f2e8,
  postColor: 0x8a8d90,
  housingColor: 0x35383b,
  counterColor: 0x4a4d50,
  tipLightColor: 0xff2a1a,
  tipLightOpenIntensity: 0.3,
  tipLightClosedIntensity: 2.4,
  /* Sued: Posten westlich der Gleise am Suedrand (z = 38,2, Fahrbahn
     28..36), Arm zeigt nach Norden (-Z) ueber die Suedspur; Drehung
     um +X hebt die Armspitze. Nord: Posten oestlich der Gleise am
     Nordrand (z = 25,8), Arm zeigt nach Sueden (+Z); Drehung um -X
     hebt die Armspitze. */
  barriers: [
    { id: 'sued', label: 'Suedseite', x: CROSSING_CFG.x - 11.5, z: CROSSING_CFG.roadZ + 6.2, armDirZ: -1, rotationSign: 1 },
    { id: 'nord', label: 'Nordseite', x: CROSSING_CFG.x + 11.5, z: CROSSING_CFG.roadZ - 6.2, armDirZ: 1, rotationSign: -1 }
  ]
};
export const CHURCH_CLOCK_CFG = {
  towerX: HESEPE_WORLD.churchX,
  towerZ: HESEPE_WORLD.churchZ,
  towerCenterOffsetZ: -14.5,
  towerHalfM: 2.3,
  dialCenterY: 21,
  dialSizeM: 3.0,
  frameSizeM: 3.45,
  frameColor: 0x35302a,
  dialColor: 0xf7ecd2,
  dialEmissive: 0xffc978,
  handColor: 0x26221c,
  capColor: 0x35302a,
  dayEmissiveIntensity: 0.18,
  nightEmissiveIntensity: 1.6,
  hourHandLengthM: 0.95,
  minuteHandLengthM: 1.35,
  hourHandWidthM: 0.16,
  minuteHandWidthM: 0.11,
  markerRadiusM: 1.28,
  /* Westseite wie das bestehende Zifferblatt (ry -PI/2), Ostseite
     gespiegelt (ry +PI/2); Zeiger drehen in beiden Faellen lokal um
     die Z-Achse und laufen vom jeweiligen Betrachter aus im
     Uhrzeigersinn. */
  faces: [
    { id: 'west', ry: -Math.PI / 2 },
    { id: 'ost', ry: Math.PI / 2 }
  ]
};
function barrierTrainZValue(trainZ) {
  const raw = (trainZ && typeof trainZ === 'object')
    ? (trainZ.z !== undefined ? trainZ.z : trainZ.trainZ)
    : trainZ;
  if (raw === null || raw === undefined || raw === '') return NaN;
  const z = Number(raw);
  return Number.isFinite(z) ? z : NaN;
}
export function crossingBarrierDistanceM(trainZ, crossingZ = CROSSING_CFG.roadZ) {
  const z = barrierTrainZValue(trainZ);
  if (!Number.isFinite(z)) return Infinity;
  const cz = Number(crossingZ);
  const refZ = Number.isFinite(cz) ? cz : CROSSING_CFG.roadZ;
  return Math.abs(z - refZ);
}
export function crossingBarrierTargetAngle(trainZ, crossingZ = CROSSING_CFG.roadZ) {
  const dist = crossingBarrierDistanceM(trainZ, crossingZ);
  return dist <= CROSSING_BARRIER_CFG.closeDistM
    ? CROSSING_BARRIER_CFG.closedAngleRad
    : CROSSING_BARRIER_CFG.openAngleRad;
}
export function stepCrossingBarrierAngle(currentAngle, targetAngle, dt) {
  const open = CROSSING_BARRIER_CFG.openAngleRad;
  const closed = CROSSING_BARRIER_CFG.closedAngleRad;
  const clampAngle = (v, fallback) => {
    const n = Number(v);
    return Number.isFinite(n) ? Math.max(closed, Math.min(open, n)) : fallback;
  };
  const cur = clampAngle(currentAngle, open);
  const tgt = clampAngle(targetAngle, open);
  const d = Number(dt);
  const stepDt = Number.isFinite(d) ? Math.max(0, d) : 0;
  if (stepDt <= 0 || cur === tgt) return cur;
  const rate = tgt < cur ? CROSSING_BARRIER_CFG.lowerRateRadPerSec : CROSSING_BARRIER_CFG.raiseRateRadPerSec;
  const maxMove = rate * stepDt;
  const next = tgt < cur ? Math.max(tgt, cur - maxMove) : Math.min(tgt, cur + maxMove);
  return Math.max(closed, Math.min(open, next));
}
export function clockHandAnglesForHour(hour) {
  const hRaw = Number(hour);
  const h = Number.isFinite(hRaw) ? ((hRaw % 24) + 24) % 24 : 0;
  const minuteAngle = -(h % 1) * 2 * Math.PI;
  const hourAngle = -((h % 12) / 12) * 2 * Math.PI;
  return {
    hour: h,
    hourAngle,
    minuteAngle,
    minAngle: minuteAngle,
    hourHandAngle: hourAngle,
    minuteHandAngle: minuteAngle
  };
}
export function clockDialEmissiveAt(hour) {
  return ruralLightOnAt(hour) ? CHURCH_CLOCK_CFG.nightEmissiveIntensity : CHURCH_CLOCK_CFG.dayEmissiveIntensity;
}

/* Baut Schrankenbaeume und Kirchturm-Uhren als EINEN dynamischen
   Baum `hesepe-crossing-barriers-clock` (isDynamicEffect auf jeder
   Gruppe und jedem Mesh, 0 neue PointLights). Rueckgabe ist ein
   Handle { group, barriers, clocks, barrierAngle }; die Eintraege
   haengen zusaetzlich in group.userData.crossingBarriers /
   .churchClocks. Jeder Schrankenbaum traegt einen Drehpunkt
   (pivot) auf 1,15 m Hoehe mit 6 rot-weissen Armsegmenten,
   Gegengewicht und roter Armspitzen-Leuchte (nur emissive). Jede
   Uhrseite traegt Rahmen, Zifferblatt, 12 Stundenmarken und
   drehbare Zeiger-Pivots (hourPivot/minutePivot, lokal um Z). */
export function createCrossingBarriersAndClock(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const B = CROSSING_BARRIER_CFG;
  const C = CHURCH_CLOCK_CFG;
  const root = new THREE.Group();
  root.name = 'hesepe-crossing-barriers-clock';
  root.userData.isDynamicEffect = true;
  const postMat = stdMat(B.postColor, 0.55, 0.4);
  const housingMat = stdMat(B.housingColor, 0.6, 0.3);
  const counterMat = stdMat(B.counterColor, 0.65, 0.3);
  const redMat = stdMat(B.stripeRed, 0.55, 0.05);
  const whiteMat = stdMat(B.stripeWhite, 0.55, 0.05);
  const barriers = [];
  for (const def of B.barriers) {
    const gyRaw = Number(hAt(def.x, def.z));
    const groundY = Number.isFinite(gyRaw) ? gyRaw : 0;
    const base = new THREE.Group();
    base.name = 'hesepe-crossing-barrier-' + def.id;
    base.position.set(def.x, groundY, def.z);
    base.userData = {
      isDynamicEffect: true, isCrossingBarrier: true, barrierId: def.id,
      label: def.label, x: def.x, z: def.z, groundY,
      armDirZ: def.armDirZ, rotationSign: def.rotationSign
    };
    root.add(base);
    boxMesh(base, 0.72, 0.3, 0.72, HM.concreteDark, 0, 0.15, 0);
    boxMesh(base, 0.36, B.pivotHeightM - 0.3, 0.36, postMat, 0, 0.3 + (B.pivotHeightM - 0.3) / 2, 0);
    boxMesh(base, 0.58, 0.52, 0.58, housingMat, 0, B.pivotHeightM, 0);
    const pivot = new THREE.Group();
    pivot.name = 'hesepe-crossing-barrier-' + def.id + '-pivot';
    pivot.position.set(0, B.pivotHeightM, 0);
    pivot.rotation.x = def.rotationSign * B.openAngleRad;
    pivot.userData = {
      isDynamicEffect: true, isCrossingBarrierPivot: true, barrierId: def.id,
      armDirZ: def.armDirZ, rotationSign: def.rotationSign,
      angleRad: B.openAngleRad
    };
    base.add(pivot);
    const segLen = B.armLengthM / B.armSegments;
    for (let i = 0; i < B.armSegments; i++) {
      const seg = boxMesh(
        pivot, 0.16, 0.3, segLen, i % 2 === 0 ? redMat : whiteMat,
        0, 0, def.armDirZ * segLen * (i + 0.5)
      );
      seg.name = 'hesepe-crossing-barrier-' + def.id + '-arm-' + i;
    }
    boxMesh(pivot, 0.3, 0.42, 0.7, counterMat, 0, -0.08, -def.armDirZ * 0.55);
    const tipMat = new THREE.MeshStandardMaterial({
      color: B.tipLightColor, roughness: 0.4, metalness: 0,
      emissive: B.tipLightColor, emissiveIntensity: B.tipLightOpenIntensity
    });
    const tip = new THREE.Mesh(new THREE.SphereGeometry(0.12, 10, 8), tipMat);
    tip.name = 'hesepe-crossing-barrier-' + def.id + '-tip-light';
    tip.position.set(0, 0.22, def.armDirZ * (B.armLengthM + 0.04));
    pivot.add(tip);
    barriers.push({
      id: def.id, label: def.label, x: def.x, z: def.z, groundY,
      armDirZ: def.armDirZ, rotationSign: def.rotationSign,
      base, pivot, tipMat
    });
  }
  const clocks = [];
  const towerCenterZ = C.towerZ + C.towerCenterOffsetZ;
  for (const face of C.faces) {
    const faceSign = face.id === 'west' ? -1 : 1;
    const faceX = C.towerX + faceSign * C.towerHalfM;
    const frameMat = stdMat(C.frameColor, 0.7, 0.1);
    const dialMat = new THREE.MeshStandardMaterial({
      color: C.dialColor, roughness: 0.85, metalness: 0,
      emissive: C.dialEmissive, emissiveIntensity: C.dayEmissiveIntensity
    });
    const handMat = stdMat(C.handColor, 0.55, 0.2);
    const faceGroup = new THREE.Group();
    faceGroup.name = 'hesepe-church-clock-' + face.id;
    faceGroup.position.set(faceX, C.dialCenterY, towerCenterZ);
    faceGroup.rotation.y = face.ry;
    faceGroup.userData = {
      isDynamicEffect: true, isChurchClock: true, clockId: face.id,
      face: face.id, x: faceX, y: C.dialCenterY, z: towerCenterZ,
      towerX: C.towerX, towerCenterZ
    };
    root.add(faceGroup);
    boxMesh(faceGroup, C.frameSizeM, C.frameSizeM, 0.14, frameMat, 0, 0, 0.07);
    const dial = boxMesh(faceGroup, C.dialSizeM, C.dialSizeM, 0.06, dialMat, 0, 0, 0.17);
    dial.name = 'hesepe-church-clock-' + face.id + '-dial';
    const markerMat = stdMat(C.handColor, 0.6, 0.1);
    for (let i = 0; i < 12; i++) {
      const a = i * Math.PI / 6;
      const marker = boxMesh(
        faceGroup, 0.07, i % 3 === 0 ? 0.3 : 0.2, 0.03, markerMat,
        Math.sin(a) * C.markerRadiusM, Math.cos(a) * C.markerRadiusM, 0.215
      );
      marker.rotation.z = -a;
      marker.name = 'hesepe-church-clock-' + face.id + '-marker-' + i;
    }
    const mkHand = (kind, len, w, z) => {
      const hp = new THREE.Group();
      hp.name = 'hesepe-church-clock-' + face.id + '-' + kind + '-pivot';
      hp.position.set(0, 0, z);
      hp.userData = {
        isDynamicEffect: true, isClockHand: true, clockId: face.id,
        hand: kind, handLengthM: len
      };
      const hand = boxMesh(hp, w, len, 0.04, handMat, 0, len / 2 - 0.14, 0);
      hand.name = 'hesepe-church-clock-' + face.id + '-' + kind;
      faceGroup.add(hp);
      return hp;
    };
    const hourPivot = mkHand('hour', C.hourHandLengthM, C.hourHandWidthM, 0.24);
    const minutePivot = mkHand('minute', C.minuteHandLengthM, C.minuteHandWidthM, 0.28);
    const cap = new THREE.Mesh(new THREE.SphereGeometry(0.11, 10, 8), stdMat(C.capColor, 0.5, 0.3));
    cap.name = 'hesepe-church-clock-' + face.id + '-cap';
    cap.position.set(0, 0, 0.3);
    faceGroup.add(cap);
    clocks.push({ id: face.id, faceGroup, hourPivot, minutePivot, dialMat, x: faceX, z: towerCenterZ });
  }
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  root.userData.crossingBarriers = barriers;
  root.userData.churchClocks = clocks;
  root.userData.barrierCount = barriers.length;
  root.userData.clockCount = clocks.length;
  root.userData.barrierAngleRad = B.openAngleRad;
  const fx = {
    group: root,
    barriers,
    clocks,
    barrierAngle: B.openAngleRad,
    clockAngles: clockHandAnglesForHour(12)
  };
  return fx;
}

/* Tick fuer Schrankenbaeume und Kirchturm-Uhr: env = { trainZ, hour }
   (trainZ darf auch als Zahl oder { z }-Objekt kommen; hour ist die
   Spieluhrzeit 0..24, NaN-sicher). Der Schrankenwinkel laeuft mit
   stepCrossingBarrierAngle sanft auf das Distanzziel (<= 95 m zu,
   sonst offen), beide Pivots bekommen rotation.x = Vorzeichen *
   Winkel, die Armspitzen-Leuchten sind bei nicht ganz offenem Arm
   hell. Beide Uhrzeiger folgen clockHandAnglesForHour(hour) lokal
   um die Z-Achse, das Zifferblatt-Emissive folgt
   clockDialEmissiveAt(hour). fx darf das Handle aus
   createCrossingBarriersAndClock oder die Gruppe selbst sein.
   Rueckgabe: Snapshot { barrierAngle, targetAngle, distanceM,
   clockAngles, dialEmissiveIntensity }. */
export function updateCrossingBarriersAndClock(fx, dt, env = {}) {
  const e = (env && typeof env === 'object') ? env : {};
  const trainRaw = typeof env === 'number' ? env
    : (e.trainZ !== undefined ? e.trainZ : (e.train && e.train.z !== undefined ? e.train.z : e.trainZ));
  const dist = crossingBarrierDistanceM(trainRaw);
  const target = crossingBarrierTargetAngle(trainRaw);
  const group = fx && fx.group ? fx.group : fx;
  const barriers = (fx && Array.isArray(fx.barriers) && fx.barriers.length > 0)
    ? fx.barriers
    : ((group && group.userData && group.userData.crossingBarriers) || []);
  const clocks = (fx && Array.isArray(fx.clocks) && fx.clocks.length > 0)
    ? fx.clocks
    : ((group && group.userData && group.userData.churchClocks) || []);
  const curRaw = Number(fx && fx.barrierAngle !== undefined ? fx.barrierAngle
    : (group && group.userData ? group.userData.barrierAngleRad : undefined));
  const current = Number.isFinite(curRaw) ? curRaw : CROSSING_BARRIER_CFG.openAngleRad;
  const next = stepCrossingBarrierAngle(current, target, dt);
  const tipOn = next < CROSSING_BARRIER_CFG.openAngleRad - 1e-9;
  for (const b of barriers) {
    if (!b || !b.pivot) continue;
    const sign = Number.isFinite(Number(b.rotationSign)) ? Number(b.rotationSign) : 1;
    b.pivot.rotation.x = sign * next;
    if (b.pivot.userData) b.pivot.userData.angleRad = next;
    if (b.tipMat) {
      b.tipMat.emissiveIntensity = tipOn
        ? CROSSING_BARRIER_CFG.tipLightClosedIntensity
        : CROSSING_BARRIER_CFG.tipLightOpenIntensity;
    }
  }
  const angles = clockHandAnglesForHour(e.hour);
  const dialIntensity = clockDialEmissiveAt(e.hour);
  for (const c of clocks) {
    if (!c) continue;
    if (c.hourPivot) c.hourPivot.rotation.z = angles.hourAngle;
    if (c.minutePivot) c.minutePivot.rotation.z = angles.minuteAngle;
    if (c.dialMat) c.dialMat.emissiveIntensity = dialIntensity;
  }
  if (fx && typeof fx === 'object') {
    fx.barrierAngle = next;
    fx.clockAngles = angles;
  }
  if (group && group.userData) group.userData.barrierAngleRad = next;
  return {
    barrierAngle: next,
    targetAngle: target,
    distanceM: dist,
    clockAngles: angles,
    hourHandAngle: angles.hourAngle,
    minuteHandAngle: angles.minuteAngle,
    dialEmissiveIntensity: dialIntensity
  };
}

/* ---- Zonen-Klanglandschaft (reiner WebAudio-Synthesizer, Spiegel der
   PS2-Zonenambience): Kiefernwald-Wind am LAB-Campus / Westwald,
   Schnellstrassen-Rauschen an B68/B218, Bahnuebergangs-Glocke
   (ding-ding, 1,4 Hz) und ferne RB18-Abfahrtshupe. Alle Kurven sind
   reine Funktionen ohne DOM und ohne AudioContext testbar; echte
   Knoten entstehen erst bei hoerbarem Pegel mit entsperrtem Kontext.
   Stumm, drinnen oder noch gesperrt ist die Zone-Audio komplett still
   und kostet 0 CPU: keine laufenden Oszillatoren, keine neuen Knoten,
   keine Autoplay-Fehler in der Konsole. ---- */
export const ZONE_AUDIO_CFG = {
  windMax: 0.045, highwayMax: 0.085, bellMax: 0.11, hornMax: 0.14,
  highwayRangeM: 140, highwayFullM: 18,
  bellRangeM: 220, bellFullM: 30, bellHz: 1.4, bellFreq: 1318.51,
  hornRangeM: 550, hornFreqs: [311.13, 369.99],
  forestFullM: 8, forestFadeM: 170
};
const zoneAudioSmooth = (t) => {
  const c = Math.max(0, Math.min(1, t));
  return c * c * (3 - 2 * c);
};
const zoneAudioRectDist = (x, z, r) => {
  const dx = Math.max(r.x0 - x, 0, x - r.x1);
  const dz = Math.max(r.z0 - z, 0, z - r.z1);
  return Math.hypot(dx, dz);
};
/* Waldwind: 1 im Campus-Rechteck, weich ausklingend bis 170 m davor
   (LAB ~37 m ostnordost vom Campus haert noch deutlich, Osten auf
   der B68 ist still). */
export function zoneAudioWindCurveAt(x, z) {
  const C = ZONE_AUDIO_CFG;
  const d = zoneAudioRectDist(Number(x) || 0, Number(z) || 0, HESEPE_WORLD.campusRect);
  if (d <= C.forestFullM) return 1;
  if (d >= C.forestFadeM) return 0;
  return zoneAudioSmooth(1 - (d - C.forestFullM) / (C.forestFadeM - C.forestFullM));
}
/* Schnellstrasse: 1 bis 18 m an B68 (x=180) oder B218 (z=140),
   weich eingeblendet bis 140 m Abstand. */
export function zoneAudioHighwayCurveAt(x, z) {
  const C = ZONE_AUDIO_CFG;
  const d = Math.min(
    Math.abs((Number(x) || 0) - HESEPE_WORLD.b68X),
    Math.abs((Number(z) || 0) - HESEPE_WORLD.b218Z)
  );
  if (d >= C.highwayRangeM) return 0;
  if (d <= C.highwayFullM) return 1;
  return zoneAudioSmooth((C.highwayRangeM - d) / (C.highwayRangeM - C.highwayFullM));
}
/* Uebergangs-Glocke: nur bei aktivem Bahnuebergang, 1 bis 30 m am
   Andreaskreuz (360, 32), weich ausklingend bis 220 m. */
export function zoneAudioBellCurveAt(x, z, crossingActive) {
  if (!crossingActive) return 0;
  const C = ZONE_AUDIO_CFG;
  const d = Math.hypot((Number(x) || 0) - CROSSING_CFG.x, (Number(z) || 0) - CROSSING_CFG.roadZ);
  if (d >= C.bellRangeM) return 0;
  if (d <= C.bellFullM) return 1;
  return zoneAudioSmooth((C.bellRangeM - d) / (C.bellRangeM - C.bellFullM));
}
/* SFX-Pegel: 0..1 ist die Norm aus main.js (optSfxVol/100), 0..100
   wird als Prozent gelesen; fehlt der Wert, gilt volle Lautstaerke. */
export function zoneAudioSfxNorm(sfxVol) {
  let v = Number(sfxVol);
  if (!Number.isFinite(v)) return 1;
  if (v > 1) v /= 100;
  return Math.max(0, Math.min(1, v));
}
/* Reine Ziel-Pegel (Gain-Einheiten) fuer eine Spielerposition. */
export function zoneAudioGainsAt(x, z, opts = {}) {
  const C = ZONE_AUDIO_CFG;
  if (opts.muted || opts.inInterior) return { wind: 0, highway: 0, bell: 0 };
  const sfx = zoneAudioSfxNorm(opts.sfxVol);
  return {
    wind: C.windMax * zoneAudioWindCurveAt(x, z) * sfx,
    highway: C.highwayMax * zoneAudioHighwayCurveAt(x, z) * sfx,
    bell: C.bellMax * zoneAudioBellCurveAt(x, z, !!opts.crossingActive) * sfx
  };
}
export function createHesepeZoneAudioState() {
  return {
    nodes: null, time: 0, bellIn: 0,
    prevTrainMode: null, prevDeparted: false, atStation: false,
    horns: 0, strikes: 0
  };
}
/* Zwei gefilterte Rosa-Rausch-Schleifen (Wind 420 Hz, Strasse 1100 Hz),
   einmalig gebaut und bis zum Stummschalten wiederverwendet. */
function zoneAudioBuildNodes(ctx) {
  const len = Math.max(1, Math.floor(ctx.sampleRate * 2));
  const buf = ctx.createBuffer(1, len, ctx.sampleRate);
  const data = buf.getChannelData(0);
  let lp = 0;
  let seed = 22222;
  for (let i = 0; i < len; i++) {
    seed = (seed * 1103515245 + 12345) & 0x7fffffff;
    const white = seed / 0x3fffffff - 1;
    lp += 0.04 * (white - lp);
    data[i] = white * 0.3 + lp * 0.7;
  }
  const mk = (freq) => {
    const src = ctx.createBufferSource();
    src.buffer = buf;
    src.loop = true;
    const filter = ctx.createBiquadFilter();
    filter.type = 'lowpass';
    filter.frequency.value = freq;
    const gain = ctx.createGain();
    gain.gain.value = 0;
    src.connect(filter);
    filter.connect(gain);
    gain.connect(ctx.destination);
    src.start();
    return { src, filter, gain };
  };
  return { wind: mk(420), highway: mk(1100) };
}
/* Stummschalten: Pegel in ~100 ms auf 0, Schleifen stoppen (0 CPU),
   dann loslassen; der naechste hoerbare Tick baut frisch auf. */
function zoneAudioStopNodes(state, now) {
  const nodes = state.nodes;
  if (!nodes) return;
  state.nodes = null;
  for (const n of [nodes.wind, nodes.highway]) {
    try { n.gain.gain.setTargetAtTime(0, now, 0.03); } catch { /* optional */ }
    try {
      n.src.onended = () => { try { n.gain.disconnect(); } catch { /* optional */ } };
    } catch { /* optional */ }
    try { n.src.stop(now + 0.12); } catch { try { n.src.stop(); } catch { /* optional */ } }
  }
}
/* Ein Glockenschlag (ding): kurzer Sinus mit exponentiellem Abklang. */
function zoneAudioStrike(state, ctx, peak) {
  const osc = ctx.createOscillator();
  const gain = ctx.createGain();
  osc.type = 'sine';
  osc.frequency.value = ZONE_AUDIO_CFG.bellFreq;
  const t = ctx.currentTime;
  gain.gain.setValueAtTime(peak, t);
  gain.gain.exponentialRampToValueAtTime(0.001, t + 0.22);
  osc.connect(gain);
  gain.connect(ctx.destination);
  osc.start(t);
  osc.stop(t + 0.24);
  state.strikes++;
}
/* Ferne RB18-Hupe: Zweiklang-Saege (311/370 Hz) durch Tiefpass,
   distanzgedaempft; jenseits von 550 m zum Bahnhof still. */
function zoneAudioHorn(state, ctx, x, z, sfx) {
  const C = ZONE_AUDIO_CFG;
  const d = Math.hypot(x - TRAIN_CFG.x, z - TRAIN_CFG.stopZ);
  const att = Math.max(0, 1 - d / C.hornRangeM);
  if (att <= 0.01) return false;
  const t = ctx.currentTime;
  const peak = Math.max(0.001, C.hornMax * att * sfx);
  const gain = ctx.createGain();
  const filter = ctx.createBiquadFilter();
  filter.type = 'lowpass';
  filter.frequency.value = 1200;
  gain.gain.setValueAtTime(0.0001, t);
  gain.gain.exponentialRampToValueAtTime(peak, t + 0.06);
  gain.gain.setValueAtTime(peak, t + 0.85);
  gain.gain.exponentialRampToValueAtTime(0.001, t + 1.25);
  filter.connect(gain);
  gain.connect(ctx.destination);
  for (const f of C.hornFreqs) {
    const osc = ctx.createOscillator();
    osc.type = 'sawtooth';
    osc.frequency.value = f;
    osc.connect(filter);
    osc.start(t);
    osc.stop(t + 1.3);
  }
  state.horns++;
  return true;
}
const defaultZoneAudioState = createHesepeZoneAudioState();
export const hesepeZoneAudioState = defaultZoneAudioState;
/* Zonen-Tick fuer main.js: dt in Sekunden, Spielerposition (focusX/Z),
   Innenraum (inInterior, Portal), Stummschalter (muted), SFX-Pegel
   (sfxVol, 0..1 oder 0..100) und der laufende AudioContext (ctx, darf
   null oder gesperrt sein). opts: { crossingActive, trainMode,
   trainDeparted, state }. Rueckgabe: Ziel-Pegel des Ticks. */
export function updateHesepeZoneAudio(dt, focusX, focusZ, inInterior, muted, sfxVol, ctx, opts = {}) {
  const state = (opts && opts.state) || defaultZoneAudioState;
  const step = Math.max(0, Math.min(0.25, Number(dt) || 0));
  state.time += step;
  const x = Number(focusX) || 0;
  const z = Number(focusZ) || 0;
  const sfx = zoneAudioSfxNorm(sfxVol);
  const silent = !!muted || !!inInterior || !ctx
    || ctx.state === 'suspended' || ctx.state === 'interrupted';
  const gains = zoneAudioGainsAt(x, z, {
    muted: silent, inInterior: false, sfxVol,
    crossingActive: !!(opts && opts.crossingActive)
  });
  /* RB18-Abfahrt: Halt (dwell) scharf schalten, Abfahrt einmal hupen.
     Der Ruf trainDeparted loest nur an der steigenden Flanke aus, so
     bleibt die Hupe einmalig, auch wenn der Aufrufer keinen Flanken-
     zustand pflegt. */
  const mode = opts && typeof opts.trainMode === 'string' ? opts.trainMode : null;
  if (mode === 'dwell') state.atStation = true;
  const departedFlag = !!(opts && opts.trainDeparted);
  const departed = (departedFlag && !state.prevDeparted)
    || (state.atStation && state.prevTrainMode === 'dwell' && mode === 'run');
  if (departed) state.atStation = false;
  state.prevDeparted = departedFlag;
  if (mode) state.prevTrainMode = mode;
  let hornFired = false;
  if (departed && !silent) {
    try { hornFired = zoneAudioHorn(state, ctx, x, z, sfx); } catch { hornFired = false; }
  }
  if (silent) {
    if (state.nodes) {
      const now = ctx && Number.isFinite(ctx.currentTime) ? ctx.currentTime : 0;
      zoneAudioStopNodes(state, now);
    }
    state.bellIn = 0;
    return { wind: 0, highway: 0, bell: 0, horn: false, active: false, time: state.time };
  }
  try {
    if ((gains.wind > 0.0005 || gains.highway > 0.0005) && !state.nodes) {
      state.nodes = zoneAudioBuildNodes(ctx);
    }
    if (state.nodes) {
      const now = ctx.currentTime;
      const swell = 0.85 + 0.15 * Math.sin(state.time * 0.37);
      const swell2 = 0.9 + 0.1 * Math.sin(state.time * 0.53 + 1.7);
      state.nodes.wind.gain.gain.setTargetAtTime(gains.wind * swell, now, 0.25);
      state.nodes.highway.gain.gain.setTargetAtTime(gains.highway * swell2, now, 0.25);
    }
    if (gains.bell > 0.0005) {
      state.bellIn -= step;
      let guard = 0;
      while (state.bellIn <= 0 && guard++ < 4) {
        zoneAudioStrike(state, ctx, gains.bell);
        state.bellIn += 1 / ZONE_AUDIO_CFG.bellHz;
      }
    } else {
      state.bellIn = 0;
    }
  } catch {
    state.nodes = null;
    return { wind: 0, highway: 0, bell: 0, horn: hornFired, active: false, time: state.time };
  }
  return { wind: gains.wind, highway: gains.highway, bell: gains.bell, horn: hornFired, active: true, time: state.time };
}

/* Strassenlaternen: Bahnhofstrasse, B68-Gewerbe, Anschlussstelle,
   Im Rehhagen, Ortskern und Bahnhofsvorplatz. Das Gluehen startet
   um 17:30 Uhr (Rampe bis 18:30, nachts an, morgens aus) und wird
   nur ueber emissiveIntensity gezeigt — null Zusatz-Lichter. */
export function lanternPoints() {
  const pts = [];
  for (let x = 82; x <= 338; x += 46) pts.push({ x, z: 32 + ((x / 46) % 2 ? 5.4 : -5.4) });
  for (let z = -82; z <= 22; z += 38) pts.push({ x: 192, z });
  for (const c of [{ x: 160, z: 120 }, { x: 200, z: 120 }, { x: 160, z: 160 }, { x: 200, z: 160 }]) pts.push(c);
  for (let x = -330; x <= -195; x += 55) pts.push({ x, z: -30 });
  for (let x = -330; x <= -195; x += 55) pts.push({ x, z: -78 });
  pts.push({ x: -320, z: 6 }, { x: -240, z: 6 });
  for (const c of [
    { x: 214, z: 53 }, { x: 267, z: 89 }, { x: 314, z: 53 }, { x: 214, z: 89 },
    { x: 267, z: 105 }, { x: 314, z: 89 }, { x: 238, z: 127 }, { x: 291, z: 53 }
  ]) pts.push(c);
  for (const c of [{ x: 334, z: 46 }, { x: 342, z: 62 }, { x: 334, z: 70 }]) pts.push(c);
  return pts;
}
export function lanternGlowAt(hour, dayElev) {
  const h = Number(hour);
  if (Number.isFinite(h)) {
    const hh = ((h % 24) + 24) % 24;
    if (hh >= 18.5 || hh < 5.5) return 1;
    if (hh >= 17.5) return hh - 17.5;
    if (hh >= 5.5) return Math.max(0, 1 - (hh - 5.5));
    return 0;
  }
  const e = Number(dayElev);
  return Number.isFinite(e) ? (e < 0.18 ? 1 : 0) : 0;
}

/* Abend-/Nacht-Fenster an Kirche, Bahnhof und Sonderpostenmarkt: gleiche
   Rampe wie die Laternen (ab 17:30 Uhr hoch, nachts an, morgens aus),
   nur ueber emissiveIntensity — null Zusatz-Lichter. */
export function eveningWindowGlowAt(hour, dayElev) {
  return lanternGlowAt(hour, dayElev);
}
export function eveningWindowTransforms() {
  const W = HESEPE_WORLD;
  const out = [];
  const add = (building, x, y, z, sx, sy, sz) => out.push({ building, x, y, z, sx, sy, sz });
  // Kirche Hesepe: Langhaus-Seiten (8) + Turmfenster Ost/West (4).
  for (const sx of [-1, 1]) {
    for (let i = 0; i < 4; i++) add('kirche', W.churchX + sx * 6.12, 5.2, W.churchZ - 8.5 + i * 5.7, 0.14, 2.6, 1.6);
    for (const y of [17.5, 22]) add('kirche', W.churchX + sx * 2.36, y, W.churchZ - 14.5, 0.14, 2.2, 1.5);
  }
  // Bahnhof Hesepe: West- und Ostfassade (8).
  const bx = W.railX + 11;
  for (const sx of [-1, 1]) {
    for (let i = 0; i < 4; i++) add('bahnhof', bx + sx * 4.56, 2.9, W.stationZ - 7 + i * 4.6, 0.14, 1.8, 2.6);
  }
  // Sonderpostenhalle (rotes Dach): Nord-/Suedfassade (14) + Westseite (2).
  for (const sz of [-1, 1]) {
    for (let i = 0; i < 7; i++) add('sonderposten', W.gewerbeX - 18 + i * 6, 4.3, W.gewerbeZ + sz * 13.06, 3.2, 2.0, 0.14);
  }
  for (const sz of [-1, 1]) add('sonderposten', W.gewerbeX - 24.06, 4.3, W.gewerbeZ + sz * 5, 0.14, 2.0, 3.2);
  return out;
}

/* Windraeder: Rotoren drehen langsam im Wind (Zustand + Schritt wie bei
   Wolken/Voegeln). Das rote Flugwarnlicht auf der Gondel blinkt nur
   abends/nachts (hour >= 18 || hour < 6), tagsueber bleibt es aus. */
export function createWindTurbineState(defs = HESEPE_WIND_TURBINES) {
  return (defs || HESEPE_WIND_TURBINES).map((d) => ({ ...d, angle: Number(d.phase) || 0 }));
}
export function stepWindTurbines(state, dt) {
  const step = Math.max(0, Number(dt) || 0);
  const TAU = Math.PI * 2;
  for (const t of state || []) {
    const speed = Number(t.rotorSpeed) || 0.4;
    t.angle = (((Number(t.angle) || 0) + speed * step) % TAU + TAU) % TAU;
  }
  return state;
}
export const WIND_LIGHT_ON_COLOR = 0xff2a18;
export const WIND_LIGHT_OFF_COLOR = 0x571a12;
export function windLightActiveAt(hour) {
  const h = Number(hour);
  if (!Number.isFinite(h)) return false;
  const hh = ((h % 24) + 24) % 24;
  return hh >= 18 || hh < 6;
}
export function windLightOnAt(hour, elapsed) {
  if (!windLightActiveAt(hour)) return false;
  const e = Math.max(0, Number(elapsed) || 0);
  return (e % 1.6) < 0.9;
}
export function windLightIntensityAt(hour, elapsed) {
  return windLightOnAt(hour, elapsed) ? 2.8 : 0;
}
export function windLightStateAt(hour, elapsed) {
  const active = windLightActiveAt(hour);
  const on = windLightOnAt(hour, elapsed);
  return {
    active, on,
    intensity: on ? 2.8 : 0,
    color: on ? WIND_LIGHT_ON_COLOR : WIND_LIGHT_OFF_COLOR
  };
}

/* B68-Schilderbruecke (Hinweis-Portal) noerdlich der Anschlussstelle:
   Steht auf der B68 bei z=64 (76 m noerdlich der B218, jenseits der
   Brueckenrampe), Tafel-Unterkante 5,65 m ueber der Fahrbahn. */

export const GANTRY_TEXT = 'B68 Bramsche / Osnabrück | B218 Hesepe / LAB';
export const HESEPE_GANTRY = {
  id: 'b68-nordportal',
  x: HESEPE_WORLD.b68X, z: 64,
  span: 23, legOffset: 11.5, legH: 9.3, beamY: 9.0,
  panelW: 12.8, panelH: 3.2, panelY: 7.25, clearanceM: 5.65,
  canvasW: 1024, canvasH: 256, text: GANTRY_TEXT
};

/* GPS-Wegpunkt auf der Weltkarte: Pixel (M-Karte) <-> Welt (1400 m),
   Entfernung und 8-Wind-Richtung vom Spieler aus. Norden ist -Z. */
export const COMPASS_8 = ['N', 'NO', 'O', 'SO', 'S', 'SW', 'W', 'NW'];
export function mapPixelToWorld(px, py, w, h) {
  const W = Number(w) || 680;
  const H = Number(h) || 680;
  const clamp = (v) => Math.max(-700, Math.min(700, v));
  const round1 = (v) => Math.round(v * 10) / 10;
  return {
    x: round1(clamp((Number(px) / W) * 1400 - 700)),
    z: round1(clamp((Number(py) / H) * 1400 - 700))
  };
}
export function worldToMapPixel(x, z, w, h) {
  const W = Number(w) || 680;
  const H = Number(h) || 680;
  return { x: ((Number(x) + 700) / 1400) * W, y: ((Number(z) + 700) / 1400) * H };
}
export function gpsInfoFor(marker, fx, fz) {
  if (!marker || !Number.isFinite(Number(marker.x)) || !Number.isFinite(Number(marker.z))) return null;
  const dx = Number(marker.x) - (Number(fx) || 0);
  const dz = Number(marker.z) - (Number(fz) || 0);
  const dist = Math.round(Math.hypot(dx, dz));
  const bearing = (Math.atan2(dx, -dz) * 180 / Math.PI + 360) % 360;
  const compass = COMPASS_8[Math.round(bearing / 45) % 8];
  return { dist, bearing: Math.round(bearing), compass, text: `GPS ${dist} m · ${compass}` };
}

/* ---- Bus-Schnellreise + Bulli-/Kurier-Auftraege (Gross-Hesepe).
   Reine Daten- und Zustandsfunktionen ohne DOM: Fahrpreis 2 EUR,
   gratis ab Ruf 85 oder Tag 10, gesperrt ab Wanted 2. Aufraege in
   zwei Stufen (Abholen, Liefern), Restzeit 90..150 s, Express =
   +50 % bei mehr als 40 % Restzeit, Serien-Multiplikator bis x1.5. ---- */
export const BUS_CFG = {
  fareEur: 2, freeRuf: 85, freeDay: 10, lockedWanted: 2, nearDist: 10
};
export const HESEPE_FASTTRAVEL_STOPS = [
  { id: 'lab', label: 'HESEPE LAB', x: 10, z: 21, yaw: -Math.PI / 2 },
  { id: 'rehhagen', label: 'IM REHHAGEN', x: -260, z: -78, yaw: Math.PI / 2 },
  { id: 'sonderposten', label: 'B68 SONDERPOSTEN', x: 248, z: -24, yaw: Math.PI },
  { id: 'anschluss', label: 'B68/B218 ANSCHLUSS', x: 198, z: 152, yaw: -Math.PI / 2 },
  { id: 'kirche', label: 'HESEPE KIRCHE', x: 244, z: 52, yaw: Math.PI / 2 },
  { id: 'bahnhof', label: 'BAHNHOF HESEPE', x: 341, z: 44, yaw: -Math.PI / 2 }
];
export function busStopById(id) {
  return HESEPE_FASTTRAVEL_STOPS.find((s) => s.id === id) || null;
}
export function nearestBusStop(x, z, maxDist = BUS_CFG.nearDist) {
  const px = Number(x) || 0;
  const pz = Number(z) || 0;
  let best = null;
  let bestDist = Infinity;
  for (const stop of HESEPE_FASTTRAVEL_STOPS) {
    const d = Math.hypot(stop.x - px, stop.z - pz);
    if (d < bestDist) { bestDist = d; best = stop; }
  }
  if (!best || bestDist > maxDist) return null;
  return { stop: best, dist: Math.round(bestDist * 10) / 10 };
}
export function busFareFor(ctx = {}) {
  const ruf = Number(ctx.ruf) || 0;
  const day = Number(ctx.day !== undefined ? ctx.day : ctx.dayNum) || 1;
  return (ruf >= BUS_CFG.freeRuf || day >= BUS_CFG.freeDay) ? 0 : BUS_CFG.fareEur;
}
export function busIsLocked(wanted) {
  return (Math.floor(Number(wanted) || 0)) >= BUS_CFG.lockedWanted;
}
export function busQuoteFor(targetId, ctx = {}) {
  const stop = busStopById(targetId);
  const fare = busFareFor(ctx);
  const near = nearestBusStop(ctx.x, ctx.z);
  const base = { stop, fare, nearStop: near ? near.stop : null, dist: near ? near.dist : null };
  if (!stop) return { ...base, ok: false, reason: 'unknown-stop' };
  if (ctx.driving) return { ...base, ok: false, reason: 'driving' };
  if (busIsLocked(ctx.wanted)) return { ...base, ok: false, reason: 'wanted' };
  if (!near) return { ...base, ok: false, reason: 'not-near-stop' };
  if (near.stop.id === stop.id) return { ...base, ok: false, reason: 'same-stop' };
  if (fare > 0 && (Number(ctx.geld) || 0) < fare) return { ...base, ok: false, reason: 'no-money' };
  return { ...base, ok: true, reason: 'ok' };
}

const SCHUL_POINT = { id: 'grundschule', label: 'GRUNDSCHULE HESEPE', x: HESEPE_WORLD.schoolX, z: HESEPE_WORLD.schoolZ };
function stopPoint(id) {
  const s = busStopById(id);
  return s ? { id: s.id, label: s.label, x: s.x, z: s.z } : null;
}
export const HESEPE_CONTRACTS = [
  { id: 'bahnhof-shuttle', label: 'Bahnhof-Shuttle', fromId: 'bahnhof', toId: 'lab', eur: 28, ruf: 3, timeSec: 120 },
  { id: 'sonderposten-einkauf', label: 'Sonderposten-Einkauf', fromId: 'sonderposten', toId: 'lab', eur: 24, ruf: 2, timeSec: 110 },
  { id: 'b68-aktenkurier', label: 'B68-Aktenkurier', fromId: 'lab', toId: 'kirche', eur: 32, ruf: 3, timeSec: 130 },
  { id: 'grundschul-lieferung', label: 'Grundschul-Lieferung', fromId: 'lab', toId: 'grundschule', eur: 26, ruf: 2, timeSec: 115 },
  { id: 'b218-expressfahrt', label: 'B218-Expressfahrt', fromId: 'anschluss', toId: 'bahnhof', eur: 42, ruf: 4, timeSec: 150 },
  { id: 'rehhagen-rundfahrt', label: 'Rehhagen-Rundfahrt', fromId: 'rehhagen', toId: 'lab', eur: 30, ruf: 3, timeSec: 125 }
].map((def) => ({
  ...def,
  from: stopPoint(def.fromId),
  to: def.toId === 'grundschule' ? { ...SCHUL_POINT } : stopPoint(def.toId)
}));
export const CONTRACT_CFG = {
  radius: 7, expressMinFrac: 0.4, expressMult: 1.5, streakStep: 0.1, streakMaxMult: 1.5
};
export function contractById(id) {
  return HESEPE_CONTRACTS.find((c) => c.id === id) || null;
}
export function contractMultForStreak(streak) {
  const s = Math.max(0, Math.floor(Number(streak) || 0));
  return Math.min(CONTRACT_CFG.streakMaxMult, 1 + s * CONTRACT_CFG.streakStep);
}
export function contractPayoutFor(def, timeLeft, totalTime, streak) {
  if (!def) return { eur: 0, ruf: 0, baseEur: 0, express: false, mult: 1 };
  const total = Math.max(1, Number(totalTime) || Number(def.timeSec) || 1);
  const left = Math.max(0, Number(timeLeft) || 0);
  const express = left > total * CONTRACT_CFG.expressMinFrac;
  const mult = contractMultForStreak(streak);
  const eur = Math.round(def.eur * (express ? CONTRACT_CFG.expressMult : 1) * mult);
  return { eur, ruf: def.ruf, baseEur: def.eur, express, mult };
}
export function createContractState() {
  return { active: null, nextIdx: 0, streak: 0, done: 0 };
}
export function contractTargetFor(state) {
  const a = state && state.active;
  if (!a) return null;
  const pt = a.stage === 'pickup' ? a.from : a.to;
  if (!pt) return null;
  return { x: pt.x, z: pt.z, label: pt.label, stage: a.stage };
}
export function startContract(state) {
  if (!state || state.active) return state ? state.active : null;
  const def = HESEPE_CONTRACTS[((state.nextIdx || 0) % HESEPE_CONTRACTS.length + HESEPE_CONTRACTS.length) % HESEPE_CONTRACTS.length];
  state.active = {
    defId: def.id, label: def.label, stage: 'pickup',
    timeLeft: def.timeSec, totalTime: def.timeSec,
    from: { ...def.from }, to: { ...def.to }, eur: def.eur, ruf: def.ruf
  };
  return state.active;
}
export function tickContract(state, dt, fx, fz) {
  if (!state || !state.active) return { type: 'none' };
  const a = state.active;
  const def = contractById(a.defId);
  a.timeLeft = Math.max(0, (Number(a.timeLeft) || 0) - Math.max(0, Number(dt) || 0));
  if (a.timeLeft <= 0) {
    state.active = null;
    state.streak = 0;
    return { type: 'timeout', defId: a.defId, label: a.label };
  }
  const target = contractTargetFor(state);
  const dist = Math.hypot(target.x - (Number(fx) || 0), target.z - (Number(fz) || 0));
  if (dist > CONTRACT_CFG.radius) return { type: 'none', target, dist: Math.round(dist) };
  if (a.stage === 'pickup') {
    a.stage = 'dropoff';
    return { type: 'picked', defId: a.defId, label: a.label, target: contractTargetFor(state) };
  }
  const payout = contractPayoutFor(def, a.timeLeft, a.totalTime, state.streak);
  const done = {
    type: 'done', defId: a.defId, label: a.label,
    eur: payout.eur, ruf: payout.ruf, baseEur: payout.baseEur,
    express: payout.express, mult: payout.mult, streak: state.streak
  };
  state.active = null;
  state.streak = Math.min(5, (state.streak || 0) + 1);
  state.done = (state.done || 0) + 1;
  state.nextIdx = (state.nextIdx || 0) + 1;
  return done;
}
export function contractSnapshot(state) {
  const s = state || createContractState();
  const a = s.active;
  const target = contractTargetFor(s);
  const nextDef = HESEPE_CONTRACTS[((s.nextIdx || 0) % HESEPE_CONTRACTS.length + HESEPE_CONTRACTS.length) % HESEPE_CONTRACTS.length];
  return {
    active: a ? {
      defId: a.defId, label: a.label, stage: a.stage,
      timeLeft: Math.round(a.timeLeft), totalTime: a.totalTime,
      eur: a.eur, ruf: a.ruf, target
    } : null,
    streak: s.streak || 0,
    mult: contractMultForStreak(s.streak || 0),
    done: s.done || 0,
    nextLabel: nextDef ? nextDef.label : null
  };
}

/* ---- Bramsche-Hesepe-Trophaeen: 10 Meilensteine mit 10-Bit-Maske,
   6-Zonen-Besuchstracker und 4-Slot-Toast-Warteschlange. Reine
   Daten-/Logikfunktionen ohne DOM und ohne Meshes (Mesh-Budget +0);
   der Spielstand haelt nur trophyMask + zoneVisitMask als Zahlen.
   Ausloeser (ctx-Felder): dayNum>=2, Bulli >=80 km/h, alle 6 Zonen
   besucht, ruf>=90, privHausStufe>=1, 4/4 Einrichtungen,
   Contract 'bahnhof-shuttle' erledigt, Contract-Serie>=3,
   nachts (22-5 Uhr) fahrend, geld>=2500. ---- */
export const HESEPE_TROPHIES = [
  { id: 'erster-tag', label: 'ERSTER TAG IM LAB', desc: 'Tag 2 im LAB erreicht' },
  { id: 'b68-schnellfahrer', label: 'B68-SCHNELLFAHRER', desc: 'Mit dem Bulli 80 km/h oder schneller gefahren' },
  { id: 'weltentdecker', label: 'WELTENTDECKER HESEPE', desc: 'Alle 6 Hesepe-Zonen besucht' },
  { id: 'musterheim', label: 'MUSTERHEIM RUF 90+', desc: 'Ruf 90 oder höher erreicht' },
  { id: 'eigenheim', label: 'EIGENHEIM IN HESEPE', desc: 'Privathaus in Hesepe gekauft' },
  { id: 'voll-ausbau', label: 'VOLL-AUSBAU 4/4', desc: 'Alle 4 Heim-Ausbauten gebaut' },
  { id: 'bahnhof-kurier', label: 'BAHNHOF-KURIER', desc: 'Bahnhof-Shuttle-Auftrag abgeschlossen' },
  { id: 'auftrags-serie', label: 'AUFTRAGS-SERIE X3', desc: '3 Aufträge in Folge erledigt' },
  { id: 'nachtschicht-fahrer', label: 'NACHTSCHICHT-FAHRER', desc: 'Nachts zwischen 22 und 5 Uhr mit dem Bulli gefahren' },
  { id: 'kassenkroesus', label: 'KASSENKROESUS 2500 EUR', desc: '2.500 EUR in der Kasse' }
];
export const TROPHY_COUNT = HESEPE_TROPHIES.length;
export const TROPHY_MASK_ALL = (1 << TROPHY_COUNT) - 1;
export const ZONE_VISIT_MASK_ALL = (1 << HESEPE_ZONES.length) - 1;
export const TROPHY_QUEUE_CAPACITY = 4;
export const TROPHY_TOAST_MS = 3600;
export const TROPHY_FACILITY_IDS = ['solardach', 'sprachkurs', 'garten', 'wallbox'];
export const TROPHY_BAHNHOF_CONTRACT_ID = 'bahnhof-shuttle';
export function trophyByIndex(idx) {
  const i = Math.floor(Number(idx));
  return (Number.isFinite(i) && i >= 0 && i < HESEPE_TROPHIES.length) ? HESEPE_TROPHIES[i] : null;
}
export function normalizeTrophyMask(mask) {
  const n = Math.floor(Number(mask));
  return (Number.isFinite(n) && n > 0) ? (n & TROPHY_MASK_ALL) : 0;
}
export function trophyCountForMask(mask) {
  const m = normalizeTrophyMask(mask);
  let count = 0;
  for (let i = 0; i < TROPHY_COUNT; i++) if (m & (1 << i)) count++;
  return count;
}
export function trophyHasMask(mask, idx) {
  const i = Math.floor(Number(idx));
  if (!Number.isFinite(i) || i < 0 || i >= TROPHY_COUNT) return false;
  return !!(normalizeTrophyMask(mask) & (1 << i));
}
export function trophyWithUnlocked(mask, idx) {
  const m = normalizeTrophyMask(mask);
  const i = Math.floor(Number(idx));
  if (!Number.isFinite(i) || i < 0 || i >= TROPHY_COUNT) return m;
  return m | (1 << i);
}
export function normalizeZoneVisitMask(mask) {
  const n = Math.floor(Number(mask));
  return (Number.isFinite(n) && n > 0) ? (n & ZONE_VISIT_MASK_ALL) : 0;
}
export function zoneVisitIndexForId(zoneId) {
  const id = (zoneId && typeof zoneId === 'object') ? zoneId.id : zoneId;
  return HESEPE_ZONES.findIndex((zn) => zn.id === id);
}
export function zoneVisitWithZone(mask, zone) {
  const m = normalizeZoneVisitMask(mask);
  let idx = -1;
  if (typeof zone === 'number') idx = Math.floor(zone);
  else idx = zoneVisitIndexForId(zone);
  if (!Number.isFinite(idx) || idx < 0 || idx >= HESEPE_ZONES.length) return m;
  return m | (1 << idx);
}
export function zoneVisitCount(mask) {
  const m = normalizeZoneVisitMask(mask);
  let count = 0;
  for (let i = 0; i < HESEPE_ZONES.length; i++) if (m & (1 << i)) count++;
  return count;
}
export function allZonesVisited(mask) {
  return normalizeZoneVisitMask(mask) === ZONE_VISIT_MASK_ALL;
}
export function isNightHour(hour) {
  const h = Number(hour);
  if (!Number.isFinite(h)) return false;
  const hh = ((h % 24) + 24) % 24;
  return hh >= 22 || hh < 5;
}
function trophySpeedKmhOf(ctx) {
  if (!ctx) return 0;
  const direct = Number(ctx.speedKmh !== undefined ? ctx.speedKmh : (ctx.kmh !== undefined ? ctx.kmh : NaN));
  if (Number.isFinite(direct)) return Math.abs(direct);
  const ms = Number(ctx.speedMs !== undefined ? ctx.speedMs : NaN);
  return Number.isFinite(ms) ? Math.abs(ms) * 3.6 : 0;
}
function trophyZoneMaskOf(ctx) {
  if (!ctx) return 0;
  const raw = ctx.zoneVisitMask !== undefined ? ctx.zoneVisitMask
    : (ctx.zoneMask !== undefined ? ctx.zoneMask : null);
  if (raw !== null) return normalizeZoneVisitMask(raw);
  if (Array.isArray(ctx.visitedZones)) {
    let m = 0;
    for (const zn of ctx.visitedZones) m = zoneVisitWithZone(m, zn);
    return m;
  }
  return 0;
}
export function trophyFacilityCount(ctx) {
  if (!ctx) return 0;
  if (ctx.facilitiesAll === true) return TROPHY_FACILITY_IDS.length;
  const num = Number(ctx.facilityCount !== undefined ? ctx.facilityCount
    : (ctx.facilitiesOwned !== undefined ? ctx.facilitiesOwned : NaN));
  if (Number.isFinite(num)) return Math.max(0, Math.min(TROPHY_FACILITY_IDS.length, Math.floor(num)));
  const fac = ctx.facilities;
  if (fac && typeof fac === 'object') {
    let count = 0;
    for (const id of TROPHY_FACILITY_IDS) if (fac[id]) count++;
    return count;
  }
  return 0;
}
export function trophyConditionFor(idx, ctx) {
  const i = Math.floor(Number(idx));
  if (!Number.isFinite(i) || i < 0 || i >= TROPHY_COUNT) return false;
  const c = ctx || {};
  switch (i) {
    case 0: return (Number(c.dayNum !== undefined ? c.dayNum : c.day) || 0) >= 2;
    case 1: return trophySpeedKmhOf(c) >= 80;
    case 2: return trophyZoneMaskOf(c) === ZONE_VISIT_MASK_ALL;
    case 3: return (Number(c.ruf) || 0) >= 90;
    case 4: return c.eigenheim === true || (Number(c.privHausStufe) || 0) >= 1;
    case 5: return trophyFacilityCount(c) >= TROPHY_FACILITY_IDS.length;
    case 6: return c.bahnhofCourierDone === true
      || c.lastContractDefId === TROPHY_BAHNHOF_CONTRACT_ID
      || c.contractDefId === TROPHY_BAHNHOF_CONTRACT_ID
      || c.completedContractDefId === TROPHY_BAHNHOF_CONTRACT_ID;
    case 7: return (Number(c.contractStreak !== undefined ? c.contractStreak : c.streak) || 0) >= 3;
    case 8: {
      const kmh = trophySpeedKmhOf(c);
      const driving = (c.driving !== undefined ? !!c.driving
        : (c.isDriving !== undefined ? !!c.isDriving : kmh > 0));
      return driving && kmh > 0 && isNightHour(c.hour);
    }
    case 9: return (Number(c.geld !== undefined ? c.geld : c.kasse) || 0) >= 2500;
    default: return false;
  }
}
export function collectTrophies(mask, ctx) {
  let m = normalizeTrophyMask(mask);
  const newlyUnlocked = [];
  for (let i = 0; i < TROPHY_COUNT; i++) {
    if (m & (1 << i)) continue;
    if (!trophyConditionFor(i, ctx)) continue;
    m |= (1 << i);
    newlyUnlocked.push(i);
  }
  return { mask: m, newlyUnlocked };
}
/* Toast-Warteschlange: 1 sichtbare Karte + bis zu CAPACITY (4) wartende
   Eintraege in FIFO-Reihenfolge. Doppelte Freischaltungen (sichtbar oder
   wartend) werden abgelehnt; volle Schlange lehnt Weitere ab (false),
   die Freischaltung selbst bleibt in der Maske gespeichert. */
export function createTrophyToastQueue(capacity = TROPHY_QUEUE_CAPACITY) {
  const cap = Math.floor(Number(capacity));
  return {
    capacity: (Number.isFinite(cap) && cap > 0) ? cap : TROPHY_QUEUE_CAPACITY,
    visible: null,
    pending: []
  };
}
export function enqueueTrophy(queue, idx) {
  if (!queue || !Array.isArray(queue.pending)) return false;
  const i = Math.floor(Number(idx));
  if (!Number.isFinite(i) || i < 0 || i >= TROPHY_COUNT) return false;
  if (queue.visible === i || queue.pending.includes(i)) return false;
  const cap = (Number(queue.capacity) > 0) ? Math.floor(Number(queue.capacity)) : TROPHY_QUEUE_CAPACITY;
  if (queue.pending.length >= cap) return false;
  queue.pending.push(i);
  return true;
}
export function dequeueTrophy(queue) {
  if (!queue || !Array.isArray(queue.pending)) return null;
  if (queue.visible !== null && queue.visible !== undefined) return queue.visible;
  if (!queue.pending.length) return null;
  queue.visible = queue.pending.shift();
  return queue.visible;
}
export function dismissVisibleTrophy(queue) {
  if (!queue || !Array.isArray(queue.pending)) return null;
  queue.visible = null;
  return dequeueTrophy(queue);
}
export function trophyQueueSnapshot(queue) {
  if (!queue || !Array.isArray(queue.pending)) return { visible: null, pending: [], capacity: TROPHY_QUEUE_CAPACITY };
  return {
    visible: (queue.visible === undefined ? null : queue.visible),
    pending: [...queue.pending],
    capacity: Number(queue.capacity) || TROPHY_QUEUE_CAPACITY
  };
}

/* ---- Bramsche-Hesepe-Entdeckung (Web-Spiegel von 1:1-Skala): 8
   Wahrzeichen mit 8-Bit-Maske, +25 EUR je Ort und +100 EUR
   Komplett-Bonus (300 EUR gesamt), dazu der Kirchturm-Glockenschlag
   zur vollen Stunde nahe der Hesepe Kirche. Reine Funktionen ohne
   DOM und ohne Meshes (Mesh-Budget +0, 0 neue PointLights); der
   Spielstand haelt nur hesepeDiscoveryMask als Zahl. Alle Anker
   (x, z) sind die exakten Web-3D-Positionen der gebauten
   Wahrzeichen aus HESEPE_WORLD / HESEPE_POIS / HESEPE_WIND_TURBINES
   (Norden ist -Z). ---- */
export const DISCOVERY_BONUS_EUR = 25;
export const DISCOVERY_COMPLETE_BONUS_EUR = 100;
export const DISCOVERY_TOTAL_EUR = 300;
export const DISCOVERY_BANNER_MS = 3400;
export const DISCOVERY_COUNT = 8;
export const DISCOVERY_MASK_ALL = (1 << DISCOVERY_COUNT) - 1;
export const HESEPE_DISCOVERY_SITES = [
  { id: 'lab-tor', label: 'LAB Hesepe Tor', x: HESEPE_WORLD.labStopX, z: HESEPE_WORLD.labStopZ, radius: 55 },
  { id: 'im-rehhagen', label: 'Im Rehhagen', x: -260, z: -60, radius: 65 },
  { id: 'sonderposten-b68', label: 'Sonderposten B68', x: HESEPE_WORLD.gewerbeX, z: HESEPE_WORLD.gewerbeZ, radius: 50 },
  { id: 'b68-b218-bruecke', label: 'B68/B218 Brücke', x: HESEPE_WORLD.b68X, z: HESEPE_WORLD.b218Z, radius: 48 },
  { id: 'hesepe-kirche', label: 'Hesepe Kirche', x: HESEPE_WORLD.churchX, z: HESEPE_WORLD.churchZ, radius: 48 },
  { id: 'bahnhof-hesepe', label: 'Bahnhof Hesepe', x: HESEPE_WORLD.railX, z: HESEPE_WORLD.stationZ, radius: 55 },
  { id: 'stichkanal-ufer', label: 'Stichkanal-Ufer', x: HESEPE_WORLD.canalX, z: HESEPE_WORLD.stationZ, radius: 50 },
  { id: 'windpark-hesepe', label: 'Windpark Hesepe', x: HESEPE_WIND_TURBINES[0].x, z: HESEPE_WIND_TURBINES[0].z, radius: 60 }
];
export function normalizeDiscoveryMask(mask) {
  const n = Math.floor(Number(mask));
  return (Number.isFinite(n) && n > 0) ? (n & DISCOVERY_MASK_ALL) : 0;
}
export function discoveryCountForMask(mask) {
  const m = normalizeDiscoveryMask(mask);
  let count = 0;
  for (let i = 0; i < DISCOVERY_COUNT; i++) if (m & (1 << i)) count++;
  return count;
}
export function discoverySiteByIndex(idx) {
  const i = Math.floor(Number(idx));
  return (Number.isFinite(i) && i >= 0 && i < HESEPE_DISCOVERY_SITES.length) ? HESEPE_DISCOVERY_SITES[i] : null;
}
/* Prueft einen Spielerstandort (x, z) gegen alle noch unentdeckten
   Orte. Drinnen gibt es nie eine Entdeckung; bei Ueberlappung
   zweier Radien gewinnt der naechste Ort. Rueckgabe null oder
   { site, index, newMask, count, bonusEur, completedAll } mit
   25 EUR je Ort und 125 EUR (25 + 100 Komplett) am achten Ort. */
export function checkDiscoveryAt(mask, x, z, inInterior) {
  if (inInterior) return null;
  const px = Number(x);
  const pz = Number(z);
  if (!Number.isFinite(px) || !Number.isFinite(pz)) return null;
  const m = normalizeDiscoveryMask(mask);
  let best = null;
  let bestDist = Infinity;
  HESEPE_DISCOVERY_SITES.forEach((site, idx) => {
    if (m & (1 << idx)) return;
    const d = Math.hypot(px - site.x, pz - site.z);
    if (d <= site.radius && d < bestDist) { best = { site, idx }; bestDist = d; }
  });
  if (!best) return null;
  const newMask = m | (1 << best.idx);
  const count = discoveryCountForMask(newMask);
  const completedAll = count === DISCOVERY_COUNT;
  return {
    site: best.site, index: best.idx, newMask, count,
    bonusEur: completedAll ? DISCOVERY_BONUS_EUR + DISCOVERY_COMPLETE_BONUS_EUR : DISCOVERY_BONUS_EUR,
    completedAll
  };
}
/* Kirchturm-Glocke: laeutet zur vollen Stunde, wenn der Spieler
   draussen und innerhalb von 260 m um die Hesepe Kirche (250, 58)
   steht. Der allererste Tick (prevHour null/ungueltig) laeutet nie;
   der Sprung 23 -> 0 (Mitternacht) zaehlt wie jeder Stundenwechsel. */
export const CHURCH_BELL_RANGE_M = 260;
export const CHURCH_BELL_CFG = {
  rangeM: CHURCH_BELL_RANGE_M,
  x: HESEPE_WORLD.churchX, z: HESEPE_WORLD.churchZ,
  strikes: 2, strikeGapSec: 1.3, decaySec: 2.8,
  partials: [[146.83, 0.10, 'sine'], [293.66, 0.14, 'sine'], [587.33, 0.05, 'triangle'], [880, 0.02, 'sine']]
};
export function churchBellDistance(x, z) {
  const px = Number(x);
  const pz = Number(z);
  if (!Number.isFinite(px) || !Number.isFinite(pz)) return Infinity;
  return Math.hypot(px - CHURCH_BELL_CFG.x, pz - CHURCH_BELL_CFG.z);
}
function bellHourFloor(hour) {
  if (hour === null || hour === undefined || hour === '') return null;
  const h = Number(hour);
  if (!Number.isFinite(h)) return null;
  return Math.floor(((h % 24) + 24) % 24);
}
export function shouldRingChurchBell(prevHour, currHour, x, z, inInterior) {
  if (inInterior) return false;
  const prev = bellHourFloor(prevHour);
  const curr = bellHourFloor(currHour);
  if (prev === null || curr === null || prev === curr) return false;
  return churchBellDistance(x, z) <= CHURCH_BELL_RANGE_M;
}
/* Kurzer, warmer Bronzeglocken-Klang aus vier Partialen (D3-Grundton
   mit Hum/Quint/Obertonen) durch einen Tiefpass. Stumm, bei SFX 0
   oder ohne laufenden AudioContext entsteht kein einziger Knoten
   (0 CPU, keine Autoplay-Fehler). opts: { muted, sfxVol, dist }. */
export function ringChurchBell(ctx, opts = {}) {
  const o = opts || {};
  if (o.muted) return { rang: false, strikes: 0 };
  if (!ctx || ctx.state !== 'running') return { rang: false, strikes: 0 };
  const sfx = zoneAudioSfxNorm(o.sfxVol);
  if (sfx <= 0) return { rang: false, strikes: 0 };
  const dist = Number(o.dist);
  const att = Number.isFinite(dist)
    ? Math.max(0.12, Math.min(1, 1 - dist / (CHURCH_BELL_RANGE_M * 1.15)))
    : 1;
  const C = CHURCH_BELL_CFG;
  const vol = 0.16 * sfx * att;
  try {
    const filter = ctx.createBiquadFilter();
    filter.type = 'lowpass';
    filter.frequency.value = 2400;
    const master = ctx.createGain();
    master.gain.value = 1;
    filter.connect(master);
    master.connect(ctx.destination);
    for (let s = 0; s < C.strikes; s++) {
      const t0 = ctx.currentTime + 0.03 + s * C.strikeGapSec;
      for (const [freq, peak, type] of C.partials) {
        const osc = ctx.createOscillator();
        const g = ctx.createGain();
        osc.type = type;
        osc.frequency.value = freq;
        g.gain.setValueAtTime(Math.max(0.0001, vol * peak), t0);
        g.gain.exponentialRampToValueAtTime(0.001, t0 + C.decaySec);
        osc.connect(g);
        g.connect(filter);
        osc.start(t0);
        osc.stop(t0 + C.decaySec + 0.05);
      }
    }
  } catch {
    return { rang: false, strikes: 0 };
  }
  return { rang: true, strikes: C.strikes };
}

/* ---- 3D-Bau (nur mit THREE, ohne DOM-Zwang) ---- */
function stdMat(color, roughness = 0.92, metalness = 0.02) {
  return new THREE.MeshStandardMaterial({ color, roughness, metalness });
}
const HM = {
  ground: stdMat(0x66784c), asphalt: stdMat(0x3d4043, 0.96), asphaltLight: stdMat(0x4a4d4f, 0.96),
  concrete: stdMat(0x9a9484), concreteDark: stdMat(0x7d786a), ballast: stdMat(0x6e675e),
  railMetal: stdMat(0xb8bcc2, 0.35, 0.85), guard: stdMat(0xa8adb5, 0.45, 0.6),
  water: new THREE.MeshStandardMaterial({ color: 0x3d6b6e, roughness: 0.18, metalness: 0.15 }),
  bank: stdMat(0x5d7a44), white: stdMat(0xf0ead8), redRoof: stdMat(0xa83c2a),
  roofDark: stdMat(0x4a4238), roofGrey: stdMat(0x6b7280), wallPlaster: stdMat(0xe3d5bd),
  wallBrick: stdMat(0xa86a52), wallBlue: stdMat(0x8fa3b8), dark: stdMat(0x2b2f2c),
  wood: stdMat(0x8a6a3d), hedge: stdMat(0x3f5a2e), trunk: stdMat(0x6b4f2a)
};
function boxMesh(parent, w, h, d, material, x, y, z, ry = 0) {
  const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), material);
  m.position.set(x, y, z);
  m.rotation.y = ry;
  m.receiveShadow = true;
  parent.add(m);
  return m;
}
function roadStrip(parent, x0, z0, x1, z1, width, y = 0.045, material = HM.asphalt) {
  const len = Math.hypot(x1 - x0, z1 - z0);
  const m = boxMesh(parent, width, 0.09, len, material, (x0 + x1) / 2, y, (z0 + z1) / 2, Math.atan2(x1 - x0, z1 - z0));
  m.castShadow = false;
  return m;
}
function signPanel(text, w, h, bg = '#262822', fg = '#f3e9cf') {
  let material;
  if (typeof document !== 'undefined' && document.createElement) {
    const c = document.createElement('canvas');
    c.width = 512;
    c.height = Math.max(64, Math.round(512 * h / w));
    const g = c.getContext('2d');
    g.fillStyle = bg;
    g.fillRect(0, 0, c.width, c.height);
    g.strokeStyle = fg;
    g.lineWidth = 7;
    g.strokeRect(9, 9, c.width - 18, c.height - 18);
    g.fillStyle = fg;
    g.font = `800 ${Math.round(c.height * 0.4)}px "Red Hat Display", Arial, sans-serif`;
    g.textAlign = 'center';
    g.textBaseline = 'middle';
    g.fillText(text, c.width / 2, c.height / 2 + 2, c.width - 36);
    const tex = new THREE.CanvasTexture(c);
    tex.colorSpace = THREE.SRGBColorSpace;
    tex.anisotropy = 4;
    material = new THREE.MeshBasicMaterial({ map: tex, side: THREE.DoubleSide });
  } else {
    material = new THREE.MeshBasicMaterial({ color: new THREE.Color(bg), side: THREE.DoubleSide });
  }
  return new THREE.Mesh(new THREE.PlaneGeometry(w, h), material);
}
function roadSign(parent, text, x, z, ry, w = 6.4, postSink = null) {
  const g = new THREE.Group();
  g.position.set(x, 0, z);
  g.rotation.y = ry;
  if (postSink) {
    postSink.push({ x, z, sy: 3.4 });
  } else {
    const post = new THREE.Mesh(new THREE.CylinderGeometry(0.09, 0.09, 3.4, 8), HM.guard);
    post.position.y = 1.7;
    g.add(post);
  }
  const panel = signPanel(text, w, w * 0.26, '#23406b', '#ffffff');
  panel.position.y = 3.3;
  panel.rotation.y = Math.PI / 2;
  g.add(panel);
  parent.add(g);
  return g;
}
/* Deutsche Schilder mit gestochen scharfen Canvas-Texturen (1024 px,
   Anisotropie 8): gelbes Ortsschild, gelber Richtungsweiser mit Pfeil
   und gruene H-Haltestellentafel mit Ortsname auf einem Paneel. */
function canvasPanel(w, h, canvasW, canvasH, fallbackColor, draw) {
  let material;
  if (typeof document !== 'undefined' && document.createElement) {
    const c = document.createElement('canvas');
    c.width = canvasW;
    c.height = canvasH;
    draw(c.getContext('2d'), canvasW, canvasH);
    const tex = new THREE.CanvasTexture(c);
    tex.colorSpace = THREE.SRGBColorSpace;
    tex.anisotropy = 8;
    material = new THREE.MeshBasicMaterial({ map: tex, side: THREE.DoubleSide });
  } else {
    material = new THREE.MeshBasicMaterial({ color: fallbackColor, side: THREE.DoubleSide });
  }
  return new THREE.Mesh(new THREE.PlaneGeometry(w, h), material);
}
function ortsschildPanel(text, sub, w = 5.4, h = 2.3) {
  return canvasPanel(w, h, 1024, 438, 0xffd800, (g, W, H) => {
    g.fillStyle = '#ffd800';
    g.fillRect(0, 0, W, H);
    g.strokeStyle = '#111111';
    g.lineWidth = 16;
    g.strokeRect(10, 10, W - 20, H - 20);
    g.fillStyle = '#111111';
    g.textAlign = 'center';
    g.textBaseline = 'middle';
    g.font = '900 190px "Red Hat Display", Arial, sans-serif';
    g.fillText(text, W / 2, 166);
    g.font = '700 82px "Red Hat Text", Arial, sans-serif';
    g.fillText(sub, W / 2, 332);
  });
}
function richtungPanel(text, w = 6.4, h = 1.6) {
  return canvasPanel(w, h, 1024, 256, 0xffd800, (g, W, H) => {
    g.fillStyle = '#ffd800';
    g.fillRect(0, 0, W, H);
    g.strokeStyle = '#111111';
    g.lineWidth = 14;
    g.strokeRect(9, 9, W - 18, H - 18);
    g.fillStyle = '#111111';
    g.textBaseline = 'middle';
    g.textAlign = 'left';
    g.font = '900 96px "Red Hat Display", Arial, sans-serif';
    g.fillText(text, 36, H / 2 + 4);
    g.beginPath();
    g.moveTo(872, 106);
    g.lineTo(936, 106);
    g.lineTo(936, 72);
    g.lineTo(992, 128);
    g.lineTo(936, 184);
    g.lineTo(936, 150);
    g.lineTo(872, 150);
    g.closePath();
    g.fill();
  });
}
/* Schilderbruecken-Tafel: gestochen scharfe 1024-px-Canvas-Textur,
   einzeilig mit Auto-Fit, gelb wie die Bundesstrassen-Wegweiser. */
function gantryPanel() {
  const G = HESEPE_GANTRY;
  return canvasPanel(G.panelW, G.panelH, G.canvasW, G.canvasH, 0xffd800, (g, W, H) => {
    g.fillStyle = '#ffd800';
    g.fillRect(0, 0, W, H);
    g.strokeStyle = '#111111';
    g.lineWidth = 16;
    g.strokeRect(10, 10, W - 20, H - 20);
    g.fillStyle = '#111111';
    g.textAlign = 'center';
    g.textBaseline = 'middle';
    let size = 92;
    g.font = `900 ${size}px "Red Hat Display", Arial, sans-serif`;
    while (size > 28 && g.measureText(G.text).width > W - 72) {
      size -= 4;
      g.font = `900 ${size}px "Red Hat Display", Arial, sans-serif`;
    }
    g.fillText(G.text, W / 2, H / 2 + 4, W - 64);
  });
}
function busStopPanel(label, w = 1.2, h = 1.85) {
  return canvasPanel(w, h, 512, 800, 0x1d7a52, (g, W, H) => {
    g.fillStyle = '#1d7a52';
    g.fillRect(0, 0, W, 512);
    g.strokeStyle = '#ffffff';
    g.lineWidth = 18;
    g.strokeRect(14, 14, W - 28, 512 - 28);
    g.fillStyle = '#ffffff';
    g.textAlign = 'center';
    g.textBaseline = 'middle';
    g.font = '900 330px "Red Hat Display", Arial, sans-serif';
    g.fillText('H', W / 2, 266);
    g.fillStyle = '#f4f1e6';
    g.fillRect(0, 512, W, H - 512);
    g.strokeStyle = '#111111';
    g.lineWidth = 10;
    g.strokeRect(8, 520, W - 16, H - 536);
    g.fillStyle = '#111111';
    g.font = '800 60px "Red Hat Display", Arial, sans-serif';
    const words = String(label).split(/\s+/).filter(Boolean);
    const lines = [];
    let line = '';
    for (const word of words) {
      const cand = line ? `${line} ${word}` : word;
      if (g.measureText(cand).width > 460 && line) { lines.push(line); line = word; }
      else line = cand;
    }
    if (line) lines.push(line);
    lines.forEach((ln, i) => g.fillText(ln, W / 2, 590 + i * 68));
  });
}
/* Flache Dreiecks-Helfer fuer das gemischte Haus-Modell (1 Draw-Call). */
function pushTri(pos, nor, col, a, b, c, color) {
  const ux = b[0] - a[0]; const uy = b[1] - a[1]; const uz = b[2] - a[2];
  const vx = c[0] - a[0]; const vy = c[1] - a[1]; const vz = c[2] - a[2];
  let nx = uy * vz - uz * vy; let ny = uz * vx - ux * vz; let nz = ux * vy - uy * vx;
  const l = Math.hypot(nx, ny, nz) || 1;
  nx /= l; ny /= l; nz /= l;
  for (const p of [a, b, c]) {
    pos.push(p[0], p[1], p[2]);
    nor.push(nx, ny, nz);
    col.push(color.r, color.g, color.b);
  }
}
function pushQuad(pos, nor, col, a, b, c, d, color) {
  pushTri(pos, nor, col, a, b, c, color);
  pushTri(pos, nor, col, a, c, d, color);
}
function houseGeometry() {
  const pos = []; const nor = []; const col = [];
  const wall = new THREE.Color(0xffffff);
  const roof = new THREE.Color(0x7a3a2c);
  const door = new THREE.Color(0x5a4630);
  const chim = new THREE.Color(0x9a6a52);
  const W2 = 4.6; const D2 = 3.6; const eaveY = 7.4; const ridgeY = 9.9; const ov = 0.45;
  // Wände
  pushQuad(pos, nor, col, [-W2, 0, D2], [W2, 0, D2], [W2, eaveY, D2], [-W2, eaveY, D2], wall);
  pushQuad(pos, nor, col, [W2, 0, -D2], [-W2, 0, -D2], [-W2, eaveY, -D2], [W2, eaveY, -D2], wall);
  pushQuad(pos, nor, col, [W2, 0, D2], [W2, 0, -D2], [W2, eaveY, -D2], [W2, eaveY, D2], wall);
  pushQuad(pos, nor, col, [-W2, 0, -D2], [-W2, 0, D2], [-W2, eaveY, D2], [-W2, eaveY, -D2], wall);
  // Giebel an den Stirnseiten (First läuft entlang X)
  pushTri(pos, nor, col, [W2, eaveY, -D2], [W2, eaveY, D2], [W2, ridgeY, 0], wall);
  pushTri(pos, nor, col, [-W2, eaveY, D2], [-W2, eaveY, -D2], [-W2, ridgeY, 0], wall);
  // Dachflächen mit Überstand (First entlang X bei Z=0)
  pushQuad(pos, nor, col, [-W2 - ov, eaveY - 0.12, D2 + ov], [W2 + ov, eaveY - 0.12, D2 + ov], [W2 + ov, ridgeY, 0], [-W2 - ov, ridgeY, 0], roof);
  pushQuad(pos, nor, col, [W2 + ov, eaveY - 0.12, -D2 - ov], [-W2 - ov, eaveY - 0.12, -D2 - ov], [-W2 - ov, ridgeY, 0], [W2 + ov, ridgeY, 0], roof);
  // Türfeld vorn (+Z)
  pushQuad(pos, nor, col, [1.1, 0.02, D2 + 0.03], [2.2, 0.02, D2 + 0.03], [2.2, 2.55, D2 + 0.03], [1.1, 2.55, D2 + 0.03], door);
  // Schornstein
  pushQuad(pos, nor, col, [-0.35, ridgeY - 0.4, -0.9], [0.35, ridgeY - 0.4, -0.9], [0.35, ridgeY + 0.9, -0.9], [-0.35, ridgeY + 0.9, -0.9], chim);
  pushQuad(pos, nor, col, [0.35, ridgeY - 0.4, -0.9], [0.35, ridgeY - 0.4, -0.2], [0.35, ridgeY + 0.9, -0.2], [0.35, ridgeY + 0.9, -0.9], chim);
  const geo = new THREE.BufferGeometry();
  geo.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
  geo.setAttribute('normal', new THREE.Float32BufferAttribute(nor, 3));
  geo.setAttribute('color', new THREE.Float32BufferAttribute(col, 3));
  return geo;
}

/* 16 schräge Kasernen-/Unterkunftsblocks im LAB-Campus (Pass 2).
   Alle liegen im Campus-Rechteck nordwestlich vom LAB, sodass Vorplatz
   und die fuenf Portal-Tueren im Dorf unberuehrt bleiben. */
export const CAMPUS_BARRACKS = [
  { x: -68, z: -52, ry: 0.5, len: 27 }, { x: -98, z: -78, ry: 0.5, len: 27 },
  { x: -58, z: -94, ry: 0.5, len: 24 }, { x: -124, z: -50, ry: 0.5, len: 24 },
  { x: -45, z: -68, ry: 0.5, len: 21 }, { x: -90, z: -114, ry: 0.5, len: 27 },
  { x: -138, z: -84, ry: 0.47, len: 24 }, { x: -154, z: -116, ry: 0.52, len: 21 },
  { x: -150, z: -38, ry: 0.5, len: 21 }, { x: -76, z: -130, ry: 0.48, len: 24 },
  { x: -116, z: -130, ry: 0.52, len: 24 }, { x: -58, z: -34, ry: 0.46, len: 21 },
  { x: -104, z: -32, ry: 0.5, len: 24 }, { x: -140, z: -60, ry: 0.5, len: 21 },
  { x: -40, z: -110, ry: 0.5, len: 21 }, { x: -118, z: -98, ry: 0.47, len: 21 }
];

/* ---- Grafik-Detail Pfeiler 23 (Web): Hesepe Dorf-Bolzplatz und
   Freiwillige Feuerwehr Hesepe als EINE Gruppe
   `hesepe-sport-feuerwehr-p23` (userData.isDynamicEffect = true,
   0 neue PointLights, statisches Welt-Budget unveraendert).
   Bolzplatz auf freier Dorf-Wiese zwischen Hauptstrasse (z = 32),
   B218 (z = 140) und B68 (x = 180): Mitte (128, 92), die komplette
   Flaeche inkl. Flutlichtmasten bleibt >= 20 m abseits jeder
   Fahrbahnkante, frei von Haeusern, Baeumen und Feldern.
   Feuerwehr auf freier Parzelle suedlich von Im Rehhagen und
   noerdlich der B218: Mitte (-168, 85), >= 35 m abseits der
   B218-Kante, ebenso frei von Haeusern, Baeumen und Feldern.
   Flutlichter folgen der Stunde (tags 0,2, ab 19:00 / vor 06:00
   warmweiss 2,4 ueber reines emissive), das blaue Einsatzlicht
   pulsiert sanft ueber elapsed - beides ohne PointLights. ---- */
export const SPORT_FEUERWEHR_P23_CFG = {
  pitch: {
    cx: 128, cz: 92, w: 40, d: 24, turfW: 44, turfD: 28,
    lineW: 0.18, lineLift: 0.055, turfTopY: 0.04,
    centreCircleR: 4.5, centreSpotR: 0.35,
    penaltyW: 14, penaltyD: 7,
    goalW: 6, goalH: 2.4, goalDepth: 1.6, goalPostR: 0.06
  },
  floodlight: {
    count: 4, height: 9, poleR: 0.14, headW: 1.9, headH: 0.7,
    lampsPerHead: 3, lampW: 0.42, lampH: 0.3,
    dayIntensity: 0.2, nightIntensity: 2.4,
    lampColor: 0xfff2cf, frameColor: 0x2e3236, poleColor: 0x3a4046
  },
  bench: { count: 2, seatW: 3.6, seatY: 0.45 },
  cornerFlag: { count: 4, height: 1.6, flagW: 0.5, flagH: 0.32, flagColor: 0xd92b1f },
  fire: {
    x: -168, z: 85, ry: 0,
    hallW: 16, hallD: 10, hallH: 5, doorW: 3.4, doorH: 3.2, doorColor: 0xc42420,
    towerW: 3.6, towerD: 3.6, towerH: 10, towerX: 9.8,
    forecourtW: 20, forecourtD: 9,
    hydrantX: 7, hydrantZ: 11, hydrantColor: 0xc42420,
    signText: 'FEUERWEHR HESEPE'
  },
  beacon: {
    color: 0x2b6bff, pulseBase: 1.6, pulseAmp: 1.2, pulseSpeed: 2.6,
    minIntensity: 0.4, maxIntensity: 2.8
  },
  minRoadClearM: 8
};
export const SPORT_FEUERWEHR_P23_LAYOUT = {
  pitch: {
    id: 'hesepe-bolzplatz', label: 'Hesepe Dorf-Bolzplatz',
    x: 128, z: 92, ry: 0, w: 40, d: 24,
    footprint: { hw: 24, hd: 17 }
  },
  goals: [
    { id: 'west', label: 'Fussballtor West', x: 108, z: 92, ry: Math.PI / 2 },
    { id: 'east', label: 'Fussballtor Ost', x: 148, z: 92, ry: -Math.PI / 2 }
  ],
  floodlights: [
    { id: 'nw', label: 'Flutlicht Nordwest', x: 104, z: 76 },
    { id: 'ne', label: 'Flutlicht Nordost', x: 152, z: 76 },
    { id: 'sw', label: 'Flutlicht Suedwest', x: 104, z: 108 },
    { id: 'se', label: 'Flutlicht Suedost', x: 152, z: 108 }
  ],
  benches: [
    { id: 'south-west', label: 'Zuschauerbank Suedwest', x: 119, z: 108, ry: Math.PI, footprintR: 1.9 },
    { id: 'south-east', label: 'Zuschauerbank Suedost', x: 137, z: 108, ry: Math.PI, footprintR: 1.9 }
  ],
  cornerFlags: [
    { id: 'nw', label: 'Eckfahne Nordwest', x: 108, z: 80 },
    { id: 'ne', label: 'Eckfahne Nordost', x: 148, z: 80 },
    { id: 'sw', label: 'Eckfahne Suedwest', x: 108, z: 104 },
    { id: 'se', label: 'Eckfahne Suedost', x: 148, z: 104 }
  ],
  fireStation: {
    id: 'hesepe-feuerwehr', label: 'Freiwillige Feuerwehr Hesepe',
    x: -168, z: 85, ry: 0,
    hallW: 16, hallD: 10, hallH: 5,
    footprint: { hw: 13, hd: 13 },
    obstacleR: 9
  },
  fireDoors: [
    { id: 'west', label: 'Feuerwehr-Rolltor West', x: -171.8, z: 90.08 },
    { id: 'east', label: 'Feuerwehr-Rolltor Ost', x: -164.2, z: 90.08 }
  ],
  hydrant: { id: 'vorplatz', label: 'Hydrant Feuerwehr-Vorplatz', x: -161, z: 96, footprintR: 0.55 }
};
export function sportFloodlightIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? SPORT_FEUERWEHR_P23_CFG.floodlight.nightIntensity
    : SPORT_FEUERWEHR_P23_CFG.floodlight.dayIntensity;
}
export function fireBeaconIntensityAt(elapsed) {
  const B = SPORT_FEUERWEHR_P23_CFG.beacon;
  const t = Number(elapsed);
  const s = Number.isFinite(t) ? Math.sin(t * B.pulseSpeed) : 0;
  return B.pulseBase + B.pulseAmp * s;
}
/* Bolzplatz (128, 92) und Feuerwehrhaus (-168, 85) als EINE Gruppe:
   jedes Teil steht exakt auf heightAt (Standard: groundHeightAt),
   die Untergruppen tragen kind/id/x/z/groundY in ihren userData.
   Flutlichtlampen (isFloodlightLamp) und Blaulicht (isFireBeacon)
   werden von updateSportFeuerwehrP23 ueber emissive gesteuert. */
export function createSportFeuerwehrP23(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = SPORT_FEUERWEHR_P23_CFG;
  const L = SPORT_FEUERWEHR_P23_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-sport-feuerwehr-p23';
  root.userData.isDynamicEffect = true;
  const steel = stdMat(0x3a4046, 0.45, 0.6);
  const darkSteel = stdMat(C.floodlight.frameColor, 0.5, 0.5);
  const whiteMat = stdMat(0xf5f2e6, 0.6, 0);
  const turfMat = stdMat(0x4d7a38, 0.95, 0);
  const woodMat = stdMat(0x8a6a3d, 0.85, 0);
  const netMat = new THREE.MeshStandardMaterial({
    color: 0xe8e8e8, roughness: 0.9, metalness: 0,
    transparent: true, opacity: 0.32, side: THREE.DoubleSide, depthWrite: false
  });
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  /* ----- Hesepe Dorf-Bolzplatz: Rasen, Linien, Mittelkreis ----- */
  const P = C.pitch;
  const pitchGy = hAt(L.pitch.x, L.pitch.z);
  const pitch = new THREE.Group();
  pitch.name = 'sportplatz-hesepe-bolzplatz';
  pitch.position.set(L.pitch.x, pitchGy, L.pitch.z);
  pitch.rotation.y = L.pitch.ry || 0;
  pitch.userData = {
    isSportFeuerwehrP23: true, kind: 'sportplatz', id: L.pitch.id,
    label: L.pitch.label, x: L.pitch.x, z: L.pitch.z, ry: L.pitch.ry || 0,
    groundY: pitchGy, w: P.w, d: P.d
  };
  root.add(pitch);
  const turf = part(pitch, P.turfW, P.turfTopY, P.turfD, turfMat, 0, P.turfTopY / 2, 0);
  turf.name = 'sport-pitch-turf';
  turf.castShadow = false;
  const lineY = P.lineLift;
  const line = (name, w, d, x, z) => {
    const m = part(pitch, w, 0.03, d, whiteMat, x, lineY, z);
    m.name = name;
    m.castShadow = false;
    return m;
  };
  line('sport-line-boundary-north', P.w + P.lineW, P.lineW, 0, -P.d / 2);
  line('sport-line-boundary-south', P.w + P.lineW, P.lineW, 0, P.d / 2);
  line('sport-line-boundary-west', P.lineW, P.d, -P.w / 2, 0);
  line('sport-line-boundary-east', P.lineW, P.d, P.w / 2, 0);
  line('sport-line-halfway', P.lineW, P.d, 0, 0);
  const ring = new THREE.Mesh(
    new THREE.RingGeometry(P.centreCircleR - P.lineW / 2, P.centreCircleR + P.lineW / 2, 40),
    whiteMat
  );
  ring.name = 'sport-line-centrecircle';
  ring.rotation.x = -Math.PI / 2;
  ring.position.set(0, lineY, 0);
  ring.receiveShadow = true;
  pitch.add(ring);
  const spot = cyl(pitch, P.centreSpotR, P.centreSpotR, 0.03, whiteMat, 0, lineY, 0, 16);
  spot.name = 'sport-line-centrespot';
  spot.castShadow = false;
  for (const side of [-1, 1]) {
    const tag = side < 0 ? 'west' : 'east';
    const gx = side * P.w / 2;
    const fx = side * (P.w / 2 - P.penaltyD);
    line(`sport-line-penalty-${tag}-front`, P.lineW, P.penaltyW, fx, 0);
    line(`sport-line-penalty-${tag}-north`, P.penaltyD, P.lineW, gx - side * P.penaltyD / 2, -P.penaltyW / 2);
    line(`sport-line-penalty-${tag}-south`, P.penaltyD, P.lineW, gx - side * P.penaltyD / 2, P.penaltyW / 2);
  }
  /* ----- 2 Fussballtore: Pfosten, Latte, Netzrahmen und Netz ----- */
  for (const def of L.goals) {
    const g = new THREE.Group();
    g.name = `sport-goal-${def.id}`;
    g.position.set(def.x - L.pitch.x, 0, def.z - L.pitch.z);
    g.rotation.y = def.ry;
    g.userData = {
      isSportFeuerwehrP23: true, kind: 'goal', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry, groundY: pitchGy
    };
    pitch.add(g);
    const postL = cyl(g, P.goalPostR, P.goalPostR, P.goalH, whiteMat, -P.goalW / 2, P.goalH / 2, 0, 10);
    postL.name = `sport-goal-${def.id}-post-left`;
    const postR = cyl(g, P.goalPostR, P.goalPostR, P.goalH, whiteMat, P.goalW / 2, P.goalH / 2, 0, 10);
    postR.name = `sport-goal-${def.id}-post-right`;
    const bar = cyl(g, P.goalPostR, P.goalPostR, P.goalW + 0.12, whiteMat, 0, P.goalH, 0, 10);
    bar.rotation.z = Math.PI / 2;
    bar.name = `sport-goal-${def.id}-crossbar`;
    for (const sx of [-1, 1]) {
      const sideTag = sx < 0 ? 'left' : 'right';
      const backPost = cyl(g, 0.04, 0.04, P.goalH, whiteMat, sx * P.goalW / 2, P.goalH / 2, -P.goalDepth, 8);
      backPost.name = `sport-goal-${def.id}-backpost-${sideTag}`;
      const railTop = cyl(g, 0.04, 0.04, P.goalDepth, whiteMat, sx * P.goalW / 2, P.goalH, -P.goalDepth / 2, 8);
      railTop.rotation.x = Math.PI / 2;
      railTop.name = `sport-goal-${def.id}-siderail-top-${sideTag}`;
      const railBot = cyl(g, 0.04, 0.04, P.goalDepth, whiteMat, sx * P.goalW / 2, 0.05, -P.goalDepth / 2, 8);
      railBot.rotation.x = Math.PI / 2;
      railBot.name = `sport-goal-${def.id}-siderail-bottom-${sideTag}`;
      const netSide = part(g, 0.04, P.goalH, P.goalDepth, netMat, sx * P.goalW / 2, P.goalH / 2, -P.goalDepth / 2);
      netSide.name = `sport-goal-${def.id}-net-side-${sideTag}`;
      netSide.castShadow = false;
    }
    const backBar = cyl(g, 0.04, 0.04, P.goalW, whiteMat, 0, 0.05, -P.goalDepth, 8);
    backBar.rotation.z = Math.PI / 2;
    backBar.name = `sport-goal-${def.id}-backbar-bottom`;
    const netBack = part(g, P.goalW, P.goalH, 0.04, netMat, 0, P.goalH / 2, -P.goalDepth);
    netBack.name = `sport-goal-${def.id}-net-back`;
    netBack.castShadow = false;
    const netTop = part(g, P.goalW, 0.04, P.goalDepth, netMat, 0, P.goalH, -P.goalDepth / 2);
    netTop.name = `sport-goal-${def.id}-net-top`;
    netTop.castShadow = false;
  }
  /* ----- 4 hohe Stahl-Flutlichtmasten mit Scheinwerferkoepfen ----- */
  const F = C.floodlight;
  const floodlightMaterials = [];
  for (const def of L.floodlights) {
    const lx = def.x - L.pitch.x;
    const lz = def.z - L.pitch.z;
    const g = new THREE.Group();
    g.name = `sport-floodlight-${def.id}`;
    g.position.set(lx, 0, lz);
    g.userData = {
      isSportFeuerwehrP23: true, kind: 'floodlight', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: pitchGy, height: F.height
    };
    pitch.add(g);
    const base = cyl(g, 0.42, 0.5, 0.35, darkSteel, 0, 0.175, 0, 12);
    base.name = `sport-floodlight-${def.id}-base`;
    const pole = cyl(g, F.poleR, F.poleR * 1.35, F.height, steel, 0, F.height / 2, 0, 12);
    pole.name = `sport-floodlight-${def.id}-pole`;
    const head = new THREE.Group();
    head.name = `sport-floodlight-${def.id}-head`;
    head.position.set(0, F.height - 0.25, 0);
    head.rotation.y = Math.atan2(-lx, -lz);
    g.add(head);
    const frame = part(head, F.headW, F.headH, 0.18, darkSteel, 0, 0, -0.06);
    frame.name = `sport-floodlight-${def.id}-frame`;
    const lampMat = new THREE.MeshStandardMaterial({
      color: 0x2b2b2b, emissive: F.lampColor, emissiveIntensity: F.dayIntensity,
      roughness: 0.4, metalness: 0.05
    });
    floodlightMaterials.push(lampMat);
    for (let li = 0; li < F.lampsPerHead; li++) {
      const off = (li - (F.lampsPerHead - 1) / 2) * (F.lampW + 0.22);
      const lamp = part(head, F.lampW, F.lampH, 0.08, lampMat, off, 0, 0.06);
      lamp.rotation.x = 0.32;
      lamp.castShadow = false;
      lamp.name = `sport-floodlight-${def.id}-lamp${li}`;
      lamp.userData = {
        isFloodlightLamp: true, kind: 'floodlightLamp', id: def.id, index: li,
        x: def.x, z: def.z, groundY: pitchGy
      };
    }
  }
  /* ----- 2 Zuschauer-Holzbaenke an der suedlichen Seitenlinie ----- */
  for (const def of L.benches) {
    const g = new THREE.Group();
    g.name = `sport-bench-${def.id}`;
    g.position.set(def.x - L.pitch.x, 0, def.z - L.pitch.z);
    g.rotation.y = def.ry;
    g.userData = {
      isSportFeuerwehrP23: true, kind: 'bench', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry, groundY: pitchGy
    };
    pitch.add(g);
    const seat = part(g, C.bench.seatW, 0.07, 0.55, woodMat, 0, C.bench.seatY, 0);
    seat.name = `sport-bench-${def.id}-seat`;
    [0.78, 0.98].forEach((by, bi) => {
      const back = part(g, C.bench.seatW, 0.15, 0.05, woodMat, 0, by, -0.3);
      back.rotation.x = -0.12;
      back.name = `sport-bench-${def.id}-back${bi}`;
    });
    let legIdx = 0;
    for (const sx of [-1.55, 1.55]) {
      for (const sz of [-0.18, 0.18]) {
        const leg = part(g, 0.09, C.bench.seatY, 0.09, steel, sx, C.bench.seatY / 2, sz);
        leg.name = `sport-bench-${def.id}-leg${legIdx}`;
        legIdx++;
      }
      const post = part(g, 0.09, 0.6, 0.09, steel, sx, 0.75, -0.3);
      post.rotation.x = -0.12;
      post.name = `sport-bench-${def.id}-backpost${sx < 0 ? '0' : '1'}`;
    }
    const foot = part(g, C.bench.seatW, 0.06, 0.62, steel, 0, 0.03, 0);
    foot.name = `sport-bench-${def.id}-footrail`;
  }
  /* ----- 4 Eckfahnen an den Platzecken ----- */
  const flagPoleMat = stdMat(0xf2c117, 0.55, 0.1);
  const flagMat = stdMat(C.cornerFlag.flagColor, 0.7, 0);
  for (const def of L.cornerFlags) {
    const g = new THREE.Group();
    g.name = `sport-cornerflag-${def.id}`;
    g.position.set(def.x - L.pitch.x, 0, def.z - L.pitch.z);
    g.userData = {
      isSportFeuerwehrP23: true, kind: 'cornerFlag', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: pitchGy
    };
    pitch.add(g);
    const pole = cyl(g, 0.03, 0.03, C.cornerFlag.height, flagPoleMat, 0, C.cornerFlag.height / 2, 0, 8);
    pole.name = `sport-cornerflag-${def.id}-pole`;
    const flag = part(g, C.cornerFlag.flagW, C.cornerFlag.flagH, 0.03, flagMat,
      C.cornerFlag.flagW / 2 + 0.02, C.cornerFlag.height - C.cornerFlag.flagH / 2 - 0.06, 0);
    flag.name = `sport-cornerflag-${def.id}-flag`;
    flag.castShadow = false;
    const knob = new THREE.Mesh(new THREE.SphereGeometry(0.06, 8, 6), flagMat);
    knob.name = `sport-cornerflag-${def.id}-knob`;
    knob.position.set(0, C.cornerFlag.height, 0);
    knob.castShadow = true;
    g.add(knob);
  }
  /* ----- Freiwillige Feuerwehr Hesepe: Geraetehaus, Tore, Turm ----- */
  const Fc = C.fire;
  const brickMat = stdMat(0xa8624a, 0.92, 0.01);
  const roofMat = stdMat(0x4a4238, 0.9, 0.05);
  const doorMat = stdMat(Fc.doorColor, 0.5, 0.15);
  const doorSlatMat = stdMat(0x9c1b17, 0.55, 0.15);
  const stripeMat = stdMat(0xf5f2e6, 0.5, 0);
  const darkGlassMat = stdMat(0x22303a, 0.25, 0.3);
  const fireGy = hAt(L.fireStation.x, L.fireStation.z);
  const fire = new THREE.Group();
  fire.name = 'feuerwehr-hesepe';
  fire.position.set(L.fireStation.x, fireGy, L.fireStation.z);
  fire.rotation.y = L.fireStation.ry || 0;
  fire.userData = {
    isSportFeuerwehrP23: true, kind: 'feuerwehr', id: L.fireStation.id,
    label: L.fireStation.label, x: L.fireStation.x, z: L.fireStation.z,
    ry: L.fireStation.ry || 0, groundY: fireGy,
    hallW: Fc.hallW, hallD: Fc.hallD, hallH: Fc.hallH
  };
  root.add(fire);
  const court = part(fire, Fc.forecourtW, 0.12, Fc.forecourtD, HM.concrete,
    0, 0.06, Fc.hallD / 2 + Fc.forecourtD / 2);
  court.name = 'fire-forecourt';
  court.castShadow = false;
  const skirt = part(fire, Fc.hallW + 0.2, 0.5, Fc.hallD + 0.2, HM.concreteDark, 0, 0.25, 0);
  skirt.name = 'fire-hall-skirt';
  const hall = part(fire, Fc.hallW, Fc.hallH, Fc.hallD, brickMat, 0, Fc.hallH / 2, 0);
  hall.name = 'fire-hall-body';
  const roofN = part(fire, Fc.hallW + 1, 0.18, 6.4, roofMat, 0, Fc.hallH + 0.62, -2.45);
  roofN.rotation.x = 0.44;
  roofN.name = 'fire-roof-north';
  const roofS = part(fire, Fc.hallW + 1, 0.18, 6.4, roofMat, 0, Fc.hallH + 0.62, 2.45);
  roofS.rotation.x = -0.44;
  roofS.name = 'fire-roof-south';
  const ridge = part(fire, Fc.hallW + 1, 0.22, 0.4, roofMat, 0, Fc.hallH + 1.32, 0);
  ridge.name = 'fire-roof-ridge';
  for (const sx of [-1, 1]) {
    const gab = part(fire, 0.25, 1.1, Fc.hallD - 1.2, brickMat, sx * (Fc.hallW / 2 - 0.12), Fc.hallH + 0.35, 0);
    gab.name = sx < 0 ? 'fire-gable-west' : 'fire-gable-east';
  }
  /* ----- 2 rote Feuerwehr-Rolltore mit weissen Warnstreifen ----- */
  for (const def of L.fireDoors) {
    const g = new THREE.Group();
    g.name = `fire-door-${def.id}`;
    g.position.set(def.x - L.fireStation.x, 0, Fc.hallD / 2 + 0.06);
    g.userData = {
      isSportFeuerwehrP23: true, kind: 'fireDoor', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: fireGy
    };
    fire.add(g);
    const panel = part(g, Fc.doorW, Fc.doorH, 0.14, doorMat, 0, Fc.doorH / 2 + 0.08, 0);
    panel.name = `fire-door-${def.id}-panel`;
    for (let si = 0; si < 4; si++) {
      const slat = part(g, Fc.doorW - 0.15, 0.07, 0.04, doorSlatMat, 0, 0.55 + si * 0.72, 0.09);
      slat.name = `fire-door-${def.id}-slat${si}`;
      slat.castShadow = false;
    }
    const stripeTop = part(g, Fc.doorW, 0.28, 0.05, stripeMat, 0, Fc.doorH - 0.05, 0.1);
    stripeTop.name = `fire-door-${def.id}-stripe-top`;
    stripeTop.castShadow = false;
    const stripeBot = part(g, Fc.doorW, 0.28, 0.05, stripeMat, 0, 0.32, 0.1);
    stripeBot.name = `fire-door-${def.id}-stripe-bottom`;
    stripeBot.castShadow = false;
    const handle = part(g, 0.7, 0.08, 0.06, darkSteel, 0, 1.35, 0.12);
    handle.name = `fire-door-${def.id}-handle`;
  }
  /* ----- Schildband FEUERWEHR HESEPE ueber den Toren ----- */
  const signBack = part(fire, 11, 1.25, 0.12, stdMat(0x8f1d18, 0.55, 0.1),
    0, 4.15, Fc.hallD / 2 + 0.08);
  signBack.name = 'fire-sign-band-back';
  const sign = canvasPanel(10.6, 1.05, 1024, 128, 0xc42420, (ctx, Wp, Hp) => {
    ctx.fillStyle = '#c42420';
    ctx.fillRect(0, 0, Wp, Hp);
    ctx.fillStyle = '#ffffff';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.font = '900 72px "Red Hat Display", Arial, sans-serif';
    ctx.fillText(Fc.signText, Wp / 2, Hp / 2 + 2);
  });
  sign.name = 'fire-sign-band';
  sign.position.set(0, 4.15, Fc.hallD / 2 + 0.16);
  fire.add(sign);
  /* ----- Blaues Einsatzlicht: pulsiert nur ueber emissive ----- */
  const beaconMat = new THREE.MeshStandardMaterial({
    color: 0x10204d, emissive: C.beacon.color, emissiveIntensity: C.beacon.pulseBase,
    roughness: 0.35, metalness: 0.05
  });
  const beaconBase = cyl(fire, 0.16, 0.2, 0.14, darkSteel, 0, 4.82, Fc.hallD / 2 + 0.18, 12);
  beaconBase.name = 'fire-beacon-base';
  const beacon = new THREE.Mesh(new THREE.SphereGeometry(0.21, 14, 10), beaconMat);
  beacon.name = 'fire-beacon-dome';
  beacon.position.set(0, 5.02, Fc.hallD / 2 + 0.18);
  beacon.scale.set(1, 0.78, 1);
  beacon.castShadow = false;
  beacon.userData = {
    isFireBeacon: true, kind: 'fireBeacon', id: 'einsatz',
    x: L.fireStation.x, z: L.fireStation.z + Fc.hallD / 2 + 0.18, groundY: fireGy
  };
  fire.add(beacon);
  for (const wx of [-6.8, 6.8]) {
    const win = part(fire, 1.6, 1.1, 0.08, darkGlassMat, wx, 3.6, Fc.hallD / 2 + 0.04);
    win.name = wx < 0 ? 'fire-window-west' : 'fire-window-east';
    win.castShadow = false;
  }
  const staffDoor = part(fire, 1.1, 2.2, 0.1, darkSteel, -Fc.hallW / 2 + 0.8, 1.1, Fc.hallD / 2 + 0.05);
  staffDoor.name = 'fire-staff-door';
  /* ----- Schlauchturm mit Dach-Sirene am Ostende der Halle ----- */
  const towerG = new THREE.Group();
  towerG.name = 'fire-hose-tower';
  towerG.position.set(Fc.towerX, 0, 0);
  towerG.userData = {
    isSportFeuerwehrP23: true, kind: 'hoseTower', id: 'schlauchturm',
    label: 'Schlauchturm', x: L.fireStation.x + Fc.towerX, z: L.fireStation.z,
    groundY: fireGy
  };
  fire.add(towerG);
  const towerBody = part(towerG, Fc.towerW, Fc.towerH, Fc.towerD, brickMat, 0, Fc.towerH / 2, 0);
  towerBody.name = 'fire-tower-body';
  const cornice = part(towerG, Fc.towerW + 0.5, 0.35, Fc.towerD + 0.5, HM.concrete, 0, Fc.towerH + 0.17, 0);
  cornice.name = 'fire-tower-cornice';
  const cap = new THREE.Mesh(new THREE.ConeGeometry(2.75, 1.9, 4), roofMat);
  cap.name = 'fire-tower-cap';
  cap.position.set(0, Fc.towerH + 1.3, 0);
  cap.rotation.y = Math.PI / 4;
  cap.castShadow = true;
  towerG.add(cap);
  for (let wi = 0; wi < 3; wi++) {
    const tw = part(towerG, 0.95, 1.25, 0.08, darkGlassMat, 0, 2.6 + wi * 2.7, Fc.towerD / 2 + 0.04);
    tw.name = `fire-tower-window${wi}`;
    tw.castShadow = false;
  }
  const sirenBase = part(towerG, 0.55, 0.4, 0.55, darkSteel, 0, Fc.towerH + 0.55, Fc.towerD / 2 + 0.1);
  sirenBase.name = 'fire-siren-base';
  const horn = new THREE.Mesh(new THREE.ConeGeometry(0.42, 1.15, 14), stdMat(0xb8bcc2, 0.35, 0.7));
  horn.name = 'fire-siren-horn';
  horn.position.set(0, Fc.towerH + 0.62, Fc.towerD / 2 + 0.75);
  horn.rotation.x = -Math.PI / 2;
  horn.castShadow = true;
  towerG.add(horn);
  /* ----- Roter Hydrant auf dem Vorplatz ----- */
  const hydG = new THREE.Group();
  hydG.name = 'fire-hydrant';
  hydG.position.set(Fc.hydrantX, 0.12, Fc.hydrantZ);
  hydG.userData = {
    isSportFeuerwehrP23: true, kind: 'hydrant', id: L.hydrant.id,
    label: L.hydrant.label, x: L.hydrant.x, z: L.hydrant.z, groundY: fireGy
  };
  fire.add(hydG);
  const hydMat = stdMat(Fc.hydrantColor, 0.45, 0.2);
  const flange = cyl(hydG, 0.3, 0.34, 0.12, hydMat, 0, 0.06, 0, 14);
  flange.name = 'fire-hydrant-flange';
  const hydBody = cyl(hydG, 0.21, 0.24, 0.62, hydMat, 0, 0.43, 0, 14);
  hydBody.name = 'fire-hydrant-body';
  const dome = new THREE.Mesh(new THREE.SphereGeometry(0.22, 14, 10), hydMat);
  dome.name = 'fire-hydrant-dome';
  dome.position.set(0, 0.78, 0);
  dome.scale.set(1, 0.72, 1);
  dome.castShadow = true;
  hydG.add(dome);
  for (const sx of [-1, 1]) {
    const hcap = cyl(hydG, 0.09, 0.09, 0.16, hydMat, sx * 0.26, 0.5, 0, 10);
    hcap.rotation.z = Math.PI / 2;
    hcap.name = sx < 0 ? 'fire-hydrant-cap-west' : 'fire-hydrant-cap-east';
  }
  const nut = cyl(hydG, 0.07, 0.07, 0.12, darkSteel, 0, 0.95, 0, 6);
  nut.name = 'fire-hydrant-nut';
  root.userData.goalCount = L.goals.length;
  root.userData.floodlightCount = L.floodlights.length;
  root.userData.floodlightMaterials = floodlightMaterials;
  root.userData.lampMaterials = floodlightMaterials;
  root.userData.benchCount = L.benches.length;
  root.userData.cornerFlagCount = L.cornerFlags.length;
  root.userData.fireDoorCount = L.fireDoors.length;
  root.userData.hoseTowerCount = 1;
  root.userData.hydrantCount = 1;
  root.userData.beaconMaterial = beaconMat;
  root.userData.pitchId = L.pitch.id;
  root.userData.fireStationId = L.fireStation.id;
  return root;
}
/* Schaltet Flutlichter (tags 0,2, abends/nachts 2,4) und das blaue
   Einsatzlicht (sanfter Puls zwischen 0,4 und 2,8) ueber reines
   emissive um - 0 neue PointLights. Ohne Baum: Zaehler 0, die
   Intensitaeten trotzdem als reine Regeln zurueckgegeben. */
export function updateSportFeuerwehrP23(p23, hour, elapsed) {
  const floodlightIntensity = sportFloodlightIntensityAt(hour);
  const beaconIntensity = fireBeaconIntensityAt(elapsed);
  let floodlights = 0;
  if (p23 && typeof p23.traverse === 'function') {
    p23.traverse((o) => {
      if (!o || !o.userData || !o.material || !('emissiveIntensity' in o.material)) return;
      if (o.userData.isFloodlightLamp) {
        o.material.emissiveIntensity = floodlightIntensity;
        floodlights++;
      }
      if (o.userData.isFireBeacon) {
        o.material.emissiveIntensity = beaconIntensity;
      }
    });
  }
  return { floodlights, floodlightIntensity, beaconIntensity };
}
/* ---- Grafik-Detail Pfeiler 25 (Web): historische Niedersachsen-
   Hollaendermuehle mit langsam drehenden Fluegeln, Holz-Saegewerk /
   Forst-Unterstand und 5 hoelzerne Wanderweg- & Radweg-Weisern als
   EINE Gruppe `hesepe-windmill-mill-p25`
   (userData.isDynamicEffect = true, 0 neue PointLights, statisches
   Welt-Budget unveraendert).
   Windmuehle auf freier Anhoehe suedwestlich der Felder: Mitte
   (320, 320), >= 10 m abseits aller Strassen, Haeuser, Windpark,
   Bolzplatz (128, 92) und Feuerwehr (-168, 85). Roter Klinker-Turm
   mit umlaufender Holz-Galerie, dunkler Kappe und 4 grossen
   Gitter-Fluegeln an drehbarer Nabe: updateWindmillMillP25 dreht
   sanft mit 0,45 rad/s (NaN-sicher) und schaltet das warme
   Muehlenfenster tags 0,2 / abends+nachts 2,0 (hour >= 19 || < 6).
   Saegewerk am Waldrand suedwestlich: Mitte (-230, 170), offenes
   Holzdach auf 4 Pfosten, 2 Baumstamm-Buendel, Bretterstapel und
   gelbes Forst-Hinweisschild, >= 10 m abseits aller Strassen und
   Gebaeude. 5 Wanderwegweiser an markanten Weggabelungen,
   >= 4,5 m von jeder Fahrbahnmitte (HESEPE_ROADS). ---- */
export const WINDMILL_MILL_P25_CFG = {
  windmill: {
    x: 320, z: 320, ry: -2.2,
    towerH: 14, towerBaseR: 3.4, towerTopR: 2.3, towerSeg: 18,
    plinthR: 4.1, plinthH: 0.7,
    bandYs: [3.6, 10.4], bandH: 0.38, bandOver: 0.07,
    galleryY: 7.2, galleryR: 5.2, galleryDeckT: 0.18, galleryRailH: 1.0,
    galleryPosts: 16, galleryBrackets: 8,
    capR: 2.95, capH: 3.1, capSkirtH: 0.55,
    hubY: 11.7, hubZ: 5.6, hubR: 0.55, hubLen: 1.5,
    doorW: 1.3, doorH: 2.4,
    obstacleR: 5, footprint: { hw: 12, hd: 12 }
  },
  rotor: {
    bladeCount: 4, speed: 0.45, phase: 0.4,
    tipR: 9.2, latticeRoot: 1.5, latticeTip: 8.7, latticeW: 1.9,
    sailBars: 5, sparLen: 10.4, sparW: 0.26, sparT: 0.2, sparDrop: 1.0
  },
  window: {
    w: 1.05, h: 1.45, y: 9.3, frameW: 1.35, frameH: 1.75,
    dayIntensity: 0.2, nightIntensity: 2.0, emissive: 0xffb45c, color: 0x3a2c1c
  },
  sawmill: {
    x: -230, z: 170, ry: 0.35,
    postH: 2.9, roofW: 7.4, roofD: 5.2, roofTilt: 0.14, roofY: 3.18,
    postX: 2.7, postZ: 1.9,
    logBundles: 2, logsPerBundle: 3, logLen: 3.4, logR: 0.21,
    boardLayers: 3, boardsPerLayer: 3, boardLen: 3.2,
    signTitle: 'FORST \u00b7 S\u00c4GEWERK',
    obstacleR: 4, footprint: { hw: 7, hd: 6 }
  },
  waymarker: {
    postH: 2.7, postW: 0.16,
    armW: 1.9, armH: 0.34, armY1: 2.32, armY2: 1.94,
    title: 'BRAMSCHE 4 KM', sub: 'HESEPE', minRoadCentreM: 4.5
  },
  minRoadClearM: 10
};
export const WINDMILL_MILL_P25_LAYOUT = {
  windmill: {
    id: 'hesepe-windmuehle', label: 'Niedersachsen-Hollaender-Windmuehle Hesepe',
    x: 320, z: 320, ry: -2.2, obstacleR: 5, footprint: { hw: 12, hd: 12 }
  },
  sawmill: {
    id: 'forst-saegewerk', label: 'Holz-Saegewerk / Forst-Unterstand',
    x: -230, z: 170, ry: 0.35, obstacleR: 4, footprint: { hw: 7, hd: 6 }
  },
  waymarkers: [
    { id: 'lab', label: 'Wanderwegweiser LAB', x: 8, z: 26, ry: 0.6 },
    { id: 'anschluss', label: 'Wanderwegweiser Anschlussstelle B68/B218', x: 166, z: 152, ry: -0.8 },
    { id: 'ortskern-west', label: 'Wanderwegweiser B68 Ortskern West', x: 192, z: 24, ry: 0.9 },
    { id: 'bahnhof', label: 'Wanderwegweiser Bahnhof Hesepe', x: 348, z: 24, ry: -1.2 },
    { id: 'rehhagen', label: 'Wanderwegweiser Im Rehhagen / B68', x: 170, z: -52, ry: 1.4 }
  ]
};
export function windmillWindowIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? WINDMILL_MILL_P25_CFG.window.nightIntensity
    : WINDMILL_MILL_P25_CFG.window.dayIntensity;
}
function windmillStepSec(dt) {
  const d = Number(dt);
  return Number.isFinite(d) ? Math.max(0, d) : 0;
}
/* Windmuehle (320, 320), Saegewerk (-230, 170) und 5 Wegweiser als
   EINE Gruppe: jedes Teil steht exakt auf heightAt (Standard:
   groundHeightAt), die Untergruppen tragen kind/id/x/z/groundY in
   ihren userData. Die Nabe (isWindmillRotor) und das warme
   Muehlenfenster (isWindmillWindow) werden von
   updateWindmillMillP25 gesteuert - 0 neue PointLights. */
export function createWindmillMillP25(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = WINDMILL_MILL_P25_CFG;
  const L = WINDMILL_MILL_P25_LAYOUT;
  const Wm = C.windmill;
  const R = C.rotor;
  const root = new THREE.Group();
  root.name = 'hesepe-windmill-mill-p25';
  root.userData.isDynamicEffect = true;
  const brickMat = stdMat(0xa34a38, 0.92, 0.01);
  const stoneMat = stdMat(0xd8c9a8, 0.95, 0);
  const woodDark = stdMat(0x5a4630, 0.9, 0);
  const woodMat = stdMat(0x8a6a3d, 0.85, 0);
  const woodLight = stdMat(0xa87f4e, 0.85, 0);
  const capMat = stdMat(0x37312a, 0.85, 0.05);
  const darkGlassMat = stdMat(0x22303a, 0.3, 0.2);
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  /* ----- Historische Hollaendermuehle: Klinkerturm, Galerie, Kappe ----- */
  const windGy = hAt(L.windmill.x, L.windmill.z);
  const baseY = Wm.plinthH - 0.3;
  const topY = baseY + Wm.towerH;
  const rAt = (y) => {
    const t = Math.max(0, Math.min(1, (y - baseY) / Wm.towerH));
    return Wm.towerBaseR + (Wm.towerTopR - Wm.towerBaseR) * t;
  };
  const mill = new THREE.Group();
  mill.name = 'windmuehle-hesepe';
  mill.position.set(L.windmill.x, windGy, L.windmill.z);
  mill.rotation.y = L.windmill.ry || 0;
  mill.userData = {
    isWindmillMillP25: true, kind: 'windmill', id: L.windmill.id, label: L.windmill.label,
    x: L.windmill.x, z: L.windmill.z, ry: L.windmill.ry || 0, groundY: windGy, towerH: Wm.towerH
  };
  root.add(mill);
  cyl(mill, Wm.plinthR, Wm.plinthR + 0.3, Wm.plinthH, stoneMat, 0, Wm.plinthH / 2, 0, 18)
    .name = 'windmill-plinth';
  cyl(mill, Wm.towerTopR, Wm.towerBaseR, Wm.towerH, brickMat, 0, baseY + Wm.towerH / 2, 0, Wm.towerSeg)
    .name = 'windmill-tower';
  Wm.bandYs.forEach((by, bi) => {
    cyl(mill, rAt(by) + Wm.bandOver, rAt(by) + Wm.bandOver, Wm.bandH, stoneMat, 0, by, 0, Wm.towerSeg)
      .name = `windmill-band-${bi}`;
  });
  /* Umlaufende Holz-Galerie: Deck, Gel├ñnderringe, Pfosten, St├╝tzen. */
  cyl(mill, Wm.galleryR, Wm.galleryR - 0.15, Wm.galleryDeckT, woodDark, 0, Wm.galleryY, 0, 24)
    .name = 'windmill-gallery-deck';
  const rim = new THREE.Mesh(new THREE.TorusGeometry(Wm.galleryR - 0.02, 0.07, 8, 36), woodDark);
  rim.name = 'windmill-gallery-rim';
  rim.rotation.x = Math.PI / 2;
  rim.position.set(0, Wm.galleryY + Wm.galleryDeckT / 2, 0);
  rim.castShadow = true;
  mill.add(rim);
  for (let i = 0; i < Wm.galleryPosts; i++) {
    const a = (i / Wm.galleryPosts) * Math.PI * 2;
    const rr = Wm.galleryR - 0.12;
    part(mill, 0.09, Wm.galleryRailH, 0.09, woodMat,
      Math.cos(a) * rr, Wm.galleryY + Wm.galleryDeckT / 2 + Wm.galleryRailH / 2, Math.sin(a) * rr)
      .name = `windmill-gallery-post-${i}`;
  }
  const railTop = new THREE.Mesh(new THREE.TorusGeometry(Wm.galleryR - 0.12, 0.05, 8, 36), woodMat);
  railTop.name = 'windmill-gallery-rail-top';
  railTop.rotation.x = Math.PI / 2;
  railTop.position.set(0, Wm.galleryY + Wm.galleryDeckT / 2 + Wm.galleryRailH, 0);
  railTop.castShadow = true;
  mill.add(railTop);
  const railMid = new THREE.Mesh(new THREE.TorusGeometry(Wm.galleryR - 0.12, 0.035, 8, 36), woodMat);
  railMid.name = 'windmill-gallery-rail-mid';
  railMid.rotation.x = Math.PI / 2;
  railMid.position.set(0, Wm.galleryY + Wm.galleryDeckT / 2 + Wm.galleryRailH * 0.55, 0);
  railMid.castShadow = true;
  mill.add(railMid);
  for (let i = 0; i < Wm.galleryBrackets; i++) {
    const bg = new THREE.Group();
    bg.name = `windmill-bracketgroup-${i}`;
    bg.rotation.y = (i / Wm.galleryBrackets) * Math.PI * 2;
    mill.add(bg);
    const br = part(bg, 0.12, 2.4, 0.12, woodDark, 3.9, Wm.galleryY - 0.7, 0);
    br.rotation.z = 0.7;
    br.name = `windmill-gallery-bracket-${i}`;
  }
  /* Dunkle Kappe mit Schurz, Kuppel und Dachknauf. */
  cyl(mill, Wm.capR + 0.12, Wm.capR + 0.3, Wm.capSkirtH, capMat, 0, topY + Wm.capSkirtH / 2 - 0.1, 0, 18)
    .name = 'windmill-cap-skirt';
  const domeY = topY + Wm.capSkirtH - 0.2;
  const dome = new THREE.Mesh(
    new THREE.SphereGeometry(Wm.capR, 20, 12, 0, Math.PI * 2, 0, Math.PI / 2), capMat);
  dome.name = 'windmill-cap-dome';
  dome.position.set(0, domeY, 0);
  dome.scale.set(1, Wm.capH / Wm.capR, 1);
  dome.castShadow = true;
  mill.add(dome);
  const domeTopY = domeY + Wm.capH;
  cyl(mill, 0.05, 0.05, 1.1, woodDark, 0, domeTopY + 0.3, 0, 8).name = 'windmill-cap-finial-rod';
  const finial = new THREE.Mesh(new THREE.SphereGeometry(0.16, 10, 8), woodDark);
  finial.name = 'windmill-cap-finial-ball';
  finial.position.set(0, domeTopY + 0.82, 0);
  finial.castShadow = true;
  mill.add(finial);
  /* Heckbalken von der Kappe zurueck auf die Galerie. */
  const tail = part(mill, 0.18, 7.4, 0.22, woodDark, 0, 10.75, -3.8);
  tail.rotation.x = 0.335;
  tail.name = 'windmill-tailpole';
  /* Eingangstuer an der Front (+Z lokal) mit Sandstein-Tritt. */
  part(mill, Wm.doorW, Wm.doorH, 0.14, woodDark, 0, baseY + Wm.doorH / 2, rAt(baseY + 1.2) + 0.04)
    .name = 'windmill-door';
  part(mill, 1.7, 0.18, 0.7, stoneMat, 0, 0.09, rAt(baseY + 0.2) + 0.35).name = 'windmill-doorstep';
  /* Galerie-Tuer an der Front auf Deckhoehe. */
  part(mill, 1.0, 2.0, 0.12, woodDark, 0, Wm.galleryY + 1.0, rAt(Wm.galleryY + 1.0) + 0.05)
    .name = 'windmill-gallery-door';
  /* 2 kleine dunkle Seitenfenster. */
  part(mill, 0.85, 1.15, 0.1, darkGlassMat, rAt(5.2) + 0.03, 5.2, 0, Math.PI / 2)
    .name = 'windmill-sidewindow-a';
  part(mill, 0.85, 1.15, 0.1, darkGlassMat, -(rAt(5.2) + 0.03), 5.2, 0, -Math.PI / 2)
    .name = 'windmill-sidewindow-b';
  /* Warm leuchtendes Hauptfenster ueber der Galerie (nur emissive). */
  const Win = C.window;
  const winZ = rAt(Win.y);
  part(mill, Win.frameW, Win.frameH, 0.14, woodDark, 0, Win.y, winZ + 0.05).name = 'windmill-window-frame';
  const windowMat = new THREE.MeshStandardMaterial({
    color: Win.color, emissive: Win.emissive, emissiveIntensity: Win.dayIntensity,
    roughness: 0.4, metalness: 0
  });
  const pane = part(mill, Win.w, Win.h, 0.1, windowMat, 0, Win.y, winZ + 0.1);
  pane.name = 'windmill-window-pane';
  pane.castShadow = false;
  pane.userData = {
    isWindmillWindow: true, kind: 'millWindow', id: 'hauptfenster',
    x: L.windmill.x, z: L.windmill.z, groundY: windGy
  };
  part(mill, 0.07, Win.h, 0.04, woodDark, 0, Win.y, winZ + 0.17).name = 'windmill-window-muntin-v';
  part(mill, Win.w, 0.07, 0.04, woodDark, 0, Win.y, winZ + 0.17).name = 'windmill-window-muntin-h';
  part(mill, Win.frameW + 0.2, 0.12, 0.24, stoneMat, 0, Win.y - Win.frameH / 2 - 0.02, winZ + 0.08)
    .name = 'windmill-window-sill';
  /* Nabenbalken und Stuetze: die Fluegelebene (hubZ) liegt ausserhalb
     der Galerie (galleryR), damit kein Fluegel das Deck streift. */
  part(mill, 0.4, 0.4, 3.2, woodDark, 0, Wm.hubY, 3.6).name = 'windmill-hub-beam';
  part(mill, 0.14, 4.4, 0.14, woodDark, 0, Wm.galleryY + 2.2, Wm.galleryR - 0.05)
    .name = 'windmill-hub-post';
  /* Drehbare Nabe mit 4 grossen Gitter-Fluegeln (Rotor um lokale Z). */
  const rotor = new THREE.Group();
  rotor.name = 'windmill-rotor';
  rotor.position.set(0, Wm.hubY, Wm.hubZ);
  rotor.rotation.z = R.phase;
  rotor.userData = {
    isWindmillRotor: true, kind: 'rotor', id: 'fluegelkreuz',
    x: L.windmill.x, z: L.windmill.z, groundY: windGy,
    bladeCount: R.bladeCount, speed: R.speed
  };
  mill.add(rotor);
  const hub = cyl(rotor, Wm.hubR, Wm.hubR, Wm.hubLen, woodDark, 0, 0, 0.2, 14);
  hub.rotation.x = Math.PI / 2;
  hub.name = 'windmill-hub';
  const nose = new THREE.Mesh(new THREE.ConeGeometry(0.42, 0.7, 14), woodMat);
  nose.name = 'windmill-hub-nose';
  nose.rotation.x = Math.PI / 2;
  nose.position.set(0, 0, 0.2 + Wm.hubLen / 2 + 0.3);
  nose.castShadow = true;
  rotor.add(nose);
  const latticeLen = R.latticeTip - R.latticeRoot;
  const latticeC = (R.latticeRoot + R.latticeTip) / 2;
  for (let k = 0; k < R.bladeCount; k++) {
    const bg = new THREE.Group();
    bg.name = `windmill-blade-${k}`;
    bg.rotation.z = k * Math.PI / 2;
    bg.userData = {
      isWindmillBlade: true, kind: 'blade', index: k,
      x: L.windmill.x, z: L.windmill.z, groundY: windGy
    };
    rotor.add(bg);
    part(bg, R.sparW, R.sparLen, R.sparT, woodDark, 0, R.sparLen / 2 - R.sparDrop, 0)
      .name = `windmill-blade-${k}-spar`;
    part(bg, 0.13, latticeLen, 0.12, woodMat, 0.32, latticeC, -0.02)
      .name = `windmill-blade-${k}-rail-inner`;
    part(bg, 0.13, latticeLen, 0.12, woodMat, R.latticeW - 0.06, latticeC, -0.02)
      .name = `windmill-blade-${k}-rail-outer`;
    for (let j = 0; j < R.sailBars; j++) {
      const by = R.latticeRoot + latticeLen * ((j + 0.5) / R.sailBars);
      part(bg, R.latticeW, 0.15, 0.09, woodLight, R.latticeW / 2 + 0.1, by, -0.02)
        .name = `windmill-blade-${k}-bar-${j}`;
    }
  }
  /* ----- Holz-Saegewerk / Forst-Unterstand am Waldrand ----- */
  const Sm = C.sawmill;
  const sawGy = hAt(L.sawmill.x, L.sawmill.z);
  const saw = new THREE.Group();
  saw.name = 'saegewerk-forst';
  saw.position.set(L.sawmill.x, sawGy, L.sawmill.z);
  saw.rotation.y = L.sawmill.ry || 0;
  saw.userData = {
    isWindmillMillP25: true, kind: 'sawmill', id: L.sawmill.id, label: L.sawmill.label,
    x: L.sawmill.x, z: L.sawmill.z, ry: L.sawmill.ry || 0, groundY: sawGy,
    postH: Sm.postH, roofW: Sm.roofW, roofD: Sm.roofD
  };
  root.add(saw);
  const barkMat = stdMat(0x6b4f2a, 0.95, 0);
  const cutMat = stdMat(0xd9b98a, 0.9, 0);
  const boardMat = stdMat(0xb08a58, 0.9, 0);
  const roofMatS = stdMat(0x6e5636, 0.95, 0);
  let postIdx = 0;
  for (const sx of [-Sm.postX, Sm.postX]) {
    for (const sz of [-Sm.postZ, Sm.postZ]) {
      part(saw, 0.22, Sm.postH, 0.22, woodDark, sx, Sm.postH / 2, sz)
        .name = `sawmill-post-${postIdx}`;
      postIdx++;
    }
  }
  part(saw, Sm.roofW - 0.6, 0.16, 0.18, woodDark, 0, Sm.postH - 0.1, Sm.postZ)
    .name = 'sawmill-beam-front';
  part(saw, Sm.roofW - 0.6, 0.16, 0.18, woodDark, 0, Sm.postH - 0.1, -Sm.postZ)
    .name = 'sawmill-beam-back';
  [-2.4, 0, 2.4].forEach((rx, ri) => {
    const rafter = part(saw, 0.14, 0.12, Sm.roofD + 0.3, woodMat, rx, Sm.roofY - 0.16, 0);
    rafter.rotation.x = Sm.roofTilt;
    rafter.name = `sawmill-rafter-${ri}`;
  });
  /* Offenes Holzdach: eine geneigte Platte ueber den 4 Pfosten. */
  const sawRoof = part(saw, Sm.roofW, 0.1, Sm.roofD, roofMatS, 0, Sm.roofY, 0);
  sawRoof.rotation.x = Sm.roofTilt;
  sawRoof.name = 'sawmill-roof';
  /* 2 Baumstamm-Buendel: je 3 Staemme mit hellen Schnittflaechen. */
  const bundleDefs = [
    { x: -1.7, z: 1.0, ry: 0.12 },
    { x: 1.8, z: -1.1, ry: -0.18 }
  ];
  bundleDefs.forEach((bd, bi) => {
    const bg2 = new THREE.Group();
    bg2.name = `sawmill-bundle-${bi}`;
    bg2.position.set(bd.x, 0, bd.z);
    bg2.rotation.y = bd.ry;
    bg2.userData = {
      isWindmillMillP25: true, kind: 'logBundle', id: `buendel-${bi + 1}`,
      x: L.sawmill.x + bd.x, z: L.sawmill.z + bd.z, groundY: sawGy, bundle: bi
    };
    saw.add(bg2);
    const spots = [
      [0, Sm.logR, -0.23], [0, Sm.logR, 0.23], [0, Sm.logR + 0.37, 0]
    ];
    spots.forEach((sp, li) => {
      const log = cyl(bg2, Sm.logR, Sm.logR, Sm.logLen, barkMat, sp[0], sp[1], sp[2], 10);
      log.rotation.z = Math.PI / 2;
      log.name = `sawmill-log-${bi}-${li}`;
      for (const endTag of ['a', 'b']) {
        const ex = endTag === 'a' ? Sm.logLen / 2 + 0.01 : -(Sm.logLen / 2 + 0.01);
        const capEnd = cyl(bg2, Sm.logR - 0.02, Sm.logR - 0.02, 0.06, cutMat, ex, sp[1], sp[2], 10);
        capEnd.rotation.z = Math.PI / 2;
        capEnd.name = `sawmill-logend-${bi}-${li}-${endTag}`;
      }
    });
  });
  /* Bretterstapel: 3 Lagen zu je 3 Brettern zwischen 2 Stuetzen. */
  const stack = new THREE.Group();
  stack.name = 'sawmill-boardstack';
  stack.position.set(0.1, 0, -1.55);
  stack.rotation.y = -0.08;
  stack.userData = {
    isWindmillMillP25: true, kind: 'boardStack', id: 'stapel',
    x: L.sawmill.x + 0.1, z: L.sawmill.z - 1.55, groundY: sawGy
  };
  saw.add(stack);
  for (let layer = 0; layer < Sm.boardLayers; layer++) {
    for (let bj = 0; bj < Sm.boardsPerLayer; bj++) {
      part(stack, Sm.boardLen, 0.09, 0.44, boardMat, (layer % 2 === 0 ? 0.06 : -0.06) * bj,
        0.14 + layer * 0.26, -0.5 + bj * 0.5)
        .name = `sawmill-board-l${layer}-b${bj}`;
    }
  }
  part(stack, 0.12, 0.85, 0.9, woodDark, -1.2, 0.42, 0).name = 'sawmill-sticker-a';
  part(stack, 0.12, 0.85, 0.9, woodDark, 1.2, 0.42, 0).name = 'sawmill-sticker-b';
  const lean = part(saw, 0.5, 1.9, 0.08, boardMat, 3.0, 0.85, 1.2);
  lean.rotation.z = 0.28;
  lean.name = 'sawmill-leanboard';
  /* Gelbes Forst-Hinweisschild am suedlichen Unterstand-Eck. */
  part(saw, 0.12, 1.9, 0.12, woodDark, 3.9, 0.95, 2.6).name = 'sawmill-sign-post';
  part(saw, 1.8, 0.62, 0.07, woodDark, 3.9, 1.62, 2.6).name = 'sawmill-sign-back';
  const sawSign = canvasPanel(1.7, 0.52, 512, 160, 0xffd800, (ctx, Wp, Hp) => {
    ctx.fillStyle = '#ffd800';
    ctx.fillRect(0, 0, Wp, Hp);
    ctx.strokeStyle = '#111111';
    ctx.lineWidth = 10;
    ctx.strokeRect(8, 8, Wp - 16, Hp - 16);
    ctx.fillStyle = '#111111';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.font = '900 62px "Red Hat Display", Arial, sans-serif';
    ctx.fillText(Sm.signTitle, Wp / 2, Hp / 2 + 2);
  });
  sawSign.name = 'sawmill-sign';
  sawSign.position.set(3.9, 1.62, 2.65);
  sawSign.castShadow = false;
  sawSign.userData = {
    isSawmillSign: true, kind: 'forestSign', id: 'forst-schild',
    title: Sm.signTitle, x: L.sawmill.x + 3.9, z: L.sawmill.z + 2.6, groundY: sawGy
  };
  saw.add(sawSign);
  /* ----- 5 hoelzerne Wanderweg- & Radweg-Weiser (BRAMSCHE / HESEPE) ----- */
  const Wmk = C.waymarker;
  const armMat = stdMat(0xe9dcbc, 0.85, 0);
  for (const def of L.waymarkers) {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = `waymarker-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isWindmillMillP25: true, kind: 'waymarker', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy,
      title: Wmk.title, sub: Wmk.sub
    };
    root.add(g);
    part(g, 0.5, 0.18, 0.5, stoneMat, 0, 0.09, 0).name = `waymarker-${def.id}-base`;
    part(g, Wmk.postW, Wmk.postH, Wmk.postW, woodMat, 0, Wmk.postH / 2, 0)
      .name = `waymarker-${def.id}-post`;
    const wcap = new THREE.Mesh(new THREE.ConeGeometry(0.24, 0.24, 4), woodDark);
    wcap.name = `waymarker-${def.id}-cap`;
    wcap.position.set(0, Wmk.postH + 0.1, 0);
    wcap.rotation.y = Math.PI / 4;
    wcap.castShadow = true;
    g.add(wcap);
    const arms = [
      { y: Wmk.armY1, dir: 1, text: Wmk.title, tag: 'bramsche' },
      { y: Wmk.armY2, dir: -1, text: Wmk.sub, tag: 'hesepe' }
    ];
    for (const arm of arms) {
      const ax = arm.dir * (Wmk.armW / 2 - 0.12);
      part(g, Wmk.armW, Wmk.armH, 0.07, armMat, ax, arm.y, 0)
        .name = `waymarker-${def.id}-arm-${arm.tag}`;
      const tip = part(g, 0.3, 0.3, 0.07, armMat, arm.dir * (Wmk.armW - 0.05), arm.y, 0);
      tip.rotation.z = Math.PI / 4;
      tip.name = `waymarker-${def.id}-tip-${arm.tag}`;
      const panel = canvasPanel(Wmk.armW - 0.2, Wmk.armH - 0.08, 512, 96, 0xe9dcbc, (ctx, Wp, Hp) => {
        ctx.fillStyle = '#e9dcbc';
        ctx.fillRect(0, 0, Wp, Hp);
        ctx.strokeStyle = '#2f5a28';
        ctx.lineWidth = 6;
        ctx.strokeRect(5, 5, Wp - 10, Hp - 10);
        ctx.fillStyle = '#24401e';
        ctx.textBaseline = 'middle';
        ctx.font = '900 42px "Red Hat Display", Arial, sans-serif';
        if (arm.dir > 0) {
          ctx.textAlign = 'left';
          ctx.fillText(arm.text, 22, Hp / 2 + 2);
          ctx.beginPath();
          ctx.moveTo(Wp - 58, Hp / 2 - 20);
          ctx.lineTo(Wp - 22, Hp / 2);
          ctx.lineTo(Wp - 58, Hp / 2 + 20);
          ctx.closePath();
          ctx.fill();
        } else {
          ctx.textAlign = 'right';
          ctx.fillText(arm.text, Wp - 22, Hp / 2 + 2);
          ctx.beginPath();
          ctx.moveTo(58, Hp / 2 - 20);
          ctx.lineTo(22, Hp / 2);
          ctx.lineTo(58, Hp / 2 + 20);
          ctx.closePath();
          ctx.fill();
        }
      });
      panel.name = `waymarker-${def.id}-panel-${arm.tag}`;
      panel.position.set(ax, arm.y, 0.045);
      panel.castShadow = false;
      panel.userData = {
        isWaymarkerPanel: true, kind: 'waymarkerPanel', tag: arm.tag,
        id: def.id, title: arm.text, x: def.x, z: def.z, groundY: gy
      };
      g.add(panel);
    }
  }
  root.userData.windmillId = L.windmill.id;
  root.userData.sawmillId = L.sawmill.id;
  root.userData.waymarkerCount = L.waymarkers.length;
  root.userData.bladeCount = R.bladeCount;
  root.userData.logBundleCount = Sm.logBundles;
  root.userData.rotorGroup = rotor;
  root.userData.rotorAngle = R.phase;
  root.userData.windowMaterial = windowMat;
  return root;
}
/* Dreht die Fluegel sanft mit 0,45 rad/s (dt NaN-sicher geklemmt,
   niemals negativ) und schaltet das Muehlenfenster ueber reines
   emissive tags 0,2 / abends+nachts 2,0 - 0 neue PointLights.
   Ohne Baum: Zaehler 0, Winkel und Intensitaet trotzdem als reine
   Regeln zurueckgegeben. */
export function updateWindmillMillP25(p25, dt, hour) {
  const C = WINDMILL_MILL_P25_CFG;
  const intensity = windmillWindowIntensityAt(hour);
  const step = windmillStepSec(dt);
  let angle = C.rotor.phase;
  let windows = 0;
  if (p25 && typeof p25.traverse === 'function') {
    let rotor = (p25.userData && p25.userData.rotorGroup) || null;
    if (!rotor) {
      p25.traverse((o) => {
        if (!rotor && o && o.userData && o.userData.isWindmillRotor) rotor = o;
      });
    }
    if (rotor) {
      const stored = p25.userData ? Number(p25.userData.rotorAngle) : NaN;
      const prev = Number.isFinite(stored) ? stored : (Number(rotor.rotation.z) || 0);
      angle = prev + C.rotor.speed * step;
      rotor.rotation.z = angle;
      if (p25.userData) p25.userData.rotorAngle = angle;
    }
    p25.traverse((o) => {
      if (o && o.userData && o.userData.isWindmillWindow && o.material
        && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity = intensity;
        windows++;
      }
    });
  }
  if (p25 && p25.userData && p25.userData.windowMaterial) {
    p25.userData.windowMaterial.emissiveIntensity = intensity;
  }
  return { angle, rotorSpeed: C.rotor.speed, windowIntensity: intensity, windows };
}

/* ---- Grafik-Pfeiler 26 (Web): Bramsche-Hesepe Kleingarten-Kolonie auf
   freier Feldrand-Parzelle suedlich der B218 (alle Objekte
   78..110 m abseits jeder Fahrbahnmitte aus HESEPE_ROADS, frei von
   Haeusern, LAB-Campus, Biergarten (225,122), Bolzplatz (128,92),
   Feuerwehr (-168,85), Spielplatz (238,71) und der Bulli-Parkzone)
   als EINE Gruppe `hesepe-kleingaerten-p26`
   (userData.isDynamicEffect = true, 0 neue PointLights): 3 deutsche
   Kleingarten-Holzlauben (Holz-Korpus, buntes Dach, Tuer, Vordach und
   Fenster; 2 Lauben leuchten abends/nachts warmgold ueber emissive,
   tags dezent 0,2, abends bei hour >= 19 || hour < 6 kraeftig 1,9),
   2 glaenzende Garten-Gewaechshaeuser (transparentes Glas, Rahmen und
   gruene Pflanzenreihen), 3 Gemuese-Beete, 6 Streuobstwiesen-
   Apfelbaeume (Stamm, gruene Krone, rote/gelbe Aepfel) und 3 gelbe
   Bienenstoecke auf Holzbank. Alles steht exakt auf heightAt
   (Standard: groundHeightAt); das statische Welt-Mesh-Budget bleibt
   unveraendert, weil die Gruppe isDynamicEffect traegt. ---- */
export const KLEINGAERTEN_P26_CFG = {
  dayIntensity: 0.2, nightIntensity: 1.9,
  windowColor: 0xffd98a, windowEmissive: 0xffb84d,
  hutW: 3.4, hutH: 2.3, hutD: 2.6,
  greenhouseW: 4.4, greenhouseH: 2.25, greenhouseD: 2.2,
  glassColor: 0xbfe3ea, glassOpacity: 0.32,
  bedW: 3.4, bedD: 1.4,
  benchTopY: 0.555, hiveColor: 0xf2c230,
  appleCountPerTree: 5, appleRed: 0xc62f22, appleYellow: 0xe8b81e,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  keepOut: {
    biergarten: { x: 225, z: 122 }, bolzplatz: { x: 128, z: 92 },
    feuerwehr: { x: -168, z: 85 }, spielplatz: { x: 238, z: 71 }
  }
};
export const KLEINGAERTEN_P26_LAYOUT = {
  huts: [
    { id: 'west', label: 'Kleingartenlaube West', x: -154, z: 216, ry: 0.18, wood: 0x9a6a3d, roof: 0xb23a2e, door: 0x2e6b4f, lit: true },
    { id: 'mitte', label: 'Kleingartenlaube Mitte', x: -138, z: 222, ry: -0.12, wood: 0x8a5f36, roof: 0x2e7f86, door: 0xf0ead8, lit: true },
    { id: 'ost', label: 'Kleingartenlaube Ost', x: -122, z: 216, ry: 0.32, wood: 0xa57c4a, roof: 0xd9961f, door: 0x2456a6, lit: false }
  ],
  greenhouses: [
    { id: 'west', label: 'Gewaechaush West', x: -150, z: 238, ry: 0.08 },
    { id: 'ost', label: 'Gewaechaush Ost', x: -126, z: 238, ry: -0.06 }
  ],
  beds: [
    { id: 'west', label: 'Gemuese-Beet West', x: -146, z: 229, ry: 0.05 },
    { id: 'mitte', label: 'Gemuese-Beet Mitte', x: -138, z: 231, ry: -0.04 },
    { id: 'ost', label: 'Gemuese-Beet Ost', x: -130, z: 229, ry: 0.1 }
  ],
  appleTrees: [
    { id: 'west', label: 'Streuobst-Apfelbaum West', x: -162, z: 246, ry: 0.4 },
    { id: 'west-mitte', label: 'Streuobst-Apfelbaum West-Mitte', x: -150, z: 254, ry: 1.2 },
    { id: 'mitte', label: 'Streuobst-Apfelbaum Mitte', x: -138, z: 256, ry: 2.1 },
    { id: 'ost-mitte', label: 'Streuobst-Apfelbaum Ost-Mitte', x: -126, z: 254, ry: 2.9 },
    { id: 'ost', label: 'Streuobst-Apfelbaum Ost', x: -114, z: 246, ry: 3.8 },
    { id: 'nordost', label: 'Streuobst-Apfelbaum Nordost', x: -108, z: 236, ry: 5.0 }
  ],
  beehives: [
    { id: 'west', label: 'Bienenstock West', x: -118, z: 224, ry: 0.15 },
    { id: 'mitte', label: 'Bienenstock Mitte', x: -112, z: 225, ry: -0.1 },
    { id: 'ost', label: 'Bienenstock Ost', x: -106, z: 224, ry: 0.25 }
  ]
};
export function kleingartenWindowIntensityAt(hour) {
  return ruralLightOnAt(hour) ? KLEINGAERTEN_P26_CFG.nightIntensity : KLEINGAERTEN_P26_CFG.dayIntensity;
}
/* Alle 17 Kolonie-Objekte als EINE Gruppe `hesepe-kleingaerten-p26`
   (userData.isDynamicEffect = true, 0 neue PointLights): jede
   Untergruppe steht exakt auf heightAt(x, z) (Standard:
   groundHeightAt) und traegt kind/id/label/x/z/ry/groundY in ihren
   userData. Die 2 beleuchteten Lauben-Fenster sind je ein eigenes
   MeshStandardMaterial (warmgold emissive) - die Intensitaet setzt
   updateKleingaertenP26 (tags 0,2, abends/nachts 1,9). */
export function createKleingaertenP26(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = KLEINGAERTEN_P26_CFG;
  const L = KLEINGAERTEN_P26_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-kleingaerten-p26';
  root.userData.isDynamicEffect = true;
  const whiteMat = stdMat(0xf0ead8, 0.7, 0);
  const darkMat = stdMat(0x4a4038, 0.9, 0);
  const steelMat = stdMat(0x8a9096, 0.4, 0.7);
  const soilMat = stdMat(0x4a3826, 1, 0);
  const leafMats = [stdMat(0x3f6b2e), stdMat(0x527a3a), stdMat(0x2f5a28)].map((m) => { m.roughness = 0.95; return m; });
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 10) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  const bushGeo = new THREE.IcosahedronGeometry(0.42, 1);
  const objGroup = (kind, def, prefix, extra = {}) => {
    const g = new THREE.Group();
    g.name = `${prefix}-${def.id}`;
    const gy = hAt(def.x, def.z);
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isKleingartenP26: true, kind, id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy, ...extra
    };
    root.add(g);
    return g;
  };
  const windowMats = [];
  /* 3 Holzlauben: Holz-Korpus auf Plinth, buntes Satteldach, Tuer,
     Vordach auf zwei Pfosten und Fenster mit warmgold emissive. */
  for (const def of L.huts) {
    const woodMat = stdMat(def.wood, 0.85, 0);
    const roofMat = stdMat(def.roof, 0.6, 0.05);
    const doorMat = stdMat(def.door, 0.7, 0);
    const winMat = new THREE.MeshStandardMaterial({
      color: C.windowColor, emissive: new THREE.Color(C.windowEmissive),
      emissiveIntensity: C.dayIntensity, roughness: 0.35, metalness: 0
    });
    windowMats.push(winMat);
    const g = objGroup('hut', def, 'kleingarten-hut', {
      isKleingartenHut: true, lit: !!def.lit, windowMaterial: winMat,
      roofColor: def.roof, woodColor: def.wood
    });
    const wallBase = 0.18;
    const wallTop = wallBase + C.hutH;
    part(g, C.hutW + 0.16, wallBase, C.hutD + 0.16, darkMat, 0, wallBase / 2, 0)
      .name = `kleingarten-hut-${def.id}-plinth`;
    part(g, C.hutW, C.hutH, C.hutD, woodMat, 0, wallBase + C.hutH / 2, 0)
      .name = `kleingarten-hut-${def.id}-body`;
    for (const bx of [-C.hutW / 2 + 0.09, C.hutW / 2 - 0.09]) {
      part(g, 0.12, C.hutH, 0.05, darkMat, bx, wallBase + C.hutH / 2, C.hutD / 2 + 0.02)
        .name = `kleingarten-hut-${def.id}-batten`;
    }
    for (const by of [0.95, 1.75]) {
      part(g, C.hutW, 0.09, 0.04, darkMat, 0, by, C.hutD / 2 + 0.02)
        .name = `kleingarten-hut-${def.id}-batten-h`;
    }
    const roofF = part(g, C.hutW + 0.6, 0.08, 1.95, roofMat, 0, wallTop + 0.27, 0.78);
    roofF.rotation.x = 0.42;
    roofF.name = `kleingarten-hut-${def.id}-roof-front`;
    const roofB = part(g, C.hutW + 0.6, 0.08, 1.95, roofMat, 0, wallTop + 0.27, -0.78);
    roofB.rotation.x = -0.42;
    roofB.name = `kleingarten-hut-${def.id}-roof-back`;
    part(g, C.hutW + 0.66, 0.1, 0.22, roofMat, 0, wallTop + 0.56, 0)
      .name = `kleingarten-hut-${def.id}-ridge`;
    part(g, 0.84, 1.72, 0.06, doorMat, -0.95, wallBase + 0.86, C.hutD / 2 + 0.03)
      .name = `kleingarten-hut-${def.id}-door`;
    part(g, 0.07, 0.07, 0.07, steelMat, -0.62, wallBase + 0.88, C.hutD / 2 + 0.09)
      .name = `kleingarten-hut-${def.id}-handle`;
    part(g, 0.98, 0.92, 0.05, whiteMat, 0.95, 1.62, C.hutD / 2 + 0.02)
      .name = `kleingarten-hut-${def.id}-window-frame`;
    const win = part(g, 0.84, 0.78, 0.06, winMat, 0.95, 1.62, C.hutD / 2 + 0.04);
    win.name = `kleingarten-hut-${def.id}-window`;
    win.castShadow = false;
    win.userData = { isKleingartenWindow: true, kind: 'window', id: def.id, lit: !!def.lit };
    part(g, 0.06, 0.78, 0.03, whiteMat, 0.95, 1.62, C.hutD / 2 + 0.08)
      .name = `kleingarten-hut-${def.id}-window-bar-v`;
    part(g, 0.84, 0.06, 0.03, whiteMat, 0.95, 1.62, C.hutD / 2 + 0.08)
      .name = `kleingarten-hut-${def.id}-window-bar-h`;
    const awning = part(g, 3.3, 0.06, 1.05, roofMat, 0, wallTop - 0.16, C.hutD / 2 + 0.45);
    awning.rotation.x = 0.38;
    awning.name = `kleingarten-hut-${def.id}-awning`;
    [-1.5, 1.5].forEach((px, pi) => {
      cyl(g, 0.045, 0.045, wallTop - 0.38, doorMat, px, (wallTop - 0.38) / 2, C.hutD / 2 + 0.85, 8)
        .name = `kleingarten-hut-${def.id}-awning-post${pi}`;
    });
  }
  /* 2 glaenzende Garten-Gewaechshaeuser: transparente Glasbox mit
     Alu-Rahmen, Glas-Satteldach, Tuer und 2 gruenen Pflanzenreihen. */
  const glassMat = new THREE.MeshStandardMaterial({
    color: C.glassColor, roughness: 0.08, metalness: 0.15,
    transparent: true, opacity: C.glassOpacity, side: THREE.DoubleSide
  });
  const frameMat = stdMat(0xd8dde0, 0.35, 0.8);
  L.greenhouses.forEach((def, gi) => {
    const g = objGroup('greenhouse', def, 'kleingarten-greenhouse', {
      isGreenhouse: true, glassMaterial: glassMat
    });
    const W = C.greenhouseW;
    const H = C.greenhouseH;
    const D = C.greenhouseD;
    part(g, W, 0.12, D, soilMat, 0, 0.06, 0)
      .name = `kleingarten-greenhouse-${def.id}-soil`;
    const glass = part(g, W, H, D, glassMat, 0, 0.12 + H / 2, 0);
    glass.name = `kleingarten-greenhouse-${def.id}-glass`;
    glass.castShadow = false;
    let pi = 0;
    for (const px of [-W / 2, W / 2]) {
      for (const pz of [-D / 2, D / 2]) {
        part(g, 0.09, H, 0.09, frameMat, px, 0.12 + H / 2, pz)
          .name = `kleingarten-greenhouse-${def.id}-frame-post${pi++}`;
      }
    }
    for (const pz of [-D / 2, D / 2]) {
      part(g, 0.08, H, 0.08, frameMat, 0, 0.12 + H / 2, pz)
        .name = `kleingarten-greenhouse-${def.id}-frame-post${pi++}`;
    }
    for (const px of [-W / 2, W / 2]) {
      part(g, 0.08, H, 0.08, frameMat, px, 0.12 + H / 2, 0)
        .name = `kleingarten-greenhouse-${def.id}-frame-post${pi++}`;
    }
    for (const ry of [0.18, 0.12 + H]) {
      for (const pz of [-D / 2, D / 2]) {
        part(g, W + 0.08, 0.09, 0.09, frameMat, 0, ry, pz)
          .name = `kleingarten-greenhouse-${def.id}-frame-rail`;
      }
      for (const px of [-W / 2, W / 2]) {
        part(g, 0.09, 0.09, D + 0.08, frameMat, px, ry, 0)
          .name = `kleingarten-greenhouse-${def.id}-frame-rail-side`;
      }
    }
    const roofF = part(g, W, 0.05, 1.35, glassMat, 0, 0.12 + H + 0.22, 0.55);
    roofF.rotation.x = 0.5;
    roofF.name = `kleingarten-greenhouse-${def.id}-glass-roof-front`;
    roofF.castShadow = false;
    const roofB = part(g, W, 0.05, 1.35, glassMat, 0, 0.12 + H + 0.22, -0.55);
    roofB.rotation.x = -0.5;
    roofB.name = `kleingarten-greenhouse-${def.id}-glass-roof-back`;
    roofB.castShadow = false;
    part(g, W, 0.08, 0.1, frameMat, 0, 0.12 + H + 0.42, 0)
      .name = `kleingarten-greenhouse-${def.id}-ridge`;
    part(g, 0.8, 1.6, 0.05, frameMat, -1.2, 0.92, D / 2 + 0.03)
      .name = `kleingarten-greenhouse-${def.id}-door-frame`;
    const doorGlass = part(g, 0.66, 1.46, 0.04, glassMat, -1.2, 0.92, D / 2 + 0.06);
    doorGlass.name = `kleingarten-greenhouse-${def.id}-door-glass`;
    doorGlass.castShadow = false;
    let pli = 0;
    for (const pz of [-0.55, 0.55]) {
      for (const px of [-1.65, -0.55, 0.55, 1.65]) {
        const plant = new THREE.Mesh(bushGeo, leafMats[(gi + pli) % leafMats.length]);
        plant.name = `kleingarten-greenhouse-${def.id}-plant${pli++}`;
        plant.position.set(px, 0.42, pz);
        plant.scale.set(1.15, 0.85, 1.15);
        plant.castShadow = true;
        g.add(plant);
      }
    }
  });
  /* 3 Gemuese-Beete: Holzrahmen, dunkle Erde, 2 Pflanzenreihen und
     rote Tomaten-Akzente auf jeder zweiten Pflanze. */
  const bedWood = stdMat(0x9a6a3d, 0.85, 0);
  const tomatoGeo = new THREE.SphereGeometry(0.07, 8, 6);
  const tomatoMat = stdMat(0xc62f22, 0.45, 0);
  L.beds.forEach((def, bi) => {
    const g = objGroup('bed', def, 'kleingarten-bed', { isVegetableBed: true });
    part(g, C.bedW, 0.22, C.bedD, soilMat, 0, 0.11, 0)
      .name = `kleingarten-bed-${def.id}-soil`;
    for (const pz of [-C.bedD / 2 - 0.02, C.bedD / 2 + 0.02]) {
      part(g, C.bedW + 0.12, 0.28, 0.08, bedWood, 0, 0.16, pz)
        .name = `kleingarten-bed-${def.id}-border-long`;
    }
    for (const px of [-C.bedW / 2 - 0.02, C.bedW / 2 + 0.02]) {
      part(g, 0.08, 0.28, C.bedD + 0.12, bedWood, px, 0.16, 0)
        .name = `kleingarten-bed-${def.id}-border-side`;
    }
    for (const px of [-C.bedW / 2, C.bedW / 2]) {
      for (const pz of [-C.bedD / 2, C.bedD / 2]) {
        part(g, 0.11, 0.36, 0.11, bedWood, px, 0.18, pz)
          .name = `kleingarten-bed-${def.id}-corner`;
      }
    }
    let pli = 0;
    for (const pz of [-0.32, 0.32]) {
      for (let col = 0; col < 5; col++) {
        const px = -1.3 + col * 0.65;
        const plant = new THREE.Mesh(bushGeo, leafMats[(bi + pli) % leafMats.length]);
        plant.name = `kleingarten-bed-${def.id}-plant${pli}`;
        plant.position.set(px, 0.34, pz);
        plant.scale.set(0.55, 0.45, 0.55);
        plant.castShadow = true;
        g.add(plant);
        if (pli % 2 === 0) {
          const tom = new THREE.Mesh(tomatoGeo, tomatoMat);
          tom.name = `kleingarten-bed-${def.id}-tomato${pli}`;
          tom.position.set(px + 0.14, 0.46, pz + 0.16);
          tom.castShadow = true;
          g.add(tom);
        }
        pli++;
      }
    }
  });
  /* 6 Streuobstwiesen-Apfelbaeume: Stamm, gruene Krone aus drei
     Kugeln und je 5 rote/gelbe Apfel-Akzente an der Krone. */
  const trunkMat = stdMat(0x6b4f2a, 0.95, 0);
  const crownGeo = new THREE.IcosahedronGeometry(1, 1);
  const appleGeo = new THREE.SphereGeometry(0.09, 8, 6);
  const appleRedMat = stdMat(C.appleRed, 0.4, 0);
  const appleYellowMat = stdMat(C.appleYellow, 0.4, 0);
  const appleOffsets = [
    [1.15, 4.0, 0.95], [-1.3, 3.7, 0.85], [0.5, 4.7, 0.75],
    [-0.65, 3.1, 1.2], [1.35, 3.3, -0.45]
  ];
  L.appleTrees.forEach((def, ti) => {
    const g = objGroup('appleTree', def, 'kleingarten-apple-tree', {
      isAppleTree: true, appleCount: C.appleCountPerTree
    });
    cyl(g, 0.17, 0.25, 2.7, trunkMat, 0, 1.35, 0, 8)
      .name = `kleingarten-apple-tree-${def.id}-trunk`;
    const crowns = [[0, 4.05, 0, 1.6], [-1.0, 3.45, 0.35, 1.15], [1.0, 3.55, -0.3, 1.2]];
    crowns.forEach((crown, ci) => {
      const m = new THREE.Mesh(crownGeo, leafMats[(ti + ci) % leafMats.length]);
      m.name = `kleingarten-apple-tree-${def.id}-crown${ci}`;
      m.position.set(crown[0], crown[1], crown[2]);
      m.scale.set(crown[3], crown[3] * 0.85, crown[3]);
      m.castShadow = true;
      g.add(m);
    });
    appleOffsets.forEach((off, ai) => {
      const apple = new THREE.Mesh(appleGeo, ai % 2 === 0 ? appleRedMat : appleYellowMat);
      apple.name = `kleingarten-apple-tree-${def.id}-apple${ai}`;
      apple.position.set(off[0], off[1], off[2]);
      apple.castShadow = true;
      apple.userData = { isApple: true, kind: 'apple', id: def.id, color: ai % 2 === 0 ? 'red' : 'yellow' };
      g.add(apple);
    });
  });
  /* 3 gelbe Bienenstoecke auf Holzbank: Bankplatte mit 4 Beinen,
     darauf zwei gelbe Stock-Koerper, Deckel und dunkler Flugspalt. */
  const hiveMat = stdMat(C.hiveColor, 0.55, 0.05);
  const hiveLidMat = stdMat(0xd9a41f, 0.6, 0.05);
  for (const def of L.beehives) {
    const g = objGroup('beehive', def, 'kleingarten-beehive', {
      isBeehive: true, benchTopY: C.benchTopY, hiveColor: C.hiveColor
    });
    part(g, 1.15, 0.07, 0.78, bedWood, 0, C.benchTopY - 0.035, 0)
      .name = `kleingarten-beehive-${def.id}-bench-top`;
    for (const px of [-0.48, 0.48]) {
      for (const pz of [-0.3, 0.3]) {
        part(g, 0.09, 0.52, 0.09, bedWood, px, 0.26, pz)
          .name = `kleingarten-beehive-${def.id}-bench-leg`;
      }
    }
    for (const pz of [-0.3, 0.3]) {
      part(g, 1.0, 0.06, 0.07, bedWood, 0, 0.18, pz)
        .name = `kleingarten-beehive-${def.id}-bench-stretcher`;
    }
    part(g, 0.95, 0.36, 0.66, hiveMat, 0, C.benchTopY + 0.18, 0)
      .name = `kleingarten-beehive-${def.id}-body-low`;
    part(g, 0.88, 0.32, 0.6, hiveMat, 0, C.benchTopY + 0.36 + 0.16, 0)
      .name = `kleingarten-beehive-${def.id}-body-high`;
    part(g, 1.04, 0.09, 0.74, hiveLidMat, 0, C.benchTopY + 0.68 + 0.045, 0)
      .name = `kleingarten-beehive-${def.id}-lid`;
    part(g, 0.5, 0.07, 0.03, darkMat, 0, C.benchTopY + 0.1, 0.34)
      .name = `kleingarten-beehive-${def.id}-entry`;
  }
  root.userData.hutCount = L.huts.length;
  root.userData.greenhouseCount = L.greenhouses.length;
  root.userData.bedCount = L.beds.length;
  root.userData.appleTreeCount = L.appleTrees.length;
  root.userData.beehiveCount = L.beehives.length;
  root.userData.litHutCount = L.huts.filter((d) => d.lit).length;
  root.userData.windowMaterials = windowMats;
  return root;
}
/* Schaltet die Fenster der beleuchteten Lauben eines P26-Baums
   (Gruppe, Array oder Einzel-Laube) auf Tag (0,2) oder Abend/Nacht
   (1,9) um. Rueckgabe: Anzahl umgeschalteter Lauben. Ohne Baum: 0.
   Die unbeleuchtete Laube bleibt immer bei 0,2. 0 neue PointLights. */
export function updateKleingaertenP26(p26, hour) {
  const intensity = kleingartenWindowIntensityAt(hour);
  let updated = 0;
  const apply = (o) => {
    if (o && o.userData && o.userData.isKleingartenHut && o.userData.lit
      && o.userData.windowMaterial && 'emissiveIntensity' in o.userData.windowMaterial) {
      o.userData.windowMaterial.emissiveIntensity = intensity;
      updated++;
    }
  };
  if (Array.isArray(p26)) {
    for (const s of p26) if (s && typeof s.traverse === 'function') s.traverse(apply);
  } else if (p26 && typeof p26.traverse === 'function') {
    p26.traverse(apply);
  }
  return updated;
}

/* ---- Grafik-Detail Pfeiler 27 (Web): Bramsche-Hesepe Gewerbe- &
   Ortskern-Veredelung als EINE Gruppe `hesepe-commercial-hub-p27`
   (userData.isDynamicEffect = true, 0 neue PointLights): (1)
   Tankstellen-Preismast mit LED-Preistafel (emissive tags 0,4,
   abends/nachts 2,4) und Luft-/Wasser-Saeule an der Ostseite der
   Tankstelle (20, 25,1; 10 x 6 m), frei von Fahrbahn und
   Gebaeudegrundriss; (2) Einkaufswagen-Unterstand mit Glasdach,
   Metallrahmen, 4 Einkaufswagen und Fahrradstaender an der freien
   Ostseite des Nahversorgers (8, 40; 12 x 7 m) - die Suedfront liegt
   buendig an der Bahnhofstrasse (z = 32), ein Stand davor laege auf
   der Fahrbahn; (3) Baumarkt-Aussenlager mit 3 Holzpaletten
   (Zementsaecke/Dachziegel) und Holz-Lattenregal auf der freien
   Nordseite des Baumarkts (-5,5, 40,5; 13 x 8 m); (4) Bank-Vorplatz
   an der freien Westseite der Sparkasse (-19, 40; 12 x 7 m) mit
   2 Bistro-Tischen mit roten Schirmen und leuchtender
   Geldautomat-Blende (emissive tags 0,3, nachts 2,0). Alle Teile
   stehen exakt auf heightAt (Standard: groundHeightAt), frei von
   Tueren (Bank -19/35,4, Baumarkt -5,5/35,2, Markt 8/35,4,
   Tankstelle 20/29,4), Fahrbahnen, LAB-Zufahrt und Bulli-Parkzone. */
export const COMMERCIAL_HUB_P27_CFG = {
  mastH: 7.2, panelW: 2.8, panelH: 1.7, panelY: 6.1,
  priceDayIntensity: 0.4, priceNightIntensity: 2.4,
  atmDayIntensity: 0.3, atmNightIntensity: 2.0,
  mastColor: 0x24333d, panelColor: 0x0e2a33, panelEmissive: 0x37e0ff,
  airWaterColor: 0xb8bcc2, airWaterTopColor: 0x1f6f8b,
  shelterRoofY: 2.8, shelterW: 4.4, shelterD: 1.7,
  steelColor: 0x2e3236, glassColor: 0x9fc4d8, glassOpacity: 0.42,
  trolleyColor: 0xb8bcc2, trolleyBasketColor: 0x3f7fbf, trolleyCount: 4,
  palletWood: 0xa8793f, cementColor: 0xb9b3a4, tileColor: 0xa8502f, rackWood: 0x8a6a3d,
  bistroTopColor: 0xf0ead8, umbrellaColor: 0xc22e2e,
  atmBodyColor: 0x33415e, atmPanelColor: 0xffb400,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 }
};
export const COMMERCIAL_HUB_P27_LAYOUT = {
  tankstelle: {
    id: 'tankstelle', label: 'Tankstelle Hesepe',
    mast: { x: 28, z: 24, ry: -Math.PI / 2, footprintR: 1.05 },
    airWater: { x: 26.8, z: 20.3, ry: 0.4, footprintR: 0.55 }
  },
  markt: {
    id: 'markt', label: 'Nahversorger Markt',
    shelter: { x: 17.2, z: 40.2, ry: -Math.PI / 2, footprintR: 2.45 },
    bikeRack: { x: 17.2, z: 44.6, ry: 0, footprintR: 1.1 }
  },
  baumarkt: {
    id: 'baumarkt', label: 'Baumarkt Hesepe',
    pallets: [
      { id: 'cement', kind: 'cement', load: 'cement', x: -8.5, z: 46.4, ry: 0.06, footprintR: 0.95 },
      { id: 'tiles', kind: 'tiles', load: 'tiles', x: -5.5, z: 46.7, ry: -0.04, footprintR: 0.95 },
      { id: 'mixed', kind: 'mixed', load: 'mixed', x: -2.5, z: 46.4, ry: 0.1, footprintR: 0.95 }
    ],
    rack: { x: 0.2, z: 46.6, ry: 0, footprintR: 1.25 }
  },
  bank: {
    id: 'bank', label: 'Bank-Vorplatz West',
    tables: [
      { id: 'west', x: -27.6, z: 38.4, ry: 0.3, footprintR: 1.35 },
      { id: 'ost', x: -27.6, z: 41.6, ry: -0.2, footprintR: 1.35 }
    ],
    atm: { x: -26.3, z: 40, ry: Math.PI / 2, footprintR: 0.7 }
  }
};
export function commercialPriceIntensityAt(hour) {
  return ruralLightOnAt(hour) ? COMMERCIAL_HUB_P27_CFG.priceNightIntensity : COMMERCIAL_HUB_P27_CFG.priceDayIntensity;
}
export function commercialAtmIntensityAt(hour) {
  return ruralLightOnAt(hour) ? COMMERCIAL_HUB_P27_CFG.atmNightIntensity : COMMERCIAL_HUB_P27_CFG.atmDayIntensity;
}
function commercialSubGroup(parent, name, userData) {
  const g = new THREE.Group();
  g.name = name;
  g.userData = { isDynamicEffect: true, ...userData };
  parent.add(g);
  return g;
}
export function createCommercialHubP27(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = COMMERCIAL_HUB_P27_CFG;
  const L = COMMERCIAL_HUB_P27_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-commercial-hub-p27';
  root.userData.isDynamicEffect = true;
  const mastMat = stdMat(C.mastColor, 0.5, 0.5);
  const steelMat = stdMat(C.steelColor, 0.45, 0.6);
  const airMat = stdMat(C.airWaterColor, 0.4, 0.55);
  const airTopMat = stdMat(C.airWaterTopColor, 0.5, 0.2);
  const woodMat = stdMat(C.palletWood, 0.85, 0);
  const cementMat = stdMat(C.cementColor, 0.95, 0);
  const tileMat = stdMat(C.tileColor, 0.85, 0);
  const rackWoodMat = stdMat(C.rackWood, 0.8, 0);
  const trolleyMat = stdMat(C.trolleyColor, 0.35, 0.7);
  const basketMat = new THREE.MeshStandardMaterial({
    color: C.trolleyBasketColor, roughness: 0.5, metalness: 0.3,
    transparent: true, opacity: 0.85
  });
  const glassMat = new THREE.MeshStandardMaterial({
    color: C.glassColor, roughness: 0.12, metalness: 0.1,
    transparent: true, opacity: C.glassOpacity, side: THREE.DoubleSide
  });
  const priceMat = new THREE.MeshStandardMaterial({
    color: C.panelColor, emissive: new THREE.Color(C.panelEmissive),
    emissiveIntensity: C.priceDayIntensity, roughness: 0.4, metalness: 0
  });
  const atmMat = new THREE.MeshStandardMaterial({
    color: C.atmBodyColor, emissive: new THREE.Color(C.atmPanelColor),
    emissiveIntensity: C.atmDayIntensity, roughness: 0.45, metalness: 0.1
  });
  const bistroMat = stdMat(C.bistroTopColor, 0.6, 0.05);
  const umbrellaMat = stdMat(C.umbrellaColor, 0.75, 0);
  const chairMat = stdMat(0x2e3236, 0.6, 0.3);
  /* (1) Tankstelle: hoher Preismast mit LED-Tafel + Luft/Wasser-Saeule. */
  {
    const def = L.tankstelle;
    const gy = hAt(def.mast.x, def.mast.z);
    const g = commercialSubGroup(root, 'commercial-hub-p27-tankstelle', {
      isCommercialHubP27Group: true, kind: 'tankstelle', id: def.id,
      label: def.label, x: def.mast.x, z: def.mast.z, groundY: gy
    });
    const mast = commercialSubGroup(g, 'commercial-hub-p27-pricemast', {
      isCommercialHubPriceMast: true, kind: 'priceMast', id: 'pricemast',
      x: def.mast.x, z: def.mast.z, ry: def.mast.ry, groundY: gy,
      footprintR: def.mast.footprintR, panelY: gy + C.panelY
    });
    mast.position.set(def.mast.x, gy, def.mast.z);
    mast.rotation.y = def.mast.ry;
    boxMesh(mast, 0.95, 0.22, 0.95, mastMat, 0, 0.11, 0).name = 'commercial-hub-p27-pricemast-base';
    boxMesh(mast, 0.34, C.mastH, 0.34, mastMat, 0, C.mastH / 2, 0).name = 'commercial-hub-p27-pricemast-pole';
    boxMesh(mast, 0.7, 0.3, 0.5, mastMat, 0, C.mastH + 0.12, 0).name = 'commercial-hub-p27-pricemast-cap';
    const panel = boxMesh(mast, C.panelW, C.panelH, 0.14, priceMat, 0, C.panelY, 0);
    panel.name = 'commercial-hub-p27-pricepanel';
    panel.castShadow = false;
    panel.userData = { isCommercialHubPricePanel: true, kind: 'pricePanel', id: 'tankstelle' };
    boxMesh(mast, 1.7, 0.5, 0.12, mastMat, 0, 3.4, 0).name = 'commercial-hub-p27-pricesubpanel';
    const awGy = hAt(def.airWater.x, def.airWater.z);
    const aw = commercialSubGroup(g, 'commercial-hub-p27-airwater', {
      isCommercialHubAirWater: true, kind: 'airWater', id: 'airwater',
      x: def.airWater.x, z: def.airWater.z, ry: def.airWater.ry, groundY: awGy,
      footprintR: def.airWater.footprintR
    });
    aw.position.set(def.airWater.x, awGy, def.airWater.z);
    aw.rotation.y = def.airWater.ry;
    boxMesh(aw, 0.62, 0.14, 0.62, airMat, 0, 0.07, 0).name = 'commercial-hub-p27-airwater-base';
    boxMesh(aw, 0.48, 1.12, 0.42, airMat, 0, 0.7, 0).name = 'commercial-hub-p27-airwater-body';
    boxMesh(aw, 0.54, 0.18, 0.48, airTopMat, 0, 1.35, 0).name = 'commercial-hub-p27-airwater-top';
    boxMesh(aw, 0.3, 0.42, 0.05, airTopMat, 0, 0.92, 0.24).name = 'commercial-hub-p27-airwater-face';
    const hose = new THREE.Mesh(new THREE.TorusGeometry(0.21, 0.035, 8, 20), stdMat(0x2b2f2c, 0.7, 0));
    hose.name = 'commercial-hub-p27-airwater-hose';
    hose.position.set(0.3, 0.78, 0.1);
    hose.rotation.y = Math.PI / 2;
    hose.castShadow = true;
    aw.add(hose);
  }
  /* (2) Nahversorger: Einkaufswagen-Unterstand + Fahrradstaender. */
  {
    const def = L.markt;
    const gy = hAt(def.shelter.x, def.shelter.z);
    const g = commercialSubGroup(root, 'commercial-hub-p27-markt', {
      isCommercialHubP27Group: true, kind: 'markt', id: def.id,
      label: def.label, x: def.shelter.x, z: def.shelter.z, groundY: gy
    });
    const sh = commercialSubGroup(g, 'commercial-hub-p27-trolley-shelter', {
      isCommercialHubTrolleyShelter: true, kind: 'trolleyShelter', id: 'shelter',
      x: def.shelter.x, z: def.shelter.z, ry: def.shelter.ry, groundY: gy,
      footprintR: def.shelter.footprintR, roofY: gy + C.shelterRoofY
    });
    sh.position.set(def.shelter.x, gy, def.shelter.z);
    sh.rotation.y = def.shelter.ry;
    for (const [px, pz] of [[-2.05, -0.72], [2.05, -0.72], [-2.05, 0.72], [2.05, 0.72]]) {
      boxMesh(sh, 0.11, C.shelterRoofY, 0.11, steelMat, px, C.shelterRoofY / 2, pz)
        .name = 'commercial-hub-p27-shelter-post';
    }
    boxMesh(sh, C.shelterW + 0.2, 0.09, 0.12, steelMat, 0, C.shelterRoofY - 0.06, 0.72)
      .name = 'commercial-hub-p27-shelter-rail-front';
    boxMesh(sh, C.shelterW + 0.2, 0.09, 0.12, steelMat, 0, C.shelterRoofY - 0.06, -0.72)
      .name = 'commercial-hub-p27-shelter-rail-back';
    const roof = boxMesh(sh, C.shelterW + 0.25, 0.06, C.shelterD + 0.25, glassMat, 0, C.shelterRoofY, 0);
    roof.name = 'commercial-hub-p27-shelter-roof';
    roof.castShadow = false;
    boxMesh(sh, C.shelterW, 0.05, C.shelterD, steelMat, 0, 0.025, 0).castShadow = false;
    const wheelGeo = new THREE.CylinderGeometry(0.055, 0.055, 0.04, 10);
    for (let ti = 0; ti < C.trolleyCount; ti++) {
      const tx = -1.62 + ti * 1.08;
      const tr = commercialSubGroup(sh, `commercial-hub-p27-trolley-${ti}`, {
        isCommercialHubTrolley: true, kind: 'trolley', id: `trolley-${ti}`,
        index: ti, x: tx, groundY: gy
      });
      tr.position.set(tx, 0, -0.15);
      const basket = boxMesh(tr, 0.58, 0.42, 0.88, basketMat, 0, 0.82, 0);
      basket.name = `commercial-hub-p27-trolley-${ti}-basket`;
      basket.castShadow = false;
      boxMesh(tr, 0.52, 0.07, 0.92, trolleyMat, 0, 0.55, 0).name = `commercial-hub-p27-trolley-${ti}-deck`;
      boxMesh(tr, 0.6, 0.06, 0.06, trolleyMat, 0, 1.02, -0.52).name = `commercial-hub-p27-trolley-${ti}-handle`;
      for (const [wx, wz] of [[-0.22, -0.36], [0.22, -0.36], [-0.22, 0.36], [0.22, 0.36]]) {
        const wheel = new THREE.Mesh(wheelGeo, steelMat);
        wheel.name = `commercial-hub-p27-trolley-${ti}-wheel`;
        wheel.position.set(wx, 0.06, wz);
        wheel.rotation.z = Math.PI / 2;
        tr.add(wheel);
      }
      for (const lx of [-0.22, 0.22]) {
        boxMesh(tr, 0.05, 0.5, 0.05, trolleyMat, lx, 0.3, 0.3).name = `commercial-hub-p27-trolley-${ti}-leg`;
      }
    }
    const rkGy = hAt(def.bikeRack.x, def.bikeRack.z);
    const rack = commercialSubGroup(g, 'commercial-hub-p27-bike-rack', {
      isCommercialHubBikeRack: true, kind: 'bikeRack', id: 'bike-rack',
      x: def.bikeRack.x, z: def.bikeRack.z, ry: def.bikeRack.ry, groundY: rkGy,
      footprintR: def.bikeRack.footprintR
    });
    rack.position.set(def.bikeRack.x, rkGy, def.bikeRack.z);
    rack.rotation.y = def.bikeRack.ry;
    boxMesh(rack, 2.2, 0.08, 0.5, steelMat, 0, 0.04, 0).name = 'commercial-hub-p27-bike-rack-base';
    for (let hi = 0; hi < 5; hi++) {
      const hx = -0.88 + hi * 0.44;
      boxMesh(rack, 0.06, 0.72, 0.06, steelMat, hx, 0.4, -0.18).name = 'commercial-hub-p27-bike-rack-hoop';
      boxMesh(rack, 0.06, 0.72, 0.06, steelMat, hx, 0.4, 0.18).name = 'commercial-hub-p27-bike-rack-hoop';
      boxMesh(rack, 0.06, 0.06, 0.42, steelMat, hx, 0.76, 0).name = 'commercial-hub-p27-bike-rack-hoop-top';
    }
  }
  /* (3) Baumarkt: 3 Holzpaletten (Zement/Dachziegel) + Lattenregal. */
  {
    const def = L.baumarkt;
    const gy0 = hAt(def.pallets[0].x, def.pallets[0].z);
    const g = commercialSubGroup(root, 'commercial-hub-p27-baumarkt', {
      isCommercialHubP27Group: true, kind: 'baumarkt', id: def.id,
      label: def.label, x: def.pallets[1].x, z: def.pallets[1].z, groundY: gy0
    });
    for (const p of def.pallets) {
      const gy = hAt(p.x, p.z);
      const pg = commercialSubGroup(g, `commercial-hub-p27-pallet-${p.id}`, {
        isCommercialHubPallet: true, kind: 'pallet', id: p.id, load: p.load,
        x: p.x, z: p.z, ry: p.ry, groundY: gy, footprintR: p.footprintR
      });
      pg.position.set(p.x, gy, p.z);
      pg.rotation.y = p.ry;
      for (let bi = 0; bi < 5; bi++) {
        boxMesh(pg, 1.2, 0.035, 0.16, woodMat, 0, 0.145, -0.42 + bi * 0.21)
          .name = `commercial-hub-p27-pallet-${p.id}-deck`;
      }
      for (const bx of [-0.5, 0, 0.5]) {
        boxMesh(pg, 0.14, 0.11, 1.0, woodMat, bx, 0.07, 0).name = `commercial-hub-p27-pallet-${p.id}-block`;
      }
      if (p.load === 'cement' || p.load === 'mixed') {
        const rows = p.load === 'cement' ? 3 : 2;
        for (let si = 0; si < rows; si++) {
          const sack = boxMesh(pg, 0.78, 0.17, 0.55, cementMat, (si % 2 ? 0.08 : -0.06), 0.26 + si * 0.18, 0);
          sack.rotation.y = (si % 2 ? 0.09 : -0.07);
          sack.name = `commercial-hub-p27-pallet-${p.id}-cement-sack`;
        }
      }
      if (p.load === 'tiles' || p.load === 'mixed') {
        const baseY = p.load === 'mixed' ? 0.66 : 0.2;
        const offX = p.load === 'mixed' ? 0.22 : 0;
        for (let ti2 = 0; ti2 < 5; ti2++) {
          const tile = boxMesh(pg, 0.72, 0.045, 0.5, tileMat, offX, baseY + ti2 * 0.055, (ti2 % 2 ? 0.03 : -0.03));
          tile.rotation.y = (ti2 % 2 ? 0.06 : -0.05);
          tile.name = `commercial-hub-p27-pallet-${p.id}-roof-tile`;
        }
      }
    }
    const rkGy = hAt(def.rack.x, def.rack.z);
    const rk = commercialSubGroup(g, 'commercial-hub-p27-lath-rack', {
      isCommercialHubLathRack: true, kind: 'lathRack', id: 'lath-rack',
      x: def.rack.x, z: def.rack.z, ry: def.rack.ry, groundY: rkGy,
      footprintR: def.rack.footprintR
    });
    rk.position.set(def.rack.x, rkGy, def.rack.z);
    rk.rotation.y = def.rack.ry;
    for (const [px, pz] of [[-0.85, -0.3], [0.85, -0.3], [-0.85, 0.3], [0.85, 0.3]]) {
      boxMesh(rk, 0.09, 1.7, 0.09, rackWoodMat, px, 0.85, pz).name = 'commercial-hub-p27-rack-post';
    }
    for (let si2 = 0; si2 < 3; si2++) {
      const sy = 0.32 + si2 * 0.55;
      for (let li = 0; li < 4; li++) {
        boxMesh(rk, 1.8, 0.04, 0.13, rackWoodMat, 0, sy, -0.24 + li * 0.16)
          .name = 'commercial-hub-p27-rack-lath';
      }
    }
    boxMesh(rk, 1.8, 0.07, 0.07, rackWoodMat, 0, 1.68, 0.3).name = 'commercial-hub-p27-rack-topbar';
  }
  /* (4) Bank-Vorplatz: 2 Bistro-Tische mit roten Schirmen + Geldautomat. */
  {
    const def = L.bank;
    const gy0 = hAt(def.atm.x, def.atm.z);
    const g = commercialSubGroup(root, 'commercial-hub-p27-bank', {
      isCommercialHubP27Group: true, kind: 'bank', id: def.id,
      label: def.label, x: def.atm.x, z: def.atm.z, groundY: gy0
    });
    for (const t of def.tables) {
      const gy = hAt(t.x, t.z);
      const tg = commercialSubGroup(g, `commercial-hub-p27-bistro-${t.id}`, {
        isCommercialHubBistroTable: true, kind: 'bistroTable', id: t.id,
        x: t.x, z: t.z, ry: t.ry, groundY: gy, footprintR: t.footprintR
      });
      tg.position.set(t.x, gy, t.z);
      tg.rotation.y = t.ry;
      const top = new THREE.Mesh(new THREE.CylinderGeometry(0.58, 0.58, 0.05, 18), bistroMat);
      top.name = `commercial-hub-p27-bistro-${t.id}-top`;
      top.position.y = 0.74;
      top.castShadow = true;
      top.receiveShadow = true;
      tg.add(top);
      const leg = new THREE.Mesh(new THREE.CylinderGeometry(0.04, 0.05, 0.72, 8), steelMat);
      leg.name = `commercial-hub-p27-bistro-${t.id}-leg`;
      leg.position.y = 0.37;
      tg.add(leg);
      const foot = new THREE.Mesh(new THREE.CylinderGeometry(0.26, 0.3, 0.05, 14), steelMat);
      foot.name = `commercial-hub-p27-bistro-${t.id}-foot`;
      foot.position.y = 0.03;
      tg.add(foot);
      const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.025, 0.025, 2.75, 8), steelMat);
      pole.name = `commercial-hub-p27-bistro-${t.id}-umbrella-pole`;
      pole.position.y = 1.38;
      tg.add(pole);
      const canopy = new THREE.Mesh(new THREE.ConeGeometry(1.38, 0.55, 10), umbrellaMat);
      canopy.name = `commercial-hub-p27-bistro-${t.id}-umbrella`;
      canopy.position.y = 2.62;
      canopy.castShadow = true;
      tg.add(canopy);
      for (const ca of [0.5, 0.5 + Math.PI]) {
        const cx = Math.sin(ca) * 0.92;
        const cz = Math.cos(ca) * 0.92;
        const chair = commercialSubGroup(tg, `commercial-hub-p27-bistro-${t.id}-chair`, {
          isCommercialHubBistroChair: true, kind: 'bistroChair', id: t.id
        });
        chair.position.set(cx, 0, cz);
        chair.rotation.y = ca + Math.PI;
        boxMesh(chair, 0.44, 0.05, 0.42, chairMat, 0, 0.46, 0).name = `commercial-hub-p27-bistro-${t.id}-chair-seat`;
        boxMesh(chair, 0.44, 0.5, 0.05, chairMat, 0, 0.74, -0.2).name = `commercial-hub-p27-bistro-${t.id}-chair-back`;
        for (const [lx, lz] of [[-0.18, -0.17], [0.18, -0.17], [-0.18, 0.17], [0.18, 0.17]]) {
          boxMesh(chair, 0.05, 0.46, 0.05, chairMat, lx, 0.23, lz).name = `commercial-hub-p27-bistro-${t.id}-chair-leg`;
        }
      }
    }
    const atm = commercialSubGroup(g, 'commercial-hub-p27-atm', {
      isCommercialHubAtm: true, kind: 'atm', id: 'atm',
      x: def.atm.x, z: def.atm.z, ry: def.atm.ry, groundY: gy0,
      footprintR: def.atm.footprintR
    });
    atm.position.set(def.atm.x, gy0, def.atm.z);
    atm.rotation.y = def.atm.ry;
    boxMesh(atm, 0.92, 1.52, 0.5, atmMat, 0, 0.76, 0).name = 'commercial-hub-p27-atm-body';
    const fascia = boxMesh(atm, 0.78, 0.34, 0.06, atmMat, 0, 1.28, 0.28);
    fascia.name = 'commercial-hub-p27-atm-fascia';
    fascia.castShadow = false;
    fascia.userData = { isCommercialHubAtmPanel: true, kind: 'atmPanel', id: 'bank' };
    boxMesh(atm, 0.56, 0.4, 0.05, stdMat(0x14181f, 0.3, 0.2), 0, 0.92, 0.27).name = 'commercial-hub-p27-atm-screen';
    boxMesh(atm, 0.5, 0.08, 0.05, steelMat, 0, 0.62, 0.27).name = 'commercial-hub-p27-atm-slot';
    boxMesh(atm, 1.0, 0.1, 0.62, steelMat, 0, 1.57, 0).name = 'commercial-hub-p27-atm-hood';
  }
  root.userData.groupCount = 4;
  root.userData.priceMastCount = 1;
  root.userData.airWaterCount = 1;
  root.userData.shelterCount = 1;
  root.userData.trolleyCount = C.trolleyCount;
  root.userData.bikeRackCount = 1;
  root.userData.palletCount = L.baumarkt.pallets.length;
  root.userData.rackCount = 1;
  root.userData.bistroTableCount = L.bank.tables.length;
  root.userData.atmCount = 1;
  root.userData.priceMaterials = [priceMat];
  root.userData.priceMaterial = priceMat;
  root.userData.atmMaterials = [atmMat];
  root.userData.atmMaterial = atmMat;
  return root;
}
/* Schaltet LED-Preistafel (tags 0,4 / abends+nachts 2,4) und
   Geldautomat-Blende (tags 0,3 / nachts 2,0) eines Hub-Baums
   (Gruppe, Array oder Teilbaum) ueber ruralLightOnAt um.
   Rueckgabe: Anzahl umgeschalteter Blenden. Ohne Baum: 0. */
export function updateCommercialHubP27(hub, hour) {
  const priceIntensity = commercialPriceIntensityAt(hour);
  const atmIntensity = commercialAtmIntensityAt(hour);
  let updated = 0;
  const apply = (o) => {
    if (!o || !o.material || !('emissiveIntensity' in o.material)) return;
    if (o.userData && o.userData.isCommercialHubPricePanel) {
      o.material.emissiveIntensity = priceIntensity;
      updated++;
    } else if (o.userData && o.userData.isCommercialHubAtmPanel) {
      o.material.emissiveIntensity = atmIntensity;
      updated++;
    }
  };
  if (Array.isArray(hub)) {
    for (const h of hub) if (h && typeof h.traverse === 'function') h.traverse(apply);
  } else if (hub && typeof hub.traverse === 'function') {
    hub.traverse(apply);
  }
  return updated;
}
/* ---- Campus-Torhaus, Leuchtpylon & Fahrrad-Unterstand (Pfeiler 29,
   Web, echte 1:1-Proportionen): LAB-Pfoertnerhaus (3,65 m hoch:
   Klinker-Sockel, 4 Waende, ueberstehendes Flachdach 3,45..3,65 m,
   2,45-m-Tuer, rundum Glasfenster - tags emissiveIntensity 0,25,
   abends/nachts warmgold 2,0 ueber updateCampusGateP29) am Westrand
   des Vorhofs (-10,5 / 13), 4,50-m-Leuchtpylon "LAB
   BRAMSCHE-HESEPE" (Anthrazit-Stahl 0..4,50 m, blau-weisse
   Leuchttafel tags 0,35 / nachts 2,2, gelber Akzentstreifen) an der
   Hauptstrasse (20 / 26,5, >= 4,5 m von jeder Fahrbahnmitte,
   Bulli-Zone frei), ueberdachter Campus-Fahrrad-Unterstand
   (Glasdach 2,62..2,70 m, 4 Pfosten, 4 Fahrrad-Buegel) am West-Hof
   (-16, 26) und 6 flache helle Naturstein-Trittplatten (Mitte
   ground + 0,03 m) als Fuehrung vom Pfoertnerhaus-Tuerweg zum
   Unterstand als EINE Gruppe `hesepe-campus-gate-p29`
   (userData.isDynamicEffect = true, 0 neue PointLights,
   statisches Welt-Budget unveraendert 353 / 27 / 3985). Alle Teile
   stehen exakt auf heightAt(x, z) (Standard: groundHeightAt) und
   bleiben frei von LAB-Tuerachse (x = 0), Tor-Zufahrt,
   Bulli-Parkzone (4,5 / 13,5, r = 4,2), Wallbox (11,5 / 13,5),
   Pavillon (21, 18), Garten-Beeten (-20, 15 / 19 / 23),
   Glascontainern (-26, 8 / 9,4 / 10,8) und allen Strassen. ---- */
export const CAMPUS_GATE_P29_CFG = {
  gatehouseH: 3.65, gateWallTopY: 3.45, gateRoofThick: 0.2, gateRoofOverhang: 0.35,
  gateW: 3.6, gateD: 3.0, gateWallThick: 0.24, gatePlinthH: 0.45, gateFloorTopY: 0.12,
  gateDoorW: 1.0, gateDoorH: 2.45,
  gatePlinthColor: 0x7d4636, gateWallColor: 0xe3d5bd, gateRoofColor: 0x35383b,
  gateDoorColor: 0x2e4a5e, gateFrameColor: 0x2b2f2c,
  glassColor: 0xffc65c, glassBaseColor: 0x35505c,
  glassDayIntensity: 0.25, glassNightIntensity: 2.0,
  pylonH: 4.5, pylonShaftTopY: 3.1, pylonShaftW: 0.52, pylonShaftD: 0.34,
  pylonHousingW: 2.4, pylonHousingH: 1.4, pylonHousingD: 0.2,
  pylonPanelW: 2.2, pylonPanelH: 0.92,
  pylonColor: 0x2e3236, pylonBaseColor: 0x7d786a, pylonStripeColor: 0xf2c200,
  pylonPanelBlue: '#1d4e89', pylonPanelText: 'LAB BRAMSCHE-HESEPE',
  panelDayIntensity: 0.35, panelNightIntensity: 2.2,
  shelterRoofTopY: 2.7, shelterRoofThick: 0.08, shelterLen: 4.8, shelterDep: 2.2,
  shelterPostColor: 0x3a4046, shelterPadColor: 0x9a9484,
  slabW: 1.1, slabD: 0.7, slabThick: 0.06, slabYOffset: 0.03, slabColor: 0xd8d2c2
};
export const CAMPUS_GATE_P29_LAYOUT = {
  axisX: 0, axisLabel: 'LAB-Zufahrt / Tuerachse x = 0',
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 },
  wallbox: { x: 11.5, z: 13.5, footprintR: 0.55 },
  pavillon: { x: 21, z: 18, footprintR: 2.7 },
  gartenBed: { x: -20, z: 23, halfDiagR: 1.41 },
  glassContainer: { x: -26, z: 9.4, footprintR: 0.8 },
  hall: { outerX: 14.2, outerZ: 8.2 },
  gatehouse: { id: 'pfoertnerhaus', label: 'LAB-Pfoertnerhaus', x: -10.5, z: 13, ry: 0, footprintR: 2.35, obstacleR: 2.5 },
  pylon: { id: 'leuchtpylon', label: 'LAB-Leuchtpylon', x: 20, z: 26.5, ry: 0, footprintR: 1.25, obstacleR: 0.6 },
  shelter: {
    id: 'fahrrad-unterstand', label: 'Campus-Fahrrad-Unterstand', x: -16, z: 26, ry: 0, footprintR: 2.74,
    posts: [
      { id: 'nord-west', dx: -2.3, dz: -1.0 }, { id: 'nord-ost', dx: 2.3, dz: -1.0 },
      { id: 'sued-west', dx: -2.3, dz: 1.0 }, { id: 'sued-ost', dx: 2.3, dz: 1.0 }
    ],
    racks: [
      { id: 'buegel-1', x: -1.8, z: 0.45 }, { id: 'buegel-2', x: -0.6, z: 0.45 },
      { id: 'buegel-3', x: 0.6, z: 0.45 }, { id: 'buegel-4', x: 1.8, z: 0.45 }
    ]
  },
  slabs: [
    { id: 'trittplatte-1', label: 'Naturstein-Trittplatte 1 (Pfoertnerhaus-Tuer)', x: -10.5, z: 15.8, ry: -0.46365, footprintR: 0.65 },
    { id: 'trittplatte-2', label: 'Naturstein-Trittplatte 2', x: -11.4, z: 17.6, ry: -0.46365, footprintR: 0.65 },
    { id: 'trittplatte-3', label: 'Naturstein-Trittplatte 3', x: -12.3, z: 19.4, ry: -0.46365, footprintR: 0.65 },
    { id: 'trittplatte-4', label: 'Naturstein-Trittplatte 4', x: -13.2, z: 21.2, ry: -0.46365, footprintR: 0.65 },
    { id: 'trittplatte-5', label: 'Naturstein-Trittplatte 5', x: -14.1, z: 23.0, ry: -0.46365, footprintR: 0.65 },
    { id: 'trittplatte-6', label: 'Naturstein-Trittplatte 6 (Unterstand)', x: -14.9, z: 24.4, ry: -0.46365, footprintR: 0.65 }
  ]
};
export function campusGateGlassIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? CAMPUS_GATE_P29_CFG.glassNightIntensity
    : CAMPUS_GATE_P29_CFG.glassDayIntensity;
}
export function campusGatePanelIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? CAMPUS_GATE_P29_CFG.panelNightIntensity
    : CAMPUS_GATE_P29_CFG.panelDayIntensity;
}
/* Pfoertnerhaus, Leuchtpylon, Fahrrad-Unterstand und 6 Trittplatten
   als EINE Gruppe `hesepe-campus-gate-p29`
   (userData.isDynamicEffect = true, 0 neue PointLights): jede
   Untergruppe steht exakt auf heightAt(x, z) (Standard:
   groundHeightAt), Fenster-Glas (tags 0,25, abends/nachts warmgold
   2,0) und Leuchttafel (tags 0,35, nachts 2,2) laufen nur ueber
   emissiveIntensity und folgen in updateCampusGateP29 der Stunde. */
export function createCampusGateP29(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = CAMPUS_GATE_P29_CFG;
  const L = CAMPUS_GATE_P29_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-campus-gate-p29';
  root.userData.isDynamicEffect = true;
  root.userData.gatehouseId = L.gatehouse.id;
  root.userData.pylonId = L.pylon.id;
  root.userData.shelterId = L.shelter.id;
  root.userData.slabCount = L.slabs.length;
  root.userData.rackCount = L.shelter.racks.length;
  root.userData.postCount = L.shelter.posts.length;
  const plinthMat = stdMat(C.gatePlinthColor, 0.9, 0);
  const wallMat = stdMat(C.gateWallColor, 0.85, 0);
  const roofMat = stdMat(C.gateRoofColor, 0.6, 0.3);
  const doorMat = stdMat(C.gateDoorColor, 0.5, 0.2);
  const frameMat = stdMat(C.gateFrameColor, 0.5, 0.4);
  const steelMat = stdMat(C.pylonColor, 0.45, 0.65);
  const concreteMat = stdMat(C.pylonBaseColor, 0.95, 0);
  const stripeMat = stdMat(C.pylonStripeColor, 0.5, 0.1);
  const postMat = stdMat(C.shelterPostColor, 0.45, 0.65);
  const padMat = stdMat(C.shelterPadColor, 0.95, 0);
  const slabMat = stdMat(C.slabColor, 0.9, 0);
  const glassMat = new THREE.MeshStandardMaterial({
    color: C.glassBaseColor, emissive: C.glassColor,
    emissiveIntensity: C.glassDayIntensity, roughness: 0.25, metalness: 0.1
  });
  const roofGlassMat = new THREE.MeshStandardMaterial({
    color: 0xbcd8e2, transparent: true, opacity: 0.45,
    roughness: 0.15, metalness: 0.1, side: THREE.DoubleSide
  });
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const subGroup = (kind, def, prefix) => {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = `${prefix}-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isCampusGateP29Part: true, kind, id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy, footprintR: def.footprintR || 0
    };
    root.add(g);
    return g;
  };
  /* ---- LAB-Pfoertnerhaus (3,60 x 3,00 m, 3,65 m hoch) ---- */
  {
    const def = L.gatehouse;
    const g = subGroup('gatehouse', def, 'campus-gatehouse');
    g.userData.heightM = C.gatehouseH;
    const hw = C.gateW / 2;
    const hd = C.gateD / 2;
    const wt = C.gateWallThick;
    const floorTop = C.gateFloorTopY;
    const plinthTop = floorTop + C.gatePlinthH;
    const wallTop = C.gateWallTopY;
    const segW = (C.gateW - C.gateDoorW) / 2;
    const segX = C.gateDoorW / 2 + segW / 2;
    const sideLen = C.gateD - 2 * wt;
    part(g, C.gateW + 0.2, floorTop, C.gateD + 0.2, concreteMat, 0, floorTop / 2, 0)
      .name = 'campus-gatehouse-bodenplatte';
    const plinthY = floorTop + C.gatePlinthH / 2;
    part(g, C.gateW, C.gatePlinthH, wt, plinthMat, 0, plinthY, -(hd - wt / 2)).name = 'campus-gatehouse-sockel-nord';
    part(g, segW, C.gatePlinthH, wt, plinthMat, -segX, plinthY, hd - wt / 2).name = 'campus-gatehouse-sockel-sued-west';
    part(g, segW, C.gatePlinthH, wt, plinthMat, segX, plinthY, hd - wt / 2).name = 'campus-gatehouse-sockel-sued-ost';
    part(g, wt, C.gatePlinthH, sideLen, plinthMat, -(hw - wt / 2), plinthY, 0).name = 'campus-gatehouse-sockel-west';
    part(g, wt, C.gatePlinthH, sideLen, plinthMat, hw - wt / 2, plinthY, 0).name = 'campus-gatehouse-sockel-ost';
    const wallH = wallTop - plinthTop;
    const wallY = plinthTop + wallH / 2;
    part(g, C.gateW, wallH, wt, wallMat, 0, wallY, -(hd - wt / 2)).name = 'campus-gatehouse-wand-nord';
    part(g, segW, wallH, wt, wallMat, -segX, wallY, hd - wt / 2).name = 'campus-gatehouse-wand-sued-west';
    part(g, segW, wallH, wt, wallMat, segX, wallY, hd - wt / 2).name = 'campus-gatehouse-wand-sued-ost';
    const doorTopAbs = floorTop + C.gateDoorH;
    part(g, C.gateDoorW, wallTop - doorTopAbs, wt, wallMat, 0, (doorTopAbs + wallTop) / 2, hd - wt / 2)
      .name = 'campus-gatehouse-sturz';
    part(g, wt, wallH, sideLen, wallMat, -(hw - wt / 2), wallY, 0).name = 'campus-gatehouse-wand-west';
    part(g, wt, wallH, sideLen, wallMat, hw - wt / 2, wallY, 0).name = 'campus-gatehouse-wand-ost';
    const addWindow = (id, w, h, x, y, z, ry) => {
      const wg = new THREE.Group();
      wg.name = `campus-gatehouse-fenster-${id}`;
      wg.position.set(x, y, z);
      wg.rotation.y = ry;
      wg.userData = { isCampusGateP29Part: true, kind: 'gateWindow', id, groundY: g.userData.groundY };
      const frame = part(wg, w + 0.14, h + 0.14, 0.04, frameMat, 0, 0, 0.02);
      frame.name = `campus-gatehouse-fenster-${id}-rahmen`;
      const pane = part(wg, w, h, 0.06, glassMat, 0, 0, 0.05);
      pane.name = `campus-gatehouse-fenster-${id}-glas`;
      pane.castShadow = false;
      pane.userData = { isCampusGateP29Part: true, isCampusGateGlass: true, kind: 'gateGlass', id };
      part(wg, 0.05, h, 0.07, frameMat, 0, 0, 0.05).name = `campus-gatehouse-fenster-${id}-steg`;
      g.add(wg);
      return wg;
    };
    const winY = 1.575;
    addWindow('sued-west', 0.9, 1.15, -1.12, winY, hd, 0);
    addWindow('sued-ost', 0.9, 1.15, 1.12, winY, hd, 0);
    addWindow('nord-west', 0.9, 1.15, -1.12, winY, -hd, Math.PI);
    addWindow('nord-ost', 0.9, 1.15, 1.12, winY, -hd, Math.PI);
    addWindow('ost', 1.6, 1.15, hw, winY, 0, Math.PI / 2);
    addWindow('west', 1.6, 1.15, -hw, winY, 0, -Math.PI / 2);
    const door = part(g, C.gateDoorW, C.gateDoorH, 0.07, doorMat, 0, floorTop + C.gateDoorH / 2, hd - wt / 2);
    door.name = 'campus-gatehouse-tuer';
    door.userData = {
      isCampusGateP29Part: true, kind: 'gateDoor', id: 'tuer',
      doorW: C.gateDoorW, doorH: C.gateDoorH, baseY: floorTop
    };
    part(g, 0.22, 0.05, 0.1, frameMat, 0.36, 1.1, hd - wt / 2 + 0.08).name = 'campus-gatehouse-tuergriff';
    part(g, 1.5, floorTop, 0.65, concreteMat, 0, floorTop / 2, hd + 0.325).name = 'campus-gatehouse-tuerstufe';
    const roof = part(g, C.gateW + 2 * C.gateRoofOverhang, C.gateRoofThick, C.gateD + 2 * C.gateRoofOverhang,
      roofMat, 0, wallTop + C.gateRoofThick / 2, 0);
    roof.name = 'campus-gatehouse-dach';
    roof.userData = { isCampusGateP29Part: true, kind: 'gateRoof', id: 'dach', roofY0: wallTop, roofY1: C.gatehouseH };
  }
  /* ---- Leuchtpylon LAB BRAMSCHE-HESEPE (0..4,50 m) ---- */
  {
    const def = L.pylon;
    const g = subGroup('pylon', def, 'campus-gate-pylon');
    g.userData.heightM = C.pylonH;
    part(g, 0.95, 0.3, 0.65, concreteMat, 0, 0.15, 0).name = 'campus-gate-pylon-sockel';
    const shaftH = C.pylonShaftTopY - 0.3;
    part(g, C.pylonShaftW, shaftH, C.pylonShaftD, steelMat, 0, 0.3 + shaftH / 2, 0)
      .name = 'campus-gate-pylon-schaft';
    const housingY0 = C.pylonShaftTopY;
    const housingY = housingY0 + C.pylonHousingH / 2;
    part(g, C.pylonHousingW, C.pylonHousingH, C.pylonHousingD, steelMat, 0, housingY, 0)
      .name = 'campus-gate-pylon-gehaeuse';
    part(g, C.pylonHousingW, 0.18, C.pylonHousingD + 0.02, stripeMat, 0, housingY0 + 0.09, 0)
      .name = 'campus-gate-pylon-streifen';
    let panelMat;
    if (typeof document !== 'undefined' && document.createElement) {
      const cv = document.createElement('canvas');
      cv.width = 512;
      cv.height = 214;
      const c2 = cv.getContext('2d');
      c2.fillStyle = C.pylonPanelBlue;
      c2.fillRect(0, 0, 512, 214);
      c2.strokeStyle = '#f2f5f8';
      c2.lineWidth = 8;
      c2.strokeRect(10, 10, 492, 194);
      c2.fillStyle = '#ffffff';
      c2.textAlign = 'center';
      c2.font = '800 74px "Red Hat Display", Arial, sans-serif';
      c2.fillText('LAB', 256, 92);
      c2.font = '800 46px "Red Hat Display", Arial, sans-serif';
      c2.fillText('BRAMSCHE-HESEPE', 256, 162);
      const tex = new THREE.CanvasTexture(cv);
      tex.colorSpace = THREE.SRGBColorSpace;
      tex.anisotropy = 4;
      panelMat = new THREE.MeshStandardMaterial({
        map: tex, emissive: 0xffffff, emissiveMap: tex,
        emissiveIntensity: C.panelDayIntensity, roughness: 0.4, metalness: 0
      });
    } else {
      panelMat = new THREE.MeshStandardMaterial({
        color: 0x1d4e89, emissive: 0x8fb8e8,
        emissiveIntensity: C.panelDayIntensity, roughness: 0.4, metalness: 0
      });
    }
    const panel = part(g, C.pylonPanelW, C.pylonPanelH, 0.04, panelMat, 0, housingY + 0.08, C.pylonHousingD / 2 + 0.02);
    panel.name = 'campus-gate-pylon-tafel';
    panel.castShadow = false;
    panel.userData = {
      isCampusGateP29Part: true, isCampusGatePanel: true, kind: 'pylonPanel',
      id: 'tafel', text: C.pylonPanelText
    };
  }
  /* ---- Campus-Fahrrad-Unterstand (Glasdach 2,62..2,70 m) ---- */
  {
    const def = L.shelter;
    const g = subGroup('bikeShelter', def, 'campus-gate-shelter');
    g.userData.heightM = C.shelterRoofTopY;
    const padTop = 0.06;
    part(g, C.shelterLen + 0.2, padTop, C.shelterDep + 0.2, padMat, 0, padTop / 2, 0)
      .name = 'campus-gate-shelter-boden';
    const roofY0 = C.shelterRoofTopY - C.shelterRoofThick;
    for (const post of def.posts) {
      const postH = roofY0 - padTop;
      const m = part(g, 0.09, postH, 0.09, postMat, post.dx, padTop + postH / 2, post.dz);
      m.name = `campus-gate-shelter-pfosten-${post.id}`;
      m.userData = {
        isCampusGateP29Part: true, kind: 'shelterPost', id: post.id,
        x: def.x + post.dx, z: def.z + post.dz, groundY: g.userData.groundY
      };
    }
    part(g, C.shelterLen, 0.12, 0.08, postMat, 0, roofY0 - 0.06, -1.0).name = 'campus-gate-shelter-balken-nord';
    part(g, C.shelterLen, 0.12, 0.08, postMat, 0, roofY0 - 0.06, 1.0).name = 'campus-gate-shelter-balken-sued';
    part(g, 0.08, 0.12, C.shelterDep, postMat, -2.3, roofY0 - 0.06, 0).name = 'campus-gate-shelter-balken-west';
    part(g, 0.08, 0.12, C.shelterDep, postMat, 2.3, roofY0 - 0.06, 0).name = 'campus-gate-shelter-balken-ost';
    const roof = part(g, C.shelterLen + 0.15, C.shelterRoofThick, C.shelterDep + 0.15, roofGlassMat, 0, roofY0 + C.shelterRoofThick / 2, 0);
    roof.name = 'campus-gate-shelter-glasdach';
    roof.castShadow = false;
    roof.userData = {
      isCampusGateP29Part: true, kind: 'shelterRoof', id: 'glas',
      roofY0, roofY1: C.shelterRoofTopY
    };
    part(g, C.shelterLen - 0.2, 0.06, 0.05, postMat, 0, 1.1, -1.0).name = 'campus-gate-shelter-schiene';
    for (const rack of def.racks) {
      const rg = new THREE.Group();
      rg.name = `campus-gate-shelter-${rack.id}`;
      rg.position.set(rack.x, padTop, rack.z);
      rg.userData = {
        isCampusGateP29Part: true, kind: 'bikeRack', id: rack.id,
        x: def.x + rack.x, z: def.z + rack.z, groundY: g.userData.groundY
      };
      part(rg, 0.05, 0.75, 0.05, postMat, -0.28, 0.375, 0).name = `campus-gate-shelter-${rack.id}-bein-west`;
      part(rg, 0.05, 0.75, 0.05, postMat, 0.28, 0.375, 0).name = `campus-gate-shelter-${rack.id}-bein-ost`;
      part(rg, 0.61, 0.05, 0.05, postMat, 0, 0.75, 0).name = `campus-gate-shelter-${rack.id}-querrohr`;
      g.add(rg);
    }
  }
  /* ---- 6 Naturstein-Trittplatten (Mitte ground + 0,03 m) ---- */
  for (const def of L.slabs) {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = `campus-gate-slab-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isCampusGateP29Part: true, kind: 'steppingSlab', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy,
      slabY: gy + C.slabYOffset, footprintR: def.footprintR || 0
    };
    const m = part(g, C.slabW, C.slabThick, C.slabD, slabMat, 0, C.slabYOffset, 0);
    m.name = `campus-gate-slab-${def.id}-platte`;
    m.castShadow = false;
    root.add(g);
  }
  root.userData.gatehouseCount = 1;
  root.userData.pylonCount = 1;
  root.userData.shelterCount = 1;
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  return root;
}
/* Schaltet Pfoertnerhaus-Fenster (tags 0,25, abends/nachts warmgold
   2,0) und Leuchtpylon-Tafel (tags 0,35, nachts 2,2) eines P29-Baums
   (Gruppe, Array oder Teilbaum) ueber reines emissive um - 0 neue
   PointLights. Rueckgabe: umgeschaltete Fenster/Tafeln plus die
   beiden Intensitaeten. Ohne Baum: 0/0. */
export function updateCampusGateP29(p29, hour) {
  const glassIntensity = campusGateGlassIntensityAt(hour);
  const panelIntensity = campusGatePanelIntensityAt(hour);
  let glass = 0;
  let panel = 0;
  const apply = (o) => {
    if (!o || !o.userData || !o.material || !('emissiveIntensity' in o.material)) return;
    if (o.userData.isCampusGateGlass) {
      o.material.emissiveIntensity = glassIntensity;
      glass++;
    } else if (o.userData.isCampusGatePanel) {
      o.material.emissiveIntensity = panelIntensity;
      panel++;
    }
  };
  if (Array.isArray(p29)) {
    for (const s of p29) if (s && typeof s.traverse === 'function') s.traverse(apply);
  } else if (p29 && typeof p29.traverse === 'function') {
    p29.traverse(apply);
  }
  return { glass, panel, glassIntensity, panelIntensity };
}

/* ---- Grafik-Detail Pfeiler 30 (Web): 5,8-m-Stichkanal-Schleuse und
   zweigeschossiges Steuerhaus, 3,8-m-Wertstoffhof-Rampe und 6,8-m-Kanal-
   Laternen als EINE Gruppe `hesepe-canal-lock-p30`
   (userData.isDynamicEffect = true, 0 neue PointLights, statisches
   Welt-Mesh-Budget unveraendert 353 / 27 / 3985). Die Schleuse liegt
   am Stichkanal (canalX = 460) bei z = -20, noerdlich und weit abseits
   der B218-Bruecke (z = 140) und des Anlegers (451,2 / 78): Beton-
   Widerlager beidseits des Kanals, schweres Stahl-Schleusentor mit
   weiss-rotem Warnstreifen, verglaste Steuerkanzel (tags 0,25,
   abends/nachts warmgold 2,0) und gruen-rote Schleusen-Ampel (gruen
   staendig 2,2 emittierend, rot abgedimmt). Der Hesepe Wertstoffhof /
   Bauhof steht als offene Stahlhalle (Dachhoehe 3,8 m) im Gewerbe-
   gebiet mit 3 farbigen Abroll-Containern (Blau Altpapier, Gruen
   Gruenschnitt, Gelb Wertstoff) und gelb-schwarzer Schranke, >= 8 m
   von Fahrbahnmitten und Gebaeuden. Dazu 4 hohe Kanal-/Bruecken-
   Laternen (Masthoehe 6,8 m, Leuchtkopf tags 0,2, abends/nachts 2,2)
   und 2 Kanal-Kilometertafeln, >= 4,5 m von Fahrbahnmitten. Alles
   steht exakt auf heightAt(x, z) (Standard: groundHeightAt). ---- */
export const CANAL_LOCK_P30_CFG = {
  lock: {
    gateW: 13.4, gateH: 3.4, gateT: 0.7, gateBaseY: -0.6,
    wallW: 1.6, wallH: 2.2, wallLen: 12,
    concreteColor: 0x9a9484, concreteDarkColor: 0x7d786a,
    steelColor: 0x46525e, steelDarkColor: 0x2e3236,
    stripeRed: 0xc23b2a, stripeWhite: 0xf2f0e6, stripeCount: 9, stripeH: 0.55
  },
  controlHouse: {
    w: 10, d: 7, totalH: 5.8, egH: 2.9, ogH: 2.6, roofT: 0.3,
    wallColor: 0xe3d5bd, ogColor: 0xd8cdb4, roofColor: 0x4a4238,
    doorColor: 0x33526b, frameColor: 0x2e3236,
    glassColor: 0x9fc4d8, glassEmissive: 0xffc084,
    glassDayIntensity: 0.25, glassNightIntensity: 2.0
  },
  signal: {
    postH: 3.4, headW: 0.55, headH: 1.25, lampR: 0.17,
    postColor: 0x8a9096, headColor: 0x22252a,
    greenColor: 0x18c95e, redColor: 0xe02a1e,
    onIntensity: 2.2, offIntensity: 0.18
  },
  depot: {
    hallW: 18, hallD: 10, roofH: 3.8, roofT: 0.3, postH: 3.5, postSize: 0.28,
    steelColor: 0x5a6b7a, roofColor: 0x6b7280, wallColor: 0xa8b4bc,
    floorColor: 0x9a9484,
    containerL: 6, containerW: 2.5, containerH: 1.8,
    barrierYellow: 0xf2c117, barrierBlack: 0x222222,
    barrierArmLen: 4.5, barrierArmY: 1.05, barrierSegments: 6,
    minRoadClearM: 8, minBuildingClearM: 8
  },
  lantern: {
    count: 4, mastH: 6.8, poleTopY: 6.5, poleR: 0.11, baseR: 0.3,
    poleColor: 0x3a4046, headColor: 0x2e3236,
    lampColor: 0xffe6b0, dayIntensity: 0.2, nightIntensity: 2.2,
    minRoadClearM: 4.5
  },
  kmSign: {
    count: 2, postH: 2.3, panelW: 1.7, panelH: 1.05,
    bg: '#1d4e89', fg: '#ffffff', minRoadClearM: 4.5
  }
};
export const CANAL_LOCK_P30_LAYOUT = {
  lock: { id: 'stichkanal-schleuse', label: 'Stichkanal-Schleuse Hesepe', x: 460, z: -20, ry: 0 },
  wallWest: { id: 'widerlager-west', label: 'Beton-Widerlager West', x: 452.6, z: -20 },
  wallEast: { id: 'widerlager-ost', label: 'Beton-Widerlager Ost', x: 467.4, z: -20 },
  gate: { id: 'schleusentor', label: 'Schweres Stahl-Schleusentor', x: 460, z: -20 },
  controlHouse: {
    id: 'schleusen-steuerhaus', label: 'Schleusen-Steuerhaus',
    x: 444, z: -20, ry: 0, w: 10, d: 7, totalH: 5.8,
    footprint: { hw: 6, hd: 4.5 }, obstacleR: 6.5
  },
  signal: { id: 'schleusen-ampel', label: 'Schleusen-Ampel Gruen-Rot', x: 450.4, z: -27.6, ry: 0 },
  depot: {
    id: 'hesepe-wertstoffhof', label: 'Hesepe Wertstoffhof / Bauhof',
    x: 315, z: -30, ry: 0, hallW: 18, hallD: 10, roofH: 3.8,
    footprint: { hw: 13, hd: 10 }, obstacleR: 10
  },
  containers: [
    { id: 'container-altpapier', label: 'Abrollcontainer Altpapier Blau', x: 308, z: -40, ry: 0, color: 0x1d4e89, text: 'ALTPAPIER' },
    { id: 'container-gruenschnitt', label: 'Abrollcontainer Gruenschnitt Gruen', x: 315, z: -40, ry: 0, color: 0x2e7a3a, text: 'GRUENSCHNITT' },
    { id: 'container-wertstoff', label: 'Abrollcontainer Wertstoff Gelb', x: 322, z: -40, ry: 0, color: 0xf2c117, text: 'WERTSTOFF' }
  ],
  barrier: { id: 'hof-schranke', label: 'Gelb-Schwarze Hof-Schranke', x: 288, z: -30, ry: 0 },
  lanterns: [
    { id: 'schleuse-west', label: 'Kanal-Laterne Schleuse West', x: 449, z: -26, ry: 0 },
    { id: 'schleuse-ost', label: 'Kanal-Laterne Schleuse Ost', x: 471.5, z: -14, ry: Math.PI },
    { id: 'bruecke-west', label: 'Bruecken-Laterne West B218', x: 448, z: 152, ry: 0 },
    { id: 'bruecke-ost', label: 'Bruecken-Laterne Ost B218', x: 472, z: 128, ry: Math.PI }
  ],
  kmSigns: [
    { id: 'km-tafel-nord', label: 'Kanal-Kilometertafel Nord', x: 449, z: -8, ry: Math.PI, text: 'STICHKANAL km 8,2' },
    { id: 'km-tafel-sued', label: 'Kanal-Kilometertafel Sued', x: 471, z: 8, ry: 0, text: 'STICHKANAL km 21,7' }
  ]
};
export function canalLockKanzelIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? CANAL_LOCK_P30_CFG.controlHouse.glassNightIntensity
    : CANAL_LOCK_P30_CFG.controlHouse.glassDayIntensity;
}
export function canalLockLanternIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? CANAL_LOCK_P30_CFG.lantern.nightIntensity
    : CANAL_LOCK_P30_CFG.lantern.dayIntensity;
}
/* Alle Teile als EINE Gruppe `hesepe-canal-lock-p30`
   (userData.isDynamicEffect = true, 0 neue PointLights): Schleuse
   mit Widerlagern, Schleusentor und Warnstreifen, zweigeschossiges
   Steuerhaus mit verglaster Steuerkanzel, Schleusen-Ampel, offene
   Wertstoffhof-Halle mit 3 Abroll-Containern und Hof-Schranke,
   4 Kanal-Laternen und 2 Kanal-Kilometertafeln. Jede Untergruppe
   steht exakt auf heightAt(x, z) (Standard: groundHeightAt); die
   Kanzel-Verglasung und die Laternenkoepfe werden von
   updateCanalLockP30 ueber emissive gesteuert. */
export function createCanalLockP30(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = CANAL_LOCK_P30_CFG;
  const L = CANAL_LOCK_P30_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-canal-lock-p30';
  root.userData.isDynamicEffect = true;
  const steelMat = stdMat(C.lock.steelColor, 0.45, 0.65);
  const steelDarkMat = stdMat(C.lock.steelDarkColor, 0.5, 0.5);
  const concreteMat = stdMat(C.lock.concreteColor, 0.95, 0);
  const concreteDarkMat = stdMat(C.lock.concreteDarkColor, 0.95, 0);
  const stripeRedMat = stdMat(C.lock.stripeRed, 0.6, 0.1);
  const stripeWhiteMat = stdMat(C.lock.stripeWhite, 0.6, 0.1);
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  /* ----- Stichkanal-Schleuse: Widerlager, Schleusentor, Streifen ----- */
  const K = C.lock;
  const lockGy = hAt(L.lock.x, L.lock.z);
  const lock = new THREE.Group();
  lock.name = 'canal-lock-sluice';
  lock.position.set(L.lock.x, lockGy, L.lock.z);
  lock.rotation.y = L.lock.ry || 0;
  lock.userData = {
    isCanalLockP30: true, kind: 'schleuse', id: L.lock.id, label: L.lock.label,
    x: L.lock.x, z: L.lock.z, ry: L.lock.ry || 0, groundY: lockGy
  };
  root.add(lock);
  const gateCenterY = K.gateBaseY + K.gateH / 2;
  const gate = part(lock, K.gateW, K.gateH, K.gateT, steelMat, 0, gateCenterY, 0);
  gate.name = 'canal-lock-gate';
  gate.userData = { isCanalLockP30Part: true, kind: 'schleusentor', id: L.gate.id, label: L.gate.label };
  const gateTopY = K.gateBaseY + K.gateH;
  const beam = part(lock, K.gateW + 0.5, 0.42, K.gateT + 0.3, steelDarkMat, 0, gateTopY - 0.1, 0);
  beam.name = 'canal-lock-gate-beam';
  for (let i = 0; i < 5; i++) {
    const ribX = -K.gateW / 2 + 1.2 + i * ((K.gateW - 2.4) / 4);
    const rib = part(lock, 0.38, K.gateH - 0.3, 0.2, steelDarkMat, ribX, gateCenterY, -(K.gateT / 2 + 0.08));
    rib.name = `canal-lock-gate-rib-${i + 1}`;
  }
  const stripeW = K.gateW / K.stripeCount - 0.1;
  for (let i = 0; i < K.stripeCount; i++) {
    const sx = -K.gateW / 2 + stripeW / 2 + 0.05 + i * (K.gateW / K.stripeCount);
    const stripe = part(lock, stripeW, K.stripeH, 0.08,
      i % 2 === 0 ? stripeWhiteMat : stripeRedMat, sx, gateTopY - 0.55, -(K.gateT / 2 + 0.06));
    stripe.name = `canal-lock-gate-stripe-${i + 1}`;
    stripe.userData = { isCanalLockP30Part: true, kind: 'warnstreifen', id: L.gate.id, index: i };
  }
  for (const wallDef of [L.wallWest, L.wallEast]) {
    const wallGy = hAt(wallDef.x, wallDef.z);
    const west = wallDef.id === L.wallWest.id;
    const wall = new THREE.Group();
    wall.name = `canal-lock-wall-${west ? 'west' : 'east'}`;
    wall.position.set(wallDef.x - L.lock.x, wallGy - lockGy, wallDef.z - L.lock.z);
    wall.userData = {
      isCanalLockP30: true, kind: 'widerlager', id: wallDef.id, label: wallDef.label,
      x: wallDef.x, z: wallDef.z, groundY: wallGy
    };
    lock.add(wall);
    const body = part(wall, K.wallW, K.wallH, K.wallLen, concreteMat, 0, K.wallH / 2, 0);
    body.name = `canal-lock-wall-${west ? 'west' : 'east'}-body`;
    const cap = part(wall, K.wallW + 0.3, 0.25, K.wallLen + 0.3, concreteDarkMat, 0, K.wallH + 0.125, 0);
    cap.name = `canal-lock-wall-${west ? 'west' : 'east'}-cap`;
  }
  /* ----- Zweigeschossiges Steuerhaus mit verglaster Kanzel ----- */
  const H = C.controlHouse;
  const houseGy = hAt(L.controlHouse.x, L.controlHouse.z);
  const house = new THREE.Group();
  house.name = 'canal-lock-control-house';
  house.position.set(L.controlHouse.x, houseGy, L.controlHouse.z);
  house.rotation.y = L.controlHouse.ry || 0;
  house.userData = {
    isCanalLockP30: true, kind: 'steuerhaus', id: L.controlHouse.id,
    label: L.controlHouse.label, x: L.controlHouse.x, z: L.controlHouse.z,
    ry: L.controlHouse.ry || 0, groundY: houseGy,
    w: H.w, d: H.d, totalH: H.totalH
  };
  root.add(house);
  const eg = part(house, H.w, H.egH, H.d, stdMat(H.wallColor, 0.9, 0), 0, H.egH / 2, 0);
  eg.name = 'steuerhaus-eg';
  const og = part(house, H.w - 0.4, H.ogH, H.d - 0.4, stdMat(H.ogColor, 0.9, 0), 0, H.egH + H.ogH / 2, 0);
  og.name = 'steuerhaus-og';
  const roof = part(house, H.w + 0.4, H.roofT, H.d + 0.4, stdMat(H.roofColor, 0.85, 0),
    0, H.egH + H.ogH + H.roofT / 2, 0);
  roof.name = 'steuerhaus-roof';
  const glassMat = new THREE.MeshStandardMaterial({
    color: H.glassColor, emissive: H.glassEmissive,
    emissiveIntensity: H.glassDayIntensity, roughness: 0.25, metalness: 0.1
  });
  const glassH = 1.7;
  const glass = part(house, 0.14, glassH, H.d - 1.2, glassMat,
    (H.w - 0.4) / 2 + 0.05, H.egH + H.ogH / 2 + 0.15, 0);
  glass.name = 'steuerhaus-kanzel-glas';
  glass.castShadow = false;
  glass.userData = { isCanalLockKanzelGlass: true, kind: 'steuerkanzel', id: L.controlHouse.id };
  const frameMat = stdMat(H.frameColor, 0.5, 0.5);
  for (let i = 0; i < 4; i++) {
    const mz = -(H.d - 1.2) / 2 + (i + 0.5) * ((H.d - 1.2) / 4);
    const mullion = part(house, 0.1, glassH + 0.1, 0.14, frameMat, (H.w - 0.4) / 2 + 0.14, glass.position.y, mz);
    mullion.name = `steuerhaus-kanzel-rahmen-${i + 1}`;
  }
  const sill = part(house, 0.22, 0.12, H.d - 1.0, frameMat, (H.w - 0.4) / 2 + 0.08, glass.position.y - glassH / 2 - 0.08, 0);
  sill.name = 'steuerhaus-kanzel-sill';
  const door = part(house, 0.1, 2.1, 1.1, stdMat(H.doorColor, 0.7, 0.1), H.w / 2 + 0.03, 1.05, -1.8);
  door.name = 'steuerhaus-door';
  for (let i = 0; i < 2; i++) {
    const win = part(house, 0.08, 1.1, 1.4, frameMat, H.w / 2 + 0.03, 1.8, 0.6 + i * 2.2);
    win.name = `steuerhaus-fenster-eg-${i + 1}`;
    win.castShadow = false;
  }
  const winSued = part(house, 1.6, 1.1, 0.08, frameMat, -2.2, 1.8, H.d / 2 + 0.03);
  winSued.name = 'steuerhaus-fenster-eg-sued';
  winSued.castShadow = false;
  /* ----- Gruen-rote Schleusen-Ampel (gruen staendig 2,2) ----- */
  const S = C.signal;
  const sigGy = hAt(L.signal.x, L.signal.z);
  const signal = new THREE.Group();
  signal.name = 'canal-lock-signal';
  signal.position.set(L.signal.x, sigGy, L.signal.z);
  signal.rotation.y = L.signal.ry || 0;
  signal.userData = {
    isCanalLockP30: true, kind: 'schleusenAmpel', id: L.signal.id, label: L.signal.label,
    x: L.signal.x, z: L.signal.z, ry: L.signal.ry || 0, groundY: sigGy
  };
  root.add(signal);
  const sigPost = cyl(signal, 0.07, 0.09, S.postH, stdMat(S.postColor, 0.45, 0.6), 0, S.postH / 2, 0, 10);
  sigPost.name = 'schleusen-ampel-mast';
  const sigHead = part(signal, S.headW, S.headH, 0.34, stdMat(S.headColor, 0.55, 0.4), 0, S.postH - S.headH / 2 + 0.35, 0);
  sigHead.name = 'schleusen-ampel-kopf';
  const greenMat = new THREE.MeshStandardMaterial({
    color: S.greenColor, emissive: S.greenColor, emissiveIntensity: S.onIntensity, roughness: 0.4, metalness: 0
  });
  const redMat = new THREE.MeshStandardMaterial({
    color: S.redColor, emissive: S.redColor, emissiveIntensity: S.offIntensity, roughness: 0.4, metalness: 0
  });
  const lampGeo = new THREE.CylinderGeometry(S.lampR, S.lampR, 0.08, 16);
  const greenLamp = new THREE.Mesh(lampGeo, greenMat);
  greenLamp.name = 'schleusen-ampel-gruen';
  greenLamp.position.set(0, S.postH + 0.05, -0.2);
  greenLamp.rotation.x = Math.PI / 2;
  greenLamp.userData = { isCanalLockSignalGreen: true, kind: 'ampelGruen', id: L.signal.id };
  signal.add(greenLamp);
  const redLamp = new THREE.Mesh(lampGeo, redMat);
  redLamp.name = 'schleusen-ampel-rot';
  redLamp.position.set(0, S.postH - 0.6, -0.2);
  redLamp.rotation.x = Math.PI / 2;
  redLamp.userData = { isCanalLockSignalRed: true, kind: 'ampelRot', id: L.signal.id };
  signal.add(redLamp);  /* ----- Hesepe Wertstoffhof / Bauhof: offene Stahlhalle ----- */
  const D = C.depot;
  const depotGy = hAt(L.depot.x, L.depot.z);
  const depot = new THREE.Group();
  depot.name = 'wertstoffhof-halle';
  depot.position.set(L.depot.x, depotGy, L.depot.z);
  depot.rotation.y = L.depot.ry || 0;
  depot.userData = {
    isCanalLockP30: true, kind: 'wertstoffhof', id: L.depot.id, label: L.depot.label,
    x: L.depot.x, z: L.depot.z, ry: L.depot.ry || 0, groundY: depotGy,
    hallW: D.hallW, hallD: D.hallD, roofH: D.roofH
  };
  root.add(depot);
  const depotSteelMat = stdMat(D.steelColor, 0.5, 0.55);
  const depotRoofMat = stdMat(D.roofColor, 0.7, 0.3);
  const depotWallMat = stdMat(D.wallColor, 0.85, 0.15);
  const floor = part(depot, D.hallW + 0.6, 0.12, D.hallD + 0.6, stdMat(D.floorColor, 0.95, 0), 0, 0.06, 0);
  floor.name = 'wertstoffhof-boden';
  floor.castShadow = false;
  const postDefs = [
    { id: 'nw', x: -8.7, z: -4.7 }, { id: 'no', x: 8.7, z: -4.7 },
    { id: 'sw', x: -8.7, z: 4.7 }, { id: 'so', x: 8.7, z: 4.7 },
    { id: 'n-mitte', x: 0, z: -4.7 }, { id: 's-mitte', x: 0, z: 4.7 }
  ];
  for (const pd of postDefs) {
    const post = part(depot, D.postSize, D.postH, D.postSize, depotSteelMat, pd.x, D.postH / 2, pd.z);
    post.name = `wertstoffhof-stuetze-${pd.id}`;
  }
  for (const side of [-1, 1]) {
    const beamD = part(depot, D.hallW + 0.4, 0.25, 0.3, depotSteelMat, 0, D.postH + 0.125, side * 4.7);
    beamD.name = side < 0 ? 'wertstoffhof-traeger-nord' : 'wertstoffhof-traeger-sued';
  }
  const depotRoof = part(depot, D.hallW + 0.8, D.roofT, D.hallD + 0.8, depotRoofMat,
    0, D.roofH - D.roofT / 2, 0);
  depotRoof.name = 'wertstoffhof-dach';
  const backWall = part(depot, D.hallW, 2.3, 0.12, depotWallMat, 0, 1.15, 4.85);
  backWall.name = 'wertstoffhof-rueckwand';
  for (const side of [-1, 1]) {
    const sideWall = part(depot, 0.12, 2.3, 5, depotWallMat, side * 8.85, 1.15, 2.3);
    sideWall.name = side < 0 ? 'wertstoffhof-seitenwand-west' : 'wertstoffhof-seitenwand-ost';
  }
  const depotSign = signPanel('WERTSTOFFHOF HESEPE', 8, 1.1, '#33526b', '#ffffff');
  depotSign.name = 'wertstoffhof-schild';
  depotSign.position.set(0, 3.0, -(D.hallD / 2 + 0.45));
  depotSign.rotation.y = Math.PI;
  depot.add(depotSign);
  /* ----- 3 Abroll-Container: Blau, Gruen, Gelb ----- */
  for (const cdef of L.containers) {
    const cGy = hAt(cdef.x, cdef.z);
    const cont = new THREE.Group();
    cont.name = `abrollcontainer-${cdef.id}`;
    cont.position.set(cdef.x, cGy, cdef.z);
    cont.rotation.y = cdef.ry || 0;
    cont.userData = {
      isCanalLockP30: true, kind: 'abrollcontainer', id: cdef.id, label: cdef.label,
      x: cdef.x, z: cdef.z, ry: cdef.ry || 0, groundY: cGy, color: cdef.color, text: cdef.text
    };
    root.add(cont);
    const contMat = stdMat(cdef.color, 0.55, 0.35);
    const cBody = part(cont, D.containerL, D.containerH, D.containerW, contMat, 0, 0.15 + D.containerH / 2, 0);
    cBody.name = `abrollcontainer-${cdef.id}-koerper`;
    const cRim = part(cont, D.containerL + 0.2, 0.18, D.containerW + 0.2, contMat, 0, 0.15 + D.containerH + 0.05, 0);
    cRim.name = `abrollcontainer-${cdef.id}-rand`;
    for (const fx of [-2.6, 2.6]) {
      for (const fz of [-0.9, 0.9]) {
        const foot = part(cont, 0.32, 0.3, 0.32, steelDarkMat, fx, 0.15, fz);
        foot.name = `abrollcontainer-${cdef.id}-fuss`;
      }
    }
    const bgHex = `#${cdef.color.toString(16).padStart(6, '0')}`;
    const fgHex = cdef.id === 'container-wertstoff' ? '#222222' : '#ffffff';
    const cSign = signPanel(cdef.text, 3.4, 0.85, bgHex, fgHex);
    cSign.name = `abrollcontainer-${cdef.id}-schild`;
    cSign.position.set(0, 1.15, -(D.containerW / 2 + 0.03));
    cSign.rotation.y = Math.PI;
    cont.add(cSign);
  }
  /* ----- Gelb-schwarze Hof-Schranke ----- */
  const barGy = hAt(L.barrier.x, L.barrier.z);
  const barrier = new THREE.Group();
  barrier.name = 'hof-schranke';
  barrier.position.set(L.barrier.x, barGy, L.barrier.z);
  barrier.rotation.y = L.barrier.ry || 0;
  barrier.userData = {
    isCanalLockP30: true, kind: 'hofSchranke', id: L.barrier.id, label: L.barrier.label,
    x: L.barrier.x, z: L.barrier.z, ry: L.barrier.ry || 0, groundY: barGy
  };
  root.add(barrier);
  const yellowMat = stdMat(D.barrierYellow, 0.55, 0.15);
  const blackMat = stdMat(D.barrierBlack, 0.6, 0.2);
  const barBase = part(barrier, 0.55, 0.25, 0.55, blackMat, 0, 0.125, 0);
  barBase.name = 'hof-schranke-sockel';
  const barPost = part(barrier, 0.4, 1.25, 0.4, yellowMat, 0, 0.625, 0);
  barPost.name = 'hof-schranke-pfosten';
  const barHouse = part(barrier, 0.7, 0.85, 0.5, stdMat(0x8a9096, 0.5, 0.5), 0.1, 0.95, 0);
  barHouse.name = 'hof-schranke-gehaeuse';
  const segLen = D.barrierArmLen / D.barrierSegments;
  for (let i = 0; i < D.barrierSegments; i++) {
    const seg = part(barrier, segLen - 0.03, 0.26, 0.1, i % 2 === 0 ? yellowMat : blackMat,
      0.45 + segLen / 2 + i * segLen, D.barrierArmY, 0);
    seg.name = `hof-schranke-arm-${i + 1}`;
    seg.userData = { isCanalLockP30Part: true, kind: 'schrankenArm', id: L.barrier.id, index: i, yellow: i % 2 === 0 };
  }
  const counter = part(barrier, 0.5, 0.3, 0.24, blackMat, -0.55, 1.0, 0);
  counter.name = 'hof-schranke-gegengewicht';  /* ----- 4 hohe Kanal-/Bruecken-Laternen (6,8 m) ----- */
  const LT = C.lantern;
  const poleMat = stdMat(LT.poleColor, 0.45, 0.6);
  const headMat = stdMat(LT.headColor, 0.5, 0.5);
  const lanternLampMat = new THREE.MeshStandardMaterial({
    color: LT.lampColor, emissive: LT.lampColor,
    emissiveIntensity: LT.dayIntensity, roughness: 0.4, metalness: 0
  });
  for (const ldef of L.lanterns) {
    const lGy = hAt(ldef.x, ldef.z);
    const lant = new THREE.Group();
    lant.name = `kanal-laterne-${ldef.id}`;
    lant.position.set(ldef.x, lGy, ldef.z);
    lant.rotation.y = ldef.ry || 0;
    lant.userData = {
      isCanalLockP30: true, kind: 'kanalLaterne', id: ldef.id, label: ldef.label,
      x: ldef.x, z: ldef.z, ry: ldef.ry || 0, groundY: lGy, mastH: LT.mastH
    };
    root.add(lant);
    const base = cyl(lant, 0.22, LT.baseR, 0.5, poleMat, 0, 0.25, 0, 14);
    base.name = `kanal-laterne-${ldef.id}-sockel`;
    const poleH = LT.poleTopY - 0.3;
    const pole = cyl(lant, LT.poleR - 0.02, LT.poleR + 0.02, poleH, poleMat, 0, 0.3 + poleH / 2, 0, 12);
    pole.name = `kanal-laterne-${ldef.id}-mast`;
    const arm = part(lant, 1.7, 0.12, 0.12, poleMat, 0.85, LT.poleTopY, 0);
    arm.name = `kanal-laterne-${ldef.id}-ausleger`;
    const head = part(lant, 0.95, 0.28, 0.4, headMat, 1.55, LT.mastH - 0.14, 0);
    head.name = `kanal-laterne-${ldef.id}-kopf`;
    const lamp = part(lant, 0.72, 0.07, 0.26, lanternLampMat, 1.55, LT.mastH - 0.315, 0);
    lamp.name = `kanal-laterne-${ldef.id}-leuchte`;
    lamp.castShadow = false;
    lamp.userData = { isCanalLockLanternHead: true, kind: 'laternenkopf', id: ldef.id };
  }
  /* ----- 2 Kanal-Kilometertafeln ----- */
  const KS = C.kmSign;
  for (const kdef of L.kmSigns) {
    const kGy = hAt(kdef.x, kdef.z);
    const km = new THREE.Group();
    km.name = `kanal-km-tafel-${kdef.id}`;
    km.position.set(kdef.x, kGy, kdef.z);
    km.rotation.y = kdef.ry || 0;
    km.userData = {
      isCanalLockP30: true, kind: 'kmTafel', id: kdef.id, label: kdef.label,
      x: kdef.x, z: kdef.z, ry: kdef.ry || 0, groundY: kGy, text: kdef.text
    };
    root.add(km);
    const kPost = cyl(km, 0.06, 0.07, KS.postH, poleMat, 0, KS.postH / 2, 0, 10);
    kPost.name = `kanal-km-tafel-${kdef.id}-pfosten`;
    const kPanel = signPanel(kdef.text, KS.panelW, KS.panelH, KS.bg, KS.fg);
    kPanel.name = `kanal-km-tafel-${kdef.id}-tafel`;
    kPanel.position.y = 1.95;
    kPanel.rotation.y = Math.PI / 2;
    km.add(kPanel);
  }
  root.userData.lockId = L.lock.id;
  root.userData.controlHouseId = L.controlHouse.id;
  root.userData.depotId = L.depot.id;
  root.userData.controlHouseCount = 1;
  root.userData.signalCount = 1;
  root.userData.depotCount = 1;
  root.userData.containerCount = L.containers.length;
  root.userData.barrierCount = 1;
  root.userData.lanternCount = L.lanterns.length;
  root.userData.kmSignCount = L.kmSigns.length;
  root.userData.controlHouseHeightM = H.totalH;
  root.userData.depotRoofH = D.roofH;
  root.userData.lanternMastH = LT.mastH;
  root.userData.kanzelGlassMaterials = [glassMat];
  root.userData.lanternHeadMaterials = [lanternLampMat];
  root.userData.signalGreenMaterial = greenMat;
  root.userData.signalRedMaterial = redMat;
  root.userData.lockGroundY = lockGy;
  root.userData.controlHouseGroundY = houseGy;
  root.userData.signalGroundY = sigGy;
  root.userData.depotGroundY = depotGy;
  root.userData.barrierGroundY = barGy;
  root.userData.containerGroundY = L.containers.map((d) => hAt(d.x, d.z));
  root.userData.lanternGroundY = L.lanterns.map((d) => hAt(d.x, d.z));
  root.userData.kmSignGroundY = L.kmSigns.map((d) => hAt(d.x, d.z));
  return root;
}
/* Schaltet die Steuerkanzel (tags 0,25, abends/nachts warmgold 2,0)
   und die Laternenkoepfe (tags 0,2, abends/nachts 2,2) ueber reines
   emissive um - 0 neue PointLights. Die Schleusen-Ampel bleibt
   unveraendert (gruen staendig 2,2 emittierend). Ohne Baum: Zaehler
   0, die Intensitaeten trotzdem als reine Regeln zurueckgegeben. */
export function updateCanalLockP30(p30, hour) {
  const kanzelIntensity = canalLockKanzelIntensityAt(hour);
  const lanternIntensity = canalLockLanternIntensityAt(hour);
  let kanzelGlass = 0;
  let lanternHeads = 0;
  if (p30 && typeof p30.traverse === 'function') {
    p30.traverse((o) => {
      if (!o || !o.userData || !o.material || !('emissiveIntensity' in o.material)) return;
      if (o.userData.isCanalLockKanzelGlass) {
        o.material.emissiveIntensity = kanzelIntensity;
        kanzelGlass++;
      }
      if (o.userData.isCanalLockLanternHead) {
        o.material.emissiveIntensity = lanternIntensity;
        lanternHeads++;
      }
    });
  }
  return { kanzelGlass, lanternHeads, kanzelIntensity, lanternIntensity };
}

/* ---- Grafik-Pfeiler 31 (Web): Hochfassaden-Details zu den neuen
   1:1-Wandhoehen (LAB-Halle 6,0 m, Laeden 5,6 m, Bank,
   Schule und Wohnhaeuser 7,4 m; Tueren 2,55 m). Als EINE Gruppe
   `hesepe-upper-facades-p31` (userData.isDynamicEffect = true,
   0 neue PointLights, statisches Welt-Mesh-Budget unveraendert
   353 / 27 / 3985): (1) LAB-Oberlicht-Fensterband bei y = 4,2..5,1 m
   an den 6,0-m-Hallenwaenden (dunkle Rahmen + geteilte Scheiben,
   tags emissiveIntensity 0,25, abends/nachts warm 1,9), (2) 2.-OG-
   Holzfensterlaeden und Sandstein-Stockwerk-Gesimse bei y = 3,55 m
   an Bank, Schule und zentralen Wohnhaeusern, (3) genau 4 hoch
   gelegene Dorf-Balkone/Dachgauben bei y = 3,7..7,4 m (100 % frei
   von Tueren und Fahrbahnen), (4) Fallrohre an den Fassadenecken
   und (5) warm leuchtende Hausnummern-Leuchten (tags 0,2, nachts
   2,1) ueber den 2,55-m-Ladentueren. Alle Teile exakt auf
   heightAt(x, z) (Standard: groundHeightAt). ---- */
export const UPPER_FACADES_P31_CFG = {
  clerestoryY0: 4.2, clerestoryY1: 5.1, clerestoryCenterY: 4.65,
  clerestoryW: 1.7, clerestoryH: 0.9,
  bandDayIntensity: 0.25, bandNightIntensity: 1.9,
  bandColor: 0x33444e, bandEmissive: 0xffc98a, frameColor: 0x23282c,
  corniceY: 3.55, corniceH: 0.16, corniceDepth: 0.3, sandstoneColor: 0xc9b995,
  shutterW: 0.46, shutterH: 1.2, shutterColor: 0x6e5133, shutterSlatColor: 0x5d4430,
  balconyFloorY: 3.7, balconyW: 2.4, balconyD: 1.0, balconyRailH: 1.0,
  dormerBaseY: 6.0, dormerBodyY: 6.5, dormerW: 1.25, dormerH: 1.0, dormerD: 1.0,
  dormerCapY: 7.18, dormerTopY: 7.4, dormerWallColor: 0xe0d3b8, dormerRoofColor: 0x6b4a3a,
  downpipeTopY: 7.3, downpipeBottomY: 0.35, downpipeR: 0.055, downpipeColor: 0x3c4147,
  numberLightY: 3.15, numberDoorTopY: 2.85,
  numberDayIntensity: 0.2, numberNightIntensity: 2.1,
  numberColor: 0x20262c, numberEmissive: 0xffd9a0
};
export const UPPER_FACADES_P31_LAYOUT = {
  clerestory: [
    { id: 'sued-1', wall: 'sued', x: -11, z: 8.39, ry: 0 },
    { id: 'sued-2', wall: 'sued', x: -5.5, z: 8.39, ry: 0 },
    { id: 'sued-3', wall: 'sued', x: 5.5, z: 8.39, ry: 0 },
    { id: 'sued-4', wall: 'sued', x: 11, z: 8.39, ry: 0 },
    { id: 'nord-1', wall: 'nord', x: -11, z: -8.39, ry: Math.PI },
    { id: 'nord-2', wall: 'nord', x: -5.5, z: -8.39, ry: Math.PI },
    { id: 'nord-3', wall: 'nord', x: 0, z: -8.39, ry: Math.PI },
    { id: 'nord-4', wall: 'nord', x: 5.5, z: -8.39, ry: Math.PI },
    { id: 'nord-5', wall: 'nord', x: 11, z: -8.39, ry: Math.PI },
    { id: 'west-1', wall: 'west', x: -14.39, z: -5, ry: -Math.PI / 2 },
    { id: 'west-2', wall: 'west', x: -14.39, z: 0, ry: -Math.PI / 2 },
    { id: 'west-3', wall: 'west', x: -14.39, z: 5, ry: -Math.PI / 2 },
    { id: 'ost-1', wall: 'ost', x: 14.39, z: -5, ry: Math.PI / 2 },
    { id: 'ost-2', wall: 'ost', x: 14.39, z: 0, ry: Math.PI / 2 },
    { id: 'ost-3', wall: 'ost', x: 14.39, z: 5, ry: Math.PI / 2 }
  ],
  tallBuildings: [
    { id: 'bank', label: 'Sparkasse Hesepe', x: -19, z: 40, w: 12, d: 7, front: 'nord', wallH: 7.4, shutterXs: [-22.84, -14.92], shutterY: 5.7 },
    { id: 'schule', label: 'Grundschule Hesepe', x: -47, z: 22.5, w: 11, d: 8, front: 'sued', wallH: 7.6, shutterXs: [-50.52, -43.26], shutterY: 5.9 },
    { id: 'haus1', label: 'Wohnhaus Westrampe', x: -30, z: 39.5, w: 8, d: 6, front: 'nord', wallH: 7.4, shutterXs: [-32.56, -27.28], shutterY: 5.7 },
    { id: 'haus3', label: 'Wohnhaus Dorfmitte Nord', x: 4, z: 49, w: 8, d: 6, front: 'nord', wallH: 7.4, shutterXs: [1.44, 6.72], shutterY: 5.7 },
    { id: 'haus5', label: 'Wohnhaus Suedrampe', x: -24, z: 24.5, w: 8, d: 6, front: 'sued', wallH: 7.4, shutterXs: [-26.56, -21.28], shutterY: 5.7 }
  ],
  balconies: [
    { id: 'haus2', label: 'Dorfbalkon Wohnhaus Nordwest', x: -11.6, faceZ: 46, out: -1, doorX: -14.24 },
    { id: 'haus3', label: 'Dorfbalkon Wohnhaus Dorfmitte', x: 4.4, faceZ: 46, out: -1, doorX: 1.76 }
  ],
  dormers: [
    { id: 'schule', label: 'Dachgaube Grundschule', x: -47.5, faceZ: 26.5, out: 1, doorX: -43.92 },
    { id: 'haus11', label: 'Dachgaube Wohnhaus Ost', x: 31, faceZ: 46, out: -1, doorX: 27.76 }
  ],
  downpipes: [
    { id: 'bank-west', x: -24.4, z: 36.34 },
    { id: 'bank-ost', x: -13.6, z: 36.34 },
    { id: 'schule-west', x: -51.9, z: 26.66 },
    { id: 'haus1-ost', x: -26.4, z: 36.34 },
    { id: 'haus3-west', x: 0.4, z: 45.84 }
  ],
  numberLights: [
    { id: 'bank', label: 'Sparkasse', x: -22.36, z: 36.42 },
    { id: 'baumarkt', label: 'Baumarkt', x: -9.14, z: 36.42 },
    { id: 'markt', label: 'Nahversorger', x: 4.64, z: 36.42 },
    { id: 'tankstelle', label: 'Tankstelle', x: 22.8, z: 28.18 }
  ]
};
export function upperClerestoryIntensityAt(hour) {
  return ruralLightOnAt(hour) ? UPPER_FACADES_P31_CFG.bandNightIntensity : UPPER_FACADES_P31_CFG.bandDayIntensity;
}
export function upperNumberLightIntensityAt(hour) {
  return ruralLightOnAt(hour) ? UPPER_FACADES_P31_CFG.numberNightIntensity : UPPER_FACADES_P31_CFG.numberDayIntensity;
}
function upperFacadeSubGroup(parent, name, userData) {
  const g = new THREE.Group();
  g.name = name;
  g.userData = { isDynamicEffect: true, ...userData };
  parent.add(g);
  return g;
}
export function createUpperFacadesP31(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = UPPER_FACADES_P31_CFG;
  const L = UPPER_FACADES_P31_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-upper-facades-p31';
  root.userData.isDynamicEffect = true;
  const frameMat = stdMat(C.frameColor, 0.5, 0.4);
  const sandMat = stdMat(C.sandstoneColor, 0.85, 0);
  const shutterMat = stdMat(C.shutterColor, 0.8, 0);
  const slatMat = stdMat(C.shutterSlatColor, 0.85, 0);
  const steelMat = stdMat(0x2e3236, 0.45, 0.6);
  const pipeMat = stdMat(C.downpipeColor, 0.45, 0.65);
  const dormerWallMat = stdMat(C.dormerWallColor, 0.85, 0);
  const dormerRoofMat = stdMat(C.dormerRoofColor, 0.8, 0);
  const bandMat = new THREE.MeshStandardMaterial({
    color: C.bandColor, emissive: new THREE.Color(C.bandEmissive),
    emissiveIntensity: C.bandDayIntensity, roughness: 0.35, metalness: 0.1
  });
  const numberMat = new THREE.MeshStandardMaterial({
    color: C.numberColor, emissive: new THREE.Color(C.numberEmissive),
    emissiveIntensity: C.numberDayIntensity, roughness: 0.4, metalness: 0.1
  });
  /* (1) LAB-Halle: Oberlicht-Fensterband an allen 6,0-m-Waenden. */
  {
    const gy0 = hAt(0, 0);
    const g = upperFacadeSubGroup(root, 'upper-facades-p31-lab', {
      isUpperFacadesP31Group: true, kind: 'labHall', id: 'lab',
      label: 'LAB-Haupthalle', x: 0, z: 0, groundY: gy0
    });
    for (const u of L.clerestory) {
      const gy = hAt(u.x, u.z);
      const ug = upperFacadeSubGroup(g, `upper-facades-p31-clerestory-${u.id}`, {
        isUpperFacadeClerestory: true, kind: 'clerestory', id: u.id, wall: u.wall,
        x: u.x, z: u.z, ry: u.ry, groundY: gy,
        bandBottomY: gy + C.clerestoryY0, bandTopY: gy + C.clerestoryY1
      });
      ug.position.set(u.x, gy, u.z);
      ug.rotation.y = u.ry;
      boxMesh(ug, C.clerestoryW, C.clerestoryH, 0.12, frameMat, 0, C.clerestoryCenterY, 0.06)
        .name = `upper-facades-p31-clerestory-${u.id}-frame`;
      const pane = boxMesh(ug, C.clerestoryW - 0.18, C.clerestoryH - 0.18, 0.05, bandMat, 0, C.clerestoryCenterY, 0.14);
      pane.name = `upper-facades-p31-clerestory-${u.id}-pane`;
      pane.castShadow = false;
      pane.userData = { isDynamicEffect: true, isUpperFacadeBandPanel: true, kind: 'bandPanel', id: u.id };
      for (const mx of [-0.38, 0.38]) {
        boxMesh(ug, 0.07, C.clerestoryH - 0.18, 0.03, frameMat, mx, C.clerestoryCenterY, 0.17)
          .name = `upper-facades-p31-clerestory-${u.id}-mullion`;
      }
      boxMesh(ug, C.clerestoryW + 0.1, 0.09, 0.2, frameMat, 0, C.clerestoryY0 - 0.04, 0.1)
        .name = `upper-facades-p31-clerestory-${u.id}-sill`;
    }
  }
  /* (2) Ortskern: Stockwerk-Gesimse + 2.-OG-Holzfensterlaeden. */
  {
    const g0 = L.tallBuildings[0];
    const g = upperFacadeSubGroup(root, 'upper-facades-p31-ortskern', {
      isUpperFacadesP31Group: true, kind: 'ortskern', id: 'ortskern',
      label: 'Ortskern-Hochfassaden', x: g0.x, z: g0.z, groundY: hAt(g0.x, g0.z)
    });
    for (const b of L.tallBuildings) {
      const out = b.front === 'sued' ? 1 : -1;
      const faceZ = b.z + out * b.d / 2;
      const gy = hAt(b.x, faceZ);
      const bg = upperFacadeSubGroup(g, `upper-facades-p31-building-${b.id}`, {
        isUpperFacadeTallBuilding: true, kind: 'tallBuilding', id: b.id, label: b.label,
        x: b.x, z: faceZ, ry: out > 0 ? 0 : Math.PI, groundY: gy,
        corniceY: gy + C.corniceY, shutterY: gy + b.shutterY, wallH: b.wallH,
        footprintR: Math.max(b.w, b.d) / 2
      });
      bg.position.set(b.x, gy, faceZ);
      bg.rotation.y = out > 0 ? 0 : Math.PI;
      const cornice = boxMesh(bg, b.w, C.corniceH, C.corniceDepth, sandMat, 0, C.corniceY, C.corniceDepth / 2);
      cornice.name = `upper-facades-p31-cornice-${b.id}`;
      cornice.userData = { isDynamicEffect: true, isUpperFacadeCornice: true, kind: 'cornice', id: b.id };
      boxMesh(bg, b.w, 0.07, C.corniceDepth + 0.1, sandMat, 0, C.corniceY - C.corniceH / 2 - 0.035, C.corniceDepth / 2 + 0.03)
        .name = `upper-facades-p31-cornice-${b.id}-step`;
      for (const wx of b.shutterXs) {
        const dx = wx - b.x;
        for (const side of [-1, 1]) {
          const leafX = dx + side * 0.735;
          const leaf = boxMesh(bg, C.shutterW, C.shutterH, 0.06, shutterMat, leafX, b.shutterY, 0.1);
          leaf.name = `upper-facades-p31-shutter-${b.id}`;
          leaf.userData = { isDynamicEffect: true, isUpperFacadeShutter: true, kind: 'shutter', id: b.id };
          for (const sy of [-0.35, 0, 0.35]) {
            boxMesh(bg, C.shutterW - 0.08, 0.07, 0.02, slatMat, leafX, b.shutterY + sy, 0.14)
              .name = `upper-facades-p31-shutter-${b.id}-slat`;
          }
        }
      }
    }
  }
  /* (3) Genau 4 hohe Dorf-Balkone / Dachgauben (frei von Tueren). */
  {
    const g = upperFacadeSubGroup(root, 'upper-facades-p31-balkone-gauben', {
      isUpperFacadesP31Group: true, kind: 'balconiesDormers', id: 'balkone-gauben',
      label: 'Dorf-Balkone und Dachgauben', x: L.balconies[0].x, z: L.balconies[0].faceZ,
      groundY: hAt(L.balconies[0].x, L.balconies[0].faceZ)
    });
    for (const b of L.balconies) {
      const gy = hAt(b.x, b.faceZ);
      const bg = upperFacadeSubGroup(g, `upper-facades-p31-balcony-${b.id}`, {
        isUpperFacadeBalcony: true, kind: 'balcony', id: b.id, label: b.label,
        x: b.x, z: b.faceZ, ry: b.out > 0 ? 0 : Math.PI, groundY: gy,
        floorY: gy + C.balconyFloorY, doorX: b.doorX, footprintR: C.balconyW / 2 + 0.3
      });
      bg.position.set(b.x, gy, b.faceZ);
      bg.rotation.y = b.out > 0 ? 0 : Math.PI;
      const floor = boxMesh(bg, C.balconyW, 0.12, C.balconyD, steelMat, 0, C.balconyFloorY, C.balconyD / 2 + 0.02);
      floor.name = `upper-facades-p31-balcony-${b.id}-floor`;
      floor.userData = { isDynamicEffect: true, isUpperFacadeBalconyFloor: true, kind: 'balconyFloor', id: b.id };
      for (const cx of [-C.balconyW / 3, C.balconyW / 3]) {
        boxMesh(bg, 0.14, 0.5, 0.6, steelMat, cx, C.balconyFloorY - 0.31, 0.3)
          .name = `upper-facades-p31-balcony-${b.id}-corbel`;
      }
      const railY = C.balconyFloorY + C.balconyRailH;
      boxMesh(bg, C.balconyW, 0.07, 0.06, steelMat, 0, railY, C.balconyD + 0.02)
        .name = `upper-facades-p31-balcony-${b.id}-rail-front`;
      for (let pi = 0; pi < 5; pi++) {
        boxMesh(bg, 0.05, C.balconyRailH, 0.05, steelMat, -C.balconyW / 2 + pi * (C.balconyW / 4), C.balconyFloorY + C.balconyRailH / 2, C.balconyD + 0.02)
          .name = `upper-facades-p31-balcony-${b.id}-rail-post`;
      }
      for (const sx of [-1, 1]) {
        boxMesh(bg, 0.06, 0.07, C.balconyD, steelMat, sx * C.balconyW / 2, railY, C.balconyD / 2 + 0.02)
          .name = `upper-facades-p31-balcony-${b.id}-rail-side`;
        boxMesh(bg, 0.05, C.balconyRailH, 0.05, steelMat, sx * C.balconyW / 2, C.balconyFloorY + C.balconyRailH / 2, C.balconyD + 0.02)
          .name = `upper-facades-p31-balcony-${b.id}-rail-side-post`;
      }
    }
    for (const dm of L.dormers) {
      const gy = hAt(dm.x, dm.faceZ);
      const dg = upperFacadeSubGroup(g, `upper-facades-p31-dormer-${dm.id}`, {
        isUpperFacadeDormer: true, kind: 'dormer', id: dm.id, label: dm.label,
        x: dm.x, z: dm.faceZ, ry: dm.out > 0 ? 0 : Math.PI, groundY: gy,
        baseY: gy + C.dormerBaseY, topY: gy + C.dormerTopY, doorX: dm.doorX,
        footprintR: C.dormerW / 2 + 0.3
      });
      dg.position.set(dm.x, gy, dm.faceZ);
      dg.rotation.y = dm.out > 0 ? 0 : Math.PI;
      boxMesh(dg, C.dormerW, C.dormerH, C.dormerD, dormerWallMat, 0, C.dormerBodyY, C.dormerD / 2)
        .name = `upper-facades-p31-dormer-${dm.id}-body`;
      boxMesh(dg, 0.74, 0.74, 0.06, frameMat, 0, C.dormerBodyY, C.dormerD + 0.02)
        .name = `upper-facades-p31-dormer-${dm.id}-frame`;
      const pane = boxMesh(dg, 0.62, 0.62, 0.05, bandMat, 0, C.dormerBodyY, C.dormerD + 0.06);
      pane.name = `upper-facades-p31-dormer-${dm.id}-pane`;
      pane.castShadow = false;
      pane.userData = { isDynamicEffect: true, isUpperFacadeBandPanel: true, kind: 'bandPanel', id: `dormer-${dm.id}` };
      const cap = new THREE.Mesh(new THREE.ConeGeometry(0.95, 0.45, 4), dormerRoofMat);
      cap.name = `upper-facades-p31-dormer-${dm.id}-cap`;
      cap.position.set(0, C.dormerCapY, C.dormerD / 2);
      cap.rotation.y = Math.PI / 4;
      cap.scale.set(1.05, 1, 0.85);
      cap.castShadow = true;
      cap.receiveShadow = true;
      dg.add(cap);
      boxMesh(dg, C.dormerW + 0.16, 0.08, C.dormerD + 0.16, frameMat, 0, C.dormerBaseY - 0.02, C.dormerD / 2)
        .name = `upper-facades-p31-dormer-${dm.id}-sill`;
    }
  }
  /* (4) Fallrohre von der Traufe bis kurz ueber den Boden. */
  {
    const p0 = L.downpipes[0];
    const g = upperFacadeSubGroup(root, 'upper-facades-p31-fallrohre', {
      isUpperFacadesP31Group: true, kind: 'downpipes', id: 'fallrohre',
      label: 'Fallrohre', x: p0.x, z: p0.z, groundY: hAt(p0.x, p0.z)
    });
    const pipeLen = C.downpipeTopY - C.downpipeBottomY;
    for (const p of L.downpipes) {
      const gy = hAt(p.x, p.z);
      const pg = upperFacadeSubGroup(g, `upper-facades-p31-downpipe-${p.id}`, {
        isUpperFacadeDownpipe: true, kind: 'downpipe', id: p.id,
        x: p.x, z: p.z, groundY: gy,
        topY: gy + C.downpipeTopY, bottomY: gy + C.downpipeBottomY
      });
      pg.position.set(p.x, gy, p.z);
      const pipe = new THREE.Mesh(new THREE.CylinderGeometry(C.downpipeR, C.downpipeR, pipeLen, 8), pipeMat);
      pipe.name = `upper-facades-p31-downpipe-${p.id}-pipe`;
      pipe.position.y = C.downpipeBottomY + pipeLen / 2;
      pipe.castShadow = true;
      pipe.receiveShadow = true;
      pipe.userData = { isDynamicEffect: true, isUpperFacadeDownpipeMesh: true, kind: 'downpipeMesh', id: p.id };
      pg.add(pipe);
      boxMesh(pg, 0.16, 0.12, 0.3, pipeMat, 0, C.downpipeTopY + 0.04, -0.08)
        .name = `upper-facades-p31-downpipe-${p.id}-shoe`;
      boxMesh(pg, 0.14, 0.18, 0.14, pipeMat, 0, C.downpipeBottomY + 0.02, 0.1)
        .name = `upper-facades-p31-downpipe-${p.id}-foot`;
    }
  }
  /* (5) Hausnummern-Leuchten ueber den 2,55-m-Ladentueren. */
  {
    const n0 = L.numberLights[0];
    const g = upperFacadeSubGroup(root, 'upper-facades-p31-hausnummern', {
      isUpperFacadesP31Group: true, kind: 'numberLights', id: 'hausnummern',
      label: 'Hausnummern-Leuchten', x: n0.x, z: n0.z, groundY: hAt(n0.x, n0.z)
    });
    for (const n of L.numberLights) {
      const gy = hAt(n.x, n.z);
      const out = n.z > 30 ? -1 : 1;
      const ng = upperFacadeSubGroup(g, `upper-facades-p31-numberlight-${n.id}`, {
        isUpperFacadeNumberLight: true, kind: 'numberLight', id: n.id, label: n.label,
        x: n.x, z: n.z, ry: out > 0 ? 0 : Math.PI, groundY: gy,
        lightY: gy + C.numberLightY, doorTopY: gy + C.numberDoorTopY
      });
      ng.position.set(n.x, gy, n.z);
      ng.rotation.y = out > 0 ? 0 : Math.PI;
      boxMesh(ng, 0.36, 0.24, 0.1, frameMat, 0, C.numberLightY, 0.05)
        .name = `upper-facades-p31-numberlight-${n.id}-housing`;
      const plate = boxMesh(ng, 0.27, 0.16, 0.04, numberMat, 0, C.numberLightY, 0.12);
      plate.name = `upper-facades-p31-numberlight-${n.id}-plate`;
      plate.castShadow = false;
      plate.userData = { isDynamicEffect: true, isUpperFacadeNumberPanel: true, kind: 'numberPanel', id: n.id };
      boxMesh(ng, 0.1, 0.14, 0.16, frameMat, 0, C.numberLightY + 0.19, 0.02)
        .name = `upper-facades-p31-numberlight-${n.id}-bracket`;
    }
  }
  const shutterWindowCount = L.tallBuildings.reduce((n, b) => n + b.shutterXs.length, 0);
  root.userData.groupCount = root.children.length;
  root.userData.clerestoryCount = L.clerestory.length;
  root.userData.corniceCount = L.tallBuildings.length;
  root.userData.shutterWindowCount = shutterWindowCount;
  root.userData.shutterCount = shutterWindowCount * 2;
  root.userData.balconyCount = L.balconies.length;
  root.userData.dormerCount = L.dormers.length;
  root.userData.downpipeCount = L.downpipes.length;
  root.userData.numberLightCount = L.numberLights.length;
  root.userData.bandMaterials = [bandMat];
  root.userData.bandMaterial = bandMat;
  root.userData.numberMaterials = [numberMat];
  root.userData.numberMaterial = numberMat;
  return root;
}
/* Schaltet LAB-Oberlicht- und Gauben-Scheiben (tags 0,25, abends/
   nachts warm 1,9) sowie Hausnummern-Leuchten (tags 0,2, nachts 2,1)
   eines P31-Baums (Gruppe, Array oder Teilbaum) ueber
   ruralLightOnAt um. Rueckgabe: Anzahl umgeschalteter Blenden. */
export function updateUpperFacadesP31(p31, hour) {
  const bandIntensity = upperClerestoryIntensityAt(hour);
  const numberIntensity = upperNumberLightIntensityAt(hour);
  let updated = 0;
  const apply = (o) => {
    if (!o || !o.material || !('emissiveIntensity' in o.material)) return;
    if (o.userData && o.userData.isUpperFacadeBandPanel) {
      o.material.emissiveIntensity = bandIntensity;
      updated++;
    } else if (o.userData && o.userData.isUpperFacadeNumberPanel) {
      o.material.emissiveIntensity = numberIntensity;
      updated++;
    }
  };
  if (Array.isArray(p31)) {
    for (const h of p31) if (h && typeof h.traverse === 'function') h.traverse(apply);
  } else if (p31 && typeof p31.traverse === 'function') {
    p31.traverse(apply);
  }
  return updated;
}

/* Hallen-Architektur (Pfeiler 32): architektonische Veredelung der
   neuen 1:1-LAB-Halle (P0-Skalierung aus main.js: Aussenwaende und
   Decke 6,0 m ab FLOOR_Y = 0,12, Innen-Trennwaende 3,1 m mit
   2,55-m-Tueroeffnungen von 1,15 m Breite). Innenmasse der Halle:
   x = -13,975..13,975 (Waende bei +-14,15, 0,35 dick), z =
   -7,975..7,975 (Nordwand bei -8,15, Suedwand bei 8,15 mit 3,4 m
   breitem, 3,6 m hohem Eingangstor um x = 0). Three.js: Y ist hoch,
   Z ist Nord/Sued (minus = Nord). Die Gruppe traegt
   isDynamicEffect (0 Veraenderung am statischen Mesh-Budget) und
   0 neue PointLights: Notleuchten/Indikatoren sind nur emissive
   Meshes, die updateHallArchP32 ueber die Stunde schaltet. Alle
   Teile stehen an den Waenden, ueber Kopf oder in Tuerlaibungen:
   keine Blockade von Tueren, Eingangstor-Achse, Stationen (Anmeldung
   -8/4,5, Betten -8/-3,2, Kueche 8/-3,0, Duschen 9,7/-0,5, Beratung
   9/3,1, Polizei -11/3,7, Werkstatt 0/-4,5, Eingang 0/6,1) oder
   bestehendem Mobiliar (Betten NW, Kuechenzeile, Duschecken Ost,
   Sofas suedlich, Werkstattregal Nordmitte, Privathaus-Ecke SO). */
export const HALL_ARCH_P32_CFG = {
  floorY: 0.12, hallH: 6.0, innerWallH: 3.1, doorH: 2.55, doorW: 1.15,
  hallInnerX: 13.975, hallNorthZ: -7.975, hallSouthZ: 7.975,
  pilasterH: 5.75, pilasterW: 0.55, pilasterD: 0.30, pilasterCount: 8,
  galleryY0: 3.20, galleryY1: 3.40, galleryX0: -13.40, galleryX1: -3.23,
  galleryZ0: -7.975, galleryZ1: -5.775, galleryDepth: 2.20,
  supportSize: 0.18, supportCount: 4,
  railingTopY: 4.40, railingMidY: 3.90, railingPostSize: 0.06,
  ladderX0: -4.15, ladderX1: -3.75, ladderZ: -5.52, ladderTopY: 4.40,
  lockerH: 2.05, lockerW: 0.90, lockerD: 0.45, lockerCount: 2,
  rackH: 2.20, rackW: 2.40, rackD: 0.50,
  counterH: 1.10, counterW: 2.40, counterD: 0.70,
  glowDayIntensity: 0.35, glowNightIntensity: 1.60, glowIndoorsIntensity: 1.10,
  pilasterColor: 0xbfae94, pilasterTrimColor: 0x8a7a5c,
  slabColor: 0x9a9484, steelColor: 0x2e3236,
  woodFrameColor: 0x7a5230, woodDarkColor: 0x5c3d24,
  lockerColor: 0x3f5a68, lockerDoorColor: 0x4a6a7a,
  rackWoodColor: 0x8a6a3d, boxColor: 0xa87f4f,
  counterColor: 0x5c4a33, counterTopColor: 0xd8cdb4,
  glowColor: 0xffc46b
};
export const HALL_ARCH_P32_LAYOUT = {
  /* 4 Nord- + 2 West- + 2 Ost-Pilaster, direkt an der Innenwand.
     Die Nord-x-Werte meiden die Wand-Schilder (LAB -14,25..-7,75,
     SYN 6,25..12,75 bei z = -7,85) und das Werkstattregal (0/-6,3). */
  pilasters: [
    { id: 'nord-1', wall: 'north', x: -5.0, z: -7.825, ry: 0 },
    { id: 'nord-2', wall: 'north', x: 0.5, z: -7.825, ry: 0 },
    { id: 'nord-3', wall: 'north', x: 5.5, z: -7.825, ry: 0 },
    { id: 'nord-4', wall: 'north', x: 13.2, z: -7.825, ry: 0 },
    { id: 'west-1', wall: 'west', x: -13.825, z: -3.0, ry: Math.PI / 2 },
    { id: 'west-2', wall: 'west', x: -13.825, z: 2.0, ry: Math.PI / 2 },
    { id: 'ost-1', wall: 'east', x: 13.825, z: -3.0, ry: -Math.PI / 2 },
    { id: 'ost-2', wall: 'east', x: 13.825, z: 3.0, ry: -Math.PI / 2 }
  ],
  /* Nord-Empore ueber der Betten-Reihe NW: Platte 3,20..3,40 (volle
     Kopffreiheit darunter), Stuetzen in den Luecken zwischen den
     Betten (Slots x -11,5/-9/-6,5/-4 bei z -5,8), Steigleiter an
     der Stirnseite mit Luecke im Gelaender (x -4,45..-3,45). Die
     Platte endet westlich der Trennwand x = -3,1 (Ostface -3,225). */
  gallery: {
    id: 'nord-empore',
    supports: [
      { id: 'stuetze-1', x: -12.6, z: -5.95 },
      { id: 'stuetze-2', x: -10.25, z: -5.95 },
      { id: 'stuetze-3', x: -7.75, z: -5.95 },
      { id: 'stuetze-4', x: -5.25, z: -5.95 }
    ]
  },
  /* Echte Holz-Tuerrahmen in den 4 Trennwand-Oeffnungen:
     partitionWall(11, .25, -8,6, -0,8, true, 1,5)  -> Mitte (-7,1,-0,8)
     partitionWall(7,  .25, -3,1, -4,4, false, 1,5) -> Mitte (-3,1,-2,9)
     partitionWall(7,  .25,  5,2, -4,4, false, -1,2)-> Mitte ( 5,2,-5,6)
     partitionWall(9,  .25,  9,5,  1,2, true, -1,5) -> Mitte ( 8,0, 1,2) */
  doorFrames: [
    { id: 'schlaftuer', x: -7.1, z: -0.8, alongX: true },
    { id: 'bad-durchgang', x: -3.1, z: -2.9, alongX: false },
    { id: 'kuechen-durchgang', x: 5.2, z: -5.6, alongX: false },
    { id: 'buero-durchgang', x: 8.0, z: 1.2, alongX: true }
  ],
  /* Hohe Einrichtung an der Wand, ausserhalb aller Laufwege:
     Spinde SW an der Westwand (Polizei-Schreibtisch -11/5,3 frei),
     Lagerregal NO an der Ostwand (Kuechenzeile und Duschboxen frei),
     Empfangs-Tresen an der Suedwand westlich der Eingangstor-Achse
     (Sofas bei z 6,3 und Eingangsspot 0/6,1 frei). */
  lockers: [
    { id: 'spind-1', x: -13.72, z: 5.2, ry: Math.PI / 2 },
    { id: 'spind-2', x: -13.72, z: 6.2, ry: Math.PI / 2 }
  ],
  rack: { id: 'lagerregal', x: 13.72, z: -6.4, ry: -Math.PI / 2 },
  counter: { id: 'empfangstresen', x: -4.6, z: 7.35, ry: 0 }
};
export function hallArchP32GlowIntensityAt(hour, indoors) {
  const C = HALL_ARCH_P32_CFG;
  if (indoors) return C.glowIndoorsIntensity;
  return ruralLightOnAt(hour) ? C.glowNightIntensity : C.glowDayIntensity;
}
function hallArchSubGroup(parent, name, userData) {
  const g = new THREE.Group();
  g.name = name;
  g.userData = { isDynamicEffect: true, ...userData };
  parent.add(g);
  return g;
}
export function createHallArchP32(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = HALL_ARCH_P32_CFG;
  const L = HALL_ARCH_P32_LAYOUT;
  const floorAt = (x, z) => hAt(x, z) + C.floorY;
  const root = new THREE.Group();
  root.name = 'hesepe-hall-arch-p32';
  root.userData.isDynamicEffect = true;
  const pilasterMat = stdMat(C.pilasterColor, 0.9, 0);
  const trimMat = stdMat(C.pilasterTrimColor, 0.85, 0);
  const slabMat = stdMat(C.slabColor, 0.95, 0);
  const steelMat = stdMat(C.steelColor, 0.45, 0.6);
  const woodMat = stdMat(C.woodFrameColor, 0.8, 0);
  const woodDarkMat = stdMat(C.woodDarkColor, 0.85, 0);
  const lockerMat = stdMat(C.lockerColor, 0.5, 0.4);
  const lockerDoorMat = stdMat(C.lockerDoorColor, 0.45, 0.4);
  const rackWoodMat = stdMat(C.rackWoodColor, 0.85, 0);
  const storageBoxMat = stdMat(C.boxColor, 0.95, 0);
  const counterMat = stdMat(C.counterColor, 0.8, 0);
  const counterTopMat = stdMat(C.counterTopColor, 0.6, 0);
  const darkMat = stdMat(0x23272b, 0.6, 0.3);
  const glowMat = new THREE.MeshStandardMaterial({
    color: 0x2b2118, emissive: new THREE.Color(C.glowColor),
    emissiveIntensity: C.glowDayIntensity, roughness: 0.4, metalness: 0
  });
  let glowCount = 0;
  const glowBox = (parent, w, h, d, x, y, z, name) => {
    const m = boxMesh(parent, w, h, d, glowMat, x, y, z);
    m.name = name;
    m.castShadow = false;
    m.userData = { isHallArchP32Glow: true, kind: 'glow', id: name };
    glowCount++;
    return m;
  };
  /* (1) 8 Wandpilaster 5,75 m: Schaft + Sockel + Kapitell-Band +
     kleiner emissive Indikator auf der Hallen-Seite. */
  const pilastersG = hallArchSubGroup(root, 'hall-arch-p32-pilasters', {
    isHallArchP32Pilasters: true, kind: 'pilasters', id: 'pilasters',
    count: L.pilasters.length
  });
  for (const def of L.pilasters) {
    const fy = floorAt(def.x, def.z);
    const pg = hallArchSubGroup(pilastersG, `hall-arch-p32-pilaster-${def.id}`, {
      isHallArchP32Pilaster: true, kind: 'pilaster', id: def.id, wall: def.wall,
      x: def.x, z: def.z, ry: def.ry, groundY: fy, topY: fy + C.pilasterH
    });
    pg.position.set(def.x, fy, def.z);
    pg.rotation.y = def.ry;
    boxMesh(pg, C.pilasterW + 0.10, 0.25, C.pilasterD + 0.08, trimMat, 0, 0.125, 0)
      .name = 'hall-arch-p32-pilaster-plinth';
    boxMesh(pg, C.pilasterW, C.pilasterH, C.pilasterD, pilasterMat, 0, C.pilasterH / 2, 0)
      .name = 'hall-arch-p32-pilaster-shaft';
    boxMesh(pg, C.pilasterW + 0.10, 0.18, C.pilasterD + 0.08, trimMat, 0, C.pilasterH - 0.09, 0)
      .name = 'hall-arch-p32-pilaster-capital';
    glowBox(pg, 0.12, 0.12, 0.03, 0, 2.60, C.pilasterD / 2 + 0.015,
      'hall-arch-p32-pilaster-indicator');
  }
  /* (2) Nord-Empore: Platte 3,20..3,40 an der Nordwand, 4 Stuetzen
     (volle 3,20 m Kopffreiheit darunter), Stirnbalken mit
     Notlicht-Leiste, Stahl-Gelaender 3,40..4,40 mit Leiter-Luecke
     und Steigleiter an der Stirnflaeche. */
  const galCx = (C.galleryX0 + C.galleryX1) / 2;
  const galCz = (C.galleryZ0 + C.galleryZ1) / 2;
  const galLen = C.galleryX1 - C.galleryX0;
  const galFy = floorAt(galCx, galCz);
  const galleryG = hallArchSubGroup(root, 'hall-arch-p32-gallery', {
    isHallArchP32Gallery: true, kind: 'gallery', id: L.gallery.id,
    x: galCx, z: galCz, groundY: galFy,
    undersideY: galFy + C.galleryY0, deckTopY: galFy + C.galleryY1,
    railingTopY: galFy + C.railingTopY, supportCount: L.gallery.supports.length
  });
  galleryG.position.set(0, galFy, 0);
  const slabY = (C.galleryY0 + C.galleryY1) / 2;
  boxMesh(galleryG, galLen, C.galleryY1 - C.galleryY0, C.galleryDepth, slabMat, galCx, slabY, galCz)
    .name = 'hall-arch-p32-gallery-slab';
  boxMesh(galleryG, galLen, 0.28, 0.20, steelMat, galCx, C.galleryY0 - 0.14, C.galleryZ1 - 0.10)
    .name = 'hall-arch-p32-gallery-fascia';
  const strip = glowBox(galleryG, galLen, 0.05, 0.03, galCx, C.galleryY0 - 0.14, C.galleryZ1 + 0.045,
    'hall-arch-p32-gallery-glow-strip');
  strip.userData.isHallArchP32GalleryStrip = true;
  for (const s of L.gallery.supports) {
    const sg = hallArchSubGroup(galleryG, `hall-arch-p32-gallery-support-${s.id}`, {
      isHallArchP32GallerySupport: true, kind: 'gallerySupport', id: s.id,
      x: s.x, z: s.z, groundY: galFy, topY: galFy + C.galleryY0
    });
    sg.position.set(s.x, 0, s.z);
    boxMesh(sg, C.supportSize + 0.08, 0.12, C.supportSize + 0.08, steelMat, 0, 0.06, 0)
      .name = 'hall-arch-p32-gallery-support-foot';
    boxMesh(sg, C.supportSize, C.galleryY0, C.supportSize, steelMat, 0, C.galleryY0 / 2, 0)
      .name = 'hall-arch-p32-gallery-support-shaft';
  }
  const railZ = C.galleryZ1 - 0.075;
  const frontX0 = C.galleryX0 + 0.05;
  const frontX1 = C.ladderX0 - 0.30;
  const frontLen = frontX1 - frontX0;
  const frontCx = (frontX0 + frontX1) / 2;
  const railPost = (parent, x, z) => {
    const ph = C.railingTopY - 0.06 - C.galleryY1;
    boxMesh(parent, C.railingPostSize, ph, C.railingPostSize, steelMat, x,
      C.galleryY1 + ph / 2, z).name = 'hall-arch-p32-gallery-railing-post';
  };
  for (let i = 0; i <= 6; i++) railPost(galleryG, frontX0 + (frontLen * i) / 6, railZ);
  boxMesh(galleryG, frontLen + 0.06, 0.06, 0.06, steelMat, frontCx, C.railingTopY - 0.03, railZ)
    .name = 'hall-arch-p32-gallery-railing-top';
  boxMesh(galleryG, frontLen, 0.05, 0.05, steelMat, frontCx, C.railingMidY, railZ)
    .name = 'hall-arch-p32-gallery-railing-mid';
  const eastX = C.galleryX1 - 0.10;
  const eastZ0 = C.galleryZ0 + 0.08;
  const eastZ1 = railZ;
  const eastLen = eastZ1 - eastZ0;
  const eastCz = (eastZ0 + eastZ1) / 2;
  for (let i = 0; i <= 2; i++) railPost(galleryG, eastX, eastZ0 + (eastLen * i) / 2);
  boxMesh(galleryG, 0.06, 0.06, eastLen + 0.06, steelMat, eastX, C.railingTopY - 0.03, eastCz)
    .name = 'hall-arch-p32-gallery-railing-top-east';
  boxMesh(galleryG, 0.05, 0.05, eastLen, steelMat, eastX, C.railingMidY, eastCz)
    .name = 'hall-arch-p32-gallery-railing-mid-east';
  const ladderG = hallArchSubGroup(galleryG, 'hall-arch-p32-gallery-ladder', {
    isHallArchP32GalleryLadder: true, kind: 'galleryLadder', id: 'steigleiter',
    x: (C.ladderX0 + C.ladderX1) / 2, z: C.ladderZ, groundY: galFy,
    topY: galFy + C.ladderTopY
  });
  ladderG.position.set(0, 0, 0);
  for (const lx of [C.ladderX0, C.ladderX1]) {
    boxMesh(ladderG, 0.06, C.ladderTopY, 0.06, steelMat, lx, C.ladderTopY / 2, C.ladderZ)
      .name = 'hall-arch-p32-gallery-ladder-rail';
    for (const by of [1.5, 3.0]) {
      boxMesh(ladderG, 0.06, 0.06, 0.28, steelMat, lx, by, (C.ladderZ + C.galleryZ1 - 0.10) / 2)
        .name = 'hall-arch-p32-gallery-ladder-bracket';
    }
  }
  for (let ry2 = 0.35; ry2 <= 3.30; ry2 += 0.28) {
    boxMesh(ladderG, C.ladderX1 - C.ladderX0, 0.045, 0.045, steelMat,
      (C.ladderX0 + C.ladderX1) / 2, ry2, C.ladderZ)
      .name = 'hall-arch-p32-gallery-ladder-rung';
  }
  /* (3) 4 Holz-Tuerrahmen: 2,55 m lichte Durchgangshoehe (Sturz-
     Unterkante), Zargen in der 1,15-m-Oeffnung, Schwelle am Boden. */
  const doorsG = hallArchSubGroup(root, 'hall-arch-p32-doorframes', {
    isHallArchP32DoorFrames: true, kind: 'doorFrames', id: 'doorFrames',
    count: L.doorFrames.length
  });
  for (const def of L.doorFrames) {
    const fy = floorAt(def.x, def.z);
    const ry = def.alongX ? 0 : Math.PI / 2;
    const dg = hallArchSubGroup(doorsG, `hall-arch-p32-doorframe-${def.id}`, {
      isHallArchP32DoorFrame: true, kind: 'doorFrame', id: def.id,
      x: def.x, z: def.z, ry, alongX: def.alongX, groundY: fy,
      clearH: C.doorH, clearW: C.doorW - 0.24
    });
    dg.position.set(def.x, fy, def.z);
    dg.rotation.y = ry;
    for (const jx of [-(C.doorW / 2 - 0.06), C.doorW / 2 - 0.06]) {
      boxMesh(dg, 0.12, C.doorH, 0.34, woodMat, jx, C.doorH / 2, 0)
        .name = 'hall-arch-p32-doorframe-jamb';
    }
    boxMesh(dg, C.doorW + 0.24, 0.14, 0.34, woodMat, 0, C.doorH + 0.07, 0)
      .name = 'hall-arch-p32-doorframe-head';
    boxMesh(dg, C.doorW, 0.03, 0.30, woodDarkMat, 0, 0.015, 0)
      .name = 'hall-arch-p32-doorframe-threshold';
    glowBox(dg, 0.60, 0.05, 0.03, 0, C.doorH + 0.07, 0.185,
      'hall-arch-p32-doorframe-glow');
  }
  /* (4) Hohe Einrichtung: 2 Spinde 2,05 m an der Westwand, grosses
     Lagerregal 2,20 m an der Ostwand, Empfangs-Tresen mit Aufsatz
     an der Suedwand. */
  const furnitureG = hallArchSubGroup(root, 'hall-arch-p32-furniture', {
    isHallArchP32Furniture: true, kind: 'furniture', id: 'furniture'
  });
  for (const def of L.lockers) {
    const fy = floorAt(def.x, def.z);
    const lg = hallArchSubGroup(furnitureG, `hall-arch-p32-locker-${def.id}`, {
      isHallArchP32Locker: true, kind: 'locker', id: def.id,
      x: def.x, z: def.z, ry: def.ry, groundY: fy, topY: fy + C.lockerH
    });
    lg.position.set(def.x, fy, def.z);
    lg.rotation.y = def.ry;
    boxMesh(lg, C.lockerW + 0.04, 0.10, C.lockerD + 0.03, darkMat, 0, 0.05, 0)
      .name = 'hall-arch-p32-locker-plinth';
    boxMesh(lg, C.lockerW, C.lockerH, C.lockerD, lockerMat, 0, C.lockerH / 2, 0)
      .name = 'hall-arch-p32-locker-body';
    for (const dx of [-0.21, 0.21]) {
      boxMesh(lg, 0.40, 1.80, 0.03, lockerDoorMat, dx, 1.06, C.lockerD / 2 + 0.015)
        .name = 'hall-arch-p32-locker-door';
      boxMesh(lg, 0.05, 0.22, 0.04, darkMat, dx * 0.35, 1.06, C.lockerD / 2 + 0.04)
        .name = 'hall-arch-p32-locker-handle';
      for (const vy of [1.82, 1.90]) {
        boxMesh(lg, 0.28, 0.03, 0.02, darkMat, dx, vy, C.lockerD / 2 + 0.035)
          .name = 'hall-arch-p32-locker-vent';
      }
    }
    glowBox(lg, 0.09, 0.09, 0.03, 0.33, 1.92, C.lockerD / 2 + 0.045,
      'hall-arch-p32-locker-glow');
  }
  {
    const def = L.rack;
    const fy = floorAt(def.x, def.z);
    const rg = hallArchSubGroup(furnitureG, 'hall-arch-p32-rack-lagerregal', {
      isHallArchP32Rack: true, kind: 'storageRack', id: def.id,
      x: def.x, z: def.z, ry: def.ry, groundY: fy, topY: fy + C.rackH
    });
    rg.position.set(def.x, fy, def.z);
    rg.rotation.y = def.ry;
    for (const [px, pz] of [[-1.16, -0.21], [1.16, -0.21], [-1.16, 0.21], [1.16, 0.21]]) {
      boxMesh(rg, 0.07, C.rackH, 0.07, rackWoodMat, px, C.rackH / 2, pz)
        .name = 'hall-arch-p32-rack-post';
    }
    const shelfYs = [0.28, 0.90, 1.52, 2.14];
    for (const sy of shelfYs) {
      boxMesh(rg, C.rackW, 0.05, C.rackD, rackWoodMat, 0, sy, 0)
        .name = 'hall-arch-p32-rack-shelf';
    }
    boxMesh(rg, C.rackW, 0.08, 0.05, rackWoodMat, 0, 2.16, C.rackD / 2 - 0.025)
      .name = 'hall-arch-p32-rack-topbar';
    const boxSpots = [
      [-0.75, shelfYs[0]], [0.05, shelfYs[0]], [0.85, shelfYs[0]],
      [-0.45, shelfYs[1]], [0.45, shelfYs[1]],
      [-0.25, shelfYs[2]], [0.70, shelfYs[2]]
    ];
    for (const [bx, sy] of boxSpots) {
      boxMesh(rg, 0.58, 0.40, 0.40, storageBoxMat, bx, sy + 0.225, 0)
        .name = 'hall-arch-p32-rack-box';
    }
    glowBox(rg, 0.50, 0.05, 0.03, 0.85, 2.16, C.rackD / 2 + 0.015,
      'hall-arch-p32-rack-glow');
  }
  {
    const def = L.counter;
    const fy = floorAt(def.x, def.z);
    const cg = hallArchSubGroup(furnitureG, 'hall-arch-p32-counter-empfang', {
      isHallArchP32Counter: true, kind: 'receptionCounter', id: def.id,
      x: def.x, z: def.z, ry: def.ry, groundY: fy, topY: fy + C.counterH
    });
    cg.position.set(def.x, fy, def.z);
    cg.rotation.y = def.ry;
    boxMesh(cg, C.counterW, C.counterH, C.counterD, counterMat, 0, C.counterH / 2, 0)
      .name = 'hall-arch-p32-counter-body';
    boxMesh(cg, C.counterW + 0.16, 0.06, C.counterD + 0.12, counterTopMat, 0, C.counterH + 0.03, 0)
      .name = 'hall-arch-p32-counter-top';
    boxMesh(cg, C.counterW - 0.30, 0.70, 0.03, woodDarkMat, 0, 0.55, C.counterD / 2 + 0.015)
      .name = 'hall-arch-p32-counter-front';
    for (const px of [-1.05, 1.05]) {
      boxMesh(cg, 0.06, 0.42, 0.06, woodDarkMat, px, C.counterH + 0.06 + 0.21, -0.28)
        .name = 'hall-arch-p32-counter-post';
    }
    boxMesh(cg, C.counterW - 0.10, 0.05, 0.30, counterTopMat, 0, C.counterH + 0.06 + 0.42 + 0.025, -0.28)
      .name = 'hall-arch-p32-counter-shelf';
    glowBox(cg, 0.70, 0.05, 0.03, 0.55, 1.00, C.counterD / 2 + 0.045,
      'hall-arch-p32-counter-glow');
  }
  root.userData.groupCount = root.children.length;
  root.userData.pilasterCount = L.pilasters.length;
  root.userData.gallerySupportCount = L.gallery.supports.length;
  root.userData.doorFrameCount = L.doorFrames.length;
  root.userData.lockerCount = L.lockers.length;
  root.userData.rackCount = 1;
  root.userData.counterCount = 1;
  root.userData.glowCount = glowCount;
  root.userData.glowMaterials = [glowMat];
  root.userData.glowMaterial = glowMat;
  return root;
}
/* Schaltet die emissive Notleuchten/Indikatoren (Galerie-Leiste,
   Pilaster-Indikatoren, Tuer-Sturzleuchten, Spind-/Regal-/Tresen-
   Anzeigen) ueber die Stunde: draussen tags 0,35, abends/nachts
   1,60 (ruralLightOnAt), drinnen konstant 1,10. Rueckgabe: Anzahl
   umgeschalteter Leuchten. Ohne Baum: 0. Keine PointLights. */
export function updateHallArchP32(p32, hour, indoors) {
  const intensity = hallArchP32GlowIntensityAt(hour, indoors);
  let updated = 0;
  const apply = (o) => {
    if (!o || !o.material || !('emissiveIntensity' in o.material)) return;
    if (o.userData && o.userData.isHallArchP32Glow) {
      o.material.emissiveIntensity = intensity;
      updated++;
    }
  };
  if (Array.isArray(p32)) {
    for (const item of p32) if (item && typeof item.traverse === 'function') item.traverse(apply);
  } else if (p32 && typeof p32.traverse === 'function') {
    p32.traverse(apply);
  }
  return updated;
}

/* ---- Grafik-Detail Pfeiler 33 (Web, 1:1-Massstab): Dorf-Handwerk
   und Kirchenvorplatz als EINE Gruppe
   `hesepe-village-crafts-p33` (userData.isDynamicEffect = true,
   0 neue PointLights): (1) Dorf-Baeckerei-Pergola mit 4 Pfosten,
   Tresen-Auslage und warmem Leuchtschild (Dach 3,20 m, Schild
   2,85 m), (2) ueberdachte Holz-Fussgaengerbruecke im Gruenstreifen
   Richtung Kleingaerten/Kanal (2 Beton-Widerlager, Bohlen-Steg,
   Gelaender 1,05 m, Kopffreiheit 2,75 m, First 3,45 m ueber dem
   Steg), (3) Niedersaechsischer Obst- & Eier-Strassenstand
   "HOFLADEN" (Holzhuette 2,55 m gesamt, rotes Ziegeldach,
   Apfel-/Kartoffel-/Eierkisten, Preistafel, Daemmerungslampe) und
   (4) St.-Martin-Kirchenvorplatz vor dem 26-m-Turm (2 breite
   Naturstein-Stufen, 4 Steinpoller, 2 klassische Kirchen-
   Kandelaber 3,85 m; Tuer und Gehweg bleiben frei). Abends/
   nachts leuchten Schild, Standlampe und Kandelaber nur ueber
   emissiveIntensity (hour >= 19 || hour < 6, 0 PointLights).
   Alle Standorte sind programmatisch gegen Strassen, Haeuser und
   die bestehenden Pfeiler 19-27 geprueft (frei). */
export const VILLAGE_CRAFTS_P33_CFG = {
  /* (1) Baeckerei-Pergola: 4,80 x 3,40 m, Pfosten 3,20 m. */
  pergolaW: 4.8, pergolaD: 3.4, pergolaPostH: 3.2, pergolaRoofY: 3.2,
  pergolaPostT: 0.16, pergolaSlatCount: 9,
  counterW: 3.8, counterH: 1.04, counterD: 0.72, counterZ: -1.1,
  signY: 2.85, signW: 2.6, signH: 0.5,
  signDayIntensity: 0.35, signNightIntensity: 2.2,
  signColor: 0x6b4a26, signEmissive: 0xffb45c,
  woodColor: 0x8a6a3d, woodDarkColor: 0x6b4f2a, roofWoodColor: 0x7a5a36,
  breadColors: [0xc98a3d, 0xb5772f, 0xd9a441, 0xa8642a],
  cakeColors: [0xf2d8e2, 0xf5ead0, 0xd9a441],
  /* (2) Fussgaengerbruecke: Steg 11,00 x 3,20 m auf y = 0,55 m. */
  bridgeLen: 11, bridgeW: 3.2, deckY: 0.55,
  railingH: 1.05, headroomH: 2.75, ridgeH: 3.45,
  roofPostXs: [-4.4, -2.2, 0, 2.2, 4.4], roofPostZ: 1.45, eaveZ: 2.05,
  abutmentX: 5.15, abutmentW: 1.3, abutmentD: 3.9, abutmentH: 0.5,
  plankCount: 32, concreteColor: 0x9a9484, concreteDarkColor: 0x7d786a,
  ditchColor: 0x3a3f33, ditchWaterColor: 0x2e4a44, vergeColor: 0x5d7a44,
  /* (3) Hofladen-Huette: Plinthe 0,12 + Wand 1,90 + Dach 0,53 = 2,55 m. */
  hutW: 3.6, hutD: 2.4, hutPlinthH: 0.12, hutWallH: 1.9, hutRoofRise: 0.53,
  hutTotalH: 2.55, hutWoodColor: 0x9a6a3d, hutRoofColor: 0xa83c2a,
  hutDarkColor: 0x2b2118, lampDayIntensity: 0.25, lampNightIntensity: 2.0,
  lampColor: 0xffe2a8, lampEmissive: 0xffc65c,
  crateWoodColor: 0xa8793f, appleColor: 0xc22e22, potatoColor: 0xc9a86a,
  eggColor: 0xf5efe0, sackColor: 0xb39b6d,
  /* (4) Kirchenvorplatz: Stufen / Poller / Kandelaber. */
  stepsW: 7.2, stepUpperTopY: 0.36, stepLowerTopY: 0.18,
  stoneColor: 0xb8a888, stoneDarkColor: 0x9a8a6d, ironColor: 0x2b2f2c,
  whiteBandColor: 0xf0ead8, bollardH: 0.85,
  candelabraH: 3.85, lanternGlassY: 3.42,
  lanternDayIntensity: 0.3, lanternNightIntensity: 2.4,
  lanternColor: 0xffe9b8, lanternEmissive: 0xffc46b,
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 }
};
export const VILLAGE_CRAFTS_P33_LAYOUT = {
  bakery: {
    id: 'dorf-baeckerei', label: 'Dorf-Baeckerei-Pergola mit Auslage',
    x: 58, z: 41, ry: 0, footprintR: 2.95
  },
  bridge: {
    id: 'fussgaengerbruecke', label: 'Ueberdachte Holz-Fussgaengerbruecke',
    x: 444, z: -120, ry: 0, footprintR: 5.9
  },
  hofladen: {
    id: 'hofladen', label: 'Obst- und Eier-Strassenstand HOFLADEN',
    x: 194.5, z: 62, ry: -Math.PI / 2, footprintR: 2.3
  },
  churchSquare: {
    id: 'kirchenvorplatz', label: 'St.-Martin-Kirchenvorplatz',
    steps: { id: 'stufen', label: 'Kirchenstufen St. Martin', x: 250, z: 40.9, ry: 0, footprintR: 3.7 },
    bollards: [
      { id: 'poller-1', label: 'Steinpoller Kirchenvorplatz 1', x: 246.2, z: 38.6, footprintR: 0.35 },
      { id: 'poller-2', label: 'Steinpoller Kirchenvorplatz 2', x: 248.6, z: 38.6, footprintR: 0.35 },
      { id: 'poller-3', label: 'Steinpoller Kirchenvorplatz 3', x: 251.4, z: 38.6, footprintR: 0.35 },
      { id: 'poller-4', label: 'Steinpoller Kirchenvorplatz 4', x: 253.8, z: 38.6, footprintR: 0.35 }
    ],
    candelabra: [
      { id: 'kandelaber-west', label: 'Kirchen-Kandelaber West', x: 245.3, z: 39.3, footprintR: 0.55 },
      { id: 'kandelaber-ost', label: 'Kirchen-Kandelaber Ost', x: 254.7, z: 39.3, footprintR: 0.55 }
    ]
  }
};
export function villageCraftsSignIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? VILLAGE_CRAFTS_P33_CFG.signNightIntensity
    : VILLAGE_CRAFTS_P33_CFG.signDayIntensity;
}
export function villageCraftsLampIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? VILLAGE_CRAFTS_P33_CFG.lampNightIntensity
    : VILLAGE_CRAFTS_P33_CFG.lampDayIntensity;
}
export function villageCraftsLanternIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? VILLAGE_CRAFTS_P33_CFG.lanternNightIntensity
    : VILLAGE_CRAFTS_P33_CFG.lanternDayIntensity;
}
function villageCraftsSubGroup(parent, name, userData) {
  const g = new THREE.Group();
  g.name = name;
  g.userData = { isDynamicEffect: true, ...userData };
  parent.add(g);
  return g;
}
export function createVillageCraftsP33(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = VILLAGE_CRAFTS_P33_CFG;
  const L = VILLAGE_CRAFTS_P33_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-village-crafts-p33';
  root.userData.isDynamicEffect = true;
  const woodMat = stdMat(C.woodColor, 0.85, 0);
  const woodDarkMat = stdMat(C.woodDarkColor, 0.88, 0);
  const roofWoodMat = stdMat(C.roofWoodColor, 0.9, 0);
  const concreteMat = stdMat(C.concreteColor, 0.95, 0);
  const concreteDarkMat = stdMat(C.concreteDarkColor, 0.95, 0);
  const stoneMat = stdMat(C.stoneColor, 0.92, 0);
  const stoneDarkMat = stdMat(C.stoneDarkColor, 0.92, 0);
  const ironMat = stdMat(C.ironColor, 0.5, 0.55);
  const signMat = new THREE.MeshStandardMaterial({
    color: C.signColor, emissive: new THREE.Color(C.signEmissive),
    emissiveIntensity: C.signDayIntensity, roughness: 0.55, metalness: 0
  });
  const lampMat = new THREE.MeshStandardMaterial({
    color: C.lampColor, emissive: new THREE.Color(C.lampEmissive),
    emissiveIntensity: C.lampDayIntensity, roughness: 0.35, metalness: 0
  });
  const lanternMat = new THREE.MeshStandardMaterial({
    color: C.lanternColor, emissive: new THREE.Color(C.lanternEmissive),
    emissiveIntensity: C.lanternDayIntensity, roughness: 0.3, metalness: 0.05
  });
  /* (1) Dorf-Baeckerei-Pergola: 4 Pfosten, Latten-Dach, Tresen mit
     Brot-/Kuchen-Auslage und warm leuchtendem Schild zur Strasse. */
  {
    const def = L.bakery;
    const gy = hAt(def.x, def.z);
    const g = villageCraftsSubGroup(root, 'village-crafts-p33-bakery', {
      isVillageCraftsP33Group: true, kind: 'bakery', id: def.id,
      label: def.label, x: def.x, z: def.z, groundY: gy
    });
    const pg = villageCraftsSubGroup(g, 'village-crafts-p33-pergola', {
      isVillageCraftsPergola: true, kind: 'pergola', id: 'pergola',
      x: def.x, z: def.z, ry: def.ry, groundY: gy, footprintR: def.footprintR,
      roofY: gy + C.pergolaRoofY, signY: gy + C.signY
    });
    pg.position.set(def.x, gy, def.z);
    pg.rotation.y = def.ry;
    const px = C.pergolaW / 2 - 0.16;
    const pz = C.pergolaD / 2 - 0.16;
    for (const [ox, oz] of [[-px, -pz], [px, -pz], [-px, pz], [px, pz]]) {
      boxMesh(pg, C.pergolaPostT, C.pergolaPostH, C.pergolaPostT, woodDarkMat, ox, C.pergolaPostH / 2, oz)
        .name = 'village-crafts-p33-pergola-post';
      boxMesh(pg, 0.26, 0.1, 0.26, stoneDarkMat, ox, 0.05, oz)
        .name = 'village-crafts-p33-pergola-postfoot';
    }
    for (const bz of [-pz, pz]) {
      boxMesh(pg, C.pergolaW, 0.16, 0.14, woodMat, 0, C.pergolaRoofY - 0.08, bz)
        .name = 'village-crafts-p33-pergola-beam';
    }
    for (const bx of [-px, px]) {
      boxMesh(pg, 0.14, 0.16, C.pergolaD, woodMat, bx, C.pergolaRoofY - 0.08, 0)
        .name = 'village-crafts-p33-pergola-sidebeam';
    }
    for (let si = 0; si < C.pergolaSlatCount; si++) {
      const sx = -2.2 + si * (4.4 / (C.pergolaSlatCount - 1));
      boxMesh(pg, 0.14, 0.05, C.pergolaD + 0.4, roofWoodMat, sx, C.pergolaRoofY + 0.025, 0)
        .name = 'village-crafts-p33-pergola-slat';
    }
    /* Tresen an der Strassenseite (-z) mit Plinthe, Deckplatte und
       senkrechten Latten an der Front. */
    boxMesh(pg, C.counterW + 0.1, 0.12, C.counterD + 0.18, stoneDarkMat, 0, 0.06, C.counterZ)
      .name = 'village-crafts-p33-counter-plinth';
    boxMesh(pg, C.counterW, C.counterH - 0.18, C.counterD, woodMat, 0, 0.12 + (C.counterH - 0.18) / 2, C.counterZ)
      .name = 'village-crafts-p33-counter-body';
    boxMesh(pg, C.counterW + 0.15, 0.06, C.counterD + 0.13, woodDarkMat, 0, C.counterH + 0.01, C.counterZ)
      .name = 'village-crafts-p33-counter-top';
    for (let bi = 0; bi < 6; bi++) {
      boxMesh(pg, 0.09, C.counterH - 0.26, 0.03, woodDarkMat, -1.55 + bi * 0.62, 0.55, C.counterZ - C.counterD / 2 - 0.015)
        .name = 'village-crafts-p33-counter-batten';
    }
    /* Brot-Auslage: 9 Laibe in 2 Reihen + 3 Broetchen. */
    const loafGeo = new THREE.SphereGeometry(0.16, 10, 8);
    const loafRows = [
      { z: C.counterZ - 0.16, count: 5, y: C.counterH + 0.13 },
      { z: C.counterZ + 0.17, count: 4, y: C.counterH + 0.13 }
    ];
    let loafI = 0;
    for (const row of loafRows) {
      for (let li = 0; li < row.count; li++) {
        const loaf = new THREE.Mesh(loafGeo, stdMat(C.breadColors[loafI % C.breadColors.length], 0.8, 0));
        loaf.name = 'village-crafts-p33-bread-loaf';
        loaf.scale.set(1.45, 0.72, 0.92);
        loaf.position.set(-1.5 + li * 0.75 + (row.count === 4 ? 0.36 : 0), row.y, row.z);
        loaf.rotation.y = (loafI % 3 - 1) * 0.14;
        loaf.castShadow = true;
        loaf.receiveShadow = true;
        pg.add(loaf);
        loafI++;
      }
    }
    /* 2 Kuchen auf Staendern an den Tresen-Enden + Preisschilder. */
    const plateMat = stdMat(0xf0ead8, 0.35, 0.1);
    for (const [ci, cx] of [[0, -1.62], [1, 1.62]]) {
      const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.045, 0.17, 8), ironMat);
      pole.name = 'village-crafts-p33-cake-stand-pole';
      pole.position.set(cx, C.counterH + 0.125, C.counterZ);
      pole.castShadow = true;
      pg.add(pole);
      const plate = new THREE.Mesh(new THREE.CylinderGeometry(0.19, 0.19, 0.02, 16), plateMat);
      plate.name = 'village-crafts-p33-cake-stand-plate';
      plate.position.set(cx, C.counterH + 0.22, C.counterZ);
      plate.receiveShadow = true;
      pg.add(plate);
      const cake = new THREE.Mesh(
        new THREE.CylinderGeometry(0.15, 0.155, 0.11, 16),
        stdMat(C.cakeColors[ci % C.cakeColors.length], 0.65, 0));
      cake.name = 'village-crafts-p33-cake';
      cake.position.set(cx, C.counterH + 0.285, C.counterZ);
      cake.castShadow = true;
      pg.add(cake);
    }
    for (const tx of [-1, 0, 1]) {
      const tag = boxMesh(pg, 0.17, 0.1, 0.012, plateMat, tx, C.counterH + 0.1, C.counterZ - 0.3);
      tag.name = 'village-crafts-p33-price-tag';
      tag.rotation.x = -0.42;
      tag.castShadow = false;
    }
    /* Kleiner Gast-Tisch mit 2 Hockern und Tassen unter der Pergola. */
    const tTop = new THREE.Mesh(new THREE.CylinderGeometry(0.34, 0.34, 0.04, 16), woodDarkMat);
    tTop.name = 'village-crafts-p33-side-table-top';
    tTop.position.set(1.5, 0.74, 0.75);
    tTop.castShadow = true;
    tTop.receiveShadow = true;
    pg.add(tTop);
    const tLeg = new THREE.Mesh(new THREE.CylinderGeometry(0.035, 0.05, 0.72, 8), ironMat);
    tLeg.name = 'village-crafts-p33-side-table-leg';
    tLeg.position.set(1.5, 0.37, 0.75);
    pg.add(tLeg);
    for (const [sx2, sz2] of [[0.95, 0.55], [2.05, 0.95]]) {
      boxMesh(pg, 0.34, 0.05, 0.34, woodMat, sx2, 0.46, sz2)
        .name = 'village-crafts-p33-stool-seat';
      boxMesh(pg, 0.28, 0.44, 0.28, woodDarkMat, sx2, 0.22, sz2)
        .name = 'village-crafts-p33-stool-body';
    }
    for (const [ux, uz] of [[1.38, 0.66], [1.62, 0.84]]) {
      const cup = new THREE.Mesh(new THREE.CylinderGeometry(0.04, 0.032, 0.07, 10), plateMat);
      cup.name = 'village-crafts-p33-cup';
      cup.position.set(ux, 0.795, uz);
      cup.castShadow = true;
      pg.add(cup);
    }
    /* Leuchtschild ueber dem Tresen: Holzbretter-Ruecken, warm
       leuchtende Blende (emissive ueber updateVillageCraftsP33)
       und dunkle Schriftplatte davor. */
    boxMesh(pg, C.signW, C.signH, 0.06, woodDarkMat, 0, C.signY, -pz)
      .name = 'village-crafts-p33-sign-board';
    const signPanelMesh = boxMesh(pg, C.signW - 0.16, C.signH - 0.14, 0.03, signMat, 0, C.signY, -pz - 0.045);
    signPanelMesh.name = 'village-crafts-p33-sign-panel';
    signPanelMesh.castShadow = false;
    signPanelMesh.userData = { isVillageCraftsSignPanel: true, kind: 'bakerySignPanel', id: 'baeckerei' };
    for (const cx2 of [-(C.signW / 2 - 0.25), C.signW / 2 - 0.25]) {
      boxMesh(pg, 0.03, 0.34, 0.03, ironMat, cx2, C.signY + C.signH / 2 + 0.1, -pz)
        .name = 'village-crafts-p33-sign-chain';
    }
    const signText = canvasPanel(C.signW - 0.2, C.signH - 0.18, 1024, 200, 0x6b4a26, (ctx, Wp, Hp) => {
      ctx.clearRect(0, 0, Wp, Hp);
      ctx.fillStyle = '#3a2410';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.font = '900 104px "Red Hat Display", Arial, sans-serif';
      ctx.fillText('BAECKEREI', Wp / 2, Hp / 2 + 4);
    });
    signText.name = 'village-crafts-p33-sign-text';
    signText.position.set(0, C.signY, -pz - 0.065);
    signText.rotation.y = Math.PI;
    signText.castShadow = false;
    if (signText.material) signText.material.transparent = true;
    pg.add(signText);
  }
  /* (2) Ueberdachte Holz-Fussgaengerbruecke: 2 Beton-Widerlager,
     Graben mit Wasserlauf darunter, Bohlen-Steg, beidseitiges
     Gelaender (1,05 m) und Satteldach auf 10 Stuetzen. */
  {
    const def = L.bridge;
    const gy = hAt(def.x, def.z);
    const g = villageCraftsSubGroup(root, 'village-crafts-p33-bridge', {
      isVillageCraftsP33Group: true, kind: 'bridge', id: def.id,
      label: def.label, x: def.x, z: def.z, groundY: gy
    });
    const br = villageCraftsSubGroup(g, 'village-crafts-p33-footbridge', {
      isVillageCraftsFootbridge: true, kind: 'footbridge', id: 'fussgaengerbruecke',
      x: def.x, z: def.z, ry: def.ry, groundY: gy, footprintR: def.footprintR,
      deckY: gy + C.deckY,
      railingTopY: gy + C.deckY + C.railingH,
      headroomY: gy + C.deckY + C.headroomH,
      ridgeY: gy + C.deckY + C.ridgeH
    });
    br.position.set(def.x, gy, def.z);
    br.rotation.y = def.ry;
    const ditchMat = stdMat(C.ditchColor, 0.98, 0);
    const ditchWaterMat = stdMat(C.ditchWaterColor, 0.25, 0.15);
    const vergeMat = stdMat(C.vergeColor, 0.95, 0);
    boxMesh(br, 4.6, 0.08, 8, ditchMat, 0, 0.04, 0)
      .name = 'village-crafts-p33-ditch-bed';
    const ditchWater = boxMesh(br, 3.0, 0.03, 8, ditchWaterMat, 0, 0.095, 0);
    ditchWater.name = 'village-crafts-p33-ditch-water';
    ditchWater.castShadow = false;
    for (const vx of [-3.4, 3.4]) {
      boxMesh(br, 0.9, 0.14, 8, vergeMat, vx, 0.07, 0)
        .name = 'village-crafts-p33-ditch-verge';
    }
    for (const ax of [-C.abutmentX, C.abutmentX]) {
      boxMesh(br, C.abutmentW, C.abutmentH, C.abutmentD, concreteMat, ax, C.abutmentH / 2, 0)
        .name = 'village-crafts-p33-abutment';
      boxMesh(br, C.abutmentW + 0.24, 0.09, C.abutmentD + 0.24, concreteDarkMat, ax, C.abutmentH + 0.045, 0)
        .name = 'village-crafts-p33-abutment-cap';
    }
    for (const bz of [-1.35, 1.35]) {
      boxMesh(br, C.bridgeLen, 0.14, 0.18, woodDarkMat, 0, C.deckY - 0.13, bz)
        .name = 'village-crafts-p33-deck-beam';
    }
    for (let pi2 = 0; pi2 < C.plankCount; pi2++) {
      const pxx = -5.3 + pi2 * (10.6 / (C.plankCount - 1));
      boxMesh(br, 0.3, 0.06, C.bridgeW, (pi2 % 2 ? woodMat : roofWoodMat), pxx, C.deckY - 0.03, 0)
        .name = 'village-crafts-p33-deck-plank';
    }
    for (const rz of [-1.52, 1.52]) {
      for (let ri = 0; ri < 7; ri++) {
        boxMesh(br, 0.07, C.railingH, 0.07, woodDarkMat, -5.1 + ri * 1.7, C.deckY + C.railingH / 2, rz)
          .name = 'village-crafts-p33-railing-post';
      }
      boxMesh(br, C.bridgeLen - 0.2, 0.07, 0.1, woodMat, 0, C.deckY + C.railingH, rz)
        .name = 'village-crafts-p33-railing-top';
      boxMesh(br, C.bridgeLen - 0.2, 0.05, 0.06, woodMat, 0, C.deckY + C.railingH * 0.52, rz)
        .name = 'village-crafts-p33-railing-mid';
    }
    for (const rpz of [-C.roofPostZ, C.roofPostZ]) {
      for (const rpx of C.roofPostXs) {
        boxMesh(br, 0.13, C.headroomH, 0.13, woodDarkMat, rpx, C.deckY + C.headroomH / 2, rpz)
          .name = 'village-crafts-p33-roof-post';
      }
      boxMesh(br, C.bridgeLen + 0.2, 0.15, 0.13, woodMat, 0, C.deckY + C.headroomH, rpz)
        .name = 'village-crafts-p33-eave-beam';
    }
    for (const ex of [-C.roofPostXs[0], C.roofPostXs[C.roofPostXs.length - 1]]) {
      boxMesh(br, 0.13, 0.15, C.roofPostZ * 2 + 0.2, woodMat, ex, C.deckY + C.headroomH, 0)
        .name = 'village-crafts-p33-portal-beam';
    }
    const roofRise = C.ridgeH - C.headroomH;
    const roofSlopeLen = Math.hypot(C.eaveZ, roofRise);
    const roofAngle = Math.atan2(roofRise, C.eaveZ);
    for (const side of [-1, 1]) {
      const slab = boxMesh(br, C.bridgeLen + 0.6, 0.07, roofSlopeLen + 0.1, roofWoodMat,
        0, C.deckY + C.headroomH + roofRise / 2, side * (C.eaveZ / 2));
      slab.name = 'village-crafts-p33-roof-slab';
      slab.rotation.x = side * roofAngle;
    }
    boxMesh(br, C.bridgeLen + 0.6, 0.1, 0.18, woodDarkMat, 0, C.deckY + C.ridgeH, 0)
      .name = 'village-crafts-p33-ridge-beam';
  }
  /* (3) HOFLADEN-Strassenstand: Holzhuette mit rotem Ziegeldach,
     Verkaufsfront, Apfel-/Kartoffel-/Eierkisten, Preistafel und
     warmer Daemmerungslampe ueber der Auslage. */
  {
    const def = L.hofladen;
    const gy = hAt(def.x, def.z);
    const g = villageCraftsSubGroup(root, 'village-crafts-p33-hofladenstand', {
      isVillageCraftsP33Group: true, kind: 'hofladenStand', id: def.id,
      label: def.label, x: def.x, z: def.z, groundY: gy
    });
    const hut = villageCraftsSubGroup(g, 'village-crafts-p33-hofladen-hut', {
      isVillageCraftsHofladenHut: true, kind: 'hofladenHut', id: 'huette',
      x: def.x, z: def.z, ry: def.ry, groundY: gy, footprintR: def.footprintR,
      ridgeY: gy + C.hutTotalH, lampY: gy + 1.76
    });
    hut.position.set(def.x, gy, def.z);
    hut.rotation.y = def.ry;
    const hutWoodMat = stdMat(C.hutWoodColor, 0.88, 0);
    const hutRoofMat = stdMat(C.hutRoofColor, 0.85, 0);
    const hutDarkMat = stdMat(C.hutDarkColor, 0.95, 0);
    const crateWoodMat = stdMat(C.crateWoodColor, 0.9, 0);
    const wallTop = C.hutPlinthH + C.hutWallH;
    boxMesh(hut, C.hutW + 0.2, C.hutPlinthH, C.hutD + 0.2, concreteMat, 0, C.hutPlinthH / 2, 0)
      .name = 'village-crafts-p33-hut-plinth';
    boxMesh(hut, C.hutW, C.hutWallH, C.hutD, hutWoodMat, 0, C.hutPlinthH + C.hutWallH / 2, 0)
      .name = 'village-crafts-p33-hut-walls';
    boxMesh(hut, 2.7, 1.25, 0.06, hutDarkMat, 0, 1.05, C.hutD / 2 + 0.01)
      .name = 'village-crafts-p33-hut-opening';
    for (const fx of [-1, 1]) {
      boxMesh(hut, 0.14, C.hutWallH, 0.14, woodDarkMat, fx * (C.hutW / 2 - 0.07), C.hutPlinthH + C.hutWallH / 2, C.hutD / 2 - 0.02)
        .name = 'village-crafts-p33-hut-front-post';
    }
    boxMesh(hut, C.hutW, 0.14, 0.1, woodDarkMat, 0, wallTop - 0.07, C.hutD / 2 + 0.03)
      .name = 'village-crafts-p33-hut-front-beam';
    boxMesh(hut, C.hutW - 0.3, 0.06, 0.55, woodDarkMat, 0, 0.95, C.hutD / 2 + 0.24)
      .name = 'village-crafts-p33-hut-shelf';
    for (const sx3 of [-1.4, 1.4]) {
      boxMesh(hut, 0.06, 0.83, 0.06, woodDarkMat, sx3, 0.51, C.hutD / 2 + 0.44)
        .name = 'village-crafts-p33-hut-shelf-post';
    }
    const jarMats = [stdMat(0xc22e22, 0.5, 0), stdMat(0xe8b81e, 0.5, 0), stdMat(0x2e7a3a, 0.5, 0)];
    for (let ji = 0; ji < 5; ji++) {
      const jar = new THREE.Mesh(new THREE.CylinderGeometry(0.055, 0.06, 0.15, 10), jarMats[ji % 3]);
      jar.name = 'village-crafts-p33-hut-jar';
      jar.position.set(-1.2 + ji * 0.6, 1.055, C.hutD / 2 + 0.24);
      jar.castShadow = true;
      hut.add(jar);
    }
    const roofRun = C.hutW / 2 + 0.3;
    const hutSlopeLen = Math.hypot(roofRun, C.hutRoofRise) + 0.08;
    const hutRoofAngle = Math.atan2(C.hutRoofRise, roofRun);
    for (const side of [-1, 1]) {
      const slab = boxMesh(hut, hutSlopeLen, 0.07, C.hutD + 0.6, hutRoofMat,
        side * (roofRun / 2), wallTop + C.hutRoofRise / 2, 0);
      slab.name = 'village-crafts-p33-hut-roof-slab';
      slab.rotation.z = -side * hutRoofAngle;
    }
    boxMesh(hut, 0.14, 0.09, C.hutD + 0.7, woodDarkMat, 0, C.hutTotalH - 0.045, 0)
      .name = 'village-crafts-p33-hut-ridge';
    const gableShape = new THREE.Shape();
    gableShape.moveTo(-C.hutW / 2, 0);
    gableShape.lineTo(C.hutW / 2, 0);
    gableShape.lineTo(0, C.hutRoofRise);
    gableShape.closePath();
    const gableGeo = new THREE.ExtrudeGeometry(gableShape, { depth: 0.06, bevelEnabled: false });
    const gableFront = new THREE.Mesh(gableGeo, hutWoodMat);
    gableFront.name = 'village-crafts-p33-hut-gable-front';
    gableFront.position.set(0, wallTop, C.hutD / 2 - 0.06);
    gableFront.castShadow = true;
    gableFront.receiveShadow = true;
    hut.add(gableFront);
    const gableBack = new THREE.Mesh(gableGeo, hutWoodMat);
    gableBack.name = 'village-crafts-p33-hut-gable-back';
    gableBack.position.set(0, wallTop, -C.hutD / 2);
    gableBack.castShadow = true;
    gableBack.receiveShadow = true;
    hut.add(gableBack);
    /* HOFLADEN-Schild an der Front + Daemmerungslampe am Ausleger. */
    boxMesh(hut, 2.0, 0.44, 0.05, woodDarkMat, 0, 1.78, C.hutD / 2 + 0.06)
      .name = 'village-crafts-p33-hut-sign-board';
    const hutSignText = canvasPanel(1.9, 0.38, 1024, 210, 0x6b4f2a, (ctx, Wp, Hp) => {
      ctx.clearRect(0, 0, Wp, Hp);
      ctx.fillStyle = '#f3e9cf';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.font = '900 118px "Red Hat Display", Arial, sans-serif';
      ctx.fillText('HOFLADEN', Wp / 2, Hp / 2 + 4);
    });
    hutSignText.name = 'village-crafts-p33-hut-sign-text';
    hutSignText.position.set(0, 1.78, C.hutD / 2 + 0.09);
    hutSignText.castShadow = false;
    if (hutSignText.material) hutSignText.material.transparent = true;
    hut.add(hutSignText);
    boxMesh(hut, 0.1, 0.3, 0.05, ironMat, 1.5, 1.9, C.hutD / 2 + 0.03)
      .name = 'village-crafts-p33-hut-lamp-plate';
    boxMesh(hut, 0.05, 0.05, 0.6, ironMat, 1.5, 2.02, C.hutD / 2 + 0.3)
      .name = 'village-crafts-p33-hut-lamp-arm';
    const cord = new THREE.Mesh(new THREE.CylinderGeometry(0.012, 0.012, 0.2, 6), ironMat);
    cord.name = 'village-crafts-p33-hut-lamp-cord';
    cord.position.set(1.5, 1.92, C.hutD / 2 + 0.56);
    hut.add(cord);
    const shade = new THREE.Mesh(new THREE.ConeGeometry(0.14, 0.11, 12), stdMat(0x2e4a34, 0.5, 0.3));
    shade.name = 'village-crafts-p33-hut-lamp-shade';
    shade.position.set(1.5, 1.84, C.hutD / 2 + 0.56);
    shade.castShadow = true;
    hut.add(shade);
    const bulb = new THREE.Mesh(new THREE.SphereGeometry(0.07, 12, 10), lampMat);
    bulb.name = 'village-crafts-p33-hut-lamp-bulb';
    bulb.position.set(1.5, 1.76, C.hutD / 2 + 0.56);
    bulb.castShadow = false;
    bulb.userData = { isVillageCraftsLampPanel: true, kind: 'hofladenLamp', id: 'hofladen' };
    hut.add(bulb);
    /* 3 Ernte-Kisten vor der Huette: Aepfel, Kartoffeln, Eier. */
    const appleMat = stdMat(C.appleColor, 0.55, 0);
    const potatoMat = stdMat(C.potatoColor, 0.85, 0);
    const eggMat = stdMat(C.eggColor, 0.6, 0);
    const sackMat = stdMat(C.sackColor, 0.95, 0);
    const crateKinds = ['aepfel', 'kartoffeln', 'eier'];
    for (let ci2 = 0; ci2 < 3; ci2++) {
      const cx3 = -1.15 + ci2 * 1.15;
      const cz3 = C.hutD / 2 + 0.95;
      const cname = `village-crafts-p33-crate-${crateKinds[ci2]}`;
      boxMesh(hut, 0.64, 0.06, 0.46, crateWoodMat, cx3, 0.12, cz3).name = `${cname}-base`;
      boxMesh(hut, 0.64, 0.2, 0.03, crateWoodMat, cx3, 0.25, cz3 - 0.215).name = `${cname}-side`;
      boxMesh(hut, 0.64, 0.2, 0.03, crateWoodMat, cx3, 0.25, cz3 + 0.215).name = `${cname}-side`;
      boxMesh(hut, 0.03, 0.2, 0.46, crateWoodMat, cx3 - 0.305, 0.25, cz3).name = `${cname}-side`;
      boxMesh(hut, 0.03, 0.2, 0.46, crateWoodMat, cx3 + 0.305, 0.25, cz3).name = `${cname}-side`;
      if (crateKinds[ci2] === 'aepfel') {
        for (const [ax2, az2] of [[-0.18, -0.1], [0, -0.1], [0.18, -0.1], [-0.18, 0.1], [0, 0.1], [0.18, 0.1]]) {
          const ap = new THREE.Mesh(new THREE.SphereGeometry(0.055, 10, 8), appleMat);
          ap.name = 'village-crafts-p33-crate-aepfel-apple';
          ap.position.set(cx3 + ax2, 0.34, cz3 + az2);
          ap.castShadow = true;
          hut.add(ap);
        }
      } else if (crateKinds[ci2] === 'kartoffeln') {
        for (const [ax3, az3] of [[-0.17, -0.09], [0.02, -0.11], [0.19, -0.04], [-0.08, 0.1], [0.13, 0.12]]) {
          const po = new THREE.Mesh(new THREE.SphereGeometry(0.06, 10, 8), potatoMat);
          po.name = 'village-crafts-p33-crate-kartoffeln-potato';
          po.scale.set(1.5, 0.8, 1);
          po.position.set(cx3 + ax3, 0.33, cz3 + az3);
          po.rotation.y = ax3 * 4;
          po.castShadow = true;
          hut.add(po);
        }
      } else {
        boxMesh(hut, 0.5, 0.07, 0.32, sackMat, cx3, 0.34, cz3)
          .name = 'village-crafts-p33-crate-eier-carton';
        for (const [ax4, az4] of [[-0.15, -0.08], [0, -0.08], [0.15, -0.08], [-0.15, 0.08], [0, 0.08], [0.15, 0.08]]) {
          const eg = new THREE.Mesh(new THREE.SphereGeometry(0.034, 8, 8), eggMat);
          eg.name = 'village-crafts-p33-crate-eier-egg';
          eg.scale.set(1, 1.25, 1);
          eg.position.set(cx3 + ax4, 0.4, cz3 + az4);
          eg.castShadow = true;
          hut.add(eg);
        }
      }
    }
    /* Preistafel als A-Staffelei neben der Huette. */
    const priceG = villageCraftsSubGroup(hut, 'village-crafts-p33-price-board', {
      isVillageCraftsPriceBoard: true, kind: 'priceBoard', id: 'preistafel'
    });
    priceG.position.set(2.1, 0, C.hutD / 2 + 0.75);
    const boardFront = boxMesh(priceG, 0.55, 0.75, 0.03, hutWoodMat, 0, 0.36, 0.12);
    boardFront.name = 'village-crafts-p33-price-board-front';
    boardFront.rotation.x = -0.32;
    const boardBack = boxMesh(priceG, 0.55, 0.75, 0.03, hutWoodMat, 0, 0.36, -0.12);
    boardBack.name = 'village-crafts-p33-price-board-back';
    boardBack.rotation.x = 0.32;
    const priceText = canvasPanel(0.5, 0.68, 512, 640, 0xf3e9cf, (ctx, Wp, Hp) => {
      ctx.fillStyle = '#f3e9cf';
      ctx.fillRect(0, 0, Wp, Hp);
      ctx.fillStyle = '#2b2118';
      ctx.textAlign = 'center';
      ctx.font = '900 72px "Red Hat Display", Arial, sans-serif';
      ctx.fillText('AEPFEL', Wp / 2, 150);
      ctx.font = '800 64px "Red Hat Text", Arial, sans-serif';
      ctx.fillText('2,50', Wp / 2, 230);
      ctx.font = '900 72px "Red Hat Display", Arial, sans-serif';
      ctx.fillText('EIER', Wp / 2, 360);
      ctx.font = '800 64px "Red Hat Text", Arial, sans-serif';
      ctx.fillText('3,90', Wp / 2, 440);
      ctx.font = '900 58px "Red Hat Display", Arial, sans-serif';
      ctx.fillText('KARTOFFELN', Wp / 2, 560);
    });
    priceText.name = 'village-crafts-p33-price-board-text';
    priceText.position.set(0, 0.36, 0.145);
    priceText.rotation.x = -0.32;
    priceText.castShadow = false;
    priceG.add(priceText);
    for (const [sx4, sz4] of [[-2.15, 0.7], [-1.98, 1.28]]) {
      const sack = new THREE.Mesh(new THREE.SphereGeometry(0.32, 10, 8), sackMat);
      sack.name = 'village-crafts-p33-potato-sack';
      sack.scale.set(1, 0.82, 1);
      sack.position.set(sx4, 0.26, sz4);
      sack.castShadow = true;
      sack.receiveShadow = true;
      hut.add(sack);
      const knot = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.09, 0.14, 8), sackMat);
      knot.name = 'village-crafts-p33-potato-sack-knot';
      knot.position.set(sx4, 0.52, sz4);
      hut.add(knot);
    }
  }
  /* (4) St.-Martin-Kirchenvorplatz: 2 breite Naturstein-Stufen
     direkt vor dem Turm (Tuerachse frei), 4 Steinpoller zur
     Strasse hin und 2 klassische Kandelaber (3,85 m) mit warmen
     Laternenkoepfen links und rechts der Stufen. */
  {
    const def = L.churchSquare;
    const gy0 = hAt(def.steps.x, def.steps.z);
    const g = villageCraftsSubGroup(root, 'village-crafts-p33-church-square', {
      isVillageCraftsP33Group: true, kind: 'churchSquare', id: def.id,
      label: def.label, x: def.steps.x, z: def.steps.z, groundY: gy0
    });
    const st = villageCraftsSubGroup(g, 'village-crafts-p33-church-steps', {
      isVillageCraftsChurchSteps: true, kind: 'churchSteps', id: 'stufen',
      x: def.steps.x, z: def.steps.z, ry: def.steps.ry, groundY: gy0,
      footprintR: def.steps.footprintR,
      topY: gy0 + C.stepUpperTopY, lowerTopY: gy0 + C.stepLowerTopY
    });
    st.position.set(def.steps.x, gy0, def.steps.z);
    st.rotation.y = def.steps.ry;
    boxMesh(st, C.stepsW, C.stepLowerTopY, 0.5, stoneDarkMat, 0, C.stepLowerTopY / 2, -0.5)
      .name = 'village-crafts-p33-step-lower';
    boxMesh(st, C.stepsW, C.stepUpperTopY, 0.5, stoneMat, 0, C.stepUpperTopY / 2, 0)
      .name = 'village-crafts-p33-step-upper';
    for (const cx4 of [-1, 1]) {
      boxMesh(st, 0.3, 0.42, 1.1, stoneDarkMat, cx4 * (C.stepsW / 2 + 0.15), 0.21, -0.25)
        .name = 'village-crafts-p33-step-cheek';
    }
    for (const b of def.bollards) {
      const gy = hAt(b.x, b.z);
      const bg4 = villageCraftsSubGroup(g, `village-crafts-p33-bollard-${b.id}`, {
        isVillageCraftsChurchBollard: true, kind: 'churchBollard', id: b.id,
        label: b.label, x: b.x, z: b.z, groundY: gy, footprintR: b.footprintR
      });
      bg4.position.set(b.x, gy, b.z);
      const bandMat = stdMat(C.whiteBandColor, 0.8, 0);
      boxMesh(bg4, 0.34, 0.1, 0.34, stoneDarkMat, 0, 0.05, 0)
        .name = `village-crafts-p33-bollard-${b.id}-base`;
      const body = new THREE.Mesh(new THREE.CylinderGeometry(0.15, 0.18, 0.6, 12), stoneMat);
      body.name = `village-crafts-p33-bollard-${b.id}-body`;
      body.position.y = 0.4;
      body.castShadow = true;
      body.receiveShadow = true;
      bg4.add(body);
      const band = new THREE.Mesh(new THREE.CylinderGeometry(0.165, 0.17, 0.09, 12), bandMat);
      band.name = `village-crafts-p33-bollard-${b.id}-band`;
      band.position.y = 0.58;
      bg4.add(band);
      const cap5 = new THREE.Mesh(new THREE.SphereGeometry(0.16, 12, 8), stoneMat);
      cap5.name = `village-crafts-p33-bollard-${b.id}-cap`;
      cap5.scale.set(1, 0.55, 1);
      cap5.position.y = 0.76;
      cap5.castShadow = true;
      bg4.add(cap5);
    }
    for (const cd of def.candelabra) {
      const gy = hAt(cd.x, cd.z);
      const cg = villageCraftsSubGroup(g, `village-crafts-p33-candelabrum-${cd.id}`, {
        isVillageCraftsCandelabrum: true, kind: 'candelabrum', id: cd.id,
        label: cd.label, x: cd.x, z: cd.z, groundY: gy,
        footprintR: cd.footprintR,
        lanternY: gy + C.lanternGlassY, topY: gy + C.candelabraH
      });
      cg.position.set(cd.x, gy, cd.z);
      boxMesh(cg, 0.44, 0.14, 0.44, stoneDarkMat, 0, 0.07, 0)
        .name = `village-crafts-p33-candelabrum-${cd.id}-base`;
      const baseCyl = new THREE.Mesh(new THREE.CylinderGeometry(0.17, 0.21, 0.22, 12), stoneMat);
      baseCyl.name = `village-crafts-p33-candelabrum-${cd.id}-plinth`;
      baseCyl.position.y = 0.25;
      baseCyl.castShadow = true;
      baseCyl.receiveShadow = true;
      cg.add(baseCyl);
      const post = new THREE.Mesh(new THREE.CylinderGeometry(0.045, 0.065, 2.85, 10), ironMat);
      post.name = `village-crafts-p33-candelabrum-${cd.id}-post`;
      post.position.y = 1.785;
      post.castShadow = true;
      cg.add(post);
      const collar = new THREE.Mesh(new THREE.CylinderGeometry(0.09, 0.09, 0.07, 10), ironMat);
      collar.name = `village-crafts-p33-candelabrum-${cd.id}-collar`;
      collar.position.y = 3.08;
      cg.add(collar);
      boxMesh(cg, 0.32, 0.04, 0.32, ironMat, 0, 3.24, 0)
        .name = `village-crafts-p33-candelabrum-${cd.id}-frame-bottom`;
      const glass = boxMesh(cg, 0.27, 0.36, 0.27, lanternMat, 0, C.lanternGlassY, 0);
      glass.name = `village-crafts-p33-candelabrum-${cd.id}-lantern`;
      glass.castShadow = false;
      glass.userData = { isVillageCraftsLanternPanel: true, kind: 'churchLantern', id: cd.id };
      for (const [fx2, fz2] of [[-0.14, -0.14], [0.14, -0.14], [-0.14, 0.14], [0.14, 0.14]]) {
        boxMesh(cg, 0.03, 0.4, 0.03, ironMat, fx2, C.lanternGlassY, fz2)
          .name = `village-crafts-p33-candelabrum-${cd.id}-frame-post`;
      }
      boxMesh(cg, 0.32, 0.04, 0.32, ironMat, 0, 3.6, 0)
        .name = `village-crafts-p33-candelabrum-${cd.id}-frame-top`;
      const cap6 = new THREE.Mesh(new THREE.ConeGeometry(0.27, 0.2, 4), ironMat);
      cap6.name = `village-crafts-p33-candelabrum-${cd.id}-cap`;
      cap6.position.y = 3.71;
      cap6.rotation.y = Math.PI / 4;
      cap6.castShadow = true;
      cg.add(cap6);
      const finial = new THREE.Mesh(new THREE.SphereGeometry(0.05, 10, 8), ironMat);
      finial.name = `village-crafts-p33-candelabrum-${cd.id}-finial`;
      finial.position.y = 3.8;
      cg.add(finial);
    }
  }
  root.userData.groupCount = 4;
  root.userData.bakeryCount = 1;
  root.userData.pergolaCount = 1;
  root.userData.bridgeCount = 1;
  root.userData.hofladenCount = 1;
  root.userData.churchSquareCount = 1;
  root.userData.churchStepsCount = 1;
  root.userData.bollardCount = L.churchSquare.bollards.length;
  root.userData.candelabrumCount = L.churchSquare.candelabra.length;
  root.userData.crateCount = 3;
  root.userData.signMaterials = [signMat];
  root.userData.signMaterial = signMat;
  root.userData.lampMaterials = [lampMat];
  root.userData.lampMaterial = lampMat;
  root.userData.lanternMaterials = [lanternMat];
  root.userData.lanternMaterial = lanternMat;
  return root;
}
/* Schaltet Baeckerei-Leuchtschild (tags 0,35 / abends+nachts 2,2),
   Hofladen-Daemmerungslampe (0,25 / 2,0) und die 2 Kirchen-
   Kandelaber-Laternen (0,3 / 2,4) eines P33-Baums (Gruppe, Array
   oder Teilbaum) ueber ruralLightOnAt um. Rueckgabe: Anzahl
   umgeschalteter Blenden (voller Baum: 4). Ohne Baum: 0. */
export function updateVillageCraftsP33(p33, hour) {
  const signIntensity = villageCraftsSignIntensityAt(hour);
  const lampIntensity = villageCraftsLampIntensityAt(hour);
  const lanternIntensity = villageCraftsLanternIntensityAt(hour);
  let updated = 0;
  const apply = (o) => {
    if (!o || !o.material || !('emissiveIntensity' in o.material)) return;
    if (o.userData && o.userData.isVillageCraftsSignPanel) {
      o.material.emissiveIntensity = signIntensity;
      updated++;
    } else if (o.userData && o.userData.isVillageCraftsLampPanel) {
      o.material.emissiveIntensity = lampIntensity;
      updated++;
    } else if (o.userData && o.userData.isVillageCraftsLanternPanel) {
      o.material.emissiveIntensity = lanternIntensity;
      updated++;
    }
  };
  if (Array.isArray(p33)) {
    for (const h of p33) if (h && typeof h.traverse === 'function') h.traverse(apply);
  } else if (p33 && typeof p33.traverse === 'function') {
    p33.traverse(apply);
  }
  return updated;
}

/* ---- Grafik-Detail Pfeiler 34 (Web, echte 1:1-Proportionen):
   Bahnhof Hesepe an der RB18-Nahverkehrsstrecke (railX = 360,
   stationZ = 90) als EINE Gruppe `hesepe-bahnhof-p34`
   (userData.isDynamicEffect = true, 0 neue PointLights, statisches
   Welt-Mesh-Budget unveraendert 353 / 27 / 3985). Der erhoehte
   West-Bahnsteig (24 m lang, 0,55 m hoch, Bahnsteigkante 3,5 m von
   der Gleismitte, also >= 3,2 m Lichtraum) liegt mit z = 78..102
   weit suedlich abseits des Bahnuebergangs bei der Bahnhofstrasse
   (360, 32), der ort-bahnhof-Strasse x = 335 (>= 17 m), der
   Haeuser (die Generierung sperrt 22 m beidseits der Gleisachse)
   und der Wohnhaeuser im Ortskern (westlich von x = 348). Darauf
   stehen: ein 3,40 m hohes DB-Glas-Wartedach (Hoehe ab
   Bahnsteigoberkante) mit 4 Anthrazit-Stuetzen, Glas-Rueckwand und
   2 Wartebaenken, das blaue DB-Stationsschild HESEPE (3,05 m
   breit, Schildmitte 3,05 m ueber dem Bahnsteig), eine
   Leucht-Abfahrtstafel, eine doppelseitige Bahnhofsuhr (Mitte
   3,65 m ueber dem Bahnsteig, Zeiger folgen der Stunde) und
   2 Bahnsteig-Leuchtmasten (5,20 m ueber dem Bahnsteig). Am
   Boden daneben: rot-silberner DB-Fahrkartenautomat (1,95 m ab
   Bahnsteigoberkante), Fahrplan-Vitrine an der Glasrueckwand,
   2 Muelleimer auf dem Bahnsteig und 5 Fahrrad-Anlehnbuegel auf
   dem westlichen Vorplatz. Alle Teile stehen exakt auf
   heightAt(x, z) (Standard: groundHeightAt); Schild, Tafel,
   Uhr, Mastlampen und Automatendisplay laufen nur ueber
   emissiveIntensity (Tag/Nacht ueber updateBahnhofP34). ---- */
export const BAHNHOF_P34_CFG = {
  clearance: { minTrackClearM: 3.2, platformEdgeClearM: 3.5 },
  platform: {
    lengthM: 24, widthM: 3, heightM: 0.55,
    concreteColor: 0x9a9484, concreteDarkColor: 0x7d786a,
    whiteLineColor: 0xf2f0e6, tactileColor: 0xd8c26a,
    safetyLineW: 0.3, tactileW: 0.4, markH: 0.03,
    rampRunM: 3.5, rampW: 2
  },
  shelter: {
    lenM: 10, depM: 1.8, roofHFromPlatform: 3.4, roofT: 0.12,
    postSize: 0.14, postCount: 4, benchCount: 2,
    anthraciteColor: 0x2b2f2c, glassColor: 0xbcd8e2, glassOpacity: 0.4,
    benchColor: 0x8a6a3d, benchLegColor: 0x3a4046
  },
  sign: {
    panelW: 3.05, panelH: 0.85, centreFromPlatform: 3.05,
    bg: '#1d4e89', fg: '#ffffff', text: 'HESEPE',
    dayIntensity: 0.35, nightIntensity: 2.2
  },
  departure: {
    panelW: 2.2, panelH: 1.2, centreFromPlatform: 2.45,
    dayIntensity: 0.4, nightIntensity: 2.4
  },
  clock: {
    faceR: 0.5, centreFromPlatform: 3.65, rimColor: 0x2b2f2c,
    dayIntensity: 0.25, nightIntensity: 2.0
  },
  mast: {
    mastH: 5.2, poleR: 0.08, armLen: 1.6, poleColor: 0x3a4046,
    lampColor: 0xffe6b0, dayIntensity: 0.2, nightIntensity: 2.2
  },
  ticketMachine: {
    heightM: 1.95, widthM: 0.95, depthM: 0.6,
    redColor: 0xc1271b, silverColor: 0xb8bcc2, darkColor: 0x2b2f2c,
    displayDayIntensity: 0.3, displayNightIntensity: 1.8
  },
  timetable: { frameColor: 0x2b2f2c, sheetColor: 0xf2ecd8, sheetEmissive: 0.35 },
  bin: { r: 0.28, h: 0.65, color: 0x2e4a3a },
  bikeRack: { heightM: 0.8, widthM: 0.66, color: 0xa8adb5 }
};
export const BAHNHOF_P34_LAYOUT = {
  track: { id: 'rb18-gleismitte', label: 'RB18-Gleismitte', x: HESEPE_WORLD.railX, z: HESEPE_WORLD.stationZ },
  crossing: { id: 'bahnuebergang-bahnhofstrasse', label: 'Bahnuebergang Bahnhofstrasse', x: CROSSING_CFG.x, z: CROSSING_CFG.roadZ },
  platform: {
    id: 'rb18-bahnsteig-west', label: 'Erhoehter RB18-Bahnsteig West',
    x: 355, z: 90, ry: 0, lengthM: 24, widthM: 3, heightM: 0.55,
    edgeClearanceM: 3.5, obstacleR: 0
  },
  ramp: {
    id: 'bahnsteig-rampe-sued', label: 'Bahnsteig-Rampe Sued',
    x: 355, z: 76.25, ry: 0, runM: 3.5, widthM: 2
  },
  shelter: {
    id: 'db-glas-wartedach', label: 'DB-Glas-Wartedach Hesepe',
    x: 354.5, z: 90, ry: 0, lenM: 10, depM: 1.8, roofHFromPlatform: 3.4,
    posts: [
      { id: 'west-nord', dx: -0.75, dz: -4.5 }, { id: 'ost-nord', dx: 0.75, dz: -4.5 },
      { id: 'west-sued', dx: -0.75, dz: 4.5 }, { id: 'ost-sued', dx: 0.75, dz: 4.5 }
    ],
    benches: [
      { id: 'wartebank-nord', dz: -2.2 }, { id: 'wartebank-sued', dz: 2.2 }
    ],
    obstacleR: 0
  },
  sign: {
    id: 'db-stationsschild', label: 'DB-Bahnhofsschild HESEPE',
    x: 355, z: 99.5, ry: 0, text: 'HESEPE', panelW: 3.05, panelH: 0.85,
    centreFromPlatform: 3.05, obstacleR: 0.5
  },
  departure: {
    id: 'leucht-abfahrtstafel', label: 'Leucht-Abfahrtstafel RB18',
    x: 355.2, z: 80, ry: 0, panelW: 2.2, panelH: 1.2,
    centreFromPlatform: 2.45, obstacleR: 0.8
  },
  clock: {
    id: 'bahnhofsuhr', label: 'Doppelseitige Bahnhofsuhr Hesepe',
    x: 355, z: 96.3, ry: 0, faceR: 0.5, centreFromPlatform: 3.65,
    obstacleR: 0.4
  },
  masts: [
    { id: 'bahnsteig-mast-nord', label: 'Bahnsteig-Leuchtmast Nord', x: 353.9, z: 100.2, ry: 0, mastH: 5.2, obstacleR: 0.4 },
    { id: 'bahnsteig-mast-sued', label: 'Bahnsteig-Leuchtmast Sued', x: 353.9, z: 79.8, ry: 0, mastH: 5.2, obstacleR: 0.4 }
  ],
  ticketMachine: {
    id: 'db-fahrkartenautomat', label: 'DB-Fahrkartenautomat Rot-Silber',
    x: 354.3, z: 83, ry: 0, heightM: 1.95, obstacleR: 0.7
  },
  timetableCase: {
    id: 'fahrplan-vitrine', label: 'Fahrplan-Vitrine am Wartedach',
    x: 353.62, z: 89.2, ry: 0, obstacleR: 0
  },
  bins: [
    { id: 'muelleimer-nord', label: 'Muelleimer Bahnsteig Nord', x: 354, z: 96.8, obstacleR: 0.35 },
    { id: 'muelleimer-sued', label: 'Muelleimer Bahnsteig Sued', x: 354, z: 84, obstacleR: 0.35 }
  ],
  bikeRacks: [
    { id: 'fahrradbuegel-1', label: 'Fahrrad-Anlehnbuegel 1', x: 352.2, z: 80, obstacleR: 0.4 },
    { id: 'fahrradbuegel-2', label: 'Fahrrad-Anlehnbuegel 2', x: 352.2, z: 82, obstacleR: 0.4 },
    { id: 'fahrradbuegel-3', label: 'Fahrrad-Anlehnbuegel 3', x: 352.2, z: 84, obstacleR: 0.4 },
    { id: 'fahrradbuegel-4', label: 'Fahrrad-Anlehnbuegel 4', x: 352.2, z: 86, obstacleR: 0.4 },
    { id: 'fahrradbuegel-5', label: 'Fahrrad-Anlehnbuegel 5', x: 352.2, z: 88, obstacleR: 0.4 }
  ]
};
export function bahnhofP34SignIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? BAHNHOF_P34_CFG.sign.nightIntensity
    : BAHNHOF_P34_CFG.sign.dayIntensity;
}
export function bahnhofP34LampIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? BAHNHOF_P34_CFG.mast.nightIntensity
    : BAHNHOF_P34_CFG.mast.dayIntensity;
}
/* Alle Teile als EINE Gruppe `hesepe-bahnhof-p34`
   (userData.isDynamicEffect = true, 0 neue PointLights) in 4
   Untergruppen: Bahnsteig mit Rampe (1), Glas-Wartedach (2),
   Schild, Abfahrtstafel, Uhr und Leuchtmasten (3) sowie
   Fahrkartenautomat, Fahrplan-Vitrine, Muelleimer und
   Fahrrad-Buegel (4). Jede Untergruppe steht exakt auf
   heightAt(x, z) (Standard: groundHeightAt); die
   Bahnsteigoberkante liegt 0,55 m darueber, alle Hoehenangaben
   der Aufbauten gelten ab dieser Oberkante. Schild, Tafel,
   Uhrfenster, Mastlampen und Automatendisplay werden von
   updateBahnhofP34 ueber emissive gesteuert. */
export function createBahnhofP34(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = BAHNHOF_P34_CFG;
  const L = BAHNHOF_P34_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-bahnhof-p34';
  root.userData.isDynamicEffect = true;
  const platTop = C.platform.heightM;
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  const subGroup = (kind, def, name) => {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = name;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isBahnhofP34: true, kind, id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy,
      trackClearM: Math.abs(def.x - L.track.x)
    };
    root.add(g);
    return g;
  };
  /* ----- Gruppe 1: erhoehter RB18-Bahnsteig mit Rampe ----- */
  const P = C.platform;
  const platGy = hAt(L.platform.x, L.platform.z);
  const platform = new THREE.Group();
  platform.name = 'bahnhof-p34-platform';
  platform.position.set(L.platform.x, platGy, L.platform.z);
  platform.rotation.y = L.platform.ry || 0;
  platform.userData = {
    isBahnhofP34: true, kind: 'bahnsteig', id: L.platform.id,
    label: L.platform.label, x: L.platform.x, z: L.platform.z,
    ry: L.platform.ry || 0, groundY: platGy, topY: platGy + P.heightM,
    lengthM: P.lengthM, widthM: P.widthM, heightM: P.heightM,
    edgeClearanceM: L.track.x - (L.platform.x + P.widthM / 2)
  };
  root.add(platform);
  const slab = part(platform, P.widthM, P.heightM, P.lengthM,
    stdMat(P.concreteColor, 0.95, 0), 0, P.heightM / 2, 0);
  slab.name = 'bahnhof-p34-platform-slab';
  slab.castShadow = false;
  slab.userData = { isBahnhofP34Part: true, kind: 'bahnsteigPlatte', id: L.platform.id, topY: platGy + P.heightM };
  const edgeFace = part(platform, 0.08, P.heightM - 0.08, P.lengthM,
    stdMat(P.concreteDarkColor, 0.95, 0), P.widthM / 2 - 0.04, (P.heightM - 0.08) / 2, 0);
  edgeFace.name = 'bahnhof-p34-platform-edge';
  edgeFace.castShadow = false;
  const markLen = P.lengthM - 0.8;
  const whiteLine = part(platform, P.safetyLineW, P.markH, markLen,
    stdMat(P.whiteLineColor, 0.85, 0), P.widthM / 2 - 0.35, P.heightM + P.markH / 2 - 0.005, 0);
  whiteLine.name = 'bahnhof-p34-platform-white-line';
  whiteLine.castShadow = false;
  whiteLine.userData = { isBahnhofP34Part: true, kind: 'sicherheitslinie', id: L.platform.id };
  const tactile = part(platform, P.tactileW, P.markH + 0.005, markLen,
    stdMat(P.tactileColor, 0.9, 0), P.widthM / 2 - 0.78, P.heightM + (P.markH + 0.005) / 2 - 0.005, 0);
  tactile.name = 'bahnhof-p34-platform-tactile';
  tactile.castShadow = false;
  tactile.userData = { isBahnhofP34Part: true, kind: 'taktileLeitstreifen', id: L.platform.id };
  const rampSlopeLen = Math.hypot(P.rampRunM, P.heightM);
  const ramp = part(platform, P.rampW, 0.12, rampSlopeLen + 0.2,
    stdMat(P.concreteDarkColor, 0.95, 0),
    0, P.heightM / 2 - 0.04, -(P.lengthM / 2 + P.rampRunM / 2));
  ramp.name = 'bahnhof-p34-platform-ramp';
  ramp.rotation.x = -Math.atan2(P.heightM, P.rampRunM);
  ramp.userData = {
    isBahnhofP34Part: true, kind: 'bahnsteigRampe', id: L.ramp.id,
    runM: P.rampRunM, topY: platGy + P.heightM
  };
  /* ----- Gruppe 2: DB-Glas-Wartedach (3,40 m ab Bahnsteig) ----- */
  const S = C.shelter;
  const shelter = subGroup('wartedach', L.shelter, 'bahnhof-p34-shelter');
  shelter.userData.roofHFromPlatform = S.roofHFromPlatform;
  shelter.userData.roofTopY = shelter.userData.groundY + platTop + S.roofHFromPlatform;
  const anthrMat = stdMat(S.anthraciteColor, 0.5, 0.55);
  const shelterGlassMat = new THREE.MeshStandardMaterial({
    color: S.glassColor, transparent: true, opacity: S.glassOpacity,
    roughness: 0.15, metalness: 0.1, side: THREE.DoubleSide
  });
  const roofUnderFromPlatform = S.roofHFromPlatform - S.roofT;
  const postH = roofUnderFromPlatform;
  for (const pd of L.shelter.posts) {
    const post = part(shelter, S.postSize, postH, S.postSize, anthrMat,
      pd.dx, platTop + postH / 2, pd.dz);
    post.name = `bahnhof-p34-shelter-post-${pd.id}`;
    post.userData = {
      isBahnhofP34Part: true, kind: 'wartedachStuetze', id: pd.id,
      x: L.shelter.x + pd.dx, z: L.shelter.z + pd.dz,
      groundY: shelter.userData.groundY
    };
  }
  for (const sideX of [-1, 1]) {
    const beam = part(shelter, 0.12, 0.18, S.lenM + 0.4, anthrMat,
      sideX * (S.depM / 2 + 0.05), platTop + roofUnderFromPlatform - 0.09, 0);
    beam.name = sideX < 0 ? 'bahnhof-p34-shelter-beam-west' : 'bahnhof-p34-shelter-beam-east';
  }
  for (const bz of [-S.lenM / 2, 0, S.lenM / 2]) {
    const cross = part(shelter, S.depM + 0.3, 0.14, 0.12, anthrMat,
      0, platTop + roofUnderFromPlatform - 0.07, bz);
    cross.name = 'bahnhof-p34-shelter-beam-cross';
  }
  const shelterRoof = part(shelter, S.depM + 0.3, S.roofT, S.lenM + 0.4, shelterGlassMat,
    0, platTop + roofUnderFromPlatform + S.roofT / 2, 0);
  shelterRoof.name = 'bahnhof-p34-shelter-glasdach';
  shelterRoof.castShadow = false;
  shelterRoof.userData = {
    isBahnhofP34Part: true, kind: 'wartedachGlasdach', id: L.shelter.id,
    roofY0: shelter.userData.groundY + platTop + roofUnderFromPlatform,
    roofY1: shelter.userData.groundY + platTop + S.roofHFromPlatform
  };
  const backWall = part(shelter, 0.06, 2.2, S.lenM - 0.4, shelterGlassMat,
    -(S.depM / 2) + 0.07, platTop + 0.25 + 1.1, 0);
  backWall.name = 'bahnhof-p34-shelter-backglass';
  backWall.castShadow = false;
  backWall.userData = { isBahnhofP34Part: true, kind: 'glasRueckwand', id: L.shelter.id };
  part(shelter, 0.1, 0.12, S.lenM - 0.4, anthrMat, -(S.depM / 2) + 0.07, platTop + 0.25, 0)
    .name = 'bahnhof-p34-shelter-backglass-rail-low';
  part(shelter, 0.1, 0.12, S.lenM - 0.4, anthrMat, -(S.depM / 2) + 0.07, platTop + 2.45, 0)
    .name = 'bahnhof-p34-shelter-backglass-rail-high';
  const benchWoodMat = stdMat(S.benchColor, 0.8, 0);
  const benchLegMat = stdMat(S.benchLegColor, 0.5, 0.5);
  for (const bd of L.shelter.benches) {
    const bench = new THREE.Group();
    bench.name = `bahnhof-p34-shelter-${bd.id}`;
    bench.position.set(-0.35, platTop, bd.dz);
    bench.userData = {
      isBahnhofP34Part: true, kind: 'wartebank', id: bd.id,
      x: L.shelter.x - 0.35, z: L.shelter.z + bd.dz,
      groundY: shelter.userData.groundY
    };
    shelter.add(bench);
    part(bench, 0.45, 0.07, 2.2, benchWoodMat, 0, 0.45, 0).name = `bahnhof-p34-shelter-${bd.id}-seat`;
    part(bench, 0.06, 0.5, 2.2, benchWoodMat, -0.23, 0.85, 0).name = `bahnhof-p34-shelter-${bd.id}-back`;
    for (const lz of [-0.95, 0.95]) {
      part(bench, 0.4, 0.45, 0.08, benchLegMat, 0, 0.225, lz)
        .name = `bahnhof-p34-shelter-${bd.id}-leg`;
    }
  }
  /* ----- Gruppe 3: Schild, Abfahrtstafel, Uhr, Leuchtmasten ----- */
  const signs = subGroup('schilderUhrMasten',
    { id: 'bahnhof-schilder', label: 'Stationsschild, Tafel, Uhr und Masten', x: 355, z: 90, ry: 0 },
    'bahnhof-p34-signs');
  const makeFaceMat = (canvasW, canvasH, draw, fallbackColor, emissiveHex, dayIntensity) => {
    if (typeof document !== 'undefined' && document.createElement) {
      const cv = document.createElement('canvas');
      cv.width = canvasW;
      cv.height = canvasH;
      draw(cv.getContext('2d'), canvasW, canvasH);
      const tex = new THREE.CanvasTexture(cv);
      tex.colorSpace = THREE.SRGBColorSpace;
      tex.anisotropy = 4;
      return new THREE.MeshStandardMaterial({
        map: tex, emissive: 0xffffff, emissiveMap: tex,
        emissiveIntensity: dayIntensity, roughness: 0.4, metalness: 0
      });
    }
    return new THREE.MeshStandardMaterial({
      color: fallbackColor, emissive: emissiveHex,
      emissiveIntensity: dayIntensity, roughness: 0.4, metalness: 0
    });
  };
  const addFacePair = (parent, w, h, mat, y, namePrefix, flagKey, id) => {
    for (const side of [1, -1]) {
      const face = new THREE.Mesh(new THREE.PlaneGeometry(w, h), mat);
      face.name = `${namePrefix}-${side > 0 ? 'ost' : 'west'}`;
      face.position.set(side * 0.055, y, 0);
      face.rotation.y = side > 0 ? Math.PI / 2 : -Math.PI / 2;
      face.castShadow = false;
      face.userData = { isBahnhofP34Part: true, kind: namePrefix, id, [flagKey]: true };
      parent.add(face);
    }
  };
  /* Blaues DB-Stationsschild HESEPE, Norden des Bahnsteigs. */
  const SG = C.sign;
  const dbSignMat = makeFaceMat(1024, 288, (g, W, H) => {
    g.fillStyle = SG.bg;
    g.fillRect(0, 0, W, H);
    g.strokeStyle = SG.fg;
    g.lineWidth = 10;
    g.strokeRect(14, 14, W - 28, H - 28);
    g.fillStyle = '#ffffff';
    g.fillRect(48, 64, 170, 160);
    g.fillStyle = SG.bg;
    g.font = '900 104px Arial, sans-serif';
    g.textAlign = 'center';
    g.textBaseline = 'middle';
    g.fillText('DB', 133, 150);
    g.fillStyle = SG.fg;
    g.font = '900 150px Arial, sans-serif';
    g.fillText(SG.text, (W + 218) / 2, H / 2 + 6, W - 300);
  }, 0x1d4e89, 0x8fb8e8, SG.dayIntensity);
  {
    const def = L.sign;
    const sg = new THREE.Group();
    sg.name = 'bahnhof-p34-db-sign';
    sg.position.set(def.x - 355, 0, def.z - 90);
    sg.userData = {
      isBahnhofP34: true, kind: 'dbStationsschild', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: signs.userData.groundY,
      panelW: SG.panelW, panelH: SG.panelH,
      centreY: signs.userData.groundY + platTop + SG.centreFromPlatform
    };
    signs.add(sg);
    const postTopFromPlatform = SG.centreFromPlatform + 0.3;
    for (const pz of [-0.9, 0.9]) {
      const post = part(sg, 0.12, postTopFromPlatform, 0.12, anthrMat, 0, platTop + postTopFromPlatform / 2, pz);
      post.name = 'bahnhof-p34-db-sign-post';
    }
    part(sg, 0.08, SG.panelH, SG.panelW, stdMat(0x1d4e89, 0.5, 0.1),
      0, platTop + SG.centreFromPlatform, 0).name = 'bahnhof-p34-db-sign-backing';
    addFacePair(sg, SG.panelW, SG.panelH, dbSignMat,
      platTop + SG.centreFromPlatform, 'dbSignFace', 'isBahnhofP34Sign', def.id);
  }
  /* Leucht-Abfahrtstafel, Sueden des Bahnsteigs. */
  const DP = C.departure;
  const departureMat = makeFaceMat(512, 280, (g, W, H) => {
    g.fillStyle = '#141414';
    g.fillRect(0, 0, W, H);
    g.fillStyle = '#ffb000';
    g.textAlign = 'left';
    g.textBaseline = 'middle';
    g.font = '900 58px Arial, sans-serif';
    g.fillText('RB18', 28, 52);
    g.font = '700 34px Arial, sans-serif';
    g.fillText('ABFAHRT', 300, 52);
    g.font = '700 40px Arial, sans-serif';
    g.fillText('HESEPE', 28, 128);
    g.fillText('16:42', 320, 128);
    g.font = '700 32px Arial, sans-serif';
    g.fillText('GLEIS 1', 28, 202);
    g.fillStyle = '#e8e8e8';
    g.fillText('MUSEUMSDORF', 28, 250);
    g.fillStyle = '#ffb000';
    g.fillText('PUENKTLICH', 320, 250);
  }, 0x141414, 0xffb000, DP.dayIntensity);
  {
    const def = L.departure;
    const dg = new THREE.Group();
    dg.name = 'bahnhof-p34-departure-board';
    dg.position.set(def.x - 355, 0, def.z - 90);
    dg.userData = {
      isBahnhofP34: true, kind: 'leuchtAbfahrtstafel', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: signs.userData.groundY,
      panelW: DP.panelW, panelH: DP.panelH,
      centreY: signs.userData.groundY + platTop + DP.centreFromPlatform
    };
    signs.add(dg);
    for (const pz of [-0.75, 0.75]) {
      const post = part(dg, 0.12, DP.centreFromPlatform + 0.4, 0.12, anthrMat,
        0, platTop + (DP.centreFromPlatform + 0.4) / 2, pz);
      post.name = 'bahnhof-p34-departure-post';
    }
    part(dg, 0.1, DP.panelH, DP.panelW, anthrMat,
      0, platTop + DP.centreFromPlatform, 0).name = 'bahnhof-p34-departure-backing';
    addFacePair(dg, DP.panelW, DP.panelH, departureMat,
      platTop + DP.centreFromPlatform, 'departureFace', 'isBahnhofP34Departure', def.id);
  }
  /* Doppelseitige Bahnhofsuhr, Mitte 3,65 m ueber dem Bahnsteig. */
  const CK = C.clock;
  const clockFaceMat = makeFaceMat(512, 512, (g, W, H) => {
    g.fillStyle = '#f4f1e6';
    g.fillRect(0, 0, W, H);
    g.strokeStyle = '#222222';
    g.lineWidth = 14;
    g.beginPath();
    g.arc(256, 256, 238, 0, Math.PI * 2);
    g.stroke();
    g.lineWidth = 10;
    for (let i = 0; i < 12; i++) {
      const a = (i / 12) * Math.PI * 2;
      const major = i % 3 === 0;
      const r0 = major ? 178 : 198;
      g.beginPath();
      g.moveTo(256 + Math.sin(a) * r0, 256 - Math.cos(a) * r0);
      g.lineTo(256 + Math.sin(a) * 226, 256 - Math.cos(a) * 226);
      g.stroke();
    }
    g.fillStyle = '#222222';
    g.beginPath();
    g.arc(256, 256, 16, 0, Math.PI * 2);
    g.fill();
  }, 0xf4f1e6, 0xfff6d8, CK.dayIntensity);
  {
    const def = L.clock;
    const cg = new THREE.Group();
    cg.name = 'bahnhof-p34-clock';
    cg.position.set(def.x - 355, 0, def.z - 90);
    cg.userData = {
      isBahnhofP34: true, kind: 'bahnhofsuhr', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: signs.userData.groundY,
      faceR: CK.faceR, centreY: signs.userData.groundY + platTop + CK.centreFromPlatform
    };
    signs.add(cg);
    const centreY = platTop + CK.centreFromPlatform;
    part(cg, 0.5, 0.18, 0.5, anthrMat, 0, platTop + 0.09, 0).name = 'bahnhof-p34-clock-base';
    part(cg, 0.14, CK.centreFromPlatform, 0.14, anthrMat,
      0, platTop + CK.centreFromPlatform / 2, 0).name = 'bahnhof-p34-clock-post';
    const rim = cyl(cg, CK.faceR + 0.08, CK.faceR + 0.08, 0.2,
      stdMat(CK.rimColor, 0.5, 0.4), 0, centreY, 0, 24);
    rim.name = 'bahnhof-p34-clock-rim';
    rim.rotation.z = Math.PI / 2;
    const handMat = stdMat(0x222222, 0.5, 0.2);
    for (const side of [1, -1]) {
      const faceName = side > 0 ? 'ost' : 'west';
      const face = new THREE.Mesh(new THREE.CircleGeometry(CK.faceR, 32), clockFaceMat);
      face.name = `bahnhof-p34-clock-face-${faceName}`;
      face.position.set(side * 0.11, centreY, 0);
      face.rotation.y = side > 0 ? Math.PI / 2 : -Math.PI / 2;
      face.castShadow = false;
      face.userData = {
        isBahnhofP34Part: true, kind: 'clockFace', id: def.id,
        isBahnhofP34ClockFace: true, face: faceName
      };
      cg.add(face);
      const hourPivot = new THREE.Group();
      hourPivot.name = `bahnhof-p34-clock-hour-${faceName}`;
      hourPivot.position.set(side * 0.14, centreY, 0);
      hourPivot.userData = {
        isBahnhofP34Part: true, kind: 'clockHourHand', id: def.id,
        isBahnhofP34ClockHourHand: true, face: faceName
      };
      cg.add(hourPivot);
      part(hourPivot, 0.03, 0.3, 0.055, handMat, 0, 0.1, 0)
        .name = `bahnhof-p34-clock-hourhand-${faceName}`;
      const minutePivot = new THREE.Group();
      minutePivot.name = `bahnhof-p34-clock-minute-${faceName}`;
      minutePivot.position.set(side * 0.145, centreY, 0);
      minutePivot.userData = {
        isBahnhofP34Part: true, kind: 'clockMinuteHand', id: def.id,
        isBahnhofP34ClockMinuteHand: true, face: faceName
      };
      cg.add(minutePivot);
      part(minutePivot, 0.03, 0.44, 0.04, handMat, 0, 0.16, 0)
        .name = `bahnhof-p34-clock-minutehand-${faceName}`;
    }
  }
  /* 2 Bahnsteig-Leuchtmasten (5,20 m ueber dem Bahnsteig). */
  const MT = C.mast;
  const mastLampMat = new THREE.MeshStandardMaterial({
    color: MT.lampColor, emissive: MT.lampColor,
    emissiveIntensity: MT.dayIntensity, roughness: 0.4, metalness: 0
  });
  const mastPoleMat = stdMat(MT.poleColor, 0.45, 0.6);
  for (const def of L.masts) {
    const mg = new THREE.Group();
    mg.name = `bahnhof-p34-mast-${def.id}`;
    mg.position.set(def.x - 355, 0, def.z - 90);
    mg.userData = {
      isBahnhofP34: true, kind: 'bahnsteigLeuchtmast', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: signs.userData.groundY, mastH: MT.mastH,
      topY: signs.userData.groundY + platTop + MT.mastH
    };
    signs.add(mg);
    const mBase = cyl(mg, 0.2, 0.26, 0.5, mastPoleMat, 0, platTop + 0.25, 0, 14);
    mBase.name = `bahnhof-p34-mast-${def.id}-sockel`;
    const pole = cyl(mg, MT.poleR - 0.01, MT.poleR + 0.01, MT.mastH, mastPoleMat,
      0, platTop + MT.mastH / 2, 0, 12);
    pole.name = `bahnhof-p34-mast-${def.id}-mast`;
    cyl(mg, 0.09, 0.09, 0.07, anthrMat, 0, platTop + MT.mastH + 0.035, 0, 10)
      .name = `bahnhof-p34-mast-${def.id}-kappe`;
    part(mg, MT.armLen, 0.1, 0.1, mastPoleMat, MT.armLen / 2 - 0.1, platTop + MT.mastH - 0.15, 0)
      .name = `bahnhof-p34-mast-${def.id}-ausleger`;
    part(mg, 0.7, 0.14, 0.28, anthrMat, MT.armLen - 0.2, platTop + MT.mastH - 0.22, 0)
      .name = `bahnhof-p34-mast-${def.id}-kopf`;
    const lamp = part(mg, 0.55, 0.05, 0.2, mastLampMat, MT.armLen - 0.2, platTop + MT.mastH - 0.315, 0);
    lamp.name = `bahnhof-p34-mast-${def.id}-leuchte`;
    lamp.castShadow = false;
    lamp.userData = {
      isBahnhofP34Part: true, kind: 'mastLeuchte', id: def.id,
      isBahnhofP34MastLamp: true
    };
  }
  /* ----- Gruppe 4: Automat, Vitrine, Muelleimer, Fahrrad-Buegel ----- */
  const service = subGroup('service',
    { id: 'bahnhof-service', label: 'Fahrkartenautomat, Vitrine, Eimer und Buegel', x: 354, z: 90, ry: 0 },
    'bahnhof-p34-service');
  const TM = C.ticketMachine;
  const ticketDisplayMat = makeFaceMat(256, 200, (g, W, H) => {
    g.fillStyle = '#14406e';
    g.fillRect(0, 0, W, H);
    g.strokeStyle = '#ffffff';
    g.lineWidth = 6;
    g.strokeRect(10, 10, W - 20, H - 20);
    g.fillStyle = '#ffffff';
    g.textAlign = 'center';
    g.textBaseline = 'middle';
    g.font = '900 40px Arial, sans-serif';
    g.fillText('FAHRKARTEN', W / 2, 62);
    g.font = '700 30px Arial, sans-serif';
    g.fillText('RB18  HESEPE', W / 2, 118);
    g.fillText('DB  AUTOMAT', W / 2, 160);
  }, 0x14406e, 0x8fb8e8, TM.displayDayIntensity);
  {
    const def = L.ticketMachine;
    const tg = new THREE.Group();
    tg.name = 'bahnhof-p34-ticket-machine';
    tg.position.set(def.x - 354, 0, def.z - 90);
    tg.userData = {
      isBahnhofP34: true, kind: 'dbFahrkartenautomat', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: service.userData.groundY, heightM: TM.heightM,
      topY: service.userData.groundY + platTop + TM.heightM
    };
    service.add(tg);
    const silverMat = stdMat(TM.silverColor, 0.35, 0.65);
    const redMat = stdMat(TM.redColor, 0.45, 0.25);
    const darkMat = stdMat(TM.darkColor, 0.55, 0.4);
    part(tg, TM.depthM + 0.1, 0.12, TM.widthM + 0.1, darkMat, 0, platTop + 0.06, 0)
      .name = 'bahnhof-p34-ticket-machine-plinth';
    part(tg, TM.depthM, TM.heightM - 0.12, TM.widthM, silverMat,
      0, platTop + 0.12 + (TM.heightM - 0.12) / 2, 0).name = 'bahnhof-p34-ticket-machine-body';
    part(tg, TM.depthM + 0.04, 0.38, TM.widthM + 0.04, redMat,
      0, platTop + TM.heightM - 0.19, 0).name = 'bahnhof-p34-ticket-machine-red-band';
    const display = new THREE.Mesh(new THREE.PlaneGeometry(0.65, 0.5), ticketDisplayMat);
    display.name = 'bahnhof-p34-ticket-machine-display';
    display.position.set(TM.depthM / 2 + 0.03, platTop + 1.32, 0);
    display.rotation.y = Math.PI / 2;
    display.castShadow = false;
    display.userData = {
      isBahnhofP34Part: true, kind: 'automatDisplay', id: def.id,
      isBahnhofP34TicketDisplay: true
    };
    tg.add(display);
    part(tg, TM.depthM + 0.04, 0.62, TM.widthM - 0.24, darkMat,
      0, platTop + 0.52, 0).name = 'bahnhof-p34-ticket-machine-lower-panel';
    part(tg, 0.05, 0.34, 0.1, darkMat, TM.depthM / 2 + 0.02, platTop + 0.78, -0.24)
      .name = 'bahnhof-p34-ticket-machine-card-slot';
    part(tg, 0.05, 0.06, 0.3, darkMat, TM.depthM / 2 + 0.02, platTop + 0.88, 0.12)
      .name = 'bahnhof-p34-ticket-machine-coin-slot';
    const dbTag = new THREE.Mesh(new THREE.PlaneGeometry(0.5, 0.2), ticketDisplayMat);
    dbTag.name = 'bahnhof-p34-ticket-machine-db-tag';
    dbTag.position.set(TM.depthM / 2 + 0.045, platTop + TM.heightM - 0.19, 0);
    dbTag.rotation.y = Math.PI / 2;
    dbTag.castShadow = false;
    dbTag.userData = {
      isBahnhofP34Part: true, kind: 'automatDisplay', id: def.id,
      isBahnhofP34TicketDisplay: true
    };
    tg.add(dbTag);
  }
  {
    const def = L.timetableCase;
    const vg = new THREE.Group();
    vg.name = 'bahnhof-p34-timetable-case';
    vg.position.set(def.x - 354, 0, def.z - 90);
    vg.userData = {
      isBahnhofP34: true, kind: 'fahrplanVitrine', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: service.userData.groundY
    };
    service.add(vg);
    const frameMat = stdMat(C.timetable.frameColor, 0.5, 0.4);
    part(vg, 0.12, 1.5, 1.1, frameMat, 0, platTop + 1.55, 0)
      .name = 'bahnhof-p34-timetable-frame';
    const sheetMat = makeFaceMat(256, 340, (g, W, H) => {
      g.fillStyle = '#f2ecd8';
      g.fillRect(0, 0, W, H);
      g.fillStyle = '#1d4e89';
      g.fillRect(0, 0, W, 54);
      g.fillStyle = '#ffffff';
      g.font = '900 34px Arial, sans-serif';
      g.textAlign = 'center';
      g.fillText('FAHRPLAN', W / 2, 38);
      g.fillStyle = '#333333';
      for (let i = 0; i < 7; i++) {
        g.fillRect(18, 78 + i * 36, W - 36, 10);
      }
    }, 0xf2ecd8, 0xfff2cc, C.timetable.sheetEmissive);
    const sheet = new THREE.Mesh(new THREE.PlaneGeometry(0.9, 1.3), sheetMat);
    sheet.name = 'bahnhof-p34-timetable-sheet';
    sheet.position.set(-0.07, platTop + 1.55, 0);
    sheet.rotation.y = -Math.PI / 2;
    sheet.castShadow = false;
    sheet.userData = { isBahnhofP34Part: true, kind: 'fahrplanBlatt', id: def.id };
    vg.add(sheet);
  }
  const binMat = stdMat(C.bin.color, 0.6, 0.3);
  const binDarkMat = stdMat(0x222222, 0.8, 0.1);
  for (const def of L.bins) {
    const bg = new THREE.Group();
    bg.name = `bahnhof-p34-bin-${def.id}`;
    bg.position.set(def.x - 354, 0, def.z - 90);
    bg.userData = {
      isBahnhofP34: true, kind: 'muelleimer', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: service.userData.groundY, topY: service.userData.groundY + platTop + C.bin.h
    };
    service.add(bg);
    cyl(bg, C.bin.r - 0.02, C.bin.r, C.bin.h, binMat, 0, platTop + C.bin.h / 2, 0, 16)
      .name = `bahnhof-p34-bin-${def.id}-koerper`;
    cyl(bg, C.bin.r + 0.015, C.bin.r + 0.015, 0.07, binMat, 0, platTop + C.bin.h + 0.035, 0, 16)
      .name = `bahnhof-p34-bin-${def.id}-rand`;
    cyl(bg, C.bin.r - 0.04, C.bin.r - 0.04, 0.03, binDarkMat, 0, platTop + C.bin.h + 0.075, 0, 16)
      .name = `bahnhof-p34-bin-${def.id}-oeffnung`;
  }
  const rackMat = stdMat(C.bikeRack.color, 0.35, 0.7);
  for (const def of L.bikeRacks) {
    const rg = new THREE.Group();
    rg.name = `bahnhof-p34-bike-rack-${def.id}`;
    rg.position.set(def.x - 354, hAt(def.x, def.z) - service.userData.groundY, def.z - 90);
    rg.userData = {
      isBahnhofP34: true, kind: 'fahrradAnlehnbuegel', id: def.id, label: def.label,
      x: def.x, z: def.z, groundY: hAt(def.x, def.z), heightM: C.bikeRack.heightM
    };
    service.add(rg);
    for (const lz of [-0.3, 0.3]) {
      part(rg, 0.06, C.bikeRack.heightM, 0.06, rackMat, 0, C.bikeRack.heightM / 2, lz)
        .name = `bahnhof-p34-bike-rack-${def.id}-bein`;
      part(rg, 0.16, 0.05, 0.16, rackMat, 0, 0.025, lz)
        .name = `bahnhof-p34-bike-rack-${def.id}-fuss`;
    }
    part(rg, 0.06, 0.06, C.bikeRack.widthM, rackMat, 0, C.bikeRack.heightM, 0)
      .name = `bahnhof-p34-bike-rack-${def.id}-querrohr`;
  }
  root.userData.platformId = L.platform.id;
  root.userData.shelterId = L.shelter.id;
  root.userData.signId = L.sign.id;
  root.userData.departureId = L.departure.id;
  root.userData.clockId = L.clock.id;
  root.userData.ticketMachineId = L.ticketMachine.id;
  root.userData.timetableCaseId = L.timetableCase.id;
  root.userData.platformCount = 1;
  root.userData.shelterCount = 1;
  root.userData.signCount = 1;
  root.userData.departureCount = 1;
  root.userData.clockCount = 1;
  root.userData.mastCount = L.masts.length;
  root.userData.ticketMachineCount = 1;
  root.userData.timetableCaseCount = 1;
  root.userData.binCount = L.bins.length;
  root.userData.bikeRackCount = L.bikeRacks.length;
  root.userData.shelterPostCount = L.shelter.posts.length;
  root.userData.benchCount = L.shelter.benches.length;
  root.userData.platformTopY = platGy + P.heightM;
  root.userData.platformHeightM = P.heightM;
  root.userData.shelterRoofTopY = shelter.userData.roofTopY;
  root.userData.signCentreY = signs.userData.groundY + platTop + SG.centreFromPlatform;
  root.userData.clockCentreY = signs.userData.groundY + platTop + CK.centreFromPlatform;
  root.userData.mastTopY = signs.userData.groundY + platTop + MT.mastH;
  root.userData.ticketMachineTopY = service.userData.groundY + platTop + TM.heightM;
  root.userData.signMaterials = [dbSignMat];
  root.userData.departureMaterials = [departureMat];
  root.userData.clockFaceMaterials = [clockFaceMat];
  root.userData.mastLampMaterials = [mastLampMat];
  root.userData.ticketDisplayMaterials = [ticketDisplayMat];
  root.userData.platformGroundY = platGy;
  root.userData.shelterGroundY = shelter.userData.groundY;
  root.userData.signsGroundY = signs.userData.groundY;
  root.userData.serviceGroundY = service.userData.groundY;
  root.userData.mastGroundY = L.masts.map((d) => hAt(d.x, d.z));
  root.userData.binGroundY = L.bins.map((d) => hAt(d.x, d.z));
  root.userData.bikeRackGroundY = L.bikeRacks.map((d) => hAt(d.x, d.z));
  root.userData.ticketMachineGroundY = hAt(L.ticketMachine.x, L.ticketMachine.z);
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  return root;
}
/* Schaltet DB-Stationsschild (tags 0,35, abends/nachts 2,2),
   Leucht-Abfahrtstafel (0,4 / 2,4), Bahnhofsuhr-Ziffernblaetter
   (0,25 / 2,0), die 2 Mastlampen (0,2 / 2,2) und das
   Fahrkartenautomat-Display (0,3 / 1,8) ueber reines emissive
   um - 0 neue PointLights. Die Uhrzeiger folgen der Stunde
   (Ost-Seite gegen den Uhrzeigersinn, West-Seite gespiegelt,
   nicht-finite Stunde = 12:00). Ohne Baum: Zaehler 0, die
   Intensitaeten trotzdem als reine Regeln zurueckgegeben. */
export function updateBahnhofP34(p34, hour) {
  const night = ruralLightOnAt(hour);
  const signIntensity = night ? BAHNHOF_P34_CFG.sign.nightIntensity : BAHNHOF_P34_CFG.sign.dayIntensity;
  const departureIntensity = night ? BAHNHOF_P34_CFG.departure.nightIntensity : BAHNHOF_P34_CFG.departure.dayIntensity;
  const clockIntensity = night ? BAHNHOF_P34_CFG.clock.nightIntensity : BAHNHOF_P34_CFG.clock.dayIntensity;
  const mastIntensity = night ? BAHNHOF_P34_CFG.mast.nightIntensity : BAHNHOF_P34_CFG.mast.dayIntensity;
  const ticketIntensity = night ? BAHNHOF_P34_CFG.ticketMachine.displayNightIntensity : BAHNHOF_P34_CFG.ticketMachine.displayDayIntensity;
  const hRaw = Number(hour);
  const hNorm = Number.isFinite(hRaw) ? ((hRaw % 24) + 24) % 24 : 12;
  const hourAngle = ((hNorm % 12) / 12) * Math.PI * 2;
  const minuteAngle = (hNorm % 1) * Math.PI * 2;
  let signFaces = 0;
  let departureFaces = 0;
  let clockFaces = 0;
  let mastLamps = 0;
  let ticketDisplays = 0;
  let clockHands = 0;
  const apply = (o) => {
    if (!o || !o.userData) return;
    if (o.material && ('emissiveIntensity' in o.material)) {
      if (o.userData.isBahnhofP34Sign) { o.material.emissiveIntensity = signIntensity; signFaces++; }
      if (o.userData.isBahnhofP34Departure) { o.material.emissiveIntensity = departureIntensity; departureFaces++; }
      if (o.userData.isBahnhofP34ClockFace) { o.material.emissiveIntensity = clockIntensity; clockFaces++; }
      if (o.userData.isBahnhofP34MastLamp) { o.material.emissiveIntensity = mastIntensity; mastLamps++; }
      if (o.userData.isBahnhofP34TicketDisplay) { o.material.emissiveIntensity = ticketIntensity; ticketDisplays++; }
    }
    const mirror = o.userData.face === 'west' ? -1 : 1;
    if (o.userData.isBahnhofP34ClockHourHand) { o.rotation.x = mirror * hourAngle; clockHands++; }
    if (o.userData.isBahnhofP34ClockMinuteHand) { o.rotation.x = mirror * minuteAngle; clockHands++; }
  };
  if (Array.isArray(p34)) {
    for (const s of p34) if (s && typeof s.traverse === 'function') s.traverse(apply);
  } else if (p34 && typeof p34.traverse === 'function') {
    p34.traverse(apply);
  }
  return {
    signFaces, departureFaces, clockFaces, mastLamps, ticketDisplays, clockHands,
    signIntensity, departureIntensity, clockIntensity, mastIntensity, ticketIntensity,
    hourAngle, minuteAngle
  };
}


/* ---- Grafik-Detail Pfeiler 35 (Web, echte 1:1-Proportionen):
   2 deutsche B68-/B218-Ueberkopf-Schilderbruecken mit 5,80 m
   Durchfahrtshoehe, 1 Dorf-Ententeich mit Holz-Aussichtssteg und
   2 leuchtende Orts-Infopylone als EINE Gruppe
   `hesepe-gantry-pond-p35` (userData.isDynamicEffect = true, 0 neue
   PointLights, statisches Welt-Mesh-Budget unveraendert
   353 / 27 / 3985). Alle Teile stehen exakt auf heightAt(x, z)
   (Standard: groundHeightAt).
   Standorte (0 Ueberlappungen zu Bestand und Pfeilern 19-30):
   B68-Portal bei (180, 280), 216 m suedlich der bestehenden
   B68-Schilderbruecke (HESEPE_GANTRY, z = 64), 140 m suedlich der
   B218-Bruecke und 106 m suedlich des suedlichen Brueckenrampen-Endes
   (z = 174); Pfeiler bei x = 168 / 192 (12,0 m abseits der
   B68-Mitte x = 180, Fahrbahnrand bei 7,5 m), ca. 140 m abseits der
   naechsten Haeuser und 40 m abseits der naechsten Baeume.
   B218-Portal bei (520, 140), 60 m oestlich des Stichkanals (x = 460)
   und 340 m oestlich der B68; Pfeiler bei z = 128 / 152 (12,0 m
   abseits der B218-Mitte z = 140, Fahrbahnrand bei 6,5 m), ca. 130 m
   abseits der naechsten Haeuser und 95 m abseits der naechsten
   Baeume, >= 46 m abseits aller Pfeiler-19-30-Punkte.
   Ententeich bei (-138, 300) auf freier Gruenflaeche: 160 m abseits
   der B218-Mitte, >= 140 m abseits der naechsten Haeuser, >= 20 m
   abseits der naechsten Baeume, >= 40 m abseits aller
   Pfeiler-19-30-Punkte; der westliche Feldrand liegt 12,9 m westlich
   des Teichzentrums, die grosse Wasserellipse ragt nur 8,5 m nach
   Westen. Infopylon LAB BRAMSCHE bei (21, 12): 20 m abseits der
   Hauptstrasse (z = 32), 6,0 m vom Pavillon (21, 18) aus Pfeiler 29,
   >= 10 m abseits der Dorfhaeuser an der Hauptstrasse. Infopylon HESEPE ZENTRUM
   bei (249, 24): 8,0 m abseits der Bahnhofstrasse (z = 32),
   >= 10 m abseits der naechsten Haeuser (280er-Bestand) und
   >= 17 m abseits der Kirche (250, 58). ---- */
export const GANTRY_POND_P35_CFG = {
  reference: { playerH: 1.75, bulliH: 2.15, truckMinClearanceM: 5.4 },
  gantry: {
    legOffsetM: 12, spanM: 24, pillarH: 7.25, pillarTopY: 7.25,
    beamBottomY: 5.8, beamTopY: 6.35, beamH: 0.55, clearanceM: 5.8,
    panelW: 7.2, panelH: 1.15, panelCenterY: 6.55,
    panelBottomY: 5.975, panelTopY: 7.125,
    panelColor: '#f8cd24', panelColorHex: 0xf8cd24, frameColor: 0x1c1e20,
    steelColor: 0x5f6a74, steelDarkColor: 0x33383e, concreteColor: 0x9a9484,
    stripH: 0.09, stripDayIntensity: 0.25, stripNightIntensity: 2.0,
    panelDayIntensity: 0.35, panelNightIntensity: 1.3,
    chordSize: 0.26, trussHalf: 0.45
  },
  pond: {
    waterRx: 8.5, waterRz: 6.5, shoreRx: 9.7, shoreRz: 7.7,
    waterY: 0.055, shoreY: 0.03,
    waterColor: 0x3d6b6e, waterEmissive: 0x2e5a63,
    waterDayIntensity: 0.18, waterNightIntensity: 0.32, waterShimmerAmp: 0.08,
    pierDeckTopY: 0.55, pierDeckW: 2.2, pierPlankCount: 8, pierPlankStep: 0.95,
    pierX: -2, pierFromZ: 9.2, pierToZ: 1.7,
    woodColor: 0x8a6a3d, woodDarkColor: 0x6b4f2a,
    stoneColor: 0x8d8d84, sandColor: 0xcbb894, benchSeatY: 0.46
  },
  pylon: {
    totalH: 3.2, housingW: 1.7, housingBottomY: 1.95, housingTopY: 3.1,
    capTopY: 3.2, shaftW: 0.52, shaftD: 0.34,
    baseW: 1.05, baseD: 0.62, baseH: 0.3,
    vitrineW: 1.38, vitrineH: 0.83,
    vitrineDayIntensity: 0.35, vitrineNightIntensity: 2.2,
    steelColor: 0x2e3236, stripeColor: 0xf2c200,
    concreteColor: 0x9a9484, frameColor: 0x1c1e20
  }
};
export const GANTRY_POND_P35_LAYOUT = {
  gantries: [
    {
      id: 'b68-suedportal', label: 'B68-Ueberkopf-Schilderbruecke Suedportal',
      road: 'B68', x: 180, z: 280, ry: Math.PI, legOffsetM: 12, spanM: 24,
      pillars: [
        { id: 'west', localX: 12, x: 168, z: 280, footprintR: 1.05 },
        { id: 'ost', localX: -12, x: 192, z: 280, footprintR: 1.05 }
      ],
      panels: [
        { id: 'osnabrueck', text: 'B68 OSNABRÜCK', localX: -6.1 },
        { id: 'bramsche', text: 'B68 BRAMSCHE', localX: 6.1 }
      ]
    },
    {
      id: 'b218-ostportal', label: 'B218-Ueberkopf-Schilderbruecke Ostportal',
      road: 'B218', x: 520, z: 140, ry: -Math.PI / 2, legOffsetM: 12, spanM: 24,
      pillars: [
        { id: 'nord', localX: -12, x: 520, z: 128, footprintR: 1.05 },
        { id: 'sued', localX: 12, x: 520, z: 152, footprintR: 1.05 }
      ],
      panels: [
        { id: 'fuerstenau', text: 'B218 FÜRSTENAU', localX: -6.1 },
        { id: 'anschluss', text: 'B68 ANSCHLUSS', localX: 6.1 }
      ]
    }
  ],
  pond: {
    id: 'dorf-ententeich', label: 'Dorf-Ententeich mit Aussichtssteg',
    x: -138, z: 300, ry: 0, footprintR: 12,
    boulders: [
      { id: 'nordwest', dx: -7.4, dz: -4.6, s: 0.85, ry: 0.4 },
      { id: 'nord', dx: -1.8, dz: -6.2, s: 0.65, ry: 1.2 },
      { id: 'nordost', dx: 4.2, dz: -5.6, s: 0.95, ry: 2.1 },
      { id: 'ost', dx: 8.3, dz: -1.4, s: 0.7, ry: 0.9 },
      { id: 'suedost', dx: 6.8, dz: 4.8, s: 0.8, ry: 1.7 },
      { id: 'suedwest', dx: -6.6, dz: 5.0, s: 0.75, ry: 2.8 },
      { id: 'west', dx: -9.0, dz: 0.6, s: 0.6, ry: 0.2 }
    ],
    bench: { id: 'uferbank', label: 'Uferbank Ententeich', dx: 5.2, dz: 9.6, x: -132.8, z: 309.6, ry: Math.PI, footprintR: 1.3 },
    ducks: [
      { id: 'ente-1', dx: -4, dz: -2, ry: 0.7, phase: 0, tone: 'weiss' },
      { id: 'ente-2', dx: 2.5, dz: -3.5, ry: -0.8, phase: 2.1, tone: 'braun' },
      { id: 'ente-3', dx: 0.5, dz: 1.5, ry: 2.4, phase: 4.2, tone: 'weiss' }
    ]
  },
  pylons: [
    {
      id: 'zentrum', label: 'Orts-Infopylon HESEPE ZENTRUM', text: 'HESEPE ZENTRUM',
      titleLines: ['HESEPE', 'ZENTRUM'], sub: 'BUS · KIRCHE · BAHNHOF',
      x: 249, z: 24, ry: 0, footprintR: 0.95, obstacleR: 0.65
    },
    {
      id: 'lab', label: 'Bus-Infopylon LAB BRAMSCHE', text: 'LAB BRAMSCHE',
      titleLines: ['LAB', 'BRAMSCHE'], sub: 'BUS · B68 · IM REHHAGEN',
      x: 21, z: 12, ry: 0, footprintR: 0.95, obstacleR: 0.65
    }
  ]
};
export function gantryPondStripIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? GANTRY_POND_P35_CFG.gantry.stripNightIntensity
    : GANTRY_POND_P35_CFG.gantry.stripDayIntensity;
}
export function gantryPondPanelIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? GANTRY_POND_P35_CFG.gantry.panelNightIntensity
    : GANTRY_POND_P35_CFG.gantry.panelDayIntensity;
}
export function gantryPondVitrineIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? GANTRY_POND_P35_CFG.pylon.vitrineNightIntensity
    : GANTRY_POND_P35_CFG.pylon.vitrineDayIntensity;
}
export function gantryPondWaterIntensityAt(hour, elapsed) {
  const C = GANTRY_POND_P35_CFG.pond;
  const base = ruralLightOnAt(hour) ? C.waterNightIntensity : C.waterDayIntensity;
  const t = Number(elapsed);
  const wave = Number.isFinite(t) ? Math.sin(t * 1.3) * C.waterShimmerAmp : 0;
  return Math.max(0.02, base + wave);
}
/* Alle Teile als EINE Gruppe `hesepe-gantry-pond-p35`
   (userData.isDynamicEffect = true, 0 neue PointLights): die 2
   Schilderbruecken mit Fachwerk-Pfeilern, Quertraeger (Unterkante
   5,80 m, Oberkante 6,35 m) und gelben Richtungstafeln, der
   Ententeich mit Steg, Findlingen, Bank und 3 Enten sowie die 2
   Infopylone (3,20 m). Jede Untergruppe steht exakt auf
   heightAt(x, z) (Standard: groundHeightAt); Leuchtstreifen,
   Tafeln, Vitrinen und Teichwasser werden von
   updateGantryPondP35 nur ueber emissiveIntensity und die
   Enten ueber eine sanfte Bob-Bewegung gesteuert. */
export function createGantryPondP35(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = GANTRY_POND_P35_CFG;
  const L = GANTRY_POND_P35_LAYOUT;
  const G = C.gantry;
  const root = new THREE.Group();
  root.name = 'hesepe-gantry-pond-p35';
  root.userData.isDynamicEffect = true;
  const steelMat = stdMat(G.steelColor, 0.45, 0.65);
  const steelDarkMat = stdMat(G.steelDarkColor, 0.5, 0.5);
  const concreteMat = stdMat(G.concreteColor, 0.95, 0);
  const frameMat = stdMat(G.frameColor, 0.55, 0.3);
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const beamBetween = (parent, ax, ay, az, bx, by, bz, thick, mat, name) => {
    const a = new THREE.Vector3(ax, ay, az);
    const b = new THREE.Vector3(bx, by, bz);
    const len = a.distanceTo(b);
    const m = new THREE.Mesh(new THREE.BoxGeometry(thick, len, thick), mat);
    m.position.copy(a).add(b).multiplyScalar(0.5);
    m.quaternion.setFromUnitVectors(
      new THREE.Vector3(0, 1, 0), b.clone().sub(a).normalize());
    m.castShadow = true;
    if (name) m.name = name;
    parent.add(m);
    return m;
  };
  const panelMaterial = (text) => {
    if (typeof document !== 'undefined' && document.createElement) {
      const cv = document.createElement('canvas');
      cv.width = 1024;
      cv.height = 164;
      const c2 = cv.getContext('2d');
      c2.fillStyle = G.panelColor;
      c2.fillRect(0, 0, 1024, 164);
      c2.strokeStyle = '#111111';
      c2.lineWidth = 16;
      c2.strokeRect(10, 10, 1004, 144);
      c2.fillStyle = '#111111';
      c2.textAlign = 'center';
      c2.textBaseline = 'middle';
      let size = 92;
      c2.font = `900 ${size}px "Red Hat Display", Arial, sans-serif`;
      while (size > 30 && c2.measureText(text).width > 920) {
        size -= 4;
        c2.font = `900 ${size}px "Red Hat Display", Arial, sans-serif`;
      }
      c2.fillText(text, 512, 86, 920);
      const tex = new THREE.CanvasTexture(cv);
      tex.colorSpace = THREE.SRGBColorSpace;
      tex.anisotropy = 8;
      return new THREE.MeshStandardMaterial({
        map: tex, emissive: 0xffffff, emissiveMap: tex,
        emissiveIntensity: G.panelDayIntensity, roughness: 0.45, metalness: 0,
        side: THREE.DoubleSide
      });
    }
    return new THREE.MeshStandardMaterial({
      color: G.panelColorHex, emissive: G.panelColorHex,
      emissiveIntensity: G.panelDayIntensity, roughness: 0.45, metalness: 0,
      side: THREE.DoubleSide
    });
  };
  const stripMat = new THREE.MeshStandardMaterial({
    color: G.panelColorHex, emissive: G.panelColorHex,
    emissiveIntensity: G.stripDayIntensity, roughness: 0.4, metalness: 0
  });
  /* ----- 2 Ueberkopf-Schilderbruecken (Fachwerk, 5,80 m lichte Hoehe) ----- */
  const pillarGroundY = [];
  const gantryGroundY = [];
  for (const def of L.gantries) {
    const centreGy = hAt(def.x, def.z);
    gantryGroundY.push(centreGy);
    const g = new THREE.Group();
    g.name = `gantry-p35-${def.id}`;
    g.position.set(def.x, centreGy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isGantryPondP35Part: true, kind: 'schilderbruecke', id: def.id, label: def.label,
      road: def.road, x: def.x, z: def.z, ry: def.ry || 0, groundY: centreGy,
      spanM: G.spanM, legOffsetM: G.legOffsetM, clearanceM: G.clearanceM,
      beamBottomY: G.beamBottomY, beamTopY: G.beamTopY, pillarH: G.pillarH
    };
    root.add(g);
    for (const pDef of def.pillars) {
      const pGy = hAt(pDef.x, pDef.z);
      pillarGroundY.push(pGy);
      const pg = new THREE.Group();
      pg.name = `gantry-p35-${def.id}-pfeiler-${pDef.id}`;
      pg.position.set(pDef.localX, pGy - centreGy, 0);
      pg.userData = {
        isGantryPondP35Part: true, kind: 'fachwerkPfeiler', id: pDef.id,
        gantryId: def.id, x: pDef.x, z: pDef.z, groundY: pGy,
        heightM: G.pillarH, footprintR: pDef.footprintR
      };
      g.add(pg);
      part(pg, 1.5, 0.3, 1.5, concreteMat, 0, 0.15, 0)
        .name = `gantry-p35-${def.id}-pfeiler-${pDef.id}-sockel`;
      const hh = G.trussHalf;
      const chH = G.pillarH - 0.3;
      for (const cx of [-hh, hh]) {
        for (const cz of [-hh, hh]) {
          part(pg, G.chordSize, chH, G.chordSize, steelMat,
            cx, 0.3 + chH / 2, cz).name = `gantry-p35-${def.id}-pfeiler-${pDef.id}-gurt`;
        }
      }
      const ringYs = [0.9, 2.35, 3.8, 5.25, 6.9];
      for (const ry2 of ringYs) {
        part(pg, 2 * hh + G.chordSize, 0.18, 0.18, steelDarkMat, 0, ry2, -hh);
        part(pg, 2 * hh + G.chordSize, 0.18, 0.18, steelDarkMat, 0, ry2, hh);
        part(pg, 0.18, 0.18, 2 * hh + G.chordSize, steelDarkMat, -hh, ry2, 0);
        part(pg, 0.18, 0.18, 2 * hh + G.chordSize, steelDarkMat, hh, ry2, 0);
      }
      const levels = [0.3, 1.75, 3.2, 4.65, 6.1, G.pillarH - 0.15];
      for (let i = 0; i < levels.length - 1; i++) {
        const y0 = levels[i];
        const y1 = levels[i + 1];
        const swap = i % 2 === 0;
        beamBetween(pg, swap ? -hh : hh, y0, hh, swap ? hh : -hh, y1, hh, 0.11, steelDarkMat);
        beamBetween(pg, swap ? hh : -hh, y0, -hh, swap ? -hh : hh, y1, -hh, 0.11, steelDarkMat);
        beamBetween(pg, -hh, y0, swap ? hh : -hh, -hh, y1, swap ? -hh : hh, 0.11, steelDarkMat);
        beamBetween(pg, hh, y0, swap ? -hh : hh, hh, y1, swap ? hh : -hh, 0.11, steelDarkMat);
      }
      part(pg, 1.34, 0.18, 1.34, steelDarkMat, 0, G.pillarH - 0.09, 0)
        .name = `gantry-p35-${def.id}-pfeiler-${pDef.id}-kopfplatte`;
    }
    const chordLen = G.spanM + 2.4;
    const chordMidY = (G.beamBottomY + G.beamTopY) / 2;
    const chordH = G.beamH - 0.33;
    const bottomChord = part(g, chordLen, 0.22, 0.55, steelMat, 0, G.beamBottomY + 0.11, 0);
    bottomChord.name = `gantry-p35-${def.id}-querbalken-unten`;
    const topChord = part(g, chordLen, 0.22, 0.55, steelMat, 0, G.beamTopY - 0.11, 0);
    topChord.name = `gantry-p35-${def.id}-querbalken-oben`;
    bottomChord.userData = {
      isGantryPondP35Part: true, kind: 'querbalken', id: def.id,
      bottomY: G.beamBottomY, topY: G.beamBottomY + 0.22
    };
    topChord.userData = {
      isGantryPondP35Part: true, kind: 'querbalken', id: def.id,
      bottomY: G.beamTopY - 0.22, topY: G.beamTopY
    };
    for (let vx = -11; vx <= 11.01; vx += 2.2) {
      part(g, 0.16, chordH, 0.4, steelDarkMat, vx, chordMidY, 0);
    }
    for (let i = 0; i < 10; i++) {
      const x0 = -11 + i * 2.2;
      const x1 = x0 + 2.2;
      beamBetween(g, x0, G.beamBottomY + 0.22, 0.3, x1, G.beamTopY - 0.22, 0.3, 0.1, steelDarkMat);
      beamBetween(g, x0, G.beamTopY - 0.22, -0.3, x1, G.beamBottomY + 0.22, -0.3, 0.1, steelDarkMat);
    }
    for (const panelDef of def.panels) {
      const frame = part(g, G.panelW + 0.24, G.panelH + 0.24, 0.09, frameMat,
        panelDef.localX, G.panelCenterY, 0.33);
      frame.name = `gantry-p35-${def.id}-tafel-${panelDef.id}-rahmen`;
      frame.userData = {
        isGantryPondP35Part: true, kind: 'tafelRahmen', id: panelDef.id,
        bottomY: G.panelCenterY - (G.panelH + 0.24) / 2,
        topY: G.panelCenterY + (G.panelH + 0.24) / 2
      };
      const panel = new THREE.Mesh(
        new THREE.PlaneGeometry(G.panelW, G.panelH), panelMaterial(panelDef.text));
      panel.name = `gantry-p35-${def.id}-tafel-${panelDef.id}`;
      panel.position.set(panelDef.localX, G.panelCenterY, 0.39);
      panel.userData = {
        isGantryPondP35Part: true, isGantryPondPanel: true, kind: 'richtungstafel',
        id: panelDef.id, gantryId: def.id, road: def.road, text: panelDef.text,
        bottomY: G.panelBottomY, topY: G.panelTopY
      };
      g.add(panel);
      for (const sideTag of ['oben', 'unten']) {
        const stripY = sideTag === 'oben' ? G.panelTopY - 0.075 : G.panelBottomY + 0.075;
        const strip = part(g, G.panelW - 0.2, G.stripH, 0.04, stripMat,
          panelDef.localX, stripY, 0.415);
        strip.name = `gantry-p35-${def.id}-leuchtstreifen-${panelDef.id}-${sideTag}`;
        strip.castShadow = false;
        strip.userData = {
          isGantryPondP35Part: true, isGantryPondStrip: true, kind: 'leuchtstreifen',
          id: panelDef.id, gantryId: def.id, side: sideTag
        };
      }
      for (const hx of [-2.8, 2.8]) {
        part(g, 0.12, 0.55, 0.12, steelDarkMat, panelDef.localX + hx, 6.16, 0.26);
      }
    }
  }
  /* ----- Dorf-Ententeich mit Steg, Findlingen, Bank und Enten ----- */
  const P = C.pond;
  const pondDef = L.pond;
  const pondGy = hAt(pondDef.x, pondDef.z);
  const pond = new THREE.Group();
  pond.name = 'ententeich-p35';
  pond.position.set(pondDef.x, pondGy, pondDef.z);
  pond.rotation.y = pondDef.ry || 0;
  pond.userData = {
    isGantryPondP35Part: true, kind: 'ententeich', id: pondDef.id, label: pondDef.label,
    x: pondDef.x, z: pondDef.z, ry: pondDef.ry || 0, groundY: pondGy,
    footprintR: pondDef.footprintR
  };
  root.add(pond);
  const woodMat = stdMat(P.woodColor, 0.85, 0);
  const woodDarkMat = stdMat(P.woodDarkColor, 0.9, 0);
  const stoneMat = stdMat(P.stoneColor, 0.95, 0);
  const sandMat = stdMat(P.sandColor, 0.98, 0);
  const shoreGeo = new THREE.CircleGeometry(1, 36);
  shoreGeo.rotateX(-Math.PI / 2);
  const shore = new THREE.Mesh(shoreGeo, sandMat);
  shore.name = 'ententeich-ufer';
  shore.position.y = P.shoreY;
  shore.scale.set(P.shoreRx, 1, P.shoreRz);
  shore.receiveShadow = true;
  shore.userData = { isGantryPondP35Part: true, kind: 'uferring', id: pondDef.id };
  pond.add(shore);
  const waterMat = new THREE.MeshStandardMaterial({
    color: P.waterColor, emissive: P.waterEmissive,
    emissiveIntensity: P.waterDayIntensity, roughness: 0.18, metalness: 0.15
  });
  const waterGeo = new THREE.CircleGeometry(1, 36);
  waterGeo.rotateX(-Math.PI / 2);
  const water = new THREE.Mesh(waterGeo, waterMat);
  water.name = 'ententeich-wasser';
  water.position.y = P.waterY;
  water.scale.set(P.waterRx, 1, P.waterRz);
  water.receiveShadow = true;
  water.userData = {
    isGantryPondP35Part: true, isGantryPondWater: true, kind: 'teichwasser',
    id: pondDef.id, waterY: P.waterY
  };
  pond.add(water);
  for (const bDef of pondDef.boulders) {
    const rock = new THREE.Mesh(new THREE.SphereGeometry(bDef.s, 10, 8), stoneMat);
    rock.name = `ententeich-findling-${bDef.id}`;
    rock.position.set(bDef.dx, bDef.s * 0.42, bDef.dz);
    rock.scale.set(1.25, 0.72, 1);
    rock.rotation.y = bDef.ry || 0;
    rock.castShadow = true;
    rock.receiveShadow = true;
    rock.userData = {
      isGantryPondP35Part: true, kind: 'findling', id: bDef.id,
      x: pondDef.x + bDef.dx, z: pondDef.z + bDef.dz, groundY: pondGy, sizeM: bDef.s
    };
    pond.add(rock);
  }
  /* Holz-Aussichtssteg: 8 Bohlen vom Suedufer nach Norden ins Wasser */
  const pier = new THREE.Group();
  pier.name = 'ententeich-steg';
  pier.userData = {
    isGantryPondP35Part: true, kind: 'aussichtssteg', id: 'steg',
    deckTopY: P.pierDeckTopY, deckW: P.pierDeckW
  };
  pond.add(pier);
  for (let i = 0; i < P.pierPlankCount; i++) {
    const plankZ = P.pierFromZ - i * P.pierPlankStep - P.pierPlankStep / 2;
    const plank = part(pier, P.pierDeckW, 0.08, 0.52, i % 2 === 0 ? woodMat : woodDarkMat,
      P.pierX, P.pierDeckTopY - 0.04, plankZ);
    plank.name = `ententeich-steg-bohle-${i + 1}`;
    plank.userData = {
      isGantryPondP35Part: true, kind: 'stegbohle', id: `bohle-${i + 1}`,
      x: pondDef.x + P.pierX, z: pondDef.z + plankZ, deckTopY: P.pierDeckTopY
    };
  }
  for (const sx of [-0.85, 0.85]) {
    const stringer = part(pier, 0.18, 0.18, 7.6, woodDarkMat,
      P.pierX + sx, P.pierDeckTopY - 0.17, (P.pierFromZ + P.pierToZ) / 2);
    stringer.name = 'ententeich-steg-laengstraeger';
  }
  for (const postZ of [9.0, 6.8, 4.6, 2.4]) {
    for (const sx of [-0.9, 0.9]) {
      const post = part(pier, 0.16, 0.9, 0.16, woodDarkMat, P.pierX + sx, 0.06, postZ);
      post.name = 'ententeich-steg-pfosten';
      post.userData = {
        isGantryPondP35Part: true, kind: 'stegpfosten', id: 'pfosten',
        x: pondDef.x + P.pierX + sx, z: pondDef.z + postZ, groundY: pondGy
      };
    }
  }
  for (const railZ of [8.8, 5.6, 2.4]) {
    part(pier, 0.1, 0.95, 0.1, woodDarkMat, P.pierX - 1.05, P.pierDeckTopY + 0.475, railZ);
  }
  part(pier, 0.08, 0.08, 6.8, woodMat, P.pierX - 1.05, P.pierDeckTopY + 0.9, 5.6)
    .name = 'ententeich-steg-handlauf';
  part(pier, 0.06, 0.06, 6.8, woodMat, P.pierX - 1.05, P.pierDeckTopY + 0.48, 5.6)
    .name = 'ententeich-steg-mittellauf';
  const benchDef = pondDef.bench;
  const bench = new THREE.Group();
  bench.name = 'ententeich-bank';
  bench.position.set(benchDef.dx, hAt(benchDef.x, benchDef.z) - pondGy, benchDef.dz);
  bench.rotation.y = benchDef.ry || 0;
  bench.userData = {
    isGantryPondP35Part: true, kind: 'uferbank', id: benchDef.id, label: benchDef.label,
    x: benchDef.x, z: benchDef.z, groundY: hAt(benchDef.x, benchDef.z),
    seatY: P.benchSeatY, footprintR: benchDef.footprintR
  };
  pond.add(bench);
  for (const sz of [-0.13, 0.13]) {
    part(bench, 2.0, 0.07, 0.22, woodMat, 0, P.benchSeatY, sz).name = 'ententeich-bank-sitz';
  }
  for (const sx of [-0.85, 0.85]) {
    part(bench, 0.12, P.benchSeatY, 0.55, woodDarkMat, sx, P.benchSeatY / 2, 0);
    part(bench, 0.1, 1.02, 0.1, woodDarkMat, sx, 0.55, -0.26);
  }
  for (const by of [0.82, 1.04]) {
    part(bench, 2.0, 0.16, 0.05, woodMat, 0, by, -0.26).name = 'ententeich-bank-lehne';
  }
  const duckMats = {
    weiss: stdMat(0xf2ead8, 0.85, 0),
    braun: stdMat(0x8a6a4a, 0.9, 0)
  };
  const beakMat = stdMat(0xe08a1e, 0.6, 0);
  for (const dDef of pondDef.ducks) {
    const duck = new THREE.Group();
    duck.name = `ententeich-ente-${dDef.id}`;
    const baseY = P.waterY + 0.14;
    duck.position.set(dDef.dx, baseY, dDef.dz);
    duck.rotation.y = dDef.ry || 0;
    duck.userData = {
      isGantryPondP35Part: true, isGantryPondDuck: true, kind: 'ente', id: dDef.id,
      x: pondDef.x + dDef.dx, z: pondDef.z + dDef.dz, baseY, phase: dDef.phase,
      baseRy: dDef.ry || 0, tone: dDef.tone
    };
    const body = new THREE.Mesh(new THREE.SphereGeometry(0.32, 12, 10), duckMats[dDef.tone]);
    body.name = `ententeich-${dDef.id}-koerper`;
    body.scale.set(1, 0.75, 1.35);
    body.castShadow = true;
    duck.add(body);
    const head = new THREE.Mesh(new THREE.SphereGeometry(0.17, 12, 10), duckMats[dDef.tone]);
    head.name = `ententeich-${dDef.id}-kopf`;
    head.position.set(0, 0.3, 0.36);
    head.castShadow = true;
    duck.add(head);
    const beak = new THREE.Mesh(new THREE.ConeGeometry(0.09, 0.24, 10), beakMat);
    beak.name = `ententeich-${dDef.id}-schnabel`;
    beak.position.set(0, 0.27, 0.58);
    beak.rotation.x = Math.PI / 2;
    duck.add(beak);
    const tail = part(duck, 0.2, 0.08, 0.24, duckMats[dDef.tone], 0, 0.16, -0.42);
    tail.name = `ententeich-${dDef.id}-schwanz`;
    tail.rotation.x = -0.5;
    pond.add(duck);
  }
  /* ----- 2 beleuchtete Orts-/Bus-Infopylone (3,20 m) ----- */
  const PY = C.pylon;
  const pylonGroundY = [];
  const vitrineMaterial = (def) => {
    if (typeof document !== 'undefined' && document.createElement) {
      const cv = document.createElement('canvas');
      cv.width = 512;
      cv.height = 308;
      const c2 = cv.getContext('2d');
      c2.fillStyle = '#fff3cf';
      c2.fillRect(0, 0, 512, 308);
      c2.strokeStyle = '#111111';
      c2.lineWidth = 12;
      c2.strokeRect(10, 10, 492, 288);
      c2.fillStyle = PY.stripeColor;
      c2.fillRect(10, 10, 492, 34);
      c2.fillStyle = '#23272b';
      c2.textAlign = 'center';
      c2.textBaseline = 'middle';
      c2.font = '900 84px "Red Hat Display", Arial, sans-serif';
      c2.fillText(def.titleLines[0], 256, 104);
      c2.fillText(def.titleLines[1], 256, 186);
      c2.font = '700 34px "Red Hat Display", Arial, sans-serif';
      c2.fillText(def.sub, 256, 262, 460);
      const tex = new THREE.CanvasTexture(cv);
      tex.colorSpace = THREE.SRGBColorSpace;
      tex.anisotropy = 4;
      return new THREE.MeshStandardMaterial({
        map: tex, emissive: 0xffffff, emissiveMap: tex,
        emissiveIntensity: PY.vitrineDayIntensity, roughness: 0.4, metalness: 0
      });
    }
    return new THREE.MeshStandardMaterial({
      color: 0xfff3cf, emissive: 0xffdf9e,
      emissiveIntensity: PY.vitrineDayIntensity, roughness: 0.4, metalness: 0
    });
  };
  for (const def of L.pylons) {
    const pGy = hAt(def.x, def.z);
    pylonGroundY.push(pGy);
    const g = new THREE.Group();
    g.name = `infopylon-p35-${def.id}`;
    g.position.set(def.x, pGy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isGantryPondP35Part: true, kind: 'infopylon', id: def.id, label: def.label,
      text: def.text, sub: def.sub, x: def.x, z: def.z, ry: def.ry || 0,
      groundY: pGy, heightM: PY.totalH, footprintR: def.footprintR
    };
    root.add(g);
    const pSteel = stdMat(PY.steelColor, 0.45, 0.6);
    const pConc = stdMat(PY.concreteColor, 0.95, 0);
    const pStripe = stdMat(PY.stripeColor, 0.5, 0.1);
    const pFrame = stdMat(PY.frameColor, 0.55, 0.3);
    part(g, PY.baseW, PY.baseH, PY.baseD, pConc, 0, PY.baseH / 2, 0)
      .name = `infopylon-p35-${def.id}-sockel`;
    const shaftH = PY.housingBottomY - PY.baseH;
    part(g, PY.shaftW, shaftH, PY.shaftD, pSteel, 0, PY.baseH + shaftH / 2, 0)
      .name = `infopylon-p35-${def.id}-schaft`;
    part(g, PY.shaftW, 0.14, 0.03, pStripe, 0, 1.7, PY.shaftD / 2 + 0.015)
      .name = `infopylon-p35-${def.id}-akzentstreifen`;
    const houseH = PY.housingTopY - PY.housingBottomY;
    const houseY = PY.housingBottomY + houseH / 2;
    part(g, PY.housingW, houseH, 0.2, pSteel, 0, houseY, 0)
      .name = `infopylon-p35-${def.id}-gehaeuse`;
    part(g, PY.housingW + 0.08, PY.capTopY - PY.housingTopY, 0.26, pStripe, 0,
      (PY.housingTopY + PY.capTopY) / 2, 0).name = `infopylon-p35-${def.id}-kappe`;
    const vMat = vitrineMaterial(def);
    for (const sideTag of ['vorn', 'hinten']) {
      const fwd = sideTag === 'vorn' ? 1 : -1;
      const frame = part(g, PY.vitrineW + 0.12, PY.vitrineH + 0.12, 0.04, pFrame,
        0, houseY, fwd * 0.12);
      frame.name = `infopylon-p35-${def.id}-vitrinenrahmen-${sideTag}`;
      const vit = new THREE.Mesh(new THREE.PlaneGeometry(PY.vitrineW, PY.vitrineH), vMat);
      vit.name = `infopylon-p35-${def.id}-vitrine-${sideTag}`;
      vit.position.set(0, houseY, fwd * 0.145);
      vit.rotation.y = fwd > 0 ? 0 : Math.PI;
      vit.userData = {
        isGantryPondP35Part: true, isGantryPondVitrine: true, kind: 'vitrine',
        id: def.id, side: sideTag, text: def.text
      };
      g.add(vit);
    }
  }
  root.userData.gantryCount = L.gantries.length;
  root.userData.pillarCount = L.gantries.reduce((n, d) => n + d.pillars.length, 0);
  root.userData.panelCount = L.gantries.reduce((n, d) => n + d.panels.length, 0);
  root.userData.stripCount = root.userData.panelCount * 2;
  root.userData.pondCount = 1;
  root.userData.boulderCount = pondDef.boulders.length;
  root.userData.plankCount = P.pierPlankCount;
  root.userData.duckCount = pondDef.ducks.length;
  root.userData.pylonCount = L.pylons.length;
  root.userData.clearanceM = G.clearanceM;
  root.userData.beamBottomY = G.beamBottomY;
  root.userData.beamTopY = G.beamTopY;
  root.userData.pillarH = G.pillarH;
  root.userData.pylonH = PY.totalH;
  root.userData.gantryGroundY = gantryGroundY;
  root.userData.pillarGroundY = pillarGroundY;
  root.userData.pondGroundY = pondGy;
  root.userData.benchGroundY = hAt(benchDef.x, benchDef.z);
  root.userData.pylonGroundY = pylonGroundY;
  root.userData.stripMaterials = [stripMat];
  root.userData.waterMaterials = [waterMat];
  root.traverse((o) => { if (o.userData) o.userData.isDynamicEffect = true; });
  return root;
}
/* Schaltet die gelben Leuchtstreifen (tags 0,25, abends/nachts
   2,0), die gelben Richtungstafeln (tags 0,35, abends/nachts 1,3)
   und die Infopylon-Vitrinen (tags 0,35, abends/nachts 2,2) eines
   P35-Baums (Gruppe, Array oder Teilbaum) ueber reines emissive um
   - 0 neue PointLights. Das Teichwasser schimmert sanft
   (Tag-Basis 0,18, Nacht-Basis 0,32, Amplitude 0,08 ueber elapsed)
   und die 3 Enten wippen leicht. Alle Eingaben sind NaN-sicher:
   ohne Stunde gilt Tag, ohne elapsed ruht das Schimmern. */
export function updateGantryPondP35(p35, hour, elapsed) {
  const stripIntensity = gantryPondStripIntensityAt(hour);
  const panelIntensity = gantryPondPanelIntensityAt(hour);
  const vitrineIntensity = gantryPondVitrineIntensityAt(hour);
  const waterIntensity = gantryPondWaterIntensityAt(hour, elapsed);
  const tNum = Number(elapsed);
  const t = Number.isFinite(tNum) ? tNum : 0;
  let strips = 0;
  let panels = 0;
  let vitrines = 0;
  let water = 0;
  let ducks = 0;
  const apply = (o) => {
    if (!o || !o.userData) return;
    if (o.userData.isGantryPondDuck) {
      const phase = Number(o.userData.phase) || 0;
      const baseY = Number(o.userData.baseY);
      const baseRy = Number(o.userData.baseRy) || 0;
      if (Number.isFinite(baseY)) {
        o.position.y = baseY + Math.sin(t * 0.9 + phase) * 0.03;
      }
      o.rotation.y = baseRy + Math.sin(t * 0.11 + phase) * 0.2;
      ducks++;
      return;
    }
    if (!o.material || !('emissiveIntensity' in o.material)) return;
    if (o.userData.isGantryPondStrip) {
      o.material.emissiveIntensity = stripIntensity;
      strips++;
    } else if (o.userData.isGantryPondPanel) {
      o.material.emissiveIntensity = panelIntensity;
      panels++;
    } else if (o.userData.isGantryPondVitrine) {
      o.material.emissiveIntensity = vitrineIntensity;
      vitrines++;
    } else if (o.userData.isGantryPondWater) {
      o.material.emissiveIntensity = waterIntensity;
      water++;
    }
  };
  if (Array.isArray(p35)) {
    for (const s of p35) if (s && typeof s.traverse === 'function') s.traverse(apply);
    else if (s && typeof s === 'object') apply(s);
  } else if (p35 && typeof p35.traverse === 'function') {
    p35.traverse(apply);
  } else if (p35 && typeof p35 === 'object') {
    apply(p35);
  }
  return { strips, panels, vitrines, water, ducks, stripIntensity, panelIntensity, vitrineIntensity, waterIntensity };
}
/* ---- Lebendiger Dorfkern Hesepe (Pfeiler 36, Web, echte 1:1-
   Proportionen zum 1,75-m-Spieler): (1) leuchtendes deutsches
   Apotheken-Kreuz auf einem Ausleger-Mast (Tafel 3,40..4,30 m, also
   >= 3,20 m Kopffreiheit) mit rotem Notdienst-Kaestchen am Mast;
   (2) Dorf-Cafe-Terrasse auf dem freien suedlichen Vorplatz
   gegenueber vom Markt an der Hauptstrasse (z = 32): 2 grosse
   Sonnenschirme (Terrakotta West, Creme Ost; Oberkante 2,85 m,
   Schirmunterkante 2,35 m Kopffreiheit), 3 runde Holz-Bistrotische
   (Tischhoehe 0,78 m) und 6 Hocker; (3) ueberdachter Dorf-
   Infokiosk (2,85 m) mit Satteldach, 2 Holzpfosten, beleuchtetem
   Schaukasten (y = 1,15..2,10 m) und Steinsockel; (4) 4 deutsche
   Strassennamenschilder mit 3,10 m Pfosten (HAUPTSTRASSE am
   Dorfkern, BAHNHOFSTRASSE ostwaerts, IM REHHAGEN an der
   Nordstrasse, KIRCHWEG am Kirchplatz) plus 2 gestufte
   Blumen-Pyramiden am Vorplatz. Alles als EINE Gruppe
   `hesepe-village-core-p36` (userData.isDynamicEffect = true,
   0 neue PointLights, statisches Welt-Budget unveraendert
   353 / 27 / 3985). Kreuz, Notdienst-Kaestchen und Schaukasten-
   Vitrine leuchten rein ueber emissiveIntensity (tags dezent,
   abends/nachts bei hour >= 19 || hour < 6 kraeftig) und folgen
   in updateVillageCoreP36 der Stunde. Alle Teile stehen exakt
   auf heightAt (Standard: groundHeightAt) und bleiben frei von
   Fahrbahnen (Hauptstrasse z = 32, LAB-Zufahrt x = 0, Wohn-
   strassen), Tueren der Dorfgeschaefte, Bushaltestellen
   (HESEPE LAB 10 / 21), der Bulli-Parkzone (4,5 / 13,5, r = 4,2),
   dem Pfoertnerhaus, Leuchtpylon, Pavillon (21 / 18), Baum an
   (24 / 18,5) sowie allen Bestands-Pfeilern 19 bis 30. ---- */
export const VILLAGE_CORE_P36_CFG = {
  pharmacy: {
    postH: 4.45, postR: 0.07, baseR: 0.28,
    crossW: 0.95, crossH: 0.9, crossBottomY: 3.4, crossTopY: 4.3,
    bracketLen: 1.1, bracketY: 4.36,
    postColor: 0x1f4630, panelColor: 0xf4f1e6, bracketColor: 0x2e3236,
    crossGreen: 0x17b978, crossDayIntensity: 0.35, crossNightIntensity: 2.4,
    notdienstColor: 0xc23b2a, notdienstDayIntensity: 0.25, notdienstNightIntensity: 2.0,
    minClearanceM: 3.2
  },
  cafe: {
    umbrellaH: 2.85, canopyUnderY: 2.35, canopyR: 1.55, canopyH: 0.5,
    umbrellaTerracotta: 0xb85a38, umbrellaCream: 0xf0e6cc, poleColor: 0x6b4f2a,
    tableTopY: 0.78, tableR: 0.42, tableWood: 0x8a6a3d,
    stoolSeatY: 0.46, stoolR: 0.2, stoolWood: 0x7a5a34, steelColor: 0x3a4046,
    minUmbrellaClearM: 2.35
  },
  kiosk: {
    totalH: 2.85, w: 2.4, d: 0.9, plinthH: 0.28, plinthW: 2.7, plinthD: 1.2,
    postSize: 0.14, roofTopY: 2.45, woodColor: 0x8a6a3d, darkWoodColor: 0x5f4630,
    roofColor: 0x7a3a2c, stoneColor: 0x9a9484, frameColor: 0x2e3236,
    caseY0: 1.15, caseY1: 2.1, caseW: 1.9, caseGlassColor: 0xffc46b,
    caseDayIntensity: 0.25, caseNightIntensity: 1.9
  },
  streetSign: {
    postH: 3.1, panelW: 2.3, panelH: 0.52, panelY: 2.75, postColor: 0x3a4046
  },
  pyramid: {
    tiers: 3, baseW: 1.5, tierStepW: 0.4, tierH: 0.42, woodColor: 0x6b4f2a,
    soilColor: 0x3d2c1c, leafColor: 0x3f6b2e,
    flowerColors: [0xe0342b, 0xffd23f, 0xff7a1a, 0xf3e9cf]
  },
  bulliPark: { x: 4.5, z: 13.5, r: 4.2 }
};
export const VILLAGE_CORE_P36_LAYOUT = {
  pharmacy: {
    id: 'apotheken-kreuz', label: 'Leuchtendes Apotheken-Kreuz Hesepe',
    x: 19.2, z: 21.2, ry: 0, footprintR: 0.5, obstacleR: 0.55
  },
  // West-Tisch + Hocker um 1,20 m nach Ost versetzt (x 23 -> 24,2): sonst trifft die
  // Schirmkante (r 1,55 m, y 2,35..2,85 m) die Ecke des P35-LAB-Infopylons (21/12).
  cafeTables: [
    { id: 'west', label: 'Dorf-Cafe Bistrotisch West', x: 24.2, z: 13, ry: 0.3, footprintR: 0.55, umbrella: 'terracotta' },
    { id: 'ost', label: 'Dorf-Cafe Bistrotisch Ost', x: 28.5, z: 13, ry: -0.2, footprintR: 0.55, umbrella: 'creme' },
    { id: 'sued', label: 'Dorf-Cafe Bistrotisch Sued', x: 25.8, z: 9.6, ry: 0.15, footprintR: 0.55, umbrella: null }
  ],
  cafeStools: [
    { id: 'west-1', label: 'Dorf-Cafe Hocker West 1', x: 23.3, z: 13.35, ry: 0.4, tableId: 'west', footprintR: 0.25 },
    { id: 'west-2', label: 'Dorf-Cafe Hocker West 2', x: 25.1, z: 12.65, ry: -0.3, tableId: 'west', footprintR: 0.25 },
    { id: 'ost-1', label: 'Dorf-Cafe Hocker Ost 1', x: 27.6, z: 13.35, ry: 0.2, tableId: 'ost', footprintR: 0.25 },
    { id: 'ost-2', label: 'Dorf-Cafe Hocker Ost 2', x: 29.4, z: 12.65, ry: -0.5, tableId: 'ost', footprintR: 0.25 },
    { id: 'sued-1', label: 'Dorf-Cafe Hocker Sued 1', x: 24.9, z: 10, ry: 0.1, tableId: 'sued', footprintR: 0.25 },
    { id: 'sued-2', label: 'Dorf-Cafe Hocker Sued 2', x: 26.7, z: 9.25, ry: -0.2, tableId: 'sued', footprintR: 0.25 }
  ],
  kiosk: {
    id: 'dorf-infokiosk', label: 'Dorf-Infokiosk Hesepe',
    x: 29.5, z: 18, ry: 0, footprintR: 1.45, obstacleR: 1.6
  },
  streetSigns: [
    { id: 'hauptstrasse', label: 'Strassenschild Hauptstrasse', text: 'HAUPTSTRASSE', x: 13.5, z: 26.8, ry: 0, footprintR: 0.45 },
    { id: 'bahnhofstrasse', label: 'Strassenschild Bahnhofstrasse', text: 'BAHNHOFSTRASSE', x: 70, z: 38.5, ry: Math.PI, footprintR: 0.45 },
    { id: 'im-rehhagen', label: 'Strassenschild Im Rehhagen', text: 'IM REHHAGEN', x: 28, z: -58, ry: Math.PI, footprintR: 0.45 },
    { id: 'kirchweg', label: 'Strassenschild Kirchweg', text: 'KIRCHWEG', x: 30, z: 44.2, ry: Math.PI, footprintR: 0.45 }
  ],
  flowerPyramids: [
    { id: 'vorplatz-west', label: 'Blumenpyramide Vorplatz West', x: 20, z: 8.5, ry: 0.2, footprintR: 1.15 },
    { id: 'vorplatz-ost', label: 'Blumenpyramide Vorplatz Ost', x: 32, z: 16.5, ry: -0.15, footprintR: 1.15 }
  ]
};
export function villageCoreCrossIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? VILLAGE_CORE_P36_CFG.pharmacy.crossNightIntensity
    : VILLAGE_CORE_P36_CFG.pharmacy.crossDayIntensity;
}
export function villageCoreNotdienstIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? VILLAGE_CORE_P36_CFG.pharmacy.notdienstNightIntensity
    : VILLAGE_CORE_P36_CFG.pharmacy.notdienstDayIntensity;
}
export function villageCoreKioskGlassIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? VILLAGE_CORE_P36_CFG.kiosk.caseNightIntensity
    : VILLAGE_CORE_P36_CFG.kiosk.caseDayIntensity;
}
/* Alle Teile als EINE Gruppe `hesepe-village-core-p36`
   (userData.isDynamicEffect = true, 0 neue PointLights) mit genau
   4 Untergruppen (Apotheke, Cafe-Terrasse, Infokiosk,
   Strassenschilder und Blumenpyramiden). Jede Untergruppe steht
   exakt auf heightAt(x, z) (Standard: groundHeightAt) und traegt
   kind/id/label/x/z/ry/groundY/footprintR in ihren userData; die
   leuchtenden Teile (Apothekenkreuz, Notdienst-Kaestchen,
   Schaukasten-Vitrine) werden von updateVillageCoreP36 ueber
   emissiveIntensity geschaltet. */
export function createVillageCoreP36(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = VILLAGE_CORE_P36_CFG;
  const L = VILLAGE_CORE_P36_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-village-core-p36';
  root.userData.isDynamicEffect = true;
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 14) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    m.receiveShadow = true;
    parent.add(m);
    return m;
  };
  const sub = (parent, name, userData) => {
    const g = new THREE.Group();
    g.name = name;
    g.userData = { isDynamicEffect: true, isVillageCoreP36: true, ...userData };
    parent.add(g);
    return g;
  };
  /* ----- (1) Apotheken-Kreuz & Ausleger mit Notdienst-Kaestchen ----- */
  const P = C.pharmacy;
  const phGy = hAt(L.pharmacy.x, L.pharmacy.z);
  const pharmacy = sub(root, 'village-core-p36-apotheke', {
    kind: 'apotheke', id: L.pharmacy.id, label: L.pharmacy.label,
    x: L.pharmacy.x, z: L.pharmacy.z, ry: L.pharmacy.ry, groundY: phGy,
    footprintR: L.pharmacy.footprintR, obstacleR: L.pharmacy.obstacleR,
    crossBottomY: phGy + P.crossBottomY, crossTopY: phGy + P.crossTopY,
    crossCenterY: phGy + (P.crossBottomY + P.crossTopY) / 2
  });
  pharmacy.position.set(L.pharmacy.x, phGy, L.pharmacy.z);
  pharmacy.rotation.y = L.pharmacy.ry;
  const phPostMat = stdMat(P.postColor, 0.45, 0.55);
  const phSteelMat = stdMat(P.bracketColor, 0.45, 0.6);
  const phBase = cyl(pharmacy, P.baseR - 0.06, P.baseR, 0.18,
    stdMat(0x9a9484, 0.95, 0), 0, 0.09, 0, 14);
  phBase.name = 'village-core-p36-apotheke-sockel';
  const phPost = cyl(pharmacy, P.postR - 0.015, P.postR + 0.015, P.postH, phPostMat, 0, P.postH / 2, 0, 12);
  phPost.name = 'village-core-p36-apotheke-mast';
  const phArm = part(pharmacy, 0.08, 0.08, P.bracketLen, phSteelMat, 0, P.bracketY, P.bracketLen / 2);
  phArm.name = 'village-core-p36-apotheke-ausleger';
  const phBrace = part(pharmacy, 0.05, 1.05, 0.05, phSteelMat, 0, P.bracketY - 0.42, 0.42);
  phBrace.name = 'village-core-p36-apotheke-strebe';
  phBrace.rotation.x = 0.72;
  const crossCenterY = (P.crossBottomY + P.crossTopY) / 2;
  const crossPanelZ = P.bracketLen - 0.08;
  for (const sx of [-0.32, 0.32]) {
    const strap = part(pharmacy, 0.05, 0.14, 0.05, phSteelMat, sx, P.crossTopY + 0.05, crossPanelZ);
    strap.name = 'village-core-p36-apotheke-haengeband';
  }
  const phBacking = part(pharmacy, P.crossW + 0.08, P.crossH + 0.08, 0.07, phSteelMat, 0, crossCenterY, crossPanelZ - 0.045);
  phBacking.name = 'village-core-p36-apotheke-rueckplatte';
  const crossMat = new THREE.MeshStandardMaterial({
    color: P.panelColor, emissive: new THREE.Color(P.crossGreen),
    emissiveIntensity: P.crossDayIntensity, roughness: 0.5, metalness: 0.05
  });
  const crossPanel = part(pharmacy, P.crossW, P.crossH, 0.1, crossMat, 0, crossCenterY, crossPanelZ);
  crossPanel.name = 'village-core-p36-apotheke-kreuztafel';
  crossPanel.castShadow = false;
  crossPanel.userData = { isVillageCorePharmacyCross: true, kind: 'apothekenKreuz', id: L.pharmacy.id };
  const crossBarMat = stdMat(P.panelColor, 0.5, 0.05);
  const crossV = part(pharmacy, 0.28, 0.62, 0.04, crossBarMat, 0, crossCenterY, crossPanelZ + 0.07);
  crossV.name = 'village-core-p36-apotheke-kreuzbalken-hoch';
  crossV.castShadow = false;
  const crossHBar = part(pharmacy, 0.62, 0.28, 0.04, crossBarMat, 0, crossCenterY, crossPanelZ + 0.07);
  crossHBar.name = 'village-core-p36-apotheke-kreuzbalken-quer';
  crossHBar.castShadow = false;
  const notdienstMat = new THREE.MeshStandardMaterial({
    color: P.notdienstColor, emissive: new THREE.Color(P.notdienstColor),
    emissiveIntensity: P.notdienstDayIntensity, roughness: 0.55, metalness: 0.05
  });
  const notdienstBox = part(pharmacy, 0.58, 0.42, 0.16, notdienstMat, 0, 1.35, 0.17);
  notdienstBox.name = 'village-core-p36-apotheke-notdienst-kaestchen';
  notdienstBox.castShadow = false;
  notdienstBox.userData = { isVillageCoreNotdienst: true, kind: 'notdienstKaestchen', id: L.pharmacy.id };
  part(pharmacy, 0.64, 0.07, 0.22, phSteelMat, 0, 1.6, 0.17).name = 'village-core-p36-apotheke-notdienst-deckel';
  const notdienstSign = signPanel('NOTDIENST', 0.5, 0.3, '#ffffff', '#c23b2a');
  notdienstSign.name = 'village-core-p36-apotheke-notdienst-schild';
  notdienstSign.position.set(0, 1.35, 0.26);
  pharmacy.add(notdienstSign);
  /* ----- (2) Dorf-Cafe-Terrasse: Schirme, Bistrotische, Hocker ----- */
  const CF = C.cafe;
  const cafeGy = hAt(25.8, 12.7);
  const cafe = sub(root, 'village-core-p36-cafe', {
    kind: 'cafeTerrasse', id: 'cafe-terrasse', label: 'Dorf-Cafe-Terrasse Hesepe',
    x: 25.8, z: 12.7, ry: 0, groundY: cafeGy, footprintR: 5.5, obstacleR: 5.5
  });
  const steelMat = stdMat(CF.steelColor, 0.5, 0.5);
  const tableMat = stdMat(CF.tableWood, 0.8, 0);
  const stoolMat = stdMat(CF.stoolWood, 0.85, 0);
  const poleMat = stdMat(CF.poleColor, 0.7, 0.05);
  const umbrellaMats = {
    terracotta: stdMat(CF.umbrellaTerracotta, 0.8, 0),
    creme: stdMat(CF.umbrellaCream, 0.85, 0)
  };
  for (const tdef of L.cafeTables) {
    const tGy = hAt(tdef.x, tdef.z);
    const tg = sub(cafe, `village-core-p36-cafe-tisch-${tdef.id}`, {
      kind: 'bistrotisch', id: tdef.id, label: tdef.label,
      x: tdef.x, z: tdef.z, ry: tdef.ry, groundY: tGy,
      footprintR: tdef.footprintR, tableTopY: tGy + CF.tableTopY, umbrella: tdef.umbrella
    });
    tg.position.set(tdef.x, tGy, tdef.z);
    tg.rotation.y = tdef.ry;
    const top = cyl(tg, CF.tableR, CF.tableR, 0.05, tableMat, 0, CF.tableTopY - 0.025, 0, 20);
    top.name = `village-core-p36-cafe-tisch-${tdef.id}-platte`;
    const rim = new THREE.Mesh(new THREE.TorusGeometry(CF.tableR - 0.01, 0.022, 8, 24), tableMat);
    rim.name = `village-core-p36-cafe-tisch-${tdef.id}-rand`;
    rim.rotation.x = Math.PI / 2;
    rim.position.y = CF.tableTopY - 0.05;
    rim.castShadow = true;
    tg.add(rim);
    cyl(tg, 0.04, 0.05, CF.tableTopY - 0.07, steelMat, 0, (CF.tableTopY - 0.07) / 2 + 0.02, 0, 10)
      .name = `village-core-p36-cafe-tisch-${tdef.id}-saeule`;
    cyl(tg, 0.24, 0.28, 0.04, steelMat, 0, 0.02, 0, 16)
      .name = `village-core-p36-cafe-tisch-${tdef.id}-fuss`;
    if (tdef.umbrella) {
      const um = sub(tg, `village-core-p36-cafe-schirm-${tdef.id}`, {
        isVillageCoreUmbrella: true, kind: 'sonnenschirm', id: `schirm-${tdef.id}`,
        label: `Sonnenschirm ${tdef.umbrella === 'creme' ? 'Creme' : 'Terrakotta'}`,
        x: tdef.x, z: tdef.z, ry: 0, groundY: tGy, umbrella: tdef.umbrella,
        umbrellaTopY: tGy + CF.umbrellaH, canopyUnderY: tGy + CF.canopyUnderY
      });
      cyl(um, 0.028, 0.038, CF.umbrellaH - 0.14, poleMat, 0, (CF.umbrellaH - 0.14) / 2, 0, 10)
        .name = `village-core-p36-cafe-schirm-${tdef.id}-stock`;
      cyl(um, 0.07, 0.09, 0.14, steelMat, 0, 0.07, 0, 10)
        .name = `village-core-p36-cafe-schirm-${tdef.id}-fuss`;
      const canopy = new THREE.Mesh(
        new THREE.ConeGeometry(CF.canopyR, CF.canopyH, 12),
        umbrellaMats[tdef.umbrella]
      );
      canopy.name = `village-core-p36-cafe-schirm-${tdef.id}-dach`;
      canopy.position.y = CF.canopyUnderY + CF.canopyH / 2;
      canopy.castShadow = true;
      canopy.receiveShadow = true;
      um.add(canopy);
      const hub = cyl(um, 0.05, 0.05, 0.1, poleMat, 0, CF.canopyUnderY - 0.02, 0, 8);
      hub.name = `village-core-p36-cafe-schirm-${tdef.id}-nabe`;
    }
  }
  for (const sdef of L.cafeStools) {
    const sGy = hAt(sdef.x, sdef.z);
    const sg = sub(cafe, `village-core-p36-cafe-hocker-${sdef.id}`, {
      kind: 'hocker', id: sdef.id, label: sdef.label, tableId: sdef.tableId,
      x: sdef.x, z: sdef.z, ry: sdef.ry, groundY: sGy,
      footprintR: sdef.footprintR, seatTopY: sGy + CF.stoolSeatY
    });
    sg.position.set(sdef.x, sGy, sdef.z);
    sg.rotation.y = sdef.ry;
    cyl(sg, CF.stoolR, CF.stoolR, 0.05, stoolMat, 0, CF.stoolSeatY - 0.025, 0, 16)
      .name = `village-core-p36-cafe-hocker-${sdef.id}-sitz`;
    cyl(sg, 0.032, 0.042, CF.stoolSeatY - 0.08, steelMat, 0, (CF.stoolSeatY - 0.08) / 2 + 0.015, 0, 10)
      .name = `village-core-p36-cafe-hocker-${sdef.id}-saeule`;
    cyl(sg, 0.13, 0.15, 0.03, steelMat, 0, 0.015, 0, 14)
      .name = `village-core-p36-cafe-hocker-${sdef.id}-fuss`;
  }
  /* ----- (3) Ueberdachter Dorf-Infokiosk mit Schaukasten ----- */
  const K = C.kiosk;
  const kGy = hAt(L.kiosk.x, L.kiosk.z);
  const kiosk = sub(root, 'village-core-p36-infokiosk', {
    kind: 'infokiosk', id: L.kiosk.id, label: L.kiosk.label,
    x: L.kiosk.x, z: L.kiosk.z, ry: L.kiosk.ry, groundY: kGy,
    footprintR: L.kiosk.footprintR, obstacleR: L.kiosk.obstacleR,
    totalH: K.totalH, caseY0: kGy + K.caseY0, caseY1: kGy + K.caseY1
  });
  kiosk.position.set(L.kiosk.x, kGy, L.kiosk.z);
  kiosk.rotation.y = L.kiosk.ry;
  const stoneMat = stdMat(K.stoneColor, 0.95, 0);
  const woodMat = stdMat(K.woodColor, 0.85, 0);
  const darkWoodMat = stdMat(K.darkWoodColor, 0.9, 0);
  const roofMat = stdMat(K.roofColor, 0.85, 0);
  const frameMat = stdMat(K.frameColor, 0.55, 0.4);
  const plinth = part(kiosk, K.plinthW, K.plinthH, K.plinthD, stoneMat, 0, K.plinthH / 2, 0);
  plinth.name = 'village-core-p36-infokiosk-sockel';
  plinth.castShadow = false;
  const caseH = K.caseY1 - K.caseY0;
  const caseCenterY = (K.caseY0 + K.caseY1) / 2;
  const backTopY = K.roofTopY;
  const backH = backTopY - K.plinthH;
  const backPanel = part(kiosk, K.w, backH, 0.1, darkWoodMat, 0, K.plinthH + backH / 2, -0.4);
  backPanel.name = 'village-core-p36-infokiosk-rueckwand';
  for (const px of [-1.05, 1.05]) {
    const post = part(kiosk, K.postSize, backH, K.postSize, woodMat, px, K.plinthH + backH / 2, 0.4);
    post.name = px < 0 ? 'village-core-p36-infokiosk-pfosten-west' : 'village-core-p36-infokiosk-pfosten-ost';
  }
  for (const px of [-1.16, 1.16]) {
    const cheek = part(kiosk, 0.08, K.plinthH + 1.55, 0.85, darkWoodMat, px, (K.plinthH + 1.55) / 2 + 0.1, 0);
    cheek.name = px < 0 ? 'village-core-p36-infokiosk-wange-west' : 'village-core-p36-infokiosk-wange-ost';
  }
  const shelf = part(kiosk, 2.2, 0.08, 0.75, woodMat, 0, K.caseY0 - 0.06, 0);
  shelf.name = 'village-core-p36-infokiosk-ablage';
  const caseFrame = part(kiosk, K.caseW, caseH, 0.08, frameMat, 0, caseCenterY, 0.34);
  caseFrame.name = 'village-core-p36-infokiosk-schaukasten-rahmen';
  const kioskSheet = canvasPanel(1.72, 0.8, 512, 240, 0xf4f1e6, (g2, Wp, Hp) => {
    g2.fillStyle = '#f4f1e6';
    g2.fillRect(0, 0, Wp, Hp);
    g2.fillStyle = '#1f4630';
    g2.fillRect(0, 0, Wp, 52);
    g2.fillStyle = '#ffffff';
    g2.textAlign = 'center';
    g2.textBaseline = 'middle';
    g2.font = '900 32px "Red Hat Display", Arial, sans-serif';
    g2.fillText('HESEPE', Wp / 2, 27);
    g2.fillStyle = '#22303a';
    g2.font = '800 24px "Red Hat Display", Arial, sans-serif';
    g2.fillText('Dorfkern · Markt · Kirche', Wp / 2, 84);
    g2.fillStyle = '#b8ab84';
    for (let li = 0; li < 3; li++) g2.fillRect(30, 122 + li * 28, Wp - 60 - li * 46, 10);
    g2.fillStyle = '#1f4630';
    g2.font = '700 20px "Red Hat Text", Arial, sans-serif';
    g2.fillText('Hauptstrasse · Bahnhofstrasse', Wp / 2, Hp - 20);
  });
  kioskSheet.name = 'village-core-p36-infokiosk-schaukasten-blatt';
  kioskSheet.position.set(0, caseCenterY, 0.3);
  kiosk.add(kioskSheet);
  const kioskGlassMat = new THREE.MeshStandardMaterial({
    color: K.caseGlassColor, emissive: new THREE.Color(K.caseGlassColor),
    emissiveIntensity: K.caseDayIntensity, roughness: 0.2, metalness: 0.1,
    transparent: true, opacity: 0.5
  });
  const kioskGlass = part(kiosk, K.caseW - 0.16, caseH - 0.16, 0.04, kioskGlassMat, 0, caseCenterY, 0.4);
  kioskGlass.name = 'village-core-p36-infokiosk-vitrine';
  kioskGlass.castShadow = false;
  kioskGlass.userData = { isVillageCoreKioskGlass: true, kind: 'kioskVitrine', id: L.kiosk.id };
  const headerBeam = part(kiosk, K.w, 0.24, 0.08, woodMat, 0, 2.28, 0.4);
  headerBeam.name = 'village-core-p36-infokiosk-kopftraeger';
  const headerSign = signPanel('DORF-INFOKIOSK HESEPE', 1.9, 0.26, '#7a3a2c', '#f3e9cf');
  headerSign.name = 'village-core-p36-infokiosk-kopfschild';
  headerSign.position.set(0, 2.28, 0.45);
  kiosk.add(headerSign);
  for (const side of [-1, 1]) {
    const slab = part(kiosk, K.w + 0.5, 0.07, 0.85, roofMat, 0, 2.58, side * 0.38);
    slab.name = side < 0 ? 'village-core-p36-infokiosk-dach-nord' : 'village-core-p36-infokiosk-dach-sued';
    slab.rotation.x = side * 0.3;
  }
  const ridge = part(kiosk, K.w + 0.5, 0.09, 0.2, roofMat, 0, 2.8, 0);
  ridge.name = 'village-core-p36-infokiosk-dachfirst';
  /* ----- (4) Strassennamenschilder & Blumenpyramiden ----- */
  const SS = C.streetSign;
  const streetscape = sub(root, 'village-core-p36-strassenschilder', {
    kind: 'strassennamen', id: 'strassennamen', label: 'Strassennamenschilder Dorfkern',
    x: 0, z: 0, ry: 0, groundY: 0, footprintR: 0.45
  });
  const signPostMat = stdMat(SS.postColor, 0.5, 0.55);
  const signBackMat = stdMat(0x22252a, 0.55, 0.4);
  const signFootMat = stdMat(0x9a9484, 0.95, 0);
  for (const sdef of L.streetSigns) {
    const sGy = hAt(sdef.x, sdef.z);
    const sg2 = sub(streetscape, `village-core-p36-strassenschild-${sdef.id}`, {
      kind: 'strassenschild', id: sdef.id, label: sdef.label, text: sdef.text,
      x: sdef.x, z: sdef.z, ry: sdef.ry, groundY: sGy,
      footprintR: sdef.footprintR, postH: SS.postH, panelY: sGy + SS.panelY
    });
    sg2.position.set(sdef.x, sGy, sdef.z);
    sg2.rotation.y = sdef.ry;
    part(sg2, 0.5, 0.12, 0.5, signFootMat, 0, 0.06, 0)
      .name = `village-core-p36-strassenschild-${sdef.id}-fuss`;
    cyl(sg2, 0.05, 0.06, SS.postH, signPostMat, 0, SS.postH / 2, 0, 10)
      .name = `village-core-p36-strassenschild-${sdef.id}-pfosten`;
    part(sg2, SS.panelW + 0.08, SS.panelH + 0.08, 0.05, signBackMat, 0, SS.panelY, -0.02)
      .name = `village-core-p36-strassenschild-${sdef.id}-rueckplatte`;
    const panel = canvasPanel(SS.panelW, SS.panelH, 1024, 232, 0xffffff, (g2, Wp, Hp) => {
      g2.fillStyle = '#ffffff';
      g2.fillRect(0, 0, Wp, Hp);
      g2.strokeStyle = '#111111';
      g2.lineWidth = 12;
      g2.strokeRect(10, 10, Wp - 20, Hp - 20);
      g2.fillStyle = '#111111';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      let size = 104;
      g2.font = `800 ${size}px "Red Hat Display", Arial, sans-serif`;
      while (size > 30 && g2.measureText(sdef.text).width > Wp - 80) {
        size -= 6;
        g2.font = `800 ${size}px "Red Hat Display", Arial, sans-serif`;
      }
      g2.fillText(sdef.text, Wp / 2, Hp / 2 + 4);
    });
    panel.name = `village-core-p36-strassenschild-${sdef.id}-tafel`;
    panel.position.set(0, SS.panelY, 0.02);
    panel.userData = { isVillageCoreStreetSignPanel: true, kind: 'streetSignPanel', id: sdef.id, text: sdef.text };
    sg2.add(panel);
  }
  const PY = C.pyramid;
  const pyrWoodMat = stdMat(PY.woodColor, 0.9, 0);
  const pyrSoilMat = stdMat(PY.soilColor, 1, 0);
  const pyrLeafMat = stdMat(PY.leafColor, 0.95, 0);
  const pyrFlowerMats = PY.flowerColors.map((c) => stdMat(c, 0.55, 0));
  const leafGeo = new THREE.IcosahedronGeometry(0.17, 1);
  const flowerGeo = new THREE.SphereGeometry(0.09, 8, 6);
  for (const pdef of L.flowerPyramids) {
    const pGy = hAt(pdef.x, pdef.z);
    const pg = sub(streetscape, `village-core-p36-blumenpyramide-${pdef.id}`, {
      kind: 'blumenpyramide', id: pdef.id, label: pdef.label,
      x: pdef.x, z: pdef.z, ry: pdef.ry, groundY: pGy,
      footprintR: pdef.footprintR, tiers: PY.tiers,
      topY: pGy + PY.tiers * PY.tierH
    });
    pg.position.set(pdef.x, pGy, pdef.z);
    pg.rotation.y = pdef.ry;
    for (let ti = 0; ti < PY.tiers; ti++) {
      const tw = PY.baseW - PY.tierStepW * ti;
      const ty = PY.tierH * (ti + 0.5);
      part(pg, tw, PY.tierH, tw, pyrWoodMat, 0, ty, 0)
        .name = `village-core-p36-blumenpyramide-${pdef.id}-stufe-${ti + 1}`;
      part(pg, tw - 0.14, 0.06, tw - 0.14, pyrSoilMat, 0, PY.tierH * (ti + 1) - 0.03, 0)
        .name = `village-core-p36-blumenpyramide-${pdef.id}-erde-${ti + 1}`;
      const half = tw / 2 - 0.22;
      for (let li = 0; li < 2; li++) {
        const leaf = new THREE.Mesh(leafGeo, pyrLeafMat);
        leaf.name = `village-core-p36-blumenpyramide-${pdef.id}-blatt-${ti}-${li}`;
        leaf.position.set((li === 0 ? -half : half) * 0.7, PY.tierH * (ti + 1) + 0.1, (li === 0 ? half : -half) * 0.55);
        leaf.scale.set(1.15, 0.75, 1);
        leaf.castShadow = true;
        pg.add(leaf);
      }
      for (let fi = 0; fi < 4; fi++) {
        const fl = new THREE.Mesh(flowerGeo, pyrFlowerMats[(fi + ti + (pdef.id === 'vorplatz-ost' ? 1 : 0)) % pyrFlowerMats.length]);
        fl.name = `village-core-p36-blumenpyramide-${pdef.id}-bluete-${ti}-${fi}`;
        fl.position.set(
          -half + fi * ((2 * half) / 3),
          PY.tierH * (ti + 1) + 0.14 + ((fi * 29 + ti * 13) % 3) * 0.05,
          (((fi * 37 + ti * 7) % 5) - 2) * 0.11
        );
        fl.castShadow = true;
        pg.add(fl);
      }
    }
  }
  root.userData.groupCount = root.children.length;
  root.userData.pharmacyCount = 1;
  root.userData.notdienstCount = 1;
  root.userData.cafeTableCount = L.cafeTables.length;
  root.userData.cafeStoolCount = L.cafeStools.length;
  root.userData.umbrellaCount = L.cafeTables.filter((d) => d.umbrella).length;
  root.userData.kioskCount = 1;
  root.userData.streetSignCount = L.streetSigns.length;
  root.userData.flowerPyramidCount = L.flowerPyramids.length;
  root.userData.pharmacyGroundY = phGy;
  root.userData.cafeTableGroundY = L.cafeTables.map((d) => hAt(d.x, d.z));
  root.userData.cafeStoolGroundY = L.cafeStools.map((d) => hAt(d.x, d.z));
  root.userData.kioskGroundY = kGy;
  root.userData.streetSignGroundY = L.streetSigns.map((d) => hAt(d.x, d.z));
  root.userData.flowerPyramidGroundY = L.flowerPyramids.map((d) => hAt(d.x, d.z));
  root.userData.crossMaterials = [crossMat];
  root.userData.notdienstMaterials = [notdienstMat];
  root.userData.kioskGlassMaterials = [kioskGlassMat];
  root.userData.crossBottomY = phGy + P.crossBottomY;
  root.userData.crossTopY = phGy + P.crossTopY;
  return root;
}
/* Schaltet Apothekenkreuz (tags 0,35, abends/nachts 2,4),
   Notdienst-Kaestchen (tags 0,25, abends/nachts 2,0) und die
   Infokiosk-Vitrine (tags 0,25, abends/nachts 1,9) ueber reines
   emissive um - 0 neue PointLights. Ohne Baum: Zaehler 0, die
   Intensitaeten trotzdem als reine Regeln zurueckgegeben. */
export function updateVillageCoreP36(p36, hour) {
  const crossIntensity = villageCoreCrossIntensityAt(hour);
  const notdienstIntensity = villageCoreNotdienstIntensityAt(hour);
  const kioskGlassIntensity = villageCoreKioskGlassIntensityAt(hour);
  let crosses = 0;
  let notdienstBoxes = 0;
  let kioskGlasses = 0;
  if (p36 && typeof p36.traverse === 'function') {
    p36.traverse((o) => {
      if (!o || !o.userData || !o.material || !('emissiveIntensity' in o.material)) return;
      if (o.userData.isVillageCorePharmacyCross) {
        o.material.emissiveIntensity = crossIntensity;
        crosses++;
      }
      if (o.userData.isVillageCoreNotdienst) {
        o.material.emissiveIntensity = notdienstIntensity;
        notdienstBoxes++;
      }
      if (o.userData.isVillageCoreKioskGlass) {
        o.material.emissiveIntensity = kioskGlassIntensity;
        kioskGlasses++;
      }
    });
  }
  return { crosses, notdienstBoxes, kioskGlasses, crossIntensity, notdienstIntensity, kioskGlassIntensity };
}

/* ---- Grafik-Detail Pfeiler 38 (Web): Hesepe Schulhof, ueberdachte
   Sportplatz-Tribuene, Altglas-Insel und Postbriefkasten als EINE
   Gruppe `hesepe-schoolyard-p38` (userData.isDynamicEffect = true,
   0 neue PointLights, statisches Welt-Budget unveraendert).
   Schulhof auf dem freien Nordstreifen vor der Grundschule (285, 128;
   Gebaeude 7,80 m, Nordwand z = 122,5) zwischen Ort-Sued-Strasse
   (z = 110, Nordkante 113,5) und den Nord-Sued-Strassen x = 262
   (Ostkante 265,5) bzw. x = 286 (Westkante 282,5): Basketballfeld
   (15,5 x 8,5 m) mit 2 Koerben (Ring 3,05 m, Brett 2,90..3,95 m) in
   der Westtasche, Fahnenmast (7,80 m), Fahrrad-Unterstand (2,55 m)
   und 2 Pausenbaenke in der Osttasche zwischen x = 286 und x = 308
   (Westkante 304,5). Tribuene (Dach 3,10 m, 3 Sitzreihen) am
   Nordrand des Dorf-Bolzplatzes (128, 92) aus Pfeiler 23, 5 m vor
   der Rasen-Nordkante (z = 78) und >= 14 m abseits der
   Flutlichtmasten (104/152, 76); Anzeigetafel (160, 92) oestlich
   hinter dem Osttor, >= 9 m abseits von B68-Kante und
   Laermschutzwand. Altglas-Insel mit 3 Iglus (1,85 m) und
   Papiercontainer plus gelber Postbriefkasten (1,45 m) am
   Fahrbahnrand der Ort-Sued-Strasse westlich der Schule, frei von
   Haeusern und Baeumen im Band zwischen Strasse (Nordkante 113,5)
   und den Haeusern der Zwischenreihen. Die Anzeigetafel folgt der Stunde
   (tags 0,35, abends/nachts 2,3 ueber emissive), das
   Niedersachsen-Banner am Schul-Fahnenmast weht sanft ueber
   elapsed - beides ohne PointLights. ---- */
export const SCHOOLYARD_P38_CFG = {
  court: {
    w: 15.5, d: 8.5, slabH: 0.06, lineW: 0.12, lineLift: 0.055,
    centreCircleR: 1.5, keyW: 3.6, keyD: 2.2,
    surfColor: 0x44586b, lineColor: 0xf5f2e6
  },
  hoop: {
    ringY: 3.05, ringR: 0.225, ringTube: 0.016,
    boardW: 1.8, boardH: 1.05, boardBottomY: 2.9, boardThick: 0.05,
    poleH: 3.9, poleR: 0.07, poleBackM: 0.45, ringOutM: 0.38,
    netBottomR: 0.16, netH: 0.4,
    boardColor: 0xf5f2e6, ringColor: 0xe86a1e, poleColor: 0x3a4046
  },
  flagpole: {
    height: 7.8, poleRTop: 0.035, poleRBot: 0.065,
    bannerW: 2.4, bannerH: 1.5, bannerTopY: 7.5, segments: 4,
    waveSpeed: 2.2, waveAmp: 0.16,
    whiteColor: 0xf5f2e6, redColor: 0xc42420, poleColor: 0xb8bcc2
  },
  shelter: {
    w: 6, d: 1.9, roofTopY: 2.55, roofThick: 0.15, postH: 2.4,
    postColor: 0x2e4a3a, roofColor: 0x5d7a44
  },
  bench: { seatW: 1.9, seatY: 0.45, woodColor: 0x8a6a3d },
  tribune: {
    w: 18, rows: 3, rowDepth: 1.5, rowRise: 0.45,
    roofTopY: 3.1, roofThick: 0.12, postH: 2.98,
    concreteColor: 0x9a9484, seatWoodColor: 0x8a6a3d,
    steelColor: 0x3a4046, roofColor: 0x4a4238
  },
  scoreboard: {
    panelW: 5.2, panelH: 2.0, panelCenterY: 2.9, postH: 3.4,
    dayIntensity: 0.35, nightIntensity: 2.3,
    emissive: 0xffca7a, housingColor: 0x1d2126, postColor: 0x3a4046,
    title: 'SPIELSTAND', home: 'HESEPE 2 : 1', away: 'GAST'
  },
  recycling: {
    iglooR: 0.85, iglooH: 1.85, iglooBodyH: 1.15, padTopY: 0.1,
    padW: 10.4, padD: 2.8,
    weissColor: 0xe8e6df, gruenColor: 0x2e7d46, braunColor: 0x8a5a33,
    slotColor: 0x23272b, labelColor: 0xf5f2e6,
    paperW: 2.2, paperH: 1.25, paperD: 1.15, paperColor: 0x2456a8
  },
  postbox: {
    h: 1.45, w: 0.62, d: 0.5, color: 0xf2c117, slotColor: 0x23272b,
    labelColor: 0xf5f2e6
  },
  minRoadClearM: 4.2
};
export const SCHOOLYARD_P38_LAYOUT = {
  school: {
    id: 'grundschule', label: 'Grundschule Hesepe',
    x: 285, z: 128, w: 34, d: 11, h: 7.8,
    northWallZ: 122.5
  },
  basketball: {
    id: 'schulhof-basketball', label: 'Schulhof-Basketballfeld',
    x: 274, z: 118, ry: 0, w: 15.5, d: 8.5,
    footprint: { hw: 7.75, hd: 4.25 }
  },
  hoops: [
    { id: 'west', label: 'Basketballkorb West', x: 267.5, z: 118, ry: Math.PI / 2 },
    { id: 'ost', label: 'Basketballkorb Ost', x: 280.5, z: 118, ry: -Math.PI / 2 }
  ],
  flagpole: {
    id: 'schul-fahnenmast', label: 'Schul-Fahnenmast',
    x: 296, z: 118, ry: 0, height: 7.8, footprintR: 0.55
  },
  bikeShelter: {
    id: 'fahrrad-unterstand', label: 'Fahrrad-Unterstand Schule',
    x: 297, z: 120.9, ry: 0, w: 6, d: 1.9,
    footprint: { hw: 3.15, hd: 1.1 }
  },
  benches: [
    { id: 'west', label: 'Pausenbank West', x: 292.5, z: 118, ry: Math.PI / 2, footprintR: 1.1 },
    { id: 'ost', label: 'Pausenbank Ost', x: 301.5, z: 118, ry: -Math.PI / 2, footprintR: 1.1 }
  ],
  tribune: {
    id: 'sportplatz-tribuene', label: 'Ueberdachte Sportplatz-Tribuene',
    x: 128, z: 70, ry: 0, w: 18, d: 4.5,
    footprint: { hw: 9.3, hd: 2.6 }, obstacleR: 3.2
  },
  scoreboard: {
    id: 'spielstand-anzeigetafel', label: 'Spielstand-Anzeigetafel',
    x: 160, z: 92, ry: -Math.PI / 2, footprintR: 1.2
  },
  recyclingPad: {
    id: 'altglasinsel-pad', label: 'Altglasinsel-Unterbau',
    x: 223.5, z: 115.7, ry: 0, w: 10.4, d: 2.8
  },
  glassIgloos: [
    { id: 'weiss', glass: 'weissglas', label: 'Altglas-Iglu Weissglas', x: 220, z: 115.7, ry: 0, footprintR: 0.95 },
    { id: 'gruen', glass: 'gruenglas', label: 'Altglas-Iglu Gruenglas', x: 222.1, z: 115.7, ry: 0, footprintR: 0.95 },
    { id: 'braun', glass: 'braunglas', label: 'Altglas-Iglu Braunglas', x: 224.2, z: 115.7, ry: 0, footprintR: 0.95 }
  ],
  paperContainer: {
    id: 'altpapier', label: 'Altpapiercontainer',
    x: 226.9, z: 115.7, ry: 0, w: 2.2, footprintR: 1.3
  },
  postbox: {
    id: 'postbriefkasten', label: 'Gelber Postbriefkasten',
    x: 230.2, z: 115.6, ry: 0, footprintR: 0.5
  }
};
export function schoolyardScoreboardIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? SCHOOLYARD_P38_CFG.scoreboard.nightIntensity
    : SCHOOLYARD_P38_CFG.scoreboard.dayIntensity;
}
export function schoolyardFlagWaveAt(elapsed, segmentIndex) {
  const F = SCHOOLYARD_P38_CFG.flagpole;
  const t = Number(elapsed);
  const s = Number.isFinite(t) ? t : 0;
  const idx = Number(segmentIndex);
  const i = Number.isFinite(idx) ? idx : 0;
  return Math.sin(s * F.waveSpeed - i * 0.9) * F.waveAmp;
}
/* Schulhof (Feld, 2 Koerbe, Fahnenmast, Fahrrad-Unterstand,
   2 Pausenbaenke), Tribuene, Anzeigetafel, Altglas-Insel und
   Postbriefkasten als EINE Gruppe: jedes Teil steht exakt auf
   heightAt (Standard: groundHeightAt), die Untergruppen tragen
   kind/id/x/z/groundY in ihren userData. Die Anzeigetafel
   (isScoreboardFace) und die Fahnen-Segmente
   (isSchoolFlagSegment) werden von updateSchoolyardP38 gesteuert. */
export function createSchoolyardP38(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = SCHOOLYARD_P38_CFG;
  const L = SCHOOLYARD_P38_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-schoolyard-p38';
  root.userData.isDynamicEffect = true;
  const steel = stdMat(0x3a4046, 0.45, 0.6);
  const darkSteel = stdMat(0x2e3236, 0.5, 0.5);
  const whiteMat = stdMat(C.court.lineColor, 0.6, 0);
  const courtMat = stdMat(C.court.surfColor, 0.95, 0);
  const woodMat = stdMat(C.bench.woodColor, 0.85, 0);
  const tribueneConcrete = stdMat(C.tribune.concreteColor, 0.92, 0.02);
  const tribueneWood = stdMat(C.tribune.seatWoodColor, 0.85, 0);
  const tribueneSteel = stdMat(C.tribune.steelColor, 0.45, 0.6);
  const tribueneRoof = stdMat(C.tribune.roofColor, 0.9, 0.05);
  const netMat = new THREE.MeshStandardMaterial({
    color: 0xe8e8e8, roughness: 0.9, metalness: 0,
    transparent: true, opacity: 0.45, side: THREE.DoubleSide, depthWrite: false
  });
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  /* ----- 1. Schulhof-Basketballfeld mit Linien ----- */
  const K = C.court;
  const courtGy = hAt(L.basketball.x, L.basketball.z);
  const court = new THREE.Group();
  court.name = 'schoolyard-basketball-court';
  court.position.set(L.basketball.x, courtGy, L.basketball.z);
  court.rotation.y = L.basketball.ry || 0;
  court.userData = {
    isSchoolyardP38: true, kind: 'basketballCourt', id: L.basketball.id,
    label: L.basketball.label, x: L.basketball.x, z: L.basketball.z,
    ry: L.basketball.ry || 0, groundY: courtGy, w: K.w, d: K.d
  };
  root.add(court);
  const slab = part(court, K.w, K.slabH, K.d, courtMat, 0, K.slabH / 2, 0);
  slab.name = 'schoolyard-court-slab';
  slab.castShadow = false;
  const lineY = K.lineLift;
  const line = (name, w, d, x, z) => {
    const m = part(court, w, 0.02, d, whiteMat, x, lineY, z);
    m.name = name;
    m.castShadow = false;
    return m;
  };
  line('schoolyard-line-boundary-north', K.w, K.lineW, 0, -K.d / 2 + K.lineW / 2);
  line('schoolyard-line-boundary-south', K.w, K.lineW, 0, K.d / 2 - K.lineW / 2);
  line('schoolyard-line-boundary-west', K.lineW, K.d, -K.w / 2 + K.lineW / 2, 0);
  line('schoolyard-line-boundary-east', K.lineW, K.d, K.w / 2 - K.lineW / 2, 0);
  line('schoolyard-line-centre', K.lineW, K.d, 0, 0);
  const centreRing = new THREE.Mesh(
    new THREE.RingGeometry(K.centreCircleR - K.lineW / 2, K.centreCircleR + K.lineW / 2, 36),
    whiteMat
  );
  centreRing.name = 'schoolyard-line-centrecircle';
  centreRing.rotation.x = -Math.PI / 2;
  centreRing.position.set(0, lineY, 0);
  centreRing.receiveShadow = true;
  court.add(centreRing);
  for (const side of [-1, 1]) {
    const tag = side < 0 ? 'west' : 'ost';
    const edgeX = side * (K.w / 2 - K.lineW / 2);
    const keyFrontX = side * (K.w / 2 - K.keyD);
    line(`schoolyard-line-key-${tag}-front`, K.lineW, K.keyW, keyFrontX, 0);
    line(`schoolyard-line-key-${tag}-nord`, K.keyD, K.lineW, edgeX - side * K.keyD / 2, -K.keyW / 2);
    line(`schoolyard-line-key-${tag}-sued`, K.keyD, K.lineW, edgeX - side * K.keyD / 2, K.keyW / 2);
  }
  /* ----- 2 Basketballkoerbe: Ring 3,05 m, Brett 2,90..3,95 m ----- */
  const Hp = C.hoop;
  const boardMat = stdMat(Hp.boardColor, 0.55, 0.05);
  const ringMat = stdMat(Hp.ringColor, 0.5, 0.3);
  const hoopPoleMat = stdMat(Hp.poleColor, 0.45, 0.6);
  const boardCenterY = Hp.boardBottomY + Hp.boardH / 2;
  for (const def of L.hoops) {
    const g = new THREE.Group();
    g.name = `schoolyard-hoop-${def.id}`;
    g.position.set(def.x - L.basketball.x, 0, def.z - L.basketball.z);
    g.rotation.y = def.ry;
    g.userData = {
      isSchoolyardP38: true, kind: 'basketballHoop', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry, groundY: courtGy,
      ringY: Hp.ringY, boardBottomY: Hp.boardBottomY, boardTopY: Hp.boardBottomY + Hp.boardH
    };
    court.add(g);
    const foot = part(g, 0.7, 0.14, 0.7, HM.concreteDark, 0, 0.07, -Hp.poleBackM);
    foot.name = `schoolyard-hoop-${def.id}-foot`;
    const pole = cyl(g, Hp.poleR, Hp.poleR, Hp.poleH, hoopPoleMat, 0, Hp.poleH / 2, -Hp.poleBackM, 12);
    pole.name = `schoolyard-hoop-${def.id}-pole`;
    const arm = part(g, 0.09, 0.09, Hp.poleBackM, hoopPoleMat, 0, Hp.boardBottomY + Hp.boardH - 0.12, -Hp.poleBackM / 2);
    arm.name = `schoolyard-hoop-${def.id}-arm`;
    const board = part(g, Hp.boardW, Hp.boardH, Hp.boardThick, boardMat, 0, boardCenterY, 0);
    board.name = `schoolyard-hoop-${def.id}-board`;
    const sqW = 0.59; const sqH = 0.45; const sqY = Hp.ringY;
    const sqN = part(g, sqW, 0.05, 0.02, ringMat, 0, sqY + sqH / 2, Hp.boardThick / 2 + 0.011);
    sqN.name = `schoolyard-hoop-${def.id}-target-top`;
    const sqS = part(g, sqW, 0.05, 0.02, ringMat, 0, sqY - sqH / 2 + 0.14, Hp.boardThick / 2 + 0.011);
    sqS.name = `schoolyard-hoop-${def.id}-target-bottom`;
    for (const sx of [-1, 1]) {
      const sqSide = part(g, 0.05, sqH, 0.02, ringMat, sx * sqW / 2, sqY + 0.07, Hp.boardThick / 2 + 0.011);
      sqSide.name = `schoolyard-hoop-${def.id}-target-${sx < 0 ? 'left' : 'right'}`;
    }
    const ring = new THREE.Mesh(new THREE.TorusGeometry(Hp.ringR, Hp.ringTube, 10, 28), ringMat);
    ring.name = `schoolyard-hoop-${def.id}-ring`;
    ring.position.set(0, Hp.ringY, Hp.ringOutM);
    ring.rotation.x = Math.PI / 2;
    ring.castShadow = true;
    g.add(ring);
    const mount = part(g, 0.1, 0.08, Hp.ringOutM - Hp.ringR, ringMat, 0, Hp.ringY - 0.03, (Hp.ringOutM + Hp.boardThick / 2) / 2);
    mount.name = `schoolyard-hoop-${def.id}-ringmount`;
    const net = new THREE.Mesh(
      new THREE.CylinderGeometry(Hp.ringR, Hp.netBottomR, Hp.netH, 14, 1, true), netMat
    );
    net.name = `schoolyard-hoop-${def.id}-net`;
    net.position.set(0, Hp.ringY - Hp.netH / 2, Hp.ringOutM);
    net.castShadow = false;
    g.add(net);
  }
  /* ----- 2. Schul-Fahnenmast 7,80 m mit Niedersachsen-Banner ----- */
  const Fg = C.flagpole;
  const flagGy = hAt(L.flagpole.x, L.flagpole.z);
  const flagG = new THREE.Group();
  flagG.name = 'school-flagpole';
  flagG.position.set(L.flagpole.x, flagGy, L.flagpole.z);
  flagG.rotation.y = L.flagpole.ry || 0;
  flagG.userData = {
    isSchoolyardP38: true, kind: 'flagpole', id: L.flagpole.id,
    label: L.flagpole.label, x: L.flagpole.x, z: L.flagpole.z,
    ry: L.flagpole.ry || 0, groundY: flagGy, height: Fg.height
  };
  root.add(flagG);
  const flagBase = cyl(flagG, 0.3, 0.38, 0.35, HM.concreteDark, 0, 0.175, 0, 14);
  flagBase.name = 'school-flagpole-base';
  const mast = cyl(flagG, Fg.poleRTop, Fg.poleRBot, Fg.height, stdMat(Fg.poleColor, 0.35, 0.7), 0, Fg.height / 2, 0, 12);
  mast.name = 'school-flagpole-mast';
  const finial = new THREE.Mesh(new THREE.SphereGeometry(0.075, 10, 8), ringMat);
  finial.name = 'school-flagpole-finial';
  finial.position.set(0, Fg.height + 0.05, 0);
  finial.castShadow = true;
  flagG.add(finial);
  const cleat = part(flagG, 0.16, 0.1, 0.06, darkSteel, 0.09, 1.1, 0);
  cleat.name = 'school-flagpole-cleat';
  const flagWhite = stdMat(Fg.whiteColor, 0.75, 0);
  const flagRed = stdMat(Fg.redColor, 0.75, 0);
  const segW = Fg.bannerW / Fg.segments;
  const flagPivots = [];
  let parentPivot = flagG;
  let pivotX = 0.07;
  for (let si = 0; si < Fg.segments; si++) {
    const pivot = new THREE.Group();
    pivot.name = `school-flag-segment-${si}`;
    pivot.position.set(si === 0 ? pivotX : segW, si === 0 ? Fg.bannerTopY : 0, 0);
    pivot.rotation.y = schoolyardFlagWaveAt(0, si);
    pivot.userData = {
      isSchoolFlagSegment: true, kind: 'schoolFlagSegment', index: si,
      x: L.flagpole.x, z: L.flagpole.z, groundY: flagGy
    };
    parentPivot.add(pivot);
    const stripeTop = part(pivot, segW, Fg.bannerH / 2, 0.02, flagWhite, segW / 2, -Fg.bannerH / 4, 0);
    stripeTop.name = `school-flag-segment-${si}-white`;
    stripeTop.castShadow = false;
    const stripeBot = part(pivot, segW, Fg.bannerH / 2, 0.02, flagRed, segW / 2, -Fg.bannerH * 0.75, 0);
    stripeBot.name = `school-flag-segment-${si}-red`;
    stripeBot.castShadow = false;
    flagPivots.push(pivot);
    parentPivot = pivot;
  }
  /* ----- Fahrrad-Unterstand (Dach 2,55 m) mit 2 Raedern ----- */
  const Sh = C.shelter;
  const shelterGy = hAt(L.bikeShelter.x, L.bikeShelter.z);
  const shelter = new THREE.Group();
  shelter.name = 'school-bike-shelter';
  shelter.position.set(L.bikeShelter.x, shelterGy, L.bikeShelter.z);
  shelter.rotation.y = L.bikeShelter.ry || 0;
  shelter.userData = {
    isSchoolyardP38: true, kind: 'bikeShelter', id: L.bikeShelter.id,
    label: L.bikeShelter.label, x: L.bikeShelter.x, z: L.bikeShelter.z,
    ry: L.bikeShelter.ry || 0, groundY: shelterGy, w: Sh.w, d: Sh.d
  };
  root.add(shelter);
  const shelterPostMat = stdMat(Sh.postColor, 0.5, 0.4);
  const shelterRoofMat = stdMat(Sh.roofColor, 0.8, 0.1);
  const shelterPosts = [];
  for (const px of [-Sh.w / 2 + 0.15, Sh.w / 2 - 0.15]) {
    for (const pz of [-Sh.d / 2 + 0.15, Sh.d / 2 - 0.15]) {
      const post = cyl(shelter, 0.05, 0.05, Sh.postH, shelterPostMat, px, Sh.postH / 2, pz, 10);
      post.name = `school-bike-shelter-post-${shelterPosts.length}`;
      shelterPosts.push({ dx: px, dz: pz });
    }
  }
  const shelterRoof = part(shelter, Sh.w + 0.3, Sh.roofThick, Sh.d + 0.3, shelterRoofMat,
    0, Sh.roofTopY - Sh.roofThick / 2, 0);
  shelterRoof.name = 'school-bike-shelter-roof';
  const shelterBack = part(shelter, Sh.w - 0.3, 0.1, 0.05, shelterPostMat, 0, 0.55, -Sh.d / 2 + 0.15);
  shelterBack.name = 'school-bike-shelter-backrail';
  const rackMat = stdMat(0xb8bcc2, 0.35, 0.8);
  for (let bi = 0; bi < 3; bi++) {
    const slotX = -2 + bi * 2;
    for (const lz of [-0.3, 0.3]) {
      const leg = cyl(shelter, 0.025, 0.025, 0.75, rackMat, slotX, 0.375, lz, 8);
      leg.name = `school-bike-rack-${bi}-leg${lz < 0 ? '0' : '1'}`;
    }
    const bar = cyl(shelter, 0.025, 0.025, 0.62, rackMat, slotX, 0.75, 0, 8);
    bar.rotation.x = Math.PI / 2;
    bar.name = `school-bike-rack-${bi}-bar`;
  }
  const bikeFrameMat = stdMat(0x334155, 0.45, 0.6);
  const bikeTyreMat = stdMat(0x23272b, 0.9, 0);
  for (let bi = 0; bi < 2; bi++) {
    const slotX = -2 + bi * 4;
    const bike = new THREE.Group();
    bike.name = `school-bike-${bi}`;
    bike.position.set(slotX, 0, 0);
    bike.userData = {
      isSchoolyardP38: true, kind: 'bicycle', id: `rad-${bi}`,
      x: L.bikeShelter.x + slotX, z: L.bikeShelter.z, groundY: shelterGy
    };
    shelter.add(bike);
    for (const wz of [-0.55, 0.55]) {
      const wheel = new THREE.Mesh(new THREE.TorusGeometry(0.34, 0.028, 8, 20), bikeTyreMat);
      wheel.name = `school-bike-${bi}-wheel${wz < 0 ? '-rear' : '-front'}`;
      wheel.position.set(0, 0.34, wz);
      wheel.rotation.y = Math.PI / 2;
      wheel.castShadow = true;
      bike.add(wheel);
    }
    const topTube = part(bike, 0.045, 0.045, 0.95, bikeFrameMat, 0, 0.82, 0);
    topTube.name = `school-bike-${bi}-toptube`;
    const downTube = part(bike, 0.04, 0.04, 0.85, bikeFrameMat, 0, 0.58, 0.18);
    downTube.rotation.x = 0.62;
    downTube.name = `school-bike-${bi}-downtube`;
    const seatPost = part(bike, 0.04, 0.4, 0.04, bikeFrameMat, 0, 0.62, -0.42);
    seatPost.rotation.x = -0.3;
    seatPost.name = `school-bike-${bi}-seatpost`;
    const saddle = part(bike, 0.16, 0.05, 0.28, bikeTyreMat, 0, 0.88, -0.48);
    saddle.name = `school-bike-${bi}-saddle`;
    const handlebar = part(bike, 0.44, 0.04, 0.04, rackMat, 0, 0.95, 0.5);
    handlebar.name = `school-bike-${bi}-handlebar`;
  }
  /* ----- 2 Holz-Pausenbaenke neben dem Fahnenmast ----- */
  const benchesG = new THREE.Group();
  benchesG.name = 'schoolyard-pausenbaenke';
  benchesG.position.set(L.flagpole.x, flagGy, L.flagpole.z);
  benchesG.userData = {
    isSchoolyardP38: true, kind: 'pauseBenches',
    x: L.flagpole.x, z: L.flagpole.z, groundY: flagGy
  };
  root.add(benchesG);
  for (const def of L.benches) {
    const g = new THREE.Group();
    g.name = `school-pausebench-${def.id}`;
    g.position.set(def.x - L.flagpole.x, 0, def.z - L.flagpole.z);
    g.rotation.y = def.ry;
    g.userData = {
      isSchoolyardP38: true, kind: 'bench', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry, groundY: flagGy
    };
    benchesG.add(g);
    const seat = part(g, C.bench.seatW, 0.06, 0.5, woodMat, 0, C.bench.seatY, 0);
    seat.name = `school-pausebench-${def.id}-seat`;
    [0.76, 0.95].forEach((by, bi) => {
      const back = part(g, C.bench.seatW, 0.14, 0.05, woodMat, 0, by, -0.28);
      back.rotation.x = -0.12;
      back.name = `school-pausebench-${def.id}-back${bi}`;
    });
    for (const sx of [-0.8, 0.8]) {
      const leg = part(g, 0.08, C.bench.seatY, 0.08, steel, sx, C.bench.seatY / 2, 0.15);
      leg.name = `school-pausebench-${def.id}-legfront${sx < 0 ? '0' : '1'}`;
      const legB = part(g, 0.08, C.bench.seatY, 0.08, steel, sx, C.bench.seatY / 2, -0.15);
      legB.name = `school-pausebench-${def.id}-legback${sx < 0 ? '0' : '1'}`;
      const post = part(g, 0.08, 0.58, 0.08, steel, sx, 0.74, -0.28);
      post.rotation.x = -0.12;
      post.name = `school-pausebench-${def.id}-backpost${sx < 0 ? '0' : '1'}`;
    }
  }
  /* ----- 3. Ueberdachte Tribuene am Bolzplatz-Nordrand ----- */
  const Tb = C.tribune;
  const tribuneGy = hAt(L.tribune.x, L.tribune.z);
  const tribune = new THREE.Group();
  tribune.name = 'sportplatz-tribuene';
  tribune.position.set(L.tribune.x, tribuneGy, L.tribune.z);
  tribune.rotation.y = L.tribune.ry || 0;
  tribune.userData = {
    isSchoolyardP38: true, kind: 'tribune', id: L.tribune.id,
    label: L.tribune.label, x: L.tribune.x, z: L.tribune.z,
    ry: L.tribune.ry || 0, groundY: tribuneGy, w: Tb.w, roofTopY: Tb.roofTopY
  };
  root.add(tribune);
  for (let ri = 0; ri < Tb.rows; ri++) {
    const topY = Tb.rowRise * (ri + 1);
    const rowZ = Tb.rowDepth * (1 - ri);
    const stepBox = part(tribune, Tb.w, topY, Tb.rowDepth, tribueneConcrete, 0, topY / 2, rowZ);
    stepBox.name = `sport-tribune-step-${ri}`;
    const seatPlank = part(tribune, Tb.w - 0.4, 0.06, 0.42, tribueneWood, 0, topY + 0.03, rowZ + Tb.rowDepth / 2 - 0.28);
    seatPlank.name = `sport-tribune-seat-${ri}`;
  }
  const tribunePostXs = [-Tb.w / 2 + 0.3, 0, Tb.w / 2 - 0.3];
  let tribPostIdx = 0;
  for (const px of tribunePostXs) {
    for (const pz of [-Tb.rowDepth + 0.25, Tb.rowDepth - 0.25]) {
      const post = cyl(tribune, 0.07, 0.07, Tb.postH, tribueneSteel, px, Tb.postH / 2, pz, 10);
      post.name = `sport-tribune-post-${tribPostIdx}`;
      tribPostIdx++;
    }
  }
  const tribRoof = part(tribune, Tb.w + 0.6, Tb.roofThick, Tb.rows * Tb.rowDepth + 0.7, tribueneRoof,
    0, Tb.roofTopY - Tb.roofThick / 2, 0);
  tribRoof.name = 'sport-tribune-roof';
  const tribFascia = part(tribune, Tb.w + 0.6, 0.26, 0.1, tribueneSteel,
    0, Tb.roofTopY - Tb.roofThick - 0.1, (Tb.rows * Tb.rowDepth + 0.7) / 2 - 0.05);
  tribFascia.name = 'sport-tribune-fascia';
  const tribBackWall = part(tribune, Tb.w, 0.55, 0.14, tribueneConcrete, 0, Tb.rowRise * Tb.rows + 0.27, -Tb.rowDepth * 2 + 0.07);
  tribBackWall.name = 'sport-tribune-backwall';
  const tribBackRail = part(tribune, Tb.w, 0.08, 0.08, tribueneSteel, 0, Tb.rowRise * Tb.rows + 0.95, -Tb.rowDepth * 2 + 0.12);
  tribBackRail.name = 'sport-tribune-backrail';
  /*----- Spielstand-Anzeigetafel hinter dem Osttor -----*/
  const Sb = C.scoreboard;
  const scoreGy = hAt(L.scoreboard.x, L.scoreboard.z);
  const scoreG = new THREE.Group();
  scoreG.name = 'sport-scoreboard';
  scoreG.position.set(L.scoreboard.x, scoreGy, L.scoreboard.z);
  scoreG.rotation.y = L.scoreboard.ry || 0;
  scoreG.userData = {
    isSchoolyardP38: true, kind: 'scoreboard', id: L.scoreboard.id,
    label: L.scoreboard.label, x: L.scoreboard.x, z: L.scoreboard.z,
    ry: L.scoreboard.ry || 0, groundY: scoreGy
  };
  root.add(scoreG);
  const scorePostMat = stdMat(Sb.postColor, 0.45, 0.6);
  for (const scSide of [-1, 1]) {
    const post = cyl(scoreG, 0.09, 0.11, Sb.postH, scorePostMat, scSide * 2.2, Sb.postH / 2, 0, 12);
    post.name = `sport-scoreboard-post${scSide < 0 ? '-nord' : '-sued'}`;
  }
  const housing = part(scoreG, Sb.panelW + 0.4, Sb.panelH + 0.2, 0.22, stdMat(Sb.housingColor, 0.55, 0.3),
    0, Sb.panelCenterY, 0);
  housing.name = 'sport-scoreboard-housing';
  const face = canvasPanel(Sb.panelW, Sb.panelH, 1024, 400, 0x14202b, (g2, Wp, Hp2) => {
    g2.fillStyle = '#14202b';
    g2.fillRect(0, 0, Wp, Hp2);
    g2.fillStyle = '#ffca7a';
    g2.textAlign = 'center';
    g2.textBaseline = 'middle';
    g2.font = '800 58px "Red Hat Display", Arial, sans-serif';
    g2.fillText(Sb.title, Wp / 2, 62);
    g2.font = '900 150px "Red Hat Display", Arial, sans-serif';
    g2.fillText(Sb.home, Wp / 2, 205);
    g2.font = '800 64px "Red Hat Display", Arial, sans-serif';
    g2.fillText(Sb.away, Wp / 2, 332);
  });
  face.name = 'sport-scoreboard-face';
  face.position.set(0, Sb.panelCenterY, 0.13);
  const scoreTex = face.material && face.material.map ? face.material.map : null;
  const scoreMat = new THREE.MeshStandardMaterial({
    color: 0x1a1a1a, emissive: new THREE.Color(Sb.emissive),
    emissiveIntensity: Sb.dayIntensity, roughness: 0.6, metalness: 0.05
  });
  if (scoreTex) {
    scoreMat.map = scoreTex;
    scoreMat.emissiveMap = scoreTex;
  }
  face.material = scoreMat;
  face.userData = {
    isScoreboardFace: true, kind: 'scoreboardFace', id: L.scoreboard.id,
    x: L.scoreboard.x, z: L.scoreboard.z, groundY: scoreGy
  };
  scoreG.add(face);
  /* ----- 4. Altglas-Insel: 3 Iglus (1,85 m) + Papiercontainer ----- */
  const Rc = C.recycling;
  const padGy = hAt(L.recyclingPad.x, L.recyclingPad.z);
  const recycling = new THREE.Group();
  recycling.name = 'school-recycling-island';
  recycling.position.set(L.recyclingPad.x, padGy, L.recyclingPad.z);
  recycling.rotation.y = L.recyclingPad.ry || 0;
  recycling.userData = {
    isSchoolyardP38: true, kind: 'recyclingIsland', id: L.recyclingPad.id,
    label: L.recyclingPad.label, x: L.recyclingPad.x, z: L.recyclingPad.z,
    ry: L.recyclingPad.ry || 0, groundY: padGy, w: Rc.padW, d: Rc.padD
  };
  root.add(recycling);
  const pad = part(recycling, Rc.padW, Rc.padTopY, Rc.padD, HM.concreteDark, 0, Rc.padTopY / 2, 0);
  pad.name = 'school-recycling-pad';
  pad.castShadow = false;
  const slotMat = stdMat(Rc.slotColor, 0.6, 0.1);
  const labelMat = stdMat(Rc.labelColor, 0.7, 0);
  const iglooMats = {
    weiss: stdMat(Rc.weissColor, 0.55, 0.15),
    gruen: stdMat(Rc.gruenColor, 0.55, 0.15),
    braun: stdMat(Rc.braunColor, 0.55, 0.15)
  };
  const domeH = Rc.iglooH - Rc.padTopY - Rc.iglooBodyH;
  for (const def of L.glassIgloos) {
    const g = new THREE.Group();
    g.name = `school-glass-igloo-${def.id}`;
    g.position.set(def.x - L.recyclingPad.x, 0, def.z - L.recyclingPad.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isSchoolyardP38: true, kind: 'glassIgloo', id: def.id, glass: def.glass,
      label: def.label, x: def.x, z: def.z, ry: def.ry || 0, groundY: padGy
    };
    recycling.add(g);
    const body = cyl(g, Rc.iglooR, Rc.iglooR, Rc.iglooBodyH, iglooMats[def.id],
      0, Rc.padTopY + Rc.iglooBodyH / 2, 0, 18);
    body.name = `school-glass-igloo-${def.id}-body`;
    const dome = new THREE.Mesh(
      new THREE.SphereGeometry(Rc.iglooR, 18, 10, 0, Math.PI * 2, 0, Math.PI / 2), iglooMats[def.id]);
    dome.name = `school-glass-igloo-${def.id}-dome`;
    dome.position.set(0, Rc.padTopY + Rc.iglooBodyH, 0);
    dome.scale.set(1, domeH / Rc.iglooR, 1);
    dome.castShadow = true;
    g.add(dome);
    const rim = cyl(g, Rc.iglooR + 0.03, Rc.iglooR + 0.03, 0.07, darkSteel,
      0, Rc.padTopY + Rc.iglooBodyH, 0, 18);
    rim.name = `school-glass-igloo-${def.id}-rim`;
    rim.castShadow = false;
    const slot = part(g, 0.52, 0.34, 0.07, slotMat, 0, Rc.padTopY + Rc.iglooBodyH - 0.35, Rc.iglooR - 0.02);
    slot.name = `school-glass-igloo-${def.id}-slot`;
    slot.castShadow = false;
    const label = part(g, 0.8, 0.3, 0.03, labelMat, 0, Rc.padTopY + 0.55, Rc.iglooR + 0.005);
    label.name = `school-glass-igloo-${def.id}-label`;
    label.castShadow = false;
  }
  const paperG = new THREE.Group();
  paperG.name = 'school-paper-container';
  paperG.position.set(L.paperContainer.x - L.recyclingPad.x, 0, L.paperContainer.z - L.recyclingPad.z);
  paperG.rotation.y = L.paperContainer.ry || 0;
  paperG.userData = {
    isSchoolyardP38: true, kind: 'paperContainer', id: L.paperContainer.id,
    label: L.paperContainer.label, x: L.paperContainer.x, z: L.paperContainer.z,
    ry: L.paperContainer.ry || 0, groundY: padGy
  };
  recycling.add(paperG);
  const paperMat = stdMat(Rc.paperColor, 0.55, 0.2);
  const paperBody = part(paperG, Rc.paperW, Rc.paperH, Rc.paperD, paperMat, 0, Rc.padTopY + Rc.paperH / 2, 0);
  paperBody.name = 'school-paper-container-body';
  const paperLid = part(paperG, Rc.paperW + 0.12, 0.1, Rc.paperD + 0.12, darkSteel, 0, Rc.padTopY + Rc.paperH + 0.05, 0);
  paperLid.name = 'school-paper-container-lid';
  const paperSlot = part(paperG, 1.2, 0.16, 0.05, slotMat, 0, Rc.padTopY + Rc.paperH - 0.28, Rc.paperD / 2 + 0.01);
  paperSlot.name = 'school-paper-container-slot';
  paperSlot.castShadow = false;
  const paperLabel = canvasPanel(1.7, 0.42, 512, 128, 0xf5f2e6, (g2, Wp, Hp2) => {
    g2.fillStyle = '#f5f2e6';
    g2.fillRect(0, 0, Wp, Hp2);
    g2.fillStyle = '#2456a8';
    g2.textAlign = 'center';
    g2.textBaseline = 'middle';
    g2.font = '900 72px "Red Hat Display", Arial, sans-serif';
    g2.fillText('ALTPAPIER', Wp / 2, Hp2 / 2 + 2);
  });
  paperLabel.name = 'school-paper-container-label';
  paperLabel.position.set(0, Rc.padTopY + 0.5, Rc.paperD / 2 + 0.02);
  paperG.add(paperLabel);
  /* ----- Gelber Postbriefkasten (1,45 m) am Ostrand der Insel ----- */
  const Pb = C.postbox;
  const postGy = hAt(L.postbox.x, L.postbox.z);
  const postG = new THREE.Group();
  postG.name = 'school-postbox';
  postG.position.set(L.postbox.x, postGy, L.postbox.z);
  postG.rotation.y = L.postbox.ry || 0;
  postG.userData = {
    isSchoolyardP38: true, kind: 'postbox', id: L.postbox.id,
    label: L.postbox.label, x: L.postbox.x, z: L.postbox.z,
    ry: L.postbox.ry || 0, groundY: postGy
  };
  root.add(postG);
  const postMat = stdMat(Pb.color, 0.5, 0.15);
  const postPlinth = part(postG, Pb.w + 0.04, 0.12, Pb.d + 0.04, darkSteel, 0, 0.06, 0);
  postPlinth.name = 'school-postbox-plinth';
  const postBodyH = Pb.h - 0.12 - 0.15;
  const postBody = part(postG, Pb.w, postBodyH, Pb.d, postMat, 0, 0.12 + postBodyH / 2, 0);
  postBody.name = 'school-postbox-body';
  const postCap = part(postG, Pb.w + 0.04, 0.15, Pb.d + 0.04, postMat, 0, Pb.h - 0.075, 0);
  postCap.name = 'school-postbox-cap';
  const postSlot = part(postG, 0.42, 0.07, 0.03, stdMat(Pb.slotColor, 0.6, 0.1), 0, Pb.h - 0.32, Pb.d / 2 + 0.005);
  postSlot.name = 'school-postbox-slot';
  postSlot.castShadow = false;
  const postLabel = part(postG, 0.44, 0.24, 0.02, stdMat(Pb.labelColor, 0.7, 0), 0, 0.78, Pb.d / 2 + 0.005);
  postLabel.name = 'school-postbox-label';
  postLabel.castShadow = false;
  root.userData.hoopCount = L.hoops.length;
  root.userData.benchCount = L.benches.length;
  root.userData.flagSegmentCount = Fg.segments;
  root.userData.flagPivots = flagPivots;
  root.userData.tribuneRowCount = Tb.rows;
  root.userData.scoreboardCount = 1;
  root.userData.scoreboardMaterial = scoreMat;
  root.userData.glassIglooCount = L.glassIgloos.length;
  root.userData.paperContainerCount = 1;
  root.userData.postboxCount = 1;
  root.userData.bicycleCount = 2;
  root.userData.shelterPostCount = shelterPosts.length;
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  return root;
}
/* Anzeigetafel tags 0,35 / abends+nachts 2,3 und das Niedersachsen-
   Banner weht sanft ueber elapsed (4 Segmente, je -0,9 rad Phase) -
   beides ueber reines emissive bzw. Pivot-Rotation, 0 neue
   PointLights. Ohne Baum: Zaehler 0, die Werte trotzdem als reine
   Regeln zurueckgegeben (NaN-sicher). */
export function updateSchoolyardP38(p38, hour, elapsed) {
  const scoreboardIntensity = schoolyardScoreboardIntensityAt(hour);
  const t = Number(elapsed);
  const safeT = Number.isFinite(t) ? t : 0;
  const flagWave = schoolyardFlagWaveAt(safeT, 0);
  let scoreboards = 0;
  let flagSegments = 0;
  if (p38 && typeof p38.traverse === 'function') {
    p38.traverse((o) => {
      if (!o || !o.userData) return;
      if (o.userData.isScoreboardFace && o.material && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity = scoreboardIntensity;
        scoreboards++;
      }
      if (o.userData.isSchoolFlagSegment) {
        o.rotation.y = schoolyardFlagWaveAt(safeT, o.userData.index || 0);
        flagSegments++;
      }
    });
  }
  return { scoreboards, scoreboardIntensity, flagWave, flagSegments };
}

/* ---- Grafik-Detail Pfeiler 44 (reine Daten plus 3D-Bau):
   Historischer norddeutscher Klinker-Trafoturm (7,20 m: Betonsockel,
   Klinker-Turm 0..5,60 m, Stahltuer 2,20 m, rotes Walmdach bis
   7,20 m, 3 Isolatoren, gelbes Warnschild mit Betriebslampe),
   3,60-m-Busdepot- und Kommunal-Carport (4 Stahl-Stuetzen, hohes
   Metalldach 3,35..3,60 m, Rueckwand-Streben, 2 warme
   Leuchtstoffbalken auf 3,25 m), 2 Regiomat- und
   Milchtankstellen-Haeuschen (2,55 m: Holz-Unterstand mit
   Satteldach, silberner Automat mit beleuchtetem Schaufenster
   0,90..1,90 m und gruenem Schildband) sowie 4 beleuchtete
   Zebrastreifen-Warnmasten (3,35 m) am Gehwegrand neben den
   Zebrastreifen vor dem LAB (6, 32) und an der Kirche (236, 58),
   je 5,20 m ab Fahrbahnmitte und damit ausserhalb der Fahrbahnen
   (Hauptstrasse Halbbreite 4,0 m, Ortskern-Nordstrasse 3,5 m).
   Alles als EINE Gruppe `hesepe-trafoturm-p44` mit
   isDynamicEffect ausserhalb des statischen Budgets, exakt auf
   groundHeightAt, 0 neue PointLights: Betriebslampe, Balken und
   Schaufenster folgen der Stunde (ruralLightOnAt), die vier
   Warnleuchten pulsieren sanft ueber elapsed. Spieler 1,75 m. ---- */
export const TRAFOTURM_P44_CFG = {
  trafoturm: {
    sockelW: 3.7, sockelD: 3.7, sockelH: 0.5,
    turmW: 3.2, turmD: 3.2, turmTopY: 5.6,
    roofTopY: 7.2, roofH: 1.6, eavesSlabTopY: 5.6,
    doorW: 1.1, doorH: 2.2, doorBottomY: 0.5, lampY: 2.84,
    lampDay: 0.25, lampNight: 2.2, lampEmissive: 0xffca7a,
    klinkerColor: 0x8a4a38, sockelColor: 0x9a9484, roofColor: 0x9a3324,
    doorColor: 0x3a4046, porcelainColor: 0x5a3a2a, ventColor: 0x2b2f2c,
    warnSignColor: 0xf2c117
  },
  carport: {
    w: 11, d: 6, roofTopY: 3.6, roofThick: 0.18, postH: 3.42, postR: 0.09,
    tubeY: 3.25, tubeDay: 0.3, tubeNight: 2.0, tubeEmissive: 0xffd9a0,
    slabColor: 0x9a9484, roofColor: 0x6b7280, postColor: 0x3a4046,
    beamColor: 0x2e3236
  },
  regiomat: {
    hutW: 3.0, hutD: 2.2, wallTopY: 2.05, roofTopY: 2.55,
    roofHalfD: 1.35, roofDrop: 0.5, roofThick: 0.07,
    windowBottomY: 0.9, windowTopY: 1.9, windowDay: 0.25, windowNight: 1.9,
    windowEmissive: 0xcfe4ff, woodColor: 0x8a6a3d, woodDarkColor: 0x6e5230,
    roofColor: 0x8a4a38, automatColor: 0xb8bcc2, signColor: 0x2e7d46
  },
  mast: {
    height: 3.35, signBottomY: 2.5, signTopY: 3.05, signW: 0.62,
    warnBottomY: 3.1, warnTopY: 3.35,
    warnDay: 0.7, warnNight: 2.4, warnEmissive: 0xffc21e,
    mastColor: 0x2e3236, signColor: 0x2456c8, pulseSpeed: 2.6,
    centreClearM: 5.2
  }
};
export const TRAFOTURM_P44_LAYOUT = {
  transformer: {
    id: 'trafoturm', label: 'Historischer Klinker-Trafoturm',
    x: 230, z: -190, ry: 0,
    footprint: { hw: 2.6, hd: 2.6 }, obstacleR: 2.4
  },
  carport: {
    id: 'busdepot-carport', label: 'Busdepot- und Kommunal-Carport',
    x: 260, z: -105, ry: 0, w: 11, d: 6,
    footprint: { hw: 6.0, hd: 3.4 }, postInsetX: 5.1, postInsetZ: 2.7
  },
  regiomats: [
    {
      id: 'a', label: 'Regiomat mit Milchtankstelle A',
      x: 285, z: 20, ry: 0,
      footprint: { hw: 1.8, hd: 1.4 }, obstacleR: 1.4
    },
    {
      id: 'b', label: 'Regiomat mit Milchtankstelle B',
      x: 205, z: 90, ry: 0,
      footprint: { hw: 1.8, hd: 1.4 }, obstacleR: 1.4
    }
  ],
  crossingMasts: [
    {
      id: 'lab-nord', label: 'Zebrastreifen-Warnmast LAB Nord',
      x: 11.5, z: 26.8, ry: 0, roadZ: 32, footprintR: 0.45
    },
    {
      id: 'lab-sued', label: 'Zebrastreifen-Warnmast LAB Sued',
      x: 13, z: 37.2, ry: Math.PI, roadZ: 32, footprintR: 0.45
    },
    {
      id: 'kirche-nord', label: 'Zebrastreifen-Warnmast Kirche Nord',
      x: 231.5, z: 52.8, ry: 0, roadZ: 58, footprintR: 0.45
    },
    {
      id: 'kirche-sued', label: 'Zebrastreifen-Warnmast Kirche Sued',
      x: 231.5, z: 63.2, ry: Math.PI, roadZ: 58, footprintR: 0.45
    }
  ]
};
export function trafoturmP44GlowAt(hour) {
  const night = ruralLightOnAt(hour);
  const C = TRAFOTURM_P44_CFG;
  return {
    lamp: night ? C.trafoturm.lampNight : C.trafoturm.lampDay,
    tube: night ? C.carport.tubeNight : C.carport.tubeDay,
    window: night ? C.regiomat.windowNight : C.regiomat.windowDay,
    warning: night ? C.mast.warnNight : C.mast.warnDay
  };
}
export function trafoturmP44WarnPulseAt(elapsed, index) {
  const t = Number(elapsed);
  const s = Number.isFinite(t) ? t : 0;
  const idx = Number(index);
  const i = Number.isFinite(idx) ? idx : 0;
  return 0.55 + 0.45 * Math.sin(s * TRAFOTURM_P44_CFG.mast.pulseSpeed - i * 1.7);
}
/* Trafoturm, Busdepot-Carport, 2 Regiomat-Haeuschen und 4
   Zebrastreifen-Warnmasten als EINE Gruppe: jedes Teil steht exakt
   auf heightAt (Standard: groundHeightAt), die Untergruppen tragen
   kind/id/x/z/groundY in ihren userData. Betriebslampe
   (isTrafoturmLamp), Leuchtstoff-Linsen (isCarportTube),
   Schaufenster (isRegiomatWindow) und Warnlinsen
   (isCrossingWarning) werden von updateTrafoturmP44 gesteuert. */
export function createTrafoturmP44(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = TRAFOTURM_P44_CFG;
  const L = TRAFOTURM_P44_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-trafoturm-p44';
  root.userData.isDynamicEffect = true;
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 12) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  /* ----- 1. Historischer Klinker-Trafoturm, 7,20 m ----- */
  const Tf = C.trafoturm;
  const turmGy = hAt(L.transformer.x, L.transformer.z);
  const turm = new THREE.Group();
  turm.name = 'trafoturm-p44';
  turm.position.set(L.transformer.x, turmGy, L.transformer.z);
  turm.rotation.y = L.transformer.ry || 0;
  turm.userData = {
    isTrafoturmP44: true, kind: 'transformer', id: L.transformer.id,
    label: L.transformer.label, x: L.transformer.x, z: L.transformer.z,
    ry: L.transformer.ry || 0, groundY: turmGy, roofTopY: Tf.roofTopY, turmTopY: Tf.turmTopY
  };
  root.add(turm);
  const sockelMat = stdMat(Tf.sockelColor, 0.92, 0.02);
  const klinkerMat = stdMat(Tf.klinkerColor, 0.88, 0.02);
  const roofMatT = stdMat(Tf.roofColor, 0.85, 0.05);
  const doorMat = stdMat(Tf.doorColor, 0.5, 0.5);
  const ventMat = stdMat(Tf.ventColor, 0.8, 0.1);
  const porcelainMat = stdMat(Tf.porcelainColor, 0.35, 0.1);
  const sockel = part(turm, Tf.sockelW, Tf.sockelH, Tf.sockelD, sockelMat, 0, Tf.sockelH / 2, 0);
  sockel.name = 'trafoturm-p44-sockel';
  const turmBodyH = Tf.turmTopY - Tf.sockelH;
  const turmBody = part(turm, Tf.turmW, turmBodyH, Tf.turmD, klinkerMat,
    0, Tf.sockelH + turmBodyH / 2, 0);
  turmBody.name = 'trafoturm-p44-turm';
  const eavesSlab = part(turm, Tf.turmW + 0.5, 0.14, Tf.turmD + 0.5, sockelMat,
    0, Tf.eavesSlabTopY - 0.07, 0);
  eavesSlab.name = 'trafoturm-p44-eaves';
  const hip = new THREE.Mesh(
    new THREE.ConeGeometry((Tf.turmW / 2) * Math.SQRT2, Tf.roofH, 4), roofMatT);
  hip.name = 'trafoturm-p44-hiproof';
  hip.position.set(0, Tf.turmTopY + Tf.roofH / 2, 0);
  hip.rotation.y = Math.PI / 4;
  hip.castShadow = true;
  hip.receiveShadow = true;
  turm.add(hip);
  const door = part(turm, Tf.doorW, Tf.doorH, 0.08, doorMat,
    0, Tf.doorBottomY + Tf.doorH / 2, Tf.turmD / 2 + 0.04);
  door.name = 'trafoturm-p44-door';
  const doorStep = part(turm, 1.4, Tf.doorBottomY, 0.55, sockelMat,
    0, Tf.doorBottomY / 2, Tf.sockelD / 2 + 0.27);
  doorStep.name = 'trafoturm-p44-doorstep';
  const handle = part(turm, 0.05, 0.22, 0.06, ventMat,
    Tf.doorW / 2 - 0.14, Tf.doorBottomY + 1.05, Tf.turmD / 2 + 0.1);
  handle.name = 'trafoturm-p44-doorhandle';
  [Tf.doorBottomY + 0.35, Tf.doorBottomY + Tf.doorH - 0.35].forEach((hy, hi) => {
    const hinge = part(turm, 0.05, 0.18, 0.05, ventMat,
      -Tf.doorW / 2 + 0.02, hy, Tf.turmD / 2 + 0.09);
    hinge.name = `trafoturm-p44-hinge-${hi}`;
  });
  for (const side of [-1, 1]) {
    const tag = side < 0 ? 'west' : 'ost';
    const vent = part(turm, 0.06, 0.9, 1.4, ventMat, side * (Tf.turmW / 2 + 0.03), 4.6, 0);
    vent.name = `trafoturm-p44-vent-${tag}`;
    for (let si = 0; si < 3; si++) {
      const slat = part(turm, 0.05, 0.09, 1.3, doorMat,
        side * (Tf.turmW / 2 + 0.06), 4.32 + si * 0.28, 0);
      slat.name = `trafoturm-p44-vent-${tag}-slat-${si}`;
      slat.castShadow = false;
    }
  }
  const warnBoard = part(turm, 0.74, 0.54, 0.04, stdMat(Tf.warnSignColor, 0.6, 0),
    Tf.doorW / 2 + 0.62, 1.7, Tf.turmD / 2 + 0.03);
  warnBoard.name = 'trafoturm-p44-warnsign-board';
  const warnFace = canvasPanel(0.66, 0.46, 512, 360, Tf.warnSignColor, (g2, Wp, Hp2) => {
    g2.fillStyle = '#f2c117';
    g2.fillRect(0, 0, Wp, Hp2);
    g2.strokeStyle = '#16181a';
    g2.lineWidth = 16;
    g2.strokeRect(12, 12, Wp - 24, Hp2 - 24);
    g2.fillStyle = '#16181a';
    g2.textAlign = 'center';
    g2.textBaseline = 'middle';
    g2.font = '900 74px "Red Hat Display", Arial, sans-serif';
    g2.fillText('HOCH-', Wp / 2, 108);
    g2.fillText('SPANNUNG', Wp / 2, 196);
    g2.font = '800 44px "Red Hat Display", Arial, sans-serif';
    g2.fillText('LEBEN GEFAHR', Wp / 2, 288);
  });
  warnFace.name = 'trafoturm-p44-warnsign';
  warnFace.position.set(Tf.doorW / 2 + 0.62, 1.7, Tf.turmD / 2 + 0.06);
  turm.add(warnFace);
  const lampHousing = part(turm, 0.24, 0.13, 0.12, ventMat, 0, Tf.lampY + 0.06, Tf.turmD / 2 + 0.06);
  lampHousing.name = 'trafoturm-p44-lamp-housing';
  const lampMat = new THREE.MeshStandardMaterial({
    color: 0x3a2f18, emissive: new THREE.Color(Tf.lampEmissive),
    emissiveIntensity: Tf.lampDay, roughness: 0.4, metalness: 0.05
  });
  const lampLens = part(turm, 0.17, 0.09, 0.05, lampMat, 0, Tf.lampY, Tf.turmD / 2 + 0.13);
  lampLens.name = 'trafoturm-p44-lamp';
  lampLens.userData = {
    isTrafoturmLamp: true, kind: 'transformerLamp', id: L.transformer.id,
    x: L.transformer.x, z: L.transformer.z, groundY: turmGy
  };
  lampLens.castShadow = false;
  for (let ii = 0; ii < 3; ii++) {
    const ix = -1.25 + ii * 1.25;
    const ins = new THREE.Group();
    ins.name = `trafoturm-p44-insulator-${ii}`;
    ins.position.set(ix, Tf.eavesSlabTopY, Tf.turmD / 2 + 0.12);
    ins.userData = {
      isTrafoturmP44: true, kind: 'insulator', id: `isolator-${ii}`,
      x: L.transformer.x + ix, z: L.transformer.z + Tf.turmD / 2 + 0.12, groundY: turmGy
    };
    turm.add(ins);
    const post = cyl(ins, 0.05, 0.06, 0.2, doorMat, 0, 0.1, 0, 10);
    post.name = `trafoturm-p44-insulator-${ii}-post`;
    const disc0 = cyl(ins, 0.11, 0.11, 0.07, porcelainMat, 0, 0.235, 0, 12);
    disc0.name = `trafoturm-p44-insulator-${ii}-disc0`;
    const stem = cyl(ins, 0.055, 0.055, 0.15, porcelainMat, 0, 0.345, 0, 10);
    stem.name = `trafoturm-p44-insulator-${ii}-stem`;
    const disc1 = cyl(ins, 0.11, 0.11, 0.07, porcelainMat, 0, 0.455, 0, 12);
    disc1.name = `trafoturm-p44-insulator-${ii}-disc1`;
    const pin = cyl(ins, 0.04, 0.04, 0.13, doorMat, 0, 0.555, 0, 8);
    pin.name = `trafoturm-p44-insulator-${ii}-pin`;
  }
  /* ----- 2. Busdepot- und Kommunal-Carport, Dach 3,60 m ----- */
  const Cp = C.carport;
  const carportGy = hAt(L.carport.x, L.carport.z);
  const carport = new THREE.Group();
  carport.name = 'busdepot-carport-p44';
  carport.position.set(L.carport.x, carportGy, L.carport.z);
  carport.rotation.y = L.carport.ry || 0;
  carport.userData = {
    isTrafoturmP44: true, kind: 'carport', id: L.carport.id, label: L.carport.label,
    x: L.carport.x, z: L.carport.z, ry: L.carport.ry || 0, groundY: carportGy,
    w: Cp.w, d: Cp.d, roofTopY: Cp.roofTopY
  };
  root.add(carport);
  const carSlabMat = stdMat(Cp.slabColor, 0.95, 0.02);
  const carRoofMat = stdMat(Cp.roofColor, 0.55, 0.55);
  const carPostMat = stdMat(Cp.postColor, 0.45, 0.6);
  const carBeamMat = stdMat(Cp.beamColor, 0.55, 0.4);
  const carSlab = part(carport, Cp.w + 0.4, 0.08, Cp.d + 0.4, carSlabMat, 0, 0.04, 0);
  carSlab.name = 'busdepot-carport-p44-slab';
  carSlab.castShadow = false;
  let carPostIdx = 0;
  for (const px of [-L.carport.postInsetX, L.carport.postInsetX]) {
    for (const pz of [-L.carport.postInsetZ, L.carport.postInsetZ]) {
      const post = cyl(carport, Cp.postR, Cp.postR, Cp.postH, carPostMat, px, Cp.postH / 2, pz, 12);
      post.name = `busdepot-carport-p44-post-${carPostIdx}`;
      carPostIdx++;
      const foot = cyl(carport, 0.16, 0.19, 0.14, carBeamMat, px, 0.07, pz, 12);
      foot.name = `busdepot-carport-p44-postfoot-${carPostIdx - 1}`;
    }
  }
  const carRoof = part(carport, Cp.w + 0.6, Cp.roofThick, Cp.d + 0.6, carRoofMat,
    0, Cp.roofTopY - Cp.roofThick / 2, 0);
  carRoof.name = 'busdepot-carport-p44-roof';
  for (const side of [-1, 1]) {
    const beamTag = side < 0 ? 'back' : 'front';
    const beam = part(carport, Cp.w, 0.24, 0.12, carBeamMat, 0, 3.3, side * (Cp.d / 2 - 0.1));
    beam.name = `busdepot-carport-p44-beam-${beamTag}`;
  }
  const backZ = -Cp.d / 2 + 0.12;
  const railTop = part(carport, Cp.w - 0.6, 0.12, 0.08, carBeamMat, 0, 3.05, backZ);
  railTop.name = 'busdepot-carport-p44-backrail-top';
  const railMid = part(carport, Cp.w - 0.6, 0.12, 0.08, carBeamMat, 0, 1.7, backZ);
  railMid.name = 'busdepot-carport-p44-backrail-mid';
  for (const mx of [-1.7, 1.7]) {
    const midPost = part(carport, 0.1, Cp.postH, 0.1, carPostMat, mx, Cp.postH / 2, backZ);
    midPost.name = `busdepot-carport-p44-backpost-${mx < 0 ? 'west' : 'ost'}`;
  }
  const braceLen = Math.hypot(3.4, 1.35);
  const braceAng = Math.atan2(1.35, 3.4);
  const braceDefs = [
    { x: -3.4, rz: braceAng }, { x: 0, rz: -braceAng }, { x: 3.4, rz: braceAng }
  ];
  braceDefs.forEach((bd, bi) => {
    const brace = part(carport, braceLen, 0.09, 0.06, carBeamMat, bd.x, 2.375, backZ);
    brace.rotation.z = bd.rz;
    brace.name = `busdepot-carport-p44-backbrace-${bi}`;
  });
  const tubeMatShared = new THREE.MeshStandardMaterial({
    color: 0x444038, emissive: new THREE.Color(Cp.tubeEmissive),
    emissiveIntensity: Cp.tubeDay, roughness: 0.5, metalness: 0.05
  });
  for (let ti = 0; ti < 2; ti++) {
    const tz = ti === 0 ? -1.4 : 1.4;
    const housing = part(carport, 2.4, 0.07, 0.24, carBeamMat, 0, Cp.tubeY, tz);
    housing.name = `busdepot-carport-p44-tube-${ti}-housing`;
    const lens = part(carport, 2.3, 0.05, 0.17, tubeMatShared, 0, Cp.tubeY - 0.045, tz);
    lens.name = `busdepot-carport-p44-tube-${ti}`;
    lens.userData = {
      isCarportTube: true, kind: 'carportTube', id: `balken-${ti}`,
      x: L.carport.x, z: L.carport.z + tz, groundY: carportGy
    };
    lens.castShadow = false;
    for (const hx of [-0.9, 0.9]) {
      const hangerH = (Cp.roofTopY - Cp.roofThick) - (Cp.tubeY + 0.035);
      const hanger = cyl(carport, 0.02, 0.02, hangerH, carBeamMat, hx,
        Cp.tubeY + 0.035 + hangerH / 2, tz, 8);
      hanger.name = `busdepot-carport-p44-tube-${ti}-hanger-${hx < 0 ? 'west' : 'ost'}`;
    }
  }
  /* ----- 3. Regiomat- und Milchtankstellen-Haeuschen, 2,55 m ----- */
  const Rg = C.regiomat;
  const woodMat = stdMat(Rg.woodColor, 0.85, 0);
  const woodDarkMat = stdMat(Rg.woodDarkColor, 0.88, 0);
  const hutRoofMat = stdMat(Rg.roofColor, 0.85, 0.05);
  const automatMat = stdMat(Rg.automatColor, 0.35, 0.7);
  const signBandMat = stdMat(Rg.signColor, 0.55, 0.05);
  const windowMatShared = new THREE.MeshStandardMaterial({
    color: 0x232a30, emissive: new THREE.Color(Rg.windowEmissive),
    emissiveIntensity: Rg.windowDay, roughness: 0.25, metalness: 0.1
  });
  const slopeLen = Math.hypot(Rg.roofHalfD, Rg.roofDrop);
  const slopeAng = Math.atan2(Rg.roofDrop, Rg.roofHalfD);
  const slopeMidY = (Rg.roofTopY + Rg.wallTopY) / 2;
  for (const def of L.regiomats) {
    const hutGy = hAt(def.x, def.z);
    const hut = new THREE.Group();
    hut.name = `regiomat-p44-${def.id}`;
    hut.position.set(def.x, hutGy, def.z);
    hut.rotation.y = def.ry || 0;
    hut.userData = {
      isTrafoturmP44: true, kind: 'regiomat', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: hutGy,
      hutW: Rg.hutW, hutD: Rg.hutD, roofTopY: Rg.roofTopY
    };
    root.add(hut);
    const hutSlab = part(hut, Rg.hutW + 0.2, 0.08, Rg.hutD + 0.2, HM.concreteDark, 0, 0.04, 0);
    hutSlab.name = `regiomat-p44-${def.id}-slab`;
    hutSlab.castShadow = false;
    let postIdx = 0;
    for (const px of [-Rg.hutW / 2 + 0.15, Rg.hutW / 2 - 0.15]) {
      for (const pz of [-Rg.hutD / 2 + 0.15, Rg.hutD / 2 - 0.15]) {
        const post = part(hut, 0.13, Rg.wallTopY, 0.13, woodDarkMat, px, Rg.wallTopY / 2, pz);
        post.name = `regiomat-p44-${def.id}-post-${postIdx}`;
        postIdx++;
      }
    }
    const backWall = part(hut, Rg.hutW - 0.3, Rg.wallTopY - 0.12, 0.07, woodMat,
      0, 0.08 + (Rg.wallTopY - 0.12) / 2, -Rg.hutD / 2 + 0.15);
    backWall.name = `regiomat-p44-${def.id}-backwall`;
    for (const by of [0.65, 1.3]) {
      const batten = part(hut, Rg.hutW - 0.26, 0.11, 0.04, woodDarkMat, 0, by, -Rg.hutD / 2 + 0.21);
      batten.name = `regiomat-p44-${def.id}-backbatten-${by < 1 ? 'unten' : 'oben'}`;
      batten.castShadow = false;
    }
    for (const side of [-1, 1]) {
      const sideTag = side < 0 ? 'west' : 'ost';
      const sideWall = part(hut, 0.07, Rg.wallTopY - 0.12, Rg.hutD - 0.3, woodMat,
        side * (Rg.hutW / 2 - 0.15), 0.08 + (Rg.wallTopY - 0.12) / 2, 0);
      sideWall.name = `regiomat-p44-${def.id}-sidewall-${sideTag}`;
    }
    for (const side of [-1, 1]) {
      const purlin = part(hut, Rg.hutW - 0.1, 0.12, 0.1, woodDarkMat, 0, Rg.wallTopY - 0.03, side * (Rg.hutD / 2 - 0.15));
      purlin.name = `regiomat-p44-${def.id}-purlin-${side < 0 ? 'nord' : 'sued'}`;
    }
    const frontBeam = part(hut, Rg.hutW - 0.1, 0.14, 0.1, woodDarkMat, 0, Rg.wallTopY - 0.12, Rg.hutD / 2 - 0.15);
    frontBeam.name = `regiomat-p44-${def.id}-frontbeam`;
    for (const side of [-1, 1]) {
      const roofTag = side < 0 ? 'nord' : 'sued';
      const topMidZ = side * (Rg.roofHalfD / 2);
      const nY = Math.cos(slopeAng);
      const nZ = side * Math.sin(slopeAng);
      const roofSlab = part(hut, Rg.hutW + 0.5, Rg.roofThick, slopeLen, hutRoofMat,
        0, slopeMidY - nY * (Rg.roofThick / 2), topMidZ - nZ * (Rg.roofThick / 2));
      roofSlab.rotation.x = side * slopeAng;
      roofSlab.name = `regiomat-p44-${def.id}-roof-${roofTag}`;
    }
    const ridge = part(hut, Rg.hutW + 0.5, 0.09, 0.22, woodDarkMat, 0, Rg.roofTopY - 0.045, 0);
    ridge.name = `regiomat-p44-${def.id}-ridge`;
    const automat = part(hut, 1.05, 1.82, 0.5, automatMat, 0.55, 0.08 + 0.91, -0.55);
    automat.name = `regiomat-p44-${def.id}-automat`;
    const autRoof = part(hut, 1.13, 0.06, 0.58, woodDarkMat, 0.55, 0.08 + 1.82 + 0.03, -0.55);
    autRoof.name = `regiomat-p44-${def.id}-automat-top`;
    const winH = Rg.windowTopY - Rg.windowBottomY;
    const winMesh = part(hut, 0.8, winH, 0.04, windowMatShared,
      0.55, Rg.windowBottomY + winH / 2, -0.55 + 0.25 + 0.02);
    winMesh.name = `regiomat-p44-${def.id}-automat-window`;
    winMesh.userData = {
      isRegiomatWindow: true, kind: 'regiomatWindow', id: def.id,
      x: def.x, z: def.z, groundY: hutGy
    };
    winMesh.castShadow = false;
    const coinPanel = part(hut, 0.34, 0.5, 0.03, stdMat(0x23272b, 0.6, 0.2), 0.55, 0.45, -0.28);
    coinPanel.name = `regiomat-p44-${def.id}-automat-panel`;
    coinPanel.castShadow = false;
    const tank = cyl(hut, 0.26, 0.26, 0.85, automatMat, -0.85, 0.08 + 0.425, -0.5, 16);
    tank.name = `regiomat-p44-${def.id}-milktank`;
    const tankLid = cyl(hut, 0.29, 0.29, 0.06, woodDarkMat, -0.85, 0.08 + 0.85 + 0.03, -0.5, 16);
    tankLid.name = `regiomat-p44-${def.id}-milktank-lid`;
    const signBand = part(hut, 2.6, 0.3, 0.05, signBandMat, 0, 1.83, Rg.hutD / 2 - 0.02);
    signBand.name = `regiomat-p44-${def.id}-signband`;
    const signFace = canvasPanel(2.5, 0.24, 1024, 128, Rg.signColor, (g2, Wp, Hp2) => {
      g2.fillStyle = '#2e7d46';
      g2.fillRect(0, 0, Wp, Hp2);
      g2.fillStyle = '#f5f2e6';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.font = '800 62px "Red Hat Display", Arial, sans-serif';
      g2.fillText('REGIOMAT · MILCH · EIER · HONIG', Wp / 2, Hp2 / 2 + 2);
    });
    signFace.name = `regiomat-p44-${def.id}-signband-face`;
    signFace.position.set(0, 1.83, Rg.hutD / 2 + 0.015);
    hut.add(signFace);
  }
  /* ----- 4. Zebrastreifen-Warnmasten, 3,35 m ----- */
  const Ms = C.mast;
  const mastMat = stdMat(Ms.mastColor, 0.5, 0.5);
  const signBoxMat = stdMat(Ms.signColor, 0.5, 0.1);
  const warnHousingMat = stdMat(0x23272b, 0.55, 0.3);
  const warningMaterials = [];
  L.crossingMasts.forEach((def, mi) => {
    const mastGy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = `crossing-mast-p44-${def.id}`;
    g.position.set(def.x, mastGy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isTrafoturmP44: true, kind: 'crossingMast', id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: mastGy,
      roadZ: def.roadZ, centreClearM: Math.abs(def.z - def.roadZ), height: Ms.height
    };
    root.add(g);
    const pad = part(g, 0.55, 0.06, 0.55, HM.concreteDark, 0, 0.03, 0);
    pad.name = `crossing-mast-p44-${def.id}-pad`;
    pad.castShadow = false;
    const flange = cyl(g, 0.15, 0.18, 0.09, mastMat, 0, 0.1, 0, 12);
    flange.name = `crossing-mast-p44-${def.id}-flange`;
    const pole = cyl(g, 0.055, 0.07, Ms.height, mastMat, 0, Ms.height / 2, 0, 12);
    pole.name = `crossing-mast-p44-${def.id}-mast`;
    const cap = cyl(g, 0.085, 0.085, 0.05, mastMat, 0, Ms.height - 0.025, 0, 12);
    cap.name = `crossing-mast-p44-${def.id}-cap`;
    const signH = Ms.signTopY - Ms.signBottomY;
    const signBox = part(g, Ms.signW, signH, 0.045, signBoxMat, 0,
      Ms.signBottomY + signH / 2, 0.045);
    signBox.name = `crossing-mast-p44-${def.id}-sign`;
    const signFace = canvasPanel(Ms.signW - 0.08, signH - 0.08, 512, 448, Ms.signColor, (g2, Wp, Hp2) => {
      g2.fillStyle = '#2456c8';
      g2.fillRect(0, 0, Wp, Hp2);
      g2.strokeStyle = '#f5f2e6';
      g2.lineWidth = 14;
      g2.strokeRect(16, 16, Wp - 32, Hp2 - 32);
      g2.fillStyle = '#f5f2e6';
      g2.beginPath();
      g2.arc(Wp / 2 + 30, 118, 34, 0, Math.PI * 2);
      g2.fill();
      g2.strokeStyle = '#f5f2e6';
      g2.lineWidth = 34;
      g2.lineCap = 'round';
      g2.beginPath();
      g2.moveTo(Wp / 2 + 16, 150);
      g2.lineTo(Wp / 2 - 16, 238);
      g2.lineTo(Wp / 2 - 62, 300);
      g2.moveTo(Wp / 2 - 16, 238);
      g2.lineTo(Wp / 2 + 52, 296);
      g2.moveTo(Wp / 2 + 8, 190);
      g2.lineTo(Wp / 2 - 64, 224);
      g2.moveTo(Wp / 2 + 4, 178);
      g2.lineTo(Wp / 2 + 66, 210);
      g2.stroke();
      g2.lineWidth = 22;
      g2.beginPath();
      g2.moveTo(Wp / 2 - 62, 300);
      g2.lineTo(Wp / 2 - 96, 352);
      g2.moveTo(Wp / 2 + 52, 296);
      g2.lineTo(Wp / 2 + 88, 348);
      g2.stroke();
    });
    signFace.name = `crossing-mast-p44-${def.id}-signface`;
    signFace.position.set(0, Ms.signBottomY + signH / 2, 0.072);
    g.add(signFace);
    const warnBox = part(g, 0.22, 0.24, 0.16, warnHousingMat, 0, 3.21, 0.08);
    warnBox.name = `crossing-mast-p44-${def.id}-warnbox`;
    const warnMat = new THREE.MeshStandardMaterial({
      color: 0x3a2f10, emissive: new THREE.Color(Ms.warnEmissive),
      emissiveIntensity: Ms.warnDay, roughness: 0.4, metalness: 0.05
    });
    warningMaterials.push(warnMat);
    const warnLens = part(g, 0.17, 0.19, 0.05, warnMat, 0, 3.21, 0.185);
    warnLens.name = `crossing-mast-p44-${def.id}-warnlens`;
    warnLens.userData = {
      isCrossingWarning: true, kind: 'crossingWarning', id: def.id,
      warnIndex: mi, x: def.x, z: def.z, groundY: mastGy
    };
    warnLens.castShadow = false;
  });
  root.userData.transformerCount = 1;
  root.userData.carportCount = 1;
  root.userData.regiomatCount = L.regiomats.length;
  root.userData.crossingMastCount = L.crossingMasts.length;
  root.userData.insulatorCount = 3;
  root.userData.carportTubeCount = 2;
  root.userData.carportPostCount = 4;
  root.userData.regiomatWindowCount = L.regiomats.length;
  root.userData.warningLensCount = L.crossingMasts.length;
  root.userData.warningMaterials = warningMaterials;
  root.userData.lampMaterial = lampMat;
  root.userData.tubeMaterial = tubeMatShared;
  root.userData.windowMaterial = windowMatShared;
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  return root;
}
/* Betriebslampe (0,25 tags / 2,2 abends-nachts), Leuchtstoffbalken
   (0,3 / 2,0), Regiomat-Schaufenster (0,25 / 1,9) folgen der Stunde;
   die 4 gelben Warnlinsen pulsieren sanft ueber elapsed
   (Faktor 0,10..1,0 je Mast phasenversetzt auf der Basis
   0,7 tags / 2,4 abends-nachts) - alles ueber reines emissive,
   0 neue PointLights. Ohne Baum: Zaehler 0, die Werte trotzdem
   als reine Regeln zurueckgegeben (NaN-sicher). */
export function updateTrafoturmP44(p44, hour, elapsed) {
  const glow = trafoturmP44GlowAt(hour);
  const t = Number(elapsed);
  const safeT = Number.isFinite(t) ? t : 0;
  let lamps = 0;
  let tubes = 0;
  let windows = 0;
  let warnings = 0;
  if (p44 && typeof p44.traverse === 'function') {
    p44.traverse((o) => {
      if (!o || !o.userData) return;
      if (o.userData.isTrafoturmLamp && o.material && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity = glow.lamp;
        lamps++;
      }
      if (o.userData.isCarportTube && o.material && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity = glow.tube;
        tubes++;
      }
      if (o.userData.isRegiomatWindow && o.material && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity = glow.window;
        windows++;
      }
      if (o.userData.isCrossingWarning && o.material && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity =
          glow.warning * trafoturmP44WarnPulseAt(safeT, o.userData.warnIndex || 0);
        warnings++;
      }
    });
  }
  return {
    lamps, tubes, windows, warnings,
    lampIntensity: glow.lamp, tubeIntensity: glow.tube,
    windowIntensity: glow.window, warningBaseIntensity: glow.warning,
    warningPulse: trafoturmP44WarnPulseAt(safeT, 0)
  };
}

/* ---- Grafik-Detail Pfeiler 43 (Web, echte 1:1-Proportionen):
   Niedersaechsischer Dorf-Maibaum (7,80 m), Dorffest-Holzpavillon
   (3,40 m) mit Grilltresen und Lichtergirlanden, 6 rote Ueberflur-
   Hydranten (0,95 m) und ueberdachte Wanderkarten-Tafel (2,45 m) als
   EINE Gruppe `hesepe-maibaum-p43` (userData.isDynamicEffect = true,
   0 neue PointLights, statisches Welt-Mesh-Budget unveraendert
   353 / 27 / 3985). Alle Teile stehen exakt auf heightAt(x, z)
   (Standard: groundHeightAt).
   Standorte (0 Ueberlappungen zu Bestand und Pfeilern 19-35):
   Dorffestwiese am suedlichen Dorfrand der Hauptstrasse: Maibaum bei
   (6, 86), Pavillon 14,0 m oestlich bei (20, 86) mit Front zum Baum;
   naechstes Haus 73,5 m, naechster Baum 75,3 m, naechster
   Pfeiler-Anker 34,4 m entfernt. Wanderkarte am suedlichen Dorfrand
   bei (32, 52), 15,6 m abseits des naechsten Pfeiler-Ankers und
   51,7 m abseits des naechsten Hauses, Front zur Hauptstrasse.
   Hydranten an freien Gehweg-/Strassenraendern, alle >= 4,5 m von
   der Fahrbahnmitte und ausserhalb des Asphalts: Hauptstrasse West
   (-64, 27,5; 4,5 m), Hauptstrasse suedlich (36, 38,5; 6,5 m),
   Hauptstrasse Ost (62, 26,5; 5,5 m), Im Rehhagen Nord (44, -58,5;
   5,5 m zur Achse z = -64), B68 suedlich (171,5, 262; 8,5 m zur
   Mitte x = 180), B218 oestlich (430, 132; 8,0 m zur Mitte z = 140). */
export const MAIBAUM_P43_CFG = {
  reference: { playerH: 1.75 },
  maibaum: {
    totalH: 7.8, sockelH: 0.65, sockelW: 2.2, sockelStepW: 1.65, sockelCapW: 1.2,
    trunkBottomY: 0.65, trunkTopY: 7.5, trunkH: 6.85, trunkR: 0.16, trunkSegments: 9,
    wreathY: 6.2, wreathR: 1.05, wreathTube: 0.16, wreathLeafBalls: 12, wreathLightCount: 16,
    armY: 5.55, armLen: 1.5, armCount: 4, shieldW: 0.36, shieldH: 0.46,
    tipY: 7.8, tipBallR: 0.17, tipBallCenterY: 7.61,
    ribbonCount: 8, ribbonW: 0.14, ribbonLen: 0.85,
    wreathLightDayIntensity: 0.25, wreathLightNightIntensity: 2.2,
    stoneColor: 0x9a9484, stoneDarkColor: 0x7d786a,
    trunkWhite: 0xf2ead8, trunkBlue: 0x2e5aa8,
    leafColor: 0x3d6b35, leafDarkColor: 0x2e5228, goldColor: 0xd9a41e,
    guildColors: [0xc23b2e, 0x2e6bc2, 0xe0a51e, 0x3f8a4a],
    ribbonColors: [0xf2ead8, 0x2e5aa8, 0xc23b2e, 0xe0a51e]
  },
  pavillon: {
    totalH: 3.4, ridgeY: 3.4, eaveY: 2.65, underRoofY: 2.65,
    widthM: 5.4, depthM: 4.4, roofLenM: 6.0, roofRunM: 2.5, roofRiseM: 0.75,
    roofSlopeM: 2.61, roofAngleRad: 0.2915, roofThickM: 0.09,
    deckW: 5.6, deckD: 4.6, deckTopY: 0.08,
    postCount: 6, postSize: 0.18, postBottomY: 0.08, postTopY: 2.65,
    counterW: 3.6, counterD: 0.7, counterBaseH: 0.97, counterTopY: 1.05, counterZ: 1.55,
    grillW: 1.1, grillD: 0.6,
    benchLen: 2.6, benchSeatTopY: 0.54, benchCount: 2,
    garlandY: 2.55, garlandSagM: 0.28, garlandBulbsPerSpan: 9, garlandCount: 2,
    garlandDayIntensity: 0.3, garlandNightIntensity: 2.3,
    woodColor: 0x8a6a3d, woodDarkColor: 0x6b4f2a, roofColor: 0xa83c2a,
    brickColor: 0xa86a52, deckColor: 0x9a8f7a, darkMetalColor: 0x2b2f2c
  },
  hydrant: {
    totalH: 0.95, flangeR: 0.19, flangeH: 0.12,
    bodyR: 0.14, bodyBottomY: 0.12, bodyTopY: 0.67, bandY: 0.5, bandH: 0.09,
    capR: 0.165, capBottomY: 0.67, capTopY: 0.82, domeR: 0.15, domeCenterY: 0.83,
    nutTopY: 0.95, color: 0xc1271b, capColor: 0x8f1d14, bandColor: 0xe8e2cc
  },
  wander: {
    totalH: 2.45, ridgeY: 2.45, eaveY: 2.12,
    boardW: 2.2, boardH: 1.15, boardBottomY: 0.95, boardTopY: 2.1,
    panelW: 2.0, panelH: 0.95, panelCenterY: 1.525,
    postW: 0.14, postX: 0.95,
    roofLenM: 2.7, roofSlopeM: 0.92, roofAngleRad: 0.3666,
    stripW: 2.0, stripH: 0.09, stripY: 1.0,
    stripDayIntensity: 0.3, stripNightIntensity: 2.1,
    panelDayIntensity: 0.35, panelNightIntensity: 1.6,
    woodColor: 0x6b4f2a, roofColor: 0x5d4a3a, frameColor: 0x2b2f2c
  }
};
export const MAIBAUM_P43_LAYOUT = {
  maibaum: {
    id: 'dorf-maibaum', label: 'Niedersaechsischer Dorf-Maibaum',
    x: 6, z: 86, ry: 0, footprintR: 2.0
  },
  pavillon: {
    id: 'dorffest-pavillon', label: 'Dorffest-Holzpavillon mit Grilltresen',
    x: 20, z: 86, ry: Math.PI / 2, footprintR: 3.5,
    benches: [
      { id: 'festbank-west', dx: -1.35, dz: -0.8 },
      { id: 'festbank-ost', dx: 1.35, dz: -1.65 }
    ]
  },
  hydrants: [
    { id: 'haupt-west', label: 'Ueberflurhydrant Hauptstrasse West', road: 'Hauptstrasse', x: -64, z: 27.5, ry: 0, footprintR: 0.45 },
    { id: 'haupt-sued', label: 'Ueberflurhydrant Hauptstrasse Sued', road: 'Hauptstrasse', x: 36, z: 38.5, ry: Math.PI, footprintR: 0.45 },
    { id: 'haupt-ost', label: 'Ueberflurhydrant Hauptstrasse Ost', road: 'Hauptstrasse', x: 62, z: 26.5, ry: 0, footprintR: 0.45 },
    { id: 'rehhagen-nord', label: 'Ueberflurhydrant Im Rehhagen Nord', road: 'Im Rehhagen', x: 44, z: -58.5, ry: Math.PI, footprintR: 0.45 },
    { id: 'b68-sued', label: 'Ueberflurhydrant B68 Suedabschnitt', road: 'B68', x: 171.5, z: 262, ry: Math.PI / 2, footprintR: 0.45 },
    { id: 'b218-ost', label: 'Ueberflurhydrant B218 Ostabschnitt', road: 'B218', x: 430, z: 132, ry: 0, footprintR: 0.45 }
  ],
  wander: {
    id: 'wanderkarte', label: 'Wanderkarte Teutoburger Wald / Wiehengebirge',
    titleLines: ['TEUTOBURGER WALD', 'WIEHENGEBIRGE'], sub: 'AB DORFMITTE · FELDWEG · WALDRAND',
    x: 32, z: 52, ry: Math.PI, footprintR: 1.5
  }
};
export function maibaumP43WreathIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? MAIBAUM_P43_CFG.maibaum.wreathLightNightIntensity
    : MAIBAUM_P43_CFG.maibaum.wreathLightDayIntensity;
}
export function maibaumP43GarlandIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? MAIBAUM_P43_CFG.pavillon.garlandNightIntensity
    : MAIBAUM_P43_CFG.pavillon.garlandDayIntensity;
}
export function maibaumP43WanderStripIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? MAIBAUM_P43_CFG.wander.stripNightIntensity
    : MAIBAUM_P43_CFG.wander.stripDayIntensity;
}
export function maibaumP43WanderPanelIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? MAIBAUM_P43_CFG.wander.panelNightIntensity
    : MAIBAUM_P43_CFG.wander.panelDayIntensity;
}
/* Alle Teile als EINE Gruppe `hesepe-maibaum-p43`
   (userData.isDynamicEffect = true, 0 neue PointLights): der
   Maibaum mit gestuftem Steinsockel (0,65 m), weiss-blau geringeltem
   Stamm (0,65..7,50 m), Maikranz (6,20 m), 4 Zunft-Auslegern,
   flatternden Baendern und goldener Spitze (7,80 m); der
   Dorffest-Pavillon mit 6 Holzpfosten, rotem Satteldach
   (2,65..3,40 m), Grill-/Ausschank-Tresen, 2 Lichtergirlanden
   (2,55 m) und 2 Festbaenken; die 6 Hydranten (0,95 m); und die
   Wanderkarte (2,45 m). Jede Untergruppe steht exakt auf
   heightAt(x, z) (Standard: groundHeightAt); Kranzlicht,
   Girlanden, Wanderstreifen und -tafel werden von
   updateMaibaumP43 nur ueber emissiveIntensity und die Baender
   ueber sanftes Wiegen gesteuert. */
export function createMaibaumP43(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = MAIBAUM_P43_CFG;
  const L = MAIBAUM_P43_LAYOUT;
  const M = C.maibaum;
  const root = new THREE.Group();
  root.name = 'hesepe-maibaum-p43';
  root.userData.isDynamicEffect = true;
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 14) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    m.receiveShadow = true;
    parent.add(m);
    return m;
  };
  const beamBetween = (parent, ax, ay, az, bx, by, bz, thick, mat, name) => {
    const a = new THREE.Vector3(ax, ay, az);
    const b = new THREE.Vector3(bx, by, bz);
    const len = a.distanceTo(b);
    const m = new THREE.Mesh(new THREE.BoxGeometry(thick, len, thick), mat);
    m.position.copy(a).add(b).multiplyScalar(0.5);
    m.quaternion.setFromUnitVectors(
      new THREE.Vector3(0, 1, 0), b.clone().sub(a).normalize());
    m.castShadow = true;
    if (name) m.name = name;
    parent.add(m);
    return m;
  };
  const woodMat = stdMat(0x8a6a3d, 0.85, 0);
  const woodDarkMat = stdMat(0x6b4f2a, 0.88, 0);
  /* ----- Niedersaechsischer Dorf-Maibaum (7,80 m) ----- */
  const mDef = L.maibaum;
  const mGy = hAt(mDef.x, mDef.z);
  const tree = new THREE.Group();
  tree.name = 'maibaum-p43';
  tree.position.set(mDef.x, mGy, mDef.z);
  tree.rotation.y = mDef.ry || 0;
  tree.userData = {
    isMaibaumP43Part: true, kind: 'maibaum', id: mDef.id, label: mDef.label,
    x: mDef.x, z: mDef.z, ry: mDef.ry || 0, groundY: mGy,
    totalH: M.totalH, sockelH: M.sockelH, wreathY: M.wreathY,
    armY: M.armY, tipY: M.tipY, footprintR: mDef.footprintR
  };
  root.add(tree);
  const stoneMat = stdMat(M.stoneColor, 0.95, 0);
  const stoneDarkMat = stdMat(M.stoneDarkColor, 0.95, 0);
  const sockelSteps = [
    { w: M.sockelW, bottomY: 0, topY: 0.22, mat: stoneDarkMat },
    { w: M.sockelStepW, bottomY: 0.22, topY: 0.44, mat: stoneMat },
    { w: M.sockelCapW, bottomY: 0.44, topY: M.sockelH, mat: stoneDarkMat }
  ];
  sockelSteps.forEach((st, i) => {
    const s = part(tree, st.w, st.topY - st.bottomY, st.w, st.mat,
      0, (st.bottomY + st.topY) / 2, 0);
    s.name = `maibaum-sockel-stufe-${i + 1}`;
    s.userData = {
      isMaibaumP43Part: true, kind: 'sockelStufe', id: `stufe-${i + 1}`,
      widthM: st.w, bottomY: st.bottomY, topY: st.topY
    };
  });
  const trunkWhiteMat = stdMat(M.trunkWhite, 0.6, 0);
  const trunkBlueMat = stdMat(M.trunkBlue, 0.6, 0);
  const segH = M.trunkH / M.trunkSegments;
  for (let i = 0; i < M.trunkSegments; i++) {
    const bottomY = M.trunkBottomY + i * segH;
    const seg = cyl(tree, M.trunkR, M.trunkR, segH,
      i % 2 === 0 ? trunkWhiteMat : trunkBlueMat, 0, bottomY + segH / 2, 0);
    seg.name = `maibaum-stamm-segment-${i + 1}`;
    seg.userData = {
      isMaibaumP43Part: true, kind: 'stammSegment', id: `segment-${i + 1}`,
      index: i, bottomY, topY: bottomY + segH, color: i % 2 === 0 ? 'weiss' : 'blau'
    };
  }
  const goldMat = new THREE.MeshStandardMaterial({
    color: M.goldColor, roughness: 0.3, metalness: 0.85
  });
  const collar = cyl(tree, 0.21, 0.21, 0.14, goldMat, 0, M.trunkTopY - 0.07, 0);
  collar.name = 'maibaum-goldkranz';
  collar.userData = {
    isMaibaumP43Part: true, kind: 'goldring', id: 'ring',
    bottomY: M.trunkTopY - 0.14, topY: M.trunkTopY
  };
  const tipBall = new THREE.Mesh(new THREE.SphereGeometry(M.tipBallR, 18, 14), goldMat);
  tipBall.name = 'maibaum-goldkugel';
  tipBall.position.set(0, M.tipBallCenterY, 0);
  tipBall.castShadow = true;
  tipBall.userData = {
    isMaibaumP43Part: true, kind: 'goldspitze', id: 'kugel',
    centerY: M.tipBallCenterY, topY: M.tipBallCenterY + M.tipBallR
  };
  tree.add(tipBall);
  const spike = new THREE.Mesh(new THREE.ConeGeometry(0.055, 0.2, 10), goldMat);
  spike.name = 'maibaum-spitze';
  spike.position.set(0, M.tipY - 0.1, 0);
  spike.castShadow = true;
  spike.userData = {
    isMaibaumP43Part: true, kind: 'goldspitze', id: 'spitze',
    bottomY: M.tipY - 0.2, topY: M.tipY
  };
  tree.add(spike);
  const leafMat = stdMat(M.leafColor, 0.9, 0);
  const leafDarkMat = stdMat(M.leafDarkColor, 0.9, 0);
  const wreath = new THREE.Mesh(
    new THREE.TorusGeometry(M.wreathR, M.wreathTube, 10, 36), leafDarkMat);
  wreath.name = 'maibaum-kranz';
  wreath.rotation.x = Math.PI / 2;
  wreath.position.y = M.wreathY;
  wreath.castShadow = true;
  wreath.userData = {
    isMaibaumP43Part: true, kind: 'maikranz', id: 'kranz',
    y: M.wreathY, radiusM: M.wreathR, tubeM: M.wreathTube
  };
  tree.add(wreath);
  for (let i = 0; i < M.wreathLeafBalls; i++) {
    const a = (i / M.wreathLeafBalls) * Math.PI * 2;
    const ball = new THREE.Mesh(new THREE.SphereGeometry(0.2, 10, 8),
      i % 2 === 0 ? leafMat : leafDarkMat);
    ball.name = `maibaum-kranzblatt-${i + 1}`;
    ball.position.set(Math.cos(a) * M.wreathR, M.wreathY, Math.sin(a) * M.wreathR);
    ball.scale.set(1, 0.78, 1);
    ball.castShadow = true;
    ball.userData = {
      isMaibaumP43Part: true, kind: 'kranzblatt', id: `blatt-${i + 1}`, y: M.wreathY
    };
    tree.add(ball);
  }
  const wreathLightMat = new THREE.MeshStandardMaterial({
    color: 0xffd9a0, emissive: 0xffb45e,
    emissiveIntensity: M.wreathLightDayIntensity, roughness: 0.4, metalness: 0
  });
  const bulbGeo = new THREE.SphereGeometry(0.055, 8, 6);
  for (let i = 0; i < M.wreathLightCount; i++) {
    const a = (i / M.wreathLightCount) * Math.PI * 2;
    const bulb = new THREE.Mesh(bulbGeo, wreathLightMat);
    bulb.name = `maibaum-kranzlicht-${i + 1}`;
    bulb.position.set(Math.cos(a) * (M.wreathR + 0.17), M.wreathY, Math.sin(a) * (M.wreathR + 0.17));
    bulb.userData = {
      isMaibaumP43Part: true, isMaibaumWreathLight: true, kind: 'kranzlicht',
      id: `licht-${i + 1}`, index: i, y: M.wreathY
    };
    tree.add(bulb);
  }
  for (let i = 0; i < M.armCount; i++) {
    const a = Math.PI / 4 + i * (Math.PI / 2);
    const armG = new THREE.Group();
    armG.name = `maibaum-ausleger-${i + 1}`;
    armG.rotation.y = -a;
    armG.userData = {
      isMaibaumP43Part: true, kind: 'zunftAusleger', id: `ausleger-${i + 1}`,
      guildIndex: i, angleRad: a, y: M.armY, lenM: M.armLen,
      guildColor: M.guildColors[i]
    };
    tree.add(armG);
    const arm = part(armG, M.armLen, 0.09, 0.09, woodDarkMat,
      M.trunkR + M.armLen / 2, M.armY, 0);
    arm.name = `maibaum-ausleger-${i + 1}-balken`;
    beamBetween(armG, 0.08, M.armY - 0.68, 0,
      M.trunkR + M.armLen * 0.62, M.armY - 0.03, 0, 0.05, woodDarkMat,
      `maibaum-ausleger-${i + 1}-strebe`);
    const endX = M.trunkR + M.armLen - 0.06;
    part(armG, 0.05, 0.22, 0.05, woodDarkMat, endX, M.armY - 0.15, 0)
      .name = `maibaum-ausleger-${i + 1}-haenger`;
    const shieldMat = stdMat(M.guildColors[i], 0.6, 0.05);
    const shield = part(armG, M.shieldW, M.shieldH, 0.05, shieldMat,
      endX, M.armY - 0.26 - M.shieldH / 2, 0);
    shield.name = `maibaum-zunftschild-${i + 1}`;
    shield.userData = {
      isMaibaumP43Part: true, kind: 'zunftSchild', id: `schild-${i + 1}`,
      guildIndex: i, topY: M.armY - 0.26, bottomY: M.armY - 0.26 - M.shieldH
    };
  }
  const ribbonGeo = new THREE.PlaneGeometry(M.ribbonW, M.ribbonLen);
  ribbonGeo.translate(0, -M.ribbonLen / 2, 0);
  const ribbonMats = M.ribbonColors.map((c) => new THREE.MeshStandardMaterial({
    color: c, roughness: 0.7, metalness: 0, side: THREE.DoubleSide
  }));
  for (let i = 0; i < M.ribbonCount; i++) {
    const a = i * (Math.PI / 4);
    const pivot = new THREE.Group();
    pivot.name = `maibaum-band-${i + 1}`;
    pivot.position.set(Math.cos(a) * (M.wreathR + 0.13), M.wreathY - 0.06, Math.sin(a) * (M.wreathR + 0.13));
    const baseRy = Math.PI / 2 - a;
    pivot.rotation.y = baseRy;
    pivot.userData = {
      isMaibaumP43Part: true, isMaibaumRibbon: true, kind: 'kranzband',
      id: `band-${i + 1}`, index: i, phase: i * 0.83, baseRy,
      lenM: M.ribbonLen, topY: M.wreathY - 0.06
    };
    const cloth = new THREE.Mesh(ribbonGeo, ribbonMats[i % ribbonMats.length]);
    cloth.name = `maibaum-band-${i + 1}-tuch`;
    cloth.castShadow = false;
    pivot.add(cloth);
    tree.add(pivot);
  }
  /* ----- Dorffest-Holzpavillon (3,40 m) ----- */
  const P = C.pavillon;
  const pDef = L.pavillon;
  const pGy = hAt(pDef.x, pDef.z);
  const pav = new THREE.Group();
  pav.name = 'festpavillon-p43';
  pav.position.set(pDef.x, pGy, pDef.z);
  pav.rotation.y = pDef.ry || 0;
  pav.userData = {
    isMaibaumP43Part: true, kind: 'festpavillon', id: pDef.id, label: pDef.label,
    x: pDef.x, z: pDef.z, ry: pDef.ry || 0, groundY: pGy,
    totalH: P.totalH, ridgeY: P.ridgeY, eaveY: P.eaveY, footprintR: pDef.footprintR
  };
  root.add(pav);
  const roofMat = stdMat(P.roofColor, 0.75, 0);
  const brickMat = stdMat(P.brickColor, 0.95, 0);
  const deckMat = stdMat(P.deckColor, 0.98, 0);
  const darkMetalMat = stdMat(P.darkMetalColor, 0.6, 0.4);
  const steelMat = stdMat(0xb8bcc2, 0.35, 0.85);
  const deck = part(pav, P.deckW, P.deckTopY, P.deckD, deckMat, 0, P.deckTopY / 2, 0);
  deck.name = 'festpavillon-deck';
  deck.castShadow = false;
  deck.userData = {
    isMaibaumP43Part: true, kind: 'deck', id: 'deck',
    topY: P.deckTopY, w: P.deckW, d: P.deckD
  };
  let postN = 0;
  for (const px of [-2.5, 0, 2.5]) {
    for (const pz of [-2.0, 2.0]) {
      postN++;
      const postH = P.postTopY - P.postBottomY;
      const post = part(pav, P.postSize, postH, P.postSize, woodMat,
        px, P.postBottomY + postH / 2, pz);
      post.name = `festpavillon-pfosten-${postN}`;
      post.userData = {
        isMaibaumP43Part: true, kind: 'pfosten', id: `pfosten-${postN}`,
        bottomY: P.postBottomY, topY: P.postTopY, x: px, z: pz
      };
    }
  }
  for (const side of [-1, 1]) {
    const fascia = part(pav, P.widthM, 0.16, 0.1, woodDarkMat,
      0, P.underRoofY - 0.08, side * 2.0);
    fascia.name = side < 0 ? 'festpavillon-traufbalken-vorn' : 'festpavillon-traufbalken-hinten';
    fascia.userData = {
      isMaibaumP43Part: true, kind: 'traufbalken', id: side < 0 ? 'vorn' : 'hinten',
      topY: P.underRoofY, y: P.underRoofY - 0.08
    };
  }
  for (const side of [-1, 1]) {
    const slab = part(pav, P.roofLenM, P.roofThickM, P.roofSlopeM, roofMat,
      0, (P.eaveY + P.ridgeY) / 2 + 0.045, side * (P.roofRunM / 2));
    slab.rotation.x = side * P.roofAngleRad;
    slab.name = side < 0 ? 'festpavillon-dach-nord' : 'festpavillon-dach-sued';
    slab.userData = {
      isMaibaumP43Part: true, kind: 'dachflaeche', id: side < 0 ? 'nord' : 'sued',
      eaveY: P.eaveY, ridgeY: P.ridgeY, centerY: slab.position.y,
      angleRad: P.roofAngleRad, slopeM: P.roofSlopeM
    };
  }
  const ridgeBeam = part(pav, P.roofLenM + 0.1, 0.1, 0.18, woodDarkMat, 0, P.ridgeY - 0.05, 0);
  ridgeBeam.name = 'festpavillon-firstbalken';
  ridgeBeam.userData = {
    isMaibaumP43Part: true, kind: 'firstbalken', id: 'first', topY: P.ridgeY
  };
  const counterBaseH = P.counterTopY - 0.08 - P.deckTopY;
  const counterBase = part(pav, P.counterW, counterBaseH, P.counterD, brickMat,
    0, P.deckTopY + counterBaseH / 2, P.counterZ);
  counterBase.name = 'festpavillon-grilltresen';
  counterBase.userData = {
    isMaibaumP43Part: true, kind: 'grillTresen', id: 'tresen',
    topY: P.counterTopY, w: P.counterW, d: P.counterD
  };
  const counterTop = part(pav, P.counterW + 0.2, 0.08, P.counterD + 0.2, woodMat,
    0, P.counterTopY - 0.04, P.counterZ);
  counterTop.name = 'festpavillon-tresenplatte';
  const grill = part(pav, P.grillW, 0.16, P.grillD, darkMetalMat,
    -1.05, P.counterTopY + 0.08, P.counterZ);
  grill.name = 'festpavillon-grill';
  grill.userData = {
    isMaibaumP43Part: true, kind: 'grill', id: 'grill',
    topY: P.counterTopY + 0.16, w: P.grillW, d: P.grillD
  };
  for (let i = 0; i < 3; i++) {
    const bar = part(pav, P.grillW - 0.1, 0.03, 0.07, steelMat,
      -1.05, P.counterTopY + 0.175, P.counterZ - 0.18 + i * 0.18);
    bar.name = 'festpavillon-grillrost';
    bar.castShadow = false;
  }
  const chimney = cyl(pav, 0.09, 0.09, 0.55, darkMetalMat,
    -1.05, P.counterTopY + 0.16 + 0.275, P.counterZ + 0.15);
  chimney.name = 'festpavillon-grillkamin';
  chimney.userData = {
    isMaibaumP43Part: true, kind: 'grillkamin', id: 'kamin',
    topY: P.counterTopY + 0.16 + 0.55
  };
  for (const tx of [0.85, 1.2]) {
    const tap = cyl(pav, 0.035, 0.035, 0.34, steelMat,
      tx, P.counterTopY + 0.17, P.counterZ + 0.18, 10);
    tap.name = 'festpavillon-zapfsauela';
    tap.userData = {
      isMaibaumP43Part: true, kind: 'zapfsaeule', id: `tap-${tx}`,
      topY: P.counterTopY + 0.34
    };
  }
  for (const bDef of pDef.benches) {
    const bench = new THREE.Group();
    bench.name = `festpavillon-${bDef.id}`;
    bench.position.set(bDef.dx, 0, bDef.dz);
    bench.userData = {
      isMaibaumP43Part: true, kind: 'festbank', id: bDef.id,
      x: pDef.x + bDef.dz, z: pDef.z - bDef.dx, groundY: pGy,
      seatTopY: P.benchSeatTopY, lenM: P.benchLen
    };
    pav.add(bench);
    const seat = part(bench, P.benchLen, 0.07, 0.42, woodMat,
      0, P.benchSeatTopY - 0.035, 0);
    seat.name = `festpavillon-${bDef.id}-sitz`;
    const legH = P.benchSeatTopY - 0.07 - P.deckTopY;
    for (const lx of [-1, 1]) {
      const leg = part(bench, 0.1, legH, 0.34, woodDarkMat,
        lx * (P.benchLen / 2 - 0.25), P.deckTopY + legH / 2, 0);
      leg.name = `festpavillon-${bDef.id}-beine`;
    }
  }
  const garlandMat = new THREE.MeshStandardMaterial({
    color: 0xffd9a0, emissive: 0xffb45e,
    emissiveIntensity: P.garlandDayIntensity, roughness: 0.4, metalness: 0
  });
  const wireMat = stdMat(0x2b2f2c, 0.7, 0.2);
  const garlandBulbGeo = new THREE.SphereGeometry(0.045, 8, 6);
  const spans = [
    { id: 'west', x0: -2.5, x1: 0 },
    { id: 'ost', x0: 0, x1: 2.5 }
  ];
  for (const span of spans) {
    const pts = [];
    for (let i = 0; i < P.garlandBulbsPerSpan; i++) {
      const t = P.garlandBulbsPerSpan > 1 ? i / (P.garlandBulbsPerSpan - 1) : 0;
      const bx = span.x0 + (span.x1 - span.x0) * t;
      const by = P.garlandY - Math.sin(Math.PI * t) * P.garlandSagM;
      pts.push([bx, by, -2.08]);
      const bulb = new THREE.Mesh(garlandBulbGeo, garlandMat);
      bulb.name = `festpavillon-girlande-${span.id}-birne-${i + 1}`;
      bulb.position.set(bx, by, -2.08);
      bulb.userData = {
        isMaibaumP43Part: true, isMaibaumGarlandBulb: true, kind: 'girlandenBirne',
        garlandId: span.id, id: `birne-${i + 1}`, index: i, y: by, spanTopY: P.garlandY
      };
      pav.add(bulb);
    }
    for (let i = 0; i < pts.length - 1; i++) {
      beamBetween(pav, pts[i][0], pts[i][1], pts[i][2],
        pts[i + 1][0], pts[i + 1][1], pts[i + 1][2], 0.018, wireMat,
        `festpavillon-girlande-${span.id}-draht-${i + 1}`);
    }
  }
  /* ----- 6 rote Ueberflur-Hydranten (0,95 m) ----- */
  const H = C.hydrant;
  const hydrantGroundY = [];
  const redMat = stdMat(H.color, 0.45, 0.25);
  const capMat = stdMat(H.capColor, 0.5, 0.25);
  const bandMat = stdMat(H.bandColor, 0.5, 0.1);
  for (const def of L.hydrants) {
    const gy = hAt(def.x, def.z);
    hydrantGroundY.push(gy);
    const g = new THREE.Group();
    g.name = `hydrant-p43-${def.id}`;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isMaibaumP43Part: true, kind: 'hydrant', id: def.id, label: def.label,
      road: def.road, x: def.x, z: def.z, ry: def.ry || 0, groundY: gy,
      totalH: H.totalH, footprintR: def.footprintR
    };
    root.add(g);
    const flange = cyl(g, H.flangeR, H.flangeR, H.flangeH, capMat, 0, H.flangeH / 2, 0, 16);
    flange.name = `hydrant-p43-${def.id}-flansch`;
    flange.userData = {
      isMaibaumP43Part: true, kind: 'flansch', id: def.id, topY: H.flangeH
    };
    const bodyH = H.bodyTopY - H.bodyBottomY;
    const body = cyl(g, H.bodyR, H.bodyR, bodyH, redMat,
      0, H.bodyBottomY + bodyH / 2, 0, 16);
    body.name = `hydrant-p43-${def.id}-koerper`;
    body.userData = {
      isMaibaumP43Part: true, kind: 'koerper', id: def.id,
      bottomY: H.bodyBottomY, topY: H.bodyTopY
    };
    const band = cyl(g, H.bodyR + 0.008, H.bodyR + 0.008, H.bandH, bandMat, 0, H.bandY, 0, 16);
    band.name = `hydrant-p43-${def.id}-reflexband`;
    band.userData = {
      isMaibaumP43Part: true, kind: 'reflexband', id: def.id, centerY: H.bandY
    };
    const capH = H.capTopY - H.capBottomY;
    const cap = cyl(g, H.capR, H.capR, capH, capMat,
      0, H.capBottomY + capH / 2, 0, 16);
    cap.name = `hydrant-p43-${def.id}-kappe`;
    cap.userData = {
      isMaibaumP43Part: true, kind: 'kappe', id: def.id,
      bottomY: H.capBottomY, topY: H.capTopY
    };
    const dome = new THREE.Mesh(new THREE.SphereGeometry(H.domeR, 14, 10), redMat);
    dome.name = `hydrant-p43-${def.id}-kuppel`;
    dome.position.set(0, H.domeCenterY, 0);
    dome.scale.set(1, 0.7, 1);
    dome.castShadow = true;
    dome.userData = {
      isMaibaumP43Part: true, kind: 'kuppel', id: def.id,
      centerY: H.domeCenterY, topY: H.domeCenterY + H.domeR * 0.7
    };
    g.add(dome);
    const nut = cyl(g, 0.05, 0.05, 0.07, capMat, 0, H.nutTopY - 0.035, 0, 6);
    nut.name = `hydrant-p43-${def.id}-mutter`;
    nut.userData = {
      isMaibaumP43Part: true, kind: 'mutter', id: def.id, topY: H.nutTopY
    };
    const outlets = [
      { tag: 'vorn', x: 0, z: H.bodyR + 0.05, rx: Math.PI / 2, rz: 0 },
      { tag: 'hinten', x: 0, z: -(H.bodyR + 0.05), rx: Math.PI / 2, rz: 0 },
      { tag: 'seite-west', x: -(H.bodyR + 0.04), z: 0, rx: 0, rz: Math.PI / 2 },
      { tag: 'seite-ost', x: H.bodyR + 0.04, z: 0, rx: 0, rz: Math.PI / 2 }
    ];
    for (const oc of outlets) {
      const out = cyl(g, 0.055, 0.055, 0.16, capMat, oc.x, 0.45, oc.z, 10);
      out.rotation.x = oc.rx;
      out.rotation.z = oc.rz;
      out.name = `hydrant-p43-${def.id}-abgang-${oc.tag}`;
      out.userData = {
        isMaibaumP43Part: true, kind: 'abgang', id: def.id, side: oc.tag, y: 0.45
      };
    }
  }
  /* ----- Ueberdachte Wanderkarten-Tafel (2,45 m) ----- */
  const Wd = C.wander;
  const wDef = L.wander;
  const wGy = hAt(wDef.x, wDef.z);
  const board = new THREE.Group();
  board.name = 'wanderkarte-p43';
  board.position.set(wDef.x, wGy, wDef.z);
  board.rotation.y = wDef.ry || 0;
  board.userData = {
    isMaibaumP43Part: true, kind: 'wanderkarte', id: wDef.id, label: wDef.label,
    text: wDef.titleLines.join(' / '), sub: wDef.sub,
    x: wDef.x, z: wDef.z, ry: wDef.ry || 0, groundY: wGy,
    totalH: Wd.totalH, footprintR: wDef.footprintR
  };
  root.add(board);
  const frameMat = stdMat(Wd.frameColor, 0.6, 0.3);
  const boardRoofMat = stdMat(Wd.roofColor, 0.85, 0);
  for (const sideTag of [-1, 1]) {
    const post = part(board, Wd.postW, Wd.eaveY, Wd.postW, woodDarkMat,
      sideTag * Wd.postX, Wd.eaveY / 2, -0.12);
    post.name = `wanderkarte-pfosten-${sideTag < 0 ? 'west' : 'ost'}`;
    post.userData = {
      isMaibaumP43Part: true, kind: 'tafelPfosten',
      id: sideTag < 0 ? 'west' : 'ost', bottomY: 0, topY: Wd.eaveY
    };
  }
  const panelBox = part(board, Wd.boardW, Wd.boardH, 0.07, woodDarkMat, 0, Wd.panelCenterY, 0);
  panelBox.name = 'wanderkarte-rueckwand';
  panelBox.userData = {
    isMaibaumP43Part: true, kind: 'rueckwand', id: wDef.id,
    bottomY: Wd.boardBottomY, topY: Wd.boardTopY, centerY: Wd.panelCenterY
  };
  for (const railTag of [-1, 1]) {
    const rail = part(board, Wd.panelW + 0.16, 0.08, 0.03, frameMat,
      0, Wd.panelCenterY + railTag * (Wd.panelH / 2 + 0.04), 0.05);
    rail.name = railTag > 0 ? 'wanderkarte-rahmen-oben' : 'wanderkarte-rahmen-unten';
    rail.userData = {
      isMaibaumP43Part: true, kind: 'rahmenLeiste',
      id: railTag > 0 ? 'oben' : 'unten', y: rail.position.y
    };
  }
  const panelMaterial = () => {
    if (typeof document !== 'undefined' && document.createElement) {
      const cv = document.createElement('canvas');
      cv.width = 1024;
      cv.height = 488;
      const c2 = cv.getContext('2d');
      c2.fillStyle = '#f3ecd8';
      c2.fillRect(0, 0, 1024, 488);
      c2.fillStyle = '#3d6b35';
      c2.fillRect(10, 10, 1004, 132);
      c2.fillStyle = '#ffffff';
      c2.textAlign = 'center';
      c2.textBaseline = 'middle';
      c2.font = '900 56px "Red Hat Display", Arial, sans-serif';
      c2.fillText(wDef.titleLines[0], 512, 54, 960);
      c2.fillText(wDef.titleLines[1], 512, 112, 960);
      c2.strokeStyle = '#8a6a3d';
      c2.lineWidth = 10;
      c2.beginPath();
      c2.moveTo(110, 368);
      c2.lineTo(340, 302);
      c2.lineTo(560, 332);
      c2.lineTo(790, 272);
      c2.lineTo(920, 304);
      c2.stroke();
      c2.fillStyle = '#c1271b';
      for (const [dx2, dy2] of [[110, 368], [340, 302], [560, 332], [790, 272], [920, 304]]) {
        c2.beginPath();
        c2.arc(dx2, dy2, 13, 0, Math.PI * 2);
        c2.fill();
      }
      c2.fillStyle = '#3d6b35';
      for (const tx2 of [180, 300, 470, 660, 850]) {
        c2.beginPath();
        c2.moveTo(tx2, 392);
        c2.lineTo(tx2 + 22, 440);
        c2.lineTo(tx2 - 22, 440);
        c2.closePath();
        c2.fill();
      }
      c2.fillStyle = '#3a3428';
      let subSize = 36;
      c2.font = `700 ${subSize}px "Red Hat Display", Arial, sans-serif`;
      while (subSize > 20 && c2.measureText(wDef.sub).width > 940) {
        subSize -= 2;
        c2.font = `700 ${subSize}px "Red Hat Display", Arial, sans-serif`;
      }
      c2.fillText(wDef.sub, 512, 462, 940);
      c2.strokeStyle = '#2b2f2c';
      c2.lineWidth = 12;
      c2.strokeRect(10, 10, 1004, 468);
      const tex = new THREE.CanvasTexture(cv);
      tex.colorSpace = THREE.SRGBColorSpace;
      tex.anisotropy = 4;
      return new THREE.MeshStandardMaterial({
        map: tex, emissive: 0xffffff, emissiveMap: tex,
        emissiveIntensity: Wd.panelDayIntensity, roughness: 0.45, metalness: 0
      });
    }
    return new THREE.MeshStandardMaterial({
      color: 0xf3ecd8, emissive: 0xffdf9e,
      emissiveIntensity: Wd.panelDayIntensity, roughness: 0.45, metalness: 0
    });
  };
  const panelMat = panelMaterial();
  for (const sideTag of ['vorn', 'hinten']) {
    const fwd = sideTag === 'vorn' ? 1 : -1;
    const face = new THREE.Mesh(new THREE.PlaneGeometry(Wd.panelW, Wd.panelH), panelMat);
    face.name = `wanderkarte-tafel-${sideTag}`;
    face.position.set(0, Wd.panelCenterY, fwd * 0.045);
    face.rotation.y = fwd > 0 ? 0 : Math.PI;
    face.userData = {
      isMaibaumP43Part: true, isMaibaumWanderPanel: true, kind: 'wandertafel',
      id: wDef.id, side: sideTag, text: wDef.titleLines.join(' / '),
      centerY: Wd.panelCenterY, bottomY: Wd.panelCenterY - Wd.panelH / 2,
      topY: Wd.panelCenterY + Wd.panelH / 2
    };
    board.add(face);
  }
  const stripMat = new THREE.MeshStandardMaterial({
    color: 0xffd9a0, emissive: 0xffc26e,
    emissiveIntensity: Wd.stripDayIntensity, roughness: 0.4, metalness: 0
  });
  const strip = part(board, Wd.stripW, Wd.stripH, 0.03, stripMat, 0, Wd.stripY, 0.05);
  strip.name = 'wanderkarte-leuchtstreifen';
  strip.castShadow = false;
  strip.userData = {
    isMaibaumP43Part: true, isMaibaumWanderStrip: true, kind: 'leuchtstreifen',
    id: wDef.id, centerY: Wd.stripY
  };
  for (const side of [-1, 1]) {
    const slab = part(board, Wd.roofLenM, 0.06, Wd.roofSlopeM, boardRoofMat,
      0, (Wd.eaveY + Wd.ridgeY) / 2 - 0.015, side * 0.33);
    slab.rotation.x = side * Wd.roofAngleRad;
    slab.name = side < 0 ? 'wanderkarte-dach-nord' : 'wanderkarte-dach-sued';
    slab.userData = {
      isMaibaumP43Part: true, kind: 'tafeldach', id: side < 0 ? 'nord' : 'sued',
      eaveY: Wd.eaveY, ridgeY: Wd.ridgeY, centerY: slab.position.y,
      angleRad: Wd.roofAngleRad
    };
  }
  const boardRidge = part(board, Wd.roofLenM, 0.08, 0.14, woodDarkMat, 0, Wd.ridgeY - 0.04, 0);
  boardRidge.name = 'wanderkarte-firstbalken';
  boardRidge.userData = {
    isMaibaumP43Part: true, kind: 'firstbalken', id: 'first', topY: Wd.ridgeY
  };
  root.userData.maibaumCount = 1;
  root.userData.trunkSegmentCount = M.trunkSegments;
  root.userData.ribbonCount = M.ribbonCount;
  root.userData.wreathLightCount = M.wreathLightCount;
  root.userData.armCount = M.armCount;
  root.userData.pavillonCount = 1;
  root.userData.postCount = P.postCount;
  root.userData.garlandCount = P.garlandCount;
  root.userData.garlandBulbCount = P.garlandCount * P.garlandBulbsPerSpan;
  root.userData.benchCount = pDef.benches.length;
  root.userData.hydrantCount = L.hydrants.length;
  root.userData.wanderBoardCount = 1;
  root.userData.maibaumGroundY = mGy;
  root.userData.pavillonGroundY = pGy;
  root.userData.hydrantGroundY = hydrantGroundY;
  root.userData.wanderGroundY = wGy;
  root.userData.wreathLightMaterials = [wreathLightMat];
  root.userData.garlandMaterials = [garlandMat];
  root.userData.wanderStripMaterials = [stripMat];
  root.userData.wanderPanelMaterials = [panelMat];
  root.traverse((o) => { if (o.userData) o.userData.isDynamicEffect = true; });
  return root;
}
/* Schaltet das warme Maikranz-Licht (tags 0,25, abends/nachts 2,2),
   die Pavillon-Lichtergirlanden (tags 0,3, abends/nachts 2,3), den
   Wanderkarten-Streifen (tags 0,3, abends/nachts 2,1) und die
   Wanderkarte selbst (tags 0,35, abends/nachts 1,6) eines
   P43-Baums (Gruppe, Array oder Teilbaum) ueber reines emissive um
   - 0 neue PointLights. Die 8 Kranzbaender wiegen sanft um ihre
   Aufhaengung am Maikranz. Alle Eingaben sind NaN-sicher: ohne
   Stunde gilt Tag, ohne elapsed ruhen die Baender. */
export function updateMaibaumP43(p43, hour, elapsed) {
  const wreathIntensity = maibaumP43WreathIntensityAt(hour);
  const garlandIntensity = maibaumP43GarlandIntensityAt(hour);
  const wanderStripIntensity = maibaumP43WanderStripIntensityAt(hour);
  const wanderPanelIntensity = maibaumP43WanderPanelIntensityAt(hour);
  const tNum = Number(elapsed);
  const t = Number.isFinite(tNum) ? tNum : 0;
  let wreathLights = 0;
  let garlandBulbs = 0;
  let wanderStrips = 0;
  let wanderPanels = 0;
  let ribbons = 0;
  const apply = (o) => {
    if (!o || !o.userData) return;
    if (o.userData.isMaibaumRibbon) {
      const phase = Number(o.userData.phase) || 0;
      const baseRy = Number(o.userData.baseRy) || 0;
      o.rotation.y = baseRy + Math.sin(t * 0.7 + phase) * 0.12;
      o.rotation.x = Math.sin(t * 1.6 + phase) * 0.26;
      o.rotation.z = Math.sin(t * 1.15 + phase * 1.7) * 0.16;
      ribbons++;
      return;
    }
    if (!o.material || !('emissiveIntensity' in o.material)) return;
    if (o.userData.isMaibaumWreathLight) {
      o.material.emissiveIntensity = wreathIntensity;
      wreathLights++;
    } else if (o.userData.isMaibaumGarlandBulb) {
      o.material.emissiveIntensity = garlandIntensity;
      garlandBulbs++;
    } else if (o.userData.isMaibaumWanderStrip) {
      o.material.emissiveIntensity = wanderStripIntensity;
      wanderStrips++;
    } else if (o.userData.isMaibaumWanderPanel) {
      o.material.emissiveIntensity = wanderPanelIntensity;
      wanderPanels++;
    }
  };
  if (Array.isArray(p43)) {
    for (const s of p43) if (s && typeof s.traverse === 'function') s.traverse(apply);
    else if (s && typeof s === 'object') apply(s);
  } else if (p43 && typeof p43.traverse === 'function') {
    p43.traverse(apply);
  } else if (p43 && typeof p43 === 'object') {
    apply(p43);
  }
  return {
    wreathLights, garlandBulbs, wanderStrips, wanderPanels, ribbons,
    wreathIntensity, garlandIntensity, wanderStripIntensity, wanderPanelIntensity
  };
}

/* ---- Grafik-Detail Pfeiler 45 (Web): 14,50-m-Funk- und
   Mobilfunkmast mit blinkendem rotem Flugsicherungslicht,
   4,60-m-Dorf-Willkommensportal, 2 niedersaechsische
   B218-Holz-Wartehaeuschen und 4 Kanal-Leinpfad-Kilometersteine
   mit Uferbaenken als EINE Gruppe `hesepe-radio-mast-p45`
   (userData.isDynamicEffect = true, 0 neue PointLights,
   statisches Welt-Budget unveraendert). Der Gittermast steht auf
   freiem Feld oestlich des Stichkanals (560, 120), das Portal
   spannt ueber die B218 am Dorfeingang (90, 140; lichte
   Durchfahrt 4,60 m), die Wartehaeuschen stehen 8,5 m abseits
   der B218-Mitte fern von Bruecke und Schilderbruecke, die
   Leinpfad-Steine entlang des freien Westufers. Willkommens-
   schild und H-Schilder folgen der Stunde ueber emissive
   (tags 0,25, abends/nachts warm), das Flugsicherungslicht
   blinkt periodisch rot ueber elapsed. ---- */
export const RADIO_MAST_P45_CFG = {
  mast: {
    totalH: 14.5, latticeTopY: 13.8, baseHalfM: 1.5, topHalfM: 0.45,
    sections: 6, legR0: 0.1, steelColor: 0x8f979e,
    platformLowY: 10.5, platformHighY: 12.8,
    drumR: 0.32, drumLen: 1.1, drumColor: 0xf2f0e8,
    containerW: 6, containerH: 2.65, containerD: 2.45, containerColor: 0x707880
  },
  beacon: {
    period: 2, onSec: 1, onIntensity: 3.2, offIntensity: 0.06,
    lampY: 14.3, lampR: 0.15, bandY0: 14.1, bandY1: 14.5, lampColor: 0xff2222
  },
  portal: {
    pillarOffsetM: 9.5, pillarH: 4.95, beamBottomY: 4.6, beamTopY: 4.95,
    roofTopY: 5.35, signY0: 4.7, signY1: 5.15, signW: 7.4, signText: 'WILLKOMMEN IN HESEPE',
    signDayIntensity: 0.3, signNightIntensity: 2.1, signEmissive: 0xffd9a0,
    woodColor: 0x6b4a2c, darkWoodColor: 0x503722, stoneColor: 0x9a9484, roofColor: 0x7a3a2c
  },
  shelter: {
    headroomY: 2.75, roofTopY: 3.15, w: 4.6, d: 1.9, postH: 2.75,
    offsetM: 8.5, woodColor: 0x7a5a34, darkWoodColor: 0x5f4630, roofColor: 0xa83c2a,
    hDayIntensity: 0.25, hNightIntensity: 2.2, hColor: 0xffd800
  },
  stone: {
    h: 1.35, plinthH: 0.25, shaftH: 1, capH: 0.1,
    stoneColor: 0xa8a294, plateColor: 0xf4f1e6, benchWoodColor: 0x8a6a3d
  },
  minRoadClearM: 1.2
};
export const RADIO_MAST_P45_LAYOUT = {
  mast: {
    id: 'funkmast-hesepe', label: 'Funk- und Mobilfunkmast Hesepe',
    x: 560, z: 120, ry: 0, totalH: 14.5, footprintR: 2.4, obstacleR: 2.4,
    container: { id: 'technik-container', label: 'Technik-Container', dx: 4.8, dz: 3, obstacleR: 3.4 }
  },
  portal: {
    id: 'dorfportal-b218', label: 'Dorf-Willkommensportal Hesepe',
    x: 90, z: 140, ry: 0, roadHalfM: 6.5, pillarOffsetM: 9.5,
    pillars: [
      { id: 'nord', label: 'Portalpfeiler Nord', z: 130.5, footprintR: 0.85 },
      { id: 'sued', label: 'Portalpfeiler Sued', z: 149.5, footprintR: 0.85 }
    ]
  },
  shelters: [
    {
      id: 'b218-west', label: 'B218-Wartehaeuschen West',
      x: -60, z: 131.5, ry: 0, offsetM: 8.5, roadLabel: 'B218 z = 140'
    },
    {
      id: 'b218-ost', label: 'B218-Wartehaeuschen Ost',
      x: 120, z: 148.5, ry: Math.PI, offsetM: 8.5, roadLabel: 'B218 z = 140'
    }
  ],
  milestones: [
    { id: 'km-nord', label: 'Leinpfad-Kilometerstein Nord', x: 447.5, z: -120, ry: 0, text: 'km 3,1' },
    { id: 'km-mitte-nord', label: 'Leinpfad-Kilometerstein Mitte Nord', x: 447.5, z: 45, ry: 0, text: 'km 7,4' },
    { id: 'km-mitte-sued', label: 'Leinpfad-Kilometerstein Mitte Sued', x: 447.5, z: 105, ry: 0, text: 'km 9,8' },
    { id: 'km-sued', label: 'Leinpfad-Kilometerstein Sued', x: 447.5, z: 230, ry: 0, text: 'km 14,2' }
  ]
};
export function radioMastBeaconOnAt(elapsed) {
  const B = RADIO_MAST_P45_CFG.beacon;
  const t = Number(elapsed);
  const s = Number.isFinite(t) ? t : 0;
  const p = ((s % B.period) + B.period) % B.period;
  return p < B.onSec;
}
export function radioMastBeaconIntensityAt(elapsed) {
  const B = RADIO_MAST_P45_CFG.beacon;
  return radioMastBeaconOnAt(elapsed) ? B.onIntensity : B.offIntensity;
}
export function radioMastWelcomeSignIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? RADIO_MAST_P45_CFG.portal.signNightIntensity
    : RADIO_MAST_P45_CFG.portal.signDayIntensity;
}
export function radioMastHSchildIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? RADIO_MAST_P45_CFG.shelter.hNightIntensity
    : RADIO_MAST_P45_CFG.shelter.hDayIntensity;
}
/* Funkmast mit Container und Kiespad, Willkommensportal,
   2 B218-Wartehaeuschen und 4 Leinpfad-Stationen mit Baenken
   als EINE Gruppe: jede Untergruppe steht exakt auf
   heightAt(x, z) (Standard: groundHeightAt) und traegt
   kind/id/x/z/groundY in ihren userData. Willkommensschild
   (isWelcomeSignFace), H-Schilder (isHSchildFace) und
   Flugsicherungslicht (isBeaconLamp) werden von
   updateRadioMastP45 gesteuert - alles ueber emissive,
   0 neue PointLights. */
export function createRadioMastP45(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = RADIO_MAST_P45_CFG;
  const L = RADIO_MAST_P45_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-radio-mast-p45';
  root.userData.isDynamicEffect = true;
  const steelMat = stdMat(C.mast.steelColor, 0.45, 0.65);
  const darkSteelMat = stdMat(0x3a4046, 0.5, 0.55);
  const galvMat = stdMat(0xb8bcc2, 0.4, 0.7);
  const drumMat = stdMat(C.mast.drumColor, 0.55, 0.05);
  const containerMat = stdMat(C.mast.containerColor, 0.6, 0.35);
  const gravelMat = stdMat(0x8d867a, 0.98, 0);
  const woodMat = stdMat(C.portal.woodColor, 0.85, 0);
  const darkWoodMat = stdMat(C.portal.darkWoodColor, 0.88, 0);
  const stoneMat = stdMat(C.portal.stoneColor, 0.95, 0);
  const roofMat = stdMat(C.portal.roofColor, 0.9, 0.02);
  const shelterWoodMat = stdMat(C.shelter.woodColor, 0.85, 0);
  const shelterDarkMat = stdMat(C.shelter.darkWoodColor, 0.88, 0);
  const shelterRoofMat = stdMat(C.shelter.roofColor, 0.9, 0.02);
  const mileStoneMat = stdMat(C.stone.stoneColor, 0.95, 0);
  const plateMat = stdMat(C.stone.plateColor, 0.6, 0);
  const benchWoodMat = stdMat(C.stone.benchWoodColor, 0.85, 0);
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cylMesh = (parent, rTop, rBot, h, mat, x, y, z, seg = 14) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    parent.add(m);
    return m;
  };
  const bar = (parent, a, b, r, mat, name) => {
    const dir = new THREE.Vector3().subVectors(b, a);
    const len = Math.max(0.001, dir.length());
    const m = new THREE.Mesh(new THREE.CylinderGeometry(r, r, len, 8), mat);
    m.position.copy(a).addScaledVector(dir, 0.5);
    m.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), dir.normalize());
    m.castShadow = true;
    if (name) m.name = name;
    parent.add(m);
    return m;
  };
  const subGroup = (parent, name, x, z, ry, data) => {
    const gy = hAt(x, z);
    const g = new THREE.Group();
    g.name = name;
    g.position.set(x, gy, z);
    g.rotation.y = ry || 0;
    g.userData = { ...data, x, z, ry: ry || 0, groundY: gy };
    parent.add(g);
    return g;
  };
  /* ----- 1. Funk- und Mobilfunkmast mit Container ----- */
  const M = C.mast;
  const mastG = subGroup(root, 'radio-mast-p45-tower', L.mast.x, L.mast.z, L.mast.ry, {
    isRadioMastP45: true, kind: 'radioMast', id: L.mast.id, label: L.mast.label,
    totalH: M.totalH, footprintR: L.mast.footprintR
  });
  const pad = part(mastG, 15, 0.06, 11, gravelMat, 1.5, 0.03, 1);
  pad.name = 'radio-mast-pad';
  pad.castShadow = false;
  /* Gestaffelter Stahl-Gittermast: 6 Sektionen, Beine und
     Querstreben als Zylinder zwischen den Ecken je Hoehe. */
  const halfAt = (y) => M.baseHalfM + (M.topHalfM - M.baseHalfM) * (y / M.latticeTopY);
  const corner = (y, sx, sz) => new THREE.Vector3(sx * halfAt(y), y, sz * halfAt(y));
  const signs = [[-1, -1], [1, -1], [1, 1], [-1, 1]];
  const levelYs = [];
  for (let i = 0; i <= M.sections; i++) levelYs.push(Math.round((M.latticeTopY * i / M.sections) * 100) / 100);
  for (let si = 0; si < M.sections; si++) {
    const y0 = levelYs[si];
    const y1 = levelYs[si + 1];
    const legR = M.legR0 - si * 0.006;
    for (let ci = 0; ci < 4; ci++) {
      bar(mastG, corner(y0, signs[ci][0], signs[ci][1]), corner(y1, signs[ci][0], signs[ci][1]),
        legR, steelMat, `radio-mast-leg-${si}-${ci}`);
    }
    for (let fi = 0; fi < 4; fi++) {
      const ni = (fi + 1) % 4;
      bar(mastG, corner(y1, signs[fi][0], signs[fi][1]), corner(y1, signs[ni][0], signs[ni][1]),
        0.045, steelMat, `radio-mast-ring-${si}-${fi}`);
      const flip = (si + fi) % 2 === 0;
      if (flip) {
        bar(mastG, corner(y0, signs[fi][0], signs[fi][1]), corner(y1, signs[ni][0], signs[ni][1]),
          0.04, steelMat, `radio-mast-diag-${si}-${fi}`);
      } else {
        bar(mastG, corner(y0, signs[ni][0], signs[ni][1]), corner(y1, signs[fi][0], signs[fi][1]),
          0.04, steelMat, `radio-mast-diag-${si}-${fi}`);
      }
    }
  }
  for (let ci = 0; ci < 4; ci++) {
    const foot = part(mastG, 0.5, 0.18, 0.5, steelMat, signs[ci][0] * M.baseHalfM, 0.09, signs[ci][1] * M.baseHalfM);
    foot.name = `radio-mast-foot-${ci}`;
  }
  /* Zwei Antennen-Plattformen mit Gelaender, Panel-Antennen
     und weissen Richtfunk-Trommeln. */
  const makePlatform = (py, size, tag, withDrums) => {
    const pg = new THREE.Group();
    pg.name = `radio-mast-platform-${tag}`;
    pg.position.set(0, py, 0);
    mastG.add(pg);
    const deck = part(pg, size, 0.12, size, galvMat, 0, -0.06, 0);
    deck.name = `radio-mast-platform-${tag}-deck`;
    const half = size / 2 - 0.07;
    for (const [sx, sz] of signs) {
      part(pg, 0.06, 1.1, 0.06, galvMat, sx * half, 0.55, sz * half)
        .name = `radio-mast-platform-${tag}-railpost-${sx < 0 ? 'w' : 'o'}${sz < 0 ? 'n' : 's'}`;
    }
    for (const yy of [1.08, 0.58]) {
      part(pg, size - 0.1, 0.05, 0.05, galvMat, 0, yy, -half).name = `radio-mast-platform-${tag}-rail-n`;
      part(pg, size - 0.1, 0.05, 0.05, galvMat, 0, yy, half).name = `radio-mast-platform-${tag}-rail-s`;
      part(pg, 0.05, 0.05, size - 0.1, galvMat, -half, yy, 0).name = `radio-mast-platform-${tag}-rail-w`;
      part(pg, 0.05, 0.05, size - 0.1, galvMat, half, yy, 0).name = `radio-mast-platform-${tag}-rail-o`;
    }
    return pg;
  };
  const makePanel = (parent, x, z, ry, tag) => {
    const pg = new THREE.Group();
    pg.name = `radio-mast-panel-${tag}`;
    pg.position.set(x, 0, z);
    pg.rotation.y = ry;
    parent.add(pg);
    part(pg, 0.08, 0.08, 0.55, darkSteelMat, 0, 1.15, -0.34).name = `radio-mast-panel-${tag}-arm`;
    part(pg, 0.38, 1.9, 0.16, drumMat, 0, 1.35, 0).name = `radio-mast-panel-${tag}-body`;
    return pg;
  };
  const platLow = makePlatform(M.platformLowY, 3, 'low', false);
  makePanel(platLow, 0, -1.28, Math.PI, 'low-nord');
  makePanel(platLow, 1.28, 0, Math.PI / 2, 'low-ost');
  makePanel(platLow, 0, 1.28, 0, 'low-sued');
  const platHigh = makePlatform(M.platformHighY, 2.6, 'high', true);
  makePanel(platHigh, 1.08, 0, Math.PI / 2, 'high-ost');
  makePanel(platHigh, 0, 1.08, 0, 'high-sued');
  const makeDrum = (parent, x, z, ry, tag) => {
    const dg = new THREE.Group();
    dg.name = `radio-mast-drum-${tag}`;
    dg.position.set(x, 1.05, z);
    dg.rotation.y = ry;
    parent.add(dg);
    const drum = cylMesh(dg, M.drumR, M.drumR, M.drumLen, drumMat, 0, 0, 0.45, 18);
    drum.rotation.x = Math.PI / 2;
    drum.name = `radio-mast-drum-${tag}-body`;
    const cap = cylMesh(dg, M.drumR * 0.92, M.drumR * 0.92, 0.06, galvMat, 0, 0, 0.45 + M.drumLen / 2 + 0.02, 18);
    cap.rotation.x = Math.PI / 2;
    cap.name = `radio-mast-drum-${tag}-cap`;
    part(dg, 0.07, 0.7, 0.07, steelMat, 0, -0.55, 0).name = `radio-mast-drum-${tag}-mount`;
    return dg;
  };
  makeDrum(platHigh, 0, -1.05, Math.PI, 'nord');
  makeDrum(platHigh, -1.05, 0, -Math.PI / 2, 'west');
  /* Mastspitze und blinkendes rotes Flugsicherungslicht. */
  const spike = cylMesh(mastG, 0.045, 0.06, M.totalH - M.latticeTopY, galvMat,
    0, (M.latticeTopY + M.totalH) / 2, 0, 10);
  spike.name = 'radio-mast-spike';
  const beaconMat = new THREE.MeshStandardMaterial({
    color: 0x550000, roughness: 0.35, metalness: 0,
    emissive: new THREE.Color(C.beacon.lampColor), emissiveIntensity: C.beacon.onIntensity
  });
  const beaconBand = cylMesh(mastG, 0.16, 0.16, 0.18, stdMat(0x7a1414, 0.5, 0.1), 0, C.beacon.lampY, 0, 16);
  beaconBand.name = 'radio-mast-beacon-band';
  const beaconLamp = new THREE.Mesh(new THREE.SphereGeometry(C.beacon.lampR, 18, 14), beaconMat);
  beaconLamp.position.set(0, C.beacon.lampY, 0);
  beaconLamp.castShadow = true;
  beaconLamp.name = 'radio-mast-beacon-lamp';
  beaconLamp.userData.isBeaconLamp = true;
  beaconLamp.userData.lampY = C.beacon.lampY;
  mastG.add(beaconLamp);
  cylMesh(mastG, 0.07, 0.09, 0.2, darkSteelMat, 0, C.beacon.bandY0 + 0.02, 0, 10)
    .name = 'radio-mast-beacon-base';
  /* Technik-Container (2,65 m) auf Gestellboegen am Mastfuss. */
  const contG = new THREE.Group();
  contG.name = 'radio-mast-container';
  contG.position.set(L.mast.container.dx, 0, L.mast.container.dz);
  contG.userData = {
    isRadioMastP45: true, kind: 'techContainer', id: L.mast.container.id,
    label: L.mast.container.label, x: L.mast.x + L.mast.container.dx, z: L.mast.z + L.mast.container.dz,
    groundY: hAt(L.mast.x + L.mast.container.dx, L.mast.z + L.mast.container.dz), h: M.containerH
  };
  mastG.add(contG);
  const contBody = part(contG, M.containerW, M.containerH, M.containerD, containerMat, 0, M.containerH / 2, 0);
  contBody.name = 'radio-mast-container-body';
  part(contG, M.containerW + 0.24, 0.1, M.containerD + 0.2, galvMat, 0, M.containerH - 0.05, 0)
    .name = 'radio-mast-container-roofrim';
  for (const cx of [-M.containerW / 2 + 0.08, M.containerW / 2 - 0.08]) {
    for (const cz of [-M.containerD / 2 + 0.08, M.containerD / 2 - 0.08]) {
      part(contG, 0.16, M.containerH, 0.16, darkSteelMat, cx, M.containerH / 2, cz)
        .name = 'radio-mast-container-corner';
    }
  }
  const contDoor = part(contG, 0.95, 2.05, 0.06, galvMat, -1.8, 1.05, -M.containerD / 2 - 0.02);
  contDoor.name = 'radio-mast-container-door';
  part(contG, 0.16, 0.05, 0.08, darkSteelMat, -1.45, 1.05, -M.containerD / 2 - 0.06)
    .name = 'radio-mast-container-handle';
  for (let vi = 0; vi < 3; vi++) {
    part(contG, 1.5, 0.14, 0.05, darkSteelMat, 0.9, 0.85 + vi * 0.34, -M.containerD / 2 - 0.02)
      .name = `radio-mast-container-vent-${vi}`;
  }
  /* Einfache Zaunlinie um das Kiespad: Pfosten und Oberholm. */
  const fenceMat = stdMat(0x6b7280, 0.6, 0.5);
  const fx0 = -5.8, fx1 = 8.8, fz0 = -4.2, fz1 = 6.2;
  for (let fx = fx0; fx <= fx1 + 0.01; fx += 2.43) {
    part(mastG, 0.09, 1.7, 0.09, fenceMat, fx, 0.91, fz0).name = 'radio-mast-fence-post';
    part(mastG, 0.09, 1.7, 0.09, fenceMat, fx, 0.91, fz1).name = 'radio-mast-fence-post';
  }
  for (let fz = fz0 + 2.6; fz <= fz1 - 0.5; fz += 2.6) {
    part(mastG, 0.09, 1.7, 0.09, fenceMat, fx0, 0.91, fz).name = 'radio-mast-fence-post';
    part(mastG, 0.09, 1.7, 0.09, fenceMat, fx1, 0.91, fz).name = 'radio-mast-fence-post';
  }
  part(mastG, fx1 - fx0, 0.06, 0.06, fenceMat, (fx0 + fx1) / 2, 1.68, fz0).name = 'radio-mast-fence-rail-n';
  part(mastG, fx1 - fx0, 0.06, 0.06, fenceMat, (fx0 + fx1) / 2, 1.68, fz1).name = 'radio-mast-fence-rail-s';
  part(mastG, 0.06, 0.06, fz1 - fz0, fenceMat, fx0, 1.68, (fz0 + fz1) / 2).name = 'radio-mast-fence-rail-w';
  part(mastG, 0.06, 0.06, fz1 - fz0, fenceMat, fx1, 1.68, (fz0 + fz1) / 2).name = 'radio-mast-fence-rail-o';
  /* ----- 2. Dorf-Willkommensportal ueber der B218 ----- */
  const P = C.portal;
  const portalG = subGroup(root, 'village-portal-b218', L.portal.x, L.portal.z, L.portal.ry, {
    isRadioMastP45: true, kind: 'welcomePortal', id: L.portal.id, label: L.portal.label,
    pillarOffsetM: P.pillarOffsetM, clearanceY: P.beamBottomY
  });
  for (const side of [-1, 1]) {
    const pz = side * P.pillarOffsetM;
    const tag = side < 0 ? 'nord' : 'sued';
    const pg = new THREE.Group();
    pg.name = `village-portal-pillar-${tag}`;
    pg.position.set(0, 0, pz);
    pg.userData = {
      isRadioMastP45: true, kind: 'portalPillar', id: `portal-${tag}`, label: `Portalpfeiler ${tag}`,
      x: L.portal.x, z: L.portal.z + pz, groundY: hAt(L.portal.x, L.portal.z + pz), h: P.pillarH
    };
    portalG.add(pg);
    part(pg, 1.15, 0.55, 1.15, stoneMat, 0, 0.275, 0).name = `village-portal-pillar-${tag}-base`;
    part(pg, 0.8, 4.0, 0.8, woodMat, 0, 2.55, 0).name = `village-portal-pillar-${tag}-shaft`;
    part(pg, 0.92, 0.16, 0.92, darkWoodMat, 0, 1.5, 0).name = `village-portal-pillar-${tag}-band-low`;
    part(pg, 0.92, 0.16, 0.92, darkWoodMat, 0, 3.6, 0).name = `village-portal-pillar-${tag}-band-high`;
    part(pg, 1.05, 0.4, 1.05, stoneMat, 0, 4.75, 0).name = `village-portal-pillar-${tag}-cap`;
    part(pg, 0.34, 0.5, 0.34, darkWoodMat, 0, 4.35, -side * 0.55).name = `village-portal-pillar-${tag}-corbel`;
  }
  const beamLen = P.pillarOffsetM * 2 + 1.8;
  const beam = part(portalG, 0.5, P.beamTopY - P.beamBottomY, beamLen, woodMat,
    0, (P.beamBottomY + P.beamTopY) / 2, 0);
  beam.name = 'village-portal-beam';
  part(portalG, 0.62, 0.12, beamLen, darkWoodMat, 0, P.beamTopY - 0.06, 0)
    .name = 'village-portal-beam-band';
  /* Satteldach auf dem Querbalken: zwei flache Platten,
     First bei 5,35 m, Traufe am Balkenoberkante. */
  const roofSlab = (sx) => {
    const m = part(portalG, 1.7, 0.09, beamLen + 0.8, roofMat, sx * 0.836, 5.15, 0);
    m.rotation.z = sx * 0.18;
    m.name = sx < 0 ? 'village-portal-roof-west' : 'village-portal-roof-east';
    return m;
  };
  roofSlab(-1);
  roofSlab(1);
  const ridge = cylMesh(portalG, 0.07, 0.07, beamLen + 0.8, darkWoodMat, 0, 5.32, 0, 10);
  ridge.rotation.x = Math.PI / 2;
  ridge.name = 'village-portal-roof-ridge';
  /* Warm beleuchtetes Willkommensschild beidseitig am Balken. */
  const makeWelcomeMat = () => {
    let map = null;
    if (typeof document !== 'undefined' && document.createElement) {
      const cv = document.createElement('canvas');
      cv.width = 1024;
      cv.height = 96;
      const g2 = cv.getContext('2d');
      g2.fillStyle = '#3a2a18';
      g2.fillRect(0, 0, 1024, 96);
      g2.strokeStyle = '#ffd9a0';
      g2.lineWidth = 5;
      g2.strokeRect(8, 8, 1008, 80);
      g2.fillStyle = '#ffe9c4';
      g2.font = '800 52px "Red Hat Display", Arial, sans-serif';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.fillText(P.signText, 512, 52);
      map = new THREE.CanvasTexture(cv);
      map.colorSpace = THREE.SRGBColorSpace;
      map.anisotropy = 4;
    }
    const params = {
      color: map ? 0xffffff : 0x3a2a18, roughness: 0.6, metalness: 0,
      emissive: new THREE.Color(P.signEmissive), emissiveIntensity: P.signDayIntensity
    };
    if (map) { params.map = map; params.emissiveMap = map; }
    return new THREE.MeshStandardMaterial(params);
  };
  const welcomeMat = makeWelcomeMat();
  part(portalG, 0.1, P.signY1 - P.signY0 + 0.1, P.signW + 0.2, darkWoodMat,
    0, (P.signY0 + P.signY1) / 2, 0).name = 'village-portal-sign-backing';
  for (const sx of [-1, 1]) {
    const face = new THREE.Mesh(new THREE.PlaneGeometry(P.signW, P.signY1 - P.signY0), welcomeMat);
    face.position.set(sx * 0.06, (P.signY0 + P.signY1) / 2, 0);
    face.rotation.y = sx < 0 ? -Math.PI / 2 : Math.PI / 2;
    face.name = sx < 0 ? 'village-portal-welcome-sign-west' : 'village-portal-welcome-sign-east';
    face.userData.isWelcomeSignFace = true;
    portalG.add(face);
  }
  /* ----- 3. Zwei B218-Holz-Wartehaeuschen ----- */
  const S = C.shelter;
  const sheltersG = subGroup(root, 'b218-bus-shelters-p45', L.shelters[0].x, L.shelters[0].z, 0, {
    isRadioMastP45: true, kind: 'busShelters', id: 'b218-wartehaeuschen', label: 'B218-Wartehaeuschen'
  });
  const hSignMats = [];
  const makeHSchildMat = () => {
    let map = null;
    if (typeof document !== 'undefined' && document.createElement) {
      const cv = document.createElement('canvas');
      cv.width = 256;
      cv.height = 256;
      const g2 = cv.getContext('2d');
      g2.fillStyle = '#ffd800';
      g2.fillRect(0, 0, 256, 256);
      g2.strokeStyle = '#111111';
      g2.lineWidth = 10;
      g2.strokeRect(8, 8, 240, 240);
      g2.fillStyle = '#111111';
      g2.font = '900 185px "Red Hat Display", Arial, sans-serif';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.fillText('H', 128, 140);
      map = new THREE.CanvasTexture(cv);
      map.colorSpace = THREE.SRGBColorSpace;
      map.anisotropy = 4;
    }
    const params = {
      color: map ? 0xffffff : S.hColor, roughness: 0.4, metalness: 0,
      emissive: new THREE.Color(S.hColor), emissiveIntensity: S.hDayIntensity
    };
    if (map) { params.map = map; params.emissiveMap = map; }
    return new THREE.MeshStandardMaterial(params);
  };
  for (const def of L.shelters) {
    const sg = subGroup(sheltersG, `b218-shelter-${def.id}`, def.x, def.z, def.ry, {
      isRadioMastP45: true, kind: 'busShelter', id: def.id, label: def.label,
      offsetM: def.offsetM, headroomY: S.headroomY
    });
    for (const px of [-2.1, 2.1]) {
      for (const pz of [-0.8, 0.8]) {
        part(sg, 0.12, S.postH, 0.12, shelterDarkMat, px, S.postH / 2, pz)
          .name = `b218-shelter-${def.id}-post`;
      }
    }
    for (let pi = 0; pi < 5; pi++) {
      part(sg, S.w - 0.2, 0.3, 0.06, shelterWoodMat, 0, 0.55 + pi * 0.42, -0.84)
        .name = `b218-shelter-${def.id}-backplank-${pi}`;
    }
    for (const sx of [-1, 1]) {
      for (let pi = 0; pi < 3; pi++) {
        part(sg, 0.06, 0.3, 1.2, shelterWoodMat, sx * (S.w / 2 - 0.03), 0.8 + pi * 0.42, -0.3)
          .name = `b218-shelter-${def.id}-cheekplank`;
      }
    }
    part(sg, 3.6, 0.08, 0.5, shelterWoodMat, 0, 0.45, -0.45)
      .name = `b218-shelter-${def.id}-bench-seat`;
    part(sg, 3.6, 0.28, 0.06, shelterWoodMat, 0, 0.88, -0.68)
      .name = `b218-shelter-${def.id}-bench-back`;
    for (const lx of [-1.55, 1.55]) {
      part(sg, 0.1, 0.45, 0.44, shelterDarkMat, lx, 0.225, -0.45)
        .name = `b218-shelter-${def.id}-bench-leg`;
    }
    /* Rotes Ziegeldach: zwei Platten, Traufe 2,75 m, First 3,15 m. */
    for (const sz of [-1, 1]) {
      const slab = part(sg, S.w + 0.3, 0.09, 1.74, shelterRoofMat, 0, 2.95, sz * 0.846);
      slab.rotation.x = -sz * 0.18;
      slab.name = `b218-shelter-${def.id}-roof-${sz < 0 ? 'nord' : 'sued'}`;
    }
    const sRidge = cylMesh(sg, 0.06, 0.06, S.w + 0.3, shelterDarkMat, 0, 3.12, 0, 10);
    sRidge.rotation.z = Math.PI / 2;
    sRidge.name = `b218-shelter-${def.id}-roof-ridge`;
    /* Gelbes H-Schild am vorderen Mast fuer die Gegenrichtung. */
    const hMat = makeHSchildMat();
    hSignMats.push(hMat);
    cylMesh(sg, 0.045, 0.045, 2.6, darkSteelMat, 2.45, 1.3, 0.95, 10)
      .name = `b218-shelter-${def.id}-signmast`;
    const hSign = new THREE.Mesh(new THREE.PlaneGeometry(0.62, 0.62), hMat);
    hSign.position.set(2.45, 2.21, 1.0);
    hSign.name = `b218-shelter-${def.id}-h-sign`;
    hSign.userData.isHSchildFace = true;
    sg.add(hSign);
    const hBack = part(sg, 0.68, 0.68, 0.04, darkSteelMat, 2.45, 2.21, 0.97);
    hBack.name = `b218-shelter-${def.id}-h-backing`;
  }
  /* ----- 4. Leinpfad-Kilometersteine mit Uferbaenken ----- */
  const K = C.stone;
  const stonesG = subGroup(root, 'canal-towpath-stones-p45', L.milestones[0].x, L.milestones[0].z, 0, {
    isRadioMastP45: true, kind: 'towpathStones', id: 'leinpfad-steine', label: 'Kanal-Leinpfad-Steine'
  });
  for (const def of L.milestones) {
    const mg = subGroup(stonesG, `towpath-stone-${def.id}`, def.x, def.z, def.ry, {
      isRadioMastP45: true, kind: 'kmStone', id: def.id, label: def.label, text: def.text, h: K.h
    });
    part(mg, 0.72, K.plinthH, 0.72, mileStoneMat, 0, K.plinthH / 2, 0)
      .name = `towpath-stone-${def.id}-plinth`;
    const shaftR = 0.42 / Math.SQRT1_2;
    const shaft = new THREE.Mesh(new THREE.CylinderGeometry(0.32 / Math.SQRT1_2, shaftR, K.shaftH, 4), mileStoneMat);
    shaft.position.set(0, K.plinthH + K.shaftH / 2, 0);
    shaft.rotation.y = Math.PI / 4;
    shaft.castShadow = true;
    shaft.name = `towpath-stone-${def.id}-shaft`;
    mg.add(shaft);
    const cap = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.32 / Math.SQRT1_2, K.capH, 4), mileStoneMat);
    cap.position.set(0, K.plinthH + K.shaftH + K.capH / 2, 0);
    cap.rotation.y = Math.PI / 4;
    cap.castShadow = true;
    cap.name = `towpath-stone-${def.id}-cap`;
    mg.add(cap);
    part(mg, 0.03, 0.3, 0.44, plateMat, 0.29, 0.95, 0).name = `towpath-stone-${def.id}-plate`;
    /* Holz-Uferbank westlich des Steins, Blick zum Kanal. */
    const bg = new THREE.Group();
    bg.name = `towpath-bench-${def.id}`;
    bg.position.set(-1.4, 0, 0.9);
    bg.rotation.y = Math.PI / 2;
    bg.userData = {
      isRadioMastP45: true, kind: 'bankBench', id: `bank-${def.id}`,
      label: `Uferbank ${def.id}`, x: def.x - 1.4, z: def.z + 0.9, groundY: hAt(def.x - 1.4, def.z + 0.9)
    };
    mg.add(bg);
    part(bg, 1.9, 0.07, 0.5, benchWoodMat, 0, 0.45, 0).name = `towpath-bench-${def.id}-seat`;
    part(bg, 1.9, 0.34, 0.06, benchWoodMat, 0, 0.82, -0.26).name = `towpath-bench-${def.id}-back`;
    for (const lx of [-0.8, 0.8]) {
      part(bg, 0.09, 0.45, 0.46, darkWoodMat, lx, 0.225, 0).name = `towpath-bench-${def.id}-leg`;
      part(bg, 0.09, 0.6, 0.09, darkWoodMat, lx, 0.66, -0.26).name = `towpath-bench-${def.id}-backpost`;
    }
  }
  root.userData.mastCount = 1;
  root.userData.containerCount = 1;
  root.userData.portalCount = 1;
  root.userData.portalPillarCount = 2;
  root.userData.shelterCount = L.shelters.length;
  root.userData.stoneCount = L.milestones.length;
  root.userData.benchCount = L.milestones.length;
  root.userData.beaconCount = 1;
  root.userData.welcomeSignCount = 2;
  root.userData.hSignCount = hSignMats.length;
  root.userData.beaconMaterial = beaconMat;
  root.userData.welcomeSignMaterial = welcomeMat;
  root.userData.hSchildMaterials = hSignMats;
  root.userData.beaconLamp = beaconLamp;
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  return root;
}
/* Willkommensschild tags 0,3 / abends+nachts 2,1, H-Schilder
   tags 0,25 / abends+nachts 2,2 und das rote
   Flugsicherungslicht periodisch blinkend (2-s-Takt, je 1 s an)
   - alles ueber reines emissive, 0 neue PointLights. Ohne
   Baum: Zaehler 0, die Werte trotzdem als reine Regeln
   zurueckgegeben (NaN-sicher). */
export function updateRadioMastP45(p45, hour, elapsed) {
  const signIntensity = radioMastWelcomeSignIntensityAt(hour);
  const hIntensity = radioMastHSchildIntensityAt(hour);
  const beaconOn = radioMastBeaconOnAt(elapsed);
  const beaconIntensity = radioMastBeaconIntensityAt(elapsed);
  let welcomeSigns = 0;
  let hSchilds = 0;
  let beaconLamps = 0;
  if (p45 && typeof p45.traverse === 'function') {
    p45.traverse((o) => {
      if (!o || !o.userData) return;
      if (o.userData.isWelcomeSignFace && o.material && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity = signIntensity;
        welcomeSigns++;
      }
      if (o.userData.isHSchildFace && o.material && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity = hIntensity;
        hSchilds++;
      }
      if (o.userData.isBeaconLamp && o.material && 'emissiveIntensity' in o.material) {
        o.material.emissiveIntensity = beaconIntensity;
        beaconLamps++;
      }
    });
  }
  return { welcomeSigns, hSchilds, beaconLamps, beaconOn, beaconIntensity, signIntensity, hIntensity };
}

/* ---- Grafik-Detail Pfeiler 46 (Web): 2 beleuchtete deutsche
   Buecherzellen (2,35 m), 4,60-m-Landmaschinen-Unterstand,
   Naturstein-Bachdurchlass mit Holzgelaender (1,05 m) und
   Wanderbank sowie 2 beleuchtete 2,80-m-Busfahrplan-Stelen als
   EINE Gruppe `hesepe-buecherzelle-p46`
   (userData.isDynamicEffect = true, 0 neue PointLights,
   statisches Welt-Budget unveraendert 353/27/3985). Alle Teile
   stehen exakt auf heightAt (Standard: groundHeightAt).
   Buecherzelle Im Rehhagen (-260, 15) auf der Gruenflaeche
   zwischen der Weststrasse z = 6 (Nordkante 9,5) und den
   Haeusern der Suedseite; Buecherzelle Ortskern-West (200, 39)
   zwischen Bahnhofstrasse (z = 32, Suedkante 36) und der
   Zwischenstrasse z = 45 (Nordkante 41,5), Haeuser >= 1,7 m
   abseits. Landmaschinen-Unterstand (320, -220) im Nordfeld
   oestlich der B68 (x = 180): Fahrbahnkante >= 120 m, Haeuser
   >= 170 m abseits (Vorgabe >= 10 m). Dach als Pult: Unterkante
   vorn 3,85 m, Oberkante hinten 4,60 m, 6 Holz-Stuetzen,
   Holz-Rueckwand und 3 Palettenstapel darunter; der Traktor
   (2,15 m) faehrt mit >= 1,7 m Luft darunter durch.
   Bachdurchlass (40, 230) auf freier Gruenflaeche im Suedfeld:
   Fahrbahnkante der B218 (z = 140) >= 80 m abseits (Vorgabe
   >= 8 m), 2 Naturstein-Brustungen mit Holzgelaender (Oberkante
   1,05 m), Grabenwasser dazwischen und Wanderbank daneben.
   Busfahrplan-Stelen anthrazit (0..2,80 m) mit warm
   beleuchtetem Fahrplan-Kasten (1,10..2,15 m) und gelbem
   Kopf-Signet (2,40..2,80 m): Hauptstrasse-West (-100, 37,5;
   Mitte z = 32, Abstand 5,5 m) und B218-Sued (60, 149; Mitte
   z = 140, Abstand 9 m) - beide >= 4,5 m von der Fahrbahnmitte.
   Innenlichter und Fahrplan-Kaesten folgen in
   updateBuecherzelleP46 der Stunde (ueber reines emissive). ---- */
export const BUECHERZELLE_P46_CFG = {
  bookCell: {
    totalH: 2.35, w: 1.1, plinthW: 1.3, plinthH: 0.12,
    roofThick: 0.12, postSize: 0.09, postBottomY: 0.12, postTopY: 2.23,
    glassY0: 0.55, glassY1: 2.05, glassOpacity: 0.32,
    shelfLevels: 3, shelfY0: 0.6, shelfStepY: 0.5, booksPerShelf: 7,
    gelbColor: 0xf2c117, magentaGrauColor: 0x96707e,
    frameColor: 0x2e3236, stoneColor: 0x9a9484, woodColor: 0x8a6a3d,
    glassColor: 0xffc46b, glassDayIntensity: 0.18, glassNightIntensity: 1.8,
    interiorColor: 0xffc98a, interiorDayIntensity: 0.3, interiorNightIntensity: 2.6,
    bookColors: [0xc23b2a, 0x2456a8, 0x2e7d46, 0xf2c117, 0xe86a1e, 0x7a4a8a, 0xf3e9cf, 0x334155]
  },
  shed: {
    roofTopY: 4.6, roofFrontY: 3.85, roofRise: 0.75, roofRun: 6.6,
    roofW: 11.4, roofThick: 0.12, postSize: 0.22,
    postXs: [-5, 0, 5], postFrontZ: 2.4, postBackZ: -2.4,
    postFrontH: 3.9, postBackH: 4.42,
    beamFrontBottomY: 3.85, beamBackBottomY: 4.38, beamH: 0.18,
    padW: 11, padD: 6, padH: 0.08,
    woodColor: 0x8a6a3d, darkWoodColor: 0x5f4630, roofColor: 0x5d4a36,
    gravelColor: 0x8f897b, palletCount: 3,
    pallets: [
      { dx: -3.6, dz: 0.6, layers: 3 },
      { dx: 0.2, dz: 0.9, layers: 2 },
      { dx: 3.8, dz: 0.4, layers: 3 }
    ],
    minRoadClearM: 10, minHouseClearM: 10
  },
  culvert: {
    waterW: 6.4, waterD: 1.7, waterTopY: 0.14,
    bedW: 6.8, bedD: 2.2,
    pathW: 1.8, pathLen: 4.6, pathTopY: 0.47,
    parapetH: 0.55, parapetThick: 0.42, parapetOffX: 1.12, parapetLen: 4.6,
    capH: 0.09, capThick: 0.56, capTopY: 0.64,
    railingTopY: 1.05, railThick: 0.08, railY: 1.01,
    railPostYs: [-2.1, -0.7, 0.7, 2.1],
    stoneColor: 0x8f897b, capColor: 0x7d786a, waterColor: 0x3d6b6e,
    bedColor: 0x4a4238, railWoodColor: 0x6b4f2a,
    benchSeatY: 0.45, benchSeatW: 1.9, benchWoodColor: 0x8a6a3d,
    minRoadClearM: 8
  },
  stele: {
    totalH: 2.8, bodyW: 0.62, bodyD: 0.18,
    headY0: 2.4, headY1: 2.8, headW: 0.68, headD: 0.24,
    caseY0: 1.1, caseY1: 2.15, caseW: 0.52, caseOpacity: 0.45,
    anthraciteColor: 0x2e3236, yellowColor: 0xf2c117,
    caseColor: 0xffc46b, caseDayIntensity: 0.25, caseNightIntensity: 2.2,
    minCentreClearM: 4.5
  }
};
export const BUECHERZELLE_P46_LAYOUT = {
  bookCells: [
    {
      id: 'rehhagen', label: 'Buecherzelle Im Rehhagen',
      x: -260, z: 15, ry: Math.PI, colorKey: 'gelb',
      footprintR: 0.95
    },
    {
      id: 'ortskern', label: 'Buecherzelle Ortskern-West',
      x: 200, z: 39, ry: Math.PI, colorKey: 'magentaGrau',
      footprintR: 0.95
    }
  ],
  shed: {
    id: 'landmaschinen-unterstand', label: 'Landmaschinen- und Traktor-Unterstand',
    x: 320, z: -220, ry: 0, w: 10.8, d: 6,
    footprint: { hw: 5.7, hd: 3.35 }
  },
  culvert: {
    id: 'bachdurchlass', label: 'Naturstein-Bachdurchlass',
    x: 40, z: 230, ry: 0,
    bench: {
      id: 'wanderbank', label: 'Wanderbank am Bachdurchlass',
      x: 42.3, z: 232.4, ry: Math.PI, footprintR: 1.1
    },
    footprint: { hw: 3.7, hd: 2.75 }
  },
  steles: [
    {
      id: 'hauptstrasse-west', label: 'Busfahrplan-Stele Hauptstrasse-West',
      x: -100, z: 37.5, ry: Math.PI, footprintR: 0.5, roadId: 'hauptstrasse'
    },
    {
      id: 'b218-sued', label: 'Busfahrplan-Stele B218 Sued',
      x: 60, z: 149, ry: Math.PI, footprintR: 0.5, roadId: 'B218'
    }
  ]
};
export function buecherzelleGlassIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? BUECHERZELLE_P46_CFG.bookCell.glassNightIntensity
    : BUECHERZELLE_P46_CFG.bookCell.glassDayIntensity;
}
export function buecherzelleInteriorIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? BUECHERZELLE_P46_CFG.bookCell.interiorNightIntensity
    : BUECHERZELLE_P46_CFG.bookCell.interiorDayIntensity;
}
export function busSteleTimetableIntensityAt(hour) {
  return ruralLightOnAt(hour)
    ? BUECHERZELLE_P46_CFG.stele.caseNightIntensity
    : BUECHERZELLE_P46_CFG.stele.caseDayIntensity;
}
/* Alle Teile als EINE Gruppe `hesepe-buecherzelle-p46`
   (userData.isDynamicEffect = true, 0 neue PointLights) mit
   4 Untergruppen (2 Buecherzellen, Unterstand, Bachdurchlass
   mit Wanderbank, 2 Stelen). Jede Untergruppe steht exakt auf
   heightAt(x, z) (Standard: groundHeightAt) und traegt
   kind/id/label/x/z/ry/groundY/footprint in ihren userData;
   Glas, Innenlichter und Fahrplan-Kaesten werden von
   updateBuecherzelleP46 ueber emissiveIntensity geschaltet. */
export function createBuecherzelleP46(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = BUECHERZELLE_P46_CFG;
  const L = BUECHERZELLE_P46_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-buecherzelle-p46';
  root.userData.isDynamicEffect = true;
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const sub = (parent, name, userData) => {
    const g = new THREE.Group();
    g.name = name;
    g.userData = { isDynamicEffect: true, isBuecherzelleP46: true, ...userData };
    parent.add(g);
    return g;
  };
  /* ----- (1) 2 beleuchtete Buecherzellen, 2,35 m hoch ----- */
  const B = C.bookCell;
  const glassH = B.glassY1 - B.glassY0;
  const glassCY = (B.glassY0 + B.glassY1) / 2;
  const postH = B.postTopY - B.postBottomY;
  const postCY = (B.postBottomY + B.postTopY) / 2;
  const bookMats = B.bookColors.map((c) => stdMat(c, 0.8, 0));
  const shelfWoodMat = stdMat(B.woodColor, 0.85, 0);
  const stoneMatB = stdMat(B.stoneColor, 0.95, 0);
  const darkMatB = stdMat(B.frameColor, 0.55, 0.4);
  const glassMaterials = [];
  const interiorMaterials = [];
  const bookGroundY = [];
  L.bookCells.forEach((def, cellIdx) => {
    const gy = hAt(def.x, def.z);
    bookGroundY.push(gy);
    const frameMat = stdMat(def.colorKey === 'gelb' ? B.gelbColor : B.magentaGrauColor, 0.45, 0.3);
    const g = sub(root, `buecherzelle-${def.id}`, {
      kind: 'buecherzelle', id: def.id, label: def.label, colorKey: def.colorKey,
      x: def.x, z: def.z, ry: def.ry, groundY: gy,
      footprintR: def.footprintR, totalH: B.totalH, roofTopY: gy + B.totalH
    });
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry;
    const plinth = part(g, B.plinthW, B.plinthH, B.plinthW, stoneMatB, 0, B.plinthH / 2, 0);
    plinth.name = `buecherzelle-${def.id}-sockel`;
    plinth.castShadow = false;
    const floor = part(g, B.w + 0.04, 0.06, B.w + 0.04, shelfWoodMat, 0, B.plinthH + 0.03, 0);
    floor.name = `buecherzelle-${def.id}-boden`;
    for (const px of [-0.505, 0.505]) {
      for (const pz of [-0.505, 0.505]) {
        const post = part(g, B.postSize, postH, B.postSize, frameMat, px, postCY, pz);
        post.name = `buecherzelle-${def.id}-pfosten-${px < 0 ? 'west' : 'ost'}-${pz < 0 ? 'nord' : 'sued'}`;
      }
    }
    const roof = part(g, B.plinthW + 0.04, B.roofThick, B.plinthW + 0.04, frameMat,
      0, B.totalH - B.roofThick / 2, 0);
    roof.name = `buecherzelle-${def.id}-dach`;
    const kick = (name, w, d, x, z) => {
      const m = part(g, w, B.glassY0 - B.plinthH, d, frameMat, x, (B.plinthH + B.glassY0) / 2, z);
      m.name = name;
      return m;
    };
    kick(`buecherzelle-${def.id}-brustung-hinten`, B.w, 0.07, 0, -0.515);
    kick(`buecherzelle-${def.id}-brustung-west`, 0.07, B.w, -0.515, 0);
    kick(`buecherzelle-${def.id}-brustung-ost`, 0.07, B.w, 0.515, 0);
    kick(`buecherzelle-${def.id}-brustung-tuer`, B.w, 0.07, 0, 0.515);
    const railY = B.glassY1 + 0.045;
    const rail = (name, w, d, x, z) => {
      const m = part(g, w, 0.09, d, frameMat, x, railY, z);
      m.name = name;
      return m;
    };
    rail(`buecherzelle-${def.id}-kopfleiste-hinten`, B.w, 0.07, 0, -0.515);
    rail(`buecherzelle-${def.id}-kopfleiste-west`, 0.07, B.w, -0.515, 0);
    rail(`buecherzelle-${def.id}-kopfleiste-ost`, 0.07, B.w, 0.515, 0);
    rail(`buecherzelle-${def.id}-kopfleiste-tuer`, B.w, 0.07, 0, 0.515);
    const glassMat = new THREE.MeshStandardMaterial({
      color: B.glassColor, emissive: new THREE.Color(B.glassColor),
      emissiveIntensity: B.glassDayIntensity, roughness: 0.15, metalness: 0.05,
      transparent: true, opacity: B.glassOpacity
    });
    glassMaterials.push(glassMat);
    const interiorMat = new THREE.MeshStandardMaterial({
      color: B.interiorColor, emissive: new THREE.Color(B.interiorColor),
      emissiveIntensity: B.interiorDayIntensity, roughness: 0.7, metalness: 0
    });
    interiorMaterials.push(interiorMat);
    const pane = (name, w, d, x, z, kind) => {
      const m = part(g, w, glassH, d, glassMat, x, glassCY, z);
      m.name = name;
      m.castShadow = false;
      m.userData = { isBuecherzelleGlass: true, kind, id: def.id };
      return m;
    };
    pane(`buecherzelle-${def.id}-glas-hinten`, B.w - 0.12, 0.04, 0, -0.515, 'glasHinten');
    pane(`buecherzelle-${def.id}-glas-west`, 0.04, B.w - 0.12, -0.515, 0, 'glasWest');
    pane(`buecherzelle-${def.id}-glas-ost`, 0.04, B.w - 0.12, 0.515, 0, 'glasOst');
    pane(`buecherzelle-${def.id}-glas-tuer`, 0.74, 0.04, -0.08, 0.515, 'glasTuer');
    const innerBack = part(g, 0.92, glassH, 0.03, interiorMat, 0, glassCY, -0.46);
    innerBack.name = `buecherzelle-${def.id}-innenwand`;
    innerBack.castShadow = false;
    innerBack.userData = { isBuecherzelleInteriorLight: true, kind: 'innenwandLeuchte', id: def.id };
    const ceilingLamp = part(g, 0.68, 0.04, 0.68, interiorMat, 0, B.postTopY - 0.02, 0);
    ceilingLamp.name = `buecherzelle-${def.id}-deckenleuchte`;
    ceilingLamp.castShadow = false;
    ceilingLamp.userData = { isBuecherzelleInteriorLight: true, kind: 'deckenleuchte', id: def.id };
    for (const sx of [-0.44, 0.44]) {
      const upright = part(g, 0.05, 1.5, 0.05, shelfWoodMat, sx, 1.32, -0.34);
      upright.name = `buecherzelle-${def.id}-regalwange-${sx < 0 ? 'west' : 'ost'}`;
    }
    for (let si = 0; si < B.shelfLevels; si++) {
      const shelfY = B.shelfY0 + si * B.shelfStepY;
      const shelf = part(g, 0.96, 0.05, 0.28, shelfWoodMat, 0, shelfY, -0.34);
      shelf.name = `buecherzelle-${def.id}-regalboden-${si}`;
      for (let bi = 0; bi < B.booksPerShelf; bi++) {
        const bookH = 0.3 + (((bi * 37 + si * 13 + cellIdx * 7) % 4) * 0.03);
        const bookW = 0.085 + (((bi * 11 + si) % 3) * 0.012);
        const book = part(g, bookW, bookH, 0.18,
          bookMats[(bi + si * 3 + cellIdx * 2) % bookMats.length],
          -0.4 + bi * 0.133, shelfY + 0.025 + bookH / 2, -0.34,
          ((bi + si) % 3 - 1) * 0.05);
        book.name = `buecherzelle-${def.id}-buch-${si}-${bi}`;
        book.castShadow = false;
      }
    }
    for (let ti = 0; ti < 3; ti++) {
      const stackBook = part(g, 0.34 - ti * 0.03, 0.05, 0.24,
        bookMats[(ti + 1 + cellIdx * 3) % bookMats.length],
        0.27, 0.205 + ti * 0.052, 0.24, (ti - 1) * 0.14);
      stackBook.name = `buecherzelle-${def.id}-buchstapel-${ti}`;
      stackBook.castShadow = false;
    }
    const handle = part(g, 0.05, 0.22, 0.05, darkMatB, 0.36, 1.08, 0.565);
    handle.name = `buecherzelle-${def.id}-tuergriff`;
    const doorSign = canvasPanel(1.02, 0.2, 512, 100,
      def.colorKey === 'gelb' ? 0xf2c117 : 0x96707e, (g2, Wp, Hp) => {
        g2.fillStyle = def.colorKey === 'gelb' ? '#f2c117' : '#96707e';
        g2.fillRect(0, 0, Wp, Hp);
        g2.fillStyle = def.colorKey === 'gelb' ? '#23272b' : '#ffffff';
        g2.textAlign = 'center';
        g2.textBaseline = 'middle';
        g2.font = '900 44px "Red Hat Display", Arial, sans-serif';
        g2.fillText('BUECHERZELLE', Wp / 2, Hp / 2 + 2);
      });
    doorSign.name = `buecherzelle-${def.id}-schild`;
    doorSign.position.set(0, 2.16, 0.555);
    g.add(doorSign);
  });
  /* ----- (2) Landmaschinen-Unterstand: Dach 3,85..4,60 m ----- */
  const S = C.shed;
  const shedGy = hAt(L.shed.x, L.shed.z);
  const shed = sub(root, 'landmaschinen-unterstand', {
    kind: 'landmaschinenUnterstand', id: L.shed.id, label: L.shed.label,
    x: L.shed.x, z: L.shed.z, ry: L.shed.ry, groundY: shedGy,
    footprint: L.shed.footprint, w: L.shed.w, d: L.shed.d,
    roofTopY: shedGy + S.roofTopY, roofFrontY: shedGy + S.roofFrontY
  });
  shed.position.set(L.shed.x, shedGy, L.shed.z);
  shed.rotation.y = L.shed.ry;
  const shedWood = stdMat(S.woodColor, 0.88, 0);
  const shedDarkWood = stdMat(S.darkWoodColor, 0.92, 0);
  const shedRoofMat = stdMat(S.roofColor, 0.85, 0.08);
  const pad = part(shed, S.padW, S.padH, S.padD, stdMat(S.gravelColor, 1, 0), 0, S.padH / 2, 0);
  pad.name = 'shed-pad';
  pad.castShadow = false;
  S.postXs.forEach((px, postIdx) => {
    const pf = part(shed, S.postSize, S.postFrontH, S.postSize, shedDarkWood, px, S.postFrontH / 2, S.postFrontZ);
    pf.name = `shed-pfosten-vorn-${postIdx}`;
    const pb = part(shed, S.postSize, S.postBackH, S.postSize, shedDarkWood, px, S.postBackH / 2, S.postBackZ);
    pb.name = `shed-pfosten-hinten-${postIdx}`;
  });
  const postCount = S.postXs.length * 2;
  const beamF = part(shed, S.postXs[2] - S.postXs[0] + 0.4, S.beamH, 0.24, shedWood,
    0, S.beamFrontBottomY + S.beamH / 2, S.postFrontZ);
  beamF.name = 'shed-traeger-vorn';
  const beamB = part(shed, S.postXs[2] - S.postXs[0] + 0.4, S.beamH, 0.24, shedWood,
    0, S.beamBackBottomY + S.beamH / 2, S.postBackZ);
  beamB.name = 'shed-traeger-hinten';
  const slopeAng0 = Math.atan2(S.roofRise, S.roofRun);
  const roofRiseEff = S.roofRise - S.roofThick * Math.cos(slopeAng0);
  const slopeAng = Math.atan2(roofRiseEff, S.roofRun);
  const slopeLen = Math.hypot(S.roofRun, roofRiseEff);
  const roofMidY = (S.roofTopY + S.roofFrontY) / 2;
  const roofSlab = part(shed, S.roofW, S.roofThick, slopeLen, shedRoofMat, 0, roofMidY, 0);
  roofSlab.name = 'shed-dach';
  roofSlab.rotation.x = slopeAng;
  for (let pi = 0; pi < 3; pi++) {
    const pz = -2.2 + pi * 2.2;
    const topFaceY = roofMidY + (S.roofThick / 2) * Math.cos(slopeAng) - (roofRiseEff * pz) / S.roofRun;
    const batten = part(shed, S.roofW - 0.6, 0.08, 0.14, shedDarkWood,
      0, topFaceY - S.roofThick / Math.cos(slopeAng) - 0.02, pz);
    batten.name = `shed-dachlatte-${pi}`;
    batten.rotation.x = slopeAng;
  }
  const ridge = part(shed, S.roofW, 0.14, 0.24, shedDarkWood, 0, S.roofTopY - 0.2, -S.roofRun / 2 + 0.12);
  ridge.name = 'shed-dachfirst-traeger';
  for (let ri = 0; ri < 6; ri++) {
    const plank = part(shed, 10.02, 0.56, 0.06, ri % 2 === 0 ? shedWood : shedDarkWood,
      0, 0.45 + ri * 0.62, S.postBackZ);
    plank.name = `shed-rueckwand-brett-${ri}`;
  }
  for (const bx of [-4, -1.33, 1.33, 4]) {
    const batten = part(shed, 0.12, 3.4, 0.05, shedDarkWood, bx, 1.9, S.postBackZ + 0.06);
    batten.name = `shed-rueckwand-latte-${bx < 0 ? 'west' : 'ost'}-${Math.abs(bx)}`;
  }
  const crateMats = [stdMat(0xa8845a, 0.9, 0), stdMat(0x7a6a4a, 0.92, 0), stdMat(0x5d7a44, 0.85, 0.05)];
  S.pallets.forEach((pdef, stackIdx) => {
    const pg = sub(shed, `shed-palette-${stackIdx}`, {
      kind: 'palettenstapel', id: `palette-${stackIdx}`,
      x: L.shed.x + pdef.dx, z: L.shed.z + pdef.dz, ry: 0, groundY: shedGy,
      layers: pdef.layers, footprintR: 0.9
    });
    pg.position.set(pdef.dx, 0, pdef.dz);
    const base = part(pg, 1.25, 0.09, 1.05, shedWood, 0, S.padH + 0.045, 0);
    base.name = `shed-palette-${stackIdx}-unterbau`;
    for (let li = 0; li < pdef.layers; li++) {
      const crate = part(pg, 1.1, 0.42, 0.9, crateMats[(li + stackIdx) % crateMats.length],
        (li % 2 === 0 ? 0.03 : -0.03), S.padH + 0.09 + 0.21 + li * 0.44, 0,
        (li % 2 === 0 ? 0.05 : -0.04));
      crate.name = `shed-palette-${stackIdx}-kiste-${li}`;
    }
    const strap = part(pg, 1.14, pdef.layers * 0.44, 0.07, darkMatB, 0,
      S.padH + 0.09 + (pdef.layers * 0.44) / 2, 0.47);
    strap.name = `shed-palette-${stackIdx}-spannband`;
    strap.castShadow = false;
  });
  /* ----- (3) Naturstein-Bachdurchlass & Wanderbank ----- */
  const U = C.culvert;
  const culvertGy = hAt(L.culvert.x, L.culvert.z);
  const culvert = sub(root, 'bachdurchlass', {
    kind: 'bachdurchlass', id: L.culvert.id, label: L.culvert.label,
    x: L.culvert.x, z: L.culvert.z, ry: L.culvert.ry, groundY: culvertGy,
    footprint: L.culvert.footprint, railingTopY: culvertGy + U.railingTopY
  });
  culvert.position.set(L.culvert.x, culvertGy, L.culvert.z);
  culvert.rotation.y = L.culvert.ry;
  const stoneMatU = stdMat(U.stoneColor, 0.97, 0);
  const capMatU = stdMat(U.capColor, 0.95, 0);
  const railWoodMat = stdMat(U.railWoodColor, 0.9, 0);
  const bed = part(culvert, U.bedW, 0.06, U.bedD, stdMat(U.bedColor, 1, 0), 0, 0.03, 0);
  bed.name = 'culvert-grabenbett';
  bed.castShadow = false;
  const water = part(culvert, U.waterW, 0.08, U.waterD, stdMat(U.waterColor, 0.2, 0.15), 0, U.waterTopY - 0.04, 0);
  water.name = 'culvert-wasser';
  water.castShadow = false;
  water.userData = { isCulvertWater: true, kind: 'grabenwasser', id: L.culvert.id };
  const pathSlab = part(culvert, U.pathW, U.pathTopY - 0.13, U.pathLen, capMatU, 0, (U.pathTopY + 0.13) / 2, 0);
  pathSlab.name = 'culvert-ueberfahrt-platte';
  for (const side of [-1, 1]) {
    const tag = side < 0 ? 'west' : 'ost';
    const wall = part(culvert, U.parapetThick, U.parapetH, U.parapetLen, stoneMatU,
      side * U.parapetOffX, U.parapetH / 2, 0);
    wall.name = `culvert-brustung-${tag}`;
    const cap = part(culvert, U.capThick, U.capH, U.parapetLen + 0.1, capMatU,
      side * U.parapetOffX, U.capTopY - U.capH / 2, 0);
    cap.name = `culvert-abdeckung-${tag}`;
    U.railPostYs.forEach((pz, postIdx) => {
      const rp = part(culvert, 0.09, U.railY - U.capTopY + 0.04, 0.09, railWoodMat,
        side * U.parapetOffX, (U.capTopY + U.railY + 0.04) / 2 - 0.02, pz);
      rp.name = `culvert-gelaender-pfosten-${tag}-${postIdx}`;
    });
    const topRail = part(culvert, 0.11, U.railThick, U.parapetLen, railWoodMat,
      side * U.parapetOffX, U.railY, 0);
    topRail.name = `culvert-gelaender-handlauf-${tag}`;
    const midRail = part(culvert, 0.07, 0.06, U.parapetLen - 0.2, railWoodMat,
      side * U.parapetOffX, 0.84, 0);
    midRail.name = `culvert-gelaender-mitte-${tag}`;
  }
  for (const side of [-1, 1]) {
    const head = part(culvert, 0.5, 0.38, U.bedD, stoneMatU, side * (U.waterW / 2 + 0.2), 0.19, 0);
    head.name = side < 0 ? 'culvert-stirnwand-west' : 'culvert-stirnwand-ost';
  }
  const benchDef = L.culvert.bench;
  const benchGy = hAt(benchDef.x, benchDef.z);
  const bench = sub(culvert, 'wanderbank', {
    kind: 'wanderbank', id: benchDef.id, label: benchDef.label,
    x: benchDef.x, z: benchDef.z, ry: benchDef.ry, groundY: benchGy,
    footprintR: benchDef.footprintR, seatTopY: benchGy + U.benchSeatY + 0.035
  });
  bench.position.set(benchDef.x - L.culvert.x, benchGy - culvertGy, benchDef.z - L.culvert.z);
  bench.rotation.y = benchDef.ry;
  const benchWoodMat = stdMat(U.benchWoodColor, 0.88, 0);
  const benchSteelMat = stdMat(U.capColor, 0.5, 0.5);
  const benchSeat = part(bench, U.benchSeatW, 0.07, 0.5, benchWoodMat, 0, U.benchSeatY, 0);
  benchSeat.name = 'culvert-wanderbank-sitz';
  [0.78, 0.96].forEach((by, bi) => {
    const backPlank = part(bench, U.benchSeatW, 0.14, 0.05, benchWoodMat, 0, by, -0.28);
    backPlank.rotation.x = -0.12;
    backPlank.name = `culvert-wanderbank-lehne-${bi}`;
  });
  for (const sx of [-0.8, 0.8]) {
    const legF = part(bench, 0.08, U.benchSeatY, 0.08, benchSteelMat, sx, U.benchSeatY / 2, 0.15);
    legF.name = `culvert-wanderbank-bein-vorn-${sx < 0 ? 'west' : 'ost'}`;
    const legB = part(bench, 0.08, U.benchSeatY, 0.08, benchSteelMat, sx, U.benchSeatY / 2, -0.15);
    legB.name = `culvert-wanderbank-bein-hinten-${sx < 0 ? 'west' : 'ost'}`;
    const backPost = part(bench, 0.08, 0.55, 0.08, benchSteelMat, sx, 0.72, -0.28);
    backPost.rotation.x = -0.12;
    backPost.name = `culvert-wanderbank-lehnenpfosten-${sx < 0 ? 'west' : 'ost'}`;
  }
  /* ----- (4) 2 beleuchtete Busfahrplan-Stelen, 2,80 m ----- */
  const T = C.stele;
  const anthraciteMat = stdMat(T.anthraciteColor, 0.5, 0.55);
  const yellowMat = stdMat(T.yellowColor, 0.5, 0.15);
  const timetableMaterials = [];
  const steleGroundY = [];
  for (const def of L.steles) {
    const gy = hAt(def.x, def.z);
    steleGroundY.push(gy);
    const g = sub(root, `busstele-${def.id}`, {
      kind: 'busfahrplanStele', id: def.id, label: def.label, roadId: def.roadId,
      x: def.x, z: def.z, ry: def.ry, groundY: gy,
      footprintR: def.footprintR, totalH: T.totalH,
      headY0: gy + T.headY0, headY1: gy + T.headY1,
      caseY0: gy + T.caseY0, caseY1: gy + T.caseY1
    });
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry;
    const plinth = part(g, 0.78, 0.12, 0.52, anthraciteMat, 0, 0.06, 0);
    plinth.name = `busstele-${def.id}-sockel`;
    const body = part(g, T.bodyW, T.totalH, T.bodyD, anthraciteMat, 0, T.totalH / 2, 0);
    body.name = `busstele-${def.id}-koerper`;
    const headH = T.headY1 - T.headY0;
    const head = part(g, T.headW, headH, T.headD, yellowMat, 0, T.headY0 + headH / 2, 0);
    head.name = `busstele-${def.id}-kopf`;
    const headSign = canvasPanel(0.56, 0.3, 256, 144, T.yellowColor, (g2, Wp, Hp) => {
      g2.fillStyle = '#f2c117';
      g2.fillRect(0, 0, Wp, Hp);
      g2.fillStyle = '#111111';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.font = '900 74px "Red Hat Display", Arial, sans-serif';
      g2.fillText('BUS', Wp / 2, Hp / 2 + 2);
    });
    headSign.name = `busstele-${def.id}-kopfschild`;
    headSign.position.set(0, T.headY0 + headH / 2, T.headD / 2 + 0.006);
    g.add(headSign);
    const caseH = T.caseY1 - T.caseY0;
    const caseCY = (T.caseY0 + T.caseY1) / 2;
    const housing = part(g, T.caseW + 0.08, caseH + 0.08, 0.1, anthraciteMat, 0, caseCY, T.bodyD / 2 + 0.04);
    housing.name = `busstele-${def.id}-kasten-gehaeuse`;
    const sheet = canvasPanel(0.44, caseH - 0.12, 384, 800, 0xf4f1e6, (g2, Wp, Hp) => {
      g2.fillStyle = '#f4f1e6';
      g2.fillRect(0, 0, Wp, Hp);
      g2.fillStyle = '#2e4a3a';
      g2.fillRect(0, 0, Wp, 84);
      g2.fillStyle = '#ffffff';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.font = '900 44px "Red Hat Display", Arial, sans-serif';
      g2.fillText('FAHRPLAN', Wp / 2, 44);
      g2.fillStyle = '#22303a';
      g2.font = '800 34px "Red Hat Display", Arial, sans-serif';
      g2.fillText('HESEPE', Wp / 2, 122);
      g2.fillStyle = '#b8ab84';
      for (let li = 0; li < 7; li++) g2.fillRect(28, 160 + li * 34, Wp - 56 - (li % 3) * 28, 12);
      g2.fillStyle = '#2e4a3a';
      g2.font = '700 26px "Red Hat Text", Arial, sans-serif';
      g2.fillText('Dorfbus · Bahnhof · B218', Wp / 2, Hp - 26);
    });
    sheet.name = `busstele-${def.id}-fahrplan-blatt`;
    sheet.position.set(0, caseCY, T.bodyD / 2 + 0.095);
    g.add(sheet);
    const caseGlassMat = new THREE.MeshStandardMaterial({
      color: T.caseColor, emissive: new THREE.Color(T.caseColor),
      emissiveIntensity: T.caseDayIntensity, roughness: 0.25, metalness: 0.05,
      transparent: true, opacity: T.caseOpacity
    });
    timetableMaterials.push(caseGlassMat);
    const caseGlass = part(g, T.caseW, caseH, 0.04, caseGlassMat, 0, caseCY, T.bodyD / 2 + 0.115);
    caseGlass.name = `busstele-${def.id}-fahrplan-glas`;
    caseGlass.castShadow = false;
    caseGlass.userData = { isBusSteleTimetable: true, kind: 'fahrplanKastenGlas', id: def.id };
    const lowerPanel = canvasPanel(0.46, 0.52, 384, 440, 0x2e3236, (g2, Wp, Hp) => {
      g2.fillStyle = '#2e3236';
      g2.fillRect(0, 0, Wp, Hp);
      g2.fillStyle = '#f2c117';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.font = '900 52px "Red Hat Display", Arial, sans-serif';
      g2.fillText('HESEPE', Wp / 2, 58);
      g2.fillStyle = '#f3e9cf';
      g2.font = '700 30px "Red Hat Text", Arial, sans-serif';
      g2.fillText('Dorfbus Haltestelle', Wp / 2, 116);
      g2.fillStyle = '#8a929c';
      for (let li = 0; li < 4; li++) g2.fillRect(30, 160 + li * 32, Wp - 60 - li * 20, 10);
    });
    lowerPanel.name = `busstele-${def.id}-ortstafel`;
    lowerPanel.position.set(0, 0.62, T.bodyD / 2 + 0.006);
    g.add(lowerPanel);
  }
  root.userData.groupCount = root.children.length;
  root.userData.bookCellCount = L.bookCells.length;
  root.userData.shedCount = 1;
  root.userData.shedPostCount = postCount;
  root.userData.palletStackCount = S.pallets.length;
  root.userData.culvertCount = 1;
  root.userData.wanderBenchCount = 1;
  root.userData.steleCount = L.steles.length;
  root.userData.bookCellGroundY = bookGroundY;
  root.userData.shedGroundY = shedGy;
  root.userData.culvertGroundY = culvertGy;
  root.userData.benchGroundY = benchGy;
  root.userData.steleGroundY = steleGroundY;
  root.userData.glassMaterials = glassMaterials;
  root.userData.interiorMaterials = interiorMaterials;
  root.userData.timetableMaterials = timetableMaterials;
  root.userData.shedRoofTopY = shedGy + S.roofTopY;
  root.userData.shedRoofFrontY = shedGy + S.roofFrontY;
  root.userData.railingTopY = culvertGy + U.railingTopY;
  root.traverse((o) => { o.userData.isDynamicEffect = true; });
  return root;
}
/* Schaltet Buecherzellen-Glas (tags 0,18, abends/nachts 1,8),
   Buecherzellen-Innenlichter (tags 0,3, abends/nachts 2,6) und
   die beleuchteten Fahrplan-Kaesten der Stelen (tags 0,25,
   abends/nachts 2,2) ueber reines emissive um - 0 neue
   PointLights. Ohne Baum: Zaehler 0, die Intensitaeten trotzdem
   als reine Regeln zurueckgegeben (NaN-sicher). */
export function updateBuecherzelleP46(p46, hour) {
  const glassIntensity = buecherzelleGlassIntensityAt(hour);
  const interiorIntensity = buecherzelleInteriorIntensityAt(hour);
  const timetableIntensity = busSteleTimetableIntensityAt(hour);
  let glassPanels = 0;
  let interiorLights = 0;
  let timetables = 0;
  if (p46 && typeof p46.traverse === 'function') {
    p46.traverse((o) => {
      if (!o || !o.userData || !o.material || !('emissiveIntensity' in o.material)) return;
      if (o.userData.isBuecherzelleGlass) {
        o.material.emissiveIntensity = glassIntensity;
        glassPanels++;
      }
      if (o.userData.isBuecherzelleInteriorLight) {
        o.material.emissiveIntensity = interiorIntensity;
        interiorLights++;
      }
      if (o.userData.isBusSteleTimetable) {
        o.material.emissiveIntensity = timetableIntensity;
        timetables++;
      }
    });
  }
  return { glassPanels, interiorLights, timetables, glassIntensity, interiorIntensity, timetableIntensity };
}

/* ---- Grafik-Detail Pfeiler 47 (Web, echte 1:1-Proportionen):
   3 schmiedeeiserne beleuchtete Dorfladen-Ausleger (BAECKEREI,
   GASTHOF, POST; Gesamt-Oberkante 3,60 m, Tafel-Unterkante
   3,20 m, also >= 3,20 m Kopffreiheit) an 3 zentralen Gebaeude-
   fassaden der zweiten Dorfreihe (Hausfronten z = 46, Tueren in
   haus3 / haus10 / haus23 jeweils rund 4,7 m abseits der Ausle-
   gerachsen, fernab vom Apothekenkreuz aus Pfeiler 36 bei
   (19,2 / 21,2)), historische Dorf-Schwengelpumpe mit Natur-
   stein-Trog (2,40 m) auf dem freien Dorfplatz-Eckchen am
   suedlichen Festwiesen-Rand (-20, 68; naechste Fahrbahnmitte
   Hauptstrasse z = 32 in 36,0 m Entfernung) mit blauem Wasser,
   gruener Gusseisen-Pumpe, Schwengel-Hebel und Gedenktafel-
   Laternchen, kommunales Streugut- und Kaminholz-Depot (2,85 m)
   auf freier Gewerbe-Randflaeche (260, -70; >= 26 m abseits der
   Sonderpostenhalle und des Busdepot-Carports aus Pfeiler 44)
   mit Holz-Unterstand, 2 gelben Streugut-Kisten
   (1,10 m) und Kaminholzstapel sowie 4 beleuchtete Campus- und
   Dorf-Wegweiser-Stelen (2,95 m) an markanten Knotenpunkten
   (>= 4,5 m ab Fahrbahnmitte): LAB-Suedtor (-12, -20), Kirche-
   Nordost-Ecke Ortskern (267, 63,5), Bahnhofstrasse Nordwest
   (340, 26,5) und Gewerbe-Ring Hauptstrasse (205, 26,5), je mit
   2 Pfeiltafeln und warmem Kopf-Leuchtkasten (2,40..2,95 m).
   Alles als EINE Gruppe `hesepe-trade-totems-p47`
   (userData.isDynamicEffect = true, 0 neue PointLights,
   statisches Welt-Mesh-Budget unveraendert 353 / 27 / 3985).
   Ausleger-Tafeln, Pumpen-Laternchen und Stelen-Leuchtkasten
   leuchten rein ueber emissiveIntensity (tags dezent, abends/
   nachts bei hour >= 19 || hour < 6 kraeftig) und folgen in
   updateTradeTotemsP47 der Stunde. Alle Teile stehen exakt
   auf heightAt (Standard: groundHeightAt), Spieler 1,75 m. ---- */
export const TRADE_TOTEMS_P47_CFG = {
  reference: { playerH: 1.75 },
  tradeSign: {
    totalH: 3.6, signBottomY: 3.2, signTopY: 3.6, signH: 0.4, signCenterY: 3.4,
    panelLenM: 1.05, panelThickM: 0.06, panelCenterZ: 0.62,
    bracketLenM: 1.15, bracketY: 3.55, bracketH: 0.1,
    wallPlateW: 0.28, wallPlateH: 0.55, wallPlateBottomY: 3.05,
    finialR: 0.045, scrollR: 0.16,
    panelDayIntensity: 0.35, panelNightIntensity: 2.3, panelEmissive: 0xffc46b,
    ironColor: 0x23272b, ironDarkColor: 0x17191c, panelColor: 0xf3e2b8,
    minHeadroomM: 3.2
  },
  pump: {
    totalH: 2.4,
    plinthW: 3.4, plinthD: 2.6, plinthH: 0.12,
    troughW: 2.2, troughD: 0.95, troughBottomY: 0.12, troughTopY: 0.62, troughWallT: 0.14,
    waterTopY: 0.52, waterColor: 0x2e6b9a,
    columnTopY: 1.53, spoutY: 1.3, leverY: 1.92,
    lanternPostX: 1.25, lanternPostZ: -0.85,
    lanternBottomY: 2.02, lanternTopY: 2.4, lanternGlassY0: 2.06, lanternGlassY1: 2.26,
    lanternDayIntensity: 0.25, lanternNightIntensity: 2.1, lanternEmissive: 0xffd9a0,
    ironGreen: 0x1f5a36, stoneColor: 0x9a9484, stoneDarkColor: 0x7d786a,
    bronzeColor: 0x8a6a3d, woodColor: 0x8a6a3d,
    minRoadClearM: 5.0
  },
  depot: {
    totalH: 2.85, roofTopY: 2.85, roofThick: 0.14, roofW: 6.0, roofD: 3.4, roofCenterZ: -0.7,
    postH: 2.71, postSize: 0.14, postX: 2.6, postZBack: -2.0, postZFront: 0.6, beamY: 2.58,
    slabW: 6.4, slabD: 4.2, slabH: 0.1,
    gritBoxW: 1.35, gritBoxD: 0.75, gritBoxH: 1.1, gritBodyH: 0.9, gritLidH: 0.1,
    gritColor: 0xf2c117, gritLidColor: 0xd9a41e, gritSlotColor: 0x23272b,
    woodPileW: 2.3, logR: 0.085, logLen: 2.2,
    woodColor: 0x8a6a3d, woodDarkColor: 0x6b4f2a, slabColor: 0x9a9484,
    minRoadClearM: 6.0, minBuildingClearM: 6.0
  },
  stele: {
    totalH: 2.95, lightBoxBottomY: 2.4, lightBoxTopY: 2.95, lightBoxH: 0.55,
    lightBoxW: 0.64, lightBoxD: 0.22, lensW: 0.52, lensH: 0.43,
    postW: 0.28, postD: 0.18, postBottomY: 0.12, postTopY: 2.4,
    panelW: 1.55, panelH: 0.34, panelUpperY: 2.12, panelLowerY: 1.75,
    lightDayIntensity: 0.3, lightNightIntensity: 2.2, lightEmissive: 0xffd9a0,
    steelColor: 0x39424e, frameColor: 0x23272b, panelColor: 0x2456a8,
    minCentreClearM: 4.5
  }
};

export const TRADE_TOTEMS_P47_LAYOUT = {
  /* Ausleger an den Hausfronten der zweiten Dorfreihe: Fassade je
     z = 46 (Gebaeude-Mittelpunkt z = 49, Tiefe 6), Ausleger zeigt
     nach Norden zur Hauptstrasse (ry = PI, lokales +Z nach -Z),
     Tueren der Haeuser bei x = 1,76 / 17,76 / -38,24. */
  tradeSigns: [
    {
      id: 'baeckerei', label: 'Schmiedeeiserner Baeckerei-Ausleger', text: 'BAECKEREI',
      faceBg: '#f3e2b8', faceFg: '#5a3418', fallback: 0xf3e2b8,
      x: 6.5, z: 46, facadeZ: 46, buildingId: 'haus3', buildingX: 4, buildingZ: 49,
      doorX: 1.76, ry: Math.PI, footprint: { hw: 0.5, hd: 0.7 }
    },
    {
      id: 'gasthof', label: 'Schmiedeeiserner Gasthof-Ausleger', text: 'GASTHOF',
      faceBg: '#31456b', faceFg: '#f3e9cf', fallback: 0x31456b,
      x: 22.5, z: 46, facadeZ: 46, buildingId: 'haus10', buildingX: 20, buildingZ: 49,
      doorX: 17.76, ry: Math.PI, footprint: { hw: 0.5, hd: 0.7 }
    },
    {
      id: 'post', label: 'Schmiedeeiserner Post-Ausleger', text: 'POST',
      faceBg: '#e8c832', faceFg: '#23272b', fallback: 0xe8c832,
      x: -33.5, z: 46, facadeZ: 46, buildingId: 'haus23', buildingX: -36, buildingZ: 49,
      doorX: -38.24, ry: Math.PI, footprint: { hw: 0.5, hd: 0.7 }
    }
  ],
  pump: {
    id: 'dorfpumpe', label: 'Historische Dorf-Schwengelpumpe mit Naturstein-Trog',
    x: -20, z: 68, ry: 0.3, footprint: { hw: 1.9, hd: 1.6 }, obstacleR: 1.7
  },
  depot: {
    id: 'kommunaldepot', label: 'Kommunal-Streugut- und Kaminholz-Depot',
    x: 260, z: -70, ry: 0, footprint: { hw: 3.4, hd: 2.5 },
    gritBoxes: [
      { id: 'west', dx: -2.0, dz: 1.15 },
      { id: 'ost', dx: -0.45, dz: 1.15 }
    ],
    woodPile: { dx: 1.85, dz: -0.75 }
  },
  steles: [
    {
      id: 'lab-suedtor', label: 'Beleuchtete Campus-Stele LAB-Suedtor',
      x: -12, z: -20, ry: Math.PI, footprintR: 0.5,
      targets: [
        { text: 'LAB CAMPUS', dir: 'right' },
        { text: 'HESEPE DORF', dir: 'left' }
      ]
    },
    {
      id: 'kirche-nordost', label: 'Beleuchtete Wegweiser-Stele Kirche Nordost',
      x: 267, z: 63.5, ry: Math.PI, footprintR: 0.5,
      targets: [
        { text: 'KIRCHE ST. MARTIN', dir: 'left' },
        { text: 'GRUNDSCHULE', dir: 'right' }
      ]
    },
    {
      id: 'bahnhof-nordwest', label: 'Beleuchtete Wegweiser-Stele Bahnhof Nordwest',
      x: 340, z: 26.5, ry: Math.PI / 2, footprintR: 0.5,
      targets: [
        { text: 'BAHNHOF HESEPE', dir: 'right' },
        { text: 'IM REHHAGEN', dir: 'left' }
      ]
    },
    {
      id: 'gewerbe-ring', label: 'Beleuchtete Wegweiser-Stele Gewerbe-Ring',
      x: 205, z: 26.5, ry: -Math.PI / 2, footprintR: 0.5,
      targets: [
        { text: 'GEWERBE B68', dir: 'right' },
        { text: 'DORFKERN', dir: 'left' }
      ]
    }
  ]
};
export function tradeTotemsGlowAt(hour) {
  const night = ruralLightOnAt(hour);
  const C = TRADE_TOTEMS_P47_CFG;
  return {
    sign: night ? C.tradeSign.panelNightIntensity : C.tradeSign.panelDayIntensity,
    lantern: night ? C.pump.lanternNightIntensity : C.pump.lanternDayIntensity,
    stele: night ? C.stele.lightNightIntensity : C.stele.lightDayIntensity
  };
}
/* Alle Teile als EINE Gruppe `hesepe-trade-totems-p47`
   (userData.isDynamicEffect = true, 0 neue PointLights): die
   3 Ausleger mit Wandplatte, Schmiede-Arm, Strebe, Scroll-Ring,
   Endkugel und leuchtender Tafel beidseitig mit Schriftbild;
   die Schwengelpumpe mit Steinsockel, Naturstein-Trog, blauem
   Wasser, Gusseisen-Saeule, Ausguss, Schwengel-Hebel und
   Gedenktafel-Laternchen; das Depot mit Platte, 4 Holzpfosten,
   Dach, 2 Streugut-Kisten und Kaminholzstapel; die 4 Stelen
   mit Fuss, Stahlpfosten, 2 Pfeiltafeln und Leuchtkasten.
   Jede Untergruppe steht exakt auf heightAt (Standard:
   groundHeightAt) und traegt kind/id/label/x/z/groundY in
   ihren userData; Tafeln (isTradeSignPanel), Laternchen
   (isPumpLantern) und Leuchtkasten-Linsen (isSteleLightBox)
   werden von updateTradeTotemsP47 gesteuert. */
export function createTradeTotemsP47(heightAt = groundHeightAt) {
  const hAt = typeof heightAt === 'function' ? heightAt : groundHeightAt;
  const C = TRADE_TOTEMS_P47_CFG;
  const L = TRADE_TOTEMS_P47_LAYOUT;
  const root = new THREE.Group();
  root.name = 'hesepe-trade-totems-p47';
  root.userData.isDynamicEffect = true;
  const part = (parent, w, h, d, mat, x, y, z, ry = 0) => {
    const m = boxMesh(parent, w, h, d, mat, x, y, z, ry);
    m.castShadow = true;
    return m;
  };
  const cyl = (parent, rTop, rBot, h, mat, x, y, z, seg = 14) => {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(rTop, rBot, h, seg), mat);
    m.position.set(x, y, z);
    m.castShadow = true;
    m.receiveShadow = true;
    parent.add(m);
    return m;
  };
  const beamBetween = (parent, ax, ay, az, bx, by, bz, thick, mat, name) => {
    const a = new THREE.Vector3(ax, ay, az);
    const b = new THREE.Vector3(bx, by, bz);
    const len = a.distanceTo(b);
    const m = new THREE.Mesh(new THREE.BoxGeometry(thick, len, thick), mat);
    m.position.copy(a).add(b).multiplyScalar(0.5);
    m.quaternion.setFromUnitVectors(
      new THREE.Vector3(0, 1, 0), b.clone().sub(a).normalize());
    m.castShadow = true;
    if (name) m.name = name;
    parent.add(m);
    return m;
  };
  const sub = (name, kind, def, extra) => {
    const gy = hAt(def.x, def.z);
    const g = new THREE.Group();
    g.name = name;
    g.position.set(def.x, gy, def.z);
    g.rotation.y = def.ry || 0;
    g.userData = {
      isTradeTotemsP47: true, kind, id: def.id, label: def.label,
      x: def.x, z: def.z, ry: def.ry || 0, groundY: gy, ...(extra || {})
    };
    root.add(g);
    return g;
  };

  /* ----- 1. Schmiedeeiserne Dorfladen-Ausleger, 3,60 m ----- */
  const TS = C.tradeSign;
  const ironMat = stdMat(TS.ironColor, 0.5, 0.6);
  const ironDarkMat = stdMat(TS.ironDarkColor, 0.55, 0.5);
  const signPanelMat = new THREE.MeshStandardMaterial({
    color: TS.panelColor, emissive: new THREE.Color(TS.panelEmissive),
    emissiveIntensity: TS.panelDayIntensity, roughness: 0.5, metalness: 0.05
  });
  for (const def of L.tradeSigns) {
    const gy = hAt(def.x, def.z);
    const g = sub(`trade-sign-p47-${def.id}`, 'tradeSign', def, {
      text: def.text, facadeZ: def.facadeZ, buildingId: def.buildingId,
      doorX: def.doorX, doorClearM: Math.abs(def.x - def.doorX),
      footprintR: 0.75, totalH: TS.totalH,
      signBottomY: gy + TS.signBottomY, signTopY: gy + TS.signTopY,
      headroomM: TS.signBottomY
    });
    const plate = part(g, TS.wallPlateW, TS.wallPlateH, 0.06, ironDarkMat,
      0, TS.wallPlateBottomY + TS.wallPlateH / 2, -0.01);
    plate.name = `trade-sign-p47-${def.id}-wallplate`;
    for (const sy of [TS.wallPlateBottomY + 0.09, TS.signTopY - 0.09]) {
      const screw = cyl(g, 0.028, 0.028, 0.05, ironMat, 0, sy, 0.03, 8);
      screw.rotation.x = Math.PI / 2;
      screw.name = `trade-sign-p47-${def.id}-screw`;
    }
    const arm = part(g, 0.07, TS.bracketH, TS.bracketLenM, ironMat,
      0, TS.bracketY, TS.bracketLenM / 2);
    arm.name = `trade-sign-p47-${def.id}-arm`;
    beamBetween(g, 0, 3.08, 0.03, 0, TS.bracketY - 0.02, TS.bracketLenM - 0.18,
      0.05, ironMat, `trade-sign-p47-${def.id}-brace`);
    for (const sx of [-1, 1]) {
      const scroll = new THREE.Mesh(new THREE.TorusGeometry(TS.scrollR, 0.024, 8, 20), ironMat);
      scroll.name = `trade-sign-p47-${def.id}-scroll-${sx < 0 ? 'west' : 'ost'}`;
      scroll.position.set(sx * 0.13, 3.4, 0.34);
      scroll.rotation.y = Math.PI / 2;
      scroll.castShadow = true;
      g.add(scroll);
    }
    const finial = new THREE.Mesh(new THREE.SphereGeometry(TS.finialR, 12, 10), ironDarkMat);
    finial.name = `trade-sign-p47-${def.id}-finial`;
    finial.position.set(0, TS.totalH - TS.finialR, TS.bracketLenM);
    finial.castShadow = true;
    g.add(finial);
    const finialTip = cyl(g, 0.012, 0.03, 0.07, ironDarkMat, 0, TS.totalH - 0.035, TS.bracketLenM, 8);
    finialTip.name = `trade-sign-p47-${def.id}-finialtip`;
    const panel = part(g, TS.panelThickM, TS.signH, TS.panelLenM, signPanelMat,
      0, TS.signCenterY, TS.panelCenterZ);
    panel.name = `trade-sign-p47-${def.id}-panel`;
    panel.castShadow = false;
    panel.userData = {
      isTradeSignPanel: true, kind: 'tradeSignPanel', id: def.id, text: def.text,
      x: def.x, z: def.z, groundY: gy
    };
    for (const hz of [TS.panelCenterZ - 0.38, TS.panelCenterZ + 0.38]) {
      const strap = part(g, 0.05, 0.12, 0.05, ironMat, 0, TS.signTopY - 0.04, hz);
      strap.name = `trade-sign-p47-${def.id}-strap`;
    }
    for (const side of [-1, 1]) {
      const face = canvasPanel(TS.panelLenM, TS.signH, 640, 244, def.fallback, (g2, Wp, Hp) => {
        g2.fillStyle = def.faceBg;
        g2.fillRect(0, 0, Wp, Hp);
        g2.strokeStyle = def.faceFg;
        g2.lineWidth = 10;
        g2.strokeRect(10, 10, Wp - 20, Hp - 20);
        g2.fillStyle = def.faceFg;
        g2.textAlign = 'center';
        g2.textBaseline = 'middle';
        let size = 92;
        g2.font = `900 ${size}px "Red Hat Display", Arial, sans-serif`;
        while (size > 30 && g2.measureText(def.text).width > Wp - 70) {
          size -= 6;
          g2.font = `900 ${size}px "Red Hat Display", Arial, sans-serif`;
        }
        g2.fillText(def.text, Wp / 2, Hp / 2 + 3);
      });
      face.name = `trade-sign-p47-${def.id}-face-${side < 0 ? 'west' : 'ost'}`;
      face.position.set(side * (TS.panelThickM / 2 + 0.008), TS.signCenterY, TS.panelCenterZ);
      face.rotation.y = side * Math.PI / 2;
      face.material.side = THREE.FrontSide;
      face.userData = {
        isTradeSignFace: true, kind: 'tradeSignFace', id: def.id, text: def.text, side
      };
      g.add(face);
    }
  }

  /* ----- 2. Dorf-Schwengelpumpe mit Naturstein-Trog, 2,40 m ----- */
  const PU = C.pump;
  {
    const def = L.pump;
    const gy = hAt(def.x, def.z);
    const g = sub('village-pump-p47', 'schwengelpumpe', def, {
      footprintR: def.obstacleR, totalH: PU.totalH,
      troughTopY: gy + PU.troughTopY, waterTopY: gy + PU.waterTopY,
      lanternTopY: gy + PU.lanternTopY
    });
    const stoneMat = stdMat(PU.stoneColor, 0.95, 0);
    const stoneDarkMat = stdMat(PU.stoneDarkColor, 0.95, 0);
    const greenMat = stdMat(PU.ironGreen, 0.5, 0.45);
    const woodMatP = stdMat(PU.woodColor, 0.85, 0);
    const plinth = part(g, PU.plinthW, PU.plinthH, PU.plinthD, stoneDarkMat, 0, PU.plinthH / 2, 0);
    plinth.name = 'village-pump-p47-plinth';
    plinth.castShadow = false;
    const troughH = PU.troughTopY - PU.troughBottomY;
    const troughCy = PU.troughBottomY + troughH / 2;
    const troughCz = 0.55;
    part(g, PU.troughW, troughH, PU.troughWallT, stoneMat, 0, troughCy, troughCz - PU.troughD / 2 + PU.troughWallT / 2)
      .name = 'village-pump-p47-trough-back';
    part(g, PU.troughW, troughH, PU.troughWallT, stoneMat, 0, troughCy, troughCz + PU.troughD / 2 - PU.troughWallT / 2)
      .name = 'village-pump-p47-trough-front';
    for (const sx of [-1, 1]) {
      part(g, PU.troughWallT, troughH, PU.troughD - 2 * PU.troughWallT, stoneMat,
        sx * (PU.troughW / 2 - PU.troughWallT / 2), troughCy, troughCz)
        .name = `village-pump-p47-trough-side-${sx < 0 ? 'west' : 'ost'}`;
    }
    part(g, PU.troughW - 0.1, 0.07, PU.troughD - 0.1, stoneDarkMat, 0, PU.troughBottomY + 0.035, troughCz)
      .name = 'village-pump-p47-trough-floor';
    const water = part(g, PU.troughW - 2 * PU.troughWallT, 0.06, PU.troughD - 2 * PU.troughWallT,
      stdMat(PU.waterColor, 0.22, 0.1), 0, PU.waterTopY - 0.03, troughCz);
    water.name = 'village-pump-p47-water';
    water.castShadow = false;
    water.userData = { isPumpWater: true, kind: 'pumpWater', id: def.id, topY: PU.waterTopY };
    const pumpBase = cyl(g, 0.34, 0.44, 0.18, greenMat, 0, 0.21, -0.55, 16);
    pumpBase.name = 'village-pump-p47-base';
    const column = cyl(g, 0.1, 0.14, PU.columnTopY - 0.3, greenMat, 0, (0.3 + PU.columnTopY) / 2, -0.55, 14);
    column.name = 'village-pump-p47-column';
    cyl(g, 0.17, 0.17, 0.1, greenMat, 0, 1.48, -0.55, 14).name = 'village-pump-p47-collar';
    cyl(g, 0.07, 0.15, 0.14, greenMat, 0, 1.6, -0.55, 12).name = 'village-pump-p47-cap';
    const spout = cyl(g, 0.055, 0.055, 0.6, greenMat, 0, PU.spoutY, -0.23, 12);
    spout.rotation.x = Math.PI / 2;
    spout.name = 'village-pump-p47-spout';
    cyl(g, 0.045, 0.045, 0.18, greenMat, 0, 1.21, 0.07, 10).name = 'village-pump-p47-nozzle';
    cyl(g, 0.045, 0.07, 0.08, ironDarkMat, 0, 1.08, 0.07, 10).name = 'village-pump-p47-nozzletip';
    beamBetween(g, 0, PU.leverY, -1.02, 0, 1.58, -0.38, 0.07, woodMatP, 'village-pump-p47-lever');
    const pin = cyl(g, 0.05, 0.05, 0.34, ironDarkMat, 0, 1.58, -0.45, 10);
    pin.rotation.z = Math.PI / 2;
    pin.name = 'village-pump-p47-pivotpin';
    const grip = cyl(g, 0.035, 0.035, 0.52, woodMatP, 0, PU.leverY, -1.02, 10);
    grip.rotation.z = Math.PI / 2;
    grip.name = 'village-pump-p47-grip';
    for (const sx of [-1, 1]) {
      const knob = new THREE.Mesh(new THREE.SphereGeometry(0.055, 10, 8), ironDarkMat);
      knob.name = `village-pump-p47-knob-${sx < 0 ? 'west' : 'ost'}`;
      knob.position.set(sx * 0.26, PU.leverY, -1.02);
      knob.castShadow = true;
      g.add(knob);
    }
    cyl(g, 0.03, 0.03, 0.22, ironDarkMat, 0, 1.56, -0.48, 8).name = 'village-pump-p47-linkrod';
    /* Gedenktafel-Laternchen auf eigenem Pfosten an der Plinth-Ecke */
    const lx = PU.lanternPostX;
    const lz = PU.lanternPostZ;
    cyl(g, 0.16, 0.2, 0.14, greenMat, lx, 0.19, lz, 12).name = 'village-pump-p47-lantern-base';
    cyl(g, 0.04, 0.055, 1.76, greenMat, lx, 0.26 + 0.88, lz, 10).name = 'village-pump-p47-lantern-post';
    const plaque = part(g, 0.46, 0.32, 0.035, stdMat(PU.bronzeColor, 0.4, 0.7), lx, 1.45, lz + 0.09);
    plaque.name = 'village-pump-p47-plaque';
    plaque.castShadow = false;
    const plaqueFace = canvasPanel(0.42, 0.28, 512, 340, PU.bronzeColor, (g2, Wp, Hp) => {
      g2.fillStyle = '#8a6a3d';
      g2.fillRect(0, 0, Wp, Hp);
      g2.strokeStyle = '#2b2118';
      g2.lineWidth = 10;
      g2.strokeRect(10, 10, Wp - 20, Hp - 20);
      g2.fillStyle = '#2b2118';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.font = '900 64px "Red Hat Display", Arial, sans-serif';
      g2.fillText('ANNO 1887', Wp / 2, Hp / 2 - 34);
      g2.font = '700 40px "Red Hat Text", Arial, sans-serif';
      g2.fillText('DORFPUMPE', Wp / 2, Hp / 2 + 52);
    });
    plaqueFace.name = 'village-pump-p47-plaque-face';
    plaqueFace.position.set(lx, 1.45, lz + 0.115);
    plaqueFace.userData = { isPumpPlaque: true, kind: 'pumpPlaque', id: def.id, text: 'ANNO 1887' };
    g.add(plaqueFace);
    part(g, 0.3, 0.04, 0.3, ironDarkMat, lx, PU.lanternBottomY + 0.02, lz)
      .name = 'village-pump-p47-lantern-sill';
    part(g, 0.3, 0.04, 0.3, ironDarkMat, lx, 2.28, lz).name = 'village-pump-p47-lantern-topplate';
    const lanternMat = new THREE.MeshStandardMaterial({
      color: 0x3a2f18, emissive: new THREE.Color(PU.lanternEmissive),
      emissiveIntensity: PU.lanternDayIntensity, roughness: 0.4, metalness: 0.05
    });
    const lanternGlass = part(g, 0.24, PU.lanternGlassY1 - PU.lanternGlassY0, 0.24, lanternMat,
      lx, (PU.lanternGlassY0 + PU.lanternGlassY1) / 2, lz);
    lanternGlass.name = 'village-pump-p47-lantern';
    lanternGlass.castShadow = false;
    root.userData.lanternMaterial = lanternMat;
    const cosRy = Math.cos(def.ry || 0);
    const sinRy = Math.sin(def.ry || 0);
    lanternGlass.userData = {
      isPumpLantern: true, kind: 'pumpLantern', id: def.id,
      x: def.x + lx * cosRy + lz * sinRy, z: def.z - lx * sinRy + lz * cosRy, groundY: gy
    };
    for (const cx of [-0.13, 0.13]) {
      for (const cz of [-0.13, 0.13]) {
        part(g, 0.045, 0.28, 0.045, ironDarkMat, lx + cx, 2.16, lz + cz)
          .name = 'village-pump-p47-lantern-corner';
      }
    }
    cyl(g, 0.03, 0.24, 0.1, ironDarkMat, lx, 2.35, lz, 4).name = 'village-pump-p47-lantern-cap';
    const lampBall = new THREE.Mesh(new THREE.SphereGeometry(0.035, 10, 8), ironDarkMat);
    lampBall.name = 'village-pump-p47-lantern-ball';
    lampBall.position.set(lx, PU.totalH - 0.035, lz);
    lampBall.castShadow = true;
    g.add(lampBall);
  }

  /* ----- 3. Streugut- und Kaminholz-Depot, 2,85 m ----- */
  const DP = C.depot;
  {
    const def = L.depot;
    const gy = hAt(def.x, def.z);
    const g = sub('communal-depot-p47', 'depot', def, {
      footprintR: 3.4, totalH: DP.totalH, roofTopY: gy + DP.roofTopY
    });
    const woodMatD = stdMat(DP.woodColor, 0.88, 0);
    const woodDarkMatD = stdMat(DP.woodDarkColor, 0.9, 0);
    const slabMatD = stdMat(DP.slabColor, 0.95, 0);
    const roofMatD = stdMat(0x5d6a72, 0.6, 0.45);
    const gritMat = stdMat(DP.gritColor, 0.55, 0.1);
    const gritLidMat = stdMat(DP.gritLidColor, 0.55, 0.1);
    const slab = part(g, DP.slabW, DP.slabH, DP.slabD, slabMatD, 0, DP.slabH / 2, 0);
    slab.name = 'communal-depot-p47-slab';
    slab.castShadow = false;
    for (const px of [-DP.postX, DP.postX]) {
      for (const pz of [DP.postZBack, DP.postZFront]) {
        const post = part(g, DP.postSize, DP.postH, DP.postSize, woodDarkMatD, px, DP.postH / 2, pz);
        post.name = `communal-depot-p47-post-${px < 0 ? 'west' : 'ost'}-${pz < 0 ? 'nord' : 'sued'}`;
        part(g, 0.26, 0.1, 0.26, slabMatD, px, 0.05, pz).name = 'communal-depot-p47-postfoot';
      }
    }
    for (const bz of [DP.postZBack, DP.postZFront]) {
      part(g, DP.postX * 2, 0.18, 0.12, woodMatD, 0, DP.beamY, bz)
        .name = `communal-depot-p47-beam-${bz < 0 ? 'nord' : 'sued'}`;
    }
    for (const sy of [0.8, 1.5, 2.2]) {
      part(g, DP.postX * 2 - 0.2, 0.16, 0.06, woodMatD, 0, sy, DP.postZBack)
        .name = 'communal-depot-p47-backslat';
    }
    const roof = part(g, DP.roofW, DP.roofThick, DP.roofD, roofMatD,
      0, DP.roofTopY - DP.roofThick / 2, DP.roofCenterZ);
    roof.name = 'communal-depot-p47-roof';
    const depotSign = canvasPanel(2.6, 0.32, 1024, 128, DP.gritColor, (g2, Wp, Hp) => {
      g2.fillStyle = '#f2c117';
      g2.fillRect(0, 0, Wp, Hp);
      g2.strokeStyle = '#23272b';
      g2.lineWidth = 8;
      g2.strokeRect(8, 8, Wp - 16, Hp - 16);
      g2.fillStyle = '#23272b';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      g2.font = '800 58px "Red Hat Display", Arial, sans-serif';
      g2.fillText('KOMMUNALDEPOT', Wp / 2, Hp / 2 + 2);
    });
    depotSign.name = 'communal-depot-p47-sign';
    depotSign.position.set(0, 2.32, DP.postZFront + 0.075);
    depotSign.userData = { isDepotSign: true, kind: 'depotSign', id: def.id, text: 'KOMMUNALDEPOT' };
    g.add(depotSign);
    for (const bdef of def.gritBoxes) {
      const bg = sub(`communal-depot-p47-gritbox-${bdef.id}`, 'gritBox',
        { id: bdef.id, label: `Streugut-Kiste ${bdef.id}`, x: def.x + bdef.dx, z: def.z + bdef.dz, ry: 0 }, {});
      /* sub() haengt an root; in die Depot-Gruppe umhaengen und
         auf die relative Depot-Lage zuruecksetzen */
      root.remove(bg);
      g.add(bg);
      bg.position.set(bdef.dx, bg.userData.groundY - gy, bdef.dz);
      const body = part(bg, DP.gritBoxW, DP.gritBodyH, DP.gritBoxD, gritMat,
        0, DP.slabH + DP.gritBodyH / 2, 0);
      body.name = `communal-depot-p47-gritbox-${bdef.id}-body`;
      const lid = part(bg, DP.gritBoxW + 0.08, DP.gritLidH, DP.gritBoxD + 0.08, gritLidMat,
        0, DP.slabH + DP.gritBodyH + DP.gritLidH / 2, 0);
      lid.name = `communal-depot-p47-gritbox-${bdef.id}-lid`;
      part(bg, 0.7, 0.12, 0.03, stdMat(DP.gritSlotColor, 0.6, 0.2), 0, 0.88, DP.gritBoxD / 2 + 0.008)
        .name = `communal-depot-p47-gritbox-${bdef.id}-slot`;
      const face = canvasPanel(1.05, 0.3, 640, 184, DP.gritColor, (g2, Wp, Hp) => {
        g2.fillStyle = '#f2c117';
        g2.fillRect(0, 0, Wp, Hp);
        g2.fillStyle = '#23272b';
        g2.textAlign = 'center';
        g2.textBaseline = 'middle';
        g2.font = '900 72px "Red Hat Display", Arial, sans-serif';
        g2.fillText('STREUGUT', Wp / 2, Hp / 2 + 2);
      });
      face.name = `communal-depot-p47-gritbox-${bdef.id}-face`;
      face.position.set(0, 0.62, DP.gritBoxD / 2 + 0.012);
      face.userData = { isGritBoxFace: true, kind: 'gritBoxFace', id: bdef.id, text: 'STREUGUT' };
      bg.add(face);
    }
    const pile = def.woodPile;
    const pileG = new THREE.Group();
    pileG.name = 'communal-depot-p47-woodpile';
    pileG.position.set(pile.dx, 0, pile.dz);
    pileG.userData = {
      isTradeTotemsP47: true, kind: 'woodPile', id: 'kaminholz',
      x: def.x + pile.dx, z: def.z + pile.dz, ry: 0, groundY: gy
    };
    g.add(pileG);
    for (const sx of [-1, 1]) {
      part(pileG, 0.08, 0.85, 1.0, woodDarkMatD, sx * (DP.woodPileW / 2 - 0.04), 0.1 + 0.425, 0)
        .name = `communal-depot-p47-pilecheek-${sx < 0 ? 'west' : 'ost'}`;
    }
    const logRows = [
      { y: 0.19, n: 5 }, { y: 0.36, n: 5 }, { y: 0.53, n: 4 }, { y: 0.7, n: 3 }
    ];
    logRows.forEach((row, ri) => {
      for (let li = 0; li < row.n; li++) {
        const log = cyl(pileG, DP.logR, DP.logR, DP.logLen, woodMatD,
          0, row.y, (li - (row.n - 1) / 2) * 0.19, 10);
        log.rotation.z = Math.PI / 2;
        log.name = `communal-depot-p47-log-r${ri}-l${li}`;
      }
    });
  }

  /* ----- 4. Beleuchtete Campus- und Dorf-Wegweiser-Stelen ----- */
  const ST = C.stele;
  const steelMat = stdMat(ST.steelColor, 0.45, 0.6);
  const frameMat = stdMat(ST.frameColor, 0.55, 0.4);
  const steleLensMat = new THREE.MeshStandardMaterial({
    color: 0x3a2f18, emissive: new THREE.Color(ST.lightEmissive),
    emissiveIntensity: ST.lightDayIntensity, roughness: 0.4, metalness: 0.05
  });
  const arrowPanel = (parent, def, target, centerY, tag) => {
    const back = part(parent, ST.panelW + 0.06, ST.panelH + 0.06, 0.04, frameMat, 0, centerY, 0.07);
    back.name = `stele-p47-${def.id}-panel-${tag}-back`;
    const face = canvasPanel(ST.panelW, ST.panelH, 1024, 224, ST.panelColor, (g2, Wp, Hp) => {
      g2.fillStyle = '#2456a8';
      g2.fillRect(0, 0, Wp, Hp);
      g2.strokeStyle = '#f5f2e6';
      g2.lineWidth = 10;
      g2.strokeRect(8, 8, Wp - 16, Hp - 16);
      g2.fillStyle = '#f5f2e6';
      g2.textAlign = 'center';
      g2.textBaseline = 'middle';
      let size = 84;
      g2.font = `800 ${size}px "Red Hat Display", Arial, sans-serif`;
      while (size > 30 && g2.measureText(target.text).width > Wp - 320) {
        size -= 6;
        g2.font = `800 ${size}px "Red Hat Display", Arial, sans-serif`;
      }
      g2.fillText(target.text, Wp / 2, Hp / 2 + 3);
      const dirSign = target.dir === 'left' ? -1 : 1;
      const ax = Wp / 2 + dirSign * (Wp / 2 - 95);
      g2.beginPath();
      g2.moveTo(ax - dirSign * 52, Hp / 2);
      g2.lineTo(ax + dirSign * 22, Hp / 2);
      g2.lineTo(ax + dirSign * 22, Hp / 2 - 30);
      g2.lineTo(ax + dirSign * 78, Hp / 2);
      g2.lineTo(ax + dirSign * 22, Hp / 2 + 30);
      g2.lineTo(ax + dirSign * 22, Hp / 2);
      g2.closePath();
      g2.fill();
    });
    face.name = `stele-p47-${def.id}-panel-${tag}`;
    face.position.set(0, centerY, 0.095);
    face.userData = {
      isSteleArrowPanel: true, kind: 'arrowPanel', id: def.id, tag,
      text: target.text, dir: target.dir
    };
    parent.add(face);
    return face;
  };
  for (const def of L.steles) {
    const gy = hAt(def.x, def.z);
    const g = sub(`stele-p47-${def.id}`, 'wayStele', def, {
      footprintR: def.footprintR, totalH: ST.totalH,
      lightBoxBottomY: gy + ST.lightBoxBottomY, lightBoxTopY: gy + ST.lightBoxTopY
    });
    part(g, 0.95, 0.08, 0.95, HM.concreteDark, 0, 0.04, 0).name = `stele-p47-${def.id}-pad`;
    cyl(g, 0.3, 0.36, 0.12, frameMat, 0, 0.06, 0, 14).name = `stele-p47-${def.id}-base`;
    const postH = ST.postTopY - ST.postBottomY;
    part(g, ST.postW, postH, ST.postD, steelMat, 0, ST.postBottomY + postH / 2, 0)
      .name = `stele-p47-${def.id}-post`;
    part(g, ST.postW + 0.04, 0.1, ST.postD + 0.04, frameMat, 0, ST.postBottomY + 0.25, 0)
      .name = `stele-p47-${def.id}-collar`;
    arrowPanel(g, def, def.targets[0], ST.panelUpperY, 'oben');
    arrowPanel(g, def, def.targets[1], ST.panelLowerY, 'unten');
    const boxFrame = part(g, ST.lightBoxW, ST.lightBoxH, ST.lightBoxD, frameMat,
      0, (ST.lightBoxBottomY + ST.lightBoxTopY) / 2, 0);
    boxFrame.name = `stele-p47-${def.id}-lightbox-frame`;
    const lens = part(g, ST.lensW, ST.lensH, 0.05, steleLensMat,
      0, (ST.lightBoxBottomY + ST.lightBoxTopY) / 2, ST.lightBoxD / 2 + 0.015);
    lens.name = `stele-p47-${def.id}-lightbox`;
    lens.castShadow = false;
    lens.userData = {
      isSteleLightBox: true, kind: 'steleLightBox', id: def.id,
      x: def.x, z: def.z, groundY: gy,
      lightBoxBottomY: ST.lightBoxBottomY, lightBoxTopY: ST.lightBoxTopY
    };
    const capBar = part(g, ST.lightBoxW + 0.08, 0.06, ST.lightBoxD + 0.06, steelMat,
      0, ST.lightBoxTopY - 0.03, 0);
    capBar.name = `stele-p47-${def.id}-capbar`;
    const backLens = part(g, ST.lensW, ST.lensH, 0.04, steleLensMat,
      0, (ST.lightBoxBottomY + ST.lightBoxTopY) / 2, -ST.lightBoxD / 2 - 0.01);
    backLens.name = `stele-p47-${def.id}-lightbox-back`;
    backLens.castShadow = false;
    backLens.userData = { ...lens.userData, isSteleLightBox: false, kind: 'steleLightBoxBack' };
  }
  root.userData.tradeSignCount = L.tradeSigns.length;
  root.userData.signPanelCount = L.tradeSigns.length;
  root.userData.signFaceCount = L.tradeSigns.length * 2;
  root.userData.pumpCount = 1;
  root.userData.lanternCount = 1;
  root.userData.depotCount = 1;
  root.userData.gritBoxCount = L.depot.gritBoxes.length;
  root.userData.logCount = 17;
  root.userData.steleCount = L.steles.length;
  root.userData.steleLightBoxCount = L.steles.length;
  root.userData.arrowPanelCount = L.steles.length * 2;
  root.userData.tradeSignGroundY = L.tradeSigns.map((d) => hAt(d.x, d.z));
  root.userData.pumpGroundY = hAt(L.pump.x, L.pump.z);
  root.userData.depotGroundY = hAt(L.depot.x, L.depot.z);
  root.userData.steleGroundY = L.steles.map((d) => hAt(d.x, d.z));
  root.userData.signPanelMaterial = signPanelMat;
  root.userData.steleLensMaterial = steleLensMat;
  root.traverse((o) => { if (o.userData) o.userData.isDynamicEffect = true; });
  return root;
}
/* Schaltet die 3 Ausleger-Tafeln (tags 0,35, abends/nachts 2,3),
   das Pumpen-Gedenk-Laternchen (tags 0,25, abends/nachts 2,1)
   und die 4 Campus-Stelen-Leuchtkasten (tags 0,3, abends/nachts
   2,2) ueber reines emissive um - 0 neue PointLights. Ohne
   Baum: Zaehler 0, die Intensitaeten trotzdem als reine Regeln
   zurueckgegeben (NaN-sicher). */
export function updateTradeTotemsP47(p47, hour) {
  const glow = tradeTotemsGlowAt(hour);
  let signs = 0;
  let lanterns = 0;
  let steles = 0;
  if (p47 && typeof p47.traverse === 'function') {
    p47.traverse((o) => {
      if (!o || !o.userData || !o.material || !('emissiveIntensity' in o.material)) return;
      if (o.userData.isTradeSignPanel) {
        o.material.emissiveIntensity = glow.sign;
        signs++;
      }
      if (o.userData.isPumpLantern) {
        o.material.emissiveIntensity = glow.lantern;
        lanterns++;
      }
      if (o.userData.isSteleLightBox) {
        o.material.emissiveIntensity = glow.stele;
        steles++;
      }
    });
  }
  return {
    signs, lanterns, steles,
    signIntensity: glow.sign, lanternIntensity: glow.lantern, steleIntensity: glow.stele
  };
}

export function buildHesepeWorld(opts = {}) {
  const W = HESEPE_WORLD;
  const addObstacle = typeof opts.addObstacle === 'function' ? opts.addObstacle : () => {};
  const addBulliBlocker = typeof opts.addBulliBlocker === 'function' ? opts.addBulliBlocker : () => {};
  const group = new THREE.Group();
  group.name = 'hesepe-world';
  const m4 = new THREE.Matrix4();
  const quat = new THREE.Quaternion();
  const euler = new THREE.Euler();
  const vec = new THREE.Vector3();
  const scl = new THREE.Vector3();
  const col3 = new THREE.Color();
  const setInst = (mesh, idx, x, y, z, ry, sx = 1, sy = 1, sz = 1) => {
    euler.set(0, ry, 0);
    quat.setFromEuler(euler);
    vec.set(x, y, z);
    scl.set(sx, sy, sz);
    m4.compose(vec, quat, scl);
    mesh.setMatrixAt(idx, m4);
  };
  /* Alle Schildpfosten (Wegweiser, Orts-/H-Schilder, Andreaskreuze)
     werden am Ende als EIN InstancedMesh gebaut: spart Draw-Calls. */
  const signPostXforms = [];

  // Großes Gelände unter der bestehenden LAB-Fläche.
  const groundMesh = new THREE.Mesh(new THREE.PlaneGeometry(W.size, W.size), HM.ground);
  groundMesh.rotation.x = -Math.PI / 2;
  groundMesh.position.y = -0.06;
  groundMesh.receiveShadow = true;
  group.add(groundMesh);

  // Felder als ein InstancedMesh mit Farben.
  const fields = generateFields();
  const fieldMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(1, 1, 1), stdMat(0xffffff), Math.max(1, fields.length));
  fieldMesh.name = 'hesepe-fields';
  fields.forEach((f, i) => {
    setInst(fieldMesh, i, f.x, 0.0, f.z, 0, f.w, 0.07, f.d);
    fieldMesh.setColorAt(i, col3.setHex(f.color));
  });
  fieldMesh.instanceMatrix.needsUpdate = true;
  if (fieldMesh.instanceColor) fieldMesh.instanceColor.needsUpdate = true;
  group.add(fieldMesh);

  // Stichkanal mit Ufern, Brücke führt die B218 darüber.
  boxMesh(group, 13, 0.06, W.size, HM.water, W.canalX, 0.0, 0).castShadow = false;
  boxMesh(group, 3.2, 0.35, W.size, HM.bank, W.canalX - 8.2, 0.08, 0).castShadow = false;
  boxMesh(group, 3.2, 0.35, W.size, HM.bank, W.canalX + 8.2, 0.08, 0).castShadow = false;
  boxMesh(group, 0.5, 0.9, 26, HM.concreteDark, W.canalX - 7.4, 0.45, W.b218Z).castShadow = false;
  boxMesh(group, 0.5, 0.9, 26, HM.concreteDark, W.canalX + 7.4, 0.45, W.b218Z).castShadow = false;

  // Straßennetz. Die B68 fährt über die Brücke, Rampen verbinden.
  roadStrip(group, W.b68X, -700, W.b68X, W.b218Z - W.bridgeRampZ, 15);
  roadStrip(group, W.b68X, W.b218Z + W.bridgeRampZ, W.b68X, 700, 15);
  roadStrip(group, -700, W.b218Z, 700, W.b218Z, 13);
  roadStrip(group, -345, 32, 358, 32, 8, 0.04, HM.asphaltLight);
  roadStrip(group, 0, 32, 0, 9.5, 7, 0.04, HM.asphaltLight);
  roadStrip(group, 198, -92, 198, 32, 8, 0.04, HM.asphaltLight);
  roadStrip(group, 198, -28, 258, -28, 8, 0.04, HM.asphaltLight);
  roadStrip(group, 338, 52, 338, 32, 9, 0.04, HM.concrete);
  for (const st of RESIDENTIAL_STREETS) {
    if (st.id.startsWith('reh') || st.id.startsWith('ort-') || st.id === 'bahnhofstr') {
      roadStrip(group, st.x0, st.z0, st.x1, st.z1, 7, 0.035, HM.asphaltLight);
    }
  }
  // Brückendeck, Rampen, Pfeiler und Schleifenrampen an den Ecken.
  const deck = boxMesh(group, 15, 0.55, W.bridgeDeckHalfZ * 2 + 4, HM.concrete, W.b68X, W.bridgeH - 0.28, W.b218Z);
  deck.castShadow = false;
  boxMesh(group, 15, 0.5, 4, HM.concreteDark, W.b68X, W.bridgeH / 2, W.b218Z - 10).castShadow = false;
  boxMesh(group, 15, 0.5, 4, HM.concreteDark, W.b68X, W.bridgeH / 2, W.b218Z + 10).castShadow = false;
  const rampLen = Math.hypot(16, W.bridgeH);
  const rampAng = Math.atan2(W.bridgeH, 16);
  for (const sgn of [-1, 1]) {
    const ramp = boxMesh(group, 15, 0.35, rampLen + 2, HM.asphalt, W.b68X, W.bridgeH / 2, W.b218Z + sgn * (W.bridgeDeckHalfZ + 8));
    ramp.rotation.x = sgn * rampAng;
    ramp.castShadow = false;
    const skirt = boxMesh(group, 17, W.bridgeH * 0.55, 17, HM.bank, W.b68X, W.bridgeH * 0.22, W.b218Z + sgn * (W.bridgeDeckHalfZ + 8));
    skirt.castShadow = false;
  }
  /* 2-Ohren-Schleifen: grosse Boegen mit Oeffnung zur Anschlussstelle,
     dazu je zwei Verbindungsrampen zu B68 und B218. */
  for (const ear of HESEPE_EARS) {
    for (const lk of ear.links) roadStrip(group, lk.x0, lk.z0, lk.x1, lk.z1, 7, 0.055);
    const loop = new THREE.Mesh(
      new THREE.RingGeometry(9.5, 17, 28, 1, 0, Math.PI * 1.45),
      new THREE.MeshStandardMaterial({ color: 0x3d4043, roughness: 0.96, side: THREE.DoubleSide })
    );
    loop.rotation.x = -Math.PI / 2;
    loop.rotation.z = Math.atan2(W.b218Z - ear.cz, W.b68X - ear.cx) + Math.PI * 0.78;
    loop.position.set(ear.cx, 0.06, ear.cz);
    loop.receiveShadow = true;
    group.add(loop);
  }
  // Leitplanken auf Deck und an den Zufahrten.
  for (const sx of [-1, 1]) {
    boxMesh(group, 0.35, 0.75, W.bridgeDeckHalfZ * 2 + 2, HM.guard, W.b68X + sx * 7.3, W.bridgeH + 0.4, W.b218Z).castShadow = false;
    boxMesh(group, 0.3, 0.65, 560, HM.guard, W.b68X + sx * 8.2, 0.5, -420).castShadow = false;
    boxMesh(group, 0.3, 0.65, 500, HM.guard, W.b68X + sx * 8.2, 0.5, 450).castShadow = false;
  }
  // Fahrbahnmarkierungen: EIN InstancedMesh fuer alle Striche und
  // Zebrastreifen (B68/B218/Hauptstrasse, Im Rehhagen, LAB- und
  // Kirchen-Zebrastreifen), exakt +0,06 m ueber groundHeightAt, auf
  // der B68-Bruecke mit Hoehenprofil.
  const roadMarkings = createRoadMarkings();
  const markingMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(1, 1, 1),
    new THREE.MeshBasicMaterial({ color: 0xe8e2cc }),
    Math.max(1, roadMarkings.length)
  );
  markingMesh.name = 'hesepe-road-markings';
  markingMesh.receiveShadow = false;
  roadMarkings.forEach((m, i) => setInst(markingMesh, i, m.x, m.y, m.z, m.ry, m.sx, m.sy, m.sz));
  markingMesh.instanceMatrix.needsUpdate = true;
  group.add(markingMesh);
  // Leitplankenpfosten der Bundesstraßen als ein InstancedMesh.
  const postXforms = [];
  for (let z = -690; z <= 690; z += 16) {
    if (Math.abs(z - W.b218Z) < 40) continue;
    postXforms.push({ x: W.b68X - 8.2, z }, { x: W.b68X + 8.2, z });
  }
  for (let x = -690; x <= 690; x += 16) {
    if (Math.abs(x - W.b68X) < 40) continue;
    postXforms.push({ x, z: W.b218Z - 7.2 }, { x, z: W.b218Z + 7.2 });
  }
  const postMesh = new THREE.InstancedMesh(new THREE.CylinderGeometry(0.07, 0.07, 0.8, 6), HM.guard, postXforms.length);
  postMesh.name = 'hesepe-guard-posts';
  postXforms.forEach((p, i) => setInst(postMesh, i, p.x, 0.4, p.z, 0));
  postMesh.instanceMatrix.needsUpdate = true;
  group.add(postMesh);
  // Wegweiser an Knoten und Ortseingängen (Pfosten gesammelt).
  for (const s of HESEPE_ROAD_SIGNS) roadSign(group, s.text, s.x, s.z, s.ry, 6.4, signPostXforms);
  // Gleisbett, Schwellen und Schienen der Bahnstrecke.
  boxMesh(group, 5.4, 0.22, W.size, HM.ballast, W.railX, 0.08, 0).castShadow = false;
  const sleeperCount = Math.floor(W.size / 2.6);
  const sleeperMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(2.6, 0.12, 0.5), HM.trunk, sleeperCount);
  sleeperMesh.name = 'hesepe-sleepers';
  for (let i = 0; i < sleeperCount; i++) setInst(sleeperMesh, i, W.railX, 0.22, -698 + i * 2.6, 0);
  sleeperMesh.instanceMatrix.needsUpdate = true;
  group.add(sleeperMesh);
  boxMesh(group, 0.09, 0.14, W.size, HM.railMetal, W.railX - 0.75, 0.34, 0).castShadow = false;
  boxMesh(group, 0.09, 0.14, W.size, HM.railMetal, W.railX + 0.75, 0.34, 0).castShadow = false;

  // Wohnhäuser: ein gemischtes Modell, ein InstancedMesh für alle.
  const houses = generateHouses();
  const houseMesh = new THREE.InstancedMesh(
    houseGeometry(),
    new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.92, metalness: 0.02 }),
    Math.max(1, houses.length)
  );
  houseMesh.name = 'hesepe-houses';
  const whiteCol = new THREE.Color(0xffffff);
  houses.forEach((h, i) => {
    setInst(houseMesh, i, h.x, 0, h.z, h.ry, h.s, h.s, h.s);
    houseMesh.setColorAt(i, col3.copy(whiteCol).lerp(new THREE.Color(h.wall), 0.55));
    addObstacle(h.x, h.z, 4.9 * h.s);
  });
  houseMesh.instanceMatrix.needsUpdate = true;
  if (houseMesh.instanceColor) houseMesh.instanceColor.needsUpdate = true;
  group.add(houseMesh);
  // Hecken vor jedem Haus, ebenfalls ein InstancedMesh.
  const hedgeMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(7.6, 0.95, 0.7), HM.hedge, Math.max(1, houses.length));
  hedgeMesh.name = 'hesepe-hedges';
  houses.forEach((h, i) => setInst(hedgeMesh, i, h.hedge.x, 0.48, h.hedge.z, h.hedge.ry));
  hedgeMesh.instanceMatrix.needsUpdate = true;
  group.add(hedgeMesh);

  // Bäume: nur zwei InstancedMeshes (Stämme und Kronen) für 600+.
  const trees = generateTrees(houses);
  const trunkGeo = new THREE.CylinderGeometry(0.24, 0.42, 4.6, 6);
  trunkGeo.translate(0, 2.3, 0);
  const crownGeo = new THREE.IcosahedronGeometry(2.3, 1);
  crownGeo.translate(0, 5.9, 0);
  const trunkMesh = new THREE.InstancedMesh(trunkGeo, HM.trunk, Math.max(1, trees.length));
  trunkMesh.name = 'hesepe-trunks';
  const crownMesh = new THREE.InstancedMesh(crownGeo, stdMat(0xffffff), Math.max(1, trees.length));
  crownMesh.name = 'hesepe-crowns';
  trees.forEach((t, i) => {
    setInst(trunkMesh, i, t.x, 0, t.z, t.ry, t.s, t.s * (t.pine ? 1.2 : 1), t.s);
    if (t.pine) setInst(crownMesh, i, t.x, 0, t.z, t.ry, t.s * 0.66, t.s * 1.25, t.s * 0.66);
    else setInst(crownMesh, i, t.x, 0, t.z, t.ry, t.s * 1.18, t.s, t.s * 1.18);
    crownMesh.setColorAt(i, col3.setHex(t.pine ? 0x39502e : 0x527a3a).multiplyScalar(t.tint));
  });
  trunkMesh.instanceMatrix.needsUpdate = true;
  crownMesh.instanceMatrix.needsUpdate = true;
  if (crownMesh.instanceColor) crownMesh.instanceColor.needsUpdate = true;
  group.add(trunkMesh);
  group.add(crownMesh);

  // Kirche Hesepe mit hohem Turm, von weitem über der B68 sichtbar.
  {
    const ch = new THREE.Group();
    ch.position.set(W.churchX, 0, W.churchZ);
    group.add(ch);
    boxMesh(ch, 12, 10, 26, HM.wallPlaster, 0, 5.0, 0);
    for (const sx of [-1, 1]) {
      const slope = boxMesh(ch, 8.2, 0.35, 27.5, HM.roofDark, sx * 3.1, 11.1, 0);
      slope.rotation.z = -sx * 0.62;
      for (let i = 0; i < 4; i++) boxMesh(ch, 0.12, 2.6, 1.6, HM.dark, sx * 6.05, 5.2, -8.5 + i * 5.7);
    }
    boxMesh(ch, 4.6, 26, 4.6, HM.wallPlaster, 0, 13, -14.5);
    const spire = new THREE.Mesh(new THREE.ConeGeometry(3.5, 9, 4), HM.roofDark);
    spire.position.set(0, 30.5, -14.5);
    spire.rotation.y = Math.PI / 4;
    ch.add(spire);
    boxMesh(ch, 0.18, 2.2, 0.18, HM.guard, 0, 36, -14.5);
    boxMesh(ch, 1.3, 0.18, 0.18, HM.guard, 0, 36.3, -14.5);
    const clock = new THREE.Mesh(new THREE.CircleGeometry(1.25, 20), new THREE.MeshBasicMaterial({ color: 0xf3e9cf }));
    clock.position.set(-2.32, 21, -14.5);
    clock.rotation.y = -Math.PI / 2;
    ch.add(clock);
    const sign = signPanel('KIRCHE HESEPE', 7.5, 1.7, '#4a4238', '#f3e9cf');
    sign.position.set(0, 6.8, -13.05);
    sign.rotation.y = Math.PI;
    ch.add(sign);
    addObstacle(W.churchX, W.churchZ, 12.5);
    addBulliBlocker(W.churchX, W.churchZ, 14);
  }
  // Grundschule am Südrand des Ortskerns.
  {
    boxMesh(group, 34, 7.8, 11, HM.wallBlue, W.schoolX, 3.9, W.schoolZ);
    boxMesh(group, 35, 0.5, 12, HM.roofGrey, W.schoolX, 8.05, W.schoolZ);
    for (let i = 0; i < 6; i++) boxMesh(group, 3.4, 2.2, 0.14, HM.dark, W.schoolX - 13 + i * 5.2, 4.2, W.schoolZ - 5.56);
    const sign = signPanel('GRUNDSCHULE HESEPE', 11, 2.1, '#33526b', '#f3e9cf');
    sign.position.set(W.schoolX, 6.7, W.schoolZ - 5.62);
    sign.rotation.y = Math.PI;
    group.add(sign);
    addObstacle(W.schoolX, W.schoolZ, 15);
    addBulliBlocker(W.schoolX, W.schoolZ, 17);
  }
  // Gewerbegebiet: Sonderpostenhalle mit rotem Dach und weitere Hallen.
  {
    const hall = (x, z, w, d, hgt, wallMat, roofMat, sign, signBg) => {
      const g = new THREE.Group();
      g.position.set(x, 0, z);
      group.add(g);
      boxMesh(g, w, hgt, d, wallMat, 0, hgt / 2, 0);
      if (roofMat === HM.redRoof) {
        for (const sx of [-1, 1]) {
          const slope = boxMesh(g, w * 0.34, 0.35, d + 1.6, roofMat, sx * w * 0.14, hgt + 1.7, 0);
          slope.rotation.z = -sx * 0.52;
        }
        boxMesh(g, w, hgt * 0.34, d, wallMat, 0, hgt + hgt * 0.1, 0);
      } else {
        boxMesh(g, w + 0.8, 0.5, d + 0.8, roofMat, 0, hgt + 0.25, 0);
      }
      const panel = signPanel(sign, Math.min(w * 0.7, 17), 2.6, signBg, '#ffffff');
      panel.position.set(-w / 2 - 0.06, hgt * 0.62, 0);
      panel.rotation.y = -Math.PI / 2;
      g.add(panel);
      addObstacle(x, z, Math.max(w, d) * 0.42);
      addBulliBlocker(x, z, Math.max(w, d) * 0.46);
      return g;
    };
    hall(W.gewerbeX, W.gewerbeZ, 48, 26, 8, HM.wallBrick, HM.redRoof, 'SONDERPOSTEN-MARKT', '#8a2a1e');
    hall(305, -62, 36, 20, 8, HM.wallPlaster, HM.roofGrey, 'GROSSHANDEL', '#3d4a55');
    hall(218, -72, 30, 18, 7, HM.wallBlue, HM.roofGrey, 'BAUMATERIAL', '#33526b');
    hall(308, -4, 34, 18, 7.5, HM.wallPlaster, HM.roofDark, 'LOGISTIK HESEPE', '#4a4238');
    boxMesh(group, 12, 0.1, 52, HM.asphaltLight, 218, 0.05, -28).castShadow = false;
    boxMesh(group, 30, 0.1, 10, HM.asphaltLight, 268, 0.05, -52).castShadow = false;
    boxMesh(group, 20, 0.1, 12, HM.concrete, 338, 0.05, 58).castShadow = false;
  }
  // Geparkte Autos auf den Gewerbe- und Bahnhofsparkplätzen.
  {
    const rnd = mulberry32(777);
    const spots = [];
    for (let gx = 0; gx < 4; gx++) for (let gz = 0; gz < 8; gz++) {
      if (rnd() < 0.55) spots.push({ x: 214 + gx * 2.8, z: -48 + gz * 6.2, ry: 0 });
    }
    for (let i = 0; i < 7; i++) spots.push({ x: 330 + (i % 3) * 6, z: 50 + Math.floor(i / 3) * 9, ry: Math.PI / 2 });
    const bodyMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(1.85, 1.0, 4.3), stdMat(0xffffff), Math.max(1, spots.length));
    bodyMesh.name = 'hesepe-parked-bodies';
    const cabinMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(1.65, 0.68, 2.1), HM.dark, Math.max(1, spots.length));
    cabinMesh.name = 'hesepe-parked-cabins';
    const carColors = [0xc8ccd2, 0x8a3324, 0x33526b, 0xe8e2cc, 0x5a6b7a, 0x7a7f6a];
    spots.forEach((s, i) => {
      setInst(bodyMesh, i, s.x, 0.72, s.z, s.ry);
      bodyMesh.setColorAt(i, col3.setHex(carColors[i % carColors.length]));
      setInst(cabinMesh, i, s.x - Math.sin(s.ry) * -0.2, 1.5, s.z - Math.cos(s.ry) * -0.2, s.ry);
    });
    bodyMesh.instanceMatrix.needsUpdate = true;
    cabinMesh.instanceMatrix.needsUpdate = true;
    if (bodyMesh.instanceColor) bodyMesh.instanceColor.needsUpdate = true;
    group.add(bodyMesh);
    group.add(cabinMesh);
  }
  // Bahnhof Hesepe: Gebäude, Bahnsteig und Streckengleis.
  {
    boxMesh(group, 9, 6.2, 20, HM.wallBrick, W.railX + 11, 3.1, W.stationZ);
    boxMesh(group, 10, 0.5, 21, HM.roofDark, W.railX + 11, 6.4, W.stationZ);
    for (let i = 0; i < 4; i++) boxMesh(group, 0.14, 1.8, 2.6, HM.dark, W.railX + 6.45, 2.9, W.stationZ - 7 + i * 4.6);
    const sign = signPanel('BAHNHOF HESEPE', 11, 2.2, '#3d3d3d', '#ffffff');
    sign.position.set(W.railX + 6.4, 4.4, W.stationZ);
    sign.rotation.y = -Math.PI / 2;
    group.add(sign);
    boxMesh(group, 3.4, 0.85, 92, HM.concrete, W.railX + 4.6, 0.42, W.stationZ).castShadow = false;
    boxMesh(group, 0.3, 1.1, 92, HM.concreteDark, W.railX + 6.2, 1.1, W.stationZ).castShadow = false;
    const lampRnd = mulberry32(31);
    for (let i = 0; i < 5; i++) {
      const lz = W.stationZ - 36 + i * 18;
      const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.07, 0.09, 4.4, 8), HM.guard);
      pole.position.set(W.railX + 5.6, 2.2, lz + (lampRnd() - 0.5));
      group.add(pole);
    }
    addObstacle(W.railX + 11, W.stationZ, 9);
    addBulliBlocker(W.railX + 11, W.stationZ, 10.5);
    addBulliBlocker(W.railX + 4.6, W.stationZ - 40, 3);
    addBulliBlocker(W.railX + 4.6, W.stationZ + 40, 3);
  }
  // Deutsche Beschilderung: gelbe Ortsschilder an der Zufahrt, gelbe
  // B68/B218-Wegweiser an der Anschlussstelle, gruene H-Tafeln an vier
  // Haltestellen. Pfosten aller Schilder: ein InstancedMesh unten.
  for (const s of HESEPE_TOWN_SIGNS) {
    const g = new THREE.Group();
    g.position.set(s.x, 0, s.z);
    g.rotation.y = s.ry;
    group.add(g);
    const panel = ortsschildPanel(s.text, s.sub);
    panel.name = 'hesepe-ortsschild-' + s.id;
    panel.position.y = 3.1;
    panel.rotation.y = Math.PI / 2;
    g.add(panel);
    signPostXforms.push({ x: s.x, z: s.z, sy: 3.4 });
  }
  HESEPE_DIRECTION_SIGNS.forEach((s, i) => {
    const g = new THREE.Group();
    g.position.set(s.x, 0, s.z);
    g.rotation.y = s.ry;
    group.add(g);
    const panel = richtungPanel(s.text);
    panel.name = 'hesepe-wegweiser-' + i;
    panel.position.y = 3.3;
    panel.rotation.y = Math.PI / 2;
    g.add(panel);
    signPostXforms.push({ x: s.x, z: s.z, sy: 3.4 });
  });
  for (const s of HESEPE_BUS_STOPS) {
    const g = new THREE.Group();
    g.position.set(s.x, 0, s.z);
    g.rotation.y = s.ry;
    group.add(g);
    const panel = busStopPanel(s.label);
    panel.name = 'hesepe-haltestelle-' + s.id;
    panel.position.y = 2.5;
    panel.rotation.y = Math.PI / 2;
    g.add(panel);
    signPostXforms.push({ x: s.x, z: s.z, sy: 3.4 });
  }
  // Blinkender Bahnuebergang Bahnhofstrasse x Bahnstrecke (360, 32):
  // Andreaskreuze und Warnleuchten als je ein InstancedMesh. Die
  // Lampenfarben setzt der Tick aus crossingLampColorsAt (Wechselblink).
  const crossingSides = [
    { x: CROSSING_CFG.x - 7.5, z: CROSSING_CFG.roadZ + 5.5, ry: Math.PI / 2 },
    { x: CROSSING_CFG.x + 7.5, z: CROSSING_CFG.roadZ - 5.5, ry: -Math.PI / 2 }
  ];
  const crossMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(1.7, 0.3, 0.07), stdMat(0xf2f0e8, 0.6), 4);
  crossMesh.name = 'hesepe-andreaskreuz';
  const housingMesh = new THREE.InstancedMesh(new THREE.BoxGeometry(1.15, 0.42, 0.16), HM.dark, 2);
  housingMesh.name = 'hesepe-crossing-housings';
  const crossingLampMesh = new THREE.InstancedMesh(
    new THREE.SphereGeometry(0.15, 10, 8),
    new THREE.MeshBasicMaterial({ color: 0xffffff }),
    4
  );
  crossingLampMesh.name = 'hesepe-crossing-lamps';
  {
    const crossCol = new THREE.Color(CROSSING_LAMP_OFF);
    for (let i = 0; i < 4; i++) crossingLampMesh.setColorAt(i, crossCol);
    if (crossingLampMesh.instanceColor) crossingLampMesh.instanceColor.needsUpdate = true;
  }
  crossingSides.forEach((sd, si) => {
    signPostXforms.push({ x: sd.x, z: sd.z, sy: 4.5 });
    [-0.72, 0.72].forEach((rz, bi) => {
      euler.set(0, sd.ry, rz, 'YXZ');
      quat.setFromEuler(euler);
      vec.set(sd.x, 3.65, sd.z);
      scl.set(1, 1, 1);
      m4.compose(vec, quat, scl);
      crossMesh.setMatrixAt(si * 2 + bi, m4);
    });
    euler.set(0, sd.ry, 0);
    quat.setFromEuler(euler);
    vec.set(sd.x, 2.62, sd.z);
    scl.set(1, 1, 1);
    m4.compose(vec, quat, scl);
    housingMesh.setMatrixAt(si, m4);
    const nx = Math.sin(sd.ry);
    const nz = Math.cos(sd.ry);
    const ax = Math.cos(sd.ry);
    const az = -Math.sin(sd.ry);
    [-0.32, 0.32].forEach((off, li) => {
      setInst(
        crossingLampMesh, si * 2 + li,
        sd.x + ax * off + nx * 0.12, 2.62, sd.z + az * off + nz * 0.12, 0
      );
    });
  });
  crossMesh.instanceMatrix.needsUpdate = true;
  housingMesh.instanceMatrix.needsUpdate = true;
  crossingLampMesh.instanceMatrix.needsUpdate = true;
  group.add(crossMesh);
  group.add(housingMesh);
  group.add(crossingLampMesh);
  // Ein InstancedMesh fuer alle Schildpfosten (Wegweiser bis Andreaskreuz).
  const signPostMesh = new THREE.InstancedMesh(
    new THREE.CylinderGeometry(0.07, 0.09, 1, 8), HM.guard, Math.max(1, signPostXforms.length)
  );
  signPostMesh.name = 'hesepe-sign-posts';
  signPostXforms.forEach((p, i) => setInst(signPostMesh, i, p.x, p.sy / 2, p.z, 0, 1, p.sy, 1));
  signPostMesh.instanceMatrix.needsUpdate = true;
  group.add(signPostMesh);
  // LAB-Campus NW: schräge Unterkunftsblocks, Zaun und Tor.
  {
    CAMPUS_BARRACKS.forEach((b, i) => {
      const g = new THREE.Group();
      g.position.set(b.x, 0, b.z);
      g.rotation.y = b.ry;
      group.add(g);
      boxMesh(g, b.len, 5.2, 8.4, i % 2 ? HM.wallPlaster : HM.concrete, 0, 2.6, 0);
      boxMesh(g, b.len + 0.7, 0.45, 9.1, HM.roofGrey, 0, 5.45, 0);
      for (let wx = -b.len / 2 + 2.4; wx < b.len / 2 - 1; wx += 3.4) {
        boxMesh(g, 1.5, 1.3, 0.12, HM.dark, wx, 3.1, 4.26);
      }
      addObstacle(b.x, b.z, b.len * 0.34);
      addBulliBlocker(b.x, b.z, b.len * 0.38);
    });
    const fencePts = [];
    for (let x = -172; x <= -30; x += 6) { fencePts.push({ x, z: -142 }); fencePts.push({ x, z: -18 }); }
    for (let z = -142; z <= -18; z += 6) { fencePts.push({ x: -172, z }); fencePts.push({ x: -30, z }); }
    const fenceMesh = new THREE.InstancedMesh(new THREE.CylinderGeometry(0.07, 0.07, 2.4, 6), HM.guard, fencePts.length);
    fenceMesh.name = 'hesepe-campus-fence';
    fencePts.forEach((p, i) => setInst(fenceMesh, i, p.x, 1.2, p.z, 0));
    fenceMesh.instanceMatrix.needsUpdate = true;
    group.add(fenceMesh);
    boxMesh(group, 142, 0.08, 0.08, HM.guard, -101, 2.05, -142).castShadow = false;
    boxMesh(group, 142, 0.08, 0.08, HM.guard, -101, 2.05, -18).castShadow = false;
    boxMesh(group, 0.08, 0.08, 124, HM.guard, -172, 2.05, -80).castShadow = false;
    roadStrip(group, -14, -4, -46, -40, 4.5, 0.03, HM.concreteDark);
    const gateSign = signPanel('LAB AUSSENSTELLE', 6.4, 1.5, '#26343d', '#bfe8ff');
    gateSign.position.set(-37, 3.85, -17.4);
    group.add(gateSign);
  }
  // Bushaltestelle HESEPE LAB direkt vor dem LAB-Tor.
  {
    const stop = new THREE.Group();
    stop.position.set(W.labStopX + 0.6, 0, W.labStopZ);
    stop.rotation.y = -Math.PI / 2;
    group.add(stop);
    boxMesh(stop, 4.6, 0.14, 1.7, HM.roofGrey, 0, 2.65, 0);
    boxMesh(stop, 0.14, 2.6, 0.14, HM.guard, -2.1, 1.3, 0.6);
    boxMesh(stop, 0.14, 2.6, 0.14, HM.guard, 2.1, 1.3, 0.6);
    boxMesh(stop, 3.6, 0.12, 0.55, HM.wood, 0, 0.75, 0.35);
    boxMesh(stop, 3.6, 0.5, 0.1, HM.guard, 0, 1.5, 0.78);
    const hSign = signPanel('H', 0.95, 0.95, '#1d7a52', '#ffffff');
    hSign.position.set(-3.1, 2.7, 0.8);
    hSign.rotation.y = -Math.PI / 2;
    stop.add(hSign);
    const nameSign = signPanel('HESEPE LAB', 3.6, 1.0, '#23406b', '#ffffff');
    nameSign.position.set(-3.1, 1.8, 0.8);
    nameSign.rotation.y = -Math.PI / 2;
    stop.add(nameSign);
    addObstacle(W.labStopX + 0.6, W.labStopZ, 1.6);
  }
  // Laternen an Bahnhofstraße, Gewerbe, Anschlussstelle, Rehhagen und
  // Ortskern. Die Koepfe sind EIN InstancedMesh und leuchten abends nur
  // ueber emissiveIntensity (17:30 Uhr) — null zusaetzliche PointLights.
  const lanternHeadMat = new THREE.MeshStandardMaterial({
    color: 0xbfb89a, emissive: 0xffb347, emissiveIntensity: 0, roughness: 0.45, metalness: 0.05
  });
  let currentLanternGlow = 0;
  const lanternPts = lanternPoints();
  {
    const pts = lanternPts;
    const poleMesh = new THREE.InstancedMesh(new THREE.CylinderGeometry(0.1, 0.15, 7.0, 8), HM.guard, pts.length);
    poleMesh.name = 'hesepe-lantern-poles';
    const headMesh = new THREE.InstancedMesh(new THREE.SphereGeometry(0.27, 10, 8), lanternHeadMat, pts.length);
    headMesh.name = 'hesepe-lantern-heads';
    pts.forEach((p, i) => {
      setInst(poleMesh, i, p.x, 3.5, p.z, 0);
      setInst(headMesh, i, p.x, 7.15, p.z, 0);
    });
    poleMesh.instanceMatrix.needsUpdate = true;
    headMesh.instanceMatrix.needsUpdate = true;
    group.add(poleMesh);
    group.add(headMesh);
  }
  // Brücken-Geländer als Fahr- und Lauf-Hindernis.
  const railHalf = W.bridgeDeckHalfZ + 4;
  for (let z = W.b218Z - railHalf; z <= W.b218Z + railHalf; z += 5) {
    addBulliBlocker(W.b68X - 8.4, z, 1.5);
    addBulliBlocker(W.b68X + 8.4, z, 1.5);
    addObstacle(W.b68X - 7.9, z, 0.9);
    addObstacle(W.b68X + 7.9, z, 0.9);
  }

  // Highway-Verkehr: Körper, Kabinen, Räder und Lampen als InstancedMesh.
  const hwCars = highwayCarsInit();
  const hwBodyGeo = new THREE.BoxGeometry(1.9, 1.05, 4.5);
  hwBodyGeo.translate(0, 0.88, 0);
  const hwBodyMesh = new THREE.InstancedMesh(hwBodyGeo, stdMat(0xffffff, 0.5, 0.35), hwCars.length);
  hwBodyMesh.name = 'hesepe-highway-bodies';
  const hwCabinGeo = new THREE.BoxGeometry(1.7, 0.72, 2.2);
  hwCabinGeo.translate(0, 1.72, -0.25);
  const hwCabinMesh = new THREE.InstancedMesh(hwCabinGeo, HM.dark, hwCars.length);
  hwCabinMesh.name = 'hesepe-highway-cabins';
  const hwWheelGeo = new THREE.CylinderGeometry(0.34, 0.34, 0.26, 10);
  hwWheelGeo.rotateZ(Math.PI / 2);
  const hwWheelMesh = new THREE.InstancedMesh(hwWheelGeo, HM.dark, hwCars.length * 4);
  hwWheelMesh.name = 'hesepe-highway-wheels';
  const hwLampMat = new THREE.MeshBasicMaterial({ color: 0xd8d4c2 });
  const hwLampMesh = new THREE.InstancedMesh(new THREE.SphereGeometry(0.11, 8, 6), hwLampMat, hwCars.length * 2);
  hwLampMesh.name = 'hesepe-highway-lamps';
  hwCars.forEach((c, i) => hwBodyMesh.setColorAt(i, col3.setHex(c.color)));
  if (hwBodyMesh.instanceColor) hwBodyMesh.instanceColor.needsUpdate = true;
  group.add(hwBodyMesh);
  group.add(hwCabinMesh);
  group.add(hwWheelMesh);
  group.add(hwLampMesh);
  const wheelOffsets = [[-0.95, 1.35], [0.95, 1.35], [-0.95, -1.35], [0.95, -1.35]];
  function updateHighwayMeshes() {
    hwCars.forEach((car, i) => {
      const p = highwayCarPos(car);
      setInst(hwBodyMesh, i, p.x, p.y, p.z, p.yaw);
      setInst(hwCabinMesh, i, p.x, p.y, p.z, p.yaw);
      const sy = Math.sin(p.yaw); const cy = Math.cos(p.yaw);
      wheelOffsets.forEach(([ox, oz], wi) => {
        const wx = p.x + ox * cy + oz * sy;
        const wz = p.z - ox * sy + oz * cy;
        euler.set(car.wheelSpin, p.yaw, 0, 'YXZ');
        quat.setFromEuler(euler);
        vec.set(wx, p.y + 0.34, wz);
        scl.set(1, 1, 1);
        m4.compose(vec, quat, scl);
        hwWheelMesh.setMatrixAt(i * 4 + wi, m4);
      });
      for (const li of [0, 1]) {
        const ox = li === 0 ? -0.58 : 0.58;
        const wx = p.x + ox * cy + 2.28 * sy;
        const wz = p.z - ox * sy + 2.28 * cy;
        setInst(hwLampMesh, i * 2 + li, wx, p.y + 0.95, wz, 0);
      }
    });
    hwBodyMesh.instanceMatrix.needsUpdate = true;
    hwCabinMesh.instanceMatrix.needsUpdate = true;
    hwWheelMesh.instanceMatrix.needsUpdate = true;
    hwLampMesh.instanceMatrix.needsUpdate = true;
  }
  updateHighwayMeshes();

  // LAB-Linienbus als Fahrzeuggruppe.
  const busGroup = new THREE.Group();
  busGroup.name = 'hesepe-linienbus';
  {
    const body = stdMat(0xd9a441, 0.55, 0.15);
    boxMesh(busGroup, 2.5, 1.9, 10.5, body, 0, 1.75, 0);
    boxMesh(busGroup, 2.54, 0.85, 9.6, HM.dark, 0, 2.25, 0.2);
    boxMesh(busGroup, 2.3, 0.65, 0.14, HM.dark, 0, 2.0, 5.32);
    boxMesh(busGroup, 2.52, 0.5, 10.52, stdMat(0x2e5a3a), 0, 0.95, 0);
    for (const [wx, wz] of [[-1.28, 3.2], [1.28, 3.2], [-1.28, -3.2], [1.28, -3.2]]) {
      const wheel = new THREE.Mesh(new THREE.CylinderGeometry(0.48, 0.48, 0.3, 12), HM.dark);
      wheel.rotation.z = Math.PI / 2;
      wheel.position.set(wx, 0.48, wz);
      busGroup.add(wheel);
    }
    const front = signPanel('LINIENBUS HESEPE', 2.1, 0.5, '#23406b', '#ffffff');
    front.position.set(0, 2.85, 5.28);
    busGroup.add(front);
    for (const sx of [-1, 1]) {
      const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.14, 10, 8), new THREE.MeshBasicMaterial({ color: 0xfff2b8 }));
      lamp.position.set(sx * 0.85, 1.25, 5.3);
      busGroup.add(lamp);
    }
  }
  group.add(busGroup);
  const busState = busInit();

  // Regionalzug RB18: Lokomotive plus zwei Wagen.
  const trainGroup = new THREE.Group();
  trainGroup.name = 'hesepe-rb18';
  {
    const carBody = stdMat(0xdfe3e6, 0.45, 0.3);
    const stripe = stdMat(0xc23b2a, 0.5, 0.2);
    const buildCar = (tag) => {
      const car = new THREE.Group();
      boxMesh(car, 2.9, 2.5, 13, carBody, 0, 2.15, 0);
      boxMesh(car, 2.94, 0.8, 12.7, HM.dark, 0, 2.75, 0);
      boxMesh(car, 2.94, 0.45, 12.7, stripe, 0, 1.55, 0);
      boxMesh(car, 2.6, 0.35, 12.2, HM.roofGrey, 0, 3.55, 0);
      boxMesh(car, 2.4, 0.8, 0.4, HM.dark, 0, 0.75, 4.4);
      boxMesh(car, 2.4, 0.8, 0.4, HM.dark, 0, 0.75, -4.4);
      const label = signPanel(tag, 3.6, 0.8, '#c23b2a', '#ffffff');
      label.position.set(0, 2.75, 6.53);
      car.add(label);
      return car;
    };
    const loco = buildCar('RB18');
    loco.position.z = -7;
    trainGroup.add(loco);
    for (const sx of [-1, 1]) {
      const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.16, 10, 8), new THREE.MeshBasicMaterial({ color: 0xfff6d8 }));
      lamp.position.set(sx * 0.9, 2.1, 6.55);
      loco.add(lamp);
    }
    const coach1 = buildCar('REGIONAL');
    coach1.position.z = -21.5;
    trainGroup.add(coach1);
    const coach2 = buildCar('REGIONAL');
    coach2.position.z = -36;
    trainGroup.add(coach2);
  }
  group.add(trainGroup);
  const trainState = trainInit();

  /* Abend-/Nacht-Lichter fuer den gesamten Verkehr (Pfeiler 9):
     2 InstancedMeshes (Front warmweiss, Rear tiefrot), 0 PointLights.
     Positionen folgen exakt den Fahrzeugmitten + yaw; Bus/RB18 mit
     eigener Breite/Hoehe. Nur abends/nachts draussen sichtbar. */
  const trafficLights = createTrafficNightLights(hwCars.length + 2);
  group.add(trafficLights.group);

  /* Grafik-FX Pfeiler 5 & 8: animierter Stichkanal-Wasserglanz (8
     Glanzstreifen auf x = 460, Drift 1,3 m/s) und funkelnder
     Nachthimmel (48 Sterne + Mond-Halo). Je ein dynamisches Effekt-
     system (userData.isDynamicEffect), 0 neue PointLights. */
  const canalWaterShimmer = createCanalWaterShimmer();
  group.add(canalWaterShimmer.group);
  const canalShimmerMesh = canalWaterShimmer.mesh;
  const nightStarfield = createNightStarfield();
  group.add(nightStarfield.group);
  const nightStarMesh = nightStarfield.starMesh;
  const moonHaloMesh = nightStarfield.haloMesh;
  function currentTrafficVehicles() {
    const vehicles = hwCars.map((c, i) => {
      const p = highwayCarPos(c);
      return { id: `car-${i}`, kind: 'car', road: c.road, x: p.x, y: p.y, z: p.z, yaw: p.yaw };
    });
    vehicles.push({ id: 'bus', kind: 'bus', x: busState.x, y: 0, z: busState.z, yaw: busState.yaw });
    vehicles.push({ id: 'train', kind: 'train', x: TRAIN_CFG.x, y: 0.35, z: trainState.z - 21.5, yaw: 0 });
    return vehicles;
  }
  function stepTrafficNightLights(hour, interior, vehicles) {
    return syncTrafficNightLights(trafficLights, hour, interior, vehicles);
  }

  // Vögel: ein einziges Dreiecks-Netz für alle Tiere.
  const birds = birdsInit();
  const birdPositions = new Float32Array(birds.length * 6 * 3);
  const birdGeo = new THREE.BufferGeometry();
  birdGeo.setAttribute('position', new THREE.BufferAttribute(birdPositions, 3));
  const birdMesh = new THREE.Mesh(birdGeo, new THREE.MeshBasicMaterial({ color: 0x25282a, side: THREE.DoubleSide }));
  birdMesh.name = 'hesepe-birds';
  birdMesh.frustumCulled = false;
  group.add(birdMesh);
  function updateBirdMeshes(t) {
    birdsStep(birds, t);
    const arr = birdGeo.attributes.position.array;
    birds.forEach((b, i) => {
      const o = i * 18;
      const hx = Math.sin(b.heading); const hz = Math.cos(b.heading);
      const px = Math.cos(b.heading); const pz = -Math.sin(b.heading);
      const tipLift = Math.sin(b.flap) * 0.9;
      const lx = b.x - px * b.wing; const lz = b.z - pz * b.wing;
      const rx2 = b.x + px * b.wing; const rz2 = b.z + pz * b.wing;
      const fx2 = b.x + hx * 1.1; const fz2 = b.z + hz * 1.1;
      const bx2 = b.x - hx * 0.9; const bz2 = b.z - hz * 0.9;
      arr.set([lx, b.y + tipLift, lz, rx2, b.y + tipLift, rz2, fx2, b.y, fz2], o);
      arr.set([lx, b.y + tipLift, lz, bx2, b.y, bz2, rx2, b.y + tipLift, rz2], o + 9);
    });
    birdGeo.attributes.position.needsUpdate = true;
  }
  updateBirdMeshes(0);

  /* Lebendige laendliche Welt: Stichkanal-Binnenschiff, Feld-
     Traktor mit rotem Anhaenger und sechs kreisende Stoerche. Reine
     Fahrzeuggruppen plus EIN Dreiecksnetz fuer die Stoerche; Licht nur
     ueber emissiveIntensity (0 neue PointLights). Wie der Regen sind
     diese bewegten Effekte im statischen Mesh-Budget ausgenommen. */
  const ruralTrackGroup = new THREE.Group();
  ruralTrackGroup.name = 'hesepe-rural-tracks';
  group.add(ruralTrackGroup);
  {
    /* Feldweg folgt der gerundeten Catmull-Rom-Schleife des Traktors. */
    const dirtMat = stdMat(0x8a7350, 1, 0);
    const dense = farmTractorPath().pts;
    for (let i = 0; i < dense.length; i += 3) {
      const a = dense[i];
      const b = dense[(i + 3) % dense.length];
      roadStrip(ruralTrackGroup, a.x, a.z, b.x, b.z, 4.5, 0.02, dirtMat);
    }
  }
  const bargeState = createCanalBarge();
  const bargeGroup = new THREE.Group();
  bargeGroup.name = 'hesepe-canal-barge';
  const bargeLightMat = new THREE.MeshStandardMaterial({
    color: 0x8a7a5a, emissive: 0xffc26b, emissiveIntensity: 0, roughness: 0.4, metalness: 0.05
  });
  let wakeMesh = null;
  {
    const hullMat = stdMat(0x3d4348, 0.6, 0.35);
    const rustMat = stdMat(0x7a3b2a, 0.8, 0.1);
    const cargoMat = stdMat(0xc2a35a, 1, 0);
    boxMesh(bargeGroup, 5.6, 0.7, 28, rustMat, 0, 0.35, 0).castShadow = true;
    boxMesh(bargeGroup, 5.6, 0.8, 28, hullMat, 0, 1.1, 0).castShadow = true;
    const bow = boxMesh(bargeGroup, 4.0, 1.5, 4.0, rustMat, 0, 0.72, 15.2);
    bow.rotation.y = Math.PI / 4;
    bow.castShadow = true;
    boxMesh(bargeGroup, 4.4, 0.85, 15, cargoMat, 0, 1.85, 2).castShadow = true;
    boxMesh(bargeGroup, 3.4, 0.5, 12, cargoMat, 0, 2.4, 2).castShadow = true;
    boxMesh(bargeGroup, 4.2, 2.3, 4.6, HM.white, 0, 2.6, -10.8).castShadow = true;
    boxMesh(bargeGroup, 4.3, 0.7, 4.7, HM.dark, 0, 3.15, -10.8);
    boxMesh(bargeGroup, 4.5, 0.25, 4.9, rustMat, 0, 3.85, -10.8).castShadow = true;
    const funnel = new THREE.Mesh(new THREE.CylinderGeometry(0.32, 0.38, 1.2, 10), HM.dark);
    funnel.position.set(0, 4.4, -12.2);
    funnel.castShadow = true;
    bargeGroup.add(funnel);
    const mast = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.05, 1.0, 6), HM.guard);
    mast.position.set(0, 4.35, -9.6);
    bargeGroup.add(mast);
    const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.17, 10, 8), bargeLightMat);
    lamp.name = 'hesepe-barge-light';
    lamp.position.set(0, 4.9, -9.6);
    bargeGroup.add(lamp);
    wakeMesh = new THREE.Mesh(
      new THREE.BoxGeometry(3.4, 0.04, 5),
      new THREE.MeshBasicMaterial({ color: 0xe8f2f2, transparent: true, opacity: 0.3, depthWrite: false })
    );
    wakeMesh.name = 'hesepe-barge-wake';
    wakeMesh.position.set(0, 0.08, 17.5);
    wakeMesh.castShadow = false;
    wakeMesh.receiveShadow = false;
    bargeGroup.add(wakeMesh);
  }
  group.add(bargeGroup);
  const tractorState = createFarmTractor();
  const tractorGroup = new THREE.Group();
  tractorGroup.name = 'hesepe-farm-tractor';
  const tractorLampMat = new THREE.MeshStandardMaterial({
    color: 0x9a917a, emissive: 0xffe9a8, emissiveIntensity: 0, roughness: 0.35, metalness: 0.05
  });
  const tractorWheels = [];
  {
    const greenMat = stdMat(0x2f7a34, 0.55, 0.25);
    const redMat = stdMat(0xb23a2e, 0.6, 0.15);
    const cargoMat = stdMat(0xc2a35a, 1, 0);
    boxMesh(tractorGroup, 1.7, 0.5, 4.6, HM.dark, 0, 0.85, 0).castShadow = true;
    boxMesh(tractorGroup, 1.8, 0.95, 2.4, greenMat, 0, 1.35, 1.35).castShadow = true;
    boxMesh(tractorGroup, 1.5, 0.7, 0.15, HM.dark, 0, 1.25, 2.58);
    boxMesh(tractorGroup, 1.9, 0.7, 1.8, greenMat, 0, 1.35, -1.1).castShadow = true;
    boxMesh(tractorGroup, 1.85, 1.35, 1.7, HM.dark, 0, 2.15, -1.1).castShadow = true;
    boxMesh(tractorGroup, 2.0, 0.18, 1.9, greenMat, 0, 2.9, -1.1).castShadow = true;
    for (const sx of [-1, 1]) boxMesh(tractorGroup, 0.5, 0.15, 2.2, greenMat, sx * 1.05, 1.78, -1.5);
    const exhaust = new THREE.Mesh(new THREE.CylinderGeometry(0.07, 0.07, 1.6, 8), HM.guard);
    exhaust.position.set(0.75, 2.2, 0.6);
    tractorGroup.add(exhaust);
    const wheelGeo = (r, w) => {
      const g = new THREE.CylinderGeometry(r, r, w, 14);
      g.rotateZ(Math.PI / 2);
      return g;
    };
    const addWheel = (parent, r, w, x, y, z) => {
      const m = new THREE.Mesh(wheelGeo(r, w), HM.dark);
      m.position.set(x, y, z);
      m.castShadow = true;
      parent.add(m);
      tractorWheels.push({ mesh: m, r });
      return m;
    };
    addWheel(tractorGroup, 0.55, 0.4, -1.02, 0.55, 1.7);
    addWheel(tractorGroup, 0.55, 0.4, 1.02, 0.55, 1.7);
    addWheel(tractorGroup, 0.88, 0.5, -1.08, 0.88, -1.55);
    addWheel(tractorGroup, 0.88, 0.5, 1.08, 0.88, -1.55);
    for (const sx of [-1, 1]) {
      const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.13, 10, 8), tractorLampMat);
      lamp.name = 'hesepe-tractor-headlight';
      lamp.position.set(sx * 0.62, 1.45, 2.6);
      tractorGroup.add(lamp);
    }
    boxMesh(tractorGroup, 0.18, 0.18, 1.8, HM.dark, 0, 0.8, -3.4);
    const trailer = new THREE.Group();
    trailer.name = 'hesepe-farm-trailer';
    trailer.position.set(0, 0, -4.9);
    tractorGroup.add(trailer);
    boxMesh(trailer, 2.1, 0.25, 3.4, redMat, 0, 1.05, 0).castShadow = true;
    boxMesh(trailer, 0.12, 0.75, 3.4, redMat, -1.0, 1.5, 0);
    boxMesh(trailer, 0.12, 0.75, 3.4, redMat, 1.0, 1.5, 0);
    boxMesh(trailer, 2.1, 0.75, 0.12, redMat, 0, 1.5, 1.65);
    boxMesh(trailer, 2.1, 0.75, 0.12, redMat, 0, 1.5, -1.65);
    boxMesh(trailer, 1.7, 0.55, 2.9, cargoMat, 0, 1.65, 0).castShadow = true;
    addWheel(trailer, 0.52, 0.38, -1.08, 0.52, -0.4);
    addWheel(trailer, 0.52, 0.38, 1.08, 0.52, -0.4);
  }
  group.add(tractorGroup);
  const flockState = createBirdFlock();
  const storkPositions = new Float32Array(flockState.birds.length * 6 * 3);
  const storkColors = new Float32Array(flockState.birds.length * 6 * 3);
  const storkGeo = new THREE.BufferGeometry();
  storkGeo.setAttribute('position', new THREE.BufferAttribute(storkPositions, 3));
  storkGeo.setAttribute('color', new THREE.BufferAttribute(storkColors, 3));
  const storkMesh = new THREE.Mesh(
    storkGeo,
    new THREE.MeshBasicMaterial({ vertexColors: true, side: THREE.DoubleSide })
  );
  storkMesh.name = 'hesepe-storks';
  storkMesh.frustumCulled = false;
  group.add(storkMesh);
  function updateStorkMeshes() {
    const arr = storkGeo.attributes.position.array;
    const col = storkGeo.attributes.color.array;
    flockState.birds.forEach((b, i) => {
      const o = i * 18;
      const hx = Math.sin(b.heading);
      const hz = Math.cos(b.heading);
      const px = Math.cos(b.heading);
      const pz = -Math.sin(b.heading);
      const wing = 2.7;
      const tipLift = b.flap * 1.4;
      const lx = b.x - px * wing;
      const lz = b.z - pz * wing;
      const rx2 = b.x + px * wing;
      const rz2 = b.z + pz * wing;
      arr.set([lx, b.y + tipLift, lz, rx2, b.y + tipLift, rz2, b.x + hx * 1.3, b.y, b.z + hz * 1.3], o);
      arr.set([lx, b.y + tipLift, lz, b.x - hx * 1.0, b.y, b.z - hz * 1.0, rx2, b.y + tipLift, rz2], o + 9);
      col.set([0.16, 0.16, 0.16, 0.16, 0.16, 0.16, 0.95, 0.94, 0.9], o);
      col.set([0.16, 0.16, 0.16, 0.95, 0.94, 0.9, 0.16, 0.16, 0.16], o + 9);
    });
    storkGeo.attributes.position.needsUpdate = true;
    storkGeo.attributes.color.needsUpdate = true;
  }
  function syncRuralWorld(step, hour) {
    stepCanalBarge(bargeState, step, hour);
    bargeGroup.position.set(bargeState.x, Math.sin(bargeState.z * 0.12) * 0.045, bargeState.z);
    bargeGroup.rotation.y = bargeState.yaw;
    bargeLightMat.emissiveIntensity = bargeState.lightOn ? 2.6 : 0.05;
    wakeMesh.material.opacity = 0.1 + bargeState.wake * 0.4;
    wakeMesh.scale.set(1, 1, 0.6 + bargeState.wake * 0.9);
    wakeMesh.visible = bargeState.wake > 0.05;
    stepFarmTractor(tractorState, step, hour);
    tractorGroup.position.set(tractorState.x, tractorState.y, tractorState.z);
    tractorGroup.rotation.y = tractorState.yaw;
    for (const w of tractorWheels) w.mesh.rotation.x = tractorState.wheelSpin * (0.55 / w.r);
    tractorLampMat.emissiveIntensity = tractorState.lightOn ? 2.8 : 0.07;
    stepBirdFlock(flockState, step);
    updateStorkMeshes();
  }
  syncRuralWorld(0, undefined);

  /* Wehende Fahnenmasten und Laden-Leuchtreklamen: Detail-Gruppen
     analog zu bargeGroup/tractorGroup (s.u. isDynamicEffect), damit
     die statischen Mesh-Budget-Zaehler stabil bleiben. Fahnen: je
     Mast 2 Segmente an Drehpunkten (dt-basiert im Tick). Leuchtreklamen:
     reines emissive ueber updateShopNeonBars, 0 neue PointLights. */
  const flagState = createWavingFlags();
  const flagGroup = new THREE.Group();
  flagGroup.name = 'hesepe-waving-flags';
  group.add(flagGroup);
  const flagPivots = [];
  for (const p of flagState.poles) {
    const baseY = groundHeightAt(p.x, p.z);
    const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.07, 0.11, FLAG_CFG.poleH, 8), HM.guard);
    pole.name = `hesepe-flag-pole-${p.id}`;
    pole.position.set(p.x, baseY + FLAG_CFG.poleH / 2, p.z);
    pole.castShadow = true;
    flagGroup.add(pole);
    const finial = new THREE.Mesh(new THREE.SphereGeometry(0.16, 10, 8), stdMat(0xe8b400, 0.35, 0.7));
    finial.position.set(p.x, baseY + FLAG_CFG.poleH + 0.12, p.z);
    flagGroup.add(finial);
    const pivots = [];
    let parentPivot = new THREE.Group();
    parentPivot.position.set(p.x, baseY + FLAG_CFG.poleH - 0.75, p.z);
    parentPivot.rotation.y = p.yaw;
    flagGroup.add(parentPivot);
    p.segments.forEach((s, si) => {
      const pivot = si === 0
        ? parentPivot
        : (() => {
            const inner = new THREE.Group();
            inner.position.set(FLAG_CFG.segLen, 0, 0);
            parentPivot.add(inner);
            return inner;
          })();
      const segGeo = new THREE.BoxGeometry(FLAG_CFG.segLen, FLAG_CFG.segH, 0.05);
      segGeo.translate(FLAG_CFG.segLen / 2, 0, 0);
      const segMat = new THREE.MeshStandardMaterial({ color: s.color, roughness: 0.85, metalness: 0, side: THREE.DoubleSide });
      const seg = new THREE.Mesh(segGeo, segMat);
      seg.name = `hesepe-flag-${p.id}-seg${si}`;
      seg.castShadow = true;
      pivot.add(seg);
      pivots.push(pivot);
      parentPivot = pivot;
    });
    flagPivots.push({ id: p.id, pivots });
    addObstacle(p.x, p.z, 0.9);
    addBulliBlocker(p.x, p.z, 1.2);
  }
  function syncFlagMeshes() {
    flagPivots.forEach((fp, pi) => {
      const poleState = flagState.poles[pi];
      fp.pivots.forEach((pivot, si) => {
        const s = poleState.segments[si];
        pivot.rotation.y = (si === 0 ? poleState.yaw : 0) + s.rotY;
        pivot.rotation.z = si === 0 ? 0 : s.tilt;
      });
    });
  }
  syncFlagMeshes();
  const neonGroup = new THREE.Group();
  neonGroup.name = 'hesepe-shop-neons';
  group.add(neonGroup);
  const shopNeonBars = createShopNeonBars().map((b) => {
    const mat = new THREE.MeshStandardMaterial({
      color: 0x2b2b2b, emissive: b.color, emissiveIntensity: SHOP_NEON_CFG.dayIntensity,
      roughness: 0.4, metalness: 0.05
    });
    const mesh = boxMesh(neonGroup, b.w, b.h, b.d, mat, b.x, b.y, b.z);
    mesh.name = `hesepe-neon-${b.id}`;
    mesh.castShadow = false;
    return { ...b, material: mat, mesh };
  });
  updateShopNeonBars(shopNeonBars, 12);

  /* LAB-Hof-Props (Pfeiler 6): Pflanzkuebel, Holzbaenke, Schaukaesten,
     Fahrradstaender und Poller als EINE Gruppe ausserhalb des
     statischen Mesh-Budgets (userData.isDynamicEffect), 0 PointLights.
     Alle Props stehen abseits von Zufahrt, Gehweg und Bulli-Parkzone;
     sie bekommen kleine Hindernis-Kreise an den Hofraendern. */
  const courtyardProps = createCourtyardProps(groundHeightAt);
  group.add(courtyardProps);
  for (const def of COURTYARD_PROP_LAYOUT.planters) {
    addObstacle(def.x, def.z, 1.15);
    addBulliBlocker(def.x, def.z, 1.35);
  }
  for (const def of COURTYARD_PROP_LAYOUT.benches) {
    addObstacle(def.x, def.z, 1.25);
    addBulliBlocker(def.x, def.z, 1.45);
  }
  for (const def of COURTYARD_PROP_LAYOUT.infoBoards) {
    addObstacle(def.x, def.z, 0.95);
    addBulliBlocker(def.x, def.z, 1.15);
  }
  for (const def of COURTYARD_PROP_LAYOUT.bikeRacks) {
    addObstacle(def.x, def.z, 1.05);
    addBulliBlocker(def.x, def.z, 1.25);
  }
  for (const def of COURTYARD_PROP_LAYOUT.bollards) {
    addObstacle(def.x, def.z, 0.32);
  }

  /* Weidezaeune & Wallhecken (Pfeiler 10): 24 rustikale Holz-Zaun-Segmente
     und 12 Wallhecken als genau 2 kompakte InstancedMeshes ausserhalb
     des statischen Budgets (isDynamicEffect), 0 PointLights. Alle Teile
     stehen exakt auf groundHeightAt und >= 6 m abseits von Fahrbahnen
     und Gebaeuden; als reine Feld-Dekoration ohne Hindernis-Kreise. */
  const ruralFences = createRuralFencesAndHedges(groundHeightAt);
  group.add(ruralFences);

  /* Glasdach-Bushaltestellen-Haeuschen (Pfeiler 12): 6 Haeuschen an
     den Schnellreise-Haltestellen als EINE Gruppe ausserhalb des
     statischen Budgets (isDynamicEffect), 0 PointLights. Jedes
     Haeuschen steht exakt auf groundHeightAt und abseits von
     Fahrbahn, LAB-Zufahrt und Bulli-Parkzone; die H-Schilder folgen
     im Tick der Stunde (0,25 tags, 2,2 abends/nachts). */
  const busShelters = createGermanBusShelters(groundHeightAt);
  group.add(busShelters);

  /* Animierte Schrankenbaeume & Kirchturm-Uhr (Pfeiler 13): EIN
     dynamischer Baum ausserhalb des statischen Budgets
     (isDynamicEffect), 0 neue PointLights. Die Schrankenposten
     stehen abseits der Fahrbahn am Bahnuebergang und bekommen
     kleine Hindernis-Kreise; der Tick senkt/hebelt die Arme mit
     dem RB18 und stellt die Turmzeiger auf ctx.hour. */
  const crossingClock = createCrossingBarriersAndClock(groundHeightAt);
  group.add(crossingClock.group);
  for (const def of CROSSING_BARRIER_CFG.barriers) {
    addObstacle(def.x, def.z, 0.85);
    addBulliBlocker(def.x, def.z, 0.95);
  }
  for (const def of BUS_SHELTER_LAYOUT) {
    addObstacle(def.x, def.z, 2.6);
    addBulliBlocker(def.x, def.z, 2.8);
  }
  /* Strassenrand-Sicherheit (Pfeiler 14): 20 verzinkte B68-Leitplanken an
     den Brueckenrampen, 20 Leitpfosten mit Reflektor-Kappen entlang Im
     Rehhagen (z = -64) und 6 Kurven-Richtungstafeln als EINE Gruppe
     ausserhalb des statischen Budgets (isDynamicEffect), 0 PointLights.
     Alle Teile stehen exakt auf groundHeightAt und abseits von
     Fahrbahnmitten, LAB-Zufahrt und Bulli-Parkzone; die Reflektoren
     folgen im Tick der Stunde (0,2 tags, 2,0 abends/nachts). */
  const roadsideSafety = createGermanRoadsideSafety(groundHeightAt);
  group.add(roadsideSafety);
  /* Windmuehle, Saegewerk & Wanderwegsweiser (Pfeiler 25):
     Niedersachsen-Hollaendermuehle mit drehbaren Gitter-Fluegeln
     und warmem Fenster, Holz-Saegewerk am Waldrand und 5 h├Âlzerne
     Wanderwegweiser als EINE Gruppe ausserhalb des statischen
     Budgets (isDynamicEffect), 0 PointLights. Die Fluegel drehen
     im Tick sanft mit 0,45 rad/s, das Fenster folgt der Stunde
     (0,2 tags, 2,0 abends/nachts). Turm, Unterstand und Weisern
     bekommen kleine Hindernis-Kreise. */
  const windmillMillP25 = createWindmillMillP25(groundHeightAt);
  group.add(windmillMillP25);
  addObstacle(WINDMILL_MILL_P25_LAYOUT.windmill.x, WINDMILL_MILL_P25_LAYOUT.windmill.z, WINDMILL_MILL_P25_LAYOUT.windmill.obstacleR);
  addObstacle(WINDMILL_MILL_P25_LAYOUT.sawmill.x, WINDMILL_MILL_P25_LAYOUT.sawmill.z, WINDMILL_MILL_P25_LAYOUT.sawmill.obstacleR);
  for (const def of WINDMILL_MILL_P25_LAYOUT.waymarkers) {
    addObstacle(def.x, def.z, 0.4);
  }
  /* Kleingarten-Kolonie (Pfeiler 26): 3 Holzlauben, 2 Gewaechshaeuser,
     3 Gemuese-Beete, 6 Streuobst-Apfelbaeume und 3 Bienenstoecke auf
     einer freien Feldrand-Parzelle suedlich der B218 als EINE Gruppe
     ausserhalb des statischen Mesh-Budgets (isDynamicEffect),
     0 PointLights. Lauben und Gewaechshaeuser bekommen Hindernis-
     Kreise; die beleuchteten Lauben-Fenster folgen im Tick der
     Stunde (0,2 tags, 1,9 abends/nachts). */
  const kleingaertenP26 = createKleingaertenP26(groundHeightAt);
  group.add(kleingaertenP26);
  for (const def of KLEINGAERTEN_P26_LAYOUT.huts) {
    addObstacle(def.x, def.z, 2.6);
    addBulliBlocker(def.x, def.z, 2.8);
  }
  for (const def of KLEINGAERTEN_P26_LAYOUT.greenhouses) {
    addObstacle(def.x, def.z, 2.9);
    addBulliBlocker(def.x, def.z, 3.1);
  }

  /* Gewerbe- & Ortskern-Veredelung (Pfeiler 27): Tankstellen-LED-
     Preismast + Luft-/Wasser-Saeule, Einkaufswagen-Unterstand mit
     Fahrradstaender, Baumarkt-Aussenlager und Bank-Vorplatz mit
     Bistro-Tischen + Geldautomat als EINE Gruppe ausserhalb des
     statischen Budgets (isDynamicEffect), 0 PointLights. Alle Teile
     stehen exakt auf groundHeightAt, frei von Tuer/Fahrbahn/LAB. */
  const commercialHubP27 = createCommercialHubP27(groundHeightAt);
  group.add(commercialHubP27);
  addObstacle(COMMERCIAL_HUB_P27_LAYOUT.tankstelle.mast.x, COMMERCIAL_HUB_P27_LAYOUT.tankstelle.mast.z, 1.1);
  addBulliBlocker(COMMERCIAL_HUB_P27_LAYOUT.tankstelle.mast.x, COMMERCIAL_HUB_P27_LAYOUT.tankstelle.mast.z, 1.3);
  addObstacle(COMMERCIAL_HUB_P27_LAYOUT.tankstelle.airWater.x, COMMERCIAL_HUB_P27_LAYOUT.tankstelle.airWater.z, 0.6);
  addBulliBlocker(COMMERCIAL_HUB_P27_LAYOUT.tankstelle.airWater.x, COMMERCIAL_HUB_P27_LAYOUT.tankstelle.airWater.z, 0.8);
  addObstacle(COMMERCIAL_HUB_P27_LAYOUT.markt.shelter.x, COMMERCIAL_HUB_P27_LAYOUT.markt.shelter.z, 2.6);
  addBulliBlocker(COMMERCIAL_HUB_P27_LAYOUT.markt.shelter.x, COMMERCIAL_HUB_P27_LAYOUT.markt.shelter.z, 2.8);
  addObstacle(COMMERCIAL_HUB_P27_LAYOUT.markt.bikeRack.x, COMMERCIAL_HUB_P27_LAYOUT.markt.bikeRack.z, 1.2);
  addBulliBlocker(COMMERCIAL_HUB_P27_LAYOUT.markt.bikeRack.x, COMMERCIAL_HUB_P27_LAYOUT.markt.bikeRack.z, 1.4);
  for (const def of COMMERCIAL_HUB_P27_LAYOUT.baumarkt.pallets) {
    addObstacle(def.x, def.z, 1.0);
    addBulliBlocker(def.x, def.z, 1.2);
  }
  addObstacle(COMMERCIAL_HUB_P27_LAYOUT.baumarkt.rack.x, COMMERCIAL_HUB_P27_LAYOUT.baumarkt.rack.z, 1.3);
  addBulliBlocker(COMMERCIAL_HUB_P27_LAYOUT.baumarkt.rack.x, COMMERCIAL_HUB_P27_LAYOUT.baumarkt.rack.z, 1.5);
  for (const def of COMMERCIAL_HUB_P27_LAYOUT.bank.tables) {
    addObstacle(def.x, def.z, 1.4);
    addBulliBlocker(def.x, def.z, 1.6);
  }
  addObstacle(COMMERCIAL_HUB_P27_LAYOUT.bank.atm.x, COMMERCIAL_HUB_P27_LAYOUT.bank.atm.z, 0.8);
  addBulliBlocker(COMMERCIAL_HUB_P27_LAYOUT.bank.atm.x, COMMERCIAL_HUB_P27_LAYOUT.bank.atm.z, 1.0);

  /* Hochfassaden-Details (Pfeiler 31): LAB-Oberlicht-Fensterband
     an den 6,0-m-Hallenwaenden, 2.-OG-Holzfensterlaeden und
     Sandstein-Gesimse (y = 3,55 m) an Bank, Schule und zentralen
     Wohnhaeusern, 4 Dorf-Balkone/Dachgauben hoch oben, Fallrohre
     und Hausnummern-Leuchten ueber den 2,55-m-Ladentueren als
     EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Alle Teile wandmontiert
     und hoch gelegen: keine Hindernis-Kreise noetig (die
     Gebaeude selbst tragen ihre Hindernisse aus main.js). */
  const upperFacadesP31 = createUpperFacadesP31(groundHeightAt);
  group.add(upperFacadesP31);

  /* Hallen-Architektur (Pfeiler 32): 8 Wandpilaster, Nord-Empore mit
     Steigleiter, 4 Holz-Tuerrahmen und hohe Einrichtung in der
     1:1-LAB-Halle als EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Keine Hindernis-Kreise: alle
     Teile stehen an Waenden, ueber Kopf (Empore 3,20 m frei) oder in
     Tuerlaibungen und blockieren keine Tuer, Station oder Laufweg.
     Notleuchten/Indikatoren folgen im Tick der Stunde bzw. dem
     Innenraum-Flag (updateHallArchP32). */
  const hallArchP32 = createHallArchP32(groundHeightAt);
  group.add(hallArchP32);

  /* Dorf-Handwerk & Kirchenvorplatz (Pfeiler 33): Baeckerei-
     Pergola, ueberdachte Fussgaengerbruecke, Hofladen-Stand und
     St.-Martin-Vorplatz als EINE Gruppe ausserhalb des
     statischen Budgets (isDynamicEffect), 0 neue PointLights.
     Alle Teile stehen exakt auf groundHeightAt und sind frei von
     Strassen, Haeusern, Kirche, Schule und den Pfeilern 19-27. */
  const villageCraftsP33 = createVillageCraftsP33(groundHeightAt);
  group.add(villageCraftsP33);
  addObstacle(VILLAGE_CRAFTS_P33_LAYOUT.bakery.x, VILLAGE_CRAFTS_P33_LAYOUT.bakery.z, 3.0);
  addBulliBlocker(VILLAGE_CRAFTS_P33_LAYOUT.bakery.x, VILLAGE_CRAFTS_P33_LAYOUT.bakery.z, 3.2);
  addObstacle(VILLAGE_CRAFTS_P33_LAYOUT.bridge.x - VILLAGE_CRAFTS_P33_CFG.abutmentX, VILLAGE_CRAFTS_P33_LAYOUT.bridge.z, 2.1);
  addBulliBlocker(VILLAGE_CRAFTS_P33_LAYOUT.bridge.x - VILLAGE_CRAFTS_P33_CFG.abutmentX, VILLAGE_CRAFTS_P33_LAYOUT.bridge.z, 2.3);
  addObstacle(VILLAGE_CRAFTS_P33_LAYOUT.bridge.x + VILLAGE_CRAFTS_P33_CFG.abutmentX, VILLAGE_CRAFTS_P33_LAYOUT.bridge.z, 2.1);
  addBulliBlocker(VILLAGE_CRAFTS_P33_LAYOUT.bridge.x + VILLAGE_CRAFTS_P33_CFG.abutmentX, VILLAGE_CRAFTS_P33_LAYOUT.bridge.z, 2.3);
  addObstacle(VILLAGE_CRAFTS_P33_LAYOUT.hofladen.x, VILLAGE_CRAFTS_P33_LAYOUT.hofladen.z, 2.4);
  addBulliBlocker(VILLAGE_CRAFTS_P33_LAYOUT.hofladen.x, VILLAGE_CRAFTS_P33_LAYOUT.hofladen.z, 2.6);
  addObstacle(VILLAGE_CRAFTS_P33_LAYOUT.churchSquare.steps.x, VILLAGE_CRAFTS_P33_LAYOUT.churchSquare.steps.z, 3.8);
  addBulliBlocker(VILLAGE_CRAFTS_P33_LAYOUT.churchSquare.steps.x, VILLAGE_CRAFTS_P33_LAYOUT.churchSquare.steps.z, 4.0);
  for (const def of VILLAGE_CRAFTS_P33_LAYOUT.churchSquare.bollards) {
    addObstacle(def.x, def.z, 0.5);
    addBulliBlocker(def.x, def.z, 0.7);
  }
  for (const def of VILLAGE_CRAFTS_P33_LAYOUT.churchSquare.candelabra) {
    addObstacle(def.x, def.z, 0.7);
    addBulliBlocker(def.x, def.z, 0.9);
  }

  /* Sichtbare 3D-Heim-Ausbaustufen (Pfeiler 15): Solardach, Sprachkurs-
     Pavillon, Gemeinschaftsgarten und Heim-Wallbox als EINE Gruppe
     ausserhalb des statischen Budgets (isDynamicEffect), 0 PointLights.
     Sichtbarkeit folgt der Maske aus main.js (S.facilities ueber
     ctx.expansionsMask); ohne Maske bleiben alle 4 unsichtbar. Keine
     Hindernis-Kreise: Die Stufe ist zustandsabhaengig sichtbar und
     steht ausserhalb aller Wege, Fahrbahnen und der Bulli-Parkzone. */
  const heimExpansions = createHeimExpansions3D(groundHeightAt);
  group.add(heimExpansions);
  let currentExpansionMask = 0;

  /* Niedersachsen-Dorfcharme (Pfeiler 13): 4 gelbe Ortseingangsschilder,
     Dorfbrunnen am Kirchplatz, 7 Geranienkaesten und 2 Post-Punkte als
     EINE Gruppe ausserhalb des statischen Budgets (isDynamicEffect),
     0 PointLights. Alle Teile exakt auf groundHeightAt und abseits von
     Fahrbahn, LAB-Tuerachse und Bulli-Parkzone; das Brunnenwasser
     schimmert im Tick (updateVillageCharm). */
  const villageCharm = createVillageCharm(groundHeightAt);
  group.add(villageCharm);
  for (const def of VILLAGE_CHARM_LAYOUT.signs) {
    addObstacle(def.x, def.z, 2.2);
    addBulliBlocker(def.x, def.z, 2.4);
  }
  addObstacle(VILLAGE_CHARM_LAYOUT.fountain.x, VILLAGE_CHARM_LAYOUT.fountain.z, 2.7);
  addBulliBlocker(VILLAGE_CHARM_LAYOUT.fountain.x, VILLAGE_CHARM_LAYOUT.fountain.z, 2.9);
  for (const def of VILLAGE_CHARM_LAYOUT.flowerBoxes) {
    addObstacle(def.x, def.z, 1.2);
    addBulliBlocker(def.x, def.z, 1.4);
  }
  for (const def of VILLAGE_CHARM_LAYOUT.postPoints) {
    const isDhl = def.id === 'dhl-paketstation';
    addObstacle(def.x, def.z, isDhl ? 1.4 : 0.7);
    addBulliBlocker(def.x, def.z, isDhl ? 1.6 : 0.9);
  }

  /* Campus- & Ortskern-Hero-Polish (Pfeiler 18): Parkplatz-Linien,
     Glascontainer, Strassenschilder, Kaminholz und Dachhauben als
     EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Boden-Teile bekommen kleine
     Hindernis-Kreise; Markierungslinien und Dachhauben nicht. */
  const campusHeroPolish = createCampusHeroPolish(groundHeightAt);
  group.add(campusHeroPolish);
  for (const def of CAMPUS_HERO_POLISH_LAYOUT.glassContainers) {
    addObstacle(def.x, def.z, 1.0);
    addBulliBlocker(def.x, def.z, 1.2);
  }
  for (const def of CAMPUS_HERO_POLISH_LAYOUT.streetSigns) {
    addObstacle(def.x, def.z, 0.6);
    addBulliBlocker(def.x, def.z, 0.8);
  }
  for (const def of CAMPUS_HERO_POLISH_LAYOUT.firewoodStacks) {
    addObstacle(def.x, def.z, 1.4);
    addBulliBlocker(def.x, def.z, 1.6);
  }
  /* Strassenleben (Pfeiler 19): 16 Granit-Bordsteine, 6 Verkehrs- und
     Wegweiserschilder, 6 Schaufenster-Fronten mit Streifen-Markisen,
     4 Stromverteilerkaesten und 2 Picknick-Sitzgruppen als EINE Gruppe
     ausserhalb des statischen Budgets (isDynamicEffect), 0 PointLights.
     Alle Teile stehen exakt auf groundHeightAt und abseits von
     Fahrbahnmitten, Tuerachse und Bulli-Parkzone; die Schaufenster
     folgen im Tick der Stunde (0,25 tags, 1,9 abends/nachts). */
  const streetlifeP19 = createStreetlifeP19(groundHeightAt);
  group.add(streetlifeP19);
  for (const def of STREETLIFE_P19_LAYOUT.signs) {
    addObstacle(def.x, def.z, 0.5);
    addBulliBlocker(def.x, def.z, 0.7);
  }
  for (const def of STREETLIFE_P19_LAYOUT.utilityBoxes) {
    addObstacle(def.x, def.z, 0.75);
    addBulliBlocker(def.x, def.z, 0.95);
  }
  for (const def of STREETLIFE_P19_LAYOUT.picnicGroups) {
    addObstacle(def.x, def.z, 1.5);
    addBulliBlocker(def.x, def.z, 1.7);
  }
  /* Niedersachsen-Bauernhof (Pfeiler 20): 2 Klinker-Feldscheunen,
     2 Getreidesilos, 16 Strohballen und 2 Weide-Unterstaende als EINE
     Gruppe ausserhalb des statischen Budgets (isDynamicEffect),
     0 PointLights. Alle Teile stehen exakt auf groundHeightAt und
     abseits der Fahrbahnmitten; Scheunen, Silos und Unterstaende
     bekommen Hindernis- und Bulli-Blocker-Kreise, die Strohballen
     nur kleine Hindernis-Kreise. */
  const ruralFarmP20 = createRuralFarmP20(groundHeightAt);
  group.add(ruralFarmP20);
  for (const def of RURAL_FARM_P20_LAYOUT.barns) {
    addObstacle(def.x, def.z, 7.2);
    addBulliBlocker(def.x, def.z, 7.6);
  }
  for (const def of RURAL_FARM_P20_LAYOUT.silos) {
    addObstacle(def.x, def.z, 2.3);
    addBulliBlocker(def.x, def.z, 2.6);
  }
  for (const def of RURAL_FARM_P20_LAYOUT.shelters) {
    addObstacle(def.x, def.z, 3.2);
    addBulliBlocker(def.x, def.z, 3.5);
  }
  for (const def of RURAL_FARM_P20_LAYOUT.strawBales) {
    addObstacle(def.x, def.z, 1);
  }
  /* Stichkanal-Anleger, Bahn-Signale und Dorf-Biergarten
     (Pfeiler 22): EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Biergarten-Lichterketten
     folgen im Tick der Stunde (0,2 tags, 2,2 abends/nachts). */
  const canalBiergartenP22 = createCanalBiergartenP22(groundHeightAt);
  group.add(canalBiergartenP22);
  for (const def of CANAL_BIERGARTEN_P22_LAYOUT.signals) {
    addObstacle(def.x, def.z, 0.8);
    addBulliBlocker(def.x, def.z, 1.0);
  }
  for (const def of CANAL_BIERGARTEN_P22_LAYOUT.garnituren) {
    addObstacle(def.x, def.z, 1.6);
  }
  for (const def of CANAL_BIERGARTEN_P22_LAYOUT.lampPosts) {
    addObstacle(def.x, def.z, 0.5);
  }
  /* Sportplatz & Feuerwehr (Pfeiler 23): Dorf-Bolzplatz mit Toren,
     Flutlichtmasten, Baenken und Eckfahnen plus Freiwillige Feuerwehr
     Hesepe mit Rolltoren, Schlauchturm, Sirene, Hydrant und
     pulsierendem Blaulicht als EINE Gruppe ausserhalb des statischen
     Budgets (isDynamicEffect), 0 PointLights. Flutlichter folgen im
     Tick der Stunde (0,2 tags, 2,4 abends/nachts), das Blaulicht
     pulsiert ueber elapsed. Masten, Baenke, Geraetehaus und Hydrant
     bekommen kleine Hindernis-Kreise. */
  const sportFeuerwehrP23 = createSportFeuerwehrP23(groundHeightAt);
  group.add(sportFeuerwehrP23);
  for (const def of SPORT_FEUERWEHR_P23_LAYOUT.floodlights) {
    addObstacle(def.x, def.z, 0.5);
    addBulliBlocker(def.x, def.z, 0.7);
  }
  for (const def of SPORT_FEUERWEHR_P23_LAYOUT.benches) {
    addObstacle(def.x, def.z, 1.9);
    addBulliBlocker(def.x, def.z, 2.1);
  }
  addObstacle(SPORT_FEUERWEHR_P23_LAYOUT.fireStation.x, SPORT_FEUERWEHR_P23_LAYOUT.fireStation.z, SPORT_FEUERWEHR_P23_LAYOUT.fireStation.obstacleR);
  addObstacle(SPORT_FEUERWEHR_P23_LAYOUT.hydrant.x, SPORT_FEUERWEHR_P23_LAYOUT.hydrant.z, SPORT_FEUERWEHR_P23_LAYOUT.hydrant.footprintR);

  /* Dorf-Spielplatz, Park-Pavillon & Gedenkstein und 4 Litfasssaeulen
     (Pfeiler 24): EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Alle Teile stehen exakt auf
     groundHeightAt und abseits von Fahrbahnen, LAB und Haeusern. */
  const parkKiosksP24 = createParkKiosksP24(groundHeightAt);
  group.add(parkKiosksP24);
  {
    const P24 = PARK_KIOSKS_P24_LAYOUT;
    const els = P24.playground.elements;
    addObstacle(els.tower.x, els.tower.z, 2.0);
    addBulliBlocker(els.tower.x, els.tower.z, 2.2);
    addObstacle(els.swing.x, els.swing.z, 2.4);
    addObstacle(els.sandbox.x, els.sandbox.z, 1.9);
    addObstacle(els.seesaw.x, els.seesaw.z, 1.6);
    addObstacle(els.bench.x, els.bench.z, 1.2);
    addObstacle(P24.pavilion.x, P24.pavilion.z, 2.9);
    addBulliBlocker(P24.pavilion.x, P24.pavilion.z, 3.1);
    addObstacle(P24.memorial.x, P24.memorial.z, 1.7);
    addBulliBlocker(P24.memorial.x, P24.memorial.z, 1.9);
    for (const def of P24.shrubs) addObstacle(def.x, def.z, 0.75);
    for (const def of P24.litfass) {
      addObstacle(def.x, def.z, 0.95);
      addBulliBlocker(def.x, def.z, 1.15);
    }
  }

  /* B68-Laermschutzwaende, Bruecken-Stuetzpfeiler/Widerlager und
     Kirchhof-Kapelle (Pfeiler 28): EINE Gruppe ausserhalb des
     statischen Budgets (isDynamicEffect), 0 PointLights. Alle
     Teile stehen exakt auf groundHeightAt und abseits von
     Fahrbahnen, LAB und Haeusern. */
  const soundwallChapelP28 = createSoundwallChapelP28(groundHeightAt);
  group.add(soundwallChapelP28);
  {
    const P28 = SOUNDWALL_CHAPEL_P28_LAYOUT;
    for (const def of P28.panels) addObstacle(def.x, def.z, 2.0);
    for (const def of P28.piers) {
      addObstacle(def.x, def.z, 1.7);
      addBulliBlocker(def.x, def.z, 1.9);
    }
    for (const def of P28.abutments) {
      addObstacle(def.x, def.z, 1.9);
      addBulliBlocker(def.x, def.z, 2.1);
    }
    addObstacle(P28.chapel.x, P28.chapel.z, 4.3);
    addBulliBlocker(P28.chapel.x, P28.chapel.z, 4.5);
    addObstacle(P28.memorialCross.x, P28.memorialCross.z, 1.1);
  }

  /* Campus-Torhaus, Leuchtpylon & Fahrrad-Unterstand (Pfeiler 29):
     Pfoertnerhaus (3,65 m), Leuchtpylon (4,50 m) mit Leuchttafel,
     Fahrrad-Unterstand (2,70 m) und 6 Trittplatten als EINE Gruppe
     ausserhalb des statischen Budgets (isDynamicEffect),
     0 PointLights. Fenster/Tafel folgen im Tick der Stunde
     (Glas 0,25/2,0, Tafel 0,35/2,2). Torhaus, Pylon und
     Unterstand-Pfosten bekommen Hindernis-Kreise; die flachen
     Platten nicht. */
  const campusGateP29 = createCampusGateP29(groundHeightAt);
  group.add(campusGateP29);
  addObstacle(CAMPUS_GATE_P29_LAYOUT.gatehouse.x, CAMPUS_GATE_P29_LAYOUT.gatehouse.z, CAMPUS_GATE_P29_LAYOUT.gatehouse.obstacleR);
  addBulliBlocker(CAMPUS_GATE_P29_LAYOUT.gatehouse.x, CAMPUS_GATE_P29_LAYOUT.gatehouse.z, CAMPUS_GATE_P29_LAYOUT.gatehouse.obstacleR + 0.2);
  addObstacle(CAMPUS_GATE_P29_LAYOUT.pylon.x, CAMPUS_GATE_P29_LAYOUT.pylon.z, CAMPUS_GATE_P29_LAYOUT.pylon.obstacleR);
  addBulliBlocker(CAMPUS_GATE_P29_LAYOUT.pylon.x, CAMPUS_GATE_P29_LAYOUT.pylon.z, CAMPUS_GATE_P29_LAYOUT.pylon.obstacleR + 0.2);
  for (const post of CAMPUS_GATE_P29_LAYOUT.shelter.posts) {
    addObstacle(CAMPUS_GATE_P29_LAYOUT.shelter.x + post.dx, CAMPUS_GATE_P29_LAYOUT.shelter.z + post.dz, 0.25);
  }

  /* Stichkanal-Schleuse, Steuerhaus, Wertstoffhof und Kanal-Laternen
     (Pfeiler 30): EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Kanzel-Verglasung und
     Laternenkoepfe folgen im Tick der Stunde (Kanzel 0,25 tags /
     2,0 abends-nachts, Laternen 0,2 tags / 2,2 abends-nachts).
     Steuerhaus, Halle, Container, Schranke, Schleusen-Waende,
     Masten und Tafeln bekommen Hindernis-Kreise. */
  const canalLockP30 = createCanalLockP30(groundHeightAt);
  group.add(canalLockP30);
  addObstacle(CANAL_LOCK_P30_LAYOUT.controlHouse.x, CANAL_LOCK_P30_LAYOUT.controlHouse.z, CANAL_LOCK_P30_LAYOUT.controlHouse.obstacleR);
  addBulliBlocker(CANAL_LOCK_P30_LAYOUT.controlHouse.x, CANAL_LOCK_P30_LAYOUT.controlHouse.z, CANAL_LOCK_P30_LAYOUT.controlHouse.obstacleR + 0.3);
  addObstacle(CANAL_LOCK_P30_LAYOUT.signal.x, CANAL_LOCK_P30_LAYOUT.signal.z, 0.5);
  addObstacle(CANAL_LOCK_P30_LAYOUT.wallWest.x, CANAL_LOCK_P30_LAYOUT.wallWest.z, 2.2);
  addObstacle(CANAL_LOCK_P30_LAYOUT.wallEast.x, CANAL_LOCK_P30_LAYOUT.wallEast.z, 2.2);
  addObstacle(CANAL_LOCK_P30_LAYOUT.depot.x, CANAL_LOCK_P30_LAYOUT.depot.z, CANAL_LOCK_P30_LAYOUT.depot.obstacleR);
  addBulliBlocker(CANAL_LOCK_P30_LAYOUT.depot.x, CANAL_LOCK_P30_LAYOUT.depot.z, CANAL_LOCK_P30_LAYOUT.depot.obstacleR + 0.3);
  for (const def of CANAL_LOCK_P30_LAYOUT.containers) addObstacle(def.x, def.z, 3.2);
  addObstacle(CANAL_LOCK_P30_LAYOUT.barrier.x, CANAL_LOCK_P30_LAYOUT.barrier.z, 0.8);
  for (const def of CANAL_LOCK_P30_LAYOUT.lanterns) addObstacle(def.x, def.z, 0.5);
  for (const def of CANAL_LOCK_P30_LAYOUT.kmSigns) addObstacle(def.x, def.z, 0.55);

  /* Bahnhof Hesepe: West-Bahnsteig (24 m), Glas-Wartedach,
     DB-Stationsschild, Leucht-Abfahrtstafel, Bahnhofsuhr,
     2 Leuchtmasten, Fahrkartenautomat, Fahrplan-Vitrine,
     2 Muelleimer und 5 Fahrrad-Buegel (Pfeiler 34): EINE Gruppe
     ausserhalb des statischen Budgets (isDynamicEffect),
     0 PointLights. Schild, Tafel, Uhr, Mastlampen und
     Automatendisplay folgen im Tick der Stunde. Pfosten,
     Masten, Automat, Eimer und Buegel bekommen
     Hindernis-Kreise; die begehbaren Bahnsteig- und
     Warteflaechen bleiben frei. */
  const bahnhofP34 = createBahnhofP34(groundHeightAt);
  group.add(bahnhofP34);
  addObstacle(BAHNHOF_P34_LAYOUT.sign.x, BAHNHOF_P34_LAYOUT.sign.z, BAHNHOF_P34_LAYOUT.sign.obstacleR);
  addObstacle(BAHNHOF_P34_LAYOUT.departure.x, BAHNHOF_P34_LAYOUT.departure.z, BAHNHOF_P34_LAYOUT.departure.obstacleR);
  addObstacle(BAHNHOF_P34_LAYOUT.clock.x, BAHNHOF_P34_LAYOUT.clock.z, BAHNHOF_P34_LAYOUT.clock.obstacleR);
  for (const def of BAHNHOF_P34_LAYOUT.masts) addObstacle(def.x, def.z, def.obstacleR);
  addObstacle(BAHNHOF_P34_LAYOUT.ticketMachine.x, BAHNHOF_P34_LAYOUT.ticketMachine.z, BAHNHOF_P34_LAYOUT.ticketMachine.obstacleR);
  addBulliBlocker(BAHNHOF_P34_LAYOUT.ticketMachine.x, BAHNHOF_P34_LAYOUT.ticketMachine.z, BAHNHOF_P34_LAYOUT.ticketMachine.obstacleR + 0.3);
  for (const post of BAHNHOF_P34_LAYOUT.shelter.posts) {
    addObstacle(BAHNHOF_P34_LAYOUT.shelter.x + post.dx, BAHNHOF_P34_LAYOUT.shelter.z + post.dz, 0.25);
  }
  for (const def of BAHNHOF_P34_LAYOUT.bins) addObstacle(def.x, def.z, def.obstacleR);
  for (const def of BAHNHOF_P34_LAYOUT.bikeRacks) addObstacle(def.x, def.z, def.obstacleR);
  /* B68-/B218-Schilderbruecken, Ententeich und Infopylone
     (Pfeiler 35): EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Leuchtstreifen, Tafeln,
     Vitrinen und Teichwasser folgen im Tick der Stunde und der
     verstrichenen Zeit. Pfeiler, Bank, Findlinge, Stegmitte und
     Pylone bekommen Hindernis-Kreise; die Fahrbahnmitten bleiben
     frei (lichte Hoehe 5,80 m ueber dem Asphalt). */
  const gantryPondP35 = createGantryPondP35(groundHeightAt);
  group.add(gantryPondP35);
  for (const gDef of GANTRY_POND_P35_LAYOUT.gantries) {
    for (const pDef of gDef.pillars) {
      addObstacle(pDef.x, pDef.z, 1.0);
      addBulliBlocker(pDef.x, pDef.z, 1.2);
    }
  }
  addObstacle(GANTRY_POND_P35_LAYOUT.pond.bench.x, GANTRY_POND_P35_LAYOUT.pond.bench.z, 1.3);
  addObstacle(GANTRY_POND_P35_LAYOUT.pond.x + GANTRY_POND_P35_CFG.pond.pierX,
    GANTRY_POND_P35_LAYOUT.pond.z + 5.6, 1.4);
  for (const bDef of GANTRY_POND_P35_LAYOUT.pond.boulders) {
    addObstacle(GANTRY_POND_P35_LAYOUT.pond.x + bDef.dx,
      GANTRY_POND_P35_LAYOUT.pond.z + bDef.dz, bDef.s + 0.3);
  }
  for (const def of GANTRY_POND_P35_LAYOUT.pylons) {
    addObstacle(def.x, def.z, def.obstacleR);
    addBulliBlocker(def.x, def.z, def.obstacleR + 0.2);
  }

  /* Lebendiger Dorfkern (Pfeiler 36): Apotheken-Kreuz & Ausleger mit
     Notdienst-Kaestchen, Dorf-Cafe-Terrasse mit Sonnenschirmen,
     Dorf-Infokiosk und Strassennamenschilder mit Blumenpyramiden
     als EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Kreuz, Notdienst-Kaestchen
     und Schaukasten-Vitrine folgen im Tick der Stunde (Kreuz
     0,35 tags / 2,4 abends-nachts, Kaestchen 0,25 / 2,0, Vitrine
     0,25 / 1,9). Mast, Tische, Kiosk, Schilder und Pyramiden
     bekommen Hindernis-Kreise; die Hocker nur kleine Kreise. */
  const villageCoreP36 = createVillageCoreP36(groundHeightAt);
  group.add(villageCoreP36);
  addObstacle(VILLAGE_CORE_P36_LAYOUT.pharmacy.x, VILLAGE_CORE_P36_LAYOUT.pharmacy.z, VILLAGE_CORE_P36_LAYOUT.pharmacy.obstacleR);
  addBulliBlocker(VILLAGE_CORE_P36_LAYOUT.pharmacy.x, VILLAGE_CORE_P36_LAYOUT.pharmacy.z, VILLAGE_CORE_P36_LAYOUT.pharmacy.obstacleR + 0.2);
  for (const def of VILLAGE_CORE_P36_LAYOUT.cafeTables) {
    addObstacle(def.x, def.z, 0.9);
    addBulliBlocker(def.x, def.z, 1.1);
  }
  for (const def of VILLAGE_CORE_P36_LAYOUT.cafeStools) addObstacle(def.x, def.z, 0.35);
  addObstacle(VILLAGE_CORE_P36_LAYOUT.kiosk.x, VILLAGE_CORE_P36_LAYOUT.kiosk.z, VILLAGE_CORE_P36_LAYOUT.kiosk.obstacleR);
  addBulliBlocker(VILLAGE_CORE_P36_LAYOUT.kiosk.x, VILLAGE_CORE_P36_LAYOUT.kiosk.z, VILLAGE_CORE_P36_LAYOUT.kiosk.obstacleR + 0.2);
  for (const def of VILLAGE_CORE_P36_LAYOUT.streetSigns) {
    addObstacle(def.x, def.z, 0.5);
    addBulliBlocker(def.x, def.z, 0.7);
  }
  for (const def of VILLAGE_CORE_P36_LAYOUT.flowerPyramids) {
    addObstacle(def.x, def.z, 1.2);
    addBulliBlocker(def.x, def.z, 1.4);
  }

  /* Schulhof, Sportplatz-Tribuene, Altglas-Insel & Postbriefkasten
     (Pfeiler 38): Basketballfeld mit 2 Koerben vor der Grundschule,
     Fahnenmast mit wehendem Banner, Fahrrad-Unterstand und
     Pausenbaenke deutsch daneben, ueberdachte Tribuene mit
     Anzeigetafel am Bolzplatz (Pfeiler 23) sowie Altglas-Iglus,
     Papiercontainer und gelber Postbriefkasten am Strassenrand
     als EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Anzeigetafel folgt im Tick
     der Stunde (0,35 tags / 2,3 abends-nachts), das Banner weht
     ueber elapsed. Masten, Pfosten, Baenke, Iglus und Kasten
     bekommen Hindernis-Kreise; das flache Feld nicht. */
  const schoolyardP38 = createSchoolyardP38(groundHeightAt);
  group.add(schoolyardP38);
  for (const def of SCHOOLYARD_P38_LAYOUT.hoops) {
    addObstacle(def.x, def.z, 0.55);
    addBulliBlocker(def.x, def.z, 0.75);
  }
  addObstacle(SCHOOLYARD_P38_LAYOUT.flagpole.x, SCHOOLYARD_P38_LAYOUT.flagpole.z, SCHOOLYARD_P38_LAYOUT.flagpole.footprintR);
  addBulliBlocker(SCHOOLYARD_P38_LAYOUT.flagpole.x, SCHOOLYARD_P38_LAYOUT.flagpole.z, SCHOOLYARD_P38_LAYOUT.flagpole.footprintR + 0.2);
  for (const px of [-2.85, 2.85]) {
    for (const pz of [-0.8, 0.8]) {
      addObstacle(SCHOOLYARD_P38_LAYOUT.bikeShelter.x + px, SCHOOLYARD_P38_LAYOUT.bikeShelter.z + pz, 0.25);
    }
  }
  for (const def of SCHOOLYARD_P38_LAYOUT.benches) addObstacle(def.x, def.z, def.footprintR);
  addObstacle(SCHOOLYARD_P38_LAYOUT.tribune.x, SCHOOLYARD_P38_LAYOUT.tribune.z, SCHOOLYARD_P38_LAYOUT.tribune.obstacleR);
  addObstacle(SCHOOLYARD_P38_LAYOUT.scoreboard.x, SCHOOLYARD_P38_LAYOUT.scoreboard.z, SCHOOLYARD_P38_LAYOUT.scoreboard.footprintR);
  for (const def of SCHOOLYARD_P38_LAYOUT.glassIgloos) addObstacle(def.x, def.z, def.footprintR);
  addObstacle(SCHOOLYARD_P38_LAYOUT.paperContainer.x, SCHOOLYARD_P38_LAYOUT.paperContainer.z, SCHOOLYARD_P38_LAYOUT.paperContainer.footprintR);
  addObstacle(SCHOOLYARD_P38_LAYOUT.postbox.x, SCHOOLYARD_P38_LAYOUT.postbox.z, SCHOOLYARD_P38_LAYOUT.postbox.footprintR);

  /* Trafoturm, Busdepot-Carport, Regiomat-Haeuschen und
     Zebrastreifen-Warnmasten (Pfeiler 44): historischer
     Klinker-Trafoturm (7,20 m) am Feldrand suedlich des Gewerbegebiets,
     offener 3,60-m-Busdepot- und Kommunal-Carport daneben, 2
     Regiomat-Haeuschen (2,55 m) an der Bahnhofstrasse und im
     Ortskern sowie 4 beleuchtete 3,35-m-Warnmasten an den
     Zebrastreifen vor dem LAB und an der Kirche als EINE Gruppe
     ausserhalb des statischen Budgets (isDynamicEffect),
     0 PointLights. Lampe, Balken und Schaufenster folgen im Tick
     der Stunde, die Warnleuchten pulsieren ueber elapsed. Turm,
     Carport-Pfosten, Haeuschen und Masten bekommen
     Hindernis-Kreise. */
  const trafoturmP44 = createTrafoturmP44(groundHeightAt);
  group.add(trafoturmP44);
  addObstacle(TRAFOTURM_P44_LAYOUT.transformer.x, TRAFOTURM_P44_LAYOUT.transformer.z, TRAFOTURM_P44_LAYOUT.transformer.obstacleR);
  addBulliBlocker(TRAFOTURM_P44_LAYOUT.transformer.x, TRAFOTURM_P44_LAYOUT.transformer.z, TRAFOTURM_P44_LAYOUT.transformer.obstacleR + 0.2);
  for (const px of [-TRAFOTURM_P44_LAYOUT.carport.postInsetX, TRAFOTURM_P44_LAYOUT.carport.postInsetX]) {
    for (const pz of [-TRAFOTURM_P44_LAYOUT.carport.postInsetZ, TRAFOTURM_P44_LAYOUT.carport.postInsetZ]) {
      addObstacle(TRAFOTURM_P44_LAYOUT.carport.x + px, TRAFOTURM_P44_LAYOUT.carport.z + pz, 0.3);
    }
  }
  for (const def of TRAFOTURM_P44_LAYOUT.regiomats) {
    addObstacle(def.x, def.z, def.obstacleR);
    addBulliBlocker(def.x, def.z, def.obstacleR + 0.2);
  }
  for (const def of TRAFOTURM_P44_LAYOUT.crossingMasts) {
    addObstacle(def.x, def.z, def.footprintR);
    addBulliBlocker(def.x, def.z, def.footprintR + 0.2);
  }

  /* Dorf-Maibaum, Dorffest-Pavillon, Hydranten und Wanderkarte
     (Pfeiler 43): EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Kranzlicht, Girlanden,
     Wanderstreifen/-tafel und Baender-Wiegen folgen im Tick der
     Stunde und der verstrichenen Zeit. Sockel, Pavillonpfosten,
     Grilltresen, Hydranten und Tafelpfosten bekommen
     Hindernis-Kreise; Fahrbahnmitten bleiben frei. */
  const maibaumP43 = createMaibaumP43(groundHeightAt);
  group.add(maibaumP43);
  addObstacle(MAIBAUM_P43_LAYOUT.maibaum.x, MAIBAUM_P43_LAYOUT.maibaum.z, 1.3);
  addBulliBlocker(MAIBAUM_P43_LAYOUT.maibaum.x, MAIBAUM_P43_LAYOUT.maibaum.z, 1.5);
  {
    const pv = MAIBAUM_P43_LAYOUT.pavillon;
    const cosRy = Math.cos(pv.ry || 0);
    const sinRy = Math.sin(pv.ry || 0);
    const toWorld = (dx, dz) => ({
      x: pv.x + dx * cosRy + dz * sinRy,
      z: pv.z - dx * sinRy + dz * cosRy
    });
    for (const px of [-2.5, 0, 2.5]) {
      for (const pz of [-2.0, 2.0]) {
        const wp = toWorld(px, pz);
        addObstacle(wp.x, wp.z, 0.25);
      }
    }
    const cw = toWorld(0, MAIBAUM_P43_CFG.pavillon.counterZ);
    addObstacle(cw.x, cw.z, 1.9);
  }
  for (const def of MAIBAUM_P43_LAYOUT.hydrants) {
    addObstacle(def.x, def.z, 0.3);
    addBulliBlocker(def.x, def.z, 0.45);
  }
  {
    const wd = MAIBAUM_P43_LAYOUT.wander;
    const cosRy = Math.cos(wd.ry || 0);
    const sinRy = Math.sin(wd.ry || 0);
    for (const px of [-MAIBAUM_P43_CFG.wander.postX, MAIBAUM_P43_CFG.wander.postX]) {
      addObstacle(
        wd.x + px * cosRy + -0.12 * sinRy,
        wd.z - px * sinRy + -0.12 * cosRy, 0.3);
    }
  }

  /* Funkmast, Willkommensportal, B218-Wartehaeuschen und
     Leinpfad-Steine (Pfeiler 45): Gittermast mit Container am
     Ostfeld, Holzportal ueber der B218 (Pfeiler abseits der
     Fahrbahn, Durchfahrt 4,60 m frei), zwei Wartehaeuschen am
     Fahrbahnrand und vier Kilometersteine mit Baenken am
     Westufer als EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Schild-Emissive folgt im
     Tick der Stunde, das Flugsicherungslicht blinkt ueber
     elapsed. Mastfuss, Container, Portalpfeiler, Haeuschen,
     Steine und Baenke bekommen Hindernis-Kreise; die
     Durchfahrt unter dem Portalbalken bleibt frei. */
  const radioMastP45 = createRadioMastP45(groundHeightAt);
  group.add(radioMastP45);
  addObstacle(RADIO_MAST_P45_LAYOUT.mast.x, RADIO_MAST_P45_LAYOUT.mast.z, RADIO_MAST_P45_LAYOUT.mast.obstacleR);
  addBulliBlocker(RADIO_MAST_P45_LAYOUT.mast.x, RADIO_MAST_P45_LAYOUT.mast.z, RADIO_MAST_P45_LAYOUT.mast.obstacleR + 0.2);
  addObstacle(RADIO_MAST_P45_LAYOUT.mast.x + RADIO_MAST_P45_LAYOUT.mast.container.dx, RADIO_MAST_P45_LAYOUT.mast.z + RADIO_MAST_P45_LAYOUT.mast.container.dz, RADIO_MAST_P45_LAYOUT.mast.container.obstacleR);
  addBulliBlocker(RADIO_MAST_P45_LAYOUT.mast.x + RADIO_MAST_P45_LAYOUT.mast.container.dx, RADIO_MAST_P45_LAYOUT.mast.z + RADIO_MAST_P45_LAYOUT.mast.container.dz, RADIO_MAST_P45_LAYOUT.mast.container.obstacleR + 0.2);
  for (const def of RADIO_MAST_P45_LAYOUT.portal.pillars) {
    addObstacle(RADIO_MAST_P45_LAYOUT.portal.x, def.z, def.footprintR);
    addBulliBlocker(RADIO_MAST_P45_LAYOUT.portal.x, def.z, def.footprintR + 0.2);
  }
  for (const def of RADIO_MAST_P45_LAYOUT.shelters) {
    addObstacle(def.x, def.z, 1.8);
    addBulliBlocker(def.x, def.z, 2);
  }
  for (const def of RADIO_MAST_P45_LAYOUT.milestones) {
    addObstacle(def.x, def.z, 0.6);
    addObstacle(def.x - 1.4, def.z + 0.9, 1);
  }

  /* Buecherzellen, Landmaschinen-Unterstand, Bachdurchlass &
     Busfahrplan-Stelen (Pfeiler 46): 2 beleuchtete
     Buecherzellen (2,35 m) im Rehhagen und im Ortskern-West,
     4,60-m-Unterstand im Nordfeld oestlich der B68,
     Naturstein-Bachdurchlass mit Wanderbank im Suedfeld und
     2 beleuchtete 2,80-m-Stelen an Hauptstrasse und B218 als
     EINE Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Glas, Innenlichter und
     Fahrplan-Kaesten folgen im Tick der Stunde. Pfosten,
     Brustungen, Stelen und Bank bekommen Hindernis-Kreise. */
  const buecherzelleP46 = createBuecherzelleP46(groundHeightAt);
  group.add(buecherzelleP46);
  for (const def of BUECHERZELLE_P46_LAYOUT.bookCells) {
    addObstacle(def.x, def.z, def.footprintR);
    addBulliBlocker(def.x, def.z, def.footprintR + 0.2);
  }
  for (const px of BUECHERZELLE_P46_CFG.shed.postXs) {
    addObstacle(BUECHERZELLE_P46_LAYOUT.shed.x + px, BUECHERZELLE_P46_LAYOUT.shed.z + BUECHERZELLE_P46_CFG.shed.postFrontZ, 0.25);
    addObstacle(BUECHERZELLE_P46_LAYOUT.shed.x + px, BUECHERZELLE_P46_LAYOUT.shed.z + BUECHERZELLE_P46_CFG.shed.postBackZ, 0.25);
  }
  for (const pdef of BUECHERZELLE_P46_CFG.shed.pallets) {
    addObstacle(BUECHERZELLE_P46_LAYOUT.shed.x + pdef.dx, BUECHERZELLE_P46_LAYOUT.shed.z + pdef.dz, 0.9);
  }
  for (const px of [-1.12, 1.12]) {
    for (const pz of [-2.1, 2.1]) {
      addObstacle(BUECHERZELLE_P46_LAYOUT.culvert.x + px, BUECHERZELLE_P46_LAYOUT.culvert.z + pz, 0.35);
    }
  }
  addObstacle(BUECHERZELLE_P46_LAYOUT.culvert.bench.x, BUECHERZELLE_P46_LAYOUT.culvert.bench.z, BUECHERZELLE_P46_LAYOUT.culvert.bench.footprintR);
  for (const def of BUECHERZELLE_P46_LAYOUT.steles) {
    addObstacle(def.x, def.z, def.footprintR);
    addBulliBlocker(def.x, def.z, def.footprintR + 0.2);
  }

  /* Dorfladen-Ausleger, Schwengelpumpe, Streugut-Depot und
     Campus-Wegweiser-Stelen (Pfeiler 47): 3 schmiedeeiserne
     Ausleger (3,60 m) an den Dorfhaus-Fassaden der zweiten
     Reihe, Schwengelpumpe mit Trog (2,40 m) am suedlichen
     Festwiesen-Eckchen, Kommunal-Depot (2,85 m) im Gewerbe und
     4 beleuchtete Stelen (2,95 m) an Knotenpunkten als EINE
     Gruppe ausserhalb des statischen Budgets
     (isDynamicEffect), 0 PointLights. Tafeln, Laternchen und
     Leuchtkasten folgen im Tick der Stunde. Fassaden-Platten,
     Pumpe, Depot-Pfosten, Kisten, Holzstapel und Stelen
     bekommen Hindernis-Kreise; Fahrbahnmitten bleiben frei. */
  const tradeTotemsP47 = createTradeTotemsP47(groundHeightAt);
  group.add(tradeTotemsP47);
  for (const def of TRADE_TOTEMS_P47_LAYOUT.tradeSigns) {
    addObstacle(def.x, def.z, 0.35);
    addBulliBlocker(def.x, def.z, 0.5);
  }
  addObstacle(TRADE_TOTEMS_P47_LAYOUT.pump.x, TRADE_TOTEMS_P47_LAYOUT.pump.z, TRADE_TOTEMS_P47_LAYOUT.pump.obstacleR);
  addBulliBlocker(TRADE_TOTEMS_P47_LAYOUT.pump.x, TRADE_TOTEMS_P47_LAYOUT.pump.z, TRADE_TOTEMS_P47_LAYOUT.pump.obstacleR + 0.2);
  {
    const dp = TRADE_TOTEMS_P47_LAYOUT.depot;
    const DC = TRADE_TOTEMS_P47_CFG.depot;
    for (const px of [-DC.postX, DC.postX]) {
      for (const pz of [DC.postZBack, DC.postZFront]) {
        addObstacle(dp.x + px, dp.z + pz, 0.25);
      }
    }
    for (const bdef of dp.gritBoxes) addObstacle(dp.x + bdef.dx, dp.z + bdef.dz, 0.85);
    addObstacle(dp.x + dp.woodPile.dx, dp.z + dp.woodPile.dz, 1.3);
    addBulliBlocker(dp.x + dp.woodPile.dx, dp.z + dp.woodPile.dz, 1.5);
  }
  for (const def of TRADE_TOTEMS_P47_LAYOUT.steles) {
    addObstacle(def.x, def.z, def.footprintR);
    addBulliBlocker(def.x, def.z, def.footprintR + 0.2);
  }

  // Ziehende Wolken: 14 Cluster (je 3 weiche Puffs) in EINEM
  // InstancedMesh bei 115..160 m. Der Tick driftet sie langsam im Wind
  // und toent sie nach Tageszeit (Abendrot golden/rosa, nachts dunkel).
  const cloudClusters = cloudsInit();
  const puffCount = cloudClusters.reduce((n, c) => n + c.puffs.length, 0);
  const cloudMat = new THREE.MeshStandardMaterial({
    color: 0xffffff, roughness: 1, metalness: 0, transparent: true, opacity: 0.88
  });
  const cloudMesh = new THREE.InstancedMesh(new THREE.SphereGeometry(1, 10, 8), cloudMat, Math.max(1, puffCount));
  cloudMesh.name = 'hesepe-clouds';
  cloudMesh.frustumCulled = false;
  cloudMesh.castShadow = false;
  cloudMesh.receiveShadow = false;
  group.add(cloudMesh);
  function updateCloudMeshes(dt, dayElev, hour) {
    cloudsStep(cloudClusters, dt);
    let idx = 0;
    for (const c of cloudClusters) {
      for (const p of c.puffs) {
        setInst(cloudMesh, idx, c.x + p.ox, c.y + p.oy, c.z + p.oz, 0, p.sx, p.sy, p.sz);
        idx++;
      }
    }
    cloudMesh.instanceMatrix.needsUpdate = true;
    cloudMat.color.setHex(cloudColorAt(dayElev, hour));
  }
  updateCloudMeshes(0, 1, undefined);

  /* 3D-Regen-Finish: EIN InstancedMesh mit 160 feinen Streifen in einem
     22-m-Zylinder um den Fokus. Deterministische Tropfen (LCG-Seed),
     fallen mit 14-20 m/s und kippen mit dem Bulli-Tempo (rainSlantAt).
     Nur sichtbar bei Regen draussen (rainVisibleFor) — im Innenraum
     immer unsichtbar. Dynamischer Effekt, daher nicht im statischen
     Welt-Budget (stats) gezaehlt; 0 neue Lichter. */
  const rainDrops = [];
  {
    let seed = 90210;
    const rnd = () => {
      seed = (seed * 1103515245 + 12345) & 0x7fffffff;
      return seed / 0x7fffffff;
    };
    for (let i = 0; i < RAIN_CFG.count; i++) {
      rainDrops.push({
        x: (rnd() - 0.5) * 2 * RAIN_CFG.radius,
        y: rnd() * RAIN_CFG.height,
        z: (rnd() - 0.5) * 2 * RAIN_CFG.radius,
        fall: 14 + rnd() * 6
      });
    }
  }
  const rainMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(0.02, 0.7, 0.02),
    new THREE.MeshBasicMaterial({ color: 0xd6e9f7, transparent: true, opacity: 0.5, depthWrite: false }),
    RAIN_CFG.count
  );
  rainMesh.name = 'hesepe-rain';
  rainMesh.frustumCulled = false;
  rainMesh.castShadow = false;
  rainMesh.receiveShadow = false;
  rainMesh.visible = false;
  group.add(rainMesh);
  const lightningState = createLightningState();
  let currentRainSlant = RAIN_CFG.baseSlantRad;
  const rainDummy = new THREE.Object3D();
  rainDummy.rotation.order = 'YXZ';
  function updateRainMeshes(step, focusX, focusZ, focusYaw, speedMs) {
    const dt = Math.max(0, Math.min(0.1, Number(step) || 0));
    currentRainSlant = rainSlantAt(speedMs);
    const fx = Number(focusX) || 0;
    const fz = Number(focusZ) || 0;
    const yaw = Number(focusYaw) || 0;
    for (let i = 0; i < rainDrops.length; i++) {
      const d = rainDrops[i];
      d.y -= d.fall * dt;
      if (d.y < 0) d.y += RAIN_CFG.height;
      rainDummy.position.set(fx + d.x, d.y, fz + d.z);
      rainDummy.rotation.set(currentRainSlant, yaw, 0);
      rainDummy.updateMatrix();
      rainMesh.setMatrixAt(i, rainDummy.matrix);
    }
    rainMesh.instanceMatrix.needsUpdate = true;
  }
  updateRainMeshes(0, 0, 0, 0, 0);

  /* Grafik-FX Pfeiler 4+7 als Meshes: je EIN InstancedMesh (12/12/14),
     alle dynamische Effekte (nicht im statischen Budget), 0 PointLights.
     Unsichtbar = 0 GPU-Last: Tick zeigt sie nur bei Bedarf. */
  const bulliParticleState = createBulliParticles();
  const bulliParticleMesh = new THREE.InstancedMesh(
    new THREE.SphereGeometry(1, 8, 6),
    new THREE.MeshBasicMaterial({ color: 0xe9e5da, transparent: true, opacity: 0.32, depthWrite: false }),
    BULLI_PARTICLE_CFG.count
  );
  bulliParticleMesh.name = 'hesepe-bulli-particles';
  bulliParticleMesh.frustumCulled = false;
  bulliParticleMesh.castShadow = false;
  bulliParticleMesh.receiveShadow = false;
  bulliParticleMesh.visible = false;
  group.add(bulliParticleMesh);
  const bulliFxDummy = new THREE.Object3D();
  const bulliFxCol = new THREE.Color();
  function syncBulliParticleMeshes() {
    for (let i = 0; i < bulliParticleState.slots.length; i++) {
      const s = bulliParticleState.slots[i];
      if (s.active) {
        bulliFxDummy.position.set(s.x, s.y, s.z);
        bulliFxDummy.scale.setScalar(Math.max(0.01, s.size));
        bulliFxDummy.rotation.set(0, 0, 0);
        bulliParticleMesh.setColorAt(i, bulliFxCol.setHex(s.kind === 'dust' ? 0xcbb894 : 0xe9e5da));
      } else {
        bulliFxDummy.position.set(0, -10, 0);
        bulliFxDummy.scale.setScalar(0.0001);
        bulliFxDummy.rotation.set(0, 0, 0);
      }
      bulliFxDummy.updateMatrix();
      bulliParticleMesh.setMatrixAt(i, bulliFxDummy.matrix);
    }
    bulliParticleMesh.instanceMatrix.needsUpdate = true;
    if (bulliParticleMesh.instanceColor) bulliParticleMesh.instanceColor.needsUpdate = true;
  }
  syncBulliParticleMeshes();

  const fireflyState = createFireflies();
  const fireflyMat = new THREE.MeshStandardMaterial({
    color: 0x8a6a2a, emissive: 0xffc65c, emissiveIntensity: 2.4, roughness: 0.4, metalness: 0
  });
  const fireflyMesh = new THREE.InstancedMesh(
    new THREE.SphereGeometry(0.07, 8, 6), fireflyMat, FIREFLY_CFG.count
  );
  fireflyMesh.name = 'hesepe-fireflies';
  fireflyMesh.frustumCulled = false;
  fireflyMesh.castShadow = false;
  fireflyMesh.receiveShadow = false;
  fireflyMesh.visible = false;
  group.add(fireflyMesh);
  function syncFireflyMeshes() {
    for (let i = 0; i < fireflyState.positions.length; i++) {
      const p = fireflyState.positions[i];
      const pulse = 1 + Math.sin(fireflyState.time * 3 + i * 1.7) * 0.25;
      setInst(fireflyMesh, i, p.x, p.y, p.z, 0, pulse, pulse, pulse);
    }
    fireflyMesh.instanceMatrix.needsUpdate = true;
  }
  syncFireflyMeshes();

  const rainPuddleState = createRainPuddles();
  const puddleGeo = new THREE.CircleGeometry(1, 20);
  puddleGeo.rotateX(-Math.PI / 2);
  const rainPuddleMesh = new THREE.InstancedMesh(
    puddleGeo,
    new THREE.MeshStandardMaterial({ color: 0x9fc4d8, roughness: 0.12, metalness: 0.6, transparent: true, opacity: 0.7 }),
    RAIN_PUDDLE_CFG.count
  );
  rainPuddleMesh.name = 'hesepe-rain-puddles';
  rainPuddleMesh.frustumCulled = false;
  rainPuddleMesh.castShadow = false;
  rainPuddleMesh.receiveShadow = true;
  rainPuddleMesh.visible = false;
  group.add(rainPuddleMesh);
  function syncRainPuddleMeshes() {
    const scale = Math.max(0.0001, rainPuddleState.wetness);
    rainPuddleState.spots.forEach((spot, i) => {
      setInst(rainPuddleMesh, i, spot.x, rainPuddleYAt(spot.x, spot.z), spot.z, spot.ry, spot.sx * scale, 1, spot.sz * scale);
    });
    rainPuddleMesh.instanceMatrix.needsUpdate = true;
  }
  syncRainPuddleMeshes();

  /* Pass: 2 Windraeder auf den Suedwest-Feldern, B68-Schilderbruecke
     noerdlich der Anschlussstelle und warmgoldene Abendfenster an
     Kirche, Bahnhof und Sonderpostenmarkt. Ultrakompakt: Tuerme,
     Gondeln, Pads, Flugwarnlichter und Fenster je EIN InstancedMesh,
     Rotoren nur 2 Gruppen mit je 3 Blaettern. Null neue Lichter:
     Flugwarnlicht und Fenster leuchten nur ueber emissiveIntensity. */
  let currentWindowGlow = 0;
  let currentWindLightIntensity = 0;
  const eveningWindowMat = new THREE.MeshStandardMaterial({
    color: 0x6b5322, emissive: 0xffb84d, emissiveIntensity: 0, roughness: 0.4, metalness: 0.05
  });
  const windowXforms = eveningWindowTransforms();
  const eveningWindowMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(1, 1, 1), eveningWindowMat, Math.max(1, windowXforms.length)
  );
  eveningWindowMesh.name = 'hesepe-evening-windows';
  eveningWindowMesh.castShadow = false;
  windowXforms.forEach((w, i) => setInst(eveningWindowMesh, i, w.x, w.y, w.z, 0, w.sx, w.sy, w.sz));
  eveningWindowMesh.instanceMatrix.needsUpdate = true;
  group.add(eveningWindowMesh);

  const gantryCfg = HESEPE_GANTRY;
  const gantryGroup = new THREE.Group();
  gantryGroup.name = 'hesepe-b68-gantry';
  gantryGroup.position.set(gantryCfg.x, 0, gantryCfg.z);
  group.add(gantryGroup);
  for (const sx of [-1, 1]) {
    boxMesh(gantryGroup, 0.6, gantryCfg.legH, 0.6, HM.guard, sx * gantryCfg.legOffset, gantryCfg.legH / 2, 0);
    addObstacle(gantryCfg.x + sx * gantryCfg.legOffset, gantryCfg.z, 1.4);
    addBulliBlocker(gantryCfg.x + sx * gantryCfg.legOffset, gantryCfg.z, 1.8);
  }
  boxMesh(gantryGroup, gantryCfg.span + 0.6, 0.55, 0.7, HM.guard, 0, gantryCfg.beamY, 0);
  const gantryBoard = gantryPanel();
  gantryBoard.name = 'hesepe-b68-gantry-panel';
  gantryBoard.position.set(0, gantryCfg.panelY, 0.38);
  gantryGroup.add(gantryBoard);

  const WC = WIND_TURBINE_CFG;
  const windState = createWindTurbineState();
  const windTowerMesh = new THREE.InstancedMesh(
    new THREE.CylinderGeometry(WC.towerTopR, WC.towerBaseR, WC.towerH, 10), HM.white, Math.max(1, windState.length)
  );
  windTowerMesh.name = 'hesepe-wind-towers';
  const windNacelleMesh = new THREE.InstancedMesh(
    new THREE.BoxGeometry(WC.nacelleW, WC.nacelleH, WC.nacelleLen), HM.white, Math.max(1, windState.length)
  );
  windNacelleMesh.name = 'hesepe-wind-nacelles';
  const windPadMesh = new THREE.InstancedMesh(
    new THREE.CylinderGeometry(4.2, 4.6, 0.35, 12), HM.concrete, Math.max(1, windState.length)
  );
  windPadMesh.name = 'hesepe-wind-pads';
  const windLightMat = new THREE.MeshStandardMaterial({
    color: WIND_LIGHT_OFF_COLOR, emissive: WIND_LIGHT_ON_COLOR, emissiveIntensity: 0, roughness: 0.4, metalness: 0.05
  });
  const windLightMesh = new THREE.InstancedMesh(
    new THREE.SphereGeometry(0.5, 10, 8), windLightMat, Math.max(1, windState.length)
  );
  windLightMesh.name = 'hesepe-wind-lights';
  windLightMesh.castShadow = false;
  const bladeGeo = new THREE.BoxGeometry(1.05, WC.rotorRadius - WC.bladeRoot, 0.22);
  bladeGeo.translate(0, WC.bladeRoot + (WC.rotorRadius - WC.bladeRoot) / 2, 0);
  const hubGeo = new THREE.SphereGeometry(0.85, 10, 8);
  const windRotors = [];
  windState.forEach((t, i) => {
    const dirX = Math.sin(t.yaw); const dirZ = Math.cos(t.yaw);
    setInst(windTowerMesh, i, t.x, WC.towerH / 2, t.z, 0);
    setInst(windNacelleMesh, i, t.x + dirX * 0.4, WC.hubH, t.z + dirZ * 0.4, t.yaw);
    setInst(windPadMesh, i, t.x, 0.18, t.z, 0);
    setInst(windLightMesh, i, t.x - dirX * 1.7, WC.hubH + 1.55, t.z - dirZ * 1.7, 0);
    const tg = new THREE.Group();
    tg.name = 'hesepe-wind-turbine-' + t.id;
    tg.position.set(t.x, 0, t.z);
    tg.rotation.y = t.yaw;
    group.add(tg);
    const rotor = new THREE.Group();
    rotor.name = 'hesepe-wind-rotor-' + t.id;
    rotor.position.set(0, WC.hubH, 3.7);
    rotor.rotation.z = t.angle;
    tg.add(rotor);
    const hub = new THREE.Mesh(hubGeo, HM.guard);
    hub.scale.set(1, 1, 1.7);
    rotor.add(hub);
    for (let b = 0; b < 3; b++) {
      const blade = new THREE.Mesh(bladeGeo, HM.white);
      blade.rotation.z = b * Math.PI * 2 / 3;
      rotor.add(blade);
    }
    windRotors.push(rotor);
    addObstacle(t.x, t.z, 3.2);
    addBulliBlocker(t.x, t.z, 3.6);
  });
  windTowerMesh.instanceMatrix.needsUpdate = true;
  windNacelleMesh.instanceMatrix.needsUpdate = true;
  windPadMesh.instanceMatrix.needsUpdate = true;
  windLightMesh.instanceMatrix.needsUpdate = true;
  group.add(windTowerMesh);
  group.add(windNacelleMesh);
  group.add(windPadMesh);
  group.add(windLightMesh);
  function syncWind(dt, hour, elapsed) {
    stepWindTurbines(windState, dt);
    windRotors.forEach((r, i) => { r.rotation.z = windState[i].angle; });
    currentWindLightIntensity = windLightIntensityAt(hour, elapsed);
    windLightMat.emissiveIntensity = currentWindLightIntensity;
  }
  syncWind(0, undefined, 0);

  // Bezirks-Banner und Weltkarte (DOM nur im Browser).
  const doc = typeof document !== 'undefined' ? document : null;
  let lastZoneId = null;
  let bannerT = 0;
  let lastDusk = null;
  let lastCrossKey = '';
  let mapOpen = false;
  let mapTimer = 0;
  /* GPS-Wegpunkt der Weltkarte: Klick setzt den gruenen Marker,
     zweiter Klick auf den Marker oder Rechtsklick loescht ihn.
     Entfernung und Richtung stehen im HUD (#gpsHud). */
  let gpsMarker = null;
  let gpsHudEl = null;
  let gpsCanvasBound = false;
  let lastGpsText = '';
  /* Auftrags-Zielring: genau EIN wiederverwendetes Mesh fuer alle
     Abhol-/Abgabepunkte, nur Position und Puls veraendern sich. */
  const contractState = createContractState();
  const contractRing = new THREE.Mesh(
    new THREE.TorusGeometry(3.2, 0.22, 10, 48),
    new THREE.MeshBasicMaterial({ color: 0xffc21c, transparent: true, opacity: 0.95 })
  );
  contractRing.name = 'contract-target-ring';
  contractRing.rotation.x = Math.PI / 2;
  contractRing.visible = false;
  contractRing.castShadow = false;
  contractRing.receiveShadow = false;
  group.add(contractRing);
  function syncContractRing(elapsed, step) {
    const target = contractTargetFor(contractState);
    if (!target) { contractRing.visible = false; return null; }
    contractRing.visible = true;
    contractRing.position.set(target.x, groundHeightAt(target.x, target.z) + 0.35, target.z);
    const pulse = 1 + Math.sin((Number(elapsed) || 0) * 4) * 0.12;
    contractRing.scale.set(pulse, pulse, 1);
    contractRing.rotation.z += Math.max(0, Number(step) || 0) * 1.5;
    return target;
  }
  function syncContractGps() {
    const target = contractTargetFor(contractState);
    if (target) setGpsMarker(target.x, target.z);
    else clearGpsMarker();
    return target;
  }
  const contractsApi = {
    start: () => {
      const a = startContract(contractState);
      if (a) syncContractGps();
      return contractSnapshot(contractState);
    },
    tick: (dt, fx, fz) => {
      const ev = tickContract(contractState, dt, fx, fz);
      if (ev.type === 'picked' || ev.type === 'done' || ev.type === 'timeout') syncContractGps();
      return ev;
    },
    snapshot: () => contractSnapshot(contractState),
    target: () => contractTargetFor(contractState),
    clear: () => {
      contractState.active = null;
      contractState.streak = 0;
      syncContractGps();
      return contractSnapshot(contractState);
    }
  };
  function ensureGpsHud() {
    if (!doc) return null;
    if (gpsHudEl) return gpsHudEl;
    let el = doc.getElementById('gpsHud');
    if (!el) {
      el = doc.createElement('div');
      el.id = 'gpsHud';
      el.hidden = true;
      el.setAttribute('role', 'status');
      if (doc.body) doc.body.appendChild(el);
    }
    gpsHudEl = el;
    const legend = doc.querySelector ? doc.querySelector('.wm-legend') : null;
    if (legend && !(doc.querySelector && doc.querySelector('.lg-gps'))) {
      const sp = doc.createElement('span');
      sp.className = 'lg-gps';
      sp.textContent = '● GPS-Ziel';
      legend.appendChild(sp);
    }
    return el;
  }
  function updateGpsHud() {
    if (!doc) return;
    const el = ensureGpsHud();
    if (!el) return;
    if (!gpsMarker) {
      el.hidden = true;
      lastGpsText = '';
      return;
    }
    const info = gpsInfoFor(gpsMarker, lastCtx.focusX || 0, lastCtx.focusZ || 0);
    if (!info) { el.hidden = true; return; }
    el.hidden = false;
    if (info.text !== lastGpsText) {
      lastGpsText = info.text;
      el.textContent = info.text;
    }
  }
  function setGpsMarker(x, z) {
    const clamp = (v) => Math.max(-700, Math.min(700, Number(v) || 0));
    const round1 = (v) => Math.round(v * 10) / 10;
    gpsMarker = { x: round1(clamp(x)), z: round1(clamp(z)) };
    updateGpsHud();
    if (mapOpen) drawMap(lastCtx);
    return gpsMarker;
  }
  function clearGpsMarker() {
    gpsMarker = null;
    lastGpsText = '';
    updateGpsHud();
    if (mapOpen) drawMap(lastCtx);
    return null;
  }
  function handleMapClick(px, py, w, h, button) {
    if (button === 2) {
      clearGpsMarker();
      return { cleared: true, marker: null };
    }
    const world = mapPixelToWorld(px, py, w, h);
    if (gpsMarker) {
      const mp = worldToMapPixel(gpsMarker.x, gpsMarker.z, w, h);
      if (Math.hypot(mp.x - Number(px), mp.y - Number(py)) <= 18) {
        clearGpsMarker();
        return { cleared: true, marker: null };
      }
    }
    setGpsMarker(world.x, world.z);
    return { cleared: false, marker: gpsMarker };
  }
  function bindGpsCanvas() {
    if (gpsCanvasBound || !doc) return;
    const cv = doc.getElementById('worldMapCanvas');
    if (!cv || !cv.addEventListener) return;
    gpsCanvasBound = true;
    cv.addEventListener('click', (e) => {
      const r = cv.getBoundingClientRect();
      const sx = r.width ? cv.width / r.width : 1;
      const sy = r.height ? cv.height / r.height : 1;
      handleMapClick((e.offsetX || 0) * sx, (e.offsetY || 0) * sy, cv.width, cv.height, e.button);
    });
    cv.addEventListener('contextmenu', (e) => {
      e.preventDefault();
      clearGpsMarker();
    });
  }
  bindGpsCanvas();
  function showBanner(label) {
    if (!doc) return;
    const banner = doc.getElementById('hesepeBanner');
    const name = doc.getElementById('hesepeBannerName');
    if (!banner || !name) return;
    name.textContent = label;
    banner.hidden = false;
    banner.classList.remove('show');
    void banner.offsetWidth;
    banner.classList.add('show');
    bannerT = 3.8;
  }
  function drawMap(ctx) {
    const fx = ctx.focusX; const fz = ctx.focusZ; const fyaw = ctx.focusYaw || 0;
    const cv = doc.getElementById('worldMapCanvas');
    if (!cv || !cv.getContext) return;
    const g = cv.getContext('2d');
    const Wpx = cv.width; const Hpx = cv.height;
    const mx = (x) => ((x + 700) / 1400) * Wpx;
    const mz = (z) => ((z + 700) / 1400) * Hpx;
    g.fillStyle = '#46523a';
    g.fillRect(0, 0, Wpx, Hpx);
    g.fillStyle = '#5d7a44';
    for (const f of fields) g.fillRect(mx(f.x - f.w / 2), mz(f.z - f.d / 2), (f.w / 1400) * Wpx, (f.d / 1400) * Hpx);
    g.strokeStyle = '#3d6b6e';
    g.lineWidth = 5;
    g.beginPath(); g.moveTo(mx(W.canalX), 0); g.lineTo(mx(W.canalX), Hpx); g.stroke();
    g.strokeStyle = '#8a8578';
    g.lineWidth = 1.6;
    g.beginPath(); g.moveTo(mx(W.railX), 0); g.lineTo(mx(W.railX), Hpx); g.stroke();
    const roadLine = (x0, z0, x1, z1, wpx, color) => {
      g.strokeStyle = color;
      g.lineWidth = wpx;
      g.beginPath(); g.moveTo(mx(x0), mz(z0)); g.lineTo(mx(x1), mz(z1)); g.stroke();
    };
    roadLine(W.b68X, -700, W.b68X, 700, 5, '#d8c26a');
    roadLine(-700, W.b218Z, 700, W.b218Z, 5, '#d8c26a');
    roadLine(-345, 32, 358, 32, 3, '#c9bd9a');
    roadLine(0, 32, 0, 9, 3, '#c9bd9a');
    for (const st of RESIDENTIAL_STREETS) {
      if (st.id.startsWith('reh')) roadLine(st.x0, st.z0, st.x1, st.z1, 2, '#a99f83');
    }
    for (const st of RESIDENTIAL_STREETS) {
      if (st.id.startsWith('ort-')) roadLine(st.x0, st.z0, st.x1, st.z1, 2.4, '#c9bd9a');
    }
    /* 2-Ohren-Anschlussstelle als Boegen an den Diagonal-Ecken. */
    g.strokeStyle = '#d8c26a';
    g.lineWidth = 3;
    for (const ear of HESEPE_EARS) {
      g.beginPath();
      g.arc(mx(ear.cx), mz(ear.cz), (13.25 / 1400) * Wpx, 0, Math.PI * 1.45);
      g.stroke();
      for (const lk of ear.links) roadLine(lk.x0, lk.z0, lk.x1, lk.z1, 2.4, '#d8c26a');
    }
    /* Ortskern-Hauser oestlich der B68 als helle Punkte. */
    g.fillStyle = 'rgba(243,233,207,0.95)';
    for (const h of houses) {
      if (h.x > W.b68X - 20) g.fillRect(mx(h.x) - 1, mz(h.z) - 1, 2.2, 2.2);
    }
    /* Waldguertel um den LAB-Campus als dunkelgruene Punkte. */
    g.fillStyle = 'rgba(46,84,40,0.9)';
    for (const t of trees) {
      if (t.x > W.campusRect.x0 - 70 && t.x < W.campusRect.x1 + 40
        && t.z > W.campusRect.z0 - 70 && t.z < W.campusRect.z1 + 28) {
        g.fillRect(mx(t.x) - 1, mz(t.z) - 1, 2, 2);
      }
    }
    /* Campus-Baracken als schraeg gestrichelte Bloecke. */
    g.fillStyle = '#d8d2bd';
    for (const b of CAMPUS_BARRACKS) {
      g.save();
      g.translate(mx(b.x), mz(b.z));
      g.rotate(-b.ry);
      g.fillRect(-(b.len / 1400) * Wpx / 2, -2, (b.len / 1400) * Wpx, 4);
      g.restore();
    }
    g.strokeStyle = '#f3e9cf';
    g.lineWidth = 2;
    g.strokeRect(mx(W.campusRect.x0), mz(W.campusRect.z0), mx(W.campusRect.x1) - mx(W.campusRect.x0), mz(W.campusRect.z1) - mz(W.campusRect.z0));
    g.fillStyle = 'rgba(200,59,42,0.35)';
    g.fillRect(mx(210), mz(-92), mx(335) - mx(210), mz(14) - mz(-92));
    g.fillStyle = '#f3e9cf';
    g.font = '800 13px "Red Hat Display", Arial, sans-serif';
    g.textAlign = 'center';
    const label = (t, x, z, dx = 0, dy = 0) => g.fillText(t, mx(x) + dx, mz(z) + dy);
    label('LAB', 0, 0, 0, -10);
    label('B68', W.b68X, -320);
    label('B218', -420, W.b218Z - 12);
    label('ANSCHLUSSSTELLE', W.b68X, W.b218Z, 0, 26);
    label('GEWERBE', 268, -60);
    label('HESEPE', 268, 78, 0, -12);
    label('IM REHHAGEN', -260, -78);
    label('BAHNHOF', W.railX, W.stationZ, 34, -8);
    label('KIRCHE', W.churchX, W.churchZ, 0, 20);
    /* Entdeckungs-Orte: entdeckte leuchten golden mit gruenem Ring,
       unentdeckte bleiben dezente Punkte (reine Canvas-Marker). */
    {
      const dm = normalizeDiscoveryMask(ctx.discoveryMask);
      HESEPE_DISCOVERY_SITES.forEach((site, idx) => {
        const sx = mx(site.x);
        const sz = mz(site.z);
        if (dm & (1 << idx)) {
          g.fillStyle = '#f2c21c';
          g.beginPath(); g.arc(sx, sz, 5, 0, Math.PI * 2); g.fill();
          g.strokeStyle = '#39d353';
          g.lineWidth = 2;
          g.beginPath(); g.arc(sx, sz, 8.5, 0, Math.PI * 2); g.stroke();
        } else {
          g.fillStyle = 'rgba(255,255,255,0.35)';
          g.beginPath(); g.arc(sx, sz, 3, 0, Math.PI * 2); g.fill();
        }
      });
      const prog = doc.getElementById('discoveryProgress');
      if (prog) prog.textContent = `Entdeckt: ${discoveryCountForMask(dm)}/8 Orte`;
    }
    // Bus, Zug, Bulli und Spieler.
    g.fillStyle = '#f2b705';
    g.fillRect(mx(busState.x) - 4, mz(busState.z) - 3, 8, 6);
    g.fillStyle = '#c23b2a';
    g.fillRect(mx(W.railX) - 2, mz(trainState.z - 21) - 1, 4, (42 / 1400) * Hpx);
    /* Binnenschiff als hellblaues Symbol auf dem Stichkanal, Traktor gruen. */
    g.save();
    g.translate(mx(bargeState.x), mz(bargeState.z));
    g.rotate(bargeState.yaw);
    g.fillStyle = '#7fd4ff';
    g.fillRect(-2, -7, 4, 14);
    g.strokeStyle = '#ffffff';
    g.lineWidth = 1;
    g.strokeRect(-2, -7, 4, 14);
    g.restore();
    g.fillStyle = '#3ddc68';
    g.fillRect(mx(tractorState.x) - 3, mz(tractorState.z) - 3, 6, 6);
    if (ctx.bulliX !== undefined) {
      g.fillStyle = '#ff8c42';
      g.beginPath(); g.arc(mx(ctx.bulliX), mz(ctx.bulliZ), 4, 0, Math.PI * 2); g.fill();
    }
    g.save();
    g.translate(mx(fx), mz(fz));
    g.rotate(Math.atan2(Math.cos(fyaw), Math.sin(fyaw)));
    g.fillStyle = '#ffffff';
    g.beginPath();
    g.moveTo(0, -8); g.lineTo(5, 6); g.lineTo(-5, 6); g.closePath();
    g.fill();
    g.restore();
    /* GPS-Wegpunkt: gruener Pin, gestrichelte Linie vom Spieler und
       Entfernungs-/Richtungs-Text direkt auf der Karte. */
    if (gpsMarker) {
      const gx = mx(gpsMarker.x);
      const gz = mz(gpsMarker.z);
      g.save();
      g.setLineDash([6, 5]);
      g.strokeStyle = '#39d353';
      g.lineWidth = 2;
      g.beginPath();
      g.moveTo(mx(fx), mz(fz));
      g.lineTo(gx, gz);
      g.stroke();
      g.setLineDash([]);
      g.fillStyle = '#39d353';
      g.beginPath(); g.arc(gx, gz, 7, 0, Math.PI * 2); g.fill();
      g.strokeStyle = '#ffffff';
      g.lineWidth = 2;
      g.beginPath(); g.arc(gx, gz, 7, 0, Math.PI * 2); g.stroke();
      g.fillStyle = '#ffffff';
      g.beginPath(); g.arc(gx, gz, 2.5, 0, Math.PI * 2); g.fill();
      const gInfo = gpsInfoFor(gpsMarker, fx, fz);
      if (gInfo) {
        g.fillStyle = '#39d353';
        g.font = '800 12px "Red Hat Display", Arial, sans-serif';
        g.textAlign = 'center';
        g.fillText(gInfo.text, gx, gz - 12);
      }
      g.restore();
    }
    g.strokeStyle = '#ffffff';
    g.lineWidth = 1.4;
    g.strokeRect(mx(-700) + 4, mz(-700) + 4, Wpx - 8, Hpx - 8);
    g.fillStyle = '#f3e9cf';
    g.font = '700 12px "Red Hat Text", Arial, sans-serif';
    g.textAlign = 'left';
    g.fillText('1 km ⇒', 14, Hpx - 14);
    g.fillText('N ↑', Wpx - 44, 22);
  }
  function toggleMap(force) {
    if (!doc) return false;
    const panel = doc.getElementById('worldMapPanel');
    if (!panel) return false;
    mapOpen = force !== undefined ? !!force : !mapOpen;
    panel.hidden = !mapOpen;
    if (mapOpen) drawMap(lastCtx);
    return mapOpen;
  }
  let lastCtx = { focusX: 0, focusZ: 0, focusYaw: 0 };
  function tick(dt, ctx = {}) {
    const step = Math.max(0, Math.min(0.1, Number(dt) || 0));
    lastCtx = ctx;
    const elapsed = Number(ctx.elapsed) || 0;
    const dusk = (Number(ctx.dayElev) === undefined ? 1 : Number(ctx.dayElev)) < 0.18;
    if (dusk !== lastDusk) {
      lastDusk = dusk;
      hwLampMat.color.setHex(dusk ? 0xfff3b8 : 0xd8d4c2);
    }
    /* Laternen-Gluehen ab 17:30 Uhr nur ueber emissiveIntensity. */
    currentLanternGlow = lanternGlowAt(ctx.hour, ctx.dayElev);
    lanternHeadMat.emissiveIntensity = currentLanternGlow * 2.4;
    lanternHeadMat.color.setHex(currentLanternGlow > 0.02 ? 0xffdf8a : 0xbfb89a);
    /* Warmgoldene Abendfenster: gleiche Rampe ab 17:30 Uhr. */
    currentWindowGlow = eveningWindowGlowAt(ctx.hour, ctx.dayElev);
    eveningWindowMat.emissiveIntensity = currentWindowGlow * 1.9;
    const blockers = [];
    if (ctx.bulliX !== undefined) blockers.push({ x: ctx.bulliX, z: ctx.bulliZ });
    if (ctx.focusX !== undefined && !ctx.driving) blockers.push({ x: ctx.focusX, z: ctx.focusZ });
    for (const c of hwCars) highwayCarStep(c, step, blockers);
    updateHighwayMeshes();
    busStep(busState, step);
    busGroup.position.set(busState.x, 0, busState.z);
    busGroup.rotation.y = busState.yaw;
    trainStep(trainState, step);
    trainGroup.position.set(TRAIN_CFG.x, 0.35, trainState.z);
    stepTrafficNightLights(ctx.hour, ctx.interior, currentTrafficVehicles());
    const dayUp = !ctx.interior && Number(ctx.dayElev || 1) > 0.18;
    birdMesh.visible = dayUp;
    if (dayUp) updateBirdMeshes(elapsed);
    /* Lebendige laendliche Welt: Schiff, Traktor und Stoerche ruhen im
       Innenraum (kein GPU-Aufwand drinnen), draussen dt-basiert. */
    if (!ctx.interior) syncRuralWorld(step, ctx.hour);
    /* Fahnen wiegen nur draussen; Leuchtreklamen folgen der Stunde. */
    if (!ctx.interior) {
      stepWavingFlags(flagState, step, ctx.interior);
      syncFlagMeshes();
    }
    updateShopNeonBars(shopNeonBars, ctx.hour);
    /* H-Schilder der Bushaltestellen: tags 0,25, abends/nachts 2,2. */
    updateBusShelterSigns(busShelters, ctx.hour);
    /* Leitpfosten-Reflektoren: tags 0,2, abends/nachts 2,0. */
    updateRoadsideReflectors(roadsideSafety, ctx.hour);
    /* Windmuehle: Fluegel drehen sanft, Fenster folgt der Stunde. */
    updateWindmillMillP25(windmillMillP25, step, ctx.hour);
    /* Kleingarten-Lauben: Fenster tags 0,2, abends/nachts 1,9. */
    updateKleingaertenP26(kleingaertenP26, ctx.hour);
    /* Gewerbe-Hub: LED-Preistafel tags 0,4 / abends 2,4, Geldautomat 0,3 / 2,0. */
    updateCommercialHubP27(commercialHubP27, ctx.hour);
    /* Hochfassaden: Oberlichter/Gauben tags 0,25, abends/nachts 1,9;
       Hausnummern-Leuchten tags 0,2, nachts 2,1. */
    updateUpperFacadesP31(upperFacadesP31, ctx.hour);
    /* Hallen-Notleuchten: tags 0,35, abends/nachts 1,60, drinnen 1,10. */
    updateHallArchP32(hallArchP32, ctx.hour, ctx.interior);
    /* Dorf-Handwerk P33: Schild 0,35/2,2, Hofladen-Lampe 0,25/2,0, Kandelaber 0,3/2,4. */
    updateVillageCraftsP33(villageCraftsP33, ctx.hour);
    /* Heim-Ausbaustufen exakt nach Maske schalten (main.js gibt
       ctx.expansionsMask aus S.facilities mit; Fallback ctx.facilities). */
    currentExpansionMask = expansionMaskFromState(
      ctx.expansionsMask !== undefined ? ctx.expansionsMask : ctx.facilities);
    syncHeimExpansions3D(heimExpansions, currentExpansionMask);
    /* Dorfbrunnen-Wasser schimmert (Bob + Puls, nachts heller). */
    updateVillageCharm(villageCharm, elapsed, ctx.hour);
    /* Schaufenster Strassenleben: tags 0,25, abends/nachts 1,9. */
    updateStreetlifeP19(streetlifeP19, ctx.hour);
    /* Biergarten-Lichterketten: tags 0,2, abends/nachts 2,2. */
    updateCanalBiergartenP22(canalBiergartenP22, ctx.hour);
    /* Flutlichter Tag/Nacht und Blaulicht-Puls folgt der Stunde. */
    updateSportFeuerwehrP23(sportFeuerwehrP23, ctx.hour, elapsed);
    /* Pfoertnerhaus-Fenster & Leuchtpylon: tags 0,25/0,35, abends/nachts 2,0/2,2. */
    updateCampusGateP29(campusGateP29, ctx.hour);
    /* Schleusen-Kanzel und Kanal-Laternen folgen der Stunde. */
    updateCanalLockP30(canalLockP30, ctx.hour);
    /* Bahnhof Hesepe: Schild, Tafel, Uhr, Masten und Automatendisplay folgen der Stunde. */
    updateBahnhofP34(bahnhofP34, ctx.hour);
    /* Schilderbruecken-Streifen/Tafeln, Pylon-Vitrinen und Teichwasser folgen Stunde + Zeit. */
    updateGantryPondP35(gantryPondP35, ctx.hour, elapsed);
    /* Dorfkern: Apothekenkreuz, Notdienst-Kaestchen und Infokiosk-
       Vitrine folgen der Stunde (Kreuz 0,35/2,4, Kaestchen 0,25/2,0,
       Vitrine 0,25/1,9). */
    updateVillageCoreP36(villageCoreP36, ctx.hour);
    /* Schulhof-Anzeigetafel folgt der Stunde, Banner weht ueber elapsed. */
    updateSchoolyardP38(schoolyardP38, ctx.hour, elapsed);
    /* Trafoturm-Lampe, Carport-Balken und Regiomat-Fenster folgen der
       Stunde; die Zebrastreifen-Warnleuchten pulsieren ueber elapsed. */
    updateTrafoturmP44(trafoturmP44, ctx.hour, elapsed);
    /* Maibaum-Kranzlicht, Festgirlanden, Wanderkarte und Baender-Wiegen folgen Stunde + Zeit. */
    updateMaibaumP43(maibaumP43, ctx.hour, elapsed);
    /* Funkmast-Schilder folgen der Stunde, Flugsicherungslicht blinkt ueber elapsed. */
    updateRadioMastP45(radioMastP45, ctx.hour, elapsed);
    /* Buecherzellen-Glas/-Innenlicht und Fahrplan-Kaesten folgen der Stunde. */
    updateBuecherzelleP46(buecherzelleP46, ctx.hour);
    /* Dorfladen-Ausleger, Pumpen-Laternchen und Campus-Stelen folgen der Stunde. */
    updateTradeTotemsP47(tradeTotemsP47, ctx.hour);
    storkMesh.visible = dayUp;
    /* Wolken driften immer (auch drinnen unsichtbar durchs Dach) und
       tragen die Tagesfarbe; Bahnuebergang blinkt mit dem RB18. */
    cloudMesh.visible = ctx.cloudsOn !== false;
    if (cloudMesh.visible) updateCloudMeshes(step, ctx.dayElev === undefined ? 1 : ctx.dayElev, ctx.hour);
    /* Windraeder drehen immer; Flugwarnlicht nur abends/nachts. */
    syncWind(step, ctx.hour, elapsed);
    const crossState = crossingLampColorsAt(trainState.z, trainState.mode, elapsed);
    const crossKey = `${crossState.active ? 1 : 0}:${crossState.phase}`;
    if (crossKey !== lastCrossKey) {
      lastCrossKey = crossKey;
      const lampCols = [crossState.lampA, crossState.lampB, crossState.lampA, crossState.lampB];
      lampCols.forEach((hex, i) => crossingLampMesh.setColorAt(i, col3.setHex(hex)));
      if (crossingLampMesh.instanceColor) crossingLampMesh.instanceColor.needsUpdate = true;
    }
    /* Schrankenarme folgen der RB18-Distanz, Turmzeiger der Stunde. */
    updateCrossingBarriersAndClock(crossingClock, step, { trainZ: trainState.z, hour: ctx.hour });
    if (!gpsCanvasBound) bindGpsCanvas();
    updateGpsHud();
    syncContractRing(elapsed, step);
    /* Himmel wandert mit dem Fokus mit (Sonne/Mond/Sterne haengen an der
       Kuppel): auch 600 m weit die B68 entlang bleibt alles am Himmel. */
    if (ctx.skyDome && !ctx.interior && ctx.focusX !== undefined) {
      ctx.skyDome.position.set(ctx.focusX, groundHeightAt(ctx.focusX, ctx.focusZ), ctx.focusZ);
    }
    const fx = ctx.focusX === undefined ? 0 : ctx.focusX;
    const fz = ctx.focusZ === undefined ? 0 : ctx.focusZ;
    /* Regen-Finish + Wetterleuchten: Regen nur draussen (ctx.raining
       von main.js, ctx.interior haelt alles still). Das Leuchten laeuft
       ueber die Wolken-Emissiv (+ Himmel in main.js) und ein weiches
       Donnergrollen, nur wenn ctx.soundOn und ctx.audioCtx vorliegen. */
    const rainingNow = rainVisibleFor(ctx.raining, ctx.interior) && ctx.rainFxOn !== false;
    rainMesh.visible = rainingNow;
    if (rainingNow) {
      updateRainMeshes(step, fx, fz, ctx.focusYaw, ctx.bulliSpeed);
    }
    const lt = lightningStep(lightningState, step, rainingNow);
    cloudMat.emissive.setHex(0xdfeaff);
    cloudMat.emissiveIntensity = lt.glow * 0.6;
    if (lt.fired && ctx.soundOn && ctx.audioCtx) {
      try { playHesepeThunder(ctx.audioCtx, ctx.sfxVol === undefined ? 1 : ctx.sfxVol, lightningState); }
      catch { /* Donner ist optional */ }
    }
    /* Grafik-FX Pfeiler 4+7: Bulli-Partikel, Gluehwuermchen und
       Regen-Pfuetzen laufen rein ueber ctx (drivingBulli/driving,
       bulliX/Z, bulliYaw/focusYaw, bulliSpeed, hour, raining,
       rainFxOn, interior) und bleiben unsichtbar bei 0 GPU-Last. */
    const drivingBulliNow = ctx.drivingBulli !== undefined ? !!ctx.drivingBulli : !!ctx.driving;
    const bulliYawNow = ctx.bulliYaw !== undefined ? (Number(ctx.bulliYaw) || 0) : (Number(ctx.focusYaw) || 0);
    const bpNow = stepBulliParticles(bulliParticleState, step, {
      drivingBulli: drivingBulliNow, interior: !!ctx.interior,
      bulliX: ctx.bulliX, bulliZ: ctx.bulliZ, bulliYaw: bulliYawNow, bulliSpeed: ctx.bulliSpeed
    });
    bulliParticleMesh.visible = bpNow.visible;
    if (bpNow.visible) syncBulliParticleMeshes();
    const ffNow = stepFireflies(fireflyState, step, {
      hour: ctx.hour, interior: !!ctx.interior, focusX: fx, focusZ: fz
    });
    fireflyMesh.visible = ffNow.visible;
    if (ffNow.visible) syncFireflyMeshes();
    const rpNow = stepRainPuddles(rainPuddleState, step, {
      raining: ctx.raining, rainFxOn: ctx.rainFxOn, interior: !!ctx.interior
    });
    rainPuddleMesh.visible = rpNow.visible;
    if (rpNow.visible) syncRainPuddleMeshes();
    /* Grafik-FX Pfeiler 5 & 8: Stichkanal-Wasserglanz driftet immer
       draussen (Farbe Tag/Nacht ueber ctx.hour), Nachthimmel nur
       nachts, draussen und ohne Regen (ctx.raining); drinnen/beides
       unsichtbar bei 0 GPU-Last. */
    stepCanalWaterShimmer(canalWaterShimmer, step, {
      hour: ctx.hour, interior: !!ctx.interior
    });
    stepNightStarfield(nightStarfield, step, {
      hour: ctx.hour, interior: !!ctx.interior, raining: ctx.raining,
      elapsed, focusX: fx, focusZ: fz
    });
    const zone = zoneAt(fx, fz);
    if (bannerT > 0) {
      bannerT -= step;
      if (bannerT <= 0 && doc) {
        const banner = doc.getElementById('hesepeBanner');
        if (banner) { banner.hidden = true; banner.classList.remove('show'); }
      }
    }
    if (!ctx.interior && zone.id !== lastZoneId) {
      const first = lastZoneId === null;
      lastZoneId = zone.id;
      if (doc) {
        const cap = doc.getElementById('mapCaption');
        if (cap) cap.textContent = zone.label;
      }
      if (!first && elapsed > 1.2) showBanner(zone.label);
    }
    if (mapOpen) {
      mapTimer -= step;
      if (mapTimer <= 0) { mapTimer = 0.2; drawMap(ctx); }
    }
    return snapshot();
  }
  function snapshot() {
    return {
      zone: zoneAt(lastCtx.focusX || 0, lastCtx.focusZ || 0).label,
      houses: houses.length,
      trees: trees.length,
      fields: fields.length,
      cars: hwCars.map((c) => ({ road: c.road, ...highwayCarPos(c), kmh: Math.round(c.speed * 3.6) })),
      bus: { x: busState.x, z: busState.z, dwellAt: busState.dwellT > 0 ? busState.dwellAt : null, dwellLeft: Math.round(busState.dwellT * 10) / 10 },
      train: { z: Math.round(trainState.z), mode: trainState.mode, kmh: Math.round(trainState.speed * 3.6), dwellLeft: Math.round((trainState.dwellT || 0) * 10) / 10 },
      barge: {
        x: Math.round(bargeState.x * 10) / 10, z: Math.round(bargeState.z * 10) / 10,
        dir: bargeState.dir, kmh: Math.round(bargeState.speed * 3.6 * 10) / 10,
        lightOn: bargeState.lightOn, turns: bargeState.turns
      },
      tractor: {
        x: Math.round(tractorState.x * 10) / 10, z: Math.round(tractorState.z * 10) / 10,
        kmh: Math.round(FARM_TRACTOR_CFG.speed * 3.6), lightOn: tractorState.lightOn
      },
      storks: flockState.birds.map((b) => ({
        x: Math.round(b.x), y: Math.round(b.y * 10) / 10, z: Math.round(b.z),
        flap: Math.round(b.flap * 100) / 100
      })),
      clouds: cloudClusters.length,
      crossing: crossingLampColorsAt(trainState.z, trainState.mode, Number(lastCtx.elapsed) || 0),
      crossingBarriers: {
        barrierAngleRad: Math.round((Number(crossingClock.barrierAngle) || 0) * 1000) / 1000,
        barrierAngleDeg: Math.round((Number(crossingClock.barrierAngle) || 0) * 180 / Math.PI * 10) / 10,
        targetAngleRad: Math.round(crossingBarrierTargetAngle(trainState.z) * 1000) / 1000,
        distanceM: Math.round(crossingBarrierDistanceM(trainState.z) * 10) / 10,
        closeDistM: CROSSING_BARRIER_CFG.closeDistM,
        barriers: crossingClock.barriers.map((b) => ({ id: b.id, x: b.x, z: b.z, angleRad: Math.round(b.pivot.rotation.x * 1000) / 1000 }))
      },
      churchClock: {
        hourAngleRad: Math.round(clockHandAnglesForHour(lastCtx.hour).hourAngle * 1000) / 1000,
        minuteAngleRad: Math.round(clockHandAnglesForHour(lastCtx.hour).minuteAngle * 1000) / 1000,
        dialEmissiveIntensity: clockDialEmissiveAt(lastCtx.hour),
        faces: crossingClock.clocks.map((c) => c.id)
      },
      lanternGlow: Math.round(currentLanternGlow * 100) / 100,
      eveningGlow: Math.round(currentWindowGlow * 100) / 100,
      windLight: Math.round(currentWindLightIntensity * 100) / 100,
      wind: windState.map((t, i) => ({
        id: t.id, x: t.x, z: t.z,
        angle: Math.round(t.angle * 1000) / 1000,
        rotor: Math.round(windRotors[i].rotation.z * 1000) / 1000
      })),
      gantry: { x: gantryCfg.x, z: gantryCfg.z, clearanceM: gantryCfg.clearanceM },
      gps: gpsMarker
        ? { ...gpsMarker, ...gpsInfoFor(gpsMarker, lastCtx.focusX || 0, lastCtx.focusZ || 0) }
        : null,
      rain: {
        visible: rainMesh.visible, count: RAIN_CFG.count,
        slantRad: Math.round(currentRainSlant * 1000) / 1000,
        slantDeg: Math.round((currentRainSlant * 180 / Math.PI) * 10) / 10
      },
      lightning: {
        glow: Math.round(lightningState.glow * 100) / 100,
        nextIn: Math.round(lightningState.nextIn * 10) / 10,
        strikes: lightningState.strikes, thunders: lightningState.thunders
      },
      roadMarkings: roadMarkings.length,
      flags: flagState.poles.map((p) => ({
        id: p.id, x: p.x, z: p.z,
        segments: p.segments.map((s) => Math.round(s.rotY * 1000) / 1000)
      })),
      shopNeons: shopNeonBars.map((b) => ({ id: b.id, intensity: b.intensity })),
      heimExpansions: {
        mask: currentExpansionMask,
        visible: heimExpansions.children.filter((c) => c.visible).map((c) => c.userData.id)
      },
      bulliParticles: {
        visible: bulliParticleMesh.visible,
        active: bulliParticleState.slots.filter((s) => s.active).length,
        dust: bulliParticleState.slots.filter((s) => s.active && s.kind === 'dust').length
      },
      fireflies: { visible: fireflyMesh.visible, count: FIREFLY_CFG.count },
      rainPuddles: {
        visible: rainPuddleMesh.visible,
        wetness: Math.round((rainPuddleState.wetness || 0) * 100) / 100,
        count: RAIN_PUDDLE_CFG.count
      },
      trafficLights: {
        visible: trafficLights.frontMesh.visible && trafficLights.rearMesh.visible,
        active: trafficLights.frontMesh.visible && trafficLights.rearMesh.visible,
        vehicles: hwCars.length + 2, cars: hwCars.length, bus: 1, train: 1,
        frontCount: hwCars.length + 2, rearCount: hwCars.length + 2
      },
      canalShimmer: {
        visible: canalWaterShimmer.mesh.visible,
        count: CANAL_WATER_SHIMMER_CFG.count,
        color: canalWaterShimmer.state.color,
        night: canalWaterShimmer.state.night,
        waterY: CANAL_WATER_SHIMMER_CFG.waterY,
        strips: canalWaterShimmer.state.slots.map((s) => ({
          x: Math.round(s.x * 10) / 10, z: Math.round(s.z * 10) / 10
        }))
      },
      nightSky: {
        visible: nightStarfield.starMesh.visible,
        stars: NIGHT_STARFIELD_CFG.count,
        haloVisible: nightStarfield.haloMesh.visible,
        halo: {
          x: Math.round(nightStarfield.state.halo.x * 10) / 10,
          y: Math.round(nightStarfield.state.halo.y * 10) / 10,
          z: Math.round(nightStarfield.state.halo.z * 10) / 10
        }
      },
      contract: contractSnapshot(contractState),
      contractRing: contractRing.visible
        ? { x: contractRing.position.x, z: contractRing.position.z }
        : null,
      mapOpen
    };
  }
  let meshCount = 0;
  let instancedCount = 0;
  let instanceTotal = 0;
  const isDynamicEffect = (o) => {
    let n = o;
    while (n) {
      if (n === rainMesh || n === bargeGroup || n === tractorGroup || n === storkMesh || n === ruralTrackGroup || n === flagGroup || n === neonGroup) return true;
      if (n === bulliParticleMesh || n === fireflyMesh || n === rainPuddleMesh) return true;
      if (n === canalShimmerMesh || n === nightStarMesh || n === moonHaloMesh) return true;
      if (n.userData && n.userData.isDynamicEffect === true) return true;
      n = n.parent;
    }
    return false;
  };
  group.traverse((o) => {
    /* Dynamische Effekte (Regen, Binnenschiff, Traktor, Stoerche und
       Feldweg) sind kein statischer Welt-Bestand und bleiben im
       statischen Mesh-Budget unberuecksichtigt. */
    if (isDynamicEffect(o)) return;
    if (o.isMesh) meshCount++;
    if (o.isInstancedMesh) { instancedCount++; instanceTotal += o.count; }
  });
  const stats = { meshes: meshCount, instancedMeshes: instancedCount, instances: instanceTotal };
  if (opts.scene) opts.scene.add(group);
  return {
    group, tick, snapshot, toggleMap, stats,
    counts: {
      houses: houses.length, trees: trees.length, fields: fields.length, cars: hwCars.length,
      barracks: CAMPUS_BARRACKS.length, ears: HESEPE_EARS.length,
      clouds: cloudClusters.length, busStops: HESEPE_BUS_STOPS.length,
      fasttravelStops: HESEPE_FASTTRAVEL_STOPS.length, contractDefs: HESEPE_CONTRACTS.length,
      townSigns: HESEPE_TOWN_SIGNS.length, directionSigns: HESEPE_DIRECTION_SIGNS.length,
      lanterns: lanternPts.length, crossingLamps: 4,
      windTurbines: windState.length, gantry: 1, eveningWindows: windowXforms.length,
      rainStreaks: RAIN_CFG.count,
      roadMarkings: roadMarkings.length,
      flagPoles: flagState.poles.length,
      flagSegments: flagState.poles.reduce((n, p) => n + p.segments.length, 0),
      shopNeons: shopNeonBars.length,
      bulliParticles: BULLI_PARTICLE_CFG.count, fireflies: FIREFLY_CFG.count,
      rainPuddles: RAIN_PUDDLE_CFG.count,
      courtyardProps: courtyardProps.children.length,
      courtyardPlanters: COURTYARD_PROP_LAYOUT.planters.length,
      courtyardBenches: COURTYARD_PROP_LAYOUT.benches.length,
      courtyardBoards: COURTYARD_PROP_LAYOUT.infoBoards.length,
      courtyardRacks: COURTYARD_PROP_LAYOUT.bikeRacks.length,
      courtyardBollards: COURTYARD_PROP_LAYOUT.bollards.length,
      pastureFences: PASTURE_FENCE_SEGMENTS.length,
      wallHedges: WALL_HEDGE_SECTIONS.length,
      trafficLights: hwCars.length + 2,
      canalShimmerStrips: CANAL_WATER_SHIMMER_CFG.count,
      nightStars: NIGHT_STARFIELD_CFG.count,
      moonHalos: 1,
      busShelters: BUS_SHELTER_LAYOUT.length,
      busShelterSigns: BUS_SHELTER_LAYOUT.length,
      roadsideGuardrails: ROADSIDE_SAFETY_LAYOUT.guardrails.length,
      roadsidePosts: ROADSIDE_SAFETY_LAYOUT.posts.length,
      roadsideReflectors: ROADSIDE_SAFETY_LAYOUT.posts.length,
      roadsideSigns: ROADSIDE_SAFETY_LAYOUT.signs.length,
      heimExpansions: 4,
      heimExpansionWallboxLeds: 2,
      crossingBarriers: CROSSING_BARRIER_CFG.barriers.length,
      churchClockFaces: CHURCH_CLOCK_CFG.faces.length,
      villageCharmItems: villageCharm.children.length,
      villageSigns: VILLAGE_CHARM_LAYOUT.signs.length,
      villageFountain: 1,
      villageFlowerBoxes: VILLAGE_CHARM_LAYOUT.flowerBoxes.length,
      villagePostPoints: VILLAGE_CHARM_LAYOUT.postPoints.length,
      campusHeroItems: campusHeroPolish.children.length,
      heroParkingAreas: CAMPUS_HERO_POLISH_LAYOUT.parkings.length,
      heroParkingLines: campusHeroPolish.userData.parkingLineCount || 0,
      heroGlassContainers: CAMPUS_HERO_POLISH_LAYOUT.glassContainers.length,
      heroStreetSigns: CAMPUS_HERO_POLISH_LAYOUT.streetSigns.length,
      heroFirewoodStacks: CAMPUS_HERO_POLISH_LAYOUT.firewoodStacks.length,
      heroRoofVents: CAMPUS_HERO_POLISH_LAYOUT.roofVents.length,
      streetlifeCurbs: STREETLIFE_P19_LAYOUT.curbs.length,
      streetlifeSigns: STREETLIFE_P19_LAYOUT.signs.length,
      streetlifeShopfronts: STREETLIFE_P19_LAYOUT.shopfronts.length,
      streetlifeUtilityBoxes: STREETLIFE_P19_LAYOUT.utilityBoxes.length,
      streetlifePicnicGroups: STREETLIFE_P19_LAYOUT.picnicGroups.length,
      ruralBarns: RURAL_FARM_P20_LAYOUT.barns.length,
      ruralSilos: RURAL_FARM_P20_LAYOUT.silos.length,
      ruralStrawBales: RURAL_FARM_P20_LAYOUT.strawBales.length,
      ruralShelters: RURAL_FARM_P20_LAYOUT.shelters.length,
      canalJetty: 1,
      canalBollards: CANAL_BIERGARTEN_P22_LAYOUT.bollards.length,
      canalSignals: CANAL_BIERGARTEN_P22_LAYOUT.signals.length,
      biergartenGarnituren: CANAL_BIERGARTEN_P22_LAYOUT.garnituren.length,
      biergartenUmbrellas: CANAL_BIERGARTEN_P22_LAYOUT.umbrellas.length,
      biergartenLamps: CANAL_BIERGARTEN_P22_LAYOUT.lampPosts.length,
      canalRestPlaces: CANAL_BIERGARTEN_P22_LAYOUT.restPlaces.length,
      canalBiergartenP22: 1,
      sportFeuerwehrP23: sportFeuerwehrP23.children.length,
      sportGoals: SPORT_FEUERWEHR_P23_LAYOUT.goals.length,
      sportFloodlights: SPORT_FEUERWEHR_P23_LAYOUT.floodlights.length,
      sportBenches: SPORT_FEUERWEHR_P23_LAYOUT.benches.length,
      sportCornerFlags: SPORT_FEUERWEHR_P23_LAYOUT.cornerFlags.length,
      fireDoors: SPORT_FEUERWEHR_P23_LAYOUT.fireDoors.length,
      fireHoseTowers: 1,
      fireHydrants: 1,
      parkPlaygroundParts: Object.keys(PARK_KIOSKS_P24_LAYOUT.playground.elements).length,
      parkPavilions: 1,
      parkMemorials: 1,
      parkShrubs: PARK_KIOSKS_P24_LAYOUT.shrubs.length,
      parkLitfassColumns: PARK_KIOSKS_P24_LAYOUT.litfass.length,
      windmillMillP25: windmillMillP25.children.length,
      windmills: 1,
      sawmills: 1,
      waymarkers: WINDMILL_MILL_P25_LAYOUT.waymarkers.length,
      windmillBlades: WINDMILL_MILL_P25_CFG.rotor.bladeCount,
      kleingaertenHuts: KLEINGAERTEN_P26_LAYOUT.huts.length,
      kleingaertenGreenhouses: KLEINGAERTEN_P26_LAYOUT.greenhouses.length,
      kleingaertenBeds: KLEINGAERTEN_P26_LAYOUT.beds.length,
      kleingaertenAppleTrees: KLEINGAERTEN_P26_LAYOUT.appleTrees.length,
      kleingaertenBeehives: KLEINGAERTEN_P26_LAYOUT.beehives.length,
      kleingaertenLitHuts: KLEINGAERTEN_P26_LAYOUT.huts.filter((d) => d.lit).length,
      commercialHubP27: commercialHubP27.children.length,
      commercialPriceMasts: 1,
      commercialAirWater: 1,
      commercialTrolleys: COMMERCIAL_HUB_P27_CFG.trolleyCount,
      commercialBikeRacks: 1,
      commercialPallets: COMMERCIAL_HUB_P27_LAYOUT.baumarkt.pallets.length,
      commercialBistroTables: COMMERCIAL_HUB_P27_LAYOUT.bank.tables.length,
      commercialAtms: 1,
      upperFacadesP31: upperFacadesP31.children.length,
      upperClerestoryUnits: UPPER_FACADES_P31_LAYOUT.clerestory.length,
      upperCornices: UPPER_FACADES_P31_LAYOUT.tallBuildings.length,
      upperShutterLeaves: UPPER_FACADES_P31_LAYOUT.tallBuildings.reduce((n, b) => n + b.shutterXs.length * 2, 0),
      upperBalconies: UPPER_FACADES_P31_LAYOUT.balconies.length,
      upperDormers: UPPER_FACADES_P31_LAYOUT.dormers.length,
      upperDownpipes: UPPER_FACADES_P31_LAYOUT.downpipes.length,
      upperNumberLights: UPPER_FACADES_P31_LAYOUT.numberLights.length,
      hallArchP32: hallArchP32.children.length,
      hallPilasters: HALL_ARCH_P32_LAYOUT.pilasters.length,
      hallGallerySupports: HALL_ARCH_P32_LAYOUT.gallery.supports.length,
      hallDoorFrames: HALL_ARCH_P32_LAYOUT.doorFrames.length,
      hallLockers: HALL_ARCH_P32_LAYOUT.lockers.length,
      hallStorageRacks: 1,
      hallCounters: 1,
      villageCraftsP33: villageCraftsP33.children.length,
      villageBakeryPergolas: 1,
      villageBridges: 1,
      villageHofladenStands: 1,
      villageChurchSquares: 1,
      villageChurchSteps: 1,
      villageChurchBollards: VILLAGE_CRAFTS_P33_LAYOUT.churchSquare.bollards.length,
      villageChurchCandelabra: VILLAGE_CRAFTS_P33_LAYOUT.churchSquare.candelabra.length,
      soundwallPanels: SOUNDWALL_CHAPEL_P28_LAYOUT.panels.length,
      soundwallPosts: SOUNDWALL_CHAPEL_P28_LAYOUT.posts.length,
      bridgePiers: SOUNDWALL_CHAPEL_P28_LAYOUT.piers.length,
      bridgeAbutments: SOUNDWALL_CHAPEL_P28_LAYOUT.abutments.length,
      bridgeRails: SOUNDWALL_CHAPEL_P28_LAYOUT.rails.length,
      churchyardWalls: 1,
      cemeteryChapels: 1,
      memorialCrosses: 1,
      soundwallChapelP28: 1,
      campusGateP29: 1,
      gatehouses: 1,
      gatePylons: 1,
      bikeShelters: 1,
      bikeShelterPosts: CAMPUS_GATE_P29_LAYOUT.shelter.posts.length,
      bikeShelterRacks: CAMPUS_GATE_P29_LAYOUT.shelter.racks.length,
      gateSlabs: CAMPUS_GATE_P29_LAYOUT.slabs.length,
      canalLockP30: 1,
      lockControlHouses: 1,
      lockSignals: 1,
      depotHalls: 1,
      depotContainers: CANAL_LOCK_P30_LAYOUT.containers.length,
      depotBarriers: 1,
      canalLanternsP30: CANAL_LOCK_P30_LAYOUT.lanterns.length,
      canalKmSignsP30: CANAL_LOCK_P30_LAYOUT.kmSigns.length,
      bahnhofP34: 1,
      stationPlatformsP34: 1,
      stationSheltersP34: 1,
      stationSignsP34: 1,
      departureBoardsP34: 1,
      stationClocksP34: 1,
      platformMastsP34: BAHNHOF_P34_LAYOUT.masts.length,
      ticketMachinesP34: 1,
      timetableCasesP34: 1,
      platformBinsP34: BAHNHOF_P34_LAYOUT.bins.length,
      bikeRacksP34: BAHNHOF_P34_LAYOUT.bikeRacks.length,
      gantryPondP35: 1,
      signGantriesP35: GANTRY_POND_P35_LAYOUT.gantries.length,
      gantryPillarsP35: gantryPondP35.userData.pillarCount,
      gantryPanelsP35: gantryPondP35.userData.panelCount,
      gantryStripsP35: gantryPondP35.userData.stripCount,
      duckPondP35: 1,
      pondBouldersP35: GANTRY_POND_P35_LAYOUT.pond.boulders.length,
      pondPierPlanksP35: GANTRY_POND_P35_CFG.pond.pierPlankCount,
      pondDucksP35: GANTRY_POND_P35_LAYOUT.pond.ducks.length,
      infoPylonsP35: GANTRY_POND_P35_LAYOUT.pylons.length,
      villageCoreP36: 1,
      pharmacyCrossP36: 1,
      notdienstBoxesP36: 1,
      cafeUmbrellasP36: VILLAGE_CORE_P36_LAYOUT.cafeTables.filter((d) => d.umbrella).length,
      cafeTablesP36: VILLAGE_CORE_P36_LAYOUT.cafeTables.length,
      cafeStoolsP36: VILLAGE_CORE_P36_LAYOUT.cafeStools.length,
      infokiosksP36: 1,
      streetNameSignsP36: VILLAGE_CORE_P36_LAYOUT.streetSigns.length,
      flowerPyramidsP36: VILLAGE_CORE_P36_LAYOUT.flowerPyramids.length,
      schoolyardP38: 1,
      schoolBasketballCourts: 1,
      schoolHoops: SCHOOLYARD_P38_LAYOUT.hoops.length,
      schoolFlagpoles: 1,
      schoolBikeShelters: 1,
      schoolBenches: SCHOOLYARD_P38_LAYOUT.benches.length,
      sportTribunes: 1,
      sportTribuneRows: SCHOOLYARD_P38_CFG.tribune.rows,
      sportScoreboards: 1,
      recyclingIgloos: SCHOOLYARD_P38_LAYOUT.glassIgloos.length,
      recyclingPaperContainers: 1,
      schoolPostboxes: 1,
      trafoturmP44: 1,
      trafotowersP44: 1,
      trafoturmInsulatorsP44: 3,
      busDepotCarportsP44: 1,
      carportTubesP44: 2,
      carportPostsP44: 4,
      regiomatsP44: TRAFOTURM_P44_LAYOUT.regiomats.length,
      crossingMastsP44: TRAFOTURM_P44_LAYOUT.crossingMasts.length,
      crossingWarnLensesP44: TRAFOTURM_P44_LAYOUT.crossingMasts.length,
      maibaumP43: 1,
      maibaumTrunkSegmentsP43: MAIBAUM_P43_CFG.maibaum.trunkSegments,
      maibaumRibbonsP43: MAIBAUM_P43_CFG.maibaum.ribbonCount,
      maibaumWreathLightsP43: MAIBAUM_P43_CFG.maibaum.wreathLightCount,
      maibaumGuildArmsP43: MAIBAUM_P43_CFG.maibaum.armCount,
      festpavillonP43: 1,
      pavillonPostsP43: MAIBAUM_P43_CFG.pavillon.postCount,
      pavillonGarlandsP43: MAIBAUM_P43_CFG.pavillon.garlandCount,
      pavillonGarlandBulbsP43: MAIBAUM_P43_CFG.pavillon.garlandCount * MAIBAUM_P43_CFG.pavillon.garlandBulbsPerSpan,
      pavillonBenchesP43: MAIBAUM_P43_LAYOUT.pavillon.benches.length,
      hydrantsP43: MAIBAUM_P43_LAYOUT.hydrants.length,
      wanderBoardP43: 1,
      radioMastP45: 1,
      radioMastsP45: 1,
      techContainersP45: 1,
      welcomePortalsP45: 1,
      portalPillarsP45: RADIO_MAST_P45_LAYOUT.portal.pillars.length,
      b218SheltersP45: RADIO_MAST_P45_LAYOUT.shelters.length,
      canalKmStonesP45: RADIO_MAST_P45_LAYOUT.milestones.length,
      canalBankBenchesP45: RADIO_MAST_P45_LAYOUT.milestones.length,
      buecherzelleP46: 1,
      bookCellsP46: BUECHERZELLE_P46_LAYOUT.bookCells.length,
      bookCellLightsP46: BUECHERZELLE_P46_LAYOUT.bookCells.length,
      farmShedsP46: 1,
      farmShedPostsP46: BUECHERZELLE_P46_CFG.shed.postXs.length * 2,
      palletStacksP46: BUECHERZELLE_P46_CFG.shed.pallets.length,
      streamCulvertsP46: 1,
      hikingBenchesP46: 1,
      busStelesP46: BUECHERZELLE_P46_LAYOUT.steles.length,
      tradeTotemsP47: 1,
      tradeSignsP47: TRADE_TOTEMS_P47_LAYOUT.tradeSigns.length,
      villagePumpsP47: 1,
      pumpLanternsP47: 1,
      firewoodDepotsP47: 1,
      gritBoxesP47: TRADE_TOTEMS_P47_LAYOUT.depot.gritBoxes.length,
      campusStelesP47: TRADE_TOTEMS_P47_LAYOUT.steles.length,
      steleLightBoxesP47: TRADE_TOTEMS_P47_LAYOUT.steles.length,
      arrowPanelsP47: TRADE_TOTEMS_P47_LAYOUT.steles.length * 2
    },
    cars: hwCars, bus: busState, train: trainState, birds,
    clouds: cloudClusters, lanternPts,
    crossing: () => crossingLampColorsAt(trainState.z, trainState.mode, Number(lastCtx.elapsed) || 0),
    lanternGlow: () => currentLanternGlow,
    gps: {
      marker: () => (gpsMarker ? { ...gpsMarker } : null),
      set: setGpsMarker,
      clear: clearGpsMarker,
      info: (fx, fz) => gpsInfoFor(
        gpsMarker,
        fx === undefined ? (lastCtx.focusX || 0) : fx,
        fz === undefined ? (lastCtx.focusZ || 0) : fz
      ),
      handleMapClick
    },
    contracts: contractsApi,
    contractRing,
    windTurbines: windState, windRotors, windLightMat,
    gantry: gantryGroup, gantryBoard,
    eveningWindows: eveningWindowMesh, eveningWindowMat,
    rainMesh, rainDrops, lightningState, cloudMesh,
    bulliParticleMesh, bulliParticles: bulliParticleState,
    fireflyMesh, fireflies: fireflyState, fireflyMat,
    rainPuddleMesh, rainPuddles: rainPuddleState,
    trafficLights, currentTrafficVehicles, stepTrafficNightLights, syncTrafficNightLights,
    canalWaterShimmer, canalShimmerMesh, nightStarfield, nightStarMesh, moonHaloMesh,
    syncBulliParticleMeshes, syncFireflyMeshes, syncRainPuddleMeshes,
    canalBarge: bargeState, farmTractor: tractorState, birdFlock: flockState,
    bargeGroup, tractorGroup, storkMesh, bargeLightMat, tractorLampMat, syncRuralWorld,
    roadMarkingMesh: markingMesh, dashMesh: markingMesh, roadMarkings,
    wavingFlags: flagState, flagGroup, flagPivots, syncFlagMeshes,
    shopNeonBars, shopNeonGroup: neonGroup,
    courtyardProps,
    ruralFences,
    busShelters,
    roadsideSafety,
    heimExpansions, heimExpansions3d: heimExpansions,
    villageCharm,
    campusHeroPolish, campusHeroPolishGroup: campusHeroPolish,
    streetlifeP19,
    ruralFarmP20,
    canalBiergartenP22,
    sportFeuerwehrP23,
    parkKiosksP24,
    windmillMillP25,
    kleingaertenP26,
    commercialHubP27,
    upperFacadesP31,
    hallArchP32,
    hallArchP32Group: hallArchP32,
    villageCraftsP33,
    soundwallChapelP28,
    campusGateP29,
    canalLockP30,
    bahnhofP34,
    gantryPondP35,
    villageCoreP36,
    schoolyardP38,
    trafoturmP44,
    maibaumP43,
    radioMastP45,
    buecherzelleP46,
    tradeTotemsP47,
    lightningGlow: () => lightningState.glow,
    rainVisible: () => rainMesh.visible,
    updateHighwayMeshes, updateBirdMeshes, updateCloudMeshes, updateRainMeshes
  };
}

/* Fotomodus-Veredelung (Web, PS2-Spiegel 1:1-Skala): Postkarten-/Sucher-Rahmen
   (Taste V), Nicht-Cheat-Lichtvorschau (Taste L / Ziffern 1-5) und
   PNG-Schnappschuss (Taste S). Reine Logik ohne Browser, DOM oder Three.js:
   Rahmenwahl, fuenf Lichtstimmungen und die exakte Wiederherstellung von
   Spielzeit + Wetter beim Verlassen. Default-Rahmen 'clean' laesst den
   Bildschirm wie bisher zu 100 % frei (bis auf den Hinweis). */
export const PHOTO_FRAME_MODES = ['clean', 'postcard', 'viewfinder'];
export const PHOTO_LIGHT_PRESETS = [
  { id: 'live', label: 'Live', hour: null, weather: null },
  { id: 'goldstunde', label: 'Goldstunde', hour: 19.25, weather: 'Klar' },
  { id: 'sternennacht', label: 'Sternennacht', hour: 23.25, weather: 'Klar' },
  { id: 'mittag', label: 'Mittag', hour: 13.0, weather: 'Klar' },
  { id: 'regenabend', label: 'Regenabend', hour: 19.75, weather: 'Regen' }
];
export function createPhotoPolishState() {
  return {
    active: false,
    frameIndex: 0,
    frame: PHOTO_FRAME_MODES[0],
    lightIndex: 0,
    lightId: PHOTO_LIGHT_PRESETS[0].id,
    realHour: null,
    realWeather: null,
    hour: null,
    weather: null,
    frozenElapsed: null
  };
}
function applyPhotoLightToState(state) {
  const preset = PHOTO_LIGHT_PRESETS[state.lightIndex] || PHOTO_LIGHT_PRESETS[0];
  state.lightId = preset.id;
  if (state.lightIndex === 0) {
    state.hour = state.realHour;
    state.weather = state.realWeather;
  } else {
    state.hour = preset.hour;
    state.weather = preset.weather;
  }
  return preset;
}
export function enterPhotoPolish(state, realHour, realWeather) {
  if (!state) return state;
  const h = Number(realHour);
  state.realHour = Number.isFinite(h) ? h : 0;
  state.realWeather = (typeof realWeather === 'string' && realWeather) ? realWeather : 'Klar';
  state.active = true;
  state.frameIndex = 0;
  state.frame = PHOTO_FRAME_MODES[0];
  state.lightIndex = 0;
  state.frozenElapsed = null;
  applyPhotoLightToState(state);
  return state;
}
export function exitPhotoPolish(state) {
  if (!state) return { hour: null, weather: null };
  const restored = { hour: state.realHour, weather: state.realWeather };
  state.active = false;
  state.lightIndex = 0;
  state.lightId = PHOTO_LIGHT_PRESETS[0].id;
  state.hour = restored.hour;
  state.weather = restored.weather;
  state.frozenElapsed = null;
  return restored;
}
export function cyclePhotoFrame(state) {
  if (!state) return null;
  const n = PHOTO_FRAME_MODES.length;
  state.frameIndex = (((state.frameIndex || 0) + 1) % n + n) % n;
  state.frame = PHOTO_FRAME_MODES[state.frameIndex];
  return state.frame;
}
export function cyclePhotoLight(state, dir) {
  if (!state) return PHOTO_LIGHT_PRESETS[0];
  if (!state.active) return PHOTO_LIGHT_PRESETS[state.lightIndex] || PHOTO_LIGHT_PRESETS[0];
  const n = PHOTO_LIGHT_PRESETS.length;
  const step = Number(dir) < 0 ? -1 : 1;
  state.lightIndex = (((state.lightIndex || 0) + step) % n + n) % n;
  return applyPhotoLightToState(state);
}
export function setPhotoLightPreset(state, idx) {
  if (!state) return PHOTO_LIGHT_PRESETS[0];
  const current = PHOTO_LIGHT_PRESETS[state.lightIndex] || PHOTO_LIGHT_PRESETS[0];
  if (!state.active) return current;
  const i = Number(idx);
  if (!Number.isInteger(i) || i < 0 || i >= PHOTO_LIGHT_PRESETS.length) return current;
  state.lightIndex = i;
  return applyPhotoLightToState(state);
}
function photoClockParts(hour) {
  let h = Number(hour);
  if (!Number.isFinite(h)) h = 0;
  h = ((h % 24) + 24) % 24;
  const totalMin = Math.floor(h * 60) % 1440;
  return {
    hh: String(Math.floor(totalMin / 60)).padStart(2, '0'),
    mm: String(totalMin % 60).padStart(2, '0')
  };
}
export function formatPhotoCaption(street, hour) {
  const name = String(street == null ? '' : street).trim().toUpperCase() || 'HESEPE';
  const t = photoClockParts(hour);
  return `BRAMSCHE-HESEPE · ${name} · ${t.hh}:${t.mm}`;
}
export function formatPhotoSnapshotName(street, hour) {
  const slug = String(street == null ? '' : street).trim().toLowerCase()
    .replace(/[^a-z0-9äöüß]+/g, '-').replace(/^-+|-+$/g, '') || 'hesepe';
  const t = photoClockParts(hour);
  return `hesepe-foto-${slug}-${t.hh}${t.mm}.png`;
}

/* Web-Grafik Pfeiler 21 (reine Regeln, ohne DOM/THREE, 0 Meshes, 0 Lichter):
   GTA-Stil Sonnen-Lens-Flare, Goldstunde-/Nacht-Kino-Vignette und
   Kamera-Regentropfen als Screen-Space-Overlay (#hesepePostFx). Der
   Sonnenazimut folgt der Spieluhr wie in main.js (Phase -> sx/sz), alle
   Werte sind NaN-sicher und geclampt. Innen bleibt alles aus; im
   Fotomodus bleibt die Vignette aktiv und die Blendung wird dezenter. */
export const POSTFX_P21_CFG = {
  flareCount: 4,
  flareMinHour: 6.5,
  flareMaxHour: 20.0,
  cosThreshold: 0.35,
  goldenFlareStartHour: 17.5,
  goldenFlareEndHour: 20.0,
  goldenVignetteStartHour: 17.5,
  goldenVignetteEndHour: 20.5,
  goldenVignetteMaxOpacity: 0.22,
  nightStartHour: 21,
  nightEndHour: 5,
  nightVignetteMaxOpacity: 0.32,
  dropCount: 6,
  dropBandPct: 18,
  photoFlareScale: 0.55,
  cloudyFlareScale: 0.5,
  dayFlareColor: '#ffe6a3',
  goldenFlareColor: '#ffab4a',
  nightVignetteColor: '#0d1d42',
  goldenVignetteColor: '#8a4a12',
  flareBaseAlpha: [0.85, 0.5, 0.34, 0.22],
  flareBaseSizePx: [120, 64, 170, 42],
  flareAxisT: [0, 0.5, 1.0, 1.6],
  dropBaseXPct: [3.5, 9.5, 15.0, 85.0, 90.5, 96.5],
  dropBaseYPct: [8, 34, 58, 14, 44, 68],
  dropSpeedPctPerSec: [7, 10, 6, 9, 12, 8],
  dropSizePx: [10, 8, 12, 9, 13, 8],
  dropAlpha: [0.55, 0.45, 0.6, 0.5, 0.65, 0.45]
};
function postFxFinite(value, fallback) {
  const n = Number(value);
  return Number.isFinite(n) ? n : fallback;
}
function postFxClamp(value, lo, hi) {
  return Math.max(lo, Math.min(hi, postFxFinite(value, lo)));
}
function postFxWrapHour(hour) {
  const h = postFxFinite(hour, 12);
  return ((h % 24) + 24) % 24;
}
function postFxWrapAngle(a) {
  let x = postFxFinite(a, 0) % (Math.PI * 2);
  if (x > Math.PI) x -= Math.PI * 2;
  if (x < -Math.PI) x += Math.PI * 2;
  return x;
}
function postFxDayPhase(hour) {
  const h = postFxWrapHour(hour);
  return ((((h - 6) % 24) + 24) % 24) / 24;
}
export function sunAzimuthForHour(hour) {
  const ang = postFxDayPhase(hour) * Math.PI * 2;
  const sx = Math.cos(ang) * 26;
  const sz = 15 + Math.sin(ang * 0.9) * 7;
  return Math.atan2(sx, sz);
}
function postFxSunElev(hour) {
  return Math.sin(postFxDayPhase(hour) * Math.PI * 2);
}
function postFxWeatherKind(weather) {
  const w = typeof weather === 'string' ? weather.trim().toLowerCase() : '';
  if (w === 'rain' || w.includes('regen') || w.includes('rain')) return 'rain';
  if (w.includes('bew') || w.includes('cloud')) return 'cloudy';
  return 'clear';
}
export function isPostFxRainWeather(weather, rainIntensity) {
  if (postFxWeatherKind(weather) === 'rain') return true;
  const ri = Number(rainIntensity);
  return Number.isFinite(ri) && ri > 0.1;
}
function postFxGoldenFactor(hour) {
  const h = postFxWrapHour(hour);
  if (h < POSTFX_P21_CFG.goldenVignetteStartHour || h > POSTFX_P21_CFG.goldenVignetteEndHour) return 0;
  if (h < 18.5) return h - 17.5;
  if (h <= 19.5) return 1;
  return Math.max(0, 20.5 - h);
}
function postFxNightFactor(hour) {
  const h = postFxWrapHour(hour);
  if (h >= 22 || h < 4) return 1;
  if (h >= 21) return h - 21;
  if (h < 5) return 5 - h;
  return 0;
}
export function computePostFxState(input) {
  const C = POSTFX_P21_CFG;
  const o = input && typeof input === 'object' ? input : {};
  const hour = postFxWrapHour(o.hour);
  const camYaw = postFxFinite(o.camYaw !== undefined ? o.camYaw : o.yaw, 0);
  const inInterior = !!o.inInterior;
  const photoActive = !!o.photoActive;
  const rainEnabled = o.rainEnabled === undefined ? true : !!o.rainEnabled;
  const elapsed = Math.max(0, postFxFinite(o.elapsed, 0));
  const weatherKind = postFxWeatherKind(o.weather);
  const raining = isPostFxRainWeather(o.weather, o.rainIntensity);
  const sunAzimuth = sunAzimuthForHour(hour);
  const deltaYaw = postFxWrapAngle(camYaw - sunAzimuth);
  const cosDelta = postFxClamp(Math.cos(deltaYaw), -1, 1);
  const isGoldenHour = hour >= C.goldenFlareStartHour && hour <= C.goldenFlareEndHour;
  const isNight = hour >= C.nightStartHour || hour < C.nightEndHour;
  const elev = postFxSunElev(hour);
  const sunScreen = {
    xPct: postFxClamp(50 + postFxClamp(Math.tan(deltaYaw), -2.5, 2.5) * 34, 0, 100),
    yPct: postFxClamp(46 - postFxClamp(elev, 0, 1) * 20, 0, 100)
  };
  let nightVignetteOpacity = 0;
  let goldenVignetteOpacity = 0;
  if (!inInterior) {
    nightVignetteOpacity = postFxClamp(postFxNightFactor(hour) * C.nightVignetteMaxOpacity, 0, C.nightVignetteMaxOpacity);
    goldenVignetteOpacity = postFxClamp(postFxGoldenFactor(hour) * C.goldenVignetteMaxOpacity, 0, C.goldenVignetteMaxOpacity);
    if (photoActive) {
      goldenVignetteOpacity = postFxClamp(goldenVignetteOpacity * 1.15, 0, C.goldenVignetteMaxOpacity);
    }
  }
  const vignetteOpacity = postFxClamp(nightVignetteOpacity + goldenVignetteOpacity, 0, C.nightVignetteMaxOpacity);
  const sunUp = hour >= C.flareMinHour && hour <= C.flareMaxHour;
  const facingSun = cosDelta > C.cosThreshold;
  let flareStrength = 0;
  const flares = [];
  if (!inInterior && sunUp && facingSun && !raining) {
    flareStrength = postFxClamp((cosDelta - C.cosThreshold) / (1 - C.cosThreshold), 0, 1);
    if (weatherKind === 'cloudy') flareStrength *= C.cloudyFlareScale;
    if (photoActive) flareStrength *= C.photoFlareScale;
    const color = isGoldenHour ? C.goldenFlareColor : C.dayFlareColor;
    for (let i = 0; i < C.flareCount; i++) {
      const t = C.flareAxisT[i];
      flares.push({
        xPct: postFxClamp(sunScreen.xPct + (50 - sunScreen.xPct) * t, 0, 100),
        yPct: postFxClamp(sunScreen.yPct + (50 - sunScreen.yPct) * t, 0, 100),
        sizePx: postFxClamp(C.flareBaseSizePx[i] * (0.7 + 0.3 * flareStrength), 8, 220),
        alpha: postFxClamp(C.flareBaseAlpha[i] * flareStrength, 0, 0.9),
        color,
        t
      });
    }
  }
  const drops = [];
  if (!inInterior && rainEnabled && raining) {
    for (let i = 0; i < C.dropCount; i++) {
      let xPct = postFxClamp(C.dropBaseXPct[i], 0, 100);
      if (xPct >= C.dropBandPct && xPct <= 100 - C.dropBandPct) {
        xPct = xPct < 50 ? C.dropBandPct - 3 : 100 - C.dropBandPct + 3;
      }
      const rawY = C.dropBaseYPct[i] + elapsed * C.dropSpeedPctPerSec[i];
      const yPct = 4 + (((rawY - 4) % 92) + 92) % 92;
      drops.push({
        xPct: postFxClamp(xPct, 0, 100),
        yPct: postFxClamp(yPct, 0, 100),
        sizePx: postFxClamp(C.dropSizePx[i], 4, 24),
        alpha: postFxClamp(C.dropAlpha[i], 0, 1)
      });
    }
  }
  return {
    visible: !inInterior,
    inInterior,
    hour,
    weatherKind,
    raining,
    rainEnabled,
    photoActive,
    isGoldenHour,
    isNight,
    sunAzimuth,
    deltaYaw,
    cosDelta,
    sunScreen,
    flareStrength,
    flareCount: flares.length,
    flares,
    vignetteOpacity,
    nightVignetteOpacity,
    goldenVignetteOpacity,
    vignette: {
      opacity: vignetteOpacity,
      nightOpacity: nightVignetteOpacity,
      goldenOpacity: goldenVignetteOpacity,
      nightColor: C.nightVignetteColor,
      goldenColor: C.goldenVignetteColor
    },
    dropCount: drops.length,
    drops
  };
}

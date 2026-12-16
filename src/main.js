import * as THREE from 'three';
/* 325-asphalt:start import */
import { createAsphaltSurfaceSet, applyCrossUVs, applyFillUVs, FILL_TILE_M, CROSS_TILE_LEN_M } from './asphalt-surface.js';
/* 325-asphalt:end import */
import {
  buildHesepeWorld, zoneAt as hesepeZoneAt, groundHeightAt as hesepeGroundHeightAt,
  HESEPE_WORLD, HESEPE_ZONES, HESEPE_POIS, HESEPE_ROADS, HESEPE_CAMERA_FAR, HESEPE_FOG,
  HESEPE_FASTTRAVEL_STOPS, nearestBusStop, busFareFor, busIsLocked, busQuoteFor,
  updateHesepeZoneAudio, streetNameAt, tachoForSpeed, HESEPE_TROPHIES, TROPHY_TOAST_MS,
  normalizeTrophyMask, normalizeZoneVisitMask, trophyCountForMask, collectTrophies,
  zoneVisitWithZone, createTrophyToastQueue, enqueueTrophy, dequeueTrophy, dismissVisibleTrophy,
  GFX_STORAGE_KEY, GFX_VIEW_PRESETS, normalizeGfxSettings, fogRangeForPreset,
  pixelRatioForCap, applyHesepeGfxSettings, formatPerfHudText,
  HESEPE_DISCOVERY_SITES, normalizeDiscoveryMask, discoveryCountForMask, checkDiscoveryAt,
  shouldRingChurchBell, ringChurchBell, churchBellDistance, DISCOVERY_BANNER_MS,
  addHallInteriorDetails, createBulliUpgradeParts, syncBulliUpgradeParts,
  PHOTO_LIGHT_PRESETS, createPhotoPolishState, enterPhotoPolish, exitPhotoPolish,
  cyclePhotoFrame, cyclePhotoLight, setPhotoLightPreset, formatPhotoCaption, formatPhotoSnapshotName,
  POSTFX_P21_CFG, computePostFxState
} from './hesepe_world.js';
import { buildStreetTreeMaterials, buildStreetTrunkGeometry, buildStreetCrownGeometry, updateStreetTreeWind } from './street_trees.js';
//[[BODEN328-M-IMPORT]]
import { paintGrassPattern } from './boden-surface.js';

const $ = (id) => document.getElementById(id);
const SAVE_KEY = 'asylheim-incremental-v1';
/* Grafik-Einstellungen (Sichtweite/Auflösung/Wetter-Schalter/F3-HUD):
   früh geladen, damit Renderer und Kamera schon mit dem Preset starten.
   Reine Regeln + Persistenz-Key liegen in hesepe_world.js. */
let gfxSettings = normalizeGfxSettings(null);
try { gfxSettings = normalizeGfxSettings(localStorage.getItem(GFX_STORAGE_KEY)); } catch { gfxSettings = normalizeGfxSettings(null); }
function saveGfxSettings() {
  try { localStorage.setItem(GFX_STORAGE_KEY, JSON.stringify(gfxSettings)); } catch { /* optional */ }
}
const FLOOR_Y = 0.12;

const STAGES = [
  { id: 'register', label: 'Anmeldung', station: 'desk', time: 2.0 },
  { id: 'bed', label: 'Bett zeigen', station: 'beds', time: 1.0 },
  { id: 'food', label: 'Essen ausgeben', station: 'kitchen', time: 1.5, resource: 'essen' },
  { id: 'shower', label: 'Duschen begleiten', station: 'shower', time: 2.0, resource: 'hygiene' },
  { id: 'counsel', label: 'Beratung', station: 'office', time: 2.5 }
];

const NAMES = [
  'Sara', 'Omar', 'Lena', 'Ibrahim', 'Maria', 'Yusuf', 'Anna', 'Fatima',
  'Jonas', 'Amina', 'Pavel', 'Nour', 'Emre', 'Klara', 'Dawit', 'Marta',
  'Priya', 'Arjun'
];

const SKIN = [0xf2c79b, 0xe0ac69, 0xc68850, 0x8d5524, 0xffdbac];
const SHIRT = [0xb23a2e, 0x2a9d8f, 0xe0a100, 0x3d5a80, 0x6a994e, 0xbc4749, 0x577590];

const WEEK_SECONDS = 240;
// Group #5/#6 mirror (PS2 scripts.lua CFG defaults): Landkreis potato
// penalty + Herr Eisencode synagogue VIP visit (5-min countdown).
const POTATO_MIN = 22;
const POTATO_MAX = 38;
const POTATO_SEK = 4.5;
const POTATO_CENT = 3;
const POTATO_RUF_MIN = 55;
const PEELER_COSTS = [45, 95, 190, 360, 650];
const PEELER_FACTOR = [1, 0.88, 0.78, 0.65, 0.65, 0.65];
const PEELER_NAMES = ['Schälmesser', 'Sparschäler', 'Kurbel-Schäler', 'Halbautomat', 'Vollautomat / Abgabe'];
const EISENCODE_CHANCE = 50;
const EISENCODE_SEK = 300;
const EISENCODE_BONUS_GELD = 35;
const EISENCODE_BONUS_RUF = 6;
const EISENCODE_STRAFE_GELD = 30;
const EISENCODE_STRAFE_RUF = 10;
const SYN_REWARD_GELD = 30;
const SYN_REWARD_RUF = 3;
const SYN_TIMEOUT_SEK = 90;
const SYN_REPEAT_SEK = 120;
const SYN_SPOT = { x: 9.5, z: -6.4 };
// Chunk C2: dementer Bewohner Hermann (fester Siedler, kein neuer
// NPC-Typ/Mesh). Alle 35-55 s verlaeuft er sich; 20-s-Fenster mit
// E-Interaktion in 2 m (+6 Ruf), sonst Beschwerde + Ruf -4.
const DEMENZ_LEFT_SEK = 20;
const DEMENZ_MIN_SEK = 35;
const DEMENZ_SPREAD_SEK = 20;
const GOAL_SECONDS = 180; // pinned objective window (mirrors PS2 ziel_dauer_sek)
const ERR_FIRST_SECONDS = 36;
const ERR_FIRST_SPREAD = 30;
const ERR_REPEAT_SECONDS = 48;
const ERR_REPEAT_SPREAD = 30;
const EVENT_FIRST_AT = 60;
const EVENT_WINDOW_SECONDS = 40;
const EVENT_GAP_SECONDS = 90;
const EVENT_GAP_SPREAD = 60;
// Illegales Roulette-Side-Event (Spiegel der PS2-Lua-CFG roulette_*):
// alle 150 s (erster Tisch nach 90 s, nie ueber Steuer-Dialog oder offenem
// Side-Event) in Kueche, Schlafraum oder WC/Duschen. Melden: Security
// raeumt, aber Landkreis-Strafe 25 EUR + Ruf -8 + Beschwerde-Risiko.
// Spielen: echtes europaeisches Roulette 0..36 (Rot/Schwarz 1:1, Null 35:1).
// Gewinne heizen die Bewohner-Aggression an; ab 60 kommt die unbewaffnete
// Abwehr (5 s schnell E tippen). Verloren: 35 % Raub + 45 s beschmutzt
// (Duschen loescht sofort, Arbeit langsamer).
const ROULETTE_CFG = {
  intervallSek: 150,
  ersterSek: 90,
  zeitSek: 120,
  meldeStrafe: 25,
  meldeRuf: -8,
  aggrSchwelle: 60,
  raubProzent: 35,
  beschmutztSek: 20, // Chunk 3: Tap-Verlust-Beschmutzung (Dusche loescht)
  abwehrTaps: 12,
  abwehrSek: 5,
  beschwerdeChance: 30
};
const ROULETTE_STAKES = [5, 10, 20];
const ROULETTE_SPOTS = [
  { id: 'kueche', label: 'Küche', x: 8.5, z: -5.2, propX: 8.5, propZ: -4.25 },
  { id: 'schlafraum', label: 'Schlafraum', x: -8.5, z: -4.5, propX: -8.5, propZ: -4.5 },
  { id: 'wc', label: 'WC/Duschen', x: 10, z: -0.5, propX: 10, propZ: -0.5 }
];
// Europaeische Taschenfolge am Rad (0 gruen, dann rot/schwarz im Wechsel).
const ROULETTE_POCKET_ORDER = [
  0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23,
  10, 5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26
];

// Incremental-Kern (Spiegel der PS2-Fassung): 4 Personalrollen (je
// Stufe Lv 0..3) und 10 Heim-Meilensteine (je +5 % dauerhaftes
// Einkommen, hoechstens x1.50). Passive Raten in EUR/min je Stufe;
// der Sachbearbeiter skaliert zusaetzlich mit dem Ruf-Faktor, die
// Sicherheitskraft gibt Zeit und Risiko statt EUR.
const INCR_CFG = {
  kuecheCost: 120, putzCost: 140, sicherheitCost: 180, sachCost: 220,
  kuecheRates: [6, 12, 20], putzRates: [5, 10, 18], sicherheitRates: [0, 0, 0], sachRates: [12, 25, 45],
  kuecheSek: [20, 14, 10], putzCleanSek: [30, 25, 20], putzRufSek: 45, sachSek: [45, 30, 20],
  sicherheitProzent: 40,
  msGeld1: 100, msGeld4: 500, msGeld7: 1500, msGeld9: 3000, msRuf: 85,
  msBonusProzent: 5, msStations: 5, msTaxWeeks: 2
};
const STAFF_IDS = ['kueche', 'putz', 'sicherheit', 'sach'];
const STAFF_NAMES = {
  kueche: 'Küchenhilfe', putz: 'Putzkraft',
  sicherheit: 'Sicherheitskraft', sach: 'Sachbearbeiter'
};
const MILESTONE_NAMES = [
  'Erste 100 €', 'Erstes Personal', 'Musterheim Ruf 85', '500 € Kasse',
  '5 Lieferungen/Stationen', 'Steuerwoche 2', '1.500 € Kasse',
  'Alle 4 Rollen aktiv', '3.000 € Kasse', 'Vollautomatisches Heim'
];
function rufFactorForValue(rufVal) {
  const c = Math.max(0, Math.min(100, Number(rufVal) || 0));
  return 0.6 + (c / 100) * 0.8;
}
function staffPassiveRawFor(staff, rufVal) {
  let sum = 0;
  const rf = rufFactorForValue(rufVal);
  for (const id of STAFF_IDS) {
    const lv = Math.max(0, Math.min(3, Math.floor((staff && staff[id]) || 0)));
    if (lv <= 0) continue;
    let rate = INCR_CFG[id + 'Rates'][lv - 1];
    if (id === 'sach') rate *= rf;
    sum += rate;
  }
  return sum;
}
function milestoneCountForMask(mask) {
  let count = 0;
  const m = Math.floor(Number(mask) || 0) & 1023;
  for (let i = 0; i < 10; i++) if (m & (1 << i)) count++;
  return count;
}
function milestoneMultiplierForCount(count) {
  const c = Math.max(0, Math.min(10, Math.floor(Number(count) || 0)));
  return 1 + (INCR_CFG.msBonusProzent / 100) * c;
}
function milestoneConditionFor(idx, ctx) {
  const s = (ctx && ctx.staff) || {};
  switch (idx) {
    case 0: return (ctx.incrEarned || 0) >= INCR_CFG.msGeld1;
    case 1: return STAFF_IDS.some((id) => (s[id] || 0) > 0) || (ctx.careLvl || 0) > 0;
    case 2: return (ctx.ruf || 0) >= INCR_CFG.msRuf;
    case 3: return (ctx.geld || 0) >= INCR_CFG.msGeld4;
    case 4: return ((ctx.incrStations || 0) + (ctx.incrDeliveries || 0)) >= INCR_CFG.msStations;
    case 5: return (ctx.incrTaxWeeks || 0) >= INCR_CFG.msTaxWeeks;
    case 6: return (ctx.geld || 0) >= INCR_CFG.msGeld7;
    case 7: return STAFF_IDS.every((id) => (s[id] || 0) > 0);
    case 8: return (ctx.geld || 0) >= INCR_CFG.msGeld9;
    case 9: return STAFF_IDS.every((id) => (s[id] || 0) >= 3);
    default: return false;
  }
}
function synTimeFactorForLv(lv) {
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return 1 + (INCR_CFG.sicherheitProzent / 100) * (l / 3);
}
function complaintDelayFactorForLv(lv) {
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return 1 - 0.10 * l;
}
function robberyFactorForLv(lv) {
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return 1 - 0.12 * l;
}
function staffCostForRole(id) {
  return INCR_CFG[id + 'Cost'] || 0;
}
function rouletteColorOf(num) {
  const n = Math.floor(Number(num) || 0);
  if (n <= 0) return 'gruen';
  const red = [1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36];
  return red.includes(n) ? 'rot' : 'schwarz';
}
function rouletteReturnTotal(bet, stake, winNum) {
  const s = Math.max(0, Math.floor(Number(stake) || 0));
  if (s <= 0) return 0;
  const col = rouletteColorOf(winNum);
  if (bet === 'null') return col === 'gruen' ? s * 36 : 0;
  if (bet === 'rot') return col === 'rot' ? s * 2 : 0;
  return col === 'schwarz' ? s * 2 : 0;
}
function rouletteAggrGain(stake, netWin) {
  const s = Number(stake) || 0;
  const net = Number(netWin) || 0;
  if (s <= 0 || net <= 0) return 0;
  return Math.min(45, Math.max(5, 10 + Math.floor(net / 2)));
}
function rouletteRobberyAmount(geldNow, percent) {
  const g = Math.max(0, Math.floor(Number(geldNow) || 0));
  const p = Math.max(0, Math.min(100, Number(percent) || 0));
  return Math.min(g, Math.floor((g * p) / 100));
}
function rouletteDirtyAfterShower(timer, distToShower) {
  const tt = Math.max(0, Number(timer) || 0);
  if (tt <= 0) return 0;
  return distToShower < 2.7 ? 0 : tt;
}
function rouletteBetLabel(bet) {
  return bet === 'schwarz' ? 'Schwarz' : bet === 'null' ? 'Null' : 'Rot';
}

// Privates Vermoegen (Gruppe 11, Web-Spiegel der PS2-Regeln):
// Haus/Auto in Hesepe (hier als Modell-Ecke im Suedosten der Halle),
// exponentielles Ueberfall-Risiko, Folgestoerung/Entzug, Rehab-Seminar
// mit schwerem Gutachten. Alle Werte stehen hier wie in scripts.lua.
const PRIV_HAUS_PREIS = [0, 350, 900, 2200];
const PRIV_AUTO_PREIS = [0, 250, 750, 1800];
const PRIV_HAUS_NAME = ['Kein Haus', 'Bungalow', 'Einfamilienhaus', 'Villa Hesepe'];
const PRIV_AUTO_NAME = ['Kein Auto', 'Gebrauchtwagen', 'Limousine', 'Luxus-Wagen'];
const RAUB_BASIS_PCT = 1, RAUB_SKALA = 1200, RAUB_MAX_PCT = 65;
const FOLGE_CHANCE_PCT = 70;
const RAUB_VERHANDELN_PCT = 55, RAUB_ABWEHR_BASIS = 45, RAUB_ABWEHR_SKILL = 5;
const RAUB_FLUCHT_PCT = 65, RAUB_TEIL_PCT = 10;
const RAUB_DIEBSTAHL_PCT = 25, RAUB_SCHADEN_PCT = 20;
const SEMINAR_KOSTEN = 1500, SEMINAR_TAGE = 3, GUTACHTEN_PCT = 60;
const ENTZUG_SEK = 180, ZIG_KOSTEN = 5, ALK_KOSTEN = 3, BIER_KOSTEN = 3, WODKA_KOSTEN = 12, RASIER_KOSTEN = 15; // ALK_KOSTEN = Bier-Alias (Chunk 1)
const WEB_TAG_SEK = 240; // ein Spieltag im Web-Takt (4 Echtminuten)
const STRESS_NAME = { 1: 'Raucher', 2: 'Alkoholiker', 3: 'Psychische Belastung' };
function privHausWertFuer(stufe) {
  return PRIV_HAUS_PREIS[Math.max(0, Math.min(3, Math.floor(stufe || 0)))];
}
function privAutoWertFuer(stufe) {
  return PRIV_AUTO_PREIS[Math.max(0, Math.min(3, Math.floor(stufe || 0)))];
}
function privWohlstandBruttoFuer(haus, autoStufe) {
  return privHausWertFuer(haus) + privAutoWertFuer(autoStufe);
}
function privWohlstandBrutto() {
  return privWohlstandBruttoFuer(S.privHausStufe || 0, S.privAutoStufe || 0);
}
function privWohlstandEff(brutto, schaden) {
  return Math.max(0, Math.round(brutto - (schaden || 0)));
}
function privWohlstand() {
  return privWohlstandEff(privWohlstandBrutto(), S.privSchaden || 0);
}
function raubPctFuer(wohlstand) {
  return Math.min(RAUB_MAX_PCT, RAUB_BASIS_PCT * Math.exp(Math.max(0, wohlstand || 0) / RAUB_SKALA));
}
function raubAbwehrChance(skillLvl) {
  const lv = skillLvl === undefined ? (S.speedLvl || 0) : skillLvl;
  return Math.max(0, Math.min(95, RAUB_ABWEHR_BASIS + lv * RAUB_ABWEHR_SKILL));
}
function entzugAktivFuer(status, timer) {
  return (status === 1 || status === 2) && (timer || 0) <= 0;
}
function withdrawalActive() {
  return entzugAktivFuer(S.stressStatus || 0, S.entzugTimer || 0);
}
function gutachtenBestandenFuer(rollPct) {
  return rollPct < GUTACHTEN_PCT;
}
function complaintErrIn(first) {
  return first
    ? ERR_FIRST_SECONDS + Math.random() * ERR_FIRST_SPREAD
    : ERR_REPEAT_SECONDS + Math.random() * ERR_REPEAT_SPREAD;
}
function taxFineForPaper(paper) { // Chunk 3 (P1-4): 25/50 EUR wie PS2
  if (paper === 'erledigt') return 0;
  if (paper === 'fehlerhaft') return 25;
  return 50;
}
function taxRufForPaper(paper) { // Chunk 3 (P1-4): -5/-10 wie PS2
  if (paper === 'erledigt') return 0;
  if (paper === 'fehlerhaft') return -5;
  return -10;
}
function hasSkill(id) {
  return !!(S && S.skills && S.skills[id]);
}
function taxErrorChance() {
  return hasSkill('p1') ? 0.2 : 0.3;
}
function makeTaxEntry(name) {
  return {
    name,
    paper: Math.random() < taxErrorChance() ? 'fehlerhaft' : 'offen',
    prog: 0,
    caregiver: -1,
    careWait: 0,
    errIn: complaintErrIn(true),
    complaints: 0
  };
}

/* essence-core-start */
// Resident Need Pyramid + Essence-App + Tanz-Side-Event (Web-Spiegel
// der PS2-Regeln). Sieben Beduerfnisse 0..100; die Essence-Bewertung
// entsteht aus Pyramiden-Schnitt, geloesten Events und Sauberkeit.
// Gewalt gegen Bewohner wird nie belohnt (keine Waffen im Web-Kern).
const NEED_DEFS = [
  { id: 'ruhe', label: 'Ruhe', decay: 0.045 },
  { id: 'essen', label: 'Essen', decay: 0.050 },
  { id: 'schlaf', label: 'Schlaf', decay: 0.040 },
  { id: 'sauberkeit', label: 'Sauberkeit', decay: 0.055 },
  { id: 'privat', label: 'Privatsphaere', decay: 0.030 },
  { id: 'musik', label: 'Musik', decay: 0.035 },
  { id: 'anerkennung', label: 'Anerkennung', decay: 0.025 }
];
const TANZ_INTERVAL = 210;
const TANZ_WINDOW = 90;
const TANZ_X = 0;
const TANZ_Z = 0;
const ESSENCE_BONUS_AB = 4.2;
const ESSENCE_STRAFE_UNTER = 2.5;
function defaultNeeds() {
  return { ruhe: 72, essen: 76, schlaf: 72, sauberkeit: 70, privat: 68, musik: 58, anerkennung: 66 };
}
function needAvgFor(needs) {
  const n = needs || {};
  let sum = 0;
  for (const d of NEED_DEFS) sum += Number(n[d.id]) || 0;
  return sum / NEED_DEFS.length;
}
function essenceStarsFor(needs, bonus, rufVal) {
  const avg = needAvgFor(needs);
  const clean = Number((needs || {}).sauberkeit) || 0;
  const stars = avg * 0.04 + (Number(bonus) || 0) + (clean - 60) * 0.005
    + (((rufVal ?? 70) - 70) * 0.002);
  return Math.max(1, Math.min(5, stars));
}
function danceRequiredAction(step) {
  return step === 1 ? 'circle' : 'cross';
}
function danceStepOkAction(step, action) {
  return danceRequiredAction(step) === action;
}
/* essence-core-end */

/* gta-core-start:
   Reine Logik für Texturen, Heim-Bulli, Wetter, Türen und NPC-Schwung.
   Diese Funktionen nutzen nur Zahlen und ein 2D-Malobjekt, damit sie
   auch ohne Spielfenster geprüft werden können. */
const GTA_BULLI = {
  fuelMax: 100,
  refuelCost: 10,
  cargoMax: 6,
  cargoValue: 15,
  maxSpeed: 18.5,
  maxReverse: -4.5,
  enterDist: 3.6,
  wheelR: 0.34
};
const GTA_PARK = { x: 4.5, z: 13.5, r: 4.2 };
const WEATHER_KINDS = ['Klar', 'Bewölkt', 'Regen'];
function bulliNewState(x, z, yaw) {
  return {
    x: Number(x) || 4.5, z: Number(z) || 13.5, yaw: Number(yaw) || 0,
    speed: 0, steer: 0, wheelSpin: 0,
    fuel: 70, cargo: 0, driving: false, emptyWarned: false
  };
}
function bulliCanEnter(st, px, pz) {
  const dx = (Number(px) || 0) - st.x;
  const dz = (Number(pz) || 0) - st.z;
  return Math.hypot(dx, dz) <= GTA_BULLI.enterDist;
}
function bulliEnter(st, px, pz) {
  if (st.driving) return false;
  if (!bulliCanEnter(st, px, pz)) return false;
  st.driving = true;
  st.speed = 0;
  st.emptyWarned = false;
  return true;
}
function bulliExit(st) {
  if (!st.driving) return false;
  st.driving = false;
  st.speed = 0;
  st.steer = 0;
  return true;
}
function bulliStep(st, input, dt) {
  const step = Math.max(0, Math.min(0.05, Number(dt) || 0));
  const throttle = Math.max(-1, Math.min(1, Number(input && input.throttle) || 0));
  const steerIn = Math.max(-1, Math.min(1, Number(input && input.steer) || 0));
  const fuelMax = input && Number.isFinite(Number(input.fuelMax)) ? Number(input.fuelMax) : GTA_BULLI.fuelMax;
  const cargoMax = input && Number.isFinite(Number(input.cargoMax)) ? Number(input.cargoMax) : GTA_BULLI.cargoMax;
  const speedFactor = input && Number(input.speedFactor) > 0 ? Number(input.speedFactor) : 1;
  const fuelFactor = input && Number.isFinite(Number(input.fuelFactor)) ? Math.max(0, Number(input.fuelFactor)) : 1;
  const maxSpeed = GTA_BULLI.maxSpeed * speedFactor;
  const maxReverse = GTA_BULLI.maxReverse * speedFactor;
  st.fuel = Math.max(0, Math.min(fuelMax, Number(st.fuel) || 0));
  st.cargo = Math.max(0, Math.min(cargoMax, Math.floor(st.cargo || 0)));
  if (st.fuel <= 0) {
    st.speed *= Math.max(0, 1 - step * 2.4);
    if (Math.abs(st.speed) < 0.05) st.speed = 0;
  } else if (throttle > 0) {
    st.speed += throttle * 7.5 * speedFactor * step;
  } else if (throttle < 0) {
    st.speed += throttle * (st.speed > 0.4 ? 12 : 4.5) * step;
    if (st.speed < maxReverse) st.speed = maxReverse;
  } else {
    st.speed *= Math.max(0, 1 - step * 1.6);
    if (Math.abs(st.speed) < 0.04) st.speed = 0;
  }
  if (st.speed > maxSpeed) st.speed = maxSpeed;
  if (st.speed < maxReverse) st.speed = maxReverse;
  const steerAuthority = 1 / (1 + Math.max(0, Math.abs(st.speed) - 8) * 0.03);
  const targetSteer = steerIn * 0.55 * steerAuthority;
  st.steer += (targetSteer - st.steer) * Math.min(1, step * 10 + 0.001);
  const grip = Math.min(1, Math.abs(st.speed) / 3);
  st.yaw += st.steer * st.speed * 0.24 * grip * step * 3.2;
  if (st.fuel > 0 && (throttle !== 0 || Math.abs(st.speed) > 0.1)) {
    st.fuel = Math.max(0, st.fuel - (Math.abs(throttle) * 1.15 + Math.abs(st.speed) * 0.10) * step * fuelFactor);
  }
  st.x += Math.sin(st.yaw) * st.speed * step;
  st.z += Math.cos(st.yaw) * st.speed * step;
  st.wheelSpin += (st.speed * step) / GTA_BULLI.wheelR;
  return st;
}
function bulliRefuel(st, geld, fuelMaxCap) {
  const fuelMax = Number.isFinite(Number(fuelMaxCap)) && Number(fuelMaxCap) > 0 ? Number(fuelMaxCap) : GTA_BULLI.fuelMax;
  const money = Math.max(0, Math.floor(Number(geld) || 0));
  if (!st || st.fuel >= fuelMax) return { ok: false, geld: money, fuel: st ? st.fuel : 0, reason: 'voll' };
  if (money < GTA_BULLI.refuelCost) return { ok: false, geld: money, fuel: st.fuel, reason: 'geld' };
  st.fuel = fuelMax;
  st.emptyWarned = false;
  return { ok: true, geld: money - GTA_BULLI.refuelCost, fuel: st.fuel, reason: '' };
}
function bulliLoad(st, amount, cargoMaxCap) {
  const add = Math.max(0, Math.floor(Number(amount) || 0));
  const cargoMax = Number.isFinite(Number(cargoMaxCap)) && Number(cargoMaxCap) > 0 ? Number(cargoMaxCap) : GTA_BULLI.cargoMax;
  const room = cargoMax - Math.floor(st.cargo || 0);
  const taken = Math.min(room, add);
  st.cargo = Math.floor(st.cargo || 0) + taken;
  return taken;
}
function bulliUnload(st, geld, perCrateArg) {
  const units = Math.max(0, Math.floor(st.cargo || 0));
  const perCrate = Number(perCrateArg) > 0 ? Number(perCrateArg) : GTA_BULLI.cargoValue;
  const bonus = units * perCrate;
  st.cargo = 0;
  return { ok: units > 0, units, bonus, geld: Math.max(0, Math.floor(Number(geld) || 0)) + bonus };
}
function bulliNearPark(st) {
  return Math.hypot(st.x - GTA_PARK.x, st.z - GTA_PARK.z) <= GTA_PARK.r;
}
function weatherAdvance(current, roll) {
  const r = Math.max(0, Math.min(0.999, Number(roll) || 0));
  if (current === 'Regen') return r < 0.55 ? 'Bewölkt' : 'Regen';
  if (current === 'Bewölkt') return r < 0.38 ? 'Klar' : r < 0.72 ? 'Bewölkt' : 'Regen';
  return r < 0.58 ? 'Klar' : r < 0.85 ? 'Bewölkt' : 'Regen';
}
function weatherLook(kind) {
  if (kind === 'Regen') return { fogNear: 60, fogFar: 330, sunScale: 0.52, rain: 650 };
  if (kind === 'Bewölkt') return { fogNear: 150, fogFar: 620, sunScale: 0.78, rain: 0 };
  return { fogNear: 220, fogFar: 780, sunScale: 1, rain: 0 };
}
function npcSwing(phase, moving) {
  const p = Number(phase) || 0;
  const swing = moving ? 0.55 : 0.05;
  const s = Math.sin(p);
  return {
    legL: s * swing,
    legR: -s * swing,
    armL: -s * swing * 0.85,
    armR: s * swing * 0.85,
    bob: moving ? Math.abs(s) * 0.045 : 0,
    sway: moving ? 0 : Math.sin(p * 0.55) * 0.035
  };
}
function headingText(yaw) {
  const wrapped = Math.atan2(Math.sin(yaw), Math.cos(yaw));
  const deg = (((Math.PI - wrapped) * 180 / Math.PI) + 360) % 360;
  const names = ['Nord', 'Nordost', 'Ost', 'Südost', 'Süd', 'Südwest', 'West', 'Nordwest'];
  const idx = Math.floor(((deg + 22.5) % 360) / 45);
  return names[idx];
}
const DOORWAY_DEFS = [
  { id: 'bank', name: 'Sparkasse Hesepe', x: -19, z: 35.4, key: 'E', action: 'bank' },
  { id: 'baumarkt', name: 'Baumarkt', x: -5.5, z: 35.2, key: 'E', action: 'shop' },
  { id: 'nahversorger', name: 'Nahversorger', x: 8, z: 35.4, key: 'E', action: 'load' },
  { id: 'tankstelle', name: 'Tankstelle', x: 20, z: 29.4, key: 'E', action: 'fuel' },
  { id: 'privathaus', name: 'Privathaus', x: 11.8, z: 5.3, key: 'E', action: 'privat' }
];
function drawBrickPattern(g, w, h) {
  g.fillStyle = '#b3a28a'; g.fillRect(0, 0, w, h);
  const bh = Math.max(10, h / 14);
  const bw = Math.max(28, w / 7);
  for (let row = 0; row * bh < h; row++) {
    const off = (row % 2) * bw * 0.5;
    for (let col = -1; col * bw < w + bw; col++) {
      const tone = 118 + ((row * 7 + col * 3) % 5) * 9;
      g.fillStyle = `rgb(${tone + 34},${Math.max(52, tone - 38)},${Math.max(38, tone - 62)})`;
      g.fillRect(col * bw + off + 2, row * bh + 2, bw - 4, bh - 4);
    }
  }
}
function drawAsphaltPattern(g, w, h, road) {
  g.fillStyle = '#3d4043'; g.fillRect(0, 0, w, h);
  for (let i = 0; i < w * 1.6; i++) {
    const x = (i * 37) % w;
    const y = (i * 91) % h;
    g.fillStyle = i % 3 ? '#494d50' : '#313437';
    g.fillRect(x, y, 2, 2);
  }
  if (road) {
    g.fillStyle = '#e8e2cc';
    const y = h * 0.48;
    for (let x = 0; x < w; x += 64) g.fillRect(x, y, 34, 5);
  }
}
function drawTilesPattern(g, w, h) {
  g.fillStyle = '#a89f88'; g.fillRect(0, 0, w, h);
  const t = Math.max(24, w / 8);
  for (let y = 0; y < h; y += t) {
    for (let x = 0; x < w; x += t) {
      g.fillStyle = ((x + y) / t) % 2 ? '#cfc6ad' : '#c2b89d';
      g.fillRect(x + 2, y + 2, t - 4, t - 4);
    }
  }
}
function drawPlasterPattern(g, w, h, base) {
  g.fillStyle = base || '#d8cbb0'; g.fillRect(0, 0, w, h);
  for (let i = 0; i < 260; i++) {
    g.fillStyle = i % 4 ? 'rgba(120,104,78,0.10)' : 'rgba(255,248,228,0.10)';
    g.fillRect((i * 53) % w, (i * 97) % h, 5, 3);
  }
}
function drawGlassPattern(g, w, h) {
  const grad = g.createLinearGradient ? g.createLinearGradient(0, 0, w, h) : null;
  if (grad) { grad.addColorStop(0, '#7fa8b8'); grad.addColorStop(1, '#3d5a68'); }
  g.fillStyle = grad || '#5f8898'; g.fillRect(0, 0, w, h);
  g.strokeStyle = '#2c2f2c'; g.lineWidth = 7;
  const cols = 4;
  for (let i = 0; i <= cols; i++) { g.beginPath(); g.moveTo((w / cols) * i, 0); g.lineTo((w / cols) * i, h); g.stroke(); }
  g.beginPath(); g.moveTo(0, h * 0.5); g.lineTo(w, h * 0.5); g.stroke();
  g.fillStyle = 'rgba(255,226,160,0.35)'; g.fillRect(w * 0.08, h * 0.12, w * 0.2, h * 0.2);
}
function drawWoodPattern(g, w, h) {
  g.fillStyle = '#8a6a3d'; g.fillRect(0, 0, w, h);
  const ph = Math.max(16, h / 6);
  for (let y = 0; y < h; y += ph) {
    g.fillStyle = (y / ph) % 2 ? '#96754852' : '#7d5f36';
    g.fillStyle = (Math.floor(y / ph) % 2) ? '#967548' : '#7d5f36';
    g.fillRect(0, y + 2, w, ph - 4);
  }
}
function drawGrassPattern(g, w, h) {
  /*[[BODEN328-GRASS]] Mehrskaliges Gras aus boden-surface.js; Farben
     wie bisher (#5d7a44 Basis, #6b8a4f/#4c6838 Tupfer). */
  paintGrassPattern(g, w, h);
}
function drawSignPattern(g, w, h, text, bg, fg) {
  g.fillStyle = bg || '#3a332a'; g.fillRect(0, 0, w, h);
  g.strokeStyle = fg || '#f3e9cf'; g.lineWidth = Math.max(4, h * 0.06);
  g.strokeRect(8, 8, w - 16, h - 16);
  g.fillStyle = fg || '#f3e9cf';
  g.font = `800 ${Math.max(18, h * 0.42)}px "Red Hat Display", Arial, sans-serif`;
  g.textAlign = 'center'; g.textBaseline = 'middle';
  g.fillText(text, w / 2, h / 2 + 2, w - 28);
}
const GTA_TEXTURE_NAMES = ['brick', 'asphalt', 'road', 'tiles', 'plaster', 'plasterWarm', 'glass', 'wood', 'grass'];
/* gta-core-end */

/* r9-core-start:
   Radio-Modi, Aktionsklänge, Bulli-Ausbau, Landkreis-Förderung und
   Tageskonto als reine Regeln. Nur Zahlen und Listen, damit sie auch
   ohne Spielfenster geprüft werden können. */
const RADIO_STATIONS = [
  { id: 'aus', name: 'Radio Aus', short: 'Aus', banner: 'RADIO AUS · STUMM', bpm: 0, wave: 'sine', root: 0, filterHz: 0, scale: [], pattern: [], bass: [] },
  { id: 'lofi', name: 'Hesepe Lo-Fi FM', short: 'Lo-Fi', banner: 'HESEPE LO-FI FM · 98.4 MHz', bpm: 74, wave: 'triangle', root: 130.81, filterHz: 1800, scale: [0, 2, 4, 7, 9], pattern: [0, -1, 2, -1, 4, -1, 2, 1, 0, -1, 2, -1, 3, -1, 2, -1], bass: [0, 3, 4, 3] },
  { id: 'funk', name: 'Bramsche Dorf-Funk', short: 'Dorf-Funk', banner: 'BRAMSCHE DORF-FUNK · 102.6 MHz', bpm: 108, wave: 'square', root: 110, filterHz: 2400, scale: [0, 3, 5, 7, 10], pattern: [0, 0, -1, 2, -1, 3, 2, -1, 0, 0, -1, 4, 3, -1, 2, 1], bass: [0, 0, 3, 4] },
  { id: 'synth', name: 'Nachtschicht Synth', short: 'Synth', banner: 'NACHTSCHICHT SYNTH · 107.1 MHz', bpm: 90, wave: 'sawtooth', root: 98, filterHz: 900, scale: [0, 2, 3, 5, 7, 8, 10], pattern: [0, 0, 0, 0, 2, 2, 2, 2, 3, 3, 3, 3, 1, 1, 1, 1], bass: [0, 0, 3, 3] }
];
function radioBannerText(mode) {
  const i = Math.max(0, Math.min(3, Math.floor(Number(mode) || 0)));
  return RADIO_STATIONS[i].banner;
}
function radioStationName(mode) {
  const i = Math.max(0, Math.min(3, Math.floor(Number(mode) || 0)));
  return RADIO_STATIONS[i].name;
}
function radioNextMode(mode) {
  const i = Math.max(0, Math.min(3, Math.floor(Number(mode) || 0)));
  return (i + 1) % 4;
}
function radioModeGainFor(mode, soundOnFlag, musicVol) {
  const m = Math.floor(Number(mode) || 0);
  if (m <= 0 || !soundOnFlag) return 0;
  const v = Math.max(0, Math.min(100, Number(musicVol) || 0)) / 100;
  return Math.min(0.14, 0.14 * v);
}
const ACTION_SFX_KINDS = ['cooking', 'cleaning', 'paperwork', 'peeling', 'shop', 'pickup', 'refuel', 'portal'];
function actionSfxForStage(stageId) {
  if (stageId === 'food') return 'cooking';
  if (stageId === 'shower') return 'cleaning';
  if (stageId === 'register' || stageId === 'counsel') return 'paperwork';
  if (stageId === 'bed') return 'pickup';
  return null;
}
function strideLengthForSpeed(speed) {
  const s = Math.max(0, Number(speed) || 0);
  return Math.min(2.3, Math.max(1.2, 1.25 + s * 0.09));
}
function footSurfaceAt(z) {
  return Number(z) < 8.0 ? 'tile' : 'gravel';
}
const BULLI_UPGRADE_DEFS = {
  cargo: { name: 'Kofferraum', field: 'bulliCargoLv', costs: [90, 180, 320], caps: [3, 5, 7, 10] },
  tank: { name: 'Großer Tank', field: 'bulliTankLv', costs: [75, 150, 280], caps: [100, 130, 170, 220], savePct: [0, 25, 45, 60] },
  turbo: { name: 'Motor-Turbo', field: 'bulliTurboLv', costs: [110, 220, 380], speedPct: [0, 8, 16, 25] }
};
function bulliLvOf(kind, stateLike) {
  const def = BULLI_UPGRADE_DEFS[kind];
  if (!def || !stateLike) return 0;
  return Math.max(0, Math.min(3, Math.floor(Number(stateLike[def.field]) || 0)));
}
function bulliUpgradeCostFor(kind, lv) {
  const def = BULLI_UPGRADE_DEFS[kind];
  if (!def) return null;
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return l >= 3 ? null : def.costs[l];
}
function bulliCargoCapForLv(lv) {
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return BULLI_UPGRADE_DEFS.cargo.caps[l];
}
function bulliFuelCapForLv(lv) {
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return BULLI_UPGRADE_DEFS.tank.caps[l];
}
function bulliFuelUseFactorForLv(lv) {
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return 1 - BULLI_UPGRADE_DEFS.tank.savePct[l] / 100;
}
function bulliSpeedFactorForLv(lv) {
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return 1 + BULLI_UPGRADE_DEFS.turbo.speedPct[l] / 100;
}
function bulliCargoValueForLv(lv) {
  const l = Math.max(0, Math.min(3, Math.floor(Number(lv) || 0)));
  return Math.round(GTA_BULLI.cargoValue * (l >= 2 ? 1.15 : 1));
}
const GRANT_DEFS = [
  { id: 'g1', name: 'Grundförderung', short: 'Grundförderung', reqRuf: 65, effectText: '+15 % Einkommen' },
  { id: 'g2', name: 'Integrations-Siegel', short: 'Integrations-Siegel', reqRuf: 78, effectText: '-20 % Steuerlast' },
  { id: 'g3', name: 'Musterheim-Prestige', short: 'Musterheim-Prestige', reqRuf: 88, effectText: 'x1,25 Einkommen' }
];
function grantDefFor(id) {
  return GRANT_DEFS.find((d) => d.id === id) || null;
}
function grantEligibleFor(id, ctx) {
  const c = ctx || {};
  const ruf = Number(c.ruf) || 0;
  const tasks = Math.max(Number(c.tasks) || 0, Number(c.weekTasks) || 0);
  if (id === 'g1') return ruf >= 65 && tasks >= 3;
  if (id === 'g2') return ruf >= 78 && (Number(c.staffTotal) || 0) >= 2;
  if (id === 'g3') return ruf >= 88 && (Number(c.milestones) || 0) >= 5;
  return false;
}
function grantMultFor(grants) {
  const g = grants || {};
  let m = 1;
  if (g.g1) m *= 1.15;
  if (g.g3) m *= 1.25;
  return m;
}
function grantTaxFactorFor(grants) {
  return grants && grants.g2 ? 0.8 : 1;
}
function grantActiveNamesFor(grants) {
  const g = grants || {};
  const names = GRANT_DEFS.filter((d) => g[d.id]).map((d) => d.short);
  return names.length ? names.join(' · ') : 'keine';
}
function ledgerMakeEntry(input) {
  const i = input || {};
  const earned = Math.max(0, Math.floor(Number(i.earned) || 0));
  const spent = Math.max(0, Math.floor(Number(i.spent) || 0));
  const rufTrend = Math.round((Number(i.rufNow) || 0) - (Number(i.rufStart) || 0));
  return {
    day: Math.max(1, Math.floor(Number(i.day) || 1)),
    earned: earned,
    spent: spent,
    netto: earned - spent,
    rufTrend: rufTrend,
    foerderung: grantActiveNamesFor(i.grants)
  };
}
/* r9-core-end */

/* ultimate-core-start:
   Arbeits-Fluss, Bulli-Express, Bewohner-Wünsche und die 15-teilige
   Heim-Story als reine Regeln. Nur Zahlen und Listen, damit sie auch
   ohne Spielfenster geprüft werden können. */
const FLOW_CFG = { windowSec: 45, maxLevel: 5, bonusPerLevel: 0.10 };
function flowLevelForStreak(streak) {
  const s = Math.floor(Number(streak) || 0);
  return Math.max(1, Math.min(FLOW_CFG.maxLevel, s));
}
function flowBonusForLevel(level) {
  const l = Math.max(1, Math.min(FLOW_CFG.maxLevel, Math.floor(Number(level) || 1)));
  return (l - 1) * FLOW_CFG.bonusPerLevel;
}
function flowMultForLevel(level) {
  return 1 + flowBonusForLevel(level);
}
function flowNextStreak(prevStreak, prevAtSec, nowSec, windowSec) {
  const win = Number(windowSec) > 0 ? Number(windowSec) : FLOW_CFG.windowSec;
  const now = Number(nowSec) || 0;
  const prev = Number(prevAtSec);
  if (Number.isFinite(prev) && prev >= 0 && now - prev >= 0 && now - prev <= win) {
    return Math.max(1, Math.floor(Number(prevStreak) || 0)) + 1;
  }
  return 1;
}
const EXPRESS_CFG = { windowSec: 90, bonusPct: 25, ruf: 1 };
function expressBonusFor(baseBonusEUR, elapsedSec, windowSec) {
  const win = Number(windowSec) > 0 ? Number(windowSec) : EXPRESS_CFG.windowSec;
  const elapsed = Number(elapsedSec);
  if (!Number.isFinite(elapsed) || elapsed < 0 || elapsed > win) return 0;
  const base = Math.max(0, Math.floor(Number(baseBonusEUR) || 0));
  return Math.round(base * (EXPRESS_CFG.bonusPct / 100));
}
const MICRO_CFG = { intervalSec: 150, windowSec: 120, maxStreakBonus: 0.30, perStreak: 0.05 };
const MICRO_DEFS = [
  { id: 'kaffee', label: 'Kaffee bringen', station: 'food', stationLabel: 'Küche', eur: 18, ruf: 3 },
  { id: 'verband', label: 'Verband wechseln', station: 'shower', stationLabel: 'Duschen', eur: 24, ruf: 3 },
  { id: 'mahlzeit', label: 'Warme Mahlzeit', station: 'food', stationLabel: 'Küche', eur: 28, ruf: 4 },
  { id: 'beratung', label: 'Kurzes Gespräch', station: 'counsel', stationLabel: 'Beratung', eur: 32, ruf: 4 },
  { id: 'putzdienst', label: 'Sauber machen', station: 'shower', stationLabel: 'Duschen', eur: 38, ruf: 5 }
];
function microDefFor(id) {
  return MICRO_DEFS.find((d) => d.id === id) || null;
}
function microPickFor(index) {
  const i = Math.floor(Number(index) || 0);
  return MICRO_DEFS[((i % MICRO_DEFS.length) + MICRO_DEFS.length) % MICRO_DEFS.length];
}
function microMultForStreak(streak) {
  const s = Math.max(0, Math.floor(Number(streak) || 0));
  return 1 + Math.min(MICRO_CFG.maxStreakBonus, s * MICRO_CFG.perStreak);
}
function microRewardFor(def, streak) {
  if (!def) return { eur: 0, ruf: 0, mult: 1 };
  const mult = microMultForStreak(streak);
  return { eur: Math.round(def.eur * mult), ruf: def.ruf, mult };
}
const STORY_PRESTIGE_MULT = 1.15;
const STORY_CHAPTERS = [
  { id: 1, name: 'Ankommen in Hesepe' },
  { id: 2, name: 'Betten, Essen, Dusche' },
  { id: 3, name: 'Erste Steuerwoche' },
  { id: 4, name: 'Ruf im Dorf' },
  { id: 5, name: 'Team im Heim' },
  { id: 6, name: 'Bulli für Hesepe' },
  { id: 7, name: 'Landkreis-Förderung' },
  { id: 8, name: 'Musterheim' },
  { id: 9, name: 'Kasse klingelt' },
  { id: 10, name: 'Zwei Steuerwochen' },
  { id: 11, name: 'Radio auf der Landstraße' },
  { id: 12, name: 'Express schafft alles' },
  { id: 13, name: 'Im Arbeits-Fluss' },
  { id: 14, name: 'Helfer für die Bewohner' },
  { id: 15, name: 'Heim-Meister von Hesepe' }
];
function storyConditionFor(idx, ctx) {
  const c = ctx || {};
  switch (idx) {
    case 0: return (c.settled || 0) >= 1;
    case 1: return (c.stations || 0) >= 5;
    case 2: return (c.taxWeeks || 0) >= 1 || (c.weekNum || 1) >= 2;
    case 3: return (c.ruf || 0) >= 75;
    case 4: return (c.staffTotal || 0) >= 1 || (c.careLvl || 0) >= 1;
    case 5: return (c.bulliDeliveries || 0) >= 1;
    case 6: return !!(c.grants && (c.grants.g1 || c.grants.g2 || c.grants.g3));
    case 7: return (c.ruf || 0) >= 85;
    case 8: return (c.incrEarned || 0) >= 1500;
    case 9: return (c.taxWeeks || 0) >= 2;
    case 10: return !!c.radioHeard && (c.bulliDeliveries || 0) >= 2;
    case 11: return (c.expressDone || 0) >= 1;
    case 12: return (c.flowBest || 0) >= 3;
    case 13: return (c.microDone || 0) >= 3;
    case 14: return (c.microDone || 0) >= 8 && (c.expressDone || 0) >= 2 && (c.flowBest || 0) >= 5;
    default: return false;
  }
}
function storyMultForChapter(chapter) {
  const ch = Math.max(0, Math.min(15, Math.floor(Number(chapter) || 0)));
  return ch >= 15 ? STORY_PRESTIGE_MULT : 1;
}
/* ultimate-core-end */

/* r23-core-start:
   Gesucht-System, Heim-Ausbau und Himmelsklang als reine Regeln.
   Nur Zahlen und Listen, damit sie auch ohne Spielfenster geprüft
   werden können. Die Verdrahtung am Spiel steht weiter unten. */
const WANTED_CFG = {
  fine: [0, 15, 25, 40],
  decaySec: [0, 35, 45, 0],
  caughtFine: 40,
  caughtRuf: -6,
  recklessSpeed: 3.5,
  recklessDist: 2.6
};
function wantedClampStars(v) {
  return Math.max(0, Math.min(3, Math.floor(Number(v) || 0)));
}
function wantedFineForStars(stars) {
  return WANTED_CFG.fine[wantedClampStars(stars)] || 0;
}
function wantedDecayNeedSec(stars) {
  return WANTED_CFG.decaySec[wantedClampStars(stars)] || 0;
}
function wantedDecayStep(stars, calmT, dt) {
  const s = wantedClampStars(stars);
  const step = Math.max(0, Number(dt) || 0);
  if (s <= 0 || s >= 3) return { stars: s, calmT: 0 };
  const need = wantedDecayNeedSec(s);
  const calm = Math.max(0, Number(calmT) || 0) + step;
  if (need > 0 && calm >= need) return { stars: s - 1, calmT: 0 };
  return { stars: s, calmT: calm };
}
function wantedStarsText(stars) {
  const s = wantedClampStars(stars);
  const parts = [];
  for (let i = 0; i < 3; i++) parts.push(i < s ? '★' : '☆');
  return parts.join(' ');
}
const FACILITY_DEFS = [
  { id: 'solardach', name: 'Solardach', cost: 450, passivePerMin: 8, taxFactor: 0.75, desc: '−25 % Steuerlast · +8 €/min' },
  { id: 'sprachkurs', name: 'Sprachkurs-Raum', cost: 650, passivePerMin: 10, rufCap: 85, desc: '+10 €/min · Ruf erholt sich bis 85' },
  { id: 'garten', name: 'Gemeinschaftsgarten', cost: 520, passivePerMin: 6, needFactor: 0.7, desc: '−30 % Bedarfs-Verfall · +6 €/min' },
  { id: 'wallbox', name: 'Heim-Wallbox', cost: 780, passivePerMin: 5, desc: 'Bulli tankt an der Halle · +5 €/min' }
];
const FACILITY_ALIASES = {
  solardach: 'solardach', solar: 'solardach',
  sprachkurs: 'sprachkurs', 'sprachkurs-raum': 'sprachkurs', sprachraum: 'sprachkurs',
  garten: 'garten', gemeinschaftsgarten: 'garten',
  wallbox: 'wallbox', 'heim-wallbox': 'wallbox'
};
const WALLBOX_RATE = 4;
function facilityIdFor(id) {
  const key = String(id || '').toLowerCase();
  return FACILITY_ALIASES[key] || key;
}
function facilityDefFor(id) {
  const fid = facilityIdFor(id);
  return FACILITY_DEFS.find((d) => d.id === fid) || null;
}
function facilityOwnedFor(facilities, id) {
  return !!(facilities && facilities[facilityIdFor(id)]);
}
function facilityPassivePerMinFor(facilities) {
  let sum = 0;
  for (const d of FACILITY_DEFS) if (facilityOwnedFor(facilities, d.id)) sum += d.passivePerMin;
  return sum;
}
function facilityTaxFactorFor(facilities) {
  return facilityOwnedFor(facilities, 'solardach') ? 0.75 : 1;
}
function facilityNeedFactorFor(facilities) {
  return facilityOwnedFor(facilities, 'garten') ? 0.7 : 1;
}
function facilityRufCapFor(facilities) {
  return facilityOwnedFor(facilities, 'sprachkurs') ? 85 : 100;
}
function wallboxFuelStep(fuel, fuelCap, owned, parked, dt) {
  const cur = Math.max(0, Number(fuel) || 0);
  const cap = Math.max(cur, Number(fuelCap) || 0);
  if (!owned || !parked) return cur;
  return Math.min(cap, cur + WALLBOX_RATE * Math.max(0, Number(dt) || 0));
}
function isRecklessHit(speedAbs, dist) {
  return Math.abs(Number(speedAbs) || 0) >= WANTED_CFG.recklessSpeed
    && Math.abs(Number(dist) || 0) <= WANTED_CFG.recklessDist;
}
function clockHourForPhase(phase) {
  const p = ((Number(phase) || 0) % 1 + 1) % 1;
  return (p * 24 + 6) % 24;
}
function isBellHour(hour) {
  const h = Math.floor(Number(hour) || 0);
  return h === 12 || h === 18;
}
function sirenFreqForT(t) {
  const tt = Math.max(0, Number(t) || 0);
  return (tt % 0.76) < 0.38 ? 880 : 660;
}
function rainAudibleFor(kind, indoors) {
  return kind === 'Regen' && !indoors;
}
function celestialElevForPhase(phase) {
  const p = ((Number(phase) || 0) % 1 + 1) % 1;
  return Math.sin(p * Math.PI * 2);
}
/* r23-core-end */


function defaultState() {
  return {
    geld: 30,
    essen: 4,
    hygiene: 4,
    zufrieden: 70,
    settled: 0,
    residentsDone: 0,
    bedsUp: 0,
    kitchenLvl: 0,
    showerLvl: 0,
    helperLvl: 0,
    robotLvl: 0,
    speedLvl: 0,
    eventsDone: 0,
    ruf: 70,
    careLvl: 0,
    weekLeft: WEEK_SECONDS,
    weekNum: 1,
    mustHireCare: false,
    weekTasksDone: 0,
    peelerLv: 0,
    potatoActive: false,
    potatoPending: false,
    potatoTotal: 0,
    potatoPeeled: 0,
    hasBroom: false,
    hasGarlic: false,
    synTriggerCount: 0,
    synSinceVip: 0,
    synResolvedOnce: false,
    eisencodeActive: false,
    eisencodeLeft: 0,
    penalties: [],
    taxPapers: [],
    activeComplaints: [],
    privHausStufe: 0,
    privAutoStufe: 0,
    privSchaden: 0,
    stressStatus: 0,
    entzugTimer: 0,
    alkPeg: 0,
    alkToday: 0,
    zigToday: 0,
    zigStock: 0,
    smokeT: 0,
    smokeChain: 0,
    hangoverT: 0,
    seminarActive: false,
    seminarCheckins: 0,
    seminarLastDay: 0,
    dayNum: 1,
    dayT: 0,
    raubDoneDay: 0,
    skillPoints: 0,
    skills: {},
    needs: defaultNeeds(),
    essenceBonus: 0,
    essenceResolved: 0,
    essenceIgnored: 0,
    tanzResolved: 0,
    tanzIgnored: 0,
    essenceReviews: [
      { stars10: 35, timeSec: 0, text: 'Hermann: Essen warm, Betten sauber' },
      { stars10: 45, timeSec: 45, text: 'Priya: Musikstunden sind toll' },
      { stars10: 30, timeSec: 90, text: 'Sara: Dusche morgens zu voll' },
      { stars10: 40, timeSec: 150, text: 'Arjun: Beratung ruhig und klar' }
    ],
    messer: false,
    schlaeger: false,
    pistole: false,
    ammo: 0,
    weaponSlot: 0,
    schlagring: false,
    brecheisen: false,
    elektro: false,
    elektroCharge: 100,
    boxWins: 0,
    boxLosses: 0,
    combatBuys: 0,
    inventory: {
      kaffee: 0, verband: 0, benzin: 0, putz: 0, werkzeugset: 0,
      essenskiste: 0, besen: 0, knoblauch: 0, aktenordner: 0,
      bier: 0, wodka: 0, zig: 0, rasier: 0
    },
    razorCuts: 0, razorSession: 0, razorBleedT: 0, razorBleedStacks: 0, razorTremor: 0, razorScar: 0, razorBlood: 0,
    invBoostLeft: 0,
    playerDirtyTimer: 0,
    staff: { kueche: 0, putz: 0, sicherheit: 0, sach: 0 },
    milestoneMask: 0,
    trophyMask: 0,
    zoneVisitMask: 0,
    hesepeDiscoveryMask: 0,
    incrEarned: 0,
    incrStations: 0,
    incrDeliveries: 0,
    incrTaxWeeks: 0,
    demenzNext: 45,
    demenzActive: false,
    demenzLeft: 0,
    demenzPhase: 0,
    kotActive: false,
    kotNextIn: 90,
    kotSpawnT: 0,
    kotEmergencyT: 0,
    kotComplaintDone: false,
    kotPiles: [],
    bulliFuel: 70,
    bulliCargo: 0,
    bulliCargoLv: 0,
    bulliTankLv: 0,
    bulliTurboLv: 0,
    grants: { g1: false, g2: false, g3: false },
    flowBest: 0,
    expressDone: 0,
    bulliDeliveries: 0,
    microDone: 0,
    radioHeard: false,
    storyChapter: 0,
    wantedStars: 0,
    wantedCalmT: 0,
    facilities: { solardach: false, sprachkurs: false, garten: false, wallbox: false },
    westeActive: false,
    westeIdx: -1,
    westeCountdown: 0,
    westeNextIn: 210,
    bedSt: [0, 0, 0, 0, 0, 0, 0, 0],
    bedTm: [0, 0, 0, 0, 0, 0, 0, 0],
    bedXp: 0,
    bedIgnTotal: 0,
    bedBurnTotal: 0,
    bedQuest: 0,
    bedQuestIgn: 0,
    bedQuestBurnt: 0,
    bedQuestFlags: 0,
    bedEvent: 0,
    bedEventT: 0,
    bedSpreadT: 0,
    bedRng: 12345,
    mobMood: 0,
    mobGrudge: {},
    mobMembers: [],
    mobHotT: 999,
    mobChain: 0,
    mobLastX: 0,
    mobLastZ: 0,
    mobLastKind: -1,
    mobAtkCd: {},
    mobNextId: 1
  };
}

let S = defaultState();

function showSaveWarning() {
  const el = $('saveStatus');
  if (el) {
    el.textContent = 'Speichern nicht möglich';
    el.classList.add('warn');
  }
}

function loadState() {
  let parsed = null;
  try {
    const raw = localStorage.getItem(SAVE_KEY);
    if (raw) {
      parsed = JSON.parse(raw);
      S = { ...defaultState(), ...parsed };
    }
  } catch {
    showSaveWarning();
  }
  S.maxEssen = 10 + S.kitchenLvl * 5;
  S.maxHygiene = 10 + S.showerLvl * 5;
  S.essen = Math.min(S.essen, S.maxEssen);
  S.hygiene = Math.min(S.hygiene, S.maxHygiene);
  S.zufrieden = Math.max(0, Math.min(100, S.zufrieden));
  S.ruf = Math.max(0, Math.min(100, Math.round(S.ruf ?? 70)));
  S.playerDirtyTimer = Math.max(0, Math.min(3600, Number(S.playerDirtyTimer) || 0));
  if (!S.staff || typeof S.staff !== 'object') S.staff = { kueche: 0, putz: 0, sicherheit: 0, sach: 0 };
  for (const id of STAFF_IDS) S.staff[id] = Math.max(0, Math.min(3, Math.floor(S.staff[id] || 0)));
  S.milestoneMask = Math.floor(Number(S.milestoneMask) || 0) & 1023;
  S.trophyMask = normalizeTrophyMask(S.trophyMask);
  S.zoneVisitMask = normalizeZoneVisitMask(S.zoneVisitMask);
  S.hesepeDiscoveryMask = normalizeDiscoveryMask(S.hesepeDiscoveryMask);
  S.incrEarned = Math.max(0, Math.floor(S.incrEarned || 0));
  S.incrStations = Math.max(0, Math.floor(S.incrStations || 0));
  S.incrDeliveries = Math.max(0, Math.floor(S.incrDeliveries || 0));
  S.incrTaxWeeks = Math.max(0, Math.floor(S.incrTaxWeeks || 0));
  S.kotActive = !!S.kotActive;
  S.kotNextIn = Number(S.kotNextIn);
  if (!Number.isFinite(S.kotNextIn) || S.kotNextIn <= 0) S.kotNextIn = S.kotActive ? 0 : 70 + Math.random() * 40;
  S.kotNextIn = Math.max(0, Math.min(200, S.kotNextIn));
  S.kotSpawnT = Math.max(0, Math.min(30, Number(S.kotSpawnT) || 0));
  S.kotEmergencyT = Math.max(0, Math.min(3600, Number(S.kotEmergencyT) || 0));
  S.kotComplaintDone = !!S.kotComplaintDone;
  if (!Array.isArray(S.kotPiles)) S.kotPiles = [];
  S.kotPiles = S.kotPiles.filter((p) => p && Number.isFinite(Number(p.x)) && Number.isFinite(Number(p.z)))
    .map((p) => ({ x: Math.max(-13.5, Math.min(13.5, Number(p.x))), z: Math.max(-8, Math.min(8, Number(p.z))), age: Math.max(0, Math.min(3600, Number(p.age) || 0)) }))
    .slice(0, 6);
  if (!S.kotActive && S.kotPiles.length > 0) S.kotActive = true;
  if (S.kotActive && S.kotPiles.length === 0) { S.kotActive = false; S.kotNextIn = 70 + Math.random() * 40; }
  normalizeBedArsonState(); // Feature d-beds: Bett-Brand-Stand laden und klemmen
  S.demenzNext = Math.max(0, Number(S.demenzNext) || 0);
  S.demenzActive = !!S.demenzActive;
  S.demenzLeft = Math.max(0, Math.min(DEMENZ_LEFT_SEK, Number(S.demenzLeft) || 0));
  S.demenzPhase = Math.max(0, Math.min(2, Math.floor(S.demenzPhase || 0)));
  if (!S.demenzActive) S.demenzPhase = 0;
  if (!S.demenzActive && S.demenzNext <= 0) S.demenzNext = 45;
  S.bulliCargoLv = Math.max(0, Math.min(3, Math.floor(S.bulliCargoLv || 0)));
  S.bulliTankLv = Math.max(0, Math.min(3, Math.floor(S.bulliTankLv || 0)));
  S.bulliTurboLv = Math.max(0, Math.min(3, Math.floor(S.bulliTurboLv || 0)));
  if (!S.grants || typeof S.grants !== 'object') S.grants = { g1: false, g2: false, g3: false };
  S.grants = { g1: !!S.grants.g1, g2: !!S.grants.g2, g3: !!S.grants.g3 };
  S.flowBest = Math.max(0, Math.min(5, Math.floor(S.flowBest || 0)));
  S.expressDone = Math.max(0, Math.floor(S.expressDone || 0));
  S.bulliDeliveries = Math.max(0, Math.floor(S.bulliDeliveries || 0));
  S.microDone = Math.max(0, Math.floor(S.microDone || 0));
  S.radioHeard = !!S.radioHeard;
  S.storyChapter = Math.max(0, Math.min(15, Math.floor(S.storyChapter || 0)));
  S.wantedStars = wantedClampStars(S.wantedStars);
  S.wantedCalmT = Math.max(0, Number(S.wantedCalmT) || 0);
  if (!S.facilities || typeof S.facilities !== 'object') S.facilities = { solardach: false, sprachkurs: false, garten: false, wallbox: false };
  for (const d of FACILITY_DEFS) S.facilities[d.id] = !!S.facilities[d.id];
  if (!Array.isArray(S.penalties)) S.penalties = [];
  if (!Array.isArray(S.taxPapers)) S.taxPapers = [];
  if (!S.skills || typeof S.skills !== 'object') S.skills = {};
  S.skillPoints = Math.max(0, Math.floor(S.skillPoints || 0));
  S.privHausStufe = Math.max(0, Math.min(3, Math.floor(S.privHausStufe || 0)));
  S.privAutoStufe = Math.max(0, Math.min(3, Math.floor(S.privAutoStufe || 0)));
  S.privSchaden = Math.max(0, Math.floor(S.privSchaden || 0));
  S.bankLoan = Math.max(0, Math.floor(Number(S.bankLoan) || 0));
  S.stressStatus = Math.max(0, Math.min(3, Math.floor(S.stressStatus || 0)));
  S.entzugTimer = Math.max(0, Number(S.entzugTimer) || 0);
  subClampState(); // Substanz (Chunk 1): Pegel/Vorrat klemmen, Altstand -> 0
  razorClampState(); // Razor (Chunk 2): Schnitte/Blutung klemmen, Altstand -> 0
  S.seminarActive = !!S.seminarActive;
  S.seminarCheckins = Math.max(0, Math.floor(S.seminarCheckins || 0));
  S.seminarLastDay = Math.max(0, Math.floor(S.seminarLastDay || 0));
  S.dayNum = Math.max(1, Math.floor(S.dayNum || 1));
  S.dayT = Math.max(0, Math.min(WEB_TAG_SEK, Number(S.dayT) || 0));
  S.raubDoneDay = Math.max(0, Math.floor(S.raubDoneDay || 0));
  S.weekTasksDone = Math.max(0, Math.floor(S.weekTasksDone || 0));
  S.peelerLv = Math.max(0, Math.min(5, Math.floor(S.peelerLv || 0)));
  S.potatoActive = !!S.potatoActive;
  S.potatoPending = !!S.potatoPending;
  S.potatoTotal = Math.max(0, Math.floor(S.potatoTotal || 0));
  S.potatoPeeled = Math.max(0, Math.min(S.potatoTotal, Math.floor(S.potatoPeeled || 0)));
  S.hasBroom = !!S.hasBroom;
  S.hasGarlic = !!S.hasGarlic;
  S.synTriggerCount = Math.max(0, Math.floor(S.synTriggerCount || 0));
  S.synSinceVip = Math.max(0, Math.floor(S.synSinceVip || 0));
  S.synResolvedOnce = !!S.synResolvedOnce;
  S.eisencodeActive = false; // ein Besuch haelt keinen Neustart aus
  S.eisencodeLeft = 0;
  S.messer = !!S.messer;
  S.schlaeger = !!S.schlaeger;
  S.pistole = !!S.pistole;
  S.ammo = Math.max(0, Math.min(6, Math.floor(S.ammo || 0)));
  S.weaponSlot = Math.max(0, Math.min(7, Math.floor(S.weaponSlot || 0)));
  if (!weaponOwned(S.weaponSlot)) S.weaponSlot = 0;
  S.schlagring = !!S.schlagring; // COMBAT-EXPANSION: Slots 5..7 + Ladung/Zaehler
  S.brecheisen = !!S.brecheisen;
  S.elektro = !!S.elektro;
  S.elektroCharge = Math.max(0, Math.min(100, Math.floor(Number(S.elektroCharge) || 0)));
  if (!S.elektro && S.elektroCharge === 0) S.elektroCharge = 100;
  S.boxWins = Math.max(0, Math.floor(S.boxWins || 0));
  S.boxLosses = Math.max(0, Math.floor(S.boxLosses || 0));
  S.combatBuys = Math.max(0, Math.floor(S.combatBuys || 0));
  if (!S.inventory || typeof S.inventory !== 'object') S.inventory = defaultState().inventory;
  for (const key of Object.keys(defaultState().inventory)) {
    S.inventory[key] = Math.max(0, Math.min(99, Math.floor(S.inventory[key] || 0)));
  }
  if (S.hasBroom) S.inventory.besen = Math.max(1, S.inventory.besen);
  if (S.hasGarlic) S.inventory.knoblauch = Math.max(1, S.inventory.knoblauch);
  S.invBoostLeft = 0; // ein Boost haelt keinen Neustart aus
  if (!Array.isArray(S.activeComplaints)) S.activeComplaints = [];
  S.activeComplaints = S.activeComplaints
    .filter((c) => c && typeof c.name === 'string')
    .map((c) => ({ name: c.name, anzeige: !!c.anzeige }));
  const hadComplaintsKey = !!parsed && Object.prototype.hasOwnProperty.call(parsed, 'activeComplaints');
  if (!hadComplaintsKey && parsed) {
    for (const p of S.taxPapers) {
      const n = Math.max(0, Math.floor(p.complaints || 0));
      for (let i = 0; i < n; i++) S.activeComplaints.push({ name: p.name, anzeige: i > 0 });
    }
  }
  { // Need-Pyramide + Essence leer-/altstand-sicher nachziehen
    const dn = defaultNeeds();
    const src = (S.needs && typeof S.needs === 'object') ? S.needs : {};
    S.needs = {};
    for (const d of NEED_DEFS) {
      const v = Number(src[d.id]);
      S.needs[d.id] = Number.isFinite(v) ? Math.max(0, Math.min(100, v)) : dn[d.id];
    }
    const b = Number(S.essenceBonus) || 0;
    S.essenceBonus = Math.max(-0.9, Math.min(0.6, b));
    S.essenceResolved = Math.max(0, Math.floor(S.essenceResolved || 0));
    S.essenceIgnored = Math.max(0, Math.floor(S.essenceIgnored || 0));
    S.tanzResolved = Math.max(0, Math.floor(S.tanzResolved || 0));
    S.tanzIgnored = Math.max(0, Math.floor(S.tanzIgnored || 0));
    if (!Array.isArray(S.essenceReviews)) S.essenceReviews = [];
    S.essenceReviews = S.essenceReviews
      .filter((r) => r && typeof r.text === 'string')
      .map((r) => ({
        stars10: Math.max(10, Math.min(50, Math.round(Number(r.stars10) || 30))),
        timeSec: Math.max(0, Math.floor(Number(r.timeSec) || 0)),
        text: String(r.text).slice(0, 44)
      }))
      .slice(-4);
    if (!S.essenceReviews.length) S.essenceReviews = defaultState().essenceReviews;
  }
  if (!(S.weekLeft > 0)) S.weekLeft = WEEK_SECONDS;
  S.westeActive = !!S.westeActive;
  S.westeIdx = Math.max(-1, Math.floor(S.westeIdx || 0));
  if (!S.westeActive) S.westeIdx = -1;
  S.westeCountdown = Math.max(0, Math.min(25, Number(S.westeCountdown) || 0));
  S.westeNextIn = Math.max(5, Math.min(300, Number(S.westeNextIn) || 210));
  S.mobMood = Number.isFinite(Number(S.mobMood)) ? Math.max(0, Math.min(100, Number(S.mobMood))) : 0;
  if (!S.mobGrudge || typeof S.mobGrudge !== 'object' || Array.isArray(S.mobGrudge)) S.mobGrudge = {};
  for (const key of Object.keys(S.mobGrudge)) { const v = Number(S.mobGrudge[key]); S.mobGrudge[key] = Number.isFinite(v) ? Math.max(0, Math.min(100, v)) : 0; }
  if (!Array.isArray(S.mobMembers)) S.mobMembers = [];
  S.mobMembers = [...new Set(S.mobMembers.map((v) => Math.floor(Number(v))).filter((v) => Number.isFinite(v) && v >= 0))].slice(0, 10);
  if (S.mobMood < 25) S.mobMembers = []; // Stufe RUHIG traegt keine Phantom-Meute
  S.mobHotT = Number.isFinite(Number(S.mobHotT)) ? Math.max(0, Math.min(999, Number(S.mobHotT))) : 999;
  S.mobChain = Math.max(0, Math.min(12, Math.floor(Number(S.mobChain) || 0)));
  S.mobLastX = Number.isFinite(Number(S.mobLastX)) ? Math.max(-60, Math.min(60, Number(S.mobLastX))) : 0;
  S.mobLastZ = Number.isFinite(Number(S.mobLastZ)) ? Math.max(-60, Math.min(60, Number(S.mobLastZ))) : 0;
  S.mobLastKind = Math.max(-1, Math.min(6, Math.floor(Number(S.mobLastKind ?? -1))));
  if (!S.mobAtkCd || typeof S.mobAtkCd !== 'object' || Array.isArray(S.mobAtkCd)) S.mobAtkCd = {};
  for (const key of Object.keys(S.mobAtkCd)) { const v = Number(S.mobAtkCd[key]); S.mobAtkCd[key] = Number.isFinite(v) ? Math.max(0, Math.min(3, v)) : 0; }
  S.mobNextId = Math.max(1, Math.floor(Number(S.mobNextId) || 1));
  const taxParams = new URLSearchParams(window.location.search);
  if (taxParams.has('taxAuditNow')) S.weekLeft = 3;
  else if (taxParams.has('taxTest')) S.weekLeft = 6;
}

function saveState() {
  try {
    try { S.activeComplaints = complaints.map((c) => ({ name: c.name, anzeige: !!c.anzeige })); } catch { /* Runtime noch nicht initialisiert */ }
    localStorage.setItem(SAVE_KEY, JSON.stringify(S));
    try { saveLedger(); } catch { /* Tageskonto ist optional */ }
    const el = $('saveStatus');
    if (el && !el.classList.contains('warn')) el.textContent = 'Gespeichert';
  } catch {
    showSaveWarning();
  }
}


// Live-Zugriff auf den Incremental-Kern: Multiplikator, passive Rate,
// Meilenstein-Pruefung und Zaehler fuer verdientes Geld (Deltas der
// Kasse, damit jede Gutschrift zaehlt - auch die alten Wege).
let lastGeldSeen = null;
function milestoneMult() {
  return milestoneMultiplierForCount(milestoneCountForMask(S.milestoneMask));
}
function staffPassiveRawLive() {
  return staffPassiveRawFor(S.staff, S.ruf);
}
function staffPassivePerMin() {
  return staffPassiveRawLive() * milestoneMult() * grantMult() * storyMult() + facilityPassivePerMin();
}
function incrCtx() {
  return {
    geld: S.geld, ruf: S.ruf,
    incrEarned: S.incrEarned || 0, incrStations: S.incrStations || 0,
    incrDeliveries: S.incrDeliveries || 0, incrTaxWeeks: S.incrTaxWeeks || 0,
    careLvl: S.careLvl || 0, staff: S.staff
  };
}
function checkMilestones() {
  const ctx = incrCtx();
  let newly = 0;
  for (let i = 0; i < 10; i++) {
    if (S.milestoneMask & (1 << i)) continue;
    if (!milestoneConditionFor(i, ctx)) continue;
    S.milestoneMask |= (1 << i);
    newly++;
    const cnt = milestoneCountForMask(S.milestoneMask);
    toast(`Meilenstein ${cnt}/10: ${MILESTONE_NAMES[i]} – dauerhaft +5 % Einkommen (jetzt x${milestoneMult().toFixed(2)}).`, 'gold');
    spawnFloater(`Meilenstein ${cnt}/10`, 'pos');
    playTone('buy');
    console.log(`[milestone] unlocked idx=${i} count=${cnt} mult=${milestoneMult().toFixed(2)} geld=${S.geld} ruf=${S.ruf}`);
  }
  if (newly > 0) { saveState(); updateHUD(); }
  return newly;
}
function trackEarned() {
  if (lastGeldSeen === null) { lastGeldSeen = S.geld; return; }
  const delta = S.geld - lastGeldSeen;
  if (delta > 0) S.incrEarned = (S.incrEarned || 0) + delta;
  ledgerTrackDelta(delta);
  lastGeldSeen = S.geld;
}

const capacity = () => 2 + S.bedsUp;
const foodInterval = () => Math.max(3, 12 / (1 + S.kitchenLvl * 0.7) / (hasSkill('b1') ? 1.2 : 1) / (hasSkill('b3') ? 1.2 : 1));
const hygieneInterval = () => Math.max(3.5, 15 / (1 + S.showerLvl * 0.7) / (hasSkill('b2') ? 1.2 : 1));
const playerSpeed = () => 5.4 * (1 + S.speedLvl * 0.12) * (hasSkill('b4') ? 1.15 : 1) * ((S.invBoostLeft || 0) > 0 ? 1.35 : 1) * subSpeedFactorWeb(); // Substanz: Kippe/Kater
const rufFactor = () => 0.6 + (Math.max(0, Math.min(100, S.ruf ?? 70)) / 100) * 0.8;
const payoutForResident = () => Math.round((45 + S.settled * 6) * (0.8 + S.zufrieden / 200) * rufFactor() * (hasSkill('w3') ? 1.15 : 1) * (hasSkill('w4') ? 1.1 : 1) * (hasSkill('b5') ? 1.2 : 1) * milestoneMult() * grantMult() * storyMult() * flowMultNow());
const eur = (n) => `${Math.round(n).toLocaleString('de-DE')} €`;

const UPGRADES = [
  { id: 'bedsUp', name: 'Bett kaufen', desc: '+1 Platz im Heim', base: 80, growth: 1.65, max: 6, apply: () => updateBeds() },
  { id: 'kitchenLvl', name: 'Küche verbessern', desc: 'Essen kommt schneller', base: 60, growth: 1.8, max: 6, apply: () => { S.maxEssen = 10 + S.kitchenLvl * 5; } },
  { id: 'showerLvl', name: 'Duschen verbessern', desc: 'Hygiene kommt schneller', base: 60, growth: 1.8, max: 6, apply: () => { S.maxHygiene = 10 + S.showerLvl * 5; } },
  { id: 'helperLvl', name: 'Helfer einstellen', desc: 'Erledigt Aufgaben automatisch', base: 150, growth: 2.0, max: 3, apply: () => syncAutomations() },
  { id: 'careLvl', name: 'Betreuer einstellen', desc: 'Erledigt Steuerpapiere (Zuweisung im Steuer-Panel)', base: 90, growth: 1.8, max: 3, apply: () => syncCaregivers() },
  { id: 'robotLvl', name: 'Roboter kaufen', desc: 'Automatisiert Produktion stark', base: 450, growth: 2.2, max: 3, apply: () => syncAutomations() },
  { id: 'speedLvl', name: 'Schnelle Schuhe', desc: 'Du läufst schneller', base: 50, growth: 1.6, max: 5 }
];

const upgradeCost = (u) => Math.ceil(u.base * Math.pow(u.growth, S[u.id]));

// 8-Slot-Arsenal (Spiegel der PS2-Regeln + COMBAT-EXPANSION): 0 Faust immer,
// 1 Messer und 2 Schläger im Baumarkt, 3 Pistole (F schießt, 6 Schuss),
// 4 Knoblauch aus der Küche (Stink-Hieb), 5 Schlagring, 6 Brecheisen und
// 7 Elektroschocker bei Waffen-Willi (Ostwand) oder im Baumarkt-Shop.
// Eindringlinge: vertreiben mit Besen/Knoblauch (E halten) oder mit
// Gewalt (Nahkampf/Schuss) - dann Gegenwehr, Blut und Leiche.
const WEAPON_NAMES = ['Faust', 'Messer', 'Schläger', 'Pistole', 'Knoblauch', 'Schlagring', 'Brecheisen', 'Elektroschocker'];
const PREIS_MESSER = 25;
const PREIS_SCHLAEGER = 40;
const MAG_SIZE = 6;
const PREIS_PISTOLE = 120;
const PREIS_MUNITION = 12;
const PREIS_SCHLAGRING = 35;
const PREIS_BRECHEISEN = 55;
const PREIS_ELEKTRO = 80;

// Item-Inventar (Spiegel der PS2-Fassung): 9 zaehlbare Items.
// Besen/Knoblauch sind Werkzeuge (kein Verbrauch); uebrige werden
// beim Benutzen verbraucht. Zaehler stehen im Spielstand (S).
const INV_ITEMS = [
  { id: 'kaffee', name: 'Kaffee', desc: '15 s Sprint-Tempo (Boost läuft im Panel)', color: 0x96643c },
  { id: 'verband', name: 'Verbandskasten', desc: '+8 Ruf, beruhigt die älteste Beschwerde', color: 0xd23c32 },
  { id: 'benzin', name: 'Benzinkanister', desc: 'Zur Tankstelle gebracht: +10 €', color: 0xe68228 },
  { id: 'putz', name: 'Putzmittel', desc: 'Hygiene +3', color: 0x5a8cc8 },
  { id: 'werkzeugset', name: 'Werkzeugset', desc: '+1 Skillpunkt für die Reparatur', color: 0x8c8c91 },
  { id: 'essenskiste', name: 'Essenskiste', desc: 'Essen +3', color: 0x50a05a },
  { id: 'besen', name: 'Besen', desc: 'Werkzeug: fegt sauber (Hygiene +1)', tool: true, color: 0xbfa05a },
  { id: 'knoblauch', name: 'Knoblauch', desc: 'Werkzeug: schreckt Eindringlinge ab', tool: true, color: 0xf0ebd8 },
  { id: 'aktenordner', name: 'Aktenordner', desc: 'Erledigt eine fehlerhafte Akte', color: 0xd6b25c },
  { id: 'bier', name: 'Bier trinken', desc: 'Kanal 1,2 s: Pegel +18', color: 0xd8a028 },
  { id: 'wodka', name: 'Wodka trinken', desc: 'Kanal 2,0 s: Pegel +45', color: 0xcfd8dc },
  { id: 'zig', name: 'Kippe rauchen', desc: 'Schachtel öffnen oder Kippe rauchen (Kanal 1,6 s)', color: 0xb8b0a0 },
  { id: 'rasier', name: 'Ritzen (halten)', desc: 'Werkzeug: X halten = 0,9-s-Kanal, −6 HP, Blutung – kein Verbrauch', tool: true, color: 0xc8ccd4 }
];
const invCountOf = (id) => Math.max(0, Math.floor((S.inventory && S.inventory[id]) || 0));
const invTotal = () => INV_ITEMS.reduce((sum, it) => sum + invCountOf(it.id), 0);
function invSyncTools() {
  if (!S.inventory) S.inventory = defaultState().inventory;
  if (S.hasBroom) S.inventory.besen = Math.max(1, S.inventory.besen);
  if (S.hasGarlic) S.inventory.knoblauch = Math.max(1, S.inventory.knoblauch);
}
function useInvItem(id) {
  const def = INV_ITEMS.find((it) => it.id === id);
  if (!def) return;
  invSyncTools();
  if (id === 'bier' || id === 'wodka' || id === 'zig') { useSubstanceItem(id); return; }
  if (id === 'rasier') { useRazorItem(); return; }
  if (invCountOf(id) <= 0) {
    toast(`${def.name} ist nicht im Inventar. Sammle Würfel in der Halle.`, 'bad');
    playTone('bad');
    return;
  }
  let used = true;
  let msg = '';
  if (id === 'kaffee') {
    S.inventory[id] -= 1;
    S.invBoostLeft = 15;
    msg = 'Kaffee getrunken: 15 s schneller. ';
  } else if (id === 'verband') {
    S.inventory[id] -= 1;
    razorStopBleed(); // Razor: Verband stoppt die Blutung sofort
    S.ruf = Math.max(0, Math.min(100, S.ruf + 8));
    if (complaints.length > 0) complaints.splice(0, 1);
    msg = 'Verband angelegt: +8 Ruf, Beschwerde beruhigt. ';
  } else if (id === 'benzin') {
    S.inventory[id] -= 1;
    S.geld += 10;
    msg = 'Benzinkanister abgegeben: +10 €. ';
  } else if (id === 'putz') {
    S.inventory[id] -= 1;
    S.hygiene = Math.min(S.maxHygiene || 10, S.hygiene + 3);
    msg = 'Sauber geputzt: Hygiene +3. ';
  } else if (id === 'werkzeugset') {
    S.inventory[id] -= 1;
    S.skillPoints = Math.max(0, Math.floor(S.skillPoints || 0)) + 1;
    msg = 'Reparatur fertig: +1 Skillpunkt. ';
  } else if (id === 'essenskiste') {
    S.inventory[id] -= 1;
    S.essen = Math.min(S.maxEssen || 10, S.essen + 3);
    msg = 'Essenskiste geöffnet: Essen +3. ';
  } else if (id === 'besen') {
    S.hasBroom = true;
    S.hygiene = Math.min(S.maxHygiene || 10, S.hygiene + 1);
    msg = 'Alles gefegt: Hygiene +1. ';
  } else if (id === 'knoblauch') {
    S.hasGarlic = true;
    msg = 'Knoblauch bereit: Geruch schreckt ab. ';
  } else if (id === 'aktenordner') {
    const entry = (S.taxPapers || []).find((p) => p.paper === 'fehlerhaft');
    if (!entry) {
      used = false;
      msg = 'Keine fehlerhafte Akte offen. ';
    } else {
      S.inventory[id] -= 1;
      entry.paper = 'erledigt';
      msg = `Akte ${entry.name} erledigt. `;
    }
  }
  toast(msg + `Noch ${invCountOf(id)}× ${def.name}.`, used ? 'ok' : 'bad');
  playTone(used ? 'ok' : 'bad');
  console.log(`[inv] use item=${id} used=${used ? 1 : 0} left=${invCountOf(id)} geld=${S.geld} ruf=${S.ruf}`);
  if (used) saveState();
  updateHUD();
}
let invPanelSig = '';
function invSignature() {
  return INV_ITEMS.map((it) => `${it.id}:${invCountOf(it.id)}`).join('|')
    + `|boost:${Math.ceil(S.invBoostLeft || 0)}|w:${S.messer ? 1 : 0}${S.schlaeger ? 1 : 0}${S.pistole ? 1 : 0}${S.schlagring ? 1 : 0}${S.brecheisen ? 1 : 0}${S.elektro ? 1 : 0}${S.elektroCharge || 0}|a:${S.ammo || 0}|s:${S.weaponSlot || 0}|sub:${Math.round(S.alkPeg || 0)}:${S.zigStock || 0}:${Math.ceil(S.smokeT || 0)}:${Math.ceil(S.hangoverT || 0)}:${S.smokeChain || 0}|raz:${S.razorCuts || 0}:${S.razorSession || 0}:${Math.ceil(S.razorTremor || 0)}:${S.razorBlood || 0}:${Math.ceil(S.razorBleedT || 0)}`;
}
function renderInventory() {
  const rows = $('invRows');
  if (!rows) return;
  invSyncTools();
  rows.innerHTML = '';
  const wLine = document.createElement('div');
  wLine.className = 'invweapons';
  wLine.textContent = `Waffen: Faust ja · Messer ${S.messer ? 'ja' : 'nein'} · Schläger ${S.schlaeger ? 'ja' : 'nein'} · Pistole ${S.pistole ? 'ja' : 'nein'} · Schlagring ${S.schlagring ? 'ja' : 'nein'} · Brecheisen ${S.brecheisen ? 'ja' : 'nein'} · Schocker ${S.elektro ? 'ja' : 'nein'} (${S.elektroCharge || 0}%) · Munition ${S.ammo || 0}/${MAG_SIZE} · Waffe: ${WEAPON_NAMES[S.weaponSlot || 0]}`
    + ((S.invBoostLeft || 0) > 0 ? ` · Kaffee-Boost ${Math.ceil(S.invBoostLeft)} s` : '');
  rows.appendChild(wLine);
  for (const def of INV_ITEMS) {
    const n = invCountOf(def.id);
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'invitem';
    btn.disabled = def.id === 'zig' ? (n <= 0 && (S.zigStock || 0) <= 0) : n <= 0;
    btn.title = def.desc;
    const hex = `#${def.color.toString(16).padStart(6, '0')}`;
    btn.style.borderLeftColor = hex;
    const label = def.id === 'zig' ? ((S.zigStock || 0) > 0 ? 'Kippe rauchen' : 'Zigaretten öffnen') : def.name;
    const countTxt = def.id === 'zig' ? `×${n} · Vorrat ${S.zigStock || 0}` : `×${n}`;
    btn.innerHTML = `<b>${label} <span class="count">${countTxt}</span></b><span>${def.desc}${def.tool ? ' · Werkzeug, bleibt' : ''}</span>`;
    btn.setAttribute('aria-label', `${def.name} benutzen, ${n} vorhanden`);
    if (def.id === 'rasier') { // Razor: Halte-Button (X-Taste geht auch) statt Klick
      btn.addEventListener('pointerdown', (e) => { e.preventDefault(); razorBtnHeld = true; razorTryStart(true); });
      const rel = () => { razorBtnHeld = false; };
      btn.addEventListener('pointerup', rel);
      btn.addEventListener('pointerleave', rel);
      btn.addEventListener('pointercancel', rel);
    } else {
      btn.addEventListener('click', () => useInvItem(def.id));
    }
    rows.appendChild(btn);
  }
  const info = $('invHeadInfo');
  if (info) info.textContent = `${invTotal()} Items`;
  const chip = $('invToggleBtn');
  if (chip) chip.textContent = `Inventar (${invTotal()})`;
}
// Sammelbare Farb-Würfel in der Halle (Respawn nach 120 s).
const INV_PICKUP_SPOTS = [
  { id: 'kaffee', x: 9.4, z: -3.0 },
  { id: 'verband', x: 9.0, z: 2.0 },
  { id: 'benzin', x: 1.9, z: -4.5 },
  { id: 'putz', x: 8.4, z: -0.5 },
  { id: 'werkzeugset', x: -1.3, z: -4.5 },
  { id: 'essenskiste', x: 0.0, z: 5.2 },
  { id: 'aktenordner', x: -8.0, z: 2.0 },
  { id: 'knoblauch', x: 6.8, z: -3.0 },
  { id: 'rasier', x: 12.2, z: 1.8, respawn: 240 }
];
const invPickups = [];
// COMBAT-EXPANSION: Waffen-Willi-Stand (Nordwand) + Boxring (Westwand).
// COMBAT-EXPANSION: Waffen-Willi-Shop-Panel (dynamisches DOM).
function buildWaffenPanel() {
  if (williPanelEl) return williPanelEl;
  const el = document.createElement('div');
  el.id = 'combatShopPanel';
  el.style.cssText = 'position:fixed;right:12px;top:120px;z-index:60;width:270px;max-width:86vw;background:rgba(18,16,12,0.96);color:#f5ead2;border:2px solid #c9a227;border-radius:10px;padding:10px 12px;box-shadow:0 8px 30px rgba(0,0,0,0.5);font:14px system-ui,sans-serif;display:none;';
  document.body.appendChild(el);
  williPanelEl = el;
  return el;
}
function toggleWaffenPanel(force) {
  const el = buildWaffenPanel();
  const show = force !== undefined ? force : el.style.display === 'none';
  el.style.display = show ? 'block' : 'none';
  if (show) refreshWaffenPanel();
  console.log(`[combat] willi panel ${show ? 'open' : 'close'}`);
  return show;
}
function williPanelIsOpen() { return !!williPanelEl && williPanelEl.style.display === 'block'; } // INTEGRATION: die E-Kette respektiert den offenen Laden
function refreshWaffenPanel() {
  if (!williPanelEl) return;
  const el = williPanelEl;
  el.innerHTML = '';
  const h = document.createElement('div');
  h.innerHTML = '<b style="color:#ffd75e">Waffen-Willi – Schießbude</b><div>Keine Rückgabe. Amt sieht weg.</div>';
  el.appendChild(h);
  const xBtn = document.createElement('button'); // INTEGRATION: Schliessen per Button (ausser X-Taste)
  xBtn.type = 'button';
  xBtn.textContent = '✕ Schließen (X)';
  xBtn.style.cssText = 'float:right;font:inherit;font-weight:700;padding:2px 8px;border-radius:6px;border:2px solid #c9a227;background:#3a2c10;color:#ffd75e;cursor:pointer;';
  xBtn.addEventListener('click', () => toggleWaffenPanel(false));
  el.appendChild(xBtn);
  const g = document.createElement('div');
  g.textContent = `Geld: ${eur(S.geld)} · ${WEAPON_NAMES[S.weaponSlot]} in der Hand · Ladung ${S.elektroCharge || 0}%`;
  g.style.margin = '6px 0';
  el.appendChild(g);
  for (const slot of [1, 2, 3, 5, 6, 7]) {
    const owned = weaponOwned(slot);
    const isAmmo = slot === 3 && owned;
    const price = isAmmo ? PREIS_MUNITION : combatPriceFor(slot);
    const row = document.createElement('div');
    row.style.cssText = 'display:flex;justify-content:space-between;align-items:center;gap:8px;margin:6px 0;';
    const lab = document.createElement('span');
    lab.textContent = isAmmo ? `Munition ${S.ammo}/${MAG_SIZE}` : WEAPON_NAMES[slot];
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.textContent = owned && !isAmmo ? 'Im Inventar' : eur(price);
    btn.disabled = (owned && !isAmmo) || (isAmmo && S.ammo >= MAG_SIZE) || S.geld < price;
    btn.addEventListener('click', () => buyCombatWeapon(slot));
    row.appendChild(lab);
    row.appendChild(btn);
    el.appendChild(row);
  }
  const f = document.createElement('div');
  f.textContent = 'Schließen: E an Willi oder X';
  f.style.color = '#b8ab8a';
  f.style.fontSize = '12px';
  el.appendChild(f);
}
function buyCombatWeapon(slot) {
  const r = shopTryBuy({ geld: S.geld, ammo: S.ammo, ownedMask: combatMaskFromS() }, slot);
  if (!r.ok) {
    toast(r.reason === 1 ? 'Geld reicht nicht – Willi bleibt freundlich.'
      : r.reason === 2 ? `${WEAPON_NAMES[slot]} ist schon im Inventar.`
        : 'Nicht im Verkauf.', 'bad');
    playTone('bad');
    console.log(`[combat] willi buy denied slot=${slot} reason=${r.reason}`);
    return;
  }
  S.geld = r.geldAfter;
  S.ammo = r.ammoAfter;
  combatApplyMask(r.ownedAfter);
  if (slot === 7) S.elektroCharge = 100;
  S.combatBuys = (S.combatBuys || 0) + 1;
  S.weaponSlot = slot;
  toast(`${WEAPON_NAMES[slot]} gekauft – gleich in der Hand. Quittung kommt im Müll an.`, 'gold');
  playTone('buy');
  console.log(`[combat] willi buy slot=${slot} geld=${S.geld} buys=${S.combatBuys}`);
  saveState();
  updateWeaponView();
  updateHUD();
  renderWeaponBar();
  refreshWaffenPanel();
}

function buildWaffenStand() {
  const g = new THREE.Group();
  g.position.set(WILLI_POS.x, FLOOR_Y, WILLI_POS.z);
  g.rotation.y = Math.PI; // INTEGRATION: Theke zeigt von der Nordwand in den Hof (-z)
  box(g, 3.2, 1.1, 0.7, 0x7a5832, 0, 0.55, 0); // Theke
  box(g, 3.4, 2.9, 0.2, 0x96603c, 0, 1.45, -0.85); // Rueckwand
  box(g, 3.7, 0.16, 2.1, 0xa83c2c, 0, 2.95, -0.35); // Dach
  cyl(g, 0.07, 0.07, 2.9, 0x5a4028, -1.6, 1.45, 0.55);
  cyl(g, 0.07, 0.07, 2.9, 0x5a4028, 1.6, 1.45, 0.55);
  const cv = document.createElement('canvas');
  cv.width = 512; cv.height = 128;
  const cx2 = cv.getContext('2d');
  cx2.fillStyle = '#ffc425';
  cx2.fillRect(0, 0, 512, 128);
  cx2.fillStyle = '#2a180a';
  cx2.font = 'bold 58px system-ui, sans-serif';
  cx2.textAlign = 'center';
  cx2.fillText('WAFFEN-WILLI', 256, 62);
  cx2.font = 'bold 32px system-ui, sans-serif';
  cx2.fillStyle = '#781e14';
  cx2.fillText('SCHIESSBUDE · KEINE RÜCKGABE', 256, 108);
  const tex = new THREE.CanvasTexture(cv);
  const sign = new THREE.Mesh(new THREE.PlaneGeometry(3.1, 0.78), new THREE.MeshBasicMaterial({ map: tex }));
  sign.position.set(0, 2.55, 0.68);
  g.add(sign);
  const neon = new THREE.Mesh(new THREE.BoxGeometry(3.3, 0.06, 0.06), new THREE.MeshBasicMaterial({ color: 0xff5a3c }));
  neon.position.set(0, 2.18, 0.62);
  g.add(neon);
  // Ausgestellte Waffen auf der Theke: Messer, Schlaeger, Ring, Hebel, Schocker
  box(g, 0.44, 0.05, 0.07, 0xd6dce4, -1.1, 1.16, 0.1);
  const bat = cyl(g, 0.035, 0.05, 0.6, 0xba864a, -0.45, 1.18, 0.1);
  bat.rotation.z = Math.PI / 2;
  box(g, 0.2, 0.1, 0.12, 0x3a3c44, 0.25, 1.16, 0.1);
  box(g, 0.64, 0.05, 0.06, 0x7e828a, 0.8, 1.17, 0.1);
  box(g, 0.28, 0.12, 0.14, 0xe8b62a, 1.3, 1.16, 0.1);
  box(g, 0.7, 0.7, 0.7, 0x8c6e40, -2.05, 0.35, 0.2); // Kisten
  box(g, 0.6, 0.6, 0.6, 0x6a5430, -2.05, 1.05, 0.2);
  box(g, 0.64, 0.6, 0.64, 0x8c6e40, 2.05, 0.3, 0.1);
  // Haendler hinter der Theke
  const h = new THREE.Group();
  h.position.set(0.3, 0, -0.58);
  cyl(h, 0.16, 0.19, 0.9, 0x343640, -0.14, 0.45, 0);
  cyl(h, 0.16, 0.19, 0.9, 0x343640, 0.16, 0.45, 0);
  box(h, 0.62, 0.72, 0.34, 0x425c3a, 0, 1.24, 0);
  const head = new THREE.Mesh(new THREE.SphereGeometry(0.21, 14, 12), mat(0xd8aa80));
  head.position.set(0, 1.78, 0);
  h.add(head);
  cyl(h, 0.22, 0.23, 0.12, 0xa83c2c, 0, 1.95, 0);
  const armR = cyl(h, 0.07, 0.08, 0.62, 0x425c3a, 0.45, 1.32, 0.28);
  armR.rotation.x = 1.1;
  const armL = cyl(h, 0.07, 0.08, 0.62, 0x425c3a, -0.45, 1.25, 0.05);
  armL.rotation.z = 0.25;
  g.add(h);
  g.traverse((o) => { if (o.isMesh) { o.castShadow = true; o.receiveShadow = true; } });
  scene.add(g);
  // Boxring-Ecke: Matte, Pfosten, Seile, Galgen + Sandsack
  const r = new THREE.Group();
  r.position.set(RING_POS.x, FLOOR_Y, RING_POS.z);
  const mat1 = new THREE.Mesh(new THREE.BoxGeometry(3.6, 0.08, 3.6), mat(0x5c626e));
  mat1.position.y = 0.04;
  mat1.receiveShadow = true;
  r.add(mat1);
  for (const [px, pz] of [[-1.6, -1.6], [1.6, -1.6], [-1.6, 1.6], [1.6, 1.6]]) {
    cyl(r, 0.08, 0.08, 2.2, 0x6e342c, px, 1.1, pz);
  }
  for (const rh of [0.95, 1.55]) {
    box(r, 3.3, 0.06, 0.06, 0xbe3c34, 0, rh, 1.6);
    box(r, 3.3, 0.06, 0.06, 0xbe3c34, 0, rh, -1.6);
    box(r, 0.06, 0.06, 3.3, 0xbe3c34, -1.6, rh, 0);
    box(r, 0.06, 0.06, 3.3, 0xbe3c34, 1.6, rh, 0);
  }
  cyl(r, 0.06, 0.06, 1.3, 0x463c30, 1.35, 2.05, 1.35).rotation.z = Math.PI / 2;
  cyl(r, 0.26, 0.30, 1.1, 0x8c543c, 0.95, 1.25, 1.35);
  scene.add(r);
  console.log(`[combat] stand built willi=${WILLI_POS.x},${WILLI_POS.z} ring=${RING_POS.x},${RING_POS.z}`);
}

function buildInvPickups() {
  for (const spot of INV_PICKUP_SPOTS) {
    const def = INV_ITEMS.find((it) => it.id === spot.id);
    const mesh = new THREE.Mesh(
      new THREE.BoxGeometry(0.5, 0.5, 0.5),
      new THREE.MeshLambertMaterial({ color: def ? def.color : 0xffffff })
    );
    mesh.position.set(spot.x, FLOOR_Y + 0.42, spot.z);
    mesh.rotation.y = 0.6;
    scene.add(mesh);
    invPickups.push({ id: spot.id, x: spot.x, z: spot.z, respawn: spot.respawn || 120, mesh, taken: false, respawnT: 0 });
  }
}
function updateInvPickups(dt) {
  for (const p of invPickups) {
    if (p.taken) {
      p.respawnT -= dt;
      if (p.respawnT <= 0) {
        p.taken = false;
        p.mesh.visible = true;
        console.log(`[inv] pickup respawn item=${p.id}`);
      }
      continue;
    }
    p.mesh.rotation.y += dt * 1.6;
    p.mesh.position.y = FLOOR_Y + 0.42 + Math.sin(elapsedGlobal * 2.4 + p.x) * 0.07;
    if (distTo(player, p.x, p.z) <= 1.45) {
      p.taken = true;
      p.respawnT = p.respawn || 120;
      p.mesh.visible = false;
      if (!S.inventory) S.inventory = defaultState().inventory;
      S.inventory[p.id] = Math.min(99, invCountOf(p.id) + 1);
      if (p.id === 'knoblauch') S.hasGarlic = true;
      const def = INV_ITEMS.find((it) => it.id === p.id);
      toast(`${def ? def.name : p.id} aufgenommen (×${invCountOf(p.id)}). Taste I = Inventar.`, 'ok');
      playTone('ok');
      console.log(`[inv] pickup item=${p.id} count=${invCountOf(p.id)}`);
      saveState();
      updateHUD();
    }
  }
}
let weaponKick = 0;
let playerHp = 100;
let playerHurtT = 0;

// COMBAT-EXPANSION Live-Zustand (Box/Messer/Shop; Spiegel PS2).
const combatLive = {
  stamina: 100, comboIdx: 0, gapT: 99, guard: false, guardEdgeT: 99,
  dodgeT: 0, counterT: 0, swingT: 0, lastKind: 0,
  playerBleedStacks: 0, playerBleedT: 0,
  bout: { active: false, mode: 'box', obj: null, actT: 0, seed: 1 }
};
let mouseGuard = false; // Rechtsklick halten = Guard (neben Shift)
let williPanelEl = null;
const WILLI_POS = { x: 5.2, z: 6.3 }; // INTEGRATION: Nordwand Ost (Ostwand bei (12.2,2.0) lag in der Dusche (12.3,1.4)); Theke zeigt in den Hof
const RING_POS = { x: -11.3, z: 1.25 }; // INTEGRATION: Westwand Mitte (NW-Ecke (-11.8,5.8) lag auf der Polizeitheke (-11,5.3) und klaute den Polizeipunkt; Betten z=-5.8/-2.6 bleiben frei)
function combatMaskFromS() { return combatOwnedMask(S); }
function combatApplyMask(mask) {
  S.messer = !!(mask & (1 << 1));
  S.schlaeger = !!(mask & (1 << 2));
  if (mask & (1 << 3)) S.pistole = true;
  if (mask & (1 << 4)) S.hasGarlic = true;
  S.schlagring = !!(mask & (1 << 5));
  S.brecheisen = !!(mask & (1 << 6));
  S.elektro = !!(mask & (1 << 7));
}
function combatHitLabel(slot, kindIdx, parried, guardBroken, mode) {
  const punches = ['Jab', 'Cross', 'Haken', 'Uppercut'];
  if (parried) return mode === 'knife' ? 'Klinge pariert – Funken!' : 'Block pariert!';
  if (guardBroken) return 'Block gebrochen!';
  if (slot === 1) return kindIdx === 1 ? 'Aufgeschlitzt' : 'Gestochen';
  if (slot === 7) return 'Schock – betäubt';
  if (slot === 4) return 'Stink-Hieb';
  if (slot === 6) return 'Brecheisen-Schlag';
  if (slot === 5) return `Ring-${punches[kindIdx] || 'Jab'}`;
  if (slot === 0) return punches[kindIdx] || 'Jab';
  return 'Geschlagen';
}
function combatPlayerKo() {
  playerHp = 100;
  if (combatLive.bout.active) {
    combatLive.bout.active = false;
    combatLive.bout.obj = null;
    S.boxLosses = (S.boxLosses || 0) + 1;
  }
  combatLive.playerBleedStacks = 0;
  combatLive.playerBleedT = 0;
  S.geld = Math.max(0, S.geld - 10);
  player.position.set(0, FLOOR_Y, 5.4);
  viewYaw = Math.PI;
  viewPitch = 0;
  if (channel) channel = null;
  try { mobCalmWeb(40, 25, 'KO'); } catch { /* Meute folgt spaeter */ } // INTEGRATION: KO beruhigt auch die Meute (wie mobPlayerKoWeb)
  toast('Zusammengeschlagen: 10 EUR Strafe & zurück zum Eingang.', 'bad');
  playTone('bad');
  console.log('[combat] player ko penalty=10 checkpoint=entrance');
  saveState();
}
function endCombatBout(won) {
  const b = combatLive.bout;
  if (!b.active) return;
  const obj = b.obj;
  const mode = b.mode;
  b.active = false;
  b.obj = null;
  combatLive.playerBleedStacks = 0;
  combatLive.playerBleedT = 0;
  combatLive.comboIdx = 0;
  combatLive.gapT = 99;
  combatLive.counterT = 0;
  if (obj && obj.userData) {
    const u = obj.userData;
    u.boxGuardT = 0;
    u.bleedStacks = 0;
    u.bleed = 0;
    u.stunT = 0;
    u.aggro = 0;
    if ((u.hp || 0) < 40) u.hp = 40; // steht aequivalent wieder auf
  }
  if (won) {
    S.boxWins = (S.boxWins || 0) + 1;
    S.geld += 15;
    toast(mode === 'knife'
      ? 'Messerduell gewonnen: Amt zahlt 15 €. Er steht gleich wieder auf.'
      : 'Boxkampf gewonnen: Gegner k.o., Amt zahlt 15 €. Er steht gleich wieder auf.', 'gold');
  } else {
    S.boxLosses = (S.boxLosses || 0) + 1;
    toast('Kampf abgebrochen: kein Preis, Akte bleibt offen.', 'bad');
  }
  playTone(won ? 'buy' : 'bad');
  console.log(`[combat] bout end won=${won ? 1 : 0} mode=${mode} wins=${S.boxWins} losses=${S.boxLosses} geld=${S.geld}`);
  saveState();
  updateHUD();
}
function startCombatBout() {
  let best = null;
  let bestD = 4.5;
  const considerBout = (obj) => {
    if (!obj || !obj.userData || obj.userData.dead) return;
    if (obj === westeObj) return; // INTEGRATION: Traeger der Sprengweste boxt nicht
    const d = distTo(player, obj.position.x, obj.position.z);
    if (d < bestD) { bestD = d; best = obj; }
  };
  if (resident) considerBout(resident.obj);
  for (const p of settledPeople) considerBout(p);
  if (!best) {
    toast('Kein Bewohner am Ring. Erst jemanden einziehen lassen.', 'bad');
    playTone('bad');
    return;
  }
  const u = best.userData;
  if (u.hp === undefined) u.hp = 100;
  u.fighterKind = 'resident';
  u.boxStam = 100;
  u.boxGuardT = 0;
  u.bleedStacks = 0;
  u.stunT = 0;
  u.aggro = 0;
  combatLive.bout.active = true;
  combatLive.bout.mode = S.weaponSlot === 1 ? 'knife' : 'box';
  combatLive.bout.obj = best;
  combatLive.bout.actT = 1.0;
  combatLive.bout.seed = 1;
  combatLive.comboIdx = 0;
  combatLive.gapT = 99;
  combatLive.counterT = 0;
  combatLive.dodgeT = 0;
  combatLive.playerBleedStacks = 0;
  combatLive.playerBleedT = 0;
  toast(combatLive.bout.mode === 'knife'
    ? 'Messerstecherei im Hof! F = Stich, schnell doppelt = Schnitt. Shift = Block/parieren.'
    : 'Hinterhof-Boxkampf! F = Schlagkette im Takt. Shift = Guard, Alt = Ausweichen.', 'gold');
  console.log(`[combat] bout start mode=${combatLive.bout.mode} dist=${bestD.toFixed(1)}`);
  playTone('ok');
}
function tryWaffenStandInteract() {
  if (distTo(player, WILLI_POS.x, WILLI_POS.z) > 2.6) return false;
  toggleWaffenPanel();
  return true;
}
function tryCombatRingInteract() {
  if (distTo(player, RING_POS.x, RING_POS.z) > 2.4) return false;
  if (combatLive.bout.active) { endCombatBout(false); return true; }
  if (S.weaponSlot === 3) {
    toast('Pistole bleibt im Holster. Faust (1), Messer (2) oder Schlagring (6) wählen.', 'bad');
    playTone('bad');
    return true;
  }
  startCombatBout();
  return true;
}
// Schuss, Blut, Leichen (Spiegel der PS2-Fassung, Laufzeit-Zustand)
const bloodMarks = [];
const corpses = [];
function weaponOwned(slot) {
  return slot === 0 || (slot === 1 && !!S.messer) || (slot === 2 && !!S.schlaeger)
    || (slot === 3 && !!S.pistole) || (slot === 4 && !!S.hasGarlic)
    || (slot === 5 && !!S.schlagring) || (slot === 6 && !!S.brecheisen)
    || (slot === 7 && !!S.elektro);
}

// === COMBAT-EXPANSION BEGIN (reine Logik, Spiegel zu gta_combat_expansion.h) ===
// Keine THREE-/DOM-/S-Referenzen: nur Parameter, damit Node-Tests die
// Regeln isoliert pruefen koennen. Trefferarten: blunt/scharf/Stink/Strom.
const COMBAT_DEFS = [
  { name: 'Faust', price: 0, hitKind: 'blunt', scareAdd: 14 },
  { name: 'Messer', price: 25, hitKind: 'sharp', scareAdd: 26 },
  { name: 'Schläger', price: 40, hitKind: 'blunt', scareAdd: 30 },
  { name: 'Pistole', price: 120, hitKind: 'blunt', scareAdd: 0 },
  { name: 'Knoblauch', price: 0, hitKind: 'stink', scareAdd: 22 },
  { name: 'Schlagring', price: 35, hitKind: 'blunt', scareAdd: 16 },
  { name: 'Brecheisen', price: 55, hitKind: 'blunt', scareAdd: 34 },
  { name: 'Elektroschocker', price: 80, hitKind: 'spark', scareAdd: 10 }
];
function combatPriceFor(slot) {
  const d = COMBAT_DEFS[slot];
  return d ? d.price : 0;
}
function boxingPunchFor(comboIdx) {
  const chain = [0, 1, 2, 3, 1, 2]; // Jab, Cross, Hook, Uppercut, Cross, Hook
  const i = ((comboIdx % 6) + 6) % 6;
  return chain[i];
}
function comboQuality(dtSinceLast) {
  if (dtSinceLast <= 0.55) return 2; // perfekt
  if (dtSinceLast <= 1.10) return 1; // gut
  return 0; // zu spaet: Kette reisst
}
function staminaFactor(stam01) {
  const v = Math.max(0, Math.min(1, stam01));
  return 0.55 + 0.45 * v;
}
function staminaStep(stamina, dt, blocking) {
  const s = stamina + (blocking ? 6 : 14) * Math.max(0, dt);
  return Math.max(0, Math.min(100, s));
}
function boxingDamage(punch, stam01, quality, ring) {
  const base = [7, 10, 14, 18][punch] || 7;
  let d = base * staminaFactor(stam01); // Web-Skalierung im Resolve (x1.6)
  if (quality === 2) d *= 1.35;
  else if (quality === 0) d *= 0.70;
  if (ring) d *= 1.30;
  return d * 1.6;
}
function knifeKindFor(dtSinceLastSwing) {
  return dtSinceLastSwing < 0.50 ? 1 : 0; // 0 Stich, 1 Schnitt
}
function bleedAddStacks(stacks, add) {
  return Math.max(0, Math.min(5, (stacks || 0) + add));
}
function bleedDps(stacks) {
  return stacks > 0 ? 2.2 * stacks : 2.0;
}
function bleedSeconds(stacks) {
  return stacks > 0 ? 6 + 2 * stacks : 0;
}
function elektroStep(charge, dt, fired) {
  let c = charge || 0;
  if (fired) c -= 25;
  else c += Math.floor(4 * Math.max(0, dt));
  return Math.max(0, Math.min(100, c));
}
function npcBoxAction(seed, stam01, dist) {
  if (dist > 1.9) return 'idle';
  const s = ((seed % 10) + 10) % 10;
  const st = Math.max(0, Math.min(1, stam01));
  if (st < 0.20) return s < 6 ? 'block' : 'dodge';
  if (s < 3) return 'jab';
  if (s < 5) return 'cross';
  if (s < 7) return 'block';
  if (s < 8) return 'dodge';
  return st > 0.50 ? 'heavy' : 'cross';
}
function npcActCooldown(act) {
  if (act === 'jab') return 0.80;
  if (act === 'cross') return 1.05;
  if (act === 'heavy') return 1.30;
  if (act === 'block') return 0.90;
  if (act === 'dodge') return 0.70;
  return 0.40;
}
function combatResolve(slot, kindIdx, stamina, quality, dist, targetGuarding, parryWindow) {
  const def = COMBAT_DEFS[slot];
  const r = { dmg: 0, push: 0, stamCost: 0, cooldown: 0.3, range: 1.9, bleedAdd: 0, stunSec: 0, hitKind: def ? def.hitKind : 'blunt', scareAdd: def ? def.scareAdd : 14, whiff: true, parried: false, guardBroken: false };
  if (!def || slot === 3) return r;
  const stam01 = stamina / 100;
  if (slot === 0 || slot === 5) {
    const punch = Math.max(0, Math.min(3, kindIdx || 0));
    const ring = slot === 5;
    r.dmg = boxingDamage(punch, stam01, quality, ring);
    r.range = [2.0, 1.9, 1.8, 1.7][punch];
    r.stamCost = (punch === 0 ? 6 : punch === 1 ? 9 : punch === 2 ? 13 : 17) * (ring ? 0.7 : 1);
    r.cooldown = [0.30, 0.38, 0.48, 0.62][punch] * (stam01 < 0.15 ? 1.35 : 1);
    r.push = punch === 3 ? 0.95 : punch === 2 ? 0.75 : 0.45;
  } else if (slot === 1) {
    if (kindIdx === 1) { r.dmg = 34 * staminaFactor(stam01); r.range = 2.0; r.stamCost = 9; r.cooldown = 0.48; r.bleedAdd = 2; r.push = 0.3; }
    else { r.dmg = 28 * staminaFactor(stam01); r.range = 1.95; r.stamCost = 5; r.cooldown = 0.30; r.bleedAdd = 1; r.push = 0.18; } // Chunk 3: Stich-Basis 14 (Web x2 wie Schnitt 34=17x2; PS2 12->14)
  } else if (slot === 2) {
    r.dmg = 30 * staminaFactor(stam01); r.range = 2.0; r.stamCost = 11; r.cooldown = 0.55; r.push = 0.95;
  } else if (slot === 4) {
    r.dmg = 10; r.range = 1.95; r.stamCost = 4; r.cooldown = 0.50; r.push = 0.65;
  } else if (slot === 6) {
    r.dmg = 42 * staminaFactor(stam01); r.range = 2.0; r.stamCost = 15; r.cooldown = 0.68; r.push = 1.1;
  } else if (slot === 7) {
    r.dmg = 8; r.range = 1.95; r.stamCost = 3; r.cooldown = 0.45; r.push = 0.15; r.stunSec = 1.3;
  }
  if (dist > r.range) return r;
  r.whiff = false;
  if (targetGuarding && slot !== 7) {
    if (parryWindow) { r.dmg = 0; r.push = 0.1; r.parried = true; }
    else if (slot === 6) { r.dmg *= 0.70; r.push *= 1.3; r.guardBroken = true; }
    else { r.dmg *= 0.35; r.push *= 0.5; if (slot === 1) r.bleedAdd = 0; }
  }
  return r;
}
function shopTryBuy(state, slot) {
  const r = { ok: false, reason: 3, geldAfter: state.geld, ammoAfter: state.ammo, ownedAfter: state.ownedMask };
  if (slot < 0 || slot > 7 || slot === 0 || slot === 4) return r;
  const owned = (state.ownedMask & (1 << slot)) !== 0;
  if (slot === 3 && owned) {
    if (state.ammo >= 6) { r.reason = 2; return r; }
    if (state.geld < 12) { r.reason = 1; return r; }
    r.ok = true; r.reason = 0; r.geldAfter = state.geld - 12; r.ammoAfter = 6;
    return r;
  }
  if (owned) { r.reason = 2; return r; }
  const price = combatPriceFor(slot);
  if (state.geld < price) { r.reason = 1; return r; }
  r.ok = true; r.reason = 0; r.geldAfter = state.geld - price;
  r.ownedAfter = state.ownedMask | (1 << slot);
  if (slot === 3) r.ammoAfter = 6;
  return r;
}
function combatOwnedMask(s) {
  let m = 1;
  if (s.messer) m |= 1 << 1;
  if (s.schlaeger) m |= 1 << 2;
  if (s.pistole) m |= 1 << 3;
  if (s.hasGarlic) m |= 1 << 4;
  if (s.schlagring) m |= 1 << 5;
  if (s.brecheisen) m |= 1 << 6;
  if (s.elektro) m |= 1 << 7;
  return m;
}
// === COMBAT-EXPANSION END ===
function selectWeaponSlot(slot) {
  if (!weaponOwned(slot)) {
    toast(slot === 1
      ? `Slot leer: Messer im Baumarkt kaufen (${eur(PREIS_MESSER)}, Shop unten).`
      : slot === 2
        ? `Slot leer: Schläger im Baumarkt kaufen (${eur(PREIS_SCHLAEGER)}, Shop unten).`
        : slot === 3
        ? `Slot leer: Pistole im Baumarkt kaufen (${eur(PREIS_PISTOLE)}, Shop unten).`
          : slot === 4
            ? 'Slot leer: Knoblauch in der Küche aufnehmen (E).'
            : slot === 5
              ? `Slot leer: Schlagring bei Waffen-Willi kaufen (${eur(PREIS_SCHLAGRING)}, Ostwand).`
              : slot === 6
                ? `Slot leer: Brecheisen bei Waffen-Willi kaufen (${eur(PREIS_BRECHEISEN)}, Ostwand).`
                : `Slot leer: Elektroschocker bei Waffen-Willi kaufen (${eur(PREIS_ELEKTRO)}, Ostwand).`, 'bad');
    playTone('bad');
    return;
  }
  weaponKick = 1;
  if (S.weaponSlot !== slot) {
    S.weaponSlot = slot;
    toast(`Waffe: ${WEAPON_NAMES[slot]} (Taste ${slot + 1})`, 'ok');
    saveState();
  }
  updateWeaponView();
  updateHUD();
}
function buyBaumarktWeapon(slot) {
  const name = WEAPON_NAMES[slot];
  // Pistole: einmal kaufen, danach Munition (6 Schuss) nachfüllen.
  if (slot === 3 && S.pistole) {
    if (S.ammo >= MAG_SIZE) {
      toast(`Magazin voll (${MAG_SIZE}/${MAG_SIZE}).`, 'bad');
      playTone('bad');
      return;
    }
    if (S.geld < PREIS_MUNITION) {
      toast(`Munition kostet ${eur(PREIS_MUNITION)}. Geld reicht nicht.`, 'bad');
      playTone('bad');
      return;
    }
    S.geld -= PREIS_MUNITION;
    S.ammo = MAG_SIZE;
    toast(`Pistole nachgeladen: ${MAG_SIZE} Schuss.`, 'gold');
    playTone('buy');
    saveState();
    updateHUD();
    return;
  }
  const price = combatPriceFor(slot); // COMBAT-EXPANSION: eine Preistabelle
  if (weaponOwned(slot)) {
    toast(`${name} ist schon im Inventar.`, 'bad');
    playTone('bad');
    return;
  }
  if (S.geld < price) {
    toast(`${name} kostet ${eur(price)}. Geld reicht nicht.`, 'bad');
    playTone('bad');
    return;
  }
  S.geld -= price;
  if (slot === 1) S.messer = true;
  else if (slot === 2) S.schlaeger = true;
  else if (slot === 5) S.schlagring = true;
  else if (slot === 6) S.brecheisen = true;
  else if (slot === 7) { S.elektro = true; S.elektroCharge = 100; }
  else { S.pistole = true; S.ammo = MAG_SIZE; }
  S.combatBuys = (S.combatBuys || 0) + 1;
  S.weaponSlot = slot;
  toast(`${name} im Laden gekauft – gleich in der Hand. Quittung kommt im Müll an.`, 'gold');
  console.log(`[combat] buy slot=${slot} geld=${S.geld} buys=${S.combatBuys}`);
  playTone('buy');
  saveState();
  updateWeaponView();
  updateHUD();
}
// Glas-Slotleiste oben rechts: aktiv in Gold, eigene Slots hell,
// leere Slots gedimmt, dazu die aktive Waffe (Pistole mit Munition).
let weaponBarEl = null;
let weaponBarSig = '';
function renderWeaponBar() {
  if (!weaponBarEl) return;
  const sig = [S.weaponSlot, S.messer ? 1 : 0, S.schlaeger ? 1 : 0, S.pistole ? 1 : 0, S.hasGarlic ? 1 : 0, S.schlagring ? 1 : 0, S.brecheisen ? 1 : 0, S.elektro ? 1 : 0, S.elektroCharge || 0, S.ammo, S.geld, Math.round(playerHp), Math.round(combatLive.stamina), combatLive.bout.active ? 1 : 0].join('|'); // COMBAT-EXPANSION
  if (sig === weaponBarSig) return;
  weaponBarSig = sig;
  weaponBarEl.innerHTML = '';
  WEAPON_NAMES.forEach((name, i) => {
    const b = document.createElement('button');
    b.type = 'button';
    b.textContent = `${i + 1} ${name}`;
    const active = i === S.weaponSlot;
    const owned = weaponOwned(i);
    b.style.cssText = 'background:none;border:none;cursor:pointer;padding:2px 3px;font:inherit;'
      + `color:${active ? '#ffd75e' : owned ? '#f5f5f5' : '#8a8f98'};`
      + `font-weight:${active ? '800' : '600'};${active ? 'text-decoration:underline;' : ''}`;
    b.addEventListener('click', () => selectWeaponSlot(i));
    weaponBarEl.appendChild(b);
  });
  const cur = document.createElement('span');
  cur.textContent = `· ${WEAPON_NAMES[S.weaponSlot]}${S.weaponSlot === 3 && S.pistole ? ` ${S.ammo}/${MAG_SIZE}` : S.weaponSlot === 7 && S.elektro ? ` ${S.elektroCharge || 0}%` : ''} · HP ${Math.max(0, Math.round(playerHp))}${combatLive.bout.active || S.weaponSlot === 0 || S.weaponSlot === 5 ? ` · Ausdauer ${Math.round(combatLive.stamina)}` : ''}${combatLive.bout.active ? ' · KAMPF!' : ''}`; // COMBAT-EXPANSION
  cur.style.cssText = 'color:#ffd75e;font-weight:700;';
  weaponBarEl.appendChild(cur);
  const williBtn = document.createElement('button'); // COMBAT-EXPANSION
  williBtn.type = 'button';
  williBtn.textContent = '· Willi-Shop';
  williBtn.style.cssText = 'background:none;border:none;cursor:pointer;padding:2px 3px;font:inherit;color:#ffd75e;font-weight:700;';
  williBtn.addEventListener('click', () => toggleWaffenPanel());
  weaponBarEl.appendChild(williBtn);
  for (const slot of [1, 2, 3]) {
    const btn = baumarktBtns[slot];
    if (!btn) continue;
    const owned = weaponOwned(slot);
    const price = slot === 1 ? PREIS_MESSER
      : slot === 2 ? PREIS_SCHLAEGER
        : (owned ? PREIS_MUNITION : PREIS_PISTOLE);
    btn.disabled = slot === 3
      ? (owned && S.ammo >= MAG_SIZE) || S.geld < price
      : owned || S.geld < price;
    const costEl = btn.querySelector('.cost');
    if (costEl) {
      costEl.textContent = owned
        ? (slot === 3 ? `${S.ammo}/${MAG_SIZE} · ${eur(PREIS_MUNITION)}` : 'im Inventar')
        : eur(price);
    }
    const lvlEl = btn.querySelector('.lvl');
    if (lvlEl) lvlEl.textContent = owned ? (slot === 3 ? 'Munition' : 'Slot belegt') : '';
  }
}
loadState();

// Skill-Baeume: 4 Zweige zu je 5 Stufen, Ketten plus Quer-Voraussetzungen.
// Punkte gibt es fuer jeden aufgenommenen Bewohner und jedes geloeste Side-Event.
const SKILL_BRANCHES = {
  betrieb: 'Betrieb',
  wohnen: 'Bewohner',
  papiere: 'Papiere und Steuer',
  alltag: 'Alltag und Events'
};
const SKILLS = [
  { id: 'b1', branch: 'betrieb', name: 'Küchenroutine', desc: 'Essen entsteht 20 Prozent schneller.', cost: 1, need: [] },
  { id: 'b2', branch: 'betrieb', name: 'Duschroutine', desc: 'Hygiene entsteht 20 Prozent schneller.', cost: 1, need: ['b1'] },
  { id: 'b3', branch: 'betrieb', name: 'Doppelte Portionen', desc: 'Essen entsteht weitere 20 Prozent schneller.', cost: 2, need: ['b2', 'w1'] },
  { id: 'b4', branch: 'betrieb', name: 'Leichte Schuhe', desc: 'Du läufst 15 Prozent schneller.', cost: 2, need: ['b3'] },
  { id: 'b5', branch: 'betrieb', name: 'Roboter-Kern', desc: 'Aufnahme-Zahlung steigt um 20 Prozent.', cost: 3, need: ['b4', 'e3'] },
  { id: 'w1', branch: 'wohnen', name: 'Warme Betten', desc: 'Aufgenommene Bewohner geben mehr Zufriedenheit.', cost: 1, need: [] },
  { id: 'w2', branch: 'wohnen', name: 'Ruhige Nächte', desc: 'Schlechte Stimmung aus Events tut 25 Prozent weniger weh.', cost: 1, need: ['w1'] },
  { id: 'w3', branch: 'wohnen', name: 'Mundpropaganda', desc: 'Aufnahme-Zahlung steigt um 15 Prozent.', cost: 2, need: ['w2'] },
  { id: 'w4', branch: 'wohnen', name: 'Treue Bewohner', desc: 'Aufnahme-Zahlung steigt um weitere 10 Prozent.', cost: 2, need: ['w3', 'p2'] },
  { id: 'w5', branch: 'wohnen', name: 'Service-Team', desc: 'Jeder aufgenommene Bewohner gibt einen weiteren Skill-Punkt.', cost: 3, need: ['w4'] },
  { id: 'p1', branch: 'papiere', name: 'Sorgfalt', desc: 'Neue Papiere sind seltener fehlerhaft (20 statt 30 Prozent).', cost: 1, need: [] },
  { id: 'p2', branch: 'papiere', name: 'Formular-Übung', desc: 'Papiere werden 25 Prozent schneller fertig.', cost: 1, need: ['p1'] },
  { id: 'p3', branch: 'papiere', name: 'Prüfer-Runde', desc: 'Papier-Fehler und Beschwerden kommen 30 Prozent später.', cost: 2, need: ['p2', 'b2'] },
  { id: 'p4', branch: 'papiere', name: 'Akten-Ordner', desc: 'Steuer-Bußen sind 20 Prozent niedriger.', cost: 2, need: ['p3'] },
  { id: 'p5', branch: 'papiere', name: 'Steuer-Profi', desc: 'Ruf-Verlust bei der Steuerprüfung ist halbiert.', cost: 3, need: ['p4'] },
  { id: 'e1', branch: 'alltag', name: 'Adlerauge', desc: 'Side-Events kommen seltener (15 Sekunden mehr Abstand).', cost: 1, need: [] },
  { id: 'e2', branch: 'alltag', name: 'Ruhige Hand', desc: 'Jedes gelöste Side-Event gibt einen weiteren Skill-Punkt.', cost: 1, need: ['e1'] },
  { id: 'e3', branch: 'alltag', name: 'Verhandlung', desc: 'Geld-Nachteile aus Events tun 25 Prozent weniger weh.', cost: 2, need: ['e2'] },
  { id: 'e4', branch: 'alltag', name: 'Dienstplan', desc: 'Helfer und Roboter arbeiten 20 Prozent schneller.', cost: 2, need: ['e3', 'w3'] },
  { id: 'e5', branch: 'alltag', name: 'Krisenstab', desc: 'Ignorierte Side-Events kosten nichts mehr.', cost: 3, need: ['e4'] }
];
const skillById = (id) => SKILLS.find((s) => s.id === id);
function skillSignature() {
  return `${S.skillPoints}#${Object.keys(S.skills || {}).sort().join(',')}`;
}
function buySkill(id) {
  const sk = skillById(id);
  if (!sk || hasSkill(id)) return;
  const missing = sk.need.filter((n) => !hasSkill(n));
  if (missing.length) {
    toast(`Braucht zuerst: ${missing.map((n) => skillById(n).name).join(', ')}.`, 'bad');
    return;
  }
  if ((S.skillPoints || 0) < sk.cost) {
    toast(`Nicht genug Skill-Punkte für ${sk.name} (braucht ${sk.cost}).`, 'bad');
    return;
  }
  S.skillPoints -= sk.cost;
  S.skills[id] = true;
  if (id === 'e4') syncAutomations();
  toast(`${sk.name} gekauft.`, 'gold');
  saveState();
  updateHUD();
}
function renderSkills() {
  const headPoints = $('skillHeadPoints');
  if (headPoints) headPoints.textContent = S.skillPoints > 0 ? `${S.skillPoints} Punkte` : '';
  const box = $('skillRows');
  if (!box) return;
  box.textContent = '';
  const head = document.createElement('div');
  head.className = 'skillhead';
  head.textContent = `Skill-Punkte: ${S.skillPoints || 0} (Bewohner aufnehmen oder Events lösen)`;
  box.appendChild(head);
  for (const [branchId, branchName] of Object.entries(SKILL_BRANCHES)) {
    const h = document.createElement('h3');
    h.textContent = branchName;
    box.appendChild(h);
    for (const sk of SKILLS.filter((s) => s.branch === branchId)) {
      const owned = hasSkill(sk.id);
      const missing = sk.need.filter((n) => !hasSkill(n));
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = owned ? 'skill owned' : 'skill';
      btn.disabled = owned || missing.length > 0 || (S.skillPoints || 0) < sk.cost;
      const status = owned ? 'Gekauft'
        : missing.length ? `Braucht: ${missing.map((n) => skillById(n).name).join(', ')}`
        : `${sk.cost} Punkt${sk.cost > 1 ? 'e' : ''}`;
      btn.innerHTML = '<b></b><span></span><span class="cost"></span>';
      btn.querySelector('b').textContent = sk.name;
      btn.querySelector('span').textContent = sk.desc;
      btn.querySelector('.cost').textContent = status;
      btn.addEventListener('click', () => buySkill(sk.id));
      box.appendChild(btn);
    }
  }
}

const container = $('scene');
let renderer = null;
let webglAvailable = false;
try {
  renderer = new THREE.WebGLRenderer({ antialias: true, powerPreference: 'high-performance' });
  renderer.setPixelRatio(pixelRatioForCap(gfxSettings.pixelRatioCap, window.devicePixelRatio || 1));
  renderer.setSize(window.innerWidth, window.innerHeight);
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = THREE.PCFSoftShadowMap;
  renderer.outputColorSpace = THREE.SRGBColorSpace;
  renderer.toneMapping = THREE.ACESFilmicToneMapping;
  renderer.toneMappingExposure = 1.08;
  container.appendChild(renderer.domElement);
  webglAvailable = true;
} catch {
  renderer = null;
  webglAvailable = false;
}

const scene = new THREE.Scene();
scene.background = new THREE.Color(0x9fb4a4);
scene.fog = new THREE.Fog(0x9fb4a4, GFX_VIEW_PRESETS[gfxSettings.viewRange].fogNear, GFX_VIEW_PRESETS[gfxSettings.viewRange].fogFar);

const camera = new THREE.PerspectiveCamera(68, window.innerWidth / window.innerHeight, 0.1, GFX_VIEW_PRESETS[gfxSettings.viewRange].cameraFar);
camera.position.set(0, 15, 12);

// Himmelskuppel mit weichem Verlauf und Sonnenglanz (gunstig, ein Draw-Call).
const skyUniforms = {
  topColor: { value: new THREE.Color(0x4a7fc9) },
  bottomColor: { value: new THREE.Color(0xbcd9e8) },
  sunDirection: { value: new THREE.Vector3(0.4, 0.7, 0.3) },
  sunColor: { value: new THREE.Color(0xfff3dd) }
};
const skyDome = new THREE.Mesh(
  new THREE.SphereGeometry(140, 24, 12),
  new THREE.ShaderMaterial({
    uniforms: skyUniforms,
    side: THREE.BackSide,
    depthWrite: false,
    vertexShader: 'varying vec3 vPos; void main(){ vPos = position; gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0); }',
    fragmentShader: [
      'uniform vec3 topColor; uniform vec3 bottomColor; uniform vec3 sunDirection; uniform vec3 sunColor;',
      'varying vec3 vPos;',
      'void main(){',
      '  vec3 d = normalize(vPos);',
      '  float h = pow(max(d.y, 0.0), 0.62);',
      '  vec3 col = mix(bottomColor, topColor, h);',
      '  float s = max(dot(d, normalize(sunDirection)), 0.0);',
      '  col += sunColor * (pow(s, 220.0) * 0.9 + pow(s, 10.0) * 0.16);',
      '  gl_FragColor = vec4(col, 1.0);',
      '}'
    ].join('\n')
  })
);
skyDome.renderOrder = -1;
scene.add(skyDome);

// Sichtbare Himmelskörper: Sonnenscheibe mit Hof, Mondscheibe mit
// Kratern und ein feines Sternenfeld. Sie folgen der Kuppelposition
// (auch drinnen an der fremden Szenenstelle) und ziehen mit dem
// Tagesbogen über Hesepe.
const sunDiscMat = new THREE.MeshBasicMaterial({ color: 0xffe9a8, transparent: true, opacity: 0, fog: false, depthWrite: false });
const sunDisc = new THREE.Mesh(new THREE.CircleGeometry(5, 32), sunDiscMat);
const sunHaloMat = new THREE.MeshBasicMaterial({ color: 0xffd97a, transparent: true, opacity: 0, fog: false, depthWrite: false });
const sunHalo = new THREE.Mesh(new THREE.CircleGeometry(9.5, 32), sunHaloMat);
sunDisc.renderOrder = 1;
sunHalo.renderOrder = 0;
scene.add(sunHalo);
scene.add(sunDisc);
const moonDiscMat = new THREE.MeshBasicMaterial({ color: 0xe9edf5, transparent: true, opacity: 0, fog: false, depthWrite: false });
const moonDisc = new THREE.Mesh(new THREE.CircleGeometry(3.6, 32), moonDiscMat);
const moonHaloMat = new THREE.MeshBasicMaterial({ color: 0xbcc8e8, transparent: true, opacity: 0, fog: false, depthWrite: false });
const moonHalo = new THREE.Mesh(new THREE.CircleGeometry(6.5, 32), moonHaloMat);
for (const [cx, cy, cr] of [[-1.1, 0.7, 0.75], [1.2, -0.9, 0.55], [0.4, 1.4, 0.45]]) {
  const crater = new THREE.Mesh(
    new THREE.CircleGeometry(cr, 16),
    new THREE.MeshBasicMaterial({ color: 0xc6d0df, transparent: true, opacity: 0.85, fog: false, depthWrite: false })
  );
  crater.position.set(cx, cy, 0.02);
  moonDisc.add(crater);
}
moonDisc.renderOrder = 1;
moonHalo.renderOrder = 0;
scene.add(moonHalo);
scene.add(moonDisc);
const starGeo = new THREE.BufferGeometry();
{
  const STAR_COUNT = 420;
  const sp = new Float32Array(STAR_COUNT * 3);
  for (let i = 0; i < STAR_COUNT; i++) {
    const az = Math.random() * Math.PI * 2;
    const el = Math.asin(Math.random() * 0.98 + 0.02);
    const r = 118;
    sp[i * 3] = Math.cos(az) * Math.cos(el) * r;
    sp[i * 3 + 1] = Math.sin(el) * r;
    sp[i * 3 + 2] = Math.sin(az) * Math.cos(el) * r;
  }
  starGeo.setAttribute('position', new THREE.BufferAttribute(sp, 3));
}
const starMat = new THREE.PointsMaterial({ color: 0xffffff, size: 1.6, sizeAttenuation: false, transparent: true, opacity: 0, fog: false, depthWrite: false });
const starPoints = new THREE.Points(starGeo, starMat);
starPoints.frustumCulled = false;
starPoints.renderOrder = 0;
scene.add(starPoints);
let lastClockHour = -1;
function updateCelestial(phase, elev) {
  const ang = phase * Math.PI * 2;
  const origin = skyDome.position;
  const clamp01 = (v) => Math.max(0, Math.min(1, v));
  const weatherDimSun = weatherState.kind === 'Regen' ? 0.25 : weatherState.kind === 'Bewölkt' ? 0.7 : 1;
  const weatherDimMoon = weatherState.kind === 'Regen' ? 0.15 : weatherState.kind === 'Bewölkt' ? 0.55 : 1;
  const weatherDimStars = weatherState.kind === 'Regen' ? 0 : weatherState.kind === 'Bewölkt' ? 0.3 : 0.9;
  const sunDir = new THREE.Vector3(Math.cos(ang), elev, 0.38).normalize();
  const sunPos = origin.clone().add(sunDir.multiplyScalar(112));
  sunDisc.position.copy(sunPos);
  sunDisc.lookAt(origin);
  sunHalo.position.copy(sunPos);
  sunHalo.lookAt(origin);
  const sunOp = clamp01((elev + 0.18) / 0.25) * weatherDimSun;
  sunDiscMat.opacity = sunOp;
  sunHaloMat.opacity = sunOp * 0.35;
  sunDisc.visible = sunOp > 0.01;
  sunHalo.visible = sunOp > 0.01;
  const moonDir = new THREE.Vector3(-Math.cos(ang), -elev, -0.38).normalize();
  const moonPos = origin.clone().add(moonDir.multiplyScalar(112));
  moonDisc.position.copy(moonPos);
  moonDisc.lookAt(origin);
  moonHalo.position.copy(moonPos);
  moonHalo.lookAt(origin);
  const moonOp = clamp01((0.12 - elev) / 0.3) * weatherDimMoon;
  moonDiscMat.opacity = moonOp;
  moonHaloMat.opacity = moonOp * 0.3;
  moonDisc.visible = moonOp > 0.01;
  moonHalo.visible = moonOp > 0.01;
  starPoints.position.copy(origin);
  starPoints.rotation.z = -ang * 0.25;
  starMat.opacity = clamp01(-elev / 0.35) * weatherDimStars;
  starPoints.visible = starMat.opacity > 0.01;
  const hourNow = Math.floor(clockHourForPhase(phase));
  if (hourNow !== lastClockHour) {
    if (isBellHour(hourNow) && !menuOpen) playBell(hourNow);
    lastClockHour = hourNow;
  }
}

const hemiLight = new THREE.HemisphereLight(0xfff6dd, 0x5a6650, 1.1);
scene.add(hemiLight);
const sun = new THREE.DirectionalLight(0xffffff, 1.55);
sun.position.set(14, 22, 10);
sun.castShadow = true;
sun.shadow.mapSize.set(2048, 2048);
sun.shadow.camera.left = -22;
sun.shadow.camera.right = 22;
sun.shadow.camera.top = 22;
sun.shadow.camera.bottom = -22;
sun.shadow.bias = -0.0004;
sun.shadow.normalBias = 0.02;
scene.add(sun);
scene.add(sun.target);

// Sanfter Tagesverlauf: Helligkeit bleibt spielbar (Daemmerung statt Nacht).
const DAY_PERIOD = 720; // 12 minutes per day (mirrors PS2 tag_dauer_sek)
const DAY_PHASE = 0.16;
const ATMO = {
  dayTop: new THREE.Color(0x4a7fc9), dayHor: new THREE.Color(0xbcd9e8),
  lowTop: new THREE.Color(0x6f7fb8), lowHor: new THREE.Color(0xf2c99b),
  duskTop: new THREE.Color(0x49557c), duskHor: new THREE.Color(0xdd9d7c),
  daySun: new THREE.Color(0xfff3dd), lowSun: new THREE.Color(0xffd9a3), duskSun: new THREE.Color(0xffb27a),
  tmpA: new THREE.Color(), tmpB: new THREE.Color()
};
/* Wetterleuchten (hesepe_world.js): dezenter Himmels-Impuls bei Regen. */
const LIGHTNING_TOP = new THREE.Color(0xcfe0f5);
const LIGHTNING_BOT = new THREE.Color(0xe8f0fa);
let dayElev = 1;
function updateAtmosphere() {
  const phase = (DAY_PHASE + photoEffectiveElapsed() / DAY_PERIOD) % 1;
  const ang = phase * Math.PI * 2;
  const elev = Math.sin(ang);
  dayElev = elev;
  const tDay = Math.max(0, Math.min(1, (elev - 0.08) / 0.45));
  const sx = Math.cos(ang) * 26;
  const sy = 7 + Math.max(0, elev) * 21;
  const sz = 15 + Math.sin(ang * 0.9) * 7;
  sun.position.set(sx, sy, sz);
  skyUniforms.sunDirection.value.set(sx, sy, sz).normalize();
  if (elev > 0.35) {
    skyUniforms.topColor.value.lerpColors(ATMO.lowTop, ATMO.dayTop, tDay);
    skyUniforms.bottomColor.value.lerpColors(ATMO.lowHor, ATMO.dayHor, tDay);
    sun.color.lerpColors(ATMO.lowSun, ATMO.daySun, tDay);
    sun.intensity = 1.25 + tDay * 0.4;
    hemiLight.intensity = 0.95 + tDay * 0.22;
  } else {
    const tLow = Math.max(0, Math.min(1, (elev + 0.12) / 0.47));
    skyUniforms.topColor.value.lerpColors(ATMO.duskTop, ATMO.lowTop, tLow);
    skyUniforms.bottomColor.value.lerpColors(ATMO.duskHor, ATMO.lowHor, tLow);
    sun.color.lerpColors(ATMO.duskSun, ATMO.lowSun, tLow);
    skyUniforms.sunColor.value.copy(sun.color);
    sun.intensity = 0.82 + tLow * 0.43;
    hemiLight.intensity = 0.78 + tLow * 0.17;
  }
  if (elev > 0.35) skyUniforms.sunColor.value.copy(sun.color);
  sun.intensity *= weatherSunScale;
  hemiLight.intensity *= (0.72 + weatherSunScale * 0.28);
  scene.fog.near = weatherFogNear;
  scene.fog.far = weatherFogFar;
  if (weatherState.kind === 'Regen') {
    skyUniforms.topColor.value.lerp(new THREE.Color(0x5a6a7a), 0.35);
    skyUniforms.bottomColor.value.lerp(new THREE.Color(0x8fa3b0), 0.35);
  } else if (weatherState.kind === 'Bewölkt') {
    skyUniforms.topColor.value.lerp(new THREE.Color(0x6d7f92), 0.22);
    skyUniforms.bottomColor.value.lerp(new THREE.Color(0xaebfcc), 0.22);
  }
  /* Wetterleuchten: kurzer Aufhellungs-Impuls (nur bei Regen draussen,
     Glow kommt aus hesepe_world.js, 0..1, alle 28-45 s). */
  const lightningGlowNow = (gfxSettings.rainFxOn && hesepeWorld && typeof hesepeWorld.lightningGlow === 'function')
    ? hesepeWorld.lightningGlow() : 0;
  if (lightningGlowNow > 0.01) {
    skyUniforms.topColor.value.lerp(LIGHTNING_TOP, Math.min(0.55, lightningGlowNow * 0.5));
    skyUniforms.bottomColor.value.lerp(LIGHTNING_BOT, Math.min(0.55, lightningGlowNow * 0.5));
    sun.intensity *= 1 + lightningGlowNow * 0.5;
    hemiLight.intensity *= 1 + lightningGlowNow * 0.25;
  }
  scene.fog.color.copy(skyUniforms.bottomColor.value);
  scene.background.copy(skyUniforms.bottomColor.value);
  updateCelestial(phase, elev);
}

const obstacles = [];
function addObstacle(x, z, r) { obstacles.push({ x, z, r }); }

function mat(color) {
  return new THREE.MeshStandardMaterial({ color, roughness: 0.85, metalness: 0.02 });
}

function box(parent, w, h, d, color, x, y, z, ry = 0) {
  const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), typeof color === 'number' ? mat(color) : color);
  m.position.set(x, y, z);
  m.rotation.y = ry;
  m.castShadow = true;
  m.receiveShadow = true;
  parent.add(m);
  return m;
}

function cyl(parent, r1, r2, h, color, x, y, z) {
  const m = new THREE.Mesh(new THREE.CylinderGeometry(r1, r2, h, 18), typeof color === 'number' ? mat(color) : color);
  m.position.set(x, y, z);
  m.castShadow = true;
  m.receiveShadow = true;
  parent.add(m);
  return m;
}

function makeSign(text, width = 3.2, height = 0.8, bg = '#262822', fg = '#f3f0e6') {
  const c = document.createElement('canvas');
  c.width = 512;
  c.height = 128;
  const g = c.getContext('2d');
  g.fillStyle = bg;
  g.fillRect(0, 0, 512, 128);
  g.strokeStyle = fg;
  g.lineWidth = 6;
  g.strokeRect(8, 8, 496, 112);
  g.fillStyle = fg;
  g.font = '800 52px "Red Hat Display", Arial, sans-serif';
  g.textAlign = 'center';
  g.textBaseline = 'middle';
  g.fillText(text, 256, 68, 470);
  const tex = new THREE.CanvasTexture(c);
  tex.colorSpace = THREE.SRGBColorSpace;
  const m = new THREE.Mesh(
    new THREE.PlaneGeometry(width, height),
    new THREE.MeshBasicMaterial({ map: tex, transparent: false })
  );
  return m;
}

const STATIONS = {
  desk: { x: -8, z: 4.5, label: 'Anmeldung', spotX: -8, spotZ: 3.1 },
  beds: { x: -8, z: -4, label: 'Schlafzimmer', spotX: -8, spotZ: -3.2 },
  kitchen: { x: 8, z: -4.5, label: 'Küche', spotX: 8, spotZ: -3.0 },
  shower: { x: 11, z: -0.5, label: 'Duschen', spotX: 9.7, spotZ: -0.5 },
  office: { x: 9, z: 4.5, label: 'Beratung', spotX: 9, spotZ: 3.1 },
  police: { x: -11, z: 5, label: 'Polizeibüro', spotX: -11, spotZ: 3.7 },
  workshop: { x: 0, z: -6, label: 'Werkstatt', spotX: 0, spotZ: -4.5 },
  entrance: { x: 0, z: 7.5, label: 'Eingang', spotX: 0, spotZ: 6.1 }
};

const stationRings = {};
for (const [id, st] of Object.entries(STATIONS)) {
  const ring = new THREE.Mesh(
    new THREE.RingGeometry(1.15, 1.45, 40),
    new THREE.MeshBasicMaterial({ color: 0xf2b705, transparent: true, opacity: 0.85, side: THREE.DoubleSide })
  );
  ring.rotation.x = -Math.PI / 2;
  ring.position.set(st.x, FLOOR_Y + 0.05, st.z);
  ring.visible = false;
  scene.add(ring);
  stationRings[id] = ring;
}
function addSign(text, x, y, z, w = 3.4, bg) {
  const s = makeSign(text, w, w * 0.25, bg);
  s.position.set(x, y, z);
  scene.add(s);
  return s;
}

// Ground and hall shell
const ground = new THREE.Mesh(new THREE.PlaneGeometry(90, 60), mat(0x71835c));
ground.rotation.x = -Math.PI / 2;
ground.position.y = -0.03;
ground.receiveShadow = true;
scene.add(ground);

box(scene, 34, 0.12, 24, 0x8a8578, 0, 0.0, 1);
box(scene, 28.4, 0.22, 16.4, 0xb9b09b, 0, 0.05, 0);
box(scene, 3.4, 0.1, 4.5, 0xc7bfa8, 0, FLOOR_Y + 0.02, 9.4);

function zoneMat(w, d, color, x, z) {
  const m = box(scene, w, 0.045, d, color, x, FLOOR_Y + 0.025, z);
  m.castShadow = false;
  return m;
}
zoneMat(11, 7, 0x93a487, -8.5, -4);
zoneMat(9, 6, 0xd9a441, 8.5, -4.5);
zoneMat(6, 8, 0x9fc6c9, 11, -0.5);
zoneMat(8, 6, 0xa8b8a0, 9, 4.5);
zoneMat(6, 6, 0xb08d7a, -11, 5);

/* P0-Skalierung (wt-173): echte Architektur-Proportionen zum Spieler
   (ca. 1,75 m): Haupthallen-Decke 6,0 m ab FLOOR_Y, Innen-Trennwaende
   3,1 m mit 2,55 m Tueren, Eingangs-Tor 3,6 m. Die Deckenplatte liegt
   sauber auf den Aussenwaenden; Solardach und Dach-Lueftungshauben
   stehen auf dieser Platte (Oberkante bei FLOOR_Y + 6,18 m). */
const LAB_HALL_H = 6.0;
const LAB_PART_H = 3.1;
const LAB_DOOR_H = 2.55;
function wall(w, d, x, z, h = LAB_HALL_H) {
  return box(scene, w, h, d, 0xd8d0bd, x, FLOOR_Y + h / 2, z);
}
/* Innen-Trennwand mit echter Tuer: zwei Segmente plus Sturz ueber der
   2,55-m-Oeffnung. doorOff = Abstand der Tuer-Mitte von der Wandmitte
   (entlang der Wandachse, in Metern). */
function partitionWall(len, thick, cx, cz, alongX, doorOff) {
  const doorW = 1.15;
  const segA = len / 2 + doorOff - doorW / 2;
  const segB = len - segA - doorW;
  const lintelH = LAB_PART_H - LAB_DOOR_H;
  const mk = (size, off, y, h) => {
    if (alongX) box(scene, size, h, thick, 0xd8d0bd, cx + off, y, cz);
    else box(scene, thick, h, size, 0xd8d0bd, cx, y, cz + off);
  };
  mk(segA, -len / 2 + segA / 2, FLOOR_Y + LAB_PART_H / 2, LAB_PART_H);
  mk(segB, doorOff + doorW / 2 + segB / 2, FLOOR_Y + LAB_PART_H / 2, LAB_PART_H);
  mk(doorW, doorOff, FLOOR_Y + LAB_DOOR_H + lintelH / 2, lintelH);
}
wall(28.4, 0.35, 0, -8.15);
wall(0.35, 16.4, -14.15, 0);
wall(0.35, 16.4, 14.15, 0);
wall(12.4, 0.35, -7.9, 8.15);
wall(12.4, 0.35, 7.9, 8.15);
/* Sturz ueber dem Eingangs-Tor (Front-Luecke 3,4 m breit, 3,6 m hoch): */
box(scene, 3.4, LAB_HALL_H - 3.6, 0.35, 0xd8d0bd, 0, FLOOR_Y + 3.6 + (LAB_HALL_H - 3.6) / 2, 8.15);
/* Hallendecke: Platte auf den 6,0-m-Aussenwaenden. */
box(scene, 28.7, 0.18, 16.7, 0xb9b09b, 0, FLOOR_Y + LAB_HALL_H + 0.09, 0);
partitionWall(11, 0.25, -8.6, -0.8, true, 1.8);
partitionWall(7, 0.25, -3.1, -4.4, false, 1.5);
partitionWall(7, 0.25, 5.2, -4.4, false, -1.2);
partitionWall(9, 0.25, 9.5, 1.2, true, -1.5);

box(scene, 0.22, 3.6, 0.22, 0x6b4f2a, -1.8, FLOOR_Y + 1.8, 7.9);
box(scene, 0.22, 3.6, 0.22, 0x6b4f2a, 1.8, FLOOR_Y + 1.8, 7.9);
box(scene, 3.82, 0.22, 0.22, 0x6b4f2a, 0, FLOOR_Y + 3.6, 7.9);
addSign('ANKUNFT', 0, FLOOR_Y + 3.28, 7.7, 3.6, '#8a3b2e');
const streetTreeMatsMain = buildStreetTreeMaterials();
streetTreeMatsMain.crownMat.color.setHex(0x527a3a);
const streetTreeGeoCacheMain = new Map();
function streetTreeGeosMain(seed) {
  if (!streetTreeGeoCacheMain.has(seed)) {
    streetTreeGeoCacheMain.set(seed, {
      trunk: buildStreetTrunkGeometry({ seed }),
      crown: buildStreetCrownGeometry({ seed })
    });
  }
  return streetTreeGeoCacheMain.get(seed);
}
function tree(x, z, s = 1) {
  const g = new THREE.Group();
  g.position.set(x, 0, z);
  const geos = streetTreeGeosMain(327);
  const trunkMesh = new THREE.Mesh(geos.trunk, streetTreeMatsMain.trunkMat);
  trunkMesh.scale.set(s, s, s);
  trunkMesh.castShadow = true;
  trunkMesh.receiveShadow = true;
  g.add(trunkMesh);
  const crownMesh = new THREE.Mesh(geos.crown, streetTreeMatsMain.crownMat);
  crownMesh.scale.set(s * 1.08, s, s * 1.08);
  crownMesh.castShadow = true;
  crownMesh.receiveShadow = true;
  g.add(crownMesh);
  scene.add(g);
}
tree(-19, 11, 1.2);
tree(19, 12, 1.35);
tree(-21, -6, 1.1);
tree(21, -5, 1.2);
tree(16, 14, 0.9);
tree(-16, 14, 0.9);

/* GTA-Dorfwelt Hesepe: Texturen einmal erzeugen, Buden mit Fundament,
   Satteldach, Leuchtfenstern und Schildern, dazu Straßen und Bäume. */
function gtaCanvas(w, h, draw) {
  const c = document.createElement('canvas');
  c.width = w;
  c.height = h;
  draw(c.getContext('2d'), w, h);
  const tex = new THREE.CanvasTexture(c);
  tex.colorSpace = THREE.SRGBColorSpace;
  tex.wrapS = THREE.RepeatWrapping;
  tex.wrapT = THREE.RepeatWrapping;
  tex.anisotropy = 4;
  return tex;
}
const signTexCache = new Map();
const GTA_TEX = {};
const GTA_MAT = {};
function buildGtaTextures() {
  GTA_TEX.brick = gtaCanvas(256, 256, (g, w, h) => drawBrickPattern(g, w, h));
  GTA_TEX.brick.repeat.set(3, 2);
  /* 325-asphalt:start textures */
  const asphaltSet325 = (() => {
    try { return createAsphaltSurfaceSet(THREE, document); } catch { return null; }
  })();
  if (asphaltSet325) {
    GTA_TEX.asphalt = asphaltSet325.fillTextures.map;
    GTA_TEX.road = asphaltSet325.crossTextures(5).map;
  } else {
    GTA_TEX.asphalt = gtaCanvas(256, 256, (g, w, h) => drawAsphaltPattern(g, w, h, false));
    GTA_TEX.road = gtaCanvas(256, 128, (g, w, h) => drawAsphaltPattern(g, w, h, true));
  }
  /* 325-asphalt:end textures */
  GTA_TEX.tiles = gtaCanvas(256, 256, (g, w, h) => drawTilesPattern(g, w, h));
  GTA_TEX.tiles.repeat.set(10, 6);
  GTA_TEX.plaster = gtaCanvas(256, 256, (g, w, h) => drawPlasterPattern(g, w, h, '#d6c9ac'));
  GTA_TEX.plasterWarm = gtaCanvas(256, 256, (g, w, h) => drawPlasterPattern(g, w, h, '#cbb693'));
  GTA_TEX.glass = gtaCanvas(256, 160, (g, w, h) => drawGlassPattern(g, w, h));
  GTA_TEX.wood = gtaCanvas(256, 256, (g, w, h) => drawWoodPattern(g, w, h));
  GTA_TEX.grass = gtaCanvas(256, 256, (g, w, h) => drawGrassPattern(g, w, h));
  GTA_TEX.grass.repeat.set(30, 30);
  const std = (map, rough = 0.88) => new THREE.MeshStandardMaterial({ map, roughness: rough, metalness: 0.02 });
  GTA_MAT.brick = std(GTA_TEX.brick);
  GTA_MAT.plaster = std(GTA_TEX.plaster);
  GTA_MAT.plasterWarm = std(GTA_TEX.plasterWarm);
  /* 325-asphalt:start materials */
  GTA_MAT.asphalt = asphaltSet325 ? asphaltSet325.fillMaterial() : std(GTA_TEX.asphalt, 0.95);
  GTA_MAT.road = asphaltSet325 ? asphaltSet325.crossMaterial(5) : std(GTA_TEX.road, 0.95);
  /* 325-asphalt:end materials */
  GTA_MAT.tiles = std(GTA_TEX.tiles, 0.7);
  GTA_MAT.glass = new THREE.MeshStandardMaterial({ map: GTA_TEX.glass, roughness: 0.25, metalness: 0.15 });
  GTA_MAT.wood = std(GTA_TEX.wood);
  GTA_MAT.grass = std(GTA_TEX.grass, 1);
  GTA_MAT.roof = mat(0x8a5a44);
  GTA_MAT.roofDark = mat(0x5f4a3d);
  GTA_MAT.foundation = mat(0x8f8a7d);
  GTA_MAT.windowGlow = new THREE.MeshBasicMaterial({ color: 0xffdf9e });
  GTA_MAT.lampGlow = new THREE.MeshBasicMaterial({ color: 0xffd98a });
  GTA_MAT.pole = mat(0x3c4148);
  GTA_MAT.leaf = mat(0x4d6b3c);
  GTA_MAT.leafLight = mat(0x5f7f47);
  GTA_MAT.trunk = mat(0x6b4f2a);
}
function gtaSignPlane(text, width, bg, fg) {
  const key = `${text}|${bg || ''}|${fg || ''}`;
  let tex = signTexCache.get(key);
  if (!tex) {
    tex = gtaCanvas(512, 128, (g, w, h) => drawSignPattern(g, w, h, text, bg || '#3a332a', fg || '#f3e9cf'));
    signTexCache.set(key, tex);
  }
  return new THREE.Mesh(
    new THREE.PlaneGeometry(width, width * 0.25),
    new THREE.MeshBasicMaterial({ map: tex })
  );
}
buildGtaTextures();
ground.material = GTA_MAT.grass;
ground.scale.set(1.7, 1.9, 1);
ground.position.z = 16;
{
  const hallTiles = new THREE.Mesh(new THREE.PlaneGeometry(28.2, 16.2), GTA_MAT.tiles);
  hallTiles.rotation.x = -Math.PI / 2;
  hallTiles.position.set(0, 0.172, 0);
  hallTiles.receiveShadow = true;
  scene.add(hallTiles);
}
/* 325-asphalt:start flatplane */
function flatPlane(w, d, material, x, z, y = 0.02, kind = 'fill') {
  const m = new THREE.Mesh(new THREE.PlaneGeometry(w, d), material);
  if (kind === 'road') applyCrossUVs(m.geometry, w, CROSS_TILE_LEN_M, 'u');
  else applyFillUVs(m.geometry, w, d, FILL_TILE_M);
  m.rotation.x = -Math.PI / 2;
  m.position.set(x, y, z);
  m.receiveShadow = true;
  scene.add(m);
  return m;
}
/* 325-asphalt:end flatplane */
flatPlane(76, 5, GTA_MAT.road, 0, 32, 0.03, 'road'); /* 325-asphalt:road-call */
flatPlane(76, 1.3, GTA_MAT.asphalt, 0, 29.1, 0.04);
flatPlane(76, 1.3, GTA_MAT.asphalt, 0, 34.9, 0.04);
flatPlane(3.8, 18, GTA_MAT.asphalt, 0, 22.5, 0.035);
flatPlane(14, 7, GTA_MAT.asphalt, 4.5, 13.5, 0.035);
flatPlane(120, 1.6, GTA_MAT.asphalt, 0, 18.5, 0.02);
const roofPrismGeo = new THREE.CylinderGeometry(0.72, 0.72, 1, 3, 1);
roofPrismGeo.rotateZ(Math.PI / 2);
roofPrismGeo.rotateY(Math.PI / 2);
function pitchedRoof(parent, w, d, h, material) {
  const roof = new THREE.Mesh(roofPrismGeo, material);
  roof.scale.set(w * 1.08, h, d * 1.12);
  roof.position.y = h * 0.5;
  roof.castShadow = true;
  roof.receiveShadow = true;
  parent.add(roof);
  return roof;
}
function streetLamp(x, z) {
  const g = new THREE.Group();
  g.position.set(x, 0, z);
  cyl(g, 0.09, 0.13, 7.0, GTA_MAT.pole, 0, 3.5, 0);
  const head = new THREE.Mesh(new THREE.SphereGeometry(0.26, 12, 10), GTA_MAT.lampGlow);
  head.position.y = 7.15;
  g.add(head);
  box(g, 0.56, 0.08, 0.56, GTA_MAT.pole, 0, 7.4, 0);
  scene.add(g);
}
function treeCluster(x, z, s = 1) {
  const g = new THREE.Group();
  g.position.set(x, 0, z);
  const geos = streetTreeGeosMain(329);
  const trunkMesh = new THREE.Mesh(geos.trunk, streetTreeMatsMain.trunkMat);
  trunkMesh.scale.set(s, s, s);
  trunkMesh.castShadow = true;
  trunkMesh.receiveShadow = true;
  g.add(trunkMesh);
  const crownMesh = new THREE.Mesh(geos.crown, streetTreeMatsMain.crownMat);
  crownMesh.scale.set(s * 1.12, s, s * 1.12);
  crownMesh.castShadow = true;
  crownMesh.receiveShadow = true;
  g.add(crownMesh);
  scene.add(g);
  return g;
}
function hedge(x, z, w, ry = 0) {
  const m = box(scene, w, 0.65, 0.55, GTA_MAT.leaf, x, 0.33, z, ry);
  m.castShadow = true;
  return m;
}
function bench(x, z, ry = 0) {
  const g = new THREE.Group();
  g.position.set(x, 0, z);
  g.rotation.y = ry;
  box(g, 1.9, 0.09, 0.5, GTA_MAT.wood, 0, 0.48, 0);
  box(g, 1.9, 0.09, 0.42, GTA_MAT.wood, 0, 0.82, -0.24);
  box(g, 0.12, 0.48, 0.44, GTA_MAT.pole, -0.75, 0.24, 0);
  box(g, 0.12, 0.48, 0.44, GTA_MAT.pole, 0.75, 0.24, 0);
  scene.add(g);
}
const VILLAGE_BUILDINGS = [
  ['bank', -19, 40, 12, 7, 'nord'], ['baumarkt', -5.5, 40.5, 13, 8, 'nord'],
  ['markt', 8, 40, 12, 7, 'nord'], ['tankstelle', 20, 25.1, 10, 6, 'sued'],
  ['haus1', -30, 39.5, 8, 6, 'nord'], ['haus2', -12, 49, 8, 6, 'nord'],
  ['haus3', 4, 49, 8, 6, 'nord'], ['haus4', 18.5, 39.5, 7, 6, 'nord'],
  ['haus5', -24, 24.5, 8, 6, 'sued'], ['haus6', 28, 39.5, 8, 6, 'nord'],
  ['haus7', -28, 49, 8, 6, 'nord'], ['haus8', -20, 49, 8, 6, 'nord'],
  ['haus9', 12, 49, 8, 6, 'nord'], ['haus10', 20, 49, 8, 6, 'nord'],
  ['haus11', 30, 49, 8, 6, 'nord'], ['kirche', 40, 49.5, 9, 11, 'nord'],
  ['haus12', 47, 39.5, 8, 6, 'nord'], ['haus13', 56, 39.5, 8, 6, 'nord'],
  ['haus14', 44, 24.5, 8, 6, 'sued'], ['haus15', 52, 24.5, 8, 6, 'sued'],
  ['haus16', -36, 24.5, 8, 6, 'sued'], ['schule', -47, 22.5, 11, 8, 'sued'],
  ['bahnhof', 50, 58, 10, 6, 'nord'], ['haus17', -39, 39.5, 8, 6, 'nord'],
  ['haus18', -48, 39.5, 8, 6, 'nord'], ['haus19', 35.5, 39.5, 6, 6, 'nord'],
  ['haus20', -12, 24.5, 8, 6, 'sued'], ['platz', -5, 21.5, 6, 6.5, 'nord'],
  ['haus21', 8, 24.5, 8, 6, 'sued'], ['haus22', 32, 24.5, 8, 6, 'sued'],
  ['haus23', -36, 49, 8, 6, 'nord'], ['haus24', -45, 49, 8, 6, 'nord'],
  ['haus25', -4, 49, 8, 6, 'nord'], ['haus26', -44, 11.8, 8, 6, 'sued'],
  ['haus27', -36, 11.8, 8, 6, 'sued'], ['haus28', 36, 11.8, 8, 6, 'sued'],
  ['haus29', 44, 11.8, 8, 6, 'sued'], ['haus30', 52, 11.8, 8, 6, 'sued']
];
const SHOP_SIGNS = {
  bank: ['SPARKASSE HESEPE', '#33415e', '#f3e9cf'],
  baumarkt: ['BAUMARKT', '#7a3b26', '#ffe9b0'],
  markt: ['NAHVERSORGER', '#2e5a3a', '#f3e9cf'],
  tankstelle: ['TANKSTELLE', '#8a3324', '#fff3cf'],
  kirche: ['KIRCHE HESEPE', '#4a4238', '#f3e9cf'],
  schule: ['GRUNDSCHULE HESEPE', '#33526b', '#f3e9cf'],
  bahnhof: ['BAHNHOF HESEPE', '#3d3d3d', '#f3e9cf']
};
const bulliBlockers = [];
function villageBuilding(id, x, z, w, d, door) {
  const g = new THREE.Group();
  g.position.set(x, 0, z);
  const shop = ['bank', 'baumarkt', 'markt', 'tankstelle'].includes(id);
  /* P0-Skalierung (wt-173): echte Gebaeude-Proportionen zum Spieler
     (1,75 m). Wandhoehen: Kirche 10,0 m, Schule 7,6 m, Bank und
     2-geschossige Wohnhaeuser 7,4 m, Bahnhof 6,4 m, Laeden und
     Gewerbe (Baumarkt, Nahversorger, Tankstelle) 5,6 m. Tueren
     2,50 m (Wohnhaus) bzw. 2,55 m (Gewerbe und Bank). */
  const wallH = id === 'kirche' ? 10.0
    : id === 'schule' ? 7.6
    : id === 'bahnhof' ? 6.4
    : shop && id !== 'bank' ? 5.6
    : 7.4;
  const roofH = id === 'kirche' ? 3.2 : shop ? 2.0 : 2.6;
  const doorH = shop ? 2.55 : 2.5;
  const wallBaseY = 0.3;
  const wallTopY = wallBaseY + wallH;
  box(g, w + 0.5, 0.32, d + 0.5, GTA_MAT.foundation, 0, 0.16, 0);
  const wallMat = shop || id === 'kirche' || id === 'schule' ? GTA_MAT.plaster : (id.charCodeAt(1) || 0) % 2 ? GTA_MAT.brick : GTA_MAT.plasterWarm;
  box(g, w, wallH, d, wallMat, 0, wallBaseY + wallH / 2, 0);
  pitchedRoof(g, w, d, roofH, id === 'kirche' ? GTA_MAT.roofDark : GTA_MAT.roof).position.y = wallTopY;
  const frontZ = door === 'sued' ? d / 2 : -d / 2;
  const face = door === 'sued' ? 0 : Math.PI;
  const out = door === 'sued' ? 1 : -1;
  if (shop) {
    const glass = new THREE.Mesh(new THREE.PlaneGeometry(Math.min(w * 0.72, 7), 2.2), GTA_MAT.glass);
    glass.position.set(-w * 0.08, 1.55, frontZ + out * 0.03);
    glass.rotation.y = face;
    g.add(glass);
  }
  box(g, 1.15, doorH, 0.1, GTA_MAT.wood, door === 'sued' ? w * 0.28 : -w * 0.28, wallBaseY + doorH / 2, frontZ + out * 0.06);
  /* Fenster-Baender: Gewerbe-Front ueber dem Schaufenster, sonst
     Erdgeschoss plus Obergeschoss (2-geschossig). */
  const winRows = shop && id !== 'bank' ? [3.55] : [1.95, wallTopY - 2.0];
  for (const wy of winRows) {
    for (const wx of [-w * 0.32, w * 0.05, w * 0.34]) {
      const win = new THREE.Mesh(new THREE.PlaneGeometry(0.95, 0.85), GTA_MAT.windowGlow);
      win.position.set(wx, wy, frontZ + out * 0.03);
      win.rotation.y = face;
      g.add(win);
    }
  }
  if (id === 'tankstelle') {
    box(g, 3.4, 0.18, 2.2, GTA_MAT.pole, 0, 4.2, frontZ + out * 2.6);
    cyl(g, 0.09, 0.09, 4.2, GTA_MAT.pole, -1.5, 2.1, frontZ + out * 2.6);
    cyl(g, 0.09, 0.09, 4.2, GTA_MAT.pole, 1.5, 2.1, frontZ + out * 2.6);
    box(g, 0.7, 1.05, 0.55, mat(0xc23b2a), 0.9, 0.53, frontZ + out * 2.6);
  }
  if (id === 'kirche') {
    /* St.-Martin-Kirche: 10-m-Schiff mit 26-m-Turm (Schaft), hohem
       Spitzhelm, Kreuz und Uhrfeld bei 21 m an der Front. */
    const towerZ = frontZ + out * 0.4;
    box(g, 3.4, 26, 3.4, GTA_MAT.plaster, 0, 13.3, towerZ);
    const spire = new THREE.Mesh(new THREE.ConeGeometry(2.9, 8.5, 4), GTA_MAT.roofDark);
    spire.position.set(0, 30.55, towerZ);
    spire.rotation.y = Math.PI / 4;
    spire.castShadow = true;
    g.add(spire);
    box(g, 0.14, 1.8, 0.14, GTA_MAT.pole, 0, 35.6, towerZ);
    box(g, 1.1, 0.14, 0.14, GTA_MAT.pole, 0, 35.9, towerZ);
    const dial = new THREE.Mesh(new THREE.CircleGeometry(1.15, 20), GTA_MAT.windowGlow);
    dial.position.set(0, 21, towerZ + out * 1.72);
    dial.rotation.y = face;
    g.add(dial);
  }
  scene.add(g);
  const signDef = SHOP_SIGNS[id];
  if (signDef) {
    const sign = gtaSignPlane(signDef[0], Math.min(w * 0.66, 6.5), signDef[1], signDef[2]);
    sign.position.set(x, wallTopY - 0.85, z + frontZ + out * 0.12);
    sign.rotation.y = face;
    scene.add(sign);
  }
  bulliBlockers.push({ x, z, r: Math.max(w, d) * 0.62 });
  addObstacle(x, z, Math.max(w, d) * 0.58);
  return g;
}
for (const b of VILLAGE_BUILDINGS) villageBuilding(b[0], b[1], b[2], b[3], b[4], b[5]);
{
  const synSign = gtaSignPlane('SYNAGOGE', 5.5, '#4a3b5e', '#f3e9cf');
  synSign.position.set(9.5, FLOOR_Y + 4.3, -7.85);
  scene.add(synSign);
  const labSign = gtaSignPlane('LAB BRAMSCHE-HESEPE', 6.5, '#26343d', '#bfe8ff');
  labSign.position.set(-11, FLOOR_Y + 4.3, -7.85);
  scene.add(labSign);
}
for (const lx of [-32, -16, 0, 16, 32, 48]) streetLamp(lx, 35.6);
for (const lx of [-20, 12, 36]) streetLamp(lx, 20.8);
treeCluster(-14, 36.8, 1.1);
treeCluster(16, 36.8, 1.25);
treeCluster(-34, 36.5, 1);
treeCluster(38, 36.5, 1.15);
treeCluster(-8, 18, 0.95);
treeCluster(24, 18.5, 1.05);
treeCluster(-44, 30, 1.1);
treeCluster(44, 47, 1);
treeCluster(-40, 47, 1.2);
hedge(-24, 35.8, 5);
hedge(14, 35.8, 5);
hedge(-2, 35.8, 4);
bench(-5, 20.5, Math.PI);
bench(10, 35.9, Math.PI);
bench(-16, 35.9, Math.PI);
for (let wx = -13; wx <= -2; wx += 1.4) addObstacle(wx, 8.15, 0.85);
for (let wx = 2; wx <= 13; wx += 1.4) addObstacle(wx, 8.15, 0.85);
/* Echte Bramsche-Hesepe-Geografie um das LAB (1400 m, InstancedMesh). */
const hesepeWorld = buildHesepeWorld({
  scene,
  addObstacle,
  addBulliBlocker: (x, z, r) => bulliBlockers.push({ x, z, r })
});
/* LAB-Hallen-Innenraum-Details (Pfeiler 11, 0 PointLights): 6 emissive
   Decken-Lichtbaender, 3 Wand-Aushangtafeln, 4 Bodenlaeufer und 4
   Terrakotta-Zimmerpflanzen — gebaut in hesepe_world.js. */
addHallInteriorDetails(scene);
const doorwayMeshes = [];
for (const def of DOORWAY_DEFS) {
  const ring = new THREE.Mesh(
    new THREE.RingGeometry(0.85, 1.2, 36),
    new THREE.MeshBasicMaterial({ color: 0xffc93c, transparent: true, opacity: 0.9, side: THREE.DoubleSide })
  );
  ring.rotation.x = -Math.PI / 2;
  const gy = def.id === 'privathaus' ? FLOOR_Y + 0.06 : 0.07;
  ring.position.set(def.x, gy, def.z);
  scene.add(ring);
  const chev = new THREE.Mesh(
    new THREE.ConeGeometry(0.34, 0.65, 4),
    new THREE.MeshBasicMaterial({ color: 0xffc93c })
  );
  chev.rotation.x = Math.PI;
  chev.position.set(def.x, gy + 3.15, def.z);
  scene.add(chev);
  doorwayMeshes.push({ def, ring, chev });
}
const parkRing = new THREE.Mesh(
  new THREE.RingGeometry(3.4, 3.75, 40),
  new THREE.MeshBasicMaterial({ color: 0x7fd8a8, transparent: true, opacity: 0.65, side: THREE.DoubleSide })
);
parkRing.rotation.x = -Math.PI / 2;
parkRing.position.set(GTA_PARK.x, 0.07, GTA_PARK.z);
scene.add(parkRing);

/* Heim-Bulli: mehrteiliger Transporter am Halleneingang, fahrbar mit
   F, WASD, Hupe (H), Sprit und Ladung wie in der reinen Logik oben. */
const B = bulliNewState(GTA_PARK.x, GTA_PARK.z, 0);
B.fuel = Math.max(0, Math.min(bulliFuelCapForLv(S.bulliTankLv), Number(S.bulliFuel ?? 70)));
B.cargo = Math.max(0, Math.min(bulliCargoCapForLv(S.bulliCargoLv), Math.floor(S.bulliCargo || 0)));
const bulliGroup = new THREE.Group();
bulliGroup.position.set(B.x, 0, B.z);
const bulliWheels = [];
let bulliCargoCrates = null;
let bulliBeam = null;
let bulliUpgradeParts = null;
{
  const cream = mat(0xe8e0c8);
  const twoTone = mat(0xa83c2a);
  const tinted = new THREE.MeshStandardMaterial({ color: 0x22303c, roughness: 0.15, metalness: 0.35 });
  const tyre = mat(0x1c1e22);
  const hub = mat(0xc8ccd2);
  box(bulliGroup, 1.9, 0.85, 4.25, twoTone, 0, 0.82, 0);
  box(bulliGroup, 1.9, 0.6, 4.25, cream, 0, 1.5, 0);
  box(bulliGroup, 1.84, 0.34, 3.2, cream, 0, 1.97, -0.3);
  const shield = box(bulliGroup, 1.62, 0.72, 0.08, tinted, 0, 1.52, 2.14);
  shield.rotation.x = -0.16;
  for (const sx of [-1, 1]) {
    box(bulliGroup, 0.06, 0.52, 0.9, tinted, sx * 0.96, 1.52, 1.35);
    box(bulliGroup, 0.06, 0.52, 1.1, tinted, sx * 0.96, 1.52, 0.1);
    box(bulliGroup, 0.06, 0.52, 0.9, tinted, sx * 0.96, 1.52, -1.25);
    box(bulliGroup, 0.34, 0.22, 0.06, tyre, sx * 1.12, 1.45, 2.05);
    const side = gtaSignPlane('HEIM-BULLI', 2.2, '#a83c2a', '#ffe9b0');
    side.position.set(sx * 0.97, 1.05, -0.4);
    side.rotation.y = sx > 0 ? Math.PI / 2 : -Math.PI / 2;
    bulliGroup.add(side);
  }
  for (const sx of [-1, 1]) {
    const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.17, 12, 10), new THREE.MeshBasicMaterial({ color: 0xfff2b8 }));
    lamp.position.set(sx * 0.64, 1.0, 2.14);
    bulliGroup.add(lamp);
    box(bulliGroup, 0.3, 0.2, 0.07, new THREE.MeshBasicMaterial({ color: 0xe23b30 }), sx * 0.7, 1.05, -2.14);
  }
  box(bulliGroup, 1.7, 0.42, 0.09, 0x3c4148, 0, 0.62, 2.16);
  box(bulliGroup, 0.85, 0.3, 0.06, 0x2c2f2c, 0, 1.12, 2.15);
  box(bulliGroup, 1.95, 0.3, 0.14, 0x555b63, 0, 0.42, 2.22);
  box(bulliGroup, 1.95, 0.3, 0.14, 0x555b63, 0, 0.42, -2.22);
  for (const [wx, wz, front] of [[-0.98, 1.42, true], [0.98, 1.42, true], [-0.98, -1.42, false], [0.98, -1.42, false]]) {
    const pivot = new THREE.Group();
    pivot.position.set(wx, GTA_BULLI.wheelR, wz);
    const spin = new THREE.Group();
    const wheel = cyl(spin, GTA_BULLI.wheelR, GTA_BULLI.wheelR, 0.24, tyre, 0, 0, 0);
    wheel.rotation.z = Math.PI / 2;
    const cap = cyl(spin, 0.14, 0.14, 0.27, hub, 0, 0, 0);
    cap.rotation.z = Math.PI / 2;
    pivot.add(spin);
    bulliGroup.add(pivot);
    bulliWheels.push({ pivot, spin, front });
  }
  bulliCargoCrates = new THREE.Group();
  for (let i = 0; i < 3; i++) {
    const crate = box(bulliCargoCrates, 0.95, 0.5, 1.1, GTA_MAT.wood, -0.45 + (i % 2) * 0.9, 2.4, -1.2 + Math.floor(i / 2) * 1.2);
    crate.castShadow = true;
  }
  bulliCargoCrates.visible = false;
  bulliGroup.add(bulliCargoCrates);
  bulliBeam = new THREE.SpotLight(0xffe6b0, 0, 20, 0.5, 0.45);
  bulliBeam.position.set(0, 1.1, 2.1);
  bulliBeam.target.position.set(0, 0.2, 10);
  bulliGroup.add(bulliBeam);
  bulliGroup.add(bulliBeam.target);
  bulliUpgradeParts = createBulliUpgradeParts();
  bulliGroup.add(bulliUpgradeParts);
  scene.add(bulliGroup);
}
function syncBulliMesh() {
  bulliGroup.position.set(B.x, hesepeGroundHeightAt(B.x, B.z), B.z);
  bulliGroup.rotation.y = B.yaw;
  for (const w of bulliWheels) {
    w.spin.rotation.x = B.wheelSpin;
    if (w.front) w.pivot.rotation.y = B.steer;
  }
  if (bulliCargoCrates) {
    bulliCargoCrates.visible = B.cargo > 0;
    bulliCargoCrates.children.forEach((c, ci) => { c.visible = B.cargo > ci; });
  }
  if (bulliBeam) bulliBeam.intensity = B.driving ? 60 : 0;
  S.bulliFuel = B.fuel;
  S.bulliCargo = B.cargo;
}
function tryBulliToggle() {
  if (menuOpen || taxDialogOpen) return false;
  if (B.driving) {
    bulliExit(B);
    hideRadioBanner();
    syncBulliMesh();
    const rx = Math.cos(B.yaw);
    const rz = -Math.sin(B.yaw);
    player.position.set(B.x + rx * 2.0, hesepeGroundHeightAt(B.x + rx * 2.0, B.z + rz * 2.0) + FLOOR_Y, B.z + rz * 2.0);
    viewYaw = B.yaw;
    toast(`Heim-Bulli: Sprit ${Math.round(B.fuel)}/${bulliFuelCapForLv(S.bulliTankLv)}, Ladung ${B.cargo}/${bulliCargoCapForLv(S.bulliCargoLv)}. F wieder einsteigen.`, 'ok');
    playTone('click');
    saveState();
    return true;
  }
  if (!bulliCanEnter(B, player.position.x, player.position.z)) return false;
  if (subStageForPeg(S.alkPeg || 0) >= 3) {
    toast(`Zu besoffen fürs Fahren: Pegel ${Math.round(S.alkPeg || 0)} – Bulli bleibt stehen. Erst nüchtern werden.`, 'bad');
    console.log(`[substance] drive denied stage=${subStageForPeg(S.alkPeg || 0)} peg=${Math.round(S.alkPeg || 0)}`);
    playTone('bad');
    return true;
  }
  bulliEnter(B, player.position.x, player.position.z);
  syncBulliMesh();
  if (radioMode > 0) showRadioBanner();
  viewYaw = B.yaw;
  toast('Heim-Bulli läuft. W/S Gas · A/D Lenkung · H Hupe · E an Tanke und Parkplatz · F aussteigen.', 'gold');
  if (subStageForPeg(S.alkPeg || 0) >= 2) toast('Hermann fährt mit – er kennt den Weg.', '');
  playTone('ok');
  saveState();
  return true;
}
function playHorn() {
  if (!soundOn) return;
  const ctx = ensureAudio();
  if (!ctx) return;
  try {
    const t0 = ctx.currentTime;
    for (const freq of [370, 440]) {
      const osc = ctx.createOscillator();
      osc.type = 'square';
      osc.frequency.value = freq;
      const gain = ctx.createGain();
      const vol = 0.06 * (optSfxVol / 100);
      gain.gain.setValueAtTime(vol, t0);
      gain.gain.exponentialRampToValueAtTime(0.001, t0 + 0.38);
      osc.connect(gain).connect(ctx.destination);
      osc.start(t0);
      osc.stop(t0 + 0.4);
    }
  } catch { /* Hupe ist optional */ }
}
function nearestDoorway(focusX, focusZ, maxDist = 2.6) {
  let best = null;
  let bd = maxDist;
  for (const def of DOORWAY_DEFS) {
    const d = Math.hypot(focusX - def.x, focusZ - def.z);
    if (d < bd) { bd = d; best = def; }
  }
  return best;
}
let bankCoolUntil = -1;
function doorwayInteract() {
  const focusX = B.driving ? B.x : player.position.x;
  const focusZ = B.driving ? B.z : player.position.z;
  const def = nearestDoorway(focusX, focusZ, B.driving ? 3.4 : 2.6);
  if (!def) return false;
  if (def.action === 'privat') { playActionSfx('portal'); return privHausInteract(); }
  if (def.action === 'bank') {
    if (elapsedGlobal < bankCoolUntil) {
      toast('Sparkasse Hesepe: Zinsen gab es gerade schon. Komm später wieder.', '');
      return true;
    }
    const gain = Math.min(25, Math.floor(S.geld * 0.02));
    bankCoolUntil = elapsedGlobal + 120;
    if (gain > 0) {
      S.geld += gain;
      toast(`Sparkasse Hesepe: ${eur(gain)} Zinsen gutgeschrieben.`, 'gold');
      spawnFloater(`+${eur(gain)}`, 'pos');
      playActionSfx('portal');
      playTone('coin');
    } else {
      toast('Sparkasse Hesepe: Kontoauszug geprüft. Zinsen gibt es ab Kasse.', '');
      playTone('click');
    }
    saveState();
    updateHUD();
    return true;
  }
  if (def.action === 'shop') {
    panelState.shop = false;
    savePanelState();
    applyPanelState();
    toast('Baumarkt Hesepe: Shop unten ist offen. Waffen und Upgrades hier.', 'ok');
    playActionSfx('portal');
    playTone('ok');
    return true;
  }
  if (def.action === 'load') {
    const nearBulli = B.driving || Math.hypot(player.position.x - B.x, player.position.z - B.z) <= 5;
    if (!nearBulli) {
      toast('Nahversorger: Erst den Heim-Bulli ans Fenster holen (grüner Parkring hilft).', 'bad');
      playTone('bad');
      return true;
    }
    const taken = bulliLoad(B, 3, bulliCargoCapForLv(S.bulliCargoLv));
    if (taken > 0) expressLoadAt = elapsedGlobal;
    syncBulliMesh();
    if (taken > 0) {
      toast(`Nahversorger: ${taken} Kisten eingeladen. Am Hallenparkplatz mit E abladen (${eur(bulliCargoValueForLv(S.bulliCargoLv))} je Kiste).`, 'gold');
      playActionSfx('pickup');
    } else {
      toast(`Bulli voll: ${B.cargo}/${bulliCargoCapForLv(S.bulliCargoLv)} Kisten. Erst am Hallenparkplatz abladen.`, 'bad');
      playTone('bad');
    }
    saveState();
    return true;
  }
  if (def.action === 'fuel') {
    if (!B.driving) {
      toast('Tankstelle Hesepe: Mit dem Bulli an die Säule fahren, dann E für 10 EUR volle Tankfüllung.', '');
      return true;
    }
    const res = bulliRefuel(B, S.geld, bulliFuelCapForLv(S.bulliTankLv));
    if (res.ok) {
      S.geld = res.geld;
      syncBulliMesh();
      toast(`Vollgetankt für ${eur(GTA_BULLI.refuelCost)}. Sprit ${Math.round(B.fuel)}/${bulliFuelCapForLv(S.bulliTankLv)}.`, 'gold');
      playActionSfx('refuel');
      saveState();
      updateHUD();
    } else if (res.reason === 'voll') {
      toast('Tank ist schon voll.', '');
    } else {
      toast(`Tanken kostet ${eur(GTA_BULLI.refuelCost)}. Geld reicht nicht.`, 'bad');
      playTone('bad');
    }
    return true;
  }
  return false;
}
function parkInteract() {
  if (!B.driving || !bulliNearPark(B) || B.cargo <= 0) return false;
  const res = bulliUnload(B, S.geld, bulliCargoValueForLv(S.bulliCargoLv));
  S.geld = res.geld;
  S.bulliDeliveries = (S.bulliDeliveries || 0) + 1;
  const expressBonus = expressBonusFor(res.bonus, expressLoadAt >= 0 ? elapsedGlobal - expressLoadAt : -1, EXPRESS_CFG.windowSec);
  let expressText = '';
  if (expressBonus > 0) {
    S.geld += expressBonus;
    S.ruf = Math.max(0, Math.min(100, Math.round((S.ruf || 0) + EXPRESS_CFG.ruf)));
    S.expressDone = (S.expressDone || 0) + 1;
    expressText = ` Express: +${eur(expressBonus)} und +${EXPRESS_CFG.ruf} Ruf.`;
    console.log(`[express] bonus=${expressBonus} ruf=+${EXPRESS_CFG.ruf} elapsed=${Math.round(elapsedGlobal - expressLoadAt)}s`);
  }
  expressLoadAt = -1;
  syncBulliMesh();
  toast(`Hallenparkplatz: ${res.units} Kisten abgeladen, +${eur(res.bonus + expressBonus)}.${expressText}`, 'gold');
  rewardSparkles(18);
  spawnFloater(`+${eur(res.bonus + expressBonus)}`, 'pos');
  playTone('coin');
  saveState();
  updateHUD();
  return true;
}
function updateBulliDrive(dt) {
  let throttle = 0;
  let steer = 0;
  if (keys.has('KeyW') || keys.has('ArrowUp')) throttle += 1;
  if (keys.has('KeyS') || keys.has('ArrowDown')) throttle -= 1;
  if (keys.has('KeyA')) steer += 1;
  if (keys.has('KeyD')) steer -= 1;
  if (subStageForPeg(S.alkPeg || 0) === 2) steer += Math.sin(elapsedGlobal * 0.9) * 0.18; // Substanz: Lenkdrift Stufe 2
  if (Math.abs(joy.x) > 0.15 || Math.abs(joy.y) > 0.15) {
    steer += -joy.x;
    throttle += -joy.y;
  }
  bulliStep(B, { throttle, steer, fuelMax: bulliFuelCapForLv(S.bulliTankLv), cargoMax: bulliCargoCapForLv(S.bulliCargoLv), speedFactor: bulliSpeedFactorForLv(S.bulliTurboLv), fuelFactor: bulliFuelUseFactorForLv(S.bulliTankLv) }, dt);
  B.x = Math.max(-696, Math.min(696, B.x));
  B.z = Math.max(-696, Math.min(696, B.z));
  // Hallen-Rechteck: der Bulli fährt nicht durch die LAB-Halle.
  if (Math.abs(B.x) < 15.9 && B.z > -9.9 && B.z < 9.9) {
    const pushL = B.x + 15.9;
    const pushR = 15.9 - B.x;
    const pushN = B.z + 9.9;
    const pushS = 9.9 - B.z;
    const minPush = Math.min(pushL, pushR, pushN, pushS);
    if (minPush === pushL) B.x = -15.9;
    else if (minPush === pushR) B.x = 15.9;
    else if (minPush === pushN) B.z = -9.9;
    else B.z = 9.9;
  }
  let recklessHitNow = false;
  for (const bl of bulliBlockers) {
    const dx = B.x - bl.x;
    const dz = B.z - bl.z;
    const d = Math.hypot(dx, dz);
    const min = bl.r + 1.7;
    if (d > 0.001 && d < min) {
      if (Math.abs(B.speed) >= WANTED_CFG.recklessSpeed) recklessHitNow = true;
      B.x = bl.x + (dx / d) * min;
      B.z = bl.z + (dz / d) * min;
    }
  }
  if (!recklessHitNow && Math.abs(B.speed) >= WANTED_CFG.recklessSpeed) {
    for (const c of trafficCars) {
      if (isRecklessHit(B.speed, Math.hypot(B.x - c.state.x, B.z - c.state.z))) { recklessHitNow = true; break; }
    }
    if (!recklessHitNow) {
      for (const p of streetPeds) {
        if (isRecklessHit(B.speed, Math.hypot(B.x - p.state.x, B.z - p.state.z) * 1.4)) { recklessHitNow = true; break; }
      }
    }
  }
  if (recklessHitNow) recklessNotice();
  syncBulliMesh();
  player.position.set(B.x, hesepeGroundHeightAt(B.x, B.z) + 0.4, B.z);
  player.rotation.y = B.yaw;
  viewYaw = B.yaw;
  if (B.fuel <= 0 && !B.emptyWarned) {
    B.emptyWarned = true;
    toast('Tank leer! Zur Tankstelle Hesepe rollen und mit E für 10 EUR nachtanken.', 'bad');
    playTone('bad');
  }
}
/* Wetter über Hesepe: Klar, Bewölkt oder Regen mit Strichregen. */
const weatherState = { kind: 'Klar', t: 55 };
let weatherFogNear = GFX_VIEW_PRESETS[gfxSettings.viewRange].fogNear;
let weatherFogFar = GFX_VIEW_PRESETS[gfxSettings.viewRange].fogFar;
let weatherSunScale = 1;
const RAIN_COUNT = 650;
let rainGeo = null;
let rainLines = null;
{
  const pos = new Float32Array(RAIN_COUNT * 6);
  for (let i = 0; i < RAIN_COUNT; i++) {
    const x = (Math.random() - 0.5) * 44;
    const y = Math.random() * 22;
    const z = (Math.random() - 0.5) * 44;
    pos.set([x, y, z, x + 0.06, y - 0.55, z], i * 6);
  }
  rainGeo = new THREE.BufferGeometry();
  rainGeo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  rainLines = new THREE.LineSegments(rainGeo, new THREE.LineBasicMaterial({ color: 0xa9cfe8, transparent: true, opacity: 0.55 }));
  rainLines.visible = false;
  rainLines.frustumCulled = false;
  scene.add(rainLines);
}
function updateWeather(dt) {
  if (!photoWeatherForced) {
    weatherState.t -= dt;
    if (weatherState.t <= 0) {
      weatherState.kind = weatherAdvance(weatherState.kind, Math.random());
      weatherState.t = 45 + Math.random() * 45;
      console.log(`[weather] kind=${weatherState.kind}`);
    }
  }
  /* Fotomodus-Lichtvorschau haelt Art + Restzeit des Wetters exakt fest;
     Sicht/Nebel/Regen unten folgen weiter der wirksamen Art. */
  const look = weatherLook(weatherState.kind);
  /* Nebelziel kommt aus dem Grafik-Preset (Wetter + Innenraum beruecksichtigt)
     und wird weich angelaufen; beim Verlassen stellt sich der Preset zurueck. */
  const viewTarget = fogRangeForPreset(gfxSettings.viewRange, weatherState.kind, !!currentInteriorId);
  weatherFogNear += (viewTarget.fogNear - weatherFogNear) * Math.min(1, dt * 0.7);
  weatherFogFar += (viewTarget.fogFar - weatherFogFar) * Math.min(1, dt * 0.7);
  weatherSunScale += (look.sunScale - weatherSunScale) * Math.min(1, dt * 0.7);
  const raining = rainingNow(weatherState.kind, !!currentInteriorId) && look.rain > 0 && gfxSettings.rainFxOn;
  updateRainAudio();
  if (rainLines) {
    rainLines.visible = raining;
    if (raining) {
      const focusX = B.driving ? B.x : player.position.x;
      const focusZ = B.driving ? B.z : player.position.z;
      rainLines.position.set(focusX, 0, focusZ);
      const arr = rainGeo.attributes.position.array;
      for (let i = 0; i < RAIN_COUNT; i++) {
        const o = i * 6;
        arr[o + 1] -= 17 * dt;
        arr[o + 4] = arr[o + 1] - 0.55;
        if (arr[o + 1] < 0) {
          arr[o + 1] = 21;
          arr[o + 4] = 20.45;
        }
      }
      rainGeo.attributes.position.needsUpdate = true;
    }
  }
  const pill = $('resWeather');
  if (pill) {
    const label = currentInteriorId
      ? `Wetter: Innenraum · ${interiorDefFor(currentInteriorId).label} trocken`
      : `Wetter: ${weatherState.kind}${weatherState.kind === 'Regen' ? ' · draußen nass' : ''}`;
    if (pill.textContent !== label) pill.textContent = label;
  }
}
let lastStreetName = '';
function updateGtaHud(dt) {
  /* GTA-Name unten rechts: Wechsel mit sanftem Aufleuchten markieren. */
  const streetPill = $('streetPill');
  const streetEl = $('streetName');
  if (streetPill && streetEl) {
    const sfx = B.driving ? B.x : player.position.x;
    const sfz = B.driving ? B.z : player.position.z;
    const sName = streetNameAt(sfx, sfz, currentInteriorId);
    if (sName !== lastStreetName) {
      const firstStreet = !lastStreetName;
      lastStreetName = sName;
      streetEl.textContent = sName;
      if (!firstStreet) {
        streetPill.classList.remove('flash');
        void streetPill.offsetWidth;
        streetPill.classList.add('flash');
      }
    }
    if (photoMode) refreshPhotoCaption(sName);
  }
  /* Digitaltacho nur am Steuer: 0..95 km/h, Gang und Farbbalken. */
  const tachoPill = $('tachoPill');
  if (tachoPill) {
    tachoPill.hidden = !B.driving;
    if (B.driving) {
      const tacho = tachoForSpeed(B.speed);
      const tSpeed = $('tachoSpeed');
      if (tSpeed && tSpeed.textContent !== String(tacho.kmh)) tSpeed.textContent = String(tacho.kmh);
      const tGear = $('tachoGear');
      if (tGear && tGear.textContent !== tacho.gear) tGear.textContent = tacho.gear;
      const tFill = $('tachoBarFill');
      if (tFill) {
        tFill.style.width = `${tacho.pct}%`;
        const tCls = `band-${tacho.band}`;
        if (tFill.className !== tCls) tFill.className = tCls;
      }
    }
  }
  const panel = $('drivePanel');
  if (panel) {
    panel.hidden = !B.driving;
    if (B.driving) {
      const speedEl = $('driveSpeed');
      if (speedEl) speedEl.textContent = `${Math.round(Math.abs(B.speed) * 3.6)} km/h`;
      const fuelEl = $('driveFuelText');
      if (fuelEl) fuelEl.textContent = `${Math.round(B.fuel)}/${bulliFuelCapForLv(S.bulliTankLv)}`;
      const bar = $('driveFuelBar');
      if (bar) {
        bar.style.width = `${Math.min(100, Math.round((B.fuel / Math.max(1, bulliFuelCapForLv(S.bulliTankLv))) * 100))}%`;
        bar.classList.toggle('low', B.fuel < 20);
      }
      const cargoEl = $('driveCargo');
      if (cargoEl) cargoEl.textContent = `Ladung ${B.cargo}/${bulliCargoCapForLv(S.bulliCargoLv)}`;
      const radioEl = $('driveRadioText');
      if (radioEl) { const rt = radioStationName(radioMode); if (radioEl.textContent !== rt) radioEl.textContent = rt; }
    }
  }
  const yawNow = B.driving ? B.yaw : viewYaw;
  const deg = Math.round((((Math.PI - Math.atan2(Math.sin(yawNow), Math.cos(yawNow))) * 180 / Math.PI) + 360) % 360);
  const comp = $('compass');
  if (comp) comp.textContent = `${headingText(yawNow)} · ${deg}°`;
  const prompt = $('doorPrompt');
  if (prompt) {
    let html = '';
    if (currentInteriorId && !B.driving) {
      const idef = interiorDefFor(currentInteriorId);
      const svc = worldService(idef);
      const svcD = Math.hypot(player.position.x - svc.x, player.position.z - svc.z);
      if (nearInteriorExit()) html = `<span class="key">E</span>${idef.name} verlassen · zurück auf den Gehweg`;
      else if (svcD < 2.8) html = `<span class="key">E</span>${idef.service.label}`;
      else html = `<span class="key">E</span>${idef.label}: Schalter vorn · Ausgang am Ring an der Tür`;
    } else if (B.driving && bulliNearPark(B) && B.cargo > 0) {
      html = `<span class="key">E</span>Abladen am Hallenparkplatz: ${B.cargo} Kisten für ${eur(B.cargo * bulliCargoValueForLv(S.bulliCargoLv))}`;
    } else if (!B.driving && wantedStarsNow() > 0 && wantedNearOffice()) {
      html = `<span class="key">E</span>Buße zahlen: ${eur(wantedFineNow())} (${wantedStarsText(wantedStarsNow())}) – sauber ohne Festnahme`;
    } else {
      const focusX = B.driving ? B.x : player.position.x;
      const focusZ = B.driving ? B.z : player.position.z;
      const def = nearestDoorway(focusX, focusZ, B.driving ? 3.4 : 2.6);
      if (def) {
        if (def.action === 'fuel' && B.driving) html = `<span class="key">E</span>Tankstelle: volltanken für ${eur(GTA_BULLI.refuelCost)} (Sprit ${Math.round(B.fuel)}/${bulliFuelCapForLv(S.bulliTankLv)})`;
        else if (def.action === 'load' && B.driving) html = `<span class="key">E</span>${def.name}: Kisten in den Bulli laden`;
        else if (def.action === 'load' && !B.driving) html = `<span class="key">E</span>${def.name} betreten · Innenraum`;
        else if (def.action === 'privat') html = `<span class="key">E</span>Privathaus betreten · zuhause nutzen oder kaufen`;
        else if (def.action === 'fuel' && !B.driving) html = `<span class="key">E</span>${def.name} betreten · Innenraum`;
        else html = `<span class="key">E</span>${def.name} betreten · Innenraum`;
      } else if (!B.driving && bulliCanEnter(B, player.position.x, player.position.z)) {
        html = `<span class="key">F</span>Heim-Bulli einsteigen · Sprit ${Math.round(B.fuel)}/${bulliFuelCapForLv(S.bulliTankLv)}, Ladung ${B.cargo}/${bulliCargoCapForLv(S.bulliCargoLv)}`;
      } else if (!B.driving) {
        const nearStop = nearestBusStop(player.position.x, player.position.z);
        if (nearStop) {
          const locked = busIsLocked(wantedStarsNow());
          const fare = busFareFor(busContextNow());
          html = locked
            ? `<span class="key">B</span>Bus ab ${nearStop.stop.label}: gesperrt (${wantedStarsText(wantedStarsNow())})`
            : `<span class="key">B</span>Bus ab ${nearStop.stop.label}: Ziel wählen (${fare > 0 ? eur(fare) : 'gratis'})`;
        }
      }
    }
    if (html) {
      prompt.hidden = false;
      if (prompt.dataset.html !== html) { prompt.innerHTML = html; prompt.dataset.html = html; }
    } else {
      prompt.hidden = true;
      prompt.dataset.html = '';
    }
  }
  updateMinimap(dt);
}
let minimapTimer = 0;
function updateMinimap(dt) {
  minimapTimer -= dt;
  if (minimapTimer > 0) return;
  minimapTimer = 0.18;
  const cv = $('minimap');
  if (!cv || !cv.getContext) return;
  const g = cv.getContext('2d');
  const W = cv.width;
  const H = cv.height;
  const mx = (x) => ((x + 56) / 118) * W;
  const mz = (z) => ((z + 8) / 74) * H;
  g.fillStyle = '#46523a';
  g.fillRect(0, 0, W, H);
  const badge = $('interiorBadge');
  if (currentInteriorId) {
    const idef = interiorDefFor(currentInteriorId);
    const ix = (x) => ((x - (idef.ox - ROOM_CFG.w / 2)) / ROOM_CFG.w) * W;
    const iz = (z) => ((z - (idef.oz - ROOM_CFG.d / 2)) / ROOM_CFG.d) * H;
    g.fillStyle = '#8a7a5c';
    g.fillRect(ix(idef.ox - ROOM_CFG.w / 2), iz(idef.oz - ROOM_CFG.d / 2), W, H);
    g.strokeStyle = '#f3e9cf';
    g.lineWidth = 2;
    g.strokeRect(2, 2, W - 4, H - 4);
    const svc = worldService(idef);
    g.fillStyle = '#f2b705';
    g.beginPath();
    g.arc(ix(svc.x), iz(svc.z), 3.2, 0, Math.PI * 2);
    g.fill();
    g.fillStyle = '#a8e063';
    g.beginPath();
    g.arc(ix(idef.ox), iz(idef.oz + ROOM_CFG.exitZ), 3.6, 0, Math.PI * 2);
    g.fill();
    g.strokeStyle = '#ffffff';
    g.lineWidth = 1.6;
    g.beginPath();
    g.moveTo(ix(player.position.x), iz(player.position.z));
    g.lineTo(ix(player.position.x + Math.sin(viewYaw) * 1.5), iz(player.position.z + Math.cos(viewYaw) * 1.5));
    g.stroke();
    g.fillStyle = '#ffffff';
    g.beginPath();
    g.arc(ix(player.position.x), iz(player.position.z), 2.6, 0, Math.PI * 2);
    g.fill();
    if (badge) {
      badge.hidden = false;
      const bt = `${idef.label} · ${idef.name}`;
      if (badge.textContent !== bt) badge.textContent = bt;
    }
    return;
  }
  if (badge) badge.hidden = true;
  g.fillStyle = '#8a8578';
  g.fillRect(mx(-20), mz(28), mx(20) - mx(-20), mz(36) - mz(28));
  g.fillStyle = '#d8d0bd';
  g.fillRect(mx(-14), mz(-8), mx(14) - mx(-14), mz(8) - mz(-8));
  g.fillStyle = '#9a9484';
  for (const b of VILLAGE_BUILDINGS) {
    g.fillRect(mx(b[1] - b[3] / 2), mz(b[2] - b[4] / 2), Math.max(2, (b[3] / 118) * W), Math.max(2, (b[4] / 74) * H));
  }
  g.fillStyle = '#ffc93c';
  for (const def of DOORWAY_DEFS) {
    const pr = 2.4 + Math.sin(elapsedGlobal * 3.2 + def.x) * 1.0;
    g.beginPath();
    g.arc(mx(def.x), mz(def.z), Math.max(1.4, pr), 0, Math.PI * 2);
    g.fill();
    g.strokeStyle = 'rgba(255,201,60,0.55)';
    g.lineWidth = 1;
    g.beginPath();
    g.arc(mx(def.x), mz(def.z), Math.max(2.2, pr + 1.8), 0, Math.PI * 2);
    g.stroke();
  }
  for (const c of trafficCars) {
    g.fillStyle = c.state.kind === 'police' ? '#6ea8ff' : (c.state.kind === 'hatchback' ? '#9fd67a' : '#e8e4d8');
    g.beginPath();
    g.arc(mx(c.state.x), mz(c.state.z), 2.6, 0, Math.PI * 2);
    g.fill();
    if (c.state.braking) {
      g.strokeStyle = '#ff8c42';
      g.lineWidth = 1.2;
      g.beginPath();
      g.arc(mx(c.state.x), mz(c.state.z), 4.2, 0, Math.PI * 2);
      g.stroke();
    }
  }
  g.fillStyle = '#ffffff';
  for (const p of streetPeds) {
    g.beginPath();
    g.arc(mx(p.state.x), mz(p.state.z), 1.7, 0, Math.PI * 2);
    g.fill();
  }
  g.fillStyle = '#ff8c42';
  g.beginPath();
  g.arc(mx(B.x), mz(B.z), 3.2, 0, Math.PI * 2);
  g.fill();
  const fx = B.driving ? B.x : player.position.x;
  const fz = B.driving ? B.z : player.position.z;
  const fyaw = B.driving ? B.yaw : viewYaw;
  g.strokeStyle = '#ffffff';
  g.lineWidth = 1.6;
  g.beginPath();
  g.moveTo(mx(fx), mz(fz));
  g.lineTo(mx(fx + Math.sin(fyaw) * 4), mz(fz + Math.cos(fyaw) * 4));
  g.stroke();
  g.fillStyle = '#ffffff';
  g.beginPath();
  g.arc(mx(fx), mz(fz), 2.6, 0, Math.PI * 2);
  g.fill();
}

// Registration desk and waiting area
box(scene, 3.6, 0.95, 1.0, 0x6b4f2a, -8, FLOOR_Y + 0.48, 4.5);
box(scene, 3.8, 0.12, 1.2, 0x8a6a3d, -8, FLOOR_Y + 1.0, 4.5);
box(scene, 0.8, 0.55, 0.08, 0x171a17, -8.7, FLOOR_Y + 1.35, 4.25);
box(scene, 2.4, 0.45, 0.55, 0x7a5a35, -3.2, FLOOR_Y + 0.35, 6.3);
box(scene, 2.4, 0.45, 0.55, 0x7a5a35, 0.8, FLOOR_Y + 0.35, 6.3);
addSign('ANMELDUNG', -8, FLOOR_Y + 3.2, 3.55, 3.2);
addObstacle(-8, 4.5, 1.7);
addObstacle(-3.2, 6.3, 1.2);
addObstacle(0.8, 6.3, 1.2);
// Beds
const BED_SLOTS = [
  [-11.5, -5.8], [-9.0, -5.8], [-6.5, -5.8], [-4.0, -5.8],
  [-11.5, -2.6], [-9.0, -2.6], [-6.5, -2.6], [-4.0, -2.6]
];
const bedMeshes = [];
const bedFx = []; // Feature d-beds: Brand-Overlays je Bett (Mesh, kein Speicher)
for (const [bx, bz] of BED_SLOTS) {
  const g = new THREE.Group();
  g.position.set(bx, FLOOR_Y, bz);
  box(g, 1.5, 0.32, 2.25, 0x6b4f2a, 0, 0.3, 0);
  box(g, 1.35, 0.22, 2.1, 0xf0ead8, 0, 0.52, 0);
  box(g, 1.35, 0.14, 1.25, 0x3d6b7a, 0, 0.62, 0.38);
  box(g, 0.95, 0.18, 0.5, 0xffffff, 0, 0.66, -0.75);
  box(g, 1.5, 0.75, 0.14, 0x6b4f2a, 0, 0.65, -1.1);
  scene.add(g);
  bedMeshes.push(g);
  const bedFlameMat = new THREE.MeshBasicMaterial({ color: 0xff8a24 });
  const bedFlameMat2 = new THREE.MeshBasicMaterial({ color: 0xffc93c });
  const bedSmokeMat = new THREE.MeshBasicMaterial({ color: 0x8a8a90, transparent: true, opacity: 0.35 });
  const bedCharMesh = box(g, 1.3, 0.1, 2.0, 0x241f1c, 0, 0.70, 0.1); bedCharMesh.visible = false;
  const bedFlame1 = box(g, 0.5, 0.7, 0.5, bedFlameMat, -0.3, 1.05, -0.4); bedFlame1.visible = false;
  const bedFlame2 = box(g, 0.4, 0.55, 0.4, bedFlameMat2, 0.3, 0.98, 0.45); bedFlame2.visible = false;
  const bedSmoke1 = box(g, 0.55, 0.4, 0.55, bedSmokeMat, 0.15, 1.5, 0.1); bedSmoke1.visible = false;
  const bedSmoke2 = box(g, 0.45, 0.35, 0.45, bedSmokeMat, -0.1, 1.85, -0.2); bedSmoke2.visible = false;
  bedFx.push({ char: bedCharMesh, flame1: bedFlame1, flame2: bedFlame2, smoke1: bedSmoke1, smoke2: bedSmoke2 });
  addObstacle(bx, bz, 1.05);
}
function updateBeds() {
  bedMeshes.forEach((b, i) => { b.visible = i < capacity(); });
}

// Kitchen
box(scene, 4.8, 0.95, 1.1, 0x8a6a3d, 8, FLOOR_Y + 0.48, -5.3);
box(scene, 5.0, 0.12, 1.3, 0xd8d0bd, 8, FLOOR_Y + 1.0, -5.3);
cyl(scene, 0.32, 0.32, 0.32, 0x555850, 6.8, FLOOR_Y + 1.22, -5.3);
cyl(scene, 0.26, 0.26, 0.26, 0x777a70, 8.0, FLOOR_Y + 1.19, -5.3);
cyl(scene, 0.3, 0.3, 0.3, 0x555850, 9.2, FLOOR_Y + 1.21, -5.3);
box(scene, 0.9, 0.7, 0.9, 0xd97b29, 11.2, FLOOR_Y + 0.35, -5.8);
box(scene, 0.9, 0.7, 0.9, 0xd97b29, 11.2, FLOOR_Y + 1.05, -5.8);
addSign('KÜCHE', 8, FLOOR_Y + 3.2, -6.9, 3.2);
addObstacle(8, -5.3, 2.1);
addObstacle(11.2, -5.8, 0.8);

// Showers
const showerGlass = new THREE.MeshStandardMaterial({ color: 0x9fc6c9, transparent: true, opacity: 0.5, roughness: 0.25 });
for (const sz of [-2.6, 1.4]) {
  box(scene, 1.7, 2.3, 1.7, showerGlass, 12.3, FLOOR_Y + 1.15, sz);
  cyl(scene, 0.08, 0.08, 0.7, 0x888888, 12.3, FLOOR_Y + 2.0, sz);
  addObstacle(12.3, sz, 1.15);
}
addSign('DUSCHEN', 11, FLOOR_Y + 3.4, -3.6, 3.0);

// Office
box(scene, 3.4, 0.9, 1.0, 0x5c4a33, 9, FLOOR_Y + 0.45, 4.8);
box(scene, 0.75, 0.5, 0.08, 0x171a17, 9.6, FLOOR_Y + 1.25, 4.55);
addSign('BERATUNG', 9, FLOOR_Y + 3.2, 3.6, 3.2);
addObstacle(9, 4.8, 1.6);

// Police office and workshop
box(scene, 2.8, 0.9, 0.9, 0x3b4a5a, -11, FLOOR_Y + 0.45, 5.3);
box(scene, 2.8, 0.18, 0.95, 0x2b5aa6, -11, FLOOR_Y + 0.95, 5.3);
addSign('POLIZEI', -11, FLOOR_Y + 3.1, 4.0, 2.9, '#23354d');
addObstacle(-11, 5.3, 1.5);

const workshopShelf = new THREE.Group();
workshopShelf.position.set(0, FLOOR_Y, -6.3);
box(workshopShelf, 0.16, 2.0, 0.7, 0x6b4f2a, -1.6, 1.0, 0);
box(workshopShelf, 0.16, 2.0, 0.7, 0x6b4f2a, 1.6, 1.0, 0);
for (const sy of [0.45, 1.1, 1.75]) box(workshopShelf, 3.4, 0.12, 0.75, 0x8a6a3d, 0, sy, 0);
box(workshopShelf, 0.75, 0.55, 0.6, 0xb23a2e, -0.9, 0.8, 0);
box(workshopShelf, 0.75, 0.55, 0.6, 0xe0a100, 0.15, 1.45, 0);
box(workshopShelf, 0.75, 0.55, 0.6, 0x3d6b7a, 1.0, 0.8, 0);
scene.add(workshopShelf);
addSign('WERKSTATT', 0, FLOOR_Y + 3.6, -7.0, 3.2);
addObstacle(0, -6.3, 1.7);
// Privathaus-Ecke (Suedost): Haus-Modell + parkendes Privatauto.
// Sichtbar und skaliert nach Stufe; Kauf per E (oder Shop-Knoepfe).
const PRIV_HAUS_POS = { x: 11.8, z: 6.9 };
const PRIV_AUTO_POS = { x: 9.4, z: 6.9 };
const privHausWallMat = mat(0xd8c9a8);
const privHausRoofMat = mat(0x8a5a44);
const privHausGroup = new THREE.Group();
privHausGroup.position.set(PRIV_HAUS_POS.x, FLOOR_Y, PRIV_HAUS_POS.z);
box(privHausGroup, 2.6, 1.15, 1.9, privHausWallMat, 0, 0.58, 0);
{
  const roof = new THREE.Mesh(new THREE.ConeGeometry(2.05, 0.85, 4), privHausRoofMat);
  roof.position.y = 1.58;
  roof.rotation.y = Math.PI / 4;
  roof.castShadow = true;
  privHausGroup.add(roof);
}
box(privHausGroup, 0.55, 0.85, 0.08, 0x6b4f2a, 0.1, 0.43, 0.99);
box(privHausGroup, 0.45, 0.4, 0.08, 0xffe9a8, -0.8, 0.72, 0.99);
box(privHausGroup, 0.45, 0.4, 0.08, 0xffe9a8, 0.9, 0.72, 0.99);
scene.add(privHausGroup);
addSign('PRIVATHAUS', PRIV_HAUS_POS.x, FLOOR_Y + 3.4, PRIV_HAUS_POS.z - 1.15, 2.2);
addObstacle(PRIV_HAUS_POS.x, PRIV_HAUS_POS.z, 1.45);
const privAutoBodyMat = mat(0x9aa0a8);
const privAutoGroup = new THREE.Group();
privAutoGroup.position.set(PRIV_AUTO_POS.x, FLOOR_Y, PRIV_AUTO_POS.z);
box(privAutoGroup, 1.5, 0.5, 2.9, privAutoBodyMat, 0, 0.45, 0);
box(privAutoGroup, 1.3, 0.45, 1.5, 0x2e3d4d, 0, 0.92, -0.1);
for (const [wx, wz] of [[-0.72, 0.95], [0.72, 0.95], [-0.72, -0.95], [0.72, -0.95]]) {
  const wheel = cyl(privAutoGroup, 0.3, 0.3, 0.18, 0x1c1e22, wx, 0.3, wz);
  wheel.rotation.z = Math.PI / 2;
}
scene.add(privAutoGroup);
addObstacle(PRIV_AUTO_POS.x, PRIV_AUTO_POS.z, 1.35);
function syncWealthMeshes() {
  const h = S.privHausStufe || 0;
  const a = S.privAutoStufe || 0;
  privHausGroup.visible = h >= 1;
  const hs = [0.8, 0.85, 1.0, 1.15][h];
  privHausGroup.scale.set(hs, hs, hs);
  privHausWallMat.color.setHex(h >= 3 ? 0xf3ead2 : 0xd8c9a8);
  privHausRoofMat.color.setHex([0x8a5a44, 0x8a7a68, 0x8a5a44, 0xc9a24a][h]);
  privAutoGroup.visible = a >= 1;
  const as = [0.85, 0.9, 1.0, 1.08][a];
  privAutoGroup.scale.set(as, as, as);
  privAutoBodyMat.color.setHex([0x9aa0a8, 0x9aa0a8, 0x3d6b9a, 0x23232a][a]);
}

const targetMarker = new THREE.Mesh(
  new THREE.ConeGeometry(0.42, 0.9, 4),
  new THREE.MeshBasicMaterial({ color: 0xf2b705 })
);
targetMarker.rotation.x = Math.PI;
targetMarker.visible = false;
scene.add(targetMarker);

const eventMarker = new THREE.Mesh(
  new THREE.ConeGeometry(0.5, 1.1, 4),
  new THREE.MeshBasicMaterial({ color: 0xb23a2e })
);
eventMarker.rotation.x = Math.PI;
eventMarker.visible = false;
scene.add(eventMarker);
// People and robot factory
function limb(parent, x, y, z, w, h, d, color) {
  const g = new THREE.Group();
  g.position.set(x, y, z);
  const m = box(g, w, h, d, color, 0, -h / 2, 0);
  m.castShadow = true;
  parent.add(g);
  return g;
}

function makePerson(bodyColor, skinColor, capColor = null, vest = false) {
  const g = new THREE.Group();
  const legL = limb(g, -0.14, 0.78, 0, 0.17, 0.74, 0.2, 0x3a3f4a);
  const legR = limb(g, 0.14, 0.78, 0, 0.17, 0.74, 0.2, 0x3a3f4a);
  box(legL, 0.18, 0.09, 0.3, 0x2c2620, 0, -0.72, 0.05);
  box(legR, 0.18, 0.09, 0.3, 0x2c2620, 0, -0.72, 0.05);
  const armL = limb(g, -0.37, 1.42, 0, 0.14, 0.62, 0.17, bodyColor);
  const armR = limb(g, 0.37, 1.42, 0, 0.14, 0.62, 0.17, bodyColor);
  for (const arm of [armL, armR]) {
    const hand = new THREE.Mesh(new THREE.SphereGeometry(0.085, 10, 8), mat(skinColor));
    hand.position.set(0, -0.66, 0.01);
    arm.add(hand);
  }
  box(g, 0.48, 0.24, 0.29, 0x333945, 0, 0.84, 0);
  box(g, 0.54, 0.56, 0.31, bodyColor, 0, 1.2, 0);
  box(g, 0.56, 0.16, 0.33, bodyColor, 0, 1.42, 0);
  if (vest) box(g, 0.58, 0.5, 0.35, 0xe07b24, 0, 1.2, 0);
  box(g, 0.2, 0.18, 0.06, skinColor, 0, 1.38, 0.17);
  const neck = cyl(g, 0.09, 0.11, 0.14, skinColor, 0, 1.54, 0);
  neck.castShadow = false;
  const head = new THREE.Mesh(new THREE.SphereGeometry(0.25, 20, 16), mat(skinColor));
  head.position.y = 1.78;
  head.scale.set(0.92, 1.08, 0.98);
  head.castShadow = true;
  g.add(head);
  if (capColor !== null) {
    cyl(g, 0.27, 0.28, 0.13, capColor, 0, 1.99, 0);
    box(g, 0.4, 0.06, 0.3, capColor, 0, 1.95, 0.3);
  } else {
    const hair = new THREE.Mesh(new THREE.SphereGeometry(0.26, 16, 12), mat(0x3a2c22));
    hair.position.set(0, 1.87, -0.03);
    hair.scale.set(0.95, 0.72, 1);
    hair.castShadow = true;
    g.add(hair);
  }
  const stink = new THREE.Group();
  const stinkMat = mat(0x6b4f2a);
  for (const [sx, sy, sz, sr] of [[0, 2.18, 0, 0.17], [0.14, 2.34, 0.05, 0.13], [-0.12, 2.3, -0.06, 0.11]]) {
    const puff = new THREE.Mesh(new THREE.SphereGeometry(sr, 10, 8), stinkMat);
    puff.position.set(sx, sy, sz);
    stink.add(puff);
  }
  stink.visible = false;
  g.add(stink);
  g.userData = { legL, legR, armL, armR, phase: Math.random() * 6, robot: false, stinkMarker: stink, stinky: false };
  g.position.y = FLOOR_Y;
  return g;
}

function makeRobot() {
  const g = new THREE.Group();
  const metal = new THREE.MeshStandardMaterial({ color: 0x9aa3ab, roughness: 0.35, metalness: 0.65 });
  const dark = new THREE.MeshStandardMaterial({ color: 0x3c4247, roughness: 0.5, metalness: 0.4 });
  const armL = limb(g, -0.52, 1.32, 0, 0.16, 0.62, 0.18, metal);
  const armR = limb(g, 0.52, 1.32, 0, 0.16, 0.62, 0.18, metal);
  box(g, 0.78, 0.88, 0.56, metal, 0, 1.12, 0);
  box(g, 0.6, 0.34, 0.08, 0x2a9d8f, 0, 1.22, 0.31);
  box(g, 0.58, 0.48, 0.52, metal, 0, 1.82, 0);
  const eye = new THREE.Mesh(new THREE.SphereGeometry(0.13, 14, 12), new THREE.MeshBasicMaterial({ color: 0xf2b705 }));
  eye.position.set(0, 1.86, 0.29);
  g.add(eye);
  cyl(g, 0.035, 0.035, 0.42, dark, 0.18, 2.25, 0);
  const wheel = cyl(g, 0.36, 0.36, 0.24, dark, 0, 0.38, 0);
  wheel.rotation.z = Math.PI / 2;
  g.userData = { legL: armL, legR: armR, armL, armR, wheel, phase: 0, robot: true };
  g.position.y = FLOOR_Y;
  return g;
}

function animateActor(obj, dt, moving) {
  const ud = obj.userData;
  if (!ud) return;
  ud.phase += dt * (moving ? 9.5 : 1.6);
  const sw = npcSwing(ud.phase, moving);
  if (ud.legL) ud.legL.rotation.x = sw.legL;
  if (ud.legR) ud.legR.rotation.x = sw.legR;
  if (ud.armL && !ud.robot) ud.armL.rotation.x = sw.armL;
  if (ud.armR && !ud.robot) ud.armR.rotation.x = sw.armR;
  if (ud.robot && ud.wheel) ud.wheel.rotation.x += dt * (moving ? 8 : 0);
  if (!ud.dead) obj.rotation.z = sw.sway;
  obj.position.y = FLOOR_Y + sw.bob;
}
function facePlayerTurn(obj) {
  if (!obj || obj.userData.dead || !obj.visible) return;
  const dx = player.position.x - obj.position.x;
  const dz = player.position.z - obj.position.z;
  if (Math.hypot(dx, dz) > 3.2 || Math.hypot(dx, dz) < 0.05) return;
  obj.rotation.y = lerpAngle(obj.rotation.y, Math.atan2(dx, dz), 0.12);
}

function lerpAngle(a, b, t) {
  let d = (b - a) % (Math.PI * 2);
  if (d > Math.PI) d -= Math.PI * 2;
  if (d < -Math.PI) d += Math.PI * 2;
  return a + d * t;
}

function moveTowards(obj, tx, tz, dt, speed) {
  const dx = tx - obj.position.x;
  const dz = tz - obj.position.z;
  const dist = Math.hypot(dx, dz);
  if (dist < 0.16) {
    animateActor(obj, dt, false);
    return true;
  }
  const step = Math.min(dist, speed * dt);
  obj.position.x += (dx / dist) * step;
  obj.position.z += (dz / dist) * step;
  obj.rotation.y = lerpAngle(obj.rotation.y, Math.atan2(dx, dz), Math.min(1, dt * 10));
  animateActor(obj, dt, true);
  return dist - step < 0.16;
}

const player = makePerson(0x33526b, SKIN[1], 0xe07b24, true);
player.position.set(0, FLOOR_Y, 5.4);
player.rotation.y = Math.PI;
// First person view: yaw PI faces north (-z) into the rooms.
let viewYaw = Math.PI;
let viewPitch = -0.06;
let bobPhase = 0;
let bobAmp = 0;
player.visible = false;
scene.add(player);

/* CITY_LIFE_LOGIC_BEGIN */
/* Reine Logik für Portal-Innenräume, Straßenverkehr und Fußgänger.
   Keine DOM- oder 3D-Abhängigkeiten: der lokale Test liest diesen
   Block direkt und prüft Übergänge, Bremsung und Laufen. */
const TRAFFIC_CFG = { minX: -36, maxX: 36, brakeDist: 6, eastLane: 33.2, westLane: 30.8 };
const PED_CFG = { minX: -34, maxX: 34, southZ: 29.1, northZ: 34.9, pauseXs: [-19, -5.5, 8, 20] };
const ROOM_CFG = { w: 14, d: 10, h: 4.5, wallT: 0.35, boundX: 6.4, boundMinZ: -4.4, boundMaxZ: 4.6, spawnZ: 3.8, exitZ: 4.3, doorHalf: 0.9, doorH: 2.55 };
const INTERIOR_LIST = [
  { id: 'bank', name: 'Sparkasse Hesepe', label: 'Bankfiliale', ox: 320, oz: -320, service: { x: 0, z: -2.4, label: 'Schalter: Zinsen · Kredit · Rückzahlung' }, npcShirt: 0x2a6b7a },
  { id: 'baumarkt', name: 'Baumarkt', label: 'Baumarkt', ox: 376, oz: -320, service: { x: 3.2, z: -2.2, label: 'Werkzeug · Reinigung · Waffen' }, npcShirt: 0xd96a1e },
  { id: 'nahversorger', name: 'Nahversorger', label: 'Nahversorger', ox: 432, oz: -320, service: { x: -3.2, z: -2.2, label: 'Kasse: Essen · Kaffee · Zigaretten · Rasiermesser' }, npcShirt: 0x3f7a4a },
  { id: 'tankstelle', name: 'Tankstelle', label: 'Tankstelle', ox: 488, oz: -320, service: { x: 0, z: -2.4, label: 'Säule · Öl · Bulli-Service' }, npcShirt: 0xb23a2e },
  { id: 'privathaus', name: 'Privathaus', label: 'Privathaus', ox: 544, oz: -320, service: { x: 3.6, z: -3.2, label: 'Zuhause: Schlafen · Essen · Duschen · Reparieren' }, npcShirt: 0x6a5a8a }
];
function interiorDefFor(id) {
  for (const d of INTERIOR_LIST) if (d.id === id) return d;
  return null;
}
function interiorSpawnFor(id) {
  const d = interiorDefFor(id);
  if (!d) return null;
  return { x: d.ox, z: d.oz + ROOM_CFG.spawnZ, yaw: Math.PI };
}
function exitYawFor(id) { return id === 'tankstelle' ? Math.PI : 0; }
function interiorReturnFor(doorDef) {
  return { x: doorDef.x, z: doorDef.z, y: doorDef.id === 'privathaus' ? 0.12 : 0, yaw: exitYawFor(doorDef.id) };
}
function isDuskElev(elev) { return elev < 0.18; }
function rainingNow(kind, indoors) { return kind === 'Regen' && !indoors; }
function trafficStep(car, dt, blockers) {
  const cfg = TRAFFIC_CFG;
  dt = Math.max(0, dt || 0);
  let ahead = null;
  for (const b of blockers || []) {
    if (Math.abs(b.z - car.laneZ) > 2.4) continue;
    const a = (b.x - car.x) * car.dir;
    if (a > 0 && a < cfg.brakeDist && (ahead === null || a < ahead)) ahead = a;
  }
  let target = car.cruise;
  if (ahead !== null) {
    const f = Math.max(0, Math.min(1, (ahead - 2.2) / 3.8));
    target = car.cruise * f;
  }
  const rate = target < car.speed ? 4.5 : 1.8;
  car.speed += (target - car.speed) * Math.min(1, dt * rate);
  if (target === 0 && car.speed < 0.02) car.speed = 0;
  car.braking = ahead !== null && target < car.cruise * 0.98;
  car.ahead = ahead;
  car.x += car.dir * car.speed * dt;
  car.z = car.laneZ;
  car.wheelSpin = (car.wheelSpin || 0) + car.speed * dt / 0.34;
  if (car.dir > 0 && car.x >= cfg.maxX) { car.dir = -1; car.laneZ = cfg.westLane; car.x = cfg.maxX; }
  else if (car.dir < 0 && car.x <= cfg.minX) { car.dir = 1; car.laneZ = cfg.eastLane; car.x = cfg.minX; }
  return car;
}
function pedNextPauseX(ped) {
  let best = null;
  let bestA = Infinity;
  for (const px of PED_CFG.pauseXs) {
    const a = (px - ped.x) * ped.dir;
    if (a > 0.5 && a < bestA) { bestA = a; best = px; }
  }
  return best;
}
function pedStep(ped, dt) {
  dt = Math.max(0, dt || 0);
  if (ped.pauseT > 0) {
    ped.pauseT -= dt;
    ped.moving = false;
    if (ped.pauseT <= 0) { ped.pauseT = 0; ped.pauseX = pedNextPauseX(ped); }
    return ped;
  }
  const prevX = ped.x;
  ped.x += ped.dir * ped.speed * dt;
  ped.moving = true;
  ped.phase = (ped.phase || 0) + dt * 9.5;
  if (ped.pauseX !== null && ped.pauseX !== undefined) {
    const px = ped.pauseX;
    const crossed = ped.dir > 0 ? (prevX < px && ped.x >= px) : (prevX > px && ped.x <= px);
    if (crossed) {
      ped.x = px;
      ped.pauseT = ped.pauseDur || 3;
      ped.pauseX = null;
      ped.moving = false;
      return ped;
    }
  }
  if (ped.dir > 0 && ped.x >= PED_CFG.maxX) { ped.x = PED_CFG.maxX; ped.dir = -1; ped.pauseX = pedNextPauseX(ped); }
  else if (ped.dir < 0 && ped.x <= PED_CFG.minX) { ped.x = PED_CFG.minX; ped.dir = 1; ped.pauseX = pedNextPauseX(ped); }
  return ped;
}
/* CITY_LIFE_LOGIC_END */

/* Innenräume: fünf möblierte Räume an ferner Szenenposition. Die
   Außenwelt liegt hunderte Meter entfernt und wird nicht gezeichnet,
   Regen bleibt draußen. Zu Fuß am goldenen Ring E öffnet die Tür,
   der grün-goldene Ring im Raum führt exakt zurück auf den Gehweg. */
let currentInteriorId = null;
let interiorReturn = null;
let portalFadeBusy = false;
let interiorHomeIdx = 0;
const interiorRooms = {};
function intObstacle(def, lx, lz, r) { addObstacle(def.ox + lx, def.oz + lz, r); }
function worldService(def) { return { x: def.ox + def.service.x, z: def.oz + def.service.z }; }
function nearInteriorExit() {
  const def = interiorDefFor(currentInteriorId);
  if (!def) return false;
  return Math.hypot(player.position.x - def.ox, player.position.z - (def.oz + ROOM_CFG.exitZ)) < 2.4;
}
function setInteriorLights(activeId) {
  for (const [rid, room] of Object.entries(interiorRooms)) if (room.light) room.light.visible = rid === activeId;
}
function enterInteriorNow(id) {
  const def = interiorDefFor(id);
  const door = DOORWAY_DEFS.find((d) => d.id === id);
  if (!def || !door || B.driving || portalFadeBusy || currentInteriorId) return false;
  interiorReturn = interiorReturnFor(door);
  currentInteriorId = id;
  const sp = interiorSpawnFor(id);
  player.position.set(sp.x, 0, sp.z);
  viewYaw = sp.yaw;
  viewPitch = -0.04;
  setInteriorLights(id);
  applyCurrentGfxSettings();
  skyDome.position.set(sp.x, 0, sp.z);
  const cap = $('mapCaption');
  if (cap) cap.textContent = def.label;
  toast(`${def.label}: ${def.name}. E am Schalter, Ausgang am Ring an der Tür.`, 'gold');
  playActionSfx('portal');
  updateHUD();
  return true;
}
function exitInteriorNow() {
  if (!currentInteriorId || !interiorReturn) return false;
  const r = interiorReturn;
  currentInteriorId = null;
  interiorReturn = null;
  setInteriorLights(null);
  applyCurrentGfxSettings();
  skyDome.position.set(0, 0, 0);
  player.position.set(r.x, r.y, r.z);
  viewYaw = r.yaw;
  viewPitch = -0.04;
  const cap = $('mapCaption');
  if (cap) cap.textContent = 'Hesepe';
  toast('Zurück auf der Hesepe-Straße.', 'ok');
  playActionSfx('portal');
  saveState();
  updateHUD();
  return true;
}
function fadePortal(mid) {
  if (portalFadeBusy) return false;
  portalFadeBusy = true;
  const veil = $('fadeVeil');
  if (veil) veil.classList.add('on');
  setTimeout(() => {
    mid();
    if (veil) veil.classList.remove('on');
    setTimeout(() => { portalFadeBusy = false; }, 240);
  }, 230);
  return true;
}

/* Bus-Schnellreise (B) + Hesepe-Auftraege (N): reine Regeln und
   Zustandsmaschine liegen in hesepe_world.js, hier nur HUD, Fade-
   Teleport und Auszahlung in den Spielstand. */
let busModalOpen = false;
let busChipText = '';
let contractChipText = '';
let contractHudKey = '';
function busContextNow() {
  return {
    x: player.position.x, z: player.position.z,
    geld: S.geld, ruf: S.ruf, day: S.dayNum || 1,
    wanted: wantedStarsNow(), driving: B.driving
  };
}
function closeBusModal() {
  busModalOpen = false;
  const modal = $('busModal');
  if (modal) modal.hidden = true;
}
function openBusModal() {
  const modal = $('busModal');
  const list = $('busStopList');
  const info = $('busModalInfo');
  if (!modal || !list) return false;
  if (B.driving) { toast('Bus geht nur zu Fuß. Erst mit F aussteigen.', 'bad'); playTone('bad'); return false; }
  if (currentInteriorId) { toast('Bus geht nur draußen an einer Haltestelle.', 'bad'); playTone('bad'); return false; }
  const ctx = busContextNow();
  const near = nearestBusStop(ctx.x, ctx.z);
  if (!near) {
    toast('Keine Haltestelle in der Nähe. Geh zu einem H-Schild (B läuft erst nah dran).', 'bad');
    playTone('bad');
    return false;
  }
  const locked = busIsLocked(ctx.wanted);
  const fare = busFareFor(ctx);
  if (info) info.textContent = locked
    ? `Gesperrt: ${wantedStarsText(ctx.wanted)} gesucht, der Bus fährt nicht.`
    : `Ab ${near.stop.label} · ${fare > 0 ? `${eur(fare)} je Fahrt` : `gratis (Ruf ${S.ruf} / Tag ${ctx.day})`}`;
  list.replaceChildren();
  for (const stop of HESEPE_FASTTRAVEL_STOPS) {
    const quote = busQuoteFor(stop.id, ctx);
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'busStopBtn';
    btn.disabled = !quote.ok;
    const distM = Math.round(Math.hypot(stop.x - ctx.x, stop.z - ctx.z));
    const nameEl = document.createElement('span');
    nameEl.textContent = `${stop.label} · ${distM} m`;
    const fareEl = document.createElement('span');
    fareEl.className = 'busFare';
    fareEl.textContent = locked ? 'gesperrt'
      : quote.reason === 'same-stop' ? 'hier'
      : quote.reason === 'no-money' ? `${eur(fare)} · Geld fehlt`
      : fare > 0 ? eur(fare) : 'gratis';
    btn.append(nameEl, fareEl);
    btn.addEventListener('click', () => travelBusTo(stop.id));
    list.appendChild(btn);
  }
  modal.hidden = false;
  busModalOpen = true;
  return true;
}
function toggleBusModal() {
  if (busModalOpen) { closeBusModal(); return false; }
  return openBusModal();
}
function travelBusTo(id) {
  const quote = busQuoteFor(id, busContextNow());
  if (!quote.ok) {
    const texts = {
      'unknown-stop': 'Diese Haltestelle gibt es nicht.',
      'driving': 'Bus geht nur zu Fuß. Erst mit F aussteigen.',
      'wanted': `Gesucht ${wantedStarsText(S.wantedStars)}: der Bus fährt nicht.`,
      'not-near-stop': 'Keine Haltestelle in der Nähe.',
      'same-stop': 'Du bist schon hier.',
      'no-money': `Bus kostet ${eur(quote.fare)}. Geld reicht nicht.`
    };
    toast(texts[quote.reason] || 'Bus fährt nicht.', 'bad');
    playTone('bad');
    return false;
  }
  const stop = quote.stop;
  const fare = quote.fare;
  const started = fadePortal(() => {
    if (fare > 0) S.geld -= fare;
    const gy = hesepeGroundHeightAt(stop.x, stop.z);
    player.position.set(stop.x, gy, stop.z);
    viewYaw = stop.yaw || 0;
    viewPitch = -0.04;
    skyDome.position.set(stop.x, gy, stop.z);
    closeBusModal();
    toast(`Angekommen: ${stop.label}${fare > 0 ? ` (${eur(fare)})` : ' (gratis)'}.`, 'gold');
    playTone('coin');
    saveState();
    updateHUD();
  });
  if (!started) { toast('Bus fährt gleich los, einen Moment.', ''); return false; }
  toast(`Bus nach ${stop.label}${fare > 0 ? ` für ${eur(fare)}` : ' (gratis)'}.`, 'gold');
  return true;
}
function startContractByKey() {
  const snap = hesepeWorld.contracts.snapshot();
  if (snap.active) {
    const a = snap.active;
    toast(`Auftrag läuft: ${a.label} – ${a.stage === 'pickup' ? 'abholen bei' : 'liefern nach'} ${a.target.label}, noch ${a.timeLeft} s. Geschwindigkeit gibt Express +50 %.`, '');
    return snap;
  }
  const after = hesepeWorld.contracts.start();
  const a = after.active;
  if (!a) return after;
  toast(`Hesepe-Auftrag: ${a.label} – ${a.stage === 'pickup' ? 'abholen bei' : 'liefern nach'} ${a.target.label} (${eur(a.eur)}, +${a.ruf} Ruf, ${a.totalTime} s). Grüner GPS-Punkt und goldener Ring zeigen das Ziel.`, 'gold');
  playTone('coin');
  return after;
}
function applyContractEvent(ev) {
  if (!ev || ev.type === 'none') return;
  if (ev.type === 'picked') {
    toast(`Abgeholt: ${ev.label} – jetzt nach ${ev.target.label} liefern.`, 'ok');
    playTone('ok');
    return;
  }
  if (ev.type === 'done') {
    S.geld += ev.eur;
    S.ruf = Math.max(0, Math.min(100, Math.round((S.ruf || 0) + ev.ruf)));
    S.incrDeliveries = (S.incrDeliveries || 0) + 1;
    S.bulliDeliveries = (S.bulliDeliveries || 0) + 1;
    lastContractDefId = ev.defId;
    toast(`${ev.label} erledigt: +${eur(ev.eur)}${ev.express ? ' (Express +50 %)' : ''} · Serie x${Number(ev.mult).toFixed(2)} · +${ev.ruf} Ruf.`, 'gold');
    playTone('coin');
    saveState();
    updateHUD();
    return;
  }
  if (ev.type === 'timeout') {
    toast(`Auftrag abgelaufen: ${ev.label}. Die Serie beginnt neu. Neuer Start mit N.`, 'bad');
    playTone('bad');
  }
}
function updateBusContractsHud(dt) {
  const focusX = B.driving ? B.x : player.position.x;
  const focusZ = B.driving ? B.z : player.position.z;
  if (!currentInteriorId) {
    applyContractEvent(hesepeWorld.contracts.tick(dt, focusX, focusZ));
  }
  const snap = hesepeWorld.contracts.snapshot();
  const card = $('contractCard');
  if (card) {
    if (!snap.active) {
      card.hidden = true;
      contractHudKey = '';
    } else {
      const a = snap.active;
      card.hidden = false;
      const key = `${a.defId}|${a.stage}|${a.timeLeft}|${a.target.label}`;
      if (key !== contractHudKey) {
        contractHudKey = key;
        const title = $('contractTitle');
        const timer = $('contractTimer');
        const text = $('contractText');
        const bar = $('contractBar');
        if (title) title.textContent = a.label;
        if (timer) timer.textContent = `${a.timeLeft} s`;
        if (text) text.textContent = `${a.stage === 'pickup' ? 'Abholen bei' : 'Liefern nach'} ${a.target.label} · ${eur(a.eur)} · +${a.ruf} Ruf · Serie x${snap.mult.toFixed(2)}`;
        if (bar) bar.style.width = `${Math.max(0, Math.min(100, (a.timeLeft / Math.max(1, a.totalTime)) * 100))}%`;
      }
    }
  }
  const near = (!B.driving && !currentInteriorId) ? nearestBusStop(player.position.x, player.position.z) : null;
  const busChip = $('busChip');
  if (busChip) {
    const txt = near ? 'Bus hier (B)' : 'Bus (B)';
    if (txt !== busChipText) { busChipText = txt; busChip.textContent = txt; }
    busChip.classList.toggle('near', !!near);
  }
  const contractChip = $('contractChip');
  if (contractChip) {
    const txt = snap.active ? `Auftrag ${snap.active.timeLeft}s (N)` : 'Hesepe-Auftrag (N)';
    if (txt !== contractChipText) { contractChipText = txt; contractChip.textContent = txt; }
    contractChip.classList.toggle('active', !!snap.active);
  }
  syncBulliUpgradeParts(bulliUpgradeParts, { motor: S.bulliTurboLv, tank: S.bulliTankLv, cargo: S.bulliCargoLv }, B.cargo, !!snap.active, elapsedGlobal, B.driving);
}
{
  const busChip = $('busChip');
  if (busChip) busChip.addEventListener('click', () => toggleBusModal());
  const contractChip = $('contractChip');
  if (contractChip) contractChip.addEventListener('click', () => startContractByKey());
  const busClose = $('busCloseBtn');
  if (busClose) busClose.addEventListener('click', () => closeBusModal());
}
/* Bramsche-Hesepe-Trophaeen (Web-Spiegel): reine Regeln in
   hesepe_world.js. Hier nur Chip, goldene Toast-Karte (3,6 s,
   pointer-events:none), 10er-Uebersicht und die Verdrahtung auf
   Spielstand (S.trophyMask/zoneVisitMask), Bulli-Tempo, Zonen und
   Auftraege. Geprueft wird pro Frame; gespeichert wird nur bei
   Aenderung (Freischaltung oder neu besuchter Zone). */
let trophyQueue = createTrophyToastQueue();
let trophyOverflow = [];
let trophyToastTimer = null;
let trophyModalOpen = false;
let lastContractDefId = null;
function trophyCtxNow() {
  let streak = 0;
  try { streak = hesepeWorld.contracts.snapshot().streak || 0; } catch { streak = 0; }
  return {
    dayNum: S.dayNum || 1,
    speedKmh: B.driving ? Math.abs(B.speed || 0) * 3.6 : 0,
    driving: !!B.driving,
    hour: clockHourForPhase((DAY_PHASE + elapsedGlobal / DAY_PERIOD) % 1),
    zoneVisitMask: S.zoneVisitMask || 0,
    ruf: S.ruf || 0,
    privHausStufe: S.privHausStufe || 0,
    facilities: S.facilities || {},
    lastContractDefId,
    contractStreak: streak,
    geld: S.geld || 0
  };
}
function updateTrophyChip() {
  const chip = $('trophyChip');
  if (chip) chip.textContent = `Trophäen ${trophyCountForMask(S.trophyMask)}/10`;
}
function renderTrophyModal() {
  const list = $('trophyList');
  const info = $('trophyModalInfo');
  if (!list) return;
  if (info) info.textContent = `${trophyCountForMask(S.trophyMask)}/10 freigeschaltet`;
  list.replaceChildren();
  HESEPE_TROPHIES.forEach((def, idx) => {
    const done = !!((S.trophyMask || 0) & (1 << idx));
    const row = document.createElement('div');
    row.className = `trophyRow ${done ? 'done' : 'locked'}`;
    const mark = document.createElement('span');
    mark.className = 'trophyMark';
    mark.textContent = done ? '★' : '☆';
    const txt = document.createElement('span');
    txt.className = 'trophyTxt';
    const nameEl = document.createElement('b');
    nameEl.textContent = def.label;
    const descEl = document.createElement('small');
    descEl.textContent = def.desc;
    txt.append(nameEl, descEl);
    row.append(mark, txt);
    list.appendChild(row);
  });
}
function showNextTrophyToast() {
  const el = $('trophyToast');
  if (!el) return;
  while (trophyOverflow.length && enqueueTrophy(trophyQueue, trophyOverflow[0])) trophyOverflow.shift();
  const idx = dequeueTrophy(trophyQueue);
  if (idx === null) {
    el.hidden = true;
    el.classList.remove('show');
    return;
  }
  const def = HESEPE_TROPHIES[idx];
  const nameEl = $('trophyToastName');
  const descEl = $('trophyToastDesc');
  const countEl = $('trophyToastCount');
  if (nameEl) nameEl.textContent = def.label;
  if (descEl) descEl.textContent = def.desc;
  if (countEl) countEl.textContent = `Trophäen ${trophyCountForMask(S.trophyMask)}/10`;
  el.hidden = false;
  el.classList.remove('show');
  void el.offsetWidth;
  el.classList.add('show');
  if (trophyToastTimer) window.clearTimeout(trophyToastTimer);
  trophyToastTimer = window.setTimeout(() => {
    trophyToastTimer = null;
    dismissVisibleTrophy(trophyQueue);
    showNextTrophyToast();
  }, TROPHY_TOAST_MS);
}
function checkTrophiesNow() {
  const res = collectTrophies(S.trophyMask || 0, trophyCtxNow());
  if (!res.newlyUnlocked.length) return res;
  S.trophyMask = res.mask;
  for (const idx of res.newlyUnlocked) {
    if (!enqueueTrophy(trophyQueue, idx)) trophyOverflow.push(idx);
    console.log(`[trophy] unlocked idx=${idx} id=${HESEPE_TROPHIES[idx].id} count=${trophyCountForMask(S.trophyMask)}/10`);
  }
  playTone('buy');
  saveState();
  updateTrophyChip();
  if (trophyModalOpen) renderTrophyModal();
  showNextTrophyToast();
  return res;
}
function updateTrophySystem() {
  if (!currentInteriorId) {
    const fx = B.driving ? B.x : player.position.x;
    const fz = B.driving ? B.z : player.position.z;
    const zn = hesepeZoneAt(fx, fz);
    if (zn && zn.id) {
      const zm = zoneVisitWithZone(S.zoneVisitMask || 0, zn.id);
      if (zm !== (S.zoneVisitMask || 0)) {
        S.zoneVisitMask = zm;
        saveState();
      }
    }
  }
  checkTrophiesNow();
}
function toggleTrophyModal(force) {
  const modal = $('trophyModal');
  if (!modal) return false;
  const open = force !== undefined ? !!force : !trophyModalOpen;
  trophyModalOpen = open;
  modal.hidden = !open;
  if (open) renderTrophyModal();
  return open;
}
{
  const trophyChip = $('trophyChip');
  if (trophyChip) trophyChip.addEventListener('click', () => toggleTrophyModal());
  const trophyClose = $('trophyCloseBtn');
  if (trophyClose) trophyClose.addEventListener('click', () => toggleTrophyModal(false));
  updateTrophyChip();
}
/* Bramsche-Hesepe-Entdeckung (Web-Spiegel von 1:1-Skala): reine Regeln
   in hesepe_world.js. Hier nur dunkelblau-goldenes Banner (3,4 s,
   oben mittig unter der Topbar), Geldgutschrift, Erfolgs-Fanfare,
   der Kirchturm-Glockenschlag zur vollen Stunde und die
   Verdrahtung auf Spielstand (S.hesepeDiscoveryMask) sowie die
   Weltkarte (ctx.discoveryMask im Hesepe-Tick). Geprueft wird pro
   Frame; gespeichert wird nur bei einer Neuentdeckung. */
let discoveryBannerTimer = null;
let lastDiscoveryHour = null;
function showDiscoveryBanner(res) {
  const el = $('discoveryBanner');
  if (!el || !res || !res.site) return;
  const title = $('discoveryBannerTitle');
  const sub = $('discoveryBannerSub');
  if (res.completedAll) {
    if (title) title.textContent = 'GANZ HESEPE ENTDECKT!';
    if (sub) sub.textContent = `+125 EUR · ${res.site.label} · 8/8 ORTE`;
  } else {
    if (title) title.textContent = `ORT ENTDECKT: ${res.site.label.toUpperCase()}`;
    if (sub) sub.textContent = `+25 EUR · ${res.count}/8 ORTE`;
  }
  el.hidden = false;
  el.classList.remove('show');
  void el.offsetWidth;
  el.classList.add('show');
  if (discoveryBannerTimer) window.clearTimeout(discoveryBannerTimer);
  discoveryBannerTimer = window.setTimeout(() => {
    discoveryBannerTimer = null;
    el.classList.remove('show');
    el.hidden = true;
  }, DISCOVERY_BANNER_MS);
}
function hideDiscoveryBanner() {
  const el = $('discoveryBanner');
  if (discoveryBannerTimer) { window.clearTimeout(discoveryBannerTimer); discoveryBannerTimer = null; }
  if (!el) return;
  el.classList.remove('show');
  el.hidden = true;
}
function updateDiscoverySystem() {
  const fx = B.driving ? B.x : player.position.x;
  const fz = B.driving ? B.z : player.position.z;
  const inInterior = !!currentInteriorId;
  const res = checkDiscoveryAt(S.hesepeDiscoveryMask || 0, fx, fz, inInterior);
  if (res) {
    S.hesepeDiscoveryMask = res.newMask;
    S.geld += res.bonusEur;
    playTone(res.completedAll ? 'coin' : 'buy');
    if (res.completedAll && soundOn && !menuOpen) {
      try { ringChurchBell(ensureAudio(), { muted: false, sfxVol: optSfxVol / 100 }); } catch { /* Glocke ist optional */ }
    }
    console.log(`[discovery] idx=${res.index} id=${res.site.id} bonus=${res.bonusEur} count=${res.count}/8`);
    saveState();
    updateHUD();
    showDiscoveryBanner(res);
  }
  const currHour = clockHourForPhase((DAY_PHASE + elapsedGlobal / DAY_PERIOD) % 1);
  if (shouldRingChurchBell(lastDiscoveryHour, currHour, fx, fz, inInterior) && soundOn && !menuOpen) {
    try {
      ringChurchBell(ensureAudio(), {
        muted: false, sfxVol: optSfxVol / 100, dist: churchBellDistance(fx, fz)
      });
    } catch { /* Glocke ist optional */ }
  }
  lastDiscoveryHour = currHour;
}
/* Grafik- & Sichtweiten-Menü + F3-Leistungs-HUD (Web): reine Regeln in
   hesepe_world.js. Hier nur Chip, dunkles Modal wie bei Bus/Trophäen,
   Perf-Pille oben links (FPS, Sichtweite, Draw-Calls, Dreiecke) und
   die Verdrahtung auf Kamera/Nebel/Renderer/Wolken/Regen. Beim Portal-
   Wechsel wird neu angewendet: drinnen Interieur-Nebel, draussen der
   eingestellte Preset zurueck. Keine neuen Meshes oder Lichter. */
let photoMode = false;
/* Fotomodus-Veredelung: reiner Zustand aus hesepe_world.js. Die echte
   Spieluhr (elapsedGlobal) laeuft unveraendert weiter; nur die Anzeige
   (Atmosphaere + Welt-Tick-Stunde) nutzt im Fotomodus die Vorschau. */
const photoPolishState = createPhotoPolishState();
let photoWeatherForced = false;
let photoSavedWeatherT = null;
function photoRealHourNow() {
  return clockHourForPhase((DAY_PHASE + elapsedGlobal / DAY_PERIOD) % 1);
}
function photoEffectiveElapsed() {
  if (photoMode && photoPolishState.active && photoPolishState.lightIndex > 0
    && Number.isFinite(photoPolishState.frozenElapsed)) return photoPolishState.frozenElapsed;
  return elapsedGlobal;
}
function photoFrozenElapsedForHour(hour) {
  const targetPhase = ((((Number(hour) || 0) - 6) % 24) + 24) % 24 / 24;
  const dayBase = Math.floor(elapsedGlobal / DAY_PERIOD) * DAY_PERIOD;
  const off = (((targetPhase - DAY_PHASE) % 1) + 1) % 1;
  return dayBase + off * DAY_PERIOD;
}
function photoEffectiveHourNow() {
  const st = photoPolishState;
  if (photoMode && st.active && st.lightIndex > 0 && Number.isFinite(st.hour)) return st.hour;
  return photoRealHourNow();
}
function photoCurrentStreetName() {
  const fx = B.driving ? B.x : player.position.x;
  const fz = B.driving ? B.z : player.position.z;
  return streetNameAt(fx, fz, currentInteriorId);
}
let gfxModalOpen = false;
let perfFps = 0;
let perfHudTimer = 0;
function applyCurrentGfxSettings() {
  return applyHesepeGfxSettings({
    camera, scene, renderer,
    cloudMesh: hesepeWorld ? hesepeWorld.cloudMesh : null,
    rainMesh: hesepeWorld ? hesepeWorld.rainMesh : null
  }, gfxSettings, {
    weatherKind: weatherState.kind, inInterior: !!currentInteriorId,
    devicePixelRatio: window.devicePixelRatio || 1
  });
}
function refreshPerfHudVisibility() {
  const hud = $('perfHud');
  if (hud) hud.hidden = !(gfxSettings.perfHudOn && !photoMode);
}
function syncGfxModal() {
  const preset = GFX_VIEW_PRESETS[gfxSettings.viewRange];
  const info = $('gfxModalInfo');
  if (info) info.textContent = `${preset.label} · Auflösung x${String(gfxSettings.pixelRatioCap).replace('.', ',')}`;
  const hint = $('gfxViewHint');
  if (hint) hint.textContent = preset.hint;
  document.querySelectorAll('[data-gfx-view]').forEach((el) => {
    const on = el.dataset.gfxView === gfxSettings.viewRange;
    el.classList.toggle('active', on);
    el.setAttribute('aria-pressed', on ? 'true' : 'false');
  });
  document.querySelectorAll('[data-gfx-pixel]').forEach((el) => {
    const on = Number(el.dataset.gfxPixel) === gfxSettings.pixelRatioCap;
    el.classList.toggle('active', on);
    el.setAttribute('aria-pressed', on ? 'true' : 'false');
  });
  const cloudsChk = $('gfxCloudsChk');
  if (cloudsChk) cloudsChk.checked = gfxSettings.cloudsOn;
  const rainChk = $('gfxRainChk');
  if (rainChk) rainChk.checked = gfxSettings.rainFxOn;
  const perfChk = $('gfxPerfChk');
  if (perfChk) perfChk.checked = gfxSettings.perfHudOn;
}
function setGfxSettings(patch) {
  gfxSettings = normalizeGfxSettings({ ...gfxSettings, ...(patch || {}) });
  saveGfxSettings();
  applyCurrentGfxSettings();
  refreshPerfHudVisibility();
  if (gfxModalOpen) syncGfxModal();
  return gfxSettings;
}
function toggleGfxModal(force) {
  const modal = $('gfxModal');
  if (!modal) return false;
  const open = force !== undefined ? !!force : !gfxModalOpen;
  gfxModalOpen = open;
  modal.hidden = !open;
  if (open) syncGfxModal();
  return open;
}
function togglePerfHud() {
  return setGfxSettings({ perfHudOn: !gfxSettings.perfHudOn }).perfHudOn;
}
function updatePerfHud(dt, rawDt) {
  if (rawDt > 0) {
    const fpsNow = 1 / rawDt;
    perfFps = perfFps > 0 ? perfFps * 0.92 + fpsNow * 0.08 : fpsNow;
  }
  perfHudTimer -= dt;
  if (perfHudTimer > 0) return;
  perfHudTimer = 0.25;
  const hud = $('perfHud');
  const el = $('perfHudText');
  if (!hud || !el || !gfxSettings.perfHudOn || photoMode) return;
  const info = renderer ? renderer.info.render : { calls: 0, triangles: 0 };
  el.textContent = formatPerfHudText({ fps: perfFps, cameraFar: camera.far, calls: info.calls, tris: info.triangles });
  hud.hidden = false;
}
/* Web-Grafik Pfeiler 21: Screen-Space-Post-FX (#hesepePostFx) aus
   hesepe_world.js (computePostFxState). 0 PointLights, 0 Meshes: nur
   DOM-Knoten ueber dem 3D-Canvas, pointer-events-frei. Im Fotomodus
   bleibt das Overlay fuer die Lichtvorschau aktiv (Blendung dezent
   skaliert), im Innenraum schaltet der Kern alles ab. */
let postFxNodes = null;
function ensurePostFxNodes() {
  const root = $('hesepePostFx');
  if (!root) return null;
  if (postFxNodes && postFxNodes.root === root) return postFxNodes;
  const flareLayer = root.querySelector('.pf-flares');
  const dropLayer = root.querySelector('.pf-drops');
  const nightEl = root.querySelector('.pf-vignette-night');
  const goldEl = root.querySelector('.pf-vignette-gold');
  if (!flareLayer || !dropLayer || !nightEl || !goldEl) return null;
  const flares = [];
  for (let i = 0; i < POSTFX_P21_CFG.flareCount; i++) {
    const el = document.createElement('span');
    el.className = 'pf-flare';
    flareLayer.appendChild(el);
    flares.push(el);
  }
  const drops = [];
  for (let i = 0; i < POSTFX_P21_CFG.dropCount; i++) {
    const el = document.createElement('span');
    el.className = 'pf-drop';
    dropLayer.appendChild(el);
    drops.push(el);
  }
  postFxNodes = { root, flareLayer, dropLayer, nightEl, goldEl, flares, drops };
  return postFxNodes;
}
function syncHesepePostFx() {
  const nodes = ensurePostFxNodes();
  if (!nodes) return null;
  const effWeather = (photoMode && photoPolishState.active && photoPolishState.lightIndex > 0 && photoPolishState.weather)
    ? photoPolishState.weather : weatherState.kind;
  const state = computePostFxState({
    hour: photoEffectiveHourNow(),
    camYaw: B.driving ? B.yaw : viewYaw,
    weather: effWeather,
    inInterior: !!currentInteriorId,
    photoActive: !!photoMode,
    rainEnabled: gfxSettings.rainFxOn,
    elapsed: elapsedGlobal
  });
  nodes.root.style.display = state.visible ? '' : 'none';
  nodes.root.style.opacity = state.visible ? '1' : '0';
  nodes.nightEl.style.opacity = String(state.nightVignetteOpacity);
  nodes.goldEl.style.opacity = String(state.goldenVignetteOpacity);
  nodes.flares.forEach((el, i) => {
    const f = state.flares[i];
    if (!f) { el.style.display = 'none'; return; }
    el.style.display = '';
    el.style.left = f.xPct + '%';
    el.style.top = f.yPct + '%';
    el.style.width = f.sizePx + 'px';
    el.style.height = f.sizePx + 'px';
    el.style.opacity = String(f.alpha);
    el.style.background = 'radial-gradient(circle, ' + f.color + ' 0%, rgba(255,255,255,0) 70%)';
  });
  nodes.drops.forEach((el, i) => {
    const d = state.drops[i];
    if (!d) { el.style.display = 'none'; return; }
    el.style.display = '';
    el.style.left = d.xPct + '%';
    el.style.top = d.yPct + '%';
    el.style.width = Math.max(4, d.sizePx * 0.55) + 'px';
    el.style.height = (d.sizePx * 1.5) + 'px';
    el.style.opacity = String(d.alpha);
  });
  return state;
}

{
  const gfxChip = $('gfxChip');
  if (gfxChip) gfxChip.addEventListener('click', () => toggleGfxModal());
  const gfxClose = $('gfxCloseBtn');
  if (gfxClose) gfxClose.addEventListener('click', () => toggleGfxModal(false));
  document.querySelectorAll('[data-gfx-view]').forEach((el) => {
    el.addEventListener('click', () => setGfxSettings({ viewRange: el.dataset.gfxView }));
  });
  document.querySelectorAll('[data-gfx-pixel]').forEach((el) => {
    el.addEventListener('click', () => setGfxSettings({ pixelRatioCap: Number(el.dataset.gfxPixel) }));
  });
  const cloudsChk = $('gfxCloudsChk');
  if (cloudsChk) cloudsChk.addEventListener('change', () => setGfxSettings({ cloudsOn: cloudsChk.checked }));
  const rainChk = $('gfxRainChk');
  if (rainChk) rainChk.addEventListener('change', () => setGfxSettings({ rainFxOn: rainChk.checked }));
  const perfChk = $('gfxPerfChk');
  if (perfChk) perfChk.addEventListener('change', () => setGfxSettings({ perfHudOn: perfChk.checked }));
  applyCurrentGfxSettings();
  refreshPerfHudVisibility();
}
function citySnapshot() {
  return {
    interior: currentInteriorId,
    player: { x: player.position.x, y: player.position.y, z: player.position.z },
    returnPos: interiorReturn ? { ...interiorReturn } : null,
    traffic: trafficCars.map((c) => ({ kind: c.state.kind, x: Math.round(c.state.x * 10) / 10, z: c.state.z, dir: c.state.dir, speed: Math.round(c.state.speed * 10) / 10, braking: !!c.state.braking, headlights: isDuskElev(dayElev) })),
    pedestrians: streetPeds.map((p) => ({ x: Math.round(p.state.x * 10) / 10, z: p.state.z, dir: p.state.dir, paused: p.state.pauseT > 0, moving: !!p.state.moving, pauseX: p.state.pauseX }))
  };
}
function bankService() {
  const loan = Math.max(0, Math.floor(S.bankLoan || 0));
  if (loan > 0) {
    const due = Math.round(loan * 1.1);
    if (S.geld >= due) {
      S.geld -= due;
      S.bankLoan = 0;
      toast(`Sparkasse: Kredit zurückgezahlt (${eur(due)}). Konto sauber.`, 'gold');
      playTone('coin');
    } else {
      toast(`Sparkasse: Rückzahlung ${eur(due)} fällig. Geld fehlt.`, 'bad');
      playTone('bad');
    }
  } else if (elapsedGlobal >= bankCoolUntil) {
    const gain = Math.min(25, Math.floor(S.geld * 0.02));
    bankCoolUntil = elapsedGlobal + 120;
    if (gain > 0) {
      S.geld += gain;
      toast(`Sparkasse Hesepe: ${eur(gain)} Zinsen gutgeschrieben. Weiter E: Kredit 150 EUR.`, 'gold');
      spawnFloater(`+${eur(gain)}`, 'pos');
      playTone('coin');
    } else {
      S.bankLoan = 150;
      S.geld += 150;
      toast('Sparkasse: Kredit 150 EUR ausgezahlt. E am Schalter zahlt 165 EUR zurück.', 'gold');
      playTone('buy');
    }
  } else {
    toast('Sparkasse Hesepe: Zinsen gab es gerade schon. Komm später wieder.', '');
    playTone('click');
  }
  saveState();
  updateHUD();
}
function groceryService() {
  if ((S.stressStatus || 0) === 1) { buyWealthSupply(1); return; }
  if (S.geld < 5) { toast('Nahversorger: Essen und Kaffee kosten 5 EUR. Geld fehlt.', 'bad'); playTone('bad'); return; }
  S.geld -= 5;
  if (S.essen < (S.maxEssen || 10)) S.essen += 1;
  S.zufrieden = Math.min(100, (S.zufrieden || 0) + 1);
  toast('Nahversorger: Essen und Kaffee für 5 EUR. Zigaretten und Bier im Shop unten.', 'ok');
  playTone('buy');
  saveState();
  updateHUD();
}
function tankService() {
  if ((S.stressStatus || 0) === 2) { buyWealthSupply(2); return; }
  if (B.fuel >= bulliFuelCapForLv(S.bulliTankLv)) {
    toast('Tankstelle: Bulli-Service. Tank ist voll. Bier und Wodka im Shop unten.', '');
    playTone('click');
    return;
  }
  if (S.geld < GTA_BULLI.refuelCost) {
    toast(`Tankstelle: Volltanken kostet ${eur(GTA_BULLI.refuelCost)}. Geld fehlt.`, 'bad');
    playTone('bad');
    return;
  }
  S.geld -= GTA_BULLI.refuelCost;
  B.fuel = bulliFuelCapForLv(S.bulliTankLv);
  syncBulliMesh();
  toast(`Tankstelle: Bulli vollgetankt für ${eur(GTA_BULLI.refuelCost)} (Sprit ${bulliFuelCapForLv(S.bulliTankLv)}).`, 'gold');
  playTone('coin');
  saveState();
  updateHUD();
}
function homeRepair() {
  if ((S.privSchaden || 0) <= 0) { toast('Zuhause: alles heil, nichts zu reparieren.', 'ok'); return; }
  if (S.geld < 25) { toast('Reparatur kostet 25 EUR. Geld fehlt.', 'bad'); playTone('bad'); return; }
  S.geld -= 25;
  S.privSchaden = 0;
  toast('Zuhause repariert für 25 EUR.', 'ok');
  playTone('ok');
  saveState();
  updateHUD();
}
function homeService() {
  if ((S.privHausStufe || 0) < 1) { buyPrivHaus(); return; }
  const acts = [homeSleep, homeEat, homeShower, homeRepair];
  const fn = acts[interiorHomeIdx % 4];
  interiorHomeIdx += 1;
  fn();
}
function interiorServiceInteract() {
  if (!currentInteriorId) return false;
  const def = interiorDefFor(currentInteriorId);
  const svc = worldService(def);
  if (Math.hypot(player.position.x - svc.x, player.position.z - svc.z) > 2.8) return false;
  if (def.id === 'bank') bankService();
  else if (def.id === 'baumarkt') {
    panelState.shop = false;
    savePanelState();
    applyPanelState();
    toast('Baumarkt Hesepe: Reinigung, Werkzeug und Waffen im Shop unten.', 'ok');
    playTone('ok');
  } else if (def.id === 'nahversorger') groceryService();
  else if (def.id === 'tankstelle') tankService();
  else if (def.id === 'privathaus') homeService();
  return true;
}
function buildRoomShell(def, floorMat, wallColor, accentColor, lightIntensity) {
  const g = new THREE.Group();
  g.position.set(def.ox, 0, def.oz);
  scene.add(g);
  const floor = box(g, ROOM_CFG.w + 0.4, 0.2, ROOM_CFG.d + 0.4, floorMat, 0, -0.1, 0);
  floor.castShadow = false;
  box(g, ROOM_CFG.w, ROOM_CFG.h, ROOM_CFG.wallT, wallColor, 0, ROOM_CFG.h / 2, -ROOM_CFG.d / 2);
  box(g, ROOM_CFG.w, 1.15, 0.08, accentColor, 0, 3.0, -ROOM_CFG.d / 2 + 0.22);
  box(g, ROOM_CFG.wallT, ROOM_CFG.h, ROOM_CFG.d, wallColor, -ROOM_CFG.w / 2, ROOM_CFG.h / 2, 0);
  box(g, ROOM_CFG.wallT, ROOM_CFG.h, ROOM_CFG.d, wallColor, ROOM_CFG.w / 2, ROOM_CFG.h / 2, 0);
  const segW = ROOM_CFG.w / 2 - ROOM_CFG.doorHalf;
  box(g, segW, ROOM_CFG.h, ROOM_CFG.wallT, wallColor, -(ROOM_CFG.doorHalf + segW / 2), ROOM_CFG.h / 2, ROOM_CFG.d / 2);
  box(g, segW, ROOM_CFG.h, ROOM_CFG.wallT, wallColor, ROOM_CFG.doorHalf + segW / 2, ROOM_CFG.h / 2, ROOM_CFG.d / 2);
  box(g, ROOM_CFG.doorHalf * 2, ROOM_CFG.h - ROOM_CFG.doorH, ROOM_CFG.wallT, wallColor, 0, ROOM_CFG.doorH + (ROOM_CFG.h - ROOM_CFG.doorH) / 2, ROOM_CFG.d / 2);
  const ceil = box(g, ROOM_CFG.w + 0.3, 0.18, ROOM_CFG.d + 0.3, 0xe8e2d2, 0, ROOM_CFG.h + 0.09, 0);
  ceil.castShadow = false;
  box(g, 2.6, 0.12, 2.8, 0x2e2a24, 0, -0.06, ROOM_CFG.d / 2 + 1.4);
  box(g, 0.18, ROOM_CFG.h, 2.8, 0x3a352c, -1.3, ROOM_CFG.h / 2, ROOM_CFG.d / 2 + 1.4);
  box(g, 0.18, ROOM_CFG.h, 2.8, 0x3a352c, 1.3, ROOM_CFG.h / 2, ROOM_CFG.d / 2 + 1.4);
  box(g, 2.8, ROOM_CFG.h, 0.18, 0x2e2a24, 0, ROOM_CFG.h / 2, ROOM_CFG.d / 2 + 2.8);
  box(g, 3.2, 0.12, 0.5, new THREE.MeshBasicMaterial({ color: 0xfff1c2 }), 0, ROOM_CFG.h - 0.12, -1);
  const light = new THREE.PointLight(0xffe2b3, lightIntensity || 36, 20, 1.7);
  light.position.set(0, ROOM_CFG.h - 0.5, 0);
  light.visible = false;
  g.add(light);
  const ring = new THREE.Mesh(
    new THREE.RingGeometry(0.78, 1.12, 36),
    new THREE.MeshBasicMaterial({ color: 0xa8e063, transparent: true, opacity: 0.92, side: THREE.DoubleSide })
  );
  ring.rotation.x = -Math.PI / 2;
  ring.position.set(0, 0.06, ROOM_CFG.exitZ);
  g.add(ring);
  const chev = new THREE.Mesh(new THREE.ConeGeometry(0.3, 0.6, 4), new THREE.MeshBasicMaterial({ color: 0xa8e063 }));
  chev.rotation.x = Math.PI;
  chev.position.set(0, ROOM_CFG.doorH + 0.55, ROOM_CFG.d / 2 - 0.45);
  g.add(chev);
  return { group: g, light, exitRing: ring, chev, npc: null };
}
function addShelf(g, def, lx, lz, w, palette) {
  const s = new THREE.Group();
  s.position.set(lx, 0, lz);
  g.add(s);
  box(s, 0.14, 2.0, 0.7, 0x5a4a38, -w / 2, 1.0, 0);
  box(s, 0.14, 2.0, 0.7, 0x5a4a38, w / 2, 1.0, 0);
  for (const sy of [0.4, 1.05, 1.7]) {
    box(s, w, 0.1, 0.72, 0x8a6a3d, 0, sy, 0);
    const n = Math.max(2, Math.floor(w / 0.55));
    for (let i = 0; i < n; i++) {
      const c = palette[(i + Math.round(sy * 3)) % palette.length];
      box(s, 0.42, 0.5, 0.4, c, -w / 2 + 0.45 + i * 0.55, sy + 0.3, 0);
    }
  }
  intObstacle(def, lx, lz, Math.max(0.9, w * 0.42));
  return s;
}
function addClerk(g, def, lx, lz, capColor) {
  const npc = makePerson(def.npcShirt, SKIN[Math.abs(def.ox) % SKIN.length], capColor);
  npc.position.set(lx, 0.02, lz);
  npc.rotation.y = 0;
  g.add(npc);
  return npc;
}
function buildBank(def) {
  const r = buildRoomShell(def, GTA_MAT.tiles, 0xe6ddc8, 0xb23a2e, 40);
  const g = r.group;
  box(g, 5.4, 1.05, 0.9, 0xd8d0bd, 0, 0.53, -3.3);
  box(g, 5.4, 0.72, 0.08, GTA_MAT.glass, 0, 0.62, -2.82);
  box(g, 5.7, 0.1, 1.15, 0x8a8f96, 0, 1.1, -3.3);
  intObstacle(def, 0, -3.3, 2.6);
  box(g, 1.1, 1.9, 0.7, 0x33415e, 4.6, 0.95, -3.8);
  box(g, 0.7, 0.55, 0.08, new THREE.MeshBasicMaterial({ color: 0x9fd8ff }), 4.6, 1.45, -3.42);
  box(g, 0.5, 0.18, 0.06, new THREE.MeshBasicMaterial({ color: 0xa8e063 }), 4.6, 0.95, -3.42);
  intObstacle(def, 4.6, -3.8, 0.9);
  box(g, 2.2, 0.08, 0.55, 0x7a5a35, -4.8, 0.45, 1.8);
  box(g, 2.2, 0.5, 0.12, 0x7a5a35, -4.8, 0.85, 2.05);
  box(g, 0.12, 0.45, 0.4, 0x5a4a38, -5.6, 0.22, 1.8);
  box(g, 0.12, 0.45, 0.4, 0x5a4a38, -4.0, 0.22, 1.8);
  cyl(g, 0.32, 0.4, 0.6, 0x8a4a3a, 5.6, 0.3, 2.2);
  const plant = new THREE.Mesh(new THREE.SphereGeometry(0.55, 12, 10), GTA_MAT.leaf);
  plant.position.set(5.6, 1.0, 2.2);
  plant.castShadow = true;
  g.add(plant);
  const s1 = gtaSignPlane('SPARKASSE HESEPE', 5.2, '#33415e', '#f3e9cf');
  s1.position.set(0, 3.75, -4.72);
  g.add(s1);
  const s2 = gtaSignPlane('KREDIT · RÜCKZAHLUNG', 3.6, '#b23a2e', '#fff3cf');
  s2.position.set(0, 2.85, -4.72);
  g.add(s2);
  r.npc = addClerk(g, def, 0, -4.08, 0x22354d);
  return r;
}
function buildBaumarkt(def) {
  const r = buildRoomShell(def, GTA_MAT.tiles, 0xe8dcc4, 0xd96a1e, 38);
  const g = r.group;
  addShelf(g, def, -3.4, -0.6, 4.2, [0xb23a2e, 0xe0a100, 0x3d6b7a, 0x8c8c91, 0x6a994e]);
  addShelf(g, def, 1.6, 1.6, 3.6, [0xd96a1e, 0xf2b705, 0x2a9d8f, 0xe8e0c8]);
  box(g, 3.0, 0.95, 1.4, 0x8a6a3d, -4.9, 0.48, 2.8);
  for (let i = 0; i < 4; i++) cyl(g, 0.22, 0.22, 0.45, [0xb23a2e, 0x3d6b7a, 0xe0a100, 0xe8e8e8][i], -5.9 + i * 0.7, 1.18, 2.8);
  intObstacle(def, -4.9, 2.8, 1.4);
  for (let i = 0; i < 3; i++) box(g, 0.8, 0.5, 0.6, 0x8c8c91, -5.6 + i * 0.1, 0.25 + i * 0.52, -3.9);
  box(g, 3.4, 1.0, 0.9, 0x7a3b26, 3.2, 0.5, -3.4);
  box(g, 3.6, 0.1, 1.1, 0xd8d0bd, 3.2, 1.05, -3.4);
  intObstacle(def, 3.2, -3.4, 1.7);
  const s1 = gtaSignPlane('BAUMARKT HESEPE', 5.2, '#7a3b26', '#ffe9b0');
  s1.position.set(0, 3.75, -4.72);
  g.add(s1);
  const s2 = gtaSignPlane('WERKZEUG · REINIGUNG · WAFFEN', 4.6, '#d96a1e', '#211a05');
  s2.position.set(0, 2.85, -4.72);
  g.add(s2);
  r.npc = addClerk(g, def, 3.2, -4.15, 0xd96a1e);
  return r;
}
function buildNahversorger(def) {
  const r = buildRoomShell(def, GTA_MAT.tiles, 0xe4e8d8, 0x2e5a3a, 38);
  const g = r.group;
  addShelf(g, def, 2.6, -0.6, 4.2, [0xe0a100, 0xb23a2e, 0x6a994e, 0xf2e9cf, 0x3d6b7a]);
  addShelf(g, def, -1.2, 1.8, 3.6, [0x2a9d8f, 0xf2b705, 0xbc4749, 0xe8e0c8]);
  box(g, 2.2, 2.1, 0.9, 0xd8dee2, -5.3, 1.05, -3.6);
  box(g, 1.8, 1.6, 0.08, GTA_MAT.glass, -5.3, 1.15, -3.12);
  box(g, 1.8, 0.12, 0.08, new THREE.MeshBasicMaterial({ color: 0xbfe8ff }), -5.3, 1.85, -3.12);
  for (let i = 0; i < 5; i++) cyl(g, 0.09, 0.09, 0.32, [0x2a9d8f, 0xe0a100, 0xb23a2e, 0x3d6b7a, 0x6a994e][i], -6.0 + i * 0.35, 0.85, -3.05);
  intObstacle(def, -5.3, -3.6, 1.2);
  box(g, 3.2, 1.0, 0.95, 0x8a9a8a, -3.2, 0.5, -3.3);
  box(g, 3.4, 0.1, 1.15, 0x3c4148, -3.2, 1.05, -3.3);
  box(g, 0.5, 0.35, 0.5, 0x2c2f2c, -2.2, 1.28, -3.3);
  intObstacle(def, -3.2, -3.3, 1.6);
  const s1 = gtaSignPlane('NAHVERSORGER HESEPE', 5.2, '#2e5a3a', '#f3e9cf');
  s1.position.set(0, 3.75, -4.72);
  g.add(s1);
  const s2 = gtaSignPlane('ESSEN · KAFFEE · KASSE', 4.0, '#2e5a3a', '#ffe9a8');
  s2.position.set(0, 2.85, -4.72);
  g.add(s2);
  r.npc = addClerk(g, def, -3.2, -4.12, 0x2e5a3a);
  return r;
}
function buildTankstelle(def) {
  const r = buildRoomShell(def, GTA_MAT.asphalt, 0xe2dcc8, 0x8a3324, 38);
  const g = r.group;
  box(g, 4.2, 1.0, 0.95, 0xb8a888, 0, 0.5, -3.3);
  box(g, 4.4, 0.1, 1.15, 0x555850, 0, 1.05, -3.3);
  intObstacle(def, 0, -3.3, 2.1);
  box(g, 1.2, 0.9, 0.7, 0x3c4148, -4.6, 0.45, -3.6);
  box(g, 0.7, 0.3, 0.5, 0x191b1e, -4.6, 1.05, -3.6);
  for (let i = 0; i < 3; i++) cyl(g, 0.07, 0.06, 0.14, 0xffffff, -4.9 + i * 0.3, 0.97, -3.15);
  intObstacle(def, -4.6, -3.6, 0.9);
  addShelf(g, def, -4.8, 0.6, 3.0, [0xe0a100, 0xb23a2e, 0xf2e9cf, 0x6a994e]);
  box(g, 0.9, 1.05, 0.55, 0xc23b2a, 4.9, 0.53, -3.7);
  box(g, 0.9, 0.22, 0.57, 0xffffff, 4.9, 0.95, -3.7);
  for (let i = 0; i < 4; i++) box(g, 0.45, 0.6, 0.3, i % 2 ? 0x2a5aa6 : 0xf2b705, 4.2 + (i % 2) * 1.3, 0.3 + Math.floor(i / 2) * 0.75, -1.2);
  intObstacle(def, 4.9, -3.7, 0.9);
  intObstacle(def, 4.9, -1.2, 1.1);
  const s1 = gtaSignPlane('TANKSTELLE HESEPE', 5.2, '#8a3324', '#fff3cf');
  s1.position.set(0, 3.75, -4.72);
  g.add(s1);
  const s2 = gtaSignPlane('SPRIT · ÖL · KAFFEE · SNACKS', 4.6, '#8a3324', '#ffe9a8');
  s2.position.set(0, 2.85, -4.72);
  g.add(s2);
  r.npc = addClerk(g, def, 0, -4.1, null);
  return r;
}
function buildPrivathaus(def) {
  const r = buildRoomShell(def, GTA_MAT.wood, 0xe8d9bd, 0x9a5a44, 48);
  const g = r.group;
  box(g, 4.4, 0.05, 3.1, 0xa83c2a, -1.6, 0.03, 0.7);
  box(g, 2.7, 0.55, 1.05, 0x7a5a6b, -1.6, 0.42, -0.7);
  box(g, 2.7, 0.85, 0.3, 0x7a5a6b, -1.6, 0.95, -1.22);
  box(g, 0.35, 0.7, 1.05, 0x6b4d5f, -3.12, 0.6, -0.7);
  box(g, 0.35, 0.7, 1.05, 0x6b4d5f, -0.08, 0.6, -0.7);
  box(g, 0.5, 0.4, 0.18, 0xe0a100, -2.2, 0.85, -1.02);
  intObstacle(def, -1.6, -0.7, 1.5);
  box(g, 2.4, 0.5, 0.55, 0x5a4a38, -1.6, 0.25, -3.6);
  box(g, 2.2, 1.25, 0.1, 0x191b1e, -1.6, 1.25, -3.65);
  box(g, 2.0, 1.05, 0.06, new THREE.MeshBasicMaterial({ color: 0x7fb6c9 }), -1.6, 1.25, -3.58);
  intObstacle(def, -1.6, -3.6, 1.2);
  box(g, 1.1, 0.95, 4.4, 0x8a6a3d, 5.7, 0.48, -2.0);
  box(g, 1.3, 0.1, 4.6, 0xd8d0bd, 5.7, 1.0, -2.0);
  box(g, 1.1, 2.0, 1.1, 0xd8dee2, 5.9, 1.0, -4.1);
  cyl(g, 0.24, 0.24, 0.26, 0x555850, 5.5, 1.18, -1.2);
  intObstacle(def, 5.7, -2.0, 1.6);
  cyl(g, 0.05, 0.07, 1.5, 0x3c2f22, -4.8, 0.75, 1.6);
  const shade = new THREE.Mesh(new THREE.ConeGeometry(0.42, 0.5, 14), new THREE.MeshBasicMaterial({ color: 0xffd98a }));
  shade.position.set(-4.8, 1.62, 1.6);
  g.add(shade);
  intObstacle(def, -4.8, 1.6, 0.5);
  box(g, 2.2, 0.1, 1.2, 0x8a6a3d, -4.6, 0.74, -2.6);
  box(g, 0.12, 0.72, 0.12, 0x5a4a38, -5.5, 0.36, -3.05);
  box(g, 0.12, 0.72, 0.12, 0x5a4a38, -3.7, 0.36, -3.05);
  box(g, 0.12, 0.72, 0.12, 0x5a4a38, -5.5, 0.36, -2.15);
  box(g, 0.12, 0.72, 0.12, 0x5a4a38, -3.7, 0.36, -2.15);
  box(g, 0.55, 0.08, 0.55, 0x7a5a35, -4.6, 0.45, -1.55);
  box(g, 0.55, 0.5, 0.08, 0x7a5a35, -4.6, 0.72, -1.32);
  intObstacle(def, -4.6, -2.6, 1.2);
  const s1 = gtaSignPlane('ZUHAUSE IN HESEPE', 4.6, '#9a5a44', '#fff3cf');
  s1.position.set(0, 3.75, -4.72);
  g.add(s1);
  return r;
}
{
  const builders = { bank: buildBank, baumarkt: buildBaumarkt, nahversorger: buildNahversorger, tankstelle: buildTankstelle, privathaus: buildPrivathaus };
  for (const def of INTERIOR_LIST) interiorRooms[def.id] = builders[def.id](def);
}
function updateInteriorIdle(dt) {
  const room = interiorRooms[currentInteriorId];
  if (!room) return;
  skyDome.position.set(player.position.x, 0, player.position.z);
  if (room.npc) {
    animateActor(room.npc, dt, false);
    room.npc.position.y = 0.02;
    const def = interiorDefFor(currentInteriorId);
    const wx = def.ox + room.npc.position.x;
    const wz = def.oz + room.npc.position.z;
    room.npc.rotation.y = lerpAngle(room.npc.rotation.y, Math.atan2(player.position.x - wx, player.position.z - wz), Math.min(1, dt * 4));
  }
  if (room.exitRing) {
    const p = 1 + Math.sin(elapsedGlobal * 3.2) * 0.1;
    room.exitRing.scale.set(p, p, 1);
    room.exitRing.material.opacity = 0.7 + Math.sin(elapsedGlobal * 3.2) * 0.22;
  }
  if (room.chev) room.chev.rotation.y += dt * 1.8;
}

/* Verkehr auf der Hesepe-Hauptstraße: drei Autos in beiden Spuren,
   sanfte Bremsung vor Spieler oder Heim-Bulli unter 6 m, Scheinwerfer
   in der Dämmerung und Nacht. Fünf Fußgänger schlendern auf den
   Gehwegen und halten an den Läden kurz an. */
const trafficCars = [];
const streetPeds = [];
function buildTrafficCar(kind) {
  const specs = {
    sedan: { len: 4.3, body: 0x5a6b7a, cabin: 0x2e3d4d, cabinX: -0.15 },
    hatchback: { len: 3.7, body: 0x7a8a5a, cabin: 0x33404d, cabinX: -0.25 },
    police: { len: 4.4, body: 0xe8e8e8, cabin: 0x22354d, cabinX: -0.1 }
  };
  const sp = specs[kind];
  const g = new THREE.Group();
  const wheels = [];
  const headMats = [];
  let barL = null;
  let barR = null;
  box(g, sp.len, 0.55, 1.78, sp.body, 0, 0.62, 0);
  box(g, sp.len * 0.52, 0.52, 1.6, sp.cabin, sp.cabinX, 1.12, 0);
  box(g, 0.25, 0.3, 1.85, 0x3c4148, sp.len / 2 + 0.05, 0.5, 0);
  box(g, 0.2, 0.28, 1.85, 0x3c4148, -sp.len / 2 - 0.03, 0.5, 0);
  if (kind === 'police') {
    box(g, sp.len * 0.96, 0.16, 1.82, 0x2a5aa6, 0, 0.72, 0);
    barL = box(g, 0.55, 0.18, 0.55, new THREE.MeshBasicMaterial({ color: 0x2a4a7a }), -0.1, 1.5, 0.36);
    barR = box(g, 0.55, 0.18, 0.55, new THREE.MeshBasicMaterial({ color: 0x5a2a2a }), -0.1, 1.5, -0.36);
    for (const sz of [-1, 1]) {
      const sign = gtaSignPlane('POLIZEI', 1.9, '#22354d', '#ffffff');
      sign.position.set(0, 0.85, sz * 0.93);
      sign.rotation.y = sz > 0 ? 0 : Math.PI;
      g.add(sign);
    }
  }
  for (const sz of [-0.58, 0.58]) {
    const hm = new THREE.MeshBasicMaterial({ color: 0xd8d4c2 });
    const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.14, 10, 8), hm);
    lamp.position.set(sp.len / 2 + 0.08, 0.72, sz);
    g.add(lamp);
    headMats.push(hm);
    box(g, 0.08, 0.16, 0.4, new THREE.MeshBasicMaterial({ color: 0xb23a2e }), -sp.len / 2 - 0.1, 0.72, sz);
  }
  for (const [wx, wz] of [[sp.len * 0.32, 0.92], [sp.len * 0.32, -0.92], [-sp.len * 0.32, 0.92], [-sp.len * 0.32, -0.92]]) {
    const pivot = new THREE.Group();
    pivot.position.set(wx, 0.36, wz);
    const spin = new THREE.Group();
    const tyre = cyl(spin, 0.36, 0.36, 0.22, 0x1c1e22, 0, 0, 0);
    tyre.rotation.x = Math.PI / 2;
    box(spin, 0.1, 0.52, 0.24, 0xc8ccd2, 0, 0, 0);
    pivot.add(spin);
    g.add(pivot);
    wheels.push(spin);
  }
  const beam = new THREE.SpotLight(0xffe6b0, 0, 22, 0.5, 0.5);
  beam.position.set(sp.len / 2, 0.8, 0);
  beam.target.position.set(sp.len / 2 + 11, 0, 0);
  g.add(beam);
  g.add(beam.target);
  scene.add(g);
  return { group: g, wheels, headMats, beam, barL, barR };
}
function initTraffic() {
  const specs = [
    { kind: 'sedan', x: -28, dir: 1, laneZ: TRAFFIC_CFG.eastLane, cruise: 7.0 },
    { kind: 'hatchback', x: 10, dir: 1, laneZ: TRAFFIC_CFG.eastLane, cruise: 6.3 },
    { kind: 'police', x: 30, dir: -1, laneZ: TRAFFIC_CFG.westLane, cruise: 7.4 }
  ];
  for (const s of specs) {
    const built = buildTrafficCar(s.kind);
    const state = { kind: s.kind, x: s.x, z: s.laneZ, laneZ: s.laneZ, dir: s.dir, speed: s.cruise * 0.7, cruise: s.cruise, braking: false, ahead: null, wheelSpin: 0 };
    built.group.position.set(state.x, 0, state.z);
    built.group.rotation.y = state.dir > 0 ? 0 : Math.PI;
    trafficCars.push({ state, ...built });
  }
}
function updateTraffic(dt) {
  const blockers = [{ x: B.x, z: B.z }];
  if (!B.driving) blockers.push({ x: player.position.x, z: player.position.z });
  const dusk = isDuskElev(dayElev);
  for (const c of trafficCars) {
    trafficStep(c.state, dt, blockers);
    c.group.position.set(c.state.x, 0, c.state.z);
    c.group.rotation.y = c.state.dir > 0 ? 0 : Math.PI;
    for (const w of c.wheels) w.rotation.z = -c.state.wheelSpin;
    c.beam.intensity = dusk ? 55 : 0;
    for (const m of c.headMats) m.color.setHex(dusk ? 0xfff3b8 : 0xd8d4c2);
    if (c.barL && c.barR) {
      const blink = Math.sin(elapsedGlobal * 9 + c.state.x) > 0;
      c.barL.material.color.setHex(blink ? 0x3d7bff : 0x1d3358);
      c.barR.material.color.setHex(blink ? 0x5a2323 : 0xd94a4a);
    }
  }
}
function initPedestrians() {
  const specs = [
    { x: -26, z: PED_CFG.northZ, dir: 1, shirt: 0xb23a2e, cap: 0x22354d },
    { x: 14, z: PED_CFG.northZ, dir: -1, shirt: 0x2a9d8f, cap: null },
    { x: -8, z: PED_CFG.southZ, dir: 1, shirt: 0xe0a100, cap: 0x6b4f2a },
    { x: 28, z: PED_CFG.southZ, dir: -1, shirt: 0x3d5a80, cap: null },
    { x: 2, z: PED_CFG.northZ, dir: 1, shirt: 0x6a994e, cap: 0x8a3324 }
  ];
  specs.forEach((s, i) => {
    const obj = makePerson(s.shirt, SKIN[i % SKIN.length], s.cap);
    obj.position.set(s.x, 0.03, s.z);
    scene.add(obj);
    const state = { x: s.x, z: s.z, dir: s.dir, speed: 1.15 + i * 0.09, pauseT: 0, pauseDur: 2.4 + (i % 3) * 0.8, pauseX: null, phase: Math.random() * 6, moving: true };
    state.pauseX = pedNextPauseX(state);
    streetPeds.push({ state, obj });
  });
}
function updatePedestrians(dt) {
  for (const p of streetPeds) {
    pedStep(p.state, dt);
    p.obj.position.x = p.state.x;
    p.obj.position.z = p.state.z;
    p.obj.rotation.y = p.state.dir > 0 ? Math.PI / 2 : -Math.PI / 2;
    animateActor(p.obj, dt, p.state.moving);
    p.obj.position.y = 0.03 + (p.state.moving ? Math.abs(Math.sin(p.state.phase)) * 0.04 : 0);
  }
}
initTraffic();
initPedestrians();
buildWaffenStand(); // COMBAT-EXPANSION: Willi + Ring (einmalig)

// Ego-Haende/Waffe an der Kamera (Web ist immer 1st-Person): fuenf
// kleine Gruppen, je Slot eine sichtbar. Dezent unten rechts, mit
// Lauf-Wippen und kurzem Kick beim Waffenwechsel (updateCamera).
const weaponView = new THREE.Group();
scene.add(camera);
camera.add(weaponView);
weaponView.position.set(0.30, -0.26, -0.55);
const vmSlots = [];
function vmGroup() {
  const g = new THREE.Group();
  weaponView.add(g);
  vmSlots.push(g);
  return g;
}
function vmFist(parent, x, y, z, s, material) {
  const m = new THREE.Mesh(new THREE.SphereGeometry(0.055, 14, 12), material);
  m.position.set(x, y, z);
  m.scale.set(s, s * 0.85, s * 1.15);
  parent.add(m);
  return m;
}
function vmSleeve(parent, x, y, z, flip) {
  const m = cyl(parent, 0.042, 0.052, 0.22, 0x323844, x, y, z);
  m.rotation.x = Math.PI / 2.3;
  m.rotation.z = flip ? 0.55 : -0.55;
  return m;
}
{
  const skin = mat(0xd8aa80);
  const skinD = mat(0xc49466);
  // Slot 0: Faust - beide Haende mit Aermeln
  const g0 = vmGroup();
  vmSleeve(g0, 0.10, -0.13, 0.10, false);
  vmFist(g0, 0.05, -0.03, -0.02, 1.1, skin);
  vmSleeve(g0, -0.34, -0.15, 0.10, true);
  vmFist(g0, -0.28, -0.05, -0.01, 1.0, skinD);
  // Slot 1: Messer - Griffhand, dunkler Griff, silberne Klinge
  const g1 = vmGroup();
  vmSleeve(g1, 0.10, -0.13, 0.10, false);
  vmFist(g1, 0.05, -0.03, -0.02, 1.05, skin);
  box(g1, 0.035, 0.045, 0.13, 0x2c2622, 0.05, -0.005, -0.11);
  const blade = box(g1, 0.010, 0.038, 0.20,
    new THREE.MeshStandardMaterial({ color: 0xd6dce4, roughness: 0.32, metalness: 0.65 }),
    0.05, 0.012, -0.27);
  blade.rotation.x = -0.07;
  // Slot 2: Schlaeger - Griffhand und Holzschlaeger schraeg nach oben
  const g2 = vmGroup();
  vmSleeve(g2, 0.10, -0.13, 0.10, false);
  vmFist(g2, 0.05, -0.03, -0.02, 1.05, skin);
  const batHandle = cyl(g2, 0.014, 0.017, 0.17, 0x7a542c, 0.045, 0.02, -0.10);
  batHandle.rotation.x = Math.PI / 2 + 0.55;
  const batBarrel = cyl(g2, 0.034, 0.024, 0.26, 0xba864a, 0.03, 0.10, -0.22);
  batBarrel.rotation.x = Math.PI / 2 + 0.55;
  // Slot 3: Pistole - Griffhand, Stuetzhand, dunkler Schlitten
  const g3 = vmGroup();
  vmSleeve(g3, 0.10, -0.13, 0.10, false);
  const grip = box(g3, 0.045, 0.11, 0.055, 0x1a1a1e, 0.05, -0.07, -0.03);
  grip.rotation.x = 0.35;
  vmFist(g3, 0.05, -0.045, -0.03, 1.0, skin);
  vmFist(g3, -0.015, -0.035, -0.10, 0.9, skinD);
  box(g3, 0.045, 0.050, 0.24, 0x282c34, 0.05, 0.005, -0.17);
  box(g3, 0.030, 0.030, 0.05, 0x18181c, 0.05, 0.008, -0.30);
  const flash = new THREE.Mesh(
    new THREE.PlaneGeometry(0.22, 0.22),
    new THREE.MeshBasicMaterial({ color: 0xffc93c, transparent: true, opacity: 0.95, depthWrite: false })
  );
  flash.position.set(0.05, 0.01, -0.36);
  flash.visible = false;
  flash.name = 'muzzleFlash';
  g3.add(flash);
  const flashCore = new THREE.Mesh(
    new THREE.SphereGeometry(0.045, 10, 8),
    new THREE.MeshBasicMaterial({ color: 0xfff3b0, transparent: true, opacity: 0.95, depthWrite: false })
  );
  flashCore.position.copy(flash.position);
  flashCore.visible = false;
  flashCore.name = 'muzzleFlashCore';
  g3.add(flashCore);
  // Slot 4: Knoblauch - Griffhand und weisse Knolle mit gruenem Stiel
  const g4 = vmGroup();
  vmSleeve(g4, 0.10, -0.13, 0.10, false);
  vmFist(g4, 0.05, -0.03, -0.02, 1.05, skin);
  const bulb = new THREE.Mesh(new THREE.SphereGeometry(0.075, 12, 10), mat(0xf0ead8));
  bulb.position.set(0.055, 0.045, -0.20);
  bulb.scale.set(1.0, 1.15, 0.9);
  g4.add(bulb);
  const stem = cyl(g4, 0.016, 0.024, 0.11, 0x96a45c, 0.055, 0.145, -0.20);
  stem.rotation.x = 0.25;
  // Slot 5: Schlagring - Griffhand + dunkles Band mit Knoechel-Buckeln
  const g5 = vmGroup();
  vmSleeve(g5, 0.10, -0.13, 0.10, false);
  vmFist(g5, 0.05, -0.03, -0.02, 1.2, skin);
  box(g5, 0.09, 0.05, 0.04, 0x3a3c44, 0.05, 0.005, -0.10);
  box(g5, 0.025, 0.03, 0.03, 0x969aa4, 0.02, 0.03, -0.12);
  box(g5, 0.025, 0.03, 0.03, 0x969aa4, 0.08, 0.03, -0.12);
  // Slot 6: Brecheisen - lange Stange mit abgeflachter Spitze
  const g6 = vmGroup();
  vmSleeve(g6, 0.10, -0.13, 0.10, false);
  vmFist(g6, 0.05, -0.03, -0.02, 1.05, skin);
  const crowBar = cyl(g6, 0.016, 0.016, 0.34, 0x7e828a, 0.05, 0.03, -0.16);
  crowBar.rotation.x = Math.PI / 2 + 0.35;
  const crowTip = box(g6, 0.035, 0.05, 0.10, 0x60646c, 0.05, 0.11, -0.31);
  crowTip.rotation.x = 0.7;
  // Slot 7: Elektroschocker - gelber Korpus + Stifte + Bogen-Plane
  const g7 = vmGroup();
  vmSleeve(g7, 0.10, -0.13, 0.10, false);
  vmFist(g7, 0.05, -0.03, -0.02, 1.05, skin);
  box(g7, 0.055, 0.07, 0.15, 0xe8b62a, 0.05, 0.0, -0.11);
  box(g7, 0.012, 0.012, 0.05, 0xc8ccd4, 0.035, 0.015, -0.21);
  box(g7, 0.012, 0.012, 0.05, 0xc8ccd4, 0.065, 0.015, -0.21);
  const arc = new THREE.Mesh(
    new THREE.PlaneGeometry(0.09, 0.09),
    new THREE.MeshBasicMaterial({ color: 0x8ce6ff, transparent: true, opacity: 0.9, depthWrite: false })
  );
  arc.position.set(0.05, 0.015, -0.26);
  arc.visible = false;
  arc.name = 'taserArc';
  g7.add(arc);
  for (const g of vmSlots) {
    g.traverse((o) => { o.castShadow = false; o.receiveShadow = false; });
  }
}
// Razor-Viewmodel (Chunk 2): Gruppe an der Kamera wie die Waffen.
// Zwei Handschuh-Boxen (Hautfarbe), duenne Metall-Klinge, rote
// Linie am linken Unterarm (waechst mit dem Zug, bleibt als Spur
// bis zur Dusche). Phasen/Pose stellt der Razor-Adapter unten.
const razorVm = new THREE.Group();
razorVm.visible = false;
weaponView.add(razorVm);
const razorVmParts = {};
{
  const skin = 0xd6a882, sleeve = 0x2c3442;
  const lSleeve = box(razorVm, 0.20, 0.055, 0.055, sleeve, -0.31, -0.105, -0.13);
  lSleeve.rotation.set(0, -0.35, 0.30);
  const lHand = box(razorVm, 0.17, 0.028, 0.075, skin, -0.195, -0.088, -0.20);
  lHand.rotation.set(0.05, 0.38, 0.05);
  razorVmParts.line = box(razorVm, 0.14, 0.005, 0.005, 0x74100f, -0.175, -0.070, -0.205);
  razorVmParts.line.rotation.set(0, 0.38, 0.05);
  razorVmParts.line.scale.x = 0.05;
  const rSleeve = box(razorVm, 0.20, 0.055, 0.055, sleeve, 0.15, -0.075, -0.04);
  rSleeve.rotation.set(0, 0.45, -0.25);
  razorVmParts.rHand = new THREE.Group();
  razorVmParts.rHand.position.set(0.06, -0.04, -0.03);
  razorVm.add(razorVmParts.rHand);
  box(razorVmParts.rHand, 0.075, 0.052, 0.085, skin, 0, 0, 0);
  const fing = box(razorVmParts.rHand, 0.05, 0.03, 0.05, 0xb98a64, -0.03, 0.005, -0.045);
  fing.rotation.set(0.2, 0.3, 0);
  const blade = box(razorVmParts.rHand, 0.09, 0.015, 0.03, 0xc8ccd4, -0.055, 0.012, -0.055);
  blade.rotation.set(0, 0.55, 0.15);
  razorVmParts.lHand = lHand;
  razorVmParts.lSleeve = lSleeve;
  razorVmParts.rSleeve = rSleeve;
}
let muzzleT = 0;
function setMuzzleFlash(on) {
  const g3 = vmSlots[3];
  if (!g3) return;
  const flash = g3.getObjectByName('muzzleFlash');
  const core = g3.getObjectByName('muzzleFlashCore');
  if (flash) flash.visible = on;
  if (core) core.visible = on;
}
function noiseBurst(dur, vol, freq) {
  if (!soundOn) return;
  const ctx = ensureAudio();
  if (!ctx) return;
  try {
    const len = Math.max(1, Math.floor(ctx.sampleRate * dur));
    const buf = ctx.createBuffer(1, len, ctx.sampleRate);
    const data = buf.getChannelData(0);
    for (let i = 0; i < len; i++) data[i] = (Math.random() * 2 - 1) * (1 - i / len);
    const src = ctx.createBufferSource();
    src.buffer = buf;
    const filter = ctx.createBiquadFilter();
    filter.type = 'bandpass';
    filter.frequency.value = freq;
    filter.Q.value = 0.7;
    const gain = ctx.createGain();
    gain.gain.value = vol * (optSfxVol / 100);
    src.connect(filter).connect(gain).connect(ctx.destination);
    src.start();
  } catch { /* Geräusch ist optional */ }
}
function playShot() { noiseBurst(0.13, 0.5, 1400); playTone('bad'); }
function playSwing() { noiseBurst(0.09, 0.16, 700); }
function updateWeaponView() {
  for (let i = 0; i < vmSlots.length; i++) vmSlots[i].visible = i === S.weaponSlot;
  const ch = document.getElementById('crosshair');
  if (ch) ch.style.display = S.weaponSlot === 3 ? 'block' : 'none';
}

// ---- Schießen, Blut, Leichen und Müllabfuhr (Web-Spiegel) --------------
function addBloodM(x, z, r) {
  const m = new THREE.Mesh(
    new THREE.CircleGeometry(r, 12),
    new THREE.MeshBasicMaterial({ color: 0x7d1216 })
  );
  m.rotation.x = -Math.PI / 2;
  m.position.set(
    x + (Math.random() - 0.5) * 0.55,
    FLOOR_Y + 0.012 + bloodMarks.length * 0.0002,
    z + (Math.random() - 0.5) * 0.55
  );
  scene.add(m);
  bloodMarks.push({ m, t: 90 });
  if (bloodMarks.length > 24) {
    const old = bloodMarks.shift();
    try { scene.remove(old.m); } catch { /* schon weg */ }
  }
}

function updateBlood(dt) {
  for (let i = bloodMarks.length - 1; i >= 0; i--) {
    const b = bloodMarks[i];
    b.t -= dt;
    if (b.t <= 0) {
      scene.remove(b.m);
      bloodMarks.splice(i, 1);
    } else if (b.m.material) {
      b.m.material.transparent = b.t < 10;
      b.m.material.opacity = Math.max(0, Math.min(1, b.t / 10));
    }
  }
}

function killWebResident(obj) {
  if (!obj || obj.userData.dead) return;
  obj.userData.dead = true;
  obj.userData.bleed = 0;
  if (obj === westeObj) westeEndEvent();
  obj.rotation.x = -Math.PI / 2;
  obj.position.y = FLOOR_Y + 0.16;
  for (let i = 0; i < 4; i++) addBloodM(obj.position.x, obj.position.z, 0.22 + Math.random() * 0.14);
  const rec = resident && resident.obj === obj ? resident : null;
  const idx = settledPeople.indexOf(obj);
  const entry = idx >= 0 ? taxResidents[idx] : null;
  const nm = rec ? rec.name : entry ? entry.name : 'Asylant';
  if (rec) {
    if (channel) channel = null;
    resident = null;
    spawnTimer = 4.0;
    opacityRingFor(null);
    targetMarker.visible = false;
  }
  if (idx >= 0) {
    for (let ci = complaints.length - 1; ci >= 0; ci--) {
      if (complaints[ci].entry === entry) complaints.splice(ci, 1);
    }
    for (let mi = settledMovers.length - 1; mi >= 0; mi--) {
      if (settledMovers[mi].obj === obj) settledMovers.splice(mi, 1);
    }
    settledPeople.splice(idx, 1);
    taxResidents.splice(idx, 1);
    S.settled = settledPeople.length;
    S.taxPapers = taxResidents;
    updateBeds();
  }
  corpses.push({ obj, name: nm, t: 0, calling: 0, taken: false });
  toast(`Bewohner verblutet. Der Bestatter verweigert Asylanten – Müllabfuhr mit E rufen.`, 'bad');
  console.log(`[corpse] dead resident=${nm} corpses=${corpses.length}`);
  saveState();
  updateHUD();
}

function hitResident(obj) {
  const u = obj.userData;
  if (u.dead) {
    toast('Treffer auf Leiche. Die ist schon tot.', '');
    return;
  }
  u.fighterKind = 'resident';
  if (u.hp === undefined) u.hp = 100;
  u.hp -= 60;
  u.bleed = 18;
  u.bloodAcc = 0.7;
  u.aggro = 10;
  u.atkCd = 0.65;
  mobOnResidentHitWeb(obj, 60, true); // GTA-MOB: Schuss auf Bewohner
  addBloodM(obj.position.x, obj.position.z, 0.24);
  addBloodM(obj.position.x, obj.position.z, 0.17);
  if (u.hp <= 0) {
    killWebResident(obj);
  } else {
    toast('Bewohner getroffen – blutet. Zweiter Schuss tötet.', 'bad');
    console.log(`[shot] resident wound hp=${u.hp}`);
  }
  wantedRaise('schuss');
}

function hitIntruder(obj, dmg, source) {
  if (!obj) return;
  const u = obj.userData;
  if (!u) return;
  if (u.dead) {
    toast('Treffer auf Leiche. Der Eindringling ist schon tot.', '');
    return;
  }
  const intr = synIntruders.find((x) => x.obj === obj);
  u.fighterKind = 'intruder';
  if (u.hp === undefined) u.hp = 100;
  u.hp -= dmg;
  u.bleed = Math.max(u.bleed || 0, source === 'melee' ? 8 : 18);
  u.bloodAcc = source === 'melee' ? 0.55 : 0.7;
  u.aggro = 10;
  u.atkCd = 0.65;
  addBloodM(obj.position.x, obj.position.z, 0.22);
  addBloodM(obj.position.x, obj.position.z, 0.15);
  if (u.hp <= 0) {
    u.dead = true;
    u.bleed = 0;
    u.aggro = 0;
    obj.rotation.x = -Math.PI / 2;
    obj.position.y = FLOOR_Y + 0.16;
    for (let i = 0; i < 4; i++) addBloodM(obj.position.x, obj.position.z, 0.22 + Math.random() * 0.14);
    if (intr) intr.state = 'dead';
    corpses.push({ obj, name: 'Eindringling', t: 0, calling: 0, taken: false });
    toast(source === 'bleed' ? 'Eindringling verblutet - kein Staatsbürger, keine Buße. Müllabfuhr mit E rufen.' : 'Eindringling tot - kein Staatsbürger, keine Buße. Müllabfuhr mit E rufen.', 'bad');
    console.log(`[corpse] dead intruder source=${source} corpses=${corpses.length}`);
    saveState();
    updateHUD();
  } else {
    toast(`${source === 'melee' ? WEAPON_NAMES[S.weaponSlot] : 'Schuss'}: Eindringling getroffen (${u.hp} HP) - wehrt sich!`, 'bad');
    console.log(`[${source}] intruder wound hp=${u.hp} source=${source}`);
  }
}

function hitProtected(obj) {
  S.geld = Math.max(0, S.geld - 25);
  S.ruf = Math.max(0, (S.ruf || 0) - 1);
  player.position.set(0, FLOOR_Y, 5.4);
  viewYaw = Math.PI;
  viewPitch = 0;
  if (channel) channel = null;
  try { mobCalmWeb(40, 25, 'KO'); } catch { /* Meute folgt spaeter */ } // INTEGRATION: Zwangs-Checkpoint beruhigt die Meute wie ein KO
  toast('Staatsbürger erschossen: 25 EUR Buße, zurück zum Checkpoint.', 'bad');
  wantedRaise('schuss');
  playTone('bad');
  saveState();
  updateHUD();
  console.log(`[shot] protected fine=25 dist=checkpoint`);
}

// Luftschuss-Staffel (Chunk 3, P1-1, Web-Spiegel von PS2): ab 4
// Luftschuessen ohne Treffer in 30 s genau 1 Stern je Serie.
let airShotStreakWeb = 0;
let airShotTWeb = 0;
let airStarGivenWeb = false;
function airShotNotorietyWeb(streak) { return streak >= 4 ? 1 : 0; }
function airShotResetWeb() { airShotStreakWeb = 0; airShotTWeb = 0; airStarGivenWeb = false; }
function airShotTickWeb(dt) {
  if (airShotTWeb > 0) {
    airShotTWeb -= dt;
    if (airShotTWeb <= 0) {
      if (airShotStreakWeb > 0) console.log(`[shot] safe streak reset streak=${airShotStreakWeb}`);
      airShotResetWeb();
    }
  }
}
function shootWeb() {
  if (S.ammo <= 0) {
    toast('Magazin leer – im Baumarkt Munition kaufen (12 EUR).', 'bad');
    playTone('bad');
    return;
  }
  S.ammo -= 1;
  weaponKick = 1.5;
  muzzleT = 0.08;
  setMuzzleFlash(true);
  playShot();
  const hit = aimCandidate(14, Math.min(0.999, 0.992 + (1 - subAimConeFactor(subStageForPeg(S.alkPeg || 0)) * razorAimFactor()) * 0.018));
  if (!hit) {
    airShotStreakWeb += 1; // Chunk 3: Staffel zaehlt Luftschuesse in 30 s
    airShotTWeb = 30;
    if (airShotNotorietyWeb(airShotStreakWeb) === 1 && !airStarGivenWeb) {
      airStarGivenWeb = true;
      wantedRaise('luftschuss');
    }
    console.log(`[shot] safe no person streak=${airShotStreakWeb} air_stars=${airShotNotorietyWeb(airShotStreakWeb)}`);
    mobProvokeWeb(MOB_KIND_WEAPON, player.position.x, player.position.z, 1); // GTA-MOB: Luftschuss stoert die Ruhe
    toast('Schuss in sichere Richtung.', '');
    updateHUD();
    return;
  }
  airShotResetWeb(); // Treffer bricht die Serie
  console.log(`[shot] fired kind=${hit.kind} dist=${hit.d.toFixed(1)} ammo=${S.ammo}`);
  if (hit.kind === 'resident') hitResident(hit.obj);
  else if (hit.kind === 'intruder') hitIntruder(hit.obj, 60, 'shot');
  else hitProtected(hit.obj);
  updateHUD();
}

function aimCandidate(maxDist, minDot) {
  const dirx = Math.sin(viewYaw);
  const dirz = Math.cos(viewYaw);
  let best = null;
  let bestD = maxDist;
  const consider = (obj, kind) => {
    if (!obj || !obj.visible || obj.userData.dead) return;
    const dx = obj.position.x - player.position.x;
    const dz = obj.position.z - player.position.z;
    const d = Math.hypot(dx, dz);
    if (d < 0.3 || d > maxDist) return;
    if ((dx * dirx + dz * dirz) / d < minDot) return;
    if (d >= bestD) return;
    bestD = d;
    best = { obj, kind, d };
  };
  consider(resident && resident.obj, 'resident');
  for (const p of settledPeople) consider(p, 'resident');
  if (taxOfficerActor && taxOfficerActor.visible && S.weekLeft <= 20) consider(taxOfficerActor, 'protected');
  for (const c of caregiverActors) consider(c.obj, 'protected');
  for (const x of synIntruders) {
    if (x.state === 'enter' || x.state === 'in') consider(x.obj, 'intruder');
  }
  return best;
}

function meleeWeb() {
  // COMBAT-EXPANSION: Boxkette (Faust/Ring), Messer Stich/Schnitt mit
  // Blut-Stapeln, Stink-Hieb, Strom-Betaeubung. Slot 3 schiesst separat.
  const slot = S.weaponSlot;
  if (slot === 3) { shootWeb(); return; }
  const live = combatLive;
  let kindIdx = 0;
  let quality = 1;
  const isBox = slot === 0 || slot === 5;
  if (isBox) { kindIdx = boxingPunchFor(live.comboIdx); quality = comboQuality(live.gapT); }
  else if (slot === 1) { kindIdx = knifeKindFor(live.gapT); }
  if (slot === 7 && (S.elektroCharge || 0) < 25) {
    weaponKick = 0.7;
    live.gapT = 0;
    toast(`Schocker leer (${S.elektroCharge || 0}%). Lädt von allein – Geduld, Amt wartet.`, 'bad');
    playTone('bad');
    console.log(`[combat] taser empty charge=${S.elektroCharge || 0}`);
    return;
  }
  weaponKick = 1.2;
  live.swingT = 0.22;
  live.lastKind = kindIdx;
  live.gapT = 0;
  const hit = aimCandidate(1.9, 0.25);
  playSwing();
  const boutTarget = !!(live.bout.active && hit && hit.obj === live.bout.obj);
  const tgtGuard = !!(boutTarget && (hit.obj.userData.boxGuardT || 0) > 0);
  const tgtParry = !!(tgtGuard && (hit.obj.userData.boxGuardT || 0) > 0.72);
  const st = combatResolve(slot, kindIdx, live.stamina, quality, hit ? hit.d : 99, tgtGuard, tgtParry);
  { const whiffP = subWhiffChance(subStageForPeg(S.alkPeg || 0)); // Substanz: Stufe 3 taumelt
    if (whiffP > 0 && !st.whiff && subRollPct() < whiffP * 100) st.whiff = true;
    if (!st.whiff) { st.dmg *= subMeleeFactor(); if (slot === 0 || slot === 1) st.dmg *= razorMeleeFactor(); } }
  live.stamina = Math.max(0, live.stamina - st.stamCost);
  if (slot === 7) S.elektroCharge = elektroStep(S.elektroCharge || 0, 0, true);
  if (isBox) {
    if (st.whiff || quality === 0) live.comboIdx = 0;
    else live.comboIdx += 1;
  }
  if (!hit || st.whiff) {
    if (slot >= 1) mobProvokeWeb(MOB_KIND_WEAPON, player.position.x, player.position.z, 1); // GTA-MOB: Fuchteln (Integration im E-Whiff)
    toast(slot === 4 ? 'Stink-Hieb ins Leere. Der Knoblauch riecht trotzdem.' : 'Ins Leere geschlagen.', '');
    console.log(`[combat] swing slot=${slot} kind=${kindIdx} qual=${quality} whiff=1 stam=${Math.round(live.stamina)}`);
    console.log(`[melee] swing slot=${slot} hit_kind=-1`);
    return;
  }
  const obj = hit.obj;
  const u = obj.userData;
  const dirx = Math.sin(viewYaw);
  const dirz = Math.cos(viewYaw);
  obj.position.x = Math.max(-13.2, Math.min(13.2, obj.position.x + dirx * st.push));
  obj.position.z = Math.max(-7.2, Math.min(7.2, obj.position.z + dirz * st.push));
  let dmg = st.dmg;
  if (live.counterT > 0 && isBox) { dmg *= 1.5; live.counterT = 0; }
  const intr = synIntruders.find((x) => x.obj === obj);
  const applyBleed = () => {
    if (slot === 1 && st.bleedAdd > 0) {
      u.bleedStacks = bleedAddStacks(u.bleedStacks || 0, st.bleedAdd);
      u.bleed = Math.max(u.bleed || 0, bleedSeconds(u.bleedStacks));
      u.bloodAcc = 0.55;
    } else if (slot === 2) {
      u.bleed = Math.max(u.bleed || 0, 4);
      u.bloodAcc = 0.55;
    }
  };
  if (hit.kind === 'resident') {
    if (obj === (resident && resident.obj) && resident) {
      const spot = stationSpotFor(STAGES[resident.stageIdx], resident);
      resident.tx = spot.x;
      resident.tz = spot.z;
      resident.state = 'walking';
    }
    u.fighterKind = 'resident';
    if (u.hp === undefined) u.hp = 100;
    u.hp -= dmg;
    applyBleed();
    if (slot === 7) u.stunT = Math.max(u.stunT || 0, st.stunSec);
    u.aggro = 9;
    u.atkCd = 0.75;
    mobOnResidentHitWeb(obj, dmg, false); // GTA-MOB: Bewohner angegriffen (Integration: gilt auch fuer Bout-Treffer)
    if (st.hitKind === 'sharp') addBloodM(obj.position.x, obj.position.z, boutTarget && st.parried ? 0.10 : 0.20);
    else if (slot === 2) addBloodM(obj.position.x, obj.position.z, 0.12);
    if (boutTarget) {
      const lbl = combatHitLabel(slot, kindIdx, st.parried, st.guardBroken, live.bout.mode);
      toast(`${lbl}: Gegner ${Math.max(0, Math.round(u.hp))} HP${st.parried ? ' – Konter mit F!' : ''}`, st.parried ? 'gold' : 'bad');
      console.log(`[combat] bout hit slot=${slot} kind=${kindIdx} qual=${quality} dmg=${Math.round(dmg)} hp=${Math.round(u.hp)} stacks=${u.bleedStacks || 0}`);
      if (u.hp <= 0) endCombatBout(true);
      updateHUD();
      return;
    }
    if (u.hp <= 0) {
      killWebResident(obj);
      console.log(`[melee] hit slot=${slot} kind=resident dmg=${Math.round(dmg)} hp=0 lethal=1 aggro=1`);
    } else {
      toast(`${WEAPON_NAMES[slot]}: Bewohner getroffen (${Math.round(u.hp)} HP) - wehrt sich!`, 'bad');
      console.log(`[melee] hit slot=${slot} kind=resident dmg=${Math.round(dmg)} hp=${Math.round(u.hp)} bleed=${u.bleed || 0} aggro=1`);
    }
  } else if (intr && (intr.state === 'enter' || intr.state === 'in')) {
    intr.scare = Math.min(100, intr.scare + st.scareAdd);
    hitIntruder(obj, dmg, 'melee');
    if (slot === 7) u.stunT = Math.max(u.stunT || 0, st.stunSec);
    console.log(`[combat] hit slot=${slot} kind=intruder dmg=${Math.round(dmg)} scare=${Math.round(intr.scare)}`);
    console.log(`[melee] hit slot=${slot} kind=intruder dmg=${Math.round(dmg)} aggro=1`);
  } else {
    u.fighterKind = 'protected';
    if (u.hp === undefined) u.hp = 100;
    u.hp = Math.max(10, u.hp - dmg);
    applyBleed();
    if (slot === 7) u.stunT = Math.max(u.stunT || 0, st.stunSec);
    u.aggro = 9;
    u.atkCd = 0.75;
    if (slot === 1) addBloodM(obj.position.x, obj.position.z, 0.16);
    toast(`${WEAPON_NAMES[slot]}: Staatsbürger getroffen (${Math.round(u.hp)} HP) - wehrt sich!`, 'bad');
    console.log(`[melee] hit slot=${slot} kind=protected dmg=${Math.round(dmg)} hp=${Math.round(u.hp)} aggro=1`);
  }
  console.log(`[combat] hit slot=${slot} kind=${kindIdx} qual=${quality} dmg=${Math.round(dmg)} whiff=0`);
}

function attackWeb() {
  if (menuOpen || taxDialogOpen || roulette.scuffle || channel || potatoPeeling || comicActive || B.driving) return;
  if (S.weaponSlot === 3) shootWeb();
  else meleeWeb();
}

function updateCombat(dt) {
  if (playerHurtT > 0) playerHurtT = Math.max(0, playerHurtT - dt);
  { // COMBAT-EXPANSION Tick: Ausdauer, Guard (Shift/Rechtsklick), Ladung, Spielerblutung
    const live = combatLive;
    const wantGuard = S.weaponSlot !== 3 && !B.driving
      && (keys.has('ShiftLeft') || keys.has('ShiftRight') || mouseGuard);
    if (wantGuard && !live.guard) live.guardEdgeT = 0;
    live.guard = wantGuard;
    if (live.guard) live.guardEdgeT += dt; else live.guardEdgeT = 99;
    { const stamBefore = live.stamina; live.stamina = staminaStep(live.stamina, dt, live.guard);
      if (!live.guard && live.stamina > stamBefore) { const subRegenF = (subLive && subLive.fatigueT > 0) ? 0.65 : ((S.smokeT || 0) > 0 ? 0.8 : 1); live.stamina = stamBefore + (live.stamina - stamBefore) * subRegenF; } }
    live.gapT += dt;
    if (live.counterT > 0) live.counterT = Math.max(0, live.counterT - dt);
    if (live.dodgeT > 0) live.dodgeT = Math.max(0, live.dodgeT - dt);
    if (live.swingT > 0) live.swingT = Math.max(0, live.swingT - dt);
    if (S.elektro) S.elektroCharge = elektroStep(S.elektroCharge || 0, dt, false);
    const arc7 = vmSlots[7] && vmSlots[7].getObjectByName('taserArc');
    if (arc7) arc7.visible = S.weaponSlot === 7 && live.swingT > 0.05;
    if (live.playerBleedStacks > 0 && live.playerBleedT > 0) {
      live.playerBleedT -= dt;
      playerHp -= dt * bleedDps(live.playerBleedStacks);
      if (live.playerBleedT <= 0) live.playerBleedStacks = 0;
      if (playerHp <= 0) combatPlayerKo();
    }
    if (live.bout.active && distTo(player, RING_POS.x, RING_POS.z) > 6) endCombatBout(false);
  }
  const bleed = (obj) => {
    const u = obj.userData;
    if (!u || !u.bleed || u.dead) return;
    if (u.ghostDownT > 0) { u.bleed = 0; u.bleedStacks = 0; return; } // GHOST-KO: keine Nachblutung (Geist allein toetet nie)
    u.bleed -= dt;
    u.hp -= dt * ((u.bleedStacks || 0) > 0 ? bleedDps(u.bleedStacks) : 5);
    if (u.bleed <= 0) u.bleedStacks = 0; // COMBAT-EXPANSION: Stapel fallen mit der Blutung
    u.bloodAcc = (u.bloodAcc || 0) - dt;
    if (u.bloodAcc <= 0) {
      u.bloodAcc = 1.1;
      addBloodM(obj.position.x, obj.position.z, 0.12);
    }
    if (u.hp <= 0) {
      if (u.fighterKind === 'intruder') {
        hitIntruder(obj, 1, 'bleed');
      } else if (u.fighterKind === 'protected') {
        u.hp = 10;
        u.bleed = 0;
      } else {
        killWebResident(obj);
      }
    }
  };
  if (resident) bleed(resident.obj);
  const people = [...settledPeople];
  for (const p of people) bleed(p);
  for (const c of caregiverActors) if (c.obj) bleed(c.obj);
  if (taxOfficerActor) bleed(taxOfficerActor);
  for (const x of synIntruders) {
    if (x.obj && (x.state === 'enter' || x.state === 'in')) bleed(x.obj);
  }
  // Echte Nahkaempfe: Getroffene schlagen zurueck, der Spieler hat Leben.
  const fighters = [];
  if (resident) fighters.push(resident.obj);
  for (const p of settledPeople) fighters.push(p);
  for (const c of caregiverActors) if (c.obj) fighters.push(c.obj);
  if (taxOfficerActor) fighters.push(taxOfficerActor);
  for (const x of synIntruders) {
    if (x.obj && (x.state === 'enter' || x.state === 'in')) fighters.push(x.obj);
  }
  for (const obj of fighters) {
    const u = obj.userData;
    if (!u || u.dead) continue;
    if (u.atkCd > 0) u.atkCd = Math.max(0, u.atkCd - dt);
    if ((u.stunT || 0) > 0) { u.stunT = Math.max(0, (u.stunT || 0) - dt); continue; } // COMBAT-EXPANSION Strom-Betaeubung
    if (!(u.aggro > 0)) continue;
    if (obj === westeObj) continue; // Kamikaze steht zitternd und kämpft nicht
    u.aggro = Math.max(0, u.aggro - dt);
    if (u.mobMember && !(combatLive.bout.active && combatLive.bout.obj === obj)) continue; // INTEGRATION: Meute-Mitglieder bewegt/schlaegt mobUpdateWeb allein (kein Doppel-Lauf/-Schaden); D-Zeugen ohne Meute jagen hier weiter
    const dx = player.position.x - obj.position.x;
    const dz = player.position.z - obj.position.z;
    const d = Math.hypot(dx, dz);
    if (d < 0.001 || d > 8) continue;
    if (d > 1.15) {
      const step = Math.min(1.85 * dt, d - 1.05);
      obj.position.x = Math.max(-13.2, Math.min(13.2, obj.position.x + (dx / d) * step));
      obj.position.z = Math.max(-7.2, Math.min(7.2, obj.position.z + (dz / d) * step));
    }
    if (d <= 1.35 && !(u.atkCd > 0) && !(playerHurtT > 0)) {
      const kind = u.fighterKind || 'resident';
      let dmg = kind === 'protected' ? 10 : kind === 'intruder' ? 8 : 7;
      if (combatLive.guard && !combatLive.bout.active) {
        if (combatLive.guardEdgeT < 0.18) {
          dmg = 0;
          combatLive.counterT = 1.4;
          toast('Pariert! Konter mit F!', 'gold');
          console.log('[combat] parry npc hit dmg=0 counter=1');
        } else dmg = Math.round(dmg * 0.35);
      } else if (combatLive.dodgeT > 0 && !combatLive.bout.active) {
        dmg = 0;
      }
      if (dmg > 0) playerHp -= dmg;
      playerHurtT = 0.45;
      u.atkCd = 1.15;
      player.position.x = Math.max(-13.2, Math.min(13.2, player.position.x + (dx / d) * 0.28));
      player.position.z = Math.max(-7.2, Math.min(7.2, player.position.z + (dz / d) * 0.28));
      console.log(`[fight] npc hit kind=${kind} dmg=${dmg} player_hp=${Math.max(0, Math.round(playerHp))}`);
      if (playerHp <= 0) combatPlayerKo(); // COMBAT-EXPANSION: gemeinsamer K.o.-Pfad
      updateHUD();
      break;
    }
  }
  { // COMBAT-EXPANSION: Ring-KI (Boxen/Messerduell gegen Bewohner)
    const b = combatLive.bout;
    if (b.active && b.obj && b.obj.userData && b.obj.userData.dead) {
      endCombatBout(true);
    } else if (b.active && b.obj && b.obj.userData) {
      const u2 = b.obj.userData;
      const dx = player.position.x - b.obj.position.x;
      const dz = player.position.z - b.obj.position.z;
      const dist = Math.hypot(dx, dz);
      if (dist > 4.5) {
        console.log(`[combat] bout flee dist=${dist.toFixed(1)}`);
        endCombatBout(false);
      } else {
        if ((u2.boxGuardT || 0) > 0) u2.boxGuardT = Math.max(0, u2.boxGuardT - dt);
        u2.boxStam = staminaStep(u2.boxStam || 100, dt, (u2.boxGuardT || 0) > 0);
        b.actT -= dt;
        if (b.actT <= 0 && !((u2.stunT || 0) > 0)) {
          const act = npcBoxAction(b.seed++, (u2.boxStam || 0) / 100, dist);
          b.actT = npcActCooldown(act);
          let ndmg = 0;
          if (act === 'block') {
            u2.boxGuardT = 0.9;
          } else if (act === 'dodge') {
            const inv = dist > 0.001 ? 1 / dist : 0;
            b.obj.position.x = Math.max(-13.2, Math.min(13.2, b.obj.position.x + (-dz * inv) * 0.7));
            b.obj.position.z = Math.max(-7.2, Math.min(7.2, b.obj.position.z + (dx * inv) * 0.7));
          } else if (act !== 'idle') {
            const base = b.mode === 'knife'
              ? (act === 'jab' ? 10 : act === 'cross' ? 14 : 18)
              : (act === 'jab' ? 8 : act === 'cross' ? 12 : 16);
            if (dist <= 1.6 && combatLive.dodgeT <= 0) {
              ndmg = base * staminaFactor((u2.boxStam || 0) / 100);
              if (b.mode === 'knife' && act === 'heavy') ndmg += 2;
              if (combatLive.guard && combatLive.guardEdgeT < 0.18) {
                ndmg = 0;
                combatLive.counterT = 1.4;
                toast(b.mode === 'knife' ? 'Klinge pariert – Funken!' : 'Pariert! Konter mit F!', 'gold');
                playTone('bad');
                console.log(`[combat] bout parry act=${act} mode=${b.mode}`);
              } else if (combatLive.guard) {
                ndmg = Math.round(ndmg * 0.35);
              }
              if (ndmg > 0) {
                playerHp -= ndmg;
                playerHurtT = 0.45;
                if (b.mode === 'knife') {
                  combatLive.playerBleedStacks = bleedAddStacks(combatLive.playerBleedStacks, act === 'heavy' ? 2 : 1);
                  combatLive.playerBleedT = bleedSeconds(combatLive.playerBleedStacks);
                }
                if (dist > 0.001) {
                  player.position.x = Math.max(-13.2, Math.min(13.2, player.position.x + (dx / dist) * 0.28));
                  player.position.z = Math.max(-7.2, Math.min(7.2, player.position.z + (dz / dist) * 0.28));
                }
                console.log(`[combat] npc act=${act} mode=${b.mode} dmg=${Math.round(ndmg)} hp=${Math.max(0, Math.round(playerHp))}`);
                if (playerHp <= 0) combatPlayerKo();
              }
            }
          }
          u2.boxStam = Math.max(0, (u2.boxStam || 0) - (act === 'heavy' ? 13 : act === 'cross' ? 9 : act === 'jab' ? 6 : 3));
        }
      }
    }
  }
  updateBlood(dt);
}

// ---- Asylanten-Meute (Web-Spiegel der PS2-Regeln aus
// renderware/poc-ps2/gta_mob_mentality.h) --------------------------
// MOB-LOGIC-BEGIN: reine Regeln auf einem flachen Zustandsobjekt
// {mood, grudge:{}, members:[], hotT, chain, lastX, lastZ, atkCd:{}}.
// Dieser Block kennt kein THREE/DOM/S und laeuft im Node-Test pur.
const MOB_KIND_HIT_MELEE = 0;
const MOB_KIND_HIT_SHOT = 1;
const MOB_KIND_WEAPON = 2;
const MOB_KIND_ROULETTE_WIN = 3;
const MOB_KIND_EXPLOSION = 4;
const MOB_KIND_FIRE = 5;
const MOB_KIND_DISTURBANCE = 6;
function mobLevelForMood(mood) {
  if (mood >= 85) return 4;
  if (mood >= 70) return 3;
  if (mood >= 50) return 2;
  if (mood >= 25) return 1;
  return 0;
}
function mobLevelName(level) {
  if (level >= 4) return 'MEUTE';
  if (level === 3) return 'AGGRESSIV';
  if (level === 2) return 'SAUER';
  if (level === 1) return 'GENERVT';
  return 'RUHIG';
}
function mobKindName(kind) {
  if (kind === MOB_KIND_HIT_MELEE) return 'SCHLAEGEREI';
  if (kind === MOB_KIND_HIT_SHOT) return 'SCHUSS';
  if (kind === MOB_KIND_WEAPON) return 'WAFFE';
  if (kind === MOB_KIND_ROULETTE_WIN) return 'ROULETTE-GEWINN';
  if (kind === MOB_KIND_EXPLOSION) return 'SPRENGUNG';
  if (kind === MOB_KIND_FIRE) return 'BRAND';
  if (kind === MOB_KIND_DISTURBANCE) return 'STOERUNG';
  return 'VORFALL';
}
function mobBaseGain(kind) {
  if (kind === MOB_KIND_HIT_MELEE) return 16;
  if (kind === MOB_KIND_HIT_SHOT) return 26;
  if (kind === MOB_KIND_WEAPON) return 9;
  if (kind === MOB_KIND_ROULETTE_WIN) return 11;
  if (kind === MOB_KIND_EXPLOSION) return 20;
  if (kind === MOB_KIND_FIRE) return 28;
  if (kind === MOB_KIND_DISTURBANCE) return 6;
  return 8;
}
function mobRespectFactor(ruf) {
  if (ruf >= 80) return 0.7;
  if (ruf >= 60) return 0.85;
  return 1;
}
function mobGainFor(kind, severity, chain, ruf) {
  const sev = severity <= 1 ? 1 : severity === 2 ? 1.4 : severity === 3 ? 1.9 : 1 + 0.3 * severity;
  const c = Math.max(0, Math.min(4, (chain || 1) - 1));
  return mobBaseGain(kind) * sev * (1 + 0.25 * c) * mobRespectFactor(ruf || 0);
}
function mobSolidRadius(level) { return 5 + 2.5 * Math.max(0, Math.min(4, level || 0)); }
function mobMaxMembers(level) { return [0, 2, 4, 7, 10][Math.max(0, Math.min(4, level || 0))]; }
function mobBarkFor(kind, level) {
  if (level >= 4 && kind !== MOB_KIND_FIRE) return 'Alle da! Das ist jetzt unsere Runde!';
  if (kind === MOB_KIND_HIT_MELEE) return 'Hey! Hand weg von unseren Leuten!';
  if (kind === MOB_KIND_HIT_SHOT) return 'Schuss! Das war zu viel!';
  if (kind === MOB_KIND_WEAPON) return 'Waffe runter, Chef!';
  if (kind === MOB_KIND_ROULETTE_WIN) return 'Der sahnt schon wieder ab!';
  if (kind === MOB_KIND_EXPLOSION) return 'Knallt es jetzt überall?';
  if (kind === MOB_KIND_FIRE) return 'Es brennt! Feuer! Ausrücken!';
  if (kind === MOB_KIND_DISTURBANCE) return 'Ruhe hier! Kein Spielplatz!';
  return 'Wir haben dich im Auge!';
}
function mobCalmBarkText() { return 'Na gut – Hausverbot vorbei. Benimm dich.'; }
function mobCoreProvoke(m, kind, x, z, severity, ruf) {
  const prevLevel = mobLevelForMood(m.mood || 0);
  if ((m.hotT ?? 999) <= 20) m.chain = Math.min(12, (m.chain || 0) + 1);
  else m.chain = 1;
  const gain = mobGainFor(kind, severity, m.chain, ruf);
  m.mood = Math.max(0, Math.min(100, (m.mood || 0) + gain));
  m.hotT = 0;
  m.lastX = x; m.lastZ = z; m.lastKind = kind;
  return { gain, prevLevel, level: mobLevelForMood(m.mood) };
}
function mobCoreHit(m, id, dmg, x, z, isShot, ruf) {
  const sev = dmg >= 50 ? 3 : dmg >= 15 ? 2 : 1;
  const res = mobCoreProvoke(m, isShot ? MOB_KIND_HIT_SHOT : MOB_KIND_HIT_MELEE, x, z, sev, ruf);
  if (!m.grudge || typeof m.grudge !== 'object') m.grudge = {};
  const key = String(id);
  m.grudge[key] = Math.max(0, Math.min(100, (m.grudge[key] || 0) + 12 + dmg * 0.25));
  res.id = id;
  return res;
}
function mobCoreDamage(level, grudge) {
  if (level >= 4) return Math.min(18, 10 + Math.floor((grudge || 0) * 0.06) + ((grudge || 0) > 60 ? 3 : 0));
  if (level === 3) return Math.min(18, 7 + Math.floor((grudge || 0) * 0.06));
  if (level === 2) return Math.min(18, 5 + Math.floor((grudge || 0) * 0.06));
  if (level === 1) return Math.min(18, 3 + Math.floor((grudge || 0) * 0.06));
  return 0;
}
function mobCoreAttackCd(level, grudge) {
  let cd = level >= 4 ? 0.72 : level === 3 ? 1.0 : level === 2 ? 1.3 : 1.6;
  cd -= (grudge || 0) * 0.004;
  return Math.max(0.45, cd);
}
function mobCoreRing(level, rank, total, px, pz) {
  const n = Math.max(1, total || 1);
  const ang = rank * 6.2831853 / n + 0.6 * (level || 0);
  return { x: px + Math.cos(ang) * 1.3, z: pz + Math.sin(ang) * 1.3 };
}
function mobCoreDecay(m, dt, farAway, nearMember) {
  const step = Math.max(0, Math.min(1, Number(dt) || 0));
  m.hotT = (m.hotT ?? 999) + step;
  if (m.hotT > 25) m.chain = 0;
  let rate = farAway ? 1.6 : 0.45;
  if (nearMember && mobLevelForMood(m.mood || 0) >= 3) rate = 0.15;
  const grate = farAway ? 0.8 : 0.35;
  m.mood = Math.max(0, Math.min(100, (m.mood || 0) - rate * step));
  if (m.grudge && typeof m.grudge === 'object') {
    for (const key of Object.keys(m.grudge)) {
      m.grudge[key] = Math.max(0, Math.min(100, (Number(m.grudge[key]) || 0) - grate * step));
    }
  }
  if (mobLevelForMood(m.mood) <= 0 && Array.isArray(m.members)) m.members.length = 0;
  return mobLevelForMood(m.mood);
}
function mobCoreRecruit(m, roster, px, pz) {
  if (!Array.isArray(m.members)) m.members = [];
  if (!m.grudge || typeof m.grudge !== 'object') m.grudge = {};
  const level = mobLevelForMood(m.mood || 0);
  const cap = mobMaxMembers(level);
  if (cap <= 0) { m.members.length = 0; return 0; }
  const ring = mobSolidRadius(level);
  const byId = new Map();
  for (const r of roster) byId.set(r.id, r);
  const scored = [];
  for (const r of roster) {
    if (!r.eligible || m.members.includes(r.id)) continue;
    const g = Number(m.grudge[String(r.id)]) || 0;
    let d = Math.hypot(r.x - (m.lastX || 0), r.z - (m.lastZ || 0));
    const dp = Math.hypot(r.x - px, r.z - pz) * 0.7;
    if (dp < d) d = dp;
    if (g >= 40) d -= 1000;
    if (d <= ring || g >= 40) scored.push({ id: r.id, d, g });
  }
  scored.sort((a, b) => a.d - b.d);
  let added = 0;
  for (const s of scored) {
    if (m.members.length >= cap) break;
    m.members.push(s.id);
    added++;
  }
  if (m.members.length > cap) {
    const withDist = m.members.map((id) => {
      const r = byId.get(id);
      return { id, d: r ? Math.hypot(r.x - px, r.z - pz) : 9999, g: Number(m.grudge[String(id)]) || 0 };
    });
    withDist.sort((a, b) => a.d - b.d);
    const keep = withDist.slice(0, cap).map((w) => w.id);
    let victim = null;
    for (const w of withDist) if (!victim || w.g > victim.g) victim = w;
    if (victim && victim.g >= 40 && !keep.includes(victim.id) && keep.length) keep[keep.length - 1] = victim.id;
    m.members.length = 0;
    m.members.push(...keep);
  }
  return added;
}
function mobCoreCalm(m, moodDrop, grudgeDrop) {
  m.mood = Math.max(0, Math.min(100, (m.mood || 0) - Math.max(0, moodDrop || 0)));
  if (m.grudge && typeof m.grudge === 'object') {
    for (const key of Object.keys(m.grudge)) {
      m.grudge[key] = Math.max(0, Math.min(100, (Number(m.grudge[key]) || 0) - Math.max(0, grudgeDrop || 0)));
    }
  }
  if ((moodDrop || 0) >= 10) m.chain = 0;
  if (mobLevelForMood(m.mood) <= 0 && Array.isArray(m.members)) m.members.length = 0;
  return mobLevelForMood(m.mood);
}
function mobCoreClampSave(m) {
  m.mood = Number.isFinite(Number(m.mood)) ? Math.max(0, Math.min(100, Number(m.mood))) : 0;
  if (!m.grudge || typeof m.grudge !== 'object' || Array.isArray(m.grudge)) m.grudge = {};
  for (const key of Object.keys(m.grudge)) {
    const v = Number(m.grudge[key]);
    m.grudge[key] = Number.isFinite(v) ? Math.max(0, Math.min(100, v)) : 0;
  }
  if (!Array.isArray(m.members)) m.members = [];
  m.members = [...new Set(m.members.map((v) => Math.floor(Number(v))).filter((v) => Number.isFinite(v) && v >= 0))].slice(0, 10);
  if (mobLevelForMood(m.mood) <= 0) m.members = [];
  if (!m.atkCd || typeof m.atkCd !== 'object' || Array.isArray(m.atkCd)) m.atkCd = {};
  for (const key of Object.keys(m.atkCd)) {
    const v = Number(m.atkCd[key]);
    m.atkCd[key] = Number.isFinite(v) ? Math.max(0, Math.min(3, v)) : 0;
  }
  m.hotT = Number.isFinite(Number(m.hotT)) ? Math.max(0, Math.min(999, Number(m.hotT))) : 999;
  m.chain = Math.max(0, Math.min(12, Math.floor(Number(m.chain) || 0)));
  m.lastX = Number.isFinite(Number(m.lastX)) ? Number(m.lastX) : 0;
  m.lastZ = Number.isFinite(Number(m.lastZ)) ? Number(m.lastZ) : 0;
  return m;
}
// MOB-LOGIC-END

// Adapter: 3D-Bewohner, HUD-Panel, Beruhigung, KO (Web-Runtime).
let mobPendBanner = null;
let mobShowerCalmT = 0;
let mobBarkCd = 0;
function mobEnsureState() {
  if (!S.mobGrudge || typeof S.mobGrudge !== 'object' || Array.isArray(S.mobGrudge)) S.mobGrudge = {};
  if (!Array.isArray(S.mobMembers)) S.mobMembers = [];
  if (!S.mobAtkCd || typeof S.mobAtkCd !== 'object' || Array.isArray(S.mobAtkCd)) S.mobAtkCd = {};
  if (!(S.mobNextId >= 1)) S.mobNextId = 1;
  return {
    mood: Number(S.mobMood) || 0, grudge: S.mobGrudge, members: S.mobMembers,
    hotT: S.mobHotT ?? 999, chain: S.mobChain || 0,
    lastX: S.mobLastX || 0, lastZ: S.mobLastZ || 0, lastKind: S.mobLastKind ?? -1,
    atkCd: S.mobAtkCd
  };
}
function mobSyncState(m) {
  S.mobMood = m.mood; S.mobHotT = m.hotT; S.mobChain = m.chain;
  S.mobLastX = m.lastX; S.mobLastZ = m.lastZ; S.mobLastKind = m.lastKind;
  S.mobGrudge = m.grudge; S.mobMembers = m.members; S.mobAtkCd = m.atkCd;
}
function mobRoster() {
  const roster = [];
  const seen = new Set();
  const busy = new Set();
  try { for (const mv of settledMovers) busy.add(mv.obj); } catch { /* Runtime folgt */ }
  const add = (obj, isBusy) => {
    if (!obj || !obj.userData || obj.userData.dead) return;
    const u = obj.userData;
    if (u.mobId === undefined) { u.mobId = Math.floor(S.mobNextId || 1); S.mobNextId = u.mobId + 1; }
    if (seen.has(u.mobId)) return;
    seen.add(u.mobId);
    roster.push({
      id: u.mobId, obj, x: obj.position.x, z: obj.position.z,
      eligible: !isBusy && obj !== westeObj && !!obj.visible
    });
  };
  if (resident && resident.obj) add(resident.obj, resident.state === 'walking');
  for (const p of settledPeople) add(p, busy.has(p));
  return roster;
}
function mobQueueBannerWeb(prevLevel, nowLevel) {
  if (nowLevel <= prevLevel) return;
  if (nowLevel >= 4) mobPendBanner = { title: 'DIE MEUTE KOMMT', l2: 'Alle Bewohner stehen auf – weglaufen oder entschuldigen!', l3: '' };
  else if (nowLevel === 3) mobPendBanner = { title: 'PRÜGELSTRAFE FÜR DEN CHEF', l2: 'Sie kreisen dich ein und schlagen zu.', l3: 'Dusche, Essen oder Entschuldigung zahlen.' };
  else if (nowLevel >= 1) mobPendBanner = { title: 'MEUTE-STIMMUNG STEIGT', l2: 'Bewohner sammeln sich um den Vorfall.', l3: '' };
}
function mobProvokeWeb(kind, x, z, severity) {
  const m = mobEnsureState();
  const prev = mobLevelForMood(m.mood);
  const res = mobCoreProvoke(m, kind, x, z, severity, S.ruf || 0);
  mobSyncState(m);
  if (subStageForPeg(S.alkPeg || 0) === 2 && res.gain > 0) { const cut = res.gain * 0.2; mobCalmWeb(cut, 0, 'SUBSTANCE'); console.log(`[substance] mob gain cut stage=2 cut=${cut.toFixed(1)}`); }
  mobQueueBannerWeb(prev, res.level);
  console.log(`[mob] provoke kind=${mobKindName(kind)} sev=${severity} gain=${res.gain.toFixed(1)} mood=${Math.round(m.mood)} level=${res.level} chain=${m.chain} bark=${mobBarkFor(kind, res.level)}`);
  if (res.level >= 2) toast(mobBarkFor(kind, res.level), 'bad');
  updateMobPanel();
  return res;
}
function mobOnResidentHitWeb(obj, dmg, isShot) {
  if (!obj || !obj.userData) return null;
  let entry = null;
  try { entry = mobRoster().find((r) => r.obj === obj) || null; } catch { entry = null; }
  if (!entry) {
    const u = obj.userData;
    if (u.mobId === undefined) { u.mobId = Math.floor(S.mobNextId || 1); S.mobNextId = u.mobId + 1; }
    entry = { id: u.mobId, x: obj.position.x, z: obj.position.z };
  }
  const m = mobEnsureState();
  const prev = mobLevelForMood(m.mood);
  const res = mobCoreHit(m, entry.id, dmg, entry.x, entry.z, isShot, S.ruf || 0);
  mobSyncState(m);
  if (subStageForPeg(S.alkPeg || 0) === 2 && res.gain > 0) { const cut = res.gain * 0.2; mobCalmWeb(cut, 0, 'SUBSTANCE'); console.log(`[substance] mob gain cut stage=2 cut=${cut.toFixed(1)}`); }
  mobQueueBannerWeb(prev, res.level);
  console.log(`[mob] provoke kind=${mobKindName(isShot ? MOB_KIND_HIT_SHOT : MOB_KIND_HIT_MELEE)} mob=${entry.id} dmg=${dmg} gain=${res.gain.toFixed(1)} mood=${Math.round(m.mood)} level=${res.level} grudge=${Math.round(m.grudge[String(entry.id)] || 0)}`);
  if (res.level >= 2) toast(mobBarkFor(isShot ? MOB_KIND_HIT_SHOT : MOB_KIND_HIT_MELEE, res.level), 'bad');
  updateMobPanel();
  return res;
}
function mobCalmWeb(moodDrop, grudgeDrop, label) {
  const m = mobEnsureState();
  const before = Math.round(m.mood);
  mobCoreCalm(m, moodDrop, grudgeDrop);
  mobSyncState(m);
  console.log(`[mob] calm via=${label || 'MANUELL'} drop=${moodDrop} mood=${before}->${Math.round(m.mood)} level=${mobLevelForMood(m.mood)} members=${m.members.length}`);
  updateMobPanel();
  return m.mood;
}
function mobApologizeWeb() {
  const apologyCost = subStageForPeg(S.alkPeg || 0) >= 2 ? 5 : 15; // Substanz: betrunken billiger
  const m = mobEnsureState();
  if (m.mood < 10) return false;
  if (S.geld < apologyCost) {
    toast(`Entschuldigung kostet ${apologyCost} EUR – Geld fehlt.`, 'bad');
    playTone('bad');
    console.log(`[mob] apology denied geld=${S.geld} cost=${apologyCost} mood=${Math.round(m.mood)}`);
    return true;
  }
  S.geld -= apologyCost;
  mobCalmWeb(25, 20, 'ENTSCHULDIGUNG');
  toast(`Entschuldigung angenommen: ${apologyCost} EUR für Kaffee und Blumen. ${mobCalmBarkText()}`, 'ok');
  playTone('ok');
  console.log(`[mob] apology cost=${apologyCost} mood=${Math.round(S.mobMood)} geld=${S.geld}`);
  saveState();
  updateHUD();
  return true;
}
function mobPlayerKoWeb() {
  playerHp = 100;
  try { // INTEGRATION: E-Kampfzustand mit zuruecksetzen (kein Phantom-Bout, kein Doppel-KO durch Spielerblutung)
    if (combatLive.bout.active) endCombatBout(false);
    combatLive.playerBleedStacks = 0;
    combatLive.playerBleedT = 0;
  } catch { /* Kampfzustand folgt spaeter */ }
  S.geld = Math.max(0, S.geld - 10);
  player.position.set(0, FLOOR_Y, 5.4);
  viewYaw = Math.PI;
  viewPitch = 0;
  if (channel) channel = null;
  const m = mobEnsureState();
  mobCoreCalm(m, 40, 25);
  mobSyncState(m);
  toast('Die Meute hat dich zusammengeschlagen: 10 EUR Prügelstrafe, zurück zum Eingang. ' + mobCalmBarkText(), 'bad');
  playTone('bad');
  console.log('[mob] player ko penalty=10 checkpoint=entrance calm=40');
  saveState();
  updateHUD();
}
let mobPanelEl = null;
let mobPanelSig = '';
function ensureMobPanel() {
  if (mobPanelEl) return mobPanelEl;
  const el = document.createElement('section');
  el.id = 'mobPanel';
  el.setAttribute('aria-live', 'assertive');
  el.style.cssText = 'position:fixed;z-index:38;left:10px;bottom:calc(64px + env(safe-area-inset-bottom));width:min(300px,calc(100vw - 20px));background:rgba(46,18,12,0.92);border:1px solid rgba(255,140,90,0.55);border-top:5px solid #e4572e;color:#f3f0e6;padding:10px 12px;border-radius:10px;box-shadow:0 8px 28px rgba(0,0,0,0.45);';
  document.body.appendChild(el);
  mobPanelEl = el;
  return el;
}
function updateMobPanel() {
  const m = mobEnsureState();
  const level = mobLevelForMood(m.mood);
  const el = ensureMobPanel();
  if (level <= 0 && m.members.length === 0) { el.style.display = 'none'; mobPanelSig = ''; return; }
  const sig = [Math.round(m.mood), level, m.members.length, m.lastKind ?? -1, S.geld >= 15 ? 1 : 0].join('|');
  if (sig === mobPanelSig) return;
  mobPanelSig = sig;
  el.style.display = '';
  el.innerHTML = '';
  const title = document.createElement('h2');
  title.style.cssText = 'margin:0 0 6px;font-size:16px;line-height:1.15;color:#ffb59d;';
  title.textContent = level >= 4 ? 'DIE MEUTE KOMMT – MEUTE' : `Meute: ${mobLevelName(level)}`;
  el.appendChild(title);
  const wrap = document.createElement('div');
  wrap.style.cssText = 'height:8px;background:rgba(0,0,0,0.45);border-radius:99px;overflow:hidden;margin:3px 0 8px;';
  const bar = document.createElement('div');
  bar.style.cssText = `height:100%;background:${level >= 4 ? '#ff4632' : level >= 3 ? '#ff7a3c' : '#ffc94d'};width:${Math.max(0, Math.min(100, m.mood))}%;`;
  wrap.appendChild(bar);
  el.appendChild(wrap);
  const info = document.createElement('p');
  info.style.cssText = 'margin:0 0 6px;font-size:12px;color:#f6d9c8;';
  info.textContent = `Stimmung ${Math.round(m.mood)}/100 · ${m.members.length} Bewohner unterwegs · ${mobBarkFor(m.lastKind ?? -1, level)}`;
  el.appendChild(info);
  const hint = document.createElement('p');
  hint.style.cssText = 'margin:0 0 8px;font-size:12px;color:#d8bfae;';
  hint.textContent = 'Weg laufen, duschen/essen – oder entschuldigen.';
  el.appendChild(hint);
  const btn = document.createElement('button');
  btn.type = 'button';
  btn.textContent = S.geld >= 15 ? 'Entschuldigen (15 EUR)' : 'Entschuldigen (15 EUR fehlen)';
  btn.style.cssText = 'font:inherit;font-weight:700;padding:8px 10px;border-radius:8px;border:2px solid #10231a;background:#ffd166;color:#1d2b20;cursor:pointer;width:100%;';
  btn.addEventListener('click', () => { mobApologizeWeb(); });
  el.appendChild(btn);
}
function mobUpdateWeb(dt) {
  if (!(dt > 0)) return;
  const m = mobEnsureState();
  const roster = mobRoster();
  for (const key of Object.keys(m.atkCd)) m.atkCd[key] = Math.max(0, (Number(m.atkCd[key]) || 0) - dt);
  if (roster.length) {
    const elig = new Set(roster.filter((r) => r.eligible).map((r) => r.id));
    for (let i = m.members.length - 1; i >= 0; i--) {
      if (!elig.has(m.members[i])) m.members.splice(i, 1);
    }
  }
  const byId = new Map(roster.map((r) => [r.id, r]));
  let nearMember = false;
  for (const id of m.members) {
    const r = byId.get(id);
    if (r && Math.hypot(r.x - player.position.x, r.z - player.position.z) < 3) nearMember = true;
  }
  const farAway = Math.hypot(player.position.x - (m.lastX || 0), player.position.z - (m.lastZ || 0)) > 12 && !nearMember;
  mobCoreDecay(m, dt, farAway, nearMember);
  if (mobLevelForMood(m.mood) >= 1 && roster.length) mobCoreRecruit(m, roster, player.position.x, player.position.z);
  mobSyncState(m);
  mobShowerCalmT -= dt;
  if (m.mood > 0 && mobShowerCalmT <= 0 && !B.driving) {
    const dShower = Math.hypot(player.position.x - STATIONS.shower.x, player.position.z - STATIONS.shower.z);
    const dKitchen = Math.hypot(player.position.x - STATIONS.kitchen.x, player.position.z - STATIONS.kitchen.z);
    if (dShower <= 2.2 || dKitchen <= 2.2) {
      const shower = dShower <= 2.2;
      mobCalmWeb(shower ? 6 : 4, 3, shower ? 'DUSCHE' : 'ESSEN');
      mobShowerCalmT = 2;
      if (shower) toast(mobCalmBarkText() + ' Dusche beruhigt die Meute.', 'ok');
    }
  }
  if (mobPendBanner) {
    toast(`${mobPendBanner.title} – ${mobPendBanner.l2}`, 'bad');
    if (mobPendBanner.l3) toast(mobPendBanner.l3, 'bad');
    console.log(`[mob] banner level=${mobLevelForMood(S.mobMood || 0)} title=${mobPendBanner.title}`);
    playTone('bad');
    mobPendBanner = null;
  }
  const level = mobLevelForMood(m.mood);
  for (const r of roster) r.obj.userData.mobMember = m.members.includes(r.id);
  try { if (roulette.scuffle) { /* Abwehr läuft: Meute wartet, kein Doppel-Schaden */ } } catch { /* Roulette folgt */ }
  const scuffleRunning = (() => { try { return !!roulette.scuffle; } catch { return false; } })();
  if (level >= 1 && !B.driving && !scuffleRunning && !currentInteriorId) {
    m.members.forEach((id, rank) => {
      const r = byId.get(id);
      if (!r || !r.eligible) return;
      const obj = r.obj;
      if (combatLive.bout.active && combatLive.bout.obj === obj) return; // INTEGRATION: Bout-Gegner gehoert der Ring-KI, nicht der Meute
      const ring = mobCoreRing(level, rank, m.members.length, player.position.x, player.position.z);
      const dx = ring.x - obj.position.x;
      const dz = ring.z - obj.position.z;
      const d = Math.hypot(dx, dz);
      const speed = 2.3 + 0.35 * level;
      if (d > 0.25) {
        const step = Math.min(speed * dt, d);
        obj.position.x = Math.max(-13.2, Math.min(13.2, obj.position.x + (dx / d) * step));
        obj.position.z = Math.max(-7.2, Math.min(7.2, obj.position.z + (dz / d) * step));
        obj.rotation.y = Math.atan2(dx, dz);
      }
      if (level >= 3) {
        const pd = Math.hypot(player.position.x - obj.position.x, player.position.z - obj.position.z);
        const cd = Number(m.atkCd[String(id)]) || 0;
        if (pd <= 1.35 && cd <= 0 && !(playerHurtT > 0)) {
          const grudge = Number(m.grudge[String(id)]) || 0;
          const dmg = mobCoreDamage(level, grudge);
          m.atkCd[String(id)] = mobCoreAttackCd(level, grudge);
          playerHp -= dmg;
          playerHurtT = 0.45;
          const kx = player.position.x - obj.position.x;
          const kz = player.position.z - obj.position.z;
          const kd = Math.hypot(kx, kz) || 1;
          player.position.x = Math.max(-13.2, Math.min(13.2, player.position.x + (kx / kd) * 0.28));
          player.position.z = Math.max(-7.2, Math.min(7.2, player.position.z + (kz / kd) * 0.28));
          console.log(`[mob] member hit mob=${id} dmg=${dmg} player_hp=${Math.max(0, Math.round(playerHp))} level=${level} mood=${Math.round(m.mood)} bark=${mobBarkFor(MOB_KIND_DISTURBANCE, level)}`);
          if (playerHp <= 0) mobPlayerKoWeb();
          else if (mobBarkCd <= 0) { toast(mobBarkFor(MOB_KIND_DISTURBANCE, level), 'bad'); mobBarkCd = 4; }
          updateHUD();
        }
      }
    });
  }
  if (mobBarkCd > 0) mobBarkCd -= dt;
  mobSyncState(m);
  updateMobPanel();
}

// ---- Kot-Notstand (Web): WC verstopft, Kot im Flur ------------------
// Eigene Haufen-Liste in S (reine Daten {x,z,age}, kein Mesh im Save).
// Meshes haelt kotMeshes getrennt; syncKotMeshes gleicht sie ab.
const KOT_SPOTS = [
  [9.7, -0.5], [11, -0.5], [10.5, 1.8], [8.5, 0.8],
  [0, 2.5], [0, -1], [-4, 3], [4, 4], [0, 6], [12.5, -2.5]
];
const kotMeshes = [];
function kotPileCount() { return (S.kotPiles || []).length; }
function syncKotMeshes() {
  const piles = S.kotPiles || [];
  while (kotMeshes.length > piles.length) {
    const m = kotMeshes.pop();
    try { scene.remove(m); } catch { /* schon weg */ }
    try {
      m.traverse((o) => {
        if (o.geometry) o.geometry.dispose();
        if (o.material) o.material.dispose();
      });
    } catch { /* schon weg */ }
  }
  for (let i = 0; i < piles.length; i++) {
    if (!kotMeshes[i]) {
      const g = new THREE.Group();
      const flat = new THREE.Mesh(new THREE.CircleGeometry(0.36, 14), new THREE.MeshBasicMaterial({ color: 0x4a2f14 }));
      flat.rotation.x = -Math.PI / 2;
      flat.position.y = 0.015;
      g.add(flat);
      const ball = new THREE.Mesh(new THREE.SphereGeometry(0.26, 12, 10), new THREE.MeshLambertMaterial({ color: 0x6b4423 }));
      ball.scale.set(1, 0.5, 1);
      ball.position.y = 0.10;
      ball.castShadow = true;
      g.add(ball);
      kotMeshes.push(g);
      scene.add(g);
    }
    kotMeshes[i].position.set(piles[i].x, FLOOR_Y, piles[i].z);
    kotMeshes[i].visible = true;
  }
}
function kotSpawnPile() {
  if (!Array.isArray(S.kotPiles)) S.kotPiles = [];
  if (S.kotPiles.length >= 6) return false;
  const spot = KOT_SPOTS[Math.floor(Math.random() * KOT_SPOTS.length)];
  const x = Math.max(-13.5, Math.min(13.5, spot[0] + (Math.random() - 0.5) * 1.4));
  const z = Math.max(-8, Math.min(8, spot[1] + (Math.random() - 0.5) * 1.4));
  S.kotPiles.push({ x, z, age: 0 });
  S.hygiene = Math.max(0, (S.hygiene || 0) - 1);
  // Chunk 3 (P1-7): ein Zaehler wie PS2 - Sauberkeit -1 + Ruf -1 (ab 4. Haufen Ruf -3),
  // Zufriedenheit wird nicht mehr doppelt bestraft.
  S.ruf = Math.max(0, Math.min(100, (S.ruf || 0) - (S.kotPiles.length >= 4 ? 3 : 1)));
  boostNeeds({ sauberkeit: -1 });
  syncKotMeshes();
  console.log('[kot] kot_spawn count=' + S.kotPiles.length + ' x=' + x.toFixed(1) + ' z=' + z.toFixed(1) + ' hygiene=' + S.hygiene + ' zufrieden=' + S.zufrieden);
  return true;
}
function kotTrigger() {
  S.kotActive = true;
  S.kotEmergencyT = 0;
  S.kotComplaintDone = false;
  toast('TOILETTE VERSTOPFT! KOT IM FLUR - Hygiene sinkt. Wische die Haufen mit E weg (1 EUR Trinkgeld).', 'bad');
  playTone('bad');
  console.log('[kot] trigger verstopft');
  kotSpawnPile();
  S.kotSpawnT = 7 + Math.random() * 2;
  saveState();
  updateHUD();
}
function kotEndEvent() {
  S.kotActive = false;
  S.kotPiles = [];
  S.kotEmergencyT = 0;
  S.kotSpawnT = 0;
  S.kotComplaintDone = false;
  S.kotNextIn = 70 + Math.random() * 40;
  syncKotMeshes();
  toast('WC WIEDER FREI! Alles weggewischt, nur der Gestank bleibt.', 'ok');
  playTone('ok');
  console.log('[kot] end cleaned next_in=' + Math.round(S.kotNextIn));
  saveState();
  updateHUD();
}
function kotNearIndex() {
  let best = -1;
  let bd = 1.5;
  const piles = S.kotPiles || [];
  for (let i = 0; i < piles.length; i++) {
    const d = Math.hypot(player.position.x - piles[i].x, player.position.z - piles[i].z);
    if (d < bd) { bd = d; best = i; }
  }
  return best;
}
function tryKotClean() {
  const idx = kotNearIndex();
  if (idx < 0) return false;
  S.kotPiles.splice(idx, 1);
  syncKotMeshes();
  S.hygiene = Math.min(S.maxHygiene || 10, (S.hygiene || 0) + 1);
  S.geld += 1;
  boostNeeds({ sauberkeit: 1 });
  clampState();
  console.log('[kot] cleaned remaining=' + S.kotPiles.length + ' geld=' + S.geld + ' hygiene=' + S.hygiene);
  if (S.kotPiles.length === 0 && S.kotActive) {
    toast('WEGGEWISCHT! +1 EUR Trinkgeld.', 'ok');
    playTone('coin');
    kotEndEvent();
    return true;
  }
  toast('WEGGEWISCHT! +1 EUR Trinkgeld. Noch ' + S.kotPiles.length + ' KOT im Flur.', 'ok');
  playTone('coin');
  saveState();
  updateHUD();
  return true;
}
function updateKot(dt) {
  if (!(dt > 0)) return;
  if (!Array.isArray(S.kotPiles)) S.kotPiles = [];
  if (!S.kotActive) {
    S.kotNextIn = (Number(S.kotNextIn) || 0) - dt;
    if (S.kotNextIn <= 0) {
      if (taxDialogOpen || eventState.def) { S.kotNextIn = 5; return; }
      kotTrigger();
    }
    return;
  }
  S.kotEmergencyT = (Number(S.kotEmergencyT) || 0) + dt;
  let dried = false;
  for (let i = S.kotPiles.length - 1; i >= 0; i--) {
    S.kotPiles[i].age = (Number(S.kotPiles[i].age) || 0) + dt;
    if (S.kotPiles[i].age > 180) { S.kotPiles.splice(i, 1); dried = true; }
  }
  if (dried) syncKotMeshes();
  if (S.kotPiles.length === 0) { kotEndEvent(); return; }
  S.kotSpawnT = (Number(S.kotSpawnT) || 0) - dt;
  if (S.kotSpawnT <= 0) {
    if (S.kotPiles.length < 6) {
      kotSpawnPile();
      S.kotSpawnT = 7 + Math.random() * 2;
      saveState();
    } else {
      S.kotSpawnT = 2;
    }
  }
  if (S.kotEmergencyT >= 45 && !S.kotComplaintDone) {
    S.kotComplaintDone = true;
    toast('DIE HALLE STINKT! Keiner wischt weg - Beschwerde im Steuer-Panel.', 'bad');
    playTone('bad');
    console.log('[kot] stink complaint emergency=' + Math.round(S.kotEmergencyT) + ' count=' + S.kotPiles.length);
    const first = allTaxEntries()[0];
    if (first && first.entry) addComplaintFor(first.entry);
    saveState();
    updateHUD();
  }
}

// === BEDARSON-LOGIK BEGIN (rein: kein THREE/DOM; Node-Test liest diesen Block) ===
// Betten anzuenden / Brandstifter (Web-Spiegel der PS2-Regeln in gta_bed_arson.h):
// 8 Betten, Halte-Anzuenden, Kettenbrand (Deckel 4), Loeschen, Reparatur 20 EUR,
// XP/Level 1-5 mit Perks, Sidequest 3 Stufen, Inspektor-Event. Geld/Ruf/3D macht
// der Adapter darunter. Zustand liegt nur in S (JSON-sicher, speicherbar).
const BED_GEOM = [[-11.5, -5.8], [-9, -5.8], [-6.5, -5.8], [-4, -5.8], [-11.5, -2.6], [-9, -2.6], [-6.5, -2.6], [-4, -2.6]];
const BED_LV_XP = [0, 20, 70, 150, 260];
const BED_PERK_NAMES = ['Kleinzündler', 'Schnellzünder', 'Versicherungs-Hai', 'Glutwächter', 'Feuerteufel'];
const BED_QUEST_REWARD = [25, 60, 150];
const BED_REPAIR_COST = 20;
const BED_EVENT_PAY = 35;
const BED_EVENT_FINE = 70;
const BED_MAX_BURNING = 4;
let bedEvents = [];
let bedInsCash = 0; // Chunk 3: haengende Versicherungs-Summe (transient, nie in S)
let bedInsT = 0;    // Chunk 3: Ruhe-Fenster bis zur Auszahlung (60 s)
const BED_INS_WAIT_SEK = 60;
let bedIgniteIdx = -1;
let bedIgniteProg = 0;
function bedLevelForXp(xp) {
  let lv = 1;
  for (let i = 0; i < 5; i++) if (xp >= BED_LV_XP[i]) lv = i + 1;
  return lv;
}
function bedIgniteSeconds(lv) { return lv >= 2 ? 0.5 : 0.8; }
function bedSpreadSeconds(lv) { return lv >= 2 ? 9 : 14; }
function bedBurnSeconds(lv) { return lv >= 4 ? 33 : 25; }
function bedXpIgnite(lv) { return lv >= 5 ? 20 : lv >= 2 ? 12 : 10; }
function bedXpBurnout(lv) { return lv >= 5 ? 40 : lv >= 4 ? 25 : 15; }
function bedInsurance(lv) { return lv >= 5 ? 60 : lv >= 3 ? 30 : 0; }
function bedInspectorFine(burnt) { // Chunk 3: 70 + 20 je Ausbrand, Deckel 150
  return Math.min(150, BED_EVENT_FINE + 20 * Math.max(0, Math.floor(Number(burnt) || 0)));
}
function bedPerkName(lv) { return BED_PERK_NAMES[Math.max(0, Math.min(4, (lv | 0) - 1))]; }
function bedBurningCount() { return (S.bedSt || []).filter((v) => v === 1).length; }
function bedBurntCount() { return (S.bedSt || []).filter((v) => v === 2).length; }
function bedNearestBed(x, z, maxD) {
  let best = -1, bestD = maxD * maxD;
  for (let i = 0; i < 8; i++) {
    const dx = x - BED_GEOM[i][0], dz = z - BED_GEOM[i][1];
    const d = dx * dx + dz * dz;
    if (d < bestD) { bestD = d; best = i; }
  }
  return best;
}
function normalizeBedArsonState() {
  if (!Array.isArray(S.bedSt) || S.bedSt.length !== 8) S.bedSt = [0, 0, 0, 0, 0, 0, 0, 0];
  if (!Array.isArray(S.bedTm) || S.bedTm.length !== 8) S.bedTm = [0, 0, 0, 0, 0, 0, 0, 0];
  for (let i = 0; i < 8; i++) {
    let st = Math.floor(Number(S.bedSt[i]) || 0);
    if (st < 0 || st > 2) st = 0;
    let tm = Number(S.bedTm[i]) || 0;
    if (!Number.isFinite(tm)) tm = 0;
    if (st === 1) {
      if (tm <= 0) { st = 2; tm = 0; }
      else if (tm > 40) tm = 40;
    } else tm = 0;
    S.bedSt[i] = st;
    S.bedTm[i] = tm;
  }
  S.bedXp = Math.max(0, Math.floor(Number(S.bedXp) || 0));
  S.bedIgnTotal = Math.max(0, Math.floor(Number(S.bedIgnTotal) || 0));
  S.bedBurnTotal = Math.max(0, Math.floor(Number(S.bedBurnTotal) || 0));
  S.bedQuestIgn = Math.max(0, Math.floor(Number(S.bedQuestIgn) || 0));
  S.bedQuestBurnt = Math.max(0, Math.floor(Number(S.bedQuestBurnt) || 0));
  S.bedQuest = Math.max(0, Math.min(3, Math.floor(Number(S.bedQuest) || 0)));
  S.bedQuestFlags = Math.floor(Number(S.bedQuestFlags) || 0) & 1;
  S.bedEvent = Math.max(0, Math.min(2, Math.floor(Number(S.bedEvent) || 0)));
  S.bedEventT = Math.max(0, Math.min(90, Number(S.bedEventT) || 0));
  if (S.bedEvent === 0) S.bedEventT = 0;
  S.bedSpreadT = Math.max(0, Math.min(30, Number(S.bedSpreadT) || 0));
  const rng = Math.floor(Number(S.bedRng) || 0);
  S.bedRng = rng > 0 ? rng : 12345;
}
function bedRoll() {
  S.bedRng = ((Math.floor(Number(S.bedRng) || 0) * 1664525) + 1013904223) >>> 0;
  return (S.bedRng >>> 16) % 100;
}
function bedPushEv(code, idx, aux) {
  if (bedEvents.length < 16) bedEvents.push({ code, idx, aux });
}
function bedGainXp(amt) {
  const before = bedLevelForXp(S.bedXp || 0);
  S.bedXp = Math.max(0, (S.bedXp || 0) + amt);
  const now = bedLevelForXp(S.bedXp);
  if (now > before) bedPushEv(6, -1, now);
}
function bedQuestCheck() {
  if (S.bedQuest === 0 && S.bedQuestIgn >= 1) { S.bedQuest = 1; bedPushEv(7, -1, 1); }
  if (S.bedQuest === 1 && S.bedBurnTotal >= 3) { S.bedQuest = 2; bedPushEv(7, -1, 2); }
  if (S.bedQuest === 2 && (S.bedQuestFlags & 1) && bedBurningCount() === 0 && S.bedBurnTotal >= 3) {
    S.bedQuest = 3; bedPushEv(7, -1, 3);
  }
}
function bedIgniteNow(idx, spread) {
  if (idx < 0 || idx > 7 || S.bedSt[idx] !== 0) return false;
  if (bedBurningCount() >= BED_MAX_BURNING) return false;
  const lv = bedLevelForXp(S.bedXp || 0);
  S.bedSt[idx] = 1;
  S.bedTm[idx] = bedBurnSeconds(lv);
  if (bedInsCash > 0) { // Chunk 3: Neubrand verfaellt die haengende Zahlung
    bedPushEv(12, idx, bedInsCash);
    bedInsCash = 0;
    bedInsT = 0;
  }
  S.bedIgnTotal = (S.bedIgnTotal || 0) + 1;
  S.bedQuestIgn = (S.bedQuestIgn || 0) + 1;
  bedPushEv(spread ? 2 : 1, idx, 0);
  bedGainXp(bedXpIgnite(lv));
  if (bedBurningCount() >= 2 && !(S.bedQuestFlags & 1)) {
    S.bedQuestFlags = (S.bedQuestFlags || 0) | 1;
    bedPushEv(10, idx, bedBurningCount());
  }
  bedQuestCheck();
  return true;
}
function bedHoldReset() { bedIgniteIdx = -1; bedIgniteProg = 0; }
function bedHoldTick(idx, dt) {
  if (!(dt > 0)) return false;
  if (idx < 0 || idx > 7 || S.bedSt[idx] !== 0) { bedHoldReset(); return false; }
  if (bedBurningCount() >= BED_MAX_BURNING) { bedHoldReset(); return false; }
  if (bedIgniteIdx !== idx) { bedIgniteIdx = idx; bedIgniteProg = 0; }
  bedIgniteProg += dt;
  if (bedIgniteProg < bedIgniteSeconds(bedLevelForXp(S.bedXp || 0))) return false;
  const ok = bedIgniteNow(idx, false);
  bedHoldReset();
  return ok;
}
function bedHoldProgress() {
  if (bedIgniteIdx < 0) return 0;
  const need = bedIgniteSeconds(bedLevelForXp(S.bedXp || 0));
  return need > 0 ? Math.max(0, Math.min(1, bedIgniteProg / need)) : 1;
}
function bedExtinguish(idx) {
  if (idx < 0 || idx > 7 || S.bedSt[idx] !== 1) return false;
  S.bedSt[idx] = 2;
  S.bedTm[idx] = 0;
  if (bedIgniteIdx === idx) bedHoldReset();
  bedPushEv(4, idx, 0);
  bedQuestCheck();
  return true;
}
function bedRepair(idx) {
  if (idx < 0 || idx > 7 || S.bedSt[idx] !== 2) return false;
  S.bedSt[idx] = 0;
  S.bedTm[idx] = 0;
  bedPushEv(5, idx, 0);
  return true;
}
function bedTryEventPay() {
  if (S.bedEvent !== 1) return false;
  S.bedEvent = 2;
  S.bedEventT = 60;
  return true;
}
function bedBurnOut(idx) {
  const lv = bedLevelForXp(S.bedXp || 0);
  const pay = bedInsurance(lv); // Chunk 3: erst haengen, nach 60 s Ruhe zahlen
  S.bedSt[idx] = 2;
  S.bedTm[idx] = 0;
  S.bedBurnTotal = (S.bedBurnTotal || 0) + 1;
  S.bedQuestBurnt = (S.bedQuestBurnt || 0) + 1;
  if (pay > 0) { bedInsCash += pay; bedInsT = BED_INS_WAIT_SEK; }
  bedPushEv(3, idx, pay);
  bedGainXp(bedXpBurnout(lv));
  if (S.bedEvent === 0 && bedRoll() < 45) {
    S.bedEvent = 1;
    S.bedEventT = 45;
    bedPushEv(8, -1, 0);
  }
  bedQuestCheck();
}
function bedTick(dt) {
  if (!(dt > 0)) return;
  for (let i = 0; i < 8; i++) {
    if (S.bedSt[i] !== 1) continue;
    S.bedTm[i] -= dt;
    if (S.bedTm[i] <= 0) bedBurnOut(i);
  }
  if (bedInsCash > 0) { // Chunk 3: 60 s ohne Neubrand -> Auszahlung
    bedInsT -= dt;
    if (bedInsT <= 0) {
      bedPushEv(11, -1, bedInsCash);
      bedInsCash = 0;
      bedInsT = 0;
    }
  }
  if (bedBurningCount() > 0) {
    S.bedSpreadT = (S.bedSpreadT || 0) + dt;
    const step = bedSpreadSeconds(bedLevelForXp(S.bedXp || 0));
    while (S.bedSpreadT >= step) {
      S.bedSpreadT -= step;
      let done = false;
      for (let i = 0; i < 8 && !done; i++) {
        if (S.bedSt[i] !== 1) continue;
        let best = -1, bestD = 2.6 * 2.6;
        for (let j = 0; j < 8; j++) {
          if (S.bedSt[j] !== 0) continue;
          const dx = BED_GEOM[j][0] - BED_GEOM[i][0];
          const dz = BED_GEOM[j][1] - BED_GEOM[i][1];
          const d = dx * dx + dz * dz;
          if (d < bestD) { bestD = d; best = j; }
        }
        if (best >= 0 && bedIgniteNow(best, true)) done = true;
      }
      if (bedBurningCount() >= BED_MAX_BURNING) { S.bedSpreadT = 0; break; }
    }
  } else {
    S.bedSpreadT = 0;
  }
  if (S.bedEvent === 1) {
    S.bedEventT -= dt;
    if (S.bedEventT <= 0) {
      S.bedEvent = 2;
      S.bedEventT = 60;
      bedPushEv(9, -1, 0);
    }
  } else if (S.bedEvent === 2) {
    S.bedEventT -= dt;
    if (S.bedEventT <= 0) { S.bedEvent = 0; S.bedEventT = 0; }
  }
}
// === BEDARSON-LOGIK END ===

// === SUBSTANCE-LOGIK BEGIN (rein: kein THREE/DOM; Node-Test liest diesen Block) ===
// Alkohol und Kippen (Web-Spiegel der PS2-Regeln in gta_substance.h):
// Pegel 0..100, Abbau 2,5/s, Stufen 0..4, Blackout ab Stufe 4 (5 s),
// Kotz-Chance je Minute, Kater/Uebelkeit, Kettenrauchen mit Husten und
// gelben Fingern, Eigenbrand-Chance am Bett, Sucht-Folgen 10x/Tag.
// Zustand nur in S (JSON-sicher); Kanal-/Fenster-Zeit laeuft transient
// in subLive (wie Ps2-Laufzeitfelder, nicht gespeichert).
const SUB_PEG_MAX = 100, SUB_DECAY = 2.5, SUB_BIER_PEG = 18, SUB_WODKA_PEG = 45;
const SUB_STOCK_MAX = 40, SUB_PACK_SIZE = 20, SUB_SMOKE_SEK = 20, SUB_CHAIN_SEK = 120;
const SUB_HANGOVER_SEK = 120, SUB_NAUSEA_SEK = 10, SUB_BLACKOUT_SEK = 5;
const SUB_STAGE_NAMES = ['Nüchtern', 'Angeheitert', 'Betrunken', 'Sternvolls', 'Filmriss'];
let subLive = null;
function subClampState() {
  const peg = Number(S.alkPeg);
  S.alkPeg = Number.isFinite(peg) ? Math.max(0, Math.min(SUB_PEG_MAX, peg)) : 0;
  const smoke = Number(S.smokeT);
  S.smokeT = Number.isFinite(smoke) ? Math.max(0, Math.min(SUB_SMOKE_SEK, smoke)) : 0;
  const hang = Number(S.hangoverT);
  S.hangoverT = Number.isFinite(hang) ? Math.max(0, Math.min(SUB_HANGOVER_SEK, hang)) : 0;
  S.alkToday = Math.max(0, Math.floor(Number(S.alkToday) || 0));
  S.zigToday = Math.max(0, Math.floor(Number(S.zigToday) || 0));
  S.zigStock = Math.max(0, Math.min(SUB_STOCK_MAX, Math.floor(Number(S.zigStock) || 0)));
  S.smokeChain = Math.max(0, Math.min(99, Math.floor(Number(S.smokeChain) || 0)));
}
function subResetLive(seed) {
  subLive = {
    rng: (Math.floor(Number(seed) || 0) >>> 0) || 12345,
    chainT: (S.smokeChain || 0) > 0 ? SUB_CHAIN_SEK : 0,
    coughAcc: 0, vomitAcc: 0, blackoutAcc: 0, fatigueT: 0,
    maxStage: subStageForPeg(S.alkPeg || 0), lastStage: subStageForPeg(S.alkPeg || 0),
    blackoutDone: false, nauseaT: 0
  };
  return subLive;
}
function subEnsureLive() { if (!subLive) subResetLive(12345); return subLive; }
function subStageForPeg(peg) {
  const p = Number(peg) || 0;
  if (p <= 0) return 0;
  if (p <= 30) return 1;
  if (p <= 65) return 2;
  if (p <= 89) return 3;
  return 4;
}
function subStageName(stage) { return SUB_STAGE_NAMES[Math.max(0, Math.min(4, Math.floor(stage || 0)))]; }
function subSwayFactor(stage) {
  if (stage === 1) return 0.3;
  if (stage === 2) return 0.8;
  if (stage >= 3) return 1.4;
  return 0;
}
function subAimConeFactor(stage) { return stage >= 2 ? 0.8 : 1; }
function subStageChannelFactor(stage) {
  if (stage === 1) return 0.95;
  if (stage === 2) return 0.85;
  if (stage >= 3) return 0.7;
  return 1;
}
function subNauseaLeft() { return (subLive && subLive.nauseaT) || 0; }
function subChannelFactor() {
  let f = subStageChannelFactor(subStageForPeg(S.alkPeg || 0));
  if ((S.hangoverT || 0) > 0) f *= 0.8;
  if (subNauseaLeft() > 0) f *= 0.8;
  return f;
}
function subMeleeFactor() {
  const st = subStageForPeg(S.alkPeg || 0);
  let alc = 1;
  if (st === 1) alc = 1.10;
  else if (st === 2) alc = 1.15;
  else if (st === 3) alc = 1.10;
  const smoke = (S.smokeT || 0) > 0 ? 1.10 : 1;
  return Math.max(alc, smoke);
}
function subWhiffChance(stage) { return stage === 3 ? 0.20 : 0; }
function subRollPct() {
  const live = subEnsureLive();
  live.rng = (Math.imul(live.rng, 1664525) + 1013904223) >>> 0;
  return (live.rng >>> 16) % 100;
}
function subDrink(kind) {
  subClampState();
  const add = kind === 2 ? SUB_WODKA_PEG : SUB_BIER_PEG;
  S.alkPeg = Math.max(0, Math.min(SUB_PEG_MAX, (S.alkPeg || 0) + add));
  S.alkToday = (S.alkToday || 0) + 1;
  const live = subEnsureLive();
  const st = subStageForPeg(S.alkPeg);
  if (st > live.maxStage) live.maxStage = st;
  return S.alkToday === 10 ? 1 : 0;
}
function subSmoke() {
  if ((S.zigStock || 0) <= 0) return -1;
  const live = subEnsureLive();
  S.zigStock -= 1;
  S.zigToday = (S.zigToday || 0) + 1;
  S.smokeT = SUB_SMOKE_SEK;
  S.smokeChain = (S.smokeChain || 0) + 1;
  live.chainT = SUB_CHAIN_SEK;
  live.coughAcc = 0;
  if (S.smokeChain >= 8) live.fatigueT = SUB_CHAIN_SEK;
  return S.zigToday === 10 ? 1 : 0;
}
function subAddStock(n) {
  if (!(n > 0)) return 0;
  const before = S.zigStock || 0;
  S.zigStock = Math.max(0, Math.min(SUB_STOCK_MAX, before + Math.floor(n)));
  return S.zigStock - before;
}
function subApplyVomit() {
  const live = subEnsureLive();
  S.alkPeg = Math.max(0, Math.min(SUB_PEG_MAX, (S.alkPeg || 0) - 8));
  live.nauseaT = SUB_NAUSEA_SEK;
}
function subBlackoutWake() {
  const live = subEnsureLive();
  S.alkPeg = 0;
  S.hangoverT = SUB_HANGOVER_SEK;
  S.smokeT = 0;
  live.nauseaT = 0;
  live.blackoutAcc = 0;
  live.blackoutDone = false;
  live.maxStage = 0;
  live.vomitAcc = 0;
}
function subEigenbrandPct() {
  if (!((S.smokeT || 0) > 0)) return 0;
  return subStageForPeg(S.alkPeg || 0) >= 2 ? 50 : 25;
}
function subNewDay() { S.alkToday = 0; S.zigToday = 0; }
function withdrawalFactorWeb() {
  if (!withdrawalActive()) return 1;
  if ((S.stressStatus || 0) === 1 && (S.smokeT || 0) > 0) return 0.85;
  return 0.7;
}
function subSpeedFactorWeb() {
  let f = 1;
  if ((S.smokeT || 0) > 0) f *= 0.9;
  if ((S.hangoverT || 0) > 0) f *= 0.82; // Web-Skalierung des Ps2-Kater-Deckels 4,4 m/s
  return f;
}
function subTick(dt) {
  const live = subEnsureLive();
  const fl = { stage: subStageForPeg(S.alkPeg || 0), stageChanged: 0, hangoverStarted: 0, blackoutReady: 0, vomitReady: 0, coughReady: 0 };
  if (!(dt > 0)) return fl;
  if ((S.smokeT || 0) > 0) S.smokeT = Math.max(0, S.smokeT - dt);
  if ((S.hangoverT || 0) > 0) S.hangoverT = Math.max(0, S.hangoverT - dt);
  if (live.nauseaT > 0) live.nauseaT = Math.max(0, live.nauseaT - dt);
  if (live.fatigueT > 0) live.fatigueT = Math.max(0, live.fatigueT - dt);
  if (live.chainT > 0) {
    live.chainT -= dt;
    if (live.chainT <= 0) { live.chainT = 0; S.smokeChain = 0; live.coughAcc = 0; }
  }
  if ((S.alkPeg || 0) > 0) {
    S.alkPeg = Math.max(0, S.alkPeg - SUB_DECAY * dt);
    if (S.alkPeg === 0) {
      if (live.maxStage >= 2) { S.hangoverT = SUB_HANGOVER_SEK; fl.hangoverStarted = 1; }
      live.maxStage = 0;
    }
  }
  const stage = subStageForPeg(S.alkPeg || 0);
  fl.stage = stage;
  if (stage > live.maxStage && (S.alkPeg || 0) > 0) live.maxStage = stage;
  if (stage !== live.lastStage) fl.stageChanged = 1;
  live.lastStage = stage;
  if (stage >= 4) {
    if (!live.blackoutDone) {
      live.blackoutAcc += dt;
      if (live.blackoutAcc >= SUB_BLACKOUT_SEK) { fl.blackoutReady = 1; live.blackoutDone = true; }
    }
  } else { live.blackoutAcc = 0; live.blackoutDone = false; }
  if (stage >= 3) {
    live.vomitAcc += dt;
    if (live.vomitAcc >= 60) {
      live.vomitAcc = 0;
      if (subRollPct() < (stage >= 4 ? 60 : 30)) fl.vomitReady = 1;
    }
  } else live.vomitAcc = 0;
  if ((S.smokeChain || 0) >= 4 && live.chainT > 0) {
    live.coughAcc += dt;
    if (live.coughAcc >= 25) { live.coughAcc = 0; fl.coughReady = 1; }
  } else live.coughAcc = 0;
  return fl;
}
// === SUBSTANCE-LOGIK END ===

// === RAZOR-LOGIK BEGIN (rein: kein THREE/DOM; Node-Test liest diesen Block) ===
// Chunk 2, Teil 2A ohne Geister; gespiegelt in ps2/gta_razor.h.
// Schnitte zaehlen (gesamt + Session 120 s), Blutung stapelt bis 3,
// Tremor waechst mit der Session und klingt in Ruhe ab, Narben
// entstehen beim Fallen aus dem Fenster. 8-HP-Deckel: Ritzen allein
// nie unter 8 HP. Der Adapter unten macht Kanal (0,9 s), HP-Abzug,
// Toasts, Zeugen in 4 m, Dusche und Save; Andockpunkte fuer Geister:
// Schnitte + Session-Fenster.
const RAZOR_KANAL_SEK = 0.9;
const RAZOR_SCHNITT_DMG = 6;
const RAZOR_BLUT_SEK = 8;
const RAZOR_BLUT_DPS = 1.5;
const RAZOR_BLUT_MAX = 3;
const RAZOR_HP_MINDEST = 8;
const RAZOR_CD_SEK = 1.2;
const RAZOR_SESSION_SEK = 120;
const RAZOR_TREMOR_ABBAU = 0.01;
const RAZOR_RING = 24;
const razorLive = {
  rng: 12345, now: 0, cdT: 0,
  cutAt: Array.from({ length: RAZOR_RING }, () => -1e9),
  cutScarred: Array.from({ length: RAZOR_RING }, () => 0),
  cutN: 0, cutHead: 0, tremorNoted: 0, doctorNoted: 0,
};
function razorClamp01(v) { return Math.max(0, Math.min(1, Number(v) || 0)); }
function razorSessionNow() {
  let n = 0;
  for (let i = 0; i < RAZOR_RING; i++) {
    const ts = razorLive.cutAt[i];
    if (ts > -1e8 && razorLive.now - ts <= RAZOR_SESSION_SEK) n++;
  }
  return n;
}
function razorRollPct() {
  razorLive.rng = ((razorLive.rng * 1664525 + 1013904223) >>> 0);
  return (razorLive.rng >>> 16) % 100;
}
function razorClampState() {
  S.razorCuts = Math.max(0, Math.min(999999, Math.floor(Number(S.razorCuts) || 0)));
  S.razorScar = Math.max(0, Math.min(999999, Math.floor(Number(S.razorScar) || 0)));
  S.razorBleedT = Math.max(0, Math.min(RAZOR_BLUT_SEK, Number(S.razorBleedT) || 0));
  S.razorBleedStacks = Math.max(0, Math.min(RAZOR_BLUT_MAX, Math.floor(Number(S.razorBleedStacks) || 0)));
  if (S.razorBleedT <= 0) S.razorBleedStacks = 0;
  S.razorTremor = razorClamp01(S.razorTremor);
  S.razorSession = Math.max(0, Math.min(RAZOR_RING, Math.floor(Number(S.razorSession) || 0)));
  S.razorBlood = S.razorBlood === 1 ? 1 : 0;
  razorLive.cdT = Math.max(0, Math.min(RAZOR_CD_SEK, Number(razorLive.cdT) || 0));
  if (!(razorLive.now > 0)) razorLive.now = 0;
  razorLive.cutN = Math.max(0, Math.min(RAZOR_RING, Math.floor(Number(razorLive.cutN) || 0)));
  if (!(razorLive.cutHead >= 0 && razorLive.cutHead < RAZOR_RING)) razorLive.cutHead = 0;
  for (let i = 0; i < RAZOR_RING; i++) {
    if (razorLive.cutAt[i] > razorLive.now + RAZOR_SESSION_SEK) razorLive.cutAt[i] = razorLive.now;
    if (razorLive.cutScarred[i] !== 0 && razorLive.cutScarred[i] !== 1) razorLive.cutScarred[i] = 0;
  }
  if (razorLive.tremorNoted !== 0 && razorLive.tremorNoted !== 1) razorLive.tremorNoted = 0;
  if (razorLive.doctorNoted !== 0 && razorLive.doctorNoted !== 1) razorLive.doctorNoted = 0;
  if (!razorLive.rng) razorLive.rng = 0x2545F491;
}
function razorCut(hp) {
  const fl = { dmg: 0, session: razorSessionNow(), bleedDps: 0, cdBlocked: 0, tremorWarn: 0, doctorNote: 0 };
  if (razorLive.cdT > 0) { fl.cdBlocked = 1; return fl; }
  const room = Math.max(0, (Number(hp) || 0) - RAZOR_HP_MINDEST);
  fl.dmg = Math.min(RAZOR_SCHNITT_DMG, room);
  S.razorCuts = (S.razorCuts || 0) + 1;
  razorLive.cutAt[razorLive.cutHead] = razorLive.now;
  razorLive.cutScarred[razorLive.cutHead] = 0;
  razorLive.cutHead = (razorLive.cutHead + 1) % RAZOR_RING;
  if (razorLive.cutN < RAZOR_RING) razorLive.cutN++;
  S.razorBleedStacks = Math.min(RAZOR_BLUT_MAX, (S.razorBleedStacks || 0) + 1);
  S.razorBleedT = RAZOR_BLUT_SEK;
  razorLive.cdT = RAZOR_CD_SEK;
  fl.session = razorSessionNow();
  S.razorSession = fl.session;
  S.razorTremor = Math.min(1, fl.session * 0.25);
  if (S.razorTremor > 0.5 && !razorLive.tremorNoted) { fl.tremorWarn = 1; razorLive.tremorNoted = 1; }
  if (S.razorCuts >= 8 && !razorLive.doctorNote) { fl.doctorNote = 1; razorLive.doctorNoted = 1; }
  fl.bleedDps = S.razorBleedStacks * RAZOR_BLUT_DPS;
  return fl;
}
function razorStopBleed() { S.razorBleedStacks = 0; S.razorBleedT = 0; }
function razorWash() { const was = S.razorBlood === 1 ? 1 : 0; S.razorBlood = 0; return was; }
function razorTryWitness() {
  if (razorRollPct() < 25) { S.razorBlood = 1; return 1; }
  return 0;
}
function razorTick(dt) {
  const fl = { session: razorSessionNow(), bleedDps: 0, tremorWarn: 0, doctorNote: 0 };
  if (!(dt > 0)) return fl;
  razorLive.now += dt;
  if (razorLive.cdT > 0) razorLive.cdT = Math.max(0, razorLive.cdT - dt);
  if (S.razorBleedT > 0) {
    S.razorBleedT -= dt;
    if (S.razorBleedT <= 0) { S.razorBleedT = 0; S.razorBleedStacks = 0; }
  }
  for (let i = 0; i < RAZOR_RING; i++) {
    const ts = razorLive.cutAt[i];
    if (ts > -1e8 && !razorLive.cutScarred[i] && razorLive.now - ts > RAZOR_SESSION_SEK) {
      razorLive.cutScarred[i] = 1;
      S.razorScar = (S.razorScar || 0) + 1;
    }
  }
  fl.session = razorSessionNow();
  S.razorSession = fl.session;
  if (fl.session > 0) S.razorTremor = Math.min(1, fl.session * 0.25);
  else S.razorTremor = Math.max(0, (S.razorTremor || 0) - RAZOR_TREMOR_ABBAU * dt);
  if (S.razorTremor > 0.5 && !razorLive.tremorNoted) { fl.tremorWarn = 1; razorLive.tremorNoted = 1; }
  if (S.razorTremor <= 0.5) razorLive.tremorNoted = 0;
  if (S.razorCuts >= 8 && !razorLive.doctorNoted) { fl.doctorNote = 1; razorLive.doctorNoted = 1; }
  if ((S.razorCuts || 0) < 8) razorLive.doctorNoted = 0;
  fl.bleedDps = (S.razorBleedStacks > 0 && S.razorBleedT > 0) ? S.razorBleedStacks * RAZOR_BLUT_DPS : 0;
  return fl;
}
function razorMeleeFactor() { return (S.razorCuts || 0) >= 3 ? 1.10 : 1; }
function razorRouletteDelta() { return (S.razorCuts || 0) >= 8 ? -10 : 0; }
function razorChannelFactor() { return 1 - razorClamp01(S.razorTremor) * 0.15; }
function razorAimFactor() { return 1 - razorClamp01(S.razorTremor) * 0.25; }
function razorJitterFactor() { return 1 + razorClamp01(S.razorTremor) * 0.6; }
// === RAZOR-LOGIK END ===

// === GHOST-LOGIK BEGIN (rein: kein THREE/DOM; Node-Test liest diesen Block) ===
// Chunk 3, Teil 2A A5/A6; gespiegelt in ps2/gta_shaman_ghost.h.
// Ausloeser (jeder 3. Session-Schnitt), Cooldown 45 s, max. 2 aktive
// Geister, Zielwahl in 25 m (Praeferenz Groll/Distanz) mit Ausschluessen
// (Weste kreist, Demenz schwingt vorbei, Bout wartet, schon verfolgt
// wird nicht doppelt), Leben 30 s oder 5 Treffer, Schaden 9 alle 1,1 s
// mit 1-HP-Deckel (Geist allein toetet nie). Zustand nur in ghostLive
// (transient, nie in S/saveState): Laden = kein Geist aus dem Nichts.
const GHOST_CD_SEK = 45;
const GHOST_MAX_ACTIVE = 2;
const GHOST_LIFE_SEK = 30;
const GHOST_MAX_HITS = 5;
const GHOST_HIT_DMG = 9;
const GHOST_HIT_CD_SEK = 1.1;
const GHOST_SPEED = 3.0;
const GHOST_RANGE_M = 25;
const GHOST_INSPECT_SEK = 8;
const GHOST_DOWN_SEK = 20;
const GHOST_MODE_ATTACK = 1;
const GHOST_MODE_CIRCLE = 2;
const GHOST_MODE_SWING = 3;
const GHOST_MODE_WAIT = 4;
const GHOST_MODE_INSPECT = 5;
function ghostMkUnit() {
  return { active: 0, target: -1, mode: GHOST_MODE_INSPECT, age: 0, hitCd: 0, hits: 0, inspectT: 0, complained: 0 };
}
const ghostLive = { cdT: 0, rng: 777, units: [ghostMkUnit(), ghostMkUnit()] };
function ghostResetGhosts(seed) {
  ghostLive.cdT = 0;
  ghostLive.rng = (seed !== undefined && seed !== null && Number(seed) !== 0) ? (Number(seed) >>> 0) : 0x2545F491;
  ghostLive.units = [ghostMkUnit(), ghostMkUnit()];
}
function ghostRollPct() {
  ghostLive.rng = ((ghostLive.rng * 1664525 + 1013904223) >>> 0);
  return (ghostLive.rng >>> 16) % 100;
}
function ghostActiveCount() {
  let n = 0;
  for (const u of ghostLive.units) if (u.active) n++;
  return n;
}
function ghostClaimedBy(idx, selfSlot) {
  if (!(idx >= 0)) return 0;
  for (let s = 0; s < GHOST_MAX_ACTIVE; s++) {
    if (s === selfSlot) continue;
    const u = ghostLive.units[s];
    if (u.active && u.mode === GHOST_MODE_ATTACK && u.target === idx) return 1;
  }
  return 0;
}
function ghostScore(c) {
  if (!c) return -1e9;
  return (Number(c.grudge) || 0) - 2 * (Number(c.dist) || 0);
}
function ghostPickTarget(cands) {
  const none = { idx: -1, mode: GHOST_MODE_INSPECT };
  if (!Array.isArray(cands) || !cands.length) return none;
  let bestScore = -1e30, bestIdx = -1;
  for (const c of cands) {
    if (!c || !c.eligible) continue;
    if (!(Number(c.dist) <= GHOST_RANGE_M)) continue;
    if (c.isWeste || c.isDemenz || c.isBout || c.claimed) continue;
    const sc = ghostScore(c);
    if (sc > bestScore) { bestScore = sc; bestIdx = c.idx; }
  }
  if (bestIdx >= 0) return { idx: bestIdx, mode: GHOST_MODE_ATTACK };
  for (let kind = 0; kind < 3; kind++) {
    let bs = -1e30, bi = -1;
    for (const c of cands) {
      if (!c || !c.eligible) continue;
      if (!(Number(c.dist) <= GHOST_RANGE_M)) continue;
      const hit = (kind === 0 && c.isWeste) || (kind === 1 && c.isDemenz) || (kind === 2 && c.isBout);
      if (!hit) continue;
      const sc = ghostScore(c);
      if (sc > bs) { bs = sc; bi = c.idx; }
    }
    if (bi >= 0) {
      return { idx: bi, mode: kind === 0 ? GHOST_MODE_CIRCLE : kind === 1 ? GHOST_MODE_SWING : GHOST_MODE_WAIT };
    }
  }
  return none;
}
function ghostTrySpawn(sessionCuts) {
  const sess = Math.floor(Number(sessionCuts) || 0);
  if (sess <= 0 || sess % 3 !== 0) return -1;
  if (ghostLive.cdT > 0) return -1;
  if (ghostActiveCount() >= GHOST_MAX_ACTIVE) return -1;
  const slot = ghostLive.units.findIndex((u) => !u.active);
  if (slot < 0) return -1;
  ghostLive.units[slot] = ghostMkUnit();
  ghostLive.units[slot].active = 1;
  ghostLive.cdT = GHOST_CD_SEK;
  return slot;
}
function ghostClipDamage(hp, dmg) {
  const h = Number(hp) || 0;
  const d = Math.max(0, Number(dmg) || 0);
  if (!(d > 0)) return { applied: 0, ko: 0 };
  if (!(h > 1)) return { applied: 0, ko: 1 };
  if (h - d <= 1) return { applied: h - 1, ko: 1 };
  return { applied: d, ko: 0 };
}
function ghostRegisterHit(u) {
  if (!u || !u.active) return;
  u.hits += 1;
  u.hitCd = GHOST_HIT_CD_SEK;
}
function ghostTick(dt) {
  const expired = [];
  if (!(dt > 0)) return expired;
  if (ghostLive.cdT > 0) ghostLive.cdT = Math.max(0, ghostLive.cdT - dt);
  for (let s = 0; s < GHOST_MAX_ACTIVE; s++) {
    const u = ghostLive.units[s];
    if (!u.active) continue;
    u.age += dt;
    if (u.hitCd > 0) u.hitCd = Math.max(0, u.hitCd - dt);
    if (u.mode === GHOST_MODE_INSPECT) u.inspectT += dt;
    const gone = u.age >= GHOST_LIFE_SEK || u.hits >= GHOST_MAX_HITS
      || (u.mode === GHOST_MODE_INSPECT && u.inspectT >= GHOST_INSPECT_SEK);
    if (gone) {
      u.active = 0; u.target = -1; u.mode = 0;
      expired.push(s);
    }
  }
  return expired;
}
// === GHOST-LOGIK END ===

// ---- Substanz (Web-Adapter: Kanaele, Blackout, HUD) ----
let subChan = null; // {kind: 1 Bier | 2 Wodka | 3 Kippe | 4 Kotzen, prog, dur}
let subDrinkCdT = 0;
let subCoughPauseT = 0;
let subVomitPending = false;
function subCoughFactorWeb() { return subCoughPauseT > 0 ? 0 : 1; }
function subStartChannel(kind, dur) {
  subChan = { kind, prog: 0, dur };
  console.log(`[substance] channel start kind=${kind} dur=${dur}`);
}
function subFinishChannelWeb() {
  if (!subChan) return;
  const kind = subChan.kind;
  subChan = null;
  if (kind === 1 || kind === 2) {
    const id = kind === 2 ? 'wodka' : 'bier';
    if (invCountOf(id) <= 0) { console.log(`[substance] drink aborted empty kind=${kind}`); return; }
    S.inventory[id] -= 1;
    const became = subDrink(kind);
    subDrinkCdT = 0.8;
    if ((S.stressStatus || 0) === 2) S.entzugTimer = ENTZUG_SEK;
    const stg = subStageForPeg(S.alkPeg || 0);
    const txt = stg >= 4 ? 'Letzter Zug vor Filmriss.' : stg === 3 ? 'Alles dreht sich.' : stg === 2 ? 'Schon besser.' : 'Zug sitzt.';
    toast(`${txt} Pegel ${Math.round(S.alkPeg || 0)} (${subStageName(stg)}).`, 'ok');
    console.log(`[substance] drink kind=${kind} peg=${Math.round(S.alkPeg || 0)} stage=${stg} today=${S.alkToday} geld=${S.geld}`);
    if (became && (S.stressStatus || 0) !== 2 && (S.stressStatus || 0) !== 3) {
      S.stressStatus = 2;
      S.entzugTimer = ENTZUG_SEK;
      toast('Folgestörung: Alkoholiker. Seminar an der Beratung.', 'bad');
      console.log(`[substance] stress started status=2 name=Alkoholiker today=${S.alkToday}`);
    }
    playTone('ok');
    saveState();
    updateHUD();
  } else if (kind === 3) {
    const became = subSmoke();
    if (became < 0) { console.log('[substance] smoke aborted empty stock=0'); return; }
    subDrinkCdT = 0.8;
    if ((S.stressStatus || 0) === 1) S.entzugTimer = ENTZUG_SEK;
    if ((S.smokeChain || 0) >= 8) toast('Finger gelb – Kettenrauchen, der Landkreis gratuliert.', 'bad');
    else if ((S.smokeChain || 0) === 4) toast('Kettenrauchen: 4 Kippen in 2 Minuten.', 'bad');
    else toast('Kippe an. Nerven ruhig.', 'ok');
    console.log(`[substance] smoke stock=${S.zigStock} chain=${S.smokeChain} today=${S.zigToday} smokeT=${Math.round(S.smokeT || 0)}`);
    if (became === 1 && !(S.stressStatus || 0)) {
      S.stressStatus = 1;
      S.entzugTimer = ENTZUG_SEK;
      toast('Folgestörung: Raucher. Seminar an der Beratung.', 'bad');
      console.log(`[substance] stress started status=1 name=Raucher today=${S.zigToday}`);
    }
    playTone('ok');
    saveState();
    updateHUD();
  } else if (kind === 4) {
    subApplyVomit();
    playerHp = Math.max(0, playerHp - 4);
    toast('Gekotzt. Pegel −8, die Halle sagt Danke.', 'bad');
    console.log(`[substance] vomit peg=${Math.round(S.alkPeg || 0)} hp=${Math.round(playerHp)} nausea=${Math.round(subNauseaLeft())}`);
    playTone('bad');
    if (playerHp <= 0) combatPlayerKo();
    if (Math.random() * 100 < 30) {
      const near = settledPeople.filter((o) => o && o.userData && !o.userData.dead)
        .sort((a, b) => Math.hypot(a.position.x - player.position.x, a.position.z - player.position.z)
          - Math.hypot(b.position.x - player.position.x, b.position.z - player.position.z))[0];
      if (near && complaints.length < 6) {
        complaints.push({ entry: null, name: near.userData.name || 'Bewohner', anzeige: false });
        toast('Kotz-Fleck entdeckt – Beschwerde droht.', 'bad');
        console.log(`[substance] vomit spot complaint resident=${near.userData.name || '?'}`);
      }
    }
    saveState();
    updateHUD();
  }
}
function subDoBlackoutWeb() {
  subChan = null;
  subVomitPending = false;
  const kitchen = Math.random() < 0.5;
  const spot = kitchen ? STATIONS.kitchen : STATIONS.office;
  player.position.set(spot.spotX, FLOOR_Y, spot.spotZ);
  if (B.driving) { B.driving = false; B.speed = 0; syncBulliMesh(); }
  S.dayT = (S.dayT || 0) + 60;
  playerHp = Math.max(1, playerHp - 10);
  subBlackoutWake();
  channel = null; paperChannel = null; seminarChannel = null;
  toast(`Filmriss. Aufwachen ${kitchen ? 'an der Küche' : 'an der Beratung'} – 60 Sekunden fehlen im Protokoll. Kater.`, 'bad');
  console.log(`[substance] blackout wake=${kitchen ? 'kueche' : 'beratung'} dayT=${Math.round(S.dayT || 0)} hp=${Math.round(playerHp)}`);
  playTone('bad');
  saveState();
  updateHUD();
}
function updateSubstanceWeb(dt) {
  if (!(dt > 0)) return;
  subEnsureLive();
  if (subDrinkCdT > 0) subDrinkCdT = Math.max(0, subDrinkCdT - dt);
  if (subCoughPauseT > 0) subCoughPauseT = Math.max(0, subCoughPauseT - dt);
  const fl = subTick(dt);
  if (fl.stageChanged && fl.stage > 0) {
    toast(`${subStageName(fl.stage)}: Pegel ${Math.round(S.alkPeg || 0)}.`, fl.stage >= 3 ? 'bad' : 'ok');
    console.log(`[substance] stage=${fl.stage} peg=${Math.round(S.alkPeg || 0)}`);
  }
  if (fl.hangoverStarted) toast('Kater: Kopf wie Baukran. 120 Sekunden langsamer.', 'bad');
  if (fl.coughReady) {
    subCoughPauseT = 1;
    toast('Hustenanfall – Kanal kurz gestört.', 'bad');
    console.log(`[substance] cough chain=${S.smokeChain}`);
  }
  if (fl.blackoutReady) subDoBlackoutWeb();
  if (fl.vomitReady) subVomitPending = true;
  if ((S.smokeT || 0) > 0) {
    let wet = weatherState.kind === 'Regen' && !currentInteriorId;
    if (!wet && Math.hypot(player.position.x - STATIONS.shower.x, player.position.z - STATIONS.shower.z) <= 2.0) wet = true;
    if (wet) {
      S.smokeT = 0;
      console.log('[substance] smoke extinguished wet');
    }
  }
  if (!subChan && subVomitPending && !menuOpen && !taxDialogOpen && !channel && !paperChannel && !seminarChannel && !B.driving) {
    subVomitPending = false;
    subStartChannel(4, 2.5);
    toast('Übel! Es kommt hoch.', 'bad');
  }
  if (subChan) {
    const movingNow = keys.has('KeyW') || keys.has('KeyA') || keys.has('KeyS') || keys.has('KeyD')
      || keys.has('ArrowUp') || keys.has('ArrowDown') || keys.has('ArrowLeft') || keys.has('ArrowRight');
    if (subChan.kind !== 4 && movingNow) {
      console.log(`[substance] channel cancelled kind=${subChan.kind} prog=${(subChan.prog / subChan.dur).toFixed(2)}`);
      subChan = null;
      subDrinkCdT = 0.8;
      playTone('bad');
    } else {
      if (subCoughPauseT <= 0) subChan.prog += (dt * withdrawalFactorWeb() * subChannelFactor() * razorChannelFactor()) / subChan.dur;
      if (subChan.prog >= 1) subFinishChannelWeb();
    }
  }
}
function useSubstanceItem(id) {
  invSyncTools();
  if (subChan) { toast('Ein Kanal läuft schon – kurz warten oder bewegen bricht ab.', 'bad'); playTone('bad'); return; }
  if (subDrinkCdT > 0) { toast(`Kurz warten (${subDrinkCdT.toFixed(1)} s).`, 'bad'); playTone('bad'); return; }
  if (id === 'bier' || id === 'wodka') {
    if (invCountOf(id) <= 0) { toast(`${id === 'wodka' ? 'Wodka' : 'Bier'} ist nicht im Inventar. An der Tankstelle kaufen.`, 'bad'); playTone('bad'); return; }
    subStartChannel(id === 'wodka' ? 2 : 1, id === 'wodka' ? 2.0 : 1.2);
    toast(id === 'wodka' ? 'Wodka läuft – Bewegen bricht ab.' : 'Bier läuft – Bewegen bricht ab.', '');
    updateHUD();
    return;
  }
  if (id === 'zig') {
    if ((S.zigStock || 0) <= 0) {
      if (invCountOf('zig') <= 0) { toast('Keine Schachtel und kein Vorrat. Im Shop kaufen.', 'bad'); playTone('bad'); return; }
      S.inventory.zig -= 1;
      subAddStock(SUB_PACK_SIZE);
      if ((S.stressStatus || 0) === 1) S.entzugTimer = ENTZUG_SEK;
      toast(`Schachtel offen: ${S.zigStock} Kippen auf Vorrat.`, 'ok');
      playTone('ok');
      console.log(`[substance] pack opened stock=${S.zigStock} packs=${invCountOf('zig')}`);
      saveState();
      updateHUD();
      return;
    }
    subStartChannel(3, 1.6);
    toast('Kippe läuft – Bewegen bricht ab.', '');
    updateHUD();
  }
}
function ensureSubstanceChip() {
  if ($('resSubstance')) return;
  const rufEl = $('resRuf');
  if (!rufEl || !rufEl.parentNode) return;
  const chip = document.createElement('span');
  chip.className = 'chip';
  chip.id = 'resSubstance';
  chip.style.borderLeft = '4px solid #c9a227';
  chip.style.display = 'none';
  rufEl.parentNode.insertBefore(chip, rufEl.nextSibling);
}

// ---- Razor (Web-Adapter: X-Halten-Kanal, Viewmodel, HUD) ----
// Taste: X halten (R ist belegt: Roulette-Wette/Radio; X schliesst
// nur das Willi-Panel, das Ritzen bei offenem Panel sperrt). Der
// Inventar-Button haelt denselben Kanal per Zeiger. Harte Sperren:
// Menues/Dialoge, Stations-/Seminar-/Substanz-Kanaele, Fahren,
// Bout/Kampf, Roulette-Kaempfe, offenes Willi-Panel, Weste in 2 m,
// Schnitt-Cooldown. Laufen bricht ab, Loslassen im Halte-Modus auch.
let razorChan = null; // {prog, holdMode}
let razorBtnHeld = false;
let razorPulseT = 0;
let razorShakeT = 0;
let razorClock = 0;
let razorSfxStage = 0;
let razorDropDone = false;
let razorVmWas = false;
const razorDrops = [];
function razorHasItem() { return invCountOf('rasier') > 0; }
function razorMovingKeys() {
  return keys.has('KeyW') || keys.has('KeyA') || keys.has('KeyS') || keys.has('KeyD')
    || keys.has('ArrowUp') || keys.has('ArrowDown') || keys.has('ArrowLeft') || keys.has('ArrowRight');
}
function razorBlockedWeb(ignorePanel) {
  if (menuOpen || taxDialogOpen) return true;
  if (!ignorePanel && panelState.inv) return true;
  if (channel || paperChannel || seminarChannel || subChan || potatoPeeling || comicActive) return true;
  if (B.driving || combatLive.bout.active || williPanelIsOpen()) return true;
  if (roulette && roulette.scuffle) return true;
  if (razorLive.cdT > 0) return true;
  if (westeActive && westeObj && distTo(player, westeObj.position.x, westeObj.position.z) <= 2.0) return true;
  return false;
}
function razorTryStart(fromButton) {
  if (razorChan) return false;
  if (!razorHasItem()) {
    if (fromButton) toast('Kein Rasiermesser im Inventar. Im Shop oder als Würfel in der Halle.', 'bad');
    return false;
  }
  if (razorBlockedWeb(fromButton)) return false;
  if (!fromButton && razorMovingKeys()) return false;
  razorChan = { prog: 0, holdMode: true };
  razorSfxStage = 0; razorDropDone = false;
  if (panelState.inv) toggleInventoryPanel();
  console.log(`[razor] channel start button=${fromButton ? 1 : 0} cuts=${S.razorCuts || 0} tremor=${(S.razorTremor || 0).toFixed(2)}`);
  return true;
}
function useRazorItem() { // Inventar-Aufruf (API/Klick-Fallback): Lauf-Kanal
  if (invCountOf('rasier') <= 0) {
    toast('Rasiermesser ist nicht im Inventar. Sammle Würfel in der Halle.', 'bad');
    playTone('bad');
    return;
  }
  if (razorChan || subChan) { toast('Kanal läuft schon.', 'bad'); playTone('bad'); return; }
  if (razorBlockedWeb(true)) { toast('Geht gerade nicht.', 'bad'); playTone('bad'); return; }
  razorChan = { prog: 0, holdMode: false };
  razorSfxStage = 0; razorDropDone = false;
  if (panelState.inv) toggleInventoryPanel();
  toast('Ritzen läuft – Laufen oder Kreis bricht ab.', 'ok');
  console.log('[razor] channel start mode=inventory');
}
function buyRazorWeb() {
  if (S.geld < RASIER_KOSTEN) {
    toast(`Rasiermesser kostet ${RASIER_KOSTEN} €. Geld reicht nicht.`, 'bad');
    playTone('bad');
    return;
  }
  S.geld -= RASIER_KOSTEN;
  if (!S.inventory) S.inventory = defaultState().inventory;
  S.inventory.rasier = Math.min(99, invCountOf('rasier') + 1);
  toast(`Rasiermesser gekauft (−${RASIER_KOSTEN} €). Werkzeug: X halten = Ritzen.`, 'ok');
  playTone('buy');
  console.log(`[razor] buy price=${RASIER_KOSTEN} geld=${S.geld} count=${invCountOf('rasier')}`);
  saveState();
  updateHUD();
}
function razorSpawnDrops() {
  const fx = Math.sin(viewYaw || 0), fz = Math.cos(viewYaw || 0);
  for (let i = 0; i < 3; i++) {
    const m = new THREE.Mesh(new THREE.SphereGeometry(0.016, 8, 6), new THREE.MeshBasicMaterial({ color: 0xa01818 }));
    m.position.set(
      player.position.x + fx * 0.35 + (i - 1) * 0.08,
      FLOOR_Y + 1.05,
      player.position.z + fz * 0.35 + (i % 2 ? 0.06 : -0.04)
    );
    scene.add(m);
    razorDrops.push({ m, vx: (i - 1) * 0.25, vy: -0.4 - i * 0.15, vz: (i % 2 ? 0.2 : -0.1), life: 1.5 });
  }
}
function razorFinishWeb() {
  razorChan = null;
  let witness = false;
  for (const p of settledPeople) {
    if (p.userData && p.userData.dead) continue;
    if (distTo(player, p.position.x, p.position.z) <= 4.0) { witness = true; break; }
  }
  if (witness) razorTryWitness();
  const fl = razorCut(playerHp);
  if (fl.cdBlocked) { console.log('[razor] cut blocked cd'); return; }
  ghostOnCutWeb(fl.session); // GHOST: jeder 3. Session-Schnitt ruft ggf. einen Geist
  playerHp -= fl.dmg;
  if (playerHp < 0) playerHp = 0;
  playerHurtT = Math.max(playerHurtT, 0.3);
  addBloodM(player.position.x, player.position.z, 0.06);
  let msg = `Schnitt sitzt! Blutung ${RAZOR_BLUT_SEK} Sekunden – Verband hilft. Narbe Nummer ${S.razorCuts}.`;
  if (fl.doctorNote) msg += ' Arzt notiert: viele kleine Schnitte.';
  else if (fl.tremorWarn) msg += ' Hand zittert – genauer hinsehen!';
  toast(msg, 'bad');
  playTone('bad');
  razorPulseT = 0.9;
  razorShakeT = 0.25;
  console.log(`[razor] cut cuts=${S.razorCuts} dmg=${fl.dmg} session=${fl.session} tremor=${(S.razorTremor || 0).toFixed(2)} stacks=${S.razorBleedStacks} hp=${playerHp} blood=${S.razorBlood} witness=${witness ? 1 : 0}`);
  saveState();
  updateHUD();
}
function razorPoseVm() {
  const showChan = !!razorChan;
  const showTrace = !showChan && S.razorBlood === 1 && !optThirdPerson;
  razorVm.visible = showChan || showTrace;
  if (showChan) { for (const s of vmSlots) s.visible = false; razorVmWas = true; }
  else if (razorVmWas) { razorVmWas = false; updateWeaponView(); }
  if (!razorVm.visible) return;
  const p = razorChan ? razorChan.prog : 1;
  const t = p * RAZOR_KANAL_SEK;
  const clamp01 = (v) => Math.max(0, Math.min(1, v));
  const approach = clamp01(t / 0.3);
  const draw = clamp01((t - 0.3) / 0.35);
  const settle = clamp01((t - 0.65) / 0.25);
  const trem = S.razorTremor || 0;
  const shY = Math.sin(razorClock * 23) * 0.004 * trem;
  const shX = Math.cos(razorClock * 19) * 0.003 * trem;
  const lerp = (a, b, k) => a + (b - a) * k;
  razorVmParts.rHand.position.set(
    lerp(0.06, -0.115, approach) + draw * 0.06 + shX,
    lerp(-0.04, -0.055, approach) - settle * 0.03 + shY,
    lerp(-0.03, -0.16, approach) - Math.sin(p * Math.PI) * 0.03
  );
  razorVmParts.rHand.visible = showChan;
  if (razorVmParts.rSleeve) razorVmParts.rSleeve.visible = showChan;
  razorVmParts.line.visible = true;
  razorVmParts.line.scale.x = Math.max(0.05, draw);
  razorVmParts.line.material.color.setHex(draw > 0.3 ? 0xc4181c : 0x746060);
  razorVmParts.lHand.visible = showChan || showTrace;
  razorVmParts.lSleeve.visible = showChan || showTrace;
}
function updateRazorWeb(dt) {
  razorClock += dt;
  if (razorPulseT > 0) razorPulseT -= dt;
  if (razorShakeT > 0) razorShakeT -= dt;
  const fl = razorTick(dt);
  if (fl.bleedDps > 0) { // Blutung ueber den 8-HP-Deckel (kein KO allein)
    const room = Math.max(0, playerHp - RAZOR_HP_MINDEST);
    const dmg = Math.min(fl.bleedDps * dt, room);
    if (dmg > 0) playerHp -= dmg;
    if (playerHp < 0) playerHp = 0;
  }
  if (fl.tremorWarn) toast('Hand zittert – genauer hinsehen! Zielkonus und Kanäle lahmer.', 'bad');
  if (fl.doctorNote) toast('Arzt notiert: viele kleine Schnitte. Verband hilft gegen Blutung.', 'bad');
  { // Dusche waescht die Blutspur
    const sh = STATIONS.shower;
    if (distTo(player, sh.x, sh.z) <= 2.0 && razorWash()) {
      toast('Blutspur weggewaschen.', 'ok');
      console.log('[razor] wash shower blood cleared');
    }
  }
  if (!razorChan && razorHasItem() && !razorMovingKeys() && (keys.has('KeyX') || razorBtnHeld)) razorTryStart(razorBtnHeld);
  if (razorChan) {
    const holdOk = !razorChan.holdMode || keys.has('KeyX') || razorBtnHeld;
    if (!holdOk || razorBlockedWeb(true) || razorMovingKeys()) { // kein halber Schnitt
      console.log(`[razor] channel cancelled prog=${razorChan.prog.toFixed(2)}`);
      razorChan = null;
      playTone('bad');
    } else {
      if (subCoughFactorWeb() > 0) razorChan.prog += dt * razorChannelFactor() * subCoughFactorWeb() / RAZOR_KANAL_SEK;
      const tt = razorChan.prog * RAZOR_KANAL_SEK;
      if (razorSfxStage < 1 && tt >= 0.3) { razorSfxStage = 1; noiseBurst(0.07, 0.10, 2600); }
      if (razorSfxStage < 2 && tt >= 0.65) { razorSfxStage = 2; noiseBurst(0.09, 0.14, 3200); }
      if (!razorDropDone && razorChan.prog >= 0.72) { razorDropDone = true; razorSpawnDrops(); }
      if (razorChan.prog >= 1) razorFinishWeb();
    }
  }
  for (let i = razorDrops.length - 1; i >= 0; i--) {
    const d = razorDrops[i];
    d.life -= dt;
    d.vy -= 5.5 * dt;
    d.m.position.x += d.vx * dt;
    d.m.position.y += d.vy * dt;
    d.m.position.z += d.vz * dt;
    if (d.m.position.y < FLOOR_Y + 0.02) { d.m.position.y = FLOOR_Y + 0.02; d.vy = 0; }
    if (d.life <= 0) {
      scene.remove(d.m);
      d.m.geometry.dispose();
      d.m.material.dispose();
      razorDrops.splice(i, 1);
    }
  }
  razorPoseVm();
}
function ensureRazorChip() {
  if ($('resRazor')) return;
  const anchor = $('resSubstance') || $('resRuf');
  if (!anchor || !anchor.parentNode) return;
  const chip = document.createElement('span');
  chip.className = 'chip';
  chip.id = 'resRazor';
  chip.style.borderLeft = '4px solid #c4181c';
  chip.style.display = 'none';
  anchor.parentNode.insertBefore(chip, anchor.nextSibling);
}

// ---- Schamanengeister (Web-Adapter: Three-Gruppen, Flug, Kaempfe) ----
// Regeln in GHOST-LOGIK oben; hier nur Form (Zylinder-Kopf mit
// Kegel-Schnabel, 5 Feder-Kaemme, Koerper-Zylinder, Partikel),
// Flug mit 3,0 m/s, Treffer ueber userData.hp wie Nahkampf,
// Flucht ueber settledMovers, Mob-Hook DISTURBANCE Sev 1.
let ghostGroups = [null, null];
let ghostPos = [{ x: 0, z: 0 }, { x: 0, z: 0 }];
let ghostTargetObj = [null, null];
let ghostModeNotedWeb = [false, false];
let ghostWitnessDoneWeb = [false, false];
let ghostInitWeb = false;
function ghostEnsureWeb() {
  if (ghostInitWeb) return;
  ghostInitWeb = true;
  ghostResetGhosts(777);
  try {
    if (player && player.position) {
      ghostPos[0] = { x: player.position.x, z: player.position.z };
      ghostPos[1] = { x: player.position.x, z: player.position.z };
    }
  } catch { /* Position setzt der Spawn spaeter */ }
}
function ghostBuildGroup(slot) {
  if (ghostGroups[slot]) return ghostGroups[slot];
  const g = new THREE.Group();
  const mat = new THREE.MeshLambertMaterial({ color: 0x86bfa5, transparent: true, opacity: 0.78 });
  const body = new THREE.Mesh(new THREE.CylinderGeometry(0.20, 0.30, 0.85, 10), mat);
  g.add(body);
  const head = new THREE.Mesh(new THREE.CylinderGeometry(0.19, 0.22, 0.34, 10), mat);
  head.position.set(0, 0.62, 0.24);
  g.add(head);
  const beak = new THREE.Mesh(new THREE.ConeGeometry(0.09, 0.38, 8),
    new THREE.MeshLambertMaterial({ color: 0xd8b25a, transparent: true, opacity: 0.9 }));
  beak.rotation.x = Math.PI / 2;
  beak.position.set(0, 0.60, 0.55);
  g.add(beak);
  const feathers = [];
  for (let i = 0; i < 5; i++) {
    const f = new THREE.Mesh(new THREE.BoxGeometry(0.05, 0.42, 0.12), mat);
    f.position.set((i - 2) * 0.09, 0.98, 0.14);
    feathers.push(f);
    g.add(f);
  }
  const ring = new THREE.Mesh(new THREE.TorusGeometry(0.55, 0.035, 8, 20),
    new THREE.MeshLambertMaterial({ color: 0x54cc9a, transparent: true, opacity: 0.8 }));
  ring.rotation.x = Math.PI / 2;
  ring.position.y = -0.28;
  g.add(ring);
  const parts = [];
  const pmat = new THREE.MeshBasicMaterial({ color: 0xbfffe0, transparent: true, opacity: 0.85 });
  for (let i = 0; i < 6; i++) {
    const p = new THREE.Mesh(new THREE.SphereGeometry(0.045, 6, 5), pmat);
    parts.push(p);
    g.add(p);
  }
  g.userData.feathers = feathers;
  g.userData.parts = parts;
  g.visible = false;
  scene.add(g);
  ghostGroups[slot] = g;
  return g;
}
function ghostBuildCandsWeb(selfSlot) {
  const out = [];
  let m = null;
  try { m = mobEnsureState(); } catch { m = null; }
  const hermann = demenzHermannObj();
  const boutObj = combatLive.bout.active ? combatLive.bout.obj : null;
  settledPeople.forEach((obj, idx) => {
    const u = obj && obj.userData;
    if (!u) return;
    const key = u.mobId !== undefined ? String(u.mobId) : null;
    const grudge = (m && m.grudge && key !== null) ? (Number(m.grudge[key]) || 0) : 0;
    let claimed = 0;
    for (let s = 0; s < GHOST_MAX_ACTIVE; s++) {
      if (s === selfSlot) continue;
      const ou = ghostLive.units[s];
      if (ou.active && ou.mode === GHOST_MODE_ATTACK && ghostTargetObj[s] === obj) claimed = 1;
    }
    out.push({
      idx,
      dist: distTo(player, obj.position.x, obj.position.z),
      grudge,
      eligible: !(u.dead || (u.ghostDownT > 0)),
      isWeste: !!(westeActive && obj === westeObj),
      isDemenz: !!(S.demenzActive && hermann && obj === hermann),
      isBout: !!(boutObj && obj === boutObj),
      claimed,
    });
  });
  return out;
}
function ghostAssignPickWeb(slot, pk) {
  const u = ghostLive.units[slot];
  u.target = pk.idx;
  u.mode = pk.mode;
  ghostTargetObj[slot] = (pk.idx >= 0 && settledPeople[pk.idx]) ? settledPeople[pk.idx] : null;
  if (pk.mode === GHOST_MODE_INSPECT) u.inspectT = 0;
  if (pk.mode === GHOST_MODE_WAIT && !ghostModeNotedWeb[slot]) {
    ghostModeNotedWeb[slot] = true;
    toast('GEIST AM RINGRAND – wartet, bis du fertig bist.', 'info');
  }
}
function ghostOnCutWeb(session) {
  ghostEnsureWeb();
  const slot = ghostTrySpawn(session);
  if (slot < 0) return;
  ghostPos[slot] = { x: player.position.x, z: player.position.z };
  ghostWitnessDoneWeb[slot] = false;
  ghostModeNotedWeb[slot] = false;
  ghostBuildGroup(slot);
  const pk = ghostPickTarget(ghostBuildCandsWeb(slot));
  ghostAssignPickWeb(slot, pk);
  let l2 = 'Er sucht sich einen Bewohner.';
  if (pk.mode === GHOST_MODE_WAIT) l2 = 'Wartet, bis du fertig bist.';
  else if (pk.mode === GHOST_MODE_CIRCLE) l2 = 'Kreist nur – die Weste gilt mehr.';
  else if (pk.mode === GHOST_MODE_SWING) l2 = 'Schwingt vorbei – er singt schon.';
  else if (pk.mode === GHOST_MODE_INSPECT) l2 = 'Keiner da – er schaut sich um.';
  let l3 = 'Das wird laut.';
  if (roulette.active && rouletteSpotDist() <= 6) l3 = 'GEIST ZÄHLT NICHT MIT.'; // Den-Gag: kein Chip-Klau
  toast(`SCHAMANENGEIST DA! ${l2} ${l3}`, 'info');
  console.log(`[ghost] spawn slot=${slot} mode=${pk.mode} target=${pk.idx} session=${session}`);
  playTone('bad');
}
function ghostNameOf(idx) {
  const entry = taxResidents[idx];
  return entry && entry.name ? entry.name : 'Bewohner';
}
function ghostHitWeb(slot, idx) {
  const u = ghostLive.units[slot];
  const obj = settledPeople[idx];
  if (!obj || !obj.userData) return;
  const ud = obj.userData;
  const first = u.hits === 0;
  if (ud.hp === undefined) ud.hp = 100;
  const clip = ghostClipDamage(ud.hp, GHOST_HIT_DMG);
  ud.hp -= clip.applied;
  ud.bleedStacks = bleedAddStacks(ud.bleedStacks || 0, 1);
  ud.bleed = Math.max(ud.bleed || 0, bleedSeconds(ud.bleedStacks));
  ud.bloodAcc = 0.55;
  ud.aggro = Math.max(ud.aggro || 0, 6);
  addBloodM(obj.position.x, obj.position.z, 0.16);
  addBloodM(obj.position.x, obj.position.z, 0.12);
  ghostRegisterHit(u);
  mobProvokeWeb(MOB_KIND_DISTURBANCE, obj.position.x, obj.position.z, 1); // Groll: Stoerung Sev 1
  try {
    const m = mobEnsureState();
    const key = String(ud.mobId !== undefined ? ud.mobId : idx);
    if (m.grudge) {
      m.grudge[key] = Math.max(0, Math.min(100, (Number(m.grudge[key]) || 0) + 12 + GHOST_HIT_DMG * 0.25));
      mobSyncState(m);
    }
  } catch { /* Meute-Groll optional */ }
  const nm = ghostNameOf(idx);
  if (!clip.ko) { // Flucht: Startle-Vektor vom Spieler weg
    let dx = obj.position.x - player.position.x;
    let dz = obj.position.z - player.position.z;
    let d = Math.hypot(dx, dz);
    if (!(d > 0.001)) { dx = 0; dz = 1; d = 1; }
    settledMovers.push({
      obj,
      tx: Math.max(-13, Math.min(13, obj.position.x + (dx / d) * 2.2)),
      tz: Math.max(-7.4, Math.min(7.4, obj.position.z + (dz / d) * 2.2)),
    });
  }
  if (first) {
    toast(`GEIST HAT IHN GEFUNDEN! ${nm} flieht – Knüppel aus Licht.`, 'bad');
    if (!u.complained) {
      u.complained = 1;
      if (ghostRollPct() < 40) { // Beschwerde 'Geister im Schlafraum'
        const entry = taxResidents[idx] || null;
        try {
          if (entry && typeof addComplaintFor === 'function') addComplaintFor(entry);
          else complaints.push({ entry, name: nm, anzeige: false });
        } catch { complaints.push({ entry, name: nm, anzeige: false }); }
        console.log(`[ghost] complaint resident=${nm}`);
      }
    }
    if (!ghostWitnessDoneWeb[slot]) { // Zeuge wirft sich zu Boden (Optik)
      ghostWitnessDoneWeb[slot] = true;
      let best = null, bestD = 64;
      for (const p of settledPeople) {
        if (p === obj || !p.userData || p.userData.dead) continue;
        const d = Math.hypot(p.position.x - obj.position.x, p.position.z - obj.position.z);
        if (d < bestD) { bestD = d; best = p; }
      }
      if (best && ghostRollPct() < 50) {
        let dx = best.position.x - ghostPos[slot].x;
        let dz = best.position.z - ghostPos[slot].z;
        let d = Math.hypot(dx, dz);
        if (!(d > 0.001)) { dx = 0; dz = 1; d = 1; }
        settledMovers.push({
          obj: best,
          tx: Math.max(-13, Math.min(13, best.position.x + (dx / d) * 1.8)),
          tz: Math.max(-7.4, Math.min(7.4, best.position.z + (dz / d) * 1.8)),
        });
        console.log('[ghost] witness drops');
      }
    }
  }
  if (clip.ko) { // Geist allein toetet nie: 1 HP, 20 s am Boden
    ud.hp = 1;
    ud.bleed = 0;
    ud.bleedStacks = 0;
    ud.ghostDownT = GHOST_DOWN_SEK;
    obj.rotation.x = -Math.PI / 2;
    obj.position.y = FLOOR_Y + 0.16;
    toast(`${nm} GIBT AUF – erschöpft, steht in 20 Sekunden wieder.`, 'bad');
    console.log(`[ghost] ko resident=${nm} hp=1 down=${GHOST_DOWN_SEK}`);
    u.target = -1;
    u.mode = GHOST_MODE_INSPECT;
    u.inspectT = 0;
    ghostTargetObj[slot] = null;
  }
  console.log(`[ghost] hit slot=${slot} idx=${idx} applied=${clip.applied} hp=${Math.round(ud.hp)} hits=${u.hits} ko=${clip.ko}`);
}
function ghostMoveWeb(slot, tx, tz, dt, speed) {
  const p = ghostPos[slot];
  const dx = tx - p.x, dz = tz - p.z;
  let d = Math.hypot(dx, dz);
  if (d > 0.001) {
    const step = Math.min(d, speed * dt);
    p.x += (dx / d) * step;
    p.z += (dz / d) * step;
    d -= step;
  }
  return d;
}
function updateGhostWeb(dt) {
  ghostEnsureWeb();
  const preModes = ghostLive.units.map((u) => u.mode);
  const expired = ghostTick(dt);
  for (const s of expired) {
    if (ghostGroups[s]) ghostGroups[s].visible = false;
    toast('GEIST WEG – er war nie da, nur Blau im Kopf.', 'info');
    console.log(`[ghost] gone slot=${s} was_mode=${preModes[s]}`);
  }
  for (const obj of settledPeople) { // KO-Bewohner stehen nach 20 s wieder (60 HP)
    const u = obj && obj.userData;
    if (!u || !(u.ghostDownT > 0)) continue;
    u.ghostDownT -= dt;
    if (u.ghostDownT <= 0) {
      u.ghostDownT = 0;
      u.hp = 60;
      obj.rotation.x = 0;
      obj.position.y = FLOOR_Y;
      console.log('[ghost] down stand hp=60');
    }
  }
  for (let s = 0; s < GHOST_MAX_ACTIVE; s++) {
    const u = ghostLive.units[s];
    const grp = ghostBuildGroup(s);
    if (!u.active) { grp.visible = false; continue; }
    const hermann = demenzHermannObj();
    let tn = ghostTargetObj[s];
    if (tn && (!settledPeople.includes(tn) || tn.userData.dead)) tn = null;
    let valid = true;
    if (u.mode === GHOST_MODE_ATTACK) {
      if (!tn || tn.userData.dead || (tn.userData.ghostDownT > 0) || tn === westeObj && westeActive
        || (S.demenzActive && tn === hermann)
        || (combatLive.bout.active && tn === combatLive.bout.obj)) valid = false;
    } else if (u.mode === GHOST_MODE_CIRCLE) {
      if (!tn || !westeActive || tn !== westeObj) valid = false;
    } else if (u.mode === GHOST_MODE_SWING) {
      if (!tn || !(S.demenzActive && tn === hermann)) valid = false;
    } else if (u.mode === GHOST_MODE_WAIT) {
      if (!tn || !combatLive.bout.active || tn !== combatLive.bout.obj) valid = false;
    }
    if (!valid && u.mode !== GHOST_MODE_INSPECT && u.mode !== 0) {
      ghostAssignPickWeb(s, ghostPickTarget(ghostBuildCandsWeb(s)));
      tn = ghostTargetObj[s];
    }
    let lookX = player.position.x, lookZ = player.position.z;
    if (u.mode === GHOST_MODE_ATTACK && tn) {
      const d = ghostMoveWeb(s, tn.position.x, tn.position.z, dt, GHOST_SPEED);
      lookX = tn.position.x; lookZ = tn.position.z;
      if (d < 1.3 && u.hitCd <= 0) {
        const idx = settledPeople.indexOf(tn);
        if (idx >= 0) ghostHitWeb(s, idx);
      }
    } else if (u.mode === GHOST_MODE_CIRCLE && tn) {
      const ang = elapsedGlobal * 1.5 + s * 2.1;
      ghostMoveWeb(s, tn.position.x + Math.cos(ang) * 1.8, tn.position.z + Math.sin(ang) * 1.8, dt, GHOST_SPEED + 0.6);
      lookX = tn.position.x; lookZ = tn.position.z;
    } else if (u.mode === GHOST_MODE_SWING && tn) {
      const d = ghostMoveWeb(s, tn.position.x, tn.position.z, dt, GHOST_SPEED);
      lookX = tn.position.x; lookZ = tn.position.z;
      if (d < 1.0) { // schwingt vorbei, kein Schaden
        console.log('[ghost] swingby demenz');
        u.mode = GHOST_MODE_INSPECT;
        u.inspectT = 0;
        u.target = -1;
        ghostTargetObj[s] = null;
      }
    } else if (u.mode === GHOST_MODE_WAIT) {
      ghostMoveWeb(s, RING_POS.x + 2.2, RING_POS.z, dt, GHOST_SPEED);
      lookX = RING_POS.x; lookZ = RING_POS.z;
    } else {
      const ang = elapsedGlobal * 0.7 + s * 2.4;
      ghostMoveWeb(s, player.position.x + Math.cos(ang) * 1.5, player.position.z + Math.sin(ang) * 1.5, dt, GHOST_SPEED * 0.6);
    }
    const p = ghostPos[s];
    grp.position.set(p.x, FLOOR_Y + 1.6 + 0.12 * Math.sin(elapsedGlobal * 2.2 + s * 1.9), p.z);
    grp.rotation.y = Math.atan2(lookX - p.x, lookZ - p.z);
    const feathers = grp.userData.feathers || [];
    feathers.forEach((f, i) => { f.rotation.z = Math.sin(elapsedGlobal * 5 + i) * 0.22; });
    const parts = grp.userData.parts || [];
    parts.forEach((pt, i) => {
      const a = elapsedGlobal * 2.4 + i * 1.05;
      pt.position.set(Math.cos(a) * 0.5, -0.3 + 0.1 * Math.sin(elapsedGlobal * 3 + i), Math.sin(a) * 0.5);
    });
    grp.visible = true;
  }
}

// ---- Betten anzuenden / Brandstifter (Web-Adapter: 3D, Zeugen, HUD) ----
let bedWitnessMsgT = 0;
let fireDrinkDayWeb = 0; // Chunk 3: Feuerwehr-Alkohol-Bark hoechstens einmal je Spieltag (transient)
function bedFireDrinkBarkWeb() {
  if (fireDrinkDayWeb === (S.dayNum || 1)) return;
  if (!((S.alkPeg || 0) > 0 || (S.smokeT || 0) > 0)) return;
  fireDrinkDayWeb = S.dayNum || 1;
  toast('FEUERWEHR NOTIERT: ALKOHOL IM SPIEL – Brandgeruch plus Kippe, Akte notiert.', 'bad');
  console.log('[bedarson] fire drink bark day=' + fireDrinkDayWeb);
}
function bedMarkWitnesses() {
  let anyNew = false;
  for (const obj of settledPeople) {
    const u = obj && obj.userData;
    if (!u || u.dead) continue;
    const d = Math.hypot(player.position.x - obj.position.x, player.position.z - obj.position.z);
    if (d < 5 && !(u.aggro > 0)) {
      u.aggro = 6;
      anyNew = true;
    } else if (d < 5) {
      u.aggro = Math.max(u.aggro || 0, 6);
    }
  }
  if (anyNew && bedWitnessMsgT <= 0) {
    bedWitnessMsgT = 6;
    toast('Die Bewohner sind sauer! Dein Bett brennt – ihre Nachtruhe auch.', 'bad');
    playTone('bad');
    console.log('[bedarson] witnesses angry');
  }
}
function applyBedEvents() {
  if (!bedEvents.length) return;
  const evs = bedEvents;
  bedEvents = [];
  for (const ev of evs) {
    if (ev.code === 1) {
      toast('Bettbrand im Schlafraum! Die Matte brennt wie ein Kamin. E am Bett löscht.', 'bad');
      playTone('bad');
      console.log('[bedarson] ignited idx=' + ev.idx + ' xp=' + (S.bedXp || 0));
      bedFireDrinkBarkWeb(); // Chunk 3: Brand + Alkohol/Kippe, einmal je Tag
      bedMarkWitnesses();
      if (typeof mobProvokeWeb === 'function') mobProvokeWeb(MOB_KIND_FIRE, BED_GEOM[ev.idx][0], BED_GEOM[ev.idx][1], 1); // INTEGRATION D->G: Anzuenden heizt die Meute auf
    } else if (ev.code === 2) {
      toast('Kettenbrand! Das Feuer springt von Bett zu Bett.', 'bad');
      playTone('bad');
      console.log('[bedarson] chain ignited idx=' + ev.idx);
      bedFireDrinkBarkWeb(); // Chunk 3: Brand + Alkohol/Kippe, einmal je Tag
      bedMarkWitnesses();
      if (typeof mobProvokeWeb === 'function') mobProvokeWeb(MOB_KIND_FIRE, BED_GEOM[ev.idx][0], BED_GEOM[ev.idx][1], 2); // INTEGRATION D->G: Kettenbrand heizt die Meute staerker auf
    } else if (ev.code === 3) {
      if (ev.aux > 0) { // Chunk 3: Summe haengt erst (60 s Ruhe, dann Code 11)
        toast('Bett ausgebrannt. Versicherung prüft ' + ev.aux + ' EUR – 60 Sekunden Ruhe, dann zahlt sie.', 'gold');
        playTone('coin');
      } else {
        toast('Bett ausgebrannt. Nur Asche bleibt übrig – Reparatur 20 EUR mit E am Bett.', 'bad');
        playTone('bad');
      }
      console.log('[bedarson] burnt out idx=' + ev.idx + ' pay=' + ev.aux + ' pending=' + bedInsCash + ' xp=' + (S.bedXp || 0));
    } else if (ev.code === 11) { // Chunk 3: Auszahlung nach Ruhe-Fenster
      applyEffects({ geld: ev.aux });
      toast('Versicherung zahlt ' + ev.aux + ' EUR. Was für ein Zufall – 60 Sekunden Ruhe gehalten.', 'gold');
      playTone('coin');
      console.log('[bedarson] insurance paid amt=' + ev.aux);
    } else if (ev.code === 12) { // Chunk 3: Neubrand verfaellt die Zahlung
      toast('Neubrand in der Halle: Versicherung wurde stutzig – ' + ev.aux + ' EUR verfallen.', 'bad');
      playTone('bad');
      console.log('[bedarson] insurance forfeit amt=' + ev.aux + ' idx=' + ev.idx);
    } else if (ev.code === 4) {
      toast('Feuer gelöscht. Held des Landkreises – jetzt kostet die Matte 20 EUR Reparatur.', 'ok');
      playTone('ok');
      console.log('[bedarson] extinguished idx=' + ev.idx);
    } else if (ev.code === 5) {
      toast('Bett repariert: frische Matte vom Discounter. Wie unberührt – fast.', 'ok');
      playTone('ok');
      console.log('[bedarson] repaired idx=' + ev.idx + ' geld=' + S.geld);
    } else if (ev.code === 6) {
      toast('Brandstifter Level ' + ev.aux + ': Perk ' + bedPerkName(ev.aux) + ' freigeschaltet. Der Landkreis notiert das.', 'gold');
      playTone('coin');
      console.log('[bedarson] level up level=' + ev.aux + ' perk=' + bedPerkName(ev.aux) + ' xp=' + (S.bedXp || 0));
    } else if (ev.code === 7) {
      const stage = ev.aux;
      if (stage >= 1 && stage <= 3) {
        applyEffects({ geld: BED_QUEST_REWARD[stage - 1] });
        if (stage === 1) toast('Auftrag Brandstifter 1/3 fertig: 1 Bett angezündet. Weiter: 3 Betten ausbrennen lassen.', 'gold');
        else if (stage === 2) toast('Auftrag Brandstifter 2/3 fertig: 3 Betten Asche. Jetzt: Kettenbrand überleben.', 'gold');
        else toast('Auftrag Brandstifter 3/3 fertig: Kettenbrand überstanden. Du bist der Pirat des Feuers.', 'gold');
        playTone('coin');
        console.log('[bedarson] quest done stage=' + stage + ' reward=' + BED_QUEST_REWARD[stage - 1]);
      }
    } else if (ev.code === 8) {
      toast('Feuerwehrinspektor da! ' + BED_EVENT_PAY + ' EUR Kasse am Bett oder ' + bedInspectorFine(bedBurntCount()) + ' EUR Busse in 45 Sekunden.', 'bad'); // Chunk 3: Busse skaliert
      playTone('bad');
      console.log('[bedarson] inspector arrived');
    } else if (ev.code === 9) {
      const fineAmt = bedInspectorFine(bedBurntCount()); // Chunk 3: 70+20 je Ausbrand, Deckel 150
      applyEffects({ geld: -fineAmt });
      S.ruf = Math.max(0, Math.min(100, (S.ruf || 0) - 6));
      toast('Busse wegen Brandgeruch: ' + fineAmt + ' EUR und Ruf-Minus. Der Inspektor war schneller als du.', 'bad');
      playTone('bad');
      console.log('[bedarson] inspector fine geld=' + S.geld + ' ruf=' + S.ruf);
    } else if (ev.code === 10) {
      console.log('[bedarson] chain start burning=' + ev.aux);
    }
  }
  saveState();
  updateHUD();
}
function syncBedArsonVisuals() {
  const t = elapsedGlobal || 0;
  for (let i = 0; i < 8; i++) {
    const fx = bedFx[i];
    if (!fx) continue;
    const st = (S.bedSt || [])[i] || 0;
    fx.char.visible = st === 2;
    const burning = st === 1;
    fx.flame1.visible = burning;
    fx.flame2.visible = burning;
    fx.smoke1.visible = burning;
    fx.smoke2.visible = burning;
    if (burning) {
      const f1 = 0.85 + 0.3 * Math.sin(t * 11 + i * 1.7);
      const f2 = 0.85 + 0.3 * Math.sin(t * 13 + i * 2.3 + 1);
      fx.flame1.scale.set(f1, 0.9 + 0.35 * Math.sin(t * 12 + i), f1);
      fx.flame2.scale.set(f2, 0.9 + 0.35 * Math.sin(t * 10 + i * 2), f2);
      fx.smoke1.position.y = 1.45 + ((t * 0.35 + i * 0.31) % 1.1);
      fx.smoke1.position.x = 0.15 + 0.1 * Math.sin(t * 0.9 + i);
      fx.smoke2.position.y = 1.7 + ((t * 0.28 + i * 0.53) % 1.1);
      fx.smoke2.position.x = -0.1 + 0.1 * Math.cos(t * 0.7 + i);
    }
  }
}
function bedContextHint() {
  if (!player || B.driving) return null;
  if (combatLive.bout.active || williPanelIsOpen()) return null; // INTEGRATION: Bout/Laden haben Vorrang in der Hinweiszeile
  const idx = bedNearestBed(player.position.x, player.position.z, 2.2);
  if (idx < 0) return null;
  if (S.bedEvent === 1) return { label: 'Inspektor', hint: 'E: ' + BED_EVENT_PAY + ' EUR Kasse geben' };
  const st = S.bedSt[idx];
  if (st === 1) return { label: 'Löschen', hint: 'E: Feuer löschen' };
  if (st === 2) return { label: 'Reparieren', hint: 'E: Bett reparieren ' + BED_REPAIR_COST + ' EUR' };
  if (bedBurningCount() >= BED_MAX_BURNING) return { label: 'Brandstifter-Pause', hint: '4 Betten brennen schon – genug für heute' };
  if (bedIgniteIdx === idx) return { label: 'Anzünden', hint: 'E halten · ' + Math.round(bedHoldProgress() * 100) + '%' };
  return { label: 'Anzünden', hint: 'E halten: Bett anzünden' };
}
function tryBedArsonInteract() {
  if (B.driving) return false;
  if (combatLive.bout.active) return false; // INTEGRATION: im Boxkampf gehoert E dem Ring, nicht den Betten
  const idx = bedNearestBed(player.position.x, player.position.z, 2.2);
  if (idx < 0) return false;
  if (S.bedEvent === 1) {
    if (S.geld >= BED_EVENT_PAY) {
      S.geld -= BED_EVENT_PAY;
      bedTryEventPay();
      toast('Inspektor abgefertigt: Der Geruch war nur Pizza. ' + BED_EVENT_PAY + ' EUR Kasse.', 'gold');
      playTone('coin');
      console.log('[bedarson] inspector paid geld=' + S.geld);
    } else {
      toast('Inspektor will ' + BED_EVENT_PAY + ' EUR – Geld reicht nicht. Die Busse droht.', 'bad');
      playTone('bad');
    }
    saveState();
    updateHUD();
    return true;
  }
  const st = S.bedSt[idx];
  if (st === 1) {
    if (bedExtinguish(idx)) {
      applyBedEvents();
      saveState();
      updateHUD();
    }
    return true;
  }
  if (st === 2) {
    if (S.geld < BED_REPAIR_COST) {
      toast('Reparatur kostet ' + BED_REPAIR_COST + ' EUR. Geld reicht nicht – Asche bleibt Asche.', 'bad');
      playTone('bad');
      return true;
    }
    S.geld -= BED_REPAIR_COST;
    if (bedRepair(idx)) {
      applyBedEvents();
      saveState();
      updateHUD();
    }
    return true;
  }
  if (bedBurningCount() >= BED_MAX_BURNING) {
    toast('Brandstifter-Pause: Vier Betten brennen schon. Der Landkreis dankt.', 'bad');
    playTone('bad');
    return true;
  }
  bedIgniteIdx = idx;
  bedIgniteProg = 0;
  toast('Anzünden läuft – E halten. Zeugen finden das gar nicht komisch.', '');
  return true;
}
function updateBedArson(dt) {
  if (!(dt > 0)) return;
  if (bedWitnessMsgT > 0) bedWitnessMsgT -= dt;
  if (bedIgniteIdx >= 0) {
    const bp = BED_GEOM[bedIgniteIdx];
    const nearHeld = bp && keys.has('KeyE') && !B.driving && !combatLive.bout.active && !williPanelIsOpen() // INTEGRATION: kein Halte-Anzuenden im Bout/offenen Laden
      && Math.hypot(player.position.x - bp[0], player.position.z - bp[1]) <= 2.2;
    if (nearHeld) {
      const ebPct = subEigenbrandPct(); // Substanz: Kippe Haltezeit x0,6 (Adapter-dt)
      const ignited = bedHoldTick(bedIgniteIdx, dt * (ebPct > 0 ? (1 / 0.6) : 1));
      if (ignited && ebPct > 0 && subRollPct() < ebPct) {
        S.smokeT = 0;
        playerHp = Math.max(0, playerHp - 5);
        toast('Kippe im Ärmel – Matte bleibt kalt, du auch bald.', 'bad');
        console.log(`[substance] eigenbrand pct=${ebPct} hp=${Math.round(playerHp)}`);
        playTone('bad');
        if (playerHp <= 0) combatPlayerKo();
        saveState();
        updateHUD();
      }
    }
    else bedHoldReset();
  }
  bedTick(dt);
  applyBedEvents();
  syncBedArsonVisuals();
}
function ensureBedArsonChip() {
  if ($('resBedArson')) return;
  const rufEl = $('resRuf');
  if (!rufEl || !rufEl.parentNode) return;
  const chip = document.createElement('span');
  chip.className = 'chip';
  chip.id = 'resBedArson';
  chip.style.borderLeft = '4px solid #e07b24';
  chip.textContent = 'Brandstifter';
  rufEl.parentNode.insertBefore(chip, rufEl.nextSibling);
}
// ---- Ende Betten anzuenden (Web-Adapter) ----

function corpseNear() {
  let best = null;
  let bd = 2.0;
  for (const c of corpses) {
    if (c.taken) continue;
    const d = Math.hypot(player.position.x - c.obj.position.x, player.position.z - c.obj.position.z);
    if (d < bd) { bd = d; best = c; }
  }
  return best;
}

function tryCorpseInteract() {
  const c = corpseNear();
  if (!c) return false;
  if (c.calling > 0) {
    toast('Müllabfuhr kommt gleich.', '');
    return true;
  }
  if (S.geld < 10) {
    toast('Müllabfuhr kostet 10 EUR. Geld reicht nicht.', 'bad');
    playTone('bad');
    return true;
  }
  S.geld -= 10;
  c.calling = 3.0;
  toast('Bestatter verweigert Asylanten. Müllabfuhr holt die Leiche – 10 EUR.', 'gold');
  playTone('coin');
  console.log(`[muellabfuhr] called fee=10 name=${c.name}`);
  saveState();
  updateHUD();
  return true;
}

function updateCorpses(dt) {
  for (let i = corpses.length - 1; i >= 0; i--) {
    const c = corpses[i];
    c.t += dt;
    if (c.calling > 0) {
      c.calling -= dt;
      if (c.calling <= 0) {
        c.taken = true;
        scene.remove(c.obj);
        corpses.splice(i, 1);
        toast(c.name === 'Eindringling' ? 'Abgeholt: Eindringling als Sperrmüll entsorgt. Sperrmüll wie bestellt.' : 'Abgeholt: Asylant als Sperrmüll entsorgt. Sperrmüll wie bestellt.', 'ok'); // Chunk 3: Zweitzeile (Gebuehr bleibt 10 EUR)
        console.log(`[muellabfuhr] removed name=${c.name}`);
        playTone('ok');
      }
    }
  }
}

let resident = null;
const settledPeople = [];
let spawnTimer = 1.0;
let helperActor = null;
let robotActor = null;
let channel = null;
// Weekly tax audit runtime (mirrors the PS2 rules layer).
let taxResidents = [];
let paperChannel = null;
let taxDialogOpen = false;
let demenzTx = 0;
let demenzTz = 0;
let demenzStandT = 0;
let demenzShoutT = 0;
const complaints = [];
const caregiverActors = [];
let taxOfficerActor = null;
let taxPanelSig = '';
let skillPanelSig = '';
let essencePanelSig = '';
let essencePanelOpen = true;
let tanzActive = false;
let tanzStep = 0;
let tanzTimer = 0;
let tanzNextAt = TANZ_INTERVAL;
let tanzActors = [];
let quietUntilT = -1;
let musicUntilT = -1;

function stationSpotFor(stage, res) {
  if (stage.station === 'beds' && res) {
    const slot = BED_SLOTS[Math.max(0, Math.min(BED_SLOTS.length - 1, res.bedIndex))];
    return { x: slot[0], z: slot[1] + 1.75 };
  }
  const st = STATIONS[stage.station];
  return { x: st.spotX, z: st.spotZ };
}
// HUD, toasts and resource helpers
const elMoney = $('resMoney');
const elFood = $('resFood');
const elHygiene = $('resHygiene');
const elResidents = $('resResidents');
const elHappy = $('resHappy');
const elTax = $('resTax');
const elRuf = $('resRuf');
const elWealth = document.createElement('span');
elWealth.className = 'chip';
elWealth.id = 'resWealth';
if (elRuf && elRuf.parentNode) elRuf.parentNode.insertBefore(elWealth, elRuf.nextSibling);
const elKot = document.createElement('span');
elKot.className = 'chip';
elKot.id = 'resKot';
elKot.style.display = 'none';
if (elHygiene && elHygiene.parentNode) elHygiene.parentNode.insertBefore(elKot, elHygiene.nextSibling);
const elObjective = $('objectiveText');
const elProgressWrap = $('progressWrap');
const elProgressBar = $('progressBar');
const elInteractBtn = $('interactBtn');
const elInteractLabel = $('interactLabel');
const elInteractHint = $('interactHint');
const textCache = new Map();

function setText(el, key, value) {
  if (textCache.get(key) !== value) {
    textCache.set(key, value);
    el.textContent = value;
  }
}

function toast(msg, kind = '') {
  speakText(String(msg || ''));
  const log = $('toastLog');
  const div = document.createElement('div');
  div.className = `toast ${kind}`.trim();
  div.textContent = msg;
  log.appendChild(div);
  while (log.children.length > 4) log.removeChild(log.firstChild);
  window.setTimeout(() => { if (div.parentNode) div.remove(); }, 6000);
}

// Schwebendes Feedback am Spieler (z. B. "+45 €" nach der Beratung).
const floaterVec = new THREE.Vector3();
function spawnFloater(text, kind = 'info') {
  let layer = $('floaterLayer');
  if (!layer) {
    layer = document.createElement('div');
    layer.id = 'floaterLayer';
    document.body.appendChild(layer);
  }
  while (layer.children.length >= 6) layer.removeChild(layer.firstChild);
  const div = document.createElement('div');
  div.className = `floater ${kind}`.trim();
  div.textContent = text;
  let xPct = 50;
  let yPct = 42;
  try {
    floaterVec.set(player.position.x, FLOOR_Y + 2.3, player.position.z).project(camera);
    if (floaterVec.z < 1) {
      xPct = Math.max(8, Math.min(92, (floaterVec.x * 0.5 + 0.5) * 100));
      yPct = Math.max(12, Math.min(80, (-floaterVec.y * 0.5 + 0.5) * 100));
    }
  } catch { /* Mitte als Fallback */ }
  div.style.left = `${xPct}%`;
  div.style.top = `${yPct}%`;
  layer.appendChild(div);
  window.setTimeout(() => { if (div.parentNode) div.remove(); }, 1900);
}

// Goldene Belohnungs-Funken: kleiner Punkte-Pool über dem Spieler,
// bei Auszahlungen und Käufen. Fällt nach etwa einer Sekunde weg.
const SPARK_MAX = 260;
const sparkData = [];
let sparkCursor = 0;
let sparkGeo = null;
let sparkPoints = null;
{
  const pos = new Float32Array(SPARK_MAX * 3);
  const col = new Float32Array(SPARK_MAX * 3);
  for (let i = 0; i < SPARK_MAX; i++) {
    pos[i * 3 + 1] = -999;
    sparkData.push({ life: 0, max: 1, vx: 0, vy: 0, vz: 0 });
  }
  sparkGeo = new THREE.BufferGeometry();
  sparkGeo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  sparkGeo.setAttribute('color', new THREE.BufferAttribute(col, 3));
  sparkPoints = new THREE.Points(sparkGeo, new THREE.PointsMaterial({
    size: 0.17, vertexColors: true, transparent: true, opacity: 0.95,
    depthWrite: false, sizeAttenuation: true
  }));
  sparkPoints.frustumCulled = false;
  sparkPoints.renderOrder = 5;
  scene.add(sparkPoints);
}
function spawnSparkles(x, y, z, count = 18) {
  if (!sparkGeo) return;
  const n = Math.max(1, Math.min(SPARK_MAX, Math.floor(count) || 1));
  const posAttr = sparkGeo.attributes.position;
  const colAttr = sparkGeo.attributes.color;
  const golds = [[1.0, 0.84, 0.25], [1.0, 0.72, 0.15], [1.0, 0.92, 0.5], [0.95, 0.65, 0.18]];
  for (let k = 0; k < n; k++) {
    const i = sparkCursor;
    sparkCursor = (sparkCursor + 1) % SPARK_MAX;
    const p = sparkData[i];
    const ang = Math.random() * Math.PI * 2;
    const rad = Math.random() * 0.7;
    p.life = 0.85 + Math.random() * 0.35;
    p.max = p.life;
    p.vx = Math.cos(ang) * rad * 1.4;
    p.vy = 1.1 + Math.random() * 1.3;
    p.vz = Math.sin(ang) * rad * 1.4;
    posAttr.setXYZ(i, x + Math.cos(ang) * rad, y + Math.random() * 0.4, z + Math.sin(ang) * rad);
    const g = golds[Math.floor(Math.random() * golds.length)];
    colAttr.setXYZ(i, g[0], g[1], g[2]);
  }
  posAttr.needsUpdate = true;
  colAttr.needsUpdate = true;
}
function rewardSparkles(count = 18) {
  try { spawnSparkles(player.position.x, FLOOR_Y + 1.7, player.position.z, count); } catch { /* Funken sind optional */ }
}
function updateSparkles(dt) {
  if (!sparkGeo || !(dt > 0)) return;
  const posAttr = sparkGeo.attributes.position;
  let dirty = false;
  for (let i = 0; i < SPARK_MAX; i++) {
    const p = sparkData[i];
    if (p.life <= 0) continue;
    p.life -= dt;
    if (p.life <= 0) {
      posAttr.setY(i, -999);
    } else {
      p.vy -= 0.55 * dt;
      posAttr.setXYZ(i,
        posAttr.getX(i) + p.vx * dt,
        posAttr.getY(i) + p.vy * dt,
        posAttr.getZ(i) + p.vz * dt);
    }
    dirty = true;
  }
  if (dirty) posAttr.needsUpdate = true;
}

// Leise WebAudio-Klange mit Stummschalter (spaetestens nach erster Beruhrung).
const SOUND_KEY = 'asylheim-sound-v1';
let soundOn = true;
try { soundOn = localStorage.getItem(SOUND_KEY) !== 'aus'; } catch { soundOn = true; }

// Hauptmenü-Optionen (Red Hat Menü): Lautstärken, Stimmen und Kamera,
// persistent im Browser. Stimmen = Vorlesen per Browser-Sprache (de-DE),
// Standard aus; PS2 hat die echten Sprachclips.
const MENU_OPT_KEY = 'asylheim-menu-opt-v1';
let menuOpen = true;
let optMusicVol = 100;
let optSfxVol = 100;
let optVoiceOn = false;
let optThirdPerson = false;
try {
  const mo = JSON.parse(localStorage.getItem(MENU_OPT_KEY) || 'null');
  if (mo && typeof mo === 'object') {
    optMusicVol = Math.max(0, Math.min(100, Number(mo.music) || 0));
    optSfxVol = Math.max(0, Math.min(100, Number(mo.sfx) || 0));
    optVoiceOn = !!mo.voice;
    optThirdPerson = !!mo.third;
  }
} catch { /* Standardwerte */ }
function saveMenuOpts() {
  try {
    localStorage.setItem(MENU_OPT_KEY, JSON.stringify({
      music: optMusicVol, sfx: optSfxVol, voice: optVoiceOn, third: optThirdPerson
    }));
  } catch { /* optional */ }
}
function speakText(text) {
  if (!optVoiceOn || !text) return;
  try {
    const synth = window.speechSynthesis;
    if (!synth) return;
    const u = new SpeechSynthesisUtterance(text);
    u.lang = 'de-DE';
    u.rate = 1.05;
    synth.cancel();
    synth.speak(u);
  } catch { /* Sprache ist optional */ }
}
// Sanfter Ambiente-Pad (Musik) ab der ersten Nutzerberührung; die
// Lautstärke folgt der Musik-Option und dem Ton-Schalter oben.
let ambientNodes = null;
function startAmbientMusic() {
  if (ambientNodes) { refreshAmbientGain(); return; }
  const ctx = ensureAudio();
  if (!ctx) return;
  try {
    const gain = ctx.createGain();
    gain.gain.value = soundOn ? 0.045 * (optMusicVol / 100) : 0;
    const o1 = ctx.createOscillator();
    const o2 = ctx.createOscillator();
    o1.type = 'sine';
    o2.type = 'sine';
    o1.frequency.value = 220;
    o2.frequency.value = 329.63;
    o1.connect(gain);
    o2.connect(gain);
    gain.connect(ctx.destination);
    o1.start();
    o2.start();
    ambientNodes = { ctx, gain, o1, o2 };
    const chords = [[220, 329.63], [174.61, 261.63], [196, 293.66], [246.94, 369.99]];
    let ci = 0;
    window.setInterval(() => {
      if (!ambientNodes) return;
      ci = (ci + 1) % chords.length;
      const t = ambientNodes.ctx.currentTime;
      ambientNodes.o1.frequency.linearRampToValueAtTime(chords[ci][0], t + 1.2);
      ambientNodes.o2.frequency.linearRampToValueAtTime(chords[ci][1], t + 1.2);
    }, 4000);
  } catch { ambientNodes = null; }
}
function refreshAmbientGain() {
  if (ambientNodes) ambientNodes.gain.gain.value = soundOn ? 0.045 * (optMusicVol / 100) : 0;
}
let audioCtx = null;
function ensureAudio() {
  if (audioCtx) {
    if (audioCtx.state === 'suspended') audioCtx.resume().catch(() => {});
    return audioCtx;
  }
  try {
    const AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return null;
    audioCtx = new AC();
    return audioCtx;
  } catch {
    return null;
  }
}
function playTone(kind) {
  if (!soundOn) return;
  const ctx = ensureAudio();
  if (!ctx) return;
  const patterns = {
    coin: [[880, 0], [1318, 0.07]],
    ok: [[740, 0]],
    buy: [[523, 0], [784, 0.08]],
    click: [[660, 0]],
    bad: [[185, 0]]
  };
  const notes = patterns[kind] || patterns.click;
  const t0 = ctx.currentTime;
  for (const [freq, off] of notes) {
    try {
      const osc = ctx.createOscillator();
      const gain = ctx.createGain();
      osc.type = kind === 'bad' ? 'sawtooth' : 'sine';
      osc.frequency.value = freq;
      const vol = (kind === 'bad' ? 0.035 : 0.055) * (optSfxVol / 100);
      gain.gain.setValueAtTime(vol, t0 + off);
      gain.gain.exponentialRampToValueAtTime(0.001, t0 + off + 0.16);
      osc.connect(gain).connect(ctx.destination);
      osc.start(t0 + off);
      osc.stop(t0 + off + 0.18);
    } catch { /* Ton ist optional */ }
  }
}
function refreshSoundBtn() {
  const btn = $('soundBtn');
  if (!btn) return;
  btn.textContent = soundOn ? 'Ton an' : 'Ton aus';
  btn.setAttribute('aria-pressed', soundOn ? 'true' : 'false');
}

// Heim-Bulli-Radio (drei Sender, reine Klangerzeugung ohne Dateien),
// Aktionsklänge und Schrittklänge. Alles folgt dem Ton-Schalter und
// den Menü-Lautstärken; die Radio-Stufe bleibt im Browser gespeichert.
const RADIO_KEY = 'asylheim-radio-v1';
let radioMode = 0;
try { radioMode = Math.max(0, Math.min(3, Math.floor(Number(localStorage.getItem(RADIO_KEY)) || 0))); } catch { radioMode = 0; }
let radioNodes = null;
let radioToastTimer = null;
let radioBannerTimer = null;
let strideAcc = 0;
function refreshRadioUi() {
  const st = RADIO_STATIONS[radioMode];
  const top = $('radioBtn');
  if (top) top.textContent = radioMode === 0 ? 'Radio aus (R)' : `Radio: ${st.short} (R)`;
  const dBtn = $('driveRadioBtn');
  if (dBtn) dBtn.textContent = radioMode === 0 ? 'Radio aus (R)' : `${st.short} (R)`;
  const dTxt = $('driveRadioText');
  if (dTxt) dTxt.textContent = st.name;
}
function showRadioToast() {
  const el = $('radioToast');
  if (!el) return;
  const nm = $('radioToastName');
  if (nm) nm.textContent = radioStationName(radioMode);
  el.dataset.mode = String(radioMode);
  el.hidden = false;
  if (radioToastTimer) clearTimeout(radioToastTimer);
  radioToastTimer = setTimeout(() => { el.hidden = true; }, 2500);
  showRadioBanner();
}
function showRadioBanner() {
  const el = $('radioBanner');
  if (!el) return;
  const txt = $('radioBannerText');
  if (txt) txt.textContent = radioBannerText(radioMode);
  el.dataset.mode = String(radioMode);
  el.hidden = false;
  el.classList.remove('show');
  void el.offsetWidth;
  el.classList.add('show');
  if (radioBannerTimer) clearTimeout(radioBannerTimer);
  radioBannerTimer = setTimeout(() => { hideRadioBanner(); }, 3200);
}
function hideRadioBanner() {
  const el = $('radioBanner');
  if (radioBannerTimer) { clearTimeout(radioBannerTimer); radioBannerTimer = null; }
  if (!el) return;
  el.classList.remove('show');
  el.hidden = true;
}
function radioEnsureEngine() {
  if (radioNodes) return radioNodes;
  const ctx = ensureAudio();
  if (!ctx) return null;
  try {
    const comp = ctx.createDynamicsCompressor();
    comp.threshold.value = -18;
    comp.knee.value = 18;
    comp.ratio.value = 8;
    comp.attack.value = 0.004;
    comp.release.value = 0.18;
    const gain = ctx.createGain();
    gain.gain.value = 0;
    const filter = ctx.createBiquadFilter();
    filter.type = 'lowpass';
    filter.frequency.value = 1800;
    filter.connect(gain);
    gain.connect(comp);
    comp.connect(ctx.destination);
    radioNodes = { ctx, gain, filter, step: 0, nextTime: ctx.currentTime + 0.08, timer: null };
    return radioNodes;
  } catch { radioNodes = null; return null; }
}
function radioNote(rn, freq, t, dur, peak, type) {
  try {
    const osc = rn.ctx.createOscillator();
    const g = rn.ctx.createGain();
    osc.type = type;
    osc.frequency.value = freq;
    g.gain.setValueAtTime(0.0001, t);
    g.gain.exponentialRampToValueAtTime(Math.max(0.0002, peak), t + 0.015);
    g.gain.exponentialRampToValueAtTime(0.001, t + dur);
    osc.connect(g);
    g.connect(rn.filter);
    osc.start(t);
    osc.stop(t + dur + 0.03);
  } catch { /* Radio ist optional */ }
}
function radioScheduleStep(rn, st, step, t) {
  const stepDur = 60 / st.bpm / 2;
  if (step % 4 === 0) {
    const bi = (step / 4) % st.bass.length;
    const bf = (st.root / 2) * Math.pow(2, st.scale[st.bass[bi] % st.scale.length] / 12);
    radioNote(rn, bf, t, stepDur * 1.8, 0.5, 'sine');
  }
  const deg = st.pattern[step % st.pattern.length];
  if (deg >= 0) {
    const semi = st.scale[deg % st.scale.length] + 12 * Math.floor(deg / st.scale.length);
    radioNote(rn, st.root * Math.pow(2, semi / 12), t, stepDur * 0.95, 0.32, st.wave);
  }
}
function radioSchedulerTick() {
  const rn = radioNodes;
  if (!rn) return;
  const st = RADIO_STATIONS[radioMode];
  if (!st || radioMode === 0 || st.bpm <= 0) return;
  if (rn.nextTime < rn.ctx.currentTime) rn.nextTime = rn.ctx.currentTime + 0.05;
  rn.filter.frequency.setTargetAtTime(st.filterHz, rn.ctx.currentTime, 0.1);
  const stepDur = 60 / st.bpm / 2;
  while (rn.nextTime < rn.ctx.currentTime + 0.28) {
    radioScheduleStep(rn, st, rn.step, rn.nextTime);
    rn.nextTime += stepDur;
    rn.step = (rn.step + 1) % 16;
  }
}
function refreshRadioGain() {
  refreshRadioUi();
  const rn = radioNodes;
  if (!rn) return;
  const target = radioModeGainFor(radioMode, soundOn, optMusicVol);
  try { rn.gain.gain.setTargetAtTime(target, rn.ctx.currentTime, 0.09); } catch { /* optional */ }
}
function setRadioMode(mode) {
  radioMode = Math.max(0, Math.min(3, Math.floor(Number(mode) || 0)));
  try { localStorage.setItem(RADIO_KEY, String(radioMode)); } catch { /* optional */ }
  if (radioMode > 0 && !S.radioHeard) { S.radioHeard = true; try { saveState(); } catch { /* optional */ } }
  if (radioMode > 0) {
    const rn = radioEnsureEngine();
    if (rn && !rn.timer) { rn.timer = setInterval(radioSchedulerTick, 90); radioSchedulerTick(); }
  }
  refreshRadioGain();
  if (ambientNodes) {
    try { ambientNodes.gain.gain.value = soundOn ? (radioMode > 0 ? 0.012 : 0.045) * (optMusicVol / 100) : 0; } catch { /* optional */ }
  }
  console.log(`[radio] mode=${radioMode} station=${radioStationName(radioMode)}`);
  return radioMode;
}
function cycleRadio() {
  setRadioMode(radioNextMode(radioMode));
  showRadioToast();
  playTone(radioMode === 0 ? 'click' : 'ok');
  return radioMode;
}
function initRadio() {
  refreshRadioUi();
  const kick = () => {
    if (radioMode > 0) {
      const rn = radioEnsureEngine();
      if (rn && !rn.timer) rn.timer = setInterval(radioSchedulerTick, 90);
      radioSchedulerTick();
      refreshRadioGain();
    }
  };
  window.addEventListener('pointerdown', kick, { passive: true });
  window.addEventListener('keydown', kick);
  const top = $('radioBtn');
  if (top) top.addEventListener('click', () => cycleRadio());
  const drv = $('driveRadioBtn');
  if (drv) drv.addEventListener('click', (e) => { e.preventDefault(); cycleRadio(); });
}
let noiseCache = null;
function noiseBufferFor(ctx) {
  if (noiseCache && noiseCache.ctx === ctx) return noiseCache.buf;
  const len = Math.floor(ctx.sampleRate);
  const buf = ctx.createBuffer(1, len, ctx.sampleRate);
  const data = buf.getChannelData(0);
  for (let i = 0; i < len; i++) data[i] = Math.random() * 2 - 1;
  noiseCache = { ctx, buf };
  return buf;
}
function sfxTone(ctx, freq, t0, dur, type, peak, freqEnd) {
  try {
    const osc = ctx.createOscillator();
    const g = ctx.createGain();
    osc.type = type || 'sine';
    osc.frequency.setValueAtTime(freq, t0);
    if (freqEnd) osc.frequency.exponentialRampToValueAtTime(Math.max(20, freqEnd), t0 + dur);
    g.gain.setValueAtTime(Math.max(0.0002, peak), t0);
    g.gain.exponentialRampToValueAtTime(0.001, t0 + dur);
    osc.connect(g);
    g.connect(ctx.destination);
    osc.start(t0);
    osc.stop(t0 + dur + 0.03);
  } catch { /* Ton ist optional */ }
}
function sfxNoise(ctx, t0, dur, filterType, f0, f1, peak, q) {
  try {
    const src = ctx.createBufferSource();
    src.buffer = noiseBufferFor(ctx);
    src.loop = true;
    const flt = ctx.createBiquadFilter();
    flt.type = filterType;
    flt.Q.value = q || 0.9;
    flt.frequency.setValueAtTime(f0, t0);
    if (f1) flt.frequency.exponentialRampToValueAtTime(Math.max(40, f1), t0 + dur);
    const g = ctx.createGain();
    g.gain.setValueAtTime(Math.max(0.0002, peak), t0);
    g.gain.exponentialRampToValueAtTime(0.001, t0 + dur);
    src.connect(flt);
    flt.connect(g);
    g.connect(ctx.destination);
    src.start(t0);
    src.stop(t0 + dur + 0.03);
  } catch { /* Ton ist optional */ }
}
function playActionSfx(kind) {
  if (!soundOn) return;
  const ctx = ensureAudio();
  if (!ctx) return;
  const v = Math.max(0, Math.min(1, optSfxVol / 100));
  if (v <= 0) return;
  const t = ctx.currentTime + 0.01;
  if (kind === 'cooking') {
    sfxNoise(ctx, t, 0.22, 'highpass', 3200, 0, 0.05 * v);
    sfxTone(ctx, 720, t, 0.09, 'sine', 0.05 * v, 520);
    sfxTone(ctx, 640, t + 0.08, 0.09, 'sine', 0.045 * v, 460);
  } else if (kind === 'cleaning') {
    sfxNoise(ctx, t, 0.3, 'bandpass', 900, 2400, 0.055 * v, 1.2);
    sfxTone(ctx, 1180, t + 0.05, 0.16, 'sine', 0.03 * v, 840);
  } else if (kind === 'paperwork') {
    sfxNoise(ctx, t, 0.13, 'lowpass', 1400, 0, 0.07 * v);
    sfxTone(ctx, 210, t + 0.1, 0.07, 'square', 0.04 * v, 150);
  } else if (kind === 'peeling') {
    sfxNoise(ctx, t, 0.09, 'bandpass', 2600, 0, 0.08 * v, 2);
    sfxTone(ctx, 880, t, 0.07, 'triangle', 0.04 * v, 560);
  } else if (kind === 'shop') {
    sfxTone(ctx, 990, t, 0.09, 'sine', 0.06 * v);
    sfxTone(ctx, 1320, t + 0.07, 0.12, 'sine', 0.055 * v);
  } else if (kind === 'pickup') {
    sfxTone(ctx, 620, t, 0.11, 'sine', 0.055 * v, 940);
  } else if (kind === 'refuel') {
    sfxNoise(ctx, t, 0.45, 'lowpass', 320, 950, 0.06 * v);
    sfxTone(ctx, 170, t + 0.05, 0.3, 'sine', 0.045 * v, 310);
  } else if (kind === 'portal') {
    sfxNoise(ctx, t, 0.34, 'bandpass', 420, 2500, 0.05 * v, 1.4);
    sfxTone(ctx, 440, t, 0.28, 'sine', 0.04 * v, 880);
  } else {
    playTone('click');
  }
}
function playFootstepFromSurface(surface, sprint) {
  if (!soundOn) return;
  const ctx = ensureAudio();
  if (!ctx) return;
  const v = Math.max(0, Math.min(1, optSfxVol / 100));
  if (v <= 0) return;
  const t = ctx.currentTime + 0.005;
  const boost = sprint ? 1.25 : 1;
  if (surface === 'tile') {
    sfxNoise(ctx, t, 0.07, 'lowpass', 520, 0, 0.04 * v * boost);
    sfxTone(ctx, 135, t, 0.06, 'sine', 0.025 * v * boost, 90);
  } else {
    sfxNoise(ctx, t, 0.055, 'bandpass', 1700, 0, 0.065 * v * boost, 1.1);
    sfxNoise(ctx, t, 0.03, 'highpass', 3800, 0, 0.03 * v * boost);
  }
}

// Umgebungsklang: Regenprasseln draußen (drinnen stumm), warme
// Kirchenglocke um 12 und 18 Uhr und das zweitönige Martinshorn
// ab 2 Sternen. Alles folgt dem Ton-Schalter und der Effektlautstärke.
let rainNodes = null;
let sirenNodes = null;
let sirenT = 0;
function rainGainTarget() {
  if (!soundOn || menuOpen) return 0;
  if (!rainAudibleFor(weatherState.kind, !!currentInteriorId)) return 0;
  return 0.055 * (Math.max(0, Math.min(1, optSfxVol / 100)));
}
function rainEnsure() {
  if (rainNodes) return rainNodes;
  const ctx = ensureAudio();
  if (!ctx) return null;
  try {
    const src = ctx.createBufferSource();
    src.buffer = noiseBufferFor(ctx);
    src.loop = true;
    const filter = ctx.createBiquadFilter();
    filter.type = 'lowpass';
    filter.frequency.value = 1200;
    const gain = ctx.createGain();
    gain.gain.value = 0;
    src.connect(filter);
    filter.connect(gain);
    gain.connect(ctx.destination);
    src.start();
    rainNodes = { ctx, src, gain, filter };
    return rainNodes;
  } catch { rainNodes = null; return null; }
}
function refreshRainGain() {
  const rn = rainEnsure();
  if (!rn) return;
  try { rn.gain.gain.setTargetAtTime(rainGainTarget(), rn.ctx.currentTime, 0.12); } catch { /* optional */ }
}
function updateRainAudio() { refreshRainGain(); }
function playBell(hour) {
  if (!soundOn) return;
  const ctx = ensureAudio();
  if (!ctx) return;
  const v = Math.max(0, Math.min(1, optSfxVol / 100));
  if (v <= 0) return;
  const strikes = hour === 12 ? [0, 1.4, 2.8] : [0, 1.4];
  const partials = [[196, 0.15, 'sine'], [392, 0.08, 'sine'], [587, 0.045, 'triangle'], [784, 0.02, 'sine']];
  for (const off of strikes) {
    const t0 = ctx.currentTime + 0.02 + off;
    for (const [freq, peak, type] of partials) {
      sfxTone(ctx, freq, t0, 2.6, type, peak * v);
    }
  }
  console.log(`[bell] hour=${hour} strikes=${strikes.length}`);
}
function sirenEnsure() {
  if (sirenNodes) return sirenNodes;
  const ctx = ensureAudio();
  if (!ctx) return null;
  try {
    const osc = ctx.createOscillator();
    osc.type = 'triangle';
    osc.frequency.value = 880;
    const gain = ctx.createGain();
    gain.gain.value = 0;
    osc.connect(gain);
    gain.connect(ctx.destination);
    osc.start();
    sirenNodes = { ctx, osc, gain };
    return sirenNodes;
  } catch { sirenNodes = null; return null; }
}
function updateSirenAudio(dt) {
  const sn = sirenEnsure();
  if (!sn) return;
  const active = soundOn && !menuOpen && wantedClampStars(S.wantedStars) >= 2;
  try {
    if (active) {
      sirenT += Math.max(0, Number(dt) || 0);
      sn.osc.frequency.setTargetAtTime(sirenFreqForT(sirenT), sn.ctx.currentTime, 0.03);
      const v = 0.028 * Math.max(0, Math.min(1, optSfxVol / 100));
      sn.gain.gain.setTargetAtTime(v, sn.ctx.currentTime, 0.09);
    } else {
      sn.gain.gain.setTargetAtTime(0, sn.ctx.currentTime, 0.09);
    }
  } catch { /* optional */ }
}
function refreshSoundscapeGains() {
  refreshRainGain();
  updateSirenAudio(0);
}


// Arbeits-Fluss, Bulli-Express, Bewohner-Wünsche und Heim-Story live
// am Spiel verdrahtet. Der Fluss zählt Stations-Abschlüsse in Folge,
// der Express zahlt für schnelles Abladen, Wünsche laufen nebenher.
let flowStreak = 0;
let flowLastAt = -1;
let expressLoadAt = -1;
let microActive = null;
let microStreak = 0;
let microNextAt = MICRO_CFG.intervalSec;
let microSeq = 0;
let microCardHidden = false;
function storyMult() {
  return storyMultForChapter(S.storyChapter || 0);
}
function flowLevelNow() {
  return flowLevelForStreak(flowStreak);
}
function flowBonusNow() {
  return flowBonusForLevel(flowLevelNow());
}
function flowMultNow() {
  return flowMultForLevel(flowLevelNow());
}
function updateFlowHud() {
  const pill = $('flowPill');
  if (!pill) return;
  const level = flowLevelNow();
  if (flowStreak <= 0 || level <= 1) {
    pill.hidden = true;
    return;
  }
  pill.hidden = false;
  const txt = `FLOW x${level} +${Math.round(flowBonusNow() * 100)}%`;
  if (pill.textContent !== txt) pill.textContent = txt;
}
function showMicroCard() {
  const card = $('microCard');
  if (!card || !microActive || !microActive.def || microCardHidden) return;
  const set = (id, txt) => { const el = $(id); if (el) el.textContent = txt; };
  set('microTitle', `${microActive.name}: ${microActive.def.label}`);
  set('microText', `Station: ${microActive.def.stationLabel}. Erledige sie, dann gibt es ${eur(microActive.def.eur)} und +${microActive.def.ruf} Ruf.`);
  set('microTimer', `${Math.max(0, Math.ceil(microActive.expiresAt - elapsedGlobal))} s`);
  card.hidden = false;
}
function hideMicroCard() {
  const card = $('microCard');
  if (card) card.hidden = true;
}
function spawnMicro(nowSec) {
  const def = microPickFor(microSeq);
  microSeq += 1;
  const name = NAMES[Math.floor(Math.random() * NAMES.length)] || 'Bewohner';
  microActive = { def, name, expiresAt: nowSec + MICRO_CFG.windowSec };
  microCardHidden = false;
  showMicroCard();
  toast(`Bewohner-Wunsch: ${name} braucht ${def.label.toLowerCase()} (${def.stationLabel}).`, 'gold');
  console.log(`[micro] spawned id=${def.id} name=${name} streak=${microStreak}`);
  return microActive;
}
function completeMicroNow() {
  if (!microActive || !microActive.def) return null;
  const def = microActive.def;
  const reward = microRewardFor(def, microStreak);
  S.geld += reward.eur;
  S.ruf = Math.max(0, Math.min(100, Math.round((S.ruf || 0) + reward.ruf)));
  S.zufrieden = Math.min(100, (S.zufrieden || 0) + 2);
  S.microDone = (S.microDone || 0) + 1;
  microStreak += 1;
  const doneName = microActive.name;
  microActive = null;
  microCardHidden = false;
  microNextAt = elapsedGlobal + MICRO_CFG.intervalSec;
  hideMicroCard();
  toast(`Wunsch erfüllt: ${doneName} — ${def.label}. +${eur(reward.eur)} und +${reward.ruf} Ruf${reward.mult > 1 ? ` (Kette x${reward.mult.toFixed(2)})` : ''}.`, 'gold');
  spawnFloater(`+${eur(reward.eur)}`, 'pos');
  playActionSfx('pickup');
  console.log(`[micro] done id=${def.id} eur=${reward.eur} ruf=+${reward.ruf} streak=${microStreak}`);
  return reward;
}
function registerStationDone(stageId, nowSec) {
  const now = Number(nowSec) || 0;
  flowStreak = flowNextStreak(flowStreak, flowLastAt, now, FLOW_CFG.windowSec);
  flowLastAt = now;
  const level = flowLevelNow();
  if (level > (S.flowBest || 0)) S.flowBest = level;
  updateFlowHud();
  if (microActive && microActive.def && stageId === microActive.def.station) {
    completeMicroNow();
  }
  console.log(`[flow] stage=${stageId} streak=${flowStreak} level=${level} bonus=${flowBonusNow()}`);
  return { streak: flowStreak, level, bonus: flowBonusNow() };
}
function storyCtx() {
  return {
    settled: S.settled || 0,
    stations: S.incrStations || 0,
    taxWeeks: S.incrTaxWeeks || 0,
    weekNum: S.weekNum || 1,
    ruf: S.ruf || 0,
    staffTotal: staffTotalCount(),
    careLvl: S.careLvl || 0,
    bulliDeliveries: S.bulliDeliveries || 0,
    grants: S.grants || {},
    incrEarned: S.incrEarned || 0,
    radioHeard: !!S.radioHeard,
    expressDone: S.expressDone || 0,
    flowBest: S.flowBest || 0,
    microDone: S.microDone || 0
  };
}
function checkStory() {
  let ch = Math.max(0, Math.min(15, Math.floor(S.storyChapter || 0)));
  let newly = 0;
  while (ch < 15 && storyConditionFor(ch, storyCtx())) {
    ch += 1;
    newly += 1;
    S.storyChapter = ch;
    const chap = STORY_CHAPTERS[ch - 1];
    if (ch >= 15) {
      toast(`Story Kapitel 15/15: ${chap.name}. Heim-Meister-Prestige aktiv: dauerhaft +15 % Einkommen.`, 'gold');
    } else {
      toast(`Story Kapitel ${ch}/15: ${chap.name}.`, 'gold');
    }
    spawnFloater(`Kapitel ${ch}/15`, 'pos');
    playTone('buy');
    console.log(`[story] chapter=${ch} name=${chap.name} mult=${storyMult().toFixed(2)}`);
  }
  if (newly > 0) saveState();
  return newly;
}
function updateUltimateSystems(dt) {
  const now = elapsedGlobal;
  if (flowStreak > 0 && flowLastAt >= 0 && now - flowLastAt > FLOW_CFG.windowSec) {
    flowStreak = 0;
    flowLastAt = -1;
  }
  updateFlowHud();
  if (!microActive && now >= microNextAt) {
    spawnMicro(now);
  }
  if (microActive) {
    if (now >= microActive.expiresAt) {
      microActive = null;
      microStreak = 0;
      microNextAt = now + MICRO_CFG.intervalSec;
      hideMicroCard();
      toast('Ein Bewohner-Wunsch ist verfallen. Die Kette beginnt neu.', '');
      console.log('[micro] expired streak=0');
    } else {
      showMicroCard();
    }
  }
}
{ // Wunsch-Karte schließen: Wunsch läuft weiter, Karte bleibt zu.
  const mc = $('microCloseBtn');
  if (mc) mc.addEventListener('click', () => { microCardHidden = true; hideMicroCard(); playTone('click'); });
}
window.__asylUltimate = {
  snapshot: () => ({
    flow: { streak: flowStreak, level: flowLevelNow(), bonus: flowBonusNow(), mult: flowMultNow(), best: S.flowBest || 0, windowLeft: flowLastAt >= 0 ? Math.max(0, Math.round(FLOW_CFG.windowSec - (elapsedGlobal - flowLastAt))) : 0 },
    express: { loadedAt: expressLoadAt, done: S.expressDone || 0, deliveries: S.bulliDeliveries || 0, windowSec: EXPRESS_CFG.windowSec, bonusPct: EXPRESS_CFG.bonusPct },
    micro: { active: microActive ? { id: microActive.def.id, label: microActive.def.label, station: microActive.def.station, name: microActive.name, leftSec: Math.max(0, Math.ceil(microActive.expiresAt - elapsedGlobal)) } : null, streak: microStreak, mult: microMultForStreak(microStreak), done: S.microDone || 0, nextInSec: microActive ? 0 : Math.max(0, Math.ceil(microNextAt - elapsedGlobal)) },
    story: { chapter: S.storyChapter || 0, mult: storyMult(), prestige: (S.storyChapter || 0) >= 15, chapters: STORY_CHAPTERS.map((c) => c.name) }
  }),
  stationDone: (stageId) => registerStationDone(stageId || 'register', elapsedGlobal),
  spawnMicro: () => { const m = spawnMicro(elapsedGlobal); return m ? m.def.id : null; },
  completeMicro: () => completeMicroNow(),
  checkStory: () => checkStory()
};

// COMBAT-EXPANSION Test-Hook (Spiegel PS2-Selbsttest).
window.__asylCombat = {
  snapshot: () => ({
    slot: S.weaponSlot, weapon: WEAPON_NAMES[S.weaponSlot],
    owned: WEAPON_NAMES.map((n, idx) => weaponOwned(idx)),
    stamina: Math.round(combatLive.stamina), combo: combatLive.comboIdx,
    guard: combatLive.guard, elektroCharge: S.elektroCharge || 0, ammo: S.ammo,
    boxWins: S.boxWins || 0, boxLosses: S.boxLosses || 0, buys: S.combatBuys || 0,
    geld: S.geld, hp: Math.round(playerHp),
    bout: { active: combatLive.bout.active, mode: combatLive.bout.mode,
      target: combatLive.bout.obj ? (combatLive.bout.obj.userData.fighterKind || 'bewohner') : null }
  }),
  punch: () => { attackWeb(); return window.__asylCombat.snapshot(); },
  guard: (on) => { mouseGuard = !!on; return window.__asylCombat.snapshot(); },
  tick: (dt) => { updateCombat(Math.max(0, Number(dt) || 0)); return window.__asylCombat.snapshot(); },
  startBout: () => { startCombatBout(); return window.__asylCombat.snapshot(); },
  endBout: (won) => { endCombatBout(!!won); return window.__asylCombat.snapshot(); },
  buy: (slot) => { buyCombatWeapon(Number(slot)); return window.__asylCombat.snapshot(); },
  select: (slot) => { selectWeaponSlot(Number(slot)); return window.__asylCombat.snapshot(); }
};
console.log('[combat] hook __asylCombat ready');

// Landkreis-Förderung: drei Stufen mit Antrag im Shop. Sobald eine
// Stufe läuft, wirkt sie sofort auf Einkommen und Steuerlast.
function grantMult() { return grantMultFor(S.grants); }
function grantTaxFactor() { return grantTaxFactorFor(S.grants); }
function staffTotalCount() {
  let n = 0;
  for (const id of STAFF_IDS) n += Math.max(0, Math.min(3, Math.floor((S.staff && S.staff[id]) || 0)));
  return n;
}
function grantCtx() {
  return {
    ruf: S.ruf || 0,
    tasks: S.incrStations || 0,
    weekTasks: S.weekTasksDone || 0,
    staffTotal: staffTotalCount(),
    milestones: milestoneCountForMask(S.milestoneMask)
  };
}
function tryClaimGrant(id) {
  const def = grantDefFor(id);
  if (!def) return false;
  if (!S.grants) S.grants = { g1: false, g2: false, g3: false };
  if (S.grants[id]) { toast(`${def.name} ist schon aktiv.`, ''); return false; }
  if (!grantEligibleFor(id, grantCtx())) {
    toast(`${def.name} noch gesperrt: Ruf mindestens ${def.reqRuf} nötig.`, 'bad');
    playTone('bad');
    return false;
  }
  S.grants[id] = true;
  toast(`Landkreis: ${def.name} bewilligt (${def.effectText}).`, 'gold');
  rewardSparkles(16);
  spawnFloater(def.short, 'pos');
  playActionSfx('shop');
  console.log(`[grant] claimed id=${id} mult=${grantMult().toFixed(3)} tax=${grantTaxFactor().toFixed(2)} ruf=${S.ruf}`);
  saveState();
  updateHUD();
  return true;
}
const grantButtons = new Map();
function buildGrantButtons(shop) {
  const head = document.createElement('button');
  head.type = 'button';
  head.disabled = true;
  head.innerHTML = '<b>Landkreis-Förderung</b><span>Drei Stufen über Ruf, Aufgaben, Personal und Meilensteine</span><span class="lvl"></span><span class="cost"></span>';
  shop.appendChild(head);
  for (const def of GRANT_DEFS) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.innerHTML = `<b>${def.name}</b><span>${def.effectText}</span><span class="lvl"></span><span class="cost"></span>`;
    btn.addEventListener('click', () => tryClaimGrant(def.id));
    shop.appendChild(btn);
    grantButtons.set(def.id, btn);
  }
}
function renderGrantButtons() {
  const ctx = grantCtx();
  for (const def of GRANT_DEFS) {
    const btn = grantButtons.get(def.id);
    if (!btn) continue;
    const claimed = !!(S.grants && S.grants[def.id]);
    const ok = grantEligibleFor(def.id, ctx);
    btn.disabled = claimed || !ok;
    const lvlEl = btn.querySelector('.lvl');
    if (lvlEl) setText(lvlEl, `glvl-${def.id}`, claimed ? 'aktiv' : `Ruf ${ctx.ruf}/${def.reqRuf}`);
    const costEl = btn.querySelector('.cost');
    const need = def.id === 'g1' ? '3 Aufgaben' : def.id === 'g2' ? '2 Personal' : '5 Meilensteine';
    if (costEl) setText(costEl, `gcost-${def.id}`, claimed ? 'läuft' : ok ? 'gratis beantragen' : `braucht ${need}`);
  }
}
// Heim-Bulli-Ausbau im Shop, direkt am fahrbaren Bulli verdrahtet.
const bulliShopButtons = new Map();
function buyBulliUpgrade(kind) {
  const def = BULLI_UPGRADE_DEFS[kind];
  if (!def) return false;
  const lv = bulliLvOf(kind, S);
  const cost = bulliUpgradeCostFor(kind, lv);
  if (cost === null) { toast(`${def.name} ist schon auf MAX.`, 'bad'); return false; }
  if (S.geld < cost) { toast(`Nicht genug Geld für ${def.name} (${eur(cost)}).`, 'bad'); playTone('bad'); return false; }
  S.geld -= cost;
  S[def.field] = lv + 1;
  clampState();
  syncBulliMesh();
  let detail = '';
  if (kind === 'cargo') detail = `Jetzt ${bulliCargoCapForLv(lv + 1)} Kisten${lv + 1 >= 2 ? ', Lieferwert +15 %' : ''}.`;
  else if (kind === 'tank') detail = `Jetzt ${bulliFuelCapForLv(lv + 1)} Tank, Verbrauch -${def.savePct[lv + 1]} %.`;
  else detail = `Jetzt +${def.speedPct[lv + 1]} % Tempo.`;
  toast(`${def.name} Stufe ${lv + 1}/3 gekauft. ${detail}`, 'gold');
  rewardSparkles(14);
  spawnFloater(`-${eur(cost)}`, 'neg');
  playActionSfx('shop');
  console.log(`[bulli-upgrade] kind=${kind} lv=${lv + 1} cost=${cost} geld=${S.geld}`);
  saveState();
  updateHUD();
  return true;
}
function buildBulliShopButtons(shop) {
  const head = document.createElement('button');
  head.type = 'button';
  head.disabled = true;
  head.innerHTML = '<b>Heim-Bulli — Ausbau</b><span>Kofferraum, Tank und Turbo am Bulli vor der Halle</span><span class="lvl"></span><span class="cost"></span>';
  shop.appendChild(head);
  for (const kind of ['cargo', 'tank', 'turbo']) {
    const def = BULLI_UPGRADE_DEFS[kind];
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.innerHTML = `<b>${def.name}</b><span></span><span class="lvl"></span><span class="cost"></span>`;
    btn.addEventListener('click', () => buyBulliUpgrade(kind));
    shop.appendChild(btn);
    bulliShopButtons.set(kind, btn);
  }
}
function renderBulliShopButtons() {
  for (const kind of ['cargo', 'tank', 'turbo']) {
    const def = BULLI_UPGRADE_DEFS[kind];
    const btn = bulliShopButtons.get(kind);
    if (!btn) continue;
    const lv = bulliLvOf(kind, S);
    const cost = bulliUpgradeCostFor(kind, lv);
    btn.disabled = cost === null || S.geld < cost;
    const spans = btn.querySelectorAll('span');
    if (spans[0]) {
      const d = kind === 'cargo'
        ? `${bulliCargoCapForLv(lv)} Kisten${lv >= 2 ? ' · Lieferwert +15 %' : ''}`
        : kind === 'tank'
          ? `${bulliFuelCapForLv(lv)} Tank · Verbrauch -${def.savePct[lv]} %`
          : `+${def.speedPct[lv]} % Tempo`;
      if (spans[0].textContent !== d) spans[0].textContent = d;
    }
    const lvlEl = btn.querySelector('.lvl');
    if (lvlEl) setText(lvlEl, `blvl-${kind}`, `Stufe ${lv}/3`);
    const costEl = btn.querySelector('.cost');
    if (costEl) setText(costEl, `bcost-${kind}`, cost === null ? 'MAX' : eur(cost));
  }
}
// Heim-Ausbau im Shop: vier einmalige Bauten mit Dauerwirkung und
// sichtbaren Props. Dazu das Gesucht-System der Polizei weiter unten.
function facilityPassivePerMin() { return facilityPassivePerMinFor(S.facilities); }
function facilityTaxFactor() { return facilityTaxFactorFor(S.facilities); }
function facilityNeedFactor() { return facilityNeedFactorFor(S.facilities); }
function facilityRufCap() { return facilityRufCapFor(S.facilities); }
function facilityOwned(id) { return facilityOwnedFor(S.facilities, id); }
const facilityTimers = { ruf: 0, wallboxFullToasted: false };
function buildFacilityProps() {
  const props = {};
  { // Solardach: geneigte Platten über der Halle mit Schild an der Südwand
    const g = new THREE.Group();
    for (const dx of [-3.6, 0, 3.6]) {
      const panel = box(g, 3.1, 0.09, 2.1, 0x1d3f6e, dx, 2.9, -2.0);
      panel.rotation.x = -0.32;
      const sheen = box(g, 2.8, 0.03, 0.7, 0x4a7fc9, dx, 3.02, -1.55);
      sheen.rotation.x = -0.32;
      sheen.castShadow = false;
    }
    box(g, 0.16, 1.4, 0.16, 0x6b4f2a, -3.4, 2.05, -0.9);
    box(g, 0.16, 1.4, 0.16, 0x6b4f2a, 3.4, 2.05, -0.9);
    const sign = makeSign('SOLARDACH', 2.6, 0.65);
    sign.position.set(0, FLOOR_Y + 2.0, 8.36);
    g.add(sign);
    g.visible = false;
    scene.add(g);
    props.solardach = g;
  }
  { // Sprachkurs-Raum: Lerninsel in der Beratungszone mit Schultafel
    const g = new THREE.Group();
    box(g, 2.4, 0.09, 1.1, 0x8a6a3d, 9, FLOOR_Y + 0.78, 2.7);
    box(g, 0.12, 0.75, 0.12, 0x6b4f2a, 8.0, FLOOR_Y + 0.38, 2.3);
    box(g, 0.12, 0.75, 0.12, 0x6b4f2a, 10.0, FLOOR_Y + 0.38, 3.1);
    box(g, 2.2, 1.1, 0.06, 0xf2f0e4, 9, FLOOR_Y + 1.55, 1.95);
    for (const [sx, sz] of [[8.3, 3.6], [9.7, 3.6], [8.3, 1.9], [9.7, 1.9]]) {
      cyl(g, 0.24, 0.24, 0.5, 0xb23a2e, sx, FLOOR_Y + 0.25, sz);
    }
    const sign = makeSign('SPRACHKURS', 2.6, 0.65);
    sign.position.set(9, FLOOR_Y + 2.35, 2.2);
    g.add(sign);
    g.visible = false;
    scene.add(g);
    props.sprachkurs = g;
  }
  { // Gemeinschaftsgarten: Hochbeete mit Jungpflanzen vor der Halle
    const g = new THREE.Group();
    for (const bx of [-8.5, -5.5, -2.5]) {
      box(g, 2.6, 0.28, 1.1, 0x5a4632, bx, 0.14, 11.8);
      box(g, 2.7, 0.09, 1.2, 0x7a5a35, bx, 0.03, 11.8);
      for (const off of [-0.8, 0, 0.8]) {
        const sprout = new THREE.Mesh(new THREE.ConeGeometry(0.22, 0.5, 8), mat(0x5d8a3c));
        sprout.position.set(bx + off, 0.5, 11.8);
        sprout.castShadow = true;
        g.add(sprout);
        cyl(g, 0.06, 0.08, 0.3, 0x4d6b3c, bx + off, 0.3, 11.55);
      }
    }
    const sign = makeSign('GARTEN', 2.2, 0.55);
    sign.position.set(-5.5, 1.05, 12.55);
    g.add(sign);
    box(g, 0.1, 0.8, 0.1, 0x6b4f2a, -6.6, 0.55, 12.55);
    box(g, 0.1, 0.8, 0.1, 0x6b4f2a, -4.4, 0.55, 12.55);
    g.visible = false;
    scene.add(g);
    props.garten = g;
  }
  { // Heim-Wallbox: Ladesäule am Hallenparkplatz mit Leuchte und Kabelring
    const g = new THREE.Group();
    box(g, 0.5, 1.2, 0.38, 0x3c4148, 8.4, 0.6, 12.4);
    box(g, 0.56, 0.12, 0.44, 0x2a9d8f, 8.4, 1.24, 12.4);
    const lamp = new THREE.Mesh(new THREE.SphereGeometry(0.09, 12, 10), new THREE.MeshBasicMaterial({ color: 0x7dff9a }));
    lamp.position.set(8.4, 1.42, 12.4);
    g.add(lamp);
    const cable = new THREE.Mesh(new THREE.TorusGeometry(0.27, 0.05, 10, 24), mat(0x22242a));
    cable.position.set(8.4, 0.75, 12.62);
    g.add(cable);
    const sign = makeSign('WALLBOX', 1.7, 0.42);
    sign.position.set(8.4, 1.75, 12.45);
    sign.rotation.y = 0.3;
    g.add(sign);
    g.visible = false;
    scene.add(g);
    props.wallbox = g;
  }
  return props;
}
const facilityProps = buildFacilityProps();
function syncFacilityProps() {
  for (const d of FACILITY_DEFS) {
    if (facilityProps[d.id]) facilityProps[d.id].visible = facilityOwned(d.id);
  }
}
function buyFacility(id) {
  const def = facilityDefFor(id);
  if (!def) { toast('Unbekannter Ausbau.', 'bad'); return false; }
  if (!S.facilities) S.facilities = { solardach: false, sprachkurs: false, garten: false, wallbox: false };
  if (S.facilities[def.id]) { toast(`${def.name} ist schon gebaut.`, 'bad'); return false; }
  if (S.geld < def.cost) { toast(`Nicht genug Geld für ${def.name} (${eur(def.cost)}).`, 'bad'); playTone('bad'); return false; }
  S.geld -= def.cost;
  S.facilities[def.id] = true;
  clampState();
  syncFacilityProps();
  toast(`${def.name} gebaut: ${def.desc}.`, 'gold');
  spawnFloater(def.name, 'pos');
  rewardSparkles(22);
  playActionSfx('shop');
  playTone('buy');
  console.log(`[facility] bought id=${def.id} cost=${def.cost} geld=${S.geld} passive=${facilityPassivePerMin()}/min`);
  saveState();
  updateHUD();
  return true;
}
const facilityButtons = new Map();
function buildFacilityButtons(shop) {
  const head = document.createElement('button');
  head.type = 'button';
  head.disabled = true;
  head.innerHTML = '<b>Heim-Ausbau</b><span>Vier Bauten am Heim · einmal kaufen, Wirkung läuft weiter</span><span class="lvl"></span><span class="cost"></span>';
  shop.appendChild(head);
  for (const def of FACILITY_DEFS) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.innerHTML = `<b>${def.name}</b><span>${def.desc}</span><span class="lvl"></span><span class="cost"></span>`;
    btn.addEventListener('click', () => buyFacility(def.id));
    shop.appendChild(btn);
    facilityButtons.set(def.id, btn);
  }
}
function renderFacilityButtons() {
  for (const def of FACILITY_DEFS) {
    const btn = facilityButtons.get(def.id);
    if (!btn) continue;
    const owned = facilityOwned(def.id);
    btn.disabled = owned || S.geld < def.cost;
    btn.classList.toggle('ownedFacility', owned);
    const lvlEl = btn.querySelector('.lvl');
    if (lvlEl) setText(lvlEl, `flvl-${def.id}`, owned ? 'gebaut' : 'einmalig');
    const costEl = btn.querySelector('.cost');
    if (costEl) setText(costEl, `fcost-${def.id}`, owned ? `läuft · +${def.passivePerMin} €/min` : eur(def.cost));
  }
}
function updateFacilities(dt) {
  const step = Math.max(0, Number(dt) || 0);
  if (step <= 0) return;
  if (facilityOwned('sprachkurs')) {
    facilityTimers.ruf += step;
    const cap = facilityRufCap();
    while (facilityTimers.ruf >= 20) {
      facilityTimers.ruf -= 20;
      if (S.ruf < cap) {
        S.ruf = Math.min(cap, S.ruf + 1);
        console.log(`[facility] sprachkurs ruf tick ruf=${S.ruf} cap=${cap}`);
      }
    }
  }
  if (facilityOwned('wallbox')) {
    const cap = bulliFuelCapForLv(S.bulliTankLv);
    const parked = !B.driving && Math.abs(B.speed || 0) < 0.1 && bulliNearPark(B);
    const before = B.fuel;
    const after = wallboxFuelStep(B.fuel, cap, true, parked, step);
    if (after !== before) {
      B.fuel = after;
      S.bulliFuel = after;
      if (after >= cap && !facilityTimers.wallboxFullToasted) {
        facilityTimers.wallboxFullToasted = true;
        toast('Heim-Wallbox: Bulli ist wieder vollgetankt.', 'gold');
      }
    }
    if (after < cap - 0.5) facilityTimers.wallboxFullToasted = false;
  }
}
syncFacilityProps();
// Gesucht-System: drei Stufen, die bei Fehlverhalten steigen und
// in Ruhe wieder fallen. Zahlen und sauber zahlen am Amt, sonst droht
// bei drei Sternen die Festnahme mit Rücksetzung zur Anmeldung.
let wantedGraceUntil = 0;
let recklessCoolUntil = 0;
const WANTED_REASON_LABEL = {
  schuss: 'Schuss mit Treffer',
  luftschuss: 'Luftschuss-Serie (4 in 30 Sekunden)',
  sprengung: 'Sprengung',
  raserei: 'Raserei mit Kollision',
  roulette: 'Roulette-Raufelei',
  polizei: 'Festnahme',
  hook: 'Polizeimeldung'
};
function wantedStarsNow() { return wantedClampStars(S.wantedStars); }
function wantedFineNow() { return wantedFineForStars(S.wantedStars); }
function wantedNearOffice() {
  if (currentInteriorId) return false;
  const px = B.driving ? B.x : player.position.x;
  const pz = B.driving ? B.z : player.position.z;
  const desk = STATIONS.desk;
  const pol = STATIONS.police;
  return Math.hypot(px - desk.spotX, pz - desk.spotZ) <= 2.8
    || Math.hypot(px - pol.spotX, pz - pol.spotZ) <= 2.8;
}
function wantedRaise(reason) {
  const label = WANTED_REASON_LABEL[reason] || 'Fehlverhalten';
  if (wantedStarsNow() >= 3) {
    caughtByPolice(reason);
    return wantedStarsNow();
  }
  S.wantedStars = wantedStarsNow() + 1;
  S.wantedCalmT = 0;
  if (S.wantedStars >= 3) wantedGraceUntil = elapsedGlobal + 5;
  const fine = wantedFineNow();
  toast(`${label}! Ordnungsamt/Polizei: gesucht ${wantedStarsText(S.wantedStars)} – Buße ${eur(fine)} an der Anmeldung zahlen oder ruhig bleiben (1 Stern verfällt nach 35 s, 2 Sterne sinken nach 45 s auf 1).${S.wantedStars >= 3 ? ' Bei 3 Sternen droht die Festnahme!' : ''}`, 'bad');
  playTone('bad');
  console.log(`[wanted] raise reason=${reason} stars=${S.wantedStars} fine=${fine} geld=${S.geld}`);
  saveState();
  updateHUD();
  updateSirenAudio(0);
  return S.wantedStars;
}
function recklessNotice() {
  if (elapsedGlobal < recklessCoolUntil) return false;
  recklessCoolUntil = elapsedGlobal + 4;
  wantedRaise('raserei');
  return true;
}
function payWantedFine(source) {
  const stars = wantedStarsNow();
  if (stars <= 0) {
    toast('Du bist nicht gesucht. Keine offene Buße.', '');
    return false;
  }
  if (source !== 'hook' && !wantedNearOffice()) {
    toast('Buße zahlen geht an der Anmeldung oder im Polizeibüro in der Halle.', 'bad');
    playTone('bad');
    return false;
  }
  const fine = wantedFineForStars(stars);
  if (S.geld < fine) {
    toast(`Buße ${eur(fine)} – Geld reicht nicht (${eur(S.geld)}).`, 'bad');
    playTone('bad');
    return false;
  }
  S.geld -= fine;
  S.wantedStars = 0;
  S.wantedCalmT = 0;
  toast(`Buße ${eur(fine)} sauber gezahlt. Wieder ohne Stern unterwegs.`, 'gold');
  spawnFloater(`−${eur(fine)}`, 'neg');
  rewardSparkles(14);
  playTone('ok');
  console.log(`[wanted] fine paid source=${source || 'amt'} stars_was=${stars} fine=${fine} geld=${S.geld}`);
  saveState();
  updateHUD();
  updateSirenAudio(0);
  return true;
}
function caughtByPolice(reason) {
  if (wantedStarsNow() <= 0) return false;
  const fine = WANTED_CFG.caughtFine;
  const rest = Math.max(0, fine - Math.max(0, S.geld));
  S.geld = Math.max(0, S.geld - fine);
  if (rest > 0) {
    if (!Array.isArray(S.penalties)) S.penalties = [];
    S.penalties.push({ name: 'Polizei-Buße', amount: rest, kind: 'wanted' });
  }
  S.ruf = Math.max(0, Math.min(100, S.ruf + WANTED_CFG.caughtRuf));
  S.wantedStars = 0;
  S.wantedCalmT = 0;
  if (channel) channel = null;
  if (paperChannel) paperChannel = null;
  potatoPeeling = false;
  player.position.set(STATIONS.desk.spotX, FLOOR_Y, STATIONS.desk.spotZ);
  viewYaw = Math.PI;
  viewPitch = 0;
  toast(`Erwischt! Polizei: ${eur(fine)} Buße, Ruf ${WANTED_CFG.caughtRuf}, zurück an der Anmeldung.`, 'bad');
  spawnFloater(`−${eur(fine)}`, 'neg');
  playTone('bad');
  rewardSparkles(10);
  console.log(`[wanted] caught reason=${reason || 'polizei'} fine=${fine} rest=${rest} ruf=${S.ruf} geld=${S.geld}`);
  saveState();
  updateHUD();
  updateSirenAudio(0);
  return true;
}
function checkWantedCaught() {
  if (wantedStarsNow() < 3) return false;
  if (elapsedGlobal < wantedGraceUntil) return false;
  const px = B.driving ? B.x : player.position.x;
  const pz = B.driving ? B.z : player.position.z;
  for (const c of trafficCars) {
    if (c.state.kind === 'police' && Math.hypot(px - c.state.x, pz - c.state.z) < 6) {
      return caughtByPolice('polizei');
    }
  }
  if (taxOfficerActor && taxOfficerActor.visible
    && Math.hypot(px - taxOfficerActor.position.x, pz - taxOfficerActor.position.z) < 5) {
    return caughtByPolice('polizei');
  }
  return false;
}
function updateWantedHud() {
  const pill = $('wantedPill');
  if (!pill) return;
  const stars = wantedStarsNow();
  pill.hidden = stars <= 0;
  if (stars <= 0) return;
  pill.className = `chip wanted w${stars}`;
  const starEl = $('wantedStars');
  if (starEl) setText(starEl, 'wantedStars', wantedStarsText(stars));
  const fineEl = $('wantedFine');
  const fine = wantedFineForStars(stars);
  if (fineEl) setText(fineEl, 'wantedFine', `Buße ${eur(fine)}`);
  const btn = $('wantedPayBtn');
  if (btn) {
    btn.disabled = !wantedNearOffice();
    const label = `Buße zahlen ${eur(fine)}`;
    if (btn.textContent !== label) btn.textContent = label;
    btn.title = btn.disabled ? 'An der Anmeldung oder im Polizeibüro zahlen' : 'Buße jetzt sauber zahlen';
  }
}
function updateWanted(dt) {
  const before = wantedStarsNow();
  if (before > 0) {
    const nx = wantedDecayStep(before, S.wantedCalmT || 0, dt);
    S.wantedCalmT = nx.calmT;
    if (nx.stars !== before) {
      S.wantedStars = nx.stars;
      if (nx.stars > 0) toast(`Ruhig geblieben: nur noch ${wantedStarsText(nx.stars)} gesucht.`, '');
      else toast('Gesucht erledigt – keine offene Buße mehr.', 'ok');
      console.log(`[wanted] decay stars=${before}->${nx.stars}`);
    }
  }
  checkWantedCaught();
  updateSirenAudio(dt);
  updateWantedHud();
}
{
  const payBtn = $('wantedPayBtn');
  if (payBtn) payBtn.addEventListener('click', () => payWantedFine('button'));
}

// Tageskonto: Einnahmen und Ausgaben je Spieltag, Abschlusskarte am
// Tagesende. Verlauf (letzte 7 Tage) bleibt im Browser gespeichert.
const LEDGER_KEY = 'asylheim-ledger-v1';
let ledger = null;
let ledgerHideTimer = null;
function ensureLedger(syncDay) {
  if (!ledger) {
    ledger = { day: 1, earned: 0, spent: 0, rufStart: 70, history: [] };
    try {
      const raw = JSON.parse(localStorage.getItem(LEDGER_KEY) || 'null');
      if (raw && typeof raw === 'object') {
        ledger.day = Math.max(1, Math.floor(Number(raw.day) || 1));
        ledger.earned = Math.max(0, Math.floor(Number(raw.earned) || 0));
        ledger.spent = Math.max(0, Math.floor(Number(raw.spent) || 0));
        ledger.rufStart = Math.round(Number(raw.rufStart) || 70);
        ledger.history = Array.isArray(raw.history) ? raw.history.filter((h) => h && typeof h.netto === 'number').slice(-7) : [];
      }
    } catch { /* neues Tageskonto */ }
  }
  const dayNow = Math.max(1, Math.floor(S.dayNum || 1));
  if (syncDay !== false && ledger.day !== dayNow) {
    ledger.day = dayNow;
    ledger.earned = 0;
    ledger.spent = 0;
    ledger.rufStart = S.ruf || 70;
  }
  return ledger;
}
function saveLedger() {
  if (!ledger) return;
  try { localStorage.setItem(LEDGER_KEY, JSON.stringify(ledger)); } catch { /* optional */ }
}
function ledgerTrackDelta(delta) {
  const d = Math.floor(Number(delta) || 0);
  if (d === 0) return;
  const lg = ensureLedger(true);
  if (d > 0) lg.earned += d;
  else lg.spent += -d;
}
function showLedgerCard(entry) {
  const card = $('ledgerCard');
  if (!card) return;
  const set = (id, txt) => { const el = $(id); if (el) el.textContent = txt; };
  set('lgDay', `Tag ${entry.day}`);
  set('lgEarned', eur(entry.earned));
  set('lgSpent', eur(entry.spent));
  set('lgNetto', `${entry.netto >= 0 ? '+' : '-'}${eur(Math.abs(entry.netto))}`);
  set('lgRufTrend', entry.rufTrend > 0 ? `+${entry.rufTrend}` : String(entry.rufTrend));
  set('lgGrants', entry.foerderung);
  card.hidden = false;
  if (ledgerHideTimer) clearTimeout(ledgerHideTimer);
  ledgerHideTimer = setTimeout(() => { card.hidden = true; }, 10000);
}
function finalizeLedgerDay() {
  const lg = ensureLedger(false);
  const entry = ledgerMakeEntry({
    day: lg.day, earned: lg.earned, spent: lg.spent,
    rufStart: lg.rufStart, rufNow: S.ruf || 0, grants: S.grants
  });
  lg.history.push(entry);
  lg.history = lg.history.slice(-7);
  lg.day = Math.max(1, Math.floor(S.dayNum || 1));
  lg.earned = 0;
  lg.spent = 0;
  lg.rufStart = S.ruf || 0;
  saveLedger();
  showLedgerCard(entry);
  console.log(`[ledger] day=${entry.day} earned=${entry.earned} spent=${entry.spent} netto=${entry.netto} ruf_trend=${entry.rufTrend} foerderung=${entry.foerderung}`);
  toast(`Tageskonto Tag ${entry.day}: Netto ${entry.netto >= 0 ? '+' : '-'}${eur(Math.abs(entry.netto))}, Ruf ${entry.rufTrend > 0 ? '+' : ''}${entry.rufTrend}.`, entry.netto >= 0 ? 'gold' : 'bad');
  return entry;
}
{
  const lgClose = $('ledgerCloseBtn');
  if (lgClose) lgClose.addEventListener('click', () => {
    const c = $('ledgerCard');
    if (c) c.hidden = true;
    playTone('click');
  });
}
window.__asylRadio = {
  snapshot: () => ({
    mode: radioMode,
    station: radioStationName(radioMode),
    banner: radioBannerText(radioMode),
    gain: radioModeGainFor(radioMode, soundOn, optMusicVol),
    stations: RADIO_STATIONS.map((s) => s.name)
  }),
  cycle: () => cycleRadio(),
  setMode: (m) => { const r = setRadioMode(m); showRadioToast(); return r; }
};
window.__asylGrants = {
  snapshot: () => {
    const lg = ensureLedger(false);
    return {
      grants: { ...(S.grants || {}) },
      eligible: { g1: grantEligibleFor('g1', grantCtx()), g2: grantEligibleFor('g2', grantCtx()), g3: grantEligibleFor('g3', grantCtx()) },
      mult: grantMult(),
      taxFactor: grantTaxFactor(),
      ledger: { day: lg.day, earned: lg.earned, spent: lg.spent, history: lg.history.map((h) => ({ ...h })) }
    };
  },
  claim: (id) => tryClaimGrant(id),
  finalizeDay: () => finalizeLedgerDay()
};
window.__asylBulliUpgrades = {
  snapshot: () => ({
    cargoLv: bulliLvOf('cargo', S),
    tankLv: bulliLvOf('tank', S),
    turboLv: bulliLvOf('turbo', S),
    cargoCap: bulliCargoCapForLv(bulliLvOf('cargo', S)),
    fuelCap: bulliFuelCapForLv(bulliLvOf('tank', S)),
    cargoValue: bulliCargoValueForLv(bulliLvOf('cargo', S)),
    speedFactor: bulliSpeedFactorForLv(bulliLvOf('turbo', S)),
    fuelFactor: bulliFuelUseFactorForLv(bulliLvOf('tank', S))
  }),
  buy: (kind) => buyBulliUpgrade(kind)
};


function clampState() {
  S.geld = Math.max(0, Math.floor(S.geld));
  S.essen = Math.max(0, Math.min(S.maxEssen || 10, Math.floor(S.essen)));
  S.hygiene = Math.max(0, Math.min(S.maxHygiene || 10, Math.floor(S.hygiene)));
  S.zufrieden = Math.max(0, Math.min(100, Math.round(S.zufrieden)));
  S.ruf = Math.max(0, Math.min(100, Math.round(S.ruf ?? 70)));
  S.privHausStufe = Math.max(0, Math.min(3, Math.floor(S.privHausStufe || 0)));
  S.privAutoStufe = Math.max(0, Math.min(3, Math.floor(S.privAutoStufe || 0)));
  S.privSchaden = Math.max(0, Math.floor(S.privSchaden || 0));
  S.stressStatus = Math.max(0, Math.min(3, Math.floor(S.stressStatus || 0)));
  S.entzugTimer = Math.max(0, Number(S.entzugTimer) || 0);
  subClampState(); // Substanz (Chunk 1)
  razorClampState(); // Razor (Chunk 2)
  S.seminarActive = !!S.seminarActive;
  S.seminarCheckins = Math.max(0, Math.floor(S.seminarCheckins || 0));
  S.dayNum = Math.max(1, Math.floor(S.dayNum || 1));
  S.ammo = Math.max(0, Math.min(MAG_SIZE, Math.floor(S.ammo || 0)));
  S.elektroCharge = Math.max(0, Math.min(100, Math.floor(Number(S.elektroCharge) || 0))); // COMBAT-EXPANSION
  S.boxWins = Math.max(0, Math.floor(S.boxWins || 0));
  S.boxLosses = Math.max(0, Math.floor(S.boxLosses || 0));
  S.combatBuys = Math.max(0, Math.floor(S.combatBuys || 0));
  S.weaponSlot = Math.max(0, Math.min(7, Math.floor(S.weaponSlot || 0)));
  if (!weaponOwned(S.weaponSlot)) S.weaponSlot = 0;
  S.bulliCargoLv = Math.max(0, Math.min(3, Math.floor(S.bulliCargoLv || 0)));
  S.bulliTankLv = Math.max(0, Math.min(3, Math.floor(S.bulliTankLv || 0)));
  S.bulliTurboLv = Math.max(0, Math.min(3, Math.floor(S.bulliTurboLv || 0)));
  if (!S.grants || typeof S.grants !== 'object') S.grants = { g1: false, g2: false, g3: false };
  S.wantedStars = wantedClampStars(S.wantedStars);
  S.wantedCalmT = Math.max(0, Number(S.wantedCalmT) || 0);
  S.mobMood = Number.isFinite(Number(S.mobMood)) ? Math.max(0, Math.min(100, Number(S.mobMood))) : 0;
  if (!S.mobGrudge || typeof S.mobGrudge !== 'object' || Array.isArray(S.mobGrudge)) S.mobGrudge = {};
  if (!Array.isArray(S.mobMembers)) S.mobMembers = [];
  S.mobChain = Math.max(0, Math.min(12, Math.floor(Number(S.mobChain) || 0)));
  S.mobHotT = Number.isFinite(Number(S.mobHotT)) ? Math.max(0, Math.min(999, Number(S.mobHotT))) : 999;
  if (!S.facilities || typeof S.facilities !== 'object') S.facilities = { solardach: false, sprachkurs: false, garten: false, wallbox: false };
  for (const d of FACILITY_DEFS) S.facilities[d.id] = !!S.facilities[d.id];
  S.bulliFuel = Math.max(0, Math.min(bulliFuelCapForLv(S.bulliTankLv), Number(S.bulliFuel ?? 70)));
  S.bulliCargo = Math.max(0, Math.min(bulliCargoCapForLv(S.bulliCargoLv), Math.floor(S.bulliCargo || 0)));
  if (!S.needs || typeof S.needs !== 'object') S.needs = defaultNeeds();
  for (const d of NEED_DEFS) {
    const v = Number(S.needs[d.id]);
    S.needs[d.id] = Number.isFinite(v) ? Math.max(0, Math.min(100, v)) : defaultNeeds()[d.id];
  }
  const eb = Number(S.essenceBonus) || 0;
  S.essenceBonus = Math.max(-0.9, Math.min(0.6, eb));
  normalizeBedArsonState(); // Feature d-beds: Bett-Brand immer gueltig
}

function applyEffects(origFx) {
  if (!origFx) return 0;
  const fx = { ...origFx };
  let bookedCredit = 0;
  if (hasSkill('w2') && typeof fx.zufrieden === 'number' && fx.zufrieden < 0) fx.zufrieden = Math.ceil(fx.zufrieden * 0.75);
  if (hasSkill('e3') && typeof fx.geld === 'number' && fx.geld < 0) fx.geld = Math.ceil(fx.geld * 0.75);
  if (typeof fx.geld === 'number') {
    if (fx.geld < 0 && S.geld + fx.geld < 0) {
      bookedCredit = -(S.geld + fx.geld);
      if (!Array.isArray(S.penalties)) S.penalties = [];
      S.penalties.push({ name: 'Event-Kredit', amount: bookedCredit, kind: 'kredit' });
      S.geld = 0;
    } else {
      S.geld += fx.geld > 0 ? Math.round(fx.geld * milestoneMult() * grantMult()) : fx.geld;
    }
  }
  if (typeof fx.essen === 'number') S.essen += fx.essen;
  if (typeof fx.hygiene === 'number') S.hygiene += fx.hygiene;
  if (typeof fx.zufrieden === 'number') S.zufrieden += fx.zufrieden;
  clampState();
  return bookedCredit;
}

function restoreSettledPeople() {
  settledPeople.length = 0;
  taxResidents = [];
  const count = Math.min(S.settled || 0, capacity());
  for (let i = 0; i < count; i++) {
    const p = makePerson(SHIRT[i % SHIRT.length], SKIN[i % SKIN.length]);
    const slot = BED_SLOTS[i];
    p.position.set(slot[0], FLOOR_Y, slot[1] + 1.55);
    p.rotation.y = Math.PI;
    scene.add(p);
    settledPeople.push(p);
    const saved = (S.taxPapers || [])[i];
    const entry = saved && saved.name ? { ...makeTaxEntry(saved.name), ...saved } : makeTaxEntry(NAMES[i % NAMES.length]);
    if (!['offen', 'fehlerhaft', 'erledigt'].includes(entry.paper)) entry.paper = 'offen';
    entry.prog = Math.max(0, Math.min(100, entry.prog || 0));
    entry.caregiver = -1;
    entry.careWait = entry.careWait || 0;
    entry.errIn = entry.errIn > 0 ? entry.errIn : complaintErrIn(true);
    entry.complaints = entry.complaints || 0;
    taxResidents.push(entry);
  }
  S.settled = settledPeople.length;
  S.taxPapers = taxResidents;
}

function restoreComplaints() {
  complaints.length = 0;
  const restoredPerEntry = new Map();
  for (const saved of (S.activeComplaints || [])) {
    if (!saved || typeof saved.name !== 'string') continue;
    let entry = null;
    for (const e of taxResidents) {
      if (e.name !== saved.name) continue;
      if ((e.complaints || 0) > (restoredPerEntry.get(e) || 0)) { entry = e; break; }
    }
    if (!entry) entry = taxResidents.find((e) => e.name === saved.name) || null;
    if (!entry) continue;
    complaints.push({ entry, name: entry.name, anzeige: !!saved.anzeige });
    restoredPerEntry.set(entry, (restoredPerEntry.get(entry) || 0) + 1);
  }
}

let goalLeft = GOAL_SECONDS;
let goalKey = '';
function goalIdentity() {
  if (resident && resident.state === 'waiting') return `stage:${resident.name}:${resident.stageIdx}`;
  if (resident && resident.state === 'walking') return `walk:${resident.name}:${resident.stageIdx}`;
  if (settledPeople.length >= capacity()) return 'full';
  return 'next';
}
function updateGoalTimer(dt) {
  const key = goalIdentity();
  if (key !== goalKey) {
    goalKey = key;
    goalLeft = GOAL_SECONDS;
    return;
  }
  if (channel || paperChannel) return; // channel lock: the timer pauses while working
  goalLeft -= dt;
  if (goalLeft <= 0) goalLeft = GOAL_SECONDS;
}

function currentObjective() {
  if (tanzActive) {
    return `Musik und Tanz in der Halle: Schritt ${tanzStep + 1}/3 (${tanzStepText(tanzStep)}) · zum Mittelpunkt · noch ${fmtWeekSecs(Math.max(0, TANZ_WINDOW - tanzTimer))}`;
  }
  if (resident && resident.state === 'walking') {
    return `${resident.name} geht zur Station: ${STATIONS[STAGES[resident.stageIdx].station].label} · noch ${fmtWeekSecs(goalLeft)}`;
  }
  if (resident && resident.state === 'waiting') {
    const stage = STAGES[resident.stageIdx];
    let extra = '';
    if (stage.resource && S[stage.resource] <= 0) {
      extra = stage.resource === 'essen' ? ' — Küche produziert gerade Essen.' : ' — Dusche produziert gerade Hygiene.';
    }
    if (channel) extra = ' — läuft …';
    return `Jetzt: ${stage.label} für ${resident.name} (${STATIONS[stage.station].label})${extra} · noch ${fmtWeekSecs(goalLeft)}`;
  }
  if (settledPeople.length >= capacity()) return `Heim voll. Kaufe unten ein weiteres Bett. · noch ${fmtWeekSecs(goalLeft)}`;
  return `Gleich kommt der nächste Bewohner am Eingang an. · noch ${fmtWeekSecs(goalLeft)}`;
}

function updateHUD() {
  trackEarned();
  clampState();
  setText(elMoney, 'money', eur(S.geld));
  setText(elFood, 'food', `Essen ${S.essen}/${S.maxEssen || 10}`);
  setText(elHygiene, 'hygiene', `Hygiene ${S.hygiene}/${S.maxHygiene || 10}`);
  if (elKot) {
    elKot.style.display = S.kotActive ? '' : 'none';
    setText(elKot, 'kot', 'KOT: ' + kotPileCount());
  }
  ensureBedArsonChip(); // Feature d-beds
  const elBed = $('resBedArson');
  if (elBed) {
    const burningNow = bedBurningCount();
    const showBed = (S.bedXp || 0) > 0 || burningNow > 0;
    elBed.style.display = showBed ? '' : 'none';
    if (showBed) {
      setText(elBed, 'bedArson', burningNow > 0
        ? 'Brandstifter Lv' + bedLevelForXp(S.bedXp || 0) + ' · Bettbrand: ' + burningNow
        : 'Brandstifter Lv' + bedLevelForXp(S.bedXp || 0) + ' · ' + (S.bedXp || 0) + ' XP · Auftrag ' + (S.bedQuest || 0) + '/3');
      elBed.title = 'Betten anzünden: E halten am Bett. Ausgebrannt = Reparatur 20 EUR und weniger Einnahmen.';
    }
  }
  ensureSubstanceChip(); // Substanz (Chunk 1): Pegel/Kippen-Chip
  const elSub = $('resSubstance');
  if (elSub) {
    const peg = Math.round(S.alkPeg || 0);
    const showSub = peg > 0 || (S.hangoverT || 0) > 0 || (S.smokeT || 0) > 0 || (S.zigStock || 0) > 0;
    elSub.style.display = showSub ? '' : 'none';
    if (showSub) {
      const stgSub = subStageForPeg(peg);
      const extra = (S.smokeChain || 0) >= 8 ? ' · Finger gelb' : (subCoughPauseT > 0 ? ' · Hustenanfall' : '');
      setText(elSub, 'substance', peg > 0
        ? `Pegel ${peg}% ${subStageName(stgSub)} · Kippen ×${S.zigStock || 0}${extra}`
        : `Kater ${Math.ceil(S.hangoverT || 0)} s · Kippen ×${S.zigStock || 0}${extra}`);
      elSub.style.borderLeftColor = stgSub >= 3 ? '#e0483c' : stgSub === 2 ? '#e08a24' : '#c9a227';
      elSub.title = 'Alkoholpegel (Abbau 2,5/s) und Kippen-Vorrat. Trinken/Rauchen im Inventar.';
    }
  }
  ensureRazorChip(); // Razor (Chunk 2): Schnitte/Blutung/Zittern-Chip
  const elRaz = $('resRazor');
  if (elRaz) {
    const showRaz = (S.razorCuts || 0) > 0 || (S.razorBleedStacks || 0) > 0 || (S.razorTremor || 0) > 0;
    elRaz.style.display = showRaz ? '' : 'none';
    if (showRaz) {
      setText(elRaz, 'razor', (S.razorBleedStacks || 0) > 0
        ? `Schnitte ×${S.razorCuts} · Blut ${Math.ceil(S.razorBleedT || 0)} s · Zittern ${Math.round((S.razorTremor || 0) * 100)}%`
        : `Schnitte ×${S.razorCuts} · Zittern ${Math.round((S.razorTremor || 0) * 100)}% · Narben ${S.razorScar || 0}`);
      elRaz.title = 'Rasiermesser (X halten): −6 HP, Blutung 8 s. Verband stoppt, Dusche wäscht die Spur.';
    }
  }
  setText(elResidents, 'residents', `Bewohner ${settledPeople.length}/${capacity()}`);
  setText(elHappy, 'happy', `Zufrieden ${S.zufrieden}%`);
  setText(elTax, 'tax', `Steuer ${fmtWeekSecs(S.weekLeft)} (W${S.weekNum})`);
  const rufPct = Math.round((rufFactor() - 1) * 100);
  setText(elRuf, 'ruf', `Ruf ${S.ruf} (${rufPct >= 0 ? '+' : ''}${rufPct}% Auszahlung)`);
  elRuf.title = 'Ruf beeinflusst die Aufnahme-Auszahlung: Ruf 0 = −40 %, Ruf 50 = ±0 %, Ruf 100 = +40 %.';
  if (elWealth) {
    const wTxt = `Wohlstand ${eur(privWohlstand())}${S.seminarActive ? ` · Seminar ${S.seminarCheckins}/${SEMINAR_TAGE}` : ''}`;
    setText(elWealth, 'wealth', wTxt);
    elWealth.title = `Privathaus ${PRIV_HAUS_NAME[S.privHausStufe || 0]} · Auto ${PRIV_AUTO_NAME[S.privAutoStufe || 0]} · Schaden ${eur(S.privSchaden || 0)}${S.stressStatus ? ` · ${STRESS_NAME[S.stressStatus]}` : ''} · Überfall heute ${Math.round(raubPctFuer(privWohlstand()))}%`;
  }
  const elSkill = $('resSkill');
  if (elSkill) setText(elSkill, 'skill', `Skill ${S.skillPoints || 0}`);
  const elPassive = $('resPassive');
  if (elPassive) setText(elPassive, 'passive', `Passiv +${Math.round(staffPassivePerMin())} €/min · x${milestoneMult().toFixed(2)}`);
  ensureEssenceChip();
  updateMobPanel(); // GTA-MOB HUD-Leiste (dynamisch, versteckt bei Ruhe)
  const elEssenceChip = $('resEssence');
  if (elEssenceChip) {
    setText(elEssenceChip, 'essenceChip', `Essence ${essenceStars().toFixed(1)}*`);
    elEssenceChip.title = 'Essence-App: Landkreis-Bewertung aus der Bedarfs-Pyramide. Ab 4.2* Wochenbonus, unter 2.5* Landkreis-Strafe.';
  }
  const esig = essencePanelSignature();
  if (esig !== essencePanelSig) {
    essencePanelSig = esig;
    renderEssencePanel();
  }
  setText(elObjective, 'objective', stinkyObjective());
  const taxSummaryEl = $('taxSummary');
  if (taxSummaryEl) {
    const extraBits = [];
    if (S.potatoActive) extraBits.push(`Kartoffeln ${S.potatoPeeled}/${S.potatoTotal}`);
    if (S.peelerLv > 0) extraBits.push(`Schäler Lv${S.peelerLv}`);
    if (S.eisencodeActive) extraBits.push(`Eisencode ${fmtWeekSecs(S.eisencodeLeft)}`);
    extraBits.push(`Passiv +${Math.round(staffPassivePerMin())} €/min`);
    extraBits.push(`Meilensteine ${milestoneCountForMask(S.milestoneMask)}/10 (x${milestoneMult().toFixed(2)})`);
    setText(taxSummaryEl, 'taxSummary',
      `Nächste Prüfung in ${fmtWeekSecs(S.weekLeft)} · Woche ${S.weekNum} · Betreuer ${S.careLvl} · Fehler ${complaints.length} · Strafen ${S.penalties.length}${extraBits.length ? ' · ' + extraBits.join(' · ') : ''}`);
  }
  const sig = taxPanelSignature();
  if (sig !== taxPanelSig) {
    taxPanelSig = sig;
    renderTaxPanel();
  }
  const ssig = skillSignature();
  if (ssig !== skillPanelSig) {
    skillPanelSig = ssig;
    renderSkills();
  }
  const isig = invSignature();
  if (isig !== invPanelSig) {
    invPanelSig = isig;
    renderInventory();
  }

  elProgressWrap.hidden = !(channel || paperChannel || potatoPeeling || seminarChannel || tanzActive);
  if (potatoPeeling) elProgressBar.style.width = `${Math.round(potatoProg * 100)}%`;
  else if (channel) elProgressBar.style.width = `${Math.round((channel.progress / channel.duration) * 100)}%`;
  else if (paperChannel) elProgressBar.style.width = `${Math.round(paperChannel.entry.prog)}%`;
  else if (seminarChannel) elProgressBar.style.width = `${Math.round((seminarChannel.progress / seminarChannel.duration) * 100)}%`;
  else if (tanzActive) elProgressBar.style.width = `${Math.round((tanzStep / 3) * 100)}%`;
  updateEisencodeBadge();

  let label = 'Aktion';
  let hint = 'E / Tippen';
  let cls = '';
  if (roulette.scuffle) {
    label = 'Abwehr!';
    hint = `${roulette.scuffle.taps}/${roulette.scuffle.need} – E tippen!`;
    cls = 'ready';
  } else if (S.demenzActive && demenzNearHermann()) {
    label = 'Hermann zurueckbringen';
    hint = 'E – innerhalb von 20 s';
    cls = 'ready';
  } else if (S.demenzActive) {
    label = 'Hermann verlaufen';
    hint = 'HERMANN HAT SICH VERLAUFEN';
    cls = 'waiting';
  } else if (comicActive) {
    label = 'Codebeutel …';
    hint = 'kurz warten';
    cls = 'waiting';
  } else if (potatoPeeling) {
    label = 'Kartoffeln schälen …';
    hint = `${S.potatoPeeled}/${S.potatoTotal} · ${Math.round(potatoProg * 100)}%`;
    cls = 'waiting';
  } else if (rouletteNearTable() && !paperChannel && !channel) {
    label = 'Roulette';
    hint = `${rouletteBetLabel(roulette.bet)} ${eur(rouletteStake())} – E = drehen`;
    cls = 'ready';
  } else if (tanzActive && distTo(player, TANZ_X, TANZ_Z) <= 2.8 && !paperChannel && !channel) {
    label = `Tanz ${tanzStep + 1}/3`;
    hint = tanzStepText(tanzStep);
    cls = 'ready';
  } else if (paperChannel) {
    label = 'Papiere läuft …';
    hint = `${paperChannel.entry.name} ${Math.round(paperChannel.entry.prog)}%`;
    cls = 'waiting';
  } else if (channel && channel.by === 'player') {
    label = 'Läuft …';
    hint = `${Math.round((channel.progress / channel.duration) * 100)}%`;
    cls = 'waiting';
  } else if (synActive && nearSynagogue()) {
    label = 'Vertreiben';
    hint = S.eisencodeActive ? `Eisencode ${fmtWeekSecs(S.eisencodeLeft)} · E halten` : 'E halten';
    cls = 'ready';
  } else if (typeof anyStinky === 'function' && anyStinky() && distTo(player, STATIONS.shower.x, STATIONS.shower.z) <= 2.7) {
    label = 'Abspritzen';
    hint = 'Gartenschlauch';
    cls = 'ready';
  } else if (seminarChannel) {
    label = 'Seminar läuft …';
    hint = `${Math.round((seminarChannel.progress / seminarChannel.duration) * 100)}%`;
    cls = 'waiting';
  } else if (nearPrivSpot()) {
    const spot = nearPrivSpot();
    label = spot.kind === 'haus' ? 'Zuhause' : 'Privatauto';
    hint = spot.hint;
    cls = 'ready';
  } else if (williPanelIsOpen()) { // INTEGRATION: Laden/Bout/Willi-Hinweise vor dem Bett-Hinweis
    label = 'Waffenladen';
    hint = 'X oder E an Willi = schließen · Kauf über Buttons';
    cls = 'ready';
  } else if (combatLive.bout.active) {
    label = combatLive.bout.mode === 'knife' ? 'Messerduell' : 'Boxkampf';
    hint = 'F schlägt · Shift Guard · Alt ausweichen · E am Ring = aufgeben';
    cls = 'ready';
  } else if (!channel && !paperChannel && distTo(player, WILLI_POS.x, WILLI_POS.z) <= 2.6) {
    label = 'Waffen-Willi';
    hint = 'E = Laden öffnen/schließen (X schließt)';
    cls = 'ready';
  } else if (!channel && !paperChannel && bedContextHint()) { // Feature d-beds: Bett-Kontext
    const bh = bedContextHint();
    label = bh.label;
    hint = bh.hint;
    cls = 'ready';
  } else if (!channel && !paperChannel && distTo(player, RING_POS.x, RING_POS.z) <= 2.4) { // INTEGRATION: Ring-Hinweis hinter dem Bett-Hinweis (Ueberlappungsstreifen am Westbett tut Betten)
    label = 'Boxring';
    hint = 'E = Kampf starten (Waffe 1, 2 oder 6)';
    cls = 'ready';
  } else if (kotNearIndex() >= 0 && !channel && !paperChannel) {
    label = 'Wegwischen';
    hint = 'E - KOT: ' + kotPileCount();
    cls = 'ready';
  } else if (typeof canPlayerAct === 'function' && canPlayerAct()) {
    label = 'Machen';
    hint = STAGES[resident.stageIdx].label;
    cls = 'ready';
  } else if (typeof nearestPaperEntry === 'function' && nearestPaperEntry()) {
    label = 'Papiere machen';
    hint = nearestPaperEntry().name;
    cls = 'ready';
  } else if (resident && resident.state === 'waiting') {
    label = 'Station';
    hint = STATIONS[STAGES[resident.stageIdx].station].label;
    cls = 'waiting';
  }
  setText(elInteractLabel, 'intLabel', label);
  setText(elInteractHint, 'intHint', hint);
  elInteractBtn.className = cls;

  for (const u of UPGRADES) {
    const btn = shopButtons.get(u.id);
    if (!btn) continue;
    const lvl = S[u.id];
    const maxed = lvl >= u.max;
    const cost = upgradeCost(u);
    btn.disabled = maxed || S.geld < cost;
    const costEl = btn.querySelector('.cost');
    if (costEl) setText(costEl, `cost-${u.id}`, maxed ? 'MAX' : eur(cost));
    const lvlEl = btn.querySelector('.lvl');
    if (lvlEl) setText(lvlEl, `lvl-${u.id}`, maxed ? '' : `Stufe ${lvl + 1}`);
  }
  checkMilestones();
  checkStory();
  renderStaffPanel();
  renderBulliShopButtons();
  renderGrantButtons();
  renderFacilityButtons();
  updateWantedHud();
  renderWeaponBar();
  renderRoulettePanel();
  renderRouletteBadge();

  refreshWealthButtons();
}
// Resident flow and task channel
function distTo(obj, x, z) {
  return Math.hypot(obj.position.x - x, obj.position.z - z);
}

function opacityRingFor(stageId) {
  for (const [id, ring] of Object.entries(stationRings)) {
    ring.visible = id === stageId;
  }
}

function canPlayerAct() {
  if (!resident || resident.state !== 'waiting' || channel) return false;
  const stage = STAGES[resident.stageIdx];
  const spot = stationSpotFor(stage, resident);
  const st = STATIONS[stage.station];
  return distTo(player, spot.x, spot.z) <= 2.0 || distTo(player, st.x, st.z) <= 2.7;
}

function setStinky(obj, on) {
  if (!obj || !obj.userData || !obj.userData.stinkMarker) return;
  obj.userData.stinkMarker.visible = on;
  obj.userData.stinky = on;
}

function stinkyPeople() {
  const pool = [...settledPeople];
  if (resident) pool.push(resident.obj);
  return pool.filter((p) => p.userData.stinky);
}

function countStinky() {
  return stinkyPeople().length;
}

function anyStinky() {
  return countStinky() > 0;
}

function makePeopleStinky(n) {
  const pool = [...settledPeople];
  if (resident) pool.push(resident.obj);
  if (!pool.length) return;
  for (let i = pool.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    [pool[i], pool[j]] = [pool[j], pool[i]];
  }
  for (const p of pool.slice(0, Math.min(n, pool.length))) setStinky(p, true);
}

function stinkyObjective() {
  const base = currentObjective();
  const westePrefix = westeActive && westeObj
    ? `SPRENGWESTE: ${westeName} - ${Math.max(0, Math.ceil(westeCountdown))}s! Weg oder mit E aus 2 m Nähe entschärfen (50 %). `
    : '';
  const n = countStinky();
  const dirtyPrefix = S.playerDirtyTimer > 0
    ? `Beschmutzt! Duschen (${Math.ceil(S.playerDirtyTimer)}s) – Arbeit langsamer. `
    : '';
  const rSpot = rouletteSpot();
  const roulettePrefix = roulette.active && rSpot
    ? `Illegales Roulette ${rSpot.label} (${Math.round(rouletteSpotDist())} m) – melden oder spielen. `
    : '';
  const kotPrefix = S.kotActive
    ? 'TOILETTE VERSTOPFT! KOT: ' + kotPileCount() + ' im Flur - mit E wegwischen. '
    : '';
  const taxPrefix = (S.eisencodeActive && synActive)
    ? `Herr Eisencode: ${fmtWeekSecs(S.eisencodeLeft)} – Eindringlinge ohne Gewalt vertreiben (Besen + Knoblauch, E halten). `
    : S.potatoActive
      ? `Schälpflicht: ${S.potatoPeeled}/${S.potatoTotal} Kartoffeln in der Küche (E halten, Lohn 0,03 €). `
      : S.mustHireCare
        ? 'Pflicht: Betreuer einstellen (Shop). '
        : S.weekLeft <= 20
          ? `Steuerprüfung in ${Math.ceil(S.weekLeft)}s – Papiere erledigen! `
          : '';
  const body = n > 0
    ? `Es stinkt! ${n} Bewohner an der Dusche mit dem Gartenschlauch abspritzen (E). ${base}`
    : base;
  return westePrefix + kotPrefix + dirtyPrefix + roulettePrefix + taxPrefix + body;
}

function tryHoseClean() {
  const st = STATIONS.shower;
  if (distTo(player, st.x, st.z) > 2.7) return false;
  const pool = stinkyPeople();
  if (!pool.length) return false;
  pool.sort((a, b) =>
    distTo(player, a.position.x, a.position.z) - distTo(player, b.position.x, b.position.z));
  setStinky(pool[0], false);
  S.zufrieden += 2;
  S.hygiene += 1;
  boostNeeds({ sauberkeit: 8 });
  toast('Mit dem Gartenschlauch abgespritzt. Er stinkt nicht mehr!', 'ok');
  spawnFloater('Sauber!', 'info');
  playActionSfx('cleaning');
  saveState();
  return true;
}

function channelSpeedFactor(by) {
  let factor = 1;
  if (by === 'helper') factor = 1 + S.helperLvl * 0.6;
  else if (by === 'robot') factor = 1.6 + S.robotLvl * 0.8;
  // Beschmutzt und Entzug verlangsamen den Spieler.
  if (by === 'player' && S.playerDirtyTimer > 0) factor *= 0.6;
  if (by === 'player' && withdrawalActive()) factor *= 0.7;
  return factor;
}

function tryStartChannel(by, actor, silent = false) {
  if (channel || !resident || resident.state !== 'waiting') return false;
  const stage = STAGES[resident.stageIdx];
  if (stage.resource && S[stage.resource] <= 0) {
    if (!silent) {
      toast(stage.resource === 'essen' ? 'Kein Essen da. Die Küche produziert nach.' : 'Kein Hygiene-Set da. Die Dusche produziert nach.', 'bad');
    }
    return false;
  }
  channel = {
    by,
    actor,
    stageIdx: resident.stageIdx,
    progress: 0,
    duration: stage.time / channelSpeedFactor(by)
  };
  return true;
}

function playerInteract() {
  if (westeTryDefuse()) return;
  if (rouletteScuffleTapOnInteract()) return;
  if (williPanelIsOpen()) { // INTEGRATION: offener Waffenladen blockiert Welt-E (kein Doppeltrigger)
    if (tryWaffenStandInteract()) return; // E an Willi schliesst den Laden wieder
    toast('Waffenladen ist offen: X oder E an Willi schliesst ihn. Kaufen über die Buttons im Panel.', '');
    return;
  }
  if (currentInteriorId && !B.driving) {
    if (portalFadeBusy) return;
    if (nearInteriorExit()) { fadePortal(() => exitInteriorNow()); return; }
    if (interiorServiceInteract()) return;
    return;
  }
  if (B.driving) {
    if (parkInteract() || doorwayInteract()) return;
    toast('Bulli: E wirkt an Tankstelle und am Hallenparkplatz. F steigt aus, H hupt.', '');
    return;
  }
  if (resident) facePlayerTurn(resident.obj);
  {
    const doorDef = nearestDoorway(player.position.x, player.position.z, 2.6);
    if (doorDef) { fadePortal(() => enterInteriorNow(doorDef.id)); return; }
  }
  if (rouletteNearTable() && !paperChannel && !channel && !potatoPeeling && !comicActive) { rouletteSpin(); return; }
  if (tanzActive && !paperChannel && !channel && distTo(player, TANZ_X, TANZ_Z) <= 2.8) {
    tanzAdvance('cross');
    return;
  }
  if (paperChannel) {
    paperChannel = null;
    toast('Papierarbeit abgebrochen.', 'bad');
    updateHUD();
    return;
  }
  if (potatoPeeling || comicActive) return;
  if (channel) return;
  if (tryDemenzInteract()) return;
  if (tryKotClean()) return;
  if (tryBedArsonInteract()) return; // Feature d-beds: Betten anzuenden/loeschen/reparieren
  if (tryWaffenStandInteract()) return; // COMBAT-EXPANSION: Waffen-Willi (E) (INTEGRATION: hinter Betten/Tueren, vor Leichen)
  if (tryCombatRingInteract()) return; // COMBAT-EXPANSION: Boxring (E)
  if (tryCorpseInteract()) return;
  if (!S.hasGarlic && distTo(player, STATIONS.kitchen.spotX, STATIONS.kitchen.spotZ) <= 2.4) {
    S.hasGarlic = true;
    invSyncTools();
    toast('Knoblauchzehe aufgenommen (Küche) – Taste 5: Stink-Hieb im Nahkampf.', 'ok');
    playTone('ok');
    saveState();
    updateWeaponView();
    renderWeaponBar();
    updateHUD();
    return;
  }
  if (!S.hasBroom && nearWorkshop()) {
    S.hasBroom = true;
    invSyncTools();
    toast('Besen aufgenommen (Werkstatt) – gegen Eindringlinge.', 'ok');
    playTone('ok');
    saveState();
    updateHUD();
    return;
  }
  if (S.potatoActive && nearKitchen()) { potatoPeeling = true; return; }
  if (tryHoseClean()) return;
  if (privHausInteract()) return;
  if (wantedStarsNow() > 0 && wantedNearOffice()) { payWantedFine('amt'); return; }
  if (canPlayerAct()) { tryStartChannel('player', player); return; }
  const entry = typeof nearestPaperEntry === 'function' ? nearestPaperEntry() : null;
  if (entry) startPlayerPaperWork(entry);
}

function completeCurrentStage() {
  const stage = STAGES[channel.stageIdx];
  S.weekTasksDone = (S.weekTasksDone || 0) + 1;
  S.incrStations = (S.incrStations || 0) + 1;
  if (stage.resource) S[stage.resource] -= 1;
  if (stage.id === 'food' || stage.id === 'shower' || stage.id === 'counsel') S.zufrieden += 1;
  // Bedarfs-Pyramide: passende Station fuellt ihre Beduerfnisse.
  if (stage.id === 'food') boostNeeds({ essen: 30, anerkennung: 5 });
  else if (stage.id === 'shower') boostNeeds({ sauberkeit: 30, anerkennung: 4 });
  else if (stage.id === 'counsel') boostNeeds({ anerkennung: 18, privat: 6, ruhe: 4 });
  else if (stage.id === 'bed') boostNeeds({ schlaf: 28, privat: 12, ruhe: 6 });
  else if (stage.id === 'register') boostNeeds({ anerkennung: 8, privat: 4 });
  registerStationDone(stage.id, elapsedGlobal);
  channel = null;
  clampState();
  { const sk = actionSfxForStage(stage.id); if (sk) playActionSfx(sk); }
  resident.stageIdx += 1;
  resident.waitToasted = false;

  if (resident.stageIdx >= STAGES.length) {
    settleResident();
    return;
  }
  const next = STAGES[resident.stageIdx];
  const spot = stationSpotFor(next, resident);
  resident.tx = spot.x;
  resident.tz = spot.z;
  resident.state = 'walking';
  toast(`${stage.label} fertig. Weiter: ${next.label}.`);
  saveState();
  updateHUD();
}

const settledMovers = [];

function settleResident() {
  const pay = Math.max(0, payoutForResident() - 2 * bedBurntCount()); // Feature d-beds: ausgebrannte Betten zahlen nicht voll
  S.geld += pay;
  S.residentsDone += 1;
  S.incrDeliveries = (S.incrDeliveries || 0) + 1;
  S.skillPoints += 1 + (hasSkill('w5') ? 1 : 0);
  S.zufrieden += 3 + (hasSkill('w1') ? 3 : 0);
  boostNeeds({ anerkennung: 6, privat: 4 });
  clampState();
  const done = resident;
  settledPeople.push(done.obj);
  taxResidents.push(done.tax || makeTaxEntry(done.name));
  S.taxPapers = taxResidents;
  S.settled = settledPeople.length;
  const slot = BED_SLOTS[Math.min(done.bedIndex, BED_SLOTS.length - 1)];
  settledMovers.push({ obj: done.obj, tx: slot[0], tz: slot[1] + 1.55 });
  resident = null;
  spawnTimer = 3.0;
  toast(`Beratung fertig: +${eur(pay)} für ${done.name}.`, 'gold');
  rewardSparkles(20);
  spawnFloater(`+${eur(pay)}`, 'pos');
  playTone('coin');
  saveState();
  updateHUD();
}

function cancelChannel(silent = false) {
  if (!channel) return;
  channel = null;
  if (!silent) toast('Aufgabe abgebrochen. Geh näher an die Station.', 'bad');
  updateHUD();
}

function updateChannel(dt) {
  if (!channel) return;
  if (!resident || resident.state !== 'waiting') {
    channel = null;
    return;
  }
  if (channel.by === 'player') {
    const stage = STAGES[channel.stageIdx];
    const spot = stationSpotFor(stage, resident);
    if (distTo(player, spot.x, spot.z) > 2.4) {
      cancelChannel();
      return;
    }
  }
  channel.progress += dt * withdrawalFactorWeb() * subChannelFactor() * razorChannelFactor() * subCoughFactorWeb();
  if (channel.progress >= channel.duration) completeCurrentStage();
}
function spawnResident() {
  if (resident || settledPeople.length >= capacity()) return;
  const name = NAMES[Math.floor(Math.random() * NAMES.length)];
  const obj = makePerson(
    SHIRT[Math.floor(Math.random() * SHIRT.length)],
    SKIN[Math.floor(Math.random() * SKIN.length)]
  );
  obj.position.set(0, FLOOR_Y, 9.3);
  obj.rotation.y = Math.PI;
  scene.add(obj);
  const spot = stationSpotFor(STAGES[0], { bedIndex: settledPeople.length });
  resident = {
    obj,
    name,
    stageIdx: 0,
    state: 'walking',
    tx: spot.x,
    tz: spot.z,
    bedIndex: settledPeople.length,
    waitToasted: false,
    tax: makeTaxEntry(name)
  };
  toast(`Ankunft: ${name} ist da. Bitte zur Anmeldung.`);
  updateHUD();
}

function updateResident(dt, elapsed) {
  for (let i = settledMovers.length - 1; i >= 0; i--) {
    const m = settledMovers[i];
    if (moveTowards(m.obj, m.tx, m.tz, dt, 2.2)) settledMovers.splice(i, 1);
  }

  if (!resident) {
    targetMarker.visible = false;
    opacityRingFor(null);
    spawnTimer -= dt;
    if (spawnTimer <= 0) spawnResident();
    return;
  }

  const stage = STAGES[resident.stageIdx];
  if (resident.state === 'walking') {
    opacityRingFor(null);
    targetMarker.visible = false;
    if (moveTowards(resident.obj, resident.tx, resident.tz, dt, 2.35)) {
      resident.state = 'waiting';
    }
  } else {
    animateActor(resident.obj, dt, false);
    opacityRingFor(stage.station);
    targetMarker.visible = true;
    targetMarker.position.set(
      resident.obj.position.x,
      FLOOR_Y + 2.65 + Math.sin(elapsed * 3.2) * 0.12,
      resident.obj.position.z
    );
    targetMarker.rotation.y += dt * 1.8;
  }
}

// ---- Chunk C2: dementer Bewohner Hermann (Web-Spiegel von PS2) ---
// Hermann ist der erste eingezogene Siedler (settledPeople[0], kein
// neuer Typ/Mesh). Er verlaeuft sich zu einer falschen Station,
// laeuft Slalom, bleibt stehen und ruft. E in 2 m bringt ihn in
// 20 s zurueck (+6 Ruf); sonst Beschwerde + Ruf -4. Keine normale
// Stationsarbeit in der Phase (er ist settled, laeuft nicht im
// STAGES-Fluss). Sprengweste (C1) hat Vorrang: optionale Kopplung
// ueber global gesetzte Flags bzw. den laufenden Synagogen-Einsatz.
function demenzHermannObj() {
  const obj = settledPeople.length ? settledPeople[0] : null;
  if (obj) obj.userData.hermann = true;
  return obj;
}
function demenzNearHermann() {
  const obj = demenzHermannObj();
  return !!obj && !(obj.userData && obj.userData.dead)
    && distTo(player, obj.position.x, obj.position.z) <= 2.0;
}
function demenzPickWrongSpot() {
  const spots = [
    { x: STATIONS.desk.spotX, z: STATIONS.desk.spotZ },
    { x: STATIONS.kitchen.spotX, z: STATIONS.kitchen.spotZ },
    { x: STATIONS.shower.spotX, z: STATIONS.shower.spotZ },
    { x: STATIONS.office.spotX, z: STATIONS.office.spotZ },
    { x: STATIONS.workshop.spotX, z: STATIONS.workshop.spotZ },
    { x: STATIONS.entrance.spotX, z: STATIONS.entrance.spotZ }
  ];
  let idx = Math.floor(Math.random() * spots.length);
  const obj = demenzHermannObj();
  if (obj) {
    for (let k = 0; k < spots.length; k++) {
      const s = spots[idx];
      if (Math.hypot(s.x - obj.position.x, s.z - obj.position.z) > 2.5) break;
      idx = (idx + 1) % spots.length;
    }
  }
  demenzTx = spots[idx].x;
  demenzTz = spots[idx].z;
}
function demenzWesteBlockiert() {
  if (typeof westeAktiv !== 'undefined' && westeAktiv) return true;
  if (typeof sprengwesteAktiv !== 'undefined' && sprengwesteAktiv) return true;
  if (typeof westeActive !== 'undefined' && westeActive) return true;
  if (S && S.westeActive) return true;
  return !!synActive;
}
let demenzFailStreakWeb = 0; // Chunk 3 (P1-7): Fehlschlaege ohne Hilfe in Folge (Erfolg loescht)
let demenzKotDelayDoneWeb = false; // Chunk 3: Kot-Verkoettung je Fall einmal
function demenzEnd(ok) {
  S.demenzActive = false;
  S.demenzLeft = 0;
  S.demenzPhase = 0;
  demenzStandT = 0;
  demenzShoutT = 0;
  S.demenzNext = DEMENZ_MIN_SEK + Math.random() * DEMENZ_SPREAD_SEK;
  const obj = demenzHermannObj();
  if (obj && !(obj.userData && obj.userData.dead)) {
    const slot = BED_SLOTS[0];
    settledMovers.push({ obj, tx: slot[0], tz: slot[1] + 1.55 });
  }
  if (ok) {
    demenzFailStreakWeb = 0; // Hilfe loescht die Kette
    S.ruf = Math.max(0, Math.min(100, S.ruf + 6));
    toast('HERMANN WIEDER DA – Hermann ist zurueck an seinem Bett.', 'ok');
    spawnFloater('+6 Ruf', 'pos');
    playTone('ok');
    console.log(`[demenz] demenz_ok ruf=${S.ruf}`);
    saveState();
  }
}
function demenzFail() {
  const entry = taxResidents.length ? taxResidents[0] : null;
  demenzEnd(false);
  demenzFailStreakWeb += 1; // Chunk 3 (P1-7): -4 Basis, je weiterem Fenster -2 extra
  S.ruf = Math.max(0, Math.min(100, S.ruf - (4 + 2 * (demenzFailStreakWeb - 1))));
  toast('HERMANN STEHT IM FLUR UND SINGT – Beschwerde, Ruf \u22124.', 'bad');
  playTone('bad');
  console.log(`[demenz] demenz_fail ruf=${S.ruf} streak=${demenzFailStreakWeb}`);
  if (entry && typeof addComplaintFor === 'function') {
    try { addComplaintFor(entry); } catch { /* Beschwerde optional */ }
  } else {
    complaints.push({ entry: entry || null, name: 'Hermann', anzeige: false });
  }
  saveState();
}
function tryDemenzInteract() {
  if (!S.demenzActive) return false;
  const obj = demenzHermannObj();
  if (!obj || (obj.userData && obj.userData.dead)) return false;
  if (distTo(player, obj.position.x, obj.position.z) > 2.0) return false;
  demenzEnd(true);
  updateHUD();
  return true;
}
function updateDemenz(dt, elapsed) {
  const obj = demenzHermannObj();
  if (S.demenzActive) {
    if (!obj || (obj.userData && obj.userData.dead)) {
      // Hermann gerade settled/weg: sauber abbrechen, keine Strafe.
      S.demenzActive = false;
      S.demenzPhase = 0;
      S.demenzNext = DEMENZ_MIN_SEK;
      return;
    }
    S.demenzLeft -= dt;
    if (S.demenzLeft <= 0) { demenzFail(); return; }
    if (S.demenzPhase === 2) {
      demenzStandT -= dt;
      demenzShoutT -= dt;
      if (demenzShoutT <= 0) {
        demenzShoutT = 2;
        toast(Math.random() < 0.5
          ? 'Hermann: \u201eWO IST DIE K\u00dcCHE?"'
          : 'Hermann: \u201eBIN ICH HIER RICHTIG?"', 'info');
      }
      if (demenzStandT <= 0) {
        S.demenzPhase = 1;
        demenzPickWrongSpot();
      }
      return;
    }
    const wigX = Math.sin(elapsed * 2.1) * 0.7;
    const wigZ = Math.cos(elapsed * 1.7) * 0.7;
    if (moveTowards(obj, demenzTx + wigX, demenzTz + wigZ, dt, 2.0)) {
      S.demenzPhase = 2;
      demenzStandT = 4;
      demenzShoutT = 0;
      toast('Hermann steht ratlos: \u201eWO IST DIE K\u00dcCHE?"', 'info');
    }
    return;
  }
  if (!obj || (obj.userData && obj.userData.dead)) return;
  if (settledPeople.length < 2) return; // erst ab 2 eingezogenen Bewohnern
  S.demenzNext -= dt;
  if (S.demenzNext > 0) return;
  if (demenzWesteBlockiert()) { S.demenzNext = 5; return; }
  // Chunk 3: Kot im Flur - Hermann zeigt erst auf den Haufen, Start +10 s.
  let kotPileWeb = null;
  if (S.kotActive && Array.isArray(S.kotPiles) && S.kotPiles.length) {
    let bd = Infinity;
    for (const p of S.kotPiles) {
      const d = Math.hypot(p.x - obj.position.x, p.z - obj.position.z);
      if (d < bd) { bd = d; kotPileWeb = p; }
    }
  }
  if (kotPileWeb && !demenzKotDelayDoneWeb) {
    demenzKotDelayDoneWeb = true;
    toast('Hermann: \u201eWO IST DIE KÜCHE?“ – zeigt auf den Haufen. Demenz-Start +10 Sekunden.', 'info');
    console.log('[demenz] kot delay pile x=' + kotPileWeb.x.toFixed(1) + ' z=' + kotPileWeb.z.toFixed(1));
    S.demenzNext = 10;
    return;
  }
  S.demenzActive = true;
  S.demenzLeft = DEMENZ_LEFT_SEK;
  S.demenzPhase = 1;
  demenzStandT = 0;
  demenzShoutT = 0;
  demenzKotDelayDoneWeb = false;
  demenzPickWrongSpot();
  if (kotPileWeb) { demenzTx = kotPileWeb.x; demenzTz = kotPileWeb.z; }
  toast('HERMANN HAT SICH VERLAUFEN – E: Hermann zurueckbringen (20 s).', 'bad');
  playTone('bad');
  console.log('[demenz] demenz_start resident=Hermann');
}

let automations = [];

function syncAutomations() {
  automations = [];
  if (S.helperLvl > 0) {
    if (!helperActor) {
      helperActor = makePerson(0x2a9d8f, SKIN[0], 0x243b39);
      helperActor.position.set(9, FLOOR_Y, 3.1);
      scene.add(helperActor);
    }
    automations.push({ kind: 'helper', obj: helperActor, hx: 9, hz: 3.1, speed: (3.2 + S.helperLvl * 0.35) * (hasSkill('e4') ? 1.2 : 1) });
  }
  if (S.robotLvl > 0) {
    if (!robotActor) {
      robotActor = makeRobot();
      robotActor.position.set(0, FLOOR_Y, -4.5);
      scene.add(robotActor);
    }
    automations.push({ kind: 'robot', obj: robotActor, hx: 0, hz: -4.5, speed: (3.8 + S.robotLvl * 0.4) * (hasSkill('e4') ? 1.2 : 1) });
  }
}

function updateAutomations(dt) {
  for (const auto of automations) {
    if (channel && channel.actor === auto.obj) {
      animateActor(auto.obj, dt, false);
      continue;
    }
    if (!resident) {
      moveTowards(auto.obj, auto.hx, auto.hz, dt, auto.speed * 0.55);
      continue;
    }
    const stage = STAGES[resident.stageIdx];
    const spot = stationSpotFor(stage, resident);
    const arrived = moveTowards(auto.obj, spot.x, spot.z, dt, auto.speed);
    if (arrived && resident.state === 'waiting' && !channel) {
      if (stage.resource && S[stage.resource] <= 0) {
        if (!resident.waitToasted) {
          resident.waitToasted = true;
          toast(stage.resource === 'essen' ? 'Küche wartet auf Nachschub.' : 'Dusche wartet auf Hygiene-Sets.', 'bad');
        }
      } else if (tryStartChannel(auto.kind, auto.obj, true)) {
        resident.waitToasted = false;
      }
    }
  }
}

let foodTimer = 0;
let hygieneTimer = 0;
let robotTimer = 0;
let passiveTimer = 0;

function updateProduction(dt) {
  foodTimer += dt;
  while (foodTimer >= foodInterval()) {
    foodTimer -= foodInterval();
    if (S.essen < S.maxEssen) S.essen += 1;
  }
  hygieneTimer += dt;
  while (hygieneTimer >= hygieneInterval()) {
    hygieneTimer -= hygieneInterval();
    if (S.hygiene < S.maxHygiene) S.hygiene += 1;
  }
  if (S.robotLvl > 0) {
    robotTimer += dt;
    while (robotTimer >= 9) {
      robotTimer -= 9;
      if (S.essen < S.maxEssen) S.essen += 1;
      if (S.hygiene < S.maxHygiene) S.hygiene += 1;
    }
  }
  passiveTimer += dt;
  while (passiveTimer >= 10) {
    passiveTimer -= 10;
    if (settledPeople.length > 0) {
      const basePay = settledPeople.length * 2 + (essenceStars() >= ESSENCE_BONUS_AB ? 2 : 0);
      S.geld += Math.round(basePay * milestoneMult() * grantMult());
    }
  }
}
// Weekly tax audit, caregivers and resident-error complaints (web mirror of PS2).
function fmtWeekSecs(secs) {
  const s = Math.max(0, Math.ceil(secs || 0));
  return `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`;
}
// ---- Group #5/#6 (Web mirror of PS2): potato penalty + Eisencode ---
// Intruders stay protected persons: expulsion only with broom/garlic
// (hold E), never by force. Shooting does not exist in the web build.
let potatoProg = 0;
let potatoPeeling = false;
let potatoAutoT = 0;
let synActive = false;
let synTimer = 0;
let synNextIn = 18;
let synIntruders = [];
let comicActive = false;
let comicTimer = 0;
let comicPhase = 0;
let comicPenaltyDone = false;
let comicEl = null;
let comicSnips = [];
let eBadgeEl = null;

function potatoSecondsForLv(lv) {
  const i = Math.max(0, Math.min(5, Math.floor(lv || 0)));
  return POTATO_SEK * PEELER_FACTOR[i];
}
function nearKitchen() {
  return distTo(player, STATIONS.kitchen.spotX, STATIONS.kitchen.spotZ) <= 2.4
    || distTo(player, STATIONS.kitchen.x, STATIONS.kitchen.z) <= 2.7;
}
function nearWorkshop() {
  return distTo(player, STATIONS.workshop.spotX, STATIONS.workshop.spotZ) <= 2.4
    || distTo(player, STATIONS.workshop.x, STATIONS.workshop.z) <= 2.7;
}
function nearSynagogue() {
  return distTo(player, SYN_SPOT.x, SYN_SPOT.z) <= 2.4;
}
function synScareRateW(broom, garlic) {
  if (broom && garlic) return 34;
  if (broom || garlic) return 16;
  return 6;
}
function synInsideCountW() {
  return synIntruders.filter((x) => x.state === 'enter' || x.state === 'in').length;
}
// Money rule like PS2 spendMoney: shortfall becomes an open penalty.
function spendCredit(amount, name) {
  if (amount <= 0) return 0;
  if (S.geld >= amount) { S.geld -= amount; return 0; }
  const diff = amount - S.geld;
  if (!Array.isArray(S.penalties)) S.penalties = [];
  S.penalties.push({ name, amount: diff, kind: 'kredit' });
  S.geld = 0;
  console.log(`[credit] booked for=${name} diff=${diff}`);
  return diff;
}
function assignPotatoPenalty() {
  S.potatoPending = false;
  if (S.potatoActive) return;
  const span = POTATO_MAX - POTATO_MIN + 1;
  S.potatoTotal = POTATO_MIN + Math.floor(Math.random() * span);
  S.potatoPeeled = 0;
  S.potatoActive = true;
  potatoProg = 0;
  potatoAutoT = 0;
  potatoPeeling = false;
  console.log(`[potato] assigned total=${S.potatoTotal} week=${S.weekNum} peelerLv=${S.peelerLv}`);
  if (S.peelerLv >= 5) { completePotatoPenalty(true); return; }
  toast(`Landkreis-Pflicht: ${S.potatoTotal} Kartoffeln in der Küche schälen (E halten) – Lohn 0,03 €.`, 'bad');
  playTone('bad');
}
function completePotatoPenalty(automatic) {
  const total = S.potatoTotal;
  S.potatoActive = false;
  potatoPeeling = false;
  potatoProg = 0;
  potatoAutoT = 0;
  toast(automatic
    ? `Vollautomat erledigt die Schälpflicht (${total} Kartoffeln). Lohn 0,03 €.`
    : `Schälpflicht erledigt: alle ${total} Kartoffeln geschält. Lohn 0,03 € (3 Cent).`, 'gold');
  spawnFloater('0,03 €', 'info');
  playTone(automatic ? 'buy' : 'ok');
  console.log(`[potato] done total=${total} auto=${automatic ? 1 : 0} wage_cent=${POTATO_CENT}`);
  saveState();
}
function buyPeeler() {
  if ((S.peelerLv || 0) >= 5) {
    toast('Schäler ist schon auf MAX (Stufe 5).', 'bad');
    return false;
  }
  const lv = S.peelerLv;
  const cost = PEELER_COSTS[lv];
  const booked = spendCredit(cost, 'Schäler-Kredit');
  S.peelerLv = lv + 1;
  toast(`Schäler gekauft: ${PEELER_NAMES[lv]} (Stufe ${S.peelerLv}).${booked > 0 ? ` Fehlende ${eur(booked)} stehen als offene Strafe im Steuer-Panel.` : ''}`, 'gold');
  spawnFloater(`Stufe ${S.peelerLv}`, 'info');
  playTone('buy');
  console.log(`[peeler] bought lv=${S.peelerLv} cost=${cost} booked_credit=${booked}`);
  if (S.peelerLv >= 5 && S.potatoActive) completePotatoPenalty(true);
  saveState();
  updateHUD();
  return true;
}
function updatePotato(dt) {
  if (taxDialogOpen || comicActive || !S.potatoActive) { potatoPeeling = false; return; }
  if ((S.peelerLv || 0) >= 5) { completePotatoPenalty(true); return; }
  if (S.peelerLv === 4) {
    potatoAutoT += dt;
    while (S.potatoActive && potatoAutoT >= 6) {
      potatoAutoT -= 6;
      S.potatoPeeled += 1;
      console.log(`[potato] auto ${S.potatoPeeled}/${S.potatoTotal}`);
      if (S.potatoPeeled >= S.potatoTotal) completePotatoPenalty(true);
    }
    if (!S.potatoActive) { potatoPeeling = false; return; }
  }
  potatoPeeling = keys.has('KeyE') && nearKitchen();
  if (potatoPeeling) {
    potatoProg += (dt * subChannelFactor() * razorChannelFactor() * withdrawalFactorWeb() * subCoughFactorWeb()) / potatoSecondsForLv(S.peelerLv);
    if (potatoProg >= 1) {
      potatoProg = 0;
      S.potatoPeeled += 1;
      playActionSfx('peeling');
      console.log(`[potato] peeled ${S.potatoPeeled}/${S.potatoTotal} lv=${S.peelerLv}`);
      if (S.potatoPeeled >= S.potatoTotal) completePotatoPenalty(false);
      else saveState();
    }
  }
}
function clearSynIntruders() {
  for (const x of synIntruders) {
    if (corpses.some((c) => c.obj === x.obj)) continue; // Leiche bleibt fuer die Muellabfuhr sichtbar
    try { scene.remove(x.obj); } catch { /* schon weg */ }
  }
  synIntruders = [];
}
function synTriggerW() {
  synActive = true;
  synTimer = 0;
  S.synTriggerCount = (S.synTriggerCount || 0) + 1;
  const vip = Math.floor(Math.random() * 100) < EISENCODE_CHANCE || (S.synSinceVip || 0) >= 2;
  if (vip) {
    S.eisencodeActive = true;
    S.eisencodeLeft = EISENCODE_SEK;
    S.synSinceVip = 0;
  } else {
    S.eisencodeActive = false;
    S.eisencodeLeft = 0;
    S.synSinceVip = (S.synSinceVip || 0) + 1;
  }
  clearSynIntruders();
  const spots = [{ x: 8.3, z: -6.1 }, { x: 9.5, z: -6.7 }, { x: 10.7, z: -6.1 }];
  spots.forEach((sp, i) => {
    const obj = makePerson(0x3a3a44, SKIN[i % SKIN.length], 0x22222c);
    obj.position.set(0, FLOOR_Y, 6.1);
    scene.add(obj);
    synIntruders.push({ obj, spotX: sp.x, spotZ: sp.z, scare: 0, state: 'enter' });
  });
  if (S.eisencodeActive) {
    toast('Herr Eisencode kommt: Staatsbesuch in der Synagoge! In 5 Minuten ohne Gewalt vertreiben (Besen + Knoblauch, E halten).', 'gold');
    console.log(`[eisencode] announced trigger=${S.synTriggerCount} countdown=${EISENCODE_SEK}`);
  } else {
    toast('Eindringlinge in der Synagoge: Besen (Werkstatt) und Knoblauch (Küche) holen, E halten zum Vertreiben.', 'bad');
    console.log(`[synagogue] intruders entered count=${synIntruders.length}`);
  }
  playTone('bad');
  saveState();
  updateHUD();
}
function synResolveW() {
  synActive = false;
  synNextIn = SYN_REPEAT_SEK;
  if (S.eisencodeActive) {
    S.eisencodeActive = false;
    S.eisencodeLeft = 0;
    S.synSinceVip = 0;
    S.geld += Math.round(EISENCODE_BONUS_GELD * milestoneMult());
    S.ruf = Math.max(0, Math.min(100, S.ruf + EISENCODE_BONUS_RUF));
    if (!S.synResolvedOnce) { S.synResolvedOnce = true; S.skillPoints = (S.skillPoints || 0) + 1; }
    toast(`Staatsbesuch geschafft: Herr Eisencode ist zufrieden (+${eur(EISENCODE_BONUS_GELD)}, Ruf +${EISENCODE_BONUS_RUF}).`, 'gold');
    spawnFloater(`+${eur(EISENCODE_BONUS_GELD)}`, 'pos');
    playTone('coin');
    console.log(`[eisencode] success bonus_geld=${EISENCODE_BONUS_GELD} bonus_ruf=${EISENCODE_BONUS_RUF}`);
  } else {
    S.geld += Math.round(SYN_REWARD_GELD * milestoneMult());
    S.ruf = Math.max(0, Math.min(100, S.ruf + SYN_REWARD_RUF));
    if (!S.synResolvedOnce) { S.synResolvedOnce = true; S.skillPoints = (S.skillPoints || 0) + 1; }
    toast(`Synagoge wieder sicher (+${eur(SYN_REWARD_GELD)}, Ruf +${SYN_REWARD_RUF}).`, 'ok');
    spawnFloater(`+${eur(SYN_REWARD_GELD)}`, 'pos');
    playTone('ok');
    console.log(`[synagogue] resolved reward_geld=${SYN_REWARD_GELD}`);
  }
  clampState();
  saveState();
  updateHUD();
}
function synTimeoutW() {
  clearSynIntruders();
  synActive = false;
  synTimer = 0;
  synNextIn = SYN_REPEAT_SEK;
  S.eisencodeActive = false;
  S.eisencodeLeft = 0;
  toast('Synagoge: Eindringlinge abgezogen – Zeitlimit, kein Lohn.', 'bad');
  playTone('bad');
  console.log('[synagogue] timeout intruders leave no_reward');
  saveState();
  updateHUD();
}
function startCodebeutelW() {
  const inside = synInsideCountW();
  clearSynIntruders();
  synActive = false;
  synTimer = 0;
  synNextIn = SYN_REPEAT_SEK;
  S.eisencodeActive = false;
  S.eisencodeLeft = 0;
  comicActive = true;
  comicTimer = 0;
  comicPhase = 1;
  comicPenaltyDone = false;
  potatoPeeling = false;
  console.log(`[eisencode] timeout inside=${inside} codebeutel phase1 sack`);
  playTone('bad');
  showComicPhase(1);
  saveState();
  updateHUD();
}
function ensureComicEl() {
  if (comicEl) return comicEl;
  comicEl = document.createElement('div');
  comicEl.id = 'codebeutelOverlay';
  comicEl.style.cssText = 'position:fixed;inset:0;z-index:9999;pointer-events:none;display:none;overflow:hidden;';
  document.body.appendChild(comicEl);
  return comicEl;
}
function showComicPhase(phase) {
  const el = ensureComicEl();
  el.style.display = 'block';
  comicSnips = [];
  if (phase === 1) {
    el.innerHTML = '<div style="position:absolute;left:50%;top:22%;transform:translateX(-50%);background:#26202a;border:2px solid #a855f7;border-radius:18px;padding:22px 30px;text-align:center;">'
      + '<div style="color:#d8b4fe;font:600 13px system-ui,sans-serif;letter-spacing:2px;">HERR EISENCODE</div>'
      + '<div style="color:#facc15;font:800 34px system-ui,sans-serif;">CODE-BEUTEL</div>'
      + '<div style="color:#e5e7eb;font:500 14px system-ui,sans-serif;">über deinen Kopf …</div></div>';
  } else if (phase === 2) {
    const words = ['01', '10', '<>', '</>', '//', '==', '::', '++'];
    let html = '<div style="position:absolute;left:50%;top:12px;transform:translateX(-50%);background:#26202a;border:2px solid #facc15;border-radius:12px;padding:8px 18px;color:#facc15;font:800 16px system-ui,sans-serif;">CODEBEUTEL</div>';
    for (let i = 0; i < 28; i++) {
      const gold = i % 2 === 1;
      html += `<span class="cb-snip" style="position:absolute;left:${(i * 97 + 13) % 96}%;top:0;color:${gold ? '#facc15' : '#4ade80'};font:800 15px ui-monospace,monospace;">${words[i % words.length]}</span>`;
    }
    el.innerHTML = html;
    comicSnips = [...el.querySelectorAll('.cb-snip')].map((node, i) => ({
      node, off: (i * 61) % 430, spd: 55 + ((i * 37) % 75)
    }));
  } else {
    el.innerHTML = '<div style="position:absolute;left:50%;top:32%;transform:translateX(-50%);background:rgba(24,18,40,.92);border:2px solid #f59e0b;border-radius:16px;padding:20px 28px;text-align:center;">'
      + '<div style="color:#facc15;font:800 24px system-ui,sans-serif;">CODE IM GESICHT!</div>'
      + `<div style="color:#fdba74;font:700 17px system-ui,sans-serif;margin-top:8px;">−${eur(EISENCODE_STRAFE_GELD)}/Kredit · Ruf −${EISENCODE_STRAFE_RUF}</div>`
      + '<div style="color:#c4b5fd;font:500 14px system-ui,sans-serif;margin-top:6px;">Abgebucht – weiter geht es</div></div>';
  }
}
function hideComic() {
  if (comicEl) { comicEl.style.display = 'none'; comicEl.innerHTML = ''; }
  comicSnips = [];
}
function updateCodebeutelW(dt) {
  if (!comicActive) return;
  comicTimer += dt;
  const phase = comicTimer < 1.5 ? 1 : (comicTimer < 3.2 ? 2 : 3);
  if (phase !== comicPhase) {
    comicPhase = phase;
    console.log(`[codebeutel] phase${phase}`);
    if (phase === 2) playTone('bad');
    if (phase === 3) playTone('bad');
    showComicPhase(phase);
  }
  if (phase === 2) {
    for (const sn of comicSnips) {
      const y = ((sn.off + comicTimer * sn.spd) % 440) / 440 * 100;
      sn.node.style.top = `${y}%`;
    }
  }
  if (phase === 3 && !comicPenaltyDone) {
    comicPenaltyDone = true;
    const booked = spendCredit(EISENCODE_STRAFE_GELD, 'Codebeutel');
    S.ruf = Math.max(0, S.ruf - EISENCODE_STRAFE_RUF);
    clampState();
    console.log(`[codebeutel] penalty geld=${S.geld} ruf=${S.ruf} credit=${booked}`);
  }
  if (comicTimer >= 4.5) {
    comicActive = false;
    comicTimer = 0;
    comicPhase = 0;
    hideComic();
    toast(`Code-Regen vorbei: −${eur(EISENCODE_STRAFE_GELD)}/Kredit, Ruf −${EISENCODE_STRAFE_RUF}. Wieder frei laufen.`, 'bad');
    playTone('click');
    console.log(`[codebeutel] done geld=${S.geld} ruf=${S.ruf}`);
    saveState();
    updateHUD();
  }
}
function updateEisencodeBadge() {
  if (!eBadgeEl) {
    eBadgeEl = document.createElement('div');
    eBadgeEl.id = 'eisencodeBadge';
    eBadgeEl.style.cssText = 'position:fixed;top:64px;left:50%;transform:translateX(-50%);z-index:9998;background:rgba(24,18,40,.88);color:#e9d5ff;border:1px solid #a855f7;border-radius:10px;padding:6px 14px;font:600 14px system-ui,sans-serif;pointer-events:none;';
    document.body.appendChild(eBadgeEl);
  }
  if (S.eisencodeActive && synActive) {
    const n = synInsideCountW();
    eBadgeEl.textContent = `Herr Eisencode ${fmtWeekSecs(S.eisencodeLeft)} · Synagoge ${n} Eindringling${n === 1 ? '' : 'e'}`;
    eBadgeEl.style.display = 'block';
  } else {
    eBadgeEl.style.display = 'none';
  }
}
function updateSynagogueEventW(dt) {
  if (taxDialogOpen || comicActive) return;
  if (!synActive) {
    synNextIn -= dt / synTimeFactorForLv(S.staff.sicherheit);
    if (synNextIn <= 0) synTriggerW();
    return;
  }
  synTimer += dt / synTimeFactorForLv(S.staff.sicherheit);
  if (S.eisencodeActive) {
    S.eisencodeLeft -= dt / synTimeFactorForLv(S.staff.sicherheit);
    if (S.eisencodeLeft <= 0) {
      S.eisencodeLeft = 0;
      if (synInsideCountW() > 0) startCodebeutelW();
      else synResolveW();
      return;
    }
  } else if (synTimer >= SYN_TIMEOUT_SEK) { synTimeoutW(); return; }
  const rate = synScareRateW(!!S.hasBroom, !!S.hasGarlic);
  const holding = keys.has('KeyE') && nearSynagogue() && !potatoPeeling && !paperChannel && !channel;
  for (const x of synIntruders) {
    if (x.state === 'enter') {
      if (moveTowards(x.obj, x.spotX, x.spotZ, dt, 2.2)) x.state = 'in';
    } else if (x.state === 'in') {
      animateActor(x.obj, dt, false);
      if (holding && distTo(player, x.obj.position.x, x.obj.position.z) <= 2.4) {
        x.scare = Math.min(100, x.scare + dt * rate);
      } else {
        x.scare = Math.max(0, x.scare - dt * 1.5);
      }
      if (x.scare >= 100) {
        x.state = 'flee';
        console.log('[synagogue] intruder flees');
      }
    } else if (x.state === 'flee') {
      if (moveTowards(x.obj, 0, 6.1, dt, 3.2)) {
        x.state = 'off';
        try { scene.remove(x.obj); } catch { /* schon weg */ }
      }
    }
  }
  synIntruders = synIntruders.filter((x) => x.state !== 'off');
  if (synActive && synInsideCountW() === 0 && !synIntruders.some((x) => x.state === 'enter')) synResolveW();
}
function allTaxEntries() {
  const list = taxResidents.map((entry, i) => ({ entry, obj: settledPeople[i] || null, current: false }));
  if (resident && resident.tax) list.push({ entry: resident.tax, obj: resident.obj, current: true });
  return list;
}
function taxEntryMesh(entry) {
  const i = taxResidents.indexOf(entry);
  if (i >= 0) return settledPeople[i] || null;
  if (resident && resident.tax === entry) return resident.obj;
  return null;
}
function freeEntryCaregiver(entry) {
  for (const a of caregiverActors) if (a.entry === entry) a.entry = null;
  entry.caregiver = -1;
}
function completePaperEntry(entry, byLabel) {
  if (entry.paper === 'erledigt') return;
  entry.paper = 'erledigt';
  entry.prog = 100;
  boostNeeds({ anerkennung: 8 });
  freeEntryCaregiver(entry);
  if (paperChannel && paperChannel.entry === entry) paperChannel = null;
  toast(`Papiere fertig: ${entry.name} (${byLabel}).`, 'ok');
  playActionSfx('paperwork');
  saveState();
}
function syncCaregivers() {
  while (caregiverActors.length > S.careLvl) {
    const a = caregiverActors.pop();
    if (a.entry) freeEntryCaregiver(a.entry);
    scene.remove(a.obj);
  }
  while (caregiverActors.length < S.careLvl) {
    const i = caregiverActors.length;
    const obj = makePerson(0x2a9d8f, SKIN[i % SKIN.length], 0xe07b24);
    const hx = 6.8 + i * 1.1;
    const hz = 5.6;
    obj.position.set(hx, FLOOR_Y, hz);
    scene.add(obj);
    caregiverActors.push({ obj, entry: null, hx, hz });
  }
}
function ensureTaxOfficer() {
  if (taxOfficerActor) return taxOfficerActor;
  taxOfficerActor = makePerson(0x343a52, SKIN[0], 0x14141c);
  taxOfficerActor.position.set(STATIONS.desk.spotX, FLOOR_Y, STATIONS.desk.spotZ);
  taxOfficerActor.visible = false;
  scene.add(taxOfficerActor);
  return taxOfficerActor;
}
function freeCaregiverActor() {
  return caregiverActors.find((a) => !a.entry) || null;
}
function assignCaregiverToEntry(entry, actor = null) {
  const a = actor || freeCaregiverActor();
  if (!a || entry.paper === 'erledigt') return false;
  if (S.geld < 5) {
    toast('Geld fehlt für die Papierarbeit (5 €).', 'bad');
    return false;
  }
  S.geld -= 5;
  freeEntryCaregiver(entry);
  a.entry = entry;
  entry.caregiver = caregiverActors.indexOf(a);
  toast(`Betreuer arbeitet für ${entry.name} (−5 €).`, 'ok');
  spawnFloater('−5 €', 'neg');
  playTone('click');
  saveState();
  updateHUD();
  return true;
}
function hireCaregiverCredit() {
  const u = UPGRADES.find((x) => x.id === 'careLvl');
  if (!u || S.careLvl >= u.max) {
    toast('Maximum an Betreuern erreicht.', 'bad');
    return false;
  }
  const cost = upgradeCost(u);
  if (S.geld >= cost) {
    S.geld -= cost;
  } else {
    S.penalties.push({ name: 'Betreuer-Kredit', amount: cost - S.geld, kind: 'kredit' });
    S.geld = 0;
    toast('Betreuer auf Kredit eingestellt. Die Differenz steht als Strafe offen.', 'bad');
  }
  S.careLvl += 1;
  S.mustHireCare = false;
  spawnFloater('Betreuer da', 'info');
  playTone('buy');
  syncCaregivers();
  saveState();
  updateHUD();
  return true;
}
function nearestPaperEntry() {
  let best = null;
  let bestDist = 2.6;
  for (const { entry, obj } of allTaxEntries()) {
    if (!obj || entry.paper === 'erledigt') continue;
    const d = distTo(player, obj.position.x, obj.position.z);
    if (d < bestDist) { bestDist = d; best = entry; }
  }
  return best;
}
function startPlayerPaperWork(entry) {
  if (paperChannel || !entry || entry.paper === 'erledigt') return false;
  const mesh = taxEntryMesh(entry);
  if (!mesh || distTo(player, mesh.position.x, mesh.position.z) > 2.6) {
    toast(`Geh näher zu ${entry.name}, um die Papiere selbst zu machen.`, 'bad');
    return false;
  }
  paperChannel = { entry };
  toast(`Du machst die Papiere für ${entry.name}. Du bist gebunden (E bricht ab).`);
  updateHUD();
  return true;
}
function addComplaintFor(entry) {
  const anzeige = entry.complaints > 0;
  complaints.push({ entry, name: entry.name, anzeige });
  entry.complaints += 1;
  toast(`Beschwerde für ${entry.name}: Sonderschutz, keine Betreuung. Antworte im Steuer-Panel.`, 'bad');
  playTone('bad');
  console.log(`[tax] complaint resident=${entry.name} anzeige=${anzeige ? 1 : 0}`);
  saveState();
}
function answerComplaint(idx) {
  const c = complaints[idx];
  if (!c) return;
  if (S.geld < 10) { toast('Geld fehlt für die Antwort (10 €). Zahle oder weise einen Betreuer zu.', 'bad'); return; }
  S.geld -= 10;
  S.ruf = Math.max(0, S.ruf - 2);
  complaints.splice(idx, 1);
  toast(`Antwort an ${c.name} gesendet (−10 €, Ruf −2).`, 'ok');
  spawnFloater('−10 €', 'neg');
  playTone('click');
  saveState();
  updateHUD();
}
function payComplaint(idx) {
  const c = complaints[idx];
  if (!c) return;
  const amount = c.anzeige ? 30 : 18;
  if (S.geld < amount) { toast(`Geld fehlt für die Zahlung (${eur(amount)}).`, 'bad'); return; }
  S.geld -= amount;
  S.ruf = Math.max(0, S.ruf - 1);
  complaints.splice(idx, 1);
  toast(`${c.anzeige ? 'Anzeige' : 'Beschwerde'} für ${c.name} gezahlt (−${eur(amount)}).`, 'ok');
  spawnFloater(`−${eur(amount)}`, 'neg');
  playTone('click');
  saveState();
  updateHUD();
}
function assignComplaint(idx) {
  const c = complaints[idx];
  if (!c) return;
  if (assignCaregiverToEntry(c.entry)) {
    S.ruf = Math.max(0, S.ruf - 1);
    complaints.splice(idx, 1);
    toast(`Betreuer für ${c.name} zugewiesen. Beschwerde damit beantwortet.`, 'ok');
    saveState();
    updateHUD();
  } else {
    toast('Kein freier Betreuer. Stelle einen Betreuer ein (Shop unten).', 'bad');
  }
}
function payPenalty(idx) {
  const p = S.penalties[idx];
  if (!p) return;
  if (S.geld < p.amount) { toast(`Geld fehlt für die Strafe (${eur(p.amount)}).`, 'bad'); return; }
  S.geld -= p.amount;
  S.ruf = Math.min(100, S.ruf + 1);
  S.penalties.splice(idx, 1);
  toast(`Strafe für ${p.name} gezahlt (−${eur(p.amount)}).`, 'ok');
  spawnFloater(`−${eur(p.amount)}`, 'neg');
  playTone('click');
  saveState();
  updateHUD();
}
function issueNewWeekPapers() {
  for (const { entry } of allTaxEntries()) {
    freeEntryCaregiver(entry);
    entry.prog = 0;
    entry.paper = Math.random() < taxErrorChance() ? 'fehlerhaft' : 'offen';
    entry.careWait = 0;
    entry.errIn = complaintErrIn(true);
    entry.complaints = 0;
  }
  paperChannel = null;
}
function runTaxAudit() {
  const entries = allTaxEntries();
  let done = 0;
  let offen = 0;
  let fehler = 0;
  let fine = 0;
  let rufDelta = 0;
  for (const { entry } of entries) {
    const fRaw = taxFineForPaper(entry.paper);
    const fBase = hasSkill('p4') && fRaw > 0 ? Math.ceil(fRaw * 0.8) : fRaw;
    const f = Math.ceil(fBase * grantTaxFactor() * facilityTaxFactor());
    fine += f;
    rufDelta += taxRufForPaper(entry.paper);
    if (entry.paper === 'erledigt') done += 1;
    else if (entry.paper === 'fehlerhaft') fehler += 1;
    else offen += 1;
    if (f > 0) S.penalties.push({ name: entry.name, amount: f, kind: entry.paper });
  }
  if (done > 0 && offen === 0 && fehler === 0) rufDelta = 2;
  // Essence/Landkreis: unter 2.5* Ruf-Verlust und Landkreis-Strafe.
  const auditStars = essenceStars();
  let essenceFine = 0;
  if (auditStars < ESSENCE_STRAFE_UNTER) {
    essenceFine = 40; // Chunk 3 (P1-4): 40 statt 15 EUR wie PS2
    rufDelta -= 6;    // Chunk 3 (P1-4): Ruf -6 statt -4
    S.penalties.push({ name: 'Landkreis', amount: essenceFine, kind: 'essence' });
  }
  if (hasSkill('p5') && rufDelta < 0) rufDelta = Math.ceil(rufDelta * 0.5);
  S.ruf = Math.max(0, Math.min(100, S.ruf + rufDelta));
  S.potatoPending = !S.potatoActive
    && (S.ruf < POTATO_RUF_MIN || (S.weekTasksDone || 0) < 3);
  if (S.potatoPending) console.log(`[potato] pending ruf=${S.ruf} weekTasks=${S.weekTasksDone || 0} week=${S.weekNum}`);
  S.mustHireCare = offen + fehler > 0 && S.careLvl === 0;
  taxDialogOpen = true;
  ensureTaxOfficer().visible = true;
  $('taxTitle').textContent = `Steuerprüfung Woche ${S.weekNum}`;
  $('taxText').textContent = `Der Steuerbeamte hat geprüft: ${done} erledigt, ${offen} offen, ${fehler} fehlerhaft. `
    + `Buße ${eur(fine)} (als offene Strafen im Panel), Ruf ${rufDelta > 0 ? '+' : ''}${rufDelta}. `
    + ` Essence ${auditStars.toFixed(1)}*.`
    + (essenceFine > 0 ? ` Landkreis-Strafe ${eur(essenceFine)}.` : auditStars >= ESSENCE_BONUS_AB ? ' Landkreis-Bonus läuft.' : '')
    + (fine > 0 ? ' Landkreis sagt Danke für die Mitarbeit.' : '') // Chunk 3: Amtssprache-Bark
    + (S.potatoPending ? ' Pflicht: Kartoffeln in der Küche schälen (Lohn 0,03 €).' : S.mustHireCare ? ' Pflicht: Stelle danach einen Betreuer ein.' : fine > 0 ? ' Zahle die Strafen im Steuer-Panel.' : ' Alles erledigt, gut gemacht.');
  $('taxCreditBtn').hidden = !S.mustHireCare;
  $('taxCard').hidden = false;
  console.log(`[tax] audit week=${S.weekNum} done=${done} offen=${offen} fehler=${fehler} busse=${fine} ruf_delta=${rufDelta} must_hire=${S.mustHireCare ? 1 : 0} essence=${auditStars.toFixed(1)} essence_fine=${essenceFine}`);
  pushEssenceReview(Math.round(auditStars * 10),
    auditStars < ESSENCE_STRAFE_UNTER ? 'Landkreis: Bitte sofort nachbessern'
      : auditStars >= ESSENCE_BONUS_AB ? 'Landkreis lobt ruhiges Heim'
        : 'Hermann: Papiere im Griff, weiter so');
  saveState();
  updateHUD();
}
function confirmTaxAudit() {
  $('taxCard').hidden = true;
  taxDialogOpen = false;
  if (taxOfficerActor) taxOfficerActor.visible = false;
  issueNewWeekPapers();
  S.weekLeft = WEEK_SECONDS;
  S.weekNum += 1;
  S.incrTaxWeeks = (S.incrTaxWeeks || 0) + 1;
  S.weekTasksDone = 0;
  const weekStars = essenceStars();
  console.log(`[essence] week=${S.weekNum - 1} stars=${weekStars.toFixed(1)} bonus=${weekStars >= ESSENCE_BONUS_AB ? 1 : 0}`);
  toast(`Neue Steuerwoche ${S.weekNum}: frische Papiere für alle Bewohner ausgegeben.${weekStars >= ESSENCE_BONUS_AB ? ` Essence ${weekStars.toFixed(1)}* - Landkreis-Bonus läuft.` : ''}`, 'gold');
  if (S.potatoPending) assignPotatoPenalty();
  saveState();
  updateHUD();
}
function updateTaxSystems(dt) {
  if (!taxDialogOpen) {
    S.weekLeft -= dt;
    if (S.weekLeft <= 0) {
      S.weekLeft = 0;
      runTaxAudit();
    }
  }
  const officer = ensureTaxOfficer();
  officer.visible = taxDialogOpen || S.weekLeft <= 20;
  if (officer.visible) officer.rotation.y = Math.sin(elapsedGlobal * 0.4) * 0.3;
  if (paperChannel) {
    const e = paperChannel.entry;
    if (e.paper === 'erledigt') paperChannel = null;
    else {
      e.prog += dt * 25 * (hasSkill('p2') ? 1.25 : 1) * withdrawalFactorWeb() * subChannelFactor() * razorChannelFactor() * subCoughFactorWeb();
      if (e.prog >= 100) completePaperEntry(e, 'du selbst');
    }
  }
  for (const { entry } of allTaxEntries()) {
    if (entry.paper === 'erledigt') {
      entry.careWait = Math.max(0, entry.careWait - dt * 2);
      continue;
    }
    const hasCare = entry.caregiver >= 0 || (paperChannel && paperChannel.entry === entry);
    entry.careWait = hasCare ? Math.max(0, entry.careWait - dt * 2) : entry.careWait + dt;
    entry.errIn -= dt * (hasCare ? 0.15 : 1) * (hasSkill('p3') ? 0.7 : 1) * complaintDelayFactorForLv(S.staff.sicherheit);
    if (entry.errIn <= 0) {
      if (!hasCare) {
        addComplaintFor(entry);
        entry.errIn = complaintErrIn(false);
      } else {
        entry.errIn = 5;
      }
    }
  }
  for (const a of caregiverActors) {
    let tx = a.hx;
    let tz = a.hz;
    if (a.entry) {
      if (a.entry.paper === 'erledigt') {
        freeEntryCaregiver(a.entry);
      } else {
        const mesh = taxEntryMesh(a.entry);
        if (mesh) {
          tx = mesh.position.x + 0.9;
          tz = mesh.position.z;
          const arrived = moveTowards(a.obj, tx, tz, dt, 3.4);
          if (arrived) {
            a.entry.prog += dt * 16 * (hasSkill('p2') ? 1.25 : 1);
            if (a.entry.prog >= 100) completePaperEntry(a.entry, 'Betreuer');
          }
          continue;
        }
      }
    }
    moveTowards(a.obj, tx, tz, dt, 1.8);
  }
}
function taxPanelSignature() {
  const e = allTaxEntries().map(({ entry }) => `${entry.name}:${entry.paper}:${Math.round(entry.prog / 10)}:${entry.caregiver}`).join('|');
  const c = complaints.map((x) => `${x.name}:${x.anzeige ? 1 : 0}`).join('|');
  const p = S.penalties.map((x) => `${x.name}:${x.amount}`).join('|');
  return `${e}#${c}#${p}#${S.mustHireCare ? 1 : 0}#${S.weekNum}#${S.potatoActive ? S.potatoPeeled + '/' + S.potatoTotal : '-'}#${S.peelerLv || 0}#${S.eisencodeActive ? Math.floor((S.eisencodeLeft || 0) / 5) : 0}`;
}
function taxButton(label, fn) {
  const b = document.createElement('button');
  b.type = 'button';
  b.textContent = label;
  b.addEventListener('click', fn);
  return b;
}
function renderTaxPanel() {
  const rows = $('taxRows');
  const crows = $('complaintRows');
  const prows = $('penaltyRows');
  if (!rows || !crows || !prows) return;
  rows.innerHTML = '';
  crows.innerHTML = '';
  prows.innerHTML = '';
  for (const { entry, current } of allTaxEntries()) {
    const row = document.createElement('div');
    row.className = 'taxrow';
    row.dataset.paper = entry.paper;
    const label = document.createElement('span');
    const status = entry.paper === 'erledigt' ? 'erledigt' : entry.paper === 'fehlerhaft' ? 'fehlerhaft' : 'offen';
    label.textContent = `${entry.name}${current ? ' (kommt)' : ''}: ${status} ${Math.round(entry.prog)}%${entry.caregiver >= 0 ? ' · Betreuer#' + (entry.caregiver + 1) : ''}`;
    row.appendChild(label);
    if (entry.paper !== 'erledigt') {
      row.appendChild(taxButton('Papiere machen', () => startPlayerPaperWork(entry)));
      if (entry.caregiver >= 0) {
        row.appendChild(taxButton('Abziehen', () => { freeEntryCaregiver(entry); toast(`Betreuer von ${entry.name} abgezogen.`); saveState(); updateHUD(); }));
      } else {
        row.appendChild(taxButton('Betreuer zuweisen (5 €)', () => assignCaregiverToEntry(entry)));
      }
    }
    rows.appendChild(row);
  }
  complaints.forEach((c, idx) => {
    const row = document.createElement('div');
    row.className = 'taxrow complaint';
    const label = document.createElement('span');
    label.textContent = `${c.anzeige ? 'Anzeige' : 'Beschwerde'}: ${c.name} (Sonderschutz)`;
    row.appendChild(label);
    row.appendChild(taxButton('Antworten 10 €', () => answerComplaint(idx)));
    row.appendChild(taxButton(`Zahlen ${eur(c.anzeige ? 30 : 18)}`, () => payComplaint(idx)));
    row.appendChild(taxButton('Betreuer zuweisen', () => assignComplaint(idx)));
    crows.appendChild(row);
  });
  S.penalties.forEach((p, idx) => {
    const row = document.createElement('div');
    row.className = 'taxrow penalty';
    const label = document.createElement('span');
    label.textContent = `Strafe ${p.name}: ${eur(p.amount)}`;
    row.appendChild(label);
    row.appendChild(taxButton('Zahlen', () => payPenalty(idx)));
    prows.appendChild(row);
  });
  if (S.potatoActive) {
    const prow2 = document.createElement('div');
    prow2.className = 'taxrow penalty';
    const plabel = document.createElement('span');
    plabel.textContent = `Schälpflicht: ${S.potatoPeeled}/${S.potatoTotal} Kartoffeln – Lohn 0,03 € (Küche, E halten)`;
    prow2.appendChild(plabel);
    prows.appendChild(prow2);
  }
  {
    const srow = document.createElement('div');
    srow.className = 'taxrow';
    const slabel = document.createElement('span');
    slabel.textContent = (S.peelerLv || 0) >= 5
      ? 'Schäler: Vollautomat (Stufe 5) – Pflichten erledigen sich sofort'
      : `Schäler Stufe ${S.peelerLv || 0}/5: nächste Stufe ${PEELER_NAMES[S.peelerLv || 0]} kostet ${eur(PEELER_COSTS[S.peelerLv || 0])}`;
    srow.appendChild(slabel);
    if ((S.peelerLv || 0) < 5) srow.appendChild(taxButton('Schäler kaufen', () => buyPeeler()));
    rows.appendChild(srow);
  }
  $('taxMustHire').hidden = !S.mustHireCare;
}

// Shop
const shopButtons = new Map();

function buyUpgrade(u) {
  const lvl = S[u.id];
  if (lvl >= u.max) {
    toast(`${u.name} ist schon auf MAX.`, 'bad');
    return;
  }
  const cost = upgradeCost(u);
  if (S.geld < cost) {
    toast(`Nicht genug Geld für ${u.name}.`, 'bad');
    return;
  }
  S.geld -= cost;
  S[u.id] += 1;
  clampState();
  if (u.apply) u.apply();
  toast(`${u.name} gekauft.`, 'gold');
  rewardSparkles(14);
  playActionSfx('shop');
  spawnFloater(`−${eur(cost)}`, 'neg');
  playTone('buy');
  saveState();
  updateHUD();
}

const baumarktBtns = {};
function buildShop() {
  const shop = $('shop');
  shop.innerHTML = '';
  shopButtons.clear();
  for (const u of UPGRADES) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.innerHTML = `<b>${u.name}</b><span>${u.desc}</span><span class="lvl"></span><span class="cost"></span>`;
    btn.addEventListener('click', () => buyUpgrade(u));
    shop.appendChild(btn);
    shopButtons.set(u.id, btn);
  }
  // Baumarkt-Waffen: Messer und Schlaeger wie die PS2-Fassung kaufen
  // (Slot 1/2, Pistole bleibt gesperrt). Zustand pflegt renderWeaponBar.
  const head = document.createElement('button');
  head.type = 'button';
  head.disabled = true;
  head.innerHTML = '<b>Baumarkt – Waffen</b><span>Slots 2–8 · Tasten 1–8 wechseln, F schlägt/schießt · Neu: Waffen-Willi-Shop an der Ostwand (E)</span><span class="lvl"></span><span class="cost"></span>';
  shop.appendChild(head);
  for (const slot of [1, 2, 3]) {
    const btn = document.createElement('button');
    btn.type = 'button';
    const hint = slot === 1 ? 'Slot 2 · Taste 2'
      : slot === 2 ? 'Slot 3 · Taste 3'
        : 'Slot 4 · Taste 4 · Schuss mit F';
    btn.innerHTML = `<b>${WEAPON_NAMES[slot]} kaufen</b><span>${hint}</span><span class="lvl"></span><span class="cost"></span>`;
    btn.addEventListener('click', () => buyBaumarktWeapon(slot));
    shop.appendChild(btn);
    baumarktBtns[slot] = btn;
  }
  const staffHead = document.createElement('button');
  staffHead.type = 'button';
  staffHead.disabled = true;
  staffHead.innerHTML = '<b>Personal – einstellen</b><span>Passive Automatik · Meilensteine unten links</span><span class="lvl"></span><span class="cost"></span>';
  shop.appendChild(staffHead);
  staffButtons.clear();
  for (const id of STAFF_IDS) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.innerHTML = `<b>${STAFF_NAMES[id]}</b><span>${staffDescFor(id)}</span><span class="lvl"></span><span class="cost"></span>`;
    btn.addEventListener('click', () => buyStaff(id));
    shop.appendChild(btn);
    staffButtons.set(id, btn);
  }
  buildBulliShopButtons(shop);
  buildGrantButtons(shop);
  buildFacilityButtons(shop);
}


// Personal-Shop und Meilenstein-Panel (Spiegel der PS2-Fassung):
// Einstellung wie die Upgrades (Geld reicht oder Ablehnung), laufende
// Automatik je Staffel, passive Rate im HUD und im Steuer-Panel.
const staffButtons = new Map();
const staffTimers = { kueche: 0, putzClean: 0, putzRuf: 0, sach: 0, passiveAcc: 0 };
const MILESTONE_HINTS = [
  ' (100 € verdienen)', ' (Personal einstellen)', ' (Ruf 85 erreichen)',
  ' (500 € in der Kasse)', ' (5 Stationen/Lieferungen)', ' (2. Steuerwoche)',
  ' (1.500 € in der Kasse)', ' (alle 4 Rollen aktiv)', ' (3.000 € in der Kasse)',
  ' (alle Rollen auf Stufe 3)'
];
let milestonePanelSig = '';
function staffDescFor(id) {
  if (id === 'kueche') return 'Essen-Automatik · +6/12/20 €/min';
  if (id === 'putz') return 'Müll-Automatik · +5/10/18 €/min · Ruf-Takt';
  if (id === 'sicherheit') return 'Synagogen-Zeit x1,40 · weniger Risiko';
  return 'Papiere-Automatik · +12/25/45 €/min (Ruf-Skala)';
}
function buyStaff(id) {
  const lv = Math.max(0, Math.min(3, Math.floor(S.staff[id] || 0)));
  if (lv >= 3) {
    toast(`${STAFF_NAMES[id]} ist schon auf MAX.`, 'bad');
    return false;
  }
  const cost = staffCostForRole(id);
  if (S.geld < cost) {
    toast(`Nicht genug Geld für ${STAFF_NAMES[id]} (${eur(cost)}).`, 'bad');
    playTone('bad');
    return false;
  }
  S.geld -= cost;
  S.staff[id] = lv + 1;
  clampState();
  toast(`${STAFF_NAMES[id]} eingestellt (Stufe ${lv + 1}/3).`, 'gold');
  rewardSparkles(14);
  playActionSfx('shop');
  spawnFloater(`−${eur(cost)}`, 'neg');
  playTone('buy');
  console.log(`[staff] hired role=${id} lv=${lv + 1} cost=${cost} geld=${S.geld} passive=${Math.round(staffPassivePerMin())}/min`);
  saveState();
  updateHUD();
  checkMilestones();
  return true;
}
function updateStaffSystems(dt) {
  const raw = staffPassiveRawLive();
  const facRate = facilityPassivePerMin();
  if (raw > 0 || facRate > 0) {
    staffTimers.passiveAcc += (raw * milestoneMult() * grantMult() * dt) / 60 + (facRate * dt) / 60;
    let credited = 0;
    while (staffTimers.passiveAcc >= 1) {
      const amt = Math.floor(staffTimers.passiveAcc);
      staffTimers.passiveAcc -= amt;
      S.geld += amt;
      credited += amt;
    }
    if (credited > 0) {
      console.log(`[staff] passive tick amount=${credited} rate=${Math.round(staffPassivePerMin())}/min geld=${S.geld}`);
    }
  }
  if (S.staff.kueche > 0) {
    staffTimers.kueche += dt;
    const iv = INCR_CFG.kuecheSek[S.staff.kueche - 1];
    while (staffTimers.kueche >= iv) {
      staffTimers.kueche -= iv;
      if (S.essen < (S.maxEssen || 10)) {
        S.essen += 1;
        console.log(`[staff] kueche topup lv=${S.staff.kueche} essen=${S.essen}`);
      }
    }
  }
  if (S.staff.putz > 0) {
    staffTimers.putzClean += dt;
    const ivc = INCR_CFG.putzCleanSek[S.staff.putz - 1];
    while (staffTimers.putzClean >= ivc) {
      staffTimers.putzClean -= ivc;
      const pool = stinkyPeople();
      if (pool.length) {
        setStinky(pool[0], false);
        console.log(`[staff] putz cleaned lv=${S.staff.putz}`);
      }
    }
    staffTimers.putzRuf += dt;
    while (staffTimers.putzRuf >= INCR_CFG.putzRufSek) {
      staffTimers.putzRuf -= INCR_CFG.putzRufSek;
      if (S.ruf < 95) {
        S.ruf += 1;
        console.log(`[staff] putz ruf tick ruf=${S.ruf}`);
      }
    }
  }
  if (S.staff.sach > 0) {
    staffTimers.sach += dt;
    const ivs = INCR_CFG.sachSek[S.staff.sach - 1];
    while (staffTimers.sach >= ivs) {
      staffTimers.sach -= ivs;
      const hit = allTaxEntries().find(({ entry }) => entry.paper !== 'erledigt');
      if (hit) {
        completePaperEntry(hit.entry, 'Sachbearbeiter');
        console.log(`[staff] sach paper name=${hit.entry.name} lv=${S.staff.sach}`);
      }
    }
  }
}
function renderMilestones() {
  const box = $('milestoneRows');
  const head = $('milestoneHead');
  if (!box) return;
  if (head) {
    head.textContent = `${milestoneCountForMask(S.milestoneMask)}/10 · x${milestoneMult().toFixed(2)} · Story ${S.storyChapter || 0}/15${(S.storyChapter || 0) >= 15 ? ' · Heim-Meister x1.15' : ''} · +${Math.round(staffPassivePerMin())} €/min`;
  const storyHead = document.createElement('div');
  storyHead.className = 'taxrow';
  const shLabel = document.createElement('span');
  shLabel.textContent = `Heim-Story ${S.storyChapter || 0}/15${(S.storyChapter || 0) >= 15 ? ' · Heim-Meister-Prestige +15 % aktiv' : ' · Kapitel 15 schaltet +15 % frei'}`;
  storyHead.appendChild(shLabel);
  box.appendChild(storyHead);
  STORY_CHAPTERS.slice(10).forEach((chap, j) => {
    const idx = j + 10;
    const isDone = (S.storyChapter || 0) > idx;
    const row = document.createElement('div');
    row.className = 'taxrow' + (isDone ? ' milestoneDone' : '');
    const label = document.createElement('span');
    label.textContent = `${isDone ? '✓' : '○'} ${chap.id}. ${chap.name}${chap.id === 15 ? ' (+15 % Prestige)' : ''}`;
    row.appendChild(label);
    box.appendChild(row);
  });
  }
  box.innerHTML = '';
  MILESTONE_NAMES.forEach((name, i) => {
    const isDone = !!(S.milestoneMask & (1 << i));
    const row = document.createElement('div');
    row.className = 'taxrow' + (isDone ? ' milestoneDone' : '');
    const label = document.createElement('span');
    label.textContent = `${isDone ? '✓' : '○'} ${i + 1}. ${name} (+5 %)${isDone ? '' : MILESTONE_HINTS[i]}`;
    row.appendChild(label);
    box.appendChild(row);
  });
}
function renderStaffPanel() {
  for (const id of STAFF_IDS) {
    const btn = staffButtons.get(id);
    if (!btn) continue;
    const lv = Math.max(0, Math.min(3, Math.floor(S.staff[id] || 0)));
    const maxed = lv >= 3;
    const cost = staffCostForRole(id);
    btn.disabled = maxed || S.geld < cost;
    const costEl = btn.querySelector('.cost');
    if (costEl) setText(costEl, `staffcost-${id}`, maxed ? 'MAX' : eur(cost));
    const lvlEl = btn.querySelector('.lvl');
    if (lvlEl) setText(lvlEl, `stafflvl-${id}`, `Stufe ${lv}/3`);
  }
  const sig = `${S.milestoneMask}|${S.storyChapter || 0}|${Math.round(staffPassivePerMin())}`;
  if (sig !== milestonePanelSig) {
    milestonePanelSig = sig;
    renderMilestones();
  }
}

// Illegales Roulette: 3D-Tisch, Panel, Melden/Spielen, Abwehr, Dreck.
// Das Panel wird erst bei Bedarf erzeugt (keine HTML-Aenderung noetig).
const roulette = {
  active: false,
  spotIdx: -1,
  nextAt: ROULETTE_CFG.ersterSek,
  activeUntil: 0,
  aggr: 0,
  bet: 'rot',
  stakeIdx: 1,
  scuffle: null,
  lastResult: ''
};
// Casino-Den (Spiegel von gta_gambling_den.h auf der PS2): detaillierter
// Hinterzimmer-Tisch mit Filz-Textur samt Zahlenraster, 37-Taschen-Rad,
// Rotor und Kugel, Chipstapeln, Karten, Croupier und Spielern, nackter
// Gluehbirne mit Licht und Neon-Schild. Nur sichtbar, wenn der Tisch
// aktiv steht; Ergebnis und Regeln bleiben in rouletteSpin unveraendert.
const rouletteDen = {
  rotor: null, ball: null, figures: [], bulbMat: null, lampLight: null,
  textures: [], pockets: 0, spinBoost: 0, ballAngle: 0, ballRadius: 0.305, rotorAngle: 0
};
function rouletteFeltTexture() {
  return gtaCanvas(512, 256, (g, w, h) => {
    g.fillStyle = '#136b36'; g.fillRect(0, 0, w, h);
    for (let i = 0; i < 900; i++) {
      g.fillStyle = i % 3 ? 'rgba(255,255,240,0.05)' : 'rgba(0,0,0,0.10)';
      g.fillRect((i * 53) % w, (i * 97) % h, 3, 2);
    }
    const cols = 12, rows = 3, cw = w / cols, ch = 46, y0 = 10;
    for (let col = 0; col < cols; col++) {
      for (let row = 0; row < rows; row++) {
        const num = col * 3 + row + 1;
        const c = rouletteColorOf(num);
        g.fillStyle = c === 'rot' ? '#a8231e' : '#1d1d22';
        g.fillRect(col * cw + 2, y0 + row * ch + 2, cw - 4, ch - 4);
        g.strokeStyle = '#e8e0c6'; g.lineWidth = 2;
        g.strokeRect(col * cw + 2, y0 + row * ch + 2, cw - 4, ch - 4);
        g.fillStyle = '#f5efdc';
        g.font = '800 21px "Red Hat Display", Arial, sans-serif';
        g.textAlign = 'center'; g.textBaseline = 'middle';
        g.fillText(String(num), col * cw + cw / 2, y0 + row * ch + ch / 2 + 1);
      }
    }
    const fy = 168, fh = 64, fw = w / 3;
    const fields = [
      ['#10703c', '0 - NULL 35:1'], ['#a8231e', 'ROT 1:1'], ['#1d1d22', 'SCHWARZ 1:1']
    ];
    fields.forEach(([farbe, text], k) => {
      g.fillStyle = farbe; g.fillRect(k * fw + 3, fy, fw - 6, fh);
      g.strokeStyle = '#e8e0c6'; g.lineWidth = 3;
      g.strokeRect(k * fw + 3, fy, fw - 6, fh);
      g.fillStyle = '#f5efdc';
      g.font = '800 23px "Red Hat Display", Arial, sans-serif';
      g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillText(text, k * fw + fw / 2, fy + fh / 2 + 1);
    });
  });
}
function rouletteSignTexture() {
  return gtaCanvas(512, 128, (g, w, h) => {
    g.fillStyle = '#2a0f0c'; g.fillRect(0, 0, w, h);
    g.strokeStyle = '#ff8a5c'; g.lineWidth = 6; g.strokeRect(10, 10, w - 20, h - 20);
    g.textAlign = 'center'; g.textBaseline = 'middle';
    g.fillStyle = '#ffd9a8';
    g.font = '800 42px "Red Hat Display", Arial, sans-serif';
    g.fillText('ASYLANTEN-CASINO', w / 2, 46);
    g.fillStyle = '#ff9d7a';
    g.font = '700 21px "Red Hat Display", Arial, sans-serif';
    g.fillText('ROULETTE - ROT/SCHWARZ 1:1 - NULL 35:1', w / 2, 94);
  });
}
function rouletteFigure({ skin, torso, legs, hair = 0x2e2419 }) {
  const grp = new THREE.Group();
  box(grp, 0.13, 0.70, 0.14, mat(legs), -0.10, 0.35, 0);
  box(grp, 0.13, 0.70, 0.14, mat(legs), 0.10, 0.35, 0);
  box(grp, 0.34, 0.56, 0.20, mat(torso), 0, 0.98, 0);
  box(grp, 0.24, 0.26, 0.24, mat(skin), 0, 1.42, 0);
  box(grp, 0.26, 0.09, 0.26, mat(hair), 0, 1.58, 0);
  const armL = box(grp, 0.09, 0.52, 0.10, mat(torso), -0.24, 0.98, 0.03);
  const armR = box(grp, 0.09, 0.52, 0.10, mat(torso), 0.24, 0.98, 0.03);
  grp.userData.armL = armL;
  grp.userData.armR = armR;
  return grp;
}
function rouletteMeshCount(root) {
  let n = 0;
  root.traverse((o) => { if (o.isMesh) n++; });
  return n;
}
function buildRouletteDen() {
  const woodTex = gtaCanvas(256, 256, (g, w, h) => drawWoodPattern(g, w, h));
  const feltTex = rouletteFeltTexture();
  const signTex = rouletteSignTexture();
  rouletteDen.textures.push(woodTex, feltTex, signTex);
  const woodMat = new THREE.MeshStandardMaterial({ map: woodTex, roughness: 0.8 });
  const brassMat = new THREE.MeshStandardMaterial({ color: 0xc9a227, roughness: 0.32, metalness: 0.78 });
  const feltMat = new THREE.MeshStandardMaterial({ map: feltTex, roughness: 0.95 });
  const darkWood = mat(0x60422a);
  const matRot = mat(0xb2221e), matSchwarz = mat(0x1d1d22), matGruen = mat(0x126b34);
  // Tisch: Beine, Zarge, Holzplatte und gruene Filzplatte mit Layout.
  [[-0.75, -0.42], [0.75, -0.42], [-0.75, 0.42], [0.75, 0.42]].forEach(([x, z]) =>
    box(rouletteProp, 0.10, 0.78, 0.10, darkWood, x, 0.39, z));
  box(rouletteProp, 1.6, 0.16, 0.07, woodMat, 0, 0.66, -0.42);
  box(rouletteProp, 1.6, 0.16, 0.07, woodMat, 0, 0.66, 0.42);
  box(rouletteProp, 0.07, 0.16, 0.9, woodMat, -0.75, 0.66, 0);
  box(rouletteProp, 0.07, 0.16, 0.9, woodMat, 0.75, 0.66, 0);
  box(rouletteProp, 1.7, 0.07, 1.1, woodMat, 0, 0.775, 0);
  const felt = new THREE.Mesh(new THREE.PlaneGeometry(1.6, 1.0), feltMat);
  felt.rotation.x = -Math.PI / 2;
  felt.position.y = 0.815;
  felt.receiveShadow = true;
  rouletteProp.add(felt);
  // Zahlenfelder und Wettfelder als glanzende Plaketten auf dem Filz.
  for (let num = 1; num <= 36; num++) {
    const col = Math.floor((num - 1) / 3), row = (num - 1) % 3;
    const m = rouletteColorOf(num) === 'rot' ? matRot : matSchwarz;
    box(rouletteProp, 0.055, 0.012, 0.095, m, 0.03 + col * 0.065, 0.828, -0.14 + row * 0.115);
  }
  box(rouletteProp, 0.20, 0.014, 0.12, matGruen, 0.07, 0.830, 0.375);
  box(rouletteProp, 0.20, 0.014, 0.12, matRot, 0.30, 0.830, 0.375);
  box(rouletteProp, 0.20, 0.014, 0.12, matSchwarz, 0.53, 0.830, 0.375);
  // Rad: Holzkessel, Messingring, 37 Taschen, Rotor mit Spindel, Kugel.
  const wheelG = new THREE.Group();
  wheelG.position.set(-0.42, 0.81, 0);
  rouletteProp.add(wheelG);
  cyl(wheelG, 0.32, 0.34, 0.10, woodMat, 0, 0.05, 0);
  const rim = new THREE.Mesh(new THREE.TorusGeometry(0.285, 0.022, 10, 40), brassMat);
  rim.rotation.x = Math.PI / 2;
  rim.position.y = 0.11;
  rim.castShadow = true;
  wheelG.add(rim);
  for (let idx = 0; idx < ROULETTE_POCKET_ORDER.length; idx++) {
    const a = idx * Math.PI * 2 / ROULETTE_POCKET_ORDER.length;
    const c = rouletteColorOf(ROULETTE_POCKET_ORDER[idx]);
    const m = c === 'gruen' ? matGruen : c === 'rot' ? matRot : matSchwarz;
    box(wheelG, 0.095, 0.035, 0.040, m, Math.cos(a) * 0.235, 0.115, Math.sin(a) * 0.235, -a);
    rouletteDen.pockets++;
  }
  const rotor = new THREE.Group();
  rotor.position.y = 0.17;
  wheelG.add(rotor);
  rouletteDen.rotor = rotor;
  for (let k = 0; k < 4; k++) {
    const a = k * Math.PI / 2;
    box(rotor, 0.42, 0.030, 0.055, brassMat, Math.cos(a) * 0.11, 0, Math.sin(a) * 0.11, -a);
  }
  cyl(rotor, 0.055, 0.065, 0.05, brassMat, 0, 0.01, 0);
  cyl(rotor, 0.020, 0.020, 0.13, brassMat, 0, 0.08, 0);
  const knob = new THREE.Mesh(new THREE.SphereGeometry(0.035, 14, 10), brassMat);
  knob.position.y = 0.165;
  knob.castShadow = true;
  rotor.add(knob);
  const ball = new THREE.Mesh(new THREE.SphereGeometry(0.030, 14, 10), mat(0xf5f0e1));
  ball.position.set(0.305, 0.16, 0);
  ball.castShadow = true;
  wheelG.add(ball);
  rouletteDen.ball = ball;
  // Chips, Karten, Wuerfel, Ascher und Flasche (Landkreis-Charme).
  const chipStacks = [[0.62, -0.30, 0xb2221e], [0.71, -0.17, 0x22242a], [0.54, -0.44, 0xd4aa3c]];
  for (const [sx, sz, farbe] of chipStacks) {
    for (let k = 0; k < 3; k++) cyl(rouletteProp, 0.045, 0.045, 0.016, mat(farbe), sx, 0.832 + k * 0.017, sz);
  }
  cyl(rouletteProp, 0.040, 0.040, 0.014, matRot, 0.30, 0.826, -0.46);
  cyl(rouletteProp, 0.040, 0.040, 0.014, matSchwarz, 0.38, 0.826, -0.47);
  cyl(rouletteProp, 0.040, 0.040, 0.014, mat(0xd4aa3c), 0.66, 0.826, 0.42);
  box(rouletteProp, 0.11, 0.008, 0.16, mat(0xf0ece0), 0.68, 0.824, 0.30, 0.4);
  box(rouletteProp, 0.11, 0.008, 0.16, mat(0xf0ece0), 0.74, 0.825, 0.22, -0.3);
  box(rouletteProp, 0.11, 0.008, 0.16, mat(0xebe6d7), 0.60, 0.823, 0.38, 0.9);
  box(rouletteProp, 0.040, 0.040, 0.040, mat(0xebe6d7), 0.78, 0.845, 0.05, 0.3);
  box(rouletteProp, 0.040, 0.040, 0.040, mat(0xebe6d7), 0.72, 0.845, -0.02, -0.5);
  cyl(rouletteProp, 0.055, 0.065, 0.024, mat(0x2d2d30), 0.74, 0.832, 0.44);
  box(rouletteProp, 0.11, 0.012, 0.012, mat(0xf0ece0), 0.77, 0.850, 0.40, 0.7);
  cyl(rouletteProp, 0.045, 0.050, 0.18, mat(0x1e5a32), -0.02, 0.905, 0.40);
  cyl(rouletteProp, 0.016, 0.030, 0.07, mat(0x1e5a32), -0.02, 1.02, 0.40);
  // Croupier und drei Spieler um den Tisch (wippen und wedeln mit).
  const figDefs = [
    { x: 0.05, z: -1.02, skin: 0xd8b296, torso: 0x1c1c20, legs: 0x28282c },
    { x: -0.58, z: 0.92, skin: 0xbe9676, torso: 0x666848, legs: 0x464034 },
    { x: 0.48, z: 0.92, skin: 0xd8b296, torso: 0x78583a, legs: 0x34343a },
    { x: 1.12, z: 0.02, skin: 0xa87c60, torso: 0x606e7c, legs: 0x3c3a32 }
  ];
  figDefs.forEach((def, i) => {
    const fig = rouletteFigure(def);
    fig.position.set(def.x, 0, def.z);
    fig.rotation.y = Math.atan2(-def.x, -def.z);
    rouletteProp.add(fig);
    rouletteDen.figures.push({
      group: fig, armL: fig.userData.armL, armR: fig.userData.armR, phase: i * 1.7
    });
  });
  // Haengende Gluehbirne mit Lichtkegel und Neon-Schild (Hinterzimmer).
  cyl(rouletteProp, 0.016, 0.016, 0.95, mat(0x1e1e1e), 0, 2.62, 0);
  cyl(rouletteProp, 0.07, 0.21, 0.17, mat(0x18452a), 0, 2.12, 0);
  const bulbMat = new THREE.MeshBasicMaterial({ color: 0xffd98a });
  const bulb = new THREE.Mesh(new THREE.SphereGeometry(0.060, 14, 10), bulbMat);
  bulb.position.set(0, 2.00, 0);
  rouletteProp.add(bulb);
  rouletteDen.bulbMat = bulbMat;
  const lampLight = new THREE.PointLight(0xffc98a, 8, 6.5, 1.8);
  lampLight.position.set(0, 2.00, 0);
  rouletteProp.add(lampLight);
  rouletteDen.lampLight = lampLight;
  box(rouletteProp, 1.78, 0.46, 0.05, mat(0x2a0f0c), 0, 2.02, -1.28);
  const sign = new THREE.Mesh(
    new THREE.PlaneGeometry(1.7, 0.42),
    new THREE.MeshBasicMaterial({ map: signTex })
  );
  sign.position.set(0, 2.02, -1.25);
  rouletteProp.add(sign);
  console.log(`[roulette-den] built meshes=${rouletteMeshCount(rouletteProp)} pockets=${rouletteDen.pockets} textures=${rouletteDen.textures.length}`);
}
const rouletteProp = new THREE.Group();
buildRouletteDen();
const rouletteMarker = new THREE.Mesh(
  new THREE.RingGeometry(0.55, 0.74, 32),
  new THREE.MeshBasicMaterial({ color: 0x7dff9a, transparent: true, opacity: 0.9, side: THREE.DoubleSide })
);
rouletteMarker.rotation.x = -Math.PI / 2;
rouletteMarker.position.y = 1.55;
rouletteProp.add(rouletteMarker);
rouletteProp.visible = false;
scene.add(rouletteProp);
if (new URLSearchParams(window.location.search).has('rouletteNow')) {
  roulette.nextAt = 1.5;
}
function rouletteSpot() {
  return roulette.spotIdx >= 0 ? ROULETTE_SPOTS[roulette.spotIdx] : null;
}
function rouletteSpotDist() {
  const s = rouletteSpot();
  return s ? distTo(player, s.x, s.z) : 0;
}
function rouletteNearTable() {
  return roulette.active && !roulette.scuffle && rouletteSpotDist() <= 2.8;
}
function rouletteStake() {
  return ROULETTE_STAKES[roulette.stakeIdx] || ROULETTE_STAKES[1];
}
function rouletteCycleBet() {
  if (!roulette.active || roulette.scuffle) return;
  const bets = ['rot', 'schwarz', 'null'];
  roulette.bet = bets[(bets.indexOf(roulette.bet) + 1) % bets.length];
  playTone('click');
  roulettePanelSig = '';
  renderRoulettePanel();
}
function rouletteCycleStake() {
  if (!roulette.active || roulette.scuffle) return;
  roulette.stakeIdx = (roulette.stakeIdx + 1) % ROULETTE_STAKES.length;
  playTone('click');
  roulettePanelSig = '';
  renderRoulettePanel();
}
function rouletteEndTable() {
  roulette.active = false;
  rouletteDen.spinBoost = 0;
  roulette.spotIdx = -1;
  roulette.scuffle = null;
  roulette.aggr = 0;
  roulette.activeUntil = 0;
  rouletteProp.visible = false;
  roulette.nextAt = elapsedGlobal + ROULETTE_CFG.intervallSek;
  roulettePanelSig = '';
  renderRoulettePanel();
}
function rouletteTrigger() {
  const idx = Math.floor(Math.random() * ROULETTE_SPOTS.length);
  const spot = ROULETTE_SPOTS[idx];
  roulette.active = true;
  roulette.spotIdx = idx;
  roulette.aggr = 0;
  roulette.scuffle = null;
  roulette.activeUntil = elapsedGlobal + ROULETTE_CFG.zeitSek;
  roulette.lastResult = '';
  rouletteProp.position.set(spot.propX, FLOOR_Y, spot.propZ);
  rouletteProp.visible = true;
  const dist = Math.round(distTo(player, spot.x, spot.z));
  toast(`Illegales Roulette: ${spot.label} (${dist} m). Hingehen – melden oder spielen!`, 'bad');
  playTone('bad');
  console.log(`[roulette] triggered spot=${idx} name=${spot.id} dist=${dist}`);
  roulettePanelSig = '';
  renderRoulettePanel();
  updateHUD();
}
function rouletteReport() {
  if (!roulette.active || roulette.scuffle) return;
  if (!rouletteNearTable()) {
    toast('Geh zum Roulette-Tisch, um zu melden oder zu spielen.', 'bad');
    playTone('bad');
    return;
  }
  const spot = rouletteSpot();
  const fine = ROULETTE_CFG.meldeStrafe;
  let booked = 0;
  if (S.geld >= fine) {
    S.geld -= fine;
  } else {
    booked = fine - S.geld;
    if (!Array.isArray(S.penalties)) S.penalties = [];
    S.penalties.push({ name: 'Landkreis-Strafe', amount: booked, kind: 'roulette' });
    S.geld = 0;
  }
  S.ruf = Math.max(0, Math.min(100, S.ruf + ROULETTE_CFG.meldeRuf));
  let complaintMade = false;
  if (Math.random() * 100 < ROULETTE_CFG.beschwerdeChance && taxResidents.length) {
    const entry = taxResidents.find((e) => e && typeof e.name === 'string');
    if (entry && !complaints.some((c) => c.entry === entry)) {
      complaints.push({ entry, name: entry.name, anzeige: false });
      entry.complaints = (entry.complaints || 0) + 1;
      complaintMade = true;
    }
  }
  playTone('bad');
  toast(
    `Security hat den Tisch geräumt. Der Landkreis straft dich: −${eur(fine)}, Ruf ${ROULETTE_CFG.meldeRuf}.`
    + (complaintMade ? ' Ein Bewohner beschwert sich zusätzlich!' : '')
    + (booked > 0 ? ` Fehlende ${eur(booked)} stehen als Strafe im Steuer-Panel.` : ''),
    'gold'
  );
  console.log(`[roulette] reported spot=${spot ? spot.id : '?'} fine=${fine} ruf_delta=${ROULETTE_CFG.meldeRuf} complaint=${complaintMade ? 1 : 0} geld=${S.geld} ruf=${S.ruf}`);
  rouletteEndTable();
  saveState();
  updateHUD();
}
let roulBigWinTimes = []; // Chunk 3: Grossgewinn-Zeiten (>30 netto, 120-s-Fenster, transient)
function rouletteSpin(forcedNum) {
  if (!roulette.active || roulette.scuffle) return false;
  if (!rouletteNearTable()) {
    toast('Geh zum Roulette-Tisch, um zu spielen.', 'bad');
    playTone('bad');
    return false;
  }
  if (channel || paperChannel || potatoPeeling || comicActive) {
    toast('Gerade gebunden – erst die Aufgabe fertig machen.', 'bad');
    return false;
  }
  const stake = rouletteStake();
  const bet = roulette.bet;
  if (S.geld < stake) {
    toast(`Geld fehlt für den Einsatz (${eur(stake)}).`, 'bad');
    playTone('bad');
    return false;
  }
  S.geld -= stake;
  const num = typeof forcedNum === 'number'
    ? ((Math.floor(forcedNum) % 37) + 37) % 37
    : Math.floor(Math.random() * 37);
  const col = rouletteColorOf(num);
  const ret = rouletteReturnTotal(bet, stake, num);
  const net = ret - stake;
  if (ret > 0) S.geld += Math.round(ret * milestoneMult());
  if (net > 0) {
    roulette.aggr = Math.max(0, Math.min(100, roulette.aggr + Math.max(0, rouletteAggrGain(stake, net) + razorRouletteDelta())));
    mobProvokeWeb(MOB_KIND_ROULETTE_WIN, player.position.x, player.position.z, net >= 200 ? 2 : 1); // GTA-MOB Roulette-Gewinn
    if (net > 30) { // Chunk 3 (P1-5): dritter Grossgewinn in 120 s -> Sev 3 zusaetzlich
      roulBigWinTimes = roulBigWinTimes.filter((t) => elapsedGlobal - t <= 120);
      roulBigWinTimes.push(elapsedGlobal);
      if (roulBigWinTimes.length >= 3) {
        mobProvokeWeb(MOB_KIND_ROULETTE_WIN, player.position.x, player.position.z, 3);
        toast('Der sahnt schon wieder ab! Drei Großgewinne – die Meute merkt sich das.', 'bad');
        console.log(`[roulette] bigwin third net=${net} aggr=${roulette.aggr}`);
      }
    }
  }
  const colName = col === 'gruen' ? 'Grün' : col === 'rot' ? 'Rot' : 'Schwarz';
  const betName = rouletteBetLabel(bet);
  roulette.lastResult = `${num} ${colName} – Einsatz ${eur(stake)} auf ${betName}: ${net > 0 ? '+' : ''}${eur(net)} · Aggression ${roulette.aggr}/${ROULETTE_CFG.aggrSchwelle}`;
  toast(roulette.lastResult, net > 0 ? 'gold' : 'bad');
  if (net > 0) {
    rewardSparkles(16);
    spawnFloater(`+${eur(net)}`, 'pos');
    playTone('coin');
  } else {
    spawnFloater(`−${eur(stake)}`, 'neg');
    playTone('bad');
  }
  console.log(`[roulette] spin bet=${bet} stake=${stake} num=${num} color=${col} return=${ret} net=${net} aggr=${roulette.aggr} geld=${S.geld}`);
  if (net > 0 && roulette.aggr >= ROULETTE_CFG.aggrSchwelle) {
    roulette.scuffle = { taps: 0, need: ROULETTE_CFG.abwehrTaps, endsAt: elapsedGlobal + ROULETTE_CFG.abwehrSek };
    roulette.lastResult += ` · Bewohner wütend! Abwehr: schnell E tippen (${ROULETTE_CFG.abwehrTaps}× in ${ROULETTE_CFG.abwehrSek}s, keine Waffe).`;
    toast('Abwehr! Schnell E tippen – ohne Waffe!', 'bad');
    wantedRaise('roulette');
    playTone('bad');
    console.log(`[roulette] scuffle start aggr=${roulette.aggr} need=${ROULETTE_CFG.abwehrTaps}`);
  }
  rouletteDen.spinBoost = 2.4;
  rouletteDen.ballRadius = 0.305;
  console.log(`[roulette-den] spin boost num=${num} pockets=${rouletteDen.pockets}`);
  roulettePanelSig = '';
  renderRoulettePanel();
  saveState();
  updateHUD();
  return true;
}
function rouletteScuffleTap() {
  if (!roulette.scuffle) return false;
  roulette.scuffle.taps += 1;
  playTone('click');
  roulettePanelSig = '';
  renderRoulettePanel();
  return true;
}
function rouletteScuffleTapOnInteract() {
  return rouletteScuffleTap();
}
function rouletteResolveScuffle() {
  const sc = roulette.scuffle;
  if (!sc) return;
  const taps = sc.taps;
  const need = sc.need;
  roulette.scuffle = null;
  if (taps >= need) {
    roulette.aggr = 0;
    mobCalmWeb(6, 4, 'ROULETTE-ABWEHR');
    roulette.lastResult = 'Abwehr geschafft – Gewinn bleibt! Weiter spielen oder gehen.';
    toast(roulette.lastResult, 'ok');
    playTone('ok');
    console.log(`[roulette] scuffle won taps=${taps} need=${need} geld=${S.geld}`);
    roulettePanelSig = '';
    renderRoulettePanel();
    saveState();
    updateHUD();
    return;
  }
  const robbed = Math.min(S.geld, Math.round(rouletteRobberyAmount(S.geld, ROULETTE_CFG.raubProzent) * robberyFactorForLv(S.staff.sicherheit)));
  S.geld -= robbed;
  S.playerDirtyTimer = ROULETTE_CFG.beschmutztSek;
  S.ruf = Math.max(0, Math.min(100, S.ruf - 6));
  mobProvokeWeb(MOB_KIND_DISTURBANCE, player.position.x, player.position.z, 1); // GTA-MOB: kein Extra-Geld, nur Stimmung
  const spot = rouletteSpot();
  toast(`Beraubt und beschmutzt! −${eur(robbed)}, Ruf −6. Duschen machen sauber (Arbeit langsamer).`, 'bad');
  playTone('bad');
  console.log(`[roulette] scuffle lost spot=${spot ? spot.id : '?'} taps=${taps} need=${need} robbed=${robbed} dirty=${ROULETTE_CFG.beschmutztSek} geld=${S.geld} ruf=${S.ruf}`);
  rouletteEndTable();
  saveState();
  updateHUD();
}
function updateRoulette(dt) {
  if (S.playerDirtyTimer > 0) {
    const before = S.playerDirtyTimer;
    const d = distTo(player, STATIONS.shower.x, STATIONS.shower.z);
    S.playerDirtyTimer = rouletteDirtyAfterShower(S.playerDirtyTimer, d);
    if (S.playerDirtyTimer <= 0 && before > 0) {
      toast('Sauber geduscht – Beschmutzung weg.', 'ok');
      spawnFloater('Sauber!', 'pos');
      playTone('ok');
      console.log(`[roulette] dirty shower_cleared before=${before}`);
      saveState();
    } else {
      S.playerDirtyTimer = Math.max(0, S.playerDirtyTimer - dt);
      if (S.playerDirtyTimer === 0) console.log('[roulette] dirty expired by time');
    }
  }
  if (roulette.active) {
    rouletteMarker.rotation.z += dt * 2.4;
    rouletteMarker.position.y = 1.55 + Math.sin(elapsedGlobal * 4) * 0.12;
    if (rouletteDen.rotor) {
      const boosting = rouletteDen.spinBoost > 0;
      if (boosting) rouletteDen.spinBoost = Math.max(0, rouletteDen.spinBoost - dt);
      const speed = boosting ? 6.5 : 1.1;
      rouletteDen.rotorAngle += dt * speed;
      rouletteDen.rotor.rotation.y = -rouletteDen.rotorAngle;
      rouletteDen.ballAngle -= dt * (speed * 1.6 + 1.2);
      if (!boosting) {
        rouletteDen.ballRadius += (0.235 - rouletteDen.ballRadius) * Math.min(1, dt * 0.6);
      }
      if (rouletteDen.ball) {
        rouletteDen.ball.position.set(
          Math.cos(rouletteDen.ballAngle) * rouletteDen.ballRadius,
          0.16,
          Math.sin(rouletteDen.ballAngle) * rouletteDen.ballRadius);
      }
      for (const fig of rouletteDen.figures) {
        fig.group.position.y = Math.abs(Math.sin(elapsedGlobal * 2.2 + fig.phase)) * 0.03;
        if (fig.armL) fig.armL.rotation.x = Math.sin(elapsedGlobal * 3.1 + fig.phase) * 0.18;
        if (fig.armR) fig.armR.rotation.x = Math.sin(elapsedGlobal * 2.7 + fig.phase + 1.3) * 0.18;
      }
      if (rouletteDen.lampLight) {
        const dip = Math.sin(elapsedGlobal * 23.7) > 0.985 ? 3.5 : 0;
        rouletteDen.lampLight.intensity = 8 + Math.sin(elapsedGlobal * 31) * 1.2 - dip;
      }
      if (rouletteDen.bulbMat) {
        const lvl = 0.85 + 0.15 * Math.sin(elapsedGlobal * 27.3);
        rouletteDen.bulbMat.color.setRGB(lvl, 0.85 * lvl, 0.54 * lvl);
      }
    }
    if (roulette.scuffle) {
      if (elapsedGlobal >= roulette.scuffle.endsAt) rouletteResolveScuffle();
    } else if (elapsedGlobal >= roulette.activeUntil) {
      const spot = rouletteSpot();
      console.log(`[roulette] timeout spot=${spot ? spot.id : '?'} table cleared`);
      rouletteEndTable();
      toast('Die Roulette-Runde hat den Tisch abgebaut.');
    }
    return;
  }
  if (elapsedGlobal >= roulette.nextAt) {
    if (elapsedGlobal < ROULETTE_CFG.ersterSek || taxDialogOpen || eventState.def || channel || paperChannel || potatoPeeling || comicActive) {
      roulette.nextAt = elapsedGlobal + 5;
      return;
    }
    rouletteTrigger();
  }
}
let roulettePanelEl = null;
let roulettePanelSig = '';
function rouletteButton(text, onTap, active = false) {
  const b = document.createElement('button');
  b.type = 'button';
  b.textContent = text;
  b.style.cssText = 'font:inherit;font-weight:700;padding:8px 10px;border-radius:8px;border:2px solid #10231a;background:'
    + (active ? '#ffd166' : '#f3f0e6') + ';color:#1d2b20;cursor:pointer;';
  b.addEventListener('pointerdown', (e) => { e.preventDefault(); onTap(); });
  return b;
}
function ensureRoulettePanel() {
  if (roulettePanelEl) return roulettePanelEl;
  const el = document.createElement('section');
  el.id = 'roulettePanel';
  el.setAttribute('aria-live', 'assertive');
  el.style.cssText = 'position:fixed;z-index:40;left:50%;transform:translateX(-50%);bottom:calc(150px + env(safe-area-inset-bottom));width:min(540px,calc(100vw - 20px));background:rgba(20,42,30,0.92);border:1px solid rgba(125,255,154,0.45);border-top:5px solid #2fae5f;color:#f3f0e6;padding:10px 12px 12px;box-shadow:0 8px 28px rgba(0,0,0,0.45);';
  el.style.display = 'none';
  document.body.appendChild(el);
  roulettePanelEl = el;
  return el;
}
function renderRoulettePanel() {
  const panel = ensureRoulettePanel();
  const timeLeft = roulette.scuffle ? Math.max(0, roulette.scuffle.endsAt - elapsedGlobal) : 0;
  const sig = [
    roulette.active ? 1 : 0, roulette.spotIdx, Math.round(rouletteSpotDist()),
    roulette.bet, roulette.stakeIdx, roulette.aggr,
    roulette.scuffle ? roulette.scuffle.taps : -1, Math.ceil(timeLeft * 5),
    Math.ceil(S.playerDirtyTimer || 0), roulette.lastResult
  ].join('|');
  if (sig === roulettePanelSig) return;
  roulettePanelSig = sig;
  if (!roulette.active) {
    panel.style.display = 'none';
    panel.innerHTML = '';
    return;
  }
  panel.style.display = '';
  panel.innerHTML = '';
  const spot = rouletteSpot();
  const title = document.createElement('h2');
  title.style.cssText = 'margin:2px 0 6px;font-size:18px;line-height:1.15;';
  title.textContent = `Illegales Roulette – ${spot ? spot.label : '?'} (${Math.round(rouletteSpotDist())} m)`;
  panel.appendChild(title);
  const result = document.createElement('p');
  result.style.cssText = 'margin:0 0 6px;font-size:13px;color:#cfe8d4;';
  result.textContent = roulette.lastResult
    || 'Security kann den Tisch räumen (Melden) – oder spiel mit. Gewinne machen die Bewohner wütend!';
  panel.appendChild(result);
  const rules = document.createElement('p');
  rules.style.cssText = 'margin:0 0 6px;font-size:12px;color:#9db8a6;';
  rules.textContent = 'Rot/Schwarz 1:1 (18/37 ≈ 48,65 %) · Null 35:1 (1/37 ≈ 2,70 %). Einsatz wird abgezogen, Auszahlung ×2 bzw. ×36.';
  panel.appendChild(rules);
  const aggrText = document.createElement('div');
  aggrText.style.cssText = 'font-size:12px;font-weight:700;color:' + (roulette.aggr >= ROULETTE_CFG.aggrSchwelle ? '#ff9d8a' : '#ffd166') + ';';
  aggrText.textContent = `Aggression ${roulette.aggr}/${ROULETTE_CFG.aggrSchwelle}`;
  panel.appendChild(aggrText);
  const aggrWrap = document.createElement('div');
  aggrWrap.style.cssText = 'height:8px;background:rgba(0,0,0,0.45);border-radius:99px;overflow:hidden;margin:3px 0 8px;';
  const aggrBar = document.createElement('div');
  aggrBar.style.cssText = 'height:100%;background:#e4572e;width:' + Math.max(0, Math.min(100, roulette.aggr)) + '%;';
  aggrWrap.appendChild(aggrBar);
  panel.appendChild(aggrWrap);
  if (roulette.scuffle) {
    const scText = document.createElement('p');
    scText.style.cssText = 'margin:0 0 8px;font-size:14px;font-weight:800;color:#ffb59d;';
    scText.textContent = `ABWEHR! Schnell E oder Button tippen: ${roulette.scuffle.taps}/${roulette.scuffle.need} in ${timeLeft.toFixed(1)}s – keine Waffe!`;
    panel.appendChild(scText);
    const tapBtn = rouletteButton('Abwehr-Tap', () => rouletteScuffleTap(), true);
    tapBtn.style.width = '100%';
    panel.appendChild(tapBtn);
    return;
  }
  const betRow = document.createElement('div');
  betRow.style.cssText = 'display:flex;gap:6px;flex-wrap:wrap;align-items:center;margin-bottom:6px;';
  const betLabel = document.createElement('span');
  betLabel.textContent = 'Farbe (R):';
  betRow.appendChild(betLabel);
  for (const b of ['rot', 'schwarz', 'null']) {
    betRow.appendChild(rouletteButton(
      b === 'null' ? 'Null 35:1' : rouletteBetLabel(b),
      () => { roulette.bet = b; playTone('click'); roulettePanelSig = ''; renderRoulettePanel(); },
      roulette.bet === b
    ));
  }
  panel.appendChild(betRow);
  const stakeRow = document.createElement('div');
  stakeRow.style.cssText = 'display:flex;gap:6px;flex-wrap:wrap;align-items:center;margin-bottom:8px;';
  const stakeLabel = document.createElement('span');
  stakeLabel.textContent = 'Einsatz (Q):';
  stakeRow.appendChild(stakeLabel);
  ROULETTE_STAKES.forEach((s, i) => {
    stakeRow.appendChild(rouletteButton(eur(s), () => {
      roulette.stakeIdx = i; playTone('click'); roulettePanelSig = ''; renderRoulettePanel();
    }, roulette.stakeIdx === i));
  });
  panel.appendChild(stakeRow);
  const actRow = document.createElement('div');
  actRow.style.cssText = 'display:flex;gap:6px;flex-wrap:wrap;';
  const spinBtn = rouletteButton('Drehen (E am Tisch)', () => rouletteSpin(), true);
  const reportBtn = rouletteButton('Melden (Security)', () => rouletteReport());
  actRow.appendChild(spinBtn);
  actRow.appendChild(reportBtn);
  panel.appendChild(actRow);
  const hint = document.createElement('p');
  hint.style.cssText = 'margin:8px 0 0;font-size:12px;color:#9db8a6;';
  hint.textContent = `Melden kostet ${eur(ROULETTE_CFG.meldeStrafe)} Strafe und Ruf ${ROULETTE_CFG.meldeRuf} (Landkreis) – Beschwerde möglich.`;
  panel.appendChild(hint);
}
let rouletteBadgeEl = null;
let rouletteBadgeSig = '';
function renderRouletteBadge() {
  if (!rouletteBadgeEl) {
    const el = document.createElement('div');
    el.id = 'rouletteBadge';
    el.style.cssText = 'position:fixed;z-index:40;left:50%;transform:translateX(-50%);top:86px;background:rgba(92,32,18,0.92);border:1px solid rgba(255,157,120,0.6);color:#ffd9c9;padding:5px 12px;border-radius:99px;font-size:13px;font-weight:800;display:none;';
    document.body.appendChild(el);
    rouletteBadgeEl = el;
  }
  const secs = Math.ceil(S.playerDirtyTimer || 0);
  const sig = String(secs);
  if (sig === rouletteBadgeSig) return;
  rouletteBadgeSig = sig;
  if (secs > 0) {
    rouletteBadgeEl.style.display = '';
    rouletteBadgeEl.textContent = `Beschmutzt! Duschen (${secs}s) – Arbeit langsamer.`;
  } else {
    rouletteBadgeEl.style.display = 'none';
  }
}


// Privates Vermoegen: Kauf, Zuhause-Aktionen, Ueberfall, Entzug, Seminar.
// Haus/Auto per Shop-Knoepfe oder E an der Modell-Ecke (PRIV_HAUS_POS).
let wealthHomeIdx = 0;
let robberyOpen = false;
let seminarChannel = null;
let entzugToastT = 0;
function nearPrivSpot() {
  const dH = distTo(player, PRIV_HAUS_POS.x, PRIV_HAUS_POS.z);
  const dA = distTo(player, PRIV_AUTO_POS.x, PRIV_AUTO_POS.z);
  if (dA <= 2.4 && dA < dH) {
    const a = S.privAutoStufe || 0;
    return { kind: 'auto', hint: a >= 3 ? 'Luxus-Wagen (MAX)' : `Auto: ${PRIV_AUTO_NAME[a + 1]} ${eur(PRIV_AUTO_PREIS[a + 1])}` };
  }
  if (dH <= 2.4) {
    const h = S.privHausStufe || 0;
    if (h < 1) return { kind: 'haus', hint: `Privathaus ${eur(PRIV_HAUS_PREIS[1])}` };
    return { kind: 'haus', hint: `Zuhause: ${['Schlafen', 'Essen', 'Duschen'][wealthHomeIdx % 3]}` };
  }
  return null;
}
function buyPrivHaus() {
  const h = S.privHausStufe || 0;
  if (h >= 3) { toast('Villa ist schon MAX.', 'bad'); return; }
  const price = PRIV_HAUS_PREIS[h + 1];
  if (S.geld < price) { toast(`Privathaus kostet ${eur(price)}. Geld fehlt.`, 'bad'); return; }
  S.geld -= price;
  S.privHausStufe = h + 1;
  syncWealthMeshes();
  toast(`Privathaus gekauft: ${PRIV_HAUS_NAME[h + 1]} (Wohlstand ${eur(privWohlstand())}).`, 'gold');
  console.log(`[wealth] priv house bought stufe=${h + 1} preis=${price} geld=${S.geld} wohlstand=${privWohlstand()}`);
  playTone('buy');
  saveState();
  updateHUD();
}
function buyPrivAuto() {
  const a = S.privAutoStufe || 0;
  if (a >= 3) { toast('Luxus-Wagen ist schon MAX.', 'bad'); return; }
  const price = PRIV_AUTO_PREIS[a + 1];
  if (S.geld < price) { toast(`Privatauto kostet ${eur(price)}. Geld fehlt.`, 'bad'); return; }
  S.geld -= price;
  S.privAutoStufe = a + 1;
  syncWealthMeshes();
  toast(`Privatauto gekauft: ${PRIV_AUTO_NAME[a + 1]} (Wohlstand ${eur(privWohlstand())}).`, 'gold');
  console.log(`[wealth] priv car bought stufe=${a + 1} preis=${price} geld=${S.geld} wohlstand=${privWohlstand()}`);
  playTone('buy');
  saveState();
  updateHUD();
}
function requirePrivHaus() {
  if ((S.privHausStufe || 0) < 1) { toast('Erst ein Privathaus kaufen.', 'bad'); return false; }
  return true;
}
function homeSleep() {
  if (!requirePrivHaus()) return;
  S.zufrieden = Math.min(100, (S.zufrieden || 0) + 4);
  S.ruf = Math.min(100, (S.ruf || 0) + 2);
  toast('Ausgeschlafen im Privathaus. Energie und Ruf steigen.', 'ok');
  console.log(`[wealth] home sleep ruf=${S.ruf} zufrieden=${S.zufrieden}`);
  playTone('ok');
  saveState();
  updateHUD();
}
function homeEat() {
  if (!requirePrivHaus()) return;
  if (S.essen < (S.maxEssen || 10)) S.essen += 1;
  S.zufrieden = Math.min(100, (S.zufrieden || 0) + 1);
  S.ruf = Math.min(100, (S.ruf || 0) + 1);
  toast('Zuhause gegessen.', 'ok');
  console.log(`[wealth] home eat essen=${S.essen} ruf=${S.ruf}`);
  playTone('ok');
  saveState();
  updateHUD();
}
function homeShower() {
  if (!requirePrivHaus()) return;
  if (S.hygiene < (S.maxHygiene || 10)) S.hygiene += 1;
  S.zufrieden = Math.min(100, (S.zufrieden || 0) + 1);
  S.ruf = Math.min(100, (S.ruf || 0) + 1);
  toast('Zuhause geduscht. Frisch!', 'ok');
  console.log(`[wealth] home shower hygiene=${S.hygiene} ruf=${S.ruf}`);
  playTone('ok');
  saveState();
  updateHUD();
}
function privHausInteract() {
  const spot = nearPrivSpot();
  if (!spot) return false;
  if (spot.kind === 'auto') { buyPrivAuto(); return true; }
  if ((S.privHausStufe || 0) < 1) { buyPrivHaus(); return true; }
  const acts = [homeSleep, homeEat, homeShower];
  const fn = acts[wealthHomeIdx % 3];
  wealthHomeIdx += 1;
  fn();
  return true;
}
function buyWealthSupply(kind) {
  // Substanz (Chunk 1): Gate gefallen – nur Geld zaehlt. 1 = Schachtel, 2 = Bier, 3 = Wodka.
  const cost = kind === 1 ? ZIG_KOSTEN : kind === 3 ? WODKA_KOSTEN : BIER_KOSTEN;
  const was = kind === 1 ? 'Schachtel' : kind === 3 ? 'Wodka' : 'Bier';
  if (S.geld < cost) { toast(`Geld fehlt für ${was} (${eur(cost)}).`, 'bad'); playTone('bad'); return; }
  S.geld -= cost;
  if (kind === 1) {
    if (!S.inventory) S.inventory = defaultState().inventory;
    S.inventory.zig = (S.inventory.zig || 0) + 1;
    while ((S.inventory.zig || 0) > 0 && (S.zigStock || 0) <= SUB_PACK_SIZE - 1) {
      S.inventory.zig -= 1;
      subAddStock(SUB_PACK_SIZE);
    }
    if ((S.stressStatus || 0) === 1) S.entzugTimer = ENTZUG_SEK;
    toast(`Schachtel gekauft (-${eur(cost)}). Kippen-Vorrat: ${S.zigStock || 0}.`, 'ok');
  } else {
    if (!S.inventory) S.inventory = defaultState().inventory;
    const id = kind === 3 ? 'wodka' : 'bier';
    S.inventory[id] = (S.inventory[id] || 0) + 1;
    if ((S.stressStatus || 0) === 2) S.entzugTimer = ENTZUG_SEK;
    toast(`${was} gekauft (-${eur(cost)}). Im Inventar trinken.`, 'ok');
  }
  console.log(`[wealth] supply bought kind=${kind} kosten=${cost} timer=${S.entzugTimer} geld=${S.geld}`);
  console.log(`[substance] buy kind=${kind} kosten=${cost} geld=${S.geld} stock=${S.zigStock || 0} peg=${Math.round(S.alkPeg || 0)}`);
  playTone('buy');
  saveState();
  updateHUD();
}
function enrollSeminar() {
  if (!S.stressStatus) { toast('Kein Seminar nötig. Du bist gesund.', 'bad'); return; }
  if (S.seminarActive) { toast(`Seminar läuft: Check-in ${S.seminarCheckins}/${SEMINAR_TAGE} an der Beratung.`, 'bad'); return; }
  if (S.geld < SEMINAR_KOSTEN) { toast(`Seminar kostet ${eur(SEMINAR_KOSTEN)}. Geld fehlt.`, 'bad'); return; }
  S.geld -= SEMINAR_KOSTEN;
  S.seminarActive = true;
  S.seminarCheckins = 0;
  S.seminarLastDay = 0;
  toast(`Reha-Seminar gebucht: ${SEMINAR_TAGE} Tage, je Tag ein Check-in an der Beratung. Am Ende: Gutachten (${GUTACHTEN_PCT}%).`, 'gold');
  console.log(`[wealth] seminar enrolled kosten=${SEMINAR_KOSTEN} tage=${SEMINAR_TAGE} stress=${S.stressStatus} geld=${S.geld}`);
  playTone('buy');
  saveState();
  updateHUD();
}
function startSeminarCheckin() {
  if (!S.seminarActive) { enrollSeminar(); return; }
  if (S.seminarLastDay === (S.dayNum || 1)) { toast('Heute schon da. Morgen wiederkommen.', 'bad'); return; }
  if (distTo(player, STATIONS.office.x, STATIONS.office.z) > 2.7) { toast('Check-in an der Beratung machen (nah an die Station).', 'bad'); return; }
  seminarChannel = { progress: 0, duration: 1.6 };
  console.log(`[wealth] seminar checkin start day=${S.dayNum} nr=${(S.seminarCheckins || 0) + 1}`);
  updateHUD();
}
function completeSeminarCheckin() {
  S.seminarCheckins = (S.seminarCheckins || 0) + 1;
  S.seminarLastDay = S.dayNum || 1;
  console.log(`[wealth] seminar checkin done day=${S.dayNum} count=${S.seminarCheckins}/${SEMINAR_TAGE}`);
  if (S.seminarCheckins < SEMINAR_TAGE) {
    toast(`Check-in ${S.seminarCheckins}/${SEMINAR_TAGE} geschafft. Morgen wiederkommen.`, 'ok');
    playTone('ok');
    saveState();
    updateHUD();
    return;
  }
  const roll = Math.random() * 100;
  const pass = gutachtenBestandenFuer(roll);
  S.seminarActive = false;
  S.seminarCheckins = 0;
  S.seminarLastDay = 0;
  if (pass) {
    S.stressStatus = 0;
    S.entzugTimer = 0;
    S.ruf = Math.min(100, (S.ruf || 0) + 10);
    toast('Gutachten bestanden! Heilung geschafft. Ruf +10.', 'gold');
    console.log(`[wealth] assessment pass roll=${Math.round(roll)} stress=0 ruf=${S.ruf}`);
    playTone('coin');
  } else {
    toast(`Gutachten nicht bestanden (${GUTACHTEN_PCT}%). Seminar war umsonst – neu buchen (${eur(SEMINAR_KOSTEN)}).`, 'bad');
    console.log(`[wealth] assessment fail roll=${Math.round(roll)} stress=${S.stressStatus} restart=1`);
    playTone('bad');
  }
  saveState();
  updateHUD();
}
function triggerRobbery() {
  const w = privWohlstand();
  const p = raubPctFuer(w);
  robberyOpen = true;
  $('eventTitle').textContent = 'Überfall! Einbrecher im Haus';
  $('eventText').textContent = `Wohlstand ${eur(w)} · Tagesrisiko ${p.toFixed(1).replace('.', ',')}% · Was tust du?`;
  const wrap = $('eventChoices');
  wrap.innerHTML = '';
  const opts = [
    { label: 'Verhandeln / Teil abgeben', hint: `${RAUB_VERHANDELN_PCT}% Erfolg · 10% Geld abgeben`, fn: () => resolveRobbery(0) },
    { label: 'Aktiv abwehren', hint: `${raubAbwehrChance()}% Erfolg · Geschick`, fn: () => resolveRobbery(1) },
    { label: 'Hilfe rufen / fliehen', hint: `${RAUB_FLUCHT_PCT}% Erfolg`, fn: () => resolveRobbery(2) }
  ];
  for (const o of opts) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.innerHTML = '<b></b><span></span>';
    btn.querySelector('b').textContent = o.label;
    btn.querySelector('span').textContent = o.hint;
    btn.addEventListener('click', o.fn);
    wrap.appendChild(btn);
  }
  $('eventCard').hidden = false;
  $('eventTimerText').textContent = 'Wahl!';
  $('eventTimerBar').style.width = '100%';
  eventMarker.position.set(player.position.x, FLOOR_Y + 3.0, player.position.z);
  eventMarker.visible = true;
  console.log(`[wealth] robbery triggered day=${S.dayNum} wohlstand=${w} pct=${p.toFixed(1)}`);
  toast('Überfall! Entscheide dich oben.', 'bad');
  playTone('bad');
}
function resolveRobbery(choice) {
  if (!robberyOpen) return;
  robberyOpen = false;
  const chances = [RAUB_VERHANDELN_PCT, raubAbwehrChance(), RAUB_FLUCHT_PCT];
  const roll = Math.floor(Math.random() * 100);
  const win = roll < chances[choice];
  let result = '';
  let kind = 'ok';
  if (win) {
    if (choice === 0) {
      const teil = Math.floor(S.geld * RAUB_TEIL_PCT / 100);
      S.geld -= teil;
      S.ruf = Math.min(100, (S.ruf || 0) + 1);
      result = `Verhandelt: ${eur(teil)} abgegeben, Einbrecher weg.`;
    } else if (choice === 1) {
      S.ruf = Math.min(100, (S.ruf || 0) + 3);
      result = 'Abwehr geschafft! Einbrecher flieht, alles bleibt.';
    } else {
      S.ruf = Math.min(100, (S.ruf || 0) + 1);
      result = 'Hilfe kam schnell: Einbrecher geschnappt.';
    }
  } else {
    const dieb = Math.min(S.geld, Math.floor(S.geld * RAUB_DIEBSTAHL_PCT / 100));
    S.geld -= dieb;
    const brutto = privWohlstandBrutto();
    const schadenZuw = Math.min(privWohlstand(), Math.floor(brutto * RAUB_SCHADEN_PCT / 100));
    S.privSchaden = Math.min(brutto, (S.privSchaden || 0) + schadenZuw);
    let folge = '';
    if (!S.stressStatus && Math.random() * 100 < FOLGE_CHANCE_PCT) {
      S.stressStatus = 1 + Math.floor(Math.random() * 3);
      S.entzugTimer = S.stressStatus === 3 ? 0 : ENTZUG_SEK;
      folge = ` Folgestörung: ${STRESS_NAME[S.stressStatus]}.`;
      console.log(`[wealth] stress started status=${S.stressStatus} name=${STRESS_NAME[S.stressStatus]}`);
    }
    result = `Einbrecher entkommt: -${eur(dieb)} Geld, ${eur(schadenZuw)} Schaden.${folge}`;
    kind = 'bad';
  }
  $('eventCard').hidden = true;
  eventMarker.visible = false;
  console.log(`[wealth] robbery resolved choice=${choice} chance=${chances[choice]} roll=${roll} win=${win ? 1 : 0} geld=${S.geld} schaden=${S.privSchaden} stress=${S.stressStatus || 0}`);
  toast(result, kind);
  playTone(win ? 'ok' : 'bad');
  saveState();
  updateHUD();
}
function updateWealth(dt) {
  S.dayT = (S.dayT || 0) + dt;
  if (S.dayT >= WEB_TAG_SEK) {
    S.dayT -= WEB_TAG_SEK;
    S.dayNum = (S.dayNum || 1) + 1;
    subNewDay(); // Substanz: Tageszaehler fuer Sucht-Folgen
    if (S.razorBlood === 1) { // Razor: Blutspur am Morgen als Beschwerde
      S.razorBlood = 0;
      let bestP = null, bestD = Infinity;
      for (const p of settledPeople) {
        if (p.userData && p.userData.dead) continue;
        const dd = distTo(player, p.position.x, p.position.z);
        if (dd < bestD) { bestD = dd; bestP = p; }
      }
      if (bestP) {
        complaints.push({ entry: null, name: bestP.name || 'Bewohner', anzeige: false });
        toast('Blut im Flur – Beschwerde am Morgen!', 'bad');
        console.log(`[razor] blood complaint name=${bestP.name}`);
      }
    }
    finalizeLedgerDay();
    console.log(`[wealth] day=${S.dayNum} wohlstand=${privWohlstand()} stress=${S.stressStatus || 0}`);
  }
  if (S.stressStatus === 1 || S.stressStatus === 2) {
    const before = S.entzugTimer || 0;
    S.entzugTimer = Math.max(0, before - dt);
    if (before > 0 && S.entzugTimer <= 0) {
      toast(S.stressStatus === 1 ? 'Entzug! Zigaretten im Shop kaufen.' : 'Entzug! Alkohol im Shop kaufen.', 'bad');
      console.log(`[wealth] withdrawal active status=${S.stressStatus}`);
    }
  }
  if (withdrawalActive()) {
    entzugToastT -= dt;
    if (entzugToastT <= 0) {
      entzugToastT = 20;
      toast('Entzug: Du arbeitest langsamer und bist unruhig.', 'bad');
      console.log(`[wealth] withdrawal toast status=${S.stressStatus}`);
    }
  }
  if ((S.raubDoneDay || 0) < (S.dayNum || 1) && !robberyOpen && !eventState.def && !taxDialogOpen && !seminarChannel) {
    S.raubDoneDay = S.dayNum || 1;
    const p = raubPctFuer(privWohlstand());
    const hit = Math.random() * 100 < p;
    console.log(`[wealth] robbery roll day=${S.dayNum} pct=${p.toFixed(1)} hit=${hit ? 1 : 0}`);
    if (hit) triggerRobbery();
  }
  if (seminarChannel) {
    seminarChannel.progress += dt * withdrawalFactorWeb() * subChannelFactor() * razorChannelFactor() * subCoughFactorWeb();
    if (seminarChannel.progress >= seminarChannel.duration) {
      seminarChannel = null;
      completeSeminarCheckin();
    }
  }
}
const wealthButtons = new Map();
function wealthBtn(key, title, click) {
  const btn = document.createElement('button');
  btn.type = 'button';
  btn.innerHTML = '<b></b><span></span><span class="lvl"></span><span class="cost"></span>';
  btn.querySelector('b').textContent = title;
  btn.addEventListener('click', click);
  $('shop').appendChild(btn);
  wealthButtons.set(key, btn);
  return btn;
}
function buildWealthShopButtons() {
  wealthBtn('haus', 'Privathaus', () => buyPrivHaus());
  wealthBtn('auto', 'Privatauto', () => buyPrivAuto());
  wealthBtn('schlafen', 'Zuhause schlafen', () => homeSleep());
  wealthBtn('essen', 'Zuhause essen', () => homeEat());
  wealthBtn('duschen', 'Zuhause duschen', () => homeShower());
  wealthBtn('zig', 'Zigaretten kaufen', () => buyWealthSupply(1));
  wealthBtn('alk', 'Bier kaufen', () => buyWealthSupply(2));
  wealthBtn('wodka', 'Wodka kaufen', () => buyWealthSupply(3));
  wealthBtn('rasier', 'Rasiermesser kaufen', () => buyRazorWeb());
  wealthBtn('seminar', 'Reha-Seminar buchen', () => enrollSeminar());
  wealthBtn('checkin', 'Seminar Check-in', () => startSeminarCheckin());
}
function refreshWealthButtons() {
  const h = S.privHausStufe || 0;
  const a = S.privAutoStufe || 0;
  const set = (key, title, sub, lvl, cost, disabled) => {
    const btn = wealthButtons.get(key);
    if (!btn) return;
    btn.disabled = !!disabled;
    const bEl = btn.querySelector('b');
    const sEl = btn.querySelector('span');
    const lEl = btn.querySelector('.lvl');
    const cEl = btn.querySelector('.cost');
    if (bEl && bEl.textContent !== title) bEl.textContent = title;
    if (sEl && sEl.textContent !== sub) sEl.textContent = sub;
    if (lEl) setText(lEl, `wlvl-${key}`, lvl);
    if (cEl) setText(cEl, `wcost-${key}`, cost);
  };
  set('haus', `Privathaus: ${PRIV_HAUS_NAME[h]}`, h ? 'Upgrade einrichten' : 'In Hesepe kaufen', `Stufe ${h}/3`, h >= 3 ? 'MAX' : eur(PRIV_HAUS_PREIS[h + 1]), h >= 3 || S.geld < PRIV_HAUS_PREIS[h + 1]);
  set('auto', `Privatauto: ${PRIV_AUTO_NAME[a]}`, a ? 'Upgrade kaufen' : 'Neben dem Haus parken', `Stufe ${a}/3`, a >= 3 ? 'MAX' : eur(PRIV_AUTO_PREIS[a + 1]), a >= 3 || S.geld < PRIV_AUTO_PREIS[a + 1]);
  set('schlafen', 'Zuhause schlafen', 'Energie + Ruf', 'Zuhause', h >= 1 ? 'inkl.' : '-', h < 1);
  set('essen', 'Zuhause essen', 'Energie + Ruf', 'Zuhause', h >= 1 ? 'inkl.' : '-', h < 1);
  set('duschen', 'Zuhause duschen', 'Frisch + Ruf', 'Zuhause', h >= 1 ? 'inkl.' : '-', h < 1);
  set('zig', 'Zigaretten kaufen', 'Schachtel: 20 Kippen Vorrat', 'Markt', eur(ZIG_KOSTEN), S.geld < ZIG_KOSTEN);
  set('alk', 'Bier kaufen', 'Tankstelle: Pegel +18', 'Tankstelle', eur(BIER_KOSTEN), S.geld < BIER_KOSTEN);
  set('wodka', 'Wodka kaufen', 'Tankstelle: Pegel +45', 'Tankstelle', eur(WODKA_KOSTEN), S.geld < WODKA_KOSTEN);
  set('rasier', 'Rasiermesser kaufen', 'Werkzeug: X halten = Ritzen, kein Verbrauch', 'Nahversorger', eur(RASIER_KOSTEN), S.geld < RASIER_KOSTEN);
  if (S.seminarActive) set('seminar', 'Reha-Seminar läuft', `${SEMINAR_TAGE} Tage · Gutachten ${GUTACHTEN_PCT}%`, `${S.seminarCheckins || 0}/${SEMINAR_TAGE}`, eur(SEMINAR_KOSTEN), true);
  else set('seminar', 'Reha-Seminar buchen', `${SEMINAR_TAGE} Tage · Gutachten ${GUTACHTEN_PCT}%`, 'Beratung', S.stressStatus ? eur(SEMINAR_KOSTEN) : 'gesund', !S.stressStatus || S.geld < SEMINAR_KOSTEN);
  set('checkin', 'Seminar Check-in', 'An Beratung machen', 'Beratung', `${S.seminarCheckins || 0}/${SEMINAR_TAGE}`, !(S.seminarActive && (S.seminarLastDay || 0) < (S.dayNum || 1)));
}
// Side events: both choices always have a downside.
let elapsedGlobal = 0;
const eventState = { nextAt: EVENT_FIRST_AT, def: null, timeLeft: 0, lastId: '' };
let stinkAcc = 0;

function tiltShelf(on) {
  workshopShelf.rotation.z = on ? 0.16 : 0;
}

// Erzeugte Side-Events: 24 Vorlagen x 10 Varianten x 10 Faelle = 2400
// unterscheidbare Events mit fester Nummer. Die 5 handgeschriebenen
// Events unten bleiben unveraendert und werden weiter gemischt.
const GENERATED_EVENT_COUNT = 2400;
const GEN_TEMPLATES = [
  ['entrance', 'Paket blockiert den Eingang', 'Ein großes Paket steht mitten im Eingang und alle starren es an.'],
  ['shower', 'Dusche tropft ohne Pause', 'Aus einer Dusche tropft es laut und dauerhaft auf den Boden.'],
  ['kitchen', 'Topf kocht über', 'In der Küche läuft ein Topf über und der Herd piept.'],
  ['beds', 'Bett wackelt gefährlich', 'Ein Bett steht schief und knarrt bei jeder Bewegung.'],
  ['desk', 'Formularstapel wächst', 'Am Schalter stapeln sich Formulare schneller, als jemand schauen kann.'],
  ['office', 'Beratung dauert zu lange', 'Die Beratung zieht sich und die Schlange wird länger.'],
  ['police', 'Akte fehlt im Ordner', 'Im Polizeibüro fehlt eine Akte zwischen zwei Ordnern.'],
  ['workshop', 'Werkzeug liegt herum', 'In der Werkstatt liegen Schrauben und Zangen auf dem Boden.'],
  ['entrance', 'Laterne flackert', 'Die Lampe am Eingang flackert und geht immer wieder aus.'],
  ['shower', 'Handtuch im Abfluss', 'Ein Handtuch steckt im Abfluss der Dusche.'],
  ['kitchen', 'Salz fehlt im Lager', 'Das Salz fürs Kochen ist alle und niemand weiß, wo Ersatz ist.'],
  ['beds', 'Kissen fehlt', 'Bei einem Bett fehlt das Kissen und der Bewohner steht ratlos da.'],
  ['desk', 'Stempel ist leer', 'Der Stempel am Schalter druckt nur noch blass.'],
  ['office', 'Stuhl im Weg', 'Ein Stuhl blockiert den Weg zum Beratungsdesk.'],
  ['police', 'Telefon klingelt ohne Ende', 'Im Polizeibüro klingelt das Telefon und keiner geht ran.'],
  ['workshop', 'Regalbrett rutscht', 'Ein Brett im Regal in der Werkstatt rutscht langsam nach unten.'],
  ['entrance', 'Regenschirm-Tropfen', 'Nach dem Regen tropft es im Eingangsbereich auf den Boden.'],
  ['shower', 'Spiegel ist beschlagen', 'Der Spiegel bei den Duschen ist komplett beschlagen.'],
  ['kitchen', 'Löffel verschwunden', 'Die großen Löffel in der Küche sind nicht mehr auffindbar.'],
  ['beds', 'Decke zu kurz', 'Eine Decke ist zu kurz und der Bewohner friert.'],
  ['desk', 'Warteschlange kreuzt sich', 'Am Schalter stehen zwei Schlangen übereinander und niemand kennt sich aus.'],
  ['office', 'Kugelschreiber alle', 'In der Beratung schreiben alle Stifte nicht mehr.'],
  ['police', 'Kopierer klemmt', 'Der Kopierer im Polizeibüro zieht das Papier schief ein.'],
  ['workshop', 'Fahrrad wackelt', 'Ein Fahrrad in der Werkstatt steht wackelig an der Wand.']
];
const GEN_DETAILS = [
  'Die Sache ist klein, nervt aber jeden, der vorbeikommt.',
  'Es ist schon das dritte Mal diese Woche.',
  'Mehrere Leute haben sich schon beschwert.',
  'Es riecht langsam streng und alle machen einen Bogen.',
  'Der Stapel ist heute doppelt so hoch wie sonst.',
  'Jemand hat schon versucht, es selbst zu richten. Geholfen hat es nicht.',
  'Es wird schlimmer, wenn alle gleichzeitig da sind.',
  'Ein Kind hat es entdeckt und gleich weitererzählt.',
  'Die vorige Schicht hat es einfach liegen lassen.',
  'Wenn jetzt keiner was tut, ist es morgen ein größeres Problem.'
];
function mulberry32(seed) {
  let a = seed >>> 0;
  return function next() {
    a = (a + 0x6D2B79F5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}
function generatedEvent(n) {
  const idx = ((Math.floor(n) % GENERATED_EVENT_COUNT) + GENERATED_EVENT_COUNT) % GENERATED_EVENT_COUNT;
  const [station, title, text] = GEN_TEMPLATES[idx % GEN_TEMPLATES.length];
  const detail = GEN_DETAILS[Math.floor(idx / GEN_TEMPLATES.length) % GEN_DETAILS.length];
  const fall = Math.floor(idx / (GEN_TEMPLATES.length * GEN_DETAILS.length)) + 1;
  const rnd = mulberry32(idx * 2654435761 + 97);
  const costA = 10 + Math.floor(rnd() * 36);
  const sadB = 2 + Math.floor(rnd() * 7);
  const costIgnore = 5 + Math.floor(rnd() * 26);
  const sadIgnore = 3 + Math.floor(rnd() * 6);
  return {
    id: `gen-${idx}`,
    title: `${title} (Fall ${fall})`,
    text: `${text} ${detail}`,
    station,
    choices: [
      {
        label: 'Team schicken und Sache klären',
        hint: `−${costA} €, dafür Ruhe`,
        fx: { geld: -costA, zufrieden: 1 },
        result: 'Team hat es geklärt. Kostet Geld, aber Ruhe ist wieder da.'
      },
      {
        label: 'Selbst regeln',
        hint: `0 €, Zufriedenheit −${sadB}`,
        fx: { zufrieden: -sadB },
        result: 'Du hast es selbst gerichtet. Alle anderen mussten warten.'
      }
    ],
    ignore: {
      fx: { geld: -costIgnore, zufrieden: -sadIgnore },
      result: 'Liegen gelassen. Es wird teurer und alle meckern.'
    }
  };
}
function allEventCount() {
  return EVENTS.length + GENERATED_EVENT_COUNT;
}

function triggerEvent() {
  let def = null;
  if (Math.random() < 0.45) {
    let n = Math.floor(Math.random() * GENERATED_EVENT_COUNT);
    def = generatedEvent(n);
    if (def.id === eventState.lastId) def = generatedEvent(n + 1);
  } else {
    const candidates = EVENTS.filter((e) => e.id !== eventState.lastId);
    def = candidates[Math.floor(Math.random() * candidates.length)];
  }
  eventState.def = def;
  eventState.lastId = def.id;
  eventState.timeLeft = EVENT_WINDOW_SECONDS;
  $('eventTitle').textContent = def.title;
  $('eventText').textContent = def.text;
  const wrap = $('eventChoices');
  wrap.innerHTML = '';
  def.choices.forEach((choice, idx) => {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.innerHTML = `<b></b><span></span>`;
    btn.querySelector('b').textContent = choice.label;
    btn.querySelector('span').textContent = choice.hint;
    btn.addEventListener('click', () => resolveEvent(idx));
    wrap.appendChild(btn);
  });
  $('eventCard').hidden = false;
  const st = STATIONS[def.station];
  eventMarker.position.set(st.x, FLOOR_Y + 3.0, st.z);
  eventMarker.visible = true;
  toast(`Side-Event: ${def.title}`, 'bad');
  updateHUD();
}

function resolveEvent(choiceIdx) {
  if (robberyOpen) return;
  const def = eventState.def;
  if (!def) return;
  const geldBefore = S.geld;
  let fx;
  let result;
  let kind = '';
  if (choiceIdx === null || choiceIdx === undefined) {
    fx = def.ignore.fx;
    result = def.ignore.result;
    kind = 'bad';
    if (def.ignore.side) def.ignore.side();
  } else {
    const choice = def.choices[choiceIdx];
    fx = choice.fx;
    result = choice.result;
    if (choice.side) choice.side();
  }
  const resolved = !(choiceIdx === null || choiceIdx === undefined);
  if (!resolved && hasSkill('e5')) {
    fx = { ...fx };
    for (const k of ['geld', 'essen', 'hygiene', 'zufrieden']) {
      if (typeof fx[k] === 'number' && fx[k] < 0) fx[k] = 0;
    }
  }
  const bookedCredit = applyEffects(fx) || 0;
  if (resolved) {
    S.eventsDone += 1;
    S.skillPoints = (S.skillPoints || 0) + 1 + (hasSkill('e2') ? 1 : 0);
  }
  eventState.def = null;
  eventState.nextAt = elapsedGlobal + EVENT_GAP_SECONDS + Math.random() * EVENT_GAP_SPREAD + (hasSkill('e1') ? 15 : 0);
  $('eventCard').hidden = true;
  eventMarker.visible = false;
  toast(bookedCredit > 0 ? `${result} Fehlende ${eur(bookedCredit)} stehen als offene Strafe im Steuer-Panel.` : result, kind);
  const geldDelta = S.geld - geldBefore;
  if (geldDelta > 0) spawnFloater(`+${eur(geldDelta)}`, 'pos');
  else if (geldDelta < 0) spawnFloater(`−${eur(-geldDelta)}`, 'neg');
  saveState();
  updateHUD();
}

function updateEvents(dt) {
  if (robberyOpen) return;
  if (!eventState.def) {
    if (elapsedGlobal >= eventState.nextAt) triggerEvent();
    return;
  }
  eventState.timeLeft -= dt;
  const pct = Math.max(0, (eventState.timeLeft / EVENT_WINDOW_SECONDS) * 100);
  $('eventTimerBar').style.width = `${pct}%`;
  $('eventTimerText').textContent = `${Math.ceil(Math.max(0, eventState.timeLeft))}s`;
  eventMarker.rotation.y += dt * 2.4;
  eventMarker.position.y = FLOOR_Y + 3.0 + Math.sin(elapsedGlobal * 4) * 0.15;
  if (eventState.timeLeft <= 0) resolveEvent(null);
}
const EVENTS = [
  {
    id: 'paket',
    title: 'Paket-Alarm am Eingang',
    text: 'Ein großes Paket blockiert den Eingang. Drin könnte alles Mögliche sein. Alle starren es an.',
    station: 'entrance',
    choices: [
      {
        label: 'Tür schließen, Security rufen',
        hint: '−20 €, dafür ruhig',
        fx: { geld: -20, zufrieden: -1 },
        result: 'Tür zu, Security prüft. Es war eine falsch gelieferte Aktenkiste. Kein Schaden.',
        side: () => tiltShelf(false)
      },
      {
        label: 'Selbst nachsehen',
        hint: '+30 € Unterlagen, Risiko −15 €',
        fx: { geld: 15, zufrieden: -4 },
        result: 'Du findest brauchbare Unterlagen. Dabei kippt ein Regal um und Wandputz fällt ab.',
        side: () => tiltShelf(true)
      }
    ],
    ignore: {
      fx: { geld: -10, zufrieden: -5 },
      result: 'Das Paket bleibt liegen und blockiert den Eingang. Alle meckern.'
    }
  },
  {
    id: 'wc',
    title: 'WC verstopft',
    text: 'Im Sanitärbereich läuft nichts mehr. Es stinkt bis in den Flur.',
    station: 'shower',
    choices: [
      {
        label: 'Reinigungsteam holen',
        hint: '−25 €, Zufriedenheit +',
        fx: { geld: -25, zufrieden: 3 },
        result: 'Reinigungsteam macht alles sauber. Die Bewohner sind erleichtert.'
      },
      {
        label: 'Bewohner-Team einteilen',
        hint: 'Gratis, Zufriedenheit −',
        fx: { zufrieden: -6 },
        result: 'Das Team hilft mit, findet es aber unfair. Die Stimmung kippt.'
      }
    ],
    ignore: {
      fx: { hygiene: -2, zufrieden: -8 },
      result: 'Das Problem wächst. Im ganzen Haus fehlt Hygiene.'
    }
  },
  {
    id: 'polizei',
    title: 'Polizeibüro: Aktenberg wächst',
    text: 'Im kleinen Polizeibüro stapeln sich Akten. Der Dienst wirkt übermüdet und genervt.',
    station: 'police',
    choices: [
      {
        label: 'Beim Papierkram mithelfen',
        hint: '0 €, dafür Ruhe',
        fx: { zufrieden: 1 },
        result: 'Du hilfst beim Sortieren. Die Polizei ist dankbar. Keine Strafe.'
      },
      {
        label: 'Ignorieren und abwarten',
        hint: 'Später −30 €',
        fx: { geld: -30, zufrieden: -2 },
        result: 'Später kommt eine saftige Rechnung vom Amt.'
      }
    ],
    ignore: {
      fx: { geld: -20, zufrieden: -4 },
      result: 'Das Amt schickt eine Mahnung. Die Stimmung sinkt.'
    }
  },
  {
    id: 'orientierung',
    title: 'Bewohner findet sein Zimmer nicht',
    text: 'Ein Bewohner steht unsicher im Flur und sucht sein Bett.',
    station: 'beds',
    choices: [
      {
        label: 'Zum Zimmer begleiten',
        hint: 'Zufriedenheit +, kostet Zeit',
        fx: { zufrieden: 4 },
        result: 'Du bringst ihn ans Bett. Er ist beruhigt.'
      },
      {
        label: 'Großes Schild aufhängen',
        hint: '−20 €, Zufriedenheit −',
        fx: { geld: -20, zufrieden: -1 },
        result: 'Das Schild hängt. Er findet es später, wirkt aber allein gelassen.'
      }
    ],
    ignore: {
      fx: { zufrieden: -5 },
      result: 'Er wandert weiter durchs Haus. Der nächste Bewohner wartet länger.',
      side: () => { spawnTimer += 8; }
    }
  },
  {
    id: 'regal',
    title: 'Regal umgefallen, Wand beschädigt',
    text: 'In der Werkstatt ist ein Regal umgefallen. Putz bröckelt von der Wand.',
    station: 'workshop',
    choices: [
      {
        label: 'Handwerker rufen',
        hint: '−45 €, ordentlich repariert',
        fx: { geld: -45, zufrieden: 2 },
        result: 'Ein Handwerker repariert alles ordentlich.',
        side: () => tiltShelf(false)
      },
      {
        label: 'Selbst flicken',
        hint: '0 €, aber wackelig',
        fx: { zufrieden: -3 },
        result: 'Du flickst es notdürftig. Das Regal steht schief.',
        side: () => tiltShelf(true)
      }
    ],
    ignore: {
      fx: { geld: -15, zufrieden: -5 },
      result: 'Der Schaden bleibt. Das nächste Regal droht zu kippen.',
      side: () => tiltShelf(true)
    }
  },
  {
    id: 'kackschlacht',
    title: 'Kackschlacht im Hof',
    text: 'Zwei Bewohner bewerfen sich gegenseitig mit Kacke. Es stinkt zum Himmel. Alle halten sich die Nase zu.',
    station: 'shower',
    choices: [
      {
        label: 'Mit dem Gartenschlauch abspritzen',
        hint: 'Wasser kostet 5 €',
        fx: { geld: -5, zufrieden: -3 },
        result: 'Du spritzt sie nass. Sie stinken aber noch. Erst an der Dusche sauber machen.',
        side: () => makePeopleStinky(2)
      },
      {
        label: 'Laufen lassen',
        hint: 'Gestank bleibt',
        fx: { hygiene: -2, zufrieden: -6 },
        result: 'Du lässt sie. Der Gestank bleibt im ganzen Hof.',
        side: () => makePeopleStinky(2)
      }
    ],
    ignore: {
      fx: { hygiene: -3, zufrieden: -10 },
      result: 'Niemand macht sauber. Es stinkt weiter im Haus.',
      side: () => makePeopleStinky(2)
    }
  }
];
// ---- Need Pyramid, Essence-App und Tanz-Side-Event (Web) ----------
// Essence-Sterne + Bedarfs-Fenster (Ruhe-/Musikzeiten nach dem Tanz).
function essenceStars() {
  return essenceStarsFor(S.needs, S.essenceBonus, S.ruf);
}
function boostNeeds(map) {
  if (!S.needs) S.needs = defaultNeeds();
  for (const [k, amt] of Object.entries(map || {})) {
    if (!(k in S.needs)) continue;
    S.needs[k] = Math.max(0, Math.min(100, (Number(S.needs[k]) || 0) + amt));
  }
}
function updateNeeds(dt) {
  if (dt <= 0) return;
  if (!S.needs) S.needs = defaultNeeds();
  const quiet = elapsedGlobal < quietUntilT;
  const music = elapsedGlobal < musicUntilT;
  const needFactorNow = facilityNeedFactor();
  for (const d of NEED_DEFS) S.needs[d.id] -= d.decay * dt * needFactorNow;
  if (tanzActive) boostNeeds({ ruhe: -0.20 * dt, musik: 0.12 * dt });
  if (quiet) boostNeeds({ ruhe: 0.06 * dt, schlaf: 0.03 * dt, privat: 0.03 * dt });
  if (music) boostNeeds({ musik: 0.08 * dt, anerkennung: 0.02 * dt, ruhe: -0.01 * dt });
  clampState();
}
function pushEssenceReview(stars10, text) {
  const s10 = Math.max(10, Math.min(50, Math.round(Number(stars10) || 30)));
  if (!Array.isArray(S.essenceReviews)) S.essenceReviews = [];
  S.essenceReviews.push({ stars10: s10, timeSec: Math.max(0, Math.floor(elapsedGlobal || 0)), text: String(text || '').slice(0, 44) });
  while (S.essenceReviews.length > 4) S.essenceReviews.shift();
  console.log(`[essence] review stars=${(s10 / 10).toFixed(1)} text=${text}`);
}
// Tanz: 3 Schritte am Hallenmittelpunkt. cross = E/Klick (PS2 KREUZ),
// circle = Q (PS2 KREIS). Falsche Taste: nur Hinweis, keine Strafe.
function tanzStepText(step) {
  if (step === 0) return 'KREUZ (E): Regeln und Tagesablauf erklaeren';
  if (step === 1) return 'KREIS (Q): Ruhe- und Musikzeiten festlegen';
  return 'KREUZ (E): Holzstock-Zone abstecken';
}
function tanzClearActors() {
  for (const a of tanzActors) scene.remove(a.obj);
  tanzActors = [];
}
function tanzTrigger() {
  const defs = [
    { name: 'Priya', body: 0xc85278, skin: SKIN[2], cap: 0xe08c28 },
    { name: 'Arjun', body: 0x289898, skin: SKIN[2], cap: 0x285a5a },
    { name: 'Sara', body: 0xb23a2e, skin: SKIN[1], cap: 0x8a3b2e },
    { name: 'Hermann', body: 0xb27828, skin: SKIN[2], cap: 0x3d6b7a }
  ];
  tanzActors = defs.map((d, i) => {
    const obj = makePerson(d.body, d.skin, d.cap);
    const ang = (i / defs.length) * Math.PI * 2;
    obj.position.set(TANZ_X + Math.cos(ang) * 1.7, FLOOR_Y, TANZ_Z + Math.sin(ang) * 1.7);
    scene.add(obj);
    return { obj, name: d.name, phase: i * 1.7 };
  });
  tanzActive = true;
  tanzStep = 0;
  tanzTimer = 0;
  eventMarker.position.set(TANZ_X, FLOOR_Y + 3.0, TANZ_Z);
  eventMarker.visible = true;
  toast('Musik und Tanz in der Halle! Schlangenfloete und Bollywood-Retro-Sound. Gehe zum Mittelpunkt und beruhige den Tanz gewaltfrei in 3 Schritten.', 'gold');
  console.log(`[essence] dance triggered dancers=${tanzActors.length} x=${TANZ_X} z=${TANZ_Z} steps=3`);
  playTone('bad');
  updateHUD();
}
function tanzResolve() {
  tanzActive = false;
  tanzTimer = 0;
  tanzStep = 0;
  tanzNextAt = elapsedGlobal + TANZ_INTERVAL;
  tanzClearActors();
  eventMarker.visible = false;
  S.tanzResolved += 1;
  S.essenceResolved += 1;
  S.essenceBonus = Math.min(0.6, (Number(S.essenceBonus) || 0) + 0.15);
  quietUntilT = elapsedGlobal + 180;
  musicUntilT = elapsedGlobal + 180;
  boostNeeds({ musik: 18, ruhe: 14, anerkennung: 12 });
  S.geld += 12;
  S.ruf = Math.max(0, Math.min(100, S.ruf + 3));
  S.zufrieden += 3;
  clampState();
  pushEssenceReview(50, 'Priya: Tanz ja, jetzt mit Zeiten - top');
  toast(`Tanz beruhigt: Musikzeiten stehen. +12 €, Ruf +3. Essence ${essenceStars().toFixed(1)}*.`, 'gold');
  console.log(`[essence] dance resolved steps=3 geld_bonus=12 ruf=${S.ruf} stars=${essenceStars().toFixed(1)} avg=${needAvgFor(S.needs).toFixed(1)}`);
  playTone('ok');
  saveState();
  updateHUD();
}
function tanzTimeout() {
  tanzActive = false;
  tanzTimer = 0;
  tanzStep = 0;
  tanzNextAt = elapsedGlobal + TANZ_INTERVAL;
  tanzClearActors();
  eventMarker.visible = false;
  S.tanzIgnored += 1;
  S.essenceIgnored += 1;
  S.essenceBonus = Math.max(-0.9, (Number(S.essenceBonus) || 0) - 0.30);
  boostNeeds({ ruhe: -12, anerkennung: -8 });
  S.ruf = Math.max(0, Math.min(100, S.ruf - 3));
  S.zufrieden -= 4;
  clampState();
  pushEssenceReview(20, 'Sara: Zu laut im Flur, keiner kam her');
  console.log(`[essence] dance timeout ignored=${S.tanzIgnored} stars=${essenceStars().toFixed(1)} ruf=${S.ruf}`);
  playTone('bad');
  const entry = allTaxEntries().map((x) => x.entry).find((e) => e.name === 'Sara')
    || (allTaxEntries()[0] && allTaxEntries()[0].entry);
  if (entry) addComplaintFor(entry);
  toast('Tanz ignoriert: Zu laut im Flur. Beschwerde und Essence-Abstieg.', 'bad');
  saveState();
  updateHUD();
}
function tanzAdvance(action) {
  if (!tanzActive) return false;
  if (!danceStepOkAction(tanzStep, action)) {
    toast(`Tanz Schritt ${tanzStep + 1}/3: ${tanzStepText(tanzStep)}`, 'bad');
    playTone('bad');
    updateHUD();
    return true;
  }
  const done = tanzStep;
  tanzStep += 1;
  console.log(`[essence] dance step done=${done} next=${tanzStep}`);
  if (done === 1) {
    quietUntilT = elapsedGlobal + 180;
    musicUntilT = elapsedGlobal + 180;
    boostNeeds({ ruhe: 4, musik: 4 });
  }
  if (tanzStep >= 3) { tanzResolve(); return true; }
  toast(`Tanz Schritt ${done + 1} fertig. Weiter: ${tanzStepText(tanzStep)}`, 'ok');
  playTone('ok');
  saveState();
  updateHUD();
  return true;
}
function updateTanzEvent(dt) {
  if (tanzActive) {
    tanzTimer += dt;
    for (const a of tanzActors) {
      const ang = elapsedGlobal * 0.9 + a.phase;
      a.obj.position.x = TANZ_X + Math.cos(ang) * 1.7;
      a.obj.position.z = TANZ_Z + Math.sin(ang) * 1.7;
      a.obj.position.y = FLOOR_Y + Math.abs(Math.sin(elapsedGlobal * 6 + a.phase)) * 0.22;
      a.obj.rotation.y += dt * 3.2;
      animateActor(a.obj, dt, true);
    }
    eventMarker.rotation.y += dt * 2.4;
    eventMarker.position.y = FLOOR_Y + 3.0 + Math.sin(elapsedGlobal * 4) * 0.15;
    if (tanzTimer >= TANZ_WINDOW) tanzTimeout();
    return;
  }
  if (elapsedGlobal >= tanzNextAt) {
    // Nie ueber Steuer-Dialog, Side-Event, Beschwerden oder Kanal.
    if (taxDialogOpen || eventState.def || complaints.length || channel || paperChannel) {
      tanzNextAt = elapsedGlobal + 10;
      return;
    }
    tanzTrigger();
  }
}
// ---- Sprengwesten-Event (Kamikaze, Web-Spiegel der PS2-Regel) ------
// Alle 180-240 s (Zufall, erst ab Woche 2) wird ein eingezogener
// Bewohner zum Kamikaze mit blinkender roter Weste: 25 s Countdown,
// dann Explosion (55 HP im Umkreis von 3,5 m, Leiche per Müllabfuhr
// für 10 EUR) oder Entschärfung mit E aus 2 m Nähe (50 %: +20 EUR,
// +2 Ruf; Fehlschlag = sofortige Explosion). Flag, Index und Timer
// stehen im Save (S.weste*); ein aktives Event wird einmal
// wiederhergestellt, nie verdoppelt.
let westeActive = false;
let westeObj = null;
let westeIdx = -1;
let westeName = '';
let westeCountdown = 0;
let westeVest = null;
function westeNextDelay() { return 180 + Math.random() * 60; }
function westeClearVest() {
  if (westeVest) {
    if (westeVest.parent) westeVest.parent.remove(westeVest);
    westeVest = null;
  }
  if (westeObj) westeObj.rotation.z = 0;
}
function westeEndEvent() {
  westeClearVest();
  westeActive = false;
  westeObj = null;
  westeIdx = -1;
  westeName = '';
  westeCountdown = 0;
  S.westeActive = false;
  S.westeIdx = -1;
  S.westeCountdown = 0;
  S.westeNextIn = westeNextDelay();
}
function westeAttachVest(obj) {
  westeClearVest();
  westeVest = box(obj, 0.74, 0.56, 0.74, 0xd92323, 0, 1.12, 0);
  westeVest.visible = true;
}
function westeTrigger(idx) {
  const obj = settledPeople[idx];
  if (!obj || obj.userData.dead) return;
  westeActive = true;
  westeObj = obj;
  westeIdx = idx;
  const entry = taxResidents[idx];
  westeName = entry && entry.name ? entry.name : 'Asylant';
  westeCountdown = 25;
  for (let i = settledMovers.length - 1; i >= 0; i--) {
    if (settledMovers[i].obj === obj) settledMovers.splice(i, 1);
  }
  westeAttachVest(obj);
  S.westeActive = true;
  S.westeIdx = idx;
  S.westeCountdown = 25;
  S.westeNextIn = westeNextDelay();
  toast(`SPRENGWESTE: ${westeName}! 25 SEKUNDEN - WEG ODER SICHERHEITSDIENST. Die Weste blinkt rot, der Asylant steht zitternd da. Mit E aus 2 m Nähe entschärfen (50 %).`, 'bad');
  console.log(`[weste_countdown] start resident=${westeName} seconds=25 idx=${idx}`);
  playTone('bad');
  saveState();
  updateHUD();
}
function westeExplode() {
  if (!westeActive || !westeObj) return;
  const obj = westeObj;
  const name = westeName || 'Asylant';
  const ex = obj.position.x;
  const ez = obj.position.z;
  const px = player.position.x;
  const pz = player.position.z;
  westeEndEvent();
  if (!obj.userData.dead) killWebResident(obj);
  const splashes = 8 + Math.floor(Math.random() * 5);
  for (let i = 4; i < splashes; i++) addBloodM(ex, ez, 0.26 + Math.random() * 0.1);
  const victims = [...settledPeople];
  if (resident && resident.obj && !resident.obj.userData.dead) victims.push(resident.obj);
  for (const p of victims) {
    if (p === obj || p.userData.dead) continue;
    if (Math.hypot(p.position.x - ex, p.position.z - ez) > 3.5) continue;
    const u = p.userData;
    if (u.hp === undefined) u.hp = 100;
    u.hp -= 55;
    if (u.hp <= 0) killWebResident(p);
  }
  for (const x of synIntruders) {
    if (!x.obj || x.userData.dead || !(x.state === 'enter' || x.state === 'in')) continue;
    if (Math.hypot(x.obj.position.x - ex, x.obj.position.z - ez) > 3.5) continue;
    const iu = x.obj.userData;
    if (iu.hp === undefined) iu.hp = 100;
    iu.hp -= 55;
    if (iu.hp <= 0) hitIntruder(x.obj, 0, 'shot');
  }
  if (Math.hypot(px - ex, pz - ez) <= 3.5) playerHp -= 55;
  for (let i = 0; i < 8; i++) { // Chunk 3: Druckwelle loescht brennende Betten in 3,5 m
    if ((S.bedSt || [])[i] === 1 && Math.hypot(BED_GEOM[i][0] - ex, BED_GEOM[i][1] - ez) <= 3.5) bedExtinguish(i);
  }
  wantedRaise('sprengung'); // Chunk 3 (P1-7): Explosion gibt +1 Stern wie PS2
  mobProvokeWeb(MOB_KIND_EXPLOSION, ex, ez, 2); // GTA-MOB: Sprengung/Weste
  toast(`KAMIKAZE HOCHGEGANGEN! ${name} zerlegt - Müllabfuhr holt die Leiche für 10 EUR. Das war kein verbotenes Feuerwerk.`, 'bad'); // Chunk 3: Behoerden-Deutung
  toast(`+${splashes} Blutspritzer. Alle im Umkreis von 3,5 m verlieren 55 HP.`, 'bad');
  console.log(`[weste_exploded] resident=${name} splashes=${splashes} player_hp=${Math.max(0, Math.round(playerHp))} geld=${S.geld}`);
  playTone('bad');
  if (playerHp <= 0) {
    playerHp = 100;
    S.geld = Math.max(0, S.geld - 10);
    player.position.set(0, FLOOR_Y, 5.4);
    viewYaw = Math.PI;
    viewPitch = 0;
    if (channel) channel = null;
    try { mobCalmWeb(40, 25, 'KO'); } catch { /* Meute folgt spaeter */ } // INTEGRATION: Explosions-KO beruhigt die Meute wie ein KO
    toast('Von der Explosion zerlegt: 10 EUR Strafe und zurück zum Eingang.', 'bad');
    console.log('[weste] player ko penalty=10 checkpoint=entrance');
  }
  saveState();
  updateHUD();
}
function westeTryDefuse() {
  if (!westeActive || !westeObj || westeObj.userData.dead) return false;
  if (distTo(player, westeObj.position.x, westeObj.position.z) > 2.0) return false;
  const name = westeName || 'Asylant';
  if (Math.random() < 0.5) {
    westeEndEvent();
    S.geld += 20;
    S.ruf = Math.max(0, Math.min(100, (S.ruf || 0) + 2));
    clampState();
    toast(`Weste entschärft! ${name} lebt. +20 € Finderlohn, Ruf +2.`, 'ok');
    console.log(`[weste_entschaerft] resident=${name} geld=${S.geld} ruf=${S.ruf}`);
    playTone('coin');
    saveState();
    updateHUD();
    return true;
  }
  console.log(`[weste] defuse failed resident=${name} countdown=${Math.max(0, Math.ceil(westeCountdown))}`);
  westeExplode();
  return true;
}
function updateWeste(dt) {
  if (westeActive) {
    if (!westeObj || westeObj.userData.dead) {
      westeEndEvent();
      return;
    }
    westeCountdown -= dt;
    S.westeCountdown = Math.max(0, westeCountdown);
    const liveIdx = settledPeople.indexOf(westeObj);
    if (liveIdx >= 0) { westeIdx = liveIdx; S.westeIdx = liveIdx; }
    if (westeVest) westeVest.visible = Math.floor(elapsedGlobal * 3) % 2 === 0;
    { // Chunk 3: Traeger flieht vom brennenden Bett weg (6 m)
      let fb = -1, bd = 36;
      for (let i = 0; i < 8; i++) {
        if ((S.bedSt || [])[i] !== 1) continue;
        const d = Math.hypot(westeObj.position.x - BED_GEOM[i][0], westeObj.position.z - BED_GEOM[i][1]);
        if (d * d < bd) { bd = d * d; fb = i; }
      }
      if (fb >= 0 && westeCountdown > 0) {
        let dx = westeObj.position.x - BED_GEOM[fb][0];
        let dz = westeObj.position.z - BED_GEOM[fb][1];
        let d = Math.hypot(dx, dz);
        if (!(d > 0.001)) { dx = 1; dz = 0; d = 1; }
        westeObj.position.x = Math.max(-13, Math.min(13, westeObj.position.x + (dx / d) * 2.2 * dt));
        westeObj.position.z = Math.max(-7.4, Math.min(7.4, westeObj.position.z + (dz / d) * 2.2 * dt));
      }
    }
    westeObj.rotation.z = Math.sin(elapsedGlobal * 35) * 0.045;
    westeObj.rotation.y = Math.atan2(player.position.x - westeObj.position.x, player.position.z - westeObj.position.z);
    if (westeCountdown <= 0) westeExplode();
    return;
  }
  if ((S.weekNum || 1) < 2) return; // erst nach der ersten Woche
  if (!(S.westeNextIn > 0)) S.westeNextIn = westeNextDelay();
  S.westeNextIn -= dt;
  if (S.westeNextIn > 0) return;
  if (!settledPeople.length) {
    S.westeNextIn = 10;
    return;
  }
  westeTrigger(Math.floor(Math.random() * settledPeople.length));
}
function westeRestore() {
  if (!S.westeActive) {
    if (!(S.westeNextIn > 0)) S.westeNextIn = westeNextDelay();
    return;
  }
  const idx = Math.floor(S.westeIdx || 0);
  const obj = idx >= 0 && idx < settledPeople.length ? settledPeople[idx] : null;
  if (!obj || obj.userData.dead) {
    S.westeActive = false;
    S.westeIdx = -1;
    S.westeCountdown = 0;
    S.westeNextIn = westeNextDelay();
    return;
  }
  const entry = taxResidents[idx];
  westeActive = true;
  westeObj = obj;
  westeIdx = idx;
  westeName = entry && entry.name ? entry.name : 'Asylant';
  westeCountdown = S.westeCountdown > 0 ? Math.min(25, S.westeCountdown) : 25;
  westeAttachVest(obj);
  for (let i = settledMovers.length - 1; i >= 0; i--) {
    if (settledMovers[i].obj === obj) settledMovers.splice(i, 1);
  }
  console.log(`[weste_countdown] restored resident=${westeName} seconds=${Math.ceil(westeCountdown)} idx=${idx}`);
}
// Essence-HUD-Chip (dynamisch, ohne HTML-Aenderung) + Essence-App-Panel
// im Steuer-Panel (einklappbar). Kein Eingriff in style.css noetig.
function ensureEssenceChip() {
  if ($('resEssence')) return;
  const rufEl = $('resRuf');
  if (!rufEl || !rufEl.parentNode) return;
  const chip = document.createElement('span');
  chip.className = 'chip';
  chip.id = 'resEssence';
  chip.style.borderLeft = '4px solid #c85278';
  chip.textContent = 'Essence 3.0*';
  rufEl.parentNode.insertBefore(chip, rufEl.nextSibling);
}
function ensureEssencePanel() {
  let sec = $('essencePanel');
  if (sec) return sec;
  const tax = $('taxPanel');
  if (!tax) return null;
  sec = document.createElement('section');
  sec.id = 'essencePanel';
  sec.setAttribute('aria-label', 'Essence-App und Bedarfs-Pyramide');
  sec.style.cssText = 'border-top:1px solid rgba(255,255,255,.18);margin-top:8px;padding-top:8px;';
  const head = document.createElement('div');
  head.style.cssText = 'display:flex;align-items:center;gap:6px;font-size:13px;margin-bottom:4px;';
  const title = document.createElement('b');
  title.textContent = 'Essence-App';
  const btn = document.createElement('button');
  btn.type = 'button';
  btn.id = 'essenceToggleBtn';
  btn.className = 'panelToggle';
  btn.style.marginLeft = 'auto';
  btn.textContent = '–';
  btn.setAttribute('aria-expanded', 'true');
  btn.setAttribute('aria-label', 'Essence-Panel ein- oder ausklappen');
  btn.addEventListener('click', () => {
    essencePanelOpen = !essencePanelOpen;
    const body = $('essenceBody');
    if (body) body.hidden = !essencePanelOpen;
    btn.textContent = essencePanelOpen ? '–' : '+';
    btn.setAttribute('aria-expanded', essencePanelOpen ? 'true' : 'false');
    playTone('click');
    essencePanelSig = '';
    updateHUD();
  });
  head.appendChild(title);
  head.appendChild(btn);
  const body = document.createElement('div');
  body.id = 'essenceBody';
  const summary = document.createElement('div');
  summary.id = 'essenceSummary';
  summary.style.cssText = 'font-weight:800;margin-bottom:4px;';
  const needsEl = document.createElement('div');
  needsEl.id = 'essenceNeeds';
  const danceEl = document.createElement('div');
  danceEl.id = 'essenceDance';
  danceEl.style.cssText = 'padding:4px 0;font-weight:650;';
  const reviewsEl = document.createElement('div');
  reviewsEl.id = 'essenceReviews';
  body.appendChild(summary);
  body.appendChild(needsEl);
  body.appendChild(danceEl);
  body.appendChild(reviewsEl);
  sec.appendChild(head);
  sec.appendChild(body);
  tax.appendChild(sec);
  return sec;
}
function essenceStarsText() {
  const s = essenceStars();
  return `${s.toFixed(1)}*`;
}
function essencePanelSignature() {
  const n = NEED_DEFS.map((d) => `${d.id}:${Math.round((S.needs && S.needs[d.id]) || 0)}`).join('|');
  const r = (S.essenceReviews || []).map((x) => `${x.stars10}:${x.text}`).join('|');
  const countdown = tanzActive ? `tanz${tanzStep}` : `next${Math.ceil(Math.max(0, tanzNextAt - elapsedGlobal))}`;
  return `${n}#${Math.round(essenceStars() * 10)}#${countdown}#${r}`;
}
function renderEssencePanel() {
  const sec = ensureEssencePanel();
  if (!sec) return;
  const summary = $('essenceSummary');
  const needsEl = $('essenceNeeds');
  const danceEl = $('essenceDance');
  const reviewsEl = $('essenceReviews');
  if (!summary || !needsEl || !reviewsEl) return;
  const stars = essenceStars();
  const avg = needAvgFor(S.needs);
  summary.textContent = `Essence ${stars.toFixed(1)}* · ${stars < ESSENCE_STRAFE_UNTER ? 'Landkreis: Strafe droht' : stars >= ESSENCE_BONUS_AB ? 'Landkreis-Bonus laeuft' : 'Landkreis-Bewertung'} · Bedarf ${Math.round(avg)}%`;
  needsEl.innerHTML = '';
  for (const d of NEED_DEFS) {
    const v = Math.round((S.needs && S.needs[d.id]) || 0);
    const row = document.createElement('div');
    row.style.cssText = 'display:flex;align-items:center;gap:6px;padding:2px 0;';
    const lab = document.createElement('span');
    lab.style.cssText = 'flex:0 0 92px;';
    lab.textContent = d.label;
    const outer = document.createElement('div');
    outer.style.cssText = 'flex:1;height:6px;background:rgba(255,255,255,.18);border-radius:3px;overflow:hidden;';
    const fill = document.createElement('div');
    fill.style.cssText = `height:100%;width:${v}%;background:${v < 35 ? '#ff5a46' : v < 55 ? '#ffb84d' : '#5adc8c'};`;
    outer.appendChild(fill);
    const val = document.createElement('span');
    val.style.cssText = 'flex:0 0 30px;text-align:right;font-weight:700;';
    val.textContent = `${v}`;
    row.appendChild(lab);
    row.appendChild(outer);
    row.appendChild(val);
    needsEl.appendChild(row);
  }
  if (danceEl) {
    danceEl.textContent = tanzActive
      ? `Tanz laeuft: Schritt ${tanzStep + 1}/3 - ${tanzStepText(tanzStep)}`
      : `Naechster Tanz in ${Math.ceil(Math.max(0, tanzNextAt - elapsedGlobal))}s (gewaltfrei beruhigen)`;
  }
  reviewsEl.innerHTML = '';
  const list = [...(S.essenceReviews || [])].reverse().slice(0, 4);
  if (!list.length) {
    const d = document.createElement('div');
    d.textContent = 'Noch keine Bewertungen';
    reviewsEl.appendChild(d);
  }
  for (const r of list) {
    const d = document.createElement('div');
    d.className = 'taxrow';
    const mm = String(Math.floor((r.timeSec || 0) / 60)).padStart(2, '0');
    const ss = String((r.timeSec || 0) % 60).padStart(2, '0');
    d.textContent = `${(r.stars10 / 10).toFixed(1)}* · ${r.text} · T+${mm}:${ss}`;
    reviewsEl.appendChild(d);
  }
}
/* HUD-freier Fotomodus (P): blendet das gesamte Spiel-HUD per
   body.photo-mode aus (nur der winzige #photoHint bleibt), sodass
   man saubere Screenshots von Bramsche-Hesepe machen kann. Erneut P
   oder Escape beendet ihn. Bei offenem Menue/Modal/Trophaeen/Weltkarte bleibt
   P sicher blockiert, damit nichts verdeckt oder falsch geschaltet wird. */
/* photoMode ist oben bei den Grafik-Einstellungen deklariert. */
function photoModeBlockedNow() {
  if (menuOpen || taxDialogOpen || busModalOpen) return true;
  try { if (hesepeWorld.snapshot().mapOpen) return true; } catch { /* optional */ }
  const wm = $('worldMapPanel');
  if (wm && !wm.hidden) return true;
  const mm = $('mainMenu');
  if (mm && !mm.hidden) return true;
  if (trophyModalOpen) return true;
  const tm = $('trophyModal');
  if (tm && !tm.hidden) return true;
  if (gfxModalOpen) return true;
  const gm = $('gfxModal');
  if (gm && !gm.hidden) return true;
  return false;
}
function syncPhotoHint() {
  const hint = $('photoHint');
  if (!hint) return;
  const preset = PHOTO_LIGHT_PRESETS[photoPolishState.lightIndex] || PHOTO_LIGHT_PRESETS[0];
  hint.textContent = `Fotomodus · P/Esc Ende · V Rahmen · L Licht (${preset.label}) · S Foto`;
}
function refreshPhotoCaption(street) {
  const cap = $('photoCaption');
  if (!cap || !photoMode || photoPolishState.frame !== 'postcard') return;
  const text = formatPhotoCaption(
    street !== undefined ? street : photoCurrentStreetName(), photoEffectiveHourNow());
  if (cap.textContent !== text) cap.textContent = text;
}
function syncPhotoFrameUI() {
  const frameEl = $('photoFrame');
  document.body.dataset.photoFrame = photoPolishState.frame;
  if (frameEl) {
    frameEl.dataset.frame = photoPolishState.frame;
    frameEl.hidden = !photoMode || photoPolishState.frame === 'clean';
  }
  refreshPhotoCaption();
  syncPhotoHint();
}
function applyPhotoLightPreset() {
  const st = photoPolishState;
  if (!st.active) return;
  const preset = PHOTO_LIGHT_PRESETS[st.lightIndex] || PHOTO_LIGHT_PRESETS[0];
  if (st.lightIndex === 0) {
    if (photoWeatherForced) {
      weatherState.kind = st.realWeather;
      if (photoSavedWeatherT !== null) weatherState.t = photoSavedWeatherT;
      photoWeatherForced = false;
    }
  } else {
    if (!photoWeatherForced) {
      photoSavedWeatherT = weatherState.t;
      photoWeatherForced = true;
    }
    weatherState.kind = preset.weather;
    st.frozenElapsed = photoFrozenElapsedForHour(preset.hour);
  }
  syncPhotoFrameUI();
}
function setPhotoMode(on) {
  if (on) {
    photoMode = true;
    enterPhotoPolish(photoPolishState, photoRealHourNow(), weatherState.kind);
    photoSavedWeatherT = weatherState.t;
    photoWeatherForced = false;
    document.body.classList.add('photo-mode');
  } else {
    const restored = exitPhotoPolish(photoPolishState);
    if (photoWeatherForced) {
      weatherState.kind = restored.weather;
      if (photoSavedWeatherT !== null) weatherState.t = photoSavedWeatherT;
      photoWeatherForced = false;
    }
    photoMode = false;
    document.body.classList.remove('photo-mode');
    const frameEl = $('photoFrame');
    if (frameEl) frameEl.hidden = true;
    delete document.body.dataset.photoFrame;
  }
  const hint = $('photoHint');
  if (hint) hint.hidden = !photoMode;
  if (photoMode) syncPhotoFrameUI();
  refreshPerfHudVisibility();
  return photoMode;
}
function togglePhotoMode() {
  if (photoMode) return setPhotoMode(false);
  if (photoModeBlockedNow()) return false;
  return setPhotoMode(true);
}
function savePhotoSnapshot() {
  if (!photoMode || !renderer || !camera) return false;
  try {
    renderer.render(scene, camera);
    const src = renderer.domElement;
    const street = photoCurrentStreetName();
    const hour = photoEffectiveHourNow();
    const out = document.createElement('canvas');
    out.width = src.width;
    out.height = src.height;
    const ctx = out.getContext('2d');
    ctx.drawImage(src, 0, 0);
    const scale = src.clientWidth ? src.width / src.clientWidth : 1;
    const mode = photoPolishState.frame;
    if (mode === 'postcard') {
      const bar = Math.round(36 * scale);
      ctx.fillStyle = 'rgba(0,0,0,0.92)';
      ctx.fillRect(0, 0, out.width, bar);
      ctx.fillRect(0, out.height - bar, out.width, bar);
      ctx.strokeStyle = '#e8c15a';
      ctx.lineWidth = Math.max(1, scale);
      ctx.strokeRect(0, 0, out.width, out.height);
      ctx.fillStyle = '#f2d98c';
      ctx.font = `600 ${Math.max(10, Math.round(13 * scale))}px "Red Hat Text", sans-serif`;
      ctx.textBaseline = 'middle';
      ctx.fillText(formatPhotoCaption(street, hour), 14 * scale, out.height - bar / 2);
      const edition = 'WEB 3D EDITION';
      ctx.fillText(edition, out.width - 14 * scale - ctx.measureText(edition).width, out.height - bar / 2);
    } else if (mode === 'viewfinder') {
      const m = 16 * scale;
      const len = 34 * scale;
      ctx.strokeStyle = '#e8c15a';
      ctx.lineWidth = Math.max(2, 2 * scale);
      ctx.beginPath();
      ctx.moveTo(m, m + len); ctx.lineTo(m, m); ctx.lineTo(m + len, m);
      ctx.moveTo(out.width - m - len, m); ctx.lineTo(out.width - m, m); ctx.lineTo(out.width - m, m + len);
      ctx.moveTo(out.width - m, out.height - m - len); ctx.lineTo(out.width - m, out.height - m); ctx.lineTo(out.width - m - len, out.height - m);
      ctx.moveTo(m + len, out.height - m); ctx.lineTo(m, out.height - m); ctx.lineTo(m, out.height - m - len);
      ctx.stroke();
    }
    out.toBlob((blob) => {
      if (!blob) return;
      const a = document.createElement('a');
      a.href = URL.createObjectURL(blob);
      a.download = formatPhotoSnapshotName(street, hour);
      document.body.appendChild(a);
      a.click();
      a.remove();
      setTimeout(() => URL.revokeObjectURL(a.href), 4000);
    }, 'image/png');
    return true;
  } catch { return false; }
}
// Input: keyboard, touch joystick and interact button
const keys = new Set();
window.addEventListener('keydown', (e) => {
  if (e.code.startsWith('Arrow')) e.preventDefault();
  keys.add(e.code);
  if (!e.repeat && e.code === 'KeyP') togglePhotoMode();
  if (!e.repeat && e.code === 'Escape' && photoMode) setPhotoMode(false);
  if (!e.repeat && photoMode) {
    if (e.code === 'KeyV') { cyclePhotoFrame(photoPolishState); syncPhotoFrameUI(); }
    else if (e.code === 'KeyL') { cyclePhotoLight(photoPolishState, e.shiftKey ? -1 : 1); applyPhotoLightPreset(); }
    else if (e.code === 'KeyS') savePhotoSnapshot();
    else if (/^Digit[1-5]$/.test(e.code)) { setPhotoLightPreset(photoPolishState, Number(e.code.slice(-1)) - 1); applyPhotoLightPreset(); }
  }
  if (e.code === 'KeyE' && !e.repeat) playerInteract();
  if (!e.repeat && roulette.active && !roulette.scuffle && rouletteNearTable()) {
    if (e.code === 'KeyQ') rouletteCycleStake();
    else if (e.code === 'KeyR') rouletteCycleBet();
  } else if (!e.repeat && e.code === 'KeyR') {
    cycleRadio();
  }
  if (e.code === 'KeyQ' && !e.repeat && tanzActive && !paperChannel && !channel
    && distTo(player, TANZ_X, TANZ_Z) <= 2.8) tanzAdvance('circle');
  if (!photoMode && !e.repeat && ['Digit1', 'Digit2', 'Digit3', 'Digit4', 'Digit5', 'Digit6', 'Digit7', 'Digit8'].includes(e.code)) {
    selectWeaponSlot(Number(e.code.slice(-1)) - 1);
  }
  if (e.code === 'KeyF' && !e.repeat && !e.ctrlKey && !e.metaKey && !e.altKey) {
    if (!tryBulliToggle()) attackWeb();
  }
  if (e.code === 'AltLeft' && !e.repeat && !B.driving) {
    e.preventDefault();
    combatLive.dodgeT = 0.35; // COMBAT-EXPANSION: Ausweichen (Alt)
    console.log('[combat] dodge alt');
  }
  if (e.code === 'KeyX' && !e.repeat && williPanelEl && williPanelEl.style.display !== 'none') {
    toggleWaffenPanel(false); // COMBAT-EXPANSION: Willi-Panel zu
  }
  if (e.code === 'KeyH' && !e.repeat && B.driving) {
    playHorn();
    console.log('[bulli] horn');
  }
  if (!e.repeat && e.code === 'KeyI') toggleInventoryPanel();
  if (!e.repeat && e.code === 'KeyM') hesepeWorld.toggleMap();
  if (!e.repeat && e.code === 'KeyB') toggleBusModal();
  if (!e.repeat && e.code === 'KeyN') startContractByKey();
  if (!e.repeat && e.code === 'Escape' && busModalOpen) closeBusModal();
  if (!e.repeat && e.code === 'Escape' && gfxModalOpen) toggleGfxModal(false);
  if (!e.repeat && e.code === 'F3') { e.preventDefault(); togglePerfHud(); }
});
window.addEventListener('keyup', (e) => keys.delete(e.code));
window.addEventListener('blur', () => keys.clear());

const joy = { id: null, x: 0, y: 0 };
const joyBase = $('joyBase');
const joyKnob = $('joyKnob');

function joyUpdate(e) {
  const rect = joyBase.getBoundingClientRect();
  const cx = rect.left + rect.width / 2;
  const cy = rect.top + rect.height / 2;
  let dx = e.clientX - cx;
  let dy = e.clientY - cy;
  const max = 38;
  const len = Math.hypot(dx, dy);
  if (len > max) {
    dx = (dx / len) * max;
    dy = (dy / len) * max;
  }
  joy.x = dx / max;
  joy.y = dy / max;
  joyKnob.style.transform = `translate(${dx}px, ${dy}px)`;
}

function joyReset() {
  joy.id = null;
  joy.x = 0;
  joy.y = 0;
  joyKnob.style.transform = 'translate(0px, 0px)';
}

joyBase.addEventListener('pointerdown', (e) => {
  e.preventDefault();
  joy.id = e.pointerId;
  try { joyBase.setPointerCapture(e.pointerId); } catch { /* noop */ }
  joyUpdate(e);
});
joyBase.addEventListener('pointermove', (e) => {
  if (joy.id === e.pointerId) joyUpdate(e);
});
joyBase.addEventListener('pointerup', (e) => {
  if (joy.id === e.pointerId) joyReset();
});
joyBase.addEventListener('pointercancel', joyReset);

// Look around: drag on the scene (mouse or touch, separate from joystick).
const look = { id: null, x: 0, y: 0 };
container.style.touchAction = 'none';
if (renderer && renderer.domElement) renderer.domElement.style.touchAction = 'none';
container.addEventListener('pointerdown', (e) => {
  if (look.id !== null) return;
  look.id = e.pointerId;
  look.x = e.clientX;
  look.y = e.clientY;
  try { container.setPointerCapture(e.pointerId); } catch { /* noop */ }
});
container.addEventListener('pointermove', (e) => {
  if (look.id !== e.pointerId) return;
  const dx = e.clientX - look.x;
  const dy = e.clientY - look.y;
  look.x = e.clientX;
  look.y = e.clientY;
  if (B.driving) {
    driveCamOffset = Math.max(-1.4, Math.min(1.4, driveCamOffset - dx * 0.0045));
  } else {
    viewYaw -= dx * 0.0045;
  }
  viewPitch = Math.max(-1.1, Math.min(1.1, viewPitch - dy * 0.0035));
});
const lookEnd = (e) => { if (look.id === e.pointerId) look.id = null; };
container.addEventListener('pointerup', lookEnd);
// COMBAT-EXPANSION Maus: Rechtsklick halten = Guard, Linksklick im Kampf = Schlag.
container.addEventListener('contextmenu', (e) => e.preventDefault());
container.addEventListener('pointerdown', (e) => {
  if (e.button === 2) mouseGuard = true;
  else if (e.button === 0 && combatLive.bout.active && !B.driving) attackWeb();
});
window.addEventListener('pointerup', (e) => { if (e.button === 2) mouseGuard = false; });
container.addEventListener('pointercancel', lookEnd);

elInteractBtn.addEventListener('pointerdown', (e) => {
  e.preventDefault();
  playerInteract();
});

$('resetBtn').addEventListener('click', () => {
  if (!window.confirm('Spielstand wirklich löschen?')) return;
  try { localStorage.removeItem(SAVE_KEY); } catch { showSaveWarning(); }
  window.location.reload();
});

// Ton-Schalter (Zustand bleibt im Browser gespeichert).
refreshSoundBtn();
const soundBtnEl = $('soundBtn');
if (soundBtnEl) {
  soundBtnEl.addEventListener('click', () => {
    soundOn = !soundOn;
    try { localStorage.setItem(SOUND_KEY, soundOn ? 'an' : 'aus'); } catch { /* optional */ }
    refreshSoundBtn();
    refreshAmbientGain();
    refreshRadioGain();
    refreshSoundscapeGains();
    if (soundOn) playTone('ok');
  });
}
window.addEventListener('pointerdown', () => ensureAudio(), { passive: true });
window.addEventListener('keydown', () => ensureAudio());

// Einklappbare Panels: Steuer, Skills, Hilfe und Shop.
const PANEL_KEY = 'asylheim-panels-v1';
let panelState = { tax: false, skill: true, help: true, shop: false, inv: true };
try {
  const savedPanels = JSON.parse(localStorage.getItem(PANEL_KEY) || 'null');
  if (savedPanels && typeof savedPanels === 'object') panelState = { ...panelState, ...savedPanels };
} catch { /* Standardwerte */ }
if (window.matchMedia && window.matchMedia('(pointer: coarse)').matches && panelState.tax === false) {
  try {
    if (!JSON.parse(localStorage.getItem(PANEL_KEY) || 'null')) panelState.tax = true;
  } catch { panelState.tax = true; }
}
function savePanelState() {
  try { localStorage.setItem(PANEL_KEY, JSON.stringify(panelState)); } catch { /* optional */ }
}
function applyPanelState() {
  const defs = [
    ['tax', 'taxPanel', 'taxToggleBtn'],
    ['skill', 'skillPanel', 'skillToggleBtn'],
    ['help', 'helpPanel', 'helpToggleBtn'],
    ['inv', 'invPanel', 'invHeadBtn']
  ];
  for (const [key, panelId, btnId] of defs) {
    const panel = $(panelId);
    const btn = $(btnId);
    const collapsed = !!panelState[key];
    if (panel) panel.classList.toggle('collapsed', collapsed);
    if (btn) {
      btn.textContent = collapsed ? '+' : '–';
      btn.setAttribute('aria-expanded', collapsed ? 'false' : 'true');
    }
  }
  const shop = $('shop');
  const shopBtn = $('shopToggleBtn');
  if (shop) shop.classList.toggle('shopHidden', !!panelState.shop);
  if (shopBtn) {
    shopBtn.textContent = panelState.shop ? 'Shop +' : 'Shop –';
    shopBtn.setAttribute('aria-expanded', panelState.shop ? 'false' : 'true');
  }
  const invChip = $('invToggleBtn');
  if (invChip) invChip.setAttribute('aria-expanded', panelState.inv ? 'false' : 'true');
}
function wirePanelToggle(key, btnId) {
  const btn = $(btnId);
  if (!btn) return;
  btn.addEventListener('click', () => {
    panelState[key] = !panelState[key];
    savePanelState();
    applyPanelState();
    playTone('click');
  });
}
function toggleInventoryPanel() {
  panelState.inv = !panelState.inv;
  savePanelState();
  applyPanelState();
  renderInventory();
}
wirePanelToggle('tax', 'taxToggleBtn');
wirePanelToggle('skill', 'skillToggleBtn');
wirePanelToggle('help', 'helpToggleBtn');
wirePanelToggle('shop', 'shopToggleBtn');
wirePanelToggle('inv', 'invHeadBtn');
const invChipBtn = $('invToggleBtn');
if (invChipBtn) {
  invChipBtn.addEventListener('click', () => {
    toggleInventoryPanel();
    playTone('click');
  });
}
{
  const mBtn = $('milestoneToggleBtn');
  const mPanel = $('milestonePanel');
  if (mBtn && mPanel) {
    mBtn.addEventListener('click', () => {
      const collapsed = mPanel.classList.toggle('collapsed');
      mBtn.textContent = collapsed ? '+' : '–';
      mBtn.setAttribute('aria-expanded', collapsed ? 'false' : 'true');
      playTone('click');
    });
  }
}
applyPanelState();

function resolveObstacles() {
  for (const ob of obstacles) {
    const dx = player.position.x - ob.x;
    const dz = player.position.z - ob.z;
    const d = Math.hypot(dx, dz);
    const min = ob.r + 0.35;
    if (d > 0.0001 && d < min) {
      player.position.x = ob.x + (dx / d) * min;
      player.position.z = ob.z + (dz / d) * min;
    }
  }
}

function updatePlayer(dt) {
  if (B.driving) {
    updateBulliDrive(dt);
    bobAmp += (0 - bobAmp) * Math.min(1, dt * 8);
    return;
  }
  if (portalFadeBusy) {
    player.rotation.y = viewYaw;
    return;
  }
  // Paper work, peeling and the Codebeutel comic bind the player:
  // no walking, only looking around.
  if (paperChannel || potatoPeeling || comicActive || seminarChannel) {
    player.rotation.y = viewYaw;
    bobAmp += (0 - bobAmp) * Math.min(1, dt * 8);
    strideAcc = 0;
    animateActor(player, dt, false);
    return;
  }
  if (keys.has('ArrowLeft')) viewYaw += 2.3 * dt;
  if (keys.has('ArrowRight')) viewYaw -= 2.3 * dt;
  let fwd = 0;
  let strafe = 0;
  if (keys.has('KeyW') || keys.has('ArrowUp')) fwd += 1;
  if (keys.has('KeyS') || keys.has('ArrowDown')) fwd -= 1;
  if (keys.has('KeyD')) strafe += 1;
  if (keys.has('KeyA')) strafe -= 1;
  if (Math.abs(joy.x) > 0.12 || Math.abs(joy.y) > 0.12) {
    strafe += joy.x;
    fwd += -joy.y;
  }
  if (subStageForPeg(S.alkPeg || 0) >= 3) { fwd += Math.sin(elapsedGlobal * 11) * 0.12; strafe += Math.cos(elapsedGlobal * 9) * 0.12; } // Substanz: Steuerungsrauschen
  const len = Math.hypot(fwd, strafe);
  const moving = len > 0.05;
  if (moving) {
    const f = len > 1 ? fwd / len : fwd;
    const s = len > 1 ? strafe / len : strafe;
    const fx = Math.sin(viewYaw);
    const fz = Math.cos(viewYaw);
    const rx = -Math.cos(viewYaw);
    const rz = Math.sin(viewYaw);
    player.position.x += (fx * f + rx * s) * playerSpeed() * dt;
    player.position.z += (fz * f + rz * s) * playerSpeed() * dt;
    if (subStageForPeg(S.alkPeg || 0) >= 2) { const lat = Math.sin(elapsedGlobal * 0.8) * 0.3 * dt; player.position.x += rx * lat; player.position.z += rz * lat; } // Substanz: Laufdrift
    bobPhase += dt * 9.5 * (playerSpeed() / 5.4);
    strideAcc += playerSpeed() * dt;
    if (strideAcc >= strideLengthForSpeed(playerSpeed())) {
      strideAcc = 0;
      playFootstepFromSurface(currentInteriorId ? 'tile' : footSurfaceAt(player.position.z), playerSpeed() > 6.2);
    }
    resolveObstacles();
  }
  bobAmp += ((moving ? 1 : 0) - bobAmp) * Math.min(1, dt * 8);
  player.rotation.y = viewYaw;
  if (currentInteriorId) {
    const iDef = interiorDefFor(currentInteriorId);
    player.position.x = Math.max(iDef.ox - ROOM_CFG.boundX, Math.min(iDef.ox + ROOM_CFG.boundX, player.position.x));
    player.position.z = Math.max(iDef.oz + ROOM_CFG.boundMinZ, Math.min(iDef.oz + ROOM_CFG.boundMaxZ, player.position.z));
  } else if (player.position.z > 8.0 || Math.abs(player.position.x) > 14.5) {
    const minZ = player.position.z > 8.0 ? (Math.abs(player.position.x) < 2.1 ? 7.6 : 8.0) : -696;
    player.position.x = Math.max(-696, Math.min(696, player.position.x));
    player.position.z = Math.max(minZ, Math.min(696, player.position.z));
  } else {
    const maxZ = Math.abs(player.position.x) < 2.1 ? 12 : 7.5;
    player.position.x = Math.max(-13.4, Math.min(13.4, player.position.x));
    player.position.z = Math.max(-7.4, Math.min(maxZ, player.position.z));
  }
  animateActor(player, dt, moving);
  if (currentInteriorId) player.position.y = 0.02 + Math.abs(Math.sin(bobPhase)) * 0.045 * bobAmp;
  else player.position.y = hesepeGroundHeightAt(player.position.x, player.position.z);
}
// Camera, main loop and init. First person: eye at the player head.
/* P0-Skalierung (wt-173): grosszuegige 3rd-Person- und Fahr-Kamera,
   damit die jetzt echten Gebaeudehoehen Weite und Massstab zeigen. */
const THIRD_PERSON_CAM = { dist: 6.8, yOff: 1.15 };
const DRIVE_CAM = { dist: 10.5, height: 4.2 };
let driveCamYaw = null;
let driveCamOffset = 0;
function updateCamera(dt) {
  if (B.driving) {
    driveCamYaw = lerpAngle(driveCamYaw === null ? B.yaw : driveCamYaw, B.yaw + driveCamOffset, Math.min(1, dt * 4.5));
    const dist = DRIVE_CAM.dist;
    const height = DRIVE_CAM.height + hesepeGroundHeightAt(B.x, B.z);
    camera.position.set(
      B.x - Math.sin(driveCamYaw) * dist,
      height,
      B.z - Math.cos(driveCamYaw) * dist
    );
    camera.lookAt(B.x + Math.sin(B.yaw) * 3, 1.4, B.z + Math.cos(B.yaw) * 3);
    if (weaponView) weaponView.visible = false;
    if (muzzleT > 0) { muzzleT -= dt; if (muzzleT <= 0) setMuzzleFlash(false); }
    return;
  }
  const subJitOn = withdrawalActive() && !(((S.stressStatus || 0) === 1) && (S.smokeT || 0) > 0); // Substanz: Kippe nimmt Entzug-Jitter
  const ej = ((subJitOn ? Math.sin(elapsedGlobal * 13.7) * 0.018 : 0) * razorJitterFactor() + Math.sin(elapsedGlobal * 17.0) * 0.008 * (S.razorTremor || 0) + (razorShakeT > 0 ? Math.sin(elapsedGlobal * 31.0) * 0.004 * Math.min(1, razorShakeT * 4) : 0)) + Math.sin(elapsedGlobal * 1.7) * 0.02 * subSwayFactor(subStageForPeg(S.alkPeg || 0));
  const ex = (subJitOn ? Math.cos(elapsedGlobal * 11.3) * 0.014 : 0) * razorJitterFactor() + Math.cos(elapsedGlobal * 19.0) * 0.005 * (S.razorTremor || 0);
  const bobBlocked = menuOpen || taxDialogOpen || B.driving || channel || paperChannel || potatoPeeling || comicActive || seminarChannel;
  const bobScale = bobBlocked ? 0 : (S.weaponSlot === 3 ? 0.3 : 1);
  const eyeY = FLOOR_Y + 1.62 + (currentInteriorId ? 0 : hesepeGroundHeightAt(player.position.x, player.position.z)) + Math.sin(bobPhase) * 0.045 * bobAmp * bobScale + ej;
  const cp = Math.cos(viewPitch);
  if (optThirdPerson) {
    const dist = THIRD_PERSON_CAM.dist;
    camera.position.set(
      player.position.x - Math.sin(viewYaw) * cp * dist + ex,
      eyeY + THIRD_PERSON_CAM.yOff,
      player.position.z - Math.cos(viewYaw) * cp * dist
    );
    camera.lookAt(player.position.x, eyeY - 0.1, player.position.z);
  } else {
    camera.position.set(player.position.x + ex, eyeY, player.position.z);
    camera.lookAt(
      player.position.x + Math.sin(viewYaw) * cp,
      eyeY + Math.sin(viewPitch),
      player.position.z + Math.cos(viewYaw) * cp
    );
  }
  if (weaponView) weaponView.visible = !optThirdPerson;
  // Ego-Waffe: Lauf-Wippen wie die Kamera, kurzer Kick beim Wechsel.
  weaponKick = Math.max(0, weaponKick - dt * 3.2);
  if (muzzleT > 0) { muzzleT -= dt; if (muzzleT <= 0) setMuzzleFlash(false); }
  weaponView.position.set(
    0.30,
    -0.26 + Math.sin(bobPhase) * 0.014 * bobAmp * bobScale,
    -0.55 + weaponKick * 0.07
  );
  weaponView.rotation.x = weaponKick * 0.35;
  // COMBAT-EXPANSION: Guard hebt die Waffe, Stoss/Klinge faehrt vor (Schnitt seitlich).
  if (combatLive.guard && S.weaponSlot !== 3) {
    weaponView.position.y += 0.055;
    weaponView.rotation.z = 0.10;
  } else {
    weaponView.rotation.z = 0;
  }
  if (combatLive.swingT > 0) {
    const sw = Math.sin((1 - combatLive.swingT / 0.22) * Math.PI);
    const isSlash = S.weaponSlot === 1 && combatLive.lastKind === 1;
    weaponView.position.z -= sw * (isSlash ? 0.10 : 0.06);
    weaponView.rotation.y = isSlash ? -sw * 0.35 : 0;
  } else {
    weaponView.rotation.y = 0;
  }
}

window.addEventListener('resize', () => {
  camera.aspect = window.innerWidth / window.innerHeight;
  camera.updateProjectionMatrix();
  if (renderer) renderer.setSize(window.innerWidth, window.innerHeight);
});

const clock = new THREE.Clock();
let saveTimer = 0;
let firstFrame = true;

// Hintergrund-Rueckkehr: dt bleibt gekappt, dazu ein ehrlicher Ertrag fuer
// die Abwesenheit (Produktion und laufender Betrieb, hoechstens 5 Minuten).
// Die Steuerwoche und laufende Aufgaben laufen im Hintergrund nicht weiter.
let hiddenAtMs = null;
function grantReturnYield(awaySeconds) {
  const capped = Math.min(300, Math.max(0, awaySeconds));
  if (capped < 20) return;
  if (channel) channel = null;
  if (paperChannel) paperChannel = null;
  const before = { geld: S.geld, essen: S.essen, hygiene: S.hygiene };
  updateProduction(capped);
  updateStaffSystems(capped);
  clampState();
  const mins = Math.max(1, Math.round(capped / 60));
  const geldGain = S.geld - before.geld;
  const essenGain = S.essen - before.essen;
  const hygieneGain = S.hygiene - before.hygiene;
  const bits = [];
  if (geldGain > 0) bits.push(`+${eur(geldGain)} aus laufendem Betrieb`);
  if (essenGain > 0) bits.push(`+${essenGain} Essen`);
  if (hygieneGain > 0) bits.push(`+${hygieneGain} Hygiene`);
  toast(`Willkommen zurück! ${mins} Min. im Hintergrund: ${bits.length ? bits.join(', ') : 'die Produktion lief weiter'} (gedeckelt). Die Steuerwoche hat pausiert.`, 'gold');
  if (geldGain > 0) spawnFloater(`+${eur(geldGain)}`, 'pos');
  playTone('coin');
  saveState();
  updateHUD();
}
document.addEventListener('visibilitychange', () => {
  if (document.hidden) {
    hiddenAtMs = performance.now();
    keys.clear();
    joyReset();
    saveState();
  } else if (hiddenAtMs !== null) {
    const away = (performance.now() - hiddenAtMs) / 1000;
    hiddenAtMs = null;
    clock.getDelta();
    grantReturnYield(away);
  }
});

function animate() {
  requestAnimationFrame(animate);
  // Frames sind auf 50 ms gekappt, damit ein Ruckler oder ein Hintergrund-
  // Tab keinen Zeitsprung ausloest.
  const rawDt = clock.getDelta();
  const dt = Math.min(0.05, rawDt);
  elapsedGlobal += dt;
  if (!menuOpen) { // Hauptmenü offen: Welt steht, nur Bild bleibt
    updatePlayer(dt);
    updateResident(dt, elapsedGlobal);
    updateDemenz(dt, elapsedGlobal);
    updateCombat(dt);
    mobUpdateWeb(dt); // GTA-MOB: Meute-Verfolgung, Ring, Schlaege, Beruhigung
    updateCorpses(dt);
    updateAutomations(dt);
    updateChannel(dt);
    updateProduction(dt);
    updateStaffSystems(dt);
    updateTaxSystems(dt);
    updatePotato(dt);
    updateSynagogueEventW(dt);
    updateCodebeutelW(dt);
    updateEvents(dt);
    updateNeeds(dt);
    updateTanzEvent(dt);
    updateWeste(dt);
    updateRoulette(dt);
    updateKot(dt);
    updateBedArson(dt); // Feature d-beds: Brand-Regeln + Flammen je Frame
    updateSubstanceWeb(dt); // Substanz (Chunk 1): Pegel/Rauchen/Kanaele je Frame
    updateRazorWeb(dt); // Razor (Chunk 2): Ritz-Kanal/Blutung/Tremor je Frame
    updateGhostWeb(dt); // Ghost (Chunk 3): Geist-Flug/Kampf/Gruppen je Frame (transient)
    airShotTickWeb(dt); // Chunk 3: Luftschuss-Fenster (30 s Ruhe resetten die Serie)
    updateWanted(dt);
    updateFacilities(dt);
    updateUltimateSystems(dt);

    updateWealth(dt);
    updateWeather(dt);
    if (!currentInteriorId) { updateTraffic(dt); updatePedestrians(dt); }
    else updateInteriorIdle(dt);
    updateStreetTreeWind(streetTreeMatsMain, photoEffectiveElapsed());
    hesepeWorld.tick(dt, {
      focusX: B.driving ? B.x : player.position.x,
      focusZ: B.driving ? B.z : player.position.z,
      focusYaw: B.driving ? B.yaw : viewYaw,
      bulliX: B.x, bulliZ: B.z, driving: B.driving, drivingBulli: B.driving, bulliYaw: B.yaw,
      discoveryMask: S.hesepeDiscoveryMask || 0,
      /* Heim-Ausbaustufen (Pfeiler 15): S.facilities -> 4-Bit-Maske fuer die 3D-Spiegelung. */
      expansionsMask: (facilityOwned('solardach') ? 1 : 0) | (facilityOwned('sprachkurs') ? 2 : 0) | (facilityOwned('garten') ? 4 : 0) | (facilityOwned('wallbox') ? 8 : 0),
      hour: clockHourForPhase((DAY_PHASE + photoEffectiveElapsed() / DAY_PERIOD) % 1),
      dayElev, interior: !!currentInteriorId, elapsed: elapsedGlobal, skyDome,
      /* Regen-Finish + Wetterleuchten: 3D-Regen kippt mit B.speed
         (0..95 km/h), Donner nur mit Ton (soundOn) und SFX-Pegel.
         Tick-Hook lebendige Welt: Binnenschiff, Traktor und Stoerche
         synchronisieren in hesepeWorld.tick aus hour/interior oben. */
      raining: weatherState.kind === 'Regen',
      cloudsOn: gfxSettings.cloudsOn, rainFxOn: gfxSettings.rainFxOn,
      bulliSpeed: B.driving ? B.speed : 0,
      audioCtx, soundOn: soundOn && !menuOpen, sfxVol: optSfxVol / 100
    });
    updateBusContractsHud(dt);
    updateTrophySystem();
    updateDiscoverySystem();
    for (const p of settledPeople) facePlayerTurn(p);
    if (resident && resident.state === 'waiting') facePlayerTurn(resident.obj);
    for (const dm of doorwayMeshes) {
      const pulse = 1 + Math.sin(elapsedGlobal * 3.2 + dm.def.x) * 0.12;
      dm.ring.scale.set(pulse, pulse, 1);
      dm.ring.material.opacity = 0.65 + Math.sin(elapsedGlobal * 3.2 + dm.def.z) * 0.25;
      dm.chev.position.y = (dm.def.id === 'privathaus' ? FLOOR_Y + 0.06 : 0.07) + 2.3 + Math.sin(elapsedGlobal * 2.6 + dm.def.x) * 0.18;
      dm.chev.rotation.y += dt * 1.8;
    }
    parkRing.material.opacity = B.driving && B.cargo > 0 ? 0.95 : 0.45;
    updateGoalTimer(dt);
    if ((S.invBoostLeft || 0) > 0) S.invBoostLeft = Math.max(0, S.invBoostLeft - dt);
    updateInvPickups(dt);
    if (anyStinky()) {
      stinkAcc += dt * 0.5;
      const whole = Math.floor(stinkAcc);
      if (whole > 0) {
        S.zufrieden -= whole;
        stinkAcc -= whole;
      }
    } else {
      stinkAcc = 0;
    }
  }
  /* Zonen-Klanglandschaft: Waldwind, Schnellstrassen, Bahnuebergang und
     RB18-Abfahrtshupe aus hesepe_world.js. Stumm im Menue, drinnen und
     bei ausgeschaltetem Ton (0 CPU, keine Autoplay-Fehler). */
  try {
    updateHesepeZoneAudio(dt,
      B.driving ? B.x : player.position.x, B.driving ? B.z : player.position.z,
      !!currentInteriorId, !soundOn || menuOpen, optSfxVol / 100, audioCtx, {
        crossingActive: hesepeWorld.crossing().active,
        trainMode: hesepeWorld.train.mode
      });
  } catch { /* Zone-Audio ist optional */ }
  updateCamera(dt);
  updateAtmosphere();
  syncHesepePostFx();
  updateSparkles(dt);
  if (!menuOpen) { updateHUD(); updateGtaHud(dt); }

  saveTimer += dt;
  if (saveTimer >= 6) {
    saveTimer = 0;
    saveState();
  }
  if (renderer) renderer.render(scene, camera);
  updatePerfHud(dt, rawDt);
  if (firstFrame) {
    firstFrame = false;
    $('loading').style.display = 'none';
  }
}

restoreSettledPeople();
restoreComplaints();
syncKotMeshes();
westeRestore();
updateBeds();
syncAutomations();
syncCaregivers();
ensureTaxOfficer();
if (new URLSearchParams(window.location.search).has('taxAuditNow')) {
  spawnResident();
  S.weekLeft = 0;
}
// Waffen-Slotleiste und Hilfe-Zeile erzeugen (nur hier, kein HTML-Eingriff noetig).
weaponBarEl = document.createElement('div');
weaponBarEl.id = 'weaponBar';
weaponBarEl.setAttribute('aria-label', 'Waffenslots');
weaponBarEl.style.cssText = 'position:fixed;top:70px;right:12px;z-index:40;display:flex;gap:6px;align-items:center;'
  + 'background:rgba(18,22,18,0.72);border:1px solid rgba(255,255,255,0.28);border-radius:999px;'
  + 'padding:6px 12px;backdrop-filter:blur(6px);color:#f5f5f5;font:600 13px system-ui,sans-serif;';
document.body.appendChild(weaponBarEl);
const crosshairEl = document.createElement('div');
crosshairEl.id = 'crosshair';
crosshairEl.style.cssText = 'position:fixed;left:50%;top:50%;width:8px;height:8px;margin:-4px 0 0 -4px;'
  + 'border-radius:50%;background:rgba(255,240,160,.92);box-shadow:0 0 6px rgba(0,0,0,.85);'
  + 'z-index:35;display:none;pointer-events:none;';
document.body.appendChild(crosshairEl);
const helpBodyEl = $('helpBody');
if (helpBodyEl) {
  const hp = document.createElement('p');
  hp.innerHTML = '<b>Waffen:</b> Tasten 1–5 wechseln Faust/Messer/Schläger/Pistole/Knoblauch, <b>F</b> schlägt zu oder schießt (Pistole mit Zielkreuz). Pistole (120 EUR, Munition 12 EUR), Messer und Schläger gibt es im Baumarkt. Bewohner bluten aus, die Müllabfuhr holt Leichen mit <b>E</b> (10 EUR). Ein Schuss auf Staatsbürger kostet 25 EUR und setzt euch an den Eingang zurück.';
  helpBodyEl.appendChild(hp);
  const dp = document.createElement('p');
  dp.innerHTML = '<b>Heim-Bulli und Dorf:</b> Durch den Eingang nach Süden ins Dorf Hesepe laufen. Am Bulli (Parkring) <b>F</b> einsteigen, <b>W/S</b> fahren, <b>A/D</b> lenken, <b>H</b> hupt, <b>E</b> tankt an der Tankstelle (10 EUR) und lädt am Hallenparkplatz ab. Goldene Türringe zu Fuß mit <b>E</b> betreten: Bank, Baumarkt, Nahversorger, Tankstelle und Privathaus als echte Innenräume mit Schalter, Ausgang am grün-goldenen Ring an der Tür.';
  helpBodyEl.appendChild(dp);
  const hp2 = document.createElement('p');
  hp2.innerHTML = '<b>Bramsche-Hesepe (1,4 km):</b> Das LAB bleibt euer Zuhause, rundum liegt die echte Gegend: Wohngebiet Im Rehhagen im Westen und Norden, B68 und B218 mit 2-Ohren-Anschlussstelle und Brücke im Osten und Süden, Gewerbegebiet mit roter Sonderposten-Halle, Kirche, Grundschule und Bahnhof Hesepe mit RB18 im Osten. Der Bulli schafft jetzt 67–83 km/h. Auf B68/B218 fahren Autos, der Linienbus pendelt zum Bahnhof und hält am LAB-Tor (<b>HESEPE LAB</b>). <b>M</b> öffnet die große Hesepe-Karte. Der Himmel (Sonne, Mond, Sterne) wandert mit euch, auch weit die B68 entlang.';
  helpBodyEl.appendChild(hp2);
}
const gtaApi = {
  cfg: GTA_BULLI,
  park: GTA_PARK,
  textures: GTA_TEXTURE_NAMES.slice(),
  doorways: DOORWAY_DEFS.map((d) => ({ ...d })),
  buildings: VILLAGE_BUILDINGS.map((b) => b[0]),
  snapshot: () => ({
    driving: B.driving,
    x: Math.round(B.x * 10) / 10, z: Math.round(B.z * 10) / 10,
    yaw: Math.round(B.yaw * 100) / 100,
    speedKmh: Math.round(Math.abs(B.speed) * 3.6),
    fuel: Math.round(B.fuel), cargo: B.cargo, fuelMax: bulliFuelCapForLv(S.bulliTankLv), cargoMax: bulliCargoCapForLv(S.bulliCargoLv), bulliUpgrades: { cargo: S.bulliCargoLv || 0, tank: S.bulliTankLv || 0, turbo: S.bulliTurboLv || 0 }, cargoValue: bulliCargoValueForLv(S.bulliCargoLv), speedFactor: bulliSpeedFactorForLv(S.bulliTurboLv), radio: radioStationName(radioMode), radioMode: radioMode,
    geld: S.geld,
    weather: weatherState.kind,
    weatherIn: Math.ceil(weatherState.t),
    texturesBuilt: GTA_TEXTURE_NAMES.filter((n) => !!GTA_TEX[n]).length,
    doorwayCount: DOORWAY_DEFS.length,
    buildingCount: VILLAGE_BUILDINGS.length,
    wantedStars: wantedStarsNow(),
    wantedFine: wantedFineNow(),
    facilities: { ...(S.facilities || {}) },
    facilityPassive: facilityPassivePerMin(),
    celestialHour: Math.round(clockHourForPhase((DAY_PHASE + elapsedGlobal / DAY_PERIOD) % 1) * 10) / 10,
    nearDoorway: (nearestDoorway(B.driving ? B.x : player.position.x, B.driving ? B.z : player.position.z, B.driving ? 3.4 : 2.6) || {}).id || null,
    nearPark: bulliNearPark(B)
  }),
  step: (input, dt) => { bulliStep(B, input, dt); syncBulliMesh(); return gtaApi.snapshot(); },
  toggleBulli: () => tryBulliToggle(),
  interact: () => { if (B.driving) parkInteract() || doorwayInteract(); else doorwayInteract(); return gtaApi.snapshot(); },
  horn: () => { playHorn(); return true; },
  radio: () => cycleRadio(),
  setRadio: (m) => { const r = setRadioMode(m); showRadioToast(); return r; },
  setWeather: (kind) => {
    if (WEATHER_KINDS.includes(kind)) { weatherState.kind = kind; weatherState.t = 60; return kind; }
    return weatherState.kind;
  },
  teleportBulli: (x, z, yaw) => {
    B.x = x; B.z = z; if (yaw !== undefined) B.yaw = yaw;
    B.speed = 0; syncBulliMesh();
    return gtaApi.snapshot();
  },
  setCargo: (n) => { B.cargo = Math.max(0, Math.min(bulliCargoCapForLv(S.bulliCargoLv), Math.floor(n || 0))); syncBulliMesh(); return gtaApi.snapshot(); },
  swing: (phase, moving) => npcSwing(phase, moving)
};
window.__asylWebGTA = gtaApi;
window.__asylCityLife = {
  interiors: INTERIOR_LIST.map((d) => ({ id: d.id, name: d.name, label: d.label, ox: d.ox, oz: d.oz, service: { ...d.service } })),
  doorways: DOORWAY_DEFS.map((d) => ({ ...d })),
  cfg: { traffic: TRAFFIC_CFG, ped: PED_CFG, room: ROOM_CFG },
  current: () => currentInteriorId,
  enter: (id) => {
    const target = id || (nearestDoorway(player.position.x, player.position.z, 2.6) || {}).id;
    return enterInteriorNow(target);
  },
  exit: () => exitInteriorNow(),
  service: () => interiorServiceInteract(),
  tick: (dt) => {
    const s = Math.max(0, Number(dt) || 0);
    const blockers = [{ x: B.x, z: B.z }, { x: player.position.x, z: player.position.z }];
    for (const c of trafficCars) trafficStep(c.state, s, blockers);
    for (const p of streetPeds) pedStep(p.state, s);
    return citySnapshot();
  },
  snapshot: () => citySnapshot(),
  traffic: () => trafficCars.map((c) => ({ ...c.state })),
  pedestrians: () => streetPeds.map((p) => ({ ...p.state })),
  setTraffic: (i, props) => {
    const c = trafficCars[i];
    if (!c) return null;
    Object.assign(c.state, props || {});
    return { ...c.state };
  },
  setPedestrian: (i, props) => {
    const p = streetPeds[i];
    if (!p) return null;
    Object.assign(p.state, props || {});
    return { ...p.state };
  },
  teleportPlayer: (x, z) => {
    player.position.set(x, player.position.y, z);
    return citySnapshot();
  }
};
window.__asylHesepe = {
  world: HESEPE_WORLD,
  zones: HESEPE_ZONES,
  pois: HESEPE_POIS,
  roads: HESEPE_ROADS,
  zoneAt: hesepeZoneAt,
  streetNameAt,
  tachoForSpeed,
  groundHeightAt: hesepeGroundHeightAt,
  counts: hesepeWorld.counts,
  stats: hesepeWorld.stats,
  config: {
    far: HESEPE_CAMERA_FAR,
    fog: HESEPE_FOG,
    bulliMaxSpeed: GTA_BULLI.maxSpeed,
    bulliMaxKmh: Math.round(GTA_BULLI.maxSpeed * 3.6),
    bulliTurboMaxKmh: Math.round(GTA_BULLI.maxSpeed * bulliSpeedFactorForLv(3) * 3.6)
  },
  snapshot: () => hesepeWorld.snapshot(),
  tick: (dt, ctx) => hesepeWorld.tick(dt, ctx || {
    focusX: B.driving ? B.x : player.position.x,
    focusZ: B.driving ? B.z : player.position.z,
    focusYaw: B.driving ? B.yaw : viewYaw,
    bulliX: B.x, bulliZ: B.z, driving: B.driving,
    expansionsMask: (facilityOwned('solardach') ? 1 : 0) | (facilityOwned('sprachkurs') ? 2 : 0) | (facilityOwned('garten') ? 4 : 0) | (facilityOwned('wallbox') ? 8 : 0),
    hour: clockHourForPhase((DAY_PHASE + photoEffectiveElapsed() / DAY_PERIOD) % 1),
    dayElev, interior: !!currentInteriorId, elapsed: elapsedGlobal, skyDome,
    raining: weatherState.kind === 'Regen',
    cloudsOn: gfxSettings.cloudsOn, rainFxOn: gfxSettings.rainFxOn,
    bulliSpeed: B.driving ? B.speed : 0,
    audioCtx, soundOn: soundOn && !menuOpen, sfxVol: optSfxVol / 100
  }),
  toggleMap: (force) => hesepeWorld.toggleMap(force),
  gps: hesepeWorld.gps,
  busStops: HESEPE_FASTTRAVEL_STOPS,
  busQuote: (id) => busQuoteFor(id, busContextNow()),
  openBus: () => toggleBusModal(),
  travelBus: (id) => travelBusTo(id),
  busModalOpen: () => busModalOpen,
  photoMode: () => photoMode,
  togglePhotoMode: () => togglePhotoMode(),
  photoFrame: () => photoPolishState.frame,
  photoLight: () => (PHOTO_LIGHT_PRESETS[photoPolishState.lightIndex] || PHOTO_LIGHT_PRESETS[0]).id,
  photoSnapshot: () => savePhotoSnapshot(),
  gfx: () => ({ ...gfxSettings }),
  setGfx: (patch) => setGfxSettings(patch),
  gfxModalOpen: () => gfxModalOpen,
  toggleGfx: () => toggleGfxModal(),
  togglePerfHud: () => togglePerfHud(),
  contracts: hesepeWorld.contracts,
  startContract: () => startContractByKey(),
  clouds: () => hesepeWorld.clouds.map((c) => ({ x: c.x, y: c.y, z: c.z })),
  crossing: () => hesepeWorld.crossing(),
  lanternGlow: () => hesepeWorld.lanternGlow(),
  cars: () => hesepeWorld.cars.map((c) => ({ ...c })),
  bus: () => ({ ...hesepeWorld.bus }),
  train: () => ({ ...hesepeWorld.train })
};
updateWeaponView();
buildShop();
initRadio();
buildInvPickups();
renderInventory();
buildWealthShopButtons();
syncWealthMeshes();
ensureEssencePanel();
$('taxOkBtn').addEventListener('click', confirmTaxAudit);
$('taxCreditBtn').addEventListener('click', () => {
  if (hireCaregiverCredit()) confirmTaxAudit();
});
window.__asylTax = {
  snapshot: () => ({
    week: S.weekNum,
    weekLeft: Math.round(S.weekLeft),
    geld: S.geld,
    ruf: S.ruf,
    careLvl: S.careLvl,
    mustHire: !!S.mustHireCare,
    taxDialogOpen,
    papers: allTaxEntries().map(({ entry, current }) => ({
      name: entry.name, current, paper: entry.paper,
      prog: Math.round(entry.prog), caregiver: entry.caregiver
    })),
    complaints: complaints.map((c) => ({ name: c.name, anzeige: c.anzeige })),
    skillPoints: S.skillPoints || 0,
    skills: SKILLS.filter((s) => hasSkill(s.id)).map((s) => s.id),
    skillCount: SKILLS.length,
    eventCount: allEventCount(),
    generatedEventCount: GENERATED_EVENT_COUNT,
    penalties: S.penalties.map((p) => ({ ...p })),
    potato: { active: !!S.potatoActive, total: S.potatoTotal || 0, peeled: S.potatoPeeled || 0, peelerLv: S.peelerLv || 0 },
    eisencode: { active: !!S.eisencodeActive && synActive, left: Math.ceil(S.eisencodeLeft || 0), triggers: S.synTriggerCount || 0 },
    broom: !!S.hasBroom,
    garlic: !!S.hasGarlic,
    essence: {
      stars: Number(essenceStars().toFixed(1)),
      starsText: essenceStarsText(),
      needs: { ...(S.needs || {}) },
      needAvg: Math.round(needAvgFor(S.needs)),
      bonus: S.essenceBonus,
      resolved: S.essenceResolved,
      ignored: S.essenceIgnored,
      reviews: (S.essenceReviews || []).map((r) => ({ ...r })),
      tanz: {
        active: tanzActive,
        step: tanzStep,
        resolved: S.tanzResolved,
        ignored: S.tanzIgnored,
        nextIn: Math.max(0, Math.round(tanzNextAt - elapsedGlobal)),
        required: danceRequiredAction(tanzStep)
      }
    }
  }),
  accelerate: (secs = 2) => { S.weekLeft = secs; },
  auditNow: () => { if (!taxDialogOpen) runTaxAudit(); },
  fastSettle: () => {
    if (!resident) return false;
    if (!resident.tax) resident.tax = makeTaxEntry(resident.name);
    settleResident();
    return true;
  },
  giveMoney: (n) => { S.geld += n; updateHUD(); },
  panels: () => ({ ...panelState }),
  simulateReturn: (secs) => { grantReturnYield(secs); return { geld: S.geld, essen: S.essen, hygiene: S.hygiene }; }
};
window.__asylRoulette = {
  cfg: ROULETTE_CFG,
  stakes: ROULETTE_STAKES,
  spots: ROULETTE_SPOTS,
  snapshot: () => ({
    active: roulette.active,
    spot: roulette.spotIdx,
    spotName: rouletteSpot() ? rouletteSpot().label : '',
    aggr: roulette.aggr,
    bet: roulette.bet,
    stake: rouletteStake(),
    scuffle: !!roulette.scuffle,
    taps: roulette.scuffle ? roulette.scuffle.taps : 0,
    need: roulette.scuffle ? roulette.scuffle.need : ROULETTE_CFG.abwehrTaps,
    dirty: Math.ceil(S.playerDirtyTimer || 0),
    geld: S.geld,
    ruf: S.ruf,
    complaints: complaints.length,
    denKind: 'detail-den',
    denVisible: rouletteProp.visible,
    denPockets: rouletteDen.pockets,
    denTextures: rouletteDen.textures.length,
    denMeshes: rouletteMeshCount(rouletteProp),
    denFigures: rouletteDen.figures.length,
    denRotorAngle: Math.round(rouletteDen.rotorAngle * 1000) / 1000,
    denBallRadius: Math.round(rouletteDen.ballRadius * 1000) / 1000
  }),
  den: () => ({
    kind: 'detail-den',
    visible: rouletteProp.visible,
    pockets: rouletteDen.pockets,
    textures: rouletteDen.textures.length,
    meshes: rouletteMeshCount(rouletteProp),
    figures: rouletteDen.figures.length,
    spinBoost: rouletteDen.spinBoost
  }),
  triggerNow: () => { if (!roulette.active) rouletteTrigger(); return roulette.active; },
  spin: (forcedNum) => rouletteSpin(forcedNum),
  report: () => { rouletteReport(); return true; },
  tap: () => rouletteScuffleTapOnInteract(),
  cycleBet: () => { rouletteCycleBet(); return roulette.bet; },
  cycleStake: () => { rouletteCycleStake(); return rouletteStake(); }
};
window.__asylKot = {
  snapshot: () => ({
    active: !!S.kotActive,
    count: kotPileCount(),
    nextIn: Math.max(0, Math.round(S.kotNextIn || 0)),
    spawnIn: Math.max(0, Math.round(S.kotSpawnT || 0)),
    emergency: Math.round(S.kotEmergencyT || 0),
    hygiene: S.hygiene,
    zufrieden: S.zufrieden,
    geld: S.geld
  }),
  triggerNow: () => { if (!S.kotActive) kotTrigger(); return S.kotActive; },
  cleanNear: () => tryKotClean()
};
window.__asylBeds = {
  snapshot: () => ({
    xp: S.bedXp || 0,
    level: bedLevelForXp(S.bedXp || 0),
    perk: bedPerkName(bedLevelForXp(S.bedXp || 0)),
    burning: bedBurningCount(),
    burnt: bedBurntCount(),
    states: [...(S.bedSt || [])],
    quest: S.bedQuest || 0,
    ignitions: S.bedIgnTotal || 0,
    burnouts: S.bedBurnTotal || 0,
    event: S.bedEvent || 0,
    eventT: Math.round((S.bedEventT || 0) * 10) / 10,
    geld: S.geld,
    ruf: S.ruf
  }),
  tick: (dt) => { updateBedArson(Math.max(0, Number(dt) || 0)); return window.__asylBeds.snapshot(); },
  igniteNow: (idx) => { const ok = bedIgniteNow(Math.floor(Number(idx)) || 0, false); applyBedEvents(); saveState(); updateHUD(); return ok; },
  extinguish: (idx) => { const ok = bedExtinguish(Math.floor(Number(idx)) || 0); applyBedEvents(); saveState(); updateHUD(); return ok; },
  repair: (idx) => { const ok = bedRepair(Math.floor(Number(idx)) || 0); applyBedEvents(); saveState(); updateHUD(); return ok; }
};
window.__asylWanted = {
  cfg: WANTED_CFG,
  snapshot: () => ({
    stars: wantedStarsNow(),
    fine: wantedFineNow(),
    calmT: Math.round((S.wantedCalmT || 0) * 10) / 10,
    starsText: wantedStarsText(S.wantedStars),
    nearOffice: wantedNearOffice(),
    soundOn,
    geld: S.geld,
    ruf: S.ruf
  }),
  raise: (reason) => wantedRaise(reason || 'schuss'),
  pay: () => payWantedFine('hook'),
  caught: () => caughtByPolice('hook'),
  tick: (dt) => { updateWanted(Math.max(0, Number(dt) || 0)); return window.__asylWanted.snapshot(); }
};
window.__asylFacilities = {
  defs: FACILITY_DEFS,
  snapshot: () => ({
    facilities: { ...(S.facilities || {}) },
    owned: FACILITY_DEFS.filter((d) => facilityOwned(d.id)).map((d) => d.id),
    passivePerMin: facilityPassivePerMin(),
    taxFactor: facilityTaxFactor(),
    needFactor: facilityNeedFactor(),
    rufCap: facilityRufCap(),
    geld: S.geld,
    ruf: S.ruf,
    fuel: Math.round(B.fuel),
    fuelCap: bulliFuelCapForLv(S.bulliTankLv),
    nearPark: bulliNearPark(B),
    driving: B.driving
  }),
  buy: (id) => buyFacility(id),
  tick: (dt) => { updateFacilities(Math.max(0, Number(dt) || 0)); updateHUD(); return window.__asylFacilities.snapshot(); }
};
window.__asylCelestial = {
  snapshot: () => {
    const phase = (DAY_PHASE + elapsedGlobal / DAY_PERIOD) % 1;
    return {
      phase: Math.round(phase * 1000) / 1000,
      hour: Math.round(clockHourForPhase(phase) * 10) / 10,
      elev: Math.round(dayElev * 100) / 100,
      sunVisible: sunDisc.visible,
      moonVisible: moonDisc.visible,
      starsVisible: starPoints.visible,
      starOpacity: Math.round(starMat.opacity * 100) / 100,
      rainAudible: rainAudibleFor(weatherState.kind, !!currentInteriorId),
      sirenFreq: sirenFreqForT(sirenT),
      wantedStars: wantedStarsNow(),
      soundOn
    };
  },
  bellHour: (h) => isBellHour(h),
  ringBell: (h) => { playBell(h === 12 || h === 18 ? h : 12); return true; }
};
window.__asylIncremental = {
  cfg: INCR_CFG,
  staffIds: STAFF_IDS,
  milestoneNames: MILESTONE_NAMES,
  snapshot: () => ({
    staff: { ...S.staff },
    passivePerMin: Math.round(staffPassivePerMin()),
    passiveRaw: Math.round(staffPassiveRawLive() * 10) / 10,
    multiplier: milestoneMult(),
    milestoneMask: S.milestoneMask,
    milestoneCount: milestoneCountForMask(S.milestoneMask),
    milestones: MILESTONE_NAMES.map((name, i) => ({ idx: i, name, done: !!(S.milestoneMask & (1 << i)) })),
    geld: S.geld,
    ruf: S.ruf,
    incrEarned: S.incrEarned || 0,
    incrStations: S.incrStations || 0,
    incrDeliveries: S.incrDeliveries || 0,
    incrTaxWeeks: S.incrTaxWeeks || 0
  }),
  buyStaff: (id) => buyStaff(id),
  checkMilestones: () => checkMilestones(),
  simulatePassive: (secs) => {
    const before = S.geld;
    updateStaffSystems(Math.max(0, Number(secs) || 0));
    updateHUD();
    return { credited: S.geld - before, geld: S.geld, passivePerMin: Math.round(staffPassivePerMin()) };
  }
};


window.__asylWealth = {
  snapshot: () => ({
    haus: S.privHausStufe || 0,
    auto: S.privAutoStufe || 0,
    schaden: S.privSchaden || 0,
    wohlstand: privWohlstand(),
    brutto: privWohlstandBrutto(),
    stress: S.stressStatus || 0,
    entzug: Math.round(S.entzugTimer || 0),
    withdrawal: withdrawalActive(),
    seminar: S.seminarActive ? `${S.seminarCheckins || 0}/${SEMINAR_TAGE}` : null,
    day: S.dayNum || 1,
    geld: S.geld,
    ruf: S.ruf,
    robberyOpen,
    raubPct: +raubPctFuer(privWohlstand()).toFixed(2),
    abwehr: raubAbwehrChance()
  }),
  buyHaus: () => buyPrivHaus(),
  buyAuto: () => buyPrivAuto(),
  forceRobbery: () => triggerRobbery(),
  resolve: (c) => resolveRobbery(c),
  forceStress: (n) => { S.stressStatus = n; S.entzugTimer = (n === 1 || n === 2) ? ENTZUG_SEK : 0; saveState(); updateHUD(); },
  expireEntzug: () => { S.entzugTimer = 0.05; updateWealth(0.1); },
  nextDay: () => { S.dayT = WEB_TAG_SEK - 0.01; updateWealth(0.02); saveState(); },
  enroll: () => enrollSeminar(),
  checkin: () => startSeminarCheckin(),
  finishChannel: () => { if (seminarChannel) seminarChannel.progress = seminarChannel.duration; },
  assessment: (roll) => gutachtenBestandenFuer(roll),
  giveMoney: (n) => { S.geld += n; updateHUD(); }
};
updateHUD();
saveState();
window.__asylMob = {
  kinds: { hitMelee: MOB_KIND_HIT_MELEE, hitShot: MOB_KIND_HIT_SHOT, weapon: MOB_KIND_WEAPON, rouletteWin: MOB_KIND_ROULETTE_WIN, explosion: MOB_KIND_EXPLOSION, fire: MOB_KIND_FIRE, disturbance: MOB_KIND_DISTURBANCE },
  snapshot: () => {
    const m = mobEnsureState();
    const level = mobLevelForMood(m.mood);
    return {
      mood: Math.round((m.mood || 0) * 10) / 10, level, levelName: mobLevelName(level),
      members: [...m.members], memberCount: m.members.length, grudge: { ...m.grudge },
      chain: m.chain, hotT: Math.round(m.hotT || 0), lastKind: m.lastKind,
      bark: mobBarkFor(m.lastKind, level), geld: S.geld, ruf: S.ruf, playerHp: Math.round(playerHp)
    };
  },
  provoke: (kind, x, z, sev) => { mobProvokeWeb(Math.floor(Number(kind) || 0), Number(x) || player.position.x, Number(z) || player.position.z, Math.max(1, Math.floor(Number(sev) || 1))); return window.__asylMob.snapshot(); },
  hitResident: (idx, dmg, isShot) => { const roster = mobRoster(); const r = roster[Math.max(0, Math.floor(Number(idx) || 0))]; if (r) mobOnResidentHitWeb(r.obj, Math.max(1, Number(dmg) || 10), !!isShot); return window.__asylMob.snapshot(); },
  calm: (n) => { mobCalmWeb(Math.max(0, Number(n) || 0), Math.max(0, Number(n) || 0) / 2, 'HOOK'); return window.__asylMob.snapshot(); },
  apologize: () => { mobApologizeWeb(); return window.__asylMob.snapshot(); },
  tick: (dt) => { mobUpdateWeb(Math.max(0, Number(dt) || 0)); return window.__asylMob.snapshot(); },
  reset: () => { const m = mobEnsureState(); m.mood = 0; m.chain = 0; m.hotT = 999; m.members.length = 0; m.lastKind = -1; for (const k of Object.keys(m.grudge)) delete m.grudge[k]; for (const k of Object.keys(m.atkCd)) delete m.atkCd[k]; mobSyncState(m); mobPendBanner = null; updateMobPanel(); console.log('[mob] reset'); return window.__asylMob.snapshot(); }
};
console.log('[mob] hook ready window.__asylMob');

toast('Willkommen im Asylheim. Gleich kommt ein Bewohner am Eingang an.', 'gold');
if (!webglAvailable) {
  toast('Hinweis: 3D-Grafik fehlt in diesem Browser (WebGL). Steuerung und Spiel laufen trotzdem.', 'bad');
}
{ // Hauptmenü (Red Hat Display/Text): Startbildschirm vor dem Spiel.
  const overlay = $('mainMenu');
  const STARTED_KEY = 'asylheim-started-v1';
  const pageIds = ['menuMain', 'menuOptions', 'menuHelp', 'menuEnd'];
  const showPage = (id) => {
    for (const p of pageIds) { const el = $(p); if (el) el.hidden = (p !== id); }
  };
  const hasSave = () => { try { return !!localStorage.getItem(STARTED_KEY); } catch { return false; } };
  const markStarted = () => { try { localStorage.setItem(STARTED_KEY, '1'); } catch {} };
  const syncMenuUi = () => {
    const cont = $('menuContinue');
    if (cont) {
      cont.disabled = !hasSave();
      cont.textContent = hasSave() ? 'Weiter' : 'Weiter (kein Spielstand)';
    }
    const m = $('optMusic');
    const mv = $('optMusicVal');
    if (m) { m.value = String(optMusicVol); if (mv) mv.textContent = optMusicVol + '%'; }
    const s = $('optSfx');
    const sv = $('optSfxVal');
    if (s) { s.value = String(optSfxVol); if (sv) sv.textContent = optSfxVol + '%'; }
    const v = $('optVoice');
    const vv = $('optVoiceVal');
    if (v) { v.checked = optVoiceOn; if (vv) vv.textContent = optVoiceOn ? 'An' : 'Aus'; }
    const c = $('optCamera');
    const cv = $('optCameraVal');
    if (c) { c.checked = optThirdPerson; if (cv) cv.textContent = optThirdPerson ? '3. Person' : '1. Person'; }
  };
  const closeMenu = () => {
    menuOpen = false;
    markStarted();
    if (overlay) overlay.hidden = true;
    ensureAudio();
    startAmbientMusic();
    refreshAmbientGain();
    playTone('ok');
  };
  const newGame = () => {
    try { localStorage.removeItem(SAVE_KEY); } catch {}
    try { localStorage.removeItem(STARTED_KEY); } catch {}
    try { sessionStorage.setItem('asylheim-autostart', '1'); } catch {}
    window.location.reload();
  };
  if (overlay) {
    document.querySelectorAll('[data-menu]').forEach((btn) => {
      btn.addEventListener('click', () => {
        ensureAudio();
        startAmbientMusic();
        refreshAmbientGain();
        const a = btn.getAttribute('data-menu');
        if (a === 'new') newGame();
        else if (a === 'continue') closeMenu();
        else if (a === 'options') { showPage('menuOptions'); syncMenuUi(); }
        else if (a === 'delete') { if (window.confirm('Spielstand wirklich löschen?')) newGame(); }
        else if (a === 'help') showPage('menuHelp');
        else if (a === 'end') showPage('menuEnd');
      });
    });
    const bindBack = (id) => {
      const b = $(id);
      if (b) b.addEventListener('click', () => { showPage('menuMain'); syncMenuUi(); });
    };
    bindBack('menuOptBack');
    bindBack('menuHelpBack');
    bindBack('menuEndBack');
    const om = $('optMusic');
    if (om) om.addEventListener('input', () => {
      optMusicVol = Number(om.value);
      saveMenuOpts();
      syncMenuUi();
      refreshAmbientGain();
      refreshRadioGain();
    });
    const os = $('optSfx');
    if (os) os.addEventListener('input', () => {
      optSfxVol = Number(os.value);
      saveMenuOpts();
      syncMenuUi();
    });
    const ov = $('optVoice');
    if (ov) ov.addEventListener('change', () => {
      optVoiceOn = !!ov.checked;
      saveMenuOpts();
      syncMenuUi();
      if (optVoiceOn) speakText('Stimmen an. Willkommen im Asylheim.');
    });
    const oc = $('optCamera');
    if (oc) oc.addEventListener('change', () => {
      optThirdPerson = !!oc.checked;
      saveMenuOpts();
      syncMenuUi();
    });
    let autostart = false;
    try {
      autostart = sessionStorage.getItem('asylheim-autostart') === '1';
      sessionStorage.removeItem('asylheim-autostart');
    } catch { /* optional */ }
    if (autostart) {
      menuOpen = false;
      markStarted();
      overlay.hidden = true;
    } else {
      menuOpen = true;
      overlay.hidden = false;
      showPage('menuMain');
      syncMenuUi();
    }
  }
}
animate();

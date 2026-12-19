// stempel_state.mjs - STEMPEL-P0: Web-Laufzeitgeruest der Story-Linie.
// Nur Zustand, Defaults und Normalisierung. Keine Gameplay-Logik.
// Spiegel von play469_stempel.h (PS2), damit beide Fassungen dieselben
// Felder und Startwerte nutzen.
//
// So haengt P1 das in die Web-App (src/main.js) ein:
//   import { defaultStempelState, normalizeStempelState } from './stempel_state.mjs';
//   // defaultState():  stempel: defaultStempelState()
//   // loadState(raw):  stempel: normalizeStempelState(raw && raw.stempel)
//   // saveState():     stempel unveraendert mitspeichern (Teil des Spielstands)
// Alte Spielstaende ohne stempel-Feld bekommen die Defaults (Stufe 1,
// Chaos 10, Akte 0); vorhandene Felder bleiben erhalten und werden nur
// geklemmt. Kaputte Typen (null, Strings, NaN) fallen auf Defaults zurueck.

export const STEMPEL_STATE_VERSION = 1;
export const STEMPEL_SCHIMPFWORT_STUFE_STANDARD = 1; // "Asylheim"

export function defaultStempelState() {
  return {
    version: STEMPEL_STATE_VERSION,
    akt: 0,
    storyFlags: 0,
    chaos: 10,
    leichen: 0,
    beamtenpunkte: 0,
    schimpfwortstufe: STEMPEL_SCHIMPFWORT_STUFE_STANDARD,
    prestigeAnzahl: 0,
    endingMaske: 0,
    gesamtumsatz: 0,
    amtsbonus: 0,
    amtsfluch: 0,
    ngPlus: 0,
    hermannBegegnungen: 0,
    bossSiege: 0,
  };
}

function zahl(wert, fallback) {
  return (typeof wert === 'number' && Number.isFinite(wert))
    ? Math.trunc(wert)
    : fallback;
}

function klammer(wert, lo, hi, fallback) {
  const n = zahl(wert, fallback);
  return n < lo ? lo : (n > hi ? hi : n);
}

function nichtNegativ(wert, fallback) {
  const n = zahl(wert, fallback);
  return n < 0 ? 0 : n;
}

function maske(wert, fallback) {
  return zahl(wert, fallback) >>> 0;
}

export function normalizeStempelState(raw) {
  const s = defaultStempelState();
  if (!raw || typeof raw !== 'object' || Array.isArray(raw)) return s;
  s.version = STEMPEL_STATE_VERSION;
  s.akt = klammer(raw.akt, 0, 7, s.akt);
  s.storyFlags = maske(raw.storyFlags, s.storyFlags);
  s.chaos = klammer(raw.chaos, 0, 100, s.chaos);
  s.leichen = nichtNegativ(raw.leichen, s.leichen);
  s.beamtenpunkte = nichtNegativ(raw.beamtenpunkte, s.beamtenpunkte);
  s.schimpfwortstufe = klammer(raw.schimpfwortstufe, 0, 2, s.schimpfwortstufe);
  s.prestigeAnzahl = nichtNegativ(raw.prestigeAnzahl, s.prestigeAnzahl);
  s.endingMaske = maske(raw.endingMaske, s.endingMaske);
  s.gesamtumsatz = nichtNegativ(raw.gesamtumsatz, s.gesamtumsatz);
  s.amtsbonus = nichtNegativ(raw.amtsbonus, s.amtsbonus);
  s.amtsfluch = nichtNegativ(raw.amtsfluch, s.amtsfluch);
  s.ngPlus = klammer(raw.ngPlus, 0, 1, s.ngPlus);
  s.hermannBegegnungen = klammer(raw.hermannBegegnungen, 0, 7, s.hermannBegegnungen);
  s.bossSiege = nichtNegativ(raw.bossSiege, s.bossSiege);
  return s;
}

// stempel_state_test.mjs - kleiner Node-Test fuer stempel_state.mjs.
// Aufruf: node stempel/web/stempel_state_test.mjs
import assert from 'node:assert/strict';
import {
  defaultStempelState,
  normalizeStempelState,
  STEMPEL_SCHIMPFWORT_STUFE_STANDARD,
} from './stempel_state.mjs';

let n = 0;
function pruefe(name, fn) {
  fn();
  n += 1;
  console.log('ok - ' + name);
}

const dflt = defaultStempelState();

pruefe('Defaults: Version, Akte 0, Chaos 10, Stufe Standard 1', () => {
  assert.equal(STEMPEL_SCHIMPFWORT_STUFE_STANDARD, 1);
  assert.equal(dflt.version, 1);
  assert.equal(dflt.akt, 0);
  assert.equal(dflt.chaos, 10);
  assert.equal(dflt.schimpfwortstufe, 1);
  assert.equal(dflt.leichen, 0);
  assert.equal(dflt.beamtenpunkte, 0);
  assert.equal(dflt.storyFlags, 0);
  assert.equal(dflt.endingMaske, 0);
  assert.equal(dflt.ngPlus, 0);
});

pruefe('Defaults sind frische Objekte (kein geteiltes Objekt)', () => {
  const a = defaultStempelState();
  a.chaos = 99;
  assert.equal(defaultStempelState().chaos, 10);
});

pruefe('Alter Spielstand ohne Felder -> Defaults', () => {
  assert.deepEqual(normalizeStempelState({}), dflt);
  assert.deepEqual(normalizeStempelState({ geld: 500, ruf: 44 }), dflt);
});

pruefe('null/undefined/kaputte Typen -> Defaults, kein Wurf', () => {
  for (const kaputt of [null, undefined, 42, 'stempel', true, [], NaN]) {
    assert.deepEqual(normalizeStempelState(kaputt), dflt);
  }
});

pruefe('Teilfelder bleiben erhalten, Rest kommt aus Defaults', () => {
  const s = normalizeStempelState({ version: 1, akt: 3, leichen: 7, gesamtumsatz: 12345 });
  assert.equal(s.akt, 3);
  assert.equal(s.leichen, 7);
  assert.equal(s.gesamtumsatz, 12345);
  assert.equal(s.chaos, 10);
  assert.equal(s.schimpfwortstufe, 1);
});

pruefe('Gueltige Felder werden unveraendert uebernommen', () => {
  const voll = {
    version: 1, akt: 6, storyFlags: 305419896, chaos: 87, leichen: 12,
    beamtenpunkte: 42, schimpfwortstufe: 2, prestigeAnzahl: 2,
    endingMaske: 19, gesamtumsatz: 2500000, amtsbonus: 3, amtsfluch: 1,
    ngPlus: 1, hermannBegegnungen: 7, bossSiege: 5,
  };
  assert.deepEqual(normalizeStempelState(voll), voll);
});

pruefe('Klemmung: Chaos, Stufe, Akte, Hermann, ngPlus', () => {
  const s = normalizeStempelState({
    chaos: 250, schimpfwortstufe: 9, akt: -3, hermannBegegnungen: 99, ngPlus: 7,
    leichen: -4, beamtenpunkte: -1, gesamtumsatz: -100,
  });
  assert.equal(s.chaos, 100);
  assert.equal(s.schimpfwortstufe, 2);
  assert.equal(s.akt, 0);
  assert.equal(s.hermannBegegnungen, 7);
  assert.equal(s.ngPlus, 1);
  assert.equal(s.leichen, 0);
  assert.equal(s.beamtenpunkte, 0);
  assert.equal(s.gesamtumsatz, 0);
  const t = normalizeStempelState({ chaos: -5, schimpfwortstufe: -1 });
  assert.equal(t.chaos, 0);
  assert.equal(t.schimpfwortstufe, 0);
});

pruefe('Kaputte Feldtypen fallen je Feld auf Defaults zurueck', () => {
  const s = normalizeStempelState({
    chaos: 'hoch', akt: null, leichen: {}, schimpfwortstufe: NaN, storyFlags: [1],
  });
  assert.equal(s.chaos, 10);
  assert.equal(s.akt, 0);
  assert.equal(s.leichen, 0);
  assert.equal(s.schimpfwortstufe, 1);
  assert.equal(s.storyFlags, 0);
});

pruefe('Masken sind 32-Bit (>>> 0)', () => {
  const s = normalizeStempelState({ storyFlags: -1, endingMaske: 4294967295 });
  assert.equal(s.storyFlags, 4294967295);
  assert.equal(s.endingMaske, 4294967295);
});

console.log('ALLE %d TESTS GRUEN', n);

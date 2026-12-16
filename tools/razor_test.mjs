// Razor-Logiktests (Chunk 2, Teil 2A): extrahiert den RAZOR-LOGIK-Block
// aus src/main.js, stubbt S + console und prueft Schnittzahlen,
// 8-HP-Deckel, Blutungs-Deckel 3, Cooldown, Tremor-Raster und -Abbau,
// Narben, Zeugenwurf-Gitter, Eskalations-Schwellen und Save-Klemmung
// (gleiche Erwartungswerte wie ps2/gta_razor.h).
// Ausfuehren: node tools/razor_test.mjs
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';

const here = dirname(fileURLToPath(import.meta.url));
const src = readFileSync(join(here, '..', 'src', 'main.js'), 'utf8');
const begin = src.indexOf('// === RAZOR-LOGIK BEGIN');
const end = src.indexOf('// === RAZOR-LOGIK END');
if (begin < 0 || end < 0 || end <= begin) { console.error('RAZOR-LOGIK block not found'); process.exit(2); }
const block = src.slice(begin, end);

const ctx = {
  S: {
    razorCuts: 0, razorSession: 0, razorBleedT: 0, razorBleedStacks: 0,
    razorTremor: 0, razorScar: 0, razorBlood: 0,
  },
  console,
};
let pass = 0, fail = 0;
const check = (name, cond) => { if (cond) pass++; else { fail++; console.log('FAIL', name); } };
const near = (a, b) => Math.abs(a - b) < 1e-9;

new Function('S', 'console',
  block + `
    ;globalThis.__razor = {
      razorCut, razorTick, razorStopBleed, razorWash, razorTryWitness,
      razorClampState, razorSessionNow, razorMeleeFactor, razorRouletteDelta,
      razorChannelFactor, razorAimFactor, razorJitterFactor, razorLive,
    };`)(ctx.S, ctx.console);

const R = globalThis.__razor;
const S = ctx.S;
function reset(seed = 12345) {
  S.razorCuts = 0; S.razorSession = 0; S.razorBleedT = 0; S.razorBleedStacks = 0;
  S.razorTremor = 0; S.razorScar = 0; S.razorBlood = 0;
  const L = R.razorLive;
  L.rng = seed; L.now = 0; L.cdT = 0; L.cutN = 0; L.cutHead = 0;
  L.tremorNoted = 0; L.doctorNoted = 0;
  for (let i = 0; i < 24; i++) { L.cutAt[i] = -1e9; L.cutScarred[i] = 0; }
}

reset(1);
let fl = R.razorCut(100);
check('cut dmg 6', fl.dmg === 6);
check('cuts 1 stacks 1 bleedT 8', S.razorCuts === 1 && S.razorBleedStacks === 1 && S.razorBleedT === 8);
check('tremor 0.25 session 1', S.razorTremor === 0.25 && fl.session === 1);
fl = R.razorCut(94);
check('cd blocks', fl.cdBlocked === 1 && S.razorCuts === 1);
R.razorTick(1.2);
fl = R.razorCut(94);
check('stacks 2 tremor 0.5', fl.dmg === 6 && S.razorBleedStacks === 2 && S.razorTremor === 0.5);
R.razorTick(1.2);
fl = R.razorCut(88);
check('stacks 3 tremorWarn', S.razorBleedStacks === 3 && fl.tremorWarn === 1 && S.razorTremor === 0.75);
R.razorTick(1.2);
fl = R.razorCut(82);
check('stacks cap 3 cuts 4', S.razorBleedStacks === 3 && S.razorCuts === 4);
check('tremor 1 no warn again', S.razorTremor === 1 && fl.tremorWarn === 0);
R.razorTick(4);
check('bleed left 4', S.razorBleedT === 4);
fl = R.razorTick(0.1);
check('bleed dps 3 stacks', near(fl.bleedDps, 4.5));
R.razorTick(3.9);
check('bleed out', S.razorBleedT === 0 && S.razorBleedStacks === 0);

reset(2);
check('floor hp10 dmg 2', R.razorCut(10).dmg === 2);
R.razorTick(1.2);
check('floor hp8 dmg 0 counts', R.razorCut(8).dmg === 0 && S.razorCuts === 2);

reset(3);
R.razorCut(100);
R.razorTick(0.5);
fl = R.razorTick(0);
check('session 1 scar 0', fl.session === 1 && S.razorScar === 0 && S.razorTremor === 0.25);
R.razorTick(119.5);
check('still in window at 120', S.razorSession === 1 && S.razorScar === 0);
R.razorTick(1.0);
check('expired scar 1 decay', S.razorSession === 0 && S.razorScar === 1 && S.razorTremor > 0 && S.razorTremor < 0.25);
R.razorTick(100);
check('tremor fully decayed', S.razorTremor === 0);

reset(4);
S.razorTremor = 1;
R.razorTick(50);
check('decay 0.01/s', near(S.razorTremor, 0.5));

reset(5);
R.razorCut(100);
R.razorStopBleed();
check('verband stoppt Blutung', S.razorBleedStacks === 0 && S.razorBleedT === 0);
check('wash clean 0', R.razorWash() === 0);
S.razorBlood = 1;
check('wash dirty 1', R.razorWash() === 1 && S.razorBlood === 0);

reset(777);
{
  let cnt = 0;
  for (let i = 0; i < 200; i++) if (R.razorTryWitness()) cnt++;
  check('witness grid 61/200', cnt === 61 && S.razorBlood === 1);
}

reset(6);
for (let i = 0; i < 8; i++) {
  fl = R.razorCut(100);
  if (i < 7) R.razorTick(1.2);
}
check('cuts 8 doctor once', S.razorCuts === 8 && fl.doctorNote === 1);
check('melee 1.10 roulette -10', R.razorMeleeFactor() === 1.10 && R.razorRouletteDelta() === -10);

reset(6);
R.razorCut(100); R.razorTick(1.2);
R.razorCut(100);
check('cuts2 no bonus', R.razorMeleeFactor() === 1 && R.razorRouletteDelta() === 0);
R.razorTick(1.2);
R.razorCut(100);
check('cuts3 melee bonus', S.razorCuts === 3 && R.razorMeleeFactor() === 1.10);

reset(7);
check('factors tremor0', R.razorChannelFactor() === 1 && R.razorAimFactor() === 1 && R.razorJitterFactor() === 1);
S.razorTremor = 0.5;
check('factors tremor0.5', near(R.razorChannelFactor(), 0.925) && near(R.razorAimFactor(), 0.875) && near(R.razorJitterFactor(), 1.3));
S.razorTremor = 1;
check('factors tremor1', near(R.razorChannelFactor(), 0.85) && near(R.razorAimFactor(), 0.75) && near(R.razorJitterFactor(), 1.6));

reset(8);
S.razorCuts = -5; S.razorScar = -1; S.razorTremor = 2; S.razorBleedT = 99;
S.razorBleedStacks = 9; S.razorBlood = 7;
R.razorClampState();
check('clamp cuts/scar/tremor', S.razorCuts === 0 && S.razorScar === 0 && S.razorTremor === 1);
check('clamp bleed/blood', S.razorBleedT === 8 && S.razorBleedStacks === 3 && S.razorBlood === 0);

console.log(`razor_web_checks pass=${pass} fail=${fail}`);
process.exit(fail ? 1 : 0);

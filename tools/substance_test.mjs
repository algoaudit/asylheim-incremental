// Node-Test fuer den SUBSTANCE-LOGIK-Block in src/main.js (Chunk 1).
// Erwartungswerte identisch zur PS2-Header-Pruefung (gta_substance.h).
import { readFileSync } from 'node:fs';
import vm from 'node:vm';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';

const here = dirname(fileURLToPath(import.meta.url));
const src = readFileSync(join(here, '..', 'src', 'main.js'), 'utf8');
const begin = src.indexOf('// === SUBSTANCE-LOGIK BEGIN');
const end = src.indexOf('// === SUBSTANCE-LOGIK END ===');
if (begin < 0 || end < 0 || end <= begin) { console.error('SUBSTANCE block markers missing'); process.exit(1); }
const block = src.slice(begin, end);
const S = {
  alkPeg: 0, alkToday: 0, zigToday: 0, zigStock: 0, smokeT: 0, smokeChain: 0, hangoverT: 0,
  stressStatus: 0, entzugTimer: 0
};
const ctx = vm.createContext({
  S,
  console,
  withdrawalActive: () => (S.stressStatus === 1 || S.stressStatus === 2) && (S.entzugTimer || 0) <= 0
});
vm.runInContext(block + '\n;globalThis.__api={subStageForPeg,subDrink,subSmoke,subAddStock,subApplyVomit,subBlackoutWake,subEigenbrandPct,subTick,subRollPct,subClampState,subNewDay,subChannelFactor,subMeleeFactor,subWhiffChance,subAimConeFactor,subSwayFactor,subResetLive,subLiveRef:()=>subLive};', ctx);
const A = ctx.__api;
let pass = 0, fail = 0;
const ck = (name, cond) => { if (cond) pass++; else { fail++; console.log('FAIL', name); } };
function reset(seed) {
  S.alkPeg = 0; S.alkToday = 0; S.zigToday = 0; S.zigStock = 0; S.smokeT = 0; S.smokeChain = 0; S.hangoverT = 0;
  A.subResetLive(seed);
}
reset(1);
ck('bier18', A.subDrink(1) === 0 && S.alkPeg === 18);
ck('wodka63', A.subDrink(2) === 0 && S.alkPeg === 63);
ck('cap100', A.subDrink(2) === 0 && S.alkPeg === 100);
A.subTick(4);
ck('decay90', S.alkPeg === 90);
const flHang = A.subTick(36);
ck('hangover', S.alkPeg === 0 && flHang.hangoverStarted === 1 && S.hangoverT === 120);
reset(1);
A.subDrink(1);
const flNo = A.subTick(8);
ck('no-hangover-stage1', S.alkPeg === 0 && flNo.hangoverStarted === 0 && S.hangoverT === 0);
ck('bounds', A.subStageForPeg(0) === 0 && A.subStageForPeg(1) === 1 && A.subStageForPeg(30) === 1
  && A.subStageForPeg(31) === 2 && A.subStageForPeg(65) === 2 && A.subStageForPeg(66) === 3
  && A.subStageForPeg(89) === 3 && A.subStageForPeg(90) === 4 && A.subStageForPeg(100) === 4);
ck('factors', A.subSwayFactor(0) === 0 && A.subSwayFactor(1) === 0.3 && A.subSwayFactor(2) === 0.8
  && A.subSwayFactor(3) === 1.4 && A.subAimConeFactor(1) === 1 && A.subAimConeFactor(2) === 0.8
  && A.subWhiffChance(2) === 0 && A.subWhiffChance(3) === 0.2);
reset(7);
S.alkPeg = 100;
let fl = null;
for (let i = 0; i < 4; i++) fl = A.subTick(1);
ck('blackout-not-yet', fl.blackoutReady === 0 && A.subLiveRef().blackoutAcc === 4);
fl = A.subTick(2);
ck('blackout-reset', fl.blackoutReady === 0 && A.subLiveRef().blackoutAcc === 0);
S.alkPeg = 100;
for (let i = 0; i < 4; i++) fl = A.subTick(1);
A.subDrink(2);
fl = A.subTick(1);
ck('blackout', fl.blackoutReady === 1);
fl = A.subTick(1);
ck('blackout-once', fl.blackoutReady === 0);
A.subBlackoutWake();
ck('wake', S.alkPeg === 0 && S.hangoverT === 120 && S.smokeT === 0);
reset(12345);
let cnt = 0;
for (let i = 0; i < 100; i++) if (A.subRollPct() < 30) cnt++;
ck('rng30', cnt === 30);
reset(777);
cnt = 0;
for (let i = 0; i < 200; i++) if (A.subRollPct() < 25) cnt++;
ck('rng25', cnt === 61);
reset(777);
ck('eigen-0', A.subEigenbrandPct() === 0);
S.smokeT = 5; S.alkPeg = 10;
ck('eigen-25', A.subEigenbrandPct() === 25);
S.alkPeg = 40;
ck('eigen-50', A.subEigenbrandPct() === 50);
S.alkPeg = 0;
ck('eigen-sober', A.subEigenbrandPct() === 25);
reset(3);
ck('stock20', A.subAddStock(20) === 20 && S.zigStock === 20);
ck('stock40', A.subAddStock(20) === 20 && S.zigStock === 40);
ck('stock-cap', A.subAddStock(20) === 0 && S.zigStock === 40);
ck('smoke', A.subSmoke() === 0 && S.zigStock === 39 && S.smokeT === 20 && S.smokeChain === 1 && S.zigToday === 1);
A.subSmoke(); A.subSmoke();
ck('chain4', A.subSmoke() === 0 && S.smokeChain === 4);
fl = A.subTick(25);
ck('cough', fl.coughReady === 1);
A.subTick(96);
ck('chain0', S.smokeChain === 0);
reset(5);
S.zigStock = 40;
for (let i = 0; i < 8; i++) A.subSmoke();
ck('fatigue', S.smokeChain === 8 && A.subLiveRef().fatigueT === 120);
ck('melee-smoke', A.subMeleeFactor() === 1.10);
S.alkPeg = 50;
ck('melee-max', A.subMeleeFactor() === 1.15);
S.smokeT = 0;
ck('melee-alc', A.subMeleeFactor() === 1.15);
reset(9);
S.alkPeg = 150; S.zigStock = 99; S.smokeT = -3; S.hangoverT = 999; S.smokeChain = -2; S.alkToday = -1;
A.subClampState();
ck('clamp', S.alkPeg === 100 && S.zigStock === 40 && S.smokeT === 0 && S.hangoverT === 120 && S.smokeChain === 0 && S.alkToday === 0);
reset(11);
let ok9 = true;
for (let i = 0; i < 9; i++) if (A.subDrink(1) !== 0) ok9 = false;
ck('alk9', ok9);
ck('alk10', A.subDrink(1) === 1 && S.alkToday === 10);
A.subNewDay();
ck('newday', S.alkToday === 0 && S.zigToday === 0);
reset(13);
S.zigStock = 40;
let okz = true;
for (let i = 0; i < 9; i++) if (A.subSmoke() !== 0) okz = false;
ck('zig9', okz);
ck('zig10', A.subSmoke() === 1 && S.zigToday === 10);
reset(17);
S.alkPeg = 80;
A.subApplyVomit();
ck('vomit', S.alkPeg === 72 && A.subLiveRef().nauseaT === 10);
const cf = A.subChannelFactor();
ck('chanfactor', cf > 0.55 && cf < 0.57);
reset(19);
ck('smoke-empty', A.subSmoke() === -1);
console.log(`substance_web_checks pass=${pass} fail=${fail}`);
process.exit(fail ? 1 : 0);

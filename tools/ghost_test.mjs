// Ghost-Logiktests (Chunk 3, Teil 2A A5): extrahiert den GHOST-LOGIK-Block
// aus src/main.js und prueft Spawn-Raster (jeder 3. Session-Schnitt),
// Cooldown 45 s, Max 2, Zielwahl-Ausschluesse (Weste/Demenz/Bout/
// verfolgt), 30 s/5 Treffer-Lebensdauer, 8-s-Inspektion, 1-HP-Deckel
// (Geist allein toetet nie) und Reset/Transienz - gleiche
// Erwartungswerte wie ps2/gta_shaman_ghost.h (ghost_checks).
// Ausfuehren: node tools/ghost_test.mjs
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';

const here = dirname(fileURLToPath(import.meta.url));
const src = readFileSync(join(here, '..', 'src', 'main.js'), 'utf8');
const begin = src.indexOf('// === GHOST-LOGIK BEGIN');
const end = src.indexOf('// === GHOST-LOGIK END');
if (begin < 0 || end < 0 || end <= begin) { console.error('GHOST-LOGIK block not found'); process.exit(2); }
const block = src.slice(begin, end);

let pass = 0, fail = 0;
const check = (name, cond) => { if (cond) pass++; else { fail++; console.log('FAIL', name); } };

new Function('console',
  block + `
    ;globalThis.__ghost = {
      ghostResetGhosts, ghostTrySpawn, ghostTick, ghostPickTarget, ghostScore,
      ghostClipDamage, ghostRegisterHit, ghostClaimedBy, ghostActiveCount,
      ghostRollPct, ghostLive,
      GHOST_CD_SEK, GHOST_LIFE_SEK, GHOST_MAX_HITS, GHOST_HIT_DMG,
      GHOST_MODE_ATTACK, GHOST_MODE_CIRCLE, GHOST_MODE_SWING, GHOST_MODE_WAIT, GHOST_MODE_INSPECT,
    };`)(console);

const G = globalThis.__ghost;
const L = G.ghostLive;
const ATTACK = G.GHOST_MODE_ATTACK, CIRCLE = G.GHOST_MODE_CIRCLE, SWING = G.GHOST_MODE_SWING;
const WAIT = G.GHOST_MODE_WAIT, INSPECT = G.GHOST_MODE_INSPECT;

G.ghostResetGhosts(11);
check('spawn gating 0/1/2', G.ghostTrySpawn(0) === -1 && G.ghostTrySpawn(1) === -1 && G.ghostTrySpawn(2) === -1);
check('spawn slot0 at 3', G.ghostTrySpawn(3) === 0 && G.ghostActiveCount() === 1);
L.units[0].mode = ATTACK; L.units[0].target = 9;
check('cd 45 set', L.cdT === G.GHOST_CD_SEK);
check('cd blocks 6', G.ghostTrySpawn(6) === -1);
let ex = G.ghostTick(44.9);
check('life 30 expired in cd window', G.ghostActiveCount() === 0 && ex.includes(0));
check('cd rest blocks', G.ghostTrySpawn(3) === -1);
G.ghostTick(0.2);
check('spawn again after cd', G.ghostTrySpawn(6) === 0);
L.units[0].mode = ATTACK; L.units[0].target = 9;
L.cdT = 0;
check('second slot', G.ghostTrySpawn(9) === 1 && G.ghostActiveCount() === 2);
L.cdT = 0;
check('max2 cap', G.ghostTrySpawn(12) === -1 && G.ghostActiveCount() === 2);
ex = G.ghostTick(31);
check('30s life both gone', G.ghostActiveCount() === 0 && ex.includes(0) && ex.includes(1));

const u = { active: 1, target: 4, mode: ATTACK, age: 0, hitCd: 0, hits: 0, inspectT: 0, complained: 0 };
for (let i = 0; i < 5; i++) G.ghostRegisterHit(u);
check('5 hits counted cd set', u.hits === 5 && u.hitCd === 1.1);
L.units[0] = u;
ex = G.ghostTick(0.01);
check('hit limit expires', !L.units[0].active && ex.includes(0));

G.ghostResetGhosts(12);
check('inspect spawn', G.ghostTrySpawn(3) === 0);
ex = G.ghostTick(7.9);
check('inspect still there 7.9', L.units[0].active === 1 && ex.length === 0);
ex = G.ghostTick(0.2);
check('inspect gone at 8', L.units[0].active === 0 && ex.includes(0));

G.ghostResetGhosts(12);
check('reset spawn', G.ghostTrySpawn(3) === 0);
G.ghostResetGhosts(13);
check('reset clears (load: no ghost)', G.ghostActiveCount() === 0 && L.cdT === 0);
check('reset unclaimed', G.ghostClaimedBy(3, 0) === 0);

function cand(idx, dist, grudge, extra) {
  return Object.assign({ idx, dist, grudge, eligible: 1, isWeste: 0, isDemenz: 0, isBout: 0, claimed: 0 }, extra || {});
}
let pk = G.ghostPickTarget([cand(0, 10, 20), cand(1, 3, 0)]);
check('grudge beats distance', pk.mode === ATTACK && pk.idx === 0);
pk = G.ghostPickTarget([cand(0, 10, 5), cand(1, 3, 5)]);
check('nearer wins tie', pk.mode === ATTACK && pk.idx === 1);
pk = G.ghostPickTarget([cand(2, 2, 0, { isWeste: 1 })]);
check('weste circles', pk.mode === CIRCLE && pk.idx === 2);
pk = G.ghostPickTarget([cand(2, 2, 0, { isWeste: 1 }), cand(3, 12, 0)]);
check('weste excluded attack other', pk.mode === ATTACK && pk.idx === 3);
pk = G.ghostPickTarget([cand(1, 4, 0, { isDemenz: 1 })]);
check('demenz swingby', pk.mode === SWING && pk.idx === 1);
pk = G.ghostPickTarget([cand(5, 4, 0, { isBout: 1 })]);
check('bout waits', pk.mode === WAIT && pk.idx === 5);
pk = G.ghostPickTarget([cand(0, 2, 0, { isDemenz: 1 }), cand(1, 20, 0, { isWeste: 1 })]);
check('exclusion order weste first', pk.mode === CIRCLE && pk.idx === 1);
pk = G.ghostPickTarget([cand(7, 3, 0, { claimed: 1 })]);
check('claimed inspect', pk.mode === INSPECT && pk.idx === -1);
pk = G.ghostPickTarget([cand(0, 26, 0)]);
check('out of range inspect', pk.mode === INSPECT && pk.idx === -1);
pk = G.ghostPickTarget([cand(0, 5, 0, { eligible: 0 })]);
check('ineligible inspect', pk.mode === INSPECT && pk.idx === -1);
check('empty inspect', G.ghostPickTarget([]).mode === INSPECT && G.ghostPickTarget(null).mode === INSPECT);

let clip = G.ghostClipDamage(100, G.GHOST_HIT_DMG);
check('clip full 9', clip.applied === 9 && clip.ko === 0);
clip = G.ghostClipDamage(10, 9);
check('clip ko at 10', clip.applied === 9 && clip.ko === 1);
clip = G.ghostClipDamage(5, 9);
check('clip floor 1', clip.applied === 4 && clip.ko === 1);
clip = G.ghostClipDamage(1, 9);
check('clip already 1', clip.applied === 0 && clip.ko === 1);
clip = G.ghostClipDamage(50, 0);
check('clip zero dmg', clip.applied === 0 && clip.ko === 0);

G.ghostResetGhosts(21);
G.ghostTrySpawn(3);
L.units[0].mode = ATTACK; L.units[0].target = 9;
check('claim across slots', G.ghostClaimedBy(9, 1) === 1 && G.ghostClaimedBy(9, 0) === 0 && G.ghostClaimedBy(8, 1) === 0);

console.log(`ghost_web_checks pass=${pass} fail=${fail}`);
process.exit(fail ? 1 : 0);

import { test } from 'node:test';
import assert from 'node:assert/strict';
import * as hw from '../src/hesepe_world.js';
function surfaceOracle(hw, m) {
  const W = hw.HESEPE_WORLD;
  let s = 0;
  if (m.road === 'B68' || m.road === 'B218') s = 0.09;
  else if (m.road === 'hauptstrasse' || m.road === 'lab') s = 0.085;
  else if (m.road === 'rehhagen' || m.road === 'kirche') s = 0.08;
  else assert.fail('unbekannte Markierungsstrasse ' + m.road);
  if (Math.abs(m.z - 32) <= 4 && Math.abs(m.x - W.b68X) <= 7.5) s = Math.max(s, 0.09);
  if (m.road === 'B68') {
    if (Math.abs(m.z - W.b218Z) <= W.bridgeDeckHalfZ + 2) s = Math.max(s, W.bridgeH - 0.005);
    const th = Math.atan2(W.bridgeH, 16);
    const halfLen = (Math.hypot(16, W.bridgeH) + 2) / 2;
    for (const sgn of [-1, 1]) {
      const cz = W.b218Z + sgn * (W.bridgeDeckHalfZ + 8);
      const topY = W.bridgeH / 2 + 0.175 * Math.cos(th);
      const topZ = cz + sgn * 0.175 * Math.sin(th);
      const halfZ = halfLen * Math.cos(th);
      if (m.z >= topZ - halfZ && m.z <= topZ + halfZ) {
        s = Math.max(s, topY - sgn * Math.tan(th) * (m.z - topZ));
      }
    }
  }
  return s;
}

test('Alle Mittelpunkte 8 mm ueber der echten Oberflaeche, keine unter der Flaeche', async () => {
  const marks = hw.createRoadMarkings();
  assert.equal(marks.length, 407);
  for (const m of marks) {
    const surf = surfaceOracle(hw, m);
    const gap = (m.y - m.sy / 2) - surf;
    assert.ok(Math.abs(gap - 0.008) < 1e-9, `${m.road} (${m.x},${m.z}) gap=${gap}`);
    assert.ok(m.y + m.sy / 2 > surf, `${m.road} (${m.x},${m.z}) Oberflaeche schneidet Strich`);
  }
});

test('Knoten B68/B218: B218 unter der Bruecke auf 0,09, B68 auf Deck/Rampe', async () => {
  const marks = hw.createRoadMarkings();
  const b218Near = marks.filter((m) => m.road === 'B218' && Math.abs(m.x - 180) <= 9);
  assert.deepEqual(b218Near.map((m) => m.x), [174, 183]);
  for (const m of b218Near) {
    assert.ok(Math.abs(m.y - (0.09 + 0.008 + 0.015)) < 1e-9, `B218 (${m.x},140) y=${m.y}`);
    assert.ok(m.y < 1, 'B218 darf nicht auf Brueckenhoehe liegen');
  }
  const deck = marks.filter((m) => m.road === 'B68' && Math.abs(m.z - 140) <= 20);
  assert.ok(deck.length >= 4);
  for (const m of deck) assert.ok(Math.abs(m.y - (2.395 + 0.023)) < 1e-9, `B68 Deck z=${m.z} y=${m.y}`);
  const rampS = marks.find((m) => m.road === 'B68' && m.z === 165);
  const rampN = marks.find((m) => m.road === 'B68' && m.z === 111);
  assert.ok(Math.abs(rampS.y - (surfaceOracle(hw, rampS) + 0.023)) < 1e-9);
  assert.ok(Math.abs(rampN.y - (surfaceOracle(hw, rampN) + 0.023)) < 1e-9);
  assert.ok(Math.abs(surfaceOracle(hw, rampS) - 1.52696) < 1e-4, `Rampenflaeche sued ${surfaceOracle(hw, rampS)}`);
  assert.ok(Math.abs(surfaceOracle(hw, rampN) - 0.92696) < 1e-4, `Rampenflaeche nord ${surfaceOracle(hw, rampN)}`);
});

test('Knoten B68 x Hauptstrasse und Zebrastreifen auf eigenen Oberflaechen', async () => {
  const marks = hw.createRoadMarkings();
  const knot = marks.find((m) => m.road === 'hauptstrasse' && m.x === 180 && m.z === 32);
  assert.ok(Math.abs(knot.y - (0.09 + 0.023)) < 1e-9, `Haupt x B68 y=${knot.y}`);
  for (const m of marks.filter((x) => x.road === 'lab')) {
    assert.ok(Math.abs(m.y - (0.085 + 0.023)) < 1e-9, `lab (${m.x},${m.z}) y=${m.y}`);
  }
  for (const m of marks.filter((x) => x.road === 'kirche')) {
    assert.ok(Math.abs(m.y - (0.08 + 0.023)) < 1e-9, `kirche (${m.x},${m.z}) y=${m.y}`);
  }
  for (const m of marks.filter((x) => x.road === 'rehhagen')) {
    assert.ok(Math.abs(m.y - (0.08 + 0.023)) < 1e-9, `rehhagen (${m.x},${m.z}) y=${m.y}`);
  }
});

test('Keine Markierung schneidet eine andere (3D, inkl. Brueckenknoten)', async () => {
  const marks = hw.createRoadMarkings();
  const boxes = marks.map((m) => {
    const rot = Math.abs(Math.sin(m.ry)) > 0.5;
    const ex = (rot ? m.sz : m.sx) / 2, ez = (rot ? m.sx : m.sz) / 2;
    return { x0: m.x - ex, x1: m.x + ex, z0: m.z - ez, z1: m.z + ez, y0: m.y - m.sy / 2, y1: m.y + m.sy / 2 };
  });
  for (let i = 0; i < boxes.length; i++) {
    for (let j = i + 1; j < boxes.length; j++) {
      const a = boxes[i], b = boxes[j];
      const hit = a.x0 < b.x1 && b.x0 < a.x1 && a.z0 < b.z1 && b.z0 < a.z1 && a.y0 < b.y1 && b.y0 < a.y1;
      assert.equal(hit, false, `Satz ${i} schneidet ${j}`);
    }
  }
});


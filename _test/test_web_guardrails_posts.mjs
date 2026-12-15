/* Web-Grafik-Pfeiler 14: 20 verzinkte B68-Stahl-Leitplanken-Segmente
   an den Brueckenrampen, 20 deutsche Leitpfosten mit Reflektor-Kappen
   entlang Im Rehhagen (z = -64) und 6 gelb-schwarze Kurven-
   Richtungstafeln an Im Rehhagen / B68 und den Rampen der
   B68/B218-Anschlussstelle (src/hesepe_world.js).
   Geprueft werden: Mengen (20/20/20/6), alle Teile exakt auf
   groundHeightAt (Leitplanken-Mitte + 0,72 m, Rampen-Neigung),
   sauber abseits der Fahrbahnmitten (>= 4,5 m Leitplanken, >= 4,0 m
   Leitpfosten), frei von LAB-Zufahrt und Bulli-Parkzone,
   Reflektor-Emissive Tag (12:00 = 0,2) vs. Nacht (21:00 / 3:00 = 2,0)
   ueber hour >= 19 || hour < 6, 0 neue PointLights und
   unveraendertes statisches Mesh-Budget (353 / 27 / 3985). */
import * as THREE from '../vendor/three.module.min.js';
import {
  HESEPE_EARS, HESEPE_ROADS, RESIDENTIAL_STREETS, ROADSIDE_SAFETY_CFG,
  ROADSIDE_SAFETY_LAYOUT, buildHesepeWorld, createGermanRoadsideSafety,
  groundHeightAt, roadsideReflectorIntensityAt, updateRoadsideReflectors
} from '../src/hesepe_world.js';

let passed = 0;
let failed = 0;
function check(name, cond) {
  if (cond) { passed++; console.log(`PASS ${name}`); }
  else { failed++; console.log(`FAIL ${name}`); }
}
const dist = (ax, az, bx, bz) => Math.hypot(ax - bx, az - bz);
function distToSegment(px, pz, x0, z0, x1, z1) {
  const dx = x1 - x0;
  const dz = z1 - z0;
  const len2 = dx * dx + dz * dz || 1;
  const t = Math.max(0, Math.min(1, ((px - x0) * dx + (pz - z0) * dz) / len2));
  return dist(px, pz, x0 + dx * t, z0 + dz * t);
}
function findAll(root, pred) {
  const out = [];
  root.traverse((o) => { if (pred(o)) out.push(o); });
  return out;
}
const byName = (root, name) => findAll(root, (o) => o.name === name)[0] || null;
const m4 = new THREE.Matrix4();
const v3 = new THREE.Vector3();
const qt = new THREE.Quaternion();
const sc = new THREE.Vector3();
function instPos(mesh, i) {
  mesh.getMatrixAt(i, m4);
  m4.decompose(v3, qt, sc);
  return { x: v3.x, y: v3.y, z: v3.z };
}
const near = (a, b, tol = 1e-4) => Math.abs(a - b) <= tol;

/* ---------- Layout & CFG ---------- */
const L = ROADSIDE_SAFETY_LAYOUT;
const C = ROADSIDE_SAFETY_CFG;
check('Layout: genau 20 Leitplanken-Segmente', L.guardrails.length === 20);
check('Layout: 10 Rampe-Nord-Segmente', L.guardrails.filter((g) => g.ramp === 'nord').length === 10);
check('Layout: 10 Rampe-Sued-Segmente', L.guardrails.filter((g) => g.ramp === 'sued').length === 10);
check('Layout: 10 Segmente West + 10 Ost',
  L.guardrails.filter((g) => g.side === 'west').length === 10
  && L.guardrails.filter((g) => g.side === 'ost').length === 10);
check('Layout: genau 20 Leitpfosten', L.posts.length === 20);
check('Layout: 10 Leitpfosten nord + 10 sued (Im Rehhagen)',
  L.posts.filter((p) => p.side === 'nord').length === 10
  && L.posts.filter((p) => p.side === 'sued').length === 10);
check('Layout: 10 weisse + 10 amber Reflektor-Kappen',
  L.posts.filter((p) => p.reflector === 'weiss').length === 10
  && L.posts.filter((p) => p.reflector === 'amber').length === 10);
check('Layout: genau 6 Kurven-Richtungstafeln', L.signs.length === 6);
check('CFG: Leitplanken-Mitte bei ground + 0,72', C.railY === 0.72);
check('CFG: Reflektor Tag 0,2 / Nacht 2,0', C.dayIntensity === 0.2 && C.nightIntensity === 2.0);
check('CFG: Leitpfosten-Abstand 4,6 m (>= 4,0)', C.postOffsetM === 4.6 && C.postOffsetM >= 4.0);
check('CFG: Im-Rehhagen-Achse z = -64', C.rehNordZ === -64);

/* ---------- Gruppe & Grundgeruest ---------- */
const root = createGermanRoadsideSafety();
check('Gruppenname ist hesepe-roadside-safety', root.name === 'hesepe-roadside-safety');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 10 Kinder (4 InstancedMeshes + 6 Tafeln)', root.children.length === 10);
check('userData.guardrailCount ist 20', root.userData.guardrailCount === 20);
check('userData.postCount ist 20', root.userData.postCount === 20);
check('userData.reflectorCount ist 20', root.userData.reflectorCount === 20);
check('userData.signCount ist 6', root.userData.signCount === 6);
check('0 PointLights in der Safety-Gruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt sind keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);
const railMesh = byName(root, 'hesepe-guardrails');
const postMesh = byName(root, 'hesepe-leitpfosten');
const capWhite = byName(root, 'hesepe-reflectors-white');
const capAmber = byName(root, 'hesepe-reflectors-amber');
check('Leitplanken: genau 1 InstancedMesh (hesepe-guardrails)',
  !!railMesh && railMesh.isInstancedMesh === true
  && findAll(root, (o) => o.userData && o.userData.isRoadsideGuardrail === true).length === 1);
check('Leitplanken-Mesh: 60 Instanzen (20 Schienen + 40 Pfosten)',
  !!railMesh && railMesh.count === 60);
check('Leitplanken-Material silbergrau metallisch (0xb9bfc6, metalness 0,85)',
  !!railMesh && railMesh.material.color.getHex() === 0xb9bfc6
  && railMesh.material.metalness === 0.85 && railMesh.material.roughness === 0.38);
check('Leitpfosten-Mesh: 40 Instanzen (20 Koerper + 20 Baender)',
  !!postMesh && postMesh.isInstancedMesh === true && postMesh.count === 40);
check('Reflektor-Kappen: 10 weiss + 10 amber als InstancedMeshes',
  !!capWhite && !!capAmber && capWhite.count === 10 && capAmber.count === 10
  && capWhite.isInstancedMesh === true && capAmber.isInstancedMesh === true);
check('Reflektor-Material startet tags mit 0,2 und emissive weiss/amber',
  capWhite.material.emissiveIntensity === 0.2 && capAmber.material.emissiveIntensity === 0.2
  && capWhite.material.emissive.getHex() === 0xffffff
  && capAmber.material.emissive.getHex() === 0xffb020);

/* ---------- 20 Leitplanken-Segmente (Rampen B68) ---------- */
for (let i = 0; i < L.guardrails.length; i++) {
  const seg = L.guardrails[i];
  const gy = groundHeightAt(seg.x, seg.z);
  const p = instPos(railMesh, i * 3);
  check(`${seg.id}: Schienen-Mitte exakt auf groundHeightAt + 0,72`,
    near(p.x, seg.x) && near(p.y, gy + 0.72) && near(p.z, seg.z));
  check(`${seg.id}: 8,2 m abseits der B68-Mitte (>= 4,5) und auf der Rampe`,
    Math.abs(seg.x - 180) >= 4.5
    && Math.abs(seg.z - 140) > 18 && Math.abs(seg.z - 140) < 34
    && gy > 0 && gy < 2.4);
  let postsOk = true;
  for (let k = 1; k <= 2; k++) {
    const pp = instPos(railMesh, i * 3 + k);
    const pz = seg.z + (k === 1 ? -1 : 1) * (seg.len / 2 - 0.25);
    if (!near(pp.x, seg.x) || !near(pp.z, pz)
      || !near(pp.y, groundHeightAt(seg.x, pz) + 0.36)) postsOk = false;
  }
  check(`${seg.id}: 2 Pfosten exakt auf groundHeightAt (+0,36 Mitte)`, postsOk);
  railMesh.getMatrixAt(i * 3, m4);
  const e1 = new THREE.Vector3(-0.5, 0, 0).applyMatrix4(m4);
  const e2 = new THREE.Vector3(0.5, 0, 0).applyMatrix4(m4);
  check(`${seg.id}: geneigte Schiene folgt der Rampe (Enden ~ ground + 0,72)`,
    Math.abs(e1.y - (groundHeightAt(e1.x, e1.z) + 0.72)) < 0.2
    && Math.abs(e2.y - (groundHeightAt(e2.x, e2.z) + 0.72)) < 0.2);
  check(`${seg.id}: ausserhalb der Bulli-Parkzone (>= 2,5 m Luft)`,
    dist(seg.x, seg.z, C.bulliPark.x, C.bulliPark.z) - C.bulliPark.r >= 2.5);
}
check('alle guardrailGroundY == groundHeightAt der Segmente',
  root.userData.guardrailGroundY.every((v, i) => v === groundHeightAt(L.guardrails[i].x, L.guardrails[i].z)));

/* ---------- 20 Leitpfosten + 20 Reflektor-Kappen ---------- */
const capWhiteDefs = L.posts.filter((d) => d.reflector === 'weiss');
const capAmberDefs = L.posts.filter((d) => d.reflector === 'amber');
for (let i = 0; i < L.posts.length; i++) {
  const def = L.posts[i];
  const gy = groundHeightAt(def.x, def.z);
  const body = instPos(postMesh, i * 2);
  const band = instPos(postMesh, i * 2 + 1);
  check(`leitpfosten-${def.id}: Koerper auf groundHeightAt, Mitte +0,525`,
    near(body.x, def.x) && near(body.z, def.z) && near(body.y, gy + 0.525));
  check(`leitpfosten-${def.id}: 4,6 m neben der Im-Rehhagen-Mitte z=-64 (>= 4,0)`,
    Math.abs(def.z - (-64)) >= 4.0 && near(Math.abs(def.z + 64), 4.6));
  check(`leitpfosten-${def.id}: Schwarzband bei ground + 0,84`,
    near(band.y, gy + 0.84) && near(band.x, def.x) && near(band.z, def.z));
  const capMesh = def.reflector === 'weiss' ? capWhite : capAmber;
  const capDefs = def.reflector === 'weiss' ? capWhiteDefs : capAmberDefs;
  const ci = capDefs.findIndex((d) => d.id === def.id);
  const cap = instPos(capMesh, ci);
  const toward = def.side === 'sued' ? -1 : 1;
  check(`leitpfosten-${def.id}: Reflektor-Kappe (${def.reflector}) bei ground + 0,97 zur Fahrbahn`,
    ci >= 0 && near(cap.x, def.x) && near(cap.y, gy + 0.97)
    && near(cap.z, def.z + toward * (C.postW / 2 + 0.035)));
  let offRoad = true;
  for (const r of HESEPE_ROADS) {
    if (!(distToSegment(def.x, def.z, r.x0, r.z0, r.x1, r.z1) > r.width / 2)) offRoad = false;
  }
  for (const st of RESIDENTIAL_STREETS) {
    if (!(distToSegment(def.x, def.z, st.x0, st.z0, st.x1, st.z1) > 3.5)) offRoad = false;
  }
  check(`leitpfosten-${def.id}: abseits aller Fahrbahnmitten (HESEPE_ROADS + Wohnstrassen)`, offRoad);
  check(`leitpfosten-${def.id}: frei von LAB-Zufahrt (>= 10 m) und Bulli-Parkzone (>= 2,5 m Luft)`,
    distToSegment(def.x, def.z, 0, 32, 0, 10) >= 10
    && dist(def.x, def.z, C.bulliPark.x, C.bulliPark.z) - C.bulliPark.r >= 2.5);
}
check('alle postGroundY == groundHeightAt der Leitpfosten',
  root.userData.postGroundY.every((v, i) => v === groundHeightAt(L.posts[i].x, L.posts[i].z)));

/* ---------- 6 Kurven-Richtungstafeln ---------- */
check('genau 6 Tafel-Untergruppen mit isRoadsideSign',
  findAll(root, (o) => o.userData && o.userData.isRoadsideSign === true).length === 6);
check('genau 6 Chevron-Panels vorhanden',
  findAll(root, (o) => o.userData && o.userData.isRoadsideSignPanel === true).length === 6);
for (const def of L.signs) {
  const gy = groundHeightAt(def.x, def.z);
  const g = byName(root, `roadside-sign-${def.id}`);
  check(`tafel-${def.id}: Untergruppe vorhanden`, !!g);
  if (!g) continue;
  check(`tafel-${def.id}: steht exakt auf groundHeightAt (y)`, g.position.y === gy);
  check(`tafel-${def.id}: userData x/z/groundY == Layout/groundHeightAt`,
    g.userData.x === def.x && g.userData.z === def.z && g.userData.groundY === gy);
  check(`tafel-${def.id}: Panel + Pfosten vorhanden`,
    !!byName(g, `roadside-sign-${def.id}-panel`) && !!byName(g, `roadside-sign-${def.id}-post`));
  let offRoad = true;
  for (const r of HESEPE_ROADS) {
    if (!(distToSegment(def.x, def.z, r.x0, r.z0, r.x1, r.z1) > r.width / 2)) offRoad = false;
  }
  for (const st of RESIDENTIAL_STREETS) {
    if (!(distToSegment(def.x, def.z, st.x0, st.z0, st.x1, st.z1) > 3.5)) offRoad = false;
  }
  check(`tafel-${def.id}: abseits aller Fahrbahnmitten (HESEPE_ROADS + Wohnstrassen)`, offRoad);
  let earClear = true;
  for (const ear of HESEPE_EARS) {
    for (const lk of ear.links) {
      if (!(distToSegment(def.x, def.z, lk.x0, lk.z0, lk.x1, lk.z1) >= 5.5)) earClear = false;
    }
  }
  check(`tafel-${def.id}: >= 5,5 m abseits der Anschluss-Rampen (HESEPE_EARS)`, earClear);
  check(`tafel-${def.id}: frei von LAB-Zufahrt (>= 10 m) und Bulli-Parkzone (>= 2,5 m Luft)`,
    distToSegment(def.x, def.z, 0, 32, 0, 10) >= 10
    && dist(def.x, def.z, C.bulliPark.x, C.bulliPark.z) - C.bulliPark.r >= 2.5);
}
const rehSigns = L.signs.filter((s) => s.id.startsWith('rehhagen'));
check('2 Tafeln an der Einmuendung Im Rehhagen / B68 (< 20 m abseits x=180, nah z=-64)',
  rehSigns.length === 2 && rehSigns.every((s) => Math.abs(s.x - 180) < 20 && Math.abs(s.z + 64) < 8));
const earSigns = L.signs.filter((s) => s.id.startsWith('ear-'));
check('4 Tafeln an den Rampen der B68/B218-Anschlussstelle (je 2 je Ohr)',
  earSigns.length === 4
  && earSigns.filter((s) => s.id.startsWith('ear-sw')).length === 2
  && earSigns.filter((s) => s.id.startsWith('ear-ne')).length === 2);
check('alle signGroundY == groundHeightAt der Tafeln',
  root.userData.signGroundY.every((v, i) => v === groundHeightAt(L.signs[i].x, L.signs[i].z)));

/* ---------- Reflektor-Emissive Tag / Nacht ---------- */
check('Intensity 12:00 ist Tag (0,2)', roadsideReflectorIntensityAt(12) === 0.2);
check('Intensity 21:00 ist Nacht (2,0)', roadsideReflectorIntensityAt(21) === 2.0);
check('Intensity 3:00 ist Nacht (2,0)', roadsideReflectorIntensityAt(3) === 2.0);
check('Intensity 18:00 ist noch Tag (0,2)', roadsideReflectorIntensityAt(18) === 0.2);
check('Intensity 19:00 ist Nacht (2,0)', roadsideReflectorIntensityAt(19) === 2.0);
check('Intensity 6:00 ist Tag (0,2)', roadsideReflectorIntensityAt(6) === 0.2);
check('Intensity 5:00 ist Nacht (2,0)', roadsideReflectorIntensityAt(5) === 2.0);
check('Intensity ohne Stunde ist Tag (0,2)', roadsideReflectorIntensityAt(undefined) === 0.2);
const bothMatsAt = (v) => root.userData.reflectorMaterials.every((mm) => mm.emissiveIntensity === v);
check('update(12) schaltet 20 Kappen um', updateRoadsideReflectors(root, 12) === 20);
check('nach 12:00 alle Reflektoren 0,2', bothMatsAt(0.2));
check('update(21) schaltet 20 Kappen um', updateRoadsideReflectors(root, 21) === 20);
check('nach 21:00 alle Reflektoren 2,0', bothMatsAt(2.0));
check('update(3) schaltet 20 Kappen um', updateRoadsideReflectors(root, 3) === 20);
check('nach 3:00 alle Reflektoren 2,0', bothMatsAt(2.0));
check('update(12) zurueck auf Tag (0,2) fuer alle',
  updateRoadsideReflectors(root, 12) === 20 && bothMatsAt(0.2));
check('update(null) schaltet 0 um', updateRoadsideReflectors(null, 21) === 0);
check('update(undefined) schaltet 0 um', updateRoadsideReflectors(undefined, 21) === 0);
check('update(Array mit Amber-Kappen) schaltet genau 10 um',
  updateRoadsideReflectors([capAmber], 21) === 10
  && capAmber.material.emissiveIntensity === 2.0 && capWhite.material.emissiveIntensity === 0.2);
check('update(Einzel-Weiss-Mesh) schaltet genau 10 um',
  updateRoadsideReflectors(capWhite, 3) === 10 && capWhite.material.emissiveIntensity === 2.0);
check('update(12) setzt beide Kappen-Farben zurueck auf 0,2',
  updateRoadsideReflectors(root, 12) === 20 && bothMatsAt(0.2));

/* ---------- Custom heightAt ---------- */
const raised = createGermanRoadsideSafety(() => 7);
const raisedRail = byName(raised, 'hesepe-guardrails');
const raisedPosts = byName(raised, 'hesepe-leitpfosten');
const raisedCapsW = byName(raised, 'hesepe-reflectors-white');
check('custom heightAt: alle Schienen-Mitten auf y = 7,72',
  L.guardrails.every((seg, i) => near(instPos(raisedRail, i * 3).y, 7.72)));
check('custom heightAt: alle Leitpfosten-Koerper auf y = 7,525',
  L.posts.every((def, i) => near(instPos(raisedPosts, i * 2).y, 7.525)));
check('custom heightAt: alle weissen Kappen auf y = 7,97',
  capWhiteDefs.every((def, i) => near(instPos(raisedCapsW, i).y, 7.97)));
check('custom heightAt: alle Tafeln auf y = 7',
  raised.children.filter((c) => c.userData && c.userData.isRoadsideSign === true)
    .every((c) => c.position.y === 7));
const fallback = createGermanRoadsideSafety('keine-funktion');
check('Nicht-Funktion heightAt faellt auf groundHeightAt zurueck (Tafeln)',
  L.signs.every((def) => byName(fallback, `roadside-sign-${def.id}`).position.y
    === groundHeightAt(def.x, def.z)));

/* ---------- Welt-Integration ---------- */
const world = buildHesepeWorld({});
check('statisches Mesh-Budget unveraendert (353/27/3985)',
  world.stats.meshes === 353 && world.stats.instancedMeshes === 27 && world.stats.instances === 3985);
check('counts.roadsideGuardrails ist 20', world.counts.roadsideGuardrails === 20);
check('counts.roadsidePosts ist 20', world.counts.roadsidePosts === 20);
check('counts.roadsideReflectors ist 20', world.counts.roadsideReflectors === 20);
check('counts.roadsideSigns ist 6', world.counts.roadsideSigns === 6);
check('Return enthaelt roadsideSafety', !!world.roadsideSafety);
check('Welt-Safety-Gruppe: Name + 10 Kinder',
  world.roadsideSafety.name === 'hesepe-roadside-safety'
  && world.roadsideSafety.children.length === 10);
check('Welt-Safety-Gruppe ist isDynamicEffect',
  world.roadsideSafety.userData.isDynamicEffect === true);
let inWorldGroup = false;
world.group.traverse((o) => { if (o === world.roadsideSafety) inWorldGroup = true; });
check('Safety-Gruppe haengt in der Weltgruppe', inWorldGroup);
check('0 PointLights in der ganzen Weltgruppe',
  findAll(world.group, (o) => o.isPointLight === true).length === 0);
check('Welt-Gruppe enthaelt genau 1 Guardrail-InstancedMesh mit 60 Instanzen',
  (() => {
    const ms = findAll(world.group, (o) => o.isInstancedMesh === true && o.name === 'hesepe-guardrails');
    return ms.length === 1 && ms[0].count === 60;
  })());

/* Tick schaltet die Reflektoren ueber ctx.hour um. */
world.tick(0.016, { hour: 12 });
check('tick 12:00 -> alle Reflektoren 0,2',
  world.roadsideSafety.userData.reflectorMaterials.every((mm) => mm.emissiveIntensity === 0.2));
world.tick(0.016, { hour: 21 });
check('tick 21:00 -> alle Reflektoren 2,0',
  world.roadsideSafety.userData.reflectorMaterials.every((mm) => mm.emissiveIntensity === 2.0));
world.tick(0.016, { hour: 3 });
check('tick 3:00 -> alle Reflektoren 2,0',
  world.roadsideSafety.userData.reflectorMaterials.every((mm) => mm.emissiveIntensity === 2.0));
world.tick(0.016, { hour: 12 });
check('tick 12:00 zurueck -> alle Reflektoren 0,2',
  world.roadsideSafety.userData.reflectorMaterials.every((mm) => mm.emissiveIntensity === 0.2));

console.log(`\n${passed}/${passed + failed} PASS`);
if (failed > 0) process.exit(1);

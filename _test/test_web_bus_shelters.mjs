/* Web-Grafik-Pfeiler 12: 6 deutsche Glasdach-Bushaltestellen-Haeuschen
   an den 6 Schnellreise-Haltestellen (src/hesepe_world.js).
   Geprueft werden: alle 6 Haeuschen vorhanden, exakt auf
   groundHeightAt, Glasdach bei ground + 2,55 m, 3 Anthrazit-Pfosten,
   Holzbank, Fahrplan-Kasten, gelb-gruener H-Mast + gelbes H-Schild,
   Abstand zum echten HESEPE_FASTTRAVEL_STOPS-Punkt, frei von
   Fahrbahn / LAB-Zufahrt / Bulli-Parkzone, H-Schild Tag (0,25) vs.
   Abend/Nacht (2,2) ueber hour >= 19 || hour < 6, 0 neue
   PointLights und unveraendertes statisches Mesh-Budget
   (353 / 27 / 3985).
   Sonderfall sonderposten: der Stop-Punkt (248, -24) liegt in der
   Sonderpostenhalle (248, -28; 48 x 26 m) — im 8-m-Umkreis gibt es
   keinen freien Platz. Das Haeuschen steht deshalb an der freien
   Nordseite der Halle (10,8 m vom Stop-Punkt); der Test beweist
   beides (Stop in der Halle, Haeuschen ausserhalb der Halle). */
import {
  BUS_SHELTER_CFG, BUS_SHELTER_LAYOUT, HESEPE_FASTTRAVEL_STOPS,
  HESEPE_ROADS, RESIDENTIAL_STREETS, buildHesepeWorld,
  busShelterSignIntensityAt, createGermanBusShelters, groundHeightAt,
  updateBusShelterSigns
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

/* ---------- Layout & Ankerdaten ---------- */
check('FASTTRAVEL_STOPS hat genau 6 Haltestellen', HESEPE_FASTTRAVEL_STOPS.length === 6);
check('BUS_SHELTER_LAYOUT hat genau 6 Eintraege', BUS_SHELTER_LAYOUT.length === 6);
check('jedes Layout-Haestchen zeigt auf einen echten Stop',
  BUS_SHELTER_LAYOUT.every((d) => HESEPE_FASTTRAVEL_STOPS.some((s) => s.id === d.stopId)));
check('alle 6 Fasttravel-Stops haben ein Haeuschen',
  HESEPE_FASTTRAVEL_STOPS.every((s) => BUS_SHELTER_LAYOUT.some((d) => d.stopId === s.id)));
check('CFG: Glasdach bei 2,55 m', BUS_SHELTER_CFG.roofY === 2.55);
check('CFG: H-Schild Tag 0,25 / Nacht 2,2',
  BUS_SHELTER_CFG.dayIntensity === 0.25 && BUS_SHELTER_CFG.nightIntensity === 2.2);

/* ---------- Gruppe & Grundgeruest ---------- */
const root = createGermanBusShelters();
check('Gruppenname ist hesepe-bus-shelters', root.name === 'hesepe-bus-shelters');
check('Gruppe ist isDynamicEffect', root.userData.isDynamicEffect === true);
check('Gruppe hat 6 Haeuschen-Untergruppen', root.children.length === 6);
check('userData.shelterCount ist 6', root.userData.shelterCount === 6);
check('userData.signCount ist 6', root.userData.signCount === 6);
check('genau 6 H-Schilder im Baum',
  findAll(root, (o) => o.userData && o.userData.isBusShelterSign === true).length === 6);
check('0 PointLights in der Haeuschengruppe',
  findAll(root, (o) => o.isPointLight === true).length === 0);
check('ueberhaupt sind keine Lichter im Baum',
  findAll(root, (o) => o.isLight === true).length === 0);

/* ---------- Pro Haeuschen ---------- */
const sonderStop = HESEPE_FASTTRAVEL_STOPS.find((s) => s.id === 'sonderposten');
const sonderHall = { x0: 224, x1: 272, z0: -41, z1: -15 };
check('Beweis Sonderfall: Stop-Punkt liegt in der Sonderpostenhalle',
  sonderStop.x >= sonderHall.x0 && sonderStop.x <= sonderHall.x1
  && sonderStop.z >= sonderHall.z0 && sonderStop.z <= sonderHall.z1);

for (const def of BUS_SHELTER_LAYOUT) {
  const stop = HESEPE_FASTTRAVEL_STOPS.find((s) => s.id === def.stopId);
  const gy = groundHeightAt(def.x, def.z);
  const g = byName(root, `bus-shelter-${def.id}`);
  check(`${def.id}: Untergruppe vorhanden`, !!g);
  if (!g) continue;
  check(`${def.id}: steht exakt auf groundHeightAt (y)`, g.position.y === gy);
  check(`${def.id}: userData.groundY == groundHeightAt`, g.userData.groundY === gy);
  check(`${def.id}: userData x/z == Layout`, g.userData.x === def.x && g.userData.z === def.z);
  check(`${def.id}: userData.roofY == groundY + 2,55`, g.userData.roofY === gy + 2.55);
  const dStop = dist(def.x, def.z, stop.x, stop.z);
  if (def.id === 'sonderposten') {
    check(`${def.id}: Abstand zum Stop 10,8 m (Hallenausnahme statt 8 m)`,
      Math.abs(dStop - 10.8) < 0.05 && dStop > 8 && dStop <= 11);
    check(`${def.id}: Haeuschen ausserhalb der Hallenflaeche`,
      def.z > sonderHall.z1 && def.x >= sonderHall.x0 && def.x <= sonderHall.x1);
  } else {
    check(`${def.id}: Abstand zum Stop <= 8 m`, dStop <= 8);
    check(`${def.id}: Abstand zum Stop in 3,5..5,5 m`, dStop >= 3.5 && dStop <= 5.5);
  }
  check(`${def.id}: userData.offsetM stimmt mit Abstand ueberein`,
    Math.abs(def.offsetM - dStop) < 0.06);
  /* Frei von Fahrbahnen: Mittellinien-Abstand > halbe Fahrbahnbreite
     fuer alle benannten Strassen und Wohnstrassen. */
  let offRoad = true;
  for (const r of HESEPE_ROADS) {
    if (!(distToSegment(def.x, def.z, r.x0, r.z0, r.x1, r.z1) > r.width / 2)) offRoad = false;
  }
  for (const st of RESIDENTIAL_STREETS) {
    if (!(distToSegment(def.x, def.z, st.x0, st.z0, st.x1, st.z1) > 3.5)) offRoad = false;
  }
  check(`${def.id}: abseits aller Fahrbahnmitten (HESEPE_ROADS + Wohnstrassen)`, offRoad);
  /* Bulli-Parkzone (4,5 / 13,5, r = 4,2) bleibt frei. */
  const bulliClear = dist(def.x, def.z, BUS_SHELTER_CFG.bulliPark.x, BUS_SHELTER_CFG.bulliPark.z)
    - BUS_SHELTER_CFG.bulliPark.r;
  check(`${def.id}: ausserhalb der Bulli-Parkzone (>= 2,5 m Luft)`, bulliClear >= 2.5);
  /* Glasdach: Mesh-Welt-Y == ground + 2,55, blaeulich transparent. */
  root.updateMatrixWorld(true);
  const roof = byName(g, `bus-shelter-${def.id}-roof`);
  check(`${def.id}: Glasdach vorhanden`, !!roof);
  if (roof) {
    const wp = new roof.position.constructor();
    roof.getWorldPosition(wp);
    check(`${def.id}: Glasdach-Welt-Y == ground + 2,55`, Math.abs(wp.y - (gy + 2.55)) < 1e-6);
    check(`${def.id}: Glasdach ist transparent getoent`,
      roof.material.transparent === true && roof.material.opacity === BUS_SHELTER_CFG.glassOpacity
      && roof.material.color.getHex() === BUS_SHELTER_CFG.glassColor);
  }
  check(`${def.id}: Glas-Rueckwand vorhanden`, !!byName(g, `bus-shelter-${def.id}-backglass`));
  check(`${def.id}: genau 3 Anthrazit-Pfosten`,
    findAll(g, (o) => o.name.startsWith(`bus-shelter-${def.id}-post`)).length === 3);
  check(`${def.id}: Holzbank Sitz + Lehne vorhanden`,
    !!byName(g, `bus-shelter-${def.id}-bench-seat`) && !!byName(g, `bus-shelter-${def.id}-bench-back`));
  const seat = byName(g, `bus-shelter-${def.id}-bench-seat`);
  check(`${def.id}: Bank ist warmes Holz`,
    !!seat && seat.material.color.getHex() === BUS_SHELTER_CFG.benchColor);
  check(`${def.id}: Fahrplan-Kasten + Blatt vorhanden`,
    !!byName(g, `bus-shelter-${def.id}-timetable-case`)
    && !!byName(g, `bus-shelter-${def.id}-timetable-sheet`));
  const mast = byName(g, `bus-shelter-${def.id}-mast`);
  check(`${def.id}: H-Mast vorhanden und gelb-gruen`,
    !!mast && mast.material.color.getHex() === BUS_SHELTER_CFG.mastColor);
  const sign = byName(g, `bus-shelter-${def.id}-hsign`);
  check(`${def.id}: H-Schild vorhanden`, !!sign);
  check(`${def.id}: H-Schild-Material startet tags mit 0,25`,
    !!sign && sign.material.emissiveIntensity === 0.25);
  check(`${def.id}: H-Schild-Emissive ist Gelb`,
    !!sign && sign.material.emissive.getHex() === BUS_SHELTER_CFG.signColor);
}

/* LAB-Sonderpruefungen: LAB-Zufahrt (x = 0, z 10..32) und Bulli-Start. */
const labDef = BUS_SHELTER_LAYOUT.find((d) => d.id === 'lab');
check('lab: >= 10 m abseits der LAB-Zufahrt-Mittellinie',
  distToSegment(labDef.x, labDef.z, 0, 32, 0, 10) >= 10);
check('lab: >= 8 m Luft zur Bulli-Parkzone',
  dist(labDef.x, labDef.z, 4.5, 13.5) - 4.2 >= 8);

/* ---------- Emissive-Schaltung Tag / Nacht ---------- */
check('Intensity 12:00 ist Tag (0,25)', busShelterSignIntensityAt(12) === 0.25);
check('Intensity 20:00 ist Nacht (2,2)', busShelterSignIntensityAt(20) === 2.2);
check('Intensity 3:00 ist Nacht (2,2)', busShelterSignIntensityAt(3) === 2.2);
check('Intensity 18:00 ist noch Tag (0,25)', busShelterSignIntensityAt(18) === 0.25);
check('Intensity 19:00 ist Nacht (2,2)', busShelterSignIntensityAt(19) === 2.2);
check('Intensity 6:00 ist Tag (0,25)', busShelterSignIntensityAt(6) === 0.25);
check('Intensity 5:00 ist Nacht (2,2)', busShelterSignIntensityAt(5) === 2.2);
check('Intensity ohne Stunde ist Tag (0,25)', busShelterSignIntensityAt(undefined) === 0.25);

const allIntensities = () => root.userData.signMaterials.map((m) => m.emissiveIntensity);
check('update(12) schaltet 6 Schilder um', updateBusShelterSigns(root, 12) === 6);
check('nach 12:00 alle Schilder 0,25', allIntensities().every((v) => v === 0.25));
check('update(20) schaltet 6 Schilder um', updateBusShelterSigns(root, 20) === 6);
check('nach 20:00 alle Schilder 2,2', allIntensities().every((v) => v === 2.2));
check('update(3) schaltet 6 Schilder um', updateBusShelterSigns(root, 3) === 6);
check('nach 3:00 alle Schilder 2,2', allIntensities().every((v) => v === 2.2));
check('update(12) zurueck auf Tag (0,25) fuer alle',
  updateBusShelterSigns(root, 12) === 6 && allIntensities().every((v) => v === 0.25));
check('update(null) schaltet 0 um', updateBusShelterSigns(null, 20) === 0);
check('update(undefined) schaltet 0 um', updateBusShelterSigns(undefined, 20) === 0);
const kircheG = byName(root, 'bus-shelter-kirche');
check('update(Array mit einem Haeuschen) schaltet genau 1 um',
  updateBusShelterSigns([kircheG], 20) === 1 && kircheG.userData.signMaterial.emissiveIntensity === 2.2);
check('update(Einzel-Haeuschen) schaltet genau 1 um',
  updateBusShelterSigns(kircheG, 12) === 1 && kircheG.userData.signMaterial.emissiveIntensity === 0.25);

/* ---------- Custom heightAt ---------- */
const raised = createGermanBusShelters(() => 7);
check('custom heightAt: alle Haeuschen auf y = 7',
  raised.children.every((c) => c.position.y === 7));
check('custom heightAt: roofY = 9,55',
  raised.children.every((c) => c.userData.roofY === 9.55));
const fallback = createGermanBusShelters('keine-funktion');
check('Nicht-Funktion heightAt faellt auf groundHeightAt zurueck',
  fallback.children.every((c) => c.position.y === groundHeightAt(c.userData.x, c.userData.z)));

/* ---------- Welt-Integration ---------- */
const obstacles = [];
const world = buildHesepeWorld({
  addObstacle: (x, z, r) => obstacles.push({ x, z, r })
});
check('statisches Mesh-Budget unveraendert (353/27/3985)',
  world.stats.meshes === 353 && world.stats.instancedMeshes === 27 && world.stats.instances === 3985);
check('counts.busShelters ist 6', world.counts.busShelters === 6);
check('counts.busShelterSigns ist 6', world.counts.busShelterSigns === 6);
check('Return enthaelt busShelters', !!world.busShelters);
check('Welt-Haeschengruppe: Name + 6 Kinder',
  world.busShelters.name === 'hesepe-bus-shelters' && world.busShelters.children.length === 6);
check('Welt-Haeschengruppe ist isDynamicEffect',
  world.busShelters.userData.isDynamicEffect === true);
let inWorldGroup = false;
world.group.traverse((o) => { if (o === world.busShelters) inWorldGroup = true; });
check('Haeuschengruppe haengt in der Weltgruppe', inWorldGroup);
check('0 PointLights in der ganzen Weltgruppe',
  findAll(world.group, (o) => o.isPointLight === true).length === 0);
check('jedes Haeuschen bekam einen Hindernis-Kreis (r = 2,6)',
  BUS_SHELTER_LAYOUT.every((d) => obstacles.some(
    (o) => o.x === d.x && o.z === d.z && o.r === 2.6)));

/* Tick schaltet die Schilder ueber ctx.hour um. */
world.tick(0.016, { hour: 12 });
check('tick 12:00 -> alle H-Schilder 0,25',
  world.busShelters.userData.signMaterials.every((m) => m.emissiveIntensity === 0.25));
world.tick(0.016, { hour: 20 });
check('tick 20:00 -> alle H-Schilder 2,2',
  world.busShelters.userData.signMaterials.every((m) => m.emissiveIntensity === 2.2));
world.tick(0.016, { hour: 3 });
check('tick 3:00 -> alle H-Schilder 2,2',
  world.busShelters.userData.signMaterials.every((m) => m.emissiveIntensity === 2.2));
world.tick(0.016, { hour: 12 });
check('tick 12:00 zurueck -> alle H-Schilder 0,25',
  world.busShelters.userData.signMaterials.every((m) => m.emissiveIntensity === 0.25));

console.log(`\n${passed}/${passed + failed} PASS`);
if (failed > 0) process.exit(1);

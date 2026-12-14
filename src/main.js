import * as THREE from 'three';

const $ = (id) => document.getElementById(id);
const SAVE_KEY = 'asylheim-incremental-v1';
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
  'Jonas', 'Amina', 'Pavel', 'Nour', 'Emre', 'Klara', 'Dawit', 'Marta'
];

const SKIN = [0xf2c79b, 0xe0ac69, 0xc68850, 0x8d5524, 0xffdbac];
const SHIRT = [0xb23a2e, 0x2a9d8f, 0xe0a100, 0x3d5a80, 0x6a994e, 0xbc4749, 0x577590];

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
    eventsDone: 0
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
  try {
    const raw = localStorage.getItem(SAVE_KEY);
    if (raw) S = { ...defaultState(), ...JSON.parse(raw) };
  } catch {
    showSaveWarning();
  }
  S.maxEssen = 10 + S.kitchenLvl * 5;
  S.maxHygiene = 10 + S.showerLvl * 5;
  S.essen = Math.min(S.essen, S.maxEssen);
  S.hygiene = Math.min(S.hygiene, S.maxHygiene);
  S.zufrieden = Math.max(0, Math.min(100, S.zufrieden));
}

function saveState() {
  try {
    localStorage.setItem(SAVE_KEY, JSON.stringify(S));
    const el = $('saveStatus');
    if (el && !el.classList.contains('warn')) el.textContent = 'Gespeichert';
  } catch {
    showSaveWarning();
  }
}

const capacity = () => 2 + S.bedsUp;
const foodInterval = () => Math.max(3, 12 / (1 + S.kitchenLvl * 0.7));
const hygieneInterval = () => Math.max(3.5, 15 / (1 + S.showerLvl * 0.7));
const playerSpeed = () => 5.4 * (1 + S.speedLvl * 0.12);
const payoutForResident = () => Math.round((45 + S.settled * 6) * (0.8 + S.zufrieden / 200));
const eur = (n) => `${Math.round(n).toLocaleString('de-DE')} €`;

const UPGRADES = [
  { id: 'bedsUp', name: 'Bett kaufen', desc: '+1 Platz im Heim', base: 80, growth: 1.65, max: 6, apply: () => updateBeds() },
  { id: 'kitchenLvl', name: 'Küche verbessern', desc: 'Essen kommt schneller', base: 60, growth: 1.8, max: 6, apply: () => { S.maxEssen = 10 + S.kitchenLvl * 5; } },
  { id: 'showerLvl', name: 'Duschen verbessern', desc: 'Hygiene kommt schneller', base: 60, growth: 1.8, max: 6, apply: () => { S.maxHygiene = 10 + S.showerLvl * 5; } },
  { id: 'helperLvl', name: 'Helfer einstellen', desc: 'Erledigt Aufgaben automatisch', base: 150, growth: 2.0, max: 3, apply: () => syncAutomations() },
  { id: 'robotLvl', name: 'Roboter kaufen', desc: 'Automatisiert Produktion stark', base: 450, growth: 2.2, max: 3, apply: () => syncAutomations() },
  { id: 'speedLvl', name: 'Schnelle Schuhe', desc: 'Du läufst schneller', base: 50, growth: 1.6, max: 5 }
];

const upgradeCost = (u) => Math.ceil(u.base * Math.pow(u.growth, S[u.id]));
loadState();

const container = $('scene');
let renderer = null;
let webglAvailable = false;
try {
  renderer = new THREE.WebGLRenderer({ antialias: true, powerPreference: 'high-performance' });
  renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
  renderer.setSize(window.innerWidth, window.innerHeight);
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = THREE.PCFSoftShadowMap;
  renderer.outputColorSpace = THREE.SRGBColorSpace;
  container.appendChild(renderer.domElement);
  webglAvailable = true;
} catch {
  renderer = null;
  webglAvailable = false;
}

const scene = new THREE.Scene();
scene.background = new THREE.Color(0x9fb4a4);
scene.fog = new THREE.Fog(0x9fb4a4, 45, 95);

const camera = new THREE.PerspectiveCamera(68, window.innerWidth / window.innerHeight, 0.1, 200);
camera.position.set(0, 15, 12);

scene.add(new THREE.HemisphereLight(0xfff6dd, 0x5a6650, 1.05));
const sun = new THREE.DirectionalLight(0xffffff, 1.5);
sun.position.set(14, 22, 10);
sun.castShadow = true;
sun.shadow.mapSize.set(1024, 1024);
sun.shadow.camera.left = -22;
sun.shadow.camera.right = 22;
sun.shadow.camera.top = 22;
sun.shadow.camera.bottom = -22;
scene.add(sun);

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
  g.font = 'bold 52px Arial, sans-serif';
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

function wall(w, d, x, z, h = 1.15) {
  return box(scene, w, h, d, 0xd8d0bd, x, FLOOR_Y + h / 2, z);
}
wall(28.4, 0.35, 0, -8.15);
wall(0.35, 16.4, -14.15, 0);
wall(0.35, 16.4, 14.15, 0);
wall(12.4, 0.35, -7.9, 8.15);
wall(12.4, 0.35, 7.9, 8.15);
wall(11, 0.25, -8.6, -0.8, 0.95);
wall(0.25, 7, -3.1, -4.4, 0.95);
wall(0.25, 7, 5.2, -4.4, 0.95);
wall(9, 0.25, 9.5, 1.2, 0.95);

box(scene, 0.18, 2.2, 0.18, 0x6b4f2a, -1.8, FLOOR_Y + 1.1, 7.9);
box(scene, 0.18, 2.2, 0.18, 0x6b4f2a, 1.8, FLOOR_Y + 1.1, 7.9);
addSign('ANKUNFT', 0, FLOOR_Y + 2.15, 7.85, 3.6, '#8a3b2e');

function tree(x, z, s = 1) {
  const g = new THREE.Group();
  g.position.set(x, 0, z);
  cyl(g, 0.16 * s, 0.22 * s, 1.6 * s, 0x6b4f2a, 0, 0.8 * s, 0);
  const c1 = new THREE.Mesh(new THREE.ConeGeometry(1.25 * s, 2.4 * s, 10), mat(0x4d6b3c));
  c1.position.y = 2.5 * s;
  c1.castShadow = true;
  g.add(c1);
  scene.add(g);
}
tree(-19, 11, 1.2);
tree(19, 12, 1.35);
tree(-21, -6, 1.1);
tree(21, -5, 1.2);
tree(16, 14, 0.9);
tree(-16, 14, 0.9);

// Registration desk and waiting area
box(scene, 3.6, 0.95, 1.0, 0x6b4f2a, -8, FLOOR_Y + 0.48, 4.5);
box(scene, 3.8, 0.12, 1.2, 0x8a6a3d, -8, FLOOR_Y + 1.0, 4.5);
box(scene, 0.8, 0.55, 0.08, 0x171a17, -8.7, FLOOR_Y + 1.35, 4.25);
box(scene, 2.4, 0.45, 0.55, 0x7a5a35, -3.2, FLOOR_Y + 0.35, 6.3);
box(scene, 2.4, 0.45, 0.55, 0x7a5a35, 0.8, FLOOR_Y + 0.35, 6.3);
addSign('ANMELDUNG', -8, FLOOR_Y + 2.0, 3.55, 3.2);
addObstacle(-8, 4.5, 1.7);
addObstacle(-3.2, 6.3, 1.2);
addObstacle(0.8, 6.3, 1.2);
// Beds
const BED_SLOTS = [
  [-11.5, -5.8], [-9.0, -5.8], [-6.5, -5.8], [-4.0, -5.8],
  [-11.5, -2.6], [-9.0, -2.6], [-6.5, -2.6], [-4.0, -2.6]
];
const bedMeshes = [];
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
addSign('KÜCHE', 8, FLOOR_Y + 2.0, -6.9, 3.2);
addObstacle(8, -5.3, 2.1);
addObstacle(11.2, -5.8, 0.8);

// Showers
const showerGlass = new THREE.MeshStandardMaterial({ color: 0x9fc6c9, transparent: true, opacity: 0.5, roughness: 0.25 });
for (const sz of [-2.6, 1.4]) {
  box(scene, 1.7, 2.0, 1.7, showerGlass, 12.3, FLOOR_Y + 1.0, sz);
  cyl(scene, 0.08, 0.08, 0.7, 0x888888, 12.3, FLOOR_Y + 1.75, sz);
  addObstacle(12.3, sz, 1.15);
}
addSign('DUSCHEN', 11, FLOOR_Y + 2.3, -3.6, 3.0);

// Office
box(scene, 3.4, 0.9, 1.0, 0x5c4a33, 9, FLOOR_Y + 0.45, 4.8);
box(scene, 0.75, 0.5, 0.08, 0x171a17, 9.6, FLOOR_Y + 1.25, 4.55);
addSign('BERATUNG', 9, FLOOR_Y + 2.0, 3.6, 3.2);
addObstacle(9, 4.8, 1.6);

// Police office and workshop
box(scene, 2.8, 0.9, 0.9, 0x3b4a5a, -11, FLOOR_Y + 0.45, 5.3);
box(scene, 2.8, 0.18, 0.95, 0x2b5aa6, -11, FLOOR_Y + 0.95, 5.3);
addSign('POLIZEI', -11, FLOOR_Y + 1.9, 4.0, 2.9, '#23354d');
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
addSign('WERKSTATT', 0, FLOOR_Y + 2.45, -7.0, 3.2);
addObstacle(0, -6.3, 1.7);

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
  const legL = limb(g, -0.17, 0.72, 0, 0.19, 0.68, 0.21, 0x3a3f4a);
  const legR = limb(g, 0.17, 0.72, 0, 0.19, 0.68, 0.21, 0x3a3f4a);
  const armL = limb(g, -0.44, 1.3, 0, 0.16, 0.62, 0.18, bodyColor);
  const armR = limb(g, 0.44, 1.3, 0, 0.16, 0.62, 0.18, bodyColor);
  cyl(g, 0.3, 0.37, 0.78, bodyColor, 0, 1.08, 0);
  if (vest) box(g, 0.66, 0.52, 0.66, 0xe07b24, 0, 1.12, 0);
  const head = new THREE.Mesh(new THREE.SphereGeometry(0.28, 20, 16), mat(skinColor));
  head.position.y = 1.72;
  head.castShadow = true;
  g.add(head);
  if (capColor !== null) {
    cyl(g, 0.3, 0.31, 0.13, capColor, 0, 1.94, 0);
    box(g, 0.42, 0.06, 0.3, capColor, 0, 1.9, 0.32);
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
  const swing = moving ? 0.55 : 0.05;
  if (ud.legL) ud.legL.rotation.x = Math.sin(ud.phase) * swing;
  if (ud.legR) ud.legR.rotation.x = -Math.sin(ud.phase) * swing;
  if (ud.armL && !ud.robot) ud.armL.rotation.x = -Math.sin(ud.phase) * swing * 0.8;
  if (ud.armR && !ud.robot) ud.armR.rotation.x = Math.sin(ud.phase) * swing * 0.8;
  if (ud.robot && ud.wheel) ud.wheel.rotation.x += dt * (moving ? 8 : 0);
  obj.position.y = FLOOR_Y + (moving ? Math.abs(Math.sin(ud.phase)) * 0.045 : 0);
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

let resident = null;
const settledPeople = [];
let spawnTimer = 1.0;
let helperActor = null;
let robotActor = null;
let channel = null;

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
  const log = $('toastLog');
  const div = document.createElement('div');
  div.className = `toast ${kind}`.trim();
  div.textContent = msg;
  log.appendChild(div);
  while (log.children.length > 4) log.removeChild(log.firstChild);
  window.setTimeout(() => { if (div.parentNode) div.remove(); }, 6000);
}

function clampState() {
  S.geld = Math.max(0, Math.floor(S.geld));
  S.essen = Math.max(0, Math.min(S.maxEssen || 10, Math.floor(S.essen)));
  S.hygiene = Math.max(0, Math.min(S.maxHygiene || 10, Math.floor(S.hygiene)));
  S.zufrieden = Math.max(0, Math.min(100, Math.round(S.zufrieden)));
}

function applyEffects(fx) {
  if (!fx) return;
  if (typeof fx.geld === 'number') S.geld += fx.geld;
  if (typeof fx.essen === 'number') S.essen += fx.essen;
  if (typeof fx.hygiene === 'number') S.hygiene += fx.hygiene;
  if (typeof fx.zufrieden === 'number') S.zufrieden += fx.zufrieden;
  clampState();
}

function restoreSettledPeople() {
  settledPeople.length = 0;
  const count = Math.min(S.settled || 0, capacity());
  for (let i = 0; i < count; i++) {
    const p = makePerson(SHIRT[i % SHIRT.length], SKIN[i % SKIN.length]);
    const slot = BED_SLOTS[i];
    p.position.set(slot[0], FLOOR_Y, slot[1] + 1.55);
    p.rotation.y = Math.PI;
    scene.add(p);
    settledPeople.push(p);
  }
  S.settled = settledPeople.length;
}

function currentObjective() {
  if (resident && resident.state === 'walking') {
    return `${resident.name} geht zur Station: ${STATIONS[STAGES[resident.stageIdx].station].label}`;
  }
  if (resident && resident.state === 'waiting') {
    const stage = STAGES[resident.stageIdx];
    let extra = '';
    if (stage.resource && S[stage.resource] <= 0) {
      extra = stage.resource === 'essen' ? ' — Küche produziert gerade Essen.' : ' — Dusche produziert gerade Hygiene.';
    }
    if (channel) extra = ' — läuft …';
    return `Jetzt: ${stage.label} für ${resident.name} (${STATIONS[stage.station].label})${extra}`;
  }
  if (settledPeople.length >= capacity()) return 'Heim voll. Kaufe unten ein weiteres Bett.';
  return 'Gleich kommt der nächste Bewohner am Eingang an.';
}

function updateHUD() {
  clampState();
  setText(elMoney, 'money', eur(S.geld));
  setText(elFood, 'food', `Essen ${S.essen}/${S.maxEssen || 10}`);
  setText(elHygiene, 'hygiene', `Hygiene ${S.hygiene}/${S.maxHygiene || 10}`);
  setText(elResidents, 'residents', `Bewohner ${settledPeople.length}/${capacity()}`);
  setText(elHappy, 'happy', `Zufrieden ${S.zufrieden}%`);
  setText(elObjective, 'objective', stinkyObjective());

  elProgressWrap.hidden = !channel;
  if (channel) elProgressBar.style.width = `${Math.round((channel.progress / channel.duration) * 100)}%`;

  let label = 'Aktion';
  let hint = 'E / Tippen';
  let cls = '';
  if (channel && channel.by === 'player') {
    label = 'Läuft …';
    hint = `${Math.round((channel.progress / channel.duration) * 100)}%`;
    cls = 'waiting';
  } else if (typeof anyStinky === 'function' && anyStinky() && distTo(player, STATIONS.shower.x, STATIONS.shower.z) <= 2.7) {
    label = 'Abspritzen';
    hint = 'Gartenschlauch';
    cls = 'ready';
  } else if (typeof canPlayerAct === 'function' && canPlayerAct()) {
    label = 'Machen';
    hint = STAGES[resident.stageIdx].label;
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
  const n = countStinky();
  return n > 0
    ? `Es stinkt! ${n} Bewohner an der Dusche mit dem Gartenschlauch abspritzen (E). ${base}`
    : base;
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
  toast('Mit dem Gartenschlauch abgespritzt. Er stinkt nicht mehr!', 'ok');
  saveGame();
  return true;
}

function channelSpeedFactor(by) {
  if (by === 'helper') return 1 + S.helperLvl * 0.6;
  if (by === 'robot') return 1.6 + S.robotLvl * 0.8;
  return 1;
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
  if (channel) return;
  if (tryHoseClean()) return;
  if (canPlayerAct()) tryStartChannel('player', player);
}

function completeCurrentStage() {
  const stage = STAGES[channel.stageIdx];
  if (stage.resource) S[stage.resource] -= 1;
  if (stage.id === 'food' || stage.id === 'shower' || stage.id === 'counsel') S.zufrieden += 1;
  channel = null;
  clampState();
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
  const pay = payoutForResident();
  S.geld += pay;
  S.residentsDone += 1;
  S.zufrieden += 3;
  clampState();
  const done = resident;
  settledPeople.push(done.obj);
  S.settled = settledPeople.length;
  const slot = BED_SLOTS[Math.min(done.bedIndex, BED_SLOTS.length - 1)];
  settledMovers.push({ obj: done.obj, tx: slot[0], tz: slot[1] + 1.55 });
  resident = null;
  spawnTimer = 3.0;
  toast(`Beratung fertig: +${eur(pay)} für ${done.name}.`, 'gold');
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
  channel.progress += dt;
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
    waitToasted: false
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

let automations = [];

function syncAutomations() {
  automations = [];
  if (S.helperLvl > 0) {
    if (!helperActor) {
      helperActor = makePerson(0x2a9d8f, SKIN[0], 0x243b39);
      helperActor.position.set(9, FLOOR_Y, 3.1);
      scene.add(helperActor);
    }
    automations.push({ kind: 'helper', obj: helperActor, hx: 9, hz: 3.1, speed: 3.2 + S.helperLvl * 0.35 });
  }
  if (S.robotLvl > 0) {
    if (!robotActor) {
      robotActor = makeRobot();
      robotActor.position.set(0, FLOOR_Y, -4.5);
      scene.add(robotActor);
    }
    automations.push({ kind: 'robot', obj: robotActor, hx: 0, hz: -4.5, speed: 3.8 + S.robotLvl * 0.4 });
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
    if (settledPeople.length > 0) S.geld += settledPeople.length * 2;
  }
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
  saveState();
  updateHUD();
}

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
}

// Side events: both choices always have a downside.
let elapsedGlobal = 0;
const eventState = { nextAt: 24, def: null, timeLeft: 0, lastId: '' };
let stinkAcc = 0;

function tiltShelf(on) {
  workshopShelf.rotation.z = on ? 0.16 : 0;
}

function triggerEvent() {
  const candidates = EVENTS.filter((e) => e.id !== eventState.lastId);
  const def = candidates[Math.floor(Math.random() * candidates.length)];
  eventState.def = def;
  eventState.lastId = def.id;
  eventState.timeLeft = 25;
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
  const def = eventState.def;
  if (!def) return;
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
  applyEffects(fx);
  S.eventsDone += 1;
  eventState.def = null;
  eventState.nextAt = elapsedGlobal + 45 + Math.random() * 35;
  $('eventCard').hidden = true;
  eventMarker.visible = false;
  toast(result, kind);
  saveState();
  updateHUD();
}

function updateEvents(dt) {
  if (!eventState.def) {
    if (elapsedGlobal >= eventState.nextAt) triggerEvent();
    return;
  }
  eventState.timeLeft -= dt;
  const pct = Math.max(0, (eventState.timeLeft / 25) * 100);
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
// Input: keyboard, touch joystick and interact button
const keys = new Set();
window.addEventListener('keydown', (e) => {
  if (e.code.startsWith('Arrow')) e.preventDefault();
  keys.add(e.code);
  if (e.code === 'KeyE' && !e.repeat) playerInteract();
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
  viewYaw -= dx * 0.0045;
  viewPitch = Math.max(-1.1, Math.min(1.1, viewPitch - dy * 0.0035));
});
const lookEnd = (e) => { if (look.id === e.pointerId) look.id = null; };
container.addEventListener('pointerup', lookEnd);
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
    bobPhase += dt * 9.5;
    resolveObstacles();
  }
  bobAmp += ((moving ? 1 : 0) - bobAmp) * Math.min(1, dt * 8);
  player.rotation.y = viewYaw;
  const maxZ = Math.abs(player.position.x) < 2.1 ? 9.6 : 7.5;
  player.position.x = Math.max(-13.4, Math.min(13.4, player.position.x));
  player.position.z = Math.max(-7.4, Math.min(maxZ, player.position.z));
  animateActor(player, dt, moving);
}
// Camera, main loop and init. First person: eye at the player head.
function updateCamera(dt) {
  const eyeY = FLOOR_Y + 1.62 + Math.sin(bobPhase) * 0.045 * bobAmp;
  camera.position.set(player.position.x, eyeY, player.position.z);
  const cp = Math.cos(viewPitch);
  camera.lookAt(
    player.position.x + Math.sin(viewYaw) * cp,
    eyeY + Math.sin(viewPitch),
    player.position.z + Math.cos(viewYaw) * cp
  );
}

window.addEventListener('resize', () => {
  camera.aspect = window.innerWidth / window.innerHeight;
  camera.updateProjectionMatrix();
  if (renderer) renderer.setSize(window.innerWidth, window.innerHeight);
});

const clock = new THREE.Clock();
let saveTimer = 0;
let firstFrame = true;

function animate() {
  requestAnimationFrame(animate);
  const dt = Math.min(0.05, clock.getDelta());
  elapsedGlobal += dt;
  updatePlayer(dt);
  updateResident(dt, elapsedGlobal);
  updateAutomations(dt);
  updateChannel(dt);
  updateProduction(dt);
  updateEvents(dt);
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
  updateCamera(dt);
  updateHUD();

  saveTimer += dt;
  if (saveTimer >= 6) {
    saveTimer = 0;
    saveState();
  }
  if (renderer) renderer.render(scene, camera);
  if (firstFrame) {
    firstFrame = false;
    $('loading').style.display = 'none';
  }
}

restoreSettledPeople();
updateBeds();
syncAutomations();
buildShop();
updateHUD();
saveState();
toast('Willkommen im Asylheim. Gleich kommt ein Bewohner am Eingang an.', 'gold');
if (!webglAvailable) {
  toast('Hinweis: 3D-Grafik fehlt in diesem Browser (WebGL). Steuerung und Spiel laufen trotzdem.', 'bad');
}
animate();


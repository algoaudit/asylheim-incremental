"use strict";
// Asylheim RenderWare-Werkzeug: Plan (PS2-Koordinaten, y = -Web-z),
// Elemente ziehen/per Tastatur bewegen, Textur/Muster waehlen,
// Modellmasse aendern, Szene an den lokalen Server speichern.
const $ = (id) => document.getElementById(id);
const PATTERNS = ["Einfach", "Karo", "Streifen", "Bretter", "Stein", "Rauten"];
const DEFAULTS = [
  {id:"boden",name:"Boden",x:0,y:0,z0:-0.16,w:28.4,d:16.4,h:0.16,r:185,g:176,b:155,r2:150,g2:140,b2:120,pattern:0},
  {id:"schlaf",name:"Schlafzimmer",x:-8.5,y:4,z0:0,w:11,d:7,h:0.05,r:147,g:164,b:135,r2:110,g2:130,b2:100,pattern:0},
  {id:"kueche",name:"Küche",x:8.5,y:4.5,z0:0,w:9,d:6,h:0.07,r:217,g:164,b:65,r2:180,g2:130,b2:45,pattern:0},
  {id:"duschen",name:"Duschen",x:11,y:0.5,z0:0,w:6,d:8,h:0.09,r:159,g:198,b:201,r2:120,g2:165,b2:170,pattern:0},
  {id:"beratung",name:"Beratung",x:9,y:-4.5,z0:0,w:8,d:6,h:0.11,r:168,g:184,b:160,r2:130,g2:150,b2:125,pattern:0},
  {id:"polizei",name:"Polizeibüro",x:-11,y:-5,z0:0,w:6,d:6,h:0.13,r:176,g:141,b:122,r2:140,g2:110,b2:95,pattern:0},
  {id:"eingang",name:"Eingang",x:0,y:-7.5,z0:0,w:4.4,d:1.2,h:0.04,r:199,g:186,b:150,r2:160,g2:150,b2:125,pattern:4},
  {id:"anmeldung",name:"Anmeldung",x:-8,y:-4.5,z0:0,w:6,d:4,h:0.15,r:150,g:170,b:160,r2:110,g2:135,b2:125,pattern:0},
  {id:"warten",name:"Warten",x:-1.5,y:-5.9,z0:0,w:8,d:2,h:0.17,r:165,g:175,b:190,r2:125,g2:135,b2:155,pattern:2},
  {id:"werkstatt",name:"Werkstatt",x:0.8,y:6,z0:0,w:5,d:3.4,h:0.19,r:178,g:140,b:95,r2:140,g2:105,b2:70,pattern:3},
];
// Stationen aus src/main.js (Web z -> PS2 y = -z), nur Anzeige.
const STATIONS = [
  ["Anmeldung",-8,-4.5],["Schlafzimmer",-8,4],["Küche",8,4.5],["Duschen",11,0.5],
  ["Beratung",9,-4.5],["Polizei",-11,-5],["Werkstatt",0,6],["Eingang",0,-7.5],
];
let elements = structuredClone(DEFAULTS);
let sel = 1; // Schlafzimmer als Start
const plan = $("plan"), ctx = plan.getContext("2d");
const WORLD = {x0: -17, x1: 17, y0: -11, y1: 11};
const px = (x) => (x - WORLD.x0) / (WORLD.x1 - WORLD.x0) * plan.width;
const py = (y) => (WORLD.y1 - y) / (WORLD.y1 - WORLD.y0) * plan.height;
const unpx = (cx) => WORLD.x0 + (cx / plan.width) * (WORLD.x1 - WORLD.x0);
const unpy = (cy) => WORLD.y1 - (cy / plan.height) * (WORLD.y1 - WORLD.y0);
const snap = (v) => Math.round(v * 10) / 10;
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const col = (e, k) => `rgb(${e[k==="A"?"r":"r2"]},${e[k==="A"?"g":"g2"]},${e[k==="A"?"b":"b2"]})`;
const hex = (r, g, b) => "#" + [r, g, b].map((v) => v.toString(16).padStart(2, "0")).join("");
const unhex = (h) => [1, 3, 5].map((i) => parseInt(h.slice(i, i + 2), 16));

// Muss zur Musterlogik in main_ps2.cpp (emitCpuBox) passen.
function patternAlt(p, i, j) {
  switch (p) {
    case 1: return (i + j) % 2 === 1;                    // Karo
    case 2: return j % 2 === 1;                          // Streifen
    case 3: return j % 3 === 0;                          // Bretter
    case 4: return ((i * 7 + j * 13) % 11) < 3;          // Stein
    case 5: return (i + j) % 2 === 0 && i % 3 === 0;     // Rauten
    default: return false;
  }
}
function drawPattern(c, x, y, w, d, e, cell) {
  for (let j = 0; j * cell < d; j++) for (let i = 0; i * cell < w; i++) {
    c.fillStyle = patternAlt(e.pattern, i, j) ? col(e, "B") : col(e, "A");
    c.fillRect(x + i * cell, y + j * cell, Math.min(cell, w - i * cell), Math.min(cell, d - j * cell));
  }
}
function drawPlan() {
  ctx.clearRect(0, 0, plan.width, plan.height);
  // Hall 28.4 x 16.4 (Web-Mass), Wandlinie.
  ctx.strokeStyle = "#cfc8b0"; ctx.lineWidth = 3;
  ctx.strokeRect(px(-14.2), py(8.2), px(14.2) - px(-14.2), py(-8.2) - py(8.2));
  elements.forEach((e, idx) => {
    const x = px(e.x - e.w / 2), y = py(e.y + e.d / 2);
    const w = px(e.x + e.w / 2) - x, h = py(e.y - e.d / 2) - y;
    ctx.fillStyle = col(e, "A"); ctx.fillRect(x, y, w, h);
    if (e.pattern > 0) { ctx.save(); ctx.beginPath(); ctx.rect(x, y, w, h); ctx.clip();
      drawPattern(ctx, x, y, w, h, e, 18); ctx.restore(); }
    ctx.strokeStyle = idx === sel ? "#e0a100" : "rgba(0,0,0,.45)";
    ctx.lineWidth = idx === sel ? 3 : 1; ctx.strokeRect(x, y, w, h);
    ctx.fillStyle = "rgba(255,255,255,.9)"; ctx.font = "12px system-ui";
    ctx.fillText(e.name, x + 4, y + 15);
  });
  ctx.strokeStyle = "#f2b705"; ctx.fillStyle = "#f2b705"; ctx.lineWidth = 2;
  for (const [name, x, y] of STATIONS) {
    ctx.beginPath(); ctx.moveTo(px(x) - 6, py(y)); ctx.lineTo(px(x) + 6, py(y));
    ctx.moveTo(px(x), py(y) - 6); ctx.lineTo(px(x), py(y) + 6); ctx.stroke();
    ctx.font = "10px system-ui"; ctx.fillText(name, px(x) + 8, py(y) + 3);
  }
  ctx.fillStyle = "#cfc8b0"; ctx.font = "12px system-ui";
  ctx.fillText("N ↑", px(-16.5), py(10.4));
}
function drawPreview() {
  const c = $("preview").getContext("2d"), e = elements[sel];
  c.fillStyle = col(e, "A"); c.fillRect(0, 0, 120, 120);
  if (e.pattern > 0) drawPattern(c, 0, 0, 120, 120, e, 15);
}
function syncPanel() {
  const e = elements[sel];
  $("selName").textContent = e.name;
  $("inX").value = e.x.toFixed(1); $("inY").value = e.y.toFixed(1);
  $("inW").value = e.w; $("inD").value = e.d; $("inH").value = e.h;
  $("vW").textContent = (+e.w).toFixed(1) + " m";
  $("vD").textContent = (+e.d).toFixed(1) + " m";
  $("vH").textContent = (+e.h).toFixed(2) + " m";
  $("inPattern").value = e.pattern;
  $("inA").value = hex(e.r, e.g, e.b); $("inB").value = hex(e.r2, e.g2, e.b2);
  [...$("elements").children].forEach((b, i) => b.classList.toggle("sel", i === sel));
  drawPlan(); drawPreview();
}
function select(i) { sel = i; syncPanel(); }
function moveSel(dx, dy) {
  const e = elements[sel];
  e.x = clamp(snap(e.x + dx), -20, 20); e.y = clamp(snap(e.y + dy), -14, 14);
  syncPanel();
}
function setStatus(t) { $("status").textContent = t; }

elements.forEach((e, i) => {
  const b = document.createElement("button");
  b.textContent = e.name; b.onclick = () => select(i);
  $("elements").appendChild(b);
});
$("inX").onchange = (ev) => { elements[sel].x = clamp(snap(+ev.target.value || 0), -20, 20); syncPanel(); };
$("inY").onchange = (ev) => { elements[sel].y = clamp(snap(+ev.target.value || 0), -14, 14); syncPanel(); };
$("inW").oninput = (ev) => { elements[sel].w = +ev.target.value; syncPanel(); };
$("inD").oninput = (ev) => { elements[sel].d = +ev.target.value; syncPanel(); };
$("inH").oninput = (ev) => { elements[sel].h = +ev.target.value; syncPanel(); };
$("inPattern").onchange = (ev) => { elements[sel].pattern = +ev.target.value; syncPanel(); };
$("inA").oninput = (ev) => { [elements[sel].r, elements[sel].g, elements[sel].b] = unhex(ev.target.value); syncPanel(); };
$("inB").oninput = (ev) => { [elements[sel].r2, elements[sel].g2, elements[sel].b2] = unhex(ev.target.value); syncPanel(); };

let dragging = null;
plan.addEventListener("pointerdown", (ev) => {
  const r = plan.getBoundingClientRect();
  const x = unpx((ev.clientX - r.left) * plan.width / r.width);
  const y = unpy((ev.clientY - r.top) * plan.height / r.height);
  for (let i = elements.length - 1; i >= 0; i--) {
    const e = elements[i];
    if (Math.abs(x - e.x) <= e.w / 2 && Math.abs(y - e.y) <= e.d / 2) {
      select(i); dragging = {dx: x - e.x, dy: y - e.y};
      plan.setPointerCapture(ev.pointerId); return;
    }
  }
});
plan.addEventListener("pointermove", (ev) => {
  if (!dragging) return;
  const r = plan.getBoundingClientRect();
  const x = unpx((ev.clientX - r.left) * plan.width / r.width);
  const y = unpy((ev.clientY - r.top) * plan.height / r.height);
  const e = elements[sel];
  e.x = clamp(snap(x - dragging.dx), -20, 20);
  e.y = clamp(snap(y - dragging.dy), -14, 14);
  syncPanel();
});
plan.addEventListener("pointerup", () => { dragging = null; });

document.addEventListener("keydown", (ev) => {
  if (/INPUT|SELECT|TEXTAREA/.test(ev.target.tagName)) return;
  const s = ev.shiftKey ? 0.5 : 0.1;
  const k = ev.key.toLowerCase();
  if (k === "w" || ev.key === "ArrowUp") { moveSel(0, s); ev.preventDefault(); }
  else if (k === "s" || ev.key === "ArrowDown") { moveSel(0, -s); ev.preventDefault(); }
  else if (k === "a" || ev.key === "ArrowLeft") { moveSel(-s, 0); ev.preventDefault(); }
  else if (k === "d" || ev.key === "ArrowRight") { moveSel(s, 0); ev.preventDefault(); }
});

async function postScene() {
  const res = await fetch("/api/scene", {method: "POST",
    headers: {"Content-Type": "application/json"},
    body: JSON.stringify({elements})});
  const data = await res.json().catch(() => ({}));
  if (!res.ok || data.ok === false) throw new Error(data.error || ("HTTP " + res.status));
  return data;
}
$("btnSave").onclick = async () => {
  try { const d = await postScene(); setStatus(d.message || "Gespeichert."); }
  catch (e) { setStatus("Speichern fehlgeschlagen (" + e.message + "). Werkzeug-Server gestartet? (gui_server.py)"); }
};
$("btnReset").onclick = async () => {
  elements = structuredClone(DEFAULTS); select(1);
  try { const d = await postScene(); setStatus("Zurückgesetzt und gespeichert. " + (d.message || "")); }
  catch (e) { setStatus("Zurückgesetzt (nur Anzeige). Speichern fehlgeschlagen: " + e.message); }
};
$("btnJson").onclick = () => {
  const blob = new Blob([JSON.stringify({elements}, null, 2)], {type: "application/json"});
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob); a.download = "scene.json"; a.click();
  URL.revokeObjectURL(a.href);
};

(async () => {
  try {
    const res = await fetch("/api/scene");
    if (res.ok) { elements = (await res.json()).elements; setStatus("Szene geladen. Element klicken, ziehen oder WASD zum Bewegen."); }
    else setStatus("Standard-Szene angezeigt. Zum Speichern gui_server.py starten.");
  } catch { setStatus("Standard-Szene angezeigt (Datei-Modus). Zum Speichern gui_server.py starten."); }
  select(1);
})();

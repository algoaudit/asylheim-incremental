"use strict";
// Live-Dashboard: Die Startansicht steht dauerhaft als Standardbild und
// aktualisiert sich nur im Platz (frisches Bild erst vorladen, dann
// einsetzen – kein Flackern, kein Neuaufbau). Es gibt KEIN automatisches
// Durchklicken und KEIN Seitenneuladen: Die Ansicht waehlt der Besucher
// von Hand (Knöpfe oben, Pfeiltasten nur bei Fokus ausserhalb von
// Eingabefeldern), die Daten kommen frisch vom Server und werden nur
// im Platz ersetzt (unveraenderte Abschnitte werden nicht neu gebaut).
// Daten: /api/dashboard (Aufgaben, Fortschritt, Texturen roh, Dorf,
//        Audio, Artefakte, System), /api/system, /api/screenshots,
//        /api/shot, /api/scene (Raumplan), /api/status (Live-Weiche),
//        /api/emulator.png (Fensterbild), HLS ueber /api/live/.
const $ = (id) => document.getElementById(id);
const PATTERNS = ["Einfach", "Karo", "Streifen", "Bretter", "Stein", "Rauten"];
const STATIONS = [
  ["Anmeldung",-8,-4.5],["Schlafzimmer",-8,4],["Küche",8,4.5],["Duschen",11,0.5],
  ["Beratung",9,-4.5],["Polizei",-11,-5],["Werkstatt",0,6],["Eingang",0,-7.5],["Synagoge",9.5,-9.9],
];
const tafeln = [...document.querySelectorAll(".tafel")];
const knöpfe = [...document.querySelectorAll("nav.auswahl button")];
let aktuell = 0; // Standard: Start mit Live-Bild (erste Tafel)
function zeige(i) {
  aktuell = (i + tafeln.length) % tafeln.length;
  tafeln.forEach((s, n) => s.classList.toggle("aktiv", n === aktuell));
  knöpfe.forEach((b, n) => b.classList.toggle("an", n === aktuell));
  $("titel").textContent = tafeln[aktuell].dataset.titel;
  if (aktuell === 0) ladeEmulatorBild(true);
  if (aktuell === 7 && !shotCache.length) ladeScreenshots();
  if (aktuell === 9 && !qaVersucht) ladeQaProofs();
  if (aktuell === 9 && !ps2Versucht) ladePs2Module();
  if (aktuell === 9 && !propVersucht) ladeProportions();
}
knöpfe.forEach((b) => b.addEventListener("click", () => zeige(+b.dataset.tab)));
document.addEventListener("keydown", (ev) => {
  const t = ev.target;
  // In Eingabefeldern, Auswahl, Galerie und Dialog nie die Ansicht wechseln.
  if (t && (t.tagName === "INPUT" || t.tagName === "SELECT" ||
      t.tagName === "TEXTAREA" || t.isContentEditable)) return;
  if (t && t.closest && t.closest("#galerieGrid, dialog")) return;
  if (ev.key === " " && t && t.tagName === "BUTTON") return;
  if (ev.key === "ArrowRight" || ev.key === " ") { zeige(aktuell + 1); ev.preventDefault(); }
  if (ev.key === "ArrowLeft") zeige(aktuell - 1);
});

const esc = (s) => String(s == null ? "" : s).replace(/[&<>"']/g, (c) =>
  ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
function zahl(n) {
  if (n == null) return "–";
  return String(n).replace(".", ",");
}
function bytesFmt(b) {
  if (b == null) return "nicht vorhanden";
  if (b >= 1073741824) return zahl((b / 1073741824).toFixed(2)) + " GB";
  if (b >= 1048576) return zahl((b / 1048576).toFixed(2)) + " MB";
  if (b >= 1024) return zahl((b / 1024).toFixed(1)) + " KB";
  return b + " Bytes";
}
function standFmt(s) {
  if (!s) return "–";
  return esc(String(s).replace("T", " ").replace("Z", " UTC"));
}
function alterFmt(s) {
  if (s == null) return "–";
  if (s < 90) return abschaltText(s) + " s";
  return abschaltText(Math.floor(s / 60)) + " Min";
}
function abschaltText(n) { return zahl(n); }
function karteHtml(titel, html, badgeHtml) {
  return `<div class="karte"><h3>${esc(titel)}${badgeHtml || ""}</h3><p>${html}</p></div>`;
}

// Nur ersetzen, wenn sich der Inhalt wirklich geaendert hat (kein Flackern).
const sigs = {};
function setHtml(id, key, html) {
  const el = $(id);
  if (!el) return;
  if (sigs[key] === html) return;
  sigs[key] = html;
  el.innerHTML = html;
}
function chip(status, n) {
  const cls = status === "nicht gestartet" ? "nicht-gestartet" : status;
  const label = status === "nicht gestartet" ? "Nicht gestartet" : status;
  const cap = label.charAt(0).toUpperCase() + label.slice(1);
  return `<span class="chip ${esc(cls)}">${esc(cap)}: ${esc(n)}</span>`;
}
function chipsHtml(zaehlung) {
  return ["erledigt", "laufend", "blockiert", "nicht gestartet"]
    .map((s) => chip(s, zaehlung[s] || 0)).join("");
}

// ---------------- Raumplan (wie bisher) ----------------
const plan = $("plan"), ctx = plan.getContext("2d");
const WORLD = {x0: -17, x1: 17, y0: -11, y1: 11};
const px = (x) => (x - WORLD.x0) / (WORLD.x1 - WORLD.x0) * plan.width;
const py = (y) => (WORLD.y1 - y) / (WORLD.y1 - WORLD.y0) * plan.height;
const col = (e, k) => `rgb(${e[k==="A"?"r":"r2"]},${e[k==="A"?"g":"g2"]},${e[k==="A"?"b":"b2"]})`;
function patternAlt(p, i, j) {
  switch (p) {
    case 1: return (i + j) % 2 === 1;
    case 2: return j % 2 === 1;
    case 3: return j % 3 === 0;
    case 4: return ((i * 7 + j * 13) % 11) < 3;
    case 5: return (i + j) % 2 === 0 && i % 3 === 0;
    default: return false;
  }
}
function drawPlan(elements) {
  ctx.clearRect(0, 0, plan.width, plan.height);
  ctx.strokeStyle = "#cfc8b0"; ctx.lineWidth = 4;
  ctx.strokeRect(px(-14.2), py(8.2), px(14.2) - px(-14.2), py(-8.2) - py(8.2));
  elements.forEach((e) => {
    const x = px(e.x - e.w / 2), y = py(e.y + e.d / 2);
    const w = px(e.x + e.w / 2) - x, h = py(e.y - e.d / 2) - y;
    ctx.fillStyle = col(e, "A"); ctx.fillRect(x, y, w, h);
    if (e.pattern > 0) {
      ctx.save(); ctx.beginPath(); ctx.rect(x, y, w, h); ctx.clip();
      const cell = 22;
      for (let j = 0; j * cell < h; j++) for (let i = 0; i * cell < w; i++) {
        ctx.fillStyle = patternAlt(e.pattern, i, j) ? col(e, "B") : col(e, "A");
        ctx.fillRect(x + i * cell, y + j * cell, cell, cell);
      }
      ctx.restore();
    }
    ctx.strokeStyle = "rgba(0,0,0,.5)"; ctx.lineWidth = 1.5;
    ctx.strokeRect(x, y, w, h);
    ctx.fillStyle = "rgba(255,255,255,.92)"; ctx.font = "15px system-ui";
    ctx.fillText(e.name, x + 6, y + 20);
  });
  ctx.strokeStyle = "#f2b705"; ctx.fillStyle = "#f2b705"; ctx.lineWidth = 2.5;
  for (const [name, x, y] of STATIONS) {
    ctx.beginPath(); ctx.moveTo(px(x) - 7, py(y)); ctx.lineTo(px(x) + 7, py(y));
    ctx.moveTo(px(x), py(y) - 7); ctx.lineTo(px(x), py(y) + 7); ctx.stroke();
    ctx.font = "13px system-ui"; ctx.fillText(name, px(x) + 10, py(y) + 4);
  }
  ctx.fillStyle = "#cfc8b0"; ctx.font = "15px system-ui";
  ctx.fillText("N ↑", px(-16.6), py(10.4));
}
function ladeSzene() {
  fetch("/api/scene").then((r) => r.json()).then((d) => {
    drawPlan(d.elements || []);
  }).catch(() => { /* Plan bleibt stehen; Dashboard meldet Fehler unten */ });
}

// ---------------- Artefakte, System, Aufgaben-Filter ----------------
let dashCache = null;
let sysCache = null;
let rendererText = "";
let aufgabenStatus = "alle";
let aufgabenSucheText = "";
function artefaktBadge(x) {
  if (!x.vorhanden) return ` <span class="badge fehlt">Fehlt</span>`;
  if (x.aelter_als_elf === true) return ` <span class="badge warn">Älter als ELF</span>`;
  if (x.aelter_als_elf === false) return ` <span class="badge live">Aktuell zur ELF</span>`;
  return ` <span class="badge">Vorhanden</span>`;
}
const DLKIND = {"poc_ps2.iso": "iso", "poc_ps2.chd": "chd",
                "poc_ps2.elf": "elf", "poc_ps2.zip": "zip"};
function dlKind(x) { return x.kind || DLKIND[x.datei] || ""; }
function dlUrl(x) { return x.download_url || (dlKind(x) ? "/api/download/" + dlKind(x) : ""); }
function shaHtml(x) {
  if (!x.sha256) return "";
  const s = String(x.sha256);
  return `<br><span class="klein sha">SHA-256: <code title="${esc(s)}">${esc(s.slice(0, 16))}…${esc(s.slice(-8))}</code></span>`;
}
function dlButton(x, gross) {
  const url = dlUrl(x);
  if (!x.vorhanden || !url) return "";
  const ext = (x.datei.split(".").pop() || "").toUpperCase();
  return `<br><a class="dlbtn${gross ? " gross" : ""}" href="${esc(url)}" download>` +
    `Herunterladen (${esc(ext)})</a>`;
}
function artefaktKarte(x) {
  if (!x.vorhanden) {
    return karteHtml(x.name, `${esc(x.datei)}: noch nicht vorhanden.`, artefaktBadge(x));
  }
  let extra = "";
  if (x.aelter_als_elf === true) {
    extra = `<br><strong>Warnung:</strong> Diese Datei ist älter als die aktuelle ELF – neu bauen.`;
  }
  return karteHtml(x.name,
    `<span class="wert">${bytesFmt(x.bytes)}</span><br>${esc(x.datei)} · Stand ${standFmt(x.stand)}${extra}${shaHtml(x)}${dlButton(x, false)}`,
    artefaktBadge(x));
}
function renderDownloadHub(artefakte) {
  const byKind = {};
  (artefakte || []).forEach((x) => { byKind[dlKind(x)] = x; });
  const iso = byKind.iso;
  const neben = ["chd", "elf", "zip"].map((k) => byKind[k]).filter(Boolean);
  let html = "";
  if (iso) {
    const frisch = iso.aelter_als_elf === false
      ? `<span class="badge live">Aktuell zur ELF</span>`
      : iso.aelter_als_elf === true
        ? `<span class="badge warn">Älter als ELF – neu bauen</span>`
        : iso.vorhanden ? `<span class="badge">Vorhanden</span>`
                        : `<span class="badge fehlt">Fehlt</span>`;
    html += `<div class="karte dlhub-karte"><h3>Neueste PS2-ISO herunterladen ${frisch}</h3><p>` +
      (iso.vorhanden
        ? `<span class="wert">${bytesFmt(iso.bytes)}</span><br>${esc(iso.datei)} · Stand ${standFmt(iso.stand)}${shaHtml(iso)}${dlButton(iso, true)}`
        : `${esc(iso.datei)}: noch nicht vorhanden. Erst im Studio bauen.`) +
      `</p></div>`;
  }
  html += `<div class="karten dlneben">` + neben.map((x) =>
    karteHtml(x.name,
      (x.vorhanden
        ? `${bytesFmt(x.bytes)}<br><span class="klein">${esc(x.datei)} · Stand ${standFmt(x.stand)}</span>${shaHtml(x)}${dlButton(x, false)}`
        : `${esc(x.datei)}: noch nicht vorhanden.`),
      artefaktBadge(x))).join("") + `</div>`;
  setHtml("downloadHub", "dlhub", html);
}
function prozentVon(teil, gesamt) {
  if (teil == null || gesamt == null || !gesamt) return null;
  return Math.round(teil * 1000 / gesamt) / 10;
}
function platteKarte(titel, p) {
  if (!p || p.gesamt_bytes == null) {
    return karteHtml(titel, "Nicht lesbar.");
  }
  const pct = prozentVon(p.belegt_bytes, p.gesamt_bytes);
  const cls = pct != null && pct >= 90 ? "voll" : "";
  return karteHtml(titel,
    `<span class="wert">${bytesFmt(p.frei_bytes)} frei</span><br>` +
    `${bytesFmt(p.gesamt_bytes)} gesamt · ${zahl(pct)} % belegt` +
    `<div class="sysbalken"><div class="${cls}" style="width:${zahl(pct)}%"></div></div>`);
}
function renderSystem(s, renderer) {
  if (s) sysCache = s;
  if (renderer) rendererText = renderer;
  const d = sysCache;
  if (!d && !rendererText) return;
  let html = karteHtml("Grafik-Host (GPU-Frage)",
    rendererText ? esc(rendererText) : "Wird geladen …");
  if (d) {
    if (d.cpu_last && d.cpu_last.length) {
      html += karteHtml("CPU-Last (VPS)",
        `<span class="wert">${zahl(d.cpu_last[0])}</span><br>` +
        `1 Min · 5 Min: ${zahl(d.cpu_last[1])} · 15 Min: ${zahl(d.cpu_last[2])}` +
        (d.cpu_anzahl ? `<br><span class="klein">${esc(d.cpu_anzahl)} Kerne</span>` : ""));
    } else {
      html += karteHtml("CPU-Last (VPS)", "Nicht lesbar.");
    }
    if (d.ram_gesamt_bytes != null) {
      const belegt = d.ram_gesamt_bytes - (d.ram_verfuegbar_bytes || 0);
      html += karteHtml("Arbeitsspeicher (VPS)",
        `<span class="wert">${bytesFmt(d.ram_verfuegbar_bytes)} verfügbar</span><br>` +
        `${bytesFmt(d.ram_gesamt_bytes)} gesamt · ${zahl(prozentVon(belegt, d.ram_gesamt_bytes))} % belegt`);
    } else {
      html += karteHtml("Arbeitsspeicher (VPS)", "Nicht lesbar.");
    }
    html += platteKarte("Platte / (VPS)", d.platte_root);
    html += platteKarte("Platte /tmp (VPS)", d.platte_tmp);
    if (d.uptime_sekunden != null) {
      const tage = Math.floor(d.uptime_sekunden / 86400);
      const std = Math.floor((d.uptime_sekunden % 86400) / 3600);
      html += karteHtml("Serverlaufzeit (VPS)",
        `<span class="wert">${tage} Tage, ${std} Std.</span><br>` +
        `<span class="klein">Systemstand ${standFmt(d.zeit_utc)}</span>`);
    }
  }
  setHtml("systemKarten", "sys", html);
}
function renderAufgaben() {
  const a = (dashCache && dashCache.auftragsstand) || {};
  const aufgaben = a.aufgaben || [];
  const q = aufgabenSucheText.trim().toLowerCase();
  const gefiltert = aufgaben.filter((x) => {
    if (aufgabenStatus !== "alle" && x.status !== aufgabenStatus) return false;
    if (!q) return true;
    return (x.titel + " " + (x.text || "") + " " + x.abschnitt).toLowerCase().includes(q);
  });
  const statusLabel = { erledigt: "Erledigt", laufend: "Laufend",
                        blockiert: "Blockiert", "nicht gestartet": "Offen" };
  const html = gefiltert.length ? gefiltert.map((x) => {
    const cls = x.status === "nicht gestartet" ? "nicht-gestartet" : x.status;
    const badge = x.aktuell
      ? `<span class="badge aktuell">Gerade laufend</span>`
      : `<span class="badge">${esc(statusLabel[x.status] || x.status)}</span>`;
    return `<article class="aufgabe ${esc(cls)}${x.aktuell ? " aktuell" : ""}">` +
      `<h3><span>${esc(x.titel)}</span>${badge}</h3>` +
      (x.text ? `<p>${esc(x.text)}</p>` : "") +
      `<p class="meta">Status: ${esc(statusLabel[x.status] || x.status)} · Abschnitt: ${esc(x.abschnitt)}` +
      (x.vermerk ? ` · ${esc(x.vermerk)}` : "") + `</p></article>`;
  }).join("") : "<p class='zeile'>Keine Aufgabe passt gerade zu Suche und Filter.</p>";
  if (sigs.al !== html) {
    sigs.al = html;
    const liste = $("aufgabenListe");
    if (liste) liste.innerHTML = html;
  }
  const zahlEl = $("aufgabenZahl");
  if (zahlEl) zahlEl.textContent =
    gefiltert.length + " von " + aufgaben.length + " Aufgaben sichtbar";
}
$("aufgabenSuche").addEventListener("input", (ev) => {
  aufgabenSucheText = ev.target.value;
  renderAufgaben();
});
$("aufgabenFilter").addEventListener("click", (ev) => {
  const b = ev.target.closest("button[data-filter]");
  if (!b) return;
  aufgabenStatus = b.dataset.filter;
  document.querySelectorAll("#aufgabenFilter button").forEach((x) =>
    x.classList.toggle("an", x === b));
  renderAufgaben();
});

// ---------------- Engine-Telemetrie (live aus den Engine-Dateien) ----------------
function engineBadge(text, ok) {
  return `<span class="badge ${ok ? "live" : "fehlt"}">${esc(text)}</span>`;
}
function engineQuelle(q) {
  if (!q) return "";
  return `<br><span class="klein">${esc(q.datei)} · ${bytesFmt(q.bytes)} · Stand ${standFmt(q.stand)}</span>`;
}
function renderEngine(et) {
  const turbo = et.render_turbo || {};
  const audio = et.audio_cache || {};
  const schrift = et.schrift || {};
  const modelle = et.modelle_3d || {};
  const stimme = et.stimme_de || {};
  const tempo = et.spieltempo || {};
  const mixer = et.mixer_8kanal || {};
  const cop0 = et.cop0_budget || {};
  const welt = et.welt_zahlen || {};
  const badges = [
    engineBadge(turbo.vorhanden
      ? `50 FPS Render-Turbo · ${(turbo.flags || []).join(" ")}`
      : "Render-Turbo nicht erkannt", turbo.vorhanden),
    engineBadge(audio.vorhanden
      ? `Audio-Cache · ${zahl(audio.lut_eintraege)}er-LUT`
      : "Audio-Cache nicht erkannt", audio.vorhanden),
    engineBadge(schrift.vorhanden
      ? `Glass-HUD-Schrift · Atlas ${esc(schrift.atlas || "?")}`
      : "HUD-Schrift nicht erkannt", schrift.vorhanden),
    engineBadge(modelle.vorhanden
      ? `${esc(modelle.anzahl || 0)} Hero-3D-Modelle · ${zahl(modelle.dreiecke_gesamt)} Dreiecke`
      : "3D-Modelle nicht erkannt", modelle.vorhanden),
    engineBadge(stimme.vorhanden
      ? `de-DE Stimme · ${zahl(stimme.samples)} Samples`
      : "de-DE Stimme nicht erkannt", stimme.vorhanden),
    engineBadge(tempo.vorhanden
      ? `Tempo: Tag ${zahl(tempo.tag_dauer_sek)} s · Woche ${zahl(tempo.steuer_woche_sek)} s · Ziel ${zahl(tempo.ziel_dauer_sek)} s`
      : "Spieltempo nicht gelesen", tempo.vorhanden),
    engineBadge(mixer.vorhanden
      ? "8-Kanal-Mixer · Musik + Sprache + 6 SFX"
      : "8-Kanal-Mixer nicht erkannt", mixer.vorhanden),
    engineBadge(cop0.vorhanden
      ? `COP0 · 50 FPS · 20 ms Budget · ${zahl(cop0.ticks_pro_ms)} Ticks/ms`
      : "COP0-Budget nicht erkannt", cop0.vorhanden),
    engineBadge(welt.vorhanden
      ? `${esc(welt.dorf_gebaeude || 0)} Hesepe-Gebäude · ${esc(welt.hallenzonen || 0)} Hallenzonen · ${esc(welt.modelle_3d || 0)} Modelle`
      : "Welt-Zahlen nicht gelesen", welt.vorhanden),
  ].join("");
  setHtml("engineBadges", "eb", badges);
  let html = karteHtml("Render-Turbo (50 FPS-Ziel)",
    esc(turbo.detail || "Noch keine Telemetrie-Daten vom Server.") +
    engineQuelle(turbo.quelle),
    engineBadge(turbo.vorhanden ? "Aktiv" : "Fehlt", turbo.vorhanden));
  html += karteHtml("Vorberechneter Audio-Cache",
    esc(audio.detail || "Noch keine Telemetrie-Daten vom Server.") +
    engineQuelle(audio.quelle),
    engineBadge(audio.vorhanden ? "Aktiv" : "Fehlt", audio.vorhanden));
  html += karteHtml("Glass-HUD-Schrift",
    esc(schrift.detail || "Noch keine Telemetrie-Daten vom Server.") +
    engineQuelle(schrift.quelle),
    engineBadge(schrift.vorhanden ? "Aktiv" : "Fehlt", schrift.vorhanden));
  html += karteHtml("Echte 3D-Modelle im Spiel",
    (modelle.vorhanden
      ? `<span class="wert">${esc(modelle.anzahl || 0)} Modelle</span><br>` +
        `${zahl(modelle.dreiecke_gesamt)} Dreiecke · ${zahl(modelle.ecken_gesamt)} Ecken gesamt<br>`
      : "") +
    esc(modelle.detail || "Noch keine Telemetrie-Daten vom Server.") +
    engineQuelle(modelle.quelle),
    engineBadge(modelle.vorhanden ? "Aktiv" : "Fehlt", modelle.vorhanden));
  html += karteHtml("Deutsche Telefon-Stimme (de-DE)",
    (stimme.vorhanden
      ? `<span class="wert">${zahl(stimme.dauer_sek)} Sekunden</span><br>` +
        `${zahl(stimme.samples)} Samples · ${bytesFmt(stimme.pcm_bytes)} PCM` +
        (stimme.stimme ? `<br><span class="klein">${esc(stimme.stimme)}</span>` : "") + "<br>"
      : "") +
    esc(stimme.detail || "Noch keine Telemetrie-Daten vom Server.") +
    engineQuelle(stimme.quelle),
    engineBadge(stimme.vorhanden ? "Aktiv" : "Fehlt", stimme.vorhanden));
  html += karteHtml("Spieltempo & Tagesuhr (scripts.lua)",
    (tempo.vorhanden
      ? `Voller Tag: <strong>${zahl(tempo.tag_dauer_sek)} s</strong><br>` +
        `Steuerwoche: <strong>${zahl(tempo.steuer_woche_sek)} s</strong> ` +
        `(Wochenlänge ${zahl(tempo.woche_sekunden)} s)<br>` +
        `Ziel-Verweildauer: <strong>${zahl(tempo.ziel_dauer_sek)} s</strong> mindestens<br>`
      : "") +
    esc(tempo.detail || "Noch keine Telemetrie-Daten vom Server."),
    engineBadge(tempo.vorhanden ? "Aktiv" : "Fehlt", tempo.vorhanden));
  html += karteHtml("8-Kanal-Mixer (Musik, Sprache, SFX)",
    (mixer.vorhanden
      ? `<span class="wert">8 Kanäle</span><br>` +
        `Musik/Bulli-Motor + de-DE-Sprache (Auto-Ducking) + bis zu 6 SFX.<br>`
      : "") +
    esc(mixer.detail || "Noch keine Telemetrie-Daten vom Server.") +
    engineQuelle(mixer.quelle),
    engineBadge(mixer.vorhanden ? "Aktiv" : "Fehlt", mixer.vorhanden));
  html += karteHtml("COP0-Taktung & 50-FPS-Budget",
    (cop0.vorhanden
      ? `<span class="wert">20 ms je Frame</span><br>` +
        `50 FPS-Ziel · ${zahl(cop0.ticks_pro_ms)} COP0-Ticks je ms · ` +
        `Tick-Profiler je Phase.<br>`
      : "") +
    esc(cop0.detail || "Noch keine Telemetrie-Daten vom Server.") +
    engineQuelle(cop0.quelle),
    engineBadge(cop0.vorhanden ? "Aktiv" : "Fehlt", cop0.vorhanden));
  html += karteHtml("Welt-Zahlen: Halle, Hesepe, Modelle",
    (welt.vorhanden
      ? `<span class="wert">${esc(welt.dorf_gebaeude || 0)} Gebäude</span><br>` +
        `${esc(welt.hallenzonen || 0)} Hallenzonen · ` +
        `${esc(welt.dorf_strassen || 0)} Straßenabschnitte · ` +
        `${esc(welt.modelle_3d || 0)} 3D-Modelle<br>`
      : "") +
    esc(welt.detail || "Noch keine Telemetrie-Daten vom Server.") +
    engineQuelle(welt.quelle),
    engineBadge(welt.vorhanden ? "Aktiv" : "Fehlt", welt.vorhanden));
  setHtml("engineTelemetrie", "et", html);
  setHtml("engineHinweis", "eh",
    esc(et.hinweis || "") +
    (et.zeit_utc ? ` Telemetrie-Stand ${standFmt(et.zeit_utc)}.` : ""));
}

// ---------------- Dashboard-Rendering (nur Ist-Werte) ----------------
function renderDashboard(d) {
  dashCache = d;
  const a = d.auftragsstand || {};
  const z = a.status_zaehlung || {};
  const aufgaben = a.aufgaben || [];
  const aktuellAufgaben = aufgaben.filter((x) => x.aktuell);
  setHtml("fortschrittProzent", "fp", `${zahl((+a.prozent || 0).toFixed(1))} %`);
  const balken = $("fortschrittBalken");
  if (balken) balken.style.width = `${Math.min(100, Math.max(0, +a.prozent || 0))}%`;
  setHtml("fortschrittBasis", "fb", esc(a.basis || "—"));
  setHtml("fortschrittZaehler", "fz",
    `${esc(a.erledigt || 0)} von ${esc(a.gesamt || 0)} Aufgaben erledigt` +
    (a.stand ? ` · Auftragsstand ${standFmt(a.stand)}` : ""));
  setHtml("fortschrittChips", "fc", chipsHtml(z));
  setHtml("aktuellVorschau", "av", aktuellAufgaben.length
    ? "<strong>Gerade wird gearbeitet an:</strong> " +
      aktuellAufgaben.map((x) => esc(x.titel)).join("; ") +
      " – markiert in der Aufgabenliste."
    : "Keine Aufgabe ist derzeit als laufend markiert.");
  // Artefakte prominent mit Veraltet-Warnung (ISO/CHD aelter als ELF).
  const pz = d.projektzahlen || {};
  const artefakte = pz.artefakte || [];
  setHtml("artefaktKarten", "art", artefakte.map(artefaktKarte).join(""));
  renderDownloadHub(artefakte);
  renderEngine(d.engine_telemetrie || {});
  if (d.system || pz.renderer) renderSystem(d.system || sysCache, pz.renderer);
  // Kernzahlen auf der Startansicht
  const verifyZahl = (a.verify_pass_zeilen || []).length;
  let kern = karteHtml("Testergebnisse (Auftragsstand)",
    `<span class="wert">${verifyZahl}× VERIFY_PASS</span><br>Meldungen im Auftragsstand, Details unter „Build, ISO &amp; Tests“.`);
  kern += karteHtml("Emulator-Bild",
    pz.emulator_bild && pz.emulator_bild.quelle === "live"
      ? `Live aus dem Emulator-Fenster, ${esc(pz.emulator_bild.alter_sekunden)} Sekunden alt.`
      : pz.emulator_bild && pz.emulator_bild.quelle === "standbild"
        ? "Standbild vom letzten Emulator-Lauf (kein Live-Bild aktiv)."
        : "Noch kein Emulator-Bild vorhanden.");
  kern += karteHtml("Werkzeuge auf dem Host",
    `${pz.pcsx2_vorhanden ? "PCSX2 vorhanden" : "Kein PCSX2 gefunden"} · ` +
    `${pz.chdman_vorhanden ? "chdman vorhanden" : "chdman fehlt (CHD-Neubau blockiert)"}`);
  setHtml("kernzahlen", "kern", kern);
  // Aufgabenliste mit laufender Filterung (Suche + Status)
  setHtml("aufgabenStand", "as",
    `Quelle: Auftragsstand, Stand ${standFmt(a.stand)}. Abschnitte – ` +
    Object.entries(a.abschnitt_zaehlung || {}).map(([k, v]) => `${esc(k)}: ${esc(v)}`).join(" · ") +
    `. Gesamtfortschritt: ${esc(a.erledigt || 0)} von ${esc(a.gesamt || 0)} = ${zahl((+a.prozent || 0).toFixed(1))} % (Grundlage unten auf der Startansicht).`);
  setHtml("aufgabenChips", "ac", chipsHtml(z));
  renderAufgaben();
  setHtml("protokollListe", "pl", (a.protokoll_neueste || []).map((p, i) =>
    karteHtml("Protokoll-Eintrag " + (i + 1), esc(p))).join(""));
  // Texturen und Muster (eigener Bereich, nur belegte Werte)
  const tx = d.texturen || {};
  setHtml("musterUebersicht", "mu", (tx.muster || []).map((m) => karteHtml(m.muster,
    `<span class="wert">${esc(m.anzahl)} Flächen</span><br>` +
    (m.zonen && m.zonen.length ? "Zonen: " + m.zonen.map(esc).join(", ") : "derzeit keine Fläche"))).join(""));
  setHtml("szeneHinweis", "sh", esc(d.szene_hinweis || ""));
  setHtml("texturen", "tx", (tx.flaechen || []).map((f) => karteHtml(f.name,
    `<span class="sw-zwei"><span class="sw" style="background:${esc(f.farbeA)}"></span>` +
    `<span class="sw" style="background:${esc(f.farbeB)}"></span></span>${esc(f.muster)}` +
    `<br>Zone: ${esc(f.zone)}<br>Verwendung: ${esc(f.verwendung)}` +
    `<br>${zahl(f.breite_m)} × ${zahl(f.tiefe_m)} m`)).join(""));
  // Modelle, Figuren, Dorfzone
  const dz = d.dorfzone || {};
  const figuren = d.figuren || [];
  let mf = karteHtml("Szenenflächen als Modelle",
    `<span class="wert">${esc(tx.anzahl_flaechen || 0)} Flächen</span><br>Boden und Zonen der Halle aus scene.json, siehe „Texturen &amp; Muster“.`);
  mf += karteHtml("Figuren mit Ansprechperson (Dorf)",
    figuren.length
      ? figuren.map((f) => `${esc(f.name)} – ${esc(f.ort)}`).join("<br>")
      : "Keine Ansprechperson in village.json eingetragen.");
  mf += karteHtml("Dorfzone Hesepe",
    `<span class="wert">${esc(dz.anzahl_gebaeude || 0)} Gebäude</span><br>` +
    `${esc(dz.anzahl_strassen || 0)} Straßen-Abschnitte · Stand ${standFmt(dz.stand)}`);
  setHtml("modelleFiguren", "mf", mf);
  setHtml("dorfStrassen", "ds", (dz.strassen || []).map((s) => karteHtml(s.name,
    `${zahl(s.breite_m)} m breit × ${zahl(s.laenge_m)} m lang<br><span class="klein">Kennung: ${esc(s.id)}</span>`)).join(""));
  setHtml("dorfGebaeude", "dg", (dz.gebaeude || []).map((g) => karteHtml(g.name,
    `Typ: ${esc(g.typ)} · ${zahl(g.breite_m)} × ${zahl(g.tiefe_m)} m<br>` +
    `Lage: X ${zahl(g.x)}, Y ${zahl(g.y)}<br>${esc(g.art)}` +
    (g.ansprechperson ? `<br>Ansprechperson: ${esc(g.ansprechperson)}` : ""))).join(""));
  // Audio
  const au = d.audio || {};
  setHtml("audioListe", "au", (au.manifest || []).map((m) => karteHtml(m.datei,
    `${esc(m.zweck)}<br>Dauer: ${esc(m.dauer)} · Ziel-Spitze: ${esc(m.peak)}` +
    (m.vorhanden_wav
      ? `<br>WAV vorhanden: ${bytesFmt(m.bytes_wav)} · Stand ${standFmt(m.stand_wav)}`
      : "<br>WAV fehlt im Ordner audio_src/wav.") +
    `<br><span class="klein">Manifest-Größe: ${esc(m.groesse_manifest)}</span>`)).join(""));
  const dateien = []
    .concat((au.wav || []).map((w) => ["WAV", w]))
    .concat((au.umgewandelt || []).map((w) => ["Umgewandelt (PS2)", w]));
  setHtml("audioDateien", "ad",
    karteHtml("Zählstand Audio",
      `<span class="wert">${esc(au.anzahl_wav || 0)} WAV</span><br>${esc(au.anzahl_umgewandelt || 0)} umgewandelte Dateien in audio_src/out`) +
    dateien.map(([art, w]) => karteHtml(w.name,
      `${esc(art)} · ${bytesFmt(w.bytes)}<br><span class="klein">Stand ${standFmt(w.stand)}</span>`)).join(""));
  // Build, ISO, CHD, Tests (Detailansicht, gleiche Artefakt-Karten)
  let bs = artefakte.map(artefaktKarte).join("");
  bs += karteHtml("Emulator",
    pz.pcsx2_vorhanden
      ? "PCSX2 auf dieser Maschine vorhanden. Geprüft wird mit verify.sh."
      : "Kein PCSX2 gefunden. Standbild und statische Prüfung bleiben sichtbar.");
  if (pz.renderer) bs += karteHtml("Grafik-Host (GPU-Frage)", esc(pz.renderer));
  bs += karteHtml("Live-Übertragung",
    pz.stream_modus === "hls" ? "Echter Live-Strom aktiv (HLS über die GUI)."
      : "Einzelbilder statt Live-Strom (Standbild/Fensterbild-Lauf).");
  setHtml("stand", "bs", bs);
  setHtml("buildHinweise", "bh", (pz.hinweise || []).map((h) => karteHtml("Hinweis", esc(h))).join(""));
  const vlines = a.verify_pass_zeilen || [];
  setHtml("tests", "te",
    karteHtml("VERIFY_PASS im Auftragsstand",
      `<span class="wert">${verifyZahl} Meldungen</span><br>Zeilen mit dem Prüfergebnis, wie im Auftragsstand geschrieben:`) +
    vlines.map((l) => karteHtml("Prüfergebnis", esc(l.length > 260 ? l.slice(0, 260) + " …" : l))).join(""));
}
function ladeDashboard() {
  fetch("/api/dashboard").then((r) => {
    if (!r.ok) throw new Error("HTTP " + r.status);
    return r.json();
  }).then(renderDashboard).catch(() => {
    if (!sigs.fp) setHtml("fortschrittBasis", "fb",
      "Dashboard-Daten nicht ladbar (Server prüfen). Das Live-Bild bleibt sichtbar.");
  });
}
function ladeSystem() {
  fetch("/api/system").then((r) => r.json()).then((d) => {
    renderSystem(d, rendererText);
  }).catch(() => { /* System-Karten behalten den letzten Stand */ });
}
function ladeMissionen() {
  const el = $("missionenAnzahl");
  if (!el) return;
  fetch("/api/lua-config").then((r) => {
    if (!r.ok) throw new Error("HTTP " + r.status);
    return r.json();
  }).then((d) => {
    const n = Array.isArray(d.missionen) ? d.missionen.length : 0;
    el.textContent = zahl(n);
  }).catch(() => { el.textContent = "–"; });
}

// ---------------- Live-Bühne: HLS-Video oder Einzelbild ----------------
// Echter Live-Strom als Video, sobald der Server Modus "hls" meldet.
// Laeuft der Strom nicht, bleibt das Einzelbild darunter sichtbar.
// Die Ansicht selbst schaltet nie von allein um.
let liveAktiv = false, liveUrl = "", liveHls = null;
let statusCache = null, statusPollAt = 0, statusBaseAge = null, statusQuelle = "keins";
function setPill(text, cls) {
  const pill = $("livePill");
  if (!pill) return;
  pill.textContent = text;
  pill.className = "pill" + (cls ? " " + cls : "");
}
function tickPill() {
  if (liveAktiv) { setPill("Live · HLS-Stream", "live"); return; }
  if (statusBaseAge == null) {
    setPill(statusQuelle === "keins" ? "Kein Bild" : "Bild wird geladen …", "still");
    return;
  }
  const age = statusBaseAge + Math.floor((Date.now() - statusPollAt) / 1000);
  if (statusQuelle === "live") {
    if (age <= 15) setPill("Live · vor " + alterFmt(age), "live");
    else setPill("Veraltet · vor " + alterFmt(age), "stale");
  } else if (statusQuelle === "standbild") {
    setPill("Standbild · vor " + alterFmt(age), "still");
  } else {
    setPill("Kein Bild", "still");
  }
}
function renderLiveStatus(d) {
  if (!d) return;
  statusCache = d;
  statusPollAt = Date.now();
  const eb = d.emulator_bild || {};
  statusQuelle = eb.quelle || "keins";
  statusBaseAge = eb.alter_sekunden == null ? null : +eb.alter_sekunden;
  if (d.renderer) rendererText = d.renderer;
  const modus = d.stream_modus;
  const modusEl = $("streamModus");
  if (modusEl) {
    modusEl.textContent = liveAktiv || modus === "hls" ? "HLS-Live"
      : statusQuelle === "live" ? "Einzelbild live"
      : statusQuelle === "standbild" ? "Standbild" : "Kein Bild";
  }
  const badge = $("liveBadge");
  if (liveAktiv || statusQuelle === "live") {
    badge.textContent = "LIVE"; badge.className = "badge live";
    $("emuStand").textContent = liveAktiv
      ? "Echter Live-Strom als Video aus dem Emulator-Fenster (nur dieses Fenster)."
      : "Live-Bild aus dem Emulator-Fenster (nur dieses Fenster, wird laufend im Platz aktualisiert).";
  } else if (statusQuelle === "standbild") {
    badge.textContent = "Standbild"; badge.className = "badge still";
    $("emuStand").textContent =
      "Standbild vom letzten Emulator-Lauf. Live-Bild startet mit start-live.sh.";
  } else {
    badge.textContent = "Kein Bild"; badge.className = "badge still";
    $("emuStand").textContent = "Kein Emulator-Bild vorhanden.";
  }
  tickPill();
}
function ladeStatus() {
  fetch("/api/status").then((r) => r.json()).then((d) => {
    renderLiveStatus(d);
    if (d.stream_modus === "hls" && d.live_hls_url) starteLiveVideo(d.live_hls_url);
    else stoppeLiveVideo(true);
    renderLiveStatus(d);
  }).catch(() => {
    if (!statusCache) $("emuStand").textContent = "Live-Status nicht ladbar (Server prüfen).";
  });
}
function starteLiveVideo(url) {
  const video = $("liveVideo");
  if (!video) return;
  if (liveAktiv && liveUrl === url) return;
  stoppeLiveVideo(true);
  const zeigeVideo = () => {
    liveAktiv = true; liveUrl = url;
    video.style.display = "block";
    $("emu").style.display = "none";
    $("liveBadge").textContent = "LIVE";
    $("liveBadge").className = "badge live";
    $("streamModus").textContent = "HLS-Live";
    setPill("Live · HLS-Stream", "live");
    $("emuStand").textContent =
      "Echter Live-Strom als Video aus dem Emulator-Fenster (nur dieses Fenster).";
  };
  video.onerror = () => stoppeLiveVideo();
  if (video.canPlayType("application/vnd.apple.mpegurl")) {
    video.src = url;
    zeigeVideo();
    video.play().catch(() => {});
  } else if (window.Hls && window.Hls.isSupported()) {
    liveHls = new window.Hls({ lowLatencyMode: true });
    liveHls.loadSource(url);
    liveHls.attachMedia(video);
    liveHls.on(window.Hls.Events.MANIFEST_PARSED, () => { zeigeVideo(); video.play().catch(() => {}); });
    liveHls.on(window.Hls.Events.ERROR, (_e, data) => { if (data && data.fatal) stoppeLiveVideo(); });
  } else {
    stoppeLiveVideo();
  }
}
function stoppeLiveVideo(nurIntern) {
  const video = $("liveVideo");
  if (liveHls) { try { liveHls.destroy(); } catch (e) { /* egal */ } liveHls = null; }
  if (video) {
    video.onerror = null;
    video.pause();
    video.removeAttribute("src");
    video.load();
    video.style.display = "none";
  }
  const img = $("emu");
  if (img) img.style.display = "block";
  liveAktiv = false; liveUrl = "";
  if (!nurIntern && statusCache) renderLiveStatus(statusCache);
  else if (!nurIntern) tickPill();
}

// Nur das Hauptbild wird laufend im Platz aktualisiert: frisches Bild
// vorladen, erst nach dem Laden einsetzen (kein Aufbau/Flackern).
let emuLäuft = false;
let emuTimer = null;
function ladeEmulatorBild(sofort) {
  if (liveAktiv) { if (sofort && statusCache) renderLiveStatus(statusCache); return; }
  if (emuLäuft) return;
  emuLäuft = true;
  const ziel = "/api/emulator.png?t=" + Date.now();
  const vor = new Image();
  vor.onload = () => {
    $("emu").src = ziel;
    emuLäuft = false;
    if (sofort) ladeStatus();
  };
  vor.onerror = () => { emuLäuft = false; if (sofort) ladeStatus(); };
  vor.src = ziel;
}
function starteEmuTimer() {
  if (emuTimer) { clearInterval(emuTimer); emuTimer = null; }
  const ms = +$("emuIntervall").value;
  const hinweis = $("liveHinweis");
  if (ms > 0) {
    emuTimer = setInterval(() => {
      if (aktuell === 0 && !liveAktiv) ladeEmulatorBild(false);
    }, ms);
    if (hinweis) hinweis.textContent = liveAktiv
      ? "HLS läuft – das Intervall gilt nur fürs Einzelbild." : "";
  } else if (hinweis) {
    hinweis.textContent = "Einzelbild-Pause: Das Bild bleibt stehen.";
  }
}
$("emuIntervall").addEventListener("change", () => {
  starteEmuTimer();
  if (+$("emuIntervall").value > 0 && aktuell === 0 && !liveAktiv) {
    ladeEmulatorBild(true);
  }
});
$("btnVollbild").addEventListener("click", () => {
  const stage = $("liveStage");
  if (document.fullscreenElement) {
    document.exitFullscreen().catch(() => {});
  } else if (stage.requestFullscreen) {
    stage.requestFullscreen().catch(() => {
      $("liveHinweis").textContent = "Vollbild hier nicht verfügbar.";
    });
  }
});
function saveBlob(blob, name) {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = name;
  document.body.appendChild(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 4000);
}
$("btnSnapshot").addEventListener("click", async () => {
  const hinweis = $("liveHinweis");
  try {
    const video = $("liveVideo");
    if (liveAktiv && video.videoWidth) {
      const c = document.createElement("canvas");
      c.width = video.videoWidth; c.height = video.videoHeight;
      c.getContext("2d").drawImage(video, 0, 0);
      await new Promise((res) => c.toBlob((b) => { saveBlob(b, "emulator-live.png"); res(); }, "image/png"));
    } else {
      const r = await fetch("/api/emulator.png?t=" + Date.now());
      if (!r.ok) throw new Error("HTTP " + r.status);
      saveBlob(await r.blob(), "emulator.png");
    }
    hinweis.textContent = "Snapshot heruntergeladen.";
  } catch (e) {
    hinweis.textContent = "Snapshot nicht möglich (" + e.message + ").";
  }
});

// ---------------- Studio v9: 1:1-Bus-Haltestellen & Bulli-Auftraege ----------------
// Echte Spiel-Daten (keine erfundenen Werte): die 6 Bus-Haltestellen
// kommen aus gta_hesepe_1to1_pois.h (kHesepe1to1BusStops, Fahrpreis
// 2 EUR, gratis ab Ruf 85 oder Tag 10) und die 6 Bulli-Auftraege aus
// gta_hesepe_contracts.h (kHcContracts mit Start/Mitte/Ziel, Zeitlimit,
// Basis-Lohn in EUR und Basis-Ruf). Die 1:1-Weltkarte in studio.js
// zeichnet genau diese Tabellen (window.HS9_*), damit Haltestellen-
// Schilder und Auftragsrouten immer zum Spielstand passen.
const HS9_BUS_FARE_EUR = 2;   // Fahrpreis je Fahrt: 2 EUR
const HS9_BUS_FREE_RUF = 85;  // gratis ab Ruf 85 (Stammkarte)
const HS9_BUS_FREE_DAY = 10;  // gratis ab Tag 10 (Stammkarte)
const HS9_BUS_STOPS = [
  {id: "bus-lab", name: "HESEPE LAB", x: 8, y: -18, zoneId: 0},
  {id: "bus-rehhagen", name: "IM REHHAGEN", x: -203, y: 55, zoneId: 0},
  {id: "bus-sonderposten", name: "B68 SONDERPOSTEN", x: 1020, y: 260, zoneId: 3},
  {id: "bus-b68-b218", name: "B68/B218 ANSCHLUSS", x: 765, y: -495, zoneId: 2},
  {id: "bus-kirche", name: "HESEPE KIRCHE", x: 1044, y: -175, zoneId: 4},
  {id: "bus-bahnhof", name: "BAHNHOF HESEPE", x: 1252, y: -735, zoneId: 5},
];
const HS9_BULLI_JOBS = [
  {id: "bahnhof-shuttle", name: "Bahnhof-Shuttle", code: "BAHNHOF-SHUTTLE",
   pickup: {label: "BAHNHOF", x: 1080, y: -440}, mid: null,
   drop: {label: "LAB-TOR", x: 0, y: -20},
   timeLimitSec: 150, baseEUR: 42, baseRuf: 4},
  {id: "sonderposten-lieferung", name: "Sonderposten-Lieferung", code: "SONDERPOSTEN-EINKAUF",
   pickup: {label: "SONDERPOSTEN", x: 1020, y: 300}, mid: null,
   drop: {label: "LAB-TOR", x: 0, y: -20},
   timeLimitSec: 140, baseEUR: 38, baseRuf: 3},
  {id: "b68-b218-postfahrt", name: "B68/B218-Postfahrt", code: "B68-AKTENKURIER",
   pickup: {label: "LAB-TOR", x: 0, y: -20},
   mid: {label: "KIRCHE", x: 1062, y: -175},
   drop: {label: "LAB-TOR", x: 0, y: -20},
   timeLimitSec: 150, baseEUR: 40, baseRuf: 4},
  {id: "kirchengemeinde-hilfe", name: "Kirchengemeinde-Hilfe", code: "GRUNDSCHUL-LIEFERUNG",
   pickup: {label: "LAB-TOR", x: 0, y: -20}, mid: null,
   drop: {label: "GRUNDSCHULE", x: 860, y: -515},
   timeLimitSec: 130, baseEUR: 36, baseRuf: 3},
  {id: "rehhagen-express", name: "Rehhagen-Express", code: "B218-EXPRESSFAHRT",
   pickup: {label: "B68/B218", x: 730, y: -540}, mid: null,
   drop: {label: "BAHNHOF", x: 1080, y: -440},
   timeLimitSec: 110, baseEUR: 24, baseRuf: 2},
  {id: "gross-hesepe-rundfahrt", name: "Groß-Hesepe-Rundfahrt", code: "REHHAGEN-RUNDFAHRT",
   pickup: {label: "REHHAGEN", x: 285, y: -38},
   mid: {label: "SONDERPOSTEN", x: 1020, y: 300},
   drop: {label: "LAB-TOR", x: 0, y: -20},
   timeLimitSec: 150, baseEUR: 42, baseRuf: 4},
];
window.HS9_BUS_STOPS = HS9_BUS_STOPS;
window.HS9_BULLI_JOBS = HS9_BULLI_JOBS;
window.HS9_BUS_FARE_EUR = HS9_BUS_FARE_EUR;
window.HS9_BUS_FREE_RUF = HS9_BUS_FREE_RUF;
window.HS9_BUS_FREE_DAY = HS9_BUS_FREE_DAY;
function hs9JobPunkte(job) {
  if (!job || !job.pickup || !job.drop) return [];
  return job.mid ? [job.pickup, job.mid, job.drop] : [job.pickup, job.drop];
}
function hs9JobDistanz(job) {
  const punkte = hs9JobPunkte(job);
  let gesamt = 0;
  for (let i = 1; i < punkte.length; i++) {
    gesamt += Math.hypot(+punkte[i].x - +punkte[i - 1].x,
      +punkte[i].y - +punkte[i - 1].y);
  }
  return Math.round(gesamt);
}

// ---------------- Studio v10: Entdeckungsorte, Nachtlaternen, Landleben ----------------
// Die 1:1-Weltkarte in studio.js zeichnet genau diese Tabellen
// (window.HS10_*). Entdeckungsorte: je Ort +25 EUR, alle 8 komplett
// gibt +100 EUR Bonus (8 x 25 EUR + 100 EUR = 300 EUR gesamt).
// Nachtlaternen: die 28 echten Standorte aus gta_hesepe_night_lamps.h
// (Warmgold 255,206,118, Leuchtkopf 5,6 m hoch). Landleben: der
// Stichkanal-Binnenschiff-Korridor (2,4 m/s) und der Niedersachsen-
// Traktor-Wirtschaftsring (4,2 m/s) aus gta_hesepe_rural_life.h.
const HS10_ENTDECKUNG_EUR = 25;      // je Entdeckungsort
const HS10_ENTDECKUNG_KOMPLETT_EUR = 100; // Bonus fuer alle 8 Orte
const HS10_ENTDECKUNG_GESAMT_EUR = 300;   // 8 x 25 EUR + 100 EUR Bonus
const HS10_ENTDECKUNGSORTE = [
  {id: "entd-lab-tor", name: "LAB HESEPE TOR", x: 8, y: -18, radius: 35},
  {id: "entd-rehhagen", name: "IM REHHAGEN", x: -203, y: 55, radius: 40},
  {id: "entd-sonderposten", name: "SONDERPOSTEN B68", x: 1020, y: 260, radius: 45},
  {id: "entd-b68-b218-bruecke", name: "B68/B218 BRUECKE", x: 765, y: -495, radius: 55},
  {id: "entd-kirche", name: "HESEPE KIRCHE", x: 1044, y: -175, radius: 35},
  {id: "entd-bahnhof", name: "BAHNHOF HESEPE", x: 1252, y: -735, radius: 50},
  {id: "entd-stichkanal-ufer", name: "STICHKANAL-UFER", x: 1292, y: -60, radius: 45},
  {id: "entd-windpark", name: "WINDPARK HESEPE", x: -380, y: 380, radius: 55},
];
const HS10_NACHTLAMPEN = [
  {id: "lampe-01", x: 57.02, y: -41.88, bereich: "Im Rehhagen"},
  {id: "lampe-02", x: 165.32, y: -4.09, bereich: "Im Rehhagen"},
  {id: "lampe-03", x: 273.73, y: 34.64, bereich: "Im Rehhagen"},
  {id: "lampe-04", x: 382.83, y: 71.0, bereich: "Im Rehhagen"},
  {id: "lampe-05", x: 492.47, y: 106.05, bereich: "Im Rehhagen"},
  {id: "lampe-06", x: 602.45, y: 139.66, bereich: "Im Rehhagen"},
  {id: "lampe-07", x: 715.75, y: 161.97, bereich: "Im Rehhagen"},
  {id: "lampe-08", x: 825.67, y: 172.37, bereich: "Im Rehhagen"},
  {id: "lampe-09", x: 934.33, y: 340.07, bereich: "Gewerbe B68"},
  {id: "lampe-10", x: 933.13, y: 250.08, bereich: "Gewerbe B68"},
  {id: "lampe-11", x: 930.69, y: 140.16, bereich: "Gewerbe B68"},
  {id: "lampe-12", x: 930.0, y: 60.05, bereich: "Gewerbe B68"},
  {id: "lampe-13", x: 1000.14, y: 387.14, bereich: "Gewerbe B68"},
  {id: "lampe-14", x: 1139.04, y: 383.65, bereich: "Gewerbe B68"},
  {id: "lampe-15", x: 1183.45, y: 344.3, bereich: "Gewerbe B68"},
  {id: "lampe-16", x: 1171.28, y: 165.22, bereich: "Gewerbe B68"},
  {id: "lampe-17", x: 782.74, y: -365.24, bereich: "B68/B218 Anschluss"},
  {id: "lampe-18", x: 758.77, y: -451.77, bereich: "B68/B218 Anschluss"},
  {id: "lampe-19", x: 731.99, y: -620.28, bereich: "B68/B218 Anschluss"},
  {id: "lampe-20", x: 524.74, y: -491.11, bereich: "B68/B218 Anschluss"},
  {id: "lampe-21", x: 630.81, y: -520.54, bereich: "B68/B218 Anschluss"},
  {id: "lampe-22", x: 798.28, y: -556.95, bereich: "B68/B218 Anschluss"},
  {id: "lampe-23", x: 888.79, y: -586.66, bereich: "Ortskern / Bahnhof"},
  {id: "lampe-24", x: 892.97, y: -520.87, bereich: "Ortskern / Bahnhof"},
  {id: "lampe-25", x: 941.32, y: -337.06, bereich: "Ortskern / Bahnhof"},
  {id: "lampe-26", x: 1001.83, y: -145.98, bereich: "Ortskern / Bahnhof"},
  {id: "lampe-27", x: 1108.08, y: -50.1, bereich: "Ortskern / Bahnhof"},
  {id: "lampe-28", x: 1130.25, y: -446.62, bereich: "Ortskern / Bahnhof"},
];
const HS10_KANAL_PUNKTE = [
  [1310, 450], [1300, 200], [1292, -60], [1290, -350],
  [1300, -650], [1320, -950], [1350, -1150],
];
const HS10_KANAL_SPEED = 2.4; // Binnenschiff auf dem Stichkanal, m/s
const HS10_RING_PUNKTE = [
  [0, -60], [-90, -85], [-180, -80], [-215, -10], [-210, 90],
  [-160, 165], [-60, 195], [50, 195], [140, 160], [195, 95],
  [200, 10], [160, -55], [80, -85],
];
const HS10_RING_SPEED = 4.2; // Niedersachsen-Traktor auf dem Ring, m/s
window.HS10_ENTDECKUNGSORTE = HS10_ENTDECKUNGSORTE;
window.HS10_NACHTLAMPEN = HS10_NACHTLAMPEN;
window.HS10_KANAL_PUNKTE = HS10_KANAL_PUNKTE;
window.HS10_KANAL_SPEED = HS10_KANAL_SPEED;
window.HS10_RING_PUNKTE = HS10_RING_PUNKTE;
window.HS10_RING_SPEED = HS10_RING_SPEED;
window.HS10_ENTDECKUNG_EUR = HS10_ENTDECKUNG_EUR;
window.HS10_ENTDECKUNG_KOMPLETT_EUR = HS10_ENTDECKUNG_KOMPLETT_EUR;
window.HS10_ENTDECKUNG_GESAMT_EUR = HS10_ENTDECKUNG_GESAMT_EUR;

// ---------------- Studio v11: Bus-Haeuschen, Leitplanken, Bahnuebergang/Uhr ----------------
// Kanonische Tabellen (Fachwerte wie Studio v9/v10): Die 6 Bus-Haeuschen
// stehen an den 1:1-Haltestellen aus gta_hesepe_1to1_pois.h (Glasdach mit
// H-Schild), die B68-Leitplanken an der Bruecke B68/B218, die Leitpfosten-
// Reihe entlang Im Rehhagen und 6 Kurven-Tafeln an der B68-Kurve, dazu der
// RB18-Bahnuebergang Bahnhofstrasse und die St.-Martin-Kirchturm-Uhr.
const HS11_BUSHAEUSCHEN = [
  {id: "haeuschen-lab", name: "HESEPE LAB", x: 8, y: -18},
  {id: "haeuschen-rehhagen", name: "IM REHHAGEN", x: -203, y: 55},
  {id: "haeuschen-sonderposten", name: "B68 SONDERPOSTEN", x: 1020, y: 260},
  {id: "haeuschen-b68-b218", name: "B68/B218 ANSCHLUSS", x: 765, y: -495},
  {id: "haeuschen-kirche", name: "HESEPE KIRCHE", x: 1044, y: -175},
  {id: "haeuschen-bahnhof", name: "BAHNHOF HESEPE", x: 1252, y: -735},
];
const HS11_LEITPLANKEN = [
  {id: "leitplanke-b68-bruecke-nord", name: "B68-Bruecke Leitplanke Nord",
   art: "leitplanke", punkte: [[690, -462], [765, -482], [845, -502]]},
  {id: "leitplanke-b68-bruecke-sued", name: "B68-Bruecke Leitplanke Sued",
   art: "leitplanke", punkte: [[690, -528], [765, -508], [845, -488]]},
  {id: "leitpfosten-rehhagen", name: "Im Rehhagen Leitpfosten-Reihe",
   art: "leitpfosten", punkte: [[40, -48], [280, 30], [520, 104], [760, 164]]},
];
const HS11_KURVEN_TAFELN = [
  {id: "kurventafel-1", name: "Kurven-Tafel 1 (B68)", x: 700, y: -540},
  {id: "kurventafel-2", name: "Kurven-Tafel 2 (B68)", x: 760, y: -600},
  {id: "kurventafel-3", name: "Kurven-Tafel 3 (B68)", x: 820, y: -660},
  {id: "kurventafel-4", name: "Kurven-Tafel 4 (B68)", x: 880, y: -720},
  {id: "kurventafel-5", name: "Kurventafel 5 (B68)", x: 940, y: -780},
  {id: "kurventafel-6", name: "Kurven-Tafel 6 (B68)", x: 1000, y: -840},
];
const HS11_BAHNUEBERGANG = {id: "rb18-bahnhofstrasse",
  name: "RB18-Bahnuebergang Bahnhofstrasse", x: 1115, y: -610, linie: "RB18"};
const HS11_KIRCHTURMUHR = {id: "st-martin-kirchturm-uhr",
  name: "St. Martin Kirchturm-Uhr", x: 1044, y: -175};
window.HS11_BUSHAEUSCHEN = HS11_BUSHAEUSCHEN;
window.HS11_LEITPLANKEN = HS11_LEITPLANKEN;
window.HS11_KURVEN_TAFELN = HS11_KURVEN_TAFELN;
window.HS11_BAHNUEBERGANG = HS11_BAHNUEBERGANG;
window.HS11_KIRCHTURMUHR = HS11_KIRCHTURMUHR;


// ---------------- Studio v12: Dorfleben & Höfe, Sport/Feuerwehr/Park ----------------
// Kanonische Tabellen: Klinker-Scheunen/Silos und Strohballen-Felder (Pfeiler 20),
// Stichkanal-Anleger mit Bahnhof-Signalen und Dorf-Biergarten (Pfeiler 22) sowie
// Bolzplatz mit Flutlicht und Feuerwehr Hesepe (Pfeiler 23) und Spielplatz,
// Pavillon mit 4 Litfaßsäulen (Pfeiler 24). "boxen" = statisches Box-Budget je
// Eintrag für die Budget-Zeile der Karte.
const HS12_DORFLEBEN = [
  {id: "scheune-nord", name: "Scheune Nord (Klinker)", typ: "scheune",
   x: 285, y: 320, boxen: 7,
   beschreibung: "Rote Klinker-Scheune mit dunklem Holztor im Norden"},
  {id: "silo-nord", name: "Silo Nord", typ: "silo",
   x: 310, y: 320, boxen: 5,
   beschreibung: "Getreidesilo mit Kegeldach-Krone östlich der Scheune Nord"},
  {id: "scheune-sued", name: "Scheune Süd (Klinker)", typ: "scheune",
   x: 327, y: -230, boxen: 7,
   beschreibung: "Rote Klinker-Scheune beim Süd-Feld"},
  {id: "silo-sued", name: "Silo Süd", typ: "silo",
   x: 352, y: -230, boxen: 5,
   beschreibung: "Getreidesilo mit Kegeldach-Krone östlich der Scheune Süd"},
  {id: "strohballen-1", name: "Strohballen-Feld Nord", typ: "strohballen",
   x: -140, y: 260, boxen: 3,
   beschreibung: "Warmgoldene Strohballen auf dem Nordfeld"},
  {id: "strohballen-2", name: "Strohballen-Feld West", typ: "strohballen",
   x: -180, y: -320, boxen: 3,
   beschreibung: "Warmgoldene Strohballen auf dem Westfeld"},
  {id: "strohballen-3", name: "Strohballen-Feld Ost", typ: "strohballen",
   x: 420, y: 120, boxen: 3,
   beschreibung: "Warmgoldene Strohballen auf dem Ostfeld"},
  {id: "kanal-anleger", name: "Stichkanal-Anleger Westufer", typ: "anleger",
   x: 1285, y: -882, boxen: 14,
   beschreibung: "Holzsteg mit Pollern und Rettungsring am Stichkanal-Westufer"},
  {id: "bahnhof-signal-1", name: "Bahnhof-Signal Nord", typ: "signal",
   x: 1146, y: -380, boxen: 5,
   beschreibung: "Eisenbahnsignal an der RB18 beim Bahnhof Hesepe"},
  {id: "bahnhof-signal-2", name: "Bahnhof-Signal Süd", typ: "signal",
   x: 1142, y: -540, boxen: 5,
   beschreibung: "Eisenbahnsignal an der RB18 beim Bahnhof Hesepe"},
  {id: "biergarten", name: "Dorf-Biergarten", typ: "biergarten",
   x: 1035, y: -205, boxen: 14,
   beschreibung: "Biergarten mit Biertisch-Garnituren, Sonnenschirmen und Lichterketten im Ortskern"},
];
const HS12_SPORTPARK = [
  {id: "bolzplatz", name: "Bolzplatz mit Flutlicht", typ: "bolzplatz",
   x: 60, y: 80, boxen: 24,
   beschreibung: "Dorf-Bolzplatz mit Rasen-Markierungen, Toren und 4 Flutlichtmasten"},
  {id: "feuerwehr-hesepe", name: "Feuerwehr Hesepe", typ: "feuerwehr",
   x: -20, y: -100, boxen: 22,
   beschreibung: "Freiwillige Feuerwehr Hesepe mit Gerätehaus, Rolltoren und Schlauchturm"},
  {id: "spielplatz", name: "Spielplatz", typ: "spielplatz",
   x: 880, y: -120, boxen: 8,
   beschreibung: "Spielplatz im Ortskern mit Kletter- und Schaukel-Ecke"},
  {id: "pavillon", name: "Park-Pavillon", typ: "pavillon",
   x: 905, y: -95, boxen: 6,
   beschreibung: "Offener Park-Pavillon mit dunklem Dach an der Grünfläche"},
  {id: "litfasssaeule-1", name: "Litfaßsäule B68-Anschluss", typ: "litfasssaeule",
   x: 760, y: -480, boxen: 2,
   beschreibung: "Litfaßsäule mit Plakat-Rundung am B68/B218-Anschluss"},
  {id: "litfasssaeule-2", name: "Litfaßsäule Rehhagen", typ: "litfasssaeule",
   x: 980, y: -300, boxen: 2,
   beschreibung: "Litfaßsäule an der Straße Im Rehhagen"},
  {id: "litfasssaeule-3", name: "Litfaßsäule Bahnhofstraße", typ: "litfasssaeule",
   x: 1100, y: -560, boxen: 2,
   beschreibung: "Litfaßsäule an der Bahnhofstraße beim Bahnhof Hesepe"},
  {id: "litfasssaeule-4", name: "Litfaßsäule Kirchplatzweg", typ: "litfasssaeule",
   x: 1240, y: -700, boxen: 2,
   beschreibung: "Litfaßsäule am Kirchplatzweg im Ortskern"}
];
window.HS12_DORFLEBEN = HS12_DORFLEBEN;
window.HS12_SPORTPARK = HS12_SPORTPARK;

// ---------------- Studio v13: Umland & Gewerbe ----------------
// Kanonische Tabelle: historische Windmühle mit Sägewerk (Pfeiler 25),
// Kleingärten-Kolonie mit Obstwiese (Pfeiler 26), Gewerbe-Hub an der
// B68 (Pfeiler 27) sowie B68-Lärmschutzwände und Kirchhof-Kapelle
// (Pfeiler 28). "boxen" = statisches Box-Budget je Eintrag für die
// Budget-Zeile der Karte.
const HS13_UMLAND = [
  {id: "windmuehle", name: "Historische Windmühle", typ: "windmuehle",
   x: -160, y: 300, boxen: 18,
   beschreibung: "Historische Windmühle im Nordwesten mit drehbaren Flügeln und Wetterfahne"},
  {id: "saegewerk", name: "Sägewerk am Mühlenbach", typ: "saegewerk",
   x: -118, y: 252, boxen: 14,
   beschreibung: "Sägewerk mit Rundholz-Lager und Wasser-Rinne unterhalb der Windmühle"},
  {id: "kleingarten-1", name: "Kleingarten Nordreihe", typ: "kleingarten",
   x: 240, y: 180, boxen: 4,
   beschreibung: "Kleingarten-Parzelle der Nordreihe mit Laube, Beeten und Zaun"},
  {id: "kleingarten-2", name: "Kleingarten Südreihe", typ: "kleingarten",
   x: 302, y: 148, boxen: 4,
   beschreibung: "Kleingarten-Parzelle der Südreihe mit Laube, Beeten und Zaun"},
  {id: "obstwiese", name: "Obstwiese", typ: "obstwiese",
   x: 362, y: 212, boxen: 3,
   beschreibung: "Obstwiese mit alten Apfel- und Birnbäumen am Kolonie-Rand"},
  {id: "gewerbe-hub", name: "Gewerbe-Hub B68", typ: "gewerbehub",
   x: 620, y: -420, boxen: 20,
   beschreibung: "Gewerbe-Hub mit Lagerhalle, Büro-Anbau und Laderampe am B68-Anschluss"},
  {id: "laermschutz-1", name: "B68-Lärmschutzwand West", typ: "laermschutz",
   x: 705, y: -388, boxen: 6,
   beschreibung: "Lärmschutzwand-Abschnitt an der B68 westlich vom Anschluss"},
  {id: "laermschutz-2", name: "B68-Lärmschutzwand Ost", typ: "laermschutz",
   x: 852, y: -452, boxen: 6,
   beschreibung: "Lärmschutzwand-Abschnitt an der B68 östlich vom Anschluss"},
  {id: "kapelle", name: "Kirchhof-Kapelle", typ: "kapelle",
   x: 982, y: -258, boxen: 10,
   beschreibung: "Friedhofskapelle mit Satteldach und kleinem Glockenturm am Kirchhof"}
];
window.HS13_UMLAND = HS13_UMLAND;

// ---------------- Studio v14: Schleuse, Torhaus & Dorfhandwerk (P29-P33) ----------------
// Kanonische Tabelle: LAB-Torhaus mit Eingangs-Pylon (Pfeiler 29),
// Stichkanal-Schleuse und Wertstoffhof (Pfeiler 30),
// 1:1-Obergeschoss-Fassaden und Oberlichter (Pfeiler 31),
// 6,2-m-LAB-Hallenarchitektur mit Empore (Pfeiler 32) sowie
// Dorf-Bäckerei, Holzbrücke, Hofladen und Kirchenvorplatz
// (Pfeiler 33). "boxen" = statisches Box-Budget je Eintrag für die
// Budget-Zeile der Karte.
const HS14_SCHLEUSE = [
  {id: "torhaus", name: "LAB-Torhaus & Eingangs-Pylon", typ: "torhaus",
   x: -38, y: -30, boxen: 42,
   beschreibung: "Pförtnerhaus (3,65 m) mit Eingangs-Pylon LAB BRAMSCHE-Hesepe (4,50 m) und Fahrrad-Unterstand (2,70 m) an der LAB-Einfahrt"},
  {id: "schleuse", name: "Stichkanal-Schleuse", typ: "schleuse",
   x: 180, y: -140, boxen: 30,
   beschreibung: "Stichkanal-Schleuse (5,80 m) mit Steuerhaus, Toren und Kanal-Laternen (6,80 m)"},
  {id: "wertstoffhof", name: "Wertstoffhof am Kanal", typ: "wertstoffhof",
   x: 214, y: -168, boxen: 14,
   beschreibung: "Wertstoffhof-Stahlhalle (3,85 m) mit Rampe und Containern neben der Schleuse"},
  {id: "oberlichter", name: "Oberlichter & Fassaden", typ: "oberlichter",
   x: 12, y: 14, boxen: 48,
   beschreibung: "1:1-Obergeschoss-Fassaden an den Hochhäusern mit Oberlichtern, Fensterläden, Gesimsen und Dachgauben"},
  {id: "hallenarchitektur", name: "LAB-Halle 6,2 m & Empore", typ: "hallenarchitektur",
   x: -14, y: 8, boxen: 26,
   beschreibung: "6,20-m-LAB-Hallenarchitektur mit Dachbalken, Lichtband und Empore über dem Innenraum"},
  {id: "baeckerei", name: "Dorf-Bäckerei", typ: "baeckerei",
   x: 758, y: -208, boxen: 10,
   beschreibung: "Dorf-Bäckerei mit Backstube, Verkaufsauslage und kleinem Vorplatz im Ortskern"},
  {id: "holzbruecke", name: "Holzbrücke über den Stichkanal", typ: "holzbruecke",
   x: 146, y: -118, boxen: 8,
   beschreibung: "Holzbrücke für Fußgänger über den Stichkanal bei den Kanal-Laternen"},
  {id: "hofladen", name: "Hofladen", typ: "hofladen",
   x: 702, y: -178, boxen: 9,
   beschreibung: "Hofladen mit Marktstand und Ware vor dem Kirchhof"},
  {id: "kirchenvorplatz", name: "Kirchenvorplatz", typ: "kirchenvorplatz",
   x: 832, y: -238, boxen: 7,
   beschreibung: "Gepflasterter Kirchenvorplatz vor der St.-Martin-Kirche mit Laternen und Bänken"}
];
window.HS14_SCHLEUSE = HS14_SCHLEUSE;

// ---------------- Studio v15: Bahnhof, Dorfkern & Wahrzeichen (P34-P42) ----------------
// Kanonische Tabelle: Bahnhof Hesepe an der RB18 (Pfeiler 34),
// B68/B218-Schilderbrücken und Ententeich (Pfeiler 35), Dorfkern
// mit Apotheke, Café und Kiosk (Pfeiler 36), Mühle, Preismast und
// Feuerwehr in 1:1-Höhen (Pfeiler 37), Schulhof und Sportplatz
// (Pfeiler 38), Scheunen und Silos (Pfeiler 39), Kanalanleger mit
// Biergarten und Park (Pfeiler 40), Kleingärten mit
// Lärmschutzwand und Wegkapelle (Pfeiler 41) sowie der PostFX-
// Layer über dem LAB (Pfeiler 42). "boxen" = statisches
// Box-Budget je Eintrag (P34/P35 = echte Header-Budgets, Rest =
// Planungsbudget) für die Budget-Zeile der Karte.
const HS15_WAHRZEICHEN = [
  {id: "bahnhof", name: "Bahnhof Hesepe (RB18)", typ: "bahnhof",
   x: 1148, y: -440, boxen: 46,
   beschreibung: "Bahnhof Hesepe an der RB18: 24-m-Bahnsteig (0,55 m) mit Wartedach (3,30-3,48 m), DB-Stationsschild, Abfahrtstafel und Bahnhofsuhr am Haltpunkt"},
  {id: "schilderbruecke-b68", name: "Schilderbrücke B68 (7,15 m)", typ: "schilderbruecke",
   x: 897, y: 250, boxen: 11,
   beschreibung: "Schilderbrücke über der B68: Quertraeger ab 5,80 m, Bundesstrassen-Tafeln bis 7,15 m, Durchfahrt 5,60 m"},
  {id: "schilderbruecke-b218", name: "Schilderbrücke B218 (7,15 m)", typ: "schilderbruecke",
   x: 665, y: -522, boxen: 11,
   beschreibung: "Schilderbrücke über der B218 westlich der B68/B218-Kreuzung: gleiche Bauart wie an der B68, Tafeln zum Ostverkehr"},
  {id: "ententeich", name: "Dorf-Ententeich", typ: "ententeich",
   x: 830, y: -420, boxen: 16,
   beschreibung: "Ententeich südwestlich des Ortskerns: Wasserfläche mit Schilfrand, Holzsteg, Geländer und Dorfbank"},
  {id: "ortspylon", name: "Orts- & Bus-Infopylon", typ: "ortspylon",
   x: 832, y: -252, boxen: 8,
   beschreibung: "Leuchtender Orts- und Bus-Infopylon am Kirchplatz (Pfeiler 35)"},
  {id: "dorfkern", name: "Dorfkern Apotheke, Café & Kiosk", typ: "dorfkern",
   x: 790, y: -225, boxen: 30,
   beschreibung: "Dorfkern Hesepe: Apotheke, Café, Kiosk und Ortsschilder im Ortskern (Pfeiler 36, geplant)"},
  {id: "wahrzeichen", name: "Mühle, Preismast & Feuerwehr", typ: "wahrzeichen",
   x: -160, y: 300, boxen: 24,
   beschreibung: "Wahrzeichen in 1:1-Höhen: Windmühle 17,8 m, Preismast 7,5 m an der Tankstelle und Feuerwehrturm 9,2 m (Pfeiler 37)"},
  {id: "schulhof", name: "Schulhof, Sportplatz & Altglas", typ: "schulhof",
   x: 720, y: -140, boxen: 26,
   beschreibung: "Schulhof mit Sportplatztribüne und Altglas-Containern (Pfeiler 38, geplant)"},
  {id: "scheunen-silos", name: "Scheunen & Silos (6,8 / 8,6 m)", typ: "scheunen",
   x: 285, y: 320, boxen: 18,
   beschreibung: "6,8-m-Scheunen und 8,6-m-Silos mit Strohballen auf den Höfen (Pfeiler 39, geplant)"},
  {id: "kanalanleger", name: "Kanalanleger, Biergarten & Park", typ: "kanalpark",
   x: 1285, y: -882, boxen: 24,
   beschreibung: "Kanalanleger am Stichkanal mit Biergarten, Park und Litfaßsäulen (Pfeiler 40, geplant)"},
  {id: "kleingaerten-wand", name: "Kleingärten, Lärmschutzwand & Wegkapelle", typ: "kleingaerten",
   x: 240, y: 180, boxen: 16,
   beschreibung: "Kleingärten mit 3,8-m-Lärmschutzwand an der B68 und Wegkapelle (Pfeiler 41, geplant)"},
  {id: "postfx", name: "PostFX über dem LAB", typ: "postfx",
   x: -40, y: 55, boxen: 0,
   beschreibung: "GTA-PS2 PostFX über der ganzen Welt: Lens-Flare, Vignette und Regentropfen auf dem Bildschirm (Pfeiler 42)"}
];
window.HS15_WAHRZEICHEN = HS15_WAHRZEICHEN;

// ---------------- Studio v16: Maibaum, Trafoturm & Umland II (P43-P48) ----------------
// Kanonische Tabelle: Dorf-Maibaum (7,8 m) mit Dorffest-Pavillon,
// Hydranten und Wanderkarte (Pfeiler 43), Klinker-Trafoturm
// (7,2 m) mit Busdepot-Carport und Zebrastreifen-Warnmasten
// (Pfeiler 44), Funkturm (14,5 m) mit Flugwarnlicht und
// Willkommensportal (Pfeiler 45), Bücherzellen (2,35 m) mit
// Traktor-Unterstand (Pfeiler 46), Dorfladen-Ausleger mit
// Schwengelpumpe (Pfeiler 47) sowie der Spatial-Turbo-Marker
// über dem LAB (Pfeiler 48). "boxen" = statisches Box-Budget
// je Eintrag (Planungsbudget) für die Budget-Zeile der Karte.
const HS16_UMLAND2 = [
  {id: "maibaum", name: "Maibaum (7,8 m) & Dorffest", typ: "maibaum",
   x: 815, y: -235, boxen: 28,
   beschreibung: "Dorf-Maibaum (7,8 m) am Kirchplatz mit Dorffest-Pavillon, sechs roten Hydranten und Wanderkarte (Pfeiler 43, geplant)"},
  {id: "festpavillon", name: "Dorffest-Pavillon", typ: "festpavillon",
   x: 800, y: -258, boxen: 14,
   beschreibung: "Dorffest-Pavillon am Kirchplatz neben dem Maibaum (Pfeiler 43, geplant)"},
  {id: "trafo", name: "Klinker-Trafoturm (7,2 m)", typ: "trafo",
   x: 920, y: 120, boxen: 22,
   beschreibung: "Klinker-Trafoturm (7,2 m) mit Busdepot-Carport, Regiomaten und Zebrastreifen-Warnmasten (Pfeiler 44, geplant)"},
  {id: "busdepot", name: "Busdepot-Carport", typ: "busdepot",
   x: -300, y: 450, boxen: 18,
   beschreibung: "Busdepot-Carport mit Regiomaten und Zebrastreifen-Warnmasten an der B68 (Pfeiler 44, geplant)"},
  {id: "funkturm", name: "Funkturm (14,5 m) & Portal", typ: "funkturm",
   x: 1150, y: 650, boxen: 16,
   beschreibung: "14,5-m-Funkturm mit Flugwarnlicht, 4,6-m-Willkommensportal, B218-Wartehäuschen und Kanalsteinen (Pfeiler 45, geplant)"},
  {id: "portal", name: "Willkommensportal B218", typ: "portal",
   x: 640, y: -480, boxen: 10,
   beschreibung: "4,6-m-Willkommensportal an der B218 mit Wartehäuschen und Kanalsteinen (Pfeiler 45, geplant)"},
  {id: "buecherzelle", name: "Bücherzellen (2,35 m)", typ: "buecherzelle",
   x: 825, y: -205, boxen: 12,
   beschreibung: "Deutsche Bücherzellen (2,35 m) am Kirchplatz mit Traktor-Unterstand (4,6 m), Bachdurchlass und Fahrplan-Stelen (Pfeiler 46, geplant)"},
  {id: "unterstand", name: "Traktor-Unterstand (4,6 m)", typ: "unterstand",
   x: 300, y: 340, boxen: 12,
   beschreibung: "4,6-m-Traktor-Unterstand auf den Höfen mit Bachdurchlass (Pfeiler 46, geplant)"},
  {id: "ladenausleger", name: "Dorfladen-Ausleger & Pumpe", typ: "ausleger",
   x: 790, y: -218, boxen: 10,
   beschreibung: "Schmiedeeiserne Dorfladen-Ausleger mit Schwengelpumpe, Streugut-Depot und Campus-Wegweiser (Pfeiler 47, geplant)"},
  {id: "spatialturbo", name: "Spatial-Turbo über dem LAB", typ: "spatialturbo",
   x: -40, y: 55, boxen: 0,
   beschreibung: "PS2 50-FPS Spatial Box-Bucket Turbo: Engine-Beschleuniger für über 10.000 Boxen bei stabilen 50 FPS PAL (Pfeiler 48)"}
];
window.HS16_UMLAND2 = HS16_UMLAND2;

// ---------------- Studio v17: Meilenstein 50 (P49-P50) ----------------
// Kanonische Tabelle: Historisches 4,2-m-Brunnenhaus mit
// Uhrtürmchen, 5,6-m-Mosterei-Scheune, 2 E-Bike-Ladestationen
// und Rankpergolen (Pfeiler 49) sowie Meilenstein 50 mit
// 3,5-m-Sportheim-Pergola und Pokalvitrine, 3,3-m-E-Auto-
// Schnellladesäulen (HPC 150 kW), Sandstein-Flurkreuz und
// 3x 3,1-m-Digital-Busstelen (Pfeiler 50). "boxen" =
// statisches Box-Budget je Eintrag (Planungsbudget) für die
// Budget-Zeile der Karte.
const HS17_MEILENSTEIN = [
  {id: "brunnenhaus", name: "Brunnenhaus (4,2 m) & Uhrtürmchen", typ: "brunnenhaus",
   x: 845, y: -225, boxen: 24,
   beschreibung: "Historisches 4,2-m-Brunnenhaus mit Uhrtürmchen am Kirchplatz (Pfeiler 49)"},
  {id: "mosterei", name: "Mosterei-Scheune (5,6 m)", typ: "mosterei",
   x: 320, y: 360, boxen: 18,
   beschreibung: "5,6-m-Mosterei-Scheune auf den Höfen mit Mosterei-Hof (Pfeiler 49)"},
  {id: "ebike", name: "2 E-Bike-Ladestationen", typ: "ebike",
   x: 760, y: -200, boxen: 8,
   beschreibung: "2 E-Bike-Ladestationen am Ortskern mit Ladepunkten und Rankpergolen-Zugang (Pfeiler 49)"},
  {id: "rankpergola", name: "Rankpergolen", typ: "pergola",
   x: 855, y: -190, boxen: 10,
   beschreibung: "Rankpergolen am Kirchplatz beim Brunnenhaus (Pfeiler 49)"},
  {id: "sportheim", name: "Sportheim-Pergola (3,5 m)", typ: "sportheim",
   x: 700, y: -80, boxen: 20,
   beschreibung: "3,5-m-Sportheim-Pergola mit Pokalvitrine am Sportplatz (Pfeiler 50, Meilenstein 50)"},
  {id: "schnellladesaeulen", name: "E-Auto-Schnellladesäulen (HPC 150 kW)", typ: "ladesaeulen",
   x: -280, y: 480, boxen: 16,
   beschreibung: "3,3-m-E-Auto-Schnellladesäulen (HPC 150 kW) am Busdepot (Pfeiler 50, Meilenstein 50)"},
  {id: "flurkreuz", name: "Sandstein-Flurkreuz", typ: "flurkreuz",
   x: 640, y: -460, boxen: 6,
   beschreibung: "Sandstein-Flurkreuz an der B218 (Pfeiler 50, Meilenstein 50)"},
  {id: "busstele-1", name: "Digital-Busstele (3,1 m) Nord", typ: "busstele",
   x: 600, y: -420, boxen: 4,
   beschreibung: "3,1-m-Digital-Busstele an der B218 (Pfeiler 50, Meilenstein 50)"},
  {id: "busstele-2", name: "Digital-Busstele (3,1 m) Süd", typ: "busstele",
   x: -240, y: 520, boxen: 4,
   beschreibung: "3,1-m-Digital-Busstele am Busdepot (Pfeiler 50, Meilenstein 50)"},
  {id: "busstele-3", name: "Digital-Busstele (3,1 m) Ost", typ: "busstele",
   x: 900, y: 280, boxen: 4,
   beschreibung: "3,1-m-Digital-Busstele an der B68 (Pfeiler 50, Meilenstein 50)"}
];
window.HS17_MEILENSTEIN = HS17_MEILENSTEIN;

// ---------------- Studio v18: Paritaet 54 (P51-P54) ----------------
// Kanonische Tabelle: St.-Martin-Steinbogen mit Laternenbogen,
// Heuwagen und P-Schildern (Pfeiler 51), 9,6-m-Aussichtsturm
// KANALBLICK mit Vogelhuetten, Bluehwiesen-Pavillon und
// Solar-Pollern (Pfeiler 52), Heseper Wochenmarkt-Staende mit
// Sandstein-Dorfbrunnen, Schaukasten und Granit-Pollern
// (Pfeiler 53) sowie Bahnhof-Hesepe-Bahnsteigdach mit
// Bahnhofsuhr-Portal, Fahrkartenautomat und Fahrradboxen
// (Pfeiler 54). "boxen" = statisches Box-Budget je Eintrag
// (Planungsbudget) fuer die Budget-Zeile der Karte.
const HS18_PARITAET = [
  {id: "steinbogen", name: "St.-Martin-Steinbogen", typ: "steinbogen",
   x: 820, y: -252, boxen: 14,
   beschreibung: "St.-Martin-Steinbogen am Kirchhof-Eingang mit P-Schildern beim Kirchplatz (Pfeiler 51)"},
  {id: "laternenbogen", name: "Laternenbogen", typ: "laternenbogen",
   x: 858, y: -252, boxen: 10,
   beschreibung: "Laternenbogen am Kirchhof-Weg (Pfeiler 51)"},
  {id: "heuwagen", name: "Heuwagen", typ: "heuwagen",
   x: 798, y: -268, boxen: 8,
   beschreibung: "Heuwagen auf dem Kirchhof-Vorplatz (Pfeiler 51)"},
  {id: "aussichtsturm", name: "Aussichtsturm KANALBLICK (9,6 m)", typ: "aussichtsturm",
   x: 1260, y: -910, boxen: 22,
   beschreibung: "9,6-m-Aussichtsturm KANALBLICK am Stichkanal mit Solar-Pollern am Aufgang (Pfeiler 52)"},
  {id: "vogelhuette", name: "Vogelhütten", typ: "vogelhuette",
   x: 1305, y: -860, boxen: 8,
   beschreibung: "Vogelhütten am Kanalufer beim KANALBLICK (Pfeiler 52)"},
  {id: "bluehwiesen-pavillon", name: "Blühwiesen-Pavillon", typ: "bluetepavillon",
   x: 1240, y: -855, boxen: 12,
   beschreibung: "Blühwiesen-Pavillon am Stichkanal (Pfeiler 52)"},
  {id: "wochenmarkt", name: "Heseper Wochenmarkt-Stände", typ: "wochenmarkt",
   x: 755, y: -195, boxen: 18,
   beschreibung: "Heseper Wochenmarkt-Stände am Dorfkern mit Schaukasten (Pfeiler 53)"},
  {id: "dorfbrunnen", name: "Sandstein-Dorfbrunnen", typ: "dorfbrunnen",
   x: 778, y: -205, boxen: 12,
   beschreibung: "Sandstein-Dorfbrunnen mit Granit-Pollern am Dorfkern (Pfeiler 53)"},
  {id: "schaukasten", name: "Schaukasten", typ: "schaukasten",
   x: 742, y: -215, boxen: 6,
   beschreibung: "Schaukasten am Marktplatz (Pfeiler 53)"},
  {id: "bahnsteigdach", name: "Bahnhof-Bahnsteigdach", typ: "bahnsteigdach",
   x: 1148, y: -462, boxen: 20,
   beschreibung: "Bahnhof Hesepe Bahnsteigdach am Bahnsteig (Pfeiler 54)"},
  {id: "bahnhofsuhr", name: "Bahnhofsuhr-Portal", typ: "bahnhofsuhr",
   x: 1130, y: -425, boxen: 10,
   beschreibung: "Bahnhofsuhr-Portal mit Fahrkartenautomat am Bahnhof Hesepe (Pfeiler 54)"},
  {id: "fahrradboxen", name: "Fahrradboxen", typ: "fahrradboxen",
   x: 1166, y: -470, boxen: 12,
   beschreibung: "Fahrradboxen am Bahnhof Hesepe (Pfeiler 54)"}
];
window.HS18_PARITAET = HS18_PARITAET;

// ---------------- Studio v19: Paritaet 60 (P55-P60) ----------------
// Kanonische Tabelle: Sportheim-Kiosk, Tennisplatz, Calisthenics
// und Wegleuchten (Pfeiler 55), Kanu-Bootshaus mit Einstiegssteg,
// DLRG-Rettung und Anglerstegen (Pfeiler 56), Friedhofs-
// Sandsteintor, Holz-Glockenturm, Wasserstelle und Zypressen
// (Pfeiler 57), Feuerwehr-Steigerturm, E57-Sirenenmast,
// Hydranten-Insel und Geraeteschuppen (Pfeiler 58),
// Dorfgasthof-Grillpavillon, Boule-Bahn, Dorf-Backhaus und
// Fass-Tische (Pfeiler 59) sowie Meilenstein 60 mit
// Windschopfwerk, Dorf-Uhr-Obelisk, Klinker-Busunterstand und
// Eichenallee-Kandelabern (Pfeiler 60). "boxen" = statisches
// Box-Budget je Eintrag (Planungsbudget) fuer die Budget-Zeile
// der Karte.
const HS19_PARITAET = [
  {id: "sportheimkiosk", name: "Sportheim-Kiosk", typ: "sportheimkiosk",
   x: 718, y: -58, boxen: 8,
   beschreibung: "Sportheim-Kiosk am Sportplatz mit Wegleuchten beim Sportpark (Pfeiler 55)"},
  {id: "tennisplatz", name: "Tennisplatz", typ: "tennisplatz",
   x: 752, y: -38, boxen: 14,
   beschreibung: "Tennisplatz am Sportheim mit Netz und Wegleuchten (Pfeiler 55)"},
  {id: "calisthenics", name: "Calisthenics-Anlage", typ: "calisthenics",
   x: 688, y: -118, boxen: 10,
   beschreibung: "Calisthenics-Anlage am Sportpark mit Wegleuchten (Pfeiler 55)"},
  {id: "bootshaus", name: "Kanu-Bootshaus", typ: "bootshaus",
   x: 1180, y: -760, boxen: 16,
   beschreibung: "Kanu-Bootshaus am Stichkanal mit Einstiegssteg (Pfeiler 56)"},
  {id: "einstiegssteg", name: "Einstiegssteg", typ: "einstiegssteg",
   x: 1215, y: -742, boxen: 8,
   beschreibung: "Einstiegssteg am Kanu-Bootshaus mit DLRG-Rettung (Pfeiler 56)"},
  {id: "anglerstege", name: "Anglerstege & DLRG-Rettung", typ: "anglersteg",
   x: 1150, y: -738, boxen: 8,
   beschreibung: "Anglerstege am Stichkanal beim Bootshaus mit DLRG-Rettung (Pfeiler 56)"},
  {id: "friedhoftor", name: "Friedhofs-Sandsteintor", typ: "friedhoftor",
   x: 885, y: -268, boxen: 12,
   beschreibung: "Friedhofs-Sandsteintor am Kirchhof-Weg mit Wasserstelle (Pfeiler 57)"},
  {id: "glockenturm", name: "Holz-Glockenturm", typ: "glockenturm",
   x: 902, y: -292, boxen: 14,
   beschreibung: "Holz-Glockenturm auf dem Friedhof mit Wasserstelle (Pfeiler 57)"},
  {id: "zypressen", name: "Zypressen & Wasserstelle", typ: "zypressen",
   x: 862, y: -300, boxen: 8,
   beschreibung: "Zypressen und Wasserstelle auf dem Friedhof (Pfeiler 57)"},
  {id: "steigerturm", name: "Feuerwehr-Steigerturm", typ: "steigerturm",
   x: 945, y: -185, boxen: 18,
   beschreibung: "Feuerwehr-Steigerturm auf dem Uebungshof (Pfeiler 58)"},
  {id: "sirenenmast", name: "E57-Sirenenmast", typ: "sirenenmast",
   x: 972, y: -205, boxen: 10,
   beschreibung: "E57-Sirenenmast auf dem Uebungshof (Pfeiler 58)"},
  {id: "hydranteninsel", name: "Hydranten-Insel", typ: "hydranteninsel",
   x: 922, y: -165, boxen: 10,
   beschreibung: "Hydranten-Insel mit Geraeteschuppen auf dem Uebungshof (Pfeiler 58)"},
  {id: "grillpavillon", name: "Dorfgasthof-Grillpavillon", typ: "grillpavillon",
   x: 725, y: -225, boxen: 12,
   beschreibung: "Dorfgasthof-Grillpavillon am Dorfgasthof (Pfeiler 59)"},
  {id: "boule", name: "Boule-Bahn", typ: "boule",
   x: 710, y: -245, boxen: 8,
   beschreibung: "Boule-Bahn beim Dorfgasthof (Pfeiler 59)"},
  {id: "backhaus", name: "Dorf-Backhaus & Fass-Tische", typ: "backhaus",
   x: 742, y: -260, boxen: 12,
   beschreibung: "Dorf-Backhaus mit Fass-Tischen beim Dorfgasthof (Pfeiler 59)"},
  {id: "windschopfwerk", name: "Windschöpfwerk", typ: "windschopfwerk",
   x: 1080, y: -640, boxen: 16,
   beschreibung: "Windschöpfwerk am Stichkanal (Pfeiler 60, Meilenstein 60)"},
  {id: "obelisk", name: "Dorf-Uhr-Obelisk", typ: "obelisk",
   x: 812, y: -172, boxen: 18,
   beschreibung: "Dorf-Uhr-Obelisk als 60-Pfeiler-Meilenstein im Dorfkern (Pfeiler 60, Meilenstein 60)"},
  {id: "busunterstand", name: "Klinker-Busunterstand & Kandelaber", typ: "busunterstand",
   x: 838, y: -150, boxen: 12,
   beschreibung: "Klinker-Busunterstand mit Eichenallee-Kandelabern (Pfeiler 60, Meilenstein 60)"}
];
window.HS19_PARITAET = HS19_PARITAET;


// ---------------- Studio v19: PS2-Engine-Module & Grafik-Stand (60 Pfeiler, PS2 + Web 3D) ----------------
let ps2PfeilerFilter = "alle"; // Studio v19: alle | live | geplant
let ps2Cache = [];
let ps2Daten = null;
let ps2Versucht = false;
function ps2ModulKarte(m) {
  return `<div class="ps2-karte"><div class="ps2-name">${esc(m.name)}</div>` +
    `<div class="ps2-meta">${esc(bytesFmt(m.bytes))} · ` +
    `${esc(zahl(m.zeilen))} Zeilen · ${esc(m.status || "vorhanden")}` +
    (m.boxen_aufrufe ? ` · ${esc(zahl(m.boxen_aufrufe))} Box-Aufrufe` : "") +
    (m.pfeiler ? ` · Pfeiler ${esc(zahl(m.pfeiler))}` : "")
    + `</div></div>`;
}
function ps2ModulPasst(m, q) {
  if (!q) return true;
  const s = (String(m.name || "") + " " + String(m.kategorie || "") + " "
    + String(m.status || "")).toLowerCase();
  return s.includes(q);
}
function ps2Rendern() {
  const grid = $("ps2ModuleGrid");
  const stand = $("ps2ModulStand");
  if (!grid) return;
  const sucheEl = $("ps2ModulSuche");
  const q = sucheEl ? String(sucheEl.value || "").trim().toLowerCase() : "";
  const liste = ps2Cache.filter((m) => ps2ModulPasst(m, q));
  if (stand) {
    if (!ps2Daten) {
      stand.textContent = ps2Versucht
        ? "PS2-Modul-Matrix nicht ladbar (Server prüfen)."
        : "PS2-Modul-Matrix wird geladen …";
    } else {
      const tex = ps2Daten.textures_embedded_v2 || {};
      const groesstes = ps2Cache.reduce((a, b) =>
        (b.bytes || 0) > (a ? a.bytes || 0 : 0) ? b : a, null);
      const pfeilerListe = Array.isArray(ps2Daten.pfeiler)
        ? ps2Daten.pfeiler : [];
      const pfeilerText = pfeilerListe.length
        ? " · Grafik-Pfeiler 1-" + pfeilerListe.length + ": " + pfeilerListe.map((p) =>
            p.nr + ". " + p.name + " (PS2 " + (p.status || "bereit")
            + ", Web 3D " + (p.web_status || "geplant") + ", "
            + zahl(p.anzahl) + " Module)").join(" · ")
        : "";
      stand.textContent =
        `${zahl(ps2Daten.anzahl)} Module aktiv · gesamt ` +
        `${bytesFmt(ps2Daten.gesamt_bytes)} · Box-Aufrufe (addBox): ${zahl(ps2Daten.boxen_aufrufe_gesamt || 0)}` +
        (groesstes ? ` · größtes Modul: ${groesstes.name} ` +
          `(${bytesFmt(groesstes.bytes)})` : "") +
        ` · textures_embedded_v2.h: ${tex.vorhanden
          ? "vorhanden, Stand " + (tex.stand || "v2") + ", " +
            bytesFmt(tex.bytes) + ", " + zahl(tex.zeilen) + " Zeilen"
          : "fehlt"}` + pfeilerText +
        (ps2Daten.zeit_utc ? ` · Stand ${standFmt(ps2Daten.zeit_utc)}` : "");
    }
  }
  // Studio v19: 60-Pfeiler-Paritaets-Badge (Live-Zahlen aus
  // der Matrix, Fallback ehrlich ohne Daten).
  const meilenBadge = $("pfeilerMeilensteinBadge");
  if (meilenBadge) {
    if (ps2Daten) {
      const liveZahl = ps2Daten.pfeiler_live_anzahl || 0;
      const gesamtZahl = ps2Daten.pfeiler_anzahl || 60;
      const prozent = gesamtZahl
        ? Math.round(liveZahl * 1000 / gesamtZahl) / 10 : 0;
      meilenBadge.className = "badge live meilenstein-badge";
      meilenBadge.textContent = "60-Pfeiler-Parität (P1-P60): " +
        zahl(liveZahl) + " von " + zahl(gesamtZahl) + " Pfeilern live (" +
        zahl(prozent) + " %)";
    } else {
      meilenBadge.className = "badge still meilenstein-badge";
      meilenBadge.textContent = ps2Versucht
        ? "60-Pfeiler-Parität (P1-P60): nicht ladbar"
        : "60-Pfeiler-Parität (P1-P60): wird geladen …";
    }
  }
  if (!ps2Cache.length && !ps2Daten) {
    grid.innerHTML = `<p class="qa-leer">Noch keine PS2-Module geladen. ` +
      `Die Matrix liest <code>gta_*.h</code> und <code>hesepe_*.h</code> ` +
      `direkt aus dem Spielordner – ist der Server erreichbar, dann ` +
      `hier einfach neu laden.</p>`;
    return;
  }
  const pfeilerDaten = (ps2Daten && Array.isArray(ps2Daten.pfeiler))
    ? ps2Daten.pfeiler : null;
  if (!pfeilerDaten) {
    grid.innerHTML = liste.length ? liste.map(ps2ModulKarte).join("")
      : `<p class="qa-leer">Keine Module für die Suche gefunden. Filter ` +
        `leeren oder neu laden.</p>`;
    return;
  }
  let html = "";
  for (const p of pfeilerDaten) {
    // Studio v15 Statusfilter: Live = PS2 aktiv/vorhanden oder
    // Web 3D vorhanden; Geplant = PS2 bereit und Web 3D geplant.
    const pLive = p.status === "aktiv" || p.status === "vorhanden"
      || p.web_status === "vorhanden";
    if (ps2PfeilerFilter === "live" && !pLive) continue;
    if (ps2PfeilerFilter === "geplant" && pLive) continue;
    const mods = (Array.isArray(p.module) ? p.module : [])
      .filter((m) => ps2ModulPasst(m, q));
    if (q && !mods.length
        && !String(p.name || "").toLowerCase().includes(q)) continue;
    html += `<div class="ps2-pfeiler-gruppe">` +
      `<h4>Pfeiler ${esc(zahl(p.nr))}: ${esc(p.name || "")} · ` +
      `PS2 ${esc(p.status || "bereit")} · ` +
      `Web 3D ${esc(p.web_status || "geplant")} · ${esc(zahl(p.anzahl))} Module</h4>` +
      (mods.length ? mods.map(ps2ModulKarte).join("")
        : `<p class="qa-leer">Noch keine Header-Datei – Pfeiler bereit.
           Leere Suche zeigt alle Pfeiler der Matrix.</p>`)
      + `</div>`;
  }
  const weitereDaten = (ps2Daten.weitere_module
    && Array.isArray(ps2Daten.weitere_module.module))
    ? ps2Daten.weitere_module.module : liste.filter((m) => !m.pfeiler);
  const weitere = weitereDaten.filter((m) => ps2ModulPasst(m, q));
  if (ps2PfeilerFilter === "alle" && (weitere.length || !q)) {
    html += `<div class="ps2-pfeiler-gruppe">` +
      `<h4>Weitere Module · vorhanden · ${esc(zahl(weitere.length))}</h4>` +
      weitere.map(ps2ModulKarte).join("") + `</div>`;
  }
  grid.innerHTML = html || `<p class="qa-leer">Keine Module für die Suche
    gefunden. Filter leeren oder neu laden.</p>`;
}

function ladePs2Module() {
  ps2Versucht = true;
  ladePerfBudget();
  fetch("/api/ps2-modules").then((r) => {
    if (!r.ok) throw new Error("PS2-Module " + r.status);
    return r.json();
  }).then((d) => {
    ps2Daten = d || null;
    ps2Cache = (d && Array.isArray(d.module)) ? d.module : [];
    ps2Rendern();
  }).catch(() => {
    ps2Daten = null; ps2Cache = [];
    ps2Rendern();
  });
}
const btnPs2ReloadEl = $("btnPs2Reload");
if (btnPs2ReloadEl) btnPs2ReloadEl.addEventListener("click", () => ladePs2Module());
const ps2SucheEl = $("ps2ModulSuche");
if (ps2SucheEl) ps2SucheEl.addEventListener("input", () => ps2Rendern());
// Studio v15: Pfeiler-Statusfilter (Alle / Live / Geplant).
document.querySelectorAll("[data-pfeiler-filter]").forEach((knopf) => {
  knopf.addEventListener("click", () => {
    ps2PfeilerFilter = knopf.getAttribute("data-pfeiler-filter") || "alle";
    document.querySelectorAll("[data-pfeiler-filter]").forEach((k2) => {
      k2.classList.toggle("an", k2 === knopf);
    });
    ps2Rendern();
  });
});

// ---------------- Studio v19: PS2 50-FPS- & Box-Budget-Panel ----------------
// Live-Daten aus GET /api/perf-budget (nur lesend): echtes
// MAX_CPU_BOXES-Limit aus main_ps2.cpp gegen die statischen
// addBox-Aufrufe (Reserve in Prozent als Balken), Spatial-
// Turbo-Badge mit Version spatial_turbo_version und Label
// spatial_turbo_label (INAKTIV / TURBO v1 AKTIV / TURBO v2
// FRUSTUM, Pfeiler 48), R17-Disc-Pack-Zeilen pak_window_boxes
// (PAK_BOX_WIN_START) und pak_ambient_ready (pakAmbBuf und
// pakDirOff[512], ehrlich ja/nein aus main_ps2.cpp),
// Paritaets-Fortschritt als milestone_progress_pct (aktive
// Pfeiler von 60), Zähler der aktiven Grafik-Header
// (gta_ps2_gfx_*.h) und die PAL-50-FPS-Zielgrenze (20,0 ms).
let perfDaten = null;
let perfVersucht = false;
function perfRendern() {
  const panel = $("perfBudgetPanel");
  const stand = $("perfStand");
  const badge = $("perfTurboBadge");
  const meilenBadge = $("perfMeilensteinBadge");
  if (!panel) return;
  if (!perfDaten) {
    panel.innerHTML = `<p class="qa-leer">` +
      (perfVersucht
        ? "Budget nicht ladbar (Server prüfen)."
        : "Budget-Panel wird geladen …") + `</p>`;
    if (stand) {
      stand.textContent = perfVersucht
        ? "50-FPS- & Box-Budget nicht ladbar."
        : "50-FPS- & Box-Budget wird geladen …";
    }
    if (badge) {
      badge.className = "badge still";
      badge.textContent = "Spatial-Turbo: unbekannt";
    }
    if (meilenBadge) {
      meilenBadge.className = "badge still meilenstein-badge";
      meilenBadge.textContent = "60-Pfeiler-Parität: unbekannt";
    }
    return;
  }
  const d = perfDaten;
  const maxB = d.max_cpu_boxes != null ? d.max_cpu_boxes : 24576;
  const aufrufe = d.boxen_aufrufe_gesamt || 0;
  const reserve = d.box_reserve != null ? d.box_reserve : maxB - aufrufe;
  const anteil = d.boxen_anteil_prozent != null
    ? d.boxen_anteil_prozent : 0;
  const reserveProzent = d.box_reserve_prozent != null
    ? d.box_reserve_prozent : 100;
  const anteilBreite = Math.min(100, Math.max(1.5, anteil));
  const turboAktiv = d.spatial_turbo_active === true;
  const turboVersion = d.spatial_turbo_version != null
    ? d.spatial_turbo_version : (turboAktiv ? 1 : 0);
  const turboLabel = d.spatial_turbo_label ||
    (turboVersion === 2 ? "TURBO v2 FRUSTUM"
      : turboVersion === 1 ? "TURBO v1 AKTIV" : "INAKTIV");
  const turboDetail = d.spatial_turbo_detail || "";
  const pakFenster = d.pak_window_boxes === true;
  const pakAmbient = d.pak_ambient_ready === true;
  const meilenProzent = d.milestone_progress_pct != null
    ? d.milestone_progress_pct : null;
  if (badge) {
    badge.className = "badge " + (turboAktiv ? "live" : "still")
      + (turboVersion === 2 ? " turbo-v2" : "");
    badge.textContent = "Spatial-Turbo: " + turboLabel + " (P48)";
  }
  if (meilenBadge) {
    meilenBadge.className = "badge live meilenstein-badge";
    meilenBadge.textContent = "60-Pfeiler-Parität: " +
      zahl(d.pfeiler_live_anzahl || 0) + " von " +
      zahl(d.pfeiler_gesamt || 60) + " Pfeilern live" +
      (meilenProzent != null ? " (" + zahl(meilenProzent) + " %)" : "");
  }
  if (stand) {
    stand.textContent =
      `Limit ${zahl(maxB)} Boxen · ${zahl(aufrufe)} statische ` +
      `addBox-Aufrufe (${zahl(anteil)} %) · Reserve ${zahl(reserve)} ` +
      `Boxen · ${zahl(d.gfx_header_anzahl || 0)} Grafik-Header · ` +
      `PAL-Ziel ${zahl(d.pal_fps_ziel || 50)} FPS = ` +
      `${zahl(d.pal_frame_budget_ms || 20)} ms` +
      ` · Parität ${zahl(meilenProzent || 0)} % ` +
      `(${turboLabel})` +
      (d.zeit_utc ? ` · Stand ${standFmt(d.zeit_utc)}` : "");
  }
  panel.innerHTML =
    `<div class="perf-box"><h4>Box-Pool gegen MAX_CPU_BOXES</h4>` +
    `<div class="perf-zeile"><span>Limit aus main_ps2.cpp</span>` +
    `<b>${zahl(maxB)} Boxen</b></div>` +
    `<div class="perf-zeile"><span>Statische addBox-Aufrufe (Header)</span>` +
    `<b>${zahl(aufrufe)} (${zahl(anteil)} %)</b></div>` +
    `<div class="perf-balken" role="img" aria-label="Box-Auslastung: ` +
    `${zahl(aufrufe)} von ${zahl(maxB)} Boxen, ${zahl(anteil)} Prozent">` +
    `<span class="perf-balken-fuell" style="width:${anteilBreite}%">` +
    `</span></div>` +
    `<div class="perf-zeile"><span>Box-Pool-Reserve</span>` +
    `<b>${zahl(reserve)} Boxen (${zahl(reserveProzent)} % frei)</b></div>` +
    `</div>` +
    `<div class="perf-box"><h4>Spatial-Turbo &amp; Grafik-Header</h4>` +
    `<div class="perf-zeile"><span>Turbo (Pfeiler 48)</span>` +
    `<b>${esc(turboDetail || (turboAktiv ? "aktiv eingebunden" : "bereit, nicht eingebunden"))}</b></div>` +
    `<div class="perf-zeile perf-turbo-label${turboVersion === 2 ? " perf-turbo-v2" : ""}"><span>Turbo-Version &amp; Status</span>` +
    `<b>v${esc(zahl(turboVersion))} · ${esc(turboLabel)}</b></div>` +
    (d.spatial_turbo_v2_marker_vorhanden
      ? `<div class="perf-zeile"><span>Turbo-v2-Marker</span>` +
        `<b>${esc(d.spatial_turbo_v2_marker || "")}${d.spatial_turbo_v2_fundstelle ? " · " + esc(d.spatial_turbo_v2_fundstelle) : ""}</b></div>`
      : "") +
    `<div class="perf-zeile"><span>Turbo-Datei</span>` +
    `<b>${esc(d.spatial_turbo_datei || "gta_ps2_box_spatial_turbo.h")} ` +
    `(${d.spatial_turbo_datei_vorhanden ? "vorhanden" : "fehlt noch"})</b></div>` +
    `<div class="perf-zeile perf-pak${pakFenster ? " perf-pak-aktiv" : ""}"><span>Disc-Pack Fenster-Boxen (pak_window_boxes)</span>` +
    `<b>${pakFenster ? "aktiv · PAK_BOX_WIN_START in main_ps2.cpp" : "fehlt · kein PAK_BOX_WIN_START"}</b></div>` +
    `<div class="perf-zeile perf-pak${pakAmbient ? " perf-pak-aktiv" : ""}"><span>Disc-Pack Ambient (pak_ambient_ready)</span>` +
    `<b>${pakAmbient ? "bereit · pakAmbBuf + pakDirOff[512]" : "nicht bereit · pakAmbBuf/pakDirOff[512] prüfen"}</b></div>` +
    `<div class="perf-zeile"><span>Aktive Grafik-Header (gta_ps2_gfx_*.h)</span>` +
    `<b>${zahl(d.gfx_header_anzahl || 0)}</b></div>` +
    `<div class="perf-zeile"><span>Module gesamt / davon aktiv</span>` +
    `<b>${zahl(d.header_anzahl || 0)} / ${zahl(d.aktiv_anzahl || 0)}</b></div>` +
    `</div>` +
    `<div class="perf-box perf-box-meilenstein"><h4>PAL-Ziel: 50 FPS = 20,0 ms &amp; Meilenstein</h4>` +
    `<div class="perf-zeile"><span>Frame-Budget (PAL)</span>` +
    `<b>${zahl(d.pal_frame_budget_ms || 20)} ms bei ` +
    `${zahl(d.pal_fps_ziel || 50)} FPS</b></div>` +
    `<div class="perf-balken perf-balken-pal" role="img" ` +
    `aria-label="PAL-Frame-Budget 20,0 Millisekunden bei 50 FPS">` +
    `<span class="perf-balken-fuell" style="width:100%"></span></div>` +
    `<div class="perf-zeile"><span>Pfeiler mit PS2-Header (live)</span>` +
    `<b>${zahl(d.pfeiler_live_anzahl || 0)} von ` +
    `${zahl(d.pfeiler_gesamt || 60)}</b></div>` +
    `<div class="perf-zeile perf-meilenstein"><span>Paritäts-Fortschritt (60 Pfeiler)</span>` +
    `<b>${meilenProzent != null ? zahl(meilenProzent) + " %" : "unbekannt"}</b></div>` +
    `<p class="klein">${esc(d.hinweis || "")}</p>` +
    `</div>`;
}
function ladePerfBudget() {
  perfVersucht = true;
  fetch("/api/perf-budget").then((r) => {
    if (!r.ok) throw new Error("Perf-Budget " + r.status);
    return r.json();
  }).then((d) => {
    perfDaten = d || null;
    perfRendern();
  }).catch(() => {
    perfDaten = null;
    perfRendern();
  });
}
const btnPerfReloadEl = $("btnPerfReload");
if (btnPerfReloadEl) {
  btnPerfReloadEl.addEventListener("click", () => ladePerfBudget());
}

// ---------------- Studio v15: 1:1-Proportions-Ampel (Dual: PS2 + Web 3D) ----------------
let propDaten = null;
let propVersucht = false;
function propAmpelBadge(status) {
  const st = String(status || "FAIL").toUpperCase();
  const cls = st === "PASS" ? "prop-pass"
    : st === "WARN" ? "prop-warn" : "prop-fail";
  const farbe = st === "PASS" ? "grün" : st === "WARN" ? "gelb" : "rot";
  return `<span class="badge ${cls}">${esc(st)} · ${farbe}</span>`;
}
function propIstText(c) {
  if (!c || c.ist_m == null) return "kein Messwert";
  return zahl(c.ist_m) + " m";
}
function propBadgeSetzen(el, status, praefix) {
  if (!el) return;
  const st = String(status || "FAIL").toUpperCase();
  el.className = "badge " + (st === "PASS" ? "prop-pass"
    : st === "WARN" ? "prop-warn" : "prop-fail");
  const farbe = st === "PASS" ? "grün" : st === "WARN" ? "gelb" : "rot";
  el.textContent = (praefix ? praefix + ": " : "") + st + " · " + farbe;
}
function propZaehlerText(summe, gesamt) {
  const s = summe || {};
  return `PASS ${zahl(s.pass != null ? s.pass : 0)} · ` +
    `WARN ${zahl(s.warn != null ? s.warn : 0)} · ` +
    `FAIL ${zahl(s.fail != null ? s.fail : 0)}` +
    (gesamt != null ? ` von ${zahl(gesamt)}` : "");
}
// Studio v15: 1:1-Hoehenvergleich als Balken gegen den Spieler
// (1,75 m = Referenzlinie). Daten kommen live aus
// scale_landmarks in /api/proportions; ohne Serverfeld gilt diese
// feste Fallback-Liste mit denselben Werten.
const PROP_HOEHEN_FALLBACK = [
  {name: "Spieler (Referenz)", hoehe_m: 1.75, hoehe_text: "1,75 m", referenz: true},
  {name: "Bulli", hoehe_m: 2.15, hoehe_text: "2,15 m"},
  {name: "LAB-Tür", hoehe_m: 2.55, hoehe_text: "2,55 m"},
  {name: "LAB-Trennwand", hoehe_m: 3.0, hoehe_text: "3,00 m"},
  {name: "Läden", hoehe_m: 5.4, hoehe_text: "5,00–5,60 m"},
  {name: "LAB-Halle", hoehe_m: 6.2, hoehe_text: "6,20 m"},
  {name: "Wohnhäuser", hoehe_m: 7.2, hoehe_text: "6,80–7,40 m"},
  {name: "Laternen", hoehe_m: 7.0, hoehe_text: "7,0 m"},
  {name: "Bäume", hoehe_m: 10.5, hoehe_text: "10,5 m"},
  {name: "Windmühle", hoehe_m: 17.8, hoehe_text: "17,8 m"},
  {name: "St.-Martin-Kirche", hoehe_m: 25.7, hoehe_text: "25,7–26,3 m"}
];
function propHoehenHtml(landmarken) {
  const liste = (Array.isArray(landmarken) && landmarken.length)
    ? landmarken : PROP_HOEHEN_FALLBACK;
  const max = liste.reduce((m, e) =>
    Math.max(m, (+e.hoehe_m || 0)), 0) || 1;
  const zeilen = liste.map((e) => {
    const h = +e.hoehe_m || 0;
    const pct = Math.max(1.5, Math.round(h / max * 1000) / 10);
    const typ = e.referenz ? "referenz"
      : (e.id === "spieler" ? "referenz" : "bauwerk");
    return `<div class="prop-hoehe prop-hoehe-${esc(typ)}">` +
      `<span class="prop-hoehe-name">${esc(e.name || e.id || "?")}</span>` +
      `<span class="prop-hoehe-spur"><span class="prop-hoehe-balken" ` +
      `style="width:${pct}%"></span></span>` +
      `<span class="prop-hoehe-wert">${esc(e.hoehe_text
        || (zahl(h) + " m"))}</span></div>`;
  }).join("");
  return zeilen +
    `<p class="klein prop-hoehe-fuss">Referenz: Spieler 1,75 m · ` +
    `LAB-Halle 6,20 m · Trennwand 3,00 m · Läden 5,4 m · ` +
    `Häuser 7,2 m · Windmühle 17,8 m · St.-Martin-Kirche 25,7 m</p>`;
}
function propKartenHtml(checks) {
  return checks.length ? checks.map((c) => karteHtml(
    c.label || c.id || "Prüfung",
    `<span class="wert">${esc(propIstText(c))}</span><br>` +
    `Soll: ${esc(c.soll_text || "?")}<br>` +
    (c.detail ? esc(c.detail) + "<br>" : "") +
    `<span class="klein">${esc(c.gruppe || c.group || "")}` +
    (c.source || c.quelle ? ` · ${esc(c.source || c.quelle)}` : "") + `</span>`,
    propAmpelBadge(c.status))).join("")
    : `<p class="qa-leer">Keine Proportions-Prüfungen gefunden.</p>`;
}
function renderProportions(d) {
  propDaten = d || null;
  const gesamtEl = $("propGesamt");
  const standEl = $("propStand");
  const grid = $("propGrid");
  const webGrid = $("propWebGrid");
  const ps2StatusEl = $("propPs2Status");
  const webStatusEl = $("propWebStatus");
  const ps2ZaehlerEl = $("propPs2Zaehler");
  const webZaehlerEl = $("propWebZaehler");
  const hoehenEl = $("propHoehenVergleich");
  if (!d || !Array.isArray(d.checks)) {
    if (gesamtEl) {
      gesamtEl.className = "badge prop-fail";
      gesamtEl.textContent = propVersucht ? "Dual gesamt: FAIL · rot" : "…";
    }
    propBadgeSetzen(ps2StatusEl, propVersucht ? "FAIL" : "…", "PS2");
    propBadgeSetzen(webStatusEl, propVersucht ? "FAIL" : "…", "Web 3D");
    if (!propVersucht && ps2StatusEl) ps2StatusEl.textContent = "PS2: …";
    if (!propVersucht && webStatusEl) webStatusEl.textContent = "Web 3D: …";
    if (standEl) {
      standEl.textContent = propVersucht
        ? "Proportions-Ampel nicht ladbar (Server prüfen)."
        : "Proportions-Ampel wird geladen …";
    }
    if (grid) {
      grid.innerHTML = `<p class="qa-leer">Noch keine Proportions-Werte geladen. ` +
        `Der Server ist erreichbar, wenn die Startansicht Daten zeigt – ` +
        `dann hier einfach neu laden.</p>`;
    }
    if (webGrid) {
      webGrid.innerHTML = `<p class="qa-leer">Noch keine Web-3D-Werte geladen. ` +
        `Der Server ist erreichbar, wenn die Startansicht Daten zeigt – ` +
        `dann hier einfach neu laden.</p>`;
    }
    if (hoehenEl) {
      hoehenEl.innerHTML = propVersucht
        ? `<p class="qa-leer">Höhenvergleich nicht ladbar (Server prüfen).</p>`
        : propHoehenHtml(null);
    }
    return;
  }
  const checks = d.checks;
  const sum = d.summary || {};
  const web = (d.web_proportions
    && Array.isArray(d.web_proportions.checks)) ? d.web_proportions : null;
  const webChecks = web ? web.checks : [];
  const webSum = web ? (web.summary || {}) : {};
  const dualStatus = String(
    (d.dual_verdict && (d.dual_verdict.status || d.dual_verdict.gesamtstatus))
    || d.dual_status || d.gesamtstatus || d.gesamt_status || "FAIL")
    .toUpperCase();
  propBadgeSetzen(gesamtEl, dualStatus, "Dual gesamt");
  propBadgeSetzen(ps2StatusEl, d.gesamtstatus || d.gesamt_status, "PS2");
  propBadgeSetzen(webStatusEl,
    web ? (web.status || web.gesamtstatus) : null, "Web 3D");
  if (ps2ZaehlerEl) {
    // Studio v15: reine Auditor-Zahl (17) aus ps2_audit, sonst
    // die v13-Summe mit Spieler-Referenzcheck (18).
    const auditSum = (d.ps2_audit && d.ps2_audit.summary)
      ? d.ps2_audit.summary : sum;
    ps2ZaehlerEl.textContent = propZaehlerText(auditSum,
      auditSum.gesamt != null ? auditSum.gesamt : checks.length);
  }
  if (webZaehlerEl) {
    webZaehlerEl.textContent = web
      ? propZaehlerText({
          pass: web.pass_count != null ? web.pass_count : webSum.pass,
          warn: web.warn_count != null ? web.warn_count : webSum.warn,
          fail: web.fail_count != null ? web.fail_count : webSum.fail},
        webChecks.length)
      : "keine Web-Daten im Serverstand";
  }
  if (standEl) {
    standEl.textContent =
      `Dual gesamt: ${esc(dualStatus)} · ` +
      `PS2-Quelle: ${esc(d.quelle || "unbekannt")} · ` +
      `Web-Quelle: ${esc(web ? (web.quelle || web.source || "unbekannt") : "fehlt")} · ` +
      `${esc(zahl(checks.length))} PS2-Prüfungen · ` +
      `${esc(zahl(webChecks.length))} Web-Prüfungen` +
      (d.zeit_utc ? ` · Stand ${standFmt(d.zeit_utc)}` : "") +
      (d.player_h_m != null ? ` · Spieler ${zahl(d.player_h_m)} m` : "");
  }
  if (grid) {
    const html = propKartenHtml(checks);
    if (sigs.propGrid !== html) { sigs.propGrid = html; grid.innerHTML = html; }
  }
  if (webGrid) {
    const html = web ? propKartenHtml(webChecks)
      : `<p class="qa-leer">Keine Web-3D-Prüfungen im Serverstand gefunden. ` +
        `Proportions neu laden.</p>`;
    if (sigs.propWebGrid !== html) {
      sigs.propWebGrid = html; webGrid.innerHTML = html;
    }
  }
  if (hoehenEl) {
    const hHtml = propHoehenHtml(
      Array.isArray(d.scale_landmarks) ? d.scale_landmarks : null);
    if (sigs.propHoehen !== hHtml) {
      sigs.propHoehen = hHtml; hoehenEl.innerHTML = hHtml;
    }
  }
}
function ladeProportions() {
  propVersucht = true;
  fetch("/api/proportions").then((r) => {
    if (!r.ok) throw new Error("Proportions " + r.status);
    return r.json();
  }).then((d) => renderProportions(d)).catch(() => renderProportions(null));
}
const btnPropReloadEl = $("btnPropReload");
if (btnPropReloadEl) btnPropReloadEl.addEventListener("click", () => ladeProportions());

// ---------------- Studio v9: PS2-QA-Sichtpruefung & Kontaktboegen ----------------
let qaCache = [];
let qaVersucht = false;
let qaBericht = null;
let qaModus = "standard"; // Studio v11: "standard" (Tag) oder "nacht"
function qaModusSetzen(modus) {
  qaModus = modus === "nacht" ? "nacht" : "standard";
  const tagEl = $("btnQaModusTag");
  const nachtEl = $("btnQaModusNacht");
  if (tagEl) tagEl.classList.toggle("an", qaModus === "standard");
  if (nachtEl) nachtEl.classList.toggle("an", qaModus === "nacht");
}
function qaTypText(typ) {
  if (typ === "night_contact") return "Nacht-Kontaktbogen";
  if (typ === "night") return "Nacht/Fotomodus";
  if (typ === "contact") return "Kontaktbogen";
  if (typ === "preview") return "Vorschau";
  return "QA-Bild";
}
function qaProofUrl(p) {
  if (p && p.url) return p.url;
  return "/api/qa-proof-img?dir=" + encodeURIComponent((p && p.dir) || "preview") +
    "&name=" + encodeURIComponent((p && p.name) || "");
}
function qaFeldLabel(schluessel) {
  const k = String(schluessel || "").toLowerCase();
  if (k.includes("boot")) return "Boot-Zeit";
  if (k.includes("steady")) return "Steady-State";
  if (k === "verdict" || k === "ergebnis" || k === "status") return "Verdict";
  return String(schluessel || "Wert");
}
function qaFeldWert(schluessel, wert) {
  if (typeof wert === "boolean") return wert ? "ja" : "nein";
  const k = String(schluessel || "").toLowerCase();
  let text = zahl(wert);
  if (typeof wert === "number" && (k.includes("ms") || k.includes("millisek"))) text += " ms";
  else if (typeof wert === "number" && (k.includes("sec") || k.includes("sekund"))) text += " s";
  return text;
}
function qaBerichtHtml(report) {
  if (!report || !report.felder) return "";
  const felder = Object.entries(report.felder);
  if (!felder.length) return "";
  return felder.map(([k, v]) => {
    const lk = String(k).toLowerCase();
    const istVerdict = lk === "verdict" || lk === "ergebnis" || lk === "status";
    const vs = String(v == null ? "" : v).toUpperCase();
    const cls = istVerdict && vs.includes("PASS") ? " pass"
      : istVerdict && (vs.includes("FAIL") || vs.includes("FEHL")) ? " fail" : "";
    return `<span class="qa-chip${cls}">${esc(qaFeldLabel(k))}: <b>${esc(qaFeldWert(k, v))}</b></span>`;
  }).join("");
}
function renderQaProofs(d) {
  qaCache = (d && Array.isArray(d.bilder)) ? d.bilder : [];
  qaBericht = (d && d.qa_report) || null;
  const modusText = qaModus === "nacht"
    ? "Nacht / Fotomodus (qa_night_contact_sheet.png, qa_night_report.json)"
    : "Tag / Standard (qa_contact_sheet.png, qa_report.json)";
  const quellenText = (d && Array.isArray(d.quellen))
    ? d.quellen.map((q) => `${esc(q.ordner || q.dir)}: ${esc(zahl(q.anzahl))} Bilder`).join(" · ")
    : "";
  setHtml("qaStand", "qa",
    `Quelle: QA-Ordner _preview/ und run/ über /api/qa-proofs?modus=${esc(qaModus)} · ` +
    `Modus: ${esc(modusText)} · ` +
    `${esc(zahl(qaCache.length))} QA-Bilder` +
    (quellenText ? ` (${quellenText})` : "") +
    (d && d.zeit_utc ? ` · Stand ${standFmt(d.zeit_utc)}` : ""));
  const repEl = $("qaReport");
  const repHtml = qaBerichtHtml(qaBericht);
  if (repEl && sigs.qaReport !== repHtml) { sigs.qaReport = repHtml; repEl.innerHTML = repHtml; }
  const grid = $("qaGrid");
  if (!grid) return;
  const html = qaCache.length ? qaCache.map((p) => {
    const url = qaProofUrl(p);
    return `<figure><img src="${esc(url)}" data-dir="${esc(p.dir || "")}" ` +
      `data-name="${esc(p.name || "")}" alt="${esc(p.name || "QA-Bild")}" ` +
      `loading="lazy" tabindex="0">` +
      `<figcaption><span class="qa-art">${esc(qaTypText(p.typ))}</span>` +
      `<span class="name">${esc(p.name || "")}</span><br>` +
      `${esc(p.dir === "run" ? "run/" : "_preview/")} · ${bytesFmt(p.bytes)} · ${standFmt(p.stand)}</figcaption></figure>`;
  }).join("") : `<p class="qa-leer">Noch keine QA-Kontaktbögen in diesem Modus
    vorhanden. Lege Bilder wie <code>qa_contact_sheet.png</code> (Tag) oder
    <code>qa_night_contact_sheet.png</code> (Nacht/Fotomodus) in
    <code>_preview/</code> oder <code>run/</code> ab – mit
    <code>qa_report.json</code> bzw. <code>qa_night_report.json</code> für
    Boot-Zeit, Steady-State-ms und Verdict.</p>`;
  if (sigs.qaGrid !== html) { sigs.qaGrid = html; grid.innerHTML = html; }
}

function ladeQaProofs() {
  qaVersucht = true;
  fetch("/api/qa-proofs?modus=" + encodeURIComponent(qaModus)).then((r) => {
    if (!r.ok) throw new Error("QA " + r.status);
    return r.json();
  }).then((d) => renderQaProofs(d)).catch(() => {
    qaCache = []; qaBericht = null;
    setHtml("qaStand", "qa", "QA-Sichtprüfung nicht ladbar (Server prüfen).");
    const grid = $("qaGrid");
    if (grid) grid.innerHTML = `<p class="qa-leer">QA-Bilder konnten nicht geladen werden. ` +
      `Der Server ist erreichbar, wenn die Startansicht Daten zeigt – dann hier einfach neu laden.</p>`;
    const repEl = $("qaReport");
    if (repEl) repEl.innerHTML = "";
  });
}
function oeffneQaLichtbox(dir, name) {
  const p = qaCache.find((x) => (x.dir || "") === dir && x.name === name);
  const url = p ? qaProofUrl(p) : ("/api/qa-proof-img?dir=" +
    encodeURIComponent(dir || "preview") + "&name=" + encodeURIComponent(name || ""));
  $("lbImg").src = url;
  $("lbImg").alt = name || "QA-Bild";
  $("lbTitel").textContent = name || "QA-Bild";
  $("lbMeta").textContent = p
    ? `${qaTypText(p.typ)} · ${p.dir === "run" ? "run/" : "_preview/"} · ` +
      `${bytesFmt(p.bytes)} · Stand ${String(p.stand || "").replace("T", " ").replace("Z", " UTC")}`
    : "";
  const dl = $("lbDownload");
  dl.href = url;
  dl.setAttribute("download", name || "qa-bild.png");
  const box = $("lichtbox");
  if (box && !box.open) box.showModal();
}
const qaGridEl = $("qaGrid");
if (qaGridEl) {
  qaGridEl.addEventListener("click", (ev) => {
    const img = ev.target.closest("img[data-name]");
    if (img) oeffneQaLichtbox(img.dataset.dir || "", img.dataset.name || "");
  });
  qaGridEl.addEventListener("keydown", (ev) => {
    if (ev.key !== "Enter") return;
    const img = ev.target.closest("img[data-name]");
    if (img) oeffneQaLichtbox(img.dataset.dir || "", img.dataset.name || "");
  });
}
const btnQaReloadEl = $("btnQaReload");
if (btnQaReloadEl) btnQaReloadEl.addEventListener("click", () => ladeQaProofs());
const btnQaTagEl = $("btnQaModusTag");
if (btnQaTagEl) btnQaTagEl.addEventListener("click", () => {
  qaModusSetzen("standard"); ladeQaProofs();
});
const btnQaNachtEl = $("btnQaModusNacht");
if (btnQaNachtEl) btnQaNachtEl.addEventListener("click", () => {
  qaModusSetzen("nacht"); ladeQaProofs();
});

// ---------------- Galerie, Vergleich, Lichtbox ----------------
let shotCache = [];
let vergleich = { a: "", b: "" };
function shotUrl(name) {
  return "/api/shot?name=" + encodeURIComponent(name);
}
function renderVergleich() {
  $("vglAImg").src = vergleich.a ? shotUrl(vergleich.a) : "";
  $("vglBImg").src = vergleich.b ? shotUrl(vergleich.b) : "";
  $("vglAName").textContent = vergleich.a || "kein Bild gewählt";
  $("vglBName").textContent = vergleich.b || "kein Bild gewählt";
}
function renderGalerie() {
  const html = shotCache.length ? shotCache.map((s) => {
    const aCls = vergleich.a === s.name ? "an" : "";
    const bCls = vergleich.b === s.name ? "an" : "";
    return `<figure><img src="${esc(shotUrl(s.name))}" data-name="${esc(s.name)}" ` +
      `alt="${esc(s.name)}" loading="lazy" tabindex="0">` +
      `<figcaption><span class="name">${esc(s.name)}</span><br>` +
      `${bytesFmt(s.bytes)} · ${standFmt(s.stand)}</figcaption>` +
      `<div class="aktionen"><button type="button" data-seite="a" data-name="${esc(s.name)}" class="${aCls}">A</button>` +
      `<button type="button" data-seite="b" data-name="${esc(s.name)}" class="${bCls}">B</button></div></figure>`;
  }).join("") : "<p class='zeile'>Keine Screenshots gefunden (keine .png-Datei in poc-ps2/).</p>";
  const grid = $("galerieGrid");
  if (grid && sigs.galerie !== html) { sigs.galerie = html; grid.innerHTML = html; }
  renderVergleich();
}
function ladeScreenshots() {
  fetch("/api/screenshots").then((r) => r.json()).then((d) => {
    shotCache = d.screenshots || [];
    const namen = shotCache.map((s) => s.name);
    if (!namen.includes(vergleich.a)) vergleich.a = namen[0] || "";
    if (!namen.includes(vergleich.b)) vergleich.b = namen[1] || vergleich.a;
    setHtml("galerieStand", "gs",
      `Quelle: Screenshots in poc-ps2/ (nur .png, direkt im Ordner) · ` +
      `${esc(d.anzahl || shotCache.length)} Bilder · Stand ${standFmt(d.zeit_utc)}`);
    renderGalerie();
  }).catch(() => {
    setHtml("galerieStand", "gs", "Galerie nicht ladbar (Server prüfen).");
  });
}
function oeffneLichtbox(name) {
  const s = shotCache.find((x) => x.name === name);
  $("lbImg").src = shotUrl(name);
  $("lbImg").alt = name;
  $("lbTitel").textContent = name;
  $("lbMeta").textContent = s
    ? `${bytesFmt(s.bytes)} · Stand ${String(s.stand || "").replace("T", " ").replace("Z", " UTC")}`
    : "";
  const dl = $("lbDownload");
  dl.href = shotUrl(name);
  dl.setAttribute("download", name);
  const box = $("lichtbox");
  if (box && !box.open) box.showModal();
}
$("galerieGrid").addEventListener("click", (ev) => {
  const btn = ev.target.closest("button[data-seite]");
  if (btn) {
    vergleich[btn.dataset.seite] = btn.dataset.name;
    renderGalerie();
    return;
  }
  const img = ev.target.closest("img[data-name]");
  if (img) oeffneLichtbox(img.dataset.name);
});
$("galerieGrid").addEventListener("keydown", (ev) => {
  if (ev.key !== "Enter") return;
  const img = ev.target.closest("img[data-name]");
  if (img) oeffneLichtbox(img.dataset.name);
});
$("btnLbClose").addEventListener("click", () => $("lichtbox").close());
$("lichtbox").addEventListener("click", (ev) => {
  if (ev.target === $("lichtbox")) $("lichtbox").close();
});

function tickUhr() {
  $("uhr").textContent = "Stand " + new Date().toLocaleTimeString("de-DE") +
    " · Ansicht bleibt stehen (Auswahl oben), nur das Emulator-Bild aktualisiert sich in der Startansicht. Dashboard-Daten: alle 15 Sekunden frisch im Platz.";
}

ladeSzene();
ladeDashboard();
ladeSystem();
ladeStatus();
ladeMissionen();
zeige(0);
tickUhr();
tickPill();
starteEmuTimer();
setInterval(() => { tickUhr(); tickPill(); }, 1000);
setInterval(ladeDashboard, 15000);
setInterval(ladeSystem, 15000);
setInterval(ladeStatus, 5000);
setInterval(ladeSzene, 30000);
// Kein Wechsel der Ansicht, kein Neuladen der Seite: nur Bild und Daten
// aktualisieren sich im Platz. Die Auswahl bleibt immer stehen.


"use strict";
// Studio-Ansicht im Live-Dashboard: Welt-Editor (Halle + Dorf Hesepe auf
// einem Canvas mit Pan/Zoom/Raster), Lua-Regel-Bausteine aus scripts.lua
// und fester Ein-Klick-Build. Die Ansicht wird NIE automatisch geoeffnet:
// Laden und Zeichnen beginnt erst beim Klick auf den Studio-Knopf oben.
// Genutzt werden die Helfer aus fortschritt.js ($, esc, zahl, patternAlt).
const stCanvas = $("studioCanvas");
const stCtx = stCanvas.getContext("2d");
const ST_W = stCanvas.width, ST_H = stCanvas.height;
const ST_S = {
  modus: "halle",
  scene: null, village: null, textures: [], assets: null,
  view: { cx: 0, cy: 0, scale: 14 },
  selArt: "zone", selEl: null,
  snapStep: 0.5, space: false, drag: null,
  dirtyHalle: false, dirtyDorf: false,
  luaQuelltext: "", luaBaseline: null, luaInputs: {}, luaMissionen: {},
  buildTimer: null, buildWasRunning: false,
  hist: [], histRedo: [], histTimer: null, histBusy: false,
  blocks: [], blockTimer: null, blockKatalog: null, blockVorlagen: [],
  luaSpecs: {}, luaMissionenListe: [],
  simMap: null, simStand: null, modPaket: null,
  mesh: null, meshAz: 0.7, meshEl: 0.45, meshDist: 3.0,
  meshModus: "schattiert", meshDrag: null,
};
const stClamp = (v, a, b) => Math.max(a, Math.min(b, v));
const stSnap = (v) => ST_S.snapStep > 0
  ? Math.round(v / ST_S.snapStep) * ST_S.snapStep
  : Math.round(v * 10) / 10;
const stRgb = (r, g, b) => `rgb(${r},${g},${b})`;
const stHex = (a) => "#" + a.slice(0, 3).map((v) =>
  Math.max(0, Math.min(255, Math.round(+v))).toString(16).padStart(2, "0")).join("");
const stUnhex = (h) => [1, 3, 5].map((i) => parseInt(h.slice(i, i + 2), 16));
function stPx(x) { return (x - ST_S.view.cx) * ST_S.view.scale + ST_W / 2; }
function stPy(y) { return (ST_S.view.cy - y) * ST_S.view.scale + ST_H / 2; }
function stRectOf(el) {
  return { x0: el.x - el.w / 2, x1: el.x + el.w / 2, y0: el.y - el.d / 2, y1: el.y + el.d / 2 };
}
function stOverlaps(a, b) {
  return a.x0 < b.x1 - 0.02 && b.x0 < a.x1 - 0.02 &&
         a.y0 < b.y1 - 0.02 && b.y0 < a.y1 - 0.02;
}
function stFit() {
  const v = ST_S.view;
  // Dorf: alle Gebaeude aus village.json (Ringhaeuser haus26-30 im
  // Norden y=-11,8 bis Bahnhof y=-58 im Sueden, Schule x=-47 bis
  // Osthaeuser x=56). Gesamt: Halle (y bis +8) plus Dorf zusammen.
  if (ST_S.modus === "halle") { v.cx = 0; v.cy = 0; v.scale = Math.min(ST_W / 36, ST_H / 26); }
  else if (ST_S.modus === "dorf") { v.cx = 2; v.cy = -35; v.scale = Math.min(ST_W / 116, ST_H / 58); }
  else { v.cx = 2; v.cy = -26; v.scale = Math.min(ST_W / 116, ST_H / 80); }
  stZoomText();
}
function stZoomText() {
  const el = $("studioZoom");
  if (el) el.textContent = "Zoom " + zahl(Math.round(ST_S.view.scale * 10) / 10) + " px/m";
}
function stZoomUm(faktor, mitx, mity) {
  const v = ST_S.view;
  const wx = v.cx + ((mitx ?? ST_W / 2) - ST_W / 2) / v.scale;
  const wy = v.cy - ((mity ?? ST_H / 2) - ST_H / 2) / v.scale;
  v.scale = stClamp(v.scale * faktor, 1.5, 90);
  v.cx = wx - (((mitx ?? ST_W / 2) - ST_W / 2) / v.scale);
  v.cy = wy + (((mity ?? ST_H / 2) - ST_H / 2) / v.scale);
  stZoomText(); stDraw();
}
// Ueberlappungen: Hallenzonen untereinander, Dorfgebäude untereinander,
// Gebaeude gegen Strassen/Gehwege. Gibt die betroffenen Schluessel und
// die Warntexte zurueck (Canvas-Rot und Warnliste nutzen dieselbe Probe).
function stWarnungen() {
  const offender = new Set();
  const lines = [];
  const zonen = (ST_S.modus !== "dorf" && ST_S.scene) ? ST_S.scene.elements.filter((e) => e.id !== "boden") : [];
  const geb = (ST_S.modus !== "halle" && ST_S.village) ? ST_S.village.gebaeude : [];
  const str = (ST_S.modus !== "halle" && ST_S.village) ? ST_S.village.strassen : [];
  for (let i = 0; i < zonen.length; i++) for (let j = i + 1; j < zonen.length; j++) {
    if (stOverlaps(stRectOf(zonen[i]), stRectOf(zonen[j]))) {
      offender.add("zone:" + zonen[i].id); offender.add("zone:" + zonen[j].id);
      lines.push(`Halle: Zone „${zonen[i].name}“ überlappt Zone „${zonen[j].name}“.`);
    }
  }
  for (let i = 0; i < geb.length; i++) {
    for (let j = i + 1; j < geb.length; j++) {
      if (stOverlaps(stRectOf(geb[i]), stRectOf(geb[j]))) {
        offender.add("gebaeude:" + geb[i].id); offender.add("gebaeude:" + geb[j].id);
        lines.push(`Dorf: Gebäude „${geb[i].name}“ (${geb[i].id}) überlappt „${geb[j].name}“ (${geb[j].id}).`);
      }
    }
    for (const s of str) {
      if (stOverlaps(stRectOf(geb[i]), stRectOf(s))) {
        offender.add("gebaeude:" + geb[i].id); offender.add("strasse:" + s.id);
        lines.push(`Dorf: Gebäude „${geb[i].name}“ (${geb[i].id}) liegt auf Straße/Gehweg „${s.name}“.`);
      }
    }
  }
  return { offender, lines };
}
function stWarnListe(lines) {
  const el = $("studioWarnungen");
  if (el) {
    el.innerHTML = lines.length
      ? lines.map((l) => `<div class="warnung">${esc(l)}</div>`).join("")
      : `<div class="warnung ok">Keine Überlappungen gefunden (Halle, Dorfgebäude und Straßen/Gehwege geprüft).</div>`;
  }
  // Live-Zaehler in der Werkzeugleiste: sofort sichtbar, ohne im
  // Warntext unter dem Plan suchen zu muessen.
  const badge = $("studioOverlapBadge");
  if (badge) {
    if (lines.length) {
      badge.className = "badge fehlt";
      badge.textContent = "Überlappung: " + lines.length;
    } else {
      badge.className = "badge live";
      badge.textContent = "Keine Überlappung";
    }
  }
}
function stZeichneZone(e, bad) {
  const x = stPx(e.x - e.w / 2), y = stPy(e.y + e.d / 2);
  const w = stPx(e.x + e.w / 2) - x, h = stPy(e.y - e.d / 2) - y;
  stCtx.fillStyle = stRgb(e.r, e.g, e.b); stCtx.fillRect(x, y, w, h);
  if (e.pattern > 0 && w > 4 && h > 4) {
    stCtx.save(); stCtx.beginPath(); stCtx.rect(x, y, w, h); stCtx.clip();
    const cell = Math.max(7, Math.min(20, ST_S.view.scale * 0.45));
    for (let j = 0; j * cell < h; j++) for (let i = 0; i * cell < w; i++) {
      stCtx.fillStyle = patternAlt(e.pattern, i, j) ? stRgb(e.r2, e.g2, e.b2) : stRgb(e.r, e.g, e.b);
      stCtx.fillRect(x + i * cell, y + j * cell, Math.min(cell, w - i * cell), Math.min(cell, h - j * cell));
    }
    stCtx.restore();
  }
  const sel = ST_S.selEl === e;
  stCtx.lineWidth = bad ? 4 : sel ? 3 : 1.5;
  stCtx.strokeStyle = bad ? "#e5483c" : sel ? "#f2b705" : "rgba(0,0,0,.55)";
  stCtx.strokeRect(x, y, w, h);
  if (bad) { stCtx.strokeStyle = "rgba(229,72,60,.55)"; stCtx.lineWidth = 1.5;
    stCtx.strokeRect(x + 3, y + 3, Math.max(0, w - 6), Math.max(0, h - 6)); }
  if (w > 34 && h > 16) {
    stCtx.fillStyle = "rgba(255,255,255,.92)";
    stCtx.font = '12px "Red Hat Text", system-ui, sans-serif';
    stCtx.fillText(e.name, x + 5, y + 16);
  }
  return { x, y, w, h };
}
// Farbcode je Gebaeudetyp (oberer Farbstreifen + Kurzzeichen unten
// links im Plan). Die Wandfarbe aus village.json bleibt die Flaeche;
// der Streifen macht Bank/Baumarkt/Markt/Tankstelle/Haus auf einen
// Blick unterscheidbar, auch wenn alle Waende aehnlich beige sind.
const ST_TYP_FARBE = { bank: "#d9a441", baumarkt: "#e07020",
                       markt: "#5da85d", tankstelle: "#e5483c",
                       haus: "#a68d5f" };
const ST_TYP_KURZ = { bank: "BANK", baumarkt: "BAUMARKT", markt: "MARKT",
                      tankstelle: "TANK", haus: "HAUS" };
// Sonderorte mit eigener Kennfarbe: Privathaus-Los haus1 (violett,
// gestrichelt), Kirche, Schule und Bahnhof als Orientierungspunkte.
const ST_SONDER = {
  haus1: { farbe: "#9a7fd4", kurz: "PRIVAT", label: "Privathaus-Los (haus1)" },
  kirche: { farbe: "#ffd76b", kurz: "KIRCHE", label: "Kirche Hesepe" },
  schule: { farbe: "#7fb5d9", kurz: "SCHULE", label: "Grundschule Hesepe" },
  bahnhof: { farbe: "#b08968", kurz: "BAHNHOF", label: "Bahnhof Hesepe" },
};
function stTypInfo(e) {
  const sonder = ST_SONDER[e.id];
  if (sonder) return sonder;
  return { farbe: ST_TYP_FARBE[e.typ] || "#a68d5f",
           kurz: ST_TYP_KURZ[e.typ] || "HAUS",
           label: e.name || "" };
}
function stZeichneGebaeude(e, bad) {
  const x = stPx(e.x - e.w / 2), y = stPy(e.y + e.d / 2);
  const w = stPx(e.x + e.w / 2) - x, h = stPy(e.y - e.d / 2) - y;
  const f = e.farbe || [200, 190, 170];
  const typ = stTypInfo(e);
  stCtx.fillStyle = stRgb(f[0], f[1], f[2]); stCtx.fillRect(x, y, w, h);
  // Typ-Farbstreifen an der Oberkante (Nordseite im Plan oben).
  const streifen = stClamp(ST_S.view.scale * 0.45, 3, 8);
  stCtx.fillStyle = typ.farbe;
  stCtx.fillRect(x, y, w, Math.min(streifen, h));
  stCtx.strokeStyle = "rgba(0,0,0,.35)"; stCtx.lineWidth = 1;
  stCtx.strokeRect(x + w * 0.18, y + h * 0.18, w * 0.64, h * 0.64);
  const sel = ST_S.selEl === e;
  stCtx.lineWidth = bad ? 4 : sel ? 3 : 1.5;
  stCtx.strokeStyle = bad ? "#e5483c" : sel ? "#f2b705" : "rgba(0,0,0,.6)";
  stCtx.strokeRect(x, y, w, h);
  // Tuerstrich an der Tuerwand (Gold, mittig).
  stCtx.fillStyle = "#f2b705";
  const tw = Math.max(8, 1.8 * ST_S.view.scale);
  if (e.tuer === "sued") stCtx.fillRect(x + w / 2 - tw / 2, y + h - 3, tw, 3);
  else stCtx.fillRect(x + w / 2 - tw / 2, y, tw, 3);
  // Kaufpunkt (Raute) und Person (Kreis), nur mit Ansprechperson echt.
  if (e.ansprechperson) {
    if (Array.isArray(e.kaufpunkt)) {
      const kx = stPx(e.kaufpunkt[0]), ky = stPy(e.kaufpunkt[1]);
      stCtx.fillStyle = "#3fc1d4"; stCtx.beginPath();
      stCtx.moveTo(kx, ky - 6); stCtx.lineTo(kx + 6, ky); stCtx.lineTo(kx, ky + 6); stCtx.lineTo(kx - 6, ky);
      stCtx.closePath(); stCtx.fill();
    }
    if (Array.isArray(e.person)) {
      const px2 = stPx(e.person[0]), py2 = stPy(e.person[1]);
      stCtx.fillStyle = "#d46ad4"; stCtx.beginPath(); stCtx.arc(px2, py2, 5, 0, 7); stCtx.fill();
      stCtx.strokeStyle = "#fff"; stCtx.lineWidth = 1.5; stCtx.stroke();
    }
  }
  // Privathaus-Los haus1 zusaetzlich gestrichelt violet umrahmen,
  // damit das kaufbare Los zwischen den Kulissen-Hausern auffindbar ist.
  if (e.id === "haus1" && w > 6 && h > 6) {
    stCtx.save();
    stCtx.strokeStyle = "#9a7fd4"; stCtx.lineWidth = 2.5;
    stCtx.setLineDash([8, 5]);
    stCtx.strokeRect(x - 4, y - 4, w + 8, h + 8);
    stCtx.setLineDash([]);
    stCtx.restore();
  }
  if (w > 34 && h > 16) {
    stCtx.fillStyle = "rgba(20,18,12,.9)";
    stCtx.font = '12px "Red Hat Text", system-ui, sans-serif';
    stCtx.fillText(e.name, x + 5, y + 16);
    // Typ-Kurzzeichen unten links auf hellem Grund (lesbar auf Beige).
    stCtx.font = 'bold 10px "Red Hat Text", system-ui, sans-serif';
    const kw = stCtx.measureText(typ.kurz).width;
    stCtx.fillStyle = "rgba(16,14,10,.85)";
    stCtx.fillRect(x + 3, y + h - 17, kw + 8, 14);
    stCtx.fillStyle = typ.farbe;
    stCtx.fillText(typ.kurz, x + 7, y + h - 6);
  }
  return { x, y, w, h };
}
function stMarkiereSynagoge(e) {
  const x = stPx(e.x - e.w / 2), y = stPy(e.y + e.d / 2);
  const w = stPx(e.x + e.w / 2) - x, h = stPy(e.y - e.d / 2) - y;
  stCtx.save();
  stCtx.strokeStyle = "#ffcf6b"; stCtx.lineWidth = 2.5; stCtx.setLineDash([7, 4]);
  stCtx.strokeRect(x - 3, y - 3, w + 6, h + 6);
  stCtx.setLineDash([]);
  if (w > 40) {
    stCtx.font = '11px "Red Hat Text", system-ui, sans-serif';
    const text = "Synagoge (SELECT = Security)";
    const tw = stCtx.measureText(text).width;
    stCtx.fillStyle = "rgba(25,21,16,.88)";
    stCtx.fillRect(x + 4, y + h + 4, tw + 10, 18);
    stCtx.fillStyle = "#ffcf6b";
    stCtx.fillText(text, x + 9, y + h + 17);
  }
  stCtx.restore();
}
// Feste Orte im Weltplan: Heim-Bulli-Stellplatz suedlich der Halle und
// die Zapfzone an der Tankstelle (Lage aus den Dorf-Daten).
const ST_BULLI_X = -6.5, ST_BULLI_Y = -15.5;
function stKennzeichen(text, px, py, farbe) {
  stCtx.font = 'bold 11px "Red Hat Display", system-ui, sans-serif';
  const tw = stCtx.measureText(text).width;
  stCtx.fillStyle = "rgba(10,22,20,.92)";
  stCtx.fillRect(px - tw / 2 - 6, py - 14, tw + 12, 18);
  stCtx.fillStyle = farbe;
  stCtx.fillText(text, px - tw / 2, py);
}
function stMarkiereHeimBulli() {
  const cx = stPx(ST_BULLI_X), cy = stPy(ST_BULLI_Y);
  const s = ST_S.view.scale;
  const w = Math.max(16, 1.9 * s), h = Math.max(28, 4.4 * s);
  if (cx < -w || cx > ST_W + w || cy < -h - 30 || cy > ST_H + h) return;
  stCtx.save();
  // Parkrahmen um den Stellplatz.
  const rw = Math.max(24, 2.8 * s), rh = Math.max(38, 5.4 * s);
  stCtx.strokeStyle = "rgba(46,196,182,.85)"; stCtx.lineWidth = 2;
  stCtx.setLineDash([6, 4]);
  stCtx.strokeRect(cx - rw / 2, cy - rh / 2, rw, rh);
  stCtx.setLineDash([]);
  // Fahrzeug von oben: tuerkiser Kleinbus, Front nach Norden (oben).
  stCtx.fillStyle = "rgba(0,0,0,.35)";
  stCtx.fillRect(cx - w / 2 + 3, cy - h / 2 + 4, w, h);
  stCtx.fillStyle = "#17b3a2";
  stCtx.beginPath();
  stCtx.roundRect(cx - w / 2, cy - h / 2, w, h, Math.min(7, w / 3));
  stCtx.fill();
  stCtx.strokeStyle = "#083b35"; stCtx.lineWidth = 2; stCtx.stroke();
  stCtx.fillStyle = "#0b3b36";
  const radW = Math.max(4, 0.35 * s), radH = Math.max(7, 0.9 * s);
  for (const [rx, ry] of [[-w / 2 - radW / 2, -h * 0.3], [w / 2 - radW / 2, -h * 0.3],
                         [-w / 2 - radW / 2, h * 0.22], [w / 2 - radW / 2, h * 0.22]]) {
    stCtx.fillRect(cx + rx, cy + ry, radW, radH);
  }
  stCtx.fillStyle = "#bdf3ec";
  stCtx.fillRect(cx - w * 0.38, cy - h / 2 + Math.max(4, 0.5 * s), w * 0.76, Math.max(4, 0.7 * s));
  stCtx.fillRect(cx - w * 0.38, cy + h / 2 - Math.max(9, 1.2 * s), w * 0.76, Math.max(4, 0.7 * s));
  stKennzeichen("Heim-Bulli", cx, cy - rh / 2 - 6, "#7ef0dd");
  stCtx.restore();
}
function stMarkiereZapfzone() {
  const geb = ST_S.village ? ST_S.village.gebaeude : [];
  const tank = geb.find((e) => e.id === "tankstelle");
  if (!tank) return;
  const punkt = Array.isArray(tank.kaufpunkt) ? tank.kaufpunkt : [tank.x, tank.y];
  const cx = stPx(punkt[0]), cy = stPy(punkt[1]);
  const s = ST_S.view.scale;
  const w = Math.max(36, 5 * s), h = Math.max(26, 3.5 * s);
  if (cx < -w || cx > ST_W + w || cy < -h - 34 || cy > ST_H + h + 30) return;
  stCtx.save();
  stCtx.fillStyle = "rgba(242,140,40,.20)";
  stCtx.fillRect(cx - w / 2, cy - h / 2, w, h);
  stCtx.strokeStyle = "#f28c28"; stCtx.lineWidth = 2.5; stCtx.setLineDash([8, 5]);
  stCtx.strokeRect(cx - w / 2, cy - h / 2, w, h);
  stCtx.setLineDash([]);
  // Zapfsäule als kleines Piktogramm in der Mitte.
  const pw = 12, ph = 18;
  stCtx.fillStyle = "#f28c28";
  stCtx.fillRect(cx - pw / 2, cy - ph / 2, pw, ph);
  stCtx.strokeStyle = "#fff3e2"; stCtx.lineWidth = 1.5;
  stCtx.strokeRect(cx - pw / 2, cy - ph / 2, pw, ph);
  stCtx.fillStyle = "#fff3e2";
  stCtx.fillRect(cx - 3, cy - ph / 2 + 3, 6, 5);
  stKennzeichen("Zapfzone · Volltanken 10 EUR · KREUZ", cx, cy + h / 2 + 20, "#ffb066");
  stCtx.restore();
}
function stZeichneStrasse(e, bad) {
  const x = stPx(e.x - e.w / 2), y = stPy(e.y + e.d / 2);
  const w = stPx(e.x + e.w / 2) - x, h = stPy(e.y - e.d / 2) - y;
  const gehweg = e.id.startsWith("gehweg");
  stCtx.fillStyle = gehweg ? "#8a8578" : e.id === "torweg" ? "#6b6558" : "#3a3d40";
  stCtx.fillRect(x, y, w, h);
  if (e.id === "hauptstrasse" && w > 30) {
    stCtx.strokeStyle = "#d9c98a"; stCtx.lineWidth = 2; stCtx.setLineDash([10, 8]);
    stCtx.beginPath(); stCtx.moveTo(x + 4, y + h / 2); stCtx.lineTo(x + w - 4, y + h / 2); stCtx.stroke();
    stCtx.setLineDash([]);
    // Fahrspuren: Nordseite (oben) nach Westen, Suedseite nach Osten.
    stCtx.strokeStyle = "rgba(232,217,138,.55)"; stCtx.lineWidth = 1.5;
    for (const fy of [h * 0.25, h * 0.75]) {
      stCtx.beginPath(); stCtx.moveTo(x + 4, y + fy); stCtx.lineTo(x + w - 4, y + fy); stCtx.stroke();
    }
    const pfeil = (mitteX, mitteY, richtung) => {
      const laenge = Math.min(26, Math.max(10, w * 0.06));
      const spitzeX = mitteX + richtung * laenge / 2;
      stCtx.beginPath();
      stCtx.moveTo(spitzeX - richtung * laenge, mitteY);
      stCtx.lineTo(spitzeX, mitteY);
      stCtx.moveTo(spitzeX - richtung * 7, mitteY - 5);
      stCtx.lineTo(spitzeX, mitteY);
      stCtx.lineTo(spitzeX - richtung * 7, mitteY + 5);
      stCtx.stroke();
    };
    stCtx.strokeStyle = "#e8d98a"; stCtx.lineWidth = 2.5;
    const anzPfeile = w > 260 ? 3 : 1;
    for (let i = 0; i < anzPfeile; i++) {
      const fx = anzPfeile === 1 ? 0.5 : 0.22 + i * 0.28;
      pfeil(x + w * fx, y + h * 0.25, -1);
      pfeil(x + w * fx, y + h * 0.75, 1);
    }
    if (w > 180 && h > 26) {
      stCtx.fillStyle = "rgba(232,217,138,.95)"; stCtx.font = "11px system-ui";
      stCtx.fillText("WEST", x + 8, y + 14);
      stCtx.fillText("OST", x + w - 34, y + h - 6);
    }
  }
  const sel = ST_S.selEl === e;
  stCtx.lineWidth = bad ? 4 : sel ? 3 : 1.5;
  stCtx.strokeStyle = bad ? "#e5483c" : sel ? "#f2b705" : "rgba(255,255,255,.35)";
  stCtx.strokeRect(x, y, w, h);
  return { x, y, w, h };
}
function stDraw() {
  const v = ST_S.view;
  stCtx.fillStyle = "#20291f"; stCtx.fillRect(0, 0, ST_W, ST_H);
  const wx0 = v.cx - ST_W / 2 / v.scale, wx1 = v.cx + ST_W / 2 / v.scale;
  const wy0 = v.cy - ST_H / 2 / v.scale, wy1 = v.cy + ST_H / 2 / v.scale;
  const schritt = v.scale >= 7 ? 1 : 5;
  stCtx.lineWidth = 1;
  for (let gx = Math.ceil(wx0 / schritt) * schritt; gx <= wx1; gx += schritt) {
    const haupt = Math.round(gx) % 5 === 0;
    stCtx.strokeStyle = haupt ? "rgba(220,210,170,.20)" : "rgba(220,210,170,.07)";
    stCtx.beginPath(); stCtx.moveTo(stPx(gx), 0); stCtx.lineTo(stPx(gx), ST_H); stCtx.stroke();
    if (haupt) { stCtx.fillStyle = "rgba(220,210,170,.55)"; stCtx.font = "11px system-ui";
      stCtx.fillText(zahl(gx) + "", stPx(gx) + 3, 14); }
  }
  for (let gy = Math.ceil(wy0 / schritt) * schritt; gy <= wy1; gy += schritt) {
    const haupt = Math.round(gy) % 5 === 0;
    stCtx.strokeStyle = haupt ? "rgba(220,210,170,.20)" : "rgba(220,210,170,.07)";
    stCtx.beginPath(); stCtx.moveTo(0, stPy(gy)); stCtx.lineTo(ST_W, stPy(gy)); stCtx.stroke();
    if (haupt) { stCtx.fillStyle = "rgba(220,210,170,.55)"; stCtx.font = "11px system-ui";
      stCtx.fillText(zahl(gy) + "", 5, stPy(gy) - 3); }
  }
  if (ST_S.modus !== "halle" && ST_S.village) {
    for (const s of ST_S.village.strassen) stZeichneStrasse(s, false);
  }
  let selBox = null;
  const warn = stWarnungen();
  if (ST_S.modus !== "dorf" && ST_S.scene) {
    const boden = ST_S.scene.elements.find((e) => e.id === "boden");
    if (boden) { const b = stZeichneZone(boden, false); if (ST_S.selEl === boden) selBox = stBoxOf(boden); }
    for (const e of ST_S.scene.elements) {
      if (e.id === "boden") continue;
      stZeichneZone(e, warn.offender.has("zone:" + e.id));
      if (e.id === "synagoge") stMarkiereSynagoge(e);
      if (ST_S.selEl === e) selBox = stBoxOf(e);
    }
    // Hallenwandlinie wie im Raumbild.
    stCtx.strokeStyle = "#cfc8b0"; stCtx.lineWidth = 3;
    stCtx.strokeRect(stPx(-14.2), stPy(8.2), stPx(14.2) - stPx(-14.2), stPy(-8.2) - stPy(8.2));
  }
  if (ST_S.modus !== "halle" && ST_S.village) {
    for (const e of ST_S.village.gebaeude) {
      stZeichneGebaeude(e, warn.offender.has("gebaeude:" + e.id));
      if (ST_S.selEl === e) selBox = stBoxOf(e);
    }
    for (const s of ST_S.village.strassen) {
      if (warn.offender.has("strasse:" + s.id)) stZeichneStrasse(s, true);
      if (ST_S.selEl === s) selBox = stBoxOf(s);
    }
  }
  if (selBox) {
    const hx = stPx(selBox.x1), hy = stPy(selBox.y0);
    stCtx.fillStyle = "#f2b705"; stCtx.strokeStyle = "#191510"; stCtx.lineWidth = 1.5;
    stCtx.fillRect(hx - 6, hy - 6, 12, 12); stCtx.strokeRect(hx - 6, hy - 6, 12, 12);
  }
  stMarkiereHeimBulli();
  if (ST_S.modus !== "halle") stMarkiereZapfzone();
  stCtx.fillStyle = "#cfc8b0";
  stCtx.font = '13px "Red Hat Text", system-ui, sans-serif';
  stCtx.fillText("N ↑", 10, ST_H - 10);
  stWarnListe(warn.lines);
}
function stBoxOf(e) { return stRectOf(e); }
function stCanvasWorld(ev) {
  const r = stCanvas.getBoundingClientRect();
  const cxp = (ev.clientX - r.left) * ST_W / r.width;
  const cyp = (ev.clientY - r.top) * ST_H / r.height;
  return {
    x: ST_S.view.cx + (cxp - ST_W / 2) / ST_S.view.scale,
    y: ST_S.view.cy - (cyp - ST_H / 2) / ST_S.view.scale,
    px: cxp, py: cyp,
  };
}
function stElMax(art, feld) {
  if (art === "strasse" && (feld === "w" || feld === "d")) return 120;
  return feld === "w" || feld === "d" ? 40 : 0;
}
function stKlemme(el, art) {
  if (art === "zone") {
    el.x = stClamp(el.x, -30, 30); el.y = stClamp(el.y, -25, 25);
  } else {
    el.x = stClamp(el.x, -80, 80); el.y = stClamp(el.y, -90, 40);
  }
  el.w = stClamp(el.w, 0.5, stElMax(art, "w"));
  el.d = stClamp(el.d, 0.5, stElMax(art, "d"));
}
function stHistStand() {
  return JSON.stringify({ s: ST_S.scene, v: ST_S.village });
}
function stHistKnoepfe() {
  const u = $("btnUndo"), r = $("btnRedo");
  if (u) u.disabled = ST_S.hist.length < 2;
  if (r) r.disabled = !ST_S.histRedo.length;
}
function stHistMerken() {
  if (ST_S.histBusy) return;
  clearTimeout(ST_S.histTimer);
  ST_S.histTimer = setTimeout(() => {
    const stand = stHistStand();
    if (ST_S.hist[ST_S.hist.length - 1] !== stand) {
      ST_S.hist.push(stand);
      if (ST_S.hist.length > 50) ST_S.hist.shift();
      ST_S.histRedo = [];
      stHistKnoepfe();
    }
  }, 500);
}
function stHistAnwenden(stand) {
  let d = null;
  try { d = JSON.parse(stand); } catch (e) { return; }
  ST_S.histBusy = true;
  ST_S.scene = d.s; ST_S.village = d.v;
  ST_S.histBusy = false;
  ST_S.dirtyHalle = true; ST_S.dirtyDorf = true;
  const liste = stListeFuerModus();
  const it = liste.find((x) => ST_S.selEl && x.el.id === ST_S.selEl.id && x.art === ST_S.selArt);
  if (it) ST_S.selEl = it.el;
  stAuswahlFuellen(); stSyncInspektor(); stDraw();
}
function stUndo() {
  clearTimeout(ST_S.histTimer);
  if (ST_S.hist.length < 2) return;
  ST_S.histRedo.push(ST_S.hist.pop());
  stHistAnwenden(ST_S.hist[ST_S.hist.length - 1]);
  stHistKnoepfe();
  stStatus("Rückgängig: vorheriger Stand wiederhergestellt (noch nicht gespeichert).");
}
function stRedo() {
  clearTimeout(ST_S.histTimer);
  if (!ST_S.histRedo.length) return;
  const stand = ST_S.histRedo.pop();
  ST_S.hist.push(stand);
  stHistAnwenden(stand);
  stHistKnoepfe();
  stStatus("Wiederholt: Stand erneut angewendet (noch nicht gespeichert).");
}
function stMarkDirty(art) {
  if (art === "zone") ST_S.dirtyHalle = true; else ST_S.dirtyDorf = true;
  stHistMerken();
}
function stTreffer(wx, wy) {
  const inEl = (e) => Math.abs(wx - e.x) <= e.w / 2 && Math.abs(wy - e.y) <= e.d / 2;
  if (ST_S.modus !== "dorf" && ST_S.scene) {
    const els = ST_S.scene.elements;
    for (let i = els.length - 1; i >= 0; i--) {
      if (els[i].id === "boden") continue;
      if (inEl(els[i])) return { art: "zone", el: els[i] };
    }
  }
  if (ST_S.modus !== "halle" && ST_S.village) {
    const geb = ST_S.village.gebaeude;
    for (let i = geb.length - 1; i >= 0; i--) if (inEl(geb[i])) return { art: "gebaeude", el: geb[i] };
    const str = ST_S.village.strassen;
    for (let i = str.length - 1; i >= 0; i--) if (STRASSEN_IDS_ST.includes(str[i].id) && inEl(str[i])) return { art: "strasse", el: str[i] };
  }
  if (ST_S.modus !== "dorf" && ST_S.scene) {
    const boden = ST_S.scene.elements.find((e) => e.id === "boden");
    if (boden && inEl(boden)) return { art: "zone", el: boden };
  }
  return null;
}
const STRASSEN_IDS_ST = ["torweg", "hauptstrasse", "gehweg_nord", "gehweg_sued"];

// ---------------- Zeigen, Ziehen, Zoomen, Tasten ----------------
function stNudge(dx, dy) {
  const e = ST_S.selEl; if (!e) return;
  e.x = stSnap(e.x + dx); e.y = stSnap(e.y + dy);
  stKlemme(e, ST_S.selArt); stMarkDirty(ST_S.selArt);
  stSyncInspektor(); stDraw();
}
stCanvas.addEventListener("pointerdown", (ev) => {
  stCanvas.focus();
  const p = stCanvasWorld(ev);
  const r = stCanvas.getBoundingClientRect();
  const faktorPx = ST_W / r.width;
  if (ev.button === 1 || ST_S.space) {
    ST_S.drag = { mode: "pan", startX: ev.clientX, startY: ev.clientY,
                  cx0: ST_S.view.cx, cy0: ST_S.view.cy, faktorPx };
    stCanvas.setPointerCapture(ev.pointerId); ev.preventDefault(); return;
  }
  if (ST_S.selEl) {
    const hx = stPx(ST_S.selEl.x + ST_S.selEl.w / 2);
    const hy = stPy(ST_S.selEl.y - ST_S.selEl.d / 2);
    if (Math.abs(p.px - hx) <= 12 && Math.abs(p.py - hy) <= 12) {
      const e = ST_S.selEl;
      ST_S.drag = { mode: "resize", el: e, art: ST_S.selArt,
                    x0: e.x - e.w / 2, y1: e.y + e.d / 2 };
      stCanvas.setPointerCapture(ev.pointerId); ev.preventDefault(); return;
    }
  }
  const hit = stTreffer(p.x, p.y);
  if (hit) {
    stSelect(hit.art, hit.el);
    ST_S.drag = { mode: "move", el: hit.el, art: hit.art,
                  dx: p.x - hit.el.x, dy: p.y - hit.el.y };
  } else {
    ST_S.drag = { mode: "pan", startX: ev.clientX, startY: ev.clientY,
                  cx0: ST_S.view.cx, cy0: ST_S.view.cy, faktorPx };
  }
  stCanvas.setPointerCapture(ev.pointerId);
});
function stKoordAktualisieren(p) {
  const el = $("studioKoord");
  if (!el) return;
  const hit = stTreffer(p.x, p.y);
  const was = hit ? " · " + hit.el.name + " (" + hit.el.id + ")" : "";
  el.textContent = "X " + p.x.toFixed(1) + " m · Y " + p.y.toFixed(1) +
    " m" + was;
}
stCanvas.addEventListener("pointermove", (ev) => {
  stKoordAktualisieren(stCanvasWorld(ev));
  const d = ST_S.drag; if (!d) return;
  if (d.mode === "pan") {
    ST_S.view.cx = d.cx0 - (ev.clientX - d.startX) * d.faktorPx / ST_S.view.scale;
    ST_S.view.cy = d.cy0 + (ev.clientY - d.startY) * d.faktorPx / ST_S.view.scale;
    stDraw(); return;
  }
  const p = stCanvasWorld(ev);
  const e = d.el;
  if (d.mode === "move") {
    e.x = stSnap(p.x - d.dx); e.y = stSnap(p.y - d.dy);
  } else if (d.mode === "resize") {
    const nw = stClamp(stSnap(p.x - d.x0), 0.5, stElMax(d.art, "w"));
    const nd = stClamp(stSnap(d.y1 - p.y), 0.5, stElMax(d.art, "d"));
    e.w = nw; e.d = nd; e.x = d.x0 + nw / 2; e.y = d.y1 - nd / 2;
  }
  stKlemme(e, d.art); stMarkDirty(d.art);
  stSyncInspektor(); stDraw();
});
const stDragEnde = () => { ST_S.drag = null; };
stCanvas.addEventListener("pointerup", stDragEnde);
stCanvas.addEventListener("pointercancel", stDragEnde);
stCanvas.addEventListener("wheel", (ev) => {
  ev.preventDefault();
  const p = stCanvasWorld(ev);
  stZoomUm(ev.deltaY < 0 ? 1.12 : 1 / 1.12, p.px, p.py);
}, { passive: false });
stCanvas.addEventListener("dblclick", () => { stFit(); stDraw(); });
// Capture-Phase: Leertaste/Pfeile gehoeren dem Plan, wenn er den Fokus hat
// (sonst wuerde die Dashboard-Auswahl die Ansicht wechseln).
stCanvas.addEventListener("keydown", (ev) => {
  const k = ev.key;
  if (k === " ") { ST_S.space = true; ev.preventDefault(); ev.stopPropagation(); return; }
  const s = ev.shiftKey ? 0.1 : 0.5;
  let handled = true;
  if (k === "+" || k === "=") stZoomUm(1.2);
  else if (k === "-" || k === "_") stZoomUm(1 / 1.2);
  else if (k === "ArrowUp" || k === "w" || k === "W") stNudge(0, s);
  else if (k === "ArrowDown" || k === "s" || k === "S") stNudge(0, -s);
  else if (k === "ArrowLeft" || k === "a" || k === "A") stNudge(-s, 0);
  else if (k === "ArrowRight" || k === "d" || k === "D") stNudge(s, 0);
  else handled = false;
  if (handled) { ev.preventDefault(); ev.stopPropagation(); }
}, true);
stCanvas.addEventListener("keyup", (ev) => {
  if (ev.key === " ") { ST_S.space = false; ev.preventDefault(); ev.stopPropagation(); }
}, true);
window.addEventListener("blur", () => { ST_S.space = false; });

// ---------------- Inspektor ----------------
function stListeFuerModus() {
  const out = [];
  if (ST_S.modus !== "dorf" && ST_S.scene)
    ST_S.scene.elements.forEach((el, i) => out.push({ art: "zone", el, idx: i, label: "Halle: " + el.name }));
  if (ST_S.modus !== "halle" && ST_S.village) {
    ST_S.village.gebaeude.forEach((el, i) => out.push({ art: "gebaeude", el, idx: i, label: "Dorf: " + el.name + " (" + el.id + ")" }));
    ST_S.village.strassen.forEach((el, i) => out.push({ art: "strasse", el, idx: i, label: "Straße: " + el.name }));
  }
  return out;
}
function stAuswahlFuellen() {
  const sel = $("inspAuswahl");
  const liste = stListeFuerModus();
  sel.innerHTML = liste.map((it) =>
    `<option value="${esc(it.art)}:${it.idx}">${esc(it.label)}</option>`).join("");
  if (ST_S.selEl) {
    const i = liste.findIndex((it) => it.el === ST_S.selEl);
    if (i >= 0) sel.selectedIndex = i;
  }
}
function stSelect(art, el) {
  ST_S.selArt = art; ST_S.selEl = el;
  stAuswahlFuellen(); stSyncInspektor(); stDraw();
}
function stSyncInspektor(skipId) {
  const e = ST_S.selEl, art = ST_S.selArt;
  const set = (id, val) => { const el = $(id); if (el && document.activeElement !== el) el.value = val; };
  $("inspTitel").textContent = e ? e.name : "–";
  $("feldZone").style.display = art === "zone" ? "flex" : "none";
  $("feldGeb").style.display = art === "gebaeude" ? "flex" : "none";
  const nameEl = $("inspName");
  nameEl.readOnly = art === "zone";
  nameEl.title = art === "zone" ? "Zonennamen stehen fest (scene.json)." : "";
  if (skipId !== "inspName") nameEl.value = e ? (e.name || "") : "";
  if (!e) return;
  set("inspX", e.x); set("inspY", e.y); set("inspW", e.w); set("inspD", e.d);
  if (art === "zone") {
    set("inspH", e.h); set("inspZ0", e.z0); set("inspPattern", String(e.pattern));
    set("inspFarbeA", stHex([e.r, e.g, e.b])); set("inspFarbeB", stHex([e.r2, e.g2, e.b2]));
    $("inspArt").textContent = "Hallenzone aus scene.json · Muster " +
      ["Einfach", "Karo", "Streifen", "Bretter", "Stein", "Rauten"][e.pattern] +
      " · Fläche in der Halle (Bodenmatte).";
  } else if (art === "gebaeude") {
    set("inspFarbe", stHex(e.farbe || [200, 190, 170]));
    set("inspTyp", e.typ); set("inspTuer", e.tuer); set("inspPerson", e.ansprechperson || "");
    set("inspKx", (e.kaufpunkt || [0, 0])[0]); set("inspKy", (e.kaufpunkt || [0, 0])[1]);
    set("inspPx", (e.person || [0, 0])[0]); set("inspPy", (e.person || [0, 0])[1]);
    $("inspArt").textContent = e.ansprechperson
      ? `Dorfgebäude mit Ansprechperson ${e.ansprechperson}: Kaufpunkt (${zahl(e.kaufpunkt[0])}, ${zahl(e.kaufpunkt[1])}), Person (${zahl(e.person[0])}, ${zahl(e.person[1])}) – als Raute und Kreis auf dem Plan.`
      : "Wohnhaus ohne Ansprechperson in village.json (Kulisse, kein Kaufpunkt).";
  } else {
    $("inspArt").textContent = "Straßen- oder Gehwegabschnitt aus village.json.";
  }
  set("inspTextur", e.textur || "");
  stTexturVorschau(e.textur || "");
  stKachelMarkieren(e.textur || "");
}
function stTexturVorschau(name) {
  const img = $("inspTexturBild");
  if (!name) { img.style.display = "none"; img.removeAttribute("src"); return; }
  img.src = "/api/texture?name=" + encodeURIComponent(name);
  img.alt = "CC0-Textur " + name;
  img.style.display = "block";
}
function stKachelMarkieren(name) {
  document.querySelectorAll("#texKacheln .texkachel").forEach((k) => {
    k.classList.toggle("an", k.dataset.name === name);
  });
}
function stSetTextur(name) {
  const e = ST_S.selEl; if (!e) return;
  if (name) e.textur = name; else delete e.textur;
  stMarkDirty(ST_S.selArt);
  $("inspTextur").value = name;
  stTexturVorschau(name); stKachelMarkieren(name); stDraw();
}
function stBaueTexturListe() {
  const sel = $("inspTextur");
  const rest = [...sel.querySelectorAll("option")].slice(1);
  rest.forEach((o) => o.remove());
  for (const t of ST_S.textures) {
    const o = document.createElement("option");
    o.value = t.name; o.textContent = t.motiv + (t.fassung === "ps2" ? " (PS2)" : "");
    sel.appendChild(o);
  }
  $("texKacheln").innerHTML = ST_S.textures.map((t) =>
    `<button type="button" class="texkachel" data-name="${esc(t.name)}" title="${esc(t.name)}">` +
    `<img src="${esc(t.url)}" alt="${esc(t.motiv)}" loading="lazy">` +
    `<figcaption>${esc(t.motiv)}<br>${t.fassung === "ps2" ? "PS2-Fassung" : "Original"} · ${bytesFmt(t.bytes)}</figcaption></button>`).join("");
}
function stNumFeld(id, lesen, schreiben, art) {
  $(id).addEventListener("input", (ev) => {
    const v = parseFloat(ev.target.value);
    if (!Number.isFinite(v)) return;
    schreiben(v);
    if (ST_S.selEl) { stKlemme(ST_S.selEl, art || ST_S.selArt); stMarkDirty(art || ST_S.selArt); }
    stDraw();
  });
}
function stBindeInspektor() {
  $("inspAuswahl").addEventListener("change", (ev) => {
    const [art, idx] = ev.target.value.split(":");
    const liste = stListeFuerModus();
    const it = liste.find((x) => x.art === art && String(x.idx) === idx);
    if (it) stSelect(it.art, it.el);
  });
  $("inspName").addEventListener("input", (ev) => {
    if (!ST_S.selEl || ST_S.selArt === "zone") return;
    ST_S.selEl.name = ev.target.value;
    $("inspTitel").textContent = ev.target.value;
    stMarkDirty(ST_S.selArt); stDraw();
  });
  stNumFeld("inspX", null, (v) => { ST_S.selEl.x = stSnap(v); });
  stNumFeld("inspY", null, (v) => { ST_S.selEl.y = stSnap(v); });
  stNumFeld("inspW", null, (v) => { ST_S.selEl.w = stSnap(v); });
  stNumFeld("inspD", null, (v) => { ST_S.selEl.d = stSnap(v); });
  stNumFeld("inspH", null, (v) => { ST_S.selEl.h = Math.round(v * 100) / 100; }, "zone");
  stNumFeld("inspZ0", null, (v) => { ST_S.selEl.z0 = Math.round(v * 100) / 100; }, "zone");
  stNumFeld("inspKx", null, (v) => { ST_S.selEl.kaufpunkt[0] = stSnap(v); }, "gebaeude");
  stNumFeld("inspKy", null, (v) => { ST_S.selEl.kaufpunkt[1] = stSnap(v); }, "gebaeude");
  stNumFeld("inspPx", null, (v) => { ST_S.selEl.person[0] = stSnap(v); }, "gebaeude");
  stNumFeld("inspPy", null, (v) => { ST_S.selEl.person[1] = stSnap(v); }, "gebaeude");
  const fest = (id, fn, art) => $(id).addEventListener("change", (ev) => {
    if (!ST_S.selEl) return;
    fn(ev.target.value);
    stMarkDirty(art || ST_S.selArt);
    stSyncInspektor(); stDraw();
  });
  fest("inspPattern", (v) => { ST_S.selEl.pattern = +v; }, "zone");
  fest("inspTyp", (v) => { ST_S.selEl.typ = v; }, "gebaeude");
  fest("inspTuer", (v) => { ST_S.selEl.tuer = v; }, "gebaeude");
  fest("inspPerson", (v) => { ST_S.selEl.ansprechperson = v; }, "gebaeude");
  const farbe = (id, fn, art) => $(id).addEventListener("input", (ev) => {
    if (!ST_S.selEl) return;
    fn(stUnhex(ev.target.value));
    stMarkDirty(art || ST_S.selArt); stDraw();
  });
  farbe("inspFarbeA", (a) => { [ST_S.selEl.r, ST_S.selEl.g, ST_S.selEl.b] = a; }, "zone");
  farbe("inspFarbeB", (a) => { [ST_S.selEl.r2, ST_S.selEl.g2, ST_S.selEl.b2] = a; }, "zone");
  farbe("inspFarbe", (a) => { ST_S.selEl.farbe = a; }, "gebaeude");
  $("inspTextur").addEventListener("change", (ev) => stSetTextur(ev.target.value));
  $("texKacheln").addEventListener("click", (ev) => {
    const k = ev.target.closest(".texkachel");
    if (k) stSetTextur(k.dataset.name);
  });
}
function stStatus(text) { const el = $("studioStatus"); if (el) el.textContent = text; }
async function stPostJson(url, body) {
  const res = await fetch(url, { method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(body) });
  const data = await res.json().catch(() => ({}));
  if (!res.ok || data.ok === false)
    throw new Error(data.error || ("HTTP " + res.status));
  return data;
}
async function stHoleJson(url) {
  const res = await fetch(url);
  if (!res.ok) throw new Error("HTTP " + res.status);
  return res.json();
}
function stExportSzene() {
  const istDorf = ST_S.modus === "dorf";
  const daten = istDorf ? ST_S.village : ST_S.scene;
  const name = istDorf ? "village.json" : "scene.json";
  if (!daten) { stStatus("Keine Szene zum Exportieren geladen."); return; }
  const blob = new Blob([JSON.stringify(daten, null, 2)], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(url), 2000);
  stStatus(name + " exportiert. Zum Übernehmen bitte speichern.");
}
function stImportSzene(ev) {
  const file = ev.target.files && ev.target.files[0];
  ev.target.value = "";
  if (!file) return;
  file.text().then((text) => {
    let daten = null;
    try { daten = JSON.parse(text); } catch (e) {
      stStatus("Import fehlgeschlagen: keine gültige JSON-Datei."); return;
    }
    if (daten && Array.isArray(daten.gebaeude) && Array.isArray(daten.strassen)) {
      ST_S.village = daten;
    } else if (daten && Array.isArray(daten.elements)) {
      ST_S.scene = daten;
    } else {
      stStatus("Import fehlgeschlagen: Datei braucht 'elements' (Halle) oder 'gebaeude'/'strassen' (Dorf).");
      return;
    }
    ST_S.dirtyHalle = true;
    ST_S.dirtyDorf = true;
    stHistMerken();
    stAuswahlFuellen();
    stSyncInspektor();
    stDraw();
    stStatus("Import geladen (noch nicht gespeichert). Inhalt prüfen und speichern.");
  }).catch(() => stStatus("Import fehlgeschlagen: Datei nicht lesbar."));
}
async function stSpeichernHalle() {
  if (!ST_S.scene) return;
  stStatus("Halle wird gespeichert …");
  try {
    const d = await stPostJson("/api/scene", ST_S.scene);
    ST_S.dirtyHalle = false;
    stStatus(d.message || "Halle gespeichert.");
    if (typeof ladeSzene === "function") ladeSzene();
    if (typeof ladeDashboard === "function") ladeDashboard();
  } catch (e) { stStatus("Speichern fehlgeschlagen: " + e.message); }
}
async function stSpeichernDorf() {
  if (!ST_S.village) return;
  stStatus("Dorf wird gespeichert …");
  try {
    const d = await stPostJson("/api/village", ST_S.village);
    ST_S.dirtyDorf = false;
    stStatus(d.message || "Dorf gespeichert.");
    if (typeof ladeDashboard === "function") ladeDashboard();
  } catch (e) { stStatus("Speichern fehlgeschlagen: " + e.message); }
}
async function stLadeWelt(neuZeichnen) {
  const [sz, vf, tx] = await Promise.allSettled([
    stHoleJson("/api/scene"), stHoleJson("/api/village"), stHoleJson("/api/textures"),
  ]);
  if (sz.status === "fulfilled") ST_S.scene = sz.value;
  if (vf.status === "fulfilled") ST_S.village = vf.value;
  if (tx.status === "fulfilled") { ST_S.textures = tx.value.texturen || []; stBaueTexturListe(); }
  if (sz.status === "rejected" || vf.status === "rejected")
    stStatus("Welt-Daten nicht vollständig ladbar (Server prüfen).");
  const liste = stListeFuerModus();
  let hedef = null;
  if (ST_S.selEl) hedef = liste.find((it) => it.el.id === ST_S.selEl.id && it.art === ST_S.selArt);
  const it = hedef || liste.find((x) => x.art === "zone" && x.el.id === "schlaf") ||
             liste.find((x) => x.art === "gebaeude") || liste[0];
  if (neuZeichnen !== false) stFit();
  if (it) { ST_S.selArt = it.art; ST_S.selEl = it.el; }
  ST_S.dirtyHalle = false; ST_S.dirtyDorf = false;
  stAuswahlFuellen(); stSyncInspektor(); stDraw();
  ST_S.hist = [stHistStand()];
  ST_S.histRedo = [];
  stHistKnoepfe();
}

// ---------------- Lua-Regel-Bausteine ----------------
const ST_LUA_KATFARBE = { tempo: "Spieltempo & Tagesuhr",
                          steuer: "Steuer & Geld", handel: "Dorf-Handel & Margen",
                          waffen: "Waffen & Baumarkt",
                          synagoge: "Synagoge & Events",
                          upgrades: "Upgrades an Werkbank & Anmeldung",
                          kartoffel: "Kartoffel-Strafe & Herr Eisencode",
                          roulette: "Illegales Roulette (Halle)",
                          privat: "Privathaus, Auto, Einbruch & Reha",
                          kern: "Personal, Meilensteine & Events" };
const ST_PRESETS = {
  entspannt: {
    woche_sekunden: 360, steuer_woche_sek: 360, tag_dauer_sek: 1440,
    ziel_dauer_sek: 300,
  },
  standard: {
    woche_sekunden: 240, steuer_woche_sek: 240, tag_dauer_sek: 720,
    ziel_dauer_sek: 180,
  },
  hektisch: {
    woche_sekunden: 90, steuer_woche_sek: 90, tag_dauer_sek: 240,
    ziel_dauer_sek: 60,
  },
  schnelltest: {
    woche_sekunden: 60, steuer_woche_sek: 60, tag_dauer_sek: 240,
    ziel_dauer_sek: 60, wochengeld_pro_bewohner: 5, betreuer_kosten: 10,
    zuweisungs_kosten: 2, beschwerde_antwort: 5, beschwerde_zahlen: 8,
    anzeige_zahlen: 10, bankkredit_limit: 50, bankkredit_an: true,
    dorf_bank_kredit: 50, dorf_bank_strafe: 20, dorf_reinigung: 4,
    dorf_werkzeug: 6, dorf_essen: 3, dorf_sprit: 5,
    dorf_liefer_reinigung: 6, dorf_liefer_werkzeug: 8,
    dorf_liefer_kueche: 8, dorf_liefer_fahrzeug: 6,
    upgrade_betten: 20, upgrade_tempo: 25, upgrade_bot: 40,
    upgrade_qualitaet: 30,
    synagoge_belohnung_geld: 30, synagoge_belohnung_ruf: 3,
    synagoge_ruf_kosten: 2, synagoge_wiederholung: 30,
    telefon_erster_anruf: 20, telefon_wiederholung: 30,
    preis_messer: 5, preis_schlaeger: 8,
    kartoffel_min: 5, kartoffel_max: 10, kartoffel_sek: 1,
    kartoffel_lohn_cent: 5, eisencode_chance: 80, eisencode_sek: 120,
    roulette_intervall_sek: 45, roulette_erster_sek: 30,
    roulette_einsatz1: 2, roulette_einsatz2: 5, roulette_einsatz3: 10,
    priv_haus_stufe1: 100, priv_auto_stufe1: 80,
    seminar_kosten: 200, entzug_dauer_sek: 60,
  },
  hardcore: {
    woche_sekunden: 240, steuer_woche_sek: 240, tag_dauer_sek: 900,
    ziel_dauer_sek: 120, wochengeld_pro_bewohner: 1, betreuer_kosten: 60,
    zuweisungs_kosten: 10, beschwerde_antwort: 20, beschwerde_zahlen: 35,
    anzeige_zahlen: 60, bankkredit_limit: 20, bankkredit_an: true,
    dorf_bank_kredit: 30, dorf_bank_strafe: 120, dorf_reinigung: 15,
    dorf_werkzeug: 20, dorf_essen: 10, dorf_sprit: 16,
    dorf_liefer_reinigung: 18, dorf_liefer_werkzeug: 24,
    dorf_liefer_kueche: 14, dorf_liefer_fahrzeug: 20,
    upgrade_betten: 90, upgrade_tempo: 110, upgrade_bot: 160,
    upgrade_qualitaet: 130,
    synagoge_belohnung_geld: 15, synagoge_belohnung_ruf: 1,
    synagoge_ruf_kosten: 10, synagoge_wiederholung: 150,
    telefon_erster_anruf: 10, telefon_wiederholung: 150,
    preis_messer: 50, preis_schlaeger: 80,
    kartoffel_min: 30, kartoffel_max: 55, kartoffel_sek: 6,
    eisencode_chance: 80, eisencode_sek: 180, eisencode_strafe_geld: 60,
    roulette_intervall_sek: 90, roulette_melde_strafe: 50,
    roulette_raub_prozent: 60,
    priv_haus_stufe1: 700, priv_auto_stufe1: 500,
    ueberfall_basis_pct: 3, ueberfall_max_pct: 85,
    seminar_kosten: 3000, gutachten_erfolg_pct: 40,
  },
  krimi: {
    eisencode_chance: 90, eisencode_sek: 180,
    eisencode_bonus_geld: 80, eisencode_strafe_geld: 75,
    roulette_intervall_sek: 75, roulette_erster_sek: 45,
    roulette_zeit_sek: 180, roulette_melde_strafe: 50,
    roulette_melde_ruf: -15, roulette_aggr_schwelle: 40,
    roulette_raub_prozent: 60, roulette_beschmutzt_sek: 90,
    roulette_abwehr_taps: 18, roulette_beschwerde_chance: 50,
    ueberfall_basis_pct: 4, ueberfall_skala: 800, ueberfall_max_pct: 90,
    folge_chance_pct: 90, raub_diebstahl_pct: 40, raub_schaden_pct: 35,
    entzug_dauer_sek: 300, gutachten_erfolg_pct: 40,
  },
  vermoegen: {
    priv_haus_stufe1: 200, priv_haus_stufe2: 500, priv_haus_stufe3: 1200,
    priv_auto_stufe1: 150, priv_auto_stufe2: 450, priv_auto_stufe3: 1000,
    ueberfall_basis_pct: 1, ueberfall_skala: 2000, ueberfall_max_pct: 40,
    seminar_kosten: 800, seminar_tage: 2, gutachten_erfolg_pct: 80,
    entzug_dauer_sek: 90, zig_kosten: 3, alkohol_kosten: 5,
    haus_schlaf_ruf: 5,
  },
};
let ST_LUA_MARGINEN = [];
function stLuaStatus(text) { const el = $("luaStatus"); if (el) el.textContent = text; }
function stLuaWert(key) {
  const inp = ST_LUA_INPUTS[key];
  if (!inp) return null;
  if (inp.chk) return inp.chk.checked;
  const roh = parseFloat(inp.num.value);
  if (!Number.isFinite(roh)) return 0;
  return inp.art === "float" ? roh : Math.trunc(roh);
}
const ST_LUA_INPUTS = ST_S.luaInputs;
function stLuaSetze(key, wert) {
  const inp = ST_LUA_INPUTS[key];
  if (!inp) return;
  if (inp.chk) { inp.chk.checked = !!wert; return; }
  inp.num.value = wert;
  if (inp.range) inp.range.value = wert;
}
function stLuaMargen() {
  const box = $("luaMargen");
  if (!box) return;
  box.innerHTML = ST_LUA_MARGINEN.map((m) => {
    const kauf = stLuaWert(m.kauf), lief = stLuaWert(m.lieferung);
    const diff = (lief ?? 0) - (kauf ?? 0);
    const cls = diff > 0 ? "marge-gewinn" : diff < 0 ? "marge-verlust" : "";
    const text = diff > 0 ? `Gewinn +${zahl(diff)} EUR je Lieferung`
      : diff < 0 ? `Verlust ${zahl(diff)} EUR je Lieferung`
      : "ausgeglichen (0 EUR)";
    return karteHtml("Marge: " + m.label,
      `Kauf <strong>${zahl(kauf)} EUR</strong> → Lieferung <strong>${zahl(lief)} EUR</strong><br>` +
      `<span class="${cls}">${esc(text)}</span>`);
  }).join("");
  stStoryBelohnungen();
}
function stLuaVorschauText() {
  let text = ST_S.luaQuelltext;
  const cfg = stLuaSammle();
  for (const key of Object.keys(cfg)) {
    const token = typeof cfg[key] === "boolean" ? String(cfg[key]) : String(cfg[key]);
    text = text.replace(new RegExp("(\\b" + key + "\\s*=\\s*)[^,\\n}]+"), "$1" + token);
  }
  for (const m of stLuaSammleMissionen()) {
    const idSicher = m.id.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
    const pat = new RegExp('(\\{\\s*id\\s*=\\s*"' + idSicher + '"\\s*,\\s*titel\\s*=\\s*")[^"]*(")');
    const titel = m.titel.replace(/"/g, "");
    text = text.replace(pat, (_m, g1, g2) => g1 + titel + g2);
  }
  return text;
}
function stLuaVorschau() {
  const pre = $("luaQuelle");
  if (!pre) return;
  if ($("chkLuaQuelle").checked) {
    pre.style.display = "block";
    pre.textContent = stLuaVorschauText();
  } else pre.style.display = "none";
}
function stLuaSammle() {
  const cfg = {};
  for (const key of Object.keys(ST_LUA_INPUTS)) cfg[key] = stLuaWert(key);
  return cfg;
}
function stLuaSammleMissionen() {
  return Object.entries(ST_S.luaMissionen).map(([id, inp]) => ({ id, titel: inp.value }));
}
function stBaueLua(config) {
  for (const k of Object.keys(ST_LUA_INPUTS)) delete ST_LUA_INPUTS[k];
  const wrap = $("luaKategorien");
  wrap.innerHTML = "";
  for (const kat of config.kategorien) {
    const block = document.createElement("div");
    block.className = "luabaustein " + kat.id;
    block.innerHTML = `<h3>${esc(kat.label)}</h3>`;
    for (const [key, spec] of Object.entries(config.cfg)) {
      if (spec.kategorie !== kat.id) continue;
      const row = document.createElement("div");
      row.className = "luazeile";
      const lab = document.createElement("label");
      lab.htmlFor = "lua-" + key;
      lab.textContent = spec.label;
      const keySpan = document.createElement("div");
      keySpan.innerHTML = `<span class="luakey">${esc(key)}</span><br><span class="klein">${esc(spec.art === "bool" ? "Schalter" : "Bereich " + zahl(spec.min) + " bis " + zahl(spec.max))}</span>`;
      row.appendChild(lab);
      if (spec.art === "bool") {
        const chk = document.createElement("input");
        chk.type = "checkbox"; chk.id = "lua-" + key; chk.checked = !!spec.wert;
        chk.addEventListener("change", () => { stLuaMargen(); stLuaVorschau(); });
        ST_LUA_INPUTS[key] = { chk };
        const zelle = document.createElement("div"); zelle.appendChild(chk);
        row.appendChild(zelle); row.appendChild(keySpan);
      } else {
        const stufe = spec.art === "float" ? 0.1
          : (spec.max > 3600 ? 10 : 1);
        const range = document.createElement("input");
        range.type = "range"; range.min = spec.min; range.max = spec.max;
        range.step = stufe; range.value = spec.wert;
        range.setAttribute("aria-label", spec.label + " (Schieberegler)");
        const num = document.createElement("input");
        num.type = "number"; num.id = "lua-" + key;
        num.min = spec.min; num.max = spec.max; num.step = stufe;
        num.value = spec.wert;
        range.addEventListener("input", () => { num.value = range.value; stLuaMargen(); stLuaVorschau(); });
        num.addEventListener("input", () => {
          const v = parseFloat(num.value);
          if (Number.isFinite(v)) range.value = stClamp(v, spec.min, spec.max);
          stLuaMargen(); stLuaVorschau();
        });
        ST_LUA_INPUTS[key] = { range, num, art: spec.art };
        const regler = document.createElement("div"); regler.appendChild(range);
        row.appendChild(regler); row.appendChild(num);
      }
      block.appendChild(row);
    }
    wrap.appendChild(block);
  }
  ST_LUA_MARGINEN = config.marginen_hinweise || [];
  ST_S.luaSpecs = config.cfg || {};
  $("luaMissionen").innerHTML = "";
  ST_S.luaMissionen = {};
  ST_S.luaMissionenListe = config.missionen || [];
  config.missionen.forEach((m, idx) => {
    const karte = document.createElement("div");
    karte.className = "storykarte";
    karte.dataset.mission = m.id;
    const kopf = document.createElement("div");
    kopf.className = "storykopf";
    const nr = document.createElement("span");
    nr.className = "storynr"; nr.textContent = String(idx + 1);
    const badge = document.createElement("span");
    badge.className = "badge modus"; badge.textContent = m.id;
    const bel = document.createElement("span");
    bel.className = "storybelohnung";
    bel.dataset.missionBelohnung = m.id;
    kopf.appendChild(nr); kopf.appendChild(badge); kopf.appendChild(bel);
    const inp = document.createElement("input");
    inp.type = "text"; inp.maxLength = 80; inp.value = m.titel;
    inp.setAttribute("aria-label", "Titel der Mission " + m.id);
    inp.addEventListener("input", () => {
      stMissionKartePruefe(m.id); stLuaVorschau();
    });
    const fehlerEl = document.createElement("p");
    fehlerEl.className = "storyfehler klein"; fehlerEl.hidden = true;
    karte.appendChild(kopf); karte.appendChild(inp);
    karte.appendChild(fehlerEl);
    ST_S.luaMissionen[m.id] = inp;
    $("luaMissionen").appendChild(karte);
    stMissionKartePruefe(m.id);
  });
  stStoryBelohnungen();
  const missAnz = $("luaMissionenAnzahl");
  if (missAnz) missAnz.textContent = "(" + zahl(config.missionen.length) +
    " Titel, Reihenfolge aus scripts.lua)";
  ST_S.luaBaseline = stLuaSammle();
  ST_S.luaQuelltext = config.quelltext || "";
  stLuaMargen(); stLuaVorschau();
}
async function stLadeLua() {
  try {
    const config = await stHoleJson("/api/lua-config");
    stBaueLua(config);
    stLuaStatus("Quelle: " + config.quelle.datei + ", Stand " +
      standFmt(config.quelle.stand) + " · " + zahl(config.missionen.length) +
      " Missionen · " + zahl(config.fehler.length) + " Fehlerhinweise.");
    return config;
  } catch (e) {
    stLuaStatus("Regeln nicht ladbar: " + e.message);
    return null;
  }
}
async function stSpeichernLua() {
  if (!stAlleMissionenGueltig()) {
    stLuaStatus("Speichern abgebrochen: Ein Missionstitel ist ungültig (Karte rot markiert).");
    return;
  }
  stLuaStatus("Regeln werden gespeichert …");
  try {
    const d = await stPostJson("/api/lua-config", {
      cfg: stLuaSammle(), missionen: stLuaSammleMissionen(),
    });
    ST_S.luaQuelltext = d.quelltext || ST_S.luaQuelltext;
    ST_S.luaBaseline = stLuaSammle();
    stLuaVorschau();
    stLuaStatus(d.message || "Regeln gespeichert.");
  } catch (e) { stLuaStatus("Speichern fehlgeschlagen: " + e.message); }
}
function stPreset(name) {
  const werte = name === "ausgewogen" ? ST_S.luaBaseline : ST_PRESETS[name];
  if (!werte) { stLuaStatus("Preset „" + name + "“ nicht verfügbar."); return; }
  for (const [key, wert] of Object.entries(werte)) stLuaSetze(key, wert);
  stLuaMargen(); stLuaVorschau();
  stLuaStatus("Preset „" + name + "“ geladen (noch nicht gespeichert).");
}

// ---------------- Story-Karten: Prüfung + Belohnungszeile ----------------
function stMissionKartePruefe(id) {
  const inp = ST_S.luaMissionen[id];
  if (!inp) return true;
  const fehler = stMissionTitelFehler(inp.value);
  const karte = inp.closest ? inp.closest(".storykarte") : null;
  if (karte) karte.classList.toggle("ungueltig", !!fehler);
  const el = karte ? karte.querySelector(".storyfehler") : null;
  if (el) { el.hidden = !fehler; el.textContent = fehler || ""; }
  return !fehler;
}
function stAlleMissionenGueltig() {
  return Object.keys(ST_S.luaMissionen).every(stMissionKartePruefe);
}
function stStoryBelohnungen() {
  document.querySelectorAll("[data-mission-belohnung]").forEach((el) => {
    const liste = ST_S.luaMissionenListe || [];
    const m = liste.find((x) => x.id === el.dataset.missionBelohnung);
    if (!m) return;
    if (m.geld !== undefined || m.ruf !== undefined) {
      const teile = [];
      if (m.geld !== undefined) teile.push(zahl(m.geld) + " EUR");
      if (m.ruf !== undefined) teile.push(zahl(m.ruf) + " Ruf");
      el.textContent = "Belohnung: " + teile.join(" · ");
    } else if (m.id === "synagoge") {
      el.textContent = "Belohnung: "
        + zahl(stLuaWert("synagoge_belohnung_geld")) + " EUR · "
        + zahl(stLuaWert("synagoge_belohnung_ruf")) + " Ruf";
    } else {
      el.textContent = "Belohnung wird im Spiel ausgezahlt";
    }
  });
}

// ---------------- Bauen & Paketieren + Studio-Downloads ----------------
function stBuildRender(snap) {
  const txt = $("buildStatusText");
  const log = $("buildLog");
  const laeuft = !!snap.laeuft;
  $("btnBuildAll").disabled = laeuft;
  $("btnBuildIso").disabled = laeuft;
  if (laeuft) {
    txt.textContent = `Build läuft: Ziel ${snap.target || "?"}, Schritt ${snap.phase || "…"} seit ${standFmt(snap.gestartet)}.`;
  } else if (snap.target) {
    txt.textContent = snap.exit_code === 0
      ? `Fertig: Ziel ${snap.target} erfolgreich (Exit-Code 0), beendet ${standFmt(snap.beendet)}. Die Download-Karten sind aktualisiert.`
      : `Letzter Build gestoppt: Ziel ${snap.target}, Exit-Code ${snap.exit_code}, beendet ${standFmt(snap.beendet)}. Log unten prüfen.`;
  } else if (snap.externer_build && snap.externer_build.length) {
    txt.textContent = "Externer Build läuft bereits (PID " + snap.externer_build.join(", ") + ").";
  } else {
    txt.textContent = "Noch kein Build in dieser Sitzung.";
  }
  const zeilen = snap.log || [];
  log.textContent = zeilen.length ? zeilen.join("\n") : "Noch kein Build gelaufen.";
  log.scrollTop = log.scrollHeight;
  return laeuft;
}
function stBuildPollStop() {
  if (ST_S.buildTimer) { clearInterval(ST_S.buildTimer); ST_S.buildTimer = null; }
}
async function stBuildHole() {
  let snap;
  try { snap = await stHoleJson("/api/studio/build-status"); }
  catch (e) {
    $("buildStatusText").textContent = "Build-Status nicht ladbar: " + e.message;
    return;
  }
  const laeuft = stBuildRender(snap);
  if (laeuft) {
    if (!ST_S.buildTimer) ST_S.buildTimer = setInterval(stBuildHole, 2500);
  } else if (ST_S.buildWasRunning) {
    ST_S.buildWasRunning = false;
    stBuildPollStop();
    if (snap.exit_code === 0) {
      if (typeof ladeDashboard === "function") ladeDashboard();
      stStudioDownloads();
      $("buildStatusText").textContent =
        "Fertige Pakete sind unten und in der Startansicht zum Herunterladen bereit.";
    }
  }
}
async function stBuildStart(target) {
  $("buildStatusText").textContent = "Build wird gestartet (Ziel " + target + ") …";
  let res, data;
  try {
    res = await fetch("/api/studio/build", { method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ target }) });
    data = await res.json().catch(() => ({}));
  } catch (e) {
    $("buildStatusText").textContent = "Build-Aufruf fehlgeschlagen: " + e.message;
    return;
  }
  if (res.status === 409) {
    $("buildStatusText").textContent = data.error || "Ein Build läuft bereits (409).";
    if (data.build) stBuildRender(data.build);
    ST_S.buildWasRunning = true;
    if (!ST_S.buildTimer) ST_S.buildTimer = setInterval(stBuildHole, 2500);
    return;
  }
  if (!res.ok || data.ok === false) {
    $("buildStatusText").textContent = "Build nicht gestartet: " + (data.error || ("HTTP " + res.status));
    return;
  }
  ST_S.buildWasRunning = true;
  $("buildLog").textContent = "Build läuft …";
  if (!ST_S.buildTimer) ST_S.buildTimer = setInterval(stBuildHole, 2500);
  stBuildHole();
}
async function stStudioDownloads() {
  const box = $("studioDownloads");
  if (!box) return;
  try {
    const d = await stHoleJson("/api/dashboard");
    const artefakte = (d.projektzahlen || {}).artefakte || [];
    box.innerHTML = artefakte.map((x) => artefaktKarte(x)).join("");
  } catch (e) {
    box.innerHTML = karteHtml("Downloads", "Artefakt-Stand nicht ladbar: " + esc(e.message));
  }
}

// ---------------- Welt-Konfig exportieren (nur lesend) ----------------
function stKonfigStatus(txt) {
  const el = $("konfigExportStatus");
  if (el) el.textContent = txt;
}
async function stExportWeltKonfig() {
  stKonfigStatus("Welt-Konfig wird geladen …");
  try {
    const [szene, dorf, lua] = await Promise.all([
      stHoleJson("/api/scene"), stHoleJson("/api/village"),
      stHoleJson("/api/lua-config")]);
    const jetzt = new Date();
    const pad = (n) => String(n).padStart(2, "0");
    const stempel = `${jetzt.getFullYear()}${pad(jetzt.getMonth() + 1)}${pad(jetzt.getDate())}` +
      `-${pad(jetzt.getHours())}${pad(jetzt.getMinutes())}${pad(jetzt.getSeconds())}`;
    const paket = {
      exportiert_am: jetzt.toISOString(),
      quelle: "Live-Studio: /api/scene + /api/village + /api/lua-config",
      szene, dorf, lua_config: lua,
    };
    const blob = new Blob([JSON.stringify(paket, null, 2) + "\n"],
      { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const datei = `asylheim-welt-konfig-${stempel}.json`;
    const a = document.createElement("a");
    a.href = url; a.download = datei;
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    stKonfigStatus(`Gespeichert: ${datei} (Halle, Dorf Hesepe und Spielregeln).`);
  } catch (e) {
    stKonfigStatus("Export fehlgeschlagen: " + e.message);
  }
}

// ---------------- Asset-Katalog: Modelle, Schilder, Texturen ----------------
const ST_ASSET_GRUPPEN = ["Fahrzeuge", "Natur", "Figuren", "Heim", "Dorf"];
function stRendereAssets() {
  const d = ST_S.assets;
  if (!d) return;
  const elSuche = $("assetSuche"), elGruppe = $("assetGruppe");
  const suche = elSuche ? elSuche.value.trim().toLowerCase() : "";
  const gruppe = elGruppe ? elGruppe.value : "";
  const treffer = (s) => !suche || String(s).toLowerCase().includes(suche);
  let mHtml = "", mZahl = 0;
  for (const g of ST_ASSET_GRUPPEN) {
    if (gruppe && gruppe !== g) continue;
    const liste = (d.modelle || []).filter((m) =>
      m.gruppe === g && treffer(m.name + " " + m.kennung + " " + g));
    if (!liste.length) continue;
    mZahl += liste.length;
    mHtml += `<h5 class="zwischen">${esc(g)} (${zahl(liste.length)})</h5><div class="karten">` +
      liste.map((m) => {
        const masse = m.masse_m || {};
        return `<div class="karte assetkarte"><h3>${esc(m.name)}</h3><p>Gruppe: ${esc(m.gruppe)}` +
          `<br>Dreiecke: ${zahl(m.dreiecke)} · Ecken: ${zahl(m.ecken)}` +
          `<br>Maße X × Y × Z: ${zahl(masse.x)} × ${zahl(masse.y)} × ${zahl(masse.z)} m` +
          `<br>Radius: ${zahl(m.radius_m)} m · halbe Höhe: ${zahl(m.halbe_hoehe_m)} m` +
          `<span class="klein">${esc(m.kennung)} · Nr. ${zahl(m.index)}</span><br><button type="button" class="presetknopf" data-mesh-kennung="${esc(m.kennung)}">3D ansehen</button></p></div>`;
      }).join("") + `</div>`;
  }
  const elM = $("assetModelle");
  if (elM) elM.innerHTML = mHtml || `<p class="zeile">Keine Modelle für diese Suche.</p>`;
  const sch = (d.schilder || []).filter((s) => treffer(s.text + " " + s.kennung));
  const elS = $("assetSchilder");
  if (elS) elS.innerHTML = sch.length ? sch.map((s) =>
    `<div class="karte assetkarte"><h3>${esc(s.text)}</h3><p>Schild Nr. ${zahl(s.index + 1)}` +
    ` von ${zahl(d.schilder_anzahl)}<br>UV: ${s.uv ? s.uv.map((v) => zahl(v)).join(" · ") : "–"}` +
    `<span class="klein">${esc(s.kennung)}</span></p></div>`).join("")
    : `<p class="zeile">Keine Schilder für diese Suche.</p>`;
  const tex = (d.texturen_v2 || []).filter((t) =>
    treffer(t.name + " " + t.slot + " " + t.asset));
  const elT = $("assetTexturen");
  if (elT) elT.innerHTML = tex.length ? tex.map((t) =>
    `<div class="karte assetkarte">` +
    (t.url ? `<img class="assettex" src="${esc(t.url)}" alt="${esc(t.name)}" loading="lazy">` : "") +
    `<h3>${esc(t.name)}</h3><p>Slot ${zahl(t.index)} · ${esc(t.slot)}` +
    `<br>CC0-Bild: ${esc(t.datei || "keine Vorschau-Datei gefunden")}` +
    (t.bytes != null ? `<br>Größe: ${bytesFmt(t.bytes)}` : "") +
    `<span class="klein">${esc(t.asset)}</span></p></div>`).join("")
    : `<p class="zeile">Keine Texturen für diese Suche.</p>`;
  const elZ = $("assetZahl");
  if (elZ) elZ.textContent = `${zahl(mZahl)} Modelle · ${zahl(sch.length)} Schilder · ` +
    `${zahl(tex.length)} Texturen`;
}
async function stLadeAssets() {
  const stand = $("assetStand");
  try {
    const d = await stHoleJson("/api/assets-catalog");
    ST_S.assets = d;
    if (stand) stand.textContent =
      `Live-Katalog: ${zahl(d.modelle_anzahl)} 3D-Modelle, ${zahl(d.schilder_anzahl)} Schilder, ` +
      `${zahl(d.texturen_v2_anzahl)} v2-CC0-Texturen (plus ${zahl(d.texturen_cc0_anzahl)} ` +
      `CC0-PNGs in textures-cc0/). Quellen: meshes_embedded.h, signs_embedded.h, ` +
      `textures_embedded_v2.h – abgerufen ${standFmt(d.zeit_utc)}.`;
    stRendereAssets();
  } catch (e) {
    if (stand) stand.textContent = "Katalog nicht ladbar: " + e.message;
  }
}

// === v6-LOGIK-START (ohne DOM; Simulator + Paket-Pruefung, testbar) ===
// Gleiche Regeln wie der Server: Bedingungen lesen den Stand vor dem
// Ereignis, Treffer sammeln Geld/Ruf-Deltas, HUD-Meldungen, Toene und
// Bonus-Faktoren. Geld/Ruf-Aktionen melden wie im Spiel zusaetzlich
// kurz ("Studio: +X EUR Bonus" / "Studio: +X Ruf").
const ST_SIM_AUSLOESER = ["woche_ende", "beschwerde_neu", "synagoge_start",
  "mission_erledigt", "bulli_fahrt", "tageskreis_fertig", "kauf_dorf",
  "roulette_start"];
const ST_SIM_BEDINGUNGEN = ["ruf_lt", "ruf_ge", "geld_lt", "geld_ge",
  "tag_ge", "immer"];
const ST_SIM_AKTIONEN = ["geld", "ruf", "meldung", "ton", "bonus"];
const ST_SIM_TOENE = ["Click", "Event", "Cash", "Warn", "Upgrade"];
function stSimBedingung(bed, stand) {
  const art = bed.art, wert = bed.wert;
  if (art === "immer") return { ok: true, grund: "Bedingung immer erfüllt" };
  if (art === "ruf_lt") return stand.ruf < wert
    ? { ok: true, grund: "Bedingung erfüllt: ruf " + stand.ruf + " < " + wert }
    : { ok: false, grund: "ruf " + stand.ruf + " >= " + wert + " nicht erfüllt" };
  if (art === "ruf_ge") return stand.ruf >= wert
    ? { ok: true, grund: "Bedingung erfüllt: ruf " + stand.ruf + " >= " + wert }
    : { ok: false, grund: "ruf " + stand.ruf + " < " + wert + " nicht erfüllt" };
  if (art === "geld_lt") return stand.geld < wert
    ? { ok: true, grund: "Bedingung erfüllt: geld " + stand.geld + " < " + wert }
    : { ok: false, grund: "geld " + stand.geld + " >= " + wert + " nicht erfüllt" };
  if (art === "geld_ge") return stand.geld >= wert
    ? { ok: true, grund: "Bedingung erfüllt: geld " + stand.geld + " >= " + wert }
    : { ok: false, grund: "geld " + stand.geld + " < " + wert + " nicht erfüllt" };
  return stand.tag >= wert
    ? { ok: true, grund: "Bedingung erfüllt: tag " + stand.tag + " >= " + wert }
    : { ok: false, grund: "tag " + stand.tag + " < " + wert + " nicht erfüllt" };
}
function stSimuliere(bloecke, ereignis, stand) {
  const ergListe = [];
  const summen = { geld_delta: 0, ruf_delta: 0, bonus_faktor: 1,
                   meldungen: [], toene: [] };
  for (const block of bloecke || []) {
    const erg = { id: block.id, name: block.name || "",
      aktiv: !!block.aktiv, ausloeser: block.ausloeser,
      status: "uebersprungen", grund: "", geld_delta: 0, ruf_delta: 0,
      meldungen: [], toene: [], bonus_faktoren: [] };
    if (!block.aktiv) {
      erg.status = "inaktiv";
      erg.grund = "Block ist deaktiviert";
    } else if (block.ausloeser !== ereignis) {
      erg.status = "anderes_ereignis";
      erg.grund = "wartet auf Ereignis (" + block.ausloeser + ")";
    } else {
      const bed = stSimBedingung(block.bedingung, stand);
      erg.grund = bed.grund;
      if (bed.ok) {
        erg.status = "treffer";
        for (const akt of block.aktionen || []) {
          if (akt.art === "geld") {
            erg.geld_delta += akt.wert;
            erg.meldungen.push("Studio: " + (akt.wert >= 0 ? "+" : "")
              + akt.wert + " EUR Bonus");
          } else if (akt.art === "ruf") {
            erg.ruf_delta += akt.wert;
            erg.meldungen.push("Studio: " + (akt.wert >= 0 ? "+" : "")
              + akt.wert + " Ruf");
          } else if (akt.art === "meldung") {
            erg.meldungen.push(akt.wert);
          } else if (akt.art === "ton") {
            erg.toene.push(akt.wert);
          } else if (akt.art === "bonus") {
            erg.bonus_faktoren.push(akt.wert);
            summen.bonus_faktor *= akt.wert;
          }
        }
        summen.geld_delta += erg.geld_delta;
        summen.ruf_delta += erg.ruf_delta;
        summen.meldungen.push(...erg.meldungen);
        summen.toene.push(...erg.toene);
      }
    }
    ergListe.push(erg);
  }
  summen.bonus_faktor = Math.round(summen.bonus_faktor * 10000) / 10000;
  return { ereignis, stand: { geld: stand.geld, ruf: stand.ruf,
    tag: stand.tag }, ergebnisse: ergListe, summen };
}
function stMissionTitelFehler(titel) {
  if (typeof titel !== "string" || !titel.trim())
    return "Titel fehlt (mindestens 1 Zeichen).";
  if (titel.length > 80) return "Titel zu lang (höchstens 80 Zeichen).";
  if (/["\\{}\n\r]/.test(titel))
    return "Titel ohne Anführungszeichen, Klammern und Zeilenumbruch.";
  return null;
}
function stModTextOk(wert, maxLaenge) {
  return typeof wert === "string" && !!wert.trim()
    && wert.length <= maxLaenge && !/["\\{}\n\r]/.test(wert);
}
function stModGanzOk(wert, lo, hi) {
  return typeof wert === "number" && Number.isFinite(wert)
    && wert === Math.trunc(wert) && wert >= lo && wert <= hi;
}
function stModPaketPruefe(paket, kontext) {
  const fehler = [];
  const vorschau = { bloecke: 0, cfg: 0, missionen: 0,
                     szene: false, dorf: false };
  const specs = (kontext && kontext.cfgSpecs) || {};
  const hatSpecs = Object.keys(specs).length > 0;
  const missionIds = (kontext && kontext.missionIds) || null;
  if (!paket || typeof paket !== "object" || Array.isArray(paket))
    return { fehler: ["Mod-Paket muss ein JSON-Objekt sein."], vorschau };
  if (paket.format !== "asylheim-mod-paket")
    fehler.push("Kennung 'format' muss 'asylheim-mod-paket' sein.");
  if (paket.format_version !== 1)
    fehler.push("'format_version' muss 1 sein.");
  const erlaubt = ["format", "format_version", "studio_version",
    "exportiert_am", "name", "bloecke", "cfg", "missionen", "szene", "dorf"];
  for (const key of Object.keys(paket))
    if (!erlaubt.includes(key)) fehler.push("Unbekanntes Feld: " + key);
  if (paket.bloecke !== undefined) {
    if (!Array.isArray(paket.bloecke)) {
      fehler.push("'bloecke' muss eine Liste sein.");
    } else {
      vorschau.bloecke = paket.bloecke.length;
      if (paket.bloecke.length > 50)
        fehler.push("Höchstens 50 Blöcke erlaubt.");
      const ids = new Set();
      paket.bloecke.forEach((b, i) => {
        const wo = "Block " + (i + 1);
        if (!b || typeof b !== "object" || Array.isArray(b)) {
          fehler.push(wo + ": muss ein Objekt sein."); return;
        }
        for (const k of Object.keys(b))
          if (!["id", "aktiv", "name", "ausloeser", "bedingung",
                "aktionen"].includes(k))
            fehler.push(wo + ": unbekanntes Feld '" + k + "'.");
        const bid = b.id === undefined || b.id === "" ? "" : b.id;
        if (bid && !/^[a-z0-9][a-z0-9\-]{0,39}$/.test(bid))
          fehler.push(wo + ": Kennung ungültig.");
        if (bid && ids.has(bid)) fehler.push(wo + ": Kennung doppelt.");
        if (bid) ids.add(bid);
        if (b.aktiv !== undefined && typeof b.aktiv !== "boolean")
          fehler.push(wo + ": 'aktiv' muss true/false sein.");
        if (b.name && !stModTextOk(b.name, 40))
          fehler.push(wo + ": Name ungültig (bis 40 Zeichen).");
        if (!ST_SIM_AUSLOESER.includes(b.ausloeser))
          fehler.push(wo + ": Auslöser ungültig.");
        const bed = b.bedingung || {};
        if (!ST_SIM_BEDINGUNGEN.includes(bed.art)) {
          fehler.push(wo + ": Bedingung ungültig.");
        } else if (bed.art !== "immer") {
          const hi = bed.art.startsWith("ruf_") ? 10000
            : bed.art.startsWith("geld_") ? 1000000 : 100000;
          if (!stModGanzOk(bed.wert, 0, hi))
            fehler.push(wo + ": Bedingungs-Schwelle ungültig.");
        }
        if (!Array.isArray(b.aktionen)
            || b.aktionen.length < 1 || b.aktionen.length > 8) {
          fehler.push(wo + ": 1..8 Aktionen nötig.");
        } else {
          b.aktionen.forEach((a, j) => {
            const awo = wo + " Aktion " + (j + 1);
            if (!a || !ST_SIM_AKTIONEN.includes(a.art)) {
              fehler.push(awo + ": Aktionsart ungültig."); return;
            }
            if (a.art === "geld" && !stModGanzOk(a.wert, -100000, 100000))
              fehler.push(awo + ": Geld-Betrag ungültig.");
            else if (a.art === "ruf" && !stModGanzOk(a.wert, -10000, 10000))
              fehler.push(awo + ": Ruf-Betrag ungültig.");
            else if (a.art === "meldung" && !stModTextOk(a.wert, 80))
              fehler.push(awo + ": Meldungstext ungültig.");
            else if (a.art === "ton" && !ST_SIM_TOENE.includes(a.wert))
              fehler.push(awo + ": Ton ungültig.");
            else if (a.art === "bonus"
              && !(typeof a.wert === "number" && a.wert >= 0.1 && a.wert <= 10))
              fehler.push(awo + ": Bonus muss zwischen 0.1 und 10 liegen.");
          });
        }
      });
    }
  }
  if (paket.cfg !== undefined) {
    if (!paket.cfg || typeof paket.cfg !== "object"
        || Array.isArray(paket.cfg)) {
      fehler.push("'cfg' muss ein Objekt sein.");
    } else {
      vorschau.cfg = Object.keys(paket.cfg).length;
      for (const [key, wert] of Object.entries(paket.cfg)) {
        const spec = specs[key];
        if (!spec) {
          if (hatSpecs) fehler.push("CFG-Schlüssel unbekannt: " + key);
          continue;
        }
        if (spec.art === "bool") {
          if (typeof wert !== "boolean")
            fehler.push(key + ": muss true/false sein.");
        } else if (typeof wert !== "number" || !Number.isFinite(wert)
                   || wert < spec.min || wert > spec.max) {
          fehler.push(key + ": Wert außerhalb "
            + spec.min + " bis " + spec.max + ".");
        }
      }
    }
  }
  if (paket.missionen !== undefined) {
    if (!Array.isArray(paket.missionen)) {
      fehler.push("'missionen' muss eine Liste sein.");
    } else {
      vorschau.missionen = paket.missionen.length;
      const gesehen = new Set();
      paket.missionen.forEach((m, i) => {
        if (!m || typeof m.id !== "string" || !m.id) {
          fehler.push("Mission " + (i + 1) + ": Kennung fehlt."); return;
        }
        if (gesehen.has(m.id))
          fehler.push("Mission " + m.id + ": Kennung doppelt.");
        gesehen.add(m.id);
        const tf = stMissionTitelFehler(m.titel);
        if (tf) fehler.push("Mission " + m.id + ": " + tf);
      });
      if (missionIds && missionIds.length) {
        const soll = [...missionIds].sort().join(",");
        const ist = [...gesehen].sort().join(",");
        if (soll !== ist)
          fehler.push("Missionen: Kennungen müssen genau die aktuellen sein.");
      }
    }
  }
  if (paket.szene !== undefined) {
    if (paket.szene && Array.isArray(paket.szene.elements))
      vorschau.szene = true;
    else fehler.push("'szene' braucht eine 'elements'-Liste (Halle).");
  }
  if (paket.dorf !== undefined) {
    if (paket.dorf && Array.isArray(paket.dorf.gebaeude)
        && Array.isArray(paket.dorf.strassen))
      vorschau.dorf = true;
    else fehler.push("'dorf' braucht 'gebaeude'- und 'strassen'-Listen.");
  }
  return { fehler, vorschau };
}
// === v6-LOGIK-ENDE ===

// ---------------- Scratch-Regel-Baukasten ----------------
const ST_BLOCK_FALLBACK_AUSLOESER = [
  ["woche_ende", "Woche endet"], ["beschwerde_neu", "Neue Beschwerde"],
  ["synagoge_start", "Synagoge startet"], ["mission_erledigt", "Mission erledigt"],
  ["bulli_fahrt", "Bulli-Fahrt fertig"], ["tageskreis_fertig", "Tageskreis fertig"],
  ["kauf_dorf", "Kauf im Dorf"], ["roulette_start", "Roulette startet"],
];
const ST_BLOCK_FALLBACK_BEDINGUNGEN = [
  ["ruf_lt", "Ruf kleiner als"], ["ruf_ge", "Ruf mindestens"],
  ["geld_lt", "Geld kleiner als"], ["geld_ge", "Geld mindestens"],
  ["tag_ge", "Tag mindestens"], ["immer", "immer"],
];
const ST_BLOCK_FALLBACK_AKTIONEN = [
  ["geld", "Geld in EUR (plus/minus)"], ["ruf", "Ruf (plus/minus)"],
  ["meldung", "HUD-Meldung"], ["ton", "Ton abspielen"],
  ["bonus", "Bonus-Multiplikator"],
];
const ST_BLOCK_TOENE = ["Click", "Event", "Cash", "Warn", "Upgrade"];
const ST_BLOCK_VORLAGE_LABEL = {
  "vorlage-willkommens-bonus": "Willkommens-Bonus",
  "vorlage-ruf-rettung": "Ruf-Rettung",
  "vorlage-fleiss-praemie": "Fleiß-Prämie",
  "vorlage-hesepe-nachtzuschlag": "Hesepe-Nachtzuschlag",
  "vorlage-musterheim-belohnung": "Musterheim-Belohnung",
};
function stBlockListe(kind, fallback) {
  const k = ST_S.blockKatalog;
  if (k && Array.isArray(k[kind]) && k[kind].length) return k[kind];
  return fallback;
}
function stBlockToene(stapel) {
  const k = ST_S.blockKatalog;
  if (k && Array.isArray(k.toene) && k.toene.length) return k.toene;
  return stapel || ST_BLOCK_TOENE;
}
function stBlockNeuId(praefix) {
  return (praefix || "block") + "-" + Date.now().toString(36)
    + Math.floor(Math.random() * 999);
}
function stBlockStandard() {
  return { id: stBlockNeuId("block"), name: "", aktiv: true,
           ausloeser: "woche_ende", bedingung: { art: "immer", wert: 0 },
           aktionen: [{ art: "geld", wert: 20 }] };
}
function stBlockStatus(text) {
  const el = $("blockStatus");
  if (el) el.textContent = text;
}
function stBlockOptionen(liste, aktuell) {
  return liste.map(([id, label]) =>
    `<option value="${esc(id)}"${id === aktuell ? " selected" : ""}>${esc(label)}</option>`).join("");
}
function stBlockWertFeld(blockIdx, aktIdx, akt) {
  const basis = `data-block="${blockIdx}" data-aktion="${aktIdx}" data-afeld="wert"`;
  if (akt.art === "meldung")
    return `<input type="text" ${basis} maxlength="80" size="26" value="${esc(akt.wert)}" aria-label="Meldungstext">`;
  if (akt.art === "ton")
    return `<select ${basis} aria-label="Ton">`
      + stBlockToene().map((t) =>
        `<option value="${esc(t)}"${t === akt.wert ? " selected" : ""}>${esc(t)}</option>`).join("")
      + `</select>`;
  if (akt.art === "bonus")
    return `<input type="number" ${basis} step="0.5" min="0.1" max="10" value="${esc(akt.wert)}" aria-label="Multiplikator">`;
  const schritt = akt.art === "ruf" ? 1 : 5;
  return `<input type="number" ${basis} step="${schritt}" value="${esc(akt.wert)}" aria-label="Betrag">`;
}
function stBlockZeichne() {
  const box = $("blockListe");
  if (!box) return;
  const ausListe = stBlockListe("ausloeser", ST_BLOCK_FALLBACK_AUSLOESER);
  const bedListe = stBlockListe("bedingungen", ST_BLOCK_FALLBACK_BEDINGUNGEN);
  const aktListe = stBlockListe("aktionen", ST_BLOCK_FALLBACK_AKTIONEN);
  if (!ST_S.blocks.length) {
    box.innerHTML = `<p class="zeile">Noch keine Blöcke. Lege einen neuen Block an oder füge eine Starter-Vorlage ein.</p>`;
    return;
  }
  box.innerHTML = ST_S.blocks.map((b, i) => {
    const aktionen = (b.aktionen || []).map((a, j) =>
      `<div class="aktionszeile"><span class="blockchip aktion">DANN</span>`
      + `<select data-block="${i}" data-aktion="${j}" data-afeld="art" aria-label="Aktionsart">${stBlockOptionen(aktListe, a.art)}</select>`
      + stBlockWertFeld(i, j, a)
      + `<button type="button" data-block="${i}" data-aktion="${j}" data-baktion="aktion-weg" title="Aktion entfernen">×</button></div>`).join("");
    const bedDisabled = b.bedingung.art === "immer" ? " disabled" : "";
    const sim = ST_S.simMap ? ST_S.simMap[b.id] : null;
    const simCls = sim ? (sim.status === "treffer"
      ? " sim-treff" : " sim-uebersprungen") : "";
    return `<div class="blockkarte${b.aktiv ? "" : " inaktiv"}${simCls}" data-idx="${i}">`
      + `<div class="blockkopf"><span class="blockchip ausloeser">WENN</span>`
      + `<select data-block="${i}" data-feld="ausloeser" aria-label="Auslöser">${stBlockOptionen(ausListe, b.ausloeser)}</select>`
      + `<input type="text" data-block="${i}" data-feld="name" maxlength="40" size="18" placeholder="Name (optional)" value="${esc(b.name || "")}" aria-label="Blockname">`
      + `<label class="klein"><input type="checkbox" data-block="${i}" data-feld="aktiv"${b.aktiv ? " checked" : ""}> aktiv</label>`
      + `<button type="button" data-block="${i}" data-baktion="hoch">Hoch</button>`
      + `<button type="button" data-block="${i}" data-baktion="runter">Runter</button>`
      + `<button type="button" data-block="${i}" data-baktion="loeschen">Löschen</button></div>`
      + `<div class="blockzeile"><span class="blockchip bedingung">FALLS</span>`
      + `<select data-block="${i}" data-feld="bed_art" aria-label="Bedingung">${stBlockOptionen(bedListe, b.bedingung.art)}</select>`
      + `<input type="number" data-block="${i}" data-feld="bed_wert" step="1" min="0" value="${esc(b.bedingung.wert)}"${bedDisabled} aria-label="Schwelle">`
      + `<span class="klein">Ruf/Geld: erst aktiv, wenn der Wert aus einem Ereignis bekannt ist. Tag = Tageskreis-Zähler.</span></div>`
      + aktionen
      + (sim ? `<div class="simgrund ${sim.status === "treffer" ? "treffer" : "grund"}">${esc(sim.grund)}${sim.status === "treffer" ? esc(stSimEffektText(sim)) : ""}</div>` : "")
      + `<div class="blockzeile"><button type="button" data-block="${i}" data-baktion="aktion-neu">+ Aktion</button></div></div>`;
  }).join("");
}
function stBlockZahl(text, dezimal) {
  const v = dezimal ? parseFloat(text) : parseInt(text, 10);
  return Number.isFinite(v) ? v : 0;
}
function stBlockGeaendert(neuZeichnen) {
  if (ST_S.simMap) {
    ST_S.simMap = null;
    const simEl = $("simErgebnis");
    if (simEl) simEl.textContent = "Bausteine geändert – zum Prüfen erneut „Regeln testen“ drücken.";
  }
  if (neuZeichnen) stBlockZeichne();
  clearTimeout(ST_S.blockTimer);
  ST_S.blockTimer = setTimeout(stBlockVorschauHole, 350);
}
async function stBlockVorschauHole() {
  const pre = $("blockVorschau");
  try {
    const d = await stPostJson("/api/lua-blocks", { bloecke: ST_S.blocks, dry_run: true });
    if (pre) pre.textContent = d.lua || "(kein Lua)";
  } catch (e) {
    if (pre) pre.textContent = "Vorschau nicht möglich: " + e.message;
  }
}
function stBlockVorlagenZeigen() {
  const box = $("blockVorlagen");
  if (!box) return;
  const liste = ST_S.blockVorlagen || [];
  box.innerHTML = liste.map((v, i) =>
    `<button type="button" class="presetknopf" data-vorlage="${i}">${esc(ST_BLOCK_VORLAGE_LABEL[v.id] || v.name || v.id)}</button>`).join("");
}
async function stLadeBlocks() {
  try {
    const d = await stHoleJson("/api/lua-blocks");
    ST_S.blocks = Array.isArray(d.bloecke) ? d.bloecke : [];
    if (d.katalog) {
      ST_S.blockKatalog = {
        ausloeser: (d.katalog.ausloeser || []).map((e) => [e.id, e.label]),
        bedingungen: (d.katalog.bedingungen || []).map((e) => [e.id, e.label]),
        aktionen: (d.katalog.aktionen || []).map((e) => [e.id, e.label]),
        toene: d.katalog.toene || ST_BLOCK_TOENE,
      };
    }
    if (Array.isArray(d.vorlagen)) ST_S.blockVorlagen = d.vorlagen;
    stBlockVorlagenZeigen();
    const simSel = $("simEreignis");
    if (simSel) {
      const alt = simSel.value;
      simSel.innerHTML = stBlockOptionen(
        stBlockListe("ausloeser", ST_BLOCK_FALLBACK_AUSLOESER), alt);
    }
    stBlockZeichne();
    stBlockVorschauHole();
    stBlockStatus(ST_S.blocks.length
      ? `${ST_S.blocks.length} Block/Blöcke geladen.`
      : "Noch keine Blöcke in scripts.lua. Lege einen an oder nutze eine Vorlage.");
  } catch (e) {
    stBlockStatus("Blöcke nicht ladbar: " + e.message);
  }
}
async function stSpeichereBlocks() {
  stBlockStatus("Blöcke werden gespeichert …");
  try {
    const d = await stPostJson("/api/lua-blocks", { bloecke: ST_S.blocks });
    ST_S.blocks = d.bloecke || ST_S.blocks;
    stBlockZeichne();
    stBlockVorschauHole();
    stBlockStatus(d.message || "Gespeichert.");
  } catch (e) {
    stBlockStatus("Speichern fehlgeschlagen: " + e.message);
  }
}
function stBlockFeld(ev) {
  const el = ev.target;
  const i = +el.dataset.block;
  const b = ST_S.blocks[i];
  if (!b) return;
  if (el.dataset.aktion !== undefined && b.aktionen && b.aktionen[+el.dataset.aktion]) {
    const a = b.aktionen[+el.dataset.aktion];
    if (el.dataset.afeld === "art") {
      a.art = el.value;
      a.wert = el.value === "meldung" ? "Hallo Hesepe!"
        : el.value === "ton" ? "Click"
        : el.value === "bonus" ? 1.5 : 10;
      stBlockGeaendert(true);
    } else if (el.dataset.afeld === "wert") {
      a.wert = (a.art === "meldung" || a.art === "ton")
        ? el.value : stBlockZahl(el.value, a.art === "bonus");
      stBlockGeaendert(false);
    }
    return;
  }
  if (el.dataset.feld === "ausloeser") { b.ausloeser = el.value; stBlockGeaendert(false); }
  else if (el.dataset.feld === "name") { b.name = el.value; stBlockGeaendert(false); }
  else if (el.dataset.feld === "aktiv") { b.aktiv = el.checked; stBlockGeaendert(true); }
  else if (el.dataset.feld === "bed_art") {
    b.bedingung.art = el.value;
    if (el.value === "immer") b.bedingung.wert = 0;
    stBlockGeaendert(true);
  } else if (el.dataset.feld === "bed_wert") {
    b.bedingung.wert = stBlockZahl(el.value, false);
    stBlockGeaendert(false);
  }
}
function stBlockKnopf(ev) {
  const btn = ev.target.closest("button");
  if (!btn) return;
  const i = +btn.dataset.block;
  const b = ST_S.blocks[i];
  if (!b) return;
  const was = btn.dataset.baktion;
  if (was === "hoch" && i > 0) {
    ST_S.blocks.splice(i, 1); ST_S.blocks.splice(i - 1, 0, b);
  } else if (was === "runter" && i < ST_S.blocks.length - 1) {
    ST_S.blocks.splice(i, 1); ST_S.blocks.splice(i + 1, 0, b);
  } else if (was === "loeschen") {
    ST_S.blocks.splice(i, 1);
  } else if (was === "aktion-neu") {
    b.aktionen.push({ art: "meldung", wert: "Hallo Hesepe!" });
  } else if (was === "aktion-weg") {
    b.aktionen.splice(+btn.dataset.aktion, 1);
  } else return;
  stBlockGeaendert(true);
}
const blockListeEl = $("blockListe");
if (blockListeEl) {
  blockListeEl.addEventListener("change", stBlockFeld);
  blockListeEl.addEventListener("input", stBlockFeld);
  blockListeEl.addEventListener("click", stBlockKnopf);
}
const btnBlockNeuEl = $("btnBlockNeu");
if (btnBlockNeuEl) btnBlockNeuEl.addEventListener("click", () => {
  ST_S.blocks.push(stBlockStandard());
  stBlockGeaendert(true);
});
const btnBlockSaveEl = $("btnBlockSave");
if (btnBlockSaveEl) btnBlockSaveEl.addEventListener("click", stSpeichereBlocks);
const blockVorlagenEl = $("blockVorlagen");
if (blockVorlagenEl) blockVorlagenEl.addEventListener("click", (ev) => {
  const btn = ev.target.closest("button[data-vorlage]");
  if (!btn) return;
  const v = ST_S.blockVorlagen[+btn.dataset.vorlage];
  if (!v) return;
  const kopie = JSON.parse(JSON.stringify(v));
  kopie.id = stBlockNeuId("vorlage");
  ST_S.blocks.push(kopie);
  stBlockGeaendert(true);
  stBlockStatus("Vorlage eingefügt: " + (ST_BLOCK_VORLAGE_LABEL[v.id] || v.name || "") + " – noch speichern.");
});

// ---------------- Live-Simulator (Testlauf im Browser) ----------------
function stSimEffektText(sim) {
  const teile = [];
  if (sim.geld_delta) teile.push("Geld " + (sim.geld_delta > 0 ? "+" : "") + zahl(sim.geld_delta) + " EUR");
  if (sim.ruf_delta) teile.push("Ruf " + (sim.ruf_delta > 0 ? "+" : "") + zahl(sim.ruf_delta));
  if (sim.toene && sim.toene.length) teile.push("Ton: " + sim.toene.join(", "));
  if (sim.bonus_faktoren && sim.bonus_faktoren.length)
    teile.push("Bonus ×" + sim.bonus_faktoren.join(" × "));
  return teile.length ? " · " + teile.join(" · ") : "";
}
function stSimStandLesen() {
  const ganz = (id, lo, hi, standard) => {
    const el = $(id);
    const v = el ? parseInt(el.value, 10) : NaN;
    return Number.isFinite(v) ? stClamp(v, lo, hi) : standard;
  };
  return {
    geld: ganz("simGeld", -100000, 1000000, 0),
    ruf: ganz("simRuf", 0, 10000, 0),
    tag: ganz("simTag", 0, 100000, 0),
  };
}
function stSimReglerBinden(rangeId, zahlId) {
  const range = $(rangeId), num = $(zahlId);
  if (!range || !num) return;
  range.addEventListener("input", () => { num.value = range.value; });
  num.addEventListener("input", () => {
    const v = parseFloat(num.value);
    if (Number.isFinite(v)) range.value = stClamp(v, +range.min, +range.max);
  });
}
let stSimAudioCtx = null;
function stSimTon(name) {
  try {
    const AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return;
    if (!stSimAudioCtx) stSimAudioCtx = new AC();
    const ctx = stSimAudioCtx;
    if (ctx.state === "suspended") ctx.resume();
    const map = { Click: [880, "sine"], Event: [660, "sine"],
                  Cash: [1320, "triangle"], Warn: [220, "square"],
                  Upgrade: [990, "sine"] };
    const spec = map[name] || map.Click;
    const ton = (freq, start, dauer, typ) => {
      const osc = ctx.createOscillator(), gain = ctx.createGain();
      osc.type = typ; osc.frequency.value = freq;
      gain.gain.setValueAtTime(0.05, start);
      gain.gain.exponentialRampToValueAtTime(0.001, start + dauer);
      osc.connect(gain); gain.connect(ctx.destination);
      osc.start(start); osc.stop(start + dauer);
    };
    const t0 = ctx.currentTime;
    ton(spec[0], t0, 0.1, spec[1]);
    if (name === "Upgrade") ton(1320, t0 + 0.09, 0.12, "sine");
    if (name === "Cash") ton(1760, t0 + 0.07, 0.09, "triangle");
  } catch (e) { /* Ton ist nur eine Vorschau – Fehler sind egal. */ }
}
function stSimErgebnisZeigen(erg) {
  const box = $("simErgebnis");
  if (!box) return;
  const sel = $("simEreignis");
  const label = sel && sel.options[sel.selectedIndex]
    ? sel.options[sel.selectedIndex].textContent : erg.ereignis;
  const treffer = erg.ergebnisse.filter((e) => e.status === "treffer").length;
  const s = erg.summen;
  const delta = (v) => (v > 0 ? "+" : "") + zahl(v);
  const cls = (v) => v > 0 ? "simplus" : v < 0 ? "simminus" : "";
  box.innerHTML =
    `<span class="simsumme">Testlauf: ${esc(label)} · Stand Geld ${zahl(erg.stand.geld)} EUR, Ruf ${zahl(erg.stand.ruf)}, Tag ${zahl(erg.stand.tag)}</span><br>`
    + `Treffer: ${zahl(treffer)} von ${zahl(erg.ergebnisse.length)} Bausteinen · `
    + `<span class="${cls(s.geld_delta)}">Geld Δ ${delta(s.geld_delta)} EUR</span> · `
    + `<span class="${cls(s.ruf_delta)}">Ruf Δ ${delta(s.ruf_delta)}</span>`
    + (s.bonus_faktor !== 1 ? ` · Bonus ×${zahl(s.bonus_faktor)}` : "")
    + `<br>HUD-Meldung: ${s.meldungen.length ? esc(s.meldungen.join(" · ")) : "keine"}`
    + `<br>SFX-Ton: ${s.toene.length ? esc(s.toene.join(", ")) : "keine"}`
    + `<br><span class="klein">Nur Testlauf – im Spiel wird nichts verändert.</span>`;
}
function stSimTeste() {
  const sel = $("simEreignis");
  const ereignis = sel ? sel.value : "woche_ende";
  const stand = stSimStandLesen();
  ST_S.simStand = stand;
  const erg = stSimuliere(ST_S.blocks, ereignis, stand);
  ST_S.simMap = {};
  for (const e of erg.ergebnisse) ST_S.simMap[e.id] = e;
  stSimErgebnisZeigen(erg);
  stBlockZeichne();
  if (!ST_S.blocks.length) stBlockStatus("Noch keine Bausteine zum Testen.");
  const stumm = $("simStumm");
  if (!stumm || !stumm.checked) {
    const gesehen = [];
    for (const t of erg.summen.toene)
      if (!gesehen.includes(t)) gesehen.push(t);
    gesehen.forEach((t, i) => setTimeout(() => stSimTon(t), i * 160));
  }
}
const btnSimTestEl = $("btnSimTest");
if (btnSimTestEl) btnSimTestEl.addEventListener("click", stSimTeste);
stSimReglerBinden("simGeldRange", "simGeld");
stSimReglerBinden("simRufRange", "simRuf");
stSimReglerBinden("simTagRange", "simTag");

// ---------------- Mod-Paket: Export / Laden mit Vorschau ----------------
function stModStatus(text) {
  const el = $("modStatus");
  if (el) el.textContent = text;
}
function stModKontext() {
  const ids = Object.keys(ST_S.luaMissionen);
  return {
    cfgSpecs: ST_S.luaSpecs || {},
    missionIds: ids.length ? ids
      : (ST_S.luaMissionenListe || []).map((m) => m.id),
  };
}
async function stModSammlePaket() {
  let cfg = null, missionen = null;
  if (Object.keys(ST_LUA_INPUTS).length) {
    cfg = stLuaSammle();
    missionen = stLuaSammleMissionen();
  }
  let szene = ST_S.scene, dorf = ST_S.village;
  const jobs = [];
  if (!cfg) jobs.push(stHoleJson("/api/lua-config").then((lua) => {
    cfg = {};
    for (const [key, spec] of Object.entries(lua.cfg || {}))
      cfg[key] = spec.wert;
    missionen = (lua.missionen || []).map((m) => ({ id: m.id, titel: m.titel }));
    if (!Object.keys(ST_S.luaSpecs || {}).length) ST_S.luaSpecs = lua.cfg || {};
  }).catch(() => {}));
  if (!szene) jobs.push(stHoleJson("/api/scene").then((d) => { szene = d; }).catch(() => {}));
  if (!dorf) jobs.push(stHoleJson("/api/village").then((d) => { dorf = d; }).catch(() => {}));
  await Promise.all(jobs);
  const jetzt = new Date();
  const pad = (n) => String(n).padStart(2, "0");
  const stempel = `${jetzt.getFullYear()}${pad(jetzt.getMonth() + 1)}${pad(jetzt.getDate())}`
    + `-${pad(jetzt.getHours())}${pad(jetzt.getMinutes())}${pad(jetzt.getSeconds())}`;
  const paket = {
    format: "asylheim-mod-paket", format_version: 1, studio_version: "v6",
    exportiert_am: jetzt.toISOString(), name: "asylheim-mod-paket-" + stempel,
    bloecke: JSON.parse(JSON.stringify(ST_S.blocks || [])),
  };
  if (cfg) paket.cfg = cfg;
  if (missionen) paket.missionen = missionen;
  if (szene) paket.szene = szene;
  if (dorf) paket.dorf = dorf;
  return { paket, stempel };
}
async function stModExportiere() {
  stModStatus("Mod-Paket wird zusammengestellt …");
  try {
    const { paket, stempel } = await stModSammlePaket();
    const pruef = stModPaketPruefe(paket, stModKontext());
    if (pruef.fehler.length) {
      stModStatus("Export abgebrochen: " + pruef.fehler[0]
        + " (Details im Browser-Protokoll der Vorschau).");
      return;
    }
    const blob = new Blob([JSON.stringify(paket, null, 2) + "\n"],
      { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const datei = `asylheim-mod-paket-${stempel}.json`;
    const a = document.createElement("a");
    a.href = url; a.download = datei;
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    stModStatus(`Gespeichert: ${datei} (${zahl(paket.bloecke.length)} Bausteine, `
      + `${zahl(paket.cfg ? Object.keys(paket.cfg).length : 0)} Regelwerte, `
      + `${zahl(paket.missionen ? paket.missionen.length : 0)} Missionen).`);
  } catch (e) {
    stModStatus("Export fehlgeschlagen: " + e.message);
  }
}
function stModLeeren() {
  ST_S.modPaket = null;
  const box = $("modVorschauBox");
  if (box) box.style.display = "none";
  const btnA = $("btnModAnwenden"), btnB = $("btnModAbbrechen");
  if (btnA) btnA.disabled = true;
  if (btnB) btnB.disabled = true;
}
function stModVorschauZeigen(paket, pruef) {
  const box = $("modVorschauBox"), el = $("modVorschau");
  if (!box || !el) return;
  const v = pruef.vorschau;
  const zeilen = [];
  zeilen.push(`<strong>${esc(paket.name || "Mod-Paket")}</strong> · Format v${zahl(paket.format_version)}`
    + (paket.exportiert_am ? ` · exportiert ${esc(paket.exportiert_am)}` : ""));
  zeilen.push(`${zahl(v.bloecke)} Scratch-Bausteine · ${zahl(v.cfg)} Regelwerte (CFG) · ${zahl(v.missionen)} Missionstitel`);
  zeilen.push(`Halle (Szene): ${v.szene ? "enthalten" : "nicht enthalten"} · Dorf Hesepe: ${v.dorf ? "enthalten" : "nicht enthalten"}`);
  if (pruef.fehler.length) {
    zeilen.push(`<span class="modfehler">Prüfung fehlgeschlagen (${zahl(pruef.fehler.length)}):<br>`
      + pruef.fehler.map((f) => esc(f)).join("<br>") + "</span>");
  } else {
    zeilen.push("Prüfung bestanden. Mit „Mod-Paket anwenden“ werden die Werte in die Felder übernommen (noch nicht gespeichert).");
  }
  el.innerHTML = zeilen.join("<br>");
  box.style.display = "";
  $("btnModAnwenden").disabled = pruef.fehler.length > 0;
  $("btnModAbbrechen").disabled = false;
}
function stModWaehle(ev) {
  const file = ev.target.files && ev.target.files[0];
  ev.target.value = "";
  if (!file) return;
  file.text().then((text) => {
    let paket = null;
    try { paket = JSON.parse(text); }
    catch (e) {
      stModLeeren();
      stModStatus("Laden fehlgeschlagen: keine gültige JSON-Datei.");
      return;
    }
    ST_S.modPaket = paket;
    const pruef = stModPaketPruefe(paket, stModKontext());
    stModVorschauZeigen(paket, pruef);
    stModStatus(pruef.fehler.length
      ? "Mod-Paket ungültig – Fehler in der Vorschau."
      : "Mod-Paket geprüft – Vorschau unten, noch nichts übernommen.");
  }).catch(() => stModStatus("Laden fehlgeschlagen: Datei nicht lesbar."));
}
function stModAnwenden() {
  const paket = ST_S.modPaket;
  if (!paket) return;
  const pruef = stModPaketPruefe(paket, stModKontext());
  if (pruef.fehler.length) {
    stModStatus("Anwenden abgebrochen: " + pruef.fehler[0]);
    return;
  }
  const teile = [];
  if (Array.isArray(paket.bloecke)) {
    ST_S.blocks = JSON.parse(JSON.stringify(paket.bloecke));
    ST_S.simMap = null;
    stBlockZeichne();
    stBlockVorschauHole();
    teile.push(zahl(paket.bloecke.length) + " Bausteine");
  }
  if (paket.cfg && typeof paket.cfg === "object") {
    for (const [key, wert] of Object.entries(paket.cfg)) stLuaSetze(key, wert);
    stLuaMargen();
    stLuaVorschau();
    teile.push(zahl(Object.keys(paket.cfg).length) + " Regelwerte");
  }
  if (Array.isArray(paket.missionen)) {
    for (const m of paket.missionen) {
      const inp = ST_S.luaMissionen[m.id];
      if (inp) inp.value = m.titel;
      stMissionKartePruefe(m.id);
    }
    stLuaVorschau();
    teile.push(zahl(paket.missionen.length) + " Missionstitel");
  }
  let welt = false;
  if (paket.szene) { ST_S.scene = JSON.parse(JSON.stringify(paket.szene)); welt = true; teile.push("Halle"); }
  if (paket.dorf) { ST_S.village = JSON.parse(JSON.stringify(paket.dorf)); welt = true; teile.push("Dorf Hesepe"); }
  if (welt) {
    ST_S.dirtyHalle = true;
    ST_S.dirtyDorf = true;
    stHistMerken();
    stAuswahlFuellen();
    stSyncInspektor();
    stDraw();
  }
  stModLeeren();
  stModStatus("Mod-Paket übernommen: " + teile.join(", ")
    + " – noch nicht gespeichert. Bitte die Speicherknöpfe nutzen "
    + "(Halle/Dorf, Regeln speichern, Bausteine speichern).");
}
const btnModExportEl = $("btnModExport");
if (btnModExportEl) btnModExportEl.addEventListener("click", stModExportiere);
const fileModImportEl = $("fileModImport");
if (fileModImportEl) fileModImportEl.addEventListener("change", stModWaehle);
const btnModAnwendenEl = $("btnModAnwenden");
if (btnModAnwendenEl) btnModAnwendenEl.addEventListener("click", stModAnwenden);
const btnModAbbrechenEl = $("btnModAbbrechen");
if (btnModAbbrechenEl) btnModAbbrechenEl.addEventListener("click", () => {
  stModLeeren();
  stModStatus("Mod-Paket verworfen – nichts wurde übernommen.");
});

// ---------------- 3D-Inspektor (Mesh-Geometrie) ----------------
function stMeshMitteUndGroesse(d) {
  const ecken = d.ecken || [];
  if (!ecken.length) return { mitte: [0, 0, 0], groesse: 1 };
  const min = [Infinity, Infinity, Infinity];
  const max = [-Infinity, -Infinity, -Infinity];
  ecken.forEach((v) => {
    for (let i = 0; i < 3; i++) {
      min[i] = Math.min(min[i], v[i]);
      max[i] = Math.max(max[i], v[i]);
    }
  });
  const mitte = min.map((m, i) => (m + max[i]) / 2);
  const groesse = Math.max(max[0] - min[0], max[1] - min[1], max[2] - min[2], 0.001);
  return { mitte, groesse };
}
function stMeshZeichne() {
  const cv = $("meshCanvas");
  const d = ST_S.mesh;
  if (!cv || !d) return;
  const ctx = cv.getContext("2d");
  const W = cv.width, H = cv.height;
  ctx.fillStyle = "#191d18";
  ctx.fillRect(0, 0, W, H);
  const mg = stMeshMitteUndGroesse(d);
  const ca = Math.cos(ST_S.meshAz), sa = Math.sin(ST_S.meshAz);
  const ce = Math.cos(ST_S.meshEl), se = Math.sin(ST_S.meshEl);
  const dreh = (x, y, z) => {
    const xr = x * ca - y * sa;
    const yr = x * sa + y * ca;
    return [xr, yr * ce - z * se, yr * se + z * ce];
  };
  const skala = (Math.min(W, H) * 0.82) / (mg.groesse * ST_S.meshDist);
  const proj = (d.ecken || []).map((v) => {
    const r = dreh(v[0] - mg.mitte[0], v[1] - mg.mitte[1], v[2] - mg.mitte[2]);
    return { x: W / 2 + r[0] * skala, y: H / 2 - r[2] * skala, tiefe: r[1] };
  });
  const licht = [-0.45, -0.65, 0.75];
  const flaechen = (d.dreiecke || []).map((tri, i) => {
    const p = tri.map((idx) => proj[idx]).filter(Boolean);
    const tiefe = p.reduce((s, q) => s + q.tiefe, 0) / Math.max(1, p.length);
    let hell = 0.85;
    const n = (d.normalen || [])[i];
    if (n) {
      const nl = Math.hypot(n[0], n[1], n[2]) || 1;
      const rn = dreh(n[0] / nl, n[1] / nl, n[2] / nl);
      const punkt = (rn[0] * licht[0] + rn[1] * licht[1] + rn[2] * licht[2]) * 0.5 + 0.5;
      hell = 0.45 + 0.65 * Math.max(0, Math.min(1, punkt));
    }
    return { p, tiefe, hell, farbe: (d.farben || [])[i] || [210, 205, 190] };
  }).sort((a, b) => a.tiefe - b.tiefe);
  const draht = ST_S.meshModus === "draht";
  flaechen.forEach((f) => {
    if (f.p.length < 3) return;
    ctx.beginPath();
    f.p.forEach((q, i) => { if (i === 0) ctx.moveTo(q.x, q.y); else ctx.lineTo(q.x, q.y); });
    ctx.closePath();
    if (draht) {
      ctx.strokeStyle = "rgba(236,231,217,0.8)";
      ctx.lineWidth = 1;
      ctx.stroke();
    } else {
      const c = f.farbe;
      const m = (v) => Math.max(0, Math.min(255, Math.round(v * f.hell)));
      ctx.fillStyle = `rgb(${m(c[0])},${m(c[1])},${m(c[2])})`;
      ctx.fill();
      ctx.strokeStyle = "rgba(20,22,18,0.35)";
      ctx.lineWidth = 0.5;
      ctx.stroke();
    }
  });
}
async function stOeffneMesh(kennung) {
  const box = $("meshInspector");
  const info = $("meshInfo");
  const titel = $("meshTitel");
  if (box) box.style.display = "";
  if (titel) titel.textContent = "3D-Inspektor";
  if (info) info.textContent = "Modell wird geladen …";
  try {
    const d = await stHoleJson("/api/mesh-geometry?name=" + encodeURIComponent(kennung));
    ST_S.mesh = d;
    ST_S.meshAz = 0.7; ST_S.meshEl = 0.45; ST_S.meshDist = 3.0;
    if (titel) titel.textContent = "3D-Inspektor: " + (d.name || d.kennung || kennung);
    if (info) {
      const masse = d.masse_m || {};
      const anzahl = d.anzahl || {};
      info.textContent = `${d.name || d.kennung} (${d.kennung}) · Gruppe ${d.gruppe || "–"} · `
        + `Ecken: ${zahl(anzahl.ecken)} · Dreiecke: ${zahl(anzahl.dreiecke)} · `
        + `Maße: ${zahl(masse.x)} × ${zahl(masse.y)} × ${zahl(masse.z)} m (Länge × Breite × Höhe)`;
    }
    stMeshZeichne();
    if (box && box.scrollIntoView) box.scrollIntoView({ block: "nearest" });
  } catch (e) {
    if (info) info.textContent = "3D-Modell nicht ladbar: " + e.message;
  }
}
const meshCanvasEl = $("meshCanvas");
if (meshCanvasEl) {
  meshCanvasEl.addEventListener("pointerdown", (ev) => {
    ST_S.meshDrag = { x: ev.clientX, y: ev.clientY };
    meshCanvasEl.setPointerCapture(ev.pointerId);
  });
  meshCanvasEl.addEventListener("pointermove", (ev) => {
    if (!ST_S.meshDrag) return;
    ST_S.meshAz += (ev.clientX - ST_S.meshDrag.x) * 0.01;
    ST_S.meshEl = Math.max(-1.4, Math.min(1.4,
      ST_S.meshEl + (ev.clientY - ST_S.meshDrag.y) * 0.01));
    ST_S.meshDrag = { x: ev.clientX, y: ev.clientY };
    stMeshZeichne();
  });
  meshCanvasEl.addEventListener("pointerup", () => { ST_S.meshDrag = null; });
  meshCanvasEl.addEventListener("pointercancel", () => { ST_S.meshDrag = null; });
  meshCanvasEl.addEventListener("wheel", (ev) => {
    ev.preventDefault();
    ST_S.meshDist = Math.max(1.2, Math.min(9,
      ST_S.meshDist * (ev.deltaY > 0 ? 1.12 : 0.89)));
    stMeshZeichne();
  }, { passive: false });
}
const meshModusEl = $("meshModus");
if (meshModusEl) meshModusEl.addEventListener("change", (ev) => {
  ST_S.meshModus = ev.target.value;
  stMeshZeichne();
});
const btnMeshResetEl = $("btnMeshReset");
if (btnMeshResetEl) btnMeshResetEl.addEventListener("click", () => {
  ST_S.meshAz = 0.7; ST_S.meshEl = 0.45; ST_S.meshDist = 3.0;
  stMeshZeichne();
});
const btnMeshCloseEl = $("btnMeshClose");
if (btnMeshCloseEl) btnMeshCloseEl.addEventListener("click", () => {
  const box = $("meshInspector");
  if (box) box.style.display = "none";
});

// ---------------- Start: erst beim Klick auf „Studio“ ----------------
// === v7-LOGIK-START (reine Funktionen ohne DOM, per Node testbar) ===
const HS_TRI_ZIEL = 2800;
const HS_LOD_FAKTOR = { nahe: 1.0, mittel: 0.45, fern: 0.18 };
const HS_TRI_BASIS = { bank: 420, baumarkt: 420, markt: 380, tankstelle: 260,
  kirche: 340, schule: 360, bahnhof: 300, platz: 40, haus: 180 };
function hsNorm360(w) { const x = (+w || 0) % 360; return x < 0 ? x + 360 : x; }
function hsWinkelDiff(a, b) {
  let d = hsNorm360(a) - hsNorm360(b);
  if (d > 180) d -= 360; else if (d < -180) d += 360;
  return d;
}
function hsHeadingVonNach(kx, ky, x, y) {
  return hsNorm360(Math.atan2((+x || 0) - (+kx || 0),
    (+y || 0) - (+ky || 0)) * 180 / Math.PI);
}
function hsTriBasis(g) {
  if (!g) return 220;
  const id = String(g.id || "").toLowerCase();
  for (const k of ["kirche", "schule", "bahnhof", "platz"]) {
    if (id.indexOf(k) >= 0) return HS_TRI_BASIS[k];
  }
  return HS_TRI_BASIS[String(g.typ || "").toLowerCase()] || 220;
}
function hsLodGrenzen(sichtweite, lodGrenze) {
  const fern = Math.max(0, +sichtweite || 0);
  const nahe = Math.max(0, Math.min(+lodGrenze || 0, fern));
  return { nahe: nahe, mittel: nahe + (fern - nahe) * 0.55, fern: fern };
}
function hsBudgetRechne(liste, kamera, sichtweite, winkel, fov, lodGrenze) {
  const grenzen = hsLodGrenzen(sichtweite, lodGrenze);
  const halb = Math.max(0, Math.min(180, (+fov || 0) / 2));
  const kx = +(kamera && kamera.x) || 0;
  const ky = +(kamera && kamera.y) || 0;
  const erg = { nahe: { geb: 0, tri: 0 }, mittel: { geb: 0, tri: 0 },
    fern: { geb: 0, tri: 0 }, gesamtTri: 0, sichtbar: 0, eintraege: [],
    grenzen: grenzen };
  (liste || []).forEach((g) => {
    const dist = Math.hypot((+g.x || 0) - kx, (+g.y || 0) - ky);
    let klasse = "raus";
    if (dist <= grenzen.fern) {
      const diff = dist < 0.001 ? 0
        : Math.abs(hsWinkelDiff(hsHeadingVonNach(kx, ky, g.x, g.y), winkel));
      if (diff <= halb) {
        klasse = dist <= grenzen.nahe ? "nahe"
          : (dist <= grenzen.mittel ? "mittel" : "fern");
      }
    }
    const tri = klasse === "raus" ? 0
      : Math.round(hsTriBasis(g) * HS_LOD_FAKTOR[klasse]);
    erg.eintraege.push({ id: String(g.id || ""), klasse: klasse, tri: tri,
      dist: Math.round(dist * 10) / 10 });
    if (klasse !== "raus") {
      erg[klasse].geb += 1; erg[klasse].tri += tri;
      erg.gesamtTri += tri; erg.sichtbar += 1;
    }
  });
  erg.auslastung = Math.round(erg.gesamtTri / HS_TRI_ZIEL * 1000) / 10;
  erg.stufe = erg.gesamtTri <= HS_TRI_ZIEL ? "im-ziel"
    : (erg.gesamtTri <= 3800 ? "teuer" : "drueber");
  erg.fps = erg.gesamtTri <= 0 ? 50
    : Math.max(6, Math.min(50, Math.round(50 * HS_TRI_ZIEL / erg.gesamtTri)));
  return erg;
}
function hsTagesPhase(stunde) {
  const h = ((+stunde || 0) % 24 + 24) % 24;
  if (h < 5) return { phase: "Nacht", dunkel: 1 };
  if (h < 7) return { phase: "Morgengrauen", dunkel: 0.55 };
  if (h < 12) return { phase: "Morgen", dunkel: 0.15 };
  if (h < 17) return { phase: "Tag", dunkel: 0 };
  if (h < 19) return { phase: "Abend", dunkel: 0.3 };
  if (h < 21) return { phase: "Dämmerung", dunkel: 0.6 };
  return { phase: "Nacht", dunkel: 1 };
}
function hsNaechsteAbfahrt(minutenJetzt, taktMinuten) {
  const takt = Math.max(1, Math.round(+taktMinuten || 15));
  const jetzt = ((Math.round(+minutenJetzt || 0) % 1440) + 1440) % 1440;
  const bis = (takt - (jetzt % takt)) % takt;
  return { minutenBis: bis, zielMinuten: (jetzt + bis) % 1440 };
}
function hsZugStand(minutenJetzt) {
  const m = ((+minutenJetzt || 0) % 1440 + 1440) % 1440;
  const z = m % 24;
  if (z < 12) {
    const f = z / 12;
    return { anteil: f, richtung: "hin",
      richtungText: "Hesepe nach Bramsche",
      minutenBisEndstation: Math.round((1 - f) * 12) };
  }
  const f = (z - 12) / 12;
  return { anteil: 1 - f, richtung: "zurueck",
    richtungText: "Bramsche nach Hesepe",
    minutenBisEndstation: Math.round((1 - f) * 12) };
}
// === v7-LOGIK-ENDE ===

// ---------------- Studio v7: 1:1-Weltkarte & Sichtweiten-Labor ----------------
const hsCanvasEl = $("hesepeCanvas");
const HS_S = { daten: null, budget: null, sel: null, drag: null,
  view: { cx: 0, cy: -32, scale: 3 }, kamera: { x: 0, y: -32 },
  stunde: 10, wetter: "klar", poiAus: new Set(), poiHover: null,
  release: null, hover9: null, hover10: null, hover11: null, hover12: null,
  hover13: null, hover14: null, hover15: null, hover16: null,
  hover17: null, hover18: null, hover19: null };
function hsW() { return hsCanvasEl ? hsCanvasEl.width : 1200; }
function hsH() { return hsCanvasEl ? hsCanvasEl.height : 640; }
function hsPx(x) { return (x - HS_S.view.cx) * HS_S.view.scale + hsW() / 2; }
function hsPy(y) { return (HS_S.view.cy - y) * HS_S.view.scale + hsH() / 2; }
function hsBildZuWelt(px, py) {
  const v = HS_S.view;
  return { x: v.cx + (px - hsW() / 2) / v.scale,
           y: v.cy - (py - hsH() / 2) / v.scale };
}
function hsBildPos(ev) {
  const r = hsCanvasEl.getBoundingClientRect();
  return { x: (ev.clientX - r.left) * hsW() / Math.max(1, r.width),
           y: (ev.clientY - r.top) * hsH() / Math.max(1, r.height) };
}
function hsRead(id, standard) {
  const el = $(id);
  const v = el ? parseFloat(el.value) : NaN;
  return Number.isFinite(v) ? v : standard;
}
function hsRegler() {
  return { sicht: hsRead("hesepeSichtweite", 220),
    winkel: hsRead("hesepeWinkel", 0), fov: hsRead("hesepeFov", 70),
    lod: hsRead("hesepeLod", 90) };
}
function hsEbene(id) { const el = $(id); return !el || el.checked; }
function hsZoomText() {
  const el = $("hesepeZoom");
  if (el) el.textContent = "Zoom "
    + zahl(Math.round(HS_S.view.scale * 10) / 10) + " px/m";
}
function hsBounds() {
  const d = HS_S.daten;
  if (d && d.meta && Array.isArray(d.meta.bounds)) return d.meta.bounds;
  return [-75, -73, 75, 0];
}
function hsEinpassen() {
  const b = hsBounds(); const v = HS_S.view;
  v.cx = (b[0] + b[2]) / 2; v.cy = (b[1] + b[3]) / 2;
  v.scale = stClamp(Math.min(hsW() / Math.max(1, b[2] - b[0]),
    hsH() / Math.max(1, b[3] - b[1])), 0.5, 60);
  hsZoomText();
}
function hsZoomUm(faktor, mitx, mity) {
  const v = HS_S.view;
  const px = mitx == null ? hsW() / 2 : mitx;
  const py = mity == null ? hsH() / 2 : mity;
  const w0 = hsBildZuWelt(px, py);
  v.scale = stClamp(v.scale * faktor, 0.5, 60);
  const w1 = hsBildZuWelt(px, py);
  v.cx += w0.x - w1.x; v.cy += w0.y - w1.y;
  hsZoomText(); hsZeichne();
}
function hsRgbVon(farbe) {
  if (Array.isArray(farbe) && farbe.length >= 3) {
    return [stClamp(Math.round(+farbe[0] || 0), 0, 255),
      stClamp(Math.round(+farbe[1] || 0), 0, 255),
      stClamp(Math.round(+farbe[2] || 0), 0, 255)];
  }
  if (typeof farbe === "string" && /^#[0-9a-fA-F]{6}$/.test(farbe.trim())) {
    return stUnhex(farbe.trim());
  }
  return null;
}
function hsFarbeCss(farbe, standard) {
  const rgb = hsRgbVon(farbe);
  return rgb ? stRgb(rgb[0], rgb[1], rgb[2]) : standard;
}
function hsRgbaCss(farbe, alpha, standard) {
  const rgb = hsRgbVon(farbe) || standard;
  return "rgba(" + rgb[0] + "," + rgb[1] + "," + rgb[2] + "," + alpha + ")";
}
// ---------------- Studio v8: Pass-3-Orte, -Ebenen und Artefakt-Karte ----------------
const HS_POI_ARTEN = {
  BUS_HALT: { farbe: "#ffd76b", glyph: "H", label: "Bus-Haltestelle" },
  BAHNHOF: { farbe: "#4da3ff", glyph: "B", label: "Bahnhof" },
  BAHNUEBERGANG: { farbe: "#e07b39", glyph: "!", label: "Bahnübergang" },
  BRUECKE: { farbe: "#c8a876", glyph: "Br", label: "Brücke" },
  GEWAESSER: { farbe: "#5cc8e6", glyph: "~", label: "Gewässer" }
};
function hsPoiArt(p) {
  return HS_POI_ARTEN[(p && p.kindName) || ""]
    || { farbe: "#ffd76b", glyph: "O", label: "Pass-3-Ort" };
}
function hsPoiDist(p) { return Math.hypot(+p.x || 0, +p.y || 0); }
function hsPoiSichtbar(p) { return !(p && HS_S.poiAus.has(p.id)); }
// ---------------- Studio v9: 1:1-Bus-Haltestellen (6) & Bulli-Auftraege (6) ----------------
// Die Tabellen stehen kanonisch in fortschritt.js (window.HS9_*):
// Haltestellen aus gta_hesepe_1to1_pois.h, Auftraege aus
// gta_hesepe_contracts.h. Die Fallback-Kopien hier halten die Karte
// auch ohne fortschritt.js funktionsfaehig (gleiche Werte).
const HS9_FALLBACK_BUS = [
  {id: "bus-lab", name: "HESEPE LAB", x: 8, y: -18, zoneId: 0},
  {id: "bus-rehhagen", name: "IM REHHAGEN", x: -203, y: 55, zoneId: 0},
  {id: "bus-sonderposten", name: "B68 SONDERPOSTEN", x: 1020, y: 260, zoneId: 3},
  {id: "bus-b68-b218", name: "B68/B218 ANSCHLUSS", x: 765, y: -495, zoneId: 2},
  {id: "bus-kirche", name: "HESEPE KIRCHE", x: 1044, y: -175, zoneId: 4},
  {id: "bus-bahnhof", name: "BAHNHOF HESEPE", x: 1252, y: -735, zoneId: 5},
];
const HS9_FALLBACK_JOBS = [
  {id: "bahnhof-shuttle", name: "Bahnhof-Shuttle", code: "BAHNHOF-SHUTTLE",
   pickup: {label: "BAHNHOF", x: 1080, y: -440}, mid: null,
   drop: {label: "LAB-TOR", x: 0, y: -20}, timeLimitSec: 150, baseEUR: 42, baseRuf: 4},
  {id: "sonderposten-lieferung", name: "Sonderposten-Lieferung", code: "SONDERPOSTEN-EINKAUF",
   pickup: {label: "SONDERPOSTEN", x: 1020, y: 300}, mid: null,
   drop: {label: "LAB-TOR", x: 0, y: -20}, timeLimitSec: 140, baseEUR: 38, baseRuf: 3},
  {id: "b68-b218-postfahrt", name: "B68/B218-Postfahrt", code: "B68-AKTENKURIER",
   pickup: {label: "LAB-TOR", x: 0, y: -20}, mid: {label: "KIRCHE", x: 1062, y: -175},
   drop: {label: "LAB-TOR", x: 0, y: -20}, timeLimitSec: 150, baseEUR: 40, baseRuf: 4},
  {id: "kirchengemeinde-hilfe", name: "Kirchengemeinde-Hilfe", code: "GRUNDSCHUL-LIEFERUNG",
   pickup: {label: "LAB-TOR", x: 0, y: -20}, mid: null,
   drop: {label: "GRUNDSCHULE", x: 860, y: -515}, timeLimitSec: 130, baseEUR: 36, baseRuf: 3},
  {id: "rehhagen-express", name: "Rehhagen-Express", code: "B218-EXPRESSFAHRT",
   pickup: {label: "B68/B218", x: 730, y: -540}, mid: null,
   drop: {label: "BAHNHOF", x: 1080, y: -440}, timeLimitSec: 110, baseEUR: 24, baseRuf: 2},
  {id: "gross-hesepe-rundfahrt", name: "Groß-Hesepe-Rundfahrt", code: "REHHAGEN-RUNDFAHRT",
   pickup: {label: "REHHAGEN", x: 285, y: -38}, mid: {label: "SONDERPOSTEN", x: 1020, y: 300},
   drop: {label: "LAB-TOR", x: 0, y: -20}, timeLimitSec: 150, baseEUR: 42, baseRuf: 4},
];
const HS9_BUS = (window.HS9_BUS_STOPS && window.HS9_BUS_STOPS.length === 6)
  ? window.HS9_BUS_STOPS : HS9_FALLBACK_BUS;
const HS9_BULLI = (window.HS9_BULLI_JOBS && window.HS9_BULLI_JOBS.length === 6)
  ? window.HS9_BULLI_JOBS : HS9_FALLBACK_JOBS;
const HS9_FARE = window.HS9_BUS_FARE_EUR != null ? window.HS9_BUS_FARE_EUR : 2;
const HS9_FREE_RUF = window.HS9_BUS_FREE_RUF != null ? window.HS9_BUS_FREE_RUF : 85;
const HS9_FREE_DAY = window.HS9_BUS_FREE_DAY != null ? window.HS9_BUS_FREE_DAY : 10;
// ---------------- Studio v10: Entdeckungsorte, Nachtlaternen, Landleben ----------------
// Die Tabellen stehen kanonisch in fortschritt.js (window.HS10_*):
// 8 Entdeckungsorte (je +25 EUR, komplett +100 EUR = 300 EUR),
// 28 Nachtlaternen aus gta_hesepe_night_lamps.h (Warmgold
// 255,206,118, Leuchtkopf 5,6 m) und die Routen aus
// gta_hesepe_rural_life.h (Stichkanal-Binnenschiff 2,4 m/s im
// Osten, Niedersachsen-Traktor 4,2 m/s auf dem Wirtschaftsring
// im Westen/Norden). Fallback-Kopien halten die Karte auch ohne
// fortschritt.js funktionsfaehig (gleiche Werte).
const HS10_ENTD_EUR = window.HS10_ENTDECKUNG_EUR != null ? window.HS10_ENTDECKUNG_EUR : 25;
const HS10_ENTD_KOMPLETT_EUR = window.HS10_ENTDECKUNG_KOMPLETT_EUR != null ? window.HS10_ENTDECKUNG_KOMPLETT_EUR : 100;
const HS10_ENTD_GESAMT_EUR = window.HS10_ENTDECKUNG_GESAMT_EUR != null ? window.HS10_ENTDECKUNG_GESAMT_EUR : 300;
const HS10_FALLBACK_ORTE = [
  {id: "entd-lab-tor", name: "LAB HESEPE TOR", x: 8, y: -18, radius: 35},
  {id: "entd-rehhagen", name: "IM REHHAGEN", x: -203, y: 55, radius: 40},
  {id: "entd-sonderposten", name: "SONDERPOSTEN B68", x: 1020, y: 260, radius: 45},
  {id: "entd-b68-b218-bruecke", name: "B68/B218 BRUECKE", x: 765, y: -495, radius: 55},
  {id: "entd-kirche", name: "HESEPE KIRCHE", x: 1044, y: -175, radius: 35},
  {id: "entd-bahnhof", name: "BAHNHOF HESEPE", x: 1252, y: -735, radius: 50},
  {id: "entd-stichkanal-ufer", name: "STICHKANAL-UFER", x: 1292, y: -60, radius: 45},
  {id: "entd-windpark", name: "WINDPARK HESEPE", x: -380, y: 380, radius: 55},
];
const HS10_ORTE = (window.HS10_ENTDECKUNGSORTE && window.HS10_ENTDECKUNGSORTE.length === 8)
  ? window.HS10_ENTDECKUNGSORTE : HS10_FALLBACK_ORTE;
const HS10_FALLBACK_LAMPEN = [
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
const HS10_LAMPEN = (window.HS10_NACHTLAMPEN && window.HS10_NACHTLAMPEN.length === 28)
  ? window.HS10_NACHTLAMPEN : HS10_FALLBACK_LAMPEN;
const HS10_FALLBACK_KANAL = [
  [1310, 450], [1300, 200], [1292, -60], [1290, -350],
  [1300, -650], [1320, -950], [1350, -1150],
];
const HS10_KANAL = (window.HS10_KANAL_PUNKTE && window.HS10_KANAL_PUNKTE.length === 7)
  ? window.HS10_KANAL_PUNKTE : HS10_FALLBACK_KANAL;
const HS10_KANAL_SPEED = window.HS10_KANAL_SPEED != null ? window.HS10_KANAL_SPEED : 2.4;
const HS10_FALLBACK_RING = [
  [0, -60], [-90, -85], [-180, -80], [-215, -10], [-210, 90],
  [-160, 165], [-60, 195], [50, 195], [140, 160], [195, 95],
  [200, 10], [160, -55], [80, -85],
];
const HS10_RING = (window.HS10_RING_PUNKTE && window.HS10_RING_PUNKTE.length === 13)
  ? window.HS10_RING_PUNKTE : HS10_FALLBACK_RING;
const HS10_RING_SPEED = window.HS10_RING_SPEED != null ? window.HS10_RING_SPEED : 4.2;
const HS10_KANAL_EL = {id: "stichkanal-schiff", name: "Stichkanal-Binnenschiff",
  x: 1292, y: -60, speed: HS10_KANAL_SPEED, laengeM: 1603.4};
const HS10_RING_EL = {id: "niedersachsen-traktor", name: "Niedersachsen-Traktor (Wirtschaftsring)",
  x: -215, y: -10, speed: HS10_RING_SPEED, laengeM: 1178.9};
// ---------------- Studio v11: Bus-Haeuschen, Leitplanken, Bahnuebergang/Uhr ----------------
// Die Tabellen stehen kanonisch in fortschritt.js (window.HS11_*).
// Fallback-Kopien halten die Karte auch ohne fortschritt.js
// funktionsfaehig (gleiche Werte): 6 Glasdach-Bus-Haeuschen an den
// 1:1-Haltestellen, B68-Leitplanken an der Bruecke B68/B218 plus
// Im-Rehhagen-Leitpfosten-Reihe, 6 Kurven-Tafeln an der B68-Kurve,
// RB18-Bahnuebergang Bahnhofstrasse und St.-Martin-Kirchturm-Uhr.
const HS11_FALLBACK_HAEUSCHEN = [
  {id: "haeuschen-lab", name: "HESEPE LAB", x: 8, y: -18},
  {id: "haeuschen-rehhagen", name: "IM REHHAGEN", x: -203, y: 55},
  {id: "haeuschen-sonderposten", name: "B68 SONDERPOSTEN", x: 1020, y: 260},
  {id: "haeuschen-b68-b218", name: "B68/B218 ANSCHLUSS", x: 765, y: -495},
  {id: "haeuschen-kirche", name: "HESEPE KIRCHE", x: 1044, y: -175},
  {id: "haeuschen-bahnhof", name: "BAHNHOF HESEPE", x: 1252, y: -735},
];
const HS11_FALLBACK_LEITPLANKEN = [
  {id: "leitplanke-b68-bruecke-nord", name: "B68-Bruecke Leitplanke Nord",
   art: "leitplanke", punkte: [[690, -462], [765, -482], [845, -502]]},
  {id: "leitplanke-b68-bruecke-sued", name: "B68-Bruecke Leitplanke Sued",
   art: "leitplanke", punkte: [[690, -528], [765, -508], [845, -488]]},
  {id: "leitpfosten-rehhagen", name: "Im Rehhagen Leitpfosten-Reihe",
   art: "leitpfosten", punkte: [[40, -48], [280, 30], [520, 104], [760, 164]]},
];
const HS11_FALLBACK_TAFELN = [
  {id: "kurventafel-1", name: "Kurven-Tafel 1 (B68)", x: 700, y: -540},
  {id: "kurventafel-2", name: "Kurven-Tafel 2 (B68)", x: 760, y: -600},
  {id: "kurventafel-3", name: "Kurven-Tafel 3 (B68)", x: 820, y: -660},
  {id: "kurventafel-4", name: "Kurven-Tafel 4 (B68)", x: 880, y: -720},
  {id: "kurventafel-5", name: "Kurventafel 5 (B68)", x: 940, y: -780},
  {id: "kurventafel-6", name: "Kurven-Tafel 6 (B68)", x: 1000, y: -840},
];
const HS11_HAEUSCHEN = (window.HS11_BUSHAEUSCHEN
  && window.HS11_BUSHAEUSCHEN.length === 6)
  ? window.HS11_BUSHAEUSCHEN : HS11_FALLBACK_HAEUSCHEN;
const HS11_LEITPLANKEN_LISTE = (window.HS11_LEITPLANKEN
  && window.HS11_LEITPLANKEN.length === 3)
  ? window.HS11_LEITPLANKEN : HS11_FALLBACK_LEITPLANKEN;
const HS11_TAFELN = (window.HS11_KURVEN_TAFELN
  && window.HS11_KURVEN_TAFELN.length === 6)
  ? window.HS11_KURVEN_TAFELN : HS11_FALLBACK_TAFELN;
const HS11_BAHN_FALLBACK = window.HS11_BAHNUEBERGANG
  || {id: "rb18-bahnhofstrasse", name: "RB18-Bahnuebergang Bahnhofstrasse",
      x: 1115, y: -610, linie: "RB18"};
const HS11_UHR = window.HS11_KIRCHTURMUHR
  || {id: "st-martin-kirchturm-uhr", name: "St. Martin Kirchturm-Uhr",
      x: 1044, y: -175};
// ---------------- Studio v12: Dorfleben & Höfe, Sport/Feuerwehr/Park ----------------
// Die Tabellen stehen kanonisch in fortschritt.js (window.HS12_*).
// Fallback-Kopien (gleiche Werte): Klinker-Scheunen/Silos, Strohballen-Felder,
// Stichkanal-Anleger, Bahnhof-Signale, Dorf-Biergarten, Bolzplatz/Feuerwehr,
// Spielplatz, Pavillon und 4 Litfaßsäulen.
const HS12_FALLBACK_DORFLEBEN = [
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
const HS12_FALLBACK_SPORTPARK = [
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
const HS12_DORFLEBEN_LISTE = (window.HS12_DORFLEBEN
  && window.HS12_DORFLEBEN.length === 11)
  ? window.HS12_DORFLEBEN : HS12_FALLBACK_DORFLEBEN;
const HS12_SPORTPARK_LISTE = (window.HS12_SPORTPARK
  && window.HS12_SPORTPARK.length === 8)
  ? window.HS12_SPORTPARK : HS12_FALLBACK_SPORTPARK;
const HS12_ARTS = ["scheune", "silo", "strohballen", "anleger", "signal",
  "biergarten", "bolzplatz", "feuerwehr", "spielplatz", "pavillon",
  "litfasssaeule"];
function hs12Hover(el) { return HS_S.hover12 === el; }
function hs12ArtOk(art) { return HS12_ARTS.indexOf(art) >= 0; }
// ---------------- Studio v13: Umland & Gewerbe ----------------
// Die Tabelle steht kanonisch in fortschritt.js (window.HS13_UMLAND).
// Fallback-Kopie (gleiche Werte): historische Windmühle und Sägewerk,
// Kleingärten-Kolonie mit Obstwiese, Gewerbe-Hub an der B68 sowie
// B68-Lärmschutzwände und Kirchhof-Kapelle.
const HS13_FALLBACK_UMLAND = [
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
const HS13_UMLAND_LISTE = (window.HS13_UMLAND
  && window.HS13_UMLAND.length === 9)
  ? window.HS13_UMLAND : HS13_FALLBACK_UMLAND;
const HS13_ARTS = ["windmuehle", "saegewerk", "kleingarten", "obstwiese",
  "gewerbehub", "laermschutz", "kapelle"];
function hs13Hover(el) { return HS_S.hover13 === el; }
function hs13ArtOk(art) { return HS13_ARTS.indexOf(art) >= 0; }
// ---------------- Studio v14: Schleuse, Torhaus & Dorfhandwerk ----------------
// Die Tabelle steht kanonisch in fortschritt.js (window.HS14_SCHLEUSE).
// Fallback-Kopie (gleiche Werte): LAB-Torhaus und Eingangs-Pylon
// (P29), Stichkanal-Schleuse und Wertstoffhof (P30),
// 1:1-Obergeschoss-Fassaden und Oberlichter (P31),
// 6,2-m-LAB-Hallenarchitektur und Empore (P32) sowie Dorf-Bäckerei,
// Holzbrücke, Hofladen und Kirchenvorplatz (P33).
const HS14_FALLBACK_SCHLEUSE = [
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
const HS14_SCHLEUSE_LISTE = (window.HS14_SCHLEUSE
  && window.HS14_SCHLEUSE.length === 9)
  ? window.HS14_SCHLEUSE : HS14_FALLBACK_SCHLEUSE;
const HS14_ARTS = ["torhaus", "schleuse", "wertstoffhof", "oberlichter",
  "hallenarchitektur", "baeckerei", "holzbruecke", "hofladen",
  "kirchenvorplatz"];
function hs14Hover(el) { return HS_S.hover14 === el; }
function hs14ArtOk(art) { return HS14_ARTS.indexOf(art) >= 0; }
// ---------------- Studio v15: Bahnhof, Dorfkern & Wahrzeichen ----------------
// Die Tabelle steht kanonisch in fortschritt.js (window.HS15_WAHRZEICHEN).
// Fallback-Kopie (gleiche Werte): Bahnhof Hesepe RB18 (P34),
// B68/B218-Schilderbrücken und Ententeich (P35), Dorfkern mit
// Apotheke, Café und Kiosk (P36), Mühle, Preismast und Feuerwehr
// (P37), Schulhof und Sportplatz (P38), Scheunen und Silos (P39),
// Kanalanleger mit Biergarten und Park (P40), Kleingärten mit
// Lärmschutzwand und Wegkapelle (P41) sowie PostFX über dem LAB (P42).
const HS15_FALLBACK_WAHRZEICHEN = [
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
const HS15_WAHRZEICHEN_LISTE = (window.HS15_WAHRZEICHEN
  && window.HS15_WAHRZEICHEN.length === 12)
  ? window.HS15_WAHRZEICHEN : HS15_FALLBACK_WAHRZEICHEN;
const HS15_ARTS = ["bahnhof", "schilderbruecke", "ententeich",
  "ortspylon", "dorfkern", "wahrzeichen", "schulhof", "scheunen",
  "kanalpark", "kleingaerten", "postfx"];
function hs15Hover(el) { return HS_S.hover15 === el; }
function hs15ArtOk(art) { return HS15_ARTS.indexOf(art) >= 0; }

// ---------------- Studio v16: Maibaum, Trafoturm & Umland II ----------------
// Die Tabelle steht kanonisch in fortschritt.js (window.HS16_UMLAND2).
// Fallback-Kopie (gleiche Werte): Maibaum mit Dorffest (P43),
// Trafoturm mit Busdepot (P44), Funkturm mit Willkommensportal
// (P45), Bücherzellen mit Traktor-Unterstand (P46), Dorfladen-
// Ausleger mit Schwengelpumpe (P47) sowie der Spatial-Turbo
// über dem LAB (P48).
const HS16_FALLBACK_UMLAND2 = [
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
const HS16_UMLAND2_LISTE = (window.HS16_UMLAND2
  && window.HS16_UMLAND2.length === 10)
  ? window.HS16_UMLAND2 : HS16_FALLBACK_UMLAND2;
const HS16_ARTS = ["maibaum", "festpavillon", "trafo", "busdepot",
  "funkturm", "portal", "buecherzelle", "unterstand", "ausleger",
  "spatialturbo"];
function hs16Hover(el) { return HS_S.hover16 === el; }
function hs16ArtOk(art) { return HS16_ARTS.indexOf(art) >= 0; }

// ---------------- Studio v17: Meilenstein 50 (P49-P50) ----------------
// Die Tabelle steht kanonisch in fortschritt.js
// (window.HS17_MEILENSTEIN). Fallback-Kopie (gleiche Werte):
// Brunnenhaus mit Uhrtürmchen, Mosterei-Scheune, E-Bike-
// Ladestationen und Rankpergolen (P49) sowie Sportheim-
// Pergola mit Pokalvitrine, E-Auto-Schnellladesäulen,
// Sandstein-Flurkreuz und Digital-Busstelen (P50).
const HS17_FALLBACK_MEILENSTEIN = [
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
const HS17_MEILENSTEIN_LISTE = (window.HS17_MEILENSTEIN
  && window.HS17_MEILENSTEIN.length === 10)
  ? window.HS17_MEILENSTEIN : HS17_FALLBACK_MEILENSTEIN;
const HS17_ARTS = ["brunnenhaus", "mosterei", "ebike", "pergola",
  "sportheim", "ladesaeulen", "flurkreuz", "busstele"];
function hs17Hover(el) { return HS_S.hover17 === el; }
function hs17ArtOk(art) { return HS17_ARTS.indexOf(art) >= 0; }

// ---------------- Studio v18: Paritaet 54 (P51-P54) ----------------
// Die Tabelle steht kanonisch in fortschritt.js
// (window.HS18_PARITAET). Fallback-Kopie (gleiche Werte):
// St.-Martin-Steinbogen mit Laternenbogen, Heuwagen und
// P-Schildern (P51), 9,6-m-Aussichtsturm KANALBLICK mit
// Vogelhuetten, Bluehwiesen-Pavillon und Solar-Pollern (P52),
// Heseper Wochenmarkt-Staende mit Sandstein-Dorfbrunnen,
// Schaukasten und Granit-Pollern (P53) sowie Bahnhof-
// Bahnsteigdach mit Bahnhofsuhr-Portal, Fahrkartenautomat
// und Fahrradboxen (P54).
const HS18_FALLBACK_PARITAET = [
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
const HS18_PARITAET_LISTE = (window.HS18_PARITAET
  && window.HS18_PARITAET.length === 12)
  ? window.HS18_PARITAET : HS18_FALLBACK_PARITAET;
const HS18_ARTS = ["steinbogen", "laternenbogen", "heuwagen",
  "aussichtsturm", "vogelhuette", "bluetepavillon", "wochenmarkt",
  "dorfbrunnen", "schaukasten", "bahnsteigdach", "bahnhofsuhr",
  "fahrradboxen"];
function hs18Hover(el) { return HS_S.hover18 === el; }
function hs18ArtOk(art) { return HS18_ARTS.indexOf(art) >= 0; }

// ---------------- Studio v19: Paritaet 60 (P55-P60) ----------------
// Die Tabelle steht kanonisch in fortschritt.js
// (window.HS19_PARITAET). Fallback-Kopie (gleiche Werte):
// Sportheim-Kiosk, Tennisplatz, Calisthenics und Wegleuchten
// (P55), Kanu-Bootshaus mit Einstiegssteg, DLRG-Rettung und
// Anglerstegen (P56), Friedhofs-Sandsteintor, Holz-Glockenturm,
// Wasserstelle und Zypressen (P57), Feuerwehr-Steigerturm,
// E57-Sirenenmast, Hydranten-Insel und Geraeteschuppen (P58),
// Dorfgasthof-Grillpavillon, Boule-Bahn, Dorf-Backhaus und
// Fass-Tische (P59) sowie Meilenstein 60 mit Windschopfwerk,
// Dorf-Uhr-Obelisk, Klinker-Busunterstand und
// Eichenallee-Kandelabern (P60).
const HS19_FALLBACK_PARITAET = [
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
const HS19_PARITAET_LISTE = (window.HS19_PARITAET
  && window.HS19_PARITAET.length === 18)
  ? window.HS19_PARITAET : HS19_FALLBACK_PARITAET;
const HS19_ARTS = ["sportheimkiosk", "tennisplatz", "calisthenics",
  "bootshaus", "einstiegssteg", "anglersteg", "friedhoftor",
  "glockenturm", "zypressen", "steigerturm", "sirenenmast",
  "hydranteninsel", "grillpavillon", "boule", "backhaus",
  "windschopfwerk", "obelisk", "busunterstand"];
function hs19Hover(el) { return HS_S.hover19 === el; }
function hs19ArtOk(art) { return HS19_ARTS.indexOf(art) >= 0; }
function hs11BahnPos(daten) {
  const liste = daten && Array.isArray(daten.namedPois) ? daten.namedPois : [];
  const found = liste.find((p) => p && p.kindName === "BAHNUEBERGANG");
  if (found && Number.isFinite(+found.x) && Number.isFinite(+found.y)) {
    return {x: +found.x, y: +found.y};
  }
  return {x: HS11_BAHN_FALLBACK.x, y: HS11_BAHN_FALLBACK.y};
}
function hsJobPunkte9(job) {
  if (!job || !job.pickup || !job.drop) return [];
  return job.mid ? [job.pickup, job.mid, job.drop] : [job.pickup, job.drop];
}
function hsJobDistanz9(job) {
  const punkte = hsJobPunkte9(job);
  let gesamt = 0;
  for (let i = 1; i < punkte.length; i++) {
    gesamt += Math.hypot(+punkte[i].x - +punkte[i - 1].x,
      +punkte[i].y - +punkte[i - 1].y);
  }
  return Math.round(gesamt);
}
function hsJobRoute9(job) {
  return hsJobPunkte9(job).map((p) => p.label || "?").join(" → ");
}
function hsPunktSegment9(bild, ax, ay, bx, by) {
  const dx = bx - ax, dy = by - ay;
  const len2 = dx * dx + dy * dy;
  let t = len2 > 0 ? ((bild.x - ax) * dx + (bild.y - ay) * dy) / len2 : 0;
  t = stClamp(t, 0, 1);
  return Math.hypot(bild.x - (ax + dx * t), bild.y - (ay + dy * t));
}
function hsBusStopZeichne(ctx, s, scale) {
  const cx = hsPx(s.x), cy = hsPy(s.y);
  const sel = HS_S.sel && HS_S.sel.art === "busStop" && HS_S.sel.el === s;
  const hover = HS_S.hover9 === s;
  const r = 11;
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2.5;
    ctx.beginPath(); ctx.arc(cx, cy, r + 5, 0, Math.PI * 2); ctx.stroke();
  }
  // Klassisches grüngelbes H-Schild (quadratisch, schwarzes H).
  ctx.fillStyle = "#cfe04a"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 2;
  ctx.beginPath(); ctx.rect(cx - r, cy - r, r * 2, r * 2); ctx.fill(); ctx.stroke();
  ctx.fillStyle = "#191510"; ctx.textAlign = "center";
  ctx.font = "bold 15px system-ui, sans-serif";
  ctx.fillText("H", cx, cy + 5);
  if (scale > 0.55 || sel || hover) {
    ctx.font = "11px system-ui, sans-serif";
    ctx.strokeStyle = "rgba(16,14,10,0.85)"; ctx.lineWidth = 3;
    ctx.strokeText(s.name || s.id || "", cx, cy - r - 6);
    ctx.fillStyle = "#ece7d9";
    ctx.fillText(s.name || s.id || "", cx, cy - r - 6);
  }
  ctx.textAlign = "left";
}
function hsBulliZeichne(ctx, job, scale) {
  const punkte = hsJobPunkte9(job);
  if (punkte.length < 2) return;
  const sel = HS_S.sel && HS_S.sel.art === "bulliJob" && HS_S.sel.el
    && HS_S.sel.el.id === job.id;
  const hover = HS_S.hover9 === job;
  const breite = (sel || hover) ? 4 : 2.5;
  const pfad = (linie, farbe, strich) => {
    ctx.strokeStyle = farbe; ctx.lineWidth = linie;
    ctx.lineCap = "round"; ctx.lineJoin = "round";
    if (strich) ctx.setLineDash(strich);
    ctx.beginPath();
    punkte.forEach((p, i) => {
      if (i === 0) ctx.moveTo(hsPx(p.x), hsPy(p.y));
      else ctx.lineTo(hsPx(p.x), hsPy(p.y));
    });
    ctx.stroke(); ctx.setLineDash([]);
  };
  // Dunkle Unterlinie, darueber die gestrichelte Goldroute.
  pfad(breite + 2.5, "rgba(22,17,4,0.75)", null);
  pfad(breite, "#e8b93e", [9, 6]);
  punkte.forEach((p, i) => {
    const cx = hsPx(p.x), cy = hsPy(p.y);
    const istStart = i === 0, istZiel = i === punkte.length - 1;
    ctx.fillStyle = istStart ? "#ffffff" : (istZiel ? "#191510" : "#e8b93e");
    ctx.strokeStyle = "#e8b93e"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, istStart || istZiel ? 6 : 5, 0, Math.PI * 2);
    ctx.fill(); ctx.stroke();
  });
  if ((sel || hover) && scale > 0.4) {
    const mitte = punkte[Math.floor(punkte.length / 2)];
    const mx = hsPx(mitte.x), my = hsPy(mitte.y);
    const text = (job.name || job.id || "") + " · " + zahl(hsJobDistanz9(job))
      + " m · " + zahl(job.baseEUR) + " EUR";
    ctx.font = "bold 11px system-ui, sans-serif"; ctx.textAlign = "center";
    ctx.strokeStyle = "rgba(16,14,10,0.88)"; ctx.lineWidth = 3.5;
    ctx.strokeText(text, mx, my - 12);
    ctx.fillStyle = "#ffd76b"; ctx.fillText(text, mx, my - 12);
    ctx.textAlign = "left";
  }
}
function hsTooltipInfo(bild, html, hoverEl) {
  const el = $("hesepeTooltip");
  if (!el || !bild || !hsCanvasEl) return;
  el.innerHTML = html;
  el.hidden = false;
  HS_S.hover9 = hoverEl || null;
  if (hoverEl && HS_S.hover11 !== hoverEl) HS_S.hover11 = null;
  const rect = hsCanvasEl.getBoundingClientRect();
  const cssX = bild.x * rect.width / Math.max(1, hsW());
  const cssY = bild.y * rect.height / Math.max(1, hsH());
  const tw = el.offsetWidth || 240;
  let left = cssX + 14;
  if (left + tw > rect.width - 4) left = Math.max(4, cssX - tw - 14);
  let top = cssY + 14;
  if (top + (el.offsetHeight || 70) > rect.height - 4) {
    top = Math.max(4, cssY - (el.offsetHeight || 70) - 14);
  }
  el.style.left = left + "px";
  el.style.top = top + "px";
}
function hsBusTooltipHtml(s) {
  return "<b>" + esc(s.name || s.id || "Bus-Haltestelle") + "</b> · Bus-Haltestelle (1:1)<br>"
    + "X (" + zahl(Math.round((+s.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+s.y || 0) * 10) / 10) + " m)<br>"
    + "Fahrpreis " + zahl(HS9_FARE) + " EUR · gratis ab Ruf " + zahl(HS9_FREE_RUF)
    + " oder Tag " + zahl(HS9_FREE_DAY) + "<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(s) * 10) / 10) + " m";
}
function hsJobTooltipHtml(job) {
  return "<b>" + esc(job.name || job.id || "Bulli-Auftrag") + "</b> · Bulli-Auftrag<br>"
    + esc(hsJobRoute9(job)) + "<br>"
    + "Distanz " + zahl(hsJobDistanz9(job)) + " m · Basis-Lohn "
    + zahl(job.baseEUR) + " EUR<br>"
    + "Zeitlimit " + zahl(job.timeLimitSec) + " s · Ruf +" + zahl(job.baseRuf);
}
function hs10Hover10(p) { return HS_S.hover10 === p || HS_S.hover9 === p; }
function hsEntdeckungZeichne(ctx, p, scale) {
  const cx = hsPx(p.x), cy = hsPy(p.y);
  const sel = HS_S.sel && HS_S.sel.art === "entdeckung" && HS_S.sel.el === p;
  const hover = hs10Hover10(p);
  const rPx = Math.max(8, (+p.radius || 0) * HS_S.view.scale);
  ctx.fillStyle = sel || hover ? "rgba(255,205,84,0.30)" : "rgba(255,205,84,0.16)";
  ctx.strokeStyle = sel ? "#ffd76b" : "rgba(255,205,84,0.85)";
  ctx.lineWidth = sel || hover ? 2.5 : 1.8;
  ctx.setLineDash([7, 5]);
  ctx.beginPath(); ctx.arc(cx, cy, rPx, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  ctx.setLineDash([]);
  ctx.fillStyle = "#ffd76b"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.5;
  ctx.beginPath(); ctx.arc(cx, cy, 5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  ctx.fillStyle = "#191510"; ctx.textAlign = "center";
  ctx.font = "bold 9px system-ui, sans-serif";
  ctx.fillText("?", cx, cy + 3);
  if (scale > 0.35 || sel || hover) {
    const text = (p.name || p.id || "") + " · +" + zahl(HS10_ENTD_EUR) + " EUR";
    ctx.font = "bold 11px system-ui, sans-serif";
    ctx.strokeStyle = "rgba(16,14,10,0.88)"; ctx.lineWidth = 3.5;
    ctx.strokeText(text, cx, cy - rPx - 7);
    ctx.fillStyle = "#ffd76b";
    ctx.fillText(text, cx, cy - rPx - 7);
  }
  ctx.textAlign = "left";
}
function hs10LinieZeichne(ctx, punkte, geschlossen, farbe, breite, strich) {
  if (!punkte || punkte.length < 2) return;
  ctx.strokeStyle = farbe; ctx.lineWidth = breite;
  ctx.lineCap = "round"; ctx.lineJoin = "round";
  if (strich) ctx.setLineDash(strich);
  ctx.beginPath();
  punkte.forEach((p, i) => {
    if (i === 0) ctx.moveTo(hsPx(p[0]), hsPy(p[1]));
    else ctx.lineTo(hsPx(p[0]), hsPy(p[1]));
  });
  if (geschlossen) ctx.closePath();
  ctx.stroke(); ctx.setLineDash([]);
}
function hs10LinienLaenge(punkte, geschlossen) {
  let gesamt = 0;
  const n = punkte.length;
  const bis = geschlossen ? n : n - 1;
  for (let i = 0; i < bis; i++) {
    const a = punkte[i], b = punkte[(i + 1) % n];
    gesamt += Math.hypot(b[0] - a[0], b[1] - a[1]);
  }
  return gesamt;
}
function hsRuralZeichne(ctx, scale) {
  const ringPunkte = HS10_RING.concat([HS10_RING[0]]);
  const kanalLen = hs10LinienLaenge(HS10_KANAL, false);
  const ringLen = hs10LinienLaenge(HS10_RING, true);
  const selKanal = HS_S.sel && HS_S.sel.art === "ruralRoute"
    && HS_S.sel.el && HS_S.sel.el.id === HS10_KANAL_EL.id;
  const selRing = HS_S.sel && HS_S.sel.art === "ruralRoute"
    && HS_S.sel.el && HS_S.sel.el.id === HS10_RING_EL.id;
  const hovKanal = hs10Hover10(HS10_KANAL_EL);
  const hovRing = hs10Hover10(HS10_RING_EL);
  // Stichkanal-Korridor (Osten) mit Binnenschiff bei 2,4 m/s.
  hs10LinieZeichne(ctx, HS10_KANAL, false, "rgba(9,44,66,0.75)",
    (selKanal || hovKanal) ? 11 : 8, null);
  hs10LinieZeichne(ctx, HS10_KANAL, false, "rgba(92,184,235,0.9)",
    (selKanal || hovKanal) ? 6 : 4, null);
  const fahrSek = Math.max(0, HS_S.stunde) * 3600 * HS10_KANAL_SPEED;
  const kanalT = ((fahrSek % (2 * kanalLen)) + 2 * kanalLen) % (2 * kanalLen);
  const kanalAnteil = kanalLen > 0
    ? (kanalT <= kanalLen ? kanalT / kanalLen : 2 - kanalT / kanalLen) : 0;
  const schiff = hsPunktAufLinie(HS10_KANAL, kanalAnteil);
  if (schiff) {
    const sx = hsPx(schiff[0]), sy = hsPy(schiff[1]);
    ctx.fillStyle = "#dff3ff"; ctx.strokeStyle = "#0b2f47"; ctx.lineWidth = 2;
    ctx.save(); ctx.translate(sx, sy); ctx.rotate(0.12);
    ctx.fillRect(-11, -4, 22, 8); ctx.strokeRect(-11, -4, 22, 8);
    ctx.fillStyle = "#b4622d"; ctx.fillRect(-5, -7, 8, 4);
    ctx.restore();
    if (scale > 0.35 || selKanal || hovKanal) {
      const text = "Binnenschiff · " + zahl(HS10_KANAL_SPEED) + " m/s · "
        + zahl(Math.round(kanalLen)) + " m";
      ctx.font = "bold 11px system-ui, sans-serif"; ctx.textAlign = "center";
      ctx.strokeStyle = "rgba(16,14,10,0.88)"; ctx.lineWidth = 3.5;
      ctx.strokeText(text, sx, sy - 14);
      ctx.fillStyle = "#9fdcff"; ctx.fillText(text, sx, sy - 14);
      ctx.textAlign = "left";
    }
  }
  // Wirtschaftsring (Westen/Norden) mit Traktor bei 4,2 m/s.
  hs10LinieZeichne(ctx, ringPunkte, false, "rgba(24,52,16,0.75)",
    (selRing || hovRing) ? 9 : 6, [10, 6]);
  hs10LinieZeichne(ctx, ringPunkte, false, "rgba(110,220,105,0.9)",
    (selRing || hovRing) ? 4 : 2.5, [10, 6]);
  const ringT = ((Math.max(0, HS_S.stunde) * 3600 * HS10_RING_SPEED) % ringLen
    + ringLen) % ringLen;
  const traktor = hsPunktAufLinie(ringPunkte, ringLen > 0 ? ringT / ringLen : 0);
  if (traktor) {
    const tx = hsPx(traktor[0]), ty = hsPy(traktor[1]);
    ctx.fillStyle = "#2f9e44"; ctx.strokeStyle = "#10160c"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(tx, ty, 7, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
    ctx.fillStyle = "#f4f7e8"; ctx.textAlign = "center";
    ctx.font = "bold 10px system-ui, sans-serif";
    ctx.fillText("T", tx, ty + 3.5);
    if (scale > 0.35 || selRing || hovRing) {
      const text = "Traktor · " + zahl(HS10_RING_SPEED) + " m/s · Ring "
        + zahl(Math.round(ringLen)) + " m";
      ctx.font = "bold 11px system-ui, sans-serif";
      ctx.strokeStyle = "rgba(16,14,10,0.88)"; ctx.lineWidth = 3.5;
      ctx.strokeText(text, tx, ty - 13);
      ctx.fillStyle = "#a9f2a0"; ctx.fillText(text, tx, ty - 13);
    }
    ctx.textAlign = "left";
  }
}
function hsLampeZeichne(ctx, l, scale) {
  const cx = hsPx(l.x), cy = hsPy(l.y);
  const sel = HS_S.sel && HS_S.sel.art === "nachtlampe" && HS_S.sel.el === l;
  const hover = hs10Hover10(l);
  ctx.fillStyle = "rgba(255,206,118,0.32)";
  ctx.beginPath(); ctx.arc(cx, cy, sel || hover ? 9 : 6, 0, Math.PI * 2); ctx.fill();
  ctx.fillStyle = "#ffce76"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
  ctx.beginPath(); ctx.arc(cx, cy, sel || hover ? 4 : 3, 0, Math.PI * 2);
  ctx.fill(); ctx.stroke();
  if (sel || hover) {
    ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, 12, 0, Math.PI * 2); ctx.stroke();
    if (scale > 0.5) {
      const text = "Nachtlaterne · " + (l.bereich || "");
      ctx.font = "11px system-ui, sans-serif"; ctx.textAlign = "center";
      ctx.strokeStyle = "rgba(16,14,10,0.88)"; ctx.lineWidth = 3.5;
      ctx.strokeText(text, cx, cy - 14);
      ctx.fillStyle = "#ffce76"; ctx.fillText(text, cx, cy - 14);
    }
    ctx.textAlign = "left";
  }
}
function hsEntdeckungTooltipHtml(p) {
  return "<b>" + esc(p.name || p.id || "Entdeckungsort") + "</b> · Entdeckungsort<br>"
    + "Entdeckungskreis " + zahl(p.radius) + " m · X "
    + zahl(Math.round((+p.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+p.y || 0) * 10) / 10) + " m<br>"
    + "Belohnung +" + zahl(HS10_ENTD_EUR) + " EUR · alle 8 Orte komplett +"
    + zahl(HS10_ENTD_KOMPLETT_EUR) + " EUR (" + zahl(HS10_ENTD_GESAMT_EUR)
    + " EUR gesamt)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(p) * 10) / 10) + " m";
}
function hsRuralTooltipHtml(el) {
  const istKanal = el && el.id === HS10_KANAL_EL.id;
  return "<b>" + esc(el.name || "Route") + "</b> · "
    + (istKanal ? "Stichkanal-Binnenschiff" : "Niedersachsen-Traktor") + "<br>"
    + "Tempo " + zahl(el.speed) + " m/s · Strecke "
    + zahl(Math.round(el.laengeM)) + " m<br>"
    + (istKanal ? "Osten: Korridor Nord nach Süd, Schiff pendelt"
      : "Westen/Norden: geschlossener Wirtschaftsring um die Halle");
}
function hsLampeTooltipHtml(l) {
  return "<b>Nachtlaterne</b> · " + esc(l.bereich || "Bramsche-Hesepe") + "<br>"
    + "X (" + zahl(Math.round((+l.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+l.y || 0) * 10) / 10) + " m)<br>"
    + "Warmgold 255, 206, 118 · Leuchtkopf 5,6 m · Abend/Nacht";
}
function hs11Hover(el) { return HS_S.hover11 === el; }
function hs11LabelZeichne(ctx, text, cx, cy, farbe) {
  ctx.font = "bold 11px system-ui, sans-serif"; ctx.textAlign = "center";
  ctx.strokeStyle = "rgba(16,14,10,0.88)"; ctx.lineWidth = 3.5;
  ctx.strokeText(text, cx, cy);
  ctx.fillStyle = farbe; ctx.fillText(text, cx, cy);
  ctx.textAlign = "left";
}
function hs11BushaeuschenZeichne(ctx, h, scale) {
  const cx = hsPx(h.x), cy = hsPy(h.y);
  const sel = HS_S.sel && HS_S.sel.art === "bushaeuschen" && HS_S.sel.el === h;
  const hover = hs11Hover(h);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2.5;
    ctx.beginPath(); ctx.arc(cx, cy, 20, 0, Math.PI * 2); ctx.stroke();
  }
  // Glasdach-Haueuschen: helles Dach, Seitenwand und H-Schild.
  ctx.fillStyle = sel || hover ? "rgba(190,235,255,0.95)" : "rgba(158,214,245,0.85)";
  ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.8;
  ctx.beginPath(); ctx.rect(cx - 14, cy - 8, 28, 12); ctx.fill(); ctx.stroke();
  ctx.beginPath(); ctx.moveTo(cx - 17, cy - 8); ctx.lineTo(cx + 17, cy - 8); ctx.stroke();
  ctx.fillStyle = "rgba(120,180,215,0.9)";
  ctx.fillRect(cx - 14, cy - 1, 28, 2);
  ctx.fillStyle = "#cfe04a"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.5;
  ctx.beginPath(); ctx.rect(cx + 9, cy - 18, 11, 11); ctx.fill(); ctx.stroke();
  ctx.fillStyle = "#191510"; ctx.textAlign = "center";
  ctx.font = "bold 9px system-ui, sans-serif";
  ctx.fillText("H", cx + 14.5, cy - 9.5);
  ctx.textAlign = "left";
  if (scale > 0.35 || sel || hover) {
    hs11LabelZeichne(ctx, (h.name || h.id || "") + " · Glasdach-Häuschen",
      cx, cy - 22, "#bfe6ff");
  }
}
function hs11LeitplankenZeichne(ctx, scale) {
  for (const l of HS11_LEITPLANKEN_LISTE) {
    const istPfosten = l.art === "leitpfosten";
    const sel = HS_S.sel && HS_S.sel.art === "leitplanke"
      && HS_S.sel.el && HS_S.sel.el.id === l.id;
    const hover = hs11Hover(l);
    if (istPfosten) {
      hs10LinieZeichne(ctx, l.punkte, false, "rgba(230,235,240,0.35)",
        sel || hover ? 3 : 1.5, [4, 6]);
      for (const p of l.punkte) {
        const px = hsPx(p[0]), py = hsPy(p[1]);
        ctx.fillStyle = "#f2f4f6"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1;
        ctx.fillRect(px - 1.5, py - 6, 3, 9); ctx.strokeRect(px - 1.5, py - 6, 3, 9);
        ctx.fillStyle = "#d64541"; ctx.fillRect(px - 1.5, py - 6, 3, 3);
      }
    } else {
      hs10LinieZeichne(ctx, l.punkte, false, "rgba(24,26,28,0.8)",
        sel || hover ? 6 : 4, null);
      hs10LinieZeichne(ctx, l.punkte, false, "#cfd6dc",
        sel || hover ? 3.5 : 2.5, null);
      for (const p of l.punkte) {
        ctx.fillStyle = "#eef1f4"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1;
        ctx.beginPath(); ctx.arc(hsPx(p[0]), hsPy(p[1]), 2.5, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
    }
    if (sel || hover) {
      const mitte = l.punkte[Math.floor(l.punkte.length / 2)];
      hs11LabelZeichne(ctx, l.name + " · "
        + zahl(Math.round(hs10LinienLaenge(l.punkte, false))) + " m",
        hsPx(mitte[0]), hsPy(mitte[1]) - 12, "#e8eef2");
    }
  }
  for (const tf of HS11_TAFELN) {
    const cx = hsPx(tf.x), cy = hsPy(tf.y);
    const sel = HS_S.sel && HS_S.sel.art === "kurventafel" && HS_S.sel.el === tf;
    const hover = hs11Hover(tf);
    if (sel || hover) {
      ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(cx, cy, 13, 0, Math.PI * 2); ctx.stroke();
    }
    // Kurvenwarntafel: weisses Dreieck mit rotem Rand.
    ctx.fillStyle = "#f4f6f8"; ctx.strokeStyle = "#c0392b"; ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.moveTo(cx, cy - 9); ctx.lineTo(cx + 9, cy + 7); ctx.lineTo(cx - 9, cy + 7);
    ctx.closePath(); ctx.fill(); ctx.stroke();
    ctx.fillStyle = "#191510"; ctx.textAlign = "center";
    ctx.font = "bold 9px system-ui, sans-serif";
    ctx.fillText("!", cx, cy + 5);
    ctx.textAlign = "left";
    if (sel || hover) {
      hs11LabelZeichne(ctx, tf.name || tf.id || "", cx, cy - 14, "#ffb3ab");
    }
  }
}
function hs11BahnZeichne(ctx, scale, daten) {
  const pos = hs11BahnPos(daten);
  const bahnEl = Object.assign({}, HS11_BAHN_FALLBACK, pos);
  const selBahn = HS_S.sel && HS_S.sel.art === "bahnuebergang";
  const hovBahn = HS_S.hover11 && HS_S.hover11.id === bahnEl.id;
  const bx = hsPx(pos.x), by = hsPy(pos.y);
  if (selBahn || hovBahn) {
    ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 2.5;
    ctx.beginPath(); ctx.arc(bx, by, 17, 0, Math.PI * 2); ctx.stroke();
  }
  ctx.fillStyle = "#e07b39"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.8;
  ctx.beginPath(); ctx.arc(bx, by, 11, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  ctx.strokeStyle = "#191510"; ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.moveTo(bx - 6, by - 6); ctx.lineTo(bx + 6, by + 6);
  ctx.moveTo(bx + 6, by - 6); ctx.lineTo(bx - 6, by + 6);
  ctx.stroke();
  if (scale > 0.35 || selBahn || hovBahn) {
    hs11LabelZeichne(ctx, "RB18-Bahnübergang Bahnhofstraße", bx, by - 16, "#ffb37a");
  }
  const uhrEl = HS11_UHR;
  const selUhr = HS_S.sel && HS_S.sel.art === "kirchturmuhr" && HS_S.sel.el === uhrEl;
  const hovUhr = hs11Hover(uhrEl);
  const ux = hsPx(uhrEl.x), uy = hsPy(uhrEl.y);
  if (selUhr || hovUhr) {
    ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 2.5;
    ctx.beginPath(); ctx.arc(ux, uy, 18, 0, Math.PI * 2); ctx.stroke();
  }
  // Kirchturm mit Uhr: Turmkoerper und Zifferblatt nach Karten-Uhrzeit.
  ctx.fillStyle = "#8a7a5c"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.8;
  ctx.beginPath(); ctx.rect(ux - 7, uy - 4, 14, 20); ctx.fill(); ctx.stroke();
  ctx.fillStyle = "#f2ead2";
  ctx.beginPath(); ctx.arc(ux, uy - 10, 8, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  const stundenWinkel = ((+HS_S.stunde || 0) % 12) / 12 * Math.PI * 2;
  const minutenWinkel = ((+HS_S.stunde || 0) * 60 % 60) / 60 * Math.PI * 2;
  ctx.strokeStyle = "#191510"; ctx.lineWidth = 2; ctx.lineCap = "round";
  ctx.beginPath(); ctx.moveTo(ux, uy - 10);
  ctx.lineTo(ux + Math.sin(stundenWinkel) * 4.5, uy - 10 - Math.cos(stundenWinkel) * 4.5);
  ctx.stroke();
  ctx.lineWidth = 1.4;
  ctx.beginPath(); ctx.moveTo(ux, uy - 10);
  ctx.lineTo(ux + Math.sin(minutenWinkel) * 6.5, uy - 10 - Math.cos(minutenWinkel) * 6.5);
  ctx.stroke();
  if (scale > 0.35 || selUhr || hovUhr) {
    hs11LabelZeichne(ctx, "St. Martin Kirchturm-Uhr · "
      + hsUhrzeitText(HS_S.stunde * 60) + " Uhr", ux, uy - 24, "#ffe1a8");
  }
}
function hs11BushaeuschenTooltipHtml(h) {
  return "<b>" + esc(h.name || h.id || "Bus-Häuschen") + "</b> · Bus-Häuschen (Glasdach)<br>"
    + "Glasdach-Standort mit grüngelbem H-Schild an der 1:1-Haltestelle<br>"
    + "X (" + zahl(Math.round((+h.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+h.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(h) * 10) / 10) + " m";
}
function hs11LeitplankeTooltipHtml(el) {
  const istPfosten = el && el.art === "leitpfosten";
  const laenge = el && Array.isArray(el.punkte)
    ? Math.round(hs10LinienLaenge(el.punkte, false)) : 0;
  return "<b>" + esc((el && el.name) || "Leitplanke") + "</b> · "
    + (istPfosten ? "Leitpfosten-Reihe" : "Leitplanke") + "<br>"
    + (istPfosten ? "Im Rehhagen: weiße Pfosten mit rotem Kopf entlang der Straße"
      : "B68-Brücke B68/B218: silberne Leitplanken-Linie mit Pfosten") + "<br>"
    + "Länge " + zahl(laenge) + " m · X "
    + zahl(Math.round((+((el && el.x) || 0)) * 10) / 10) + " m, Y "
    + zahl(Math.round((+((el && el.y) || 0)) * 10) / 10) + " m";
}
function hs11TafelTooltipHtml(tf) {
  return "<b>" + esc(tf.name || tf.id || "Kurven-Tafel") + "</b> · Kurvenwarntafel (B68)<br>"
    + "X (" + zahl(Math.round((+tf.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+tf.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(tf) * 10) / 10) + " m";
}
function hs11BahnTooltipHtml(el) {
  const istUhr = el && el.id === HS11_UHR.id;
  if (istUhr) {
    return "<b>" + esc(el.name || "Kirchturm-Uhr") + "</b> · St.-Martin-Kirchturm<br>"
      + "Turmuhr zeigt die Karten-Uhrzeit: " + hsUhrzeitText(HS_S.stunde * 60) + " Uhr<br>"
      + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
      + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
      + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
  }
  return "<b>" + esc((el && el.name) || "Bahnübergang") + "</b> · RB18-Bahnübergang<br>"
    + "Übergang Bahnhofstraße an der Bahnlinie RB18 (Bramsche-Hesepe)<br>"
    + "X (" + zahl(Math.round((+((el && el.x) || 0)) * 10) / 10) + " m, Y "
    + zahl(Math.round((+((el && el.y) || 0)) * 10) / 10) + " m)";
}
function hs12Ring(ctx, el, cx, cy, radius) {
  const sel = HS_S.sel && HS_S.sel.el === el && hs12ArtOk(HS_S.sel.art);
  const hover = hs12Hover(el);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, radius, 0, Math.PI * 2); ctx.stroke();
  }
  return sel || hover;
}
function hs12Beschriftung(ctx, el, cx, cy, farbe, scale) {
  if (scale > 0.35 || hs12Hover(el)
    || (HS_S.sel && HS_S.sel.el === el)) {
    hs11LabelZeichne(ctx, el.name || el.id || "", cx, cy, farbe);
  }
}
function hs12DorflebenZeichne(ctx, scale) {
  for (const el of HS12_DORFLEBEN_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const aktiv = hs12Ring(ctx, el, cx, cy, 18);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "scheune") {
      // Klinker-Scheune: roter Koerper, dunkles Dach, Holztor.
      ctx.fillStyle = aktiv ? "#c65a4a" : "#a84a3c";
      ctx.beginPath(); ctx.rect(cx - 15, cy - 6, 30, 15); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#3b332a"; ctx.lineWidth = 2.4;
      ctx.beginPath();
      ctx.moveTo(cx - 17, cy - 6); ctx.lineTo(cx, cy - 15); ctx.lineTo(cx + 17, cy - 6);
      ctx.stroke();
      ctx.fillStyle = "#5e4326"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.rect(cx - 5, cy - 1, 10, 10); ctx.fill(); ctx.stroke();
      hs12Beschriftung(ctx, el, cx, cy - 20, "#ffb3a0", scale);
    } else if (el.typ === "silo") {
      // Getreidesilo: silberner Turm mit Kegeldach-Krone.
      ctx.fillStyle = aktiv ? "#e8eef4" : "#c0c6ce";
      ctx.beginPath(); ctx.rect(cx - 6, cy - 13, 12, 30); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#7d858d";
      ctx.beginPath();
      ctx.moveTo(cx - 8, cy - 13); ctx.lineTo(cx, cy - 21); ctx.lineTo(cx + 8, cy - 13);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "rgba(25,21,16,0.55)"; ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(cx, cy - 8); ctx.lineTo(cx, cy + 15); ctx.stroke();
      hs12Beschriftung(ctx, el, cx, cy - 25, "#dfe6ee", scale);
    } else if (el.typ === "strohballen") {
      // Strohballen-Cluster: warmgoldene Rundballen auf dem Feld.
      ctx.fillStyle = aktiv ? "#f0cd6a" : "#d9b24a";
      ctx.lineWidth = 1.4;
      for (const o of [[-10, -3], [1, 4], [11, -4], [3, -9]]) {
        ctx.beginPath(); ctx.arc(cx + o[0], cy + o[1], 4.5, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs12Beschriftung(ctx, el, cx, cy - 18, "#ffe08a", scale);
    } else if (el.typ === "anleger") {
      // Stichkanal-Anleger: Holzsteg zum Westufer, Poller, Rettungsring.
      ctx.strokeStyle = "#8a6a42"; ctx.lineWidth = 5; ctx.lineCap = "round";
      ctx.beginPath(); ctx.moveTo(cx - 15, cy + 5); ctx.lineTo(cx + 15, cy - 3); ctx.stroke();
      ctx.fillStyle = "#2b2e33"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      for (const o of [[-8, 9], [2, 6], [12, 3]]) {
        ctx.beginPath(); ctx.arc(cx + o[0], cy + o[1], 2.6, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      ctx.strokeStyle = "#d64541"; ctx.lineWidth = 3;
      ctx.beginPath(); ctx.arc(cx - 15, cy - 6, 5, 0, Math.PI * 2); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.beginPath(); ctx.moveTo(cx - 15, cy - 13); ctx.lineTo(cx - 15, cy + 4); ctx.stroke();
      hs12Beschriftung(ctx, el, cx, cy - 18, "#9fd8ff", scale);
    } else if (el.typ === "signal") {
      // Bahnhof-Signal: Mast mit Schirm und Rot/Grün-Lampen.
      ctx.strokeStyle = "#9aa2ab"; ctx.lineWidth = 3; ctx.lineCap = "round";
      ctx.beginPath(); ctx.moveTo(cx, cy + 11); ctx.lineTo(cx, cy - 13); ctx.stroke();
      ctx.fillStyle = "#22252a"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.rect(cx - 5, cy - 16, 10, 13); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ff5a4e";
      ctx.beginPath(); ctx.arc(cx, cy - 12, 2.2, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = "#5dff8c";
      ctx.beginPath(); ctx.arc(cx, cy - 6.5, 2.2, 0, Math.PI * 2); ctx.fill();
      hs12Beschriftung(ctx, el, cx, cy - 21, "#b8ffc8", scale);
    } else if (el.typ === "biergarten") {
      // Dorf-Biergarten: Garnituren, Sonnenschirme, Lichterkette.
      ctx.fillStyle = "#a67c52"; ctx.lineWidth = 1.4;
      for (const o of [[-13, 0], [0, 5], [13, -1]]) {
        ctx.beginPath(); ctx.rect(cx + o[0] - 6, cy + o[1] - 2.5, 12, 5);
        ctx.fill(); ctx.stroke();
      }
      ctx.fillStyle = "#d64541";
      ctx.beginPath(); ctx.arc(cx - 13, cy - 7, 6, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#3f7fbf";
      ctx.beginPath(); ctx.arc(cx + 13, cy - 8, 6, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffd76b"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1;
      for (let i = 0; i <= 6; i++) {
        const lx = cx - 18 + i * 6;
        const ly = cy - 13 - Math.round(Math.sin(i / 6 * Math.PI) * 4);
        ctx.beginPath(); ctx.arc(lx, ly, 1.8, 0, Math.PI * 2); ctx.fill();
      }
      hs12Beschriftung(ctx, el, cx, cy - 22, "#ffd76b", scale);
    }
  }
}
function hs12SportparkZeichne(ctx, scale) {
  for (const el of HS12_SPORTPARK_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const aktiv = hs12Ring(ctx, el, cx, cy, el.typ === "bolzplatz" ? 30 : 17);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "bolzplatz") {
      // Bolzplatz: Rasenfeld mit Markierungen, Toren und Flutlichtmasten.
      ctx.fillStyle = aktiv ? "rgba(90,175,100,0.7)" : "rgba(70,150,80,0.55)";
      ctx.beginPath(); ctx.rect(cx - 27, cy - 16, 54, 32); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "rgba(245,245,240,0.9)"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx, cy - 16); ctx.lineTo(cx, cy + 16); ctx.stroke();
      ctx.beginPath(); ctx.arc(cx, cy, 7, 0, Math.PI * 2); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.rect(cx - 30, cy - 5, 3, 10); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx + 27, cy - 5, 3, 10); ctx.stroke();
      for (const o of [[-24, -13], [24, -13], [-24, 13], [24, 13]]) {
        ctx.strokeStyle = "#3a3f45"; ctx.lineWidth = 2;
        ctx.beginPath(); ctx.moveTo(cx + o[0], cy + o[1]);
        ctx.lineTo(cx + o[0], cy + o[1] - 9); ctx.stroke();
        ctx.fillStyle = "#ffd76b";
        ctx.beginPath(); ctx.arc(cx + o[0], cy + o[1] - 10, 2.4, 0, Math.PI * 2); ctx.fill();
      }
      hs12Beschriftung(ctx, el, cx, cy - 26, "#b8ffc8", scale);
    } else if (el.typ === "feuerwehr") {
      // Feuerwehr Hesepe: rotes Gerätehaus mit Toren und Schlauchturm.
      ctx.fillStyle = aktiv ? "#d64541" : "#b03a34";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 7, 26, 15); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#f2ead2";
      ctx.beginPath(); ctx.rect(cx + 11, cy - 13, 8, 21); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#5e4326";
      for (const o of [-12, -3, 6]) {
        ctx.beginPath(); ctx.rect(cx + o, cy + 1, 7, 7); ctx.fill(); ctx.stroke();
      }
      hs12Beschriftung(ctx, el, cx, cy - 17, "#ffb3ab", scale);
    } else if (el.typ === "spielplatz") {
      // Spielplatz: Sandflaeche mit Geräten in Signalfarben.
      ctx.fillStyle = "#e3c98a";
      ctx.beginPath(); ctx.arc(cx, cy, 12, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#d64541";
      ctx.beginPath(); ctx.rect(cx - 10, cy - 4, 9, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#3f7fbf";
      ctx.beginPath(); ctx.arc(cx + 6, cy - 3, 4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx - 3, cy + 8); ctx.lineTo(cx + 9, cy + 8); ctx.stroke();
      hs12Beschriftung(ctx, el, cx, cy - 17, "#ffe08a", scale);
    } else if (el.typ === "pavillon") {
      // Pavillon: sechseckiges dunkles Dach ueber Pfosten.
      ctx.fillStyle = aktiv ? "#71879c" : "#5d6d7e";
      ctx.beginPath();
      for (let i = 0; i < 6; i++) {
        const a = i / 6 * Math.PI * 2;
        const px2 = cx + Math.cos(a) * 13;
        const py2 = cy - 4 + Math.sin(a) * 8;
        if (i === 0) ctx.moveTo(px2, py2); else ctx.lineTo(px2, py2);
      }
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a6a42";
      for (const o of [[-9, 4], [9, 4], [0, 8]]) {
        ctx.beginPath(); ctx.arc(cx + o[0], cy + o[1], 2, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs12Beschriftung(ctx, el, cx, cy - 17, "#d7e6ff", scale);
    } else if (el.typ === "litfasssaeule") {
      // Litfasssaeule: runde Plakatsaeule mit farbigen Baendern.
      ctx.fillStyle = "#e8e2d2";
      ctx.beginPath(); ctx.rect(cx - 5, cy - 11, 10, 22); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#d64541"; ctx.fillRect(cx - 5, cy - 8, 10, 4);
      ctx.fillStyle = "#3f7fbf"; ctx.fillRect(cx - 5, cy - 3, 10, 4);
      ctx.fillStyle = "#e7c94a"; ctx.fillRect(cx - 5, cy + 2, 10, 4);
      ctx.fillStyle = "#22252a";
      ctx.beginPath(); ctx.rect(cx - 6, cy - 14, 12, 3); ctx.fill(); ctx.stroke();
      hs12Beschriftung(ctx, el, cx, cy - 18, "#f2e7c9", scale);
    }
  }
}
function hs12TooltipHtml(el) {
  const artName = {scheune: "Klinker-Scheune", silo: "Getreidesilo",
    strohballen: "Strohballen-Feld", anleger: "Stichkanal-Anleger",
    signal: "Bahnhof-Signal", biergarten: "Dorf-Biergarten",
    bolzplatz: "Bolzplatz", feuerwehr: "Feuerwehr Hesepe",
    spielplatz: "Spielplatz", pavillon: "Park-Pavillon",
    litfasssaeule: "Litfaßsäule"}[el.typ] || "Studio-v12-Ort";
  return "<b>" + esc(el.name || el.id || artName) + "</b> · " + esc(artName)
    + " (Studio v12)<br>"
    + esc(el.beschreibung || "") + "<br>"
    + "Box-Budget: " + zahl(el.boxen || 0) + " Boxen<br>"
    + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
}
function hs13Ring(ctx, el, cx, cy, radius) {
  const sel = HS_S.sel && HS_S.sel.el === el && hs13ArtOk(HS_S.sel.art);
  const hover = hs13Hover(el);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, radius, 0, Math.PI * 2); ctx.stroke();
  }
  return sel || hover;
}
function hs13Beschriftung(ctx, el, cx, cy, farbe, scale) {
  if (scale > 0.35 || hs13Hover(el)
    || (HS_S.sel && HS_S.sel.el === el)) {
    hs11LabelZeichne(ctx, el.name || el.id || "", cx, cy, farbe);
  }
}
function hs13Spinne(ctx, cx, cy) {
  ctx.strokeStyle = "#e8e2d2"; ctx.lineWidth = 2; ctx.lineCap = "round";
  for (const winkel of [0.5, 2.1, 3.7, 5.3]) {
    ctx.beginPath();
    ctx.moveTo(cx, cy - 14);
    ctx.lineTo(cx + Math.cos(winkel) * 15, cy - 14 + Math.sin(winkel) * 15);
    ctx.stroke();
  }
}
function hs13UmlandZeichne(ctx, scale) {
  for (const el of HS13_UMLAND_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const aktiv = hs13Ring(ctx, el, cx, cy,
      el.typ === "windmuehle" || el.typ === "gewerbehub" ? 26 : 18);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "windmuehle") {
      // Historische Windmuehle: Turm mit Kappe und vier Fluegeln.
      ctx.fillStyle = aktiv ? "#d8c49a" : "#bfae8c";
      ctx.beginPath();
      ctx.moveTo(cx - 9, cy + 14); ctx.lineTo(cx - 5, cy - 12);
      ctx.lineTo(cx + 5, cy - 12); ctx.lineTo(cx + 9, cy + 14);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#7a4a35";
      ctx.beginPath();
      ctx.moveTo(cx - 7, cy - 12); ctx.lineTo(cx, cy - 19); ctx.lineTo(cx + 7, cy - 12);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      hs13Spinne(ctx, cx, cy);
      ctx.fillStyle = "#5e4326";
      ctx.beginPath(); ctx.rect(cx - 3, cy + 5, 6, 9); ctx.fill(); ctx.stroke();
      hs13Beschriftung(ctx, el, cx, cy - 24, "#ffe0b3", scale);
    } else if (el.typ === "saegewerk") {
      // Saegewerk: Halle mit Rundholz-Lager davor.
      ctx.fillStyle = aktiv ? "#a67c52" : "#8a6a42";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 4, 32, 15); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#4a3520"; ctx.lineWidth = 2.2;
      ctx.beginPath();
      ctx.moveTo(cx - 18, cy - 4); ctx.lineTo(cx, cy - 13); ctx.lineTo(cx + 18, cy - 4);
      ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.3;
      for (const o of [[-11, 15], [-3, 15], [5, 15], [12, 15]]) {
        ctx.fillStyle = "#c9a876";
        ctx.beginPath(); ctx.arc(cx + o[0], cy + o[1], 3.4, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs13Beschriftung(ctx, el, cx, cy - 18, "#ffe0b3", scale);
    } else if (el.typ === "kleingarten") {
      // Kleingarten-Parzelle: Beete, Laube und Zaunreihe.
      ctx.fillStyle = aktiv ? "rgba(90,175,100,0.7)" : "rgba(70,150,80,0.55)";
      ctx.beginPath(); ctx.rect(cx - 15, cy - 9, 30, 19); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "rgba(240,240,230,0.85)"; ctx.lineWidth = 1.2;
      for (const o of [-9, -3, 3, 9]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy - 7); ctx.lineTo(cx + o, cy + 7); ctx.stroke();
      }
      ctx.fillStyle = "#d64541"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.rect(cx - 5, cy - 4, 10, 7); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#8a6a42"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 16, cy + 12); ctx.lineTo(cx + 16, cy + 12); ctx.stroke();
      hs13Beschriftung(ctx, el, cx, cy - 15, "#b8ffc8", scale);
    } else if (el.typ === "obstwiese") {
      // Obstwiese: alte Obstbaeume mit roten Punkten.
      ctx.fillStyle = aktiv ? "#7fbf6a" : "#639a52";
      ctx.beginPath(); ctx.arc(cx, cy, 15, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      for (const o of [[-7, -4], [6, -6], [0, 5], [9, 4]]) {
        ctx.fillStyle = "#4a7a3a";
        ctx.beginPath(); ctx.arc(cx + o[0], cy + o[1], 5, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
        ctx.fillStyle = "#d64541";
        ctx.beginPath(); ctx.arc(cx + o[0] + 2, cy + o[1] - 2, 1.6, 0, Math.PI * 2); ctx.fill();
      }
      hs13Beschriftung(ctx, el, cx, cy - 20, "#d8ffb8", scale);
    } else if (el.typ === "gewerbehub") {
      // Gewerbe-Hub: Lagerhalle mit Buerro-Anbau und Laderampe.
      ctx.fillStyle = aktiv ? "#9aa7b4" : "#7d8a96";
      ctx.beginPath(); ctx.rect(cx - 24, cy - 8, 38, 20); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#b8c4ce";
      ctx.beginPath(); ctx.rect(cx + 15, cy - 3, 16, 15); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#3f7fbf";
      ctx.beginPath(); ctx.rect(cx + 19, cy + 1, 8, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#5e4326";
      ctx.beginPath(); ctx.rect(cx - 26, cy + 12, 30, 5); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#4a3520"; ctx.lineWidth = 1.6;
      ctx.beginPath(); ctx.rect(cx - 16, cy - 2, 11, 14); ctx.stroke();
      hs13Beschriftung(ctx, el, cx, cy - 16, "#d7e6ff", scale);
    } else if (el.typ === "laermschutz") {
      // B68-Laermschutzwand: lange Betonwand mit Pfosten-Kappe.
      ctx.strokeStyle = "#8a8578"; ctx.lineWidth = 7; ctx.lineCap = "round";
      ctx.beginPath(); ctx.moveTo(cx - 24, cy); ctx.lineTo(cx + 24, cy); ctx.stroke();
      ctx.strokeStyle = "#5d594f"; ctx.lineWidth = 2.4;
      ctx.beginPath(); ctx.moveTo(cx - 24, cy - 4); ctx.lineTo(cx + 24, cy - 4); ctx.stroke();
      ctx.fillStyle = "#3a3f45";
      for (const o of [-20, -10, 0, 10, 20]) {
        ctx.beginPath(); ctx.rect(cx + o - 1.2, cy - 6, 2.4, 12); ctx.fill();
      }
      hs13Beschriftung(ctx, el, cx, cy - 13, "#e8e2d2", scale);
    } else if (el.typ === "kapelle") {
      // Kirchhof-Kapelle: Schiff mit Satteldach und Glockenturm.
      ctx.fillStyle = aktiv ? "#e6dcc4" : "#cfc3a6";
      ctx.beginPath(); ctx.rect(cx - 12, cy - 2, 24, 13); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#4a3a28"; ctx.lineWidth = 2.2;
      ctx.beginPath();
      ctx.moveTo(cx - 14, cy - 2); ctx.lineTo(cx, cy - 11); ctx.lineTo(cx + 14, cy - 2);
      ctx.stroke();
      ctx.fillStyle = "#8a6a42";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 16, 8, 27); ctx.fill(); ctx.stroke();
      ctx.beginPath();
      ctx.moveTo(cx - 17, cy - 16); ctx.lineTo(cx - 12, cy - 22); ctx.lineTo(cx - 7, cy - 16);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffd76b";
      ctx.beginPath(); ctx.arc(cx - 12, cy - 9, 2.2, 0, Math.PI * 2); ctx.fill();
      hs13Beschriftung(ctx, el, cx, cy - 27, "#ffe9b8", scale);
    }
  }
}
function hs13TooltipHtml(el) {
  const artName = {windmuehle: "Historische Windmühle",
    saegewerk: "Sägewerk", kleingarten: "Kleingarten",
    obstwiese: "Obstwiese", gewerbehub: "Gewerbe-Hub",
    laermschutz: "B68-Lärmschutzwand", kapelle: "Kirchhof-Kapelle"}
    [el.typ] || "Studio-v13-Ort";
  return "<b>" + esc(el.name || el.id || artName) + "</b> · " + esc(artName)
    + " (Studio v13)<br>"
    + esc(el.beschreibung || "") + "<br>"
    + "Box-Budget: " + zahl(el.boxen || 0) + " Boxen<br>"
    + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
}
function hs14Ring(ctx, el, cx, cy, radius) {
  const sel = HS_S.sel && HS_S.sel.el === el && hs14ArtOk(HS_S.sel.art);
  const hover = hs14Hover(el);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, radius, 0, Math.PI * 2); ctx.stroke();
  }
  return sel || hover;
}
function hs14Beschriftung(ctx, el, cx, cy, farbe, scale) {
  if (scale > 0.35 || hs14Hover(el)
    || (HS_S.sel && HS_S.sel.el === el)) {
    hs11LabelZeichne(ctx, el.name || el.id || "", cx, cy, farbe);
  }
}
function hs14SchleuseZeichne(ctx, scale) {
  for (const el of HS14_SCHLEUSE_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const gross = el.typ === "torhaus" || el.typ === "schleuse"
      || el.typ === "oberlichter" || el.typ === "hallenarchitektur";
    const aktiv = hs14Ring(ctx, el, cx, cy, gross ? 24 : 16);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "torhaus") {
      // LAB-Torhaus (P29): Pförtnerhaus, Leuchtpylon und Unterstand.
      ctx.fillStyle = aktiv ? "#ffe9a8" : "#e8d28a";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 4, 18, 13); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#7a5a20"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 18, cy - 4);
      ctx.lineTo(cx - 7, cy - 12); ctx.lineTo(cx + 4, cy - 4); ctx.stroke();
      ctx.fillStyle = aktiv ? "#ffd76b" : "#d9a441";
      ctx.beginPath(); ctx.rect(cx + 7, cy - 22, 6, 31); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#4a3520"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx + 1, cy + 9); ctx.lineTo(cx + 20, cy + 9);
      ctx.stroke();
      hs14Beschriftung(ctx, el, cx, cy - 27, "#ffe9b8", scale);
    } else if (el.typ === "schleuse") {
      // Stichkanal-Schleuse (P30): Kammer, Tore und Steuerhaus.
      ctx.fillStyle = "#3f7fbf";
      ctx.beginPath(); ctx.rect(cx - 22, cy - 5, 44, 10); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#8a8578"; ctx.lineWidth = 3;
      ctx.beginPath(); ctx.moveTo(cx - 22, cy - 8); ctx.lineTo(cx + 22, cy - 8);
      ctx.moveTo(cx - 22, cy + 8); ctx.lineTo(cx + 22, cy + 8); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = "#e6dcc4";
      ctx.beginPath(); ctx.rect(cx + 14, cy - 20, 15, 13); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffd76b";
      ctx.beginPath(); ctx.arc(cx - 16, cy - 12, 2.4, 0, Math.PI * 2);
      ctx.arc(cx + 16, cy - 12, 2.4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      hs14Beschriftung(ctx, el, cx, cy - 25, "#bfe0ff", scale);
    } else if (el.typ === "wertstoffhof") {
      // Wertstoffhof (P30): Stahlhalle mit Rampe und Containern.
      ctx.fillStyle = aktiv ? "#aebdd0" : "#8fa0b5";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 9, 30, 17); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#3f4a5a"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 18, cy - 9);
      ctx.lineTo(cx - 1, cy - 18); ctx.lineTo(cx + 16, cy - 9); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      const farben = ["#d64541", "#3f7fbf", "#5a9a4a"];
      for (let i = 0; i < farben.length; i++) {
        ctx.fillStyle = farben[i];
        ctx.beginPath(); ctx.rect(cx + 15, cy - 6 + i * 6, 9, 5);
        ctx.fill(); ctx.stroke();
      }
      hs14Beschriftung(ctx, el, cx, cy - 22, "#d7e6ff", scale);
    } else if (el.typ === "oberlichter") {
      // Obergeschoss-Fassaden (P31): Haus mit Oberlicht-Band.
      ctx.fillStyle = aktiv ? "#e8ddc2" : "#cdbd99";
      ctx.beginPath(); ctx.rect(cx - 13, cy - 16, 26, 30); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffe9a8";
      ctx.beginPath(); ctx.rect(cx - 13, cy - 16, 26, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#7a6a4a";
      for (const o of [[-8, -4], [0, -4], [8, -4], [-8, 4], [8, 4]]) {
        ctx.beginPath(); ctx.rect(cx + o[0] - 2, cy + o[1] - 2, 4, 4);
        ctx.fill(); ctx.stroke();
      }
      hs14Beschriftung(ctx, el, cx, cy - 22, "#ffe9b8", scale);
    } else if (el.typ === "hallenarchitektur") {
      // LAB-Hallenarchitektur (P32): Halle, Lichtband und Empore.
      ctx.fillStyle = aktiv ? "#cfe0ee" : "#aebfcf";
      ctx.beginPath(); ctx.rect(cx - 20, cy - 10, 40, 21); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#3f4a5a"; ctx.lineWidth = 2.2;
      ctx.beginPath(); ctx.moveTo(cx - 22, cy - 13);
      ctx.lineTo(cx, cy - 21); ctx.lineTo(cx + 22, cy - 13); ctx.stroke();
      ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 2.4;
      ctx.beginPath(); ctx.moveTo(cx - 20, cy + 2); ctx.lineTo(cx + 20, cy + 2);
      ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      for (const o of [-12, -4, 4, 12]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy + 2); ctx.lineTo(cx + o, cy + 11);
        ctx.stroke();
      }
      hs14Beschriftung(ctx, el, cx, cy - 26, "#d7e6ff", scale);
    } else if (el.typ === "baeckerei") {
      // Dorf-Bäckerei (P33): Haus mit Markise und Auslage.
      ctx.fillStyle = aktiv ? "#f2ddba" : "#ddc496";
      ctx.beginPath(); ctx.rect(cx - 12, cy - 3, 24, 14); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#8a5a35"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 13, cy - 3);
      ctx.lineTo(cx, cy - 11); ctx.lineTo(cx + 13, cy - 3); ctx.stroke();
      ctx.fillStyle = "#c0392b";
      ctx.beginPath(); ctx.rect(cx - 10, cy + 3, 20, 4); ctx.fill(); ctx.stroke();
      hs14Beschriftung(ctx, el, cx, cy - 16, "#ffe0b3", scale);
    } else if (el.typ === "holzbruecke") {
      // Holzbrücke (P33): Planken über Wasser mit Geländer.
      ctx.fillStyle = "#3f7fbf";
      ctx.beginPath(); ctx.rect(cx - 4, cy - 22, 8, 44); ctx.fill();
      ctx.fillStyle = aktiv ? "#a67c52" : "#8a6a42";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 14, 32, 28); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 1.4;
      for (const o of [-9, -3, 3, 9]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy - 14); ctx.lineTo(cx + o, cy + 14);
        ctx.stroke();
      }
      ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 16, cy - 14); ctx.lineTo(cx + 16, cy - 14);
      ctx.moveTo(cx - 16, cy + 14); ctx.lineTo(cx + 16, cy + 14); ctx.stroke();
      hs14Beschriftung(ctx, el, cx - 20, cy - 18, "#e8cfa0", scale);
    } else if (el.typ === "hofladen") {
      // Hofladen (P33): Stand mit Dach und Warenkisten.
      ctx.fillStyle = aktiv ? "#c9e2b8" : "#a9c492";
      ctx.beginPath(); ctx.rect(cx - 13, cy + 1, 26, 10); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#d64541";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 6, 32, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a6a42";
      for (const o of [[-10, 12], [-2, 13], [6, 12]]) {
        ctx.beginPath(); ctx.rect(cx + o[0], cy + o[1], 7, 5); ctx.fill(); ctx.stroke();
      }
      hs14Beschriftung(ctx, el, cx, cy - 12, "#d8ffb8", scale);
    } else if (el.typ === "kirchenvorplatz") {
      // Kirchenvorplatz (P33): Platz mit Kreuz und Laternen.
      ctx.fillStyle = aktiv ? "#e2d8c2" : "#c9bda0";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 11, 32, 22); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 2.2;
      ctx.beginPath(); ctx.moveTo(cx, cy - 8); ctx.lineTo(cx, cy + 7);
      ctx.moveTo(cx - 5, cy - 3); ctx.lineTo(cx + 5, cy - 3); ctx.stroke();
      ctx.fillStyle = "#ffe9a8";
      for (const o of [[-12, -8], [12, -8], [-12, 8], [12, 8]]) {
        ctx.beginPath(); ctx.arc(cx + o[0], cy + o[1], 2.2, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs14Beschriftung(ctx, el, cx, cy - 16, "#ffe9b8", scale);
    }
  }
}
function hs14TooltipHtml(el) {
  const artName = {torhaus: "LAB-Torhaus & Eingangs-Pylon",
    schleuse: "Stichkanal-Schleuse", wertstoffhof: "Wertstoffhof",
    oberlichter: "Oberlichter & Fassaden",
    hallenarchitektur: "LAB-Hallenarchitektur & Empore",
    baeckerei: "Dorf-Bäckerei", holzbruecke: "Holzbrücke",
    hofladen: "Hofladen", kirchenvorplatz: "Kirchenvorplatz"}
    [el.typ] || "Studio-v14-Ort";
  return "<b>" + esc(el.name || el.id || artName) + "</b> · " + esc(artName)
    + " (Studio v14)<br>"
    + esc(el.beschreibung || "") + "<br>"
    + "Box-Budget: " + zahl(el.boxen || 0) + " Boxen<br>"
    + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
}
function hs15Ring(ctx, el, cx, cy, radius) {
  const sel = HS_S.sel && HS_S.sel.el === el && hs15ArtOk(HS_S.sel.art);
  const hover = hs15Hover(el);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, radius, 0, Math.PI * 2); ctx.stroke();
  }
  return sel || hover;
}
function hs15Beschriftung(ctx, el, cx, cy, farbe, scale) {
  if (scale > 0.35 || hs15Hover(el)
    || (HS_S.sel && HS_S.sel.el === el)) {
    hs11LabelZeichne(ctx, el.name || el.id || "", cx, cy, farbe);
  }
}
function hs15WahrzeichenZeichne(ctx, scale) {
  for (const el of HS15_WAHRZEICHEN_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const gross = el.typ === "bahnhof" || el.typ === "schilderbruecke"
      || el.typ === "wahrzeichen";
    const aktiv = hs15Ring(ctx, el, cx, cy, gross ? 24 : 16);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "bahnhof") {
      // Bahnhof Hesepe (P34): Bahnsteig, Wartedach und Schild.
      ctx.fillStyle = "#8a8578";
      ctx.beginPath(); ctx.rect(cx - 24, cy - 4, 48, 9); ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#ffe9a8" : "#d9c98a";
      ctx.beginPath(); ctx.rect(cx - 20, cy - 12, 40, 6); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#3a3f4a"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 18, cy - 6); ctx.lineTo(cx - 18, cy - 11);
      ctx.moveTo(cx + 18, cy - 6); ctx.lineTo(cx + 18, cy - 11); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.fillStyle = "#16265e";
      ctx.beginPath(); ctx.rect(cx - 12, cy - 20, 24, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffffff"; ctx.font = "bold 5px system-ui, sans-serif";
      ctx.textAlign = "center"; ctx.fillText("HESEPE", cx, cy - 15);
      ctx.textAlign = "left";
      hs15Beschriftung(ctx, el, cx, cy - 26, "#ffe9b8", scale);
    } else if (el.typ === "schilderbruecke") {
      // Schilderbruecke (P35): Portal mit zwei Tafeln ueber der Strasse.
      ctx.strokeStyle = "#5a6068"; ctx.lineWidth = 3;
      ctx.beginPath(); ctx.moveTo(cx - 20, cy + 8); ctx.lineTo(cx - 20, cy - 14);
      ctx.moveTo(cx + 20, cy + 8); ctx.lineTo(cx + 20, cy - 14); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = "#f8cd24";
      ctx.beginPath(); ctx.rect(cx - 18, cy - 22, 15, 10); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx + 3, cy - 22, 15, 10); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#191510";
      for (const o of [-13, -8, 8, 13]) {
        ctx.beginPath(); ctx.rect(cx + o, cy - 18, 5, 2); ctx.fill();
      }
      hs15Beschriftung(ctx, el, cx, cy - 28, "#ffe9b8", scale);
    } else if (el.typ === "ententeich") {
      // Ententeich (P35): Wasser mit Steg und Bank.
      ctx.fillStyle = "#3f7fbf";
      ctx.beginPath(); ctx.ellipse(cx, cy, 20, 11, 0, 0, Math.PI * 2);
      ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#a67c52" : "#8a6a42";
      ctx.beginPath(); ctx.rect(cx - 3, cy + 2, 6, 16); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx - 3, cy + 8); ctx.lineTo(cx + 3, cy + 8);
      ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.fillStyle = "#7a5a35";
      ctx.beginPath(); ctx.rect(cx + 10, cy + 10, 12, 4); ctx.fill(); ctx.stroke();
      hs15Beschriftung(ctx, el, cx, cy - 18, "#bfe0ff", scale);
    } else if (el.typ === "ortspylon") {
      // Orts- und Bus-Infopylon (P35): leuchtender Pfeiler.
      ctx.fillStyle = aktiv ? "#bfe3ff" : "#8fb8dd";
      ctx.beginPath(); ctx.rect(cx - 4, cy - 20, 8, 28); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffd76b";
      ctx.beginPath(); ctx.arc(cx, cy - 22, 3, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.moveTo(cx - 4, cy - 12); ctx.lineTo(cx + 4, cy - 12);
      ctx.moveTo(cx - 4, cy - 7); ctx.lineTo(cx + 4, cy - 7); ctx.stroke();
      hs15Beschriftung(ctx, el, cx, cy - 28, "#bfe0ff", scale);
    } else if (el.typ === "dorfkern") {
      // Dorfkern (P36): Ladenzeile mit Apotheke, Cafe und Kiosk.
      ctx.fillStyle = aktiv ? "#f2ddba" : "#ddc496";
      ctx.beginPath(); ctx.rect(cx - 22, cy - 10, 44, 18); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#8a5a35"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 23, cy - 10);
      ctx.lineTo(cx, cy - 18); ctx.lineTo(cx + 23, cy - 10); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      const farben = ["#c0392b", "#5a9a4a", "#3f7fbf"];
      for (let i = 0; i < farben.length; i++) {
        ctx.fillStyle = farben[i];
        ctx.beginPath(); ctx.rect(cx - 16 + i * 13, cy - 4, 10, 5);
        ctx.fill(); ctx.stroke();
      }
      hs15Beschriftung(ctx, el, cx, cy - 24, "#ffe0b3", scale);
    } else if (el.typ === "wahrzeichen") {
      // Wahrzeichen (P37): Muehle, Preismast und Feuerwehrturm.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 12, cy + 10); ctx.lineTo(cx - 8, cy - 16);
      ctx.moveTo(cx - 4, cy + 10); ctx.lineTo(cx - 6, cy - 16); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx - 16, cy - 18); ctx.lineTo(cx - 2, cy - 20);
      ctx.moveTo(cx - 14, cy - 12); ctx.lineTo(cx - 3, cy - 11); ctx.stroke();
      ctx.fillStyle = "#c0392b";
      ctx.beginPath(); ctx.rect(cx + 2, cy - 12, 6, 20); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffffff";
      ctx.beginPath(); ctx.rect(cx + 2, cy - 12, 6, 5); ctx.fill();
      ctx.strokeStyle = "#191510";
      ctx.beginPath(); ctx.moveTo(cx + 12, cy + 8); ctx.lineTo(cx + 12, cy - 8);
      ctx.stroke();
      ctx.fillStyle = "#d64541";
      ctx.beginPath(); ctx.rect(cx + 9, cy - 12, 6, 5); ctx.fill(); ctx.stroke();
      hs15Beschriftung(ctx, el, cx, cy - 28, "#ffe9b8", scale);
    } else if (el.typ === "schulhof") {
      // Schulhof (P38): Hof mit Tribüne und Altglas-Containern.
      ctx.fillStyle = "#c9bda0";
      ctx.beginPath(); ctx.rect(cx - 20, cy - 2, 40, 18); ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#aebdd0" : "#8fa0b5";
      ctx.beginPath(); ctx.rect(cx - 24, cy - 14, 48, 8); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#3f4a5a"; ctx.lineWidth = 1.4;
      for (const o of [-16, -6, 4, 14]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy - 14); ctx.lineTo(cx + o, cy - 6);
        ctx.stroke();
      }
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      const farben = ["#2e7d46", "#3f7fbf", "#e8e8e8"];
      for (let i = 0; i < farben.length; i++) {
        ctx.fillStyle = farben[i];
        ctx.beginPath(); ctx.rect(cx + 8 + i * 7, cy + 10, 6, 6);
        ctx.fill(); ctx.stroke();
      }
      hs15Beschriftung(ctx, el, cx, cy - 20, "#d7e6ff", scale);
    } else if (el.typ === "scheunen") {
      // Scheunen & Silos (P39): Scheune mit Silo und Strohballen.
      ctx.fillStyle = aktiv ? "#b98a5e" : "#9c7048";
      ctx.beginPath(); ctx.rect(cx - 18, cy - 2, 26, 14); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 19, cy - 2);
      ctx.lineTo(cx - 5, cy - 11); ctx.lineTo(cx + 9, cy - 2); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = "#cfd6dd";
      ctx.beginPath(); ctx.rect(cx + 12, cy - 18, 9, 30); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a8578";
      ctx.beginPath(); ctx.ellipse(cx + 16, cy - 18, 5, 3, 0, Math.PI, 0);
      ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#e3c878";
      for (const o of [[-14, 13], [-6, 14], [2, 13]]) {
        ctx.beginPath(); ctx.arc(cx + o[0], cy + o[1], 3.2, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs15Beschriftung(ctx, el, cx, cy - 24, "#e8cfa0", scale);
    } else if (el.typ === "kanalpark") {
      // Kanalanleger (P40): Steg, Biergarten und Litfasssaeule.
      ctx.fillStyle = "#3f7fbf";
      ctx.beginPath(); ctx.rect(cx - 24, cy - 6, 48, 12); ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#a67c52" : "#8a6a42";
      ctx.beginPath(); ctx.rect(cx - 4, cy - 4, 8, 14); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.fillStyle = "#5a9a4a";
      ctx.beginPath(); ctx.rect(cx + 10, cy + 4, 16, 10); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#e8e8e8";
      ctx.beginPath(); ctx.rect(cx - 20, cy - 16, 6, 14); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#c0392b";
      ctx.beginPath(); ctx.rect(cx - 20, cy - 16, 6, 4); ctx.fill();
      ctx.stroke();
      hs15Beschriftung(ctx, el, cx, cy - 22, "#d8ffb8", scale);
    } else if (el.typ === "kleingaerten") {
      // Kleingaerten (P41): Beete, Lärmschutzwand und Wegkapelle.
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.fillStyle = "#6aa84f";
      for (const o of [[-20, 2], [-8, 6], [4, 2], [-14, 12]]) {
        ctx.beginPath(); ctx.rect(cx + o[0], cy + o[1], 9, 6); ctx.fill(); ctx.stroke();
      }
      ctx.fillStyle = aktiv ? "#9aa5ad" : "#7d878f";
      ctx.beginPath(); ctx.rect(cx - 22, cy - 14, 30, 6); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#4a3520"; ctx.lineWidth = 1.6;
      ctx.fillStyle = "#e6dcc4";
      ctx.beginPath(); ctx.rect(cx + 12, cy - 10, 11, 13); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(cx + 11, cy - 10);
      ctx.lineTo(cx + 17, cy - 17); ctx.lineTo(cx + 24, cy - 10); ctx.stroke();
      hs15Beschriftung(ctx, el, cx, cy - 22, "#d8ffb8", scale);
    } else if (el.typ === "postfx") {
      // PostFX (P42): Lens-Ring mit Mittelpunkt ueber dem LAB.
      ctx.strokeStyle = aktiv ? "#ffd76b" : "#e8b64c"; ctx.lineWidth = 2.2;
      ctx.beginPath(); ctx.arc(cx, cy, 12, 0, Math.PI * 2); ctx.stroke();
      ctx.beginPath(); ctx.arc(cx, cy, 4, 0, Math.PI * 2); ctx.stroke();
      ctx.lineWidth = 1.4;
      ctx.beginPath();
      ctx.moveTo(cx - 16, cy - 12); ctx.lineTo(cx - 9, cy - 5);
      ctx.moveTo(cx + 16, cy - 12); ctx.lineTo(cx + 9, cy - 5);
      ctx.moveTo(cx - 16, cy + 12); ctx.lineTo(cx - 9, cy + 5);
      ctx.moveTo(cx + 16, cy + 12); ctx.lineTo(cx + 9, cy + 5);
      ctx.stroke();
      hs15Beschriftung(ctx, el, cx, cy - 20, "#ffe9b8", scale);
    }
  }
}
function hs15TooltipHtml(el) {
  const artName = {bahnhof: "Bahnhof Hesepe (RB18)",
    schilderbruecke: "Schilderbrücke B68/B218",
    ententeich: "Dorf-Ententeich", ortspylon: "Orts- & Bus-Infopylon",
    dorfkern: "Dorfkern Apotheke, Café & Kiosk",
    wahrzeichen: "Mühle, Preismast & Feuerwehr",
    schulhof: "Schulhof, Sportplatz & Altglas",
    scheunen: "Scheunen & Silos (6,8 / 8,6 m)",
    kanalpark: "Kanalanleger, Biergarten & Park",
    kleingaerten: "Kleingärten, Lärmschutzwand & Wegkapelle",
    postfx: "PostFX Lens-Flare, Vignette & Regentropfen"}
    [el.typ] || "Studio-v15-Ort";
  return "<b>" + esc(el.name || el.id || artName) + "</b> · " + esc(artName)
    + " (Studio v15)<br>"
    + esc(el.beschreibung || "") + "<br>"
    + "Box-Budget: " + zahl(el.boxen || 0) + " Boxen<br>"
    + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
}
function hs16Ring(ctx, el, cx, cy, radius) {
  const sel = HS_S.sel && HS_S.sel.el === el && hs16ArtOk(HS_S.sel.art);
  const hover = hs16Hover(el);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, radius, 0, Math.PI * 2); ctx.stroke();
  }
  return sel || hover;
}
function hs16Beschriftung(ctx, el, cx, cy, farbe, scale) {
  if (scale > 0.35 || hs16Hover(el)
    || (HS_S.sel && HS_S.sel.el === el)) {
    hs11LabelZeichne(ctx, el.name || el.id || "", cx, cy, farbe);
  }
}
function hs16Umland2Zeichne(ctx, scale) {
  for (const el of HS16_UMLAND2_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const gross = el.typ === "maibaum" || el.typ === "trafo"
      || el.typ === "funkturm";
    const aktiv = hs16Ring(ctx, el, cx, cy, gross ? 24 : 16);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "maibaum") {
      // Maibaum (P43): 7,8-m-Stamm mit Kranz, Hydrant und Wanderkarte.
      ctx.fillStyle = aktiv ? "#9a6a42" : "#7a5a35";
      ctx.beginPath(); ctx.rect(cx - 2, cy - 26, 4, 34); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#2e7d46";
      ctx.beginPath(); ctx.moveTo(cx - 9, cy - 16); ctx.lineTo(cx, cy - 30);
      ctx.lineTo(cx + 9, cy - 16); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#c0392b";
      ctx.beginPath(); ctx.rect(cx + 7, cy + 4, 5, 7); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.arc(cx + 9.5, cy + 3, 3, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#e8dcc0";
      ctx.beginPath(); ctx.rect(cx - 15, cy + 2, 6, 8); ctx.fill(); ctx.stroke();
      hs16Beschriftung(ctx, el, cx, cy - 36, "#ffe9b8", scale);
    } else if (el.typ === "festpavillon") {
      // Dorffest-Pavillon (P43): Zeltdach auf vier Stuecken.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 1.6;
      for (const o of [-13, 13]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy + 10); ctx.lineTo(cx + o, cy - 8);
        ctx.stroke();
      }
      ctx.strokeStyle = "#191510";
      ctx.fillStyle = aktiv ? "#f2e3ba" : "#ddc496";
      ctx.beginPath(); ctx.moveTo(cx - 17, cy - 8); ctx.lineTo(cx, cy - 17);
      ctx.lineTo(cx + 17, cy - 8); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillRect(cx - 17, cy - 8, 34, 4); ctx.strokeRect(cx - 17, cy - 8, 34, 4);
      hs16Beschriftung(ctx, el, cx, cy - 23, "#ffe0b3", scale);
    } else if (el.typ === "trafo") {
      // Trafoturm (P44): Klinkerturm mit Isolatoren und Warnmast.
      ctx.fillStyle = aktiv ? "#b98a5e" : "#9c6a4a";
      ctx.beginPath(); ctx.rect(cx - 9, cy - 6, 18, 20); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.moveTo(cx - 9, cy + 1); ctx.lineTo(cx + 9, cy + 1);
      ctx.moveTo(cx - 9, cy + 8); ctx.lineTo(cx + 9, cy + 8); ctx.stroke();
      ctx.strokeStyle = "#191510";
      ctx.fillStyle = "#e8e8e8";
      for (const o of [-6, 0, 6]) {
        ctx.beginPath(); ctx.rect(cx + o - 2, cy - 13, 4, 6); ctx.fill(); ctx.stroke();
      }
      ctx.fillStyle = "#f8cd24";
      ctx.beginPath(); ctx.rect(cx + 13, cy - 4, 4, 16); ctx.fill(); ctx.stroke();
      hs16Beschriftung(ctx, el, cx, cy - 20, "#ffe9b8", scale);
    } else if (el.typ === "busdepot") {
      // Busdepot-Carport (P44): Dach mit Bus und Regiomat.
      ctx.fillStyle = "#8a8578";
      ctx.beginPath(); ctx.rect(cx - 22, cy - 12, 44, 5); ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#f2ddba" : "#c9b48a";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 2, 26, 10); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#2e5a8a";
      ctx.beginPath(); ctx.rect(cx - 14, cy - 6, 22, 5); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#c0392b";
      ctx.beginPath(); ctx.rect(cx + 14, cy - 4, 7, 12); ctx.fill(); ctx.stroke();
      hs16Beschriftung(ctx, el, cx, cy - 20, "#d7e6ff", scale);
    } else if (el.typ === "funkturm") {
      // Funkturm (P45): Gittermast mit Flugwarnlicht.
      ctx.strokeStyle = "#5a6068"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 11, cy + 12); ctx.lineTo(cx - 2, cy - 24);
      ctx.moveTo(cx + 11, cy + 12); ctx.lineTo(cx + 2, cy - 24); ctx.stroke();
      ctx.lineWidth = 1.2;
      for (const o of [-14, -6, 2]) {
        ctx.beginPath(); ctx.moveTo(cx - 9 - o * 0.18, cy + o);
        ctx.lineTo(cx + 9 + o * 0.18, cy + o); ctx.stroke();
      }
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.fillStyle = "#d64541";
      ctx.beginPath(); ctx.arc(cx, cy - 27, 4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#ffd76b" : "#e8b64c";
      ctx.beginPath(); ctx.arc(cx, cy - 27, 2, 0, Math.PI * 2); ctx.fill();
      hs16Beschriftung(ctx, el, cx, cy - 34, "#ffe9b8", scale);
    } else if (el.typ === "portal") {
      // Willkommensportal (P45): zwei Stiele mit Querbalken an der B218.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 2.4;
      ctx.beginPath(); ctx.moveTo(cx - 16, cy + 10); ctx.lineTo(cx - 16, cy - 14);
      ctx.moveTo(cx + 16, cy + 10); ctx.lineTo(cx + 16, cy - 14); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = aktiv ? "#a67c52" : "#8a6a42";
      ctx.beginPath(); ctx.rect(cx - 19, cy - 19, 38, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#e8e8e8";
      ctx.beginPath(); ctx.rect(cx + 20, cy - 2, 7, 12); ctx.fill(); ctx.stroke();
      hs16Beschriftung(ctx, el, cx, cy - 26, "#e8cfa0", scale);
    } else if (el.typ === "buecherzelle") {
      // Buecherzellen (P46): Schrank mit Buecherreihen am Kirchplatz.
      ctx.fillStyle = aktiv ? "#f2ddba" : "#ddc496";
      ctx.beginPath(); ctx.rect(cx - 11, cy - 8, 22, 18); ctx.fill(); ctx.stroke();
      const farben = ["#c0392b", "#2e5a8a", "#2e7d46", "#d9a441"];
      for (let i = 0; i < farben.length; i++) {
        ctx.fillStyle = farben[i];
        ctx.beginPath(); ctx.rect(cx - 9 + i * 5, cy - 4, 3.5, 8); ctx.fill();
        ctx.beginPath(); ctx.rect(cx - 9 + i * 5, cy + 4, 3.5, 5); ctx.fill();
      }
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.moveTo(cx - 11, cy + 2); ctx.lineTo(cx + 11, cy + 2);
      ctx.stroke();
      hs16Beschriftung(ctx, el, cx, cy - 15, "#ffe0b3", scale);
    } else if (el.typ === "unterstand") {
      // Traktor-Unterstand (P46): Dach mit Traktor darunter.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 16, cy + 10); ctx.lineTo(cx - 16, cy - 8);
      ctx.moveTo(cx + 16, cy + 10); ctx.lineTo(cx + 16, cy - 8); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = "#7d878f";
      ctx.beginPath(); ctx.rect(cx - 20, cy - 14, 40, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#c0392b" : "#a52f26";
      ctx.beginPath(); ctx.rect(cx - 10, cy + 1, 20, 8); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#191510";
      ctx.beginPath(); ctx.arc(cx - 6, cy + 10, 4, 0, Math.PI * 2); ctx.fill();
      ctx.beginPath(); ctx.arc(cx + 7, cy + 10, 3, 0, Math.PI * 2); ctx.fill();
      hs16Beschriftung(ctx, el, cx, cy - 21, "#d8ffb8", scale);
    } else if (el.typ === "ausleger") {
      // Dorfladen-Ausleger (P47): schmiedeeiserner Ausleger mit Schild und Pumpe.
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.8;
      ctx.beginPath(); ctx.moveTo(cx - 8, cy + 10); ctx.lineTo(cx - 8, cy - 16);
      ctx.lineTo(cx + 12, cy - 16); ctx.stroke();
      ctx.fillStyle = aktiv ? "#ffe9a8" : "#d9c98a";
      ctx.beginPath(); ctx.rect(cx + 4, cy - 15, 13, 9); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#3f7fbf";
      ctx.beginPath(); ctx.rect(cx - 13, cy + 2, 6, 9); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx - 13, cy + 2); ctx.lineTo(cx - 6, cy - 3);
      ctx.stroke();
      hs16Beschriftung(ctx, el, cx, cy - 22, "#ffe9b8", scale);
    } else if (el.typ === "spatialturbo") {
      // Spatial-Turbo (P48): Bucket-Raster ueber dem LAB.
      ctx.strokeStyle = aktiv ? "#7dd8ff" : "#4da3d8"; ctx.lineWidth = 1.8;
      for (const o of [-12, -4, 4, 12]) {
        ctx.strokeRect(cx + o - 3.5, cy - 14, 7, 7);
        ctx.strokeRect(cx + o - 3.5, cy - 5, 7, 7);
        ctx.strokeRect(cx + o - 3.5, cy + 4, 7, 7);
      }
      ctx.fillStyle = aktiv ? "#ffd76b" : "#e8b64c";
      ctx.beginPath(); ctx.arc(cx, cy - 1, 3, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      hs16Beschriftung(ctx, el, cx, cy - 20, "#bfe9ff", scale);
    }
  }
}
function hs16TooltipHtml(el) {
  const artName = {maibaum: "Dorf-Maibaum (7,8 m)",
    festpavillon: "Dorffest-Pavillon",
    trafo: "Klinker-Trafoturm (7,2 m)", busdepot: "Busdepot-Carport",
    funkturm: "Funkturm (14,5 m) mit Flugwarnlicht",
    portal: "Willkommensportal B218 (4,6 m)",
    buecherzelle: "Deutsche Bücherzellen (2,35 m)",
    unterstand: "Traktor-Unterstand (4,6 m)",
    ausleger: "Dorfladen-Ausleger & Schwengelpumpe",
    spatialturbo: "PS2 50-FPS Spatial Box-Bucket Turbo"}
    [el.typ] || "Studio-v16-Ort";
  return "<b>" + esc(el.name || el.id || artName) + "</b> · " + esc(artName)
    + " (Studio v16)<br>"
    + esc(el.beschreibung || "") + "<br>"
    + "Box-Budget: " + zahl(el.boxen || 0) + " Boxen<br>"
    + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
}
function hs17Ring(ctx, el, cx, cy, radius) {
  const sel = HS_S.sel && HS_S.sel.el === el && hs17ArtOk(HS_S.sel.art);
  const hover = hs17Hover(el);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, radius, 0, Math.PI * 2); ctx.stroke();
  }
  return sel || hover;
}
function hs17Beschriftung(ctx, el, cx, cy, farbe, scale) {
  if (scale > 0.35 || hs17Hover(el)
    || (HS_S.sel && HS_S.sel.el === el)) {
    hs11LabelZeichne(ctx, el.name || el.id || "", cx, cy, farbe);
  }
}
function hs17MeilensteinZeichne(ctx, scale) {
  for (const el of HS17_MEILENSTEIN_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const gross = el.typ === "brunnenhaus" || el.typ === "mosterei"
      || el.typ === "sportheim";
    const aktiv = hs17Ring(ctx, el, cx, cy, gross ? 24 : 16);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "brunnenhaus") {
      // Brunnenhaus (P49): Haus mit Uhrtuermchen und Brunnenbecken.
      ctx.fillStyle = aktiv ? "#f2ddba" : "#ddc496";
      ctx.beginPath(); ctx.rect(cx - 13, cy - 4, 26, 14); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a5a3c";
      ctx.beginPath(); ctx.rect(cx - 4, cy - 16, 8, 12); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ece7d9";
      ctx.beginPath(); ctx.arc(cx, cy - 10, 3.4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#4da3d8";
      ctx.beginPath(); ctx.rect(cx - 9, cy + 11, 18, 4); ctx.fill(); ctx.stroke();
      hs17Beschriftung(ctx, el, cx, cy - 24, "#ffe9b8", scale);
    } else if (el.typ === "mosterei") {
      // Mosterei-Scheune (P49): Scheune mit Keltertor.
      ctx.fillStyle = aktiv ? "#c98a5e" : "#a56f47";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 6, 32, 16); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#6e4a2f";
      ctx.beginPath(); ctx.moveTo(cx - 19, cy - 6); ctx.lineTo(cx, cy - 15);
      ctx.lineTo(cx + 19, cy - 6); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#e8dcc0";
      ctx.beginPath(); ctx.rect(cx - 6, cy - 1, 12, 11); ctx.fill(); ctx.stroke();
      hs17Beschriftung(ctx, el, cx, cy - 22, "#ffe0b3", scale);
    } else if (el.typ === "ebike") {
      // E-Bike-Ladestationen (P49): zwei Saeulen mit Ladebuchsen.
      for (const o of [-9, 9]) {
        ctx.fillStyle = aktiv ? "#9fd8a8" : "#7fae7a";
        ctx.beginPath(); ctx.rect(cx + o - 3, cy - 10, 6, 20); ctx.fill(); ctx.stroke();
        ctx.fillStyle = "#191510";
        ctx.beginPath(); ctx.arc(cx + o, cy - 4, 1.8, 0, Math.PI * 2); ctx.fill();
      }
      hs17Beschriftung(ctx, el, cx, cy - 17, "#d8ffb8", scale);
    } else if (el.typ === "pergola") {
      // Rankpergolen (P49): Lattenwerk mit Gruen.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 1.8;
      for (const o of [-12, 0, 12]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy + 9); ctx.lineTo(cx + o, cy - 9);
        ctx.stroke();
      }
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.rect(cx - 15, cy - 13, 30, 4); ctx.stroke();
      ctx.fillStyle = "#2e7d46";
      ctx.beginPath(); ctx.arc(cx - 6, cy - 11, 4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.arc(cx + 7, cy - 11, 4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      hs17Beschriftung(ctx, el, cx, cy - 20, "#d8ffb8", scale);
    } else if (el.typ === "sportheim") {
      // Sportheim-Pergola (P50): Pergola mit Pokalvitrine.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 2;
      for (const o of [-15, 15]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy + 10); ctx.lineTo(cx + o, cy - 8);
        ctx.stroke();
      }
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = aktiv ? "#f2e3ba" : "#ddc496";
      ctx.beginPath(); ctx.rect(cx - 19, cy - 14, 38, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffe9a8";
      ctx.beginPath(); ctx.rect(cx + 2, cy - 2, 10, 10); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#d9a441";
      ctx.beginPath(); ctx.arc(cx + 7, cy + 2, 2.6, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      hs17Beschriftung(ctx, el, cx, cy - 21, "#ffe0b3", scale);
    } else if (el.typ === "ladesaeulen") {
      // E-Auto-Schnellladesaeulen (P50): HPC-Saeulen mit Kabel.
      for (const o of [-10, 0, 10]) {
        ctx.fillStyle = aktiv ? "#bfe9ff" : "#9fc8dd";
        ctx.beginPath(); ctx.rect(cx + o - 3, cy - 11, 6, 21); ctx.fill(); ctx.stroke();
        ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
        ctx.beginPath(); ctx.moveTo(cx + o + 3, cy - 4);
        ctx.quadraticCurveTo(cx + o + 7, cy + 2, cx + o + 3, cy + 7); ctx.stroke();
      }
      hs17Beschriftung(ctx, el, cx, cy - 18, "#bfe9ff", scale);
    } else if (el.typ === "flurkreuz") {
      // Sandstein-Flurkreuz (P50): Kreuz auf Sockel.
      ctx.fillStyle = aktiv ? "#e8dcc0" : "#cfc0a0";
      ctx.beginPath(); ctx.rect(cx - 2, cy - 14, 4, 22); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx - 8, cy - 9, 16, 4); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx - 6, cy + 8, 12, 5); ctx.fill(); ctx.stroke();
      hs17Beschriftung(ctx, el, cx, cy - 21, "#ffe9b8", scale);
    } else if (el.typ === "busstele") {
      // Digital-Busstele (P50): schmale Stele mit Anzeige.
      ctx.fillStyle = aktiv ? "#2a3a2a" : "#1f2a1f";
      ctx.beginPath(); ctx.rect(cx - 3, cy - 16, 6, 26); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#7dd8ff";
      ctx.beginPath(); ctx.rect(cx - 2, cy - 14, 4, 7); ctx.fill();
      ctx.fillStyle = "#ffd76b";
      ctx.beginPath(); ctx.arc(cx, cy - 3, 1.8, 0, Math.PI * 2); ctx.fill();
      hs17Beschriftung(ctx, el, cx, cy - 22, "#bfe9ff", scale);
    }
  }
}
function hs17TooltipHtml(el) {
  const artName = {brunnenhaus: "Historisches Brunnenhaus (4,2 m)",
    mosterei: "Mosterei-Scheune (5,6 m)",
    ebike: "2 E-Bike-Ladestationen", pergola: "Rankpergolen",
    sportheim: "Sportheim-Pergola (3,5 m) mit Pokalvitrine",
    ladesaeulen: "E-Auto-Schnellladesäulen (HPC 150 kW)",
    flurkreuz: "Sandstein-Flurkreuz",
    busstele: "Digital-Busstele (3,1 m)"}
    [el.typ] || "Studio-v17-Ort";
  return "<b>" + esc(el.name || el.id || artName) + "</b> · " + esc(artName)
    + " (Studio v17)<br>"
    + esc(el.beschreibung || "") + "<br>"
    + "Box-Budget: " + zahl(el.boxen || 0) + " Boxen<br>"
    + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
}
function hs18Ring(ctx, el, cx, cy, radius) {
  const sel = HS_S.sel && HS_S.sel.el === el && hs18ArtOk(HS_S.sel.art);
  const hover = hs18Hover(el);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, radius, 0, Math.PI * 2); ctx.stroke();
  }
  return sel || hover;
}
function hs18Beschriftung(ctx, el, cx, cy, farbe, scale) {
  if (scale > 0.35 || hs18Hover(el)
    || (HS_S.sel && HS_S.sel.el === el)) {
    hs11LabelZeichne(ctx, el.name || el.id || "", cx, cy, farbe);
  }
}
function hs18ParitaetZeichne(ctx, scale) {
  for (const el of HS18_PARITAET_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const gross = el.typ === "aussichtsturm" || el.typ === "wochenmarkt"
      || el.typ === "bahnsteigdach";
    const aktiv = hs18Ring(ctx, el, cx, cy, gross ? 24 : 16);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "steinbogen") {
      // St.-Martin-Steinbogen (P51): Steinpfeiler mit Bogen.
      ctx.fillStyle = aktiv ? "#e8e0cc" : "#cfc8b8";
      ctx.beginPath(); ctx.rect(cx - 15, cy - 2, 6, 14); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx + 9, cy - 2, 6, 14); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = aktiv ? "#e8e0cc" : "#cfc8b8"; ctx.lineWidth = 5;
      ctx.beginPath(); ctx.arc(cx, cy - 2, 12, Math.PI, 0); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx, cy - 18); ctx.lineTo(cx, cy - 22); ctx.stroke();
      hs18Beschriftung(ctx, el, cx, cy - 26, "#ffe9b8", scale);
    } else if (el.typ === "laternenbogen") {
      // Laternenbogen (P51): Bogen mit zwei Laternen.
      ctx.strokeStyle = "#3a3f3a"; ctx.lineWidth = 2.2;
      ctx.beginPath(); ctx.moveTo(cx - 12, cy + 10);
      ctx.quadraticCurveTo(cx, cy - 16, cx + 12, cy + 10); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      for (const o of [-12, 12]) {
        ctx.fillStyle = aktiv ? "#ffd76b" : "#e8b64c";
        ctx.beginPath(); ctx.arc(cx + o, cy - 3, 3.4, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs18Beschriftung(ctx, el, cx, cy - 24, "#ffe9b8", scale);
    } else if (el.typ === "heuwagen") {
      // Heuwagen (P51): Wagen mit Heuhaufen.
      ctx.fillStyle = aktiv ? "#d8b96a" : "#bfa055";
      ctx.beginPath(); ctx.arc(cx, cy + 2, 11, Math.PI, 0); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a6a44";
      ctx.beginPath(); ctx.rect(cx - 14, cy + 2, 28, 5); ctx.fill(); ctx.stroke();
      for (const o of [-9, 9]) {
        ctx.beginPath(); ctx.arc(cx + o, cy + 10, 4, 0, Math.PI * 2); ctx.stroke();
      }
      hs18Beschriftung(ctx, el, cx, cy - 20, "#ffe0b3", scale);
    } else if (el.typ === "aussichtsturm") {
      // Aussichtsturm KANALBLICK (P52): Turm mit Plattform.
      ctx.fillStyle = aktiv ? "#a8c8e8" : "#7fa8c8";
      ctx.beginPath(); ctx.moveTo(cx - 8, cy + 14); ctx.lineTo(cx - 5, cy - 10);
      ctx.lineTo(cx + 5, cy - 10); ctx.lineTo(cx + 8, cy + 14);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#6e4a2f";
      ctx.beginPath(); ctx.rect(cx - 11, cy - 15, 22, 5); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(cx - 13, cy - 15); ctx.lineTo(cx, cy - 24);
      ctx.lineTo(cx + 13, cy - 15); ctx.closePath(); ctx.fill(); ctx.stroke();
      hs18Beschriftung(ctx, el, cx, cy - 30, "#bfe9ff", scale);
    } else if (el.typ === "vogelhuette") {
      // Vogelhuetten (P52): Haeuschen auf Pfosten.
      ctx.fillStyle = "#8a6a44";
      ctx.beginPath(); ctx.rect(cx - 2, cy + 2, 4, 12); ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#e8b64c" : "#d8a44c";
      ctx.beginPath(); ctx.rect(cx - 8, cy - 8, 16, 11); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a3c2a";
      ctx.beginPath(); ctx.moveTo(cx - 10, cy - 8); ctx.lineTo(cx, cy - 16);
      ctx.lineTo(cx + 10, cy - 8); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#191510";
      ctx.beginPath(); ctx.arc(cx, cy - 2, 2.4, 0, Math.PI * 2); ctx.fill();
      hs18Beschriftung(ctx, el, cx, cy - 22, "#d8ffb8", scale);
    } else if (el.typ === "bluetepavillon") {
      // Bluehwiesen-Pavillon (P52): Dach mit Blumenbeet.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 2;
      for (const o of [-12, 12]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy + 10); ctx.lineTo(cx + o, cy - 6);
        ctx.stroke();
      }
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = aktiv ? "#f2c8dd" : "#dd9ec0";
      ctx.beginPath(); ctx.moveTo(cx - 18, cy - 6); ctx.lineTo(cx, cy - 15);
      ctx.lineTo(cx + 18, cy - 6); ctx.closePath(); ctx.fill(); ctx.stroke();
      for (const o of [-12, -4, 4, 12]) {
        ctx.fillStyle = o % 8 === 0 ? "#ff8fc0" : "#ffd76b";
        ctx.beginPath(); ctx.arc(cx + o, cy + 10, 2.6, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs18Beschriftung(ctx, el, cx, cy - 22, "#ffd8ec", scale);
    } else if (el.typ === "wochenmarkt") {
      // Wochenmarkt-Staende (P53): zwei Marktstaende.
      for (const seite of [-16, 4]) {
        ctx.fillStyle = aktiv ? "#f2e3ba" : "#ddc496";
        ctx.beginPath(); ctx.rect(cx + seite, cy - 2, 16, 13); ctx.fill(); ctx.stroke();
        for (let i = 0; i < 4; i++) {
          ctx.fillStyle = i % 2 ? "#f2f2f2" : "#c84a3a";
          ctx.beginPath(); ctx.rect(cx + seite + i * 4, cy - 8, 4, 6);
          ctx.fill(); ctx.stroke();
        }
      }
      hs18Beschriftung(ctx, el, cx, cy - 18, "#ffe0b3", scale);
    } else if (el.typ === "dorfbrunnen") {
      // Sandstein-Dorfbrunnen (P53): Becken mit Mittelsaeule.
      ctx.fillStyle = aktiv ? "#e8e0cc" : "#cfc8b8";
      ctx.beginPath(); ctx.arc(cx, cy + 4, 12, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#4da3d8";
      ctx.beginPath(); ctx.arc(cx, cy + 4, 8, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#b8ab90";
      ctx.beginPath(); ctx.rect(cx - 2, cy - 10, 4, 14); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.arc(cx, cy - 11, 3.4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      hs18Beschriftung(ctx, el, cx, cy - 20, "#bfe9ff", scale);
    } else if (el.typ === "schaukasten") {
      // Schaukasten (P53): Tafel mit Aushang.
      ctx.fillStyle = "#2a3a2a";
      ctx.beginPath(); ctx.rect(cx - 11, cy - 12, 22, 17); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#f2f2e4";
      ctx.beginPath(); ctx.rect(cx - 8, cy - 9, 7, 6); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx + 1, cy - 9, 7, 6); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx - 8, cy - 1, 16, 4); ctx.fill(); ctx.stroke();
      hs18Beschriftung(ctx, el, cx, cy - 20, "#ffffff", scale);
    } else if (el.typ === "bahnsteigdach") {
      // Bahnhof-Bahnsteigdach (P54): langes Dach am Bahnsteig.
      ctx.fillStyle = aktiv ? "#b8c8d8" : "#93a8bc";
      ctx.beginPath(); ctx.rect(cx - 22, cy - 11, 44, 6); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#5e6a72";
      for (const o of [-18, -6, 6, 18]) {
        ctx.beginPath(); ctx.rect(cx + o - 1, cy - 5, 2, 13); ctx.fill(); ctx.stroke();
      }
      ctx.fillStyle = "#8a6a44";
      ctx.beginPath(); ctx.rect(cx - 14, cy + 4, 28, 3); ctx.fill(); ctx.stroke();
      hs18Beschriftung(ctx, el, cx, cy - 20, "#bfe9ff", scale);
    } else if (el.typ === "bahnhofsuhr") {
      // Bahnhofsuhr-Portal (P54): Portal mit Bahnhofsuhr.
      ctx.fillStyle = aktiv ? "#e8e0cc" : "#cfc8b8";
      ctx.beginPath(); ctx.rect(cx - 14, cy - 8, 5, 17); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx + 9, cy - 8, 5, 17); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx - 14, cy - 13, 28, 5); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#f4f6f2";
      ctx.beginPath(); ctx.arc(cx, cy - 4, 5.4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.moveTo(cx, cy - 4); ctx.lineTo(cx, cy - 8);
      ctx.moveTo(cx, cy - 4); ctx.lineTo(cx + 3, cy - 2); ctx.stroke();
      hs18Beschriftung(ctx, el, cx, cy - 22, "#ffe9b8", scale);
    } else if (el.typ === "fahrradboxen") {
      // Fahrradboxen (P54): drei Boxen in Reihe.
      for (const o of [-16, -5, 6]) {
        ctx.fillStyle = aktiv ? "#9fd8a8" : "#7fae7a";
        ctx.beginPath(); ctx.rect(cx + o, cy - 7, 11, 11); ctx.fill(); ctx.stroke();
        ctx.fillStyle = "#191510";
        ctx.beginPath(); ctx.arc(cx + o + 5, cy - 1, 1.6, 0, Math.PI * 2); ctx.fill();
      }
      hs18Beschriftung(ctx, el, cx, cy - 16, "#d8ffb8", scale);
    }
  }
}
function hs18TooltipHtml(el) {
  const artName = {steinbogen: "St.-Martin-Steinbogen",
    laternenbogen: "Laternenbogen", heuwagen: "Heuwagen",
    aussichtsturm: "Aussichtsturm KANALBLICK (9,6 m)",
    vogelhuette: "Vogelhütten", bluetepavillon: "Blühwiesen-Pavillon",
    wochenmarkt: "Heseper Wochenmarkt-Stände",
    dorfbrunnen: "Sandstein-Dorfbrunnen", schaukasten: "Schaukasten",
    bahnsteigdach: "Bahnhof-Bahnsteigdach",
    bahnhofsuhr: "Bahnhofsuhr-Portal",
    fahrradboxen: "Fahrradboxen"}
    [el.typ] || "Studio-v18-Ort";
  return "<b>" + esc(el.name || el.id || artName) + "</b> · " + esc(artName)
    + " (Studio v18)<br>"
    + esc(el.beschreibung || "") + "<br>"
    + "Box-Budget: " + zahl(el.boxen || 0) + " Boxen<br>"
    + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
}
function hs19Ring(ctx, el, cx, cy, radius) {
  const sel = HS_S.sel && HS_S.sel.el === el && hs19ArtOk(HS_S.sel.art);
  const hover = hs19Hover(el);
  if (sel || hover) {
    ctx.strokeStyle = sel ? "#ffd76b" : "#ffffff"; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.arc(cx, cy, radius, 0, Math.PI * 2); ctx.stroke();
  }
  return sel || hover;
}
function hs19Beschriftung(ctx, el, cx, cy, farbe, scale) {
  if (scale > 0.35 || hs19Hover(el)
    || (HS_S.sel && HS_S.sel.el === el)) {
    hs11LabelZeichne(ctx, el.name || el.id || "", cx, cy, farbe);
  }
}
function hs19ParitaetZeichne(ctx, scale) {
  for (const el of HS19_PARITAET_LISTE) {
    const cx = hsPx(el.x), cy = hsPy(el.y);
    const gross = el.typ === "bootshaus" || el.typ === "steigerturm"
      || el.typ === "obelisk";
    const aktiv = hs19Ring(ctx, el, cx, cy, gross ? 24 : 16);
    ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
    if (el.typ === "sportheimkiosk") {
      // Sportheim-Kiosk (P55): Haeuschen mit Theke und Wegleuchte.
      ctx.fillStyle = aktiv ? "#f2e3ba" : "#ddc496";
      ctx.beginPath(); ctx.rect(cx - 13, cy - 4, 26, 14); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a3c2a";
      ctx.beginPath(); ctx.moveTo(cx - 16, cy - 4); ctx.lineTo(cx, cy - 13);
      ctx.lineTo(cx + 16, cy - 4); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = aktiv ? "#ffd76b" : "#e8b64c";
      ctx.beginPath(); ctx.arc(cx + 18, cy - 2, 3.2, 0, Math.PI * 2);
      ctx.fill(); ctx.stroke();
      hs19Beschriftung(ctx, el, cx, cy - 20, "#ffe0b3", scale);
    } else if (el.typ === "tennisplatz") {
      // Tennisplatz (P55): Feld mit Netz und Linien.
      ctx.fillStyle = aktiv ? "#b8ddae" : "#93bd8a";
      ctx.beginPath(); ctx.rect(cx - 21, cy - 7, 42, 15); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#f2f2e4"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx, cy - 7); ctx.lineTo(cx, cy + 8); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(cx - 21, cy + 1); ctx.lineTo(cx + 21, cy + 1);
      ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      hs19Beschriftung(ctx, el, cx, cy - 16, "#d8ffb8", scale);
    } else if (el.typ === "calisthenics") {
      // Calisthenics-Anlage (P55): Reckstangen mit Wegleuchten.
      ctx.strokeStyle = "#5e6a72"; ctx.lineWidth = 2.4;
      for (const o of [-13, 0, 13]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy + 10); ctx.lineTo(cx + o, cy - 8);
        ctx.stroke();
      }
      ctx.beginPath(); ctx.moveTo(cx - 16, cy - 8); ctx.lineTo(cx + 16, cy - 8);
      ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      for (const o of [-20, 20]) {
        ctx.fillStyle = aktiv ? "#ffd76b" : "#e8b64c";
        ctx.beginPath(); ctx.arc(cx + o, cy + 2, 3, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs19Beschriftung(ctx, el, cx, cy - 18, "#d8ffb8", scale);
    } else if (el.typ === "bootshaus") {
      // Kanu-Bootshaus (P56): Halle mit Tor am Kanal.
      ctx.fillStyle = aktiv ? "#d8c8a8" : "#b8a67e";
      ctx.beginPath(); ctx.rect(cx - 20, cy - 2, 40, 13); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#6e4a2f";
      ctx.beginPath(); ctx.moveTo(cx - 23, cy - 2); ctx.lineTo(cx, cy - 12);
      ctx.lineTo(cx + 23, cy - 2); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#4da3d8";
      ctx.beginPath(); ctx.rect(cx - 9, cy + 2, 18, 6); ctx.fill(); ctx.stroke();
      hs19Beschriftung(ctx, el, cx, cy - 20, "#bfe9ff", scale);
    } else if (el.typ === "einstiegssteg") {
      // Einstiegssteg (P56): Stegdielen ins Wasser mit Rettungsring.
      ctx.fillStyle = aktiv ? "#c8a878" : "#a8895c";
      ctx.beginPath(); ctx.rect(cx - 16, cy + 2, 32, 5); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      for (const o of [-12, -4, 4, 12]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy + 2); ctx.lineTo(cx + o, cy + 7);
        ctx.stroke();
      }
      ctx.fillStyle = "#e5483c";
      ctx.beginPath(); ctx.arc(cx + 14, cy - 6, 4.4, 0, Math.PI * 2);
      ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#f2f2e4";
      ctx.beginPath(); ctx.arc(cx + 14, cy - 6, 2, 0, Math.PI * 2); ctx.fill();
      hs19Beschriftung(ctx, el, cx, cy - 16, "#ffe0b3", scale);
    } else if (el.typ === "anglersteg") {
      // Anglerstege & DLRG-Rettung (P56): zwei Stege mit Boje.
      for (const seite of [-15, 7]) {
        ctx.fillStyle = aktiv ? "#c8a878" : "#a8895c";
        ctx.beginPath(); ctx.rect(cx + seite, cy, 13, 9); ctx.fill(); ctx.stroke();
      }
      ctx.fillStyle = "#e5483c";
      ctx.beginPath(); ctx.arc(cx, cy + 4, 4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#f2f2e4";
      ctx.beginPath(); ctx.arc(cx, cy + 4, 1.8, 0, Math.PI * 2); ctx.fill();
      hs19Beschriftung(ctx, el, cx, cy - 14, "#bfe9ff", scale);
    } else if (el.typ === "friedhoftor") {
      // Friedhofs-Sandsteintor (P57): zwei Pfeiler mit Bogen.
      ctx.fillStyle = aktiv ? "#e8e0cc" : "#cfc8b8";
      ctx.beginPath(); ctx.rect(cx - 15, cy - 3, 6, 14); ctx.fill(); ctx.stroke();
      ctx.beginPath(); ctx.rect(cx + 9, cy - 3, 6, 14); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = aktiv ? "#e8e0cc" : "#cfc8b8"; ctx.lineWidth = 5;
      ctx.beginPath(); ctx.arc(cx, cy - 3, 12, Math.PI, 0); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      hs19Beschriftung(ctx, el, cx, cy - 24, "#ffe9b8", scale);
    } else if (el.typ === "glockenturm") {
      // Holz-Glockenturm (P57): Holzturm mit Glocke.
      ctx.fillStyle = aktiv ? "#c8a06a" : "#a67c4e";
      ctx.beginPath(); ctx.moveTo(cx - 9, cy + 13); ctx.lineTo(cx - 6, cy - 8);
      ctx.lineTo(cx + 6, cy - 8); ctx.lineTo(cx + 9, cy + 13);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a6a44";
      ctx.beginPath(); ctx.moveTo(cx - 10, cy - 8); ctx.lineTo(cx, cy - 16);
      ctx.lineTo(cx + 10, cy - 8); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#e8c85a";
      ctx.beginPath(); ctx.arc(cx, cy - 3, 3.6, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      hs19Beschriftung(ctx, el, cx, cy - 24, "#ffe0b3", scale);
    } else if (el.typ === "zypressen") {
      // Zypressen & Wasserstelle (P57): schmale Bäume mit Becken.
      for (const o of [-13, -4, 5, 13]) {
        ctx.fillStyle = aktiv ? "#5e8a4e" : "#456b3a";
        ctx.beginPath(); ctx.moveTo(cx + o - 3, cy + 8); ctx.lineTo(cx + o, cy - 12);
        ctx.lineTo(cx + o + 3, cy + 8); ctx.closePath(); ctx.fill(); ctx.stroke();
      }
      ctx.fillStyle = "#4da3d8";
      ctx.beginPath(); ctx.arc(cx, cy + 11, 5, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      hs19Beschriftung(ctx, el, cx, cy - 20, "#d8ffb8", scale);
    } else if (el.typ === "steigerturm") {
      // Feuerwehr-Steigerturm (P58): hoher Turm mit Plattform.
      ctx.fillStyle = aktiv ? "#ded2b8" : "#c4b694";
      ctx.beginPath(); ctx.rect(cx - 7, cy - 16, 14, 27); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#c84a3a";
      ctx.beginPath(); ctx.rect(cx - 10, cy - 20, 20, 5); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#4da3d8";
      for (const o of [-7, 0, 7]) {
        ctx.beginPath(); ctx.rect(cx + o - 2, cy - 10, 4, 5); ctx.fill(); ctx.stroke();
      }
      hs19Beschriftung(ctx, el, cx, cy - 28, "#ffe0b3", scale);
    } else if (el.typ === "sirenenmast") {
      // E57-Sirenenmast (P58): Mast mit Sirenenbox.
      ctx.strokeStyle = "#5e6a72"; ctx.lineWidth = 3;
      ctx.beginPath(); ctx.moveTo(cx, cy + 12); ctx.lineTo(cx, cy - 12); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = aktiv ? "#e8e0cc" : "#cfc8b8";
      ctx.beginPath(); ctx.rect(cx - 7, cy - 16, 14, 8); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#191510";
      for (const o of [-3, 3]) {
        ctx.beginPath(); ctx.arc(cx + o, cy - 12, 1.8, 0, Math.PI * 2); ctx.fill();
      }
      hs19Beschriftung(ctx, el, cx, cy - 24, "#ffffff", scale);
    } else if (el.typ === "hydranteninsel") {
      // Hydranten-Insel & Geraeteschuppen (P58): rote Hydranten am Schuppen.
      ctx.fillStyle = aktiv ? "#d8c8a8" : "#b8a67e";
      ctx.beginPath(); ctx.rect(cx - 6, cy - 5, 20, 13); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a3c2a";
      ctx.beginPath(); ctx.moveTo(cx - 8, cy - 5); ctx.lineTo(cx + 4, cy - 11);
      ctx.lineTo(cx + 16, cy - 5); ctx.closePath(); ctx.fill(); ctx.stroke();
      for (const o of [-14, -8]) {
        ctx.fillStyle = "#c84a3a";
        ctx.beginPath(); ctx.arc(cx + o, cy + 3, 3.6, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
        ctx.beginPath(); ctx.rect(cx + o - 1.4, cy - 4, 2.8, 7); ctx.fill(); ctx.stroke();
      }
      hs19Beschriftung(ctx, el, cx, cy - 18, "#ffb8a8", scale);
    } else if (el.typ === "grillpavillon") {
      // Dorfgasthof-Grillpavillon (P59): Pavillon mit Grillrauch.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 2;
      for (const o of [-12, 12]) {
        ctx.beginPath(); ctx.moveTo(cx + o, cy + 10); ctx.lineTo(cx + o, cy - 5);
        ctx.stroke();
      }
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.6;
      ctx.fillStyle = aktiv ? "#dd9ec0" : "#c47aa0";
      ctx.beginPath(); ctx.moveTo(cx - 17, cy - 5); ctx.lineTo(cx, cy - 14);
      ctx.lineTo(cx + 17, cy - 5); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#191510";
      ctx.beginPath(); ctx.rect(cx - 3, cy + 2, 6, 6); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#b9c4ae"; ctx.lineWidth = 1.4;
      ctx.beginPath(); ctx.moveTo(cx, cy + 2); ctx.lineTo(cx + 4, cy - 8); ctx.stroke();
      hs19Beschriftung(ctx, el, cx, cy - 22, "#ffd8ec", scale);
    } else if (el.typ === "boule") {
      // Boule-Bahn (P59): Sandbahn mit Kugeln.
      ctx.fillStyle = aktiv ? "#e8d9b0" : "#d0bc86";
      ctx.beginPath(); ctx.rect(cx - 20, cy - 5, 40, 11); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#8a6a44"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx - 20, cy + 6); ctx.lineTo(cx + 20, cy + 6);
      ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
      for (const o of [-7, 2, 10]) {
        ctx.fillStyle = "#8a8f96";
        ctx.beginPath(); ctx.arc(cx + o, cy + 1, 2.4, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
      }
      hs19Beschriftung(ctx, el, cx, cy - 14, "#ffe0b3", scale);
    } else if (el.typ === "backhaus") {
      // Dorf-Backhaus & Fass-Tische (P59): Ofenhaus mit Fässern.
      ctx.fillStyle = aktiv ? "#d8a888" : "#bc8666";
      ctx.beginPath(); ctx.rect(cx - 14, cy - 3, 20, 13); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a4a2a";
      ctx.beginPath(); ctx.moveTo(cx - 16, cy - 3); ctx.lineTo(cx - 4, cy - 11);
      ctx.lineTo(cx + 8, cy - 3); ctx.closePath(); ctx.fill(); ctx.stroke();
      for (const o of [10, 16]) {
        ctx.fillStyle = "#8a6a44";
        ctx.beginPath(); ctx.rect(cx + o, cy + 3, 5, 7); ctx.fill(); ctx.stroke();
      }
      hs19Beschriftung(ctx, el, cx, cy - 18, "#ffd8b8", scale);
    } else if (el.typ === "windschopfwerk") {
      // Windschopfwerk (P60): Flügelrad am Kanal.
      ctx.strokeStyle = "#5e4326"; ctx.lineWidth = 2.4;
      ctx.beginPath(); ctx.moveTo(cx, cy + 13); ctx.lineTo(cx, cy - 4); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.8;
      for (let i = 0; i < 4; i++) {
        const w = i * Math.PI / 2 + Math.PI / 4;
        ctx.beginPath();
        ctx.moveTo(cx, cy - 10);
        ctx.lineTo(cx + Math.cos(w) * 15, cy - 10 + Math.sin(w) * 15);
        ctx.stroke();
      }
      ctx.fillStyle = aktiv ? "#ffd76b" : "#e8b64c";
      ctx.beginPath(); ctx.arc(cx, cy - 10, 3.6, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      hs19Beschriftung(ctx, el, cx, cy - 30, "#ffe9b8", scale);
    } else if (el.typ === "obelisk") {
      // Dorf-Uhr-Obelisk (P60): Obelisk mit Uhrspitze.
      ctx.fillStyle = aktiv ? "#e8e0cc" : "#cfc8b8";
      ctx.beginPath(); ctx.moveTo(cx - 7, cy + 13); ctx.lineTo(cx - 3, cy - 12);
      ctx.lineTo(cx + 3, cy - 12); ctx.lineTo(cx + 7, cy + 13);
      ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#d9a441";
      ctx.beginPath(); ctx.moveTo(cx - 3, cy - 12); ctx.lineTo(cx, cy - 20);
      ctx.lineTo(cx + 3, cy - 12); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#f4f6f2";
      ctx.beginPath(); ctx.arc(cx, cy - 4, 4.4, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.moveTo(cx, cy - 4); ctx.lineTo(cx, cy - 7); ctx.stroke();
      hs19Beschriftung(ctx, el, cx, cy - 28, "#ffe9b8", scale);
    } else if (el.typ === "busunterstand") {
      // Klinker-Busunterstand & Eichenallee-Kandelaber (P60).
      ctx.fillStyle = aktiv ? "#d8b8a8" : "#bc9784";
      ctx.beginPath(); ctx.rect(cx - 16, cy - 4, 24, 13); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#8a4a3a";
      ctx.beginPath(); ctx.rect(cx - 18, cy - 9, 28, 5); ctx.fill(); ctx.stroke();
      for (const o of [-4, 4]) {
        ctx.fillStyle = aktiv ? "#ffd76b" : "#e8b64c";
        ctx.beginPath(); ctx.arc(cx + 14 + o, cy - 2, 3, 0, Math.PI * 2);
        ctx.fill(); ctx.stroke();
        ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.4;
        ctx.beginPath(); ctx.moveTo(cx + 14 + o, cy + 1);
        ctx.lineTo(cx + 14 + o, cy + 9); ctx.stroke();
      }
      hs19Beschriftung(ctx, el, cx, cy - 18, "#ffe0b3", scale);
    }
  }
}
function hs19TooltipHtml(el) {
  const artName = {sportheimkiosk: "Sportheim-Kiosk",
    tennisplatz: "Tennisplatz", calisthenics: "Calisthenics-Anlage",
    bootshaus: "Kanu-Bootshaus", einstiegssteg: "Einstiegssteg",
    anglersteg: "Anglerstege & DLRG-Rettung",
    friedhoftor: "Friedhofs-Sandsteintor",
    glockenturm: "Holz-Glockenturm",
    zypressen: "Zypressen & Wasserstelle",
    steigerturm: "Feuerwehr-Steigerturm",
    sirenenmast: "E57-Sirenenmast",
    hydranteninsel: "Hydranten-Insel",
    grillpavillon: "Dorfgasthof-Grillpavillon", boule: "Boule-Bahn",
    backhaus: "Dorf-Backhaus & Fass-Tische",
    windschopfwerk: "Windschöpfwerk", obelisk: "Dorf-Uhr-Obelisk",
    busunterstand: "Klinker-Busunterstand & Kandelaber"}
    [el.typ] || "Studio-v19-Ort";
  return "<b>" + esc(el.name || el.id || artName) + "</b> · " + esc(artName)
    + " (Studio v19)<br>"
    + esc(el.beschreibung || "") + "<br>"
    + "Box-Budget: " + zahl(el.boxen || 0) + " Boxen<br>"
    + "X (" + zahl(Math.round((+el.x || 0) * 10) / 10) + " m, Y "
    + zahl(Math.round((+el.y || 0) * 10) / 10) + " m)<br>"
    + "Abstand vom LAB (0, 0): " + zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m";
}
function hsSegmentZeichne(ctx, s, farbe, breite, strich) {
  ctx.strokeStyle = farbe; ctx.lineWidth = Math.max(1, breite || 1);
  ctx.lineCap = "round"; ctx.lineJoin = "round";
  if (strich) ctx.setLineDash(strich);
  ctx.beginPath();
  ctx.moveTo(hsPx(s.x1), hsPy(s.y1));
  ctx.lineTo(hsPx(s.x2), hsPy(s.y2));
  ctx.stroke();
  ctx.setLineDash([]);
}
function hsGedrehteFlaeche(ctx, f, fuellung, linie) {
  const cx = hsPx(f.x), cy = hsPy(f.y);
  const yaw = (+f.yawDeg || 0) * Math.PI / 180;
  const w = Math.max(1, (+f.w || 0) * HS_S.view.scale);
  const h = Math.max(1, (+f.d || 0) * HS_S.view.scale);
  ctx.save(); ctx.translate(cx, cy); ctx.rotate(-yaw);
  if (fuellung) { ctx.fillStyle = fuellung; ctx.fillRect(-w / 2, -h / 2, w, h); }
  if (linie) {
    ctx.strokeStyle = linie; ctx.lineWidth = 1;
    ctx.strokeRect(-w / 2, -h / 2, w, h);
  }
  ctx.restore();
}
function hsPoiZeichne(ctx, p, scale) {
  const cx = hsPx(p.x), cy = hsPy(p.y);
  const art = hsPoiArt(p);
  const sel = HS_S.sel && HS_S.sel.art === "namedPoi" && HS_S.sel.el === p;
  const hover = HS_S.poiHover === p;
  const r = p.kindName === "GEWAESSER" ? 11 : 10;
  if (sel || hover) {
    ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 2.5;
    ctx.beginPath(); ctx.arc(cx, cy, r + 4, 0, Math.PI * 2); ctx.stroke();
  }
  ctx.fillStyle = art.farbe; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.5;
  if (p.kindName === "BAHNUEBERGANG") {
    ctx.beginPath();
    ctx.moveTo(cx, cy - r); ctx.lineTo(cx + r, cy + r * 0.8);
    ctx.lineTo(cx - r, cy + r * 0.8); ctx.closePath();
    ctx.fill(); ctx.stroke();
  } else {
    ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  }
  ctx.fillStyle = p.kindName === "BAHNHOF" ? "#ffffff" : "#191510";
  ctx.textAlign = "center";
  ctx.font = "bold " + (art.glyph.length > 1 ? 9 : 11) + "px system-ui, sans-serif";
  ctx.fillText(art.glyph, cx, cy + (p.kindName === "BAHNUEBERGANG" ? 6 : 4));
  if (scale > 1.1 || sel || hover) {
    ctx.font = "11px system-ui, sans-serif";
    ctx.strokeStyle = "rgba(16,14,10,0.85)"; ctx.lineWidth = 3;
    const name = p.name || p.id || "";
    ctx.strokeText(name, cx, cy - r - 7);
    ctx.fillStyle = "#ece7d9";
    ctx.fillText(name, cx, cy - r - 7);
  }
  ctx.textAlign = "left";
}
function hsPoiChipsBauen() {
  const box = $("poiChips"); if (!box) return;
  const d = HS_S.daten;
  const pois = d && Array.isArray(d.namedPois) ? d.namedPois : [];
  box.textContent = "";
  const label = document.createElement("span");
  label.className = "klein";
  label.textContent = "Pass-3-Orte (" + pois.length + "):";
  box.appendChild(label);
  if (!pois.length) {
    const hint = document.createElement("span");
    hint.className = "klein";
    hint.textContent = d
      ? "keine in dieser Karte (Dorf-Fallback oder Datei vor Pass 3)"
      : "werden mit der Karte geladen …";
    box.appendChild(hint);
    return;
  }
  for (const p of pois) {
    const chip = document.createElement("button");
    chip.type = "button";
    chip.className = "poi-chip" + (hsPoiSichtbar(p) ? "" : " aus");
    chip.dataset.poiId = p.id || "";
    chip.title = (hsPoiArt(p).label) + " · X " + zahl(p.x) + " m · Y "
      + zahl(p.y) + " m · Abstand LAB " + zahl(Math.round(hsPoiDist(p) * 10) / 10) + " m";
    const punkt = document.createElement("span");
    punkt.className = "poi-punkt";
    punkt.style.background = hsPoiArt(p).farbe;
    const name = document.createElement("span");
    name.className = "poi-name";
    name.textContent = p.name || p.id || "Ort";
    chip.append(punkt, name);
    chip.addEventListener("click", () => {
      if (HS_S.poiAus.has(p.id)) HS_S.poiAus.delete(p.id);
      else HS_S.poiAus.add(p.id);
      chip.classList.toggle("aus", !hsPoiSichtbar(p));
      if (!hsPoiSichtbar(p) && HS_S.poiHover === p) hsTooltipVerstecke();
      hsZeichne();
    });
    box.appendChild(chip);
  }
}
function hsTooltipZeige(bild, p) {
  const el = $("hesepeTooltip");
  if (!el || !bild || !p || !hsCanvasEl) return;
  const art = hsPoiArt(p);
  const dist = p.distLabM != null ? +p.distLabM : hsPoiDist(p);
  el.innerHTML = "<b>" + esc(p.name || p.id || "Pass-3-Ort") + "</b> · "
    + esc(art.label) + "<br>X (" + zahl(Math.round((+p.x || 0) * 10) / 10)
    + " m, Y " + zahl(Math.round((+p.y || 0) * 10) / 10) + " m)"
    + "<br>Abstand vom LAB (0, 0): "
    + zahl(Math.round(dist * 10) / 10) + " m";
  el.hidden = false;
  HS_S.poiHover = p;
  const rect = hsCanvasEl.getBoundingClientRect();
  const cssX = bild.x * rect.width / Math.max(1, hsW());
  const cssY = bild.y * rect.height / Math.max(1, hsH());
  const tw = el.offsetWidth || 240;
  let left = cssX + 14;
  if (left + tw > rect.width - 4) left = Math.max(4, cssX - tw - 14);
  let top = cssY + 14;
  if (top + (el.offsetHeight || 70) > rect.height - 4) {
    top = Math.max(4, cssY - (el.offsetHeight || 70) - 14);
  }
  el.style.left = left + "px";
  el.style.top = top + "px";
}
function hsTooltipVerstecke() {
  const el = $("hesepeTooltip");
  if (el) el.hidden = true;
  HS_S.poiHover = null;
  HS_S.hover9 = null;
  HS_S.hover10 = null;
  HS_S.hover11 = null;
  HS_S.hover12 = null;
  HS_S.hover13 = null;
  HS_S.hover14 = null;
  HS_S.hover15 = null;
  HS_S.hover16 = null;
  HS_S.hover17 = null;
  HS_S.hover18 = null;
  HS_S.hover19 = null;
}
function hsBytesText(bytes) {
  const b = +bytes;
  if (!Number.isFinite(b) || b < 0) return "–";
  if (b >= 1048576) {
    return zahl(Math.round(b / 104857.6) / 10) + " MB";
  }
  if (b >= 1024) return zahl(Math.round(b / 102.4) / 10) + " KB";
  return zahl(b) + " B";
}
async function stLadeRelease() {
  const box = $("releaseHealth");
  try {
    const d = await stHoleJson("/api/release-health");
    HS_S.release = d;
    hsReleaseZeige();
  } catch (e) {
    if (box) {
      box.innerHTML = '<p class="zeile klein">Artefakt-Check nicht ladbar: '
        + esc(e.message || String(e)) + "</p>";
    }
  }
}
function hsReleaseZeige() {
  const box = $("releaseHealth"); if (!box) return;
  const d = HS_S.release;
  if (!d) {
    box.innerHTML = '<p class="zeile klein">Artefakt-Check wird geladen …</p>';
    return;
  }
  const liste = Array.isArray(d.artefakte) ? d.artefakte : [];
  const form = (a) => {
    const ok = !!a.vorhanden;
    const wert = ok ? hsBytesText(a.bytes) : "fehlt (Warnung)";
    const stand = ok && a.stand
      ? String(a.stand).replace("T", " ").replace("Z", " UTC")
      : "kein Zeitstempel";
    return '<div class="rel-form"><div class="rel-kopf">'
      + '<span class="rel-punkt ' + (ok ? "ok" : "fehlt") + '"></span>'
      + esc(a.name || a.datei || "?") + '</div><div class="rel-datei">'
      + esc(a.datei || "") + '</div><div class="rel-wert">' + esc(wert)
      + '</div><div class="rel-stand">' + esc(stand) + "</div></div>";
  };
  const isoText = d.iso_bytes != null
    ? "Aktuelle ISO: " + hsBytesText(d.iso_bytes) + " (" + zahl(d.iso_bytes)
      + " Bytes)"
    : "Aktuelle ISO: fehlt (Warnung)";
  const meilen = (Array.isArray(d.meilensteine) ? d.meilensteine : [])
    .map((m) => "<li>" + esc(String(m).replace(/\*\*/g, "")
      .replace(/`/g, "").slice(0, 320)) + "</li>").join("");
  const asStand = d.auftragsstand && d.auftragsstand.stand
    ? String(d.auftragsstand.stand).replace("T", " ").replace("Z", " UTC")
    : "";
  box.innerHTML = '<div class="rel-grid">' + liste.map(form).join("")
    + "</div>"
    + '<p class="zeile klein">' + esc(isoText) + " · Stand "
    + esc(d.zeit_utc ? String(d.zeit_utc).replace("T", " ")
      .replace("Z", " UTC") : "–")
    + ' <button type="button" id="btnReleaseReload">Check neu laden</button></p>'
    + (meilen
      ? '<p class="zeile klein"><b>Letzte Meilensteine</b> (Arbeitsprotokoll'
        + (asStand ? ", Stand " + esc(asStand) : "") + ")</p>"
        + '<ul class="rel-meilen">' + meilen + "</ul>"
      : "")
    + '<p class="zeile klein">' + esc(d.hinweis || "") + "</p>";
  const btn = $("btnReleaseReload");
  if (btn) btn.addEventListener("click", () => { stLadeRelease(); });
}
async function stLadeHesepe() {
  const statusEl = $("hesepeStatus");
  try {
    const d = await stHoleJson("/api/hesepe-map");
    HS_S.daten = d;
    const q = $("hesepeQuelle");
    if (q) {
      if (d.source === "hesepe_1to1") {
        q.textContent = "Quelle: Hesepe 1:1 (hesepe_1to1)";
        q.className = "badge live";
      } else {
        q.textContent = "Quelle: Dorf-Fallback (village_fallback)";
        q.className = "badge still";
      }
    }
    if (statusEl) {
      const m = d.meta || {};
      statusEl.textContent = (m.name || "Bramsche-Hesepe") + ": "
        + zahl(m.anzahl_gebaeude) + " Gebäude · "
        + zahl(m.anzahl_strassen) + " Straßen · "
        + zahl(m.anzahl_zonen) + " Zonen · "
        + zahl(m.anzahl_haltestellen) + " Haltestellen · "
        + zahl(m.anzahl_named_pois) + " Pass-3-Orte"
        + (m.pass ? " (Pass " + zahl(m.pass) + ")" : "")
        + (d.warnung ? " · Warnhinweis: " + d.warnung : "");
    }
    const b = hsBounds();
    HS_S.kamera = { x: stClamp(0, b[0], b[2]), y: stClamp(-32, b[1], b[3]) };
    HS_S.sel = null;
    hsPoiChipsBauen();
    hsEinpassen();
    hsInspektorFuellen();
  } catch (e) {
    if (statusEl) statusEl.textContent = "Karte nicht ladbar: " + e.message;
  }
  hsZeichne(); hsBudgetZeige(); hsTagesZeige();
}
function hsRechteck(e) {
  const x = hsPx(e.x - e.w / 2), y = hsPy(e.y + e.d / 2);
  return { x: x, y: y, w: Math.max(1, hsPx(e.x + e.w / 2) - x),
    h: Math.max(1, hsPy(e.y - e.d / 2) - y) };
}
function hsSektor(ctx, radiusM, fovGrad, winkelGrad, fuellung, linie) {
  if (radiusM <= 0) return;
  const cx = hsPx(HS_S.kamera.x), cy = hsPy(HS_S.kamera.y);
  const r = radiusM * HS_S.view.scale;
  const mitte = winkelGrad * Math.PI / 180 - Math.PI / 2;
  const halb = fovGrad * Math.PI / 180 / 2;
  ctx.beginPath(); ctx.moveTo(cx, cy);
  ctx.arc(cx, cy, r, mitte - halb, mitte + halb);
  ctx.closePath();
  if (fuellung) { ctx.fillStyle = fuellung; ctx.fill(); }
  if (linie) { ctx.strokeStyle = linie; ctx.lineWidth = 1.2; ctx.stroke(); }
}
function hsPunktAufLinie(punkte, anteil) {
  if (!punkte || punkte.length < 2) return null;
  let gesamt = 0; const laengen = [];
  for (let i = 1; i < punkte.length; i++) {
    const l = Math.hypot(punkte[i][0] - punkte[i - 1][0],
      punkte[i][1] - punkte[i - 1][1]);
    laengen.push(l); gesamt += l;
  }
  if (gesamt <= 0) return punkte[0];
  let ziel = stClamp(+anteil || 0, 0, 1) * gesamt;
  for (let i = 1; i < punkte.length; i++) {
    if (ziel <= laengen[i - 1]) {
      const t = laengen[i - 1] > 0 ? ziel / laengen[i - 1] : 0;
      return [punkte[i - 1][0] + (punkte[i][0] - punkte[i - 1][0]) * t,
        punkte[i - 1][1] + (punkte[i][1] - punkte[i - 1][1]) * t];
    }
    ziel -= laengen[i - 1];
  }
  return punkte[punkte.length - 1];
}
function hsZeichne() {
  if (!hsCanvasEl) return;
  const ctx = hsCanvasEl.getContext("2d");
  const W = hsW(), H = hsH(); const v = HS_S.view;
  const regl = hsRegler();
  const d = HS_S.daten;
  const gebaeude = (d && d.gebaeude) || [];
  HS_S.budget = hsBudgetRechne(gebaeude, HS_S.kamera, regl.sicht,
    regl.winkel, regl.fov, regl.lod);
  const klasseNachId = new Map(HS_S.budget.eintraege.map((e) => [e.id, e.klasse]));
  const phase = hsTagesPhase(HS_S.stunde);
  ctx.fillStyle = HS_S.wetter === "regen" ? "#1d2830"
    : (phase.phase === "Nacht" ? "#18202c"
      : (phase.phase === "Tag" ? "#26351f" : "#22301f"));
  ctx.fillRect(0, 0, W, H);
  const b = hsBounds();
  ctx.strokeStyle = "rgba(255,255,255,0.06)"; ctx.lineWidth = 1;
  ctx.beginPath();
  for (let gx = Math.ceil(b[0] / 10) * 10; gx <= b[2]; gx += 10) {
    ctx.moveTo(hsPx(gx), 0); ctx.lineTo(hsPx(gx), H);
  }
  for (let gy = Math.ceil(b[1] / 10) * 10; gy <= b[3]; gy += 10) {
    ctx.moveTo(0, hsPy(gy)); ctx.lineTo(W, hsPy(gy));
  }
  ctx.stroke();
  if (!d) {
    ctx.fillStyle = "#cfd8c2"; ctx.textAlign = "center";
    ctx.font = "16px system-ui, sans-serif";
    ctx.fillText("Karte wird geladen … (Studio-Knopf oben)", W / 2, H / 2);
    ctx.textAlign = "left";
    return;
  }
  if (hsEbene("chkEbeneZonen") && Array.isArray(d.zonen)) {
    for (const z of d.zonen) {
      const r = hsRechteck(z);
      ctx.fillStyle = hsRgbaCss(z.farbe, 0.13, [147, 164, 138]);
      ctx.fillRect(r.x, r.y, r.w, r.h);
      ctx.strokeStyle = hsRgbaCss(z.farbe, 0.6, [147, 164, 138]);
      ctx.lineWidth = 1.5; ctx.strokeRect(r.x, r.y, r.w, r.h);
      if (v.scale > 1.2 && z.name) {
        ctx.fillStyle = "rgba(236,231,217,0.9)";
        ctx.font = "bold 12px system-ui, sans-serif"; ctx.textAlign = "left";
        ctx.fillText(z.name, r.x + 6, r.y + 16);
      }
    }
  }
  if (hsEbene("chkEbeneHecken") && Array.isArray(d.hecken)) {
    for (const f of d.hecken) {
      hsGedrehteFlaeche(ctx, f, "rgba(46,94,42,0.85)", "rgba(140,220,120,0.55)");
    }
  }
  if (hsEbene("chkEbeneStichkanal")) {
    if (Array.isArray(d.kanalLinien)) {
      for (const s of d.kanalLinien) {
        hsSegmentZeichne(ctx, s, "rgba(63,150,200,0.8)",
          stClamp((+s.width || 14) * v.scale * 0.55, 2, 16));
      }
    }
    if (Array.isArray(d.stichkanal)) {
      for (const f of d.stichkanal) {
        hsGedrehteFlaeche(ctx, f, "rgba(72,165,215,0.55)",
          "rgba(170,225,255,0.65)");
      }
    }
  }
  if (hsEbene("chkEbeneStrassen") && Array.isArray(d.strassen)) {
    for (const s of d.strassen) {
      if (s.x1 != null && s.x2 != null) {
        // typ 8 = Wirtschaftswege, typ 6 = Kanallinien: eigene Ebenen.
        if (+s.typ === 8 || +s.typ === 6) continue;
        const bundes = +s.typ === 0 || +s.typ === 1;
        hsSegmentZeichne(ctx, s, bundes ? "#40443f" : "#353a36",
          stClamp((+s.width || 7) * v.scale * 0.55, 1, bundes ? 14 : 9));
        hsSegmentZeichne(ctx, s, "rgba(216,210,192,0.35)", 1);
        continue;
      }
      const r = hsRechteck(s);
      const gehweg = s.klasse === "gehweg"
        || String(s.id || "").startsWith("gehweg");
      ctx.fillStyle = gehweg ? "#454b42" : "#30342f";
      ctx.fillRect(r.x, r.y, r.w, r.h);
      ctx.strokeStyle = "#596058"; ctx.lineWidth = 1;
      ctx.strokeRect(r.x, r.y, r.w, r.h);
      if (v.scale > 3 && r.w > 84 && s.name && !gehweg) {
        ctx.fillStyle = "#d8d2c0"; ctx.textAlign = "center";
        ctx.font = "11px system-ui, sans-serif";
        ctx.fillText(s.name, r.x + r.w / 2, r.y + r.h / 2 + 4);
      }
    }
  }
  if (hsEbene("chkEbeneWirtschaftswege") && Array.isArray(d.wirtschaftswege)) {
    for (const s of d.wirtschaftswege) {
      if (s.x1 != null && s.x2 != null) {
        hsSegmentZeichne(ctx, s, "rgba(196,154,92,0.9)",
          stClamp((+s.width || 4) * v.scale * 0.55, 1, 7), [6, 4]);
      } else {
        const r = hsRechteck(s);
        ctx.fillStyle = "rgba(196,154,92,0.75)";
        ctx.fillRect(r.x, r.y, r.w, r.h);
      }
    }
  }
  const bahn = d.bahnlinie;
  if (hsEbene("chkEbeneBahn") && bahn && Array.isArray(bahn.punkte)
      && bahn.punkte.length >= 2) {
    const pts = bahn.punkte;
    const linienBreite = Math.max(2, Math.min(10, 1.6 * v.scale));
    ctx.lineJoin = "round"; ctx.lineCap = "round";
    ctx.beginPath();
    pts.forEach((p, i) => {
      if (i === 0) ctx.moveTo(hsPx(p[0]), hsPy(p[1]));
      else ctx.lineTo(hsPx(p[0]), hsPy(p[1]));
    });
    ctx.strokeStyle = "#151310"; ctx.lineWidth = linienBreite; ctx.stroke();
    ctx.strokeStyle = "rgba(210,200,180,0.5)"; ctx.lineWidth = 1;
    for (let i = 1; i < pts.length; i++) {
      const ax = hsPx(pts[i - 1][0]), ay = hsPy(pts[i - 1][1]);
      const bx = hsPx(pts[i][0]), by = hsPy(pts[i][1]);
      const segLen = Math.hypot(bx - ax, by - ay);
      if (segLen < 2) continue;
      const dxn = (bx - ax) / segLen, dyn = (by - ay) / segLen;
      const quer = Math.max(3, linienBreite * 0.75);
      for (let s = 5; s < segLen; s += Math.max(7, 5 * v.scale)) {
        const qx = ax + dxn * s, qy = ay + dyn * s;
        ctx.beginPath();
        ctx.moveTo(qx - dyn * quer / 2, qy + dxn * quer / 2);
        ctx.lineTo(qx + dyn * quer / 2, qy - dxn * quer / 2);
        ctx.stroke();
      }
    }
    ctx.beginPath();
    pts.forEach((p, i) => {
      if (i === 0) ctx.moveTo(hsPx(p[0]), hsPy(p[1]));
      else ctx.lineTo(hsPx(p[0]), hsPy(p[1]));
    });
    ctx.setLineDash([6, 6]);
    ctx.strokeStyle = "rgba(255,255,255,0.35)"; ctx.lineWidth = 1; ctx.stroke();
    ctx.setLineDash([]);
    const zug = hsZugStand(Math.round(HS_S.stunde * 60));
    const pz = hsPunktAufLinie(pts, zug.anteil);
    if (pz) {
      const zx = hsPx(pz[0]), zy = hsPy(pz[1]);
      ctx.fillStyle = "#ffd76b"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.5;
      ctx.beginPath(); ctx.arc(zx, zy, 7, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#ffd76b"; ctx.textAlign = "center";
      ctx.font = "bold 11px system-ui, sans-serif";
      ctx.fillText("Zug", zx, zy - 12);
    }
    if (bahn.name && v.scale > 1) {
      const mid = pts[Math.floor(pts.length / 2)];
      ctx.fillStyle = "rgba(236,231,217,0.85)"; ctx.textAlign = "center";
      ctx.font = "11px system-ui, sans-serif";
      ctx.fillText(bahn.name, hsPx(mid[0]), hsPy(mid[1]) - 10);
    }
  }
  if (hsEbene("chkEbeneKegel")) {
    const gr = HS_S.budget.grenzen;
    hsSektor(ctx, gr.fern, regl.fov, regl.winkel,
      "rgba(77,163,255,0.13)", "rgba(77,163,255,0.55)");
    hsSektor(ctx, gr.mittel, regl.fov, regl.winkel,
      "rgba(255,213,107,0.16)", "rgba(255,213,107,0.5)");
    hsSektor(ctx, gr.nahe, regl.fov, regl.winkel,
      "rgba(93,255,140,0.20)", "rgba(93,255,140,0.6)");
  }
  if (hsEbene("chkEbeneGebaeude")) {
    const lodRahmen = { nahe: "#5dff8c", mittel: "#ffd76b", fern: "#4da3ff" };
    for (const g of gebaeude) {
      const r = hsRechteck(g);
      ctx.fillStyle = hsFarbeCss(g.farbe, "#c8bfa5");
      ctx.fillRect(r.x, r.y, r.w, r.h);
      const sel = HS_S.sel && HS_S.sel.art === "gebaeude"
        && HS_S.sel.el === g;
      if (sel) {
        ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 3;
      } else if (hsEbene("chkEbeneKegel")
          && lodRahmen[klasseNachId.get(g.id)]) {
        ctx.strokeStyle = lodRahmen[klasseNachId.get(g.id)]; ctx.lineWidth = 2;
      } else {
        ctx.strokeStyle = "rgba(0,0,0,0.4)"; ctx.lineWidth = 1;
      }
      ctx.strokeRect(r.x, r.y, r.w, r.h);
      if ((v.scale >= 3 || sel) && g.name) {
        ctx.fillStyle = "rgba(20,18,12,0.88)"; ctx.textAlign = "center";
        ctx.font = "11px system-ui, sans-serif";
        ctx.fillText(g.name, r.x + r.w / 2, r.y + r.h / 2 + 4);
      }
    }
  }
  if (hsEbene("chkEbeneHaltestellen") && Array.isArray(d.haltestellen)) {
    for (const h of d.haltestellen) {
      const cx = hsPx(h.x), cy = hsPy(h.y);
      const sel = HS_S.sel && HS_S.sel.art === "haltestelle"
        && HS_S.sel.el === h;
      if (sel) {
        ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 3;
        ctx.beginPath(); ctx.arc(cx, cy, 13, 0, Math.PI * 2); ctx.stroke();
      }
      ctx.fillStyle = h.typ === "bahn" ? "#4da3ff" : "#ffd76b";
      ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.5;
      ctx.beginPath(); ctx.arc(cx, cy, 9, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
      ctx.fillStyle = h.typ === "bahn" ? "#ffffff" : "#191510";
      ctx.textAlign = "center";
      ctx.font = "bold 10px system-ui, sans-serif";
      ctx.fillText(h.typ === "bahn" ? "B" : "H", cx, cy + 3.5);
    }
  }
  if (hsEbene("chkEbeneBusStops") || hsEbene("chkEbeneBulli")) {
    if (hsEbene("chkEbeneBulli")) {
      for (const job of HS9_BULLI) hsBulliZeichne(ctx, job, v.scale);
    }
    if (hsEbene("chkEbeneBusStops")) {
      for (const s of HS9_BUS) hsBusStopZeichne(ctx, s, v.scale);
    }
  }
  if (Array.isArray(d.namedPois)) {
    for (const p of d.namedPois) {
      if (!hsPoiSichtbar(p)) continue;
      hsPoiZeichne(ctx, p, v.scale);
    }
  }
  if (phase.dunkel > 0) {
    ctx.fillStyle = "rgba(6,10,28," + (phase.dunkel * 0.38).toFixed(2) + ")";
    ctx.fillRect(0, 0, W, H);
  }
  if (HS_S.wetter === "bewoelkt") {
    ctx.fillStyle = "rgba(120,130,140,0.10)"; ctx.fillRect(0, 0, W, H);
  }
  if (HS_S.wetter === "regen") {
    ctx.strokeStyle = "rgba(170,205,255,0.45)"; ctx.lineWidth = 1;
    ctx.beginPath();
    for (let i = 0; i < 70; i++) {
      const f1 = Math.abs(Math.sin(i * 127.1 + 311.7) * 43758.5453) % 1;
      const f2 = Math.abs(Math.sin(i * 269.5 + 183.3) * 28001.8384) % 1;
      const rx = f1 * W, ry = f2 * H;
      ctx.moveTo(rx, ry); ctx.lineTo(rx - 4, ry + 13);
    }
    ctx.stroke();
  }
  // Studio v10 ueber der Daemmerung: Landleben, Entdeckungskreise, Lampen.
  if (hsEbene("chkEbeneRural")) hsRuralZeichne(ctx, v.scale);
  if (hsEbene("chkEbeneEntdeckung")) {
    for (const p of HS10_ORTE) hsEntdeckungZeichne(ctx, p, v.scale);
  }
  if (hsEbene("chkEbeneLampen")) {
    for (const l of HS10_LAMPEN) hsLampeZeichne(ctx, l, v.scale);
  }
  // Studio v11 ueber der Daemmerung: Bus-Haeuschen, Leitplanken, Uhr.
  if (hsEbene("chkEbeneBushaeuschen")) {
    for (const h of HS11_HAEUSCHEN) hs11BushaeuschenZeichne(ctx, h, v.scale);
  }
  if (hsEbene("chkEbeneLeitplanken")) hs11LeitplankenZeichne(ctx, v.scale);
  if (hsEbene("chkEbeneBahnuebergang")) hs11BahnZeichne(ctx, v.scale, d);
  // Studio v12 ueber der v11-Ebene: Dorfleben/Hoefe, Sport/Feuerwehr/Park.
  if (hsEbene("chkEbeneDorfleben")) hs12DorflebenZeichne(ctx, v.scale);
  if (hsEbene("chkEbeneSportpark")) hs12SportparkZeichne(ctx, v.scale);
  // Studio v13 ueber der v12-Ebene: Umland & Gewerbe.
  if (hsEbene("chkEbeneUmland")) hs13UmlandZeichne(ctx, v.scale);
  // Studio v14 ueber der v13-Ebene: Schleuse, Torhaus & Dorfhandwerk.
  if (hsEbene("chkEbeneSchleuse")) hs14SchleuseZeichne(ctx, v.scale);
  // Studio v15 ueber der v14-Ebene: Bahnhof, Dorfkern & Wahrzeichen.
  if (hsEbene("chkEbeneWahrzeichen")) hs15WahrzeichenZeichne(ctx, v.scale);
  // Studio v16 ueber der v15-Ebene: Maibaum, Trafoturm & Umland II.
  if (hsEbene("chkEbeneUmland2")) hs16Umland2Zeichne(ctx, v.scale);
  // Studio v17 ueber der v16-Ebene: Meilenstein 50 (P49-P50).
  if (hsEbene("chkEbeneMeilenstein")) hs17MeilensteinZeichne(ctx, v.scale);
  // Studio v18 ueber der v17-Ebene: Kirchhof, Kanalblick,
  // Wochenmarkt & Bahnhof-Bahnsteig (P51-P54).
  if (hsEbene("chkEbeneParitaet54")) hs18ParitaetZeichne(ctx, v.scale);
  // Studio v19 ueber der v18-Ebene: Sportpark, Bootshaus,
  // Friedhof, Uebungshof, Dorfgasthof & 60-Pfeiler-Obelisk
  // (P55-P60).
  if (hsEbene("chkEbeneParitaet60")) hs19ParitaetZeichne(ctx, v.scale);
  const camX = hsPx(HS_S.kamera.x), camY = hsPy(HS_S.kamera.y);
  const richtRad = regl.winkel * Math.PI / 180;
  ctx.strokeStyle = "#ffd76b"; ctx.lineWidth = 2;
  ctx.beginPath(); ctx.moveTo(camX, camY);
  ctx.lineTo(camX + Math.sin(richtRad) * 26, camY - Math.cos(richtRad) * 26);
  ctx.stroke();
  ctx.fillStyle = "#ffd76b"; ctx.strokeStyle = "#191510"; ctx.lineWidth = 1.5;
  ctx.beginPath(); ctx.arc(camX, camY, 7, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
  ctx.fillStyle = "#ffd76b"; ctx.textAlign = "center";
  ctx.font = "bold 11px system-ui, sans-serif";
  ctx.fillText("Kamera", camX, camY - 12);
  ctx.textAlign = "left";
}
function hsBudgetZeige() {
  const el = $("hesepeBudget"); if (!el) return;
  const b = HS_S.budget;
  if (!b) { el.textContent = "Karte laden, dann rechnet das Labor …"; return; }
  const stufeText = b.stufe === "im-ziel" ? "Im Ziel: 2800 Tri / 50 FPS"
    : b.stufe === "teuer" ? "Teuer: über 2800 Tri" : "Drüber: deutlich über 2800 Tri";
  const stufeKlasse = b.stufe === "im-ziel" ? "badge live"
    : b.stufe === "teuer" ? "badge still" : "badge fehlt";
  const v12Boxen = (hsEbene("chkEbeneDorfleben")
      ? HS12_DORFLEBEN_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0)
    + (hsEbene("chkEbeneSportpark")
      ? HS12_SPORTPARK_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0);
  const v13Boxen = hsEbene("chkEbeneUmland")
      ? HS13_UMLAND_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0;
  const v14Boxen = hsEbene("chkEbeneSchleuse")
      ? HS14_SCHLEUSE_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0;
  const v15Boxen = hsEbene("chkEbeneWahrzeichen")
      ? HS15_WAHRZEICHEN_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0;
  const v16Boxen = hsEbene("chkEbeneUmland2")
      ? HS16_UMLAND2_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0;
  const v17Boxen = hsEbene("chkEbeneMeilenstein")
      ? HS17_MEILENSTEIN_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0;
  const v18Boxen = hsEbene("chkEbeneParitaet54")
      ? HS18_PARITAET_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0;
  const v19Boxen = hsEbene("chkEbeneParitaet60")
      ? HS19_PARITAET_LISTE.reduce((s, e) => s + (+e.boxen || 0), 0) : 0;
  const zeile = (klasse, label, farbe) =>
    '<div class="hesepe-budget-zeile"><span><span class="hs-punkt" style="background:'
    + farbe + '"></span>' + label + '</span><b>' + zahl(b[klasse].geb)
    + " Geb. · " + zahl(b[klasse].tri) + " Tri</b></div>";
  el.innerHTML =
    zeile("nahe", "Nah (grün)", "#5dff8c")
    + zeile("mittel", "Mittel (gelb)", "#ffd76b")
    + zeile("fern", "Fern (blau)", "#4da3ff")
    + '<div class="hesepe-budget-zeile"><span>Gesamt sichtbar</span><b>'
    + zahl(b.sichtbar) + " Geb. · " + zahl(b.gesamtTri) + " Tri</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Auslastung von 2800 Tri</span><b>'
    + zahl(b.auslastung) + " %</b></div>"
    + '<div class="hesepe-budget-zeile"><span>FPS-Schätzung (Ziel 50)</span><b>ca. '
    + zahl(b.fps) + " FPS</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Studio-v12-Layer (Boxen aktiv)</span><b>'
    + zahl(v12Boxen) + " Boxen</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Studio-v13-Layer Umland &amp; Gewerbe (Boxen aktiv)</span><b>'
    + zahl(v13Boxen) + " Boxen</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Studio-v14-Layer Schleuse, Torhaus &amp; Dorfhandwerk (P29-P33) (Boxen aktiv)</span><b>'
    + zahl(v14Boxen) + " Boxen</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Studio-v15-Layer Bahnhof, Dorfkern &amp; Wahrzeichen (P34-P42) (Boxen aktiv)</span><b>'
    + zahl(v15Boxen) + " Boxen</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Studio-v16-Layer Maibaum, Trafoturm &amp; Umland II (P43-P48) (Boxen aktiv)</span><b>'
    + zahl(v16Boxen) + " Boxen</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Studio-v17-Layer Meilenstein 50: Brunnenhaus, E-Ladepark &amp; Sportheim (P49-P50) (Boxen aktiv)</span><b>'
    + zahl(v17Boxen) + " Boxen</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Studio-v18-Layer Kirchhof, Kanalblick, Wochenmarkt &amp; Bahnhof-Bahnsteig (P51-P54) (Boxen aktiv)</span><b>'
    + zahl(v18Boxen) + " Boxen</b></div>"
    + '<div class="hesepe-budget-zeile"><span>Studio-v19-Layer Sportpark, Bootshaus, Friedhof, Übungshof, Dorfgasthof &amp; 60-Pfeiler-Obelisk (P55-P60) (Boxen aktiv)</span><b>'
    + zahl(v19Boxen) + " Boxen</b></div>"
    + '<p style="margin:8px 0 0"><span class="' + stufeKlasse + '">'
    + stufeText + "</span></p>";
}
function hsZonenNameFuer(el, x, y) {
  const d = HS_S.daten;
  if (!d || !Array.isArray(d.zonen)) return "–";
  if (el && el.zoneId != null) {
    const z = d.zonen.find((z2) => String(z2.id) === String(el.zoneId));
    return z ? z.name : String(el.zoneId);
  }
  if (el && el.zone) {
    const z = d.zonen.find((z2) => z2.id === el.zone);
    return z ? z.name : String(el.zone);
  }
  const z = d.zonen.find((z2) => Math.abs(x - z2.x) <= z2.w / 2
    && Math.abs(y - z2.y) <= z2.d / 2);
  return z ? z.name : "–";
}
function hsInspektorFuellen() {
  const box = $("hesepeInspektor"); const titel = $("hesepeInspTitel");
  if (!box) return;
  const sel = HS_S.sel;
  if (!sel) {
    if (titel) titel.textContent = "Karten-Inspektor";
    box.innerHTML = '<p class="zeile klein">Gebäude, Straße, Zone, '
      + "Haltestelle, Pass-3-Ort, 1:1-Bus-Haltestelle (6), "
      + "Bulli-Auftragsroute (6), Entdeckungsort (8), "
      + "Stichkanal-/Traktor-Route, Nachtlaterne (28), Bus-Häuschen (6), "
      + "Leitplanke/Pfosten, Kurven-Tafel, Bahnübergang, Kirchturm-Uhr, "
      + "Scheune/Silo, Strohballen, Anleger/Signal, Biergarten, "
      + "Bolzplatz, Feuerwehr, Spielplatz, Pavillon, Litfaßsäule, "
      + "Windmühle, Sägewerk, Kleingarten, Obstwiese, Gewerbe-Hub, "
      + "Lärmschutzwand, Kapelle, Maibaum, Trafoturm, Funkturm, "
      + "Bücherzelle, Dorfladen-Ausleger, Spatial-Turbo, Brunnenhaus, "
      + "Mosterei, E-Bike-Ladestation, Rankpergole, Sportheim-Pergola, "
      + "Schnellladesäule, Flurkreuz, Digital-Busstele, Sportheim-Kiosk, "
      + "Tennisplatz, Calisthenics, Kanu-Bootshaus, Einstiegssteg, "
      + "Anglersteg, Friedhofs-Sandsteintor, Holz-Glockenturm, Zypressen, "
      + "Feuerwehr-Steigerturm, Sirenenmast, Hydranten-Insel, "
      + "Dorfgasthof-Grillpavillon, Boule-Bahn, Dorf-Backhaus, "
      + "Windschöpfwerk, Dorf-Uhr-Obelisk (60-Pfeiler-Meilenstein) oder "
      + "Klinker-Busunterstand in der Karte "
      + "anklicken – Name, Zone, Koordinate, Größe, Fahrpreis oder "
      + "Routen-Details stehen dann hier.</p>";
    return;
  }
  const el = sel.el;
  const artText = { gebaeude: "Gebäude", strasse: "Straße", zone: "Zone",
    haltestelle: "Haltestelle", namedPoi: "Pass-3-Ort", busStop: "Bus-Haltestelle (6)", bulliJob: "Bulli-Auftrag (6)", entdeckung: "Entdeckungsort (8)", ruralRoute: "Stichkanal & Traktor", nachtlampe: "Nachtlaterne (28)", bushaeuschen: "Bus-Häuschen (6)", leitplanke: "Leitplanke & Pfosten", kurventafel: "Kurven-Tafel (6)", bahnuebergang: "Bahnübergang & Uhr", kirchturmuhr: "Kirchturm-Uhr", scheune: "Klinker-Scheune", silo: "Getreidesilo", strohballen: "Strohballen-Feld", anleger: "Stichkanal-Anleger", signal: "Bahnhof-Signal", biergarten: "Dorf-Biergarten", bolzplatz: "Bolzplatz & Flutlicht", feuerwehr: "Feuerwehr Hesepe", spielplatz: "Spielplatz", pavillon: "Park-Pavillon", litfasssaeule: "Litfaßsäule", windmuehle: "Historische Windmühle",
    saegewerk: "Sägewerk", kleingarten: "Kleingarten",
    obstwiese: "Obstwiese", gewerbehub: "Gewerbe-Hub",
    laermschutz: "B68-Lärmschutzwand", kapelle: "Kirchhof-Kapelle" }[sel.art] || sel.art;
  if (titel) titel.textContent = artText + ": " + (el.name || el.id || "–");
  const zeilen = [];
  const add = (label, wert) => zeilen.push('<div class="hs-zeile">'
    + '<span class="hs-label">' + label + "</span><b>"
    + esc(wert == null || wert === "" ? "–" : wert) + "</b></div>");
  add("Name", el.name);
  add("Kennung", el.id);
  if (sel.art === "gebaeude") {
    add("Typ / Rolle", [el.typ, el.rolle].filter(Boolean).join(" · "));
  }
  if (sel.art === "haltestelle") {
    add("Art", el.typ === "bahn" ? "Bahn-Haltestelle" : "Bus-Haltestelle");
    if (el.linie) add("Linie", el.linie);
  }
  if (sel.art === "strasse") add("Klasse", el.klasse || el.typ || "Straße");
  if (sel.art === "namedPoi") {
    add("Art", hsPoiArt(el).label
      + (el.kindName ? " (" + el.kindName + ")" : ""));
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (sel.art === "busStop") {
    add("Art", "Bus-Haltestelle (1:1, 6er-Netz)");
    add("Fahrpreis", zahl(HS9_FARE) + " EUR je Fahrt");
    add("Gratis", "ab Ruf " + zahl(HS9_FREE_RUF) + " oder Tag "
      + zahl(HS9_FREE_DAY) + " (Stammkarte)");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (sel.art === "bulliJob") {
    add("Art", "Bulli-Auftrag (Open World)");
    if (el.code) add("Kennung im Spiel", el.code);
    add("Route", hsJobRoute9(el));
    add("Distanz", zahl(hsJobDistanz9(el)) + " m (Luftlinie je Teilstrecke)");
    add("Basis-Lohn", zahl(el.baseEUR) + " EUR");
    add("Ruf", "+" + zahl(el.baseRuf));
    add("Zeitlimit", zahl(el.timeLimitSec) + " s (nur im Bulli)");
    if (el.pickup) add("Start", (el.pickup.label || "?") + " · X "
      + zahl(el.pickup.x) + " m · Y " + zahl(el.pickup.y) + " m");
    if (el.mid) add("Mittelstation", (el.mid.label || "?") + " · X "
      + zahl(el.mid.x) + " m · Y " + zahl(el.mid.y) + " m");
    if (el.drop) add("Ziel", (el.drop.label || "?") + " · X "
      + zahl(el.drop.x) + " m · Y " + zahl(el.drop.y) + " m");
  }
  if (sel.art === "entdeckung") {
    add("Art", "Entdeckungsort (1:1-Welt)");
    add("Entdeckungskreis", zahl(el.radius) + " m um den Ort");
    add("Belohnung", "+" + zahl(HS10_ENTD_EUR) + " EUR");
    add("Komplettbonus", "+" + zahl(HS10_ENTD_KOMPLETT_EUR) + " EUR, wenn alle 8 entdeckt sind ("
      + zahl(HS10_ENTD_GESAMT_EUR) + " EUR gesamt)");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (sel.art === "ruralRoute") {
    const istKanal = el.id === HS10_KANAL_EL.id;
    add("Art", istKanal ? "Binnenschiff auf dem Stichkanal (Osten)"
      : "Niedersachsen-Traktor, Wirtschaftsring (Westen/Norden)");
    add("Geschwindigkeit", zahl(el.speed) + " m/s");
    add("Streckenlänge", zahl(Math.round(el.laengeM)) + " m"
      + (istKanal ? " (Hauptstamm Nord nach Süd, Pendelverkehr)"
        : " (geschlossene Schleife, 13 Wegpunkte)"));
  }
  if (sel.art === "nachtlampe") {
    add("Art", "Abend-/Nacht-Straßenlaterne (Warmgold)");
    if (el.bereich) add("Bereich", el.bereich);
    add("Leuchtfarbe", "255, 206, 118 (Warmgold)");
    add("Leuchtkopfhöhe", "5,6 m über dem Boden");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (sel.art === "bushaeuschen") {
    add("Art", "Glasdach-Bushäuschen mit H-Schild (1:1-Haltestelle)");
    add("Standort", el.name || el.id);
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (sel.art === "leitplanke") {
    const istPfosten11 = el.art === "leitpfosten";
    add("Art", istPfosten11
      ? "Leitpfosten-Reihe Im Rehhagen"
      : "Leitplanke an der B68-Brücke (B68/B218)");
    add("Länge", zahl(Math.round(hs10LinienLaenge(el.punkte || [], false))) + " m");
    add("Stützpunkte", zahl((el.punkte || []).length) + " Punkte (1:1-Karte)");
  }
  if (sel.art === "kurventafel") {
    add("Art", "Kurvenwarntafel an der B68-Kurve");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (sel.art === "bahnuebergang") {
    add("Art", "RB18-Bahnübergang Bahnhofstraße (Bramsche-Hesepe)");
    if (el.linie) add("Linie", el.linie);
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (sel.art === "kirchturmuhr") {
    add("Art", "St.-Martin-Kirchturm mit Turmuhr");
    add("Uhrzeit (Karte)", hsUhrzeitText(HS_S.stunde * 60) + " Uhr");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (hs12ArtOk(sel.art)) {
    add("Art", (el.typ || sel.art) + " (Studio v12)");
    if (el.beschreibung) add("Beschreibung", el.beschreibung);
    add("Box-Budget", zahl(el.boxen || 0) + " Boxen (aktiver Layer)");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (hs13ArtOk(sel.art)) {
    add("Art", (el.typ || sel.art) + " (Studio v13)");
    if (el.beschreibung) add("Beschreibung", el.beschreibung);
    add("Box-Budget", zahl(el.boxen || 0) + " Boxen (aktiver Layer)");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (hs15ArtOk(sel.art)) {
    add("Art", (el.typ || sel.art) + " (Studio v15)");
    if (el.beschreibung) add("Beschreibung", el.beschreibung);
    add("Box-Budget", zahl(el.boxen || 0) + " Boxen (aktiver Layer)");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (hs14ArtOk(sel.art)) {
    add("Art", (el.typ || sel.art) + " (Studio v14)");
    if (el.beschreibung) add("Beschreibung", el.beschreibung);
    add("Box-Budget", zahl(el.boxen || 0) + " Boxen (aktiver Layer)");
    add("Abstand vom LAB (0, 0)",
      zahl(Math.round(hsPoiDist(el) * 10) / 10) + " m");
  }
  if (sel.art === "zone") add("Zonen-Typ", el.typ || "Zone");
  add("Zone", hsZonenNameFuer(el, +el.x || 0, +el.y || 0));
  add("Koordinate", "X " + zahl(el.x) + " m · Y " + zahl(el.y) + " m");
  if (sel.art !== "namedPoi" && sel.art !== "busStop" && sel.art !== "bulliJob"
      && el.w != null && el.d != null) {
    add("Größe", zahl(el.w) + " × " + zahl(el.d) + " m (Grundfläche "
      + zahl(Math.round((+el.w || 0) * (+el.d || 0))) + " m²)");
  }
  if (el.ansprechperson) add("Ansprechperson", el.ansprechperson);
  if (sel.art === "gebaeude" && HS_S.budget) {
    const e2 = HS_S.budget.eintraege.find((e3) => e3.id === el.id);
    if (e2) {
      const lodName = { nahe: "Nah", mittel: "Mittel", fern: "Fern" }[e2.klasse];
      add("Sichtkegel", e2.klasse === "raus"
        ? "außerhalb (Sichtweite oder Kegel)"
        : lodName + " · " + zahl(e2.dist) + " m · " + zahl(e2.tri) + " Tri");
    }
  }
  box.innerHTML = zeilen.join("");
}
function hsUhrzeitText(minuten) {
  const m = ((Math.round(+minuten || 0) % 1440) + 1440) % 1440;
  return String(Math.floor(m / 60)).padStart(2, "0") + ":"
    + String(m % 60).padStart(2, "0");
}
const HS_STIMMUNG = {
  "Nacht": "Die Nacht liegt still über Bramsche-Hesepe: nur Hof- und "
    + "Straßenlicht, die Zonen wirken dunkel und leer.",
  "Morgengrauen": "Morgengrauen: Der Tag beginnt, erste Fenster leuchten "
    + "und die Bahnstrecke wacht auf.",
  "Morgen": "Morgenstimmung: Hesepe ist wach – Nahversorger und Bank "
    + "öffnen, an den Haltestellen wartet man auf den Bus.",
  "Tag": "Am Tag ist volles Leben in Dorfzentrum und an der Hauptstraße, "
    + "Schulhof und Bahnhof sind belebt.",
  "Abend": "Am Abend klingt das Dorf ab: Tankstelle und Nahversorger "
    + "laufen noch, die Wohnhäuser leuchten.",
  "Dämmerung": "Dämmerung: letztes Tageslicht im Westen, die Nacht "
    + "legt sich langsam über die Zonen."
};
function hsTagesZeige() {
  const phase = hsTagesPhase(HS_S.stunde);
  const uhrText = hsUhrzeitText(HS_S.stunde * 60);
  const uhr = $("hesepeUhrzeitWert");
  if (uhr) uhr.textContent = uhrText;
  const marker = $("hesepeTagesMarker");
  if (marker) marker.style.left = (HS_S.stunde / 24 * 100) + "%";
  const stEl = $("hesepeStimmung");
  if (stEl) {
    const wetterText = HS_S.wetter === "regen"
      ? " Regen: nasse Straßen, dichte Wolken, die Zonen wirken grau und gedämpft."
      : HS_S.wetter === "bewoelkt"
        ? " Bewölkt: weiches, flaches Licht ohne harte Schatten."
        : " Klar: Luft und Farben sind frisch.";
    stEl.textContent = phase.phase + " um " + uhrText + " Uhr. "
      + (HS_STIMMUNG[phase.phase] || "") + wetterText;
  }
  const vk = $("hesepeVerkehr");
  if (vk) {
    const minuten = Math.round(HS_S.stunde * 60);
    const bus = hsNaechsteAbfahrt(minuten, 15);
    const zug = hsZugStand(minuten);
    const d = HS_S.daten;
    const busNamen = d && Array.isArray(d.haltestellen)
      ? d.haltestellen.filter((h) => h.typ !== "bahn")
          .map((h) => h.name).join(", ") : "";
    vk.textContent = "Verkehr: Bus alle 15 min – nächste Abfahrt "
      + hsUhrzeitText(bus.zielMinuten) + " Uhr (in " + zahl(bus.minutenBis)
      + " min)" + (busNamen ? " ab " + busNamen : "")
      + ". Zug " + zug.richtungText + ": "
      + zahl(Math.round(zug.anteil * 100)) + " % der Strecke, Endbahnhof in ca. "
      + zahl(zug.minutenBisEndstation) + " min.";
  }
  const kk = $("hesepeKameraKoord");
  if (kk) {
    kk.textContent = "Kamera: X "
      + zahl(Math.round(HS_S.kamera.x * 10) / 10) + " m · Y "
      + zahl(Math.round(HS_S.kamera.y * 10) / 10) + " m";
  }
}
function hsAktualisiereAlles() {
  hsZeichne(); hsBudgetZeige(); hsTagesZeige();
  if (HS_S.sel) hsInspektorFuellen();
}
function hsTrefferAn(w, bild) {
  const d = HS_S.daten; if (!d) return null;
  const inRechteck = (e) => Math.abs(w.x - e.x) <= e.w / 2
    && Math.abs(w.y - e.y) <= e.d / 2;
  // Studio v11: Bus-Haeuschen (Glasdach) vor den H-Schildern pruefen.
  if (bild && hsEbene("chkEbeneBushaeuschen")) {
    for (const h of HS11_HAEUSCHEN) {
      if (Math.hypot(bild.x - hsPx(h.x), bild.y - hsPy(h.y)) <= 15) {
        return { art: "bushaeuschen", el: h };
      }
    }
  }
  // Studio v9 zuerst: die echten 1:1-Bus-Schilder sind die genaueren
  // Ziele (der Pass-3-Halt LAB liegt nur ~14 px daneben).
  if (bild && hsEbene("chkEbeneBusStops")) {
    for (const s of HS9_BUS) {
      if (Math.hypot(bild.x - hsPx(s.x), bild.y - hsPy(s.y)) <= 18) {
        return { art: "busStop", el: s };
      }
    }
  }
  // Studio v10: Entdeckungskreise (Welt-Radius), Landleben-Linien, Lampen.
  if (hsEbene("chkEbeneEntdeckung")) {
    for (const p of HS10_ORTE) {
      if (Math.hypot(w.x - p.x, w.y - p.y) <= (+p.radius || 0)) {
        return { art: "entdeckung", el: p };
      }
    }
  }
  if (bild && hsEbene("chkEbeneRural")) {
    for (let i = 1; i < HS10_KANAL.length; i++) {
      const a = HS10_KANAL[i - 1], b = HS10_KANAL[i];
      if (hsPunktSegment9(bild, hsPx(a[0]), hsPy(a[1]),
          hsPx(b[0]), hsPy(b[1])) <= 10) {
        return { art: "ruralRoute", el: HS10_KANAL_EL };
      }
    }
    for (let i = 0; i < HS10_RING.length; i++) {
      const a = HS10_RING[i], b = HS10_RING[(i + 1) % HS10_RING.length];
      if (hsPunktSegment9(bild, hsPx(a[0]), hsPy(a[1]),
          hsPx(b[0]), hsPy(b[1])) <= 10) {
        return { art: "ruralRoute", el: HS10_RING_EL };
      }
    }
  }
  if (bild && hsEbene("chkEbeneLampen")) {
    for (const l of HS10_LAMPEN) {
      if (Math.hypot(bild.x - hsPx(l.x), bild.y - hsPy(l.y)) <= 9) {
        return { art: "nachtlampe", el: l };
      }
    }
  }
  // Studio v11: Leitplanken-Linien, Kurven-Tafeln, Bahnuebergang, Uhr.
  if (bild && hsEbene("chkEbeneLeitplanken")) {
    for (const l of HS11_LEITPLANKEN_LISTE) {
      for (let i = 1; i < l.punkte.length; i++) {
        const a = l.punkte[i - 1], b = l.punkte[i];
        if (hsPunktSegment9(bild, hsPx(a[0]), hsPy(a[1]),
            hsPx(b[0]), hsPy(b[1])) <= 9) {
          return { art: "leitplanke", el: Object.assign({
            x: l.punkte[0][0], y: l.punkte[0][1]}, l) };
        }
      }
    }
    for (const tf of HS11_TAFELN) {
      if (Math.hypot(bild.x - hsPx(tf.x), bild.y - hsPy(tf.y)) <= 11) {
        return { art: "kurventafel", el: tf };
      }
    }
  }
  if (bild && hsEbene("chkEbeneBahnuebergang")) {
    const bp11 = hs11BahnPos(d);
    if (Math.hypot(bild.x - hsPx(bp11.x), bild.y - hsPy(bp11.y)) <= 14) {
      return { art: "bahnuebergang",
        el: Object.assign({}, HS11_BAHN_FALLBACK, bp11) };
    }
    if (Math.hypot(bild.x - hsPx(HS11_UHR.x),
        bild.y - hsPy(HS11_UHR.y)) <= 14) {
      return { art: "kirchturmuhr", el: HS11_UHR };
    }
  }
  // Studio v12: Dorfleben/Hoefe und Sport/Feuerwehr/Park.
  if (bild && hsEbene("chkEbeneDorfleben")) {
    for (const el of HS12_DORFLEBEN_LISTE) {
      const r = el.typ === "biergarten" ? 18
        : (el.typ === "signal" ? 12 : 15);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  if (bild && hsEbene("chkEbeneSportpark")) {
    for (const el of HS12_SPORTPARK_LISTE) {
      const r = el.typ === "bolzplatz" ? 20
        : (el.typ === "litfasssaeule" ? 11 : 15);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  // Studio v13: Umland & Gewerbe (Windmuehle, Saegewerk, Kleingaerten,
  // Obstwiese, Gewerbe-Hub, B68-Laermschutzwaende, Kirchhof-Kapelle).
  if (bild && hsEbene("chkEbeneUmland")) {
    for (const el of HS13_UMLAND_LISTE) {
      const r = el.typ === "windmuehle" || el.typ === "gewerbehub" ? 20
        : (el.typ === "laermschutz" ? 16 : 14);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  // Studio v14: Schleuse, Torhaus & Dorfhandwerk (P29-P33).
  if (bild && hsEbene("chkEbeneSchleuse")) {
    for (const el of HS14_SCHLEUSE_LISTE) {
      const r = el.typ === "torhaus" || el.typ === "schleuse"
        || el.typ === "oberlichter" || el.typ === "hallenarchitektur" ? 20
        : (el.typ === "holzbruecke" ? 16 : 14);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  // Studio v15: Bahnhof, Dorfkern & Wahrzeichen (P34-P42).
  if (bild && hsEbene("chkEbeneWahrzeichen")) {
    for (const el of HS15_WAHRZEICHEN_LISTE) {
      const r = el.typ === "bahnhof" || el.typ === "schilderbruecke"
        || el.typ === "wahrzeichen" ? 20
        : (el.typ === "ententeich" ? 16 : 14);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  // Studio v16: Maibaum, Trafoturm & Umland II (P43-P48).
  if (bild && hsEbene("chkEbeneUmland2")) {
    for (const el of HS16_UMLAND2_LISTE) {
      const r = el.typ === "maibaum" || el.typ === "trafo"
        || el.typ === "funkturm" ? 20
        : (el.typ === "spatialturbo" ? 16 : 14);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  // Studio v17: Meilenstein 50 (P49-P50).
  if (bild && hsEbene("chkEbeneMeilenstein")) {
    for (const el of HS17_MEILENSTEIN_LISTE) {
      const r = el.typ === "brunnenhaus" || el.typ === "mosterei"
        || el.typ === "sportheim" ? 20
        : (el.typ === "busstele" ? 16 : 14);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  // Studio v18: Kirchhof, Kanalblick, Wochenmarkt &
  // Bahnhof-Bahnsteig (P51-P54).
  if (bild && hsEbene("chkEbeneParitaet54")) {
    for (const el of HS18_PARITAET_LISTE) {
      const r = el.typ === "aussichtsturm" || el.typ === "wochenmarkt"
        || el.typ === "bahnsteigdach" ? 20
        : (el.typ === "bahnhofsuhr" ? 16 : 14);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  // Studio v19: Sportpark, Bootshaus, Friedhof, Uebungshof,
  // Dorfgasthof & 60-Pfeiler-Obelisk (P55-P60).
  if (bild && hsEbene("chkEbeneParitaet60")) {
    for (const el of HS19_PARITAET_LISTE) {
      const r = el.typ === "bootshaus" || el.typ === "steigerturm"
        || el.typ === "obelisk" ? 20
        : (el.typ === "glockenturm" ? 16 : 14);
      if (Math.hypot(bild.x - hsPx(el.x), bild.y - hsPy(el.y)) <= r) {
        return { art: el.typ, el: el };
      }
    }
  }
  if (bild && Array.isArray(d.namedPois)) {
    for (const p of d.namedPois) {
      if (!hsPoiSichtbar(p)) continue;
      if (Math.hypot(bild.x - hsPx(p.x), bild.y - hsPy(p.y)) <= 16) {
        return { art: "namedPoi", el: p };
      }
    }
  }
  if (bild && hsEbene("chkEbeneBulli")) {
    for (const job of HS9_BULLI) {
      const punkte = hsJobPunkte9(job);
      for (let i = 1; i < punkte.length; i++) {
        const ax = hsPx(punkte[i - 1].x), ay = hsPy(punkte[i - 1].y);
        const bx = hsPx(punkte[i].x), by = hsPy(punkte[i].y);
        if (hsPunktSegment9(bild, ax, ay, bx, by) <= 10) {
          return { art: "bulliJob", el: Object.assign(
            {x: job.pickup.x, y: job.pickup.y}, job) };
        }
      }
    }
  }
  if (bild && Array.isArray(d.haltestellen)) {
    for (const h of d.haltestellen) {
      if (Math.hypot(bild.x - hsPx(h.x), bild.y - hsPy(h.y)) <= 16) {
        return { art: "haltestelle", el: h };
      }
    }
  }
  if (Array.isArray(d.gebaeude)) {
    for (const g of d.gebaeude) if (inRechteck(g)) return { art: "gebaeude", el: g };
  }
  if (Array.isArray(d.strassen)) {
    for (const s of d.strassen) if (inRechteck(s)) return { art: "strasse", el: s };
  }
  if (Array.isArray(d.zonen)) {
    for (const z of d.zonen) if (inRechteck(z)) return { art: "zone", el: z };
  }
  return null;
}
function hsReglerTexte() {
  const setze = (id, text) => { const el = $(id); if (el) el.textContent = text; };
  setze("hesepeSichtweiteWert", zahl(hsRead("hesepeSichtweite", 220)) + " m");
  setze("hesepeWinkelWert", zahl(hsRead("hesepeWinkel", 0)) + "°");
  setze("hesepeFovWert", zahl(hsRead("hesepeFov", 70)) + "°");
  setze("hesepeLodWert", zahl(hsRead("hesepeLod", 90)) + " m");
}
if (hsCanvasEl) {
  hsCanvasEl.addEventListener("pointerdown", (ev) => {
    const p = hsBildPos(ev);
    const camDist = Math.hypot(p.x - hsPx(HS_S.kamera.x),
      p.y - hsPy(HS_S.kamera.y));
    HS_S.drag = { art: camDist <= 16 ? "kamera" : "pan", sx: p.x, sy: p.y,
      cx: HS_S.view.cx, cy: HS_S.view.cy, moved: false };
    hsTooltipVerstecke();
    hsCanvasEl.setPointerCapture(ev.pointerId);
  });
  hsCanvasEl.addEventListener("pointermove", (ev) => {
    const p = hsBildPos(ev);
    const w = hsBildZuWelt(p.x, p.y);
    const koord = $("hesepeKoord");
    if (koord) {
      let name = "";
      if (HS_S.daten) {
        const treffer = hsTrefferAn(w, p);
        if (treffer && treffer.el.name) name = " · " + treffer.el.name;
        if (treffer && treffer.art === "namedPoi") {
          name += " · Abstand LAB "
            + zahl(Math.round(hsPoiDist(treffer.el) * 10) / 10) + " m";
        }
        if (treffer && treffer.art === "busStop") {
          name += " · Fahrpreis " + zahl(HS9_FARE) + " EUR";
        }
        if (treffer && treffer.art === "bulliJob") {
          name += " · " + zahl(hsJobDistanz9(treffer.el)) + " m · "
            + zahl(treffer.el.baseEUR) + " EUR";
        }
        if (treffer && treffer.art === "entdeckung") {
          name += " · +" + zahl(HS10_ENTD_EUR) + " EUR";
        }
        if (treffer && treffer.art === "ruralRoute") {
          name += " · " + zahl(treffer.el.speed) + " m/s";
        }
        if (treffer && treffer.art === "nachtlampe") {
          name += " · Nachtlaterne";
        }
        if (treffer && treffer.art === "bushaeuschen") {
          name += " · Bus-Häuschen (Glasdach)";
        }
        if (treffer && treffer.art === "leitplanke") {
          name += " · " + (treffer.el.name || "Leitplanke");
        }
        if (treffer && treffer.art === "kurventafel") {
          name += " · Kurven-Tafel";
        }
        if (treffer && treffer.art === "bahnuebergang") {
          name += " · RB18-Übergang";
        }
        if (treffer && treffer.art === "kirchturmuhr") {
          name += " · Kirchturm-Uhr " + hsUhrzeitText(HS_S.stunde * 60);
        }
      }
      koord.textContent = "X " + zahl(Math.round(w.x * 10) / 10) + " · Y "
        + zahl(Math.round(w.y * 10) / 10) + name;
    }
    if (!HS_S.drag) {
      const t = HS_S.daten ? hsTrefferAn(w, p) : null;
      if (t && t.art === "namedPoi") {
        if (HS_S.poiHover !== t.el) hsZeichne();
        hsTooltipZeige(p, t.el);
      } else if (t && t.art === "busStop") {
        if (HS_S.hover9 !== t.el) hsZeichne();
        hsTooltipInfo(p, hsBusTooltipHtml(t.el), t.el);
      } else if (t && t.art === "bulliJob") {
        const job9 = HS9_BULLI.find((j) => j.id === t.el.id) || t.el;
        if (HS_S.hover9 !== job9) hsZeichne();
        hsTooltipInfo(p, hsJobTooltipHtml(t.el), job9);
      } else if (t && t.art === "entdeckung") {
        if (!hs10Hover10(t.el)) hsZeichne();
        hsTooltipInfo(p, hsEntdeckungTooltipHtml(t.el), t.el);
        HS_S.hover10 = t.el;
      } else if (t && t.art === "ruralRoute") {
        if (!hs10Hover10(t.el)) hsZeichne();
        hsTooltipInfo(p, hsRuralTooltipHtml(t.el), t.el);
        HS_S.hover10 = t.el;
      } else if (t && t.art === "nachtlampe") {
        if (!hs10Hover10(t.el)) hsZeichne();
        hsTooltipInfo(p, hsLampeTooltipHtml(t.el), t.el);
        HS_S.hover10 = t.el;
      } else if (t && t.art === "bushaeuschen") {
        if (!hs11Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs11BushaeuschenTooltipHtml(t.el), t.el);
        HS_S.hover11 = t.el;
      } else if (t && t.art === "leitplanke") {
        const lin9 = HS11_LEITPLANKEN_LISTE.find((x) => x.id === t.el.id) || t.el;
        if (!hs11Hover(lin9)) hsZeichne();
        hsTooltipInfo(p, hs11LeitplankeTooltipHtml(t.el), lin9);
        HS_S.hover11 = lin9;
      } else if (t && t.art === "kurventafel") {
        if (!hs11Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs11TafelTooltipHtml(t.el), t.el);
        HS_S.hover11 = t.el;
      } else if (t && (t.art === "bahnuebergang" || t.art === "kirchturmuhr")) {
        if (!hs11Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs11BahnTooltipHtml(t.el), t.el);
        HS_S.hover11 = t.el;
      } else if (t && hs12ArtOk(t.art)) {
        if (!hs12Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs12TooltipHtml(t.el), t.el);
        HS_S.hover12 = t.el;
      } else if (t && hs13ArtOk(t.art)) {
        if (!hs13Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs13TooltipHtml(t.el), t.el);
        HS_S.hover13 = t.el;
      } else if (t && hs14ArtOk(t.art)) {
        if (!hs14Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs14TooltipHtml(t.el), t.el);
        HS_S.hover14 = t.el;
      } else if (t && hs15ArtOk(t.art)) {
        if (!hs15Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs15TooltipHtml(t.el), t.el);
        HS_S.hover15 = t.el;
      } else if (t && hs16ArtOk(t.art)) {
        if (!hs16Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs16TooltipHtml(t.el), t.el);
        HS_S.hover16 = t.el;
      } else if (t && hs17ArtOk(t.art)) {
        if (!hs17Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs17TooltipHtml(t.el), t.el);
        HS_S.hover17 = t.el;
      } else if (t && hs18ArtOk(t.art)) {
        if (!hs18Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs18TooltipHtml(t.el), t.el);
        HS_S.hover18 = t.el;
      } else if (t && hs19ArtOk(t.art)) {
        if (!hs19Hover(t.el)) hsZeichne();
        hsTooltipInfo(p, hs19TooltipHtml(t.el), t.el);
        HS_S.hover19 = t.el;
      } else if (HS_S.poiHover || HS_S.hover9 || HS_S.hover10 || HS_S.hover11 || HS_S.hover12 || HS_S.hover13 || HS_S.hover14 || HS_S.hover15 || HS_S.hover16 || HS_S.hover17 || HS_S.hover18 || HS_S.hover19) {
        hsTooltipVerstecke(); hsZeichne();
      }
      return;
    }
    if (HS_S.poiHover) hsTooltipVerstecke();
    if (HS_S.drag.art === "kamera") {
      HS_S.kamera = { x: Math.round(w.x * 2) / 2, y: Math.round(w.y * 2) / 2 };
      HS_S.drag.moved = true;
      hsAktualisiereAlles();
      return;
    }
    const dx = p.x - HS_S.drag.sx, dy = p.y - HS_S.drag.sy;
    if (Math.abs(dx) + Math.abs(dy) > 4) HS_S.drag.moved = true;
    if (HS_S.drag.moved) {
      HS_S.view.cx = HS_S.drag.cx - dx / HS_S.view.scale;
      HS_S.view.cy = HS_S.drag.cy + dy / HS_S.view.scale;
      hsZeichne();
    }
  });
  hsCanvasEl.addEventListener("pointerup", (ev) => {
    const drag = HS_S.drag; HS_S.drag = null;
    if (!drag || drag.moved || drag.art !== "pan") return;
    const p = hsBildPos(ev);
    HS_S.sel = hsTrefferAn(hsBildZuWelt(p.x, p.y), p);
    hsInspektorFuellen(); hsZeichne();
  });
  hsCanvasEl.addEventListener("pointercancel", () => { HS_S.drag = null; });
  hsCanvasEl.addEventListener("pointerleave", () => {
    if (HS_S.poiHover || HS_S.hover9 || HS_S.hover10 || HS_S.hover11 || HS_S.hover12 || HS_S.hover13 || HS_S.hover14 || HS_S.hover15 || HS_S.hover16 || HS_S.hover17 || HS_S.hover18 || HS_S.hover19) { hsTooltipVerstecke(); hsZeichne(); }
  });
  hsCanvasEl.addEventListener("wheel", (ev) => {
    ev.preventDefault();
    const p = hsBildPos(ev);
    hsZoomUm(ev.deltaY > 0 ? 1 / 1.15 : 1.15, p.x, p.y);
  }, { passive: false });
  hsCanvasEl.addEventListener("keydown", (ev) => {
    if (ev.key === "+" || ev.key === "=") { hsZoomUm(1.25); ev.preventDefault(); }
    else if (ev.key === "-" || ev.key === "_") { hsZoomUm(1 / 1.25); ev.preventDefault(); }
  });
}
const btnHzIn = $("btnHesepeZoomIn");
if (btnHzIn) btnHzIn.addEventListener("click", () => hsZoomUm(1.25));
const btnHzOut = $("btnHesepeZoomOut");
if (btnHzOut) btnHzOut.addEventListener("click", () => hsZoomUm(1 / 1.25));
const btnHzFit = $("btnHesepeFit");
if (btnHzFit) btnHzFit.addEventListener("click", () => { hsEinpassen(); hsZeichne(); });
const btnHzReload = $("btnHesepeReload");
if (btnHzReload) btnHzReload.addEventListener("click", () => { stLadeHesepe(); });
["hesepeSichtweite", "hesepeWinkel", "hesepeFov", "hesepeLod"].forEach((id) => {
  const el = $(id); if (!el) return;
  el.addEventListener("input", () => { hsReglerTexte(); hsAktualisiereAlles(); });
});
["chkEbeneStrassen", "chkEbeneGebaeude", "chkEbeneZonen", "chkEbeneBahn",
  "chkEbeneHaltestellen", "chkEbeneBusStops", "chkEbeneBulli", "chkEbeneKegel",
  "chkEbeneHecken", "chkEbeneStichkanal", "chkEbeneWirtschaftswege",
  "chkEbeneEntdeckung", "chkEbeneRural", "chkEbeneLampen",
  "chkEbeneBushaeuschen", "chkEbeneLeitplanken",
  "chkEbeneBahnuebergang", "chkEbeneDorfleben",
  "chkEbeneSportpark", "chkEbeneUmland", "chkEbeneSchleuse",
  "chkEbeneWahrzeichen", "chkEbeneUmland2",
  "chkEbeneMeilenstein", "chkEbeneParitaet54",
  "chkEbeneParitaet60"].forEach((id) => {
  const el = $(id); if (!el) return;
  el.addEventListener("change", () => { hsZeichne(); hsBudgetZeige(); });
});
const hsUhrEl = $("hesepeUhrzeit");
if (hsUhrEl) {
  hsUhrEl.addEventListener("input", (ev) => {
    HS_S.stunde = parseFloat(ev.target.value) || 0;
    hsZeichne(); hsTagesZeige();
  });
}
const hsWetterEl = $("hesepeWetter");
if (hsWetterEl) {
  hsWetterEl.addEventListener("change", (ev) => {
    HS_S.wetter = ev.target.value;
    hsZeichne(); hsTagesZeige();
  });
}
hsReglerTexte(); hsPoiChipsBauen(); hsEinpassen(); hsZeichne(); hsTagesZeige();
let stGestartet = false;
async function stSichereStart() {
  if (stGestartet) return;
  stGestartet = true;
  await stLadeWelt(true);
  await stLadeLua();
  await stLadeAssets();
  await stLadeBlocks();
  await stLadeHesepe();
  await stLadeRelease();
  stStudioDownloads();
  stBuildHole();
}
document.querySelectorAll("nav.auswahl button").forEach((b) => {
  if (b.dataset.tab === "9") b.addEventListener("click", () => { stSichereStart(); });
});
$("studioModus").addEventListener("click", (ev) => {
  const b = ev.target.closest("button[data-modus]");
  if (!b) return;
  ST_S.modus = b.dataset.modus;
  document.querySelectorAll("#studioModus button").forEach((x) =>
    x.classList.toggle("an", x === b));
  const liste = stListeFuerModus();
  const keep = liste.find((it) => it.el === ST_S.selEl);
  const it = keep || liste.find((x) => x.art === "zone" && x.el.id === "schlaf") ||
             liste.find((x) => x.art === "gebaeude") || liste[0];
  if (it) { ST_S.selArt = it.art; ST_S.selEl = it.el; }
  stFit(); stAuswahlFuellen(); stSyncInspektor(); stDraw();
});
$("btnZoomIn").addEventListener("click", () => stZoomUm(1.25));
$("btnZoomOut").addEventListener("click", () => stZoomUm(1 / 1.25));
$("btnFit").addEventListener("click", () => { stFit(); stDraw(); });
const selSnapEl = $("selSnap");
if (selSnapEl) selSnapEl.addEventListener("change", (ev) => {
  ST_S.snapStep = parseFloat(ev.target.value) || 0;
  stDraw();
});
const btnUndoEl = $("btnUndo");
if (btnUndoEl) btnUndoEl.addEventListener("click", stUndo);
const btnRedoEl = $("btnRedo");
if (btnRedoEl) btnRedoEl.addEventListener("click", stRedo);
const btnExportEl = $("btnExportSzene");
if (btnExportEl) btnExportEl.addEventListener("click", stExportSzene);
const fileImportEl = $("fileImportSzene");
if (fileImportEl) fileImportEl.addEventListener("change", stImportSzene);
document.addEventListener("keydown", (ev) => {
  const t = ev.target;
  if (t && (t.tagName === "INPUT" || t.tagName === "SELECT" || t.tagName === "TEXTAREA" || t.isContentEditable)) return;
  if (!(ev.ctrlKey || ev.metaKey)) return;
  const k = (ev.key || "").toLowerCase();
  if (k === "z") { ev.preventDefault(); stUndo(); }
  else if (k === "y") { ev.preventDefault(); stRedo(); }
});
$("btnStudioReload").addEventListener("click", () => {
  stStatus("Welt wird neu geladen (ungespeicherte Änderungen verworfen) …");
  stLadeWelt(true);
});
$("btnSaveHalle").addEventListener("click", stSpeichernHalle);
$("btnSaveDorf").addEventListener("click", stSpeichernDorf);
$("btnLuaSave").addEventListener("click", stSpeichernLua);
$("chkLuaQuelle").addEventListener("change", stLuaVorschau);
document.querySelectorAll(".presetknopf").forEach((b) => {
  b.addEventListener("click", () => stPreset(b.dataset.preset));
});
$("btnBuildAll").addEventListener("click", () => stBuildStart("all"));
$("btnBuildIso").addEventListener("click", () => stBuildStart("iso"));
$("btnWeltKonfigExport").addEventListener("click", stExportWeltKonfig);
$("btnAssetsReload").addEventListener("click", () => { stLadeAssets(); });
$("assetModelle").addEventListener("click", (ev) => {
  const b = ev.target.closest("button[data-mesh-kennung]");
  if (b) stOeffneMesh(b.dataset.meshKennung);
});
$("assetSuche").addEventListener("input", stRendereAssets);
$("assetGruppe").addEventListener("change", stRendereAssets);
stBindeInspektor();
stFit();



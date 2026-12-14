# Plan: Asylheim-Incremental

## Ziel

Ein spielbares 3D-Incremental für Browser und Handy, später als
natives Engine-Projekt auf GitHub. Vorlage für die Raumfolge ist ein
Ankunftszentrum in Bramsche/Hesepe: Eingang, Anmeldung, Warten,
Schlafzimmer, Küche, Duschen, Beratung, Polizeibüro, Werkstatt.
Keine echten Personen, Logos oder Adressen im Spiel.

## Kernschleife

1. Bewohner kommt am Eingang an.
2. Aufgaben: Anmeldung, Bett, Essen, Dusche, Beratung.
3. Fertige Bewohner zahlen und geben laufendes Einkommen.
4. Geld wird in Betten, Küche, Duschen, Tempo, Helfer und Roboter gesteckt.
5. Helfer und Roboter automatisieren Aufgaben und Produktion.

## Side-Events

Alle 45 bis 80 Sekunden kommt ein Event. Jede Wahl hat einen Nachteil.
Ignorieren ist nie gratis. Events: Paket-Alarm, verstopftes WC,
Aktenberg im Polizeibüro, Bewohner findet sein Zimmer nicht,
umgefallenes Regal mit Wand-Schaden.

## Technik und RenderWare-Stand

- Diese Web-Version läuft mit Three.js/WebGL. Sie ist der sofortige
  Handy- und Browser-Teststand für Mechanik und Steuerung und wurde
  komplett durchgespielt.
- Das originale RenderWare-SDK ist geschlossen und hier nicht verfügbar.
  Es kann kein Browser- oder Handy-Export liefern.
- Native RenderWare-Spur: `librw` als offene RenderWare-Nachbau-
  Bibliothek mit SDL2 über Emscripten/WebAssembly im Browser.
- Stand am 2026-12-13: `librw` ist geklont
  (HEAD `18532c2e13efbc1aa43f0b00b4459831f9414de0`). Emscripten 7.0.5
  ist unter `renderware/emsdk` installiert, SDL2-Port 2.32.10 wird
  vom Build mitgenutzt.
- Der Testraum liegt in `renderware/poc/`: Raum mit Anmeldung, Betten,
  Küche, Duschen, Büro und Werkstatt, eine Spielfigur mit Laufschwung
  und ein Bewohner. Steuerung per WASD, SDL-Touch und HTML-Joystick.
- Der Build läuft erfolgreich durch: `poc.js` und `poc.wasm`
  (etwa 681 KB) entstehen mit `renderware/poc/build.sh`.
- Browser-Nachweis am 2026-12-13: Im mobilen Firefox (390 px) laden
  Seite und WebAssembly, die Leinwand wird angelegt und `main` läuft
  bis zur GL-Kontext-Abfrage. Dieser Sandbox-Firefox hat aber kein
  WebGL (`webgl2` ist null, `GLctx` undefined), darum bricht librw
  dort ab. Das ist eine Grenze dieser Testumgebung. Auf einem echten
  Handy-Browser mit WebGL2 ist dieselbe Seite der RenderWare-Test:
  `/renderware/poc/` auf dem Spielserver.
- Als Nächstes die Spiellogik auf die RW-Brücke portieren, sobald der
  Handy-Test das 3D-Bild bestätigt.

## PS2-Ergebnis (2026-12-14)

- Der RenderWare-Testraum ist als PS2-ELF gebaut:
  `renderware/poc-ps2/poc_ps2.elf` (MIPS, 1,6 MB, VU1 dabei,
  IOP-Startmodule eingebettet, eine einzelne Datei).
  Toolchain ist das fertige ps2dev-Paket v1.2.0 (EE-GCC 3.2.3).
- librws PS2-Code erwartet das alte SCE-SDK. Eine Kompat-
  Schicht in `poc-ps2/compat/` übersetzt auf das offene moderne
  ps2sdk (Headernamen, DMA/GS/Pad/SIF-Aufrufe, Timer). Details in
  `renderware/README.md`.
- Noch offen: Laufzeit-Test in PCSX2 (hier kein Emulator) und
  der Handy-Test des Browser-Testraums (A Raum+Figuren,
  B nur rotes Dreieck, C nur grün).

## GitHub

Erledigt am 2026-12-14 mit deinem Go: Repo
`algoaudit/asylheim-incremental` (öffentlich), GitHub Pages auf
`main` aktiv. Daueradresse:
https://algoaudit.github.io/asylheim-incremental/
(Spiel an der Wurzel, Bilder unter `/shots/`, PS2-ELF unter
`/renderware/poc-ps2/poc_ps2.elf`, RenderWare-PoC unter
`/renderware/poc/`). Veröffentlicht wird aus der schlanken Kopie
`asylheim-incremental-pages/` (ohne Toolchains/Downloads).

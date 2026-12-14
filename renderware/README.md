# RenderWare/librw-Testraum

Dieser Ordner beweist die RenderWare-Spur im Browser: `librw` wird mit
Emscripten zu WebAssembly gebaut und rendert einen kleinen Asylheim-
Testraum mit Spielfigur, Bewohner, WASD, SDL-Touch und HTML-Joystick.

## Ergebnis vom 2026-12-13

- `librw` geklont von https://github.com/aap/librw.git
  (HEAD `18532c2e13efbc1aa43f0b00b4459831f9414de0`).
- Emscripten 7.0.5 unter `renderware/emsdk` installiert.
  SDL2 kommt als Emscripten-Port (2.32.10) beim Build dazu.
- Build erfolgreich: `poc/poc.js` und `poc/poc.wasm` (etwa 677 KB).
- Auf dem Handy lief librw danach, aber nur der grüne Hintergrund war
  zu sehen. Echte Ursache: Es wurde nie gezeichnet. librw rendert
  lose Atomics nicht automatisch, die Welt rendert nur Clumps. Jetzt
  wird jedes Atomic einzeln gerendert wie im Demoreel-Beispiel.
  Zusätzlich ist die Windung an die RW-Konvention angepasst und das
  Culling ist im PoC aus (`CULLNONE`). Handy-Nachweis nach diesem Fix
  steht noch aus: Seite auf dem Handy neu laden und Raum mit Figuren
  bestätigen oder Screenshot mit Status- und Debug-Zeile schicken.
- Diagnose-Build danach: Ein rotes im3d-Dreieck über dem Raum und ein
  Frame-Zähler in der Statuszeile trennen Kamera/Present von der
  Atomic-Pipeline. Ergebnis auf dem Handy steht noch aus.
- Nach einem Handy-Fehler am 2026-12-14 gepatcht und neu gebaut:
  Für Emscripten kommt das ES-3.0-Profil zuerst und es gibt einen
  300-es-Shader. Patch: `poc/librw-emscripten.patch`. Die Seite zeigt
  jetzt die genaue Fehlermeldung statt nur Text.
- Nachweis im mobilen Firefox (390 px): Seite und WebAssembly laden,
  Leinwand wird angelegt, `main` läuft bis zur GL-Abfrage. Dort bricht
  librw ab, weil dieser Sandbox-Firefox kein WebGL hat
  (`webgl2` null, `GLctx` undefined). Auf einem Handy mit WebGL2 muss
  derselbe Test das 3D-Bild zeigen.

## Bauen

Voraussetzungen: Git, Python 3, etwa 2 GB freier Platz fürs SDK.

```bash
cd asylheim-incremental/renderware
git clone --depth 1 https://github.com/emscripten-core/emsdk.git emsdk
cd emsdk && ./emsdk install latest && ./emsdk activate latest && cd ..
git clone --depth 1 https://github.com/aap/librw.git librw
./poc/build.sh
```

Danach den Spielserver starten und die Seite öffnen:

```bash
cd asylheim-incremental
npm start
# Browser: http://localhost:4173/renderware/poc/
```

## Steuerung

- PC: `WASD` oder Pfeiltasten laufen.
- Handy: Joystick unten links oder mit dem Finger auf dem Bild wischen.

Die Statuszeile oben zeigt, ob librw im jeweiligen Browser startet.
Ohne WebGL erscheint dort ein ehrlicher Fehlerhinweis statt eines
hängenden Ladebildschirms.

## Nicht einchecken

`emsdk/` und der `librw/`-Klon sind große Downloads. Sie stehen in der
`.gitignore` und werden bei Bedarf wie oben neu geholt. `poc.js` und
`poc.wasm` sind die gebauten Artefakte und dürfen mit ins Repo.

## PS2-Version (2026-12-14 gebaut)

Derselbe Testraum läuft auch als PlayStation-2-Programm:
`poc-ps2/poc_ps2.elf` (etwa 1,5 MB, MIPS-ELF, VU1-Microcode aus
librws `src/ps2/vu1/*.dsm` ist mitgelinkt). Bauen mit
`renderware/poc-ps2/build.sh`. Die Toolchain ist das fertige
ps2dev-Paket v1.2.0 (EE-GCC 3.2.3); sie wird bei Bedarf automatisch
geladen und steht in `renderware/ps2dev-v120/` (gitignored).

librws PS2-Backend wurde gegen das alte SCE-SDK geschrieben
(`eekernel.h`, `libdma.h`, `sceDmaSend`, ...). Das offene moderne
ps2sdk hat andere Header- und Funktionsnamen. Darum liegt in
`poc-ps2/compat/` eine dünne Übersetzungsschicht: alte Headernamen
zeigen auf die neuen, und `compat.cpp` bildet die wenigen alten
Aufrufe (DMA-Ketten senden, GS-Modus, Pad, SIF-Modulladen, Timer)
auf ps2sdk-Funktionen ab. Für fremde Backends (GL3/D3D/Xbox), die
librws Allrounder-Dateien zur Laufzeit dispatchen, enthält
`compat.cpp` unerreichbare No-op-Stubs, damit der Link hält.

Steuerung auf der PS2 (First-Person): linker Analogstick oder
Steuerkreuz hoch/runter laufen, rechter Analogstick oder
Steuerkreuz links/rechts umschauen, Dreieck beendet. Die ELF ist
eine einzelne, eigenständige Datei:
Die IOP-Startmodule (`sio2man.irx`, `padman.irx`) sind eingebettet
und werden aus dem Speicher geladen, Ordnerlayout ist nicht nötig.
Der Emulator-Test in PCSX2 steht noch aus (hier gibt es keinen
Emulator). Zum Testen einfach `poc_ps2.elf` in PCSX2 als ELF laden.
Prüfung auf dem eigenen System: `poc-ps2/verify.sh` baut die ELF,
prüft sie statisch und startet sie in PCSX2. Es sucht im Log nach
EntryPoint, `ready` und den ersten `frame`-Zeilen und endet mit
`VERIFY_PASS`, `VERIFY_FAIL` oder `VERIFY_BLOCKED` (z. B. wenn
keine BIOS-Datei vorhanden ist).

# BERICHT P0 – Gerüst (Story-Paket „Der Stempel Gottes“)

Stand: 19.12.2026. Branch `paket/story-p0`, Basis Tag V66 (`b0bb781`).

## Ziel

Gemeinsames Gerüst für alle folgenden Story-Pakete, ohne jede Gameplay-Änderung:
eine gemeinsame Story-Quelle (JSON) mit 8 Akten, 5 Endings, Events und 3
Schimpfwortstufen; ein Generator für Web-JS und PS2-C++; eine Save-Erweiterung
(Story-Flags, Chaos, Leichen, Beamtenpunkte, Schimpfwortstufe), bei der alte
Spielstände ladbar bleiben; minimal-invasive Hooks in `play469_main.cpp`.

## Dateien

Neu:

- `stempel/PLAN.md` – Kopie des freigegebenen Kreativ-/Umsetzungsplans
  (Hash identisch zum Original unter `G:\Arnold\VS-Code\Asylheim-PS2\stempel\PLAN.md`).
- `stempel/stempel_story.json` – gemeinsame Story-Quelle (UTF-8, schemaVersion 1):
  Meta, 3 Schimpfwortstufen mit Sprachregeln, 12 Figuren, Balance (Startwerte,
  Kopfpauschale, Steuerwoche, 8 Personalgeneratoren, 4×5 Skills, 6 Upgrades mit
  Nebenwirkungen, Schwellen, Prestige, Offline-Ertrag), 8 Akte (0–7) mit
  Eröffnungstexten, Zielen, strukturierten Freischaltbedingungen und den
  Tutorial-/Story-Schritten der Akte 0 und 1, 5 Endings (eins geheim) und
  43 Events (story/boss/karte/schwelle) mit Optionen und strukturierten Effekten.
  Die 20 handgeschriebenen Karten folgen erst in P2.
- `stempel/gen_stempel.py` – Generator (nur Python-3-Standardbibliothek,
  deterministisch, ohne Zeitstempel). Validiert die JSON (klare Fehlermeldung,
  Exitcode != 0), erzeugt `play469_stempel_data.h` (ASCII-transliteriert,
  C++98, nur statische Daten) und `stempel/web/stempel_story_data.js`.
  Modus `--check` vergleicht beide erzeugten Dateien mit dem Soll-Stand.
- `play469_stempel_data.h` – erzeugte PS2-Daten (Arrays für Akte, Endings,
  Figuren, Stufen, Generatoren, Skills, Upgrades, Events, Optionen plus
  Balance-Konstanten). ASCII-only, längste Zeile 93 Zeichen.
- `play469_stempel.h` – PS2-Laufzeitgerüst: `StempelState` (version, akt,
  storyFlags, chaos, leichen, beamtenpunkte, schimpfwortstufe, prestigeAnzahl,
  endingMaske, gesamtumsatz, amtsbonus/amtsfluch, ngPlus,
  hermannBegegnungen, bossSiege), `stempelDefaultState()`,
  `stempelNormalizeState()` (alte Stände mit version 0 → Defaults, sonst nur
  Klemmung), globale Instanz `gStempel`, dazu Flag-/Chaos-Helfer und
  `stempelEventText()`. Keine Gameplay-Logik, kein STL, keine Allokation.
- `stempel/web/stempel_story_data.js` – erzeugte Web-Daten
  (`export const STEMPEL_STORY`).
- `stempel/web/stempel_state.mjs` – Web-Spiegel von `StempelState`:
  `defaultStempelState()`, `normalizeStempelState(raw)` (robust gegen
  null/undefined/kaputte Typen; alte Stände ohne Felder → Defaults;
  vorhandene Felder bleiben und werden nur geklemmt).
- `stempel/web/stempel_state_test.mjs` – Node-Test dazu (9 Fälle).

Geändert (minimal-invasiv, je Stelle mit `STEMPEL-P0`-Kommentar markiert):

- `play469_main.cpp` (6 Zeilen, CRLF erhalten):
  1. `#include "play469_stempel.h"` bei den Feature-Includes.
  2. `CheckpointState`: Feld `StempelState stempel;` am Ende angehängt (append-only).
  3. `saveCheckpoint()`: `checkpoint.stempel = gStempel;` (vor dem
     initialCheckpoint-Abschluss).
  4. `loadCheckpoint()`: `gStempel = checkpoint.stempel;` +
     `stempelNormalizeState(&gStempel);` als erste Anweisungen.
  5. `menuStartGame()`: bei Neustart (`modeNew`) zusätzlich
     `gStempel = stempelDefaultState();`.
- `play469.mk`: `play469_stempel.h play469_stempel_data.h` in `MAINPS2_HDRS`.
- `pV30r_main.cpp` / `pV30r.mk`: dieselben fünf P0-Stellen in der Exportform
  gespiegelt (bestehende `pV45_…`-Include-Namen unverändert; neuer Include
  `play469_stempel.h`; Header in `MAINPS2_HDRS` der `pV30r.mk` eingetragen).

Nicht angefasst: Spiel-/HUD-Logik, Nebel-/Grafikbereiche, alle fremden
Worktrees/Branches, die Live-Web-App und die VPS-Bauarea.

## So hängt P1 das in die Web-App ein (src/main.js)

```js
import { defaultStempelState, normalizeStempelState } from './stempel_state.mjs';
import { STEMPEL_STORY } from './stempel_story_data.js';

// defaultState():  stempel: defaultStempelState()
// loadState(raw):  stempel: normalizeStempelState(raw && raw.stempel)
// saveState():     stempel unverändert mitspeichern (Teil des Spielstands)
```

Alte Spielstände ohne `stempel`-Feld bekommen die Defaults (Stufe „Asylheim“,
Chaos 10, Akte 0); vorhandene Felder bleiben erhalten. Die PS2-Fassung macht
es über `checkpoint.stempel` + `stempelNormalizeState()` genauso.

## Tests und Belege

Alle Befehle im Worktree `worktrees/story-p0` ausgeführt.

1. Generator Determinismus + --check:

   ```
   python stempel/gen_stempel.py            (zweimal; Hashes identisch)
   python stempel/gen_stempel.py --check    -> OK, Exitcode 0
   ```

2. Negativtests (manipulierte Kopien im TEMP-Scratch, gleicher Ordneraufbau):

   ```
   Ending entfernt        -> Exitcode 2, "endings muss genau 5 Eintraege haben"
   Event doppelt          -> Exitcode 2, "Doppelte IDs bei events"
   Erzeugte Datei veraendert -> --check Exitcode 1 (Abweichung)
   Erzeugte Datei fehlt   -> --check Exitcode 1 (fehlt)
   ```

3. Web:

   ```
   node stempel/web/stempel_state_test.mjs  -> ALLE 9 TESTS GRUEN
   node (Import-Check auf stempel_story_data.js)
     -> OK: akte=8 endings=5 stufen=3 figuren=12 events=43, Startwerte stimmen
   ```

4. C++ Host (MSYS2/MinGW g++ 14.2, `-std=c++98 -Wall -Wextra -fno-exceptions`,
   kleines Testprogramm gegen `play469_stempel.h`, TEMP): 42 Checks grün —
   Defaults (Chaos 10, Stufe 1), Altstand (version 0) → Defaults, Klemmung
   (Chaos 250→100, Stufe 9→2, Negative→0), Erhaltung gültiger Werte, Flaggen,
   Chaos-Helfer, Datenzusammenhänge (Boss-Meute-Optionen, ASCII-Namen,
   Stufen-Fallback).

5. PS2-Toolchain (VPS, eigener Scratch-Ordner `/tmp/stempel-p0`, Kompilieren
   unter `flock /tmp/asylheim_cc.lock`, keine Bauarea-Datei berührt):

   ```
   ee-g++ (GCC 3.2.3) -O3 -fsingle-precision-constant -fno-exceptions
        -fno-common -DNDEBUG -Wall -Wno-unused-parameter -I. -c stempel_tu.cpp
   -> EE-COMPILE-OK rc=0 (Objekt 1848 Bytes)
   ```

   Kompiliert wurde eine minimale Übersetzungseinheit, die beide neuen Header
   einbindet und benutzt. Ein Voll-Kompilat von `play469_main.cpp` folgt durch
   den Integrator im regulären Build (V66/V67-Export), weil die Hauptsperre
   `/tmp/asylheim_cc.lock` im Koordinator-Build belegt war und ein paralleler
   Vollbuild nicht stören sollte.

6. Diff-Hygiene:

   ```
   git diff --stat                  -> 4 Dateien (play469.mk, play469_main.cpp,
                                        pV30r.mk, pV30r_main.cpp), je 6 Zeilen in
                                        den .cpp und 1 geänderte Zeile je .mk
   git diff --ignore-cr-at-eol --stat -> identisch (keine Zeilenenden-Umschreibung)
   git status --short nach Commit   -> leer
   ```

## Offene Punkte und Risiken

- `play469_main.cpp` und `pV30r_main.cpp` sind per Host-g++ nicht baubar
  (PS2-SDK); die fünf P0-Stellen je Datei sind bewusst trivial (Include,
  Feld am Struct-Ende, zwei Zuweisungen, Normalisierung). Bitte beim
  nächsten regulären Build komplette Objekt-Kompilate beider Formen als
  Gegenprobe mitlaufen lassen.
- Die `StempelState`-Felder `amtsbonus`/`amtsfluch` sind in P0 nur Zahlen
  (0 = nichts gewürfelt); die Bonus-/Fluch-Tabelle kommt mit P4.
- Event-Optionen nutzen in C++ semikolon-getrennte Flag-Listen und
  komma-getrennte Wortlisten; P1–P5 sollten diese Konvention beibehalten
  (Validator erzwingt sie für neue JSON-Inhalte mit).
- Die vollständige P2-Kartenliste (20 Karten) ist in P0 nur als Grundstock
  angelegt; Texte der Stufen „Für die Presse“/„Vollgas“ existieren für die
  Kern-Events und fallen sonst auf den Basis-Text (Stufe „Asylheim“) zurück.

# LIZENZEN.md – Paket 509 Fahrzeugmodelle (Asylheim PS2)

Alle verwendeten Fahrzeugmodelle stammen aus freien CC0-Paketen.
Keine realen Markenlogos, keine Modelle aus kommerziellen Spielen.
Downloads liegen nur als Daten in `downloads/` (eigener, leer angelegter
Ordner); nichts daraus wurde ausgeführt. Die Umwandlung ins PS2-Format
erfolgte mit eigenen Werkzeugen (`export509.py` mit Blender 4.4 nur zum
Datenimport nach OBJ, danach `convert509.py`).

## 1. Kenney – Car Kit 3.1 (CC0)

- Autor/Vertrieb: Kenney (www.kenney.nl), Erstellungsdatum laut
  beiliegender `License.txt`: 02-04-2026.
- Lizenz: Creative Commons Zero (CC0 1.0),
  http://creativecommons.org/publicdomain/zero/1.0/ – Nutzung für
  private, schulische und kommerzielle Zwecke erlaubt, Namensnennung
  erwünscht, nicht erforderlich (Zitat aus der mitgelieferten
  `License.txt` im Paket).
- Kanonische Quelle: https://kenney.nl/assets/car-kit
  (Direkt-Download von kenney.nl wurde von dessen Bot-Schutz mit 403
  beantwortet; geladen wurde derselbe Paketinhalt über den
  GitHub-Spiegel https://github.com/Arslan12216775/kenney_car-kit,
  dessen enthaltener `License.txt`-Text und Dateiinhalt (Car Kit 3.1,
  482 Dateien, `Models/OBJ format/` mit OBJ+MTL+`colormap.png`) mit der
  kanonischen Kenney-Seite (Version 3.1, CC0) übereinstimmen.)
- Geladene Datei: `downloads/kenney_car-kit_githubmirror.zip`
  (8.399.203 Bytes)
  SHA-256 `373f6eb7a1312525e0cc34309e5f37236f8ede0cb9111863c23f4e41a224fd1b`
- Verwendete Modelle (Originaldateien im Paket):
  - `Models/OBJ format/suv.obj` (+ `.mtl`, `colormap.png`) → Kombi
  - `Models/OBJ format/van.obj` (+ `.mtl`, `colormap.png`) → Bulli
  - `Models/OBJ format/police.obj` (+ `.mtl`, `colormap.png`) → Polizeiwagen
  - `Models/OBJ format/wheel-default.obj` → Rad-Mesh C (Kombi/Bulli/Polizei)

## 2. OpenGameArt – „LOW POLY CAR UPDATE 2023" (CC0)

- Autor: byzmod3d (OpenGameArt-Nutzerkonto),
  https://opengameart.org/content/low-poly-car-update-2023 (Knoten
  146555, 13.01.2023).
- Lizenz laut Paketseite: CC0 („No need to leave credits").
- Geladene Datei: `downloads/pack_car_2023.zip` (1.411.155 Bytes,
  Direktdatei `sites/default/files/pack_car_2023.zip`)
  SHA-256 `3631e7d0820ff3ff920cefa8c2ef2492cfa8676405189ed0eda3da22b6e77451`
- Enthaltene Modelle (FBX, Objekte): drei Wagen mit getrennten
  `PORTAS`- (Türen) und `RODAS`-Objekten (Räder):
  - `CARRO_001` (blaue Limousine) → Limousine
  - `CARRO_002` (grüner Kastenwagen) → Transporter
  - `CARRO_003` (grauer Pickup) → Bundeswehr-Fahrzeug (Oliv-Umlackierung
    im Konverter, keine Hoheitszeichen/Logos)
  - je ein Rad-Objekt (`RODAS.001`) → Rad-Mesh B

## 3. OpenGameArt – „LOW POLY CAR 3D" (CC0)

- Autor: byzmod3d (derselbe Autor wie oben – einheitlicher Stil),
  https://opengameart.org/node/146447 (14.01.2023).
- Lizenz laut Paketseite: CC0.
- Geladene Datei: `downloads/carro_3d_low_poly_high_poly.zip`
  (749.522 Bytes)
  SHA-256 `ddb6197526022dd239b4308ad3f8386ccdb7a2ff4e776560cf020d0f67aec645`
- Verwendete Modelle (FBX):
  - `CARRO 3D LOW POLY.fbx`, Objekt `CARRO` → Kleinwagen-Karosserie
    (Vordertüren werden aus der Karosserie herausgeschnitten)
  - Objekte `roda1`…`roda4` → Rad-Mesh A (ein Rad, aus `roda1`)

## Verarbeitung (eigenes Werk, keine fremden Rechte betroffen)

- `export509.py` (eigenes Skript): importiert die OBJ/FBX-Dateien nur
  als Daten in Blender 4.4, backt die Welttransform je Objekt und
  dezimiert (Blender-Dezimierungsmodifikator) auf PS2-taugliche
  Dreieckszahlen; Export als OBJ+MTL. Es wird kein Code aus den
  Downloads ausgeführt.
- `convert509.py` (eigenes Werkzeug): wandelt die Exporte ins
  gelieferte PS2-Meshformat (mm, Z-up, +Y vorn, Dreieck mit Normale
  +RGB), schneidet Vordertüren als eigene Meshes mit Scharnier aus,
  trennt Räder, färbt die Lackfarbe für Paletten-Typen neutralgrau
  (Farbvarianten über die bestehende Tint-Multiplikation, keine neuen
  Texturen) und ergänzt Innenraum-Andung, Spiegel, Kennzeichen
  (generisch, ohne reale Kennzeichen) und Auspuff als eigene,
  einfache Geometrie. Die Bundeswehr-Umlackierung (Oliv) ist eine
  eigene Farbwahl auf dem CC0-Pickup, ohne Abzeichen oder Logos.
- Ergebnis-Triangulation (convert509.py, Endstand): Karosserien
  Kleinwagen 1.649, Limousine 1.330, Kombi 1.422, Transporter 1.417,
  Bulli 1.245, Polizei 1.278, Bundeswehr 1.596 Dreiecke; Vordertüren
  je 104–248, Räder 102–152 (S. `car509_config.json` im Paket).

## 509r-Nacharbeit (2026-12-16)

Gleiche sieben CC0-Modelle wie 509 (kein Ersatz noetig). Neu exportiert **ohne Dezimation** (Blender 4.4, Specs im Paketordner spec_*.json -> exported509r/); Konverter convert509r.py (konforme Unterteilung >0,55 m, Glas-Zonen, Anisotropie-Klemme 1:1,30, Faceflip). SHA-256 der Quellen unveraendert (s.o.).

## 509r2 – realistische Modelle (2026-12-16, Arnold-Entscheid)

V29/V30-Beunde: Kenney/byzmod3d-Modelle wirken stilisiert ("deformierte
Kinder"). Fuer Limousine, Kleinwagen, Kombi und Polizei Ersatz aus einem
realistischeren CC0-Paket; Transporter, Bulli und Bundeswehr bleiben die
unidezimierten Modelle von oben (kein passenderes CC0-Paket gefunden).

### 4. Quaternius – „Realistic Car Pack - Nov 2018" (CC0) – VERWENDET

- Autor: Quaternius (Raphael Goncalves), https://quaternius.com/packs/cars.html
  und itch.io-Seite https://quaternius.itch.io/lowpoly-cars (Kaufseite mit
  Direkt-Download ohne Preis).
- Lizenz: CC0 1.0 (Paket-License.txt + Angabe auf der Downloadseite:
  "I use a CC0 license, so you can even use them in commercial projects").
- Geladene Datei: `assets/509r/Realistic Car Pack - Nov 2018.zip`
  (2.774.430 Bytes)
  SHA-256 `AF8F45D6E2135CC53870E5D0882CC41CA329BD87B9923B4773D471F161D2BDC7`
- Verwendete Modelle (FBX-Objekte, je Karosserie + getrennte Raeder):
  - `NormalCar1.fbx` -> Limousine (Typ 0)
  - `NormalCar2.fbx` -> Kleinwagen (Typ 1)
  - `Cop.fbx` -> Polizei (Typ 3, Lackierung wie im Paket: schwarz/weiss
    mit Blaulichtbalken, keine Hoheitszeichen)
  - `SUV.fbx` -> Kombi (Typ 4)
  - Front-Objekte beider NormalCars -> Rad-Meshes A/B
- Verarbeitung wie bei 509r (unidezimierter OBJ-Export, eigener Konverter
  convert509r2.py; Glas/Lichter ueber die Materialnamen des Pakets).

### 5. RGS_Dev – „Free Low Poly Vehicles Pack" (CC0) – geprueft, NICHT verwendet

- Autor: RGS_Dev, https://rgsdev.itch.io/free-low-poly-vehicles-pack
- Lizenz laut Seite: CC0 ("Licence is CC0. Credit is not needed."),
  Asset license CC0 1.0 Universal.
- Geladene Datei: `assets/509r/Free Low Poly Vehicles Pack by Rgsdev.zip`
  (1.443.472 Bytes)
  SHA-256 `9091E478BD211A7CF8B562F04E8F061A2188D323E2FA0878F3F1641E5E67C800`
- Nicht verwendet: Silhouette klotzig-stilisiert (Schablonenschema aller
  Typen: Breite 2,814 m bei allen Modellen, Raeder weit innen), Proportionen
  staerker zu korrigieren als bei den Quaternius-Modellen. Als Datenprobe
  nur vermessen (Bericht BERICHT_509r.md), kein Modell im Spiel.

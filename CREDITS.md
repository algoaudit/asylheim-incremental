# Credits - Asylheim PS2 (Homebrew)

## Paket 574b: Hochpolygon-Figuren (Rocketbox, MIT)

- Spieler/NPC-Meshes (feat_574_lod0, HD/MID) und Atlas-Texturen sind
  frische Dezimierungen bzw. Backe der Rocketbox-Avatare Male_Adult_01
  (Spieler), Male_Adult_08 (Wache/Security), Male_Adult_03 (Bewohner/
  Beamter/Arbeiter) und Female_Adult_01 (Bewohnerinnen) - Rocketbox
  Unity Avatar Meshes, MIT-Lizenz (assets_quellen\550\rocketbox\LICENSE.md).
  Quelle lokal: assets_quellen\550\rocketbox (Male_Adult_01) und
  assets_quellen\557\rocketbox (Male_Adult_08/03, Female_Adult_01).
  HD-Ersatztexturen fuer das PCSX2-Profil (.QUELLE.txt beim Lieferpaket)
  sind eigene Backe aus denselben Rocketbox-Diffuse-Texturen.

## Paket 568: uebernommene freie Modelle (Lizenzen CC0/MIT/CC-BY)

- Street Lamp 01 (Mesh MESH_LAMP568 nah/mittel, Dezimierung +
  Texturfarben-Bake) - Josh Dean / Poly Haven
  (https://polyhaven.com/a/street_lamp_01), CC0 1.0 Universal.
  Quelle lokal: assets_quellen/568/street_lamp_01 (QUELLE.txt).
- Blue Hatchback Car (Mesh MESH_CAR568 nah/mittel) - Mint (mint.gg),
  CC0 1.0 Universal (https://mint.gg/free-3d-models/blue-hatchback-car).
  Quelle lokal: assets_quellen/568/mint_blue_hatchback (QUELLE.txt).

CC0 erfordert keine Namensnennung; die Eintraege stehen hier zur
Nachvollziehbarkeit. Weitere Uebernahmen folgen der Lizenzregel aus
Paket 568 (nur CC0, MIT oder CC-BY mit Eintrag in dieser Datei).

## Paket 576: Hochpolygon-Baeume (CC0-Rinde, Karten prozedural)

- Rinden-Texturen im Atlas (Ausschnitte, quantisiert): Poly Haven
  `bark_brown_02` (Laubbaeume) und `pine_bark` (Nadelbaeume), CC0 1.0.
  Quelle lokal: assets_quellen/576/bark_brown_02 und pine_bark
  (jeweils .QUELLE.txt mit URL und Hash).
- Blatt-/Nadelkarten und Geometrie (Meshes 181-192) sind eigen
  erzeugt (gen_baeume576.py), keine Uebernahme.

## Paket 566: modellierte Haeuser (CC0-Farbbake, keine uebernommenen Modelle)

- Haus-Meshes MESH_HOUSE566_A/A_MID/B/B_MID sind eigenmodelliert
  (gen_haeuser566.py, parametrische Haeuser in HD-BBox-Massen).
  Die Farbgebung je Dreieck (Backen568-Methode) stammt aus CC0-Texturen:
  Brick Wall 001 (Klinker A) - Poly Haven (https://polyhaven.com/a/brick_wall_001), CC0;
  Plastered Wall 03 (Putz B) - Poly Haven (https://polyhaven.com/a/plastered_wall_03), CC0;
  Clay Roof Tiles 02 (Dach A) - Poly Haven (https://polyhaven.com/a/clay_roof_tiles_02), CC0;
  Grey Roof Tiles (Dach B) - Poly Haven (https://polyhaven.com/a/grey_roof_tiles), CC0.
  Quelle lokal: assets_quellen/566/<asset> (*.QUELLE.txt je Datei).

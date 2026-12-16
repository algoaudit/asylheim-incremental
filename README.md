# Asylheim-Incremental

## PS2-Version

Die aktuelle PS2-Version steht unter Releases (ab V36, Tag V36). Die Datei unter `renderware/poc-ps2/` (82 MB) ist der alte Stand V20 und überholt. Es gibt nur noch die V-Nummern.

3D-Incrementalspiel im Browser. Du bist Betreiber eines Asylheims.
Du startest mit fast nichts. Du meldest Bewohner an, zeigst ihnen Betten,
gibst Essen, begleitest Duschen und Beratung. Mit Geld baust du Betten,
Küche und Duschen aus. Helfer und Roboter automatisieren die Arbeit.

Alle Personen und Firmen im Spiel sind erfunden. Die Raumfolge ist nur
grob an einem Ankunftszentrum orientiert.

## Starten

Voraussetzung: Node.js.

```bash
npm start
```

Dann im Browser öffnen:

```text
http://localhost:4173/
```

## Steuerung

- First-Person-Ansicht: Man läuft durchs Heim und schaut sich um.
- PC: `WASD` laufen, Maus ziehen oder Pfeiltasten drehen, `E` oder Aktionen-Button ausführen.
- Handy: linker Joystick laufen, mit dem Finger auf dem Bild wischen zum Umschauen, großer Aktionen-Button ausführen.
- Gekaufte Upgrades erscheinen unten als Karten.

Der Spielstand wird lokal im Browser gespeichert.

## Inhalt der ersten Version

- 3D-Heim mit Anmeldung, Betten, Küche, Duschen, Beratung, Polizeibüro und Werkstatt.
- Bewohner kommen nacheinander an und durchlaufen fünf Aufgaben.
- Essen und Hygiene werden laufend produziert.
- Zufriedene Bewohner zahlen und geben laufendes Einkommen.
- Helfer und Roboter übernehmen Aufgaben automatisch.
- Side-Events lenken ab. Jede Entscheidung hat einen Nachteil.

Side-Events sind Paket-Alarm, verstopftes WC, Aktenberg im Polizeibüro,
ein Bewohner findet sein Zimmer nicht und ein umgefallenes Regal.

## Steuerwoche (Web und PS2)

Jede Spielwoche läuft ein Timer. Läuft er ab, kommt der Steuerbeamte
ins Heim und prüft die Papiere aller Bewohner. Im Steuer-Panel (Web)
und im HUD (PS2) steht je Bewohner der Stand: erledigt, offen oder
fehlerhaft, dazu der nächste Prüftermin, offene Fehler und Strafen.

- Papiere selbst machen: zum Bewohner gehen und die Aktion ausführen.
  Du bist gebunden und kannst nicht laufen oder anderes tun (E bricht ab; PS2: Kreis).
- Betreuer einstellen (Shop, PS2: L2) und Bewohnern zuweisen (Panel; PS2: L1 am Bewohner).
  Die Zuweisung kostet 5 €, der Betreuer arbeitet die Papiere über Zeit ab.
- Bleibt ein Bewohner bis zur Prüfung offen (20 €) oder fehlerhaft (10 €),
  zahlst du als Heimleiter die Buße, verlierst Ruf und musst danach einen
  Betreuer nachstellen. Offene Strafen zahlst du einzeln im Panel (PS2: Start).
- Bewohner haben Sonderschutz: fehlende Betreuung erzeugt Beschwerden und
  Anzeigen bei dir. Antworte (10 €), zahle (18 €, Anzeige 30 €) oder weise
  einen Betreuer zu. Gute Betreuung senkt die Fehlerquote stark.

Testabkürzung Web: Seite mit `?taxTest=1` öffnen, dann läuft die erste
Woche in 6 Sekunden ab. Die PS2-Version startet mit einer beschleunigten
Wochen-Testrunde im Log (`tax_checks`, `week_test`).

## RenderWare/librw-Testraum

Unter `renderware/poc/` liegt ein echter librw-Testraum als
WebAssembly gebaut mit Emscripten und SDL2. Nach `npm start` ist er
unter `/renderware/poc/` erreichbar. Bauen, Stand und Grenzen stehen
in [renderware/README.md](renderware/README.md).

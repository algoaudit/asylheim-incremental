# Asylheim-Incremental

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

## RenderWare/librw-Testraum

Unter `renderware/poc/` liegt ein echter librw-Testraum als
WebAssembly gebaut mit Emscripten und SDL2. Nach `npm start` ist er
unter `/renderware/poc/` erreichbar. Bauen, Stand und Grenzen stehen
in [renderware/README.md](renderware/README.md).

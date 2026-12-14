# RenderWare-Werkzeug (GUI) für den PS2-Testraum

Ein kleines Fenster nur für die nötige Arbeit an Texturen, Modellen und
Raumlage. Es läuft lokal auf dieser Maschine (127.0.0.1), ohne Konto und
ohne Netz nach außen.

## Starten

```bash
cd asylheim-incremental/renderware/poc-ps2/gui
python3 gui_server.py
# Browser: http://127.0.0.1:4174/
```

## Was das Fenster kann

- **Plan** (links): Grundriss der Halle 28,4 × 16,4 m wie im Web-Spiel
  (`../../src/main.js`). Oben ist Norden. Die Kreuze sind die Stationen
  aus dem Web-Spiel (Anmeldung, Schlafzimmer, Küche, Duschen, Beratung,
  Polizei, Werkstatt, Eingang), nur Anzeige.
- **Bewegen**: Element im Plan anklicken und ziehen, oder mit
  WASD/Pfeiltasten schieben (Shift = 0,5 m statt 0,1 m). Zahlfelder für
  Position X/Y sind ebenfalls da.
- **Modelle verfeinern**: Breite, Tiefe und Dicke je Element mit
  Reglern einstellen.
- **Texturen betrachten und wechseln**: Muster-Vorschau (Einfach, Karo,
  Streifen, Bretter, Stein, Rauten) mit Farbe A und Farbe B. Das Muster
  wird in der PS2-Version auf die Oberseite der Fläche gezeichnet.
- **Speichern (PS2)**: schreibt `scene.json` und `scene_tweaks.h` in
  den übergeordneten Ordner. Danach `../build.sh` ausführen (baut die
  ELF neu) und mit `../verify.sh` in PCSX2 prüfen.
- **Zurücksetzen**: stellt alle zehn Elemente (Boden + 9 Zonen) auf
  die Auslieferungswerte zurück und speichert sie.

Bewegbar sind der Boden und die neun farbigen Zonen: Schlafzimmer,
Küche, Duschen, Beratung, Polizeibüro, Eingang, Anmeldung, Warten und
Werkstatt. Möbel, Wände und Figuren bleiben
fest im Code (`main_ps2.cpp`); wer eine Zone verschiebt, verschiebt
nicht automatisch ihr Mobiliar. Das ist Absicht für den ersten Schritt:
erst die Flächenlage und Texturen festlegen, dann Möbel folgen lassen.

## Grenzen

- Muster kosten Dreiecke. Der Zeichenpuffer fasst 1536 sichtbare
  Dreiecke. Figuren werden zuerst in den Puffer geschrieben; bei
  Überlauf fehlen zuerst entfernte Szenenflächen. Empfehlung: erst
  eine Fläche mustern, im Emulator ansehen, dann die nächste.
- Die GUI ändert nur Boden/Farbzonen. Texturen für Möbel oder Figuren
  gibt es noch nicht; dafür muss die Geometrie in `main_ps2.cpp`
  eigene Muster-Farben bekommen (Musterfeld an `CpuBox` ist da).
- Die Live-Beobachtung (nur Fenster, privat) steht in
  `../../live-beobachtung/README.md`. Dort ist auch der noch fehlende
  Stream-Zugang dokumentiert.

## Fortschritts- und Beobachtungsansicht (Management-Dashboard)

`fortschritt.html` ist ein dauerhaft aktuelles Dashboard nur mit
Spiel-Inhalten. Die Startansicht zeigt das Emulator-Fenster als
Standardbild (Live-Strom oder Standbild, aktualisiert nur im Platz,
kein Flackern) plus Gesamtfortschritt und Kernzahlen. Weitere
Ansichten von Hand über die Knöpfe oben: Aufgaben, Raumplan,
Texturen und Muster, Modelle/Figuren/Dorfzone, Audio sowie
Build/ISO/Tests. Kein automatisches Durchschalten, kein
Seitenneuladen. Es wird kein Desktop gezeigt.

- `GET /api/dashboard` – liest bei jedem Abruf frisch: Aufgaben und
  Gesamtfortschritt aus `AUFTRAGSSTAND.md` (mit benannter Grundlage),
  Szenenflächen roh aus `scene.json`, Dorfzone und Figuren aus
  `village.json`, Audio aus `audio_src` (Manifest, WAV und
  umgewandelte Dateien) sowie ELF/ISO/CHD/ZIP mit Größe und
  Zeitstand. Nur lesend, nur belegte Ist-Werte.
- `GET /api/status` – ELF-Stand, gespeicherte Szene, Emulator-Bild-Quelle,
  dazu `stream_modus`/`live_hls_url` für den echten Live-Strom.
- `GET /api/live/<datei>` – HLS-Playlist/Segmente vom lokalen
  Medien-Server (nur über diese GUI, nie direkt von außen).
- `GET /api/emulator.png` – frisches Fensterbild aus dem Emulator
  (Datei `.live-frame.png`, vom Startskript erzeugt), sonst das
  Standbild `../screenshot-start.png`.

Der komplette Stapel (GUI, Schutz, Emulator-Fenster, HTTPS-Tunnel)
startet mit einem Befehl und lässt sich nach einem Neustart damit
wieder herstellen:

```bash
bash ../../live-beobachtung/start-live.sh
# Lokal:   http://127.0.0.1:4174/fortschritt.html
# Extern:  https-Adresse mit Schluessel (?k=…), siehe ../../live-beobachtung/README.md
```

## Dateien

- `gui_server.py` – lokaler Server (nur Standardbibliothek), validiert
  die Szene und erzeugt `scene_tweaks.h`.
- `fortschritt.html`, `fortschritt.css`, `fortschritt.js` – Dashboard.
- `tunnel_proxy.py` – Sperr-Vorschaltserver für den HTTPS-Tunnel
  (zufälliger Schlüssel in `.tunnel_token`, nie ins Repo).
- `index.html`, `style.css`, `app.js` – das Fenster ohne Build-Schritt.
- `../scene.json` – gespeicherte Szene (wird beim ersten Speichern
  angelegt).
- `../scene_tweaks.h` – erzeugte C++-Werte für `main_ps2.cpp`.

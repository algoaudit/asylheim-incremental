# 518g1 — Fahrkamera: weiches Nachziehen + freier Orbit (Spur H)

BASIS=V34
Commit: 4cfd400 (A1-A3) auf da6fe66 (Merge V34) / d05c594
merge_check: `518g1 OK Merge sauber auf V34`

## Inhalt

Die Bulli-Kamera hängt nicht mehr starr an `bulliYaw + bulliLook`
mit Rückfederung zur Mitte. Neuer Zustand in `feat_518g1.h`:
persistenter Orbit-Versatz per rechtem Stick (wie die
518a-Kamera zu Fuß, bleibt stehen statt zurückzufedern) und
geglätteter Kamera-Yaw, der dem Fahrzeug weich nachzieht
(Dämpfung 5/s, Sofort-Sprung nur bei > 2,6 rad z. B. Teleport).
Die 423-Wandprobe und ihr Distanz-Gliding bleiben wirksam —
die Kamera zieht nur ein, nie in die Wand. Das Auge steigt
bei Tempo leicht (509-Höhenanteil in Engen bleibt).

Review-Nachbesserungen (21:50, Commit 4cfd400):

- A1 Blickziel aus cyaw: `computeCameraPos` setzt das Ziel jetzt
  über `h518g1BusTarget518(bulliX, bulliY, cyaw, tgt)`
  (play469_main.cpp:8956, feat_518g1.h:68-72) statt aus
  `bulliYaw`. Bei großem Orbit (bis ±π) liegt der Bus damit im
  Blickkegel statt die Kamera am Bus vorbei ins Leere zu schauen.
  423-Wandprobe, Distanz-Gliding und 509-Seitenversatz sind
  unverändert (nur die drei tgt-Zeilen ersetzt).
- A2 Reset auf allen Pfaden: zweiter Einstiegspfad in
  `updateGame` (play469_main.cpp:24642) setzt jetzt ebenfalls
  zurück; Audit aller `drivingBulli`-Zuweisungen: Einstieg 489
  (`stepEntry489`, :21516, schon vorhanden), Einstieg Bulli
  (:24642, neu), Laden (`loadCheckpoint`, :8574, vorhanden),
  Ausstieg (`updateBulliDriving`, :22645, neu). Alter Orbit und
  Kamera-Yaw bleiben beim Einsteigen nicht mehr stehen.
- A3 Orbit-Rückführung: `h518g1Drive518` bekommt `bulliSpeed`
  (feat_518g1.h:27). Der Orbit hält, solange der Stick bewegt
  wird oder der Bus fast steht (|speed| < 2, feat_518g1.h:32).
  Bei Fahrt ohne Stick führt er nach 1,5 s weich hinter das
  Fahrzeug zurück (Dämpfung 2/s, feat_518g1.h:36), statt den
  Spieler dauerhaft seitlich blickend weiterfahren zu lassen.

## Geänderte Funktionen

- `updateBulliDriving`: Orbit-/Nachzieh-Aufruf je Fahr-Frame
  (jetzt mit `bulliSpeed` für A3, :22813), Rückfederung entfernt,
  Reset beim Einsteigen (489), Laden und Aussteigen (:22645).
- `updateGame`: Reset beim Bulli-Einstieg (:24642, A2).
- `computeCameraPos` (Bulli-Zweig): `cyaw` aus dem 518g1-Zustand,
  Augenhöhe mit Tempo-Anteil, Blickziel aus `cyaw` (:8956, A1).
- Neu: `feat_518g1.h` (`h518g1Drive518` mit `bulliSpeed`/A3-Uhr,
  `h518g1CamYaw518`, `h518g1BusTarget518`, `h518g1Reset518`,
  `h518g1SpeedBoost518`).

## Tests

- `test_518g1.py` (Applier auf V34-Basis aus `BASIS_AKTUELL`):
  ALL PASS, 25 Prüfungen inkl. A1-Zielanker, A2-Reset an allen
  vier Pfaden, Drive-Aufruf mit `bulliSpeed`, Idempotenz und
  Bruch-Abbruch (Altformat-Applier `apply_518g1.py` im
  Paketordner `518g1-fahrkamera`; die Spur ist der Worktree).
- `test518g1_host.cpp` (Host, g++): ALL PASS, 26 Prüfungen
  inkl. A1 (Bus im Blickkegel bei Orbit π/2 und π, Skalarprodukt
  Blickrichtung↔Bus > 0, normiert > 0,99) und A3 (Gnadenzeit
  1,5 s hält, Rückführung gegen 0, Halten bei |speed| < 2 und
  bei Stick). Orbit bleibt stehen, Nachzieh-Dämpfung,
  Teleport-Sprung, Tempo-Deckel wie zuvor.
- Ship (lokal, `lokal_lauf.py --type ship`, Tag
  `518g1-20261216-195655`, gegen V32): Median 16,48 ms im
  selben Harness (Basis V32: 17,1 ms) = Δ −0,62 ms, Gate
  +0,3 ms klar gehalten. `degraded_retries=0`, dropped/
  pkdrop/TLB = 0/0/0, GS 2048/2048 (Reserve 0 wie Basis),
  EE-Reserve 6.222.880 B. Der Lauf startete vor der
  V33-Freigabe gegen V32; der Code ist danach sauber auf
  V33 gemergt (525 berührt die Fahrkamera nicht), die
  Release-Messung bleibt maßgeblich.
- Fahrt (lokal, `--type fahrt`, Tag `518g1-20261216-210522`,
  gegen V33): Distanz 2085,59 m (> 2050 m), größter Schritt
  0,739 m, dropped/pkdrop/TLB = 0/0/0, `degraded_retries=0`,
  GS 2048/2048, EE-Reserve 6.215.232 B. Bilder `ride_mid.png`
  und `ride_end.png` gesichtet: Bulli aus der
  Verfolgerperspektive bei Tag, keine Dialogkarte; als
  Schaufensterbild `ride_end_full.png` (Anfahrt Kurve/
  Ortseingang, Sonne nicht im Bild).

## Hinweise

- `bulliLook` wird weiter mitgeführt (Alt-Offset/Klemmung),
  die Kamera liest aber den 518g1-Zustand.
- Der 17:30er Altformat-Branch `paket/518g1` (aus dem damaligen
  Applier) wurde nicht von Hand geändert; diese Git-Spur ist
  frisch von V29 angelegt und auf V30/V31 nachgezogen worden.
  Der Applier wurde seit der Branch-Anlage nur um den
  V29/509-Augen-Anker (C2-Variante) ergänzt.

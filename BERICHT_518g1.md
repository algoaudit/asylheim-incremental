# 518g1 — Fahrkamera: weiches Nachziehen + freier Orbit (Spur H)

BASIS=V33
Commit: edf91c1 (Merge V33) auf 6dc0c3a (Merge V32) / a102a75 (Merge V31)
merge_check: `518g1 OK Merge sauber auf V34` (Messbasis wie oben V32/V33)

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

## Geänderte Funktionen

- `updateBulliDriving`: Orbit-/Nachzieh-Aufruf je Fahr-Frame,
  Rückfederung entfernt, Reset beim Einsteigen (489) und Laden.
- `computeCameraPos` (Bulli-Zweig): `cyaw` aus dem 518g1-Zustand,
  Augenhöhe mit Tempo-Anteil.
- Neu: `feat_518g1.h` (`h518g1Drive518`, `h518g1CamYaw518`,
  `h518g1Reset518`, `h518g1SpeedBoost518`).

## Tests

- `test_518g1.py` (Applier auf V30/V31-Basis): ALL PASS
  (Altformat-Applier `apply_518g1.py` liegt im Paketordner
  `518g1-fahrkamera` der Patches; die Spur selbst ist der
  Worktree-Stand).
- `test518g1_host.cpp` (Host): ALL PASS (Orbit bleibt stehen,
  Nachzieh-Dämpfung, Teleport-Sprung, Tempo-Deckel).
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

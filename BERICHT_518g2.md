# 518g2 — Fußgänger weichen dem Fahrkorridor aus (Spur H)

BASIS=V35
Commit: 2ef9155 (Branch von V35 675fc48, `neues_paket.py 518g2`)
basis_check: `518g2 OK PAKET.json, geändert: feat_518g2.h, play469_main.cpp`
merge_check: `518g2 OK Merge sauber auf V35`

## Inhalt

Fährt der Bulli mit Tempo (|speed| ≥ 3 m/s), weicht ein
Fußgänger im Korridor vor dem Fahrzeug (bis 8 m voraus,
±2,2 m seitlich, auch rückwärts) einmalig 1,6 m zur Seite
aus — fort von der Fahrspur, plus 0,4 m in Fahrtrichtung —
und hält die Position 0,9 s (Auffrischung, solange der
Korridor hält). Währenddessen schaut er zum Fahrzeug.
Danach läuft er über das vorhandene Ziel-Lerp an seinen
Platz zurück: kein Sprung, kein Aufpoppen, kein Flackern.
Neue Logik in `feat_518g2.h` (Zustand je NPC, 28 Plätze);
cos/sin nur bei Fahrt ab 3 m/s, sonst nur Timer — zu Fuß
praktisch null Mehrkosten je Frame.

Vorrang-Regeln (Aufrufer-`canDodge`): Tote und
Off-Stage-NPCs, Verfolgung/Meute, Kampf-Reaktionen 488
(Stagger/Flee), Demenz phase, Tanz und Weste weichen nie —
Beamte in der Verfolgung und der Boxgegner bleiben
handlungsfähig.

## Geänderte Funktionen

- `updateGame` (Figuren-Schleife): Ausweich-Aufruf nach der
  488-Reaktionsstrecke (:26289), Blick zum Fahrzeug (:26353).
- `loadCheckpoint`: Reset aller Ausweich-Zustände (:8574).
- Neu: `feat_518g2.h` (`h518g2Dodge518`,
  `h518g2DodgeActive518`, `h518g2Reset518`).

## Tests

- `test_518g2.py` (Applier auf V35-Basis): ALL PASS
  (15 Prüfungen inkl. Idempotenz und Bruch-Abbruch;
  Paketordner `518g2-fussgaenger`).
- `test518g2_host.cpp` (Host, g++): ALL PASS (17 Prüfungen:
  Korridor links/rechts, Anker-Stabilität, kein Auslösen
  hinter/fern/seitlich/langsam/zu Fuß, Tempo-3-Schwelle,
  Rückwärtskorridor, Haltezeit 0,5 s hält und läuft aus,
  canDodge-Sperre und -Löschung, Index-Guard, Reset).
- Ship (lokal, `lokal_lauf.py --type ship` über
  `starte_lauf.py`, Tag `518g2-20261216-231500`, gegen V35):
  Median 16,89 ms, verdict PASS, `degraded_retries=0`,
  pct_realtime 93,2 %, dropped/pkdrop/TLB = 0/0/0,
  steady_max 29,25 ms, GS 2048/2048, EE-Reserve 6.196.736 B.
  Ein lokaler V35-Basis-Median ist in `basis_medians.json`
  noch nicht gespeichert (Δ folgt mit dem Basis-Store-Lauf
  des Integrators; gegen den V35-Freigabe-Median 17,24 ms
  (VPS) läge der Wert bei −0,35 ms). Die Release-Messung
  bleibt maßgeblich.
- Fahrt (lokal, `--type fahrt` über `starte_lauf.py`, Tag
  `518g2fahrt-20261216-232000`, gegen V35): Distanz
  2056,40 m (> 2050 m), größter Schritt 0,739 m,
  dropped/pkdrop/TLB = 0/0/0, `degraded_retries=0`,
  pct_realtime 84,2 %, GS 2048/2048, EE-Reserve 6.197.040 B.
  Bild `ride_end_full.png` gesichtet: Bulli zentriert aus
  der Verfolgerperspektive, keine Dialogkarte. Die
  Ausweich-Logik selbst ist per Hosttest belegt; die
  Fahrt-Route zeigt im Ausschnitt keine enge
  Fußgänger-Begegnung.

## Hinweise

- 518g1 (`bac68a6`, für V36 vorgemerkt) bleibt unverändert;
  518g2 läuft als eigene Spur auf V35 mit Ziel V37.
- Der Ausweich-Anker wird nur bei Korridor-Eintritt gesetzt
  (nicht je Frame nachgeführt), damit der Schritt genau
  1,6 m beträgt und nicht mit dem Fahrzeug mitwandert.

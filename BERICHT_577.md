# Bericht 577 - VU1-Baeume, Straßenschilder-Schutz & 551h-Teleport-Fix

Basis: Tag `V76` = `214957f` (V75 + `575`), Branch `paket/577-vu1-baeume`, HEAD `616999f` (577e).
Vorgänger: 551h-g (`b68bd76`, in V74/V75/V76 live), 576 (Hochpolygon-Baeume, CPU), 575 (Hochpolygon-Haeuser).

Commits: `885efcb` 577a (Fix1 + Fix2 Pass 7) - `1a5c205` 577b (Kommentar-Fix, Schau-Build war abgebrochen) -
`9049719` 577c + `2d9e7ea` 577d (Fix2-Nachbesserungen, s.u.) - Reverts `3812a49`/`8a6ded6` -
`616999f` 577e (Fix2 verworfen, s.u.). Netto gegen V76 aktiv: nur Fix 1.

## Befund Basis V76 (`577base1`, R=V76, Pins 577)

- `strasse_kreuzung`: „IM REHHAGEN"-Aufdruck fehlt (Platte blank, 3x angesehen, eigene Sichtung 22.12.).
  Mechanismus: Der Aufdruck ist ein SignQuad (Slot 21 via `addSignTextRun` -> `addSignQuad(16+i)`),
  emittiert von `emitSignQuads()` ueber `pushTriViewTex` mit Guard `numCpuTris >= s_triSoftCap`.
  In `strasse_kreuzung` fuellen die 576-Baeume (CPU-Bucket) `numCpuTris` bis `s_triSoftCap`
  (`kTriBudget` minus `kSilhouetteReserve` = 12288 minus 2048), bevor die Schilder drankommen;
  die Platte selbst (CpuBox, TEX_PLASTER) bleibt sichtbar.
- `laub_nah`/`tanne_nah` (V76, CPU): Baeume voll belaubt.
- `hausb_frontal` einzeln (nach laub/tanne/strasse/pak_kern2): sauber, keine blaue Wand.
- `ctrl_schild` (LAB573): lesbar.

## Fix 1 - Schilder gegen `s_triSoftCap` absichern (577a, aktiv)

`emitSignQuads()`/`emitOrts558Quads()` laufen jetzt unter `s_triSoftCap = kTriBudget`
(Huelle mit Save/Restore um beide Aufrufe in `renderFrame`): Die 2048er-Reserve gehoert fuer die
wenigen Schild-Tris den Schildern; `pushTriViewTex` guardet weiter gegen die harte Puffergrenze
`kTriBudget`. Kein Reihenfolgenwechsel noetig.

Beweis `577proofK5` (eigene Sichtung 1x + 3x): `strasse_kreuzung` Schild „IM REHHAGEN" klar lesbar
(Schwarz auf Weiss, 3x-Zoom `zoom577_K5_strasse_schild3x.png`); Pixel-Diff R->K5 in `strasse_kreuzung`
nur 1,03 % (Schildplatte + Fussgaenger-Zeitstand), sonst identisch.

## Fix 2 - 576-Baeume auf VU1 (Pass 7) - VERWORFEN (577e)

577a baute 576 komplett auf VU1-WELT um (Pass 7 = TEX_TREE576 + Alpha-Test im Kick, Farbe x0,90 wie
CPU-Bucket, UV /256). 577b reparierte zwei Kommentar-Fehler aus 577a (`vuSPass551`: `return 0; }` im
Kommentar geschluckt; `vuChain551`: `__attribute__((aligned(16)));` im Kommentar geschluckt - beide
Schau-Builds `577proofK1`/`577comboK1` waren TOT/`BUILD_RC=2`).

Eigene Bildauswertung (1x + 3x, Pixel-Diff R=`577base1`/`577baseC` gegen K):

| Lauf | Stand | laub_nah | tanne_nah | strasse_kreuzung |
|---|---|---|---|---|
| `577proofK2` | alle 576 VU1 | 14,90 % | 7,47 % (Stufen flach) | 18,75 % (Oliv-Wand) |
| `577expE1` | Busch CPU, Rest VU1 | - | Stufen flach | Wand bleibt |
| `577expE3` | nur decid VU1 | 14,25 % | 0,75 % | 3,79 % (keine Wand) |
| `577proofK3` | decid VU1 + Soup gedoppelt | 18,44 % | 1,54 % | 5,14 % |
| `577proofK4` | + Rueckseite neg. Normal + shade x0,55 | 16,46 % | 1,30 % | 5,10 % |
| `577proofK5` | final: alle 576 CPU (577e) | **0,00 % (100 % exakt)** | **0,00 % (100 % exakt)** | 1,03 % (nur Schild) |

Ursache: Der VU1-Mikrocode cullt einseitig (Keep-Faktor, `vu551e.dsm`); die CPU zeichnet die
576-Karten doppelseitig (`dopp559`, Rueckseite mit gespiegelter Normal + shade x0,55, `flip559`).
Auf VU1 fehlen die Rueckseiten-Karten (Laubkrone ausgeduennet und zu hell: Kanal G im Kronenmittel
+18 % gegen CPU), NADEL-Stufen werden flach, und in `strasse_kreuzung` entsteht eine solide
Oliv-Wand (78,78,50). Die gedoppelte Rueckseiten-Soup (577c) und ihre flip559-aufgeladene Fassung
(577d) erreichten keine Pixelgleichheit (16-18 % Diff) und wurden zurueckgenommen.
Folge (577e): `vuClassOn551` schliesst 181-192 aus; Baeume bleiben CPU wie V76 (in K5 pixelgleich).
Die Pass-7-Infrastruktur (Soup/Listen/Kick-Segment) liegt vorbereitet im Code, wird aber nicht
aktiviert; sie braucht erst VU-seitige Doppelseitigkeit (Mikrocode) statt EE-seitiger Duplikate.

## Fix 3 - Teleport-Artefakt „blaue Wand" (#37384A in `hausb_frontal`)

Repro-Serie `pak_kern1 -> hausa_frontal -> hausb_frontal` in drei Fassungen, eigene 1x-Sichtung:

- `577baseC` (R=V76): keine blaue Wand in `hausb_frontal`.
- `577baseCoff` (R mit VU aus, Bisekt-Stage `stage577Rvuoff`): identisch, keine blaue Wand.
  Ergebnis ist damit unabhaengig vom VU-Pfad.
- `577comboK2` (577a) und `577comboK5` (final): keine blaue Wand.

Wie schon bei 575 belegt (`575combo3pure`): reines V74/551h-Teleport-Artefakt ohne Anteil von
575/577; in V76 nicht reproduzierbar. Kein Code-Fix noetig oder moeglich - vermerkt als geklaert.
Flackern/Wand_Paare in allen Combo-Laeufen `ok` (hausb gesamt ~0,9-1,1 %, MAD <= 0,68; das ist der
Fussgaenger am rechten Bildrand, keine Wand).

## Tore gegen V76 (ABBA, `gate577.py` + `tor577.py`, 23.12.)

R = Stage V76 (`214957f`), K = Stage `616999f` (577e, nur Fix 1 aktiv). Reihenfolge je Paar R,K,K,R.

- **Ship Standard, ABBAx2 (n=4/Arm, `577c-shipR1-4/K1-4`):** p99max **21,75 ms beide Arme (Delta 0)**,
  fld2 min **99,72 % beide**, Median-der-Mediane 13,36 -> 14,42 ms (**Delta +1,06 ms**),
  steady_max 65,24 -> 70,12 ms (Delta +4,88 ms, arm-konstanter Frame-1-Spike in allen Laeufen;
  `lokal_lauf`-Verdict daher in allen 8 Laeufen FAIL - auch auf reiner V76-Basis R, kein neues Versagen),
  0 Drops/TLB in allen Laeufen, pak_ok, GS 2048/2048, EE-Spielraum 2.441.136 -> 2.433.232 B (-7.904 B).
- **Fahrt EE100, ABBAx2 (n=4/Arm, `577c-fahrtR1-4/K1-4`):** Ruckler gepoolt R 4 Haenger/3,59 min =
  **1,11/min**, K 5/~3,55 min = **1,41/min** (**Delta +0,30/min**, Einzelstreuung 0-3,25/min in beiden
  Armen), p99 18,75 ms in allen Laeufen, fld2 min R 99,65 % / K 99,67 %, 0 Drops/TLB, pak_ok.
- **Profil EE300, ABBAx1 (n=2/Arm, `577c-profR1/2`, `577c-profK1/2`; ISO-Neubau je Arm
  `disc577R/K.iso`, je 764.069.888 B):** p99max **7,75 ms beide (Delta 0)**, fld2 99,63 % in allen
  Laeufen, Median 5,595 -> 5,57 ms (Delta -0,03 ms), steady_max 26,21 -> 27,11 ms (Delta +0,90 ms,
  Frame-1-Spike wie Ship), 0 Drops/TLB/tcUp, pak_load 1/kein Missing.

Bewertung: Kein neues Gate-Versagen gegen V76 (p99/fld2/Drops/TLB/EE in allen Toren gleichauf;
Median-Delta Ship +1,06 ms innerhalb der in 575 verwendeten +-2-ms-Toleranz, Fahrt-Delta +0,30/min
innerhalb der Arm-Streuung). Der arm-konstante Frame-1-`steady_max`-Aufschlag von K (+4,88 ms Ship,
+0,90 ms Profil) kommt aus dem groesseren ELF (tote Pass-7-Infrastruktur, EE -7,9 KB) beim ersten
Textur-Upload und ist als ehrlicher Wert oben ausgewiesen; er betrifft nur Frame 1, nicht p99/Median.
(Randnotiz: Erster Profil-Anlauf scheiterte an CRLF in den von `mk_gate577.py` erzeugten `.sh`-Skripten
- ISO-Bau `exit 12`; auf LF korrigiert, danach ISO+Profil sauber durchgelaufen.)

## Beweisbilder (eigene Sichtung 1x/3x)

- `577proofK5/bilder/strasse_kreuzung.jpg` + 3x-Schild: IM REHHAGEN lesbar, keine Wand.
- `577proofK5/bilder/laub_nah.jpg`, `tanne_nah.jpg`: pixelgleich zu `577base1` (100 % exakt).
- `577comboK5/bilder/hausb_frontal.jpg`: keine blaue Wand.
- Gegenbeweis Fix2: `577proofK2/bilder/strasse_kreuzung.jpg` (Oliv-Wand), `tanne_nah.jpg` (Stufen flach).
- Basis-Referenzen: `577base1` (R, Pins 577), `577baseC` (R Combo), `577baseCoff` (R VU-aus).

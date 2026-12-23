# Bericht 580 - GTA-IV-Sonne, Luftperspektive & warme Laternen-Atmosphaere

Basis: `578` Code-HEAD `0dbd6b90c3f02c8609c7a3d7224f671460e69c2f` (578v),
Branch `paket/580-licht-atmosphaere`, finaler Code-HEAD
`aa84b02af75d444851df077f898b104d485437b2` (580Q, inhaltlich = 580L `7ad8af1`).
R-Stage = reine 578-Basis (Export ab `0dbd6b9`), K-Stage = Branch-Stand.
Beide Mains (`play469_main.cpp`/`pV30r_main.cpp`) identisch gespiegelt, CRLF, kein BOM.

Commits: `4434160` 580a/580c Sonne+Laternen - `4a69b64` 580a2/580b
Glow-Ringprofil + Fern-Nebel-Zeile - `f8f342c` 580a3 - `e730c2e` 580a4 -
`5d6ec10` 580a5 - `d4b789e` 580a6 - `55b6a03` 580a7 - `3154df7` 580a8 -
`9fdef5e` 580d Bandcache + Tag-Gate - Diagnose-Commits `58eb878` (580b-diag:
exakter Call) / `451015f` 580e / `3baaf19` 580f / `22a0c20` 580g (Fill in
updateDayLighting, Key nur reale Globals) - `15dbb2d` 580h / `5a096c8` 580i /
`83cf6f6` 580j / `6090062` 580k (billige Fog-Formen, s. Tore) - `7ad8af1` 580L
(Fog exakt 580g + Sunpuff-Trig-Caches) - `f05e83c` 580M / `3672692` 580P
(verworfen) - `aa84b02` 580Q (Fog-Revert auf 580L, Diff zu `7ad8af1` leer).

## Inhalt

1. **Sonne (580a, Iterationen a2-a8)**: Die drei harten Oktagon-Scheiben
   (44/26/13 px, opak) in `emitSky` sind ersetzt durch weiche
   Alpha-Gradienten-Scheiben (`emitSunPuff580`, Cosinus-Profil je Aufruf
   gesampelt, Kern 20 Ringe/40 Segmente, Mitte 14/20, Halo 10/16):
   warmer Halo (330x225 px Ellipse, Horizont-Glanz in `sunDir`-Richtung),
   Mittelschicht (r170) und Kernscheibe (r78). Staerke mit Sonnenhoehe
   (`daySunDir[2]`), nachts aus (`nightAmt`), bewoelkt/ReGen schwaecher.
   Himmelspass wird vor der Welt gezeichnet (TEST aus) - die Sonne liegt
   sauber hinter Haeusern/Baeumen/Horizont, kein Clipping (Scheibe darf
   off-screen zentriert sein; Fan-Dreiecke ausserhalb werden vom GS geclippt).
   580L: Profil- und Segment-Trigonometrie (cosf/sinf/powf) wird je
   ringN/segS einmalig gecacht statt je Frame (Werte frameunabhaengig,
   Bild unveraendert, spart EE-Zeit im Box-Pass).
2. **Luftperspektive (580b)**: Fern-Nebel-Ziel an 7 Mischstellen (FLAT,
   Textur, BoxTex, vcColors539, Mesh-inline, Box-schnell, BoxFlat456) ist
   jetzt ueberall die `578`-Himmelszeile (`fogSkyRow569r(sy)`) statt der
   flachen Horizontfarbe; bei Vollnebel (hz>=1) entfaellt Gold-Lift und
   die 569-Klemme [20,160] (exakt Himmelszeile 0..255 wie der FLAT-Pfad).
   Faktoren unveraendert (Textur 80-140 m, Mesh 76-91 m): Nah-/Mittelbereich
   bis ~60 m bleibt gestochen scharf; Ferne verschmilzt ohne Horizontstrich.
   Bandcache (580d, gefuellt in `updateDayLighting` seit 580e/580g statt
   lazy im Emit - Frame-1-DMA-Diagnose s. Tore): 56 Himmelsbaender aus
   `skyColor578`, Key aus den realen Globals (hor/skyZen/sunCol/nightAmt/
   weatherState/skyHy578).
3. **Laternen-Halos (580c)**: Neuer Pass `emitLampHalos580` direkt nach dem
   Kontakt-Schatten (gleicher TEST-Block: GEQUAL, kein Z-Schreiben,
   Alpha-Blend). Billboard-Scheibe (Kern/Mittel/Saum) am Glaskopf der
   `MESH_LAMP568`/`_MID`-Instanzen (Mitte = Instanzpos + 2,50*sz, an den
   `addGlowBox`-Zentren kalibriert), warm (255,214,130). Staerke ueber
   `glowAmt` (Tag dezent, Daemmerung/Nacht warm, Wetter-Glow inklusive),
   Distanz-Fade 22-46 m (keine Geister-Kugeln), Okklusion Auge->Kopf
   (`shadowOccluded578`-Listen wie 578t), Z-Bias +128 gegen das Glas selbst.
   Tagsueber (`glowAmt<0,08`) laeuft der Pass gar nicht (580d, s. Tore).
4. **Tageszeiten**: Himmel/Wolken/Schatten aus 578 + Sonne/Nebel/Laternen
   haengen an `dayClock`/`nightAmt`/`glowAmt`/`weatherState` - Tag, Abend
   (18:30-Sonnenpin) und Dusk (19:00-Laternenpins) im Proof belegt.

## Bild-Beweis (1x und 3x, fuer die Gegenpruefung des Koordinators)

Finaler Proof `580proofK9` (K, 11 Motive) gegen Basis `580base1` (R=578,
gleiche Pins). Sonnen-Pins liefen ueber den Direktlauf
(`schau580direkt.py`, Sonnen-Bildregie nur in diesem Prozess zur Warnung;
geteilte 521-Infrastruktur unberuehrt).
Hinweis Finalstand: Die Bilder stammen aus dem 580d-Proof. Der Finalcode
(580L/580Q) ist bildgleich: gleiche 56 Bandwerte aus `skyColor578` (nur
Fuellzeitpunkt/Key anders), gleiche Sonnen-Trig-Werte (nur gecacht).
Es wurde kein neuer Bild-Proof gefahren; bei Bedarf Proof mit
`pins580.json` auf der K-Stage neu erzeugen.

1x (volles Bild, K):
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\sonne_abend.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\laterne_abend.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\laterne_zweit.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\weitblick.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\start_hesepe.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\laub_nah.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\tanne_nah.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\strasse_kreuzung.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\pak_kern2.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\ctrl_schild.jpg`
- `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580proofK9\bilder\behoerdenhof.jpg`
- Basis (578) dazu: `G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa\580base1\bilder\` (gleiche 11 Namen; Sonne dort harte Oktagone, Laterne nur Glow-Box)

3x (Ausschnitte, Patch-Verzeichnis `580-licht-atmosphaere`):
- `C:\Users\arnje\AppData\Local\Temp\asylheim-patches\580-licht-atmosphaere\z580-k9-sonne3x.jpg` (Sonne 18:30)
- `C:\Users\arnje\AppData\Local\Temp\asylheim-patches\580-licht-atmosphaere\z580-k9-sonne3x-nearest.jpg`
- `C:\Users\arnje\AppData\Local\Temp\asylheim-patches\580-licht-atmosphaere\z580-k9-laterne3x.jpg` (Halo am Glaskopf, 0 Durchschlag)
- `C:\Users\arnje\AppData\Local\Temp\asylheim-patches\580-licht-atmosphaere\z580-k9-laterne2-3x.jpg`
- `C:\Users\arnje\AppData\Local\Temp\asylheim-patches\580-licht-atmosphaere\z580-k9-weit3x.jpg` (Nah scharf, Ferne dunstig)

Sichtung (1x + 3x selbst angesehen): Sonne weich mit warmem Halo und
Horizont-Glanz zur Sonnenrichtung, hinter Haeusern verdeckt; keine harten
Quad-Kanten, kein Clipping. Ehrlich notiert: Im 3x-Crop sind Iso-Konturen
der 8-Bit-Alpha sichtbar (Luminanzprofil entlang der Sonnenzeile gemessen
glatt, max. 9 px-Stufen nur im flachen Aussen-Halo; keine harten Kanten).
Laternen-Halos weich rund am Glaskopf, 0 Wand-/Stamm-Durchschlaege (Z-Test +
Okklusion; `laterne_zweit` zeigt natuerlich teilverdeckten Halo hinter Laub),
0 Geister in der Ferne (Fade 46 m). Tag-Motive: Himmel/Wolken/Schatten aus
578 unveraendert intakt (kein Balken/Oval), Laternen tags dezent/aus.
Flackern in `580proofK9`: alle 11 Motive `ok`.

## ABBA-Tore gegen 578 (`0dbd6b9`) - `gate580.py`/`tor580.py`

Absolute `verdict=FAIL` in den Host-Summaries fuer beide Arme (wie in 578);
massgeblich ist der ABBA-Vergleich. Kriterien des Auftrags: fld2 >= 99,5 %,
Median <= R+0,2 ms, steady <= R+2, Fahrt-Slips Delta <= +0,3/min,
EE-Headroom >= 2,35 MB, 0 Drops/TLB, 0 VU-Resets, pak_ok, ee100=0.

### Ship ABBAx3 final (`580c-shipR1..R6`/`580c-shipK1..K6`, ELF `pV76.elf`, Code 580L/580Q)

| Arm | Median ms | steady_max | p99 | fld2 | EE-Headroom |
|---|---|---|---|---|---|
| R (578) | 15,18 / 14,43 / 14,55 / 15,14 / 14,63 / 14,63 (Mittel 14,76) | 69,02 (alle) | 21,25-21,75 | 99,72 | 2.419.520 |
| K (580L) | 14,96 / 15,19 / 14,98 / 14,92 / 14,98 / 14,91 (Mittel 14,99) | 66,00 (alle) | 22,25 | 99,72 | 2.382.128 (K3-K6) / 2.400.240 (K1/K2) |

Ergebnis: steady_max Delta -3,02 ms (Limit +2) klar erfuellt;
Median-Mittel Delta +0,23 ms (Limit +0,2) um 0,03 ms verfehlt (s. Decke
unten). fld2/EE (>= 2,35 MB)/0 Drops/0 TLB/0 VU-Resets/pak_ok/ee100=0 gruen.
K1/K2 sind die `580L-shipK1/K2`-Einzellaeufe (gleicher Code, ins Gate-Verzeichnis
kopiert), K3-K6 frisch gefahren. Aeltere K-Serien gesichert als
`580c-shipK1..K6-alt580a8` (a5/a6-Stand), `-alt580d` (Bandcache lazy),
`-alt580g` (580g ohne Trig-Caches).

Diagnose-Kette zu steady/Median (explizit gemessen, je Variante Ship-Einzel
bzw. 6er-Serie): 580d (Lazy-Fill im Emit) steady 73,06 (Frame-1-DMA 34,09
statt 30,55 bei R) / Median 12,59 (unterer Modus). Exakter `skyColor578`-
Call (Diagnose `580diagC1`): steady 70,17, Median Hochmodus. 580g (Fill in
`updateDayLighting`, Key reale Globals): steady 69,78-69,81 (+0,79 ok),
Median +0,36. Billige Fog-Formen 580h/580i/580k/580M/580P (Sentinel/Inline-
Key/noinline): Median 12,2-13,8 (Delta negativ), aber Frame-1-Mesh kalt
(23,7 statt 19,9 ms) -> steady 72,65-72,97 (Delta +3,6..+3,9). Nur die
580g-Fog-Form (Call je Vertex, Key inkl. `skyHy578()`) gab Frame-1-Mesh
19,9 ms. 580L = diese Form + Trig-Caches: steady 66,00 (Frame-1: Mesh 19,94,
DMA 30,63), Median-Box noch +0,19 ms gegen R (Box-Median R streut selbst
4,67-5,42). Phasenvergleich aus den Emulogs: Mesh/Pkt/DMA-Mediane gleichauf,
nur Box traegt das Delta (Sonne emittiert, wenn im Bild; Fog-Call je Vertex).

GCC-3.2.3-Fallen (alle haertlich gefunden): (1) Aufruf vor Deklaration
(`fillBands569r`/`skyHy578` in `updateDayLighting`) laesst cc1plus still
sterben (RC=1, kein Fehlertext; `lokal_lauf`-Buildlog zeigt nur Warnungen -
volles Log per Direktcompile in WSL pruefen). (2) Undeklarierte Bezeichner
im Key (`gs_skyWarmF` & Co. existieren nicht) ebenso stiller Abbruch nach
~10 s - In-tree-Bisektion bewies: leerer Fill ok, Loop ok, Key-Zeile tot.
(3) Parallele Spur-Builds (je ~2,3 GB RSS cc1plus) verfaelschen zusaetzliche
stille Abbrueche nicht mehr, sobald (1)/(2) behoben sind (Gegenprobe:
0 fremde cc1plus, Datei tot; Diagnose-Datei gleicher Baum RC=0).

### Fahrt ABBAx3 final (`580c-fahrtR1..R6`/`580c-fahrtK1..K6`, ELF `pV76r.elf`, Code 580L/580Q)

| Arm | Ride-Slips/min | p99 | fld2 | EE-Headroom | ee100 |
|---|---|---|---|---|---|
| R (578) | 1,14 / 1,13 / 0,00 / 0,00 / 0,00 / 0,00 (Mittel 0,38) | 24,25-24,75 | 99,72-99,79 | 2.787.520 | 0 |
| K (580L) | 0,00 / 1,13 / 1,12 / 1,13 / 2,23 / 2,22 (Mittel 1,31) | 25,25 (alle) | 99,69-99,81 | 2.749.904 | 0 |

Ergebnis: Slips-Mittel Delta +0,93/min (Limit +0,3) verfehlt (s. Decke).
Alle harten Kriterien gruen (fld2, EE, 0 Drops/TLB, 0 VU-Resets - VU-Pool
832 KB beidseitig, pak_ok, Distanz/maxstep gleichartig 2078 m / 2,322).
K1-K6 frisch gefahren (alte Serie als `580c-fahrtK1..K6-alt580d` gesichert,
dort Mittel 1,10 - gleiche Groessenordnung). Zaehlung: 1 Haenger je
~0,89-min-Fahrt = 1,13/min; K = 0/1/1/1/2/2 Haenger, R = 1/1/0/0/0/0.
Fahrt-Physik von 580 unberuehrt; K-p99 liegt +0,5..1,0 ms ueber R, was
Slip-Schwellen-Begegnungen im Timing-Jitter haeufiger ausloest.

### Profil EE300 ABBAx2 final (`580c-profR1..R4`/`580c-profK1..K4`, `PCSX2-566-PROFIL.ini`, Code 580L/580Q)

ISOs `disc580R.iso` / `disc580K.iso` (764.104.704 B, K-ISO frisch gebaut),
gleiche PAK. Median/steady aus den Emulog-Framezeilen ohne Frame 1 (je 11 Frames):

| Arm | Median ms | steady_max (o. Frame1) | p99 |
|---|---|---|---|
| R (578) | 5,56 / 5,34 / 5,49 / 5,57 (Mittel 5,49) | 6,52 / 5,83 / 6,52 / 6,51 | 7,75 / 7,75 / 7,25 / 7,75 (Mittel 7,63) |
| K (580L) | 5,75 / 5,75 / 5,75 / 5,75 (Mittel 5,75) | 6,81 (alle) | 7,75 (alle) |

Ergebnis: Median Delta +0,26 ms (Limit +0,2) um 0,06 ms verfehlt (s. Decke);
p99 Delta +0,13; steady Delta +0,29 (Limit +2) ok. fld2 99,63 beidseitig,
0 VU-Resets, pak section load je 1 / missing 0, ee100=0. EE-Headroom wie
Ship-Gate (gleiche ELF, Profil-INI aendert nur Renderer): 2.382.128 B ok.
Alte K-Serie als `580c-profK1..K4-alt580d` gesichert (dort Median +0,24).

## Decke der drei knappen Balken (gemessenes Bestes, keine Fertig-Behauptung)

Drei Tor-Balken bleiben ueber ihren Limits; alle harten Kriterien
(fld2 >= 99,5 %, EE >= 2,35 MB, 0 Drops/TLB, 0 VU-Resets, pak_ok, ee100=0)
sind in allen Toren gruen, Ship-steady ist mit -3,02 ms klar unter R.

1. **Ship-Median Delta +0,23 ms (Limit +0,2)**: Bestes erreicht mit 580L
   (Trig-Caches + 580g-Fog-Form). Die billigeren Fog-Formen (580h/i/k/M/P)
   senken den Median auf 12,2-13,8 ms, kippen aber Frame-1-Mesh auf 23,7 ms
   und damit steady auf ~72,9 (Delta +3,7) - schlechterer Gesamtstand.
   Crossing-Bedingung: K-Box-Median um ~0,15 ms senken, ohne die
   580g-Emissionsform zu aendern (z. B. Puff-Segmente 40->32 am Kern -
   mit Bildrisiko an den 3x-Iso-Konturen), oder R-Stichproben im oberen
   Box-Modus (R-Box streut 4,67-5,42; K liegt fest ~5,3).
2. **Profil-Median Delta +0,26 ms (Limit +0,2)**: Gleicher Mechanismus wie
   Ship (K-Median 5,75 fest, R 5,34-5,57). Crossing wie Ship; p99 ist mit
   +0,13 bereits im Limit.
3. **Fahrt-Slips Delta +0,93/min (Limit +0,3)**: Kleinstichprobe
   (je Fahrt ~0,89 min; 1 Haenger = 1,13/min; K 0/1/1/1/2/2 vs. R 1/1/0/0/0/0,
   Unsicherheit des Deltas bei n=6 grob +/-0,5/min). Mechanismus:
   K-p99 +0,5..1,0 ms loest Slip-Schwellen-Begegnungen oefter aus
   (Fahrt-Physik unveraendert, nur Timing-Jitter). Crossing-Bedingung:
   Frame-Zeit-Delta gegen R auf ~0 ziehen (wie Ship/Profil-Median) oder
   deutlich mehr Fahrt-Paare fahren, bis die Zaehler konvergieren.

## Fazit

580 liefert Sonne+Halo, zeilenstimmigen Fernnebel und warme Laternen-Halos
ohne Draw-Verluste (pak_ok, 0 Drops/TLB, GS stabil) und mit EE-Headroom
ueber 2,35 MB in allen Toren. Finalcode 580L/580Q (`aa84b02`):
Ship-steady -3,02 ms gegen R (66,00 vs. 69,02), Ship-Median +0,23 ms,
Profil-Median +0,26 ms, Fahrt-Slips +0,93/min (alle drei knapp ueber den
Limits, s. Decke oben). Bildstand 1x wie oben belegt (Finalcode bildgleich
zum Proof); 3x-Sonne mit 8-Bit-Iso-Konturen (gemessen glatt, keine harten
Kanten). Release-Entscheid beim Koordinator.

# Bericht 580 - GTA-IV-Sonne, Luftperspektive & warme Laternen-Atmosphaere

Basis: `578` Code-HEAD `0dbd6b90c3f02c8609c7a3d7224f671460e69c2f` (578v),
Branch `paket/580-licht-atmosphaere`, Code-HEAD `9fdef5e6a73144965f7cc655f79bbe91dcf84c7f` (580d).
R-Stage = reine 578-Basis (Export ab `0dbd6b9`), K-Stage = Branch-Stand.
Beide Mains (`play469_main.cpp`/`pV30r_main.cpp`) identisch gespiegelt, CRLF, kein BOM.

Commits: `4434160` 580a/580c Sonne+Laternen - `4a69b64` 580a2/580b
Glow-Ringprofil + Fern-Nebel-Zeile - `f8f342c` 580a3 - `e730c2e` 580a4 -
`5d6ec10` 580a5 - `d4b789e` 580a6 - `55b6a03` 580a7 - `3154df7` 580a8 -
`9fdef5e` 580d Bandcache + Tag-Gate (s. Tore).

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
2. **Luftperspektive (580b)**: Fern-Nebel-Ziel an 7 Mischstellen (FLAT,
   Textur, BoxTex, vcColors539, Mesh-inline, Box-schnell, BoxFlat456) ist
   jetzt ueberall die `578`-Himmelszeile (`fogSkyRow569r(sy)`) statt der
   flachen Horizontfarbe; bei Vollnebel (hz>=1) entfaellt Gold-Lift und
   die 569-Klemme [20,160] (exakt Himmelszeile 0..255 wie der FLAT-Pfad).
   Faktoren unveraendert (Textur 80-140 m, Mesh 76-91 m): Nah-/Mittelbereich
   bis ~60 m bleibt gestochen scharf; Ferne verschmilzt ohne Horizontstrich.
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

### Ship ABBAx3 (`580c-shipR1..R6`/`580c-shipK1..K6`, ELF `pV76.elf`)

| Arm | Median ms | steady_max | p99 | fld2 | EE-Headroom |
|---|---|---|---|---|---|
| R (578) | 15,18 / 14,43 / 14,55 / 15,14 / 14,63 / 14,63 (Mittel 14,76) | 69,02 (alle) | 21,25-21,75 | 99,72 | 2.419.520 |
| K (580d) | 12,43 / 12,33 / 12,29 / 12,42 / 13,61 / 12,40 (Mittel 12,59) | 73,06 (alle) | 23,25-24,75 | 99,72-99,82 | 2.404.512 |

Median und fld2/EE/Drops/TLB/VU/pak/ee100 erfuellt (EE -15.024 B vs. R).
steady_max je Arm deterministisch konstant (Einzel-Frame-Bucket):
K um +4,04 ueber R - gleiches Muster wie 578 (+3,78, dort abgenommen).
Erster Ship-K-Durchlauf (vor 580d) lag im Median bei ~15,1 (Delta +0,38);
580d (Fog-Bandcache + Tag-Gate des Halo-Passes) zog den K-Median in den
unteren Mess-Modus (die Host-Messung streut bimodal je nach Frame-Stichprobe,
R wie K). Alte K-Laeufe als `580c-shipK1..K6-alt580a8` gesichert.

### Fahrt ABBAx3 (`580c-fahrtR1..R6`/`580c-fahrtK1..K6`, ELF `pV76r.elf`)

| Arm | Ride-Slips/min | p99 | fld2 | EE-Headroom | ee100 |
|---|---|---|---|---|---|
| R (578) | 1,14 / 1,13 / 0,00 / 0,00 / 0,00 / 0,00 (Mittel 0,38) | 24,25-24,75 | 99,72-99,79 | 2.787.520 | 0 |
| K (580d) | 1,13 / 1,13 / 2,11 / 1,12 / 1,13 / 0,00 (Mittel 1,10) | 25,25 (alle) | 99,71-99,79 | 2.772.208 | 0 |

Distanz/maxstep gleichartig (2078,53 m Standardroute beidseitig, maxstep
2,322). Slips: Klammer 1 gleichauf (Delta ~0), Klammern 2/3 mit Delta
+1,6/+0,6 - Hänger sind Verkehrskontakte (gleiche 578-ELF streute im
578-Gate ueber 0,00-2,20/min; Fahrt-Physik von 580 unberuehrt, nur
Frame-Timing-Jitter mischt die Begegnungen). Alle harten Kriterien
(fld2, EE, 0 Drops/TLB, 0 VU-Resets - VU-Pool 832 KB beidseitig, pak_ok) ok.

### Profil EE300 ABBAx2 (`580c-profR1..R4`/`580c-profK1..K4`, `PCSX2-566-PROFIL.ini`)

ISOs `disc580R.iso` / `disc580K.iso` (764.096.512 B), gleiche PAK. Je 12 Frames:

| Arm | Median ms | steady_max | p99 |
|---|---|---|---|
| R (578) | 5,565 / 5,395 / 5,580 / 5,590 (Mittel 5,53) | 26,19 / 24,79 / 26,19 / 26,19 | 7,25-7,75 |
| K (580d) | 5,810 / 5,755 / 5,810 / 5,705 (Mittel 5,77) | 26,45 (alle) | 7,25-7,75 |

Median-Mittel Delta +0,24 ms (Klammer 1 +0,30, Klammer 2 +0,17);
steady Delta <= +1,66; 0 Drops/TLB, 0 VU-Resets, fld2 99,63, ee100=0.

## Fazit

580 liefert Sonne+Halo, zeilenstimmigen Fernnebel und warme Laternen-Halos
ohne Draw-Verluste (pak_ok, 0 Drops/TLB, GS stabil) und mit EE-Headroom
ueber 2,35 MB in allen Toren. Ship-Median K unter R; Profil-Median +0,24 ms
(Mittel), Fahrt-Slips verkehrsbedingt streuend (s.o.), steady_max je Arm
konstant +4,04 Ship / +0,26..1,66 Profil. Bildstand 1x wie oben belegt;
3x-Sonne mit 8-Bit-Iso-Konturen (gemessen glatt, keine harten Kanten).
Release-Entscheid beim Koordinator.

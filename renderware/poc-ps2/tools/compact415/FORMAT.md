# 397-CODEC HPC1: verlustfreies blockweises PCM-Format

Ziel: Disc-Audio (PCM16 mono, 22050 Hz) in HESEPE.PAK kleiner speichern,
ohne einen einzigen Sample zu aendern (bitgenau). Decoder: leichter
C++98-Code (`hpcm.h`), Integer-Arithmetik, kein Heap, fester Zustand
(~300 B), Eingabe ueber Lese-Callback in 256-B-Haeppchen. Encoder laeuft
nur auf dem PC (`hpcm_enc.h`, Kandidatenwahl je Block exakt nach Bits).

## Einbettung in HSPK (kompatibel zum alten Format)

- Der HSPK-Kopf bleibt 36 Bytes: `HSPK`, Version 1, Spalten, Zeilen,
  Trackzahl, Audioverzeichnis-Offset, Satzanzahl, dann `@28` und `@32`.
  Beide Felder sind in alten PAKs `0` (vom alten Loader nicht gelesen).
- Neues PAK setzt `@28 = 0x31435048` ("HPC1" in LE-Lesart). `@32` bleibt
  `0` (reserviert). Der neue Loader liest das Tag beim Audio-Open per
  Seek auf `@28` (nicht in `pakReadHeader`: dort folgt der Geo-Index aus
  377 sequentiell ab Offset 28 - ein Extra-Read wuerde ihn verschieben).
  `s_pakCodec397` wird nur bei diesem Tag gesetzt; sonst gilt der alte
  Roh-Pfad unveraendert (altes HSPK laeuft bytegleich wie in 384).
- Verzeichnis (`<IIB3x`, 12 B je Track) bleibt unveraendert: Offset zeigt
  auf den ersten Codec-Block des Tracks, Samples = unkomprimierte
  Samplezahl, Sender-Byte unveraendert. Geo-Sektionen bleiben Rohdaten.
- Ein alter Loader auf einem neuen PAK spielt die HPC1-Bloecke als PCM
  (falsch) - wie bei jeder Format-Erweiterung. Rueckwaerts kompatibel ist
  nur: neuer Loader + altes PAK.

## Blockformat

Ein Track ist eine Folge von Bloecken zu hoechstens 2048 Samples
(4 KB roh, ~0,09 s); nur der letzte Block eines Tracks darf kuerzer sein.

| Byte | Inhalt |
|---|---|
| 0 | Modus (0..5, s. u.) |
| 1 | Parameter: Bits 0-4 Rice-k (0..31); Bits 5-7 Praediktor (RICE) bzw. LPC-Ordnung (LPC) |
| 2-3 | nsamp (uint16 LE, 1..2048) |
| 4-5 | Payload-Laenge in Bytes (uint16 LE, ohne Header) |

| Modus | Payload | Bedeutung |
|---|---|---|
| 0 RAW | `2*nsamp` B PCM LE | unkomprimiert (Fallback, nie groesser als roh + Header) |
| 1 RICE | Rice-Bits | Residual `Sample - Praediktor`, zigzag, Rice-k aus Param |
| 2 SILENCE | leer | alle Samples 0 |
| 3 CONST | 2 B Sample LE | alle Samples gleich |
| 4 | - | reserviert (Decoder: Fehler) |
| 5 LPC | `2*order` B Koeff. + Rice-Bits | LPC-Residual; Koeff. Skala 4096, `coef[0]` zum juengsten Sample |

Rice-Code (MSB zuerst, Byte-Auffuellung mit 0-Bits): Quotient
`q = v >> k` als `q` Eins-Bits gefolgt von einer Null, dann `k` Restbits.

## Praediktoren

Historie `h[0]` = juengster, `h[1]`, `h[2]`, `h[3]` aeltere Samples.
Sie startet bei jedem Block bei `0` (Blockunabhaengigkeit, s. u.):

- 0: `0`
- 1: `h[0]`
- 2: `2*h[0] - h[1]`
- 3: `3*h[0] - 3*h[1] + h[2]`
- LPC (Ordnung 2..4): `sum(coef[j]*h[j]) / 4096`, symmetrisch gerundet
  (`acc>=0 ? (acc+2048)>>12 : -(((-acc)+2048)>>12)`, identisch auf EE und PC).
  Koeffizienten werden vom Encoder per Levinson bestimmt, auf
  `[-8192,8192]` begrenzt (Acc im Decoder sicher int32).

Der Encoder probiert je Block RAW, RICE mit Praediktor 0..3, LPC 2/3/4
(jeweils mit exakt gezaehlten Bits und naheliegendem optimalem k) sowie
SILENCE/CONST (nur exakt) und schreibt das Kleinste. Residuen werden
immer aus den originaalen Samples gebildet, die der Decoder rekonstruiert
(bitgenau gleicher Zustand, keine Drift).

## Seek und kleine Lesepuffer

- Jeder Block ist ab seiner Header-Position allein dekodierbar
  (Historie 0, keine Querverweise). Seek auf beliebige Blockgrenzen und
  `hpcmSkipBlock` sind sicher; Track-Seek ueber das Verzeichnis wie bisher.
- Der Decoder liest ueber einen Callback mit 256-B-Puffer (`hpcm.h`:
  `hpcmReadFile` fuer `FILE*`). Der Loader dekodiert in die vorhandenen
  Ringpuffer (`PAK_RING_SPL`): Erstfuellung und Nachfuellung (max.
  4 Bloecke = 8192 Samples je Aufruf, wie bisher max. 2x16 KB).

## Decoder-API (`hpcm.h`, C++98, header-only)

- `hpcmInit(&dec, fn, ctx)` - Zustand zuruecksetzen (Trackstart).
- `hpcmDecodeBlock(&dec, out, outCap)` - 1 Block; Rueckgabe Samples,
  `0` = sauberes Trackende, `-1` = Fehler (Strom abgebrochen/ungueltig;
  danach nicht mehr synchron, Loader beendet den Track).
- `hpcmSkipBlock(&dec)` - 1 Block ueberspringen (Payload-Laenge).

## Loop-Befund (warum kein Copy-Modus)

Vorab-Analyse der V19-Daten (Skripte `analyse*.py` in diesem Paket):
0 angrenzende identische 2048er-/4096er-Bloecke, 11 duplizierte
2048er-Bloecke von 235.133 (0,005 %), 0 volle Silence-/Const-Bloecke,
keine exakte Ganz-Track-Periode und keine Suffix-Schleife in irgendeinem
der 390 Tracks. Ein Loop-/Copy-Modus wuerde auf V19 exakt 0 Bytes sparen;
Modus 4 bleibt dafuer reserviert.

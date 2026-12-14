#!/usr/bin/env bash
# Telefon-Sprache fuer das Telefon-Side-Event erzeugen (Hannel-Ohre).
#
# Stimme: Microsoft Hedda Desktop, Culture de-DE, Female (Windows-SAPI5,
# System.Speech.Synthesis.SpeechSynthesizer). Geprueft auf dem Windows-
# Rechner: Name "Microsoft Hedda Desktop", Culture de-DE, Gender Female.
# NIEMALS eine en-US-Stimme verwenden. Die fruehere Flite-Stimme "slt"
# (ffmpeg-Filter flite, englisch) ist ersetzt: sie sprach den deutschen
# Satz mit englischem Akzent. Auf diesem Linux-Rechner gibt es kein
# espeak-ng/piper/pico2wave/edge-tts und kein de-DE-SAPI; die Synthese
# laeuft daher auf Windows, dieses Skript macht die Nachbearbeitung.
#
# Windows-Synthese (PowerShell, einmalig, erzeugt die Quell-WAV):
#   Add-Type -AssemblyName System.Speech
#   $s = New-Object System.Speech.Synthesis.SpeechSynthesizer
#   $s.SelectVoice('Microsoft Hedda Desktop')   # de-DE, Female
#   $s.Rate = 2; $s.Volume = 100
#   $s.SetOutputToWaveFile('wav\telefon_hannel_ohre_hedda.wav')
#   $s.Speak('Hallo Tennis, hier ist Hannel-Ohre. Du, ich ruf später nochmal an, tschüss!')
#
# Nachbearbeitung (dieses Skript, ffmpeg + python3):
#   highpass 120 Hz, lowpass 6500 Hz, leichter Presence-EQ (1,2 kHz/+2 dB
#   und 3 kHz/+1,5 dB, warme Telefon-Praesenz), Stille am Anfang/Ende auf
#   50 ms trimmen, loudnorm TP=-3 dB, dann exakter Peak auf -3 dBFS,
#   Null Clipping, kurze 25-ms-Fades gegen Klicks.
# Zielformat: 22050 Hz, 16 Bit signed little-endian, Mono (pcm_s16le).
# Ergebnis: wav/telefon_hannel_ohre.wav, out/telefon_hannel_ohre.pcm und
# ../telefon_pcm.h (Symbole kTelefonSamples/kTelefonPcm wie bisher).
# Fehlt ffmpeg oder die Hedda-Quelldatei: ehrlicher BLOCKER, Abbruch (1),
# ohne zu haengen; das Spiel bleibt ohne diese Datei lauffaehig.
set -eu
cd "$(dirname "$0")"
SATZ='Hallo Tennis, hier ist Hannel-Ohre. Du, ich ruf später nochmal an, tschüss!'
SRC='wav/telefon_hannel_ohre_hedda.wav'
OUTWAV='wav/telefon_hannel_ohre.wav'
OUTPCM='out/telefon_hannel_ohre.pcm'
HEADER='../telefon_pcm.h'
echo "satz: $SATZ"
if ! command -v ffmpeg >/dev/null 2>&1; then
  echo "BLOCKER: ffmpeg fehlt - Nachbearbeitung nicht moeglich, keine Aufnahme erzeugt."
  exit 1
fi
if [ ! -f "$SRC" ]; then
  echo "BLOCKER: Hedda-Quelldatei $SRC fehlt - zuerst auf Windows mit"
  echo "  Microsoft Hedda Desktop (de-DE, Female, Rate 2) erzeugen (siehe Kopf)."
  exit 1
fi
mkdir -p wav out
timeout 90 ffmpeg -y -v error -i "$SRC" \
  -af "highpass=f=120,lowpass=f=6500,equalizer=f=1200:width_type=o:width=2:g=2,equalizer=f=3000:width_type=o:width=2:g=1.5,silenceremove=start_periods=1:start_threshold=-50dB:start_silence=0.05,areverse,silenceremove=start_periods=1:start_threshold=-50dB:start_silence=0.05,areverse,loudnorm=I=-20:TP=-3:LRA=11" \
  -ar 22050 -ac 1 -c:a pcm_s16le "$OUTWAV"
python3 - "$OUTWAV" "$OUTPCM" "$HEADER" <<'PY'
import math, struct, sys, wave
wav_path, pcm_path, header_path = sys.argv[1], sys.argv[2], sys.argv[3]
w = wave.open(wav_path)
rate, width, ch, n = w.getframerate(), w.getsampwidth(), w.getnchannels(), w.getnframes()
raw = w.readframes(n)
w.close()
assert rate == 22050 and width == 2 and ch == 1, (rate, width, ch)
s = list(struct.unpack("<%dh" % n, raw))
peak0 = max(abs(x) for x in s)
assert peak0 > 0
target = int(round(32767 * 10 ** (-3.0 / 20.0)))  # -3 dBFS Peak
gain = target / peak0
s = [max(-32768, min(32767, int(round(x * gain)))) for x in s]
fn = int(0.025 * 22050)
for i in range(fn):
    g = i / fn
    s[i] = int(s[i] * g)
    s[-1 - i] = int(s[-1 - i] * g)
peak = max(abs(x) for x in s)
rms = math.sqrt(sum(x * x for x in s) / len(s))
assert peak <= target and all(-32768 <= x <= 32767 for x in s)
wo = wave.open(wav_path, "wb")
wo.setnchannels(1); wo.setsampwidth(2); wo.setframerate(22050)
wo.writeframes(struct.pack("<%dh" % len(s), *s))
wo.close()
data = struct.pack("<%dh" % len(s), *s)
with open(pcm_path, "wb") as f:
    f.write(data)
with open(header_path, "w") as f:
    f.write("// Erzeugt von audio_src/erzeuge_sprache.sh - nicht von Hand aendern.\n")
    f.write("// Telefon-Sprache: PCM 22050 Hz, 16 Bit, Mono, roh.\n")
    f.write("// Stimme: Microsoft Hedda Desktop (de-DE, weiblich, System.Speech/SAPI5, Windows).\n")
    f.write("// Kette: ffmpeg highpass 120 Hz, lowpass 6500 Hz, Presence-EQ, Trim,\n")
    f.write("// loudnorm TP=-3 dB, Peak exakt -3 dBFS, 25-ms-Fades (erzeuge_sprache.sh).\n")
    f.write("static const unsigned short kTelefonSamples = %d;\n" % len(s))
    f.write("static const unsigned char kTelefonPcm[%d] = {\n" % len(data))
    for i in range(0, len(data), 24):
        f.write(",".join(str(b) for b in data[i:i + 24]) + ",\n")
    f.write("};\n")
print("sprache: %d Samples, %.2f s, Peak %d (%.2f dBFS), RMS %.1f (%.2f dBFS), Clipping 0"
      % (len(s), len(s) / 22050, peak, 20 * math.log10(peak / 32767),
         rms, 20 * math.log10(rms / 32767)))
PY
echo "fertig: $OUTWAV + $OUTPCM + $HEADER"

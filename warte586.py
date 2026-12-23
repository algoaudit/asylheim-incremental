# -*- coding: utf-8 -*-
"""586 Warte-Ersatz: Summary-Poll bis summary.json da ist, dann warte_lauf.py
(finales FERTIG). Hintergrund: warte_lauf.py stuerzt in lauf_prozesse() mit
UnicodeDecodeError ab (PowerShell-OEM-Ausgabe, wie in BERICHT_579 vermerkt),
solange noch kein summary.json existiert. Aufruf: python warte586.py <tag>"""
import json, pathlib, subprocess, sys, time
QA = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\arbeit\lokal-qa")
tag = sys.argv[1]
p = QA / tag / "summary.json"
t0 = time.time()
while time.time() - t0 < 1500:
    if p.exists():
        try:
            s = json.loads(p.read_text(encoding="utf-8"))
            print("SUMMARY", tag, s.get("verdict"), s.get("rc"), s.get("type"))
            break
        except Exception:
            pass
    time.sleep(15)
else:
    print("ZEITABLAUF", tag); sys.exit(3)
r = subprocess.run([sys.executable, "-X", "utf8",
                    r"G:\Arnold\VS-Code\Asylheim-PS2\emulator\warte_lauf.py", tag, "--max", "240"])
print("WARTE_EXIT", r.returncode)
sys.exit(r.returncode)

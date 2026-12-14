#!/usr/bin/env python3
"""Telefon-PCM (roh, 22050/16/1) in einen C++-Header einbetten.
Aufruf: python3 tools/gen_telefon_header.py <pcm-datei> <header-datei>"""
import sys
data = open(sys.argv[1], "rb").read()
assert len(data) % 2 == 0 and len(data) > 0
with open(sys.argv[2], "w") as f:
    f.write("// Erzeugt von tools/gen_telefon_header.py - nicht von Hand aendern.\n")
    f.write("// Telefon-Sprache: PCM 22050 Hz, 16 Bit, Mono (audio_src/erzeuge_sprache.sh,\n")
    f.write("// Flite-Stimme slt auf diesem Rechner erzeugt, dann convert.sh-PCM).\n")
    f.write("static const unsigned short kTelefonSamples = %d;\n" % (len(data) // 2))
    f.write("static const unsigned char kTelefonPcm[%d] = {\n" % len(data))
    for i in range(0, len(data), 24):
        f.write(",".join(str(b) for b in data[i:i + 24]) + ",\n")
    f.write("};\n")
print("header ok:", len(data), "Byte PCM")

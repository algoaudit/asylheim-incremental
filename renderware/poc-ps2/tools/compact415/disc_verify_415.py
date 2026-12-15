#!/usr/bin/env python3
"""415-Anpassung von 362-discverify: Pruefer fuer Roh- UND HPC1-PAKs (ISO + Datei).

Aenderungen gegenueber 362-discverify/disc_verify.py:
- HESEPE.PAK mit HPC1-Tag @28 (397-Codec) wird als komprimiert erkannt:
  Track-Laengen kommen aus den Offsets (Differenz zum naechsten Track,
  letzter Track bis zur Dateigroesse), jeder Track wird zusaetzlich per
  Block-Kopf-Lauf strukturell geprueft (Modi 0/1/2/3/5, nsamp-Folge,
  Payload-Laengen, exakte Track-Laenge). Kein Rice-Decoding hier; die
  bitgenaue Sample-Pruefung macht build_415.exe verify (echter Decoder).
- Geo-Eintrag 0 ist im HPC1-Kopf das Tag-Feld (@28/@32): Laenge muss 0 sein.
- --pak-file prueft eine einzelne HESEPE.PAK ohne ISO (gleiche check_pak).
- --expect-samples pinnt die Gesamt-Samplezahl (V19: 482035050).

Alte Roh-HSPK-ISOs (Tag 0) laufen unveraendert wie in 362. Die ISO wird nur
gelesen, nie geschrieben. Keine ISO wird erzeugt.

Unabhaengiger Pruefer fuer die von make_iso.sh gebaute PS2-Disc (ISO 9660).

Nur Standardbibliothek, kein isoinfo/genisoimage. Der entscheidende
PS2-Pfad wird so verfolgt, wie ihn PCSX2 empirisch braucht:

  Sektor 257 (kleinendianische Pfadtabelle, von make_iso.sh per
  Patch dorthin geschrieben, DVDPAD.BIN ueberschreibt diesen Sektor)
  -> erster Pfadtabellen-Eintrag = Root-Verzeichnis-Extent
  -> Root-Directory-Records -> SYSTEM.CNF, Boot-ELF, HESEPE.PAK

Eine reine UDF-/PVD-Ablage ohne die Pfadtabelle in Sektor 257
schlaegt in dieser (Standard-)Pruefung fehl. Mit --pvd-table wird
stattdessen der Zeiger aus der PVD (Offset 140) verfolgt; das ist
nur fuer kleine Entwicklungs-ISOs ohne DVDPAD-Reservierung gedacht.

Geprueft werden PVD, Pfadtabelle, Root-Kette, Dateigroessen,
SYSTEM.CNF-Inhalt, HSPK-Header und Track-Verzeichnis der PAK sowie
auf Wunsch die Bytegleichheit (SHA-256) der Disc-Dateien zu den
Quelldateien.

Aufruf:
  python3 disc_verify.py poc_ps2.iso [--elf poc_ps2.elf]
      [--pak HESEPE.PAK] [--lua scripts.lua] [--irx audsrv.irx]
      [--bootname SLES_999.99] [--expect-tracks 390] [--expect-samples 482035050]
      [--expect-cols 34] [--expect-rows 25] [--pvd-table]
  python3 disc_verify_415.py --pak-file HESEPE.PAK
      [--expect-tracks 390] [--expect-samples 482035050]
Exit 0 = alle Pruefungen OK, 1 = mindestens eine FAIL.
Die ISO wird nur gelesen, nie geschrieben.
"""

import argparse
import hashlib
import re
import struct
import sys
from collections import Counter

SECTOR = 2048
PVD_SECTOR = 16
DVD_TABLE_SECTOR = 257
CHUNK = 1024 * 1024
HPC1_TAG = 0x31435048  # "HPC1" LE @28 (397-Codec; FORMAT.md in 397-codec)
HPCM_BLOCK = 2048


def le16(buf, pos):
    return int.from_bytes(buf[pos:pos + 2], "little")


def walk_hpc1_track(f, offset, track_off, samples, extent):
    """Struktureller Block-Kopf-Lauf eines HPC1-Tracks (kein Decoding).

    Prueft Modi, nsamp-Folge (2048er bis auf den letzten Block), jede
    Payload-Laenge und dass die Bloecke den Track exakt ausfuellen.
    Gibt (ok, blocks, grund) zurueck.
    """
    pos = track_off
    end = track_off + extent
    remaining = samples
    blocks = 0
    while remaining > 0:
        if pos + 6 > end:
            return False, blocks, f"Blockkopf@{pos} ausserhalb der Track-Laenge"
        h = read_at(f, offset + pos, 6)
        if len(h) < 6:
            return False, blocks, f"Blockkopf@{pos} abgeschnitten"
        mode, param = h[0], h[1]
        ns, plen = le16(h, 2), le16(h, 4)
        expect_ns = min(HPCM_BLOCK, remaining)
        if mode not in (0, 1, 2, 3, 5):
            return False, blocks, f"Block@{pos}: Modus {mode} ungueltig"
        if ns != expect_ns:
            return False, blocks, f"Block@{pos}: nsamp {ns} != erwartet {expect_ns}"
        if mode == 0 and plen != 2 * ns:
            return False, blocks, f"Block@{pos}: RAW-Laenge {plen} != {2 * ns}"
        if mode == 2 and plen != 0:
            return False, blocks, f"Block@{pos}: SILENCE-Laenge {plen} != 0"
        if mode == 3 and plen != 2:
            return False, blocks, f"Block@{pos}: CONST-Laenge {plen} != 2"
        if mode == 5:
            order = (param >> 5) & 7
            if order < 1 or order > 4 or plen < 2 * order:
                return False, blocks, f"Block@{pos}: LPC-Ordnung {order}/Laenge {plen}"
        pos += 6 + plen
        if pos > end:
            return False, blocks, f"Block@{pos}: Payload ragt ueber Track-Ende"
        remaining -= ns
        blocks += 1
    if pos != end:
        return False, blocks, f"Track endet bei {pos} statt {end} (Luecke/Muell)"
    return True, blocks, ""


class ChainError(Exception):
    """Die Kette Sektor 257 -> Root -> Datei ist unterbrochen."""


class Checker:
    def __init__(self):
        self.failures = 0

    def ok(self, msg):
        print(f"PASS {msg}")

    def fail(self, msg):
        self.failures += 1
        print(f"FAIL {msg}")

    def check(self, cond, ok_msg, fail_msg):
        if cond:
            self.ok(ok_msg)
        else:
            self.fail(fail_msg)
        return bool(cond)


def le32(buf, pos):
    return int.from_bytes(buf[pos:pos + 4], "little")


def be32(buf, pos):
    return int.from_bytes(buf[pos:pos + 4], "big")


def sha256_range(f, offset, size):
    h = hashlib.sha256()
    f.seek(offset)
    left = size
    while left > 0:
        chunk = f.read(min(CHUNK, left))
        if not chunk:
            break
        h.update(chunk)
        left -= len(chunk)
    return h.digest()


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(CHUNK), b""):
            h.update(chunk)
    return h.digest()


def read_at(f, offset, size):
    f.seek(offset)
    return f.read(size)


def parse_path_table(f, sector, table_size, iso_size):
    """Kleinendianische ISO-9660-Pfadtabelle ab `sector` zerlegen."""
    if table_size <= 0 or table_size > SECTOR * 16:
        raise ChainError(
            f"Pfadtabellen-Groesse {table_size} unplausibel (PVD Offset 132)")
    raw = read_at(f, sector * SECTOR, table_size)
    if len(raw) < table_size:
        raise ChainError(f"Pfadtabelle in Sektor {sector} liegt ausserhalb der ISO")
    entries = []
    pos = 0
    while pos < table_size:
        name_len = raw[pos]
        if name_len == 0:
            raise ChainError(
                f"Pfadtabelle Sektor {sector}: Eintrag bei Byte {pos} hat "
                f"Laenge 0 - kein gueltiger little-endian Path-Table-Eintrag")
        end = pos + 8 + name_len
        if end > table_size:
            raise ChainError(f"Pfadtabelle Sektor {sector}: Eintrag bei Byte {pos} abgeschnitten")
        extent = le32(raw, pos + 2)
        if extent * SECTOR >= iso_size:
            raise ChainError(
                f"Pfadtabelle Sektor {sector}: Extent {extent} ausserhalb der ISO")
        entries.append((raw[pos + 8:end], extent))
        pos = end + (name_len % 2)
    if not entries:
        raise ChainError(f"Pfadtabelle Sektor {sector} ist leer")
    return entries


def parse_directory(f, extent, size, iso_size):
    """Directory-Records eines Verzeichnis-Extents (kein Sektor-Uebergriff)."""
    if size <= 0 or extent * SECTOR + size > iso_size:
        raise ChainError(f"Root-Extent {extent} (Groesse {size}) ausserhalb der ISO")
    raw = read_at(f, extent * SECTOR, size)
    records = []
    pos = 0
    while pos < len(raw):
        rec_len = raw[pos]
        if rec_len == 0:  # Fuellung bis zum naechsten Sektor
            pos = (pos // SECTOR + 1) * SECTOR
            continue
        if rec_len < 33 or pos + rec_len > len(raw):
            raise ChainError(f"Directory-Record bei Byte {pos} ungueltig (Laenge {rec_len})")
        rec = raw[pos:pos + rec_len]
        name_len = rec[32]
        if 33 + name_len > rec_len:
            raise ChainError(f"Directory-Record bei Byte {pos}: Name passt nicht in den Record")
        records.append({
            "name": rec[33:33 + name_len],
            "extent": le32(rec, 2),
            "size": le32(rec, 10),
            "flags": rec[25],
        })
        pos += rec_len
    return records


def check_pak(c, f, offset, size, expect_tracks, expect_cols, expect_rows,
              expect_samples=None):
    """HSPK-Header, Geometrie und Tracks pruefen (roh oder HPC1-komprimiert).

    Roh (Tag @28 == 0): Tracks muessen mit samples*2 im Rahmen liegen.
    HPC1 (Tag @28 == HPC1_TAG): Track-Laengen aus Offsets ableiten und
    jeden Track per Block-Kopf-Lauf pruefen; @32 und Geo-Laenge 0 = 0.
    """
    if size < 36:
        c.fail(f"HESEPE.PAK: nur {size} Byte, kein HSPK-Header samt Tag @28")
        return
    magic, version, cols, rows, track_count, audio_dir_off, total = struct.unpack(
        "<4s6I", read_at(f, offset, 28))
    tag28 = le32(read_at(f, offset + 28, 4), 0)
    tag32 = le32(read_at(f, offset + 32, 4), 0)
    compressed = tag28 == HPC1_TAG
    c.check(tag28 in (0, HPC1_TAG),
            f"HESEPE.PAK: Codec-Tag @28 = {tag28:#010x} "
            f"({'HPC1 komprimiert' if compressed else 'roh'})",
            f"HESEPE.PAK: unbekanntes Codec-Tag @28 = {tag28:#010x}")
    c.check(tag32 == 0, "HESEPE.PAK: @32 = 0",
            f"HESEPE.PAK: @32 = {tag32} statt 0")
    c.check(magic == b"HSPK", "HESEPE.PAK: Magic HSPK",
            f"HESEPE.PAK: Magic {magic!r} statt HSPK")
    c.check(version == 1, "HESEPE.PAK: Version 1", f"HESEPE.PAK: Version {version} statt 1")
    c.check((cols, rows) == (expect_cols, expect_rows),
            f"HESEPE.PAK: Raster {cols}x{rows}",
            f"HESEPE.PAK: Raster {cols}x{rows} statt {expect_cols}x{expect_rows}")
    if expect_tracks is not None:
        c.check(track_count == expect_tracks,
                f"HESEPE.PAK: {track_count} Tracks",
                f"HESEPE.PAK: {track_count} Tracks statt {expect_tracks}")
    index_end = 28 + cols * rows * 8
    if not (index_end <= audio_dir_off <= size):
        c.fail(f"HESEPE.PAK: audioDirOffset {audio_dir_off} "
               f"ausserhalb [{index_end}, {size}]")
        return
    index = read_at(f, offset + 28, cols * rows * 8)
    bad_index = 0
    for i in range(cols * rows):
        off, length = struct.unpack_from("<II", index, i * 8)
        if i == 0 and compressed:
            # Eintrag 0 ist das Tag-Feld: offset=Tag, Laenge (@32) muss 0 sein.
            if length != 0:
                bad_index += 1
            continue
        if length and not (index_end <= off and off + length <= audio_dir_off):
            bad_index += 1
    c.check(bad_index == 0,
            f"HESEPE.PAK: Sektionsindex im Rahmen (records={total})",
            f"HESEPE.PAK: {bad_index} Sektionseintraege ausserhalb der Geometrie")
    dir_end = audio_dir_off + track_count * 12
    if dir_end > size:
        c.fail(f"HESEPE.PAK: Track-Verzeichnis endet bei {dir_end} > Dateigroesse {size}")
        return
    if track_count == 0:
        c.fail("HESEPE.PAK: trackCount ist 0")
        return
    raw_dir = read_at(f, offset + audio_dir_off, track_count * 12)
    entries = [struct.unpack_from("<IIB", raw_dir, i * 12)
               for i in range(track_count)]
    senders = Counter(sender for _, _, sender in entries)
    total_samples = sum(s for _, s, _ in entries)
    if expect_samples is not None:
        c.check(total_samples == expect_samples,
                f"HESEPE.PAK: Gesamt-Samples {total_samples}",
                f"HESEPE.PAK: Gesamt-Samples {total_samples} statt {expect_samples}")
    problems = 0
    first_bad = ""
    if compressed:
        # Laengen aus Offsets: naechster Track bzw. Dateigroesse als Ende.
        ends = [entries[i + 1][0] if i + 1 < track_count else size
                for i in range(track_count)]
        if entries and entries[0][0] != dir_end:
            problems += 1
            first_bad = (f"erster Track @{entries[0][0]} != dir_end {dir_end}")
        total_blocks = 0
        for i, (toff, samples, sender) in enumerate(entries):
            extent = ends[i] - toff
            if samples == 0 or not 1 <= sender <= 9 or extent <= 0:
                problems += 1
                if not first_bad:
                    first_bad = f"Track {i}: samples={samples} sender={sender} extent={extent}"
                continue
            ok, blocks, grund = walk_hpc1_track(f, offset, toff, samples, extent)
            total_blocks += blocks
            if not ok:
                problems += 1
                if not first_bad:
                    first_bad = f"Track {i}: {grund}"
        if problems == 0:
            c.ok(f"HESEPE.PAK: HPC1, {track_count} Tracks lueckenlos ab dir_end, "
                 f"{total_blocks} Bloecke exakt, Sender {dict(sorted(senders.items()))}")
        else:
            c.fail(f"HESEPE.PAK: HPC1-Tracks ungueltig ({problems} Probleme, "
                   f"erstes: {first_bad})")
    else:
        prev_end = dir_end
        for toff, samples, sender in entries:
            if samples == 0 or toff < dir_end or toff + samples * 2 > size or not 1 <= sender <= 9:
                problems += 1
                continue
            if toff < prev_end:  # Ueberlappung / falsche Reihenfolge
                problems += 1
            prev_end = max(prev_end, toff + samples * 2)
        c.check(problems == 0,
                f"HESEPE.PAK: {track_count} Tracks im Rahmen, Sender {dict(sorted(senders.items()))}",
                f"HESEPE.PAK: {problems} Track-Eintraege ungueltig "
                f"(Bounds, samples=0, sender ausserhalb 1..9 oder Ueberlappung)")


def compare_source(c, label, f, rec, src_path):
    """Record-Groesse und SHA-256 der Disc-Datei gegen die Quelle pruefen."""
    import os
    src_size = os.path.getsize(src_path)
    c.check(rec["size"] == src_size,
            f"{label}: Groesse {src_size} auf der Disc",
            f"{label}: Groesse auf der Disc {rec['size']} != Quelle {src_size}")
    if rec["size"] != src_size:
        return
    disc_sha = sha256_range(f, rec["extent"] * SECTOR, rec["size"]).hex()
    src_sha = sha256_file(src_path).hex()
    c.check(disc_sha == src_sha,
            f"{label}: SHA-256 bytegleich {disc_sha[:16]}...",
            f"{label}: SHA-256 abweichend Disc {disc_sha[:16]}... != Quelle {src_sha[:16]}...")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("iso", nargs="?", default=None,
                    help="Disc-Abbild (ISO 9660), wird nur gelesen; "
                         "entfaellt bei --pak-file")
    ap.add_argument("--pak-file", default=None,
                    help="Einzelne HESEPE.PAK direkt pruefen (roh oder HPC1)")
    ap.add_argument("--elf", help="Quell-ELF (poc_ps2.elf) fuer SHA-Vergleich")
    ap.add_argument("--pak", help="Quell-HESEPE.PAK fuer SHA-Vergleich")
    ap.add_argument("--lua", help="Quelldatei fuer SCRIPTS.LUA auf der Disc")
    ap.add_argument("--irx", help="Quelldatei fuer AUDSRV.IRX auf der Disc")
    ap.add_argument("--bootname", default="SLES_999.99",
                    help="Boot-ELF-Name auf der Disc (Standard SLES_999.99)")
    ap.add_argument("--pvd-table", action="store_true",
                    help="Pfadtabelle ueber den PVD-Zeiger verfolgen statt Sektor 257")
    ap.add_argument("--expect-tracks", type=int, default=None,
                    help="Erwartete Track-Zahl in der PAK (Standard: nur > 0)")
    ap.add_argument("--expect-samples", type=int, default=None,
                    help="Erwartete Gesamt-Samplezahl (V19: 482035050)")
    ap.add_argument("--expect-cols", type=int, default=34)
    ap.add_argument("--expect-rows", type=int, default=25)
    args = ap.parse_args(argv)

    c = Checker()
    if args.pak_file and args.iso:
        print("FAIL nur eines von ISO-Position oder --pak-file angeben")
        return 1
    if args.pak_file:
        import os
        try:
            pf = open(args.pak_file, "rb")
        except OSError as exc:
            print(f"FAIL PAK nicht lesbar: {exc}")
            return 1
        with pf:
            size = os.path.getsize(args.pak_file)
            sha = sha256_file(args.pak_file).hex()
            print(f"INFO HESEPE.PAK SHA-256 {sha} ({size} Byte)")
            check_pak(c, pf, 0, size, args.expect_tracks,
                      args.expect_cols, args.expect_rows,
                      expect_samples=args.expect_samples)
        if c.failures:
            print(f"RESULT FAIL ({c.failures} Fehler)")
            return 1
        print("RESULT OK")
        return 0
    if not args.iso:
        ap.error("ISO-Position oder --pak-file erforderlich")
    boot_file = f"{args.bootname};1".encode()
    want_cnf = (f"BOOT2 = cdrom0:\\{args.bootname};1\r\n"
                "VER = 1.00\r\nVMODE = PAL\r\n").encode()

    try:
        f = open(args.iso, "rb")
    except OSError as exc:
        print(f"FAIL ISO nicht lesbar: {exc}")
        return 1

    with f:
        f.seek(0, 2)
        iso_size = f.tell()
        try:
            # --- PVD (Sektor 16): nur Quervergleich, die Kette startet bei 257.
            pvd = read_at(f, PVD_SECTOR * SECTOR, SECTOR)
            if len(pvd) < 236 or pvd[0] != 1 or pvd[1:6] != b"CD001":
                raise ChainError("Sektor 16 ist keine Primaere Volume-Deskriptor (CD001)")
            pvd_table_size = le32(pvd, 132)
            pvd_table_sector = le32(pvd, 140)
            pvd_root_extent = le32(pvd, 158)
            pvd_root_size = le32(pvd, 166)
            c.ok(f"PVD Sektor {PVD_SECTOR} (CD001), LE-Pfadtabellen-Zeiger {pvd_table_sector}, "
                 f"Root-Extent {pvd_root_extent}")

            # --- Schritt 1: Pfadtabelle in Sektor 257 (PS2-DVD-Pfad).
            table_sector = pvd_table_sector if args.pvd_table else DVD_TABLE_SECTOR
            entries = parse_path_table(f, table_sector, pvd_table_size, iso_size)
            first_name, root_extent = entries[0]
            if first_name != b"\x00":
                raise ChainError(
                    f"Sektor {table_sector}: erster Pfadtabellen-Eintrag ist "
                    f"{first_name!r} statt Root (0x00)")
            if args.pvd_table:
                c.ok(f"Pfadtabelle aus Sektor {table_sector} (PVD-Zeiger)")
            else:
                c.ok(f"Pfadtabelle Sektor {DVD_TABLE_SECTOR}: erster Eintrag ist Root")
                c.check(pvd_table_sector == DVD_TABLE_SECTOR,
                        f"PVD zeigt auf Sektor {DVD_TABLE_SECTOR}",
                        f"PVD zeigt auf Sektor {pvd_table_sector}, nicht auf {DVD_TABLE_SECTOR} "
                        "(make_iso.sh-Patch fehlt)")
            c.check(root_extent == pvd_root_extent,
                    f"Pfadtabelle Root-Extent {root_extent} wie in der PVD",
                    f"Root-Extent Pfadtabelle {root_extent} != PVD {pvd_root_extent}")
            c.check(len(entries) == 1,
                    "Pfadtabelle enthaelt nur Root (flache Disc)",
                    f"Pfadtabelle enthaelt {len(entries)} Eintraege, erwartet wird nur Root")

            # --- Schritt 2: Root-Verzeichnis ueber den Extent aus der Pfadtabelle.
            records = parse_directory(f, root_extent, pvd_root_size, iso_size)
            files = {}
            for rec in records:
                if rec["name"] in (b"\x00", b"\x01"):
                    continue
                if rec["flags"] & 0x02:
                    c.fail(f"Root enthaelt Unterverzeichnis {rec['name']!r}, Disc muss flach sein")
                    continue
                files[rec["name"]] = rec
                if rec["extent"] * SECTOR + rec["size"] > iso_size:
                    c.fail(f"{rec['name'].decode('ascii', 'replace')}: "
                           f"Extent {rec['extent']} + Groesse {rec['size']} ausserhalb der ISO")
            c.ok(f"Root-Verzeichnis (Extent {root_extent}): "
                 + ", ".join(sorted(n.decode("ascii", "replace") for n in files)))

            def need(name, label):
                rec = files.get(name)
                if rec is None:
                    c.fail(f"{label} ({name.decode()}) fehlt auf der Disc")
                return rec

            # --- Schritt 3: SYSTEM.CNF -> Bootname -> ELF, plus PAK.
            cnf = need(b"SYSTEM.CNF;1", "SYSTEM.CNF")
            if cnf is not None:
                cnf_bytes = read_at(f, cnf["extent"] * SECTOR, cnf["size"])
                c.check(cnf_bytes == want_cnf,
                        f"SYSTEM.CNF exakt ({cnf['size']} Byte)",
                        f"SYSTEM.CNF Inhalt weicht ab: {cnf_bytes[:80]!r}")
                m = re.search(rb"BOOT2\s*=\s*cdrom0:\\([^;\r\n]+);1", cnf_bytes)
                c.check(bool(m) and m.group(1) + b";1" == boot_file,
                        f"SYSTEM.CNF BOOT2 zeigt auf {boot_file.decode()}",
                        "SYSTEM.CNF BOOT2 zeigt nicht auf die erwartete Boot-ELF")

            elf = need(boot_file, "Boot-ELF")
            if elf is not None:
                magic = read_at(f, elf["extent"] * SECTOR, 4)
                c.check(magic == b"\x7fELF",
                        f"Boot-ELF {boot_file.decode()}: {elf['size']} Byte, ELF-Magic",
                        f"Boot-ELF: Magic {magic!r} statt ELF")
                sha = sha256_range(f, elf["extent"] * SECTOR, elf["size"]).hex()
                print(f"INFO Boot-ELF SHA-256 {sha}")
                if args.elf:
                    compare_source(c, "Boot-ELF", f, elf, args.elf)

            pak = need(b"HESEPE.PAK;1", "HESEPE.PAK")
            if pak is not None:
                sha = sha256_range(f, pak["extent"] * SECTOR, pak["size"]).hex()
                print(f"INFO HESEPE.PAK SHA-256 {sha} ({pak['size']} Byte)")
                if args.pak:
                    compare_source(c, "HESEPE.PAK", f, pak, args.pak)
                check_pak(c, f, pak["extent"] * SECTOR, pak["size"],
                          args.expect_tracks, args.expect_cols, args.expect_rows,
                          expect_samples=args.expect_samples)

            for name, src, label in ((b"SCRIPTS.LUA;1", args.lua, "SCRIPTS.LUA"),
                                     (b"AUDSRV.IRX;1", args.irx, "AUDSRV.IRX")):
                rec = files.get(name)
                if rec is None:
                    print(f"INFO {label} nicht auf der Disc (optional)")
                elif src:
                    compare_source(c, label, f, rec, src)
                else:
                    print(f"INFO {label} auf der Disc: {rec['size']} Byte "
                          f"Extent {rec['extent']}")

            pad = files.get(b"DVDPAD.BIN;1")
            if pad is not None:
                first = pad["extent"]
                last = first + (pad["size"] + SECTOR - 1) // SECTOR
                c.check(first <= DVD_TABLE_SECTOR < last,
                        f"DVDPAD.BIN reserviert Sektor {DVD_TABLE_SECTOR} "
                        f"(Extent {first}..{last - 1})",
                        f"DVDPAD.BIN Extent {first}..{last - 1} deckt Sektor "
                        f"{DVD_TABLE_SECTOR} nicht ab")
        except ChainError as exc:
            c.fail(str(exc))

    if c.failures:
        print(f"RESULT FAIL ({c.failures} Fehler)")
        return 1
    print("RESULT OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())

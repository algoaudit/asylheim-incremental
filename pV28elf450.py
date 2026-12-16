#!/usr/bin/env python3
"""450-wache: ELF-Wache fuer die PS2-ISO (zusaetzlich zu 430 + 415).

430-delta prueft nur die HESEPE.PAK-Mitte und (falls gepinnt) die
Gesamt-ISO; die Boot-ELF im Kopf wird bytegleich vom VPS kopiert.
415-disc_verify prueft die Boot-ELF in der ISO nur auf ELF-Magic und
(SHA nur mit --elf-Quelle). Keine der beiden Stellen kennt einen
unabhaengigen ELF-Soll-SHA und keine sucht aktive QA-Zeichenfolgen.

Dieser kleine Pruefer schliesst genau diese Luecke, nur lesend:
- ISO9660-Kette wie 415: PVD Sektor 16 -> Pfadtabelle Sektor 257
  (mit --pvd-table: Zeiger aus der PVD) -> Root-Extent -> Records.
- Boot-Name aus SYSTEM.CNF (BOOT2), sonst --bootname (SLES_999.99).
- ELF-Bereich wird streamend gelesen (nie ganz im RAM): SHA-256,
  ELF-Magic und Suche nach verbotenen aktiven QA-Zeichenfolgen mit
  Ueberlappung an Chunk-Grenzen.
- FAIL bei: Kette kaputt, ELF fehlt, Magic falsch, Groesse !=
  --expect-size (falls gegeben), SHA-256 != --expect-elf-sha256
  (Pflicht, unabhaengig von der zu pruefenden ISO zu pinnen) oder
  einem Treffer einer verbotenen Zeichenfolge -- auch dann, wenn
  die SHA-256 zufaellig zur QA-ELF passt (String-Gate ist eigen).

Standard-Verboten (aktive QA-Printf-Marker aus 410/421; der
Define-Name selbst ueberlebt den Linker nicht, die Formate schon):
  signqa410, gangqa421, ASYLHEIM_QA
--forbid NAME (wiederholbar) und --forbid-file DATEI ergaenzen.

Exit: 0 = RESULT OK, 1 = FAIL (kein OK vorgetaeuscht), 2 = Aufruf falsch.
Aufruf:
  python elf_guard_450.py NEUE.iso --expect-elf-sha256 <64hex> \
      [--expect-size N] [--bootname SLES_999.99] [--pvd-table] \
      [--forbid STR] [--forbid-file DATEI]
Nur Standardbibliothek. Die ISO wird nur gelesen, nie geschrieben.
"""
import argparse
import hashlib
import re
import sys

SECTOR = 2048
PVD_SECTOR = 16
DVD_TABLE_SECTOR = 257
CHUNK = 1024 * 1024
DEFAULT_FORBID = (b"signqa410", b"gangqa421", b"ASYLHEIM_QA")
ELF_MAGIC = b"\x7fELF"


class GuardError(ValueError):
    """Die ISO-Kette oder die ELF-Angaben sind unbrauchbar (FAIL)."""


def le32(buf, pos):
    return int.from_bytes(buf[pos:pos + 4], "little")


def check_sha256_hex(value, label="--expect-elf-sha256"):
    value = value.lower()
    if len(value) != 64 or any(c not in "0123456789abcdef" for c in value):
        raise ValueError(f"{label} ist kein SHA-256 (64 Hex): {value!r}")
    return value


def read_at(f, offset, size):
    f.seek(offset)
    return f.read(size)


def parse_path_table(f, sector, table_size, iso_size):
    if table_size <= 0 or table_size > SECTOR * 16:
        raise GuardError(f"PfadtabeSize {table_size} unplausibel")
    raw = read_at(f, sector * SECTOR, table_size)
    if len(raw) < table_size:
        raise GuardError(f"Pfadtabelle Sektor {sector} ausserhalb der ISO")
    entries = []
    pos = 0
    while pos < table_size:
        name_len = raw[pos]
        if name_len == 0:
            raise GuardError(f"Pfadtabelle Sektor {sector}: Laenge 0 bei Byte {pos}")
        end = pos + 8 + name_len
        if end > table_size:
            raise GuardError(f"Pfadtabelle Sektor {sector}: Eintrag bei Byte {pos} abgeschnitten")
        entries.append((raw[pos + 8:end], le32(raw, pos + 2)))
        pos = end + (name_len % 2)
    if not entries:
        raise GuardError("Pfadtabelle ist leer")
    return entries


def parse_directory(f, extent, size, iso_size):
    if size <= 0 or extent * SECTOR + size > iso_size:
        raise GuardError(f"Root-Extent {extent} (Groesse {size}) ausserhalb der ISO")
    raw = read_at(f, extent * SECTOR, size)
    records = []
    pos = 0
    while pos < len(raw):
        rec_len = raw[pos]
        if rec_len == 0:
            pos = (pos // SECTOR + 1) * SECTOR
            continue
        if rec_len < 33 or pos + rec_len > len(raw):
            raise GuardError(f"Directory-Record bei Byte {pos} ungueltig (Laenge {rec_len})")
        rec = raw[pos:pos + rec_len]
        name_len = rec[32]
        if 33 + name_len > rec_len:
            raise GuardError(f"Directory-Record bei Byte {pos}: Name passt nicht")
        records.append({
            "name": rec[33:33 + name_len],
            "extent": le32(rec, 2),
            "size": le32(rec, 10),
            "flags": rec[25],
        })
        pos += rec_len
    return records


def find_boot_elf(f, iso_size, *, bootname=None, pvd_table=False):
    """(name, offset, size) der Boot-ELF ueber die ISO-Kette finden."""
    pvd = read_at(f, PVD_SECTOR * SECTOR, SECTOR)
    if len(pvd) < 236 or pvd[0] != 1 or pvd[1:6] != b"CD001":
        raise GuardError("Sektor 16 ist keine PVD (CD001) oder zu klein")
    table_size = le32(pvd, 132)
    pvd_table_sector = le32(pvd, 140)
    pvd_root_extent = le32(pvd, 158)
    pvd_root_size = le32(pvd, 166)
    table_sector = pvd_table_sector if pvd_table else DVD_TABLE_SECTOR
    entries = parse_path_table(f, table_sector, table_size, iso_size)
    first_name, root_extent = entries[0]
    if first_name != b"\x00":
        raise GuardError(
            f"Sektor {table_sector}: erster Eintrag {first_name!r} statt Root (0x00)")
    if root_extent != pvd_root_extent:
        raise GuardError(
            f"Root-Extent Pfadtabelle {root_extent} != PVD {pvd_root_extent}")
    records = parse_directory(f, root_extent, pvd_root_size, iso_size)
    files = {}
    for rec in records:
        if rec["name"] in (b"\x00", b"\x01"):
            continue
        if rec["flags"] & 0x02:
            continue
        files[rec["name"]] = rec
    elf_name = None
    cnf = files.get(b"SYSTEM.CNF;1")
    if cnf is not None and bootname is None:
        cnf_bytes = read_at(f, cnf["extent"] * SECTOR, cnf["size"])
        m = re.search(rb"BOOT2\s*=\s*cdrom0:\\([^;\r\n]+);1", cnf_bytes)
        if m:
            elf_name = m.group(1) + b";1"
    if elf_name is None:
        elf_name = f"{bootname or 'SLES_999.99'};1".encode()
    elf = files.get(elf_name)
    if elf is None:
        raise GuardError(
            f"Boot-ELF {elf_name.decode('ascii', 'replace')} fehlt im Root "
            f"(vorhanden: {sorted(n.decode('ascii', 'replace') for n in files)})")
    offset = elf["extent"] * SECTOR
    size = elf["size"]
    if size <= 0 or offset + size > iso_size:
        raise GuardError(
            f"Boot-ELF {elf_name!r}: Extent/Groesse ausserhalb der ISO "
            f"(offset={offset}, size={size}, iso={iso_size})")
    return elf_name.decode("ascii", "replace"), offset, size


def scan_range(f, offset, size, forbiddens, chunk_size=CHUNK):
    """Streamend SHA-256 + verbotene Strings suchen. Gibt (sha, hits, magic)."""
    forbiddens = [bytes(x) for x in forbiddens if x]
    overlap = (max((len(x) for x in forbiddens), default=1) - 1)
    h = hashlib.sha256()
    hits = []
    seen = set()
    f.seek(offset)
    remaining = size
    tail = b""
    pos = 0  # ELF-relative Position des naechsten Chunks
    magic = b""
    while remaining > 0:
        chunk = f.read(min(chunk_size, remaining))
        if not chunk:
            raise GuardError(f"unerwartetes Dateiende in ELF, {remaining} Byte fehlen")
        if pos == 0:
            magic = chunk[:4]
        h.update(chunk)
        buf = tail + chunk
        base = pos - len(tail)
        for needle in forbiddens:
            start = 0
            while True:
                idx = buf.find(needle, start)
                if idx < 0:
                    break
                at = base + idx
                key = (needle, at)
                if key not in seen:
                    seen.add(key)
                    hits.append((needle, at))
                start = idx + 1
        tail = buf[len(buf) - overlap:] if overlap else b""
        pos += len(chunk)
        remaining -= len(chunk)
    hits.sort(key=lambda kv: (kv[1], kv[0]))
    return h.hexdigest(), hits, magic


def check_iso(iso_path, *, expect_sha256, expect_size=None, bootname=None,
              pvd_table=False, forbiddens=DEFAULT_FORBID):
    """Pruefung ohne Ausgabe. Gibt Ergebnis-Dict zurueck; FAILs als Fehlerliste.

    Das Dict enthaelt immer: ok (bool), errors (Liste), elf_name,
    elf_size, elf_sha256, hits (Liste (needle, offset)). Kettenfehler
    und fehlende Datei werden zu ok=False statt Ausnahme (CLI-nah),
    ungueltige Soll-Angaben werfen ValueError.
    """
    expect_sha256 = check_sha256_hex(expect_sha256)
    result = {"ok": False, "errors": [], "elf_name": None,
              "elf_size": None, "elf_sha256": None, "hits": []}
    try:
        f = open(iso_path, "rb")
    except OSError as exc:
        result["errors"].append(f"ISO nicht lesbar: {exc}")
        return result
    with f:
        f.seek(0, 2)
        iso_size = f.tell()
        try:
            name, offset, size = find_boot_elf(
                f, iso_size, bootname=bootname, pvd_table=pvd_table)
        except GuardError as exc:
            result["errors"].append(str(exc))
            return result
        result["elf_name"] = name
        result["elf_size"] = size
        try:
            sha, hits, magic = scan_range(f, offset, size, forbiddens)
        except GuardError as exc:
            result["errors"].append(str(exc))
            return result
        result["elf_sha256"] = sha
        result["hits"] = hits
        if magic != ELF_MAGIC:
            result["errors"].append(f"ELF-Magic {magic!r} statt \\x7fELF")
        if expect_size is not None and size != expect_size:
            result["errors"].append(
                f"ELF-Groesse {size} != erwartet {expect_size} (gekuerzt/verlaengert?)")
        if sha != expect_sha256:
            result["errors"].append(
                f"ELF-SHA-256 {sha} != erwartet {expect_sha256} (manipuliert/falsche ELF?)")
        for needle, at in hits:
            result["errors"].append(
                f"verbotene aktive QA-Zeichenfolge {needle!r} bei ELF-Byte {at}")
        result["ok"] = not result["errors"]
        return result


def load_forbiddens(extra=(), forbid_file=None):
    needles = list(DEFAULT_FORBID)
    for value in extra or ():
        needles.append(value.encode() if isinstance(value, str) else bytes(value))
    if forbid_file:
        with open(forbid_file, "r", encoding="utf-8") as fh:
            for line in fh:
                line = line.strip()
                if line and not line.startswith("#"):
                    needles.append(line.encode())
    # Duplikate entfernen, Reihenfolge behalten; leere Eintraege weg.
    out = []
    for needle in needles:
        if needle and needle not in out:
            out.append(needle)
    return tuple(out)


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("iso", help="zu pruefende ISO (nur gelesen)")
    p.add_argument("--expect-elf-sha256", required=True,
                   help="Soll-SHA-256 der Boot-ELF (unabhaengig pinnen, Pflicht)")
    p.add_argument("--expect-size", type=int, default=None,
                   help="optionale Soll-Groesse der Boot-ELF in Byte")
    p.add_argument("--bootname", default=None,
                   help="Boot-ELF-Name ohne ;1 (Standard: aus SYSTEM.CNF, sonst SLES_999.99)")
    p.add_argument("--pvd-table", action="store_true",
                   help="Pfadtabelle ueber PVD-Zeiger statt Sektor 257")
    p.add_argument("--forbid", action="append", default=[],
                   help="zusaetzlich verbotene Zeichenfolge (wiederholbar)")
    p.add_argument("--forbid-file", default=None,
                   help="Textdatei mit verbotenen Zeichenfolgen, eine je Zeile (# = Kommentar)")
    args = p.parse_args(argv)
    try:
        check_sha256_hex(args.expect_elf_sha256)
        forbiddens = load_forbiddens(args.forbid, args.forbid_file)
    except (ValueError, OSError) as exc:
        p.error(str(exc))
    result = check_iso(
        args.iso, expect_sha256=args.expect_elf_sha256,
        expect_size=args.expect_size, bootname=args.bootname,
        pvd_table=args.pvd_table, forbiddens=forbiddens)
    if result["elf_name"] is not None:
        print(f"INFO Boot-ELF {result['elf_name']} {result['elf_size']} Byte "
              f"SHA-256 {result['elf_sha256']}")
    else:
        print("INFO Boot-ELF nicht gefunden")
    if result["hits"]:
        for needle, at in result["hits"]:
            print(f"FAIL verbotene QA-Zeichenfolge {needle!r} bei ELF-Byte {at}")
    if result["ok"]:
        print("PASS Boot-ELF SHA-256, Groesse und QA-Zeichenfolgen")
        print("RESULT OK")
        return 0
    for err in result["errors"]:
        if "verbotene aktive QA-Zeichenfolge" in err:
            continue  # bereits oben gedruckt
        print(f"FAIL {err}")
    print(f"RESULT FAIL ({len(result['errors'])} Fehler)")
    return 1


if __name__ == "__main__":
    sys.exit(main())

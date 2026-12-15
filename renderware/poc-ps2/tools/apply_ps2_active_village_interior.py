#!/usr/bin/env python3
"""GTA-ACTIVE-VILLAGE-INTERIOR HOOK: Port-Paket B fuer main_ps2.cpp
(aktive Linie 3dc39e2, wt-145).

Verdrahtet drei Grafik-Module sauber in die Engine, ohne
bestehende Hooks zu aendern:

  1. Includes gta_ps2_gfx_crossing_clock.h (16 dynamische Boxen:
     Bahnuebergang + Kirchturm-Uhr) und
     gta_ps2_gfx_village_charm.h (44 statische Boxen:
     Ortsschilder/Dorfbrunnen/Blumenkaesten/Post-Punkte) hinter
     der letzten PORT-DRESSING-Include-Zeile
  2. Include gta_ps2_gfx_hall_interior.h (46 statische Boxen:
     Deckenlichtbaender, Bodenlaeufer, Pinnwaende, Pflanzen)
     direkt vor buildRoom() (dort stehen addBox/addGlowBox/
     makeColor schon; die statische Bau-Schleife nutzt sie)
  3. Adapter-Block vor portBuildDressing():
     vcHostAddBox -> appendCpuBox mit Einheitsachsen/Textur/
     Leuchtflagge + vcBootHook mit Pool- und Statik-Wache,
     ccHostAddBox/ccHostUpdateBox (volle Achsen, sec neu) +
     ccBootHook mit Pool- und Dynamikbereichs-Wache,
     ccRenderTickHook (RB18-Wache, Spielstunde dayClock,
     Innenraum-Schutz aus Hallenrechteck + insideEnterable-
     Building)
  4. Statik-Aufrufe vcBootHook() + gtaGfxHallInteriorBuild()
     direkt nach portBuildDressing() beim Weltbau, also VOR
     playerCpuStart (statischer Bereich, 90 Boxen)
  5. ccBootHook() direkt nach portBulliBoot(), also NACH dem
     Spieler-Block (alle 16 Boxen im dynamischen Bereich)
  6. Tick-Aufruf ccRenderTickHook(dt) in updateGame direkt
     nach updateSections (jeder Frame, 0 Host-Calls im
     Ruhezustand dank Dirty-Vergleich im Modul)

Zur RB18-Position: Die aktive Linie 3dc39e2 fuehrt KEINEN
Zugzustand (keine routes/alive-Einbindung, kein Zug-Mesh in
meshes_embedded.h; Wortsuche train/RB18/alive in main_ps2.cpp:
0 Treffer). Der Tick speist daher einen fernen Waechter-Wert
(Kreuzung + 10000 m Ost): Schranken/Blinker bleiben offen und
dunkel, die Kirchturm-Uhr laeuft echt ueber dayClock. Sobald
ein Zugzustand existiert, muss nur der Waechter-Wert durch
die echte RB18-Kopfposition ersetzt werden - Modul, Dirty-
Logik und 95-m-Regel bleiben unveraendert.

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker oder ist er
nicht eindeutig (anderer Quellstand), bricht das Skript laut
ab (Exit 1), statt halb zu patchen. Die Datei wird als Latin-1
gelesen/geschrieben und ihr CRLF/LF-Stil bleibt 1:1 erhalten.
Pool der aktiven Linie: cpuBoxes[MAX_CPU_BOXES] (24576).

Aufruf:
  python apply_ps2_active_village_interior.py [--dry-run]
                                              [--apply]
                                              [--target PFAD]

Ohne --apply wird nur berichtet (Trockenlauf); mit --apply
wird geschrieben. Standardziel ist ../main_ps2.cpp relativ zu
diesem Skript. Marker aller Schritte:
 // GTA-ACTIVE-VILLAGE-INTERIOR HOOK
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"
MARK = "// GTA-ACTIVE-VILLAGE-INTERIOR HOOK"

ANCHOR_INCLUDE = ('#include "gta_ps2_gfx_hero_polish.h" // PORT-DRESSING '
                  '// Anti-Aliased-Schrift 256x128, proportional '
                  '(tools/gen_ps2_font.py)')
INSERT_INCLUDE = [MARK + ': Bahnuebergang & Kirchturm-Uhr (16 dyn. Boxen)',
                  '#include "gta_ps2_gfx_crossing_clock.h" ' + MARK,
                  '#include "gta_ps2_gfx_village_charm.h" ' + MARK +
                  ' // Ortsschilder/Dorfbrunnen/Blumenkaesten/Post (44)']
MARK_INCLUDE = '#include "gta_ps2_gfx_crossing_clock.h" ' + MARK

ANCHOR_HALL_INCLUDE = "static void buildRoom() {"
INSERT_HALL_INCLUDE = [
    MARK + ': LAB-Hallen-Innenraum (46 statische Boxen, addBox-Stil:',
    '// nach addBox/addGlowBox/makeColor und vor buildRoom() einbinden',
    '#include "gta_ps2_gfx_hall_interior.h" ' + MARK,
]
MARK_HALL_INCLUDE = '#include "gta_ps2_gfx_hall_interior.h" ' + MARK

ANCHOR_ADAPTER = "static void portBuildDressing() {"
MARK_ADAPTER = "GTA-ACTIVE-VILLAGE-INTERIOR HOOK: Dorfcharme/Uebergang/Innenraum (Adapter)"
ADAPTER_BLOCK = r"""// ---- GTA-ACTIVE-VILLAGE-INTERIOR HOOK: Dorfcharme/Uebergang/Innenraum (Adapter) ----
// Port-Paket B (wt-145) auf der aktiven Linie 3dc39e2: 44 statische
// Dorfcharme-Boxen (vc) + 46 statische Hallen-Innenraum-Boxen (hall,
// Aufruf unten beim Weltbau ueber die addBox-Schleife) VOR dem
// Spieler-Block, 16 dynamische Uebergang/Uhr-Boxen (cc) NACH dem
// Spieler-Block. Alle Boxen ueber appendCpuBox (Pool-Wache und
// sec/rad macht die aktive Linie), 0 neue Wandkollisionen, keine Atomics.
// RB18-Wache: Die aktive Linie fuehrt keinen Zugzustand (kein
// routes/alive-Include, kein Zug-Mesh) - ccRenderTickHook speist
// einen fernen Waechter-Wert (Kreuzung + 10000 m), Schranken und
// Blinker bleiben offen/dunkel; die Kirchturm-Uhr laeuft echt
// ueber dayClock. Spaeter nur den Waechter-Wert ersetzen.
static int vcHostAddBox(void *ctx, float cx, float cy, float cz,
                        float hx, float hy, float hz,
                        int r, int g, int b, int texId, int glow) {
    float cen[3];
    float ax0[3] = {1.0f, 0.0f, 0.0f};
    float ax1[3] = {0.0f, 1.0f, 0.0f};
    float ax2[3] = {0.0f, 0.0f, 1.0f};
    int ci;
    (void)ctx;
    cen[0] = cx; cen[1] = cy; cen[2] = cz;
    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                      makeColor(r, g, b));
    if (ci < 0) return -1;
    cpuBoxes[ci].texTop = texId;
    cpuBoxes[ci].texSide = texId;
    cpuBoxes[ci].glow = glow ? 1 : 0;
    return ci;
}
static VcState g_vcState;
static VcHost g_vcHost;
static int g_vcEnabled = 0;
static void vcBootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("village charm AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + VC_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("village charm AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, VC_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_vcHost.addBox = vcHostAddBox;
    g_vcHost.ctx = 0;
    if (vcBuild(&g_vcState, &g_vcHost) != VC_BOX_COUNT) {
        printf("village charm AUS: nur %d boxen gebaut\n",
               g_vcState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_vcEnabled = 1;
    printf("village charm ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_vcState.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
static int ccHostAddBox(void *ctx, float cx, float cy, float cz,
                        float hx, float hy, float hz,
                        int r, int g, int b, int glow) {
    float cen[3];
    float ax0[3] = {1.0f, 0.0f, 0.0f};
    float ax1[3] = {0.0f, 1.0f, 0.0f};
    float ax2[3] = {0.0f, 0.0f, 1.0f};
    int ci;
    (void)ctx;
    cen[0] = cx; cen[1] = cy; cen[2] = cz;
    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                      makeColor(r, g, b));
    if (ci < 0) return -1;
    cpuBoxes[ci].texTop = -1;
    cpuBoxes[ci].texSide = -1;
    cpuBoxes[ci].glow = glow ? 1 : 0;
    return ci;
}
static int ccHostUpdateBox(void *ctx, int idx,
                           float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           float ax0x, float ax0y, float ax0z,
                           float ax1x, float ax1y, float ax1z,
                           float ax2x, float ax2y, float ax2z,
                           int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->ax0[0] = ax0x; box->ax0[1] = ax0y; box->ax0[2] = ax0z;
    box->ax1[0] = ax1x; box->ax1[1] = ax1y; box->ax1[2] = ax1z;
    box->ax2[0] = ax2x; box->ax2[1] = ax2y; box->ax2[2] = ax2z;
    box->hx = hx; box->hy = hy; box->hz = hz;
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    box->rad = sqrtf(hx * hx + hy * hy + hz * hz);
    box->sec = secIndexOf(cx, cy);
    return 1;
}
static CcState g_ccState;
static CcHost g_ccHost;
static int g_ccEnabled = 0;
static void ccBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0)
        ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 20 > MAX_CPU_BOXES) {
        printf("crossing clock AUS: cpuBoxes=%d + 20 > %d\n",
               numCpuBoxes, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("crossing clock AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_ccHost.addBox = ccHostAddBox;
    g_ccHost.updateBox = ccHostUpdateBox;
    g_ccHost.ctx = 0;
    if (ccBootReserve(&g_ccState, &g_ccHost) != CC_BOX_COUNT) {
        printf("crossing clock AUS: nur %d boxen gebaut\n",
               g_ccState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_ccEnabled = 1;
    printf("crossing clock ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_ccState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void ccRenderTickHook(float dt) {
    int inInterior;
    if (!g_ccEnabled) return;
    inInterior = (fabsf(playerX) < 14.15f && playerY > -8.15f
                  && playerY < 8.15f) ? 1 : 0;
    if (!inInterior && insideEnterableBuilding(playerX, playerY, 0))
        inInterior = 1;
    ccTick(&g_ccState, &g_ccHost, dt, CC_CROSS_X + 10000.0f, CC_CROSS_Y,
           dayClock, inInterior); // GTA-ACTIVE-VILLAGE-INTERIOR HOOK
}
"""

ANCHOR_STATIC = "    portBuildDressing();"
INSERT_STATIC = [
    "    vcBootHook(); " + MARK + ": Dorfcharme statisch vor Spieler-Block",
    "    gtaGfxHallInteriorBuild(); " + MARK +
    ": Hallen-Innenraum statisch vor Spieler-Block",
]
MARK_STATIC = "    vcBootHook(); " + MARK

ANCHOR_BOOT = ("    portBulliBoot(); // PORT-BULLI: Anbauteile im "
               "dynamischen Bereich")
INSERT_BOOT = ["    ccBootHook(); " + MARK +
               ": Uebergang/Uhr im dynamischen Bereich"]
MARK_BOOT = "    ccBootHook(); " + MARK

ANCHOR_TICK = "    updateSections(false);        // R12: Abschnitt beim Kreuzen nachladen"
INSERT_TICK = ["    if (g_ccEnabled) ccRenderTickHook(dt); " + MARK +
               ": 0 Calls im Ruhezustand"]
MARK_TICK = "ccRenderTickHook(dt); " + MARK


def patch_step(src, anchors, make_replacement, marker, label, report):
    """Ersten eindeutigen Anker ersetzen; gesetzte Schritte
    ueberspringen. Mehrdeutiger oder fehlender Anker bricht
    laut ab (Exit 1), statt halb zu patchen."""
    if marker in src:
        report.append("SKIP  " + label + " (schon drin)")
        return src
    for anchor in anchors:
        hits = src.count(anchor)
        if hits == 1:
            report.append("SETZE " + label)
            return src.replace(anchor, make_replacement(anchor), 1)
        if hits > 1:
            raise SystemExit(
                "ANKER MEHRDEUTIG: " + label + ": "
                + repr(anchor[:80]) + " (Treffer=%d) - "
                "Quellstand weicht ab, haendisch pruefen" % hits)
    raise SystemExit(
        "ANKER FEHLT: " + label + ": " + repr(anchors[0][:80])
        + " - Quellstand weicht ab, haendisch pruefen")


def build_patched(src):
    """Alle sechs Schritte in der Reihenfolge anwenden."""
    report = []
    src = patch_step(
        src, [ANCHOR_INCLUDE],
        lambda a: a + "\n" + "\n".join(INSERT_INCLUDE),
        MARK_INCLUDE, "Includes crossing_clock/village_charm", report)
    src = patch_step(
        src, [ANCHOR_HALL_INCLUDE],
        lambda a: "\n".join(INSERT_HALL_INCLUDE) + "\n" + a,
        MARK_HALL_INCLUDE, "Include hall_interior vor buildRoom", report)
    src = patch_step(
        src, [ANCHOR_ADAPTER],
        lambda a: ADAPTER_BLOCK + "\n" + a,
        MARK_ADAPTER, "Adapter-Block vc/cc Hosts + Boot/Tick-Hooks",
        report)
    src = patch_step(
        src, [ANCHOR_STATIC],
        lambda a: a + "\n" + "\n".join(INSERT_STATIC),
        MARK_STATIC, "Statik-Boot vc+hall nach portBuildDressing",
        report)
    src = patch_step(
        src, [ANCHOR_BOOT],
        lambda a: a + "\n" + "\n".join(INSERT_BOOT),
        MARK_BOOT, "ccBootHook nach portBulliBoot", report)
    src = patch_step(
        src, [ANCHOR_TICK],
        lambda a: a + "\n" + "\n".join(INSERT_TICK),
        MARK_TICK, "Tick ccRenderTickHook in updateGame", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="Port-Paket B Verdrahtung fuer main_ps2.cpp "
                    "(aktive Linie 3dc39e2)")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="schreiben; ohne --apply Trockenlauf")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    write_mode = bool(args.apply and not args.dry_run)
    if args.dry_run and args.apply:
        parser.error("--dry-run und --apply schliessen sich aus")
    target = Path(args.target) if args.target else DEFAULT_TARGET
    if not target.is_file():
        raise SystemExit("DATEI FEHLT: " + str(target))
    # Latin-1 + Zeilenenden: Bytes und CRLF/LF-Stil der Datei
    # bleiben 1:1 erhalten (kein UTF-8-Ersatz, kein Umbau).
    raw = target.read_bytes()
    crlf = b"\r\n" in raw
    src = raw.decode("latin-1").replace("\r\n", "\n")
    patched, report = build_patched(src)
    changed = patched != src

    print("GTA-ACTIVE-VILLAGE-INTERIOR Patch "
          + ("WRITE" if write_mode else "DRY-RUN"))
    print("Ziel: " + str(target))
    for line in report:
        print("  " + line)
    if write_mode and changed:
        out = patched.replace("\n", "\r\n") if crlf else patched
        target.write_bytes(out.encode("latin-1"))
        print("GESCHRIEBEN: +%d Zeichen" % (len(patched) - len(src)))
    elif write_mode:
        print("UNVERAENDERT: alle Schritte waren schon gesetzt "
              "(idempotent, 0 Aenderungen)")
    else:
        print("NICHT GESCHRIEBEN (Dry-Run); ausstehende Schritte: %d"
              % sum(1 for ln in report if ln.startswith("SETZE")))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

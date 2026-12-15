#!/usr/bin/env python3
"""PS2-Rural-Life-Verdrahtung fuer main_ps2.cpp (wt-99).

Verbindet gta_hesepe_rural_life.h (Stichkanal-Binnenschiff,
Niedersachsen-Traktor auf dem Wirtschaftsweg-Ring und 4 kreisende
Stoerche, 14 Boxen, 0 wallCols, 0 Laufzeit-sinf im Modul) sauber
mit der Engine, ohne bestehende Hooks zu aendern:

  1. Include hinter gta_hesepe_visual_life.h (Welle 4)
  2. Vorwaertsdeklarationen rlBootHook()/rlFrameHook(dt) hinter
     vlFrameHook()
  3. Adapter-Block vor vlRenderTickHook():
     rlHostAddBox -> appendCpuBox (kein librw-Atomic),
     rlHostUpdateBox -> cen + ax0/ax1/ax2 (yaw wie in
     vlAxesFromRPY(yaw, 0, 0)) + col/colB/glow in O(1),
     rlBootHook mit Pool-Wache (16 freie Plaetze in
     cpuBoxes[3800]) und Dynamikbereichs-Wache,
     rlFrameHook merkt nur dt (wie vlFrameHook)
  4. rlBootHook() direkt nach vlBootHook() beim Weltbau
     (Spieler-Block steht schon: alle 14 Boxen ab
     playerCpuStart -> immer live gezeichnet)
  5. rlFrameHook(dt) direkt nach vlFrameHook(dt) im
     updateGame-Takt (hinter den Pause-/Menue-Rueckspruengen,
     also nur bei laufendem Spiel; bei pauseOpen/mainMenu
     steht die Zeit sauber still)
  6. rlRenderTickHook() direkt nach vlRenderTickHook() im
     Renderer; dort laeuft rlTick(&g_rlState, &g_rlHost, dt,
     glowAmt) mit dem dt aus Schritt 5 und dem glowAmt dieses
     Bildes (nach updateDayLighting, vor Box-Emit)

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker (anderer
Quellstand), bricht das Skript laut ab (Exit 1), statt halb zu
patchen. Die Datei wird als Latin-1 gelesen/geschrieben und
ihr CRLF/LF-Stil bleibt 1:1 erhalten. Alle Anker existieren
identisch in e8a9de0 (Welle 4) und in Welle 5/6 (Nachtlaternen
eingefuegt), das Skript ist zu beiden Staenden kompatibel.

Aufruf:
  python apply_ps2_rural_life.py [--dry-run] [--apply] [--target PFAD]

Ohne --dry-run wird gepatcht (--apply ist die explizite
Schreibform); mit --dry-run wird nur der Bericht gedruckt
(Exit 0, Datei unveraendert). Standardziel ist ../main_ps2.cpp
relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

INCLUDE_LINE = ('#include "gta_hesepe_rural_life.h" // GTA-RURAL-LIFE HOOK: '
                'Stichkanal-Binnenschiff/Traktor/Stoerche (Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_hesepe_visual_life.h" // WAVE4-VL HOOK: '
                  'Windraeder/B68-Portal/Wahrzeichen-Gluehen (Adapter unten)')
MARK_INCLUDE = '#include "gta_hesepe_rural_life.h"'

ANCHOR_FWD = ("static void vlFrameHook(float dt); // WAVE4-VL HOOK: "
              "dt fuer vlTick im Renderer merken")
RL_FWD = ("static void rlBootHook();          // GTA-RURAL-LIFE HOOK: "
          "Rural-Life-Boxen beim Weltbau (Adapter unten)\n"
          "static void rlFrameHook(float dt); // GTA-RURAL-LIFE HOOK: "
          "dt fuer rlTick im Renderer merken")
MARK_FWD = "static void rlBootHook();"

ANCHOR_BOOT = ("    vlBootHook(); // WAVE4-VL HOOK: nach Spieler-Block "
               "-> dynamischer Bereich")
CALL_BOOT = ("\n    rlBootHook(); // GTA-RURAL-LIFE HOOK: direkt nach "
             "vlBootHook -> dynamischer Bereich")
MARK_BOOT = "    rlBootHook(); // GTA-RURAL-LIFE HOOK"

ANCHOR_FRAME = ("    vlFrameHook(dt); // WAVE4-VL HOOK: dt fuer vlTick "
                "im Renderer merken")
CALL_FRAME = ("\n    rlFrameHook(dt); // GTA-RURAL-LIFE HOOK: dt fuer "
              "rlTick im Renderer merken")
MARK_FRAME = "rlFrameHook(dt); // GTA-RURAL-LIFE HOOK"

ANCHOR_BLOCK = "static void vlRenderTickHook() {"
MARK_BLOCK = "GTA-RURAL-LIFE HOOK: Hesepe Rural Life (Adapter)"

ANCHOR_RENDER = ("    vlRenderTickHook(); // WAVE4-VL HOOK: "
                 "Rotoren/Gluehen mit aktuellem glowAmt, vor Box-Emit")
CALL_RENDER = ("\n    rlRenderTickHook(); // GTA-RURAL-LIFE HOOK: "
               "Binnenschiff/Traktor/Stoerche mit aktuellem glowAmt, "
               "vor Box-Emit")
MARK_RENDER = "rlRenderTickHook(); // GTA-RURAL-LIFE HOOK"

ADAPTER_BLOCK = r"""// ---- GTA-RURAL-LIFE HOOK: Hesepe Rural Life (Adapter) ----
// 14 lebendige Detail-Boxen aus gta_hesepe_rural_life.h: ein
// Binnenschiff auf dem Stichkanal (5), ein Niedersachsen-Traktor
// mit Kipper auf dem Wirtschaftsweg-Ring (5) und 4 kreisende
// Stoerche (4). Je Box genau ein appendCpuBox (kein librw-Atomic,
// allAtomics[3072] bleibt frei), 0 wallCols (Schiff auf Wasser,
// Traktor auf Feldweg, Voegel in Hoehe).
// Boot-Reihenfolge: rlBootHook laeuft beim Weltbau direkt nach
// vlBootHook, also nach dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen bereits). Alle 14 Boxen liegen damit im
// dynamischen Bereich (Index >= playerCpuStart + playerCpuCount)
// und werden vom Renderer jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 16 freie Plaetze in cpuBoxes[3800] bleibt
// Rural Life aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: rlFrameHook merkt nur dt (wie vlFrameHook: Pause/Menue
// kehren in updateGame vorher zurueck, die Zeit steht sauber
// still); rlTick laeuft im rlRenderTickHook direkt nach
// vlRenderTickHook mit dem glowAmt dieses Bildes (nach
// updateDayLighting, vor Box-Emit):
// rlTick(&g_rlState, &g_rlHost, dt, glowAmt) - 14 updateBox in
// O(1) je Aufruf, Positionslicht/Scheinwerfer ab glowAmt > 0,25.
// updateBox-Gier exakt wie in vlAxesFromRPY(yaw, 0, 0) bzw.
// hesepeHostAddRotBox: ax0 = Vorwaerts (cos, sin, 0),
// ax1 = Links (-sin, cos, 0), ax2 = Oben (0, 0, 1); Halbmassen
// und rad bleiben vom addBox unveraendert.
static void rlAxesYaw(float yaw, float *ax0, float *ax1, float *ax2) {
    float cy = cosf(yaw), sy = sinf(yaw);
    ax0[0] = cy;   ax0[1] = sy; ax0[2] = 0.0f;
    ax1[0] = -sy;  ax1[1] = cy; ax1[2] = 0.0f;
    ax2[0] = 0.0f; ax2[1] = 0.0f; ax2[2] = 1.0f;
}
struct HesepeRlAdapter : public GtaRuralLifeHost {
    virtual int addBox(float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow, void *ctx) {
        float cen[3];
        float ax0[3], ax1[3], ax2[3];
        int ci;
        (void)ctx;
        rlAxesYaw(0.0f, ax0, ax1, ax2);
        cen[0] = cx; cen[1] = cy; cen[2] = cz;
        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                          makeColor(r, g, b));
        if (ci < 0) return -1;
        cpuBoxes[ci].texTop = -1;
        cpuBoxes[ci].texSide = -1;
        cpuBoxes[ci].glow = glow ? 1 : 0;
        return ci;
    }
    virtual void updateBox(int idx,
                           float cx, float cy, float cz, float yaw,
                           int r, int g, int b, int glow, void *ctx) {
        float ax0[3], ax1[3], ax2[3];
        CpuBox *box;
        (void)ctx;
        if (idx < 0 || idx >= numCpuBoxes) return;
        box = &cpuBoxes[idx];
        rlAxesYaw(yaw, ax0, ax1, ax2);
        box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
        box->ax0[0] = ax0[0]; box->ax0[1] = ax0[1]; box->ax0[2] = ax0[2];
        box->ax1[0] = ax1[0]; box->ax1[1] = ax1[1]; box->ax1[2] = ax1[2];
        box->ax2[0] = ax2[0]; box->ax2[1] = ax2[1]; box->ax2[2] = ax2[2];
        box->col = makeColor(r, g, b);
        box->colB = box->col;
        box->glow = glow ? 1 : 0;
    }
};
static GtaRuralLifeState g_rlState;
static HesepeRlAdapter g_rlHost;
static int g_rlEnabled = 0;
static float g_rlLastDt = 0.0f;
static void rlBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 16 > 3800) {
        printf("hesepe rural life AUS: cpuBoxes=%d + 16 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("hesepe rural life AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    if (rlBuild(&g_rlState, &g_rlHost) != RL_BOX_COUNT) {
        printf("hesepe rural life AUS: nur %d boxen gebaut\n",
               g_rlState.boxCount);
        fflush(stdout);
        return;
    }
    g_rlEnabled = 1;
    printf("hesepe rural life ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_rlState.boxCount, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void rlFrameHook(float dt) {
    // Nur dt merken: rlTick laeuft im Renderer direkt nach
    // vlRenderTickHook, damit glowAmt den Stand dieses Bildes hat.
    if (!g_rlEnabled) return;
    g_rlLastDt = dt;
}
static void rlRenderTickHook() {
    float dt;
    if (!g_rlEnabled) return;
    dt = g_rlLastDt;
    g_rlLastDt = 0.0f; // verbraucht: Zusatz-Renders bewegen nichts weiter
    rlTick(&g_rlState, &g_rlHost, dt, glowAmt); // GTA-RURAL-LIFE HOOK
}
"""


def patch_step(src, anchor, replacement, marker, label, report):
    """Einen Anker einmal ersetzen; schon gesetzte Schritte uebersprungen."""
    if marker in src:
        report.append("SKIP  " + label + " (schon drin)")
        return src
    if src.count(anchor) != 1:
        raise SystemExit(
            "ANKER FEHLT: " + label + ": " + repr(anchor[:80]) +
            " (Treffer=%d) - Quellstand weicht ab, haendisch pruefen"
            % src.count(anchor))
    report.append("SETZE " + label)
    return src.replace(anchor, replacement, 1)


def build_patched(src):
    """Alle sechs Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + "\n" + INCLUDE_LINE,
        MARK_INCLUDE, "Include rural_life.h", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + RL_FWD,
        MARK_FWD, "Vorwaertsdeklarationen rlBootHook/rlFrameHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + "\n" + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host + rlBootHook/Frame/Render)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach vlBootHook", report)
    src = patch_step(
        src, ANCHOR_FRAME, ANCHOR_FRAME + CALL_FRAME,
        MARK_FRAME, "Frame-Aufruf nach vlFrameHook", report)
    src = patch_step(
        src, ANCHOR_RENDER, ANCHOR_RENDER + CALL_RENDER,
        MARK_RENDER, "Render-Aufruf nach vlRenderTickHook", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2-Rural-Life-Verdrahtung fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="explizit schreiben (Standard ohne --dry-run)")
    parser.add_argument("--write", action="store_true",
                        help="Alias zu --apply (wie apply_ps2_night_lamps.py)")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    args = parser.parse_args(argv)
    write_mode = args.apply or args.write or not args.dry_run
    if args.dry_run:
        write_mode = False
    target = Path(args.target) if args.target else DEFAULT_TARGET
    if not target.is_file():
        raise SystemExit("DATEI FEHLT: " + str(target))
    # Latin-1 + Zeilenenden: Bytes und CRLF/LF-Stil der Datei bleiben
    # 1:1 erhalten (kein UTF-8-Ersatz, kein Umbau der ganzen Datei).
    raw = target.read_bytes()
    crlf = b"\r\n" in raw
    src = raw.decode("latin-1").replace("\r\n", "\n")
    patched, report = build_patched(src)
    changed = patched != src

    print("PS2-RURAL-LIFE Patch " + ("WRITE" if write_mode else "DRY-RUN"))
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

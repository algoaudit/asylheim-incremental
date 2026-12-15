#!/usr/bin/env python3
"""PS2-Grafik-Pfeiler-9-Verdrahtung fuer main_ps2.cpp (wt-116).

Verbindet gta_ps2_gfx_traffic_lights.h (28 Abend-Scheinwerfer
und rote Ruecklichter fuer alle 14 fahrenden Hesepe-Verkehrs-
fahrzeuge, exakt 28 dynamische Boxen, 0 Wandkollisionen) mit
der Engine, ohne bestehende Hooks zu aendern:

  1. Include hinter gta_hesepe_night_lamps.h (Welle 5)
  2. Vorwaertsdeklaration tlBootHook() hinter nlBootHook()
  3. Adapter-Block vor vlRenderTickHook():
     tlHostAddBox -> appendCpuBox (kein librw-Atomic),
     tlHostUpdateBox setzt Mittelpunkt/Halbmase/Quer- und
     Laengsachse/Farbe/glow,
     tlBootHook mit Pool-Wache (32 freie Plaetze in
     cpuBoxes[3800]) und Dynamikbereichs-Wache,
     tlRenderTickHook baut die 14 TlPosen aus den Alive-Slots
     (g_alive.slots: x/y/yaw/hidden, Art und halbe Laenge aus
     den Routen) und ruft tlTick mit glowAmt
  4. tlBootHook() direkt nach nlBootHook() beim Weltbau
     (Spieler-Block steht schon: alle 28 Boxen ab
     playerCpuStart -> immer live gezeichnet)
  5. tlRenderTickHook() direkt nach nlTick(...) im Renderer
     mit glowAmt dieses Bildes - 0 Host-Calls tagsueber im
     Beharrungszustand dank Dirty-Flag im Modul

Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: Ein bereits eingesetzter Schritt wird uebersprungen,
ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker (anderer
Quellstand, z. B. nicht Basis 4e8dd98), bricht das Skript laut
ab (Exit 1), statt halb zu patchen. Die Datei wird als Latin-1
gelesen/geschrieben und ihr CRLF/LF-Stil bleibt 1:1 erhalten.

Aufruf:
  python apply_ps2_gfx_traffic_lights.py [--dry-run] [--apply]
                                         [--target PFAD]

Ohne --dry-run wird gepatcht (--apply ist derselbe Modus und
wird nur zur Klarheit akzeptiert); mit --dry-run wird nur der
Bericht gedruckt (Exit 0, Datei unveraendert). Standardziel
ist ../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

INCLUDE_LINE = ('#include "gta_ps2_gfx_traffic_lights.h" '
                '// GTA-GFX-TRAFFIC-LIGHTS HOOK: Abend-'
                'Scheinwerfer & rote Ruecklichter (Adapter unten)')
ANCHOR_INCLUDE = ('#include "gta_hesepe_night_lamps.h" // WAVE5-NL '
                  'HOOK: 28 Abend-/Nacht-Laternen (Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_traffic_lights.h"'

ANCHOR_FWD = ("static void nlBootHook();          // WAVE5-NL HOOK: "
              "Nachtlaternen-Boxen beim Weltbau (Adapter unten)")
TL_FWD = ("static void tlBootHook();          "
          "// GTA-GFX-TRAFFIC-LIGHTS HOOK: Lichtbalken-Boxen beim "
          "Weltbau (Adapter unten)")
MARK_FWD = "static void tlBootHook();"

ANCHOR_BOOT = ("    nlBootHook(); // WAVE5-NL HOOK: direkt nach "
               "vlBootHook -> dynamischer Bereich")
CALL_BOOT = ("\n    tlBootHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK: "
             "direkt nach nlBootHook -> dynamischer Bereich")
MARK_BOOT = "    tlBootHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK"

ANCHOR_BLOCK = "static void vlRenderTickHook() {"
MARK_BLOCK = ("GTA-GFX-TRAFFIC-LIGHTS HOOK: Abend-Scheinwerfer "
              "& rote Ruecklichter (Adapter)")

ADAPTER_BLOCK = r"""// ---- GTA-GFX-TRAFFIC-LIGHTS HOOK: Abend-Scheinwerfer & rote Ruecklichter (Adapter) ----
// 28 Lichtbalken aus gta_ps2_gfx_traffic_lights.h: je Alive-Slot
// ein warmweisser Front-Scheinwerfer (255,244,200, glow) und ein
// tiefroter Ruecklicht-Balken (245,42,36, glow) fuer alle 14
// fahrenden Hesepe-Fahrzeuge (Autos, HESEPE-LAB-Bus, RB18). Genau
// 28 appendCpuBox (kein librw-Atomic, keine Textur), 0 Wand-
// kollisionen, tagsueber alle auf z = -50 m geparkt und im
// Beharrungszustand 0 Host-Aufrufe (tlTick vergleicht nur das
// Dirty-Ziel je Box); abends/nachts fahren die Balken exakt an
// Front und Heck entlang yaw mit (64er-Richtungstabelle im
// Modul, Achsen werden hier in die CpuBox uebernommen).
// Boot-Reihenfolge: tlBootHook laeuft beim Weltbau direkt nach
// nlBootHook, also nach dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen bereits). Alle 28 Boxen liegen damit im
// dynamischen Bereich (Index >= playerCpuStart+playerCpuCount)
// und werden vom Renderer jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 32 freie Plaetze in cpuBoxes[3800] bleiben
// die Fahrzeuglichter aus (kein Ueberlauf; appendCpuBox waecht).
// Tick: tlRenderTickHook laeuft im vlRenderTickHook direkt nach
// nlTick mit glowAmt dieses Bildes (nach updateDayLighting, vor
// Emit); die 14 Posen kommen aus g_alive.slots nach dem
// aliveFrameHook dieses Bildes, Art und halbe Laenge aus den
// Routen (PKW/LKW, Bus; Zugwagen mit Vorgabe 5,5 m).
static int tlHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int tlHostUpdateBox(void *ctx, int idx,
                           float cx, float cy, float cz,
                           float hx, float hy, float hz,
                           float ax0x, float ax0y,
                           float ax1x, float ax1y,
                           int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->ax0[0] = ax0x; box->ax0[1] = ax0y; box->ax0[2] = 0.0f;
    box->ax1[0] = ax1x; box->ax1[1] = ax1y; box->ax1[2] = 0.0f;
    box->ax2[0] = 0.0f; box->ax2[1] = 0.0f; box->ax2[2] = 1.0f;
    box->hx = hx; box->hy = hy; box->hz = hz;
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    box->rad = sqrtf(hx * hx + hy * hy + hz * hz);
    return 1;
}
static TlState g_tlState;
static TlHost g_tlHost;
static int g_tlEnabled = 0;
static void tlBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 32 > 3800) {
        printf("traffic lights AUS: cpuBoxes=%d + 32 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("traffic lights AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_tlHost.addBox = tlHostAddBox;
    g_tlHost.updateBox = tlHostUpdateBox;
    g_tlHost.ctx = 0;
    if (tlBuild(&g_tlState, &g_tlHost) != TL_BOX_COUNT) {
        printf("traffic lights AUS: nur %d boxen gebaut\n",
               g_tlState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_tlEnabled = 1;
    printf("traffic lights ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_tlState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void tlRenderTickHook() {
    TlPose poses[TL_VEHICLE_COUNT];
    int i;
    for (i = 0; i < TL_VEHICLE_COUNT; i++) {
        AliveMeshSlot *s = &g_alive.slots[i];
        poses[i].x = s->x;
        poses[i].y = s->y;
        poses[i].yaw = s->yaw;
        poses[i].halfLen = 0.0f;
        poses[i].active = 0;
        if (s->kind == L1R_REF_BUS) {
            poses[i].kind = TL_VEH_BUS;
            poses[i].halfLen = g_alive.routes.bus.halfLen;
        } else if (s->kind == L1R_REF_TRAIN) {
            poses[i].kind = TL_VEH_TRAIN;
        } else {
            poses[i].kind = TL_VEH_CAR;
            if (s->refSlot >= 0 && s->refSlot < L1R_MAX_VEHICLES)
                poses[i].halfLen =
                    g_alive.routes.vehicles[s->refSlot].halfLen;
        }
        if (aliveEnabled && s->active && !s->hidden)
            poses[i].active = 1;
    }
    tlTick(&g_tlState, &g_tlHost, poses, TL_VEHICLE_COUNT, glowAmt);
}
"""

ANCHOR_TICK = ("    if (g_nlEnabled) nlTick(&g_nlState, &g_nlHost, "
               "glowAmt); // WAVE5-NL HOOK: 0 Host-Calls bei "
               "konstantem glowAmt")
CALL_TICK = ("\n    if (g_tlEnabled) tlRenderTickHook(); "
             "// GTA-GFX-TRAFFIC-LIGHTS HOOK: 0 Calls tagsueber "
             "im Beharrungszustand")
MARK_TICK = "tlRenderTickHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK"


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
    """Alle fuenf Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + "\n" + INCLUDE_LINE,
        MARK_INCLUDE, "Include gfx_traffic_lights.h", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + TL_FWD,
        MARK_FWD, "Vorwaertsdeklaration tlBootHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + "\n" + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callbacks + tlBootHook)", report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach nlBootHook", report)
    src = patch_step(
        src, ANCHOR_TICK, ANCHOR_TICK + CALL_TICK,
        MARK_TICK, "Tick-Aufruf nach nlTick", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2-Grafik-Pfeiler-9-Verdrahtung fuer main_ps2.cpp")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="schreiben (Standard ohne --dry-run)")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
    parser.add_argument("--write", action="store_true",
                        help="explizit schreiben (wie --apply)")
    args = parser.parse_args(argv)
    write_mode = (args.apply or args.write or not args.dry_run)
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

    print("PS2-GFX-TRAFFIC-LIGHTS Patch "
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

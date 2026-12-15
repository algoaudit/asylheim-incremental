#!/usr/bin/env python3
"""PS2 Port-Paket A: Visuelle Atmosphaere & FX auf der aktiven Linie.

Verdrahtet die 5 FX-Header aus f4972c4 (Grand Unified Stack) in
main_ps2.cpp der aktiven 1:1-Linie (3dc39e2, wt-144), ohne
bestehende Hooks zu aendern:

  1. Includes (Partikel, Regen-Pfuetzen, Wasserglanz/Fahnen/Neon,
     Himmels-Halos/Sterne, Fahrzeuglichter) hinter dem
     PORT-DRESSING-Block
  2. Vorwaertsdeklarationen fxBootHook()/fxFrameHook(dt) hinter
     phoneSpeechPlay()
  3. Adapter-Block vor emitSkyDisc: Host-Rueckrufe auf
     appendCpuBox (sec/rad/hidden je Update wie bei den
     PORT-DRESSING-Adaptern), Boot je Modul mit Pool-Wache
     (MAX_CPU_BOXES mit 256 Reserve), fxFrameHook merkt dt,
     fxRenderTickHook mit glowAmt dieses Bildes (Partikel,
     Pfuetzen, Wasser/Fahnen, Fahrzeuglichter aus den echten
     trafficCars[0..3] + Heim-Bulli)
  4. fxBootHook() direkt nach portBulliBoot() beim Weltbau
     (Spieler-Block steht schon: alle FX-Boxen im dynamischen
     Bereich ab playerCpuStart)
  5. fxFrameHook(dt) direkt nach updateTrafficWalkers(dt, ...)
  6. fxRenderTickHook() direkt nach updateDayLighting() im
     Renderer (frisches glowAmt, vor dem Box-Emit)
  7. celDrawSky(...) am Ende von emitSky hinter den bestehenden
     Sonnen-/Mondscheiben (Senke fxCelQuadSink -> emitScreenQuadA,
     Blick aus viewFwd, Innenraum aus playerInHall())

Marker je Schritt: // GTA-ACTIVE-FX-BUNDLE HOOK
Jeder Schritt ist an einem exakten Ankertext festgemacht und
idempotent: ein zweiter Lauf aendert 0 Zeichen. Fehlt ein Anker
(anderer Quellstand), bricht das Skript laut ab (Exit 1), statt
halb zu patchen. Die Datei wird als Latin-1 gelesen/geschrieben
und ihr CRLF/LF-Stil bleibt 1:1 erhalten (Ziel ist reines CRLF).

Aufruf:
  python apply_ps2_active_fx_bundle.py [--dry-run] [--apply]
                                       [--target PFAD]

Ohne --dry-run wird gepatcht (--apply ist die explizite
Schreibform, --write ein Alias); mit --dry-run wird nur
berichtet (Exit 0, Datei unveraendert). Standardziel ist
../main_ps2.cpp relativ zu diesem Skript.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_TARGET = HERE.parent / "main_ps2.cpp"

MARKER = "// GTA-ACTIVE-FX-BUNDLE HOOK"

ANCHOR_INCLUDE = ('#include "gta_ps2_gfx_hero_polish.h" // PORT-DRESSING '
                  '// Anti-Aliased-Schrift 256x128, proportional '
                  '(tools/gen_ps2_font.py)')
INCLUDE_LINES = (
    '#include "gta_ps2_gfx_particles.h" ' + MARKER +
    ': Bulli-Auspuff/Staub + Abend-Gluehwuermchen (16 Boxen, Adapter unten)\n'
    '#include "gta_ps2_gfx_rain_puddles.h" ' + MARKER +
    ': Glanz-Pfuetzen + Tropfenringe (20 Boxen, Adapter unten)\n'
    '#include "gta_ps2_gfx_water_flags.h" ' + MARKER +
    ': Stichkanal-Glanz/Fahnen/Leuchtschilder (20 Boxen, Adapter unten)\n'
    '#include "gta_ps2_gfx_sky_celestials.h" ' + MARKER +
    ': Sonnen-/Mond-Halos + Nachtsterne (max. 20 Quads, Adapter unten)\n'
    '#include "gta_ps2_gfx_traffic_lights.h" ' + MARKER +
    ': Abend-Scheinwerfer + Ruecklichter (28 Boxen, Adapter unten)')
MARK_INCLUDE = '#include "gta_ps2_gfx_particles.h"'

ANCHOR_FWD = ("static void phoneSpeechPlay(); // Telefon-Event: "
              "echte Sprache (Audio-Kind 4)")
FX_FWD = ("static void fxBootHook();          " + MARKER +
          ": FX-Boxen beim Weltbau (Adapter unten)\n"
          "static void fxFrameHook(float dt); " + MARKER +
          ": dt fuer FX-Ticks im Renderer merken")
MARK_FWD = "static void fxBootHook();"

ANCHOR_BOOT = "    portBulliBoot(); // PORT-BULLI: Anbauteile im dynamischen Bereich"
CALL_BOOT = ("\n    fxBootHook(); " + MARKER +
             ": FX-Boxen im dynamischen Bereich")
MARK_BOOT = "    fxBootHook(); " + MARKER

ANCHOR_FRAME = "    updateTrafficWalkers(dt, elapsed);"
CALL_FRAME = ("\n    fxFrameHook(dt); " + MARKER +
              ": dt fuer FX-Ticks im Renderer merken")
MARK_FRAME = "    fxFrameHook(dt); " + MARKER

ANCHOR_RENDER = ("    updateDayLighting(); // Tagesphase fuer Himmel, "
                 "Nebel und Lichtton")
CALL_RENDER = ("\n    fxRenderTickHook(); " + MARKER +
               ": Partikel/Pfuetzen/Wasser/Fahrzeuglichter mit "
               "glowAmt dieses Bildes, vor Box-Emit")
MARK_RENDER = "    fxRenderTickHook(); " + MARKER

ANCHOR_BLOCK = ("static void emitSkyDisc(qword_t **pq, float sx, "
                "float sy, float rad, int r, int g, int b) {")
MARK_BLOCK = "GTA-ACTIVE-FX-BUNDLE HOOK: Visuelle Atmosphaere & FX (Adapter)"

ANCHOR_SKY = ("                emitSkyDisc(pq, sx, sy, 13.0f, 224, 234, 248);\n"
              "            }\n"
              "        }\n"
              "    }\n"
              "}")
CALL_SKY = ("                emitSkyDisc(pq, sx, sy, 13.0f, 224, 234, 248);\n"
            "            }\n"
            "        }\n"
            "    }\n"
            "    celDrawSky(dayClock,\n"
            "               atan2f(viewFwd[1], viewFwd[0]),\n"
            "               asinf(clampf(viewFwd[2], -1.0f, 1.0f)),\n"
            "               weatherState,\n"
            "               playerInHall() ? 1 : 0,\n"
            "               gameClock, fxCelQuadSink, (void *)pq); " + MARKER +
            ": Sonnen-/Mond-Halos + Sterne hinter den Scheiben, "
            "vor der 3D-Szene (max. 20 Quads)\n"
            "}")
MARK_SKY = "celDrawSky(dayClock,"

ADAPTER_BLOCK = r"""// ---- GTA-ACTIVE-FX-BUNDLE HOOK: Visuelle Atmosphaere & FX (Adapter) ----
// Port-Paket A auf der aktiven Linie (3dc39e2, wt-144): die 5
// FX-Header aus f4972c4 (Partikel, Regen-Pfuetzen, Wasserglanz/
// Fahnen/Neon, Himmels-Halos/Sterne, Fahrzeuglichter) werden
// hier wie die PORT-DRESSING-Module verdrahtet, ohne bestehende
// Hooks zu aendern. Alle Boxen ueber appendCpuBox (Pool-Wache
// und Abschnitte der aktiven Linie), 0 neue Wandkollisionen, im Beharrungs-
// zustand 0 Host-Aufrufe (Dirty-Vergleich in den Modulen).
// fx-Gemeinsamkeiten gegenueber den Vorgaenger-Adaptern:
//  - Update setzt zusaetzlich sec (secIndexOf), rad und hidden
//    (Parkstand z <= -49 m) nach, wie die PORT-BULLI-Adapter der
//    aktiven Linie; bewegte Boxen bleiben abschnittsrichtig.
//  - Fahrzeuglichter: Slots 0..3 = trafficCars[0..3] (Haupt-
//    strasse, Kurs aus dir), Slot 4 = Heim-Bulli (nur wenn sein
//    Mesh sichtbar ist, also kein geklautes Auto gefahren wird),
//    Slots 5..13 geparkt. Beim geklauten Auto folgt sein Slot
//    der Bulli-Position/-Yaw (Mesh-Lage aus bulliSyncMesh).
// Boot-Reihenfolge: fxBootHook laeuft beim Weltbau direkt nach
// portBulliBoot, also nach dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen bereits); alle FX-Boxen liegen damit im
// dynamischen Bereich und werden jeden Frame frisch gezeichnet.
// Pool-Wache: je Modul, ohne Platz in cpuBoxes[24576] mit 256
// Reserve bleibt nur dieses Modul aus (appendCpuBox waecht mit).
// Tick: fxRenderTickHook laeuft im Renderer direkt nach
// updateDayLighting (glowAmt dieses Bildes, vor Box-Emit); dt
// kommt ueber fxFrameHook aus updateGame (Verbrauch wie beim
// PORT-BULLI-Beispiel). Partikel-/Pfuetzen-Fokus und Innenraum
// (playerInHall) wie in der Vorgaenger-Linie.
static int fxAddBox(void *ctx, float cx, float cy, float cz,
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
    cpuBoxes[ci].hidden = (cz <= -49.0f) ? 1 : 0; // Parkstand (z=-50)
    return ci;
}
// Update mit Halbmassen (Partikel, Pfuetzen, Fahrzeuglichter-Bau).
static int fxUpdateBoxHalves(void *ctx, int idx, float cx, float cy,
                             float cz, float hx, float hy, float hz,
                             int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->hx = hx; box->hy = hy; box->hz = hz;
    box->rad = sqrtf(hx * hx + hy * hy + hz * hz);
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    box->hidden = (cz <= -49.0f) ? 1 : 0;
    box->sec = secIndexOf(cx, cy);
    return 1;
}
// Update nur mit Mitte/Farbe (Wasserglanz/Fahnen/Neon: Halbmassen
// stehen seit dem Bau fest und aendern sich nie).
static int fxUpdateBoxPos(void *ctx, int idx, float cx, float cy,
                          float cz, int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    box->hidden = (cz <= -49.0f) ? 1 : 0;
    box->sec = secIndexOf(cx, cy);
    return 1;
}
// Update der Fahrzeuglicht-Balken mit Quer-/Laengsachse aus yaw.
static int fxTlUpdateBox(void *ctx, int idx,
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
    box->rad = sqrtf(hx * hx + hy * hy + hz * hz);
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    box->hidden = (cz <= -49.0f) ? 1 : 0;
    box->sec = secIndexOf(cx, cy);
    return 1;
}
static GpState g_fxGpState;
static GpHost g_fxGpHost;
static RpState g_fxRpState;
static RpHost g_fxRpHost;
static WfState g_fxWfState;
static WfHost g_fxWfHost;
static TlState g_fxTlState;
static TlHost g_fxTlHost;
static int g_fxGpEnabled = 0;
static int g_fxRpEnabled = 0;
static int g_fxWfEnabled = 0;
static int g_fxTlEnabled = 0;
static float g_fxLastDt = 0.0f;
// Gemeinsame Boot-Wache: genug Platz im Pool (256 Reserve) und
// Start im dynamischen Bereich. Rueckgabe 1 = bauen erlaubt.
static int fxBootGuard(const char *name, int need) {
    int dynStart = (playerCpuStart >= 0)
        ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + need > MAX_CPU_BOXES - 256) {
        printf("active fx %s AUS: cpuBoxes=%d + %d > %d - 256\n",
               name, numCpuBoxes, need, MAX_CPU_BOXES);
        fflush(stdout);
        return 0;
    }
    if (numCpuBoxes < dynStart) {
        printf("active fx %s AUS: start=%d < dyn_start=%d\n",
               name, numCpuBoxes, dynStart);
        fflush(stdout);
        return 0;
    }
    return 1;
}
static void fxBootHook() {
    int before = numCpuBoxes;
    if (fxBootGuard("particles", 20)) {
        g_fxGpHost.addBox = fxAddBox;
        g_fxGpHost.updateBox = fxUpdateBoxHalves;
        g_fxGpHost.ctx = 0;
        if (gpBuild(&g_fxGpState, &g_fxGpHost) == GP_PARTICLE_COUNT) {
            g_fxGpEnabled = 1;
            printf("active fx particles ready boxes=%d cpu_boxes=%d first=%d\n",
                   g_fxGpState.builtBoxes, numCpuBoxes, before);
        } else {
            printf("active fx particles AUS: nur %d boxen gebaut\n",
                   g_fxGpState.builtBoxes);
        }
        fflush(stdout);
    }
    before = numCpuBoxes;
    if (fxBootGuard("rain puddles", 24)) {
        g_fxRpHost.addBox = fxAddBox;
        g_fxRpHost.updateBox = fxUpdateBoxHalves;
        g_fxRpHost.ctx = 0;
        if (rpBuild(&g_fxRpState, &g_fxRpHost) == RP_BOX_COUNT) {
            g_fxRpEnabled = 1;
            printf("active fx rain puddles ready boxes=%d cpu_boxes=%d first=%d\n",
                   g_fxRpState.builtBoxes, numCpuBoxes, before);
        } else {
            printf("active fx rain puddles AUS: nur %d boxen gebaut\n",
                   g_fxRpState.builtBoxes);
        }
        fflush(stdout);
    }
    before = numCpuBoxes;
    if (fxBootGuard("water flags neon", 24)) {
        g_fxWfHost.addBox = fxAddBox;
        g_fxWfHost.updateBox = fxUpdateBoxPos;
        g_fxWfHost.ctx = 0;
        if (wfBuild(&g_fxWfState, &g_fxWfHost) == WF_TOTAL_BOXES) {
            g_fxWfEnabled = 1;
            printf("active fx water flags neon ready boxes=%d cpu_boxes=%d first=%d\n",
                   g_fxWfState.builtBoxes, numCpuBoxes, before);
        } else {
            printf("active fx water flags neon AUS: nur %d boxen gebaut\n",
                   g_fxWfState.builtBoxes);
        }
        fflush(stdout);
    }
    before = numCpuBoxes;
    if (fxBootGuard("traffic lights", 32)) {
        g_fxTlHost.addBox = fxAddBox;
        g_fxTlHost.updateBox = fxTlUpdateBox;
        g_fxTlHost.ctx = 0;
        if (tlBuild(&g_fxTlState, &g_fxTlHost) == TL_BOX_COUNT) {
            g_fxTlEnabled = 1;
            printf("active fx traffic lights ready boxes=%d cpu_boxes=%d first=%d\n",
                   g_fxTlState.builtBoxes, numCpuBoxes, before);
        } else {
            printf("active fx traffic lights AUS: nur %d boxen gebaut\n",
                   g_fxTlState.builtBoxes);
        }
        fflush(stdout);
    }
}
static void fxFrameHook(float dt) {
    // Nur dt merken: die Ticks laufen im Renderer direkt nach
    // updateDayLighting, damit glowAmt den Stand dieses Bildes hat.
    g_fxLastDt = dt;
}
static void fxRenderTickHook() {
    float dt = g_fxLastDt;
    int indoors = playerInHall() ? 1 : 0;
    g_fxLastDt = 0.0f; // verbraucht wie beim PORT-BULLI-dt
    if (g_fxGpEnabled) {
        float cx = drivingBulli ? bulliX : playerX;
        float cy = drivingBulli ? bulliY : playerY;
        gpTick(&g_fxGpState, &g_fxGpHost, dt, drivingBulli ? 1 : 0,
               bulliX, bulliY, bulliYaw, bulliSpeed, cx, cy,
               glowAmt, indoors); // GTA-ACTIVE-FX-BUNDLE HOOK
    }
    if (g_fxRpEnabled) {
        rpTick(&g_fxRpState, &g_fxRpHost, dt, weatherState, indoors,
               glowAmt,
               drivingBulli ? bulliX : playerX,
               drivingBulli ? bulliY : playerY); // GTA-ACTIVE-FX-BUNDLE HOOK
    }
    if (g_fxWfEnabled) {
        wfTick(&g_fxWfState, &g_fxWfHost, dt,
               glowAmt); // GTA-ACTIVE-FX-BUNDLE HOOK
    }
    if (g_fxTlEnabled) {
        TlPose poses[TL_VEHICLE_COUNT];
        int i;
        for (i = 0; i < TL_VEHICLE_COUNT; i++) {
            poses[i].x = 0.0f; poses[i].y = 0.0f; poses[i].yaw = 0.0f;
            poses[i].halfLen = 0.0f; poses[i].active = 0;
            poses[i].kind = TL_VEH_CAR;
        }
        // Slots 0..3: echte Hauptstrassen-Autos (trafficCars).
        // Karosserie-Halbmass 1,9 m aus poseTrafficCar (cpu[0]).
        for (i = 0; i < numTrafficCars && i < 4; i++) {
            TrafficCar *tc = &trafficCars[i];
            poses[i].x = tc->x; poses[i].y = tc->y;
            poses[i].yaw = tc->dir > 0 ? 0.0f : 3.14159265f;
            poses[i].halfLen = 1.9f;
            poses[i].active = 1;
            if (i == stolenCarIdx && drivingBulli) {
                // Geklaut gefahren: Mesh folgt bulliX/Y/Yaw.
                poses[i].x = bulliX; poses[i].y = bulliY;
                poses[i].yaw = bulliYaw;
            }
        }
        // Slot 4: Heim-Bulli (Mesh sichtbar, auch geparkt; beim
        // geklauten Auto ist das Bulli-Mesh versteckt).
        if (stolenCarIdx < 0) {
            poses[4].x = bulliX; poses[4].y = bulliY;
            poses[4].yaw = bulliYaw;
            poses[4].halfLen = 1.85f; // Lichtversatz aus bulliSyncMesh
            poses[4].active = 1;
        }
        tlTick(&g_fxTlState, &g_fxTlHost, poses, TL_VEHICLE_COUNT,
               glowAmt); // GTA-ACTIVE-FX-BUNDLE HOOK
    }
}
// 2D-Senke fuer celDrawSky in emitSky (wie GTA-SKY-FX: Alpha auf
// 128 geklemmt, Himmel ohne Z-Test vor der 3D-Szene).
static void fxCelQuadSink(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b, int a) { // GTA-ACTIVE-FX-BUNDLE HOOK: Senke fuer celDrawSky (Alpha <= 128)
    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b,
                    a < 0 ? 0 : (a > 128 ? 128 : a));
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
    """Alle sieben Schritte in der Reihenfolge anwenden (Bericht inklusive)."""
    report = []
    src = patch_step(
        src, ANCHOR_INCLUDE, ANCHOR_INCLUDE + "\n" + INCLUDE_LINES,
        MARK_INCLUDE, "Includes der 5 FX-Header", report)
    src = patch_step(
        src, ANCHOR_FWD, ANCHOR_FWD + "\n" + FX_FWD,
        MARK_FWD, "Vorwaertsdeklarationen fxBootHook/fxFrameHook", report)
    src = patch_step(
        src, ANCHOR_BLOCK, ADAPTER_BLOCK + ANCHOR_BLOCK,
        MARK_BLOCK, "Adapter-Block (Host-Callbacks + Boot/Ticks + Senke)",
        report)
    src = patch_step(
        src, ANCHOR_BOOT, ANCHOR_BOOT + CALL_BOOT,
        MARK_BOOT, "Boot-Aufruf nach portBulliBoot", report)
    src = patch_step(
        src, ANCHOR_FRAME, ANCHOR_FRAME + CALL_FRAME,
        MARK_FRAME, "dt-Aufruf nach updateTrafficWalkers", report)
    src = patch_step(
        src, ANCHOR_RENDER, ANCHOR_RENDER + CALL_RENDER,
        MARK_RENDER, "Tick-Aufruf nach updateDayLighting", report)
    src = patch_step(
        src, ANCHOR_SKY, CALL_SKY,
        MARK_SKY, "Aufruf celDrawSky in emitSky", report)
    return src, report


def main(argv):
    parser = argparse.ArgumentParser(
        description="PS2 Port-Paket A (FX) fuer main_ps2.cpp (wt-144)")
    parser.add_argument("--dry-run", action="store_true",
                        help="nur berichten, nichts schreiben (Exit 0)")
    parser.add_argument("--apply", action="store_true",
                        help="explizit schreiben (Standard ohne --dry-run)")
    parser.add_argument("--write", action="store_true",
                        help="Alias fuer --apply")
    parser.add_argument("--target", default=None,
                        help="Zieldatei (Standard: ../main_ps2.cpp)")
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

    print("PS2-ACTIVE-FX-BUNDLE Patch " +
          ("WRITE" if write_mode else "DRY-RUN"))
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
    print("Marker: " + MARKER)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))


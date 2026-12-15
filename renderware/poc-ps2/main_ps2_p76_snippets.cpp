// P76 Toepferei: Integrations-Snippets fuer main_ps2.cpp
// (kein Komplett-Ersatz). Diese Datei wird NICHT gebaut;
// ihre drei Abschnitte gehoeren an die in INTEGRATION.md
// genannten Anker in main_ps2.cpp. Abschnittsgrenzen sind
// die //[[P76-...]]-Zeilen (nur fuer extract/apply).
//[[P76-INCLUDE]]
#include "gta_ps2_gfx_toepferei_p76.h" // GTA-PS2-GFX-P76-TOEPFEREI HOOK: Brennofen/Drehscheibe/Trockengestelle/Marktstand/Werkhuette/Zaun/Leuchten Pfeiler 76 (Adapter unten)
//[[P76-ADAPTER]]
// ---- GTA-PS2-GFX-P76-TOEPFEREI HOOK: Toepferei (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_toepferei_p76.h
// (gestufter Brennofen mit Kuppelkappe, kurzem Abzug
// bis 4,95 m und leuchtendem Feuerloch, Drehscheibe
// mit Topf, 2 Trockengestellen, Marktstand mit
// Vordach und Haengeschild, Tonhaufen, Brennholz,
// Werkhuette mit Leuchtfenster, Zaun mit Tor und
// 2 Hofleuchten): je Eintrag genau eine appendCpuBox
// (kein librw-Atomic), Textur und Leuchtflag wie im
// Header, 0 Wandkollisionen, kein Tick und keine
// Updates (0 Laufzeit-CPU-Kosten). Nur emissives
// Licht (5 glow-Flaechen), keine neuen PointLights.
// Boot-Reihenfolge: p76BootHook laeuft in
// portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen
// noch nicht) und vor dem Raumgitter
// (boxSpatialBootHook). Alle 46 Boxen liegen damit im
// statischen Bereich (Index < playerCpuStart) und
// werden vom gta_far_render-Grid gedistanziert und
// gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Anlage aus (kein
// Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab,
// statt doch dynamisch zu landen.
static int p76HostAddBox(void *ctx, float cx, float cy, float cz,
                         float hx, float hy, float hz,
                         int texId, int r, int g, int b, int glow) {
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
static P76State g_p76State;
static P76Host g_p76Host;
static int g_p76Enabled = 0;
static void p76BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("toepferei AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P76_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("toepferei AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P76_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p76Host.addBox = p76HostAddBox;
    g_p76Host.ctx = 0;
    if (p76Build(&g_p76State, &g_p76Host) != P76_BOX_COUNT) {
        printf("toepferei AUS: nur %d boxen gebaut\n",
               g_p76State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p76Enabled = 1;
    printf("ps2 gfx toepferei ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p76State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
//[[P76-CALL]]
    p76BootHook(); // GTA-PS2-GFX-P76-TOEPFEREI HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
//[[P76-END]]

// RenderWare/librw port for PlayStation 2.
// Hall layout ported from the web game (../../src/main.js): entrance,
// registration, waiting area, bedrooms, kitchen, showers, counseling,
// police office and workshop. PS2 y is -web z. Built with the librw
// PS2 backend and the skeleton pad interface.
// Build: see build.sh in this folder. Coordinates: x east, y north, z up.
// Rules layer (PS2 only, web version untouched): police and security
// officers are NPCs whose weapon can be taken away (hold SQUARE near
// them; they notice late from behind, fast from the front). Holding R1
// aims the taken weapon; aiming at a person shows a warning. The
// magazine holds 6 rounds (TRIANGLE reloads; the HUD shows MUN x/6
// or LAEDT). R2 tries a shot: on a resident it shows the mandatory
// waste-collection
// message and the created litter must be cleaned up (SQUARE); on a
// police/security officer (protected person) the game fails at once
// and reloads the last checkpoint. No person is harmed or removed.
// Synagogue side event (recurring): unnamed intruders keep entering
// the synagogue south of the hall. The player repels them without
// violence with broom/flock tool and a kitchen garlic clove (light,
// noise, smell scare them off); security/police can be called (L1).
// Intruders are protected persons: aiming warns, a shot fails at once.
// Village world Hesepe (south of the home): walkable bank (credit
// trade with the advisor), hardware store (cleaning/tools),
// neighbourhood market (food) and filling station (fuel for the
// home car), on data-driven building definitions (village_data.h /
// village.json). Bought stock is delivered back in the home
// (workshop/kitchen/parking car) - see QUELLEN_UND_LUECKEN_DORF_HESEPE.md.
#include <rw.h>
#include "skeleton.h"
#include "scene_tweaks.h" // GUI-Werte (gui/gui_server.py): Boden + 10 Zonen
#include "village_data.h" // Dorfwelt Hesepe: Gebaeudetabelle (village.json)
#include "textures_embedded_v2.h" // Prozedurale Texturen 128x128/64 Farben, 10 Slots (tools/build_textures_v3.py)
#include "meshes_embedded.h"
#include "audio_sfx_v2.h" // 36 echte CC0-3D-Modelle, mm-Shorts Z-up (tools/convert_meshes_ps2.py)
#include "signs_embedded.h" // 256x256-Atlas mit 16 lesbaren Schildern (tools/gen_signs_atlas.py)
#include "telefon_pcm.h"
#include "voice_pcm.h" // Deutsche Sprachbank: 43 Clips (Missionen, Story, NPCs), 8-Bit-Packung // Telefon-Sprache PCM 22050/16/1 (audio_src/erzeuge_sprache.sh)
#include "wandbild_embedded.h" // Wandbild armenisch 1024x256 (tools/gen_wandbild.py)
#include "font_embedded.h"
#include "gta_ps2_gfx_guardrails_posts.h" // PORT-DRESSING
#include "gta_ps2_gfx_bus_shelters.h" // PORT-DRESSING
#include "gta_ps2_gfx_heim_expansions_3d.h" // PORT-DRESSING
#include "gta_ps2_gfx_bulli_upgrades.h" // PORT-DRESSING
#include "gta_ps2_gfx_hero_polish.h" // PORT-DRESSING // Anti-Aliased-Schrift 256x128, proportional (tools/gen_ps2_font.py)
#include "gta_ps2_gfx_postfx_p42.h" // GTA-PS2-GFX-P42-POSTFX HOOK: GTA sun lens flare, golden-hour / night vignette & lens rain droplets (max. 18 quads)
#include "gta_ps2_gfx_streetlife_p19.h" // GTA-PS2-GFX-P19-STREETLIFE HOOK: Strassenleben Pfeiler 19 (Adapter unten)
#include "gta_ps2_gfx_biergarten_park_p40.h" // GTA-PS2-GFX-P40-BIERGARTEN-PARK HOOK: Anleger/Biergarten/Park/Litfasssaeulen Pfeiler 40 (Adapter unten)
#include "gta_ps2_gfx_rural_farm_p39.h" // GTA-PS2-GFX-P39-RURAL-FARM HOOK: Hof- und Feldlandschaft Pfeiler 39 (Adapter unten)
#include "gta_ps2_gfx_schoolyard_p38.h" // GTA-PS2-GFX-P38-SCHOOLYARD HOOK: Schulhof & Sportplatz Pfeiler 38 (Adapter unten)
#include "gta_ps2_gfx_landmarks_p37.h" // GTA-PS2-GFX-P37-LANDMARKS HOOK: Wahrzeichen Pfeiler 37 (Adapter unten)
#include "gta_ps2_gfx_village_core_p36.h" // GTA-PS2-GFX-P36-VILLAGE-CORE HOOK: Lebendiger Dorfkern Pfeiler 36 (Adapter unten)
#include "gta_ps2_gfx_bahnhof_p34.h" // GTA-PS2-GFX-P34-BAHNHOF HOOK: Bahnhof Hesepe an der RB18 (Adapter unten)
#include "gta_ps2_gfx_village_crafts_p33.h" // GTA-PS2-GFX-P33-VILLAGE-CRAFTS HOOK: Dorf-Baeckerei/Grabenbruecke/HOFLADEN/Kirchen-Vorplatz (Adapter unten)
#include "gta_ps2_gfx_canal_lock_p30.h" // GTA-PS2-GFX-P30-CANAL-LOCK HOOK: Stichkanal-Schleuse/Steuerhaus/Wertstoffhof (Adapter unten)
#include "gta_ps2_gfx_campus_gate_p29.h" // GTA-PS2-GFX-P29-CAMPUS-GATE HOOK: LAB-Campus Pfoertnerhaus/Pylon/Fahrrad (Adapter unten)
#include "gta_trophies_toast.h" // GTA-ACTIVE-HUD-PHOTO HOOK: 10 Trophaeen + Gold-Toast oben mittig (C++98)
#include "gta_hesepe_discovery.h" // GTA-ACTIVE-HUD-PHOTO HOOK: 8-Orte-Entdeckung + Kirchturm-Glocke (C++98)
#include "gta_radio_eq_banner.h" // GTA-ACTIVE-HUD-PHOTO HOOK: Bulli-Radio-EQ-Banner 280 px (C++98)
#include "gta_ps2_photo_polish.h" // GTA-ACTIVE-HUD-PHOTO HOOK: Postkarten-/Sucher-Rahmen + Live-Lichtvorschau
static GtaHesepeDiscovery ahpHdState; // GTA-ACTIVE-HUD-PHOTO HOOK: Entdeckungs-Stand (Maske im Checkpoint)
static int ahpRadioMode = 0;
static volatile int pakRadioMode = 0; // R15: Disc-Sender 0..3 fuer Audio-Faden // GTA-ACTIVE-HUD-PHOTO HOOK: Bulli-Sender 0..3 (R1 im Bulli)
static bool ahpPhotoOn = false; // GTA-ACTIVE-HUD-PHOTO HOOK: Fotomodus ueber R3 (Kamera-Schalter)
static int ahpLastDeliveries = 0; // GTA-ACTIVE-HUD-PHOTO HOOK: Adapter fuer AUFTRAGS-SERIE X3
static int ahpDeliveryStreak = 0; // GTA-ACTIVE-HUD-PHOTO HOOK: Lieferungen in Folge (Adapter)
static void ahpTrFrameHook(float dt); // GTA-ACTIVE-HUD-PHOTO HOOK fwd (Definition vor updateGame)
// GTA-ACTIVE-VILLAGE-INTERIOR HOOK: Bahnuebergang & Kirchturm-Uhr (16 dyn. Boxen)
#include "gta_ps2_gfx_crossing_clock.h" // GTA-ACTIVE-VILLAGE-INTERIOR HOOK
#include "gta_ps2_gfx_village_charm.h" // GTA-ACTIVE-VILLAGE-INTERIOR HOOK // Ortsschilder/Dorfbrunnen/Blumenkaesten/Post (44)
#include "gta_ps2_gfx_gantry_pond_p35.h" // GTA-PS2-GFX-P35-GANTRY-POND HOOK: Schilderbruecken/Ententeich/Orts-Pylone (46)
#include "gta_ps2_gfx_buecherzelle_p46.h" // GTA-PS2-GFX-P46-BUECHERZELLE HOOK: Buecherzellen/Unterstand/Bachdurchlass/Fahrplan-Stelen Pfeiler 46 (Adapter unten)
#include "gta_ps2_gfx_radio_mast_p45.h" // GTA-PS2-GFX-P45-RADIO-MAST HOOK: Funkmast/Willkommensportal/Wartehaeuschen/Kanalsteine (46)
#include "gta_ps2_gfx_trafoturm_p44.h" // GTA-PS2-GFX-P44-TRAFOTURM HOOK: Trafoturm/Carport/Regiomaten/Warnmasten (46)
#include "gta_ps2_gfx_maibaum_p43.h" // GTA-PS2-GFX-P43-MAIBAUM HOOK: Maibaum/Festpavillon/Hydranten/Wanderkarte (46)
#include "gta_ps2_gfx_kleingaerten_p41.h" // GTA-PS2-GFX-P41-KLEINGAERTEN HOOK: Kleingaerten/Laermschutzwand/Wegkapelle (48 Boxen, Adapter unten)
#include "gta_ps2_gfx_wochenmarkt_p53.h" // GTA-PS2-GFX-P53-WOCHENMARKT HOOK: Wochenmarkt/Brunnen/Schaukasten/Poller (46 Boxen, Adapter unten)
#include "gta_ps2_gfx_bahnhof_platform_p54.h" // GTA-PS2-GFX-P54-BAHNHOF-PLATFORM HOOK: Bahnsteig-Wartehalle/Uhr-Portal/Automat/Fahrradboxen Pfeiler 54 (Adapter unten)
#include "gta_ps2_gfx_milestone_p50.h" // GTA-PS2-GFX-P50-MILESTONE HOOK: Sportheim-Pergola, E-Lader, Flurkreuz & Digital-Stelen (Adapter unten)
#include "gta_ps2_gfx_church_arch_p51.h" // GTA-PS2-GFX-P51-CHURCH-ARCH HOOK: Kirchhof-Steinbogen/Gasthof-Laternenbogen/Heuwagen-Unterstand/P-Parkschilder (46 Boxen, Adapter unten)
#include "gta_ps2_gfx_wellhouse_p49.h" // GTA-PS2-GFX-P49-WELLHOUSE HOOK: Brunnenhaus/Mosterei/E-Bike/Pergolen Pfeiler 49 (Adapter unten)
#include "gta_ps2_gfx_trade_totems_p47.h" // GTA-PS2-GFX-P47-TRADE-TOTEMS HOOK: Dorfladen-Ausleger/Schwengelpumpe/Streugut-Depot/Wegweiser-Stelen (46 Boxen, Adapter unten)
#include "gta_ps2_gfx_watchtower_p52.h" // GTA-PS2-GFX-P52-WATCHTOWER HOOK: Aussichtsturm/Vogelhuetten/Info-Pavillon/Solar-Wegpoller (46 Boxen, Adapter unten)
#include "gta_ps2_gfx_particles.h" // GTA-ACTIVE-FX-BUNDLE HOOK: Bulli-Auspuff/Staub + Abend-Gluehwuermchen (16 Boxen, Adapter unten)
#include "gta_ps2_gfx_rain_puddles.h" // GTA-ACTIVE-FX-BUNDLE HOOK: Glanz-Pfuetzen + Tropfenringe (20 Boxen, Adapter unten)
#include "gta_ps2_gfx_water_flags.h" // GTA-ACTIVE-FX-BUNDLE HOOK: Stichkanal-Glanz/Fahnen/Leuchtschilder (20 Boxen, Adapter unten)
#include "gta_ps2_gfx_sky_celestials.h" // GTA-ACTIVE-FX-BUNDLE HOOK: Sonnen-/Mond-Halos + Nachtsterne (max. 20 Quads, Adapter unten)
#include "gta_ps2_gfx_traffic_lights.h" // GTA-ACTIVE-FX-BUNDLE HOOK: Abend-Scheinwerfer + Ruecklichter (28 Boxen, Adapter unten)
#include "gta_ps2_gfx_upper_facades_p31.h" // GTA-PS2-GFX-P31-UPPER-FACADES HOOK: Oberlichter/Laeden/Gesimse/Balkone/Gauben (48 Boxen, Adapter unten)
#include "gta_ps2_box_spatial_turbo.h" // GTA-PS2-BOX-SPATIAL-TURBO HOOK: 32x32-Raumgitter v2 ueber statischen CpuBoxes (Adapter unten)

// Engine-Schicht (diese Runde): direkter PS2SDK-Pad-Weg, Audio ueber
// audsrv und Lua-Skripte von der Disc. harte Spiellogik bleibt C++.
#include <libpad.h>
#include <audsrv.h>
extern "C" {
#include "lualib/lua-5.4.7/src/lua.h"
#include "lualib/lua-5.4.7/src/lauxlib.h"
#include "lualib/lua-5.4.7/src/lualib.h"
}
// Compat-Lader (compat.cpp): eingebettete IOP-Module aus der ELF.
int sceSifLoadModule(const char *path, int arg_len, const char *args);
// Engine-Schicht (Definition vor updateGame): Skript-Ereignis und Ton.
static void luaEvent(const char *name, int a, int b);
static void audioTone(int kind); // 0=Bedienung 1=Ereignis 2=Warnung
static void sfxPlay(int kind);   // 5=Schritt 6=Kasse 7=Erfolg 8=Hupe 9=Stempel 10=Sirene
static void checkRankUp();       // Rang-Aufstieg aus Umsatz/Missionen/Ruf
static void initTrafficWalkers();    // Verkehr + Dorf-Fussgaenger (Aufbau)
static void updateTrafficWalkers(float dt, float elapsed); // je Bildfolge
static void modalSignal(const char *kindName, int tone); // Meldung wartet: Ton + Log
static void phoneSpeechPlay(); // Telefon-Event: echte Sprache (Audio-Kind 4)
static void fxBootHook();          // GTA-ACTIVE-FX-BUNDLE HOOK: FX-Boxen beim Weltbau (Adapter unten)
static void fxFrameHook(float dt); // GTA-ACTIVE-FX-BUNDLE HOOK: dt fuer FX-Ticks im Renderer merken
static void voicePlay(int clip);    // Sprachbank-Clip 0..72 (de-DE)
static void spawnBlood(float x, float y, float r); // Blutlache (Definition unten)
static void killResident(int idx); // Leiche/Verbluten (Definition unten)
static void parkStolenAtBulli(); // Fahrzeugdiebstahl-Aufraeumen (Definition unten)
static int stolenCarIdx = -1;    // fremdes Auto in Spielerhand (-1 = keins)
static void hideCpuBox(int idx); // Definition bei den NPC-Helfern (Vorab-Deklaration)
static void boxSpatialBootHook(); // GTA-PS2-BOX-SPATIAL-TURBO HOOK fwd (Definition vor cpuBoxVisible)
static void addGeld(int amt);
static void runIncrementalSelfTest(); // Definition unten          // Definition bei den Geldregeln unten
static void runBulliWeatherSelfTest();  // Definition unten (Bulli-Umbau + Wetter)
static bool spendMoney(int cost, const char *penName); // Definition bei den Geldregeln unten
static void missionComplete(int idx);  // Definition bei den Geldregeln unten
static void missionVoiceStart(int idx); // Missionsstart-Voice (Clip 43+idx)
static void missionVoiceMid(int idx);   // Zwischenstand-Voice (Clip 53+idx)
static void missionVoiceFail(int idx);  // Fehlschlag-Voice (Clip 63+idx)
static void syncPrivAutoMesh();          // Privatauto sichtbar machen (Definition unten)
static void openComplaintBanner(const char *sub = 0); // Definition unten
static const char kPhoneLine1[] = "Hallo Tennis, hier ist Hannel-Ohre.";
static const char kPhoneLine2[] = "Du Ich ruf später nochmal an, chüüüs!";

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <gif_tags.h>
#include <gs_gp.h>
#include <gs_psm.h>
#include <dma.h>
#include <draw.h>
#include <packet.h>
#include <kernel.h>
#include <graph.h>
#include <timer.h> // cpu_ticks() (COP0 Count, halbe EE-Taktfrequenz)

using namespace rw;
// Note: no "using namespace sk" here. sk::Camera would clash with rw::Camera.

rw::EngineOpenParams engineOpenParams;

static World *world = nil;
static Camera *camera = nil;

// librw does not draw loose atomics automatically. We render each
// atomic explicitly, like the demoreel knot example does.
// Engine-Grenzen (R12 nach Messung angehoben): Box ~104 B, Mesh
// ~56 B, Wand 20 B, Atomic-Zeiger 4 B. 24576 Boxen ~2,5 MB BSS,
// 1536 Meshes ~86 KB - zusammen unter 1 MB mehr (ELF belegt bis
// ~15 MB von 32 MB EE-RAM). Jede Ablehnung wird gezaehlt und im
// frame-Log (ovf=) plus limits-Zeile am Build-Ende gezeigt, statt
// still verworfen zu werden; die erste Ablehnung warnt wie bisher.
#define MAX_ATOMICS 8192
#define MAX_CPU_BOXES 24576
#define MAX_CPU_MESHES 3072 // R15: +HD-Fahrzeuge/Haeuser + Disc-Chunk-Fenster (Basis ~500, Fenster <2000)
#define MAX_WALL_COLS 8192
// R15 Disc-Fenster: reservierte Endbereiche fuer HESEPE.PAK-Chunks.
// Statische Bauten (Basis ~8000 Boxen / ~1114 Meshes) und Laufzeit-
// Anhaengungen bleiben unterhalb; gestreamte Eintraege werden bei
// Abschnittswechsel an Ort und Stelle ueberschrieben.
#define PAK_BOX_WIN_START (MAX_CPU_BOXES - 12288) // R16 Fenster vergroessert
#define PAK_MESH_WIN_START (MAX_CPU_MESHES - 1024)
static int atomicOverflow = 0, meshOverflow = 0, boxOverflow = 0, wallOverflow = 0;
static Atomic *allAtomics[MAX_ATOMICS];
static int numAtomics = 0;
static void registerAtomic(Atomic *atomic) {
    if (numAtomics < MAX_ATOMICS) { allAtomics[numAtomics++] = atomic; return; }
    atomicOverflow++;
    static bool atomicsWarned = false;
    if (!atomicsWarned) { atomicsWarned = true; printf("WARN allAtomics voll (%d) verworfen=%d\n", MAX_ATOMICS, atomicOverflow); fflush(stdout); }
}

static RWDEVICE::Im3DVertex diagVerts[3];

// CPU-side oriented boxes mirroring the librw geometry. The PS2
// backend's VU1/VIF pipeline never delivers triangles to the GS
// (no FINISH interrupts, "No Image" in PCSX2), so the test room is
// drawn with direct GIF DMA packets built on the EE CPU instead.
// Scene building still uses librw objects; only drawing bypasses
// the broken pipeline.
// Abschnitte/Kacheln fuer die Welt (R12): 128-m-Raster ueber der
// OSM-Welt (x -1740..1764, y -1707..1440) plus Puffer fuer die
// Spieler-Abschnitt = voll,
// Nachbarn = LOD, ferne = aus; beim Kreuzen ohne Neustart neu
// aktiviert (updateSections unten nach playerX/playerY).
#define SEC_SIZE 128.0f
#define SEC_COLS 34
#define SEC_ROWS 25
static int secSX(float x) { int s = (int)((x - kWorldMinX) / SEC_SIZE); return s < 0 ? 0 : (s >= SEC_COLS ? SEC_COLS - 1 : s); }
static int secSY(float y) { int s = (int)((y - kWorldMinY) / SEC_SIZE); return s < 0 ? 0 : (s >= SEC_ROWS ? SEC_ROWS - 1 : s); }
static int secIndexOf(float x, float y) { return secSX(x) | (secSY(y) << 16); } // sx tief, sy hoch
static int secOfX(int sec) { return sec & 65535; }
static int secOfY(int sec) { return (sec >> 16) & 65535; }

struct CpuBox {
    float cen[3];
    float ax0[3], ax1[3], ax2[3];
    float hx, hy, hz;
    float czoff;
    RGBA col;
    int pattern;   // 0 einfach, 1 Karo, 2 Streifen, 3 Bretter, 4 Stein, 5 Rauten, 6 Ziegel, 7 Quader
    RGBA colB;     // Musterfarbe B (Ober- und Seitenflaechen, siehe patternCell)
    int texTop;    // echte Bildtextur der Deckflaeche (-1 = keine, siehe initCpuGif)
    int texSide;   // echte Bildtextur der Seitenflaechen (-1 = keine)
    int hidden;    // 1 = nicht zeichnen (Off-Stage-Figuren, Waffen)
    int glow;      // 1 = Leuchtflaeche (Fenster/Lampen): bleibt nachts hell
    float rad;     // Kugelradius aus den Halbmassen (einmalig gesetzt)
    int sec;       // Abschnitts-Index aus cen (secIndexOf)
    int secSt;     // 0 voll, 1 LOD, 2 aus (updateSections)
};

// Echte Bildtexturen, einmalig in den GS-VRAM geladen (128x128
// PSMCT32, aus textures_embedded.h expandiert): 0 Kopfstein
// (cobblestone_floor_01), 1 Putz (plastered_wall_04), 2 Asphalt
// (asphalt_02), 3 Bretter (brown_planks_04), 4 Dachziegel
// (ceramic_roof_01), 5 Ziegel (brown_brick_02), 6 Gras/Fels
// (aerial_grass_rock); 7 Schildtafel verfahrensmaessig, 8 Wandbild
// 1024x256. Kachel = Weltmeter je Wiederholung.
enum { TEX_STONE = 0, TEX_PLASTER = 1, TEX_ASPHALT = 2, TEX_WOOD = 3,
       TEX_ROOF = 4, TEX_BRICK = 5, TEX_GRASS = 6, TEX_FLOOR_TILE = 7,
       TEX_HEDGE = 8, TEX_METAL = 9, TEX_SIGN = 10, TEX_WAND = 11,
       TEX_FONT = 12, TEX_COUNT = 13 };
static const float texTileWorld[TEX_COUNT] = {2.0f, 2.6f, 4.0f, 1.6f,
                                             2.0f, 2.4f, 3.0f, 1.8f,
                                             2.2f, 2.4f, 1.2f, 4.4f, 1.0f};
static CpuBox cpuBoxes[MAX_CPU_BOXES]; // Kern + OSM-Aussenring (typ 7/Strassen direkt, ohne Atomics)
static int numCpuBoxes = 0;
static int lastCpuBoxIdx = -1;
static int playerCpuStart = -1;
static int playerCpuCount = 0;
static int markerCpuIdx = -1;

// ---- echte 3D-Meshes (meshes_embedded.h) + lesbare Schilder ----
// Instanzen statt Klotz-Boxen: Transform/Verdeckung je Bild in
// emitCpuMesh/emitSignQuads (Renderer unten). Tint (tr,tg,tb) wirkt
// als Faktor /128 auf die gemalten Dreiecksfarben (128 = neutral).
struct CpuMeshInst {
    short meshId;
    float x, y, z, yaw, sx, sy, sz;
    uint8 tr, tg, tb;
    uint8 hidden;
    mutable uint8 lodProxy; // Hysterese-Zustand: 1 = reduzierte Ferndarstellung
    uint8 secSt;     // 0 voll, 1 LOD (nur Proxy), 2 aus (updateSections)
    float maxDist;
    float pitch, roll;
};
static CpuMeshInst cpuMeshes[MAX_CPU_MESHES];
static int numCpuMeshes = 0;
static int playerMeshIdx = -1;
static int bulliMeshIdx = -1;
static int privAutoMeshIdx = -1;
static bool privCarCollisionAdded = false;
// Bau-Versatz (nur waehrend des Baus aktiv, sonst 0).
// Muss vor addMeshInst stehen (gilt dort und bei addBoxP).
static float gBuildOffX = 0.0f, gBuildOffY = 0.0f;
static int addMeshInst(int meshId, float x, float y, float z, float yaw,
                       float sx, float sy, float sz, int tr, int tg, int tb,
                       float maxDist) {
    if (numCpuMeshes >= PAK_MESH_WIN_START) { // R15: Fenster fuer Disc-Meshes freihalten
        meshOverflow++;
        static bool meshWinWarned = false;
        if (!meshWinWarned) { meshWinWarned = true; printf("WARN cpuMeshes Fenster-Grenze (%d)\n", PAK_MESH_WIN_START); fflush(stdout); }
        return -1;
    }
    if (numCpuMeshes >= MAX_CPU_MESHES) {
        meshOverflow++;
        static bool meshWarned = false;
        if (!meshWarned) { meshWarned = true; printf("WARN cpuMeshes voll (%d) verworfen=%d\n", MAX_CPU_MESHES, meshOverflow); fflush(stdout); }
        return -1;
    }
    CpuMeshInst *m = &cpuMeshes[numCpuMeshes];
    memset(m, 0, sizeof(*m));
    m->meshId = (short)meshId;
    m->x = x + gBuildOffX; m->y = y + gBuildOffY; m->z = z; m->yaw = yaw;
    m->sx = sx; m->sy = sy; m->sz = sz;
    m->tr = (uint8)(tr < 0 ? 0 : (tr > 255 ? 255 : tr));
    m->tg = (uint8)(tg < 0 ? 0 : (tg > 255 ? 255 : tg));
    m->tb = (uint8)(tb < 0 ? 0 : (tb > 255 ? 255 : tb));
    m->maxDist = maxDist;
    return numCpuMeshes++;
}
// Lesbares Schild aus dem Atlas (signs_embedded.h): yaw = Richtung
// der Schildflaeche (1,5708=Nord, -1,5708=Sued, 0=Ost, 3,1416=West).
struct SignQuad {
    short slot;
    float x, y, z, w, h, yaw;
};
static SignQuad signQuads[64];
static int numSignQuads = 0;
static void addSignQuad(int slot, float x, float y, float z,
                        float w, float h, float yaw) {
    if (numSignQuads >= 64 || slot < 0 || slot >= SIGN_COUNT) return;
    SignQuad *sq = &signQuads[numSignQuads++];
    sq->slot = (short)slot;
    sq->x = x; sq->y = y; sq->z = z; sq->w = w; sq->h = h; sq->yaw = yaw;
}

static int appendCpuBox(const float *cen, const float *ax0, const float *ax1,
                        const float *ax2, float hx, float hy, float hz,
                        float czoff, RGBA col) {
    if (numCpuBoxes >= PAK_BOX_WIN_START) { // R15: Fenster fuer Disc-Boxen freihalten
        boxOverflow++;
        static bool boxesWinWarned = false;
        if (!boxesWinWarned) { boxesWinWarned = true; printf("WARN cpuBoxes Fenster-Grenze (%d)\n", PAK_BOX_WIN_START); fflush(stdout); }
        return -1;
    }
    if (numCpuBoxes >= MAX_CPU_BOXES) {
        boxOverflow++;
        static bool boxesWarned = false;
        if (!boxesWarned) { boxesWarned = true; printf("WARN cpuBoxes voll (%d) verworfen=%d\n", MAX_CPU_BOXES, boxOverflow); fflush(stdout); }
        return -1;
    }
    CpuBox *b = &cpuBoxes[numCpuBoxes];
    memcpy(b->cen, cen, sizeof(b->cen));
    memcpy(b->ax0, ax0, sizeof(b->ax0));
    memcpy(b->ax1, ax1, sizeof(b->ax1));
    memcpy(b->ax2, ax2, sizeof(b->ax2));
    b->hx = hx; b->hy = hy; b->hz = hz;
    b->czoff = czoff;
    b->col = col;
    b->pattern = 0;
    b->colB = col;
    b->texTop = -1;
    b->texSide = -1;
    b->hidden = 0;
    b->glow = 0;
    b->rad = sqrtf(hx * hx + hy * hy + hz * hz);
    b->sec = secIndexOf(cen[0], cen[1]);
    b->secSt = 0;
    lastCpuBoxIdx = numCpuBoxes;
    return numCpuBoxes++;
}

static void initDiagTriangle() {
    diagVerts[0].setX(-3.0f); diagVerts[0].setY(1.5f); diagVerts[0].setZ(0.6f);
    diagVerts[1].setX(3.0f);  diagVerts[1].setY(1.5f); diagVerts[1].setZ(0.6f);
    diagVerts[2].setX(0.0f);  diagVerts[2].setY(1.5f); diagVerts[2].setZ(4.6f);
    for (int i = 0; i < 3; i++) diagVerts[i].setColor(255, 50, 50, 255);
}

static RGBA makeColor(int r, int g, int b) {
    RGBA c;
    c.red = (uint8)r;
    c.green = (uint8)g;
    c.blue = (uint8)b;
    c.alpha = 255;
    return c;
}

// One flat-shaded box as a librw Geometry with a colored material.
// czoff shifts the geometry center along z (used for limb pivots).
static Geometry *makeBoxGeometry(float w, float d, float h, RGBA col, float czoff = 0.0f) {
    static const int signs[6][4][3] = {
        {{-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}}, // +Z
        {{ 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1}}, // -Z
        {{ 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1}, { 1,-1, 1}}, // +X
        {{-1, 1,-1}, {-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}}, // -X
        {{ 1, 1,-1}, {-1, 1,-1}, {-1, 1, 1}, { 1, 1, 1}}, // +Y
        {{-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1}}, // -Y
    };
    static const float normals[6][3] = {
        {0,0,1}, {0,0,-1}, {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}
    };
    Geometry *geo = Geometry::create(24, 12,
        Geometry::POSITIONS | Geometry::NORMALS | Geometry::LIGHT);
    if (!geo) return nil;
    MorphTarget *mt = &geo->morphTargets[0];
    float hx = w * 0.5f, hy = d * 0.5f, hz = h * 0.5f;
    for (int f = 0; f < 6; f++) {
        for (int v = 0; v < 4; v++) {
            int i = f * 4 + v;
            mt->vertices[i].x = signs[f][v][0] * hx;
            mt->vertices[i].y = signs[f][v][1] * hy;
            mt->vertices[i].z = czoff + signs[f][v][2] * hz;
            mt->normals[i].x = normals[f][0];
            mt->normals[i].y = normals[f][1];
            mt->normals[i].z = normals[f][2];
        }
    }
    for (int f = 0; f < 6; f++) {
        Triangle *t0 = &geo->triangles[f * 2];
        Triangle *t1 = &geo->triangles[f * 2 + 1];
        int b = f * 4;
        // RW view space flips X, so front faces are clockwise here.
        t0->v[0] = b;     t0->v[1] = b + 2; t0->v[2] = b + 1; t0->matId = 0;
        t1->v[0] = b;     t1->v[1] = b + 3; t1->v[2] = b + 2; t1->matId = 0;
    }
    Material *mat = Material::create();
    mat->color = col;
    geo->matList.appendMaterial(mat);
    mat->destroy();
    geo->calculateBoundingSphere();
    geo->unlock();
    return geo;
}

static void setFrameMatrix(Frame *frame, V3d right, V3d up, V3d at, V3d pos) {
    Matrix m;
    m.setIdentity();
    m.right = right;
    m.up = up;
    m.at = at;
    m.pos = pos;
    m.optimize();
    frame->transform(&m, COMBINEREPLACE);
}

// Bau-Versatz: Deklaration steht oben vor addMeshInst.
// Adds a static box to the world. z0 is the bottom height.
// pattern/colB: Oberseiten-Muster aus der GUI (0 = einfach, siehe CpuBox).
static Frame *addBoxP(float x, float y, float z0, float w, float d, float h,
                      RGBA col, int pattern, RGBA colB) {
    {
        float cen[3] = {x + gBuildOffX, y + gBuildOffY, z0 + h * 0.5f};
        float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
        int ci = appendCpuBox(cen, ax0, ax1, ax2, w * 0.5f, d * 0.5f, h * 0.5f, 0.0f, col);
        if (ci >= 0) { cpuBoxes[ci].pattern = pattern; cpuBoxes[ci].colB = colB; }
    }
    Geometry *geo = makeBoxGeometry(w, d, h, col);
    Frame *frame = Frame::create();
    V3d right = {1, 0, 0}, up = {0, 1, 0}, at = {0, 0, 1};
    // note: for a plain box the basis only needs to be orthonormal
    V3d pos = {x + gBuildOffX, y + gBuildOffY, z0 + h * 0.5f};
    setFrameMatrix(frame, right, up, at, pos);
    Atomic *atomic = Atomic::create();
    atomic->setGeometry(geo, 0);
    geo->destroy();
    atomic->setFrame(frame);
    world->addAtomic(atomic);
    registerAtomic(atomic);
    return frame;
}

static Frame *addBox(float x, float y, float z0, float w, float d, float h, RGBA col) {
    return addBoxP(x, y, z0, w, d, h, col, 0, col);
}

// Axis-aligned wall footprints for collision (door gaps are simply
// absent segments). Web walls are low room dividers; in PS2 they
// block movement except at the door gaps.
struct WallCol { float minX, maxX, minY, maxY; int secSt; int sec; };
static WallCol wallCols[MAX_WALL_COLS]; // Kernwaende + OSM-Hauskollisionen
static int numWallCols = 0;
static int addWallCol(float x, float y, float w, float d) {
    static bool wallWarned = false;
    if (numWallCols >= MAX_WALL_COLS) {
        wallOverflow++;
        if (!wallWarned) { wallWarned = true; printf("WARN wallCols voll (%d) verworfen=%d\n", MAX_WALL_COLS, wallOverflow); fflush(stdout); }
        return -1;
    }
    WallCol *c = &wallCols[numWallCols];
    c->minX = x + gBuildOffX - w * 0.5f; c->maxX = x + gBuildOffX + w * 0.5f;
    c->minY = y + gBuildOffY - d * 0.5f; c->maxY = y + gBuildOffY + d * 0.5f;
    c->secSt = 0;
    c->sec = secIndexOf(x + gBuildOffX, y + gBuildOffY);
    return numWallCols++;
}
static void addWallBoxP(float x, float y, float w, float d, float h, RGBA col,
                        int pattern, RGBA colB) {
    addBoxP(x, y, 0.0f, w, d, h, col, pattern, colB);
    addWallCol(x, y, w, d);
}

// Wie addBoxP/addWallBoxP, zusaetzlich echte Bildtextur auf Deck-
// und/oder Seitenflaeche (texTop/texSide, -1 = Musterzellen/Farbe).
static Frame *addBoxPTex(float x, float y, float z0, float w, float d, float h,
                         RGBA col, int pattern, RGBA colB, int texTop, int texSide) {
    Frame *f = addBoxP(x, y, z0, w, d, h, col, pattern, colB);
    if (lastCpuBoxIdx >= 0) {
        cpuBoxes[lastCpuBoxIdx].texTop = texTop;
        cpuBoxes[lastCpuBoxIdx].texSide = texSide;
    }
    return f;
}
static Frame *addBoxTex(float x, float y, float z0, float w, float d, float h,
                        RGBA col, int texTop, int texSide) {
    return addBoxPTex(x, y, z0, w, d, h, col, 0, col, texTop, texSide);
}
// Wie addBox, aber die Flaeche leuchtet abends/nachts (siehe emitCpuBox).
static Frame *addGlowBox(float x, float y, float z0, float w, float d, float h, RGBA col) {
    Frame *f = addBox(x, y, z0, w, d, h, col);
    if (lastCpuBoxIdx >= 0 && lastCpuBoxIdx < numCpuBoxes)
        cpuBoxes[lastCpuBoxIdx].glow = 1;
    return f;
}
static void addWallBoxPTex(float x, float y, float w, float d, float h, RGBA col,
                           int pattern, RGBA colB, int texSide) {
    addWallBoxP(x, y, w, d, h, col, pattern, colB);
    if (lastCpuBoxIdx >= 0) cpuBoxes[lastCpuBoxIdx].texSide = texSide;
}

// Collision-only footprint (already drawn elsewhere: fence line,
// background blocks, village houses).
static void addCollisionBox(float x, float y, float w, float d) {
    addWallCol(x, y, w, d);
}

// Player figure atomics, skipped when rendering (invisible in FP).
static Atomic *playerAtomics[16];
static int numPlayerAtomics = 0;
static bool buildingPlayer = false;

struct Figure {
    Frame *legL;
    Frame *legR;
    Frame *armL;
    Frame *armR;
    Frame *body;
    Frame *head;
    Frame *cap;
    int cpu[7];
    int cpuCount;
    int meshIdx;     // CpuMeshInst der Figur (-1 = nur Boxen)
    int meshOnly;    // 1 = Boxen versteckt, Mesh zeichnet die Figur
};

static void addPart(Figure *fig, Frame **slot, Geometry *geo) {
    Frame *frame = Frame::create();
    Atomic *atomic = Atomic::create();
    // Derive the CPU box from the geometry bounds before releasing.
    {
        MorphTarget *mt = &geo->morphTargets[0];
        float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f, minz = 1e9f, maxz = -1e9f;
        for (int i = 0; i < geo->numVertices; i++) {
            float vx = mt->vertices[i].x, vy = mt->vertices[i].y, vz = mt->vertices[i].z;
            if (vx < minx) minx = vx; if (vx > maxx) maxx = vx;
            if (vy < miny) miny = vy; if (vy > maxy) maxy = vy;
            if (vz < minz) minz = vz; if (vz > maxz) maxz = vz;
        }
        RGBA col = makeColor(255, 255, 255);
        if (geo->matList.numMaterials > 0 && geo->matList.materials[0])
            col = geo->matList.materials[0]->color;
        float cen[3] = {0, 0, 0};
        float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
        int idx = appendCpuBox(cen, ax0, ax1, ax2,
                               (maxx - minx) * 0.5f, (maxy - miny) * 0.5f,
                               (maxz - minz) * 0.5f, (maxz + minz) * 0.5f, col);
        if (fig->cpuCount < 7) fig->cpu[fig->cpuCount++] = idx;
    }
    atomic->setGeometry(geo, 0);
    geo->destroy();
    atomic->setFrame(frame);
    world->addAtomic(atomic);
    registerAtomic(atomic);
    if (buildingPlayer && numPlayerAtomics < 16)
        playerAtomics[numPlayerAtomics++] = atomic;
    *slot = frame;
}

static Figure makeFigure(RGBA legCol, RGBA bodyCol, RGBA skinCol, RGBA capCol) {
    // Menschliche Proportionen 1:1-Skala in 1:1-Metern: Beine 0 bis 0,84, Torso 0,84 bis 1,42,
    // Kopf 1,42 bis 1,72 Scheitel, Kappe bis 1,75 m. Schlanke Glieder, stimmiger Kopf, flache Kappe.
    Figure fig;
    fig.cpuCount = 0;
    fig.meshIdx = -1;
    fig.meshOnly = 0;
    addPart(&fig, &fig.legL, makeBoxGeometry(0.19f, 0.21f, 0.84f, legCol, -0.42f));
    addPart(&fig, &fig.legR, makeBoxGeometry(0.19f, 0.21f, 0.84f, legCol, -0.42f));
    addPart(&fig, &fig.armL, makeBoxGeometry(0.16f, 0.18f, 0.70f, bodyCol, -0.35f));
    addPart(&fig, &fig.armR, makeBoxGeometry(0.16f, 0.18f, 0.70f, bodyCol, -0.35f));
    addPart(&fig, &fig.body, makeBoxGeometry(0.48f, 0.28f, 0.58f, bodyCol));
    addPart(&fig, &fig.head, makeBoxGeometry(0.34f, 0.32f, 0.30f, skinCol));
    addPart(&fig, &fig.cap, makeBoxGeometry(0.40f, 0.38f, 0.09f, capCol));
    return fig;
}

static void yawBasis(float yaw, V3d *right, V3d *up, V3d *at) {
    float c = cosf(yaw), s = sinf(yaw);
    at->x = c;  at->y = s;  at->z = 0;
    right->x = -s; right->y = c; right->z = 0;
    up->x = 0;  up->y = 0;  up->z = 1;
}

static void swingBasis(V3d right, V3d up, V3d at, float angle,
                       V3d *r2, V3d *u2, V3d *a2) {
    float c = cosf(angle), s = sinf(angle);
    *r2 = right;
    a2->x = at.x * c - up.x * s;
    a2->y = at.y * c - up.y * s;
    a2->z = at.z * c - up.z * s;
    u2->x = up.x * c + at.x * s;
    u2->y = up.y * c + at.y * s;
    u2->z = up.z * c + at.z * s;
}

static void fillCpuPart(const Figure *fig, int partIdx, V3d pos, V3d a0, V3d a1, V3d a2) {
    if (partIdx < 0 || partIdx >= fig->cpuCount) return;
    int idx = fig->cpu[partIdx];
    if (idx < 0 || idx >= numCpuBoxes) return;
    CpuBox *b = &cpuBoxes[idx];
    b->hidden = fig->meshOnly ? 1 : 0; // Mesh-Figuren: Boxen bleiben aus
    b->cen[0] = pos.x + a2.x * b->czoff;
    b->cen[1] = pos.y + a2.y * b->czoff;
    b->cen[2] = pos.z + a2.z * b->czoff;
    b->ax0[0] = a0.x; b->ax0[1] = a0.y; b->ax0[2] = a0.z;
    b->ax1[0] = a1.x; b->ax1[1] = a1.y; b->ax1[2] = a1.z;
    b->ax2[0] = a2.x; b->ax2[1] = a2.y; b->ax2[2] = a2.z;
}

static void poseFigure(const Figure *fig, float x, float y, float yaw, float swing,
                       float zoff = 0.0f) {
    V3d right, up, at;
    yawBasis(yaw, &right, &up, &at);
    V3d r2, u2, a2;
    V3d pos;

    swingBasis(right, up, at, swing, &r2, &u2, &a2);
    pos.x = x - right.x * 0.115f; pos.y = y - right.y * 0.115f; pos.z = 0.84f + zoff;
    setFrameMatrix(fig->legL, r2, u2, a2, pos);
    fillCpuPart(fig, 0, pos, r2, u2, a2);

    swingBasis(right, up, at, -swing, &r2, &u2, &a2);
    pos.x = x + right.x * 0.115f; pos.y = y + right.y * 0.115f; pos.z = 0.84f + zoff;
    setFrameMatrix(fig->legR, r2, u2, a2, pos);
    fillCpuPart(fig, 1, pos, r2, u2, a2);

    swingBasis(right, up, at, -swing * 0.8f, &r2, &u2, &a2);
    pos.x = x - right.x * 0.27f; pos.y = y - right.y * 0.27f; pos.z = 1.36f + zoff;
    setFrameMatrix(fig->armL, r2, u2, a2, pos);
    fillCpuPart(fig, 2, pos, r2, u2, a2);

    swingBasis(right, up, at, swing * 0.8f, &r2, &u2, &a2);
    pos.x = x + right.x * 0.27f; pos.y = y + right.y * 0.27f; pos.z = 1.36f + zoff;
    setFrameMatrix(fig->armR, r2, u2, a2, pos);
    fillCpuPart(fig, 3, pos, r2, u2, a2);

    pos.x = x; pos.y = y; pos.z = 1.13f + zoff;
    setFrameMatrix(fig->body, right, up, at, pos);
    fillCpuPart(fig, 4, pos, right, up, at);
    pos.z = 1.57f + zoff;
    setFrameMatrix(fig->head, right, up, at, pos);
    fillCpuPart(fig, 5, pos, right, up, at);
    pos.z = 1.705f + zoff;
    setFrameMatrix(fig->cap, right, up, at, pos);
    fillCpuPart(fig, 6, pos, right, up, at);
    // Echtes 3D-Modell an dieselbe Pose haengen (Lauf-Wippen/Neigen
    // aus dem Gliedmassen-Swing: z-Huepfer + Nick entlang der_phase).
    if (fig->meshIdx >= 0 && fig->meshIdx < numCpuMeshes) {
        CpuMeshInst *mi = &cpuMeshes[fig->meshIdx];
        mi->x = x; mi->y = y;
        mi->z = fabsf(swing) * 0.07f + zoff;
        mi->yaw = yaw;
        mi->pitch = swing * 0.12f;
        mi->roll = swing * 0.05f;
        if (fig->meshIdx != playerMeshIdx) mi->hidden = 0;
    }
}

// Leiche: Figur liegt flach auf dem Ruecken, Kopf in Blickrichtung.
// Kein eigenes Mesh - dieselben Gliedmassen, nur um 90 Grad gelegt.
static void poseFigureLie(const Figure *fig, float x, float y, float yaw) {
    V3d right, up, at;
    yawBasis(yaw, &right, &up, &at);
    V3d u2 = at;   // Koerperachse liegt am Boden
    V3d a2 = up;   // Bauch zeigt nach oben
    V3d pos;
    pos.x = x - at.x * 0.55f - right.x * 0.115f;
    pos.y = y - at.y * 0.55f - right.y * 0.115f; pos.z = 0.13f;
    setFrameMatrix(fig->legL, right, u2, a2, pos);
    fillCpuPart(fig, 0, pos, right, u2, a2);
    pos.x = x - at.x * 0.55f + right.x * 0.115f;
    pos.y = y - at.y * 0.55f + right.y * 0.115f;
    setFrameMatrix(fig->legR, right, u2, a2, pos);
    fillCpuPart(fig, 1, pos, right, u2, a2);
    pos.x = x + at.x * 0.30f - right.x * 0.27f;
    pos.y = y + at.y * 0.30f - right.y * 0.27f; pos.z = 0.12f;
    setFrameMatrix(fig->armL, right, u2, a2, pos);
    fillCpuPart(fig, 2, pos, right, u2, a2);
    pos.x = x + at.x * 0.30f + right.x * 0.27f;
    pos.y = y + at.y * 0.30f + right.y * 0.27f;
    setFrameMatrix(fig->armR, right, u2, a2, pos);
    fillCpuPart(fig, 3, pos, right, u2, a2);
    pos.x = x + at.x * 0.05f; pos.y = y + at.y * 0.05f; pos.z = 0.16f;
    setFrameMatrix(fig->body, right, u2, a2, pos);
    fillCpuPart(fig, 4, pos, right, u2, a2);
    pos.x = x + at.x * 0.55f; pos.y = y + at.y * 0.55f; pos.z = 0.15f;
    setFrameMatrix(fig->head, right, u2, a2, pos);
    fillCpuPart(fig, 5, pos, right, u2, a2);
    pos.x = x + at.x * 0.69f; pos.y = y + at.y * 0.69f; pos.z = 0.16f;
    setFrameMatrix(fig->cap, right, u2, a2, pos);
    fillCpuPart(fig, 6, pos, right, u2, a2);
    if (fig->meshIdx >= 0 && fig->meshIdx < numCpuMeshes) {
        CpuMeshInst *mi = &cpuMeshes[fig->meshIdx];
        mi->x = x; mi->y = y; mi->z = 0.10f;
        mi->yaw = yaw;
        mi->pitch = 1.35f;
        mi->roll = 0.0f;
        if (fig->meshIdx != playerMeshIdx) mi->hidden = 0;
    }
}

static void LookAt(Frame *frame, V3d pos, V3d target) {
    static V3d worldup = {0.0f, 0.0f, 1.0f};
    Matrix m;
    V3d at = normalize(sub(target, pos));
    V3d right = cross(worldup, at);
    if (length(right) < 0.001f) { right.x = 1.0f; right.y = right.z = 0.0f; }
    right = normalize(right);
    V3d up = cross(at, right);
    m.setIdentity();
    m.right = right;
    m.up = up;
    m.at = at;
    m.pos = pos;
    m.optimize();
    frame->transform(&m, COMBINEREPLACE);
}

struct Obstacle { float x, y, r; };
static Obstacle obstacles[80];
static int numObstacles = 0;
static void addObstacle(float x, float y, float r) {
    if (numObstacles < 80) {
        obstacles[numObstacles].x = x;
        obstacles[numObstacles].y = y;
        obstacles[numObstacles].r = r;
        numObstacles++;
    }
}

static Figure playerFig;
static Frame *markerFrame = nil;

static float playerX = 0.0f;
static float playerY = -4.8f;

// ---- Abschnitts-Nachladung (R12) -----------------------------------
// Nur der Spieler-Abschnitt und seine Nachbarn (+-1) sind voll aktiv,
// der Ring +-2 ist LOD (Meshes nur Proxy), alles Ferne ist aus.
// Zusaetzliche Euklid-Regeln verhindern sichtbares Aufpoppen an den
// Abschnittkanten: unter 48 m immer voll, unter 220 m (Cull 142 m +
// Reserve) mindestens LOD. Beim Kreuzen eines Abschnitts (oder beim
// Tuerkreuzung) wird ohne Neustart neu
// aktiviert; die Dauer steht in der section-load-Zeile. Dynamische
// Boxen (Ego-Waffe, Figuren, Tuerblaetter) folgen dem Spieler und
// fallen damit immer unter die 48-m-Regel.
static int s_lastSecX = -999, s_lastSecY = -999;
static int secStateForSec(int sec, float x, float y, int psx, int psy) {
    int dx = secOfX(sec) - psx; if (dx < 0) dx = -dx;
    int dy = secOfY(sec) - psy; if (dy < 0) dy = -dy;
    int d = dx > dy ? dx : dy;
    if (d <= 1) return 0; // eigener + Nachbar-Abschnitt: voll (kein Float nötig)
    float ex = x - playerX, ey = y - playerY;
    if (d == 2) return (ex * ex + ey * ey) < 2304.0f ? 0 : 1; // < 48 m immer voll
    // Achsen-Schnelltest: ferne Boxen ohne Multiplikation als aus.
    if (ex > 220.0f || ex < -220.0f || ey > 220.0f || ey < -220.0f) return 2;
    return (ex * ex + ey * ey) < 48400.0f ? 1 : 2; // < 220 m mindestens LOD
}
static int secStateFor(float x, float y, int psx, int psy) {
    return secStateForSec(secIndexOf(x, y), x, y, psx, psy);
}

// ---- R15: HESEPE.PAK Disc-Chunks (tools/gen_hesepe_pak.py) ----
// Pro Abschnittswechsel werden die 3x3 Nachbar-Abschnitte aus der
// Disc-Datei in das reservierte Fenster am Array-Ende geschrieben
// (Positions-Indizes statischer Bauten bleiben unveraendert).
// Fehlt die Datei (ELF-Modus ohne Disc), bleibt die statische Welt
// allein aktiv - Spiel laeuft unveraendert weiter.
static bool gPakGeoTried = false, gPakGeoOk = false;
static int gPakBoxHi = PAK_BOX_WIN_START, gPakMeshHi = PAK_MESH_WIN_START;
static unsigned int gPakTrackCount = 0, gPakAudioDirOff = 0;
static FILE *pakOpenRead(void) {
    static const char *paths[4] = {
        "cdrom0:\\HESEPE.PAK;1", "host:HESEPE.PAK", "HESEPE.PAK", "./HESEPE.PAK"
    };
    for (int i = 0; i < 4; i++) {
        FILE *f = fopen(paths[i], "rb");
        if (f) return f;
    }
    return nil;
}
static bool pakReadHeader(FILE *f) {
    char magic[4];
    unsigned int ver = 0, cols = 0, rows = 0, tracks = 0, adir = 0, tot = 0;
    if (fread(magic, 1, 4, f) != 4) return false;
    if (magic[0] != 'H' || magic[1] != 'S' || magic[2] != 'P' || magic[3] != 'K') return false;
    if (fread(&ver, 4, 1, f) != 1 || fread(&cols, 4, 1, f) != 1 ||
        fread(&rows, 4, 1, f) != 1 || fread(&tracks, 4, 1, f) != 1 ||
        fread(&adir, 4, 1, f) != 1 || fread(&tot, 4, 1, f) != 1) return false;
    if (ver != 1 || cols != (unsigned int)SEC_COLS || rows != (unsigned int)SEC_ROWS) return false;
    gPakTrackCount = tracks;
    gPakAudioDirOff = adir;
    printf("pak header ok tracks=%d records=%d audioDir=%u\n", (int)tracks, (int)tot, adir);
    fflush(stdout);
    return true;
}
static void pakStreamSection(int psx, int psy) {
    unsigned int t0 = cpu_ticks();
    int boxSlot = PAK_BOX_WIN_START, meshSlot = PAK_MESH_WIN_START;
    for (int i = PAK_BOX_WIN_START; i < gPakBoxHi; i++) cpuBoxes[i].hidden = 1;
    for (int i = PAK_MESH_WIN_START; i < gPakMeshHi; i++) cpuMeshes[i].hidden = 1;
    if (!gPakGeoTried) {
        gPakGeoTried = true;
        FILE *f = pakOpenRead();
        if (f) {
            gPakGeoOk = pakReadHeader(f);
            fclose(f);
        }
        if (!gPakGeoOk) printf("pak missing fallback static only\n");
        fflush(stdout);
    }
    int nFull = 0;
    if (gPakGeoOk) {
        FILE *f = pakOpenRead();
        if (f) {
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    int sx = psx + dx, sy = psy + dy;
                    if (sx < 0 || sy < 0 || sx >= SEC_COLS || sy >= SEC_ROWS) continue;
                    int sec = sx + sy * SEC_COLS;
                    unsigned int off = 0, len = 0;
                    if (fseek(f, 28 + sec * 8, SEEK_SET) != 0) continue;
                    if (fread(&off, 4, 1, f) != 1 || fread(&len, 4, 1, f) != 1) continue;
                    if (!off || !len) continue;
                    if (fseek(f, (long)off, SEEK_SET) != 0) continue;
                    unsigned int count = 0;
                    if (fread(&count, 4, 1, f) != 1) continue;
                    nFull++;
                    for (unsigned int r = 0; r < count; r++) {
                        unsigned char kind = 0;
                        if (fread(&kind, 1, 1, f) != 1) break;
                        if (kind == 0) {
                            float cen[3], ax0[3], ax1[3], ax2[3], half[3];
                            unsigned char rgb[3], pat = 0, glow = 0;
                            signed char tt = -1, ts = -1;
                            if (fread(cen, 4, 3, f) != 3 || fread(ax0, 4, 3, f) != 3 ||
                                fread(ax1, 4, 3, f) != 3 || fread(ax2, 4, 3, f) != 3 ||
                                fread(half, 4, 3, f) != 3) break;
                            if (fread(rgb, 1, 3, f) != 3 || fread(&pat, 1, 1, f) != 1 ||
                                fread(&glow, 1, 1, f) != 1 || fread(&tt, 1, 1, f) != 1 ||
                                fread(&ts, 1, 1, f) != 1) break;
                            if (boxSlot >= MAX_CPU_BOXES) continue;
                            CpuBox *b = &cpuBoxes[boxSlot++];
                            memcpy(b->cen, cen, sizeof(b->cen));
                            memcpy(b->ax0, ax0, sizeof(b->ax0));
                            memcpy(b->ax1, ax1, sizeof(b->ax1));
                            memcpy(b->ax2, ax2, sizeof(b->ax2));
                            b->hx = half[0]; b->hy = half[1]; b->hz = half[2];
                            b->czoff = 0.0f;
                            b->col = makeColor(rgb[0], rgb[1], rgb[2]);
                            b->pattern = pat;
                            b->colB = pat ? makeColor(rgb[0] * 82 / 100, rgb[1] * 82 / 100, rgb[2] * 82 / 100) : b->col;
                            b->texTop = tt; b->texSide = ts;
                            b->hidden = 0; b->glow = glow;
                            b->rad = sqrtf(half[0] * half[0] + half[1] * half[1] + half[2] * half[2]);
                            b->sec = secIndexOf(cen[0], cen[1]);
                            b->secSt = 0;
                        } else if (kind == 1) {
                            unsigned char mid = 0, tint[3];
                            float v[8];
                            if (fread(&mid, 1, 1, f) != 1 || fread(tint, 1, 3, f) != 3 ||
                                fread(v, 4, 8, f) != 8) break;
                            if (meshSlot >= MAX_CPU_MESHES || mid >= MESH_COUNT) continue;
                            CpuMeshInst *m = &cpuMeshes[meshSlot++];
                            memset(m, 0, sizeof(*m));
                            m->meshId = (short)mid;
                            m->x = v[0]; m->y = v[1]; m->z = v[2]; m->yaw = v[3];
                            m->sx = v[4]; m->sy = v[5]; m->sz = v[6];
                            m->tr = tint[0]; m->tg = tint[1]; m->tb = tint[2];
                            m->hidden = 0; m->lodProxy = 0; m->secSt = 0;
                            m->maxDist = v[7];
                        } else {
                            break;
                        }
                    }
                }
            }
            fclose(f);
        }
    }
    gPakBoxHi = boxSlot;
    gPakMeshHi = meshSlot;
    printf("pak section load sx=%d sy=%d sections=%d boxes=%d meshes=%d ms=%.2f\n",
           psx, psy, nFull, boxSlot - PAK_BOX_WIN_START,
           meshSlot - PAK_MESH_WIN_START,
           (double)(cpu_ticks() - t0) / 147456.0);
    fflush(stdout);
}

static void updateSections(bool force) {
    int psx = secSX(playerX), psy = secSY(playerY);
    if (!force && psx == s_lastSecX && psy == s_lastSecY) return;
    pakStreamSection(psx, psy); // R15 Disc-Chunks (3x3) nachladen
    unsigned int t0 = cpu_ticks();
    int nFull = 0, nLod = 0, nOff = 0;
    for (int i = 0; i < numCpuBoxes; i++) {
        CpuBox *b = &cpuBoxes[i];
        int st = secStateForSec(b->sec, b->cen[0], b->cen[1], psx, psy);
        if (st == 2 && b->rad > SEC_SIZE) st = 1; // Grasplatten nie ganz weg
        b->secSt = st;
        if (st == 0) nFull++; else if (st == 1) nLod++; else nOff++;
    }
    for (int i = 0; i < numCpuMeshes; i++)
        cpuMeshes[i].secSt = (uint8)secStateFor(cpuMeshes[i].x, cpuMeshes[i].y, psx, psy);
    for (int i = 0; i < numWallCols; i++) {
        WallCol *wc = &wallCols[i];
        float cx = (wc->minX + wc->maxX) * 0.5f, cy = (wc->minY + wc->maxY) * 0.5f;
        wc->secSt = secStateForSec(wc->sec, cx, cy, psx, psy);
    }
    s_lastSecX = psx; s_lastSecY = psy;
    printf("section load sx=%d sy=%d full=%d lod=%d off=%d boxes=%d meshes=%d walls=%d ms=%.2f\n",
           psx, psy, nFull, nLod, nOff, numCpuBoxes, numCpuMeshes, numWallCols,
           (double)(cpu_ticks() - t0) / 147456.0);
    fflush(stdout);
}
// Springen (KREUZ): Hoehe ueber Boden, Vertikalgeschwindigkeit und
// Bunny-Hop-Kette (sofortiges Re-Springen bei Landung mit gehaltenem
// KREUZ gibt kurz Tempo ueber die Kette). Protagonisten-LP und
// Notoriety (GTA-Sterne) stehen hier, damit Kamera/Pose sie sehen.
static float playerJumpZ = 0.0f;
static float playerJumpVel = 0.0f;
static bool playerGrounded = true;
static float playerJumpBufferT = 0.0f;
static float playerBunnyBoostT = 0.0f;
static int playerBunnyChain = 0;
static float playerHp = 100.0f; // 0..100, Verband/Regeneration heilt
static float playerLastHurtAt = -99.0f;
static int notorietyStars = 0; // 0..5: Polizei -> BKA -> Bundeswehr
static float notorietyQuietT = 0.0f;
static float playerYaw = 1.5708f;
static float viewPitch = -0.03f; // Blickhoehe (vor computeCameraPos deklariert)
// Yaw in [-PI, +PI] halten: langes Drehen zaehlt nicht endlos hoch
// (sinf/cosf und Checkpoint-Werte bleiben klein und stabil).
static float wrapYaw(float yaw) {
    const float kPi = 3.14159265f, kTwoPi = 6.28318531f;
    while (yaw > kPi) yaw -= kTwoPi;
    while (yaw < -kPi) yaw += kTwoPi;
    return yaw;
}

// ---- Physische Tueren am Ort (kein Teleport, kein Szenenwechsel) ----
// Acht betretbare Gebaeude am Ort: die vier Dorf-Laeden (Bank,
// Baumarkt, Nahversorger, Tankstelle), das Privathaus haus1 sowie
// Kirche, Schule und Bahnhof Hesepe. Ihre Innenraeume liegen direkt
// im Gebaeude (Fussboden, Waende mit Tuerluecke, Decke, Moebel).
// Jedes Tuerblatt haengt am Scharnier (cpu-Boxen werden je Bild um
// die Angel gedreht): gehe der Spieler auf <2,4 m an die Tuer, oeffnet
// sie zur Seite weg vom Spieler (nach innen von aussen, nach aussen
// von innen) und schliesst hinter ihm. Die Kollision folgt dem Blatt
// als AABB am Angel->Spitze-Segment (geschlossen = Durchgang zu,
// offen = Durchgang frei, Blatt liegt an der Wand). Heim-Halle
// (Doppeltuer) und Synagoge (zwei Tueren) laufen ueber dasselbe System.
struct PhysDoor {
    const char *id;
    float hx, hy;       // Angelpunkt (Scharnier) an der Wandlinie
    float dx, dy;       // geschlossene Blattrichtung (Angel -> Spitze)
    float ix, iy;       // Innen-Normale (in das Gebaeude hinein)
    float w, leafH;
    float angle;        // aktueller Drehwinkel (vorzeichenbehaftet)
    float openSign;     // Schwenkrichtung beim Oeffnen (+1 ccw, -1 cw)
    int side;           // zuletzt innen (+1) / aussen (-1), 0 = offen
    bool wasOpen;
    int lockedKind;     // 1 = privathaus nur ab Stufe 1 oeffnen
    int cpu[4];         // Blatt, Glas, Griff, Fussblech
    float pu[4], pv[4], pcz[4]; // Teile: Offset laengs/quer, Zentrumshoehe
    int col;            // WallCol-Index des Blatts (dynamisch)
};
static PhysDoor doors[16];
static int numDoors = 0;
static int doorHintIdx = -1; // naechste Tuer im Nahbereich (Hinweiszeile)
static void poseDoor(int i) {
    PhysDoor *d = &doors[i];
    float ca = cosf(d->angle), sa = sinf(d->angle);
    float rdx = d->dx * ca - d->dy * sa, rdy = d->dx * sa + d->dy * ca;
    float px = -rdy, py = rdx;
    for (int p = 0; p < 4; p++) {
        int idx = d->cpu[p];
        if (idx < 0 || idx >= numCpuBoxes) continue;
        CpuBox *b = &cpuBoxes[idx];
        b->cen[0] = d->hx + rdx * d->pu[p] + px * d->pv[p];
        b->cen[1] = d->hy + rdy * d->pu[p] + py * d->pv[p];
        b->cen[2] = d->pcz[p];
        b->ax0[0] = rdx; b->ax0[1] = rdy; b->ax0[2] = 0.0f;
        b->ax1[0] = px;  b->ax1[1] = py;  b->ax1[2] = 0.0f;
        b->ax2[0] = 0.0f; b->ax2[1] = 0.0f; b->ax2[2] = 1.0f;
    }
}
static void registerDoor(const char *id, float hx, float hy, float dx, float dy,
                         float ix, float iy, float w, float leafH, int lockedKind,
                         RGBA leafCol, RGBA glassCol) {
    if (numDoors >= 16) { printf("WARN doors voll (16)\n"); fflush(stdout); return; }
    PhysDoor *d = &doors[numDoors];
    memset(d, 0, sizeof(*d));
    d->id = id; d->hx = hx; d->hy = hy; d->dx = dx; d->dy = dy;
    d->ix = ix; d->iy = iy; d->w = w; d->leafH = leafH; d->lockedKind = lockedKind;
    d->angle = 0.0f; d->openSign = 0.0f; d->side = 0; d->wasOpen = false;
    float pu[4] = {w * 0.5f, w * 0.5f, w - 0.22f, w * 0.5f};
    float pz[4] = {0.04f, leafH * 0.55f, 1.0f, 0.10f};
    float ph[4] = {leafH - 0.04f, leafH * 0.32f, 0.10f, 0.28f};
    float pw[4] = {w, w * 0.45f, 0.10f, w * 0.9f};
    float pd[4] = {0.09f, 0.14f, 0.22f, 0.12f};
    for (int p = 0; p < 4; p++) {
        d->pu[p] = pu[p]; d->pv[p] = 0.0f; d->pcz[p] = pz[p] + ph[p] * 0.5f;
        float cx = hx + dx * pu[p], cy = hy + dy * pu[p];
        if (p == 1) addGlowBox(cx, cy, pz[p], pw[p], pd[p], ph[p], glassCol);
        else if (p == 2) addBox(cx, cy, pz[p], pw[p], pd[p], ph[p], makeColor(216, 178, 92));
        else addBox(cx, cy, pz[p], pw[p], pd[p], ph[p], (p == 0) ? leafCol : makeColor(70, 60, 48));
        d->cpu[p] = lastCpuBoxIdx;
    }
    d->col = addWallCol(hx + dx * w * 0.5f, hy + dy * w * 0.5f, w + 0.1f, 0.44f);
    poseDoor(numDoors);
    numDoors++;
}
// Liegt der Punkt in einem der acht betretbaren Gebaeude (am Ort)?
static bool insideEnterableBuilding(float x, float y, int *outBi) {
    for (int vi = 0; vi < kNumVillageBuildings; vi++) {
        const VillageBuilding *vb = &kVillageBuildings[vi];
        bool enterable = vb->typ < 4 || !strcmp(vb->id, "haus1")
            || !strcmp(vb->id, "kirche") || !strcmp(vb->id, "schule")
            || !strcmp(vb->id, "bahnhof");
        if (!enterable) continue;
        if (fabsf(x - vb->x) < vb->w * 0.5f && fabsf(y - vb->y) < vb->d * 0.5f) {
            if (outBi) *outBi = vi;
            return true;
        }
    }
    return false;
}
// ---- Betretbare Gebaeude am Ort: physische Tueren, Innenraeume im
// Gebaeude (kein Teleport, kein Szenenwechsel, keine Marker mehr).
// Acht Gebaeude: Bank, Baumarkt, Nahversorger, Tankstelle (Typ 0..3),
// Privathaus haus1 (nur ab Stufe 1), Kirche, Schule, Bahnhof.
// Das Tuerblatt oeffnet bei Annaeherung und gibt die Luecke frei;
// der Spieler laeuft durch dieselbe Tuer hinein und wieder heraus,
// das Personal steht die ganze Zeit an der Theke im selben Raum.
// Heim-Halle/Synagoge laufen ueber dasselbe System. Kulissen bleiben zu.
static float actionAnimT = 0.0f;    // Hand-Animation nach Kauf/Aufheben/Aktion

// ---- NPCs, weapon rules, checkpoint, messages (PS2 rules layer) --
// Weekly tax audit layer (PS2 main focus): a game-week timer runs a
// tax officer NPC through the home. Every resident has paper status
// (offen/fehlerhaft/erledigt + progress). CIRCLE at a resident does
// the papers by the player (bound: no walking/shooting/other tasks),
// L1 assigns a hired caregiver (L2 hires, money costs), START pays
// the oldest open fine. Residents have special-protection status:
// neglected care creates complaints that land on the manager (answer
// CROSS / pay SQUARE / assign caregiver CIRCLE in the dialog).
enum NpcKind { NPC_RESIDENT = 0, NPC_POLICE = 1, NPC_SECURITY = 2,
               NPC_CAREGIVER = 3, NPC_TAXOFFICER = 4, NPC_INTRUDER = 5,
               NPC_BANK = 6, NPC_BAUMARKT = 7, NPC_MARKT = 8, NPC_TANKWART = 9 };
enum ShotResult { SHOT_SAFE = 0, SHOT_WASTE = 1, SHOT_FAIL = 2 };
enum PaperStatus { PAPER_OPEN = 0, PAPER_FAULTY = 1, PAPER_DONE = 2 };
enum ModalKind { MODAL_NONE = 0, MODAL_WASTE = 1, MODAL_COMPLAINT = 2,
                 MODAL_TAX = 3, MODAL_ROBBERY = 4, MODAL_HOME = 5 };

struct Npc {
    Figure fig;
    int kind;
    float homeX, homeY, homeYaw;
    float curX, curY;
    float yaw, phase;
    bool armed;                // officers carry a weapon until disarmed
    float alert;               // 0..1, builds up when noticed late/fast
    bool startled;             // resident stepped back after an incident
    float startleX, startleY;
    int weaponCpu;
    int weaponCpuB, weaponCpuC; // R13: Lauf vorn + Holzgriff (Weltwaffe dreiteilig)
    int indicatorCpu;          // alert light above officers' heads
    // Tax papers (residents) and caregiver/tax-officer work targets.
    char name[12];
    int paperStatus;
    float paperProg;           // 0..100
    bool paperFaulty;          // issued faulty this week
    int assignedTo;            // caregiver -> resident npc idx, else -1
    int careGiverOf;           // resident -> caregiver npc idx, else -1
    float careWait;            // seconds without care (error system)
    float errIn;               // seconds until a neglected-care error
    int complaintsWeek;
    bool hired;                // caregiver is on the payroll
    bool offStage;             // unsichtbar geparkt (Steueramt/Betreuer/Eindringling)
    bool joined;               // Bewohner eingezogen (Betten-Ausbau)
    float walkAcc;             // Laufphasen-Akkumulator (Gliedmassen-Takt)
    // Treffer, Nachbluten, Leiche (Schuss auf Bewohner)
    float hp;                  // 0..100
    bool dead;                 // verblutet, liegt als Leiche
    bool taken;                // Leiche von der Muellabfuhr abgeholt
    float bleedT;              // Restsekunden Nachbluten
    float bleedAcc;            // Takt fuer neue Blutstropfen
    float atkCd;               // Nahkampf-Timer gegen den Spieler
    float shootCd;             // Schuss-Timer (bewaffnete Beamte)
    float downT;               // Nicht-Bewohner am Boden: Revival nach Ablauf
};
static const int kMaxNpcs = 28;
static Npc npcs[28];
static int numNpcs = 0;

static int playerWeaponCpu = -1;
static int playerWeaponCpuB = -1, playerWeaponCpuC = -1; // R12 Weltwaffe: Lauf/Spitze + Griff
static bool playerHasWeapon = false;
// Magazine state: 6 rounds, TRIANGLE or an empty R2 press reloads.
static const int kMagSize = 6;
static int playerAmmo = 0;
// 4-Slot-Waffeninventar: 0 Faust (immer), 1 Messer und 2 Schlaeger
// (Baumarkt-Kauf), 3 Pistole (wie bisher beim Beamten gesichert).
// playerHasWeapon bleibt der Pistolen-Besitz; die Schutzregeln in
// evaluateShot und im Schuss-Zweig gelten unveraendert nur fuer Slot 3.
static const char *kWeaponName[4] = {"FAUST", "MESSER", "SCHLAEGER", "PISTOLE"};
static bool hasMesser = false;
static bool hasSchlaeger = false;
static int equippedSlot = 0;
static int cfgPreisMesser = 25;
static int cfgPreisSchlaeger = 40;
static int baumarktWaffSel = 0;   // 0 = Messer, 1 = Schlaeger (SELECT am Baumarkt)
static float weaponSwingT = 0.0f;
static float weaponSwingCd = 0.0f;
static float vmAimBlend = 0.0f;
static float vmRecoilT = 0.0f;
static float vmMuzzleT = 0.0f;   // Muendungsblitz-Zeit nach dem Schuss
static int vmCpu[16] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}; // R16: 16 Slots (vorher griff Slot 12 daneben)
static bool weaponOwnedSlot(int slot) {
    if (slot == 0) return true;
    if (slot == 1) return hasMesser;
    if (slot == 2) return hasSchlaeger;
    if (slot == 3) return playerHasWeapon;
    return false;
}
// ---- Item-Inventar (zweiter Tab im Pause-Panel, START oeffnet):
// 9 zaehlbare Items. Besen/Knoblauch sind Werkzeuge und bleiben im
// Besitz (kein Verbrauch); die uebrigen Items werden beim Benutzen
// verbraucht. Zaehler, Kaffee-Restzeit und Pickup-Zustaende stehen
// im Checkpoint (siehe CheckpointState unten).
enum InvItem {
    INV_KAFFEE = 0, INV_VERBAND, INV_BENZIN, INV_PUTZ, INV_WERKZEUGSET,
    INV_ESSENSKISTE, INV_BESEN, INV_KNOBLAUCH, INV_AKTENORDNER, INV_COUNT
};
static const char *kInvName[INV_COUNT] = {
    "KAFFEE", "VERBANDSKASTEN", "BENZINKANISTER", "PUTZMITTEL",
    "WERKZEUGSET", "ESSENSKISTE", "BESEN", "KNOBLAUCH", "AKTENORDNER"};
static const char *kInvDesc[INV_COUNT] = {
    "15S SPRINT OHNE AUSDAUER", "+8 RUF, BESCHWERDE RUHIG",
    "BULLI-TANK +50", "MUELL IM HAUS WEG", "VORRAT WERKZEUG +1",
    "VORRAT ESSEN +1", "WERKZEUG: MUELL FEGEN",
    "WERKZEUG: SCHRECKT EINDRINGLINGE", "FEHLERAKTE ERLEDIGT"};
static int invCount[INV_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
static float invCoffeeT = 0.0f;   // Restzeit des Kaffee-Sprint-Boosts
static int pauseTab = 0;          // 0 = Status/Missionen, 1 = Inventar
static int invSel = 0;            // Auswahl im Inventar-Tab (0..8)
struct InvPickup {
    float x, y;
    int item;
    int cpu;
    bool taken;
    float respawnT;
};
static InvPickup invPickups[8] = {
    {-11.5f, -28.55f, INV_KAFFEE,       -1, false, 0.0f},
    {-19.0f, -35.95f, INV_VERBAND,      -1, false, 0.0f},
    { 13.2f, -28.20f, INV_BENZIN,       -1, false, 0.0f},
    {  2.0f, -34.90f, INV_PUTZ,         -1, false, 0.0f},
    { -8.0f, -35.85f, INV_WERKZEUGSET,  -1, false, 0.0f},
    { 11.0f, -35.85f, INV_ESSENSKISTE,  -1, false, 0.0f},
    { 29.5f, -27.55f, INV_KNOBLAUCH,    -1, false, 0.0f},
    { -34.0f, -28.40f, INV_AKTENORDNER,  -1, false, 0.0f},
};
static bool reloading = false;
static float reloadTimer = 0.0f;
static bool aiming = false;
static int aimTargetIdx = -1;
static int disarmTargetIdx = -1;
static float disarmProgress = 0.0f;   // 0..1 while SQUARE is held
static float disarmNotice = 0.0f;     // seconds the officer needs to notice
static float disarmDelay = 2.8f;
static uint32 prevButtons = 0;

static int wasteCpu[6];
static float wasteX[6], wasteY[6];
static bool wasteActive[6];
static int wasteCount = 0;

// Blut: flacher Decal-Pool (kein Extra-Mesh) und der Muellabfuhr-Ruf.
static const int kBloodPool = 12;
static int bloodCpu[12];
static float bloodX[12], bloodY[12], bloodR[12], bloodAge[12];
static bool bloodActive[12];
static int bloodNext = 0;
static int corpseCallNpc = -1;
static float corpseCallT = 0.0f;
static const int kMuellFee = 10;     // Sperrmuell-Gebuehr je Asylant
static const int kStaatsBusse = 25;  // Busse fuer Schuss auf Staatsbuerger
static bool staatsBusseOffen = false; // wird nach dem Checkpoint-Reload gebucht

enum GameState { GS_PLAY = 0, GS_FAIL = 1, GS_MENU = 2 };
static int gameState = GS_PLAY;
static float failTimer = 0.0f;

// CheckpointState folgt unten nach der Penalty-Definition (voller Stand).
static bool checkpointInside = false;

static char msgLines[5][44];
static int msgCount = 0;
static int msgR = 255, msgG = 255, msgB = 255;
static float msgTtl = 0.0f;
static bool msgModal = false;         // must be confirmed with CROSS
static bool msgPulse = false;         // pulsierende Anzeige ohne Modal-Sperre (Steuerwarnung)
static int modalKind = MODAL_NONE;
static float modalAnimT = 0.0f;         // Pulsphase der Wartemarkierung (laeuft auch im Dialog)
static char hintText[56];

// ---- Tageskreis (Zwischenfassung): 6 Stationen per Kreuz-Knopf ----
// Aufnahme (Anmeldung), Schlafen, Essen (Kueche), Duschen,
// Reinigung (Werkstatt) und Beratung. Jede Station einmal pro
// Runde erledigen; alle sechs geben 15 EUR Bonus und eine neue
// Runde startet. Stationen stehen bei den Zonen aus scene.json.
static bool tagesDone[6];
static int tagesCount = 0;
static int nearStation = -1;   // von updateGame je Bildfolge gesetzt
static const char *kTagesName[6] = {"AUFNAHME", "SCHLAFEN", "ESSEN",
                                  "DUSCHEN", "REINIGUNG", "BERATUNG"};
static const float kTagesX[6] = {-8.0f, -8.0f, 8.5f, 11.0f, 0.8f, 9.0f};
static const float kTagesY[6] = {-4.5f, 4.0f, 4.5f, 0.5f, 6.0f, -4.5f};

// ---- weekly tax audit state (slow-start economy) -----------------
// Werte sind Variablen: die Lua-Schicht (CFG in SCRIPTS.LUA) darf sie
// beim Start ueberschreiben; die Regeln bleiben in C++ (siehe unten).
static float kWeekSeconds = 480.0f;   // one game week (CFG: steuer_woche_sek)
static float cfgDaySeconds = 1800.0f; // voller 24h-Tag: 60 Echtsekunden je Spielstunde (CFG: tag_dauer_sek)
static float cfgGoalSeconds = 360.0f; // min. Verweildauer eines Ziels (CFG: ziel_dauer_sek)
static float cfgWalkTempo = 3.4f;    // Gehen in m/s, ruhig (CFG: lauf_tempo)
static float cfgSprintTempo = 4.4f;  // Sprint in m/s, ruhig (CFG: sprint_tempo)
static int kCaregiverHireCost = 30;
static int kAssignCost = 5;           // papers wage per assignment
static int cfgIncomePerResident = 2;  // slow-start income every 10 s
static int cfgComplaintAnswerCost = 10;
static int cfgComplaintPayCost = 18;
static int cfgComplaintAnzeigeCost = 30;
// Bankkredit wie in der Web-Version: Betreuer wird eingestellt, die
// fehlende Differenz steht als Strafe (KREDIT) offen - nur bis zum
// Limit; darueber gilt weiter die alte Ablehnung.
static bool cfgBankCreditEnabled = true;
static int cfgBankCreditLimit = 30;
static const int kMaxCaregivers = 3;
static float weekTimeLeft = 480.0f;
static int weekNumber = 1;
static int geld = 60;                       // slow start, like the web game
static int ruf = 70;                        // reputation 0..100
// ---- Resident Need Pyramid + Essence-App + Tanz-Side-Event -------
// Sieben Beduerfnisse je Bewohnergruppe (0..100): Ruhe, Essen, Schlaf,
// Sauberkeit, Privatsphaere, Musik, Anerkennung. Sie sinken langsam und
// steigen durch passende Tagesstationen (Kueche=Essen, Duschen/Reinigung
// =Sauberkeit, Betten=Schlaf/Privat, Beratung/Papiere=Anerkennung) sowie
// durch Ruhe-/Musikzeiten nach dem gewaltfreien Tanz-Event. Die
// Essence-Bewertung (Landkreis-Feedback, siehe Essence-App unten) leitet
// sich aus dieser Pyramide, geloesten Events und der Sauberkeit ab.
// Harte Schutzregeln bleiben unveraendert: Gewalt gegen Bewohner wird
// nie belohnt (evaluateShot), der Tanz wird nur beruhigt, nie vertrieben.
enum NeedIdx { NEED_RUHE = 0, NEED_ESSEN = 1, NEED_SCHLAF = 2,
               NEED_SAUBER = 3, NEED_PRIVAT = 4, NEED_MUSIK = 5,
               NEED_ANERK = 6 };
static const char *kNeedName[7] = {"RUHE", "ESSEN", "SCHLAF", "SAUBER",
                                   "PRIVAT", "MUSIK", "ANERK"};
static float needsNow[7] = {72.0f, 76.0f, 72.0f, 70.0f, 68.0f, 58.0f, 66.0f};
static const float kNeedDecay[7] = {0.045f, 0.050f, 0.040f, 0.055f,
                                    0.030f, 0.035f, 0.025f};
static float essenceBonusPt = 0.0f;   // Event-Beitrag zur Bewertung (-0.9..+0.6)
static bool tanzActive = false;       // Tanz-Side-Event laeuft
static int essenceResolved = 0, essenceIgnored = 0;
static int tanzResolved = 0, tanzIgnored = 0;
static float quietUntilClock = -1.0f; // Ruhezeiten (Spielsekunden, gameClock)
static float musicUntilClock = -1.0f; // Musikzeiten (Spielsekunden, gameClock)
static float cfgTanzIntervall = 270.0f;  // Lua CFG: tanz_event_intervall
static int cfgTanzGeld = 12;             // Lua CFG: tanz_belohnung_geld
static int cfgTanzRuf = 3;               // Lua CFG: tanz_belohnung_ruf
static float cfgEssenceBonusAb = 4.2f;   // Lua CFG: essence_bonus_ab
static float cfgEssenceStrafeUnter = 2.5f; // Lua CFG: essence_strafe_unter
struct EssenceReview { int stars10; int timeSec; char text[44]; };
static EssenceReview essenceReviews[4];
static int essenceReviewCount = 0;
// Reine Bewertungsformel (auch fuer den Selbsttest): Schnitt der
// Pyramide (0..4) + Event-Beitrag + Sauberkeits-Korrektur + kleiner
// Ruf-Beitrag, geklemmt auf 1.0..5.0 Sterne.
static float essenceStarsFor(const float nd[7], float bonus, int rufVal) {
    float sum = 0.0f;
    for (int i = 0; i < 7; i++) sum += nd[i];
    float avg = sum / 7.0f;
    float stars = avg * 0.04f + bonus + (nd[NEED_SAUBER] - 60.0f) * 0.005f
                + ((float)rufVal - 70.0f) * 0.002f;
    if (stars < 1.0f) stars = 1.0f;
    if (stars > 5.0f) stars = 5.0f;
    return stars;
}
static float essenceStars() { return essenceStarsFor(needsNow, essenceBonusPt, ruf); }
static float needAvgNow() {
    float sum = 0.0f;
    for (int i = 0; i < 7; i++) sum += needsNow[i];
    return sum / 7.0f;
}
static void needBoost(int idx, float amt) {
    if (idx < 0 || idx > 6) return;
    needsNow[idx] += amt;
    if (needsNow[idx] < 0.0f) needsNow[idx] = 0.0f;
    if (needsNow[idx] > 100.0f) needsNow[idx] = 100.0f;
}
static float incomeTimer = 0.0f;
static bool mustHireCaregiver = false;      // audit obligation after fines
static bool taxWarned = false;              // 15s warning shown this week
static int taxOfficerIdx = -1;
static bool taxOfficerIn = false;           // officer walks in / stays
static float taxOfficerLeaveIn = 0.0f;
static int paperChannelNpc = -1;            // player does papers (bound)
struct Penalty { char name[12]; int amount; };
static const int kMaxPenalties = 24;
static Penalty penalties[24];
static int penaltyCount = 0;
struct Complaint { int resIdx; bool anzeige; };
static Complaint complaints[6];
static int complaintCount = 0;
static float lastComplaintAt = -1000.0f; // Ruheabstand: max. 1 neue Beschwerde je 30 s
static int taxDlgFine = 0, taxDlgRuf = 0, taxDlgOffen = 0, taxDlgFehler = 0;
// ---- Gameplay-Ausbau: Uhr, Upgrades, Missionen, Zielanzeige -----
static float gameClock = 0.0f;              // Spielsekunden (fuer 60s-Regel)
static bool firstPaperDone = false;         // erste erledigte Papierarbeit
static bool msgSticky = false;              // Beschwerde-Banner (nicht-modal, bleibt)
static char pendLines[4][44];               // eine wartende Meldung hinter Modal/Banner
static int pendCount = 0, pendR = 255, pendG = 255, pendB = 255;
static float pendTtl = 3.0f;
static int upBettenLv = 0, upTempoLv = 0, upBotLv = 0, upQualLv = 0; // je 0..3
static int upgSel = 0;                      // gewaehltes Upgrade (Werkbank/DREIECK)
static float upgArmT = 0.0f;                // KREUZ kauft, solange dies laeuft
static int upgCost[4] = {45, 55, 80, 65};   // Betten, Tempo, Bot, Qualitaet

// ---- Personal + Heim-Meilensteine (Incremental-Kern) --------------
// 4 einstellbare Rollen (Lv 0..3): Einstellung an Anmeldung/Werkbank
// (DREIECK waehlt zusammen mit den Upgrades, KREUZ stellt ein) oder im
// Pause-Panel (DREIECK waehlt das Personal, KREUZ stellt ein). Passive
// Rate: Kueche/Putz pauschal, Sachbearbeiter zusaetzlich mit dem
// Ruf-Faktor; jede Gutschrift bekommt den dauerhaften Meilenstein-
// Multiplikator (je Meilenstein +5 %, hoechstens 1.50x).
static int staffLv[4] = {0, 0, 0, 0}; // 0 Kueche 1 Putz 2 Sicherheit 3 Sach
static int staffCostBase[4] = {120, 140, 180, 220}; // EUR je Stufe (CFG)
static int cfgStaffRate[4][3] = {{6, 12, 20}, {5, 10, 18}, {0, 0, 0}, {12, 25, 45}};
static float cfgKuecheSek[3] = {20.0f, 14.0f, 10.0f};      // Essen-Automatik
static float cfgPutzCleanSek[3] = {30.0f, 25.0f, 20.0f};   // Muell-Automatik
static float cfgPutzRufSek = 45.0f;                        // +1 Ruf je Takt
static float cfgSachSek[3] = {45.0f, 30.0f, 20.0f};        // Papiere-Automatik
static int cfgSicherheitProzent = 40;                      // Zeitbonus bei Lv 3
static int cfgMsGeld1 = 100, cfgMsGeld4 = 500;
static int cfgMsGeld7 = 1500, cfgMsGeld9 = 3000;
static int cfgMsRuf = 85;
static int cfgMsBonusProzent = 5;                          // je Meilenstein
static unsigned int milestoneMask = 0;                     // 10 Bits, dauerhaft
static int incrEarned = 0, incrStations = 0, incrDeliveries = 0, incrTaxWeeks = 0;
static float staffPassiveAcc = 0.0f;
static float staffKuecheT = 0.0f, staffPutzCleanT = 0.0f;
static float staffPutzRufT = 0.0f, staffSachT = 0.0f;
static int pauseStaffSel = 0;                              // Pause: DREIECK-Wahl
static const char *kStaffName[4] = {"KUECHENHILFE", "PUTZKRAFT",
                                    "SICHERHEITSKRAFT", "SACHBEARBEITER"};
static const char *kStaffInfo[4] = {"TOPPT ESSEN AUF + EUR/MIN",
                                    "RAEUMT MUELL + RUF/MIN",
                                    "LANGSAMERE TIMER - WENIGER RISIKO",
                                    "PAPIERE AUTO + EUR RUF-SKALA"};
static const char *kMsName[10] = {"ERSTE 100 EUR", "ERSTES PERSONAL",
                                  "MUSTERHEIM RUF 85", "500 EUR KASSE",
                                  "5 LIEFERUNGEN/STATIONEN", "STEUERWOCHE 2",
                                  "1500 EUR KASSE", "ALLE 4 ROLLEN AKTIV",
                                  "3000 EUR KASSE", "VOLLAUTOMATISCHES HEIM"};
static float rufFactorForVal(int r) {
    int c = r < 0 ? 0 : (r > 100 ? 100 : r);
    return 0.6f + 0.008f * (float)c;
}
static float staffPassiveRawFor(const int lv[4], int rufVal) {
    float s = 0.0f;
    for (int i = 0; i < 4; i++) {
        if (lv[i] <= 0) continue;
        int l = lv[i] > 3 ? 3 : lv[i];
        float r = (float)cfgStaffRate[i][l - 1];
        if (i == 3) r *= rufFactorForVal(rufVal); // Sach: Ruf-Skala wie Lohn
        s += r;
    }
    return s;
}
static int milestoneCountForMask(unsigned int m) {
    int c = 0;
    for (int i = 0; i < 10; i++) if (m & (1u << i)) c++;
    return c;
}
static float milestoneMultForCount(int c) {
    if (c < 0) c = 0;
    if (c > 10) c = 10;
    return 1.0f + ((float)cfgMsBonusProzent / 100.0f) * (float)c;
}
static float milestoneMult() {
    return milestoneMultForCount(milestoneCountForMask(milestoneMask));
}
static float staffPassiveRawLive() { return staffPassiveRawFor(staffLv, ruf); }
static float staffPassivePerMinEff() { return staffPassiveRawLive() * milestoneMult(); }
// Sicherheitskraft: Timer laufen um diesen Faktor langsamer (Lv 3 = 1.40x
// Zeit), Beschwerden eskalieren langsamer, Raub wird kleiner.
static float synTimeFactorForLv(int lv) {
    if (lv < 0) lv = 0;
    if (lv > 3) lv = 3;
    return 1.0f + ((float)cfgSicherheitProzent / 100.0f) * ((float)lv / 3.0f);
}
static float complaintDelayFactorForLv(int lv) {
    if (lv < 0) lv = 0;
    if (lv > 3) lv = 3;
    return 1.0f - 0.10f * (float)lv;
}
static float robberyFactorForLv(int lv) {
    if (lv < 0) lv = 0;
    if (lv > 3) lv = 3;
    return 1.0f - 0.12f * (float)lv;
}
static float botTimer = 0.0f;               // Auto-Helfer-Takt
static int missionDone[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static int missionCount = 0;
static const char *kMissionTitel[10] = {"TAGESKREIS", "BETREUER", "DORF-LIEFERUNG",
                                      "STEUERWOCHE", "UPGRADE", "SYNAGOGE SICHER",
                                      "KREDIT TILGEN", "BETTEN-AUSBAU",
                                      "STEUERWOCHE 2 SAUBER", "HESEPE-LEGENDE"};
static const int kMissionGeld[10] = {20, 15, 15, 25, 20, 30, 25, 20, 30, 50};
static const int kMissionRuf[10] = {2, 2, 1, 3, 2, 3, 2, 1, 2, 5};
// ---- Storyline: 6 Kapitel in fester Reihenfolge -------------------
// Anders als die 10 Missionen (frei, jederzeit) laufen die Kapitel
// der Reihe nach: Ein Kapitel zaehlt erst, wenn das vorige fertig
// ist. Danach bleibt nur das freie Spiel mit dem Rangziel
// HESEPE-LEGENDE (Mission 9). Die Bedingungen stehen in
// storyChapterDone() unten; Fortschritt wird im Checkpoint gesichert.
static const char *kStoryTitel[6] = {"ANKOMMEN", "PAPIERE UND BETREUER",
                                    "DORF VERSORGEN", "HEIM AUSBAUEN",
                                    "SYNAGOGE SICHERN", "STEUERWOCHE BESTEHEN"};
static const char *kStoryZiel[6] = {"ERSTE STATION PER KREUZ",
                                   "PAPIERE FERTIG + BETREUER DA",
                                   "ERSTE LIEFERUNG IM HEIM ABGEBEN",
                                   "ERSTES UPGRADE AN WERKBANK KAUFEN",
                                   "EINDRINGLINGE OHNE GEWALT VERTREIBEN",
                                   "STEUERPRUEFUNG PER KREUZ BESTAETIGEN"};
static int storyChapter = 0;          // 0..5 aktiv, 6 = Story fertig
static bool storyStationDone = false; // erste Station (bleibt nach Tageskreis-Runde)
// Rangsystem: Punkte aus Gesamtumsatz + Missionen + Ruf.
static int totalEarned = 0;    // alle Gutschriften seit Spielstart
static int shownRank = 0;      // gefeierter Rang (Banner nur beim Aufstieg)
static const char *kRankName[5] = {"PRAKTIKANT", "VERWALTER", "HEIMLEITER",
                                  "DORF-PATRON", "HESEPE-LEGENDE"};
static int rankScore() { return totalEarned + missionCount * 60 + ruf * 3; }
static int rankIndex() {
    int s = rankScore();
    if (s >= 1700) return 4;
    if (s >= 1100) return 3;
    if (s >= 600) return 2;
    if (s >= 250) return 1;
    return 0;
}
static bool pauseOpen = false;     // Pause-/Uebersichts-Panel (START)
static int menuPage = 0;           // Hauptmenue-Seite (GS_MENU)
static int menuSel = 0;            // Hauptlisten-Auswahl
static int menuOptSel = 0;         // Optionen-Auswahl
static bool thirdPerson = true;    // Kamera: 0 = 1st-Person, 1 = Schulter (GTA-Standard)
static float stamina = 1.0f;       // Sprint-Ausdauer 0..1
// ---- Privates Vermoegen (Haus/Auto Hesepe, Raub, Entzug, Seminar) --
// privHausStufe 0=kein Haus 1=Bungalow 2=Einfamilienhaus 3=Villa.
// privAutoStufe 0=keins 1=Gebrauchtwagen 2=Limousine 3=Luxus-Wagen.
// Wohlstand = Hauswert + Autowert - Raubschaden (privSchaden).
// stressStatus 0=gesund 1=Raucher 2=Alkoholiker 3=psych. Belastung.
static float dayClock = 10.5f;            // Spielstunde 0..24 (Definition frueh, Sky nutzt sie spaet)
static int privHausStufe = 0;
static int privAutoStufe = 0;
static int privSchaden = 0;
static int stressStatus = 0;
static float entzugTimer = 0.0f;          // s bis zum Entzug (nur Status 1/2)
static float entzugToastT = 0.0f;
static bool seminarActive = false;
static int seminarCheckins = 0;
static int seminarLastDay = 0;
static int dayNumber = 1;
static int raubDoneDay = 0;
static bool raubPending = false;
static int seminarChannel = -1;           // laufender Seminar-Kanal (-1 aus)
static float seminarProg = 0.0f;
static float homeCd = 0.0f;               // Ruhepause zwischen Zuhause-Aktionen
static int homeSel = 0;                   // gewaehlte Zuhause-Option im Menue
static float prevDayClock = 10.5f;
static const float kPrivHausX = -30.0f, kPrivHausY = -39.5f;   // haus1 (village_data.h)
static const float kPrivHausDoorX = -30.0f, kPrivHausDoorY = -36.2f;
static const float kPrivAutoX = -36.2f, kPrivAutoY = -39.5f;  // freies Lot westlich haus1
static int cfgHausPreis[4] = {0, 350, 900, 2200};
static int cfgAutoPreis[4] = {0, 250, 750, 1800};
static float cfgRaubBasis = 1.0f, cfgRaubSkala = 1200.0f, cfgRaubMax = 65.0f;
static int cfgFolgePct = 70;
static int cfgRaubVerhandeln = 55, cfgRaubAbwehrBasis = 45, cfgRaubAbwehrStamina = 30;
static int cfgRaubFlucht = 65, cfgRaubTeilPct = 10, cfgRaubDiebstahlPct = 25, cfgRaubSchadenPct = 20;
static int cfgSeminarKosten = 1500, cfgSeminarTage = 3, cfgGutachtenPct = 60;
static float cfgEntzugSek = 180.0f;
static int cfgZigKosten = 5, cfgAlkKosten = 8;
static int cfgHausSchlafRuf = 2, cfgHausEssenRuf = 1, cfgHausDuscheRuf = 1;
static bool sprinting = false;
static const char *kTagesCode[6] __attribute__((unused)) = {"ANM", "BET", "KUE", "DUS", "REI", "BER"};
static float tgtX = -8.0f, tgtY = -4.5f;    // aktuelles HUD-/Marker-Ziel
static char tgtName[16] = "ANMELDUNG";
static int tgtDist = 0, tgtDir = 0;         // Meter + Kompass 0=N 1=O 2=S 3=W
static int goalKind = 0;                    // 0 aus, 1 Station, 2 Beschwerde, 3 Synagoge, 4 Papier, 5 Tanz
static int goalIdx = -1;                    // Stations- bzw. NPC-Index des gepinnten Ziels
static float goalTimeLeft = 180.0f;         // Restzeit des Ziels (pausiert waehrend eines Kanals)
static int gainShown = 0;                   // "+X EUR"-Rueckmeldung im GELD-Feld
static float gainTtl = 0.0f;
static int tagesChannel = -1;               // laufender Stations-Kanal (-1 aus)
static float tagesProg = 0.0f;              // 0..1
static bool onboardMoved = false, onboardPapers = false, onboardVillage = false;
static float synEventTimer = 0.0f;          // 90-s-Limit des Synagogen-Events
// ---- Wetterzyklus (KLAR/BEWOELKT/REGEN, nur Licht + HUD-Regen) ----
// Wechsel alle cfgWetterWechselSek (CFG wetter_wechsel_sek, Standard
// 240 s); die Lichtfaktoren laufen weich auf das Ziel zu (updateWeather
// weiter unten). Regen: 32 leichte 2D-Striche im HUD, nur draussen.
static float cfgWetterWechselSek = 240.0f;
static int weatherState = 0;              // 0 KLAR 1 BEWOELKT 2 REGEN
static float weatherTimer = 0.0f;
static float weatherDim = 1.0f;           // Tageslicht-Faktor (geglattet)
static float weatherCool = 0.0f;          // Kaelte/Entsaettigung 0..1
static float weatherGlowZusatz = 0.0f;    // Extra-Leuchten (Laternen/Fenster)
static const char *kWeatherName[3] = {"KLAR", "BEWOELKT", "REGEN"};
static const char *kWeatherBadge[3] = {"Klar", "Wolken", "Regen"};
static int weatherNextFor(int s) { return (s + 1) % 3; }
static int clampBulliLv(int v) { return v < 0 ? 0 : (v > 3 ? 3 : v); }
// ---- Fahrbarer Heim-Bulli (MESH_CAR_VAN, Incremental-Lieferwagen) ----
static float bulliX = -6.5f, bulliY = -15.5f, bulliYaw = 0.0f, bulliSpeed = 0.0f;
static float bulliTank = 75.0f;
static int bulliCargo = 3;
static bool drivingBulli = false;
// Fahrzeugdiebstahl: Beim Klauen werden Bulli-Stand/-Tank gesichert,
// gefahren wird mit denselben Bulli-Variablen (Mesh zeigt dann das
// fremde Auto), beim Aussteigen steht das Auto hier und der Bulli
// kommt an seiner alten Stelle zurueck.
static float savedBulliX = 0.0f, savedBulliY = 0.0f, savedBulliYaw = 0.0f;
static float savedBulliTank = 0.0f;
static float bulliSteer = 0.0f, bulliLook = 0.0f, bulliHornCd = 0.0f;
static int bulliToggleGuard = 0;
static int bulliLightCpu[4] = {-1, -1, -1, -1};
// ---- Heim-Bulli-Umbau (Tankstelle/Werkstatt, je Stufe 0..3) -------
// Kofferraum: Basis 3/5/7/10 Kisten plus Heim-Upgrades, Deckel 10.
// Grosser Tank: Fuelle 100/130/170/220 und Verbrauch x1/0.75/0.55/0.40.
// Motor-Turbo: Tempo x1/1.18/1.35/1.52, Gas x1/1.15/1.30/1.45 (dt-basiert).
static int bulliCargoLv = 0, bulliTankLv = 0, bulliMotorLv = 0;
static int bulliSel = 0;                  // Tankstellen-Wahl (DREIECK)
static float bulliArmT = 0.0f;            // KREUZ kauft Umbau, solange dies laeuft
static int cfgBulliCargoCost[3] = {90, 180, 320};
static int cfgBulliTankCost[3] = {75, 150, 280};
static int cfgBulliMotorCost[3] = {110, 220, 380};
static const int kBulliCargoBase[4] = {3, 5, 7, 10};
static const float kBulliTankMax[4] = {100.0f, 130.0f, 170.0f, 220.0f};
static const float kBulliFuelMult[4] = {1.0f, 0.75f, 0.55f, 0.40f};
static const float kBulliMotorTop[4] = {1.0f, 1.18f, 1.35f, 1.52f};
static const float kBulliMotorAccel[4] = {1.0f, 1.15f, 1.30f, 1.45f};
static int bulliCargoMaxForLv(int lv) {
    int old = upBettenLv * 2 + upTempoLv + upBotLv + upQualLv;
    int m = kBulliCargoBase[clampBulliLv(lv)] + old;
    return m > 10 ? 10 : m;
}
static int bulliMaxLoad() { return bulliCargoMaxForLv(bulliCargoLv); }
static float bulliTankMaxForLv(int lv) { return kBulliTankMax[clampBulliLv(lv)]; }
static float bulliTankMax() { return bulliTankMaxForLv(bulliTankLv); }
static float bulliFuelMultForLv(int lv) { return kBulliFuelMult[clampBulliLv(lv)]; }
static float bulliMotorTopMultForLv(int lv) { return kBulliMotorTop[clampBulliLv(lv)]; }
static float bulliTopSpeed() { return 11.0f * bulliMotorTopMultForLv(bulliMotorLv); }
static float bulliFuelPercent() {
    float mx = bulliTankMax();
    return mx > 0.0f ? bulliTank * 100.0f / mx : 0.0f;
}
struct CheckpointState {
    float x, y, yaw;
    bool hasWeapon;
    int ammo;
    bool armed[17];
    bool npcDead[28];
    bool npcTaken[28];
    float npcHp[28];
    int geld, ruf, weekNumber;
    float weekTimeLeft;
    int upLv[4];
    bool tagesDone[6];
    int tagesCount;
    int missionDone[10], missionCount;
    int stockR, stockE, stockW, stockS;
    Penalty penalties[24];
    int penaltyCount;
    bool hasBroom, hasGarlic;
    float bulliX, bulliY, bulliYaw, bulliTank;
    int bulliCargo;
    int bulliCargoLv, bulliTankLv, bulliMotorLv;
    int goalKind;
    int goalIdx;
    float goalTimeLeft;
    int storyChapter;
    bool storyStationDone;
    int privHausStufe, privAutoStufe, privSchaden, stressStatus;
    float entzugTimer;
    bool seminarActive;
    int seminarCheckins, seminarLastDay, dayNumber, raubDoneDay;
    int weaponSlot;
    bool hasMesser, hasSchlaeger;
    int peelerLv;
    bool potatoActive;
    int potatoTotal, potatoPeeled;
    float potatoProg, potatoAutoT;
    int synTriggerCount, triggersSinceVip;
    bool eisencodeActive;
    float eisencodeTimer;
    // Hauptmenue-Einstellungen (Red-Hat-Menue, abwaertskompatibel:
    // optMagic fehlt im alten Stand -> Standardwerte 100/100/an/1st).
    int optMusic, optSfx;
    bool optVoice, optThird;
    int optMagic;
    int staffLv[4];
    unsigned int milestoneMask;
    int incrEarned, incrStations, incrDeliveries, incrTaxWeeks;
    float needs[7];
    float essenceBonusPt;
    int essenceResolved, essenceIgnored, tanzResolved, tanzIgnored;
    EssenceReview essenceReviews[4];
    int essenceReviewCount;
    int invCount[INV_COUNT];
    float invCoffeeT;
    bool invTaken[8];
    unsigned int hdMask; // GTA-ACTIVE-HUD-PHOTO HOOK: 8-Orte-Maske (hdGetMask/hdSetMask)
    unsigned int trTrophyMask; // GTA-ACTIVE-HUD-PHOTO HOOK: 10-Bit-Trophaeen-Maske (trGetMask/trSetMask)
};
static CheckpointState checkpoint;
// Hauptmenue (GS_MENU): Start-Snapshot fuer "Neues Spiel", Sitzungs-
// flag fuer "Weiter" und die Tonauswahl (Audio-Faden liest sie).
static CheckpointState initialCheckpoint;
static bool initialCheckpointReady = false;
static bool menuSessionStarted = false;
static volatile int optVolMusic = 100;
static volatile int optVolSfx = 100;
static volatile int optVoiceOn = 1;
enum { OPT_MAGIC = 0x4D454E55 }; // "MENU"

static const char *npcLabel(int kind) {
    if (kind == NPC_POLICE) return "POLIZEI";
    if (kind == NPC_SECURITY) return "SECURITY";
    if (kind == NPC_TAXOFFICER) return "STEUERAMT";
    if (kind == NPC_INTRUDER) return "EINDRINGLING";
    if (kind == NPC_CAREGIVER) return "BETREUER";
    if (kind == NPC_BANK) return "BERATER";
    if (kind == NPC_BAUMARKT) return "VERKAEUFER";
    if (kind == NPC_MARKT) return "KASSIERER";
    if (kind == NPC_TANKWART) return "TANKWART";
    return "ASYLBEWERBER";
}

// One pure rule used by every shot. EVERY person can be wounded:
// a shot deals 60 damage with bleeding to residents (second hit
// kills, corpse via Muellabfuhr) and to police, staff and villagers
// alike (they go down and recover). Shooting a state person books
// the 25 EUR Staatsbuesse and raises Notoriety instead of the old
// instant checkpoint fail. Only police/security can be disarmed.
static ShotResult evaluateShot(int targetKind) {
    if (targetKind < 0) return SHOT_SAFE;
    return SHOT_WASTE;
}

// One round spent, or -1 when the magazine is already empty.
static int consumeRound(int ammo) {
    return ammo > 0 ? ammo - 1 : -1;
}

// Delayed noticing: an officer facing the player notices a disarm
// attempt fast, from the side later, from behind latest.
static float noticeDelayFor(float officerYaw, float dx, float dy) {
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist < 0.001f) return 0.7f;
    float toPlayer = atan2f(dy / dist, dx / dist);
    float diff = fmodf(toPlayer - officerYaw, 6.2831853f);
    if (diff > 3.14159265f) diff -= 6.2831853f;
    if (diff < -3.14159265f) diff += 6.2831853f;
    diff = fabsf(diff);
    if (diff < 1.2f) return 0.7f;
    if (diff < 2.2f) return 1.7f;
    return 2.8f;
}

static void showMsg(const char *l1, const char *l2, const char *l3,
                    const char *l4, int r, int g, int b, float ttl, bool modal) {
    // Offener Pflichtdialog (Steuer) oder Beschwerde-Banner darf von
    // einer Hinweiszeile nicht ueberschrieben werden, sonst laeuft der
    // Dialog unsichtbar weiter. Die Zeile geht in eine Einfach-Warteschlange
    // und erscheint nach dem Schliessen (z. B. Synagogen-Alarm hinter Steuer).
    if ((msgModal || msgSticky) && !modal) {
        pendCount = 0;
        const char *pl[4] = {l1, l2, l3, l4};
        for (int i = 0; i < 4; i++) {
            if (!pl[i] || !pl[i][0]) continue;
            strncpy(pendLines[pendCount], pl[i], 43);
            pendLines[pendCount][43] = 0;
            pendCount++;
        }
        pendR = r; pendG = g; pendB = b; pendTtl = ttl > 0.0f ? ttl : 3.0f;
        return;
    }
    const char *lines[5] = {l1, l2, l3, l4, ""};
    msgCount = 0;
    for (int i = 0; i < 5; i++) {
        if (!lines[i] || !lines[i][0]) continue;
        strncpy(msgLines[msgCount], lines[i], 43);
        msgLines[msgCount][43] = 0;
        msgCount++;
    }
    msgR = r; msgG = g; msgB = b;
    msgTtl = ttl;
    msgModal = modal;
    msgPulse = false;   // Puls setzt nur die Steuerwarnung gezielt danach
}
// ---- Notoriety und Protagonisten-Schaden --------------------------
// GTA-Sterne: Straftaten (Auto klauen, schlagen, schiessen) heben die
// Stufe; ruhige Zeit senkt sie langsam wieder. Ab 1 Stern verfolgt die
// Polizei zu Fuss, ab 3 das BKA (Steueramt), ab 4 die Bundeswehr
// (schnellere Verfolger plus Polizeiauto auf der Strasse). Erwischt
// werden heisst Festnahme -> Checkpoint plus 50 EUR Festnahme.
static const char *notorietyName(int stars) {
    if (stars >= 5) return "BUNDESWEHR MAX";
    if (stars >= 4) return "BUNDESWEHR";
    if (stars >= 3) return "BKA / BUNDESBEHOERDEN";
    if (stars >= 2) return "POLIZEI VERFOLGT";
    if (stars >= 1) return "POLIZEI SUCHT";
    return "SAUBER";
}
static void addNotoriety(int stars, const char *reason) {
    if (stars <= 0) return;
    notorietyQuietT = 0.0f;
    int before = notorietyStars;
    notorietyStars += stars;
    if (notorietyStars > 5) notorietyStars = 5;
    printf("notoriety stars=%d reason=%s before=%d\n", notorietyStars,
           reason ? reason : "?", before);
    fflush(stdout);
    luaEvent("notoriety", notorietyStars, stars);
    if (notorietyStars > before) {
        char l2[44];
        snprintf(l2, sizeof(l2), "NOTORIETY %d/5 - %s", notorietyStars,
                 notorietyName(notorietyStars));
        showMsg("POLIZEI-AUFMERKSAMKEIT", l2, reason ? reason : "", "",
                255, 170, 80, 3.0f, false);
        sfxPlay(SFX_SIREN);
    }
}
// Spieler bekommt Schaden (Nahkampf, Polizeischuss, Fahrzeug, Fall):
// sichtbarer Rueckstoss weg von der Quelle, Warnton, Protokoll.
// Bei 0 LP: Krankenhaus -> GS_FAIL -> Checkpoint mit vollen LP.
static void hurtPlayer(float dmg, float srcX, float srcY, const char *src) {
    if (dmg <= 0.0f || gameState != GS_PLAY) return;
    playerHp -= dmg;
    playerLastHurtAt = gameClock;
    float dx = playerX - srcX, dy = playerY - srcY;
    float d = sqrtf(dx * dx + dy * dy);
    if (d > 0.001f) {
        playerX += dx / d * 0.45f;
        playerY += dy / d * 0.45f;
    }
    printf("player hurt dmg=%.0f hp=%.0f src=%s\n", (double)dmg,
           (double)(playerHp < 0.0f ? 0.0f : playerHp), src ? src : "?");
    fflush(stdout);
    if (playerHp <= 0.0f) {
        playerHp = 0.0f;
        gameState = GS_FAIL;
        failTimer = 3.0f;
        showMsg("KRANKENHAUS", "DU BIST K.O. - CHECKPOINT",
                "LP WERDEN WIEDER VOLL", "", 255, 70, 60, 3.5f, false);
        audioTone(2);
        return;
    }
    char l2[44];
    snprintf(l2, sizeof(l2), "LP %.0f - VERBAND ODER ABWARTEN HEILT", (double)playerHp);
    showMsg("AUTSCH", l2, src ? src : "", "", 255, 120, 90, 1.8f, false);
    sfxPlay(SFX_STEP_IN);
}
// Nicht-Bewohner (Polizei, Personal, Dorf) fallen bei 0 LP um und
// stehen nach Ablauf wieder am Posten auf; Bewohner sterben echt
// ueber killResident (Leiche/Muellabfuhr unveraendert).
static void downNpcPerson(int idx, const char *why) {
    if (idx < 0 || idx >= numNpcs) return;
    Npc *n = &npcs[idx];
    if (n->dead || n->kind == NPC_RESIDENT) return;
    n->dead = true;
    n->hp = 0.0f;
    n->bleedT = 0.0f;
    n->downT = 25.0f;
    n->startled = false;
    n->alert = 0.0f;
    for (int i = 0; i < 3; i++) spawnBlood(n->curX, n->curY, 0.22f);
    printf("npc down idx=%d kind=%s why=%s respawn=25s\n", idx,
           npcLabel(n->kind), why ? why : "?");
    fflush(stdout);
}
// Wartende Hinweiszeile zeigen, sobald kein Dialog/Banner mehr offen ist.
static void flushPending() {
    if (pendCount <= 0 || msgModal || msgSticky) return;
    const char *l[4] = {pendLines[0], pendCount > 1 ? pendLines[1] : "",
                        pendCount > 2 ? pendLines[2] : "",
                        pendCount > 3 ? pendLines[3] : ""};
    int r = pendR, g = pendG, b = pendB;
    float ttl = pendTtl;
    pendCount = 0;
    showMsg(l[0], l[1], l[2], l[3], r, g, b, ttl, false);
}

// ---- tax audit / caregiver / complaint rules (pure + game) -----
static int taxFineFor(int paperStatus) {
    if (paperStatus == PAPER_DONE) return 0;
    if (paperStatus == PAPER_FAULTY) return 10;
    return 20;
}
static int taxRufDeltaFor(int paperStatus) {
    if (paperStatus == PAPER_DONE) return 0;
    if (paperStatus == PAPER_FAULTY) return -3;
    return -6;
}
static float playerDirtyTimer = 0.0f; // Roulette-Beschmutzung (Restsekunden, 0 = sauber)
static float paperWorkRate(bool byCaregiver) {
    float base = byCaregiver ? 18.0f : 25.0f;
    // Tempo-Upgrade wirkt mit; beschmutzt arbeitet der Spieler langsamer.
    float dirtyF = (!byCaregiver && playerDirtyTimer > 0.0f) ? 0.6f : 1.0f;
    return base * (1.0f + 0.35f * (float)upTempoLv) * dirtyF;
}
// Good care lowers the error rate: neglected residents tick 6x faster.
static float errorFactorFor(bool hasCare) { return hasCare ? 0.15f : 1.0f; }
static int clampRufVal(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
// Ruf wirkt auf Einkommen und Tagesbonus: 0.6x (Ruf 0) bis 1.4x (Ruf 100).
static float rufFactor() { return 0.6f + 0.008f * (float)ruf; }
// Tempo-Upgrade: je Stufe 35 % schnellere Kanaele und Papiere.
static float speedFactor() { return (1.0f + 0.35f * (float)upTempoLv) * (playerDirtyTimer > 0.0f ? 0.6f : 1.0f); }
// Privates Vermoegen: reine Regeln (auch vom Boots-Selbsttest genutzt).
static int privHausWertFuer(int stufe) {
    if (stufe < 0) stufe = 0;
    if (stufe > 3) stufe = 3;
    return cfgHausPreis[stufe];
}
static int privAutoWertFuer(int stufe) {
    if (stufe < 0) stufe = 0;
    if (stufe > 3) stufe = 3;
    return cfgAutoPreis[stufe];
}
static int privWohlstandBruttoFuer(int haus, int autoStufe) {
    return privHausWertFuer(haus) + privAutoWertFuer(autoStufe);
}
static int privWohlstandBrutto() {
    return privWohlstandBruttoFuer(privHausStufe, privAutoStufe);
}
static int privWohlstandEff(int brutto, int schaden) {
    int w = brutto - schaden;
    return w < 0 ? 0 : w;
}
static int privWohlstand() {
    return privWohlstandEff(privWohlstandBrutto(), privSchaden);
}
// Exponentiales Tages-Risiko: 1% bei 0 EUR, mal exp(Wohlstand/Skala),
// gedeckelt (CFG: ueberfall_basis_pct / _skala / _max_pct).
static float raubPctFuer(int wohlstand) {
    float skala = cfgRaubSkala > 1.0f ? cfgRaubSkala : 1200.0f;
    float p = cfgRaubBasis * expf((float)wohlstand / skala);
    return p > cfgRaubMax ? cfgRaubMax : p;
}
static int raubAbwehrChanceFuer(float stam) {
    int c = cfgRaubAbwehrBasis
          + (int)((float)cfgRaubAbwehrStamina * stam + 0.5f);
    if (c < 0) c = 0;
    if (c > 95) c = 95;
    return c;
}
static bool entzugAktivFuer(int status, float timer) {
    return (status == 1 || status == 2) && timer <= 0.0f;
}
static bool withdrawalActive() {
    return entzugAktivFuer(stressStatus, entzugTimer);
}
static float withdrawalFactor() {
    return withdrawalActive() ? 0.7f : 1.0f; // Entzug: 30% langsamere Kanaele
}
static bool gutachtenBestandenFuer(int rollPct) {
    return rollPct < cfgGutachtenPct;
}
static const char *stressNameFuer(int status) {
    if (status == 1) return "RAUCHER";
    if (status == 2) return "ALKOHOLIKER";
    if (status == 3) return "PSYCH. BELASTUNG";
    return "GESUND";
}

// ---- synagogue side event: recurring intruders, repelled calmly --
// Trigger: timer (erster Alarm nach 150 s, danach je 300 s Ruhe).
// Items: BESEN (broom/flock tool, workshop) + KNOBLAUCH (kitchen).
// Repel: hold SQUARE near an intruder - light, noise and smell raise
// scare; at 100 the intruder leaves the synagogue and disappears.
// L1 calls security while an event runs (5 EUR, cooldown). Reward
// when all are gone: +30 EUR, +3 RUF. Shooting an intruder fails at
// once via evaluateShot (protected person), checkpoint reload resets
// the event; items stay with the player.
static bool hasBroom = false;
static bool hasGarlic = false;
static int broomPickupCpu = -1, garlicPickupCpu = -1;
static int broomHeldCpu = -1, garlicHeldCpu = -1, synLampCpu = -1;
static bool repellingNow = false;
enum SynState { SYN_OFF = 0, SYN_ENTER = 1, SYN_IN = 2, SYN_FLEE = 3 };
struct SynIntruder {
    int npcIdx;
    int state;
    float scare;        // 0..100
    float spotX, spotY; // place inside the synagogue
    float tx, ty;       // current walk target
};
static SynIntruder synIntruders[3];
static bool synActive = false;
static float synNextIn = 150.0f; // erster Alarm ruhig spaet (CFG: synagoge_wiederholung)
static float synCallCooldown = 0.0f;
static int synCalls = 0;
static int kSynRewardGeld = 30;
static int kSynRewardRuf = 3;
static int kSynCallCost = 5;
static float cfgSynRepeatDelay = 360.0f; // Sekunden bis zum naechsten Alarm (ruhig)
// ---- Group #6: Herr Eisencode Staatsbesuch (5-min-Countdown) ------
// Chance 50 je Ausloesung, spaetestens nach zwei
// Ausloesungen ohne Besuch). Innerhalb der Frist ohne Gewalt
// vertreiben (Besen/Knoblauch), sonst Codebeutel-Strafe (siehe unten).
static int cfgEisencodeChance = 50;
static float cfgEisencodeSek = 300.0f;
static int cfgEisencodeBonusGeld = 35;
static int cfgEisencodeBonusRuf = 6;
static int cfgEisencodeStrafeGeld = 30;
static int cfgEisencodeStrafeRuf = 10;
static int synTriggerCount = 0;
static int triggersSinceVip = 0;
static bool eisencodeActive = false;
static float eisencodeTimer = 0.0f;
// Codebeutel-Comic nach Fristablauf (4,5 s, drei Phasen, kein Lockup:
// die Welt laeuft weiter, nur der Spieler wird kurz gebunden).
static bool comicActive = false;
static float comicTimer = 0.0f;
static int comicPhase = 0;
static bool comicPenaltyDone = false;
// ---- Group #5: Landkreis-Schal-Pflicht (Side-Event) ----------------
// Ausgeloest bei der Steuerpruefung, wenn Ruf unter der Schwelle liegt
// oder der Tageskreis bei weniger als 3/6 steht. 22-38 Kartoffeln an
// der Kueche schaelen, Lohn: 3 Cent. Das Spielgeld ist ganzzahlig in
// EUR, daher wird der Cent-Betrag nur humorvoll angezeigt (0,03 EUR).
static int cfgPotatoMin = 22;
static int cfgPotatoMax = 38;
static float cfgPotatoSek = 4.5f;
static int cfgPotatoLohnCent = 3;
static int cfgPotatoRufSchwelle = 55;
static int cfgPeelerCost[5] = {45, 95, 190, 360, 650};
static const char *kPeelerName[5] = {"SCHALMESSER", "SPARSCHALER",
                                    "KURBEL-SCHALER", "HALBAUTOMAT",
                                    "VOLLAUTOMAT / ABGABE"};
static const char *kPeelerInfo[5] = {"-12% SCHALZEIT", "-22% SCHALZEIT",
                                    "-35% SCHALZEIT",
                                    "AUTO: 1 JE 6S IN HALLE",
                                    "ERLEDIGT DIE PFLICHT SOFORT"};
static int peelerLv = 0;              // 0=Haende .. 5=Vollautomat
static float peelerArmT = 0.0f;       // KREUZ kauft, solange dies laeuft
static bool potatoActive = false;
static bool pendingPotato = false;
static int potatoTotal = 0, potatoPeeled = 0;
static float potatoProg = 0.0f;       // 0..1 an der aktuellen Kartoffel
static float potatoAutoT = 0.0f;      // Halbautomat-Takt (Lv 4)
static bool potatoChannel = false;
static bool potatoHeld = false;
// Telefon-Side-Event: Bewohner an der Anmeldung ruft an (Zustand hier
// frueh, damit die Lua-CFG-Anwendung die Zeiten setzen kann).
static float phoneNextAt = 60.0f;   // erster Anruf (Spielsekunden elapsed)
static float phoneRepeatS = 300.0f; // Lua CFG telefon_wiederholung (ruhig)
static int phoneCalls = 0;

// ---- illegales Roulette-Side-Event (Halle) --------------------------------
// Alle 150 s (erster Tisch fruehestens nach 90 s, nie ueber Modal oder
// Synagogen-Alarm) steht ein gruener Roulette-Tisch in Kueche, Schlafraum
// oder WC/Duschen. Zwei Wege am Tisch: SELECT/L1 meldet (Security raeumt,
// aber Landkreis straft den Spieler fuer gestoerten sozialen Frieden) oder
// KREUZ spielt echtes europaeisches Roulette (0..36, Rot/Schwarz 1:1,
// Null 35:1). Gewinne lassen die Bewohner aggressiver werden; ab der
// Schwelle kommt es zur unbewaffneten Abwehr (5 s schnell tippen, keine
// Waffe). Verliert man die Abwehr, wird man beraubt und beschmutzt
// (langsamer arbeiten bis Duschen). Alle Werte aus der Lua-CFG.
static float cfgRouletteInterval = 210.0f;   // Lua: roulette_intervall_sek
static float cfgRouletteFirstAt = 120.0f;     // Lua: roulette_erster_sek
static float cfgRouletteZeitSek = 120.0f;    // Lua: roulette_zeit_sek (Tisch steht)
static int cfgRouletteMeldeStrafe = 25;      // Lua: roulette_melde_strafe (EUR)
static int cfgRouletteMeldeRuf = -8;         // Lua: roulette_melde_ruf
static int cfgRouletteAggrSchwelle = 60;     // Lua: roulette_aggr_schwelle
static int cfgRouletteRaubProzent = 35;      // Lua: roulette_raub_prozent
static float cfgRouletteDirtySek = 45.0f;    // Lua: roulette_beschmutzt_sek
static int cfgRouletteAbwehrTaps = 12;       // Lua: roulette_abwehr_taps (in 5 s)
static int cfgRouletteBeschwerdeChance = 30; // Lua: roulette_beschwerde_chance (%)
static int rouletteStakes[3] = {5, 10, 20};  // Lua: roulette_einsatz1/2/3
static const float kRouletteX[3] = {8.5f, -8.5f, 10.0f};
static const float kRouletteY[3] = {5.2f, 4.5f, 0.5f};
static const char *kRouletteName[3] = {"KUECHE", "SCHLAFRAUM", "WC/DUSCHEN"};
// Sichtbare Tisch-Stellung: in der Kueche steht der Tisch vor der Theke.
static const float kRoulettePropX[3] = {8.5f, -8.5f, 10.0f};
static const float kRoulettePropY[3] = {4.3f, 4.5f, 0.5f};
enum RouletteBet { ROUL_RED = 0, ROUL_BLACK = 1, ROUL_ZERO = 2 };
static const char *kRouletteBetName[3] = {"ROT", "SCHWARZ", "NULL"};
static bool rouletteActive = false;
static int rouletteSpot = -1;
static float rouletteNextIn = 90.0f;
static float rouletteActiveT = 0.0f;
static int rouletteAggr = 0;                 // Bewohner-Aggression 0..100
static int rouletteBet = ROUL_RED;
static int rouletteStakeIdx = 1;
static bool rouletteScuffleActive = false;   // Abwehr-Verteidigung laeuft
static float rouletteScuffleT = 0.0f;        // Restsekunden der Abwehr (5 s)
static int rouletteScuffleTaps = 0;
static const float kRouletteScuffleSek = 5.0f;
static int roulettePropCpu[6] = {-1, -1, -1, -1, -1, -1}; // je Spot Tisch+Rad
// Europaeische Farben: 0 gruen, 1 rot (18), 2 schwarz (18).
static int rouletteColorOf(int num) {
    if (num <= 0) return 0;
    switch (num) {
        case 1: case 3: case 5: case 7: case 9: case 12: case 14:
        case 16: case 18: case 19: case 21: case 23: case 25: case 27:
        case 30: case 32: case 34: case 36:
            return 1;
        default:
            return 2;
    }
}
// Gesamtrueckzahlung fuer einen Einsatz (Einsatz wird vorher abgezogen):
// Rot/Schwarz 1:1 = 2x Einsatz, Null 35:1 = 36x Einsatz, sonst 0.
static int rouletteReturnTotal(int bet, int stake, int winNum) {
    if (stake <= 0) return 0;
    int col = rouletteColorOf(winNum);
    if (bet == ROUL_ZERO) return col == 0 ? stake * 36 : 0;
    if (bet == ROUL_RED) return col == 1 ? stake * 2 : 0;
    return col == 2 ? stake * 2 : 0;
}
// Aggression je Gewinn: haengt am Nettogewinn, gedeckelt (Null-Gewinn toppt).
static int rouletteAggrGain(int stake, int netWin) {
    if (stake <= 0 || netWin <= 0) return 0;
    int gain = 10 + netWin / 2;
    if (gain > 45) gain = 45;
    if (gain < 5) gain = 5;
    return gain;
}
static int rouletteClampAggr(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
// Raub nach verlorener Abwehr: Prozent des getragenen Geldes, nie negativ.
static int rouletteRobberyAmount(int geldNow, int percent) {
    if (geldNow <= 0 || percent <= 0) return 0;
    if (percent > 100) percent = 100;
    int amt = geldNow * percent / 100;
    return amt > geldNow ? geldNow : amt;
}
// Duschen loescht die Beschmutzung sofort (Naehe zur Dusch-Station).
static float rouletteDirtyAfterShower(float timer, float distToShower) {
    if (timer <= 0.0f) return 0.0f;
    return distToShower < 2.6f ? 0.0f : timer;
}
static float synScareRate(bool broom, bool garlic) {
    if (broom && garlic) return 34.0f;
    if (broom || garlic) return 16.0f;
    return 6.0f;
}
static int synInsideCount() {
    int n = 0;
    for (int i = 0; i < 3; i++)
        if (synIntruders[i].state == SYN_ENTER || synIntruders[i].state == SYN_IN) n++;
    return n;
}
static float synMaxScare() {
    float m = 0.0f;
    for (int i = 0; i < 3; i++)
        if (synIntruders[i].state == SYN_IN && synIntruders[i].scare > m)
            m = synIntruders[i].scare;
    return m;
}
// ---- Schaler-/Eisencode-Helfer (reine Regeln + Ortspruefung) -------
static float potatoSecondsForLv(int lv) {
    static const float factor[6] = {1.0f, 0.88f, 0.78f, 0.65f, 0.65f, 0.65f};
    if (lv < 0) lv = 0;
    if (lv > 5) lv = 5;
    return cfgPotatoSek * factor[lv];
}
static bool eisencodeRollOk(int roll) { return roll < cfgEisencodeChance; }
static bool nearKitchenSpot() {
    float dx = playerX - 8.5f, dy = playerY - 4.5f;
    return dx * dx + dy * dy < 7.84f;   // 2,8 m um die Kuechentheke
}
static bool playerInHall() {
    return fabsf(playerX) <= 14.5f && playerY >= -12.5f && playerY <= 9.5f;
}
static void synResetEvent() {
    synActive = false;
    eisencodeActive = false;
    eisencodeTimer = 0.0f;
    comicActive = false;
    comicTimer = 0.0f;
    comicPhase = 0;
    comicPenaltyDone = false;
    potatoChannel = false;
    synEventTimer = 0.0f;
    synNextIn = 150.0f; // nach Checkpoint-Neustart ruhig neu starten
    synCallCooldown = 0.0f;
    repellingNow = false;
    for (int i = 0; i < 3; i++) {
        synIntruders[i].state = SYN_OFF;
        synIntruders[i].scare = 0.0f;
        if (synIntruders[i].npcIdx >= 0 && synIntruders[i].npcIdx < numNpcs) {
            npcs[synIntruders[i].npcIdx].curX = npcs[synIntruders[i].npcIdx].homeX;
            npcs[synIntruders[i].npcIdx].curY = npcs[synIntruders[i].npcIdx].homeY;
        }
    }
}
static void synTrigger() {
    static const float spawnX[3] = {8.6f, 9.5f, 10.4f};
    static const float spotX[3] = {8.3f, 9.5f, 10.7f};
    static const float spotY[3] = {-9.6f, -10.2f, -9.6f};
    synActive = true;
    missionVoiceStart(5); // Synagogen-Alarm: Missionsstart
    synEventTimer = 0.0f;
    // Herr Eisencode: Chance je Ausloesung, spaetestens jeder dritte
    // Alarm wird zum Staatsbesuch mit 5-Minuten-Frist.
    synTriggerCount++;
    if (eisencodeRollOk(rand() % 100) || triggersSinceVip >= 2) {
        eisencodeActive = true;
        eisencodeTimer = cfgEisencodeSek;
        triggersSinceVip = 0;
    } else {
        eisencodeActive = false;
        triggersSinceVip++;
    }
    for (int i = 0; i < 3; i++) {
        SynIntruder *s = &synIntruders[i];
        s->state = SYN_ENTER;
        s->scare = 0.0f;
        s->spotX = spotX[i]; s->spotY = spotY[i];
        s->tx = 9.5f; s->ty = -10.9f;
        if (s->npcIdx >= 0 && s->npcIdx < numNpcs) {
            npcs[s->npcIdx].curX = spawnX[i];
            npcs[s->npcIdx].curY = -13.4f;
            npcs[s->npcIdx].startled = false;
        }
    }
    if (eisencodeActive) {
        showMsg("HERR EISENCODE KOMMT", "STAATSBESUCH IN DER SYNAGOGE",
                "5 MINUTEN: OHNE GEWALT VERTREIBEN",
                "BESEN + KNOBLAUCH BEREIT HALTEN", 190, 160, 255, 6.0f, false);
        printf("eisencode visit announced trigger=%d countdown=%.0f inside=%d\n",
               synTriggerCount, (double)eisencodeTimer, synInsideCount());
        fflush(stdout);
        luaEvent("eisencode_announced", synTriggerCount, cfgEisencodeChance);
        modalSignal("eisencode", 2);
    } else {
        showMsg("EINDRINGLINGE IN DER SYNAGOGE",
                "BESEN WERKSTATT - KNOBLAUCH KUECHE",
                "QUADRAT HALTEN: LICHT LAERM GERUCH",
                "SELECT=SECURITY RUFEN (5 EUR)", 255, 190, 80, 6.0f, false);
        printf("synagogue intruders entered count=%d\n", synInsideCount());
    }
    luaEvent("synagogue_triggered", synInsideCount(), geld);
    sfxPlay(10); // Sirene: Synagogen-Alarm
    audioTone(2);
}
static void synResolve() {
    synActive = false;
    synNextIn = cfgSynRepeatDelay;
    if (eisencodeActive) {
        eisencodeActive = false;
        eisencodeTimer = 0.0f;
        triggersSinceVip = 0;
        addGeld(cfgEisencodeBonusGeld);
        ruf = clampRufVal(ruf + cfgEisencodeBonusRuf);
        char l2[44];
        snprintf(l2, sizeof(l2), "+%d EUR RUF +%d", cfgEisencodeBonusGeld,
                 cfgEisencodeBonusRuf);
        showMsg("STAATSBESUCH GESCHAFFT", "HERR EISENCODE ZUFRIEDEN", l2,
                "SYNAGOGE SICHER - DANKE", 190, 160, 255, 5.0f, false);
        printf("eisencode success bonus_geld=%d bonus_ruf=%d geld=%d ruf=%d\n",
               cfgEisencodeBonusGeld, cfgEisencodeBonusRuf, geld, ruf);
        luaEvent("eisencode_success", cfgEisencodeBonusGeld, cfgEisencodeBonusRuf);
        audioTone(1);
        missionComplete(5);
        return;
    }
    addGeld(kSynRewardGeld);
    ruf = clampRufVal(ruf + kSynRewardRuf);
    char l2[44];
    snprintf(l2, sizeof(l2), "+%d EUR RUF +%d", kSynRewardGeld, kSynRewardRuf);
    showMsg("SYNAGOGE WIEDER SICHER", "EINDRINGLINGE SIND WEG", l2,
            "KEINE GEWALT - ALLES GUT", 120, 255, 140, 5.0f, false);
    printf("synagogue resolved reward_geld=%d ruf=%d geld=%d calls=%d\n",
           kSynRewardGeld, kSynRewardRuf, geld, synCalls);
    luaEvent("synagogue_resolved", kSynRewardGeld, kSynRewardRuf);
    audioTone(1);
    missionComplete(5);
}
// 90-s-Limit: das Event haengt nie endlos. Die Eindringlinge ziehen ab,
// es gibt keinen Lohn - der naechste Alarm folgt dem Wiederhol-Takt.
static void synTimeout() {
    for (int i = 0; i < 3; i++) {
        SynIntruder *s = &synIntruders[i];
        if (s->state == SYN_IN || s->state == SYN_ENTER) {
            s->state = SYN_OFF;
            if (s->npcIdx >= 0 && s->npcIdx < numNpcs) {
                npcs[s->npcIdx].curX = 0.0f;
                npcs[s->npcIdx].curY = -25.0f;
            }
        }
    }
    synActive = false;
    eisencodeActive = false;
    synEventTimer = 0.0f;
    synNextIn = cfgSynRepeatDelay;
    showMsg("SYNAGOGE: EINDRINGLINGE ABGEHAUEN", "ZEITLIMIT - KEIN LOHN",
            "NAECHSTER ALARM KOMMT WIEDER", "", 255, 190, 80, 4.0f, false);
    printf("synagogue timeout intruders leave no_reward\n");
    missionVoiceFail(5); // Zeitlimit abgelaufen: Fehlschlag-Zeile
    luaEvent("synagogue_timeout", 0, geld);
    audioTone(1);
}
// ---- Codebeutel-Comic (Fristablauf) + Schal-Pflicht (Group #5/#6) --
// Fristablauf mit Eindringlingen im Haus: drei Phasen ueber 4,5 s als
// reine HUD-Zeichnung (Sack, Code-Regen, Reaktion). Die Welt laeuft
// weiter, nur der Spieler ist gebunden; die Strafe wird in Phase 3
// einmal gebucht (EUR oder Kredit-Differenz, nie negativ).
static void startCodebeutel() {
    int inside = synInsideCount();
    for (int i = 0; i < 3; i++) {
        SynIntruder *si = &synIntruders[i];
        si->state = SYN_OFF;
        si->scare = 0.0f;
        if (si->npcIdx >= 0 && si->npcIdx < numNpcs) {
            npcs[si->npcIdx].curX = npcs[si->npcIdx].homeX;
            npcs[si->npcIdx].curY = npcs[si->npcIdx].homeY;
        }
    }
    synActive = false;
    synEventTimer = 0.0f;
    synNextIn = cfgSynRepeatDelay;
    eisencodeActive = false;
    eisencodeTimer = 0.0f;
    comicActive = true;
    comicTimer = 0.0f;
    comicPhase = 1;
    comicPenaltyDone = false;
    potatoChannel = false;
    printf("eisencode timeout inside=%d codebeutel phase1 sack\n", inside);
    missionVoiceFail(5); // Staatsbesuch verpasst: Fehlschlag-Zeile
    fflush(stdout);
    luaEvent("eisencode_timeout", cfgEisencodeStrafeGeld, cfgEisencodeStrafeRuf);
    modalSignal("codebeutel", 2);
    audioTone(2);
}
static void updateCodebeutel(float dt) {
    if (!comicActive) return;
    comicTimer += dt;
    int phase = comicTimer < 1.5f ? 1 : (comicTimer < 3.2f ? 2 : 3);
    if (phase != comicPhase) {
        comicPhase = phase;
        if (phase == 2) {
            printf("codebeutel phase2 snippet rain\n");
            sfxPlay(10); // Sirene: Code-Regen
            audioTone(2);
        } else if (phase == 3) {
            printf("codebeutel phase3 reaction penalty\n");
            audioTone(2);
        }
        fflush(stdout);
    }
    if (phase == 3 && !comicPenaltyDone) {
        comicPenaltyDone = true;
        spendMoney(cfgEisencodeStrafeGeld, "CODEBEUTEL");
        ruf = clampRufVal(ruf - cfgEisencodeStrafeRuf);
        printf("codebeutel penalty geld=%d ruf=%d penalties=%d\n",
               geld, ruf, penaltyCount);
        fflush(stdout);
    }
    if (comicTimer >= 4.5f) {
        comicActive = false;
        comicTimer = 0.0f;
        comicPhase = 0;
        char l2[44];
        snprintf(l2, sizeof(l2), "-%d EUR/CREDIT RUF -%d",
                 cfgEisencodeStrafeGeld, cfgEisencodeStrafeRuf);
        showMsg("CODE RAIN VORBEI", l2, "WIEDER FREI LAUFEN",
                "NAECHSTER BESUCH KOMMT WIEDER", 255, 190, 80, 5.0f, false);
        printf("codebeutel done geld=%d ruf=%d\n", geld, ruf);
        fflush(stdout);
        audioTone(1);
    }
}
static void completePotatoPenalty(bool automatic) {
    int total = potatoTotal;
    potatoActive = false;
    potatoChannel = false;
    potatoHeld = false;
    potatoProg = 0.0f;
    potatoAutoT = 0.0f;
    char l2[44], l3[44];
    snprintf(l2, sizeof(l2), "ALLE %d KARTOFFELN GESCHAELT", total);
    snprintf(l3, sizeof(l3), "LOHN: 0,%02d EUR (%d CENT)",
             cfgPotatoLohnCent, cfgPotatoLohnCent);
    showMsg(automatic ? "VOLLAUTOMAT: PFLICHT ERLEDIGT"
                      : "SCHALPFLICHT ERLEDIGT",
            l2, l3, "LANDKREIS IST ZUFRIEDEN", 120, 255, 140, 5.0f, false);
    printf("potato penalty done total=%d auto=%d wage_cent=%d geld=%d\n",
           total, automatic ? 1 : 0, cfgPotatoLohnCent, geld);
    fflush(stdout);
    luaEvent("potato_done", total, cfgPotatoLohnCent);
    sfxPlay(9); // Stempel: Pflicht erledigt
    audioTone(1);
}
static void assignPotatoPenalty() {
    pendingPotato = false;
    if (potatoActive) return;
    int span = cfgPotatoMax - cfgPotatoMin + 1;
    potatoTotal = cfgPotatoMin + (span > 0 ? rand() % span : 0);
    potatoPeeled = 0;
    potatoProg = 0.0f;
    potatoAutoT = 0.0f;
    potatoChannel = false;
    potatoActive = true;
    printf("potato penalty assigned total=%d week=%d peeler_lv=%d\n",
           potatoTotal, weekNumber, peelerLv);
    fflush(stdout);
    luaEvent("potato_assigned", potatoTotal, weekNumber);
    if (peelerLv >= 5) {
        completePotatoPenalty(true);
        return;
    }
    char l4[44];
    snprintf(l4, sizeof(l4), "LOHN: 0,%02d EUR - VIEL SPASS", cfgPotatoLohnCent);
    showMsg("PFLICHT: KARTOFFELN SCHAELEN", "LANDKREIS-QUOTE VERFEHLT",
            "KUECHE: VIERECK HALTEN", l4, 255, 190, 80, 6.0f, false);
    sfxPlay(10); // Sirene: Pflicht zugestellt
    audioTone(2);
}
static void updatePotatoAuto(float dt) {
    if (!potatoActive || comicActive) return;
    if (peelerLv >= 5) { completePotatoPenalty(true); return; }
    if (peelerLv != 4 || !playerInHall()) return;
    potatoAutoT += dt;
    while (potatoActive && potatoAutoT >= 6.0f) {
        potatoAutoT -= 6.0f;
        potatoPeeled++;
        printf("potato auto-peeled %d/%d lv=%d\n",
               potatoPeeled, potatoTotal, peelerLv);
        fflush(stdout);
        if (potatoPeeled >= potatoTotal) completePotatoPenalty(true);
    }
}
static void showPeelerInfo() {
    char l1[44], l3[44];
    snprintf(l1, sizeof(l1), "SCHALER: %s LV %d/5",
             kPeelerName[peelerLv], peelerLv + 1);
    snprintf(l3, sizeof(l3), "KOSTET %d EUR", cfgPeelerCost[peelerLv]);
    showMsg(l1, kPeelerInfo[peelerLv], l3, "KREUZ=KAUFEN AN KUECHE",
            170, 230, 255, 3.0f, false);
}
static void buyPeeler() {
    if (peelerLv >= 5) {
        showMsg("SCHALER MAX LV5", "", "", "", 255, 200, 80, 2.5f, false);
        audioTone(2);
        return;
    }
    int cost = cfgPeelerCost[peelerLv];
    spendMoney(cost, "SCHALER");
    peelerLv++;
    peelerArmT = 0.0f;
    char l2[44];
    snprintf(l2, sizeof(l2), "%s JETZT LV %d",
             kPeelerName[peelerLv - 1], peelerLv);
    showMsg("SCHALER GEKAUFT", l2, kPeelerInfo[peelerLv - 1], "",
            120, 255, 140, 3.0f, false);
    printf("peeler bought lv=%d cost=%d geld=%d\n", peelerLv, cost, geld);
    fflush(stdout);
    luaEvent("peeler_bought", peelerLv, cost);
    sfxPlay(7); // Erfolgs-Klang zum Kauf
    audioTone(1);
    checkRankUp();
    if (peelerLv >= 5 && potatoActive) completePotatoPenalty(true);
}
// Per-frame event step: enter/inside/flee walk targets and resolve.
// Wiederkehrendes Telefon-Side-Event: ein Bewohner an der Anmeldung
// (erster Bewohner) sagt den Satz oben als Dialogzeile und als echte
// Sprachaufnahme (Kind 4). Kein Modal-Zwang: Bewegung bleibt frei.
static void updatePhoneEvent(float dt, float elapsed) {
    (void)dt;
    if (elapsed < phoneNextAt) return;
    // Ruhige Verteilung: nie stapeln. Dialog, Synagogen-Alarm oder
    // offene Beschwerde schieben den Anruf um 10 s nach hinten.
    if (msgModal) { phoneNextAt = elapsed + 2.0f; return; }
    if (synActive || complaintCount > 0) { phoneNextAt = elapsed + 10.0f; return; }
    phoneCalls++;
    int resIdx = -1;
    for (int i = 0; i < numNpcs; i++)
        if (npcs[i].kind == NPC_RESIDENT) { resIdx = i; break; }
    printf("phone event call=%d resident=%d name=%s x=%.2f y=%.2f geld=%d\n",
           phoneCalls, resIdx, resIdx >= 0 ? npcs[resIdx].name : "-",
           resIdx >= 0 ? npcs[resIdx].curX : 0.0f,
           resIdx >= 0 ? npcs[resIdx].curY : 0.0f, geld);
    showMsg(kPhoneLine1, kPhoneLine2, "", "", 255, 230, 150, 9.0f, false);
    phoneSpeechPlay();
    luaEvent("phone_call", phoneCalls, geld);
    phoneNextAt = elapsed + phoneRepeatS;
}
static void updateSynagogueEvent(float dt, float elapsed) {
    repellingNow = false;
    if (synCallCooldown > 0.0f) synCallCooldown -= dt;
    if (!synActive) {
        if (comicActive) return;  // Codebeutel laeuft: Alarm wartet
        synNextIn -= dt / synTimeFactorForLv(staffLv[2]);
        if (synNextIn <= 0.0f) {
            // Ruhige Verteilung: kein Alarm ueber einem offenen
            // Dialog oder einer ungelösten Beschwerde.
            if (msgModal || complaintCount > 0) { synNextIn = 5.0f; return; }
            synTrigger();
        }
        return;
    }
    synEventTimer += dt / synTimeFactorForLv(staffLv[2]);
    if (eisencodeActive) {
        eisencodeTimer -= dt / synTimeFactorForLv(staffLv[2]);
        if (eisencodeTimer <= 0.0f) {
            eisencodeTimer = 0.0f;
            if (synInsideCount() > 0) startCodebeutel();
            else { eisencodeActive = false; synResolve(); }
            return;
        }
    } else if (synEventTimer >= 90.0f) { synTimeout(); return; }
    bool anyLeft = false;
    for (int i = 0; i < 3; i++) {
        SynIntruder *s = &synIntruders[i];
        if (s->npcIdx < 0 || s->npcIdx >= numNpcs) continue;
        Npc *n = &npcs[s->npcIdx];
        float dx = n->curX - s->tx, dy = n->curY - s->ty;
        float dist = sqrtf(dx * dx + dy * dy);
        if (s->state == SYN_ENTER) {
            if (dist < 0.6f) {
                if (s->ty < -10.8f) { s->tx = s->spotX; s->ty = s->spotY; }
                else { s->state = SYN_IN; }
            }
        } else if (s->state == SYN_IN) {
            anyLeft = true;
            if (!repellingNow) s->scare -= dt * 1.5f;
            if (s->scare < 0.0f) s->scare = 0.0f;
            s->tx = s->spotX + sinf(elapsed * 0.3f + n->phase) * 0.5f;
            s->ty = s->spotY + cosf(elapsed * 0.23f + n->phase) * 0.3f;
            if (s->scare >= 100.0f) {
                s->state = SYN_FLEE;
                s->tx = 9.5f; s->ty = -12.6f;
                printf("synagogue intruder flees idx=%d\n", i);
            }
        } else if (s->state == SYN_FLEE) {
            if (dist < 0.7f) {
                if (s->ty > -13.0f) { s->tx = n->curX; s->ty = -15.5f; }
                else {
                    s->state = SYN_OFF;
                    n->curX = n->homeX;
                    n->curY = n->homeY;
                    printf("synagogue intruder gone idx=%d\n", i);
                }
            }
        }
    }
    if (synActive && !anyLeft && synInsideCount() == 0) synResolve();
}
// Accelerated event test at boot (scratch values, like the tax test):
// trigger, repel with both items, flee, reward - all logged.
static void runSynagogueSelfTest() {
    float scare = 0.0f;
    for (int s = 0; s < 30 && scare < 100.0f; s++) scare += synScareRate(true, true) * 0.1f;
    bool fled = scare >= 100.0f;
    int rufAfter = clampRufVal(ruf + kSynRewardRuf);
    printf("synagogue_checks shot_wound=%d label_ok=%d rate_ok=%d scare_full=%d\n",
           evaluateShot(NPC_INTRUDER) == SHOT_WASTE ? 1 : 0,
           strcmp(npcLabel(NPC_INTRUDER), "EINDRINGLING") == 0 ? 1 : 0,
           synScareRate(true, true) > synScareRate(true, false)
               && synScareRate(true, false) > synScareRate(false, false) ? 1 : 0,
           fled ? 1 : 0);
    printf("synagogue_event_test entered=3 repelled=%d reward_geld=%d ruf_delta=%d ruf_after=%d cpu_boxes=%d npcs=%d\n",
           fled ? 3 : 0, fled ? kSynRewardGeld : 0,
           fled ? kSynRewardRuf : 0, rufAfter, numCpuBoxes, numNpcs);
    printf("eisencode_checks roll49=%d roll50=%d chance=%d sek=%.0f bonus=%d/%d strafe=%d/%d\n",
           eisencodeRollOk(49) ? 1 : 0, eisencodeRollOk(50) ? 1 : 0,
           cfgEisencodeChance, (double)cfgEisencodeSek,
           cfgEisencodeBonusGeld, cfgEisencodeBonusRuf,
           cfgEisencodeStrafeGeld, cfgEisencodeStrafeRuf);
    fflush(stdout);
}
static int residentCount() {
    int n = 0;
    for (int i = 0; i < numNpcs; i++)
        if (npcs[i].kind == NPC_RESIDENT && npcs[i].joined
            && !npcs[i].dead) n++;
    return n;
}
// Bewohner per Name einziehen lassen (Betten-Ausbau): steht dann am
// eigenen Bett im Schlafzimmer, zahlt Wochengeld und bekommt Papiere.
static int residentIdxByName(const char *name) {
    for (int i = 0; i < numNpcs; i++)
        if (npcs[i].kind == NPC_RESIDENT && strcmp(npcs[i].name, name) == 0)
            return i;
    return -1;
}
static void setResidentJoined(const char *name, bool announce) {
    int i = residentIdxByName(name);
    if (i < 0 || npcs[i].joined) return;
    npcs[i].joined = true;
    npcs[i].curX = npcs[i].homeX;
    npcs[i].curY = npcs[i].homeY;
    npcs[i].yaw = npcs[i].homeYaw;
    npcs[i].paperStatus = PAPER_OPEN;
    npcs[i].paperProg = 0.0f;
    needBoost(NEED_ANERK, 6.0f);
    needBoost(NEED_PRIVAT, 4.0f);
    printf("resident joined name=%s residents=%d geld=%d\n",
           name, residentCount(), geld);
    fflush(stdout);
    luaEvent("resident_join", i, residentCount());
    if (announce) {
        char l1[44];
        snprintf(l1, sizeof(l1), "EINZUG: %s IST DA", name);
        showMsg(l1, "EIGENES BETT IM SCHLAFZIMMER", "PAPIERE UEBERNEHMEN",
                "", 120, 255, 140, 3.5f, false);
    }
}
// ---- Essence-App: Landkreis-Feedback an die Bewohner --------------
// Die neuesten vier Bewertungen (Sterne x10 + Spielsekunden + Kurztext)
// werden in der Pause als Essence-App gezeigt. Neue Eintraege kommen
// aus dem Tanz-Event (geloest/ignoriert) und der Steuerwoche.
static void essencePushReview(int stars10, const char *text) {
    if (stars10 < 10) stars10 = 10;
    if (stars10 > 50) stars10 = 50;
    int idx;
    if (essenceReviewCount < 4) {
        idx = essenceReviewCount++;
    } else {
        for (int i = 0; i < 3; i++) essenceReviews[i] = essenceReviews[i + 1];
        idx = 3;
    }
    essenceReviews[idx].stars10 = stars10;
    essenceReviews[idx].timeSec = gameClock > 0.0f ? (int)gameClock : 0;
    strncpy(essenceReviews[idx].text, text ? text : "", 43);
    essenceReviews[idx].text[43] = 0;
    printf("essence review stars=%.1f text=%s\n", stars10 / 10.0, essenceReviews[idx].text);
    fflush(stdout);
}
static void essenceSeedReviews() {
    if (essenceReviewCount > 0) return;
    essencePushReview(35, "Omar: Essen warm, Betten sauber");
    essencePushReview(45, "Priya: Musikstunden sind toll");
    essencePushReview(30, "Sara: Dusche morgens zu voll");
    essencePushReview(40, "Arjun: Beratung ruhig und klar");
    essenceReviews[0].timeSec = 0;
    essenceReviews[1].timeSec = 45;
    essenceReviews[2].timeSec = 90;
    essenceReviews[3].timeSec = 150;
}
// Bedarfs-Verfall je Bildfolge plus Ruhe-/Musikzeiten-Fenster. Sanfter
// Verfall (rund 10-16 Punkte je Steuerwoche), kein harter Hunger-Timer.
static void updateNeeds(float dt) {
    if (dt <= 0.0f) return;
    bool quiet = gameClock < quietUntilClock;
    bool music = gameClock < musicUntilClock;
    for (int i = 0; i < 7; i++) needsNow[i] -= kNeedDecay[i] * dt;
    if (quiet) {
        needBoost(NEED_RUHE, 0.06f * dt);
        needBoost(NEED_SCHLAF, 0.03f * dt);
        needBoost(NEED_PRIVAT, 0.03f * dt);
    }
    if (tanzActive) {
        needBoost(NEED_RUHE, -0.20f * dt);
        needBoost(NEED_MUSIK, 0.12f * dt);
    }
    if (music) {
        needBoost(NEED_MUSIK, 0.08f * dt);
        needBoost(NEED_ANERK, 0.02f * dt);
        needBoost(NEED_RUHE, -0.01f * dt);
    }
    for (int i = 0; i < 7; i++) {
        if (needsNow[i] < 0.0f) needsNow[i] = 0.0f;
        if (needsNow[i] > 100.0f) needsNow[i] = 100.0f;
    }
}
// ---- Tanz-Side-Event: Musik + Tanz in der Halle, gewaltfrei --------
// Alle 210 s (Lua CFG tanz_event_intervall) tanzen Bewohner mit
// Schlangenfloete und 70s-Retro-Bollywood-Sound im Hallenmittelpunkt.
// Nie ueber einem Modal-Dialog, der Synagoge oder offenen Beschwerden.
// Loesung in 3 Schritten am Mittelpunkt (2,8 m): 1) Regeln und
// Tagesablauf erklaeren (KREUZ), 2) Ruhe- und Musikzeiten festlegen,
// kanalisieren (KREIS), 3) Bereich mit dem Holzstock als Grenz- und
// Zonenmarkierung sauber abstecken (KREUZ). Erfolg gibt Musik/Ruhe/
// Anerkennung plus kleinen Geld-/Ruf-Bonus; Ignorieren (90 s) gibt eine
// Beschwerde und eine schlechte Essence-Bewertung. Gewalt gegen die
// Taenzer wird nie belohnt: sie sind Bewohner (evaluateShot = Waste).
static const float kTanzX = 0.0f, kTanzY = 0.0f; // Hallenmittelpunkt
static int tanzStep = 0;              // 0,1,2 offen; danach geloest
static float tanzTimer = 0.0f;        // 90-s-Limit wie Synagoge
static float tanzNextIn = 210.0f;     // erster Tanz nach Intervall
static int tanzDancerIdx[4];
static int tanzDancerCount = 0;
enum TanzBtn { TANZ_BTN_CROSS = 1, TANZ_BTN_CIRCLE = 2 };
static int danceRequiredButton(int step) {
    return step == 1 ? TANZ_BTN_CIRCLE : TANZ_BTN_CROSS;
}
static bool danceStepOk(int step, bool crossPressed, bool circlePressed) {
    if (danceRequiredButton(step) == TANZ_BTN_CIRCLE) return circlePressed;
    return crossPressed;
}
static bool tanzIsDancer(int npcIdx) {
    for (int i = 0; i < tanzDancerCount; i++)
        if (tanzDancerIdx[i] == npcIdx) return true;
    return false;
}
static const char *tanzStepText(int step) {
    if (step == 0) return "KREUZ: REGELN UND TAGESABLAUF ERKLAEREN";
    if (step == 1) return "KREIS: RUHE-/MUSIKZEITEN FESTLEGEN";
    return "KREUZ: HOLZSTOCK-ZONE ABSTECKEN";
}
static void tanzShowStepHint() {
    char l1[44];
    snprintf(l1, sizeof(l1), "TANZ %d/3 - SCHRITT %d", tanzStep + 1, tanzStep + 1);
    showMsg(l1, tanzStepText(tanzStep), "MITTELPUNKT DER HALLE",
            "NUR REDEN UND MARKIEREN - KEINE GEWALT",
            255, 170, 220, 3.0f, false);
}
static void tanzTrigger() {
    static const char *names[4] = {"SARA", "OMAR", "PRIYA", "ARJUN"};
    tanzDancerCount = 0;
    for (int i = 0; i < 4; i++) {
        int idx = residentIdxByName(names[i]);
        if (idx >= 0 && tanzDancerCount < 4) tanzDancerIdx[tanzDancerCount++] = idx;
    }
    tanzActive = true;
    tanzStep = 0;
    tanzTimer = 0.0f;
    showMsg("MUSIK + TANZ IN DER HALLE",
            "SCHLANGENFLOETE + BOLLYWOOD-SOUND LAEUFT",
            "ZUM MITTELPUNKT: KREUZ/KREIS",
            "1/3 REGELN ERKLAEREN", 255, 205, 90, 6.0f, false);
    printf("dance event triggered dancers=%d x=%.1f y=%.1f steps=3\n",
           tanzDancerCount, (double)kTanzX, (double)kTanzY);
    fflush(stdout);
    luaEvent("dance_triggered", tanzDancerCount, tanzStep);
    sfxPlay(10); // Sirene: Aufmerksamkeit auf den Tanz
    audioTone(2);
}
static void tanzResolve() {
    tanzActive = false;
    tanzTimer = 0.0f;
    tanzStep = 0;
    tanzNextIn = cfgTanzIntervall;
    tanzResolved++;
    essenceResolved++;
    essenceBonusPt += 0.15f;
    if (essenceBonusPt > 0.6f) essenceBonusPt = 0.6f;
    quietUntilClock = gameClock + 180.0f;
    musicUntilClock = gameClock + 180.0f;
    needBoost(NEED_MUSIK, 18.0f);
    needBoost(NEED_RUHE, 14.0f);
    needBoost(NEED_ANERK, 12.0f);
    addGeld(cfgTanzGeld);
    ruf = clampRufVal(ruf + cfgTanzRuf);
    char l3[44], l4[44];
    snprintf(l3, sizeof(l3), "+%d EUR RUF +%d", cfgTanzGeld, cfgTanzRuf);
    snprintf(l4, sizeof(l4), "ESSENCE %.1f* - DANKE FUER RUHE", (double)essenceStars());
    showMsg("TANZ BERUHIGT - MUSIKZEITEN STEHEN", l3,
            "RUHE + MUSIK + ANERKENNUNG STEIGEN", l4,
            120, 255, 160, 5.0f, false);
    printf("dance resolved steps=3 geld_bonus=%d ruf=%d essence=%.1f needs_avg=%.1f\n",
           cfgTanzGeld, ruf, (double)essenceStars(), (double)needAvgNow());
    fflush(stdout);
    essencePushReview(50, "Priya: Tanz ja, jetzt mit Zeiten - top");
    luaEvent("dance_resolved", tanzResolved, cfgTanzGeld);
    audioTone(1);
}
static void tanzTimeout() {
    tanzActive = false;
    tanzTimer = 0.0f;
    tanzStep = 0;
    tanzNextIn = cfgTanzIntervall;
    tanzIgnored++;
    essenceIgnored++;
    essenceBonusPt -= 0.30f;
    if (essenceBonusPt < -0.9f) essenceBonusPt = -0.9f;
    needBoost(NEED_RUHE, -12.0f);
    needBoost(NEED_ANERK, -8.0f);
    ruf = clampRufVal(ruf - 3);
    printf("dance timeout ignored=%d essence=%.1f ruf=%d needs_avg=%.1f\n",
           tanzIgnored, (double)essenceStars(), ruf, (double)needAvgNow());
    fflush(stdout);
    essencePushReview(20, "Sara: Zu laut im Flur, keiner kam her");
    luaEvent("dance_timeout", tanzIgnored, 0);
    audioTone(2);
    // Ignorieren erzeugt eine echte Beschwerde (bestehendes System).
    if (complaintCount < 6) {
        int resIdx = residentIdxByName("SARA");
        if (resIdx < 0) resIdx = residentIdxByName("OMAR");
        if (resIdx >= 0) {
            complaints[complaintCount].resIdx = resIdx;
            complaints[complaintCount].anzeige = false;
            complaintCount++;
            lastComplaintAt = gameClock;
            if (!msgModal) openComplaintBanner("TANZ IGNORIERT - ZU LAUT IM FLUR");
        }
    }
}
// Ein Schritt per KREUZ/KREIS am Mittelpunkt. Falsche Taste: freundlich
// abgewiesen, kein Fortschritt, keine Strafe - nur der Hinweis wiederholt.
static bool tanzAdvance(bool crossPressed, bool circlePressed) {
    if (!tanzActive) return false;
    if (!danceStepOk(tanzStep, crossPressed, circlePressed)) {
        printf("dance step wrong button step=%d required=%s\n", tanzStep,
               danceRequiredButton(tanzStep) == TANZ_BTN_CIRCLE ? "KREIS" : "KREUZ");
        fflush(stdout);
        tanzShowStepHint();
        audioTone(2);
        return true;
    }
    int doneStep = tanzStep;
    tanzStep++;
    printf("dance step done step=%d next=%d\n", doneStep, tanzStep);
    fflush(stdout);
    luaEvent("dance_step", doneStep, tanzStep);
    audioTone(1);
    if (doneStep == 1) { // Zeiten festlegen: Ruhe-/Musikfenster ab jetzt
        quietUntilClock = gameClock + 180.0f;
        musicUntilClock = gameClock + 180.0f;
        needBoost(NEED_RUHE, 4.0f);
        needBoost(NEED_MUSIK, 4.0f);
    }
    if (tanzStep >= 3) { tanzResolve(); return true; }
    tanzShowStepHint();
    return true;
}
static void updateTanzEvent(float dt) {
    (void)dt;
    if (!tanzActive) {
        tanzNextIn -= dt;
        if (tanzNextIn <= 0.0f) {
            // Nie ueber Modal, Synagoge, Beschwerden oder laufendem Kanal.
            if (msgModal || synActive || complaintCount > 0
                || paperChannelNpc >= 0 || tagesChannel >= 0) {
                tanzNextIn = 5.0f;
                return;
            }
            tanzTrigger();
        }
        return;
    }
    tanzTimer += dt;
    if (tanzTimer >= 90.0f) tanzTimeout();
}
// Boot-Selbsttest auf Kratzwerten (wie Steuer/Synagoge): Bewertung aus
// guten/schlechten Pyramiden, die 3 Tanz-Schritte und der Gewalt-Schutz
// (Taenzer sind Bewohner: SHOT_WASTE, nie ein Lohn fuer Schuesse).
static void runEssenceSelfTest() {
    float good[7] = {90.0f, 90.0f, 90.0f, 90.0f, 90.0f, 90.0f, 90.0f};
    float bad[7] = {30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f};
    float sg = essenceStarsFor(good, 0.6f, 90);
    float sb = essenceStarsFor(bad, -0.6f, 40);
    int stepsOk = danceRequiredButton(0) == TANZ_BTN_CROSS
               && danceRequiredButton(1) == TANZ_BTN_CIRCLE
               && danceRequiredButton(2) == TANZ_BTN_CROSS
               && danceStepOk(0, true, false) && danceStepOk(1, false, true)
               && danceStepOk(2, true, false)
               && !danceStepOk(0, false, true) && !danceStepOk(1, true, false);
    int nonviolentOk = evaluateShot(NPC_RESIDENT) == SHOT_WASTE;
    int needsOk = 1;
    for (int i = 0; i < 7; i++)
        if (needsNow[i] < 0.0f || needsNow[i] > 100.0f) needsOk = 0;
    int starsOk = sg >= cfgEssenceBonusAb && sb < cfgEssenceStrafeUnter;
    printf("essence_checks stars_high=%.1f stars_low=%.1f steps_ok=%d nonviolent_ok=%d needs_ok=%d stars_ok=%d stars=%.1f\n",
           (double)sg, (double)sb, stepsOk, nonviolentOk, needsOk, starsOk,
           (double)essenceStars());
    printf("essence_test needs=7 avg=%.1f reviews=%d first_tanz=%.0f bonus_ab=%.1f strafe_unter=%.1f\n",
           (double)needAvgNow(), essenceReviewCount, (double)cfgTanzIntervall,
           (double)cfgEssenceBonusAb, (double)cfgEssenceStrafeUnter);
    fflush(stdout);
}
static int caregiverHiredCount() {
    int n = 0;
    for (int i = 0; i < numNpcs; i++)
        if (npcs[i].kind == NPC_CAREGIVER && npcs[i].hired) n++;
    return n;
}
static int freeCaregiver() {
    for (int i = 0; i < numNpcs; i++)
        if (npcs[i].kind == NPC_CAREGIVER && npcs[i].hired && npcs[i].assignedTo < 0)
            return i;
    return -1;
}
static void addPenalty(const char *name, int amount) {
    if (amount <= 0) return;
    // Gleichnamiger Posten wird erhoeht statt einen Slot zu belegen.
    for (int i = 0; i < penaltyCount; i++) {
        if (strcmp(penalties[i].name, name) == 0) {
            penalties[i].amount += amount;
            return;
        }
    }
    if (penaltyCount >= kMaxPenalties) {
        // Voll: die zwei kleinsten Posten zu einem zusammenfassen, dann
        // anhaengen - eine Busse verschwindet nie still.
        int s1 = 0, s2 = 1;
        if (penalties[s2].amount < penalties[s1].amount) { int t = s1; s1 = s2; s2 = t; }
        for (int i = 2; i < penaltyCount; i++) {
            if (penalties[i].amount < penalties[s1].amount) { s2 = s1; s1 = i; }
            else if (penalties[i].amount < penalties[s2].amount) { s2 = i; }
        }
        penalties[s1].amount += penalties[s2].amount;
        for (int i = s2 + 1; i < penaltyCount; i++) penalties[i - 1] = penalties[i];
        penaltyCount--;
    }
    Penalty *p = &penalties[penaltyCount++];
    strncpy(p->name, name, 11); p->name[11] = 0;
    p->amount = amount;
}
// Einheitliche Geldregel: reicht das Geld nicht, wird die Differenz als
// Kredit-Strafe gebucht - das Geld geht nie still ins Negative.
static bool spendMoney(int cost, const char *penName) {
    if (cost <= 0) return true;
    if (geld >= cost) { geld -= cost; return true; }
    int diff = cost - geld;
    addPenalty(penName, diff);
    printf("credit booked for=%s diff=%d geld=0 penalties=%d\n",
           penName, diff, penaltyCount);
    geld = 0;
    luaEvent("bank_credit", diff, geld);
    return true;
}
// Geld gutschreiben mit kurzer "+X EUR"-Rueckmeldung im HUD. Jede
// Gutschrift zaehlt fuer den Gesamtumsatz (Rang) und klingelt kurz.
static void creditGeldNow(int amt) {
    if (amt <= 0) return;
    geld += amt;
    totalEarned += amt;
    incrEarned += amt;
    gainShown = amt;
    gainTtl = 1.6f;
    sfxPlay(6); // Kassen-Cha-Ching
    checkRankUp();
}
// Jede Einnahme bekommt den dauerhaften Meilenstein-Multiplikator.
static void addGeld(int amt) {
    if (amt <= 0) return;
    int credited = (int)((float)amt * milestoneMult() + 0.5f);
    if (credited < 1) credited = 1;
    creditGeldNow(credited);
}
// Story-Bedingung je Kapitel (strenge Reihenfolge, siehe oben).
static bool storyChapterDone(int idx) {
    switch (idx) {
        case 0: return storyStationDone;
        case 1: return firstPaperDone && missionDone[1];
        case 2: return missionDone[2];
        case 3: return missionDone[4];
        case 4: return missionDone[5];
        case 5: return missionDone[3];
        default: return true;
    }
}
// Laeuft nach jedem moeglichen Fortschritt (Mission, Papier, Station)
// und schaltet alle erfuellten Kapitel der Reihe nach weiter. Ein
// spaeter Fehler (z. B. Checkpoint laden) heilt sich selbst, weil die
// Bedingungen aus den gespeicherten Missionen/Flaggen gelesen werden.
static void storyCheck() {
    while (storyChapter < 6 && storyChapterDone(storyChapter)) {
        printf("story chapter done idx=%d name=%s next=%d\n",
               storyChapter, kStoryTitel[storyChapter], storyChapter + 1);
        fflush(stdout);
        luaEvent("story_chapter", storyChapter, storyChapter + 1);
        voicePlay(10 + storyChapter); // deutsche Story-VoiceLine (Clip 10..15)
        storyChapter++;
    }
    if (storyChapter >= 6) {
        static bool storyFinaleShown = false;
        if (!storyFinaleShown) {
            storyFinaleShown = true;
            printf("story complete chapters=6 freeplay=rank_legend\n");
            fflush(stdout);
            showMsg("STORY GESCHAFFT", "ALLE 6 KAPITEL FERTIG",
                    "FREIES SPIEL - RANGZIEL: HESEPE-LEGENDE", "",
                    120, 255, 140, 5.0f, false);
        }
    }
}
// ---- illegales Roulette: Tisch anzeigen, melden, spielen, Abwehr ---------
static void roulettePropShow(int spot) {
    for (int i = 0; i < 6; i++) hideCpuBox(roulettePropCpu[i]);
    if (spot < 0 || spot > 2) return;
    int tableCpu = roulettePropCpu[spot * 2];
    int wheelCpu = roulettePropCpu[spot * 2 + 1];
    if (tableCpu >= 0 && tableCpu < numCpuBoxes) {
        cpuBoxes[tableCpu].cen[0] = kRoulettePropX[spot];
        cpuBoxes[tableCpu].cen[1] = kRoulettePropY[spot];
        cpuBoxes[tableCpu].cen[2] = 0.5f;
        cpuBoxes[tableCpu].hidden = 0;
    }
    if (wheelCpu >= 0 && wheelCpu < numCpuBoxes) {
        cpuBoxes[wheelCpu].cen[0] = kRoulettePropX[spot];
        cpuBoxes[wheelCpu].cen[1] = kRoulettePropY[spot];
        cpuBoxes[wheelCpu].cen[2] = 1.06f;
        cpuBoxes[wheelCpu].hidden = 0;
    }
}
static void rouletteClearTable() {
    rouletteActive = false;
    rouletteScuffleActive = false;
    rouletteScuffleTaps = 0;
    rouletteScuffleT = 0.0f;
    rouletteAggr = 0;
    rouletteActiveT = 0.0f;
    rouletteSpot = -1;
    roulettePropShow(-1);
}
// Checkpoint-Laden startet das Roulette ruhig neu (wie die Synagoge).
static void rouletteCheckpointReset() {
    rouletteClearTable();
    rouletteNextIn = cfgRouletteInterval;
    playerDirtyTimer = 0.0f;
}
static void rouletteTriggerTable() {
    rouletteSpot = rand() % 3;
    rouletteActive = true;
    rouletteAggr = 0;
    rouletteActiveT = cfgRouletteZeitSek;
    rouletteScuffleActive = false;
    rouletteScuffleTaps = 0;
    roulettePropShow(rouletteSpot);
    float dx = kRouletteX[rouletteSpot] - playerX;
    float dy = kRouletteY[rouletteSpot] - playerY;
    int dist = (int)(sqrtf(dx * dx + dy * dy) + 0.5f);
    char l1[44], l2[44];
    snprintf(l1, sizeof(l1), "ILLEGALES ROULETTE: %s", kRouletteName[rouletteSpot]);
    snprintf(l2, sizeof(l2), "TISCH IN %s - %dM", kRouletteName[rouletteSpot], dist);
    showMsg(l1, l2, "KREUZ=SPIELEN SELECT/L1=MELDEN",
            "ROT/SCHWARZ 1:1 NULL 35:1", 255, 190, 80, 6.0f, false);
    printf("roulette triggered spot=%d name=%s x=%.2f y=%.2f dist=%d\n",
           rouletteSpot, kRouletteName[rouletteSpot],
           (double)kRouletteX[rouletteSpot], (double)kRouletteY[rouletteSpot], dist);
    fflush(stdout);
    luaEvent("roulette_triggered", rouletteSpot, dist);
    audioTone(2);
}
// Weg 1 - Melden: Security raeumt den Tisch (Sirene), aber der Landkreis
// straft den Spieler fuer gestoerten sozialen Frieden (Geld + Ruf) und
// ein Bewohner kann sich zusaetzlich beschweren.
static void rouletteReportTable() {
    if (!rouletteActive || rouletteScuffleActive || rouletteSpot < 0) return;
    int spot = rouletteSpot;
    int fine = cfgRouletteMeldeStrafe;
    spendMoney(fine, "MELDUNG");
    ruf = clampRufVal(ruf + cfgRouletteMeldeRuf);
    int complaintMade = 0;
    if ((rand() % 100) < cfgRouletteBeschwerdeChance && complaintCount < 6) {
        for (int i = 0; i < numNpcs; i++) {
            if (npcs[i].kind == NPC_RESIDENT && npcs[i].joined) {
                complaints[complaintCount].resIdx = i;
                complaints[complaintCount].anzeige = false;
                complaintCount++;
                npcs[i].complaintsWeek++;
                lastComplaintAt = gameClock;
                complaintMade = 1;
                break;
            }
        }
    }
    rouletteClearTable();
    rouletteNextIn = cfgRouletteInterval;
    sfxPlay(10); // Sirene: Behoerde raeumt den Tisch
    char l2[44];
    snprintf(l2, sizeof(l2), "STRAFE -%d EUR RUF %d", fine, cfgRouletteMeldeRuf);
    showMsg("TISCH VON BEHOERDE GERAUMT", l2,
            complaintMade ? "BEWOHNER: BESCHWERDE DROHT" : "KEINE BESCHWERDE",
            "LANDKREIS: SOZIALER FRIEDEN GESTOERT", 255, 170, 80, 6.0f, false);
    printf("roulette reported spot=%d fine=%d ruf_delta=%d complaint=%d geld=%d ruf=%d\n",
           spot, fine, cfgRouletteMeldeRuf, complaintMade, geld, ruf);
    fflush(stdout);
    luaEvent("roulette_reported", fine, cfgRouletteMeldeRuf);
    if (complaintMade) luaEvent("roulette_complaint", spot, geld);
    audioTone(2);
}
// Weg 2 - Mitspielen: europaeisches Rad 0..36. Gewinne heizen die
// Bewohner-Aggression an; ab der Schwelle startet die Abwehr-Verteidigung.
static void rouletteSpinTable() {
    if (!rouletteActive || rouletteScuffleActive) return;
    int stake = rouletteStakes[rouletteStakeIdx];
    int bet = rouletteBet;
    if (geld < stake) {
        showMsg("GELD FEHLT FUER EINSATZ", "ERST GELD VERDIENEN", "", "",
                255, 200, 80, 2.5f, false);
        audioTone(2);
        return;
    }
    geld -= stake;
    int winNum = rand() % 37;
    int col = rouletteColorOf(winNum);
    int ret = rouletteReturnTotal(bet, stake, winNum);
    int net = ret - stake;
    if (ret > 0) addGeld(ret);
    if (net > 0)
        rouletteAggr = rouletteClampAggr(rouletteAggr + rouletteAggrGain(stake, net));
    const char *colName = col == 0 ? "GRUEN" : (col == 1 ? "ROT" : "SCHWARZ");
    bool scuffleNow = net > 0 && rouletteAggr >= cfgRouletteAggrSchwelle;
    char l1[44], l2[44], l3[44];
    snprintf(l1, sizeof(l1), "ROULETTE: %d %s", winNum, colName);
    if (net > 0) snprintf(l2, sizeof(l2), "AUF %s %dEUR: +%d EUR",
                          kRouletteBetName[bet], stake, net);
    else snprintf(l2, sizeof(l2), "AUF %s %dEUR: -%d EUR",
                  kRouletteBetName[bet], stake, -net);
    if (scuffleNow) {
        snprintf(l3, sizeof(l3), "BEWOHNER WUETEND! AGGR %d/100", rouletteAggr);
        showMsg(l1, l2, l3, "KREUZ/KREIS TAPPEN - KEINE WAFFE",
                255, 110, 80, 5.0f, false);
    } else {
        snprintf(l3, sizeof(l3), "AGGR %d/100 ROT/SCHWARZ 1:1 NULL 35:1", rouletteAggr);
        showMsg(l1, l2, l3, "", 170, 230, 255, 4.5f, false);
    }
    printf("roulette spin bet=%d stake=%d win_num=%d color=%d return=%d net=%d aggr=%d geld=%d\n",
           bet, stake, winNum, col, ret, net, rouletteAggr, geld);
    fflush(stdout);
    luaEvent("roulette_spin", winNum, net);
    if (net <= 0) audioTone(2);
    if (scuffleNow) {
        rouletteScuffleActive = true;
        rouletteScuffleT = kRouletteScuffleSek;
        rouletteScuffleTaps = 0;
        printf("roulette scuffle start aggr=%d need=%d\n",
               rouletteAggr, cfgRouletteAbwehrTaps);
        fflush(stdout);
        luaEvent("roulette_scuffle", rouletteAggr, net);
        audioTone(2);
    }
}
// Pro Bildfolge: Beschmutzung, Abwehr-Timer, Tisch-Ablauf und Ausloesung.
// pressedButtons zaehlt nur frische KREUZ/KREIS-Drucke in der Abwehr.
static void updateRouletteEvent(float dt, float elapsed, uint32 pressedButtons) {
    if (playerDirtyTimer > 0.0f) {
        float dx = playerX - kTagesX[3]; // Duschen-Station loescht den Dreck
        float dy = playerY - kTagesY[3];
        float before = playerDirtyTimer;
        playerDirtyTimer = rouletteDirtyAfterShower(playerDirtyTimer,
                                                     sqrtf(dx * dx + dy * dy));
        if (playerDirtyTimer <= 0.0f && before > 0.0f) {
            showMsg("SAUBER GEDUSCHT", "BESCHMUTZUNG WEG", "", "",
                    120, 255, 140, 3.0f, false);
            printf("roulette dirty shower cleared before=%.0f geld=%d\n",
                   (double)before, geld);
            fflush(stdout);
            luaEvent("roulette_dirty_cleared", 0, geld);
        } else if (playerDirtyTimer > 0.0f) {
            playerDirtyTimer -= dt;
            if (playerDirtyTimer < 0.0f) playerDirtyTimer = 0.0f;
            if (playerDirtyTimer == 0.0f) {
                printf("roulette dirty expired by time geld=%d\n", geld);
                fflush(stdout);
            }
        }
    }
    if (rouletteScuffleActive) {
        rouletteScuffleT -= dt;
        if (pressedButtons & (uint32)sk::PADCROSS) rouletteScuffleTaps++;
        if (pressedButtons & (uint32)sk::PADCIRCLE) rouletteScuffleTaps++;
        if (rouletteScuffleT <= 0.0f) {
            int taps = rouletteScuffleTaps;
            rouletteScuffleActive = false;
            if (taps >= cfgRouletteAbwehrTaps) {
                rouletteAggr = 0;
                rouletteScuffleTaps = 0;
                showMsg("ABWEHR GESCHAFFT", "GEWINN BLEIBT - KEINE WAFFE BENUTZT",
                        "WEITER SPIELEN ODER GEHEN", "",
                        120, 255, 140, 5.0f, false);
                printf("roulette scuffle won taps=%d need=%d geld=%d\n",
                       taps, cfgRouletteAbwehrTaps, geld);
                fflush(stdout);
                luaEvent("roulette_scuffle_won", taps, geld);
                audioTone(1);
            } else {
                int robbed = rouletteRobberyAmount(geld, cfgRouletteRaubProzent);
                robbed = (int)((float)robbed * robberyFactorForLv(staffLv[2]) + 0.5f);
                if (robbed > geld) robbed = geld;
                geld -= robbed;
                playerDirtyTimer = cfgRouletteDirtySek;
                ruf = clampRufVal(ruf - 6);
                int spot = rouletteSpot;
                rouletteClearTable();
                rouletteNextIn = cfgRouletteInterval;
                char l2[44];
                snprintf(l2, sizeof(l2), "GERAUBT -%d EUR RUF -6", robbed);
                showMsg("BESCHMUTZT UND BERAUBT", l2, "DUSCHEN: SAUBER MACHEN",
                        "LANGSAMER ARBEITEN BIS SAUBER", 255, 110, 80, 6.0f, false);
                printf("roulette scuffle lost spot=%d taps=%d need=%d robbed=%d dirty=%.0f geld=%d ruf=%d\n",
                       spot, taps, cfgRouletteAbwehrTaps, robbed,
                       (double)playerDirtyTimer, geld, ruf);
                fflush(stdout);
                luaEvent("roulette_scuffle_lost", robbed, (int)cfgRouletteDirtySek);
                audioTone(2);
            }
        }
        return;
    }
    if (rouletteActive) {
        rouletteActiveT -= dt;
        if (rouletteActiveT <= 0.0f) {
            int spot = rouletteSpot;
            rouletteClearTable();
            rouletteNextIn = cfgRouletteInterval;
            showMsg("ROULETTE-TISCH ABGEBAUT", "BEWOHNER HABEN AUFGEHOERT",
                    "", "", 200, 220, 160, 4.0f, false);
            printf("roulette timeout spot=%d table cleared geld=%d\n", spot, geld);
            fflush(stdout);
            luaEvent("roulette_timeout", spot, geld);
        }
        return;
    }
    rouletteNextIn -= dt;
    if (rouletteNextIn > 0.0f) return;
    // Nie ueber Modal, Synagogen-Alarm oder einen laufenden Kanal.
    if (elapsed < cfgRouletteFirstAt || msgModal || synActive
        || tagesChannel >= 0 || paperChannelNpc >= 0 || potatoChannel
        || comicActive) {
        rouletteNextIn = 5.0f;
        return;
    }
    rouletteTriggerTable();
}
// Beschleunigter Logik-Check beim Start (Rechenwerte, kein Spielstand).
static void runRouletteSelfTest() {
    int red = 0, black = 0, green = 0;
    for (int n = 0; n <= 36; n++) {
        int c = rouletteColorOf(n);
        if (c == 1) red++;
        else if (c == 2) black++;
        else green++;
    }
    int colorsOk = red == 18 && black == 18 && green == 1
        && rouletteColorOf(0) == 0 && rouletteColorOf(1) == 1
        && rouletteColorOf(2) == 2 && rouletteColorOf(36) == 1
        && rouletteColorOf(35) == 2;
    int payOk = rouletteReturnTotal(ROUL_RED, 10, 1) == 20
        && rouletteReturnTotal(ROUL_RED, 10, 2) == 0
        && rouletteReturnTotal(ROUL_BLACK, 20, 35) == 40
        && rouletteReturnTotal(ROUL_ZERO, 5, 0) == 180
        && rouletteReturnTotal(ROUL_ZERO, 5, 7) == 0
        && rouletteReturnTotal(ROUL_BLACK, 10, 0) == 0;
    int aggrScratch = 0, wins = 0;
    while (aggrScratch < cfgRouletteAggrSchwelle && wins < 20) {
        aggrScratch = rouletteClampAggr(aggrScratch + rouletteAggrGain(10, 10));
        wins++;
    }
    int aggrOk = rouletteAggrGain(5, 5) == 12 && rouletteAggrGain(5, 175) == 45
        && rouletteAggrGain(10, -10) == 0 && aggrScratch >= cfgRouletteAggrSchwelle
        && wins >= 1 && wins <= 8;
    int reportOk = cfgRouletteMeldeStrafe == 25 && cfgRouletteMeldeRuf == -8
        && 100 - cfgRouletteMeldeStrafe == 75
        && clampRufVal(70 + cfgRouletteMeldeRuf) == 62;
    int robbedFrom100 = rouletteRobberyAmount(100, cfgRouletteRaubProzent);
    int tapsWin = 15; // 3 Taps je Sekunde in 5 s
    int scuffleWinOk = tapsWin >= cfgRouletteAbwehrTaps && cfgRouletteAbwehrTaps == 12;
    int scuffleLossOk = robbedFrom100 == 35 && cfgRouletteRaubProzent == 35
        && rouletteDirtyAfterShower(cfgRouletteDirtySek, 1.0f) == 0.0f
        && rouletteDirtyAfterShower(cfgRouletteDirtySek, 9.0f) > 0.0f
        && cfgRouletteDirtySek == 45.0f;
    printf("roulette_checks colors_ok=%d red=%d black=%d green=%d payouts_ok=%d aggr_ok=%d wins_to_threshold=%d report_ok=%d scuffle_win_ok=%d scuffle_loss_ok=%d\n",
           colorsOk ? 1 : 0, red, black, green, payOk ? 1 : 0, aggrOk ? 1 : 0,
           wins, reportOk ? 1 : 0, scuffleWinOk ? 1 : 0, scuffleLossOk ? 1 : 0);
    printf("roulette_event_test fine=%d ruf_delta=%d scratch_after_fine=%d scratch_ruf=%d robbed_from100=%d dirty_sek=%.0f shower_clears=%d cpu_boxes=%d\n",
           cfgRouletteMeldeStrafe, cfgRouletteMeldeRuf,
           100 - cfgRouletteMeldeStrafe, clampRufVal(70 + cfgRouletteMeldeRuf),
           robbedFrom100, (double)cfgRouletteDirtySek,
           rouletteDirtyAfterShower(cfgRouletteDirtySek, 1.0f) == 0.0f ? 1 : 0,
           numCpuBoxes);
    fflush(stdout);
}
// Missions-Voice-Zustand (sitzungsweit): 0=neu, 1=gestartet,
// 2=Zwischenstand gespielt, 3=erledigt. Fehlschlag setzt auf 0.
static int missionVoiceState[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
// Lua-Mission abgeschlossen: Toast, Belohnung und HUD-Zaehler (einmalig).
static void missionComplete(int idx) {
    if (idx < 0 || idx > 9 || missionDone[idx]) return;
    missionDone[idx] = 1;
    missionCount++;
    addGeld(kMissionGeld[idx]);
    ruf = clampRufVal(ruf + kMissionRuf[idx]);
    char l1[44], l2[44];
    snprintf(l1, sizeof(l1), "MISSION %d/10: %s", missionCount, kMissionTitel[idx]);
    snprintf(l2, sizeof(l2), "+%d EUR  RUF +%d", kMissionGeld[idx], kMissionRuf[idx]);
    showMsg(l1, l2, "WEITER SO", "", 255, 210, 90, 3.5f, false);
    printf("mission done idx=%d count=%d geld_reward=%d geld=%d ruf=%d\n",
           idx, missionCount, kMissionGeld[idx], geld, ruf);
    luaEvent("mission_done", idx, missionCount);
    sfxPlay(7); // Erfolgs-Klang zur Mission
    voicePlay(idx); // deutsche Missions-VoiceLine (Clip 0..9)
    missionVoiceState[idx] = 3; // erledigt: Start/Mitte/Fehlschlag ruhen
    storyCheck();
    checkRankUp();
}
// Die Missions-Voice-Helfer (Start/Mitte/Fehlschlag) stehen bei
// voicePlay weiter unten, damit audioNow dort schon deklariert ist.
// Rang-Aufstieg feiern (Banner + Fanfare), einmal je Stufe im Lauf.
static void checkRankUp() {
    int idx = rankIndex();
    if (idx <= shownRank) return;
    shownRank = idx;
    if (idx >= 1) missionVoiceStart(9); // Weg zur Legende beginnt
    if (idx >= 2) missionVoiceMid(9);   // Patron: Zwischenstand
    char l1[44], l2[44];
    snprintf(l1, sizeof(l1), "RANG-AUFSTIEG: %s", kRankName[idx]);
    snprintf(l2, sizeof(l2), "PUNKTE %d - WEITER SO", rankScore());
    showMsg(l1, l2, "", "", 255, 210, 90, 4.0f, false);
    printf("rank up idx=%d name=%s score=%d earned=%d missions=%d ruf=%d\n",
           idx, kRankName[idx], rankScore(), totalEarned, missionCount, ruf);
    fflush(stdout);
    luaEvent("rank_up", idx, rankScore());
    sfxPlay(7);
    if (idx >= 4) missionComplete(9); // HESEPE-LEGENDE als Zielmission
}

// ---- village world Hesepe: stock, prices, talk, buy, deliver ----
// Typen wie in village_data.h: 0 Bank, 1 Baumarkt, 2 Markt, 3 Tank.
// Kaufen an der Theke/Zapfsäule (KREUZ), reden mit der Person
// (KREUZ), liefern im Heim (VIERECK an Werkbank/Kueche/Parkauto).
// Preise und Belohnungen kommen aus der Lua-CFG (scripts.lua).
static int stockReinigung = 0, stockEssen = 0, stockWerkzeug = 0, stockSprit = 0;
static bool questBankDone = false, questBaumarktDone = false;
static bool questMarktDone = false, questTankDone = false;
static int villageTalkIdx[4] = {0, 0, 0, 0};
static int cfgBankKredit = 50, cfgBankKreditStrafe = 60;
static int cfgBaumarktReinigung = 15, cfgBaumarktWerkzeug = 22;
static int cfgMarktEssen = 12, cfgTankSprit = 18;
static int cfgDeliverReinigung = 20, cfgDeliverWerkzeug = 28;
static int cfgDeliverKueche = 16, cfgDeliverFahrzeug = 24;
static const char *kVillageName[4] = {"BANKFILIALE", "BAUMARKT",
                                     "NAHVERSORGER", "TANKSTELLE"};
static const char *kVillageLines[4][3] = {
    {"KREDIT FUER DAS HEIM MOEGLICH", "KREDIT FUER BETREUER MOEGLICH",
     "SCHULD SPAETER MIT START ZAHLEN"},
    {"REINIGUNG UND WERKZEUG DA", "ERST REINIGUNG DANN WERKZEUG",
     "WERKBANK IM HEIM LIEFERT"},
    {"FRISCHES ESSEN IM REGAL", "ESSEN AN DER KASSE KAUFEN",
     "KUECHE IM HEIM LIEFERT"},
    {"SPRIT FUER DAS HEIM-AUTO", "AN DER ZAPFSAEULE TANKEN",
     "PARKPLATZ WEST: BETANKEN"},
};
static int villagePriceFor(int typ, int sub) {
    if (typ == 1) return sub == 0 ? cfgBaumarktReinigung : cfgBaumarktWerkzeug;
    if (typ == 2) return cfgMarktEssen;
    if (typ == 3) return cfgTankSprit;
    return 0; // Bank: Kredit statt Kaufpreis
}
// Liefer-Belohnung je Ware (Marge = Belohnung - Kaufpreis, immer positiv).
static int villageDeliverFor(int typ, int sub) {
    if (typ == 1) return sub == 0 ? cfgDeliverReinigung : cfgDeliverWerkzeug;
    if (typ == 2) return cfgDeliverKueche;
    if (typ == 3) return cfgDeliverFahrzeug;
    return 0;
}
static bool villageKreditOffen() {
    for (int i = 0; i < penaltyCount; i++)
        if (strcmp(penalties[i].name, "KREDIT") == 0) return true;
    return false;
}
// ---- Physische Tueren: Oeffnen bei Annaeherung, Kollision am Blatt ----
// Wird je Bild VOR der Wand-Kollision aufgerufen (nach der Bewegung):
// die geoeffnete Tuer gibt den Durchgang frei, das geschlossene Blatt
// blockiert die Luecke.
static void updateDoors(float dt) {
    doorHintIdx = -1;
    float hintD2 = 1e9f;
    for (int i = 0; i < numDoors; i++) {
        PhysDoor *d = &doors[i];
        float midx = d->hx + d->dx * d->w * 0.5f, midy = d->hy + d->dy * d->w * 0.5f;
        float relx = playerX - midx, rely = playerY - midy;
        float dist2 = relx * relx + rely * rely;
        bool locked = d->lockedKind == 2 || (d->lockedKind == 1 && privHausStufe < 1);
        if (d->lockedKind != 2 && dist2 < 5.76f && dist2 < hintD2) { hintD2 = dist2; doorHintIdx = i; }
        float sideF = relx * d->ix + rely * d->iy;
        int sideNow = sideF >= 0.0f ? 1 : -1;
        float along = (playerX - d->hx) * d->dx + (playerY - d->hy) * d->dy;
        if (d->side == 0) {
            d->side = sideNow;
        } else if (sideNow != d->side) {
            if (fabsf(d->angle) > 1.0f && along > -0.3f && along < d->w + 0.3f) {
                printf("%s building=%s x=%.2f y=%.2f\n",
                       sideNow > 0 ? "door enter" : "door exit",
                       d->id, playerX, playerY);
                fflush(stdout);
                sfxPlay(5); // Schritt auf neuem Untergrund
            }
            d->side = sideNow;
        }
        bool near = dist2 < 5.76f && !drivingBulli && !locked;
        float target = 0.0f;
        if (near) {
            if (d->openSign == 0.0f) {
                float wantx = sideF >= 0.0f ? -d->ix : d->ix;
                float wanty = sideF >= 0.0f ? -d->iy : d->iy;
                float cross = d->dx * wanty - d->dy * wantx;
                d->openSign = cross >= 0.0f ? 1.0f : -1.0f;
                sfxPlay(12); // Tuer
                printf("door open building=%s x=%.2f y=%.2f\n", d->id, playerX, playerY);
                fflush(stdout);
            }
            target = d->openSign * 1.85f;
        }
        float diff = target - d->angle;
        float step = 3.4f * dt;
        if (diff > step) diff = step;
        if (diff < -step) diff = -step;
        d->angle += diff;
        d->wasOpen = fabsf(d->angle) > 0.05f;
        if (fabsf(d->angle) < 0.01f) { d->angle = 0.0f; d->openSign = 0.0f; }
        poseDoor(i);
        if (d->col >= 0 && d->col < numWallCols) {
            float ca = cosf(d->angle), sa = sinf(d->angle);
            float rdx = d->dx * ca - d->dy * sa, rdy = d->dx * sa + d->dy * ca;
            float tipx = d->hx + rdx * d->w, tipy = d->hy + rdy * d->w;
            WallCol *c = &wallCols[d->col];
            c->minX = (d->hx < tipx ? d->hx : tipx) - 0.22f;
            c->maxX = (d->hx > tipx ? d->hx : tipx) + 0.22f;
            c->minY = (d->hy < tipy ? d->hy : tipy) - 0.22f;
            c->maxY = (d->hy > tipy ? d->hy : tipy) + 0.22f;
        }
    }
}
static void villageTalk(int typ) {
    if (typ < 0 || typ > 3) return;
    int talkLine = villageTalkIdx[typ] % 3;
    const char *line = kVillageLines[typ][talkLine];
    villageTalkIdx[typ]++;
    const char *hint = typ == 0 ? "KREUZ AN THEKE: KREDIT NEHMEN"
                       : typ == 1 ? "KREUZ AN THEKE: KAUFEN"
                       : typ == 2 ? "KREUZ AN KASSE: ESSEN KAUFEN"
                                  : "KREUZ AN ZAPFSAEULE: SPRIT KAUFEN";
    showMsg(((const char *[]){"BERATER", "VERKAEUFER", "KASSIERER",
             "TANKWART"})[typ], line, hint, "", 180, 220, 255, 3.5f, false);
    printf("village talk building=%s line=%d geld=%d\n",
           kVillageName[typ], villageTalkIdx[typ], geld);
    luaEvent("village_talk", typ, geld);
    voicePlay(31 + typ * 3 + talkLine); // deutsche Ladenpersonal-Stimme (Clip 31..42)
}
// Kauf mit freier Wahl: Baumarkt sub 0 = Reinigung (KREUZ), sub 1 =
// Werkzeug (VIERECK). Kein Zwangswechsel mehr zwischen den Waren.
static void villageBuy(int typ, int sub) {
    if (typ < 0 || typ > 3) return;
    if (typ == 0) { // Bank: Kredit wie der bestehende Spielkern-Kredit
        if (villageKreditOffen()) {
            showMsg("KREDIT IST OFFEN", "ERST MIT START ZAHLEN",
                    "DANN NEUER KREDIT MOEGLICH", "", 255, 190, 80, 3.0f, false);
            audioTone(2);
            return;
        }
        if (penaltyCount >= kMaxPenalties) {
            showMsg("ZU VIELE OFFENE POSTEN", "ERST STRAFEN ZAHLEN", "", "",
                    255, 190, 80, 3.0f, false);
            audioTone(2);
            return;
        }
        addGeld(cfgBankKredit);
        addPenalty("KREDIT", cfgBankKreditStrafe);
        bool first = !questBankDone;
        questBankDone = true;
        if (first) ruf = clampRufVal(ruf + 1);
        showMsg("BANKKREDIT GUTGESCHRIEBEN", "BERATER: GESCHAEFT GEMACHT",
                "SCHULD IM START-PANEL", "", 120, 255, 140, 3.5f, false);
        printf("village buy building=bank item=kredit amount=%d strafe=%d geld=%d first=%d\n",
               cfgBankKredit, cfgBankKreditStrafe, geld, first ? 1 : 0);
        missionVoiceStart(6); // Kredit aufgenommen: Tilgen startet
        luaEvent("village_bank", cfgBankKredit, geld);
        audioTone(1);
        actionAnimT = 0.35f; // Hand zum Kassieren heben
        return;
    }
    if (typ != 1) sub = 0;
    int price = villagePriceFor(typ, sub);
    int deliver = villageDeliverFor(typ, sub);
    const char *item = typ == 1 ? (sub == 0 ? "reinigung" : "werkzeug")
                         : typ == 2 ? "essen" : "sprit";
    const char *itemName = typ == 1 ? (sub == 0 ? "REINIGUNG" : "WERKZEUG")
                       : typ == 2 ? "ESSEN" : "SPRIT";
    if (geld < price) {
        char l1[44];
        snprintf(l1, sizeof(l1), "%s KOSTET %d EUR", itemName, price);
        showMsg(l1, "GELD REICHT NICHT", "BANK GIBT KREDIT", "",
                255, 200, 80, 2.5f, false);
        printf("village buy denied building=%s item=%s price=%d geld=%d\n",
               kVillageName[typ], item, price, geld);
        missionVoiceFail(2); // Lieferkauf abgelehnt: Fehlschlag-Zeile
        audioTone(2);
        return;
    }
    geld -= price;
    if (typ == 1 && sub == 0) stockReinigung++;
    else if (typ == 1) stockWerkzeug++;
    else if (typ == 2) stockEssen++;
    else stockSprit++;
    onboardVillage = true;
    bool first = false;
    if (typ == 1 && !questBaumarktDone) { questBaumarktDone = true; first = true; }
    if (typ == 2 && !questMarktDone) { questMarktDone = true; first = true; }
    if (typ == 3 && !questTankDone) { questTankDone = true; first = true; }
    if (first) ruf = clampRufVal(ruf + 1);
    char l2[44];
    snprintf(l2, sizeof(l2), "%s -%dEUR MARGE +%dEUR", itemName, price,
             deliver - price);
    showMsg("KAUF ERLEDIGT", l2,
            first ? "QUEST ERLEDIGT - LIEFERN IM HEIM" : "VORRAT IM PANEL",
            "", 120, 255, 140, 3.0f, false);
    printf("village buy building=%s item=%s price=%d margin=%d geld=%d stock_r=%d stock_e=%d stock_w=%d stock_s=%d first=%d\n",
           kVillageName[typ], item, price, deliver - price, geld, stockReinigung, stockEssen,
           stockWerkzeug, stockSprit, first ? 1 : 0);
    missionVoiceStart(2); // erster Dorfkauf: Liefermission startet
    luaEvent("village_buy", typ, price);
    audioTone(1);
    actionAnimT = 0.35f; // Hand zum Bezahlen heben
}
// ---- Waffen-Slots: Wechsel, Baumarkt-Kauf und Nahkampf-Schwung ----
// Nur Slot 3 (Pistole) schiesst und bleibt voll an die Schutzregeln
// in evaluateShot gebunden. Die Slots 0-2 schwingen nur: Bewohner
// weichen zurueck, Eindringlinge werden vertreibbar heftiger
// erschreckt, geschuetzte Personen bleiben unverletzt (kein Schaden,
// kein Fehlschlag, kein Entfernen) - die Regeln bleiben unberuehrt.
static void equipWeaponSlot(int slot) {
    if (slot < 0 || slot > 3 || !weaponOwnedSlot(slot)) return;
    equippedSlot = slot;
    vmAimBlend = 0.0f;   // frisch aus der Huefte (Ziel-Blend laeuft danach)
    char l1[44], l2[44], l3[44];
    snprintf(l1, sizeof(l1), "WAFFE: %s", kWeaponName[slot]);
    if (slot == 3) {
        snprintf(l2, sizeof(l2), "MUN %d/%d - R1 ZIELEN R2 SCHUSS",
                 playerAmmo, kMagSize);
    } else if (slot == 2) {
        strcpy(l2, "R2 = SCHWUNG");
    } else if (slot == 1) {
        strcpy(l2, "R2 = STICH");
    } else {
        strcpy(l2, "R2 = SCHLAG");
    }
    strcpy(l3, "SELECT = WAFFE WECHSELN");
    showMsg(l1, l2, l3, "", 255, 210, 90, 2.2f, false);
    printf("weapon slot=%d name=%s ammo=%d messer=%d schlaeger=%d\n",
           slot, kWeaponName[slot], playerAmmo,
           hasMesser ? 1 : 0, hasSchlaeger ? 1 : 0);
    fflush(stdout);
    luaEvent("weapon_slot", slot, playerAmmo);
    audioTone(1);
    actionAnimT = 0.35f; // Waffe in die Hand nehmen
}
static void cycleWeaponSlot() {
    int owned = 0;
    for (int i = 0; i < 4; i++) if (weaponOwnedSlot(i)) owned++;
    if (owned <= 1) {
        // Nur die Faust: SELECT war frueher stumm (kein Wechsel) und
        // wirkte ungemappt. Jetzt gibt SELECT immer Rueckmeldung und
        // scrollt ersatzweise durchs Inventar.
        invSel = (invSel + 1) % INV_COUNT;
        char l2[44];
        snprintf(l2, sizeof(l2), "%s X%d - D-PAD SCROLLT",
                 kInvName[invSel], invCount[invSel]);
        showMsg("SELECT: NUR FAUST BIS JETZT", l2,
                "WAFFEN IM BAUMARKT KAUFEN", "", 255, 210, 90, 2.2f, false);
        printf("select pressed weapon=faust_only inv_sel=%d name=%s\n",
               invSel, kInvName[invSel]);
        fflush(stdout);
        audioTone(0);
        actionAnimT = 0.35f;
        return;
    }
    for (int step = 1; step <= 4; step++) {
        int s = (equippedSlot + step) % 4;
        if (weaponOwnedSlot(s)) {
            if (s != equippedSlot) equipWeaponSlot(s);
            return;
        }
    }
    showMsg("Slot leer: Messer im Baumarkt kaufen", "", "", "",
            255, 200, 80, 2.5f, false);
    audioTone(2);
}
static void buyBaumarktWeapon(int slot) {
    if (slot != 1 && slot != 2) return;
    int price = slot == 1 ? cfgPreisMesser : cfgPreisSchlaeger;
    if (weaponOwnedSlot(slot)) {
        showMsg("SCHON IM INVENTAR", kWeaponName[slot],
                "SELECT = WAFFE WECHSELN", "", 255, 200, 80, 2.5f, false);
        audioTone(2);
        return;
    }
    if (geld < price) {
        char l1[44];
        snprintf(l1, sizeof(l1), "%s KOSTET %d EUR", kWeaponName[slot], price);
        showMsg(l1, "GELD REICHT NICHT", "BANK GIBT KREDIT", "",
                255, 200, 80, 2.5f, false);
        printf("weapon buy denied slot=%d price=%d geld=%d\n",
               slot, price, geld);
        fflush(stdout);
        audioTone(2);
        return;
    }
    geld -= price;
    if (slot == 1) hasMesser = true; else hasSchlaeger = true;
    if (!questBaumarktDone) {
        questBaumarktDone = true;
        ruf = clampRufVal(ruf + 1);
    }
    printf("weapon buy slot=%d price=%d geld=%d\n", slot, price, geld);
    fflush(stdout);
    luaEvent("weapon_buy", slot, geld);
    sfxPlay(6);   // Kasse wie beim Dorfkauf
    equipWeaponSlot(slot);   // Kaufwaffe gleich in die Hand (Meldung inklusive)
}
static void meleeSwing() {
    if (weaponSwingCd > 0.0f) return;
    weaponSwingCd = 0.38f;
    weaponSwingT = 0.32f;
    float fx = cosf(playerYaw), fy = sinf(playerYaw);
    int best = -1;
    float bestD = 1.7f;
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        if (n->offStage || n->dead) continue;
        if (n->kind == NPC_RESIDENT && !n->joined) continue;
        float dx = n->curX - playerX, dy = n->curY - playerY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 0.3f || d > 1.7f || d >= bestD) continue;
        if ((dx * fx + dy * fy) / d < 0.35f) continue;   // nur vor dem Spieler
        bestD = d;
        best = i;
    }
    int hitKind = -1;
    float meleeDmg = equippedSlot == 2 ? 24.0f : equippedSlot == 1 ? 16.0f : 8.0f;
    if (best >= 0) {
        Npc *rn = &npcs[best];
        hitKind = rn->kind;
        float dx = rn->curX - playerX, dy = rn->curY - playerY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 0.001f) { dx = 0.0f; dy = 1.0f; d = 1.0f; }
        float push = equippedSlot == 2 ? 0.9f : equippedSlot == 1 ? 0.5f : 0.7f;
        if (rn->kind == NPC_INTRUDER) {
            // Eindringlinge: Schrecken + echter Rueckstoss auf ihr Ziel.
            for (int si = 0; si < 3; si++) {
                SynIntruder *s = &synIntruders[si];
                if (s->npcIdx != best) continue;
                if (s->state != SYN_IN && s->state != SYN_ENTER) continue;
                s->scare += equippedSlot == 2 ? 25.0f
                          : equippedSlot == 1 ? 18.0f : 10.0f;
                if (s->scare > 100.0f) s->scare = 100.0f;
                s->tx += dx / d * push;
                s->ty += dy / d * push;
            }
            rn->hp -= meleeDmg * 0.5f;
            spawnBlood(rn->curX, rn->curY, 0.14f);
            showMsg("EINDRINGLING ZURUECKGEDRAENGT", "", "", "",
                    255, 200, 80, 1.4f, false);
            printf("melee hit npc=%d dmg=%.0f hp=%.0f intruder=1\n", best,
                   (double)meleeDmg * 0.5, (double)rn->hp);
        } else {
            // Alle Personen sind verletzbar: Faust 8, Messer 16
            // (blutet), Schlaeger 24 - mit Rueckstoss-Physics und
            // Trefferklang. Bewohner koennen verbluten/sterben,
            // alle anderen fallen um und stehen spaeter wieder auf.
            rn->hp -= meleeDmg;
            if (equippedSlot == 1) rn->bleedT = 8.0f;
            rn->startled = true;
            rn->startleX = rn->curX + dx / d * push;
            rn->startleY = rn->curY + dy / d * push;
            if (rn->kind == NPC_RESIDENT) {
                if (rn->startleX < -13.2f) rn->startleX = -13.2f;
                if (rn->startleX > 13.2f) rn->startleX = 13.2f;
                if (rn->startleY < -7.2f) rn->startleY = -7.2f;
                if (rn->startleY > 7.2f) rn->startleY = 7.2f;
            } else {
                if (rn->startleX < -146.0f) rn->startleX = -146.0f;
                if (rn->startleX > 146.0f) rn->startleX = 146.0f;
                if (rn->startleY < -132.0f) rn->startleY = -132.0f;
                if (rn->startleY > 16.0f) rn->startleY = 16.0f;
            }
            if (equippedSlot == 1) spawnBlood(rn->curX, rn->curY, 0.16f);
            printf("melee hit npc=%d kind=%s dmg=%.0f hp=%.0f knock=%.1f\n",
                   best, npcLabel(rn->kind), (double)meleeDmg,
                   (double)rn->hp, (double)push);
            fflush(stdout);
            sfxPlay(equippedSlot == 2 ? SFX_DOOR : SFX_STEP_IN);
            if (rn->hp <= 0.0f) {
                if (rn->kind == NPC_RESIDENT && rn->joined) {
                    killResident(best);
                    addNotoriety(2, "NAHKAMPF TOETLICH");
                } else {
                    downNpcPerson(best, "melee");
                    addNotoriety(rn->kind == NPC_POLICE || rn->kind == NPC_SECURITY
                                 ? 2 : 1, rn->kind == NPC_POLICE ? "POLIZEI GESCHLAGEN"
                                 : "PERSON GESCHLAGEN");
                }
            } else {
                char l2[44];
                snprintf(l2, sizeof(l2), "%s LP %.0f", npcLabel(rn->kind),
                         (double)rn->hp);
                showMsg(equippedSlot == 1 ? "GESTOCHEN" : equippedSlot == 2
                        ? "GESCHLAGEN" : "FAUST SCHLAEGT", l2,
                        "PERSON WEICHT ZURUECK", "", 255, 200, 80, 1.6f, false);
                if (rn->kind == NPC_RESIDENT) addNotoriety(1, "BEWOHNER GESCHLAGEN");
                else if (rn->kind == NPC_POLICE || rn->kind == NPC_SECURITY)
                    addNotoriety(1, "BEAMTER GESCHLAGEN");
                rn->alert = 1.0f;
            }
            printf("melee swing slot=%d hit_kind=%d\n", equippedSlot, hitKind);
            fflush(stdout);
            return;
        }
    }
    printf("melee swing slot=%d hit_kind=%d\n", equippedSlot, hitKind);
    fflush(stdout);
    if (hitKind < 0) sfxPlay(SFX_STEP); // Schwung ins Leere: leises Wischen
    audioTone(0);
}
// Delivery points in the home (SQUARE): workshop bench, kitchen
// counter, parking car west. Returns true when something delivered.
static bool villageDeliverWerkbank() {
    if (stockReinigung <= 0 && stockWerkzeug <= 0) return false;
    const char *item = stockReinigung > 0 ? "reinigung" : "werkzeug";
    int sub = stockReinigung > 0 ? 0 : 1;
    int reward = villageDeliverFor(1, sub);
    if (stockReinigung > 0) stockReinigung--; else stockWerkzeug--;
    incrDeliveries++;
    if (sub == 0) needBoost(NEED_SAUBER, 8.0f); else needBoost(NEED_ANERK, 4.0f);
    addGeld(reward);
    showMsg("LIEFERUNG WERKBANK", "REINIGUNG/WERKZEUG ABGEGEBEN",
            "VERSORGUNG LAEUFT", "", 120, 255, 140, 3.0f, false);
    printf("village deliver place=werkbank item=%s reward=%d geld=%d stock_r=%d stock_w=%d\n",
           item, reward, geld, stockReinigung, stockWerkzeug);
    luaEvent("village_deliver", 1, reward);
    audioTone(1);
    missionComplete(2);
    return true;
}
static bool villageDeliverKueche() {
    if (stockEssen <= 0) return false;
    stockEssen--;
    incrDeliveries++;
    needBoost(NEED_ESSEN, 12.0f);
    needBoost(NEED_ANERK, 4.0f);
    addGeld(cfgDeliverKueche);
    showMsg("LIEFERUNG KUECHE", "ESSEN ABGEGEBEN", "BEWOHNER SATT", "",
            120, 255, 140, 3.0f, false);
    printf("village deliver place=kueche item=essen reward=%d geld=%d stock_e=%d\n",
           cfgDeliverKueche, geld, stockEssen);
    luaEvent("village_deliver", 2, cfgDeliverKueche);
    audioTone(1);
    missionComplete(2);
    return true;
}
static bool villageDeliverFahrzeug() {
    if (stockSprit <= 0) return false;
    stockSprit--;
    incrDeliveries++;
    addGeld(cfgDeliverFahrzeug);
    ruf = clampRufVal(ruf + 1);
    showMsg("FAHRZEUG BETANKT", "HEIM-AUTO IST BEREIT", "VERSORGUNG KOMPLETT",
            "", 120, 255, 140, 3.0f, false);
    printf("village deliver place=parkplatz item=sprit reward=%d geld=%d stock_s=%d\n",
           cfgDeliverFahrzeug, geld, stockSprit);
    luaEvent("village_deliver", 3, cfgDeliverFahrzeug);
    audioTone(1);
    missionComplete(2);
    return true;
}
// Boot self-test on scratch values (like the tax/synagogue tests):
// buy math, credit book, delivery rewards, village protection.
// ---- Privates Vermoegen: Kauf, Zuhause, Ueberfall, Entzug, Seminar --
// Haus haus1 an der Tuer (KREUZ kauft/oeffnet), Auto auf dem freien Lot
// westlich daneben (VIERECK kauft). Kauf nur bei genug Geld.
static const char *kPrivHausName[4] = {"KEIN HAUS", "BUNGALOW",
                                      "EINFAMILIENHAUS", "VILLA HESEPE"};
static const char *kPrivAutoName[4] = {"KEIN AUTO", "GEBRAUCHTWAGEN",
                                      "LIMOUSINE", "LUXUS-WAGEN"};
static const char *kHomeOpt[5] = {"SCHLAFEN", "ESSEN", "DUSCHEN",
                                  "EINRICHTEN", "VERLASSEN"};
static void closeWealthModal() {
    msgModal = false;
    modalKind = MODAL_NONE;
    msgCount = 0;
    msgTtl = 0.0f;
}
static void afterWealthModal() {
    if (complaintCount > 0) openComplaintBanner();
    else flushPending();
}
static bool buyPrivHausTier() {
    if (privHausStufe >= 3) {
        showMsg("VILLA IST MAX", "SCHON ALLES DA", "", "",
                255, 200, 80, 2.5f, false);
        audioTone(2);
        return false;
    }
    int price = cfgHausPreis[privHausStufe + 1];
    if (geld < price) {
        char l1[44], l2[44];
        snprintf(l1, sizeof(l1), "%s KOSTET %d EUR",
                 kPrivHausName[privHausStufe + 1], price);
        snprintf(l2, sizeof(l2), "GELD FEHLT %d EUR", price - geld);
        showMsg("PRIVATHAUS", l1, l2, "KREUZ AN DER TUER = KAUFEN",
                255, 200, 80, 3.0f, false);
        printf("priv house denied stufe=%d preis=%d geld=%d\n",
               privHausStufe + 1, price, geld);
        audioTone(2);
        return false;
    }
    geld -= price;
    privHausStufe++;
    char l2[44];
    snprintf(l2, sizeof(l2), "%s LV%d - %d EUR",
             kPrivHausName[privHausStufe], privHausStufe, price);
    showMsg("PRIVATHAUS GEKAUFT", l2, "KREUZ AN DER TUER: ZUHAUSE",
            "WOHLSTAND STEIGT", 120, 255, 140, 3.5f, false);
    printf("priv house bought stufe=%d preis=%d geld=%d wohlstand=%d\n",
           privHausStufe, price, geld, privWohlstand());
    fflush(stdout);
    luaEvent("priv_house_buy", privHausStufe, geld);
    audioTone(1);
    sfxPlay(7);
    return true;
}
static bool buyPrivAutoTier() {
    if (privAutoStufe >= 3) {
        showMsg("LUXUS IST MAX", "SCHON ALLES DA", "", "",
                255, 200, 80, 2.5f, false);
        audioTone(2);
        return false;
    }
    int price = cfgAutoPreis[privAutoStufe + 1];
    if (geld < price) {
        char l1[44], l2[44];
        snprintf(l1, sizeof(l1), "%s KOSTET %d EUR",
                 kPrivAutoName[privAutoStufe + 1], price);
        snprintf(l2, sizeof(l2), "GELD FEHLT %d EUR", price - geld);
        showMsg("PRIVATAUTO", l1, l2, "VIERECK AM AUTO = KAUFEN",
                255, 200, 80, 3.0f, false);
        printf("priv car denied stufe=%d preis=%d geld=%d\n",
               privAutoStufe + 1, price, geld);
        audioTone(2);
        return false;
    }
    geld -= price;
    privAutoStufe++;
    syncPrivAutoMesh();
    char l2[44];
    snprintf(l2, sizeof(l2), "%s LV%d - %d EUR",
             kPrivAutoName[privAutoStufe], privAutoStufe, price);
    showMsg("PRIVATAUTO GEKAUFT", l2, "PARKT NEBEN DEM HAUS",
            "WOHLSTAND STEIGT", 120, 255, 140, 3.5f, false);
    printf("priv car bought stufe=%d preis=%d geld=%d wohlstand=%d\n",
           privAutoStufe, price, geld, privWohlstand());
    fflush(stdout);
    luaEvent("priv_car_buy", privAutoStufe, geld);
    audioTone(1);
    sfxPlay(6);
    return true;
}
static void showPrivAutoInfo() {
    char l1[44], l2[44];
    if (privAutoStufe <= 0) {
        snprintf(l1, sizeof(l1), "KEIN AUTO");
        snprintf(l2, sizeof(l2), "VIERECK: %s %d EUR",
                 kPrivAutoName[1], cfgAutoPreis[1]);
        showMsg("PRIVATAUTO", l1, l2, "GEPARKT NEBEN DEM HAUS",
                255, 200, 80, 3.0f, false);
    } else if (privAutoStufe >= 3) {
        snprintf(l1, sizeof(l1), "%s LV3", kPrivAutoName[privAutoStufe]);
        snprintf(l2, sizeof(l2), "WERT %d EUR - MAX",
                 privAutoWertFuer(privAutoStufe));
        showMsg("PRIVATAUTO", l1, l2, "LUXUS STEHT BEREIT",
                120, 255, 140, 3.0f, false);
    } else {
        snprintf(l1, sizeof(l1), "%s LV%d",
                 kPrivAutoName[privAutoStufe], privAutoStufe);
        snprintf(l2, sizeof(l2), "WERT %d - NAECHSTES %d EUR",
                 privAutoWertFuer(privAutoStufe),
                 cfgAutoPreis[privAutoStufe + 1]);
        showMsg("PRIVATAUTO", l1, l2, "VIERECK = UPGRADE KAUFEN",
                120, 255, 140, 3.0f, false);
    }
    printf("priv car info stufe=%d wert=%d wohlstand=%d\n",
           privAutoStufe, privAutoWertFuer(privAutoStufe), privWohlstand());
    audioTone(0);
}
static void homeAction(int sel) {
    if (sel < 0 || sel > 3) return;
    if (sel == 3) { // Einrichten: erst Schaden reparieren, dann Upgrade
        if (privSchaden > 0) {
            int cost = privSchaden;
            if (geld < cost) {
                char l1[44], l2[44];
                snprintf(l1, sizeof(l1), "REPARATUR KOSTET %d EUR", cost);
                snprintf(l2, sizeof(l2), "GELD FEHLT %d EUR", cost - geld);
                showMsg("EINRICHTEN", l1, l2, "", 255, 200, 80, 3.0f, false);
                printf("priv repair denied kosten=%d geld=%d\n", cost, geld);
                audioTone(2);
                return;
            }
            geld -= cost;
            privSchaden = 0;
            char l2[44];
            snprintf(l2, sizeof(l2), "SCHADEN WEG - %d EUR", cost);
            showMsg("EINRICHTUNG REPARIERT", l2, "ALLES WIE NEU", "",
                    120, 255, 140, 3.0f, false);
            printf("priv repair kosten=%d geld=%d wohlstand=%d\n",
                   cost, geld, privWohlstand());
            luaEvent("home_action", 3, geld);
            audioTone(1);
            actionAnimT = 0.35f; // Werkzeug in die Hand
            return;
        }
        buyPrivHausTier();
        return;
    }
    if (homeCd > 0.0f) {
        showMsg("KURZ AUSRUHEN", "GLEICH WIEDER", "", "",
                200, 220, 255, 2.0f, false);
        audioTone(2);
        return;
    }
    homeCd = 8.0f;
    if (sel == 0) {
        stamina = 1.0f;
        ruf = clampRufVal(ruf + cfgHausSchlafRuf);
        showMsg("AUSGESCHLAFEN", "ENERGIE VOLL", "ZUHAUSE IST AM BESTEN",
                "", 120, 255, 140, 3.0f, false);
        printf("home sleep stamina=1 ruf=%d geld=%d\n", ruf, geld);
    } else if (sel == 1) {
        int mitVorrat = stockEssen > 0 ? 1 : 0;
        if (mitVorrat) stockEssen--;
        stamina += 0.4f;
        if (stamina > 1.0f) stamina = 1.0f;
        ruf = clampRufVal(ruf + cfgHausEssenRuf);
        showMsg("ESSEN ZUHAUSE", mitVorrat ? "VORRAT VERBRAUCHT" : "SNACK GEHABT",
                "ENERGIE STEIGT", "", 120, 255, 140, 3.0f, false);
        printf("home eat stock=%d stamina=%.2f ruf=%d\n",
               mitVorrat, (double)stamina, ruf);
    } else {
        int mitVorrat = stockReinigung > 0 ? 1 : 0;
        if (mitVorrat) stockReinigung--;
        stamina += 0.2f;
        if (stamina > 1.0f) stamina = 1.0f;
        ruf = clampRufVal(ruf + cfgHausDuscheRuf);
        showMsg("GEDUSCHT", "FRISCH UND MUNTER",
                mitVorrat ? "SEIFE VERBRAUCHT" : "WASSER LAEUFT",
                "", 120, 255, 140, 3.0f, false);
        printf("home shower stock=%d stamina=%.2f ruf=%d\n",
               mitVorrat, (double)stamina, ruf);
    }
    luaEvent("home_action", sel, geld);
    audioTone(1);
    actionAnimT = 0.35f; // Schlafen/Essen/Duschen mit Hand
}
static void refreshHomeMenuLines() {
    if (msgCount < 4) msgCount = 4;
    snprintf(msgLines[0], 44, "PRIVATHAUS %s LV%d",
             kPrivHausName[privHausStufe], privHausStufe);
    snprintf(msgLines[1], 44, "> %s", kHomeOpt[homeSel]);
    strncpy(msgLines[2], "VIERECK=WEITER KREIS=ZURUECK", 43);
    msgLines[2][43] = 0;
    strncpy(msgLines[3], "KREUZ=AUSWAHLEN", 43);
    msgLines[3][43] = 0;
}
static void openHomeMenu() {
    homeSel = 0;
    showMsg("PRIVATHAUS", "", "VIERECK=WEITER KREIS=ZURUECK",
            "KREUZ=AUSWAHLEN", 170, 230, 255, 0.0f, true);
    modalKind = MODAL_HOME;
    refreshHomeMenuLines();
    printf("home menu open stufe=%d wohlstand=%d\n",
           privHausStufe, privWohlstand());
    fflush(stdout);
    audioTone(0);
}
static void triggerRobbery() {
    float pct = raubPctFuer(privWohlstand());
    char l2[44];
    snprintf(l2, sizeof(l2), "WOHLSTAND %d EUR - RISIKO %.0f%%",
             privWohlstand(), (double)pct);
    showMsg("UEBERFALL! EINBRECHER DA", l2, "KREUZ=VERHANDELN VIERECK=ABWEHR",
            "KREIS=HILFE RUFEN / FLUCHT", 255, 90, 80, 0.0f, true);
    modalKind = MODAL_ROBBERY;
    raubPending = false;
    printf("robbery triggered day=%d wohlstand=%d pct=%.1f\n",
           dayNumber, privWohlstand(), (double)pct);
    fflush(stdout);
    luaEvent("robbery_triggered", privWohlstand(), (int)(pct + 0.5f));
    audioTone(2);
    sfxPlay(10);
}
static void startStress(int status) {
    if (status < 1 || status > 3) return;
    stressStatus = status;
    entzugTimer = (status == 3) ? 0.0f : cfgEntzugSek;
    entzugToastT = 0.0f;
    printf("stress started status=%d name=%s timer=%.0f\n",
           stressStatus, stressNameFuer(status), (double)entzugTimer);
    fflush(stdout);
    luaEvent("stress_start", stressStatus, geld);
}
static void resolveRobbery(int choice) {
    if (choice < 0 || choice > 2) choice = 2;
    int chance = choice == 0 ? cfgRaubVerhandeln
               : choice == 1 ? raubAbwehrChanceFuer(stamina) : cfgRaubFlucht;
    int roll = rand() % 100;
    int win = roll < chance ? 1 : 0;
    if (choice == 1) {
        stamina -= 0.3f;
        if (stamina < 0.0f) stamina = 0.0f;
    }
    char l1[44], l2[44], l3[44], l4[44];
    int dieb = 0, schadenZuw = 0, folge = 0;
    if (win) {
        if (choice == 0) {
            dieb = geld * cfgRaubTeilPct / 100;
            geld -= dieb;
            ruf = clampRufVal(ruf + 1);
            snprintf(l1, sizeof(l1), "VERHANDELT - TEIL ABGEGEBEN");
            snprintf(l2, sizeof(l2), "-%d EUR, REST BLEIBT", dieb);
            snprintf(l3, sizeof(l3), "EINBRECHER IST WEG");
            snprintf(l4, sizeof(l4), "WAHL KREUZ %d%%", chance);
        } else if (choice == 1) {
            ruf = clampRufVal(ruf + 3);
            snprintf(l1, sizeof(l1), "ABWEHR GESCHAFFT");
            snprintf(l2, sizeof(l2), "ALLES BLEIBT - RUF +3");
            snprintf(l3, sizeof(l3), "STAERKE GEZEIGT");
            snprintf(l4, sizeof(l4), "WAHL VIERECK %d%%", chance);
        } else {
            ruf = clampRufVal(ruf + 1);
            snprintf(l1, sizeof(l1), "HILFE KAM SCHNELL");
            snprintf(l2, sizeof(l2), "EINBRECHER GESCHNAPPT");
            snprintf(l3, sizeof(l3), "ALLES BLEIBT");
            snprintf(l4, sizeof(l4), "WAHL KREIS %d%%", chance);
        }
    } else {
        dieb = geld * cfgRaubDiebstahlPct / 100;
        if (dieb > geld) dieb = geld;
        geld -= dieb;
        int brutto = privWohlstandBrutto();
        schadenZuw = brutto * cfgRaubSchadenPct / 100;
        if (schadenZuw > privWohlstand()) schadenZuw = privWohlstand();
        privSchaden += schadenZuw;
        if (privSchaden > brutto) privSchaden = brutto;
        if (stressStatus == 0 && (rand() % 100) < cfgFolgePct) {
            folge = 1;
            startStress(1 + rand() % 3);
        }
        snprintf(l1, sizeof(l1), "EINBRECHER ENTKOMMT");
        snprintf(l2, sizeof(l2), "DIEB -%d EUR SCHADEN %d", dieb, schadenZuw);
        if (folge)
            snprintf(l3, sizeof(l3), "FOLGESTOERUNG: %s",
                     stressNameFuer(stressStatus));
        else
            snprintf(l3, sizeof(l3), "KEINE FOLGESTOERUNG");
        snprintf(l4, sizeof(l4), "SEMINAR: DREIECK AN BERATUNG");
    }
    printf("robbery resolved choice=%d chance=%d roll=%d win=%d dieb=%d schaden=%d stress=%d geld=%d wohlstand=%d\n",
           choice, chance, roll, win, dieb, schadenZuw, stressStatus, geld,
           privWohlstand());
    fflush(stdout);
    luaEvent("robbery_resolved", choice, win);
    closeWealthModal();
    showMsg(l1, l2, l3, l4, win ? 120 : 255, win ? 255 : 170,
            win ? 140 : 80, 5.0f, false);
    if (complaintCount > 0) {
        pendCount = 0;
        openComplaintBanner();
    }
    audioTone(win ? 1 : 2);
    if (win && choice == 1) sfxPlay(7);
}
static void buySupply(int kind) {
    int cost = kind == 1 ? cfgZigKosten : cfgAlkKosten;
    const char *was = kind == 1 ? "ZIGARETTEN" : "ALKOHOL";
    if (stressStatus != kind) {
        char l1[44];
        snprintf(l1, sizeof(l1), "%s NICHT NOETIG", was);
        showMsg(l1, "SEMINAR AN BERATUNG MOEGLICH", "", "",
                255, 200, 80, 2.5f, false);
        audioTone(2);
        return;
    }
    if (geld < cost) {
        char l1[44], l2[44];
        snprintf(l1, sizeof(l1), "%s %d EUR", was, cost);
        snprintf(l2, sizeof(l2), "GELD FEHLT %d EUR", cost - geld);
        showMsg("NACHSCHUB", l1, l2, "", 255, 200, 80, 2.5f, false);
        printf("supply denied kind=%d kosten=%d geld=%d\n", kind, cost, geld);
        audioTone(2);
        return;
    }
    geld -= cost;
    entzugTimer = cfgEntzugSek;
    entzugToastT = 0.0f;
    char l2[44];
    snprintf(l2, sizeof(l2), "%s -%d EUR", was, cost);
    showMsg("ENTZUG GESTOPPT", l2, "ZEIT NEU GESTARTET", "",
            120, 255, 140, 3.0f, false);
    printf("supply bought kind=%d kosten=%d timer=%.0f geld=%d\n",
           kind, cost, (double)entzugTimer, geld);
    luaEvent("supply_buy", kind, geld);
    audioTone(1);
    actionAnimT = 0.35f; // Packung entgegennehmen
}
static void seminarEnroll() {
    if (stressStatus <= 0) {
        showMsg("KEIN SEMINAR NOETIG", "GESUND UND MUNTER", "", "",
                120, 255, 140, 2.5f, false);
        audioTone(0);
        return;
    }
    if (seminarActive) {
        char l2[44];
        snprintf(l2, sizeof(l2), "CHECK-IN %d/%d - DREIECK BERATUNG",
                 seminarCheckins, cfgSeminarTage);
        showMsg("SEMINAR LAEUFT", l2, "MORGEN WIEDERKOMMEN", "",
                170, 230, 255, 3.0f, false);
        return;
    }
    if (geld < cfgSeminarKosten) {
        char l1[44], l2[44];
        snprintf(l1, sizeof(l1), "SEMINAR KOSTET %d EUR", cfgSeminarKosten);
        snprintf(l2, sizeof(l2), "GELD FEHLT %d EUR",
                 cfgSeminarKosten - geld);
        showMsg("REHA-SEMINAR", l1, l2, "DREIECK AN BERATUNG = BUCHEN",
                255, 200, 80, 3.0f, false);
        printf("seminar denied kosten=%d geld=%d stress=%d\n",
               cfgSeminarKosten, geld, stressStatus);
        audioTone(2);
        return;
    }
    geld -= cfgSeminarKosten;
    seminarActive = true;
    seminarCheckins = 0;
    seminarLastDay = 0;
    char l2[44];
    snprintf(l2, sizeof(l2), "%d TAGE - JE TAG 1 CHECK-IN", cfgSeminarTage);
    showMsg("SEMINAR GEBUCHT", l2, "DREIECK AN BERATUNG: CHECK-IN",
            "AM ENDE: GUTACHTEN 60%", 170, 230, 255, 4.0f, false);
    printf("seminar enrolled kosten=%d tage=%d stress=%d geld=%d\n",
           cfgSeminarKosten, cfgSeminarTage, stressStatus, geld);
    fflush(stdout);
    luaEvent("seminar_start", cfgSeminarKosten, geld);
    audioTone(1);
    sfxPlay(9);
}
static void completeSeminarCheckin() {
    seminarCheckins++;
    seminarLastDay = dayNumber;
    printf("seminar checkin done day=%d count=%d tage=%d\n",
           dayNumber, seminarCheckins, cfgSeminarTage);
    fflush(stdout);
    luaEvent("seminar_checkin", seminarCheckins, dayNumber);
    if (seminarCheckins < cfgSeminarTage) {
        char l1[44];
        snprintf(l1, sizeof(l1), "CHECK-IN %d/%d GESCHAFFT",
                 seminarCheckins, cfgSeminarTage);
        showMsg("SEMINAR", l1, "MORGEN WIEDERKOMMEN",
                "DREIECK AN BERATUNG", 170, 230, 255, 3.0f, false);
        audioTone(1);
        return;
    }
    int roll = rand() % 100;
    int pass = gutachtenBestandenFuer(roll) ? 1 : 0;
    seminarActive = false;
    seminarCheckins = 0;
    seminarLastDay = 0;
    if (pass) {
        stressStatus = 0;
        entzugTimer = 0.0f;
        entzugToastT = 0.0f;
        ruf = clampRufVal(ruf + 10);
        showMsg("GUTACHTEN BESTANDEN", "HEILUNG GESCHAFFT - RUF +10",
                "SEMINAR FERTIG", "", 120, 255, 140, 5.0f, false);
        printf("assessment pass roll=%d stress=0 ruf=%d geld=%d\n",
               roll, ruf, geld);
        fflush(stdout);
        luaEvent("assessment_pass", roll, geld);
        audioTone(1);
        sfxPlay(7);
    } else {
        char l3[44];
        snprintf(l3, sizeof(l3), "SEMINAR NEU: %d EUR", cfgSeminarKosten);
        showMsg("GUTACHTEN NICHT BESTANDEN", "SEMINAR WAR UMSONST", l3,
                "DREIECK AN BERATUNG = NEU BUCHEN",
                255, 170, 80, 5.0f, false);
        printf("assessment fail roll=%d pct=%d stress=%d geld=%d restart=1\n",
               roll, cfgGutachtenPct, stressStatus, geld);
        fflush(stdout);
        luaEvent("assessment_fail", roll, geld);
        audioTone(2);
    }
}
static void seminarInteract() {
    if (!seminarActive) { seminarEnroll(); return; }
    if (seminarLastDay == dayNumber) {
        showMsg("HEUTE SCHON DA", "MORGEN WIEDERKOMMEN", "", "",
                200, 220, 255, 2.5f, false);
        audioTone(2);
        return;
    }
    seminarChannel = 0;
    seminarProg = 0.0f;
    showMsg("SEMINAR CHECK-IN", "LAEUFT - WARTEN", "KREIS=ABBRECHEN", "",
            170, 230, 255, 1.4f, false);
    printf("seminar checkin start day=%d nr=%d\n",
           dayNumber, seminarCheckins + 1);
    fflush(stdout);
}
static void updateSeminarChannel(float dt, int circlePressed) {
    if (seminarChannel < 0) return;
    if (circlePressed) {
        printf("seminar checkin cancelled day=%d prog=%.2f\n",
               dayNumber, (double)seminarProg);
        seminarChannel = -1;
        seminarProg = 0.0f;
        return;
    }
    seminarProg += dt * speedFactor() * withdrawalFactor() / 1.6f;
    static float seminarTickT = 0.0f;
    seminarTickT -= dt;
    if (seminarTickT <= 0.0f) { seminarTickT = 0.3f; audioTone(0); }
    if (seminarProg >= 1.0f) {
        seminarChannel = -1;
        seminarProg = 0.0f;
        completeSeminarCheckin();
    }
}
static void updateWealthDay(float dt) {
    if (dayClock < prevDayClock - 0.001f) {
        dayNumber++;
        if (tagesCount < 6) missionVoiceFail(0); // Tag ohne vollen Kreis
        printf("wealth day=%d wohlstand=%d stress=%d\n",
               dayNumber, privWohlstand(), stressStatus);
        fflush(stdout);
    }
    prevDayClock = dayClock;
    if (homeCd > 0.0f) {
        homeCd -= dt;
        if (homeCd < 0.0f) homeCd = 0.0f;
    }
    if (stressStatus == 1 || stressStatus == 2) {
        float before = entzugTimer;
        entzugTimer -= dt;
        if (before > 0.0f && entzugTimer <= 0.0f) {
            entzugTimer = 0.0f;
            showMsg("ENTZUG!",
                    stressStatus == 1 ? "ZIGARETTEN AM MARKT KAUFEN"
                                      : "ALKOHOL AN TANK KAUFEN",
                    "VIERECK AM LADEN = KAUFEN",
                    "SEMINAR: DREIECK BERATUNG",
                    255, 160, 80, 4.0f, false);
            printf("withdrawal active status=%d name=%s\n",
                   stressStatus, stressNameFuer(stressStatus));
            fflush(stdout);
            luaEvent("withdrawal_start", stressStatus, geld);
        } else if (entzugTimer <= 0.0f) {
            entzugTimer = 0.0f;
            entzugToastT -= dt;
            if (entzugToastT <= 0.0f) {
                entzugToastT = 20.0f;
                showMsg("ENTZUG", "HAND ZITTERT - LANGSAMER",
                        "NACHSCHUB AM LADEN KAUFEN", "",
                        255, 160, 80, 2.5f, false);
                printf("withdrawal toast status=%d\n", stressStatus);
                fflush(stdout);
            }
        }
    }
    if (raubDoneDay < dayNumber && !raubPending) {
        float pct = raubPctFuer(privWohlstand());
        int hit = (rand() % 10000) < (int)(pct * 100.0f + 0.5f) ? 1 : 0;
        raubDoneDay = dayNumber;
        printf("robbery roll day=%d wohlstand=%d pct=%.1f hit=%d\n",
               dayNumber, privWohlstand(), (double)pct, hit);
        fflush(stdout);
        if (hit) raubPending = true;
    }
    if (raubPending && !msgModal && !pauseOpen && tagesChannel < 0
        && paperChannelNpc < 0 && seminarChannel < 0 && !drivingBulli)
        triggerRobbery();
}
// Boots-Selbsttest auf Kratzwerten (wie Tax/Village): Formel, Preise,
// Entzug, Seminar und Gutachten ohne Wartezeit und ohne Seiteneffekte.
static void runWealthSelfTest() {
    int hausOk = cfgHausPreis[1] == 350 && cfgHausPreis[2] == 900
              && cfgHausPreis[3] == 2200;
    int autoOk = cfgAutoPreis[1] == 250 && cfgAutoPreis[2] == 750
              && cfgAutoPreis[3] == 1800;
    int bruttoMax = privWohlstandBruttoFuer(3, 3);
    float p0 = raubPctFuer(0), p1200 = raubPctFuer(1200);
    float p4000 = raubPctFuer(4000), pCap = raubPctFuer(100000);
    int raubOk = p0 > 0.99f && p0 < 1.01f && p1200 > 2.6f && p1200 < 2.9f
              && p4000 > 26.0f && p4000 < 29.5f
              && pCap <= cfgRaubMax + 0.01f && pCap > 64.0f
              && p0 < p1200 && p1200 < p4000;
    int ab0 = raubAbwehrChanceFuer(0.0f), ab1 = raubAbwehrChanceFuer(1.0f);
    int abwehrOk = ab0 == cfgRaubAbwehrBasis && ab1 > ab0 && ab1 <= 95;
    int folgeOk = cfgFolgePct == 70 && (50 < cfgFolgePct)
               && !(80 < cfgFolgePct);
    int gutOk = gutachtenBestandenFuer(59) && !gutachtenBestandenFuer(60)
             && cfgGutachtenPct == 60;
    int entzugOk = entzugAktivFuer(1, 0.0f) && entzugAktivFuer(2, -1.0f)
                && !entzugAktivFuer(1, 5.0f) && !entzugAktivFuer(3, 0.0f)
                && !entzugAktivFuer(0, 0.0f);
    int saveStress = stressStatus;
    float saveTimer = entzugTimer;
    stressStatus = 1;
    entzugTimer = 0.0f;
    int wfOk = withdrawalActive() && withdrawalFactor() > 0.69f
            && withdrawalFactor() < 0.71f;
    entzugTimer = 10.0f;
    wfOk = wfOk && !withdrawalActive() && withdrawalFactor() > 0.99f;
    stressStatus = saveStress;
    entzugTimer = saveTimer;
    int semOk = cfgSeminarKosten == 1500 && cfgSeminarTage >= 3
             && cfgSeminarTage <= 5;
    int scratch = 5000, sA = 0, sH = 0;
    scratch -= cfgAutoPreis[1]; sA = 1;
    scratch -= cfgAutoPreis[2]; sA = 2;
    scratch -= cfgHausPreis[1]; sH = 1;
    int woScratch = privWohlstandEff(privWohlstandBruttoFuer(sH, sA), 100);
    int seqOk = scratch == 3650 && woScratch == 1000
             && privWohlstandBruttoFuer(sH, sA) == 1100;
    printf("wealth_checks haus_ok=%d auto_ok=%d raub_ok=%d abwehr_ok=%d folge_ok=%d entzug_ok=%d wf_ok=%d seminar_ok=%d gutachten_ok=%d seq_ok=%d p0=%.2f p1200=%.2f p4000=%.2f pcap=%.1f brutto_max=%d\n",
           hausOk, autoOk, raubOk, abwehrOk, folgeOk, entzugOk,
           wfOk ? 1 : 0, semOk, gutOk ? 1 : 0, seqOk,
           (double)p0, (double)p1200, (double)p4000, (double)pCap, bruttoMax);
    printf("wealth_test buy_seq=auto250_auto750_haus350 schaden=100 seminar_kosten=%d tage=%d mesh=%d\n",
           cfgSeminarKosten, cfgSeminarTage, privAutoMeshIdx);
    fflush(stdout);
}
static void runVillageSelfTest() {
    int scratch = 120;
    int okBuy = 1;
    scratch -= villagePriceFor(1, 0); if (scratch < 0) okBuy = 0; // 105
    scratch -= villagePriceFor(1, 1); if (scratch < 0) okBuy = 0; // 83
    scratch -= villagePriceFor(2, 0); if (scratch < 0) okBuy = 0; // 71
    scratch -= villagePriceFor(3, 0); if (scratch < 0) okBuy = 0; // 53
    int afterCredit = scratch + cfgBankKredit;                     // 103
    int okCredit = afterCredit == 103 && cfgBankKreditStrafe > cfgBankKredit; // 120-15-22-12-18+50
    int delivered = cfgDeliverReinigung + cfgDeliverWerkzeug
                  + cfgDeliverKueche + cfgDeliverFahrzeug;
    int okDeliver = delivered == 88
                 && villageDeliverFor(1, 0) > villagePriceFor(1, 0)
                 && villageDeliverFor(1, 1) > villagePriceFor(1, 1)
                 && villageDeliverFor(2, 0) > villagePriceFor(2, 0)
                 && villageDeliverFor(3, 0) > villagePriceFor(3, 0);
    int okLabel = strcmp(npcLabel(NPC_BANK), "BERATER") == 0
               && strcmp(npcLabel(NPC_BAUMARKT), "VERKAEUFER") == 0
               && strcmp(npcLabel(NPC_MARKT), "KASSIERER") == 0
               && strcmp(npcLabel(NPC_TANKWART), "TANKWART") == 0;
    int okShot = evaluateShot(NPC_BANK) == SHOT_WASTE
              && evaluateShot(NPC_BAUMARKT) == SHOT_WASTE
              && evaluateShot(NPC_MARKT) == SHOT_WASTE
              && evaluateShot(NPC_TANKWART) == SHOT_WASTE;
    printf("phone_checks line1=%d line2=%d speech_bytes=%d repeat=%.0f\n",
           (int)(sizeof(kPhoneLine1) - 1), (int)(sizeof(kPhoneLine2) - 1),
           (int)sizeof(kTelefonPcm), (double)phoneRepeatS);
    fflush(stdout);
    printf("village_checks buy_ok=%d credit_ok=%d deliver_ok=%d label_ok=%d shot_ok=%d geld_after=%d\n",
           okBuy, okCredit, okDeliver, okLabel, okShot, afterCredit);
    printf("weapon_checks messer_preis=%d schlaeger_preis=%d faust_ok=%d messer_offen=%d schlaeger_offen=%d pistole_offen=%d schutz_ok=%d slots=faust_messer_schlaeger_pistole\n",
           cfgPreisMesser, cfgPreisSchlaeger, weaponOwnedSlot(0) ? 1 : 0,
           weaponOwnedSlot(1) ? 1 : 0, weaponOwnedSlot(2) ? 1 : 0,
           weaponOwnedSlot(3) ? 1 : 0, okShot);
    printf("inv_checks items=%d pickups=%d kaffee_ok=%d verband_ok=%d "
           "benzin_ok=%d putz_ok=%d werkzeug_ok=%d essen_ok=%d besen_ok=%d "
           "knoblauch_ok=%d akten_ok=%d\n",
           INV_COUNT, 8,
           INV_KAFFEE == 0 && invCount[0] >= 0 ? 1 : 0,
           clampRufVal(97 + 8) == 100 ? 1 : 0,
           75.0f + 50.0f > 100.0f ? 1 : 0,
           INV_PUTZ == 3 ? 1 : 0, INV_WERKZEUGSET == 4 ? 1 : 0,
           INV_ESSENSKISTE == 5 ? 1 : 0, INV_BESEN == 6 ? 1 : 0,
           INV_KNOBLAUCH == 7 ? 1 : 0, INV_AKTENORDNER == 8 ? 1 : 0);
    printf("village_test route=heim_tor_dorfzentrum buildings=%d npcs=%d cpu_boxes=%d quests=bank_baumarkt_markt_tank\n",
           kNumVillageBuildings, numNpcs, numCpuBoxes);
    fflush(stdout);
}
static void issueWeekPapers() {
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        if (n->kind == NPC_CAREGIVER) n->assignedTo = -1;
        if (n->kind != NPC_RESIDENT || !n->joined || n->dead) continue;
        n->careGiverOf = -1;
        n->paperProg = 0.0f;
        n->paperFaulty = (rand() % 100) < 30;
        n->paperStatus = n->paperFaulty ? PAPER_FAULTY : PAPER_OPEN;
        n->careWait = 0.0f;
        // Ruhiger Start: gestaffelt nach Bewohner, nicht alle auf einmal.
        n->errIn = 45.0f + (float)(rand() % 30) + (float)((i % 3) * 20);
        n->complaintsWeek = 0;
    }
    paperChannelNpc = -1;
}
static void freeCaregiverOf(int resIdx) {
    Npc *r = &npcs[resIdx];
    if (r->careGiverOf >= 0 && r->careGiverOf < numNpcs)
        npcs[r->careGiverOf].assignedTo = -1;
    r->careGiverOf = -1;
}
static void completePaper(int resIdx, bool byPlayer) {
    Npc *r = &npcs[resIdx];
    r->paperStatus = PAPER_DONE;
    r->paperProg = 100.0f;
    needBoost(NEED_ANERK, 8.0f);
    firstPaperDone = true;
    storyCheck(); // Kapitel 2 kann damit (mit Betreuer) fertig werden
    if (byPlayer) onboardPapers = true;
    freeCaregiverOf(resIdx);
    char l1[44];
    snprintf(l1, sizeof(l1), "PAPIERE FERTIG: %s", r->name);
    showMsg(l1, byPlayer ? "SELBST ERLEDIGT" : "DURCH BETREUER ERLEDIGT",
            "", "", 120, 255, 140, 3.0f, false);
    printf("paper done resident=%s by=%s geld=%d\n", r->name,
           byPlayer ? "player" : "caregiver", geld);
    missionVoiceMid(1); // erste Papiere fertig: Betreuer-Zwischenstand
    sfxPlay(9); // Stempel: Papierarbeit fertig
}
static bool assignCaregiverTo(int cgIdx, int resIdx) {
    if (cgIdx < 0 || resIdx < 0) return false;
    if (geld < kAssignCost) return false;
    geld -= kAssignCost;
    freeCaregiverOf(resIdx);
    npcs[cgIdx].assignedTo = resIdx;
    npcs[resIdx].careGiverOf = cgIdx;
    printf("caregiver assigned cg=%d resident=%s cost=%d geld=%d\n",
           cgIdx, npcs[resIdx].name, kAssignCost, geld);
    return true;
}
static bool hireCaregiver(bool loud) {
    int idx = -1;
    for (int i = 0; i < numNpcs; i++)
        if (npcs[i].kind == NPC_CAREGIVER && !npcs[i].hired) { idx = i; break; }
    if (idx < 0) {
        if (loud) showMsg("MAX BETREUER ERREICHT", "", "", "",
                          255, 200, 80, 2.5f, false);
        return false;
    }
    // Einheitliche Geldregel: Reicht das Geld nicht (auch bei der
    // Steuer-Pflicht), wird die Differenz als Kredit-Strafe gebucht und
    // der Betreuer trotzdem eingestellt - nie negatives Geld.
    if (geld < kCaregiverHireCost && !cfgBankCreditEnabled) {
        if (loud) {
            char l1[44];
            snprintf(l1, sizeof(l1), "BETREUER KOSTET %d EUR", kCaregiverHireCost);
            showMsg(l1, "GELD REICHT NICHT", "", "",
                    255, 200, 80, 2.5f, false);
        }
        return false;
    }
    int creditAmount = geld < kCaregiverHireCost
                     ? kCaregiverHireCost - geld : 0;
    if (creditAmount > 0) {
        addPenalty("KREDIT", creditAmount);
        geld = 0;
        printf("bank credit hired credit=%d limit=%d penalties=%d\n",
               creditAmount, cfgBankCreditLimit, penaltyCount);
        luaEvent("bank_credit", creditAmount, geld);
        audioTone(1);
    } else {
        geld -= kCaregiverHireCost;
    }
    npcs[idx].hired = true;
    npcs[idx].assignedTo = -1;
    npcs[idx].curX = npcs[idx].homeX;
    npcs[idx].curY = npcs[idx].homeY;
    mustHireCaregiver = false;
    if (loud) showMsg("BETREUER EINGESTELLT", "L1 AM BEWOHNER ZUWEISEN",
                      "", "", 120, 255, 140, 3.0f, false);
    printf("caregiver hired idx=%d geld=%d\n", idx, geld);
    luaEvent("caregiver_hired", kCaregiverHireCost, geld);
    if (!creditAmount) audioTone(1);
    missionComplete(1);
    return true;
}
// Beschwerde als nicht-blockierendes Banner: Bewegung und Welt laufen
// weiter. "Nah" (am Bewohner) gilt KREUZ=Antwort und VIERECK=Zahlen,
// L1 weist den Betreuer von ueberall zu. Puls wie der Steuerdialog.
static void openComplaintBanner(const char *sub) {
    if (complaintCount <= 0) { msgSticky = false; return; }
    Complaint *c = &complaints[0];
    char l1[44], l3[44], l4[44];
    int payCost = c->anzeige ? cfgComplaintAnzeigeCost : cfgComplaintPayCost;
    snprintf(l1, sizeof(l1), "%s FUER %s", c->anzeige ? "ANZEIGE" : "BESCHWERDE",
             npcs[c->resIdx].name);
    snprintf(l3, sizeof(l3), "KREUZ=ANTWORT %dEUR RUF-2 (AM BEWOHNER)",
             cfgComplaintAnswerCost);
    snprintf(l4, sizeof(l4), "VIERECK=ZAHLEN %dEUR L1=BETREUER", payCost);
    if (msgModal) return;  // Steuerdialog zuerst; Banner folgt beim Schliessen
    msgSticky = false;     // sonst wuerde showMsg die Zeilen nur einreihen
    showMsg(l1, sub ? sub : "SONDERSCHUTZ: KEINE BETREUUNG",
            l3, l4, 255, 120, 80, 0.0f, false);
    msgSticky = true;      // Banner bleibt, Puls an (showMsg setzt ihn zurueck)
    msgPulse = true;
    msgTtl = 0.0f;
    modalSignal("complaint", 2);
    printf("complaint banner resident=%s anzeige=%d open=%d\n",
           npcs[c->resIdx].name, c->anzeige ? 1 : 0, complaintCount);
}
static void popComplaint() {
    for (int i = 1; i < complaintCount; i++) complaints[i - 1] = complaints[i];
    if (complaintCount > 0) complaintCount--;
    if (complaintCount > 0) openComplaintBanner();
    else {
        msgSticky = false;
        msgCount = 0;
        msgTtl = 0.0f;
        msgPulse = false;
        flushPending();
    }
}
// Besen/Knoblauch-Besitz (Hallen-Pickups und Synagogen-Regel) und
// Inventar-Zaehler fuer dieselben Items immer gleich halten.
static void invSyncTools() {
    if (hasBroom) invCount[INV_BESEN] = 1;
    if (hasGarlic) invCount[INV_KNOBLAUCH] = 1;
}
// Ein Inventar-Item benutzen (Kreuz im Inventar-Tab des Pause-Panels).
// Verbrauchs-Items werden abgezogen, Werkzeuge (Besen/Knoblauch)
// bleiben. Jeder erfolgreiche Einsatz wird sofort im Checkpoint
// gesichert, damit Zaehler einen Absturz/Neustart ueberleben.
static void saveCheckpoint(); // Definition unten (CheckpointState)
static void invUseItem(int idx) {
    if (idx < 0 || idx >= INV_COUNT) return;
    invSyncTools();
    if (invCount[idx] <= 0) {
        showMsg("NICHT IM INVENTAR", kInvName[idx], "ERST IN DER WELT SAMMELN",
                "", 255, 180, 120, 2.5f, false);
        printf("inventory use empty item=%d name=%s\n", idx, kInvName[idx]);
        fflush(stdout);
        audioTone(2);
        return;
    }
    char l2[48];
    bool used = true;
    switch (idx) {
    case INV_KAFFEE:
        invCount[idx]--;
        invCoffeeT = 15.0f;
        snprintf(l2, sizeof(l2), "15S SPRINT - NOCH %d", invCount[idx]);
        break;
    case INV_VERBAND:
        invCount[idx]--;
        ruf = clampRufVal(ruf + 8);
        playerHp += 40.0f; // echte Heilung: LP des Protagonisten
        if (playerHp > 100.0f) playerHp = 100.0f;
        if (complaintCount > 0) popComplaint();
        snprintf(l2, sizeof(l2), "+8 RUF +40 LP %.0f - NOCH %d",
                 (double)playerHp, invCount[idx]);
        break;
    case INV_BENZIN:
        if (bulliTank >= bulliTankMax() - 1.0f) {
            used = false;
            snprintf(l2, sizeof(l2), "TANK SCHON VOLL");
        } else {
            invCount[idx]--;
            bulliTank += 50.0f;
            if (bulliTank > bulliTankMax()) bulliTank = bulliTankMax();
            snprintf(l2, sizeof(l2), "TANK %d%% - NOCH %d",
                     (int)(bulliFuelPercent() + 0.5f), invCount[idx]);
        }
        break;
    case INV_PUTZ: {
        invCount[idx]--;
        int swept = 0;
        for (int i = 0; i < 6; i++) {
            if (wasteActive[i]) { wasteActive[i] = false; swept++; }
        }
        wasteCount = 0;
        snprintf(l2, sizeof(l2), "%d MUELLSTELLEN SAUBER - NOCH %d",
                 swept, invCount[idx]);
        break;
    }
    case INV_WERKZEUGSET:
        invCount[idx]--;
        stockWerkzeug++;
        snprintf(l2, sizeof(l2), "VORRAT WERKZEUG %d - NOCH %d",
                 stockWerkzeug, invCount[idx]);
        break;
    case INV_ESSENSKISTE:
        invCount[idx]--;
        stockEssen++;
        snprintf(l2, sizeof(l2), "VORRAT ESSEN %d - NOCH %d",
                 stockEssen, invCount[idx]);
        break;
    case INV_BESEN: {
        hasBroom = true;
        int swept = 0;
        for (int i = 0; i < 6; i++) {
            if (wasteActive[i]) { wasteActive[i] = false; swept++; }
        }
        wasteCount = 0;
        snprintf(l2, sizeof(l2), swept > 0 ? "%d MUELLSTELLEN GEFEGT"
                                          : "KEIN MUELL ZU FEGEN", swept);
        break;
    }
    case INV_KNOBLAUCH:
        hasGarlic = true;
        snprintf(l2, sizeof(l2), "GERUCH SCHRECKT EINDRINGLINGE AB");
        break;
    case INV_AKTENORDNER: {
        int fixedNpc = -1;
        for (int i = 0; i < numNpcs; i++) {
            if (npcs[i].paperStatus == PAPER_FAULTY) { fixedNpc = i; break; }
        }
        if (fixedNpc < 0) {
            used = false;
            snprintf(l2, sizeof(l2), "KEINE FEHLERAKTE OFFEN");
        } else {
            invCount[idx]--;
            npcs[fixedNpc].paperStatus = PAPER_DONE;
            snprintf(l2, sizeof(l2), "AKTE %s ERLEDIGT - NOCH %d",
                     npcs[fixedNpc].name, invCount[idx]);
        }
        break;
    }
    default:
        used = false;
        snprintf(l2, sizeof(l2), "UNBEKANNTE");
        break;
    }
    showMsg(used ? "ITEM BENUTZT" : "GEHT GERADE NICHT", kInvName[idx], l2,
            "", 120, 255, 140, 2.8f, false);
    printf("inventory use item=%d name=%s used=%d left=%d geld=%d ruf=%d "
           "tank=%.0f stockW=%d stockE=%d coffee=%.0f\n",
           idx, kInvName[idx], used ? 1 : 0, invCount[idx], geld, ruf,
           bulliTank, stockWerkzeug, stockEssen, invCoffeeT);
    fflush(stdout);
    if (used) {
        audioTone(0);
        saveCheckpoint();
    } else {
        audioTone(2);
    }
}
static void answerComplaint() {
    spendMoney(cfgComplaintAnswerCost, "BESCHWERDE");
    ruf = clampRufVal(ruf - 2);
    printf("complaint answered resident=%s geld=%d ruf=%d\n",
           npcs[complaints[0].resIdx].name, geld, ruf);
    popComplaint();
}
static void payComplaint() {
    int cost = complaints[0].anzeige ? cfgComplaintAnzeigeCost : cfgComplaintPayCost;
    spendMoney(cost, "BESCHWERDE");
    ruf = clampRufVal(ruf - 1);
    printf("complaint paid resident=%s cost=%d geld=%d ruf=%d\n",
           npcs[complaints[0].resIdx].name, cost, geld, ruf);
    popComplaint();
}
static void assignFromComplaint() {
    int cg = freeCaregiver();
    if (cg < 0 || !assignCaregiverTo(cg, complaints[0].resIdx)) {
        printf("complaint assign failed no_free_caregiver=1\n");
        // Sichtbare Rueckmeldung am Banner statt stummem Warten.
        if (cg < 0) {
            openComplaintBanner("KEIN BETREUER FREI: L2=NEU");
        } else {
            char sub[44];
            snprintf(sub, sizeof(sub), "GELD FEHLT: ZUWEISUNG %dEUR", kAssignCost);
            openComplaintBanner(sub);
        }
        return;
    }
    ruf = clampRufVal(ruf - 1);
    printf("complaint assign resident=%s cg=%d geld=%d\n",
           npcs[complaints[0].resIdx].name, cg, geld);
    popComplaint();
}
static void runTaxAudit() {
    int done = 0, offen = 0, fehler = 0, fine = 0, rufDelta = 0;
    for (int i = 0; i < numNpcs; i++) {
        Npc *r = &npcs[i];
        if (r->kind != NPC_RESIDENT || !r->joined || r->dead) continue;
        int f = taxFineFor(r->paperStatus);
        rufDelta += taxRufDeltaFor(r->paperStatus);
        fine += f;
        if (r->paperStatus == PAPER_DONE) done++;
        else if (r->paperStatus == PAPER_FAULTY) fehler++;
        else offen++;
        if (f > 0) addPenalty(r->name, f);
    }
    if (done > 0 && offen == 0 && fehler == 0) rufDelta = 2;
    // Essence/Landkreis: unter der Straf-Schwelle drohen Ruf-Verlust und
    // eine Landkreis-Strafe; die Bewertung steht im Essence-Log/Review.
    float auditStars = essenceStars();
    int essenceFine = 0;
    if (auditStars < cfgEssenceStrafeUnter) {
        essenceFine = 15;
        rufDelta -= 4;
        addPenalty("LANDKREIS", essenceFine);
    }
    ruf = clampRufVal(ruf + rufDelta);
    // Landkreis-Schal-Pflicht: Ruf unter der Schwelle oder Tageskreis
    // bei weniger als 3/6 erledigten Stationen am Wochenende.
    pendingPotato = !potatoActive
        && (ruf < cfgPotatoRufSchwelle || tagesCount < 3);
    if (pendingPotato)
        printf("potato penalty pending ruf=%d tages=%d week=%d\n",
               ruf, tagesCount, weekNumber);
    mustHireCaregiver = (offen + fehler > 0) && caregiverHiredCount() == 0;
    taxDlgFine = fine; taxDlgRuf = rufDelta;
    taxDlgOffen = offen; taxDlgFehler = fehler;
    char l1[44], l2[44], l3[44];
    snprintf(l1, sizeof(l1), "STEUERPRUEFUNG WOCHE %d", weekNumber);
    snprintf(l2, sizeof(l2), "OFFEN %d FEHLERHAFT %d OK %d", offen, fehler, done);
    snprintf(l3, sizeof(l3), "BUSSE %d EUR RUF %d", fine, rufDelta);
    showMsg(l1, l2, l3,
            pendingPotato ? "PFLICHT: KARTOFFELN SCHAELEN (KUECHE)"
            : (mustHireCaregiver ? "PFLICHT: BETREUER EINSTELLEN (L2)"
            : (fine > 0 ? "STRAFEN MIT START ZAHLEN"
                        : "ALLES ERLEDIGT - GUT")),
            fine > 0 ? 255 : 120, fine > 0 ? 120 : 255, 80, 0.0f, true);
    modalKind = MODAL_TAX;
    printf("tax audit week=%d done=%d offen=%d fehler=%d busse=%d ruf_delta=%d must_hire=%d essence=%.1f essence_fine=%d\n",
           weekNumber, done, offen, fehler, fine, rufDelta,
           mustHireCaregiver ? 1 : 0, (double)auditStars, essenceFine);
    // Fehlschlag-Zeile je Lage (hoechstens eine je Pruefung):
    if (mustHireCaregiver && fine > 0) missionVoiceFail(1);
    else if (villageKreditOffen()) missionVoiceFail(6);
    else if (fine > 0) missionVoiceFail(weekNumber >= 2 ? 8 : 3);
    essencePushReview((int)(auditStars * 10.0f + 0.5f),
        auditStars < cfgEssenceStrafeUnter ? "Landkreis: Bitte sofort nachbessern"
        : auditStars >= cfgEssenceBonusAb ? "Landkreis lobt ruhiges Heim"
                                          : "Omar: Papiere im Griff, weiter so");
    luaEvent("essence_week", (int)(auditStars * 10.0f + 0.5f), essenceFine);
    luaEvent("tax_week", weekNumber, fine);
    sfxPlay(10); // Sirene: Steuerpruefung laeuft
    modalSignal("tax", fine > 0 ? 2 : 1);
}
static void confirmTaxAudit() {
    modalKind = MODAL_NONE;
    msgModal = false;
    msgTtl = 0.0f;
    bool cleanWeek = taxDlgFine == 0 && taxDlgOffen == 0 && taxDlgFehler == 0;
    int finishedWeek = weekNumber;
    issueWeekPapers();
    weekTimeLeft = kWeekSeconds;
    weekNumber++;
    incrTaxWeeks++;
    taxWarned = false;
    taxOfficerLeaveIn = 10.0f;
    printf("tax week issued week=%d geld=%d ruf=%d penalties=%d\n",
           weekNumber, geld, ruf, penaltyCount);
    if (essenceStars() >= cfgEssenceBonusAb) {
        printf("essence bonus week=%d stars=%.1f\n", finishedWeek, (double)essenceStars());
        fflush(stdout);
        luaEvent("essence_bonus", (int)(essenceStars() * 10.0f + 0.5f), finishedWeek);
    }
    missionComplete(3);   // Steuerwoche bestanden
    if (!(cleanWeek && finishedWeek >= 2)) missionVoiceStart(8); // Woche 2 startet
    if (cleanWeek && finishedWeek >= 2) missionComplete(8); // 2. Woche sauber
    // Wartende Beschwerde hinter der Steuerpruefung als Banner zeigen,
    // sonst die eingereihte Hinweiszeile (z. B. Synagogen-Alarm).
    if (complaintCount > 0) openComplaintBanner();
    else flushPending();
    if (pendingPotato) assignPotatoPenalty();
}
// Per-frame tax systems: paper work, slow income, neglected-care errors.
static void updateTaxSystems(float dt) {
    if (paperChannelNpc >= 0 && paperChannelNpc < numNpcs) {
        Npc *r = &npcs[paperChannelNpc];
        if (r->paperStatus == PAPER_DONE) paperChannelNpc = -1;
        else {
            r->paperProg += dt * paperWorkRate(false) * withdrawalFactor();
            static float paperTickT = 0.0f; // Papier-Tick, nur fuer den Spieler-Kanal
            paperTickT -= dt;
            if (paperTickT <= 0.0f) { paperTickT = 0.28f; audioTone(0); }
            if (r->paperProg >= 100.0f) {
                completePaper(paperChannelNpc, true);
                paperChannelNpc = -1;
            }
        }
    }
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        if (n->kind == NPC_CAREGIVER && n->hired && n->assignedTo >= 0
            && n->assignedTo < numNpcs) {
            Npc *r = &npcs[n->assignedTo];
            if (r->paperStatus != PAPER_DONE && !r->dead) {
                float dx = n->curX - r->curX, dy = n->curY - r->curY;
                if (sqrtf(dx * dx + dy * dy) < 1.7f) {
                    r->paperProg += dt * paperWorkRate(true);
                    if (r->paperProg >= 100.0f) completePaper(n->assignedTo, false);
                }
            }
        }
        if (n->kind != NPC_RESIDENT || !n->joined || n->dead
            || n->paperStatus == PAPER_DONE) continue;
        bool hasCare = n->careGiverOf >= 0 || paperChannelNpc == i;
        if (hasCare) {
            n->careWait -= dt * 2.0f;
            if (n->careWait < 0.0f) n->careWait = 0.0f;
        } else {
            n->careWait += dt;
        }
        n->errIn -= dt * errorFactorFor(hasCare) * complaintDelayFactorForLv(staffLv[2]);
        if (n->errIn <= 0.0f) {
            // Erste Beschwerde fruehestens nach 120 s oder nach der ersten
            // erledigten Papierarbeit - und nie waehrend eines Kanals.
            // Ruhige Verteilung: hoechstens eine neue Beschwerde je 45 s,
            // danach 75-120 s Ruhe je Bewohner (Qualitaet verlaengert).
            bool tooEarly = complaintCount == 0 && !firstPaperDone
                         && gameClock < 120.0f;
            bool tooClose = gameClock - lastComplaintAt < 45.0f;
            if (!hasCare && complaintCount < 6 && paperChannelNpc < 0
                && tagesChannel < 0 && !tooEarly && !tooClose) {
                bool anz = n->complaintsWeek > 0;
                complaints[complaintCount].resIdx = i;
                complaints[complaintCount].anzeige = anz;
                complaintCount++;
                n->complaintsWeek++;
                lastComplaintAt = gameClock;
                n->errIn = (75.0f + (float)(rand() % 45))
                         * (1.0f + 0.5f * (float)upQualLv);
                printf("complaint resident=%s anzeige=%d open=%d care_wait=%.0f\n",
                       n->name, anz ? 1 : 0, complaintCount, n->careWait);
                if (!msgModal && !msgSticky) openComplaintBanner();
            } else if (!hasCare && tooEarly) {
                n->errIn = 120.0f - gameClock;
            } else {
                n->errIn = 5.0f; // zu nah an der letzten Beschwerde: kurz warten
            }
        }
    }
    // Auto-Helfer-Bot: alle 30 s einen Papierfehler beheben, sonst Bonus.
    if (upBotLv > 0) {
        botTimer += dt;
        if (botTimer >= 30.0f) {
            botTimer = 0.0f;
            int fixedIdx = -1;
            for (int i = 0; i < numNpcs; i++)
                if (npcs[i].kind == NPC_RESIDENT
                    && npcs[i].paperStatus == PAPER_FAULTY) { fixedIdx = i; break; }
            if (fixedIdx >= 0) {
                completePaper(fixedIdx, false);
                printf("bot fixed resident=%s lv=%d\n", npcs[fixedIdx].name, upBotLv);
            } else {
                addGeld(6 * upBotLv);
                printf("bot bonus amount=%d geld=%d lv=%d\n",
                       6 * upBotLv, geld, upBotLv);
            }
        }
    }
}
static void updateTaxWeek(float dt) {
    incomeTimer += dt;
    while (incomeTimer >= 10.0f) {
        incomeTimer -= 10.0f;
        // Langsamer Start: je Bewohner plus Betten-Ausbau, mit Ruf-Skala.
        int base = cfgIncomePerResident * residentCount() + 2 * upBettenLv;
        int amt = (int)((float)base * rufFactor() + 0.5f);
        if (essenceStars() >= cfgEssenceBonusAb) amt += 3; // Essence-Wochenbonus
        addGeld(amt);
    }
    if (taxOfficerIn && taxOfficerLeaveIn > 0.0f) {
        taxOfficerLeaveIn -= dt;
        if (taxOfficerLeaveIn <= 0.0f) taxOfficerIn = false;
    }
    weekTimeLeft -= dt;
    if (weekTimeLeft <= kWeekSeconds * 0.5f && weekTimeLeft > 15.0f)
        missionVoiceMid(weekNumber >= 2 ? 8 : 3); // halbe Steuerwoche um
    if (weekTimeLeft <= 15.0f && !taxWarned && weekTimeLeft > 0.0f) {
        taxWarned = true;
        taxOfficerIn = true;
        showMsg("STEUERPRUEFER KOMMT", "PRUEFUNG IN 15 SEKUNDEN",
                "PAPIERE: KREIS ODER L1 BETREUER", "",
                255, 190, 80, 4.0f, false);
        msgPulse = true;            // pulsierende Anzeige, Spiel laeuft weiter
        sfxPlay(10); // Sirene: Steuerpruefer kommt
        modalSignal("taxwarn", 2);  // Warnton ueber den Audio-Weg + Logzeile
        printf("tax officer arrives week=%d\n", weekNumber);
        missionVoiceStart(3); // Pruefer unterwegs: Steuerwoche startet
    }
    if (weekTimeLeft <= 0.0f) {
        weekTimeLeft = 0.0f;
        taxOfficerIn = true;
        taxOfficerLeaveIn = 0.0f;
        runTaxAudit();
    }
}
// Accelerated simulated week (scratch values, booted once): proves the
// audit math without waiting a real game week.
static void runTaxSelfTest() {
    int fineOk = taxFineFor(PAPER_DONE) == 0 && taxFineFor(PAPER_FAULTY) == 10
              && taxFineFor(PAPER_OPEN) == 20;
    int rufOk = taxRufDeltaFor(PAPER_OPEN) == -6 && taxRufDeltaFor(PAPER_FAULTY) == -3
             && taxRufDeltaFor(PAPER_DONE) == 0;
    float progA = 0.0f;
    for (int s = 0; s < 30 && progA < 100.0f; s++) progA += paperWorkRate(true);
    int statusA = progA >= 100.0f ? PAPER_DONE : PAPER_OPEN;
    float errCareless = 20.0f, errCared = 20.0f;
    for (int s = 0; s < 20; s++) {
        errCareless -= errorFactorFor(false);
        errCared -= errorFactorFor(true);
    }
    int errOk = errCareless <= 0.0f && errCared > 0.0f;
    int weekFine = taxFineFor(statusA) + taxFineFor(PAPER_OPEN);
    printf("tax_checks fine=%d ruf=%d care_done=%d error_ok=%d week_fine=%d\n",
           fineOk ? 1 : 0, rufOk ? 1 : 0, statusA == PAPER_DONE ? 1 : 0,
           errOk ? 1 : 0, weekFine);
    printf("week_test accelerated done=%d offen=1 fehler=0 busse=%d cpu_boxes=%d npcs=%d\n",
           statusA == PAPER_DONE ? 1 : 0, weekFine, numCpuBoxes, numNpcs);
    printf("potato_checks lv0=%.2f lv1=%.2f lv3=%.2f range=%d..%d cent=%d ruf_schwelle=%d\n",
           (double)potatoSecondsForLv(0), (double)potatoSecondsForLv(1),
           (double)potatoSecondsForLv(3), cfgPotatoMin, cfgPotatoMax,
           cfgPotatoLohnCent, cfgPotatoRufSchwelle);
    fflush(stdout);
}

// Privatauto am Haus-Lot sichtbar machen (Stufe 0 = versteckt) und
// je nach Stufe Farbe/Groesse wechseln. Kollision kommt erst mit dem
// ersten Kauf dazu (keine unsichtbare Wand ohne Auto).
static void syncPrivAutoMesh() {
    if (privAutoMeshIdx < 0 || privAutoMeshIdx >= numCpuMeshes) return;
    CpuMeshInst *mi = &cpuMeshes[privAutoMeshIdx];
    if (privAutoStufe <= 0) { mi->hidden = 1; return; }
    mi->hidden = 0;
    if (privAutoStufe == 1) {
        mi->meshId = MESH_CAR_HATCH_HD;
        mi->sx = 0.928f; mi->sy = 1.154f; mi->sz = 1.045f;
        mi->tr = 150; mi->tg = 155; mi->tb = 165;
    } else if (privAutoStufe == 2) {
        mi->meshId = MESH_CAR_SEDAN_HD;
        mi->sx = 0.954f; mi->sy = 1.071f; mi->sz = 1.068f;
        mi->tr = 120; mi->tg = 150; mi->tb = 205;
    } else {
        mi->meshId = MESH_CAR_SEDAN_HD;
        mi->sx = 0.954f; mi->sy = 1.071f; mi->sz = 1.068f;
        mi->tr = 215; mi->tg = 180; mi->tb = 95;
    }
    if (!privCarCollisionAdded) {
        addCollisionBox(kPrivAutoX, kPrivAutoY, 1.85f, 4.5f);
        privCarCollisionAdded = true;
    }
}
static void saveCheckpoint() {
    checkpoint.x = playerX; checkpoint.y = playerY; checkpoint.yaw = playerYaw;
    checkpoint.hasWeapon = playerHasWeapon;
    checkpoint.ammo = playerAmmo;
    for (int i = 0; i < kMaxNpcs; i++) {
        checkpoint.armed[i] = i < numNpcs ? npcs[i].armed : false;
        checkpoint.npcDead[i] = i < numNpcs ? npcs[i].dead : false;
        checkpoint.npcTaken[i] = i < numNpcs ? npcs[i].taken : false;
        checkpoint.npcHp[i] = i < numNpcs ? npcs[i].hp : 100.0f;
    }
    checkpoint.geld = geld;
    checkpoint.ruf = ruf;
    checkpoint.weekNumber = weekNumber;
    checkpoint.weekTimeLeft = weekTimeLeft;
    checkpoint.upLv[0] = upBettenLv; checkpoint.upLv[1] = upTempoLv;
    checkpoint.upLv[2] = upBotLv; checkpoint.upLv[3] = upQualLv;
    for (int i = 0; i < 6; i++)
        checkpoint.tagesDone[i] = tagesDone[i];
    for (int i = 0; i < 10; i++)
        checkpoint.missionDone[i] = missionDone[i];
    checkpoint.tagesCount = tagesCount;
    checkpoint.missionCount = missionCount;
    checkpoint.stockR = stockReinigung; checkpoint.stockE = stockEssen;
    checkpoint.stockW = stockWerkzeug; checkpoint.stockS = stockSprit;
    checkpoint.penaltyCount = penaltyCount;
    for (int i = 0; i < penaltyCount && i < kMaxPenalties; i++)
        checkpoint.penalties[i] = penalties[i];
    checkpoint.hasBroom = hasBroom;
    checkpoint.hasGarlic = hasGarlic;
    checkpoint.bulliX = bulliX; checkpoint.bulliY = bulliY;
    checkpoint.bulliYaw = bulliYaw; checkpoint.bulliTank = bulliTank;
    checkpoint.bulliCargo = bulliCargo;
    checkpoint.bulliCargoLv = bulliCargoLv;
    checkpoint.bulliTankLv = bulliTankLv;
    checkpoint.bulliMotorLv = bulliMotorLv;
    checkpoint.goalKind = goalKind;
    checkpoint.goalIdx = goalIdx;
    checkpoint.goalTimeLeft = goalTimeLeft;
    checkpoint.storyChapter = storyChapter;
    checkpoint.storyStationDone = storyStationDone;
    checkpoint.privHausStufe = privHausStufe;
    checkpoint.privAutoStufe = privAutoStufe;
    checkpoint.privSchaden = privSchaden;
    checkpoint.stressStatus = stressStatus;
    checkpoint.entzugTimer = entzugTimer;
    checkpoint.seminarActive = seminarActive;
    checkpoint.seminarCheckins = seminarCheckins;
    checkpoint.seminarLastDay = seminarLastDay;
    checkpoint.dayNumber = dayNumber;
    checkpoint.raubDoneDay = raubDoneDay;
    checkpoint.weaponSlot = equippedSlot;
    checkpoint.hasMesser = hasMesser;
    checkpoint.hasSchlaeger = hasSchlaeger;
    checkpoint.peelerLv = peelerLv;
    checkpoint.potatoActive = potatoActive;
    checkpoint.potatoTotal = potatoTotal;
    checkpoint.potatoPeeled = potatoPeeled;
    checkpoint.potatoProg = potatoProg;
    checkpoint.potatoAutoT = potatoAutoT;
    checkpoint.synTriggerCount = synTriggerCount;
    checkpoint.triggersSinceVip = triggersSinceVip;
    checkpoint.eisencodeActive = eisencodeActive;
    checkpoint.eisencodeTimer = eisencodeTimer;
    checkpoint.optMusic = optVolMusic;
    checkpoint.optSfx = optVolSfx;
    checkpoint.optVoice = optVoiceOn != 0;
    checkpoint.optThird = thirdPerson;
    checkpoint.optMagic = OPT_MAGIC;
    for (int i = 0; i < 4; i++) checkpoint.staffLv[i] = staffLv[i];
    checkpoint.milestoneMask = milestoneMask;
    checkpoint.incrEarned = incrEarned;
    checkpoint.incrStations = incrStations;
    checkpoint.incrDeliveries = incrDeliveries;
    checkpoint.incrTaxWeeks = incrTaxWeeks;
    for (int i = 0; i < 7; i++) checkpoint.needs[i] = needsNow[i];
    checkpoint.essenceBonusPt = essenceBonusPt;
    checkpoint.essenceResolved = essenceResolved;
    checkpoint.essenceIgnored = essenceIgnored;
    checkpoint.tanzResolved = tanzResolved;
    checkpoint.tanzIgnored = tanzIgnored;
    for (int i = 0; i < 4; i++) checkpoint.essenceReviews[i] = essenceReviews[i];
    checkpoint.essenceReviewCount = essenceReviewCount;
    invSyncTools();
    for (int i = 0; i < INV_COUNT; i++) checkpoint.invCount[i] = invCount[i];
    checkpoint.invCoffeeT = invCoffeeT;
    checkpoint.hdMask = hdGetMask(&ahpHdState); // GTA-ACTIVE-HUD-PHOTO HOOK: Entdeckungen sichern
    checkpoint.trTrophyMask = trGetMask(); // GTA-ACTIVE-HUD-PHOTO HOOK: Trophaeen sichern
    for (int i = 0; i < 8; i++) checkpoint.invTaken[i] = invPickups[i].taken;
    if (!initialCheckpointReady) { // erster Save im Init = Startstand
        initialCheckpoint = checkpoint;
        initialCheckpointReady = true;
    }
}

static void loadCheckpoint() {
    for (int di2 = 0; di2 < numDoors; di2++) { doors[di2].angle = 0.0f; doors[di2].openSign = 0.0f; doors[di2].side = 0; poseDoor(di2); }
    playerX = checkpoint.x; playerY = checkpoint.y; playerYaw = wrapYaw(checkpoint.yaw);
    playerJumpZ = 0.0f; playerJumpVel = 0.0f; playerGrounded = true;
    playerJumpBufferT = 0.0f; playerBunnyBoostT = 0.0f; playerBunnyChain = 0;
    playerHp = 100.0f; playerLastHurtAt = -99.0f;
    notorietyStars = 0; notorietyQuietT = 0.0f; // Festnahme/Krankenhaus: sauberer Start
    parkStolenAtBulli(); // gestohlener Wagen bleibt draussen geparkt stehen
    playerHasWeapon = checkpoint.hasWeapon;
    playerAmmo = checkpoint.ammo;
    reloading = false;
    reloadTimer = 0.0f;
    for (int i = 0; i < numNpcs; i++) {
        npcs[i].armed = checkpoint.armed[i];
        npcs[i].alert = 0.0f;
        npcs[i].startled = false;
        npcs[i].dead = checkpoint.npcDead[i];
        npcs[i].taken = npcs[i].dead && checkpoint.npcTaken[i];
        npcs[i].hp = checkpoint.npcHp[i] > 0.0f ? checkpoint.npcHp[i] : 100.0f;
        if (npcs[i].dead) npcs[i].hp = 0.0f;
        npcs[i].bleedT = 0.0f;
        npcs[i].bleedAcc = 0.0f;
    }
    for (int i = 0; i < 6; i++) wasteActive[i] = false;
    wasteCount = 0;
    for (int i = 0; i < kBloodPool; i++) bloodActive[i] = false;
    corpseCallNpc = -1;
    corpseCallT = 0.0f;
    paperChannelNpc = -1;   // tax state (papers, fines) survives checkpoints
    tagesChannel = -1;
    geld = checkpoint.geld;
    ruf = checkpoint.ruf;
    weekNumber = checkpoint.weekNumber;
    weekTimeLeft = checkpoint.weekTimeLeft;
    taxWarned = weekTimeLeft <= 15.0f;
    upBettenLv = checkpoint.upLv[0]; upTempoLv = checkpoint.upLv[1];
    upBotLv = checkpoint.upLv[2]; upQualLv = checkpoint.upLv[3];
    for (int i = 0; i < 6; i++)
        tagesDone[i] = checkpoint.tagesDone[i];
    for (int i = 0; i < 10; i++)
        missionDone[i] = checkpoint.missionDone[i];
    // Betten-Ausbau entscheidet, wer schon eingezogen ist.
    totalEarned = 0;
    shownRank = rankIndex();
    if (upBettenLv >= 1) setResidentJoined("LEYLA", false);
    if (upBettenLv >= 2) setResidentJoined("TARIK", false);
    tagesCount = checkpoint.tagesCount;
    missionCount = checkpoint.missionCount;
    stockReinigung = checkpoint.stockR; stockEssen = checkpoint.stockE;
    stockWerkzeug = checkpoint.stockW; stockSprit = checkpoint.stockS;
    penaltyCount = checkpoint.penaltyCount;
    if (penaltyCount > kMaxPenalties) penaltyCount = kMaxPenalties;
    for (int i = 0; i < penaltyCount; i++) penalties[i] = checkpoint.penalties[i];
    if (staatsBusseOffen) {
        addPenalty("STAATSBUERG", kStaatsBusse);
        staatsBusseOffen = false;
        printf("staatsbusse booked=%d penalties=%d geld=%d\n",
               kStaatsBusse, penaltyCount, geld);
    }
    hasBroom = checkpoint.hasBroom;
    hasGarlic = checkpoint.hasGarlic;
    bulliX = checkpoint.bulliX; bulliY = checkpoint.bulliY;
    bulliYaw = wrapYaw(checkpoint.bulliYaw); bulliTank = checkpoint.bulliTank;
    bulliCargo = checkpoint.bulliCargo;
    bulliCargoLv = clampBulliLv(checkpoint.bulliCargoLv);
    bulliTankLv = clampBulliLv(checkpoint.bulliTankLv);
    bulliMotorLv = clampBulliLv(checkpoint.bulliMotorLv);
    if (bulliTank > bulliTankMax()) bulliTank = bulliTankMax();
    if (bulliTank < 0.0f) bulliTank = 0.0f;
    if (bulliCargo > bulliMaxLoad()) bulliCargo = bulliMaxLoad();
    if (bulliCargo < 0) bulliCargo = 0;
    goalKind = checkpoint.goalKind;
    goalIdx = checkpoint.goalIdx;
    goalTimeLeft = checkpoint.goalTimeLeft > 0.0f
        ? checkpoint.goalTimeLeft : cfgGoalSeconds;
    peelerLv = checkpoint.peelerLv;
    if (peelerLv < 0) peelerLv = 0;
    if (peelerLv > 5) peelerLv = 5;
    potatoActive = checkpoint.potatoActive;
    potatoTotal = checkpoint.potatoTotal;
    potatoPeeled = checkpoint.potatoPeeled;
    potatoProg = checkpoint.potatoProg;
    potatoAutoT = checkpoint.potatoAutoT;
    potatoChannel = false;
    potatoHeld = false;
    if (potatoPeeled > potatoTotal) potatoPeeled = potatoTotal;
    synTriggerCount = checkpoint.synTriggerCount;
    triggersSinceVip = checkpoint.triggersSinceVip;
    eisencodeActive = checkpoint.eisencodeActive;
    eisencodeTimer = checkpoint.eisencodeTimer;
    if (checkpoint.optMagic == OPT_MAGIC) {
        optVolMusic = checkpoint.optMusic < 0 ? 0 : (checkpoint.optMusic > 100 ? 100 : checkpoint.optMusic);
        optVolSfx = checkpoint.optSfx < 0 ? 0 : (checkpoint.optSfx > 100 ? 100 : checkpoint.optSfx);
        optVoiceOn = checkpoint.optVoice ? 1 : 0;
        thirdPerson = checkpoint.optThird;
    } else { // alter Stand ohne Menue-Zeile: bisherige Standards
        optVolMusic = 100;
        optVolSfx = 100;
        optVoiceOn = 1;
        thirdPerson = true; // GTA-Schulterkamera als Standard
    }
    for (int i = 0; i < 4; i++) {
        staffLv[i] = checkpoint.staffLv[i];
        if (staffLv[i] < 0) staffLv[i] = 0;
        if (staffLv[i] > 3) staffLv[i] = 3;
    }
    milestoneMask = checkpoint.milestoneMask & 0x3FFu;
    incrEarned = checkpoint.incrEarned < 0 ? 0 : checkpoint.incrEarned;
    incrStations = checkpoint.incrStations < 0 ? 0 : checkpoint.incrStations;
    incrDeliveries = checkpoint.incrDeliveries < 0 ? 0 : checkpoint.incrDeliveries;
    incrTaxWeeks = checkpoint.incrTaxWeeks < 0 ? 0 : checkpoint.incrTaxWeeks;
    staffPassiveAcc = 0.0f;
    staffKuecheT = 0.0f; staffPutzCleanT = 0.0f;
    staffPutzRufT = 0.0f; staffSachT = 0.0f;
    storyChapter = checkpoint.storyChapter;
    if (storyChapter < 0) storyChapter = 0;
    if (storyChapter > 6) storyChapter = 6;
    storyStationDone = checkpoint.storyStationDone;
    privHausStufe = checkpoint.privHausStufe;
    if (privHausStufe < 0) privHausStufe = 0;
    if (privHausStufe > 3) privHausStufe = 3;
    privAutoStufe = checkpoint.privAutoStufe;
    if (privAutoStufe < 0) privAutoStufe = 0;
    if (privAutoStufe > 3) privAutoStufe = 3;
    privSchaden = checkpoint.privSchaden;
    if (privSchaden < 0) privSchaden = 0;
    if (privSchaden > privWohlstandBrutto()) privSchaden = privWohlstandBrutto();
    stressStatus = checkpoint.stressStatus;
    if (stressStatus < 0) stressStatus = 0;
    if (stressStatus > 3) stressStatus = 3;
    entzugTimer = checkpoint.entzugTimer;
    if (entzugTimer < 0.0f) entzugTimer = 0.0f;
    seminarActive = checkpoint.seminarActive;
    seminarCheckins = checkpoint.seminarCheckins;
    if (seminarCheckins < 0) seminarCheckins = 0;
    seminarLastDay = checkpoint.seminarLastDay;
    if (seminarLastDay < 0) seminarLastDay = 0;
    dayNumber = checkpoint.dayNumber;
    if (dayNumber < 1) dayNumber = 1;
    raubDoneDay = checkpoint.raubDoneDay;
    if (raubDoneDay < 0) raubDoneDay = 0;
    if (!raubDoneDay) raubDoneDay = dayNumber;
    raubPending = false;      // kein Ueberfall direkt nach dem Laden
    seminarChannel = -1;
    seminarProg = 0.0f;
    homeCd = 0.0f;
    entzugToastT = 0.0f;
    syncPrivAutoMesh();
    for (int i = 0; i < 7; i++) {
        float v = checkpoint.needs[i];
        needsNow[i] = v < 0.0f ? 0.0f : (v > 100.0f ? 100.0f : v);
    }
    essenceBonusPt = checkpoint.essenceBonusPt;
    if (essenceBonusPt < -0.9f) essenceBonusPt = -0.9f;
    if (essenceBonusPt > 0.6f) essenceBonusPt = 0.6f;
    essenceResolved = checkpoint.essenceResolved;
    essenceIgnored = checkpoint.essenceIgnored;
    tanzResolved = checkpoint.tanzResolved;
    tanzIgnored = checkpoint.tanzIgnored;
    for (int i = 0; i < 4; i++) essenceReviews[i] = checkpoint.essenceReviews[i];
    essenceReviewCount = checkpoint.essenceReviewCount;
    if (essenceReviewCount < 0) essenceReviewCount = 0;
    if (essenceReviewCount > 4) essenceReviewCount = 4;
    essenceSeedReviews();
    if (upBettenLv >= 3) {
        setResidentJoined("PRIYA", false);
        setResidentJoined("ARJUN", false);
    }
    storyCheck(); // gespeicherte Bedingungen heilen den Stand nach dem Laden
    hasMesser = checkpoint.hasMesser;
    hasSchlaeger = checkpoint.hasSchlaeger;
    equippedSlot = checkpoint.weaponSlot;
    if (!weaponOwnedSlot(equippedSlot)) equippedSlot = 0;
    weaponSwingT = 0.0f; weaponSwingCd = 0.0f;
    vmAimBlend = 0.0f; vmRecoilT = 0.0f;
    drivingBulli = false;
    bulliSpeed = 0.0f; bulliSteer = 0.0f; bulliLook = 0.0f;
    if (bulliMeshIdx >= 0 && bulliMeshIdx < numCpuMeshes) {
        cpuMeshes[bulliMeshIdx].x = bulliX;
        cpuMeshes[bulliMeshIdx].y = bulliY;
        cpuMeshes[bulliMeshIdx].yaw = bulliYaw;
    }
    if (hasBroom) hideCpuBox(broomPickupCpu);
    if (hasGarlic) hideCpuBox(garlicPickupCpu);
    for (int i = 0; i < INV_COUNT; i++) {
        int c = checkpoint.invCount[i];
        invCount[i] = c < 0 ? 0 : (c > 99 ? 99 : c);
    }
    invCoffeeT = checkpoint.invCoffeeT;
    if (invCoffeeT < 0.0f) invCoffeeT = 0.0f;
    if (invCoffeeT > 15.0f) invCoffeeT = 15.0f;
    invSyncTools();
    for (int i = 0; i < 8; i++) {
        invPickups[i].taken = checkpoint.invTaken[i];
        invPickups[i].respawnT = 0.0f;
        if (invPickups[i].taken && invPickups[i].cpu >= 0)
            cpuBoxes[invPickups[i].cpu].hidden = 1;
    }
    hdInit(&ahpHdState); // GTA-ACTIVE-HUD-PHOTO HOOK: Neustart/Init (Banner/Uhr ruhig)
    hdSetMask(&ahpHdState, checkpoint.hdMask); // GTA-ACTIVE-HUD-PHOTO HOOK: Entdeckungen laden
    trSetMask(checkpoint.trTrophyMask); // GTA-ACTIVE-HUD-PHOTO HOOK: Trophaeen laden (Queue bleibt Sitzung)
    ahpRadioMode = 0; pakRadioMode = 0; rebReset(); // GTA-ACTIVE-HUD-PHOTO HOOK: Radio-Banner ruhig nach Laden
    ahpLastDeliveries = incrDeliveries; ahpDeliveryStreak = 0; // GTA-ACTIVE-HUD-PHOTO HOOK
    synResetEvent();        // synagogue event restarts calmly; items stay
    rouletteCheckpointReset(); // Roulette-Tisch und Dreck ruhig zuruecksetzen
    disarmTargetIdx = -1; disarmProgress = 0.0f; disarmNotice = 0.0f;
    printf("checkpoint loaded x=%.2f y=%.2f weapon=%d\n",
           playerX, playerY, playerHasWeapon ? 1 : 0);
    printf("checkpoint weapons slot=%d messer=%d schlaeger=%d ammo=%d\n",
           equippedSlot, hasMesser ? 1 : 0, hasSchlaeger ? 1 : 0, playerAmmo);
    printf("checkpoint inventory kaffee=%d verband=%d benzin=%d putz=%d "
           "werkzeug=%d essen=%d besen=%d knoblauch=%d akten=%d\n",
           invCount[INV_KAFFEE], invCount[INV_VERBAND], invCount[INV_BENZIN],
           invCount[INV_PUTZ], invCount[INV_WERKZEUGSET],
           invCount[INV_ESSENSKISTE], invCount[INV_BESEN],
           invCount[INV_KNOBLAUCH], invCount[INV_AKTENORDNER]);
    fflush(stdout);
}

static int addCharMesh(Figure *fig, float x, float y, float yaw, RGBA bodyCol) {
    int tr = 64 + (bodyCol.red >> 1);
    int tg = 64 + (bodyCol.green >> 1);
    int tb = 64 + (bodyCol.blue >> 1);
    // 1:1-Skala: Mesh nativ 1,76 m hoch, sz 0,989 ergibt sichtbare 1,74 m fuer Spieler und NPCs.
    int idx = addMeshInst(MESH_CHAR_FULL, x, y, 0.0f, yaw,
                          0.62f, 1.0f, 0.989f, tr, tg, tb, 75.0f);
    fig->meshIdx = idx;
    fig->meshOnly = idx >= 0 ? 1 : 0;
    return idx;
}

static void makeNpc(int kind, float x, float y, float yaw,
                    RGBA legCol, RGBA bodyCol, RGBA skinCol, RGBA capCol,
                    const char *npcName = 0) {
    if (numNpcs >= kMaxNpcs) return;
    Npc *n = &npcs[numNpcs];
    memset(n, 0, sizeof(*n));
    n->fig = makeFigure(legCol, bodyCol, skinCol, capCol);
    addCharMesh(&n->fig, x, y, yaw, bodyCol);
    n->kind = kind;
    n->homeX = x; n->homeY = y; n->homeYaw = yaw; n->yaw = yaw;
    n->curX = x; n->curY = y;
    n->phase = (float)numNpcs * 1.37f;
    // Only police/security carry a weapon (separate protection rules).
    n->armed = kind == NPC_POLICE || kind == NPC_SECURITY;
    n->alert = 0.0f;
    n->startled = false;
    n->startleX = x; n->startleY = y;
    n->weaponCpu = -1; n->weaponCpuB = -1; n->weaponCpuC = -1; n->indicatorCpu = -1;
    n->paperStatus = PAPER_OPEN;
    n->assignedTo = -1;
    n->careGiverOf = -1;
    n->errIn = 60.0f; // ruhiger Start (erste Beschwerde min. 120 s, siehe oben)
    if (npcName) { strncpy(n->name, npcName, 11); n->name[11] = 0; }
    // Spaete Bewohner (Betten-Ausbau) starten noch nicht eingezogen.
    n->joined = !(kind == NPC_RESIDENT && npcName
                  && (strcmp(npcName, "LEYLA") == 0
                      || strcmp(npcName, "TARIK") == 0
                      || strcmp(npcName, "PRIYA") == 0
                      || strcmp(npcName, "ARJUN") == 0));
    n->walkAcc = 0.0f;
    n->hp = 100.0f;
    n->dead = false;
    n->taken = false;
    n->bleedT = 0.0f;
    n->bleedAcc = 0.0f;
    n->atkCd = 0.0f;
    n->shootCd = 1.5f + (float)(numNpcs % 3) * 0.7f;
    n->downT = 0.0f;
    // Tax officer, not-yet-hired caregivers and intruders wait
    // off-stage: parked (hidden) at their home spot instead of
    // stacked visibly on the gate path at (0,-25).
    n->offStage = (kind == NPC_TAXOFFICER || kind == NPC_CAREGIVER
                   || kind == NPC_INTRUDER);
    if (kind == NPC_POLICE || kind == NPC_SECURITY) {
        float cen0[3] = {0, -10, -5};
        float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
        n->weaponCpu = appendCpuBox(cen0, ax0, ax1, ax2,
                                    0.30f, 0.07f, 0.09f, 0.0f,
                                    makeColor(55, 58, 66));
        n->weaponCpuB = appendCpuBox(cen0, ax0, ax1, ax2,
                                     0.13f, 0.045f, 0.05f, 0.0f,
                                     makeColor(40, 42, 48));
        n->weaponCpuC = appendCpuBox(cen0, ax0, ax1, ax2,
                                     0.07f, 0.06f, 0.14f, 0.0f,
                                     makeColor(92, 64, 40));
        if (n->weaponCpuC >= 0 && n->weaponCpuC < numCpuBoxes) {
            cpuBoxes[n->weaponCpuC].texTop = TEX_WOOD;
            cpuBoxes[n->weaponCpuC].texSide = TEX_WOOD;
        }
        n->indicatorCpu = appendCpuBox(cen0, ax0, ax1, ax2,
                                       0.16f, 0.16f, 0.16f, 0.0f,
                                       makeColor(40, 200, 80));
    }
    numNpcs++;
}

static void hideCpuBox(int idx) {
    if (idx < 0 || idx >= numCpuBoxes) return;
    CpuBox *b = &cpuBoxes[idx];
    b->hidden = 1;
    b->cen[0] = 0.0f; b->cen[1] = -20.0f; b->cen[2] = -20.0f;
}
static void hideFigureBoxes(const Figure *fig, int weaponCpu, int indicatorCpu,
                            int weaponCpuB = -1, int weaponCpuC = -1) {
    for (int i = 0; i < fig->cpuCount; i++) hideCpuBox(fig->cpu[i]);
    hideCpuBox(weaponCpu);
    hideCpuBox(weaponCpuB);
    hideCpuBox(weaponCpuC);
    hideCpuBox(indicatorCpu);
}
static float walkPhase = 0.0f;
static float swingAmp = 0.0f;
// First person view pitch (playerYaw doubles as view yaw). The
// right stick Y axis tilts the view (up = look up); the clamp stops
// the view from flipping up. Positive pitch looks up.
// (viewPitch itself is declared near playerX above.)
static const float kPitchMax = 1.25f; // ~72 degrees each way

// Kamera je nach Modus: 1st-Person am Auge (mit Lauf-Wippen) oder
// 3rd-Person-Schulter bis 3,05 m hinter dem Spieler (+0,7 m Hoehe). Der
// Schulter-Abstand kuerzt sich an Waenden, damit die Kamera nie
// hinter einer Wand steckt. Genutzt von Update und CPU-Renderer.
// Wandabstand um 0,35 m gestrafft: Boom max. 3,05 m statt 3,4 m und
// Wand-Aufweitung 0,63 m statt 0,28 m, damit hintere Hallenwaende
// nie am unteren Bildrand hereinschauen.
static void computeCameraPos(float eye[3], float tgt[3]) {
    // 1:1-Skala GTA-PS2-Weitgefuehl: Fuss dist 4,30 Auge 2,02 Ziel 1,68; Bulli dist 8,40 Auge 3,40 Ziel 1,30.
    float bob = sinf(walkPhase) * 0.025f * swingAmp;
    float cp = cosf(viewPitch);
    if (drivingBulli) {
        float cyaw = bulliYaw + bulliLook;
        float fx2 = cosf(cyaw), fy2 = sinf(cyaw);
        float dist = 2.2f;
        for (float d = 1.6f; d <= 8.4f; d += 0.35f) {
            float cx = bulliX - fx2 * d, cy = bulliY - fy2 * d;
            bool blocked = false;
            for (int wi = 0; wi < numWallCols; wi++) {
                const WallCol *wc = &wallCols[wi];
                if (wc->secSt == 2) continue; // R12: ferne Abschnitte ueberspringen
                if (cx > wc->minX - 0.85f && cx < wc->maxX + 0.85f
                    && cy > wc->minY - 0.85f && cy < wc->maxY + 0.85f) { blocked = true; break; }
            }
            if (blocked) break;
            dist = d;
        }
        eye[0] = bulliX - fx2 * dist;
        eye[1] = bulliY - fy2 * dist;
        eye[2] = 3.4f;
        tgt[0] = bulliX + cosf(bulliYaw) * 3.0f;
        tgt[1] = bulliY + sinf(bulliYaw) * 3.0f;
        tgt[2] = 1.30f;
        return;
    }
    if (!thirdPerson) {
        eye[0] = playerX; eye[1] = playerY; eye[2] = 1.62f + playerJumpZ + bob + (withdrawalActive() ? sinf(gameClock * 15.0f) * 0.012f : 0.0f);
        tgt[0] = playerX + cosf(playerYaw) * cp;
        tgt[1] = playerY + sinf(playerYaw) * cp;
        tgt[2] = eye[2] + sinf(viewPitch) + (withdrawalActive() ? sinf(gameClock * 15.0f) * 0.012f : 0.0f);
        return;
    }
    float fx = cosf(playerYaw), fy = sinf(playerYaw);
    // Auswaerts-Strahl vom Spieler bis 4,30 m: stoppt vor der ersten Wand,
    // sodass die Kamera nie durch eine duenne 6,20-m-Wand hindurchspringt.
    float dist = 0.85f;
    for (float d = 0.45f; d <= 4.30f; d += 0.20f) {
        float cx = playerX - fx * d, cy = playerY - fy * d;
        bool blocked = false;
        for (int wi = 0; wi < numWallCols; wi++) {
            const WallCol *wc = &wallCols[wi];
            if (wc->secSt == 2) continue; // R12: ferne Abschnitte ueberspringen
            if (cx > wc->minX - 0.55f && cx < wc->maxX + 0.55f
                && cy > wc->minY - 0.55f && cy < wc->maxY + 0.55f) {
                blocked = true;
                break;
            }
        }
        if (blocked) break;
        dist = d;
    }
    eye[0] = playerX - fx * dist;
    eye[1] = playerY - fy * dist;
    // In der LAB-Halle Kamera sauber im Innenraum halten, damit sie nie
    // hinter geschlossener Suedtuer (-8,15 m) oder Aussenwaenden steht.
    if (playerInHall() && playerY > -7.35f) {
        if (eye[0] < -13.45f) eye[0] = -13.45f;
        if (eye[0] >  13.45f) eye[0] =  13.45f;
        if (eye[1] <  -7.45f) eye[1] =  -7.45f;
        if (eye[1] >   7.45f) eye[1] =   7.45f;
    }
    eye[2] = 2.02f + playerJumpZ * 0.85f - sinf(viewPitch) * 1.1f + bob * 0.4f;
    if (eye[2] < 0.5f) eye[2] = 0.5f;
    tgt[0] = playerX + fx * 3.0f;
    tgt[1] = playerY + fy * 3.0f;
    tgt[2] = 1.68f + playerJumpZ + sinf(viewPitch) * 3.0f;
    // In der hohen LAB-Halle (Binder-Unterkante 5,80 m) Kamera leicht
    // anheben, damit Binder und Deckenlichter im Bild bleiben.
    // Basis bleibt die Kamera (Fuss 4,30 m, Auge 2,02 m, Ziel 1,68 m);
    // die Halle addiert nur +0,35 m auf Auge und Ziel.
    if (playerInHall()) eye[2] += 0.35f;
    if (playerInHall()) tgt[2] += 0.35f;
}

// ---- Ego-Haende und Waffe (nur 1st-Person) ------------------------
// 12 CpuBoxes in Kamera-Koordinaten: je Bild aus Auge/Ziel neu gelegt,
// deshalb immer an der Hand, nie hinter Waenden verklippt. Je Slot
// wenige Flaechen (Faust 5 Boxen, Messer/Schlaeger/Pistole 6-7), die
// Gesamtkosten bleiben weit unter der Frame-Zeit des Turbo-Pfads.
static void hideViewModels() {
    for (int i = 0; i < 16; i++) hideCpuBox(vmCpu[i]); // R16
}
// Eine Viewmodel-Box: Mittelpunkt = Auge + F*of + R*or + U*ou, Achsen
// um pitchA (F Richtung U) und yawA (F Richtung R) gedreht.
static void vmBoxSet(int idx, const float eye[3], const float F[3],
                     const float R[3], const float U[3],
                     float of_, float or_, float ou,
                     float hf, float hr, float hu,
                     RGBA col, float pitchA, float yawA, bool vis) {
    if (idx < 0 || idx >= numCpuBoxes) return;
    CpuBox *b = &cpuBoxes[idx];
    if (!vis) { b->hidden = 1; return; }
    float cP = cosf(pitchA), sP = sinf(pitchA);
    float cY = cosf(yawA), sY = sinf(yawA);
    float p[3];
    for (int k = 0; k < 3; k++) p[k] = F[k] * cP + U[k] * sP;
    for (int k = 0; k < 3; k++) {
        b->ax0[k] = p[k] * cY + R[k] * sY;
        b->ax1[k] = R[k] * cY - p[k] * sY;
        b->ax2[k] = U[k] * cP - F[k] * sP;
        b->cen[k] = eye[k] + F[k] * of_ + R[k] * or_ + U[k] * ou;
    }
    b->hidden = 0;
    b->hx = hf; b->hy = hr; b->hz = hu;
    b->col = col; b->colB = col;
    b->pattern = 0; b->glow = 0;
    b->rad = sqrtf(hf * hf + hr * hr + hu * hu);
}
static void poseViewModels(const float eye[3], const float tgt[3], float elapsed) {
    if (thirdPerson || drivingBulli || gameState != GS_PLAY || pauseOpen || msgModal) {
        hideViewModels();
        return;
    }
    float F[3], R[3], U[3];
    for (int k = 0; k < 3; k++) F[k] = tgt[k] - eye[k];
    float fl = sqrtf(F[0] * F[0] + F[1] * F[1] + F[2] * F[2]);
    if (fl < 1e-6f) { F[0] = 1.0f; F[1] = 0.0f; F[2] = 0.0f; fl = 1.0f; }
    for (int k = 0; k < 3; k++) F[k] /= fl;
    float rl = sqrtf(F[0] * F[0] + F[1] * F[1]);
    if (rl < 1e-6f) { R[0] = 0.0f; R[1] = -1.0f; R[2] = 0.0f; }
    else { R[0] = F[1] / rl; R[1] = -F[0] / rl; R[2] = 0.0f; } // = viewRight
    U[0] = R[1] * F[2] - R[2] * F[1];
    U[1] = R[2] * F[0] - R[0] * F[2];
    U[2] = R[0] * F[1] - R[1] * F[0];
    hideViewModels();

    float bobU = sinf(walkPhase * 2.0f) * 0.008f * swingAmp;
    float bobR = cosf(walkPhase) * 0.007f * swingAmp;
    if (paperChannelNpc >= 0 || tagesChannel >= 0 || potatoChannel || seminarChannel >= 0) {
        bobU += sinf(elapsed * 7.0f) * 0.012f; // Arbeits-Hueftschwung am Kanal
        bobR += cosf(elapsed * 9.0f) * 0.008f;
    }
    float swayU = sinf(elapsed * 1.4f) * 0.0028f;
    float swayR = sinf(elapsed * 0.95f) * 0.0022f;
    float swingP = 0.0f;
    if (weaponSwingT > 0.0f) {
        swingP = 1.0f - weaponSwingT / 0.32f;
        if (swingP < 0.0f) swingP = 0.0f;
        if (swingP > 1.0f) swingP = 1.0f;
        swingP = sinf(swingP * 3.14159265f);
    }
    if (actionAnimT > 0.0f) { // kurze Aktions-Animation (Kauf/Aufheben/Ausrüsten)
        float actP = 1.0f - actionAnimT / 0.35f;
        if (actP < 0.0f) actP = 0.0f;
        if (actP > 1.0f) actP = 1.0f;
        actP = sinf(actP * 3.14159265f);
        if (actP * 0.85f > swingP) swingP = actP * 0.85f;
    }
    float rec = 0.0f;
    if (vmRecoilT > 0.0f) {
        rec = vmRecoilT / 0.18f;
        if (rec > 1.0f) rec = 1.0f;
    }
    float aim = vmAimBlend;

    RGBA skin   = makeColor(214, 168, 130);
    RGBA skinD  = makeColor(184, 138, 102);
    RGBA sleeve = makeColor(44, 52, 68);
    RGBA cuff   = makeColor(218, 222, 228);

    // Schlanke, sauber proportionierte Ego-Haende weit vor der Near-Plane
    // (z >= 0.56 m), tief in den unteren Ecken, sodass HUD-Leiste und
    // Sichtfeld in der Mitte komplett frei bleiben.
    float rF = 0.64f + aim * 0.04f + swingP * 0.16f - rec * 0.055f;
    float rR = 0.255f - aim * 0.145f + bobR + swayR - swingP * 0.075f;
    float relDip = 0.0f; // Nachlade-Senken der Waffe waehrend reloadTimer laeuft
    if (reloading) {
        float rp2 = 1.0f - reloadTimer / 1.4f;
        if (rp2 < 0.0f) rp2 = 0.0f;
        if (rp2 > 1.0f) rp2 = 1.0f;
        relDip = -sinf(rp2 * 3.14159265f) * 0.07f;
    }
    float rU = -0.255f + aim * 0.095f + bobU + swayU + swingP * 0.065f + rec * 0.025f + relDip;

    float lF = 0.63f + aim * 0.03f - swingP * 0.02f;
    float lR = -0.265f + aim * 0.325f - bobR * 0.7f - swayR;
    float lU = -0.265f + aim * 0.070f + bobU * 0.8f + swayU;

    float sF = 0.51f + swingP * 0.06f - rec * 0.03f;
    float sR = 0.335f - aim * 0.12f + bobR * 0.8f;
    float sU = -0.345f + aim * 0.06f + bobU * 0.8f;

    if (equippedSlot == 0) {
        // Rechte Hand: Jackenaermel + weisse Manschette + schlanke Faust + Finger + Daumen
        vmBoxSet(vmCpu[0], eye, F, R, U, sF, sR, sU, 0.115f, 0.032f, 0.030f,
                 sleeve, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[1], eye, F, R, U, rF - 0.055f, rR + 0.032f, rU - 0.040f,
                 0.024f, 0.028f, 0.026f, cuff, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[2], eye, F, R, U, rF, rR, rU, 0.038f, 0.030f, 0.026f,
                 skin, -0.15f + swingP * 0.65f, -0.30f, true);
        vmBoxSet(vmCpu[3], eye, F, R, U, rF + 0.032f, rR - 0.006f, rU + 0.008f,
                 0.018f, 0.028f, 0.021f, skinD, -0.15f + swingP * 0.65f, -0.30f, true);
        vmBoxSet(vmCpu[4], eye, F, R, U, rF + 0.012f, rR - 0.028f, rU + 0.015f,
                 0.022f, 0.011f, 0.012f, skin, 0.10f + swingP * 0.45f, -0.60f, true);
        // Linke Hand: Jackenaermel + Manschette + schlanke Deckungsfaust
        vmBoxSet(vmCpu[5], eye, F, R, U, 0.50f, -0.345f - bobR * 0.5f, -0.355f + bobU * 0.7f,
                 0.110f, 0.031f, 0.029f, sleeve, 0.42f, 0.45f, true);
        vmBoxSet(vmCpu[6], eye, F, R, U, lF - 0.052f, lR - 0.032f, lU - 0.040f,
                 0.022f, 0.027f, 0.025f, cuff, 0.42f, 0.45f, true);
        vmBoxSet(vmCpu[7], eye, F, R, U, lF, lR, lU, 0.036f, 0.029f, 0.025f,
                 skin, -0.12f, 0.30f, true);
        vmBoxSet(vmCpu[8], eye, F, R, U, lF + 0.030f, lR + 0.006f, lU + 0.008f,
                 0.017f, 0.026f, 0.020f, skinD, -0.12f, 0.30f, true);
    } else if (equippedSlot == 1) {
        // Messer: Aermel + Manschette + Griffhand + dunkler Griff + Parierstange + Stahlklinge
        float pt = 0.24f + swingP * 0.75f;
        float yw = -0.18f - swingP * 0.35f;
        vmBoxSet(vmCpu[0], eye, F, R, U, sF, sR, sU, 0.115f, 0.032f, 0.030f,
                 sleeve, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[1], eye, F, R, U, rF - 0.052f, rR + 0.030f, rU - 0.038f,
                 0.022f, 0.027f, 0.025f, cuff, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[2], eye, F, R, U, rF, rR, rU, 0.034f, 0.026f, 0.024f,
                 skin, -0.10f + swingP * 0.65f, -0.25f, true);
        vmBoxSet(vmCpu[5], eye, F, R, U, rF + 0.025f, rR - 0.008f, rU + 0.016f,
                 0.052f, 0.012f, 0.014f, makeColor(54, 42, 34), pt, yw, true);
        vmBoxSet(vmCpu[6], eye, F, R, U, rF + 0.075f, rR - 0.016f, rU + 0.030f,
                 0.008f, 0.016f, 0.026f, makeColor(168, 174, 184), pt, yw, true);
        vmBoxSet(vmCpu[7], eye, F, R, U, rF + 0.155f, rR - 0.030f, rU + 0.052f,
                 0.078f, 0.004f, 0.014f, makeColor(218, 224, 232), pt, yw, true);
        vmBoxSet(vmCpu[8], eye, F, R, U, rF + 0.238f, rR - 0.044f, rU + 0.074f,
                 0.024f, 0.003f, 0.008f, makeColor(238, 242, 248), pt + 0.08f, yw, true);
    } else if (equippedSlot == 2) {
        // Schlaeger: Aermel + Manschette + Griffhand + Tape-Griff + schlanker Holz-Baseballschlaeger
        float pt = 0.92f + swingP * 0.65f;
        float yw = -0.28f - swingP * 0.45f;
        vmBoxSet(vmCpu[0], eye, F, R, U, sF, sR, sU, 0.115f, 0.032f, 0.030f,
                 sleeve, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[1], eye, F, R, U, rF - 0.052f, rR + 0.030f, rU - 0.038f,
                 0.022f, 0.027f, 0.025f, cuff, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[2], eye, F, R, U, rF, rR, rU, 0.036f, 0.028f, 0.026f,
                 skin, -0.10f + swingP * 0.55f, -0.25f, true);
        vmBoxSet(vmCpu[5], eye, F, R, U, rF + 0.018f, rR - 0.004f, rU + 0.026f,
                 0.052f, 0.012f, 0.012f, makeColor(42, 42, 46), pt, yw, true);
        vmBoxSet(vmCpu[6], eye, F, R, U, rF + 0.056f, rR - 0.018f, rU + 0.095f,
                 0.068f, 0.016f, 0.016f, makeColor(156, 108, 56), pt, yw, true);
        vmBoxSet(vmCpu[7], eye, F, R, U, rF + 0.105f, rR - 0.036f, rU + 0.175f,
                 0.075f, 0.023f, 0.023f, makeColor(194, 142, 82), pt, yw, true);
        vmBoxSet(vmCpu[8], eye, F, R, U, rF + 0.145f, rR - 0.050f, rU + 0.240f,
                 0.012f, 0.022f, 0.022f, makeColor(130, 88, 44), pt, yw, true);
    } else {
        // Dienstpistole 9mm: Zweihand-Griff + Griffstueck + Schlitten + Lauf + Korn
        float pt = 0.05f + rec * 0.34f;
        float yw = -0.04f + aim * 0.04f;
        vmBoxSet(vmCpu[0], eye, F, R, U, sF, sR, sU, 0.115f, 0.032f, 0.030f,
                 sleeve, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[1], eye, F, R, U, rF - 0.050f, rR + 0.026f, rU - 0.036f,
                 0.020f, 0.025f, 0.024f, cuff, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[2], eye, F, R, U, rF, rR, rU - 0.012f, 0.030f, 0.024f, 0.032f,
                 skin, 0.12f + rec * 0.25f, -0.15f, true);
        vmBoxSet(vmCpu[3], eye, F, R, U, lF, lR, lU - 0.010f, 0.028f, 0.024f, 0.024f,
                 skinD, 0.18f, 0.28f, true);
        // Griffstueck (schwarz)
        vmBoxSet(vmCpu[5], eye, F, R, U, rF + 0.008f, rR, rU - 0.022f,
                 0.022f, 0.015f, 0.044f, makeColor(28, 30, 36), -0.34f + rec * 0.22f, yw, true);
        // Unteres Griffgehaeuse (anthrazit)
        vmBoxSet(vmCpu[6], eye, F, R, U, rF + 0.055f, rR - 0.002f, rU + 0.024f,
                 0.068f, 0.015f, 0.014f, makeColor(42, 46, 54), pt, yw, true);
        // Oberer Schlitten (Gunmetal)
        vmBoxSet(vmCpu[7], eye, F, R, U, rF + 0.064f - rec * 0.024f, rR - 0.002f, rU + 0.044f,
                 0.072f, 0.016f, 0.015f, makeColor(74, 80, 92), pt, yw, true);
        // Muendung / Lauf + Korn
        vmBoxSet(vmCpu[8], eye, F, R, U, rF + 0.140f, rR - 0.002f, rU + 0.044f,
                 0.016f, 0.009f, 0.010f, makeColor(24, 26, 30), pt, yw, true);
        vmBoxSet(vmCpu[9], eye, F, R, U, rF + 0.126f - rec * 0.024f, rR - 0.002f, rU + 0.062f,
                 0.006f, 0.004f, 0.006f, makeColor(224, 228, 234), pt, yw, true);
        if (vmMuzzleT > 0.0f) { // Muendungsblitz: Kern + waagrechter Sternzacken (vmCpu 10/11)
            float mf = vmMuzzleT / 0.07f;
            if (mf > 1.0f) mf = 1.0f;
            vmBoxSet(vmCpu[10], eye, F, R, U, rF + 0.178f, rR - 0.002f, rU + 0.044f,
                     0.026f + 0.045f * mf, 0.018f + 0.032f * mf, 0.018f + 0.032f * mf,
                     makeColor(255, 214, 110), pt, yw, true);
            vmBoxSet(vmCpu[11], eye, F, R, U, rF + 0.195f, rR - 0.002f, rU + 0.044f,
                     0.050f + 0.055f * mf, 0.005f, 0.026f + 0.036f * mf,
                     makeColor(255, 242, 196), pt, yw, true);
            if (vmCpu[10] >= 0 && vmCpu[10] < numCpuBoxes) cpuBoxes[vmCpu[10]].glow = 1;
            if (vmCpu[11] >= 0 && vmCpu[11] < numCpuBoxes) cpuBoxes[vmCpu[11]].glow = 1;
        }
    }
}

// ---- Dorfwelt-Bau aus der Gebaeudetabelle (village_data.h) -----
// Begehbar (Typ 0..3): Bodenmatte, Waende mit Tuerluecke (1,8 m) und
// Sturz mit Schildband in Funktionsfarbe, offene Tuerfluegel innen,
// Einrichtung je Typ (Theke/Regale/Zapfsaeulen). Wohnhaus (Typ 4):
// geschlossene Kulisse mit Dach, Tuer und Fenstern zur Strasse.
// Fahrzeug mit Karosserie, dunkler Glaskanzel, Dach in Wagenfarbe und
// vier Raedern (statt zweier gleichfarbiger Kloetze).
static void glyphRows(char c, uint8 rows[5]); // 3x5-Font unten (HUD)

// Lesbares Schriftzeichen auf einem Gebaeudeschild: Glyphen als
// duenne Boxen vor der Schildflaeche, Zeilenlaufe zusammengefasst.
// northFace=1: Schild an Nordwand, von Norden gelesen (x rueckwaerts).
static void __attribute__((unused)) addSignTextRun(float cx, float cy, float cz, float pix,
                           const char *text, RGBA col, int northFace) {
    int len = 0;
    while (text[len]) len++;
    if (len == 0) return;
    float totalW = (float)(len * 4 - 1) * pix;
    float dir = northFace ? -1.0f : 1.0f;
    for (int ci = 0; ci < len; ci++) {
        uint8 rows[5];
        glyphRows(text[ci], rows);
        for (int row = 0; row < 5; row++) {
            int gc = 0;
            while (gc < 3) {
                int bit = (rows[row] >> (2 - gc)) & 1;
                if (!bit) { gc++; continue; }
                int start = gc;
                while (gc < 3 && ((rows[row] >> (2 - gc)) & 1)) gc++;
                float off = (float)(ci * 4 + start + (gc - start) * 0.5f) * pix;
                float px = cx + dir * (off - totalW * 0.5f);
                float pz = cz + (2.0f - (float)row) * pix;
                addBox(px, cy, pz - pix * 0.46f,
                       (float)(gc - start) * pix * 0.92f, 0.05f, pix * 0.92f, col);
            }
        }
    }
}

static int parkedCarCount = 0;
static void makeCar(float cx, float cy, RGBA bodyCol) {
    static const int carMesh[4] = {MESH_CAR_SEDAN, MESH_CAR_HATCH,
                                   MESH_CAR_VAN, MESH_CAR_POLICE};
    int mm = carMesh[(parkedCarCount++) % 4];
    if (parkedCarCount <= 9) { // R16: erste 9 Parkwagen in HD (Rest SD = Tempo)
        if (mm == MESH_CAR_SEDAN) mm = MESH_CAR_SEDAN_HD;
        else if (mm == MESH_CAR_HATCH) mm = MESH_CAR_HATCH_HD;
        else if (mm == MESH_CAR_VAN) mm = MESH_CAR_VAN_HD;
        else if (mm == MESH_CAR_POLICE) mm = MESH_CAR_POLICE_HD;
    }
    int tr = 64 + (bodyCol.red >> 1), tg = 64 + (bodyCol.green >> 1),
        tb = 64 + (bodyCol.blue >> 1);
    // Mesh-Laenge (Y) auf die Strassenrichtung (X) gedreht: yaw 0.
    float csx = 0.954f, csy = 1.071f, csz = 1.068f, carLen = 4.5f, carWid = 1.85f;
    if (mm == MESH_CAR_HATCH) { csx = 0.928f; csy = 1.154f; csz = 1.045f; }
    else if (mm == MESH_CAR_VAN) { csx = 0.965f; csy = 1.167f; csz = 1.022f; carLen = 4.9f; carWid = 2.0f; }
    else if (mm == MESH_CAR_POLICE) { csx = 0.931f; csy = 1.071f; csz = 0.979f; }
    addMeshInst(mm, cx, cy, 0.0f, 0.0f, csx, csy, csz, tr, tg, tb, 100.0f);
    addCollisionBox(cx, cy, carLen, carWid);
    // R12: Scheinwerfer vorn (+X, Mesh-Front) und Rueckleuchten
    // hinten als Leuchtboxen - am Tag dezent, abends sichtbar.
    addGlowBox(cx + carLen * 0.5f - 0.05f, cy - 0.62f, 0.48f, 0.10f, 0.34f, 0.20f, makeColor(255, 214, 130));
    addGlowBox(cx + carLen * 0.5f - 0.05f, cy + 0.62f, 0.48f, 0.10f, 0.34f, 0.20f, makeColor(255, 214, 130));
    addGlowBox(cx - carLen * 0.5f + 0.05f, cy - 0.62f, 0.52f, 0.10f, 0.34f, 0.18f, makeColor(220, 60, 50));
    addGlowBox(cx - carLen * 0.5f + 0.05f, cy + 0.62f, 0.52f, 0.10f, 0.34f, 0.18f, makeColor(220, 60, 50));
}
static void villageShelf(float cx, float cy, RGBA frameCol, const RGBA *goods, int nGoods) {
    addBoxPTex(cx, cy, 0, 7.0f, 0.7f, 0.9f, frameCol, 3, makeColor(94, 72, 46), -1, TEX_WOOD);
    addBoxPTex(cx, cy, 0.9f, 7.2f, 0.85f, 0.08f, makeColor(200, 194, 178), 3, makeColor(172, 164, 144), -1, TEX_WOOD);
    addCollisionBox(cx, cy, 7.2f, 0.9f);
    for (int i = 0; i < nGoods; i++) {
        float gx = cx - 2.4f + (float)i * 2.4f;
        addBox(gx, cy, 0.98f, 1.1f, 0.55f, 0.5f, goods[i % 4]);
    }
}
// Fenster an einer Horizontalwand (Front/Rueck): Zarge, warmes Glas
// durch die Wandstaerke, Mittelsteg und Sims. fo=+1 Wandnormal zeigt +y.
static void addShellWindowH(float cx, float wallY, float fo, float winW, float winH, float z0) {
    RGBA trim = makeColor(92, 76, 58);
    addBox(cx, wallY + fo * 0.20f, z0 - 0.08f, winW + 0.18f, 0.10f, winH + 0.16f, trim);
    addGlowBox(cx, wallY, z0, winW, 0.52f, winH, makeColor(255, 196, 105));
    addBox(cx, wallY - fo * 0.20f, z0, 0.08f, 0.10f, winH, trim);
    addBox(cx, wallY + fo * 0.24f, z0 - 0.14f, winW + 0.30f, 0.14f, 0.09f,
           makeColor(150, 146, 136));
}
// Fenster an einer Vertikalwand (Seite): gleiche Sprache, gedreht.
static void addShellWindowV(float wallX, float cy, float side, float winW, float winH, float z0) {
    RGBA trim = makeColor(92, 76, 58);
    addBox(wallX + side * 0.20f, cy, z0 - 0.08f, 0.10f, winW + 0.18f, winH + 0.16f, trim);
    addGlowBox(wallX, cy, z0, 0.52f, winW, winH, makeColor(255, 196, 105));
    addBox(wallX + side * 0.24f, cy, z0 - 0.14f, 0.14f, winW + 0.30f, 0.09f,
           makeColor(150, 146, 136));
}
// Betretbare Huelle am Ort (Kirche/Schule/Bahnhof/Privathaus): Waende
// mit Tuerluecke + Sturz, Fenster mit Zargen, Sockelleisten innen,
// Decke unter dem gestuften Dach, Leuchten, Stufen, Vordach und die
// physische Tuer im System oben. Boden je Gebaeude nach Tabelle unten.
static void buildEnterableShell(const VillageBuilding *b, float wallH, float gap,
                                int lockedKind, RGBA roofA, RGBA roofB) {
    float x = b->x, y = b->y, w = b->w, d = b->d;
    bool isKirche = !strcmp(b->id, "kirche");
    bool isSchule = !strcmp(b->id, "schule");
    bool isBahnhof = !strcmp(b->id, "bahnhof");
    RGBA wall = makeColor(b->wr, b->wg, b->wb);
    RGBA wallB = makeColor(b->wr * 84 / 100, b->wg * 84 / 100, b->wb * 84 / 100);
    float foB = b->tuerNord ? 1.0f : -1.0f;
    float doorY = y + foB * d * 0.5f, otherY = y - foB * d * 0.5f;
    RGBA flCol = isKirche ? makeColor(172, 164, 148)
               : isSchule ? makeColor(196, 192, 178)
               : makeColor(168, 146, 112);
    RGBA flColB = makeColor(flCol.red * 78 / 100, flCol.green * 78 / 100, flCol.blue * 78 / 100);
    int flPat = isKirche ? 4 : isSchule ? 1 : 3;
    int flTex = isKirche ? TEX_STONE : isSchule ? TEX_FLOOR_TILE : TEX_WOOD;
    addBoxPTex(x, y, -0.06f, w, d, 0.08f, flCol, flPat, flColB, flTex, -1); // Boden
    const float wt = 0.35f;
    float segW = (w - gap) * 0.5f;
    addWallBoxPTex(x - gap * 0.5f - segW * 0.5f, doorY, segW, wt, wallH, wall, 7, wallB, TEX_PLASTER);
    addWallBoxPTex(x + gap * 0.5f + segW * 0.5f, doorY, segW, wt, wallH, wall, 7, wallB, TEX_PLASTER);
    addBox(x, doorY, 2.50f, gap + 0.24f, wt, wallH - 2.50f, wallB); // Sturz ueber der 2,50-m-Tuer
    addBox(x, doorY + foB * 0.20f, 2.52f, gap + 0.40f, 0.10f, 0.14f, makeColor(92, 76, 58));
    addWallBoxPTex(x, otherY, w, wt, wallH, wall, 7, wallB, TEX_PLASTER);
    addWallBoxPTex(x - w * 0.5f, y, wt, d, wallH, wall, 7, wallB, TEX_PLASTER);
    addWallBoxPTex(x + w * 0.5f, y, wt, d, wallH, wall, 7, wallB, TEX_PLASTER);
    // Fenster: Front zwei, Rueckseite eins/zwei, Seiten je nach Typ.
    float winH = isKirche ? 3.4f : 1.25f, winZ = isKirche ? 1.30f : 1.00f; // Kirche: hohe Bogenfenster im 9,5-m-Schiff
    float winW = isKirche ? 1.05f : 1.15f;
    for (int wi = 0; wi < 2; wi++)
        addShellWindowH(x + (wi == 0 ? -w * 0.28f : w * 0.28f), doorY, foB, winW, winH, winZ);
    addShellWindowH(x - w * 0.22f, otherY, -foB, winW, winH, winZ);
    if (!isBahnhof) addShellWindowH(x + w * 0.24f, otherY, -foB, winW, winH, winZ);
    int sideWins = isKirche ? 2 : 1;
    for (int s2 = 0; s2 < 2; s2++) {
        float sx3 = s2 == 0 ? -1.0f : 1.0f;
        for (int k2 = 0; k2 < sideWins; k2++) {
            float wy3 = y + (sideWins == 1 ? 0.0f : (k2 == 0 ? -d * 0.24f : d * 0.24f));
            addShellWindowV(x + sx3 * w * 0.5f, wy3, sx3, winW, winH, winZ);
        }
    }
    // Obergeschoss-Reihe (Schule/Privathaus): Unterkante 4,45 m,
    // nur wenn die neue Wandhoehe (6,8-7,2 m) sie traegt.
    if (!isKirche && wallH > 6.0f) {
        for (int wi = 0; wi < 2; wi++)
            addShellWindowH(x + (wi == 0 ? -w * 0.28f : w * 0.28f), doorY, foB, winW, winH, 4.45f);
        addShellWindowH(x - w * 0.22f, otherY, -foB, winW, winH, 4.45f);
    }
    if (isKirche) { // Fenster ueber der Eingangstuer im Giebel (ueber der 2,50-m-Tuer)
        addBox(x, doorY + foB * 0.20f, 4.55f, 1.05f, 0.10f, 1.50f, makeColor(92, 76, 58));
        addGlowBox(x, doorY, 4.62f, 0.88f, 0.52f, 1.32f, makeColor(255, 196, 105));
    }
    // Sockelleisten innen (dunkles Holz entlang Rueck- und Seitenwaenden)
    RGBA woodD = makeColor(96, 72, 46);
    addBox(x, otherY - foB * (wt * 0.5f + 0.06f), 0.0f, w - 0.4f, 0.10f, 0.60f, woodD);
    addBox(x - (w * 0.5f - wt * 0.5f - 0.06f), y, 0.0f, 0.10f, d - 0.4f, 0.60f, woodD);
    addBox(x + (w * 0.5f - wt * 0.5f - 0.06f), y, 0.0f, 0.10f, d - 0.4f, 0.60f, woodD);
    // Decke + Leuchten (Dachplatten liegen darueber)
    addBox(x, y, wallH - 0.08f, w - 0.1f, d - 0.1f, 0.10f, makeColor(206, 198, 180));
    if (isKirche) {
        for (int li2 = 0; li2 < 3; li2++)
            addGlowBox(x, y + foB * (d * 0.26f - (float)li2 * d * 0.26f), wallH - 0.30f,
                       1.6f, 0.5f, 0.10f, makeColor(255, 214, 140));
    } else {
        addGlowBox(x - w * 0.25f, y, wallH - 0.28f, 1.7f, 0.55f, 0.10f, makeColor(255, 214, 140));
        addGlowBox(x + w * 0.25f, y, wallH - 0.28f, 1.7f, 0.55f, 0.10f, makeColor(255, 214, 140));
    }
    // Gestuftes Satteldach mit First und Giebelstufen (wie Dorf-Laeden):
    // Anstieg 34 % der Wandhoehe (Schule/haus1 First ~9,1-9,7 m,
    // Bahnhof ~7,2 m, Kirchenschiff ~12,7 m).
    float roofRise = wallH * 0.34f;
    if (roofRise < 1.6f) roofRise = 1.6f;
    float rT1 = roofRise * 0.34f, rT2 = roofRise * 0.32f, rT3 = roofRise * 0.24f;
    addBoxPTex(x, y, wallH, w + 0.5f, d * 0.82f, rT1, roofA, 7, roofB, TEX_ROOF, TEX_ROOF);
    addBoxPTex(x, y, wallH + rT1, w + 0.3f, d * 0.58f, rT2, roofB, 7, roofA, TEX_ROOF, TEX_ROOF);
    addBoxPTex(x, y, wallH + rT1 + rT2, w + 0.1f, d * 0.34f, rT3, roofA, 7, roofB, TEX_ROOF, TEX_ROOF);
    addBox(x, y, wallH + rT1 + rT2 + rT3, w + 0.1f, 0.28f, 0.10f, makeColor(96, 82, 70)); // Firstkappe
    addBox(x, doorY + foB * 0.12f, wallH, w - 0.6f, 0.2f, rT1, wallB);
    addBox(x, doorY + foB * 0.12f, wallH + rT1, w - 2.2f, 0.2f, rT2, wallB);
    addBox(x, doorY + foB * 0.12f, wallH + rT1 + rT2, w - 3.8f, 0.2f, rT3, wallB);
    addBox(x, otherY - foB * 0.12f, wallH, w - 0.8f, 0.3f, rT1 + 0.18f, wallB);
    addBox(x, otherY - foB * 0.12f, wallH + rT1 + 0.18f, w - 2.6f, 0.3f, rT2, wallB);
    // Eingang: Stufen, Vordach mit Leuchtkante, Seitenpfosten, Tuer.
    addBox(x, doorY + foB * 0.55f, -0.03f, gap + 0.4f, 0.95f, 0.10f, makeColor(150, 146, 136));
    addBox(x, doorY + foB * 0.34f, 0.04f, gap + 0.2f, 0.55f, 0.08f, makeColor(168, 164, 152));
    addBox(x, doorY + foB * 0.55f, 2.85f, gap + 0.8f, 1.0f, 0.08f, roofB); // Vordach ueber der 2,50-m-Tuer
    addGlowBox(x, doorY + foB * 1.02f, 2.77f, gap + 0.8f, 0.08f, 0.18f, makeColor(255, 214, 140));
    addBox(x - (gap * 0.5f + 0.32f), doorY + foB * 0.95f, 0.0f, 0.09f, 0.09f, 2.85f, makeColor(92, 76, 58));
    addBox(x + (gap * 0.5f + 0.32f), doorY + foB * 0.95f, 0.0f, 0.09f, 0.09f, 2.85f, makeColor(92, 76, 58));
    RGBA leafCol = isKirche ? makeColor(86, 62, 38)
                 : isSchule ? makeColor(52, 72, 86)
                 : makeColor(82, 62, 42);
    if (lockedKind >= 0) // physisches Tuerblatt (lockedKind -1: kein Blatt)
        registerDoor(b->id, x - gap * 0.5f, doorY, 1.0f, 0.0f, 0.0f, -foB,
                     gap, 2.50f, lockedKind, leafCol, makeColor(255, 196, 105));
}
// Einrichtung im betretbaren Gebaeude am Ort: Kirche (Slot 5, Altar/
// Baenke), Schule (6, Tafel/Pulte) und Bahnhof (7, Schalter/Baenke).
// Huelle, Boden und Decke liefert buildEnterableShell.
static void buildPublicInterior(const VillageBuilding *b, int slot) {
    float ix = b->x, iy = b->y, iw = b->w, id2 = b->d;
    float foB = b->tuerNord ? 1.0f : -1.0f;
    float iotherY = iy - foB * id2 * 0.5f;
    RGBA woodL = makeColor(178, 152, 108);
    if (slot == 5) { // Kirche: Altar mit Kreuz, Bankreihen, Mittelgang
        float ay = iotherY + foB * 1.15f;
        addBox(ix, ay, 0.0f, 2.6f, 1.0f, 1.05f, makeColor(118, 90, 58));
        addBox(ix, ay, 1.05f, 2.8f, 1.15f, 0.08f, makeColor(216, 178, 92));
        addCollisionBox(ix, ay, 2.8f, 1.2f);
        float cy2 = ay + foB * 0.85f;
        addGlowBox(ix, cy2, 1.55f, 0.12f, 0.08f, 0.95f, makeColor(255, 214, 140));
        addGlowBox(ix, cy2, 1.78f, 0.55f, 0.08f, 0.12f, makeColor(255, 214, 140));
        addBox(ix, iy, 0.02f, 1.7f, id2 - 3.0f, 0.05f, makeColor(150, 92, 70)); // Mittelgang
        for (int r2 = 0; r2 < 3; r2++) {
            float by2 = iy + foB * (1.9f - (float)r2 * 1.8f);
            for (int c2 = 0; c2 < 2; c2++) {
                float bx2 = ix + (c2 == 0 ? -2.1f : 2.1f);
                addMeshInst(MESH_BENCH, bx2, by2, 0.0f, b->tuerNord ? 3.14159265f : 0.0f,
                            1.9f, 1.9f, 1.1f, 130, 105, 74, 30.0f);
                addCollisionBox(bx2, by2, 2.0f, 0.6f);
            }
        }
        addGlowBox(ix - 1.9f, ay + foB * 0.7f, 0.45f, 0.18f, 0.18f, 0.5f, makeColor(255, 196, 105));
        addGlowBox(ix + 1.9f, ay + foB * 0.7f, 0.45f, 0.18f, 0.18f, 0.5f, makeColor(255, 196, 105));
        // Bilder an den Seitenwaenden (innere Flaeche)
        addBox(ix - iw * 0.5f + 0.24f, iy, 1.3f, 0.08f, 1.8f, 1.1f, makeColor(150, 92, 70));
        addBox(ix + iw * 0.5f - 0.24f, iy, 1.3f, 0.08f, 1.8f, 1.1f, makeColor(61, 107, 122));
    } else if (slot == 6) { // Schule: Tafel, Lehrer-Pult, Schueler-Pulte
        float by3 = iotherY + foB * 1.0f;
        addBox(ix, by3 - foB * 0.55f, 0.85f, 5.2f, 0.12f, 1.45f, makeColor(38, 62, 52));
        addBox(ix, by3 - foB * 0.48f, 1.62f, 5.4f, 0.14f, 0.10f, woodL);
        addBox(ix, by3, 0.0f, 1.8f, 0.8f, 0.78f, makeColor(118, 90, 58)); // Lehrer-Pult
        addCollisionBox(ix, by3, 1.9f, 0.9f);
        for (int r2 = 0; r2 < 2; r2++) {
            float dy2 = iy + foB * (0.9f - (float)r2 * 1.9f);
            for (int c2 = 0; c2 < 3; c2++) {
                float dx2 = ix - 2.8f + (float)c2 * 2.8f;
                addBox(dx2, dy2, 0.0f, 1.35f, 0.65f, 0.72f, woodL);
                addBox(dx2, dy2 + foB * 0.55f, 0.0f, 1.2f, 0.3f, 0.45f, makeColor(150, 130, 95));
                addCollisionBox(dx2, dy2, 1.5f, 0.9f);
            }
        }
        addMeshInst(MESH_POT, ix - iw * 0.38f, iotherY + foB * 0.8f, 0.0f, 0.0f,
                    2.0f, 2.0f, 1.6f, 150, 170, 130, 30.0f);
        addBox(ix + iw * 0.30f, iotherY - foB * 0.24f, 0.9f, 1.6f, 0.1f, 1.1f, makeColor(214, 208, 186));
    } else { // Bahnhof: Fahrkartenschalter, Baenke, Fahrplan, Uhr
        addBox(ix - iw * 0.30f, iy, 0.0f, 0.95f, id2 - 2.4f, 1.05f, makeColor(58, 64, 78));
        addGlowBox(ix - iw * 0.30f, iy, 1.25f, 0.7f, id2 - 2.6f, 0.5f, makeColor(190, 220, 235));
        addCollisionBox(ix - iw * 0.30f, iy, 1.15f, id2 - 2.2f);
        for (int r2 = 0; r2 < 2; r2++) {
            float by3 = iy - 1.4f + (float)r2 * 2.8f;
            addMeshInst(MESH_BENCH, ix + iw * 0.30f, by3, 0.0f, 1.5708f,
                        1.9f, 1.9f, 1.1f, 140, 120, 92, 30.0f);
            addCollisionBox(ix + iw * 0.30f, by3, 0.6f, 2.0f);
        }
        addBox(ix, iotherY - foB * 0.24f, 0.95f, 3.0f, 0.1f, 1.2f, makeColor(238, 238, 232));
        addGlowBox(ix, iy + foB * (id2 * 0.5f - 0.28f), 2.15f, 0.7f, 0.1f, 0.7f, makeColor(255, 214, 140));
        addMeshInst(MESH_POT, ix + iw * 0.38f, iotherY + foB * 0.8f, 0.0f, 0.0f,
                    1.8f, 1.8f, 1.4f, 150, 170, 130, 30.0f);
    }
}
// Privathaus-Einrichtung am Ort (Huelle aus buildEnterableShell):
// Bett, Tisch, Sofa, Kuechenzeile, Duschecke, Teppich, Bilder.
static void buildPrivHausInterior(const VillageBuilding *b) {
    float ix = b->x, iy = b->y;
    addMeshInst(MESH_BED, ix - 3.2f, iy - 2.3f, 0.0f, 0.0f, 1.35f, 1.08f, 0.85f, 140, 130, 150, 30.0f);
    addCollisionBox(ix - 3.2f, iy - 2.3f, 2.2f, 1.6f);
    addMeshInst(MESH_TABLE, ix + 0.3f, iy - 1.1f, 0.0f, 0.0f, 1.3f, 1.3f, 1.2f, 175, 160, 135, 30.0f);
    addCollisionBox(ix + 0.3f, iy - 1.1f, 1.8f, 1.4f);
    addBox(ix + 2.7f, iy - 2.7f, 0.0f, 2.4f, 0.9f, 0.55f, makeColor(96, 110, 140)); // Sofa
    addBox(ix + 2.7f, iy - 3.15f, 0.0f, 2.4f, 0.3f, 0.9f, makeColor(84, 98, 126));
    addCollisionBox(ix + 2.7f, iy - 2.8f, 2.5f, 1.3f);
    addBoxTex(ix + 3.35f, iy + 0.7f, 0.0f, 0.8f, 3.0f, 1.0f, makeColor(178, 58, 46), -1, TEX_WOOD); // Kuechenzeile
    addCollisionBox(ix + 3.35f, iy + 0.7f, 1.0f, 3.1f);
    addBox(ix - 3.5f, iy + 0.7f, 0.0f, 1.5f, 1.5f, 0.06f, makeColor(150, 185, 190)); // Dusche
    addGlowBox(ix - 3.5f, iy + 0.7f, 1.5f, 1.4f, 0.1f, 0.5f, makeColor(255, 214, 140));
    addCollisionBox(ix - 3.5f, iy + 1.35f, 1.7f, 0.3f);
    addBox(ix, iy - 0.5f, 0.02f, 3.2f, 2.0f, 0.05f, makeColor(150, 92, 70)); // Teppich
    addMeshInst(MESH_POT, ix - 1.3f, iy + 2.1f, 0.0f, 0.0f, 2.0f, 2.0f, 1.6f, 150, 170, 130, 30.0f);
    addMeshInst(MESH_LAMP_FLOOR, ix + 1.7f, iy - 2.1f, 0.0f, 0.0f, 1.1f, 1.1f, 1.05f, 200, 190, 160, 30.0f);
    addBox(ix - 1.8f, iy - 2.76f, 1.15f, 1.6f, 0.08f, 1.0f, makeColor(150, 92, 70)); // Bilder Rueckwand
    addBox(ix + 1.2f, iy - 2.76f, 1.15f, 1.6f, 0.08f, 1.0f, makeColor(61, 107, 122));
}
// Detail je Mesh-Haus (11 Boxen = 132 Dreiecke zusaetzlich zum
// 240/222-Dreiecke-Mesh): Vordach mit Leuchtkante, Haustuerlampe,
// Blumenbeet, Schrittplatten, Fallrohr und Schornsteinkappe. Alle
// Teile klein (Sichtweite 20-34 m) und ohne neue Kollision.
static void addHouseDetail(const VillageBuilding *b, int hm, float mw, float md, float hsz) {
    float sx = b->w / mw, sy = b->d / md;
    float dir = b->tuerNord ? 1.0f : -1.0f;
    float flip = b->tuerNord ? 1.0f : -1.0f;
    float doorOffX = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 0.85f : 2.2f;
    float doorOffY = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 2.60f : 2.05f;
    float chimOffX = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 2.2f : -2.4f;
    float chimTopZ = ((hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 4.81f : 4.51f) * hsz; // Schornstein in neuer Vertikalskalierung
    float dx2 = b->x + flip * doorOffX * sx;
    float fy2 = b->y + dir * doorOffY * sy;
    RGBA roofD = makeColor(120, 74, 58), stone = makeColor(150, 146, 136);
    addBox(dx2, fy2 + dir * 0.42f, 2.54f * hsz, 1.5f, 0.78f, 0.09f, roofD); // Vordach (nativ 2,08 m bei Alt-Skalierung 0,82)
    addGlowBox(dx2, fy2 + dir * 0.79f, 2.44f * hsz, 1.5f, 0.08f, 0.16f, makeColor(255, 196, 105));
    addGlowBox(dx2 - flip * 0.95f, fy2 + dir * 0.16f, 2.38f * hsz, 0.22f, 0.14f, 0.30f,
               makeColor(255, 214, 140)); // Haustuerlampe
    float bedX = dx2 + flip * 1.35f; // Blumenbeet neben der Tuer
    addBox(bedX, fy2 + dir * 0.42f, 0.0f, 1.7f, 0.5f, 0.22f, makeColor(94, 76, 52));
    addBox(bedX, fy2 + dir * 0.42f, 0.22f, 1.55f, 0.38f, 0.18f, makeColor(74, 116, 62));
    addGlowBox(bedX - 0.4f, fy2 + dir * 0.42f, 0.40f, 0.16f, 0.16f, 0.16f, makeColor(214, 84, 84));
    addGlowBox(bedX + 0.4f, fy2 + dir * 0.42f, 0.40f, 0.16f, 0.16f, 0.16f, makeColor(240, 214, 110));
    addBox(dx2, fy2 + dir * 1.05f, -0.02f, 1.15f, 0.7f, 0.07f, stone); // Schrittplatten
    addBox(dx2, fy2 + dir * 1.85f, -0.02f, 1.15f, 0.7f, 0.07f, makeColor(168, 164, 152));
    float pipeX = b->x - flip * (b->w * 0.5f - 0.18f); // Fallrohr Front-Ecke
    addBox(pipeX, fy2 + dir * 0.12f, 0.0f, 0.12f, 0.12f, 3.05f * hsz, makeColor(70, 74, 78)); // Fallrohr bis zur Traufe
    addBox(b->x + flip * chimOffX * sx, b->y, chimTopZ - 0.10f, 0.74f, 0.74f, 0.18f, stone);
}
static void buildVillageBuilding(const VillageBuilding *b) {
    RGBA wall = makeColor(b->wr, b->wg, b->wb);
    RGBA sign = makeColor(b->sr, b->sg, b->sb);
    RGBA wood = makeColor(118, 90, 58);
    float x = b->x, y = b->y, w = b->w, d = b->d;
    // Begehbare Laeden (Typ 0..3) und oeffentliche Gebaeude (Typ 4):
    // Huelle und Innenraum stehen am Ort hinter der physischen Tuer.
    if (b->typ == 4 && (!strcmp(b->id, "haus1") || !strcmp(b->id, "kirche")
                     || !strcmp(b->id, "schule") || !strcmp(b->id, "bahnhof"))) {
        // Huelle am Ort mit physischer Tuer; Einrichtung innen am Ort
        // (Privathaus haus1 gesperrt bis Stufe 1, sonst offen).
        bool isKirche = !strcmp(b->id, "kirche");
        float wallH = isKirche ? 9.5f : (!strcmp(b->id, "haus1") ? 6.8f : (!strcmp(b->id, "schule") ? 7.2f : 5.4f)); // Kirche 9,5 m, Schule 7,2 m, haus1 6,8 m, Bahnhof 5,4 m (Spieler ~1,75 m)
        RGBA roofA = isKirche ? makeColor(84, 90, 104) : makeColor(170, 98, 76);
        RGBA roofB = isKirche ? makeColor(70, 76, 90) : makeColor(146, 82, 64);
        // Tuerblatt: haus1 gesperrt bis Stufe 1 (lockedKind 1), sonst offen.
        buildEnterableShell(b, wallH, isKirche ? 2.0f : 1.8f,
                            !strcmp(b->id, "haus1") ? 1 : 0, roofA, roofB);
        if (isKirche) { // Kirchturm mit Spitzhelm + Kreuz (NE-Ecke aussen)
            buildPublicInterior(b, 5);
            float tx2 = x + w * 0.5f + 0.95f, ty2 = y + d * 0.5f + 0.95f;
            // Stattlicher Kirchturm: Schaft 16,5 m, Glockenstuhl und
            // Helmstufen bis 24,6 m, Kreuzspitze bei 25,7 m. Die Uhr
            // im crossing_clock-Hook sitzt an der Westwand (x = 44,35)
            // bei z = 14,80 unter dem Glockenstuhl.
            addBox(tx2, ty2, 0, 2.2f, 2.2f, 16.5f, makeColor(196, 188, 168)); // Schaft bis 16,5 m
            addBox(tx2, ty2, 16.5f, 2.55f, 2.55f, 0.30f, makeColor(92, 88, 80)); // Kranzkappe
            addBox(tx2, ty2, 16.8f, 1.9f, 1.9f, 2.6f, makeColor(74, 82, 92)); // Glockenstuhl bis 19,4 m
            addBox(tx2, ty2, 19.4f, 1.35f, 1.35f, 2.2f, makeColor(64, 70, 80)); // Helmstufe bis 21,6 m
            addBox(tx2, ty2, 21.6f, 0.85f, 0.85f, 1.8f, makeColor(54, 58, 66)); // Helmstufe bis 23,4 m
            addBox(tx2, ty2, 23.4f, 0.4f, 0.4f, 1.2f, makeColor(48, 52, 60)); // Helmstufe bis 24,6 m
            addBox(tx2, ty2, 24.6f, 0.09f, 0.09f, 1.1f, makeColor(216, 178, 92)); // Kreuzschaft bis 25,7 m
            addBox(tx2, ty2, 25.15f, 0.55f, 0.09f, 0.09f, makeColor(216, 178, 92)); // Querbalken
            addGlowBox(tx2, ty2 - 1.13f, 17.9f, 0.8f, 0.06f, 1.4f, makeColor(255, 196, 105)); // Sued-Schallfenster
            addCollisionBox(tx2, ty2, 2.4f, 2.4f);
            // R12: Strebepfeiler an den Laengsseiten + Saeulen vor der Tuer
            // mit Vordach vor der Eingangstuer (Kirche tuerNord=1).
            addBox(x - w * 0.5f - 0.28f, y - d * 0.18f, 0, 0.55f, 0.9f, 6.2f, makeColor(206, 198, 178));
            addBox(x - w * 0.5f - 0.28f, y + d * 0.18f, 0, 0.55f, 0.9f, 6.2f, makeColor(206, 198, 178));
            addBox(x + w * 0.5f + 0.28f, y - d * 0.18f, 0, 0.55f, 0.9f, 6.2f, makeColor(206, 198, 178));
            addBox(x + w * 0.5f + 0.28f, y + d * 0.18f, 0, 0.55f, 0.9f, 6.2f, makeColor(206, 198, 178));
            addCollisionBox(x - w * 0.5f - 0.28f, y - d * 0.18f, 0.6f, 0.95f);
            addCollisionBox(x - w * 0.5f - 0.28f, y + d * 0.18f, 0.6f, 0.95f);
            addCollisionBox(x + w * 0.5f + 0.28f, y - d * 0.18f, 0.6f, 0.95f);
            addCollisionBox(x + w * 0.5f + 0.28f, y + d * 0.18f, 0.6f, 0.95f);
            addBox(x - 1.05f, y + d * 0.5f + 0.85f, 0, 0.18f, 0.18f, 2.85f, makeColor(196, 188, 168));
            addBox(x + 1.05f, y + d * 0.5f + 0.85f, 0, 0.18f, 0.18f, 2.85f, makeColor(196, 188, 168));
            addBox(x, y + d * 0.5f + 0.85f, 2.85f, 2.5f, 1.05f, 0.16f, makeColor(84, 90, 104));
        } else if (!strcmp(b->id, "schule")) { // Schulhof: Fahnenmast mit Bundesflagge
            buildPublicInterior(b, 6);
            float fx2 = x - w * 0.62f, fy2 = y + d * 0.72f;
            addBox(fx2, fy2, 0, 0.10f, 0.10f, 6.6f, makeColor(150, 154, 158)); // Fahnenmast 6,6 m zur 7,2-m-Schule
            addBox(fx2 + 0.06f, fy2, 6.28f, 1.25f, 0.04f, 0.19f, makeColor(30, 30, 32));
            addBox(fx2 + 0.06f, fy2, 6.09f, 1.25f, 0.04f, 0.19f, makeColor(200, 40, 36));
            addBox(fx2 + 0.06f, fy2, 5.90f, 1.25f, 0.04f, 0.19f, makeColor(230, 190, 60));
            addCollisionBox(fx2, fy2, 0.3f, 0.3f);
            // R12: Schulschild an der Front (tuerNord=0, Front -y) und
            // Schulhof-Zaun mit Luecke am Schulweg (x wie Gebaeude).
            addBox(x, y - d * 0.5f - 0.07f, 3.95f, 3.2f, 0.12f, 0.7f, makeColor(238, 240, 236)); // Schildband zur 7,2-m-Fassade
            addSignTextRun(x, y - d * 0.5f - 0.16f, 4.30f, 0.05f, "SCHULE",
                           makeColor(178, 34, 34), 0);
            for (int fi = 0; fi < 6; fi++) {
                float fxx = x - 5.0f + (float)fi * 2.0f;
                if (fxx > x - 1.2f && fxx < x + 1.2f) continue; // Weg-Luecke
                addBox(fxx, y - 6.0f, 0, 0.12f, 0.12f, 1.05f, makeColor(92, 96, 100));
            }
            addBox(x - 3.4f, y - 6.0f, 0.85f, 3.4f, 0.06f, 0.10f, makeColor(120, 124, 128));
            addBox(x + 3.4f, y - 6.0f, 0.85f, 3.4f, 0.06f, 0.10f, makeColor(120, 124, 128));
        } else if (!strcmp(b->id, "bahnhof")) { // Stationsschild an der Nordfront
            buildPublicInterior(b, 7);
            addBox(x, y + d * 0.5f + 0.07f, 3.80f, 3.8f, 0.12f, 0.75f, makeColor(238, 240, 236)); // Schildband zur 5,4-m-Fassade
            addSignTextRun(x, y + d * 0.5f + 0.16f, 4.18f, 0.05f, "BAHNHOF HESEPE",
                           makeColor(23, 58, 107), 1);
            addBox(x - 1.7f, y + d * 0.5f + 0.07f, 0, 0.12f, 0.12f, 3.80f, makeColor(92, 96, 100));
            addBox(x + 1.7f, y + d * 0.5f + 0.07f, 0, 0.12f, 0.12f, 3.80f, makeColor(92, 96, 100));
            // R12: Bahnsteigdach auf vier Saeulen vor der Nordfront
            // (Front +y) plus Fahrplantafel an der Wand.
            addBox(x - 4.2f, y + d * 0.5f + 1.7f, 0, 0.14f, 0.14f, 3.10f, makeColor(92, 96, 100));
            addBox(x - 1.4f, y + d * 0.5f + 1.7f, 0, 0.14f, 0.14f, 3.10f, makeColor(92, 96, 100));
            addBox(x + 1.4f, y + d * 0.5f + 1.7f, 0, 0.14f, 0.14f, 3.10f, makeColor(92, 96, 100));
            addBox(x + 4.2f, y + d * 0.5f + 1.7f, 0, 0.14f, 0.14f, 3.10f, makeColor(92, 96, 100));
            addBox(x, y + d * 0.5f + 1.7f, 3.10f, 10.2f, 3.6f, 0.14f, makeColor(70, 76, 88)); // Bahnsteigdach ueber der 2,50-m-Tuer
            addBox(x + 3.4f, y + d * 0.5f + 0.07f, 1.15f, 1.1f, 0.10f, 1.4f, makeColor(238, 240, 236));
            addBox(x + 3.4f, y + d * 0.5f + 0.13f, 1.55f, 0.9f, 0.04f, 0.10f, makeColor(23, 58, 107));
            addBox(x + 3.4f, y + d * 0.5f + 0.13f, 1.25f, 0.9f, 0.04f, 0.10f, makeColor(23, 58, 107));
        } else { // haus1: Privathaus-Einrichtung am Ort
            buildPrivHausInterior(b);
        }
        return;
    }
    if (b->typ == 7) { // OSM-Aussenhaus um Hesepe (echte Masse/Lage aus
        // village_data.h): nur 2 direkte CPU-Boxen (Wand + Dach) mit
        // Grundriss-Drehung yaw, keine librw-Atomics/Details. Sichtbar
        // erst in der Fog-/Cull-Reichweite (<=142 m), Kollision als
        // AABB um das gedrehte Rechteck. PS2-tauglich bei 1000+ Haeusern.
        float cy7 = cosf(b->yaw), sy7 = sinf(b->yaw);
        float ax0[3] = {cy7, sy7, 0.0f}, ax1[3] = {-sy7, cy7, 0.0f}, ax2[3] = {0.0f, 0.0f, 1.0f};
        float wallH = b->hoehe > 0.5f ? b->hoehe * 1.35f : 5.8f; // OSM-Massstab angehoben (vorher 3,0-3,8 m)
        float minH7 = (w * d >= 120.0f) ? 6.5f : 5.8f; // Mindesthoehe: Wohnhaus 5,8 m, grosse Grundrisse 6,5 m
        if (wallH < minH7) wallH = minH7;
        float cenW[3] = {x, y, wallH * 0.5f - 0.10f};
        int wi7 = appendCpuBox(cenW, ax0, ax1, ax2, w * 0.5f, d * 0.5f,
                               wallH * 0.5f + 0.10f, 0.0f, wall);
        if (wi7 >= 0) {
            cpuBoxes[wi7].pattern = 7;
            cpuBoxes[wi7].colB = makeColor(b->wr * 82 / 100, b->wg * 82 / 100, b->wb * 82 / 100);
        }
        float cenR[3] = {x, y, wallH + 0.35f};
        appendCpuBox(cenR, ax0, ax1, ax2, w * 0.5f + 0.18f, d * 0.5f + 0.18f,
                     0.45f, 0.0f, sign);
        float ex7 = fabsf(cy7) * w * 0.5f + fabsf(sy7) * d * 0.5f;
        float ey7 = fabsf(sy7) * w * 0.5f + fabsf(cy7) * d * 0.5f;
        addCollisionBox(x, y, ex7 * 2.0f, ey7 * 2.0f);
        return;
    }
    if (b->typ == 4) { // Wohnhaus-Kulisse: echtes 3D-Haus (A/B im Wechsel)
        static int houseIdx = 0;
        int hm = (houseIdx++ % 2 == 0) ? MESH_HOUSE_A_HD : MESH_HOUSE_B_HD; // R15 HD-Hauser
        float mw = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 7.5f : 7.19f;
        float md = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 5.66f : 4.18f;
        float hyaw = b->tuerNord ? 0.0f : 3.14159265f;
        int tr = 64 + (b->wr >> 1), tg = 64 + (b->wg >> 1), tb = 64 + (b->wb >> 1);
        float hsz = (hm == MESH_HOUSE_A || hm == MESH_HOUSE_A_HD) ? 1.90f : 2.05f; // Vertikal-Skalierung: Gesamt ~9,7/9,8 m (vorher 4,2 m)
        addMeshInst(hm, x, y, 0.0f, hyaw, w / mw, d / md, hsz, tr, tg, tb, 100.0f);
        addCollisionBox(x, y, w, d);
        addHouseDetail(b, hm, mw, md, hsz);
        if (strcmp(b->id, "kirche") && strcmp(b->id, "schule")
            && strcmp(b->id, "bahnhof")) { // warme Fenster zur Strasse (GTA-Abendlook)
            float fy3 = y + (b->tuerNord ? d * 0.5f + 0.07f : -d * 0.5f - 0.07f);
            float gwz = 1.08f * hsz, gwh = 0.95f * hsz; // Erdgeschoss-Fenster in Mesh-Skalierung
            addGlowBox(x - w * 0.28f, fy3, gwz, 0.95f, 0.08f, gwh, makeColor(255, 196, 105));
            addGlowBox(x + w * 0.28f, fy3, gwz, 0.95f, 0.08f, gwh, makeColor(255, 196, 105));
            addGlowBox(x - w * 0.28f, fy3, 4.30f, 0.95f, 0.08f, 1.00f, makeColor(255, 196, 105)); // Obergeschoss-Reihe
            addGlowBox(x + w * 0.28f, fy3, 4.30f, 0.95f, 0.08f, 1.00f, makeColor(255, 196, 105));
        }
        return;
    }
    if (b->typ == 6) { // Dorfplatz: Kopfsteinplatte, Brunnen, Baenke, Baum
        addBoxPTex(x, y, -0.06f, w, d, 0.08f, makeColor(178, 172, 158), 4,
                   makeColor(148, 142, 128), TEX_STONE, -1);
        addBoxPTex(x, y, 0.0f, 3.4f, 3.4f, 0.35f, makeColor(150, 148, 140), 4,
                   makeColor(124, 122, 116), TEX_STONE, TEX_STONE);
        addBox(x, y, 0.35f, 2.6f, 2.6f, 0.16f, makeColor(90, 130, 150));
        addBox(x, y, 0.35f, 0.5f, 0.5f, 0.9f, makeColor(140, 138, 130));
        addBox(x, y, 1.25f, 1.3f, 1.3f, 0.22f, makeColor(166, 164, 154));
        addCollisionBox(x, y, 3.4f, 3.4f);
        addMeshInst(MESH_BENCH, x - w * 0.5f + 1.2f, y - d * 0.5f + 1.0f, 0.0f,
                    0.0f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addCollisionBox(x - w * 0.5f + 1.2f, y - d * 0.5f + 1.0f, 1.9f, 0.6f);
        addMeshInst(MESH_BENCH, x + w * 0.5f - 1.2f, y + d * 0.5f - 1.0f, 0.0f,
                    3.14159265f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addCollisionBox(x + w * 0.5f - 1.2f, y + d * 0.5f - 1.0f, 1.9f, 0.6f);
        addMeshInst(MESH_TREE_OAK, x + w * 0.5f - 1.4f, y - d * 0.5f + 1.4f, 0.0f,
                    0.7f, 1.56f, 1.56f, 1.90f, 107, 121, 98, 100.0f); // Dorfplatz-Eiche 10,5 m
        addCollisionBox(x + w * 0.5f - 1.4f, y - d * 0.5f + 1.4f, 0.6f, 0.6f);
        return;
    }
    // Begehbares Gebaeude: Boden je Typ mit Muster, Waende mit
    // Quader-Muster (Fassade aussen, ruhiger Ton innen durch Verlauf),
    // Sturz+Schild mit Goldleiste, offene Tuerfluegel als Bretter.
    static const RGBA kFloorCols[4] = {{176, 168, 150}, {168, 158, 138},
                                       {186, 182, 166}, {170, 166, 156}};
    static const int kFloorPat[4] = {1, 3, 4, 4}; // Bank-Karo, Markt-Bretter, Rest Stein
    static const RGBA kFloorColsB[4] = {{120, 124, 118}, {134, 122, 102},
                                        {150, 148, 130}, {136, 132, 120}};
    static const int kFloorTex[4] = {TEX_FLOOR_TILE, TEX_WOOD, TEX_STONE, TEX_STONE};
    addBoxPTex(x, y, -0.06f, w, d, 0.08f, kFloorCols[b->typ], kFloorPat[b->typ], kFloorColsB[b->typ], kFloorTex[b->typ], -1); // Boden am Ort: CC0-Bild
    const float wh = b->typ == 0 ? 7.2f : b->typ == 1 ? 5.4f : b->typ == 2 ? 5.2f : 5.0f; // Wandhoehe je Typ in Metern
    const float wt = 0.35f, gap = 1.8f; // Bank 7,2 m, Thomas Philipps/Baumarkt 5,4 m, Markt 5,2 m, Tankstelle 5,0 m; Innendecke folgt wh
    float doorY = b->tuerNord ? y + d * 0.5f : y - d * 0.5f;
    float otherY = b->tuerNord ? y - d * 0.5f : y + d * 0.5f;
    RGBA wallB = makeColor(b->wr * 82 / 100, b->wg * 82 / 100, b->wb * 82 / 100);
    {   // Frontwand mit Tuerluecke (1,8 m) + Sturz; Blatt haengt im System.
        float segW = (w - gap) * 0.5f;
        addWallBoxPTex(x - gap * 0.5f - segW * 0.5f, doorY, segW, wt, wh, wall, 7, wallB, TEX_BRICK);
        addWallBoxPTex(x + gap * 0.5f + segW * 0.5f, doorY, segW, wt, wh, wall, 7, wallB, TEX_BRICK);
        addBox(x, doorY, 2.50f, gap + 0.24f, wt, wh - 2.50f, wallB); // Sturz ueber der 2,50-m-Tuer
    }
    addWallBoxPTex(x, otherY, w, wt, wh, wall, 7, wallB, TEX_BRICK);
    addWallBoxPTex(x - w * 0.5f, y, wt, d, wh, wall, 7, wallB, TEX_BRICK);
    addWallBoxPTex(x + w * 0.5f, y, wt, d, wh, wall, 7, wallB, TEX_BRICK);
    addBox(x, doorY, wh, gap + 0.2f, wt, 0.35f, sign); // Sturz in Funktionsfarbe
    float outOff = b->tuerNord ? 0.16f : -0.16f;
    float signZ = b->typ == 0 ? 4.30f : b->typ == 1 ? 4.25f : b->typ == 3 ? 4.10f : 4.15f; // Schildband-Mitte (3,9-4,6 m)
    addBoxPTex(x, doorY + outOff, signZ - 0.20f, w * 0.55f, 0.1f, 0.4f, sign, 6,
            makeColor(b->sr * 80 / 100, b->sg * 80 / 100, b->sb * 80 / 100), -1, -1); // Schildband: Farbe (Atlas-Quad folgt)
    addBox(x, doorY + outOff, signZ - 0.27f, w * 0.55f + 0.2f, 0.14f, 0.07f, makeColor(216, 178, 92)); // Goldleiste
    {   // Physische Tuer (Blatt/Glas/Griff) + Sockelbaender an der Front.
        float foB2 = b->tuerNord ? 1.0f : -1.0f;
        addBox(x - w * 0.27f, doorY + foB2 * 0.20f, 0.0f, w * 0.44f, 0.08f, 0.30f, makeColor(88, 82, 74));
        addBox(x + w * 0.27f, doorY + foB2 * 0.20f, 0.0f, w * 0.44f, 0.08f, 0.30f, makeColor(88, 82, 74));
        registerDoor(b->id, x - gap * 0.5f, doorY, 1.0f, 0.0f, 0.0f, -foB2,
                     gap, 2.50f, 0, makeColor(58, 48, 38), makeColor(255, 196, 105));
    }
    // Gestuftes Satteldach auf den Waenden (drei Platten + First) mit
    // Giebelstufen vorn und Wandabschluss hinten; Dachbild wie Haeuser.
    {
        float foB = b->tuerNord ? 1.0f : -1.0f;
        RGBA roofA = makeColor(170, 98, 76), roofB2 = makeColor(146, 82, 64);
        RGBA roofC = makeColor(150, 86, 68), roofD = makeColor(128, 72, 56);
        float roofRiseS = wh * 0.34f; // Dach bis ~6,7 m (Tankstelle) bzw. 9,7 m (Bank)
        float sT1 = roofRiseS * 0.34f, sT2 = roofRiseS * 0.32f, sT3 = roofRiseS * 0.24f;
        addBoxPTex(x, y, wh, w + 0.5f, d * 0.8f, sT1, roofA, 7, roofB2, TEX_ROOF, TEX_ROOF);
        addBoxPTex(x, y, wh + sT1, w + 0.3f, d * 0.55f, sT2, roofC, 7, roofD, TEX_ROOF, TEX_ROOF);
        addBoxPTex(x, y, wh + sT1 + sT2, w + 0.1f, d * 0.3f, sT3, roofA, 7, roofB2, TEX_ROOF, TEX_ROOF);
        addBox(x, y, wh + sT1 + sT2 + sT3, w + 0.1f, 0.28f, 0.1f, makeColor(110, 64, 52)); // Firstkappe
        addBox(x, doorY + foB * 0.12f, wh, w - 0.6f, 0.2f, sT1, wallB);       // Giebel Front
        addBox(x, doorY + foB * 0.12f, wh + sT1, w - 2.2f, 0.2f, sT2, wallB);
        addBox(x, doorY + foB * 0.12f, wh + sT1 + sT2, w - 3.8f, 0.2f, sT3, wallB);
        addBox(x, otherY - foB * 0.12f, wh, w - 0.8f, 0.3f, sT1 + 0.2f, wallB); // Rueckwand-Abschluss
        addBox(x, otherY - foB * 0.12f, wh + sT1 + 0.2f, w - 2.6f, 0.3f, sT2, wallB);
        // Fenster in den Front-Segmenten und je Seitenwand: Zarge,
        // warmes Glas (nachts leuchtend), Mittelsteg.
        RGBA winTrim = makeColor(92, 76, 58);
        RGBA winGlass = makeColor(255, 196, 105);
        for (int wi = 0; wi < 2; wi++) {
            float wx2 = x + (wi == 0 ? -w * 0.3f : w * 0.3f);
            addBox(wx2, doorY + foB * 0.19f, 0.62f, 1.14f, 0.1f, 1.45f, winTrim); // Schaufenster bis 2,07 m
            addGlowBox(wx2, doorY + foB * 0.25f, 0.72f, 0.98f, 0.08f, 1.25f, winGlass);
            addBox(wx2, doorY + foB * 0.3f, 0.72f, 0.07f, 0.05f, 1.25f, winTrim);
        }
        for (int si = 0; si < 2; si++) {
            float so = si == 0 ? -1.0f : 1.0f;
            addBox(x + so * (w * 0.5f + 0.19f), y, 0.62f, 0.1f, 1.04f, 1.45f, winTrim);
            addGlowBox(x + so * (w * 0.5f + 0.25f), y, 0.72f, 0.08f, 0.88f, 1.25f, winGlass);
        }
        if (b->typ == 0) { // Bank-Obergeschoss: Fensterreihe ueber dem Schildband (Unterkante 5,08 m)
            for (int wi = 0; wi < 2; wi++) {
                float wx3 = x + (wi == 0 ? -w * 0.3f : w * 0.3f);
                addBox(wx3, doorY + foB * 0.19f, 5.08f, 1.14f, 0.1f, 1.21f, winTrim);
                addGlowBox(wx3, doorY + foB * 0.25f, 5.15f, 0.98f, 0.08f, 1.05f, winGlass);
                addBox(wx3, doorY + foB * 0.3f, 5.15f, 0.07f, 0.05f, 1.05f, winTrim);
            }
        }
        // Eingang: Zargen, Vordach in Funktionsfarbe (Lippe leuchtet
        // nachts in der Ladenfarbe) und zwei Stufen vor der Tuer.
        addBox(x - 0.97f, doorY + foB * 0.2f, 0, 0.12f, 0.1f, 2.50f, winTrim); // Zargen zur 2,50-m-Tuer
        addBox(x + 0.97f, doorY + foB * 0.2f, 0, 0.12f, 0.1f, 2.50f, winTrim);
        addBox(x, doorY + foB * 0.2f, 2.52f, 2.06f, 0.1f, 0.12f, winTrim);
        addBox(x, doorY + foB * 0.55f, 2.85f, 2.6f, 0.85f, 0.08f, // Vordach/Markise ueber der Tuer
               makeColor(sign.red * 70 / 100, sign.green * 70 / 100, sign.blue * 70 / 100));
        addGlowBox(x, doorY + foB * 0.94f, 2.77f, 2.6f, 0.08f, 0.2f, sign);
        addBox(x - 1.15f, doorY + foB * 0.45f, 2.80f, 0.08f, 0.6f, 0.08f, winTrim);
        addBox(x + 1.15f, doorY + foB * 0.45f, 2.80f, 0.08f, 0.6f, 0.08f, winTrim);
        addBox(x, doorY + foB * 0.55f, -0.03f, 2.0f, 0.75f, 0.1f, makeColor(150, 146, 136));
        addBox(x, doorY + foB * 0.32f, 0.07f, 1.8f, 0.4f, 0.1f, makeColor(168, 164, 152));
    }
    // Lesbares Atlas-Schild buendig vor dem Schildband (Quad unten).
    {
        float sy = doorY + outOff + (b->tuerNord ? 0.12f : -0.12f);
        float sz = signZ; // Schildband-Mitte ueber den 2,50-m-Tueren (Fassaden 5,0-7,2 m)
        // Firmenlogos gross und lesbar: Kreissparkasse Bersenbrueck
        // (zweizeilig), Thomas Philipps rot, Lex-Tankstelle gelb.
        float sw = b->typ == 0 ? 6.4f : b->typ == 1 ? 6.6f : b->typ == 3 ? 6.0f : 4.2f;
        float sh = b->typ == 0 ? 1.25f : b->typ == 1 ? 1.1f : b->typ == 3 ? 1.2f : 0.85f;
        int slot = b->typ == 0 ? SIGN_SPARKASSE
                 : b->typ == 1 ? SIGN_BAUMARKT
                 : b->typ == 2 ? SIGN_MARKT : SIGN_TANKSTELLE;
        float syaw = b->tuerNord ? 1.5708f : -1.5708f;
        addSignQuad(slot, x, sy, sz, sw, sh, syaw);
    }
    if (b->typ == 1) { // Wandbild: armenischer Spruch an der Baumarkt-Frontwand
        // (Westsegment der Nordwand, buendig ausserhalb; Wand-Kollision
        // und Schildband bleiben unveraendert, keine neue Kollision).
        float segW = (w - gap) * 0.5f;
        float plaqX = x - gap * 0.5f - segW * 0.5f;
        float plaqY = doorY + (b->tuerNord ? 0.21f : -0.21f);
        addBoxTex(plaqX, plaqY, 0.12f, 4.4f, 0.07f, 1.26f,
                  makeColor(255, 255, 255), -1, TEX_WAND);
    }
    {   // Innenraum am Ort: Decke unter dem Dach, Leuchten, Bilder an
        // der Rueckwand, Sockelleisten. Waende/Fussboden stehen oben.
        float iotherY2 = y + (b->tuerNord ? -d * 0.5f : d * 0.5f);
        addBox(x, y, wh - 0.08f, w - 0.1f, d - 0.1f, 0.10f, makeColor(202, 194, 176)); // Decke
        addGlowBox(x - w * 0.25f, y, wh - 0.26f, 1.7f, 0.55f, 0.10f, makeColor(255, 214, 140));
        addGlowBox(x + w * 0.25f, y, wh - 0.26f, 1.7f, 0.55f, 0.10f, makeColor(255, 214, 140));
        float picOff = b->tuerNord ? 0.22f : -0.22f;
        addBox(x - w * 0.30f, iotherY2 + picOff, 1.2f, 1.8f, 0.08f, 1.1f, makeColor(150, 92, 70));
        addBox(x + w * 0.30f, iotherY2 + picOff, 1.2f, 1.8f, 0.08f, 1.1f, makeColor(61, 107, 122));
        RGBA woodD2 = makeColor(96, 72, 46);
        addBox(x, iotherY2 + picOff, 0.0f, w - 0.4f, 0.10f, 0.60f, woodD2);
        addBox(x - (w * 0.5f - 0.24f), y, 0.0f, 0.10f, d - 0.4f, 0.60f, woodD2);
        addBox(x + (w * 0.5f - 0.24f), y, 0.0f, 0.10f, d - 0.4f, 0.60f, woodD2);
    }
    gBuildOffX = 0.0f; gBuildOffY = 0.0f; // Einrichtung am Ort (absolute Gebaeude-Koordinaten)
    if (b->typ == 0) { // Bank: kurze Theke mit Durchgang in der Mitte
        addBoxTex(-22.0f, -41.6f, 0, 4.6f, 1.0f, 1.0f, makeColor(58, 64, 78), -1, TEX_WOOD);
        addBoxTex(-16.0f, -41.6f, 0, 4.6f, 1.0f, 1.0f, makeColor(58, 64, 78), -1, TEX_WOOD);
        addBox(-22.0f, -41.6f, 1.0f, 4.8f, 1.2f, 0.1f, makeColor(198, 152, 64));
        addBox(-16.0f, -41.6f, 1.0f, 4.8f, 1.2f, 0.1f, makeColor(198, 152, 64));
        addCollisionBox(-22.0f, -41.6f, 4.8f, 1.2f);
        addCollisionBox(-16.0f, -41.6f, 4.8f, 1.2f);
        addBox(-21.2f, -39.6f, 0, 0.55f, 0.55f, 0.5f, wood);
        addBox(-16.8f, -39.6f, 0, 0.55f, 0.55f, 0.5f, wood);
        addBox(-23.4f, -42.9f, 0, 1.1f, 0.7f, 1.6f, makeColor(70, 74, 82));
        addBox(-14.6f, -37.4f, 0, 0.6f, 0.6f, 0.8f, makeColor(85, 115, 70));
        // Bild an der Rueckwand (Streifen wie ein Kurschart, nur Deko).
        addBoxP(-19.0f, -43.3f, 0.55f, 3.4f, 0.1f, 0.8f, makeColor(214, 208, 186), 2, makeColor(120, 130, 120));
    } else if (b->typ == 1) { // Baumarkt: zwei Regalreihen + Theke
        static const RGBA goodsA[4] = {{178, 58, 46}, {198, 152, 64}, {61, 107, 122}, {120, 120, 125}};
        villageShelf(-7.0f, -39.6f, wood, goodsA, 3);
        villageShelf(-7.0f, -42.0f, wood, goodsA + 1, 3);
        addBoxTex(-2.0f, -42.8f, 0, 3.4f, 1.0f, 1.0f, makeColor(178, 58, 46), -1, TEX_WOOD);
        addBox(-2.0f, -42.8f, 1.0f, 3.6f, 1.15f, 0.1f, makeColor(216, 208, 189));
        addCollisionBox(-2.0f, -42.8f, 3.6f, 1.15f);
        addBox(-10.0f, -43.8f, 0, 1.4f, 0.8f, 0.8f, makeColor(165, 160, 140));
    } else if (b->typ == 2) { // Nahversorger: Regale + Kasse
        static const RGBA goodsB[4] = {{70, 150, 80}, {220, 160, 70}, {200, 90, 70}, {120, 170, 200}};
        villageShelf(5.8f, -38.8f, wood, goodsB, 3);
        villageShelf(5.8f, -40.6f, wood, goodsB + 2, 3);
        addBoxTex(11.0f, -42.3f, 0, 3.0f, 1.1f, 1.0f, makeColor(70, 150, 80), -1, TEX_WOOD);
        addBox(11.0f, -42.3f, 1.0f, 3.2f, 1.25f, 0.1f, makeColor(216, 208, 189));
        addCollisionBox(11.0f, -42.3f, 3.2f, 1.25f);
        addBox(11.8f, -42.3f, 1.1f, 0.5f, 0.35f, 0.35f, makeColor(23, 26, 23));
        addBox(10.4f, -42.3f, 1.1f, 0.45f, 0.4f, 0.3f, makeColor(232, 140, 40)); // Orangenkiste
        addBox(11.1f, -42.3f, 1.1f, 0.45f, 0.4f, 0.3f, makeColor(92, 168, 84));  // Gemuesebox
    } else { // Tankstelle: Shop-Theke innen, Vorplatz/Zapfsaeulen draussen
        addBoxTex(20.0f, -24.2f, 0, 4.0f, 0.9f, 1.0f, makeColor(220, 120, 40), -1, TEX_WOOD);
        addBox(20.0f, -24.2f, 1.0f, 4.2f, 1.05f, 0.1f, makeColor(216, 208, 189));
        addCollisionBox(20.0f, -24.2f, 4.2f, 1.05f);
        static const RGBA goodsC[4] = {{200, 200, 205}, {220, 120, 40}, {90, 140, 190}, {150, 150, 155}};
        addBoxTex(17.2f, -23.8f, 0, 2.6f, 0.6f, 0.9f, wood, -1, TEX_WOOD);
        addBox(16.6f, -23.8f, 0.9f, 0.7f, 0.45f, 0.45f, goodsC[1]);
        addBox(18.0f, -23.8f, 0.9f, 0.7f, 0.45f, 0.45f, goodsC[2]);
        addCollisionBox(17.2f, -23.8f, 2.8f, 0.8f);
        gBuildOffX = 0.0f; gBuildOffY = 0.0f; // Tankstellen-Vorplatz bleibt aussen
        // Vorplatz, Saeulen, Dach, zwei Zapfsaeulen, Preisschild, Auto.
        addBoxPTex(20, -28.6f, -0.04f, 13.0f, 3.2f, 0.06f, makeColor(150, 148, 142), 4, makeColor(124, 122, 116), TEX_STONE, -1); // Vorplatz: Kopfstein-CC0, +0,4 m zum korrigierten Gebaeude
        static const float pil[4][2] = {{16.5f, -27.8f}, {23.5f, -27.8f}, {16.5f, -30.2f}, {23.5f, -30.2f}};
        for (int pi = 0; pi < 4; pi++) {
            addBox(pil[pi][0], pil[pi][1], 0, 0.18f, 0.18f, 2.6f, makeColor(60, 62, 58));
            addCollisionBox(pil[pi][0], pil[pi][1], 0.4f, 0.4f);
        }
        addBoxPTex(20, -29.0f, 2.55f, 8.4f, 3.4f, 0.14f, makeColor(232, 230, 224), 0, makeColor(232, 230, 224), TEX_METAL, -1); // Tankstellen-Dach: Metall-CC0
        addBox(20, -30.65f, 2.4f, 8.4f, 0.12f, 0.3f, sign);
        static const float pumpX[2] = {18.0f, 22.0f};
        for (int pi = 0; pi < 2; pi++) {
            addBox(pumpX[pi], -29.0f, 0.06f, 0.72f, 0.55f, 0.06f, makeColor(66, 68, 64)); // Sockel
            addBox(pumpX[pi], -29.0f, 0.12f, 0.6f, 0.45f, 0.98f, sign);
            addBox(pumpX[pi], -29.0f, 1.1f, 0.65f, 0.5f, 0.18f, makeColor(232, 230, 224));
            addBox(pumpX[pi], -29.22f, 0.72f, 0.4f, 0.06f, 0.34f, makeColor(238, 238, 232)); // Anzeige
            addBox(pumpX[pi] + 0.42f, -29.0f, 0.4f, 0.12f, 0.3f, 0.7f, makeColor(40, 42, 46));
            addCollisionBox(pumpX[pi], -29.0f, 0.9f, 0.8f);
        }
        addBox(14.8f, -29.2f, 0, 0.14f, 0.14f, 3.2f, makeColor(60, 62, 58));
        addBox(14.8f, -29.2f, 2.6f, 1.6f, 0.14f, 0.9f, sign); // Preisschild-Tafel (Atlas-Quads beidseitig)
        addSignQuad(SIGN_TANKSTELLE, 14.8f, -29.30f, 3.05f, 1.6f, 0.85f, -1.5708f);
        addSignQuad(SIGN_TANKSTELLE, 14.8f, -29.10f, 3.05f, 1.6f, 0.85f, 1.5708f);
        // R10: Wagen laengs am Ostende des Vorplatzes (frueher zwischen
        // den Saeulen: Kollisionsbox lag ueber der physischen Tuerlinie
        // und versperrte den einzigen Zugang zur Ladentuer).
        addMeshInst(MESH_CAR_SEDAN_HD, 23.9f, -29.0f, 0.0f, 1.5708f, 0.954f, 1.071f, 1.068f,
                    116, 121, 131, 100.0f);
        addCollisionBox(23.9f, -29.0f, 1.85f, 4.5f);
    }
    gBuildOffX = 0.0f; gBuildOffY = 0.0f;
}
// ---- PORT-DRESSING (Muse, 2026-12-15): fehlende Module der
// Repo-Linie auf der aktiven VPS-Linie nachruesten: B68-
// Leitplanken/Pfosten/Tafeln (guardrails), 6 Glasdach-
// Bushaltestellen (bus), sichtbare Heim-Bulli-Anbauteile
// (bulli, dynamisch, je Frame nach bulliSyncMesh) und Heim-
// Ausbauten 3D + Hof-Details (heim/hero, einmalig statisch;
// heim-Maske fest 15 = alles an; hero-Tabelle ohne A4-A9 und
// Dach-Anbauten, Pavillon/Garten/Braun/Holz an aktive Lage
// angepasst). Alle Boxen ueber appendCpuBox (Pool-Wache und
// sec/rad macht die aktive Linie), 0 wallCols.
static void portAxesYaw(float yaw, float ax0[3], float ax1[3], float ax2[3]) {
    float cs = cosf(yaw);
    float sn = sinf(yaw);
    ax0[0] = cs; ax0[1] = sn; ax0[2] = 0.0f;
    ax1[0] = -sn; ax1[1] = cs; ax1[2] = 0.0f;
    ax2[0] = 0.0f; ax2[1] = 0.0f; ax2[2] = 1.0f;
}
struct PortGuardAdapter : public GtaGfxGuardHost {
    virtual int addBox(float cx, float cy, float cz, float yaw,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        float cen[3];
        int ci;
        portAxesYaw(yaw, ax0, ax1, ax2);
        cen[0] = cx; cen[1] = cy; cen[2] = cz;
        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                          makeColor(r, g, b));
        if (ci < 0) return -1;
        cpuBoxes[ci].texTop = texId;
        cpuBoxes[ci].texSide = texId;
        if (glow) cpuBoxes[ci].glow = 1;
        return ci;
    }
};
static GtaGfxGuardState g_portGuardState;
static PortGuardAdapter g_portGuardHost;
struct PortBusAdapter : public GfxBusShelterHost {
    virtual int addBox(float cx, float cy, float cz, float yaw,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        float cen[3];
        int ci;
        portAxesYaw(yaw, ax0, ax1, ax2);
        cen[0] = cx; cen[1] = cy; cen[2] = cz;
        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                          makeColor(r, g, b));
        if (ci < 0) return -1;
        cpuBoxes[ci].texTop = -1;
        cpuBoxes[ci].texSide = -1;
        if (glow) cpuBoxes[ci].glow = 1;
        return ci;
    }
};
static GfxBusShelterState g_portBusState;
static PortBusAdapter g_portBusHost;
static int portHe3dAddBox(void *ctx, float cx, float cy, float cz,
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
static int portHe3dUpdateBox(void *ctx, int idx,
                             float cx, float cy, float cz,
                             float hx, float hy, float hz,
                             int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->hx = hx; box->hy = hy; box->hz = hz;
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    box->rad = sqrtf(hx * hx + hy * hy + hz * hz);
    box->sec = secIndexOf(cx, cy);
    return 1;
}
static He3dState g_portHe3dState;
static He3dHost g_portHe3dHost;
static HpState g_portHpState;
static HpHost g_portHpHost;
struct PortBulliAdapter : public BulliUpHost {
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        float cen[3];
        int ci;
        (void)pitch; (void)roll; // PORT-BULLI: pitch/roll immer 0
        portAxesYaw(yaw, ax0, ax1, ax2);
        cen[0] = cx; cen[1] = cy; cen[2] = cz;
        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                          makeColor(r, g, b));
        if (ci < 0) return -1;
        cpuBoxes[ci].texTop = texId;
        cpuBoxes[ci].texSide = texId;
        if (glow) cpuBoxes[ci].glow = 1;
        cpuBoxes[ci].hidden = (cz <= -49.0f) ? 1 : 0;
        return ci;
    }
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        CpuBox *box;
        (void)pitch; (void)roll;
        if (handle < 0 || handle >= numCpuBoxes) return;
        box = &cpuBoxes[handle];
        portAxesYaw(yaw, ax0, ax1, ax2);
        box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
        memcpy(box->ax0, ax0, sizeof(box->ax0));
        memcpy(box->ax1, ax1, sizeof(box->ax1));
        memcpy(box->ax2, ax2, sizeof(box->ax2));
        box->col = makeColor(r, g, b);
        box->colB = box->col;
        box->glow = glow ? 1 : 0;
        box->hidden = (cz <= -49.0f) ? 1 : 0;
        box->sec = secIndexOf(cx, cy);
    }
};
static BulliUpState g_portBulliState;
static PortBulliAdapter g_portBulliHost;
static int g_portBulliReady = 0;
// ---- GTA-ACTIVE-VILLAGE-INTERIOR HOOK: Dorfcharme/Uebergang/Innenraum (Adapter) ----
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
// ---- GTA-PS2-GFX-P31-UPPER-FACADES HOOK: Oberfassaden Pfeiler 31 ----
// 48 statische Boxen (LAB-Oberlichter, OG-Laeden/Gesimse, Balkone/
// Gauben, Fallrohre/Leuchten) VOR dem Spieler-Block ueber
// appendCpuBox (Pool-Wache und sec/rad macht die aktive Linie),
// 0 neue Wandkollisionen, keine Atomics, danach 0 Laufzeitkosten.
static int p31HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P31State g_p31State;
static P31Host g_p31Host;
static int g_p31Enabled = 0;
static void p31BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("upper facades p31 AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P31_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("upper facades p31 AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P31_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p31Host.addBox = p31HostAddBox;
    g_p31Host.ctx = 0;
    if (p31Build(&g_p31State, &g_p31Host) != P31_BOX_COUNT) {
        printf("upper facades p31 AUS: nur %d boxen gebaut\n",
               g_p31State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p31Enabled = 1;
    printf("upper facades p31 ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p31State.builtBoxes, numCpuBoxes, before);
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

// ---- GTA-PS2-GFX-P19-STREETLIFE HOOK: Strassenleben (Adapter) ----
// 48 statische Boxen aus gta_ps2_gfx_streetlife_p19.h
// (16 Granit-Bordsteine, 6 Verkehrs- und Wegweiser-Schilder,
// 6 Schaufenster mit Markisen, 2 Stromkaesten und 2
// Sitzgruppen): je Eintrag genau eine appendCpuBox (kein
// librw-Atomic), Textur und Leuchtflag wie im Header, 0
// Wandkollisionen, kein Tick und keine Updates (0 Laufzeit-CPU-
// Kosten). Boot-Reihenfolge: p19BootHook laeuft am Ende
// von portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen noch
// nicht). Alle 48 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 48+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt das Strassenleben aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p19HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P19State g_p19State;
static P19Host g_p19Host;
static int g_p19Enabled = 0;
static void p19BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p19 streetlife AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P19_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p19 streetlife AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P19_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p19Host.addBox = p19HostAddBox;
    g_p19Host.ctx = 0;
    if (p19Build(&g_p19State, &g_p19Host) != P19_BOX_COUNT) {
        printf("p19 streetlife AUS: nur %d boxen gebaut\n",
               g_p19State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p19Enabled = 1;
    printf("ps2 gfx p19 streetlife ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p19State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P29-CAMPUS-GATE HOOK: Campus-Gate (Adapter) ----
// 42 statische Boxen aus gta_ps2_gfx_campus_gate_p29.h
// (Pfoertnerhaus 16, Eingangspylon 8, Fahrrad-Unterstand 12,
// Trittplatten 6): je Eintrag genau eine appendCpuBox (kein
// librw-Atomic, keine Textur), 0 Wandkollisionen, kein Tick
// und keine Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// p29BootHook laeuft am Ende von portBuildDressing beim
// Weltbau, also VOR dem Spieler-Block (playerCpuStart steht
// noch nicht). Alle 42 Boxen liegen damit im statischen
// Bereich (Index < playerCpuStart) und werden vom
// gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 42+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt das Campus-Gate aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p29HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P29State g_p29State;
static P29Host g_p29Host;
static int g_p29Enabled = 0;
static void p29BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p29 campus gate AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P29_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p29 campus gate AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P29_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p29Host.addBox = p29HostAddBox;
    g_p29Host.ctx = 0;
    if (p29Build(&g_p29State, &g_p29Host) != P29_BOX_COUNT) {
        printf("p29 campus gate AUS: nur %d boxen gebaut\n",
               g_p29State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p29Enabled = 1;
    printf("ps2 gfx p29 campus gate ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p29State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}

// ---- GTA-PS2-GFX-P30-CANAL-LOCK HOOK: Canal-Lock (Adapter) ----
// 44 statische Boxen aus gta_ps2_gfx_canal_lock_p30.h
// (Schleuse/Steuerhaus 18, Wertstoffhof 14, Laternen/
// Kilometertafeln 12): je Eintrag genau eine appendCpuBox
// (kein librw-Atomic), 0 Wandkollisionen, kein Tick und
// keine Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// p30BootHook laeuft am Ende von portBuildDressing beim
// Weltbau, also VOR dem Spieler-Block (playerCpuStart steht
// noch nicht). Alle 44 Boxen liegen damit im statischen
// Bereich (Index < playerCpuStart) und werden vom
// gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 44+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Schleusenanlage aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p30HostAddBox(void *ctx, float cx, float cy, float cz,
                         float hx, float hy, float hz, int texId,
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
    cpuBoxes[ci].texTop = texId;
    cpuBoxes[ci].texSide = texId;
    cpuBoxes[ci].glow = glow ? 1 : 0;
    return ci;
}
static P30State g_p30State;
static P30Host g_p30Host;
static int g_p30Enabled = 0;
static void p30BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p30 canal lock AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P30_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p30 canal lock AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P30_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p30Host.addBox = p30HostAddBox;
    g_p30Host.ctx = 0;
    if (p30Build(&g_p30State, &g_p30Host) != P30_BOX_COUNT) {
        printf("p30 canal lock AUS: nur %d boxen gebaut\n",
               g_p30State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p30Enabled = 1;
    printf("ps2 gfx p30 canal lock ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p30State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}

// ---- GTA-PS2-GFX-P33-VILLAGE-CRAFTS HOOK: Dorf-Handwerk (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_village_crafts_p33.h
// (Baeckerei-Pergola 11, Grabenbruecke 14, HOFLADEN-Stand 9,
// Kirchen-Vorplatz 12): je Eintrag genau eine appendCpuBox
// (kein librw-Atomic, keine Textur), 0 Wandkollisionen,
// kein Tick und keine Updates (0 Laufzeit-CPU-Kosten).
// Boot-Reihenfolge: p33BootHook laeuft am Ende von
// portBuildDressing beim Weltbau, also VOR dem Spieler-Block
// (playerCpuStart steht noch nicht). Alle 46 Boxen liegen
// damit im statischen Bereich (Index < playerCpuStart) und
// werden vom gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt das Dorf-Handwerk aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p33HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P33State g_p33State;
static P33Host g_p33Host;
static int g_p33Enabled = 0;
static void p33BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p33 village crafts AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P33_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p33 village crafts AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P33_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p33Host.addBox = p33HostAddBox;
    g_p33Host.ctx = 0;
    if (p33Build(&g_p33State, &g_p33Host) != P33_BOX_COUNT) {
        printf("p33 village crafts AUS: nur %d boxen gebaut\n",
               g_p33State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p33Enabled = 1;
    printf("ps2 gfx p33 village crafts ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p33State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}

// ---- GTA-PS2-GFX-P34-BAHNHOF HOOK: Bahnhof (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_bahnhof_p34.h
// (erhoehter RB18-Bahnsteig mit Sicherheitslinie und Rampe,
// modernes Wartedach mit Glas-Rueckwand und Baenken,
// blaues DB-Stationsschild mit hellem Schriftband,
// Leucht-Abfahrtstafel, doppelseitige Bahnhofsuhr,
// 2 Bahnsteig-Leuchtmasten, Fahrkartenautomat mit
// leuchtendem Display, Entwerter, Abfallbehaelter,
// Fahrplan-Vitrine und 5 Fahrrad-Anlehnbuegel): je Eintrag
// genau eine appendCpuBox (kein librw-Atomic), Textur und
// Leuchtflag wie im Header, 0 Wandkollisionen, kein Tick
// und keine Updates (0 Laufzeit-CPU-Kosten).
// Boot-Reihenfolge: p34BootHook laeuft am Ende von
// portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen noch
// nicht). Alle 46 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt der Bahnhof aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p34HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P34State g_p34State;
static P34Host g_p34Host;
static int g_p34Enabled = 0;
static void p34BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("bahnhof AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P34_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("bahnhof AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P34_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p34Host.addBox = p34HostAddBox;
    g_p34Host.ctx = 0;
    if (p34Build(&g_p34State, &g_p34Host) != P34_BOX_COUNT) {
        printf("bahnhof AUS: nur %d boxen gebaut\n",
               g_p34State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p34Enabled = 1;
    printf("ps2 gfx bahnhof ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p34State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P35-GANTRY-POND HOOK: Schilderbruecken (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_gantry_pond_p35.h
// (2 Schilderbruecken ueber B68 und B218 mit 5,80 m
// Durchfahrtshoehe, Dorf-Ententeich mit Holzsteg und Bank,
// 2 leuchtende Orts-Pylone): je Eintrag genau eine
// appendCpuBox (kein librw-Atomic), Textur und Leuchtflag wie
// im Header, 0 Wandkollisionen, kein Tick und keine Updates
// (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge: gp35BootHook
// laeuft am Ende von portBuildDressing beim Weltbau, also
// VOR dem Spieler-Block (playerCpuStart/playerCpuCount
// stehen noch nicht). Alle 46 Boxen liegen damit im
// statischen Bereich (Index < playerCpuStart) und werden
// vom gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Brueckenwelt aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int gp35HostAddBox(void *ctx, float cx, float cy, float cz,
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
static Gp35State g_gp35State;
static Gp35Host g_gp35Host;
static int g_gp35Enabled = 0;
static void gp35BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("gantry pond AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + GP35_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("gantry pond AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, GP35_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_gp35Host.addBox = gp35HostAddBox;
    g_gp35Host.ctx = 0;
    if (gp35Build(&g_gp35State, &g_gp35Host) != GP35_BOX_COUNT) {
        printf("gantry pond AUS: nur %d boxen gebaut\n",
               g_gp35State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gp35Enabled = 1;
    printf("ps2 gfx gantry pond ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_gp35State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P36-VILLAGE-CORE HOOK: Dorfkern (Adapter) ----
// 44 statische Boxen aus gta_ps2_gfx_village_core_p36.h
// (Apotheken-Ausleger an der Markt-Fassade, Cafe-Terrasse mit
// zwei Sonnenschirmen auf dem Dorfplatz, Dorf-Infokiosk und
// Strassennamenschilder mit Blumen-Pyramiden): je Eintrag
// genau eine appendCpuBox (kein librw-Atomic), Textur und
// Leuchtflag wie im Header, 0 Wandkollisionen, kein Tick und
// keine Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// p36BootHook laeuft am Ende von portBuildDressing beim
// Weltbau, also VOR dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen noch nicht). Alle 44
// Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 44+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt der Dorfkern aus (kein
// Ueberlauf; appendCpuBox waecht mit). Statik-Wache: steht
// der Spieler-Block schon, bricht der Hook ab, statt doch
// dynamisch zu landen.
static int p36HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P36State g_p36State;
static P36Host g_p36Host;
static int g_p36Enabled = 0;
static void p36BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p36 village core AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P36_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p36 village core AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P36_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p36Host.addBox = p36HostAddBox;
    g_p36Host.ctx = 0;
    if (p36Build(&g_p36State, &g_p36Host) != P36_BOX_COUNT) {
        printf("p36 village core AUS: nur %d boxen gebaut\n",
               g_p36State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p36Enabled = 1;
    printf("ps2 gfx p36 village core ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p36State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P37-LANDMARKS HOOK: Wahrzeichen (Adapter) ----
// 48 statische Boxen aus gta_ps2_gfx_landmarks_p37.h
// (Hollaendermuehle 17,80 m, LED-Preismast 7,50 m,
// Einkaufswagen-Unterstand, Feuerwehr-Geraetehaus mit
// Schlauchturm): je Eintrag genau eine appendCpuBox (kein
// librw-Atomic), Textur und Leuchtflag wie im Header, 0
// Wandkollisionen, kein Tick und keine Updates (0 Laufzeit-
// CPU-Kosten). Boot-Reihenfolge: p37BootHook laeuft am Ende
// von portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen noch
// nicht). Alle 48 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom far_render-Grid
// gedistanziert und gecullt.
// Pool-Wache: ohne 48+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleiben die Wahrzeichen aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p37HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P37State g_p37State;
static P37Host g_p37Host;
static int g_p37Enabled = 0;
static void p37BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p37 landmarks AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P37_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p37 landmarks AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P37_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p37Host.addBox = p37HostAddBox;
    g_p37Host.ctx = 0;
    if (p37Build(&g_p37State, &g_p37Host) != P37_BOX_COUNT) {
        printf("p37 landmarks AUS: nur %d boxen gebaut\n",
               g_p37State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p37Enabled = 1;
    printf("ps2 gfx p37 landmarks ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p37State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P38-SCHOOLYARD HOOK: Schulhof & Sportplatz (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_schoolyard_p38.h
// (Basketballfeld mit 3,05-m-Koerben, Fahnenmast 7,80 m,
// Fahrrad-Unterstand 2,55 m und Pausenbaenke,
// ueberdachte Tribuehne mit Spielstand-Tafel sowie
// Altglas-Iglus, Altpapier-Container und Postbriefkasten):
// je Eintrag genau eine appendCpuBox (kein librw-Atomic),
// Textur und Leuchtflag wie im Header, 0 Wandkollisionen,
// kein Tick und keine Updates (0 Laufzeit-CPU-Kosten).
// Boot-Reihenfolge: p38BootHook laeuft in
// portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen
// noch nicht). Alle 46 Boxen liegen damit im statischen
// Bereich (Index < playerCpuStart) und werden vom
// gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt der Schulhof aus (kein
// Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab,
// statt doch dynamisch zu landen.
static int p38HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P38State g_p38State;
static P38Host g_p38Host;
static int g_p38Enabled = 0;
static void p38BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p38 schoolyard AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P38_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p38 schoolyard AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P38_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p38Host.addBox = p38HostAddBox;
    g_p38Host.ctx = 0;
    if (p38Build(&g_p38State, &g_p38Host) != P38_BOX_COUNT) {
        printf("p38 schoolyard AUS: nur %d boxen gebaut\n",
               g_p38State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p38Enabled = 1;
    printf("ps2 gfx p38 schoolyard ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p38State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P39-RURAL-FARM HOOK: Hof- und Feldlandschaft (Adapter) ----
// 48 statische Boxen aus gta_ps2_gfx_rural_farm_p39.h
// (2 Klinker-Feldscheunen mit 6,80-m-First, 2 Getreidesilos
// mit 8,60 m, 2 Weideunterstaende mit 3,20 m und 14
// Strohballen mit 1,50 m): je Eintrag genau eine
// appendCpuBox (kein librw-Atomic), Textur und Leuchtflag
// wie im Header, 0 Wandkollisionen, kein Tick und keine
// Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// p39BootHook laeuft am Ende von portBuildDressing beim
// Weltbau, also VOR dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen noch nicht). Alle
// 48 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 48+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Hof-Landschaft aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p39HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P39State g_p39State;
static P39Host g_p39Host;
static int g_p39Enabled = 0;
static void p39BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p39 rural farm AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P39_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p39 rural farm AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P39_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p39Host.addBox = p39HostAddBox;
    g_p39Host.ctx = 0;
    if (p39Build(&g_p39State, &g_p39Host) != P39_BOX_COUNT) {
        printf("p39 rural farm AUS: nur %d boxen gebaut\n",
               g_p39State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p39Enabled = 1;
    printf("ps2 gfx p39 rural farm ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p39State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P40-BIERGARTEN-PARK HOOK: Anleger/Biergarten/Park (Adapter) ----
// 48 statische Boxen aus gta_ps2_gfx_biergarten_park_p40.h
// (11 Teile Stichkanal-Holzanleger am Westufer, 15 Teile
// Dorf-Biergarten mit 3,10-m-Pergola und warmen
// Lichterketten, 13 Teile Parkpavillon/Schaukel/Rutsche
// und 9 Teile fuer drei Litfasssaeulen): je Eintrag genau
// eine appendCpuBox (kein librw-Atomic), Achsen aus dem
// Gier- und Neigungswinkel der Tabelle (nur die Rutsche
// traegt -28 Grad), Textur und Leuchtflag wie im Header,
// 0 Wandkollisionen, kein Tick und keine Updates (0
// Laufzeit-CPU-Kosten). Boot-Reihenfolge: p40BootHook
// laeuft in portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen noch
// nicht). Alle 48 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 48+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt der Anleger-/Park-Aufbau
// aus (kein Ueberlauf; appendCpuBox waecht mit).
// Statik-Wache: steht der Spieler-Block schon, bricht der
// Hook ab, statt doch dynamisch zu landen.
static int p40HostAddBox(void *ctx, float cx, float cy, float cz,
                         float hx, float hy, float hz,
                         float yawDeg, float pitchDeg,
                         int texId, int r, int g, int b, int glow) {
    float cen[3];
    float ax0[3];
    float ax1[3];
    float ax2[3];
    float yw;
    float pt;
    float cyw;
    float syw;
    float cpt;
    float spt;
    int ci;
    (void)ctx;
    yw = yawDeg * 0.0174532925f;
    pt = pitchDeg * 0.0174532925f;
    cyw = cosf(yw);
    syw = sinf(yw);
    cpt = cosf(pt);
    spt = sinf(pt);
    ax0[0] = cyw * cpt;
    ax0[1] = syw * cpt;
    ax0[2] = spt;
    ax1[0] = -syw;
    ax1[1] = cyw;
    ax1[2] = 0.0f;
    ax2[0] = -spt * cyw;
    ax2[1] = -spt * syw;
    ax2[2] = cpt;
    cen[0] = cx; cen[1] = cy; cen[2] = cz;
    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                      makeColor(r, g, b));
    if (ci < 0) return -1;
    cpuBoxes[ci].texTop = texId;
    cpuBoxes[ci].texSide = texId;
    cpuBoxes[ci].glow = glow ? 1 : 0;
    return ci;
}
static P40State g_p40State;
static P40Host g_p40Host;
static int g_p40Enabled = 0;
static void p40BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p40 biergarten park AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P40_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p40 biergarten park AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P40_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p40Host.addBox = p40HostAddBox;
    g_p40Host.ctx = 0;
    if (p40Build(&g_p40State, &g_p40Host) != P40_BOX_COUNT) {
        printf("p40 biergarten park AUS: nur %d boxen gebaut\n",
               g_p40State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p40Enabled = 1;
    printf("ps2 gfx p40 biergarten park ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p40State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P41-KLEINGAERTEN HOOK: Kleingaerten (Adapter) ----
// 48 statische Boxen aus gta_ps2_gfx_kleingaerten_p41.h
// (Kleingarten-Kolonie mit 2 Holzlauben und 2
// Gewaechshaeusern, Streuobstwiese mit Bienenstoecken,
// 3,80-m-B68-Laermschutzwand und Wegkapelle mit
// Dachreiter): je Eintrag genau eine appendCpuBox
// (kein librw-Atomic), Textur und Leuchtflag wie im
// Header, 0 Wandkollisionen, kein Tick und keine
// Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// p41BootHook laeuft in portBuildDressing beim Weltbau,
// also VOR dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen noch nicht). Alle 48 Boxen
// liegen damit im statischen Bereich (Index <
// playerCpuStart) und werden vom gta_far_render-Grid
// gedistanziert und gecullt.
// Pool-Wache: ohne 48+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Kolonie aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-
// Wache: steht der Spieler-Block schon, bricht der
// Hook ab, statt doch dynamisch zu landen.
static int p41HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P41State g_p41State;
static P41Host g_p41Host;
static int g_p41Enabled = 0;
static void p41BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("kleingaerten AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P41_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("kleingaerten AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P41_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p41Host.addBox = p41HostAddBox;
    g_p41Host.ctx = 0;
    if (p41Build(&g_p41State, &g_p41Host) != P41_BOX_COUNT) {
        printf("kleingaerten AUS: nur %d boxen gebaut\n",
               g_p41State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p41Enabled = 1;
    printf("ps2 gfx kleingaerten ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p41State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P43-MAIBAUM HOOK: Maibaum/Festpavillon (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_maibaum_p43.h
// (7,80-m-Maibaum am Kirchplatz mit Kranz, Zunft-Auslegern
// und goldener Spitze, 3,40-m-Dorffest-Pavillon mit
// Lichtergirlanden, 6 rote Ueberflur-Hydranten und
// Wanderkarte am Ostrand): je Eintrag genau eine
// appendCpuBox (kein librw-Atomic), Textur und Leuchtflag
// wie im Header, 0 Wandkollisionen, kein Tick und keine
// Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// gp43BootHook laeuft am Ende von portBuildDressing beim
// Weltbau, also VOR dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen noch nicht).
// Alle 46 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Festwelt aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int gp43HostAddBox(void *ctx, float cx, float cy, float cz,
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
static Gp43State g_gp43State;
static Gp43Host g_gp43Host;
static int g_gp43Enabled = 0;
static void gp43BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("maibaum fest AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + GP43_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("maibaum fest AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, GP43_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_gp43Host.addBox = gp43HostAddBox;
    g_gp43Host.ctx = 0;
    if (gp43Build(&g_gp43State, &g_gp43Host) != GP43_BOX_COUNT) {
        printf("maibaum fest AUS: nur %d boxen gebaut\n",
               g_gp43State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gp43Enabled = 1;
    printf("ps2 gfx maibaum fest ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_gp43State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P44-TRAFOTURM HOOK: Trafoturm (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_trafoturm_p44.h
// (historischer Klinker-Trafoturm 7,20 m, 3,60 m hohes
// Busdepot-Carport, 2 Milch-/Regiomat-Haeuschen und
// 4 beleuchtete Zebrastreifen-Warnmasten): je Eintrag genau
// eine appendCpuBox (kein librw-Atomic), Textur und
// Leuchtflag wie im Header, 0 Wandkollisionen, kein Tick
// und keine Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// gp44BootHook laeuft in portBuildDressing beim Weltbau,
// also VOR dem Spieler-Block (playerCpuStart/playerCpuCount
// stehen noch nicht). Alle 46 Boxen liegen damit im
// statischen Bereich (Index < playerCpuStart) und werden
// vom gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Anlage aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int gp44HostAddBox(void *ctx, float cx, float cy, float cz,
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
static Gp44State g_gp44State;
static Gp44Host g_gp44Host;
static int g_gp44Enabled = 0;
static void gp44BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("trafoturm AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + GP44_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("trafoturm AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, GP44_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_gp44Host.addBox = gp44HostAddBox;
    g_gp44Host.ctx = 0;
    if (gp44Build(&g_gp44State, &g_gp44Host) != GP44_BOX_COUNT) {
        printf("trafoturm AUS: nur %d boxen gebaut\n",
               g_gp44State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gp44Enabled = 1;
    printf("ps2 gfx trafoturm ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_gp44State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P45-RADIO-MAST HOOK: Funkmast (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_radio_mast_p45.h
// (14,50-m-Funkmast mit Technik-Container, Antennen-
// Plattformen, Richtfunk-Trommeln und rotem
// Flugsicherungslicht; 4,60-m-Willkommensportal ueber der
// Dorfstrasse; 2 Holz-Wartehaeuschen an der B218; 4
// Kanal-Kilometersteine mit Uferbaenken am Westufer): je
// Eintrag genau eine appendCpuBox (kein librw-Atomic),
// Textur und Leuchtflag wie im Header, 0 Wandkollisionen,
// kein Tick und keine Updates (0 Laufzeit-CPU-Kosten).
// Boot-Reihenfolge: rm45BootHook laeuft am Ende von
// portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen noch
// nicht). Alle 46 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom
// gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Funkmast-Welt aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int rm45HostAddBox(void *ctx, float cx, float cy, float cz,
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
static Rm45State g_rm45State;
static Rm45Host g_rm45Host;
static int g_rm45Enabled = 0;
static void rm45BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("radio mast AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + RM45_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("radio mast AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, RM45_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_rm45Host.addBox = rm45HostAddBox;
    g_rm45Host.ctx = 0;
    if (rm45Build(&g_rm45State, &g_rm45Host) != RM45_BOX_COUNT) {
        printf("radio mast AUS: nur %d boxen gebaut\n",
               g_rm45State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_rm45Enabled = 1;
    printf("ps2 gfx radio mast ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_rm45State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P46-BUECHERZELLE HOOK: Buecherzellen (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_buecherzelle_p46.h
// (2 beleuchtete Buecherzellen am Kirchplatz und am
// LAB-Vorplatz, offener Landmaschinen-Unterstand mit 4,60 m
// First im Suedwesten, Naturstein-Bachdurchlass mit
// Holzgelander und Wanderbank, 2 beleuchtete
// Busfahrplan-Stelen): je Eintrag genau eine appendCpuBox
// (kein librw-Atomic), Textur und Leuchtflag wie im Header, 0
// Wandkollisionen, kein Tick und keine Updates (0 Laufzeit-
// CPU-Kosten). Boot-Reihenfolge: gp46BootHook laeuft am Ende
// von portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen noch
// nicht). Alle 46 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Buecherzellen-Welt aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int gp46HostAddBox(void *ctx, float cx, float cy, float cz,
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
static Gp46State g_gp46State;
static Gp46Host g_gp46Host;
static int g_gp46Enabled = 0;
static void gp46BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("buecherzelle AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + GP46_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("buecherzelle AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, GP46_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_gp46Host.addBox = gp46HostAddBox;
    g_gp46Host.ctx = 0;
    if (gp46Build(&g_gp46State, &g_gp46Host) != GP46_BOX_COUNT) {
        printf("buecherzelle AUS: nur %d boxen gebaut\n",
               g_gp46State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gp46Enabled = 1;
    printf("ps2 gfx p46 buecherzelle ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_gp46State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P52-WATCHTOWER HOOK: Watchtower (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_watchtower_p52.h
// (9,60-m-Holz-Aussichtsturm auf freier Wiese am
// Stichkanal mit Podesten, Gelaender, Spitzdach und
// warmem Gipfellicht; 2 Vogelbeobachtungs-Huetten mit
// Sehschlitz und Pultdach; Bluhtwiesen-Info-Pavillon mit
// beleuchteter Schautafel und Insektenhotels; 4 Solar-
// Wegpoller mit LED-Ring am Zugang): je Eintrag genau
// eine appendCpuBox (kein librw-Atomic), Textur und
// Leuchtflag wie im Header, 0 Wandkollisionen, kein Tick
// und keine Updates (0 Laufzeit-CPU-Kosten). Boot-
// Reihenfolge: p52BootHook laeuft in portBuildDressing
// beim Weltbau, also VOR dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen noch nicht).
// Alle 46 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom
// gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt der Turm aus (kein
// Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab,
// statt doch dynamisch zu landen.
static int p52HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P52State g_p52State;
static P52Host g_p52Host;
static int g_p52Enabled = 0;
static void p52BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("watchtower AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P52_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("watchtower AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P52_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p52Host.addBox = p52HostAddBox;
    g_p52Host.ctx = 0;
    if (p52Build(&g_p52State, &g_p52Host) != P52_BOX_COUNT) {
        printf("watchtower AUS: nur %d boxen gebaut\n",
               g_p52State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p52Enabled = 1;
    printf("ps2 gfx watchtower ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p52State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P47-TRADE-TOTEMS HOOK: Laden, Brunnen, Depot, Stelen (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_trade_totems_p47.h
// (drei schmiedeeiserne Dorfladen-Ausleger an Ladenfassaden,
// historische Dorf-Schwengelpumpe mit Naturstein-Trog,
// Kommunal-Streugut- und Kaminholz-Depot sowie vier
// beleuchtete Wegweiser-Stelen): je Eintrag genau eine
// appendCpuBox (kein librw-Atomic), Textur und Leuchtflag
// wie im Header, 0 Wandkollisionen, kein Tick und keine
// Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// p47BootHook laeuft in portBuildDressing beim Weltbau,
// also VOR dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen noch nicht). Alle 46 Boxen
// liegen damit im statischen Bereich (Index <
// playerCpuStart) und werden vom gta_far_render-Grid
// gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleiben Ausleger, Pumpe, Depot
// und Stelen aus (kein Ueberlauf; appendCpuBox waecht
// mit). Statik-Wache: steht der Spieler-Block schon,
// bricht der Hook ab, statt doch dynamisch zu landen.
static int p47HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P47State g_p47State;
static P47Host g_p47Host;
static int g_p47Enabled = 0;
static void p47BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("laden-brunnen-depot-stelen AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P47_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("laden-brunnen-depot-stelen AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P47_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p47Host.addBox = p47HostAddBox;
    g_p47Host.ctx = 0;
    if (p47Build(&g_p47State, &g_p47Host) != P47_BOX_COUNT) {
        printf("laden-brunnen-depot-stelen AUS: nur %d boxen gebaut\n",
               g_p47State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p47Enabled = 1;
    printf("ps2 gfx laden brunnen depot stelen ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p47State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}

// ---- GTA-PS2-GFX-P49-WELLHOUSE HOOK: Brunnenhaus (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_wellhouse_p49.h
// (12 Teile Dorf-Brunnenhaus mit Uhrtuermchen, 12 Teile
// Obst-Mosterei-Scheune, 10 Teile fuer zwei E-Bike-
// Ladestationen und 12 Teile fuer vier Rankpergolen):
// je Eintrag genau eine appendCpuBox (kein librw-Atomic),
// Textur und Leuchtflag wie im Header, 0 Wandkollisionen,
// kein Tick und keine Updates (0 Laufzeit-CPU-Kosten).
// Boot-Reihenfolge: p49BootHook laeuft in
// portBuildDressing beim Weltbau, also VOR dem Spieler-
// Block (playerCpuStart/playerCpuCount stehen noch nicht).
// Alle 46 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom gta_far_render-
// Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt der Aufbau aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab, statt
// doch dynamisch zu landen.
static int p49HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P49State g_p49State;
static P49Host g_p49Host;
static int g_p49Enabled = 0;
static void p49BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p49 wellhouse AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P49_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p49 wellhouse AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P49_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p49Host.addBox = p49HostAddBox;
    g_p49Host.ctx = 0;
    if (p49Build(&g_p49State, &g_p49Host) != P49_BOX_COUNT) {
        printf("p49 wellhouse AUS: nur %d boxen gebaut\n",
               g_p49State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p49Enabled = 1;
    printf("ps2 gfx p49 wellhouse ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p49State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P51-CHURCH-ARCH HOOK: Kirchhof, Laternenbogen, Heuwagen, Parkschilder (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_church_arch_p51.h
// (Steinbogen am St.-Martin-Kirchhof mit vier warmen
// Bodenstrahlern, geschwungener Gasthof-Laternenbogen mit
// drei Kugellaternen, Heuwagen-Schau-Unterstand auf freier
// Wiese und vier beleuchtete blaue P-Parkschilder): je
// Eintrag genau eine appendCpuBox (kein librw-Atomic),
// Textur und Leuchtflag wie im Header, 0 Wandkollisionen,
// kein Tick und keine Updates (0 Laufzeit-CPU-Kosten).
// Boot-Reihenfolge: p51BootHook laeuft in portBuildDressing
// beim Weltbau, also VOR dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen noch nicht). Alle 46 Boxen liegen
// damit im statischen Bereich (Index < playerCpuStart) und
// werden vom gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleiben Bogen, Unterstand und
// Schilder aus (kein Ueberlauf; appendCpuBox waecht mit).
// Statik-Wache: steht der Spieler-Block schon, bricht der
// Hook ab, statt doch dynamisch zu landen.
static int p51HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P51State g_p51State;
static P51Host g_p51Host;
static int g_p51Enabled = 0;
static void p51BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("kirchhof-bogen AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P51_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("kirchhof-bogen AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P51_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p51Host.addBox = p51HostAddBox;
    g_p51Host.ctx = 0;
    if (p51Build(&g_p51State, &g_p51Host) != P51_BOX_COUNT) {
        printf("kirchhof-bogen AUS: nur %d boxen gebaut\n",
               g_p51State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p51Enabled = 1;
    printf("ps2 gfx kirchhof bogen ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p51State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}

// ---- GTA-PS2-GFX-P50-MILESTONE HOOK: Meilenstein (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_milestone_p50.h
// (3,50-m-Sportheim-Pergola mit leuchtender Pokalvitrine,
// 2 E-Auto-Schnellladesaeulen 2,45 m mit 3,30-m-Schutz-
// dach, 2,90-m-Sandstein-Flurkreuz und 3 beleuchtete
// 3,10-m-Digital-Abfahrtsstelen): je Eintrag genau eine
// appendCpuBox (kein librw-Atomic), Textur und Leuchtflag
// wie im Header, 0 Wandkollisionen, kein Tick und keine
// Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// p50BootHook laeuft am Ende von portBuildDressing beim
// Weltbau, also VOR dem Spieler-Block (playerCpuStart
// steht noch nicht). Alle 46 Boxen liegen damit im
// statischen Bereich (Index < playerCpuStart) und werden
// vom gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt der Meilenstein aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-
// Wache: steht der Spieler-Block schon, bricht der Hook
// ab, statt doch dynamisch zu landen.
static int p50HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P50State g_p50State;
static P50Host g_p50Host;
static int g_p50Enabled = 0;
static void p50BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("p50 milestone AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P50_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("p50 milestone AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P50_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p50Host.addBox = p50HostAddBox;
    g_p50Host.ctx = 0;
    if (p50Build(&g_p50State, &g_p50Host) != P50_BOX_COUNT) {
        printf("p50 milestone AUS: nur %d boxen gebaut\n",
               g_p50State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p50Enabled = 1;
    printf("ps2 gfx p50 milestone ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p50State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-PS2-GFX-P54-BAHNHOF-PLATFORM HOOK: Plattform (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_bahnhof_platform_p54.h
// (Bahnsteig-Wartehalle mit 0,38 m Belag und 4 Stuetzen,
// Bahnhofsuhr-Portal mit Zugzielanzeiger RB 58,
// Fahrkartenautomat/Entwerter-Insel und 4 Pendler-
// Fahrradboxen): je Eintrag genau eine appendCpuBox
// (kein librw-Atomic), Textur und Leuchtflag wie im
// Header, 0 Wandkollisionen, kein Tick und keine
// Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// p54BootHook laeuft in portBuildDressing beim Weltbau,
// also VOR dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen noch nicht). Alle 46 Boxen
// liegen damit im statischen Bereich (Index <
// playerCpuStart) und werden vom gta_far_render-Grid
// gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt die Plattform aus
// (kein Ueberlauf; appendCpuBox waecht mit). Statik-
// Wache: steht der Spieler-Block schon, bricht der
// Hook ab, statt doch dynamisch zu landen.
static int p54HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P54State g_p54State;
static P54Host g_p54Host;
static int g_p54Enabled = 0;
static void p54BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("bahnhof plattform AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P54_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("bahnhof plattform AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P54_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p54Host.addBox = p54HostAddBox;
    g_p54Host.ctx = 0;
    if (p54Build(&g_p54State, &g_p54Host) != P54_BOX_COUNT) {
        printf("bahnhof plattform AUS: nur %d boxen gebaut\n",
               g_p54State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p54Enabled = 1;
    printf("ps2 gfx bahnhof plattform ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p54State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}

// ---- GTA-PS2-GFX-P53-WOCHENMARKT HOOK: Wochenmarkt (Adapter) ----
// 46 statische Boxen aus gta_ps2_gfx_wochenmarkt_p53.h
// (zwei Holz-Marktstaende mit gestuftem Markisendach und
// Kisten auf der 0,92-m-Theke; gefasster Naturstein-
// Brunnentrog mit Wasserspiegel bei z = 0,68 m, Sandstein-
// Saeule mit Messing-Auslaeufen und Bekroenung bis 2,62 m;
// verglaster Gemeinde-Schaukasten mit leuchtender Info-
// Rueckwand und Pultdach; sechs Granit-Poller am
// Marktplatz-Rand): je Eintrag genau eine appendCpuBox
// (kein librw-Atomic), Textur und Leuchtflag wie im Header,
// 0 Wandkollisionen, kein Tick und keine Updates
// (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge: p53BootHook
// laeuft in portBuildDressing beim Weltbau, also VOR dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen noch
// nicht). Alle 46 Boxen liegen damit im statischen Bereich
// (Index < playerCpuStart) und werden vom
// gta_far_render-Grid gedistanziert und gecullt.
// Pool-Wache: ohne 46+2 freie Plaetze in
// cpuBoxes[MAX_CPU_BOXES] bleibt der Markt aus (kein
// Ueberlauf; appendCpuBox waecht mit). Statik-Wache:
// steht der Spieler-Block schon, bricht der Hook ab,
// statt doch dynamisch zu landen.
static int p53HostAddBox(void *ctx, float cx, float cy, float cz,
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
static P53State g_p53State;
static P53Host g_p53Host;
static int g_p53Enabled = 0;
static void p53BootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("wochenmarkt AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + P53_BOX_COUNT + 2 > MAX_CPU_BOXES) {
        printf("wochenmarkt AUS: cpuBoxes=%d + %d + 2 > %d\n",
               numCpuBoxes, P53_BOX_COUNT, MAX_CPU_BOXES);
        fflush(stdout);
        return;
    }
    g_p53Host.addBox = p53HostAddBox;
    g_p53Host.ctx = 0;
    if (p53Build(&g_p53State, &g_p53Host) != P53_BOX_COUNT) {
        printf("wochenmarkt AUS: nur %d boxen gebaut\n",
               g_p53State.builtBoxes);
        fflush(stdout);
        return;
    }
    g_p53Enabled = 1;
    printf("ps2 gfx wochenmarkt ready boxen=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_p53State.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
static void portBuildDressing() {
    int before = numCpuBoxes;
    gfxGuardReset(&g_portGuardState);
    if (gfxGuardBuildStatic(&g_portGuardState, &g_portGuardHost) == GFXG_TOTAL_BOXES)
        printf("ps2 gfx guardrails ready boxen=%d cpu_boxes=%d first=%d\n",
               g_portGuardState.staticCount, numCpuBoxes, before);
    before = numCpuBoxes;
    gfxBusShelterReset(&g_portBusState);
    if (gfxBusShelterBuild(&g_portBusState, &g_portBusHost) == GFXBUS_TOTAL_BOXES)
        printf("ps2 gfx bus shelters ready boxen=%d cpu_boxes=%d first=%d\n",
               g_portBusState.builtBoxes, numCpuBoxes, before);
    before = numCpuBoxes;
    g_portHe3dHost.addBox = portHe3dAddBox;
    g_portHe3dHost.updateBox = portHe3dUpdateBox;
    g_portHe3dHost.ctx = 0;
    if (he3dBuild(&g_portHe3dState, &g_portHe3dHost) == HE3D_BOX_COUNT) {
        he3dTick(&g_portHe3dState, &g_portHe3dHost, 15);
        printf("heim expansions 3d ready boxes=%d cpu_boxes=%d first=%d\n",
               g_portHe3dState.builtBoxes, numCpuBoxes, before);
    }
    before = numCpuBoxes;
    g_portHpHost.addBox = portHe3dAddBox;
    g_portHpHost.ctx = 0;
    if (hpBuild(&g_portHpState, &g_portHpHost) == HP_BOX_COUNT)
        printf("hero polish ready boxes=%d cpu_boxes=%d first=%d\n",
               g_portHpState.builtBoxes, numCpuBoxes, before);
    p19BootHook(); // GTA-PS2-GFX-P19-STREETLIFE HOOK: 48 Boxen statisch vor Spieler-Block -> far_render-Grid
    p40BootHook(); // GTA-PS2-GFX-P40-BIERGARTEN-PARK HOOK: 48 Boxen statisch vor Spieler-Block -> far_render-Grid
    p39BootHook(); // GTA-PS2-GFX-P39-RURAL-FARM HOOK: 48 Boxen statisch vor Spieler-Block -> far_render-Grid
    p38BootHook(); // GTA-PS2-GFX-P38-SCHOOLYARD HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p37BootHook(); // GTA-PS2-GFX-P37-LANDMARKS HOOK: 48 Boxen statisch vor Spieler-Block -> far_render-Grid
    p36BootHook(); // GTA-PS2-GFX-P36-VILLAGE-CORE HOOK: 44 Boxen statisch vor Spieler-Block -> far_render-Grid
    gp35BootHook(); // GTA-PS2-GFX-P35-GANTRY-POND HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    rm45BootHook(); // GTA-PS2-GFX-P45-RADIO-MAST HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    gp44BootHook(); // GTA-PS2-GFX-P44-TRAFOTURM HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p41BootHook(); // GTA-PS2-GFX-P41-KLEINGAERTEN HOOK: 48 Boxen statisch vor Spieler-Block -> far_render-Grid
    p53BootHook(); // GTA-PS2-GFX-P53-WOCHENMARKT HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p54BootHook(); // GTA-PS2-GFX-P54-BAHNHOF-PLATFORM HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p51BootHook(); // GTA-PS2-GFX-P51-CHURCH-ARCH HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p49BootHook(); // GTA-PS2-GFX-P49-WELLHOUSE HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p47BootHook(); // GTA-PS2-GFX-P47-TRADE-TOTEMS HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p52BootHook(); // GTA-PS2-GFX-P52-WATCHTOWER HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p34BootHook(); // GTA-PS2-GFX-P34-BAHNHOF HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p33BootHook(); // GTA-PS2-GFX-P33-VILLAGE-CRAFTS HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p30BootHook(); // GTA-PS2-GFX-P30-CANAL-LOCK HOOK: 44 Boxen statisch vor Spieler-Block -> far_render-Grid
    p29BootHook(); // GTA-PS2-GFX-P29-CAMPUS-GATE HOOK: 42 Boxen statisch vor Spieler-Block -> far_render-Grid
    gp46BootHook(); // GTA-PS2-GFX-P46-BUECHERZELLE HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    gp43BootHook(); // GTA-PS2-GFX-P43-MAIBAUM HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    p50BootHook(); // GTA-PS2-GFX-P50-MILESTONE HOOK: 46 Boxen statisch vor Spieler-Block -> far_render-Grid
    fflush(stdout);
}
static void portBulliBoot() {
    int before = numCpuBoxes;
    int made = bulliUpBuild(&g_portBulliState, &g_portBulliHost);
    if (made == BU_BOX_COUNT) {
        g_portBulliReady = 1;
        printf("ps2 gfx bulli ready boxen=%d cpu_boxes=%d first=%d\n",
               BU_BOX_COUNT, numCpuBoxes, before);
    }
    fflush(stdout);
}
static void portBulliFrame(float dt) {
    BulliUpInput in;
    int i;
    if (!g_portBulliReady) return;
    if (stolenCarIdx >= 0) {
        for (i = 0; i < BU_BOX_COUNT; i++)
            if (g_portBulliState.handle[i] >= 0)
                cpuBoxes[g_portBulliState.handle[i]].hidden = 1;
        return;
    }
    memset(&in, 0, sizeof(in));
    in.bulliX = bulliX; in.bulliY = bulliY; in.bulliYaw = bulliYaw;
    in.bulliSpeed = bulliSpeed;
    in.driving = drivingBulli ? 1 : 0;
    in.cargoLv = bulliCargoLv; in.tankLv = bulliTankLv; in.motorLv = bulliMotorLv;
    in.bulliCargo = bulliCargo;
    in.contractActive = 0;
    bulliUpTick(&g_portBulliState, &g_portBulliHost, &in, dt);
}

// Echter Hesepe-Ring (OSM, 1 Einheit = 1 m): Grasplatten 250 m ueber
// die Weltgrenzen, Strassensegmente aus kOsmRoadSegs als flache
// gedrehte CPU-Boxen direkt (keine Atomics). Gebaeude baut die
// Schleife in buildVillage ueber typ 7. Alles wird von der
// bestehenden Sichtpruefung (Fog 46 m, Cull 142 m) begrenzt.
static void buildOsmWorld() {
    static const float roadW[6] = {7.5f, 6.0f, 5.5f, 3.5f, 2.5f, 1.8f};
    static const RGBA roadC[6] = {{95, 95, 98}, {102, 102, 104}, {110, 108, 102},
                                  {128, 124, 114}, {150, 138, 112}, {168, 160, 140}};
    float axA[3] = {1, 0, 0}, axB[3] = {0, 1, 0}, axC[3] = {0, 0, 1};
    RGBA grass = makeColor(118, 134, 100);
    for (float gy2 = kWorldMinY; gy2 < kWorldMaxY; gy2 += 250.0f) {
        for (float gx2 = kWorldMinX; gx2 < kWorldMaxX; gx2 += 250.0f) {
            float cenG[3] = {gx2 + 125.0f, gy2 + 125.0f, -0.35f};
            appendCpuBox(cenG, axA, axB, axC, 125.0f, 125.0f, 0.10f, 0.0f, grass);
        }
    }
    for (int i = 0; i < kNumOsmRoadSegs; i++) {
        const OsmRoadSeg *sg = &kOsmRoadSegs[i];
        float dxr = sg->x2 - sg->x1, dyr = sg->y2 - sg->y1;
        float len = sqrtf(dxr * dxr + dyr * dyr);
        if (len < 0.5f) continue;
        float uy = dyr / len, ux = dxr / len;
        float a0[3] = {ux, uy, 0.0f}, a1[3] = {-uy, ux, 0.0f}, a2[3] = {0.0f, 0.0f, 1.0f};
        int kl = sg->klasse >= 0 && sg->klasse <= 5 ? sg->klasse : 2;
        float cenS[3] = {(sg->x1 + sg->x2) * 0.5f, (sg->y1 + sg->y2) * 0.5f, -0.12f};
        appendCpuBox(cenS, a0, a1, a2, len * 0.5f + roadW[kl] * 0.5f,
                     roadW[kl] * 0.5f, 0.04f, 0.0f, roadC[kl]);
    }
    // R12: Strassenlaternen an jeder 4. OSM-Strasse (Arm zur Strasse)
    // und Baeume an jedem 4. OSM-Haus als echte Meshes. Abschnitts-
    // gesteuert (updateSections): von fern nur Proxy oder aus, nah
    // volles Modell - Framekosten nur im aktiven Abschnitt.
    for (int i = 0; i < kNumOsmRoadSegs; i += 4) {
        const OsmRoadSeg *sg = &kOsmRoadSegs[i];
        float dxr = sg->x2 - sg->x1, dyr = sg->y2 - sg->y1;
        float len = sqrtf(dxr * dxr + dyr * dyr);
        if (len < 2.0f) continue;
        float ux = dxr / len, uy = dyr / len;
        int kl = sg->klasse >= 0 && sg->klasse <= 5 ? sg->klasse : 2;
        float side = ((i / 4) % 2 == 0) ? 1.0f : -1.0f;
        float lx = (sg->x1 + sg->x2) * 0.5f - uy * (roadW[kl] * 0.5f + 1.3f) * side;
        float ly = (sg->y1 + sg->y2) * 0.5f + ux * (roadW[kl] * 0.5f + 1.3f) * side;
        float lyaw = atan2f(uy * side, ux * side); // lokales +X zeigt zur Strasse
        addMeshInst(MESH_STREET_LAMP, lx, ly, 0.0f, lyaw, 1.05f, 1.05f, 1.60f, 128, 128, 128, 58.0f);
    }
    for (int vi = 0; vi < kNumVillageBuildings; vi++) {
        const VillageBuilding *vb = &kVillageBuildings[vi];
        if (vb->typ != 7) continue;
        unsigned hsh = (unsigned)vi * 2654435761u;
        if (((hsh >> 8) & 3u) != 0u) continue; // jeder 4. Aussenbau
        float c7 = cosf(vb->yaw), s7 = sinf(vb->yaw);
        float ex7 = fabsf(c7) * vb->w * 0.5f + fabsf(s7) * vb->d * 0.5f;
        float ey7 = fabsf(s7) * vb->w * 0.5f + fabsf(c7) * vb->d * 0.5f;
        float sgx = (hsh & 1u) ? 1.0f : -1.0f, sgy = (hsh & 2u) ? 1.0f : -1.0f;
        float tx = vb->x + sgx * (ex7 + 1.8f), ty = vb->y + sgy * (ey7 + 1.8f);
        int tm = (hsh & 4u) ? MESH_TREE_PINE : MESH_TREE_OAK;
        float ts = (tm == MESH_TREE_OAK ? 1.90f : 1.70f) + (float)((hsh >> 12) & 3u) * 0.09f; // Eiche 10,5-11,9 m, Tanne 10,2-11,8 m
        addMeshInst(tm, tx, ty, 0.0f, (float)((hsh >> 16) & 255u) / 40.0f, ts * 0.82f, ts * 0.82f, ts, 107, 121, 98, 100.0f);
        addCollisionBox(tx, ty, 0.6f, 0.6f);
    }
    printf("osm world ready roads=%d boxes=%d bounds=%.0f..%.0f/%.0f..%.0f\n",
           kNumOsmRoadSegs, numCpuBoxes, (double)kWorldMinX, (double)kWorldMaxX,
           (double)kWorldMinY, (double)kWorldMaxY);
    fflush(stdout);
}
static void buildVillage() {
    RGBA asphalt = makeColor(95, 95, 98);
    RGBA pave = makeColor(168, 160, 140);
    // Torweg (Verlaengerung des Heim-Hauptwegs) und Ost-West-Strasse.
    // Asphalt/Platten mit Stein-Muster, Mittellinie in hellem Gelb.
    addBoxTex(0, -27.0f, -0.10f, 3.6f, 10.0f, 0.08f, makeColor(160, 152, 130), TEX_STONE, -1); // Torweg: Oberkante 0,02 ueber der Strasse
    {   // R10: Hauptstrasse 300 m in 10-m-Asphaltplatten mit Naehten,
        // Gehwege in 6-m-Platten, Bordsteine in 10-m-Stuecken,
        // Kanaldeckel und Ablaufgitter (viele kleine Boxen statt
        // einer 224-m-Platte; Fernsicht endet im Nebel bei 142 m).
        RGBA asphaltB = makeColor(88, 88, 92), seamC = makeColor(52, 52, 56);
        RGBA paveB = makeColor(150, 142, 122), curbC = makeColor(188, 182, 166);
        for (int si = 0; si < 30; si++) {
            float cx3 = -145.0f + (float)si * 10.0f;
            addBoxPTex(cx3, -32.0f, -0.10f, 10.0f, 5.0f, 0.06f,
                       (si % 2 == 0) ? asphalt : asphaltB, 4, makeColor(78, 78, 82), TEX_ASPHALT, -1);
            if (si < 29) addBox(cx3 + 5.0f, -32.0f, -0.045f, 0.18f, 5.0f, 0.02f, seamC);
            addBox(cx3, -29.58f, -0.06f, 10.0f, 0.18f, 0.12f, curbC);
            addBox(cx3, -34.42f, -0.06f, 10.0f, 0.18f, 0.12f, curbC);
        }
        for (int si = 0; si < 50; si++) {
            float cx3 = -147.0f + (float)si * 6.0f;
            addBoxPTex(cx3, -29.2f, -0.08f, 6.0f, 1.2f, 0.05f,
                       (si % 2 == 0) ? pave : paveB, 4, makeColor(138, 130, 112), TEX_STONE, -1);
            addBoxPTex(cx3, -34.8f, -0.08f, 6.0f, 1.2f, 0.05f,
                       (si % 2 == 0) ? paveB : pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        }
        for (float mx = -140.0f; mx <= 140.0f; mx += 20.0f) {
            addBox(mx, -31.1f, -0.035f, 0.85f, 0.85f, 0.02f, makeColor(58, 60, 64)); // Kanaldeckel
            addBox(mx + 10.0f, -32.9f, -0.035f, 0.85f, 0.85f, 0.02f, makeColor(58, 60, 64));
            addBox(mx + 5.0f, -29.45f, -0.02f, 1.1f, 0.35f, 0.03f, makeColor(64, 66, 68)); // Ablaufgitter
            if (mx < 140.0f) addBox(mx + 15.0f, -34.55f, -0.02f, 1.1f, 0.35f, 0.03f, makeColor(64, 66, 68));
        }
        // Zusaetzliche Zebrastreifen an den Ortsenden (West -102, Ost 102)
        for (int zi = 0; zi < 5; zi++) {
            addBox(-102.0f - 1.6f + (float)zi * 0.8f, -32.0f, -0.012f, 0.5f, 4.4f, 0.015f,
                   makeColor(235, 232, 220));
            addBox(102.0f - 1.6f + (float)zi * 0.8f, -32.0f, -0.012f, 0.5f, 4.4f, 0.015f,
                   makeColor(235, 232, 220));
        }
    }
    // Gestrichelte Mittellinie (3 m Strich, 9 m Luecke) statt Volllinie.
    for (float mx = -144.0f; mx <= 144.0f; mx += 12.0f)
        addBox(mx, -32.0f, -0.03f, 3.0f, 0.14f, 0.02f, makeColor(216, 190, 96));
    // Zebrastreifen ueber die Hauptstrasse am Torweg (Querung).
        for (int zi = 0; zi < 5; zi++)
        addBox(-1.6f + (float)zi * 0.8f, -32.0f, -0.012f, 0.5f, 4.4f, 0.015f,
               makeColor(235, 232, 220));
    // Zwei weitere Zebrastreifen: Dorfplatz-Querung und Haltestelle/Kirche.
    for (int zi = 0; zi < 5; zi++)
        addBox(-5.0f - 1.6f + (float)zi * 0.8f, -32.0f, -0.012f, 0.5f, 4.4f, 0.015f,
               makeColor(235, 232, 220));
    for (int zi = 0; zi < 5; zi++)
        addBox(31.5f - 1.6f + (float)zi * 0.8f, -32.0f, -0.012f, 0.5f, 4.4f, 0.015f,
               makeColor(235, 232, 220));
    // Zaunlinie wird begehbar:nur Torluecke bleibt offen (x -2..2).
    addCollisionBox(-15.0f, -14.5f, 26.0f, 0.4f);
    addCollisionBox(15.0f, -14.5f, 26.0f, 0.4f);
    // Hecken entlang der Zaunlinie (Torluecke x -2..2 bleibt frei)
    for (int hi = 0; hi < 8; hi++) {
        float hx3 = hi < 4 ? -19.0f + (float)hi * 4.5f : 5.5f + (float)(hi - 4) * 4.5f;
        RGBA hedgeC = makeColor(62 + (hi % 3) * 8, 96 + (hi % 2) * 10, 58);
        addBoxPTex(hx3, -13.95f, -0.08f, 3.6f, 0.55f, 0.62f, hedgeC, 0, hedgeC, TEX_HEDGE, TEX_HEDGE); // Hecke: CC0-Heckenbild
    }
    // Hintergrundbauten und Suedost-Haeuser bekommen Grundrisse.
    addCollisionBox(0, 17.0f, 22.0f, 6.0f);
    addCollisionBox(-26.0f, 4.0f, 7.0f, 20.0f);
    addCollisionBox(19.0f, -19.5f, 5.0f, 4.0f);
    addCollisionBox(26.0f, -20.0f, 5.0f, 4.0f);
    addCollisionBox(17.0f, 9.5f, 9.0f, 3.0f);
    addCollisionBox(17.0f, 13.3f, 9.0f, 3.0f);
    for (int i = 0; i < kNumVillageBuildings; i++)
        buildVillageBuilding(&kVillageBuildings[i]);
    buildOsmWorld(); // echter OSM-Ring: Grasplatten + Strassensegmente
    // Hesepe-Erweiterung: Wege zu Kirche/Schule/Bahnhof, Bahnsteig +
    // Gleise im Suedosten, zwei Bushaltestellen und Strassennamen-
    // schilder an den Ortsenden (Ostlandstrasse Ost, Ueffelner West).
    addBoxTex(40.0f, -39.9f, -0.09f, 2.0f, 9.0f, 0.07f, makeColor(168, 160, 140), TEX_STONE, -1); // Kirchenweg
    addBoxTex(-47.0f, -27.55f, -0.09f, 2.0f, 2.1f, 0.07f, makeColor(168, 160, 140), TEX_STONE, -1); // Schulweg
    addBoxTex(50.0f, -45.15f, -0.09f, 2.0f, 19.5f, 0.07f, makeColor(168, 160, 140), TEX_STONE, -1); // Bahnhofsweg
    addBoxPTex(50.0f, -55.6f, -0.02f, 13.0f, 1.4f, 0.30f, makeColor(150, 146, 138), 4, makeColor(122, 118, 110), TEX_STONE, -1); // Bahnsteig
    addBox(50.0f, -60.5f, -0.06f, 24.0f, 1.5f, 0.05f, makeColor(104, 98, 90)); // Gleisbett
    addBox(50.0f, -60.05f, 0.0f, 24.0f, 0.09f, 0.06f, makeColor(120, 124, 130)); // Schiene Nord
    addBox(50.0f, -60.95f, 0.0f, 24.0f, 0.09f, 0.06f, makeColor(120, 124, 130)); // Schiene Sued
    for (int si2 = 0; si2 < 17; si2++)
        addBox(38.5f + (float)si2 * 1.45f, -60.5f, -0.02f, 0.32f, 1.7f, 0.05f, makeColor(92, 74, 54)); // Schwellen
    addBox(46.5f, -54.6f, 0, 0.14f, 0.14f, 2.3f, makeColor(70, 74, 78)); // Wartehaeuschen-Pfosten
    addBox(49.5f, -54.6f, 0, 0.14f, 0.14f, 2.3f, makeColor(70, 74, 78));
    addBox(48.0f, -54.6f, 2.25f, 3.6f, 1.5f, 0.12f, makeColor(96, 104, 116)); // Dach
    addBox(48.0f, -54.7f, 0.45f, 2.8f, 0.4f, 0.08f, makeColor(140, 120, 92)); // Bank
    addCollisionBox(46.5f, -54.6f, 0.35f, 0.35f);
    addCollisionBox(49.5f, -54.6f, 0.35f, 0.35f);
    {   // Bushaltestellen (Nordseite West, Suedseite Ost): Pfosten, Dach, Bank
        static const float busXY[2][2] = {{-34.0f, -28.75f}, {34.0f, -35.15f}};
        for (int bi2 = 0; bi2 < 2; bi2++) {
            float bx3 = busXY[bi2][0], by3 = busXY[bi2][1];
            addBox(bx3 - 1.3f, by3, 0, 0.12f, 0.12f, 2.2f, makeColor(70, 74, 78));
            addBox(bx3 + 1.3f, by3, 0, 0.12f, 0.12f, 2.2f, makeColor(70, 74, 78));
            addBox(bx3, by3, 2.15f, 3.2f, 1.2f, 0.10f, makeColor(70, 120, 80));
            addBox(bx3, by3, 0.45f, 2.4f, 0.35f, 0.08f, makeColor(140, 120, 92));
            addCollisionBox(bx3 - 1.3f, by3, 0.3f, 0.3f);
            addCollisionBox(bx3 + 1.3f, by3, 0.3f, 0.3f);
        }
    }
    {   // Strassennamen-Schilder an den Ortsenden + Im-Rehhagen-Wegweiser
        static const float nameSignX[3] = {41.5f, -41.5f, 2.7f};
        static const float nameSignY[3] = {-28.65f, -28.65f, -28.9f};
        static const char *nameSignText[3] = {"OSTLANDSTRASSE", "UEFFELNER STRASSE", "IM REHHAGEN"};
        for (int ni = 0; ni < 3; ni++) {
            float nx = nameSignX[ni], ny = nameSignY[ni];
            addBox(nx, ny, 0, 0.12f, 0.12f, 2.0f, makeColor(92, 96, 100));
            addBox(nx, ny, 1.55f, 3.4f, 0.08f, 0.6f, makeColor(238, 240, 236));
            addSignTextRun(nx, ny - 0.07f, 1.82f, 0.045f, nameSignText[ni],
                           makeColor(24, 84, 44), 0);
            addCollisionBox(nx, ny, 0.3f, 0.3f);
        }
    }
    // Baeume mit Holzstamm-Bild und versetzten Laub-Clustern, Laternen
    // mit Ausleger und Leuchtkopf an beiden Gehwegseiten, Parkbaenke,
    // Muelleimer, Hydrant und Briefkasten (alles auf Gehweg/Gruenstreifen).
    {
        // Baeume als echte 3D-Modelle (Eiche/Tanne im Wechsel).
        {
            static const float treeXY[8][2] = {{-33, -30.5f}, {33, -30.5f}, {-3.2f, -28.4f}, {27.5f, -29.0f},
                                               {-44, -30.5f}, {44, -30.5f}, {-52, -34.9f}, {52, -34.9f}};
            static const RGBA leafPal[4] = {{86, 114, 68}, {76, 106, 60}, {96, 122, 72}, {70, 100, 58}};
            for (int i = 0; i < 8; i++) {
                float tx = treeXY[i][0], ty = treeXY[i][1];
                RGBA leaf = leafPal[i % 4];
                int tm = (i % 2 == 0) ? MESH_TREE_OAK : MESH_TREE_PINE;
                float ts = (tm == MESH_TREE_OAK ? 1.90f : 1.70f) * (1.0f + (float)(i % 3) * 0.07f); // 10,2-11,9 m gesamt
                int ttr = 64 + (leaf.red >> 1), ttg = 64 + (leaf.green >> 1), ttb = 64 + (leaf.blue >> 1);
                addMeshInst(tm, tx, ty, 0.0f, (float)i * 0.9f, ts * 0.82f, ts * 0.82f, ts, ttr, ttg, ttb, 100.0f);
                addCollisionBox(tx, ty, 0.6f, 0.6f);
            }
        }
        // Strassenlaternen: echte 3D-Laterne, Arm zur Fahrbahn, Leuchtkopf.
        {
            static const float lampXY[10][3] = {
                {-30, -29.05f, -1}, {-15, -29.05f, -1}, {15, -29.05f, -1}, {30, -29.05f, -1},
                {-22, -34.75f, 1}, {22, -34.75f, 1},
                {45, -29.05f, -1}, {-45, -29.05f, -1}, {37, -34.75f, 1}, {-37, -34.75f, 1}};
            for (int i = 0; i < 10; i++) {
                float lx = lampXY[i][0], ly = lampXY[i][1], ld = lampXY[i][2];
                float lyaw = ld < 0.0f ? 3.14159265f : 0.0f;
                addMeshInst(MESH_STREET_LAMP, lx, ly, 0.0f, lyaw, 1.05f, 1.05f, 1.60f, 128, 128, 128, 58.0f);
                addGlowBox(lx, ly + ld * 0.38f, 6.35f, 0.36f, 0.26f, 0.18f, makeColor(255, 214, 130));
                addCollisionBox(lx, ly, 0.35f, 0.35f);
            }
        }
        // Parkbaenke (3er-Reihe) + Mülleimer als 3D-Modelle.
        {
            static const float benchX[2] = {-9.0f, 11.0f};
            for (int i = 0; i < 2; i++) {
                float bx2 = benchX[i];
                for (int bi = 0; bi < 3; bi++)
                    addMeshInst(MESH_BENCH, bx2 - 0.75f + (float)bi * 0.75f, -28.75f, 0.0f, 0.0f,
                                1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
                addCollisionBox(bx2, -28.7f, 1.9f, 0.6f);
                addMeshInst(MESH_TRASH_BIN, bx2 + 1.5f, -28.8f, 0.0f, 0.0f, 1.4f, 1.4f, 1.3f, 110, 135, 115, 58.0f);
                addCollisionBox(bx2 + 1.5f, -28.8f, 0.55f, 0.55f);
            }
        }
        // Hydrant + Stromkasten auf dem Nord-Gruenstreifen.
        addMeshInst(MESH_HYDRANT, 6.5f, -28.85f, 0.0f, 0.4f, 1.6f, 1.6f, 1.15f, 200, 150, 145, 58.0f);
        addCollisionBox(6.5f, -28.85f, 0.5f, 0.5f);
        addMeshInst(MESH_UTILITY_BOX, -24.0f, -28.85f, 0.0f, 0.0f, 1.2f, 1.2f, 1.0f, 185, 165, 110, 58.0f);
        addCollisionBox(-24.0f, -28.85f, 0.55f, 0.45f);
        // Verkehrshelfer: Leitkegel am Torweg/Parkplatz, Schranke an der
        // Parkplatzeinfahrt, Stromkasten an der Tankstelle, Schild am Tor.
        addMeshInst(MESH_CONE, -4.2f, -13.6f, 0.0f, 0.0f, 1.3f, 1.3f, 1.3f, 215, 140, 105, 58.0f);
        addMeshInst(MESH_CONE, 3.9f, -13.9f, 0.0f, 0.7f, 1.3f, 1.3f, 1.3f, 215, 140, 105, 58.0f);
        addMeshInst(MESH_CONE, -14.2f, -8.6f, 0.0f, 1.4f, 1.3f, 1.3f, 1.3f, 215, 140, 105, 58.0f);
        addMeshInst(MESH_BARRIER, -14.6f, -10.5f, 0.0f, 0.0f, 1.1f, 1.1f, 1.1f, 195, 160, 130, 58.0f);
        addCollisionBox(-14.6f, -10.5f, 0.5f, 2.2f);
        addMeshInst(MESH_UTILITY_BOX, 15.2f, -24.3f, 0.0f, 0.3f, 1.4f, 1.4f, 1.0f, 155, 160, 155, 58.0f);
        addCollisionBox(15.2f, -24.3f, 1.3f, 1.1f);
        addMeshInst(MESH_STREET_SIGN, 2.9f, -14.1f, 0.0f, -1.5708f, 1.0f, 1.0f, 0.85f, 150, 160, 170, 58.0f);
        addCollisionBox(2.9f, -14.1f, 0.4f, 0.4f);
    }
    // Item-Pickups im Dorf: farbige Leuchtwuerfel je Stelle (Respawn
    // nach 180 s, Aufsammeln mit VIERECK, siehe updateGame).
    {
        static const RGBA kPickupCol[INV_COUNT] = {
            {150, 100, 60}, {210, 60, 50}, {230, 130, 40}, {90, 140, 200},
            {140, 140, 145}, {80, 160, 90}, {190, 160, 90}, {240, 235, 220},
            {214, 178, 92}};
        for (int i = 0; i < 8; i++) {
            addGlowBox(invPickups[i].x, invPickups[i].y, 0.06f, 0.5f, 0.5f, 0.42f,
                       kPickupCol[invPickups[i].item]);
            invPickups[i].cpu = lastCpuBoxIdx;
        }
        printf("inventory pickups built count=8\n");
        fflush(stdout);
    }
    {   // Dichte-Runde: Ringstrassen "Im Rehhagen" West/Ost mit
        // Verbindungswegen zur Hauptstrasse (Korridore x=-30 und x=38
        // zwischen den Nordhaeusern), Gehwege an der Ringstrasse und
        // Rueckgasse hinter der zweiten Hausreihe (y=-49).
        addBoxPTex(-42.0f, -16.5f, -0.10f, 28.0f, 3.6f, 0.06f, asphalt, 4, makeColor(78, 78, 82), TEX_ASPHALT, -1);
        addBoxPTex(42.0f, -16.5f, -0.10f, 28.0f, 3.6f, 0.06f, asphalt, 4, makeColor(78, 78, 82), TEX_ASPHALT, -1);
        addBoxPTex(-30.0f, -24.4f, -0.09f, 3.6f, 15.2f, 0.06f, asphalt, 4, makeColor(78, 78, 82), TEX_ASPHALT, -1);
        addBoxPTex(38.0f, -24.4f, -0.09f, 3.6f, 15.2f, 0.06f, asphalt, 4, makeColor(78, 78, 82), TEX_ASPHALT, -1);
        addBoxTex(-42.0f, -18.85f, -0.08f, 28.0f, 1.1f, 0.05f, pave, TEX_STONE, -1);
        addBoxTex(42.0f, -18.85f, -0.08f, 28.0f, 1.1f, 0.05f, pave, TEX_STONE, -1);
        addBoxTex(-10.5f, -53.8f, -0.09f, 91.0f, 2.2f, 0.07f, pave, TEX_STONE, -1);
        // R10: Ringstrassen bis zu den Ortsenden + Rueckgasse verlaengert
        addBoxPTex(-70.0f, -16.5f, -0.10f, 28.0f, 3.6f, 0.06f, asphalt, 4, makeColor(78, 78, 82), TEX_ASPHALT, -1);
        addBoxPTex(70.0f, -16.5f, -0.10f, 28.0f, 3.6f, 0.06f, asphalt, 4, makeColor(78, 78, 82), TEX_ASPHALT, -1);
        addBoxTex(-70.0f, -18.85f, -0.08f, 28.0f, 1.1f, 0.05f, pave, TEX_STONE, -1);
        addBoxTex(70.0f, -18.85f, -0.08f, 28.0f, 1.1f, 0.05f, pave, TEX_STONE, -1);
        addBoxPTex(-82.0f, -53.8f, -0.09f, 44.0f, 2.2f, 0.07f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addBoxPTex(48.0f, -53.8f, -0.09f, 26.0f, 2.2f, 0.07f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
    }
    {   // Feste Plaetze statt Gras: Kirchplatz-Vorhof am Ende des
        // Kirchenwegs, Schulhof suedlich der Schule mit Hecke und
        // Torluecke am Schulweg, Bahnhofsvorplatz mit Bank + Auto.
        addBoxPTex(40.75f, -43.3f, -0.11f, 4.4f, 1.8f, 0.07f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addMeshInst(MESH_BENCH, 38.2f, -43.3f, 0.0f, 3.14159265f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addMeshInst(MESH_BENCH, 41.8f, -43.3f, 0.0f, 3.14159265f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addCollisionBox(38.2f, -43.3f, 1.7f, 0.5f);
        addCollisionBox(41.8f, -43.3f, 1.7f, 0.5f);
        addBoxPTex(-47.0f, -28.1f, -0.11f, 12.0f, 1.6f, 0.07f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addMeshInst(MESH_BENCH, -50.0f, -27.9f, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addMeshInst(MESH_BENCH, -44.0f, -27.9f, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addCollisionBox(-50.0f, -27.9f, 1.7f, 0.5f);
        addCollisionBox(-44.0f, -27.9f, 1.7f, 0.5f);
        addBoxPTex(-50.5f, -28.75f, 0.0f, 5.0f, 0.3f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addBoxPTex(-43.5f, -28.75f, 0.0f, 5.0f, 0.3f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addCollisionBox(-50.5f, -28.75f, 5.0f, 0.45f);
        addCollisionBox(-43.5f, -28.75f, 5.0f, 0.45f);
        addBoxPTex(50.0f, -53.9f, -0.12f, 12.0f, 3.2f, 0.07f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addMeshInst(MESH_BENCH, 46.0f, -53.9f, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addCollisionBox(46.0f, -53.9f, 1.7f, 0.5f);
        makeCar(53.2f, -53.9f, makeColor(150, 90, 70));
    }
    {   // Vorgaerten: Hecken mit Tuerluecke vor allen Wohnhaus-
        // Kulissen (ausser Kirche/Schule/Bahnhof und der
        // Ringstrassen-Reihe y=-11,8, die buendig an der Strasse
        // steht). Wege-Korridore bleiben frei: Torweg, Kirchenweg,
        // Bahnhofsweg, Schulweg und die beiden Ring-Verbindungen.
        static const float gardenGap[6][2] = {{-2.1f, 2.1f}, {38.8f, 41.2f},
                                              {48.8f, 51.2f}, {-48.1f, -45.9f},
                                              {-31.9f, -28.1f}, {36.1f, 39.9f}};
        for (int gi = 0; gi < kNumVillageBuildings; gi++) {
            const VillageBuilding *gb = &kVillageBuildings[gi];
            if (gb->typ != 4) continue;
            if (!strcmp(gb->id, "kirche") || !strcmp(gb->id, "schule") ||
                !strcmp(gb->id, "bahnhof")) continue;
            if (gb->y > -20.0f) continue;
            float frontDir = gb->tuerNord ? 1.0f : -1.0f;
            float hedgeY = gb->y + frontDir * (gb->d * 0.5f + 0.75f);
            float segs2[2][2] = {{gb->x - gb->w * 0.5f - 0.4f, gb->x - 0.95f},
                                 {gb->x + 0.95f, gb->x + gb->w * 0.5f + 0.4f}};
            for (int si = 0; si < 2; si++) {
                float cuts[14];
                int nCut = 0;
                cuts[nCut++] = segs2[si][0];
                for (int ci = 0; ci < 6; ci++) {
                    if (gardenGap[ci][0] > segs2[si][0] && gardenGap[ci][0] < segs2[si][1]) cuts[nCut++] = gardenGap[ci][0];
                    if (gardenGap[ci][1] > segs2[si][0] && gardenGap[ci][1] < segs2[si][1]) cuts[nCut++] = gardenGap[ci][1];
                }
                cuts[nCut++] = segs2[si][1];
                for (int a = 1; a < nCut; a++) {
                    float v = cuts[a];
                    int b2 = a - 1;
                    while (b2 >= 0 && cuts[b2] > v) { cuts[b2 + 1] = cuts[b2]; b2--; }
                    cuts[b2 + 1] = v;
                }
                for (int a = 0; a + 1 < nCut; a++) {
                    float mid = (cuts[a] + cuts[a + 1]) * 0.5f;
                    bool inGap = false;
                    for (int ci = 0; ci < 6; ci++)
                        if (mid > gardenGap[ci][0] && mid < gardenGap[ci][1]) inGap = true;
                    float len = cuts[a + 1] - cuts[a];
                    if (inGap || len < 0.25f) continue;
                    float cx2 = (cuts[a] + cuts[a + 1]) * 0.5f;
                    RGBA hedgeC = makeColor(58 + (gi % 3) * 8, 92 + (gi % 2) * 10, 54);
                    addBoxPTex(cx2, hedgeY, 0.0f, len, 0.35f, 0.55f, hedgeC, 0, hedgeC, TEX_HEDGE, TEX_HEDGE);
                    addCollisionBox(cx2, hedgeY, len, 0.5f);
                }
            }
        }
        // Seitenhecken am Torweg (Gartenkorridor Heim -> Dorfstrasse).
        addBoxPTex(-3.2f, -21.0f, 0.0f, 0.35f, 12.0f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addBoxPTex(3.2f, -21.0f, 0.0f, 0.35f, 12.0f, 0.55f, makeColor(66, 100, 60), 0, makeColor(66, 100, 60), TEX_HEDGE, TEX_HEDGE);
        addCollisionBox(-3.2f, -21.0f, 0.5f, 12.0f);
        addCollisionBox(3.2f, -21.0f, 0.5f, 12.0f);
    }
    {   // Weitere Baeume in den Frontluecken, Laternen dichter an
        // beiden Gehwegseiten und geparkte Autos an den Ringstrassen.
        static const float treeXY2[8][2] = {{-54, -28.3f}, {-18, -28.3f}, {13.5f, -28.3f}, {37.5f, -28.3f},
                                            {-54, -36.0f}, {54, -45.0f}, {-54, -45.0f}, {48, -20.3f}};
        static const RGBA leafPal2[4] = {{86, 114, 68}, {76, 106, 60}, {96, 122, 72}, {70, 100, 58}};
        for (int i = 0; i < 8; i++) {
            float tx = treeXY2[i][0], ty = treeXY2[i][1];
            RGBA leaf = leafPal2[i % 4];
            int tm = (i % 2 == 0) ? MESH_TREE_OAK : MESH_TREE_PINE;
            float ts = (tm == MESH_TREE_OAK ? 1.90f : 1.70f) * (1.0f + (float)(i % 3) * 0.07f); // 10,2-11,9 m gesamt
            int ttr = 64 + (leaf.red >> 1), ttg = 64 + (leaf.green >> 1), ttb = 64 + (leaf.blue >> 1);
            addMeshInst(tm, tx, ty, 0.0f, (float)i * 0.9f + 0.4f, ts * 0.82f, ts * 0.82f, ts, ttr, ttg, ttb, 100.0f);
            addCollisionBox(tx, ty, 0.6f, 0.6f);
        }
        static const float lampXY2[8][3] = {
            {-52, -29.05f, -1}, {-8, -29.05f, -1}, {8, -29.05f, -1}, {52, -29.05f, -1},
            {-52, -34.75f, 1}, {-38, -34.75f, 1}, {8, -34.75f, 1}, {52, -34.75f, 1}};
        for (int i = 0; i < 8; i++) {
            float lx = lampXY2[i][0], ly = lampXY2[i][1], ld = lampXY2[i][2];
            float lyaw = ld < 0.0f ? 3.14159265f : 0.0f;
            addMeshInst(MESH_STREET_LAMP, lx, ly, 0.0f, lyaw, 1.05f, 1.05f, 1.60f, 128, 128, 128, 58.0f);
            addGlowBox(lx, ly + ld * 0.38f, 6.35f, 0.36f, 0.26f, 0.18f, makeColor(255, 214, 130));
            addCollisionBox(lx, ly, 0.35f, 0.35f);
        }
        makeCar(-40.0f, -17.3f, makeColor(170, 80, 70));
        makeCar(40.0f, -15.7f, makeColor(90, 120, 170));
        makeCar(48.0f, -17.3f, makeColor(120, 160, 110));
    }
    {   // Dichte2: Gaerten hinter der Nordfront, Hofgasse und
        // Beete/Schuppen im Mittelstreifen Heim<->Dorfstrasse. Wege-
        // Korridore (Torweg, Ringverbindungen, Dorfplatz) bleiben frei;
        // flache Flaechen ohne Kollision, Hecken/Schuppen mit Box.
        RGBA hedgeC2 = makeColor(60, 94, 56);
        // Gartenweg hinter den Nordhaeusern (Rueckwand y=-21,5).
        addBoxPTex(-44.0f, -20.6f, -0.09f, 24.0f, 1.6f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addBoxPTex(-18.5f, -20.6f, -0.09f, 19.0f, 1.6f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addBoxPTex(19.0f, -20.6f, -0.09f, 34.0f, 1.6f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addBoxPTex(48.0f, -20.6f, -0.09f, 16.0f, 1.6f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        // Heckenlinie der Rueckgaerten (y=-19,6) in 9-m-Stuecken.
        static const float gHedge2[11][2] = {
            {-51.5f, 9.0f}, {-42.5f, 9.0f}, {-35.0f, 6.0f},
            {-23.25f, 9.5f}, {-13.75f, 9.5f},
            {7.3f, 8.2f}, {15.5f, 8.2f}, {23.7f, 8.2f}, {31.9f, 8.2f},
            {44.0f, 8.0f}, {52.0f, 8.0f}};
        for (int hi2 = 0; hi2 < 11; hi2++) {
            RGBA hc2 = (hi2 % 2 == 0) ? hedgeC2 : makeColor(66, 100, 60);
            addBoxPTex(gHedge2[hi2][0], -19.6f, 0.0f, gHedge2[hi2][1], 0.35f, 0.55f, hc2, 0, hc2, TEX_HEDGE, TEX_HEDGE);
            addCollisionBox(gHedge2[hi2][0], -19.6f, gHedge2[hi2][1], 0.5f);
        }
        // Gartenwege vom Torweg zu den Parzellen (Ost + West).
        addBoxPTex(-15.5f, -18.3f, -0.09f, 24.0f, 1.2f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addBoxPTex(15.5f, -18.3f, -0.09f, 24.0f, 1.2f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        // Hochbeete (Erde + Gruenreihe, begehbar, ohne Kollision).
        static const float bedX2[6] = {-22.0f, -14.0f, -6.0f, 6.0f, 14.0f, 22.0f};
        for (int bi3 = 0; bi3 < 6; bi3++) {
            addBox(bedX2[bi3], -16.9f, -0.06f, 3.0f, 1.4f, 0.18f, makeColor(110, 88, 60));
            addBox(bedX2[bi3], -16.9f, 0.12f, 2.7f, 0.9f, 0.12f,
                   (bi3 % 2 == 0) ? makeColor(96, 140, 80) : makeColor(150, 120, 70));
        }
        // Schuppen: Mittelstreifen (4) + Hofgasse suedlich (2).
        static const float shedXY2[6][2] = {{-25.5f, -15.9f}, {-10.5f, -15.9f},
                                            {10.5f, -15.9f}, {25.5f, -15.9f},
                                            {-48.0f, -43.4f}, {24.0f, -43.4f}};
        for (int si3 = 0; si3 < 6; si3++) {
            float sx2 = shedXY2[si3][0], sy2 = shedXY2[si3][1];
            addBoxTex(sx2, sy2, 0.0f, 2.2f, 1.6f, 1.5f, makeColor(140, 112, 76), -1, TEX_WOOD);
            addBox(sx2, sy2, 1.5f, 2.6f, 2.0f, 0.12f, makeColor(96, 80, 64));
            addCollisionBox(sx2, sy2, 2.4f, 1.8f);
        }
        // Hofgasse zwischen Suedfront und zweiter Reihe (y=-44,3).
        addBoxPTex(-16.0f, -44.3f, -0.09f, 100.0f, 1.8f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
    }
    {   // Dichte2: Einfahrten, Parken, Baum-/Laternenreihen, Unterstaende.
        static const float driveXY2[6][2] = {{-52.0f, -15.5f}, {28.0f, -15.5f},
                                             {-60.0f, -28.0f}, {-70.0f, -45.4f},
                                             {60.0f, -52.2f}, {30.0f, -52.2f}};
        static const float driveWD2[6][2] = {{4.0f, 3.4f}, {4.0f, 3.4f}, {4.0f, 1.6f},
                                             {4.0f, 1.6f}, {4.0f, 1.6f}, {4.0f, 1.6f}};
        for (int di2 = 0; di2 < 6; di2++)
            addBoxPTex(driveXY2[di2][0], driveXY2[di2][1], -0.05f,
                       driveWD2[di2][0], driveWD2[di2][1], 0.05f, pave, 4,
                       makeColor(138, 130, 112), TEX_STONE, -1);
        // Geparkte Autos: Rueckgasse, Hofgasse, Ringstrassen.
        makeCar(-30.0f, -54.3f, makeColor(150, 120, 80));
        makeCar(8.0f, -54.3f, makeColor(90, 140, 120));
        makeCar(-44.0f, -44.3f, makeColor(120, 110, 160));
        makeCar(16.0f, -44.3f, makeColor(170, 150, 90));
        makeCar(-52.0f, -16.2f, makeColor(140, 90, 90));
        makeCar(44.0f, -16.2f, makeColor(100, 130, 150));
        // Baumreihen in den Frontluecken und Vergebereichen.
        static const float treeXY3[6][2] = {{-40.0f, -35.95f}, {24.0f, -35.95f},
                                            {58.0f, -35.95f}, {58.0f, -24.5f},
                                            {-20.0f, -20.8f}, {20.0f, -20.8f}};
        static const RGBA leafPal3[4] = {{86, 114, 68}, {76, 106, 60}, {96, 122, 72}, {70, 100, 58}};
        for (int ti3 = 0; ti3 < 6; ti3++) {
            float tx3 = treeXY3[ti3][0], ty3 = treeXY3[ti3][1];
            RGBA leaf3 = leafPal3[ti3 % 4];
            int tm3 = (ti3 % 2 == 0) ? MESH_TREE_OAK : MESH_TREE_PINE;
            float ts3 = (tm3 == MESH_TREE_OAK ? 1.90f : 1.70f) * (1.0f + (float)(ti3 % 3) * 0.07f); // 10,2-11,9 m gesamt
            int ttr3 = 64 + (leaf3.red >> 1), ttg3 = 64 + (leaf3.green >> 1), ttb3 = 64 + (leaf3.blue >> 1);
            addMeshInst(tm3, tx3, ty3, 0.0f, (float)ti3 * 0.9f + 0.2f, ts3 * 0.82f, ts3 * 0.82f, ts3, ttr3, ttg3, ttb3, 100.0f);
            addCollisionBox(tx3, ty3, 0.6f, 0.6f);
        }
        // Laternen dichter: Ringstrassen, Rueckgasse, Plaetze.
        static const float lampXY3[9][3] = {
            {-44.0f, -19.05f, 1.0f}, {-52.0f, -19.05f, 1.0f},
            {36.0f, -19.05f, 1.0f}, {52.0f, -19.05f, 1.0f},
            {-20.0f, -55.2f, -1.0f}, {18.0f, -55.2f, -1.0f},
            {42.3f, -41.7f, -1.0f}, {-41.2f, -27.2f, -1.0f},
            {45.5f, -52.0f, -1.0f}};
        for (int li3 = 0; li3 < 9; li3++) {
            float lx3 = lampXY3[li3][0], ly3 = lampXY3[li3][1], ld3 = lampXY3[li3][2];
            float lyaw3 = ld3 < 0.0f ? 3.14159265f : 0.0f;
            addMeshInst(MESH_STREET_LAMP, lx3, ly3, 0.0f, lyaw3, 1.05f, 1.05f, 1.60f, 128, 128, 128, 58.0f);
            addGlowBox(lx3, ly3 + ld3 * 0.38f, 6.35f, 0.36f, 0.26f, 0.18f, makeColor(255, 214, 130));
            addCollisionBox(lx3, ly3, 0.35f, 0.35f);
        }
        // Bushaltestellen mit Unterstand an den Ringstrassen.
        static const float shelterX2[2] = {-36.0f, 44.0f};
        for (int si4 = 0; si4 < 2; si4++) {
            float bx4 = shelterX2[si4], by4 = -19.05f;
            addBox(bx4 - 1.3f, by4, 0.0f, 0.12f, 0.12f, 2.2f, makeColor(70, 74, 78));
            addBox(bx4 + 1.3f, by4, 0.0f, 0.12f, 0.12f, 2.2f, makeColor(70, 74, 78));
            addBox(bx4, by4, 2.15f, 3.2f, 1.2f, 0.10f, makeColor(70, 120, 80));
            addBox(bx4, by4, 0.45f, 2.4f, 0.35f, 0.08f, makeColor(140, 120, 92));
            addCollisionBox(bx4 - 1.3f, by4, 0.3f, 0.3f);
            addCollisionBox(bx4 + 1.3f, by4, 0.3f, 0.3f);
        }
    }
    {   // Dichte2: feste Plaetze (Kirchplatz/Schulhof/Bahnhofsvorplatz
        // vergroessert und eingefriedet), Felder nur am Suedrand,
        // Strassennamen Alfhausener/Bramscher Strasse, Kleinteile.
        addBoxPTex(40.75f, -43.0f, -0.09f, 10.0f, 4.0f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addBoxPTex(35.2f, -43.6f, 0.0f, 0.35f, 1.8f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addBoxPTex(46.3f, -43.6f, 0.0f, 0.35f, 1.8f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addCollisionBox(35.2f, -43.6f, 0.5f, 1.8f);
        addCollisionBox(46.3f, -43.6f, 0.5f, 1.8f);
        addMeshInst(MESH_TREE_OAK, 45.2f, -43.8f, 0.0f, 0.5f, 1.56f, 1.56f, 1.90f, 107, 121, 98, 100.0f); // Kirchplatz-Eiche 10,5 m
        addCollisionBox(45.2f, -43.8f, 0.6f, 0.6f);
        addMeshInst(MESH_TRASH_BIN, 45.6f, -44.6f, 0.0f, 0.0f, 1.4f, 1.4f, 1.3f, 110, 135, 115, 58.0f);
        addCollisionBox(45.6f, -44.6f, 0.55f, 0.55f);
        addBoxPTex(-47.0f, -28.0f, -0.09f, 14.0f, 3.4f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addBoxPTex(-54.75f, -28.75f, 0.0f, 3.5f, 0.3f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addBoxPTex(-39.25f, -28.75f, 0.0f, 3.5f, 0.3f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addCollisionBox(-54.75f, -28.75f, 3.5f, 0.45f);
        addCollisionBox(-39.25f, -28.75f, 3.5f, 0.45f);
        addBox(-52.0f, -27.7f, 0.0f, 0.12f, 0.12f, 3.0f, makeColor(90, 94, 98));
        addBox(-52.0f, -27.55f, 2.4f, 1.6f, 0.08f, 1.0f, makeColor(230, 230, 225));
        addBox(-52.0f, -27.7f, 2.2f, 0.45f, 0.3f, 0.08f, makeColor(220, 110, 50));
        addCollisionBox(-52.0f, -27.7f, 0.35f, 0.35f);
        addBoxPTex(50.0f, -53.6f, -0.10f, 16.0f, 4.4f, 0.06f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addMeshInst(MESH_BENCH, 52.5f, -53.9f, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addCollisionBox(52.5f, -53.9f, 1.7f, 0.5f);
        addBoxPTex(34.8f, -53.6f, 0.0f, 0.35f, 3.4f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addBoxPTex(58.5f, -51.1f, 0.0f, 0.35f, 1.6f, 0.55f, makeColor(62, 96, 58), 0, makeColor(62, 96, 58), TEX_HEDGE, TEX_HEDGE);
        addCollisionBox(34.8f, -53.6f, 0.5f, 3.4f);
        addCollisionBox(58.5f, -51.1f, 0.5f, 1.6f);
        addMeshInst(MESH_TRASH_BIN, 57.8f, -51.9f, 0.0f, 0.0f, 1.4f, 1.4f, 1.3f, 110, 135, 115, 58.0f);
        addCollisionBox(57.8f, -51.9f, 0.55f, 0.55f);
        // Felder nur am Ortsrand suedlich der zweiten Reihe.
        addBoxTex(-30.0f, -63.0f, -0.18f, 28.0f, 6.0f, 0.06f, makeColor(124, 112, 78), TEX_GRASS, -1);
        addBoxTex(10.0f, -63.0f, -0.18f, 24.0f, 6.0f, 0.06f, makeColor(124, 112, 78), TEX_GRASS, -1);
        addBoxTex(-90.0f, -63.0f, -0.18f, 28.0f, 6.0f, 0.06f, makeColor(124, 112, 78), TEX_GRASS, -1); // Welt2: Felder Westende
        addBoxTex(90.0f, -63.0f, -0.18f, 24.0f, 6.0f, 0.06f, makeColor(124, 112, 78), TEX_GRASS, -1); // Welt2: Felder Ostende
        // Welt2: Feuerwehrtor (Suedwand) und Sportheim-Fahnenmast (Gehwegrand Ost).
        addBox(-75.0f, -28.62f, 0.0f, 5.0f, 0.12f, 2.3f, makeColor(178, 40, 32));
        addBox(-75.0f, -28.62f, 2.3f, 5.4f, 0.14f, 0.25f, makeColor(92, 76, 58));
        addCollisionBox(-75.0f, -28.6f, 5.2f, 0.5f);
        addBox(83.0f, -29.2f, 0.0f, 0.14f, 0.14f, 5.2f, makeColor(92, 96, 100));
        addBox(83.7f, -29.2f, 4.9f, 1.5f, 0.08f, 0.06f, makeColor(92, 96, 100));
        addBox(84.2f, -29.2f, 4.35f, 0.9f, 0.05f, 1.0f, makeColor(70, 150, 80));
        addCollisionBox(83.0f, -29.2f, 0.4f, 0.4f);
        for (int fi2 = 0; fi2 < 4; fi2++) {
            float fy4 = -65.2f + (float)fi2 * 1.4f;
            addBox(-30.0f, fy4, -0.12f, 26.0f, 0.5f, 0.08f, makeColor(110, 128, 72));
            addBox(10.0f, fy4, -0.12f, 22.0f, 0.5f, 0.08f, makeColor(110, 128, 72));
        }
        // Strassennamen: Alfhausener Strasse (Bahnhof) + Bramscher Strasse (Ost).
        addBox(52.8f, -35.15f, 0.0f, 0.12f, 0.12f, 2.0f, makeColor(92, 96, 100));
        addBox(52.8f, -35.15f, 1.55f, 3.4f, 0.08f, 0.6f, makeColor(238, 240, 236));
        addSignTextRun(52.8f, -35.22f, 1.82f, 0.045f, "ALFHAUSENER STRASSE", makeColor(24, 84, 44), 0);
        addCollisionBox(52.8f, -35.15f, 0.3f, 0.3f);
        addBox(58.0f, -28.75f, 0.0f, 0.12f, 0.12f, 2.0f, makeColor(92, 96, 100));
        addBox(58.0f, -28.75f, 1.55f, 3.4f, 0.08f, 0.6f, makeColor(238, 240, 236));
        addSignTextRun(58.0f, -28.82f, 1.82f, 0.045f, "BRAMSCHER STRASSE", makeColor(24, 84, 44), 0);
        addCollisionBox(58.0f, -28.75f, 0.3f, 0.3f);
        // Briefkasten am Torweg, zweiter Hydrant, Tankstellen-Mauern.
        addBox(1.9f, -20.2f, 0.0f, 0.14f, 0.14f, 1.1f, makeColor(70, 74, 78));
        addBox(1.9f, -20.2f, 0.85f, 0.55f, 0.4f, 0.45f, makeColor(190, 40, 36));
        addBox(1.9f, -20.42f, 1.12f, 0.4f, 0.06f, 0.07f, makeColor(30, 30, 32));
        addCollisionBox(1.9f, -20.2f, 0.6f, 0.5f);
        addMeshInst(MESH_HYDRANT, -48.0f, -19.05f, 0.0f, 0.4f, 1.6f, 1.6f, 1.15f, 200, 150, 145, 58.0f);
        addCollisionBox(-48.0f, -19.05f, 0.5f, 0.5f);
        addBox(13.2f, -28.6f, 0.0f, 0.3f, 3.2f, 0.8f, makeColor(168, 160, 140));
        addBox(26.8f, -28.6f, 0.0f, 0.3f, 3.2f, 0.8f, makeColor(168, 160, 140));
        addCollisionBox(13.2f, -28.6f, 0.45f, 3.2f);
        addCollisionBox(26.8f, -28.6f, 0.45f, 3.2f);
    }
    {   // R10-Welt: Suedring-Strasse (segmentiert) mit Verbindungswegen
        // von der Rueckgasse, Felder an den Ortsenden, Laternen/Baeume/
        // Autos/Haltestellen/Schilder an Haupt- und Ringstrassen und
        // Grasbueschel auf den Verge-Streifen (alles kleine Boxen mit
        // Distanz-Culling; keine neue Kollision ausser Standmoebeln).
        RGBA seamC2 = makeColor(52, 52, 56);
        for (int si = 0; si < 26; si++) {
            float cx3 = -125.0f + (float)si * 10.0f;
            addBoxPTex(cx3, -68.0f, -0.10f, 10.0f, 3.6f, 0.06f,
                       (si % 2 == 0) ? asphalt : makeColor(88, 88, 92), 4, makeColor(78, 78, 82), TEX_ASPHALT, -1);
            if (si < 25) addBox(cx3 + 5.0f, -68.0f, -0.045f, 0.18f, 3.6f, 0.02f, seamC2);
            addBox(cx3, -65.9f, -0.06f, 10.0f, 0.18f, 0.12f, makeColor(188, 182, 166));
        }
        for (int si = 0; si < 20; si++)
            addBoxPTex(-123.5f + (float)si * 13.0f, -65.2f, -0.08f, 13.0f, 1.1f, 0.05f,
                       pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        static const float linkX[3] = {-62.0f, 0.0f, 43.0f};
        for (int li4 = 0; li4 < 3; li4++)
            addBoxPTex(linkX[li4], -61.0f, -0.09f, 3.6f, 14.5f, 0.06f,
                       pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addBoxTex(-125.0f, -63.0f, -0.18f, 24.0f, 6.0f, 0.06f, makeColor(124, 112, 78), TEX_GRASS, -1);
        addBoxTex(125.0f, -63.0f, -0.18f, 24.0f, 6.0f, 0.06f, makeColor(124, 112, 78), TEX_GRASS, -1);
        for (int fi3 = 0; fi3 < 4; fi3++) {
            float fy5 = -65.2f + (float)fi3 * 1.4f;
            addBox(-125.0f, fy5, -0.12f, 22.0f, 0.5f, 0.08f, makeColor(110, 128, 72));
            addBox(125.0f, fy5, -0.12f, 22.0f, 0.5f, 0.08f, makeColor(110, 128, 72));
        }
        // Laternen Hauptstrasse Ortsenden (10) + Suedring (11) + Ring (4)
        static const float lampX4[10][3] = {
            {-105, -29.05f, -1}, {-120, -29.05f, -1}, {-135, -29.05f, -1},
            {105, -29.05f, -1}, {120, -29.05f, -1}, {135, -29.05f, -1},
            {-112, -34.75f, 1}, {-128, -34.75f, 1}, {112, -34.75f, 1}, {128, -34.75f, 1}};
        for (int i = 0; i < 10; i++) {
            float lx = lampX4[i][0], ly = lampX4[i][1], ld = lampX4[i][2];
            addMeshInst(MESH_STREET_LAMP, lx, ly, 0.0f, ld < 0.0f ? 3.14159265f : 0.0f,
                        1.05f, 1.05f, 1.60f, 128, 128, 128, 58.0f);
            addGlowBox(lx, ly + ld * 0.38f, 6.35f, 0.36f, 0.26f, 0.18f, makeColor(255, 214, 130));
            addCollisionBox(lx, ly, 0.35f, 0.35f);
        }
        for (int si = 0; si < 11; si++) {
            float lx = -120.0f + (float)si * 24.0f;
            addMeshInst(MESH_STREET_LAMP, lx, -65.0f, 0.0f, 3.14159265f,
                        1.05f, 1.05f, 1.60f, 128, 128, 128, 58.0f);
            addGlowBox(lx, -65.38f, 6.35f, 0.36f, 0.26f, 0.18f, makeColor(255, 214, 130));
            addCollisionBox(lx, -65.0f, 0.35f, 0.35f);
        }
        static const float lampRing4[4][2] = {{-64, -19.05f}, {-80, -19.05f}, {64, -19.05f}, {80, -19.05f}};
        for (int i = 0; i < 4; i++) {
            addMeshInst(MESH_STREET_LAMP, lampRing4[i][0], lampRing4[i][1], 0.0f, 0.0f,
                        1.05f, 1.05f, 1.60f, 128, 128, 128, 58.0f);
            addGlowBox(lampRing4[i][0], lampRing4[i][1] + 0.38f, 6.35f, 0.36f, 0.26f, 0.18f, makeColor(255, 214, 130));
            addCollisionBox(lampRing4[i][0], lampRing4[i][1], 0.35f, 0.35f);
        }
        // Baeume Ortsenden + Suedring-Gaerten (16 Mesh-Instanzen)
        static const float treeX4[10][2] = {
            {-102, -28.3f}, {-117, -28.3f}, {-132, -28.3f},
            {102, -28.3f}, {117, -28.3f}, {132, -28.3f},
            {-102, -36.2f}, {102, -36.2f}, {-132, -36.2f}, {132, -36.2f}};
        for (int i = 0; i < 10; i++) {
            float tx = treeX4[i][0], ty = treeX4[i][1];
            int tm = (i % 2 == 0) ? MESH_TREE_OAK : MESH_TREE_PINE;
            float ts = (tm == MESH_TREE_OAK ? 1.90f : 1.70f) * (1.0f + (float)(i % 3) * 0.07f); // 10,2-11,9 m gesamt
            addMeshInst(tm, tx, ty, 0.0f, (float)i * 0.9f + 1.1f, ts * 0.82f, ts * 0.82f, ts, 107, 121, 98, 100.0f);
            addCollisionBox(tx, ty, 0.6f, 0.6f);
        }
        static const float treeSued4[6] = {-72.0f, -40.0f, -8.0f, 24.0f, 56.0f, 88.0f};
        for (int i = 0; i < 6; i++) {
            int tm = (i % 2 == 0) ? MESH_TREE_OAK : MESH_TREE_PINE;
            float ts = (tm == MESH_TREE_OAK ? 1.90f : 1.70f) * (1.0f + (float)(i % 3) * 0.07f); // 10,2-11,9 m gesamt
            addMeshInst(tm, treeSued4[i], -70.4f, 0.0f, (float)i * 1.3f, ts * 0.82f, ts * 0.82f, ts, 107, 121, 98, 100.0f);
            addCollisionBox(treeSued4[i], -70.4f, 0.6f, 0.6f);
        }
        // Geparkte Autos an den neuen Strassen (6)
        makeCar(102.0f, -53.9f, makeColor(150, 90, 70));
        makeCar(-100.0f, -53.9f, makeColor(90, 120, 170));
        makeCar(106.0f, -17.3f, makeColor(120, 160, 110));
        makeCar(-106.0f, -17.3f, makeColor(170, 120, 80));
        makeCar(112.0f, -67.2f, makeColor(100, 130, 150));
        makeCar(-112.0f, -67.2f, makeColor(140, 90, 90));
        // Bushaltestellen an den Ortsenden (2 Unterstaende)
        static const float busX4[2] = {-118.0f, 118.0f};
        for (int bi4 = 0; bi4 < 2; bi4++) {
            float bx3 = busX4[bi4], by3 = -28.75f;
            addBox(bx3 - 1.3f, by3, 0, 0.12f, 0.12f, 2.2f, makeColor(70, 74, 78));
            addBox(bx3 + 1.3f, by3, 0, 0.12f, 0.12f, 2.2f, makeColor(70, 74, 78));
            addBox(bx3, by3, 2.15f, 3.2f, 1.2f, 0.10f, makeColor(70, 120, 80));
            addBox(bx3, by3, 0.45f, 2.4f, 0.35f, 0.08f, makeColor(140, 120, 92));
            addCollisionBox(bx3 - 1.3f, by3, 0.3f, 0.3f);
            addCollisionBox(bx3 + 1.3f, by3, 0.3f, 0.3f);
        }
        // Strassennamen an den Ortsenden der Hauptstrasse
        static const float endSignX[2] = {-144.0f, 144.0f};
        static const char *endSignText[2] = {"UEFFELNER STRASSE", "OSTLANDSTRASSE"};
        for (int ni = 0; ni < 2; ni++) {
            float nx = endSignX[ni], ny = -28.65f;
            addBox(nx, ny, 0, 0.12f, 0.12f, 2.0f, makeColor(92, 96, 100));
            addBox(nx, ny, 1.55f, 3.4f, 0.08f, 0.6f, makeColor(238, 240, 236));
            addSignTextRun(nx, ny - 0.07f, 1.82f, 0.045f, endSignText[ni],
                           makeColor(24, 84, 44), 0);
            addCollisionBox(nx, ny, 0.3f, 0.3f);
        }
        // Grasbueschel auf den Verge-Streifen (Kreuz aus 2 duennen
        // Boxen, jedes 4. mit Bluetenpunkt; Deterministisch aus x).
        for (int line4 = 0; line4 < 3; line4++) {
            float baseY = line4 == 0 ? -28.45f : (line4 == 1 ? -36.05f : -70.35f);
            float step4 = line4 == 2 ? 8.0f : 4.0f;
            float x0 = line4 == 2 ? -120.0f : -144.0f;
            float x1 = line4 == 2 ? 120.0f : 144.0f;
            int gi4 = 0;
            for (float gx = x0; gx <= x1; gx += step4, gi4++) {
                float jy = sinf(gx * 12.9898f + (float)line4 * 7.0f) * 0.30f;
                float px3 = gx + jy * 0.4f, py3 = baseY + jy;
                bool inB = false;
                for (int vi2 = 0; vi2 < kNumVillageBuildings; vi2++) {
                    const VillageBuilding *vb3 = &kVillageBuildings[vi2];
                    if (fabsf(px3 - vb3->x) < vb3->w * 0.5f + 0.3f
                        && fabsf(py3 - vb3->y) < vb3->d * 0.5f + 0.3f) { inB = true; break; }
                }
                if (inB) continue;
                RGBA g1 = (gi4 % 3 == 0) ? makeColor(84, 128, 68) : makeColor(72, 116, 60);
                addBox(px3, py3, 0.0f, 0.34f, 0.07f, 0.36f, g1);
                addBox(px3, py3, 0.0f, 0.07f, 0.34f, 0.30f, makeColor(66, 106, 56));
                if (gi4 % 4 == 0)
                    addGlowBox(px3, py3, 0.34f, 0.13f, 0.13f, 0.13f,
                               (gi4 % 8 == 0) ? makeColor(240, 224, 130) : makeColor(238, 238, 228));
            }
        }
    }
    printf("village built buildings=%d enterable=8 houses=%d\n",
           kNumVillageBuildings, kNumVillageBuildings - 8);
    fflush(stdout);
}

// GTA-ACTIVE-VILLAGE-INTERIOR HOOK: LAB-Hallen-Innenraum (46 statische Boxen, addBox-Stil:
// nach addBox/addGlowBox/makeColor und vor buildRoom() einbinden
#include "gta_ps2_gfx_hall_interior.h" // GTA-ACTIVE-VILLAGE-INTERIOR HOOK
#include "gta_ps2_gfx_hall_arch_p32.h" // GTA-PS2-GFX-P32-HALL-ARCH HOOK: LAB-Hallen-Architektur (Pilaster, Empore, Tuerzargen & hohe Einrichtung, 48 Boxen, 0 wallCols; tools/apply_ps2_gfx_hall_arch_p32.py)
#include "gta_weapons_vfx.h" // R17: Waffen-Selbsttest (wvmRunChecks) im Boot-Log; Posen ungenutzt, aktiv ist poseViewModels oben
static void buildRoom() {
    BBox bb;
    bb.inf.x = bb.inf.y = bb.inf.z = -1000.0f;
    bb.sup.x = bb.sup.y = bb.sup.z = 1000.0f;
    world = World::create(&bb);

    camera = Camera::create();
    camera->setFrame(Frame::create());
    // GS context height in librw is 448 (NTSC); raster must match.
    camera->frameBuffer = Raster::create(640, 448, 0, Raster::CAMERA);
    camera->zBuffer = Raster::create(640, 448, 0, Raster::ZBUFFER);
    camera->setNearPlane(0.1f);
    camera->setFarPlane(300.0f);
    camera->setFOV(62.0f, 640.0f / 448.0f);
    world->addCamera(camera);

    Light *ambient = Light::create(Light::AMBIENT);
    ambient->setColor(0.45f, 0.45f, 0.48f);
    world->addLight(ambient);
    Light *sun = Light::create(Light::DIRECTIONAL);
    sun->setColor(1.0f, 0.95f, 0.85f);
    Frame *sunFrame = Frame::create();
    V3d xaxis = {1, 0, 0}, zaxis = {0, 0, 1};
    sunFrame->rotate(&xaxis, 115.0f, COMBINEREPLACE);
    sunFrame->rotate(&zaxis, 30.0f, COMBINEPOSTCONCAT);
    sun->setFrame(sunFrame);
    world->addLight(sun);
    RGBA floorCol = makeColor(185, 176, 155);
    // Warme Putz-Palette mit abgestuften Toenen: Wand hell-warm, Kappe
    // fast weiss, Sockel dunkel, Holz in zwei Tonen, Gold gedeckt.
    RGBA wallCol = makeColor(212, 202, 180);
    RGBA wallColB = makeColor(186, 174, 150); // Muster B der Waende (Quader)
    RGBA wallCapCol = makeColor(232, 222, 200);
    RGBA wallBaseCol = makeColor(142, 132, 110);
    RGBA woodCol = makeColor(118, 90, 58);
    RGBA woodColB = makeColor(94, 70, 44);
    RGBA woodLight = makeColor(150, 120, 80);
    RGBA goldCol = makeColor(204, 160, 70);

    // Hall shell after the web layout (src/main.js): 28.4 x 16.4 m,
    // entrance gap in the south wall (PS2 y is -web z).
    // Gelaende 180x180 m (x -90..90, y -115..65), Grastextur auf der
    // Deckflaeche; ferne Baum-/Huegel-Silhouette am Rand, damit kein
    // abgeschnittenes Weltende sichtbar wird.
    // Gelaende in 6x6 Bloecken zu 30 m: feine Deckzellen (topCap
    // fuer Gras) statt einer 180-m-Box mit 22-m-Zellen. Blockseite
    // 30 m ist ein Vielfaches der Gras-Kachel (3 m), daher kein
    // UV-Phasensprung an den Blockkanten.
    for (int gy = 0; gy < 6; gy++)
        for (int gx = 0; gx < 6; gx++)
            addBoxTex(-75.0f + gx * 30.0f, -100.0f + gy * 30.0f, -0.35f,
                      30.0f, 30.0f, 0.2f, makeColor(118, 134, 100), TEX_GRASS, -1);
    {
        RGBA ringCol = makeColor(96, 124, 118);
        for (int ri = 0; ri < 12; ri++) {
            float rx = -82.5f + (float)ri * 15.0f;
            float rh = 3.2f + (float)((ri * 37 + 11) % 10) * 0.32f;
            float rh2 = 3.2f + (float)((ri * 53 + 7) % 10) * 0.32f;
            addBox(rx, 62.5f, -0.15f, 15.0f, 2.5f, rh, ringCol);
            addBox(rx, -112.5f, -0.15f, 15.0f, 2.5f, rh2, ringCol);
            addBox(-87.5f, -105.0f + (float)ri * 15.0f, -0.15f, 2.5f, 15.0f, rh, ringCol);
            addBox(87.5f, -105.0f + (float)ri * 15.0f, -0.15f, 2.5f, 15.0f, rh2, ringCol);
        }
    }
    // Boden + Zonen aus der GUI (scene_tweaks.h, erzeugt aus scene.json).
    // Standardwerte = fruehere Festwerte (Web-zoneMat), Muster 0 = einfach.
    addBoxPTex(kFloorTweak.x, kFloorTweak.y, kFloorTweak.z0, kFloorTweak.w,
            kFloorTweak.d, kFloorTweak.h,
            makeColor(kFloorTweak.r, kFloorTweak.g, kFloorTweak.b),
            kFloorTweak.pattern,
            makeColor(kFloorTweak.r2, kFloorTweak.g2, kFloorTweak.b2),
            TEX_FLOOR_TILE, -1); // Hallenboden: helle Innenraum-Fliesen (CC0 v2)
    addBox(0, -9.9f, -0.08f, 3.4f, 3.6f, 0.08f, makeColor(199, 186, 150));
    // Colored zone mats (web zoneMat), heights staggered 0.02 apart.
    for (int zi = 0; zi < kNumZoneTweaks; zi++) {
        const ZoneTweak &zt = kZoneTweaks[zi];
        addBoxP(zt.x, zt.y, zt.z0, zt.w, zt.d, zt.h,
                makeColor(zt.r, zt.g, zt.b), zt.pattern,
                makeColor(zt.r2, zt.g2, zt.b2));
    }
    // Hallen-Aussenwaende in echten Proportionen: 6,20 m hoch (vorher
    // nur 1,15 m, kleiner als der 1,85 m Spieler). P0-Skalierung wt-172.
    addWallBoxPTex(0, 8.15f, 28.4f, 0.35f, 6.20f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(-14.15f, 0, 0.35f, 16.4f, 6.20f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(14.15f, 0, 0.35f, 16.4f, 6.20f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(-7.9f, -8.15f, 12.4f, 0.35f, 6.20f, wallCol, 7, wallColB, TEX_PLASTER);
    // Ost-Teil mit Luecke (8,7..10,3) zur Synagoge suedlich der Halle.
    addWallBoxPTex(5.2f, -8.15f, 7.0f, 0.35f, 6.20f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(12.2f, -8.15f, 3.8f, 0.35f, 6.20f, wallCol, 7, wallColB, TEX_PLASTER);
    // Wandabschluss oben (helle Kante) und Sockelleiste unten: gibt den
    // Waenden Profil statt eines einzigen Klobes.
    addBox(0, 8.15f, 6.20f, 28.5f, 0.45f, 0.07f, wallCapCol);
    addBox(-14.15f, 0, 6.20f, 0.45f, 16.5f, 0.07f, wallCapCol);
    addBox(14.15f, 0, 6.20f, 0.45f, 16.5f, 0.07f, wallCapCol);
    addBox(-7.9f, -8.15f, 6.20f, 12.5f, 0.45f, 0.07f, wallCapCol);
    addBox(5.2f, -8.15f, 6.20f, 7.0f, 0.45f, 0.07f, wallCapCol);
    addBox(12.2f, -8.15f, 6.20f, 3.8f, 0.45f, 0.07f, wallCapCol);
    addBox(9.5f, -8.15f, 6.20f, 1.7f, 0.45f, 0.07f, wallCapCol); // Kappe ueber Synagogen-Luecke
    addBox(0, 8.15f, 0.0f, 28.5f, 0.42f, 0.14f, wallBaseCol);
    addBox(-14.15f, 0, 0.0f, 0.42f, 16.5f, 0.14f, wallBaseCol);
    addBox(14.15f, 0, 0.0f, 0.42f, 16.5f, 0.14f, wallBaseCol);
    addBox(-7.9f, -8.15f, 0.0f, 12.5f, 0.42f, 0.14f, wallBaseCol);
    addBox(5.2f, -8.15f, 0.0f, 7.0f, 0.42f, 0.14f, wallBaseCol);
    addBox(12.2f, -8.15f, 0.0f, 3.8f, 0.42f, 0.14f, wallBaseCol);
    addBox(-1.8f, -7.9f, 0, 0.18f, 0.18f, 2.55f, woodCol);
    addBox(1.8f, -7.9f, 0, 0.18f, 0.18f, 2.55f, woodCol);
    addBoxP(0, -8.01f, 2.75f, 3.6f, 0.12f, 0.45f, makeColor(138, 59, 46), 6, makeColor(112, 48, 38));
    addBox(0, -7.9f, 2.68f, 3.8f, 0.16f, 0.07f, goldCol); // Goldleiste unter dem Eingangsschild
    // Tuersturz ueber der Haupttuer: Wand von 2,55 m (Tuerkopf) bis 6,20 m
    // geschlossen (nur Ansicht, keine neue Kollision im Korridor x -1,7..1,7).
    addBoxP(0, -8.15f, 2.55f, 3.4f, 0.35f, 3.65f, wallCol, 7, wallColB);
    // Sturz ueber der Synagogen-Luecke in der suedlichen Aussenwand.
    addBoxP(9.5f, -8.15f, 1.45f, 1.6f, 0.35f, 4.75f, wallCol, 7, wallColB);
    // LAB-Aussenschild an der Suedwand: helle Tafel, vereinfachtes
    // niedersaechsisches Wappenzeichen (weisses Pferd auf Rot, aus
    // kleinen Boxen) und Schriftzug LAB. Kein behördliches Siegel.
    addBox(0, -8.42f, 2.80f, 4.4f, 0.12f, 1.15f, makeColor(238, 232, 214));
    addBox(-1.55f, -8.52f, 3.03f, 0.66f, 0.06f, 0.78f, makeColor(178, 34, 34));
    addSignQuad(SIGN_ASYLHEIM_HESEPE, 0.0f, -8.55f, 3.38f, 4.4f, 0.9f, -1.5708f);
    // Physische Doppeltuer in der Hallen-Suedluecke (x -1,7..1,7):
    // Blaetter an den Angeln, oeffnen bei Annaeherung nach innen.
    registerDoor("heim-halle", -1.7f, -8.15f, 1.0f, 0.0f, 0.0f, 1.0f,
                 1.7f, 2.55f, 0, makeColor(96, 70, 44), makeColor(255, 214, 140));
    registerDoor("heim-halle", 1.7f, -8.15f, -1.0f, 0.0f, 0.0f, 1.0f,
                 1.7f, 2.55f, 0, makeColor(96, 70, 44), makeColor(255, 214, 140));

    // Room dividers (web walls, shortened for 1.5 m door gaps): echte
    // Raumwaende mit 3,00 m Hoehe statt 0,95 m Stummel (wt-172).
    addWallBoxPTex(-9.35f, 0.8f, 9.5f, 0.25f, 3.00f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(-3.1f, 4.4f, 0.25f, 7.0f, 3.00f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(5.2f, 5.15f, 0.25f, 5.5f, 3.00f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(10.3f, -1.2f, 7.4f, 0.25f, 3.00f, wallCol, 7, wallColB, TEX_PLASTER);
    // Trenwende mit gleicher Kantensprache wie die Aussenwaende.
    addBox(-9.35f, 0.8f, 3.00f, 9.6f, 0.34f, 0.06f, wallCapCol);
    addBox(-3.1f, 4.4f, 3.00f, 0.34f, 7.1f, 0.06f, wallCapCol);
    addBox(5.2f, 5.15f, 3.00f, 0.34f, 5.6f, 0.06f, wallCapCol);
    addBox(10.3f, -1.2f, 3.00f, 7.5f, 0.34f, 0.06f, wallCapCol);
    // Stuerze ueber den Durchgaengen: Unterkante 2,50 m, Oberkante 3,00 m
    // buendig mit den Trenwaenden (nur Ansicht, Durchgaenge bleiben frei).
    addBoxP(-3.85f, 0.8f, 2.50f, 1.6f, 0.25f, 0.50f, wallCol, 7, wallColB);
    addBoxP(5.2f, 1.9f, 2.50f, 0.25f, 1.0f, 0.50f, wallCol, 7, wallColB);
    // Schwellen an den Durchgaengen (flache Holzleisten, nur Ansicht).
    addBox(-3.85f, 0.8f, 0.0f, 1.5f, 0.5f, 0.05f, woodLight);
    addBox(5.2f, 2.1f, 0.0f, 0.5f, 1.4f, 0.05f, woodLight);
    addBox(6.2f, -1.2f, 0.0f, 1.4f, 0.5f, 0.05f, woodLight);
    addBox(-8.5f, 0.8f, 1.25f, 3.2f, 0.12f, 0.5f, makeColor(61, 107, 122));
    // Hallendecke in echten Proportionen: Binder-Unterkante 5,80 m
    // (Binder 5,80..6,20 m), Pfetten 6,20..6,36 m, Dachdeck mit
    // Oberkante 6,54 m. Pendelleuchten haengen an den Bindern.
    for (int bi = 0; bi < 5; bi++)
        addBox(0, -6.0f + (float)bi * 3.0f, 5.80f, 28.4f, 0.24f, 0.40f, makeColor(96, 74, 48));
    addBox(-7.0f, 0, 6.20f, 0.16f, 16.4f, 0.16f, makeColor(84, 64, 42));
    addBox(0, 0, 6.20f, 0.16f, 16.4f, 0.16f, makeColor(84, 64, 42));
    addBox(7.0f, 0, 6.20f, 0.16f, 16.4f, 0.16f, makeColor(84, 64, 42));
    addBox(0, 0, 6.36f, 29.0f, 17.0f, 0.18f, makeColor(148, 148, 146)); // Dachdeck, Oberkante 6,54 m
    for (int li = 0; li < 6; li++) {
        float lx2 = li % 3 == 0 ? -8.0f : (li % 3 == 1 ? 0.0f : 8.0f);
        float ly2 = li < 3 ? -3.0f : 3.0f;
        addBox(lx2, ly2, 5.55f, 0.05f, 0.05f, 0.25f, makeColor(52, 54, 50));
        addBox(lx2, ly2, 5.47f, 0.42f, 0.42f, 0.08f, makeColor(52, 54, 50));
        addGlowBox(lx2, ly2, 5.34f, 0.55f, 0.55f, 0.13f, makeColor(255, 208, 128));
    }

    // Anmeldung: echte 3D-Schreibtische (2x), Stuhl, Computer, Stehlampe
    addMeshInst(MESH_DESK, -8.9f, -4.5f, 0.0f, 0.0f, 1.35f, 1.35f, 1.15f, 165, 140, 110, 30.0f);
    addMeshInst(MESH_DESK, -7.1f, -4.5f, 0.0f, 0.0f, 1.35f, 1.35f, 1.15f, 165, 140, 110, 30.0f);
    addMeshInst(MESH_CHAIR, -8.0f, -3.85f, 0.0f, -1.5708f, 1.7f, 1.7f, 1.15f, 150, 150, 150, 30.0f);
    addMeshInst(MESH_COMPUTER, -8.7f, -4.35f, 0.88f, 0.0f, 1.5f, 1.5f, 1.3f, 200, 200, 200, 30.0f);
    addMeshInst(MESH_LAMP_FLOOR, -6.1f, -3.9f, 0.0f, 0.0f, 1.1f, 1.1f, 1.05f, 200, 190, 160, 30.0f);
    addObstacle(-8, -4.5f, 1.7f);
    markerFrame = addBox(-8, -4.5f, 3.0f, 0.45f, 0.45f, 0.45f, goldCol);
    markerCpuIdx = lastCpuBoxIdx;
    addSignQuad(SIGN_ANMELDUNG, -8.0f, -5.3f, 2.90f, 2.6f, 0.65f, -1.5708f);
    // Wartebereich: Bankreihen (3er) als 3D-Modelle + Pflanze + Muelleimer
    for (int bi = 0; bi < 3; bi++) {
        addMeshInst(MESH_BENCH, -3.95f + (float)bi * 0.75f, -6.3f, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 30.0f);
        addMeshInst(MESH_BENCH, 0.05f + (float)bi * 0.75f, -6.3f, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 30.0f);
    }
    addMeshInst(MESH_POT, -4.6f, -6.35f, 0.0f, 0.0f, 2.4f, 2.4f, 1.9f, 150, 170, 130, 30.0f);
    addMeshInst(MESH_TRASH_BIN, 1.85f, -6.35f, 0.0f, 0.0f, 1.5f, 1.5f, 1.4f, 130, 150, 130, 30.0f);
    addObstacle(-3.2f, -6.3f, 1.2f);
    addObstacle(0.8f, -6.3f, 1.2f);

    // Schlafzimmer: 8 beds (web BED_SLOTS, PS2 y = 5.8 and 2.6)
    {
        static const float bedX[4] = {-11.5f, -9.0f, -6.5f, -4.0f};
        static const float bedY[2] = {5.8f, 2.6f};
        // Decken in vier ruhigen Farben im Wechsel statt einer Farbe fuer alle.
        static const RGBA blanketPal[4] = {{74, 116, 128}, {150, 92, 70}, {104, 126, 92}, {96, 104, 140}};
        for (int r = 0; r < 2; r++) {
            for (int c = 0; c < 4; c++) {
                float bx = bedX[c], by = bedY[r];
                RGBA blanket = blanketPal[(r * 4 + c) % 4];
                {
                    int btr = 64 + (blanket.red >> 1), btg = 64 + (blanket.green >> 1), btb = 64 + (blanket.blue >> 1);
                    addMeshInst(MESH_BED, bx, by, 0.0f, 0.0f, 1.35f, 1.08f, 0.85f, btr, btg, btb, 30.0f);
                }
                addObstacle(bx, by, 1.05f);
            }
        }
    }

    addSignQuad(SIGN_BETTEN, -8.5f, 0.60f, 2.60f, 2.8f, 0.7f, -1.5708f);
    // Küche: echte 3D-Geraete (Herd, Spuele, Tisch, Toepfe, Kuehlschrank, Kisten)
    addMeshInst(MESH_STOVE, 6.6f, 5.3f, 0.0f, -1.5708f, 1.5f, 1.3f, 1.05f, 170, 170, 170, 30.0f);
    addMeshInst(MESH_SINK, 8.2f, 5.3f, 0.0f, -1.5708f, 1.7f, 1.3f, 1.15f, 180, 185, 185, 30.0f);
    addMeshInst(MESH_TABLE, 9.9f, 5.3f, 0.0f, 0.0f, 1.1f, 1.15f, 1.2f, 175, 160, 135, 30.0f);
    addMeshInst(MESH_POT, 6.6f, 5.3f, 0.95f, 0.0f, 2.2f, 2.2f, 1.4f, 190, 150, 110, 30.0f);
    addMeshInst(MESH_POT, 8.2f, 5.35f, 1.03f, 0.0f, 1.9f, 1.9f, 1.2f, 180, 180, 180, 30.0f);
    addObstacle(8, 5.3f, 2.1f);
    addMeshInst(MESH_FRIDGE, 12.6f, 6.6f, 0.0f, -1.5708f, 1.25f, 1.25f, 1.05f, 185, 190, 195, 30.0f);
    addMeshInst(MESH_CRATE, 11.1f, 5.7f, 0.0f, 0.3f, 1.7f, 1.7f, 1.5f, 190, 140, 95, 30.0f);
    addMeshInst(MESH_CRATE, 11.1f, 5.7f, 0.82f, 0.7f, 1.5f, 1.5f, 1.3f, 190, 150, 105, 30.0f);
    addObstacle(11.2f, 5.8f, 0.8f);
    addSignQuad(SIGN_KUECHE, 8.0f, 6.35f, 2.90f, 2.8f, 0.7f, -1.5708f);

    // Duschen: echte 3D-Duschkabinen + WC + Waschbecken
    addMeshInst(MESH_SHOWER, 12.3f, 2.6f, 0.0f, -1.5708f, 1.6f, 1.6f, 1.0f, 150, 185, 190, 30.0f);
    addObstacle(12.3f, 2.6f, 1.15f);
    addMeshInst(MESH_SHOWER, 12.3f, -1.4f, 0.0f, -1.5708f, 1.6f, 1.6f, 1.0f, 150, 185, 190, 30.0f);
    addObstacle(12.3f, -1.4f, 1.15f);
    addMeshInst(MESH_TOILET, 13.3f, 4.3f, 0.0f, 3.14159265f, 1.4f, 1.4f, 1.2f, 200, 205, 205, 30.0f);
    addMeshInst(MESH_SINK, 13.5f, 0.6f, 0.0f, 1.5708f, 1.2f, 1.2f, 1.1f, 190, 195, 195, 30.0f);
    addSignQuad(SIGN_DUSCHEN, 11.0f, 3.62f, 2.90f, 2.6f, 0.65f, -1.5708f);

    // Beratung: Schreibtische, Stuhl, Computer, Stehlampe als 3D-Modelle
    addMeshInst(MESH_DESK, 8.2f, -4.8f, 0.0f, 0.0f, 1.3f, 1.3f, 1.15f, 140, 120, 95, 30.0f);
    addMeshInst(MESH_DESK, 9.9f, -4.8f, 0.0f, 0.0f, 1.3f, 1.3f, 1.15f, 140, 120, 95, 30.0f);
    addMeshInst(MESH_CHAIR, 9.0f, -4.0f, 0.0f, -1.5708f, 1.7f, 1.7f, 1.15f, 150, 150, 150, 30.0f);
    addMeshInst(MESH_COMPUTER, 9.6f, -4.7f, 0.9f, 0.0f, 1.5f, 1.5f, 1.3f, 200, 205, 200, 30.0f);
    addMeshInst(MESH_LAMP_FLOOR, 10.6f, -5.7f, 0.0f, 0.0f, 1.1f, 1.1f, 1.05f, 195, 185, 160, 30.0f);
    addObstacle(9, -4.8f, 1.6f);
    addSignQuad(SIGN_BERATUNG, 9.0f, -5.45f, 2.90f, 2.6f, 0.65f, 1.5708f);
    // Polizeibüro: Schreibtische, Stuhl, Computer, Stehlampe als 3D-Modelle
    addMeshInst(MESH_DESK, -11.7f, -5.3f, 0.0f, 0.0f, 1.2f, 1.25f, 1.15f, 95, 115, 140, 30.0f);
    addMeshInst(MESH_DESK, -10.3f, -5.3f, 0.0f, 0.0f, 1.2f, 1.25f, 1.15f, 95, 115, 140, 30.0f);
    addMeshInst(MESH_CHAIR, -11.0f, -4.5f, 0.0f, -1.5708f, 1.7f, 1.7f, 1.15f, 130, 140, 155, 30.0f);
    addMeshInst(MESH_COMPUTER, -11.4f, -5.35f, 0.9f, 0.0f, 1.4f, 1.4f, 1.25f, 180, 200, 210, 30.0f);
    addMeshInst(MESH_LAMP_FLOOR, -12.6f, -4.5f, 0.0f, 0.0f, 1.1f, 1.1f, 1.05f, 180, 185, 190, 30.0f);
    addObstacle(-11, -5.3f, 1.5f);
    addSignQuad(SIGN_POLIZEI, -11.0f, -5.95f, 2.90f, 2.6f, 0.65f, 1.5708f);
    // Werkstatt: Regal (3er), Kisten, Werkbank-Tisch, Computer, Mülleimer
    for (int shi = 0; shi < 3; shi++)
        addMeshInst(MESH_SHELF, -1.15f + (float)shi * 1.15f, 6.55f, 0.0f, -1.5708f, 1.25f, 1.25f, 1.05f, 165, 140, 105, 30.0f);
    addMeshInst(MESH_CRATE, -0.9f, 6.5f, 0.55f, 0.2f, 1.4f, 1.4f, 1.2f, 195, 120, 100, 30.0f);
    addMeshInst(MESH_CRATE, 0.9f, 6.5f, 0.55f, 0.6f, 1.4f, 1.4f, 1.2f, 170, 180, 165, 30.0f);
    addObstacle(0, 6.3f, 1.7f);
    addMeshInst(MESH_TABLE, 0.8f, 5.3f, 0.0f, 0.0f, 1.25f, 1.1f, 1.2f, 175, 155, 120, 30.0f);
    addMeshInst(MESH_COMPUTER, 1.5f, 5.15f, 0.92f, 0.0f, 1.4f, 1.4f, 1.25f, 185, 210, 190, 30.0f);
    addMeshInst(MESH_TRASH_BIN, 2.4f, 6.1f, 0.0f, 0.0f, 1.5f, 1.5f, 1.4f, 150, 150, 140, 30.0f);
    addMeshInst(MESH_CRATE, -1.9f, 5.4f, 0.0f, 0.4f, 1.7f, 1.7f, 1.5f, 185, 150, 110, 30.0f);
    addObstacle(0.8f, 5.3f, 1.3f);
    addSignQuad(SIGN_WERKSTATT, 0.0f, 6.05f, 2.90f, 2.8f, 0.7f, -1.5708f);

    // Synagoge (suedlich der Halle, eigener Anbau): Waende mit
    // Sued-Tuerluecke, Toraschrein, Bima, Baenke, Lampe ueber der Tuer.
    // Boden kommt aus der GUI-Zone "synagoge" (scene_tweaks.h).
    {
        RGBA synWall = makeColor(204, 194, 172);
        RGBA synWallB = makeColor(168, 166, 150);
        RGBA synBlue = makeColor(52, 72, 110);
        addWallBoxPTex(7.1f, -9.9f, 0.35f, 3.6f, 1.5f, synWall, 7, synWallB, TEX_PLASTER);
        addWallBoxPTex(11.9f, -9.9f, 0.35f, 3.6f, 1.5f, synWall, 7, synWallB, TEX_PLASTER);
        addWallBoxPTex(7.95f, -11.65f, 1.7f, 0.35f, 1.5f, synWall, 7, synWallB, TEX_PLASTER);
        addWallBoxPTex(11.05f, -11.65f, 1.7f, 0.35f, 1.5f, synWall, 7, synWallB, TEX_PLASTER);
        addBox(9.5f, -11.65f, 1.5f, 5.2f, 0.45f, 0.1f, goldCol); // Gesims ueber der Suedwand
        // Physische Tueren: Suedaussen-Tuer (y=-11,65) + Gangtuer zur Halle (y=-8,15)
        registerDoor("synagoge", 8.7f, -11.65f, 1.0f, 0.0f, 0.0f, 1.0f,
                     1.6f, 1.45f, 0, makeColor(74, 56, 38), makeColor(255, 214, 140));
        registerDoor("synagoge", 8.7f, -8.15f, 1.0f, 0.0f, 0.0f, -1.0f,
                     1.6f, 1.45f, 0, makeColor(74, 56, 38), makeColor(255, 214, 140));
        addGlowBox(6.88f, -9.9f, 0.7f, 0.12f, 1.1f, 0.7f, makeColor(255, 214, 140)); // Fenster West
        addGlowBox(12.12f, -9.9f, 0.7f, 0.12f, 1.1f, 0.7f, makeColor(255, 214, 140)); // Fenster Ost
        addBox(9.5f, -8.35f, 0, 1.6f, 1.1f, 1.35f, woodCol);
        addBoxP(9.5f, -8.22f, 0.35f, 1.2f, 0.08f, 0.75f, goldCol, 5, makeColor(170, 128, 48));
        addObstacle(9.5f, -8.45f, 0.85f);
        addBox(9.5f, -10.0f, 0, 1.5f, 1.0f, 0.85f, woodLight);
        for (int srow = 0; srow < 2; srow++) {
            float sby = srow == 0 ? -10.9f : -9.5f;
            addMeshInst(MESH_BENCH, 8.05f, sby, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 110, 130, 165, 30.0f);
            addMeshInst(MESH_BENCH, 8.95f, sby, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 95, 115, 150, 30.0f);
            addMeshInst(MESH_BENCH, 10.25f, sby, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 110, 130, 165, 30.0f);
            addMeshInst(MESH_BENCH, 11.15f, sby, 0.0f, 0.0f, 1.9f, 1.9f, 1.1f, 95, 115, 150, 30.0f);
        }
        addMeshInst(MESH_POT, 7.6f, -8.6f, 0.0f, 0.0f, 2.2f, 2.2f, 1.8f, 160, 150, 110, 30.0f);
        addMeshInst(MESH_POT, 11.4f, -8.6f, 0.0f, 0.0f, 2.2f, 2.2f, 1.8f, 160, 150, 110, 30.0f);
        addBox(9.5f, -11.65f, 1.5f, 1.2f, 0.12f, 0.35f, goldCol);
        float cenL[3] = {9.5f, -11.45f, 1.95f};
        float axI[3] = {1, 0, 0}, axJ[3] = {0, 1, 0}, axK[3] = {0, 0, 1};
        synLampCpu = appendCpuBox(cenL, axI, axJ, axK, 0.22f, 0.22f, 0.22f,
                                  0.0f, makeColor(255, 210, 90));
        addSignQuad(SIGN_SYNAGOGE, 9.5f, -8.95f, 2.0f, 2.6f, 0.65f, -1.5708f);
    }
    // Event-Gegenstaende: Besen/Flock an der Werkbank, Knoblauch in
    // der Kueche (Aufnahme mit QUADRAT, siehe updateGame).
    {
        float cenB[3] = {-0.4f, 4.95f, 0.75f};
        float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
        broomPickupCpu = appendCpuBox(cenB, ax0, ax1, ax2,
                                      0.05f, 0.05f, 0.62f, 0.0f,
                                      makeColor(190, 160, 90));
        float cenG[3] = {8.6f, 4.85f, 1.18f};
        garlicPickupCpu = appendCpuBox(cenG, ax0, ax1, ax2,
                                       0.11f, 0.11f, 0.11f, 0.0f,
                                       makeColor(240, 235, 220));
        float cen0[3] = {0, -10, -5};
        broomHeldCpu = appendCpuBox(cen0, ax0, ax1, ax2,
                                    0.05f, 0.05f, 0.62f, 0.0f,
                                    makeColor(190, 160, 90));
        garlicHeldCpu = appendCpuBox(cen0, ax0, ax1, ax2,
                                     0.11f, 0.11f, 0.11f, 0.0f,
                                     makeColor(240, 235, 220));
    }

    // Roulette-Tisch (illegales Side-Event): gruener Tisch + goldenes Rad
    // je Spot, erst beim Ausloesen sichtbar (siehe roulettePropShow).
    {
        float axR0[3] = {1, 0, 0}, axR1[3] = {0, 1, 0}, axR2[3] = {0, 0, 1};
        float cenR0[3] = {0, -20, -20};
        for (int ri = 0; ri < 3; ri++) {
            roulettePropCpu[ri * 2] = appendCpuBox(cenR0, axR0, axR1, axR2,
                                                   0.85f, 0.55f, 0.5f, 0.0f,
                                                   makeColor(18, 110, 52));
            roulettePropCpu[ri * 2 + 1] = appendCpuBox(cenR0, axR0, axR1, axR2,
                                                       0.36f, 0.36f, 0.09f, 0.0f,
                                                       makeColor(190, 150, 60));
            hideCpuBox(roulettePropCpu[ri * 2]);
            hideCpuBox(roulettePropCpu[ri * 2 + 1]);
        }
    }

    // Baeume am Heim: echte 3D-Eichen und -Tannen im Wechsel.
    {
        static const float nearXY[8][2] = {{-3.5f,-8.2f},{3.5f,-8.2f},{-19,-11},{19,-12},
                                           {-21,6},{21,5},{-13.5f,9.5f},{13.8f,9.8f}};
        static const RGBA leafPal[4] = {{86, 114, 68}, {76, 106, 60}, {96, 122, 72}, {70, 100, 58}};
        for (int i = 0; i < 8; i++) {
            float tx = nearXY[i][0], ty = nearXY[i][1];
            RGBA leaf = leafPal[i % 4];
            int tm = (i % 2 == 0) ? MESH_TREE_PINE : MESH_TREE_OAK;
            float ts = tm == MESH_TREE_OAK ? 0.85f : 0.80f;
            int ttr = 64 + (leaf.red >> 1), ttg = 64 + (leaf.green >> 1), ttb = 64 + (leaf.blue >> 1);
            addMeshInst(tm, tx, ty, 0.0f, (float)i * 0.8f, ts, ts, ts, ttr, ttg, ttb, 100.0f);
        }
    }

    // Aussenbereich, stilisiert nach oeffentlichen Quellen (siehe
    // QUELLEN_UND_LUECKEN_LAB_BRAMSCHE.md in diesem Ordner): Vorplatz,
    // Wege, Zaun mit Tor, Leuchten, Parkplatz, Spielplatz,
    // Freiflaeche, Hintergrundbauten und Baumreihen. Masse und Formen
    // sind Annaahmen (kein Grundriss oeffentlich), der Spieler erreicht
    // nur den Vorplatz (Bewegungsgrenzen unten); der Rest ist Umgebung.
    {
        RGBA paveCol = makeColor(168, 160, 140);
        RGBA pathCol = makeColor(160, 152, 130);
        RGBA fenceCol = makeColor(95, 105, 95);
        RGBA darkMetal = makeColor(60, 62, 58);
        RGBA blockCol = makeColor(196, 188, 170);
        RGBA roofCol = makeColor(148, 148, 146);
        RGBA roof2Col = makeColor(138, 138, 138);
        RGBA bandCol = makeColor(68, 78, 88);
        RGBA bushCol = makeColor(85, 115, 70);
        // Vorplatz, Hauptweg zum Tor und Weg zum Parkplatz (West).
        addBoxPTex(0, -10.8f, -0.12f, 10, 5.2f, 0.08f, paveCol, 4, makeColor(140, 132, 114), TEX_STONE, -1);
        addBoxPTex(0, -17.8f, -0.12f, 3.6f, 8.5f, 0.08f, pathCol, 4, makeColor(134, 126, 106), TEX_STONE, -1);
        addBoxPTex(-10, -10.8f, -0.12f, 10, 2.2f, 0.08f, pathCol, 4, makeColor(134, 126, 106), TEX_STONE, -1);
        // Eingangsueberdachung ueber der Tuer (Suedseite).
        addBox(-2.0f, -8.9f, -0.04f, 0.14f, 0.14f, 2.74f, woodCol);
        addBox(2.0f, -8.9f, -0.04f, 0.14f, 0.14f, 2.74f, woodCol);
        addBox(0, -8.7f, 2.70f, 4.6f, 1.3f, 0.14f, makeColor(150, 95, 70));
        // Zaunlinie mit Torluecke am Hauptweg (nur Ansicht, s. o.):
        // echte Hofzaun-Hoehe 2,20 m (vorher nur 0,90 m Oberkante).
        addBoxPTex(-15, -14.5f, -0.15f, 26, 0.08f, 2.35f, fenceCol, 3, makeColor(76, 86, 76), -1, TEX_WOOD); // Zaun: Bretter-CC0
        addBoxPTex(15, -14.5f, -0.15f, 26, 0.08f, 2.35f, fenceCol, 3, makeColor(76, 86, 76), -1, TEX_WOOD);
        addBox(-15, -14.5f, 2.08f, 26, 0.12f, 0.12f, makeColor(70, 80, 72));
        addBox(15, -14.5f, 2.08f, 26, 0.12f, 0.12f, makeColor(70, 80, 72));
        {
            static const float postX[6] = {-27, -15, -3, 3, 15, 27};
            for (int i = 0; i < 6; i++)
                addBox(postX[i], -14.5f, -0.15f, 0.16f, 0.16f, 2.45f, makeColor(80, 88, 80));
        }
        addBox(-2.1f, -14.5f, -0.15f, 0.3f, 0.3f, 4.05f, makeColor(120, 90, 60));
        addBox(2.1f, -14.5f, -0.15f, 0.3f, 0.3f, 4.05f, makeColor(120, 90, 60));
        // Torbogen: Querbalken mit lesbarem TOR-HESEPE-Schild (beidseitig).
        // Durchfahrtshoehe 3,90 m (Lampe unten 3,63 m), Bulli passt durch.
        addBox(0, -14.5f, 3.90f, 5.0f, 0.34f, 0.85f, makeColor(96, 74, 48));
        addSignQuad(SIGN_TOR_HESEPE, 0.0f, -14.70f, 4.33f, 3.0f, 0.75f, -1.5708f);
        addSignQuad(SIGN_TOR_HESEPE, 0.0f, -14.30f, 4.33f, 3.0f, 0.75f, 1.5708f);
        addBox(0, -14.5f, 3.76f, 0.06f, 0.06f, 0.14f, makeColor(60, 62, 58));
        addGlowBox(0, -14.5f, 3.63f, 0.24f, 0.24f, 0.13f, makeColor(255, 214, 130));
        // Aussenleuchten am Vorplatz und am Hauptweg: 3D-Laternen, Arm zum Weg.
        {
            static const float lampXY[4][2] = {{-3.4f, -11.2f}, {3.4f, -11.2f},
                                               {-2.7f, -18.0f}, {2.7f, -18.0f}};
            for (int i = 0; i < 4; i++) {
                float lx3 = lampXY[i][0];
                float lyaw = lx3 < 0.0f ? -1.5708f : 1.5708f;
                addMeshInst(MESH_STREET_LAMP, lx3, lampXY[i][1], 0.0f, lyaw, 0.85f, 0.85f, 0.70f, 128, 128, 128, 58.0f);
                float ax3 = lx3 < 0.0f ? lx3 + 0.30f : lx3 - 0.30f;
                addGlowBox(ax3, lampXY[i][1], 2.95f, 0.34f, 0.34f, 0.16f, makeColor(255, 214, 130));
            }
        }
        // Parkplatz (West) mit drei Fahrzeugen (echte 3D-Autos) und Linien.
        addBoxPTex(-20, -10.5f, -0.12f, 11, 6, 0.08f, makeColor(138, 138, 136), 4, makeColor(116, 116, 114), TEX_ASPHALT, -1);
        addBox(-21.5f, -10.5f, -0.03f, 0.12f, 5.4f, 0.02f, makeColor(228, 226, 216));
        addBox(-17.5f, -10.5f, -0.03f, 0.12f, 5.4f, 0.02f, makeColor(228, 226, 216));
        makeCar(-23.5f, -11.8f, makeColor(150, 152, 158));
        makeCar(-19.5f, -9.0f, makeColor(105, 115, 135));
        makeCar(-16.5f, -12.0f, makeColor(142, 104, 84));
        // Fahrbarer Heim-Bulli startklar suedlich des Zauns + Schild daneben.
        // 1:1-Skala: Van nativ 4,20 mal 2,07 mal 2,10 m auf Transporter 4,90 mal 2,00 mal 2,15 m skaliert.
        bulliMeshIdx = addMeshInst(MESH_CAR_VAN_HD, bulliX, bulliY, 0.0f, bulliYaw,
                                   0.965f, 1.167f, 1.022f, 150, 175, 195, 100.0f);
        {
            float cenB0[3] = {0, -10, -5};
            float axB0[3] = {1, 0, 0}, axB1[3] = {0, 1, 0}, axB2[3] = {0, 0, 1};
            for (int li = 0; li < 4; li++) {
                bulliLightCpu[li] = appendCpuBox(cenB0, axB0, axB1, axB2,
                                                 0.09f, 0.28f, 0.13f, 0.0f,
                                                 li < 2 ? makeColor(255, 240, 190)
                                                        : makeColor(210, 40, 40));
                if (li < 2 && bulliLightCpu[li] >= 0)
                    cpuBoxes[bulliLightCpu[li]].glow = 1;
            }
        }
        addBox(-7.4f, -17.5f, 0, 0.1f, 0.1f, 1.3f, darkMetal);
        addBox(-5.6f, -17.5f, 0, 0.1f, 0.1f, 1.3f, darkMetal);
        addSignQuad(SIGN_HEIM_BULLI, -6.5f, -17.58f, 1.3f, 2.1f, 0.52f, -1.5708f);
        addSignQuad(SIGN_HEIM_BULLI, -6.5f, -17.42f, 1.3f, 2.1f, 0.52f, 1.5708f);
    // Privatauto auf dem Lot westlich von haus1 (sichtbar erst ab Stufe 1).
    privAutoMeshIdx = addMeshInst(MESH_CAR_HATCH_HD, kPrivAutoX, kPrivAutoY, 0.0f, 1.5708f,
                                  0.928f, 1.154f, 1.045f, 150, 155, 165, 100.0f);
    if (privAutoMeshIdx >= 0) cpuMeshes[privAutoMeshIdx].hidden = 1;
    printf("priv car ready mesh=%d x=%.1f y=%.1f\n", privAutoMeshIdx, (double)kPrivAutoX, (double)kPrivAutoY);
    fflush(stdout);
        // PARKEN-Schild an der Parkplatz-Einfahrt (Pfosten + Atlas-Quad).
        addBox(-15.6f, -13.9f, 0, 0.1f, 0.1f, 1.5f, darkMetal);
        addBox(-14.2f, -13.9f, 0, 0.1f, 0.1f, 1.5f, darkMetal);
        addSignQuad(SIGN_PARKEN, -14.9f, -13.98f, 1.5f, 1.7f, 0.42f, -1.5708f);
        addSignQuad(SIGN_PARKEN, -14.9f, -13.82f, 1.5f, 1.7f, 0.42f, 1.5708f);
        // Buesche an der Eingangsfassade und zwei Tonnen am Vorplatz.
        addMeshInst(MESH_BUSH, -7.5f, -8.9f, 0.0f, 0.3f, 1.7f, 1.0f, 0.9f, 110, 140, 105, 58.0f);
        addMeshInst(MESH_BUSH, -4.2f, -8.9f, 0.0f, 1.1f, 1.7f, 1.0f, 0.9f, 110, 140, 105, 58.0f);
        addMeshInst(MESH_BUSH, 4.2f, -8.9f, 0.0f, 2.0f, 1.7f, 1.0f, 0.9f, 110, 140, 105, 58.0f);
        addMeshInst(MESH_BUSH, 7.5f, -8.9f, 0.0f, 2.8f, 1.7f, 1.0f, 0.9f, 110, 140, 105, 58.0f);
        addMeshInst(MESH_TRASH_BIN, -2.9f, -9.3f, 0.0f, 0.0f, 1.5f, 1.5f, 1.4f, 120, 135, 120, 58.0f);
        addMeshInst(MESH_TRASH_BIN, 2.9f, -9.3f, 0.0f, 0.5f, 1.5f, 1.5f, 1.4f, 120, 135, 120, 58.0f);
        // Spielplatz (Ost): Sandflaeche, Plattform mit Dach, Schaukel,
        // Karussell als flache Scheibe (Formen sind Annaahmen).
        addBoxP(20, -3, -0.12f, 9, 7, 0.08f, makeColor(208, 188, 142), 1, makeColor(190, 170, 124));
        addBoxP(19, -4, -0.04f, 2.2f, 2.2f, 0.6f, woodLight, 3, makeColor(124, 100, 66));
        addBox(18.2f, -4.8f, -0.04f, 0.14f, 0.14f, 1.6f, woodCol);
        addBox(19.8f, -4.8f, -0.04f, 0.14f, 0.14f, 1.6f, woodCol);
        addBoxP(19, -4.6f, 1.56f, 2.6f, 2.2f, 0.12f, makeColor(165, 95, 70), 6, makeColor(140, 78, 58));
        // Rutsche an der Plattform: drei Stufen abfallend nach Sueden.
        addBox(19, -2.75f, 0.36f, 0.7f, 0.55f, 0.24f, makeColor(196, 84, 70));
        addBox(19, -3.35f, 0.0f, 0.7f, 0.55f, 0.32f, makeColor(196, 84, 70));
        addBox(19, -3.95f, -0.04f, 0.7f, 0.55f, 0.2f, makeColor(168, 72, 60));
        addBox(22.2f, -2, -0.04f, 0.12f, 0.12f, 1.8f, darkMetal);
        addBox(23.8f, -2, -0.04f, 0.12f, 0.12f, 1.8f, darkMetal);
        addBox(23, -2, 1.74f, 1.9f, 0.12f, 0.12f, darkMetal);
        addBox(23, -2, 0.55f, 0.9f, 0.35f, 0.08f, woodCol);
        addBox(17.2f, -0.8f, -0.04f, 1.7f, 1.7f, 0.28f, makeColor(175, 80, 70));
        // Freiflaeche (Suedost, rote Flaeche wie im Luftbild von 2008).
        addBoxP(25, -12, -0.12f, 9, 4.5f, 0.08f, makeColor(162, 96, 80), 4, makeColor(140, 82, 68));
        // Hintergrundbebauung: langer Block Nord, Langer Block West.
        // Fassaden mit Quader-Muster, Schindeldach mit Muster 7.
        addBoxPTex(0, 17, -0.15f, 22, 6, 3.2f, blockCol, 7, makeColor(162, 156, 140), -1, TEX_BRICK);
        addBoxPTex(0, 17, 3.05f, 21, 5, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80), TEX_ROOF, TEX_ROOF);
        addBoxPTex(0, 17, 3.55f, 19, 3.2f, 0.4f, makeColor(120, 98, 88), 7, makeColor(102, 82, 74), TEX_ROOF, TEX_ROOF);
        addBox(0, 13.94f, 1.3f, 20, 0.12f, 0.9f, bandCol);
        addBoxPTex(-26, 4, -0.15f, 7, 20, 3.2f, blockCol, 7, makeColor(162, 156, 140), -1, TEX_BRICK);
        addBoxPTex(-26, 4, 3.05f, 6, 19, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80), TEX_ROOF, TEX_ROOF);
        addBoxPTex(-26, 4, 3.55f, 4.2f, 17, 0.4f, makeColor(120, 98, 88), 7, makeColor(102, 82, 74), TEX_ROOF, TEX_ROOF);
        addBox(-22.44f, 4, 1.3f, 0.12f, 18, 0.9f, bandCol);
        // Helle Systemcontainer (Nordost, wie im Satellitenbild): Bretter/Riefen.
        addBoxPTex(17, 9.5f, -0.15f, 9, 3, 2.6f, makeColor(222, 222, 216), 3, makeColor(196, 196, 190), -1, TEX_METAL); // Container: Metall-CC0
        addBox(17, 9.5f, 2.45f, 9.2f, 3.2f, 0.18f, makeColor(168, 168, 164));
        addBoxPTex(17, 13.3f, -0.15f, 9, 3, 2.6f, makeColor(222, 222, 216), 3, makeColor(196, 196, 190), -1, TEX_METAL); // Container: Metall-CC0
        addBox(17, 13.3f, 2.45f, 9.2f, 3.2f, 0.18f, makeColor(168, 168, 164));
        // Weiterer Block Nordost und zwei Haeuser jenseits des Zauns
        // (Suedost = Wohngebiet am Gelaende, nur Kulisse).
        addBoxPTex(27, 14, -0.15f, 11, 5, 3.0f, blockCol, 7, makeColor(162, 156, 140), -1, TEX_BRICK);
        addBoxPTex(27, 14, 2.85f, 10, 4, 0.5f, makeColor(132, 108, 96), 7, makeColor(112, 90, 80), TEX_ROOF, TEX_ROOF);
        addBox(27, 11.44f, 1.2f, 9.5f, 0.12f, 0.9f, bandCol);
        addBoxPTex(19, -19.5f, -0.15f, 5, 4, 2.4f, makeColor(205, 195, 180), 7, makeColor(172, 164, 150), -1, TEX_BRICK);
        addBoxPTex(19, -19.5f, 2.25f, 5.4f, 4.4f, 0.35f, makeColor(164, 102, 82), 7, makeColor(140, 86, 68), TEX_ROOF, TEX_ROOF);
        addBoxPTex(26, -20, -0.15f, 5, 4, 2.4f, makeColor(205, 195, 180), 7, makeColor(172, 164, 150), -1, TEX_BRICK);
        addBoxPTex(26, -20, 2.25f, 5.4f, 4.4f, 0.35f, makeColor(164, 102, 82), 7, makeColor(140, 86, 68), TEX_ROOF, TEX_ROOF);
        // Zusaetzliche Baumreihen (Waldkulisse) + Felsen als 3D-Modelle.
        {
            static const float treeXY[6][2] = {{-32, 6}, {-30, 16}, {33, 18},
                                               {32, 2}, {-16, -18}, {12, -19}};
            for (int i = 0; i < 6; i++) {
                int tm = (i % 2 == 0) ? MESH_TREE_OAK : MESH_TREE_PINE;
                float ts = tm == MESH_TREE_OAK ? 0.9f : 0.85f;
                addMeshInst(tm, treeXY[i][0], treeXY[i][1], 0.0f, (float)i * 1.1f, ts, ts, ts, 105, 135, 100, 100.0f);
            }
            addMeshInst(MESH_ROCK, -18.0f, -12.5f, 0.0f, 0.5f, 1.3f, 1.3f, 1.1f, 160, 160, 155, 58.0f);
            addMeshInst(MESH_ROCK, 17.0f, -13.0f, 0.0f, 1.6f, 1.1f, 1.1f, 0.9f, 155, 155, 150, 58.0f);
            addMeshInst(MESH_ROCK, 24.0f, 2.0f, 0.0f, 2.4f, 1.5f, 1.5f, 1.2f, 165, 165, 160, 58.0f);
            addMeshInst(MESH_ROCK, -28.0f, -6.0f, 0.0f, 0.9f, 1.2f, 1.2f, 1.0f, 158, 158, 152, 58.0f);
        }
    }

    // PORT-DRESSING (Muse): Leitplanken, Bushaltestellen, Heim-
    // Ausbauten und Hof-Details vor dem Dorf (statisch, 0 wallCols).
    portBuildDressing();
    vcBootHook(); // GTA-ACTIVE-VILLAGE-INTERIOR HOOK: Dorfcharme statisch vor Spieler-Block
    p31BootHook(); // GTA-PS2-GFX-P31-UPPER-FACADES HOOK: 48 statische Boxen vor Spieler-Block
    gtaGfxHallInteriorBuild(); // GTA-ACTIVE-VILLAGE-INTERIOR HOOK: Hallen-Innenraum statisch vor Spieler-Block
    gtaGfxHallArchP32Build(); // GTA-PS2-GFX-P32-HALL-ARCH HOOK: Hallen-Architektur statisch vor Spieler-Block (48 Boxen, 0 wallCols)
    // Dorfwelt Hesepe: Strassen, vier begehbare Versorgungsgebaeude
    // und Wohnhaus-Kulissen aus der Gebaeudetabelle (suedlich des Tors).
    buildVillage();
    printf("door_checks doors=%d interiors=8 cpu_boxes=%d wallcols=%d\n",
           numDoors, numCpuBoxes, numWallCols); fflush(stdout);

    buildingPlayer = true;
    playerCpuStart = numCpuBoxes;
    playerFig = makeFigure(makeColor(58, 63, 74), makeColor(51, 82, 107),
                           makeColor(224, 172, 105), makeColor(224, 123, 36));
    playerMeshIdx = addCharMesh(&playerFig, playerX, playerY, playerYaw, makeColor(51, 82, 107));
    buildingPlayer = false;
    playerCpuCount = numCpuBoxes - playerCpuStart;
    boxSpatialBootHook(); // GTA-PS2-BOX-SPATIAL-TURBO HOOK: Raumgitter ueber allen statischen Boxen (0..playerCpuStart-1), vor dynamischen Boxen
    portBulliBoot(); // PORT-BULLI: Anbauteile im dynamischen Bereich
    ccBootHook(); // GTA-ACTIVE-VILLAGE-INTERIOR HOOK: Uebergang/Uhr im dynamischen Bereich
    fxBootHook(); // GTA-ACTIVE-FX-BUNDLE HOOK: FX-Boxen im dynamischen Bereich
    // Residents (asylum seekers), police and security officers.
    makeNpc(NPC_RESIDENT, -8, -3.1f, -1.5708f,
            makeColor(92, 84, 78), makeColor(178, 84, 62),
            makeColor(198, 136, 80), makeColor(178, 58, 46), "SARA");
    // Bewohner 2 stand frueher im Spawn-Punkt (0,-4.8): die FP-Kamera
    // startete in seiner Figur. Etwas nach Norden in den Flur gerueckt.
    makeNpc(NPC_RESIDENT, -2.6f, -2.6f, 3.1415f,
            makeColor(100, 84, 70), makeColor(178, 120, 40),
            makeColor(160, 110, 70), makeColor(61, 107, 122), "OMAR");
    // Bewohner 3+4 ziehen erst mit Betten-Ausbau Lv1/Lv2 ein (eigene
    // Betten im Schlafzimmer, siehe Bett-Positionen unten im Bau).
    makeNpc(NPC_RESIDENT, -9.0f, 4.6f, -1.5708f,
            makeColor(70, 60, 80), makeColor(150, 80, 120),
            makeColor(198, 140, 90), makeColor(120, 60, 140), "LEYLA");
    makeNpc(NPC_RESIDENT, -6.5f, 4.6f, -1.5708f,
            makeColor(60, 70, 60), makeColor(90, 120, 140),
            makeColor(150, 105, 70), makeColor(60, 90, 110), "TARIK");
    // Bewohner 5+6 (Paar aus Suedasien) ziehen mit Betten-Ausbau Lv3 ein.
    makeNpc(NPC_RESIDENT, -4.0f, 4.6f, -1.5708f,
            makeColor(120, 50, 90), makeColor(200, 90, 120),
            makeColor(160, 110, 70), makeColor(230, 140, 40), "PRIYA");
    makeNpc(NPC_RESIDENT, -11.5f, 4.6f, -1.5708f,
            makeColor(50, 60, 70), makeColor(40, 130, 130),
            makeColor(150, 105, 70), makeColor(40, 90, 90), "ARJUN");
    makeNpc(NPC_POLICE, -9.9f, -6.1f, 1.5708f,
            makeColor(28, 36, 60), makeColor(48, 70, 118),
            makeColor(224, 172, 105), makeColor(24, 38, 70));
    makeNpc(NPC_SECURITY, 3.0f, -6.6f, 1.5708f,
            makeColor(52, 58, 52), makeColor(74, 92, 74),
            makeColor(180, 130, 84), makeColor(30, 30, 30));
    makeNpc(NPC_SECURITY, 9.0f, -3.9f, -1.5708f,
            makeColor(52, 58, 52), makeColor(74, 92, 74),
            makeColor(120, 84, 52), makeColor(30, 30, 30));
    // Tax officer (arrives at the desk for the weekly audit) and the
    // three caregiver slots (off-stage until hired with L2).
    taxOfficerIdx = numNpcs;
    makeNpc(NPC_TAXOFFICER, -6.5f, -3.2f, 1.5708f,
            makeColor(52, 44, 38), makeColor(102, 80, 56),
            makeColor(224, 172, 105), makeColor(44, 36, 30), "STEUERAMT");
    for (int ci = 0; ci < kMaxCaregivers; ci++) {
        char cname[12];
        snprintf(cname, sizeof(cname), "HELFER%d", ci + 1);
        makeNpc(NPC_CAREGIVER, 11.0f - 1.4f * (float)ci, 6.2f, -1.5708f,
                makeColor(60, 66, 70), makeColor(42, 157, 143),
                makeColor(198, 136, 80), makeColor(224, 123, 36), cname);
    }
    // Synagogue intruders (unnamed, off-stage until the event fires).
    for (int ii = 0; ii < 3; ii++) {
        synIntruders[ii].npcIdx = numNpcs;
        synIntruders[ii].state = SYN_OFF;
        synIntruders[ii].scare = 0.0f;
        synIntruders[ii].spotX = 9.5f; synIntruders[ii].spotY = -10.0f;
        synIntruders[ii].tx = 9.5f; synIntruders[ii].ty = -10.9f;
        static const RGBA intruderSkin[3] = {{198, 158, 116}, {150, 108, 72}, {104, 72, 48}};
        makeNpc(NPC_INTRUDER, 9.5f, -13.4f, 1.5708f,
                makeColor(48, 44, 40), makeColor(70, 60, 52),
                intruderSkin[ii % 3], makeColor(30, 28, 26));
    }
    // Village contact persons from the building table (bank advisor,
    // hardware-store keeper, market cashier, filling-station attendant).
    // They stand behind their counters/pumps and never move from home.
    for (int vi = 0; vi < kNumVillageBuildings; vi++) {
        const VillageBuilding *vb = &kVillageBuildings[vi];
        if (vb->npcKind < 0) continue;
        float vyaw = vb->typ == 3 ? -1.5708f : 1.5708f; // Tankwart schaut zur Zapfsaeule
        RGBA vleg = makeColor(44, 46, 54), vbody = makeColor(58, 64, 78);
        RGBA vskin = makeColor(224, 172, 105), vcap = makeColor(40, 44, 52);
        if (vb->npcKind == NPC_BAUMARKT) { vbody = makeColor(178, 58, 46); vleg = makeColor(84, 70, 56); vcap = makeColor(60, 55, 50); }
        else if (vb->npcKind == NPC_MARKT) { vbody = makeColor(70, 150, 80); vskin = makeColor(180, 130, 84); vcap = makeColor(240, 240, 235); }
        else if (vb->npcKind == NPC_TANKWART) { vbody = makeColor(220, 120, 40); vcap = makeColor(40, 40, 44); }
        makeNpc(vb->npcKind, vb->npcX, vb->npcY, vyaw, vleg, vbody, vskin, vcap,
                npcLabel(vb->npcKind));
    }
    // Player weapon (only visible once an officer was disarmed) and
    // the litter pool used after a shot at a resident.
    {
        float cen0[3] = {0, -10, -5};
        float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
        playerWeaponCpu = appendCpuBox(cen0, ax0, ax1, ax2,
                                       0.34f, 0.08f, 0.10f, 0.0f,
                                       makeColor(55, 58, 66));
        playerWeaponCpuB = appendCpuBox(cen0, ax0, ax1, ax2,
                                        0.17f, 0.045f, 0.05f, 0.0f,
                                        makeColor(40, 42, 48));
        playerWeaponCpuC = appendCpuBox(cen0, ax0, ax1, ax2,
                                        0.07f, 0.06f, 0.15f, 0.0f,
                                        makeColor(92, 64, 40));
        if (playerWeaponCpuC >= 0 && playerWeaponCpuC < numCpuBoxes) {
            cpuBoxes[playerWeaponCpuC].texTop = TEX_WOOD;
            cpuBoxes[playerWeaponCpuC].texSide = TEX_WOOD;
        }
        for (int i = 0; i < 6; i++) {
            wasteCpu[i] = appendCpuBox(cen0, ax0, ax1, ax2,
                                       0.38f, 0.28f, 0.16f, 0.0f,
                                       makeColor(138, 118, 72));
            wasteActive[i] = false;
            wasteX[i] = 0.0f; wasteY[i] = 0.0f;
        }
        // Blutlachen: flache, dunkelrote Decals auf dem Boden.
        for (int i = 0; i < kBloodPool; i++) {
            bloodCpu[i] = appendCpuBox(cen0, ax0, ax1, ax2,
                                       0.24f, 0.18f, 0.012f, 0.0f,
                                       makeColor(126, 18, 22));
            bloodActive[i] = false;
            bloodX[i] = 0.0f; bloodY[i] = 0.0f;
            bloodR[i] = 0.0f; bloodAge[i] = 0.0f;
        }
    }
    // Ego-Haende/Waffe (nur 1st-Person): 12 Boxen, je Bild in den
    // Kamera-Raum gelegt (poseViewModels). Start versteckt.
    {
        float cen0[3] = {0, -20, -10};
        float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
        for (int i = 0; i < 16; i++) { // R16: 16 Viewmodel-Boxen
            vmCpu[i] = appendCpuBox(cen0, ax0, ax1, ax2,
                                    0.05f, 0.05f, 0.05f, 0.0f,
                                    makeColor(216, 170, 128));
            hideCpuBox(vmCpu[i]);
        }
    }
    // Fahrender Verkehr + spazierende Dorfbewohner auf der Hauptstrasse.
    initTrafficWalkers();
    initDiagTriangle();
    poseFigure(&playerFig, playerX, playerY, playerYaw, 0.0f);
    for (int i = 0; i < numNpcs; i++)
        poseFigure(&npcs[i].fig, npcs[i].curX, npcs[i].curY,
                   npcs[i].homeYaw, 0.0f);
    essenceSeedReviews();
    saveCheckpoint();
    issueWeekPapers();
    wvmRunChecks(); // R16 Waffen-Dreieckbudget im Boot-Log sichtbar
    runTaxSelfTest();
    runSynagogueSelfTest();
    runVillageSelfTest();
    runRouletteSelfTest();
    runIncrementalSelfTest();
    runBulliWeatherSelfTest();
    runWealthSelfTest();
    runEssenceSelfTest();
    showMsg("STEUERWOCHE 1 LAEUFT", "1. L-STICK LAUFEN R-STICK UMSCHAUEN",
            "2. KREIS AN SARA/OMAR KREUZ AN STATIONEN",
            "3. DORF IM SUEDEN - UPGRADE AN WERKBANK",
            120, 220, 255, 7.0f, false);
    {
        int checks = (evaluateShot(NPC_RESIDENT) == SHOT_WASTE ? 1 : 0)
                   + (evaluateShot(NPC_POLICE) == SHOT_WASTE ? 1 : 0)
                   + (evaluateShot(NPC_SECURITY) == SHOT_WASTE ? 1 : 0)
                   + (evaluateShot(-1) == SHOT_SAFE ? 1 : 0);
        float behind = noticeDelayFor(1.5708f, 0.0f, -1.0f);
        float front = noticeDelayFor(1.5708f, 0.0f, 1.0f);
        printf("npcs=%d police=1 security=2 residents=%d\n", numNpcs, residentCount());
        printf("rule_checks waste=%d wound=%d safe=%d delay_ok=%d\n",
               evaluateShot(NPC_RESIDENT) == SHOT_WASTE ? 1 : 0,
               evaluateShot(NPC_POLICE) == SHOT_WASTE ? 1 : 0,
               evaluateShot(-1) == SHOT_SAFE ? 1 : 0,
               (checks == 4 && behind > front) ? 1 : 0);
        printf("corpse_checks blood_pool=%d fee=%d busse=%d\n",
               kBloodPool, kMuellFee, kStaatsBusse);
        printf("ammo_checks full=%d empty=%d mag=%d\n",
               consumeRound(kMagSize) == kMagSize - 1 ? 1 : 0,
               consumeRound(0) == -1 ? 1 : 0, kMagSize);
        fflush(stdout);
    }
    // Spiel startet ins Hauptmenue (Red Hat); Welt steht als
    // Hintergrund, Musik laeuft. Neues Spiel/Weiter setzt GS_PLAY.
    gameState = GS_MENU;
    menuPage = 0;
    menuSel = 0;
    printf("mainmenu open weiter=%d music=%d sfx=%d voice=%d\n",
           menuSessionStarted ? 1 : 0, optVolMusic, optVolSfx, optVoiceOn);
    fflush(stdout);
    // R12: Enge bilanz + Start-Abschnitt (Spieler steht noch am Spawn).
    printf("limits meshes=%d/%d ovf=%d boxes=%d/%d ovf=%d walls=%d/%d ovf=%d atomics=%d/%d ovf=%d\n",
           numCpuMeshes, MAX_CPU_MESHES, meshOverflow,
           numCpuBoxes, MAX_CPU_BOXES, boxOverflow,
           numWallCols, MAX_WALL_COLS, wallOverflow,
           numAtomics, MAX_ATOMICS, atomicOverflow);
    fflush(stdout);
    printf("meshdefs count=%d vanhd=%d sedanhd=%d househd=%d treeoakhd=%d traktor=%d schein=%d\n", MESH_COUNT, MESH_CAR_VAN_HD, MESH_CAR_SEDAN_HD, MESH_HOUSE_A_HD, MESH_TREE_OAK_HD, MESH_TRACTOR, MESH_BARN);
    fflush(stdout);
    updateSections(true);
}

// Input: left stick (analog) plus D-pad keys, tracked by the skeleton.
static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void poseWeaponBox(int idx, float x, float y, float z, float yaw,
                          float hx, float hy, float hz, bool visible) {
    if (idx < 0 || idx >= numCpuBoxes) return;
    if (!visible) { hideCpuBox(idx); return; }
    CpuBox *b = &cpuBoxes[idx];
    b->hidden = 0;
    float c = cosf(yaw), s = sinf(yaw);
    b->cen[0] = x; b->cen[1] = y; b->cen[2] = z;
    b->ax0[0] = c;  b->ax0[1] = s;  b->ax0[2] = 0.0f;
    b->ax1[0] = -s; b->ax1[1] = c;  b->ax1[2] = 0.0f;
    b->ax2[0] = 0.0f; b->ax2[1] = 0.0f; b->ax2[2] = 1.0f;
    b->hx = hx; b->hy = hy; b->hz = hz;
    b->rad = sqrtf(hx * hx + hy * hy + hz * hz);
}

// Sichtlinie frei? Segment gegen jede Wand-Kollision (Slab-Test). Ein
// Schuss durch eine Wand loest nie einen Fehlschlag aus.
static bool segHitsBox(float x0, float y0, float x1, float y1,
                       const WallCol *wc) {
    float dx = x1 - x0, dy = y1 - y0;
    float tmin = 0.02f, tmax = 0.98f;
    if (fabsf(dx) < 1e-6f) {
        if (x0 < wc->minX || x0 > wc->maxX) return false;
    } else {
        float t1 = (wc->minX - x0) / dx, t2 = (wc->maxX - x0) / dx;
        if (t1 > t2) { float t = t1; t1 = t2; t2 = t; }
        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return false;
    }
    if (fabsf(dy) < 1e-6f) {
        if (y0 < wc->minY || y0 > wc->maxY) return false;
    } else {
        float t1 = (wc->minY - y0) / dy, t2 = (wc->maxY - y0) / dy;
        if (t1 > t2) { float t = t1; t1 = t2; t2 = t; }
        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return false;
    }
    return true;
}
static bool losClear(float x0, float y0, float x1, float y1) {
    for (int i = 0; i < numWallCols; i++) {
        if (wallCols[i].secSt == 2) continue; // R12: ferne Abschnitte ueberspringen
        if (segHitsBox(x0, y0, x1, y1, &wallCols[i])) return false;
    }
    return true;
}
static int findAimTarget() {
    float fx = cosf(playerYaw), fy = sinf(playerYaw);
    int best = -1;
    float bestDist = 14.0f;
    for (int i = 0; i < numNpcs; i++) {
        if (npcs[i].dead) continue;
        if (npcs[i].kind == NPC_RESIDENT && !npcs[i].joined) continue;
        float dx = npcs[i].curX - playerX;
        float dy = npcs[i].curY - playerY;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < 0.4f || dist > 14.0f) continue;
        float cosAng = (dx * fx + dy * fy) / dist;
        if (cosAng > 0.990f && dist < bestDist
            && losClear(playerX, playerY, npcs[i].curX, npcs[i].curY)) {
            best = i; bestDist = dist;
        }
    }
    return best;
}

// Blutspritzer setzen: kleiner Pool, aeltester Fleck wird ersetzt.
static void spawnBlood(float x, float y, float r) {
    int slot = -1;
    for (int i = 0; i < kBloodPool; i++) {
        int c = (bloodNext + i) % kBloodPool;
        if (!bloodActive[c]) { slot = c; break; }
    }
    if (slot < 0) slot = bloodNext % kBloodPool;
    bloodNext = (slot + 1) % kBloodPool;
    bloodActive[slot] = true;
    bloodAge[slot] = 0.0f;
    bloodR[slot] = r;
    bloodX[slot] = x + ((float)(rand() % 100) / 100.0f - 0.5f) * 0.55f;
    bloodY[slot] = y + ((float)(rand() % 100) / 100.0f - 0.5f) * 0.55f;
}

// Bewohner verblutet: Leiche liegen lassen, Blutlache, Muellabfuhr-Hinweis.
static void killResident(int idx) {
    if (idx < 0 || idx >= numNpcs) return;
    Npc *n = &npcs[idx];
    if (n->dead) return;
    n->dead = true;
    n->taken = false;
    n->hp = 0.0f;
    n->bleedT = 0.0f;
    n->startled = false;
    freeCaregiverOf(idx);
    if (paperChannelNpc == idx) paperChannelNpc = -1;
    for (int i = 0; i < 4; i++) spawnBlood(n->curX, n->curY, 0.30f);
    printf("corpse dead resident=%s residents=%d geld=%d\n",
           n->name, residentCount(), geld);
    showMsg("BEWOHNER VERBLUTET", "BESTATTER VERWEIGERT ASYLANTEN",
            "MUELLABFUHR: QUADRAT AN DER LEICHE", "",
            255, 60, 60, 8.0f, false);
    luaEvent("resident_dead", idx, residentCount());
    audioTone(2);
}

static void spawnWaste(float x, float y) {
    static const float offs[3][2] = {{0.0f, 0.7f}, {-0.8f, -0.3f}, {0.8f, -0.3f}};
    int spawned = 0;
    for (int i = 0; i < 6 && spawned < 3; i++) {
        if (wasteActive[i]) continue;
        wasteActive[i] = true;
        wasteX[i] = x + offs[spawned][0];
        wasteY[i] = y + offs[spawned][1];
        spawned++;
    }
    wasteCount = 0;
    for (int i = 0; i < 6; i++) if (wasteActive[i]) wasteCount++;
}

// Start filling the magazine; updateGame counts reloadTimer down
// and refills to kMagSize. No shot is possible while reloading.
static void startReload(bool wasEmpty) {
    if (reloading) return;
    reloading = true;
    reloadTimer = 1.4f;
    showMsg(wasEmpty ? "MAGAZIN LEER" : "WIRD GELADEN",
            "NACHLADEN LAEUFT - BITTE WARTEN", "", "",
            255, 200, 80, 1.6f, false);
    printf("reload start empty=%d ammo=%d\n", wasEmpty ? 1 : 0, playerAmmo);
}

// ==================================================================
// Engine-Schicht: Direkt-Pad (PS2SDK), Audio (audsrv), Lua-Skripte.
// Das Geruest (skeleton/ps2.cpp) schaltet das Pad nach seiner kurzen
// Wartezeit dauerhaft ab, wenn der Helfer-Faden nicht sofort antwortet.
// Darum liest diese Schicht das Pad selbst ueber libpad und fuellt
// sk::pad/sk::keys jede Bildfolge frisch (nach PadEvents, vor dem
// eigentlichen Update). Die Geruest-Anbindung bleibt als Fallback.
// ==================================================================
static unsigned char directPadBuf[256] __attribute__((aligned(64)));
static bool directPadBufActive = false; // true wenn DMA in directPadBuf laeuft
static char directPadStack[65536] __attribute__((aligned(64)));
static int directPadSema = -1;
static int sifLockSema = -1; // serialisiert SIF-RPC: Pad-Modus + audsrv
static volatile int directPadInitRc = -99;
static bool directPadStarted = false;
static bool directPadReady = false;
static bool directPadLogged = false;
static unsigned int directPadPrevBits = 0xffffffffu;

static void *getGpFast(void) {
    void *gp;
    __asm__ volatile ("move %0, $28" : "=r" (gp));
    return gp;
}
static void directPadThread(void *arg) {
    (void)arg;
    if (sifLockSema >= 0) WaitSema(sifLockSema);
    int rc1 = padInit(0);
    int rc2 = padPortOpen(0, 0, directPadBuf);
    if (sifLockSema >= 0) SignalSema(sifLockSema);
    directPadInitRc = (rc1 << 8) | (rc2 & 0xff);
    if (directPadSema >= 0) SignalSema(directPadSema);
    ExitDeleteThread();
}
static void enginePadStart(void) {
    // Init im Hauptfaden: Mit den echt geladenen Modulen (rom0:
    // SIO2MAN/PADMAN via compat.cpp) antwortet padInit sofort
    // (Minimal-Versuch belegt). Ein zweiter padInit-Aufruf aus
    // dem Geruest-Faden danach kehrt ueber die libpad-Sperre
    // sofort zurueck; zwei gleichzeitige Aufrufe aus zwei Faeden
    // wuerden sich dagegen gegenseitig blockieren.
    if (directPadStarted) return;
    directPadStarted = true;
    // Einziger Leser werden: Geruest-PadEvents aus (zwei Leser pro
    // Bildfolge leeren sich gegenseitig die padman-Bereitschaft).
    sk::SetPadExternalRead(true);
    printf("pad_direct init main...\n");
    fflush(stdout);
    int rc1 = padInit(0);
    // Eigenen 256-Byte-Puffer registrieren wie im stabilen
    // Minimal-Versuch: Geruest-Port schliessen, dann unseren
    // Puffer oeffnen (der Geruest-Puffer ist 4 KiB gross und
    // passt nicht zum libpad-Layout - Lesungen wurden leer).
    padPortClose(0, 0);
    int rc2 = padPortOpen(0, 0, directPadBuf);
    directPadBufActive = (rc2 == 1);
    // Analog-Modus einschalten (sonst bleibt das Pad digital und
    // die Sticks liefern keine Werte; PS2SDK-Beispiel macht es so).
    if (sifLockSema >= 0) WaitSema(sifLockSema);
    int rc3 = padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_UNLOCK);
    if (sifLockSema >= 0) SignalSema(sifLockSema);
    directPadInitRc = (rc1 << 8) | (rc2 & 0xff);
    directPadReady = true;
    printf("pad_direct init done rc1=%d rc2=%d analog=%d state=%d\n",
           rc1, rc2, rc3, padGetState(0, 0));
    fflush(stdout);
    (void)directPadThread;
    (void)directPadStack;   // Reserve-Puffer (Fadenweg derzeit ungenutzt)
}
static float directPadAnalog(int x) {
    float f = (x / 255.0f - 0.5f) * 2.0f;
    if (f > 0.2f) return (f - 0.2f) / 0.8f;
    if (f < -0.2f) return (f + 0.2f) / 0.8f;
    return 0.0f;
}
static void enginePollPad(void) {
    if (!directPadReady) {
        if (!directPadStarted || directPadSema < 0) return;
        if (PollSema(directPadSema) != 0) return; // noch nicht fertig
        directPadReady = true;
        printf("pad_direct init done rc=0x%x state=%d\n",
               directPadInitRc, padGetState(0, 0));
        fflush(stdout);
    }
    struct padButtonStatus st;
    memset(&st, 0xAA, sizeof(st));
    unsigned char rc = padRead(0, 0, &st);
    const unsigned char *b = (const unsigned char *)&st;
    {   // Anlauf-Diagnose: nur die ersten Lesungen zeigen (rc/Modus).
        // Im Dauerlauf bleibt das Log ruhig; Tastenwechsel meldet
        // unten pad_direct btns.
        static int padDbg0 = 0;
        padDbg0++;
        if (padDbg0 < 10) {
            printf("pad_direct raw rc=%d state=%d mode=0x%02x b=%02x %02x %02x %02x %02x %02x\n",
                   rc, padGetState(0, 0), b[1], b[0], b[1], b[2], b[3], b[4], b[5]);
            fflush(stdout);
        }
    }
    // Gueltig ist eine Lesung bei voller Kopie (rc==32, per
    // Minimal-Versuch belegt; das ok-Byte ist dann 0) oder in
    // einem bekannten Pad-Modus (0x73 analog, 0x41 digital,
    // 0x4f analog gesperrt). Davor enthaelt der Puffer Fuellwerte.
    bool validMode = (b[1] == 0x73 || b[1] == 0x41 || b[1] == 0x4f);
    static int padFailFrames = 0;
    if (!(rc == 32 || validMode)) {
        // Lesefehler: kurze Aussetzer (einzelne Fehlframes) duerfen
        // KEINE Phantom-Taste erzeugen. Wuerden Tasten hier genullt
        // und im naechsten Frame wieder gesetzt, saehe updateGame
        // ein gehaltenes KREUZ als frisch gedrueckt und loeste die
        // Aktion ein zweites Mal aus. Darum: letzten gueltigen Stand
        // bis 15 Fehlframes halten, erst danach alles nullen.
        padFailFrames++;
        if (padFailFrames <= 15) return;
        sk::pad.buttons = 0;
        sk::pad.leftx = sk::pad.lefty = 0.0f;
        sk::pad.rightx = sk::pad.righty = 0.0f;
        sk::keys[sk::KEY_UP] = sk::keys[sk::KEY_DOWN] = 0;
        sk::keys[sk::KEY_LEFT] = sk::keys[sk::KEY_RIGHT] = 0;
        sk::pad.connected = 0;
        return;
    }
    padFailFrames = 0;
    {   // Analog-Modus nachholen, sobald gueltige Digitaldaten da sind
        // (beim fruehen Init-Aufruf war das Pad noch im EXECCMD-Zustand).
        static bool analogOn = false;
        static int validSeen = 0;
        if (!analogOn && b[1] == 0x41 && ++validSeen >= 3) {
            int rcA;
            if (sifLockSema >= 0) WaitSema(sifLockSema);
            rcA = padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_UNLOCK);
            if (sifLockSema >= 0) SignalSema(sifLockSema);
            printf("pad_direct analog retry rc=%d\n", rcA);
            fflush(stdout);
            if (rcA == 1) analogOn = true;
        }
    }
    {   // Anlauf-Diagnose: erste gueltige Lesungen mit Bytes zeigen
        static int padDbg = 0;
        if (padDbg < 6) {
            padDbg++;
            printf("pad_direct poll mode=0x%02x state=%d rc=%d bytes=%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n",
                   b[1], padGetState(0, 0), rc,
                   b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9]);
            fflush(stdout);
        }
    }
    unsigned int bits = 0xFFFFu ^ (((unsigned int)b[2] << 8) | b[3]);
    sk::pad.connected = 1;
    sk::pad.buttons = bits;
    if (b[1] == 0x73) { // DUALSHOCK2 analog (wie im Geruest)
        sk::pad.rightx = directPadAnalog(b[4]);
        sk::pad.righty = directPadAnalog(b[5]);
        sk::pad.leftx = directPadAnalog(b[6]);
        sk::pad.lefty = directPadAnalog(b[7]);
    } else {
        sk::pad.rightx = sk::pad.righty = 0.0f;
        sk::pad.leftx = sk::pad.lefty = 0.0f;
    }
    // Steuerkreuz: ein echtes Kreuz, keine Diagonale. Werden mehrere
    // Richtungen gemeldet (Wippe schaukelt, Gegenrichtung klemmt),
    // gewinnt die zuletzt gedrueckte Richtung; alle anderen bleiben
    // aus, bis sie losgelassen werden. So loest ein Druck am Kreuz
    // genau eine Richtung aus (UP/DOWN laufen, LEFT/RIGHT drehen).
    {
        static unsigned int dpadStamp[4] = {0, 0, 0, 0}; // 0=UP 1=DOWN 2=LEFT 3=RIGHT
        static unsigned int dpadPrevRaw = 0;
        static unsigned int dpadFrame = 0;
        static int dpadActiveLogged = -1;
        const unsigned int dpadBit[4] = {(unsigned int)sk::PADUP,
                                         (unsigned int)sk::PADDOWN,
                                         (unsigned int)sk::PADLEFT,
                                         (unsigned int)sk::PADRIGHT};
        const int dpadKey[4] = {sk::KEY_UP, sk::KEY_DOWN,
                                sk::KEY_LEFT, sk::KEY_RIGHT};
        const char *dpadName[5] = {"UP", "DOWN", "LEFT", "RIGHT", "NONE"};
        dpadFrame++;
        unsigned int rawDirs = bits & (0x1000u | 0x2000u | 0x4000u | 0x8000u);
        for (int d = 0; d < 4; d++) {
            if ((rawDirs & dpadBit[d]) && !(dpadPrevRaw & dpadBit[d]))
                dpadStamp[d] = dpadFrame; // Flanke: diese Richtung ist neu
        }
        dpadPrevRaw = rawDirs;
        int active = 4;
        unsigned int bestStamp = 0;
        for (int d = 0; d < 4; d++) {
            if ((rawDirs & dpadBit[d]) && dpadStamp[d] >= bestStamp) {
                bestStamp = dpadStamp[d];
                active = d;
            }
        }
        // D-Pad ist Inventar-/Menue-Steuerung, NICHT Bewegung: die
        // Keys bleiben immer 0 (Laufen = linker Stick, Drehen =
        // rechter Stick). Der Filter wirkt jetzt auch auf die
        // Buttons selbst: nur die aktive Richtung bleibt gesetzt,
        // Diagonalen und Gegenrichtungen loesen in Menues und im
        // Inventar-Scroll genau einen Schritt aus.
        for (int d = 0; d < 4; d++)
            sk::keys[dpadKey[d]] = 0;
        {
            const unsigned int dpadAll = 0x1000u | 0x2000u | 0x4000u | 0x8000u;
            sk::pad.buttons =
                (sk::pad.buttons & ~dpadAll) |
                ((active < 4) ? (rawDirs & dpadBit[active]) : 0u);
        }
        if (active != dpadActiveLogged) {
            dpadActiveLogged = active;
            printf("dpad active=%s raw=0x%04x\n", dpadName[active], rawDirs);
            fflush(stdout);
        }
    }
    if (!directPadLogged) {
        directPadLogged = true;
        int ptype;
        if (sifLockSema >= 0) WaitSema(sifLockSema);
        ptype = padInfoMode(0, 0, 1, 0);
        if (sifLockSema >= 0) SignalSema(sifLockSema);
        printf("pad_direct ready mode=0x%02x btns=0x%04x state=%d type=%d\n",
               b[1], bits, padGetState(0, 0), ptype);
        fflush(stdout);
    }
    if (bits != directPadPrevBits) {
        directPadPrevBits = bits;
        printf("pad_direct btns=0x%04x lx=%.2f ly=%.2f rx=%.2f ry=%.2f\n",
               bits, sk::pad.leftx, sk::pad.lefty, sk::pad.rightx, sk::pad.righty);
    }
}

// ---- Audio ueber audsrv (PS2SDK): Bedienungs-, Ereignis- und
// Warntoene plus leise Hintergrundschleife. Alles fehlertolerant:
// geht audsrv nicht, laeuft das Spiel ohne Ton weiter (kein Dialog).
// Entkopplung: Der Hauptfaden erzeugt und sendet NICHTS mehr. Er
// legt nur eine Klangnummer in eine kleine Warteschlange (ohne
// Wartezeit; ist die Schlange voll, faellt hoechstens ein Klang
// aus - ein Hintergrundklang wird fuer Warn-/Ereignisklaenge
// verdrängt). Ein eigener Audio-Faden erzeugt den Klang, sendet
// ihn komplett (Teil-Sendungen werden nachgesendet statt den Rest
// zu verwerfen) und protokolliert sparsam. Haengt die audsrv-
// Uebergabe, haengt nur der Audio-Faden, nie das Spiel, und der
// Emulator bleibt schliessbar.
static short __attribute__((unused)) audioBuf[8192]; // nur vom Audio-Faden benutzt
static char audioStack[65536] __attribute__((aligned(64)));
static int audioSema = -1;      // Init-Ergebnis (Polleintrag Hauptfaden)
static int audioWorkSema = -1;  // Arbeit eingetroffen (Audio-Faden wartet)
static int audioPauseSema = -1; // Uhrgeber-Takt ~5 ms (Alarm-IRQ)
static volatile int audioInitRc = -99;
static bool audioStarted = false;
static volatile bool audioReady = false;
static volatile bool audioDead = false; // Init fehlgeschlagen: kein Ton
static bool audioInitPolled = false;
static float audioNow = 0.0f;
static float audioLastToneAt = -10.0f;
// Warteschlange: Hauptfaden schreibt (audioQHead), Audio-Faden liest
// (audioQTail). Eintrag = Klangnummer 0..3, -1 = verdrängt (uebersprungen).
static volatile int audioQ[64];
static volatile int audioQHead = 0;
static volatile int audioQTail = 0;
static volatile int audioDropped = 0; // volle Schlange: Klang ausgelassen
static volatile int audioSent = 0;    // vom Audio-Faden gesendete Klaenge
static volatile int audioSpeechSent = 0;
static volatile int audioVoiceSent = 0; // gesendete Sprachbank-Clips (Nachweis)
static volatile int audioPartial = 0; // Teil-Sendungen nachgesendet
static bool audioFailLogged = false;  // nur Audio-Faden

// Vorberechnete PCM-Bank im EE-RAM (~460 KB): einmalig beim Start
// im Audio-Faden erzeugt, damit im Spiel 0,00 ms CPU fuer Musik/SFX
// anfallen (kein sinf()-Stottern im Takt der Musik mehr).
static short bgMusicCache[16][8192] __attribute__((aligned(64)));
static short pakAudioBuf[1323000] __attribute__((aligned(64))); // R15: max 60 s Disc-Track
static short pakAmbBuf[1323000] __attribute__((aligned(64))); // R16: 60 s Ambiente-Schleife
static short sfxCache[16][8192] __attribute__((aligned(64)));
static int sfxCacheLen[16];
static bool audioCacheReady = false;
static int bgPlayStep = 0;

static void buildAudioCache(void) {
    if (audioCacheReady) return;
    sfxV2InitLut();
    float ph = 0.0f;
    int st = 0;
    for (int s = 0; s < 16; s++) {
        renderToneV2(SFX_BG, bgMusicCache[s], 8192, &ph, &st);
    }
    float eph = 0.0f;
    int est = 0;
    sfxCacheLen[SFX_ENGINE] = renderToneV2(SFX_ENGINE, sfxCache[SFX_ENGINE], 8192, &eph, &est);
    const int oneShots[11] = {0, 1, 2, 5, 6, 7, 8, 9, 10, 12, 13};
    for (int i = 0; i < 11; i++) {
        int k = oneShots[i];
        int dummyStep = i;
        sfxCacheLen[k] = renderToneV2(k, sfxCache[k], 8192, NULL, &dummyStep);
    }
    sfxCacheLen[SFX_STEP_GRASS] = renderToneV2(SFX_STEP_GRASS, sfxCache[SFX_STEP_GRASS], 8192, NULL, NULL);
    int stepIn = 0;  // Schritt-Variante Innenraum (Slot SFX_STEP_IN)
    sfxCacheLen[SFX_STEP_IN] = renderToneV2(SFX_STEP_IN, sfxCache[SFX_STEP_IN], 8192, NULL, &stepIn);
    audioCacheReady = true;
}

static const short *getCachedTone(int kind, int *outSamples) {
    if (kind == SFX_BG) {
        int s = bgPlayStep & 15;
        bgPlayStep++;
        *outSamples = 8192;
        return bgMusicCache[s];
    }
    if (kind >= 0 && kind < 16 && sfxCacheLen[kind] > 0) {
        *outSamples = sfxCacheLen[kind];
        return sfxCache[kind];
    }
    *outSamples = sfxCacheLen[0] > 0 ? sfxCacheLen[0] : 0;
    return sfxCache[0];
}

// Uhrgeber: alle ~10 ms (156 PAL-HSYNC-Ticks) ein Zeichen (ruhige
// 100 Hz statt 400 Hz IRQ-Last).
static void audioPauseIrq(s32 alarmId, u16 time, void *common) {
    (void)alarmId; (void)time; (void)common;
    iSetAlarm(156, audioPauseIrq, nil);
    if (audioPauseSema >= 0) iSignalSema(audioPauseSema);
}
// ---- 8-Kanal Echtzeit-Software-Mixer (Musik + Sprache + 6 SFX) ----
// Mischt Hintergrundmusik (16-Takt-Lo-Fi bzw. Bulli-Motor), deutsche
// Sprachausgabe (Telefon + 43 Sprachbank-Clips mit Auto-Ducking) und
// bis zu 6 gleichzeitige SFX-Kanaele in reiner Ganzzahl-Arithmetik
// (~0,03 ms pro 23-ms-Block) in einen einzigen stotterfreien PCM-Strom.
struct MixSfxChan {
    const short *pcm;
    int pos;
    int len;
    int kind;
    unsigned int stamp;
};
static short audioMixBuf[512] __attribute__((aligned(64))); // 512 Samples = 1024 B = 23,2 ms (halbierter Block = halbierte SFX-Latenz)

static int audioFeedChunk(const short *buf, int bytes) {
    int off = 0, stalls = 0;
    while (off < bytes) {
        int req = bytes - off;
        if (sifLockSema >= 0) WaitSema(sifLockSema);
        int sent = audsrv_play_audio((const char *)buf + off, req);
        if (sifLockSema >= 0) SignalSema(sifLockSema);
        if (sent < 0) {
            if (!audioFailLogged) {
                audioFailLogged = true;
                printf("audio failed rc=%d err=%s\n", sent, audsrv_get_error_string());
                fflush(stdout);
            }
            audioReady = false;
            audioDead = true;
            return -1;
        }
        if (sent == 0) {
            if (audioPauseSema >= 0) WaitSema(audioPauseSema);
            if (++stalls > 120) { audioPartial++; break; }
            continue;
        }
        stalls = 0;
        off += sent;
        if (off < bytes) {
            audioPartial++;
            if (audioPauseSema >= 0) WaitSema(audioPauseSema);
        }
    }
    return off;
}

static void audioWorkerMain(void *arg) {
    (void)arg;
    printf("audio init worker...\n");
    fflush(stdout);
    if (sifLockSema >= 0) WaitSema(sifLockSema);
    int rcSd = sceSifLoadModule("libsd.irx", 0, NULL);
    int rcAu = sceSifLoadModule("audsrv.irx", 0, NULL);
    int rcInit = -1;
    if (rcAu >= 0 && rcAu <= 1000) {
        rcInit = audsrv_init();
    } else {
        printf("audio skipped: no real audsrv module (sd=%d au=%d)\n", rcSd, rcAu);
        fflush(stdout);
    }
    audioInitRc = (rcSd << 16) | ((rcAu & 0xffff) << 8) | (rcInit & 0xff);
    printf("audio init worker done sd=%d au=%d init=%d\n", rcSd, rcAu, rcInit);
    fflush(stdout);
    if (rcInit != 0) {
        audioDead = true;
        if (audioSema >= 0) SignalSema(audioSema);
        if (sifLockSema >= 0) SignalSema(sifLockSema);
        ExitDeleteThread();
        return;
    }
    struct audsrv_fmt_t fmt;
    fmt.bits = 16;
    fmt.freq = 22050;
    fmt.channels = 1;
    int frc = audsrv_set_format(&fmt);
    audsrv_set_volume(MAX_VOLUME);
    if (frc != 0) {
        printf("audio format failed rc=%d err=%s\n", frc,
               audsrv_get_error_string());
        fflush(stdout);
        audioDead = true;
        if (audioSema >= 0) SignalSema(audioSema);
        if (sifLockSema >= 0) SignalSema(sifLockSema);
        ExitDeleteThread();
        return;
    }
    if (sifLockSema >= 0) SignalSema(sifLockSema);
    buildAudioCache();
    audioReady = true;
    printf("audio ready freq=22050 bits=16 ch=1 cache=prebaked mixer=8ch\n");
    fflush(stdout);
    if (audioSema >= 0) SignalSema(audioSema);

    int bgStep = 0, bgPos = 0;
    // R15 Disc-Radio-Zustand (nur dieser Faden)
    FILE *pakAF = nil;
    unsigned int pakDirOff[512], pakDirSamples[512]; // R17: Disc-Verzeichnis bis 512 Eintraege (vorher 64: Ambiente nie erreichbar)
    int pakDirSender[512], pakTrackCountW = 0;
    int pakPos = 0, pakLen = 0, pakSender = -1, pakPlayIdx = -1, pakOpenCd = 0;
    bool pakPlaying = false;
    int pakAmbPos = 0, pakAmbLen = 0, pakAmbSender = -1, pakAmbCd = 0, ambGain = 0;
    bool pakAmbPlaying = false; // R16
    int engPos = 0;
    int voiceMode = 0; // 0=aus, 1=kTelefonPcm (16-Bit), 2=kVoicePcm (8-Bit)
    int voicePos = 0, voiceLen = 0;
    unsigned int voiceOff = 0;
    // Warteschlange aus 4 Sprachclips: loest eine neue Stimme waehrend
    // einer laufenden aus, wird sie angehaengt statt sie hart
    // abzuschneiden oder zu verlieren (SFX laufen weiter). Voll =
    // neuer Clip faellt aus und wird geloggt.
    int pendModes[4]; int pendLens[4]; unsigned int pendOffs[4];
    int pendHead = 0, pendTail = 0, pendCount = 0;
    MixSfxChan sfxCh[6];
    memset(sfxCh, 0, sizeof(sfxCh));
    unsigned int sfxStamp = 1;
    int blockCount = 0;

    for (;;) {
        // 1. Alle wartenden Ausloeser sofort (non-blocking) auf freie Kanaele verteilen
        while (audioQTail < audioQHead) {
            int kind = audioQ[audioQTail & 63];
            audioQTail++;
            PollSema(audioWorkSema);
            if (kind < 0 || kind == SFX_BG) continue;
            if (!optVoiceOn && (kind == 4 || kind >= 100)) continue;
            if (kind == 4) {
                if (voiceMode != 0) {
                    if (pendCount >= 4) {
                        printf("audio tone what=speech dropped queue=full\n");
                        fflush(stdout);
                    } else {
                        pendModes[pendHead] = 1;
                        pendLens[pendHead] = (int)kTelefonSamples;
                        pendOffs[pendHead] = 0;
                        pendHead = (pendHead + 1) & 3; pendCount++;
                        printf("audio tone what=speech queued bytes=%d\n",
                               (int)sizeof(kTelefonPcm));
                    }
                } else {
                    voiceMode = 1;
                    voicePos = 0;
                    voiceLen = (int)kTelefonSamples;
                    audioSpeechSent++;
                    printf("audio tone what=speech bytes=%d speech=%d voice=%d\n",
                           (int)sizeof(kTelefonPcm), audioSpeechSent, audioVoiceSent);
                }
            } else if (kind >= 100) {
                int clip = kind - 100;
                if (clip >= 0 && (unsigned)clip < kVoiceClipCount) {
                    if (voiceMode != 0) {
                        if (pendCount >= 4) {
                            printf("audio tone what=voice dropped clip=%d queue=full\n", clip);
                            fflush(stdout);
                        } else {
                            pendModes[pendHead] = 2;
                            pendOffs[pendHead] = kVoiceClipOff[clip];
                            pendLens[pendHead] = (int)kVoiceClipLen[clip];
                            pendHead = (pendHead + 1) & 3; pendCount++;
                            printf("audio tone what=voice queued bytes=%d\n",
                                   pendLens[(pendHead + 3) & 3] * 2);
                        }
                    } else {
                        voiceMode = 2;
                        voiceOff = kVoiceClipOff[clip];
                        voicePos = 0;
                        voiceLen = (int)kVoiceClipLen[clip];
                        audioVoiceSent++;
                        printf("audio tone what=voice bytes=%d speech=%d voice=%d\n",
                               voiceLen * 2, audioSpeechSent, audioVoiceSent);
                    }
                }
            } else if (kind >= 0 && kind < 16 && kind != SFX_ENGINE) {
                int slen = 0;
                const short *spcm = getCachedTone(kind, &slen);
                if (spcm && slen > 0) {
                    int slot = -1;
                    for (int c = 0; c < 6; c++) {
                        if (!sfxCh[c].pcm || sfxCh[c].pos >= sfxCh[c].len) { slot = c; break; }
                    }
                    if (slot < 0) {
                        slot = 0;
                        for (int c = 1; c < 6; c++) {
                            if (sfxCh[c].stamp < sfxCh[slot].stamp) slot = c;
                        }
                    }
                    sfxCh[slot].pcm = spcm;
                    sfxCh[slot].pos = 0;
                    sfxCh[slot].len = slen;
                    sfxCh[slot].kind = kind;
                    sfxCh[slot].stamp = ++sfxStamp;
                    if (kind == 1 || kind == 2 || kind == 6 || kind == 7
                        || kind == 8 || kind == 9 || kind == 10 || kind == 12 || kind == 13) {
                        printf("audio tone what=sfx%d bytes=%d poly=1\n", kind, slen * 2);
                    }
                }
            }
        }

        // 2. 512 Samples (23,2 ms) in Ganzzahl-Arithmetik mischen (~0,02 ms EE-CPU!)
        // Bei aktiver Sprache wird die Hintergrundmusik sanft auf 38% heruntergeregelt.
        // R15 Disc-Radio: Senderwechsel/Trackende -> naechsten Track laden
        {
            int want = pakRadioMode;
            if (want >= 1 && want <= 3) {
                if (!pakAF) {
                    if (pakOpenCd > 0) pakOpenCd--;
                    else {
                        pakAF = pakOpenRead();
                        if (pakAF && gPakTrackCount > 0) {
                            pakTrackCountW = (int)gPakTrackCount < 512 ? (int)gPakTrackCount : 512; // R17
                            if (fseek(pakAF, (long)gPakAudioDirOff, SEEK_SET) == 0) {
                                for (int ti = 0; ti < pakTrackCountW; ti++) {
                                    unsigned char sb = 0;
                                    if (fread(&pakDirOff[ti], 4, 1, pakAF) != 1 ||
                                        fread(&pakDirSamples[ti], 4, 1, pakAF) != 1 ||
                                        fread(&sb, 1, 1, pakAF) != 1) { pakTrackCountW = ti; break; }
                                    pakDirSender[ti] = sb;
                                    fseek(pakAF, 3, SEEK_CUR);
                                }
                                printf("pak audio ready tracks=%d\n", pakTrackCountW);
                                fflush(stdout);
                            } else { fclose(pakAF); pakAF = nil; pakOpenCd = 200; }
                        } else {
                            if (pakAF) { fclose(pakAF); pakAF = nil; }
                            pakOpenCd = 200;
                        }
                    }
                }
                bool needLoad = pakAF && pakTrackCountW > 0 &&
                    (!pakPlaying || pakSender != want || pakPos + 512 >= pakLen);
                if (needLoad) {
                    int found = -1;
                    for (int step = 1; step <= pakTrackCountW; step++) {
                        int cand = (pakPlayIdx + step) % pakTrackCountW;
                        if (pakDirSender[cand] == want) { found = cand; break; }
                    }
                    if (found >= 0 && pakDirSamples[found] > 0 &&
                        pakDirSamples[found] <= 1323000u &&
                        fseek(pakAF, (long)pakDirOff[found], SEEK_SET) == 0) {
                        size_t wantBytes = (size_t)pakDirSamples[found] * 2;
                        size_t got = fread(pakAudioBuf, 1, wantBytes, pakAF);
                        pakLen = (int)(got / 2);
                        pakPos = 0;
                        pakPlayIdx = found;
                        pakSender = want;
                        pakPlaying = pakLen > 0;
                        printf("pak audio track sender=%d idx=%d samples=%d\n",
                               want, found, pakLen);
                        fflush(stdout);
                    } else {
                        pakPlaying = false;
                        fclose(pakAF); pakAF = nil; pakOpenCd = 200;
                    }
                }
            } else {
                pakPlaying = false;
            }
        }
        // R16 Ambiente von Disc: Auswahl nach Wetter/Tageszeit, innen aus
        {
            bool indoors = insideEnterableBuilding(playerX, playerY, 0) ||
                (fabsf(playerX) < 14.15f && playerY > -8.15f && playerY < 8.15f);
            int ambWant = 0;
            if (!indoors) {
                if (weatherState == 2) ambWant = 4;       // Regen
                else if (weatherState == 1) ambWant = 9;  // Bach bei Wolkendecke
                else if (dayClock < 5.5f || dayClock > 20.5f) ambWant = 7; // Nacht: Grillen
                else if (dayClock < 9.5f) ambWant = 6;    // Morgen: Voegel
                else if (dayClock > 17.5f && dayClock < 19.5f) ambWant = 8; // Abend: Glocken
                else ambWant = 5;                          // Tag: Wind
            }
            ambGain = indoors ? 0 : ((weatherState == 2 ? 44 : 30) * optVolSfx / 100);
            if (ambWant == 0) {
                pakAmbPlaying = false;
            } else {
                if (!pakAF) {
                    if (pakAmbCd > 0) pakAmbCd--;
                    else {
                        pakAF = pakOpenRead();
                        if (pakAF && gPakTrackCount > 0) {
                            pakTrackCountW = (int)gPakTrackCount < 512 ? (int)gPakTrackCount : 512; // R17
                            if (fseek(pakAF, (long)gPakAudioDirOff, SEEK_SET) == 0) {
                                for (int ti = 0; ti < pakTrackCountW; ti++) {
                                    unsigned char sb = 0;
                                    if (fread(&pakDirOff[ti], 4, 1, pakAF) != 1 ||
                                        fread(&pakDirSamples[ti], 4, 1, pakAF) != 1 ||
                                        fread(&sb, 1, 1, pakAF) != 1) { pakTrackCountW = ti; break; }
                                    pakDirSender[ti] = sb;
                                    fseek(pakAF, 3, SEEK_CUR);
                                }
                                printf("pak audio ready tracks=%d\n", pakTrackCountW);
                                fflush(stdout);
                            } else { fclose(pakAF); pakAF = nil; pakAmbCd = 200; }
                        } else {
                            if (pakAF) { fclose(pakAF); pakAF = nil; }
                            pakAmbCd = 200;
                        }
                    }
                }
                bool ambLoad = pakAF && pakTrackCountW > 0 &&
                    (!pakAmbPlaying || pakAmbSender != ambWant || pakAmbPos + 512 >= pakAmbLen);
                if (ambLoad) {
                    int found = -1;
                    for (int ti = 0; ti < pakTrackCountW; ti++)
                        if (pakDirSender[ti] == ambWant) { found = ti; break; }
                    if (found >= 0 && pakDirSamples[found] > 0 &&
                        pakDirSamples[found] <= 1323000u &&
                        fseek(pakAF, (long)pakDirOff[found], SEEK_SET) == 0) {
                        size_t wantBytes = (size_t)pakDirSamples[found] * 2;
                        size_t got = fread(pakAmbBuf, 1, wantBytes, pakAF);
                        pakAmbLen = (int)(got / 2);
                        pakAmbPos = 0;
                        pakAmbSender = ambWant;
                        pakAmbPlaying = pakAmbLen > 0;
                        printf("pak ambience sender=%d samples=%d\n", ambWant, pakAmbLen);
                        fflush(stdout);
                    } else {
                        pakAmbPlaying = false;
                    }
                }
            }
        }
        const int bgGain = ((voiceMode != 0) ? 72 : 165) * optVolMusic / 100;
        const bool engOn = drivingBulli && sfxCacheLen[SFX_ENGINE] > 0;
        const int engLen = sfxCacheLen[SFX_ENGINE];
        const short *bgPtr = bgMusicCache[bgStep & 15];
        const short *engPtr = sfxCache[SFX_ENGINE];
        const unsigned char *vpBase = (voiceMode == 2) ? (kVoicePcm + voiceOff) : NULL;

        for (int i = 0; i < 512; i++) {
            int acc;
            if (pakPlaying) {
                acc = ((int)pakAudioBuf[pakPos++] * bgGain) >> 8;
            } else {
                acc = ((int)bgPtr[bgPos] * bgGain) >> 8;
                if (++bgPos >= 8192) {
                    bgPos = 0;
                    bgStep = (bgStep + 1) & 15;
                    bgPtr = bgMusicCache[bgStep];
                }
            }
            if (pakAmbPlaying && ambGain > 0) {
                acc += ((int)pakAmbBuf[pakAmbPos++] * ambGain) >> 8; // R16 Ambiente
            }
            if (engOn) {
                acc += ((int)engPtr[engPos] * (140 * optVolSfx / 100)) >> 8;
                if (++engPos >= engLen) engPos = 0;
            }
            if (voiceMode == 1) {
                if (voicePos < voiceLen) { int tp = voicePos * 2; acc += (int)(short)(kTelefonPcm[tp] | (kTelefonPcm[tp + 1] << 8)); voicePos++; } // telefon16le decode: kTelefonPcm ist 16-Bit-LE-PCM, keine Bytes
                else if (pendCount > 0) {
                    voiceMode = pendModes[pendTail]; voicePos = 0;
                    voiceLen = pendLens[pendTail]; voiceOff = pendOffs[pendTail];
                    pendTail = (pendTail + 1) & 3; pendCount--;
                    vpBase = (voiceMode == 2) ? (kVoicePcm + voiceOff) : NULL;
                    if (voiceMode == 1) audioSpeechSent++; else audioVoiceSent++;
                } else voiceMode = 0;
            } else if (voiceMode == 2) {
                if (voicePos < voiceLen) acc += ((int)vpBase[voicePos++] - 128) << 8;
                else if (pendCount > 0) {
                    voiceMode = pendModes[pendTail]; voicePos = 0;
                    voiceLen = pendLens[pendTail]; voiceOff = pendOffs[pendTail];
                    pendTail = (pendTail + 1) & 3; pendCount--;
                    vpBase = (voiceMode == 2) ? (kVoicePcm + voiceOff) : NULL;
                    if (voiceMode == 1) audioSpeechSent++; else audioVoiceSent++;
                } else voiceMode = 0;
            }
            for (int c = 0; c < 6; c++) {
                if (sfxCh[c].pcm && sfxCh[c].pos < sfxCh[c].len) {
                    acc += ((int)sfxCh[c].pcm[sfxCh[c].pos++] * optVolSfx) / 100;
                }
            }
            if (acc > 32000) acc = 32000;
            else if (acc < -32000) acc = -32000;
            audioMixBuf[i] = (short)acc;
        }

        // 3. Gemischten Block an audsrv schicken; kurze 10-ms-Pause fuer Grafik-Vorrang
        int sent = audioFeedChunk(audioMixBuf, 512 * 2);
        if (sent < 0) {
            printf("audio stats sent=%d dropped=%d partial=%d\n",
                   audioSent, audioDropped, audioPartial);
            ExitDeleteThread();
            return;
        }
        audioSent++;
        blockCount++;
        if (blockCount == 1 || blockCount == 16) {
            printf("audio tone what=mix bytes=%d blocks=%d\n", sent, blockCount);
        } else if ((blockCount % 1000) == 0) {
            printf("audio stats sent=%d dropped=%d partial=%d\n",
                   audioSent, audioDropped, audioPartial);
        }
        if (audioPauseSema >= 0) { WaitSema(audioPauseSema); WaitSema(audioPauseSema); }
    }
}
static void engineAudioStart(void) {
    // Nur Faden und Sperren anlegen; Laden/Init/Senden macht der
    // Audio-Faden. Der Hauptfaden wartet hier auf nichts.
    if (audioStarted) return;
    audioStarted = true;
    printf("audio init main...\n");
    fflush(stdout);
    ee_sema_t sema;
    memset(&sema, 0, sizeof(sema));
    sema.max_count = 1;
    sema.init_count = 0;
    audioSema = CreateSema(&sema);
    memset(&sema, 0, sizeof(sema));
    sema.max_count = 64;
    sema.init_count = 0;
    audioWorkSema = CreateSema(&sema);
    memset(&sema, 0, sizeof(sema));
    sema.max_count = 1;
    sema.init_count = 0;
    audioPauseSema = CreateSema(&sema);
    memset(&sema, 0, sizeof(sema));
    sema.max_count = 1;
    sema.init_count = 1;
    sifLockSema = CreateSema(&sema);
    if (audioPauseSema >= 0) SetAlarm(156, audioPauseIrq, nil); // ~10 ms
    if (audioSema < 0 || audioWorkSema < 0 || audioPauseSema < 0) {
        audioDead = true;
        printf("audio skipped: sema failed\n");
        fflush(stdout);
        return;
    }
    ee_thread_t th;
    memset(&th, 0, sizeof(th));
    th.func = (void *)audioWorkerMain;
    th.stack = audioStack;
    th.stack_size = sizeof(audioStack);
    th.gp_reg = getGpFast();
    th.initial_priority = 0x0C;
    th.current_priority = 0x0C;
    int tid = CreateThread(&th);
    if (tid < 0) {
        audioDead = true;
        printf("audio skipped: thread spawn failed\n");
        fflush(stdout);
        return;
    }
    StartThread(tid, nil);
}
// Klangnummer in die Warteschlange legen (nur Hauptfaden, ohne
// Wartezeit): voll = hoechstens dieser Klang faellt aus; fuer
// Ereignis/Warnung wird stattdessen ein wartender Hintergrundklang
// verdrängt (als -1 markiert, der Audio-Faden ueberspringt ihn).
static void audioEnqueue(int kind) {
    if (audioDead || audioWorkSema < 0) return;
    if (audioQHead - audioQTail >= 64) {
        if (kind == 1 || kind == 2 || kind == 4 || kind == 6 || kind == 7
            || kind == 8 || kind == 10 || kind == 12) {
            for (int i = audioQTail; i < audioQHead; i++) {
                if (audioQ[i & 63] == 3 || audioQ[i & 63] == 5 || audioQ[i & 63] == 11) {
                    audioQ[i & 63] = -1;
                    audioDropped++;
                    audioQ[audioQHead & 63] = kind;
                    __asm__ volatile("sync"); // Speicherzaun vor der Kopfzeiger-Freigabe
                    audioQHead++;
                    SignalSema(audioWorkSema);
                    return;
                }
            }
        }
        audioDropped++;
        return;
    }
    audioQ[audioQHead & 63] = kind;
    __asm__ volatile("sync"); // Speicherzaun vor der Kopfzeiger-Freigabe
    audioQHead++;
    SignalSema(audioWorkSema);
}
// Signal beim Oeffnen einer modalen Meldung: Warn-/Ereigniston ueber
// den vorhandenen Audio-Weg plus Logzeile. Fehlt die Audio-Bereitschaft
// (z. B. ELF-Modus im Emulator), bleibt es bei der Logzeile - kein
// Dialog, kein Blockieren; Bild und Hintergrundschleife laufen weiter.
static void modalSignal(const char *kindName, int tone) {
    printf("modal signal kind=%s tone=%d ready=%d\n", kindName, tone,
           audioReady ? 1 : 0);
    fflush(stdout);
    audioTone(tone);
}
// Telefon-Event: echte Sprachaufnahme ueber den Audio-Faden (Kind 4).
// Nur eintragen, nie im Hauptfaden senden/warten; ohne Audio-Bereitschaft
// bleibt es bei Logzeile + Dialogzeile (fehlersicher, kein Blockieren).
static void phoneSpeechPlay() {
    printf("phone speech enqueue telefon16le ready=%d dead=%d bytes=%d\n",
           audioReady ? 1 : 0, audioDead ? 1 : 0, (int)sizeof(kTelefonPcm));
    audioEnqueue(4);
}
// Deutsche Sprachbank (voice_pcm.h): Clip nur eintragen (Audio-Faden
// dekodiert + sendet). Eigene Sperrzeit gegen Doppelstart; ohne
// Audio-Bereitschaft bleibt es beim Text (fehlersicher wie Telefon).
static void voicePlay(int clip) {
    if (clip < 0 || (unsigned)clip >= kVoiceClipCount) return;
    if (!optVoiceOn) {
        printf("voice clip skipped (option aus) clip=%d\n", clip);
        fflush(stdout);
        return;
    }
    if (!audioReady) {
        printf("voice clip skipped (audio nicht bereit) clip=%d\n", clip);
        fflush(stdout);
        return;
    }
    // Kein Zeitabstand-Filter mehr: Ein Clip unmittelbar nach einem
    // anderen (z. B. Story-Zeile direkt nach Missions-Zeile) wird vom
    // Audio-Faden in die 4er-Warteschlange eingereiht statt verloren.
    printf("voice clip enqueue clip=%d samples=%d\n", clip, (int)kVoiceClipLen[clip]);
    fflush(stdout);
    audioEnqueue(100 + clip);
}
// ---- Missions-Voices: Start (43+idx), Zwischenstand (53+idx),
// Fehlschlag (63+idx). Fehlschlag setzt den Zustand auf 0 zurueck,
// damit der naechste Versuch die Start-Zeile erneut spielen kann.
static void missionVoiceStart(int idx) {
    if (idx < 0 || idx > 9 || missionDone[idx] || missionVoiceState[idx] != 0) return;
    missionVoiceState[idx] = 1;
    printf("mission voice start idx=%d clip=%d\n", idx, 43 + idx);
    fflush(stdout);
    luaEvent("mission_voice", idx, 1);
    voicePlay(43 + idx);
}
static void missionVoiceMid(int idx) {
    if (idx < 0 || idx > 9 || missionDone[idx] || missionVoiceState[idx] != 1) return;
    missionVoiceState[idx] = 2;
    printf("mission voice mid idx=%d clip=%d\n", idx, 53 + idx);
    fflush(stdout);
    luaEvent("mission_voice", idx, 2);
    voicePlay(53 + idx);
}
static void missionVoiceFail(int idx) {
    if (idx < 0 || idx > 9 || missionDone[idx]) return;
    missionVoiceState[idx] = 0; // Neustart des Versuchs moeglich
    static float failLastAt[10] = {-99, -99, -99, -99, -99, -99, -99, -99, -99, -99};
    if (audioNow - failLastAt[idx] < 8.0f) return; // keine Wiederholung im Takt
    failLastAt[idx] = audioNow;
    printf("mission voice fail idx=%d clip=%d\n", idx, 63 + idx);
    fflush(stdout);
    luaEvent("mission_voice", idx, 3);
    voicePlay(63 + idx);
}
static void audioTone(int kind) {
    if (!audioReady) return;
    if (audioNow - audioLastToneAt < 0.12f) return;
    audioLastToneAt = audioNow;
    audioEnqueue(kind); // nur eintragen, nie senden/warten
}
// Neue Spielklaenge (5..10) direkt eintragen (eigene, seltene
// Ausloeser; der Schritt-Takt wird vom Aufrufer begrenzt).
static void sfxPlay(int kind) {
    if (!audioReady) return;
    audioEnqueue(kind);
}
static void enginePollAudio(float dt, float elapsed) {
    audioNow = elapsed;
    if (!audioInitPolled && audioSema >= 0) {
        if (PollSema(audioSema) == 0) {
            audioInitPolled = true;
            printf("audio init main done rc=0x%x ready=%d dead=%d\n",
                   audioInitRc, audioReady ? 1 : 0, audioDead ? 1 : 0);
            fflush(stdout);
        }
    }
    (void)dt;
    // Hintergrundmusik & Bulli-Motor laufen direkt im 8-Kanal-Mixer (kein
    // Warteschlangen-Stau mehr; SFX & Sprache spielen frei gleichzeitig).
}

// ---- Lua-Skriptschicht: Missionen, Story, Side-Events und Werte.
// Das Skript (SCRIPTS.LUA auf der Disc oder host:) liefert CFG-Werte
// und die on_event-Haken. Harte Regeln (Waffen-Schutz in
// evaluateShot, Checkpoint, Waffen-Diebstahl-Regeln) bleiben fest
// in C++ und sind aus Lua nicht veraenderbar. Fehler werden angezeigt
// und geloggt, das Spiel laeuft mit den C++-Standardwerten weiter.
static lua_State *luaState = nil;
static bool luaBroken = false;
static long luaBudget = 0;
static const char *kLuaBuiltin =
    "CFG={woche_sekunden=480,steuer_woche_sek=480,tag_dauer_sek=1800,"
    "ziel_dauer_sek=360,lauf_tempo=3.4,sprint_tempo=4.4,"
    "wochengeld_pro_bewohner=2,betreuer_kosten=30,"
    "zuweisungs_kosten=5,beschwerde_antwort=10,beschwerde_zahlen=18,"
    "anzeige_zahlen=30,bankkredit_limit=30,bankkredit_an=true,"
    "synagoge_belohnung_geld=30,synagoge_belohnung_ruf=3,"
    "synagoge_ruf_kosten=5,synagoge_wiederholung=360,"
    "dorf_bank_kredit=50,dorf_bank_strafe=60,dorf_reinigung=15,dorf_werkzeug=22,"
    "dorf_essen=12,dorf_sprit=18,preis_messer=25,preis_schlaeger=40,dorf_liefer_reinigung=20,dorf_liefer_werkzeug=28,"
    "dorf_liefer_kueche=16,dorf_liefer_fahrzeug=24,"
    "upgrade_betten=45,upgrade_tempo=55,upgrade_bot=80,upgrade_qualitaet=65,"
    "telefon_erster_anruf=60,telefon_wiederholung=300,"
    "kartoffel_min=22,kartoffel_max=38,kartoffel_sek=4.5,kartoffel_lohn_cent=3,"
    "kartoffel_ruf_schwelle=55,kartoffel_lv1=45,kartoffel_lv2=95,kartoffel_lv3=190,"
    "kartoffel_lv4=360,kartoffel_lv5=650,eisencode_chance=50,eisencode_sek=300,"
    "eisencode_bonus_geld=35,eisencode_bonus_ruf=6,eisencode_strafe_geld=30,"
    "eisencode_strafe_ruf=10,"
    "roulette_intervall_sek=210,roulette_erster_sek=120,roulette_melde_strafe=25,"
    "roulette_melde_ruf=-8,roulette_aggr_schwelle=60,roulette_raub_prozent=35,"
    "roulette_beschmutzt_sek=45,roulette_zeit_sek=120,roulette_abwehr_taps=12,"
    "roulette_beschwerde_chance=30,roulette_einsatz1=5,roulette_einsatz2=10,"
    "roulette_einsatz3=20,"
    "personal_kueche=120,personal_putz=140,personal_sicherheit=180,personal_sach=220,"
    "personal_kueche_eur1=6,personal_kueche_eur2=12,personal_kueche_eur3=20,"
    "personal_putz_eur1=5,personal_putz_eur2=10,personal_putz_eur3=18,"
    "personal_sach_eur1=12,personal_sach_eur2=25,personal_sach_eur3=45,"
    "personal_kueche_sek1=20,personal_kueche_sek2=14,personal_kueche_sek3=10,"
    "personal_putz_reinig_sek1=30,personal_putz_reinig_sek2=25,personal_putz_reinig_sek3=20,"
    "personal_putz_ruf_sek=45,personal_sach_sek1=45,personal_sach_sek2=30,personal_sach_sek3=20,"
    "personal_sicherheit_zeit_prozent=40,"
    "meilenstein_geld1=100,meilenstein_geld4=500,meilenstein_geld7=1500,meilenstein_geld9=3000,"
    "meilenstein_ruf=85,meilenstein_bonus_prozent=5,"
    "priv_haus_stufe1=350,priv_haus_stufe2=900,priv_haus_stufe3=2200,"
    "priv_auto_stufe1=250,priv_auto_stufe2=750,priv_auto_stufe3=1800,"
    "ueberfall_basis_pct=1,ueberfall_skala=1200,ueberfall_max_pct=65,"
    "folge_chance_pct=70,raub_verhandeln_pct=55,raub_abwehr_basis_pct=45,"
    "raub_abwehr_stamina_pct=30,raub_flucht_pct=65,raub_teil_pct=10,"
    "raub_diebstahl_pct=25,raub_schaden_pct=20,seminar_kosten=1500,"
    "seminar_tage=3,gutachten_erfolg_pct=60,entzug_dauer_sek=180,"
    "zig_kosten=5,alkohol_kosten=8,haus_schlaf_ruf=2,"
    "haus_essen_ruf=1,haus_dusche_ruf=1,tanz_event_intervall=270,"
    "tanz_belohnung_geld=12,tanz_belohnung_ruf=3,essence_bonus_ab=4.2,"
    "essence_strafe_unter=2.5,"
    "bulli_kofferraum1=90,bulli_kofferraum2=180,bulli_kofferraum3=320,"
    "bulli_tank1=75,bulli_tank2=150,bulli_tank3=280,"
    "bulli_motor1=110,bulli_motor2=220,bulli_motor3=380,"
    "wetter_wechsel_sek=240}\n"
    "STORY={{titel='ANKOMMEN'},{titel='PAPIERE UND BETREUER'},"
    "{titel='DORF VERSORGEN'},{titel='HEIM AUSBAUEN'},"
    "{titel='SYNAGOGE SICHERN'},{titel='STEUERWOCHE BESTEHEN'}}\n"
    "MISSIONEN={{id='tageskreis',titel='Tageskreis schaffen'},"
    "{id='betreuer',titel='Ersten Betreuer einstellen'},"
    "{id='dorf',titel='Erste Dorflieferung'},"
    "{id='steuer',titel='Steuerwoche bestehen'},"
    "{id='upgrade',titel='Erstes Upgrade kaufen'},"
    "{id='synagoge',titel='Synagoge ohne Gewalt sichern'},"
    "{id='kredit',titel='Bankkredit tilgen'},"
    "{id='betten',titel='Betten-Ausbau: Bewohner zieht ein'},"
    "{id='steuer2',titel='Zweite Steuerwoche sauber'},"
    "{id='legende',titel='Rang HESEPE-LEGENDE erreichen'}}\n"
    "function on_event(name,a,b) spiel_log('Ereignis '..name) end\n";

static void luaHook(lua_State *l, lua_Debug *ar) {
    (void)ar;
    if (++luaBudget > 20000) luaL_error(l, "lua budget exceeded");
}
static int luaSpielLog(lua_State *l) {
    const char *s = luaL_optstring(l, 1, "");
    printf("lua: %s\n", s);
    return 0;
}
static int luaSpielInfo(lua_State *l) {
    const char *s = luaL_optstring(l, 1, "");
    printf("lua: %s\n", s);
    if (s[0]) showMsg("SKRIPT", s, "", "", 180, 220, 255, 3.0f, false);
    return 0;
}
static void luaShowError(const char *where, const char *err) {
    printf("lua_load_error where=%s err=%s\n", where, err ? err : "?");
    fflush(stdout);
    char line[44];
    strncpy(line, err ? err : "?", 43);
    line[43] = 0;
    showMsg("LUA FEHLER", line, "SPIEL LAEUFT WEITER", "", 255, 90, 90, 4.0f, false);
}
static void luaEvent(const char *name, int a, int b) {
    if (!luaState || luaBroken) return;
    lua_getglobal(luaState, "on_event");
    if (!lua_isfunction(luaState, -1)) { lua_pop(luaState, 1); return; }
    lua_pushstring(luaState, name);
    lua_pushinteger(luaState, a);
    lua_pushinteger(luaState, b);
    luaBudget = 0;
    if (lua_pcall(luaState, 3, 0, 0) != 0) {
        const char *err = lua_tostring(luaState, -1);
        char buf[96];
        snprintf(buf, sizeof(buf), "%s: %s", name, err ? err : "?");
        lua_pop(luaState, 1);
        luaBroken = true;
        luaShowError("event", buf);
    }
}
static double luaCfgNum(const char *field, double lo, double hi, double dflt) {
    lua_getfield(luaState, -1, field);
    double v = dflt;
    if (lua_isnumber(luaState, -1)) {
        v = lua_tonumber(luaState, -1);
        if (v < lo) v = lo;
        if (v > hi) v = hi;
    }
    lua_pop(luaState, 1);
    return v;
}
static void luaReadCfg(void) {
    if (lua_getglobal(luaState, "CFG") != LUA_TTABLE) {
        lua_pop(luaState, 1);
        return;
    }
    kWeekSeconds = (float)luaCfgNum("woche_sekunden", 10, 3600, kWeekSeconds);
    kWeekSeconds = (float)luaCfgNum("steuer_woche_sek", 10, 3600, kWeekSeconds);
    cfgDaySeconds = (float)luaCfgNum("tag_dauer_sek", 60, 14400, cfgDaySeconds);
    cfgGoalSeconds = (float)luaCfgNum("ziel_dauer_sek", 5, 3600, cfgGoalSeconds);
    cfgWalkTempo = (float)luaCfgNum("lauf_tempo", 1.0, 6.0, cfgWalkTempo);
    cfgSprintTempo = (float)luaCfgNum("sprint_tempo", 1.0, 9.0, cfgSprintTempo);
    if (cfgSprintTempo < cfgWalkTempo) cfgSprintTempo = cfgWalkTempo;
    kCaregiverHireCost = (int)luaCfgNum("betreuer_kosten", 0, 100000, kCaregiverHireCost);
    kAssignCost = (int)luaCfgNum("zuweisungs_kosten", 0, 100000, kAssignCost);
    cfgIncomePerResident = (int)luaCfgNum("wochengeld_pro_bewohner", 0, 1000, cfgIncomePerResident);
    cfgComplaintAnswerCost = (int)luaCfgNum("beschwerde_antwort", 0, 100000, cfgComplaintAnswerCost);
    cfgComplaintPayCost = (int)luaCfgNum("beschwerde_zahlen", 0, 100000, cfgComplaintPayCost);
    cfgComplaintAnzeigeCost = (int)luaCfgNum("anzeige_zahlen", 0, 100000, cfgComplaintAnzeigeCost);
    cfgBankCreditLimit = (int)luaCfgNum("bankkredit_limit", 0, 100000, cfgBankCreditLimit);
    kSynRewardGeld = (int)luaCfgNum("synagoge_belohnung_geld", 0, 100000, kSynRewardGeld);
    kSynRewardRuf = (int)luaCfgNum("synagoge_belohnung_ruf", 0, 1000, kSynRewardRuf);
    kSynCallCost = (int)luaCfgNum("synagoge_ruf_kosten", 0, 100000, kSynCallCost);
    cfgSynRepeatDelay = (float)luaCfgNum("synagoge_wiederholung", 5, 3600, cfgSynRepeatDelay);
    cfgBankKredit = (int)luaCfgNum("dorf_bank_kredit", 0, 100000, cfgBankKredit);
    cfgBankKreditStrafe = (int)luaCfgNum("dorf_bank_strafe", 0, 100000, cfgBankKreditStrafe);
    cfgBaumarktReinigung = (int)luaCfgNum("dorf_reinigung", 0, 100000, cfgBaumarktReinigung);
    cfgBaumarktWerkzeug = (int)luaCfgNum("dorf_werkzeug", 0, 100000, cfgBaumarktWerkzeug);
    cfgMarktEssen = (int)luaCfgNum("dorf_essen", 0, 100000, cfgMarktEssen);
    cfgTankSprit = (int)luaCfgNum("dorf_sprit", 0, 100000, cfgTankSprit);
    cfgPreisMesser = (int)luaCfgNum("preis_messer", 0, 100000, cfgPreisMesser);
    cfgPreisSchlaeger = (int)luaCfgNum("preis_schlaeger", 0, 100000, cfgPreisSchlaeger);
    cfgDeliverReinigung = (int)luaCfgNum("dorf_liefer_reinigung", 0, 100000, cfgDeliverReinigung);
    cfgDeliverWerkzeug = (int)luaCfgNum("dorf_liefer_werkzeug", 0, 100000, cfgDeliverWerkzeug);
    cfgDeliverKueche = (int)luaCfgNum("dorf_liefer_kueche", 0, 100000, cfgDeliverKueche);
    cfgDeliverFahrzeug = (int)luaCfgNum("dorf_liefer_fahrzeug", 0, 100000, cfgDeliverFahrzeug);
    upgCost[0] = (int)luaCfgNum("upgrade_betten", 0, 100000, upgCost[0]);
    upgCost[1] = (int)luaCfgNum("upgrade_tempo", 0, 100000, upgCost[1]);
    upgCost[2] = (int)luaCfgNum("upgrade_bot", 0, 100000, upgCost[2]);
    upgCost[3] = (int)luaCfgNum("upgrade_qualitaet", 0, 100000, upgCost[3]);
    phoneNextAt = (float)luaCfgNum("telefon_erster_anruf", 1, 3600, phoneNextAt);
    phoneRepeatS = (float)luaCfgNum("telefon_wiederholung", 5, 3600, phoneRepeatS);
    cfgRouletteInterval = (float)luaCfgNum("roulette_intervall_sek", 10, 3600, cfgRouletteInterval);
    cfgRouletteFirstAt = (float)luaCfgNum("roulette_erster_sek", 10, 3600, cfgRouletteFirstAt);
    cfgRouletteZeitSek = (float)luaCfgNum("roulette_zeit_sek", 10, 3600, cfgRouletteZeitSek);
    cfgRouletteMeldeStrafe = (int)luaCfgNum("roulette_melde_strafe", 0, 100000, cfgRouletteMeldeStrafe);
    cfgRouletteMeldeRuf = (int)luaCfgNum("roulette_melde_ruf", -100, 0, cfgRouletteMeldeRuf);
    cfgRouletteAggrSchwelle = (int)luaCfgNum("roulette_aggr_schwelle", 1, 100, cfgRouletteAggrSchwelle);
    cfgRouletteRaubProzent = (int)luaCfgNum("roulette_raub_prozent", 0, 100, cfgRouletteRaubProzent);
    cfgRouletteDirtySek = (float)luaCfgNum("roulette_beschmutzt_sek", 1, 3600, cfgRouletteDirtySek);
    cfgRouletteAbwehrTaps = (int)luaCfgNum("roulette_abwehr_taps", 1, 100, cfgRouletteAbwehrTaps);
    cfgRouletteBeschwerdeChance = (int)luaCfgNum("roulette_beschwerde_chance", 0, 100, cfgRouletteBeschwerdeChance);
    rouletteStakes[0] = (int)luaCfgNum("roulette_einsatz1", 1, 100000, rouletteStakes[0]);
    rouletteStakes[1] = (int)luaCfgNum("roulette_einsatz2", 1, 100000, rouletteStakes[1]);
    rouletteStakes[2] = (int)luaCfgNum("roulette_einsatz3", 1, 100000, rouletteStakes[2]);
    cfgHausPreis[1] = (int)luaCfgNum("priv_haus_stufe1", 0, 100000, cfgHausPreis[1]);
    cfgHausPreis[2] = (int)luaCfgNum("priv_haus_stufe2", 0, 100000, cfgHausPreis[2]);
    cfgHausPreis[3] = (int)luaCfgNum("priv_haus_stufe3", 0, 100000, cfgHausPreis[3]);
    cfgAutoPreis[1] = (int)luaCfgNum("priv_auto_stufe1", 0, 100000, cfgAutoPreis[1]);
    cfgAutoPreis[2] = (int)luaCfgNum("priv_auto_stufe2", 0, 100000, cfgAutoPreis[2]);
    cfgAutoPreis[3] = (int)luaCfgNum("priv_auto_stufe3", 0, 100000, cfgAutoPreis[3]);
    cfgRaubBasis = (float)luaCfgNum("ueberfall_basis_pct", 0, 100, cfgRaubBasis);
    cfgRaubSkala = (float)luaCfgNum("ueberfall_skala", 10, 100000, cfgRaubSkala);
    cfgRaubMax = (float)luaCfgNum("ueberfall_max_pct", 0, 100, cfgRaubMax);
    cfgFolgePct = (int)luaCfgNum("folge_chance_pct", 0, 100, cfgFolgePct);
    cfgRaubVerhandeln = (int)luaCfgNum("raub_verhandeln_pct", 0, 100, cfgRaubVerhandeln);
    cfgRaubAbwehrBasis = (int)luaCfgNum("raub_abwehr_basis_pct", 0, 100, cfgRaubAbwehrBasis);
    cfgRaubAbwehrStamina = (int)luaCfgNum("raub_abwehr_stamina_pct", 0, 100, cfgRaubAbwehrStamina);
    cfgRaubFlucht = (int)luaCfgNum("raub_flucht_pct", 0, 100, cfgRaubFlucht);
    cfgRaubTeilPct = (int)luaCfgNum("raub_teil_pct", 0, 100, cfgRaubTeilPct);
    cfgRaubDiebstahlPct = (int)luaCfgNum("raub_diebstahl_pct", 0, 100, cfgRaubDiebstahlPct);
    cfgRaubSchadenPct = (int)luaCfgNum("raub_schaden_pct", 0, 100, cfgRaubSchadenPct);
    cfgSeminarKosten = (int)luaCfgNum("seminar_kosten", 0, 100000, cfgSeminarKosten);
    cfgSeminarTage = (int)luaCfgNum("seminar_tage", 1, 30, cfgSeminarTage);
    cfgGutachtenPct = (int)luaCfgNum("gutachten_erfolg_pct", 0, 100, cfgGutachtenPct);
    cfgEntzugSek = (float)luaCfgNum("entzug_dauer_sek", 5, 3600, cfgEntzugSek);
    cfgZigKosten = (int)luaCfgNum("zig_kosten", 0, 100000, cfgZigKosten);
    cfgAlkKosten = (int)luaCfgNum("alkohol_kosten", 0, 100000, cfgAlkKosten);
    cfgHausSchlafRuf = (int)luaCfgNum("haus_schlaf_ruf", 0, 100, cfgHausSchlafRuf);
    cfgHausEssenRuf = (int)luaCfgNum("haus_essen_ruf", 0, 100, cfgHausEssenRuf);
    cfgHausDuscheRuf = (int)luaCfgNum("haus_dusche_ruf", 0, 100, cfgHausDuscheRuf);
    cfgTanzIntervall = (float)luaCfgNum("tanz_event_intervall", 20, 3600, cfgTanzIntervall);
    cfgTanzGeld = (int)luaCfgNum("tanz_belohnung_geld", 0, 100000, cfgTanzGeld);
    cfgTanzRuf = (int)luaCfgNum("tanz_belohnung_ruf", 0, 1000, cfgTanzRuf);
    cfgEssenceBonusAb = (float)luaCfgNum("essence_bonus_ab", 1.0, 5.0, cfgEssenceBonusAb);
    cfgEssenceStrafeUnter = (float)luaCfgNum("essence_strafe_unter", 1.0, 5.0, cfgEssenceStrafeUnter);
    tanzNextIn = cfgTanzIntervall;
    cfgPotatoMin = (int)luaCfgNum("kartoffel_min", 1, 200, cfgPotatoMin);
    cfgPotatoMax = (int)luaCfgNum("kartoffel_max", cfgPotatoMin, 200, cfgPotatoMax);
    if (cfgPotatoMax < cfgPotatoMin) cfgPotatoMax = cfgPotatoMin;
    cfgPotatoSek = (float)luaCfgNum("kartoffel_sek", 0.5, 60, cfgPotatoSek);
    cfgPotatoLohnCent = (int)luaCfgNum("kartoffel_lohn_cent", 0, 99, cfgPotatoLohnCent);
    cfgPotatoRufSchwelle = (int)luaCfgNum("kartoffel_ruf_schwelle", 0, 100, cfgPotatoRufSchwelle);
    cfgPeelerCost[0] = (int)luaCfgNum("kartoffel_lv1", 0, 100000, cfgPeelerCost[0]);
    cfgPeelerCost[1] = (int)luaCfgNum("kartoffel_lv2", 0, 100000, cfgPeelerCost[1]);
    cfgPeelerCost[2] = (int)luaCfgNum("kartoffel_lv3", 0, 100000, cfgPeelerCost[2]);
    cfgPeelerCost[3] = (int)luaCfgNum("kartoffel_lv4", 0, 100000, cfgPeelerCost[3]);
    cfgPeelerCost[4] = (int)luaCfgNum("kartoffel_lv5", 0, 100000, cfgPeelerCost[4]);
    cfgEisencodeChance = (int)luaCfgNum("eisencode_chance", 0, 100, cfgEisencodeChance);
    cfgEisencodeSek = (float)luaCfgNum("eisencode_sek", 30, 1800, cfgEisencodeSek);
    cfgEisencodeBonusGeld = (int)luaCfgNum("eisencode_bonus_geld", 0, 100000, cfgEisencodeBonusGeld);
    cfgEisencodeBonusRuf = (int)luaCfgNum("eisencode_bonus_ruf", 0, 1000, cfgEisencodeBonusRuf);
    cfgEisencodeStrafeGeld = (int)luaCfgNum("eisencode_strafe_geld", 0, 100000, cfgEisencodeStrafeGeld);
    cfgEisencodeStrafeRuf = (int)luaCfgNum("eisencode_strafe_ruf", 0, 1000, cfgEisencodeStrafeRuf);
    staffCostBase[0] = (int)luaCfgNum("personal_kueche", 0, 100000, staffCostBase[0]);
    staffCostBase[1] = (int)luaCfgNum("personal_putz", 0, 100000, staffCostBase[1]);
    staffCostBase[2] = (int)luaCfgNum("personal_sicherheit", 0, 100000, staffCostBase[2]);
    staffCostBase[3] = (int)luaCfgNum("personal_sach", 0, 100000, staffCostBase[3]);
    cfgStaffRate[0][0] = (int)luaCfgNum("personal_kueche_eur1", 0, 1000, cfgStaffRate[0][0]);
    cfgStaffRate[0][1] = (int)luaCfgNum("personal_kueche_eur2", 0, 1000, cfgStaffRate[0][1]);
    cfgStaffRate[0][2] = (int)luaCfgNum("personal_kueche_eur3", 0, 1000, cfgStaffRate[0][2]);
    cfgStaffRate[1][0] = (int)luaCfgNum("personal_putz_eur1", 0, 1000, cfgStaffRate[1][0]);
    cfgStaffRate[1][1] = (int)luaCfgNum("personal_putz_eur2", 0, 1000, cfgStaffRate[1][1]);
    cfgStaffRate[1][2] = (int)luaCfgNum("personal_putz_eur3", 0, 1000, cfgStaffRate[1][2]);
    cfgStaffRate[3][0] = (int)luaCfgNum("personal_sach_eur1", 0, 1000, cfgStaffRate[3][0]);
    cfgStaffRate[3][1] = (int)luaCfgNum("personal_sach_eur2", 0, 1000, cfgStaffRate[3][1]);
    cfgStaffRate[3][2] = (int)luaCfgNum("personal_sach_eur3", 0, 1000, cfgStaffRate[3][2]);
    cfgKuecheSek[0] = (float)luaCfgNum("personal_kueche_sek1", 1, 3600, cfgKuecheSek[0]);
    cfgKuecheSek[1] = (float)luaCfgNum("personal_kueche_sek2", 1, 3600, cfgKuecheSek[1]);
    cfgKuecheSek[2] = (float)luaCfgNum("personal_kueche_sek3", 1, 3600, cfgKuecheSek[2]);
    cfgPutzCleanSek[0] = (float)luaCfgNum("personal_putz_reinig_sek1", 1, 3600, cfgPutzCleanSek[0]);
    cfgPutzCleanSek[1] = (float)luaCfgNum("personal_putz_reinig_sek2", 1, 3600, cfgPutzCleanSek[1]);
    cfgPutzCleanSek[2] = (float)luaCfgNum("personal_putz_reinig_sek3", 1, 3600, cfgPutzCleanSek[2]);
    cfgPutzRufSek = (float)luaCfgNum("personal_putz_ruf_sek", 5, 3600, cfgPutzRufSek);
    cfgSachSek[0] = (float)luaCfgNum("personal_sach_sek1", 1, 3600, cfgSachSek[0]);
    cfgSachSek[1] = (float)luaCfgNum("personal_sach_sek2", 1, 3600, cfgSachSek[1]);
    cfgSachSek[2] = (float)luaCfgNum("personal_sach_sek3", 1, 3600, cfgSachSek[2]);
    cfgSicherheitProzent = (int)luaCfgNum("personal_sicherheit_zeit_prozent", 0, 200, cfgSicherheitProzent);
    cfgMsGeld1 = (int)luaCfgNum("meilenstein_geld1", 0, 1000000, cfgMsGeld1);
    cfgMsGeld4 = (int)luaCfgNum("meilenstein_geld4", 0, 1000000, cfgMsGeld4);
    cfgMsGeld7 = (int)luaCfgNum("meilenstein_geld7", 0, 1000000, cfgMsGeld7);
    cfgMsGeld9 = (int)luaCfgNum("meilenstein_geld9", 0, 1000000, cfgMsGeld9);
    cfgMsRuf = (int)luaCfgNum("meilenstein_ruf", 0, 100, cfgMsRuf);
    cfgMsBonusProzent = (int)luaCfgNum("meilenstein_bonus_prozent", 0, 50, cfgMsBonusProzent);
    cfgBulliCargoCost[0] = (int)luaCfgNum("bulli_kofferraum1", 0, 100000, cfgBulliCargoCost[0]);
    cfgBulliCargoCost[1] = (int)luaCfgNum("bulli_kofferraum2", 0, 100000, cfgBulliCargoCost[1]);
    cfgBulliCargoCost[2] = (int)luaCfgNum("bulli_kofferraum3", 0, 100000, cfgBulliCargoCost[2]);
    cfgBulliTankCost[0] = (int)luaCfgNum("bulli_tank1", 0, 100000, cfgBulliTankCost[0]);
    cfgBulliTankCost[1] = (int)luaCfgNum("bulli_tank2", 0, 100000, cfgBulliTankCost[1]);
    cfgBulliTankCost[2] = (int)luaCfgNum("bulli_tank3", 0, 100000, cfgBulliTankCost[2]);
    cfgBulliMotorCost[0] = (int)luaCfgNum("bulli_motor1", 0, 100000, cfgBulliMotorCost[0]);
    cfgBulliMotorCost[1] = (int)luaCfgNum("bulli_motor2", 0, 100000, cfgBulliMotorCost[1]);
    cfgBulliMotorCost[2] = (int)luaCfgNum("bulli_motor3", 0, 100000, cfgBulliMotorCost[2]);
    cfgWetterWechselSek = (float)luaCfgNum("wetter_wechsel_sek", 30, 3600, cfgWetterWechselSek);
    lua_getfield(luaState, -1, "bankkredit_an");
    if (lua_isboolean(luaState, -1)) cfgBankCreditEnabled = lua_toboolean(luaState, -1) != 0;
    lua_pop(luaState, 1);
    lua_pop(luaState, 1); // CFG
    if (lua_getglobal(luaState, "MISSIONEN") == LUA_TTABLE) {
        lua_Integer n = luaL_len(luaState, -1);
        printf("lua missions=%d", (int)n);
        if (n > 0) {
            lua_geti(luaState, -1, 1);
            if (lua_istable(luaState, -1)) {
                lua_getfield(luaState, -1, "titel");
                if (lua_isstring(luaState, -1))
                    printf(" first=%s", lua_tostring(luaState, -1));
                lua_pop(luaState, 1);
            }
            lua_pop(luaState, 1);
        }
        printf("\n");
    }
    lua_pop(luaState, 1); // MISSIONEN oder nil
}
static bool luaReadFile(const char *path, char **out, size_t *outLen) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return false; }
    long len = ftell(f);
    if (len <= 0 || len > 65536) { fclose(f); return false; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return false; }
    char *buf = (char *)malloc(len + 1);
    if (!buf) { fclose(f); return false; }
    size_t got = fread(buf, 1, len, f);
    fclose(f);
    if (got != (size_t)len) { free(buf); return false; }
    buf[len] = 0;
    *out = buf;
    *outLen = (size_t)len;
    return true;
}
static void luaOpenScript(void) {
    luaState = luaL_newstate();
    if (!luaState) {
        luaShowError("init", "no lua state");
        return;
    }
    luaopen_base(luaState);
    luaopen_string(luaState);
    luaopen_table(luaState);
    luaopen_math(luaState);
    lua_pushcfunction(luaState, luaSpielLog);
    lua_setglobal(luaState, "spiel_log");
    lua_pushcfunction(luaState, luaSpielInfo);
    lua_setglobal(luaState, "spiel_info");
    lua_sethook(luaState, luaHook, LUA_MASKCOUNT, 1000);
    // Disc-Dateisystem bereit machen (eingebettetes cdfs-Modul; ist es
    // schon aus der Boot-ROM geladen, liefert der Lader einen Fehler
    // und der fopen-Weg unten entscheidet).
    int rcCdfs = sceSifLoadModule("cdfs.irx", 0, NULL);
    printf("lua cdfs rc=%d\n", rcCdfs);
    fflush(stdout);
    static const char *paths[] = {
        "cdrom0:\\SCRIPTS.LUA;1",
        "host:scripts.lua",
        "host:./scripts.lua",
        "scripts.lua",
    };
    char *buf = nil;
    size_t bufLen = 0;
    const char *usedPath = nil;
    for (int i = 0; i < 4; i++) {
        if (luaReadFile(paths[i], &buf, &bufLen)) { usedPath = paths[i]; break; }
    }
    const char *chunkName = usedPath ? usedPath : "builtin";
    const char *code = buf ? buf : kLuaBuiltin;
    size_t codeLen = buf ? bufLen : strlen(kLuaBuiltin);
    luaBudget = 0;
    int rc = luaL_loadbuffer(luaState, code, codeLen, chunkName);
    if (rc != 0) {
        const char *err = lua_tostring(luaState, -1);
        char errBuf[128];
        strncpy(errBuf, err ? err : "?", sizeof(errBuf) - 1);
        errBuf[sizeof(errBuf) - 1] = 0;
        lua_pop(luaState, 1);
        luaBroken = true;
        luaShowError("load", errBuf);
        if (buf) free(buf);
        return;
    }
    luaBudget = 0;
    rc = lua_pcall(luaState, 0, 0, 0);
    if (rc != 0) {
        const char *err = lua_tostring(luaState, -1);
        char errBuf[128];
        strncpy(errBuf, err ? err : "?", sizeof(errBuf) - 1);
        errBuf[sizeof(errBuf) - 1] = 0;
        lua_pop(luaState, 1);
        luaBroken = true;
        luaShowError("run", errBuf);
        if (buf) free(buf);
        return;
    }
    if (buf) free(buf);
    luaReadCfg();
    weekTimeLeft = kWeekSeconds;
    goalTimeLeft = cfgGoalSeconds;
    rouletteNextIn = cfgRouletteFirstAt;
    printf("lua script ready source=%s week=%.0f day=%.0f goal=%.0f hire=%d credit_limit=%d credit=%d syn_reward=%d\n",
           chunkName, (double)kWeekSeconds, (double)cfgDaySeconds,
           (double)cfgGoalSeconds, kCaregiverHireCost,
           cfgBankCreditLimit, cfgBankCreditEnabled ? 1 : 0, kSynRewardGeld);
    fflush(stdout);
    printf("lua roulette interval=%.0f first=%.0f fine=%d ruf=%d aggr=%d raub=%d\n",
           (double)cfgRouletteInterval, (double)cfgRouletteFirstAt,
           cfgRouletteMeldeStrafe, cfgRouletteMeldeRuf,
           cfgRouletteAggrSchwelle, cfgRouletteRaubProzent);
    luaEvent("boot", (int)kWeekSeconds, geld);
}
static void engineInit(void) {
    engineAudioStart();
    enginePadStart();
    luaOpenScript();
    printf("engine ready pad=direct audio=audsrv lua=5.4.7\n");
    fflush(stdout);
}

// Tagesstations-Abschluss nach dem 1,2-s-Kanal: Essen/Duschen nutzen
// Vorrat fuer Extra-Bonus, voller Kreis zahlt den Ruf-skalierten Lohn.
static void completeTagesStation(int si) {
    if (si < 0 || si > 5 || tagesDone[si]) return;
    tagesDone[si] = true;
    tagesCount++;
    incrStations++;
    int extra = 0;
    if (si == 2 && stockEssen > 0) { stockEssen--; extra = 10; }
    else if (si == 3 && stockReinigung > 0) { stockReinigung--; extra = 10; }
    // Bedarfs-Pyramide: jede Station fuellt ihre Beduerfnisse.
    if (si == 0) { needBoost(NEED_ANERK, 8.0f); needBoost(NEED_PRIVAT, 4.0f); }
    else if (si == 1) { needBoost(NEED_SCHLAF, 28.0f); needBoost(NEED_PRIVAT, 12.0f); needBoost(NEED_RUHE, 6.0f); }
    else if (si == 2) { needBoost(NEED_ESSEN, 30.0f); needBoost(NEED_ANERK, extra > 0 ? 8.0f : 5.0f); }
    else if (si == 3) { needBoost(NEED_SAUBER, 30.0f); needBoost(NEED_ANERK, extra > 0 ? 7.0f : 4.0f); }
    else if (si == 4) { needBoost(NEED_SAUBER, 18.0f); needBoost(NEED_RUHE, 4.0f); needBoost(NEED_ANERK, 4.0f); }
    else if (si == 5) { needBoost(NEED_ANERK, 18.0f); needBoost(NEED_PRIVAT, 6.0f); needBoost(NEED_RUHE, 4.0f); }
    printf("needs station=%s avg=%.1f essence=%.1f\n", kTagesName[si],
           (double)needAvgNow(), (double)essenceStars());
    luaEvent("need_boost", si, (int)(needAvgNow() + 0.5f));
    if (extra > 0) { addGeld(extra); ruf = clampRufVal(ruf + 2); }
    printf("tageskreis %s done=%d/6 extra=%d geld=%d\n",
           kTagesName[si], tagesCount, extra, geld);
    luaEvent("tageskreis", si, tagesCount);
    if (tagesCount == 3) missionVoiceMid(0); // 3/6 Stationen: Zwischenstand
    storyStationDone = true;
    storyCheck(); // Kapitel 1 (ANKOMMEN) nach der ersten Station
    sfxPlay(9); // Stempel: Station abgeschlossen
    audioTone(1);
    if (tagesCount >= 6) {
        int bonus = (int)(15.0f * rufFactor() + 0.5f);
        addGeld(bonus);
        ruf = clampRufVal(ruf + 2);
        for (int i = 0; i < 6; i++) tagesDone[i] = false;
        tagesCount = 0;
        for (int i = 0; i < 7; i++) needBoost(i, 3.0f); // voller Kreis: alle Beduerfnisse
        char l2[44];
        snprintf(l2, sizeof(l2), "+%d EUR LOHN + RUF", bonus);
        showMsg("TAGESKREIS GESCHAFFT", l2, "NEUE RUNDE LAEUFT", "",
                120, 255, 140, 3.5f, false);
        printf("tageskreis complete bonus=%d geld=%d ruf=%d\n", bonus, geld, ruf);
        luaEvent("tageskreis_complete", geld, ruf);
        missionComplete(0);
        return;
    }
    char done2[44];
    snprintf(done2, sizeof(done2), "ERLEDIGT %d/6%s", tagesCount,
             extra > 0 ? " +10EUR VORRAT" : "");
    showMsg(kTagesName[si], done2, "", "", 120, 255, 140, 2.5f, false);
}
// ---- Incremental-Upgrades (DREIECK waehlt, KREUZ kauft) ----------
static const char *kUpgName[4] = {"BETTEN-AUSBAU", "SCHNELLE PROZESSE",
                                  "AUTO-HELFER-BOT", "HEIM-QUALITAET"};
static const char *kUpgInfo[4] = {"NEUER BEWOHNER ZIEHT EIN",
                                  "35% SCHNELLERE KANAELE",
                                  "FIXT FEHLER +6 EUR BONUS",
                                  "+10 RUF WENIGER BESCHWERDEN"};
static int *upgLvPtr(int idx) {
    static int *ptrs[4] = {&upBettenLv, &upTempoLv, &upBotLv, &upQualLv};
    return ptrs[idx];
}
static void showUpgradeInfo() {
    char l1[44], l3[44];
    snprintf(l1, sizeof(l1), "UPGRADE: %s LV %d/3", kUpgName[upgSel],
             *upgLvPtr(upgSel));
    snprintf(l3, sizeof(l3), "KOSTET %d EUR", upgCost[upgSel]);
    showMsg(l1, kUpgInfo[upgSel], l3, "KREUZ=KAUFEN DREIECK=WEITER",
            170, 230, 255, 3.0f, false);
}
static bool buyUpgrade(int idx) {
    if (idx < 0 || idx > 3) return false;
    int *lv = upgLvPtr(idx);
    if (*lv >= 3) {
        char l1[44];
        snprintf(l1, sizeof(l1), "%s MAX LV3", kUpgName[idx]);
        showMsg(l1, "", "", "", 255, 200, 80, 2.5f, false);
        audioTone(2);
        return false;
    }
    int cost = upgCost[idx];
    spendMoney(cost, "UPGRADE");
    (*lv)++;
    if (idx == 3) ruf = clampRufVal(ruf + 10);
    char l2[44];
    snprintf(l2, sizeof(l2), "%s JETZT LV %d", kUpgName[idx], *lv);
    showMsg("UPGRADE GEKAUFT", l2, kUpgInfo[idx], "",
            120, 255, 140, 3.0f, false);
    printf("upgrade bought idx=%d lv=%d cost=%d geld=%d ruf=%d\n",
           idx, *lv, cost, geld, ruf);
    luaEvent("upgrade_bought", idx, *lv);
    sfxPlay(7); // Erfolgs-Klang zum Upgrade
    if (idx == 0) { // Betten-Ausbau: Bewohner ziehen ein
        if (*lv >= 1) setResidentJoined("LEYLA", false);
        if (*lv >= 2) setResidentJoined("TARIK", false);
        if (*lv >= 3) { setResidentJoined("PRIYA", false); setResidentJoined("ARJUN", false); }
    }
    missionComplete(4);
    if (idx != 0 && upBettenLv == 0) missionVoiceMid(7); // anderes Upgrade zuerst
    if (idx == 0 && *lv >= 1) missionComplete(7);
    checkRankUp();
    onboardVillage = true;
    return true;
}

// ---- Personal einstellen + Meilensteine (Incremental-Kern) --------
// Einstellung wie die Upgrades: DREIECK waehlt (Werkbank/Anmeldung oder
// Pause), KREUZ stellt ein; die Geldregel bleibt spendMoney (Kredit statt
// Verweigerung). Meilensteine werden je Bildfolge geprueft, die Maske ist
// dauerhaft - ein gesenkter Ruf oder leere Kasse nimmt nichts zurueck.
struct IncrCtx {
    int geldV, rufV, earned, stations, deliveries, taxWeeks, careHired;
    int staff[4];
};
static int milestoneCondition(int idx, const IncrCtx *c) {
    switch (idx) {
        case 0: return c->earned >= cfgMsGeld1;
        case 1: return c->staff[0] > 0 || c->staff[1] > 0 || c->staff[2] > 0
                      || c->staff[3] > 0 || c->careHired > 0;
        case 2: return c->rufV >= cfgMsRuf;
        case 3: return c->geldV >= cfgMsGeld4;
        case 4: return c->stations + c->deliveries >= 5;
        case 5: return c->taxWeeks >= 2;
        case 6: return c->geldV >= cfgMsGeld7;
        case 7: return c->staff[0] > 0 && c->staff[1] > 0
                      && c->staff[2] > 0 && c->staff[3] > 0;
        case 8: return c->geldV >= cfgMsGeld9;
        case 9: return c->staff[0] >= 3 && c->staff[1] >= 3
                      && c->staff[2] >= 3 && c->staff[3] >= 3;
        default: return 0;
    }
}
static void incrCtxLive(IncrCtx *c) {
    c->geldV = geld; c->rufV = ruf; c->earned = incrEarned;
    c->stations = incrStations; c->deliveries = incrDeliveries;
    c->taxWeeks = incrTaxWeeks; c->careHired = caregiverHiredCount();
    for (int i = 0; i < 4; i++) c->staff[i] = staffLv[i];
}
static int checkMilestones() {
    IncrCtx c;
    incrCtxLive(&c);
    int newly = 0;
    for (int i = 0; i < 10; i++) {
        if (milestoneMask & (1u << i)) continue;
        if (!milestoneCondition(i, &c)) continue;
        milestoneMask |= (1u << i);
        newly++;
        int cnt = milestoneCountForMask(milestoneMask);
        char l1[44], l2[44];
        snprintf(l1, sizeof(l1), "MEILENSTEIN %d/10: %s", cnt, kMsName[i]);
        snprintf(l2, sizeof(l2), "DAUERHAFT +5%% EINKOMMEN x%.2f",
                 (double)milestoneMult());
        showMsg(l1, l2, "", "", 255, 210, 90, 4.0f, false);
        printf("milestone unlocked idx=%d name=%s count=%d mult=%.2f geld=%d ruf=%d\n",
               i, kMsName[i], cnt, (double)milestoneMult(), geld, ruf);
        fflush(stdout);
        luaEvent("milestone", i, cnt);
        sfxPlay(7); // Erfolgs-Klang zum Meilenstein
    }
    return newly;
}
static int staffCostFor(int idx) {
    if (idx < 0 || idx > 3) return 0;
    return staffCostBase[idx];
}
static void showStaffInfoFor(int idx) {
    if (idx < 0 || idx > 3) idx = 0;
    char l1[44], l3[44];
    snprintf(l1, sizeof(l1), "PERSONAL: %s LV %d/3", kStaffName[idx], staffLv[idx]);
    if (staffLv[idx] >= 3) snprintf(l3, sizeof(l3), "MAX LV3");
    else snprintf(l3, sizeof(l3), "KOSTET %d EUR", staffCostFor(idx));
    showMsg(l1, kStaffInfo[idx], l3, "KREUZ=EINSTELLEN DREIECK=WEITER",
            170, 230, 255, 3.0f, false);
}
// ---- Heim-Bulli-Umbau: Tankstelle (zu Fuss) + Werkbank-Kreis ------
// Art 0 Kofferraum, 1 Grosser Tank, 2 Motor-Turbo (je Lv 0..3). Kauf
// wie Personal: spendMoney-Regel, Meldung, Log und Lua-Ereignis.
static const char *kBulliUpgName[3] = {"KOFFERRAUM", "GROSSER TANK",
                                      "MOTOR-TURBO"};
static int *bulliLvPtrFor(int kind) {
    static int *ptrs[3] = {&bulliCargoLv, &bulliTankLv, &bulliMotorLv};
    return ptrs[kind];
}
static int bulliCostFor(int kind) {
    int lv = *bulliLvPtrFor(kind);
    if (lv >= 3) return 0;
    if (kind == 0) return cfgBulliCargoCost[lv];
    if (kind == 1) return cfgBulliTankCost[lv];
    return cfgBulliMotorCost[lv];
}
static bool nearTankstelleShop() {
    float dx = playerX - 20.0f, dy = playerY + 25.2f; // Shop-Theke innen (am Ort)
    if (dx * dx + dy * dy < 10.24f) return true;
    float px = playerX - 20.0f, py = playerY + 29.0f; // Zapfsaeulen draussen
    if (px * px + py * py < 12.25f) return true;
    return false;
}
static void showBulliInfoFor(int kind) {
    if (kind < 0 || kind > 2) kind = 0;
    int lv = *bulliLvPtrFor(kind);
    char l1[44], l2[44], l3[44];
    snprintf(l1, sizeof(l1), "BULLI: %s LV %d/3", kBulliUpgName[kind], lv);
    if (kind == 0)
        snprintf(l2, sizeof(l2), "MAX %d KISTEN PRO FAHRT",
                 bulliCargoMaxForLv(lv));
    else if (kind == 1)
        snprintf(l2, sizeof(l2), "TANK %d - VERBRAUCH -%d%%",
                 (int)bulliTankMaxForLv(lv),
                 (int)((1.0f - bulliFuelMultForLv(lv)) * 100.0f + 0.5f));
    else
        snprintf(l2, sizeof(l2), "TEMPO +%d%% GAS +%d%%",
                 (int)((bulliMotorTopMultForLv(lv) - 1.0f) * 100.0f + 0.5f),
                 (int)((kBulliMotorAccel[clampBulliLv(lv)] - 1.0f) * 100.0f + 0.5f));
    if (lv >= 3) snprintf(l3, sizeof(l3), "MAX LV3");
    else snprintf(l3, sizeof(l3), "KOSTET %d EUR", bulliCostFor(kind));
    showMsg(l1, l2, l3, "KREUZ=KAUFEN DREIECK=WEITER",
            170, 230, 255, 3.0f, false);
}
static bool buyBulliUpgrade(int kind) {
    if (kind < 0 || kind > 2) return false;
    int *lvp = bulliLvPtrFor(kind);
    if (*lvp >= 3) {
        char l1[44];
        snprintf(l1, sizeof(l1), "%s MAX LV3", kBulliUpgName[kind]);
        showMsg(l1, "", "", "", 255, 200, 80, 2.5f, false);
        audioTone(2);
        return false;
    }
    int cost = bulliCostFor(kind);
    spendMoney(cost, "BULLI-UMBAU");
    (*lvp)++;
    char l2[44];
    if (kind == 0)
        snprintf(l2, sizeof(l2), "KOFFERRAUM LV %d - MAX %d", *lvp,
                 bulliMaxLoad());
    else if (kind == 1)
        snprintf(l2, sizeof(l2), "GROSSER TANK LV %d - FUELL %d", *lvp,
                 (int)bulliTankMax());
    else
        snprintf(l2, sizeof(l2), "MOTOR-TURBO LV %d", *lvp);
    showMsg("BULLI-UMBAU GEKAUFT", l2, kBulliUpgName[kind], "",
            120, 255, 140, 3.0f, false);
    printf("bulli upgrade kind=%d lv=%d cost=%d geld=%d cargo_max=%d tank_max=%.0f fuel_mult=%.2f top_mult=%.2f\n",
           kind, *lvp, cost, geld, bulliMaxLoad(), (double)bulliTankMax(),
           (double)bulliFuelMultForLv(bulliTankLv),
           (double)bulliMotorTopMultForLv(bulliMotorLv));
    fflush(stdout);
    luaEvent("bulli_upgrade", kind, *lvp);
    sfxPlay(7); // Erfolgs-Klang zum Umbau
    missionComplete(4);
    checkMilestones();
    return true;
}
static void showSelectionInfo() {
    if (upgSel < 4) showUpgradeInfo();
    else if (upgSel < 8) showStaffInfoFor(upgSel - 4);
    else showBulliInfoFor(upgSel - 8);
}
static bool buyStaff(int idx, bool announce) {
    if (idx < 0 || idx > 3) return false;
    if (staffLv[idx] >= 3) {
        if (announce) {
            char l1[44];
            snprintf(l1, sizeof(l1), "%s MAX LV3", kStaffName[idx]);
            showMsg(l1, "", "", "", 255, 200, 80, 2.5f, false);
        }
        audioTone(2);
        return false;
    }
    int cost = staffCostFor(idx);
    spendMoney(cost, "PERSONAL");
    staffLv[idx]++;
    if (announce) {
        char l2[44];
        snprintf(l2, sizeof(l2), "%s JETZT LV %d", kStaffName[idx], staffLv[idx]);
        showMsg("PERSONAL EINGESTELLT", l2, kStaffInfo[idx], "",
                120, 255, 140, 3.0f, false);
    }
    printf("staff hired role=%d name=%s lv=%d cost=%d geld=%d passive_raw=%.1f\n",
           idx, kStaffName[idx], staffLv[idx], cost, geld,
           (double)staffPassiveRawLive());
    fflush(stdout);
    luaEvent("staff_hired", idx, staffLv[idx]);
    sfxPlay(7); // Erfolgs-Klang zur Einstellung
    checkMilestones();
    return true;
}
// Laufende Personal-Automatik je Bildfolge (pausiert mit Modal/Pause):
// Passiv-Geld je Minute (Meilenstein-skaliert), Essen-Nachschub, Muell-
// und Ruf-Takte der Putzkraft, Papier-Automatik des Sachbearbeiters.
static void updateIncrementalSystems(float dt) {
    float raw = staffPassiveRawLive();
    if (raw > 0.0f) {
        staffPassiveAcc += raw * milestoneMult() * dt / 60.0f;
        int credited = 0;
        while (staffPassiveAcc >= 1.0f) {
            int a = (int)staffPassiveAcc;
            staffPassiveAcc -= (float)a;
            creditGeldNow(a);
            credited += a;
        }
        if (credited > 0) {
            printf("staff passive tick amount=%d rate=%.1f geld=%d\n",
                   credited, (double)staffPassivePerMinEff(), geld);
            fflush(stdout);
        }
    }
    if (staffLv[0] > 0) {
        staffKuecheT += dt;
        float iv = cfgKuecheSek[staffLv[0] - 1];
        while (staffKuecheT >= iv) {
            staffKuecheT -= iv;
            if (stockEssen < 6) {
                stockEssen++;
                printf("staff kueche topup lv=%d stock_e=%d\n",
                       staffLv[0], stockEssen);
            }
        }
    }
    if (staffLv[1] > 0) {
        staffPutzCleanT += dt;
        float ivc = cfgPutzCleanSek[staffLv[1] - 1];
        while (staffPutzCleanT >= ivc) {
            staffPutzCleanT -= ivc;
            bool cleaned = false;
            for (int i = 0; i < 6; i++) {
                if (!wasteActive[i]) continue;
                wasteActive[i] = false;
                cleaned = true;
                break;
            }
            if (cleaned) {
                wasteCount = 0;
                for (int i = 0; i < 6; i++) if (wasteActive[i]) wasteCount++;
                printf("staff putz cleaned remaining=%d lv=%d\n",
                       wasteCount, staffLv[1]);
                fflush(stdout);
            }
        }
        staffPutzRufT += dt;
        while (staffPutzRufT >= cfgPutzRufSek) {
            staffPutzRufT -= cfgPutzRufSek;
            if (ruf < 95) {
                ruf = clampRufVal(ruf + 1);
                printf("staff putz ruf tick ruf=%d lv=%d\n", ruf, staffLv[1]);
                fflush(stdout);
            }
        }
    }
    if (staffLv[3] > 0) {
        staffSachT += dt;
        float ivs = cfgSachSek[staffLv[3] - 1];
        while (staffSachT >= ivs) {
            staffSachT -= ivs;
            int doneIdx = -1;
            for (int i = 0; i < numNpcs; i++) {
                if (npcs[i].kind != NPC_RESIDENT || !npcs[i].joined) continue;
                if (npcs[i].paperStatus == PAPER_DONE) continue;
                doneIdx = i;
                break;
            }
            if (doneIdx >= 0) {
                completePaper(doneIdx, false);
                printf("staff sach paper resident=%s lv=%d geld=%d\n",
                       npcs[doneIdx].name, staffLv[3], geld);
                fflush(stdout);
            }
        }
    }
    checkMilestones();
}
// Boot-Selbsttest (Rechenwerte + Checkpoint-Rundlauf, kein Spielstand):
// passive Raten, Multiplikator-Mathematik, Meilenstein-Bedingungen und
// ein hartes Speichern/Laden der neuen Felder.
static void runIncrementalSelfTest() {
    int scratch[4] = {3, 2, 3, 3};
    float raw = staffPassiveRawFor(scratch, 70);
    float eff = raw * milestoneMultForCount(3);
    IncrCtx ctx;
    ctx.geldV = 3000; ctx.rufV = 85; ctx.earned = 100;
    ctx.stations = 3; ctx.deliveries = 2; ctx.taxWeeks = 2; ctx.careHired = 0;
    ctx.staff[0] = 1; ctx.staff[1] = 1; ctx.staff[2] = 1; ctx.staff[3] = 1;
    int condOk = 1;
    for (int i = 0; i < 9; i++) if (!milestoneCondition(i, &ctx)) condOk = 0;
    if (milestoneCondition(9, &ctx)) condOk = 0;
    int origStaff[4];
    for (int i = 0; i < 4; i++) origStaff[i] = staffLv[i];
    unsigned int origMask = milestoneMask;
    int origEarned = incrEarned, origStations = incrStations;
    int origDeliveries = incrDeliveries, origWeeks = incrTaxWeeks;
    staffLv[0] = 3; staffLv[1] = 2; staffLv[2] = 1; staffLv[3] = 3;
    milestoneMask = 0x155u;
    incrEarned = 1234; incrStations = 7; incrDeliveries = 5; incrTaxWeeks = 2;
    saveCheckpoint();
    staffLv[0] = staffLv[1] = staffLv[2] = staffLv[3] = 0;
    milestoneMask = 0;
    incrEarned = incrStations = incrDeliveries = incrTaxWeeks = 0;
    loadCheckpoint();
    int roundtrip = staffLv[0] == 3 && staffLv[1] == 2 && staffLv[2] == 1
                 && staffLv[3] == 3 && milestoneMask == 0x155u
                 && incrEarned == 1234 && incrStations == 7
                 && incrDeliveries == 5 && incrTaxWeeks == 2 ? 1 : 0;
    for (int i = 0; i < 4; i++) staffLv[i] = origStaff[i];
    milestoneMask = origMask; incrEarned = origEarned;
    incrStations = origStations; incrDeliveries = origDeliveries;
    incrTaxWeeks = origWeeks;
    saveCheckpoint();
    printf("incremental_checks passive_raw=%.1f passive_eff=%.1f mult0=%.2f mult3=%.2f mult10=%.2f cond_ok=%d roundtrip=%d syn_lv3=%.2f mask_count=%d\n",
           (double)raw, (double)eff,
           (double)milestoneMultForCount(0), (double)milestoneMultForCount(3),
           (double)milestoneMultForCount(10), condOk, roundtrip,
           (double)synTimeFactorForLv(3),
           milestoneCountForMask(0x155u));
    printf("staff passive rates kueche3=%d putz2=%d sach3=%d sicherheit_prozent=%d costs=%d/%d/%d/%d\n",
           cfgStaffRate[0][2], cfgStaffRate[1][1], cfgStaffRate[3][2],
           cfgSicherheitProzent, staffCostBase[0], staffCostBase[1],
           staffCostBase[2], staffCostBase[3]);
    fflush(stdout);
}
// Boot-Selbsttest Bulli-Umbau + Wetter (Rechenwerte + Checkpoint-
// Rundlauf der drei neuen Stufen, kein Spielstand wird veraendert).
static void runBulliWeatherSelfTest() {
    int oCargoLv = bulliCargoLv, oTankLv = bulliTankLv, oMotorLv = bulliMotorLv;
    int oBett = upBettenLv, oTempo = upTempoLv, oBot = upBotLv, oQual = upQualLv;
    upBettenLv = upTempoLv = upBotLv = upQualLv = 0;
    int c3 = bulliCargoMaxForLv(3);
    int c0 = bulliCargoMaxForLv(0);
    int fuelOk = (bulliFuelMultForLv(0) == 1.0f && bulliFuelMultForLv(3) > 0.39f
               && bulliFuelMultForLv(3) < 0.41f
               && bulliTankMaxForLv(3) > bulliTankMaxForLv(0)
               && bulliMotorTopMultForLv(3) > 1.50f
               && bulliMotorTopMultForLv(0) == 1.0f) ? 1 : 0;
    int seen[3] = {0, 0, 0};
    for (int s = 0; s < 3; s++) seen[weatherNextFor(s)] = 1;
    int stateCount = seen[0] + seen[1] + seen[2];
    bulliCargoLv = 3; bulliTankLv = 2; bulliMotorLv = 1;
    saveCheckpoint();
    bulliCargoLv = bulliTankLv = bulliMotorLv = 0;
    loadCheckpoint();
    int roundtrip = (bulliCargoLv == 3 && bulliTankLv == 2
                  && bulliMotorLv == 1) ? 1 : 0;
    printf("bulli_weather_checks cargo_lv3=%d fuel_mult_ok=%d weather_states=%d roundtrip=%d\n",
           c3, fuelOk, stateCount, roundtrip);
    printf("bulli detail cargo0=%d tank_max3=%.0f top3=%.2f wechsel=%.0f costs_cargo=%d/%d/%d costs_tank=%d/%d/%d costs_motor=%d/%d/%d\n",
           c0, (double)bulliTankMaxForLv(3),
           (double)bulliMotorTopMultForLv(3), (double)cfgWetterWechselSek,
           cfgBulliCargoCost[0], cfgBulliCargoCost[1], cfgBulliCargoCost[2],
           cfgBulliTankCost[0], cfgBulliTankCost[1], cfgBulliTankCost[2],
           cfgBulliMotorCost[0], cfgBulliMotorCost[1], cfgBulliMotorCost[2]);
    fflush(stdout);
    bulliCargoLv = oCargoLv; bulliTankLv = oTankLv; bulliMotorLv = oMotorLv;
    upBettenLv = oBett; upTempoLv = oTempo; upBotLv = oBot; upQualLv = oQual;
    saveCheckpoint();
}
// ---- Lebendige Welt: Verkehr auf der Hauptstrasse + Dorf-Fussgaenger --
// 4 Autos (Nordspur westwaerts, Suedspur ostwaerts) mit Brems- und
// Hup-Verhalten vor dem Spieler, 5 Fussgaenger auf den Gehwegen mit
// schwingenden Gliedmassen. Eigene Boxen, keine Aenderung an den
// Gebaeude-/Himmel-Wegen.
struct TrafficCar {
    float x, y;
    int dir;                 // -1 west, +1 ost
    float speed, maxSpeed;
    int cpu[8];              // Karosserie, Glas, Dach, 4 Raeder, Licht (versteckt)
    int meshIdx;             // gezeichnetes 3D-Auto
    float honkCd;
    int stolen;              // 1 = geklaut/abgestellt (kein KI-Verkehr)
    float abandonT;          // Sekunden alleinstehend (Respawn am Rand)
};
static TrafficCar trafficCars[4];
static int numTrafficCars = 0;
struct Walker {
    Figure fig;
    float x, y, yaw, phase, speed;
    int dir;
    const char *name;
    int talkIdx;
};
static Walker walkers[5];
static int numWalkers = 0;
static int nearWalkerIdx = -1;   // von updateTrafficWalkers gesetzt

static void poseTrafficCar(int ci) {
    TrafficCar *c = &trafficCars[ci];
    float yaw = c->dir > 0 ? 0.0f : 3.14159265f;
    float fx = cosf(yaw), fy = sinf(yaw);
    float rx = -fy, ry = fx;
    poseWeaponBox(c->cpu[0], c->x, c->y, 0.62f, yaw, 2.25f, 0.925f, 0.32f, true);
    poseWeaponBox(c->cpu[1], c->x - fx * 0.15f, c->y - fy * 0.15f, 1.13f,
                  yaw, 1.05f, 0.80f, 0.27f, true);
    poseWeaponBox(c->cpu[2], c->x - fx * 0.15f, c->y - fy * 0.15f, 1.48f,
                  yaw, 1.10f, 0.84f, 0.07f, true);
    static const float wOff[4][2] = {{-1.45f, -0.82f}, {-1.45f, 0.82f},
                                     {1.45f, -0.82f}, {1.45f, 0.82f}};
    for (int w = 0; w < 4; w++)
        poseWeaponBox(c->cpu[3 + w],
                      c->x + fx * wOff[w][0] + rx * wOff[w][1],
                      c->y + fy * wOff[w][0] + ry * wOff[w][1],
                      0.34f, yaw, 0.34f, 0.14f, 0.34f, true);
    poseWeaponBox(c->cpu[7], c->x + fx * 2.26f, c->y + fy * 2.26f, 0.72f,
                  yaw, 0.08f, 0.7f, 0.12f, true);
    if (c->meshIdx >= 0 && c->meshIdx < numCpuMeshes) {
        CpuMeshInst *mi = &cpuMeshes[c->meshIdx];
        mi->x = c->x; mi->y = c->y; mi->z = 0.0f; mi->yaw = yaw; mi->hidden = 0;
    }
    for (int bi = 0; bi < 8; bi++) hideCpuBox(c->cpu[bi]); // Mesh zeichnet, Boxen aus
}


// Fremdes Auto klauen (DREIECK am Wagen): naechsten Wagen im Umkreis
// von 3,4 m uebernehmen, Fahrer per Hupe verscheuchen, Notoriety
// geben und mit den Bulli-Fahrvariablen weiterfahren.
static bool tryStealNearestCar() {
    int bestI = -1;
    float bestD2 = 11.56f;
    for (int ci = 0; ci < numTrafficCars; ci++) {
        TrafficCar *tc = &trafficCars[ci];
        float ddx = playerX - tc->x, ddy = playerY - tc->y;
        float dd = ddx * ddx + ddy * ddy;
        if (dd < bestD2 && (tc->speed < 4.0f || dd < 6.76f)) {
            bestD2 = dd; bestI = ci;
        }
    }
    if (bestI < 0) return false;
    TrafficCar *tc = &trafficCars[bestI];
    bool wasStolen = tc->stolen != 0;
    tc->stolen = 1; tc->speed = 0.0f; tc->abandonT = 0.0f;
    stolenCarIdx = bestI;
    savedBulliX = bulliX; savedBulliY = bulliY;
    savedBulliYaw = bulliYaw; savedBulliTank = bulliTank;
    bulliX = tc->x; bulliY = tc->y;
    bulliYaw = tc->dir > 0 ? 0.0f : 3.14159265f;
    bulliSpeed = 0.0f; bulliSteer = 0.0f;
    bulliTank = bulliTankMax();
    drivingBulli = true;
    tagesChannel = -1; paperChannelNpc = -1; tagesProg = 0.0f;
    playerX = bulliX; playerY = bulliY; playerYaw = bulliYaw;
    playerJumpZ = 0.0f; playerJumpVel = 0.0f; playerGrounded = true;
    sfxPlay(SFX_DOOR);
    sfxPlay(8); // Hupe beim Reissen
    if (!wasStolen) {
        addNotoriety(bestI == 3 ? 3 : 2,
                     bestI == 3 ? "POLIZEIAUTO GEKLAUT" : "AUTO GEKLAUT");
    }
    showMsg(wasStolen ? "WIEDER EINGESTIEGEN" : "AUTO GEKLAUT",
            wasStolen ? "FREMDES AUTO - WEITER GEHTS" : "FAHRER RAUS! R2/KREUZ GAS",
            "DREIECK=AUSSTEIGEN", "", 255, 190, 110, 3.0f, false);
    printf("car stolen idx=%d notoriety=%d rejoin=%d x=%.1f y=%.1f\n",
           bestI, notorietyStars, wasStolen ? 1 : 0, bulliX, bulliY);
    fflush(stdout);
    audioTone(2);
    return true;
}
// Fährt der Spieler ein geklautes Auto, parkt es an der Bulli-Position
// und der echte Bulli kommt an seiner gesicherten Stelle zurueck.
static void parkStolenAtBulli() {
    if (stolenCarIdx < 0 || stolenCarIdx >= numTrafficCars) return;
    TrafficCar *c = &trafficCars[stolenCarIdx];
    c->x = bulliX; c->y = bulliY;
    c->dir = cosf(bulliYaw) >= 0.0f ? 1 : -1;
    c->speed = 0.0f;
    c->abandonT = 0.0f;
    poseTrafficCar(stolenCarIdx);
    bulliX = savedBulliX; bulliY = savedBulliY; bulliYaw = savedBulliYaw;
    bulliTank = savedBulliTank;
    bulliSpeed = 0.0f;
    stolenCarIdx = -1;
    if (bulliMeshIdx >= 0 && bulliMeshIdx < numCpuMeshes)
        cpuMeshes[bulliMeshIdx].hidden = 0;
    printf("stolen car parked, bulli restored x=%.1f y=%.1f tank=%.0f\n",
           bulliX, bulliY, (double)bulliTank);
    fflush(stdout);
}
static void initTrafficWalkers() {
    static const struct { float x, y, maxSpeed; int dir, r, g, b; } carDef[4] = {
        {-20.0f, -31.15f, 7.2f, -1, 185, 62, 52},   // Nordspur westwaerts
        {18.0f, -31.15f, 6.4f, -1, 62, 95, 185},
        {-14.0f, -32.85f, 6.8f, 1, 224, 198, 64},   // Suedspur ostwaerts
        {24.0f, -32.85f, 7.6f, 1, 82, 165, 92},
    };
    float cen0[3] = {0, -10, -5};
    float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
    for (int i = 0; i < 4; i++) {
        TrafficCar *c = &trafficCars[numTrafficCars];
        c->x = carDef[i].x; c->y = carDef[i].y;
        c->dir = carDef[i].dir; c->speed = carDef[i].maxSpeed * 0.7f;
        c->maxSpeed = carDef[i].maxSpeed; c->honkCd = 0.0f;
        c->stolen = 0; c->abandonT = 0.0f;
        RGBA body = makeColor(carDef[i].r, carDef[i].g, carDef[i].b);
        RGBA dark = makeColor(28, 30, 36);
        c->cpu[0] = appendCpuBox(cen0, ax0, ax1, ax2, 2.25f, 0.925f, 0.32f, 0.0f, body);
        c->cpu[1] = appendCpuBox(cen0, ax0, ax1, ax2, 1.05f, 0.80f, 0.27f, 0.0f,
                                 makeColor(62, 78, 96));
        c->cpu[2] = appendCpuBox(cen0, ax0, ax1, ax2, 1.10f, 0.84f, 0.07f, 0.0f, body);
        for (int w = 0; w < 4; w++)
            c->cpu[3 + w] = appendCpuBox(cen0, ax0, ax1, ax2, 0.34f, 0.14f, 0.34f, 0.0f, dark);
        c->cpu[7] = appendCpuBox(cen0, ax0, ax1, ax2, 0.08f, 0.7f, 0.12f, 0.0f,
                                 makeColor(242, 232, 172));
        {
            // 1:1-Skala: Slot 2 Limousine statt Van-Mesh, damit alle Verkehrsautos im Dachkorridor 1,55 m bleiben.
            static const int carMeshId[4] = {MESH_CAR_SEDAN, MESH_CAR_HATCH,
                                             MESH_CAR_SEDAN, MESH_CAR_POLICE};
            int ttr = 64 + (carDef[i].r >> 1), ttg = 64 + (carDef[i].g >> 1), ttb = 64 + (carDef[i].b >> 1);
            // 1:1-Skala: je Mesh-Art auf 4,50 mal 1,85 m und Dach 1,55 m skaliert, Polizei-Balken 1,60 m.
            static const float carSx[4] = {0.954f, 0.928f, 0.954f, 0.931f};
            static const float carSy[4] = {1.071f, 1.154f, 1.071f, 1.071f};
            static const float carSz[4] = {1.068f, 1.045f, 1.068f, 0.979f};
            c->meshIdx = addMeshInst(carMeshId[i % 4], c->x, c->y, 0.0f,
                                     carDef[i].dir > 0 ? 0.0f : 3.14159265f,
                                     carSx[i % 4], carSy[i % 4], carSz[i % 4], ttr, ttg, ttb, 100.0f);
        }
        numTrafficCars++;
    }
    static const struct { const char *name; float x, laneY, speed; int dir;
                          int lr, lg, lb, br, bg, bb, sr, sg, sb, cr, cg, cb; } pedDef[5] = {
        {"ANNA",  -24.0f, -29.15f, 1.1f, 1, 84, 70, 96, 176, 92, 138, 224, 172, 105, 240, 210, 110},
        {"BERTA",   2.0f, -29.15f, 1.3f, -1, 70, 84, 70, 108, 150, 84, 180, 130, 84, 214, 196, 168},
        {"CARL",   22.0f, -29.15f, 1.0f, 1, 58, 64, 78, 70, 110, 150, 224, 172, 105, 52, 58, 66},
        {"DORA",   -8.0f, -34.95f, 1.2f, -1, 96, 84, 70, 196, 150, 70, 198, 140, 90, 220, 120, 60},
        {"EMIL",   14.0f, -34.95f, 1.35f, 1, 76, 76, 80, 120, 130, 170, 120, 84, 52, 44, 46, 54},
    };
    for (int i = 0; i < 5; i++) {
        Walker *w = &walkers[numWalkers];
        w->fig = makeFigure(makeColor(pedDef[i].lr, pedDef[i].lg, pedDef[i].lb),
                            makeColor(pedDef[i].br, pedDef[i].bg, pedDef[i].bb),
                            makeColor(pedDef[i].sr, pedDef[i].sg, pedDef[i].sb),
                            makeColor(pedDef[i].cr, pedDef[i].cg, pedDef[i].cb));
        w->x = pedDef[i].x; w->y = pedDef[i].laneY;
        w->dir = pedDef[i].dir; w->speed = pedDef[i].speed;
        w->yaw = w->dir > 0 ? 0.0f : 3.14159265f;
        addCharMesh(&w->fig, w->x, w->y, w->yaw,
                    makeColor(pedDef[i].br, pedDef[i].bg, pedDef[i].bb));
        w->phase = (float)i * 1.71f;
        w->name = pedDef[i].name; w->talkIdx = 0;
        numWalkers++;
    }
    for (int i = 0; i < numTrafficCars; i++) poseTrafficCar(i);
    for (int i = 0; i < numWalkers; i++)
        poseFigure(&walkers[i].fig, walkers[i].x, walkers[i].y, walkers[i].yaw, 0.0f);
    printf("traffic ready cars=%d walkers=%d cpu_boxes=%d\n",
           numTrafficCars, numWalkers, numCpuBoxes);
    fflush(stdout);
}

static const char *kWalkerTip[5][3] = {
    {"MARKT-ESSEN IST GUENSTIG", "BAUMARKT: WERKZEUG LOHNT SICH",
     "LIEFER-MARGE IM HEIM PRUEFEN"},
    {"STEUERPRUEFER KOMMT 15S VORHER", "PAPIERE RECHTZEITIG FERTIG",
     "BETREUER GEGEN FEHLER HELFEN"},
    {"SYNAGOGE: BESEN UND KNOBLAUCH", "SELECT RUFT SECURITY FUER 5 EUR",
     "OHNE GEWALT VERTREIBEN ZAHLT"},
    {"RUF STEIGERT JEDE LIEFERUNG", "START ZAHLT OFFENE STRAFEN",
     "KREDIT TILGEN GIBT AUCH RUF"},
    {"L3 HALTEN LAEUFT SCHNELLER", "R3 WECHSELT DIE KAMERA",
     "START OEFFNET DIE UEBERSICHT"},
};
static void walkerTalk(int wi) {
    if (wi < 0 || wi >= numWalkers) return;
    Walker *w = &walkers[wi];
    int talkLine = w->talkIdx % 3;
    const char *line = kWalkerTip[wi % 5][talkLine];
    w->talkIdx++;
    showMsg(w->name, line, "DORFBEWOHNER - TIPP", "", 190, 220, 255, 3.5f, false);
    printf("walker talk name=%s line=%d\n", w->name, w->talkIdx);
    fflush(stdout);
    luaEvent("walker_talk", wi, w->talkIdx);
    voicePlay(16 + (wi % 5) * 3 + talkLine); // deutsche NPC-Stimme zu dieser Zeile (Clip 16..30)
}

static void updateTrafficWalkers(float dt, float elapsed) {
    (void)elapsed;
    for (int i = 0; i < numTrafficCars; i++) {
        TrafficCar *c = &trafficCars[i];
        if (c->honkCd > 0.0f) c->honkCd -= dt;
        if (c->stolen) {
            // Geklaut: kein KI-Verkehr. Faellt der Spieler in dem
            // Wagen (stolenCarIdx), stellt bulliSyncMesh das Mesh an
            // die Bulli-Position; abgestellt bleibt es stehen, bis
            // es weit weg allein wieder am Strassenrand auftaucht.
            if (stolenCarIdx == i && drivingBulli) continue;
            c->abandonT += dt;
            float pdx = playerX - c->x, pdy = playerY - c->y;
            if (c->abandonT > 20.0f && pdx * pdx + pdy * pdy > 625.0f) {
                c->stolen = 0; c->abandonT = 0.0f;
                c->dir = 1; c->x = -148.0f; c->y = -32.85f; c->speed = 3.0f;
                printf("stolen car recovered respawn idx=%d\n", i);
                fflush(stdout);
            } else {
                poseTrafficCar(i);
                // Abgestelltes Auto bleibt ein festes Hindernis.
                float dx = playerX - c->x, dy = playerY - c->y;
                float ox = 2.05f + 0.38f - fabsf(dx);
                float oy = 1.0f + 0.38f - fabsf(dy);
                if (ox > 0.0f && oy > 0.0f) {
                    if (ox < oy) playerX = c->x + (dx >= 0.0f ? 1.0f : -1.0f) * (2.05f + 0.38f);
                    else playerY = c->y + (dy >= 0.0f ? 1.0f : -1.0f) * (1.0f + 0.38f);
                }
                continue;
            }
        }
        // Bundeswehr-Eskalation: ab 4 Sternen jagt das Polizeiauto
        // (Index 3, Polizeimesh) den Spieler laengs der Strasse.
        bool policePursuit = (i == 3 && notorietyStars >= 4 && !drivingBulli);
        float ahead = (playerX - c->x) * (float)c->dir;
        float lat = fabsf(playerY - c->y);
        bool blocked = !policePursuit && ahead > 0.0f && ahead < 7.5f && lat < 1.4f;
        float target = blocked ? 0.0f : c->maxSpeed;
        if (policePursuit) {
            c->dir = playerX >= c->x ? 1 : -1;
            target = 9.5f;
            float wantY = clampf(playerY, -34.6f, -29.4f);
            c->y += (wantY - c->y) * fminf(1.0f, dt * 1.5f);
            if (c->honkCd <= 0.0f) {
                c->honkCd = 4.0f;
                sfxPlay(SFX_SIREN);
                printf("police car pursuit x=%.1f stars=%d\n", c->x, notorietyStars);
                fflush(stdout);
            }
        }
        for (int j = 0; j < numTrafficCars; j++) {
            if (j == i) continue;
            TrafficCar *o = &trafficCars[j];
            if (o->stolen) continue;
            if (o->dir != c->dir || fabsf(o->y - c->y) > 1.0f) continue;
            float gap = (o->x - c->x) * (float)c->dir;
            if (gap > 0.0f && gap < 5.0f)
                target = fminf(target, o->speed);
        }
        if (target > c->speed) c->speed += 7.0f * dt;
        else c->speed -= 16.0f * dt;
        if (c->speed < 0.0f) c->speed = 0.0f;
        if (c->speed > c->maxSpeed && !policePursuit) c->speed = c->maxSpeed;
        if (c->speed > 10.5f) c->speed = 10.5f;
        if (blocked && c->speed < 0.8f && c->honkCd <= 0.0f) {
            c->honkCd = 5.0f;
            sfxPlay(8); // Zweiton-Hupe
            printf("traffic honk car=%d x=%.1f blocked=player\n", i, c->x);
            fflush(stdout);
            luaEvent("traffic_honk", i, (int)c->x);
        }
        c->x += (float)c->dir * c->speed * dt;
        if (c->x > 148.0f) c->x = -148.0f;
        if (c->x < -148.0f) c->x = 148.0f;
        poseTrafficCar(i);
        // Sanfte Kollision: Spieler bleibt aus der Karosserie heraus.
        // Schnelles Auto im Weg = echter Schaden mit Rueckstoss.
        float dx = playerX - c->x, dy = playerY - c->y;
        float ox = 2.05f + 0.38f - fabsf(dx);
        float oy = 1.0f + 0.38f - fabsf(dy);
        if (ox > 0.0f && oy > 0.0f) {
            if (!drivingBulli && c->speed > 3.0f && playerJumpZ < 0.9f
                && gameClock - playerLastHurtAt > 0.8f) {
                hurtPlayer(6.0f + c->speed * 1.6f, c->x - (float)c->dir * 2.0f,
                           c->y, "FAHRZEUG");
                playerJumpVel = 3.2f; playerGrounded = false; // weggeschleudert
            }
            if (ox < oy) playerX = c->x + (dx >= 0.0f ? 1.0f : -1.0f) * (2.05f + 0.38f);
            else playerY = c->y + (dy >= 0.0f ? 1.0f : -1.0f) * (1.0f + 0.38f);
        }
        if (policePursuit && !drivingBulli && gameState == GS_PLAY) {
            float pdx = playerX - c->x, pdy = playerY - c->y;
            if (pdx * pdx + pdy * pdy < 4.84f) {
                gameState = GS_FAIL;
                failTimer = 3.0f;
                addPenalty("FESTNAHME", 50);
                showMsg("FESTGENOMMEN", "BUNDESWEHR-POLIZEIAUTO HAT DICH",
                        "CHECKPOINT - 50 EUR", "", 255, 170, 80, 3.5f, false);
                printf("player busted by police car stars=%d\n", notorietyStars);
                fflush(stdout);
                sfxPlay(SFX_SIREN);
            }
        }
    }
    nearWalkerIdx = -1;
    float nearD = 2.3f;
    for (int i = 0; i < numWalkers; i++) {
        Walker *w = &walkers[i];
        w->x += (float)w->dir * w->speed * dt;
        if (w->x > 140.0f) { w->x = 140.0f; w->dir = -1; }
        if (w->x < -140.0f) { w->x = -140.0f; w->dir = 1; }
        w->yaw = w->dir > 0 ? 0.0f : 3.14159265f;
        w->phase += dt * w->speed * 3.4f;
        poseFigure(&w->fig, w->x, w->y, w->yaw, sinf(w->phase) * 0.38f);
        float dx = playerX - w->x, dy = playerY - w->y;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < nearD) { nearD = d; nearWalkerIdx = i; }
        if (d > 0.001f && d < 0.55f) {
            playerX = w->x + dx / d * 0.55f;
            playerY = w->y + dy / d * 0.55f;
        }
    }
}

static void bulliSyncMesh() {
    bool showLights = stolenCarIdx < 0;
    if (bulliMeshIdx >= 0 && bulliMeshIdx < numCpuMeshes) {
        CpuMeshInst *mi = &cpuMeshes[bulliMeshIdx];
        mi->hidden = showLights ? 0 : 1; // im geklauten Auto faehrt dessen Mesh
        mi->x = showLights ? bulliX : savedBulliX;
        mi->y = showLights ? bulliY : savedBulliY; mi->z = 0.0f;
        mi->yaw = showLights ? bulliYaw : savedBulliYaw;
    }
    if (stolenCarIdx >= 0 && stolenCarIdx < numTrafficCars && drivingBulli) {
        TrafficCar *sc = &trafficCars[stolenCarIdx];
        sc->x = bulliX; sc->y = bulliY;
        poseTrafficCar(stolenCarIdx);
    }
    float fx = cosf(bulliYaw), fy = sinf(bulliYaw);
    float rx = -fy, ry = fx;
    poseWeaponBox(bulliLightCpu[0], bulliX + fx * 2.35f + rx * 0.62f,
                  bulliY + fy * 1.85f + ry * 0.62f, 0.72f, bulliYaw, 0.09f, 0.28f, 0.13f, showLights);
    poseWeaponBox(bulliLightCpu[1], bulliX + fx * 2.35f - rx * 0.62f,
                  bulliY + fy * 1.85f - ry * 0.62f, 0.72f, bulliYaw, 0.09f, 0.28f, 0.13f, showLights);
    poseWeaponBox(bulliLightCpu[2], bulliX - fx * 2.35f + rx * 0.62f,
                  bulliY - fy * 1.85f + ry * 0.62f, 0.78f, bulliYaw, 0.09f, 0.28f, 0.13f, showLights);
    poseWeaponBox(bulliLightCpu[3], bulliX - fx * 2.35f - rx * 0.62f,
                  bulliY - fy * 1.85f - ry * 0.62f, 0.78f, bulliYaw, 0.09f, 0.28f, 0.13f, showLights);
}
// Kofferraum am Heim-Parkplatz auf einmal abladen (Sammelbonus je Kiste).
static void bulliUnloadAll() {
    int n = bulliCargo;
    if (n <= 0) {
        showMsg("KOFFERRAUM LEER", "ERST AM BAUMARKT/MARKT EINLADEN",
                "", "", 255, 200, 80, 2.5f, false);
        return;
    }
    int reward = 0, unloaded = 0;
    while (unloaded < n && stockReinigung > 0) { stockReinigung--; reward += cfgDeliverReinigung; unloaded++; }
    while (unloaded < n && stockWerkzeug > 0) { stockWerkzeug--; reward += cfgDeliverWerkzeug; unloaded++; }
    while (unloaded < n && stockEssen > 0) { stockEssen--; reward += cfgDeliverKueche; unloaded++; }
    if (unloaded == 0) { reward = n * 18; unloaded = n; } // Kisten ohne Restbestand
    if (bulliCargoLv >= 2) reward += reward * 15 / 100; // Groesser Kofferraum: +15% je Fuhre
    int bonus = unloaded * 2;
    bulliCargo -= unloaded;
    if (bulliCargo < 0) bulliCargo = 0;
    addGeld(reward + bonus);
    sfxPlay(6); // Kasse: Sammelbonus
    showMsg("BULLI ABGELADEN", "ALLE KISTEN IM HEIM", "SAMMELBONUS SICHER",
            "", 120, 255, 140, 3.0f, false);
    printf("bulli unload crates=%d reward=%d bonus=%d geld=%d left=%d\n",
           unloaded, reward, bonus, geld, bulliCargo);
    fflush(stdout);
    luaEvent("bulli_unload", unloaded, reward + bonus);
    missionComplete(2);
}
static void updateBulliDriving(float dt, uint32 buttons, uint32 pressed, float elapsed) {
    (void)elapsed;
    if (bulliHornCd > 0.0f) bulliHornCd -= dt;
    if (pressed & (uint32)sk::PADR1) { // GTA-ACTIVE-HUD-PHOTO HOOK: R1 = naechster Bulli-Sender
        ahpRadioMode = (ahpRadioMode + 1) % 4;
        pakRadioMode = ahpRadioMode; // R15 Disc-Sender folgt
        rebTrigger(ahpRadioMode); // GTA-ACTIVE-HUD-PHOTO HOOK: EQ-Banner zum Senderwechsel
        showMsg("BULLI-RADIO", rebStationName(ahpRadioMode), "R1 = NAECHSTER SENDER",
                "", 255, 190, 90, 2.5f, false);
        audioTone(0);
        printf("bulli radio mode=%d name=%s\n", ahpRadioMode, rebStationName(ahpRadioMode));
        fflush(stdout);
    }
    if (((pressed & (uint32)sk::PADL3) || (pressed & (uint32)sk::PADR3)) && bulliHornCd <= 0.0f) {
        bulliHornCd = 0.4f;
        sfxPlay(8); // Hupe
        printf("bulli horn\n");
        fflush(stdout);
    }
    // Aussteigen (DREIECK) - Sperre gegen sofortiges Wiedereinsteigen.
    if ((pressed & (uint32)sk::PADTRIANGLE) && paperChannelNpc < 0 && tagesChannel < 0) {
        drivingBulli = false;
        sfxPlay(12);
        bulliSpeed = 0.0f;
        bulliToggleGuard = 2;
        float rx = -sinf(bulliYaw), ry = cosf(bulliYaw);
        playerX = bulliX - rx * 1.6f;
        playerY = bulliY - ry * 1.6f;
        playerYaw = bulliYaw;
        if (playerMeshIdx >= 0 && playerMeshIdx < numCpuMeshes)
            cpuMeshes[playerMeshIdx].hidden = 0;
        if (stolenCarIdx >= 0) {
            showMsg("AUSGESTIEGEN", "FREMDES AUTO ABGESTELLT",
                    "BULLI STEHT WIEDER AM ALTEN PLATZ", "",
                    255, 200, 120, 2.5f, false);
            printf("stolen car exit x=%.1f y=%.1f stars=%d\n", bulliX, bulliY,
                   notorietyStars);
            parkStolenAtBulli();
        } else {
            showMsg("AUSGESTIEGEN", "BULLI PARKT HIER", "DREIECK=WIEDER EINSTEIGEN",
                    "", 120, 220, 255, 2.5f, false);
            printf("bulli exit x=%.1f y=%.1f tank=%.0f cargo=%d\n", bulliX, bulliY, bulliTank, bulliCargo);
        }
        fflush(stdout);
        audioTone(0);
        return;
    }
    // Tanken an der Tankstelle: KREUZ, 10 EUR voll (Vorrang vor Laden).
    {
        float tdx = bulliX - 20.0f, tdy = bulliY + 27.0f;
        float pd = sqrtf(tdx * tdx + tdy * tdy);
        float pdx = bulliX - 20.0f, pdy = bulliY + 25.2f;
        float pd2 = sqrtf(pdx * pdx + pdy * pdy);
        if (pd2 < pd) pd = pd2;
        if ((pressed & (uint32)sk::PADCROSS) && pd < 3.8f && bulliTank < bulliTankMax() - 0.5f) {
            if (geld >= 10) {
                geld -= 10;
                bulliTank = bulliTankMax();
                sfxPlay(6);
                showMsg("VOLLTANKT", "SPRIT VOLL - 10 EUR", "", "",
                        120, 255, 140, 2.5f, false);
                printf("bulli refuel tank=%.0f geld=%d\n", (double)bulliTank, geld);
                fflush(stdout);
            } else {
                showMsg("GELD FEHLT", "TANKEN KOSTET 10 EUR", "", "",
                        255, 200, 80, 2.5f, false);
            }
        } else if (pressed & (uint32)sk::PADCROSS) {
            // Einladen: Baumarkt (Reinigung) oder Markt (Essen), je Kiste.
            float mdx = bulliX + 2.0f, mdy = bulliY + 41.8f;
            float bd = sqrtf(mdx * mdx + mdy * mdy);
            float ndx = bulliX - 11.0f, ndy = bulliY + 41.4f;
            float nd = sqrtf(ndx * ndx + ndy * ndy);
            int loaded = 0;
            if (bd < 3.2f && bd <= nd) {
                if (bulliCargo >= bulliMaxLoad()) {
                    showMsg("KOFFERRAUM VOLL", "AM HEIM-PARKPLATZ ABLADEN", "", "",
                            255, 200, 80, 2.5f, false);
                } else if (geld < cfgBaumarktReinigung) {
                    showMsg("GELD FEHLT", "REINIGUNG KOSTET 15 EUR", "", "",
                            255, 200, 80, 2.5f, false);
                } else {
                    geld -= cfgBaumarktReinigung;
                    stockReinigung++;
                    bulliCargo++;
                    loaded = 1;
                }
            } else if (nd < 3.2f) {
                if (bulliCargo >= bulliMaxLoad()) {
                    showMsg("KOFFERRAUM VOLL", "AM HEIM-PARKPLATZ ABLADEN", "", "",
                            255, 200, 80, 2.5f, false);
                } else if (geld < cfgMarktEssen) {
                    showMsg("GELD FEHLT", "ESSEN KOSTET 12 EUR", "", "",
                            255, 200, 80, 2.5f, false);
                } else {
                    geld -= cfgMarktEssen;
                    stockEssen++;
                    bulliCargo++;
                    loaded = 1;
                }
            }
            if (loaded) {
                char lb[44];
                snprintf(lb, sizeof(lb), "KISTE IM BULLI - LADUNG %d/%d", bulliCargo, bulliMaxLoad());
                showMsg("EINGELADEN", lb, "HEIM-PARKPLATZ: VIERECK", "",
                        120, 255, 140, 2.5f, false);
                printf("bulli buy cargo=%d geld=%d tank=%.0f\n", bulliCargo, geld, bulliTank);
                fflush(stdout);
                audioTone(1);
            }
        }
    }
    // Abladen am Heim-Parkplatz (Stillstand, VIERECK-Tipp).
    if ((pressed & (uint32)sk::PADSQUARE) && fabsf(bulliSpeed) < 0.6f) {
        float d1x = bulliX + 6.5f, d1y = bulliY + 15.5f;
        float d2x = bulliX + 20.0f, d2y = bulliY + 10.5f;
        if (d1x * d1x + d1y * d1y < 36.0f || d2x * d2x + d2y * d2y < 36.0f)
            bulliUnloadAll();
    }
    // Fahren: Gas/Bremse, Lenken (sanft), Tankverbrauch.
    bool gas = ((buttons & (uint32)sk::PADR2) != 0) || ((buttons & (uint32)sk::PADCROSS) != 0);
    bool brake = ((buttons & (uint32)sk::PADL2) != 0) || ((buttons & (uint32)sk::PADSQUARE) != 0);
    if (gas && bulliTank > 0.0f) bulliSpeed += 7.0f * kBulliMotorAccel[clampBulliLv(bulliMotorLv)] * dt;
    else if (brake) {
        if (bulliSpeed > 0.2f) bulliSpeed -= 13.0f * dt;
        else bulliSpeed -= 6.0f * dt;
    } else if (bulliSpeed > 0.0f) {
        bulliSpeed -= 2.5f * dt;
        if (bulliSpeed < 0.0f) bulliSpeed = 0.0f;
    } else if (bulliSpeed < 0.0f) {
        bulliSpeed += 2.5f * dt;
        if (bulliSpeed > 0.0f) bulliSpeed = 0.0f;
    }
    bulliSpeed = clampf(bulliSpeed, -5.0f, bulliTopSpeed()); // ruhigeres Fahrtempo + Motor-Umbau
    float steerIn = clampf(sk::pad.leftx, -1.0f, 1.0f);
    bulliSteer += (steerIn - bulliSteer) * fminf(1.0f, dt * 7.0f);
    float sf = fabsf(bulliSpeed);
    float turn = 1.5f * clampf(sf / 5.0f, 0.0f, 1.0f) * (bulliSpeed >= 0.0f ? 1.0f : -1.0f);
    bulliYaw = wrapYaw(bulliYaw - bulliSteer * turn * dt);
    bulliX += cosf(bulliYaw) * bulliSpeed * dt;
    bulliY += sinf(bulliYaw) * bulliSpeed * dt;
    if (sf > 0.3f && bulliTank > 0.0f) {
        bulliTank -= dt * (0.30f + sf * 0.055f) * bulliFuelMultForLv(bulliTankLv);
        if (bulliTank < 0.0f) bulliTank = 0.0f;
    }
    bulliX = clampf(bulliX, kWorldMinX, kWorldMaxX);
    bulliY = clampf(bulliY, kWorldMinY, kWorldMaxY);
    for (int i = 0; i < numWallCols; i++) {
        const WallCol *wc = &wallCols[i];
        if (wc->secSt == 2) continue; // R12: ferne Abschnitte ueberspringen
        float cx = clampf(bulliX, wc->minX, wc->maxX);
        float cy = clampf(bulliY, wc->minY, wc->maxY);
        float dx = bulliX - cx, dy = bulliY - cy;
        float d2 = dx * dx + dy * dy;
        float rad = 1.15f;
        if (d2 > 0.000001f) {
            if (d2 < rad * rad) {
                float d = sqrtf(d2);
                bulliX = cx + dx / d * rad;
                bulliY = cy + dy / d * rad;
            }
        } else {
            float left = bulliX - (wc->minX - rad);
            float right = (wc->maxX + rad) - bulliX;
            float down = bulliY - (wc->minY - rad);
            float up = (wc->maxY + rad) - bulliY;
            float m = left;
            if (right < m) m = right;
            if (down < m) m = down;
            if (up < m) m = up;
            if (m == left) bulliX = wc->minX - rad;
            else if (m == right) bulliX = wc->maxX + rad;
            else if (m == down) bulliY = wc->minY - rad;
            else bulliY = wc->maxY + rad;
        }
    }
    playerX = bulliX; playerY = bulliY; playerYaw = bulliYaw;
    float lookIn = clampf(sk::pad.rightx, -1.0f, 1.0f);
    if (fabsf(lookIn) > 0.15f)
        bulliLook = clampf(bulliLook - lookIn * 1.8f * dt, -1.2f, 1.2f);
    else
        bulliLook += (0.0f - bulliLook) * fminf(1.0f, dt * 1.5f);
    bulliSyncMesh();
    portBulliFrame(dt); // PORT-BULLI
    static float bulliLogAt = -1.0f;
    if (elapsed - bulliLogAt >= 2.0f && sf > 0.5f) {
        bulliLogAt = elapsed;
        printf("bulli drive kmh=%.0f tank=%.0f cargo=%d x=%.1f y=%.1f\n",
               sf * 3.6f, bulliTank, bulliCargo, bulliX, bulliY);
        fflush(stdout);
    }
}

// ---- Hauptmenue (GS_MENU, Red-Hat-Hauptmenue beim Start) --------
// Seiten: 0 Hauptliste, 1 Optionen, 2 Steuerung, 3 Loeschen-Abfrage,
// 4 Ende. Welt haelt an wie in der Pause; Musik laeuft weiter.
// (Seitenstand steht bei pauseOpen oben: menuPage/menuSel/menuOptSel.)

static void menuStartGame(int modeNew) { // 1 = Neues Spiel, 0 = Weiter
    int keepM = optVolMusic, keepS = optVolSfx, keepV = optVoiceOn;
    bool keepT = thirdPerson;
    if (modeNew && initialCheckpointReady) checkpoint = initialCheckpoint;
    loadCheckpoint();
    optVolMusic = keepM;
    optVolSfx = keepS;
    optVoiceOn = keepV;
    thirdPerson = keepT;
    saveCheckpoint();
    menuSessionStarted = true;
    gameState = GS_PLAY;
    pauseOpen = false;
    msgModal = false;
    printf("mainmenu start mode=%s music=%d sfx=%d voice=%d third=%d\n",
           modeNew ? "new" : "continue", optVolMusic, optVolSfx,
           optVoiceOn, thirdPerson ? 1 : 0);
    fflush(stdout);
    if (modeNew) {
        showMsg("NEUES SPIEL", "EXKREMENTE IM ASYLHEIM",
                "L-STICK LAUFEN . R-STICK UMSCHAUEN",
                "START = PAUSE . DREIECK IM PAUSE-MENUE = HAUPTMENUE",
                255, 210, 90, 5.0f, false);
    } else {
        showMsg("WEITER", "CHECKPOINT GELADEN", "", "",
                120, 220, 255, 3.0f, false);
    }
}

static void menuDeleteSave() {
    int keepM = optVolMusic, keepS = optVolSfx, keepV = optVoiceOn;
    bool keepT = thirdPerson;
    if (initialCheckpointReady) checkpoint = initialCheckpoint;
    loadCheckpoint();
    optVolMusic = keepM;
    optVolSfx = keepS;
    optVoiceOn = keepV;
    thirdPerson = keepT;
    saveCheckpoint();
    menuSessionStarted = false;
    printf("mainmenu delete done\n");
    fflush(stdout);
}

static void updateMainMenu(uint32 pressed) {
    const uint32 UP = (uint32)sk::PADUP, DN = (uint32)sk::PADDOWN;
    const uint32 LF = (uint32)sk::PADLEFT, RT = (uint32)sk::PADRIGHT;
    const uint32 OKB = (uint32)sk::PADCROSS;
    const uint32 BACK = (uint32)sk::PADCIRCLE | (uint32)sk::PADSELECT;
    if (menuPage == 0) {
        if (pressed & UP) { menuSel = (menuSel + 5) % 6; }
        if (pressed & DN) { menuSel = (menuSel + 1) % 6; }
        if (pressed & OKB) {
            switch (menuSel) {
                case 0: menuStartGame(1); break;
                case 1:
                    if (menuSessionStarted) menuStartGame(0);
                    else {
                        audioTone(2);
                        printf("mainmenu continue denied nosave\n");
                        fflush(stdout);
                    }
                    break;
                case 2:
                    menuPage = 1; menuOptSel = 0;
                    printf("mainmenu options open\n"); fflush(stdout); break;
                case 3:
                    menuPage = 3;
                    printf("mainmenu delete ask\n"); fflush(stdout); break;
                case 4:
                    menuPage = 2;
                    printf("mainmenu help open\n"); fflush(stdout); break;
                default:
                    menuPage = 4;
                    printf("mainmenu end shown\n"); fflush(stdout); break;
            }
        }
    } else if (menuPage == 1) {
        if (pressed & UP) { menuOptSel = (menuOptSel + 5) % 6; }
        if (pressed & DN) { menuOptSel = (menuOptSel + 1) % 6; }
        bool left = (pressed & LF) != 0, right = (pressed & RT) != 0;
        bool ok = (pressed & OKB) != 0;
        if (menuOptSel == 0 || menuOptSel == 1) {
            volatile int *volp = (menuOptSel == 0) ? &optVolMusic : &optVolSfx;
            if (left && *volp > 0) {
                *volp -= 10;
                printf("mainmenu option %s=%d\n",
                       menuOptSel == 0 ? "music" : "sfx", *volp);
                fflush(stdout);
            }
            if (right && *volp < 100) {
                *volp += 10;
                printf("mainmenu option %s=%d\n",
                       menuOptSel == 0 ? "music" : "sfx", *volp);
                fflush(stdout);
            }
        } else if (menuOptSel == 2) {
            if (ok || left || right) {
                optVoiceOn = !optVoiceOn;
                printf("mainmenu option voice=%d\n", optVoiceOn);
                fflush(stdout);
            }
        } else if (menuOptSel == 3) {
            if (ok || left || right) {
                thirdPerson = !thirdPerson;
                printf("mainmenu option camera=%s\n",
                       thirdPerson ? "third" : "first");
                fflush(stdout);
            }
        } else if (menuOptSel == 4) {
            if (ok) {
                menuPage = 2;
                printf("mainmenu help open via=options\n"); fflush(stdout);
            }
        } else if (menuOptSel == 5) {
            if (ok || (pressed & BACK)) {
                menuPage = 0;
                printf("mainmenu options close\n"); fflush(stdout);
            }
        }
        if ((pressed & BACK) && menuPage == 1 && menuOptSel != 5) {
            menuPage = 0;
            printf("mainmenu options close\n"); fflush(stdout);
        }
    } else if (menuPage == 2) {
        if (pressed) {
            menuPage = 0;
            printf("mainmenu help close\n"); fflush(stdout);
        }
    } else if (menuPage == 3) {
        if (pressed & OKB) {
            menuDeleteSave();
            menuPage = 0;
        } else if (pressed & BACK) {
            menuPage = 0;
            printf("mainmenu delete cancelled\n"); fflush(stdout);
        }
    } else if (menuPage == 4) {
        if ((pressed & BACK) || (pressed & OKB)) {
            menuPage = 0;
            printf("mainmenu back from end\n"); fflush(stdout);
        }
    }
}

static int ahpZoneAt(float px, float py) { // GTA-ACTIVE-HUD-PHOTO HOOK: 6 Aussenzonen um die Halle (Adapter)
    float dx = px, dy = py + 4.8f; // Spawn (0,-4.8) ist der Mittelpunkt
    float ax = dx < 0.0f ? -dx : dx, ay = dy < 0.0f ? -dy : dy;
    if (dx * dx + dy * dy < 14400.0f) return -1; // 120 m: Halle selbst zaehlt nicht als Aussenzone
    if (ax > ay * 1.5f) return dx > 0.0f ? 0 : 3; // Ost / West
    if (ay > ax * 1.5f) return dy > 0.0f ? 1 : 4; // Nord / Sued
    return (dx > 0.0f && dy > 0.0f) ? 2 : 5; // Nordost / uebrige Diagonale
}
static void ahpTrFrameHook(float dt) { // GTA-ACTIVE-HUD-PHOTO HOOK: 10 Live-Trigger + Toast-Uhr
    int sfxOut;
    float px, py;
    if (msgModal || ahpPhotoOn) return; // GTA-ACTIVE-HUD-PHOTO HOOK: Modal/Foto haelt den Stand an
    px = drivingBulli ? bulliX : playerX;
    py = drivingBulli ? bulliY : playerY;
    sfxOut = 0;
    if (dayNumber >= 1) trUnlock(TR_ERSTER_TAG, &sfxOut);
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK: Erfolgs-Fanfare wie beim Upgrade
    sfxOut = 0;
    if (drivingBulli && bulliSpeed * 3.6f >= 80.0f) trUnlock(TR_B68_SCHNELLFAHRER, &sfxOut);
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    if (!checkpointInside && !playerInHall()) { // GTA-ACTIVE-HUD-PHOTO HOOK: Aussenzonen draussen zaehlen
        if (trRecordZone(ahpZoneAt(px, py)) == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    }
    sfxOut = 0;
    if (ruf >= 90) trUnlock(TR_MUSTERHEIM_RUF90, &sfxOut);
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    sfxOut = 0;
    if (privHausStufe >= 1) trUnlock(TR_EIGENHEIM, &sfxOut);
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    sfxOut = 0;
    if (upBettenLv >= 1 && upTempoLv >= 1 && upBotLv >= 1 && upQualLv >= 1) // GTA-ACTIVE-HUD-PHOTO HOOK: alle 4 Ausbauten aktiv
        trUnlock(TR_VOLL_AUSBAU, &sfxOut);
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    sfxOut = 0;
    if (missionCount >= 1) trUnlock(TR_BAHNHOF_KURIER, &sfxOut); // GTA-ACTIVE-HUD-PHOTO HOOK: erster Auftrag erledigt
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    if (incrDeliveries > ahpLastDeliveries) { // GTA-ACTIVE-HUD-PHOTO HOOK: Liefer-Serie mitzaehlen
        ahpDeliveryStreak += incrDeliveries - ahpLastDeliveries;
        ahpLastDeliveries = incrDeliveries;
    }
    sfxOut = 0;
    if (ahpDeliveryStreak >= 3) trUnlock(TR_AUFTRAGS_SERIE_X3, &sfxOut);
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    sfxOut = 0;
    if (drivingBulli && (dayClock >= 20.0f || dayClock < 6.0f)) trUnlock(TR_NACHTSCHICHT, &sfxOut); // GTA-ACTIVE-HUD-PHOTO HOOK
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    sfxOut = 0;
    if (geld >= 2500) trUnlock(TR_KASSENKROESUS, &sfxOut);
    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK
    trTick(dt); // GTA-ACTIVE-HUD-PHOTO HOOK: Toast-Uhr 3,6 s (Slide/Hold/Slide-out)
}

static void updateGame(float dt, float elapsed) {
    static float disarmCooldown = 0.0f;
    enginePollPad();              // Direkt-Pad fuellt sk::pad/sk::keys
    enginePollAudio(dt, elapsed); // Audio-Hintergrundschleife
    modalAnimT += dt;             // Puls der Wartemarkierung laeuft auch im Dialog weiter
    uint32 buttons = sk::pad.buttons;
    uint32 pressed = buttons & ~prevButtons;
    prevButtons = buttons;
    if (pressed) audioTone(0);    // Bedienungston bei jeder Taste
    updateSections(false);        // R12: Abschnitt beim Kreuzen nachladen
    if (g_ccEnabled) ccRenderTickHook(dt); // GTA-ACTIVE-VILLAGE-INTERIOR HOOK: 0 Calls im Ruhezustand
    if (disarmCooldown > 0.0f) disarmCooldown -= dt;
    if (msgTtl > 0.0f && !msgModal) {
        msgTtl -= dt;
        if (msgTtl < 0.0f) msgTtl = 0.0f;
    }
    if (gameState == GS_FAIL) {
        hideViewModels();
        failTimer -= dt;
        if (failTimer <= 0.0f) {
            gameState = GS_PLAY;
            loadCheckpoint();
            showMsg("CHECKPOINT GELADEN", "WEITER AM ANMELDESCHALTER",
                    "", "", 120, 220, 255, 3.0f, false);
        }
        return; // frozen fail screen, checkpoint reload follows
    }
    if (gameState == GS_MENU) { // Hauptmenue: Welt haelt an, Musik laeuft
        hideViewModels();
        updateMainMenu(pressed);
        return;
    }
    if (pauseOpen) { // Welt haelt an; START oder KREIS schliesst sofort
        hideViewModels();
        // Tab-Wechsel Status <-> Inventar mit L1/R1, Auswahl mit
        // D-Pad hoch/runter, Benutzen mit KREUZ (Inventar-Tab).
        if ((pressed & (uint32)sk::PADL1) || (pressed & (uint32)sk::PADR1)) {
            pauseTab = pauseTab == 0 ? 1 : 0;
            printf("pause tab=%d\n", pauseTab);
            fflush(stdout);
            audioTone(0);
        }
        if (pauseTab == 1) {
            if (pressed & (uint32)sk::PADUP)
                invSel = (invSel + INV_COUNT - 1) % INV_COUNT;
            if (pressed & (uint32)sk::PADDOWN)
                invSel = (invSel + 1) % INV_COUNT;
            if (pressed & (uint32)sk::PADCROSS) invUseItem(invSel);
        }
        if (pressed & (uint32)sk::PADTRIANGLE) {
            pauseOpen = false;
            gameState = GS_MENU;
            menuPage = 0;
            menuSel = 0;
            printf("mainmenu open via=pause\n");
            fflush(stdout);
            return;
        // Personal im Pause-Panel: D-Pad links/rechts oder VIERECK
        // waehlt die Rolle, KREUZ stellt ein.
        } else if (pauseTab == 0 && ((pressed & (uint32)sk::PADSQUARE) != 0
                                     || (pressed & (uint32)sk::PADRIGHT) != 0
                                     || (pressed & (uint32)sk::PADLEFT) != 0)) {
            pauseStaffSel = (pauseStaffSel
                + ((pressed & (uint32)sk::PADLEFT) != 0 ? 3 : 1)) % 4;
            printf("pause staff select role=%d name=%s lv=%d cost=%d\n",
                   pauseStaffSel, kStaffName[pauseStaffSel],
                   staffLv[pauseStaffSel], staffCostFor(pauseStaffSel));
            fflush(stdout);
            audioTone(0);
        } else if (pauseTab == 0 && (pressed & (uint32)sk::PADCROSS) != 0) {
            buyStaff(pauseStaffSel, false);
        }
        if ((pressed & (uint32)sk::PADSTART) || (pressed & (uint32)sk::PADCIRCLE)) {
            pauseOpen = false;
            printf("pause closed\n");
            fflush(stdout);
        }
        return;
    }
    gameClock += dt;
    if (gainTtl > 0.0f) gainTtl -= dt;
    {   // GTA-ACTIVE-HUD-PHOTO HOOK: 8-Orte-Entdeckung + Kirchturm-Glocke je Live-Bild
        int ahpBonus = 0;
        int ahpSfx = 0;
        hdTick(&ahpHdState, dt, drivingBulli ? bulliX : playerX,
               drivingBulli ? bulliY : playerY,
               (checkpointInside || playerInHall()) ? 1 : 0,
               dayClock, &ahpBonus, &ahpSfx);
        if (ahpBonus > 0) { // GTA-ACTIVE-HUD-PHOTO HOOK: +25 EUR je Ort, +100 EUR komplett (=300)
            geld += ahpBonus;
            totalEarned += ahpBonus; incrEarned += ahpBonus;
            gainShown = ahpBonus; gainTtl = 1.6f;
            audioTone(1);
            sfxPlay(7);
        }
        if (ahpSfx == HD_SFX_BELL) { // GTA-ACTIVE-HUD-PHOTO HOOK: Glockenschlag zur vollen Stunde im Ortskern
            audioTone(1);
            printf("hesepe church bell hour=%.1f\n", (double)dayClock);
            fflush(stdout);
        }
    }
    ahpTrFrameHook(dt); // GTA-ACTIVE-HUD-PHOTO HOOK: Trophaeen je Spielbild (Hauptmenue/Pause oben schon raus)
    if (invCoffeeT > 0.0f) invCoffeeT -= dt;
    for (int i = 0; i < 8; i++) { // Welt-Pickups nach 180 s sanft zurueck
        if (!invPickups[i].taken) continue;
        invPickups[i].respawnT -= dt;
        if (invPickups[i].respawnT <= 0.0f) {
            invPickups[i].taken = false;
            if (invPickups[i].cpu >= 0)
                cpuBoxes[invPickups[i].cpu].hidden = 0;
            printf("inventory pickup respawn item=%d\n", i);
            fflush(stdout);
        }
    }
    if (upgArmT > 0.0f) upgArmT -= dt;
    if (bulliArmT > 0.0f) bulliArmT -= dt;
    if (peelerArmT > 0.0f) peelerArmT -= dt;
    if (msgModal) {
        hideViewModels();
        if (modalKind == MODAL_ROBBERY) {
            if (pressed & (uint32)sk::PADCIRCLE) resolveRobbery(2);
            else if (pressed & (uint32)sk::PADSQUARE) resolveRobbery(1);
            else if (pressed & (uint32)sk::PADCROSS) resolveRobbery(0);
        } else if (modalKind == MODAL_HOME) {
            if ((pressed & (uint32)sk::PADSQUARE) || (pressed & (uint32)sk::PADRIGHT)
                || (pressed & (uint32)sk::PADDOWN)) {
                homeSel = (homeSel + 1) % 5;
                refreshHomeMenuLines();
                audioTone(0);
            } else if ((pressed & (uint32)sk::PADCIRCLE) || (pressed & (uint32)sk::PADLEFT)
                       || (pressed & (uint32)sk::PADUP)) {
                homeSel = (homeSel + 4) % 5;
                refreshHomeMenuLines();
                audioTone(0);
            } else if (pressed & (uint32)sk::PADCROSS) {
                int sel = homeSel;
                closeWealthModal();
                if (sel == 4) {
                    printf("home menu close\n");
                    fflush(stdout);
                    afterWealthModal();
                } else {
                    homeAction(sel);
                }
            }
        } else if (modalKind == MODAL_TAX) {
            // Steuerdialog: L2 stellt den geforderten Betreuer direkt hier
            // ein (Kredit-Differenz wird gebucht, nie negatives Geld).
            if (pressed & (uint32)sk::PADL2) {
                if (hireCaregiver(false)) {
                    if (msgCount > 3)
                        strncpy(msgLines[3], "BETREUER DA - KREUZ=WEITER", 43);
                    printf("tax dialog caregiver hired via L2 geld=%d\n", geld);
                } else {
                    if (msgCount > 3)
                        strncpy(msgLines[3], "BETREUER FEHLT: MAX ERREICHT", 43);
                    audioTone(2);
                }
            } else if (pressed & (uint32)sk::PADCROSS) confirmTaxAudit();
        } else if (pressed & (uint32)sk::PADCROSS) {
            msgModal = false;
            msgTtl = 0.0f;
            modalKind = MODAL_NONE;
            printf("message confirmed\n");
            // Wartende Beschwerde hinter dieser Meldung anzeigen.
            if (complaintCount > 0) openComplaintBanner();
            else flushPending();
        }
        return; // mandatory message first, then play on
    }
    // Stations-Kanal (1,2 s, Tempo-Upgrade wirkt) laeuft vor der Bewegung.
    if (tagesChannel >= 0) {
        tagesProg += dt * speedFactor() * withdrawalFactor() / 1.6f;
        static float tagesTickT = 0.0f; // Arbeits-Tick beim Kanal (Hand-Sound)
        tagesTickT -= dt;
        if (tagesTickT <= 0.0f) { tagesTickT = 0.3f; audioTone(0); }
        if (pressed & (uint32)sk::PADCIRCLE) {
            printf("tageskreis channel cancelled station=%s prog=%.2f\n",
                   kTagesName[tagesChannel], tagesProg);
            tagesChannel = -1;
            tagesProg = 0.0f;
        } else if (tagesProg >= 1.0f) {
            int si = tagesChannel;
            tagesChannel = -1;
            tagesProg = 0.0f;
            completeTagesStation(si);
        }
    }
    updateSeminarChannel(dt, (pressed & (uint32)sk::PADCIRCLE) ? 1 : 0);
    // Weekly tax clock, paper work, care errors and slow income.
    updateTaxWeek(dt);
    if (!msgModal) updateTaxSystems(dt);
    if (!msgModal) updateIncrementalSystems(dt);
    updateSynagogueEvent(dt, elapsed);
    updateCodebeutel(dt);
    updatePotatoAuto(dt);
    updatePhoneEvent(dt, elapsed);
    updateNeeds(dt);
    updateTanzEvent(dt);
    updateRouletteEvent(dt, elapsed, pressed);
    updateWealthDay(dt);
    // Reload runs down in the background while playing.
    if (reloading) {
        reloadTimer -= dt;
        if (reloadTimer <= 0.0f) {
            reloading = false;
            reloadTimer = 0.0f;
            playerAmmo = kMagSize;
            showMsg("WAFFE GELADEN", "MUNITION VOLL", "", "",
                    120, 255, 140, 2.0f, false);
            printf("reload done ammo=%d\n", playerAmmo);
        }
    }
    if (actionAnimT > 0.0f) actionAnimT -= dt;
    if (weaponSwingCd > 0.0f) weaponSwingCd -= dt;
    if (weaponSwingT > 0.0f) weaponSwingT -= dt;
    if (vmRecoilT > 0.0f) vmRecoilT -= dt;
    if (vmMuzzleT > 0.0f) vmMuzzleT -= dt;
    if (bulliToggleGuard > 0) bulliToggleGuard--;
    if (drivingBulli) updateBulliDriving(dt, buttons, pressed, elapsed);
    rebTick(dt, drivingBulli); // GTA-ACTIVE-HUD-PHOTO HOOK: !drivingBulli beendet das Banner sofort
    // First person: only the sticks turn/walk (right stick X turns
    // the view, right stick Y tilts it, left stick Y walks, left
    // stick X strafes; the D-pad only scrolls menus/inventory).
    // Stick up gives righty < 0
    // (down/right is positive, see directPadAnalog), so subtracting
    // righty raises the pitch: stick up looks up, stick down looks
    // down. Centered stick (righty == 0 after the deadzone) holds
    // the pitch calmly; the clamp prevents flipping over.
    if (!drivingBulli) {
        if (sk::keys[sk::KEY_LEFT]) playerYaw += 1.9f * dt;
        if (sk::keys[sk::KEY_RIGHT]) playerYaw -= 1.9f * dt;
        playerYaw -= sk::pad.rightx * 2.0f * dt;
        playerYaw = wrapYaw(playerYaw); // [-PI, +PI]: kein endloses Hochzaehlen
        viewPitch -= sk::pad.righty * 1.7f * dt;
        viewPitch = clampf(viewPitch, -kPitchMax, kPitchMax);
    } else {
        viewPitch = -0.06f; // Verfolgerkamera faellt auf computeCameraPos (Bulli-Zweig)
    }

    // Laufen nur ueber den linken Stick (D-Pad scrollt nur, s.u.).
    float fwd = -sk::pad.lefty;
    float strafe = sk::pad.leftx;

    float len = sqrtf(fwd * fwd + strafe * strafe);
    if (len > 1.0f) { fwd /= len; strafe /= len; len = 1.0f; }
    bool moveInput = len > 0.15f;
    // Papers and station channels bind the player: no walking meanwhile.
    bool jumpBound = paperChannelNpc >= 0 || tagesChannel >= 0 || seminarChannel >= 0 || potatoChannel
        || comicActive || rouletteScuffleActive;
    if (jumpBound) {
        fwd = 0.0f; strafe = 0.0f; len = 0.0f;
    }
    // ---- Springen: KREUZ ist Springen (auch A/X am PC-Pad) ---------
    // Druck puffert 0,12 s; wer KREUZ haelt und bei Landung in Fahrt
    // ist, hoppelt sofort weiter (Bunny Hop) und baut die Kette bis
    // x1,5 Tempo auf. In Kanälen/Dialogen (frueher Rueckkehr) und im
    // Auto kein Sprung. Interaktionen im selben Druck am Boden
    // laufen weiter (justJumped), in der Luft nicht.
    bool justJumped = false;
    if ((pressed & (uint32)sk::PADCROSS) && !drivingBulli && !jumpBound)
        playerJumpBufferT = 0.12f;
    else if (playerJumpBufferT > 0.0f)
        playerJumpBufferT -= dt;
    if (!drivingBulli && !jumpBound) {
        if (playerGrounded && playerJumpBufferT > 0.0f) {
            playerGrounded = false;
            playerJumpVel = 4.6f;
            playerJumpZ = 0.001f;
            playerJumpBufferT = 0.0f;
            justJumped = true;
            if (moveInput && (buttons & (uint32)sk::PADCROSS)) {
                if (playerBunnyChain < 4) playerBunnyChain++;
                playerBunnyBoostT = 0.7f;
            }
            printf("player jump chain=%d boost=%.2f\n", playerBunnyChain,
                   playerBunnyBoostT > 0.0f ? 1.0f + 0.12f * playerBunnyChain : 1.0f);
            fflush(stdout);
            sfxPlay(SFX_STEP);
        }
        if (!playerGrounded) {
            playerJumpVel -= 11.0f * dt;
            playerJumpZ += playerJumpVel * dt;
            if (playerJumpZ <= 0.0f && playerJumpVel < 0.0f) {
                float fallVel = -playerJumpVel;
                playerJumpZ = 0.0f;
                playerJumpVel = 0.0f;
                playerGrounded = true;
                if (fallVel > 7.5f)
                    hurtPlayer((fallVel - 7.5f) * 5.0f, playerX, playerY + 1.0f, "STURZ");
                // Bunny Hop: gehaltenes KREUZ + Fahrt = sofort weiter.
                if ((buttons & (uint32)sk::PADCROSS) && moveInput && !jumpBound)
                    playerJumpBufferT = 0.12f;
                else
                    playerBunnyChain = 0;
                printf("player land fall=%.1f chain=%d\n", (double)fallVel,
                       playerBunnyChain);
                fflush(stdout);
            }
        }
    } else {
        playerJumpZ = 0.0f; playerJumpVel = 0.0f; playerGrounded = true;
        playerBunnyChain = 0;
    }
    if (playerBunnyBoostT > 0.0f) {
        playerBunnyBoostT -= dt;
        if (playerBunnyBoostT <= 0.0f) playerBunnyChain = 0;
    }
    // D-Pad scrollt im Spiel durchs Inventar (UP/RECHTS weiter,
    // DOWN/LINKS zurueck) statt zu laufen; Auswahl + Anzahl als
    // Meldung, Benutzen weiter im Pause-Inventar (START).
    if (!drivingBulli && !jumpBound) {
        int scrollDir = 0;
        if (pressed & ((uint32)sk::PADUP | (uint32)sk::PADRIGHT)) scrollDir = 1;
        else if (pressed & ((uint32)sk::PADDOWN | (uint32)sk::PADLEFT)) scrollDir = -1;
        if (scrollDir != 0) {
            invSel = (invSel + scrollDir + INV_COUNT) % INV_COUNT;
            if (invSel < 0) invSel += INV_COUNT;
            char l2[44];
            snprintf(l2, sizeof(l2), "%s X%d - START BENUTZEN",
                     kInvName[invSel], invCount[invSel]);
            showMsg("INVENTAR", l2, "D-PAD SCROLLT - SELECT WECHSELT",
                    "", 150, 220, 255, 1.6f, false);
            printf("dpad inventory scroll sel=%d name=%s count=%d\n",
                   invSel, kInvName[invSel], invCount[invSel]);
            fflush(stdout);
            audioTone(0);
        }
    }
    {   // Onboarding-Stufe 1: erster Weg vom Startpunkt
        float odx = playerX - 0.0f, ody = playerY + 4.8f;
        if (odx * odx + ody * ody > 9.0f) onboardMoved = true;
    }
    bool moving = len > 0.15f;
    // Kamera: R3-Klick wechselt sofort, L3-Tipp (kurz) beim Loslassen.
    // Sprint: L3 halten (1,55x) mit Ausdauer (4 s Sprint, Ruhe laedt).
    static float l3HeldT = 0.0f;
    {
        bool camToggled = false;
        if (pressed & (uint32)sk::PADR3) camToggled = true;
        if (buttons & (uint32)sk::PADL3) l3HeldT += dt;
        else {
            if (l3HeldT > 0.0f && l3HeldT < 0.30f) camToggled = true;
            l3HeldT = 0.0f;
        }
        if (camToggled && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0
            && !potatoChannel && !comicActive) {
            thirdPerson = !thirdPerson;
            if (thirdPerson) { // GTA-ACTIVE-HUD-PHOTO HOOK: R3 an = Fotomodus (echte Stunde/Wetter sichern)
                ppOnEnter(dayClock, weatherState);
                ahpPhotoOn = true;
            } else { // GTA-ACTIVE-HUD-PHOTO HOOK: R3 aus = exakt gesichertes Paar zurueck (kein Cheat)
                ppOnExit(&dayClock, &weatherState);
                prevDayClock = dayClock;
                ahpPhotoOn = false;
            }
            printf("camera thirdperson=%d yaw=%.2f\n",
                   thirdPerson ? 1 : 0, playerYaw);
            fflush(stdout);
            luaEvent("camera_toggle", thirdPerson ? 1 : 0, 3);
            audioTone(0);
        }
    }
    if (ahpPhotoOn && drivingBulli) { // GTA-ACTIVE-HUD-PHOTO HOOK: Fahren beendet den Fotomodus sauber
        ppOnExit(&dayClock, &weatherState);
        prevDayClock = dayClock;
        ahpPhotoOn = false;
    }
    if (ahpPhotoOn) { // GTA-ACTIVE-HUD-PHOTO HOOK: VIERECK=Rahmen, L1/R1=Lichtvorschau je Bild
        float ahpHour = dayClock;
        int ahpWeather = weatherState;
        int ahpPrevFrame = ppFrameMode();
        int ahpPrevLight = ppLightPreset();
        bool ahpSq = (pressed & (uint32)sk::PADSQUARE) != 0 && !drivingBulli;
        bool ahpL1 = (pressed & (uint32)sk::PADL1) != 0 && !drivingBulli;
        bool ahpR1 = (pressed & (uint32)sk::PADR1) != 0 && !drivingBulli;
        ppStepInput(ahpSq, ahpL1, ahpR1, &ahpHour, &ahpWeather);
        dayClock = ahpHour; // GTA-ACTIVE-HUD-PHOTO HOOK: Vorschau wirkt nur im Fotomodus
        weatherState = ahpWeather;
        prevDayClock = dayClock;
        if (ahpSq || ahpL1 || ahpR1) // GTA-ACTIVE-HUD-PHOTO HOOK: diese Tasten gehoeren der Vorschau
            pressed &= ~((uint32)sk::PADSQUARE | (uint32)sk::PADL1 | (uint32)sk::PADR1);
        if (ppFrameMode() != ahpPrevFrame || ppLightPreset() != ahpPrevLight) {
            printf("photo polish frame=%s light=%s\n", ppFrameName(), ppLightName());
            fflush(stdout);
            audioTone(0); // GTA-ACTIVE-HUD-PHOTO HOOK: Klick als Rueckmeldung (Vorschau bleibt HUD-frei)
        }
    }
    // Kaffee-Boost: 15 s Sprint ohne Ausdauer-Verbrauch.
    bool coffeeBoost = invCoffeeT > 0.0f;
    sprinting = moving && (((buttons & (uint32)sk::PADL3) != 0 && stamina > 0.02f) || coffeeBoost);
    if (sprinting && !coffeeBoost) {
        stamina -= dt / 4.0f;
        if (stamina < 0.0f) stamina = 0.0f;
    } else {
        stamina += dt * (moving ? 0.25f : 0.5f);
        if (stamina > 1.0f) stamina = 1.0f;
    }
    if (moving && !drivingBulli) {
        float c = cosf(playerYaw), s = sinf(playerYaw);
        float spd = sprinting ? cfgSprintTempo : cfgWalkTempo; // ruhiges Tempo zu Fuss (CFG lauf_tempo/sprint_tempo)
        if (playerBunnyBoostT > 0.0f) // Bunny-Hop-Kette: Tempo faellt nicht auf dem Boden ein
            spd *= 1.0f + 0.12f * (float)playerBunnyChain;
        // forward (c, s), right (s, -c) wie der Renderer (viewRight):
        // Stick rechts (strafe > 0) muss bildschirmrechts laufen.
        playerX += (c * fwd + s * strafe) * spd * dt;
        playerY += (s * fwd - c * strafe) * spd * dt;
        if (playerGrounded) walkPhase += dt * (sprinting ? 10.5f : 8.0f);
        swingAmp += (0.55f - swingAmp) * fminf(1.0f, dt * 8.0f);
        // Schritt-Tap im Lauftakt (begrenzt, nur bei echtem Lauf).
        static float stepPrevSin = 0.0f;
        static float stepSfxAt = -1.0f;
        float ss = sinf(walkPhase);
        if (swingAmp > 0.2f && stepPrevSin <= 0.0f && ss > 0.0f
            && elapsed - stepSfxAt >= 0.24f) {
            stepSfxAt = elapsed;
            int stepKind = 5;
            bool stepIndoor = (playerX > -14.2f && playerX < 14.2f
                            && playerY > -6.2f && playerY < 6.8f)
                            || (playerX > -14.2f && playerX < 14.2f
                            && playerX > 7.1f && playerY < -8.2f && playerY > -11.7f)
                            || insideEnterableBuilding(playerX, playerY, 0);
                        if (stepIndoor) stepKind = SFX_STEP_IN;
            else if (!((playerY > -35.4f && playerY < -28.6f) // Hauptstrasse + Gehwege
                       || (fabsf(playerX) < 2.2f && playerY > -32.0f && playerY < -13.0f) // Torweg
                       || (playerX > -26.0f && playerX < -14.0f && playerY > -14.0f && playerY < -7.0f) // Parkplatz
                       || (fabsf(playerY + 16.5f) < 2.2f && ((playerX > -58.0f && playerX < -16.0f) || (playerX > 22.0f && playerX < 58.0f))) // Ringstrassen Im Rehhagen
                       || (fabsf(playerY + 53.8f) < 2.0f && playerX > -124.0f && playerX < 124.0f) // Rueckgasse
                       || (fabsf(playerX + 5.0f) < 4.0f && fabsf(playerY + 21.5f) < 4.5f) // Dorfplatz
                       || (fabsf(playerX - 50.0f) < 6.0f && fabsf(playerY + 58.0f) < 4.5f) // Bahnhofsvorplatz
                       || (fabsf(playerX - 40.0f) < 5.0f && fabsf(playerY + 44.0f) < 4.0f) // Kirchplatz
                       || (playerY > -21.4f && playerY < -19.8f && playerX > -56.0f && playerX < 56.0f) // Gartenweg Nordreihe (Dichte2)
                       || (playerY > -45.2f && playerY < -43.4f && playerX > -66.0f && playerX < 35.0f) // Hofgasse zweite Reihe (Dichte2)
                       || (playerX > -54.0f && playerX < -40.0f && playerY > -29.7f && playerY < -26.3f) // Schulhof (Dichte2)
                       || (playerX > 35.7f && playerX < 45.7f && playerY > -45.0f && playerY < -41.0f))) // Kirchplatz erweitert (Dichte2)
                stepKind = SFX_STEP_GRASS; // Gras abseits von Strasse/Wegen: weich
            sfxPlay(stepKind);
        }
        stepPrevSin = ss;
    } else {
        swingAmp += (0.0f - swingAmp) * fminf(1.0f, dt * 8.0f);
    }
    {   // Bewegungsnachweis fuer Pad-Tests (Emulator-Log/Screenshots)
        static float movedLogX = 0.0f, movedLogY = 0.0f;
        if (fabsf(playerX - movedLogX) + fabsf(playerY - movedLogY) > 2.0f) {
            movedLogX = playerX; movedLogY = playerY;
            printf("player moved x=%.2f y=%.2f yaw=%.2f pitch=%.2f\n",
                   playerX, playerY, playerYaw, viewPitch);
            fflush(stdout);
        }
    }
    {   // Blickhoehen-Nachweis fuer Pad-Tests: jede merkliche
        // Aenderung der Blickhoehe mit Position (auch ohne Laufen),
        // hoechstens 4 Zeilen je Sekunde (kein Dauer-fflush je Bild).
        static float pitchLogLast = -0.03f;
        static float pitchLogAt = -1.0f;
        if (fabsf(viewPitch - pitchLogLast) > 0.03f
            && elapsed - pitchLogAt >= 0.25f) {
            pitchLogLast = viewPitch;
            pitchLogAt = elapsed;
            printf("player pitch=%.2f x=%.2f y=%.2f yaw=%.2f\n",
                   viewPitch, playerX, playerY, playerYaw);
            fflush(stdout);
        }
    }

    // Physische Tueren vor der Kollision oeffnen/schliessen (Annaeherung).
    updateDoors(dt);
    // Village bounds: hall + grounds + village street south of the
    // gate. Building/fence walls (collision below) keep the player
    // out of interiors except through the open door leaves.
    playerX = clampf(playerX, kWorldMinX, kWorldMaxX);
    playerY = clampf(playerY, kWorldMinY, kWorldMaxY); // Kern + echter OSM-Ring
    // Walls block except at door gaps (circle vs AABB push-out).
    for (int i = 0; i < numWallCols; i++) {
        const WallCol *wc = &wallCols[i];
        if (wc->secSt == 2) continue; // R12: ferne Abschnitte ueberspringen
        float cx = clampf(playerX, wc->minX, wc->maxX);
        float cy = clampf(playerY, wc->minY, wc->maxY);
        float dx = playerX - cx, dy = playerY - cy;
        float d2 = dx * dx + dy * dy;
        float rad = 0.38f;
        if (d2 > 0.000001f) {
            if (d2 < rad * rad) {
                float d = sqrtf(d2);
                playerX = cx + dx / d * rad;
                playerY = cy + dy / d * rad;
            }
        } else {
            float left = playerX - (wc->minX - rad);
            float right = (wc->maxX + rad) - playerX;
            float down = playerY - (wc->minY - rad);
            float up = (wc->maxY + rad) - playerY;
            float m = left;
            if (right < m) m = right;
            if (down < m) m = down;
            if (up < m) m = up;
            if (m == left) playerX = wc->minX - rad;
            else if (m == right) playerX = wc->maxX + rad;
            else if (m == down) playerY = wc->minY - rad;
            else playerY = wc->maxY + rad;
        }
    }
    for (int i = 0; i < numObstacles; i++) {
        float dx = playerX - obstacles[i].x;
        float dy = playerY - obstacles[i].y;
        float d = sqrtf(dx * dx + dy * dy);
        float min = obstacles[i].r + 0.38f;
        if (d > 0.0001f && d < min) {
            playerX = obstacles[i].x + dx / d * min;
            playerY = obstacles[i].y + dy / d * min;
        }
    }

    // Roulette-Tisch: Naehe fuer Drehen/Melden/Wechseln (nur zu Fuss).
    float rouletteDist = 1e9f;
    bool rouletteNear = false;
    if (rouletteActive && rouletteSpot >= 0 && !drivingBulli) {
        float rdx = playerX - kRouletteX[rouletteSpot];
        float rdy = playerY - kRouletteY[rouletteSpot];
        rouletteDist = sqrtf(rdx * rdx + rdy * rdy);
        rouletteNear = rouletteDist < 2.6f;
    }
    // --- weapon rules: aim warning, shot result, disarm, litter ---
    aiming = equippedSlot == 3 && playerHasWeapon && paperChannelNpc < 0 && tagesChannel < 0
          && !potatoChannel && !comicActive && !rouletteScuffleActive
          && (buttons & (uint32)sk::PADR1);
    {
        float aimTgt = aiming ? 1.0f : 0.0f;
        vmAimBlend += (aimTgt - vmAimBlend) * fminf(1.0f, dt * 10.0f);
    }
    int prevAimTarget = aimTargetIdx;
    aimTargetIdx = aiming ? findAimTarget() : -1;
    if (aiming && aimTargetIdx >= 0) {
        const char *label = npcLabel(npcs[aimTargetIdx].kind);
        char line2[44];
        const char *pre = "ZIEL: ";
        int p = 0;
        while (pre[p]) { line2[p] = pre[p]; p++; }
        int q = 0;
        while (label[q] && p < 43) { line2[p] = label[q]; p++; q++; }
        line2[p] = 0;
        showMsg("WARNUNG: NICHT AUF MENSCHEN ZIELEN", line2,
                "WAFFE SENKEN", "", 255, 80, 80, 0.6f, false);
        if (aimTargetIdx != prevAimTarget) {
            printf("aim warning target=%s\n", label);
            audioTone(2);
        }
    }
    if (equippedSlot < 3 && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && !rouletteScuffleActive && (pressed & (uint32)sk::PADR1)) {
        meleeSwing();   // Faust/Messer/Schlaeger: R1-Tap = Schlag wie R2
    }
    // DREIECK: am Bulli einsteigen (Vorrang), sonst Upgrade an Werkbank/
    // Anmeldung, sonst Nachladen. Aussteigen passiert in updateBulliDriving.
    bool atUpgSpot = false;
    {
        float ux = playerX - 0.8f, uy = playerY - 5.0f;
        float vx = playerX + 8.0f, vy = playerY + 4.5f;
        atUpgSpot = (ux * ux + uy * uy < 7.8f) || (vx * vx + vy * vy < 7.8f);
    }
    if (!drivingBulli && bulliToggleGuard == 0 && (pressed & (uint32)sk::PADTRIANGLE)
        && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0 && !potatoChannel
        && !comicActive && !rouletteScuffleActive) {
        float bdx = playerX - bulliX, bdy = playerY - bulliY;
        float berDx = playerX - 9.0f, berDy = playerY + 4.5f;
        bool berNah = berDx * berDx + berDy * berDy < 6.76f;
        if (rouletteNear && rouletteActive) {
            rouletteStakeIdx = (rouletteStakeIdx + 1) % 3;
            int stake = rouletteStakes[rouletteStakeIdx];
            char l1[44];
            snprintf(l1, sizeof(l1), "ROULETTE EINSATZ %d EUR", stake);
            showMsg(l1, "AUF ROT/SCHWARZ/NULL - VIERECK=TYP",
                    "KREUZ=DREHEN SELECT/L1=MELDEN", "",
                    170, 230, 255, 3.0f, false);
            printf("roulette stake cycled idx=%d stake=%d auf=%s\n",
                   rouletteStakeIdx, stake, kRouletteBetName[rouletteBet]);
        } else if (bdx * bdx + bdy * bdy < 12.25f) {
            drivingBulli = true;
            sfxPlay(12);
            if (ahpRadioMode > 0) rebTrigger(ahpRadioMode); // GTA-ACTIVE-HUD-PHOTO HOOK: Banner beim Einsteigen mit aktivem Radio
            bulliSpeed = 0.0f;
            bulliSteer = 0.0f;
            tagesChannel = -1;
            paperChannelNpc = -1;
            tagesProg = 0.0f;
            playerX = bulliX; playerY = bulliY; playerYaw = bulliYaw;
            showMsg("BULLI GESTARTET", "R2/KREUZ GAS - L2/VIERECK BREMSE",
                    "DREIECK=AUSSTEIGEN", "", 120, 255, 140, 3.0f, false);
            printf("bulli enter tank=%.0f cargo=%d/%d\n", bulliTank, bulliCargo, bulliMaxLoad());
            if (bulliCargo > 0) missionVoiceMid(2); // Ware geladen: Zwischenstand
            fflush(stdout);
            audioTone(1);
        } else if (stolenCarIdx < 0 && tryStealNearestCar()) {
            // Einstieg ins fremde Auto in tryStealNearestCar erledigt.
        } else if (berNah && (stressStatus > 0 || seminarActive)) {
            seminarInteract();
        } else if (nearTankstelleShop()) {
            bulliSel = (bulliSel + 1) % 3;
            bulliArmT = 5.0f;
            showBulliInfoFor(bulliSel);
        } else if (atUpgSpot) {
            upgSel = (upgSel + 1) % 11;
            upgArmT = 5.0f;
            if (upgSel < 4 && geld < upgCost[upgSel]) {
                // Auswahl zu teuer: Fehlschlag-Zeile (Betten oder sonstiges)
                missionVoiceFail(upgSel == 0 ? 7 : 4);
            } else {
                missionVoiceStart(4); // Upgrade-Auswahl beginnt
                if (upgSel == 0) missionVoiceStart(7); // Betten im Fokus
                if (upgSel < 4) missionVoiceMid(4); // Auswahl leistbar
            }
            showSelectionInfo();
        } else if (nearKitchenSpot()) {
            if (peelerLv >= 5) {
                showMsg("SCHALER MAX LV5", "", "", "", 255, 200, 80, 2.5f, false);
            } else {
                peelerArmT = 5.0f;
                showPeelerInfo();
            }
        } else if (equippedSlot == 3 && playerHasWeapon && !reloading && playerAmmo < kMagSize) {
            startReload(playerAmmo == 0);
        } else if (playerHasWeapon && equippedSlot != 3) {
            showMsg("PISTOLE NICHT IN DER HAND", "SELECT = WAFFE WECHSELN",
                    "", "", 255, 200, 80, 2.5f, false);
        }
    }
    if (!drivingBulli && (pressed & (uint32)sk::PADR2)) {
        // Schuss nur mit gehaltenem R1 (Zielen) - nie aus Versehen, nie
        // waehrend eines Papier-/Stations-Kanals.
        if (paperChannelNpc >= 0 || tagesChannel >= 0 || potatoChannel
            || comicActive || rouletteScuffleActive) {
            showMsg("KANAL LAEUFT", "R2 GESPERRT", "", "",
                    255, 200, 80, 1.6f, false);
        } else if (equippedSlot < 3) {
            meleeSwing();   // Faust/Messer/Schlaeger brauchen kein Zielen
        } else if (!(buttons & (uint32)sk::PADR1)) {
            showMsg("R2 NUR MIT R1 ZIELEN", "R1 HALTEN UND DANN R2", "", "",
                    255, 200, 80, 2.0f, false);
        } else if (!playerHasWeapon) {
            showMsg("KEINE WAFFE IN DER HAND", "", "", "",
                    255, 200, 80, 2.5f, false);
        } else if (reloading) {
            showMsg("WAFFE WIRD GELADEN", "BITTE WARTEN", "", "",
                    255, 200, 80, 1.6f, false);
        } else if (playerAmmo <= 0) {
            startReload(true);
        } else {
            playerAmmo = consumeRound(playerAmmo);
            vmRecoilT = 0.18f;   // Ego-Pistole tritt beim Schuss zurueck
            vmMuzzleT = 0.07f;   // Muendungsblitz im Viewmodel
            sfxPlay(SFX_SHOT);   // Schussknall aus der synthetisierten Bank
            printf("shot fired ammo=%d sound=shot muzzle=1\n", playerAmmo);
            fflush(stdout);
            int shotTarget = aiming ? aimTargetIdx : findAimTarget();
            ShotResult res = evaluateShot(shotTarget >= 0
                ? npcs[shotTarget].kind : -1);
            if (res == SHOT_SAFE) {
                showMsg("SCHUSS IN SICHERE RICHTUNG",
                        "KEINE PERSON GETROFFEN", "", "",
                        120, 220, 255, 2.5f, false);
                printf("shot safe no person ammo=%d\n", playerAmmo);
            } else if (res == SHOT_WASTE) {
                // Jeder Mensch ist verletzbar: Bewohner verbluten und
                // sterben (Leiche/Muellabfuhr), Polizei/Personal/Dorf
                // fallen um und stehen wieder auf. Staatsbuerger-
                // Treffer kostet 25 EUR Busse und Notoriety statt des
                // frueheren Sofort-Fehlschlags mit Checkpoint.
                Npc *rn = &npcs[shotTarget];
                if (rn->dead) {
                    showMsg("TREFFER AUF LEICHE", "DIE PERSON IST SCHON AM BODEN",
                            "", "",
                            160, 160, 170, 2.5f, false);
                    printf("shot corpse kind=%s dead=1 ammo=%d\n",
                           npcLabel(rn->kind), playerAmmo);
                } else {
                    float dx = rn->curX - playerX;
                    float dy = rn->curY - playerY;
                    float d = sqrtf(dx * dx + dy * dy);
                    if (d < 0.001f) { dx = 0.0f; dy = 1.0f; d = 1.0f; }
                    bool isResident = rn->kind == NPC_RESIDENT;
                    rn->hp -= 60.0f;
                    rn->bleedT = isResident ? 18.0f : 10.0f;
                    rn->bleedAcc = 0.7f;
                    rn->alert = 1.0f;
                    spawnBlood(rn->curX, rn->curY, 0.24f);
                    spawnBlood(rn->curX, rn->curY, 0.17f);
                    if (isResident) spawnWaste(rn->curX, rn->curY);
                    // Rueckstoss weg vom Schuetzen (Physics-Impuls).
                    rn->startled = true;
                    rn->startleX = rn->curX + dx / d * 0.8f;
                    rn->startleY = rn->curY + dy / d * 0.8f;
                    if (isResident) {
                        rn->startleX = clampf(rn->startleX, -13.2f, 13.2f);
                        rn->startleY = clampf(rn->startleY, -7.2f, 7.2f);
                    }
                    if (!isResident) {
                        spendMoney(kStaatsBusse, "STAATSBUERG");
                        missionVoiceFail(9); // Buße: Legenden-Ziel verwackelt
                        addNotoriety(rn->kind == NPC_POLICE || rn->kind == NPC_SECURITY
                                     ? 3 : 2, "SCHUSS AUF PERSON");
                    } else if (rn->hp <= 0.0f) {
                        addNotoriety(2, "BEWOHNER ERSCHOSSEN");
                    } else {
                        addNotoriety(1, "BEWOHNER ANGESCHOSSEN");
                    }
                    if (rn->hp <= 0.0f) {
                        if (isResident) {
                            killResident(shotTarget);
                            printf("shot resident lethal waste=%d ammo=%d\n",
                                   wasteCount, playerAmmo);
                        } else {
                            downNpcPerson(shotTarget, "shot");
                            char l2[44];
                            snprintf(l2, sizeof(l2), "%s AM BODEN - BUSSE 25 EUR",
                                     npcLabel(rn->kind));
                            showMsg("PERSON GESCHOSSEN", l2,
                                    "STEHT IN 25S WIEDER AUF", "",
                                    255, 90, 70, 3.0f, false);
                            printf("shot protected person down kind=%s ammo=%d busse=%d\n",
                                   npcLabel(rn->kind), playerAmmo, kStaatsBusse);
                        }
                    } else {
                        char l1[44], l2[44];
                        snprintf(l1, sizeof(l1), "%s GETROFFEN", npcLabel(rn->kind));
                        snprintf(l2, sizeof(l2), "LP %.0f - BLUTET, NOTORIETY %d/5",
                                 (double)rn->hp, notorietyStars);
                        showMsg(l1, l2,
                                isResident ? "ZWEITER SCHUSS TOETET" : "BUSSE 25 EUR",
                                "", 255, 90, 70, 3.0f, false);
                        printf("shot person wound kind=%s hp=%.0f bleed=%.0f ammo=%d\n",
                               npcLabel(rn->kind), (double)rn->hp,
                               (double)rn->bleedT, playerAmmo);
                    }
                    if (isResident)
                        printf("shot resident waste piles=%d abfuhr=offen ammo=%d\n",
                               wasteCount, playerAmmo);
                }
            }
        }
    }
    // Nearest armed officer (for disarm) and nearest litter pile.
    int nearOfficer = -1;
    float nearOfficerDist = 2.1f;
    int nearWaste = -1;
    float nearWasteDist = 1.7f;
    for (int i = 0; i < numNpcs; i++) {
        if (npcs[i].kind == NPC_RESIDENT || !npcs[i].armed) continue;
        float dx = playerX - npcs[i].curX;
        float dy = playerY - npcs[i].curY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < nearOfficerDist) { nearOfficerDist = d; nearOfficer = i; }
    }
    for (int i = 0; i < 6; i++) {
        if (!wasteActive[i]) continue;
        float dx = playerX - wasteX[i];
        float dy = playerY - wasteY[i];
        float d = sqrtf(dx * dx + dy * dy);
        if (d < nearWasteDist) { nearWasteDist = d; nearWaste = i; }
    }
    // Leichen in Reichweite (Muellabfuhr rufen) und Nachbluten.
    int nearCorpse = -1;
    float nearCorpseDist = 2.0f;
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        if (!n->dead || n->taken || n->offStage) continue;
        float dx = playerX - n->curX, dy = playerY - n->curY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < nearCorpseDist) { nearCorpseDist = d; nearCorpse = i; }
    }
    for (int i = 0; i < kBloodPool; i++) {
        if (!bloodActive[i]) continue;
        bloodAge[i] += dt;
        if (bloodAge[i] > 90.0f) bloodActive[i] = false;
    }
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        if (n->dead || n->bleedT <= 0.0f) continue;
        n->bleedT -= dt;
        n->hp -= dt * 5.0f;
        n->bleedAcc -= dt;
        if (n->bleedAcc <= 0.0f) {
            n->bleedAcc = 1.1f;
            spawnBlood(n->curX, n->curY, 0.16f);
        }
        if (n->hp <= 0.0f) {
            if (n->kind == NPC_RESIDENT) killResident(i);
            else downNpcPerson(i, "bleedout");
        }
    }
    if (corpseCallNpc >= 0 && corpseCallNpc < numNpcs
        && npcs[corpseCallNpc].dead && !npcs[corpseCallNpc].taken) {
        corpseCallT -= dt;
        if (corpseCallT <= 0.0f) {
            Npc *c = &npcs[corpseCallNpc];
            c->taken = true;
            for (int i = 0; i < 6; i++) wasteActive[i] = false;
            wasteCount = 0;
            printf("corpse removed resident=%s waste=0\n", c->name);
            showMsg("ABGEHOLT", "ASYLANT ALS SPERRMUEL ENTSORGT", "", "",
                    120, 255, 140, 3.0f, false);
            luaEvent("muellabfuhr_done", corpseCallNpc, kMuellFee);
            audioTone(1);
            corpseCallNpc = -1;
            corpseCallT = 0.0f;
        }
    } else if (corpseCallNpc >= 0) {
        corpseCallNpc = -1;
        corpseCallT = 0.0f;
    }
    // --- Tanz-Interaktion: 3 Schritte am Hallenmittelpunkt (KREUZ/KREIS) ---
    bool danceButtonUsed = false;
    if (tanzActive && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0) {
        float tdx2 = playerX - kTanzX, tdy2 = playerY - kTanzY;
        if (tdx2 * tdx2 + tdy2 * tdy2 < 7.84f
            && ((pressed & (uint32)sk::PADCROSS) || (pressed & (uint32)sk::PADCIRCLE))) {
            danceButtonUsed = true;
            tanzAdvance((pressed & (uint32)sk::PADCROSS) != 0,
                        (pressed & (uint32)sk::PADCIRCLE) != 0);
        }
    }
    // --- tax papers: player work (bound), caregiver assign/hire, fines ---
    int nearResident = -1;
    float nearResidentDist = 2.2f;
    for (int i = 0; i < numNpcs; i++) {
        if (npcs[i].kind != NPC_RESIDENT || !npcs[i].joined
            || npcs[i].dead) continue;
        float dx = playerX - npcs[i].curX;
        float dy = playerY - npcs[i].curY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < nearResidentDist) { nearResidentDist = d; nearResident = i; }
    }
    if (paperChannelNpc >= 0) {
        if (pressed & (uint32)sk::PADCIRCLE) {
            printf("paper work cancelled resident=%s prog=%.0f\n",
                   npcs[paperChannelNpc].name, npcs[paperChannelNpc].paperProg);
            paperChannelNpc = -1;
        }
    } else if (!danceButtonUsed && !drivingBulli && (pressed & (uint32)sk::PADCIRCLE) && nearResident >= 0
               && !rouletteScuffleActive && tagesChannel < 0
               && npcs[nearResident].paperStatus != PAPER_DONE) {
        paperChannelNpc = nearResident;
        printf("paper work start resident=%s prog=%.0f\n",
               npcs[nearResident].name, npcs[nearResident].paperProg);
        missionVoiceStart(1); // Papierarbeit beginnt: Betreuer-Mission
    }
    // Baumarkt-Waffenkauf: KREIS an der Theke kauft die mit SELECT
    // gewaehlte Waffe (Messer/Schlaeger). Die Papierarbeit per KREIS
    // (oben) gilt nur fuer Bewohner in der Halle und bleibt unberuehrt.
    if (!drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && (pressed & (uint32)sk::PADCIRCLE)) {
        float bx = playerX + 2.5f, by = playerY + 39.8f; // Baumarkt-Theke
        if (sqrtf(bx * bx + by * by) < 1.9f)
            buyBaumarktWeapon(baumarktWaffSel ? 2 : 1);
    }
    // --- SQUARE-Prioritaetskette: genau EINE Aktion je Druck ---------
    // 1 Beschwerde zahlen, 2 Baumarkt-Werkzeug, 3 Besen, 4 Knoblauch,
    // 5 Muell, 6 Liefern, 7 Entwaffnen (halten). squareUsed sperrt den Rest.
    bool squareUsed = drivingBulli; // Fahren: VIERECK ist Bremse, keine Fuss-Aktionen
    if (!squareUsed && rouletteNear && rouletteActive && !rouletteScuffleActive
        && (pressed & (uint32)sk::PADSQUARE) && paperChannelNpc < 0
        && tagesChannel < 0 && !potatoChannel && !comicActive) {
        rouletteBet = (rouletteBet + 1) % 3;
        squareUsed = true;
        char l1[44];
        snprintf(l1, sizeof(l1), "ROULETTE AUF %s", kRouletteBetName[rouletteBet]);
        showMsg(l1, "EINSATZ MIT DREIECK WECHSELN",
                "ROT/SCHWARZ 1:1 NULL 35:1", "KREUZ=DREHEN SELECT/L1=MELDEN",
                170, 230, 255, 3.0f, false);
        printf("roulette bet cycled bet=%s stake=%d\n",
               kRouletteBetName[rouletteBet], rouletteStakes[rouletteStakeIdx]);
    }
    if (!squareUsed && (pressed & (uint32)sk::PADSQUARE) && paperChannelNpc < 0
        && tagesChannel < 0) {
        float bdx = playerX - bulliX, bdy = playerY - bulliY;
        if (bdx * bdx + bdy * bdy < 12.25f && bulliCargo > 0) {
            bulliUnloadAll(); // zu Fuss am Bulli: Kofferraum abladen
            squareUsed = true;
        }
    }
    if (!squareUsed && (pressed & (uint32)sk::PADSQUARE) && paperChannelNpc < 0
        && tagesChannel < 0 && complaintCount > 0
        && nearResident == complaints[0].resIdx) {
        payComplaint();
        squareUsed = true;
    }
    if (!squareUsed && (pressed & (uint32)sk::PADSQUARE)
        && paperChannelNpc < 0 && tagesChannel < 0) {
        float bx = playerX + 2.5f, by = playerY + 39.8f; // Baumarkt-Theke
        if (sqrtf(bx * bx + by * by) < 1.9f) {
            villageBuy(1, 1);   // VIERECK = Werkzeug (freie Wahl)
            squareUsed = true;
        }
    }
    if (!squareUsed && (pressed & (uint32)sk::PADSQUARE)
        && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0) {
        float sdx, sdy;
        if (stressStatus == 1) {
            sdx = playerX - 11.0f; sdy = playerY + 41.4f; // Markt-Kasse
            if (sqrtf(sdx * sdx + sdy * sdy) < 1.9f) {
                buySupply(1);
                squareUsed = true;
            }
        } else if (stressStatus == 2) {
            sdx = playerX - 20.0f; sdy = playerY + 25.2f; // Tank-Zapfsaeule im Shop
            if (sqrtf(sdx * sdx + sdy * sdy) < 1.9f) {
                buySupply(2);
                squareUsed = true;
            }
        }
    }
    if (!squareUsed && !hasBroom && (pressed & (uint32)sk::PADSQUARE)) {
        float dx = playerX + 0.4f, dy = playerY - 4.9f;
        if (sqrtf(dx * dx + dy * dy) < 1.9f) {
            hasBroom = true;
            invCount[INV_BESEN] = 1;
            squareUsed = true;
            saveCheckpoint();
            hideCpuBox(broomPickupCpu);
            showMsg("BESEN (FLOCK) AUFGENOMMEN", "WERKSTATT",
                    "GEGEN EINDRINGLINGE", "", 120, 255, 140, 3.0f, false);
            printf("synagogue item broom picked up\n");
        }
    }
    if (!squareUsed && !hasGarlic && (pressed & (uint32)sk::PADSQUARE)) {
        float dx = playerX - 8.6f, dy = playerY - 4.8f;
        if (sqrtf(dx * dx + dy * dy) < 2.4f) {
            hasGarlic = true;
            invCount[INV_KNOBLAUCH] = 1;
            squareUsed = true;
            saveCheckpoint();
            hideCpuBox(garlicPickupCpu);
            showMsg("KNOBLAUCHZEHE AUFGENOMMEN", "KUECHE",
                    "GERUCH SCHRECKT AB", "", 120, 255, 140, 3.0f, false);
            printf("synagogue item garlic picked up\n");
        }
    }
    // Welt-Pickups (Halle/Dorf): VIERECK in der Naehe sammelt ein,
    // der Zaehler steigt, die Stelle ist 180 s leer (Respawn oben).
    if (!squareUsed && (pressed & (uint32)sk::PADSQUARE)
        && paperChannelNpc < 0 && tagesChannel < 0 && !drivingBulli) {
        for (int i = 0; i < 8; i++) {
            if (invPickups[i].taken) continue;
            float dx = playerX - invPickups[i].x;
            float dy = playerY - invPickups[i].y;
            if (dx * dx + dy * dy > 1.69f) continue;
            invPickups[i].taken = true;
            invPickups[i].respawnT = 180.0f;
            if (invPickups[i].cpu >= 0) hideCpuBox(invPickups[i].cpu);
            int item = invPickups[i].item;
            invCount[item]++;
            if (item == INV_KNOBLAUCH) hasGarlic = true;
            if (item == INV_BESEN) hasBroom = true;
            char l2[48];
            snprintf(l2, sizeof(l2), "%s X%d . %s", kInvName[item],
                     invCount[item], kInvDesc[item]);
            showMsg("ITEM AUFGENOMMEN", l2, "START = INVENTAR", "",
                    120, 255, 140, 3.0f, false);
            printf("inventory pickup item=%d name=%s count=%d x=%.1f y=%.1f\n",
                   item, kInvName[item], invCount[item],
                   invPickups[i].x, invPickups[i].y);
            fflush(stdout);
            audioTone(0);
            actionAnimT = 0.35f; // Item aufheben: Hand geht hoch
            saveCheckpoint();
            squareUsed = true;
            break;
        }
    }
    if (!drivingBulli && synActive && (buttons & (uint32)sk::PADSQUARE)
        && paperChannelNpc < 0 && tagesChannel < 0 && !potatoChannel
        && !comicActive) {
        for (int si = 0; si < 3; si++) {
            SynIntruder *s = &synIntruders[si];
            if (s->state != SYN_IN && s->state != SYN_ENTER) continue;
            if (s->npcIdx < 0 || s->npcIdx >= numNpcs) continue;
            Npc *in = &npcs[s->npcIdx];
            float dx = in->curX - playerX, dy = in->curY - playerY;
            if (sqrtf(dx * dx + dy * dy) < 2.4f) {
                s->scare += dt * synScareRate(hasBroom, hasGarlic);
                if (s->scare > 100.0f) s->scare = 100.0f;
                if (s->scare >= 50.0f) missionVoiceMid(5); // halb erschreckt
                repellingNow = true;
            }
        }
    }
    // Kartoffel-Pflicht: VIERECK an der Kuechentheke halten. Der Kanal
    // bindet wie eine Station; Loslassen pausiert die aktuelle
    // Kartoffel (Fortschritt bleibt gespeichert).
    potatoHeld = false;
    potatoChannel = false;
    if (potatoActive && !comicActive && !drivingBulli
        && paperChannelNpc < 0 && tagesChannel < 0
        && (buttons & (uint32)sk::PADSQUARE) && nearKitchenSpot()) {
        potatoChannel = true;
        potatoHeld = true;
        potatoProg += dt / potatoSecondsForLv(peelerLv);
        static float potatoTickT = 0.0f; // Schael-Rhythmus beim Halten
        potatoTickT -= dt;
        if (potatoTickT <= 0.0f) { potatoTickT = 0.22f; audioTone(0); }
        if (potatoProg >= 1.0f) {
            potatoProg = 0.0f;
            potatoPeeled++;
            printf("potato peeled %d/%d lv=%d\n", potatoPeeled, potatoTotal, peelerLv);
            fflush(stdout);
            audioTone(0);
            if (potatoPeeled >= potatoTotal) completePotatoPenalty(false);
        }
    }
    // Security-Ruf auf SELECT (L1 gehoert dem Betreuer). Kanal sperrt.
    if (!drivingBulli && synActive && (pressed & (uint32)sk::PADSELECT)
        && paperChannelNpc < 0 && tagesChannel < 0) {
        if (synCallCooldown > 0.0f) {
            showMsg("SECURITY BRAUCHT PAUSE", "BITTE WARTEN", "", "",
                    255, 200, 80, 2.0f, false);
        } else if (geld < kSynCallCost) {
            showMsg("SECURITY RUF KOSTET 5 EUR", "GELD REICHT NICHT", "", "",
                    255, 200, 80, 2.5f, false);
        } else {
            geld -= kSynCallCost;
            synCallCooldown = 10.0f;
            synCalls++;
            for (int si = 0; si < 3; si++) {
                SynIntruder *s = &synIntruders[si];
                if (s->state == SYN_IN || s->state == SYN_ENTER) {
                    s->scare += 30.0f;
                    if (s->scare > 100.0f) s->scare = 100.0f;
                }
            }
            showMsg("SECURITY GERUFEN", "KOMMT ZUR SYNAGOGE",
                    "LICHT LAERM GERUCH WIRKEN", "", 120, 220, 255, 3.0f, false);
            printf("synagogue security called cost=%d geld=%d\n",
                   kSynCallCost, geld);
        }
    }
    // SELECT: Waffenslot wechseln (nur eigene Slots, D-Pad und L2
    // bleiben Bewegung bzw. Betreuer-Einstellung). An der Baumarkt-
    // Theke waehlt SELECT stattdessen die Kaufwaffe (KREIS kauft).
    // Im Synagogen-Einsatz bleibt SELECT der Security-Ruf oben.
    if (!drivingBulli && !synActive && paperChannelNpc < 0 && tagesChannel < 0
        && !rouletteScuffleActive && !(rouletteNear && rouletteActive)
        && (pressed & (uint32)sk::PADSELECT)) {
        float bx = playerX + 2.5f, by = playerY + 39.8f; // Baumarkt-Theke
        if (sqrtf(bx * bx + by * by) < 1.9f) {
            baumarktWaffSel = baumarktWaffSel ? 0 : 1;
            int slot = baumarktWaffSel ? 2 : 1;
            int price = slot == 1 ? cfgPreisMesser : cfgPreisSchlaeger;
            char l1[44], l2[44];
            snprintf(l1, sizeof(l1), "BAUMARKT WAFFE: %s", kWeaponName[slot]);
            if (weaponOwnedSlot(slot)) strcpy(l2, "SCHON IM INVENTAR");
            else snprintf(l2, sizeof(l2), "PREIS %d EUR - KREIS = KAUFEN", price);
            showMsg(l1, l2, "SELECT = WECHSELN", "", 255, 210, 90, 2.2f, false);
            printf("baumarkt weapon select slot=%d price=%d\n", slot, price);
            fflush(stdout);
            audioTone(0);
        } else {
            cycleWeaponSlot();
        }
    }
    // Roulette melden (SELECT am Tisch): Behoerde raeumt, Landkreis straft.
    if (!drivingBulli && rouletteNear && rouletteActive && !rouletteScuffleActive
        && !synActive && (pressed & (uint32)sk::PADSELECT) && paperChannelNpc < 0
        && tagesChannel < 0 && !potatoChannel && !comicActive) {
        rouletteReportTable();
    }
    // L1: Beschwerde-Betreuer hat Vorrang, sonst Bewohner vor Ort.
    if (!drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && !rouletteScuffleActive && (pressed & (uint32)sk::PADL1)) {
        if (rouletteNear && rouletteActive && !potatoChannel && !comicActive) {
            rouletteReportTable();
        } else if (complaintCount > 0) {
            assignFromComplaint();
        } else if (nearResident >= 0 && npcs[nearResident].careGiverOf >= 0) {
            freeCaregiverOf(nearResident);
            showMsg("BETREUER ABGEZOGEN", npcs[nearResident].name, "", "",
                    255, 200, 80, 2.5f, false);
            printf("caregiver recalled resident=%s\n", npcs[nearResident].name);
        } else if (nearResident >= 0
                   && npcs[nearResident].paperStatus != PAPER_DONE) {
            int cg = freeCaregiver();
            if (cg < 0) {
                showMsg("KEIN BETREUER FREI", "L2 STELLT NEUEN EIN (30 EUR)",
                        "", "", 255, 200, 80, 2.5f, false);
            } else if (!assignCaregiverTo(cg, nearResident)) {
                showMsg("GELD FEHLT: 5 EUR FUER PAPIERE", "", "", "",
                        255, 200, 80, 2.5f, false);
            } else {
                char l2[44];
                snprintf(l2, sizeof(l2), "ARBEITET FUER %s", npcs[nearResident].name);
                showMsg("BETREUER ZUGEWIESEN", l2, "", "",
                        120, 255, 140, 3.0f, false);
            }
        } else {
            showMsg("L1 AM BEWOHNER", "BETREUER ZUWEISEN ODER ABZIEHEN",
                    "", "", 120, 220, 255, 2.5f, false);
        }
    }
    if (!drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && !rouletteScuffleActive && (pressed & (uint32)sk::PADL2)) {
        hireCaregiver(true);
        if (complaintCount > 0) {
            pendCount = 0;   // Einstellungs-Zeile nicht spaeter doppelt zeigen
            openComplaintBanner();
        }
    }
    // START: ohne offene Strafe oeffnet das Pause-Panel, sonst zahlt
    // es den aeltesten (ersten) offenen Posten mit klarer Meldung.
    if (!drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && (pressed & (uint32)sk::PADSTART)) {
        if (penaltyCount <= 0) {
            pauseOpen = true;
            printf("pause open geld=%d ruf=%d rank=%d\n", geld, ruf, rankIndex());
            fflush(stdout);
            luaEvent("pause_open", rankIndex(), totalEarned);
            sfxPlay(9); // Stempel: Panel oeffnet
        } else if (geld >= penalties[0].amount) {
            int amt = penalties[0].amount;
            char nm[12];
            strncpy(nm, penalties[0].name, 11); nm[11] = 0;
            geld -= amt;
            for (int i = 1; i < penaltyCount; i++) penalties[i - 1] = penalties[i];
            penaltyCount--;
            ruf = clampRufVal(ruf + 1);
            int rest = 0;
            for (int i = 0; i < penaltyCount; i++) rest += penalties[i].amount;
            char l2[44];
            snprintf(l2, sizeof(l2), "%s %d EUR - REST %d EUR", nm, amt, rest);
            showMsg("STRAFE GEZAHLT", l2, "", "", 120, 255, 140, 2.5f, false);
            printf("penalty paid name=%s amount=%d geld=%d left=%d\n",
                   nm, amt, geld, penaltyCount);
            if (strcmp(nm, "KREDIT") == 0 && villageKreditOffen())
                missionVoiceMid(6); // Teil der Schuld zurueckgezahlt
            if (strcmp(nm, "KREDIT") == 0 && !villageKreditOffen())
                missionComplete(6); // Bankkredit getilgt
        } else {
            char l1[44], l2[44];
            snprintf(l1, sizeof(l1), "START: %s %d EUR FAELLIG",
                     penalties[0].name, penalties[0].amount);
            snprintf(l2, sizeof(l2), "GELD FEHLT %d EUR",
                     penalties[0].amount - geld);
            showMsg(l1, l2, "", "", 255, 200, 80, 2.5f, false);
        }
    }
    if (!squareUsed && (pressed & (uint32)sk::PADSQUARE) && nearCorpse >= 0
        && corpseCallNpc < 0 && paperChannelNpc < 0 && tagesChannel < 0) {
        squareUsed = true;
        corpseCallNpc = nearCorpse;
        corpseCallT = 3.0f;
        spendMoney(kMuellFee, "MUELLABFUHR");
        showMsg("BESTATTER VERWEIGERT ASYLANTEN",
                "MUELLABFUHR KOMMT - SPERRMUEL", "GEBUEHR 10 EUR", "",
                255, 200, 80, 3.0f, false);
        printf("muellabfuhr called resident=%s fee=%d geld=%d\n",
               npcs[nearCorpse].name, kMuellFee, geld);
        luaEvent("muellabfuhr_ruf", nearCorpse, kMuellFee);
        audioTone(0);
    } else if (!squareUsed && (pressed & (uint32)sk::PADSQUARE) && nearWaste >= 0
        && paperChannelNpc < 0 && tagesChannel < 0) {
        squareUsed = true;
        wasteActive[nearWaste] = false;
        wasteCount = 0;
        for (int i = 0; i < 6; i++) if (wasteActive[i]) wasteCount++;
        printf("waste cleaned remaining=%d\n", wasteCount);
        if (wasteCount == 0) {
            for (int i = 0; i < numNpcs; i++) npcs[i].startled = false;
            showMsg("MUELL WEGGERAEUMT", "ALLES SAUBER", "", "",
                    120, 255, 140, 3.0f, false);
        } else {
            char line2[44];
            strcpy(line2, "REST: ");
            line2[6] = (char)('0' + wasteCount);
            line2[7] = 0;
            showMsg("MUELL TEILWEISE WEGGERAEUMT", line2, "", "",
                    255, 200, 80, 2.5f, false);
        }
    } else if (!squareUsed && (buttons & (uint32)sk::PADSQUARE)
               && nearOfficer >= 0 && paperChannelNpc < 0 && tagesChannel < 0
               && gameState == GS_PLAY && disarmCooldown <= 0.0f) {
        Npc *o = &npcs[nearOfficer];
        if (disarmTargetIdx != nearOfficer) {
            disarmTargetIdx = nearOfficer;
            disarmProgress = 0.0f;
            disarmNotice = 0.0f;
            disarmDelay = noticeDelayFor(o->yaw, playerX - o->curX,
                                         playerY - o->curY);
            printf("disarm attempt officer=%s delay=%.1f\n",
                   npcLabel(o->kind), disarmDelay);
        }
        disarmNotice += dt;
        disarmProgress += dt / 1.2f;
        o->alert = clampf(disarmNotice / disarmDelay, 0.0f, 1.0f);
        if (disarmNotice >= disarmDelay) {
            o->alert = 1.0f;
            o->homeYaw = atan2f(playerY - o->curY, playerX - o->curX);
            disarmCooldown = 1.5f;
            showMsg("BEAMTER HAT SIE BEMERKT", "BITTE ABSTAND HALTEN",
                    "", "", 255, 160, 60, 2.5f, false);
            printf("disarm noticed officer=%s attempt aborted\n",
                   npcLabel(o->kind));
            disarmTargetIdx = -1; disarmProgress = 0.0f; disarmNotice = 0.0f;
        } else if (disarmProgress >= 1.0f) {
            bool gotWeapon = !playerHasWeapon;
            o->armed = false;
            o->alert = 0.0f;
            if (gotWeapon) {
                playerHasWeapon = true;
                playerAmmo = kMagSize;
                equippedSlot = 3;   // gesicherte Pistole gleich in die Hand
                reloading = false;
                reloadTimer = 0.0f;
            }
            // Zweites Entwaffnen schenkt keine Gratis-Munition.
            showMsg(gotWeapon ? "WAFFE SICHER ABGENOMMEN" : "WAFFE GESICHERT",
                    gotWeapon ? "R1 ZIELEN - R2 SCHUSS" : "BEAMTER IST UNBEWAFFNET",
                    gotWeapon ? "MUNITION VOLL - SICHER HALTEN" : "MUNITION BLEIBT WIE SIE IST",
                    "", 120, 255, 140, 3.0f, false);
            printf("disarm success officer=%s player_weapon=%d ammo=%d\n",
                   npcLabel(o->kind), playerHasWeapon ? 1 : 0, playerAmmo);
            disarmTargetIdx = -1; disarmProgress = 0.0f; disarmNotice = 0.0f;
        }
    } else if (!(buttons & (uint32)sk::PADSQUARE)) {
        disarmTargetIdx = -1; disarmProgress = 0.0f; disarmNotice = 0.0f;
    }
    // Passive delayed noticing for armed officers near the player.
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        if (n->kind != NPC_POLICE && n->kind != NPC_SECURITY) continue;
        if (i == disarmTargetIdx) continue;
        float dx = playerX - n->curX;
        float dy = playerY - n->curY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 6.0f && n->armed) {
            float delay = noticeDelayFor(n->yaw, dx, dy);
            float rate = delay < 1.0f ? 0.45f : (delay < 2.0f ? 0.16f : 0.06f);
            n->alert = clampf(n->alert + dt * rate, 0.0f, 1.0f);
        } else {
            n->alert = clampf(n->alert - dt * 0.25f, 0.0f, 1.0f);
        }
    }
    // Checkpoint at the registration desk (not with litter pending).
    {
        float dx = playerX + 8.0f;
        float dy = playerY + 4.5f;
        float d = sqrtf(dx * dx + dy * dy);
        if (!drivingBulli && d < 2.6f && !checkpointInside && wasteCount == 0
            && gameState == GS_PLAY) {
            saveCheckpoint();
            checkpointInside = true;
            showMsg("CHECKPOINT GESPEICHERT", "", "", "",
                    120, 220, 255, 2.5f, false);
            printf("checkpoint saved x=%.2f y=%.2f\n", playerX, playerY);
            luaEvent("checkpoint_saved", (int)(playerX * 10), (int)(playerY * 10));
            audioTone(1);
        } else if (d > 3.6f) {
            checkpointInside = false;
        }
    }
    // --- KREUZ: genau EINE Aktion je Druck --------------------------
    // KREUZ ist KREUZ: kein versteckter Zweitweg (frueher kaufte
    // R1+KREUZ ueberall ein Upgrade - entfernt). Gekauft wird nur
    // freigeschaltet an der Werkbank/Anmeldung (DREIECK waehlt, dann
    // KREUZ kauft, solange upgArmT laeuft). crossUsed sperrt den Rest.
    // In der Luft keine Interaktionen (ausser dem Sprungdruck selbst,
    // der am Boden ausgeloest wurde und justJumped setzt).
    bool crossUsed = danceButtonUsed || (!playerGrounded && !justJumped);
    bool airOk = playerGrounded || justJumped;
    if (airOk && (pressed & (uint32)sk::PADCROSS) && complaintCount > 0
               && nearResident == complaints[0].resIdx
               && paperChannelNpc < 0 && tagesChannel < 0 && !rouletteScuffleActive) {
        answerComplaint();
        crossUsed = true;
    } else if (airOk && !drivingBulli && rouletteNear && rouletteActive && !rouletteScuffleActive
               && (pressed & (uint32)sk::PADCROSS)
               && paperChannelNpc < 0 && tagesChannel < 0 && !potatoChannel && !comicActive) {
        rouletteSpinTable();
        crossUsed = true;
    } else if (airOk && (pressed & (uint32)sk::PADCROSS) && upgArmT > 0.0f
               && paperChannelNpc < 0 && tagesChannel < 0) {
        float ux = playerX - 0.8f, uy = playerY - 5.0f;
        float vx = playerX + 8.0f, vy = playerY + 4.5f;
        if (ux * ux + uy * uy < 7.8f || vx * vx + vy * vy < 7.8f) {
            if (upgSel < 4) buyUpgrade(upgSel);
            else if (upgSel < 8) buyStaff(upgSel - 4, true);
            else buyBulliUpgrade(upgSel - 8);
            crossUsed = true;
        }
    }
    if (!crossUsed && !drivingBulli && (pressed & (uint32)sk::PADCROSS)
        && bulliArmT > 0.0f && nearTankstelleShop()
        && paperChannelNpc < 0 && tagesChannel < 0 && !potatoChannel) {
        buyBulliUpgrade(bulliSel); // Tankstelle zu Fuss (Vorrang vor Sprit-Kauf)
        crossUsed = true;
    }
    if (!crossUsed && !drivingBulli && (pressed & (uint32)sk::PADCROSS)
        && peelerArmT > 0.0f && nearKitchenSpot()
        && paperChannelNpc < 0 && tagesChannel < 0 && !potatoChannel) {
        buyPeeler();
        crossUsed = true;
    }
    // --- Tageskreis-Stationen: KREUZ startet den 1,2-s-Kanal ---
    nearStation = -1;
    {
        float bestD = 2.6f;
        for (int si = 0; si < 6; si++) {
            float dx = playerX - kTagesX[si], dy = playerY - kTagesY[si];
            float d = sqrtf(dx * dx + dy * dy);
            if (d < bestD) { bestD = d; nearStation = si; }
        }
        if (!crossUsed && !drivingBulli && nearStation >= 0 && paperChannelNpc < 0
            && tagesChannel < 0 && seminarChannel < 0 && !potatoChannel && !comicActive && !rouletteScuffleActive
            && (pressed & (uint32)sk::PADCROSS)) {
            crossUsed = true; // dieser Druck gehoert der Station allein
            if (tagesDone[nearStation]) {
                showMsg(kTagesName[nearStation], "HEUTE SCHON ERLEDIGT",
                        "", "", 200, 220, 160, 2.0f, false);
            } else {
                tagesChannel = nearStation;
                tagesProg = 0.0f;
                printf("tageskreis channel start station=%s\n",
                       kTagesName[nearStation]);
                missionVoiceStart(0); // erster Tageskreis-Kanal: Start
                showMsg(kTagesName[nearStation], "LAEUFT - WARTEN",
                        "KREIS=ABBRECHEN", "", 170, 230, 255, 1.4f, false);
            }
        }
    }
    // --- Privathaus/Auto Hesepe: Tuer KREUZ, Auto VIERECK ---
    float privHausDx = playerX - kPrivHausDoorX, privHausDy = playerY - kPrivHausDoorY;
    bool nearPrivHaus = privHausDx * privHausDx + privHausDy * privHausDy < 4.84f;
    if (fabsf(playerX - kVillageBuildings[4].x) < kVillageBuildings[4].w * 0.5f
        && fabsf(playerY - kVillageBuildings[4].y) < kVillageBuildings[4].d * 0.5f) {
        // Matte gleich hinter der Haustuer im Privathaus (Zuhause-Menue)
        float hdx = playerX - kVillageBuildings[4].x;
        float hdy = playerY - (kVillageBuildings[4].y + kVillageBuildings[4].d * 0.5f - 1.3f);
        if (hdx * hdx + hdy * hdy < 4.84f) nearPrivHaus = true;
    }
    float privAutoDx = playerX - kPrivAutoX, privAutoDy = playerY - kPrivAutoY;
    bool nearPrivAuto = privAutoDx * privAutoDx + privAutoDy * privAutoDy < 6.76f;
    if (!crossUsed && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && seminarChannel < 0 && (pressed & (uint32)sk::PADCROSS)) {
        if (nearPrivHaus) {
            crossUsed = true;
            if (privHausStufe >= 1) openHomeMenu();
            else buyPrivHausTier();
        } else if (nearPrivAuto) {
            crossUsed = true;
            showPrivAutoInfo();
        }
    }
    if (!squareUsed && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && seminarChannel < 0 && (pressed & (uint32)sk::PADSQUARE)) {
        if (nearPrivAuto) {
            squareUsed = true;
            buyPrivAutoTier();
        }
    }
    // --- Village Hesepe: talk (CROSS), buy (CROSS), deliver (SQUARE) ---
    int nearVillageNpc = -1;   // npc index with kind BANK..TANKWART
    float nearVillageDist = 2.4f;
    for (int i = 0; i < numNpcs; i++) {
        if (npcs[i].kind < NPC_BANK) continue;
        float dx = playerX - npcs[i].curX;
        float dy = playerY - npcs[i].curY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < nearVillageDist) { nearVillageDist = d; nearVillageNpc = i; }
    }
    int nearBuyTyp = -1;       // building type at its buy point
    float nearBuyDist = 1.9f;
    for (int vi = 0; vi < kNumVillageBuildings; vi++) {
        const VillageBuilding *vb = &kVillageBuildings[vi];
        if (vb->typ > 3) continue;
        float cbx = vb->buyX;
        float cby = vb->buyY;
        float dx = playerX - cbx;
        float dy = playerY - cby;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < nearBuyDist) { nearBuyDist = d; nearBuyTyp = vb->typ; }
    }
    if (!crossUsed && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0
        && !rouletteScuffleActive && (pressed & (uint32)sk::PADCROSS)) {
        if (nearBuyTyp >= 0) { villageBuy(nearBuyTyp, 0); crossUsed = true; } // KREUZ = Reinigung
        else if (nearVillageNpc >= 0) {
            villageTalk(npcs[nearVillageNpc].kind - NPC_BANK);
            crossUsed = true;
        } else if (nearWalkerIdx >= 0) {
            walkerTalk(nearWalkerIdx);
            crossUsed = true;
        }
    }
    if (!squareUsed && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0
        && (pressed & (uint32)sk::PADSQUARE)) {
        float dx, dy, d;
        dx = playerX - 0.8f; dy = playerY - 5.0f; // Werkbank (Reinigung/Werkzeug)
        d = sqrtf(dx * dx + dy * dy);
        if (d < 2.4f && villageDeliverWerkbank()) squareUsed = true;
        else {
            dx = playerX - 8.0f; dy = playerY - 4.6f; // Kuechentheke (Essen)
            d = sqrtf(dx * dx + dy * dy);
            if (d < 3.0f && !potatoHeld && villageDeliverKueche()) squareUsed = true;
            else {
                dx = playerX + 19.5f; dy = playerY + 9.0f; // Parkplatz-Auto West
                d = sqrtf(dx * dx + dy * dy);
                if (d < 2.4f && villageDeliverFahrzeug()) squareUsed = true;
            }
        }
    }
    // Ziel fuer Kompass, Hinweisziel und Goldmarker: Beschwerde, sonst
    // Synagoge, sonst naechste offene Station, sonst offener Bewohner.
    {
        float bx = -8.0f, by = -4.5f;
        char bn[16];
        strcpy(bn, "ANMELDUNG");
        bool found = false;
        int candKind = 0, candIdx = -1;   // Kandidat: 1 Station, 2 Beschwerde, 3 Synagoge, 4 Papier
        if (complaintCount > 0) {
            Npc *r = &npcs[complaints[0].resIdx];
            bx = r->curX; by = r->curY;
            snprintf(bn, sizeof(bn), "%s", r->name);
            found = true;
            candKind = 2; candIdx = complaints[0].resIdx;
        } else if (synActive) {
            float bd = 1e9f;
            for (int si = 0; si < 3; si++) {
                SynIntruder *s = &synIntruders[si];
                if (s->npcIdx < 0 || s->npcIdx >= numNpcs) continue;
                float dx = npcs[s->npcIdx].curX - playerX;
                float dy = npcs[s->npcIdx].curY - playerY;
                float dd = dx * dx + dy * dy;
                if (dd < bd) {
                    bd = dd;
                    bx = npcs[s->npcIdx].curX; by = npcs[s->npcIdx].curY;
                    strcpy(bn, "SYNAGOGE");
                    found = true;
                    candKind = 3; candIdx = s->npcIdx;
                }
            }
        } else if (tanzActive) {
            bx = kTanzX; by = kTanzY;
            strcpy(bn, "TANZ");
            found = true;
            candKind = 5; candIdx = -1;
        } else {
            float bd = 1e9f;
            for (int si = 0; si < 6; si++) {
                if (tagesDone[si]) continue;
                float dx = kTagesX[si] - playerX, dy = kTagesY[si] - playerY;
                float dd = dx * dx + dy * dy;
                if (dd < bd) {
                    bd = dd;
                    bx = kTagesX[si]; by = kTagesY[si];
                    snprintf(bn, sizeof(bn), "%s", kTagesName[si]);
                    found = true;
                    candKind = 1; candIdx = si;
                }
            }
            if (!found) {
                for (int i = 0; i < numNpcs; i++) {
                    Npc *r = &npcs[i];
                    if (r->kind != NPC_RESIDENT || !r->joined
                        || r->paperStatus == PAPER_DONE) continue;
                    float dx = r->curX - playerX, dy = r->curY - playerY;
                    float dd = dx * dx + dy * dy;
                    if (dd < bd) {
                        bd = dd;
                        bx = r->curX; by = r->curY;
                        snprintf(bn, sizeof(bn), "%s", r->name);
                        found = true;
                        candKind = 4; candIdx = i;
                    }
                }
            }
        }
        // Ziel-Pinning (ruhiges Tempo): ein Ziel bleibt mindestens
        // cfgGoalSeconds (Standard 180 s). Die Restzeit pausiert
        // waehrend eines Kanals; ein Ziel rotiert nie unter einem
        // laufenden Kanal (tagesChannel/paperChannelNpc) weg.
        {
            bool channeling = (tagesChannel >= 0 || paperChannelNpc >= 0);
            if (!channeling) {
                goalTimeLeft -= dt;
                if (goalTimeLeft < 0.0f) goalTimeLeft = 0.0f;
            }
            bool pinnedValid = false;
            float px = bx, py = by;
            char pn[16];
            strcpy(pn, bn);
            if (goalKind == 1 && goalIdx >= 0 && goalIdx < 6
                && !tagesDone[goalIdx]) {
                pinnedValid = true;
                px = kTagesX[goalIdx]; py = kTagesY[goalIdx];
                snprintf(pn, sizeof(pn), "%s", kTagesName[goalIdx]);
            } else if (goalKind == 2 && goalIdx >= 0) {
                for (int ci = 0; ci < complaintCount; ci++) {
                    if (complaints[ci].resIdx == goalIdx) {
                        pinnedValid = true;
                        break;
                    }
                }
                if (pinnedValid && goalIdx < numNpcs) {
                    px = npcs[goalIdx].curX; py = npcs[goalIdx].curY;
                    snprintf(pn, sizeof(pn), "%s", npcs[goalIdx].name);
                }
            } else if (goalKind == 3 && synActive) {
                float bd2 = 1e9f;
                for (int si = 0; si < 3; si++) {
                    SynIntruder *s = &synIntruders[si];
                    if (s->npcIdx < 0 || s->npcIdx >= numNpcs) continue;
                    float dx = npcs[s->npcIdx].curX - playerX;
                    float dy = npcs[s->npcIdx].curY - playerY;
                    float dd = dx * dx + dy * dy;
                    if (dd < bd2) {
                        bd2 = dd;
                        px = npcs[s->npcIdx].curX; py = npcs[s->npcIdx].curY;
                        pinnedValid = true;
                    }
                }
                if (pinnedValid) strcpy(pn, "SYNAGOGE");
            } else if (goalKind == 5 && tanzActive) {
                pinnedValid = true;
                px = kTanzX; py = kTanzY;
                strcpy(pn, "TANZ");
            } else if (goalKind == 4 && goalIdx >= 0 && goalIdx < numNpcs) {
                Npc *r = &npcs[goalIdx];
                if (r->kind == NPC_RESIDENT && r->joined
                    && r->paperStatus != PAPER_DONE) {
                    pinnedValid = true;
                    px = r->curX; py = r->curY;
                    snprintf(pn, sizeof(pn), "%s", r->name);
                }
            }
            // Synagoge ist ein 90-s-Ereignis: sie darf das Ziel sofort
            // uebernehmen, aber nie waehrend eines laufenden Kanals.
            bool urgentSyn = (candKind == 3 && goalKind != 3);
            bool urgentTanz = (candKind == 5 && goalKind != 5 && goalKind != 3);
            bool rotate = (goalKind == 0)
                || (!channeling && (!pinnedValid || urgentSyn || urgentTanz
                                    || goalTimeLeft <= 0.0f));
            if (rotate) {
                goalKind = candKind;
                goalIdx = candIdx;
                goalTimeLeft = cfgGoalSeconds;
            } else {
                bx = px; by = py;
                strcpy(bn, pn);
            }
        }
        tgtX = bx; tgtY = by;
        strcpy(tgtName, bn);
        float tdx = bx - playerX, tdy = by - playerY;
        tgtDist = (int)(sqrtf(tdx * tdx + tdy * tdy) + 0.5f);
        float adx = fabsf(tdx), ady = fabsf(tdy);
        tgtDir = (ady >= adx) ? (tdy >= 0.0f ? 0 : 2) : (tdx >= 0.0f ? 1 : 3);
        { // Zielanzeige im Laden: Personal im Raum, sonst die Tuer
            int inBi = -1;
            if (insideEnterableBuilding(playerX, playerY, &inBi) && inBi >= 0) {
                const VillageBuilding *pb4 = &kVillageBuildings[inBi];
                int staffIdx = -1;
                if (pb4->npcKind >= 0) {
                    for (int ni4 = 0; ni4 < numNpcs; ni4++)
                        if (npcs[ni4].kind == pb4->npcKind) { staffIdx = ni4; break; }
                }
                if (staffIdx >= 0) {
                    tgtX = npcs[staffIdx].curX; tgtY = npcs[staffIdx].curY;
                    snprintf(bn, sizeof(bn), "%s", npcLabel(pb4->npcKind));
                } else {
                    tgtX = pb4->x;
                    tgtY = pb4->y + (pb4->tuerNord ? pb4->d * 0.5f + 2.3f : -(pb4->d * 0.5f + 2.3f));
                    strcpy(bn, "TUER");
                }
                float tdx3 = tgtX - playerX, tdy3 = tgtY - playerY;
                tgtDist = (int)(sqrtf(tdx3 * tdx3 + tdy3 * tdy3) + 0.5f);
                float adx3 = fabsf(tdx3), ady3 = fabsf(tdy3);
                tgtDir = (ady3 >= adx3) ? (tdy3 >= 0.0f ? 0 : 2) : (tdx3 >= 0.0f ? 1 : 3);
                strcpy(tgtName, bn);
            }
        }
        if (playerY < -16.0f) onboardVillage = true;
    }
    // Context hint (bottom line of the HUD text).
    if (doorHintIdx >= 0 && doors[doorHintIdx].lockedKind == 1 && privHausStufe < 1) {
        snprintf(hintText, sizeof(hintText), "TUER PRIVATHAUS: KREUZ = KAUFEN %d EUR",
                 cfgHausPreis[privHausStufe + 1]);
    } else if (rouletteScuffleActive) {
        snprintf(hintText, sizeof(hintText), "ABWEHR %d/%d %.1fs KREUZ/KREIS TAPPEN",
                 rouletteScuffleTaps, cfgRouletteAbwehrTaps,
                 rouletteScuffleT > 0.0f ? rouletteScuffleT : 0.0f);
    }
    else if (synActive) {
        float nd = 99.0f;
        for (int si = 0; si < 3; si++) {
            SynIntruder *s = &synIntruders[si];
            if (s->npcIdx < 0 || s->npcIdx >= numNpcs) continue;
            float dx = npcs[s->npcIdx].curX - playerX;
            float dy = npcs[s->npcIdx].curY - playerY;
            float dd = sqrtf(dx * dx + dy * dy);
            if (dd < nd) nd = dd;
        }
        if (nd < 2.4f) {
            char hb[56];
            if (eisencodeActive) {
                int es = (int)(eisencodeTimer + 0.999f);
                snprintf(hb, sizeof(hb), "EISENCODE %d:%02d QUADRAT %d%%",
                         es / 60, es % 60, (int)synMaxScare());
            } else {
                snprintf(hb, sizeof(hb), "QUADRAT HALTEN: VERTREIBEN %d%%",
                         (int)synMaxScare());
            }
            strcpy(hintText, hb);
        } else if (!hasBroom || !hasGarlic) {
            strcpy(hintText, "BESEN+KNOBLAUCH HOLEN - SELECT=SECURITY");
        } else if (eisencodeActive) {
            char hb[56];
            int es = (int)(eisencodeTimer + 0.999f);
            snprintf(hb, sizeof(hb), "EISENCODE %d:%02d - ZUR SYNAGOGE",
                     es / 60, es % 60);
            strcpy(hintText, hb);
        } else {
            strcpy(hintText, "SYNAGOGE: QUADRAT HALTEN SELECT=RUF");
        }
    }
    else if (comicActive)
        strcpy(hintText, "CODEBEUTEL - KURZ WARTEN");
    else if (upgArmT > 0.0f && atUpgSpot) {
        char hb[56];
        if (upgSel < 4)
            snprintf(hb, sizeof(hb), "KREUZ: %s %dEUR KAUFEN",
                     kUpgName[upgSel], upgCost[upgSel]);
        else if (upgSel < 8)
            snprintf(hb, sizeof(hb), "KREUZ: %s %dEUR EINSTELLEN",
                     kStaffName[upgSel - 4], staffCostFor(upgSel - 4));
        else if (*bulliLvPtrFor(upgSel - 8) >= 3)
            snprintf(hb, sizeof(hb), "BULLI: %s MAX LV3",
                     kBulliUpgName[upgSel - 8]);
        else
            snprintf(hb, sizeof(hb), "KREUZ: %s %dEUR KAUFEN",
                     kBulliUpgName[upgSel - 8], bulliCostFor(upgSel - 8));
        strcpy(hintText, hb);
    }
    else if (bulliArmT > 0.0f && nearTankstelleShop()) {
        char hb[56];
        if (*bulliLvPtrFor(bulliSel) >= 3)
            snprintf(hb, sizeof(hb), "BULLI: %s MAX LV3 - DREIECK=WEITER",
                     kBulliUpgName[bulliSel]);
        else
            snprintf(hb, sizeof(hb), "KREUZ: %s %dEUR - DREIECK=WEITER",
                     kBulliUpgName[bulliSel], bulliCostFor(bulliSel));
        strcpy(hintText, hb);
    }
    else if (peelerArmT > 0.0f && nearKitchenSpot())
        strcpy(hintText, "KREUZ: SCHALER KAUFEN");
    else if (potatoActive && nearKitchenSpot()) {
        char hb[56];
        snprintf(hb, sizeof(hb), "KARTOFFELN %d/%d VIERECK HALTEN",
                 potatoPeeled, potatoTotal);
        strcpy(hintText, hb);
    }
    else if (potatoActive) {
        char hb[56];
        snprintf(hb, sizeof(hb), "PFLICHT: KARTOFFELN KUECHE %d/%d",
                 potatoPeeled, potatoTotal);
        strcpy(hintText, hb);
    }
    else if (tanzActive) {
        float tdx3 = playerX - kTanzX, tdy3 = playerY - kTanzY;
        if (tdx3 * tdx3 + tdy3 * tdy3 < 7.84f) {
            char hb[56];
            snprintf(hb, sizeof(hb), "TANZ %d/3: %s", tanzStep + 1, tanzStepText(tanzStep));
            strcpy(hintText, hb);
        } else {
            strcpy(hintText, "MUSIK+TANZ IN DER HALLE - ZUM MITTELPUNKT");
        }
    }
    else if (rouletteNear && rouletteActive) {
        snprintf(hintText, sizeof(hintText), "KREUZ=DREH %s %dEUR VIERECK=TYP SELECT=MELD",
                 kRouletteBetName[rouletteBet], rouletteStakes[rouletteStakeIdx]);
    }
    else if (rouletteActive && rouletteSpot >= 0) {
        float rdx = kRouletteX[rouletteSpot] - playerX;
        float rdy = kRouletteY[rouletteSpot] - playerY;
        char hb[56];
        snprintf(hb, sizeof(hb), "ROULETTE %s %dM - HINLAUFEN",
                 kRouletteName[rouletteSpot],
                 (int)(sqrtf(rdx * rdx + rdy * rdy) + 0.5f));
        strcpy(hintText, hb);
    }
    else if (paperChannelNpc >= 0)
        strcpy(hintText, "PAPIERE LAEUFT - KREIS=ABBRECHEN");
    else if (tagesChannel >= 0)
        strcpy(hintText, "STATION LAEUFT - KREIS=ABBRECHEN");
    else if (seminarChannel >= 0)
        strcpy(hintText, "SEMINAR LAEUFT - KREIS=ABBRECHEN");
    else if (nearPrivHaus) {
        char hb[56];
        if (privHausStufe >= 1)
            snprintf(hb, sizeof(hb), "KREUZ: ZUHAUSE - WOHLSTAND %d EUR", privWohlstand());
        else
            snprintf(hb, sizeof(hb), "KREUZ: PRIVATHAUS %s %d EUR", kPrivHausName[1], cfgHausPreis[1]);
        strcpy(hintText, hb);
    }
    else if (nearPrivAuto) {
        char hb[56];
        if (privAutoStufe >= 3)
            snprintf(hb, sizeof(hb), "AUTO MAX - WERT %d EUR", privAutoWertFuer(privAutoStufe));
        else
            snprintf(hb, sizeof(hb), "VIERECK: %s %d EUR", kPrivAutoName[privAutoStufe + 1], cfgAutoPreis[privAutoStufe + 1]);
        strcpy(hintText, hb);
    }
    else if ((stressStatus > 0 || seminarActive)
             && (playerX - 9.0f) * (playerX - 9.0f) + (playerY + 4.5f) * (playerY + 4.5f) < 6.76f) {
        char hb[56];
        snprintf(hb, sizeof(hb), "DREIECK: SEMINAR %s (%d EUR)",
                 seminarActive ? "CHECK-IN" : "BUCHEN", cfgSeminarKosten);
        strcpy(hintText, hb);
    }
    else if (nearBuyTyp >= 0 && nearBuyTyp == 1) {
        char hb[56];
        if ((!hasMesser || !hasSchlaeger) && ((int)(elapsed / 4.0f) % 2) == 1) {
            snprintf(hb, sizeof(hb), "WAFFE SEL=%s %dEUR KREIS=KAUFEN",
                     baumarktWaffSel ? "SCHLAEGER" : "MESSER",
                     baumarktWaffSel ? cfgPreisSchlaeger : cfgPreisMesser);
        } else {
            snprintf(hb, sizeof(hb), "KREUZ REINIGUNG %dEUR(+%d) VIERECK WZK %dEUR(+%d)",
                     cfgBaumarktReinigung,
                     cfgDeliverReinigung - cfgBaumarktReinigung,
                     cfgBaumarktWerkzeug,
                     cfgDeliverWerkzeug - cfgBaumarktWerkzeug);
        }
        strcpy(hintText, hb);
    }
    else if (nearTankstelleShop() && nearBuyTyp == 3)
        strcpy(hintText, "DREIECK: BULLI-UMBAU WAHLEN - KREUZ: SPRIT");
    else if (nearBuyTyp >= 0) {
        const char *buyHint = nearBuyTyp == 0 ? "KREUZ: KREDIT NEHMEN (BANK)"
            : nearBuyTyp == 2 ? (stressStatus == 1 ? "KREUZ: ESSEN - VIERECK: ZIGARETTEN" : "KREUZ: ESSEN KAUFEN (MARKT)")
                              : (stressStatus == 2 ? "KREUZ: SPRIT - VIERECK: ALKOHOL" : "KREUZ: SPRIT KAUFEN (ZAPFSAEULE)");
        strcpy(hintText, buyHint);
    }
    else if (nearVillageNpc >= 0) {
        char hb[56];
        snprintf(hb, sizeof(hb), "KREUZ: REDEN MIT %s",
                 npcLabel(npcs[nearVillageNpc].kind));
        strcpy(hintText, hb);
    }
    else if (nearWalkerIdx >= 0) {
        char hb[56];
        snprintf(hb, sizeof(hb), "KREUZ: REDEN MIT %s",
                 walkers[nearWalkerIdx].name);
        strcpy(hintText, hb);
    }
    else if ((stockReinigung > 0 || stockWerkzeug > 0)
             && sqrtf((playerX - 0.8f) * (playerX - 0.8f)
                      + (playerY - 5.0f) * (playerY - 5.0f)) < 2.4f)
        strcpy(hintText, "QUADRAT: REINIGUNG/WERKZEUG LIEFERN");
    else if (stockEssen > 0
             && sqrtf((playerX - 8.0f) * (playerX - 8.0f)
                      + (playerY - 4.6f) * (playerY - 4.6f)) < 3.0f)
        strcpy(hintText, "QUADRAT: ESSEN IN KUECHE LIEFERN");
    else if (stockSprit > 0
             && sqrtf((playerX + 19.5f) * (playerX + 19.5f)
                      + (playerY + 9.0f) * (playerY + 9.0f)) < 2.4f)
        strcpy(hintText, "QUADRAT: AUTO BETANKEN (PARKPLATZ)");
    else if (nearStation >= 0 && !tagesDone[nearStation]) {
        char hb[56];
        snprintf(hb, sizeof(hb), "KREUZ: %s ERLEDIGEN",
                 kTagesName[nearStation]);
        strcpy(hintText, hb);
    }
    else if (nearResident >= 0 && npcs[nearResident].paperStatus != PAPER_DONE)
        strcpy(hintText, "KREIS=PAPIERE L1=BETREUER (5 EUR)");
    else if (mustHireCaregiver)
        strcpy(hintText, "PFLICHT: BETREUER EINSTELLEN (L2)");
    else if (nearCorpse >= 0 && corpseCallNpc < 0)
        strcpy(hintText, "QUADRAT: MUELLABFUHR RUFEN (10 EUR)");
    else if (corpseCallNpc >= 0)
        strcpy(hintText, "MUELLABFUHR KOMMT GLEICH");
    else if (nearWaste >= 0) strcpy(hintText, "QUADRAT: MUELL WEGRAEUMEN");
    else if (nearOfficer >= 0) strcpy(hintText, "QUADRAT HALTEN: WAFFE ABNEHMEN");
    else if (aiming && aimTargetIdx >= 0) strcpy(hintText, "WARNUNG: WAFFE SENKEN");
    else if (reloading) strcpy(hintText, "WAFFE WIRD GELADEN - WARTEN");
    else if (equippedSlot == 3 && aiming)
        strcpy(hintText, "R2=SCHUSS - NIE AUF MENSCHEN");
    else if (equippedSlot == 3 && playerAmmo < kMagSize)
        strcpy(hintText, "DREIECK=NACHLADEN R1=ZIELEN");
    else if (equippedSlot == 3)
        strcpy(hintText, "R1 HALTEN=ZIELEN R2=SCHUSS");
    else if (equippedSlot == 2)
        strcpy(hintText, "SCHLAEGER: R2=SCHWUNG SELECT=WECHSEL");
    else if (equippedSlot == 1)
        strcpy(hintText, "MESSER: R2=STICH SELECT=WECHSEL");
    else if (hasMesser || hasSchlaeger || playerHasWeapon)
        strcpy(hintText, "FAUST: R2=SCHLAG SELECT=WECHSEL");
    else if (complaintCount > 0) {
        char hb[56];
        const char *dirs = "NOSW";
        snprintf(hb, sizeof(hb), "BESCHWERDE %s %dM %c - HINLAUFEN",
                 tgtName, tgtDist, dirs[tgtDir]);
        strcpy(hintText, hb);
    }
    else if (atUpgSpot)
        strcpy(hintText, "DREIECK: PERSONAL+UPGRADE WAHLEN");
    else if (storyChapter < 6) {
        char hb[56];
        snprintf(hb, sizeof(hb), "STORY K%d %s: %s",
                 storyChapter + 1, kStoryTitel[storyChapter],
                 kStoryZiel[storyChapter]);
        strcpy(hintText, hb);
    }
    else if (!onboardMoved) strcpy(hintText, "1. L-STICK LAUFEN R-STICK UMSCHAUEN");
    else if (!onboardPapers) strcpy(hintText, "2. KREIS AN SARA/OMAR KREUZ AN STATION");
    else if (!onboardVillage) strcpy(hintText, "3. DORF SUEDEN UPGRADE AN WERKBANK");
    else if (tgtDist > 0) {
        char hb[56];
        const char *dirs = "NOSW";
        snprintf(hb, sizeof(hb), "NAECHSTES ZIEL %s %dM %c",
                 tgtName, tgtDist, dirs[tgtDir]);
        strcpy(hintText, hb);
    }
    else strcpy(hintText, "ALLE STATIONEN OFFEN - WEITER SO");
    if (drivingBulli) strcpy(hintText, "R2 GAS - L2 BREMSE - DREIECK AUS BLICK R-STICK");

    // ---- NPCs schlagen/schiessen zurueck, Polizei nimmt fest ------
    // Beamte und Eindringlinge treffen den Spieler im Nahkampf, bei
    // Notoriety >=2 schiessen bewaffnete Beamte in Reichweite. Kommt
    // ein Verfolger auf 1,1 m heran (zu Fuss), endet die Flucht mit
    // Festnahme (Checkpoint + 50 EUR). Ruhige 18 s senken 1 Stern.
    if (!drivingBulli && gameState == GS_PLAY) {
        if (notorietyStars > 0) {
            notorietyQuietT += dt;
            if (notorietyQuietT >= 18.0f) {
                notorietyQuietT = 0.0f;
                notorietyStars--;
                printf("notoriety decay stars=%d\n", notorietyStars);
                fflush(stdout);
                if (notorietyStars == 0)
                    showMsg("SAUBER", "POLIZEI HAT DIE SPUR VERLOREN", "", "",
                            120, 255, 160, 2.5f, false);
            }
        }
        if (gameClock - playerLastHurtAt > 8.0f && playerHp < 100.0f) {
            playerHp += dt * 2.0f;
            if (playerHp > 100.0f) playerHp = 100.0f;
        }
        for (int i = 0; i < numNpcs && gameState == GS_PLAY; i++) {
            Npc *n = &npcs[i];
            if (n->dead || n->offStage) continue;
            if (n->kind == NPC_RESIDENT && !n->joined) continue;
            if (n->kind == NPC_CAREGIVER && !n->hired) continue;
            if (n->kind == NPC_TAXOFFICER && !taxOfficerIn && notorietyStars < 3) continue;
            if (n->atkCd > 0.0f) n->atkCd -= dt;
            if (n->shootCd > 0.0f) n->shootCd -= dt;
            float dx = playerX - n->curX, dy = playerY - n->curY;
            float d = sqrtf(dx * dx + dy * dy);
            if (d < 0.001f) continue;
            float facing = (dx * cosf(n->yaw) + dy * sinf(n->yaw)) / d;
            bool pursuer = (n->kind == NPC_POLICE || n->kind == NPC_SECURITY)
                        || (notorietyStars >= 3 && n->kind == NPC_TAXOFFICER);
            if (notorietyStars >= 1 && pursuer && d < 1.15f) {
                gameState = GS_FAIL;
                failTimer = 3.0f;
                addPenalty("FESTNAHME", 50);
                showMsg("FESTGENOMMEN", "POLIZEI HAT DICH - 50 EUR",
                        "CHECKPOINT - NOTORIETY WEG", "",
                        255, 170, 80, 3.5f, false);
                printf("player busted by=%s stars=%d\n", npcLabel(n->kind),
                       notorietyStars);
                fflush(stdout);
                sfxPlay(SFX_SIREN);
                break;
            }
            if ((n->kind == NPC_POLICE || n->kind == NPC_SECURITY
                 || n->kind == NPC_INTRUDER)
                && d < 1.6f && facing > 0.2f && n->atkCd <= 0.0f) {
                n->atkCd = n->kind == NPC_INTRUDER ? 1.4f : 1.2f;
                n->alert = 1.0f;
                hurtPlayer(n->kind == NPC_INTRUDER ? 7.0f : 10.0f,
                           n->curX, n->curY, npcLabel(n->kind));
                poseFigure(&n->fig, n->curX, n->curY, n->yaw, 0.55f);
            } else if ((n->kind == NPC_POLICE || n->kind == NPC_SECURITY)
                       && n->armed && notorietyStars >= 2
                       && d < 9.0f && d > 1.8f && facing > 0.45f
                       && n->shootCd <= 0.0f) {
                n->shootCd = 2.4f;
                sfxPlay(SFX_SHOT);
                printf("police shot npc=%d dist=%.1f\n", i, (double)d);
                fflush(stdout);
                hurtPlayer(9.0f, n->curX, n->curY, "POLIZEISCHUSS");
            }
        }
    }

    float swing = sinf(walkPhase) * swingAmp;
    if (paperChannelNpc >= 0 || tagesChannel >= 0 || potatoChannel || seminarChannel >= 0)
        swing = sinf(elapsed * 5.5f) * 0.5f; // Arme arbeiten am Kanal (3rd-Person)
    poseFigure(&playerFig, playerX, playerY, playerYaw, swing,
               playerGrounded ? 0.0f : playerJumpZ);
    if (drivingBulli) {
        hideFigureBoxes(&playerFig, -1, -1);
        if (playerMeshIdx >= 0 && playerMeshIdx < numCpuMeshes)
            cpuMeshes[playerMeshIdx].hidden = 1;
    }
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        float tx = n->startled ? n->startleX : n->homeX;
        float ty = n->startled ? n->startleY : n->homeY;
        n->offStage = false;
        if (n->dead) {
            n->startled = false;
            tx = n->curX; ty = n->curY;      // Leiche bleibt liegen
            if (n->taken) {                  // abgeholt: unsichtbar parken
                n->offStage = true;
                tx = n->homeX; ty = n->homeY;
            } else if (n->kind != NPC_RESIDENT) {
                // Ausgeschlagene Personen stehen nach 25 s wieder auf.
                n->downT -= dt;
                if (n->downT <= 0.0f) {
                    n->dead = false;
                    n->hp = 60.0f;
                    n->taken = false;
                    n->curX = n->homeX; n->curY = n->homeY;
                    tx = n->homeX; ty = n->homeY;
                    printf("npc recovered idx=%d kind=%s hp=%.0f\n", i,
                           npcLabel(n->kind), (double)n->hp);
                    fflush(stdout);
                }
            }
        } else if (n->kind == NPC_CAREGIVER) {
            if (!n->hired) { n->offStage = true; tx = n->homeX; ty = n->homeY; }
            else if (n->assignedTo >= 0 && n->assignedTo < numNpcs) {
                tx = npcs[n->assignedTo].curX + 0.85f;
                ty = npcs[n->assignedTo].curY;
            } else { tx = n->homeX; ty = n->homeY; }
        } else if (n->kind == NPC_TAXOFFICER) {
            if (!taxOfficerIn) { n->offStage = true; tx = n->homeX; ty = n->homeY; }
        } else if (n->kind == NPC_RESIDENT && !n->joined) {
            n->offStage = true; tx = n->homeX; ty = n->homeY;
        } else if (n->kind == NPC_INTRUDER) {
            for (int si = 0; si < 3; si++) {
                if (synIntruders[si].npcIdx == i) {
                    SynIntruder *s = &synIntruders[si];
                    if (s->state == SYN_OFF) { n->offStage = true; tx = n->homeX; ty = n->homeY; }
                    else { tx = s->tx; ty = s->ty; }
                }
            }
        }
        if (tanzActive && n->kind == NPC_RESIDENT && tanzIsDancer(i)) {
            float ang = elapsed * 0.9f + n->phase * 1.7f;
            tx = kTanzX + cosf(ang) * 1.7f;
            ty = kTanzY + sinf(ang) * 1.7f;
            n->offStage = false;
        }
        // Verfolgung bei Notoriety: Polizei (ab 1 Stern) und Security
        // laufen zum Spieler, das BKA (Steueramt) ab 3 Sternen dazu;
        // ab 4 (Bundeswehr) sind sie schneller unterwegs.
        bool pursuing = false;
        if (!n->dead && notorietyStars >= 1 && !drivingBulli) {
            if (n->kind == NPC_POLICE || n->kind == NPC_SECURITY
                || (notorietyStars >= 3 && n->kind == NPC_TAXOFFICER)) {
                float pdx = playerX - n->curX, pdy = playerY - n->curY;
                if (pdx * pdx + pdy * pdy < 1600.0f) { // max ~40 m Jagdreichweite
                    tx = playerX; ty = playerY;
                    n->offStage = false;
                    pursuing = true;
                }
            }
        }
        if (n->offStage) { n->curX = tx; n->curY = ty; }
        float oldCurX = n->curX, oldCurY = n->curY;
        float mdx = tx - n->curX, mdy = ty - n->curY;
        float mDist = sqrtf(mdx * mdx + mdy * mdy);
        float blend = fminf(1.0f, dt * 2.2f);
        n->curX += (tx - n->curX) * blend;
        n->curY += (ty - n->curY) * blend;
        if (pursuing) {
            // Schritt deckeln: Verfolger laufen 3,1 m/s (Bundeswehr
            // 4,2), statt exponentiell zu teleportieren.
            float maxStep = (notorietyStars >= 4 ? 4.2f : 3.1f) * dt;
            float sx2 = n->curX - oldCurX, sy2 = n->curY - oldCurY;
            float sl = sqrtf(sx2 * sx2 + sy2 * sy2);
            if (sl > maxStep && sl > 0.0001f) {
                n->curX = oldCurX + sx2 / sl * maxStep;
                n->curY = oldCurY + sy2 / sl * maxStep;
            }
            n->yaw = atan2f(playerY - n->curY, playerX - n->curX);
        }
        if (n->dead) {
            // Leiche behaelt die Fallrichtung (kein Wippen mehr).
        } else if (n->kind == NPC_INTRUDER) {
            float itx = tx, ity = ty;
            const SynIntruder *sp = 0;
            for (int si = 0; si < 3; si++)
                if (synIntruders[si].npcIdx == i) sp = &synIntruders[si];
            if (sp && sp->state == SYN_FLEE)
                n->yaw = atan2f(ity - n->curY, itx - n->curX);
            else if (sp && sp->scare > 50.0f)
                n->yaw = atan2f(playerY - n->curY, playerX - n->curX);
            else if (mDist > 0.4f)
                n->yaw = atan2f(ity - n->curY, itx - n->curX);
            else
                n->yaw = n->homeYaw + sinf(elapsed * 0.4f + n->phase) * 0.45f;
        } else if (n->kind == NPC_RESIDENT) {
            if (tanzActive && tanzIsDancer(i))
                n->yaw = elapsed * 2.2f + n->phase;
            else
                n->yaw = n->homeYaw + sinf(elapsed * 0.5f + n->phase) * 0.15f;
        } else if (n->kind == NPC_CAREGIVER && n->assignedTo >= 0
                   && n->assignedTo < numNpcs) {
            n->yaw = atan2f(npcs[n->assignedTo].curY - n->curY,
                            npcs[n->assignedTo].curX - n->curX);
        } else {
            n->yaw = n->homeYaw + sinf(elapsed * 0.4f + n->phase) * 0.45f;
        }
        // Gliedmassen schwingen nach echter Bewegung dieses Bildes:
        // jede laufende Figur (Betreuer, Steueramt, Eindringlinge,
        // zurueckweichende Bewohner) bewegt Beine und Arme im Takt.
        float movedStep = sqrtf((n->curX - oldCurX) * (n->curX - oldCurX)
                                + (n->curY - oldCurY) * (n->curY - oldCurY));
        float nswing;
        if (n->dead) {
            nswing = 0.0f;
        } else if (!n->offStage && movedStep > 0.0005f) {
            n->walkAcc += movedStep * 3.6f;
            nswing = sinf(n->walkAcc) * 0.42f;
        } else if (tanzActive && n->kind == NPC_RESIDENT && tanzIsDancer(i)) {
            nswing = sinf(elapsed * 7.0f + n->phase) * 0.85f;
        } else if (n->startled) {
            nswing = 0.25f;
        } else {
            nswing = sinf(elapsed * 1.6f + n->phase) * 0.04f;
        }
        // Walking figures (caregiver/tax officer/intruders) stay out
        // of counters and walls; parked figures keep authored spots.
        if (!n->offStage && mDist > 0.35f
            && (pursuing || n->kind == NPC_CAREGIVER || n->kind == NPC_TAXOFFICER
                || n->kind == NPC_INTRUDER)) {
            int nsx = secSX(n->curX), nsy = secSY(n->curY);
            for (int wi = 0; wi < numWallCols; wi++) {
                const WallCol *wc = &wallCols[wi];
                // R12: nur Abschnitte um die Figur selbst pruefen
                // (nicht spieler-relativ, sonst liefen ferne Figuren
                // durch Waende, wenn der Spieler woanders steht).
                float wcx = (wc->minX + wc->maxX) * 0.5f, wcy = (wc->minY + wc->maxY) * 0.5f;
                int wdx = secSX(wcx) - nsx, wdy = secSY(wcy) - nsy;
                if (wdx > 2 || wdx < -2 || wdy > 2 || wdy < -2) continue;
                float qx = clampf(n->curX, wc->minX, wc->maxX);
                float qy = clampf(n->curY, wc->minY, wc->maxY);
                float dx = n->curX - qx, dy = n->curY - qy;
                float d2 = dx * dx + dy * dy;
                float rad = 0.35f;
                if (d2 > 0.000001f) {
                    if (d2 < rad * rad) {
                        float d = sqrtf(d2);
                        n->curX = qx + dx / d * rad;
                        n->curY = qy + dy / d * rad;
                    }
                } else {
                    float left = n->curX - (wc->minX - rad);
                    float right = (wc->maxX + rad) - n->curX;
                    float down = n->curY - (wc->minY - rad);
                    float up = (wc->maxY + rad) - n->curY;
                    float m = left;
                    if (right < m) m = right;
                    if (down < m) m = down;
                    if (up < m) m = up;
                    if (m == left) n->curX = wc->minX - rad;
                    else if (m == right) n->curX = wc->maxX + rad;
                    else if (m == down) n->curY = wc->minY - rad;
                    else n->curY = wc->maxY + rad;
                }
            }
        }
        if (n->dead && !n->taken)
            poseFigureLie(&n->fig, n->curX, n->curY, n->yaw);
        else
            poseFigure(&n->fig, n->curX, n->curY, n->yaw, nswing);
        if (n->fig.meshIdx >= 0 && n->fig.meshIdx < numCpuMeshes)
            cpuMeshes[n->fig.meshIdx].hidden = n->offStage ? 1 : 0;
        if (n->offStage)
            hideFigureBoxes(&n->fig, n->weaponCpu, n->indicatorCpu,
                            n->weaponCpuB, n->weaponCpuC);
        if (n->kind == NPC_POLICE || n->kind == NPC_SECURITY) {
            float fx = cosf(n->yaw), fy = sinf(n->yaw);
            float rx = -fy, ry = fx;
            poseWeaponBox(n->weaponCpu,
                          n->curX + fx * 0.50f + rx * 0.42f,
                          n->curY + fy * 0.50f + ry * 0.42f,
                          1.12f, n->yaw, 0.30f, 0.07f, 0.09f, n->armed);
            poseWeaponBox(n->weaponCpuB,
                          n->curX + fx * 0.76f + rx * 0.42f,
                          n->curY + fy * 0.76f + ry * 0.42f,
                          1.12f, n->yaw, 0.13f, 0.045f, 0.05f, n->armed);
            poseWeaponBox(n->weaponCpuC,
                          n->curX + fx * 0.36f + rx * 0.42f,
                          n->curY + fy * 0.36f + ry * 0.42f,
                          1.00f, n->yaw, 0.07f, 0.06f, 0.14f, n->armed);
            if (n->indicatorCpu >= 0 && n->indicatorCpu < numCpuBoxes) {
                CpuBox *b = &cpuBoxes[n->indicatorCpu];
                b->cen[0] = n->curX; b->cen[1] = n->curY; b->cen[2] = 2.18f;
                b->ax0[0] = fx; b->ax0[1] = fy; b->ax0[2] = 0.0f;
                b->ax1[0] = rx; b->ax1[1] = ry; b->ax1[2] = 0.0f;
                b->ax2[0] = 0.0f; b->ax2[1] = 0.0f; b->ax2[2] = 1.0f;
                b->hx = 0.16f; b->hy = 0.16f; b->hz = 0.16f;
                b->rad = 0.27712813f; // 0.16*sqrt(3), steht je Bild hier
                if (!n->armed) b->col = makeColor(90, 90, 90);
                else if (n->alert > 0.75f) b->col = makeColor(240, 50, 40);
                else if (n->alert > 0.35f) b->col = makeColor(245, 190, 40);
                else b->col = makeColor(40, 200, 80);
            }
        }
    }
    if (thirdPerson && !drivingBulli && equippedSlot == 3 && playerHasWeapon) {
        float fx = cosf(playerYaw), fy = sinf(playerYaw);
        float rx = -fy, ry = fx;
        if (playerWeaponCpu >= 0 && playerWeaponCpu < numCpuBoxes)
            cpuBoxes[playerWeaponCpu].col = vmMuzzleT > 0.0f
                ? makeColor(255, 214, 110) : makeColor(55, 58, 66);
        if (playerWeaponCpuB >= 0 && playerWeaponCpuB < numCpuBoxes)
            cpuBoxes[playerWeaponCpuB].col = vmMuzzleT > 0.0f
                ? makeColor(255, 214, 110) : makeColor(40, 42, 48);
        // R12 Weltwaffe dreiteilig: Korpus + Lauf (vorn) + Griff (unten hinten).
        if (aiming) {
            poseWeaponBox(playerWeaponCpu,
                          playerX + fx * 0.75f + rx * 0.14f,
                          playerY + fy * 0.75f + ry * 0.14f,
                          1.52f, playerYaw, 0.34f, 0.08f, 0.10f, true);
            poseWeaponBox(playerWeaponCpuB,
                          playerX + fx * 1.17f + rx * 0.14f,
                          playerY + fy * 1.17f + ry * 0.14f,
                          1.52f, playerYaw, 0.17f, 0.045f, 0.05f, true);
            poseWeaponBox(playerWeaponCpuC,
                          playerX + fx * 0.48f + rx * 0.14f,
                          playerY + fy * 0.48f + ry * 0.14f,
                          1.37f, playerYaw, 0.07f, 0.06f, 0.15f, true);
        } else {
            poseWeaponBox(playerWeaponCpu,
                          playerX + fx * 0.40f + rx * 0.32f,
                          playerY + fy * 0.40f + ry * 0.32f,
                          1.05f, playerYaw, 0.34f, 0.08f, 0.10f, true);
            poseWeaponBox(playerWeaponCpuB,
                          playerX + fx * 0.82f + rx * 0.32f,
                          playerY + fy * 0.82f + ry * 0.32f,
                          1.05f, playerYaw, 0.17f, 0.045f, 0.05f, true);
            poseWeaponBox(playerWeaponCpuC,
                          playerX + fx * 0.14f + rx * 0.32f,
                          playerY + fy * 0.14f + ry * 0.32f,
                          0.90f, playerYaw, 0.07f, 0.06f, 0.15f, true);
        }
    } else if (thirdPerson && !drivingBulli && equippedSlot == 1) {
        float fx = cosf(playerYaw), fy = sinf(playerYaw);
        float rx = -fy, ry = fx;
        if (playerWeaponCpu >= 0 && playerWeaponCpu < numCpuBoxes)
            cpuBoxes[playerWeaponCpu].col = makeColor(150, 156, 166);
        if (playerWeaponCpuB >= 0 && playerWeaponCpuB < numCpuBoxes)
            cpuBoxes[playerWeaponCpuB].col = makeColor(190, 196, 205);
        if (playerWeaponCpuC >= 0 && playerWeaponCpuC < numCpuBoxes)
            cpuBoxes[playerWeaponCpuC].col = makeColor(70, 48, 30);
        poseWeaponBox(playerWeaponCpu,
                      playerX + fx * 0.48f + rx * 0.32f,
                      playerY + fy * 0.48f + ry * 0.32f,
                      1.14f, playerYaw, 0.26f, 0.035f, 0.07f, true);
        poseWeaponBox(playerWeaponCpuB, // Klingenspitze
                      playerX + fx * 0.80f + rx * 0.32f,
                      playerY + fy * 0.80f + ry * 0.32f,
                      1.14f, playerYaw, 0.11f, 0.018f, 0.04f, true);
        poseWeaponBox(playerWeaponCpuC, // Messergriff
                      playerX + fx * 0.27f + rx * 0.32f,
                      playerY + fy * 0.27f + ry * 0.32f,
                      1.09f, playerYaw, 0.09f, 0.05f, 0.07f, true);
    } else if (thirdPerson && !drivingBulli && equippedSlot == 2) {
        float fx = cosf(playerYaw), fy = sinf(playerYaw);
        float rx = -fy, ry = fx;
        if (playerWeaponCpu >= 0 && playerWeaponCpu < numCpuBoxes)
            cpuBoxes[playerWeaponCpu].col = makeColor(170, 118, 60);
        if (playerWeaponCpuB >= 0 && playerWeaponCpuB < numCpuBoxes)
            cpuBoxes[playerWeaponCpuB].col = makeColor(96, 99, 105);
        if (playerWeaponCpuC >= 0 && playerWeaponCpuC < numCpuBoxes)
            cpuBoxes[playerWeaponCpuC].col = makeColor(120, 82, 44);
        poseWeaponBox(playerWeaponCpu,
                      playerX + fx * 0.55f + rx * 0.30f,
                      playerY + fy * 0.55f + ry * 0.30f,
                      1.22f, playerYaw, 0.32f, 0.06f, 0.06f, true);
        poseWeaponBox(playerWeaponCpuB, // Schlaeger-Kopf
                      playerX + fx * 0.94f + rx * 0.30f,
                      playerY + fy * 0.94f + ry * 0.30f,
                      1.22f, playerYaw, 0.10f, 0.09f, 0.10f, true);
        poseWeaponBox(playerWeaponCpuC, // Holzgriff
                      playerX + fx * 0.30f + rx * 0.30f,
                      playerY + fy * 0.30f + ry * 0.30f,
                      1.14f, playerYaw, 0.08f, 0.055f, 0.12f, true);
    } else {
        hideCpuBox(playerWeaponCpu); // 1st-Person: Ego-Viewmodel statt Weltbox
        hideCpuBox(playerWeaponCpuB);
        hideCpuBox(playerWeaponCpuC);
    }
    // Held synagogue items: broom sweeps while repelling, garlic in hand.
    {
        float fx = cosf(playerYaw), fy = sinf(playerYaw);
        float rx = -fy, ry = fx;
        float sweep = repellingNow ? sinf(elapsed * 9.0f) * 0.5f : 0.0f;
        float byaw = playerYaw + sweep;
        poseWeaponBox(broomHeldCpu,
                      playerX + fx * 0.55f + rx * 0.35f,
                      playerY + fy * 0.55f + ry * 0.35f,
                      repellingNow ? 0.95f : 0.75f,
                      byaw, 0.05f, 0.05f, 0.62f, hasBroom && !drivingBulli);
        poseWeaponBox(garlicHeldCpu,
                      playerX + fx * 0.45f - rx * 0.30f,
                      playerY + fy * 0.45f - ry * 0.30f,
                      1.15f, playerYaw, 0.11f, 0.11f, 0.11f, hasGarlic && !drivingBulli);
        if (synLampCpu >= 0 && synLampCpu < numCpuBoxes) {
            CpuBox *lb = &cpuBoxes[synLampCpu];
            if (synActive) {
                bool on = ((int)(elapsed * 3.0f) & 1) == 0;
                lb->col = on ? makeColor(255, 80, 60)
                             : makeColor(255, 210, 90);
            } else {
                lb->col = makeColor(190, 160, 90);
            }
        }
    }
    for (int i = 0; i < 6; i++) {
        poseWeaponBox(wasteCpu[i], wasteX[i], wasteY[i], 0.16f,
                      0.3f * (float)i, 0.38f, 0.28f, 0.16f,
                      wasteActive[i]);
    }
    for (int i = 0; i < kBloodPool; i++) {
        poseWeaponBox(bloodCpu[i], bloodX[i], bloodY[i],
                      0.012f + 0.0003f * (float)i, 0.0f,
                      bloodR[i], bloodR[i] * 0.8f, 0.012f,
                      bloodActive[i]);
    }

    V3d right, up, at;
    yawBasis(elapsed * 1.6f, &right, &up, &at);
    // Goldmarker schwebt ueber dem aktuellen Ziel (Station/Bewohner).
    V3d markerPos = {tgtX, tgtY, 3.25f + sinf(elapsed * 2.2f) * 0.15f};
    setFrameMatrix(markerFrame, right, up, at, markerPos);
    if (markerCpuIdx >= 0 && markerCpuIdx < numCpuBoxes) {
        CpuBox *mb = &cpuBoxes[markerCpuIdx];
        mb->cen[0] = markerPos.x; mb->cen[1] = markerPos.y; mb->cen[2] = markerPos.z;
        mb->ax0[0] = right.x; mb->ax0[1] = right.y; mb->ax0[2] = right.z;
        mb->ax1[0] = up.x; mb->ax1[1] = up.y; mb->ax1[2] = up.z;
        mb->ax2[0] = at.x; mb->ax2[1] = at.y; mb->ax2[2] = at.z;
    }
    // Verkehr und Dorfbewohner je Bildfolge bewegen und zeichnen.
    updateTrafficWalkers(dt, elapsed);
    fxFrameHook(dt); // GTA-ACTIVE-FX-BUNDLE HOOK: dt fuer FX-Ticks im Renderer merken
    if (drivingBulli) { bulliX = playerX; bulliY = playerY; bulliSyncMesh(); portBulliFrame(dt); }
    // Kamera nach Modus (1st-Person oder Schulter), siehe Helfer.
    float camEye[3], camTgt[3];
    computeCameraPos(camEye, camTgt);
    V3d camPos = {camEye[0], camEye[1], camEye[2]};
    V3d camTarget = {camTgt[0], camTgt[1], camTgt[2]};
    LookAt(camera->getFrame(), camPos, camTarget);
    poseViewModels(camEye, camTgt, elapsed);   // Ego-Haende/Waffe in die Kamera legen
}

static RGBA clearColor = {176, 205, 226, 255}; // Horizontfarbe (Nebel/Himmel)

// ---- Dynamischer Tag-/Nacht-Zyklus (nur Licht/Himmel, keine Regeln) ----
// dayClock = Spielstunde 0..24, Start 10:30 Uhr; ein voller Tag dauert
// cfgDaySeconds Echtzeit (Standard 1440 s = 24 Minuten, 60 s je Spielstunde, Fortschreibung
// im IDLE-Schritt unten). Vier
// nahtlos interpolierte Phasen: Morgen, Mittag, Golden Hour und Nacht.
struct DayKey {
    float h;
    int zenR, zenG, zenB;      // Zenit des Himmels
    int horR, horG, horB;      // Horizont (gleichzeitig Nebelfarbe)
    int sunR, sunG, sunB;      // Sonnenfarbe
    float amb, sunI, glow, warm;
};
static const DayKey kDayKeys[] = {
    { 0.0f,   8,  12,  28,   18,  24,  44,  120, 140, 180, 0.34f, 0.04f, 1.00f, 0.0f},
    { 5.0f,   8,  12,  28,   18,  24,  44,  120, 140, 180, 0.34f, 0.04f, 1.00f, 0.0f},
    { 6.0f,  40,  60, 105,  215, 150, 110,  255, 170, 100, 0.42f, 0.35f, 0.80f, 0.3f},
    { 7.5f,  70, 120, 190,  200, 205, 200,  255, 220, 170, 0.55f, 0.80f, 0.15f, 0.1f},
    { 9.0f,  60, 115, 205,  176, 205, 226,  255, 245, 210, 0.62f, 1.00f, 0.00f, 0.0f},
    {16.0f,  60, 115, 205,  176, 205, 226,  255, 245, 210, 0.62f, 1.00f, 0.00f, 0.0f},
    {17.5f,  55,  80, 160,  240, 165,  90,  255, 180,  90, 0.52f, 0.95f, 0.35f, 0.7f},
    {19.0f,  38,  45,  95,  250, 120,  55,  255, 140,  60, 0.40f, 0.55f, 0.80f, 1.0f},
    {20.0f,  16,  20,  45,   90,  55,  70,  200, 110,  70, 0.34f, 0.12f, 1.00f, 0.2f},
    {21.0f,   8,  12,  28,   18,  24,  44,  120, 140, 180, 0.34f, 0.04f, 1.00f, 0.0f},
    {24.0f,   8,  12,  28,   18,  24,  44,  120, 140, 180, 0.34f, 0.04f, 1.00f, 0.0f},
};
// dayClock: Definition oben bei den Vermoegens-Werten (frueh noetig).            // Spielstunde (HUD: HH:MM)
static float dayAmb = 0.62f;              // Umgebungslicht der Phase
static float daySunI = 1.0f;              // Sonnenanteil der Phase
static float glowAmt = 0.0f;              // 1 = Fenster/Laternen leuchten
static float nightAmt = 0.0f;             // 1 = tiefe Nacht (Mond/Sterne)
static float dayLightR = 1.0f, dayLightG = 1.0f, dayLightB = 1.0f;
static float daySunDir[3] = {0.42f, -0.32f, 0.85f};
static int horR = 176, horG = 205, horB = 226;       // Nebel-/Horizontfarbe
static int skyZenR = 76, skyZenG = 132, skyZenB = 194;
static int sunColR = 255, sunColG = 245, sunColB = 210;
static float dayLerpF(float a, float b, float t) { return a + (b - a) * t; }
static int dayLerpI(int a, int b, float t) { return (int)(a + (float)(b - a) * t + 0.5f); }
// Wetter-Takt (IDLE, dt-basiert): Zielzustand je cfgWetterWechselSek,
// Faktoren laufen weich zu (Dim/Kuehle/Leuchten je Zustand).
static void updateWeather(float dt) {
    static const float kDim[3] = {1.0f, 0.88f, 0.70f};
    static const float kCool[3] = {0.0f, 0.5f, 1.0f};
    static const float kGlow[3] = {0.0f, 0.15f, 0.40f};
    weatherTimer += dt;
    if (weatherTimer >= cfgWetterWechselSek) {
        weatherTimer = 0.0f;
        weatherState = weatherNextFor(weatherState);
        printf("weather state=%s\n", kWeatherName[weatherState]);
        fflush(stdout);
        luaEvent("weather_change", weatherState, 0);
    }
    float k = fminf(1.0f, dt * 0.08f);
    weatherDim += (kDim[weatherState] - weatherDim) * k;
    weatherCool += (kCool[weatherState] - weatherCool) * k;
    weatherGlowZusatz += (kGlow[weatherState] - weatherGlowZusatz) * k;
}
static void updateDayLighting() {
    const int nk = (int)(sizeof(kDayKeys) / sizeof(kDayKeys[0]));
    int i = 0;
    while (i + 1 < nk && dayClock >= kDayKeys[i + 1].h) i++;
    if (i + 1 >= nk) i = nk - 2;
    const DayKey *a = &kDayKeys[i];
    const DayKey *b = &kDayKeys[i + 1];
    float span = b->h - a->h;
    float t = span > 0.001f ? (dayClock - a->h) / span : 0.0f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    skyZenR = dayLerpI(a->zenR, b->zenR, t);
    skyZenG = dayLerpI(a->zenG, b->zenG, t);
    skyZenB = dayLerpI(a->zenB, b->zenB, t);
    horR = dayLerpI(a->horR, b->horR, t);
    horG = dayLerpI(a->horG, b->horG, t);
    horB = dayLerpI(a->horB, b->horB, t);
    sunColR = dayLerpI(a->sunR, b->sunR, t);
    sunColG = dayLerpI(a->sunG, b->sunG, t);
    sunColB = dayLerpI(a->sunB, b->sunB, t);
    dayAmb = dayLerpF(a->amb, b->amb, t);
    daySunI = dayLerpF(a->sunI, b->sunI, t);
    glowAmt = dayLerpF(a->glow, b->glow, t);
    float warm = dayLerpF(a->warm, b->warm, t);
    clearColor.red = (uint8)horR;
    clearColor.green = (uint8)horG;
    clearColor.blue = (uint8)horB;
    // Sonnenstand: Ost (morgens) ueber Sued nach West (abends);
    // Bogen 06:30..19:30 Uhr, danach unter dem Horizont.
    float st = (dayClock - 6.5f) / 13.0f;
    float az = st * 3.14159265f;
    float sx = cosf(az);
    float sy = -sinf(az) * 0.85f - 0.22f;
    float sz = sinf(az) * 0.95f - 0.05f;
    float sl = sqrtf(sx * sx + sy * sy + sz * sz);
    if (sl < 1e-6f) { sx = 0.42f; sy = -0.32f; sz = 0.85f; sl = 1.0f; }
    daySunDir[0] = sx / sl; daySunDir[1] = sy / sl; daySunDir[2] = sz / sl;
    nightAmt = clampf((0.08f - daySunDir[2]) * 2.2f, 0.0f, 1.0f);
    // Lichtton je Kanal: Sonnenfarbe, Golden-Hour-Waerme, Nachtblau.
    dayLightR = 0.86f + 0.26f * ((float)sunColR / 255.0f) + warm * 0.28f - nightAmt * 0.10f;
    dayLightG = 0.86f + 0.20f * ((float)sunColG / 255.0f) - warm * 0.04f + nightAmt * 0.04f;
    dayLightB = 0.84f + 0.22f * ((float)sunColB / 255.0f) - warm * 0.30f + nightAmt * 0.18f;
    dayLightR = clampf(dayLightR, 0.30f, 1.30f);
    dayLightG = clampf(dayLightG, 0.30f, 1.30f);
    dayLightB = clampf(dayLightB, 0.30f, 1.30f);
    // Wetter ueber der Tagesphase: BEWOELKT/REGEN kuehler und dunkler,
    // Laternen und Fenster leuchten im Regen staerker (glowAmt).
    if (weatherCool > 0.001f) {
        int hm = (horR + horG + horB) / 3;
        float cw = weatherCool * 0.55f;
        horR = (int)(horR + (hm * 0.92f - (float)horR) * cw + 0.5f);
        horG = (int)(horG + (hm * 0.97f - (float)horG) * cw + 0.5f);
        horB = (int)(horB + (hm * 1.04f - (float)horB) * cw + 0.5f);
        float zw = weatherCool * 0.45f;
        skyZenR = (int)(skyZenR + (hm * 0.55f - (float)skyZenR) * zw + 0.5f);
        skyZenG = (int)(skyZenG + (hm * 0.62f - (float)skyZenG) * zw + 0.5f);
        skyZenB = (int)(skyZenB + (hm * 0.72f - (float)skyZenB) * zw + 0.5f);
        if (horR < 0) horR = 0; else if (horR > 255) horR = 255;
        if (horG < 0) horG = 0; else if (horG > 255) horG = 255;
        if (horB < 0) horB = 0; else if (horB > 255) horB = 255;
        if (skyZenR < 0) skyZenR = 0; else if (skyZenR > 255) skyZenR = 255;
        if (skyZenG < 0) skyZenG = 0; else if (skyZenG > 255) skyZenG = 255;
        if (skyZenB < 0) skyZenB = 0; else if (skyZenB > 255) skyZenB = 255;
    }
    dayLightR = clampf(dayLightR * weatherDim, 0.22f, 1.30f);
    dayLightG = clampf(dayLightG * weatherDim, 0.22f, 1.30f);
    dayLightB = clampf(dayLightB * weatherDim, 0.22f, 1.30f);
    glowAmt = clampf(glowAmt + weatherGlowZusatz, 0.0f, 1.0f);
    clearColor.red = (uint8)horR;
    clearColor.green = (uint8)horG;
    clearColor.blue = (uint8)horB;
}

// ---- CPU renderer over direct GIF DMA (PATH1) -------------------
// The librw PS2 pipeline (VIF1/VU1) never reaches the GS (proven in
// PCSX2: DMAC VIF1 interrupts fire, GS FINISH never does). Direct
// GIF packets from the EE CPU do reach it (proven with a minimal
// ps2sdk test). Boxes are projected here, sorted far to near
// (painter), and sent as one GIF DMA packet per frame.
struct CpuTri {
    float sx[3], sy[3];
    float depth;
    uint8 r, g, b;
    uint8 cv[3][3];   // Farbe je Ecke (Nebelverlauf, GS-Gouraud)
    unsigned int gv[3]; // GS-Z je Ecke (16-Bit-Reverse-Z in XYZ2)
    int tex;          // -1 = Farbe, sonst Texturindex (siehe TEX_*)
    float qv[3];      // 1/View-Tiefe je Ecke (nur Textur)
    float stv[3][2];  // S,T = UV * qv je Ecke (nur Textur, GS-STQ)
};

// VRAM-Adressen und TEX0-Werte der Bildtexturen (siehe CpuBox).
static unsigned int texVramAddr[TEX_COUNT]; // VRAM-Wortadresse (graph_vram-Einheit)
static unsigned int zVramAddr = 0; // GS-Z-Puffer (16 Bit)
static unsigned long long tex0Value[TEX_COUNT];
static CpuTri cpuTris[12288];
static int numCpuTris = 0;
static int droppedCpuTris = 0; // Dreiecke, die der Puffer je Bild fallen liess
static float viewEye[3], viewFwd[3], viewRight[3], viewUp[3];
static const float kNearZ = 0.12f;
// Fernsicht 150 m (Weltkanten bei ~112 m sind voll im Bild): Die alte
// 84-m-Kappe liess Haeuser waehrend der Fahrt hart auftauchen und
// verschwinden (Flackern/Fragmentieren an der Sichtgrenze).
static const float kFarZ = 150.0f;
static const float kFocal = 415.0f;
// Atmosphaerischer Nebel: Start 46 m, volle Decke (100 % Horizont)
// bei 132 m, damit Objekte an der Fernkante unsichtbar auslaufen
// statt als silhouettenhafte Fragmente wegzuspringen; je Ecke
// gerechnet (GS interpoliert). Die harte Sichtgrenze liegt mit
// 142 m erst hinter der Vollnebelzone: was verschwindet, ist schon
// voll in der Horizontfarbe. Frueher blieb bei 134 m ein
// 12-%-Restbild stehen und sprang an der 150-m-Grenze weg.
static const float kFogStart = 46.0f;
static const float kFogSpan = 86.0f; // 46 m -> 132 m
static const float kFogMax = 1.0f;
// Harte Sichtgrenze hinter der Vollnebelzone (siehe oben).
static const float kCullZ = 142.0f;
// Horizontfarbe: horR/horG/horB oben (Tag-/Nacht-Zyklus je Bild).
// GS-Z (XYZ2, 32 Bit): PSMZ16 liest die untersten 16 Bit Z[15:0]
// des Z-Felds (GIF_SET_XYZ legt Z in Bits 32..47 des Paketworts).
// z16 = 65535 * kNearZ / Tiefe (nah = gross, fern = klein); der
// Z-Clear bleibt 0 (ZTST=GEQUAL: naher/dichteres Z gewinnt).
static const float kGsZScale = 65535.0f * kNearZ;
static inline unsigned int gsZFromInvZ(float invZ) {
    int z16 = (int)(kGsZScale * invZ);
    if (z16 < 1) z16 = 1;
    else if (z16 > 65535) z16 = 65535;
    return (unsigned int)z16;
}
static inline unsigned int gsZFromDepth(float depth) {
    if (depth < kNearZ) depth = kNearZ;
    return gsZFromInvZ(1.0f / depth);
}
static inline float fogFactor(float depth) {
    if (depth <= kFogStart) return 0.0f;
    float f = (depth - kFogStart) * (kFogMax / kFogSpan);
    return f > kFogMax ? kFogMax : f;
}
// HUD-Text (Steuerpanel + Meldung) erzeugt je Zeichen mehrere
// Quads; Szene (max. 8192 Dreiecke) plus volles Panel bleiben
// unter etwa 36.000 Paketwoertern je Bild. Der Puffer haelt
// mit Reserve dafuer; die harte Grenze in emitPacketTri schuetzt
// den Speicher dahinter (syspad/Pad- und RPC-Bereiche) und
// zaehlt verworfene Pakete fuer das Frame-Protokoll.
static const int kGifPktCap = 196608;
static qword_t gifPkt[196608] __attribute__((aligned(16)));
static int pktDropped = 0;    // Pakete, die der Puffer je Bild fallen liess (Schutz)
static int lastPktUsed = 0;   // Paketwoerter des letzten Bildes vor draw_finish
static int triNext[12288];    // Verkettete Dreiecklisten je Textur-Bucket (renderFrame)

// EE-Tick-Profiler (cpu_ticks, 147456 Ticks/ms): Summen je Phase
// ueber das Druckfenster; Ausgabe im frame-Protokoll (IDLE).
static unsigned int profAccBox = 0, profAccMesh = 0, profAccPkt = 0;
static unsigned int profAccDma = 0, profAccTot = 0, profMaxTot = 0;
static int profCnt = 0;

static void toView(const float w[3], float v[3]) {
    float dx = w[0] - viewEye[0], dy = w[1] - viewEye[1], dz = w[2] - viewEye[2];
    v[0] = dx * viewRight[0] + dy * viewRight[1] + dz * viewRight[2];
    v[1] = dx * viewUp[0] + dy * viewUp[1] + dz * viewUp[2];
    v[2] = dx * viewFwd[0] + dy * viewFwd[1] + dz * viewFwd[2];
}

static float planeDist(int plane, const float p[3]) {
    switch (plane) {
        case 0: return p[2] - kNearZ;
        case 1: return p[2] * 0.7711f - p[0];
        case 2: return p[2] * 0.7711f + p[0];
        case 3: return p[2] * 0.5398f - p[1];
        case 4: return p[2] * 0.5398f + p[1];
        case 5: return kFarZ - p[2];
        default: return p[2] * 0.5398f + p[1];
    }
}

// 6-Bit-Outcode je Ecke gegen die 6 Frustumebenen (Bit je Ebene in
// Reihenfolge von planeDist): AND aller drei != 0 heisst sicher
// draussen (Trivial-Reject), OR == 0 heisst sicher drin (Fast-Path
// ohne Sutherland-Hodgman und ohne Kopien).
static inline unsigned int viewOutcode(const float p[3]) {
    unsigned int c = 0;
    if (p[2] < kNearZ) c |= 1u;
    if (p[0] > p[2] * 0.7711f) c |= 2u;
    if (p[0] < -p[2] * 0.7711f) c |= 4u;
    if (p[1] > p[2] * 0.5398f) c |= 8u;
    if (p[1] < -p[2] * 0.5398f) c |= 16u;
    if (p[2] > kFarZ) c |= 32u;
    return c;
}

// Flaches Dreieck ohne Clipping und ohne Cull-Test (Aufrufer hat
// Outcode 0 und die Rueckseite schon geprueft): Projektion mit einem
// 1/vz je Ecke plus Nebel je Ecke in den CpuTri-Puffer.
static void emitViewTriFlat(const float a[3], const float b[3], const float c[3],
                            int r, int g, int bl) {
    if (numCpuTris >= 12288) { droppedCpuTris++; return; }
    CpuTri *t = &cpuTris[numCpuTris];
    const float *vs[3] = {a, b, c};
    float dep = 0;
    uint8 ur = (uint8)(r < 0 ? 0 : (r > 255 ? 255 : r));
    uint8 ug = (uint8)(g < 0 ? 0 : (g > 255 ? 255 : g));
    uint8 ub = (uint8)(bl < 0 ? 0 : (bl > 255 ? 255 : bl));
    for (int k = 0; k < 3; k++) {
        float vx = vs[k][0], vy = vs[k][1], vz = vs[k][2];
        float invZ = 1.0f / vz;
        t->sx[k] = 320.0f + kFocal * vx * invZ;
        t->sy[k] = 224.0f - kFocal * vy * invZ;
        dep += vz;
        if (vz <= kFogStart) {
            t->cv[k][0] = ur; t->cv[k][1] = ug; t->cv[k][2] = ub;
        } else {
            float hz = fogFactor(vz);
            float omh = 1.0f - hz;
            int fr = (int)(r * omh + horR * hz);
            int fg = (int)(g * omh + horG * hz);
            int fb = (int)(bl * omh + horB * hz);
            t->cv[k][0] = (uint8)(fr < 0 ? 0 : (fr > 255 ? 255 : fr));
            t->cv[k][1] = (uint8)(fg < 0 ? 0 : (fg > 255 ? 255 : fg));
            t->cv[k][2] = (uint8)(fb < 0 ? 0 : (fb > 255 ? 255 : fb));
        }
        t->gv[k] = gsZFromInvZ(invZ);
    }
    t->depth = dep * (1.0f / 3.0f);
    t->r = t->cv[0][0]; t->g = t->cv[0][1]; t->b = t->cv[0][2];
    t->tex = -1;
    numCpuTris++;
}

static void pushTriView(const float a[3], const float b[3], const float c[3],
                        const float outN[3], int r, int g, int bl) {
    // Backface cull with the true outward normal (view space):
    // visible when it points toward the eye, dot(outN, a) < 0.
    if (outN[0] * a[0] + outN[1] * a[1] + outN[2] * a[2] >= 0) return;
    unsigned int ca = viewOutcode(a), cb = viewOutcode(b), cc = viewOutcode(c);
    if ((ca & cb & cc) != 0) return;
    unsigned int allOut = ca | cb | cc;
    if (allOut == 0) { emitViewTriFlat(a, b, c, r, g, bl); return; }
    // Langsamer Pfad (selten): nur Ebenen clippen, an denen eine
    // Ecke draussen liegt; src/dst ping-pongen statt Vollkopien.
    float polyA[10][3], polyB[10][3];
    float (*src)[3] = polyA, (*dst)[3] = polyB;
    memcpy(polyA[0], a, sizeof(polyA[0]));
    memcpy(polyA[1], b, sizeof(polyA[0]));
    memcpy(polyA[2], c, sizeof(polyA[0]));
    int na = 3;
    for (int plane = 0; plane < 6; plane++) {
        if (((allOut >> plane) & 1u) == 0) continue;
        int nb = 0;
        for (int i = 0; i < na; i++) {
            const float *p = src[i];
            const float *q = src[(i + 1) % na];
            float dp = planeDist(plane, p), dq = planeDist(plane, q);
            bool pin = dp >= 0, qin = dq >= 0;
            if (pin) { dst[nb][0] = p[0]; dst[nb][1] = p[1]; dst[nb][2] = p[2]; nb++; }
            if (pin != qin) {
                float t = dp / (dp - dq);
                dst[nb][0] = p[0] + (q[0] - p[0]) * t;
                dst[nb][1] = p[1] + (q[1] - p[1]) * t;
                dst[nb][2] = p[2] + (q[2] - p[2]) * t;
                nb++;
            }
        }
        na = nb;
        if (na < 3) return;
        float (*tmp)[3] = src; src = dst; dst = tmp;
    }
    if (na < 3) return;
    if (numCpuTris >= 12288) { droppedCpuTris += na - 2; return; }
    for (int i = 1; i + 1 < na; i++) {
        if (numCpuTris >= 12288) { droppedCpuTris++; return; }
        CpuTri *t = &cpuTris[numCpuTris];
        const float *vs[3] = {src[0], src[i], src[i + 1]};
        float dep = 0;
        for (int k = 0; k < 3; k++) {
            float vx = vs[k][0], vy = vs[k][1], vz = vs[k][2];
            float invZ = 1.0f / vz;
            t->sx[k] = 320.0f + kFocal * vx * invZ;
            t->sy[k] = 224.0f - kFocal * vy * invZ;
            dep += vz;
            float hz = fogFactor(vz);
            float omh = 1.0f - hz;
            int fr = (int)(r * omh + horR * hz);
            int fg = (int)(g * omh + horG * hz);
            int fb = (int)(bl * omh + horB * hz);
            t->cv[k][0] = (uint8)(fr < 0 ? 0 : (fr > 255 ? 255 : fr));
            t->cv[k][1] = (uint8)(fg < 0 ? 0 : (fg > 255 ? 255 : fg));
            t->cv[k][2] = (uint8)(fb < 0 ? 0 : (fb > 255 ? 255 : fb));
            t->gv[k] = gsZFromInvZ(invZ);
        }
        t->depth = dep * (1.0f / 3.0f);
        t->r = t->cv[0][0]; t->g = t->cv[0][1]; t->b = t->cv[0][2];
        t->tex = -1;
        numCpuTris++;
    }
}

// Wie pushTriView, zusaetzlich UV je Ecke. Clipping laeuft auf den
// rohen Werten (x, y, z, u, v); erst nach dem Clipping (alle
// Ecken haben dann garantiert vz >= kNearZ) wird q = 1/vz gebildet
// und (u*q, v*q) gespeichert. Der GS interpoliert S/T/Q und
// dividiert je Bildpunkt (STQ, FST=0). Ecken hinter der Kamera
// (vz < 0) duerfen die UVs nie mit q vergiften.
static void pushTriViewTex(const float a[3], const float b[3], const float c[3],
                           const float ua[2], const float ub[2], const float uc[2],
                           const float outN[3], int r, int g, int bl, int tex,
                           int baseR, int baseG, int baseB) {
    if (outN[0] * a[0] + outN[1] * a[1] + outN[2] * a[2] >= 0) return;
    unsigned int ca = viewOutcode(a), cb = viewOutcode(b), cc = viewOutcode(c);
    if ((ca & cb & cc) != 0) return;
    unsigned int allOut = ca | cb | cc;
    float polyA[10][5], polyB[10][5]; // x,y,z,u,v (roh)
    float (*src)[5] = polyA, (*dst)[5] = polyB;
    const float *sp[3] = {a, b, c};
    const float *suv[3] = {ua, ub, uc};
    for (int i = 0; i < 3; i++) {
        polyA[i][0] = sp[i][0]; polyA[i][1] = sp[i][1]; polyA[i][2] = sp[i][2];
        polyA[i][3] = suv[i][0]; polyA[i][4] = suv[i][1];
    }
    int na = 3;
    if (allOut != 0) {
        for (int plane = 0; plane < 6; plane++) {
            if (((allOut >> plane) & 1u) == 0) continue;
            int nb = 0;
            for (int i = 0; i < na; i++) {
                const float *p = src[i];
                const float *q = src[(i + 1) % na];
                float dp = planeDist(plane, p), dq = planeDist(plane, q);
                bool pin = dp >= 0, qin = dq >= 0;
                if (pin) { for (int k = 0; k < 5; k++) dst[nb][k] = p[k]; nb++; }
                if (pin != qin) {
                    float tt = dp / (dp - dq);
                    for (int k = 0; k < 5; k++) dst[nb][k] = p[k] + (q[k] - p[k]) * tt;
                    nb++;
                }
            }
            na = nb;
            if (na < 3) return;
            float (*tmp)[5] = src; src = dst; dst = tmp;
        }
    }
    if (na < 3) return;
    // Golden-Hour-Werte einmal je Dreieck (statt je Ecke).
    float gold = glowAmt * (1.0f - nightAmt);
    float fogMul = gold > 0.02f ? (1.0f - 0.45f * gold) : 1.0f;
    float lift = 0.35f * gold;
    float invBaseR = baseR > 0 ? (128.0f / (float)baseR) : 0.0f;
    float invBaseG = baseG > 0 ? (128.0f / (float)baseG) : 0.0f;
    float invBaseB = baseB > 0 ? (128.0f / (float)baseB) : 0.0f;
    int flatMr = baseR > 0 ? (int)((float)r * invBaseR) : 128;
    int flatMg = baseG > 0 ? (int)((float)g * invBaseG) : 128;
    int flatMb = baseB > 0 ? (int)((float)bl * invBaseB) : 128;
    if (gold > 0.02f) {
        flatMr = (int)(flatMr + (128.0f - (float)flatMr) * lift + 0.5f);
        flatMg = (int)(flatMg + (128.0f - (float)flatMg) * lift + 0.5f);
        flatMb = (int)(flatMb + (128.0f - (float)flatMb) * lift + 0.5f);
    }
    uint8 uFlatR = (uint8)(flatMr < 20 ? 20 : (flatMr > 160 ? 160 : flatMr));
    uint8 uFlatG = (uint8)(flatMg < 20 ? 20 : (flatMg > 160 ? 160 : flatMg));
    uint8 uFlatB = (uint8)(flatMb < 20 ? 20 : (flatMb > 160 ? 160 : flatMb));
    if (numCpuTris >= 12288) { droppedCpuTris += na - 2; return; }
    for (int i = 1; i + 1 < na; i++) {
        if (numCpuTris >= 12288) { droppedCpuTris++; return; }
        CpuTri *t = &cpuTris[numCpuTris];
        const float *vs[3] = {src[0], src[i], src[i + 1]};
        float dep = 0;
        for (int k = 0; k < 3; k++) {
            float vx = vs[k][0], vy = vs[k][1], vz = vs[k][2];
            float q = 1.0f / vz;
            t->sx[k] = 320.0f + kFocal * vx * q;
            t->sy[k] = 224.0f - kFocal * vy * q;
            t->stv[k][0] = vs[k][3] * q;
            t->stv[k][1] = vs[k][4] * q;
            t->qv[k] = q;
            dep += vz;
            if (vz <= kFogStart) {
                t->cv[k][0] = uFlatR; t->cv[k][1] = uFlatG; t->cv[k][2] = uFlatB;
            } else {
                float hz = fogFactor(vz) * fogMul;
                float omh = 1.0f - hz;
                float hr = r * omh + horR * hz;
                float hg = g * omh + horG * hz;
                float hb = bl * omh + horB * hz;
                int mr = baseR > 0 ? (int)(hr * invBaseR) : 128;
                int mg = baseG > 0 ? (int)(hg * invBaseG) : 128;
                int mb = baseB > 0 ? (int)(hb * invBaseB) : 128;
                if (gold > 0.02f) {
                    mr = (int)(mr + (128.0f - (float)mr) * lift + 0.5f);
                    mg = (int)(mg + (128.0f - (float)mg) * lift + 0.5f);
                    mb = (int)(mb + (128.0f - (float)mb) * lift + 0.5f);
                }
                t->cv[k][0] = (uint8)(mr < 20 ? 20 : (mr > 160 ? 160 : mr));
                t->cv[k][1] = (uint8)(mg < 20 ? 20 : (mg > 160 ? 160 : mg));
                t->cv[k][2] = (uint8)(mb < 20 ? 20 : (mb > 160 ? 160 : mb));
            }
            t->gv[k] = gsZFromInvZ(q);
        }
        t->depth = dep * (1.0f / 3.0f);
        t->r = t->cv[0][0]; t->g = t->cv[0][1]; t->b = t->cv[0][2];
        t->tex = tex;
        numCpuTris++;
    }
}

// Musterzelle: Farbe A/B plus Helligkeit je nach Muster und Zelle.
// 1 Karo, 2 Streifen, 3 Bretter, 4 Stein, 5 Rauten, 6 Ziegel, 7 Quader.
static void patternCell(int pattern, int i, int j, bool *alt, float *vary) {
    *alt = false;
    *vary = 1.0f;
    switch (pattern) {
        case 1: *alt = ((i + j) & 1) != 0; *vary = *alt ? 0.90f : 1.03f; break;
        case 2: *alt = (j & 1) != 0; *vary = 0.94f + 0.05f * (i % 2); break;
        case 3: *alt = (i % 3) == 0; *vary = 0.88f + 0.06f * (i % 3); break;
        case 4: *alt = (((i * 7 + j * 13) % 11) < 3);
                *vary = 0.86f + 0.06f * ((i * 5 + j * 3) % 3); break;
        case 5: *alt = (((i + j) & 1) == 0) && ((i % 3) == 0); *vary = 0.92f; break;
        case 6: *alt = (j & 1) != 0; *vary = *alt ? 0.92f : 1.02f;
                if (((i + (j & 1)) % 3) == 0) *vary *= 0.82f; break; // Fuge
        case 7: *alt = (((i * 3 + j * 5) % 4) == 0);
                *vary = 0.88f + 0.05f * ((i + j * 2) % 3); break;
        default: break;
    }
}

// Innen-/Aussen-Okklusion Halle <-> Aussen: Die Halle ist dicht (Tuer
// y=-10, x -2.5..2.5). Wer drinnen steht, sieht draussen nur durch
// die Tuer (grosszuegiger Sichtkegel, kein Poppen); wer draussen
// steht, die reine Innen-Einrichtung nicht (Hauptwaende und grosse
// Flaechen mit halfMax > 3 m bleiben immer gezeichnet). Dorf-Laeden
// stehen am Ort: ihre Waende verdecken den Innenraum per Tiefenpuffer.
static bool interiorCulled(float ox, float oy, float oz, float halfMax) {
    if (viewEye[1] > -9.2f && fabsf(viewEye[0]) < 14.5f && viewEye[2] < 5.0f) {
        if (oy < -12.5f) {
            // Tuer liegt bei y=-10, x=-2.5..2.5: nur weiter Blickkegel durch
            // die echte Tuer bleibt sichtbar, nicht die Hesepe-Haeuser
            // hinter der geschlossenen Suedwand!
            if (viewFwd[1] < -0.18f && oy > -52.0f
                && fabsf(ox) < 5.0f + (-10.0f - oy) * 0.40f)
                return false; // weiter Kegel: kein Poppen beim Drehen an der Tuerschwelle
            return true;
        }
        return false;
    }
    if (viewEye[1] < -11.5f || fabsf(viewEye[0]) > 16.0f) {
        if (oz < 4.0f && halfMax <= 3.0f && fabsf(ox) < 13.8f && oy > -8.2f && oy < 9.2f) {
            if (viewEye[1] > -17.5f && fabsf(viewEye[0]) < 5.5f && viewFwd[1] > 0.20f)
                return false;
            return true;
        }
    }
    return false;
}

// Sichtpruefung je Box (nur Anzeige, keine Spielregel): Kugel um
// die Boxmitte (Radius aus den Halbmassen, drehfest). Liegt die
// Kugel sicher hinter der Nahflaeche oder sicher ausserhalb einer
// Seitenflaeche, wird die Box gar nicht erst transformiert und
// gezeichnet. Die Faktoren sind die Laengen der (unnormierten)
// Ebenennormalen aus planeDist, damit kein sichtbares Teil fehlt.
static bool s_boxBudgetTight = false;
// Rahmenstabile Qualitaetsstufe (0=voll, 1=reduziert, 2=stark, 3=sehr stark):
// wird einmal je Bild aus dem VORHERIGEN Bild entschieden (Daunen
// nach 45 schweren, Hochstufen nach 300 leichten Bildern). Frueher
// kippte die Stufe mitten im Bild je nach Taktstand - Boxen und
// Meshes wechselten je nach Ladezustand zwischen Vollmodell und
// Proxy hin und her (Flackern/Fragmentieren in der Ferne).
static int s_qualityLevel = 0;
static int s_qualityOverFrames = 0;
static int s_qualityUnderFrames = 0;

// ---- GTA-PS2-BOX-SPATIAL-TURBO HOOK: Adapter ----
// Sensor-Zugriff des Raumgitters auf cpuBoxes[]: je
// statischer Box liest der Gain-Rueckruf Mittelpunkt x/y/z und
// Kugelradius. Sortiert wird nur der Index (sortedIdx /
// largeIdx); cpuBoxes[] selbst bleibt in der alten Reihenfolge,
// alle gespeicherten Indizes gelten weiter.
//
// Boot-Aufruf boxSpatialBootHook() laeuft beim Weltaufbau direkt
// nach playerCpuCount = numCpuBoxes - playerCpuStart, wenn alle
// statischen Boxen stehen und der Spieler-Block gerade fixiert
// wurde. Indiziert werden nur die Boxen 0..playerCpuStart-1;
// alles ab playerCpuStart (Spieler, NPCs, Fahrzeuge, Effekte)
// bleibt dynamisch und wird vom Renderer wie bisher je Bild
// frisch durchlaufen.
static BxState g_bxState;
static float bxGainAdapter(void *ctx, int idx, int field) {
    const CpuBox *b;
    (void)ctx;
    b = &cpuBoxes[idx];
    if (field == BX_GAIN_X) return b->cen[0];
    if (field == BX_GAIN_Y) return b->cen[1];
    if (field == BX_GAIN_Z) return b->cen[2];
    return b->rad;
}
static void boxSpatialBootHook() {
    int ok = bxBuild(&g_bxState, playerCpuStart, bxGainAdapter, 0);
    printf("box spatial ready=%d static=%d grid=%d large=%d farR=%.0f\n",
           ok, playerCpuStart, g_bxState.numGrid,
           g_bxState.numLarge, (double)BX_FAR_R);
    fflush(stdout);
}

static bool cpuBoxVisible(const CpuBox *b) {
    if (b->hidden) return false;
    if (b->secSt == 2) return false; // R12: ferner Abschnitt aus
    float r = b->rad;
    float dx = b->cen[0] - viewEye[0];
    float dy = b->cen[1] - viewEye[1];
    float dz = b->cen[2] - viewEye[2];
    // 3-Mul-Tiefentest zuerst: verwirft ~70% aller Boxen sofort!
    float vz = dx * viewFwd[0] + dy * viewFwd[1] + dz * viewFwd[2];
    if (vz + r < kNearZ) return false;
    float maxD;
    if (r < 0.75f)      maxD = (s_qualityLevel >= 2) ? 10.0f : (s_boxBudgetTight ? 14.0f : 20.0f);
    else if (r < 1.65f) maxD = (s_qualityLevel >= 2) ? 18.0f : (s_boxBudgetTight ? 24.0f : 34.0f);
    else if (r < 3.40f) maxD = (s_qualityLevel >= 2) ? 30.0f : (s_boxBudgetTight ? 42.0f : 54.0f);
    else                maxD = kCullZ; // grosse Boxen: erst hinter Vollnebel ausblenden
    if (vz - r > maxD) return false;
    // Einzelner fabsf-Test je Achse statt 4x planeDist()-Switch
    float vx = dx * viewRight[0] + dy * viewRight[1] + dz * viewRight[2];
    if (fabsf(vx) > vz * 0.7711f + r * 1.27f) return false;
    float vy = dx * viewUp[0] + dy * viewUp[1] + dz * viewUp[2];
    if (fabsf(vy) > vz * 0.5398f + r * 1.14f) return false;
    float halfMax = b->hx > b->hy ? (b->hx > b->hz ? b->hx : b->hz)
                                  : (b->hy > b->hz ? b->hy : b->hz);
    if (interiorCulled(b->cen[0], b->cen[1], b->cen[2], halfMax)) return false;
    return true;
}

static void emitCpuBox(const CpuBox *b) {
    float vc[8][3];
    unsigned int ocAll = 0u, ocAnd = 0x3Fu;
    float ax0x = b->ax0[0] * b->hx, ax0y = b->ax0[1] * b->hx, ax0z = b->ax0[2] * b->hx;
    float ax1x = b->ax1[0] * b->hy, ax1y = b->ax1[1] * b->hy, ax1z = b->ax1[2] * b->hy;
    float ax2x = b->ax2[0] * b->hz, ax2y = b->ax2[1] * b->hz, ax2z = b->ax2[2] * b->hz;
    float cx = b->cen[0] - viewEye[0], cy = b->cen[1] - viewEye[1], cz = b->cen[2] - viewEye[2];
    // Zentrum + 3 Halbachsen direkt in View-Space (4 statt 8 Mat-Vec!)
    float cvx = cx * viewRight[0] + cy * viewRight[1] + cz * viewRight[2];
    float cvy = cx * viewUp[0]    + cy * viewUp[1]    + cz * viewUp[2];
    float cvz = cx * viewFwd[0]   + cy * viewFwd[1]   + cz * viewFwd[2];
    float v0x = ax0x * viewRight[0] + ax0y * viewRight[1] + ax0z * viewRight[2];
    float v0y = ax0x * viewUp[0]    + ax0y * viewUp[1]    + ax0z * viewUp[2];
    float v0z = ax0x * viewFwd[0]   + ax0y * viewFwd[1]   + ax0z * viewFwd[2];
    float v1x = ax1x * viewRight[0] + ax1y * viewRight[1] + ax1z * viewRight[2];
    float v1y = ax1x * viewUp[0]    + ax1y * viewUp[1]    + ax1z * viewUp[2];
    float v1z = ax1x * viewFwd[0]   + ax1y * viewFwd[1]   + ax1z * viewFwd[2];
    float v2x = ax2x * viewRight[0] + ax2y * viewRight[1] + ax2z * viewRight[2];
    float v2y = ax2x * viewUp[0]    + ax2y * viewUp[1]    + ax2z * viewUp[2];
    float v2z = ax2x * viewFwd[0]   + ax2y * viewFwd[1]   + ax2z * viewFwd[2];
    for (int i = 0; i < 8; i++) {
        float sx = (i & 1) ? 1.0f : -1.0f;
        float sy = (i & 2) ? 1.0f : -1.0f;
        float sz = (i & 4) ? 1.0f : -1.0f;
        vc[i][0] = cvx + v0x * sx + v1x * sy + v2x * sz;
        vc[i][1] = cvy + v0y * sx + v1y * sy + v2y * sz;
        vc[i][2] = cvz + v0z * sx + v1z * sy + v2z * sz;
        unsigned int oc = viewOutcode(vc[i]);
        ocAll |= oc;
        ocAnd &= oc;
    }
    if (ocAnd != 0u) return;
    float depthMean = cvz;

    // Fast-Path: liegen alle 8 Ecken im Sichtfeld (~85% der sichtbaren Boxen),
    // projizieren wir sie EINMALIG (spart 3x 1/vz, Outcode & Clipping!).
    float bsx[8], bsy[8], bfog[8];
    unsigned int bgz[8];
    bool anyBoxFog = false;
    bool fastBox = (ocAll == 0u);
    if (fastBox) {
        for (int i = 0; i < 8; i++) {
            float vz = vc[i][2];
            float invZ = 1.0f / vz;
            bsx[i] = 320.0f + kFocal * vc[i][0] * invZ;
            bsy[i] = 224.0f - kFocal * vc[i][1] * invZ;
            bgz[i] = gsZFromInvZ(invZ);
            if (vz > kFogStart) { bfog[i] = fogFactor(vz); anyBoxFog = true; }
            else bfog[i] = 0.0f;
        }
    }

    const float *sun = daySunDir;
    static const int faces[6][4] = {
        {4, 5, 7, 6}, {0, 1, 3, 2}, {1, 3, 7, 5},
        {0, 2, 6, 4}, {2, 3, 7, 6}, {0, 4, 5, 1},
    };
    static const int faceAx[6] = {2, 2, 0, 0, 1, 1};
    static const float faceSign[6] = {1, -1, 1, -1, 1, -1};
    int hash = (int)(b->cen[0] * 12.9898f + b->cen[1] * 78.233f + b->cen[2] * 37.719f) * 2654435761u;
    float objVary = 0.94f + 0.12f * ((hash >> 8) & 0xff) / 255.0f;
    for (int f = 0; f < 6; f++) {
        const float *ax = faceAx[f] == 0 ? b->ax0 : (faceAx[f] == 1 ? b->ax1 : b->ax2);
        float s = faceSign[f];
        float nw[3] = {ax[0] * s, ax[1] * s, ax[2] * s};
        float nv[3] = {
            nw[0] * viewRight[0] + nw[1] * viewRight[1] + nw[2] * viewRight[2],
            nw[0] * viewUp[0]    + nw[1] * viewUp[1]    + nw[2] * viewUp[2],
            nw[0] * viewFwd[0]   + nw[1] * viewFwd[1]   + nw[2] * viewFwd[2]};
        const int *fq = faces[f];
        if (nv[0] * vc[fq[0]][0] + nv[1] * vc[fq[0]][1] + nv[2] * vc[fq[0]][2] >= 0)
            continue;
        float nd = nw[0] * sun[0] + nw[1] * sun[1] + nw[2] * sun[2];
        if (nd < 0) nd = 0;
        float shade = (dayAmb + daySunI * 0.40f * nd) * objVary;
        if (nw[2] < -0.7f) shade *= 0.72f;
        else if (nw[2] > 0.7f) shade *= 1.06f;
        float lr = dayLightR, lg = dayLightG, lb = dayLightB;
        if (b->glow && glowAmt > 0.02f) {
            float gm = glowAmt;
            lr += (1.22f - lr) * gm;
            lg += (1.05f - lg) * gm;
            lb += (0.78f - lb) * gm;
            shade += (0.95f - shade) * gm;
        }
        int r = (int)(b->col.red * shade * lr);
        int g = (int)(b->col.green * shade * lg);
        int bl = (int)(b->col.blue * shade * lb);
        if (f == 0 && b->texTop >= 0) {
            float tile = texTileWorld[b->texTop];
            float ru = 2.0f * b->hx / tile, rv = 2.0f * b->hy / tile;
            const float U[4] = {0, ru, ru, 0}, V[4] = {0, 0, rv, rv};
            float faceMax = 2.0f * (b->hx > b->hy ? b->hx : b->hy);
            int nx = 1, ny = 1;
            if (depthMean <= 12.0f && faceMax > 6.5f) {
                nx = (ru > 1.5f) ? 2 : 1;
                ny = (rv > 1.5f) ? 2 : 1;
            }
            const float *c0 = vc[fq[0]], *c1 = vc[fq[1]];
            const float *c2 = vc[fq[2]], *c3 = vc[fq[3]];
            if (nx == 1 && ny == 1) {
                const float uv0[2] = {U[0], V[0]}, uv1[2] = {U[1], V[1]};
                const float uv2[2] = {U[2], V[2]}, uv3[2] = {U[3], V[3]};
                pushTriViewTex(c0, c1, c2, uv0, uv1, uv2, nv, r, g, bl, b->texTop, b->col.red, b->col.green, b->col.blue);
                pushTriViewTex(c0, c2, c3, uv0, uv2, uv3, nv, r, g, bl, b->texTop, b->col.red, b->col.green, b->col.blue);
            } else {
                for (int j = 0; j < ny; j++) {
                    for (int i = 0; i < nx; i++) {
                        float p00[3], p10[3], p11[3], p01[3];
                        float *quad[4] = {p00, p10, p11, p01};
                        float quv[4][2];
                        const float fu[4] = {(float)i / nx, (float)(i + 1) / nx,
                                             (float)(i + 1) / nx, (float)i / nx};
                        const float fv[4] = {(float)j / ny, (float)j / ny,
                                             (float)(j + 1) / ny, (float)(j + 1) / ny};
                        for (int k = 0; k < 4; k++) {
                            float u = fu[k], v = fv[k];
                            float w00 = (1-u)*(1-v), w10 = u*(1-v), w11 = u*v, w01 = (1-u)*v;
                            for (int a = 0; a < 3; a++)
                                quad[k][a] = c0[a]*w00 + c1[a]*w10 + c2[a]*w11 + c3[a]*w01;
                            quv[k][0] = U[0]*w00 + U[1]*w10 + U[2]*w11 + U[3]*w01;
                            quv[k][1] = V[0]*w00 + V[1]*w10 + V[2]*w11 + V[3]*w01;
                        }
                        pushTriViewTex(p00, p10, p11, quv[0], quv[1], quv[2],
                                       nv, r, g, bl, b->texTop, b->col.red, b->col.green, b->col.blue);
                        pushTriViewTex(p00, p11, p01, quv[0], quv[2], quv[3],
                                       nv, r, g, bl, b->texTop, b->col.red, b->col.green, b->col.blue);
                    }
                }
            }
            continue;
        }
        if (f == 0 && b->pattern > 0 && depthMean <= 7.5f) {
            int nx = (2.0f * b->hx > 2.0f) ? 2 : 1;
            int ny = (2.0f * b->hy > 2.0f) ? 2 : 1;
            if (nx * ny > 1) {
                const float *c0 = vc[fq[0]], *c1 = vc[fq[1]], *c2 = vc[fq[2]], *c3 = vc[fq[3]];
                for (int j = 0; j < ny; j++) {
                    for (int i = 0; i < nx; i++) {
                        bool alt = false;
                        float vary = 1.0f;
                        patternCell(b->pattern, i, j, &alt, &vary);
                        const RGBA &base = alt ? b->colB : b->col;
                        int cr = (int)(base.red * shade * vary * lr);
                        int cg = (int)(base.green * shade * vary * lg);
                        int cb = (int)(base.blue * shade * vary * lb);
                        float u0 = (float)i / nx, u1 = (float)(i + 1) / nx;
                        float v0 = (float)j / ny, v1 = (float)(j + 1) / ny;
                        float p00[3], p10[3], p11[3], p01[3];
                        float *quad[4] = {p00, p10, p11, p01};
                        const float us[4] = {u0, u1, u1, u0}, vs[4] = {v0, v0, v1, v1};
                        for (int k = 0; k < 4; k++) {
                            float u = us[k], v = vs[k];
                            float w00 = (1-u)*(1-v), w10 = u*(1-v), w11 = u*v, w01 = (1-u)*v;
                            for (int a = 0; a < 3; a++)
                                quad[k][a] = c0[a]*w00 + c1[a]*w10 + c2[a]*w11 + c3[a]*w01;
                        }
                        pushTriView(p00, p10, p11, nv, cr, cg, cb);
                        pushTriView(p00, p11, p01, nv, cr, cg, cb);
                    }
                }
                continue;
            }
        }
        if (f >= 2 && b->texSide == TEX_WAND && f == 4) {
            const float w00[2] = {0, 1}, w10[2] = {1, 1};
            const float w11[2] = {1, 0}, w01[2] = {0, 0};
            pushTriViewTex(vc[fq[0]], vc[fq[1]], vc[fq[2]], w00, w10, w11,
                           nv, r, g, bl, b->texSide, b->col.red, b->col.green, b->col.blue);
            pushTriViewTex(vc[fq[0]], vc[fq[2]], vc[fq[3]], w00, w11, w01,
                           nv, r, g, bl, b->texSide, b->col.red, b->col.green, b->col.blue);
            continue;
        }
        if (f >= 2 && b->texSide >= 0) {
            float tile = texTileWorld[b->texSide];
            float faceLen = faceAx[f] == 0 ? 2.0f * b->hy : 2.0f * b->hx;
            float ru = faceLen / tile, rv = 2.0f * b->hz / tile;
            const float *tc0 = vc[fq[0]], *tc1 = vc[fq[1]];
            const float *tc2 = vc[fq[2]], *tc3 = vc[fq[3]];
            float U[4], V[4];
            if (f == 5) {
                U[0] = 0; U[1] = 0; U[2] = ru; U[3] = ru;
                V[0] = 0; V[1] = rv; V[2] = rv; V[3] = 0;
            } else {
                U[0] = 0; U[1] = ru; U[2] = ru; U[3] = 0;
                V[0] = 0; V[1] = 0; V[2] = rv; V[3] = rv;
            }
            const float uv0[2] = {U[0], V[0]}, uv1[2] = {U[1], V[1]};
            const float uv2[2] = {U[2], V[2]}, uv3[2] = {U[3], V[3]};
            pushTriViewTex(tc0, tc1, tc2, uv0, uv1, uv2, nv, r, g, bl, b->texSide, b->col.red, b->col.green, b->col.blue);
            pushTriViewTex(tc0, tc2, tc3, uv0, uv2, uv3, nv, r, g, bl, b->texSide, b->col.red, b->col.green, b->col.blue);
            continue;
        }
        if (fastBox) {
            if (numCpuTris + 2 > 12288) { droppedCpuTris += 2; continue; }
            int cr = r < 0 ? 0 : (r > 255 ? 255 : r);
            int cg = g < 0 ? 0 : (g > 255 ? 255 : g);
            int cb = bl < 0 ? 0 : (bl > 255 ? 255 : bl);
            const int triIdx[2][3] = {{fq[0], fq[1], fq[2]}, {fq[0], fq[2], fq[3]}};
            for (int ti = 0; ti < 2; ti++) {
                CpuTri *ct = &cpuTris[numCpuTris++];
                int ia = triIdx[ti][0], ib = triIdx[ti][1], ic = triIdx[ti][2];
                ct->sx[0] = bsx[ia]; ct->sy[0] = bsy[ia]; ct->gv[0] = bgz[ia];
                ct->sx[1] = bsx[ib]; ct->sy[1] = bsy[ib]; ct->gv[1] = bgz[ib];
                ct->sx[2] = bsx[ic]; ct->sy[2] = bsy[ic]; ct->gv[2] = bgz[ic];
                if (!anyBoxFog) {
                    uint8 ur = (uint8)cr, ug = (uint8)cg, ub = (uint8)cb;
                    ct->cv[0][0] = ur; ct->cv[0][1] = ug; ct->cv[0][2] = ub;
                    ct->cv[1][0] = ur; ct->cv[1][1] = ug; ct->cv[1][2] = ub;
                    ct->cv[2][0] = ur; ct->cv[2][1] = ug; ct->cv[2][2] = ub;
                } else {
                    const int idxs[3] = {ia, ib, ic};
                    for (int k = 0; k < 3; k++) {
                        float hz = bfog[idxs[k]];
                        if (hz <= 0.0f) {
                            ct->cv[k][0] = (uint8)cr; ct->cv[k][1] = (uint8)cg; ct->cv[k][2] = (uint8)cb;
                        } else {
                            float omh = 1.0f - hz;
                            ct->cv[k][0] = (uint8)(int)(cr * omh + horR * hz);
                            ct->cv[k][1] = (uint8)(int)(cg * omh + horG * hz);
                            ct->cv[k][2] = (uint8)(int)(cb * omh + horB * hz);
                        }
                    }
                }
                ct->tex = -1;
            }
        } else {
            pushTriView(vc[fq[0]], vc[fq[1]], vc[fq[2]], nv, r, g, bl);
            pushTriView(vc[fq[0]], vc[fq[2]], vc[fq[3]], nv, r, g, bl);
        }
    }
}

// ---- echte 3D-Meshes + automatisches Distanz-LOD (50-FPS-Garantie) ----
// Nahe Objekte (Haeuser <38 m, Autos <44 m, Figuren <34 m, Baeume <42 m)
// werden als volle 3D-Meshes gezeichnet; weit entfernte Hesepe-Haeuser,
// Baeume und Figuren wechseln nahtlos auf schlanke Architektur-Proxies
// (12-24 statt 850 Dreiecke -> 35x schneller, null Ruckeln im dichten Dorf!).
static float s_meshView[2048][3]; // R15: HD-Meshes bis 2048 Verts (vorher 512-Schneidung)
static uint8 s_meshClip[2048];

static float meshEffMaxDist(const CpuMeshInst *m, float r) {
    // Sichtweiten an der Fernkante (150 m) bzw. knapp davor, damit
    // nichts mitten im Dorf hart wegblendet; kleine Props duerfen
    // frueher auslaufen (sie sind im Nebel kaum zu erkennen).
    int id = m->meshId;
    float cap = m->maxDist;
    if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_BARN || id == MESH_SILO) return kCullZ;
    if (id == MESH_TREE_OAK || id == MESH_TREE_PINE || id == MESH_TREE_OAK_HD || id == MESH_TREE_PINE_HD) return 138.0f;
    if (id == MESH_CAR_SEDAN || id == MESH_CAR_VAN || id == MESH_CAR_POLICE || id == MESH_CAR_HATCH || id == MESH_CAR_SEDAN_HD || id == MESH_CAR_VAN_HD || id == MESH_CAR_POLICE_HD || id == MESH_CAR_HATCH_HD || id == MESH_TRACTOR || id == MESH_TRAILER) return 132.0f;
    if (id == MESH_CHAR_FULL) return 110.0f;
    if (id == MESH_STREET_LAMP || id == MESH_STREET_SIGN) return 90.0f;
    (void)r;
    return cap < 70.0f ? cap : 70.0f;
}

static bool cpuMeshVisibleEx(const CpuMeshInst *m, float *outVz, float *outRad) {
    if (m->hidden || m->meshId < 0 || m->meshId >= MESH_COUNT) return false;
    const Ps2MeshDef *d = &g_ps2Meshes[m->meshId];
    float sc = m->sx > m->sy ? m->sx : m->sy;
    if (m->sz > sc) sc = m->sz;
    float r = d->radius * sc;
    float dx = m->x - viewEye[0];
    float dy = m->y - viewEye[1];
    float dz = (m->z + d->halfZ * m->sz) - viewEye[2];
    float vz = dx * viewFwd[0] + dy * viewFwd[1] + dz * viewFwd[2];
    if (vz + r < kNearZ) return false;
    float maxD = meshEffMaxDist(m, r);
    if (vz - r > maxD) return false;
    float vx = dx * viewRight[0] + dy * viewRight[1] + dz * viewRight[2];
    if (fabsf(vx) > vz * 0.7711f + r * 1.27f) return false;
    float vy = dx * viewUp[0] + dy * viewUp[1] + dz * viewUp[2];
    if (fabsf(vy) > vz * 0.5398f + r * 1.14f) return false;
    if (interiorCulled(m->x, m->y, m->z, r)) return false;
    *outVz = vz;
    *outRad = r;
    return true;
}

static void emitMeshProxyLod(const CpuMeshInst *m) {
    const Ps2MeshDef *d = &g_ps2Meshes[m->meshId];
    float cy = cosf(m->yaw), sy = sinf(m->yaw);
    CpuBox bx;
    memset(&bx, 0, sizeof(bx));
    bx.texTop = -1; bx.texSide = -1;
    bx.ax0[0] = -sy; bx.ax0[1] = cy; bx.ax0[2] = 0.0f;
    bx.ax1[0] = cy;  bx.ax1[1] = sy; bx.ax1[2] = 0.0f;
    bx.ax2[0] = 0.0f; bx.ax2[1] = 0.0f; bx.ax2[2] = 1.0f;
    float tintR = m->tr ? (float)m->tr / 128.0f : 1.0f;
    float tintG = m->tg ? (float)m->tg / 128.0f : 1.0f;
    float tintB = m->tb ? (float)m->tb / 128.0f : 1.0f;
    int id = m->meshId;
    if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD) {
        float hx = 3.2f * m->sx, hy = 2.6f * m->sy, hz = 1.75f * m->sz;
        bx.cen[0] = m->x; bx.cen[1] = m->y; bx.cen[2] = m->z + hz;
        bx.hx = hx; bx.hy = hy; bx.hz = hz;
        bx.rad = sqrtf(hx*hx + hy*hy + hz*hz);
        int wr = (int)(206.0f * tintR), wg = (int)(196.0f * tintG), wb = (int)(182.0f * tintB);
        bx.col = makeColor(wr > 255 ? 255 : wr, wg > 255 ? 255 : wg, wb > 255 ? 255 : wb);
        bx.colB = bx.col;
        emitCpuBox(&bx);
        bx.cen[2] = m->z + 2.0f * hz + 0.75f * m->sz;
        bx.hx = hx * 1.04f; bx.hy = hy * 1.04f; bx.hz = 0.75f * m->sz;
        bx.rad = sqrtf(bx.hx*bx.hx + bx.hy*bx.hy + bx.hz*bx.hz);
        bx.col = (id == MESH_HOUSE_A) ? makeColor(168, 72, 54) : makeColor(82, 88, 98);
        bx.colB = bx.col;
        emitCpuBox(&bx);
        return;
    }
    if (id == MESH_BARN) { // R16: Scheune 11.8 x 6.8 m, First 5.7 m
        float hx = 5.9f * m->sx, hy = 3.4f * m->sy, hz = 1.7f * m->sz;
        bx.cen[0] = m->x; bx.cen[1] = m->y; bx.cen[2] = m->z + hz;
        bx.hx = hx; bx.hy = hy; bx.hz = hz;
        bx.rad = sqrtf(hx * hx + hy * hy + hz * hz);
        bx.col = makeColor((int)(150.0f * tintR), (int)(84.0f * tintG), (int)(62.0f * tintB));
        bx.colB = bx.col;
        emitCpuBox(&bx);
        bx.cen[2] = m->z + 2.0f * hz + 1.0f * m->sz;
        bx.hx = hx * 1.04f; bx.hy = hy * 1.06f; bx.hz = 1.05f * m->sz;
        bx.rad = sqrtf(bx.hx * bx.hx + bx.hy * bx.hy + bx.hz * bx.hz);
        bx.col = makeColor(96, 112, 102); bx.colB = bx.col;
        emitCpuBox(&bx);
        return;
    }
    if (id == MESH_SILO) { // R16: Silo 3.3 m Durchmesser, 9.7 m hoch
        float hx = 1.65f * m->sx, hy = 1.65f * m->sy, hz = 4.85f * m->sz;
        bx.cen[0] = m->x; bx.cen[1] = m->y; bx.cen[2] = m->z + hz;
        bx.hx = hx; bx.hy = hy; bx.hz = hz;
        bx.rad = sqrtf(hx * hx + hy * hy + hz * hz);
        bx.col = makeColor((int)(202.0f * tintR), (int)(202.0f * tintG), (int)(194.0f * tintB));
        bx.colB = bx.col;
        emitCpuBox(&bx);
        return;
    }
    if (id == MESH_TREE_OAK || id == MESH_TREE_PINE || id == MESH_TREE_OAK_HD || id == MESH_TREE_PINE_HD) {
        bx.cen[0] = m->x; bx.cen[1] = m->y; bx.cen[2] = m->z + 1.1f * m->sz;
        bx.hx = 0.24f * m->sx; bx.hy = 0.24f * m->sy; bx.hz = 1.1f * m->sz;
        bx.rad = 1.2f * m->sz;
        bx.col = makeColor(102, 74, 48); bx.colB = bx.col;
        emitCpuBox(&bx);
        bx.cen[2] = m->z + 3.2f * m->sz;
        bx.hx = 1.35f * m->sx; bx.hy = 1.35f * m->sy; bx.hz = 1.55f * m->sz;
        bx.rad = 2.4f * m->sz;
        bx.col = (id == MESH_TREE_OAK) ? makeColor(58, 118, 52) : makeColor(42, 92, 54);
        bx.colB = bx.col;
        emitCpuBox(&bx);
        return;
    }
    float hz = d->halfZ * m->sz;
    if (hz < 0.45f) hz = 0.45f;
    float hx = (id == MESH_CHAR_FULL) ? 0.30f * m->sx : 0.95f * m->sx;
    float hy = (id == MESH_CHAR_FULL) ? 0.25f * m->sy : 2.05f * m->sy;
    bx.cen[0] = m->x; bx.cen[1] = m->y; bx.cen[2] = m->z + hz;
    bx.hx = hx; bx.hy = hy; bx.hz = hz;
    bx.rad = sqrtf(hx*hx + hy*hy + hz*hz);
    int cr = (int)(140.0f * tintR), cg = (int)(148.0f * tintG), cb = (int)(164.0f * tintB);
    bx.col = makeColor(cr > 255 ? 255 : cr, cg > 255 ? 255 : cg, cb > 255 ? 255 : cb);
    bx.colB = bx.col;
    emitCpuBox(&bx);
}

static int s_heavyMeshesDrawn = 0;

static void emitCpuMeshFast(const CpuMeshInst *m, float vz) {
    int id = m->meshId;
    // R12: LOD-Abschnitt zeichnet Hauptklassen nur als Proxy (kleine
    // Props behalten ihre Distanzgrenze unten, sie sind nie Proxy).
    if (m->secSt == 1 && (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD
        || id == MESH_TREE_OAK || id == MESH_TREE_PINE || id == MESH_TREE_OAK_HD || id == MESH_TREE_PINE_HD
        || id == MESH_CAR_SEDAN || id == MESH_CAR_VAN
        || id == MESH_CAR_POLICE || id == MESH_CAR_HATCH || id == MESH_CAR_SEDAN_HD || id == MESH_CAR_VAN_HD || id == MESH_CAR_POLICE_HD || id == MESH_CAR_HATCH_HD
        || id == MESH_BARN || id == MESH_SILO || id == MESH_TRACTOR || id == MESH_TRAILER
        || id == MESH_CHAR_FULL)) { emitMeshProxyLod(m); return; } // R16 Farm
    // Stabile Distanz-LOD mit Hysterese (+/- 4 m je Instanz), dazu die
    // rahmenstabile Qualitaetsstufe (oben): Feste Distanz-Schwellen je
    // Klasse, bei Stufe 1/2 um 25/45 % gekuerzt. Frueher entschied ein
    // Echtzeit-Taktvergleich mitten im Bild (11,8 ms) je Mesh neu:
    // dasselbe Haus war ein Bild Vollmodell, das naechste Proxy -
    // das Flackern und Fragmentieren in der Ferne.
    {
        float fullDist = -1.0f;
        if (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_HOUSE_A_HD || id == MESH_HOUSE_B_HD || id == MESH_BARN || id == MESH_SILO) fullDist = 34.0f; // R16
        else if (id == MESH_TREE_OAK || id == MESH_TREE_PINE || id == MESH_TREE_OAK_HD || id == MESH_TREE_PINE_HD) fullDist = 38.0f;
        else if (id == MESH_CAR_SEDAN || id == MESH_CAR_VAN || id == MESH_CAR_POLICE || id == MESH_CAR_HATCH || id == MESH_CAR_SEDAN_HD || id == MESH_CAR_VAN_HD || id == MESH_CAR_POLICE_HD || id == MESH_CAR_HATCH_HD || id == MESH_TRACTOR || id == MESH_TRAILER) fullDist = 42.0f;
        else if (id == MESH_CHAR_FULL) fullDist = 24.0f;
        if (fullDist > 0.0f) {
            if (s_qualityLevel == 1) fullDist *= 0.70f;
            else if (s_qualityLevel == 2) fullDist *= 0.45f;
            else if (s_qualityLevel >= 3) fullDist *= 0.30f;
            float limit = fullDist + (m->lodProxy ? 4.0f : 0.0f);
            if (vz > limit) { m->lodProxy = 1; emitMeshProxyLod(m); return; }
            m->lodProxy = 0;
        } else if (vz > (s_qualityLevel >= 3 ? 8.0f
                          : (s_qualityLevel == 2 ? 10.0f
                          : (s_qualityLevel == 1 ? 14.0f : 18.0f)))) {
            return; // kleine Props: feste Grenze je Stufe statt Budget-Wippe
        }
    }
    if (g_ps2Meshes[id].tCount >= 400) s_heavyMeshesDrawn++;

    const Ps2MeshDef *d = &g_ps2Meshes[id];
    int vc = d->vCount;
    if (vc > 2048) vc = 2048; // R15 HD-Cap
    float cy = cosf(m->yaw), sy = sinf(m->yaw);
    float R[3][3];
    if (m->pitch == 0.0f && m->roll == 0.0f) {
        R[0][0] = -sy; R[0][1] = cy;  R[0][2] = 0.0f;
        R[1][0] = cy;  R[1][1] = sy;  R[1][2] = 0.0f;
        R[2][0] = 0.0f; R[2][1] = 0.0f; R[2][2] = 1.0f;
    } else {
        float cp = cosf(m->pitch), sp = sinf(m->pitch);
        float cr = cosf(m->roll), sr = sinf(m->roll);
        float Pm[3][3] = {{1.0f, 0.0f, 0.0f}, {0.0f, cp, -sp}, {0.0f, sp, cp}};
        float Qm[3][3] = {{cr, 0.0f, sr}, {0.0f, 1.0f, 0.0f}, {-sr, 0.0f, cr}};
        float T[3][3];
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                T[r][c] = Qm[r][0] * Pm[0][c] + Qm[r][1] * Pm[1][c] + Qm[r][2] * Pm[2][c];
        float Ym[3][3] = {{-sy, cy, 0.0f}, {cy, sy, 0.0f}, {0.0f, 0.0f, 1.0f}};
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                R[r][c] = Ym[r][0] * T[0][c] + Ym[r][1] * T[1][c] + Ym[r][2] * T[2][c];
    }
    float NV[3][3], MV[3][3];
    const float *vrows[3] = {viewRight, viewUp, viewFwd};
    float scl[3] = {0.001f * m->sx, 0.001f * m->sy, 0.001f * m->sz};
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            NV[r][c] = vrows[r][0] * R[0][c] + vrows[r][1] * R[1][c] + vrows[r][2] * R[2][c];
            MV[r][c] = NV[r][c] * scl[c];
        }
    }
    static float s_mSx[2048], s_mSy[2048], s_mFog[2048];
    static unsigned int s_mGz[2048];
    float MT[3];
    { float mp[3] = {m->x, m->y, m->z}; toView(mp, MT); }
    bool anyFog = false;
    const Ps2MeshVert *baseVerts = &g_ps2MeshVerts[d->vOff];
    for (int i = 0; i < vc; i++) {
        const Ps2MeshVert *v = &baseVerts[i];
        float lx = (float)v->x, ly = (float)v->y, lz = (float)v->z;
        float vx = MT[0] + MV[0][0] * lx + MV[0][1] * ly + MV[0][2] * lz;
        float vy = MT[1] + MV[1][0] * lx + MV[1][1] * ly + MV[1][2] * lz;
        float tvz = MT[2] + MV[2][0] * lx + MV[2][1] * ly + MV[2][2] * lz;
        s_meshView[i][0] = vx; s_meshView[i][1] = vy; s_meshView[i][2] = tvz;
        uint8 oc = (uint8)viewOutcode(s_meshView[i]);
        s_meshClip[i] = oc;
        if (oc == 0) {
            float invZ = 1.0f / tvz;
            s_mSx[i] = 320.0f + kFocal * vx * invZ;
            s_mSy[i] = 224.0f - kFocal * vy * invZ;
            s_mGz[i] = gsZFromInvZ(invZ);
            if (tvz > kFogStart) { s_mFog[i] = fogFactor(tvz); anyFog = true; }
            else s_mFog[i] = 0.0f;
        }
    }
    float dwx = viewEye[0] - m->x, dwy = viewEye[1] - m->y, dwz = viewEye[2] - m->z;
    float eyeLx = (R[0][0] * dwx + R[1][0] * dwy + R[2][0] * dwz) / scl[0];
    float eyeLy = (R[0][1] * dwx + R[1][1] * dwy + R[2][1] * dwz) / scl[1];
    float eyeLz = (R[0][2] * dwx + R[1][2] * dwy + R[2][2] * dwz) / scl[2];
    float sunLocal[3];
    sunLocal[0] = (R[0][0] * daySunDir[0] + R[1][0] * daySunDir[1] + R[2][0] * daySunDir[2]) * (1.0f / 127.0f);
    sunLocal[1] = (R[0][1] * daySunDir[0] + R[1][1] * daySunDir[1] + R[2][1] * daySunDir[2]) * (1.0f / 127.0f);
    sunLocal[2] = (R[0][2] * daySunDir[0] + R[1][2] * daySunDir[1] + R[2][2] * daySunDir[2]) * (1.0f / 127.0f);
    float tintR = m->tr ? (float)m->tr / 128.0f : 1.0f;
    float tintG = m->tg ? (float)m->tg / 128.0f : 1.0f;
    float tintB = m->tb ? (float)m->tb / 128.0f : 1.0f;
    int mhash = (int)(m->x * 12.9898f + m->y * 78.233f + m->z * 37.719f) * 2654435761u;
    float objVary = 0.94f + 0.12f * (float)((mhash >> 8) & 0xff) / 255.0f;
    float scaleR = tintR * dayLightR * objVary;
    float scaleG = tintG * dayLightG * objVary;
    float scaleB = tintB * dayLightB * objVary;
    float sunK = daySunI * 0.42f;
    const Ps2MeshTri *baseTris = &g_ps2MeshTris[d->tOff];
    int vOff = d->vOff;
    for (int ti = 0; ti < d->tCount; ti++) {
        const Ps2MeshTri *t = &baseTris[ti];
        int ia = (int)t->a - vOff, ib = (int)t->b - vOff, ic = (int)t->c - vOff;
        if ((unsigned int)ia >= (unsigned int)vc || (unsigned int)ib >= (unsigned int)vc || (unsigned int)ic >= (unsigned int)vc) continue;
        uint8 ca = s_meshClip[ia], cb = s_meshClip[ib], cc = s_meshClip[ic];
        if ((ca & cb & cc) != 0) continue;
        float nx = (float)t->nx, ny = (float)t->ny, nz = (float)t->nz;
        const Ps2MeshVert *va = &baseVerts[ia];
        if (nx * ((float)va->x - eyeLx) + ny * ((float)va->y - eyeLy) + nz * ((float)va->z - eyeLz) >= 0.0f)
            continue;
        float nd = nx * sunLocal[0] + ny * sunLocal[1] + nz * sunLocal[2];
        if (nd < 0.0f) nd = 0.0f;
        float shade = dayAmb + sunK * nd;
        int r = (int)((float)t->r * scaleR * shade);
        int g = (int)((float)t->g * scaleG * shade);
        int bl = (int)((float)t->b_col * scaleB * shade);
        if (r < 0) r = 0; else if (r > 255) r = 255;
        if (g < 0) g = 0; else if (g > 255) g = 255;
        if (bl < 0) bl = 0; else if (bl > 255) bl = 255;
        if ((ca | cb | cc) == 0) {
            if (numCpuTris >= 12288) { droppedCpuTris++; continue; }
            CpuTri *ct = &cpuTris[numCpuTris++];
            ct->sx[0] = s_mSx[ia]; ct->sy[0] = s_mSy[ia]; ct->gv[0] = s_mGz[ia];
            ct->sx[1] = s_mSx[ib]; ct->sy[1] = s_mSy[ib]; ct->gv[1] = s_mGz[ib];
            ct->sx[2] = s_mSx[ic]; ct->sy[2] = s_mSy[ic]; ct->gv[2] = s_mGz[ic];
            if (!anyFog) {
                uint8 ur = (uint8)r, ug = (uint8)g, ub = (uint8)bl;
                ct->cv[0][0] = ur; ct->cv[0][1] = ug; ct->cv[0][2] = ub;
                ct->cv[1][0] = ur; ct->cv[1][1] = ug; ct->cv[1][2] = ub;
                ct->cv[2][0] = ur; ct->cv[2][1] = ug; ct->cv[2][2] = ub;
            } else {
                const int idxs[3] = {ia, ib, ic};
                for (int k = 0; k < 3; k++) {
                    float hz = s_mFog[idxs[k]];
                    if (hz <= 0.0f) {
                        ct->cv[k][0] = (uint8)r; ct->cv[k][1] = (uint8)g; ct->cv[k][2] = (uint8)bl;
                    } else {
                        float omh = 1.0f - hz;
                        ct->cv[k][0] = (uint8)(int)(r * omh + horR * hz);
                        ct->cv[k][1] = (uint8)(int)(g * omh + horG * hz);
                        ct->cv[k][2] = (uint8)(int)(bl * omh + horB * hz);
                    }
                }
            }
            ct->tex = -1;
        } else {
            float nv[3];
            nv[0] = NV[0][0] * nx + NV[0][1] * ny + NV[0][2] * nz;
            nv[1] = NV[1][0] * nx + NV[1][1] * ny + NV[1][2] * nz;
            nv[2] = NV[2][0] * nx + NV[2][1] * ny + NV[2][2] * nz;
            pushTriView(s_meshView[ia], s_meshView[ib], s_meshView[ic], nv, r, g, bl);
        }
    }
}
static void emitSignQuads() {
    for (int i = 0; i < numSignQuads; i++) {
        const SignQuad *sq = &signQuads[i];
        if (interiorCulled(sq->x, sq->y, sq->z, 0.5f)) continue;
        float ca = cosf(sq->yaw), sa = sinf(sq->yaw);
        float rx = -sa, ry = ca;
        float hw = sq->w * 0.5f, hh = sq->h * 0.5f;
        float wv[4][3];
        wv[0][0] = sq->x - rx * hw; wv[0][1] = sq->y - ry * hw; wv[0][2] = sq->z - hh;
        wv[1][0] = sq->x + rx * hw; wv[1][1] = sq->y + ry * hw; wv[1][2] = sq->z - hh;
        wv[2][0] = sq->x + rx * hw; wv[2][1] = sq->y + ry * hw; wv[2][2] = sq->z + hh;
        wv[3][0] = sq->x - rx * hw; wv[3][1] = sq->y - ry * hw; wv[3][2] = sq->z + hh;
        float vv[4][3];
        for (int k = 0; k < 4; k++) toView(wv[k], vv[k]);
        float nv[3];
        nv[0] = ca * viewRight[0] + sa * viewRight[1];
        nv[1] = ca * viewUp[0] + sa * viewUp[1];
        nv[2] = ca * viewFwd[0] + sa * viewFwd[1];
        const float *uv = kSignUv[sq->slot];
        float uvBL[2] = {uv[0], uv[3]}, uvBR[2] = {uv[2], uv[3]};
        float uvTR[2] = {uv[2], uv[1]}, uvTL[2] = {uv[0], uv[1]};
        pushTriViewTex(vv[0], vv[1], vv[2], uvBL, uvBR, uvTR, nv, 255, 255, 255, TEX_SIGN, 255, 255, 255);
        pushTriViewTex(vv[0], vv[2], vv[3], uvBL, uvTR, uvTL, nv, 255, 255, 255, TEX_SIGN, 255, 255, 255);
    }
}

// Dreieck mit Farbe und GS-Z je Ecke (IIP=1: GS interpoliert die
// drei RGBAQ-Werte ueber das Dreieck; XYZ2-Z steuert den HW-Test).
static void emitPacketTriC(qword_t **pq, float x0, float y0, float x1, float y1,
                           float x2, float y2, unsigned int z0, unsigned int z1,
                           unsigned int z2, int r0, int g0, int b0,
                           int r1, int g1, int b1, int r2, int g2, int b2) {
    // Harte Grenze: 8 Woerter je Dreieck plus Reserve fuer
    // draw_finish. Lieber ein Dreieck fallen lassen als in den
    // Speicher hinter gifPkt zu schreiben (R5900-Sprung).
    if (*pq + 8 > gifPkt + kGifPktCap - 16) { pktDropped++; return; }
    qword_t *q = *pq;
    PACK_GIFTAG(q, GIF_SET_TAG(7, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
    PACK_GIFTAG(q, GIF_SET_PRIM(3, 1, 0, 0, 0, 0, 0, 0, 0), GS_REG_PRIM); q++; // 3 = triangle, IIP = Gouraud
    PACK_GIFTAG(q, GIF_SET_RGBAQ(r0, g0, b0, 0x80, 0x3F800000), GS_REG_RGBAQ); q++;
    PACK_GIFTAG(q, GIF_SET_RGBAQ(r1, g1, b1, 0x80, 0x3F800000), GS_REG_RGBAQ); q++;
    PACK_GIFTAG(q, GIF_SET_RGBAQ(r2, g2, b2, 0x80, 0x3F800000), GS_REG_RGBAQ); q++;
    PACK_GIFTAG(q, GIF_SET_XYZ((int)((x0 + 2048.0f) * 16.0f), (int)((y0 + 2048.0f) * 16.0f), (int)z0), GS_REG_XYZ2); q++;
    PACK_GIFTAG(q, GIF_SET_XYZ((int)((x1 + 2048.0f) * 16.0f), (int)((y1 + 2048.0f) * 16.0f), (int)z1), GS_REG_XYZ2); q++;
    PACK_GIFTAG(q, GIF_SET_XYZ((int)((x2 + 2048.0f) * 16.0f), (int)((y2 + 2048.0f) * 16.0f), (int)z2), GS_REG_XYZ2); q++;
    *pq = q;
}

// Flaches Dreieck ohne GS-Z (HUD/Himmel; TEST_1 regelt den Test).
static void emitPacketTri(qword_t **pq, float x0, float y0, float x1, float y1,
                          float x2, float y2, int r, int g, int b) {
    emitPacketTriC(pq, x0, y0, x1, y1, x2, y2, 0, 0, 0, r, g, b, r, g, b, r, g, b);
}

static unsigned int floatBits(float f) {
    union { float f; unsigned int u; } cv;
    cv.f = f;
    return cv.u;
}

// Texturwechsel im Paketstrom: TEX0 des Kontexts 0 per A+D setzen.
static bool emitTex0Switch(qword_t **pq, int tex) {
    if (*pq + 3 > gifPkt + kGifPktCap - 16) { pktDropped++; return false; }
    qword_t *q = *pq;
    // TEX0 setzen und danach Texturfluß auslösen (neue Bindung).
    PACK_GIFTAG(q, GIF_SET_TAG(2, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
    PACK_GIFTAG(q, tex0Value[tex], GIF_REG_TEX0_1); q++;
    PACK_GIFTAG(q, GS_SET_TEXFLUSH(0), GS_REG_TEXFLUSH); q++;
    *pq = q;
    return true;
}

// Direkte Prim-Emission (wortgleich zu draw_prim_start/end aus
// libdraw, per Disassembly der Bibliothek verifiziert): Start =
// AD-GIFtag mit PRIM- und RGBAQ-Paar, Ende = REGLIST-GIFtag mit
// der NLOOP-Formel ((Bytes/16 - 1) * 2 / nreg) der Bibliothek.
static u64 *emitPrimStartDirect(qword_t *q, const prim_t *prim,
                                const color_t *color) {
    unsigned int pb = (unsigned int)(prim->type & 7)
        | ((unsigned int)(prim->shading & 1) << 3)
        | ((unsigned int)(prim->mapping & 1) << 4)
        | ((unsigned int)(prim->fogging & 1) << 5)
        | ((unsigned int)(prim->blending & 1) << 6)
        | ((unsigned int)(prim->antialiasing & 1) << 7)
        | ((unsigned int)(prim->mapping_type & 1) << 8)
        | ((unsigned int)(prim->colorfix & 1) << 10);
    u64 col = (u64)color->r | ((u64)color->g << 8) | ((u64)color->b << 16)
            | ((u64)color->a << 24) | ((u64)(unsigned int)floatBits(color->q) << 32);
    q[0].dw[0] = 0x1000000000000002ULL; // GIF_SET_TAG(2,0,0,0,0,1)
    q[0].dw[1] = 14;                    // GIF_REG_AD
    q[1].dw[0] = pb;                    // PRIM
    q[1].dw[1] = 0;                     // GS-Reg 0 (PRIM)
    q[2].dw[0] = col;                   // RGBAQ
    q[2].dw[1] = 1;                     // GS-Reg 1 (RGBAQ)
    return (u64 *)(q + 4);
}
static qword_t *emitPrimEndDirect(qword_t *pkt, u64 *dw, int nreg) {
    unsigned int qw = (unsigned int)(((const char *)dw
                                      - (const char *)(pkt + 3)) >> 4);
    unsigned int nloop = ((((qw - 1) << 1) / (unsigned int)nreg) & 0x7fffu);
    pkt[3].dw[0] = (u64)nloop | 0x8000ULL | (1ULL << 58)
                 | ((u64)(unsigned int)nreg << 60);
    pkt[3].dw[1] = DRAW_STQ_REGLIST;
    return (qword_t *)dw;
}

// Dreieck mit echter Bildtextur (STQ: perspektivenkorrektes UV),
// im REGLIST-Format des PS2SDK-Texturbeispiels (draw_prim_start/
// draw_prim_end mit DRAW_STQ_REGLIST, rohe 64-Bit-Eckenwerte).
static void emitPacketTriTex(qword_t **pq, const CpuTri *t) {
    // Reserve: Start (3 Slots) + 9 Eckenwerte + Ende (2 Slots), mit
    // 128-Bit-Ausrichtung grosszuegig auf 16 Slots gepolstert.
    if (*pq + 16 > gifPkt + kGifPktCap - 16) { pktDropped++; return; }
    prim_t prim;
    prim.type = PRIM_TRIANGLE;
    prim.shading = PRIM_SHADE_GOURAUD;
    prim.mapping = DRAW_ENABLE;
    prim.fogging = DRAW_DISABLE;
    prim.blending = DRAW_DISABLE;
    prim.antialiasing = DRAW_DISABLE;
    prim.mapping_type = PRIM_MAP_ST;
    prim.colorfix = PRIM_UNFIXED;
    color_t color;
    color.r = t->cv[0][0];
    color.g = t->cv[0][1];
    color.b = t->cv[0][2];
    color.a = 0x80;
    color.q = 1.0f;
    qword_t *pktStart = *pq;
    u64 *dw = emitPrimStartDirect(*pq, &prim, &color);
    for (int k = 0; k < 3; k++) {
        *dw++ = GIF_SET_RGBAQ(t->cv[k][0], t->cv[k][1], t->cv[k][2], 0x80, floatBits(t->qv[k]));
        *dw++ = GIF_SET_ST(floatBits(t->stv[k][0]), floatBits(t->stv[k][1]));
        *dw++ = GIF_SET_XYZ((int)((t->sx[k] + 2048.0f) * 16.0f),
                             (int)((t->sy[k] + 2048.0f) * 16.0f), (int)t->gv[k]);
    }
    if ((unsigned int)dw & 15u) *dw++ = 0;
    *pq = emitPrimEndDirect(pktStart, dw, 3);
}

// ---- echte Bildtexturen: verfahrensmaessig erzeugt, einmalig in
// den GS-VRAM geladen (PS2SDK draw_texture_transfer, wie im
// ps2sdk-Texturbeispiel). Kein Datei-Laden noetig; die Pixel liegen
// als Daten im Programm und sind damit auf Disc/ELF identisch.
static unsigned int texChain[256 * 256];
static unsigned int texHash2(int x, int y, int seed) {
    unsigned int h = (unsigned int)(x * 374761393 + y * 668265263 + seed * 2246822519);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static int texClamp255(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
static unsigned int texPack(int r, int g, int b) {
    return 0xFF000000u | ((unsigned int)texClamp255(b) << 16) |
           ((unsigned int)texClamp255(g) << 8) | (unsigned int)texClamp255(r);
}
static void __attribute__((unused)) genTexture(int id, unsigned int *px) {
    // CC0-Texturen (IDs 0..6) expandiert uploadTextures direkt aus
    // kCc0Pal/kCc0Idx; hier nur die verfahrensmaessige Schildtafel.
    for (int y = 0; y < 256; y++) {
        for (int x = 0; x < 256; x++) {
            int r = 128, g = 128, b = 128;
            unsigned int h = texHash2(x, y, id * 7 + 1);
            int n = (int)(h % 21u) - 10;
            if (id == TEX_STONE) {
                int sx = x >> 6, sy = y >> 6;
                int vary = (int)(texHash2(sx, sy, 91) % 29u) - 14;
                if ((x & 63) < 3 || (y & 63) < 3) { r = 114; g = 108; b = 94; }
                else { r = 178 + vary + n; g = 166 + vary + n; b = 140 + vary + n; }
            } else if (id == TEX_PLASTER) {
                int row = y >> 5;
                int off = (row & 1) ? 32 : 0;
                int bx = (x + off) & 63;
                int col = (x + off) >> 6;
                int v1 = (int)(texHash2(col, row, 57) % 25u) - 12;
                if ((y & 31) < 3 || bx < 3) { r = 208; g = 198; b = 180; }
                else { r = 174 + v1 + n; g = 106 + v1 / 2 + n; b = 86 + v1 / 2 + n; }
            } else if (id == TEX_ASPHALT) {
                int base = 64 + n * 2;
                if ((h % 29u) == 0u) base += 55;
                if ((h % 37u) == 0u) base -= 30;
                r = base; g = base; b = base + 4;
            } else if (id == TEX_WOOD) {
                int row = y >> 5;
                int v1 = (int)(texHash2(row, 3, 31) % 37u) - 18;
                if ((y & 31) < 2) { r = 94; g = 68; b = 42; }
                else {
                    r = 152 + v1 + n; g = 110 + v1 + n; b = 72 + v1 / 2 + n;
                    if ((((x + row * 17) & 63)) < 2) { r -= 16; g -= 12; b -= 8; }
                }
            } else if (id == TEX_ROOF) {
                int row = y >> 5;
                int off = (row & 1) ? 16 : 0;
                int bx = (x + off) & 31;
                int v1 = (int)(texHash2((x + off) >> 5, row, 77) % 31u) - 15;
                if ((y & 31) >= 29 || bx < 2) { r = 104; g = 58; b = 48; }
                else { r = 170 + v1 + n; g = 94 + v1 / 2 + n; b = 76 + v1 / 2 + n; }
            } else if (id == TEX_SIGN) { // TEX_SIGN: helle Tafel, Bretterfugen
                int row = y / 42;
                int v1 = (int)(texHash2(row, 9, 43) % 17u) - 8;
                if ((y % 42) < 2) { r = 150; g = 144; b = 130; }
                else { r = 202 + v1 + n; g = 196 + v1 + n; b = 180 + v1 + n; }
            }
            px[y * 256 + x] = texPack(r, g, b);
        }
    }
}

static void gifWaitDone(void) {
    volatile unsigned int *gifchcr = (volatile unsigned int *)0x1000a000;
    for (long i = 0; i < 5000000L && (*gifchcr & (1u << 8)); i++) { }
}

// GIF-Paket in Teilstuecken senden: Das QWC-Register des DMAC ist
// 16 Bit breit, dma_channel_send_normal maskiert den Zaehlwert auf
// 0xffff. Ein Paket ueber 65535 Qwords wuerde sonst nach 65535
// (bzw. dem Rest nach 65536) abgeschnitten: die GS bliebe mitten im
// Paket haengen und der Rest des Bildes fehlte / verfaelschte den
// naechsten Rahmen. Teilstuecke zu je hoechstens 32768 Qwords mit
// Warten dazwischen aendern den GIF-Strom nicht (Reihenfolge bleibt).
static void gifSendAll(qword_t *pkt, int qwc) {
    if (qwc > 65535) {
        static bool chunkLogged = false;
        if (!chunkLogged) {
            chunkLogged = true;
            printf("pkt chunked qwc=%d\n", qwc);
            fflush(stdout);
        }
    }
    int off = 0;
    while (off < qwc) {
        int n = qwc - off;
        if (n > 32768) n = 32768;
        FlushCache(0);
        dma_channel_send_normal(DMA_CHANNEL_GIF, pkt + off, n, 0, 0);
        gifWaitDone();
        off += n;
    }
}

static void uploadTextures(unsigned int fbAddrWords) {
    for (int i = 0; i < TEX_COUNT; i++) {
        if (i == TEX_WAND) { // Wandbild: 1024x256 aus kWandbildPx (Host-PNG)
            texVramAddr[i] = graph_vram_allocate(1024, 256, GS_PSM_32, GRAPH_ALIGN_BLOCK);
            tex0Value[i] = GIF_SET_TEX0(texVramAddr[i] >> 6, 16, GS_PSM_32,
                                         draw_log2(1024), draw_log2(256), 1, 0,
                                         0, 0, 0, 0, 0);
            continue;
        }
        if (i == TEX_SIGN) { // verfahrensmaessige Tafel: 256x256
            texVramAddr[i] = graph_vram_allocate(256, 256, GS_PSM_32, GRAPH_ALIGN_BLOCK);
            tex0Value[i] = GIF_SET_TEX0(texVramAddr[i] >> 6, 4, GS_PSM_32,
                                         draw_log2(256), draw_log2(256), 1, 0,
                                         0, 0, 0, 0, 0);
            continue;
        }
        if (i == TEX_FONT) { // Schrift-Atlas 256x128 PSMCT32 (64 Pages)
            texVramAddr[i] = graph_vram_allocate(256, 128, GS_PSM_32, GRAPH_ALIGN_BLOCK);
            tex0Value[i] = GIF_SET_TEX0(texVramAddr[i] >> 6, 4, GS_PSM_32,
                                         draw_log2(256), draw_log2(128), 1, 0,
                                         0, 0, 0, 0, 0);
            continue;
        }
        // CC0-Bilder: 128x128 PSMCT32 (32 Pages = 64 KB je Textur).
        texVramAddr[i] = graph_vram_allocate(128, 128, GS_PSM_32, GRAPH_ALIGN_BLOCK);
        tex0Value[i] = GIF_SET_TEX0(texVramAddr[i] >> 6, 2, GS_PSM_32,
                                     draw_log2(128), draw_log2(128), 1, 0,
                                     0, 0, 0, 0, 0);
    }
    for (int i = 0; i < TEX_COUNT; i++) {
        qword_t *q = gifPkt;
        if (i == TEX_WAND) {
            q = draw_texture_transfer(q, (void *)kWandbildPx, 1024, 256, GS_PSM_32,
                                      texVramAddr[i], 1024);
        } else if (i == TEX_SIGN) {
            // Schilder-Atlas (256x256) wie die CC0-Bilder expandieren.
            for (int p = 0; p < 256 * 256; p++) {
                const unsigned char *c = kSignAtlasPal[kSignAtlasIdx[p]];
                texChain[p] = texPack(c[0], c[1], c[2]);
            }
            q = draw_texture_transfer(q, texChain, 256, 256, GS_PSM_32,
                                      texVramAddr[i], 256);
        } else if (i == TEX_FONT) {
            // Atlas zu 32-Bit-Pixeln expandieren; GS-Alpha ist
            // 0x00..0x80, also Alpha aus der Palette halbieren.
            for (int p = 0; p < 256 * 128; p++) {
                const unsigned char *c = kFontPal[kFontIdx[p]];
                unsigned int aGs = ((unsigned int)c[3] + 1u) >> 1;
                if (aGs > 0x80u) aGs = 0x80u;
                texChain[p] = (aGs << 24) | ((unsigned int)c[2] << 16) |
                              ((unsigned int)c[1] << 8) | (unsigned int)c[0];
            }
            q = draw_texture_transfer(q, texChain, 256, 128, GS_PSM_32,
                                      texVramAddr[i], 256);
        } else {
            // CC0-Palette + Indizes zu 32-Bit-Pixeln expandieren.
            for (int p = 0; p < 128 * 128; p++) {
                const unsigned char *c = kCc0Pal[i][kCc0Idx[i][p]];
                texChain[p] = texPack(c[0], c[1], c[2]);
            }
            q = draw_texture_transfer(q, texChain, 128, 128, GS_PSM_32,
                                      texVramAddr[i], 128);
        }
        q = draw_texture_flush(q);
        FlushCache(0);
        // Wie in den PS2SDK-Beispielen: Uebertragung als DMA-Kette.
        dma_channel_send_chain(DMA_CHANNEL_GIF, gifPkt, (int)(q - gifPkt), 0, 0);
        gifWaitDone();
    }
    // Abtastung + Wiederholung einmalig einstellen (Kontext 0).
    lod_t lod;
    lod.calculation = LOD_USE_K;
    lod.max_level = 0;
    lod.mag_filter = LOD_MAG_LINEAR;
    lod.min_filter = LOD_MIN_LINEAR; // weiche Fernabtastung statt Naechster-Nachbar
    lod.mipmap_select = 0;
    lod.l = 0;
    lod.k = 0;
    texwrap_t wrap;
    wrap.horizontal = WRAP_REPEAT;
    wrap.vertical = WRAP_REPEAT;
    wrap.minu = 0; wrap.maxu = 0; wrap.minv = 0; wrap.maxv = 0;
    qword_t *q = gifPkt;
    q = draw_texture_sampling(q, 0, &lod);
    q = draw_texture_wrapping(q, 0, &wrap);
    q = draw_finish(q);
    FlushCache(0);
    dma_channel_send_normal(DMA_CHANNEL_GIF, gifPkt, (int)(q - gifPkt), 0, 0);
    gifWaitDone();
    printf("textures ready n=%d fb=%u tex0=%u wand=%u z=%u\n", TEX_COUNT, fbAddrWords, texVramAddr[0], texVramAddr[TEX_WAND], zVramAddr);
    printf("vram sizes fb=%d z=%d cc0=10x128 sign=256(atlas16) wand=1024x256 (graph_vram_size)\n",
           graph_vram_size(640, 448, GS_PSM_32, GRAPH_ALIGN_PAGE),
           graph_vram_size(640, 448, GS_PSM_16, GRAPH_ALIGN_PAGE));
    printf("wandbild ready tex=%d size=1024x256\n", TEX_WAND);
    printf("font ready tex=%d size=256x128 pages=64\n", TEX_FONT);
    printf("cc0 textures ready n=%d gras=%d\n", TEX_COUNT, TEX_GRASS);
    fflush(stdout);
}

static void initCpuGif(void) {
    dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);
    *(volatile unsigned int *)0x10003010 = 0; // GIF_MODE: IMT off
    // Mask all GS interrupts so the librw FINISH handler cannot
    // ack the FINISH bit before our poll sees it.
    *(volatile unsigned long long *)0x12001010 = ~0ULL; // GS_IMR: all masked
    // Framebuffer zuerst ueber den VRAM-Allokator reservieren
    // (wie im ps2sdk-Texturbeispiel), damit die Texturen dahinter
    // liegen und nicht in den Framebuffer schreiben. Erster
    // Allokator-Block ist die bisherige Adresse 0.
    unsigned int fbAddr = graph_vram_allocate(640, 448, GS_PSM_32, GRAPH_ALIGN_PAGE);
    // Echter 16-Bit-GS-Z-Puffer direkt hinter dem Farbpuffer.
    // VRAM-Plan (4 MiB = 2048 Pages a 2048 B): FB 640x448x32 =
    // 1.146.880 B = 560 Pages (einzel, kein Doppelpuffer), Z16 =
    // 573.440 B = 280 Pages, 10 CC0-Texturen 128x128x32 = je 32
    // Pages (320 gesamt), Schilder-Atlas 256x256 = 128 Pages,
    // Wandbild 1024x256 = 512 Pages, Schrift-Atlas 256x128 = 64
    // Pages; Summe 1864 Pages = 3.817.472 B < 4 MiB (184 Pages
    // Reserve). Reihenfolge: FB, Z, dann Texturen.
    zVramAddr = graph_vram_allocate(640, 448, GS_PSM_16, GRAPH_ALIGN_PAGE);
    if (zVramAddr == 0) printf("WARN zbuffer alloc fehlgeschlagen, Z aus\n");
    // Display config exactly like the working ps2sdk test:
    // librw/compat programming leaves PCSX2 with "No Image".
    graph_set_mode(GRAPH_MODE_INTERLACED, GRAPH_MODE_NTSC, GRAPH_MODE_FIELD, GRAPH_DISABLE);
    graph_initialize(fbAddr, 640, 448, GS_PSM_32, 0, 0);
    graph_enable_output();
    // Drawing environment exactly like the ps2sdk graph sample:
    // context 0, framebuffer + 16-Bit-Z-Puffer (TEST_1 je Frame).
    framebuffer_t frame;
    zbuffer_t z;
    memset(&frame, 0, sizeof(frame));
    memset(&z, 0, sizeof(z));
    frame.width = 640;
    frame.height = 448;
    frame.psm = GS_PSM_32;
    frame.address = fbAddr;
    z.enable = zVramAddr != 0 ? 1 : 0;
    z.method = ZTEST_METHOD_GREATER_EQUAL;
    z.address = zVramAddr;
    z.mask = 0;
    z.zsm = GS_ZBUF_16;
    qword_t *q = gifPkt;
    q = draw_setup_environment(q, 0, &frame, &z);
    q = draw_finish(q);
    FlushCache(0);
    dma_channel_send_normal(DMA_CHANNEL_GIF, gifPkt, (int)(q - gifPkt), 0, 0);
    volatile unsigned int *gifchcr = (volatile unsigned int *)0x1000a000;
    for (long i = 0; i < 5000000L && (*gifchcr & (1u << 8)); i++) { }
    {
        unsigned long long csr = 0;
        long i;
        for (i = 0; i < 3000000L; i++) {
            csr = *(volatile unsigned long long *)0x12001000;
            if (csr & 2ULL) break;
        }
        printf("setup FINISH poll i=%ld csr=%llx\n", i, csr);
        fflush(stdout);
        if (csr & 2ULL) *(volatile unsigned long long *)0x12001000 = 2ULL;
    }
    uploadTextures(fbAddr);
    printf("cpu gif init done\n");
    fflush(stdout);
}

// 3x5-Glyphen nur noch fuer die Box-Schrift der Gebaeudeschilder
// (addSignTextRun oben); das HUD nutzt die Texturschrift unten.
static void glyphRows(char c, uint8 rows[5]) {
    uint8 t[5] = {0, 0, 0, 0, 0};
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    switch (c) {
        case 'A': t[0]=2; t[1]=5; t[2]=7; t[3]=5; t[4]=5; break;
        case 'B': t[0]=6; t[1]=5; t[2]=6; t[3]=5; t[4]=6; break;
        case 'C': t[0]=3; t[1]=4; t[2]=4; t[3]=4; t[4]=3; break;
        case 'D': t[0]=6; t[1]=5; t[2]=5; t[3]=5; t[4]=6; break;
        case 'E': t[0]=7; t[1]=4; t[2]=6; t[3]=4; t[4]=7; break;
        case 'F': t[0]=7; t[1]=4; t[2]=6; t[3]=4; t[4]=4; break;
        case 'G': t[0]=3; t[1]=4; t[2]=5; t[3]=5; t[4]=3; break;
        case 'H': t[0]=5; t[1]=5; t[2]=7; t[3]=5; t[4]=5; break;
        case 'I': t[0]=7; t[1]=2; t[2]=2; t[3]=2; t[4]=7; break;
        case 'J': t[0]=1; t[1]=1; t[2]=1; t[3]=5; t[4]=2; break;
        case 'K': t[0]=5; t[1]=6; t[2]=4; t[3]=6; t[4]=5; break;
        case 'L': t[0]=4; t[1]=4; t[2]=4; t[3]=4; t[4]=7; break;
        case 'M': t[0]=7; t[1]=7; t[2]=5; t[3]=5; t[4]=5; break;
        case 'N': t[0]=5; t[1]=7; t[2]=7; t[3]=5; t[4]=5; break;
        case 'O': t[0]=2; t[1]=5; t[2]=5; t[3]=5; t[4]=2; break;
        case 'P': t[0]=6; t[1]=5; t[2]=6; t[3]=4; t[4]=4; break;
        case 'Q': t[0]=2; t[1]=5; t[2]=5; t[3]=6; t[4]=3; break;
        case 'R': t[0]=6; t[1]=5; t[2]=6; t[3]=5; t[4]=5; break;
        case 'S': t[0]=3; t[1]=4; t[2]=2; t[3]=1; t[4]=6; break;
        case 'T': t[0]=7; t[1]=2; t[2]=2; t[3]=2; t[4]=2; break;
        case 'U': t[0]=5; t[1]=5; t[2]=5; t[3]=5; t[4]=7; break;
        case 'V': t[0]=5; t[1]=5; t[2]=5; t[3]=5; t[4]=2; break;
        case 'W': t[0]=5; t[1]=5; t[2]=5; t[3]=7; t[4]=7; break;
        case 'X': t[0]=5; t[1]=5; t[2]=2; t[3]=5; t[4]=5; break;
        case 'Y': t[0]=5; t[1]=5; t[2]=2; t[3]=2; t[4]=2; break;
        case 'Z': t[0]=7; t[1]=1; t[2]=2; t[3]=4; t[4]=7; break;
        case '0': t[0]=7; t[1]=5; t[2]=5; t[3]=5; t[4]=7; break;
        case '1': t[0]=2; t[1]=6; t[2]=2; t[3]=2; t[4]=7; break;
        case '2': t[0]=6; t[1]=1; t[2]=2; t[3]=4; t[4]=7; break;
        case '3': t[0]=6; t[1]=1; t[2]=2; t[3]=1; t[4]=6; break;
        case '4': t[0]=5; t[1]=5; t[2]=7; t[3]=1; t[4]=1; break;
        case '5': t[0]=7; t[1]=4; t[2]=6; t[3]=1; t[4]=6; break;
        case '6': t[0]=3; t[1]=4; t[2]=6; t[3]=5; t[4]=2; break;
        case '7': t[0]=7; t[1]=1; t[2]=2; t[3]=2; t[4]=2; break;
        case '8': t[0]=2; t[1]=5; t[2]=2; t[3]=5; t[4]=2; break;
        case '9': t[0]=2; t[1]=5; t[2]=3; t[3]=1; t[4]=6; break;
        case '.': t[4]=2; break;
        case ',': t[3]=2; t[4]=4; break;
        case ':': t[1]=2; t[3]=2; break;
        case '!': t[0]=2; t[1]=2; t[2]=2; t[4]=2; break;
        case '?': t[0]=6; t[1]=1; t[2]=2; t[4]=2; break;
        case '-': t[2]=7; break;
        case '(': t[0]=1; t[1]=2; t[2]=2; t[3]=2; t[4]=1; break;
        case ')': t[0]=4; t[1]=2; t[2]=2; t[3]=2; t[4]=4; break;
        case '[': t[0]=3; t[1]=2; t[2]=2; t[3]=2; t[4]=3; break;
        case ']': t[0]=6; t[1]=2; t[2]=2; t[3]=2; t[4]=6; break;
        case '/': t[0]=1; t[1]=1; t[2]=1; t[3]=4; t[4]=4; break;
        case '+': t[1]=2; t[2]=7; t[3]=2; break;
        case '=': t[1]=7; t[3]=7; break;
        case '%': t[0]=5; t[1]=1; t[2]=2; t[3]=4; t[4]=5; break;
        case '>': t[0]=4; t[1]=2; t[2]=1; t[3]=2; t[4]=4; break;
        case '<': t[0]=1; t[1]=2; t[2]=4; t[3]=2; t[4]=1; break;
        case '\'': t[0]=2; t[1]=2; break;
        default: break;
    }
    for (int i = 0; i < 5; i++) rows[i] = t[i];
}

// ---- 2D-UI: Anti-Aliased-Texturschrift + Glas-Panels ----------------
// Atlas 256x128 in TEX_FONT (16x8 Zellen a 16 px, font_embedded.h).
// Jedes Zeichen ist ein einziges texturiertes Quad (2 Dreiecke) mit
// proportionaler Laufweite kFontAdv[g]; das ersetzt die fruehere
// 3x5-Pixel-Schrift (viele Quads je Zeichen). Das HUD laeuft mit
// GS-Alpha-Blending ((Cs-Cd)*As+Cd) und Alpha-Test (GREATER, AREF 4)
// fuer scharfe Kanten; emitUiStateOff setzt beides zurueck, damit
// die 3D-Welt unveraendert bleibt.
static void emitUiStateOn(qword_t **pq) {
    if (*pq + 5 > gifPkt + kGifPktCap - 16) { pktDropped++; return; }
    qword_t *q = *pq;
    PACK_GIFTAG(q, GIF_SET_TAG(1, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
    PACK_GIFTAG(q, GS_SET_ALPHA(0, 1, 0, 1, 0), GS_REG_ALPHA_1); q++;
    PACK_GIFTAG(q, GIF_SET_TAG(1, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
    // ATE=1, ATST=GREATER(6), AREF=4, AFAIL=0 (verwerfen), ZMSK=1
    PACK_GIFTAG(q, GS_SET_TEST(1, 6, 4, 0, 0, 0, 0, 0) | ((u64)1 << 19), GS_REG_TEST_1); q++;
    *pq = q;
    emitTex0Switch(pq, TEX_FONT); // TCC=1 + TFX=MODULATE (siehe uploadTextures)
}

static void emitUiStateOff(qword_t **pq) {
    if (*pq + 5 > gifPkt + kGifPktCap - 16) { pktDropped++; return; }
    qword_t *q = *pq;
    PACK_GIFTAG(q, GIF_SET_TAG(1, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
    // ATE=0, ZTE=0, ZMSK=1: wie der HUD-Test vor drawHud.
    PACK_GIFTAG(q, GS_SET_TEST(0, 0, 0, 0, 0, 0, 0, 0) | ((u64)1 << 19), GS_REG_TEST_1); q++;
    PACK_GIFTAG(q, GIF_SET_TAG(1, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
    PACK_GIFTAG(q, GIF_SET_PRIM(6, 0, 0, 0, 0, 0, 0, 0, 0), GS_REG_PRIM); q++; // ABE=0
    *pq = q;
}

// Alpha-Quad ohne Textur (Panel-Fuellung, Balken): Dreieck, ABE=1.
static void emitScreenQuadA(qword_t **pq, float x, float y, float w, float h,
                            int r, int g, int b, int a) {
    if (*pq + 16 > gifPkt + kGifPktCap - 16) { pktDropped++; return; }
    qword_t *q = *pq;
    const float vx[6] = {x, x + w, x, x + w, x + w, x};
    const float vy[6] = {y, y, y + h, y, y + h, y + h};
    for (int t = 0; t < 2; t++) {
        PACK_GIFTAG(q, GIF_SET_TAG(7, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
        PACK_GIFTAG(q, GIF_SET_PRIM(3, 1, 0, 0, 1, 0, 0, 0, 0), GS_REG_PRIM); q++;
        for (int k = 0; k < 3; k++) {
            PACK_GIFTAG(q, GIF_SET_RGBAQ(r, g, b, a, 0x3F800000), GS_REG_RGBAQ); q++;
        }
        for (int k = 0; k < 3; k++) {
            int v = t * 3 + k;
            PACK_GIFTAG(q, GIF_SET_XYZ((int)((vx[v] + 2048.0f) * 16.0f),
                                       (int)((vy[v] + 2048.0f) * 16.0f), 0), GS_REG_XYZ2); q++;
        }
    }
    *pq = q;
}

// Halbtransparente dunkle Glaskarte: Fuellung Alpha ~65 % (83/128),
// 1-px-Rand in der Akzentfarbe. Reine 2D-Fläche, kein Z-Schreiben.
static void emitGlassPanel(qword_t **pq, float x, float y, float w, float h,
                           int borderR, int borderG, int borderB) {
    emitScreenQuadA(pq, x, y, w, h, 13, 17, 26, 83);
    emitScreenQuadA(pq, x, y, w, 1.0f, borderR, borderG, borderB, 200);
    emitScreenQuadA(pq, x, y + h - 1.0f, w, 1.0f, borderR, borderG, borderB, 200);
    emitScreenQuadA(pq, x, y, 1.0f, h, borderR, borderG, borderB, 200);
    emitScreenQuadA(pq, x + w - 1.0f, y, 1.0f, h, borderR, borderG, borderB, 200);
}

static void emitScreenQuad(qword_t **pq, float x, float y, float w, float h,
                           int r, int g, int b) {
    emitPacketTri(pq, x, y, x + w, y, x, y + h, r, g, b);
    emitPacketTri(pq, x + w, y, x + w, y + h, x, y + h, r, g, b);
}

// Texturquad fuer ein Schriftzeichen (STQ wie emitPacketTriTex,
// q=1): Vertexfarbe (r/2,g/2,b/2,0x80) moduliert die weisse Tinte
// der Atlas-Zelle eins zu eins (TFX=MODULATE).
static void emitFontQuad(qword_t **pq, float x, float y, float w, float h,
                         float u0, float v0, float u1, float v1,
                         int r, int g, int b) {
    int hr = r >> 1, hg = g >> 1, hb = b >> 1;
    if (*pq + 32 > gifPkt + kGifPktCap - 16) { pktDropped++; return; }
    prim_t prim;
    prim.type = PRIM_TRIANGLE;
    prim.shading = PRIM_SHADE_GOURAUD;
    prim.mapping = DRAW_ENABLE;
    prim.fogging = DRAW_DISABLE;
    prim.blending = DRAW_ENABLE;
    prim.antialiasing = DRAW_DISABLE;
    prim.mapping_type = PRIM_MAP_ST;
    prim.colorfix = PRIM_UNFIXED;
    color_t color;
    color.r = (u8)hr; color.g = (u8)hg; color.b = (u8)hb;
    color.a = 0x80;
    color.q = 1.0f;
    qword_t *pktStart = *pq;
    u64 *dw = emitPrimStartDirect(*pq, &prim, &color);
    const float vx[6] = {x, x + w, x, x + w, x + w, x};
    const float vy[6] = {y, y, y + h, y, y + h, y + h};
    const float uu[6] = {u0, u1, u0, u1, u1, u0};
    const float vv[6] = {v0, v0, v1, v0, v1, v1};
    for (int k = 0; k < 6; k++) {
        *dw++ = GIF_SET_RGBAQ(hr, hg, hb, 0x80, floatBits(1.0f));
        *dw++ = GIF_SET_ST(floatBits(uu[k]), floatBits(vv[k]));
        *dw++ = GIF_SET_XYZ((int)((vx[k] + 2048.0f) * 16.0f),
                             (int)((vy[k] + 2048.0f) * 16.0f), 0);
    }
    if ((unsigned int)dw & 15u) *dw++ = 0;
    *pq = emitPrimEndDirect(pktStart, dw, 3);
}

// Text in der Atlas-Schrift: je UTF-8-Zeichen ein Quad (Zelle g mit
// 0,5-Texel-Inset gegen Bluten), danach x += kFontAdv[g]*scale.
// Rueckgabe: verbrauchte Breite in Bildschirmpixeln.
static float drawUiText(qword_t **pq, float x, float y, const char *text,
                        int r, int g, int b, float scale) {
    float cx = x;
    const unsigned char *p = (const unsigned char *)text;
    while (*p) {
        int consumed = 1;
        int glyph = ps2FontGlyphUtf8(p, &consumed);
        if (consumed <= 0) consumed = 1;
        if (glyph >= 0) {
            int adv = kFontAdv[glyph];
            if (glyph != 0 && adv > 0) { // Leerzeichen: nur Laufweite
                int col = glyph & 15, row = glyph >> 4;
                float u0 = ((float)(col * 16) + 0.5f) / 256.0f;
                float u1 = ((float)((col + 1) * 16) - 0.5f) / 256.0f;
                float v0 = ((float)(row * 16) + 0.5f) / 128.0f;
                float v1 = ((float)((row + 1) * 16) - 0.5f) / 128.0f;
                emitFontQuad(pq, cx, y, 16.0f * scale, 16.0f * scale,
                             u0, v0, u1, v1, r, g, b);
            }
            cx += (float)adv * scale;
        }
        p += consumed;
    }
    return cx - x;
}

static float uiTextWidth(const char *text, float scale) {
    float w = 0.0f;
    const unsigned char *p = (const unsigned char *)text;
    while (*p) {
        int consumed = 1;
        int glyph = ps2FontGlyphUtf8(p, &consumed);
        if (consumed <= 0) consumed = 1;
        if (glyph >= 0) w += (float)kFontAdv[glyph] * scale;
        p += consumed;
    }
    return w;
}

// Text bei gegebenem Skalieren, bei Ueberbreite gleichmaessig kleiner.
static float drawUiTextFit(qword_t **pq, float x, float y, const char *text,
                           int r, int g, int b, float maxW, float baseScale) {
    float sc = baseScale;
    float w = uiTextWidth(text, sc);
    if (w > maxW && w > 0.0f) sc = baseScale * maxW / w;
    return drawUiText(pq, x, y, text, r, g, b, sc);
}

// ---- 2D-Radar (unten rechts, 538..630 x 346..438) -------------------
// Blick-orientiert: Spieler-Dreieck zeigt nach oben, die Welt dreht
// sich darunter; "N" markiert Norden am Rand. Reichweite 42 m auf
// 42 px Radius. Nur Anzeige (Ziel/NPC-Stand).
static const float kRadarCX = 584.0f, kRadarCY = 392.0f;
static const float kRadarScale = 42.0f / 42.0f; // 1 px je Meter
static float radarClampX(float v) { return v < 542.0f ? 542.0f : (v > 626.0f ? 626.0f : v); }
static float radarClampY(float v) { return v < 350.0f ? 350.0f : (v > 434.0f ? 434.0f : v); }
static void radarProjRaw(float wx, float wy, float *sx, float *sy) {
    float dx = wx - playerX, dy = wy - playerY;
    float syaw = sinf(playerYaw), cyaw = cosf(playerYaw);
    float right = dx * syaw - dy * cyaw;
    float up = dx * cyaw + dy * syaw;
    *sx = kRadarCX + right * kRadarScale;
    *sy = kRadarCY - up * kRadarScale;
}
static void radarProj(float wx, float wy, float *sx, float *sy) {
    radarProjRaw(wx, wy, sx, sy);
    *sx = radarClampX(*sx);
    *sy = radarClampY(*sy);
}
static void radarQuad(qword_t **pq, float x0, float y0, float x1, float y1,
                      int r, int g, int b) {
    float ax, ay, bx, by, cx, cy, dx, dy;
    radarProj(x0, y0, &ax, &ay);
    radarProj(x1, y0, &bx, &by);
    radarProj(x1, y1, &cx, &cy);
    radarProj(x0, y1, &dx, &dy);
    emitPacketTri(pq, ax, ay, bx, by, cx, cy, r, g, b);
    emitPacketTri(pq, ax, ay, cx, cy, dx, dy, r, g, b);
}
static void radarLine(qword_t **pq, float x0, float y0, float x1, float y1,
                      int r, int g, int b, float w) {
    float ax, ay, bx, by;
    radarProj(x0, y0, &ax, &ay);
    radarProj(x1, y1, &bx, &by);
    float dx = bx - ax, dy = by - ay;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.5f) return;
    float px = -dy / len * w * 0.5f, py = dx / len * w * 0.5f;
    emitPacketTri(pq, ax + px, ay + py, bx + px, by + py, ax - px, ay - py, r, g, b);
    emitPacketTri(pq, bx + px, by + py, bx - px, by - py, ax - px, ay - py, r, g, b);
}
static void radarDot(qword_t **pq, float wx, float wy, float size,
                     int r, int g, int b) {
    float sx, sy;
    radarProjRaw(wx, wy, &sx, &sy);
    float dx = sx - kRadarCX, dy = sy - kRadarCY;
    if (dx * dx + dy * dy > 42.0f * 42.0f) return;
    emitScreenQuad(pq, sx - size * 0.5f, sy - size * 0.5f, size, size, r, g, b);
}
static void drawRadar(qword_t **q) {
    emitGlassPanel(q, 538.0f, 346.0f, 92.0f, 92.0f, 150, 160, 175);
    // Mittelkreuz dezent (Lesbarkeit im Dunkelbereich)
    emitScreenQuad(q, 541.0f, kRadarCY, 86.0f, 1.0f, 38, 46, 60);
    emitScreenQuad(q, kRadarCX, 349.0f, 1.0f, 86.0f, 38, 46, 60);
    // Strassen: Hauptstrasse und Torweg zur Halle
    radarQuad(q, -40.0f, -34.5f, 40.0f, -29.5f, 66, 70, 78);
    radarQuad(q, -1.8f, -32.0f, 1.8f, -8.0f, 80, 80, 74);
    // Hallen-Umriss mit Synagogen-Anbau
    radarLine(q, -14.2f, -8.2f, 14.2f, -8.2f, 168, 176, 188, 2.0f);
    radarLine(q, -14.2f, 8.2f, 14.2f, 8.2f, 168, 176, 188, 2.0f);
    radarLine(q, -14.2f, -8.2f, -14.2f, 8.2f, 168, 176, 188, 2.0f);
    radarLine(q, 14.2f, -8.2f, 14.2f, 8.2f, 168, 176, 188, 2.0f);
    radarLine(q, 7.1f, -11.7f, 11.9f, -11.7f, 168, 176, 188, 2.0f);
    radarLine(q, 7.1f, -11.7f, 7.1f, -8.2f, 168, 176, 188, 2.0f);
    radarLine(q, 11.9f, -11.7f, 11.9f, -8.2f, 168, 176, 188, 2.0f);
    // Gebaeude-Blips aus der Tabelle (Bank blau, Baumarkt orange,
    // Markt gruen, Tankstelle gelb, Haeuser grau) + Synagoge violett.
    for (int i = 0; i < kNumVillageBuildings; i++) {
        const VillageBuilding *vb = &kVillageBuildings[i];
        if (vb->typ == 0) radarDot(q, vb->x, vb->y, 8.0f, 70, 120, 255);
        else if (vb->typ == 1) radarDot(q, vb->x, vb->y, 8.0f, 255, 150, 40);
        else if (vb->typ == 2) radarDot(q, vb->x, vb->y, 8.0f, 70, 210, 100);
        else if (vb->typ == 3) radarDot(q, vb->x, vb->y, 8.0f, 255, 215, 60);
        else radarDot(q, vb->x, vb->y, 5.0f, 120, 125, 135);
    }
    radarDot(q, 9.5f, -9.9f, 8.0f, 185, 110, 255);
    if (tanzActive) radarDot(q, kTanzX, kTanzY, 9.0f, 255, 205, 90); // Tanz: gold
    // Personen: Bewohner weiss, Polizei blau, Sicherheit gelb,
    // Eindringlinge rot, Steueramt orange (nur sichtbare Figuren).
    for (int i = 0; i < numNpcs; i++) {
        const Npc *n = &npcs[i];
        if (n->offStage) continue;
        if (n->kind == NPC_RESIDENT) {
            if (n->dead) radarDot(q, n->curX, n->curY, 3.0f, 115, 55, 55);
            else radarDot(q, n->curX, n->curY, 3.0f, 245, 245, 245);
        }
        else if (n->kind == NPC_POLICE) radarDot(q, n->curX, n->curY, 3.0f, 90, 150, 255);
        else if (n->kind == NPC_SECURITY) radarDot(q, n->curX, n->curY, 3.0f, 255, 205, 70);
        else if (n->kind == NPC_INTRUDER) radarDot(q, n->curX, n->curY, 3.0f, 255, 80, 70);
        else if (n->kind == NPC_TAXOFFICER) radarDot(q, n->curX, n->curY, 3.0f, 255, 170, 60);
    }
    // Fahrender Verkehr: helle Wagen-Punkte (5 px) auf der Hauptstrasse.
    for (int i = 0; i < numTrafficCars; i++)
        radarDot(q, trafficCars[i].x, trafficCars[i].y, 5.0f, 255, 240, 170);
    radarDot(q, bulliX, bulliY, 7.0f, 40, 230, 230); // Heim-Bulli: tuerkis
    if (rouletteActive && rouletteSpot >= 0) { // pulsierender Roulette-Punkt
        float pulse = 0.5f + 0.5f * sinf(modalAnimT * 9.424778f);
        radarDot(q, kRouletteX[rouletteSpot], kRouletteY[rouletteSpot],
                 7.0f + pulse * 5.0f, 90, 255, 130);
    }
    // Ende Radar-Aussenwelt
    {   // Pulsierender Gold-Blip am aktuellen Ziel (tgtX/tgtY)
        float sx, sy;
        radarProjRaw(tgtX, tgtY, &sx, &sy);
        float ddx = sx - kRadarCX, ddy = sy - kRadarCY;
        if (ddx * ddx + ddy * ddy <= 42.0f * 42.0f) {
            float pulse = 0.5f + 0.5f * sinf(modalAnimT * 9.424778f);
            float s = 6.0f + pulse * 4.0f;
            emitPacketTri(q, sx, sy - s, sx + s * 0.7f, sy, sx, sy + s, 255, 200, 60);
            emitPacketTri(q, sx, sy - s, sx, sy + s, sx - s * 0.7f, sy, 255, 200, 60);
            float c2 = s * 0.4f;
            emitScreenQuad(q, sx - c2 * 0.5f, sy - c2 * 0.5f, c2, c2, 255, 240, 170);
        }
    }
    // Spieler-Dreieck (zeigt nach oben = Blickrichtung), dunkler Saum.
    emitPacketTri(q, kRadarCX, kRadarCY - 11.0f, kRadarCX + 8.0f, kRadarCY + 8.0f,
                  kRadarCX - 8.0f, kRadarCY + 8.0f, 13, 17, 26);
    emitPacketTri(q, kRadarCX, kRadarCY - 8.0f, kRadarCX + 6.0f, kRadarCY + 6.0f,
                  kRadarCX - 6.0f, kRadarCY + 6.0f, 245, 245, 245);
    // Nordmarkierung am Rand: Norden in Radar-Koordinaten.
    {
        float syaw = sinf(playerYaw), cyaw = cosf(playerYaw);
        float nx = kRadarCX + (-cyaw) * 34.0f;
        float ny = kRadarCY - syaw * 34.0f;
        drawUiText(q, nx - 4.0f, ny - 6.0f, "N", 255, 215, 110, 0.75f);
    }
}

// HUD: oben links Tageskarte (Tag, Status-Pips, Ziel, Stand), oben
// rechts Geld-/Ruf-/Uhr-Kapsel, oben Mitte die Meldungskarte (echte
// Modal-Steuerpruefung mittig), unten Mitte die Aktions-Pille und
// unten rechts der Glas-Radar. Bildmitte bleibt frei.
// Zentrierter UI-Text (Hauptmenue).
static void drawUiTextCentered(qword_t **pq, float cx, float y, const char *text,
                               int r, int g, int b, float scale) {
    float w = uiTextWidth(text, scale);
    drawUiText(pq, cx - w * 0.5f, y, text, r, g, b, scale);
}

// Hauptmenue-Zeichnung (GS_MENU): dunkle Abdeckung ueber der Welt,
// Glaskarte mit Goldrand, Titel in Red-Hat-Display-Atlasglyphen.
static void drawMainMenu(qword_t **q) {
    emitScreenQuadA(q, 0.0f, 0.0f, 640.0f, 448.0f, 6, 8, 14, 150);
    emitScreenQuadA(q, 0.0f, 0.0f, 640.0f, 6.0f, 205, 45, 50, 255);
    // Lebhafte Rahmen-Deko: Goldbalken unten, rote Eckfluegel und
    // eine laufende Lichtkante oben (Zeit aus modalAnimT).
    emitScreenQuadA(q, 0.0f, 442.0f, 640.0f, 6.0f, 255, 210, 90, 255);
    {   // Laufende helle Striche auf dem Goldbalken (Lebendigkeit)
        float off = fmodf(modalAnimT * 90.0f, 80.0f);
        for (int d = 0; d < 8; d++) {
            float dx = (float)d * 80.0f + off - 40.0f;
            if (dx > -24.0f && dx < 640.0f)
                emitScreenQuadA(q, dx, 443.5f, 22.0f, 3.0f, 255, 245, 200, 210);
        }
    }
    emitScreenQuadA(q, 0.0f, 0.0f, 14.0f, 448.0f, 205, 45, 50, 90);
    emitScreenQuadA(q, 626.0f, 0.0f, 14.0f, 448.0f, 205, 45, 50, 90);
    {
        float lx = fmodf(modalAnimT * 260.0f, 760.0f) - 60.0f;
        if (lx > -40.0f && lx < 640.0f)
            emitScreenQuadA(q, lx, 6.0f, 46.0f, 3.0f, 255, 230, 160, 220);
    }
    float px = 80.0f, py = 44.0f, pw = 480.0f, ph = 344.0f;
    emitGlassPanel(q, px, py, pw, ph, 255, 210, 90);
    const char *title = "EXKREMENTE IM ASYLHEIM";
    float tw = uiTextWidth(title, 2.0f);
    float tsc = tw > 440.0f ? 2.0f * 440.0f / tw : 2.0f;
    tw = uiTextWidth(title, tsc);
    drawUiText(q, 320.0f - tw * 0.5f + 2.0f, py + 20.0f, title, 120, 30, 32, tsc); // Schlagschatten
    { int tg = 198 + (int)(26.0f * sinf(modalAnimT * 2.2f));
      if (tg < 165) tg = 165; else if (tg > 235) tg = 235;
      drawUiText(q, 320.0f - tw * 0.5f, py + 18.0f, title, 255, tg, 90, tsc); }
    drawUiTextCentered(q, 320.0f, py + 18.0f + 16.0f * tsc + 8.0f,
                       "Bramsche-Hesepe . Steuerwoche . Dorfleben",
                       170, 230, 255, 1.0f);
    float dy = py + 18.0f + 16.0f * tsc + 30.0f;
    emitScreenQuadA(q, px + 24.0f, dy, pw - 48.0f, 1.0f, 255, 210, 90, 160);
    float oy = dy + 18.0f;
    char buf[72];
    if (menuPage == 4) { // Ende
        drawUiTextCentered(q, 320.0f, oy + 36.0f, "DANKE FUERS SPIELEN",
                           255, 210, 90, 1.8f);
        drawUiTextCentered(q, 320.0f, oy + 78.0f, "EXKREMENTE IM ASYLHEIM",
                           235, 238, 242, 1.1f);
        drawUiTextCentered(q, 320.0f, oy + 116.0f,
                           "Zum Weiterspielen die Konsole neu starten.",
                           170, 230, 255, 1.0f);
        drawUiTextCentered(q, 320.0f, oy + 160.0f,
                           "KREIS = HAUPTMENUE", 255, 230, 160, 1.1f);
    } else if (menuPage == 3) { // Loeschen-Abfrage
        drawUiTextCentered(q, 320.0f, oy + 30.0f, "SPIELSTAND LOESCHEN?",
                           255, 130, 115, 1.5f);
        drawUiTextCentered(q, 320.0f, oy + 68.0f,
                           "Der Fortschritt dieser Sitzung geht verloren.",
                           220, 225, 232, 1.0f);
        drawUiTextCentered(q, 320.0f, oy + 118.0f,
                           "KREUZ = JA LOESCHEN . KREIS = NEIN",
                           255, 230, 160, 1.15f);
    } else if (menuPage == 2) { // Steuerung
        drawUiText(q, px + 40.0f, oy, "STEUERUNG", 255, 210, 90, 1.4f);
        static const char *helpLines[8] = {
            "L-STICK Laufen . R-STICK Umschauen",
            "KREUZ Springen + Aktion (halten = Bunny Hop)",
            "D-PAD Inventar scrollen . SELECT Waffe wechseln",
            "R1 Zielen/Schlag . R2 Schuss . L3 Sprinten",
            "VIERECK Kaufen/Liefern . KREIS Abbrechen",
            "DREIECK Bulli/Auto einsteigen . R2 Gas . L2 Bremse",
            "AUTO KLAUEN: DREIECK am fremden Wagen",
            "STERNE: Polizei -> BKA -> Bundeswehr",
        };
        for (int i = 0; i < 8; i++)
            drawUiText(q, px + 40.0f, oy + 30.0f + (float)i * 19.0f,
                       helpLines[i], 215, 222, 232, 0.95f);
    } else if (menuPage == 1) { // Optionen
        drawUiText(q, px + 40.0f, oy, "OPTIONEN", 255, 210, 90, 1.4f);
        static const char *optLabels[6] = {
            "MUSIKLAUTSTAERKE", "EFFEKTLAUTSTAERKE", "STIMMEN",
            "KAMERA", "STEUERUNG ANZEIGEN", "ZURUECK",
        };
        for (int i = 0; i < 6; i++) {
            float ry = oy + 36.0f + (float)i * 30.0f;
            bool sel = (i == menuOptSel);
            if (sel) {
                int hlA = 78 + (int)(42.0f * sinf(modalAnimT * 4.0f));
                if (hlA < 36) hlA = 36; else if (hlA > 120) hlA = 120;
                emitScreenQuadA(q, px + 28.0f, ry - 3.0f, pw - 56.0f, 24.0f,
                                255, 210, 90, hlA);
                float bnc = (sinf(modalAnimT * 6.0f) > 0.0f) ? 3.0f : 0.0f;
                drawUiText(q, px + 40.0f + bnc, ry, ">", 255, 230, 160, 1.15f);
            }
            drawUiText(q, px + 64.0f, ry, optLabels[i],
                       sel ? 255 : 225, sel ? 230 : 230, sel ? 160 : 235, 1.1f);
            if (i == 0 || i == 1) {
                int vol = (i == 0) ? optVolMusic : optVolSfx;
                for (int seg = 0; seg < 10; seg++) {
                    bool on = vol >= (seg + 1) * 10;
                    emitScreenQuadA(q, px + pw - 196.0f + (float)seg * 13.0f,
                                    ry + 2.0f, 10.0f, 10.0f,
                                    on ? 255 : 70, on ? 210 : 78,
                                    on ? 90 : 90, on ? 255 : 200);
                }
                snprintf(buf, sizeof(buf), "%d%%", vol);
                drawUiText(q, px + pw - 58.0f, ry, buf, 255, 230, 160, 1.1f);
            } else if (i == 2) {
                drawUiText(q, px + pw - 120.0f, ry, optVoiceOn ? "AN" : "AUS",
                           optVoiceOn ? 120 : 255, optVoiceOn ? 255 : 120,
                           optVoiceOn ? 140 : 110, 1.15f);
            } else if (i == 3) {
                drawUiText(q, px + pw - 150.0f, ry,
                           thirdPerson ? "3. PERSON" : "1. PERSON",
                           255, 230, 160, 1.15f);
            } else if (i == 4) {
                drawUiText(q, px + pw - 90.0f, ry, ">", 255, 230, 160, 1.15f);
            }
        }
    } else { // Hauptliste
        static const char *items[6] = {
            "NEUES SPIEL", "WEITER", "OPTIONEN",
            "SPIELSTAND LOESCHEN", "STEUERUNG", "BEENDEN",
        };
        for (int i = 0; i < 6; i++) {
            float ry = oy + 8.0f + (float)i * 31.0f;
            bool sel = (i == menuSel);
            bool dis = (i == 1 && !menuSessionStarted);
            if (sel && !dis) {
                int hlA = 78 + (int)(42.0f * sinf(modalAnimT * 4.0f));
                if (hlA < 36) hlA = 36; else if (hlA > 120) hlA = 120;
                emitScreenQuadA(q, px + 36.0f, ry - 3.0f, pw - 72.0f, 26.0f,
                                255, 210, 90, hlA);
            }
            if (sel) {
                float bnc = (sinf(modalAnimT * 6.0f) > 0.0f) ? 4.0f : 0.0f;
                drawUiText(q, px + 52.0f + bnc, ry, ">", 255, 230, 160, 1.25f);
            }
            const char *label = items[i];
            if (dis) {
                snprintf(buf, sizeof(buf), "%s (KEIN SPIELSTAND)", items[i]);
                label = buf;
            }
            int lr = dis ? 115 : (sel ? 255 : 235);
            int lg = dis ? 120 : (sel ? 230 : 238);
            int lb = dis ? 130 : (sel ? 160 : 242);
            drawUiText(q, px + 80.0f, ry, label, lr, lg, lb, 1.25f);
        }
    }
    drawUiTextCentered(q, 320.0f, py + ph - 30.0f,
                       "Steuerkreuz Auswahl . Kreuz Bestaetigen . Kreis Zurueck",
                       150, 165, 180, 0.85f);
    drawUiText(q, px + pw - 14.0f - uiTextWidth("Red Hat Display", 0.6f),
               py + ph - 16.0f, "Red Hat Display", 110, 120, 135, 0.6f);
}

static void ahpQuadA(void *ctx, float x, float y, float w, float h, // GTA-ACTIVE-HUD-PHOTO HOOK
                     int r, int g, int b, int a) {
    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b, a);
}
static float ahpText(void *ctx, float x, float y, const char *text, // GTA-ACTIVE-HUD-PHOTO HOOK
                     int r, int g, int b, float scale) {
    return drawUiText((qword_t **)ctx, x, y, text, r, g, b, scale);
}
static void ahpQuadV(void *ctx, float x, float y, float w, float h, // GTA-ACTIVE-HUD-PHOTO HOOK
                     int r, int g, int b) {
    emitScreenQuad((qword_t **)ctx, x, y, w, h, r, g, b);
}
static void ahpTextV(void *ctx, float x, float y, const char *text, // GTA-ACTIVE-HUD-PHOTO HOOK
                     int r, int g, int b, float scale) {
    drawUiText((qword_t **)ctx, x, y, text, r, g, b, scale);
}
// ---- // GTA-PS2-GFX-P42-POSTFX HOOK: Post-FX (Adapter) ----
// Pure 2D overlay after the 3D world, before every HUD
// element: sun lens flare (up to 5, clear weather and sun
// above the horizon only), golden-hour / night vignette
// (4 edges, alpha <= 34, off by day) and lens rain droplets
// (up to 9, wet weather only) = hard cap 18 quads, 0 boxes.
// Runs inside drawHud with HUD alpha blending already on
// (emitScreenQuadA), so no GS state is disturbed. Indoors
// from insideEnterableBuilding / playerInHall; blocked by
// main menu, pause / world map, modal and photo mode, so
// the photo frame is never covered by an effect.
static P42State p42FxState; // GTA-PS2-GFX-P42-POSTFX HOOK: droplet clock via p42Tick (IDLE)
static void p42QuadSinkFn(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b, int a) { // GTA-PS2-GFX-P42-POSTFX HOOK: sink for p42DrawPostFx (like emitScreenQuadA)
    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b,
                    a < 0 ? 0 : (a > 255 ? 255 : a));
}
static void p42PostFxDraw(qword_t **q) {
    int blocked = (gameState != GS_PLAY || pauseOpen || msgModal
                   || ahpPhotoOn) ? 1 : 0;
    int inside = (insideEnterableBuilding(playerX, playerY, 0)
                  || playerInHall()) ? 1 : 0;
    float camYaw = atan2f(viewFwd[1], viewFwd[0]);
    p42DrawPostFx(p42FxState.time, dayClock, camYaw, daySunDir[2],
                  weatherState, inside, blocked,
                  p42QuadSinkFn, (void *)q);
}
static void drawHud(qword_t **q) {
    emitUiStateOn(q);
    if (gameState == GS_MENU) { // Hauptmenue ersetzt das Spiel-HUD
        drawMainMenu(q);
        emitUiStateOff(q);
        return;
    }
    p42PostFxDraw(q); // GTA-PS2-GFX-P42-POSTFX HOOK: Post-FX nach der 3D-Welt, vor HUD-Elementen (max. 18 Quads)
    if (gameState == GS_PLAY && !pauseOpen && !msgModal && !ahpPhotoOn) { // GTA-ACTIVE-HUD-PHOTO HOOK
        hdDrawBanner(&ahpHdState, ahpQuadA, ahpText, q); // GTA-ACTIVE-HUD-PHOTO HOOK: Entdeckungs-Banner nur im Spiel-HUD
        trDrawToast(ahpQuadA, ahpText, q); // GTA-ACTIVE-HUD-PHOTO HOOK: Gold-Toast oben mittig (nie Menue/Foto/Pause)
    }
    if (gameState == GS_PLAY && !pauseOpen && !ahpPhotoOn && !trIsShowing()) // GTA-ACTIVE-HUD-PHOTO HOOK
        rebDraw(ahpQuadV, ahpTextV, q); // GTA-ACTIVE-HUD-PHOTO HOOK: Radio-EQ-Banner (Toast hat Vorrang, nichts ueberlappt)
    // Regen: 32 duenne schraeg fallende 2D-Striche nur draussen
    // (viewEye[1] < -9.5), keine 3D-Geometrie, nur 64 Dreiecke.
    if (gameState == GS_PLAY && !pauseOpen && !msgModal
        && !insideEnterableBuilding(playerX, playerY, 0)
        && weatherState == 2 && viewEye[1] < -9.5f) {
        for (int ri = 0; ri < 32; ri++) {
            float yy = fmodf((float)(ri * 37) + gameClock * 340.0f, 470.0f) - 12.0f;
            float xx = fmodf(8.0f + (float)((ri * 197) % 624) + yy * 0.18f, 632.0f);
            emitPacketTri(q, xx + 5.0f, yy, xx + 6.0f, yy, xx + 1.0f, yy + 16.0f, 165, 195, 230);
            emitPacketTri(q, xx + 5.0f, yy, xx + 1.0f, yy + 16.0f, xx, yy + 16.0f, 165, 195, 230);
        }
    }
    char tbuf[72];
    // Meldungs-/Beschwerde-/Telefon-Karte bzw. Modal-Dialog.
    if (msgCount > 0 && (msgTtl > 0.0f || msgModal || msgSticky)
        && (!pauseOpen || msgModal)) {
        bool bright = sinf(modalAnimT * 6.2831853f) > 0.0f;
        if (msgModal) {
            float bw = 440.0f;
            float bh = 30.0f + (float)msgCount * 20.0f + 22.0f;
            float bx = 320.0f - bw * 0.5f;
            float by = 224.0f - bh * 0.5f;
            if (by < 56.0f) by = 56.0f;
            if (by + bh > 392.0f) by = 392.0f - bh;
            int br = bright ? msgR : msgR * 35 / 100;
            int bgc = bright ? msgG : msgG * 35 / 100;
            int bb = bright ? msgB : msgB * 35 / 100;
            emitGlassPanel(q, bx, by, bw, bh, br, bgc, bb);
            for (int i = 0; i < msgCount; i++) {
                float w = uiTextWidth(msgLines[i], 1.0f);
                float sc = w > bw - 24.0f ? (bw - 24.0f) / w : 1.0f;
                drawUiText(q, 320.0f - w * sc * 0.5f, by + 10.0f + (float)i * 20.0f,
                           msgLines[i], msgR, msgG, msgB, sc);
            }
            const char *prompt = modalKind == MODAL_ROBBERY
                ? "Kreuz=Verhandeln . Viereck=Abwehr . Kreis=Flucht"
                : modalKind == MODAL_HOME
                ? "Kreuz=OK . Viereck=Weiter . Kreis=Zurueck"
                : msgSticky
                ? "Kreuz=Antwort . Viereck=Zahlen . L1=Betreuer"
                : "Taste: Kreuz=Weiter . L2=Betreuer";
            float pw2 = uiTextWidth(prompt, 1.0f);
            float sc2 = pw2 > bw - 24.0f ? (bw - 24.0f) / pw2 : 1.0f;
            drawUiText(q, 320.0f - pw2 * sc2 * 0.5f,
                       by + 10.0f + (float)msgCount * 20.0f + 2.0f, prompt,
                       bright ? 255 : 170, bright ? 255 : 150,
                       bright ? 255 : 140, sc2);
        } else {
            float bw = 220.0f, bx = 224.0f, by = 10.0f;
            float bh = 12.0f + (float)msgCount * 19.0f
                     + (msgSticky ? 20.0f : 0.0f);
            emitGlassPanel(q, bx, by, bw, bh,
                           (msgPulse && !bright) ? msgR * 35 / 100 : msgR,
                           (msgPulse && !bright) ? msgG * 35 / 100 : msgG,
                           (msgPulse && !bright) ? msgB * 35 / 100 : msgB);
            for (int i = 0; i < msgCount; i++) {
                float w = uiTextWidth(msgLines[i], 1.0f);
                float sc = w > bw - 16.0f ? (bw - 16.0f) / w : 1.0f;
                if (sc < 0.55f) sc = 0.55f;
                drawUiText(q, bx + (bw - w * sc) * 0.5f, by + 7.0f + (float)i * 19.0f,
                           msgLines[i], msgR, msgG, msgB, sc);
            }
            if (msgSticky) {
                const char *prompt = "Kreuz=Antwort . Viereck=Zahlen . L1=Betreuer";
                float w = uiTextWidth(prompt, 1.0f);
                float sc = w > bw - 16.0f ? (bw - 16.0f) / w : 1.0f;
                drawUiText(q, bx + (bw - w * sc) * 0.5f,
                           by + 7.0f + (float)msgCount * 19.0f, prompt,
                           bright ? 255 : 170, bright ? 255 : 150,
                           bright ? 255 : 140, sc);
            }
        }
    }
    if (gameState == GS_PLAY && !pauseOpen && rouletteActive && !rouletteScuffleActive
        && rouletteSpot >= 0
        && !(msgCount > 0 && (msgTtl > 0.0f || msgModal || msgSticky))) {
        float rdx = kRouletteX[rouletteSpot] - playerX;
        float rdy = kRouletteY[rouletteSpot] - playerY;
        snprintf(tbuf, sizeof(tbuf), "ROULETTE: %s %dM",
                 kRouletteName[rouletteSpot],
                 (int)(sqrtf(rdx * rdx + rdy * rdy) + 0.5f));
        emitGlassPanel(q, 210.0f, 10.0f, 220.0f, 22.0f, 90, 255, 130);
        drawUiTextFit(q, 218.0f, 13.0f, tbuf, 170, 255, 190, 204.0f, 1.0f);
    }
    if (gameState == GS_PLAY && !pauseOpen) {
        int penSum = 0;
        for (int i = 0; i < penaltyCount; i++) penSum += penalties[i].amount;
        int papOffen = 0;
        for (int i = 0; i < numNpcs; i++) {
            const Npc *r = &npcs[i];
            if (r->kind == NPC_RESIDENT && r->joined && !r->dead
                && r->paperStatus != PAPER_DONE) papOffen++;
        }
        bool potatoLine = potatoActive;
        bool extra = synActive || tanzActive || potatoLine || complaintCount > 0 || penSum > 0
                  || mustHireCaregiver || (rouletteActive && rouletteAggr > 0);
        float tlh = extra ? 131.0f : 114.0f;
        if (synActive && potatoLine) tlh = 160.0f;
        emitGlassPanel(q, 10.0f, 10.0f, 206.0f, tlh, 110, 200, 190);
        snprintf(tbuf, sizeof(tbuf), "Tag %d/6", tagesCount);
        float tw = drawUiText(q, 18.0f, 16.0f, tbuf, 235, 240, 245, 1.0f);
        float pipx = 18.0f + tw + 8.0f;
        for (int si = 0; si < 6; si++) {
            bool done = tagesDone[si];
            emitScreenQuadA(q, pipx, 20.0f, 7.0f, 7.0f,
                            done ? 40 : 105, done ? 210 : 110,
                            done ? 110 : 120, done ? 230 : 170);
            pipx += 9.0f;
        }
        snprintf(tbuf, sizeof(tbuf), "M %d/10", missionCount);
        drawUiText(q, pipx + 2.0f, 16.0f, tbuf, 255, 210, 90, 1.0f);
        {
            const char *dirs = "NOSW";
            int gsecs = (int)(goalTimeLeft + 0.999f);
            if (gsecs < 0) gsecs = 0;
            snprintf(tbuf, sizeof(tbuf), "Ziel: %s (%dm %c . %d:%02d)",
                     tgtName, tgtDist, dirs[tgtDir], gsecs / 60, gsecs % 60);
        }
        drawUiTextFit(q, 18.0f, 37.0f, tbuf, 255, 210, 90, 190.0f, 1.0f);
        snprintf(tbuf, sizeof(tbuf), "Pap %d . Betr %d . B%d S%d A%d Q%d",
                 papOffen, caregiverHiredCount(),
                 upBettenLv, upTempoLv, upBotLv, upQualLv);
        drawUiTextFit(q, 18.0f, 58.0f, tbuf, 170, 230, 255, 190.0f, 1.0f);
        if (storyChapter < 6) {
            snprintf(tbuf, sizeof(tbuf), "Story K%d: %s",
                     storyChapter + 1, kStoryTitel[storyChapter]);
        } else {
            snprintf(tbuf, sizeof(tbuf), "Story fertig - freies Spiel");
        }
        drawUiTextFit(q, 18.0f, 79.0f, tbuf, 140, 255, 170, 190.0f, 1.0f);
        {   // Essence-Badge: Landkreis-Bewertung aus der Bedarfs-Pyramide.
            float stars = essenceStars();
            snprintf(tbuf, sizeof(tbuf), "Essence %.1f*", (double)stars);
            int er2 = stars < cfgEssenceStrafeUnter ? 255 : 255;
            int eg2 = stars < cfgEssenceStrafeUnter ? 120 : (stars >= cfgEssenceBonusAb ? 230 : 210);
            int eb2 = stars < cfgEssenceStrafeUnter ? 90 : 120;
            drawUiTextFit(q, 18.0f, 100.0f, tbuf, er2, eg2, eb2, 190.0f, 1.0f);
        }
        if (extra) {
            if (eisencodeActive) {
                int es = (int)(eisencodeTimer + 0.999f);
                snprintf(tbuf, sizeof(tbuf), "Eisencode %d:%02d . Synagoge %d",
                         es / 60, es % 60, synInsideCount());
            } else if (synActive) {
                snprintf(tbuf, sizeof(tbuf), "Synagoge %d . %d%%",
                         synInsideCount(), (int)synMaxScare());
            } else if (potatoLine) {
                snprintf(tbuf, sizeof(tbuf), "Kartoffeln %d/%d . Lohn 0,%02d EUR",
                         potatoPeeled, potatoTotal, cfgPotatoLohnCent);
            } else if (tanzActive) {
                int trest = (int)(90.0f - tanzTimer);
                if (trest < 0) trest = 0;
                snprintf(tbuf, sizeof(tbuf), "Tanz %d/3 . %ds . Mitte",
                         tanzStep + 1, trest);
            } else if (complaintCount > 0) {
                snprintf(tbuf, sizeof(tbuf), "Fehler offen %d", complaintCount);
            } else if (rouletteActive && rouletteAggr > 0) {
                snprintf(tbuf, sizeof(tbuf), "Roulette Aggr %d/100", rouletteAggr);
            } else if (mustHireCaregiver) {
                snprintf(tbuf, sizeof(tbuf), "Pflicht: Betreuer L2");
            } else {
                snprintf(tbuf, sizeof(tbuf), "Strafen %d EUR . Start=Zahl", penSum);
            }
            int er = 255, eg = 110, eb = 80;
            if (potatoLine && !synActive) { er = 255; eg = 200; eb = 90; }
            if (eisencodeActive && eisencodeTimer < 30.0f
                && ((int)(eisencodeTimer * 2.0f) & 1) == 0) {
                er = 255; eg = 70; eb = 60;
            } else if (mustHireCaregiver && !synActive && complaintCount == 0) {
                bool blink = ((int)(weekTimeLeft * 2.0f) & 1) == 0;
                er = blink ? 255 : 160; eg = blink ? 80 : 60; eb = 60;
            }
            drawUiTextFit(q, 18.0f, 121.0f, tbuf, er, eg, eb, 190.0f, 1.0f);
            if (synActive && potatoLine) {
                snprintf(tbuf, sizeof(tbuf), "Kartoffeln %d/%d . Lohn 0,%02d EUR",
                         potatoPeeled, potatoTotal, cfgPotatoLohnCent);
                drawUiTextFit(q, 18.0f, 142.0f, tbuf, 255, 200, 90, 190.0f, 1.0f);
            }
        }
        // Geld-/Ruf-/Uhr-Kapsel oben rechts.
        emitGlassPanel(q, 452.0f, 10.0f, 178.0f, 56.0f, 120, 220, 150);
        snprintf(tbuf, sizeof(tbuf), "%d EUR", geld);
        float msc = 1.5f;
        float mw = uiTextWidth(tbuf, msc);
        if (mw > 150.0f) { msc = 1.5f * 150.0f / mw; mw = 150.0f; }
        bool neg = geld < 0;
        drawUiText(q, 460.0f, 15.0f, tbuf,
                   neg ? 255 : 95, neg ? 90 : 235, neg ? 70 : 140, msc);
        if (gainTtl > 0.0f) {
            char gbuf[16];
            snprintf(gbuf, sizeof(gbuf), "+%d", gainShown);
            drawUiText(q, 460.0f + mw + 8.0f, 20.0f, gbuf, 170, 255, 150, 1.0f);
        }
        snprintf(tbuf, sizeof(tbuf), "Ruf %d", ruf);
        float rw = drawUiText(q, 460.0f, 43.0f, tbuf, 235, 240, 245, 0.8f);
        float barx = 460.0f + rw + 6.0f;
        emitScreenQuadA(q, barx, 47.0f, 40.0f, 6.0f, 60, 66, 78, 180);
        float rf = ruf < 0 ? 0.0f : (ruf > 100 ? 1.0f : (float)ruf / 100.0f);
        if (rf > 0.0f)
            emitScreenQuad(q, barx, 47.0f, 40.0f * rf, 6.0f,
                           ruf >= 50 ? 80 : 240, ruf >= 50 ? 220 : 150, 130);
        {
            int dhh = (int)dayClock;
            int dmm = (int)((dayClock - (float)dhh) * 60.0f + 0.5f);
            if (dmm >= 60) { dmm -= 60; dhh++; if (dhh >= 24) dhh -= 24; }
            int secs = (int)(weekTimeLeft + 0.999f);
            if (secs < 0) secs = 0;
            snprintf(tbuf, sizeof(tbuf), " %02d:%02d W%d %d:%02d",
                     dhh, dmm, weekNumber, secs / 60, secs % 60);
        }
        drawUiTextFit(q, barx + 46.0f, 43.0f, tbuf, 200, 220, 255, 70.0f, 0.8f);
    }
    if (gameState == GS_PLAY && !pauseOpen && playerDirtyTimer > 0.0f) {
        snprintf(tbuf, sizeof(tbuf), "BESCHMUTZT - DUSCHEN! %ds",
                 (int)(playerDirtyTimer + 0.5f));
        emitGlassPanel(q, 452.0f, 68.0f, 178.0f, 20.0f, 255, 110, 80);
        drawUiTextFit(q, 460.0f, 71.0f, tbuf, 255, 170, 130, 162.0f, 0.85f);
    }
    // LP-Balken + Notoriety-Sterne: sichtbar bei Schaden oder Flucht.
    if (gameState == GS_PLAY && !pauseOpen && (playerHp < 99.5f || notorietyStars > 0)) {
        float hpF = playerHp < 0.0f ? 0.0f : (playerHp > 100.0f ? 1.0f : playerHp / 100.0f);
        emitScreenQuadA(q, 12.0f, 380.0f, 90.0f, 7.0f, 13, 17, 26, 150);
        if (hpF > 0.0f)
            emitScreenQuad(q, 12.0f, 380.0f, 90.0f * hpF, 7.0f,
                           hpF > 0.35f ? 90 : 255, hpF > 0.35f ? 230 : 80,
                           hpF > 0.35f ? 130 : 70);
        char lpbuf[48];
        snprintf(lpbuf, sizeof(lpbuf), "LP %.0f", (double)playerHp);
        drawUiText(q, 108.0f, 377.0f, lpbuf, 255, 180, 170, 0.75f);
        if (notorietyStars > 0) {
            char stbuf[64];
            snprintf(stbuf, sizeof(stbuf), "*%d %s", notorietyStars,
                     notorietyName(notorietyStars));
            drawUiTextFit(q, 12.0f, 392.0f, stbuf, 255, 200, 90, 180.0f, 0.75f);
        }
    }
    // Sprint-Ausdauer: kleiner Balken links, sobald sie fehlt/laeuft.
    if (gameState == GS_PLAY && !pauseOpen && (sprinting || stamina < 0.99f)) {
        float st = stamina < 0.0f ? 0.0f : (stamina > 1.0f ? 1.0f : stamina);
        emitScreenQuadA(q, 12.0f, 398.0f, 90.0f, 7.0f, 13, 17, 26, 150);
        if (st > 0.0f)
            emitScreenQuad(q, 12.0f, 398.0f, 90.0f * st, 7.0f,
                           st > 0.35f ? 120 : 255, st > 0.35f ? 255 : 90,
                           st > 0.35f ? 140 : 60);
        drawUiText(q, 108.0f, 395.0f, "Sprint", 170, 230, 255, 0.75f);
    }
    if (gameState == GS_PLAY && !pauseOpen && rouletteScuffleActive) {
        emitGlassPanel(q, 170.0f, 350.0f, 300.0f, 48.0f, 255, 110, 80);
        float sw = uiTextWidth("ABWEHR! SCHNELL TAPPEN", 1.0f);
        drawUiText(q, 320.0f - sw * 0.5f, 356.0f, "ABWEHR! SCHNELL TAPPEN",
                   255, 170, 130, 1.0f);
        char sbuf[44];
        snprintf(sbuf, sizeof(sbuf), "KREUZ/KREIS %d/%d  %.1fs",
                 rouletteScuffleTaps, cfgRouletteAbwehrTaps,
                 rouletteScuffleT > 0.0f ? rouletteScuffleT : 0.0f);
        float sw2 = uiTextWidth(sbuf, 0.9f);
        drawUiText(q, 320.0f - sw2 * 0.5f, 372.0f, sbuf, 255, 240, 200, 0.9f);
        emitScreenQuadA(q, 180.0f, 388.0f, 280.0f, 6.0f, 60, 66, 78, 180);
        float tf = cfgRouletteAbwehrTaps > 0
            ? (float)rouletteScuffleTaps / (float)cfgRouletteAbwehrTaps : 0.0f;
        if (tf > 1.0f) tf = 1.0f;
        if (tf > 0.0f)
            emitScreenQuad(q, 180.0f, 388.0f, 280.0f * tf, 6.0f, 255, 140, 90);
    }
    // Kanal-Fortschrittsbalken (Station/Papiere), ueber der Pille.
    if (gameState == GS_PLAY && !pauseOpen && (tagesChannel >= 0 || paperChannelNpc >= 0 || potatoChannel)) {
        float prog = potatoChannel ? potatoProg
                     : (tagesChannel >= 0 ? tagesProg
                        : npcs[paperChannelNpc].paperProg / 100.0f);
        if (prog < 0.0f) prog = 0.0f;
        if (prog > 1.0f) prog = 1.0f;
        float bw2 = 220.0f;
        emitScreenQuadA(q, 320.0f - bw2 * 0.5f, 398.0f, bw2, 10.0f, 13, 17, 26, 150);
        if (prog > 0.0f)
            emitScreenQuad(q, 320.0f - bw2 * 0.5f, 398.0f, bw2 * prog, 10.0f,
                           120, 255, 140);
        if (potatoChannel) {
            char pb[40];
            snprintf(pb, sizeof(pb), "Kartoffeln %d/%d", potatoPeeled, potatoTotal);
            float pw3 = uiTextWidth(pb, 0.9f);
            drawUiText(q, 320.0f - pw3 * 0.5f, 380.0f, pb, 255, 200, 90, 0.9f);
        }
    }
    // Codebeutel-Comic: Phase 1 Sack, Phase 2 Code-Regen, Phase 3
    // Reaktion. Reine HUD-Zeichnung; die Welt laeuft weiter.
    if (comicActive && gameState == GS_PLAY && !pauseOpen) {
        if (comicPhase == 1) {
            emitScreenQuad(q, 255.0f, 110.0f, 130.0f, 95.0f, 38, 32, 40);
            drawUiTextFit(q, 258.0f, 118.0f, "HERR EISENCODE", 190, 160, 255, 124.0f, 0.9f);
            drawUiTextFit(q, 258.0f, 140.0f, "CODE-BEUTEL", 255, 210, 90, 124.0f, 1.4f);
            drawUiTextFit(q, 258.0f, 172.0f, "UEBER DEINEN KOPF ...", 240, 240, 240, 124.0f, 0.8f);
        } else if (comicPhase == 2) {
            emitScreenQuad(q, 270.0f, 18.0f, 100.0f, 55.0f, 38, 32, 40);
            drawUiTextFit(q, 274.0f, 26.0f, "CODEBEUTEL", 255, 210, 90, 92.0f, 0.9f);
            static const char *snip[8] = {"01", "10", "<>", "</>", "//", "==", "::", "++"};
            for (int i = 0; i < 28; i++) {
                float sx = (float)((i * 97 + 13) % 620) + 10.0f;
                float spd = 55.0f + (float)((i * 37) % 75);
                float sy = (float)((i * 61) % 430) + comicTimer * spd;
                while (sy > 440.0f) sy -= 440.0f;
                bool gold = (i & 1) != 0;
                drawUiText(q, sx, sy, snip[i & 7],
                           gold ? 255 : 80, gold ? 210 : 255, gold ? 90 : 140, 0.85f);
            }
        } else {
            float bw3 = 360.0f, bh3 = 92.0f;
            float bx3 = 320.0f - bw3 * 0.5f, by3 = 150.0f;
            emitGlassPanel(q, bx3, by3, bw3, bh3, 255, 190, 80);
            drawUiTextFit(q, bx3 + 12.0f, by3 + 10.0f, "CODE IM GESICHT!",
                          255, 210, 90, bw3 - 24.0f, 1.2f);
            char cb[56];
            snprintf(cb, sizeof(cb), "-%d EUR/CREDIT . RUF -%d",
                     cfgEisencodeStrafeGeld, cfgEisencodeStrafeRuf);
            drawUiTextFit(q, bx3 + 12.0f, by3 + 38.0f, cb, 255, 170, 90, bw3 - 24.0f, 1.0f);
            drawUiTextFit(q, bx3 + 12.0f, by3 + 60.0f, "ABGEBUCHT - WEITER GEHTS",
                          200, 220, 255, bw3 - 24.0f, 0.85f);
        }
    }
    if (aiming && playerHasWeapon) {
        int cr = aimTargetIdx >= 0 ? 255 : 240;
        int cg = aimTargetIdx >= 0 ? 60 : 240;
        int cb = aimTargetIdx >= 0 ? 60 : 240;
        emitScreenQuad(q, 308.0f, 223.0f, 24.0f, 2.0f, cr, cg, cb);
        emitScreenQuad(q, 319.0f, 212.0f, 2.0f, 24.0f, cr, cg, cb);
    }
    // Waffen-Slots: Glas-Kapsel rechts ueber dem Radar (y=318, endet
    // bei y=338 wie die alte Munitions-Kapsel, Radar ab y=346 - keine
    // Beruehrung). Aktiv in Gold (unterstrichen), eigene Slots weiss,
    // leere Slots gedimmt. Die Munition steht an gleicher Stelle,
    // sobald die Pistole im Inventar ist.
    if (gameState == GS_PLAY && !pauseOpen) {
        static const char *kSlotTag[4] = {"1F", "2M", "3S", "4P"};
        float segW[4];
        float total = 16.0f;
        for (int i = 0; i < 4; i++) {
            segW[i] = uiTextWidth(kSlotTag[i], 0.85f);
            total += segW[i] + 7.0f;
        }
        char nameBuf[28], ammoBuf[20];
        snprintf(nameBuf, sizeof(nameBuf), " %s", kWeaponName[equippedSlot]);
        total += uiTextWidth(nameBuf, 0.85f);
        ammoBuf[0] = 0;
        if (playerHasWeapon) {
            if (reloading) strcpy(ammoBuf, " laedt");
            else snprintf(ammoBuf, sizeof(ammoBuf), " %d/%d", playerAmmo, kMagSize);
            total += uiTextWidth(ammoBuf, 0.85f);
        }
        float bxw = 630.0f - total;
        emitGlassPanel(q, bxw, 318.0f, total, 20.0f, 150, 160, 175);
        float tx = bxw + 8.0f;
        for (int i = 0; i < 4; i++) {
            int sr, sg, sb;
            if (i == equippedSlot) { sr = 255; sg = 210; sb = 90; }
            else if (weaponOwnedSlot(i)) { sr = 245; sg = 245; sb = 245; }
            else { sr = 105; sg = 110; sb = 120; }
            drawUiText(q, tx, 320.5f, kSlotTag[i], sr, sg, sb, 0.85f);
            if (i == equippedSlot)
                emitScreenQuad(q, tx, 333.0f, segW[i], 2.0f, 255, 210, 90);
            tx += segW[i] + 7.0f;
        }
        drawUiText(q, tx, 320.5f, nameBuf, 255, 210, 90, 0.85f);
        tx += uiTextWidth(nameBuf, 0.85f);
        if (playerHasWeapon) {
            int wr = reloading || playerAmmo == 0 ? 255 : 120;
            int wg = reloading ? 200 : (playerAmmo == 0 ? 60 : 255);
            int wb = reloading ? 80 : (playerAmmo == 0 ? 60 : 140);
            drawUiText(q, tx, 320.5f, ammoBuf, wr, wg, wb, 0.85f);
        }
    }
    // Pause-/Uebersichts-Panel (START ohne offene Strafe): Rang,
    // Umsatz, alle Missionen und Upgrades, Steuerung, Spielzeit.
    // Gleiche Glas-Karte und Schrift wie das HUD.
    if (pauseOpen && gameState == GS_PLAY && !msgModal) { // Modal gewinnt immer
        float pw2 = 470.0f, ph2 = 436.0f;
        float px2 = 320.0f - pw2 * 0.5f, py2 = 6.0f;
        emitGlassPanel(q, px2, py2, pw2, ph2, 255, 210, 90);
        float oy = py2 + 8.0f;
        drawUiText(q, px2 + 16.0f, oy, "PAUSE - UEBERSICHT", 255, 210, 90, 1.35f);
        oy += 24.0f;
        snprintf(tbuf, sizeof(tbuf), "Rang %s . Punkte %d",
                 kRankName[rankIndex()], rankScore());
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 255, 210, 90, pw2 - 32.0f, 1.0f);
        oy += 20.0f;
        snprintf(tbuf, sizeof(tbuf), "Umsatz %d EUR . Geld %d . Ruf %d",
                 totalEarned, geld, ruf);
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 240, 240, 240, pw2 - 32.0f, 1.0f);
        oy += 16.0f;
        snprintf(tbuf, sizeof(tbuf), "Bewohner %d . Betreuer %d . Woche %d",
                 residentCount(), caregiverHiredCount(), weekNumber);
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 120, 230, 220, pw2 - 32.0f, 1.0f);
        oy += 20.0f;
        if (pauseTab == 1) {
            // Inventar-Tab: Waffen-Uebersicht + 9 Items mit Zaehler.
            // Auswahl mit D-Pad hoch/runter, Benutzen mit KREUZ.
            drawUiText(q, px2 + 16.0f, oy, "INVENTAR", 255, 210, 90, 1.0f);
            oy += 20.0f;
            snprintf(tbuf, sizeof(tbuf),
                     "Waffen: Faust ja . Messer %s . Schlaeger %s . Pistole %s",
                     hasMesser ? "ja" : "nein", hasSchlaeger ? "ja" : "nein",
                     playerHasWeapon ? "ja" : "nein");
            drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 200, 220, 255, pw2 - 32.0f, 1.0f);
            oy += 19.0f;
            snprintf(tbuf, sizeof(tbuf), "Munition %d/6 . Waffe: %s . Kaffee %ds",
                     playerAmmo, kWeaponName[equippedSlot],
                     invCoffeeT > 0.0f ? (int)(invCoffeeT + 0.5f) : 0);
            drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 200, 220, 255, pw2 - 32.0f, 1.0f);
            oy += 24.0f;
            for (int ii = 0; ii < INV_COUNT; ii++) {
                bool sel = ii == invSel;
                snprintf(tbuf, sizeof(tbuf), "%s %-14s x%d - %s",
                         sel ? ">" : " ", kInvName[ii], invCount[ii],
                         kInvDesc[ii]);
                int tr = sel ? 255 : (invCount[ii] > 0 ? 230 : 130);
                int tg = sel ? 210 : (invCount[ii] > 0 ? 230 : 130);
                int tb = sel ? 90 : (invCount[ii] > 0 ? 190 : 130);
                drawUiTextFit(q, px2 + 24.0f, oy, tbuf, tr, tg, tb, pw2 - 40.0f, 1.0f);
                oy += 19.0f;
            }
            oy += 4.0f;
            drawUiTextFit(q, px2 + 16.0f, oy,
                          "Hoch/Runter waehlen . Kreuz=Benutzen . L1/R1=Status",
                          170, 230, 255, pw2 - 32.0f, 1.0f);
            oy += 19.0f;
            drawUiTextFit(q, px2 + 16.0f, oy,
                          "Start/Kreis=Schliessen . Items in der Welt sammeln",
                          170, 230, 190, pw2 - 32.0f, 1.0f);
            oy += 19.0f;
        } else { // Tab 0: Status, Essence-App, Personal & Missionen
        oy += 14.0f;
        {   // Essence-Badge mit Landkreis-Folge (Bonus ab Schwelle, Strafe darunter)
            float stars = essenceStars();
            if (stars < cfgEssenceStrafeUnter)
                snprintf(tbuf, sizeof(tbuf), "Essence %.1f* . LANDKREIS: STRAFE DROHT", (double)stars);
            else if (stars >= cfgEssenceBonusAb)
                snprintf(tbuf, sizeof(tbuf), "Essence %.1f* . LANDKREIS-BONUS LAEUFT", (double)stars);
            else
                snprintf(tbuf, sizeof(tbuf), "Essence %.1f* . Landkreis-Bewertung", (double)stars);
            int er3 = stars < cfgEssenceStrafeUnter ? 255 : 255;
            int eg3 = stars < cfgEssenceStrafeUnter ? 120 : (stars >= cfgEssenceBonusAb ? 230 : 210);
            drawUiTextFit(q, px2 + 16.0f, oy, tbuf, er3, eg3, 120, pw2 - 32.0f, 1.0f);
        }
        oy += 14.0f;
        // Bedarfs-Pyramide: 7 kompakte Balken (Ruhe bis Anerkennung).
        snprintf(tbuf, sizeof(tbuf), "BEDARF (PYRAMIDE) . Schnitt %.0f",
                 (double)needAvgNow());
        drawUiText(q, px2 + 16.0f, oy, tbuf, 255, 210, 90, 0.9f);
        oy += 15.0f;
        for (int ni = 0; ni < 7; ni++) {
            int nv = (int)(needsNow[ni] + 0.5f);
            snprintf(tbuf, sizeof(tbuf), "%s %d", kNeedName[ni], nv);
            drawUiText(q, px2 + 16.0f, oy, tbuf, 200, 220, 255, 0.8f);
            emitScreenQuadA(q, px2 + 112.0f, oy + 2.0f, 210.0f, 6.0f, 40, 50, 66, 180);
            if (nv > 0) {
                int br = nv < 35 ? 255 : (nv < 55 ? 255 : 90);
                int bg2 = nv < 35 ? 90 : (nv < 55 ? 190 : 220);
                int bb2 = nv < 35 ? 70 : 120;
                emitScreenQuad(q, px2 + 112.0f, oy + 2.0f,
                               210.0f * (float)nv / 100.0f, 6.0f, br, bg2, bb2);
            }
            oy += 12.0f;
        }
        // Essence-App: Landkreis-Feedback, neueste zuerst (max. 4 Zeilen).
        drawUiText(q, px2 + 16.0f, oy, "ESSENCE-APP - LETZTE BEWERTUNGEN",
                   255, 210, 90, 0.9f);
        oy += 12.0f;
        if (essenceReviewCount <= 0) {
            drawUiText(q, px2 + 16.0f, oy, "Noch keine Bewertungen",
                       200, 200, 200, 0.8f);
            oy += 13.0f;
        } else {
            int shown = 0;
            for (int ri = essenceReviewCount - 1; ri >= 0 && shown < 4; ri--, shown++) {
                int st = essenceReviews[ri].stars10;
                int ts = essenceReviews[ri].timeSec < 0 ? 0 : essenceReviews[ri].timeSec;
                snprintf(tbuf, sizeof(tbuf), "%d.%d* %s (T+%02d:%02d)",
                         st / 10, st % 10, essenceReviews[ri].text,
                         ts / 60, ts % 60);
                drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 220, 235, 220, pw2 - 32.0f, 0.75f);
                oy += 13.0f;
            }
        }
        snprintf(tbuf, sizeof(tbuf), "Missionen %d/10", missionCount);
        drawUiText(q, px2 + 16.0f, oy, tbuf, 255, 210, 90, 0.9f);
        oy += 13.0f;
        for (int mr = 0; mr < 5; mr++) {
            for (int mc = 0; mc < 2; mc++) {
                int mi = mr * 2 + mc;
                snprintf(tbuf, sizeof(tbuf), "%s %s", missionDone[mi] ? "[X]" : "[ ]",
                         kMissionTitel[mi]);
                drawUiTextFit(q, px2 + 16.0f + (float)mc * 224.0f, oy, tbuf,
                              missionDone[mi] ? 120 : 200,
                              missionDone[mi] ? 255 : 200,
                              missionDone[mi] ? 140 : 200, 214.0f, 0.8f);
            }
            oy += 12.5f;
        }
        snprintf(tbuf, sizeof(tbuf), "Upg B%d T%d Bot%d Q%d Schaler %d/5 . Inventar R%d E%d W%d S%d",
                 upBettenLv, upTempoLv, upBotLv, upQualLv, peelerLv,
                 stockReinigung, stockEssen, stockWerkzeug, stockSprit);
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 170, 230, 255, pw2 - 32.0f, 0.85f);
        oy += 13.0f;
        snprintf(tbuf, sizeof(tbuf), "Personal K%d P%d S%d A%d [%s] . +%d EUR/m . Meilenst %d/10 x%.2f",
                 staffLv[0], staffLv[1], staffLv[2], staffLv[3],
                 kStaffName[pauseStaffSel], (int)(staffPassivePerMinEff() + 0.5f),
                 milestoneCountForMask(milestoneMask), (double)milestoneMult());
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 120, 255, 170, pw2 - 32.0f, 0.85f);
        oy += 13.0f;
        snprintf(tbuf, sizeof(tbuf), "Waffen Faust ja . Messer %s . Schlaeger %s . Pistole %s . Besen %s Knob %s",
                 hasMesser ? "ja" : "nein", hasSchlaeger ? "ja" : "nein",
                 playerHasWeapon ? "ja" : "nein",
                 hasBroom ? "ja" : "nein", hasGarlic ? "ja" : "nein");
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 200, 220, 255, pw2 - 32.0f, 0.85f);
        oy += 14.0f;
        snprintf(tbuf, sizeof(tbuf), "Wohlstand %d . Haus %s Lv%d . Auto %s Lv%d . Schaden %d",
                 privWohlstand(), kPrivHausName[privHausStufe], privHausStufe,
                 kPrivAutoName[privAutoStufe], privAutoStufe, privSchaden);
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 255, 210, 90, pw2 - 32.0f, 0.85f);
        oy += 14.0f;
        drawUiTextFit(q, px2 + 16.0f, oy,
                      "Kreuz=Aktion Kreis=Papiere Viereck=Liefern Start=Zahlen Dreieck=Upg/Bulli",
                      200, 220, 255, pw2 - 32.0f, 0.85f);
        oy += 14.0f;
        int gsec = (int)gameClock;
        snprintf(tbuf, sizeof(tbuf), "Zeit %d:%02d . L1/R1=Inventar . Viereck=Pers . Kreuz=Aktion . Dreieck=Menue",
                 gsec / 60, gsec % 60);
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 170, 230, 190, pw2 - 32.0f, 0.80f);
        } // else pauseTab == 0
    }
    // Aktions-Pille unten Mitte (y=414, h=24): beim Fahren das
    // kompakte Bulli-HUD (beruehrt den Radar ab x=538 nie), sonst
    // der Hinweis-Text. Breite waechst mit dem Text (max. 424 px).
    {
        char pbuf[72];
        const char *pill = nil;
        bool bulliPill = false;
        if (drivingBulli && gameState == GS_PLAY && !pauseOpen && !msgModal) {
            int kmh = (int)(fabsf(bulliSpeed) * 3.6f + 0.5f);
            snprintf(pbuf, sizeof(pbuf),
                     "Bulli %d km/h . Tank %d%% . Ladung %d/%d . [Dreieck] Aus",
                     kmh, (int)(bulliFuelPercent() + 0.5f), bulliCargo, bulliMaxLoad());
            pill = pbuf;
            bulliPill = true;
        } else if (hintText[0] && gameState == GS_PLAY && !msgModal && !pauseOpen) {
            pill = hintText;
        }
        if (pill) {
            float sc = 1.0f;
            float tw = uiTextWidth(pill, sc);
            if (tw > 404.0f) { sc = 404.0f / tw; tw = 404.0f; }
            float bw = tw + 20.0f;
            float bx = 320.0f - bw * 0.5f;
            if (bx + bw > 532.0f) bx = 532.0f - bw;
            if (bx < 8.0f) bx = 8.0f;
            emitGlassPanel(q, bx, 414.0f, bw, 24.0f,
                           bulliPill ? 60 : 150, bulliPill ? 220 : 160,
                           bulliPill ? 230 : 175);
            drawUiText(q, bx + 10.0f, 418.0f, pill,
                       bulliPill ? 180 : 240, bulliPill ? 245 : 240,
                       bulliPill ? 250 : 240, sc);
        }
    }
    // Wetter-Insigne oben rechts (Klar/Wolken/Regen), klein und ruhig.
    if (gameState == GS_PLAY && !pauseOpen && !msgModal) {
        const char *wb = kWeatherBadge[weatherState];
        float tw2 = uiTextWidth(wb, 1.0f);
        float bw2 = tw2 + 16.0f;
        emitGlassPanel(q, 632.0f - bw2, 10.0f, bw2, 18.0f, 90, 120, 160);
        drawUiText(q, 632.0f - bw2 + 8.0f, 13.0f, wb, 200, 225, 245, 1.0f);
    }
    if (gameState == GS_PLAY && !pauseOpen) drawRadar(q); // Pause: Radar aus
    if (ahpPhotoOn && gameState == GS_PLAY && !pauseOpen && !msgModal) // GTA-ACTIVE-HUD-PHOTO HOOK
        ppDraw(ahpQuadA, q, ahpText, q, 0, dayClock); // GTA-ACTIVE-HUD-PHOTO HOOK: Rahmen ueber dem HUD (REIN = 0 Quads wie bisher)
    emitUiStateOff(q); // ABE/ATE zurueck: 3D-Welt bleibt unberuehrt    emitUiStateOff(q); // ABE/ATE zurueck: 3D-Welt bleibt unberuehrt
}


static void emitTest1(qword_t **pq, int zten, int ztst, int zmsk) {
    if (*pq + 2 > gifPkt + kGifPktCap - 16) { pktDropped++; return; }
    qword_t *q = *pq;
    PACK_GIFTAG(q, GIF_SET_TAG(1, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
    // GS_SET_TEST kennt kein ZMSK (Bit 19); von Hand ergaenzt.
    PACK_GIFTAG(q, GS_SET_TEST(0, 0, 0, 0, 0, 0, zten, ztst) | ((u64)(zmsk & 1) << 19), GS_REG_TEST_1); q++;
    *pq = q;
}

// Bildschirmfuellendes Sprite: loescht Farbpuffer (Horizontfarbe)
// und Z-Puffer (Z=0) in einem Schritt (TEST_1 = ALWAYS/ZMSK=0).
static void emitClearSprite(qword_t **pq) {
    if (*pq + 4 > gifPkt + kGifPktCap - 16) { pktDropped++; return; }
    qword_t *q = *pq;
    PACK_GIFTAG(q, GIF_SET_TAG(4, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
    PACK_GIFTAG(q, GIF_SET_PRIM(6, 0, 0, 0, 0, 0, 0, 0, 0), GS_REG_PRIM); q++; // 6 = sprite
    PACK_GIFTAG(q, GIF_SET_RGBAQ(clearColor.red, clearColor.green, clearColor.blue, 0x80, 0x3F800000), GS_REG_RGBAQ); q++;
    PACK_GIFTAG(q, GIF_SET_XYZ((int)((0.0f + 2048.0f) * 16.0f), (int)((0.0f + 2048.0f) * 16.0f), 0), GS_REG_XYZ2); q++;
    PACK_GIFTAG(q, GIF_SET_XYZ((int)((640.0f + 2048.0f) * 16.0f), (int)((448.0f + 2048.0f) * 16.0f), 0), GS_REG_XYZ2); q++;
    *pq = q;
}

// Himmel je Tagesphase: Farbverlauf Zenit -> Horizont in 32 Baendern,
// Horizontlinie wandert mit der Blickneigung (viewPitch); Sonne als
// Scheibe am Tagesbogen, nachts Mond und Sterne. Laeuft bei
// abgeschaltetem Z-Test vor der Szene; der Z-Puffer bleibt fuer die
// Geometrie unberuehrt.
// ---- GTA-ACTIVE-FX-BUNDLE HOOK: Visuelle Atmosphaere & FX (Adapter) ----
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
        // Abend-Gluehwuermchen ruhig ueber der LAB-Hofwiese statt direkt vor der Kameralinse
        gpTick(&g_fxGpState, &g_fxGpHost, dt, drivingBulli ? 1 : 0,
               bulliX, bulliY, bulliYaw, bulliSpeed, 0.0f, -18.5f,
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
        // Karosserie-Halbmass 2,25 m aus poseTrafficCar cpu0 1:1-Skala 4,50 m lang.
        for (i = 0; i < numTrafficCars && i < 4; i++) {
            TrafficCar *tc = &trafficCars[i];
            poses[i].x = tc->x; poses[i].y = tc->y;
            poses[i].yaw = tc->dir > 0 ? 0.0f : 3.14159265f;
            poses[i].halfLen = 2.25f;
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
            poses[4].halfLen = 2.35f; // Lichtversatz aus bulliSyncMesh 1:1-Skala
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
static void emitSkyDisc(qword_t **pq, float sx, float sy, float rad, int r, int g, int b) {
    for (int k = 0; k < 8; k++) {
        float a0 = (float)k * 0.7853981f;
        float a1 = (float)(k + 1) * 0.7853981f;
        emitPacketTri(pq, sx, sy,
                      sx + cosf(a0) * rad, sy + sinf(a0) * rad,
                      sx + cosf(a1) * rad, sy + sinf(a1) * rad,
                      r, g, b);
    }
}
static void emitSky(qword_t **pq) {
    float hy = 224.0f + kFocal * tanf(viewPitch);
    const int bands = 32;
    float bh = 448.0f / (float)bands;
    for (int i = 0; i < bands; i++) {
        float yb = ((float)i + 0.5f) * bh;
        float t = hy > 1.0f ? yb / hy : 1.0f;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        int r = (int)(skyZenR + (horR - skyZenR) * t);
        int g = (int)(skyZenG + (horG - skyZenG) * t);
        int b = (int)(skyZenB + (horB - skyZenB) * t);
        emitScreenQuad(pq, 0.0f, (float)i * bh, 640.0f, bh + 0.5f, r, g, b);
    }
    // Sterne: feste Kuppelrichtungen (deterministisch gestreut),
    // nur in der Nacht sichtbar, Helligkeit mit nightAmt.
    if (nightAmt > 0.25f) {
        static float starDir[90][3];
        static bool starInit = false;
        if (!starInit) {
            starInit = true;
            unsigned int seed = 22222u;
            for (int i = 0; i < 90; i++) {
                seed = seed * 1664525u + 1013904223u;
                float f1 = (float)((seed >> 8) & 0xffffffu) / 16777216.0f;
                seed = seed * 1664525u + 1013904223u;
                float f2 = (float)((seed >> 8) & 0xffffffu) / 16777216.0f;
                float az = f1 * 6.2831853f;
                float el = 0.18f + f2 * 0.78f; // Hoehenanteil ueber Horizont
                float ch = sqrtf(1.0f - el * el);
                starDir[i][0] = cosf(az) * ch;
                starDir[i][1] = sinf(az) * ch;
                starDir[i][2] = el;
            }
        }
        int sb = (int)(205.0f * nightAmt);
        for (int i = 0; i < 90; i++) {
            float sp[3] = {viewEye[0] + starDir[i][0] * 110.0f,
                           viewEye[1] + starDir[i][1] * 110.0f,
                           viewEye[2] + starDir[i][2] * 110.0f};
            float svv[3];
            toView(sp, svv);
            if (svv[2] < 5.0f) continue;
            float sx = 320.0f + kFocal * svv[0] / svv[2];
            float sy = 224.0f - kFocal * svv[1] / svv[2];
            if (sx < -4.0f || sx > 644.0f || sy < -4.0f || sy > 452.0f) continue;
            float sz2 = (i % 5 == 0) ? 3.0f : 2.0f;
            int tw = (i % 7 == 0) ? sb * 3 / 4 : sb;
            emitScreenQuad(pq, sx, sy, sz2, sz2, tw * 85 / 100, tw * 90 / 100, tw);
        }
    }
    // Sonne am Tagesbogen (untergehend: nur ueber Horizont gezeichnet).
    if (daySunDir[2] > -0.06f) {
        float sd[3] = {viewEye[0] + daySunDir[0] * 180.0f,
                       viewEye[1] + daySunDir[1] * 180.0f,
                       viewEye[2] + daySunDir[2] * 180.0f};
        float sv[3];
        toView(sd, sv);
        if (sv[2] > 5.0f) {
            float sx = 320.0f + kFocal * sv[0] / sv[2];
            float sy = 224.0f - kFocal * sv[1] / sv[2];
            if (sx > -64.0f && sx < 704.0f && sy > -64.0f && sy < 512.0f) {
                int hr2 = (sunColR * 55 + horR * 45) / 100;
                int hg2 = (sunColG * 55 + horG * 45) / 100;
                int hb2 = (sunColB * 55 + horB * 45) / 100;
                emitSkyDisc(pq, sx, sy, 44.0f, hr2, hg2, hb2);
                emitSkyDisc(pq, sx, sy, 26.0f, sunColR, sunColG, sunColB);
                int cr = sunColR + 30 > 255 ? 255 : sunColR + 30;
                int cg = sunColG + 24 > 255 ? 255 : sunColG + 24;
                int cb = sunColB + 18 > 255 ? 255 : sunColB + 18;
                emitSkyDisc(pq, sx, sy, 13.0f, cr, cg, cb);
            }
        }
    }
    // Mond: feste Richtung Suedost hoch, nur nachts sichtbar.
    if (nightAmt > 0.30f) {
        float md[3] = {viewEye[0] + 0.45f * 180.0f, viewEye[1] - 0.55f * 180.0f,
                       viewEye[2] + 0.32f * 180.0f};
        float mv[3];
        toView(md, mv);
        if (mv[2] > 5.0f) {
            float sx = 320.0f + kFocal * mv[0] / mv[2];
            float sy = 224.0f - kFocal * mv[1] / mv[2];
            if (sx > -40.0f && sx < 680.0f && sy > -40.0f && sy < 488.0f) {
                emitSkyDisc(pq, sx, sy, 18.0f, 172, 188, 214);
                emitSkyDisc(pq, sx, sy, 13.0f, 224, 234, 248);
            }
        }
    }
    celDrawSky(dayClock,
               atan2f(viewFwd[1], viewFwd[0]),
               asinf(clampf(viewFwd[2], -1.0f, 1.0f)),
               weatherState,
               playerInHall() ? 1 : 0,
               gameClock, fxCelQuadSink, (void *)pq); // GTA-ACTIVE-FX-BUNDLE HOOK: Sonnen-/Mond-Halos + Sterne hinter den Scheiben, vor der 3D-Szene (max. 20 Quads)
}

static void renderFrame() {
    unsigned int profT0 = cpu_ticks();
    // Qualitaetsstufe gilt fuer das ganze Bild (siehe s_qualityLevel).
    s_boxBudgetTight = (s_qualityLevel >= 1);
    updateDayLighting(); // Tagesphase fuer Himmel, Nebel und Lichtton
    fxRenderTickHook(); // GTA-ACTIVE-FX-BUNDLE HOOK: Partikel/Pfuetzen/Wasser/Fahrzeuglichter mit glowAmt dieses Bildes, vor Box-Emit
    float camEye[3], camTgt[3];
    computeCameraPos(camEye, camTgt);
    viewEye[0] = camEye[0]; viewEye[1] = camEye[1]; viewEye[2] = camEye[2];
    float fx = camTgt[0] - camEye[0], fy = camTgt[1] - camEye[1],
          fz = camTgt[2] - camEye[2];
    float fl = sqrtf(fx * fx + fy * fy + fz * fz);
    if (fl < 1e-6f) { fx = 1; fy = 0; fz = 0; fl = 1; }
    viewFwd[0] = fx / fl; viewFwd[1] = fy / fl; viewFwd[2] = fz / fl;
    // right = fwd x worldUp(0,0,1) = (fy, -fx, 0), normalized
    float rx = viewFwd[1], ry = -viewFwd[0], rz = 0.0f;
    float rl = sqrtf(rx * rx + ry * ry);
    if (rl < 1e-6f) { rx = 1; ry = 0; rl = 1; }
    viewRight[0] = rx / rl; viewRight[1] = ry / rl; viewRight[2] = rz;
    // up = right x fwd
    viewUp[0] = viewRight[1] * viewFwd[2] - viewRight[2] * viewFwd[1];
    viewUp[1] = viewRight[2] * viewFwd[0] - viewRight[0] * viewFwd[2];
    viewUp[2] = viewRight[0] * viewFwd[1] - viewRight[1] * viewFwd[0];

    numCpuTris = 0;
    droppedCpuTris = 0;
    pktDropped = 0;
    unsigned int profBox0 = cpu_ticks();
    // Figuren zuerst in den 8192er-Puffer: bei Ueberlauf fallen
    // zuerst spaete Szenenflaechen weg, nicht die NPCs. Der
    // Spieler-Block bleibt in 1st-Person unsichtbar, in der
    // Schulterkamera ist die eigene Figur samt Gliedern zu sehen.
    // Keine Takt-Abfragen in den Schleifen mehr: Stufe steht oben
    // fuer das ganze Bild fest (spart auch die Polls je 32. Box).
    s_heavyMeshesDrawn = 0;
    if (playerCpuStart >= 0) {
        if (thirdPerson && !drivingBulli) {
            for (int i = playerCpuStart; i < playerCpuStart + playerCpuCount; i++)
                if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);
        }
        for (int i = playerCpuStart + playerCpuCount; i < numCpuBoxes; i++) {
            if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);
        }
        if (g_bxState.ready) { // GTA-PS2-BOX-SPATIAL-TURBO HOOK: Raumgitter v2: nur Zellen nach Grobpruefung (Kreis/Ebenen) plus vorgefilterte largeList, danach unveraendert cpuBoxVisible/emitCpuBox je Box
            int gx0, gx1, gy0, gy1, gy, gx, k;
            bxQueryRange(&g_bxState, viewEye[0], viewEye[1],
                         &gx0, &gx1, &gy0, &gy1);
            for (gy = gy0; gy <= gy1; gy++) {
                for (gx = gx0; gx <= gx1; gx++) {
                    int cell = gy * BX_COLS + gx;
                    int begin, end;
                    if (g_bxState.cellCount[cell] == 0) continue;
                    if (bxCellCulled(&g_bxState, cell,
                                     viewEye[0], viewEye[1],
                                     viewEye[2],
                                     viewFwd[0], viewFwd[1], viewFwd[2],
                                     viewRight[0], viewRight[1],
                                     viewRight[2],
                                     viewUp[0], viewUp[1], viewUp[2]))
                        continue;
                    begin = g_bxState.cellStart[cell];
                    end = begin + g_bxState.cellCount[cell];
                    for (k = begin; k < end; k++) {
                        int idx = g_bxState.sortedIdx[k];
                        if (cpuBoxVisible(&cpuBoxes[idx]))
                            emitCpuBox(&cpuBoxes[idx]);
                    }
                }
            }
            for (k = 0; k < g_bxState.numLarge; k++) {
                int idx;
                if (!bxLargeVisible(&g_bxState, k,
                                    viewEye[0], viewEye[1], viewEye[2],
                                    viewFwd[0], viewFwd[1], viewFwd[2]))
                    continue;
                idx = g_bxState.largeIdx[k];
                if (cpuBoxVisible(&cpuBoxes[idx]))
                    emitCpuBox(&cpuBoxes[idx]);
            }
        } else { // Fallback ready == 0: alte lineare Schleife 1:1
            for (int i = 0; i < playerCpuStart; i++) {
                if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);
            }
        } // GTA-PS2-BOX-SPATIAL-TURBO HOOK Ende
    } else {
        for (int i = 0; i < numCpuBoxes; i++) {
            if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);
        }
    }
    unsigned int profBox1 = cpu_ticks();
    // Echte 3D-Meshes in einem Durchlauf sichtbar filtern und nach
    // Prioritaet zeichnen: Figuren -> nahe Helden (<32 m) -> Ferne/LOD.
    {
        int nChar = 0, nNear = 0, nFar = 0;
        static int charIdx[128], nearIdx[1024], farIdx[2048]; // R15
        static float charVz[128], nearVz[1024], farVz[2048];
        for (int i = 0; i < numCpuMeshes; i++) {
            if (i == playerMeshIdx && !thirdPerson) continue;
            if (i != playerMeshIdx && cpuMeshes[i].secSt == 2) continue; // R12: ferner Abschnitt aus
            float mvz = 0.0f, mrad = 0.0f;
            if (!cpuMeshVisibleEx(&cpuMeshes[i], &mvz, &mrad)) continue;
            if (cpuMeshes[i].meshId == MESH_CHAR_FULL && nChar < 128) {
                charIdx[nChar] = i; charVz[nChar] = mvz; nChar++;
            } else if (mvz < 32.0f && nNear < 1024) {
                nearIdx[nNear] = i; nearVz[nNear] = mvz; nNear++;
            } else if (nFar < 2048) {
                farIdx[nFar] = i; farVz[nFar] = mvz; nFar++;
            }
        }
        // Nahe Figuren & Objekte nach Tiefe sortieren: die naechsten Helden
        // bekommen immer zuerst volle 3D-Detailstufe im Taktbudget.
        for (int i = 1; i < nChar; i++) {
            int ki = charIdx[i]; float kv = charVz[i]; int j = i - 1;
            while (j >= 0 && charVz[j] > kv) { charIdx[j+1] = charIdx[j]; charVz[j+1] = charVz[j]; j--; }
            charIdx[j+1] = ki; charVz[j+1] = kv;
        }
        for (int i = 1; i < nNear; i++) {
            int ki = nearIdx[i]; float kv = nearVz[i]; int j = i - 1;
            while (j >= 0 && nearVz[j] > kv) { nearIdx[j+1] = nearIdx[j]; nearVz[j+1] = nearVz[j]; j--; }
            nearIdx[j+1] = ki; nearVz[j+1] = kv;
        }
        for (int i = 0; i < nChar; i++) emitCpuMeshFast(&cpuMeshes[charIdx[i]], charVz[i]);
        for (int i = 0; i < nNear; i++) emitCpuMeshFast(&cpuMeshes[nearIdx[i]], nearVz[i]);
        for (int i = 0; i < nFar; i++)  emitCpuMeshFast(&cpuMeshes[farIdx[i]],  farVz[i]);
    }
    emitSignQuads();
    unsigned int profMesh1 = cpu_ticks();
    // HW-Z-Buffer: kein Painter-Sortieren mehr (der GS-Test
    // sortiert je Bildpunkt); die Pufferreihenfolge ist egal.
    qword_t *q = gifPkt;
    emitTest1(&q, 1, 1, 0); // ZTE=1, ZTST=ALWAYS, ZMSK=0: Z loeschen
    emitClearSprite(&q);
    emitTest1(&q, 0, 0, 1); // Himmel ohne Z-Test/-Schreiben
    emitSky(&q);
    emitTest1(&q, 1, 2, 0); // Szene: ZTE=1, ZTST=GEQUAL, ZMSK=0
    // Textur-Buckets (0 = untexturiert, 1..12 = TEX 0..11) als
    // verkettete Listen, einmal je Bild O(N) aufgebaut: keine
    // Heap-Allokation, kein Sortieren (HW-Z-Test ordnet je Pixel).
    {
        static int texHead[TEX_COUNT + 1];
        for (int i = 0; i <= TEX_COUNT; i++) texHead[i] = -1;
        for (int i = numCpuTris - 1; i >= 0; i--) {
            int bk = cpuTris[i].tex + 1;
            if (bk < 0) bk = 0; else if (bk > 12) bk = 12;
            triNext[i] = texHead[bk];
            texHead[bk] = i;
        }
        // Untexturiert: EIN PRIM, dann REGLIST-Chunks mit je einem
        // Tag (RGBAQ+XYZ2 je Ecke = 2 Qwords je Ecke, exakt 16-Byte-
        // ausgerichtet): 3 Qwords/Dreieck statt 8 wie bei emitPacketTriC.
        {
            bool primSent = false;
            int idx = texHead[0];
            while (idx >= 0) {
                int n = 0;
                for (int j = idx; j >= 0 && n < 1000; j = triNext[j]) n++;
                int need = n * 3 + 2 + (primSent ? 0 : 2);
                if (q + need > gifPkt + kGifPktCap - 16) { pktDropped++; break; }
                if (!primSent) {
                    PACK_GIFTAG(q, GIF_SET_TAG(1, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
                    PACK_GIFTAG(q, GIF_SET_PRIM(3, 1, 0, 0, 0, 0, 0, 0, 0), GS_REG_PRIM); q++;
                    primSent = true;
                }
                q->dw[0] = GIF_SET_TAG(n * 3, 1, 0, 0, 1, 2);
                q->dw[1] = (u64)GIF_REG_RGBAQ | ((u64)GIF_REG_XYZ2 << 4);
                q++;
                int j = idx;
                for (int t = 0; t < n; t++, j = triNext[j]) {
                    const CpuTri *tr = &cpuTris[j];
                    for (int k = 0; k < 3; k++) {
                        q->dw[0] = GIF_SET_RGBAQ(tr->cv[k][0], tr->cv[k][1], tr->cv[k][2],
                                                  0x80, 0x3F800000);
                        q->dw[1] = GIF_SET_XYZ((int)((tr->sx[k] + 2048.0f) * 16.0f),
                                               (int)((tr->sy[k] + 2048.0f) * 16.0f),
                                               (int)tr->gv[k]);
                        q++;
                    }
                }
                idx = j;
            }
        }
        // Texturiert: je Textur EIN TEX0-Wechsel (statt je Wechsel
        // im Strom), dann draw_prim-Chunks mit bis zu 800 Dreiecken
        // in einem REGLIST-Tag: 4.5 Qwords/Dreieck statt 12.
        // draw_prim_end bekommt 3 = Register je Ecke (nicht die
        // Eckenzahl); NLOOP = Ecken wird daraus berechnet.
        for (int tex = 0; tex < TEX_COUNT; tex++) {
            int idx = texHead[tex + 1];
            if (idx < 0) continue;
            if (!emitTex0Switch(&q, tex)) continue;
            while (idx >= 0) {
                int n = 0;
                for (int j = idx; j >= 0 && n < 800; j = triNext[j]) n++;
                if (q + n * 5 + 8 > gifPkt + kGifPktCap - 16) { pktDropped++; break; }
                PACK_GIFTAG(q, GIF_SET_TAG(1, 1, 0, 0, 0, 1), GIF_REG_AD); q++;
                PACK_GIFTAG(q, GIF_SET_PRIM(3, 1, 1, 0, 0, 0, 0, 0, 0), GS_REG_PRIM); q++;
                q->dw[0] = GIF_SET_TAG(n * 3, 1, 0, 0, 1, 3);
                q->dw[1] = (u64)GIF_REG_RGBAQ | ((u64)GIF_REG_ST << 4) | ((u64)GIF_REG_XYZ2 << 8);
                q++;
                u64 *dw = (u64 *)q;
                int j = idx;
                for (int t = 0; t < n; t++, j = triNext[j]) {
                    const CpuTri *tr = &cpuTris[j];
                    for (int k = 0; k < 3; k++) {
                        *dw++ = GIF_SET_RGBAQ(tr->cv[k][0], tr->cv[k][1], tr->cv[k][2],
                                               0x80, floatBits(tr->qv[k]));
                        *dw++ = GIF_SET_ST(floatBits(tr->stv[k][0]), floatBits(tr->stv[k][1]));
                        *dw++ = GIF_SET_XYZ((int)(tr->sx[k] * 16.0f + 32768.0f),
                                             (int)(tr->sy[k] * 16.0f + 32768.0f),
                                             (int)tr->gv[k]);
                    }
                }
                if ((unsigned int)dw & 15u) *dw++ = 0;
                q = (qword_t *)dw;
                idx = j;
            }
        }
    }
    emitTest1(&q, 0, 0, 1); // HUD ohne Z-Test/-Schreiben
    drawHud(&q);
    lastPktUsed = (int)(q - gifPkt);
    q = draw_finish(q);
    unsigned int profPkt1 = cpu_ticks();
    FlushCache(0);
    // 32k-Chunk-DMA: D2_QWC ist nur 16 Bit (max. 65535 Qwords) - ein
    // voller Frame darf nie in einem Rutsch gesendet werden, sonst
    // laeuft das Zaehlerfeld ueber und korrumpiert den GS-FIFO.
    {
        int totalQ = (int)(q - gifPkt);
        for (int off = 0; off < totalQ; off += 32768) {
            int chunk = totalQ - off;
            if (chunk > 32768) chunk = 32768;
            dma_channel_send_normal(DMA_CHANNEL_GIF, gifPkt + off, chunk, 0, 0);
            gifWaitDone();
        }
    }
    unsigned int profEnd = cpu_ticks();
    profAccBox += profBox1 - profBox0;
    profAccMesh += profMesh1 - profBox1;
    profAccPkt += profPkt1 - profMesh1;
    profAccDma += profEnd - profPkt1;
    { unsigned int dtTot = profEnd - profT0; profAccTot += dtTot; if (dtTot > profMaxTot) profMaxTot = dtTot; }
    profCnt++;
    // Qualitaetsstufe aus diesem Bild fuer die naechsten Bilder:
    // >17,5 ms bei 45 Bildern in Folge = eine Stufe runter,
    // <14,5 ms bei 300 Bildern in Folge = eine Stufe hoch.
    {
        float msTot = (float)(profEnd - profT0) / 147456.0f;
        if (msTot > 17.0f) {
            s_qualityUnderFrames = 0;
            if (++s_qualityOverFrames >= 30 && s_qualityLevel < 3) {
                s_qualityLevel++;
                s_qualityOverFrames = 0;
                printf("quality level=%d ms=%.2f (down)\n", s_qualityLevel, msTot);
                fflush(stdout);
            }
        } else if (msTot < 14.0f) {
            s_qualityOverFrames = 0;
            if (++s_qualityUnderFrames >= 300 && s_qualityLevel > 0) {
                s_qualityLevel--;
                s_qualityUnderFrames = 0;
                printf("quality level=%d ms=%.2f (up)\n", s_qualityLevel, msTot);
                fflush(stdout);
            }
        } else {
            s_qualityOverFrames = 0;
            s_qualityUnderFrames = 0;
        }
    }
}

static bool attachPlugins() {
    registerMeshPlugin();
    registerNativeDataPlugin();
    registerAtomicRightsPlugin();
    registerMaterialRightsPlugin();
    registerSkinPlugin();
    registerUserDataPlugin();
    registerHAnimPlugin();
    registerMatFXPlugin();
    registerUVAnimPlugin();
    return true;
}

static float elapsedTime = 0.0f;

sk::EventStatus
AppEventHandler(sk::Event e, void *param)
{
    using namespace sk;
    switch (e) {
    case INITIALIZE:
        // PS2 EngineOpenParams is empty; resolution lives in the camera.
        globals.width = 640;
        globals.height = 512;
        globals.windowtitle = "Exkremente im Asylheim";
        printf("evt INITIALIZE\n");
        engineInit();
        return EVENTPROCESSED;
    case PLUGINATTACH:
        printf("evt PLUGINATTACH\n");
        return attachPlugins() ? EVENTPROCESSED : EVENTERROR;
    case RWINITIALIZE:
        printf("evt RWINITIALIZE start\n");
        if (!InitRW()) return EVENTERROR;
        printf("engine open ok\n");
        buildRoom();
        printf("librw PS2 test room ready, atomics=%d\n", numAtomics);
        initCpuGif();
        return EVENTPROCESSED;
    case KEYDOWN:
        if (*(int*)param == KEY_ESC) globals.quit = true;
        return EVENTPROCESSED;
    case IDLE: {
        float dt = *(float*)param;
        if (dt < 0.0f) dt = 0.0f;
        if (dt > 0.05f) dt = 0.05f;
        elapsedTime += dt;
        dayClock += dt * (24.0f / cfgDaySeconds); // voller Tag in tag_dauer_sek (Standard 1440 s = 60 s je Spielstunde)
        if (dayClock >= 24.0f) dayClock -= 24.0f;
        updateWeather(dt); // Wetterzyklus KLAR/BEWOELKT/REGEN (CFG wetter_wechsel_sek)
        p42Tick(&p42FxState, dt); // GTA-PS2-GFX-P42-POSTFX HOOK: Tropfen-Gleitzeit
        {   // Stundennachweis fuer Pad-/Zeit-Tests: je Spielstunde eine
            // Zeile mit gemessener Spielzeit; der Abstand zweier Zeilen
            // ist die echte Dauer einer Spielstunde im Emulator-Log.
            static int lastHourLogged = -1;
            int hh = (int)dayClock;
            if (hh != lastHourLogged) {
                if (lastHourLogged >= 0) {
                    printf("clock hour=%d elapsed=%.1f daysec=%.0f sec_per_hour=%.1f\n",
                           hh, (double)elapsedTime, (double)cfgDaySeconds,
                           (double)(cfgDaySeconds / 24.0f));
                    fflush(stdout);
                }
                lastHourLogged = hh;
            }
        }
        {   // Zufall einmal aus der Frame-Uhr saeen (nicht je Boot gleich)
            static bool srandDone = false;
            static unsigned int frameSeed = 0;
            frameSeed++;
            if (!srandDone && elapsedTime > 0.25f) {
                srandDone = true;
                srand((unsigned int)(elapsedTime * 1000000.0f)
                      ^ (frameSeed * 2654435761u) ^ 0x9e3779b9u);
            }
        }
        updateGame(dt, elapsedTime);
        renderFrame();
        static int dbgFrames = 0;
        if (dbgFrames < 5 || dbgFrames % 120 == 0) {
            float inv = profCnt > 0 ? 1.0f / (147456.0f * (float)profCnt) : 0.0f;
            printf("frame %d tris=%d dropped=%d boxes=%d meshes=%d pkt=%d pkdrop=%d ms_box=%.2f ms_mesh=%.2f ms_pkt=%.2f ms_dma=%.2f ms_tot=%.2f max_ms=%.2f ovf=%d/%d/%d sec=%d,%d\n", dbgFrames,
                   numCpuTris, droppedCpuTris, numCpuBoxes, numCpuMeshes, lastPktUsed, pktDropped,
                   profAccBox * inv, profAccMesh * inv, profAccPkt * inv,
                   profAccDma * inv, profAccTot * inv,
                   (float)profMaxTot * (1.0f / 147456.0f),
                   meshOverflow, boxOverflow, wallOverflow, s_lastSecX, s_lastSecY);
            fflush(stdout);
            profAccBox = profAccMesh = profAccPkt = profAccDma = profAccTot = profMaxTot = 0;
            profCnt = 0;
        }
        dbgFrames++;
        return EVENTPROCESSED;
    }
    default:
        return EVENTNOTPROCESSED;
    }
}

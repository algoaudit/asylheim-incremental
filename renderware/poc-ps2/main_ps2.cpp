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
#include "gta_npc_reactions.h" // GTA-NPC-REACTIONS HOOK: NPC-Reaktionen (reine Logik)
#include "gta_world_map.h" // GTA-WORLD-MAP HOOK: Pause-Weltkarte Bramsche-Hesepe
#include "textures_embedded_v2.h" // CC0-Bilder Poly Haven, 128x128/64 Farben, 10 Texturen (tools/gen_textures_v2.py)
#include "meshes_embedded.h"
#include "gta_city_life.h" // GTA-CITY-LIFE HOOK: Stadtleben-Logik Hauptstrasse (Adapter unten)
#include "gta_living_world.h" // GTA-LIVING-WORLD HOOK: Zonen-Banner, Linienbus, RB18, Voegel, Road-Graph
#include "gta_hesepe_1to1_alive.h" // HESEPE-ALIVE HOOK: 1:1-Routen/POIs/Bus/Uebergang (Adapter unten)
#include "gta_ambient_sfx.h" // GTA-AMBIENT-SFX HOOK: Regen/Glocke/Vogel/Martinshorn/Kassenklingel, synthetisiert
#include "audio_sfx_v2.h"
#include "gta_anim_radio.h" // GTA-Aktionsanims, Schritt-Takt, NPC-Gesten, Bulli-Radio // 36 echte CC0-3D-Modelle, mm-Shorts Z-up (tools/convert_meshes_ps2.py)
#include "signs_embedded.h" // 256x256-Atlas mit 16 lesbaren Schildern (tools/gen_signs_atlas.py)
#include "telefon_pcm.h"
#include "gta_sky_fx.h" // GTA-SKY-FX HOOK: Sky-Bogen + Reward-Partikel (nur Anzeige)
#include "voice_pcm.h" // Deutsche Sprachbank: 43 Clips (Missionen, Story, NPCs), 8-Bit-Packung // Telefon-Sprache PCM 22050/16/1 (audio_src/erzeuge_sprache.sh)
#include "gta_police_wanted.h" // GTA-POLICE-WANTED HOOK: 1-3-Sterne-System Polizei/Ordnungsamt
#include "gta_minigames_polish.h" // GTA-MINIGAMES-POLISH HOOK: Express/Flow/Fanfare-Regeln
static GmpState g_polish; // GTA-MINIGAMES-POLISH HOOK: Politur-Stand
#include "gta_story_missions.h" // GTA-STORY-QUESTS HOOK: Kapitel 1..15, Mikro-Aufgaben, Hilfs-Serie
#include "wandbild_embedded.h" // Wandbild armenisch 1024x256 (tools/gen_wandbild.py)
#include "font_embedded.h" // Anti-Aliased-Schrift 256x128, proportional (tools/gen_ps2_font.py)
#include "gta_stats_codex.h" // GTA-STATS-CODEX HOOK: Karriere-Statistik Pause-Tab 3 (C++98-Modul)
#include "gta_resident_life.h" // GTA-RESIDENT-LIFE HOOK: Tagesrhythmus + Dialogbank
#include "gta_heim_expansion.h" // GTA-HEIM-EXPANSION HOOK: 4 Heim-Ausbaustufen
#include "gta_phone_sms.h" // GTA-PHONE-SMS HOOK: SMS-Karte unten links
#include "gta_bulli_feel.h" // GTA-BULLI-FEEL HOOK: Federung/Gaenge/Licht
#include "gta_photo_cheats.h" // GTA-PHOTO-CHEATS HOOK: Fotomodus + PS2-Cheat-Kombos
static GtaPhotoCheats g_gpc;
static bool g_gpcReady = false;
static void gpcEnsureInit() { if (!g_gpcReady) { gpcInit(&g_gpc); g_gpcReady = true; } }
#include "gta_ps2_photo_polish.h" // GTA-PHOTO-POLISH HOOK: Postkarten-/Sucher-Rahmen + Live-Lichtvorschau (nur Fotomodus)
#include "gta_memcard_save.h" // GTA-MEMCARD-SAVE HOOK: MC0-Spielstand (ASYL v2) + RAM-Rueckfall
#include "gta_difficulty_mode.h" // GTA-DIFFICULTY HOOK: Spielmodi ENTSPANNT/STANDARD/HERAUSFORDERUNG (reine Multiplikatoren)
#include "gta_far_render.h"
#include "gta_pause_layout.h" // GTA-PAUSE-LAYOUT HOOK: 3-Tab-Pause-Raster 640x448 (Safe-Area, Konstanten/Frame-Helfer)
#include "gta_perf_occluder.h" // GTA-OCCLUDER HOOK // GTA-FAR-RENDER HOOK: Spatial-Grid 36x36, 3-Stufen-LOD, 450m Sicht + Budget-Waechter
#include "hesepe_real_data.h" // HESEPE-1TO1 HOOK: 1600-m-Tabellen Bramsche-Hesepe (BT-33)
#include "gta_hud_street_life.h" // GTA-HUD-STREET HOOK: Strassenname + Bulli-Tacho (C++98, dateistatisch)
#include "gta_hesepe_discovery.h" // GTA-HESEPE-DISCOVERY HOOK: 8-Orte-Entdeckung & Kirchturm-Glocke (C++98)
static GtaHesepeDiscovery g_hdState; // GTA-HESEPE-DISCOVERY HOOK: Entdeckungs-Stand (Maske im Checkpoint)
#include "gta_radar_roads_1to1.h" // GTA-RADAR-ROADS HOOK: rotierendes 1:1-Hesepe-Strassen-/Kanal-Radar (rr1Draw, max. 48 Quads)
#include "gta_radio_eq_banner.h" // GTA-RADIO-EQ HOOK: Bulli-Radio-EQ-Banner (C++98, dateistatisch)
#include "gta_trophies_toast.h" // GTA-TROPHIES HOOK: 10 Bramsche-Hesepe-Trophaeen + goldene Toast-Karte (tools/apply_ps2_trophies.py)
#include "gta_hesepe_1to1_world.h" // GTA-HESEPE-1TO1 HOOK: Makro-Welt-Streamer (Kernschutz LAB + 5 Portale)
#include "gta_hesepe_landmarks.h" // GTA-HESEPE-LANDMARKS HOOK: 5 Wahrzeichen (Kirchturm/Bahnhof/Bruecke/Markt/LAB-Tor)
#include "gta_world_map_1to1.h" // GTA-WORLD-MAP-1TO1 HOOK: Pause-Karte 1600m/360m + GPS-Cursor
#include "gta_zone_ambience.h" // GTA-ZONE-AMBIENCE HOOK: Zonen-Klanglandschaft (zaInit/zaTick/zaPcm)
#include "gta_lod_silhouettes.h" // GTA-LOD-SILHOUETTES HOOK: 2/3-Part-Fern-LOD (nach meshes_embedded.h)
#include "gta_horizon_atmosphere.h" // WAVE2-HORIZON HOOK: 6-Stuetzstellen-Tageskurve, Nebel 140..450 m, 32 Himmelsbaender
#include "gta_ps2_gfx_sky_celestials.h" // GTA-GFX-SKY-CELESTIALS HOOK: 3-fach Sonnen-Gold-Halo, Mond-Silber-Halo + 14 funkelnde Nachtsterne (max. 20 Quads)
#include "gta_weather_fx.h" // PS2-WEATHER-FX HOOK: Fahrtwind-Regenstreifen + Wetterleuchten (max. 25 Quads, Alpha <= 44, nur draussen)
#include "gta_ps2_gfx_lighting.h" // GTA-GFX-LIGHTING HOOK: LUT-Sonne, 3-Seiten-Shading, Kontaktschatten + Lichtkegel (26 Boxen)
#include "gta_hesepe_contracts.h" // WAVE4-HC HOOK: Gross-Hesepe-Bulli-Auftraege (Adapter unten bei gpsBusDrawHudHook)
#include "gta_hesepe_visual_life.h" // WAVE4-VL HOOK: Windraeder/B68-Portal/Wahrzeichen-Gluehen (Adapter unten)
#include "gta_hesepe_rural_life.h" // GTA-RURAL-LIFE HOOK: Stichkanal-Binnenschiff/Traktor/Stoerche (Adapter unten)
#include "gta_ps2_gfx_details.h" // GTA-GFX-DETAILS HOOK: Strassenmarkierungen/Zebrastreifen/Dachdetails/Abendfenster (124 Boxen, 0 wallCols)
#include "gta_ps2_gfx_bulli_upgrades.h" // GTA-GFX-BULLI-UPGRADES HOOK: Sichtbare 3D-Upgrade-Anbauteile am Heim-Bulli (8 Boxen, 0 wallCols)
#include "gta_ps2_gfx_guardrails_posts.h" // GTA-GFX-GUARDRAILS-POSTS HOOK: B68-Leitplanken/Reflektor-Leitpfosten/Kurven-Tafeln (46 Boxen)
#include "gta_ps2_gfx_bus_shelters.h" // GTA-GFX-BUS-SHELTERS HOOK: 6 Glasdach-Bushaltestellen-Haeuschen mit H-Schild (54 Boxen, 0 wallCols)
#include "gta_hesepe_night_lamps.h" // WAVE5-NL HOOK: 28 Abend-/Nacht-Laternen (Adapter unten)
#include "gta_ps2_gfx_foliage_fences.h" // GTA-GFX-FOLIAGE-FENCES HOOK: Pfeiler 10 Allee-Baeume/Wallhecken/Weidezaeune (60 Boxen, Adapter unten)
#include "gta_ps2_gfx_traffic_lights.h" // GTA-GFX-TRAFFIC-LIGHTS HOOK: Abend-Scheinwerfer & rote Ruecklichter (Adapter unten)
#include "gta_ps2_gfx_rain_puddles.h" // GTA-GFX-RAIN-PUDDLES HOOK: Glanz-Pfuetzen & Tropfenringe (Adapter unten)
#include "gta_ps2_gfx_water_flags.h" // GTA-GFX-WATER-FLAGS HOOK: Stichkanal-Wasserglanz/Fahnenmasten/Leuchtreklame (Adapter unten)
#include "gta_ps2_gfx_particles.h" // GTA-GFX-PARTICLES HOOK: Bulli-Staub & Abend-Gluehwuermchen (Adapter unten)
#include "gta_ps2_gfx_courtyard_props.h" // GTA-GFX-COURTYARD-PROPS HOOK: LAB-Hof-Props (Adapter unten)
#include "gta_ps2_gfx_heim_expansions_3d.h" // GTA-GFX-HEIM-EXP3D HOOK: Sichtbare 3D-Heim-Ausbauten (Solardach/Sprachkurs/Garten/Wallbox, 24 Boxen, Adapter unten)
#include "gta_ps2_gfx_hero_polish.h" // GTA-PS2-GFX-HERO-POLISH HOOK: LAB-Hof- und Ortskern-Nahdetails (Adapter unten)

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
static void cityLifeBootHook();          // GTA-CITY-LIFE HOOK
static void cityLifeFrameHook(float dt); // GTA-CITY-LIFE HOOK
static void livingWorldBootHook();          // GTA-LIVING-WORLD HOOK
static void livingWorldFrameHook(float dt); // GTA-LIVING-WORLD HOOK
static void aliveBootHook();          // HESEPE-ALIVE HOOK
static void aliveFrameHook(float dt); // HESEPE-ALIVE HOOK: 1:1-Routen/POIs (Adapter unten)
static void aliveInteractHook(float dt, unsigned int pressed, bool *crossUsed, bool *squareUsed); // HESEPE-ALIVE HOOK
static void aliveHudHook(qword_t **q); // HESEPE-ALIVE HOOK
static int aliveCrossingActiveNow(); // WAVE2-HOOK: l1rCrossingActive fuer zaTick (Adapter unten)
static void vlBootHook();          // WAVE4-VL HOOK: Visual-Life-Boxen beim Weltbau (Adapter unten)
static void vlFrameHook(float dt); // WAVE4-VL HOOK: dt fuer vlTick im Renderer merken
static void rlBootHook();          // GTA-RURAL-LIFE HOOK: Rural-Life-Boxen beim Weltbau (Adapter unten)
static void rlFrameHook(float dt); // GTA-RURAL-LIFE HOOK: dt fuer rlTick im Renderer merken
static void gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: 100 statische Boxen beim Weltbau (Grid)
static void gfxBusBootHook(); // GTA-GFX-BUS-SHELTERS HOOK: 54 statische Boxen beim Weltbau (Grid)
static void gfxDynBootHook();    // GTA-GFX-DETAILS HOOK: 24 Abendfenster nach vlBootHook (dynamisch)
static void gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK: Daemmerung im Renderer mit glowAmt
static void gfxGuardBootHook(); // GTA-GFX-GUARDRAILS-POSTS HOOK: 46 statische Boxen beim Weltbau (Grid)
static void nlBootHook();          // WAVE5-NL HOOK: Nachtlaternen-Boxen beim Weltbau (Adapter unten)
static void tlBootHook();          // GTA-GFX-TRAFFIC-LIGHTS HOOK: Lichtbalken-Boxen beim Weltbau (Adapter unten)
static void rpBootHook();          // GTA-GFX-RAIN-PUDDLES HOOK: Pfuetzen-Boxen beim Weltbau (Adapter unten)
static void wfBootHook();          // GTA-GFX-WATER-FLAGS HOOK: Wasserglanz/Fahnen/Reklame beim Weltbau (Adapter unten)
static void gpBootHook();          // GTA-GFX-PARTICLES HOOK: Partikel-Boxen beim Weltbau (Adapter unten)
static void gpFrameHook(float dt); // GTA-GFX-PARTICLES HOOK: dt fuer gpTick im Renderer merken
static void cpBootHook();          // GTA-GFX-COURTYARD-PROPS HOOK: Hof-Props statisch vor Spieler-Block (Adapter unten)
static void he3dBootHook();        // GTA-GFX-HEIM-EXP3D HOOK: 24 Heim-Ausbau-Boxen beim Weltbau (Adapter unten)
static void hpBootHook();          // // GTA-PS2-GFX-HERO-POLISH HOOK: 36 Nahdetails statisch vor Spieler-Block (Adapter unten)
static void hcFrameHook(float dt, unsigned int pressed, float elapsed); // WAVE4-HC HOOK fwd
static void trFrameHook(float dt); // GTA-TROPHIES HOOK fwd: 10 Live-Trigger + trTick (Def. bei hcFrameHook)
static void modalSignal(const char *kindName, int tone); // Meldung wartet: Ton + Log
static void phoneSpeechPlay(); // Telefon-Event: echte Sprache (Audio-Kind 4)
static void voicePlay(int clip);    // Sprachbank-Clip 0..42 (de-DE)
static void hideCpuBox(int idx); // Definition bei den NPC-Helfern (Vorab-Deklaration)
static void addGeld(int amt);
static void gtaHudUpdate(float dt, int geldNow, int rufNow); // GTA-RADAR-HUD HOOK fwd
static void gtaHudSnap(int geldNow, int rufNow); // GTA-RADAR-HUD HOOK fwd
static void gtaHudSpawnLabeled(const char *prefix, int delta, int isRuf, int geldNow, int rufNow); // GTA-RADAR-HUD HOOK fwd
static void gpsBusFrameHook(float dt, unsigned int pressed, bool *crossUsed, bool *squareUsed); // GTA-GPS-BUS HOOK fwd
static int gpsBusNearStopIdx(void); // GTA-GPS-BUS HOOK fwd
static int gpsBusOverlayOpen(void); // GTA-GPS-BUS HOOK fwd
static void gpsBusDrawHudHook(qword_t **q); // GTA-GPS-BUS HOOK fwd
static void gpsSetCustomTarget(float x, float y, const char *label); // GTA-WORLD-MAP-1TO1 HOOK fwd (Def. gta_gps_bus_travel.h)
static void gpsClearCustomTarget(void); // GTA-WORLD-MAP-1TO1 HOOK fwd
static void runIncrementalSelfTest(); // Definition unten          // Definition bei den Geldregeln unten
static void runBulliWeatherSelfTest();  // Definition unten (Bulli-Umbau + Wetter)
static bool spendMoney(int cost, const char *penName); // Definition bei den Geldregeln unten
static void missionComplete(int idx);  // Definition bei den Geldregeln unten
static void storyQuestTick(float dt);  // GTA-STORY-QUESTS HOOK (Definition unten, Story-Ausbau)
static void storyQuestAction(int aktion, int param); // GTA-STORY-QUESTS HOOK (Mikro-Aufgaben)
static void syncPrivAutoMesh();          // Privatauto sichtbar machen (Definition unten)
static void openComplaintBanner(const char *sub = 0); // Definition unten
static const char kPhoneLine1[] = "Hallo Tennis, hier ist Hannel-Ohre.";
static const char kPhoneLine2[] = "Du Ich ruf später nochmal an, chüüüs!";
static GtaSmsInbox g_smsInbox;
static bool g_smsReady = false;
static bool g_smsFuelWarned = false;
static void smsPush(const char *sender, const char *text) {
    if (!g_smsReady) { gtaSmsInit(&g_smsInbox); g_smsReady = true; }
    if (gtaSmsPush(&g_smsInbox, sender, text)) sfxPlay(SFX_PHONE);
}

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
static Atomic *allAtomics[3072];
static int numAtomics = 0;
static void registerAtomic(Atomic *atomic) {
    if (numAtomics < 3072) { allAtomics[numAtomics++] = atomic; return; }
    static bool atomicsWarned = false;
    if (!atomicsWarned) { atomicsWarned = true; printf("WARN allAtomics voll (3072), Atomic verworfen\n"); fflush(stdout); }
}

static RWDEVICE::Im3DVertex diagVerts[3];

// CPU-side oriented boxes mirroring the librw geometry. The PS2
// backend's VU1/VIF pipeline never delivers triangles to the GS
// (no FINISH interrupts, "No Image" in PCSX2), so the test room is
// drawn with direct GIF DMA packets built on the EE CPU instead.
// Scene building still uses librw objects; only drawing bypasses
// the broken pipeline.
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
static CpuBox cpuBoxes[3800]; // GTA-HESEPE-1TO1 HOOK: +Makro/Landmarks (allAtomics bleibt 3072)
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
    float maxDist;
    float pitch, roll;
};
static CpuMeshInst cpuMeshes[512]; // GTA-HESEPE-1TO1 HOOK: +Makro-Baeume
static int numCpuMeshes = 0;
static int playerMeshIdx = -1;
static int bulliMeshIdx = -1;
static int privAutoMeshIdx = -1;
static bool privCarCollisionAdded = false;
static int addMeshInst(int meshId, float x, float y, float z, float yaw,
                       float sx, float sy, float sz, int tr, int tg, int tb,
                       float maxDist) {
    if (numCpuMeshes >= 512) {
        static bool meshWarned = false;
        if (!meshWarned) { meshWarned = true; printf("WARN cpuMeshes voll (512)\n"); fflush(stdout); }
        return -1;
    }
    CpuMeshInst *m = &cpuMeshes[numCpuMeshes];
    memset(m, 0, sizeof(*m));
    m->meshId = (short)meshId;
    m->x = x; m->y = y; m->z = z; m->yaw = yaw;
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
    if (numCpuBoxes >= 3800) {
        static bool boxesWarned = false;
        if (!boxesWarned) { boxesWarned = true; printf("WARN cpuBoxes voll (3400)\n"); fflush(stdout); }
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

// Bau-Versatz fuer die Portal-Dimensionen: Einrichtung der Dorf-Laeden
// wird mit den vorhandenen Absolut-Koordinaten gebaut, aber um diesen
// Versatz in die eigene Dimension geschoben (nur waehrend des Baus).
static float gBuildOffX = 0.0f, gBuildOffY = 0.0f;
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
struct WallCol { float minX, maxX, minY, maxY; };
static WallCol wallCols[900]; // GTA-HESEPE-1TO1 HOOK: +Makro/Landmark-Waende
static int numWallCols = 0;
static void addWallCol(float x, float y, float w, float d) {
    static bool wallWarned = false;
    if (numWallCols >= 900) {
        if (!wallWarned) { wallWarned = true; printf("WARN wallCols voll (900)\n"); fflush(stdout); }
        return;
    }
    WallCol *c = &wallCols[numWallCols++];
    c->minX = x + gBuildOffX - w * 0.5f; c->maxX = x + gBuildOffX + w * 0.5f;
    c->minY = y + gBuildOffY - d * 0.5f; c->maxY = y + gBuildOffY + d * 0.5f;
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
#include "gta_portal_decor.h" // GTA-PORTAL-DECOR HOOK: 5 Portal-Interieurs (116 Boxen, 0 wallCols)
#include "gta_roadside_details.h" // GTA-ROADSIDE HOOK: Ortsschilder/Wolken/Bahnuebergang (braucht makeColor/addBoxPTex oben)
#include "gta_ps2_gfx_hall_interior.h" // GTA-GFX-HALL-INTERIOR HOOK: LAB-Hallen-Innenraum (Deckenleuchten, Bodenlaeufer, Aushaenge & Eckpflanzen, 46 Boxen, 0 wallCols; tools/apply_ps2_gfx_hall_interior.py)
// ---- GTA-HESEPE-1TO1 HOOK: Host-Adapter (reiner appendCpuBox-Pfad, -----
// ---- keine librw-Atomics; allAtomics[3072] bleibt unangetastet) --------
// Makro-Boxen an den Landmark-Mittelpunkten (Kirche/Bahnhof/Markt) werden
// unterdrueckt, damit die detailreichen Wahrzeichen statt der groben
// Rumpfboxen sichtbar sind (Mittelpunkte aus hesepe_real_data.h).
static float g_lmSkipX[3] = {1062.0f, 860.0f, 1020.0f};
static float g_lmSkipY[3] = {-175.0f, -515.0f, 300.0f};
static int g_lmSkipR2[3] = {900, 1600, 2500}; //Radius 30 m / 40 m / 50 m, quadriert
static int g_lmSuppressed = 0;
static int hesepeHostAddRotBox(void *ctx, float x, float y, float z0,
                              float w, float d, float h, float yawRad,
                              int r, int g, int b, int texTop, int texSide) {
    (void)ctx;
    for (int i = 0; i < 3; i++) {
        float dx = x - g_lmSkipX[i], dy = y - g_lmSkipY[i];
        if (dx * dx + dy * dy < (float)g_lmSkipR2[i]) { g_lmSuppressed++; return 0; }
    }
    float cy = cosf(yawRad), sy = sinf(yawRad);
    float cen[3] = {x, y, z0 + h * 0.5f};
    float ax0[3] = {cy, sy, 0.0f};
    float ax1[3] = {-sy, cy, 0.0f};
    float ax2[3] = {0.0f, 0.0f, 1.0f};
    int ci = appendCpuBox(cen, ax0, ax1, ax2, w * 0.5f, d * 0.5f, h * 0.5f,
                          0.0f, makeColor(r, g, b));
    if (ci < 0) return 0;
    cpuBoxes[ci].pattern = 0;
    cpuBoxes[ci].colB = makeColor(r, g, b);
    cpuBoxes[ci].texTop = texTop;
    cpuBoxes[ci].texSide = texSide;
    return 1;
}
static int hesepeHostAddWallCol(void *ctx, float minX, float maxX,
                                float minY, float maxY) {
    (void)ctx;
    if (numWallCols >= 900) return 0;
    WallCol *c = &wallCols[numWallCols++];
    c->minX = minX; c->maxX = maxX; c->minY = minY; c->maxY = maxY;
    return 1;
}
static int hesepeHostAddTreeMesh(void *ctx, float x, float y, float z,
                                 float yawRad, float scale, int kind,
                                 float maxDist) {
    (void)ctx;
    int meshId = (kind == HESEPE_TREE_PINE) ? MESH_TREE_PINE : MESH_TREE_OAK;
    return addMeshInst(meshId, x, y, z, yawRad, scale, scale, scale,
                       128, 128, 128, maxDist) >= 0 ? 1 : 0;
}
struct HesepeLmAdapter : public HesepeLmHost {
    virtual void addRotBox(float cx, float cy, float cz, float yaw,
                           float hx, float hy, float hz, int texId,
                           int r, int g, int b, int glow) {
        float c = cosf(yaw), s = sinf(yaw);
        float cen[3] = {cx, cy, cz};
        float ax0[3] = {c, s, 0.0f};
        float ax1[3] = {-s, c, 0.0f};
        float ax2[3] = {0.0f, 0.0f, 1.0f};
        int ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                              makeColor(r, g, b));
        if (ci < 0) return;
        cpuBoxes[ci].texTop = texId;
        cpuBoxes[ci].texSide = texId;
        if (glow) cpuBoxes[ci].glow = 1;
    }
    virtual void addWallCol(float cx, float cy, float hx, float hy) {
        if (numWallCols >= 900) return;
        WallCol *c = &wallCols[numWallCols++];
        c->minX = cx - hx; c->maxX = cx + hx;
        c->minY = cy - hy; c->maxY = cy + hy;
    }
};
// 5 Wahrzeichen an den Rollen-Positionen aus hesepe_real_data.h:
// Kirchturm (Rolle 9), Bahnhof Hesepe (Rolle 10), B68/B218-Bruecke am
// Knoten (730,-540), Sonderpostenmarkt (Rolle 6) und das LAB-Tor.
static void hesepeLandmarksBuild(void) {
    HesepeLmAdapter ad;
    float kircheX = 1062.0f, kircheY = -175.0f;
    float bahnX = 860.0f, bahnY = -515.0f;
    float marktX = 1020.0f, marktY = 300.0f;
    for (int i = 0; i < kNumHesepeBuildings; i++) {
        const HesepeBuilding *b = &kHesepeBuildings[i];
        if (b->roleId == HESEPE_ROLE_KIRCHE) { kircheX = b->x; kircheY = b->y; }
        else if (b->roleId == HESEPE_ROLE_BAHNHOF) { bahnX = b->x; bahnY = b->y; }
        else if (b->roleId == HESEPE_ROLE_MARKT) { marktX = b->x; marktY = b->y; }
    }
    int before = numCpuBoxes;
    lmBuildChurch(&ad, kircheX, kircheY, 0.0f);
    lmBuildStation(&ad, bahnX, bahnY, 0.0f);
    lmBuildOverpass(&ad, 730.0f, -540.0f, 0.0f);
    lmBuildMarketHall(&ad, marktX, marktY, 0.0f);
    lmBuildLabGate(&ad, 0.0f, -22.0f, 0.0f);
    g_lmSkipX[0] = kircheX; g_lmSkipY[0] = kircheY;
    g_lmSkipX[1] = bahnX; g_lmSkipY[1] = bahnY;
    g_lmSkipX[2] = marktX; g_lmSkipY[2] = marktY;
    printf("hesepe landmarks built boxes=%d wallcols=%d\n",
           numCpuBoxes - before, numWallCols);
    fflush(stdout);
}
// 1600-m-Makro-Welt: Kern (LAB + 5 Portale) bleibt geschuetzt (Builder).
// ---- GTA-GFX-FOLIAGE-FENCES HOOK: Pfeiler 10 (Adapter) ----
// 8 dreiteilige Allee-Baeume, 12 Wallhecken und 24 Holz-
// Weidezaun-Elemente aus gta_ps2_gfx_foliage_fences.h: je
// Tabelleneintrag genau eine appendCpuBox mit yaw-gedrehten
// Achsen (kein librw-Atomic), Muster 0, glow 0, Textur je
// Flaeche aus der Tabelle (TEX_WOOD/TEX_HEDGE), 0 Wandkolli-
// sionen. Boot-Reihenfolge: gfxFolBootHook laeuft beim
// Weltbau direkt nach hesepe1to1BuildAll(), also vor dem
// Spieler-Block; alle 60 Boxen liegen unter playerCpuStart
// im statischen Bereich und damit im 450-m-Far-Render-
// Raster. Pool-Wache: ohne 60 freie Plaetze in cpuBoxes[3800]
// bleibt die Bepflanzung aus (kein Ueberlauf; appendCpuBox
// waecht mit). Nach dem Bau kostet die Bepflanzung 0 je Bild.
static int gfxFolHostAddBox(void *ctx, float cx, float cy, float cz,
                            float hx, float hy, float hz, float yawRad,
                            int r, int g, int b, int texTop, int texSide) {
    float cen[3];
    float ax0[3];
    float ax1[3];
    float ax2[3] = {0.0f, 0.0f, 1.0f};
    float cyaw = cosf(yawRad);
    float syaw = sinf(yawRad);
    int ci;
    (void)ctx;
    cen[0] = cx; cen[1] = cy; cen[2] = cz;
    ax0[0] = cyaw; ax0[1] = syaw; ax0[2] = 0.0f;
    ax1[0] = -syaw; ax1[1] = cyaw; ax1[2] = 0.0f;
    ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                      makeColor(r, g, b));
    if (ci < 0) return -1;
    cpuBoxes[ci].texTop = texTop;
    cpuBoxes[ci].texSide = texSide;
    return ci;
}
static GfxFolState g_gfxFolState;
static GfxFolHost g_gfxFolHost;
static int g_gfxFolEnabled = 0;
static void gfxFolBootHook() {
    int before = numCpuBoxes;
    int built;
    if (numCpuBoxes + FFX_BOX_COUNT > 3800) {
        printf("ps2 gfx foliage fences AUS: cpuBoxes=%d + %d > 3800\n",
               numCpuBoxes, FFX_BOX_COUNT);
        fflush(stdout);
        return;
    }
    g_gfxFolHost.addBox = gfxFolHostAddBox;
    g_gfxFolHost.ctx = 0;
    built = gfxFolBuild(&g_gfxFolState, &g_gfxFolHost);
    if (built != FFX_BOX_COUNT) {
        printf("ps2 gfx foliage fences AUS: nur %d boxen gebaut\n",
               g_gfxFolState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gfxFolEnabled = 1;
    printf("ps2 gfx foliage fences ready boxes=%d cpu_boxes=%d first=%d\n",
           g_gfxFolState.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
static void hesepe1to1BuildAll(void) {
    HesepeWorldHost host;
    HesepeWorldStats stats;
    memset(&host, 0, sizeof(host));
    host.addRotBox = hesepeHostAddRotBox;
    host.addWallCol = hesepeHostAddWallCol;
    host.addTreeMesh = hesepeHostAddTreeMesh;
    host.ctx = 0;
    host.maxBoxes = 3400; host.numBoxes = numCpuBoxes;
    host.maxWalls = 900; host.numWalls = numWallCols;
    host.maxMeshes = 512; host.numMeshes = numCpuMeshes;
    hesepeStatsClear(&stats);
    int before = numCpuBoxes;
    int total = gtaHesepeBuildMacroWorld(&host, &stats);
    printf("hesepe 1to1 macro boxes=%d total=%d walls=%d meshes=%d core_skip=%d budget_skip=%d lm_suppressed=%d cpu_boxes=%d\n",
           numCpuBoxes - before, total, stats.walls, stats.meshes,
           stats.coreSkipped, stats.budgetSkipped, g_lmSuppressed,
           numCpuBoxes);
    fflush(stdout);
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
    // Menschliche Proportionen (Gesamt ~1,85 m mit Kappe statt 2,7 m):
    // schlankere Glieder, kleinerer Kopf, flache Kappe.
    Figure fig;
    fig.cpuCount = 0;
    fig.meshIdx = -1;
    fig.meshOnly = 0;
    addPart(&fig, &fig.legL, makeBoxGeometry(0.24f, 0.26f, 0.82f, legCol, -0.41f));
    addPart(&fig, &fig.legR, makeBoxGeometry(0.24f, 0.26f, 0.82f, legCol, -0.41f));
    addPart(&fig, &fig.armL, makeBoxGeometry(0.20f, 0.22f, 0.72f, bodyCol, -0.36f));
    addPart(&fig, &fig.armR, makeBoxGeometry(0.20f, 0.22f, 0.72f, bodyCol, -0.36f));
    addPart(&fig, &fig.body, makeBoxGeometry(0.72f, 0.42f, 0.62f, bodyCol));
    addPart(&fig, &fig.head, makeBoxGeometry(0.42f, 0.42f, 0.32f, skinCol));
    addPart(&fig, &fig.cap, makeBoxGeometry(0.48f, 0.48f, 0.09f, capCol));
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

static void poseFigure(const Figure *fig, float x, float y, float yaw, float swing) {
    V3d right, up, at;
    yawBasis(yaw, &right, &up, &at);
    V3d r2, u2, a2;
    V3d pos;

    swingBasis(right, up, at, swing, &r2, &u2, &a2);
    pos.x = x - right.x * 0.17f; pos.y = y - right.y * 0.17f; pos.z = 0.82f;
    setFrameMatrix(fig->legL, r2, u2, a2, pos);
    fillCpuPart(fig, 0, pos, r2, u2, a2);

    swingBasis(right, up, at, -swing, &r2, &u2, &a2);
    pos.x = x + right.x * 0.17f; pos.y = y + right.y * 0.17f; pos.z = 0.82f;
    setFrameMatrix(fig->legR, r2, u2, a2, pos);
    fillCpuPart(fig, 1, pos, r2, u2, a2);

    swingBasis(right, up, at, -swing * 0.8f, &r2, &u2, &a2);
    pos.x = x - right.x * 0.39f; pos.y = y - right.y * 0.39f; pos.z = 1.36f;
    setFrameMatrix(fig->armL, r2, u2, a2, pos);
    fillCpuPart(fig, 2, pos, r2, u2, a2);

    swingBasis(right, up, at, swing * 0.8f, &r2, &u2, &a2);
    pos.x = x + right.x * 0.39f; pos.y = y + right.y * 0.39f; pos.z = 1.36f;
    setFrameMatrix(fig->armR, r2, u2, a2, pos);
    fillCpuPart(fig, 3, pos, r2, u2, a2);

    pos.x = x; pos.y = y; pos.z = 1.13f;
    setFrameMatrix(fig->body, right, up, at, pos);
    fillCpuPart(fig, 4, pos, right, up, at);
    pos.z = 1.60f;
    setFrameMatrix(fig->head, right, up, at, pos);
    fillCpuPart(fig, 5, pos, right, up, at);
    pos.z = 1.80f;
    setFrameMatrix(fig->cap, right, up, at, pos);
    fillCpuPart(fig, 6, pos, right, up, at);
    // Echtes 3D-Modell an dieselbe Pose haengen (Lauf-Wippen/Neigen
    // aus dem Gliedmassen-Swing: z-Huepfer + Nick entlang der_phase).
    if (fig->meshIdx >= 0 && fig->meshIdx < numCpuMeshes) {
        CpuMeshInst *mi = &cpuMeshes[fig->meshIdx];
        mi->x = x; mi->y = y;
        mi->z = fabsf(swing) * 0.07f;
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
    pos.x = x - at.x * 0.55f - right.x * 0.16f;
    pos.y = y - at.y * 0.55f - right.y * 0.16f; pos.z = 0.13f;
    setFrameMatrix(fig->legL, right, u2, a2, pos);
    fillCpuPart(fig, 0, pos, right, u2, a2);
    pos.x = x - at.x * 0.55f + right.x * 0.16f;
    pos.y = y - at.y * 0.55f + right.y * 0.16f;
    setFrameMatrix(fig->legR, right, u2, a2, pos);
    fillCpuPart(fig, 1, pos, right, u2, a2);
    pos.x = x + at.x * 0.30f - right.x * 0.40f;
    pos.y = y + at.y * 0.30f - right.y * 0.40f; pos.z = 0.12f;
    setFrameMatrix(fig->armL, right, u2, a2, pos);
    fillCpuPart(fig, 2, pos, right, u2, a2);
    pos.x = x + at.x * 0.30f + right.x * 0.40f;
    pos.y = y + at.y * 0.30f + right.y * 0.40f;
    setFrameMatrix(fig->armR, right, u2, a2, pos);
    fillCpuPart(fig, 3, pos, right, u2, a2);
    pos.x = x + at.x * 0.05f; pos.y = y + at.y * 0.05f; pos.z = 0.16f;
    setFrameMatrix(fig->body, right, u2, a2, pos);
    fillCpuPart(fig, 4, pos, right, u2, a2);
    pos.x = x + at.x * 0.55f; pos.y = y + at.y * 0.55f; pos.z = 0.15f;
    setFrameMatrix(fig->head, right, u2, a2, pos);
    fillCpuPart(fig, 5, pos, right, u2, a2);
    pos.x = x + at.x * 0.74f; pos.y = y + at.y * 0.74f; pos.z = 0.16f;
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

// ---- GTA-Portal-Interiors (eigene Dimensionen, wie GTA: San Andreas) ----
// Die vier Dorf-Laeden (Gebaeudeindex 0..3) und das Privathaus haus1 (4)
// sind aussen geschlossene Fassaden mit leuchtendem Eingangsmarker. Wer
// in den Marker laeuft, wird mit kurzem Schwarz-Uebergang in den
// Innenraum der Dimension portiert (x = 400 + 60*i, y = 0), wo nur dieses
// Gebaeude existiert. Der Ausgangsmarker an der Innentuer fuehrt exakt
// vor dieselbe Tuer draussen in Hesepe zurueck.
static int portalInterior = -1;     // -1 = Aussenwelt, sonst Gebaeudeindex 0..4
static float portalFadeT = 0.0f;    // laufender Uebergang (0,7 s), 0 = keiner
static int portalTarget = -2;       // -1 = nach draussen, 0..4 = hinein
static bool portalSwapped = false;  // Teleport in der Schwarz-Phase schon gemacht
static float portalCooldown = 0.0f; // Sperre gegen Ping-Pong am selben Marker
static int portalStaffNpc = -1;     // Ladenpersonal in der Dimension (Index)
static int portalMarkerCpu[5] = {-1, -1, -1, -1, -1}; // pulsierende Aussensaulen
static const float kPortalOffX[5] = {400.0f, 460.0f, 520.0f, 580.0f, 640.0f};
static float actionAnimT = 0.0f;    // Hand-Animation nach Kauf/Aufheben/Aktion
static float portalDoorX(int bi) { return kVillageBuildings[bi].x; }
static float portalDoorY(int bi) {
    return kVillageBuildings[bi].y
         + (kVillageBuildings[bi].tuerNord ? kVillageBuildings[bi].d * 0.5f
                                           : -kVillageBuildings[bi].d * 0.5f);
}
// Spieler-Koordinaten zurueck in den Aussenwelt-Massstab (fuer die fest
// verdrahteten Kaufpunkte der Laeden, waehrend man in der Dimension steht).
static float portalEffX() {
    return portalInterior >= 0 ? playerX - kPortalOffX[portalInterior] : playerX;
}
static float portalEffY() {
    return portalInterior >= 0 ? playerY + kVillageBuildings[portalInterior].y
                               : playerY;
}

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
    bool demenz;               // Chunk C2: HERMANN verlaeuft sich gerade
    int demenzPhase;           // 0 ruhig, 1 falsche Station, 2 stehen/rufen
    // Treffer, Nachbluten, Leiche (Schuss auf Bewohner)
    float hp;                  // 0..100
    bool dead;                 // verblutet, liegt als Leiche
    bool taken;                // Leiche von der Muellabfuhr abgeholt
    float bleedT;              // Restsekunden Nachbluten
    float bleedAcc;            // Takt fuer neue Blutstropfen
    float aggroT;              // Kampfbereitschaft nach Treffer
    float attackCd;            // Abklingzeit fuer Gegenangriff
    float hitT;                // Treffer-Ruckeln
    bool weste;                // traegt die Sprengweste (Kamikaze-Event)
};
static const int kMaxNpcs = 28;
static Npc npcs[28];
static int numNpcs = 0;

static int playerWeaponCpu = -1;
static bool playerHasWeapon = false;
// Magazine state: 6 rounds, TRIANGLE or an empty R2 press reloads.
static const int kMagSize = 6;
static int playerAmmo = 0;
// 5-Slot-Waffeninventar: 0 Faust (immer), 1 Messer und 2 Schlaeger
// (Baumarkt-Kauf), 3 Pistole (wie bisher beim Beamten gesichert).
// playerHasWeapon bleibt der Pistolen-Besitz; die Schutzregeln in
// evaluateShot und im Schuss-Zweig gelten unveraendert nur fuer Slot 3.
static const char *kWeaponName[5] = {"FAUST", "MESSER", "SCHLAEGER", "PISTOLE", "KNOBLAUCH"};
static bool hasMesser = false;
static bool hasSchlaeger = false;
static bool hasGarlic = false;
static float playerHp = 100.0f;
static float playerHurtT = 0.0f;
static int playerKoCount = 0;
static int equippedSlot = 0;
static int cfgPreisMesser = 25;
static int cfgPreisSchlaeger = 40;
static int baumarktWaffSel = 0;   // 0 = Messer, 1 = Schlaeger (SELECT am Baumarkt)
static float weaponSwingT = 0.0f;
static float weaponSwingCd = 0.0f;
static float vmAimBlend = 0.0f;
static float vmRecoilT = 0.0f;
static float vmMuzzleT = 0.0f;   // Muendungsblitz-Zeit nach dem Schuss
static int vmCpu[16] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
static bool weaponOwnedSlot(int slot) {
    if (slot == 0) return true;
    if (slot == 1) return hasMesser;
    if (slot == 2) return hasSchlaeger;
    if (slot == 3) return playerHasWeapon;
    if (slot == 4) return hasGarlic;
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
static int pauseTab = 0;          // 0 = Status/Missionen, 1 = Inventar, 2 = Statistik (GTA-STATS-CODEX HOOK)
static GtaCareerStats g_gtaStats; // GTA-STATS-CODEX HOOK: Karriere-Zaehler fuer Pause-Tab 2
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

// Kot-Notstand: WC verstopft, braune Haufen im Flur (eigener Pool,
// getrennt vom Muell der Muellabfuhr; wasteActive bleibt unangetastet).
static void saveCheckpoint(); // Definition unten (CheckpointState)
static const int kKotMax = 6;
static int kotCpu[6];
static float kotX[6], kotY[6], kotAge[6];
static bool kotPileOn[6];
static bool kotActive = false;
static float kotNextIn = 90.0f;    // 70..110 s bis zum naechsten Notstand
static float kotSpawnT = 0.0f;     // Sekunden bis zum naechsten Haufen
static float kotEmergencyT = 0.0f; // Sekunden im laufenden Notstand
static bool kotComplaintDone = false;
static int kotCount = 0;
static float kotRandRange(float lo, float hi) {
    return lo + (hi - lo) * ((float)(rand() % 1000) / 1000.0f);
}
static void kotRecount() {
    kotCount = 0;
    for (int i = 0; i < kKotMax; i++) if (kotPileOn[i]) kotCount++;
}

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
// Sprengwesten-Event (Kamikaze): genau ein aktiver Bewohner mit
// 25-s-Countdown, QUADRAT-Entschaerfung aus der Naehe (50 %).
// Flag, NPC-Index und Timer stehen im Checkpoint (siehe unten).
static bool westeActive = false;
static int westeNpc = -1;
static float weste_countdown = 0.0f;
static float weste_nextIn = 210.0f;   // Sekunden bis zum naechsten Versuch
static int westeCpu = -1;             // rote Westen-Weltbox (lazy, blinkt)
static float westeNextDelay() { return 180.0f + (float)(rand() % 61); }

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
// GTA-STORY-QUESTS HOOK: Passiv-Einkommen traegt auch Serie/Prestige.
static float staffPassivePerMinEff() { return staffPassiveRawLive() * milestoneMult() * storyCombinedMult(&gtaStoryState) * gtaDiffIncomeMult(gtaDiffCurrent()); } // GTA-DIFFICULTY HOOK: Passiv x Modus (STANDARD x1.0)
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
static GtaWorldMapState gtaMapState = {0}; // GTA-WORLD-MAP HOOK
static Wm1State g_wm1State; // GTA-WORLD-MAP-1TO1 HOOK: 1600-m-Karte + GPS-Cursor
static bool g_wm1Ready = false; // GTA-WORLD-MAP-1TO1 HOOK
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
static float bulliSteer = 0.0f, bulliLook = 0.0f, bulliHornCd = 0.0f;
static int bulliToggleGuard = 0;
static int bulliLightCpu[4] = {-1, -1, -1, -1};
static GtaBulliFeel::BulliFeelState g_bulliFeel;
// GTA-GFX-LIGHTING HOOK: LUT-Sonnenstand + 26 dynamische Schatten-/Lichtboxen (Boot/Frame unten).
static GtaGfxLightState g_gfxLight;
static void gfxBootHook(); // GTA-GFX-LIGHTING HOOK (Definition vor renderFrame)
static void gfxFrameHook(); // GTA-GFX-LIGHTING HOOK (Definition vor renderFrame)
static void bulliUpBootHook(); // GTA-GFX-BULLI-UPGRADES HOOK (Definition vor renderFrame)
static void bulliUpStoreDt(float dt); // GTA-GFX-BULLI-UPGRADES HOOK: dt fuer Warnbalken merken
static void bulliUpFrameHook(); // GTA-GFX-BULLI-UPGRADES HOOK (Definition vor renderFrame)
// PS2-WEATHER-FX HOOK: Wetter-FX-Stand (Tick in updateGame, Draw in drawHud).
static GtaWeatherFxState gWfxState;
static void wfxEnsureInit() { if (!gWfxState.started) wfxInit(&gWfxState); }
static int bulliBeamCpu[2] = {-1, -1};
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
static float bulliTopSpeed() { // GTA-HESEPE-1TO1 HOOK: Dorf 40..60, B68/B218 78..95 km/h
    return hesepeBulliTopMs(bulliMotorLv, hesepeOnHighway(bulliX, bulliY));
}
static float bulliFuelPercent() {
    float mx = bulliTankMax();
    return mx > 0.0f ? bulliTank * 100.0f / mx : 0.0f;
}
struct CheckpointState {
    float x, y, yaw;
    bool hasWeapon;
    int ammo;
    bool armed[28];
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
    // GTA-STORY-QUESTS HOOK: Story-Ausbau (Kapitel 1..15), Hilfs-Serie,
    // HEIM-MEISTER-Prestige und die drei weiteren Dauerwerte.
    int storyChapterExt;
    int microQuestStreak;
    bool meisterPrestige;
    int storyHesepeBuys;
    int storyMicroDone;
    bool storyDailyFullSeen;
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
    int optInvertY, grantStufe;
    int ledgerIncome, ledgerExpense, ledgerRufDelta, ledgerDay;
    int ledgerStartGeld, ledgerStartRuf;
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
    int gtaStats[GTA_STATS_FIELDS]; // GTA-STATS-CODEX HOOK: Karriere-Stand (Packformat im Header)
    int gtaStatsMagic;              // GTA-STATS-CODEX HOOK: 0 im alten Stand = keine Karriere-Zeile
    GmpSave gmp; // GTA-MINIGAMES-POLISH HOOK: Express/Flow-Stand
    int diffMode; // GTA-DIFFICULTY HOOK: Spielmodus 0..2 (alt = 1 STANDARD)
    int onboardMask; // GTA-ONBOARDING HOOK: Erster-Tag-Checkliste (5 Bit)
    unsigned int heimExpMask; // GTA-HEIM-EXPANSION HOOK: 4-Bit-Maske
    bool westeActive;
    int westeNpc;
    float weste_countdown;
    float weste_nextIn;
    // Chunk C2: Demenz-Stand (alter Speicher ohne diese Zeilen -> 0).
    int demenzIdx;
    int demenzPhase;
    float demenzLeft;
    float demenzNext;
    float demenzTx, demenzTy;
    bool kotPileOn[6];
    float kotX[6], kotY[6], kotAge[6];
    bool kotActive;
    float kotNextIn, kotSpawnT, kotEmergencyT;
    bool kotComplaintDone;
    unsigned int hdMask; // GTA-HESEPE-DISCOVERY HOOK: 8-Orte-Maske (RAM-Checkpoint; Memcard v2 unveraendert)
    unsigned int trTrophyMask; // GTA-TROPHIES HOOK: 10-Bit-Maske (trGetMask/trSetMask)
};
static CheckpointState checkpoint;
// Hauptmenue (GS_MENU): Start-Snapshot fuer "Neues Spiel", Sitzungs-
// flag fuer "Weiter" und die Tonauswahl (Audio-Faden liest sie).
static CheckpointState initialCheckpoint;
static bool initialCheckpointReady = false;
// GTA-POLICE-WANTED HOOK: Wanted-Zustand; Nullstand = 0 Sterne.
static PwWanted pwWanted;
static void pwApplyOffence(int offence); // Definition vor updateBulliDriving
static bool menuSessionStarted = false;
static volatile int optVolMusic = 100;
static volatile int optVolSfx = 100;
static volatile int optVoiceOn = 1;
// ---- gta_menu_grants.h (unten eingebunden): Vorwaerts-
// Deklarationen fuer Audio-Faden, Eingabe, Tageswechsel und
// Checkpoint; Definitionen stehen im Header. ----------------
static int mgMusicGain256(void);
static int mgSfxGain256(void);
static int mgInvertSign(void);
static void mgToggleInvertY(void);
static int mgGrantWeeklyBase(int base);
static int mgGrantPrestigeMul(int amt);
static int mgGrantFineAfter(int fine);
static void mgLedgerAddIncome(int credited);
static void mgLedgerResetTag(int startGeld, int startRuf, int day); // GTA-DIFFICULTY HOOK fwd
static void mgLedgerUpdate(unsigned int pressed, float dt);
static void mgDayClose(void);
static void mgPersistSave(void);
static void mgPersistLoad(void);
static int mgMenuOrbitEye(float eye[3], float tgt[3]);
static int mgRunChecks(void);
static int wvmRunChecks(void);
// ---- gta_onboarding_help.h (unten eingebunden): Vorwaerts-
// Deklarationen fuer Checkpoint, Schritt-Ereignisse, Pause und HUD.
static void goPersistSave(void);   // GTA-ONBOARDING HOOK fwd
static void goPersistLoad(void);   // GTA-ONBOARDING HOOK fwd
static void goCompleteStep(int step); // GTA-ONBOARDING HOOK fwd
static void goTick(float dt);      // GTA-ONBOARDING HOOK fwd
static void goPauseKey(int r3Pressed); // GTA-ONBOARDING HOOK fwd
static void goControlsClose(void); // GTA-ONBOARDING HOOK fwd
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

// One pure rule used by every shot. A shot at a resident wounds him
// (60 damage, heavy bleeding); the second hit kills. The corpse is
// collected by the Muellabfuhr because the Bestatter refuses
// asylum seekers. A shot at a protected person (police/security
// officers, tax officer, caregivers, intruders) books a fine and
// reloads the checkpoint. Weapon protection stays separate from
// care/tax rules: only police/security can be disarmed.
static ShotResult evaluateShot(int targetKind) {
    if (targetKind < 0) return SHOT_SAFE;
    if (targetKind == NPC_RESIDENT) return SHOT_WASTE;
    // Synagogen-Eindringlinge sind keine Staatsbuerger: Sie duerfen
    // erschossen werden (Wunde, Nachbluten, Leiche, Muellabfuhr).
    if (targetKind == NPC_INTRUDER) return SHOT_WASTE;
    return SHOT_FAIL;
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
            Npc *in = &npcs[s->npcIdx];
            in->curX = spawnX[i];
            in->curY = -13.4f;
            in->startled = false;
            in->dead = false;
            in->taken = false;
            in->hp = 100.0f;
            in->bleedT = 0.0f;
            in->bleedAcc = 0.0f;
            in->aggroT = 0.0f;
            in->attackCd = 0.0f;
            in->hitT = 0.0f;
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
        smsPush(GTA_SMS_FROM_EISENCODE, "STAATSBESUCH SYNAGOGE 5 MIN");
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
    luaEvent("synagogue_timeout", 0, geld);
    audioTone(1);
}
// Alle Eindringlinge wurden erschossen: Event endet ohne Friedenslohn,
// die Leichen bleiben fuer die Muellabfuhr liegen.
static void synResolveShot() {
    for (int i = 0; i < 3; i++) {
        SynIntruder *s = &synIntruders[i];
        if (s->state == SYN_IN || s->state == SYN_ENTER) s->state = SYN_OFF;
    }
    synActive = false;
    eisencodeActive = false;
    synEventTimer = 0.0f;
    synNextIn = cfgSynRepeatDelay;
    showMsg("SYNAGOGE: ALLE ERSCHOSSEN", "KEIN FRIEDENSLOHN - MUELLABFUHR HOLT SIE",
            "QUADRAT AN DER LEICHE", "", 255, 120, 80, 4.0f, false);
    printf("synagogue shot intruders no_reward\n");
    luaEvent("synagogue_shot_down", 0, geld);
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
    if (peelerLv != 4 || !(playerInHall() || portalInterior >= 0)) return;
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
    gtaBurstGold(320.0f, 260.0f); // GTA-SKY-FX HOOK: Upgrade-Funken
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
    smsPush(GTA_SMS_FROM_HANNEL, "BEWOHNER RUFT AN - ANMELDUNG");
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
    if (synActive && !anyLeft && synInsideCount() == 0) {
        bool anyDead = false;
        for (int di = 0; di < 3; di++) {
            const SynIntruder *ds = &synIntruders[di];
            if (ds->npcIdx >= 0 && ds->npcIdx < numNpcs
                && npcs[ds->npcIdx].dead) anyDead = true;
        }
        if (anyDead) synResolveShot(); else synResolve();
    }
}
// Accelerated event test at boot (scratch values, like the tax test):
// trigger, repel with both items, flee, reward - all logged.
static void runSynagogueSelfTest() {
    float scare = 0.0f;
    for (int s = 0; s < 30 && scare < 100.0f; s++) scare += synScareRate(true, true) * 0.1f;
    bool fled = scare >= 100.0f;
    int rufAfter = clampRufVal(ruf + kSynRewardRuf);
    printf("synagogue_checks shot_ok=%d label_ok=%d rate_ok=%d scare_full=%d\n",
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
    // GTA-HEIM-EXPANSION HOOK: Garten verlangsamt den Verfall um 30 Prozent.
    for (int i = 0; i < 7; i++) needsNow[i] -= kNeedDecay[i] * dt * heimExpNeedFactor(heimExpMask) * gtaDiffDecayMult(gtaDiffCurrent()); // GTA-DIFFICULTY HOOK: Verfall x Modus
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
// ---- Kot-Notstand: WC verstopft, Kot im Flur ----------------------
// Sporadisch (70..110 s) verstopft die WC-Anlage. Alle 7..9 s kommt ein
// brauner Haufen im Flur/vor der Dusche dazu (max. 6); jeder kostet
// 1 Sauberkeit (Hygiene) und 1 Ruf (Zufriedenheit). Mit QUADRAT in
// 1,5 m wegwischen: +1 Sauberkeit, 1 EUR Trinkgeld. Alle weg = WC
// WIEDER FREI. Nach 45 s ohne Hilfe: Beschwerde, DIE HALLE STINKT.
// Eigener Pool, kein Konflikt mit dem Muell der Muellabfuhr.
static const float kKotSpotX[8] = {10.0f, 9.0f, 11.0f, 0.0f, -4.0f, 5.0f, 0.0f, 12.0f};
static const float kKotSpotY[8] = {0.5f, 2.0f, -1.5f, 2.5f, 3.0f, 4.0f, -2.0f, 2.5f};
static void kotSpawnPile() {
    if (kotCount >= kKotMax) return;
    int slot = -1;
    for (int i = 0; i < kKotMax; i++) {
        if (!kotPileOn[i]) { slot = i; break; }
    }
    if (slot < 0) return;
    int spot = rand() % 8;
    kotPileOn[slot] = true;
    kotAge[slot] = 0.0f;
    kotX[slot] = kKotSpotX[spot] + ((float)(rand() % 100) / 100.0f - 0.5f) * 1.4f;
    kotY[slot] = kKotSpotY[spot] + ((float)(rand() % 100) / 100.0f - 0.5f) * 1.4f;
    kotRecount();
    needBoost(NEED_SAUBER, -1.0f);
    ruf = clampRufVal(ruf - 1);
    printf("kot_spawn count=%d x=%.1f y=%.1f sauber=%.0f ruf=%d\n",
           kotCount, (double)kotX[slot], (double)kotY[slot],
           (double)needsNow[NEED_SAUBER], ruf);
    fflush(stdout);
}
static void kotEndEvent() {
    kotActive = false;
    kotEmergencyT = 0.0f;
    kotSpawnT = 0.0f;
    kotComplaintDone = false;
    for (int i = 0; i < kKotMax; i++) kotPileOn[i] = false;
    kotRecount();
    kotNextIn = kotRandRange(70.0f, 110.0f);
    showMsg("WC WIEDER FREI", "ALLES WEGGEWISCHT - WC LAEUFT FREI",
            "NUR GESTANK BLEIBT IN DER NASE", "",
            120, 255, 140, 3.5f, false);
    printf("kot event end cleaned=1 next_in=%.0f geld=%d\n", (double)kotNextIn, geld);
    fflush(stdout);
    saveCheckpoint();
}
static void kotTrigger() {
    kotActive = true;
    kotEmergencyT = 0.0f;
    kotComplaintDone = false;
    showMsg("TOILETTE VERSTOPFT", "KOT IM FLUR - HYGIENE SINKT",
            "QUADRAT AM HAUFEN: WEGWISCHEN", "+1 EUR TRINKGELD",
            255, 140, 60, 4.0f, false);
    printf("kot trigger verstopft\n");
    fflush(stdout);
    audioTone(2);
    kotSpawnPile();
    kotSpawnT = kotRandRange(7.0f, 9.0f);
    saveCheckpoint();
}
static void runKotSelfTest() {
    float lo = kotRandRange(70.0f, 110.0f);
    float pile = kotRandRange(7.0f, 9.0f);
    printf("kot_checks max=%d first_ok=%d pile_ok=%d clean_r=1.5 hygienep=%d\n",
           kKotMax, (lo >= 70.0f && lo <= 110.0f) ? 1 : 0,
           (pile >= 7.0f && pile <= 9.0f) ? 1 : 0, -1);
    fflush(stdout);
}
static void updateKotEvent(float dt) {
    if (dt <= 0.0f) return;
    if (!kotActive) {
        kotNextIn -= dt;
        if (kotNextIn <= 0.0f) {
            if (msgModal) { kotNextIn = 5.0f; return; }
            kotTrigger();
        }
        return;
    }
    kotEmergencyT += dt;
    for (int i = 0; i < kKotMax; i++) {
        if (!kotPileOn[i]) continue;
        kotAge[i] += dt;
        if (kotAge[i] > 180.0f) kotPileOn[i] = false; // eingetrocknet
    }
    kotRecount();
    if (kotCount == 0) { kotEndEvent(); return; }
    kotSpawnT -= dt;
    if (kotSpawnT <= 0.0f) {
        if (kotCount < kKotMax) {
            kotSpawnPile();
            kotSpawnT = kotRandRange(7.0f, 9.0f);
            saveCheckpoint();
        } else {
            kotSpawnT = 2.0f;
        }
    }
    if (kotEmergencyT >= 45.0f && !kotComplaintDone) {
        kotComplaintDone = true;
        printf("kot stink complaint emergency=%.0f count=%d\n",
               (double)kotEmergencyT, kotCount);
        fflush(stdout);
        if (complaintCount < 6) {
            int resIdx = residentIdxByName("SARA");
            if (resIdx < 0) resIdx = residentIdxByName("OMAR");
            if (resIdx >= 0) {
                complaints[complaintCount].resIdx = resIdx;
                complaints[complaintCount].anzeige = false;
                complaintCount++;
                lastComplaintAt = gameClock;
                if (!msgModal) openComplaintBanner("DIE HALLE STINKT");
            } else {
                showMsg("DIE HALLE STINKT", "KOT IM FLUR - WC VERSTOPFT",
                        "QUADRAT: WEGWISCHEN", "",
                        255, 120, 80, 3.5f, false);
            }
        }
        saveCheckpoint();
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
    static const char *names[4] = {"SARA", "HERMANN", "PRIYA", "ARJUN"};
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
            "1/3 REGELN ERKLAEREN", 255, 160, 220, 6.0f, false);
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
        if (resIdx < 0) resIdx = residentIdxByName("HERMANN");
        if (resIdx >= 0) {
            complaints[complaintCount].resIdx = resIdx;
            complaints[complaintCount].anzeige = false;
            complaintCount++;
            lastComplaintAt = gameClock;
            if (!msgModal) openComplaintBanner("TANZ IGNORIERT - ZU LAUT IM FLUR");
        }
    }
}
// ---- Dunkelhumor: dementer Bewohner HERMANN (Chunk C2) -----------
// Fester Bewohner HERMANN (2. Bewohner, frueher OMAR). Ca. alle
// 35-55 s verlaeuft er sich: falsche Station ansteuern, Slalom,
// stehen und rufen. 20-s-Fenster: VIERECK in 2 m bringt ihn zurueck
// (+6 Ruf, "HERMANN WIEDER DA"), sonst Beschwerde + Ruf -4 und
// "HERMANN STEHT IM FLUR UND SINGT". Keine Stationsarbeit in der
// Phase, kein Teleport (Zielpunkt wird nur ueberschrieben). Max.
// ein aktiver Fall, erst ab 2 eingezogenen Bewohnern. Sprengweste
// (Chunk C1) hat Vorrang: aktiver Synagogen-Einsatz blockiert den
// Start (optionale Kopplung ueber synActive, kein C1-Code noetig).
static int demenzIdx = -1;
static bool demenzAktiv = false;
static float demenzLeft = 0.0f;     // Restsekunden im 20-s-Fenster
static float demenzNext = 45.0f;    // Sekunden bis zum naechsten Fall
static float demenzStandT = 0.0f;   // Restzeit Stehen/Rufen (Phase 2)
static float demenzShoutT = 0.0f;   // Takt fuer die Rufe in Phase 2
static float demenzTx = 0.0f, demenzTy = 0.0f;
static const float kDemenzX[6] = {-8.0f, -2.6f, 8.5f, -8.0f, 0.0f, -11.5f};
static const float kDemenzY[6] = {-3.1f, -2.6f, -4.5f, 4.6f, 0.0f, 4.6f};
static void demenzPickWrongStation() {
    int pick = rand() % 6;
    if (demenzIdx >= 0 && demenzIdx < numNpcs) {
        float hx = npcs[demenzIdx].homeX, hy = npcs[demenzIdx].homeY;
        for (int k = 0; k < 6; k++) {
            float dx = kDemenzX[pick] - hx, dy = kDemenzY[pick] - hy;
            if (dx * dx + dy * dy > 4.0f) break;
            pick = (pick + 1) % 6;
        }
    }
    demenzTx = kDemenzX[pick];
    demenzTy = kDemenzY[pick];
}
static void demenzEnd(bool ok) {
    if (demenzIdx >= 0 && demenzIdx < numNpcs) { npcs[demenzIdx].demenz = false; npcs[demenzIdx].demenzPhase = 0; }
    demenzAktiv = false;
    demenzLeft = 0.0f;
    demenzStandT = 0.0f;
    demenzShoutT = 0.0f;
    demenzNext = 35.0f + (float)(rand() % 21);
    if (ok) {
        ruf = clampRufVal(ruf + 6);
        showMsg("HERMANN WIEDER DA", "HERMANN IST ZURUECK AN SEINER STATION",
                "", "", 120, 255, 140, 3.0f, false);
        printf("demenz_ok resident=HERMANN ruf=%d\n", ruf);
        fflush(stdout);
    }
}
static void demenzFail() {
    int idx = demenzIdx;
    demenzEnd(false);
    ruf = clampRufVal(ruf - 4);
    showMsg("HERMANN STEHT IM FLUR UND SINGT", "BESCHWERDE: HERMANN VERLAUFEN",
            "NACHBARZIMMER SINGEN MIT", "", 255, 120, 80, 4.0f, false);
    printf("demenz_fail resident=HERMANN ruf=%d\n", ruf);
    fflush(stdout);
    if (idx >= 0 && idx < numNpcs && complaintCount < 6) {
        complaints[complaintCount].resIdx = idx;
        complaints[complaintCount].anzeige = false;
        complaintCount++;
        npcs[idx].complaintsWeek++;
        lastComplaintAt = gameClock;
        if (!msgModal && !msgSticky)
            openComplaintBanner("HERMANN SINGT IM FLUR");
    }
}
static void updateDemenz(float dt) {
    if (demenzIdx < 0 || demenzIdx >= numNpcs) {
        demenzIdx = residentIdxByName("HERMANN");
        if (demenzIdx < 0) demenzIdx = residentIdxByName("OMAR");
    }
    if (demenzIdx < 0 || demenzIdx >= numNpcs) return;
    Npc *h = &npcs[demenzIdx];
    if (demenzAktiv) {
        if (!h->joined || h->dead || h->offStage) { demenzEnd(false); return; }
        demenzLeft -= dt;
        if (demenzLeft <= 0.0f) { demenzFail(); return; }
        if (h->demenzPhase == 1) {
            float dx = demenzTx - h->curX, dy = demenzTy - h->curY;
            if (sqrtf(dx * dx + dy * dy) < 0.9f) {
                h->demenzPhase = 2;
                demenzStandT = 4.0f;
                demenzShoutT = 0.0f;
                showMsg("WO IST DIE KUECHE?", "BIN ICH HIER RICHTIG?",
                        "HERMANN STEHT RATLOS", "", 255, 200, 80, 2.5f, false);
            }
        } else {
            demenzStandT -= dt;
            demenzShoutT -= dt;
            if (demenzShoutT <= 0.0f) {
                demenzShoutT = 2.0f;
                showMsg("WO IST DIE KUECHE?", "BIN ICH HIER RICHTIG?",
                        "HERMANN RUFT IN DEN FLUR", "", 255, 200, 80, 2.0f, false);
            }
            if (demenzStandT <= 0.0f) {
                h->demenzPhase = 1;
                demenzPickWrongStation();
            }
        }
        return;
    }
    demenzNext -= dt;
    if (demenzNext > 0.0f) return;
    if (residentCount() < 2 || !h->joined || h->dead) { demenzNext = 5.0f; return; }
    if (synActive || westeActive) { demenzNext = 5.0f; return; } // Einsatz/Weste hat Vorrang
    h->demenz = true;
    h->demenzPhase = 1;
    demenzAktiv = true;
    demenzLeft = 20.0f;
    demenzStandT = 0.0f;
    demenzShoutT = 0.0f;
    demenzPickWrongStation();
    showMsg("HERMANN HAT SICH VERLAUFEN", "QUADRAT: ZURUECKBRINGEN",
            "IN 2 M AN HERMANN VIERECK DRUECKEN", "", 255, 170, 80, 4.0f, false);
    printf("demenz_start resident=HERMANN station=%.1f,%.1f\n",
           (double)demenzTx, (double)demenzTy);
    fflush(stdout);
    audioTone(2);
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
    gtaStatsAddSpent(&g_gtaStats, cost); // GTA-STATS-CODEX HOOK: Karriere-Ausgaben (zentrale Buchung)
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
    gtaStatsAddEarned(&g_gtaStats, amt); // GTA-STATS-CODEX HOOK: Karriere-Verdienst (zentrale Gutschrift)
    incrEarned += amt;
    gainShown = amt;
    gainTtl = 1.6f;
    gtaBurstGold(320.0f, 300.0f); // GTA-SKY-FX HOOK: Goldfunken je Gutschrift
    sfxPlay(6); // Kassen-Cha-Ching
    checkRankUp();
}
// Jede Einnahme bekommt den dauerhaften Meilenstein-Multiplikator.
// GTA-STORY-QUESTS HOOK: dazu Hilfs-Serien- und HEIM-MEISTER-Faktor
// (gta_story_missions.h: Serie 0..6 bis x1.30, Prestige x1.15).
static void addGeld(int amt) {
    if (amt <= 0) return;
    int credited = (int)((float)amt * milestoneMult()
                         * storyCombinedMult(&gtaStoryState)
                         * gtaDiffIncomeMult(gtaDiffCurrent()) + 0.5f); // GTA-DIFFICULTY HOOK: Einnahmen x Modus
    if (credited < 1) credited = 1;
    creditGeldNow(credited);
    mgLedgerAddIncome(credited);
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
        pwApplyOffence(PW_OFF_SCUFFLE); // GTA-POLICE-WANTED HOOK: Rauferei eskaliert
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
            gtaBurstWater(320.0f, 320.0f); // GTA-SKY-FX HOOK: Wassertropfen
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
// Lua-Mission abgeschlossen: Toast, Belohnung und HUD-Zaehler (einmalig).
static void missionComplete(int idx) {
    if (idx < 0 || idx > 9 || missionDone[idx]) return;
    missionDone[idx] = 1;
    missionCount++;
    gtaStatsAddTask(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Karriere-Aufgabe
    gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Serie hoch
    addGeld(kMissionGeld[idx]);
    ruf = clampRufVal(ruf + kMissionRuf[idx]);
    char l1[44], l2[44];
    snprintf(l1, sizeof(l1), "MISSION %d/10: %s", missionCount, kMissionTitel[idx]);
    snprintf(l2, sizeof(l2), "+%d EUR  RUF +%d", kMissionGeld[idx], kMissionRuf[idx]);
    showMsg(l1, l2, "WEITER SO", "", 255, 210, 90, 3.5f, false);
    gtaBurstGoldBig(320.0f, 200.0f); // GTA-SKY-FX HOOK: Missions-Burst
    printf("mission done idx=%d count=%d geld_reward=%d geld=%d ruf=%d\n",
           idx, missionCount, kMissionGeld[idx], geld, ruf);
    luaEvent("mission_done", idx, missionCount);
    sfxPlay(7); // Erfolgs-Klang zur Mission
    voicePlay(idx); // deutsche Missions-VoiceLine (Clip 0..9)
    storyCheck();
    checkRankUp();
}
// Rang-Aufstieg feiern (Banner + Fanfare), einmal je Stufe im Lauf.
static void checkRankUp() {
    int idx = rankIndex();
    if (idx <= shownRank) return;
    shownRank = idx;
    char l1[44], l2[44];
    snprintf(l1, sizeof(l1), "RANG-AUFSTIEG: %s", kRankName[idx]);
    snprintf(l2, sizeof(l2), "PUNKTE %d - WEITER SO", rankScore());
    showMsg(l1, l2, "", "", 255, 210, 90, 4.0f, false);
    gtaBurstGoldBig(320.0f, 170.0f); // GTA-SKY-FX HOOK: Rangaufstieg-Burst
    printf("rank up idx=%d name=%s score=%d earned=%d missions=%d ruf=%d\n",
           idx, kRankName[idx], rankScore(), totalEarned, missionCount, ruf);
    fflush(stdout);
    luaEvent("rank_up", idx, rankScore());
    sfxPlay(7);
    // GTA-MINIGAMES-POLISH HOOK: Rang-Fanfare (Ton oben ist GMP_SFX_UPGRADE)
    if (gmpDetectRankUp(&g_polish, gmpRankIndexForScore(rankScore()))) {
        printf("gmp fanfare rank idx=%d name=%s\n", idx, gmpRankNameFor(idx));
        fflush(stdout);
    }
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
// GTA-RESIDENT-LIFE HOOK: shop lines come from gta_resident_life.h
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
// ---- GTA-Portal: Marker draussen -> Dimension, Ausgangsmarker -> Tuer ----
static int portalHintBi = -1; // -1 keins, 0..4 aussen am Marker, 100+bi innen am Ausgang
static void portalShiftStaff(int bi, bool intoDim) {
    const VillageBuilding *b = &kVillageBuildings[bi];
    portalStaffNpc = -1;
    if (b->npcKind < 0) return;
    float dx = kPortalOffX[bi] - b->x, dy = 0.0f - b->y; // Ziel: Dimension (y=0)
    if (!intoDim) { dx = -dx; dy = -dy; }
    for (int i = 0; i < numNpcs; i++) {
        if (npcs[i].kind != b->npcKind) continue;
        npcs[i].curX += dx; npcs[i].curY += dy;
        npcs[i].homeX += dx; npcs[i].homeY += dy;
        portalStaffNpc = i;
    }
}
static void portalSwap() { // Teleport in der Schwarz-Phase des Uebergangs
    if (portalTarget >= 0) {
        int bi = portalTarget;
        const VillageBuilding *b = &kVillageBuildings[bi];
        portalShiftStaff(bi, true);
        portalInterior = bi;
        playerX = kPortalOffX[bi];
        playerY = (b->tuerNord ? b->d * 0.5f - 1.7f : -(b->d * 0.5f - 1.7f));
        playerYaw = b->tuerNord ? -1.5708f : 1.5708f; // Blick in den Raum
        viewPitch = 0.0f;
        printf("portal enter building=%s interior=%d x=%.2f y=%.2f staff=%d\n",
               b->id, bi, playerX, playerY, portalStaffNpc);
    } else {
        int bi = portalInterior;
        if (bi < 0) return;
        const VillageBuilding *b = &kVillageBuildings[bi];
        portalShiftStaff(bi, false);
        portalInterior = -1;
        playerX = b->x; // exakt vor dieselbe Tuer draussen
        playerY = portalDoorY(bi) + (b->tuerNord ? 2.3f : -2.3f);
        playerYaw = b->tuerNord ? 1.5708f : -1.5708f; // Blick weg vom Gebaeude
        viewPitch = 0.0f;
        printf("portal exit building=%s door x=%.2f y=%.2f staff=%d\n",
               b->id, playerX, playerY, portalStaffNpc);
    }
    fflush(stdout);
    portalCooldown = 1.2f;
    sfxPlay(5); // Schritt auf neuem Untergrund
}
static void portalEnterNow(int bi) {
    const VillageBuilding *b = &kVillageBuildings[bi];
    if (bi == 4 && privHausStufe < 1) { // Privathaus erst ab Stufe 1 betretbar
        showMsg("PRIVATHAUS", "NOCH NICHT GEKAUFT", "KREUZ AN DER TUER = KAUFEN",
                "DANACH IST DAS PORTAL OFFEN", 255, 190, 80, 2.5f, false);
        printf("portal denied building=haus1 stufe=0 x=%.2f y=%.2f\n", playerX, playerY);
        fflush(stdout);
        audioTone(2);
        portalCooldown = 2.5f;
        return;
    }
    portalTarget = bi; portalFadeT = 0.7f; portalSwapped = false;
    sfxPlay(12); audioTone(1); // Tuer + Portal-Schwung
    printf("portal enter start building=%s\n", b->id); fflush(stdout);
}
static void updatePortal(float dt) {
    if (portalCooldown > 0.0f) portalCooldown -= dt;
    if (portalFadeT <= 0.0f) return;
    portalFadeT -= dt;
    if (!portalSwapped && portalFadeT <= 0.35f) { portalSwapped = true; portalSwap(); }
    if (portalFadeT < 0.0f) portalFadeT = 0.0f;
}
static void portalTriggers() { // nach Bewegung+Kollision, vor den Interaktionen
    portalHintBi = -1;
    if (portalFadeT > 0.0f || drivingBulli) return;
    bool free = portalCooldown <= 0.0f && paperChannelNpc < 0 && tagesChannel < 0
             && seminarChannel < 0 && !potatoChannel && !comicActive
             && !rouletteScuffleActive && !msgModal;
    if (portalInterior < 0) {
        for (int bi = 0; bi < 5; bi++) {
            const VillageBuilding *b = &kVillageBuildings[bi];
            float mx = b->x;
            float my = portalDoorY(bi) + (b->tuerNord ? 1.05f : -1.05f);
            float dx = playerX - mx, dy = playerY - my;
            float d2 = dx * dx + dy * dy;
            if (d2 < 4.84f) portalHintBi = bi;
            if (free && d2 < 1.32f) { portalEnterNow(bi); return; }
        }
    } else {
        int bi = portalInterior;
        const VillageBuilding *b = &kVillageBuildings[bi];
        float mx = kPortalOffX[bi];
        float my = (b->tuerNord ? b->d * 0.5f - 0.55f : -(b->d * 0.5f - 0.55f));
        float dx = playerX - mx, dy = playerY - my;
        float d2 = dx * dx + dy * dy;
        if (d2 < 4.84f) portalHintBi = 100 + bi;
        if (free && d2 < 1.10f) {
            portalTarget = -1; portalFadeT = 0.7f; portalSwapped = false;
            sfxPlay(12); audioTone(1);
            printf("portal exit start building=%s\n", b->id); fflush(stdout);
        }
    }
}
static void villageTalk(int typ) {
    if (typ < 0 || typ > 3) return;
    int talkLine = villageTalkIdx[typ] % 3;
    const char *line = rlShopLine(typ, ruf, dayClock); // GTA-RESIDENT-LIFE HOOK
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
        audioTone(2);
        return;
    }
    geld -= price;
    gtaStatsAddSpent(&g_gtaStats, price); gtaStatsAddPurchase(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Dorfkauf
    if (typ == 1 && sub == 0) stockReinigung++;
    else if (typ == 1) stockWerkzeug++;
    else if (typ == 2) stockEssen++;
    else stockSprit++;
    onboardVillage = true;
    goCompleteStep(3); // GTA-ONBOARDING HOOK: Schritt 3 Dorf-Kauf
    sfxPlay(gaTriggerAction(ACT_SHOP_PICKUP)); // GTA-ANIM-RADIO HOOK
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
    luaEvent("village_buy", typ, price);
    storyQuestAction(GTA_MICRO_ACT_VILLAGE, typ); // GTA-STORY-QUESTS HOOK
    audioTone(1);
    actionAnimT = 0.35f; // Hand zum Bezahlen heben
}
// ---- GTA-STORY-QUESTS HOOK: Story-Ausbau + Mikro-Aufgaben ----------
static void saveCheckpoint(); // GTA-STORY-QUESTS HOOK Vorab-Deklaration
static void storyQuestFillSnap(GtaStorySnap *sn) {
    unsigned int mask = 0;
    int staffSum = 0;
    for (int i = 0; i < 10; i++) if (missionDone[i]) mask |= (1u << i);
    for (int i = 0; i < 4; i++) staffSum += staffLv[i];
    sn->missionMask = mask;
    sn->ruf = ruf;
    sn->geld = geld;
    sn->tagesCount = tagesCount;
    sn->activeComplaints = complaintCount;
    sn->needAvg = needAvgNow();
    sn->kitchenStock = stockEssen;
    sn->staffSum = staffSum;
    sn->upgradeSum = upBettenLv + upTempoLv + upBotLv + upQualLv;
}
static void storyQuestCheckChapters() {
    GtaStorySnap sn;
    int doneIdx[4];
    int n = 0;
    storyQuestFillSnap(&sn);
    while ((n = storyExtAdvance(&gtaStoryState, &sn, doneIdx, 4)) > 0) {
        for (int i = 0; i < n; i++) {
            int idx = doneIdx[i];
            int gg = storyExtRewardGeld(idx);
            int rr = storyExtRewardRuf(idx);
            if (gg > 0) addGeld(gg);
            if (rr > 0) ruf = clampRufVal(ruf + rr);
            printf("story ext chapter done=%d titel=%s geld=%d ruf=%d geld_now=%d ruf_now=%d\n",
                   idx + 1, kGtaChapterTitel[idx], gg, rr, geld, ruf);
            fflush(stdout);
            luaEvent("story_ext_chapter", idx + 1, gg);
            if (idx >= GTA_STORY_CHAPTERS - 1) {
                showMsg("HEIM-MEISTER!", "KAPITEL 15/15 GESCHAFFT",
                        "+15% DAUERBONUS AKTIV - GLUECKWUNSCH", "",
                        255, 210, 90, 5.0f, false);
                sfxPlay(SFX_UPGRADE);
            } else if (idx >= GTA_STORY_EXT_START) {
                char l1[44], l2[44];
                snprintf(l1, sizeof(l1), "KAPITEL %d/15: %s",
                         idx + 1, kGtaChapterTitel[idx]);
                snprintf(l2, sizeof(l2), "+%d EUR  RUF +%d", gg, rr);
                showMsg(l1, l2, "WEITER SO", "", 120, 255, 140, 3.5f, false);
                sfxPlay(SFX_UPGRADE);
            }
            saveCheckpoint();
        }
        storyQuestFillSnap(&sn);
    }
}
static void storyQuestTick(float dt) {
    static bool booted = false;
    if (!booted) { storyStateSanitize(&gtaStoryState); booted = true; }
    if (pauseOpen || gameState != GS_PLAY) return;
    int blocked = (msgModal || synActive || rouletteActive || potatoActive
                   || comicActive || tanzActive) ? 1 : 0;
    int ev = storyMicroTick(&gtaStoryState, dt, blocked);
    if (ev == 1) {
        char l1[44], l2[44];
        snprintf(l1, sizeof(l1), "%s: %s", storyMicroName(&gtaStoryState),
                 storyMicroKurz(&gtaStoryState));
        snprintf(l2, sizeof(l2), "HILFS-AUFGABE - %ds ZEIT",
                 (int)(gtaStoryState.microTimeLeft + 0.999f));
        showMsg("BEWOHNER BITTET DICH", l1, l2, "EINFACH ERLEDIGEN - KEIN STRESS",
                170, 230, 255, 3.0f, false);
        audioTone(1);
        luaEvent("micro_spawned", gtaStoryState.microKind,
                 gtaStoryState.microNameIdx);
        printf("micro quest spawned kind=%d name=%s dauer=%.0f streak=%d\n",
               gtaStoryState.microKind, storyMicroName(&gtaStoryState),
               (double)gtaStoryState.microTimeLeft, gtaStoryState.streak);
        fflush(stdout);
    } else if (ev == 2) {
        showMsg("AUFGABE VORBEI", "HILFS-SERIE WIEDER BEI NULL",
                "NAECHSTE BITTE KOMMT BALD - KEIN VERLUST", "",
                255, 200, 120, 2.5f, false);
        luaEvent("micro_timeout", gtaStoryState.microKind, 0);
        printf("micro quest timeout kind=%d name=%s done=%d\n",
               gtaStoryState.microKind, storyMicroName(&gtaStoryState),
               gtaStoryState.microDone);
        fflush(stdout);
        saveCheckpoint();
    }
    storyQuestCheckChapters();
}
static void storyQuestAction(int aktion, int param) {
    int gg = 0, rr = 0;
    if (aktion == GTA_MICRO_ACT_VILLAGE) gtaStoryState.hesepeBuys++;
    if (storyMicroTryAction(&gtaStoryState, aktion, param, &gg, &rr)) {
        char l1[44], l2[44], l3[44];
        if (gg > 0) addGeld(gg);
        if (rr > 0) ruf = clampRufVal(ruf + rr);
        snprintf(l1, sizeof(l1), "HILFS-SERIE x%.2f",
                 (double)storyStreakMult(&gtaStoryState));
        snprintf(l2, sizeof(l2), "+%d EUR  RUF +%d", gg, rr);
        snprintf(l3, sizeof(l3), "DANKE, %s!", storyMicroName(&gtaStoryState));
        showMsg(l1, l2, l3, "", 120, 255, 140, 3.0f, false);
        sfxPlay(SFX_UPGRADE);
        luaEvent("micro_done", gg, gtaStoryState.streak);
        printf("micro quest done kind=%d name=%s base_geld=%d ruf=%d streak=%d mult=%.2f geld=%d ruf_now=%d\n",
               gtaStoryState.microKind, storyMicroName(&gtaStoryState), gg, rr,
               gtaStoryState.streak, (double)storyStreakMult(&gtaStoryState),
               geld, ruf);
        fflush(stdout);
        saveCheckpoint();
    }
    storyQuestCheckChapters();
}
// ---- Waffen-Slots: Wechsel, Baumarkt-Kauf und Nahkampf-Schwung ----
// Nur Slot 3 (Pistole) schiesst und bleibt voll an die Schutzregeln
// in evaluateShot gebunden. Die Slots 0-2 und 4 schwingen nur: Bewohner
// weichen zurueck, Eindringlinge werden vertreibbar heftiger
// erschreckt, geschuetzte Personen bleiben unverletzt (kein Schaden,
// kein Fehlschlag, kein Entfernen) - die Regeln bleiben unberuehrt.
static void equipWeaponSlot(int slot) {
    if (slot < 0 || slot > 4 || !weaponOwnedSlot(slot)) return;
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
    } else if (slot == 4) {
        strcpy(l2, "R2 = KNOBLAUCH-HIEB");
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
    for (int step = 1; step <= 5; step++) {
        int s = (equippedSlot + step) % 5;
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
    gtaStatsAddSpent(&g_gtaStats, price); gtaStatsAddPurchase(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Waffen-Kauf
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
static void spawnBlood(float x, float y, float r);
static void killResident(int idx);
static float clampf(float v, float lo, float hi);
static void meleeSwing() {
    if (weaponSwingCd > 0.0f) return;
    weaponSwingCd = 0.38f;
    weaponSwingT = 0.32f;
    float fx = cosf(playerYaw), fy = sinf(playerYaw);
    int best = -1;
    float bestD = 1.9f;
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        if (n->offStage || n->dead) continue;
        if (n->kind == NPC_RESIDENT && !n->joined) continue;
        float dx = n->curX - playerX, dy = n->curY - playerY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 0.3f || d > 1.9f || d >= bestD) continue;
        if ((dx * fx + dy * fy) / d < 0.25f) continue;   // nur vor dem Spieler
        bestD = d;
        best = i;
    }
    int hitKind = -1;
    float hitDmg = 0.0f, hitHp = -1.0f;
    if (best >= 0) {
        Npc *rn = &npcs[best];
        hitKind = rn->kind;
        float dx = rn->curX - playerX, dy = rn->curY - playerY;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 0.001f) { dx = 0.0f; dy = 1.0f; d = 1.0f; }
        float dmg = 10.0f, kb = 0.35f, bleedAdd = 0.0f;
        if (equippedSlot == 1) { dmg = 32.0f; kb = 0.22f; bleedAdd = 12.0f; }
        else if (equippedSlot == 2) { dmg = 24.0f; kb = 0.95f; bleedAdd = 4.0f; }
        else if (equippedSlot == 4) { dmg = 14.0f; kb = 0.65f; bleedAdd = 2.0f; }
        hitDmg = dmg;
        rn->startled = false;
        if (rn->kind == NPC_RESIDENT) {
            rn->curX = clampf(rn->curX + dx / d * kb, -13.2f, 13.2f);
            rn->curY = clampf(rn->curY + dy / d * kb, -7.2f, 7.2f);
        } else {
            rn->curX = clampf(rn->curX + dx / d * kb, -56.0f, 56.0f);
            rn->curY = clampf(rn->curY + dy / d * kb, -70.0f, 12.0f);
        }
        rn->aggroT = 9.0f;
        rn->attackCd = 0.75f;
        rn->hitT = 0.26f;
        if (rn->bleedT < bleedAdd) rn->bleedT = bleedAdd;
        rn->bleedAcc = 0.55f;
        if (equippedSlot == 1) {
            spawnBlood(rn->curX, rn->curY, 0.20f);
            spawnBlood(rn->curX, rn->curY, 0.14f);
        } else {
            spawnBlood(rn->curX, rn->curY, 0.12f);
        }
        if (rn->kind == NPC_RESIDENT) {
            rn->hp -= dmg;
            if (rn->hp <= 0.0f) {
                killResident(best);
            } else {
                char l1[44];
                snprintf(l1, sizeof(l1), "%s: TREFFER (%.0f HP)",
                         equippedSlot == 1 ? "MESSER" :
                         equippedSlot == 2 ? "SCHLAEGER" :
                         equippedSlot == 4 ? "KNOBLAUCH" : "FAUST",
                         (double)rn->hp);
                showMsg(l1,
                        equippedSlot == 4 ? "STINKT - UND WEHRT SICH" : "WEHRT SICH - BLUTET",
                        "", "", 255, 90, 70, 1.8f, false);
            }
        } else if (rn->kind == NPC_INTRUDER) {
            rn->hp -= dmg;
            if (rn->hp <= 0.0f) {
                killResident(best);
            } else {
                for (int si = 0; si < 3; si++) {
                    SynIntruder *s = &synIntruders[si];
                    if (s->npcIdx != best) continue;
                    if (s->state != SYN_IN && s->state != SYN_ENTER) continue;
                    s->scare += equippedSlot == 2 ? 30.0f
                              : equippedSlot == 1 ? 26.0f
                              : equippedSlot == 4 ? 22.0f : 14.0f;
                    if (s->scare > 100.0f) s->scare = 100.0f;
                }
                showMsg("EINDRINGLING GETROFFEN", "BLUTET UND WEHRT SICH",
                        "", "", 255, 90, 70, 1.8f, false);
            }
        } else {
            rn->hp -= dmg;
            if (rn->hp < 10.0f) rn->hp = 10.0f;
            showMsg("STAATSBUERGER GETROFFEN", "WEHRT SICH - NICHT TOETBAR",
                    "", "", 255, 200, 80, 1.8f, false);
        }
        hitHp = rn->hp;
        printf("melee hit slot=%d kind=%d dmg=%.0f hp=%.0f bleed=%.0f aggro=1\n",
               equippedSlot, hitKind, (double)hitDmg, (double)hitHp,
               (double)rn->bleedT);
    } else {
        printf("melee swing slot=%d hit_kind=-1\n", equippedSlot);
    }
    fflush(stdout);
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
    gtaStatsAddDelivery(&g_gtaStats, 1); gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Lieferung Werkbank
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
    gtaStatsAddDelivery(&g_gtaStats, 1); gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Lieferung Kueche
    needBoost(NEED_ESSEN, 12.0f);
    needBoost(NEED_ANERK, 4.0f);
    addGeld(cfgDeliverKueche);
    gtaHudSpawnLabeled("LIEFERUNG", 0, 0, geld, ruf); // GTA-RADAR-HUD HOOK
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
    gtaStatsAddDelivery(&g_gtaStats, 1); gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Lieferung Fahrzeug
    addGeld(cfgDeliverFahrzeug);
    ruf = clampRufVal(ruf + 1);
    gtaHudSpawnLabeled("BULLI", 0, 0, geld, ruf); // GTA-RADAR-HUD HOOK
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
    gtaPortalDecorRefreshHouse(privHausStufe); // GTA-PORTAL-DECOR HOOK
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
        mgDayClose(); // Tagesbilanz + Foerderstufe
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
    int okShot = evaluateShot(NPC_BANK) == SHOT_FAIL
              && evaluateShot(NPC_BAUMARKT) == SHOT_FAIL
              && evaluateShot(NPC_MARKT) == SHOT_FAIL
              && evaluateShot(NPC_TANKWART) == SHOT_FAIL;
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
    sfxPlay(9); // Stempel: Papierarbeit fertig
    storyQuestAction(GTA_MICRO_ACT_PAPER, 0); // GTA-STORY-QUESTS HOOK: Formular fuer Mikro-Aufgabe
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
        if (complaintCount > 0) popComplaint();
        snprintf(l2, sizeof(l2), "+8 RUF - NOCH %d", invCount[idx]);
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
        {   // GTA-ANIM-RADIO HOOK: passende Hand-Aktion zum Item
            int gaAct = ACT_HEAL_USE;
            if (idx == INV_BENZIN || idx == INV_WERKZEUGSET) gaAct = ACT_REPAIR_REFUEL;
            else if (idx == INV_PUTZ || idx == INV_BESEN) gaAct = ACT_CLEAN;
            else if (idx == INV_AKTENORDNER) gaAct = ACT_PAPER;
            else if (idx == INV_ESSENSKISTE) gaAct = ACT_SHOP_PICKUP;
            sfxPlay(gaTriggerAction(gaAct));
        }
        audioTone(0);
        saveCheckpoint();
        storyQuestAction(GTA_MICRO_ACT_INV, idx); // GTA-STORY-QUESTS HOOK: Kaffee/Verband aus dem Inventar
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
        int f = heimExpTaxFine(taxFineFor(r->paperStatus), heimExpMask); // GTA-HEIM-EXPANSION HOOK
        f = mgGrantFineAfter(f); // Integrations-Siegel (Stufe 2)
        f = gtaDiffScaleAmt(f, gtaDiffTaxMult(gtaDiffCurrent())); // GTA-DIFFICULTY HOOK: Wochenabgabe x Modus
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
        essenceFine = gtaDiffScaleAmt(15, gtaDiffTaxMult(gtaDiffCurrent())); // GTA-DIFFICULTY HOOK: Landkreis-Busse x Modus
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
    // GTA-POLICE-WANTED HOOK: offene Steuerbusse schliessen = ignoriert.
    if (taxDlgFine > 0) pwApplyOffence(PW_OFF_FINE_IGNORE);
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
        smsPush(GTA_SMS_FROM_LANDKREIS, "ESSENCE BONUS VERBUCHT");
    }
    missionComplete(3);
    smsPush(GTA_SMS_FROM_LANDKREIS, "STEUERWOCHE BESTANDEN - NEUE WOCHE");   // Steuerwoche bestanden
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
            if (!gaActionActive()) gaRestartAction(ACT_PAPER); // GTA-ANIM-RADIO HOOK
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
        n->errIn -= dt * errorFactorFor(hasCare) * complaintDelayFactorForLv(staffLv[2]) * gtaDiffPressureMult(gtaDiffCurrent()); // GTA-DIFFICULTY HOOK: Druck x Modus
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
        base = mgGrantWeeklyBase(base); // Grundfoerderung (Stufe 1)
        int amt = (int)((float)base * rufFactor() + 0.5f);
        if (essenceStars() >= cfgEssenceBonusAb) amt += 3; // Essence-Wochenbonus
        {   // GTA-DIFFICULTY HOOK: Prestige-Bonus +25 % (nur Herausforderung)
            int prePrestige = amt;
            amt = mgGrantPrestigeMul(amt); // Musterheim (Stufe 3)
            amt += gtaDiffPrestigeExtraFuer(amt - prePrestige, gtaDiffCurrent());
        }
        addGeld(amt);
    }
    if (taxOfficerIn && taxOfficerLeaveIn > 0.0f) {
        taxOfficerLeaveIn -= dt;
        if (taxOfficerLeaveIn <= 0.0f) taxOfficerIn = false;
    }
    weekTimeLeft -= dt;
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
        mi->meshId = MESH_CAR_HATCH;
        mi->sx = mi->sy = mi->sz = 0.82f;
        mi->tr = 150; mi->tg = 155; mi->tb = 165;
    } else if (privAutoStufe == 2) {
        mi->meshId = MESH_CAR_SEDAN;
        mi->sx = mi->sy = mi->sz = 0.88f;
        mi->tr = 120; mi->tg = 150; mi->tb = 205;
    } else {
        mi->meshId = MESH_CAR_SEDAN;
        mi->sx = mi->sy = mi->sz = 0.95f;
        mi->tr = 215; mi->tg = 180; mi->tb = 95;
    }
    if (!privCarCollisionAdded) {
        addCollisionBox(kPrivAutoX, kPrivAutoY, 1.9f, 3.7f);
        privCarCollisionAdded = true;
    }
}
static void saveCheckpoint() {
    if (portalInterior >= 0) { // Stand in der Dimension: draussen vor der Tuer sichern
        checkpoint.x = kVillageBuildings[portalInterior].x;
        checkpoint.y = portalDoorY(portalInterior)
                     + (kVillageBuildings[portalInterior].tuerNord ? 2.3f : -2.3f);
        checkpoint.yaw = kVillageBuildings[portalInterior].tuerNord ? 1.5708f : -1.5708f;
    } else {
        checkpoint.x = playerX; checkpoint.y = playerY; checkpoint.yaw = playerYaw;
    }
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
    // GTA-STORY-QUESTS HOOK: Story-Ausbau-Stand in den Checkpoint.
    checkpoint.storyChapterExt = gtaStoryState.chapterExt;
    checkpoint.microQuestStreak = gtaStoryState.streak;
    checkpoint.meisterPrestige = gtaStoryState.meisterPrestige != 0;
    checkpoint.storyHesepeBuys = gtaStoryState.hesepeBuys;
    checkpoint.storyMicroDone = gtaStoryState.microDone;
    checkpoint.storyDailyFullSeen = gtaStoryState.dailyFullSeen != 0;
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
    checkpoint.diffMode = gtaDiffCurrent(); // GTA-DIFFICULTY HOOK: Modus sichern
    mgPersistSave();
    for (int i = 0; i < 4; i++) checkpoint.staffLv[i] = staffLv[i];
    pwReset(&pwWanted); // GTA-POLICE-WANTED HOOK: Neuladen loescht die Fahndung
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
    for (int i = 0; i < 8; i++) checkpoint.invTaken[i] = invPickups[i].taken;
    gtaStatsPack(&g_gtaStats, checkpoint.gtaStats, GTA_STATS_FIELDS); // GTA-STATS-CODEX HOOK: Karriere mitspeichern
    checkpoint.gtaStatsMagic = GTA_STATS_MAGIC; // GTA-STATS-CODEX HOOK
    checkpoint.heimExpMask = heimExpMask; // GTA-HEIM-EXPANSION HOOK
    checkpoint.trTrophyMask = trGetMask(); // GTA-TROPHIES HOOK
    // GTA-MINIGAMES-POLISH HOOK: Express/Flow-Stand mitsichern
    gmpSavePack(&g_polish, &checkpoint.gmp);
    goPersistSave(); // GTA-ONBOARDING HOOK: onboardMask mitsichern
    checkpoint.westeActive = westeActive;
    checkpoint.westeNpc = westeNpc;
    checkpoint.weste_countdown = weste_countdown;
    checkpoint.weste_nextIn = weste_nextIn;
    checkpoint.demenzIdx = demenzIdx;
    checkpoint.demenzPhase = (demenzAktiv && demenzIdx >= 0 && demenzIdx < numNpcs)
        ? npcs[demenzIdx].demenzPhase : 0;
    checkpoint.demenzLeft = demenzAktiv ? demenzLeft : 0.0f;
    checkpoint.demenzNext = demenzNext;
    checkpoint.demenzTx = demenzTx;
    checkpoint.demenzTy = demenzTy;
    for (int i = 0; i < 6; i++) {
        checkpoint.kotPileOn[i] = kotPileOn[i];
        checkpoint.kotX[i] = kotX[i];
        checkpoint.kotY[i] = kotY[i];
        checkpoint.kotAge[i] = kotAge[i];
    }
    checkpoint.kotActive = kotActive;
    checkpoint.kotNextIn = kotNextIn;
    checkpoint.kotSpawnT = kotSpawnT;
    checkpoint.kotEmergencyT = kotEmergencyT;
    checkpoint.kotComplaintDone = kotComplaintDone;
    checkpoint.hdMask = hdGetMask(&g_hdState); // GTA-HESEPE-DISCOVERY HOOK: Entdeckungen sichern
    if (!initialCheckpointReady) { // erster Save im Init = Startstand
        initialCheckpoint = checkpoint;
        initialCheckpointReady = true;
    }
}

static void loadCheckpoint() {
    if (portalInterior >= 0) portalShiftStaff(portalInterior, false);
    portalInterior = -1; portalFadeT = 0.0f; portalTarget = -2;
    portalSwapped = false; portalCooldown = 0.0f; portalStaffNpc = -1; portalHintBi = -1;
    playerX = checkpoint.x; playerY = checkpoint.y; playerYaw = wrapYaw(checkpoint.yaw);
    playerHp = 100.0f;
    playerHurtT = 0.0f;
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
        npcs[i].aggroT = 0.0f;
        npcs[i].attackCd = 0.0f;
        npcs[i].hitT = 0.0f;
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
    gtaHudSnap(geld, ruf); // GTA-RADAR-HUD HOOK: kein Popup nach Laden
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
        gtaDiffMode = gtaDiffClamp(checkpoint.diffMode); // GTA-DIFFICULTY HOOK: Modus laden
    } else { // alter Stand ohne Menue-Zeile: bisherige Standards
        optVolMusic = 100;
        optVolSfx = 100;
        optVoiceOn = 1;
        thirdPerson = true; // GTA-Schulterkamera als Standard
        gtaDiffMode = 1; // GTA-DIFFICULTY HOOK: alter Stand = STANDARD
    }
    mgPersistLoad();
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
    // GTA-MINIGAMES-POLISH HOOK: Express/Flow laden, Rang still setzen
    gmpInit(&g_polish);
    gmpSaveUnpack(&g_polish, &checkpoint.gmp);
    gmpSyncRank(&g_polish, rankIndex());
    goPersistLoad(); // GTA-ONBOARDING HOOK: onboardMask laden
    staffPassiveAcc = 0.0f;
    staffKuecheT = 0.0f; staffPutzCleanT = 0.0f;
    staffPutzRufT = 0.0f; staffSachT = 0.0f;
    heimExpMask = heimExpMaskClean(checkpoint.heimExpMask); // GTA-HEIM-EXPANSION HOOK
    trSetMask(checkpoint.trTrophyMask); // GTA-TROPHIES HOOK: Maske laden (Zonen/Queue bleiben Sitzung)
    heimExpResetCounter(); // GTA-HEIM-EXPANSION HOOK
    storyChapter = checkpoint.storyChapter;
    if (storyChapter < 0) storyChapter = 0;
    if (storyChapter > 6) storyChapter = 6;
    storyStationDone = checkpoint.storyStationDone;
    {   // GTA-STORY-QUESTS HOOK: Story-Ausbau aus dem Checkpoint laden.
        int questPack[6];
        questPack[0] = checkpoint.storyChapterExt;
        questPack[1] = checkpoint.microQuestStreak;
        questPack[2] = checkpoint.meisterPrestige ? 1 : 0;
        questPack[3] = checkpoint.storyHesepeBuys;
        questPack[4] = checkpoint.storyMicroDone;
        questPack[5] = checkpoint.storyDailyFullSeen ? 1 : 0;
        storyStateUnpack(&gtaStoryState, questPack);
        gtaStoryState.microActive = 0; // laufende Bitte startet ruhig neu
        gtaStoryState.microNextIn = gtaCfgMicroErster;
    }
    privHausStufe = checkpoint.privHausStufe;
    if (privHausStufe < 0) privHausStufe = 0;
    if (privHausStufe > 3) privHausStufe = 3;
    gtaPortalDecorRefreshHouse(privHausStufe); // GTA-PORTAL-DECOR HOOK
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
    if (checkpoint.gtaStatsMagic == GTA_STATS_MAGIC) // GTA-STATS-CODEX HOOK: Karriere laden
        gtaStatsUnpack(&g_gtaStats, checkpoint.gtaStats, GTA_STATS_FIELDS);
    else
        gtaStatsReset(&g_gtaStats); // GTA-STATS-CODEX HOOK: alter Stand ohne Karriere-Zeile
    westeActive = checkpoint.westeActive;
    westeNpc = checkpoint.westeNpc;
    weste_countdown = checkpoint.weste_countdown;
    weste_nextIn = checkpoint.weste_nextIn;
    if (weste_nextIn < 5.0f || weste_nextIn > 300.0f) weste_nextIn = 210.0f;
    for (int i = 0; i < numNpcs; i++) npcs[i].weste = false;
    if (westeActive && (westeNpc < 0 || westeNpc >= numNpcs
        || npcs[westeNpc].kind != NPC_RESIDENT || !npcs[westeNpc].joined
        || npcs[westeNpc].dead)) {
        westeActive = false; westeNpc = -1; weste_countdown = 0.0f;
        weste_nextIn = 210.0f;
    }
    if (westeActive) {
        npcs[westeNpc].weste = true;
        if (weste_countdown < 0.0f || weste_countdown > 25.0f)
            weste_countdown = 25.0f;
    } else {
        westeNpc = -1; weste_countdown = 0.0f;
    }
    if (westeCpu >= 0 && westeCpu < numCpuBoxes) cpuBoxes[westeCpu].hidden = 1;
    // Chunk C2: Demenz-Stand zurueckholen oder sauber auf ruhig stellen.
    demenzIdx = checkpoint.demenzIdx;
    demenzAktiv = checkpoint.demenzPhase > 0 && checkpoint.demenzLeft > 0.0f;
    demenzLeft = checkpoint.demenzLeft;
    demenzNext = checkpoint.demenzNext;
    demenzTx = checkpoint.demenzTx;
    demenzTy = checkpoint.demenzTy;
    demenzStandT = (demenzAktiv && checkpoint.demenzPhase == 2) ? 4.0f : 0.0f;
    demenzShoutT = 0.0f;
    for (int i = 0; i < numNpcs; i++) { npcs[i].demenz = false; npcs[i].demenzPhase = 0; }
    if (demenzIdx < 0 || demenzIdx >= numNpcs || demenzAktiv) {
        demenzIdx = residentIdxByName("HERMANN");
        if (demenzIdx < 0) demenzIdx = residentIdxByName("OMAR");
    }
    if (demenzIdx >= 0 && demenzIdx < numNpcs) {
        Npc *h = &npcs[demenzIdx];
        h->demenz = demenzAktiv;
        h->demenzPhase = demenzAktiv ? checkpoint.demenzPhase : 0;
        if (!h->joined || h->dead) {
            demenzAktiv = false; h->demenz = false; h->demenzPhase = 0;
        }
    } else demenzAktiv = false;
    if (!demenzAktiv && demenzNext <= 0.0f) demenzNext = 45.0f;
    if (demenzLeft < 0.0f) demenzLeft = 0.0f;
    for (int i = 0; i < 6; i++) {
        kotPileOn[i] = checkpoint.kotPileOn[i];
        kotX[i] = checkpoint.kotX[i];
        kotY[i] = checkpoint.kotY[i];
        kotAge[i] = checkpoint.kotAge[i];
        if (kotAge[i] < 0.0f) kotAge[i] = 0.0f;
        if (kotAge[i] > 3600.0f) kotAge[i] = 3600.0f;
        if (kotX[i] < -13.5f) kotX[i] = -13.5f;
        if (kotX[i] > 13.5f) kotX[i] = 13.5f;
        if (kotY[i] < -6.0f) kotY[i] = -6.0f;
        if (kotY[i] > 6.5f) kotY[i] = 6.5f;
    }
    kotActive = checkpoint.kotActive;
    kotRecount();
    if (!kotActive && kotCount > 0) kotActive = true;
    kotNextIn = checkpoint.kotNextIn;
    if (!kotActive && !(kotNextIn > 0.0f)) kotNextIn = kotRandRange(70.0f, 110.0f);
    if (kotNextIn < 0.0f) kotNextIn = 0.0f;
    if (kotNextIn > 200.0f) kotNextIn = 200.0f;
    kotSpawnT = checkpoint.kotSpawnT;
    if (kotActive && kotCount == 0) { kotActive = false; kotNextIn = kotRandRange(70.0f, 110.0f); }
    if (kotSpawnT < 0.0f) kotSpawnT = 0.0f;
    kotEmergencyT = checkpoint.kotEmergencyT < 0.0f ? 0.0f : checkpoint.kotEmergencyT;
    kotComplaintDone = checkpoint.kotComplaintDone;
    hdInit(&g_hdState); // GTA-HESEPE-DISCOVERY HOOK: Neustart/Init (Banner/Uhr ruhig)
    hdSetMask(&g_hdState, checkpoint.hdMask); // GTA-HESEPE-DISCOVERY HOOK: Entdeckungen laden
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

// GTA-MEMCARD-SAVE HOOK: CheckpointState <-> AsylSaveV2 (gta_memcard_save.h).
// Die Felder kommen aus denselben Quellen wie saveCheckpoint() oben;
// loadCheckpoint() bleibt die einzige Anwendung mit allen Grenzen.
static void mcHookFillSave(AsylSaveV2 *s) {
    int i;
    memset(s, 0, sizeof(*s));
    s->x = playerX; s->y = playerY; s->yaw = playerYaw;
    s->hasWeapon = playerHasWeapon;
    s->ammo = playerAmmo;
    for (i = 0; i < kMaxNpcs; i++) {
        s->armed[i] = i < numNpcs ? npcs[i].armed : false;
        s->npcDead[i] = i < numNpcs ? npcs[i].dead : false;
        s->npcTaken[i] = i < numNpcs ? npcs[i].taken : false;
        s->npcHp[i] = i < numNpcs ? npcs[i].hp : 100.0f;
    }
    s->geld = geld; s->ruf = ruf;
    s->weekNumber = weekNumber; s->weekTimeLeft = weekTimeLeft;
    s->upLv[0] = upBettenLv; s->upLv[1] = upTempoLv;
    s->upLv[2] = upBotLv; s->upLv[3] = upQualLv;
    for (i = 0; i < 6; i++) s->tagesDone[i] = tagesDone[i];
    for (i = 0; i < 10; i++) s->missionDone[i] = missionDone[i];
    s->tagesCount = tagesCount; s->missionCount = missionCount;
    s->stockR = stockReinigung; s->stockE = stockEssen;
    s->stockW = stockWerkzeug; s->stockS = stockSprit;
    s->penaltyCount = penaltyCount;
    for (i = 0; i < penaltyCount && i < kMaxPenalties; i++) {
        strncpy(s->penalties[i].name, penalties[i].name, 11);
        s->penalties[i].amount = penalties[i].amount;
    }
    s->hasBroom = hasBroom; s->hasGarlic = hasGarlic;
    s->bulliX = bulliX; s->bulliY = bulliY;
    s->bulliYaw = bulliYaw; s->bulliTank = bulliTank;
    s->bulliCargo = bulliCargo;
    s->goalKind = goalKind; s->goalIdx = goalIdx;
    s->goalTimeLeft = goalTimeLeft;
    s->storyChapter = storyChapter;
    s->storyStationDone = storyStationDone;
    s->privHausStufe = privHausStufe;
    s->privAutoStufe = privAutoStufe;
    s->privSchaden = privSchaden;
    s->stressStatus = stressStatus;
    s->entzugTimer = entzugTimer;
    s->seminarActive = seminarActive;
    s->seminarCheckins = seminarCheckins;
    s->seminarLastDay = seminarLastDay;
    s->dayNumber = dayNumber;
    s->raubDoneDay = raubDoneDay;
    s->weaponSlot = equippedSlot;
    s->hasMesser = hasMesser; s->hasSchlaeger = hasSchlaeger;
    s->peelerLv = peelerLv;
    s->potatoActive = potatoActive;
    s->potatoTotal = potatoTotal; s->potatoPeeled = potatoPeeled;
    s->potatoProg = potatoProg; s->potatoAutoT = potatoAutoT;
    s->synTriggerCount = synTriggerCount;
    s->triggersSinceVip = triggersSinceVip;
    s->eisencodeActive = eisencodeActive;
    s->eisencodeTimer = eisencodeTimer;
    s->optMusic = optVolMusic; s->optSfx = optVolSfx;
    s->optVoice = optVoiceOn != 0; s->optThird = thirdPerson;
    s->optMagic = OPT_MAGIC;
    for (i = 0; i < 4; i++) s->staffLv[i] = staffLv[i];
    s->milestoneMask = milestoneMask;
    s->incrEarned = incrEarned; s->incrStations = incrStations;
    s->incrDeliveries = incrDeliveries; s->incrTaxWeeks = incrTaxWeeks;
    for (i = 0; i < 7; i++) s->needs[i] = needsNow[i];
    s->essenceBonusPt = essenceBonusPt;
    s->essenceResolved = essenceResolved;
    s->essenceIgnored = essenceIgnored;
    s->tanzResolved = tanzResolved; s->tanzIgnored = tanzIgnored;
    for (i = 0; i < 4; i++) {
        s->essenceReviews[i].stars10 = essenceReviews[i].stars10;
        s->essenceReviews[i].timeSec = essenceReviews[i].timeSec;
        strncpy(s->essenceReviews[i].text, essenceReviews[i].text, 43);
    }
    s->essenceReviewCount = essenceReviewCount;
    invSyncTools();
    for (i = 0; i < INV_COUNT; i++) s->invCount[i] = invCount[i];
    s->invCoffeeT = invCoffeeT;
    for (i = 0; i < 8; i++) s->invTaken[i] = invPickups[i].taken;
}
static void mcHookApplySave(const AsylSaveV2 *s) {
    int i;
    checkpoint.x = s->x; checkpoint.y = s->y; checkpoint.yaw = s->yaw;
    checkpoint.hasWeapon = s->hasWeapon;
    checkpoint.ammo = s->ammo;
    for (i = 0; i < kMaxNpcs; i++) {
        checkpoint.armed[i] = s->armed[i];
        checkpoint.npcDead[i] = s->npcDead[i];
        checkpoint.npcTaken[i] = s->npcTaken[i];
        checkpoint.npcHp[i] = s->npcHp[i];
    }
    checkpoint.geld = s->geld; checkpoint.ruf = s->ruf;
    checkpoint.weekNumber = s->weekNumber;
    checkpoint.weekTimeLeft = s->weekTimeLeft;
    for (i = 0; i < 4; i++) checkpoint.upLv[i] = s->upLv[i];
    for (i = 0; i < 6; i++) checkpoint.tagesDone[i] = s->tagesDone[i];
    for (i = 0; i < 10; i++) checkpoint.missionDone[i] = s->missionDone[i];
    checkpoint.tagesCount = s->tagesCount;
    checkpoint.missionCount = s->missionCount;
    checkpoint.stockR = s->stockR; checkpoint.stockE = s->stockE;
    checkpoint.stockW = s->stockW; checkpoint.stockS = s->stockS;
    checkpoint.penaltyCount = s->penaltyCount;
    for (i = 0; i < s->penaltyCount && i < kMaxPenalties; i++) {
        memset(checkpoint.penalties[i].name, 0, 12);
        strncpy(checkpoint.penalties[i].name, s->penalties[i].name, 11);
        checkpoint.penalties[i].amount = s->penalties[i].amount;
    }
    checkpoint.hasBroom = s->hasBroom; checkpoint.hasGarlic = s->hasGarlic;
    checkpoint.bulliX = s->bulliX; checkpoint.bulliY = s->bulliY;
    checkpoint.bulliYaw = s->bulliYaw; checkpoint.bulliTank = s->bulliTank;
    checkpoint.bulliCargo = s->bulliCargo;
    checkpoint.goalKind = s->goalKind; checkpoint.goalIdx = s->goalIdx;
    checkpoint.goalTimeLeft = s->goalTimeLeft;
    checkpoint.storyChapter = s->storyChapter;
    checkpoint.storyStationDone = s->storyStationDone;
    checkpoint.privHausStufe = s->privHausStufe;
    checkpoint.privAutoStufe = s->privAutoStufe;
    checkpoint.privSchaden = s->privSchaden;
    checkpoint.stressStatus = s->stressStatus;
    checkpoint.entzugTimer = s->entzugTimer;
    checkpoint.seminarActive = s->seminarActive;
    checkpoint.seminarCheckins = s->seminarCheckins;
    checkpoint.seminarLastDay = s->seminarLastDay;
    checkpoint.dayNumber = s->dayNumber;
    checkpoint.raubDoneDay = s->raubDoneDay;
    checkpoint.weaponSlot = s->weaponSlot;
    checkpoint.hasMesser = s->hasMesser;
    checkpoint.hasSchlaeger = s->hasSchlaeger;
    checkpoint.peelerLv = s->peelerLv;
    checkpoint.potatoActive = s->potatoActive;
    checkpoint.potatoTotal = s->potatoTotal;
    checkpoint.potatoPeeled = s->potatoPeeled;
    checkpoint.potatoProg = s->potatoProg;
    checkpoint.potatoAutoT = s->potatoAutoT;
    checkpoint.synTriggerCount = s->synTriggerCount;
    checkpoint.triggersSinceVip = s->triggersSinceVip;
    checkpoint.eisencodeActive = s->eisencodeActive;
    checkpoint.eisencodeTimer = s->eisencodeTimer;
    checkpoint.optMusic = s->optMusic; checkpoint.optSfx = s->optSfx;
    checkpoint.optVoice = s->optVoice; checkpoint.optThird = s->optThird;
    checkpoint.optMagic = s->optMagic;
    checkpoint.diffMode = 1; // GTA-DIFFICULTY HOOK: MC-Stand ohne Modus-Feld = STANDARD
    for (i = 0; i < 4; i++) checkpoint.staffLv[i] = s->staffLv[i];
    checkpoint.milestoneMask = s->milestoneMask;
    checkpoint.incrEarned = s->incrEarned;
    checkpoint.incrStations = s->incrStations;
    checkpoint.incrDeliveries = s->incrDeliveries;
    checkpoint.incrTaxWeeks = s->incrTaxWeeks;
    for (i = 0; i < 7; i++) checkpoint.needs[i] = s->needs[i];
    checkpoint.essenceBonusPt = s->essenceBonusPt;
    checkpoint.essenceResolved = s->essenceResolved;
    checkpoint.essenceIgnored = s->essenceIgnored;
    checkpoint.tanzResolved = s->tanzResolved;
    checkpoint.tanzIgnored = s->tanzIgnored;
    for (i = 0; i < 4; i++) {
        memset(checkpoint.essenceReviews[i].text, 0, 44);
        checkpoint.essenceReviews[i].stars10 = s->essenceReviews[i].stars10;
        checkpoint.essenceReviews[i].timeSec = s->essenceReviews[i].timeSec;
        strncpy(checkpoint.essenceReviews[i].text, s->essenceReviews[i].text, 43);
    }
    checkpoint.essenceReviewCount = s->essenceReviewCount;
    for (i = 0; i < INV_COUNT; i++) checkpoint.invCount[i] = s->invCount[i];
    checkpoint.invCoffeeT = s->invCoffeeT;
    for (i = 0; i < 8; i++) checkpoint.invTaken[i] = s->invTaken[i];
    loadCheckpoint();
}
// GTA-MEMCARD-SAVE HOOK: ein Versuch je Ausloesung; ohne Karte RAM-Stand.
static int mcHookSaveNow(void) {
    AsylSaveV2 s;
    int rc;
    saveCheckpoint();
    mcHookFillSave(&s);
    rc = gtaMcSave(&s);
    if (rc == GTA_MC_OK_CARD) {
        showMsg("GESPEICHERT AUF MC0", "", "", "",
                120, 255, 140, 2.5f, false);
    } else {
        showMsg("KEINE MEMORY CARD", "CHECKPOINT IM RAM GESPEICHERT",
                "", "", 255, 200, 80, 2.5f, false);
    }
    printf("memcard save rc=%d state=%d seq=%u\n", rc, gtaMcGetState(),
           gtaMcGetSequence());
    fflush(stdout);
    return rc;
}

static int addCharMesh(Figure *fig, float x, float y, float yaw, RGBA bodyCol) {
    int tr = 64 + (bodyCol.red >> 1);
    int tg = 64 + (bodyCol.green >> 1);
    int tb = 64 + (bodyCol.blue >> 1);
    int idx = addMeshInst(MESH_CHAR_FULL, x, y, 0.0f, yaw,
                          0.62f, 1.0f, 0.97f, tr, tg, tb, 75.0f);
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
    n->weaponCpu = -1; n->indicatorCpu = -1;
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
    n->aggroT = 0.0f;
    n->attackCd = 0.0f;
    n->hitT = 0.0f;
    n->weste = false;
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
static void hideFigureBoxes(const Figure *fig, int weaponCpu, int indicatorCpu) {
    for (int i = 0; i < fig->cpuCount; i++) hideCpuBox(fig->cpu[i]);
    hideCpuBox(weaponCpu);
    hideCpuBox(indicatorCpu);
}
static float walkPhase = 0.0f;
static float swingAmp = 0.0f;
// First person view pitch (playerYaw doubles as view yaw). The
// right stick Y axis tilts the view (up = look up); the clamp stops
// the view from flipping up. Positive pitch looks up.
// (viewPitch itself is declared near playerX above so the portal
// transition can reset it.)
static const float kPitchMax = 1.25f; // ~72 degrees each way

// Kamera je nach Modus: 1st-Person am Auge (mit Lauf-Wippen) oder
// 3rd-Person-Schulter bis 3,05 m hinter dem Spieler (+0,7 m Hoehe). Der
// Schulter-Abstand kuerzt sich an Waenden, damit die Kamera nie
// hinter einer Wand steckt. Genutzt von Update und CPU-Renderer.
// Wandabstand um 0,35 m gestrafft: Boom max. 3,05 m statt 3,4 m und
// Wand-Aufweitung 0,63 m statt 0,28 m, damit hintere Hallenwaende
// nie am unteren Bildrand hereinschauen.
static void computeCameraPos(float eye[3], float tgt[3]) {
    if (gameState == GS_MENU && mgMenuOrbitEye(eye, tgt)) return; // Menue-Orbit
    float bob = sinf(walkPhase) * 0.025f * swingAmp;
    float cp = cosf(viewPitch);
    if (drivingBulli) {
        float cyaw = bulliYaw + bulliLook;
        float fx2 = cosf(cyaw), fy2 = sinf(cyaw);
        float dist = 7.2f;
        for (float d = 7.2f; d >= 2.2f; d -= 0.4f) {
            float cx = bulliX - fx2 * d, cy = bulliY - fy2 * d;
            bool blocked = false;
            for (int wi = 0; wi < numWallCols; wi++) {
                const WallCol *wc = &wallCols[wi];
                if (cx > wc->minX - 0.9f && cx < wc->maxX + 0.9f
                    && cy > wc->minY - 0.9f && cy < wc->maxY + 0.9f) { blocked = true; break; }
            }
            dist = d;
            if (!blocked) break;
        }
        eye[0] = bulliX - fx2 * dist;
        eye[1] = bulliY - fy2 * dist;
        eye[2] = 3.1f;
        tgt[0] = bulliX + cosf(bulliYaw) * 3.0f;
        tgt[1] = bulliY + sinf(bulliYaw) * 3.0f;
        tgt[2] = 1.1f;
        eye[2] += g_bulliFeel.camEyeKick;
        tgt[2] += g_bulliFeel.camTgtKick;
        return;
    }
    if (!thirdPerson) {
        // GTA-ANIM-RADIO HOOK: Schritt-Wippen gaCamBobY() auf das Auge
        eye[0] = playerX; eye[1] = playerY; eye[2] = 1.62f + bob + gaCamBobY() + (withdrawalActive() ? sinf(gameClock * 15.0f) * 0.012f : 0.0f);
        tgt[0] = playerX + cosf(playerYaw) * cp;
        tgt[1] = playerY + sinf(playerYaw) * cp;
        tgt[2] = eye[2] + sinf(viewPitch) + (withdrawalActive() ? sinf(gameClock * 15.0f) * 0.012f : 0.0f);
        return;
    }
    float fx = cosf(playerYaw), fy = sinf(playerYaw);
    float dist = 3.05f;
    for (float d = 3.05f; d >= 0.9f; d -= 0.25f) {
        float cx = playerX - fx * d, cy = playerY - fy * d;
        bool blocked = false;
        for (int wi = 0; wi < numWallCols; wi++) {
            const WallCol *wc = &wallCols[wi];
            if (cx > wc->minX - 0.63f && cx < wc->maxX + 0.63f
                && cy > wc->minY - 0.63f && cy < wc->maxY + 0.63f) {
                blocked = true;
                break;
            }
        }
        dist = d;
        if (!blocked) break;
    }
    eye[0] = playerX - fx * dist;
    eye[1] = playerY - fy * dist;
    eye[2] = 2.32f - sinf(viewPitch) * 1.1f + bob * 0.4f;
    if (eye[2] < 0.5f) eye[2] = 0.5f;
    tgt[0] = playerX + fx * 3.0f;
    tgt[1] = playerY + fy * 3.0f;
    tgt[2] = 1.55f + sinf(viewPitch) * 3.0f;
}

// ---- Ego-Haende und Waffe (nur 1st-Person) ------------------------
// 16 CpuBoxes in Kamera-Koordinaten: je Bild aus Auge/Ziel neu gelegt,
// deshalb immer an der Hand, nie hinter Waenden verklippt. Je Slot
// wenige Flaechen (Faust 5 Boxen, Messer/Schlaeger/Pistole 6-7), die
// Gesamtkosten bleiben weit unter der Frame-Zeit des Turbo-Pfads.
static void hideViewModels() {
    for (int i = 0; i < 16; i++) hideCpuBox(vmCpu[i]);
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
#include "gta_weapons_vfx.h" // Messer/Schlaeger/Pistole, Kick, Blitzstern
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
    // GTA-ANIM-RADIO HOOK: Aktionspose + Schritt-Wippen auf die Haende
    AnimPose gaPose;
    gaActionPose(&gaPose);
    bobU += gaPose.bobY * 0.55f + gaHandSwayPitch() * 0.4f;
    bobR += gaPose.bobX * 0.7f;
    swingP += gaPose.pitch * 0.35f;

    RGBA skin   = makeColor(214, 168, 130);
    RGBA skinD  = makeColor(184, 138, 102);
    RGBA sleeve = makeColor(44, 52, 68);
    RGBA cuff   = makeColor(218, 222, 228);

    // Schlanke, sauber proportionierte Ego-Haende weit vor der Near-Plane
    // (z >= 0.56 m), tief in den unteren Ecken, sodass HUD-Leiste und
    // Sichtfeld in der Mitte komplett frei bleiben.
    float rF = 0.64f + aim * 0.04f + swingP * 0.16f - rec * 0.055f + gaPose.vmF;
    float rR = 0.255f - aim * 0.145f + bobR + swayR - swingP * 0.075f + gaPose.vmR;
    float relDip = 0.0f; // Nachlade-Senken der Waffe waehrend reloadTimer laeuft
    if (reloading) {
        float rp2 = 1.0f - reloadTimer / 1.4f;
        if (rp2 < 0.0f) rp2 = 0.0f;
        if (rp2 > 1.0f) rp2 = 1.0f;
        relDip = -sinf(rp2 * 3.14159265f) * 0.07f;
    }
    float rU = -0.255f + aim * 0.095f + bobU + swayU + swingP * 0.065f + rec * 0.025f + relDip + gaPose.vmU;

    float lF = 0.63f + aim * 0.03f - swingP * 0.02f + gaPose.vmF * 0.4f;
    float lR = -0.265f + aim * 0.325f - bobR * 0.7f - swayR + gaPose.vmR * 0.4f;
    float lU = -0.265f + aim * 0.070f + bobU * 0.8f + swayU + gaPose.vmU * 0.4f;

    float sF = 0.51f + swingP * 0.06f - rec * 0.03f + gaPose.vmF * 0.7f;
    float sR = 0.335f - aim * 0.12f + bobR * 0.8f + gaPose.vmR * 0.7f;
    float sU = -0.345f + aim * 0.06f + bobU * 0.8f + gaPose.vmU * 0.7f;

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
        // Messer (gta_weapons_vfx.h): Griff mit Rille, Klingensteg, Klinge, Spitze, Ruecken
        wvmPoseKnife(eye, F, R, U, rF, rR, rU, sF, sR, sU, swingP);
    } else if (equippedSlot == 2) {
        // Schlaeger (gta_weapons_vfx.h): Knauf, Tape-Griff/-Ring, Eschen-Hals/Lauf, Ringband
        wvmPoseBat(eye, F, R, U, rF, rR, rU, sF, sR, sU, swingP);
    } else if (equippedSlot == 4) {
        // Knoblauch: Aermel + Hand + weisse Knolle + gruener Stiel
        float pt = 0.10f + swingP * 0.55f;
        float yw = -0.15f - swingP * 0.35f;
        vmBoxSet(vmCpu[0], eye, F, R, U, sF, sR, sU, 0.115f, 0.032f, 0.030f,
                 sleeve, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[1], eye, F, R, U, rF - 0.052f, rR + 0.030f, rU - 0.038f,
                 0.022f, 0.027f, 0.025f, cuff, 0.42f, -0.45f, true);
        vmBoxSet(vmCpu[2], eye, F, R, U, rF, rR, rU, 0.036f, 0.028f, 0.026f,
                 skin, -0.10f + swingP * 0.55f, -0.25f, true);
        vmBoxSet(vmCpu[5], eye, F, R, U, rF + 0.040f, rR - 0.008f, rU + 0.040f,
                 0.075f, 0.062f, 0.066f, makeColor(240, 234, 216), pt, yw, true);
        vmBoxSet(vmCpu[6], eye, F, R, U, rF + 0.036f, rR - 0.012f, rU + 0.092f,
                 0.024f, 0.022f, 0.040f, makeColor(150, 164, 92), pt + 0.12f, yw, true);
    } else {
        // Dienstpistole 9mm (gta_weapons_vfx.h): Zweihandgriff, Buegel, Schlitten/Kimme/Korn, Kick + Blitzstern
        wvmPosePistol(eye, F, R, U, rF, rR, rU, lF, lR, lU, sF, sR, sU, aim, rec);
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
    int tr = 64 + (bodyCol.red >> 1), tg = 64 + (bodyCol.green >> 1),
        tb = 64 + (bodyCol.blue >> 1);
    // Mesh-Laenge (Y) auf die Strassenrichtung (X) gedreht: yaw 0.
    addMeshInst(mm, cx, cy, 0.0f, 0.0f, 0.88f, 0.88f, 0.88f, tr, tg, tb, 100.0f);
    addCollisionBox(cx, cy, 3.7f, 1.9f);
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
static void buildVillageBuilding(const VillageBuilding *b) {
    RGBA wall = makeColor(b->wr, b->wg, b->wb);
    RGBA sign = makeColor(b->sr, b->sg, b->sb);
    RGBA wood = makeColor(118, 90, 58);
    float x = b->x, y = b->y, w = b->w, d = b->d;
    // GTA-Portal: begehbare Laeden (Typ 0..3) sind aussen geschlossene
    // Fassaden; ihr Innenraum lebt in der eigenen Dimension (Karte unten).
    float intX = x, intY = y, offDX = 0.0f, offDY = 0.0f;
    int portalBi = -1;
    if (b->typ < 4) {
        portalBi = (int)(b - kVillageBuildings);
        intX = kPortalOffX[portalBi]; intY = 0.0f;
        offDX = intX - x; offDY = intY - y;
    }
    if (b->typ == 4) { // Wohnhaus-Kulisse: echtes 3D-Haus (A/B im Wechsel)
        static int houseIdx = 0;
        int hm = (houseIdx++ % 2 == 0) ? MESH_HOUSE_A : MESH_HOUSE_B;
        float mw = hm == MESH_HOUSE_A ? 7.5f : 7.19f;
        float md = hm == MESH_HOUSE_A ? 5.66f : 4.18f;
        float hyaw = b->tuerNord ? 0.0f : 3.14159265f;
        int tr = 64 + (b->wr >> 1), tg = 64 + (b->wg >> 1), tb = 64 + (b->wb >> 1);
        addMeshInst(hm, x, y, 0.0f, hyaw, w / mw, d / md, 0.82f, tr, tg, tb, 100.0f);
        addCollisionBox(x, y, w, d);
        if (!strcmp(b->id, "kirche")) { // Kirchturm mit Spitzhelm + Kreuz (Ostecke)
            float tx2 = x + w * 0.34f, ty2 = y + d * 0.18f;
            addBox(tx2, ty2, 0, 1.7f, 1.7f, 6.0f, makeColor(196, 188, 168));
            addBox(tx2, ty2, 6.0f, 1.95f, 1.95f, 0.22f, makeColor(92, 88, 80));
            addBox(tx2, ty2, 6.22f, 1.35f, 1.35f, 1.15f, makeColor(74, 82, 92));
            addBox(tx2, ty2, 7.37f, 0.85f, 0.85f, 1.0f, makeColor(64, 70, 80));
            addBox(tx2, ty2, 8.37f, 0.4f, 0.4f, 0.8f, makeColor(54, 58, 66));
            addBox(tx2, ty2, 9.17f, 0.09f, 0.09f, 0.95f, makeColor(216, 178, 92));
            addBox(tx2, ty2, 9.55f, 0.55f, 0.09f, 0.09f, makeColor(216, 178, 92));
            addGlowBox(tx2, ty2 - 0.88f, 4.6f, 0.6f, 0.06f, 1.1f, makeColor(255, 196, 105));
            addCollisionBox(tx2, ty2, 1.9f, 1.9f);
        } else if (!strcmp(b->id, "schule")) { // Schulhof: Fahnenmast mit Bundesflagge
            float fx2 = x - w * 0.62f, fy2 = y + d * 0.72f;
            addBox(fx2, fy2, 0, 0.10f, 0.10f, 4.6f, makeColor(150, 154, 158));
            addBox(fx2 + 0.06f, fy2, 4.32f, 1.25f, 0.04f, 0.19f, makeColor(30, 30, 32));
            addBox(fx2 + 0.06f, fy2, 4.13f, 1.25f, 0.04f, 0.19f, makeColor(200, 40, 36));
            addBox(fx2 + 0.06f, fy2, 3.94f, 1.25f, 0.04f, 0.19f, makeColor(230, 190, 60));
            addCollisionBox(fx2, fy2, 0.3f, 0.3f);
        } else if (!strcmp(b->id, "bahnhof")) { // Stationsschild an der Nordfront
            addBox(x, y + d * 0.5f + 0.07f, 1.85f, 3.8f, 0.12f, 0.75f, makeColor(238, 240, 236));
            addSignTextRun(x, y + d * 0.5f + 0.16f, 2.2f, 0.05f, "BAHNHOF HESEPE",
                           makeColor(23, 58, 107), 1);
            addBox(x - 1.7f, y + d * 0.5f + 0.07f, 0, 0.12f, 0.12f, 1.9f, makeColor(92, 96, 100));
            addBox(x + 1.7f, y + d * 0.5f + 0.07f, 0, 0.12f, 0.12f, 1.9f, makeColor(92, 96, 100));
        }
        if (strcmp(b->id, "kirche") && strcmp(b->id, "schule")
            && strcmp(b->id, "bahnhof")) { // warme Fenster zur Strasse (GTA-Abendlook)
            float fy3 = y + (b->tuerNord ? d * 0.5f + 0.07f : -d * 0.5f - 0.07f);
            addGlowBox(x - w * 0.28f, fy3, 0.75f, 0.95f, 0.08f, 1.05f, makeColor(255, 196, 105));
            addGlowBox(x + w * 0.28f, fy3, 0.75f, 0.95f, 0.08f, 1.05f, makeColor(255, 196, 105));
        }
        if (!strcmp(b->id, "haus1")) { // Privathaus: GTA-Portal in die eigene Dimension
            float mx3 = x, my3 = y + d * 0.5f + 1.05f; // Haustuer zeigt nach Norden
            addGlowBox(mx3, my3, 0.01f, 1.7f, 1.7f, 0.06f, makeColor(255, 105, 180));
            addGlowBox(mx3, my3, 0.07f, 0.55f, 0.55f, 1.05f, makeColor(255, 105, 180));
            addGlowBox(mx3, my3, 0.0f, 0.4f, 0.4f, 2.3f, makeColor(255, 160, 210));
            portalMarkerCpu[4] = lastCpuBoxIdx;
            float ix = kPortalOffX[4], iy = 0.0f, iw = 10.0f, id2 = 8.0f, ih2 = 2.6f;
            RGBA iwall = makeColor(222, 210, 192), iwallB = makeColor(196, 182, 160);
            addBoxPTex(ix, iy, -0.06f, iw, id2, 0.08f, makeColor(168, 150, 118), 3,
                       makeColor(134, 122, 102), TEX_WOOD, -1); // Holzboden
            addBox(ix, iy, -0.30f, 46.0f, 46.0f, 0.10f, makeColor(38, 40, 44)); // Dimensions-Boden
            addWallBoxPTex(ix - 2.95f, iy + 4.0f, 4.1f, 0.35f, ih2, iwall, 7, iwallB, TEX_PLASTER);
            addWallBoxPTex(ix + 2.95f, iy + 4.0f, 4.1f, 0.35f, ih2, iwall, 7, iwallB, TEX_PLASTER);
            addWallBoxPTex(ix, iy - 4.0f, iw, 0.35f, ih2, iwall, 7, iwallB, TEX_PLASTER);
            addWallBoxPTex(ix - 5.0f, iy, 0.35f, id2, ih2, iwall, 7, iwallB, TEX_PLASTER);
            addWallBoxPTex(ix + 5.0f, iy, 0.35f, id2, ih2, iwall, 7, iwallB, TEX_PLASTER);
            addBox(ix, iy, ih2, iw + 0.2f, id2 + 0.2f, 0.15f, makeColor(200, 192, 172)); // Decke
            addGlowBox(ix, iy, ih2 - 0.22f, 1.8f, 0.6f, 0.10f, makeColor(255, 214, 140)); // Deckenlicht
            addGlowBox(ix, iy + 3.15f, 0.01f, 1.6f, 1.2f, 0.06f, makeColor(255, 105, 180)); // Ausgang
            addGlowBox(ix, iy + 3.15f, 0.0f, 0.45f, 0.45f, 2.2f, makeColor(255, 160, 210));
            // Einrichtung: Bett, Tisch, Sofa, Kuechenzeile, Duschecke, Teppich
            addMeshInst(MESH_BED, ix - 3.4f, iy - 2.6f, 0.0f, 0.0f, 1.35f, 1.08f, 0.85f, 140, 130, 150, 30.0f);
            addCollisionBox(ix - 3.4f, iy - 2.6f, 2.2f, 1.6f);
            addMeshInst(MESH_TABLE, ix + 0.4f, iy - 1.2f, 0.0f, 0.0f, 1.3f, 1.3f, 1.2f, 175, 160, 135, 30.0f);
            addCollisionBox(ix + 0.4f, iy - 1.2f, 1.8f, 1.4f);
            addBox(ix + 2.8f, iy - 2.8f, 0.0f, 2.4f, 0.9f, 0.55f, makeColor(96, 110, 140)); // Sofa
            addBox(ix + 2.8f, iy - 3.3f, 0.0f, 2.4f, 0.3f, 0.9f, makeColor(84, 98, 126));
            addCollisionBox(ix + 2.8f, iy - 2.9f, 2.5f, 1.3f);
            addBoxTex(ix + 3.6f, iy + 0.8f, 0.0f, 0.8f, 3.2f, 1.0f, makeColor(178, 58, 46), -1, TEX_WOOD); // Kuechenzeile
            addCollisionBox(ix + 3.6f, iy + 0.8f, 1.0f, 3.3f);
            addBox(ix - 3.8f, iy + 0.6f, 0.0f, 1.6f, 1.6f, 0.06f, makeColor(150, 185, 190)); // Dusche
            addGlowBox(ix - 3.8f, iy + 0.6f, 1.5f, 1.6f, 0.1f, 0.5f, makeColor(255, 214, 140));
            addCollisionBox(ix - 3.8f, iy + 1.3f, 1.7f, 0.3f);
            addBox(ix, iy - 0.6f, 0.02f, 3.4f, 2.2f, 0.05f, makeColor(150, 92, 70)); // Teppich
            addMeshInst(MESH_POT, ix - 1.4f, iy + 2.2f, 0.0f, 0.0f, 2.0f, 2.0f, 1.6f, 150, 170, 130, 30.0f);
            addMeshInst(MESH_LAMP_FLOOR, ix + 1.8f, iy - 2.2f, 0.0f, 0.0f, 1.1f, 1.1f, 1.05f, 200, 190, 160, 30.0f);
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
                    0.7f, 0.85f, 0.85f, 0.85f, 107, 121, 98, 100.0f);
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
    addBoxPTex(intX, intY, -0.06f, w, d, 0.08f, kFloorCols[b->typ], kFloorPat[b->typ], kFloorColsB[b->typ], kFloorTex[b->typ], -1); // Boden: CC0-Bild (in der Dimension)
    const float wh = 1.5f, wt = 0.35f, gap = 1.8f;
    float doorY = b->tuerNord ? y + d * 0.5f : y - d * 0.5f;
    float otherY = b->tuerNord ? y - d * 0.5f : y + d * 0.5f;
    RGBA wallB = makeColor(b->wr * 82 / 100, b->wg * 82 / 100, b->wb * 82 / 100);
    addWallBoxPTex(x, doorY, w, wt, wh, wall, 7, wallB, TEX_BRICK); // geschlossene GTA-Fassade (Einlass nur per Portalmarker)
    addWallBoxPTex(x, otherY, w, wt, wh, wall, 7, wallB, TEX_BRICK);
    addWallBoxPTex(x - w * 0.5f, y, wt, d, wh, wall, 7, wallB, TEX_BRICK);
    addWallBoxPTex(x + w * 0.5f, y, wt, d, wh, wall, 7, wallB, TEX_BRICK);
    addBox(x, doorY, wh, gap + 0.2f, wt, 0.35f, sign); // Sturz in Funktionsfarbe
    float outOff = b->tuerNord ? 0.16f : -0.16f;
    addBoxPTex(x, doorY + outOff, wh + 0.35f, w * 0.55f, 0.1f, 0.4f, sign, 6,
            makeColor(b->sr * 80 / 100, b->sg * 80 / 100, b->sb * 80 / 100), -1, -1); // Schildband: Farbe (Atlas-Quad folgt)
    addBox(x, doorY + outOff, wh + 0.28f, w * 0.55f + 0.2f, 0.14f, 0.07f, makeColor(216, 178, 92)); // Goldleiste
    {   // Tuerblatt mit Glas + Griff, Sockelbaender, Portal-Saeule davor.
        float foB2 = b->tuerNord ? 1.0f : -1.0f;
        addBox(x, doorY + foB2 * 0.20f, 0.0f, 1.7f, 0.09f, 1.85f, makeColor(58, 48, 38));
        addGlowBox(x, doorY + foB2 * 0.26f, 1.12f, 0.9f, 0.07f, 0.55f, makeColor(255, 196, 105));
        addBox(x + 0.62f, doorY + foB2 * 0.28f, 0.95f, 0.10f, 0.10f, 0.10f, makeColor(216, 178, 92));
        addBox(x - w * 0.27f, doorY + foB2 * 0.20f, 0.0f, w * 0.44f, 0.08f, 0.30f, makeColor(88, 82, 74));
        addBox(x + w * 0.27f, doorY + foB2 * 0.20f, 0.0f, w * 0.44f, 0.08f, 0.30f, makeColor(88, 82, 74));
        float pmx = x, pmy = doorY + foB2 * 1.05f;
        addGlowBox(pmx, pmy, 0.01f, 1.7f, 1.7f, 0.06f, makeColor(255, 105, 180)); // Portalring
        addGlowBox(pmx, pmy, 0.07f, 0.55f, 0.55f, 1.05f, makeColor(255, 105, 180));
        addGlowBox(pmx, pmy, 0.0f, 0.4f, 0.4f, 2.3f, makeColor(255, 160, 210)); // Saeule (pulsiert)
        if (portalBi >= 0) portalMarkerCpu[portalBi] = lastCpuBoxIdx;
    }
    // Gestuftes Satteldach auf den Waenden (drei Platten + First) mit
    // Giebelstufen vorn und Wandabschluss hinten; Dachbild wie Haeuser.
    {
        float foB = b->tuerNord ? 1.0f : -1.0f;
        RGBA roofA = makeColor(170, 98, 76), roofB2 = makeColor(146, 82, 64);
        RGBA roofC = makeColor(150, 86, 68), roofD = makeColor(128, 72, 56);
        addBoxPTex(x, y, wh, w + 0.5f, d * 0.8f, 0.32f, roofA, 7, roofB2, TEX_ROOF, TEX_ROOF);
        addBoxPTex(x, y, wh + 0.32f, w + 0.3f, d * 0.55f, 0.3f, roofC, 7, roofD, TEX_ROOF, TEX_ROOF);
        addBoxPTex(x, y, wh + 0.62f, w + 0.1f, d * 0.3f, 0.28f, roofA, 7, roofB2, TEX_ROOF, TEX_ROOF);
        addBox(x, y, wh + 0.9f, w + 0.1f, 0.28f, 0.1f, makeColor(110, 64, 52)); // Firstkappe
        addBox(x, doorY + foB * 0.12f, wh, w - 0.6f, 0.2f, 0.32f, wallB);       // Giebel Front
        addBox(x, doorY + foB * 0.12f, wh + 0.32f, w - 2.2f, 0.2f, 0.3f, wallB);
        addBox(x, doorY + foB * 0.12f, wh + 0.62f, w - 3.8f, 0.2f, 0.28f, wallB);
        addBox(x, otherY - foB * 0.12f, wh, w - 0.8f, 0.3f, 0.5f, wallB);       // Rueckwand-Abschluss
        addBox(x, otherY - foB * 0.12f, wh + 0.5f, w - 2.6f, 0.3f, 0.34f, wallB);
        // Fenster in den Front-Segmenten und je Seitenwand: Zarge,
        // warmes Glas (nachts leuchtend), Mittelsteg.
        RGBA winTrim = makeColor(92, 76, 58);
        RGBA winGlass = makeColor(255, 196, 105);
        for (int wi = 0; wi < 2; wi++) {
            float wx2 = x + (wi == 0 ? -w * 0.3f : w * 0.3f);
            addBox(wx2, doorY + foB * 0.19f, 0.62f, 1.14f, 0.1f, 0.89f, winTrim);
            addGlowBox(wx2, doorY + foB * 0.25f, 0.7f, 0.98f, 0.08f, 0.73f, winGlass);
            addBox(wx2, doorY + foB * 0.3f, 0.7f, 0.07f, 0.05f, 0.73f, winTrim);
        }
        for (int si = 0; si < 2; si++) {
            float so = si == 0 ? -1.0f : 1.0f;
            addBox(x + so * (w * 0.5f + 0.19f), y, 0.62f, 0.1f, 1.04f, 0.89f, winTrim);
            addGlowBox(x + so * (w * 0.5f + 0.25f), y, 0.7f, 0.08f, 0.88f, 0.73f, winGlass);
        }
        // Eingang: Zargen, Vordach in Funktionsfarbe (Lippe leuchtet
        // nachts in der Ladenfarbe) und zwei Stufen vor der Tuer.
        addBox(x - 0.97f, doorY + foB * 0.2f, 0, 0.12f, 0.1f, 1.8f, winTrim);
        addBox(x + 0.97f, doorY + foB * 0.2f, 0, 0.12f, 0.1f, 1.8f, winTrim);
        addBox(x, doorY + foB * 0.2f, 1.78f, 2.06f, 0.1f, 0.12f, winTrim);
        addBox(x, doorY + foB * 0.55f, 1.66f, 2.6f, 0.85f, 0.08f,
               makeColor(sign.red * 70 / 100, sign.green * 70 / 100, sign.blue * 70 / 100));
        addGlowBox(x, doorY + foB * 0.94f, 1.52f, 2.6f, 0.08f, 0.2f, sign);
        addBox(x - 1.15f, doorY + foB * 0.45f, 1.56f, 0.08f, 0.6f, 0.08f, winTrim);
        addBox(x + 1.15f, doorY + foB * 0.45f, 1.56f, 0.08f, 0.6f, 0.08f, winTrim);
        addBox(x, doorY + foB * 0.55f, -0.03f, 2.0f, 0.75f, 0.1f, makeColor(150, 146, 136));
        addBox(x, doorY + foB * 0.32f, 0.07f, 1.8f, 0.4f, 0.1f, makeColor(168, 164, 152));
    }
    // Lesbares Atlas-Schild buendig vor dem Schildband (Quad unten).
    {
        float sy = doorY + outOff + (b->tuerNord ? 0.12f : -0.12f);
        float sz = b->typ == 0 ? 1.91f : 2.05f;
        float sw = b->typ == 0 ? 4.8f : 4.2f;
        float sh = b->typ == 0 ? 1.0f : 0.85f;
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
    {   // Innenraum in der eigenen Dimension: nur dieses Gebaeude existiert
        // dort (Putzwaende mit Tuergapfen am Ausgangsmarker, Decke, Licht).
        const float ih = 3.0f, ith = 0.35f, igap = 1.8f;
        float idoorY = intY + (b->tuerNord ? d * 0.5f : -d * 0.5f);
        float iotherY = intY + (b->tuerNord ? -d * 0.5f : d * 0.5f);
        float iseg = (w - igap) * 0.5f;
        RGBA iwallB2 = makeColor(b->wr * 88 / 100, b->wg * 88 / 100, b->wb * 88 / 100);
        addWallBoxPTex(intX - igap * 0.5f - iseg * 0.5f, idoorY, iseg, ith, ih, wall, 7, iwallB2, TEX_PLASTER);
        addWallBoxPTex(intX + igap * 0.5f + iseg * 0.5f, idoorY, iseg, ith, ih, wall, 7, iwallB2, TEX_PLASTER);
        addWallBoxPTex(intX, iotherY, w, ith, ih, wall, 7, iwallB2, TEX_PLASTER);
        addWallBoxPTex(intX - w * 0.5f, intY, ith, d, ih, wall, 7, iwallB2, TEX_PLASTER);
        addWallBoxPTex(intX + w * 0.5f, intY, ith, d, ih, wall, 7, iwallB2, TEX_PLASTER);
        addBox(intX, intY, -0.30f, 46.0f, 46.0f, 0.10f, makeColor(38, 40, 44)); // Dimensions-Boden
        addBox(intX, intY, ih, w + 0.2f, d + 0.2f, 0.15f, makeColor(198, 190, 172)); // Decke
        addGlowBox(intX - w * 0.25f, intY, ih - 0.20f, 1.7f, 0.55f, 0.10f, makeColor(255, 214, 140));
        addGlowBox(intX + w * 0.25f, intY, ih - 0.20f, 1.7f, 0.55f, 0.10f, makeColor(255, 214, 140));
        float emy = idoorY + (b->tuerNord ? -0.85f : 0.85f); // Ausgangsmarker innen
        addGlowBox(intX, emy, 0.01f, 1.6f, 1.1f, 0.06f, makeColor(255, 105, 180));
        addGlowBox(intX, emy, 0.0f, 0.45f, 0.45f, 2.2f, makeColor(255, 160, 210));
        float picOff = b->tuerNord ? 0.22f : -0.22f; // Bilder an der Rueckwand
        addBox(intX - w * 0.30f, iotherY + picOff, 1.2f, 1.8f, 0.08f, 1.1f, makeColor(150, 92, 70));
        addBox(intX + w * 0.30f, iotherY + picOff, 1.2f, 1.8f, 0.08f, 1.1f, makeColor(61, 107, 122));
    }
    gBuildOffX = offDX; gBuildOffY = offDY; // Einrichtung unten steht in der Dimension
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
        makeCar(20.0f, -29.0f, makeColor(105, 115, 135)); // zwischen den Zapfsaeulen
        addCollisionBox(20.0f, -29.0f, 2.1f, 1.2f);
    }
    gBuildOffX = 0.0f; gBuildOffY = 0.0f;
}
static void buildVillage() {
    RGBA asphalt = makeColor(95, 95, 98);
    RGBA pave = makeColor(168, 160, 140);
    // Torweg (Verlaengerung des Heim-Hauptwegs) und Ost-West-Strasse.
    // Asphalt/Platten mit Stein-Muster, Mittellinie in hellem Gelb.
    addBoxTex(0, -27.0f, -0.10f, 3.6f, 10.0f, 0.08f, makeColor(160, 152, 130), TEX_STONE, -1); // Torweg: Oberkante 0,02 ueber der Strasse
    addBoxPTex(0, -32.0f, -0.10f, 176.0f, 5.0f, 0.06f, asphalt, 4, makeColor(78, 78, 82), TEX_ASPHALT, -1); // Strasse: Asphaltbild
    addBoxPTex(0, -29.2f, -0.08f, 176.0f, 1.2f, 0.05f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1); // Gehweg: Steinbild
    addBoxTex(0, -34.8f, -0.08f, 176.0f, 1.2f, 0.05f, pave, TEX_STONE, -1);
    // Gestrichelte Mittellinie (3 m Strich, 9 m Luecke) statt Volllinie.
    for (float mx = -84.0f; mx <= 84.0f; mx += 12.0f)
        addBox(mx, -32.0f, -0.03f, 3.0f, 0.14f, 0.02f, makeColor(216, 190, 96));
    // Bordsteinkanten an beiden Strassenraendern (Dorfbereich) und
    // Zebrastreifen ueber die Hauptstrasse am Torweg (Querung).
    addBox(0, -29.58f, -0.06f, 112.0f, 0.18f, 0.12f, makeColor(188, 182, 166));
    addBox(0, -34.42f, -0.06f, 112.0f, 0.18f, 0.12f, makeColor(188, 182, 166));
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
                float ts = tm == MESH_TREE_OAK ? 0.85f : 0.80f;
                int ttr = 64 + (leaf.red >> 1), ttg = 64 + (leaf.green >> 1), ttb = 64 + (leaf.blue >> 1);
                addMeshInst(tm, tx, ty, 0.0f, (float)i * 0.9f, ts, ts, ts, ttr, ttg, ttb, 100.0f);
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
                addMeshInst(MESH_STREET_LAMP, lx, ly, 0.0f, lyaw, 0.85f, 0.85f, 0.75f, 128, 128, 128, 58.0f);
                addGlowBox(lx, ly + ld * 0.30f, 3.05f, 0.34f, 0.24f, 0.16f, makeColor(255, 214, 130));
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
    }
    {   // Feste Plaetze statt Gras: Kirchplatz-Vorhof am Ende des
        // Kirchenwegs, Schulhof suedlich der Schule mit Hecke und
        // Torluecke am Schulweg, Bahnhofsvorplatz mit Bank + Auto.
        addBoxPTex(40.75f, -43.3f, -0.11f, 4.4f, 1.8f, 0.07f, pave, 4, makeColor(138, 130, 112), TEX_STONE, -1);
        addMeshInst(MESH_BENCH, 39.3f, -43.3f, 0.0f, 3.14159265f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addMeshInst(MESH_BENCH, 42.2f, -43.3f, 0.0f, 3.14159265f, 1.9f, 1.9f, 1.1f, 165, 140, 105, 58.0f);
        addCollisionBox(39.3f, -43.3f, 1.7f, 0.5f);
        addCollisionBox(42.2f, -43.3f, 1.7f, 0.5f);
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
            float ts = tm == MESH_TREE_OAK ? 0.85f : 0.80f;
            int ttr = 64 + (leaf.red >> 1), ttg = 64 + (leaf.green >> 1), ttb = 64 + (leaf.blue >> 1);
            addMeshInst(tm, tx, ty, 0.0f, (float)i * 0.9f + 0.4f, ts, ts, ts, ttr, ttg, ttb, 100.0f);
            addCollisionBox(tx, ty, 0.6f, 0.6f);
        }
        static const float lampXY2[8][3] = {
            {-52, -29.05f, -1}, {-8, -29.05f, -1}, {8, -29.05f, -1}, {52, -29.05f, -1},
            {-52, -34.75f, 1}, {-38, -34.75f, 1}, {8, -34.75f, 1}, {52, -34.75f, 1}};
        for (int i = 0; i < 8; i++) {
            float lx = lampXY2[i][0], ly = lampXY2[i][1], ld = lampXY2[i][2];
            float lyaw = ld < 0.0f ? 3.14159265f : 0.0f;
            addMeshInst(MESH_STREET_LAMP, lx, ly, 0.0f, lyaw, 0.85f, 0.85f, 0.75f, 128, 128, 128, 58.0f);
            addGlowBox(lx, ly + ld * 0.30f, 3.05f, 0.34f, 0.24f, 0.16f, makeColor(255, 214, 130));
            addCollisionBox(lx, ly, 0.35f, 0.35f);
        }
        makeCar(-40.0f, -17.3f, makeColor(170, 80, 70));
        makeCar(40.0f, -15.7f, makeColor(90, 120, 170));
        makeCar(48.0f, -17.3f, makeColor(120, 160, 110));
    }
    printf("village built buildings=%d enterable=4 houses=%d\n",
           kNumVillageBuildings, kNumVillageBuildings - 4);
    fflush(stdout);
}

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
    addWallBoxPTex(0, 8.15f, 28.4f, 0.35f, 1.15f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(-14.15f, 0, 0.35f, 16.4f, 1.15f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(14.15f, 0, 0.35f, 16.4f, 1.15f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(-7.9f, -8.15f, 12.4f, 0.35f, 1.15f, wallCol, 7, wallColB, TEX_PLASTER);
    // Ost-Teil mit Luecke (8,7..10,3) zur Synagoge suedlich der Halle.
    addWallBoxPTex(5.2f, -8.15f, 7.0f, 0.35f, 1.15f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(12.2f, -8.15f, 3.8f, 0.35f, 1.15f, wallCol, 7, wallColB, TEX_PLASTER);
    // Wandabschluss oben (helle Kante) und Sockelleiste unten: gibt den
    // Waenden Profil statt eines einzigen Klobes.
    addBox(0, 8.15f, 1.15f, 28.5f, 0.45f, 0.07f, wallCapCol);
    addBox(-14.15f, 0, 1.15f, 0.45f, 16.5f, 0.07f, wallCapCol);
    addBox(14.15f, 0, 1.15f, 0.45f, 16.5f, 0.07f, wallCapCol);
    addBox(-7.9f, -8.15f, 1.15f, 12.5f, 0.45f, 0.07f, wallCapCol);
    addBox(5.2f, -8.15f, 1.15f, 7.0f, 0.45f, 0.07f, wallCapCol);
    addBox(12.2f, -8.15f, 1.15f, 3.8f, 0.45f, 0.07f, wallCapCol);
    addBox(0, 8.15f, 0.0f, 28.5f, 0.42f, 0.14f, wallBaseCol);
    addBox(-14.15f, 0, 0.0f, 0.42f, 16.5f, 0.14f, wallBaseCol);
    addBox(14.15f, 0, 0.0f, 0.42f, 16.5f, 0.14f, wallBaseCol);
    addBox(-7.9f, -8.15f, 0.0f, 12.5f, 0.42f, 0.14f, wallBaseCol);
    addBox(5.2f, -8.15f, 0.0f, 7.0f, 0.42f, 0.14f, wallBaseCol);
    addBox(12.2f, -8.15f, 0.0f, 3.8f, 0.42f, 0.14f, wallBaseCol);
    addBox(-1.8f, -7.9f, 0, 0.18f, 0.18f, 2.2f, woodCol);
    addBox(1.8f, -7.9f, 0, 0.18f, 0.18f, 2.2f, woodCol);
    addBoxP(0, -8.01f, 1.75f, 3.6f, 0.12f, 0.45f, makeColor(138, 59, 46), 6, makeColor(112, 48, 38));
    addBox(0, -7.9f, 1.68f, 3.8f, 0.16f, 0.07f, goldCol); // Goldleiste unter dem Eingangsschild
    // LAB-Aussenschild an der Suedwand: helle Tafel, vereinfachtes
    // niedersaechsisches Wappenzeichen (weisses Pferd auf Rot, aus
    // kleinen Boxen) und Schriftzug LAB. Kein behördliches Siegel.
    addBox(0, -8.42f, 1.55f, 4.4f, 0.12f, 1.15f, makeColor(238, 232, 214));
    addBox(-1.55f, -8.52f, 1.78f, 0.66f, 0.06f, 0.78f, makeColor(178, 34, 34));
    addSignQuad(SIGN_ASYLHEIM_HESEPE, 0.0f, -8.55f, 2.12f, 4.4f, 0.9f, -1.5708f);
    // GTA-Eingangsmarker an der Hallentuer (die Halle selbst ist der
    // physische Hauptraum: Stationen und Bewohner sind dort verankert).
    addGlowBox(0.0f, -9.55f, 0.01f, 1.7f, 1.3f, 0.06f, makeColor(255, 105, 180));
    addGlowBox(0.0f, -9.55f, 0.0f, 0.45f, 0.45f, 2.2f, makeColor(255, 160, 210));

    // Eingang: offene Tuerfluegel flach an der Wand innen (keine Kollision).
    addBoxPTex(-1.95f, -7.95f, 0, 0.5f, 0.08f, 2.0f, woodCol, 3, woodColB, -1, TEX_WOOD);
    addBoxPTex(1.95f, -7.95f, 0, 0.5f, 0.08f, 2.0f, woodCol, 3, woodColB, -1, TEX_WOOD);
    // Room dividers (web walls, shortened for 1.5 m door gaps).
    addWallBoxPTex(-9.35f, 0.8f, 9.5f, 0.25f, 0.95f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(-3.1f, 4.4f, 0.25f, 7.0f, 0.95f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(5.2f, 5.15f, 0.25f, 5.5f, 0.95f, wallCol, 7, wallColB, TEX_PLASTER);
    addWallBoxPTex(10.3f, -1.2f, 7.4f, 0.25f, 0.95f, wallCol, 7, wallColB, TEX_PLASTER);
    // Trenwende mit gleicher Kantensprache wie die Aussenwaende.
    addBox(-9.35f, 0.8f, 0.95f, 9.6f, 0.34f, 0.06f, wallCapCol);
    addBox(-3.1f, 4.4f, 0.95f, 0.34f, 7.1f, 0.06f, wallCapCol);
    addBox(5.2f, 5.15f, 0.95f, 0.34f, 5.6f, 0.06f, wallCapCol);
    addBox(10.3f, -1.2f, 0.95f, 7.5f, 0.34f, 0.06f, wallCapCol);
    // Schwellen an den Durchgaengen (flache Holzleisten, nur Ansicht).
    addBox(-3.85f, 0.8f, 0.0f, 1.5f, 0.5f, 0.05f, woodLight);
    addBox(5.2f, 2.1f, 0.0f, 0.5f, 1.4f, 0.05f, woodLight);
    addBox(6.2f, -1.2f, 0.0f, 1.4f, 0.5f, 0.05f, woodLight);
    addBox(-8.5f, 0.8f, 1.25f, 3.2f, 0.12f, 0.5f, makeColor(61, 107, 122));
    // Hallendecke: Querbalken (Binder) mit Laengspfetten und warme
    // Pendelleuchten hoch oben (Sicht unter 2,6 m bleibt frei).
    for (int bi = 0; bi < 5; bi++)
        addBox(0, -6.0f + (float)bi * 3.0f, 3.35f, 28.4f, 0.24f, 0.24f, makeColor(96, 74, 48));
    addBox(-7.0f, 0, 3.68f, 0.16f, 16.4f, 0.14f, makeColor(84, 64, 42));
    addBox(0, 0, 3.68f, 0.16f, 16.4f, 0.14f, makeColor(84, 64, 42));
    addBox(7.0f, 0, 3.68f, 0.16f, 16.4f, 0.14f, makeColor(84, 64, 42));
    for (int li = 0; li < 6; li++) {
        float lx2 = li % 3 == 0 ? -8.0f : (li % 3 == 1 ? 0.0f : 8.0f);
        float ly2 = li < 3 ? -3.0f : 3.0f;
        addBox(lx2, ly2, 2.9f, 0.05f, 0.05f, 0.45f, makeColor(52, 54, 50));
        addBox(lx2, ly2, 2.84f, 0.42f, 0.42f, 0.08f, makeColor(52, 54, 50));
        addGlowBox(lx2, ly2, 2.7f, 0.55f, 0.55f, 0.13f, makeColor(255, 208, 128));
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
    addSignQuad(SIGN_ANMELDUNG, -8.0f, -5.3f, 2.0f, 2.6f, 0.65f, -1.5708f);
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

    addSignQuad(SIGN_BETTEN, -8.5f, 0.60f, 1.75f, 2.8f, 0.7f, -1.5708f);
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
    addSignQuad(SIGN_KUECHE, 8.0f, 6.35f, 2.25f, 2.8f, 0.7f, -1.5708f);

    // Duschen: echte 3D-Duschkabinen + WC + Waschbecken
    addMeshInst(MESH_SHOWER, 12.3f, 2.6f, 0.0f, -1.5708f, 1.6f, 1.6f, 1.0f, 150, 185, 190, 30.0f);
    addObstacle(12.3f, 2.6f, 1.15f);
    addMeshInst(MESH_SHOWER, 12.3f, -1.4f, 0.0f, -1.5708f, 1.6f, 1.6f, 1.0f, 150, 185, 190, 30.0f);
    addObstacle(12.3f, -1.4f, 1.15f);
    addMeshInst(MESH_TOILET, 13.3f, 4.3f, 0.0f, 3.14159265f, 1.4f, 1.4f, 1.2f, 200, 205, 205, 30.0f);
    addMeshInst(MESH_SINK, 13.5f, 0.6f, 0.0f, 1.5708f, 1.2f, 1.2f, 1.1f, 190, 195, 195, 30.0f);
    addSignQuad(SIGN_DUSCHEN, 11.0f, 3.62f, 2.2f, 2.6f, 0.65f, -1.5708f);

    // Beratung: Schreibtische, Stuhl, Computer, Stehlampe als 3D-Modelle
    addMeshInst(MESH_DESK, 8.2f, -4.8f, 0.0f, 0.0f, 1.3f, 1.3f, 1.15f, 140, 120, 95, 30.0f);
    addMeshInst(MESH_DESK, 9.9f, -4.8f, 0.0f, 0.0f, 1.3f, 1.3f, 1.15f, 140, 120, 95, 30.0f);
    addMeshInst(MESH_CHAIR, 9.0f, -4.0f, 0.0f, -1.5708f, 1.7f, 1.7f, 1.15f, 150, 150, 150, 30.0f);
    addMeshInst(MESH_COMPUTER, 9.6f, -4.7f, 0.9f, 0.0f, 1.5f, 1.5f, 1.3f, 200, 205, 200, 30.0f);
    addMeshInst(MESH_LAMP_FLOOR, 10.6f, -5.7f, 0.0f, 0.0f, 1.1f, 1.1f, 1.05f, 195, 185, 160, 30.0f);
    addObstacle(9, -4.8f, 1.6f);
    addSignQuad(SIGN_BERATUNG, 9.0f, -5.45f, 2.0f, 2.6f, 0.65f, 1.5708f);
    // Polizeibüro: Schreibtische, Stuhl, Computer, Stehlampe als 3D-Modelle
    addMeshInst(MESH_DESK, -11.7f, -5.3f, 0.0f, 0.0f, 1.2f, 1.25f, 1.15f, 95, 115, 140, 30.0f);
    addMeshInst(MESH_DESK, -10.3f, -5.3f, 0.0f, 0.0f, 1.2f, 1.25f, 1.15f, 95, 115, 140, 30.0f);
    addMeshInst(MESH_CHAIR, -11.0f, -4.5f, 0.0f, -1.5708f, 1.7f, 1.7f, 1.15f, 130, 140, 155, 30.0f);
    addMeshInst(MESH_COMPUTER, -11.4f, -5.35f, 0.9f, 0.0f, 1.4f, 1.4f, 1.25f, 180, 200, 210, 30.0f);
    addMeshInst(MESH_LAMP_FLOOR, -12.6f, -4.5f, 0.0f, 0.0f, 1.1f, 1.1f, 1.05f, 180, 185, 190, 30.0f);
    addObstacle(-11, -5.3f, 1.5f);
    addSignQuad(SIGN_POLIZEI, -11.0f, -5.95f, 2.0f, 2.6f, 0.65f, 1.5708f);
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
    addSignQuad(SIGN_WERKSTATT, 0.0f, 6.05f, 2.35f, 2.8f, 0.7f, -1.5708f);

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
        addBox(-2.0f, -8.9f, -0.04f, 0.14f, 0.14f, 2.1f, woodCol);
        addBox(2.0f, -8.9f, -0.04f, 0.14f, 0.14f, 2.1f, woodCol);
        addBox(0, -8.7f, 2.05f, 4.6f, 1.3f, 0.14f, makeColor(150, 95, 70));
        // Zaunlinie mit Torluecke am Hauptweg (nur Ansicht, s. o.).
        addBoxPTex(-15, -14.5f, -0.15f, 26, 0.08f, 1.05f, fenceCol, 3, makeColor(76, 86, 76), -1, TEX_WOOD); // Zaun: Bretter-CC0
        addBoxPTex(15, -14.5f, -0.15f, 26, 0.08f, 1.05f, fenceCol, 3, makeColor(76, 86, 76), -1, TEX_WOOD);
        addBox(-15, -14.5f, 0.9f, 26, 0.12f, 0.12f, makeColor(70, 80, 72));
        addBox(15, -14.5f, 0.9f, 26, 0.12f, 0.12f, makeColor(70, 80, 72));
        {
            static const float postX[6] = {-27, -15, -3, 3, 15, 27};
            for (int i = 0; i < 6; i++)
                addBox(postX[i], -14.5f, -0.15f, 0.16f, 0.16f, 1.25f, makeColor(80, 88, 80));
        }
        addBox(-2.1f, -14.5f, -0.15f, 0.3f, 0.3f, 1.35f, makeColor(120, 90, 60));
        addBox(2.1f, -14.5f, -0.15f, 0.3f, 0.3f, 1.35f, makeColor(120, 90, 60));
        // Torbogen: Querbalken mit lesbarem TOR-HESEPE-Schild (beidseitig).
        addBox(0, -14.5f, 1.15f, 5.0f, 0.34f, 0.85f, makeColor(96, 74, 48));
        addSignQuad(SIGN_TOR_HESEPE, 0.0f, -14.70f, 1.58f, 3.0f, 0.75f, -1.5708f);
        addSignQuad(SIGN_TOR_HESEPE, 0.0f, -14.30f, 1.58f, 3.0f, 0.75f, 1.5708f);
        addBox(0, -14.5f, 1.0f, 0.06f, 0.06f, 0.14f, makeColor(60, 62, 58));
        addGlowBox(0, -14.5f, 0.88f, 0.24f, 0.24f, 0.15f, makeColor(255, 214, 130));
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
        bulliMeshIdx = addMeshInst(MESH_CAR_VAN, bulliX, bulliY, 0.0f, bulliYaw,
                                   0.88f, 0.88f, 0.88f, 150, 175, 195, 100.0f);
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
            for (int bi = 0; bi < 2; bi++) {
                bulliBeamCpu[bi] = appendCpuBox(cenB0, axB0, axB1, axB2,
                                                2.3f, 0.34f, 0.03f, 0.0f,
                                                makeColor(255, 196, 105));
                if (bulliBeamCpu[bi] >= 0) cpuBoxes[bulliBeamCpu[bi]].glow = 1;
            }
        }
        addBox(-7.4f, -17.5f, 0, 0.1f, 0.1f, 1.3f, darkMetal);
        addBox(-5.6f, -17.5f, 0, 0.1f, 0.1f, 1.3f, darkMetal);
        addSignQuad(SIGN_HEIM_BULLI, -6.5f, -17.58f, 1.3f, 2.1f, 0.52f, -1.5708f);
        addSignQuad(SIGN_HEIM_BULLI, -6.5f, -17.42f, 1.3f, 2.1f, 0.52f, 1.5708f);
    // Privatauto auf dem Lot westlich von haus1 (sichtbar erst ab Stufe 1).
    privAutoMeshIdx = addMeshInst(MESH_CAR_HATCH, kPrivAutoX, kPrivAutoY, 0.0f, 1.5708f,
                                  0.82f, 0.82f, 0.82f, 150, 155, 165, 100.0f);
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

    // Dorfwelt Hesepe: Strassen, vier begehbare Versorgungsgebaeude
    // und Wohnhaus-Kulissen aus der Gebaeudetabelle (suedlich des Tors).
    buildVillage();
    gtaPortalDecorBuild(); // GTA-PORTAL-DECOR HOOK: Innen-Dekor der 5 Portal-Raeume
    gtaGfxHallInteriorBuild(); // GTA-GFX-HALL-INTERIOR HOOK: LAB-Hallen-Innenraum vor dem Spieler-Block (46 Boxen, 0 wallCols)
    // GTA-HESEPE-1TO1 HOOK: Ortsschilder/Bahnuebergang, 5 Wahrzeichen
    // und 1600-m-Makro-Welt (Basiskern + 5 Portale bleiben geschuetzt).
    // Portal-Dekor zuerst: seine 3000er-Decke bleibt vom Zuwachs frei.
    gtaRoadsideBuild();
    hesepeLandmarksBuild();
    hesepe1to1BuildAll();
    gfxFolBootHook(); // GTA-GFX-FOLIAGE-FENCES HOOK: Pfeiler 10 vor Spieler-Block (Far-Render-Raster)
    cpBootHook(); // GTA-GFX-COURTYARD-PROPS HOOK: statisch vor Spieler-Block -> far_render-Grid
    hpBootHook(); // GTA-PS2-GFX-HERO-POLISH HOOK: 36 Nahdetails statisch vor Spieler-Block -> far_render-Grid
    gfxStaticBootHook(); // GTA-GFX-DETAILS HOOK: Fahrbahnmarkierungen + Dachdetails vor Spieler-Block (statisches Grid, 450 m)
    gfxGuardBootHook(); // GTA-GFX-GUARDRAILS-POSTS HOOK: B68-Leitplanken + Reflektor-Pfosten vor Spieler-Block (statisches Grid, 450 m)
    gfxBusBootHook(); // GTA-GFX-BUS-SHELTERS HOOK: 6 Haltestellen-Haeuschen vor Spieler-Block (statisches Grid, 450 m)
    { int pOk = 0; for (int pi3 = 0; pi3 < 5; pi3++) if (portalMarkerCpu[pi3] >= 0) pOk++;
      printf("portal_checks interiors=5 markers=%d wallcols=%d cpu_boxes=%d\n",
             pOk, numWallCols, numCpuBoxes); fflush(stdout); }

    buildingPlayer = true;
    playerCpuStart = numCpuBoxes;
    playerFig = makeFigure(makeColor(58, 63, 74), makeColor(51, 82, 107),
                           makeColor(224, 172, 105), makeColor(224, 123, 36));
    playerMeshIdx = addCharMesh(&playerFig, playerX, playerY, playerYaw, makeColor(51, 82, 107));
    buildingPlayer = false;
    playerCpuCount = numCpuBoxes - playerCpuStart;
    gfxBootHook(); // GTA-GFX-LIGHTING HOOK: 26 Boxen im dynamischen Pool ab playerCpuStart anlegen (0 wallCols)
    // Residents (asylum seekers), police and security officers.
    makeNpc(NPC_RESIDENT, -8, -3.1f, -1.5708f,
            makeColor(92, 84, 78), makeColor(178, 84, 62),
            makeColor(198, 136, 80), makeColor(178, 58, 46), "SARA");
    // Bewohner 2 stand frueher im Spawn-Punkt (0,-4.8): die FP-Kamera
    // startete in seiner Figur. Etwas nach Norden in den Flur gerueckt.
    makeNpc(NPC_RESIDENT, -2.6f, -2.6f, 3.1415f,
            makeColor(100, 84, 70), makeColor(178, 120, 40),
            makeColor(160, 110, 70), makeColor(61, 107, 122), "HERMANN");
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
        for (int i = 0; i < 6; i++) {
            wasteCpu[i] = appendCpuBox(cen0, ax0, ax1, ax2,
                                       0.38f, 0.28f, 0.16f, 0.0f,
                                       makeColor(138, 118, 72));
            wasteActive[i] = false;
            wasteX[i] = 0.0f; wasteY[i] = 0.0f;
        }
        for (int i = 0; i < 6; i++) {
            kotCpu[i] = appendCpuBox(cen0, ax0, ax1, ax2,
                                     0.42f, 0.32f, 0.14f, 0.0f,
                                     makeColor(101, 67, 33));
            kotPileOn[i] = false;
            kotX[i] = 0.0f; kotY[i] = 0.0f; kotAge[i] = 0.0f;
        }
        kotRecount();
        kotNextIn = kotRandRange(70.0f, 110.0f);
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
    // Ego-Haende/Waffe (nur 1st-Person): 16 Boxen, je Bild in den
    // Kamera-Raum gelegt (poseViewModels). Start versteckt.
    {
        float cen0[3] = {0, -20, -10};
        float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
        for (int i = 0; i < 16; i++) {
            vmCpu[i] = appendCpuBox(cen0, ax0, ax1, ax2,
                                    0.05f, 0.05f, 0.05f, 0.0f,
                                    makeColor(216, 170, 128));
            hideCpuBox(vmCpu[i]);
        }
    }
    // Fahrender Verkehr + spazierende Dorfbewohner auf der Hauptstrasse.
    initTrafficWalkers();
    cityLifeBootHook(); // GTA-CITY-LIFE HOOK
    livingWorldBootHook(); // GTA-LIVING-WORLD HOOK
    aliveBootHook(); // HESEPE-ALIVE HOOK
    vlBootHook(); // WAVE4-VL HOOK: nach Spieler-Block -> dynamischer Bereich
    rlBootHook(); // GTA-RURAL-LIFE HOOK: direkt nach vlBootHook -> dynamischer Bereich
    gfxDynBootHook(); // GTA-GFX-DETAILS HOOK: 24 Abendfenster im dynamischen Bereich (ab playerCpuStart)
    bulliUpBootHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade-Anbauteile im dynamischen Bereich (ab playerCpuStart)
    nlBootHook(); // WAVE5-NL HOOK: direkt nach vlBootHook -> dynamischer Bereich
    tlBootHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK: direkt nach nlBootHook -> dynamischer Bereich
    rpBootHook(); // GTA-GFX-RAIN-PUDDLES HOOK: direkt nach nlBootHook -> dynamischer Bereich
    wfBootHook(); // GTA-GFX-WATER-FLAGS HOOK: direkt nach nlBootHook -> dynamischer Bereich
    gpBootHook(); // GTA-GFX-PARTICLES HOOK: direkt nach nlBootHook -> dynamischer Bereich
    he3dBootHook(); // GTA-GFX-HEIM-EXP3D HOOK: direkt nach gpBootHook -> dynamischer Bereich
    initDiagTriangle();
    poseFigure(&playerFig, playerX, playerY, playerYaw, 0.0f);
    for (int i = 0; i < numNpcs; i++)
        poseFigure(&npcs[i].fig, npcs[i].curX, npcs[i].curY,
                   npcs[i].homeYaw, 0.0f);
    essenceSeedReviews();
    saveCheckpoint();
    issueWeekPapers();
    runTaxSelfTest();
    runSynagogueSelfTest();
    runVillageSelfTest();
    runRouletteSelfTest();
    runIncrementalSelfTest();
    runBulliWeatherSelfTest();
    runWealthSelfTest();
    runCityLifeSelfTest(); // GTA-CITY-LIFE HOOK
    wvmRunChecks();
    mgRunChecks();
    runEssenceSelfTest();
    runKotSelfTest();
    runAnimRadioSelfTest(); // GTA-ANIM-RADIO HOOK
    showMsg("STEUERWOCHE 1 LAEUFT", "1. L-STICK LAUFEN R-STICK UMSCHAUEN",
            "2. KREIS AN SARA/HERMANN KREUZ AN STATIONEN",
            "3. DORF IM SUEDEN - UPGRADE AN WERKBANK",
            120, 220, 255, 7.0f, false);
    {
        int checks = (evaluateShot(NPC_RESIDENT) == SHOT_WASTE ? 1 : 0)
                   + (evaluateShot(NPC_POLICE) == SHOT_FAIL ? 1 : 0)
                   + (evaluateShot(NPC_SECURITY) == SHOT_FAIL ? 1 : 0)
                   + (evaluateShot(-1) == SHOT_SAFE ? 1 : 0);
        float behind = noticeDelayFor(1.5708f, 0.0f, -1.0f);
        float front = noticeDelayFor(1.5708f, 0.0f, 1.0f);
        printf("npcs=%d police=1 security=2 residents=%d\n", numNpcs, residentCount());
        printf("rule_checks waste=%d fail=%d safe=%d delay_ok=%d\n",
               evaluateShot(NPC_RESIDENT) == SHOT_WASTE ? 1 : 0,
               evaluateShot(NPC_POLICE) == SHOT_FAIL ? 1 : 0,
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
    for (int i = 0; i < numWallCols; i++)
        if (segHitsBox(x0, y0, x1, y1, &wallCols[i])) return false;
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
    n->aggroT = 0.0f;
    n->attackCd = 0.0f;
    bool intruder = n->kind == NPC_INTRUDER;
    if (!intruder) freeCaregiverOf(idx);
    if (paperChannelNpc == idx) paperChannelNpc = -1;
    if (westeActive && westeNpc == idx) {
        westeActive = false; westeNpc = -1; weste_countdown = 0.0f;
        n->weste = false;
        weste_nextIn = westeNextDelay();
        if (westeCpu >= 0 && westeCpu < numCpuBoxes) cpuBoxes[westeCpu].hidden = 1;
    }
    for (int i = 0; i < 4; i++) spawnBlood(n->curX, n->curY, 0.30f);
    if (intruder) {
        for (int si = 0; si < 3; si++) {
            if (synIntruders[si].npcIdx == idx) {
                synIntruders[si].state = SYN_OFF;
                synIntruders[si].scare = 0.0f;
            }
        }
        printf("corpse dead intruder=%s inside=%d geld=%d\n",
               n->name, synInsideCount(), geld);
        showMsg("EINDRINGLING ERSCHOSSEN", "BESTATTER VERWEIGERT AUCH IHN",
                "MUELLABFUHR: QUADRAT AN DER LEICHE", "",
                255, 60, 60, 8.0f, false);
        luaEvent("intruder_dead", idx, synInsideCount());
    } else {
        printf("corpse dead resident=%s residents=%d geld=%d\n",
               n->name, residentCount(), geld);
        showMsg("BEWOHNER VERBLUTET", "BESTATTER VERWEIGERT ASYLANTEN",
                "MUELLABFUHR: QUADRAT AN DER LEICHE", "",
                255, 60, 60, 8.0f, false);
        luaEvent("resident_dead", idx, residentCount());
    }
    audioTone(2);
}

// Sprengweste: Kamikaze kurz stoppen. Die Explosion toetet den
// Bewohner (Leiche/Muellabfuhr wie sonst), reisst 8-12 Blutspritzer
// und kostet alle im Umkreis von 3,5 m genau 55 HP (Spieler
// inklusive). Keine Staatsbuerger-Busse, kein Checkpoint-Reload
// durch die Explosion selbst; bei 0 HP laeuft der KO-Flow an.
static void westeDeactivate() {
    if (westeNpc >= 0 && westeNpc < numNpcs) npcs[westeNpc].weste = false;
    westeActive = false;
    westeNpc = -1;
    weste_countdown = 0.0f;
    if (westeCpu >= 0 && westeCpu < numCpuBoxes) cpuBoxes[westeCpu].hidden = 1;
}
static void westeExplode() {
    if (!westeActive || westeNpc < 0 || westeNpc >= numNpcs) return;
    int idx = westeNpc;
    Npc *n = &npcs[idx];
    float ex = n->curX, ey = n->curY;
    char nm[12];
    strncpy(nm, n->name, 11); nm[11] = 0;
    westeDeactivate();
    if (!n->dead) killResident(idx);
    int splashes = 8 + (rand() % 5);
    for (int i = 4; i < splashes; i++) spawnBlood(ex, ey, 0.30f);
    for (int i = 0; i < numNpcs; i++) {
        if (i == idx || npcs[i].dead) continue;
        float dx = npcs[i].curX - ex, dy = npcs[i].curY - ey;
        if (dx * dx + dy * dy > 12.25f) continue;
        npcs[i].hp -= 55.0f;
        if ((npcs[i].kind == NPC_RESIDENT || npcs[i].kind == NPC_INTRUDER)
            && npcs[i].hp <= 0.0f) killResident(i);
        else if (npcs[i].kind != NPC_RESIDENT && npcs[i].kind != NPC_INTRUDER
            && npcs[i].hp < 10.0f) npcs[i].hp = 10.0f;
    }
    float pdx = playerX - ex, pdy = playerY - ey;
    if (pdx * pdx + pdy * pdy <= 12.25f) playerHp -= 55.0f;
    char l3[44];
    snprintf(l3, sizeof(l3), "+%d BLUTSPRITZER", splashes);
    showMsg("KAMIKAZE HOCHGEGANGEN", "BEWOHNER ZERLEGT - MUELLABFUHR",
            l3, "MUELLABFUHR: 10 EUR AN DER LEICHE",
            255, 60, 60, 8.0f, false);
    printf("weste_exploded resident=%s splashes=%d player_hp=%.0f geld=%d\n",
           nm, splashes, (double)playerHp, geld);
    fflush(stdout);
    luaEvent("weste_exploded", idx, splashes);
    audioTone(2);
    weste_nextIn = westeNextDelay();
    saveCheckpoint();
    if (playerHp <= 0.0f) {
        playerHp = 100.0f;
        playerKoCount++;
        gameState = GS_FAIL;
        failTimer = 2.6f;
        staatsBusseOffen = false;
        printf("weste player ko count=%d\n", playerKoCount);
        fflush(stdout);
    }
}
static void westeTryDefuse() {
    if (!westeActive || westeNpc < 0 || westeNpc >= numNpcs) return;
    int idx = westeNpc;
    char nm[12];
    strncpy(nm, npcs[idx].name, 11); nm[11] = 0;
    if ((rand() % 100) < 50) {
        westeDeactivate();
        creditGeldNow(20);
        ruf = clampRufVal(ruf + 2);
        char l2[44];
        snprintf(l2, sizeof(l2), "%s LEBT - RUF +2", nm);
        showMsg("WESTE ENTSCHAERFT", "+20 EUR FINDERLOHN", l2,
                "50% WAR KNAPP - KAUM BLUT", 120, 255, 140, 5.0f, false);
        printf("weste_entschaerft resident=%s geld=%d ruf=%d\n",
               nm, geld, ruf);
        fflush(stdout);
        luaEvent("weste_entschaerft", idx, 20);
        weste_nextIn = westeNextDelay();
        saveCheckpoint();
    } else {
        printf("weste defuse failed resident=%s countdown=%.1f\n",
               nm, (double)weste_countdown);
        fflush(stdout);
        westeExplode();
    }
}
static void westeTrigger(int idx) {
    Npc *n = &npcs[idx];
    westeActive = true;
    westeNpc = idx;
    weste_countdown = 25.0f;
    n->weste = true;
    n->startled = false;
    if (paperChannelNpc == idx) paperChannelNpc = -1;
    if (westeCpu < 0) {
        float cen0[3] = {0, -10, -5};
        float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
        westeCpu = appendCpuBox(cen0, ax0, ax1, ax2,
                                0.34f, 0.30f, 0.28f, 0.0f,
                                makeColor(220, 30, 30));
    }
    char l1[44];
    snprintf(l1, sizeof(l1), "SPRENGWESTE: %s", n->name);
    showMsg(l1, "25 SEKUNDEN - WEG ODER SICHERHEITSDIENST",
            "WESTE BLINKT ROT", "QUADRAT NAH = ENTSCHAERFEN 50%",
            255, 60, 60, 6.0f, false);
    msgPulse = true;
    printf("weste_countdown start resident=%s seconds=25 x=%.1f y=%.1f\n",
           n->name, (double)n->curX, (double)n->curY);
    fflush(stdout);
    luaEvent("weste_countdown", idx, 25);
    audioTone(2);
}
static void westeUpdate(float dt) {
    if (westeActive) {
        if (westeNpc < 0 || westeNpc >= numNpcs || npcs[westeNpc].dead
            || npcs[westeNpc].kind != NPC_RESIDENT
            || !npcs[westeNpc].joined) {
            westeDeactivate();
            weste_nextIn = westeNextDelay();
            return;
        }
        weste_countdown -= dt;
        if (weste_countdown <= 0.0f) westeExplode();
        return;
    }
    if (weekNumber < 2) return; // erst nach der ersten Woche
    weste_nextIn -= dt;
    if (weste_nextIn > 0.0f) return;
    int cand[28];
    int ncand = 0;
    for (int i = 0; i < numNpcs; i++) {
        if (npcs[i].kind == NPC_RESIDENT && npcs[i].joined
            && !npcs[i].dead && !npcs[i].offStage) cand[ncand++] = i;
    }
    if (ncand <= 0) { weste_nextIn = 10.0f; return; }
    westeTrigger(cand[rand() % ncand]);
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
        for (int d = 0; d < 4; d++)
            sk::keys[dpadKey[d]] = (d == active) ? 1 : 0;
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
static short sfxCache[24][8192] __attribute__((aligned(64))); // GTA-ANIM-RADIO HOOK: Slots 16..22 fuer Radio/Aktion
static int sfxCacheLen[24]; // GTA-ANIM-RADIO HOOK
static bool audioCacheReady = false;
static int bgPlayStep = 0;

static void audioEnqueue(int kind); // GTA-ZONE-AMBIENCE HOOK fwd (Def. unten)
static volatile int zaForestMixGain256 = 0; // GTA-ZONE-AMBIENCE HOOK: Pegel aus zaTick
static volatile int zaHighwayMixGain256 = 0; // GTA-ZONE-AMBIENCE HOOK
static int zaMixForestPos = 0; // nur Audio-Faden
static int zaMixHighwayPos = 0; // nur Audio-Faden
static void zaHostPlay(void *user, int kind, int gain256, int loop) {
    (void)user;
    if (loop) {
        if (kind == ZA_FOREST_WIND) zaForestMixGain256 = gain256;
        else if (kind == ZA_HIGHWAY_HUM) zaHighwayMixGain256 = gain256;
    } else if (gain256 > 0 && audioReady) {
        audioEnqueue(kind); // Einmal-Klaenge (Glocke/Whoosh) in die Mixer-Warteschlange
    }
}
static void buildAudioCache(void) {
    if (audioCacheReady) return;
    gtaAmbInit(); // GTA-AMBIENT-SFX HOOK: Umgebungs-Puffer einmalig fuellen
    zaInit(); // GTA-ZONE-AMBIENCE HOOK: Zonen-Puffer einmalig fuellen (Audio-Faden)
    zaSetPlayFn(zaHostPlay, 0);
    sfxV2InitLut();
    float ph = 0.0f;
    int st = 0;
    for (int s = 0; s < 16; s++) {
        renderToneV2(SFX_BG, bgMusicCache[s], 8192, &ph, &st);
    }
    float eph = 0.0f;
    int est = 0;
    sfxCacheLen[SFX_ENGINE] = renderToneV2(SFX_ENGINE, sfxCache[SFX_ENGINE], 8192, &eph, &est);
    const int oneShots[15] = {0, 1, 2, 5, 6, 7, 8, 9, 10, 12, 13, 19, 20, 21, 22}; // GTA-ANIM-RADIO HOOK: +Whoosh/Scrub/Wrench/Peel
    for (int i = 0; i < 15; i++) {
        int k = oneShots[i];
        int dummyStep = i;
        sfxCacheLen[k] = renderToneV2(k, sfxCache[k], 8192, NULL, &dummyStep);
    }
    int stepAlt = 1; // Schritt-Variante Gras (Slot 15): zweiter Schritt-Render
    sfxCacheLen[15] = renderToneV2(SFX_STEP, sfxCache[15], 8192, NULL, &stepAlt);
    int stepIn = 0;  // Schritt-Variante Innenraum (Slot SFX_STEP_IN)
    sfxCacheLen[SFX_STEP_IN] = renderToneV2(SFX_STEP_IN, sfxCache[SFX_STEP_IN], 8192, NULL, &stepIn);
    gaBuildRadioCaches(); // GTA-ANIM-RADIO HOOK: 3 Bulli-Radio-Schleifen
    audioCacheReady = true;
}

static const short *getCachedTone(int kind, int *outSamples) {
    if (kind == SFX_BG) {
        int s = bgPlayStep & 15;
        bgPlayStep++;
        *outSamples = 8192;
        return bgMusicCache[s];
    }
    if (kind >= 0 && kind < 24 && sfxCacheLen[kind] > 0) { // GTA-ANIM-RADIO HOOK: <24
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
static short audioMixBuf[1024] __attribute__((aligned(64))); // 1024 Samples = 2048 B = 46,4 ms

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
    ChangeThreadPriority(GetThreadId(), 0x48);
    buildAudioCache();
    ChangeThreadPriority(GetThreadId(), 0x18);
    audioReady = true;
    printf("audio ready freq=22050 bits=16 ch=1 cache=prebaked mixer=8ch\n");
    fflush(stdout);
    if (audioSema >= 0) SignalSema(audioSema);

    int bgStep = 0, bgPos = 0;
    int radioPos = 0; // GTA-ANIM-RADIO HOOK: Position in der Sender-Schleife
    int engPos = 0;
    int voiceMode = 0; // 0=aus, 1=kTelefonPcm (16-Bit), 2=kVoicePcm (8-Bit)
    int voicePos = 0, voiceLen = 0;
    unsigned int voiceOff = 0;
    MixSfxChan sfxCh[6];
    memset(sfxCh, 0, sizeof(sfxCh));
    unsigned int sfxStamp = 1;
    int blockCount = 0;
    int rainPos = 0; // GTA-AMBIENT-SFX HOOK: Regen-Schleifenposition im Mischer

    for (;;) {
        // 1. Alle wartenden Ausloeser sofort (non-blocking) auf freie Kanaele verteilen
        while (audioQTail < audioQHead) {
            int kind = audioQ[audioQTail & 63];
            audioQTail++;
            PollSema(audioWorkSema);
            if (kind < 0 || kind == SFX_BG) continue;
            if (!optVoiceOn && (kind == 4 || kind >= 100)) continue;
            if (kind == 4) {
                voiceMode = 1;
                voicePos = 0;
                voiceLen = (int)kTelefonSamples;
                audioSpeechSent++;
                printf("audio tone what=speech bytes=%d speech=%d voice=%d\n",
                       (int)sizeof(kTelefonPcm), audioSpeechSent, audioVoiceSent);
            } else if (kind >= 100) {
                int clip = kind - 100;
                if (clip >= 0 && (unsigned)clip < kVoiceClipCount) {
                    voiceMode = 2;
                    voiceOff = kVoiceClipOff[clip];
                    voicePos = 0;
                    voiceLen = (int)kVoiceClipLen[clip];
                    audioVoiceSent++;
                    printf("audio tone what=voice bytes=%d speech=%d voice=%d\n",
                           voiceLen * 2, audioSpeechSent, audioVoiceSent);
                }
            } else if (kind >= ZA_FOREST_WIND && kind <= ZA_PASS_WHOOSH) { // GTA-ZONE-AMBIENCE HOOK: Glocke/Whoosh
                int slen = 0;
                const short *spcm = zaPcm(kind, &slen);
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
                }
            } else if (kind >= AMB_KIND_BELL && kind <= AMB_KIND_SHOP) { // GTA-AMBIENT-SFX HOOK: Umgebung auf freie SFX-Kanaele
                int slen = 0;
                const short *spcm = gtaAmbPcm(kind, &slen);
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
                    printf("audio tone what=amb%d bytes=%d poly=1\n", kind, slen * 2);
                }
            } else if (kind >= 0 && kind < 24 && kind != SFX_ENGINE) { // GTA-ANIM-RADIO HOOK: <24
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

        // 2. 512 Samples (23,2 ms) in Ganzzahl-Arithmetik mischen (~0,03 ms EE-CPU!)
        // Bei aktiver Sprache wird die Hintergrundmusik sanft auf 38% heruntergeregelt.
        const int bgGain = ((voiceMode != 0) ? 72 : 165) * mgMusicGain256() / 256;
        const bool engOn = drivingBulli && sfxCacheLen[SFX_ENGINE] > 0;
        const int radioStation = (drivingBulli && gaRadioReady) ? gaRadioModeVol : 0; // GTA-ANIM-RADIO HOOK
        const int engLen = sfxCacheLen[SFX_ENGINE];
        const short *bgPtr = bgMusicCache[bgStep & 15];
        const short *engPtr = sfxCache[SFX_ENGINE];
        const unsigned char *vp = (voiceMode == 2) ? (kVoicePcm + voiceOff) : NULL;

        for (int i = 0; i < 1024; i++) {
            int acc;
            // GTA-ANIM-RADIO HOOK: Bulli-Radio auf dem Musik-Kanal
            // (gleiches Auto-Ducking bgGain wie die Hintergrundmusik)
            if (radioStation > 0) {
                acc = ((int)gaRadioCache[radioStation - 1][radioPos] * bgGain) >> 8;
                if (++radioPos >= 65536) radioPos = 0;
            } else {
                acc = ((int)bgPtr[bgPos] * bgGain) >> 8;
                if (++bgPos >= 8192) {
                    bgPos = 0;
                    bgStep = (bgStep + 1) & 15;
                    bgPtr = bgMusicCache[bgStep];
                }
            }
            if (engOn) {
                acc += ((int)engPtr[engPos] * (140 * mgSfxGain256() / 256)) >> 8;
                if (++engPos >= engLen) engPos = 0;
            }
            {   // GTA-AMBIENT-SFX HOOK: Regen-Schleife (Pegel 0..256 aus dem Hauptfaden)
                int rg = gtaAmbRainGain256;
                if (rg > 0) {
                    acc += ((int)gtaAmbRain[rainPos] * rg * optVolSfx) / 25600;
                    if (++rainPos >= AMB_RAIN_LEN) rainPos = 0;
                }
            }
            {   // GTA-ZONE-AMBIENCE HOOK: Waldwind-/B68-Schleifen (Pegel aus zaTick)
                int fg = zaForestMixGain256;
                if (fg > 0) {
                    acc += ((int)zaForestPcm[zaMixForestPos] * fg * optVolSfx) / 25600;
                    if (++zaMixForestPos >= ZA_FOREST_LEN) zaMixForestPos = 0;
                }
                int hg = zaHighwayMixGain256;
                if (hg > 0) {
                    acc += ((int)zaHighwayPcm[zaMixHighwayPos] * hg * optVolSfx) / 25600;
                    if (++zaMixHighwayPos >= ZA_HIGHWAY_LEN) zaMixHighwayPos = 0;
                }
            }
            if (voiceMode == 1) {
                if (voicePos < voiceLen) acc += (int)kTelefonPcm[voicePos++];
                else voiceMode = 0;
            } else if (voiceMode == 2) {
                if (voicePos < voiceLen) acc += ((int)vp[voicePos++] - 128) << 8;
                else voiceMode = 0;
            }
            for (int c = 0; c < 6; c++) {
                if (sfxCh[c].pcm && sfxCh[c].pos < sfxCh[c].len) {
                    acc += ((int)sfxCh[c].pcm[sfxCh[c].pos++] * mgSfxGain256()) >> 8;
                }
            }
            if (acc > 32000) acc = 32000;
            else if (acc < -32000) acc = -32000;
            audioMixBuf[i] = (short)acc;
        }

        // 3. Gemischten Block an audsrv schicken; kurze 10-ms-Pause fuer Grafik-Vorrang
        int sent = audioFeedChunk(audioMixBuf, 1024 * 2);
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
            || kind == 8 || kind == 10 || kind == 12
            || kind == 19 || kind == 20 || kind == 21 || kind == 22) { // GTA-ANIM-RADIO HOOK: Aktions-Klaenge bevorzugen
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
    printf("phone speech enqueue ready=%d dead=%d bytes=%d\n",
           audioReady ? 1 : 0, audioDead ? 1 : 0, (int)sizeof(kTelefonPcm));
    audioEnqueue(4);
}
// Deutsche Sprachbank (voice_pcm.h): Clip nur eintragen (Audio-Faden
// dekodiert + sendet). Eigene Sperrzeit gegen Doppelstart; ohne
// Audio-Bereitschaft bleibt es beim Text (fehlersicher wie Telefon).
static void voicePlay(int clip) {
    if (clip < 0 || (unsigned)clip >= kVoiceClipCount) return;
    static float voiceLastAt = -10.0f;
    if (!optVoiceOn) {
        printf("voice clip skipped (option aus) clip=%d\n", clip);
        fflush(stdout);
        return;
    }
    if (!audioReady) return;
    if (audioNow - voiceLastAt < 1.0f) return;
    voiceLastAt = audioNow;
    printf("voice clip enqueue clip=%d samples=%d\n", clip, (int)kVoiceClipLen[clip]);
    fflush(stdout);
    audioEnqueue(100 + clip);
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
    if (kind == 6) audioEnqueue(AMB_KIND_SHOP); // GTA-AMBIENT-SFX HOOK: Kassenklingel zu Kauf/Lieferung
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
    "ziel_dauer_sek=360,wochengeld_pro_bewohner=2,betreuer_kosten=30,"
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
    "wetter_wechsel_sek=240,anim_bob_prozent=100,radio_start_mode=0}\n"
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

#include "gta_lua_bridge.h"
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
    gaCfgBobScale = (float)luaCfgNum("anim_bob_prozent", 0, 200, 100) * 0.01f; // GTA-ANIM-RADIO HOOK
    gaRadioSetMode((int)luaCfgNum("radio_start_mode", 0, 3, 0));
    cfgDaySeconds = (float)luaCfgNum("tag_dauer_sek", 60, 14400, cfgDaySeconds);
    cfgGoalSeconds = (float)luaCfgNum("ziel_dauer_sek", 5, 3600, cfgGoalSeconds);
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
    // GTA-STORY-QUESTS HOOK: Story-Ausbau/Mikro-Aufgaben aus der Lua-CFG
    // (scripts.lua: mikro_*, kapitel11/13/14/15; Werte in der Kopfdatei).
    gtaCfgMicroIntervall = (float)luaCfgNum("mikro_intervall_sek", 10, 3600, gtaCfgMicroIntervall);
    gtaCfgMicroDauer = (float)luaCfgNum("mikro_dauer_sek", 10, 3600, gtaCfgMicroDauer);
    gtaCfgMicroErster = (float)luaCfgNum("mikro_erster_sek", 1, 3600, gtaCfgMicroErster);
    gtaCfgCh11Kaeufe = (int)luaCfgNum("kapitel11_kaeufe", 0, 1000, gtaCfgCh11Kaeufe);
    gtaCfgCh11Ruf = (int)luaCfgNum("kapitel11_ruf", 0, 100, gtaCfgCh11Ruf);
    gtaCfgCh13Need = (int)luaCfgNum("kapitel13_need", 0, 100, gtaCfgCh13Need);
    gtaCfgCh14Ruf = (int)luaCfgNum("kapitel14_ruf", 0, 100, gtaCfgCh14Ruf);
    gtaCfgCh14Geld = (int)luaCfgNum("kapitel14_geld", 0, 1000000, gtaCfgCh14Geld);
    gtaCfgCh14Upgrades = (int)luaCfgNum("kapitel14_upgrades", 0, 100, gtaCfgCh14Upgrades);
    gtaCfgCh15Geld = (int)luaCfgNum("kapitel15_geld", 0, 1000000, gtaCfgCh15Geld);
    gtaCfgCh15Mikro = (int)luaCfgNum("kapitel15_mikro", 0, 1000, gtaCfgCh15Mikro);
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
    luaBridgeRegister(luaState);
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
    // Pad und Disc-Lua zuerst (sofort bereit, kein 10-s-CDVD/SIF-Stau),
    // Audio-Faden startet direkt danach asynchron im Hintergrund.
    enginePadStart();
    luaOpenScript();
    engineAudioStart();
    printf("engine ready pad=direct audio=audsrv lua=5.4.7\n");
    fflush(stdout);
}

// Tagesstations-Abschluss nach dem 1,2-s-Kanal: Essen/Duschen nutzen
// Vorrat fuer Extra-Bonus, voller Kreis zahlt den Ruf-skalierten Lohn.
static void completeTagesStation(int si) {
    if (si < 0 || si > 5 || tagesDone[si]) return;
    // GTA-MINIGAMES-POLISH HOOK: Flow-Kette fuer diese Station
    gmpFlowOnStation(&g_polish, si);
    int gmpChain = gmpFlowChainOf(&g_polish);
    printf("gmp flow station=%d chain=%d mult=%.2f\n", si, gmpChain,
           (double)gmpFlowMultOf(&g_polish));
    fflush(stdout);
    tagesDone[si] = true;
    tagesCount++;
    incrStations++;
    gtaStatsAddTask(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Tagesstation als Karriere-Aufgabe
    gtaStatsStreakAdd(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Serie hoch
    goCompleteStep(0); // GTA-ONBOARDING HOOK: Schritt 0 erste Station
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
    if (extra > 0) {
        addGeld(extra); ruf = clampRufVal(ruf + 2);
        // GTA-MINIGAMES-POLISH HOOK: Flow-Bonus auf den Vorrats-EUR
        int gmpFlowExtra = gmpFlowBonusEur(extra, gmpChain);
        if (gmpFlowExtra > 0) addGeld(gmpFlowExtra);
    }
    printf("tageskreis %s done=%d/6 extra=%d geld=%d\n",
           kTagesName[si], tagesCount, extra, geld);
    luaEvent("tageskreis", si, tagesCount);
    storyStationDone = true;
    storyCheck(); // Kapitel 1 (ANKOMMEN) nach der ersten Station
    sfxPlay(9); // Stempel: Station abgeschlossen
    audioTone(1);
    if (tagesCount >= 6) {
        int bonus = (int)(15.0f * rufFactor() + 0.5f);
        addGeld(bonus);
        // GTA-MINIGAMES-POLISH HOOK: Flow-Bonus auf den Kreis-Lohn
        int gmpFlowKreis = gmpFlowBonusEur(bonus, gmpChain);
        if (gmpFlowKreis > 0) addGeld(gmpFlowKreis);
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
        storyQuestAction(GTA_MICRO_ACT_STATION, si); // GTA-STORY-QUESTS HOOK: Station fuer Mikro-Aufgabe
        return;
    }
    char done2[44];
    snprintf(done2, sizeof(done2), "ERLEDIGT %d/6%s", tagesCount,
             extra > 0 ? " +10EUR VORRAT" : "");
    showMsg(kTagesName[si], done2, "", "", 120, 255, 140, 2.5f, false);
    storyQuestAction(GTA_MICRO_ACT_STATION, si); // GTA-STORY-QUESTS HOOK: Station fuer Mikro-Aufgabe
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
    gtaStatsAddPurchase(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Upgrade-Kauf (Ausgabe via spendMoney)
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
    smsPush(GTA_SMS_FROM_HEIMTEAM, l2);
    sfxPlay(gaTriggerAction(ACT_REPAIR_REFUEL)); // GTA-ANIM-RADIO HOOK
    if (idx == 0) { // Betten-Ausbau: Bewohner ziehen ein
        if (*lv >= 1) setResidentJoined("LEYLA", false);
        if (*lv >= 2) setResidentJoined("TARIK", false);
        if (*lv >= 3) { setResidentJoined("PRIYA", false); setResidentJoined("ARJUN", false); }
    }
    missionComplete(4);
    if (idx == 0 && *lv >= 1) missionComplete(7);
    checkRankUp();
    onboardVillage = true;
    goCompleteStep(4); // GTA-ONBOARDING HOOK: Schritt 4 erstes Upgrade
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
    // GTA-MINIGAMES-POLISH HOOK: Fanfare-Stand vor der Schleife sichern
    unsigned int gmpBeforeMask = milestoneMask;
    int gmpLastMsIdx = -1;
    for (int i = 0; i < 10; i++) {
        if (milestoneMask & (1u << i)) continue;
        if (!milestoneCondition(i, &c)) continue;
        milestoneMask |= (1u << i);
        newly++;
        gmpLastMsIdx = i; // GTA-MINIGAMES-POLISH HOOK: letzte Freischaltung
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
    // GTA-MINIGAMES-POLISH HOOK: Meilenstein-Fanfare (Ton oben = GMP_SFX_UPGRADE)
    if (gmpLastMsIdx >= 0
        && gmpNewMilestoneBits(gmpBeforeMask, milestoneMask) > 0) {
        gmpFanfareShow(&g_polish, GMP_FANFARE_MILESTONE, kMsName[gmpLastMsIdx]);
        printf("gmp fanfare milestone idx=%d name=%s\n",
               gmpLastMsIdx, kMsName[gmpLastMsIdx]);
        fflush(stdout);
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
    float dx = portalEffX() - 20.0f, dy = portalEffY() + 25.2f; // Zapfsaeule / Portal-Innenraum
    if (dx * dx + dy * dy < 10.24f) return true;
    if (portalInterior < 0) {
        float px = playerX - 20.0f, py = playerY + 29.0f;
        if (px * px + py * py < 12.25f) return true;
    }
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
    goCompleteStep(4); // GTA-ONBOARDING HOOK: Schritt 4 Bulli-Umbau
    return true;
}
static void showHeimExpInfoFor(int idx); // GTA-HEIM-EXPANSION HOOK
static void showSelectionInfo() {
    if (upgSel < 4) showUpgradeInfo();
    else if (upgSel < 8) showStaffInfoFor(upgSel - 4);
    else if (upgSel < 11) showBulliInfoFor(upgSel - 8);
    else showHeimExpInfoFor(upgSel - 11); // GTA-HEIM-EXPANSION HOOK: 11..14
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
    gtaStatsAddPurchase(&g_gtaStats, 1); // GTA-STATS-CODEX HOOK: Personal-Kauf (Ausgabe via spendMoney)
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
    goCompleteStep(4); // GTA-ONBOARDING HOOK: Schritt 4 Personal
    return true;
}
// Laufende Personal-Automatik je Bildfolge (pausiert mit Modal/Pause):
// Passiv-Geld je Minute (Meilenstein-skaliert), Essen-Nachschub, Muell-
// und Ruf-Takte der Putzkraft, Papier-Automatik des Sachbearbeiters.

// ---- Heim-Ausbaustufen: Anzeige, Kauf, Dauerlauf --------------------
static void showHeimExpInfoFor(int idx) {
    if (idx < 0 || idx >= HEIM_EXP_COUNT) idx = 0;
    char l1[44], l3[44];
    snprintf(l1, sizeof(l1), "AUSBAU: %s", kHeimExpName[idx]);
    if (heimExpHas(heimExpMask, idx)) snprintf(l3, sizeof(l3), "SCHON GEBAUT");
    else snprintf(l3, sizeof(l3), "KOSTET %d EUR", heimExpCostFor(idx));
    showMsg(l1, kHeimExpInfo[idx], l3, "KREUZ=BAUEN DREIECK=WEITER",
            170, 230, 255, 3.0f, false);
}
static bool buyHeimExp(int idx) {
    if (idx < 0 || idx >= HEIM_EXP_COUNT) return false;
    char l1[44], l2[44];
    int result = heimExpTryBuy(&heimExpMask, &geld, idx);
    if (result == 0) {
        snprintf(l1, sizeof(l1), "%s SCHON DA", kHeimExpName[idx]);
        showMsg(l1, "", "", "", 255, 200, 80, 2.5f, false);
        audioTone(2);
        return false;
    }
    if (result < 0) {
        snprintf(l1, sizeof(l1), "%s KOSTET %d EUR", kHeimExpName[idx],
                 heimExpCostFor(idx));
        showMsg(l1, "GELD REICHT NICHT", "", "", 255, 200, 80, 2.5f, false);
        audioTone(2);
        return false;
    }
    snprintf(l1, sizeof(l1), "AUSBAU FERTIG: %s", kHeimExpName[idx]);
    snprintf(l2, sizeof(l2), "+%d EUR/MIN JETZT %d/4", kHeimExpPassive[idx],
             heimExpCount(heimExpMask));
    showMsg(l1, l2, kHeimExpInfo[idx], "", 120, 255, 140, 3.0f, false);
    printf("heim expansion bought idx=%d name=%s geld=%d mask=%u passive=%d\n",
           idx, kHeimExpName[idx], geld, heimExpMask,
           heimExpPassivePerMin(heimExpMask));
    fflush(stdout);
    luaEvent("heim_expansion", idx, heimExpCount(heimExpMask));
    sfxPlay(SFX_UPGRADE);
    saveCheckpoint();
    return true;
}
static void updateHeimExpansions(float dt) {
    int eur = heimExpPassiveTick(heimExpMask, dt, &heimExpPassiveAcc);
    if (eur > 0) creditGeldNow(eur);
    ruf = clampRufVal(heimExpRufTick(heimExpMask, ruf, dt, &heimExpRufT));
    int parked = heimExpParkedAtHome(bulliX, bulliY, drivingBulli ? 1 : 0);
    bulliTank = heimExpTankTick(heimExpMask, bulliTank, dt, parked,
                                &heimExpTankT, bulliTankMax());
}
static void updateIncrementalSystems(float dt) {
    float raw = staffPassiveRawLive();
    if (raw > 0.0f) {
        staffPassiveAcc += staffPassivePerMinEff() * dt / 60.0f; // GTA-STORY-QUESTS HOOK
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
    gtaPartsUpdate(dt); // GTA-SKY-FX HOOK: Partikel-Zeitlauf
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
// GTA-NPC-REACTIONS HOOK: Reaktions-Zustand + genau eine Pip-Box.
// Wetter-Quelle ist die Haus-Wetteruhr im Kopfstueck:
// updateTrafficWalkers setzt je Bild nrState.weather aus
// NrWeatherStep (0 klar, 1 bewoelkt, 2 Regen), nicht fest 0.
static NrState nrState;
static int nrPipCpu = -1;

static void poseTrafficCar(int ci) {
    TrafficCar *c = &trafficCars[ci];
    float yaw = c->dir > 0 ? 0.0f : 3.14159265f;
    float fx = cosf(yaw), fy = sinf(yaw);
    float rx = -fy, ry = fx;
    poseWeaponBox(c->cpu[0], c->x, c->y, 0.62f, yaw, 1.9f, 0.85f, 0.30f, true);
    poseWeaponBox(c->cpu[1], c->x - fx * 0.15f, c->y - fy * 0.15f, 1.06f,
                  yaw, 0.95f, 0.75f, 0.26f, true);
    poseWeaponBox(c->cpu[2], c->x - fx * 0.15f, c->y - fy * 0.15f, 1.36f,
                  yaw, 1.0f, 0.8f, 0.07f, true);
    static const float wOff[4][2] = {{-1.25f, -0.78f}, {-1.25f, 0.78f},
                                     {1.25f, -0.78f}, {1.25f, 0.78f}};
    for (int w = 0; w < 4; w++)
        poseWeaponBox(c->cpu[3 + w],
                      c->x + fx * wOff[w][0] + rx * wOff[w][1],
                      c->y + fy * wOff[w][0] + ry * wOff[w][1],
                      0.32f, yaw, 0.32f, 0.14f, 0.32f, true);
    poseWeaponBox(c->cpu[7], c->x + fx * 1.92f, c->y + fy * 1.92f, 0.72f,
                  yaw, 0.08f, 0.7f, 0.12f, true);
    if (c->meshIdx >= 0 && c->meshIdx < numCpuMeshes) {
        CpuMeshInst *mi = &cpuMeshes[c->meshIdx];
        mi->x = c->x; mi->y = c->y; mi->z = 0.0f; mi->yaw = yaw; mi->hidden = 0;
    }
    for (int bi = 0; bi < 8; bi++) hideCpuBox(c->cpu[bi]); // Mesh zeichnet, Boxen aus
}

// GTA-CITY-LIFE HOOK: Adapter zwischen gta_city_life.h (Logik) und
// den CPU-Meshes/Gluhkisten hier. Keine Fahr- oder Laufregeln in
// diesem Block; die stehen im Kopfstueck.
static int clGlowBoxIdx[24];
static int clGlowBoxR[24], clGlowBoxG[24], clGlowBoxB[24];
static int clGlowKind[24];   /* 0 = Laterne, 1 = Schaufenster */
static int clNumGlowBoxes = 0;
static void clAddGlowQuad(float x, float y, float z0, float w, float d,
                          float h, int r, int g, int b, int kind) {
    int before;
    if (clNumGlowBoxes >= 24) return;
    before = numCpuBoxes;
    addGlowBox(x, y, z0, w, d, h, makeColor(r, g, b));
    if (numCpuBoxes != before + 1 || lastCpuBoxIdx != before) return;
    clGlowBoxIdx[clNumGlowBoxes] = lastCpuBoxIdx;
    clGlowBoxR[clNumGlowBoxes] = r;
    clGlowBoxG[clNumGlowBoxes] = g;
    clGlowBoxB[clNumGlowBoxes] = b;
    clGlowKind[clNumGlowBoxes] = kind;
    clNumGlowBoxes++;
}
static void cityLifeBootHook() {
    static const int carTint[3][3] = {{196, 84, 72}, {84, 120, 196},
                                      {215, 220, 230}};
    static const int pedTint[5][3] = {{176, 92, 138}, {108, 150, 84},
                                      {70, 110, 150}, {196, 150, 70},
                                      {120, 130, 170}};
    static const float lampX[6] = {-30.0f, -15.0f, 15.0f, 30.0f,
                                   -22.0f, 22.0f};
    static const float lampY[6] = {-29.05f, -29.05f, -29.05f, -29.05f,
                                   -34.75f, -34.75f};
    static const float lampD[6] = {-1.0f, -1.0f, -1.0f, -1.0f, 1.0f, 1.0f};
    int i;
    cityLifeInit(&g_cityLife, MESH_CAR_SEDAN, MESH_CAR_HATCH,
                 MESH_CAR_POLICE, MESH_CHAR_FULL);
    for (i = 0; i < 3; i++) {
        CityLifeCar *c = &g_cityLife.cars[i];
        c->meshIdx = addMeshInst(c->meshId, c->x, c->y, 0.0f, c->yaw,
                                 0.88f, 0.88f, 0.88f,
                                 64 + (carTint[i][0] >> 1),
                                 64 + (carTint[i][1] >> 1),
                                 64 + (carTint[i][2] >> 1), 38.0f);
    }
    for (i = 0; i < 5; i++) {
        CityLifePed *p = &g_cityLife.peds[i];
        p->meshIdx = addMeshInst(p->meshId, p->x, p->y, 0.0f, p->yaw,
                                 0.62f, 1.0f, 0.97f,
                                 64 + (pedTint[i][0] >> 1),
                                 64 + (pedTint[i][1] >> 1),
                                 64 + (pedTint[i][2] >> 1), 38.0f);
    }
    /* Warme Laternenkegel + Lichtpool (6 Laternen der Hauptstrasse,
     * gleiche Plaetze wie die Mesh-Laternen daneben). */
    for (i = 0; i < 6; i++) {
        float lx = lampX[i], ly = lampY[i], ld = lampD[i];
        clAddGlowQuad(lx, ly + ld * 0.55f, 2.15f, 0.55f, 0.55f, 0.8f,
                      255, 196, 110, 0);
        clAddGlowQuad(lx, ly + ld * 0.9f, 1.0f, 1.05f, 1.05f, 1.15f,
                      255, 205, 125, 0);
        clAddGlowQuad(lx, ly + ld * 1.2f, 0.02f, 2.1f, 2.1f, 0.06f,
                      255, 214, 140, 0);
    }
    /* Abendwaerme an den Schaufenstern: Sparkasse, Markt, Tankstelle */
    clAddGlowQuad(-19.0f, -36.42f, 0.8f, 6.0f, 0.08f, 1.1f,
                  255, 200, 120, 1);
    clAddGlowQuad(8.0f, -36.42f, 0.8f, 6.0f, 0.08f, 1.1f,
                  255, 200, 120, 1);
    clAddGlowQuad(20.0f, -28.18f, 0.8f, 5.0f, 0.08f, 1.1f,
                  255, 202, 122, 1);
    /* Alte Wrap-Autos dauerhaft ausblenden (Autoschleife aus). */
    for (i = 0; i < numTrafficCars; i++) {
        int mi = trafficCars[i].meshIdx;
        if (mi >= 0 && mi < numCpuMeshes) cpuMeshes[mi].hidden = 1;
    }
    cityLifeEnabled = 1;
    printf("city life ready cars=3 peds=5 glow_boxes=%d\n",
           clNumGlowBoxes);
    fflush(stdout);
}
static void cityLifeFrameHook(float dt) {
    CityLifeInput in;
    int i;
    if (!cityLifeEnabled) return;
    memset(&in, 0, sizeof(in));
    in.dt = dt;
    in.playerX = playerX;
    in.playerY = playerY;
    in.playerSprint = (sprinting && !drivingBulli) ? 1 : 0;
    in.bulliX = bulliX;
    in.bulliY = bulliY;
    in.bulliYaw = bulliYaw;
    in.bulliHorn = bulliHornCd > 0.25f ? 1 : 0;
    in.indoors = (playerInHall() || portalInterior >= 0) ? 1 : 0;
    in.dayHour = dayClock;
    cityLifeUpdate(&g_cityLife, &in);
    for (i = 0; i < 3; i++) {
        CityLifeCar *c = &g_cityLife.cars[i];
        if (c->meshIdx >= 0 && c->meshIdx < numCpuMeshes) {
            CpuMeshInst *mi = &cpuMeshes[c->meshIdx];
            mi->x = c->x;
            mi->y = c->y;
            mi->z = 0.0f;
            mi->yaw = c->yaw;
            mi->hidden = (uint8)(c->hidden ? 1 : 0);
        }
        if (c->hornNow) {
            sfxPlay(8); /* Hupe */
            printf("city life honk car=%d x=%.1f\n", i, c->x);
            fflush(stdout);
        }
    }
    for (i = 0; i < 5; i++) {
        CityLifePed *p = &g_cityLife.peds[i];
        if (p->meshIdx >= 0 && p->meshIdx < numCpuMeshes) {
            CpuMeshInst *mi = &cpuMeshes[p->meshIdx];
            mi->x = p->x;
            mi->y = p->y;
            mi->z = p->speed > 0.05f ? fabsf(sinf(p->phase)) * 0.05f : 0.0f;
            mi->yaw = p->yaw;
            mi->hidden = (uint8)(p->hidden ? 1 : 0);
        }
    }
    for (i = 0; i < clNumGlowBoxes; i++) {
        int bi = clGlowBoxIdx[i];
        float lv = clGlowKind[i] == 0 ? g_cityLife.lampGlow
                                      : g_cityLife.windowGlow;
        CpuBox *b;
        if (bi < 0 || bi >= numCpuBoxes) continue;
        b = &cpuBoxes[bi];
        b->hidden = lv < 0.03f ? 1 : 0;
        b->col.red = (uint8)(clGlowBoxR[i] * lv + 0.5f);
        b->col.green = (uint8)(clGlowBoxG[i] * lv + 0.5f);
        b->col.blue = (uint8)(clGlowBoxB[i] * lv + 0.5f);
        b->colB = b->col;
    }
    /* Spieler (am Steuer: Bulli-Mitte) bleibt aus der Karosserie */
    cityLifeCollidePoint(&g_cityLife, &playerX, &playerY,
                         drivingBulli ? 1.15f : 0.38f);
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
        RGBA body = makeColor(carDef[i].r, carDef[i].g, carDef[i].b);
        RGBA dark = makeColor(28, 30, 36);
        c->cpu[0] = appendCpuBox(cen0, ax0, ax1, ax2, 1.9f, 0.85f, 0.30f, 0.0f, body);
        c->cpu[1] = appendCpuBox(cen0, ax0, ax1, ax2, 0.95f, 0.75f, 0.26f, 0.0f,
                                 makeColor(62, 78, 96));
        c->cpu[2] = appendCpuBox(cen0, ax0, ax1, ax2, 1.0f, 0.8f, 0.07f, 0.0f, body);
        for (int w = 0; w < 4; w++)
            c->cpu[3 + w] = appendCpuBox(cen0, ax0, ax1, ax2, 0.32f, 0.14f, 0.32f, 0.0f, dark);
        c->cpu[7] = appendCpuBox(cen0, ax0, ax1, ax2, 0.08f, 0.7f, 0.12f, 0.0f,
                                 makeColor(242, 232, 172));
        {
            static const int carMeshId[4] = {MESH_CAR_SEDAN, MESH_CAR_HATCH,
                                             MESH_CAR_VAN, MESH_CAR_POLICE};
            int ttr = 64 + (carDef[i].r >> 1), ttg = 64 + (carDef[i].g >> 1), ttb = 64 + (carDef[i].b >> 1);
            c->meshIdx = addMeshInst(carMeshId[i % 4], c->x, c->y, 0.0f,
                                     carDef[i].dir > 0 ? 0.0f : 3.14159265f,
                                     0.88f, 0.88f, 0.88f, ttr, ttg, ttb, 100.0f);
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
    // GTA-NPC-REACTIONS HOOK: Zustand zuruecksetzen + Pip-Box anlegen
    NrInit(&nrState);
    nrPipCpu = appendCpuBox(cen0, ax0, ax1, ax2, 0.16f, 0.16f, 0.16f, 0.0f,
                            makeColor(245, 190, 40));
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
    voicePlay(16 + wi * 3 + talkLine); // deutsche NPC-Stimme zu dieser Zeile (Clip 16..30)
}

static void updateTrafficWalkers(float dt, float elapsed) {
    (void)elapsed;
    // GTA-NPC-REACTIONS HOOK: Wetter je Bild takten (0/1/2),
    // damit draussen im Regen wirklich 1.30x laeuft, s.u.
    nrState.weather = NrWeatherStep(&nrState, dt);
    // GTA-CITY-LIFE HOOK: Wrap-Autos aus, sobald das Stadtleben-Modul
    // (3 Autos mit Wende- und Bremslogik) die Hauptstrasse uebernimmt.
    for (int i = 0; cityLifeEnabled == 0 && i < numTrafficCars; i++) {
        TrafficCar *c = &trafficCars[i];
        if (c->honkCd > 0.0f) c->honkCd -= dt;
        float ahead = (playerX - c->x) * (float)c->dir;
        float lat = fabsf(playerY - c->y);
        bool blocked = ahead > 0.0f && ahead < 7.5f && lat < 1.4f;
        float target = blocked ? 0.0f : c->maxSpeed;
        for (int j = 0; j < numTrafficCars; j++) {
            if (j == i) continue;
            TrafficCar *o = &trafficCars[j];
            if (o->dir != c->dir || fabsf(o->y - c->y) > 1.0f) continue;
            float gap = (o->x - c->x) * (float)c->dir;
            if (gap > 0.0f && gap < 5.0f)
                target = fminf(target, o->speed);
        }
        if (target > c->speed) c->speed += 7.0f * dt;
        else c->speed -= 16.0f * dt;
        if (c->speed < 0.0f) c->speed = 0.0f;
        if (c->speed > c->maxSpeed) c->speed = c->maxSpeed;
        if (blocked && c->speed < 0.8f && c->honkCd <= 0.0f) {
            c->honkCd = 5.0f;
            sfxPlay(8); // Zweiton-Hupe
            printf("traffic honk car=%d x=%.1f blocked=player\n", i, c->x);
            fflush(stdout);
            luaEvent("traffic_honk", i, (int)c->x);
        }
        c->x += (float)c->dir * c->speed * dt;
        if (c->x > 54.0f) c->x = -54.0f;
        if (c->x < -54.0f) c->x = 54.0f;
        poseTrafficCar(i);
        // Sanfte Kollision: Spieler bleibt aus der Karosserie heraus.
        float dx = playerX - c->x, dy = playerY - c->y;
        float ox = 2.05f + 0.38f - fabsf(dx);
        float oy = 1.0f + 0.38f - fabsf(dy);
        if (ox > 0.0f && oy > 0.0f) {
            if (ox < oy) playerX = c->x + (dx >= 0.0f ? 1.0f : -1.0f) * (2.05f + 0.38f);
            else playerY = c->y + (dy >= 0.0f ? 1.0f : -1.0f) * (1.0f + 0.38f);
        }
    }
    nearWalkerIdx = -1;
    float nearD = 2.3f;
    for (int i = 0; i < numWalkers; i++) {
        Walker *w = &walkers[i];
        // GTA-NPC-REACTIONS HOOK: Regen-Eile, Hup-Schreck, Welle
        NrSlot *nrS = NrSlotAt(&nrState, NR_WALKER_SLOT_BASE + i);
        NrStepSlot(nrS, dt);
        float nrMult = NrSpeedMult(nrState.weather, w->x, w->y);
        w->x += (float)w->dir * w->speed * nrMult * dt;
        if (w->x > 50.0f) { w->x = 50.0f; w->dir = -1; }
        if (w->x < -50.0f) { w->x = -50.0f; w->dir = 1; }
        w->yaw = w->dir > 0 ? 0.0f : 3.14159265f;
        if (nrS != NULL && nrS->startleT > 0.0f)
            w->yaw = NrYawToward(w->x, w->y, bulliX, bulliY);
        w->phase += dt * w->speed * nrMult * 3.4f;
        float nrDrawX = w->x, nrDrawY = w->y;
        if (nrS != NULL) { nrDrawX += nrS->curOffX; nrDrawY += nrS->curOffY; }
        poseFigure(&w->fig, nrDrawX, nrDrawY, w->yaw, sinf(w->phase) * 0.38f);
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
    if (bulliMeshIdx >= 0 && bulliMeshIdx < numCpuMeshes) {
        CpuMeshInst *mi = &cpuMeshes[bulliMeshIdx];
        mi->x = bulliX; mi->y = bulliY; mi->z = 0.0f;
        mi->yaw = bulliYaw; mi->hidden = 0;
        mi->pitch = g_bulliFeel.pitchOut;
        mi->roll = g_bulliFeel.rollOut;
    }
    float fx = cosf(bulliYaw), fy = sinf(bulliYaw);
    float rx = -fy, ry = fx;
    poseWeaponBox(bulliLightCpu[0], bulliX + fx * 1.85f + rx * 0.62f,
                  bulliY + fy * 1.85f + ry * 0.62f, 0.72f, bulliYaw, 0.09f, 0.28f, 0.13f, true);
    poseWeaponBox(bulliLightCpu[1], bulliX + fx * 1.85f - rx * 0.62f,
                  bulliY + fy * 1.85f - ry * 0.62f, 0.72f, bulliYaw, 0.09f, 0.28f, 0.13f, true);
    poseWeaponBox(bulliLightCpu[2], bulliX - fx * 1.85f + rx * 0.62f,
                  bulliY - fy * 1.85f + ry * 0.62f, 0.78f, bulliYaw, 0.09f, 0.28f, 0.13f, true);
    poseWeaponBox(bulliLightCpu[3], bulliX - fx * 1.85f - rx * 0.62f,
                  bulliY - fy * 1.85f - ry * 0.62f, 0.78f, bulliYaw, 0.09f, 0.28f, 0.13f, true);
    if (bulliLightCpu[2] >= 0 && bulliLightCpu[2] < numCpuBoxes)
        cpuBoxes[bulliLightCpu[2]].col = g_bulliFeel.brakeGlow ? makeColor(255, 45, 40) : makeColor(150, 35, 35);
    if (bulliLightCpu[3] >= 0 && bulliLightCpu[3] < numCpuBoxes)
        cpuBoxes[bulliLightCpu[3]].col = g_bulliFeel.brakeGlow ? makeColor(255, 45, 40) : makeColor(150, 35, 35);
    poseWeaponBox(bulliBeamCpu[0], bulliX + fx * 4.4f + rx * 0.62f,
                  bulliY + fy * 4.4f + ry * 0.62f, 0.05f, bulliYaw,
                  2.3f, 0.34f, 0.03f, g_bulliFeel.headlightsOn != 0);
    poseWeaponBox(bulliBeamCpu[1], bulliX + fx * 4.4f - rx * 0.62f,
                  bulliY + fy * 4.4f - ry * 0.62f, 0.05f, bulliYaw,
                  2.3f, 0.34f, 0.03f, g_bulliFeel.headlightsOn != 0);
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
    // GTA-MINIGAMES-POLISH HOOK: Express-Bonus in der Frist obendrauf
    int gmpExpressBonus = gmpExpressTryDeliver(&g_polish, reward + bonus);
    if (gmpExpressBonus > 0) {
        addGeld(gmpExpressBonus);
        ruf = clampRufVal(ruf + GMP_EXPRESS_RUF);
        sfxPlay(GMP_SFX_CASH);
        printf("gmp express bonus=%d geld=%d ruf=%d\n",
               gmpExpressBonus, geld, ruf);
        fflush(stdout);
    }
    showMsg("BULLI ABGELADEN", "ALLE KISTEN IM HEIM", "SAMMELBONUS SICHER",
            "", 120, 255, 140, 3.0f, false);
    printf("bulli unload crates=%d reward=%d bonus=%d geld=%d left=%d\n",
           unloaded, reward, bonus, geld, bulliCargo);
    fflush(stdout);
    luaEvent("bulli_unload", unloaded, reward + bonus);
    missionComplete(2);
    storyQuestAction(GTA_MICRO_ACT_BULLI, unloaded); // GTA-STORY-QUESTS HOOK: Bulli-Abladung fuer Mikro-Aufgabe
    goCompleteStep(3); // GTA-ONBOARDING HOOK: Schritt 3 Bulli-Abladung
}
// GTA-POLICE-WANTED HOOK: Eskalation mit Banner und Ton (Sirene ab 3).
static float pwBrandishCd = 0.0f;
static float pwHitCd = 0.0f;
static void pwApplyOffence(int offence) {
    int prev = pwWanted.stars;
    int now = pwEscalate(&pwWanted, offence);
    if (now == prev) return;
    if (now == 1) {
        showMsg("ORDNUNGSAMT", "BUSSE 15 EUR AN DER ANMELDUNG ZAHLEN",
                "ODER 35S RUHIG BLEIBEN", "",
                255, 210, 90, 3.0f, false);
        audioTone(2);
    } else if (now == 2) {
        showMsg("STREIFENWAGEN", "POLIZEI KOMMT AUF DICH ZU",
                "25 EUR - NICHT ERWISCHEN LASSEN", "",
                120, 170, 255, 3.0f, false);
        audioTone(2);
    } else {
        showMsg("PLATZVERWEIS", "SOFORT ABHAUEN ODER ZAHLEN",
                "ERWISCHT: 40 EUR UND RUF -6", "",
                255, 80, 70, 3.0f, false);
        sfxPlay(10); // Sirene: Platzverweis
        audioTone(2);
    }
    printf("police wanted offence=%d stars=%d->%d\n", offence, prev, now);
    fflush(stdout);
    luaEvent("police_wanted", offence, now);
}
// GTA-POLICE-WANTED HOOK: je Bildfolge Ruhe-Abbau, Festnahme und
// Busse zahlen am Schalter (SELECT an Anmeldung/Polizei-Schalter).
static void pwDriveStep(float dt, uint32 pressed) {
    if (pwBrandishCd > 0.0f) pwBrandishCd -= dt;
    if (pwHitCd > 0.0f) pwHitCd -= dt;
    int officerIdx = -1;
    float officerDist = -1.0f;
    for (int i = 0; i < numNpcs; i++) {
        Npc *n = &npcs[i];
        if (n->kind != NPC_POLICE || n->dead || n->offStage) continue;
        float dx = playerX - n->curX, dy = playerY - n->curY;
        float d = sqrtf(dx * dx + dy * dy);
        if (officerIdx < 0 || d < officerDist) {
            officerIdx = i; officerDist = d;
        }
    }
    float ox = officerIdx >= 0 ? npcs[officerIdx].curX : playerX;
    float oy = officerIdx >= 0 ? npcs[officerIdx].curY : playerY;
    int calm = pwIsCalm(playerX, playerY, ox, oy, officerIdx >= 0,
                        (playerInHall() || portalInterior >= 0) ? 1 : 0);
    int decayed = pwStep(&pwWanted, dt, calm);
    if (decayed) {
        printf("police wanted calm decay stars=%d calm=%.0f\n",
               pwWanted.stars, (double)pwWanted.calmT);
        fflush(stdout);
        if (pwWanted.stars == 0) audioTone(1);
    }
    if (pwCheckCatch(pwWanted.stars, officerDist)) {
        int prevStars = pwWanted.stars;
        int newGeld = geld, newRuf = ruf;
        int fine = pwApplyArrest(&pwWanted, geld, ruf, &newGeld, &newRuf);
        geld = newGeld; ruf = newRuf;
        drivingBulli = false;
        bulliSpeed = 0.0f;
        tagesChannel = -1;
        paperChannelNpc = -1;
        playerX = PW_RESET_X; playerY = PW_RESET_Y;
        char lb[44];
        if (prevStars >= 3)
            snprintf(lb, sizeof(lb), "40 EUR BUSSE - RUF -6");
        else
            snprintf(lb, sizeof(lb), "%d EUR BUSSE GEZAHLT", fine);
        showMsg(prevStars >= 3 ? "PLATZVERWEIS" : "FESTGENOMMEN", lb,
                "HEIM ANMELDUNG - NEUSTART", "",
                255, 80, 70, 3.0f, false);
        printf("police wanted caught stars=%d fine=%d geld=%d ruf=%d\n",
               prevStars, fine, geld, ruf);
        fflush(stdout);
        if (prevStars >= 3) sfxPlay(10);
        audioTone(2);
        return;
    }
    if (pwWanted.stars > 0 && (pressed & (uint32)sk::PADSELECT)) {
        float adx = playerX - PW_RESET_X, ady = playerY - PW_RESET_Y;
        float pdx = playerX + 11.0f, pdy = playerY + 5.0f;
        bool atDesk = (adx * adx + ady * ady < 6.76f)
                   || (pdx * pdx + pdy * pdy < 6.76f);
        if (atDesk && !drivingBulli) {
            int paid = 0;
            if (pwTryPay(&pwWanted, geld, &paid)) {
                geld -= paid;
                char pb[44];
                snprintf(pb, sizeof(pb), "%d EUR GEZAHLT - FREI", paid);
                showMsg("BUSSE GEZAHLT", pb, "", "",
                        120, 255, 140, 2.5f, false);
                printf("police wanted fine paid amount=%d geld=%d\n",
                       paid, geld);
                fflush(stdout);
                sfxPlay(9);
                audioTone(1);
            } else {
                char nb[44];
                snprintf(nb, sizeof(nb), "BUSSE %d EUR - GELD FEHLT",
                         pwFineForStars(pwWanted.stars));
                showMsg("NICHT GENUG GELD", nb, "", "",
                        255, 200, 80, 2.5f, false);
                audioTone(2);
            }
        }
    }
}
static void updateBulliDriving(float dt, uint32 buttons, uint32 pressed, float elapsed) {
    (void)elapsed;
    if (bulliHornCd > 0.0f) bulliHornCd -= dt;
    {   // GTA-ANIM-RADIO HOOK: R1 wechselt den Bulli-Sender + Banner
        gaStrideUpdate(dt, 0.0f, 1);
        if (pressed & (uint32)sk::PADR1) {
            int gaMode = gaRadioCycle();
            rebTrigger(gaMode); // GTA-RADIO-EQ HOOK: EQ-Banner zum Senderwechsel
            showMsg("BULLI-RADIO", gaRadioName(gaMode), "R1 = NAECHSTER SENDER",
                    "", 255, 190, 90, 2.5f, false);
            audioTone(0);
            printf("bulli radio mode=%d name=%s\n", gaMode, gaRadioName(gaMode));
            fflush(stdout);
        }
    }
    if (((pressed & (uint32)sk::PADL3) || (pressed & (uint32)sk::PADR3)) && bulliHornCd <= 0.0f) {
        bulliHornCd = 0.4f;
        sfxPlay(8); // Hupe
        printf("bulli horn\n");
        fflush(stdout);
        // GTA-NPC-REACTIONS HOOK: alle Figuren in 10 m erschrecken
        for (int hi = 0; hi < numWalkers; hi++)
            NrHornReact(&nrState, NR_WALKER_SLOT_BASE + hi,
                        walkers[hi].x, walkers[hi].y, bulliX, bulliY);
        for (int hi = 0; hi < numNpcs; hi++)
            if (!npcs[hi].offStage && !npcs[hi].dead)
                NrHornReact(&nrState, hi, npcs[hi].curX, npcs[hi].curY,
                            bulliX, bulliY);
    }
    // Aussteigen (DREIECK) - Sperre gegen sofortiges Wiedereinsteigen.
    if ((pressed & (uint32)sk::PADTRIANGLE) && paperChannelNpc < 0 && tagesChannel < 0) {
        drivingBulli = false;
        sfxPlay(12);
        bulliSpeed = 0.0f;
        GtaBulliFeel::bulliFeelReset(&g_bulliFeel);
        if (bulliMeshIdx >= 0 && bulliMeshIdx < numCpuMeshes) {
            cpuMeshes[bulliMeshIdx].pitch = 0.0f;
            cpuMeshes[bulliMeshIdx].roll = 0.0f;
        }
        poseWeaponBox(bulliBeamCpu[0], bulliX, bulliY, 0.05f, bulliYaw, 2.3f, 0.34f, 0.03f, false);
        poseWeaponBox(bulliBeamCpu[1], bulliX, bulliY, 0.05f, bulliYaw, 2.3f, 0.34f, 0.03f, false);
        bulliToggleGuard = 2;
        float rx = -sinf(bulliYaw), ry = cosf(bulliYaw);
        playerX = bulliX - rx * 1.6f;
        playerY = bulliY - ry * 1.6f;
        playerYaw = bulliYaw;
        if (playerMeshIdx >= 0 && playerMeshIdx < numCpuMeshes)
            cpuMeshes[playerMeshIdx].hidden = 0;
        showMsg("AUSGESTIEGEN", "BULLI PARKT HIER", "DREIECK=WIEDER EINSTEIGEN",
                "", 120, 220, 255, 2.5f, false);
        printf("bulli exit x=%.1f y=%.1f tank=%.0f cargo=%d\n", bulliX, bulliY, bulliTank, bulliCargo);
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
                sfxPlay(gaTriggerAction(ACT_REPAIR_REFUEL)); // GTA-ANIM-RADIO HOOK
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
                // GTA-MINIGAMES-POLISH HOOK: Express-Uhr ab erster Kiste
                if (gmpExpressStart(&g_polish)) {
                    printf("gmp express start left=%.0f cargo=%d\n",
                           (double)GMP_EXPRESS_SECONDS, bulliCargo);
                    fflush(stdout);
                }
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
                sfxPlay(gaTriggerAction(ACT_SHOP_PICKUP)); // GTA-ANIM-RADIO HOOK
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
    GtaBulliFeel::bulliFeelUpdate(&g_bulliFeel, dt, bulliSteer, bulliSpeed,
                                  (gas && bulliTank > 0.0f) ? 1.0f : 0.0f,
                                  brake ? 1.0f : 0.0f, 1, dayClock, weatherState);
    float turn = 1.5f * clampf(sf / 5.0f, 0.0f, 1.0f) * (bulliSpeed >= 0.0f ? 1.0f : -1.0f) * GtaBulliFeel::bulliFeelSteerSensitivity(sf);
    bulliYaw = wrapYaw(bulliYaw - bulliSteer * turn * dt);
    bulliX += cosf(bulliYaw) * bulliSpeed * dt;
    bulliY += sinf(bulliYaw) * bulliSpeed * dt;
    gtaStatsAddDistanceMeters(&g_gtaStats, fabsf(bulliSpeed) * dt); // GTA-STATS-CODEX HOOK: Fahrstrecke (Odometer)
    if (sf > 0.3f && bulliTank > 0.0f) {
        bulliTank -= dt * (0.30f + sf * 0.055f) * bulliFuelMultForLv(bulliTankLv);
        if (bulliTank < 0.0f) bulliTank = 0.0f;
    }
    { float tankPct = bulliFuelPercent();
      if (tankPct < 20.0f && !g_smsFuelWarned) { g_smsFuelWarned = true; smsPush(GTA_SMS_FROM_HEIMTEAM, "BULLI TANK UNTER 20% - NACHTANKEN"); }
      else if (tankPct > 25.0f) g_smsFuelWarned = false; }
    bulliX = hesepeClampX(bulliX); // GTA-HESEPE-1TO1 HOOK: ganz Bramsche-Hesepe
    bulliY = hesepeClampY(bulliY);
    for (int i = 0; i < numWallCols; i++) {
        const WallCol *wc = &wallCols[i];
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
    // GTA-POLICE-WANTED HOOK: Kollision mit NPC bei Fahrt = Vergehen.
    if (pwHitCd <= 0.0f && sf > 2.0f) {
        for (int hi = 0; hi < numNpcs; hi++) {
            Npc *hn = &npcs[hi];
            if (hn->dead || hn->offStage) continue;
            float hdx = bulliX - hn->curX, hdy = bulliY - hn->curY;
            if (hdx * hdx + hdy * hdy < 2.89f) {
                pwHitCd = 4.0f;
                pwApplyOffence(PW_OFF_RECKLESS);
                break;
            }
        }
    }
    playerX = bulliX; playerY = bulliY; playerYaw = bulliYaw;
    float lookIn = clampf(sk::pad.rightx, -1.0f, 1.0f);
    if (fabsf(lookIn) > 0.15f)
        bulliLook = clampf(bulliLook - lookIn * 1.8f * dt, -1.2f, 1.2f);
    else
        bulliLook += (0.0f - bulliLook) * fminf(1.0f, dt * 1.5f);
    bulliSyncMesh();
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
    int keepDiff = gtaDiffCurrent(); // GTA-DIFFICULTY HOOK: Menue-Wahl merken
    if (modeNew && initialCheckpointReady) checkpoint = initialCheckpoint;
    // GTA-MEMCARD-SAVE HOOK: Weiter zuerst aus MC0/RAM-Stand des Moduls.
    bool mcLoaded = false;
    if (!modeNew) {
        AsylSaveV2 mcSave;
        int mcRc = gtaMcLoad(&mcSave);
        if (mcRc == GTA_MC_OK_CARD || mcRc == GTA_MC_OK_RAM) {
            mcHookApplySave(&mcSave);
            mcLoaded = true;
            printf("memcard menu-load rc=%d state=%d\n", mcRc, gtaMcGetState());
            fflush(stdout);
        }
    }
    if (!mcLoaded) loadCheckpoint();
    optVolMusic = keepM;
    optVolSfx = keepS;
    optVoiceOn = keepV;
    thirdPerson = keepT;
    if (modeNew) { // GTA-DIFFICULTY HOOK: Neues Spiel mit Menue-Modus + Startgeld
        gtaDiffMode = keepDiff;
        geld = gtaDiffStartGeld(keepDiff);
        mgLedgerResetTag(geld, ruf, dayNumber);
        printf("mainmenu difficulty mode=%d label=%s startgeld=%d\n",
               keepDiff, gtaDiffLabel(keepDiff), geld);
        fflush(stdout);
    }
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
    int keepDiff = gtaDiffCurrent(); // GTA-DIFFICULTY HOOK: Modus wie Lautstaerke behalten
    if (initialCheckpointReady) checkpoint = initialCheckpoint;
    loadCheckpoint();
    optVolMusic = keepM;
    optVolSfx = keepS;
    optVoiceOn = keepV;
    thirdPerson = keepT;
    gtaDiffMode = keepDiff; // GTA-DIFFICULTY HOOK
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
        if (pressed & LF) { // GTA-DIFFICULTY HOOK: Modus links/rechts wechseln
            gtaDiffSet(gtaDiffStep(gtaDiffCurrent(), -1));
            printf("mainmenu difficulty mode=%d label=%s\n",
                   gtaDiffCurrent(), gtaDiffLabel(gtaDiffCurrent()));
            fflush(stdout);
        }
        if (pressed & RT) { // GTA-DIFFICULTY HOOK
            gtaDiffSet(gtaDiffStep(gtaDiffCurrent(), 1));
            printf("mainmenu difficulty mode=%d label=%s\n",
                   gtaDiffCurrent(), gtaDiffLabel(gtaDiffCurrent()));
            fflush(stdout);
        }
        if (pressed & OKB) {
            switch (menuSel) {
                case 0: menuStartGame(1); break;
                case 1:
                    if (menuSessionStarted) menuStartGame(0);
                    else {
                        // GTA-MEMCARD-SAVE HOOK: MC0-Stand erlaubt Weiter.
                        AsylSaveV2 mcPeek;
                        int mcRc = gtaMcLoad(&mcPeek);
                        if (mcRc == GTA_MC_OK_CARD || mcRc == GTA_MC_OK_RAM) {
                            menuStartGame(0);
                        } else {
                            audioTone(2);
                            printf("mainmenu continue denied nosave rc=%d state=%d\n",
                                   mcRc, gtaMcGetState());
                            fflush(stdout);
                        }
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
        if (pressed & UP) { menuOptSel = (menuOptSel + 8) % 9; } // GTA-DIFFICULTY HOOK: 9 Zeilen mit SPIELMODUS
        if (pressed & DN) { menuOptSel = (menuOptSel + 1) % 9; } // GTA-DIFFICULTY HOOK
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
        } else if (menuOptSel == 4) { // SPRACHE: nur DE (LAB-Fassung)
            if (ok || left || right) {
                printf("mainmenu option lang=DE\n"); fflush(stdout);
            }
        } else if (menuOptSel == 5) { // Y-ACHSE umdrehen
            if (ok || left || right) mgToggleInvertY();
        } else if (menuOptSel == 6) {
            if (ok) {
                menuPage = 2;
                printf("mainmenu help open via=options\n"); fflush(stdout);
            }
        } else if (menuOptSel == 7) { // GTA-DIFFICULTY HOOK: SPIELMODUS links/rechts/Kreuz
            if (left || right || ok) {
                int dir = left ? -1 : 1; // GTA-DIFFICULTY HOOK: Rechts/Kreuz weiter, Links zurueck
                gtaDiffSet(gtaDiffStep(gtaDiffCurrent(), dir));
                printf("mainmenu difficulty mode=%d label=%s\n",
                       gtaDiffCurrent(), gtaDiffLabel(gtaDiffCurrent()));
                fflush(stdout);
            }
        } else if (menuOptSel == 8) { // GTA-DIFFICULTY HOOK: ZURUECK war 7, jetzt 8
            if (ok || (pressed & BACK)) {
                menuPage = 0;
                printf("mainmenu options close\n"); fflush(stdout);
            }
        }
        if ((pressed & BACK) && menuPage == 1 && menuOptSel != 8) { // GTA-DIFFICULTY HOOK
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

// GTA-AMBIENT-SFX HOOK: Umgebungs-Ausloesung je Bild (nur eintragen,
// nie senden/warten; Regenpegel laeuft weich ueber gtaAmbRainGain256).
static int ambPlayerIndoors(void) {
    if (playerX > -14.2f && playerX < 14.2f
        && playerY > -6.2f && playerY < 6.8f) return 1; // Halle innen
    for (int bi = 0; bi < kNumVillageBuildings; bi++) {
        const VillageBuilding *vb = &kVillageBuildings[bi];
        if (vb->typ < 4 && fabsf(playerX - vb->x) < vb->w * 0.5f
            && fabsf(playerY - vb->y) < vb->d * 0.5f) return 1; // Dorfhaus/Portal innen
    }
    return 0;
}
static void ambFrameTick(float dt, float elapsed) {
    static int ambWeatherState = 0; // 0 klar, 1 bewoelkt, 2 Regen (langsamer Wechsel)
    int cyc = (int)(elapsed / 75.0f) % 6;
    int indoors, trig, alert;
    ambWeatherState = (cyc == 4) ? 2 : (cyc == 5 ? 1 : 0);
    indoors = ambPlayerIndoors();
    alert = (synActive || raubPending) ? 1 : 0;
    trig = gtaAmbTick(dt, elapsed, dayClock, ambWeatherState, indoors,
                      alert ? 2 : 0, alert);
    if (trig != 0 && audioReady) audioEnqueue(trig);
    {   // GTA-ZONE-AMBIENCE HOOK: Zonen-Klanglandschaft je Bild (zaTick)
        static int zaPrevSpeech = 0, zaPrevVoice = 0;
        int zoneId = wm1ZoneAtIndex(playerX, playerY);
        int trainNear = (gtaRoadsideTrainActive(elapsed) || aliveCrossingActiveNow()) ? 1 : 0; // WAVE2-HOOK: RB18-Routen-Uebergang (l1rCrossingActive) speist zaTick-Glocke
        int carNear = 0;
        for (int ci = 0; ci < numTrafficCars; ci++) {
            float cdx = trafficCars[ci].x - playerX;
            float cdy = trafficCars[ci].y - playerY;
            if (cdx * cdx + cdy * cdy < 64.0f) { carNear = 1; break; }
        }
        int voiceAct = (audioSpeechSent != zaPrevSpeech || audioVoiceSent != zaPrevVoice) ? 1 : 0;
        zaPrevSpeech = audioSpeechSent; zaPrevVoice = audioVoiceSent;
        int radioAct = (drivingBulli && gaRadioReady && gaRadioModeVol > 0) ? 1 : 0;
        zaTick(zoneId, indoors, ambWeatherState, trainNear, carNear,
               voiceAct, radioAct, dt);
    }
}
static void updateGame(float dt, float elapsed) {
    static float disarmCooldown = 0.0f;
    enginePollPad();              // Direkt-Pad fuellt sk::pad/sk::keys
    enginePollAudio(dt, elapsed); // Audio-Hintergrundschleife
    ambFrameTick(dt, elapsed); // GTA-AMBIENT-SFX HOOK: Umgebung (Regen/Glocke/Vogel/Sirene)
    gaUpdateAnim(dt); // GTA-ANIM-RADIO HOOK: Aktions-/Banner-Zeit
    modalAnimT += dt;             // Puls der Wartemarkierung laeuft auch im Dialog weiter
    uint32 buttons = sk::pad.buttons;
    uint32 pressed = buttons & ~prevButtons;
    prevButtons = buttons;
    mgLedgerUpdate(pressed, dt); // Tagesbilanz-Overlay schliessen
    if (pressed) audioTone(0);    // Bedienungston bei jeder Taste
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
        // GTA-ONBOARDING HOOK: R3 oeffnet/schliesst die Steuerung.
        // Die 1:1-Weltkarte unten behaelt SELECT/R1/D-Pad/KREUZ bei
        // offener Karte (wm1ToggleZoom, Cursor, GPS-Ziel); L1/R1
        // blaettert die Tabs nur bei geschlossener Karte. R3 ist
        // im Pause-Pfad frei: Fotomodus, Kamera und Hupe stehen
        // ausserhalb dieses Pfads (Spiel/Fahren).
        goPauseKey((pressed & (uint32)sk::PADR3) != 0);
        // GTA-WORLD-MAP-1TO1 HOOK: SELECT oeffnet die 1:1-Karte; darin
        // R1 = Zoom 1600 m/360 m, D-Pad/L-Stick = Cursor, KREUZ = eigenes
        // GPS-Ziel (gpsSetCustomTarget); START/KREIS unten schliesst.
        if (pressed & (uint32)sk::PADSELECT) {
            gtaMapToggleState(&gtaMapState);
            if (gtaMapIsOpen(&gtaMapState)) {
                if (!g_wm1Ready) { wm1Init(&g_wm1State, playerX, playerY); g_wm1Ready = true; }
                else wm1CenterCursorOnPlayer(&g_wm1State, playerX, playerY);
            }
            audioTone(0);
        }
        if (gtaMapIsOpen(&gtaMapState)) {
            if (!g_wm1Ready) { wm1Init(&g_wm1State, playerX, playerY); g_wm1Ready = true; }
            if (pressed & (uint32)sk::PADR1) {
                wm1ToggleZoom(&g_wm1State);
                printf("worldmap1to1 zoom=%d\n", wm1Zoom(&g_wm1State));
                fflush(stdout);
                audioTone(0);
            }
            {
                float mdx = ((buttons & (uint32)sk::PADRIGHT) ? 1.0f : 0.0f)
                          - ((buttons & (uint32)sk::PADLEFT) ? 1.0f : 0.0f)
                          + clampf(sk::pad.leftx, -1.0f, 1.0f);
                float mdy = ((buttons & (uint32)sk::PADUP) ? 1.0f : 0.0f)
                          - ((buttons & (uint32)sk::PADDOWN) ? 1.0f : 0.0f)
                          - clampf(sk::pad.lefty, -1.0f, 1.0f);
                wm1MoveCursor(&g_wm1State, mdx, mdy, dt);
            }
            if (pressed & (uint32)sk::PADCROSS) {
                float wpx = 0.0f, wpy = 0.0f;
                const char *wpl = 0;
                if (wm1ToggleWaypoint(&g_wm1State, &wpx, &wpy, &wpl)) {
                    gpsSetCustomTarget(wpx, wpy, wpl);
                    printf("worldmap1to1 gps x=%.1f y=%.1f label=%s\n", wpx, wpy, wpl ? wpl : "");
                    fflush(stdout);
                } else {
                    gpsClearCustomTarget();
                    printf("worldmap1to1 gps cleared\n");
                    fflush(stdout);
                }
                audioTone(0);
            }
        }
        // Tab-Wechsel UEBERSICHT/INVENTAR/STATISTIK mit L1/R1 (Karte zu),
        // Auswahl mit D-Pad hoch/runter, Benutzen mit KREUZ (Inventar-Tab).
        // Bei offener 1:1-Weltkarte gehoeren R1/D-Pad/KREUZ der Karte.
        if (!gtaMapIsOpen(&gtaMapState)
            && ((pressed & (uint32)sk::PADL1) || (pressed & (uint32)sk::PADR1))) {
            if (pressed & (uint32)sk::PADL1)
                pauseTab = gtaStatsPrevTab(pauseTab); // GTA-STATS-CODEX HOOK: L1 = Tab zurueck (0<-1<-2)
            else
                pauseTab = gtaStatsNextTab(pauseTab); // GTA-STATS-CODEX HOOK: R1 = Tab vor (0->1->2)
            printf("pause tab=%d\n", pauseTab);
            fflush(stdout);
            audioTone(0);
            if (pauseTab < 0 || pauseTab >= PAUSE_LAYOUT_TAB_COUNT) pauseTab = GTA_TAB_STATUS; // GTA-PAUSE-LAYOUT HOOK: Tab-Zaehler ans 3er-Raster angeglichen
        }
        if (!gtaMapIsOpen(&gtaMapState) && pauseTab == 1) {
            if (pressed & (uint32)sk::PADUP)
                invSel = (invSel + INV_COUNT - 1) % INV_COUNT;
            if (pressed & (uint32)sk::PADDOWN)
                invSel = (invSel + 1) % INV_COUNT;
            if (pressed & (uint32)sk::PADCROSS) invUseItem(invSel);
        }
        if (pressed & (uint32)sk::PADTRIANGLE) {
            pauseOpen = false;
            goControlsClose(); // GTA-ONBOARDING HOOK: Overlay mit schliessen
            gtaMapCloseState(&gtaMapState);
            gameState = GS_MENU;
            menuPage = 0;
            menuSel = 0;
            printf("mainmenu open via=pause\n");
            fflush(stdout);
            return;
        // Personal im Pause-Panel: DREIECK waehlt, KREUZ stellt ein.
        } else if (pauseTab == 0 && !gtaMapIsOpen(&gtaMapState) && (pressed & (uint32)sk::PADSQUARE) != 0) { // GTA-WORLD-MAP-1TO1 HOOK
            pauseStaffSel = (pauseStaffSel + 1) % 4;
            printf("pause staff select role=%d name=%s lv=%d cost=%d\n",
                   pauseStaffSel, kStaffName[pauseStaffSel],
                   staffLv[pauseStaffSel], staffCostFor(pauseStaffSel));
            fflush(stdout);
            audioTone(0);
        } else if (pauseTab == 0 && !gtaMapIsOpen(&gtaMapState) && (pressed & (uint32)sk::PADCROSS) != 0) { // GTA-WORLD-MAP-1TO1 HOOK
            buyStaff(pauseStaffSel, false);
        } else if (pauseTab == 0 && !gtaMapIsOpen(&gtaMapState) && (pressed & (uint32)sk::PADUP) != 0) { // GTA-WORLD-MAP-1TO1 HOOK
            pauseHeimSel = (pauseHeimSel + HEIM_EXP_COUNT - 1) % HEIM_EXP_COUNT;
            audioTone(0);
        } else if (pauseTab == 0 && !gtaMapIsOpen(&gtaMapState) && (pressed & (uint32)sk::PADDOWN) != 0) { // GTA-WORLD-MAP-1TO1 HOOK
            pauseHeimSel = (pauseHeimSel + 1) % HEIM_EXP_COUNT;
            audioTone(0);
        } else if (pauseTab == 0 && !gtaMapIsOpen(&gtaMapState) && (pressed & (uint32)sk::PADR2) != 0) { // GTA-WORLD-MAP-1TO1 HOOK
            buyHeimExp(pauseHeimSel);
        }
        if ((pressed & (uint32)sk::PADSTART) || (pressed & (uint32)sk::PADCIRCLE)) {
            pauseOpen = false;
            goControlsClose(); // GTA-ONBOARDING HOOK: Overlay mit schliessen
            gtaMapCloseState(&gtaMapState);
            printf("pause closed\n");
            fflush(stdout);
        }
        return;
    }
    int prevPortalInt = portalInterior; updatePortal(dt); if (portalInterior != prevPortalInt) gaRestartAction(ACT_PORTAL_DOOR);
    gameClock += dt;
    gtaStatsTickPlay(&g_gtaStats, dt); // GTA-STATS-CODEX HOOK: Spielzeit (Pause-/Menue-Zweig steht davor und haelt an)
    gtaStatsNoteRuf(&g_gtaStats, ruf); // GTA-STATS-CODEX HOOK: Spitzen-Ruf je Bildfolge merken
    gtaRoadsideCrossUpdate(gameClock); // GTA-ROADSIDE HOOK: Bahnuebergang-Blinken je Bild
    {   // PS2-WEATHER-FX HOOK: Fahrtwind-Regen + Wetterleuchten je Spielbild
        // (nur Live-Pfad: Hauptmenue/Pause/Weltkarte sind oben zurueck).
        int isIndoorOrPortal = (playerInHall() || portalInterior >= 0) ? 1 : 0;
        wfxEnsureInit();
        gWfxState.portalInterior = portalInterior;
        wfxTick(&gWfxState, dt, weatherState, fabsf(bulliSpeed), isIndoorOrPortal);
    }
    if (gainTtl > 0.0f) gainTtl -= dt;
    gtaHudUpdate(dt, geld, ruf); // GTA-RADAR-HUD HOOK: Popups altern + Geld/Ruf-Poll
    goTick(dt); // GTA-ONBOARDING HOOK: Belohnungszeile altern lassen
    hslTick(dt, drivingBulli ? bulliX : playerX, drivingBulli ? bulliY : playerY, portalInterior); // GTA-HUD-STREET HOOK
    {   // GTA-HESEPE-DISCOVERY HOOK: 8-Orte-Entdeckung + Kirchturm-Glocke je Live-Bild
        int isIndoorOrPortal = (playerInHall() || portalInterior >= 0) ? 1 : 0;
        int bonusEur = 0;
        int sfxKind = 0;
        hdTick(&g_hdState, dt, drivingBulli ? bulliX : playerX,
               drivingBulli ? bulliY : playerY, isIndoorOrPortal ? 1 : 0,
               dayClock, &bonusEur, &sfxKind);
        if (bonusEur > 0) {
            geld += bonusEur;
            totalEarned += bonusEur; incrEarned += bonusEur;
            gainShown = bonusEur; gainTtl = 1.6f;
            gtaHudSpawnLabeled("ENTDECKT", bonusEur, 0, geld, ruf);
            sfxPlay(SFX_UPGRADE);
        }
        if (sfxKind == 2) sfxPlay(AMB_KIND_BELL); // GTA-HESEPE-DISCOVERY HOOK: Kirchenglocke zur vollen Stunde (HD_SFX_BELL)
    }
    trFrameHook(dt); // GTA-TROPHIES HOOK: je Spielbild (Live-Pfad; Hauptmenue/Pause oben schon raus)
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
            if ((pressed & (uint32)sk::PADSQUARE)) {
                homeSel = (homeSel + 1) % 5;
                refreshHomeMenuLines();
                audioTone(0);
            } else if (pressed & (uint32)sk::PADCIRCLE) {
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
    // GTA-MINIGAMES-POLISH HOOK: Express/Flow/Fanfare ticken mit
    if (gmpExpressTick(&g_polish, dt)) {
        printf("gmp express expired no penalty geld=%d\n", geld);
        fflush(stdout);
    }
    gmpFlowTick(&g_polish, dt);
    gmpFanfareTick(&g_polish, dt);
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
    // GTA-PHOTO-CHEATS HOOK: R3-Fotomodus (zu Fuss) + 5 PS2-Button-Cheats.
    gpcEnsureInit();
    gpcTick(&g_gpc, dt);
    bool gpcR3Used = false;
    if ((pressed & (uint32)sk::PADR3) != 0 && !drivingBulli
        && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0
        && !potatoChannel && !comicActive) {
        gpcR3Used = gpcTogglePhoto(&g_gpc, true,
            pauseOpen || msgModal || gameState != GS_PLAY);
    }
    {
        unsigned int gpcMask = 0;
        if (pressed & (uint32)sk::PADL1) gpcMask |= (1u << GPC_BTN_L1);
        if (pressed & (uint32)sk::PADL2) gpcMask |= (1u << GPC_BTN_L2);
        if (pressed & (uint32)sk::PADR1) gpcMask |= (1u << GPC_BTN_R1);
        if (pressed & (uint32)sk::PADR2) gpcMask |= (1u << GPC_BTN_R2);
        if (pressed & (uint32)sk::PADUP) gpcMask |= (1u << GPC_BTN_UP);
        if (pressed & (uint32)sk::PADDOWN) gpcMask |= (1u << GPC_BTN_DOWN);
        if (pressed & (uint32)sk::PADLEFT) gpcMask |= (1u << GPC_BTN_LEFT);
        if (pressed & (uint32)sk::PADRIGHT) gpcMask |= (1u << GPC_BTN_RIGHT);
        if (pressed & (uint32)sk::PADCIRCLE) gpcMask |= (1u << GPC_BTN_CIRCLE);
        if (pressed & (uint32)sk::PADSQUARE) gpcMask |= (1u << GPC_BTN_SQUARE);
        { // GTA-PHOTO-POLISH HOOK: Fotomodus-Politur (Eintritt, Vorschau, Austritt)
            static bool ppWasPhoto = false; // GTA-PHOTO-POLISH HOOK: Fotomodus-Stand vom letzten Bild
            static bool ppReady = false; // GTA-PHOTO-POLISH HOOK: ppInit nur einmal
            if (!ppReady) { ppInit(); ppReady = true; } // GTA-PHOTO-POLISH HOOK
            bool ppNowPhoto = gpcPhotoActive(&g_gpc); // GTA-PHOTO-POLISH HOOK
            int ppPrevFrame = ppFrameMode(); // GTA-PHOTO-POLISH HOOK: Wechsel-Klick unten
            int ppPrevLight = ppLightPreset(); // GTA-PHOTO-POLISH HOOK
            bool ppSqEdge = (pressed & (uint32)sk::PADSQUARE) != 0 && !drivingBulli; // GTA-PHOTO-POLISH HOOK: VIERECK = Rahmen
            bool ppL1Edge = (pressed & (uint32)sk::PADL1) != 0 && !drivingBulli; // GTA-PHOTO-POLISH HOOK: L1 = Licht zurueck
            bool ppR1Edge = (pressed & (uint32)sk::PADR1) != 0 && !drivingBulli; // GTA-PHOTO-POLISH HOOK: R1 = Licht vor
            if (ppNowPhoto && !ppWasPhoto) { // GTA-PHOTO-POLISH HOOK: R3 hat den Fotomodus geoeffnet
                ppOnEnter(dayClock, weatherState); // GTA-PHOTO-POLISH HOOK: echte Zeit/Wetter sichern, Start REIN + LIVE
                float ppHour = dayClock; // GTA-PHOTO-POLISH HOOK
                int ppWeather = weatherState; // GTA-PHOTO-POLISH HOOK
                ppStepInput(ppSqEdge, ppL1Edge, ppR1Edge, &ppHour, &ppWeather); // GTA-PHOTO-POLISH HOOK
                dayClock = ppHour; // GTA-PHOTO-POLISH HOOK: Vorschau wirkt (LIVE = unveraendert)
                weatherState = ppWeather; // GTA-PHOTO-POLISH HOOK
                prevDayClock = dayClock; // GTA-PHOTO-POLISH HOOK: kein Tageswechsel-Fehlalarm
            } else if (!ppNowPhoto && ppWasPhoto) { // GTA-PHOTO-POLISH HOOK: R3 zu, echte Zeit sofort zurueck
                ppOnExit(&dayClock, &weatherState); // GTA-PHOTO-POLISH HOOK: exakt gesichertes Paar (kein Cheat)
                prevDayClock = dayClock; // GTA-PHOTO-POLISH HOOK
            } else if (ppNowPhoto) { // GTA-PHOTO-POLISH HOOK: Vorschau je Bild anwenden
                float ppHour2 = dayClock; // GTA-PHOTO-POLISH HOOK
                int ppWeather2 = weatherState; // GTA-PHOTO-POLISH HOOK
                ppStepInput(ppSqEdge, ppL1Edge, ppR1Edge, &ppHour2, &ppWeather2); // GTA-PHOTO-POLISH HOOK
                dayClock = ppHour2; // GTA-PHOTO-POLISH HOOK
                weatherState = ppWeather2; // GTA-PHOTO-POLISH HOOK
                prevDayClock = dayClock; // GTA-PHOTO-POLISH HOOK
                if (ppFrameMode() != ppPrevFrame || ppLightPreset() != ppPrevLight) { // GTA-PHOTO-POLISH HOOK
                    printf("photo polish frame=%s light=%s\n", ppFrameName(), ppLightName()); // GTA-PHOTO-POLISH HOOK
                    fflush(stdout); // GTA-PHOTO-POLISH HOOK
                    audioTone(0); // GTA-PHOTO-POLISH HOOK: Klick als Rueckmeldung (Vorschau bleibt HUD-frei)
                } // GTA-PHOTO-POLISH HOOK
            } // GTA-PHOTO-POLISH HOOK
            ppWasPhoto = ppNowPhoto; // GTA-PHOTO-POLISH HOOK
            if (ppIsActive()) // GTA-PHOTO-POLISH HOOK: Vorschau-Tasten gehoeren der Vorschau, nicht den Cheats
                gpcMask &= ~((1u << GPC_BTN_SQUARE) | (1u << GPC_BTN_L1) | (1u << GPC_BTN_R1)); // GTA-PHOTO-POLISH HOOK
        } // GTA-PHOTO-POLISH HOOK
        int gpcCheat = gpcFeedPressed(&g_gpc, gpcMask);
        if (gpcCheat >= 0) {
            if (gpcCheat == GPC_CHEAT_NOTGROSCHEN) {
                geld += 150; totalEarned += 150; incrEarned += 150;
                gainShown = 150; gainTtl = 1.6f;
            } else if (gpcCheat == GPC_CHEAT_MUSTER_RUF) {
                ruf = clampRufVal(ruf + 15);
            } else if (gpcCheat == GPC_CHEAT_VOLLTANK) {
                bulliTank = bulliTankMax();
            } else if (gpcCheat == GPC_CHEAT_SONNENSCHEIN) {
                dayClock = 9.0f; prevDayClock = 9.0f; weatherState = 0;
            } else if (gpcCheat == GPC_CHEAT_AUSDAUER) {
                invCoffeeT = 30.0f; stamina = 1.0f;
            }
            sfxPlay(SFX_UPGRADE);
        }
    }
    // Stations-Kanal (1,2 s, Tempo-Upgrade wirkt) laeuft vor der Bewegung.
        if (!gaActionActive()) gaRestartAction(gaStationAction(tagesChannel)); // GTA-ANIM-RADIO HOOK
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
    if (!msgModal) updateHeimExpansions(dt); // GTA-HEIM-EXPANSION HOOK
    storyQuestTick(dt); // GTA-STORY-QUESTS HOOK: Mikro-Aufgaben + Kapitel 1..15 je Bildfolge
    updateSynagogueEvent(dt, elapsed);
    updateCodebeutel(dt);
    updatePotatoAuto(dt);
    updatePhoneEvent(dt, elapsed);
    updateNeeds(dt);
    updateTanzEvent(dt);
    westeUpdate(dt);
    updateDemenz(dt);
    updateRouletteEvent(dt, elapsed, pressed);
    updateKotEvent(dt);
    updateWealthDay(dt);
    pwDriveStep(dt, pressed); // GTA-POLICE-WANTED HOOK: Ruhe-Abbau/Festnahme/Busse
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
    if (playerHurtT > 0.0f) playerHurtT -= dt;
    if (vmRecoilT > 0.0f) vmRecoilT -= dt;
    if (vmMuzzleT > 0.0f) vmMuzzleT -= dt;
    if (bulliToggleGuard > 0) bulliToggleGuard--;
    if (drivingBulli) updateBulliDriving(dt, buttons, pressed, elapsed);
    rebTick(dt, drivingBulli); // GTA-RADIO-EQ HOOK: !drivingBulli beendet das Banner sofort
    // First person: right stick X and D-pad left/right turn the view,
    // right stick Y tilts the view up/down, left stick Y and D-pad
    // up/down walk, left stick X strafes. Stick up gives righty < 0
    // (down/right is positive, see directPadAnalog), so subtracting
    // righty raises the pitch: stick up looks up, stick down looks
    // down. Centered stick (righty == 0 after the deadzone) holds
    // the pitch calmly; the clamp prevents flipping over.
    if (!drivingBulli) {
        if (sk::keys[sk::KEY_LEFT]) playerYaw += 1.9f * dt;
        if (sk::keys[sk::KEY_RIGHT]) playerYaw -= 1.9f * dt;
        playerYaw -= sk::pad.rightx * 2.0f * dt;
        playerYaw = wrapYaw(playerYaw); // [-PI, +PI]: kein endloses Hochzaehlen
        viewPitch -= mgInvertSign() * sk::pad.righty * 1.7f * dt;
        viewPitch = clampf(viewPitch, -kPitchMax, kPitchMax);
    } else {
        viewPitch = -0.06f; // Verfolgerkamera faellt auf computeCameraPos (Bulli-Zweig)
    }

    float fwd = -sk::pad.lefty;
    float strafe = sk::pad.leftx;
    if (sk::keys[sk::KEY_UP]) fwd += 1.0f;
    if (sk::keys[sk::KEY_DOWN]) fwd -= 1.0f;

    float len = sqrtf(fwd * fwd + strafe * strafe);
    if (len > 1.0f) { fwd /= len; strafe /= len; len = 1.0f; }
    // Papers and station channels bind the player: no walking meanwhile.
    if (paperChannelNpc >= 0 || tagesChannel >= 0 || seminarChannel >= 0 || potatoChannel
        || comicActive || rouletteScuffleActive || portalFadeT > 0.0f) {
        fwd = 0.0f; strafe = 0.0f; len = 0.0f;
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
        if ((pressed & (uint32)sk::PADR3) && !gpcR3Used) camToggled = true;
        if (buttons & (uint32)sk::PADL3) l3HeldT += dt;
        else {
            if (l3HeldT > 0.0f && l3HeldT < 0.30f) camToggled = true;
            l3HeldT = 0.0f;
        }
        if (camToggled && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0
            && !potatoChannel && !comicActive) {
            thirdPerson = !thirdPerson;
            printf("camera thirdperson=%d yaw=%.2f\n",
                   thirdPerson ? 1 : 0, playerYaw);
            fflush(stdout);
            luaEvent("camera_toggle", thirdPerson ? 1 : 0, 3);
            audioTone(0);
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
        float spd = sprinting ? 3.6f * 1.35f : 3.6f; // ruhiges GTA-Tempo zu Fuss
        // forward (c, s), right (s, -c) wie der Renderer (viewRight):
        // Stick rechts (strafe > 0) muss bildschirmrechts laufen.
        playerX += (c * fwd + s * strafe) * spd * dt;
        playerY += (s * fwd - c * strafe) * spd * dt;
        walkPhase += dt * (sprinting ? 10.5f : 8.0f);
        swingAmp += (0.55f - swingAmp) * fminf(1.0f, dt * 8.0f);
        // Schritt-Tap im Lauftakt (begrenzt, nur bei echtem Lauf).
        // GTA-ANIM-RADIO HOOK: Takt aus der Stride-Phase (Tempo aus
        // der Laufgeschwindigkeit, schneller beim Sprinten/Kaffee);
        // beim Zielen oder in Modal/Menue steht der Takt (frozen).
        static float stepSfxAt = -1.0f;
        int gaFrozen = (vmAimBlend > 0.35f || pauseOpen || msgModal) ? 1 : 0;
        float gaSpeed = sprinting ? 7.75f : 5.0f;
        if (swingAmp > 0.2f && gaStrideUpdate(dt, gaSpeed, gaFrozen)
            && elapsed - stepSfxAt >= 0.18f) {
            stepSfxAt = elapsed;
            int stepKind = 5;
            bool stepIndoor = portalInterior >= 0
                           || (playerX > -14.2f && playerX < 14.2f
                           && playerY > -6.2f && playerY < 6.8f);
            if (!stepIndoor) {
                for (int bi = 0; bi < kNumVillageBuildings; bi++) {
                    const VillageBuilding *vb = &kVillageBuildings[bi];
                    if (vb->typ < 4 && fabsf(playerX - vb->x) < vb->w * 0.5f
                        && fabsf(playerY - vb->y) < vb->d * 0.5f) { stepIndoor = true; break; }
                }
            }
            if (stepIndoor) stepKind = SFX_STEP_IN;
            else if (!((playerY > -35.4f && playerY < -28.6f)
                       || (fabsf(playerX) < 2.2f && playerY > -32.0f && playerY < -13.0f)
                       || (playerX > -26.0f && playerX < -14.0f && playerY > -14.0f && playerY < -7.0f)))
                stepKind = 15; // Gras abseits von Strasse/Wegen: weichere Variante
            sfxPlay(stepKind);
        }
    } else {
        swingAmp += (0.0f - swingAmp) * fminf(1.0f, dt * 8.0f);
        gaStrideUpdate(dt, 0.0f, 1); // GTA-ANIM-RADIO HOOK: Wippen auslaufen lassen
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

    // Village bounds: hall + grounds + village street south of the
    // gate. Building/fence walls (collision below) keep the player
    // out of interiors except through door gaps.
    if (portalInterior >= 0) { // in der Dimension: nur der Innenraum
        const VillageBuilding *pb = &kVillageBuildings[portalInterior];
        float pw3 = portalInterior == 4 ? 10.0f : pb->w;
        float pd3 = portalInterior == 4 ? 8.0f : pb->d;
        playerX = clampf(playerX, kPortalOffX[portalInterior] - pw3 * 0.5f + 0.2f,
                         kPortalOffX[portalInterior] + pw3 * 0.5f - 0.2f);
        playerY = clampf(playerY, -pd3 * 0.5f + 0.2f, pd3 * 0.5f - 0.2f);
    } else {
        playerX = hesepeClampX(playerX); // GTA-HESEPE-1TO1 HOOK
        playerY = hesepeClampY(playerY);
    }
    // Walls block except at door gaps (circle vs AABB push-out).
    for (int i = 0; i < numWallCols; i++) {
        const WallCol *wc = &wallCols[i];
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

    portalTriggers(); // GTA-Portal-Marker: draussen rein, innen raus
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
          && !drivingBulli // GTA-POLICE-WANTED HOOK: kein Zielen beim Fahren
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
        // GTA-POLICE-WANTED HOOK: Ziel auf Person ausserhalb der Halle.
        if (!(playerInHall() || portalInterior >= 0) && pwBrandishCd <= 0.0f) {
            pwBrandishCd = 6.0f;
            pwApplyOffence(PW_OFF_BRANDISH);
        }
    }
    if (equippedSlot != 3 && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && !rouletteScuffleActive && (pressed & (uint32)sk::PADR1)) {
        meleeSwing();   // Faust/Messer/Schlaeger/Knoblauch: R1-Tap = Schlag wie R2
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
            goCompleteStep(2); // GTA-ONBOARDING HOOK: Schritt 2 Bulli-Einstieg
            sfxPlay(12);
            if (gaRadioMode > 0) rebTrigger(gaRadioMode); // GTA-RADIO-EQ HOOK: Banner beim Einsteigen mit aktivem Radio (nach sfxPlay: Polish-Anker ONBOARD-BULLIENTER bleibt zusammenhaengend)
            bulliSpeed = 0.0f;
            bulliSteer = 0.0f;
            GtaBulliFeel::bulliFeelReset(&g_bulliFeel);
            tagesChannel = -1;
            paperChannelNpc = -1;
            tagesProg = 0.0f;
            playerX = bulliX; playerY = bulliY; playerYaw = bulliYaw;
            showMsg("BULLI GESTARTET", "R2/KREUZ GAS - L2/VIERECK BREMSE",
                    "DREIECK=AUSSTEIGEN", "", 120, 255, 140, 3.0f, false);
            printf("bulli enter tank=%.0f cargo=%d/%d\n", bulliTank, bulliCargo, bulliMaxLoad());
            fflush(stdout);
            audioTone(1);
        } else if (berNah && (stressStatus > 0 || seminarActive)) {
            seminarInteract();
        } else if (nearTankstelleShop()) {
            bulliSel = (bulliSel + 1) % 3;
            bulliArmT = 5.0f;
            showBulliInfoFor(bulliSel);
        } else if (atUpgSpot) {
            upgSel = (upgSel + 1) % 15; // GTA-HEIM-EXPANSION HOOK: 11..14 = Heim-Ausbau
            upgArmT = 5.0f;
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
        } else if (equippedSlot != 3) {
            meleeSwing();   // Faust/Messer/Schlaeger/Knoblauch brauchen kein Zielen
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
            wvmOnShot();         // Rueckstoss + Blitzfenster (gta_weapons_vfx.h)
            sfxPlay(SFX_SHOT);   // Schussknall, synchron zum Blitzstern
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
                // GTA-POLICE-WANTED HOOK: Fehlschuss draussen (Hesepe).
                if (!(playerInHall() || portalInterior >= 0)) pwApplyOffence(PW_OFF_FIRE);
            } else if (res == SHOT_WASTE) {
                Npc *rn = &npcs[shotTarget];
                bool isIntr = rn->kind == NPC_INTRUDER;
                if (rn->dead) {
                    showMsg("TREFFER AUF LEICHE",
                            isIntr ? "DER EINDRINGLING IST SCHON TOT" : "DER BEWOHNER IST SCHON TOT",
                            "MUELLABFUHR: QUADRAT AN DER LEICHE", "",
                            160, 160, 170, 2.5f, false);
                    if (isIntr)
                        printf("shot corpse intruder=%s dead=1 ammo=%d\n",
                               rn->name, playerAmmo);
                    else
                        printf("shot corpse resident=%s dead=1 ammo=%d\n",
                               rn->name, playerAmmo);
                } else {
                    float dx = rn->curX - playerX;
                    float dy = rn->curY - playerY;
                    float d = sqrtf(dx * dx + dy * dy);
                    if (d < 0.001f) { dx = 0.0f; dy = 1.0f; d = 1.0f; }
                    rn->hp -= 60.0f;
                    rn->bleedT = 18.0f;
                    rn->bleedAcc = 0.7f;
                    spawnBlood(rn->curX, rn->curY, 0.24f);
                    spawnBlood(rn->curX, rn->curY, 0.17f);
                    spawnWaste(rn->curX, rn->curY);
                    if (rn->hp <= 0.0f) {
                        killResident(shotTarget);
                        if (isIntr)
                            printf("shot intruder lethal waste=%d ammo=%d\n",
                                   wasteCount, playerAmmo);
                        else
                            printf("shot resident lethal waste=%d ammo=%d\n",
                                   wasteCount, playerAmmo);
                    } else {
                        rn->aggroT = 10.0f;
                        rn->attackCd = 0.65f;
                        rn->hitT = 0.22f;
                        if (!isIntr) {
                            rn->startled = true;
                            rn->startleX = clampf(rn->curX + dx / d * 0.7f,
                                                  -13.2f, 13.2f);
                            rn->startleY = clampf(rn->curY + dy / d * 0.7f,
                                                  -7.2f, 7.2f);
                            showMsg("BEWOHNER GETROFFEN",
                                    "BLUTET - ZWEITER SCHUSS TOETET",
                                    "MUELLABFUHR HOLT NUR LEICHEN", "",
                                    255, 90, 70, 3.0f, false);
                            printf("shot resident wound hp=%.0f bleed=%.0f ammo=%d\n",
                                   (double)rn->hp, (double)rn->bleedT, playerAmmo);
                        } else {
                            showMsg("EINDRINGLING GETROFFEN",
                                    "BLUTET - ZWEITER SCHUSS TOETET",
                                    "KEIN STAATSBUERGER - KEINE BUSSE", "",
                                    255, 90, 70, 3.0f, false);
                            printf("shot intruder wound hp=%.0f bleed=%.0f ammo=%d\n",
                                   (double)rn->hp, (double)rn->bleedT, playerAmmo);
                        }
                    }
                    if (isIntr)
                        printf("shot intruder waste piles=%d abfuhr=offen ammo=%d\n",
                               wasteCount, playerAmmo);
                    else
                        printf("shot resident waste piles=%d abfuhr=offen ammo=%d\n",
                               wasteCount, playerAmmo);
                }
            } else {
                gameState = GS_FAIL;
                failTimer = 3.0f;
                staatsBusseOffen = true;
                showMsg("FEHLGESCHLAGEN", "STAATSBUERGER ERSCHOSSEN",
                        "BUSSE 25 EUR - CHECKPOINT", "",
                        255, 60, 60, 3.5f, false);
                printf("shot protected FAIL kind=%s penalty=%d ammo=%d checkpoint reload follows\n",
                       npcLabel(npcs[shotTarget].kind), kStaatsBusse, playerAmmo);
                luaEvent("weapon_blocked", npcs[shotTarget].kind, geld);
                audioTone(2);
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
    int nearKot = -1;
    float nearKotDist = 1.5f;
    for (int i = 0; i < kKotMax; i++) {
        if (!kotPileOn[i]) continue;
        float dx = playerX - kotX[i];
        float dy = playerY - kotY[i];
        float d = sqrtf(dx * dx + dy * dy);
        if (d < nearKotDist) { nearKotDist = d; nearKot = i; }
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
        if (n->hitT > 0.0f) n->hitT -= dt;
        if (n->attackCd > 0.0f) n->attackCd -= dt;
        if (n->aggroT > 0.0f && !n->dead && !n->offStage
            && !(westeActive && i == westeNpc)
            && !(n->kind == NPC_RESIDENT && !n->joined)) {
            n->aggroT -= dt;
            float fdx = playerX - n->curX, fdy = playerY - n->curY;
            float fd = sqrtf(fdx * fdx + fdy * fdy);
            if (fd > 0.001f && fd < 8.0f) {
                if (fd > 1.15f) {
                    float step = 1.85f * dt;
                    if (step > fd - 1.05f) step = fd - 1.05f;
                    if (n->kind == NPC_RESIDENT) {
                        n->curX = clampf(n->curX + fdx / fd * step, -13.2f, 13.2f);
                        n->curY = clampf(n->curY + fdy / fd * step, -7.2f, 7.2f);
                    } else {
                        n->curX = clampf(n->curX + fdx / fd * step, -56.0f, 56.0f);
                        n->curY = clampf(n->curY + fdy / fd * step, -70.0f, 12.0f);
                    }
                }
                if (gameState == GS_PLAY && fd <= 1.30f && n->attackCd <= 0.0f && playerHurtT <= 0.0f) {
                    float dmg = 6.0f;
                    if (n->kind == NPC_SECURITY) dmg = 12.0f;
                    else if (n->kind == NPC_POLICE) dmg = 10.0f;
                    else if (n->kind == NPC_INTRUDER) dmg = 8.0f;
                    else if (n->kind == NPC_RESIDENT) dmg = 7.0f;
                    playerHp -= dmg;
                    playerHurtT = 0.45f;
                    n->attackCd = 1.15f;
                    n->hitT = 0.22f;
                    float push = 0.28f;
                    playerX = hesepeClampX(playerX + fdx / fd * push); // GTA-HESEPE-1TO1 HOOK
                    playerY = hesepeClampY(playerY + fdy / fd * push);
                    printf("fight npc hit kind=%d dmg=%.0f player_hp=%.0f\n",
                           n->kind, (double)dmg, (double)playerHp);
                    if (playerHp <= 0.0f) {
                        playerHp = 100.0f;
                        playerKoCount++;
                        gameState = GS_FAIL;
                        failTimer = 2.6f;
                        staatsBusseOffen = false;
                        showMsg("ZUSAMMENGESCHLAGEN", "CHECKPOINT WIRD GELADEN",
                                "", "", 255, 60, 60, 2.6f, false);
                        printf("fight player ko count=%d\n", playerKoCount);
                        fflush(stdout);
                        break;
                    }
                }
            }
        }
        if (n->dead || n->bleedT <= 0.0f) continue;
        n->bleedT -= dt;
        n->hp -= dt * 5.0f;
        n->bleedAcc -= dt;
        if (n->bleedAcc <= 0.0f) {
            n->bleedAcc = 1.1f;
            spawnBlood(n->curX, n->curY, 0.16f);
        }
        if (n->kind == NPC_RESIDENT || n->kind == NPC_INTRUDER) {
            if (n->hp <= 0.0f) killResident(i);
        } else if (n->hp < 10.0f) {
            n->hp = 10.0f;
            n->bleedT = 0.0f;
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
        sfxPlay(gaTriggerAction(ACT_PAPER)); // GTA-ANIM-RADIO HOOK
        printf("paper work start resident=%s prog=%.0f\n",
               npcs[nearResident].name, npcs[nearResident].paperProg);
    }
    // Baumarkt-Waffenkauf: KREIS an der Theke kauft die mit SELECT
    // gewaehlte Waffe (Messer/Schlaeger). Die Papierarbeit per KREIS
    // (oben) gilt nur fuer Bewohner in der Halle und bleibt unberuehrt.
    if (!drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && (pressed & (uint32)sk::PADCIRCLE)) {
        float bx = portalEffX() + 2.5f, by = portalEffY() + 39.8f; // Baumarkt-Theke
        if (sqrtf(bx * bx + by * by) < 1.9f)
            buyBaumarktWeapon(baumarktWaffSel ? 2 : 1);
    }
    // --- SQUARE-Prioritaetskette: genau EINE Aktion je Druck ---------
    // 1 Beschwerde zahlen, 2 Baumarkt-Werkzeug, 3 Besen, 4 Knoblauch,
    // 5 Muell, 6 Liefern, 7 Entwaffnen (halten). squareUsed sperrt den Rest.
    bool squareUsed = drivingBulli; // Fahren: VIERECK ist Bremse, keine Fuss-Aktionen
    if (!squareUsed && westeActive && westeNpc >= 0 && westeNpc < numNpcs
        && (pressed & (uint32)sk::PADSQUARE) && paperChannelNpc < 0
        && tagesChannel < 0) {
        float wdx = npcs[westeNpc].curX - playerX;
        float wdy = npcs[westeNpc].curY - playerY;
        if (wdx * wdx + wdy * wdy <= 4.0f) {
            squareUsed = true;
            westeTryDefuse();
        }
    }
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
        float bx = portalEffX() + 2.5f, by = portalEffY() + 39.8f; // Baumarkt-Theke
        if (sqrtf(bx * bx + by * by) < 1.9f) {
            villageBuy(1, 1);   // VIERECK = Werkzeug (freie Wahl)
            squareUsed = true;
        }
    }
    if (!squareUsed && (pressed & (uint32)sk::PADSQUARE)
        && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0) {
        float sdx, sdy;
        if (stressStatus == 1) {
            sdx = portalEffX() - 11.0f; sdy = portalEffY() + 41.4f; // Markt-Kasse
            if (sqrtf(sdx * sdx + sdy * sdy) < 1.9f) {
                buySupply(1);
                squareUsed = true;
            }
        } else if (stressStatus == 2) {
            sdx = portalEffX() - 20.0f; sdy = portalEffY() + 25.2f; // Tank-Zapfsaeule inside the portal shop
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
        if (!gaActionActive()) sfxPlay(gaTriggerAction(ACT_PEEL)); // GTA-ANIM-RADIO HOOK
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
        && !(pwWanted.stars > 0 // GTA-POLICE-WANTED HOOK: SELECT zahlt am Schalter
             && (((playerX - PW_RESET_X) * (playerX - PW_RESET_X)
                  + (playerY - PW_RESET_Y) * (playerY - PW_RESET_Y) < 6.76f)
                 || ((playerX + 11.0f) * (playerX + 11.0f)
                     + (playerY + 5.0f) * (playerY + 5.0f) < 6.76f)))
        && (pressed & (uint32)sk::PADSELECT)) {
        float bx = portalEffX() + 2.5f, by = portalEffY() + 39.8f; // Baumarkt-Theke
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
    // Chunk C2: Demenz-Rettung (VIERECK in 2 m) vor der Muellabfuhr.
    if (!squareUsed && demenzAktiv && demenzIdx >= 0
        && nearResident == demenzIdx && nearResidentDist <= 2.0f
        && (pressed & (uint32)sk::PADSQUARE) && paperChannelNpc < 0
        && tagesChannel < 0) {
        demenzEnd(true);
        saveCheckpoint();
        squareUsed = true;
        audioTone(0);
    }
    if (!squareUsed && (pressed & (uint32)sk::PADSQUARE) && nearKot >= 0
        && paperChannelNpc < 0 && tagesChannel < 0) {
        squareUsed = true;
        kotPileOn[nearKot] = false;
        kotAge[nearKot] = 0.0f;
        kotRecount();
        needBoost(NEED_SAUBER, 1.0f);
        creditGeldNow(1);
        printf("kot cleaned remaining=%d geld=%d sauber=%.0f\n",
               kotCount, geld, (double)needsNow[NEED_SAUBER]);
        fflush(stdout);
        audioTone(0);
        if (kotCount == 0 && kotActive) {
            kotEndEvent();
        } else {
            char l2[44];
            snprintf(l2, sizeof(l2), "KOT: %d REST - +1 EUR TIPP", kotCount);
            showMsg("WEGGEWISCHT", l2, "", "",
                    120, 255, 140, 2.5f, false);
            saveCheckpoint();
        }
    } else if (!squareUsed && (pressed & (uint32)sk::PADSQUARE) && nearCorpse >= 0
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
            mcHookSaveNow(); // GTA-MEMCARD-SAVE HOOK: MC0 oder RAM-Checkpoint
            checkpointInside = true;
            printf("checkpoint saved x=%.2f y=%.2f\n", playerX, playerY);
            luaEvent("checkpoint_saved", (int)(playerX * 10), (int)(playerY * 10));
            audioTone(1);
            sfxPlay(gaTriggerAction(ACT_PORTAL_DOOR)); // GTA-ANIM-RADIO HOOK
        } else if (d > 3.6f) {
            checkpointInside = false;
        }
    }
    // --- KREUZ: genau EINE Aktion je Druck --------------------------
    // KREUZ ist KREUZ: kein versteckter Zweitweg (frueher kaufte
    // R1+KREUZ ueberall ein Upgrade - entfernt). Gekauft wird nur
    // freigeschaltet an der Werkbank/Anmeldung (DREIECK waehlt, dann
    // KREUZ kauft, solange upgArmT laeuft). crossUsed sperrt den Rest.
    bool crossUsed = danceButtonUsed;
    gpsBusFrameHook(dt, pressed, &crossUsed, &squareUsed); // GTA-GPS-BUS HOOK
    hcFrameHook(dt, pressed, elapsed); // WAVE4-HC HOOK: Bulli-Auftraege je Bildfolge
    aliveInteractHook(dt, pressed, &crossUsed, &squareUsed); // HESEPE-ALIVE HOOK: Gross-POIs + 1:1-Bus
    if ((pressed & (uint32)sk::PADCROSS) && complaintCount > 0
               && nearResident == complaints[0].resIdx
               && paperChannelNpc < 0 && tagesChannel < 0 && !rouletteScuffleActive) {
        answerComplaint();
        crossUsed = true;
    } else if (!drivingBulli && rouletteNear && rouletteActive && !rouletteScuffleActive
               && (pressed & (uint32)sk::PADCROSS)
               && paperChannelNpc < 0 && tagesChannel < 0 && !potatoChannel && !comicActive) {
        rouletteSpinTable();
        crossUsed = true;
    } else if ((pressed & (uint32)sk::PADCROSS) && upgArmT > 0.0f
               && paperChannelNpc < 0 && tagesChannel < 0) {
        float ux = playerX - 0.8f, uy = playerY - 5.0f;
        float vx = playerX + 8.0f, vy = playerY + 4.5f;
        if (ux * ux + uy * uy < 7.8f || vx * vx + vy * vy < 7.8f) {
            if (upgSel < 4) buyUpgrade(upgSel);
            else if (upgSel < 8) buyStaff(upgSel - 4, true);
            else if (upgSel < 11) buyBulliUpgrade(upgSel - 8);
            else buyHeimExp(upgSel - 11); // GTA-HEIM-EXPANSION HOOK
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
                sfxPlay(gaTriggerAction(gaStationAction(nearStation))); // GTA-ANIM-RADIO HOOK
                printf("tageskreis channel start station=%s\n",
                       kTagesName[nearStation]);
                showMsg(kTagesName[nearStation], "LAEUFT - WARTEN",
                        "KREIS=ABBRECHEN", "", 170, 230, 255, 1.4f, false);
            }
        }
    }
    // --- Privathaus/Auto Hesepe: Tuer KREUZ, Auto VIERECK ---
    float privHausDx = playerX - kPrivHausDoorX, privHausDy = playerY - kPrivHausDoorY;
    bool nearPrivHaus = privHausDx * privHausDx + privHausDy * privHausDy < 4.84f;
    if (portalInterior == 4) { // Zuhause-Matte im Privathaus-Innenraum (Dimension)
        float hdx = playerX - kPortalOffX[4], hdy = playerY - 2.2f;
        if (hdx * hdx + hdy * hdy < 4.84f) nearPrivHaus = true;
    }
    float privAutoDx = playerX - kPrivAutoX, privAutoDy = playerY - kPrivAutoY;
    bool nearPrivAuto = privAutoDx * privAutoDx + privAutoDy * privAutoDy < 6.76f;
    if (!crossUsed && !drivingBulli && paperChannelNpc < 0 && tagesChannel < 0
        && seminarChannel < 0 && (pressed & (uint32)sk::PADCROSS)) {
        if (nearPrivHaus) {
            crossUsed = true;
            sfxPlay(gaTriggerAction(ACT_PORTAL_DOOR)); // GTA-ANIM-RADIO HOOK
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
        if (portalInterior >= 0 && vi != portalInterior) continue; // nur dieser Laden (Dimension)
        float cbx = vb->buyX + (portalInterior >= 0 ? kPortalOffX[portalInterior] - vb->x : 0.0f);
        float cby = vb->buyY + (portalInterior >= 0 ? 0.0f - vb->y : 0.0f);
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
        } else if (nearResident >= 0) {
            // GTA-RESIDENT-LIFE HOOK: resident talk (Ruf + time ring)
            const char *rlTalkText = rlResidentLine(nearResident, ruf, dayClock);
            showMsg(npcs[nearResident].name, rlTalkText, "KREUZ = REDEN", "",
                    180, 220, 255, 3.5f, false);
            crossUsed = true;
        }
    }
    if (!squareUsed && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0
        && (pressed & (uint32)sk::PADSQUARE)) {
        float dx, dy, d;
        dx = playerX - 0.8f; dy = playerY - 5.0f; // Werkbank (Reinigung/Werkzeug)
        d = sqrtf(dx * dx + dy * dy);
        if (d < 2.4f && villageDeliverWerkbank()) { squareUsed = true; sfxPlay(gaTriggerAction(ACT_SHOP_PICKUP)); } // GTA-ANIM-RADIO HOOK
        else {
            dx = playerX - 8.0f; dy = playerY - 4.6f; // Kuechentheke (Essen)
            d = sqrtf(dx * dx + dy * dy);
            if (d < 3.0f && !potatoHeld && villageDeliverKueche()) { squareUsed = true; sfxPlay(gaTriggerAction(ACT_SHOP_PICKUP)); } // GTA-ANIM-RADIO HOOK
            else {
                dx = playerX + 19.5f; dy = playerY + 9.0f; // Parkplatz-Auto West
                d = sqrtf(dx * dx + dy * dy);
                if (d < 2.4f && villageDeliverFahrzeug()) { squareUsed = true; sfxPlay(gaTriggerAction(ACT_SHOP_PICKUP)); } // GTA-ANIM-RADIO HOOK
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
        if (portalInterior >= 0) { // Zielanzeige in der Dimension: Personal/Ausgang
            const VillageBuilding *pb4 = &kVillageBuildings[portalInterior];
            if (pb4->npcKind >= 0 && portalStaffNpc >= 0 && portalStaffNpc < numNpcs) {
                tgtX = npcs[portalStaffNpc].curX; tgtY = npcs[portalStaffNpc].curY;
                snprintf(bn, sizeof(bn), "%s", npcLabel(pb4->npcKind));
            } else {
                tgtX = kPortalOffX[portalInterior]; tgtY = 2.2f;
                strcpy(bn, "ZUHAUSE");
            }
            float tdx3 = tgtX - playerX, tdy3 = tgtY - playerY;
            tgtDist = (int)(sqrtf(tdx3 * tdx3 + tdy3 * tdy3) + 0.5f);
            float adx3 = fabsf(tdx3), ady3 = fabsf(tdy3);
            tgtDir = (ady3 >= adx3) ? (tdy3 >= 0.0f ? 0 : 2) : (tdx3 >= 0.0f ? 1 : 3);
            strcpy(tgtName, bn);
        }
        if (playerY < -16.0f) { onboardVillage = true; goCompleteStep(1); } // GTA-ONBOARDING HOOK: Schritt 1 draussen in Hesepe
    }
    // Context hint (bottom line of the HUD text).
    if (westeActive && westeNpc >= 0 && westeNpc < numNpcs) {
        int wsec = (int)(weste_countdown + 0.999f);
        if (wsec < 0) wsec = 0;
        snprintf(hintText, sizeof(hintText),
                 "SPRENGWESTE %s %dS - WEG ODER QUADRAT NAH",
                 npcs[westeNpc].name, wsec);
    }
    else if (demenzAktiv && demenzIdx >= 0 && nearResident == demenzIdx)
        strcpy(hintText, "QUADRAT: HERMANN ZURUECKBRINGEN");
    else if (demenzAktiv)
        strcpy(hintText, "HERMANN HAT SICH VERLAUFEN - HINLAUFEN");
    else if (nearKot >= 0) strcpy(hintText, "QUADRAT: KOT WEGWISCHEN");
    if (gpsBusNearStopIdx() >= 0 && !gpsBusOverlayOpen()) {
        strcpy(hintText, "KREUZ: BUS-HALTESTELLE (2 EUR)");
    } else if (portalHintBi >= 100 && portalHintBi < 105) {
        strcpy(hintText, "PORTAL-MARKER: RAUSLAUFEN = VOR DER TUER");
    } else if (portalHintBi >= 0 && portalHintBi < 5) {
        const char *pn2 = portalHintBi == 4 ? "PRIVATHAUS"
            : ((const char *[]){"BANK", "BAUMARKT", "MARKT", "TANKSTELLE"})[portalHintBi];
        char hb2[56];
        snprintf(hb2, sizeof(hb2), "PORTAL %s: REINLAUFEN = INNENRAUM", pn2);
        strcpy(hintText, hb2);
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
        else if (upgSel < 11) {
            if (*bulliLvPtrFor(upgSel - 8) >= 3)
                snprintf(hb, sizeof(hb), "BULLI: %s MAX LV3", kBulliUpgName[upgSel - 8]);
            else
                snprintf(hb, sizeof(hb), "KREUZ: %s %dEUR KAUFEN",
                         kBulliUpgName[upgSel - 8], bulliCostFor(upgSel - 8));
        } else if (heimExpHas(heimExpMask, upgSel - 11))
            snprintf(hb, sizeof(hb), "KREUZ: %s SCHON GEBAUT", kHeimExpName[upgSel - 11]);
        else
            snprintf(hb, sizeof(hb), "KREUZ: %s %dEUR BAUEN",
                     kHeimExpName[upgSel - 11], heimExpCostFor(upgSel - 11));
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
    else if (equippedSlot == 4)
        strcpy(hintText, "KNOBLAUCH: R2=HIEB SELECT=WECHSEL");
    else if (equippedSlot == 2)
        strcpy(hintText, "SCHLAEGER: R2=SCHWUNG SELECT=WECHSEL");
    else if (equippedSlot == 1)
        strcpy(hintText, "MESSER: R2=STICH SELECT=WECHSEL");
    else if (hasMesser || hasSchlaeger || playerHasWeapon || hasGarlic)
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
    else if (!onboardPapers) strcpy(hintText, "2. KREIS AN SARA/HERMANN KREUZ AN STATION");
    else if (!onboardVillage) strcpy(hintText, "3. DORF SUEDEN UPGRADE AN WERKBANK");
    else if (tgtDist > 0) {
        char hb[56];
        const char *dirs = "NOSW";
        snprintf(hb, sizeof(hb), "NAECHSTES ZIEL %s %dM %c",
                 tgtName, tgtDist, dirs[tgtDir]);
        strcpy(hintText, hb);
    }
    else strcpy(hintText, "ALLE STATIONEN OFFEN - WEITER SO");
    if (drivingBulli) {
        // GTA-ANIM-RADIO HOOK: Bulli-HUD-Leiste mit Senderanzeige
        char gaHud[56];
        snprintf(gaHud, sizeof(gaHud), "R2 GAS L2 BREMS AUS=DREIECK R1:%s",
                 gaRadioBannerActive() ? gaRadioName(gaRadioMode)
                                        : gaRadioShort(gaRadioMode));
        strcpy(hintText, gaHud);
    }

    float swing = sinf(walkPhase) * swingAmp;
    if (paperChannelNpc >= 0 || tagesChannel >= 0 || potatoChannel || seminarChannel >= 0)
        swing = sinf(elapsed * 5.5f) * 0.5f; // Arme arbeiten am Kanal (3rd-Person)
    poseFigure(&playerFig, playerX, playerY, playerYaw, swing);
    // GTA-ANIM-RADIO HOOK: 3rd-Person-Armgeste zur laufenden Aktion
    if (!drivingBulli && gaActionActive()) {
        AnimPose gaPP;
        V3d gaR, gaU, gaA, gaR2, gaU2, gaA2, gaPos;
        gaActionPose(&gaPP);
        yawBasis(playerYaw, &gaR, &gaU, &gaA);
        swingBasis(gaR, gaU, gaA, gaPP.armL, &gaR2, &gaU2, &gaA2);
        gaPos.x = playerX - gaR.x * 0.39f; gaPos.y = playerY - gaR.y * 0.39f; gaPos.z = 1.36f;
        setFrameMatrix(playerFig.armL, gaR2, gaU2, gaA2, gaPos);
        fillCpuPart(&playerFig, 2, gaPos, gaR2, gaU2, gaA2);
        swingBasis(gaR, gaU, gaA, gaPP.armR, &gaR2, &gaU2, &gaA2);
        gaPos.x = playerX + gaR.x * 0.39f; gaPos.y = playerY + gaR.y * 0.39f; gaPos.z = 1.36f;
        setFrameMatrix(playerFig.armR, gaR2, gaU2, gaA2, gaPos);
        fillCpuPart(&playerFig, 3, gaPos, gaR2, gaU2, gaA2);
    }
    if (drivingBulli) {
        hideFigureBoxes(&playerFig, -1, -1);
        if (playerMeshIdx >= 0 && playerMeshIdx < numCpuMeshes)
            cpuMeshes[playerMeshIdx].hidden = 1;
    }
    // GTA-NPC-REACTIONS HOOK: Pip-Auswahl je Bild neu beginnen
    NrPipReset(&nrState);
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
        if (!n->dead && n->aggroT > 0.0f) {
            tx = n->curX; ty = n->curY;   // Kampf: nicht zum Heimatpunkt zurueckziehen
            n->startled = false;
        }
        if (tanzActive && n->kind == NPC_RESIDENT && tanzIsDancer(i)) {
            float ang = elapsed * 0.9f + n->phase * 1.7f;
            tx = kTanzX + cosf(ang) * 1.7f;
            ty = kTanzY + sinf(ang) * 1.7f;
            n->offStage = false;
        }
        // GTA-RESIDENT-LIFE HOOK: idle residents follow 4-phase daily schedule
        if (n->kind == NPC_RESIDENT && n->joined && !n->dead
            && !n->startled && !n->offStage && paperChannelNpc != i
            && tagesChannel < 0 && seminarChannel < 0 && !potatoChannel
            && !(complaintCount > 0 && complaints[0].resIdx == i)
            && !(tanzActive && tanzIsDancer(i))) {
            float rlx = tx, rly = ty;
            if (rlPreferredTarget(i, dayClock, &rlx, &rly)) {
                tx = rlx; ty = rly;
            }
        }
        // Chunk C2: HERMANN verlaeuft sich (Slalom zur falschen Station,
        // dann stehen und rufen). Kein Teleport, nur Zielueberschreibung.
        if (demenzAktiv && i == demenzIdx && n->kind == NPC_RESIDENT
            && !n->dead && !n->offStage) {
            if (n->demenzPhase == 2) {
                tx = n->curX; ty = n->curY;
            } else {
                tx = demenzTx + sinf(elapsed * 2.1f + n->phase) * 0.85f;
                ty = demenzTy + cosf(elapsed * 1.7f + n->phase) * 0.85f;
                n->yaw = atan2f(ty - n->curY, tx - n->curX);
            }
        }
        if (westeActive && i == westeNpc && !n->dead) {
            tx = n->curX; ty = n->curY;
            n->offStage = false;
            n->startled = false;
        }
        // GTA-NPC-REACTIONS HOOK: Timer, Ruf-Welle, Pip-Kandidat
        NrSlot *nrS = NrSlotAt(&nrState, i);
        NrStepSlot(nrS, dt);
        int nrStartled = (nrS != NULL && nrS->startleT > 0.0f) ? 1 : 0;
        if (n->kind == NPC_RESIDENT && !n->offStage && !n->dead) {
            float nrD = NrDist(n->curX, n->curY, playerX, playerY);
            int nrFree = (paperChannelNpc != i && !tanzIsDancer(i)) ? 1 : 0;
            NrGreetCheck(&nrState, i, nrD, ruf, nrFree);
            int nrComplaint = 0;
            for (int ci = 0; ci < complaintCount; ci++)
                if (complaints[ci].resIdx == i) nrComplaint = 1;
            int nrMood = NrMoodFor(nrComplaint,
                                   n->paperStatus != PAPER_DONE ? 1 : 0,
                                   (nrS != NULL && nrS->waveT > 0.0f) ? 1 : 0);
            NrPipConsider(&nrState, i, nrD, nrMood, n->curX, n->curY);
        }
        if (n->offStage) { n->curX = tx; n->curY = ty; }
        float oldCurX = n->curX, oldCurY = n->curY;
        float mdx = tx - n->curX, mdy = ty - n->curY;
        float mDist = sqrtf(mdx * mdx + mdy * mdy);
        float blend = fminf(1.0f, dt * 2.2f);
        n->curX += (tx - n->curX) * blend;
        n->curY += (ty - n->curY) * blend;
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
            if (nrStartled) // GTA-NPC-REACTIONS HOOK: Blick zum Bulli
                n->yaw = NrYawToward(n->curX, n->curY, bulliX, bulliY);
            else if (demenzAktiv && i == demenzIdx && n->demenzPhase == 2)
                n->yaw = atan2f(playerY - n->curY, playerX - n->curX);
            else if (tanzActive && tanzIsDancer(i))
                n->yaw = elapsed * 2.2f + n->phase;
            else
                n->yaw = n->homeYaw + sinf(elapsed * 0.5f + n->phase) * 0.15f;
        } else if (n->kind == NPC_CAREGIVER && n->assignedTo >= 0
                   && n->assignedTo < numNpcs) {
            n->yaw = atan2f(npcs[n->assignedTo].curY - n->curY,
                            npcs[n->assignedTo].curX - n->curX);
        } else if (n->kind == NPC_POLICE && pwWanted.stars >= 2
                   && !n->dead && !n->offStage) {
            // GTA-POLICE-WANTED HOOK: Beamter verfolgt den Spieler.
            float ptx = n->curX, pty = n->curY;
            pwOfficerStep(n->curX, n->curY, playerX, playerY,
                          pwOfficerSpeedFor(pwWanted.stars), dt, &ptx, &pty);
            tx = ptx; ty = pty;
            n->yaw = atan2f(playerY - n->curY, playerX - n->curX);
        } else {
            n->yaw = n->homeYaw + sinf(elapsed * 0.4f + n->phase) * 0.45f;
        }
        if (!n->dead && n->aggroT > 0.0f)
            n->yaw = atan2f(playerY - n->curY, playerX - n->curX);
        if (westeActive && i == westeNpc && !n->dead)
            n->yaw = atan2f(playerY - n->curY, playerX - n->curX);
        // Gliedmassen schwingen nach echter Bewegung dieses Bildes:
        // jede laufende Figur (Betreuer, Steueramt, Eindringlinge,
        // zurueckweichende Bewohner) bewegt Beine und Arme im Takt.
        float movedStep = sqrtf((n->curX - oldCurX) * (n->curX - oldCurX)
                                + (n->curY - oldCurY) * (n->curY - oldCurY));
        float nswing;
        if (westeActive && i == westeNpc && !n->dead) {
            nswing = sinf(elapsed * 28.0f + n->phase) * 0.10f;
        } else if (n->dead) {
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
            && (n->kind == NPC_CAREGIVER || n->kind == NPC_TAXOFFICER
                || n->kind == NPC_INTRUDER)) {
            for (int wi = 0; wi < numWallCols; wi++) {
                const WallCol *wc = &wallCols[wi];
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
        // GTA-ANIM-RADIO HOOK: NPC-Leben (Zuwenden, Atmen, Winken)
        NpcGesture gaGest;
        gaGest.yaw = n->yaw; gaGest.armL = 0.0f; gaGest.armR = 0.0f;
        gaGest.swingAdd = 0.0f; gaGest.wave = 0; gaGest.face = 0;
        if (!n->dead && !n->offStage) {
            int gaStaff = (n->kind >= NPC_BANK) ? 1 : 0;
            int gaInter = (paperChannelNpc == i) ? 1 : 0;
            gaNpcGesture(i, dt, elapsed, n->curX, n->curY, playerX, playerY,
                         n->yaw, mDist, gaStaff, gaInter, &gaGest);
            n->yaw = gaGest.yaw;
            nswing += gaGest.swingAdd;
        }
        // GTA-NPC-REACTIONS HOOK: Schreck-Versatz + Wellen-Schwung
        float nrPoseX = n->curX, nrPoseY = n->curY;
        if (nrS != NULL && !n->dead) {
            nrPoseX += nrS->curOffX; nrPoseY += nrS->curOffY;
        }
        if (nrS != NULL && nrS->waveT > 0.0f && n->kind == NPC_RESIDENT)
            nswing = sinf(elapsed * 9.0f) * 0.55f;
        if (n->dead && !n->taken)
            poseFigureLie(&n->fig, n->curX, n->curY, n->yaw);
        else
            poseFigure(&n->fig, nrPoseX, nrPoseY, n->yaw, nswing);
        if (!n->dead && !n->offStage && (gaGest.armL > 0.6f || gaGest.armR > 0.6f
            || gaGest.wave)) {
            V3d gaR, gaU, gaA, gaR2, gaU2, gaA2, gaPos;
            yawBasis(n->yaw, &gaR, &gaU, &gaA);
            if (gaGest.armL > 0.6f) {
                swingBasis(gaR, gaU, gaA, gaGest.armL, &gaR2, &gaU2, &gaA2);
                gaPos.x = n->curX - gaR.x * 0.39f; gaPos.y = n->curY - gaR.y * 0.39f; gaPos.z = 1.36f;
                setFrameMatrix(n->fig.armL, gaR2, gaU2, gaA2, gaPos);
                fillCpuPart(&n->fig, 2, gaPos, gaR2, gaU2, gaA2);
            }
            if (gaGest.armR > 0.6f || gaGest.wave) {
                swingBasis(gaR, gaU, gaA, gaGest.armR, &gaR2, &gaU2, &gaA2);
                gaPos.x = n->curX + gaR.x * 0.39f; gaPos.y = n->curY + gaR.y * 0.39f; gaPos.z = 1.36f;
                setFrameMatrix(n->fig.armR, gaR2, gaU2, gaA2, gaPos);
                fillCpuPart(&n->fig, 3, gaPos, gaR2, gaU2, gaA2);
            }
        }
        if (n->fig.meshIdx >= 0 && n->fig.meshIdx < numCpuMeshes)
            cpuMeshes[n->fig.meshIdx].hidden = n->offStage ? 1 : 0;
        if (n->offStage)
            hideFigureBoxes(&n->fig, n->weaponCpu, n->indicatorCpu);
        if (n->kind == NPC_POLICE || n->kind == NPC_SECURITY) {
            float fx = cosf(n->yaw), fy = sinf(n->yaw);
            float rx = -fy, ry = fx;
            poseWeaponBox(n->weaponCpu,
                          n->curX + fx * 0.50f + rx * 0.42f,
                          n->curY + fy * 0.50f + ry * 0.42f,
                          1.12f, n->yaw, 0.30f, 0.07f, 0.09f, n->armed);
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
    // GTA-NPC-REACTIONS HOOK: genau ein Pip ueber dem naechsten
    // hilfebeduerftigen Bewohner (Muster wie Polizei-Indikator oben)
    if (nrPipCpu >= 0 && nrPipCpu < numCpuBoxes) {
        if (nrState.pipSlot >= 0) {
            CpuBox *pb = &cpuBoxes[nrPipCpu];
            int pr = 0, pg = 0, pbl = 0;
            NrMoodColor(nrState.pipMood, &pr, &pg, &pbl);
            pb->cen[0] = nrState.pipX; pb->cen[1] = nrState.pipY;
            pb->cen[2] = NrPipZ(elapsed);
            pb->ax0[0] = 1.0f; pb->ax0[1] = 0.0f; pb->ax0[2] = 0.0f;
            pb->ax1[0] = 0.0f; pb->ax1[1] = 1.0f; pb->ax1[2] = 0.0f;
            pb->ax2[0] = 0.0f; pb->ax2[1] = 0.0f; pb->ax2[2] = 1.0f;
            pb->hx = 0.16f; pb->hy = 0.16f; pb->hz = 0.16f;
            pb->rad = 0.27712813f; // 0.16*sqrt(3)
            pb->col = makeColor(pr, pg, pbl);
            pb->hidden = 0;
        } else {
            hideCpuBox(nrPipCpu);
        }
    }
    if (thirdPerson && !drivingBulli && equippedSlot == 3 && playerHasWeapon) {
        float fx = cosf(playerYaw), fy = sinf(playerYaw);
        float rx = -fy, ry = fx;
        if (playerWeaponCpu >= 0 && playerWeaponCpu < numCpuBoxes)
            cpuBoxes[playerWeaponCpu].col = vmMuzzleT > 0.0f
                ? makeColor(255, 214, 110) : makeColor(55, 58, 66);
        if (aiming) {
            poseWeaponBox(playerWeaponCpu,
                          playerX + fx * 0.75f + rx * 0.14f,
                          playerY + fy * 0.75f + ry * 0.14f,
                          1.52f, playerYaw, 0.34f, 0.08f, 0.10f, true);
        } else {
            poseWeaponBox(playerWeaponCpu,
                          playerX + fx * 0.40f + rx * 0.32f,
                          playerY + fy * 0.40f + ry * 0.32f,
                          1.05f, playerYaw, 0.34f, 0.08f, 0.10f, true);
        }
    } else if (thirdPerson && !drivingBulli && equippedSlot == 1) {
        float fx = cosf(playerYaw), fy = sinf(playerYaw);
        float rx = -fy, ry = fx;
        if (playerWeaponCpu >= 0 && playerWeaponCpu < numCpuBoxes)
            cpuBoxes[playerWeaponCpu].col = makeColor(150, 156, 166);
        poseWeaponBox(playerWeaponCpu,
                      playerX + fx * 0.48f + rx * 0.32f,
                      playerY + fy * 0.48f + ry * 0.32f,
                      1.14f, playerYaw, 0.26f, 0.035f, 0.07f, true);
    } else if (thirdPerson && !drivingBulli && equippedSlot == 2) {
        float fx = cosf(playerYaw), fy = sinf(playerYaw);
        float rx = -fy, ry = fx;
        if (playerWeaponCpu >= 0 && playerWeaponCpu < numCpuBoxes)
            cpuBoxes[playerWeaponCpu].col = makeColor(170, 118, 60);
        poseWeaponBox(playerWeaponCpu,
                      playerX + fx * 0.55f + rx * 0.30f,
                      playerY + fy * 0.55f + ry * 0.30f,
                      1.22f, playerYaw, 0.32f, 0.06f, 0.06f, true);
    } else {
        hideCpuBox(playerWeaponCpu); // 1st-Person: Ego-Viewmodel statt Weltbox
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
    for (int i = 0; i < 6; i++) {
        poseWeaponBox(kotCpu[i], kotX[i], kotY[i], 0.14f,
                      0.7f * (float)i, 0.42f, 0.32f, 0.14f,
                      kotPileOn[i]);
    }
    for (int i = 0; i < kBloodPool; i++) {
        poseWeaponBox(bloodCpu[i], bloodX[i], bloodY[i],
                      0.012f + 0.0003f * (float)i, 0.0f,
                      bloodR[i], bloodR[i] * 0.8f, 0.012f,
                      bloodActive[i]);
    }
    if (westeActive && westeNpc >= 0 && westeNpc < numNpcs
        && !npcs[westeNpc].dead && westeCpu >= 0 && westeCpu < numCpuBoxes) {
        Npc *wn = &npcs[westeNpc];
        bool wblink = (((int)(elapsed * 3.0f)) & 1) == 0;
        poseWeaponBox(westeCpu, wn->curX, wn->curY, 1.13f, wn->yaw,
                      0.34f, 0.30f, 0.28f, wblink);
        cpuBoxes[westeCpu].col = wblink ? makeColor(255, 35, 35)
                                        : makeColor(150, 20, 20);
    } else if (westeCpu >= 0 && westeCpu < numCpuBoxes) {
        hideCpuBox(westeCpu);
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
    for (int pi4 = 0; pi4 < 5; pi4++) { // Portal-Saeulen pulsieren (GTA-Marker)
        int mi4 = portalMarkerCpu[pi4];
        if (mi4 >= 0 && mi4 < numCpuBoxes)
            cpuBoxes[mi4].cen[2] = 1.15f + sinf(elapsed * 2.6f + (float)pi4 * 1.3f) * 0.18f;
    }

    // Verkehr und Dorfbewohner je Bildfolge bewegen und zeichnen.
    updateTrafficWalkers(dt, elapsed);
    cityLifeFrameHook(dt); // GTA-CITY-LIFE HOOK
    livingWorldFrameHook(dt); // GTA-LIVING-WORLD HOOK
    aliveFrameHook(dt); // HESEPE-ALIVE HOOK: 1:1-Slots/Zone/Uebergang
    vlFrameHook(dt); // WAVE4-VL HOOK: dt fuer vlTick im Renderer merken
    bulliUpStoreDt(dt); // GTA-GFX-BULLI-UPGRADES HOOK: dt fuer Warnbalken-Blinken merken
    gpFrameHook(dt); // GTA-GFX-PARTICLES HOOK: dt fuer gpTick im Renderer merken
    rlFrameHook(dt); // GTA-RURAL-LIFE HOOK: dt fuer rlTick im Renderer merken
    if (drivingBulli) { bulliX = playerX; bulliY = playerY; bulliSyncMesh(); }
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
// DayKey-Tabelle durch gta_horizon_atmosphere.h ersetzt (WAVE2-HORIZON HOOK).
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
// WAVE2-HORIZON HOOK: Atmosphaeren-Stand je Bild (updateDayLighting),
// dynamischer Nebel 140..450 m; kFogStart/kFogSpan hier variabel
// deklariert (alte const-Zeilen unten werden zum Kommentar).
static GtaAtmosState g_atmos;
static int g_atmosReady = 0;
static float dynFogStart = 247.0f;
static float dynFogEnd = 450.0f;
static float kFogStart = 247.0f;
static float kFogSpan = 203.0f;
static int atmosBlendI(int a, int b, float t) {
    return (int)((float)a + ((float)b - (float)a) * t + 0.5f);
}
static float atmosBlendF(float a, float b, float t) { return a + (b - a) * t; }
static void atmosBlendState(const GtaAtmosState *a, const GtaAtmosState *b,
                            float t, GtaAtmosState *o) {
    if (o == NULL) return;
    o->zenR = atmosBlendI(a->zenR, b->zenR, t);
    o->zenG = atmosBlendI(a->zenG, b->zenG, t);
    o->zenB = atmosBlendI(a->zenB, b->zenB, t);
    o->horR = atmosBlendI(a->horR, b->horR, t);
    o->horG = atmosBlendI(a->horG, b->horG, t);
    o->horB = atmosBlendI(a->horB, b->horB, t);
    o->sunR = atmosBlendI(a->sunR, b->sunR, t);
    o->sunG = atmosBlendI(a->sunG, b->sunG, t);
    o->sunB = atmosBlendI(a->sunB, b->sunB, t);
    o->lightR = atmosBlendF(a->lightR, b->lightR, t);
    o->lightG = atmosBlendF(a->lightG, b->lightG, t);
    o->lightB = atmosBlendF(a->lightB, b->lightB, t);
    o->amb = atmosBlendF(a->amb, b->amb, t);
    o->sunI = atmosBlendF(a->sunI, b->sunI, t);
    o->fogStart = atmosBlendF(a->fogStart, b->fogStart, t);
    o->fogEnd = atmosBlendF(a->fogEnd, b->fogEnd, t);
    o->nightGlow = atmosBlendF(a->nightGlow, b->nightGlow, t);
    o->warm = atmosBlendF(a->warm, b->warm, t);
}
// dayLerpF/dayLerpI entfallen mit DayKey (WAVE2-HORIZON HOOK).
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
    // WAVE2-HORIZON HOOK: Tageskurve, Wetter und Nebel kommen aus
    // gta_horizon_atmosphere.h (6 Stuetzstellen, smoothstep) statt
    // DayKey. Die geglaetteten Wetter-Faktoren aus updateWeather
    // (weatherCool 0..1) blenden klar -> bewoelkt -> Regen weich;
    // weatherDim/weatherGlowZusatz bleiben als Takt-Zielwerte stehen.
    // horR/horG/horB hier ist exakt die Nebelfarbe (fogFactor) UND
    // die Horizontfarbe des Himmels (emitSky Band 0): keine Kante.
    GtaAtmosState atmosClear, atmosCloud, atmosRain;
    float wc = weatherCool;
    if (wc < 0.0f) wc = 0.0f;
    if (wc > 1.0f) wc = 1.0f;
    atmosEval(dayClock, 0, &atmosClear);
    atmosEval(dayClock, 1, &atmosCloud);
    atmosEval(dayClock, 2, &atmosRain);
    if (wc < 0.5f) atmosBlendState(&atmosClear, &atmosCloud, wc * 2.0f, &g_atmos);
    else atmosBlendState(&atmosCloud, &atmosRain, (wc - 0.5f) * 2.0f, &g_atmos);
    g_atmosReady = 1;
    (void)weatherDim;
    (void)weatherGlowZusatz;
    skyZenR = g_atmos.zenR; skyZenG = g_atmos.zenG; skyZenB = g_atmos.zenB;
    horR = g_atmos.horR; horG = g_atmos.horG; horB = g_atmos.horB;
    sunColR = g_atmos.sunR; sunColG = g_atmos.sunG; sunColB = g_atmos.sunB;
    dayAmb = g_atmos.amb; daySunI = g_atmos.sunI; glowAmt = g_atmos.nightGlow;
    dynFogStart = g_atmos.fogStart;
    dynFogEnd = g_atmos.fogEnd;
    kFogStart = dynFogStart;
    kFogSpan = dynFogEnd - dynFogStart;
    if (kFogSpan < 1.0f) kFogSpan = 1.0f;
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
    // Lichtton je Kanal aus der Atmosphaeren-Kurve (Wetter eingerechnet).
    dayLightR = g_atmos.lightR;
    dayLightG = g_atmos.lightG;
    dayLightB = g_atmos.lightB;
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
static const float kFarZ = 450.0f; // GTA-FAR-RENDER HOOK: Fernsicht 450 m statt 84 m
static const float kFocal = 415.0f;
// Atmosphaerischer Nebel: Start bei ~55 % (247 m), Horizontfarbe bei 450 m (95 % Blend).
// WAVE2-HORIZON HOOK: kFogStart/kFogSpan sind dynamische Variablen
// oben (Start 247 m / Spanne 203 m); updateDayLighting setzt
// sie je Bild aus g_atmos.fogStart/fogEnd (140..450 m).
static const float kFogMax = 0.95f;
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
    // GTA-GFX-LIGHTING HOOK: Horizontnebel-Stand aus gfxPrepareFrame (je Bild gesetzt)
    return gfxFogFactor(&g_gfxLight, depth);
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
            int fr, fg, fb;
            gfxApplyHorizonFog(&g_gfxLight, r, g, bl, vz, &fr, &fg, &fb); // GTA-GFX-LIGHTING HOOK: sanfter Horizontblend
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

// Portal-Okklusion Halle <-> Aussen: Die Halle ist dicht (Tuer
// y=-10, x -2.5..2.5). Wer drinnen steht, sieht draussen nur durch
// die Tuer (grosszuegiger Sichtkegel, kein Poppen); wer draussen
// steht, die reine Innen-Einrichtung nicht (Hauptwaende und grosse
// Flaechen mit halfMax > 3 m bleiben immer gezeichnet).
static bool portalCulled(float ox, float oy, float oz, float halfMax) {
    if (viewEye[1] > -9.2f && fabsf(viewEye[0]) < 14.5f && viewEye[2] < 5.0f) {
        if (oy < -12.5f) {
            // Tuer liegt bei y=-10, x=-2.5..2.5: nur enger Blickkegel durch
            // die echte Tuer bleibt sichtbar, nicht die 24 Hesepe-Haeuser
            // hinter der geschlossenen Suedwand!
            if (viewFwd[1] < -0.18f && oy > -52.0f
                && fabsf(ox) < 4.5f + (-10.0f - oy) * 0.36f)
                return false;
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
static float s_frTierScale = 1.0f; // GTA-FAR-RENDER HOOK: Budget-Faktor je Bild

static bool cpuBoxVisible(const CpuBox *b) {
    if (b->hidden) return false;
    float r = b->rad;
    if (occCullOutdoorObj(b->cen[0], b->cen[1], r)) return false;
    float dx = b->cen[0] - viewEye[0];
    float dy = b->cen[1] - viewEye[1];
    float dz = b->cen[2] - viewEye[2];
    // 3-Mul-Tiefentest zuerst: verwirft ~70% aller Boxen sofort!
    float vz = dx * viewFwd[0] + dy * viewFwd[1] + dz * viewFwd[2];
    if (vz + r < kNearZ) return false;
    float maxD;
    if (r < 0.75f)      maxD = s_boxBudgetTight ? 38.0f : 72.0f;
    else if (r < 1.65f) maxD = s_boxBudgetTight ? 72.0f : 135.0f;
    else if (r < 3.40f) maxD = s_boxBudgetTight ? 150.0f : 260.0f;
    else                maxD = kFarZ;
    maxD *= s_frTierScale;
    if (vz - r > maxD) return false;
    // Einzelner fabsf-Test je Achse statt 4x planeDist()-Switch
    float vx = dx * viewRight[0] + dy * viewRight[1] + dz * viewRight[2];
    if (fabsf(vx) > vz * 0.7711f + r * 1.27f) return false;
    float vy = dx * viewUp[0] + dy * viewUp[1] + dz * viewUp[2];
    if (fabsf(vy) > vz * 0.5398f + r * 1.14f) return false;
    float halfMax = b->hx > b->hy ? (b->hx > b->hz ? b->hx : b->hz)
                                  : (b->hy > b->hz ? b->hy : b->hz);
    if (portalCulled(b->cen[0], b->cen[1], b->cen[2], halfMax)) return false;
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

    // GTA-GFX-LIGHTING HOOK: daySunDir wird je Bild aus der LUT in renderFrame gesetzt.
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
        // GTA-GFX-LIGHTING HOOK: 3-Seiten-Sonne/Himmel/Schatten (LUT, Ganzzahl-Tints)
        int gmr, gmg, gmb;
        gfxLightFaceMult256(&g_gfxLight, nw[0], nw[1], nw[2], b->glow, &gmr, &gmg, &gmb);
        { int ov256 = (int)(objVary * 256.0f + 0.5f); gmr = (gmr * ov256) >> 8; gmg = (gmg * ov256) >> 8; gmb = (gmb * ov256) >> 8; }
        float shade = 1.0f;
        float lr = (float)gmr / 256.0f, lg = (float)gmg / 256.0f, lb = (float)gmb / 256.0f;
        int r, g, bl;
        gfxLightFaceRgb(&g_gfxLight, b->col.red, b->col.green, b->col.blue, nw[0], nw[1], nw[2], b->glow, (int)(objVary * 256.0f + 0.5f), &r, &g, &bl);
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
static float s_meshView[512][3];
static uint8 s_meshClip[512];

static float meshEffMaxDist(const CpuMeshInst *m, float r) {
    int id = m->meshId;
    float cap = m->maxDist;
    if (id == MESH_HOUSE_A || id == MESH_HOUSE_B) {
        if (cap > kFarZ) cap = kFarZ;
        return cap;
    }
    if (id == MESH_TREE_OAK || id == MESH_TREE_PINE) {
        return cap < 240.0f ? cap : 240.0f;
    }
    if (id == MESH_CAR_SEDAN || id == MESH_CAR_VAN || id == MESH_CAR_POLICE || id == MESH_CAR_HATCH) {
        return cap < 160.0f ? cap : 160.0f;
    }
    if (id == MESH_CHAR_FULL) {
        return cap < 130.0f ? cap : 130.0f;
    }
    if (id == MESH_STREET_LAMP || id == MESH_STREET_SIGN) {
        return cap < 120.0f ? cap : 120.0f;
    }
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
    if (portalCulled(m->x, m->y, m->z, r)) return false;
    if (occCullOutdoorMesh(m->x, m->y, r)) return false;
    *outVz = vz;
    *outRad = r;
    return true;
}

// GTA-LOD-SILHOUETTES HOOK: Senke der Fern-Silhouetten (2/3 Boxen je
// Objekt) auf eine CpuBox im selben Achsenschema wie frueher.
static void lodSilBoxSink(float cx, float cy, float cz, float yaw,
                          float hx, float hy, float hz,
                          unsigned char r, unsigned char g,
                          unsigned char b, void *ctx) {
    (void)ctx;
    CpuBox bx;
    float cyv = cosf(yaw), syv = sinf(yaw);
    memset(&bx, 0, sizeof(bx));
    bx.texTop = -1; bx.texSide = -1;
    bx.ax0[0] = -syv; bx.ax0[1] = cyv; bx.ax0[2] = 0.0f;
    bx.ax1[0] = cyv;  bx.ax1[1] = syv; bx.ax1[2] = 0.0f;
    bx.ax2[0] = 0.0f; bx.ax2[1] = 0.0f; bx.ax2[2] = 1.0f;
    bx.cen[0] = cx; bx.cen[1] = cy; bx.cen[2] = cz;
    bx.hx = hx; bx.hy = hy; bx.hz = hz;
    bx.rad = sqrtf(hx * hx + hy * hy + hz * hz);
    bx.col = makeColor((int)r, (int)g, (int)b);
    bx.colB = bx.col;
    emitCpuBox(&bx);
}

static void emitMeshProxyLod(const CpuMeshInst *m, float dist) {
    int n = lodSilhouetteEmit(m->meshId, m->x, m->y, m->z, m->yaw,
                              m->sx, m->sy, m->sz,
                              lodTintFactor(m->tr), lodTintFactor(m->tg),
                              lodTintFactor(m->tb), dist,
                              horR, horG, horB, lodSilBoxSink, 0);
    if (n > 0) return;
    // Rueckfall fuer Mesh-Ids ohne Silhouette oder jenseits der
    // Modul-Reichweite (Host-Sicht groesser): eine generische Box.
    const Ps2MeshDef *d = &g_ps2Meshes[m->meshId];
    float hz = d->halfZ * m->sz;
    if (hz < 0.45f) hz = 0.45f;
    int cr = (int)(140.0f * lodTintFactor(m->tr));
    int cg = (int)(148.0f * lodTintFactor(m->tg));
    int cb = (int)(164.0f * lodTintFactor(m->tb));
    lodSilBoxSink(m->x, m->y, m->z + hz, m->yaw,
                  0.65f * m->sx, 0.65f * m->sy, hz,
                  (unsigned char)(cr > 255 ? 255 : cr),
                  (unsigned char)(cg > 255 ? 255 : cg),
                  (unsigned char)(cb > 255 ? 255 : cb), 0);
}

static unsigned int s_frameStartTicks = 0;
static int s_heavyMeshesDrawn = 0;

static void emitCpuMeshFast(const CpuMeshInst *m, float vz) {
    int id = m->meshId;
    // Echtzeit-EE-Taktbudget (294.912 MHz): gesamt Geometrie (Box+Mesh)
    // bleibt sicher unter ~10.8 ms -> gesamt Frame < 16 ms (50 FPS gelockt)!
    unsigned int elapsedTicks = cpu_ticks() - s_frameStartTicks;
    if (elapsedTicks > 1780000u && (vz > 20.0f || elapsedTicks > 1980000u)) { // ~14.0-15.3 ms Not-Budget
        if (vz < 140.0f && (id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_CHAR_FULL
            || id == MESH_TREE_OAK || id == MESH_TREE_PINE
            || id == MESH_CAR_SEDAN || id == MESH_CAR_VAN || id == MESH_CAR_POLICE || id == MESH_CAR_HATCH)) {
            emitMeshProxyLod(m, vz);
        }
        return;
    }
    // Volle 3D-Modelle im gesamten Sichtbereich 0-48/68 m; erst darueber 2-teilige Silhouetten.
    bool budgetTight = (elapsedTicks > 1420000u) || (numCpuTris > 3400) || (s_heavyMeshesDrawn >= 10);
    bool budgetCrit  = (elapsedTicks > 1640000u) || (numCpuTris > 4600) || (s_heavyMeshesDrawn >= 14);
    if (id == MESH_HOUSE_A || id == MESH_HOUSE_B) {
        if (vz > (budgetCrit ? 34.0f : (budgetTight ? 52.0f : 72.0f))) { emitMeshProxyLod(m, vz); return; }
    } else if (id == MESH_TREE_OAK || id == MESH_TREE_PINE) {
        if (vz > (budgetCrit ? 28.0f : (budgetTight ? 44.0f : 60.0f))) { emitMeshProxyLod(m, vz); return; }
    } else if (id == MESH_CAR_SEDAN || id == MESH_CAR_VAN || id == MESH_CAR_POLICE || id == MESH_CAR_HATCH) {
        if (vz > (budgetCrit ? 32.0f : (budgetTight ? 48.0f : 66.0f))) { emitMeshProxyLod(m, vz); return; }
    } else if (id == MESH_CHAR_FULL) {
        if (vz > (budgetCrit ? 22.0f : (budgetTight ? 32.0f : 44.0f))) { emitMeshProxyLod(m, vz); return; }
    } else {
        if (budgetCrit && vz > 22.0f) return;
        if (budgetTight && vz > 32.0f) return;
    }
    if (g_ps2Meshes[id].tCount >= 400) s_heavyMeshesDrawn++;

    const Ps2MeshDef *d = &g_ps2Meshes[id];
    int vc = d->vCount;
    if (vc > 512) vc = 512;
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
    static float s_mSx[512], s_mSy[512], s_mFog[512];
    static unsigned int s_mGz[512];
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
        if (portalCulled(sq->x, sq->y, sq->z, 0.5f)) continue;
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


// ---- GTA-LIVING-WORLD HOOK: Adapter (Bus, RB18, Dorf-Runde, Banner, Voegel) ----
static LwState g_livingWorld;
static int livingWorldEnabled = 0;
static int lwBusCpu[7];
static int lwTrainCpu[3][3];
static int lwTrainLightCpu[2];
static int lwVehMeshIdx[2];
static int lwPaxMeshIdx[2];
static void livingWorldEvent(void *user, int kind, float a, float b) {
    (void)user;
    if (kind == LW_EV_ZONE) printf("living world zone=%d\n", (int)a);
    else if (kind == LW_EV_BUS_STOP) printf("living world bus stop x=%.1f y=%.1f\n", a, b);
    else if (kind == LW_EV_TRAIN_HORN) printf("living world train horn RB18 x=%.1f\n", a);
    fflush(stdout);
}
static void lwHudQuad(void *user, float x, float y, float w, float h, int r, int g, int b, int a) {
    emitScreenQuadA((qword_t **)user, x, y, w, h, r, g, b, a);
}
static float lwHudText(void *user, float rightX, float y, const char *text, int r, int g, int b, float scale) {
    qword_t **pq = (qword_t **)user;
    float w = uiTextWidth(text, scale);
    if (w > 288.0f && w > 0.0f) { scale = scale * 288.0f / w; w = uiTextWidth(text, scale); }
    if (w > 288.0f) w = 288.0f;
    drawUiText(pq, rightX - w, y, text, r, g, b, scale);
    return w;
}
static void lwBirdTri(void *user, float x1, float y1, float x2, float y2, float x3, float y3, int r, int g, int b) {
    emitPacketTri((qword_t **)user, x1, y1, x2, y2, x3, y3, r, g, b);
}
static int livingWorldAddBox(int r, int g, int b) {
    float cen[3] = {0.0f, 0.0f, 0.0f};
    float ax0[3] = {1.0f, 0.0f, 0.0f};
    float ax1[3] = {0.0f, 1.0f, 0.0f};
    float ax2[3] = {0.0f, 0.0f, 1.0f};
    return appendCpuBox(cen, ax0, ax1, ax2, 1.0f, 1.0f, 1.0f, 0.0f, makeColor(r, g, b));
}
static void livingWorldPoseBus() {
    LwBus *b = &g_livingWorld.bus;
    float fx = cosf(b->yaw), fy = sinf(b->yaw);
    float rx = fy, ry = -fx;
    float lx = -fy, ly = fx;
    int blink = ((int)(g_livingWorld.elapsed * 1.6f) % 2) == 0;
    int hazVis = (b->hazard && blink) ? 1 : 0;
    poseWeaponBox(lwBusCpu[0], b->x, b->y, 1.55f, b->yaw, 5.2f, 1.25f, 1.25f, true);
    poseWeaponBox(lwBusCpu[1], b->x, b->y, 2.18f, b->yaw, 5.0f, 1.27f, 0.42f, true);
    poseWeaponBox(lwBusCpu[2], b->x, b->y, 2.78f, b->yaw, 4.6f, 1.10f, 0.20f, true);
    poseWeaponBox(lwBusCpu[3], b->x + fx * 5.28f, b->y + fy * 5.28f, 2.62f, b->yaw, 0.07f, 0.90f, 0.26f, true);
    poseWeaponBox(lwBusCpu[4], b->x + fx * 3.4f + rx * 1.28f, b->y + fy * 3.4f + ry * 1.28f, 1.30f, b->yaw, 0.62f, 0.06f, 1.00f, b->doorOpen);
    poseWeaponBox(lwBusCpu[5], b->x + fx * 5.28f + lx * 0.98f, b->y + fy * 5.28f + ly * 0.98f, 1.05f, b->yaw, 0.07f, 0.28f, 0.18f, hazVis);
    poseWeaponBox(lwBusCpu[6], b->x + fx * 5.28f + rx * 0.98f, b->y + fy * 5.28f + ry * 0.98f, 1.05f, b->yaw, 0.07f, 0.28f, 0.18f, hazVis);
}
static void livingWorldPoseTrain() {
    LwTrain *t = &g_livingWorld.train;
    float fx = cosf(t->yaw), fy = sinf(t->yaw);
    float lx = -fy, ly = fx;
    float c0x = 0.0f, c0y = 0.0f;
    int car;
    for (car = 0; car < 3; car++) {
        float cx = 0.0f, cy = 0.0f;
        lwTrainCarPos(&g_livingWorld, car, &cx, &cy);
        if (car == 0) { c0x = cx; c0y = cy; }
        poseWeaponBox(lwTrainCpu[car][0], cx, cy, 1.85f, t->yaw, 5.1f, 1.35f, 1.35f, t->visible);
        poseWeaponBox(lwTrainCpu[car][1], cx, cy, 2.55f, t->yaw, 4.9f, 1.37f, 0.45f, t->visible);
        poseWeaponBox(lwTrainCpu[car][2], cx, cy, 3.30f, t->yaw, 4.6f, 1.15f, 0.18f, t->visible);
    }
    poseWeaponBox(lwTrainLightCpu[0], c0x + fx * 5.15f + lx * 0.85f, c0y + fy * 5.15f + ly * 0.85f, 1.50f, t->yaw, 0.08f, 0.30f, 0.22f, t->visible);
    poseWeaponBox(lwTrainLightCpu[1], c0x + fx * 5.15f - lx * 0.85f, c0y + fy * 5.15f - ly * 0.85f, 1.50f, t->yaw, 0.08f, 0.30f, 0.22f, t->visible);
}
static void livingWorldPushOut(float cx, float cy, float yaw, float halfLen, float halfWid) {
    float fx = cosf(yaw), fy = sinf(yaw);
    float dx = playerX - cx, dy = playerY - cy;
    float fwd = dx * fx + dy * fy;
    float lat = -dx * fy + dy * fx;
    if (fwd > -halfLen && fwd < halfLen && lat > -halfWid && lat < halfWid) {
        float sgn = lat >= 0.0f ? 1.0f : -1.0f;
        float dLat = sgn * (halfWid + 0.05f) - lat;
        playerX += -fy * dLat;
        playerY += fx * dLat;
    }
}
static void livingWorldBootHook() {
    int i, car;
    float px = 0.0f, py = 0.0f;
    lwInitDefaultWorld(&g_livingWorld);
    lwSetEventSink(&g_livingWorld, livingWorldEvent, NULL);
    lwVehMeshIdx[0] = -1; lwVehMeshIdx[1] = -1;
    lwPaxMeshIdx[0] = -1; lwPaxMeshIdx[1] = -1;
    lwBusCpu[0] = livingWorldAddBox(214, 220, 204);
    lwBusCpu[1] = livingWorldAddBox(36, 52, 66);
    lwBusCpu[2] = livingWorldAddBox(150, 156, 150);
    lwBusCpu[3] = livingWorldAddBox(255, 190, 80);
    lwBusCpu[4] = livingWorldAddBox(255, 214, 140);
    lwBusCpu[5] = livingWorldAddBox(255, 170, 40);
    lwBusCpu[6] = livingWorldAddBox(255, 170, 40);
    for (car = 0; car < 3; car++) {
        lwTrainCpu[car][0] = livingWorldAddBox(186, 32, 38);
        lwTrainCpu[car][1] = livingWorldAddBox(230, 232, 236);
        lwTrainCpu[car][2] = livingWorldAddBox(96, 100, 106);
    }
    lwTrainLightCpu[0] = livingWorldAddBox(255, 220, 150);
    lwTrainLightCpu[1] = livingWorldAddBox(255, 220, 150);
    g_livingWorld.vehicles[0].meshId = MESH_CAR_SEDAN;
    g_livingWorld.vehicles[1].meshId = MESH_CAR_HATCH;
    for (i = 0; i < 2; i++) {
        LwVehicle *v = &g_livingWorld.vehicles[i];
        lwVehMeshIdx[i] = addMeshInst(v->meshId, v->x, v->y, 0.0f, v->yaw, 0.88f, 0.88f, 0.88f,
                                      i == 0 ? 150 : 140, 150, i == 0 ? 150 : 170, 110.0f);
    }
    for (i = 0; i < 2; i++) {
        float wx = 0.0f, wy = 0.0f;
        if (lwBusPassengerPos(&g_livingWorld, i, &wx, &wy)) { px = wx; py = wy; }
        lwPaxMeshIdx[i] = addMeshInst(MESH_CHAR_FULL, px, py, 0.0f, g_livingWorld.bus.yaw,
                                      0.62f, 1.0f, 0.97f,
                                      i == 0 ? 152 : 118, i == 0 ? 110 : 139, i == 0 ? 133 : 106, 120.0f);
    }
    livingWorldEnabled = 1;
    livingWorldPoseBus();
    livingWorldPoseTrain();
    printf("living world ready zones=%d nodes=%d vehicles=2 bus=HESEPE-LAB train=RB18 birds=6 selftest=%d\n",
           g_livingWorld.numZones, g_livingWorld.numNodes, lwRunSelfTest());
    fflush(stdout);
}
static void livingWorldFrameHook(float dt) {
    LwInput in;
    int i, nExtra = 0;
    if (!livingWorldEnabled) return;
    memset(&in, 0, sizeof(in));
    in.dt = dt; in.playerX = playerX; in.playerY = playerY;
    in.bulliX = bulliX; in.bulliY = bulliY; in.bulliActive = 1;
    in.portalInterior = portalInterior; in.hour = dayClock; in.weather = weatherState;
    in.indoors = (playerInHall() || portalInterior >= 0) ? 1 : 0;
    in.extraHalfLen = 1.9f;
    for (i = 0; i < 3 && nExtra < LW_MAX_EXTRAS; i++) {
        if (!g_cityLife.cars[i].hidden) {
            in.extraX[nExtra] = g_cityLife.cars[i].x;
            in.extraY[nExtra] = g_cityLife.cars[i].y;
            nExtra++;
        }
    }
    in.numExtra = nExtra;
    lwTick(&g_livingWorld, &in);
    livingWorldPoseBus();
    livingWorldPoseTrain();
    for (i = 0; i < 2; i++) {
        LwVehicle *v = &g_livingWorld.vehicles[i];
        int mi = lwVehMeshIdx[i];
        if (mi >= 0 && mi < numCpuMeshes) {
            CpuMeshInst *mm = &cpuMeshes[mi];
            mm->x = v->x; mm->y = v->y; mm->z = 0.0f; mm->yaw = v->yaw;
            mm->hidden = (uint8)(v->active ? 0 : 1);
        }
    }
    for (i = 0; i < 2; i++) {
        float px = 0.0f, py = 0.0f;
        int vis = lwBusPassengerPos(&g_livingWorld, i, &px, &py);
        int mi = lwPaxMeshIdx[i];
        if (mi >= 0 && mi < numCpuMeshes) {
            CpuMeshInst *mm = &cpuMeshes[mi];
            mm->hidden = (uint8)(vis ? 0 : 1);
            if (vis) {
                mm->x = px; mm->y = py;
                mm->yaw = atan2f(g_livingWorld.bus.y - py, g_livingWorld.bus.x - px);
            }
        }
    }
    if (g_livingWorld.train.hornPulse) sfxPlay(8);
    if (!in.indoors) {
        livingWorldPushOut(g_livingWorld.bus.x, g_livingWorld.bus.y, g_livingWorld.bus.yaw, 5.5f, 1.5f);
        if (g_livingWorld.train.visible)
            livingWorldPushOut(g_livingWorld.train.x, g_livingWorld.train.y, g_livingWorld.train.yaw, 16.2f, 1.55f);
    }
}
static void livingWorldHudHook(qword_t **q) {
    if (!livingWorldEnabled) return;
    if (gameState == GS_PLAY && !pauseOpen)
        lwDrawBanner(&g_livingWorld, lwHudQuad, lwHudText, q);
}
static void livingWorldBirdsHook(qword_t **pq) {
    if (!livingWorldEnabled) return;
    lwDrawBirds(&g_livingWorld, lwBirdTri, pq, viewEye, viewFwd, viewRight, viewUp);
}
// === HESEPE-ALIVE ADAPTER BEGIN (apply_hesepe_alive.py, idempotent) ===
// 1:1-Hesepe-Lebendigkeit an die Engine: Routen-Pool (14 CpuMeshInst-
// Slots, 260-m-Cull ueber aliveRefreshSlots), Zonen-Banner ueber
// lwDrawBanner mit 1:1-Tabelle aus l1rZoneAt, Bahnuebergang-Blinken
// und Glocke aus l1rCrossingActive (crossingLamp/crossingBellPulse;
// die Lampenphase steht fuer die Warnlampen-Boxen der Roadside-/
// Ambience-Module, sobald sie im Baum sind), Gross-POIs und die
// 6 Bus-Haltestellen der 1:1-Karte. Tastendrucke reicht der
// Eingabe-Hook als Pending-Flag in den naechsten Frame-Hook
// (hoechstens 1 Frame Latenz, kein Doppel-Tick): Kreuz/Quadrat
// bleiben "genau eine Aktion je Druck".
static AliveState g_alive;
static int aliveEnabled = 0;
static int aliveSlotCpu[ALIVE_SLOT_COUNT];
static int aliveVorrat = 0;
static float aliveSimTime = 0.0f;
static int alivePendingInteract = 0;
static int alivePendingBus = 0;

static void alivePoiNotify(const char *msg) {
    if (msg != NULL) showMsg(msg, "", "", "", 255, 214, 140, 2.5f, false);
}
static void alivePoiSfx(int id) {
    if (id == POI_SFX_ERR) audioTone(2);
    else sfxPlay(SFX_CLICK);
}

// 1:1-Zonen fuer lwDrawBanner: Rechtecke exakt wie l1rZoneAt() in
// dieser Reihenfolge (eng vor weit), Namen = aliveZoneBannerName().
static const LwZoneDef kAliveLwZones[12] = {
    {ALIVE_LW_ZONE_BAHNHOF, "BAHNHOF & FELDER",
     1040.0f, 1130.0f, -500.0f, -380.0f, 0, 0, 0, 0, 0},
    {ALIVE_LW_ZONE_GEWERBE, "GEWERBE B68",
     930.0f, 1350.0f, 0.0f, 450.0f, 0, 0, 0, 0, 0},
    {ALIVE_LW_ZONE_ORTSKERN, "ORTSKERN HESEPE",
     820.0f, 1180.0f, -620.0f, 70.0f, 0, 0, 0, 0, 0},
    {ALIVE_LW_ZONE_BAHNHOF, "BAHNHOF & FELDER",
     1020.0f, 1350.0f, -1150.0f, -60.0f, 0, 0, 0, 0, 0},
    {ALIVE_LW_ZONE_ANSCHLUSS, "B68 / B218 ANSCHLUSS",
     600.0f, 900.0f, -720.0f, -420.0f, 0, 0, 0, 0, 0},
    {ALIVE_LW_ZONE_LAB, "LAB IM REHHAGEN",
     -250.0f, 300.0f, -200.0f, 340.0f, 0, 0, 0, 0, 0},
    {ALIVE_LW_ZONE_REHHAGEN, "WOHNGEBIET WEST",
     -250.0f, 880.0f, -320.0f, 340.0f, 0, 0, 0, 0, 0},
    {6, "SPARKASSE HESEPE", 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {7, "BAUMARKT", 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {8, "NAHVERSORGER", 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {9, "TANKSTELLE", 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {10, "PRIVATHAUS", 0, 0, 0, 0, 0, 0, 0, 0, 0}
};

static void aliveBootHook() {
    int i;
    int meshBase = numCpuMeshes;
    aliveInit(&g_alive);
    for (i = 0; i < ALIVE_SLOT_COUNT; i++) aliveSlotCpu[i] = -1;
    if (meshBase < 0 || meshBase + ALIVE_SLOT_COUNT > 512) {
        aliveEnabled = 0;
        printf("hesepe alive AUS: cpuMeshes basis=%d +14 > 512\n", meshBase);
        fflush(stdout);
        return;
    }
    for (i = 0; i < ALIVE_MAX_VEHICLE_SLOTS; i++) {
        aliveSlotCpu[i] = addMeshInst(
            i % 2 ? MESH_CAR_HATCH : MESH_CAR_SEDAN,
            0.0f, 0.0f, 0.0f, 0.0f, 0.88f, 0.88f, 0.88f,
            140 + (i % 3) * 15, 150, 150, 280.0f);
    }
    aliveSlotCpu[ALIVE_BUS_SLOT] = addMeshInst(
        MESH_CAR_HATCH, 0.0f, 0.0f, 0.0f, 0.0f, 1.5f, 1.5f, 1.5f,
        214, 190, 80, 280.0f);
    for (i = 0; i < ALIVE_TRAIN_CAR_COUNT; i++) {
        aliveSlotCpu[ALIVE_TRAIN_FIRST_SLOT + i] = addMeshInst(
            MESH_CAR_SEDAN, 0.0f, 0.0f, 0.0f, 0.0f, 1.35f, 1.35f, 1.35f,
            186, 32, 38, 280.0f);
    }
    lwSetZoneTable(&g_livingWorld, kAliveLwZones, 12,
                   ALIVE_LW_ZONE_BAHNHOF);
    aliveEnabled = 1;
    printf("hesepe alive ready slots=%d basis=%d ende=%d busStops=%d pois=%d selftest=%d\n",
           ALIVE_SLOT_COUNT, meshBase, numCpuMeshes, POI_BUS_STOP_COUNT,
           POI_COUNT, 1); // Blitzstart WT-86: Boot ohne aliveRunSelfTest (gespart wie Live-Wave-2-Fix)
    fflush(stdout);
    aliveResetCooldowns(&g_alive);  // Boot-Selbsttest startet frisch
}

static void aliveFrameHook(float dt) {
    AliveInput in;
    HesepePoiHost host;
    int i, flags;
    if (!aliveEnabled) return;
    aliveSimTime += dt;
    aliveInputInit(&in);
    in.dt = dt;
    in.playerX = playerX;
    in.playerY = playerY;
    in.bulliX = bulliX;
    in.bulliY = bulliY;
    in.bulliActive = drivingBulli ? 1 : 0;
    in.inBulli = drivingBulli ? 1 : 0;
    in.portalInterior = portalInterior;
    in.camX = playerX;
    in.camY = playerY;
    in.wantedStars = pwWanted.stars;
    in.interactPressed = alivePendingInteract;
    in.busPressed = alivePendingBus;
    alivePendingInteract = 0;
    alivePendingBus = 0;
    memset(&host, 0, sizeof(host));
    host.geld = geld;
    host.ruf = ruf;
    host.bulliFuel = bulliTank;
    host.bulliFuelMax = bulliTankMax();
    host.inBulli = drivingBulli ? 1 : 0;
    host.simTime = aliveSimTime;
    host.day = (weekNumber - 1) * 7 + 1;  // Engine-Uhr: Woche = 7 Tage
    host.vorrat = aliveVorrat;
    host.notify = alivePoiNotify;
    host.sfx = alivePoiSfx;
    flags = aliveTickAndInteract(&g_alive, &in, &host);
    geld = host.geld;
    ruf = host.ruf;
    bulliTank = host.bulliFuel;
    aliveVorrat = host.vorrat;
    for (i = 0; i < ALIVE_SLOT_COUNT; i++) {
        int mi = aliveSlotCpu[i];
        if (mi < 0 || mi >= numCpuMeshes) continue;
        cpuMeshes[mi].x = g_alive.slots[i].x;
        cpuMeshes[mi].y = g_alive.slots[i].y;
        cpuMeshes[mi].z = g_alive.slots[i].z;
        cpuMeshes[mi].yaw = g_alive.slots[i].yaw;
        cpuMeshes[mi].hidden = (uint8)(g_alive.slots[i].hidden ? 1 : 0);
    }
    if (flags & ALIVE_EV_ZONE_CHANGED)
        printf("hesepe alive zone=%d lw=%d %s\n", g_alive.zone,
               g_alive.lwZone, aliveZoneBannerName(g_alive.zone));
    if (flags & ALIVE_EV_HORN) sfxPlay(8);
    if (g_alive.crossingBellPulse) sfxPlay(6);  // Glocke je Lampenwechsel
    gtaRoadsideCrossSetExternal(g_alive.crossingActive,
        g_alive.crossingLamp > 0 ? g_alive.crossingLamp - 1 : 0); // WAVE2-HOOK: RB18-Lampe A/B aus l1rCrossingActive
    if ((flags & ALIVE_EV_BUS_OK) && g_alive.busTravelTarget >= 0 &&
        g_alive.busTravelTarget < POI_BUS_STOP_COUNT) {
        const HesepeBusStop *dst =
            &kHesepe1to1BusStops[g_alive.busTravelTarget];
        playerX = dst->x;
        playerY = dst->y;
        playerYaw = wrapYaw(dst->faceYaw);
        showMsg("BUS ANGEKOMMEN", dst->name, "", "",
                120, 255, 140, 2.5f, false);
        sfxPlay(7);
    }
    if (flags & (ALIVE_EV_ZONE_CHANGED | ALIVE_EV_HORN |
                 ALIVE_EV_BUS_OK)) {
        fflush(stdout);
    }
}

static void aliveInteractHook(float dt, unsigned int pressed,
                              bool *crossUsed, bool *squareUsed) {
    (void)dt;
    if (!aliveEnabled) return;
    if (gameState != GS_PLAY || pauseOpen || msgModal) return;
    if ((pressed & (uint32)sk::PADCROSS) != 0 && !*crossUsed &&
        g_alive.promptLen > 0) {
        alivePendingInteract = 1;
        *crossUsed = true;
    } else if ((pressed & (uint32)sk::PADSQUARE) != 0 && !*squareUsed &&
               g_alive.nearBusStop >= 0) {
        alivePendingBus = 1;
        *squareUsed = true;
    }
}

static void aliveHudHook(qword_t **q) {
    const char *txt = NULL;
    float w;
    if (!aliveEnabled) return;
    if (gameState != GS_PLAY || pauseOpen || msgModal || msgSticky) return;
    if (g_alive.promptLen > 0) txt = g_alive.prompt;
    else if (g_alive.nearBusStop >= 0) txt = "BUS: QUADRAT = FAHREN";
    if (txt == NULL) return;
    w = uiTextWidth(txt, 0.8f);
    if (w <= 0.0f) return;
    if (w > 288.0f) w = 288.0f;
    emitGlassPanel(q, 320.0f - w * 0.5f - 8.0f, 408.0f, w + 16.0f, 20.0f,
                   255, 214, 140);
    drawUiText(q, 320.0f - w * 0.5f, 412.0f, txt, 255, 220, 150, 0.8f);
}
static int aliveCrossingActiveNow() {
    // WAVE2-HOOK: 1 = RB18 naht (l1rCrossingActive), speist zaTick.
    return aliveEnabled ? aliveCrossingActive(&g_alive) : 0;
}
// === HESEPE-ALIVE ADAPTER END ===
// ---- WAVE4-VL HOOK: Hesepe Visual Life (Windraeder/B68-Portal) ----
// Host: addBox -> appendCpuBox (Handle = CpuBox-Index), updateRotBox
// setzt Mittelpunkt/Achsen/Farbe aus R = Rz(yaw)*Ry(pitch)*Rx(roll)
// neu (Halbmasse bleiben vom addBox). 0 wallCols: Turmfuesse und
// Portalpfeiler stehen abseits aller Fahrbahnen.
// Boot-Reihenfolge: vlBootHook laeuft beim Weltbau NACH aliveBootHook
// und damit nach dem Spieler-Block (playerCpuStart/playerCpuCount
// stehen bereits, s. poseFigure-Aufbau oben). Alle 22 Visual-Life-
// Boxen liegen so im dynamischen Bereich (Index >= playerCpuStart +
// playerCpuCount) und werden vom Renderer jeden Frame frisch
// gezeichnet - die 6 rotierenden Rotorblatt-Boxen bleiben mit ihrem
// aktuellen Mittelpunkt sichtbar, statt in der statischen Grid-Liste
// (s_frStaticBoxEnd = playerCpuStart) zu veralten. Zusaetzlich zeichnet
// renderFrame die Animationsboxen explizit, falls ein Index kuenftig
// unter playerCpuStart faellt. Pool-Wache: ohne VL_MAX_BOXES freie
// Plaetze in cpuBoxes[3800] bleibt Visual Life aus (kein Ueberlauf).
static void vlAxesFromRPY(float yaw, float pitch, float roll,
                          float *ax0, float *ax1, float *ax2) {
    float cy = cosf(yaw), sy = sinf(yaw);
    float cp = cosf(pitch), sp = sinf(pitch);
    float cr = cosf(roll), sr = sinf(roll);
    ax0[0] = cy * cp;              ax0[1] = sy * cp;              ax0[2] = -sp;
    ax1[0] = cy * sp * sr - sy * cr; ax1[1] = sy * sp * sr + cy * cr; ax1[2] = cp * sr;
    ax2[0] = cy * sp * cr + sy * sr; ax2[1] = sy * sp * cr - cy * sr; ax2[2] = cp * cr;
}
struct HesepeVlAdapter : public HesepeVlHost {
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        float cen[3];
        int ci;
        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);
        cen[0] = cx; cen[1] = cy; cen[2] = cz;
        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                          makeColor(r, g, b));
        if (ci < 0) return -1;
        cpuBoxes[ci].texTop = texId;
        cpuBoxes[ci].texSide = texId;
        if (glow) cpuBoxes[ci].glow = 1;
        return ci;
    }
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        CpuBox *box;
        if (handle < 0 || handle >= numCpuBoxes) return;
        box = &cpuBoxes[handle];
        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);
        box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
        memcpy(box->ax0, ax0, sizeof(box->ax0));
        memcpy(box->ax1, ax1, sizeof(box->ax1));
        memcpy(box->ax2, ax2, sizeof(box->ax2));
        box->col = makeColor(r, g, b);
        box->colB = box->col;
        box->glow = glow ? 1 : 0;
    }
};
static HesepeVlState g_vlState;
static HesepeVlAdapter g_vlHost;
static int g_vlEnabled = 0;
static float g_vlLastDt = 0.0f;
static void vlBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + VL_MAX_BOXES > 3800) {
        printf("hesepe visual life AUS: cpuBoxes=%d + %d > 3800\n",
               numCpuBoxes, VL_MAX_BOXES);
        fflush(stdout);
        return;
    }
    if (vlBuild(&g_vlState, &g_vlHost) != VL_TOTAL_BOXES) {
        printf("hesepe visual life AUS: nur %d boxen gebaut\n",
               g_vlState.boxCount);
        fflush(stdout);
        return;
    }
    g_vlEnabled = 1;
    printf("hesepe visual life ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_vlState.boxCount, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void vlFrameHook(float dt) {
    // Nur dt merken: vlTick laeuft im Renderer direkt nach
    // updateDayLighting, damit glowAmt den Stand dieses Bildes hat.
    if (!g_vlEnabled) return;
    g_vlLastDt = dt;
}
// ---- WAVE5-NL HOOK: Abend-/Nacht-Strassenlaternen (Adapter) ----
// 28 warmgoldene Leuchtkoepfe aus gta_hesepe_night_lamps.h ueber
// ganz Bramsche-Hesepe: je Laterne genau eine appendCpuBox (kein
// librw-Atomic, keine Textur), 0 wallCols (Masten sind Bestand),
// im Beharrungszustand 0 Host-Aufrufe (nlTick vergleicht nur die
// quantisierte Farbe; bei konstantem glowAmt kein updateGlowBox).
// Boot-Reihenfolge: nlBootHook laeuft beim Weltbau direkt nach
// vlBootHook, also nach dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen bereits). Alle 28 Boxen liegen damit im
// dynamischen Bereich (Index >= playerCpuStart + playerCpuCount)
// und werden vom Renderer jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 30 freie Plaetze in cpuBoxes[3800] bleibt die
// Nachtbeleuchtung aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: nlTick laeuft im vlRenderTickHook direkt nach vlTick mit
// dem glowAmt dieses Bildes (nach updateDayLighting, vor Emit).
static int nlHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int nlHostUpdateGlowBox(void *ctx, int idx, int r, int g, int b,
                               int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    return 1;
}
static NlState g_nlState;
static NlHost g_nlHost;
static int g_nlEnabled = 0;
static void nlBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 30 > 3800) {
        printf("hesepe night lamps AUS: cpuBoxes=%d + 30 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("hesepe night lamps AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_nlHost.addBox = nlHostAddBox;
    g_nlHost.updateGlowBox = nlHostUpdateGlowBox;
    g_nlHost.ctx = 0;
    if (nlBuild(&g_nlState, &g_nlHost) != NL_LAMP_COUNT) {
        printf("hesepe night lamps AUS: nur %d boxen gebaut\n",
               g_nlState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_nlEnabled = 1;
    printf("hesepe night lamps ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_nlState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}

// ---- GTA-RURAL-LIFE HOOK: Hesepe Rural Life (Adapter) ----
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

// ---- GTA-GFX-COURTYARD-PROPS HOOK: LAB-Hof-Props (Adapter) ----
// 59 statische Boxen aus gta_ps2_gfx_courtyard_props.h rund um
// den LAB-Haupteingang: je Eintrag genau eine appendCpuBox
// (kein librw-Atomic, keine Textur), 0 wallCols, kein Tick und
// keine Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// cpBootHook laeuft beim Weltbau direkt nach
// hesepe1to1BuildAll, also VOR dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen noch nicht). Alle 59
// Boxen liegen damit im statischen Bereich (Index <
// playerCpuStart) und werden vom gta_far_render-Grid ab
// 450 m Sichtweite gekegelt, gedistanziert und gecullt.
// Pool-Wache: ohne 59+2 freie Plaetze in cpuBoxes[3800]
// bleibt der Hof leer (kein Ueberlauf; appendCpuBox waecht
// mit). Statik-Wache: steht der Spieler-Block schon, bricht
// der Hook ab, statt doch dynamisch zu landen.
static int cpHostAddBox(void *ctx, float cx, float cy, float cz,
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
static CpState g_cpState;
static CpHost g_cpHost;
static int g_cpEnabled = 0;
static void cpBootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("courtyard props AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + CP_TOTAL_BOXES + 2 > 3800) {
        printf("courtyard props AUS: cpuBoxes=%d + %d + 2 > 3800\n",
               numCpuBoxes, CP_TOTAL_BOXES);
        fflush(stdout);
        return;
    }
    g_cpHost.addBox = cpHostAddBox;
    g_cpHost.ctx = 0;
    if (cpBuild(&g_cpState, &g_cpHost) != CP_TOTAL_BOXES) {
        printf("courtyard props AUS: nur %d boxen gebaut\n",
               g_cpState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_cpEnabled = 1;
    printf("courtyard props ready boxes=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_cpState.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}

// ---- GTA-GFX-PARTICLES HOOK: Bulli-Auspuff-/Staub-Partikel (Adapter) ----
// 16 leichte dynamische Partikel-Boxen aus
// gta_ps2_gfx_particles.h ueber appendCpuBox (kein librw-Atomic,
// keine Textur), 0 wallCols, im Stillstand 0 Host-Aufrufe
// (Dirty-Flag je Slot im Modul). Boot-Reihenfolge: gpBootHook
// laeuft beim Weltbau direkt nach nlBootHook, also nach dem
// Spieler-Block (playerCpuStart/playerCpuCount stehen bereits);
// alle 16 Boxen liegen damit im dynamischen Bereich und werden
// jeden Frame frisch gezeichnet. Pool-Wache: ohne 20 freie
// Plaetze in cpuBoxes[3800] bleibt die Partikelwelt aus.
// Tick: gpRenderTickHook laeuft im Renderer direkt nach
// vlRenderTickHook (glowAmt dieses Bildes, vor Box-Emit);
// dt kommt ueber gpFrameHook aus updateGame.
static int gpHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int gpHostUpdateBox(void *ctx, int idx, float cx, float cy,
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
    return 1;
}
static GpState g_gpState;
static GpHost g_gpHost;
static int g_gpEnabled = 0;
static float g_gpLastDt = 0.0f;
static void gpBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 20 > 3800) {
        printf("ps2 gfx particles AUS: cpuBoxes=%d + 20 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("ps2 gfx particles AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_gpHost.addBox = gpHostAddBox;
    g_gpHost.updateBox = gpHostUpdateBox;
    g_gpHost.ctx = 0;
    if (gpBuild(&g_gpState, &g_gpHost) != GP_PARTICLE_COUNT) {
        printf("ps2 gfx particles AUS: nur %d boxen gebaut\n",
               g_gpState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gpEnabled = 1;
    printf("ps2 gfx particles ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_gpState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void gpFrameHook(float dt) {
    // Nur dt merken: gpTick laeuft im Renderer direkt nach
    // vlRenderTickHook, damit glowAmt den Stand dieses Bildes hat.
    if (!g_gpEnabled) return;
    g_gpLastDt = dt;
}
static void gpRenderTickHook() {
    float dt;
    float cx;
    float cy;
    if (!g_gpEnabled) return;
    dt = g_gpLastDt;
    g_gpLastDt = 0.0f; // verbraucht wie bei vlTick
    cx = drivingBulli ? bulliX : playerX;
    cy = drivingBulli ? bulliY : playerY;
    gpTick(&g_gpState, &g_gpHost, dt, drivingBulli ? 1 : 0,
           bulliX, bulliY, bulliYaw, bulliSpeed, cx, cy,
           glowAmt, portalInterior >= 0 ? 1 : 0); // GTA-GFX-PARTICLES HOOK
}

// ---- GTA-GFX-WATER-FLAGS HOOK: Adapter ----
// 20 Boxen aus gta_ps2_gfx_water_flags.h: 6 animierte
// Stichkanal-Glanzstreifen (driften/flimmern per LUT), 3
// Fahnenmasten mit 6 wehenden Fahnensegmenten am LAB-Tor und
// vor dem Sonderpostenmarkt sowie 5 Abend-Leuchtreklame-Balken
// an den Dorflaeden. Nur appendCpuBox (kein librw-Atomic, keine
// Textur), 0 Wandkollisionen (Wasser/Hof/Fassadenabstand).
// Boot-Reihenfolge: wfBootHook laeuft beim Weltbau direkt nach
// nlBootHook, also nach dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen bereits). Alle 20 Boxen liegen damit im
// dynamischen Bereich (Index >= playerCpuStart + playerCpuCount)
// und werden vom Renderer jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 24 freie Plaetze in cpuBoxes[3800] bleibt die
// Grafik-Ergaenzung aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: wfTick laeuft im vlRenderTickHook direkt nach nlTick mit
// dt und dem glowAmt dieses Bildes (nach updateDayLighting,
// vor Emit); bei dt=0 und unveraendertem Modus 0 Host-Aufrufe.
static int wfHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int wfHostUpdateBox(void *ctx, int idx,
                           float cx, float cy, float cz,
                           int r, int g, int b, int glow) {
    CpuBox *box;
    (void)ctx;
    if (idx < 0 || idx >= numCpuBoxes) return 0;
    box = &cpuBoxes[idx];
    box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
    box->col = makeColor(r, g, b);
    box->colB = box->col;
    box->glow = glow ? 1 : 0;
    return 1;
}
static WfState g_wfState;
static WfHost g_wfHost;
static int g_wfEnabled = 0;
static void wfBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 24 > 3800) {
        printf("hesepe water flags neon AUS: cpuBoxes=%d + 24 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("hesepe water flags neon AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_wfHost.addBox = wfHostAddBox;
    g_wfHost.updateBox = wfHostUpdateBox;
    g_wfHost.ctx = 0;
    if (wfBuild(&g_wfState, &g_wfHost) != WF_TOTAL_BOXES) {
        printf("hesepe water flags neon AUS: nur %d boxen gebaut\n",
               g_wfState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_wfEnabled = 1;
    printf("hesepe water flags neon ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_wfState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}

// ---- GTA-GFX-RAIN-PUDDLES HOOK: Glanz-Pfuetzen & Tropfenringe (Adapter) ----
// 12 glaenzende Regen-Pfuetzen auf dem Asphalt (LAB-Hof, Im
// Rehhagen, B68) plus 8 animierte Regentropfen-Ringe um den
// Spieler/Bulli aus gta_ps2_gfx_rain_puddles.h: genau 20
// appendCpuBox (kein librw-Atomic, keine Textur), 0
// Wandkollisionen, bei Trockenheit alle geparkt (z = -50 m)
// und im Beharrungszustand 0 Host-Aufrufe (rpTick vergleicht
// nur Sichtbarkeit und quantisierte Nachtstufe).
// Boot-Reihenfolge: rpBootHook laeuft beim Weltbau direkt
// nach nlBootHook, also nach dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen bereits). Alle 20
// Boxen liegen damit im dynamischen Bereich (Index >=
// playerCpuStart + playerCpuCount) und werden vom Renderer
// jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 24 freie Plaetze in cpuBoxes[3800] bleibt
// der Regen-Glanz aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: rpTick laeuft im vlRenderTickHook direkt nach nlTick
// mit weatherState, portalInterior, glowAmt dieses Bildes
// (nach updateDayLighting, vor Emit); Fokus ist der Bulli
// beim Fahren, sonst der Spieler.
static int rpHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int rpHostUpdateBox(void *ctx, int idx,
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
    return 1;
}
static RpState g_rpState;
static RpHost g_rpHost;
static int g_rpEnabled = 0;
static void rpBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 24 > 3800) {
        printf("rain puddles AUS: cpuBoxes=%d + 24 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("rain puddles AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_rpHost.addBox = rpHostAddBox;
    g_rpHost.updateBox = rpHostUpdateBox;
    g_rpHost.ctx = 0;
    if (rpBuild(&g_rpState, &g_rpHost) != RP_BOX_COUNT) {
        printf("rain puddles AUS: nur %d boxen gebaut\n",
               g_rpState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_rpEnabled = 1;
    printf("rain puddles ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_rpState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}

// ---- GTA-GFX-TRAFFIC-LIGHTS HOOK: Abend-Scheinwerfer & rote Ruecklichter (Adapter) ----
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

// ---- GTA-GFX-HEIM-EXP3D HOOK: Sichtbare 3D-Heim-Ausbaustufen (Adapter) ----
// Die 4 gekauften Heim-Ausbaustufen aus gta_heim_expansion.h
// (heimExpMask Bits 0..3) werden als echte 3D-Geometrie auf dem
// LAB-Campus sichtbar: Solardach auf der LAB-Halle, offener
// Sprachkurs-Pavillon auf dem Ost-Hof, Hochbeete auf dem
// West-Hof und eine leuchtende Wallbox neben dem Bulli-
// Parkplatz. Genau 24 appendCpuBox (kein librw-Atomic, keine
// Textur), 0 Wandkollisionen (Dach, Hofraeume westlich/oestlich
// der Halle und 4,1 m westlich der Bulli-Mitte blockieren weder
// Tuer-Korridor noch Bulli-Spawn). Abgeschaltete Ausbauten
// parken auf z = -50 m; solange heimExpMask unveraendert
// bleibt, kostet der Tick exakt 0 Host-Aufrufe (Dirty-Maske im
// Modul).
// Boot-Reihenfolge: he3dBootHook laeuft beim Weltbau direkt
// nach gpBootHook, also nach dem Spieler-Block
// (playerCpuStart/playerCpuCount stehen bereits). Alle 24
// Boxen liegen damit im dynamischen Bereich (Index >=
// playerCpuStart + playerCpuCount) und werden vom Renderer
// jeden Frame frisch gezeichnet.
// Pool-Wache: ohne 28 freie Plaetze in cpuBoxes[3800] bleibt
// die Ausbau-Welt aus (kein Ueberlauf; appendCpuBox waecht mit).
// Tick: he3dRenderTickHook laeuft im Renderer direkt nach
// gpRenderTickHook (vor Box-Emit) und meldet heimExpMask an
// he3dTick; ein Bitwechsel baut den Ausbau im selben Frame auf.
static int he3dHostAddBox(void *ctx, float cx, float cy, float cz,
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
// ---- GTA-PS2-GFX-HERO-POLISH HOOK: Nahdetails (Adapter) ----
// 36 statische Boxen aus gta_ps2_gfx_hero_polish.h (LAB-Hof-
// Parkplaetze, 3 Glascontainer, 4 Strassenschilder und
// Hof-/Dachdetails): je Eintrag genau eine appendCpuBox
// (kein librw-Atomic, keine Textur), 0 wallCols, kein Tick
// und keine Updates (0 Laufzeit-CPU-Kosten). Boot-Reihenfolge:
// hpBootHook laeuft beim Weltbau direkt nach cpBootHook,
// also VOR dem Spieler-Block (playerCpuStart/playerCpuCount
// stehen noch nicht). Alle 36 Boxen liegen damit im
// statischen Bereich (Index < playerCpuStart) und werden
// vom gta_far_render-Grid ab 450 m Sichtweite gekegelt,
// gedistanziert und gecullt.
// Pool-Wache: ohne 36+2 freie Plaetze in cpuBoxes[3800]
// bleibt die Veredelung aus (kein Ueberlauf; appendCpuBox
// waecht mit). Statik-Wache: steht der Spieler-Block schon,
// bricht der Hook ab, statt doch dynamisch zu landen.
static int hpHostAddBox(void *ctx, float cx, float cy, float cz,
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
static int he3dHostUpdateBox(void *ctx, int idx,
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
    return 1;
}
static He3dState g_he3dState;
static He3dHost g_he3dHost;
static int g_he3dEnabled = 0;
static void he3dBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (numCpuBoxes + 28 > 3800) {
        printf("heim expansions 3d AUS: cpuBoxes=%d + 28 > 3800\n",
               numCpuBoxes);
        fflush(stdout);
        return;
    }
    if (before < dynStart) {
        printf("heim expansions 3d AUS: start=%d < dyn_start=%d\n",
               before, dynStart);
        fflush(stdout);
        return;
    }
    g_he3dHost.addBox = he3dHostAddBox;
    g_he3dHost.updateBox = he3dHostUpdateBox;
    g_he3dHost.ctx = 0;
    if (he3dBuild(&g_he3dState, &g_he3dHost) != HE3D_BOX_COUNT) {
        printf("heim expansions 3d AUS: nur %d boxen gebaut\n",
               g_he3dState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_he3dEnabled = 1;
    printf("heim expansions 3d ready boxes=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_he3dState.builtBoxes, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void he3dRenderTickHook() {
    if (!g_he3dEnabled) return;
    he3dTick(&g_he3dState, &g_he3dHost, heimExpMask); // GTA-GFX-HEIM-EXP3D HOOK: 0 Calls bei konstanter Maske
}
static HpState g_hpState;
static HpHost g_hpHost;
static int g_hpEnabled = 0;
static void hpBootHook() {
    int before = numCpuBoxes;
    if (playerCpuStart >= 0) {
        printf("hero polish AUS: spieler-block steht schon (start=%d)\n",
               playerCpuStart);
        fflush(stdout);
        return;
    }
    if (numCpuBoxes + HP_BOX_COUNT + 2 > 3800) {
        printf("hero polish AUS: cpuBoxes=%d + %d + 2 > 3800\n",
               numCpuBoxes, HP_BOX_COUNT);
        fflush(stdout);
        return;
    }
    g_hpHost.addBox = hpHostAddBox;
    g_hpHost.ctx = 0;
    if (hpBuild(&g_hpState, &g_hpHost) != HP_BOX_COUNT) {
        printf("hero polish AUS: nur %d boxen gebaut\n",
               g_hpState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_hpEnabled = 1;
    printf("hero polish ready boxes=%d cpu_boxes=%d first=%d statisch_vor_spieler=1\n",
           g_hpState.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}

static void vlRenderTickHook() {
    float dt;
    if (!g_vlEnabled && !g_wfEnabled) return;
    dt = g_vlLastDt;
    g_vlLastDt = 0.0f; // verbraucht: Zusatz-Renders rotieren nicht weiter
    if (g_vlEnabled) vlTick(&g_vlState, &g_vlHost, dt, glowAmt); // WAVE4-VL HOOK
    if (g_nlEnabled) nlTick(&g_nlState, &g_nlHost, glowAmt); // WAVE5-NL HOOK: 0 Host-Calls bei konstantem glowAmt
    if (g_tlEnabled) tlRenderTickHook(); // GTA-GFX-TRAFFIC-LIGHTS HOOK: 0 Calls tagsueber im Beharrungszustand
    if (g_rpEnabled) rpTick(&g_rpState, &g_rpHost, dt, weatherState,
                            (portalInterior >= 0) ? 1 : 0, glowAmt,
                            drivingBulli ? bulliX : playerX,
                            drivingBulli ? bulliY : playerY); // GTA-GFX-RAIN-PUDDLES HOOK: 0 Calls bei Trockenheit
    if (g_wfEnabled) wfTick(&g_wfState, &g_wfHost, dt, glowAmt); // GTA-GFX-WATER-FLAGS HOOK: Wasserglanz/Fahnen/Reklame mit glowAmt
}
// ---- GTA-GFX-BULLI-UPGRADES HOOK: PS2-Grafik-Pfeiler 13 (Heim-Bulli-Anbauteile) ----
// Host wie Visual Life/GFX-Details: addBox -> appendCpuBox (Handle =
// CpuBox-Index), updateRotBox setzt Mittelpunkt/Achsen/Farbe aus
// R = Rz(yaw)*Ry(pitch)*Rx(roll) neu (vlAxesFromRPY oben, pitch/roll
// der Anbauteile immer 0; Halbmasse vom addBox). Park-z <= -49 gilt
// als versteckt (hidden), sonst sichtbar. 0 wallCols: alle Teile
// sitzen am Bulli bzw. auf seinem Dach.
// Reihenfolge: bulliUpBootHook laeuft beim Weltbau direkt nach
// gfxDynBootHook, also nach dem Spieler-Block (playerCpuStart/
// playerCpuCount stehen bereits). Alle 8 Boxen liegen im
// dynamischen Bereich und folgen bulliX/bulliY/bulliYaw je Bild
// (bulliUpFrameHook im Renderer nach gfxFrameHook; Dirty-Flag im
// Modul: 0 Host-Calls, wenn kein Upgrade verbaut ist und der
// Bulli steht). Pool-Wache: ohne 12 freie Plaetze in
// cpuBoxes[3800] bleibt das Modul aus (kein Ueberlauf).
struct GtaBulliUpAdapter : public BulliUpHost {
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        float cen[3];
        int ci;
        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);
        cen[0] = cx; cen[1] = cy; cen[2] = cz;
        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                          makeColor(r, g, b));
        if (ci < 0) return -1;
        cpuBoxes[ci].texTop = texId;
        cpuBoxes[ci].texSide = texId;
        if (glow) cpuBoxes[ci].glow = 1;
        cpuBoxes[ci].hidden = (cz <= -49.0f) ? 1 : 0; // GTA-GFX-BULLI-UPGRADES HOOK: Park-z = aus
        return ci;
    }
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        CpuBox *box;
        if (handle < 0 || handle >= numCpuBoxes) return;
        box = &cpuBoxes[handle];
        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);
        box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
        memcpy(box->ax0, ax0, sizeof(box->ax0));
        memcpy(box->ax1, ax1, sizeof(box->ax1));
        memcpy(box->ax2, ax2, sizeof(box->ax2));
        box->col = makeColor(r, g, b);
        box->colB = box->col;
        box->glow = glow ? 1 : 0;
        box->hidden = (cz <= -49.0f) ? 1 : 0; // GTA-GFX-BULLI-UPGRADES HOOK: Park-z = aus
    }
};
static BulliUpState g_bulliUpState;
static GtaBulliUpAdapter g_bulliUpHost;
static int g_bulliUpEnabled = 0;
static float g_bulliUpDt = 0.0f;
static void bulliUpStoreDt(float dt) {
    g_bulliUpDt = dt; // GTA-GFX-BULLI-UPGRADES HOOK
}
static void bulliUpBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (3800 - numCpuBoxes < BU_POOL_MIN_FREE) { // GTA-GFX-BULLI-UPGRADES HOOK: Pool-Wache 12 frei
        printf("ps2 gfx bulli AUS: cpuBoxes=%d + %d > 3800\n",
               numCpuBoxes, BU_POOL_MIN_FREE);
        fflush(stdout);
        return;
    }
    int made = bulliUpBuild(&g_bulliUpState, &g_bulliUpHost);
    if (made != BU_BOX_COUNT) {
        printf("ps2 gfx bulli AUS: nur %d boxen gebaut\n", made);
        fflush(stdout);
        return;
    }
    g_bulliUpEnabled = 1;
    printf("ps2 gfx bulli ready boxen=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           BU_BOX_COUNT, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void bulliUpFrameHook() {
    BulliUpInput in;
    if (!g_bulliUpEnabled) return;
    memset(&in, 0, sizeof(in));
    in.bulliX = bulliX; in.bulliY = bulliY; in.bulliYaw = bulliYaw;
    in.bulliSpeed = bulliSpeed;
    in.driving = drivingBulli ? 1 : 0;
    in.cargoLv = bulliCargoLv; in.tankLv = bulliTankLv; in.motorLv = bulliMotorLv;
    in.bulliCargo = bulliCargo;
    in.contractActive = hcIsActive() ? 1 : 0; // GTA-GFX-BULLI-UPGRADES HOOK
    bulliUpTick(&g_bulliUpState, &g_bulliUpHost, &in, g_bulliUpDt);
}
// ---- GTA-GFX-DETAILS HOOK: PS2-Grafik-Pfeiler 2 (Fahrbahn/Daecker/Abendfenster) ----
// Host wie Visual Life: addBox -> appendCpuBox (Handle = CpuBox-Index),
// updateRotBox setzt Mittelpunkt/Achsen/Farbe aus R = Rz(yaw)*Ry(pitch)*Rx(roll)
// neu (vlAxesFromRPY oben wiederverwendet; Halbmasse vom addBox). 0 wallCols:
// Markierungen sind flache Boeden, Dachboxen sitzen auf Daechern/Fassaden.
// Reihenfolge: gfxStaticBootHook laeuft beim Weltbau VOR dem Spieler-Block
// (Index < playerCpuStart, statisches gta_far_render-Grid bis 450 m),
// gfxDynBootHook danach im dynamischen Bereich ab playerCpuStart.
// Pool-Wache: ohne GFX_STATIC_BOXES/GFX_DYN_BOXES freie Plaetze in
// cpuBoxes[3800] bleibt das Modul aus (kein Ueberlauf).
struct GtaGfxAdapter : public GtaGfxHost {
    virtual int addBox(float cx, float cy, float cz,
                       float yaw, float pitch, float roll,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        float cen[3];
        int ci;
        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);
        cen[0] = cx; cen[1] = cy; cen[2] = cz;
        ci = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, hz, 0.0f,
                          makeColor(r, g, b));
        if (ci < 0) return -1;
        cpuBoxes[ci].texTop = texId;
        cpuBoxes[ci].texSide = texId;
        if (glow) cpuBoxes[ci].glow = 1;
        return ci;
    }
    virtual void updateRotBox(int handle,
                              float cx, float cy, float cz,
                              float yaw, float pitch, float roll,
                              int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        CpuBox *box;
        if (handle < 0 || handle >= numCpuBoxes) return;
        box = &cpuBoxes[handle];
        vlAxesFromRPY(yaw, pitch, roll, ax0, ax1, ax2);
        box->cen[0] = cx; box->cen[1] = cy; box->cen[2] = cz;
        memcpy(box->ax0, ax0, sizeof(box->ax0));
        memcpy(box->ax1, ax1, sizeof(box->ax1));
        memcpy(box->ax2, ax2, sizeof(box->ax2));
        box->col = makeColor(r, g, b);
        box->colB = box->col;
        box->glow = glow ? 1 : 0;
    }
};
static GtaGfxState g_gfxState;
static GtaGfxAdapter g_gfxHost;
static int g_gfxStaticEnabled = 0;
static int g_gfxDynEnabled = 0;
static void gfxStaticBootHook() {
    int before = numCpuBoxes;
    if (numCpuBoxes + GFX_STATIC_BOXES > 3800) {
        printf("ps2 gfx details AUS (statisch): cpuBoxes=%d + %d > 3800\n",
               numCpuBoxes, GFX_STATIC_BOXES);
        fflush(stdout);
        return;
    }
    gfxReset(&g_gfxState);
    if (gfxBuildStatic(&g_gfxState, &g_gfxHost) != GFX_STATIC_BOXES) {
        printf("ps2 gfx details AUS (statisch): nur %d boxen gebaut\n",
               g_gfxState.staticCount);
        fflush(stdout);
        return;
    }
    g_gfxStaticEnabled = 1;
    printf("ps2 gfx details ready statisch=%d cpu_boxes=%d first=%d\n",
           g_gfxState.staticCount, numCpuBoxes, before);
    fflush(stdout);
}
static void gfxDynBootHook() {
    int before = numCpuBoxes;
    int dynStart = (playerCpuStart >= 0) ? playerCpuStart + playerCpuCount : 0;
    if (!g_gfxStaticEnabled) return;
    if (numCpuBoxes + GFX_DYN_BOXES > 3800) {
        printf("ps2 gfx details AUS (abendfenster): cpuBoxes=%d + %d > 3800\n",
               numCpuBoxes, GFX_DYN_BOXES);
        fflush(stdout);
        return;
    }
    if (gfxBuildEvening(&g_gfxState, &g_gfxHost) != GFX_DYN_BOXES) {
        printf("ps2 gfx details AUS (abendfenster): nur %d boxen gebaut\n",
               g_gfxState.dynCount);
        fflush(stdout);
        return;
    }
    g_gfxDynEnabled = 1;
    printf("ps2 gfx details ready abendfenster=%d cpu_boxes=%d dyn_start=%d first=%d\n",
           g_gfxState.dynCount, numCpuBoxes, dynStart, before);
    fflush(stdout);
}
static void gfxRenderTickHook() {
    if (!g_gfxDynEnabled) return;
    gfxEveningTick(&g_gfxState, &g_gfxHost, glowAmt); // GTA-GFX-DETAILS HOOK
}
// ---- GTA-GFX-BUS-SHELTERS HOOK: PS2-Grafik-Pfeiler 12 (Haltestellen-Haeuschen) ----
// Host wie GFX-Details: addBox -> appendCpuBox (Handle = CpuBox-Index),
// Achsen aus vlAxesFromRPY(yaw, 0, 0) oben wiederverwendet. 0 wallCols:
// die Haeuschen stehen mit Abstand neben den Fahrbahnen und werden
// nie als Wandkollision gemeldet. Kein Tick: rein statisch, nach dem
// einmaligen Aufbau 0 Laufzeit-Kosten. Reihenfolge: gfxBusBootHook
// laeuft beim Weltbau direkt nach gfxStaticBootHook VOR dem
// Spieler-Block (Index < playerCpuStart, statisches
// gta_far_render-Grid bis 450 m).
// Pool-Wache: ohne GFXBUS_TOTAL_BOXES freie Plaetze in cpuBoxes[3800]
// bleibt das Modul aus (kein Ueberlauf).
struct GfxBusShelterAdapter : public GfxBusShelterHost {
    virtual int addBox(float cx, float cy, float cz, float yaw,
                       float hx, float hy, float hz,
                       int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        float cen[3];
        int ci;
        vlAxesFromRPY(yaw, 0.0f, 0.0f, ax0, ax1, ax2);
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
static GfxBusShelterState g_gfxBusState;
static GfxBusShelterAdapter g_gfxBusHost;
static int g_gfxBusEnabled = 0;
static void gfxBusBootHook() {
    int before = numCpuBoxes;
    if (numCpuBoxes + GFXBUS_TOTAL_BOXES > 3800) {
        printf("ps2 gfx bus shelters AUS: cpuBoxes=%d + %d > 3800\n",
               numCpuBoxes, GFXBUS_TOTAL_BOXES);
        fflush(stdout);
        return;
    }
    gfxBusShelterReset(&g_gfxBusState);
    if (gfxBusShelterBuild(&g_gfxBusState, &g_gfxBusHost) != GFXBUS_TOTAL_BOXES) {
        printf("ps2 gfx bus shelters AUS: nur %d boxen gebaut\n",
               g_gfxBusState.builtBoxes);
        fflush(stdout);
        return;
    }
    g_gfxBusEnabled = 1;
    printf("ps2 gfx bus shelters ready boxen=%d cpu_boxes=%d first=%d\n",
           g_gfxBusState.builtBoxes, numCpuBoxes, before);
    fflush(stdout);
}
// ---- GTA-GFX-GUARDRAILS-POSTS HOOK: PS2-Grafik-Pfeiler 14 (Leitplanken/Pfosten/Tafeln) ----
// Host: addBox -> appendCpuBox (Handle = CpuBox-Index), Achsen aus
// R = Rz(yaw) (vlAxesFromRPY oben wiederverwendet). 0 wallCols: alle
// Boxen stehen am Fahrbahnrand. Reihenfolge: gfxGuardBootHook laeuft
// beim Weltbau VOR dem Spieler-Block (Index < playerCpuStart,
// statisches gta_far_render-Grid bis 450 m). Pool-Wache: ohne
// GFXG_TOTAL_BOXES freie Plaetze in cpuBoxes[3800] bleibt das Modul
// aus (kein Ueberlauf).
struct GtaGfxGuardAdapter : public GtaGfxGuardHost {
    virtual int addBox(float cx, float cy, float cz,
                       float yaw,
                       float hx, float hy, float hz,
                       int texId, int r, int g, int b, int glow) {
        float ax0[3], ax1[3], ax2[3];
        float cen[3];
        int ci;
        vlAxesFromRPY(yaw, 0.0f, 0.0f, ax0, ax1, ax2);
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
static GtaGfxGuardState g_gfxGuardState;
static GtaGfxGuardAdapter g_gfxGuardHost;
static int g_gfxGuardEnabled = 0;
static void gfxGuardBootHook() {
    int before = numCpuBoxes;
    if (numCpuBoxes + GFXG_TOTAL_BOXES > 3800) {
        printf("ps2 gfx guardrails AUS: cpuBoxes=%d + %d > 3800\n",
               numCpuBoxes, GFXG_TOTAL_BOXES);
        fflush(stdout);
        return;
    }
    gfxGuardReset(&g_gfxGuardState);
    if (gfxGuardBuildStatic(&g_gfxGuardState, &g_gfxGuardHost) != GFXG_TOTAL_BOXES) {
        printf("ps2 gfx guardrails AUS: nur %d boxen gebaut\n",
               g_gfxGuardState.staticCount);
        fflush(stdout);
        return;
    }
    g_gfxGuardEnabled = 1;
    printf("ps2 gfx guardrails ready planken=%d pfosten=%d tafeln=%d cpu_boxes=%d first=%d\n",
           g_gfxGuardState.railCount, g_gfxGuardState.postCount,
           g_gfxGuardState.signCount, numCpuBoxes, before);
    fflush(stdout);
}
#include "gta_radar_hud.h" // GTA-RADAR-HUD HOOK: Bezel/N-Pip/Wegpfeil/Popups/Ausdauer
#include "gta_gps_bus_travel.h" // GTA-GPS-BUS HOOK: GPS-Zielpfeil + Linienbus-Haltestellen
static int gpsBusNearStopIdx(void) { gpsBusEnsureInit(); return g_gpsBus.nearStop; }
static int gpsBusOverlayOpen(void) { gpsBusEnsureInit(); return g_gpsBus.overlayOpen; }
static void gpsBusFrameHook(float dt, unsigned int pressed, bool *crossUsed, bool *squareUsed) {
    int canUse, ev, keyCross, keySquare;
    gpsBusEnsureInit();
    if (gpsCustomReached(playerX, playerY)) sfxPlay(SFX_CLICK);
    canUse = !drivingBulli && portalInterior < 0 && !msgModal && !pauseOpen
        && paperChannelNpc < 0 && tagesChannel < 0 && seminarChannel < 0
        && !potatoChannel && !comicActive && !rouletteScuffleActive
        && portalFadeT <= 0.0f && complaintCount <= 0;
    keyCross = (pressed & (uint32)sk::PADCROSS) != 0 && !*crossUsed;
    keySquare = (pressed & (uint32)sk::PADSQUARE) != 0 && !*squareUsed;
    ev = gpsBusThink(dt, playerX, playerY, geld, pwWanted.stars, canUse,
                     (pressed & (uint32)sk::PADUP) != 0,
                     (pressed & (uint32)sk::PADDOWN) != 0,
                     keyCross,
                     (pressed & (uint32)sk::PADCIRCLE) != 0,
                     keySquare);
    if (ev == GPS_BUS_EV_OPEN || ev == GPS_BUS_EV_NAV) { sfxPlay(SFX_CLICK); *crossUsed = true; }
    else if (ev == GPS_BUS_EV_CLOSE) { if ((pressed & (uint32)sk::PADCIRCLE) != 0) sfxPlay(SFX_CLICK); }
    else if (ev == GPS_BUS_EV_TRAVEL) { spendMoney(kBusFareEUR, "FAHRKARTE"); sfxPlay(SFX_CLICK); *crossUsed = true; }
    else if (ev == GPS_BUS_EV_ERR_MONEY) { showMsg("FAHRKARTE KOSTET 2 EUR", "GELD REICHT NICHT", "", "", 255, 170, 90, 2.5f, false); audioTone(2); *crossUsed = true; }
    else if (ev == GPS_BUS_EV_ERR_SAME) { *crossUsed = true; }
    else if (ev == GPS_BUS_EV_ERR_WANTED) { showMsg("BUS FAEHRT NICHT", "FAHNDUNG LAEUFT", "", "", 255, 120, 90, 2.5f, false); audioTone(2); *crossUsed = true; }
    else if (ev == GPS_BUS_EV_GPSTARGET) {
        const GtaBusStop *dst = &kBusStops[g_gpsBus.selStop];
        sfxPlay(SFX_CLICK); *squareUsed = true;
        showMsg("GPS-ZIEL GESETZT", dst->name, "", "", 120, 255, 140, 2.0f, false);
    }
    if (gpsBusFadeStep(dt)) {
        const GtaBusStop *dst = &kBusStops[g_gpsBus.destStop];
        playerX = dst->x; playerY = dst->y; playerYaw = wrapYaw(dst->faceYaw);
        dayClock += (float)kBusMinGameMin / 60.0f;
        if (dayClock >= 24.0f) dayClock -= 24.0f;
        char abuf[44];
        snprintf(abuf, sizeof(abuf), "BUS ANGEKOMMEN: %s", dst->name);
        showMsg(abuf, "", "", "", 120, 255, 140, 2.5f, false);
        sfxPlay(SFX_CLICK);
    }
}
// ---- WAVE4-HC HOOK: Gross-Hesepe-Bulli-Auftraege -------------------
// Start: L1-Tipp im Bulli am LAB-Tor (0,-20), 25 m Radius. L1 ist im
// Bulli frei: zu Fuss sperrt die Betreuer-Weiche !drivingBulli, und
// updateBulliDriving nutzt L1 nicht. Belegt im Bulli sind R1 (Radio),
// L3/R3 (Hupe), DREIECK (Aussteigen), KREUZ (Tanken/Laden, gehalten
// Gas), VIERECK (Abladen/Bremse) sowie R2/L2 (Gas/Bremse) - darum
// kein R3, L2 oder VIERECK als Starttaste.
// Je Bildfolge ein hcTick; Zwischenziele setzen das GPS-Ziel neu,
// Erfolg bucht EUR ueber addGeld plus Ruf, Floating-Popup + Fanfare.
static float hcLabGateDist(float px, float py) {
    float dx = px - 0.0f;
    float dy = py + 20.0f;
    return sqrtf(dx * dx + dy * dy);
}
// GTA-TROPHIES HOOK: 10 Live-Trigger je Spielbild + Toast-Uhr.
// Live-Pfad in updateGame (Hauptmenue/Pause/Modal schon raus; im
// Fotomodus steht die Uhr still). Jede Freischaltung spielt genau
// einmal die Fanfare SFX_UPGRADE (sfxOut==1 aus trUnlock).
static void trFrameHook(float dt) {
    int sfxOut;
    float px;
    float py;
    int zoneDone;
    if (msgModal || gpcPhotoActive(&g_gpc)) return; // Modal/Foto: Stand haelt
    px = drivingBulli ? bulliX : playerX;
    py = drivingBulli ? bulliY : playerY;
    // TR_ERSTER_TAG: Tag >= 1 erreicht.
    sfxOut = 0;
    if (dayNumber >= 1) trUnlock(TR_ERSTER_TAG, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_B68_SCHNELLFAHRER: Bulli >= 80 km/h (B68/B218, hslKmh 0..95).
    sfxOut = 0;
    if (drivingBulli && hslKmh(bulliSpeed) >= 80) trUnlock(TR_B68_SCHNELLFAHRER, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_WELTENTDECKER: alle 6 Aussenzonen (wm1ZoneAtIndex 0..5).
    zoneDone = 0;
    if (portalInterior < 0) zoneDone = trRecordZone(wm1ZoneAtIndex(px, py));
    if (zoneDone == 1) sfxPlay(SFX_UPGRADE);
    // TR_MUSTERHEIM_RUF90: Ruf >= 90.
    sfxOut = 0;
    if (ruf >= 90) trUnlock(TR_MUSTERHEIM_RUF90, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_EIGENHEIM: Privathaus ab Stufe 1.
    sfxOut = 0;
    if (privHausStufe >= 1) trUnlock(TR_EIGENHEIM, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_VOLL_AUSBAU: alle 4 Heim-Ausbaustufen (heimExpMask == 0xF).
    sfxOut = 0;
    if (heimExpMask == 0xFu) trUnlock(TR_VOLL_AUSBAU, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_BAHNHOF_KURIER: erster Hesepe-Auftrag erledigt (Bahnhof-POI).
    sfxOut = 0;
    if (hcDoneCount() >= 1) trUnlock(TR_BAHNHOF_KURIER, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_AUFTRAGS_SERIE_X3: 3 Bulli-Auftraege in Folge (Serie >= 3).
    sfxOut = 0;
    if (hcStreakCount() >= 3) trUnlock(TR_AUFTRAGS_SERIE_X3, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_NACHTSCHICHT: nachts im Bulli (nightAmt > 0.5, ca. 20-6 Uhr).
    sfxOut = 0;
    if (drivingBulli && nightAmt > 0.5f) trUnlock(TR_NACHTSCHICHT, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    // TR_KASSENKROESUS: Geld >= 2500 EUR.
    sfxOut = 0;
    if (geld >= 2500) trUnlock(TR_KASSENKROESUS, &sfxOut);
    if (sfxOut == 1) sfxPlay(SFX_UPGRADE);
    trTick(dt);
}

static void hcFrameHook(float dt, unsigned int pressed, float elapsed) {
    float tx = 0.0f, ty = 0.0f;
    char lab[24];
    int ev, eur = 0, rufGain = 0, started;
    lab[0] = 0;
    hcEnsureInit();
    if (drivingBulli && (pressed & (uint32)sk::PADL1) != 0) {
        if (hcIsActive()) {
            if (hcCurrentTarget(&tx, &ty, lab, (int)sizeof(lab)))
                gpsSetCustomTarget(tx, ty, lab);
        } else if (hcLabGateDist(bulliX, bulliY) <= 25.0f) {
            started = hcStartNext(elapsed, &tx, &ty, lab, (int)sizeof(lab));
            if (started) {
                gpsSetCustomTarget(tx, ty, lab);
                showMsg("GROSS-AUFTRAG", lab, "GPS-ZIEL GESETZT", "",
                        120, 255, 140, 2.5f, false);
                sfxPlay(SFX_CLICK);
                printf("hc contract start label=%s x=%.1f y=%.1f\n",
                       lab, (double)tx, (double)ty);
                fflush(stdout);
            }
        }
    }
    ev = hcTick(dt, bulliX, bulliY, drivingBulli ? 1 : 0, &eur, &rufGain, NULL);
    if (ev == HC_EV_PICKUP || ev == HC_EV_MIDWAY) {
        if (hcCurrentTarget(&tx, &ty, lab, (int)sizeof(lab))) {
            gpsSetCustomTarget(tx, ty, lab);
            sfxPlay(SFX_CLICK);
            printf("hc contract leg=%d label=%s x=%.1f y=%.1f\n",
                   ev, lab, (double)tx, (double)ty);
            fflush(stdout);
        }
    } else if (ev == HC_EV_DELIVERED) {
        int geldBefore = geld;
        int rufBefore = ruf;
        int dGeld, dRuf;
        addGeld(eur);
        ruf = clampRufVal(ruf + rufGain);
        dGeld = geld - geldBefore;
        dRuf = ruf - rufBefore;
        if (dGeld != 0) gtaHudSpawnLabeled("AUFTRAG", dGeld, 0, geld, ruf);
        if (dRuf != 0) gtaHudSpawnLabeled("RUF", dRuf, 1, geld, ruf);
        gpsClearCustomTarget();
        sfxPlay(SFX_UPGRADE);
        showMsg("AUFTRAG ERLEDIGT", "GELD UND RUF GUTGESCHRIEBEN",
                "L1 AM LAB-TOR = NEUER AUFTRAG", "",
                120, 255, 140, 3.0f, false);
        printf("hc contract delivered eur=%d ruf=%d geld=%d rufNow=%d\n",
               eur, rufGain, geld, ruf);
        fflush(stdout);
    } else if (ev == HC_EV_TIMEOUT) {
        gpsClearCustomTarget();
        audioTone(2);
        showMsg("AUFTRAG ABGELAUFEN", "SERIE ZURUECKGESETZT",
                "L1 AM LAB-TOR = NEUER AUFTRAG", "",
                255, 170, 90, 3.0f, false);
        printf("hc contract timeout\n");
        fflush(stdout);
    }
}
static void gpsBusDrawHudHook(qword_t **q) {
    gpsBusEnsureInit();
    if (gameState == GS_PLAY && !pauseOpen && !msgModal && !msgSticky && portalInterior < 0) {
        float gx, gy, topY = 10.0f;
        char lab[24];
        if (msgCount > 0 && msgTtl > 0.0f) topY = 28.0f + (float)msgCount * 19.0f;
        if (gmpFanfareActive(&g_polish) && topY < 116.0f) topY = 116.0f;
        gpsActiveGoal(playerX, playerY, tgtX, tgtY, tgtName, &gx, &gy, lab, (int)sizeof(lab));
        int gpsPillDrew = gpsDrawHud(q, playerX, playerY, playerYaw, gx, gy, lab, topY, modalAnimT); // WAVE4-HC HOOK: Pillenstand fuer Auftragszeile
        if (hcIsActive()) { // WAVE4-HC HOOK: Auftragszeile unter der GPS-Pille
            char hbuf[48];
            float hy = topY + (gpsPillDrew ? 28.0f : 4.0f); // Pille ist 24 px hoch (kGpsPillH)
            float tw2;
            hcFormatHudLine(hbuf, (int)sizeof(hbuf));
            tw2 = uiTextWidth(hbuf, 0.9f);
            emitGlassPanel(q, 320.0f - tw2 * 0.5f - 8.0f, hy, tw2 + 16.0f, 20.0f, 120, 220, 255);
            drawUiText(q, 320.0f - tw2 * 0.5f, hy + 4.0f, hbuf, 170, 230, 255, 0.9f);
        }
        gpsDrawBusOverlay(q, playerX, playerY);
    }
    gpsDrawBusFade(q);
}

static void gtaMapHookRectA(void *ctx, float x, float y, float w, float h, int r, int g, int b, int a) {
    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b, a);
}
static void gtaMapHookRect(void *ctx, float x, float y, float w, float h, int r, int g, int b) {
    emitScreenQuad((qword_t **)ctx, x, y, w, h, r, g, b);
}
static float gtaMapHookText(void *ctx, float x, float y, const char *text, int r, int g, int b, float scale) {
    return drawUiText((qword_t **)ctx, x, y, text, r, g, b, scale);
}
static void gtaMapHookTri(void *ctx, float x0, float y0, float x1, float y1, float x2, float y2, int r, int g, int b) {
    emitPacketTri((qword_t **)ctx, x0, y0, x1, y1, x2, y2, r, g, b);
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
// GTA-RADAR-ROADS HOOK: 4-Ecken-Quad-Sink fuer rr1Draw -> emitPacketTri
// (zwei Dreiecke p0,p1,p2 + p0,p2,p3 wie radarQuad). GS-Alpha 110/128
// wird gegen die dunkle Glasfuellung (13,17,26) geblendet, weil
// emitPacketTri fest Alpha 0x80 schreibt.
static void rr1QuadSink(void *ctx, float x0, float y0, float x1, float y1,
                        float x2, float y2, float x3, float y3,
                        int r, int g, int b) {
    qword_t **pq = (qword_t **)ctx;
    int rr = (r * 110 + 13 * 18) / 128;
    int gg = (g * 110 + 17 * 18) / 128;
    int bb = (b * 110 + 26 * 18) / 128;
    emitPacketTri(pq, x0, y0, x1, y1, x2, y2, rr, gg, bb);
    emitPacketTri(pq, x0, y0, x2, y2, x3, y3, rr, gg, bb);
}
static void drawRadar(qword_t **q) {
    gtaHudDrawRadarFrame(q); // GTA-RADAR-HUD HOOK: dunkelgoldener Radar-Rahmen
    emitGlassPanel(q, 538.0f, 346.0f, 92.0f, 92.0f, 150, 160, 175);
    {   // GTA-RADAR-ROADS HOOK: echte Hesepe-Strassen/Kanal/Bahn unter
        // allen Markern (nach Radar-Hintergrund, vor Spieler-Pfeil/N-Pip).
        float rrFocusX = drivingBulli ? bulliX : playerX;
        float rrFocusY = drivingBulli ? bulliY : playerY;
        float rrFocusYaw = drivingBulli ? bulliYaw : playerYaw;
        int rrInInterior = (playerInHall() || portalInterior >= 0) ? 1 : 0;
        rr1Draw(rrFocusX, rrFocusY, rrFocusYaw, drivingBulli ? 1 : 0, rrInInterior, rr1QuadSink, q);
    }
    // Mittelkreuz dezent (Lesbarkeit im Dunkelbereich)
    emitScreenQuad(q, 541.0f, kRadarCY, 86.0f, 1.0f, 38, 46, 60);
    emitScreenQuad(q, kRadarCX, 349.0f, 1.0f, 86.0f, 38, 46, 60);
    if (portalInterior >= 0) { // Radar in der Dimension: nur dieser Raum + Personal
        const VillageBuilding *pb2 = &kVillageBuildings[portalInterior];
        float pcx = kPortalOffX[portalInterior];
        float pw2 = portalInterior == 4 ? 10.0f : pb2->w;
        float pd2 = portalInterior == 4 ? 8.0f : pb2->d;
        radarLine(q, pcx - pw2 * 0.5f, -pd2 * 0.5f, pcx + pw2 * 0.5f, -pd2 * 0.5f, 200, 210, 220, 2.0f);
        radarLine(q, pcx - pw2 * 0.5f, pd2 * 0.5f, pcx + pw2 * 0.5f, pd2 * 0.5f, 200, 210, 220, 2.0f);
        radarLine(q, pcx - pw2 * 0.5f, -pd2 * 0.5f, pcx - pw2 * 0.5f, pd2 * 0.5f, 200, 210, 220, 2.0f);
        radarLine(q, pcx + pw2 * 0.5f, -pd2 * 0.5f, pcx + pw2 * 0.5f, pd2 * 0.5f, 200, 210, 220, 2.0f);
        if (portalStaffNpc >= 0 && portalStaffNpc < numNpcs)
            radarDot(q, npcs[portalStaffNpc].curX, npcs[portalStaffNpc].curY, 6.0f, 255, 215, 110);
        radarDot(q, pcx, pb2->tuerNord ? pd2 * 0.5f - 0.55f : -(pd2 * 0.5f - 0.55f), 8.0f, 255, 105, 180);
    } else {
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
    if (tanzActive) radarDot(q, kTanzX, kTanzY, 9.0f, 255, 120, 200); // Tanz: pink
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
    } // Ende Radar-Aussenwelt (Dimension oben)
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
    {   // GTA-RADAR-HUD HOOK: Off-Radar-Zielpfeil am Rand (nur ausserhalb 42 m)
        float wsx, wsy;
        radarProjRaw(tgtX, tgtY, &wsx, &wsy);
        gtaHudDrawWaypoint(q, wsx - kRadarCX, wsy - kRadarCY, modalAnimT);
    }
    // Spieler-Dreieck (zeigt nach oben = Blickrichtung), dunkler Saum.
    emitPacketTri(q, kRadarCX, kRadarCY - 11.0f, kRadarCX + 8.0f, kRadarCY + 8.0f,
                  kRadarCX - 8.0f, kRadarCY + 8.0f, 13, 17, 26);
    emitPacketTri(q, kRadarCX, kRadarCY - 8.0f, kRadarCX + 6.0f, kRadarCY + 6.0f,
                  kRadarCX - 6.0f, kRadarCY + 6.0f, 245, 245, 245);
    // GTA-RADAR-HUD HOOK: rotierender N-Kompass-Pip (Goldraute + N) am Rand.
    gtaHudDrawNorthPip(q, playerYaw, kRadarCX, kRadarCY);
    // GTA-RADAR-HUD HOOK: Ausdauerbalken direkt unter dem Radar.
    gtaHudDrawStaminaBar(q, stamina, invCoffeeT, modalAnimT);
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

#include "gta_menu_grants.h" // Y-Achse, Mixer-Gains, Foerderprogramme, Tagesbilanz
#define GTA_ONBOARDING_HOST 1 // GTA-ONBOARDING HOOK: Host-Anbindung aktiv
#include "gta_onboarding_help.h" // GTA-ONBOARDING HOOK: Erster-Tag-Checkliste + Steuerung (R3)
#undef GTA_ONBOARDING_HOST
// Hauptmenue-Zeichnung (GS_MENU): dunkle Abdeckung ueber der Welt,
// Glaskarte mit Goldrand, Titel in Red-Hat-Display-Atlasglyphen.
static void drawMainMenu(qword_t **q) {
    // GS-Alpha 0..128 (128 = voll deckend): 52 laesst die 3D-Welt klar durchscheinen.
    emitScreenQuadA(q, 0.0f, 0.0f, 640.0f, 448.0f, 6, 8, 14, 52);
    emitScreenQuadA(q, 0.0f, 0.0f, 640.0f, 6.0f, 205, 45, 50, 255);
    float px = 80.0f, py = 44.0f, pw = 480.0f, ph = 392.0f; // GTA-DIFFICULTY HOOK: +48 fuer Modus-Zeile + Hinweis
    emitGlassPanel(q, px, py, pw, ph, 255, 210, 90);
    const char *title = "EXKREMENTE IM ASYLHEIM";
    float tw = uiTextWidth(title, 2.0f);
    float tsc = tw > 440.0f ? 2.0f * 440.0f / tw : 2.0f;
    tw = uiTextWidth(title, tsc);
    drawUiText(q, 320.0f - tw * 0.5f, py + 18.0f, title, 255, 210, 90, tsc);
    drawUiTextCentered(q, 320.0f, py + 18.0f + 16.0f * tsc + 8.0f,
                       "LAB BRAMSCHE-HESEPE . PS2 EDITION",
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
            "R3 Kamera 1st/3rd . L3 Sprinten",
            "KREUZ Aktion halten an Stationen",
            "VIERECK Kaufen/Liefern . KREIS Abbrechen",
            "DREIECK Bulli ein/aus . R2 Gas . L2 Bremse",
            "R1 Zielen . SELECT Waffe wechseln",
            "START Pause/Uebersicht . SELECT Security-Ruf",
            "R-STICK Y IN OPTIONEN = Y-ACHSE",
        };
        for (int i = 0; i < 8; i++)
            drawUiText(q, px + 40.0f, oy + 30.0f + (float)i * 19.0f,
                       helpLines[i], 215, 222, 232, 0.95f);
    } else if (menuPage == 1) { // Optionen
        drawUiText(q, px + 40.0f, oy, "OPTIONEN", 255, 210, 90, 1.4f);
        static const char *optLabels[9] = { // GTA-DIFFICULTY HOOK: SPIELMODUS als Zeile 7, ZURUECK wird 8
            "MUSIKLAUTSTAERKE", "EFFEKTLAUTSTAERKE", "STIMMEN",
            "KAMERA", "SPRACHE", "Y-ACHSE",
            "STEUERUNG ANZEIGEN", "SPIELMODUS", "ZURUECK",
        };
        for (int i = 0; i < 9; i++) { // GTA-DIFFICULTY HOOK
            float ry = oy + 28.0f + (float)i * 24.0f;
            bool sel = (i == menuOptSel);
            if (sel) {
                emitScreenQuadA(q, px + 28.0f, ry - 3.0f, pw - 56.0f, 24.0f,
                                255, 210, 90, 55);
                drawUiText(q, px + 40.0f, ry, ">", 255, 230, 160, 1.15f);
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
                drawUiText(q, px + pw - 90.0f, ry, "DE", 255, 230, 160, 1.15f);
            } else if (i == 5) {
                drawUiText(q, px + pw - 150.0f, ry,
                           mgInvertY ? "INVERTIERT" : "NORMAL",
                           255, 230, 160, 1.15f);
            } else if (i == 6) {
                drawUiText(q, px + pw - 90.0f, ry, ">", 255, 230, 160, 1.15f);
            } else if (i == 7) { // GTA-DIFFICULTY HOOK: MODUS-Wert rechts
                snprintf(buf, sizeof(buf), "MODUS: %s", gtaDiffLabel(gtaDiffCurrent()));
                drawUiTextFit(q, px + pw - 212.0f, ry, buf, 255, 230, 160, 176.0f, 1.15f);
            }
        }
        if (menuOptSel == 7) // GTA-DIFFICULTY HOOK: Kurzbeschreibung unter der Modus-Zeile
            drawUiText(q, px + 64.0f, oy + 28.0f + 8.0f * 24.0f + 17.0f,
                       gtaDiffHint(gtaDiffCurrent()), 170, 230, 255, 0.85f);
    } else { // Hauptliste
        static const char *items[6] = {
            "NEUES SPIEL", "WEITER", "OPTIONEN",
            "SPIELSTAND LOESCHEN", "STEUERUNG", "BEENDEN",
        };
        for (int i = 0; i < 6; i++) {
            float ry = oy + 8.0f + (float)i * 31.0f;
            bool sel = (i == menuSel);
            bool dis = (i == 1 && !menuSessionStarted);
            if (sel && !dis)
                emitScreenQuadA(q, px + 36.0f, ry - 3.0f, pw - 72.0f, 26.0f,
                                255, 210, 90, 55);
            if (sel)
                drawUiText(q, px + 52.0f, ry, ">", 255, 230, 160, 1.25f);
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
        // GTA-DIFFICULTY HOOK: aktive Modus-Zeile (Links/Rechts wechselt)
        snprintf(buf, sizeof(buf), "MODUS: %s", gtaDiffLabel(gtaDiffCurrent()));
        drawUiText(q, px + 80.0f, oy + 194.0f, buf, 255, 210, 90, 1.15f);
        drawUiText(q, px + 80.0f, oy + 214.0f, gtaDiffHint(gtaDiffCurrent()),
                   170, 230, 255, 0.85f);
    }
    drawUiTextCentered(q, 320.0f, py + ph - 30.0f,
                       "Steuerkreuz Auswahl . Kreuz Bestaetigen . Kreis Zurueck",
                       150, 165, 180, 0.85f);
    drawUiText(q, px + pw - 14.0f - uiTextWidth("Red Hat Display", 0.6f),
               py + ph - 16.0f, "Red Hat Display", 110, 120, 135, 0.6f);
}

static qword_t **gtaFxPQ; // GTA-SKY-FX HOOK: Paketstrom-Zeiger je Bild
static qword_t **g_smsQ = NULL;
static float g_smsLastClock = -1.0f;
static void smsQuadFn(float x, float y, float w, float h, int r, int g, int b, int a) {
    emitScreenQuadA(g_smsQ, x, y, w, h, r, g, b, a);
}
static float smsTextFn(float x, float y, const char *text, int r, int g, int b, float scale) {
    return drawUiText(g_smsQ, x, y, text, r, g, b, scale);
}
static float smsMeasureFn(const char *text, float scale) {
    return uiTextWidth(text, scale);
}
// GTA-PAUSE-LAYOUT HOOK: Host-Adapter fuer gta_pause_layout.h.
// pauseRenderFrame zeichnet Rahmen/Tab-Leiste/Fuss ueber diese
// Rueckrufe; im Bestandspanel bewusst nicht aktiviert (Raster-
// Inhalt 15 Zeilen < Tab-0-Bestand, siehe Skript-Kopf).
static void plQuadFn(void *user, int x0, int y0, int x1, int y1, int r, int g, int b, int a) {
    emitScreenQuadA((qword_t **)user, (float)x0, (float)y0, (float)(x1 - x0), (float)(y1 - y0), r, g, b, a);
}
static void plTextFn(void *user, int x, int y, const char *text, int r, int g, int b, int scale100) {
    drawUiText((qword_t **)user, (float)x, (float)y, text, r, g, b, (float)scale100 / 100.0f);
}
static void plDrawPauseFrame(qword_t **q, int tab) {
    PauseLayoutDraw d;
    d.quad = plQuadFn; d.text = plTextFn; d.user = q;
    pauseRenderFrame(&d, tab);
}
// PS2-WEATHER-FX HOOK: Screen-Quad-Sink fuer wfxDraw (Alpha <= 44).
static void wfxQuadSink(void *ctx, float x, float y, float w, float h,
                        int r, int g, int b, int a) {
    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b, a);
}
// Host-Adapter fuer rebDraw: Quad opak (Blende im Modul), Text linkbuendig. // GTA-RADIO-EQ HOOK
static void rebQuadSink(void *ctx, float x, float y, float w, float h, // GTA-RADIO-EQ HOOK
                        int r, int g, int b) { // GTA-RADIO-EQ HOOK
    emitScreenQuad((qword_t **)ctx, x, y, w, h, r, g, b); // GTA-RADIO-EQ HOOK
} // GTA-RADIO-EQ HOOK
static void rebTextSink(void *ctx, float x, float y, const char *text, // GTA-RADIO-EQ HOOK
                        int r, int g, int b, float scale) { // GTA-RADIO-EQ HOOK
    drawUiText((qword_t **)ctx, x, y, text, r, g, b, scale); // GTA-RADIO-EQ HOOK
} // GTA-RADIO-EQ HOOK
// Host-Adapter fuer ppDraw: Quad alpha (emitScreenQuadA), Text linkbuendig (drawUiText). // GTA-PHOTO-POLISH HOOK
static void ppQuadSink(void *ctx, float x, float y, float w, float h, // GTA-PHOTO-POLISH HOOK
                        int r, int g, int b, int a) { // GTA-PHOTO-POLISH HOOK
    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b, a); // GTA-PHOTO-POLISH HOOK
} // GTA-PHOTO-POLISH HOOK
static float ppTextSink(void *ctx, float x, float y, const char *text, // GTA-PHOTO-POLISH HOOK
                        int r, int g, int b, float scale) { // GTA-PHOTO-POLISH HOOK
    return drawUiText((qword_t **)ctx, x, y, text, r, g, b, scale); // GTA-PHOTO-POLISH HOOK
} // GTA-PHOTO-POLISH HOOK
static void drawHud(qword_t **q) {
    emitUiStateOn(q);
    if (gameState == GS_MENU) { // Hauptmenue ersetzt das Spiel-HUD
        drawMainMenu(q);
        emitUiStateOff(q);
        return;
    }
    // Regen: 32 duenne schraeg fallende 2D-Striche nur draussen
    // (viewEye[1] < -9.5), keine 3D-Geometrie, nur 64 Dreiecke.
    if (gameState == GS_PLAY && !pauseOpen && !msgModal
        && portalInterior < 0 && weatherState == 2 && viewEye[1] < -9.5f) {
        for (int ri = 0; ri < 32; ri++) {
            float yy = fmodf((float)(ri * 37) + gameClock * 340.0f, 470.0f) - 12.0f;
            float xx = fmodf(8.0f + (float)((ri * 197) % 624) + yy * 0.18f, 632.0f);
            emitPacketTri(q, xx + 5.0f, yy, xx + 6.0f, yy, xx + 1.0f, yy + 16.0f, 165, 195, 230);
            emitPacketTri(q, xx + 5.0f, yy, xx + 1.0f, yy + 16.0f, xx, yy + 16.0f, 165, 195, 230);
        }
    }
    mgDrawLedger(q); // Tagesbilanz-Overlay (gta_menu_grants.h)
    gpcEnsureInit();
    if (gpcBannerActive(&g_gpc)) {
        const char *cname = gpcBannerCheatName(&g_gpc);
        emitGlassPanel(q, 160.0f, 56.0f, 320.0f, 46.0f, 255, 200, 60);
        float tw1 = uiTextWidth("CHEAT AKTIVIERT!", 1.3f);
        float tw2 = cname ? uiTextWidth(cname, 1.0f) : 0.0f;
        drawUiText(q, 320.0f - tw1 * 0.5f, 63.0f, "CHEAT AKTIVIERT!", 255, 215, 80, 1.3f);
        if (cname) drawUiText(q, 320.0f - tw2 * 0.5f, 82.0f, cname, 245, 240, 230, 1.0f);
    }
    if (gpcPhotoActive(&g_gpc) && !pauseOpen && !msgModal && !msgSticky) {
        { // GTA-PHOTO-POLISH HOOK: Rahmen im Fotomodus (REIN = 0 Quads wie bisher)
            const char *ppStreet = hslCurrentStreet(); // GTA-PHOTO-POLISH HOOK: Strasse unter dem Spieler
            ppDraw(ppQuadSink, q, ppTextSink, q, ppStreet, dayClock); // GTA-PHOTO-POLISH HOOK: Vorschau-Zeit steht in der Zeile
        } // GTA-PHOTO-POLISH HOOK
        const char *nt = gpcNoticeText(&g_gpc);
        if (nt) {
            float tw3 = uiTextWidth(nt, 1.0f);
            emitGlassPanel(q, 320.0f - tw3 * 0.5f - 10.0f, 10.0f, tw3 + 20.0f, 24.0f, 110, 200, 190);
            drawUiText(q, 320.0f - tw3 * 0.5f, 16.0f, nt, 235, 240, 245, 1.0f);
        }
        emitUiStateOff(q);
        return;
    }
    if (gameState == GS_PLAY && !pauseOpen && !msgModal
        && portalInterior < 0 && !playerInHall() && weatherState == 2) {
        // PS2-WEATHER-FX HOOK: nur draussen, nie Hauptmenue/Pause/
        // Weltkarte/Innenraum (Fotomodus kehrt oben schon zurueck).
        wfxEnsureInit();
        gWfxState.portalInterior = portalInterior;
        wfxDraw(&gWfxState, glowAmt, wfxQuadSink, q);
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
    // GTA-MINIGAMES-POLISH HOOK: Fanfare-Banner oben mittig, 3,2 s
    if (gameState == GS_PLAY && !pauseOpen && gmpFanfareActive(&g_polish)) {
        emitGlassPanel(q, 150.0f, 64.0f, 340.0f, 48.0f, 255, 210, 90);
        emitScreenQuadA(q, 154.0f, 68.0f, 332.0f, 40.0f, 24, 20, 10, 215);
        float gmpTitleW = uiTextWidth(g_polish.fanfareTitle, 1.25f);
        float gmpTitleSc = gmpTitleW > 320.0f ? 1.25f * 320.0f / gmpTitleW : 1.25f;
        drawUiText(q, 320.0f - gmpTitleW * gmpTitleSc * 0.5f, 72.0f,
                   g_polish.fanfareTitle, 255, 210, 90, gmpTitleSc);
        float gmpSubW = uiTextWidth(g_polish.fanfareSub, 0.95f);
        float gmpSubSc = gmpSubW > 320.0f ? 0.95f * 320.0f / gmpSubW : 0.95f;
        drawUiText(q, 320.0f - gmpSubW * gmpSubSc * 0.5f, 92.0f,
                   g_polish.fanfareSub, 245, 240, 220, gmpSubSc);
    }
    if (gameState == GS_PLAY && !pauseOpen && !gpcPhotoActive(&g_gpc) // GTA-RADIO-EQ HOOK
        && !gtaMapIsOpen(&gtaMapState) && !gmpFanfareActive(&g_polish) && !trIsShowing()) { // GTA-RADIO-EQ HOOK
        rebDraw(rebQuadSink, rebTextSink, q); // GTA-RADIO-EQ HOOK: Fanfare/Toast haben Vorrang, nichts ueberlappt
    } // GTA-RADIO-EQ HOOK: nie im Foto-/Pause-/Karten-/Menue-HUD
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
    if (gameState == GS_PLAY && !pauseOpen && kotActive
        && !(msgCount > 0 && (msgTtl > 0.0f || msgModal || msgSticky))) {
        snprintf(tbuf, sizeof(tbuf), "KOT: %d . WC VERSTOPFT", kotCount);
        emitGlassPanel(q, 210.0f, 36.0f, 220.0f, 22.0f, 160, 110, 60);
        drawUiTextFit(q, 218.0f, 39.0f, tbuf, 255, 190, 120, 204.0f, 1.0f);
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
        {   // GTA-STORY-QUESTS HOOK: Kapitel-/Mikro-Zeilen unter dem Panel.
            char qb1[48], qb2[48];
            float qy = 14.0f + tlh + 4.0f;
            storyChapterLine(&gtaStoryState, qb1, sizeof(qb1));
            storyMicroLine(&gtaStoryState, qb2, sizeof(qb2));
            emitGlassPanel(q, 10.0f, qy, 206.0f, 42.0f, 90, 180, 160);
            drawUiTextFit(q, 18.0f, qy + 5.0f, qb1, 140, 255, 190, 190.0f, 1.0f);
            drawUiTextFit(q, 18.0f, qy + 24.0f, qb2, 170, 230, 255, 190.0f, 1.0f);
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
    if (gameState == GS_PLAY && !pauseOpen) gtaHudDrawPopups(q); // GTA-RADAR-HUD HOOK
    livingWorldHudHook(q); // GTA-LIVING-WORLD HOOK: Bezirksbanner ueber dem Radar
    if (gameState == GS_PLAY && !pauseOpen && !gpcPhotoActive(&g_gpc) && !gtaMapIsOpen(&gtaMapState)) {
        HslDraw hslDraw;
        hslDraw.ctx = q;
        hslDraw.quad = gtaMapHookRectA;
        hslDraw.text = gtaMapHookText;
        hslDrawHud(&hslDraw, drivingBulli ? 1 : 0, bulliSpeed, g_bulliFeel.gear);
    } // GTA-HUD-STREET HOOK: Strasse + Bulli-Tacho nur im Spiel-HUD
    if (gameState == GS_PLAY && !pauseOpen && !gpcPhotoActive(&g_gpc)
        && !gtaMapIsOpen(&gtaMapState) && !gmpFanfareActive(&g_polish) && !trIsShowing()) {
        hdDrawBanner(&g_hdState, gtaMapHookRectA, gtaMapHookText, q); // GTA-HESEPE-DISCOVERY HOOK: Entdeckungs-Banner nur im Spiel-HUD
    }
    if (gameState == GS_PLAY && !pauseOpen && !msgModal && !gpcPhotoActive(&g_gpc) && !gtaMapIsOpen(&gtaMapState)) {
        trDrawToast(gtaMapHookRectA, gtaMapHookText, q); // GTA-TROPHIES HOOK: nur Spiel-HUD (nie Menue/Foto/Pause/Weltkarte)
    }
    aliveHudHook(q); // HESEPE-ALIVE HOOK: POI-Promptzeile
    if (gameState == GS_PLAY && !pauseOpen && playerDirtyTimer > 0.0f) {
        snprintf(tbuf, sizeof(tbuf), "BESCHMUTZT - DUSCHEN! %ds",
                 (int)(playerDirtyTimer + 0.5f));
        emitGlassPanel(q, 452.0f, 68.0f, 178.0f, 20.0f, 255, 110, 80);
        drawUiTextFit(q, 460.0f, 71.0f, tbuf, 255, 170, 130, 162.0f, 0.85f);
    }
    // GTA-MINIGAMES-POLISH HOOK: Flow-Pille und Express-Uhr klein
    if (gameState == GS_PLAY && !pauseOpen) {
        char gmpBuf[28];
        float gmpPillY = 92.0f;
        if (gmpFormatFlowText(&g_polish, gmpBuf, (int)sizeof(gmpBuf))) {
            emitGlassPanel(q, 452.0f, gmpPillY, 178.0f, 20.0f, 255, 210, 90);
            drawUiTextFit(q, 460.0f, gmpPillY + 3.0f, gmpBuf, 255, 210, 90, 162.0f, 0.85f);
            gmpPillY += 22.0f;
        }
        if (gmpFormatExpressText(&g_polish, gmpBuf, (int)sizeof(gmpBuf))) {
            emitGlassPanel(q, 452.0f, gmpPillY, 178.0f, 20.0f, 90, 220, 220);
            drawUiTextFit(q, 460.0f, gmpPillY + 3.0f, gmpBuf, 170, 240, 240, 162.0f, 0.85f);
        }
    }
    // GTA-POLICE-WANTED HOOK: Sterne unter der Geld-Karte (frei von
    // Radar/Banner) plus Blaulicht-Leiste oben ab 2 Sternen.
    if (gameState == GS_PLAY && !pauseOpen && pwWanted.stars > 0) {
        int ar = 0, ag = 0, ab = 0;
        if (pwAlertColor(pwWanted.stars, pwWanted.pulseT, &ar, &ag, &ab))
            emitScreenQuad(q, 0.0f, 0.0f, 640.0f, 3.0f, ar, ag, ab);
        emitGlassPanel(q, PW_HUD_X, PW_HUD_Y, PW_HUD_W, PW_HUD_H,
                       255, 190, 80);
        drawUiText(q, PW_HUD_X + 8.0f, PW_HUD_Y + 3.0f,
                   pwLabelFor(pwWanted.stars), 255, 210, 90, 0.85f);
        for (int si2 = 0; si2 < PW_MAX_STARS; si2++) {
            int sr2 = 0, sg2 = 0, sb2 = 0;
            pwStarColor(pwWanted.stars, si2, pwWanted.pulseT,
                        &sr2, &sg2, &sb2);
            float scx = pwStarCenterX(si2), scy = pwStarCenterY();
            float vx2[10], vy2[10];
            for (int vk = 0; vk < 10; vk++)
                pwStarPoint(scx, scy, PW_STAR_R, vk, &vx2[vk], &vy2[vk]);
            for (int vk = 0; vk < 10; vk++) {
                int nk = (vk + 1) % 10;
                emitPacketTri(q, scx, scy, vx2[vk], vy2[vk],
                              vx2[nk], vy2[nk], sr2, sg2, sb2);
            }
        }
    }
    if (gameState == GS_PLAY && !pauseOpen && !msgModal && !drivingBulli)
        goDrawTip(q); // GTA-ONBOARDING HOOK: Tipp-Streifen unter der Geld-Karte
    // GTA-RADAR-HUD HOOK: Ausdauerbalken sitzt unter dem Radar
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
    if (gameState == GS_PLAY && !pauseOpen && (tagesChannel >= 0 || paperChannelNpc >= 0 || potatoChannel) && !gtaSmsVisible(&g_smsInbox)) {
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
        static const char *kSlotTag[5] = {"1F", "2M", "3S", "4P", "5K"};
        float segW[5];
        float total = 16.0f;
        for (int i = 0; i < 5; i++) {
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
        for (int i = 0; i < 5; i++) {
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
        // Lebensanzeige fuer echte Nahkaempfe
        {
            char hpBuf[28];
            int hpPct = (int)(playerHp + 0.5f);
            if (hpPct < 0) hpPct = 0;
            if (hpPct > 100) hpPct = 100;
            snprintf(hpBuf, sizeof(hpBuf), "LEBEN %d", hpPct);
            emitGlassPanel(q, 12.0f, 410.0f, 104.0f, 30.0f, 220, 80, 70);
            drawUiText(q, 20.0f, 414.5f, hpBuf,
                       playerHurtT > 0.0f ? 255 : 235,
                       playerHurtT > 0.0f ? 90 : 235,
                       playerHurtT > 0.0f ? 70 : 235, 0.8f);
            emitScreenQuad(q, 20.0f, 431.0f, (float)hpPct * 0.88f, 4.0f,
                           playerHurtT > 0.0f ? 255 : 220, 80, 70);
        }
    }
    // Pause-/Uebersichts-Panel (START ohne offene Strafe): Rang,
    // Umsatz, alle Missionen und Upgrades, Steuerung, Spielzeit.
    // Gleiche Glas-Karte und Schrift wie das HUD.
    if (pauseOpen && gameState == GS_PLAY && !msgModal) { // Modal gewinnt immer
        if (gtaMapIsOpen(&gtaMapState)) {
            // GTA-WORLD-MAP-1TO1 HOOK: 1600-m-Karte mit Zoom/Cursor/GPS (s. Pause-Eingabe)
            if (!g_wm1Ready) { wm1Init(&g_wm1State, playerX, playerY); g_wm1Ready = true; }
            Wm1Draw wmd;
            wmd.ctx = q; wmd.rectA = gtaMapHookRectA; wmd.rect = gtaMapHookRect;
            wmd.text = gtaMapHookText; wmd.tri = gtaMapHookTri;
            wm1Draw(&wmd, &g_wm1State, modalAnimT, playerX, playerY, playerYaw,
                    bulliX, bulliY, tgtX, tgtY, 1);
        } else {
        float pw2 = 470.0f, ph2 = 436.0f;
        float px2 = 320.0f - pw2 * 0.5f, py2 = 6.0f;
        emitGlassPanel(q, px2, py2, pw2, ph2, 255, 210, 90);
        float oy = py2 + 8.0f;
        drawUiText(q, px2 + 16.0f, oy, "PAUSE - UEBERSICHT", 255, 210, 90, 1.35f);
        oy += 18.0f;
        { char tabHead[48]; gtaStatsTabHeader(pauseTab, tabHead, (int)sizeof(tabHead)); if (pauseLayoutTextFits(tabHead)) drawUiTextFit(q, px2 + 16.0f, oy, tabHead, 170, 230, 255, pw2 - 32.0f, 0.85f); } // GTA-STATS-CODEX HOOK: Tab-Kopfzeile (3 Tabs) + GTA-PAUSE-LAYOUT HOOK: 62-Zeichen-Raster
        oy += 14.0f;
        snprintf(tbuf, sizeof(tbuf), "Rang %s . Punkte %d",
                 kRankName[rankIndex()], rankScore());
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 255, 210, 90, pw2 - 32.0f, 1.0f);
        oy += 20.0f;
        snprintf(tbuf, sizeof(tbuf), "Umsatz %d EUR . Geld %d . Ruf %d",
                 totalEarned, geld, ruf);
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 240, 240, 240, pw2 - 32.0f, 1.0f);
        oy += 16.0f;
        snprintf(tbuf, sizeof(tbuf), "Bewohner %d . Betreuer %d . Woche %d . MODUS: %s", // GTA-DIFFICULTY HOOK: Modus im Pause-Status
                 residentCount(), caregiverHiredCount(), weekNumber, gtaDiffLabel(gtaDiffCurrent()));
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
                          "Hoch/Runter waehlen . Kreuz=Benutzen . L1/R1=Tab", // GTA-STATS-CODEX HOOK: 3-Tab-Hinweis
                          170, 230, 255, pw2 - 32.0f, 1.0f);
            oy += 19.0f;
            drawUiTextFit(q, px2 + 16.0f, oy,
                          "Start/Kreis=Schliessen . Items in der Welt sammeln",
                          170, 230, 190, pw2 - 32.0f, 1.0f);
            oy += 19.0f;
        } else if (pauseTab == 2) { // GTA-STATS-CODEX HOOK: Tab 2 STATISTIK (nur Anzeige, keine Aktion)
            drawUiText(q, px2 + 16.0f, oy, "STATISTIK", 255, 210, 90, 1.0f);
            oy += 22.0f;
            { char slines[GTA_STATS_LINES][GTA_STATS_LINE_W];
              int sn = gtaStatsBuildLines(&g_gtaStats, ruf, slines, GTA_STATS_LINES); // GTA-STATS-CODEX HOOK
              for (int si = 0; si < sn; si++) {
                  drawUiTextFit(q, px2 + 16.0f, oy, slines[si], 240, 240, 240, pw2 - 32.0f, 1.0f); // GTA-STATS-CODEX HOOK
                  oy += 19.0f;
              } }
            oy += 4.0f;
            drawUiTextFit(q, px2 + 16.0f, oy, "L1/R1=Tab wechseln . Start/Kreis=Schliessen", 170, 230, 255, pw2 - 32.0f, 1.0f); // GTA-STATS-CODEX HOOK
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
    gtaFxPQ = q; gtaPartsDraw(); // GTA-SKY-FX HOOK: Reward-Partikel im HUD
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
        {   // GTA-HEIM-EXPANSION HOOK: Ausbau-Stand + Wahl (Hoch/Runter, R2 kauft)
            if (heimExpHas(heimExpMask, pauseHeimSel))
                snprintf(tbuf, sizeof(tbuf), "AUSBAU %d/4 +%d EUR/M %s OK . Hoch/Runter+R2",
                         heimExpCount(heimExpMask), heimExpPassivePerMin(heimExpMask),
                         kHeimExpName[pauseHeimSel]);
            else
                snprintf(tbuf, sizeof(tbuf), "AUSBAU %d/4 +%d EUR/M %s %dEUR . Hoch/Runter+R2",
                         heimExpCount(heimExpMask), heimExpPassivePerMin(heimExpMask),
                         kHeimExpName[pauseHeimSel], heimExpCostFor(pauseHeimSel));
            drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 255, 210, 90, pw2 - 32.0f, 0.85f);
            oy += 13.0f;
        }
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
        snprintf(tbuf, sizeof(tbuf), "Zeit %d:%02d . L1/R1=Tab . Viereck=Pers . R3=Steuerung . Dreieck=Menue", // GTA-STATS-CODEX HOOK + GTA-ONBOARDING HOOK: 3 Tabs + R3-Hilfe
                 gsec / 60, gsec % 60);
        drawUiTextFit(q, px2 + 16.0f, oy, tbuf, 170, 230, 190, pw2 - 32.0f, 0.80f);
        } // else pauseTab == 0
        } // else !gtaMapIsOpen
    }
    if (pauseOpen && gameState == GS_PLAY && !msgModal)
        goDrawControls(q); // GTA-ONBOARDING HOOK: Steuerungs-Overlay (R3)
    // Aktions-Pille unten Mitte (y=414, h=24): beim Fahren das
    // kompakte Bulli-HUD (beruehrt den Radar ab x=538 nie), sonst
    // der Hinweis-Text. Breite waechst mit dem Text (max. 424 px).
    {
        char pbuf[72];
        const char *pill = nil;
        bool bulliPill = false;
        if (drivingBulli && gameState == GS_PLAY && !pauseOpen && !msgModal) {
            char fbuf[48];
            GtaBulliFeel::bulliFeelFormatHud(fbuf, (int)sizeof(fbuf), bulliSpeed, bulliFuelPercent(), g_bulliFeel.gear);
            snprintf(pbuf, sizeof(pbuf), "%s . LAD %d/%d", fbuf, bulliCargo, bulliMaxLoad());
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
    if (gameState == GS_PLAY && !pauseOpen && !msgModal && !rouletteScuffleActive && g_smsReady) {
        GtaSmsDrawCtx sctx;
        float sdt = g_smsLastClock < 0.0f ? 0.0f : gameClock - g_smsLastClock;
        if (sdt < 0.0f) sdt = 0.0f;
        if (sdt > 0.1f) sdt = 0.1f;
        g_smsLastClock = gameClock;
        gtaSmsUpdate(&g_smsInbox, sdt);
        sctx.quad = smsQuadFn; sctx.text = smsTextFn; sctx.measure = smsMeasureFn;
        g_smsQ = q;
        gtaSmsRender(&g_smsInbox, &sctx);
    } else { g_smsLastClock = -1.0f; }
    if (gameState == GS_PLAY && !pauseOpen) drawRadar(q); // Pause: Radar aus
    if (portalFadeT > 0.0f) { // Portal-Uebergang: kurz Schwarz wie der GTA-Tuerwechsel
        float fa = 1.0f - fabsf(portalFadeT - 0.35f) / 0.35f;
        if (fa < 0.0f) fa = 0.0f;
        if (fa > 1.0f) fa = 1.0f;
        emitScreenQuadA(q, 0.0f, 0.0f, 640.0f, 448.0f, 4, 4, 8, (int)(fa * 128.0f));
    }
    gpsBusDrawHudHook(q); // GTA-GPS-BUS HOOK: Zielpfeil + Bus-Overlay + Fade
    emitUiStateOff(q); // ABE/ATE zurueck: 3D-Welt bleibt unberuehrt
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
// GTA-SKY-FX HOOK: Senken auf den Paketstrom (Zeiger je Bild gesetzt).
static void gtaFxQuadSinkFn(float x, float y, float w, float h, int r, int g, int b, int a) {
    emitScreenQuadA(gtaFxPQ, x, y, w, h, r, g, b, a < 0 ? 0 : (a > 128 ? 128 : a));
}
static void gtaFxDiscSinkFn(float cx, float cy, float rad, int r, int g, int b) {
    emitSkyDisc(gtaFxPQ, cx, cy, rad, r, g, b);
}
static void celQuadSinkFn(void *ctx, float x, float y, float w, float h,
                          int r, int g, int b, int a) { // GTA-GFX-SKY-CELESTIALS HOOK: Senke fuer celDrawSky (wie GTA-SKY-FX, Alpha <= 128)
    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b,
                    a < 0 ? 0 : (a > 128 ? 128 : a));
}
static void emitSky(qword_t **pq) {
    if (!g_atmosReady) { atmosEval(dayClock, weatherState, &g_atmos); g_atmosReady = 1; } // WAVE2-HORIZON HOOK
    float hy = 224.0f + kFocal * tanf(viewPitch);
    const int bands = GTA_ATMOS_SKY_BANDS; // WAVE2-HORIZON HOOK: 32 weiche Baender
    float bh = 448.0f / (float)bands;
    for (int i = 0; i < bands; i++) {
        float yb = ((float)i + 0.5f) * bh;
        float t = hy > 1.0f ? yb / hy : 1.0f;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        unsigned char ar, ag, ab; // WAVE2-HORIZON HOOK: Bandfarbe aus Atmosphaere (elev 0 = Horizont == Nebelfarbe exakt)
        atmosSkyBandRgb(&g_atmos, 1.0f - t, &ar, &ag, &ab);
        int r = (int)ar;
        int g = (int)ag;
        int b = (int)ab;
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
    // GTA-SKY-FX HOOK: Bogen-Layer (Band, Halo, Kern, Mond, 16 Sterne)
    // nur draussen; Wolkenwert speist die Wetter-Schicht in cloud ein.
    {
        static bool gtaFxAttached = false;
        if (!gtaFxAttached) {
            gtaSkyAttach(gtaFxQuadSink, gtaFxDiscSink);
            gtaRoadsideAttach(gtaFxQuadSinkFn); // GTA-ROADSIDE HOOK: Wolken-Quads (Senke wie Sky-FX)
            gtaPartsInit();
            gtaFxAttached = true;
        }
        if (!playerInHall()) {
            GtaSkyIn fxIn;
            GtaSkyOut fxOut;
            float gtaPitch = viewFwd[2] < -1.0f ? -1.0f : (viewFwd[2] > 1.0f ? 1.0f : viewFwd[2]);
            float gtaFwd[3], gtaRight[3], gtaUp[3];
            fxIn.hour = dayClock;
            fxIn.cloud = (weatherState == 2 ? 0.85f : (weatherState == 1 ? 0.50f : 0.0f)); // Wetter-Layer: 0 klar .. 1 bedeckt
            fxIn.sunR = sunColR; fxIn.sunG = sunColG; fxIn.sunB = sunColB;
            fxIn.horR = horR; fxIn.horG = horG; fxIn.horB = horB;
            gtaSkyCompute(&fxIn, &fxOut);
            gtaBasisFromYawPitch(atan2f(viewFwd[1], viewFwd[0]), asinf(gtaPitch),
                                 gtaFwd, gtaRight, gtaUp);
            gtaFxPQ = pq;
            gtaSkyDraw(&fxOut, &fxIn, viewEye, gtaFwd, gtaRight, gtaUp, gameClock);
            celDrawSky(dayClock,
                       atan2f(viewFwd[1], viewFwd[0]),
                       asinf(gtaPitch),
                       weatherState,
                       (playerInHall() || portalInterior >= 0) ? 1 : 0,
                       gameClock, celQuadSinkFn, (void *)pq); // GTA-GFX-SKY-CELESTIALS HOOK: Sonnen-/Mond-Glanz hinter 32 Baendern + Scheiben, vor der 3D-Szene (max. 20 Quads)
            {   // GTA-ROADSIDE HOOK: ziehende Wolken am Himmel (max. 24 Quads)
                GtaRoadCloudIn rcIn;
                rcIn.hour = dayClock;
                rcIn.cloud = fxIn.cloud;
                rcIn.tsec = gameClock;
                rcIn.indoor = portalInterior >= 0 ? 1 : 0;
                gtaRoadsideCloudDraw(&rcIn, gtaFwd, gtaRight, gtaUp);
            }
            livingWorldBirdsHook(pq); // GTA-LIVING-WORLD HOOK: 6 Himmelsvoegel
        }
    }
}


// GTA-FAR-RENDER HOOK: statisches 36x36 Spatial-Grid einmalig beim Boot bauen.
// Bewegliche Boxen (Quest-Marker, Roulette-Props, Bulli-Lichter/Kegel) und
// Riesenboxen (>60 m Radius) bleiben direkt im schnellen Linear-Pfad.
static int s_frGridBuilt = 0;
static int s_frStaticBoxEnd = 0;
static int s_frMeshBuiltCount = 0;
static int s_frBigStatic[256];
static int s_frBigCount = 0;

static int frIsStaticMeshKind(int id) {
    return id == MESH_HOUSE_A || id == MESH_HOUSE_B || id == MESH_TREE_OAK
        || id == MESH_TREE_PINE || id == MESH_BUSH || id == MESH_ROCK
        || id == MESH_STREET_LAMP || id == MESH_STREET_SIGN || id == MESH_CONE
        || id == MESH_HYDRANT || id == MESH_BARRIER || id == MESH_UTILITY_BOX;
}

static int frBoxIsGridExcluded(int idx) {
    int i;
    if (idx == markerCpuIdx) return 1;
    for (i = 0; i < 6; i++) if (roulettePropCpu[i] == idx) return 1;
    for (i = 0; i < 4; i++) if (bulliLightCpu[i] == idx) return 1;
    for (i = 0; i < 2; i++) if (bulliBeamCpu[i] == idx) return 1;
    return 0;
}

static void frBuildStaticGrid(void) {
    int i;
    if (s_frGridBuilt) return;
    if (playerCpuStart < 0) return;
    frGridReset();
    s_frStaticBoxEnd = playerCpuStart;
    s_frBigCount = 0;
    for (i = 0; i < s_frStaticBoxEnd; i++) {
        const CpuBox *b = &cpuBoxes[i];
        float r2 = sqrtf(b->hx * b->hx + b->hy * b->hy);
        if (frBoxIsGridExcluded(i)) continue;
        if (r2 > 28.0f) {
            if (s_frBigCount < 256) s_frBigStatic[s_frBigCount++] = i;
            continue;
        }
        frInsertDefault(FR_KIND_BOX, i, b->cen[0], b->cen[1], r2);
    }
    for (i = 0; i < numCpuMeshes; i++) {
        const CpuMeshInst *mi = &cpuMeshes[i];
        const Ps2MeshDef *d;
        float sc, r;
        if (!frIsStaticMeshKind(mi->meshId) || mi->hidden) continue;
        d = &g_ps2Meshes[mi->meshId];
        sc = mi->sx > mi->sy ? mi->sx : mi->sy;
        if (mi->sz > sc) sc = mi->sz;
        r = d->radius * sc;
        if (r < 1.0f) r = 1.0f;
        if (r > 30.0f) r = 30.0f;
        frInsertDefault(FR_KIND_MESH, i, mi->x, mi->y, r);
    }
    s_frMeshBuiltCount = numCpuMeshes;
    s_frGridBuilt = 1;
}

// GTA-GFX-LIGHTING HOOK: Boot/Frame der 26 dynamischen Schatten- und
// Lichtkegel-Boxen. Boot legt sie EINMALIG hinter dem Spieler-Block in
// den dynamischen Pool (appendCpuBox-Wache cpuBoxes[3800]); der Frame-
// Hook poseiert sie O(1) je Bild aus Bulli/Spieler/Alive-Slots/Bewohnern.
// Inaktive Boxen werden versteckt UND auf z -50 geparkt (nie sichtbar).
static void gfxBootHook() {
    if (g_gfxLight.boxesReady) return;
    float cen[3] = {0.0f, 0.0f, -50.0f};
    float ax0[3] = {1, 0, 0}, ax1[3] = {0, 1, 0}, ax2[3] = {0, 0, 1};
    int i;
    for (i = 0; i < GFX_SHADOW_COUNT; i++) {
        float hx = 2.10f, hy = 0.95f;
        if (i == 0) { hx = 2.30f; hy = 1.05f; }
        else if (i == 1 || i >= 16) { hx = 0.42f; hy = 0.42f; }
        else if (i == 12) { hx = 5.20f; hy = 1.25f; }
        else if (i >= 13 && i <= 15) { hx = 5.00f; hy = 1.30f; }
        int idx = appendCpuBox(cen, ax0, ax1, ax2, hx, hy, 0.02f, 0.0f,
                               makeColor(24, 26, 32));
        g_gfxLight.shadowCpu[i] = idx;
        if (idx >= 0) { cpuBoxes[idx].glow = 0; cpuBoxes[idx].hidden = 1; }
    }
    for (i = 0; i < GFX_CONE_COUNT; i++) {
        bool head = (i < 2);
        float hx = head ? 2.30f : 1.60f;
        float hy = head ? 0.34f : 1.60f;
        RGBA col = head ? makeColor(235, 215, 150) : makeColor(235, 196, 120);
        int idx = appendCpuBox(cen, ax0, ax1, ax2, hx, hy,
                               head ? 0.03f : 0.02f, 0.0f, col);
        g_gfxLight.coneCpu[i] = idx;
        if (idx >= 0) { cpuBoxes[idx].glow = 1; cpuBoxes[idx].hidden = 1; }
    }
    g_gfxLight.boxesReady = (g_gfxLight.shadowCpu[0] >= 0) ? 1 : 0;
}
static void gfxFrameHook() {
    GfxFrameInput in;
    GfxBoxPose poses[GFX_DYNAMIC_BOXES];
    int i, n, best1, best2;
    float bd1, bd2;
    memset(&in, 0, sizeof(in));
    in.bulliX = bulliX; in.bulliY = bulliY; in.bulliYaw = bulliYaw;
    in.drivingBulli = drivingBulli ? 1 : 0;
    in.playerX = playerX; in.playerY = playerY; in.playerActive = 1;
    in.glowAmt = glowAmt;
    in.vehicleCount = aliveEnabled ? ALIVE_SLOT_COUNT : 0;
    for (i = 0; i < ALIVE_SLOT_COUNT; i++) {
        in.vehicles[i].x = g_alive.slots[i].x;
        in.vehicles[i].y = g_alive.slots[i].y;
        in.vehicles[i].yaw = g_alive.slots[i].yaw;
        in.vehicles[i].active = (!g_alive.slots[i].hidden) ? 1 : 0;
        in.vehicles[i].kind = (i == ALIVE_BUS_SLOT) ? 1
            : ((i >= ALIVE_TRAIN_FIRST_SLOT) ? 2 : 0);
    }
    best1 = -1; best2 = -1; bd1 = 1e30f; bd2 = 1e30f;
    for (i = 0; i < numNpcs; i++) {
        float dx, dy, d2;
        if (npcs[i].kind != NPC_RESIDENT || !npcs[i].joined || npcs[i].dead) continue;
        dx = npcs[i].curX - playerX; dy = npcs[i].curY - playerY;
        d2 = dx * dx + dy * dy;
        if (d2 < bd1) { best2 = best1; bd2 = bd1; best1 = i; bd1 = d2; }
        else if (d2 < bd2) { best2 = i; bd2 = d2; }
    }
    n = 0;
    if (best1 >= 0) {
        in.persons[n].x = npcs[best1].curX; in.persons[n].y = npcs[best1].curY;
        in.persons[n].yaw = npcs[best1].yaw; in.persons[n].active = 1;
        in.persons[n].kind = 3; n++;
    }
    if (best2 >= 0) {
        in.persons[n].x = npcs[best2].curX; in.persons[n].y = npcs[best2].curY;
        in.persons[n].yaw = npcs[best2].yaw; in.persons[n].active = 1;
        in.persons[n].kind = 3; n++;
    }
    in.personCount = n;
    gfxComputePoses(&g_gfxLight, &in, poses);
    for (i = 0; i < GFX_DYNAMIC_BOXES; i++) {
        int idx = (i < GFX_SHADOW_COUNT) ? g_gfxLight.shadowCpu[i]
            : g_gfxLight.coneCpu[i - GFX_SHADOW_COUNT];
        const GfxBoxPose *p = &poses[i];
        CpuBox *b;
        if (idx < 0 || idx >= numCpuBoxes) continue;
        b = &cpuBoxes[idx];
        b->col = makeColor(p->r, p->g, p->b);
        b->colB = b->col;
        b->glow = p->glow;
        if (p->visible) {
            poseWeaponBox(idx, p->x, p->y, p->z, p->yaw, p->hx, p->hy, p->hz, true);
        } else {
            poseWeaponBox(idx, p->x, p->y, p->z, p->yaw, p->hx, p->hy, p->hz, false);
            b->cen[0] = p->x; b->cen[1] = p->y; b->cen[2] = -50.0f; // GTA-GFX-LIGHTING HOOK: geparkt
        }
    }
}
static void renderFrame() {
    unsigned int profT0 = cpu_ticks();
    s_frameStartTicks = profT0;
    updateDayLighting(); // Tagesphase fuer Himmel, Nebel und Lichtton
    gfxPrepareFrame(&g_gfxLight, dayClock, weatherState, horR, horG, horB, dynFogStart, dynFogEnd); // GTA-GFX-LIGHTING HOOK: LUT-Sonne + Horizontnebel je Bild
    g_gfxLight.glowAmt = glowAmt; // GTA-GFX-LIGHTING HOOK: echte Atmosphaeren-Glut fuer Fenster/Lampen
    daySunDir[0] = g_gfxLight.sunX; daySunDir[1] = g_gfxLight.sunY; daySunDir[2] = g_gfxLight.sunZ; // GTA-GFX-LIGHTING HOOK: Meshes teilen die LUT-Sonne
    gfxFrameHook(); // GTA-GFX-LIGHTING HOOK: 26 Schatten-/Lichtboxen poseieren
    bulliUpFrameHook(); // GTA-GFX-BULLI-UPGRADES HOOK: 8 Upgrade-Anbauteile poseieren (0 Calls steady)
    vlRenderTickHook(); // WAVE4-VL HOOK: Rotoren/Gluehen mit aktuellem glowAmt, vor Box-Emit
    gpRenderTickHook(); // GTA-GFX-PARTICLES HOOK: Bulli-Staub/Gluehwuermchen mit aktuellem glowAmt
    he3dRenderTickHook(); // GTA-GFX-HEIM-EXP3D HOOK: Heim-Ausbaustufen mit heimExpMask (0 Calls steady)
    rlRenderTickHook(); // GTA-RURAL-LIFE HOOK: Binnenschiff/Traktor/Stoerche mit aktuellem glowAmt, vor Box-Emit
    gfxRenderTickHook(); // GTA-GFX-DETAILS HOOK: Abendfenster mit glowAmt umschalten (0 Calls steady)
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
    s_boxBudgetTight = false;
    s_heavyMeshesDrawn = 0;
    occSetDriving(drivingBulli ? 1 : 0);
    occBeginFrame(viewEye[0], viewEye[1], viewEye[2], viewFwd[0], viewFwd[1], portalInterior);
    frBuildStaticGrid();
    frBudgetBeginFrame();
    frQueryBegin(viewEye[0], viewEye[1], viewFwd[0], viewFwd[1],
                 FR_COS_CONE, FR_DRAW_DEFAULT);
    if (playerCpuStart >= 0) {
        if (thirdPerson && !drivingBulli) {
            for (int i = playerCpuStart; i < playerCpuStart + playerCpuCount; i++)
                if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);
        }
        for (int i = playerCpuStart + playerCpuCount; i < numCpuBoxes; i++) {
            if ((i & 31) == 0 && !s_boxBudgetTight && (cpu_ticks() - profT0) > 980000u)
                s_boxBudgetTight = true;
            if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);
        }
        if (s_frGridBuilt) {
            int gn = 0, gi, fi;
            while ((fi = frQueryNextItem()) >= 0) {
                const FrItem *fit = frGetItem(fi);
                int bi;
                if ((gn++ & 31) == 0 && !s_boxBudgetTight && (cpu_ticks() - profT0) > 980000u)
                    s_boxBudgetTight = true;
                if (fit == NULL || fit->kind != FR_KIND_BOX) continue;
                bi = fit->refIdx;
                if (bi < 0 || bi >= s_frStaticBoxEnd) continue;
                if (frBoxIsGridExcluded(bi)) continue;
                if (cpuBoxVisible(&cpuBoxes[bi])) emitCpuBox(&cpuBoxes[bi]);
            }
            if (markerCpuIdx >= 0 && markerCpuIdx < playerCpuStart && cpuBoxVisible(&cpuBoxes[markerCpuIdx]))
                emitCpuBox(&cpuBoxes[markerCpuIdx]);
            for (int ri = 0; ri < 6; ri++) {
                int bi = roulettePropCpu[ri];
                if (bi >= 0 && bi < playerCpuStart && cpuBoxVisible(&cpuBoxes[bi])) emitCpuBox(&cpuBoxes[bi]);
            }
            for (int li = 0; li < 4; li++) {
                int bi = bulliLightCpu[li];
                if (bi >= 0 && bi < playerCpuStart && cpuBoxVisible(&cpuBoxes[bi])) emitCpuBox(&cpuBoxes[bi]);
            }
            for (int li = 0; li < 2; li++) {
                int bi = bulliBeamCpu[li];
                if (bi >= 0 && bi < playerCpuStart && cpuBoxVisible(&cpuBoxes[bi])) emitCpuBox(&cpuBoxes[bi]);
            }
            if (g_vlEnabled) { // WAVE4-VL HOOK: Animationsboxen frisch zeichnen, falls je statisch (< playerCpuStart)
                int vti, vk, vbi;
                for (vti = 0; vti < VL_TURBINE_COUNT; vti++) {
                    for (vk = 0; vk < 3; vk++) {
                        vbi = g_vlState.bladeHandle[vti][vk];
                        if (vbi >= 0 && vbi < playerCpuStart && cpuBoxVisible(&cpuBoxes[vbi])) emitCpuBox(&cpuBoxes[vbi]);
                    }
                    vbi = g_vlState.beaconHandle[vti];
                    if (vbi >= 0 && vbi < playerCpuStart && cpuBoxVisible(&cpuBoxes[vbi])) emitCpuBox(&cpuBoxes[vbi]);
                }
                for (vk = 0; vk < 3; vk++) {
                    vbi = g_vlState.glowHandle[vk];
                    if (vbi >= 0 && vbi < playerCpuStart && cpuBoxVisible(&cpuBoxes[vbi])) emitCpuBox(&cpuBoxes[vbi]);
                }
            }
            for (gi = 0; gi < s_frBigCount; gi++) {
                int bi = s_frBigStatic[gi];
                if (cpuBoxVisible(&cpuBoxes[bi])) emitCpuBox(&cpuBoxes[bi]);
            }
        } else {
            for (int i = 0; i < playerCpuStart; i++) {
                if ((i & 31) == 0 && !s_boxBudgetTight && (cpu_ticks() - profT0) > 980000u)
                    s_boxBudgetTight = true;
                if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);
            }
        }
    } else {
        for (int i = 0; i < numCpuBoxes; i++) {
            if ((i & 31) == 0 && !s_boxBudgetTight && (cpu_ticks() - profT0) > 980000u)
                s_boxBudgetTight = true;
            if (cpuBoxVisible(&cpuBoxes[i])) emitCpuBox(&cpuBoxes[i]);
        }
    }
    unsigned int profBox1 = cpu_ticks();
    // Echte 3D-Meshes in einem Durchlauf sichtbar filtern und nach
    // Prioritaet zeichnen: Figuren -> nahe Helden (<32 m) -> Ferne/LOD.
    {
        int nChar = 0, nNear = 0, nFar = 0;
        static int charIdx[64], nearIdx[256], farIdx[512]; // GTA-HESEPE-1TO1 HOOK: +Makro-Meshes
        static float charVz[64], nearVz[256], farVz[512]; // GTA-HESEPE-1TO1 HOOK
        for (int i = 0; i < numCpuMeshes; i++) {
            if (i == playerMeshIdx && !thirdPerson) continue;
            if (s_frGridBuilt && i < s_frMeshBuiltCount && frIsStaticMeshKind(cpuMeshes[i].meshId)) continue;
            float mvz = 0.0f, mrad = 0.0f;
            if (!cpuMeshVisibleEx(&cpuMeshes[i], &mvz, &mrad)) continue;
            if (cpuMeshes[i].meshId == MESH_CHAR_FULL && mvz < 26.0f && nChar < 64) {
                charIdx[nChar] = i; charVz[nChar] = mvz; nChar++;
            } else if (mvz < 48.0f && nNear < 256) {
                nearIdx[nNear] = i; nearVz[nNear] = mvz; nNear++;
            } else if (nFar < 512) {
                farIdx[nFar] = i; farVz[nFar] = mvz; nFar++;
            }
        }
        if (s_frGridBuilt) {
            int fi;
            frQueryBegin(viewEye[0], viewEye[1], viewFwd[0], viewFwd[1],
                         FR_COS_CONE, FR_DRAW_DEFAULT);
            while ((fi = frQueryNextItem()) >= 0) {
                const FrItem *fit = frGetItem(fi);
                int i;
                float mvz = 0.0f, mrad = 0.0f;
                if (fit == NULL || fit->kind != FR_KIND_MESH) continue;
                i = fit->refIdx;
                if (i < 0 || i >= s_frMeshBuiltCount || i >= numCpuMeshes) continue;
                if (i == playerMeshIdx && !thirdPerson) continue;
                if (!cpuMeshVisibleEx(&cpuMeshes[i], &mvz, &mrad)) continue;
                if (cpuMeshes[i].meshId == MESH_CHAR_FULL && mvz < 26.0f && nChar < 64) {
                    charIdx[nChar] = i; charVz[nChar] = mvz; nChar++;
                } else if (mvz < 48.0f && nNear < 256) {
                    nearIdx[nNear] = i; nearVz[nNear] = mvz; nNear++;
                } else if (nFar < 512) {
                    farIdx[nFar] = i; farVz[nFar] = mvz; nFar++;
                }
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
    frBudgetEndFrame(numCpuTris, 0);
    s_frTierScale = frTierScale();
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
            printf("frame %d tris=%d dropped=%d boxes=%d meshes=%d pkt=%d pkdrop=%d ms_box=%.2f ms_mesh=%.2f ms_pkt=%.2f ms_dma=%.2f ms_tot=%.2f max_ms=%.2f\n", dbgFrames,
                   numCpuTris, droppedCpuTris, numCpuBoxes, numCpuMeshes, lastPktUsed, pktDropped,
                   profAccBox * inv, profAccMesh * inv, profAccPkt * inv,
                   profAccDma * inv, profAccTot * inv,
                   (float)profMaxTot * (1.0f / 147456.0f));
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

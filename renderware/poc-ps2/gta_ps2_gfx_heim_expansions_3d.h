// Sichtbare 3D-Heim-Ausbaustufen auf dem LAB-Campus fuer die PS2
// (Grafik-Pfeiler 15). Reines C++98 (ee-g++ 3.2.3), ohne Heap,
// ohne STL und ohne Laufzeit-Winkelfunktionen: nur eine
// const-Tabelle, ein kleiner Zustand und Host-Rueckrufe.
//
// Budget (hart): exakt 24 dynamische Boxen ab dem Spieler-Block
// (Index >= playerCpuStart im Host), keine Wandkollisionen.
// Je Ausbau-Bit aus gta_heim_expansion.h (heimExpMask) genau
// 6 Boxen; abgeschaltete Ausbauten parken sauber auf z = -50 m.
//
// Bit 0 EXP_SOLARDACH (Slots 0..5, LAB-Hallendach): 4 tiefblaue
// Photovoltaik-Module (26,56,112) auf 2 silbernen Halteschienen.
// Die Halle ist x [-14,15..14,15], y [-8,15..8,15]; ihre Decken-
// binder liegen bei z = 5,80..6,20 m, Dachdeck-Oberkante 6,54 m
// (wt-172 P0-Skalierung). Die Schienen sitzen mit Unterkante
// 6,54 m direkt auf dem Dachdeck (cz = 6,60 m), die Module mit
// Unterkante 6,66 m darauf (cz = 6,73 m, hz = 0,07 m). Kein
// Eingriff in den Tuerbereich, weil alles ueber dem Dach liegt.
//
// Bit 1 EXP_SPRACHKURS (Slots 6..11, Ost-Hof): offener Holz-
// Lernpavillon bei (25,-12) Osthof-Suedecke: Dach, 2 Pfosten, Tisch, Bank
// und eine weisse Lehrtafel (242,244,248) an der Nordseite.
// Der Ost-Hof liegt oestlich der Hallenwand (x = 14,15); der
// Tuer-Korridor x [-2..2] an der Suedwand bleibt frei.
//
// Bit 2 EXP_GARTEN (Slots 12..17, West-Hof): 3 Holz-Hochbeete
// (126,84,48) bei x = -21,0 mit je einer gruenen Gemuesekrone
// (54,142,58) obendrauf, westlich der Hallenwand (x = -14,15).
//
// Bit 3 EXP_WALLBOX (Slots 18..23, Bulli-Parkplatz): dunkel-
// graue Ladesaeule bei (-10,6,-15,5), 4,1 m westlich der
// Bulli-Mitte (-6,5,-15,5) und damit ausserhalb des Start-
// Rechtecks (Van 4,8 x 2,0 m plus 1,0 m Rand). Gehaeuse,
// Rahmenkappe, Kabelhalter zur Bulli-Seite, eine flache
// Bodenmarkierung und 2 leuchtend gruene LED-Streifen
// (46,235,112) mit glow = 1 an der Ostflanke der Saeule.
//
// Dirty-Maske (lastMask): he3dTick vergleicht die Maske mit
// dem letzten Stand. Bei unveraenderter heimExpMask geht
// exakt 0 Host-Aufruf raus; schaltet ein Bit um, werden nur
// die 6 Slots dieses Ausbaus neu gesetzt (Slots, die schon
// im Zielzustand sind, bleiben lokal als sauber markiert).
// Die Boxen werden beim Bau geparkt angelegt; der erste Tick
// mit der echten Maske stellt den Zielzustand her.
//
// Host-Vertrag wie bei den Schwester-Modulen: addBox meldet
// eine achsparallele Box mit Mittelpunkt und Halbmassen in
// reiner Farbe (glow 1 = Leuchtflaeche) und liefert den
// stabilen Box-Index oder -1. updateBox setzt Mittelpunkt,
// Halbmassen, Farbe und Leuchtflagge einer gemeldeten Box
// neu (1 = ok). Empfohlener Adapter: appendCpuBox plus
// volles Nachsetzen der Boxfelder. Diese Datei kennt keinen
// Renderer und keine Wandkollisionen.
#ifndef GTA_PS2_GFX_HEIM_EXPANSIONS_3D_H
#define GTA_PS2_GFX_HEIM_EXPANSIONS_3D_H

#include <stddef.h>

#define HE3D_BOX_COUNT 24
#define HE3D_PER_EXPANSION 6
#define HE3D_PARK_Z (-50.0f)
#define HE3D_EXP_COUNT 4

// Bit-Maske der Ausbauten (deckt heimExpMask aus
// gta_heim_expansion.h: EXP_SOLARDACH/SPRACHKURS/GARTEN/WALLBOX).
#define HE3D_BIT_SOLARDACH 0x1u
#define HE3D_BIT_SPRACHKURS 0x2u
#define HE3D_BIT_GARTEN 0x4u
#define HE3D_BIT_WALLBOX 0x8u
#define HE3D_MASK_ALL 0xFu

// Slot-Gruppen (nur Doku, Zaehlung und Vorschau).
#define HE3D_GROUP_SOLAR 0
#define HE3D_GROUP_SPRACHKURS 1
#define HE3D_GROUP_GARTEN 2
#define HE3D_GROUP_WALLBOX 3

// Teile je Ausbau (part-Feld der Tabelle).
#define HE3D_PART_SOLAR_MODULE 0   // Solarmodul tiefblau
#define HE3D_PART_SOLAR_RAIL 1     // Halteschiene silbern
#define HE3D_PART_PAV_ROOF 0       // Pavillon: Dach
#define HE3D_PART_PAV_POST_L 1     // Pavillon: Pfosten links
#define HE3D_PART_PAV_POST_R 2     // Pavillon: Pfosten rechts
#define HE3D_PART_PAV_TABLE 3      // Pavillon: Tisch
#define HE3D_PART_PAV_BENCH 4      // Pavillon: Bank
#define HE3D_PART_PAV_BOARD 5      // Pavillon: weisse Lehrtafel
#define HE3D_PART_BED 0            // Hochbeet: Holzkasten
#define HE3D_PART_CROWN 1          // Hochbeet: gruene Krone
#define HE3D_PART_WB_BODY 0        // Wallbox: Gehaeuse dunkelgrau
#define HE3D_PART_WB_CAP 1         // Wallbox: Rahmenkappe
#define HE3D_PART_WB_CABLE 2       // Wallbox: Kabelhalter
#define HE3D_PART_WB_GROUND 3      // Wallbox: Bodenmarkierung
#define HE3D_PART_WB_LED_TOP 4     // Wallbox: LED-Streifen oben (glow)
#define HE3D_PART_WB_LED_LOW 5     // Wallbox: LED-Streifen unten (glow)

// Farben der Ausbauten (exakte Vorgaben).
#define HE3D_SOLAR_R 26
#define HE3D_SOLAR_G 56
#define HE3D_SOLAR_B 112
#define HE3D_RAIL_R 176
#define HE3D_RAIL_G 182
#define HE3D_RAIL_B 190
#define HE3D_BOARD_R 242
#define HE3D_BOARD_G 244
#define HE3D_BOARD_B 248
#define HE3D_BED_R 126
#define HE3D_BED_G 84
#define HE3D_BED_B 48
#define HE3D_CROWN_R 54
#define HE3D_CROWN_G 142
#define HE3D_CROWN_B 58
#define HE3D_WB_LED_R 46
#define HE3D_WB_LED_G 235
#define HE3D_WB_LED_B 112

struct He3dDef {
    int group;
    int part;
    unsigned int bit;
    float x;
    float y;
    float cz;
    float hx;
    float hy;
    float hz;
    int r;
    int g;
    int b;
    int glow;
};

// Die 24 Ausbau-Boxen in Baufolge (Meter, Ursprung Hallenmitte).
// Jede Gruppe haelt ihre Bauart-Reihenfolge ein; der _test
// vergleicht diese Tabelle zeilengenau mit dem Kompilat.
static const He3dDef kHe3dDefs[HE3D_BOX_COUNT] = {
    // Bit 0 Solardach: 4 Module (26,56,112) + 2 Schienen silbern.
    {HE3D_GROUP_SOLAR, HE3D_PART_SOLAR_RAIL, HE3D_BIT_SOLARDACH,
     0.0f, 3.0f, 6.60f, 7.5f, 0.12f, 0.06f, HE3D_RAIL_R, HE3D_RAIL_G, HE3D_RAIL_B, 0},
    {HE3D_GROUP_SOLAR, HE3D_PART_SOLAR_RAIL, HE3D_BIT_SOLARDACH,
     0.0f, -3.0f, 6.60f, 7.5f, 0.12f, 0.06f, HE3D_RAIL_R, HE3D_RAIL_G, HE3D_RAIL_B, 0},
    {HE3D_GROUP_SOLAR, HE3D_PART_SOLAR_MODULE, HE3D_BIT_SOLARDACH,
     -6.0f, 3.0f, 6.73f, 2.2f, 1.4f, 0.07f, HE3D_SOLAR_R, HE3D_SOLAR_G, HE3D_SOLAR_B, 0},
    {HE3D_GROUP_SOLAR, HE3D_PART_SOLAR_MODULE, HE3D_BIT_SOLARDACH,
     6.0f, 3.0f, 6.73f, 2.2f, 1.4f, 0.07f, HE3D_SOLAR_R, HE3D_SOLAR_G, HE3D_SOLAR_B, 0},
    {HE3D_GROUP_SOLAR, HE3D_PART_SOLAR_MODULE, HE3D_BIT_SOLARDACH,
     -6.0f, -3.0f, 6.73f, 2.2f, 1.4f, 0.07f, HE3D_SOLAR_R, HE3D_SOLAR_G, HE3D_SOLAR_B, 0},
    {HE3D_GROUP_SOLAR, HE3D_PART_SOLAR_MODULE, HE3D_BIT_SOLARDACH,
     6.0f, -3.0f, 6.73f, 2.2f, 1.4f, 0.07f, HE3D_SOLAR_R, HE3D_SOLAR_G, HE3D_SOLAR_B, 0},
    // Bit 1 Sprachkurs-Pavillon auf dem Ost-Hof (25,-12) Osthof-Suedecke.
    {HE3D_GROUP_SPRACHKURS, HE3D_PART_PAV_ROOF, HE3D_BIT_SPRACHKURS,
     25.0f, -12.0f, 2.45f, 1.9f, 1.4f, 0.07f, 110, 75, 45, 0},
    {HE3D_GROUP_SPRACHKURS, HE3D_PART_PAV_POST_L, HE3D_BIT_SPRACHKURS,
     23.3f, -12.0f, 1.15f, 0.09f, 0.09f, 1.15f, 100, 68, 40, 0},
    {HE3D_GROUP_SPRACHKURS, HE3D_PART_PAV_POST_R, HE3D_BIT_SPRACHKURS,
     26.7f, -12.0f, 1.15f, 0.09f, 0.09f, 1.15f, 100, 68, 40, 0},
    {HE3D_GROUP_SPRACHKURS, HE3D_PART_PAV_TABLE, HE3D_BIT_SPRACHKURS,
     25.0f, -12.0f, 0.72f, 1.3f, 0.5f, 0.06f, 150, 105, 62, 0},
    {HE3D_GROUP_SPRACHKURS, HE3D_PART_PAV_BENCH, HE3D_BIT_SPRACHKURS,
     25.0f, -13.1f, 0.45f, 1.3f, 0.22f, 0.08f, 150, 105, 62, 0},
    {HE3D_GROUP_SPRACHKURS, HE3D_PART_PAV_BOARD, HE3D_BIT_SPRACHKURS,
     25.0f, -10.6f, 1.25f, 1.1f, 0.06f, 0.65f,
     HE3D_BOARD_R, HE3D_BOARD_G, HE3D_BOARD_B, 0},
    // Bit 2 Gemeinschaftsgarten auf dem West-Hof (x = -19,4).
    {HE3D_GROUP_GARTEN, HE3D_PART_BED, HE3D_BIT_GARTEN,
     -19.4f, 2.0f, 0.35f, 1.6f, 0.45f, 0.35f, HE3D_BED_R, HE3D_BED_G, HE3D_BED_B, 0},
    {HE3D_GROUP_GARTEN, HE3D_PART_CROWN, HE3D_BIT_GARTEN,
     -19.4f, 2.0f, 0.78f, 1.45f, 0.35f, 0.28f, HE3D_CROWN_R, HE3D_CROWN_G, HE3D_CROWN_B, 0},
    {HE3D_GROUP_GARTEN, HE3D_PART_BED, HE3D_BIT_GARTEN,
     -19.4f, -1.0f, 0.35f, 1.6f, 0.45f, 0.35f, HE3D_BED_R, HE3D_BED_G, HE3D_BED_B, 0},
    {HE3D_GROUP_GARTEN, HE3D_PART_CROWN, HE3D_BIT_GARTEN,
     -19.4f, -1.0f, 0.78f, 1.45f, 0.35f, 0.28f, HE3D_CROWN_R, HE3D_CROWN_G, HE3D_CROWN_B, 0},
    {HE3D_GROUP_GARTEN, HE3D_PART_BED, HE3D_BIT_GARTEN,
     -19.4f, -4.0f, 0.35f, 1.6f, 0.45f, 0.35f, HE3D_BED_R, HE3D_BED_G, HE3D_BED_B, 0},
    {HE3D_GROUP_GARTEN, HE3D_PART_CROWN, HE3D_BIT_GARTEN,
     -19.4f, -4.0f, 0.78f, 1.45f, 0.35f, 0.28f, HE3D_CROWN_R, HE3D_CROWN_G, HE3D_CROWN_B, 0},
    // Bit 3 Wallbox neben dem Bulli-Parkplatz (-10,6,-15,5).
    {HE3D_GROUP_WALLBOX, HE3D_PART_WB_BODY, HE3D_BIT_WALLBOX,
     -10.6f, -15.5f, 0.65f, 0.28f, 0.45f, 0.65f, 52, 55, 60, 0},
    {HE3D_GROUP_WALLBOX, HE3D_PART_WB_CAP, HE3D_BIT_WALLBOX,
     -10.6f, -15.5f, 1.34f, 0.32f, 0.5f, 0.06f, 150, 155, 162, 0},
    {HE3D_GROUP_WALLBOX, HE3D_PART_WB_CABLE, HE3D_BIT_WALLBOX,
     -10.28f, -15.5f, 0.9f, 0.08f, 0.3f, 0.35f, 40, 40, 44, 0},
    {HE3D_GROUP_WALLBOX, HE3D_PART_WB_GROUND, HE3D_BIT_WALLBOX,
     -10.6f, -15.5f, 0.03f, 0.55f, 0.55f, 0.03f, 220, 200, 60, 0},
    {HE3D_GROUP_WALLBOX, HE3D_PART_WB_LED_TOP, HE3D_BIT_WALLBOX,
     -10.28f, -15.5f, 1.15f, 0.03f, 0.28f, 0.06f,
     HE3D_WB_LED_R, HE3D_WB_LED_G, HE3D_WB_LED_B, 1},
    {HE3D_GROUP_WALLBOX, HE3D_PART_WB_LED_LOW, HE3D_BIT_WALLBOX,
     -10.28f, -15.5f, 0.95f, 0.03f, 0.28f, 0.06f,
     HE3D_WB_LED_R, HE3D_WB_LED_G, HE3D_WB_LED_B, 1}
};

// Host-Rueckrufe (siehe Kopf). ctx wird unveraendert durchgereicht.
typedef int (*He3dAddBoxFn)(void *ctx, float cx, float cy, float cz,
                             float hx, float hy, float hz,
                             int r, int g, int b, int glow);
typedef int (*He3dUpdateBoxFn)(void *ctx, int idx,
                               float cx, float cy, float cz,
                               float hx, float hy, float hz,
                               int r, int g, int b, int glow);

struct He3dHost {
    He3dAddBoxFn addBox;
    He3dUpdateBoxFn updateBox;
    void *ctx;
};

// Laufzustand: gebaute Box-Indizes, zuletzt gesetzte Maske
// (Dirty-Merker) plus je Slot das zuletzt Gesendete, damit
// ein Maskenwechsel nur die betroffenen 6 Slots meldet.
struct He3dState {
    int built;
    int boxIdx[HE3D_BOX_COUNT];
    unsigned int lastMask;
    float lastX[HE3D_BOX_COUNT];
    float lastY[HE3D_BOX_COUNT];
    float lastZ[HE3D_BOX_COUNT];
    float lastHx[HE3D_BOX_COUNT];
    float lastHy[HE3D_BOX_COUNT];
    float lastHz[HE3D_BOX_COUNT];
    int lastR[HE3D_BOX_COUNT];
    int lastG[HE3D_BOX_COUNT];
    int lastB[HE3D_BOX_COUNT];
    int lastGlow[HE3D_BOX_COUNT];
    int lastValid[HE3D_BOX_COUNT];
    int builtBoxes;
    int addCalls;
    int updateCalls;
};

static inline unsigned int he3dMaskClean(unsigned int mask) {
    return mask & HE3D_MASK_ALL;
}

static inline int he3dHasBit(unsigned int mask, unsigned int bit) {
    return (he3dMaskClean(mask) & bit) != 0u ? 1 : 0;
}

// Sichtbare Slots bei einer Maske zaehlen (fuer Test/Diagnose).
static inline int he3dVisibleCount(unsigned int mask) {
    int n = 0;
    int i;
    for (i = 0; i < HE3D_BOX_COUNT; i++) {
        if (he3dHasBit(mask, kHe3dDefs[i].bit)) n++;
    }
    return n;
}

// Einen Slot nur dann an den Host melden, wenn sich ein
// gesendeter Wert seit dem letzten Senden wirklich geaendert
// hat (Dirty-Flag je Slot). Rueckgabe 1 = gesendet.
static inline int he3dSendSlot(He3dState *st, He3dHost *host, int slot,
                        float cx, float cy, float cz,
                        float hx, float hy, float hz,
                        int r, int g, int b, int glow) {
    int idx;
    if (st == NULL || host == NULL || host->updateBox == NULL) return 0;
    if (slot < 0 || slot >= HE3D_BOX_COUNT) return 0;
    idx = st->boxIdx[slot];
    if (idx < 0) return 0;
    if (st->lastValid[slot]
        && st->lastX[slot] == cx && st->lastY[slot] == cy
        && st->lastZ[slot] == cz && st->lastHx[slot] == hx
        && st->lastHy[slot] == hy && st->lastHz[slot] == hz
        && st->lastR[slot] == r && st->lastG[slot] == g
        && st->lastB[slot] == b && st->lastGlow[slot] == glow) {
        return 0;
    }
    if (!host->updateBox(host->ctx, idx, cx, cy, cz,
                         hx, hy, hz, r, g, b, glow)) {
        return 0;
    }
    st->lastX[slot] = cx;
    st->lastY[slot] = cy;
    st->lastZ[slot] = cz;
    st->lastHx[slot] = hx;
    st->lastHy[slot] = hy;
    st->lastHz[slot] = hz;
    st->lastR[slot] = r;
    st->lastG[slot] = g;
    st->lastB[slot] = b;
    st->lastGlow[slot] = glow;
    st->lastValid[slot] = 1;
    st->updateCalls++;
    return 1;
}

// Zustand nullen: alle Slots geparkt, Maske ungueltig (der
// erste Tick stellt den Zielzustand der echten Maske her).
static inline void he3dReset(He3dState *st) {
    int i;
    if (st == NULL) return;
    st->built = 0;
    for (i = 0; i < HE3D_BOX_COUNT; i++) {
        st->boxIdx[i] = -1;
        st->lastX[i] = 0.0f;
        st->lastY[i] = 0.0f;
        st->lastZ[i] = HE3D_PARK_Z;
        st->lastHx[i] = 0.0f;
        st->lastHy[i] = 0.0f;
        st->lastHz[i] = 0.0f;
        st->lastR[i] = 0;
        st->lastG[i] = 0;
        st->lastB[i] = 0;
        st->lastGlow[i] = 0;
        st->lastValid[i] = 0;
    }
    st->lastMask = 0xFFFFFFFFu;
    st->builtBoxes = 0;
    st->addCalls = 0;
    st->updateCalls = 0;
}

// Alle 24 Slots geparkt (z = -50) an den Host melden: genau
// eine addBox je Slot, keine Wandkollisionen. Der Park-Stand
// wird als letztes Gesendetes festgehalten, damit ein erster
// Tick mit Maske 0 garantiert 0 updateBox-Aufrufe kostet.
// Rueckgabe = Zahl erfolgreich gebuchter Boxen.
static inline int he3dBuild(He3dState *st, He3dHost *host) {
    int i;
    int built = 0;
    if (st == NULL) return 0;
    he3dReset(st);
    if (host == NULL || host->addBox == NULL) return 0;
    for (i = 0; i < HE3D_BOX_COUNT; i++) {
        const He3dDef *d = &kHe3dDefs[i];
        int idx = host->addBox(host->ctx, 0.0f, 0.0f, HE3D_PARK_Z,
                               d->hx, d->hy, d->hz,
                               d->r, d->g, d->b, 0);
        st->addCalls++;
        st->boxIdx[i] = idx;
        if (idx >= 0) {
            built++;
            st->lastX[i] = 0.0f;
            st->lastY[i] = 0.0f;
            st->lastZ[i] = HE3D_PARK_Z;
            st->lastHx[i] = d->hx;
            st->lastHy[i] = d->hy;
            st->lastHz[i] = d->hz;
            st->lastR[i] = d->r;
            st->lastG[i] = d->g;
            st->lastB[i] = d->b;
            st->lastGlow[i] = 0;
            st->lastValid[i] = 1;
        }
    }
    st->builtBoxes = built;
    st->built = (built == HE3D_BOX_COUNT) ? 1 : 0;
    return built;
}

// Ausbau-Stand auf die Boxen schreiben. Bei unveraenderter
// Maske ist das exakt 0 Host-Aufrufe (lastMask-Dirty). Schaltet
// ein Bit um, werden nur die 6 Slots dieses Ausbaus gesetzt.
// Rueckgabe = Zahl gesendeter updateBox-Aufrufe in diesem Tick.
static inline int he3dTick(He3dState *st, He3dHost *host, unsigned int mask) {
    unsigned int clean;
    int sent = 0;
    int i;
    if (st == NULL || host == NULL || host->updateBox == NULL) return 0;
    if (!st->built) return 0;
    clean = he3dMaskClean(mask);
    if (clean == st->lastMask) return 0;
    for (i = 0; i < HE3D_BOX_COUNT; i++) {
        const He3dDef *d = &kHe3dDefs[i];
        if (he3dHasBit(clean, d->bit)) {
            sent += he3dSendSlot(st, host, i, d->x, d->y, d->cz,
                                 d->hx, d->hy, d->hz,
                                 d->r, d->g, d->b, d->glow);
        } else {
            sent += he3dSendSlot(st, host, i, 0.0f, 0.0f, HE3D_PARK_Z,
                                 d->hx, d->hy, d->hz,
                                 d->r, d->g, d->b, 0);
        }
    }
    st->lastMask = clean;
    return sent;
}

#endif // GTA_PS2_GFX_HEIM_EXPANSIONS_3D_H

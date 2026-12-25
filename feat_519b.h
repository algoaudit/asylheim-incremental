// feat_519b.h - 519b Strassenmoebel (Spur I)

// Zaun/Schild: Kenney Nature Kit 2.1 (CC0). Poller/Leitpfosten/

// Briefkasten/Fahrradstaender: Grundformen-Meshes (Generator make519b.py).

// Laterne/Bank/Tonne/Verkehrsschild: Bestands-Meshes, nur neue Plaetze.

#ifndef FEAT_519B_H
#define FEAT_519B_H

// Items: x, y, yaw, mass, art, kollision

static const float kFurn519[51][6] = {
    {-54.19f, -29.55f, 3.14159f, 1.000f, 0.0f, 0.35f}, // 599: Laterne von Fahrbahn (d1,9) auf suedl. Verge (d3,4)
    {-33.000f, -28.300f, 3.14159f, 1.000f, 0.0f, 0.35f},
    {-11.000f, -28.300f, 3.14159f, 1.000f, 0.0f, 0.35f},
    {11.000f, -28.300f, 3.14159f, 1.000f, 0.0f, 0.35f},
    {33.000f, -28.300f, 3.14159f, 1.000f, 0.0f, 0.35f},
    {55.000f, -28.300f, 3.14159f, 1.000f, 0.0f, 0.35f},
    {-44.000f, -35.650f, 0.00000f, 1.000f, 1.0f, 0.35f},
    {-22.000f, -35.650f, 0.00000f, 1.000f, 1.0f, 0.35f},
    {0.000f, -35.650f, 0.00000f, 1.000f, 1.0f, 0.35f},
    {22.000f, -35.650f, 0.00000f, 1.000f, 1.0f, 0.35f},
    {44.000f, -35.650f, 0.00000f, 1.000f, 1.0f, 0.35f},
    {-9.000f, -20.600f, 1.57080f, 1.000f, 2.0f, 0.00f},
    {49.000f, -54.000f, 3.14159f, 1.000f, 2.0f, 0.00f},
    {-44.89f, -15.45f, 0.00000f, 1.000f, 2.0f, 0.00f}, // 599: Bank von Fahrbahn (d0,8) auf noerdl. Verge (d3,4)
    {0.400f, -24.600f, 0.00000f, 1.000f, 3.0f, 0.00f},
    {-16.600f, -35.720f, 0.00000f, 1.000f, 3.0f, 0.00f},
    {-36.000f, -17.900f, 0.00000f, 1.000f, 3.0f, 0.00f},
    {-28.200f, -27.900f, -1.57080f, 1.000f, 4.0f, 0.30f},
    {36.200f, -27.900f, -1.57080f, 1.000f, 4.0f, 0.30f},
    {-8.400f, -27.900f, -1.57080f, 1.000f, 4.0f, 0.30f},
    {-5.000f, -17.900f, 3.14159f, 1.000f, 5.0f, 0.30f},
    {50.500f, -53.000f, 3.14159f, 1.000f, 5.0f, 0.30f},
    {-54.500f, -17.900f, 0.00000f, 1.000f, 5.0f, 0.30f},
    {-31.400f, -28.000f, 0.00000f, 1.000f, 6.0f, 0.30f},
    {-28.600f, -36.000f, 0.00000f, 1.000f, 6.0f, 0.30f},
    {-31.400f, -36.000f, 0.00000f, 1.000f, 6.0f, 0.30f},
    {39.400f, -28.000f, 0.00000f, 1.000f, 6.0f, 0.30f},
    {36.600f, -36.000f, 0.00000f, 1.000f, 6.0f, 0.30f},
    {39.400f, -36.000f, 0.00000f, 1.000f, 6.0f, 0.30f},
    {-8.600f, -18.300f, 0.00000f, 1.000f, 6.0f, 0.30f},
    {-14.600f, -35.720f, 0.00000f, 1.000f, 7.0f, 0.30f},
    {12.600f, -35.720f, 0.00000f, 1.000f, 7.0f, 0.30f},
    {56.500f, -59.600f, 3.14159f, 1.000f, 7.0f, 0.30f},
    {2.200f, -22.800f, 1.57080f, 1.000f, 8.0f, 0.00f},
    {-36.97f, -18.42f, 0.00000f, 1.000f, 8.0f, 0.00f}, // 599: Radstaender von Fahrbahnrand (d2,4) auf suedl. Verge (d3,4)
    {47.000f, -53.200f, 0.00000f, 1.000f, 8.0f, 0.00f},
    {26.500f, -23.500f, 1.57080f, 1.000f, 8.0f, 0.00f},
    {-144.000f, -28.150f, 0.00000f, 1.000f, 9.0f, 0.25f},
    {-120.000f, -28.150f, 0.00000f, 1.000f, 9.0f, 0.25f},
    {-96.000f, -28.150f, 0.00000f, 1.000f, 9.0f, 0.25f},
    {-66.000f, -28.150f, 0.00000f, 1.000f, 9.0f, 0.25f},
    {72.000f, -28.150f, 0.00000f, 1.000f, 9.0f, 0.25f},
    {96.000f, -28.150f, 0.00000f, 1.000f, 9.0f, 0.25f},
    {120.000f, -28.150f, 0.00000f, 1.000f, 9.0f, 0.25f},
    {144.000f, -28.150f, 0.00000f, 1.000f, 9.0f, 0.25f},
    {-129.000f, -35.800f, 3.14159f, 1.000f, 9.0f, 0.25f},
    {-108.000f, -35.800f, 3.14159f, 1.000f, 9.0f, 0.25f},
    {-84.000f, -35.800f, 3.14159f, 1.000f, 9.0f, 0.25f},
    {84.000f, -35.800f, 3.14159f, 1.000f, 9.0f, 0.25f},
    {108.000f, -35.800f, 3.14159f, 1.000f, 9.0f, 0.25f},
    {129.000f, -35.800f, 3.14159f, 1.000f, 9.0f, 0.25f},
    // 536a-Fix A3: Wegweiser (y=-69,8), Zaunreihe (y=-68,5) und der Einzelzaun (69,-53,4) am gestrichenen Suedring gestrichen.
};

static void build519Furniture() {

    for (int i = 0; i < 51; i++) { // 536a-Fix A3

        float fx = kFurn519[i][0], fy = kFurn519[i][1], fyaw = kFurn519[i][2];

        float fs = kFurn519[i][3];

        int art = (int)kFurn519[i][4];

        if (art == 0 || art == 1) { // Laterne Bestand + Glow-Kopf

            addMeshInst(MESH_LAMP568, fx, fy, 0.0f, fyaw, 1.05f * fs, 1.05f * fs, 1.60f * fs, 128, 128, 128, 60.0f); // 568 CC0 street_lamp_01

            addGlowBox(fx, fy, 3.88f, 0.14f, 0.14f, 0.14f, makeColor(255, 214, 130)); // 568 Kopfmitte Glas 2427mm x1,60

        } else if (art == 2) addMeshInst(MESH_BENCH, fx, fy, 0.0f, fyaw, fs, fs, fs, 128, 128, 128, 30.0f);

        else if (art == 3) { static const unsigned char binPal549[4][3] = {{128,128,128},{122,124,122},{132,130,128},{126,126,126}}; const unsigned char *bp549 = binPal549[i & 3]; addMeshInst(MESH_TRASH_BIN, fx, fy, 0.0f, fyaw, fs, fs, fs, bp549[0], bp549[1], bp549[2], 30.0f); } // 549 Tonnenfarben

        else if (art == 4) { addMeshInst(MESH_STREET_SIGN, fx, fy, 0.0f, fyaw, fs, fs, fs, 128, 128, 128, 40.0f); addSignQuad(SIGN549_T30, fx, fy - 0.02f * fs, 1.82f * fs, 0.88f * fs, 0.57f * fs, -1.5708f); } // 549 Tempo-30 zur Strasse

        else if (art == 5) addMeshInst(MESH_SIGN519, fx, fy, 0.0f, fyaw, fs, fs, fs, 128, 128, 128, 40.0f);

        else if (art == 6) addMeshInst(MESH_BOLLARD519, fx, fy, 0.0f, fyaw, fs, fs, fs, 128, 128, 128, 30.0f);

        else if (art == 7) addMeshInst(MESH_MAILBOX519, fx, fy, 0.0f, fyaw, fs, fs, fs, 128, 128, 128, 30.0f);

        else if (art == 8) addMeshInst(MESH_BIKERACK519, fx, fy, 0.0f, fyaw, fs, fs, fs, 128, 128, 128, 30.0f);

        else if (art == 9) addMeshInst(MESH_GUIDEPOST519, fx, fy, 0.0f, fyaw, fs, fs, fs, 128, 128, 128, 30.0f);

        else addMeshInst(MESH_FENCE519, fx, fy, 0.0f, fyaw, fs, 1.0f, 1.0f, 128, 128, 128, 40.0f);

        float kol = kFurn519[i][5];

        if (kol > 0.0f) addCollisionBox(fx, fy, kol, kol);

    }

    printf("[519b] furn=%d\n", 51); // 536a-Fix A3

    fflush(stdout);

}
#endif

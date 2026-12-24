// feat_568.h - 568 CC0-Beweis: geparkte Mint-Hatchbacks als Vollmodelle (Raeder im Mesh).
// Laterne laeuft ueber feat_519b (MESH_LAMP568); Verkehrsauto 0 ist kind 7 in der Hauptdatei.
// 595c: Hof/Lot-568er zusaetzlich als Park-TrafficCars registriert (einsteigbar wie makeCar-Parker).
#ifndef FEAT_568_H
#define FEAT_568_H
static void build568Parked() {
    int li568[4];
    int meshLot568 = addMeshInst(MESH_CAR568, -41.5f, -39.5f, 0.0f, 1.5708f, 1.0f, 1.0f, 1.0f, 128, 128, 128, 100.0f); // 568 Lot westlich Privatauto
    addGlowBox(-42.12f, -41.45f, 0.72f, 0.17f, 0.05f, 0.09f, makeColor(255, 240, 190)); li568[0] = lastCpuBoxIdx; // 568 Front Nase sued
    addGlowBox(-40.88f, -41.45f, 0.72f, 0.17f, 0.05f, 0.09f, makeColor(255, 240, 190)); li568[1] = lastCpuBoxIdx; // 568 Front Nase sued
    addGlowBox(-42.12f, -37.55f, 0.78f, 0.17f, 0.05f, 0.09f, makeColor(170, 38, 32)); li568[2] = lastCpuBoxIdx; // 568 Ruecklicht
    addGlowBox(-40.88f, -37.55f, 0.78f, 0.17f, 0.05f, 0.09f, makeColor(170, 38, 32)); li568[3] = lastCpuBoxIdx; // 568 Ruecklicht
    { int wallLot568 = addWallCol(-41.5f, -39.5f, 1.85f, 4.5f); // 595c statt addCollisionBox (Originalmasse): Kollision gehoert zum Wagen (beim Klauen aus)
      register568Parked595(meshLot568, wallLot568, 1.5708f, li568); }
    { // 568 Hofauto im LAB522-Frame: lokal (6.5,-20.5) -> Welt (Konstanten wie kLab522*)
        const float kHCx568 = -827.4509f, kHCy568 = 558.7380f, kC568 = 0.704626f, kS568 = 0.709579f;
        float hx568 = kHCx568 + 6.5f * kC568 + 20.5f * kS568;
        float hy568 = kHCy568 + 6.5f * kS568 - 20.5f * kC568;
        float yaw568 = 0.7889f; // Laenge entlang lokaler X-Achse (NE)
        int meshHof568 = addMeshInst(MESH_CAR568, hx568, hy568, 0.0f, yaw568, 1.0f, 1.0f, 1.0f, 128, 128, 128, 100.0f); // 568 Hof (Ship-Bild)
        float fx568 = hx568 - cosf(yaw568) * 2.0f, fy568 = hy568 - sinf(yaw568) * 2.0f; // Front (lokal -Y)
        float lx568 = -sinf(yaw568) * 0.62f, ly568 = cosf(yaw568) * 0.62f; // seitlich (lokal +X)
        addGlowBox(fx568 + lx568, fy568 + ly568, 0.72f, 0.14f, 0.14f, 0.09f, makeColor(255, 240, 190)); li568[0] = lastCpuBoxIdx; // 568 Front
        addGlowBox(fx568 - lx568, fy568 - ly568, 0.72f, 0.14f, 0.14f, 0.09f, makeColor(255, 240, 190)); li568[1] = lastCpuBoxIdx; // 568 Front
        addGlowBox(hx568 + cosf(yaw568) * 2.0f + lx568, hy568 + sinf(yaw568) * 2.0f + ly568, 0.78f, 0.14f, 0.14f, 0.09f, makeColor(170, 38, 32)); li568[2] = lastCpuBoxIdx; // 568 Heck
        addGlowBox(hx568 + cosf(yaw568) * 2.0f - lx568, hy568 + sinf(yaw568) * 2.0f - ly568, 0.78f, 0.14f, 0.14f, 0.09f, makeColor(170, 38, 32)); li568[3] = lastCpuBoxIdx; // 568 Heck
        { int wallHof568 = addWallCol(hx568, hy568, 3.2f, 3.2f); // 595c Achs-Kasten wie bisher (Auto gedreht)
          register568Parked595(meshHof568, wallHof568, yaw568, li568); }
    }
    printf("[568] parked car=hatchback-cc0 lot=-41.5,-39.5 hof=lab6.5,-20.5\n");
    fflush(stdout);
}
#endif

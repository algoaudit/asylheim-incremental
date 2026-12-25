// feat_568.h - 568 CC0-Beweis: geparkte Mint-Hatchbacks als Vollmodelle (Raeder im Mesh).
// Laterne laeuft ueber feat_519b (MESH_LAMP568); Verkehrsauto 0 ist kind 7 in der Hauptdatei.
// 595c: Hof/Lot-568er zusaetzlich als Park-TrafficCars registriert (einsteigbar wie makeCar-Parker).
// 597: Karosserie direkt 583-Kleinwagen (MESH_CAR583_KLEIN, Leuchten/Spiegel/Raeder gebacken);
// die frueheren separaten Glow-Boxen (568-Stationen, achsparallel) sassen als schwebende Knoetze auf
// der 583-Huelle und sind entfernt (lights=-1; kind7 wird von poseTraffic509 nie nachgefuehrt).
#ifndef FEAT_568_H
#define FEAT_568_H
static void build568Parked() {
    int li568[4] = {-1, -1, -1, -1};
    int meshLot568 = addMeshInst(MESH_CAR583_KLEIN, -41.5f, -39.5f, 0.0f, 1.5708f, 1.0f, 1.0f, 1.0f, 128, 128, 128, 100.0f); // 597 Lot westlich Privatauto (583 Klein)
    { int wallLot568 = addWallCol(-41.5f, -39.5f, 1.85f, 4.5f); // 595c statt addCollisionBox (Originalmasse): Kollision gehoert zum Wagen (beim Klauen aus)
      register568Parked595(meshLot568, wallLot568, 1.5708f, li568); }
    { // 568 Hofauto im LAB522-Frame: lokal (7.5,-19.0) -> Welt (Konstanten wie kLab522*)
        const float kHCx568 = -827.4509f, kHCy568 = 558.7380f, kC568 = 0.704626f, kS568 = 0.709579f;
        float hx568 = kHCx568 + 7.5f * kC568 + 19.0f * kS568;
        float hy568 = kHCy568 + 7.5f * kS568 - 19.0f * kC568;
        float yaw568 = 0.7889f; // Laenge entlang lokaler X-Achse (NE)
        int meshHof568 = addMeshInst(MESH_CAR583_KLEIN, hx568, hy568, 0.0f, yaw568, 1.0f, 1.0f, 1.0f, 128, 128, 128, 100.0f); // 597 Hof (Ship-Bild, 583 Klein)
        { int wallHof568 = addWallCol(hx568, hy568, 3.2f, 3.2f); // 595c Achs-Kasten wie bisher (Auto gedreht)
          register568Parked595(meshHof568, wallHof568, yaw568, li568); }
    }
    printf("[568] parked car=hatchback-cc0 lot=-41.5,-39.5 hof=lab7.5,-19.0\n");
    fflush(stdout);
}
#endif

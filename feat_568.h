// feat_568.h - 568 CC0-Beweis: geparktes Mint-Hatchback als Vollmodell (Raeder im Mesh).
// Laterne laeuft ueber feat_519b (MESH_LAMP568); Verkehrsauto 0 ist kind 7 in der Hauptdatei.
#ifndef FEAT_568_H
#define FEAT_568_H
static void build568Parked() {
    addMeshInst(MESH_CAR568, -36.2f, -44.8f, 0.0f, 1.5708f, 1.0f, 1.0f, 1.0f, 128, 128, 128, 100.0f); // 568
    addGlowBox(-36.82f, -46.75f, 0.72f, 0.17f, 0.05f, 0.09f, makeColor(255, 240, 190)); // 568 Frontlicht links
    addGlowBox(-35.58f, -46.75f, 0.72f, 0.17f, 0.05f, 0.09f, makeColor(255, 240, 190)); // 568 Frontlicht rechts
    addGlowBox(-36.82f, -42.85f, 0.78f, 0.17f, 0.05f, 0.09f, makeColor(170, 38, 32)); // 568 Ruecklicht
    addGlowBox(-35.58f, -42.85f, 0.78f, 0.17f, 0.05f, 0.09f, makeColor(170, 38, 32)); // 568 Ruecklicht
    addCollisionBox(-36.2f, -44.8f, 1.85f, 4.5f); // 568 wie Privatauto
    addMeshInst(MESH_CAR568, 6.8f, -17.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 128, 128, 128, 100.0f); // 568 Hof (im Ship-Bild sichtbar)
    addGlowBox(4.85f, -17.62f, 0.72f, 0.05f, 0.17f, 0.09f, makeColor(255, 240, 190)); // 568 Front Nase West
    addGlowBox(4.85f, -16.38f, 0.72f, 0.05f, 0.17f, 0.09f, makeColor(255, 240, 190)); // 568 Front Nase West
    addGlowBox(8.75f, -17.62f, 0.78f, 0.05f, 0.17f, 0.09f, makeColor(170, 38, 32)); // 568 Heck Ost
    addGlowBox(8.75f, -16.38f, 0.78f, 0.05f, 0.17f, 0.09f, makeColor(170, 38, 32)); // 568 Heck Ost
    addCollisionBox(6.8f, -17.0f, 4.5f, 1.85f); // 568 Hofauto, Laenge entlang X
    printf("[568] parked car=hatchback-cc0 x=-36.2 y=-44.8\n");
    fflush(stdout);
}
#endif

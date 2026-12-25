#ifndef ASYLHEIM_ROADS596_H
#define ASYLHEIM_ROADS596_H
// 596: echte Regerstrasse Hesepe (OSM way 35111450, Snapshot 2026-12-15,
// aeqd-Projektion wie world572p) als Verkehrs-Polyline West->Ost.
// Fahrbahnen selbst zeichnet die PAK-Welt (Ship) bzw. kOsmRoadSegs
// (Fallback) - diese Tabelle steuert nur KI-Verkehr und Schritt-SFX.
// Tabellen bewusst nicht-const (.data, GP/lit4-Grenze Stock -G8).
static float kRoad596Pts[][2] = {
    {-88.7f, -50.1f}, {-81.8f, -42.5f}, {-66.4f, -33.4f}, {-31.6f, -10.9f},
    {-0.5f, 6.6f}, {65.9f, 34.2f}, {145.1f, 61.0f}};
static const int kRoad596NPts = 7;
static inline float road596Total596() {
    static float tot596 = -1.0f;
    if (tot596 < 0.0f) {
        tot596 = 0.0f;
        for (int i596 = 1; i596 < kRoad596NPts; i596++) {
            float dx596 = kRoad596Pts[i596][0] - kRoad596Pts[i596 - 1][0];
            float dy596 = kRoad596Pts[i596][1] - kRoad596Pts[i596 - 1][1];
            tot596 += sqrtf(dx596 * dx596 + dy596 * dy596);
        }
    }
    return tot596;
}
static inline void road596Pos596(float s596, int dir596, float &x596, float &y596, float &yaw596) {
    float tot596 = road596Total596();
    while (s596 > tot596) s596 -= tot596;
    while (s596 < 0.0f) s596 += tot596;
    float acc596 = 0.0f, fx596 = 1.0f, fy596 = 0.0f, bx596 = kRoad596Pts[0][0], by596 = kRoad596Pts[0][1];
    for (int i596 = 1; i596 < kRoad596NPts; i596++) {
        float dx596 = kRoad596Pts[i596][0] - kRoad596Pts[i596 - 1][0];
        float dy596 = kRoad596Pts[i596][1] - kRoad596Pts[i596 - 1][1];
        float len596 = sqrtf(dx596 * dx596 + dy596 * dy596);
        if (s596 <= acc596 + len596 || i596 == kRoad596NPts - 1) {
            float t596 = len596 > 0.0f ? (s596 - acc596) / len596 : 0.0f;
            if (t596 < 0.0f) t596 = 0.0f;
            if (t596 > 1.0f) t596 = 1.0f;
            fx596 = dx596 / len596; fy596 = dy596 / len596;
            bx596 = kRoad596Pts[i596 - 1][0] + dx596 * t596;
            by596 = kRoad596Pts[i596 - 1][1] + dy596 * t596;
            break;
        }
        acc596 += len596;
    }
    float tx596 = fx596 * (float)dir596, ty596 = fy596 * (float)dir596;
    x596 = bx596 + ty596 * 1.60f; // 598 (592): Spurmitte +-1,6 m (vorher 0,85 m, Gegenverkehr ueberlappte seitlich)
    y596 = by596 - tx596 * 1.60f; // 598 Spur-Offset (s.o.)
    yaw596 = atan2f(ty596, tx596);
}
static inline float road596NearestS596(float px596, float py596) {
    float best596 = 1e18f, bestS596 = 0.0f, acc596 = 0.0f;
    for (int i596 = 1; i596 < kRoad596NPts; i596++) {
        float ax596 = kRoad596Pts[i596 - 1][0], ay596 = kRoad596Pts[i596 - 1][1];
        float dx596 = kRoad596Pts[i596][0] - ax596, dy596 = kRoad596Pts[i596][1] - ay596;
        float len2596 = dx596 * dx596 + dy596 * dy596;
        float len596 = sqrtf(len2596);
        float t596 = len2596 > 0.0f ? ((px596 - ax596) * dx596 + (py596 - ay596) * dy596) / len2596 : 0.0f;
        if (t596 < 0.0f) t596 = 0.0f;
        if (t596 > 1.0f) t596 = 1.0f;
        float qx596 = ax596 + dx596 * t596 - px596, qy596 = ay596 + dy596 * t596 - py596;
        float dd596 = qx596 * qx596 + qy596 * qy596;
        if (dd596 < best596) { best596 = dd596; bestS596 = acc596 + len596 * t596; }
        acc596 += len596;
    }
    return bestS596;
}
static inline float road596Dist596(float px596, float py596) {
    float best596 = 1e18f;
    for (int i596 = 1; i596 < kRoad596NPts; i596++) {
        float ax596 = kRoad596Pts[i596 - 1][0], ay596 = kRoad596Pts[i596 - 1][1];
        float dx596 = kRoad596Pts[i596][0] - ax596, dy596 = kRoad596Pts[i596][1] - ay596;
        float len2596 = dx596 * dx596 + dy596 * dy596;
        float t596 = len2596 > 0.0f ? ((px596 - ax596) * dx596 + (py596 - ay596) * dy596) / len2596 : 0.0f;
        if (t596 < 0.0f) t596 = 0.0f;
        if (t596 > 1.0f) t596 = 1.0f;
        float qx596 = ax596 + dx596 * t596 - px596, qy596 = ay596 + dy596 * t596 - py596;
        float dd596 = qx596 * qx596 + qy596 * qy596;
        if (dd596 < best596) best596 = dd596;
    }
    return sqrtf(best596);
}
#endif // ASYLHEIM_ROADS596_H

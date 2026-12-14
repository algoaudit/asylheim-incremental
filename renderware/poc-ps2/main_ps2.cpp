// RenderWare/librw proof of concept for PlayStation 2.
// Same test room as the browser PoC (../poc/main.cpp), built with the
// librw PS2 backend and the skeleton pad interface.
// Build: see build.sh in this folder. Coordinates: x east, y north, z up.
#include <rw.h>
#include "skeleton.h"

#include <cmath>
#include <cstdio>

using namespace rw;
// Note: no "using namespace sk" here. sk::Camera would clash with rw::Camera.

rw::EngineOpenParams engineOpenParams;

static World *world = nil;
static Camera *camera = nil;

// librw does not draw loose atomics automatically. We render each
// atomic explicitly, like the demoreel knot example does.
static Atomic *allAtomics[256];
static int numAtomics = 0;
static void registerAtomic(Atomic *atomic) {
    if (numAtomics < 256) allAtomics[numAtomics++] = atomic;
}

static RWDEVICE::Im3DVertex diagVerts[3];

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

// Adds a static box to the world. z0 is the bottom height.
static Frame *addBox(float x, float y, float z0, float w, float d, float h, RGBA col) {
    Geometry *geo = makeBoxGeometry(w, d, h, col);
    Frame *frame = Frame::create();
    V3d right = {1, 0, 0}, up = {0, 1, 0}, at = {0, 0, 1};
    // note: for a plain box the basis only needs to be orthonormal
    V3d pos = {x, y, z0 + h * 0.5f};
    setFrameMatrix(frame, right, up, at, pos);
    Atomic *atomic = Atomic::create();
    atomic->setGeometry(geo, 0);
    geo->destroy();
    atomic->setFrame(frame);
    world->addAtomic(atomic);
    registerAtomic(atomic);
    return frame;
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
};

static void addPart(Figure *fig, Frame **slot, Geometry *geo) {
    Frame *frame = Frame::create();
    Atomic *atomic = Atomic::create();
    atomic->setGeometry(geo, 0);
    geo->destroy();
    atomic->setFrame(frame);
    world->addAtomic(atomic);
    registerAtomic(atomic);
    if (buildingPlayer && numPlayerAtomics < 16)
        playerAtomics[numPlayerAtomics++] = atomic;
    *slot = frame;
    (void)fig;
}

static Figure makeFigure(RGBA legCol, RGBA bodyCol, RGBA skinCol, RGBA capCol) {
    Figure fig;
    addPart(&fig, &fig.legL, makeBoxGeometry(0.34f, 0.34f, 0.98f, legCol, -0.49f));
    addPart(&fig, &fig.legR, makeBoxGeometry(0.34f, 0.34f, 0.98f, legCol, -0.49f));
    addPart(&fig, &fig.armL, makeBoxGeometry(0.28f, 0.28f, 0.92f, bodyCol, -0.46f));
    addPart(&fig, &fig.armR, makeBoxGeometry(0.28f, 0.28f, 0.92f, bodyCol, -0.46f));
    addPart(&fig, &fig.body, makeBoxGeometry(0.92f, 0.52f, 1.05f, bodyCol));
    addPart(&fig, &fig.head, makeBoxGeometry(0.58f, 0.58f, 0.62f, skinCol));
    addPart(&fig, &fig.cap, makeBoxGeometry(0.68f, 0.68f, 0.2f, capCol));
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

static void poseFigure(const Figure *fig, float x, float y, float yaw, float swing) {
    V3d right, up, at;
    yawBasis(yaw, &right, &up, &at);
    V3d r2, u2, a2;
    V3d pos;

    swingBasis(right, up, at, swing, &r2, &u2, &a2);
    pos.x = x - right.x * 0.27f; pos.y = y - right.y * 0.27f; pos.z = 0.98f;
    setFrameMatrix(fig->legL, r2, u2, a2, pos);

    swingBasis(right, up, at, -swing, &r2, &u2, &a2);
    pos.x = x + right.x * 0.27f; pos.y = y + right.y * 0.27f; pos.z = 0.98f;
    setFrameMatrix(fig->legR, r2, u2, a2, pos);

    swingBasis(right, up, at, -swing * 0.8f, &r2, &u2, &a2);
    pos.x = x - right.x * 0.6f; pos.y = y - right.y * 0.6f; pos.z = 1.74f;
    setFrameMatrix(fig->armL, r2, u2, a2, pos);

    swingBasis(right, up, at, swing * 0.8f, &r2, &u2, &a2);
    pos.x = x + right.x * 0.6f; pos.y = y + right.y * 0.6f; pos.z = 1.74f;
    setFrameMatrix(fig->armR, r2, u2, a2, pos);

    pos.x = x; pos.y = y; pos.z = 1.52f;
    setFrameMatrix(fig->body, right, up, at, pos);
    pos.z = 2.24f;
    setFrameMatrix(fig->head, right, up, at, pos);
    pos.z = 2.64f;
    setFrameMatrix(fig->cap, right, up, at, pos);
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
static Obstacle obstacles[32];
static int numObstacles = 0;
static void addObstacle(float x, float y, float r) {
    if (numObstacles < 32) {
        obstacles[numObstacles].x = x;
        obstacles[numObstacles].y = y;
        obstacles[numObstacles].r = r;
        numObstacles++;
    }
}

static Figure playerFig;
static Figure residentFig;
static Frame *markerFrame = nil;
static float playerX = 0.0f;
static float playerY = -2.5f;
static float playerYaw = 1.5708f;
static float walkPhase = 0.0f;
static float swingAmp = 0.0f;
// First person view pitch (playerYaw doubles as view yaw).
static float viewPitch = -0.06f;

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
    RGBA floorCol = makeColor(168, 160, 140);
    RGBA wallCol = makeColor(216, 208, 189);
    RGBA woodCol = makeColor(122, 90, 53);
    RGBA goldCol = makeColor(224, 161, 0);

    addBox(0, 0, -0.2f, 16, 10, 0.2f, floorCol);
    addBox(0, -6.8f, -0.08f, 3.2f, 3.4f, 0.16f, makeColor(199, 186, 150));
    addBox(0, 5, 0, 16, 0.35f, 2.6f, wallCol);
    addBox(8, 0, 0, 0.35f, 10, 2.6f, wallCol);
    addBox(-8, 0, 0, 0.35f, 10, 1.1f, wallCol);
    addBox(0, -5, 0, 16, 0.35f, 0.55f, wallCol);

    // Registration desk (west-north) with gold marker above it
    addBox(-4, 3.2f, 0, 3.4f, 1.1f, 1.05f, woodCol);
    addObstacle(-4, 3.2f, 1.9f);
    addBox(-4, 4.75f, 2.0f, 2.6f, 0.16f, 0.5f, goldCol);
    markerFrame = addBox(-4, 3.2f, 3.0f, 0.45f, 0.45f, 0.45f, goldCol);

    // Beds (north-west)
    for (int i = 0; i < 2; i++) {
        float bx = -6.5f + i * 2.2f;
        addBox(bx, 4.05f, 0, 1.5f, 1.9f, 0.55f, makeColor(61, 107, 122));
        addBox(bx, 4.65f, 0.55f, 1.1f, 0.7f, 0.18f, makeColor(245, 245, 240));
        addObstacle(bx, 4.05f, 1.35f);
    }

    // Kitchen counter + crates (north-east)
    addBox(5.5f, 4.2f, 0, 4.2f, 1.1f, 1.05f, woodCol);
    addObstacle(5.5f, 4.2f, 2.2f);
    addBox(7.3f, 3.0f, 0, 0.9f, 0.9f, 0.9f, makeColor(217, 123, 41));
    addObstacle(7.3f, 3.0f, 0.8f);

    // Shower cabins (east)
    addBox(7.2f, 0.6f, 0, 1.6f, 1.6f, 2.2f, makeColor(92, 143, 148));
    addObstacle(7.2f, 0.6f, 1.25f);
    addBox(7.2f, -1.7f, 0, 1.6f, 1.6f, 2.2f, makeColor(92, 143, 148));
    addObstacle(7.2f, -1.7f, 1.25f);

    // Office desk (south-east), workshop shelf (south-west), bench
    addBox(5.5f, -3.4f, 0, 3.0f, 1.0f, 1.0f, makeColor(92, 74, 51));
    addObstacle(5.5f, -3.4f, 1.6f);
    addBox(-6, -3.8f, 0, 3.2f, 0.8f, 1.9f, woodCol);
    addObstacle(-6, -3.8f, 1.7f);
    addBox(-1.5f, -3.9f, 0, 2.6f, 0.6f, 0.5f, makeColor(122, 90, 53));
    addObstacle(-1.5f, -3.9f, 1.2f);

    // Stylized trees outside the entrance
    for (int i = 0; i < 2; i++) {
        float tx = i == 0 ? -3.5f : 3.5f;
        addBox(tx, -8.2f, 0, 0.4f, 0.4f, 1.6f, woodCol);
        addBox(tx, -8.2f, 1.4f, 2.2f, 2.2f, 2.2f, makeColor(77, 107, 60));
    }

    buildingPlayer = true;
    playerFig = makeFigure(makeColor(58, 63, 74), makeColor(51, 82, 107),
                           makeColor(224, 172, 105), makeColor(224, 123, 36));
    buildingPlayer = false;
    residentFig = makeFigure(makeColor(90, 90, 96), makeColor(42, 157, 143),
                             makeColor(198, 136, 80), makeColor(178, 58, 46));
    initDiagTriangle();
    poseFigure(&playerFig, playerX, playerY, playerYaw, 0.0f);
    poseFigure(&residentFig, -4, 1.55f, -1.5708f, 0.0f);
}

// Input: left stick (analog) plus D-pad keys, tracked by the skeleton.
static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static float angleLerp(float a, float b, float t) {
    float d = fmodf(b - a, 6.2831853f);
    if (d > 3.14159265f) d -= 6.2831853f;
    if (d < -3.14159265f) d += 6.2831853f;
    return a + d * t;
}

static void updateGame(float dt, float elapsed) {
    // First person: right stick and D-pad left/right turn the view,
    // left stick Y and D-pad up/down walk, left stick X strafes.
    if (sk::keys[sk::KEY_LEFT]) playerYaw += 2.3f * dt;
    if (sk::keys[sk::KEY_RIGHT]) playerYaw -= 2.3f * dt;
    playerYaw -= sk::pad.rightx * 2.4f * dt;

    float fwd = -sk::pad.lefty;
    float strafe = sk::pad.leftx;
    if (sk::keys[sk::KEY_UP]) fwd += 1.0f;
    if (sk::keys[sk::KEY_DOWN]) fwd -= 1.0f;

    float len = sqrtf(fwd * fwd + strafe * strafe);
    if (len > 1.0f) { fwd /= len; strafe /= len; len = 1.0f; }
    bool moving = len > 0.15f;
    if (moving) {
        float c = cosf(playerYaw), s = sinf(playerYaw);
        // forward (c, s), right (-s, c)
        playerX += (c * fwd - s * strafe) * 4.3f * dt;
        playerY += (s * fwd + c * strafe) * 4.3f * dt;
        walkPhase += dt * 9.5f;
        swingAmp += (0.55f - swingAmp) * fminf(1.0f, dt * 8.0f);
    } else {
        swingAmp += (0.0f - swingAmp) * fminf(1.0f, dt * 8.0f);
    }

    playerX = clampf(playerX, -7.3f, 7.3f);
    playerY = clampf(playerY, -4.3f, 4.7f);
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

    float swing = sinf(walkPhase) * swingAmp;
    poseFigure(&playerFig, playerX, playerY, playerYaw, swing);
    poseFigure(&residentFig, -4, 1.55f, -1.5708f, sinf(elapsed * 1.6f) * 0.04f);

    V3d right, up, at;
    yawBasis(elapsed * 1.6f, &right, &up, &at);
    V3d markerPos = {-4, 3.2f, 3.25f + sinf(elapsed * 2.2f) * 0.15f};
    setFrameMatrix(markerFrame, right, up, at, markerPos);

    // First person camera at eye height, looking along view yaw.
    float cp = cosf(viewPitch);
    float eyeZ = 1.62f + sinf(walkPhase) * 0.05f * swingAmp;
    V3d camPos = {playerX, playerY, eyeZ};
    V3d camTarget = {playerX + cosf(playerYaw) * cp,
                     playerY + sinf(playerYaw) * cp,
                     eyeZ + sinf(viewPitch)};
    LookAt(camera->getFrame(), camPos, camTarget);
}

static RGBA clearColor = {96, 112, 92, 255};

static void renderFrame() {
    SetRenderState(CULLMODE, CULLNONE);
    camera->clear(&clearColor, Camera::CLEARIMAGE | Camera::CLEARZ);
    camera->beginUpdate();
    for (int i = 0; i < numAtomics; i++) {
        bool isPlayer = false;
        for (int j = 0; j < numPlayerAtomics; j++)
            if (allAtomics[i] == playerAtomics[j]) { isPlayer = true; break; }
        if (!isPlayer) allAtomics[i]->render();
    }
    SetRenderState(SRCBLEND, BLENDONE);
    SetRenderState(DESTBLEND, BLENDZERO);
    SetRenderState(ZTESTENABLE, 1);
    SetRenderState(ZWRITEENABLE, 1);
    im3d::Transform(diagVerts, 3, nil,
        im3d::VERTEXXYZ | im3d::VERTEXRGBA | im3d::ALLOPAQUE | im3d::NOCLIP);
    im3d::RenderPrimitive(PRIMTYPETRILIST);
    im3d::End();
    camera->endUpdate();
    camera->showRaster(0);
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
        globals.windowtitle = "Asylheim RenderWare PS2 PoC";
        printf("evt INITIALIZE\n");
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
        return EVENTPROCESSED;
    case KEYDOWN:
        if (*(int*)param == KEY_ESC) globals.quit = true;
        return EVENTPROCESSED;
    case IDLE: {
        float dt = *(float*)param;
        if (dt < 0.0f) dt = 0.0f;
        if (dt > 0.05f) dt = 0.05f;
        elapsedTime += dt;
        updateGame(dt, elapsedTime);
        renderFrame();
        static int dbgFrames = 0;
        if (dbgFrames < 5 || dbgFrames % 120 == 0)
            printf("frame %d\n", dbgFrames);
        dbgFrames++;
        return EVENTPROCESSED;
    }
    }
    return EVENTNOTPROCESSED;
}



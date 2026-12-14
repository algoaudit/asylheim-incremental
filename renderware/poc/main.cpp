// RenderWare/librw proof of concept: asylum test room with figure and touch.
// Build with Emscripten (see ../README.md). Coordinates: x east, y north, z up.
#include <rw.h>

#include <SDL.h>
#include <emscripten.h>

#include <cmath>
#include <cstdio>

using namespace rw;

rw::EngineOpenParams engineOpenParams;

static SDL_Window *window = nil;
static World *world = nil;
static Camera *camera = nil;

// librw does not draw loose atomics automatically. We render each
// atomic explicitly, like the demoreel knot example does.
static Atomic *allAtomics[256];
static int numAtomics = 0;
static void registerAtomic(Atomic *atomic) {
    if (numAtomics < 256) allAtomics[numAtomics++] = atomic;
}

static int frameCount = 0;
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

static bool initRW() {
    if (!Engine::init()) return false;
    registerMeshPlugin();
    registerNativeDataPlugin();
    registerAtomicRightsPlugin();
    registerMaterialRightsPlugin();
    registerSkinPlugin();
    registerUserDataPlugin();
    registerHAnimPlugin();
    registerMatFXPlugin();
    registerUVAnimPlugin();
    engineOpenParams.width = 960;
    engineOpenParams.height = 640;
    engineOpenParams.windowtitle = "Asylheim RenderWare PoC";
    engineOpenParams.window = &window;
    if (!Engine::open(&engineOpenParams)) return false;
    int n = Engine::getNumSubSystems();
    Engine::setSubSystem(n - 1);
    if (!Engine::start()) return false;
    return true;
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

static void buildRoom() {
    BBox bb;
    bb.inf.x = bb.inf.y = bb.inf.z = -1000.0f;
    bb.sup.x = bb.sup.y = bb.sup.z = 1000.0f;
    world = World::create(&bb);

    camera = Camera::create();
    camera->setFrame(Frame::create());
    camera->frameBuffer = Raster::create(960, 640, 0, Raster::CAMERA);
    camera->zBuffer = Raster::create(960, 640, 0, Raster::ZBUFFER);
    camera->setNearPlane(0.1f);
    camera->setFarPlane(300.0f);
    camera->setFOV(62.0f, 1.5f);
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

    playerFig = makeFigure(makeColor(58, 63, 74), makeColor(51, 82, 107),
                           makeColor(224, 172, 105), makeColor(224, 123, 36));
    residentFig = makeFigure(makeColor(90, 90, 96), makeColor(42, 157, 143),
                             makeColor(198, 136, 80), makeColor(178, 58, 46));
    initDiagTriangle();
    poseFigure(&playerFig, playerX, playerY, playerYaw, 0.0f);
    poseFigure(&residentFig, -4, 1.55f, -1.5708f, 0.0f);
}

// Input: keyboard, SDL touch fingers and the HTML joystick overlay.
static float jsTouchX = 0.0f;
static float jsTouchY = 0.0f; // screen space, y down positive
static bool fingerActive = false;
static SDL_FingerID fingerId = 0;
static float fingerOX = 0.0f, fingerOY = 0.0f, fingerCX = 0.0f, fingerCY = 0.0f;

extern "C" EMSCRIPTEN_KEEPALIVE void setTouchVec(float x, float y) {
    jsTouchX = x;
    jsTouchY = y;
}

extern "C" EMSCRIPTEN_KEEPALIVE int getFrameCount() { return frameCount; }
extern "C" EMSCRIPTEN_KEEPALIVE int getNumAtomics() { return numAtomics; }

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void pumpEvents() {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_FINGERDOWN && !fingerActive) {
            fingerActive = true;
            fingerId = ev.tfinger.fingerId;
            fingerOX = fingerCX = ev.tfinger.x;
            fingerOY = fingerCY = ev.tfinger.y;
        } else if (ev.type == SDL_FINGERMOTION && fingerActive && ev.tfinger.fingerId == fingerId) {
            fingerCX = ev.tfinger.x;
            fingerCY = ev.tfinger.y;
        } else if (ev.type == SDL_FINGERUP && ev.tfinger.fingerId == fingerId) {
            fingerActive = false;
        }
    }
}

static float angleLerp(float a, float b, float t) {
    float d = fmodf(b - a, 6.2831853f);
    if (d > 3.14159265f) d -= 6.2831853f;
    if (d < -3.14159265f) d += 6.2831853f;
    return a + d * t;
}

static void updateGame(float dt, float elapsed) {
    float inputX = 0.0f, inputY = 0.0f; // world: +x east, +y north
    const Uint8 *ks = SDL_GetKeyboardState(nil);
    if (ks) {
        if (ks[SDL_SCANCODE_A] || ks[SDL_SCANCODE_LEFT]) inputX -= 1.0f;
        if (ks[SDL_SCANCODE_D] || ks[SDL_SCANCODE_RIGHT]) inputX += 1.0f;
        if (ks[SDL_SCANCODE_W] || ks[SDL_SCANCODE_UP]) inputY += 1.0f;
        if (ks[SDL_SCANCODE_S] || ks[SDL_SCANCODE_DOWN]) inputY -= 1.0f;
    }
    if (fingerActive) {
        inputX += clampf((fingerCX - fingerOX) * 3.5f, -1.0f, 1.0f);
        inputY += -clampf((fingerCY - fingerOY) * 3.5f, -1.0f, 1.0f);
    }
    inputX += jsTouchX;
    inputY += -jsTouchY;

    float len = sqrtf(inputX * inputX + inputY * inputY);
    if (len > 1.0f) { inputX /= len; inputY /= len; len = 1.0f; }
    bool moving = len > 0.15f;
    if (moving) {
        float targetYaw = atan2f(inputY, inputX);
        playerYaw = angleLerp(playerYaw, targetYaw, fminf(1.0f, dt * 10.0f));
        playerX += inputX * 4.3f * dt;
        playerY += inputY * 4.3f * dt;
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

    V3d camPos = {playerX - 4.2f, playerY - 8.2f, 7.6f};
    V3d camTarget = {playerX, playerY, 1.1f};
    LookAt(camera->getFrame(), camPos, camTarget);
}

static RGBA clearColor = {96, 112, 92, 255};

static void renderFrame() {
    SetRenderState(CULLMODE, CULLNONE);
    camera->clear(&clearColor, Camera::CLEARIMAGE | Camera::CLEARZ);
    camera->beginUpdate();
    for (int i = 0; i < numAtomics; i++) allAtomics[i]->render();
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

static double lastMs = 0.0;
static float elapsed = 0.0f;

static void frameCb() {
    frameCount++;
    double now = emscripten_get_now();
    float dt = lastMs == 0.0 ? 0.016f : (float)((now - lastMs) / 1000.0);
    lastMs = now;
    if (dt > 0.05f) dt = 0.05f;
    if (dt < 0.0f) dt = 0.0f;
    elapsed += dt;
    pumpEvents();
    updateGame(dt, elapsed);
    renderFrame();
}

int main() {
    SDL_Init(SDL_INIT_VIDEO);
    if (!initRW()) {
        printf("librw init failed\n");
        return 1;
    }
    buildRoom();
    printf("librw test room ready\n");
    emscripten_set_main_loop(frameCb, 0, false);
    return 0;
}




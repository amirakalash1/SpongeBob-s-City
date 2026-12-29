#include "KrustyKrabZone.h"

#include "../../Core/AudioManager.h"
#include "../../Core/Camera.h"
#include "../../Core/CollisionManager.h"
#include "../../Core/Config.h"
#include "../../Core/LightingManager.h"
#include "../../Core/Logger.h"
#include "../../Core/ObjModelLoader.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

KrustyKrabZone::KrustyKrabZone()
    : kitchenDoorColliderId(-1),
      kitchenDoorOpen(false),
      kitchenDoorAngle(0.0f),
      entranceDoorAngle(25.0f),
      exteriorTextureId(0),
      interiorFloorTextureId(0),
      counterTextureId(0),
      kitchenTextureId(0),
      metalTextureId(0),
      cookingSoundId(-1),
      doorSfxSoundId(-1),
      cookingAudioPlaying(false),
      exteriorDisplayList(0),
      diningAreaDisplayList(0),
      kitchenDisplayList(0),
      cameraPtr(nullptr),
      zoneCenter(Config::ZONE2_CENTER),
      kitchenDoorPos(50.0f, 0.0f, 42.0f),
      frontEntrancePos(50.0f, 0.0f, 58.0f) {
    for (int i = 0; i < 7; ++i) {
        buildingWallColliderIds[i] = -1;
    }
}

KrustyKrabZone::~KrustyKrabZone() {
    if (exteriorDisplayList != 0) {
        glDeleteLists(exteriorDisplayList, 1);
        exteriorDisplayList = 0;
    }
    if (diningAreaDisplayList != 0) {
        glDeleteLists(diningAreaDisplayList, 1);
        diningAreaDisplayList = 0;
    }
    if (kitchenDisplayList != 0) {
        glDeleteLists(kitchenDisplayList, 1);
        kitchenDisplayList = 0;
    }
}

void KrustyKrabZone::init() {
    TextureManager* tm = TextureManager::getInstance();

    // Primary stb_image loading with automatic themed procedural fallback
    exteriorTextureId = tm->loadTexture("assets/textures/krusty_krab_exterior.png");
    interiorFloorTextureId = tm->loadTexture("assets/textures/wood.png");
    counterTextureId = tm->loadTexture("assets/textures/wood.png");
    kitchenTextureId = tm->loadTexture("assets/textures/kitchen_tile.png");
    metalTextureId = tm->loadTexture("assets/textures/metal.png");

    // [EXTERNAL MODEL SLOT: Z2_KRABBY_PATTY_PROP]
    // krabbyPattyObjId = ObjModelLoader::loadModel("assets/models/krabby_patty.obj", 0.35f);
    // [EXTERNAL MODEL SLOT: Z2_BARREL_CHAIR_PROP]
    // barrelChairObjId = ObjModelLoader::loadModel("assets/models/barrel_chair.obj", 0.8f);

    // Exclusive GL_LIGHT2 bright white fluorescent restaurant lighting
    LightingManager* lm = LightingManager::getInstance();
    lm->registerZoneLight("Zone2_KrustyKrab", GL_LIGHT2);
    lm->setLightPosition("Zone2_KrustyKrab", Vec4(zoneCenter.x, 8.8f, zoneCenter.z + 1.0f, 1.0f));
    lm->setLightColor("Zone2_KrustyKrab",
                      Vec4(0.24f, 0.25f, 0.26f, 1.0f),
                      Vec4(0.96f, 0.98f, 1.00f, 1.0f),
                      Vec4(0.88f, 0.90f, 0.94f, 1.0f));
    lm->enableLight("Zone2_KrustyKrab", true);

    // Building spans X in [40, 60] (width 20), Z in [34, 58] (depth 24)
    // Dining area: Z in [42, 58] | Kitchen: Z in [34, 42] | Kitchen door strictly at (50, 0, 42)
    CollisionManager* cm = CollisionManager::getInstance();
    buildingWallColliderIds[0] = cm->addBox(Vec3(39.6f, 0.0f, 33.6f), Vec3(40.4f, 10.5f, 58.4f)); // West
    buildingWallColliderIds[1] = cm->addBox(Vec3(59.6f, 0.0f, 33.6f), Vec3(60.4f, 10.5f, 58.4f)); // East
    buildingWallColliderIds[2] = cm->addBox(Vec3(39.6f, 0.0f, 33.6f), Vec3(60.4f, 10.5f, 34.4f)); // Back
    buildingWallColliderIds[3] = cm->addBox(Vec3(40.0f, 0.0f, 57.6f), Vec3(47.2f, 10.5f, 58.4f)); // Front-L
    buildingWallColliderIds[4] = cm->addBox(Vec3(52.8f, 0.0f, 57.6f), Vec3(60.0f, 10.5f, 58.4f)); // Front-R
    // Kitchen divider wall at Z = 42 leaving center doorway X in [48.2, 51.8]
    buildingWallColliderIds[5] = cm->addBox(Vec3(40.0f, 0.0f, 41.7f), Vec3(48.2f, 10.0f, 42.3f));
    buildingWallColliderIds[6] = cm->addBox(Vec3(51.8f, 0.0f, 41.7f), Vec3(60.0f, 10.0f, 42.3f));

    // Dynamic swinging kitchen door collider strictly at (50, 0, 42)
    kitchenDoorColliderId = cm->addBox(
        kitchenDoorPos + Vec3(-1.8f, 0.0f, -0.5f), kitchenDoorPos + Vec3(1.8f, 5.4f, 0.5f));

    cookingSoundId = AudioManager::getInstance()->loadSound("assets/audio/zone2_cooking.wav");
    doorSfxSoundId = AudioManager::getInstance()->loadSound("assets/audio/door_open.wav");

    buildExterior();
    buildDiningArea();
    buildKitchen();

    Logger::logInfo("Zone2_KrustyKrab initialized at (50, 0, 50) with kitchen door at (50, 0, 42) [GL_LIGHT2]");
}

void KrustyKrabZone::buildExterior() {
    if (exteriorDisplayList != 0) {
        glDeleteLists(exteriorDisplayList, 1);
    }

    exteriorDisplayList = glGenLists(1);
    glNewList(exteriorDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Wide planked wooden floor foundation (20.8 x 24.8 covering Z in [33.6, 58.4])
    glColor3f(0.62f, 0.44f, 0.26f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 0.1f, 46.0f), Vec3(20.8f, 0.2f, 24.8f), interiorFloorTextureId, true);

    // Exterior timber walls (lobster-trap reddish-brown wood)
    glColor3f(0.68f, 0.30f, 0.18f);
    PrimitiveDrawer::drawCube(Vec3(40.0f, 5.0f, 46.0f), Vec3(0.6f, 10.0f, 24.4f), exteriorTextureId, true); // West
    PrimitiveDrawer::drawCube(Vec3(60.0f, 5.0f, 46.0f), Vec3(0.6f, 10.0f, 24.4f), exteriorTextureId, true); // East
    PrimitiveDrawer::drawCube(Vec3(50.0f, 5.0f, 34.0f), Vec3(20.6f, 10.0f, 0.6f), exteriorTextureId, true); // Back

    // Front facade framing wide entrance + large panoramic windows
    PrimitiveDrawer::drawCube(Vec3(41.5f, 5.0f, 58.0f), Vec3(3.4f, 10.0f, 0.6f), exteriorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(58.5f, 5.0f, 58.0f), Vec3(3.4f, 10.0f, 0.6f), exteriorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 8.6f, 58.0f), Vec3(20.6f, 2.8f, 0.6f), exteriorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 0.8f, 58.0f), Vec3(20.6f, 1.4f, 0.6f), exteriorTextureId, true);
    // Window mullions flanking double doorway
    PrimitiveDrawer::drawCube(Vec3(47.2f, 4.5f, 58.0f), Vec3(0.45f, 7.6f, 0.7f), counterTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(52.8f, 4.5f, 58.0f), Vec3(0.45f, 7.6f, 0.7f), counterTextureId, true);

    // Curved slatted lobster-trap roof ribs & barrel-vault crown
    glColor3f(0.48f, 0.22f, 0.14f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 10.3f, 46.0f), Vec3(21.6f, 0.7f, 25.4f), exteriorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 11.2f, 46.0f), Vec3(18.6f, 1.1f, 22.8f), exteriorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 12.1f, 46.0f), Vec3(14.0f, 1.0f, 19.6f), exteriorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 12.9f, 46.0f), Vec3( 8.5f, 0.8f, 16.5f), exteriorTextureId, true);

    // Curved wooden roof slat ribs along building length
    glColor3f(0.36f, 0.18f, 0.12f);
    for (int i = 0; i < 6; ++i) {
        float zRib = 36.0f + i * 4.0f;
        PrimitiveDrawer::drawCube(Vec3(50.0f, 12.6f, zRib), Vec3(14.6f, 0.35f, 0.45f), 0, true);
    }

    // Festive colorful nautical signal flags draped across roof ridge
    glColor3f(0.86f, 0.82f, 0.70f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 13.9f, 56.5f), Vec3(18.0f, 0.08f, 0.08f), 0, true);
    PrimitiveDrawer::drawCylinder(Vec3(41.0f, 10.4f, 56.5f), 0.18f, 3.8f, counterTextureId, 8, true);
    PrimitiveDrawer::drawCylinder(Vec3(59.0f, 10.4f, 56.5f), 0.18f, 3.8f, counterTextureId, 8, true);
    const Vec3 flagColors[5] = {
        Vec3(0.95f, 0.18f, 0.18f),
        Vec3(0.98f, 0.82f, 0.16f),
        Vec3(0.18f, 0.62f, 0.96f),
        Vec3(0.24f, 0.82f, 0.34f),
        Vec3(0.96f, 0.46f, 0.16f)
    };
    for (int i = 0; i < 9; ++i) {
        float fx = 42.6f + i * 1.85f;
        const Vec3& fc = flagColors[i % 5];
        glColor3f(fc.x, fc.y, fc.z);
        glPushMatrix();
        glTranslatef(fx, 13.85f, 56.5f);
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 0.55f, 1.35f, 0, 4, true);
        glPopMatrix();
    }

    // Iconic front anchor emblem above entrance
    glColor3f(0.22f, 0.26f, 0.32f);
    PrimitiveDrawer::drawCylinder(Vec3(50.0f, 7.8f, 58.6f), 0.35f, 3.2f, metalTextureId, 12, true);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 10.2f, 58.6f), Vec3(2.4f, 0.42f, 0.42f), metalTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 8.0f, 58.6f), Vec3(3.0f, 0.46f, 0.42f), metalTextureId, true);
    PrimitiveDrawer::drawSphere(Vec3(50.0f, 11.2f, 58.6f), 0.48f, metalTextureId, 12, 10, true);

    // Tall clam-shell Krusty Krab road sign post out front
    glColor3f(0.55f, 0.38f, 0.22f);
    PrimitiveDrawer::drawCylinder(Vec3(41.5f, 0.0f, 62.5f), 0.36f, 8.4f, counterTextureId, 10, true);
    glColor3f(0.95f, 0.84f, 0.52f);
    glPushMatrix();
    glTranslatef(41.5f, 9.1f, 62.5f);
    glScalef(1.45f, 1.15f, 0.55f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, 0.0f), 1.6f, 0, 16, 12, true);
    glPopMatrix();
    glColor3f(0.86f, 0.16f, 0.14f);
    PrimitiveDrawer::drawCube(Vec3(41.5f, 9.1f, 63.35f), Vec3(2.6f, 0.7f, 0.15f), 0, true);

    glPopAttrib();
    glEndList();
}

void KrustyKrabZone::buildDiningArea() {
    if (diningAreaDisplayList != 0) {
        glDeleteLists(diningAreaDisplayList, 1);
    }

    diningAreaDisplayList = glGenLists(1);
    glNewList(diningAreaDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // 4 barrel / life-preserver tables with wooden stools
    const Vec3 tablePositions[4] = {
        Vec3(44.2f, 0.2f, 53.2f),
        Vec3(44.2f, 0.2f, 47.2f),
        Vec3(55.8f, 0.2f, 53.2f),
        Vec3(55.8f, 0.2f, 47.2f)
    };

    for (const Vec3& tp : tablePositions) {
        // Barrel base
        glColor3f(0.50f, 0.32f, 0.16f);
        PrimitiveDrawer::drawCylinder(tp, 0.62f, 1.85f, counterTextureId, 14, true);
        // White/red life-preserver ring tabletop
        glColor3f(0.95f, 0.94f, 0.90f);
        PrimitiveDrawer::drawCylinder(tp + Vec3(0.0f, 1.85f, 0.0f), 1.62f, 0.24f, 0, 18, true);
        glColor3f(0.86f, 0.18f, 0.16f);
        PrimitiveDrawer::drawCylinder(tp + Vec3(0.0f, 1.88f, 0.0f), 1.65f, 0.10f, 0, 18, true);
        // Wooden stools
        glColor3f(0.42f, 0.28f, 0.16f);
        PrimitiveDrawer::drawCylinder(tp + Vec3(-2.0f, 0.0f, 0.0f), 0.56f, 1.05f, counterTextureId, 10, true);
        PrimitiveDrawer::drawCylinder(tp + Vec3( 2.0f, 0.0f, 0.0f), 0.56f, 1.05f, counterTextureId, 10, true);
    }

    // Iconic boat-shaped cash register order counter
    glColor3f(0.46f, 0.28f, 0.15f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 1.35f, 46.2f), Vec3(6.8f, 2.3f, 1.65f), counterTextureId, true);
    PrimitiveDrawer::drawCone(Vec3(46.2f, 1.35f, 46.2f), 1.15f, 1.4f, counterTextureId, 10, true);
    PrimitiveDrawer::drawCone(Vec3(53.8f, 1.35f, 46.2f), 1.15f, 1.4f, counterTextureId, 10, true);
    // Cash register & service bell
    glColor3f(0.76f, 0.78f, 0.82f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 2.95f, 46.2f), Vec3(1.15f, 0.92f, 0.92f), metalTextureId, true);
    glColor3f(0.95f, 0.82f, 0.20f);
    PrimitiveDrawer::drawSphere(Vec3(51.4f, 2.65f, 46.4f), 0.22f, 0, 10, 10, true);

    // Kitchen divider wall at Z = 42 (doorway X in [48.2, 51.8], order window on left X in [43.2, 46.6])
    glColor3f(0.78f, 0.70f, 0.54f);
    // Left segment around order window
    PrimitiveDrawer::drawCube(Vec3(41.6f, 4.9f, 42.0f), Vec3(3.2f, 9.8f, 0.5f), interiorFloorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(44.9f, 1.8f, 42.0f), Vec3(3.4f, 3.6f, 0.5f), interiorFloorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(44.9f, 7.8f, 42.0f), Vec3(3.4f, 4.0f, 0.5f), interiorFloorTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(47.4f, 4.9f, 42.0f), Vec3(1.6f, 9.8f, 0.5f), interiorFloorTextureId, true);
    // Over doorway header
    PrimitiveDrawer::drawCube(Vec3(50.0f, 7.6f, 42.0f), Vec3(3.6f, 4.4f, 0.5f), interiorFloorTextureId, true);
    // Right solid segment
    PrimitiveDrawer::drawCube(Vec3(55.9f, 4.9f, 42.0f), Vec3(8.2f, 9.8f, 0.5f), interiorFloorTextureId, true);

    // Galley Grub wall menu board above kitchen doorway
    glColor3f(0.24f, 0.18f, 0.14f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 7.6f, 42.34f), Vec3(6.6f, 3.0f, 0.16f), 0, true);
    glColor3f(0.96f, 0.90f, 0.72f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 7.6f, 42.44f), Vec3(6.0f, 2.4f, 0.08f), 0, true);
    glColor3f(0.82f, 0.18f, 0.16f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 8.3f, 42.50f), Vec3(4.8f, 0.35f, 0.06f), 0, true);
    glColor3f(0.22f, 0.24f, 0.28f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 7.5f, 42.50f), Vec3(4.6f, 0.22f, 0.06f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 6.9f, 42.50f), Vec3(4.2f, 0.22f, 0.06f), 0, true);

    // Frame for decorative wall mirror on right dining wall facing -X
    glColor3f(0.55f, 0.36f, 0.18f);
    PrimitiveDrawer::drawCube(Vec3(59.62f, 4.6f, 50.0f), Vec3(0.14f, 4.6f, 5.8f), counterTextureId, true);

    glPopAttrib();
    glEndList();
}

void KrustyKrabZone::buildKitchen() {
    if (kitchenDisplayList != 0) {
        glDeleteLists(kitchenDisplayList, 1);
    }

    kitchenDisplayList = glGenLists(1);
    glNewList(kitchenDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Crisp tiled kitchen floor (Z in [34.3, 41.7])
    glColor3f(0.90f, 0.94f, 0.96f);
    PrimitiveDrawer::drawCube(Vec3(50.0f, 0.17f, 38.0f), Vec3(19.4f, 0.14f, 7.4f), kitchenTextureId, true);

    // Metallic grill station with sizzling griddle & vent hood
    glColor3f(0.74f, 0.78f, 0.82f);
    PrimitiveDrawer::drawCube(Vec3(44.8f, 1.4f, 36.2f), Vec3(5.6f, 2.4f, 2.4f), metalTextureId, true);
    glColor3f(0.16f, 0.16f, 0.18f);
    PrimitiveDrawer::drawCube(Vec3(44.8f, 2.7f, 36.2f), Vec3(5.1f, 0.22f, 1.95f), 0, true);
    // Exhaust hood above grill
    glColor3f(0.68f, 0.72f, 0.76f);
    PrimitiveDrawer::drawCube(Vec3(44.8f, 6.8f, 36.2f), Vec3(5.8f, 1.4f, 2.6f), metalTextureId, true);

    // Sizzling Krabby Patties on the grill
    glColor3f(0.46f, 0.22f, 0.10f);
    PrimitiveDrawer::drawCylinder(Vec3(43.2f, 2.82f, 36.2f), 0.48f, 0.24f, 0, 12, true);
    PrimitiveDrawer::drawCylinder(Vec3(44.8f, 2.82f, 36.2f), 0.48f, 0.24f, 0, 12, true);
    PrimitiveDrawer::drawCylinder(Vec3(46.4f, 2.82f, 36.2f), 0.48f, 0.24f, 0, 12, true);

    // Spatula prop resting against grill
    glColor3f(0.86f, 0.88f, 0.92f);
    PrimitiveDrawer::drawCube(Vec3(47.2f, 3.6f, 36.4f), Vec3(0.18f, 2.2f, 0.12f), metalTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(47.2f, 4.7f, 36.4f), Vec3(0.76f, 0.66f, 0.10f), metalTextureId, true);

    // Prep counter with Krabby Patty buns & condiments
    glColor3f(0.78f, 0.80f, 0.84f);
    PrimitiveDrawer::drawCube(Vec3(55.0f, 1.3f, 36.2f), Vec3(5.6f, 2.2f, 2.2f), metalTextureId, true);
    glColor3f(0.90f, 0.68f, 0.28f);
    PrimitiveDrawer::drawSphere(Vec3(53.8f, 2.75f, 36.2f), 0.56f, 0, 12, 10, true);
    PrimitiveDrawer::drawSphere(Vec3(55.0f, 2.75f, 36.2f), 0.56f, 0, 12, 10, true);
    // Ketchup & mustard bottles
    glColor3f(0.88f, 0.14f, 0.12f);
    PrimitiveDrawer::drawCylinder(Vec3(56.6f, 2.4f, 36.0f), 0.22f, 0.95f, 0, 10, true);
    glColor3f(0.96f, 0.84f, 0.14f);
    PrimitiveDrawer::drawCylinder(Vec3(57.2f, 2.4f, 36.4f), 0.22f, 0.95f, 0, 10, true);

    // Wall storage shelves with sauce cans
    glColor3f(0.62f, 0.66f, 0.70f);
    PrimitiveDrawer::drawCube(Vec3(55.0f, 5.2f, 34.8f), Vec3(5.4f, 0.22f, 1.2f), metalTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(55.0f, 6.8f, 34.8f), Vec3(5.4f, 0.22f, 1.2f), metalTextureId, true);
    glColor3f(0.24f, 0.68f, 0.36f);
    PrimitiveDrawer::drawCylinder(Vec3(53.8f, 5.3f, 34.8f), 0.28f, 0.75f, 0, 10, true);
    glColor3f(0.92f, 0.48f, 0.16f);
    PrimitiveDrawer::drawCylinder(Vec3(55.0f, 5.3f, 34.8f), 0.28f, 0.75f, 0, 10, true);
    glColor3f(0.26f, 0.52f, 0.88f);
    PrimitiveDrawer::drawCylinder(Vec3(56.2f, 6.9f, 34.8f), 0.28f, 0.75f, 0, 10, true);

    glPopAttrib();
    glEndList();
}

bool KrustyKrabZone::playerNearKitchenDoor(const Camera& camera) const {
    return Math::distance(camera.getPosition(), kitchenDoorPos + Vec3(0.0f, 2.5f, 0.0f)) <= Config::INTERACT_RANGE;
}

void KrustyKrabZone::update(float deltaTime) {
    float targetKitchenAngle = kitchenDoorOpen ? 92.0f : 0.0f;
    kitchenDoorAngle += (targetKitchenAngle - kitchenDoorAngle) * Math::clamp(deltaTime * 6.0f, 0.0f, 1.0f);

    // Double entrance doors swing wider warmly when camera approaches front entrance
    float targetFrontAngle = 25.0f;
    if (cameraPtr && Math::distance(cameraPtr->getPosition(), frontEntrancePos + Vec3(0.0f, 2.5f, 0.0f)) < 12.0f) {
        targetFrontAngle = 82.0f;
    }
    entranceDoorAngle += (targetFrontAngle - entranceDoorAngle) * Math::clamp(deltaTime * 4.5f, 0.0f, 1.0f);

    // Trigger sizzling audio automatically when camera is near open kitchen or inside kitchen
    if (cameraPtr && cookingSoundId >= 0) {
        bool nearKitchen = Math::distance(cameraPtr->getPosition(), Vec3(50.0f, 2.5f, 38.0f)) < 10.0f;
        bool shouldPlay = kitchenDoorOpen && nearKitchen;
        if (shouldPlay && !cookingAudioPlaying) {
            AudioManager::getInstance()->playSound(cookingSoundId, true, 0.7f);
            cookingAudioPlaying = true;
        } else if (!kitchenDoorOpen && cookingAudioPlaying) {
            AudioManager::getInstance()->stopSound(cookingSoundId);
            cookingAudioPlaying = false;
        }
    }
}

void KrustyKrabZone::renderOpaque() {
    if (exteriorDisplayList != 0) glCallList(exteriorDisplayList);
    if (diningAreaDisplayList != 0) glCallList(diningAreaDisplayList);
    if (kitchenDisplayList != 0) glCallList(kitchenDisplayList);

    // [EXTERNAL MODEL SLOT: Z2_KRABBY_PATTY_PROP]
    // ObjModelLoader::renderModel(krabbyPattyObjId, Vec3(50.0f, 2.65f, 46.2f), 1.0f, 0.0f, 0);
    // [EXTERNAL MODEL SLOT: Z2_BARREL_CHAIR_PROP]
    // ObjModelLoader::renderModel(barrelChairObjId, Vec3(44.2f, 0.2f, 55.2f), 1.0f, 0.0f, counterTextureId);

    glPushAttrib(GL_CURRENT_BIT);

    // Animated double entrance doors on +Z facade
    glColor3f(0.54f, 0.30f, 0.16f);
    // Left door leaf
    glPushMatrix();
    glTranslatef(47.4f, 1.5f, 58.0f);
    glRotatef(-entranceDoorAngle, 0.0f, 1.0f, 0.0f);
    PrimitiveDrawer::drawCube(Vec3(1.2f, 2.8f, 0.0f), Vec3(2.4f, 5.6f, 0.28f), counterTextureId, true);
    glPopMatrix();
    // Right door leaf
    glPushMatrix();
    glTranslatef(52.6f, 1.5f, 58.0f);
    glRotatef(entranceDoorAngle, 0.0f, 1.0f, 0.0f);
    PrimitiveDrawer::drawCube(Vec3(-1.2f, 2.8f, 0.0f), Vec3(2.4f, 5.6f, 0.28f), counterTextureId, true);
    glPopMatrix();

    // Animated swinging kitchen door strictly at (50, 0, 42)
    glPushMatrix();
    glTranslatef(kitchenDoorPos.x - 1.75f, kitchenDoorPos.y, kitchenDoorPos.z);
    glRotatef(-kitchenDoorAngle, 0.0f, 1.0f, 0.0f);
    glColor3f(0.55f, 0.32f, 0.16f);
    PrimitiveDrawer::drawCube(Vec3(1.75f, 2.6f, 0.0f), Vec3(3.5f, 5.2f, 0.30f), counterTextureId, true);
    glColor3f(0.86f, 0.88f, 0.90f);
    PrimitiveDrawer::drawSphere(Vec3(1.75f, 3.8f, 0.20f), 0.45f, metalTextureId, 12, 10, true);
    glPopMatrix();

    glPopAttrib();
}

void KrustyKrabZone::renderMirrors() {
    // Decorative dining wall mirror facing -X
    Vec3 mirrorPos(59.54f, 4.6f, 50.0f);
    Vec3 mirrorNormal(-1.0f, 0.0f, 0.0f);

    PrimitiveDrawer::drawPlanarMirror(mirrorPos, mirrorNormal, 5.4f, 4.2f, [this]() {
        if (diningAreaDisplayList != 0) {
            glCallList(diningAreaDisplayList);
        }
    });
}

void KrustyKrabZone::renderTransparent() {
    glPushAttrib(GL_CURRENT_BIT);
    glColor4f(0.50f, 0.86f, 0.96f, 0.38f);

    // Large panoramic front glass windows
    PrimitiveDrawer::drawCube(Vec3(45.1f, 4.4f, 58.0f), Vec3(4.0f, 5.8f, 0.16f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(54.9f, 4.4f, 58.0f), Vec3(4.0f, 5.8f, 0.16f), 0, true);

    // Kitchen pass-through order window glass
    glColor4f(0.62f, 0.90f, 0.96f, 0.32f);
    PrimitiveDrawer::drawCube(Vec3(44.9f, 4.7f, 42.0f), Vec3(3.3f, 2.2f, 0.14f), 0, true);

    glPopAttrib();
}

void KrustyKrabZone::handleInput(const Camera& camera) {
    if (playerNearKitchenDoor(camera)) {
        kitchenDoorOpen = !kitchenDoorOpen;
        CollisionManager::getInstance()->setBoxActive(kitchenDoorColliderId, !kitchenDoorOpen);
        Logger::logInfo(std::string("Zone2_KrustyKrab kitchen door at (50,0,42) ") +
                        (kitchenDoorOpen ? "OPENED" : "CLOSED"));

        if (doorSfxSoundId >= 0) {
            AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
        }
        if (cookingSoundId >= 0) {
            if (kitchenDoorOpen) {
                AudioManager::getInstance()->playSound(cookingSoundId, true, 0.7f);
                cookingAudioPlaying = true;
            } else {
                AudioManager::getInstance()->stopSound(cookingSoundId);
                cookingAudioPlaying = false;
            }
        }
    }
}

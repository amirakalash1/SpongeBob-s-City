#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "HarborZone.h"

#include "../../Core/AudioManager.h"
#include "../../Core/Camera.h"
#include "../../Core/CollisionManager.h"
#include "../../Core/Config.h"
#include "../../Core/LightingManager.h"
#include "../../Core/Logger.h"
#include "../../Core/ObjModelLoader.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

#include <cmath>

HarborZone::HarborZone()
    : dockColliderId(-1),
      submarineHullColliderId(-1),
      insideSubmarine(false),
      woodTextureId(0),
      submarineHullTextureId(0),
      cockpitTextureId(0),
      metalTextureId(0),
      submarineEngineSoundId(-1),
      hatchSfxSoundId(-1),
      dockDisplayList(0),
      boatDisplayList(0),
      submarineDisplayList(0),
      cockpitDisplayList(0),
      submarineBasePosition(50.0f, 3.0f, -72.0f),
      submarinePosition(50.0f, 3.0f, -72.0f),
      submarineForward(0.0f, 0.0f, -1.0f),
      submarineYawDeg(0.0f),
      submarineSpeed(0.0f),
      bobTime(0.0f),
      propellerAngle(0.0f),
      helmWheelAngle(0.0f),
      zoneCenter(Config::ZONE4_CENTER),
      entryHatchPosition(50.0f, 2.0f, -65.0f),
      cameraPtr(nullptr) {}

HarborZone::~HarborZone() {
    if (dockDisplayList != 0) {
        glDeleteLists(dockDisplayList, 1);
        dockDisplayList = 0;
    }
    if (boatDisplayList != 0) {
        glDeleteLists(boatDisplayList, 1);
        boatDisplayList = 0;
    }
    if (submarineDisplayList != 0) {
        glDeleteLists(submarineDisplayList, 1);
        submarineDisplayList = 0;
    }
    if (cockpitDisplayList != 0) {
        glDeleteLists(cockpitDisplayList, 1);
        cockpitDisplayList = 0;
    }
}

void HarborZone::init() {
    TextureManager* tm = TextureManager::getInstance();

    woodTextureId = tm->loadTexture("assets/textures/wood.png");
    submarineHullTextureId = tm->loadTexture("assets/textures/submarine_hull.png");
    cockpitTextureId = tm->loadTexture("assets/textures/metal.png");
    metalTextureId = tm->loadTexture("assets/textures/metal.png");

    // [EXTERNAL MODEL SLOT: Z4_CRATE_PROP]
    // cratePropObjId = ObjModelLoader::loadModel("assets/models/crate.obj", 0.9f);
    // [EXTERNAL MODEL SLOT: Z4_HELM_PROP]
    // helmPropObjId = ObjModelLoader::loadModel("assets/models/helm_wheel.obj", 0.7f);

    // Exclusive GL_LIGHT4 (warm yellow dock lantern) and GL_LIGHT5 (dim red submarine cockpit)
    LightingManager* lm = LightingManager::getInstance();

    lm->registerZoneLight("Zone4_Harbor_Dock", GL_LIGHT4);
    lm->setLightPosition("Zone4_Harbor_Dock", Vec4(zoneCenter.x + 3.5f, 7.6f, zoneCenter.z - 10.0f, 1.0f));
    lm->setLightColor("Zone4_Harbor_Dock",
                      Vec4(0.24f, 0.20f, 0.08f, 1.0f),
                      Vec4(0.98f, 0.82f, 0.36f, 1.0f),
                      Vec4(0.88f, 0.74f, 0.36f, 1.0f));
    lm->enableLight("Zone4_Harbor_Dock", true);

    lm->registerZoneLight("Zone4_Harbor_Submarine", GL_LIGHT5);
    lm->setLightPosition("Zone4_Harbor_Submarine",
                         Vec4(submarinePosition.x, submarinePosition.y + 1.5f, submarinePosition.z - 2.0f, 1.0f));
    lm->setLightColor("Zone4_Harbor_Submarine",
                      Vec4(0.24f, 0.05f, 0.05f, 1.0f),
                      Vec4(0.90f, 0.18f, 0.16f, 1.0f),
                      Vec4(0.78f, 0.26f, 0.24f, 1.0f));
    lm->enableLight("Zone4_Harbor_Submarine", true);

    // Exclusive GL_LIGHT6: True OpenGL SPOTLIGHT mounted on submarine nose headlight!
    lm->registerZoneLight("Zone4_Harbor_Spotlight", GL_LIGHT6);
    Vec3 spotPos = submarinePosition + submarineForward * 7.8f + Vec3(0.0f, 0.2f, 0.0f);
    lm->setLightPosition("Zone4_Harbor_Spotlight", Vec4(spotPos.x, spotPos.y, spotPos.z, 1.0f));
    lm->setLightColor("Zone4_Harbor_Spotlight",
                      Vec4(0.02f, 0.02f, 0.02f, 1.0f),
                      Vec4(0.98f, 0.96f, 0.78f, 1.0f),
                      Vec4(1.00f, 1.00f, 0.92f, 1.0f));
    lm->setSpotlight("Zone4_Harbor_Spotlight", submarineForward, 30.0f, 12.0f);
    lm->enableLight("Zone4_Harbor_Spotlight", true);

    CollisionManager* cm = CollisionManager::getInstance();
    // Lowered dock base collider top (0.35f < camera min-height bottom 1.5 - 1.0 = 0.50f)
    // so the player walks seamlessly onto and across the dock without snagging!
    dockColliderId = cm->addBox(
        zoneCenter + Vec3(-4.0f, -0.5f, -15.0f), zoneCenter + Vec3(4.0f, 0.35f, 15.0f));
    // Submarine outer hull collider (disabled when inside cockpit)
    submarineHullColliderId = cm->addBox(
        submarineBasePosition + Vec3(-2.4f, -2.0f, -8.0f),
        submarineBasePosition + Vec3( 2.4f,  2.6f,  8.0f));

    submarineEngineSoundId = AudioManager::getInstance()->loadSound("assets/audio/zone4_submarine.wav");
    hatchSfxSoundId = AudioManager::getInstance()->loadSound("assets/audio/door_open.wav");

    buildDock();
    buildBoats();
    buildSubmarine();
    buildCockpit();

    Logger::logInfo("Zone4_Harbor initialized at (50, 0, -50) with 2 moored boats & steerable submarine [GL_LIGHT4 + GL_LIGHT5 + GL_LIGHT6 spotlight]");
}

void HarborZone::buildDock() {
    if (dockDisplayList != 0) {
        glDeleteLists(dockDisplayList, 1);
    }

    dockDisplayList = glGenLists(1);
    glNewList(dockDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Timber dock pier: 30 units long x 8 units wide
    for (int i = 0; i < 15; ++i) {
        float zOff = 14.0f - i * 2.0f;
        float shade = (i % 2 == 0) ? 1.0f : 0.90f;
        glColor3f(0.60f * shade, 0.42f * shade, 0.24f * shade);
        PrimitiveDrawer::drawCube(zoneCenter + Vec3(0.0f, 1.0f, zOff), Vec3(8.0f, 0.36f, 1.86f), woodTextureId, true);
    }

    // Side structural stringer beams
    glColor3f(0.42f, 0.28f, 0.16f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-3.8f, 0.65f, 0.0f), Vec3(0.35f, 0.42f, 30.0f), woodTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 3.8f, 0.65f, 0.0f), Vec3(0.35f, 0.42f, 30.0f), woodTextureId, true);

    // Vertical wooden pilings anchored down into seabed
    glColor3f(0.38f, 0.26f, 0.15f);
    for (int i = 0; i < 6; ++i) {
        float zOff = 13.0f - i * 5.2f;
        PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-3.6f, -0.5f, zOff), 0.38f, 3.0f, woodTextureId, 10, true);
        PrimitiveDrawer::drawCylinder(zoneCenter + Vec3( 3.6f, -0.5f, zOff), 0.38f, 3.0f, woodTextureId, 10, true);
    }

    // Mooring bollards & draped rope guardrails
    glColor3f(0.32f, 0.22f, 0.12f);
    for (int i = 0; i < 4; ++i) {
        float zOff = 12.0f - i * 8.6f;
        PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-3.55f, 1.15f, zOff), 0.28f, 1.45f, woodTextureId, 10, true);
        PrimitiveDrawer::drawCylinder(zoneCenter + Vec3( 3.55f, 1.15f, zOff), 0.28f, 1.45f, woodTextureId, 10, true);
    }
    glColor3f(0.76f, 0.66f, 0.44f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-3.55f, 2.2f, 0.0f), Vec3(0.14f, 0.14f, 26.0f), 0, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 3.55f, 2.2f, 0.0f), Vec3(0.14f, 0.14f, 26.0f), 0, true);

    // Stacked harbor cargo crates
    glColor3f(0.66f, 0.46f, 0.24f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-2.4f, 1.85f, 6.0f), Vec3(1.5f, 1.4f, 1.5f), woodTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-2.1f, 3.15f, 6.0f), Vec3(1.2f, 1.2f, 1.2f), woodTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 2.3f, 1.85f, 1.5f), Vec3(1.6f, 1.4f, 1.8f), woodTextureId, true);

    // Overhead harbor lantern post (GL_LIGHT4)
    glColor3f(0.26f, 0.28f, 0.32f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(3.5f, 1.1f, -10.0f), 0.20f, 6.4f, metalTextureId, 10, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(2.8f, 7.4f, -10.0f), Vec3(1.6f, 0.18f, 0.18f), metalTextureId, true);
    glColor3f(1.0f, 0.88f, 0.42f);
    PrimitiveDrawer::drawSphere(zoneCenter + Vec3(2.3f, 7.1f, -10.0f), 0.52f, 0, 12, 10, true);

    // Boarding ramp extending to submarine hatch
    glColor3f(0.54f, 0.38f, 0.20f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(0.0f, 1.25f, -15.5f), Vec3(3.2f, 0.22f, 3.4f), woodTextureId, true);

    glPopAttrib();
    glEndList();
}

void HarborZone::buildBoats() {
    if (boatDisplayList != 0) {
        glDeleteLists(boatDisplayList, 1);
    }

    boatDisplayList = glGenLists(1);
    glNewList(boatDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Local wooden rowboat centered at origin, bow pointing along -Z
    // Flat keel hull bottom
    glColor3f(0.46f, 0.28f, 0.14f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.25f, 0.0f), Vec3(2.8f, 0.45f, 6.2f), woodTextureId, true);

    // Hull port & starboard sidewalls
    glColor3f(0.62f, 0.38f, 0.20f);
    PrimitiveDrawer::drawCube(Vec3(-1.35f, 0.85f, 0.0f), Vec3(0.26f, 1.05f, 6.2f), woodTextureId, true);
    PrimitiveDrawer::drawCube(Vec3( 1.35f, 0.85f, 0.0f), Vec3(0.26f, 1.05f, 6.2f), woodTextureId, true);

    // Stern transom wall
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.85f, 3.0f), Vec3(2.96f, 1.05f, 0.28f), woodTextureId, true);

    // Pointed tapered bow (-Z)
    glColor3f(0.56f, 0.34f, 0.18f);
    glPushMatrix();
    glTranslatef(0.0f, 0.78f, -3.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 1.48f, 2.2f, woodTextureId, 4, true);
    glPopMatrix();

    // Red painted gunwale trim rail
    glColor3f(0.82f, 0.22f, 0.18f);
    PrimitiveDrawer::drawCube(Vec3(-1.38f, 1.42f, 0.0f), Vec3(0.32f, 0.16f, 6.3f), 0, true);
    PrimitiveDrawer::drawCube(Vec3( 1.38f, 1.42f, 0.0f), Vec3(0.32f, 0.16f, 6.3f), 0, true);
    PrimitiveDrawer::drawCube(Vec3( 0.0f,  1.42f, 3.02f), Vec3(3.04f, 0.16f, 0.32f), 0, true);

    // Two wooden rowing benches
    glColor3f(0.72f, 0.50f, 0.28f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.92f, -0.8f), Vec3(2.5f, 0.16f, 0.72f), woodTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.92f,  1.4f), Vec3(2.5f, 0.16f, 0.72f), woodTextureId, true);

    // Small mast & rolled sail pole + oar resting on gunwale
    glColor3f(0.42f, 0.28f, 0.15f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.45f, -1.6f), 0.12f, 3.6f, woodTextureId, 8, true);
    glColor3f(0.92f, 0.88f, 0.78f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 3.2f, -1.45f), Vec3(2.2f, 0.85f, 0.12f), 0, true);

    glPopAttrib();
    glEndList();
}

void HarborZone::buildSubmarine() {
    if (submarineDisplayList != 0) {
        glDeleteLists(submarineDisplayList, 1);
    }

    submarineDisplayList = glGenLists(1);
    glNewList(submarineDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Local space centered at submarine origin, bow pointing along -Z
    // Main elongated yellow/riveted hull cylinder (15 units long, diameter 4)
    glColor3f(0.95f, 0.80f, 0.16f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 7.5f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 2.0f, 15.0f, submarineHullTextureId, 24, true);
    glPopMatrix();

    // Nose hemisphere (-Z bow)
    glColor3f(0.90f, 0.74f, 0.14f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, -7.5f), 2.0f, submarineHullTextureId, 20, 16, true);

    // Tail cone (+Z stern)
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 7.5f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 2.0f, 3.6f, submarineHullTextureId, 20, true);
    glPopMatrix();

    // Red trim band along hull sides
    glColor3f(0.84f, 0.18f, 0.16f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 0.0f), Vec3(4.18f, 0.45f, 13.8f), 0, true);

    // Front & rear diving planes
    glColor3f(0.82f, 0.22f, 0.18f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.1f, -5.2f), Vec3(5.8f, 0.22f, 1.3f), metalTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 10.6f), Vec3(5.4f, 0.25f, 1.6f), metalTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 10.6f), Vec3(0.25f, 4.8f, 1.6f), metalTextureId, true);

    // Conning tower sail + top hatch rim
    glColor3f(0.88f, 0.72f, 0.14f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 2.55f, -0.4f), Vec3(2.2f, 2.4f, 4.5f), submarineHullTextureId, true);
    glColor3f(0.32f, 0.36f, 0.42f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 3.72f, 0.4f), 0.78f, 0.32f, metalTextureId, 14, true);

    // Periscope mast
    glColor3f(0.32f, 0.36f, 0.42f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 3.7f, -1.2f), 0.16f, 2.4f, metalTextureId, 10, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 5.9f, -1.55f), Vec3(0.40f, 0.36f, 0.88f), metalTextureId, true);

    // Propeller hub housing
    glColor3f(0.24f, 0.28f, 0.32f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, 11.2f), 0.56f, metalTextureId, 12, 10, true);

    // Glowing front nose headlight lens (visual source for GL_LIGHT6 spotlight)
    glColor3f(1.0f, 0.96f, 0.68f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.2f, -9.45f), 0.42f, 0, 12, 10, true);

    glPopAttrib();
    glEndList();
}

void HarborZone::buildCockpit() {
    if (cockpitDisplayList != 0) {
        glDeleteLists(cockpitDisplayList, 1);
    }

    cockpitDisplayList = glGenLists(1);
    glNewList(cockpitDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Cockpit dashboard & control console
    glColor3f(0.24f, 0.28f, 0.34f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.25f, -3.5f), Vec3(2.9f, 1.45f, 1.15f), cockpitTextureId, true);

    // Glowing instrument gauges
    glColor3f(0.96f, 0.22f, 0.20f);
    PrimitiveDrawer::drawSphere(Vec3(-0.78f, 1.0f, -3.02f), 0.22f, 0, 10, 10, true);
    glColor3f(0.20f, 0.94f, 0.46f);
    PrimitiveDrawer::drawSphere(Vec3( 0.00f, 1.0f, -3.02f), 0.22f, 0, 10, 10, true);
    glColor3f(0.24f, 0.82f, 0.98f);
    PrimitiveDrawer::drawSphere(Vec3( 0.78f, 1.0f, -3.02f), 0.22f, 0, 10, 10, true);

    // Internal periscope column
    glColor3f(0.36f, 0.40f, 0.46f);
    PrimitiveDrawer::drawCylinder(Vec3(0.95f, -0.4f, -2.0f), 0.14f, 3.0f, metalTextureId, 10, true);

    // Captain's pilot seat
    glColor3f(0.46f, 0.22f, 0.16f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, -0.3f, -1.0f), Vec3(1.45f, 0.42f, 1.2f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f,  0.55f, -0.45f), Vec3(1.45f, 1.45f, 0.35f), 0, true);

    glPopAttrib();
    glEndList();
}

void HarborZone::updateSubmarineControls(float deltaTime) {
    if (!insideSubmarine) {
        // Gentle damping when unoccupied
        submarineSpeed *= Math::clamp(1.0f - deltaTime * 2.5f, 0.0f, 1.0f);
        return;
    }

    float throttle = 0.0f;
    float steer = 0.0f;
    float dive = 0.0f;

    if ((GetAsyncKeyState('W') & 0x8000) || (GetAsyncKeyState(VK_UP) & 0x8000))    throttle += 1.0f;
    if ((GetAsyncKeyState('S') & 0x8000) || (GetAsyncKeyState(VK_DOWN) & 0x8000))  throttle -= 1.0f;
    if ((GetAsyncKeyState('A') & 0x8000) || (GetAsyncKeyState(VK_LEFT) & 0x8000))  steer += 1.0f;
    if ((GetAsyncKeyState('D') & 0x8000) || (GetAsyncKeyState(VK_RIGHT) & 0x8000)) steer -= 1.0f;
    if (GetAsyncKeyState(VK_SPACE) & 0x8000) dive += 1.0f;
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000) dive -= 1.0f;

    submarineYawDeg += steer * 52.0f * deltaTime;
    helmWheelAngle += (steer * 40.0f - helmWheelAngle) * Math::clamp(deltaTime * 8.0f, 0.0f, 1.0f);

    float yawRad = Math::radians(submarineYawDeg);
    // Forward vector along local -Z rotated by yaw around +Y
    submarineForward = Math::normalize(Vec3(-std::sin(yawRad), 0.0f, -std::cos(yawRad)));

    float targetSpeed = throttle * 14.0f;
    submarineSpeed += (targetSpeed - submarineSpeed) * Math::clamp(deltaTime * 3.5f, 0.0f, 1.0f);

    submarineBasePosition += submarineForward * (submarineSpeed * deltaTime);
    submarineBasePosition.y += dive * 5.0f * deltaTime;

    // Keep submarine safely inside Harbor open water bounds
    submarineBasePosition.x = Math::clamp(submarineBasePosition.x, 12.0f, 90.0f);
    submarineBasePosition.y = Math::clamp(submarineBasePosition.y, 2.2f, 22.0f);
    submarineBasePosition.z = Math::clamp(submarineBasePosition.z, -92.0f, -60.0f);
}

bool HarborZone::playerNearSubmarineEntry(const Camera& camera) const {
    return (Math::distance(camera.getPosition(), entryHatchPosition) <= Config::INTERACT_RANGE) ||
           (Math::distance(camera.getPosition(), submarinePosition) <= Config::INTERACT_RANGE + 3.0f);
}

void HarborZone::update(float deltaTime) {
    bobTime += deltaTime;

    updateSubmarineControls(deltaTime);

    // Spinning rear propeller (spins faster while cruising!)
    float propSpeed = 120.0f + std::abs(submarineSpeed) * 50.0f;
    propellerAngle += propSpeed * deltaTime;
    if (propellerAngle >= 360.0f) {
        propellerAngle -= 360.0f;
    }

    // Gentle floating bobbing motion underwater
    submarinePosition.x = submarineBasePosition.x;
    submarinePosition.y = submarineBasePosition.y + 0.35f * std::sin(bobTime * 1.4f);
    submarinePosition.z = submarineBasePosition.z;

    // Keep entry hatch marker aligned behind/beside submarine for easy re-entry
    entryHatchPosition = submarinePosition - submarineForward * 6.5f;

    // Keep GL_LIGHT5 tracking inside the submarine cockpit
    LightingManager::getInstance()->setLightPosition(
        "Zone4_Harbor_Submarine",
        Vec4(submarinePosition.x, submarinePosition.y + 1.5f, submarinePosition.z, 1.0f));

    // Keep GL_LIGHT6 spotlight mounted on submarine nose pointing along submarineForward
    Vec3 spotPos = submarinePosition + submarineForward * 9.5f + Vec3(0.0f, 0.2f, 0.0f);
    LightingManager::getInstance()->setLightPosition(
        "Zone4_Harbor_Spotlight", Vec4(spotPos.x, spotPos.y, spotPos.z, 1.0f));
    LightingManager::getInstance()->setSpotlight(
        "Zone4_Harbor_Spotlight", submarineForward, 30.0f, 12.0f);
}

void HarborZone::renderOpaque() {
    if (dockDisplayList != 0) {
        glCallList(dockDisplayList);
    }

    // 2 small manual wooden boats moored beside the pier with gentle water-bobbing
    if (boatDisplayList != 0) {
        // West moored boat
        glPushMatrix();
        glTranslatef(41.2f, 0.45f + 0.22f * std::sin(bobTime * 1.6f), -53.0f);
        glRotatef(6.0f + 2.5f * std::sin(bobTime * 1.1f), 0.0f, 1.0f, 0.0f);
        glRotatef(2.8f * std::sin(bobTime * 1.3f), 0.0f, 0.0f, 1.0f);
        glCallList(boatDisplayList);
        glPopMatrix();

        // East moored boat
        glPushMatrix();
        glTranslatef(58.8f, 0.45f + 0.22f * std::sin(bobTime * 1.5f + 2.1f), -44.0f);
        glRotatef(174.0f + 2.2f * std::cos(bobTime * 1.0f), 0.0f, 1.0f, 0.0f);
        glRotatef(2.6f * std::cos(bobTime * 1.4f), 0.0f, 0.0f, 1.0f);
        glCallList(boatDisplayList);
        glPopMatrix();
    }

    // [EXTERNAL MODEL SLOT: Z4_CRATE_PROP]
    // ObjModelLoader::renderModel(cratePropObjId, zoneCenter + Vec3(2.3f, 1.2f, 4.0f), 1.0f, 15.0f, woodTextureId);

    glPushAttrib(GL_CURRENT_BIT);
    glPushMatrix();
    glTranslatef(submarinePosition.x, submarinePosition.y, submarinePosition.z);
    glRotatef(submarineYawDeg, 0.0f, 1.0f, 0.0f);

    if (submarineDisplayList != 0) glCallList(submarineDisplayList);
    if (cockpitDisplayList != 0) glCallList(cockpitDisplayList);

    // [EXTERNAL MODEL SLOT: Z4_HELM_PROP]
    // ObjModelLoader::renderModel(helmPropObjId, Vec3(0.0f, 1.0f, -2.7f), 1.0f, 0.0f, woodTextureId);

    // Animated steering helm wheel inside cockpit
    glColor3f(0.56f, 0.36f, 0.18f);
    glPushMatrix();
    glTranslatef(0.0f, 1.05f, -2.78f);
    glRotatef(helmWheelAngle, 0.0f, 0.0f, 1.0f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 0.0f), Vec3(1.15f, 0.12f, 0.12f), woodTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 0.0f), Vec3(0.12f, 1.15f, 0.12f), woodTextureId, true);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, 0.0f), 0.18f, metalTextureId, 10, 10, true);
    glPopMatrix();

    // Animated spinning rear propeller blades at stern (z = +11.45)
    glColor3f(0.86f, 0.72f, 0.22f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 11.45f);
    glRotatef(propellerAngle, 0.0f, 0.0f, 1.0f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 0.0f), Vec3(3.4f, 0.42f, 0.12f), metalTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 0.0f), Vec3(0.42f, 3.4f, 0.12f), metalTextureId, true);
    glPopMatrix();

    glPopMatrix();
    glPopAttrib();
}

void HarborZone::renderMirrors() {
    // Rearview cockpit mirror mounted above dashboard facing back along -submarineForward
    Vec3 mirrorPos = submarinePosition + submarineForward * 2.5f + Vec3(0.0f, 1.9f, 0.0f);
    Vec3 mirrorNormal = -submarineForward;

    PrimitiveDrawer::drawPlanarMirror(mirrorPos, mirrorNormal, 1.5f, 0.85f, [this]() {
        glPushMatrix();
        glTranslatef(submarinePosition.x, submarinePosition.y, submarinePosition.z);
        glRotatef(submarineYawDeg, 0.0f, 1.0f, 0.0f);
        if (cockpitDisplayList != 0) {
            glCallList(cockpitDisplayList);
        }
        glPopMatrix();
    });
}

void HarborZone::renderTransparent() {
    glPushAttrib(GL_CURRENT_BIT);
    glColor4f(0.28f, 0.80f, 0.98f, 0.40f);

    glPushMatrix();
    glTranslatef(submarinePosition.x, submarinePosition.y, submarinePosition.z);
    glRotatef(submarineYawDeg, 0.0f, 1.0f, 0.0f);

    // Forward cockpit viewport dome
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 1.3f, -5.8f), 1.35f, 0, 16, 12, true);
    // Side observation portholes
    PrimitiveDrawer::drawSphere(Vec3(-1.95f, 0.4f, -1.8f), 0.56f, 0, 12, 10, true);
    PrimitiveDrawer::drawSphere(Vec3( 1.95f, 0.4f, -1.8f), 0.56f, 0, 12, 10, true);
    PrimitiveDrawer::drawSphere(Vec3(-1.95f, 0.4f,  2.0f), 0.56f, 0, 12, 10, true);
    PrimitiveDrawer::drawSphere(Vec3( 1.95f, 0.4f,  2.0f), 0.56f, 0, 12, 10, true);

    glPopMatrix();
    glPopAttrib();
}

void HarborZone::handleInput(const Camera& camera) {
    if (insideSubmarine) {
        insideSubmarine = false;
        submarineSpeed = 0.0f;
        CollisionManager::getInstance()->setBoxActive(submarineHullColliderId, true);

        if (cameraPtr) {
            cameraPtr->detach();
            cameraPtr->setPosition(submarinePosition - submarineForward * 9.5f + Vec3(0.0f, 2.5f, 0.0f));
        }
        if (hatchSfxSoundId >= 0) {
            AudioManager::getInstance()->playSFX(hatchSfxSoundId, 0.85f);
        }
        if (submarineEngineSoundId >= 0) {
            AudioManager::getInstance()->stopSound(submarineEngineSoundId);
        }
        Logger::logInfo("Zone4_Harbor: exited submarine cockpit -> Free Roam mode");
    } else if (playerNearSubmarineEntry(camera)) {
        insideSubmarine = true;
        CollisionManager::getInstance()->setBoxActive(submarineHullColliderId, false);

        // Attach Driver's Seat camera via pointer API
        if (cameraPtr) {
            cameraPtr->attachToTarget(&submarinePosition, &submarineForward);
        }
        if (hatchSfxSoundId >= 0) {
            AudioManager::getInstance()->playSFX(hatchSfxSoundId, 0.85f);
        }
        if (submarineEngineSoundId >= 0) {
            AudioManager::getInstance()->playSound(submarineEngineSoundId, true, 0.75f);
        }
        Logger::logInfo("Zone4_Harbor: entered submarine cockpit -> Driver's Seat mode (WASD/Arrows steer & cruise, Space/Shift dive)");
    }
}

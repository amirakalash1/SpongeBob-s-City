#include "ParkZone.h"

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

ParkZone::ParkZone()
    : rideColliderId(-1),
      controlRoomDoorColliderId(-1),
      controlRoomDoorOpen(false),
      controlRoomDoorAngle(0.0f),
      animationTime(0.0f),
      ferrisAngle(0.0f),
      rockTextureId(0),
      coralTextureId(0),
      controlRoomTextureId(0),
      jellyfishTextureId(0),
      woodTextureId(0),
      metalTextureId(0),
      jellyfishBuzzSoundId(-1),
      doorSfxSoundId(-1),
      buzzPlaying(false),
      parkDisplayList(0),
      controlRoomDisplayList(0),
      ferrisBaseDisplayList(0),
      zoneCenter(Config::ZONE3_CENTER),
      controlRoomCenter(-45.0f, 0.0f, -55.0f),
      controlRoomDoorPos(-40.0f, 0.0f, -55.0f),
      ferrisCenter(-68.0f, 0.0f, -34.0f),
      cameraPtr(nullptr) {
    for (int i = 0; i < 5; ++i) rockFormationColliderIds[i] = -1;
    for (int i = 0; i < 6; ++i) controlRoomWallColliderIds[i] = -1;
}

ParkZone::~ParkZone() {
    if (parkDisplayList != 0) {
        glDeleteLists(parkDisplayList, 1);
        parkDisplayList = 0;
    }
    if (controlRoomDisplayList != 0) {
        glDeleteLists(controlRoomDisplayList, 1);
        controlRoomDisplayList = 0;
    }
    if (ferrisBaseDisplayList != 0) {
        glDeleteLists(ferrisBaseDisplayList, 1);
        ferrisBaseDisplayList = 0;
    }
}

void ParkZone::init() {
    TextureManager* tm = TextureManager::getInstance();

    rockTextureId = tm->loadTexture("assets/textures/rock.png");
    coralTextureId = tm->loadTexture("assets/textures/coral.png");
    controlRoomTextureId = tm->loadTexture("assets/textures/interior_wall.png");
    jellyfishTextureId = tm->loadTexture("assets/textures/jellyfish.png");
    woodTextureId = tm->loadTexture("assets/textures/wood.png");
    metalTextureId = tm->loadTexture("assets/textures/metal.png");

    // [EXTERNAL MODEL SLOT: Z3_CORAL_PROP]
    // coralPropObjId = ObjModelLoader::loadModel("assets/models/coral_prop.obj", 0.9f);
    // [EXTERNAL MODEL SLOT: Z3_FISH_PROP]
    // fishPropObjId = ObjModelLoader::loadModel("assets/models/fish_prop.obj", 0.5f);

    // Exclusive GL_LIGHT3 cool blue-white park/control room lighting
    LightingManager* lm = LightingManager::getInstance();
    lm->registerZoneLight("Zone3_JellyfishPark", GL_LIGHT3);
    lm->setLightPosition("Zone3_JellyfishPark",
                         Vec4(controlRoomCenter.x, 7.2f, controlRoomCenter.z, 1.0f));
    lm->setLightColor("Zone3_JellyfishPark",
                      Vec4(0.16f, 0.22f, 0.30f, 1.0f),
                      Vec4(0.58f, 0.84f, 1.00f, 1.0f),
                      Vec4(0.70f, 0.90f, 1.00f, 1.0f));
    lm->enableLight("Zone3_JellyfishPark", true);

    CollisionManager* cm = CollisionManager::getInstance();

    // 5 rock formations scattered across Jellyfish Fields
    const Vec3 rockOffsets[5] = {
        Vec3(-14.0f, 0.0f,  10.0f),
        Vec3(-26.0f, 0.0f, -14.0f),
        Vec3( -6.0f, 0.0f,  14.0f),
        Vec3( 14.0f, 0.0f,  12.0f),
        Vec3( -8.0f, 0.0f, -20.0f)
    };
    const float rockRadii[5] = { 3.2f, 3.8f, 2.8f, 3.0f, 3.5f };

    for (int i = 0; i < 5; ++i) {
        Vec3 rp = zoneCenter + rockOffsets[i];
        float r = rockRadii[i];
        rockFormationColliderIds[i] = cm->addBox(
            rp + Vec3(-r, 0.0f, -r), rp + Vec3(r, r * 2.1f, r));
    }

    // Ferris wheel pedestal collider
    rideColliderId = cm->addBox(
        ferrisCenter + Vec3(-4.0f, 0.0f, -3.5f), ferrisCenter + Vec3(4.0f, 2.2f, 3.5f));

    // Control room walls (10x8x10 centered at (-45, 0, -55), door facing +X at (-40, 0, -55))
    controlRoomWallColliderIds[0] = cm->addBox(
        controlRoomCenter + Vec3(-5.3f, 0.0f, -5.0f), controlRoomCenter + Vec3(-4.7f, 8.0f, -2.6f)); // West-S
    controlRoomWallColliderIds[1] = cm->addBox(
        controlRoomCenter + Vec3(-5.3f, 0.0f,  2.6f), controlRoomCenter + Vec3(-4.7f, 8.0f,  5.0f)); // West-N
    controlRoomWallColliderIds[2] = cm->addBox(
        controlRoomCenter + Vec3(-5.0f, 0.0f, -5.3f), controlRoomCenter + Vec3( 5.0f, 8.0f, -4.7f)); // South
    controlRoomWallColliderIds[3] = cm->addBox(
        controlRoomCenter + Vec3(-5.0f, 0.0f,  4.7f), controlRoomCenter + Vec3( 5.0f, 8.0f,  5.3f)); // North
    controlRoomWallColliderIds[4] = cm->addBox(
        controlRoomCenter + Vec3( 4.7f, 0.0f, -5.0f), controlRoomCenter + Vec3( 5.3f, 8.0f, -1.7f)); // East-S
    controlRoomWallColliderIds[5] = cm->addBox(
        controlRoomCenter + Vec3( 4.7f, 0.0f,  1.7f), controlRoomCenter + Vec3( 5.3f, 8.0f,  5.0f)); // East-N

    // Dynamic control room door collider facing +X toggled via 'E'
    controlRoomDoorColliderId = cm->addBox(
        controlRoomDoorPos + Vec3(-0.5f, 0.0f, -1.7f), controlRoomDoorPos + Vec3(0.5f, 5.2f, 1.7f));

    // Initialize 14 glowing pink/cyan animated jellyfish with independent sine-wave phases
    jellyfish.clear();
    const Vec3 jellyCoords[14] = {
        Vec3(-12.0f,  7.0f,   3.0f),
        Vec3( -5.0f,  9.2f,   8.0f),
        Vec3(  4.0f,  6.8f,   8.0f),
        Vec3( 11.0f,  8.5f,   4.0f),
        Vec3(-15.0f,  8.8f,  -4.0f),
        Vec3( -2.0f, 10.6f,   2.0f),
        Vec3(  8.0f,  7.6f,  11.0f),
        Vec3(-10.0f,  6.9f,  13.0f),
        Vec3(  2.0f, 11.2f,  -1.0f),
        Vec3( -8.0f,  7.4f, -12.0f),
        Vec3(-19.0f,  9.6f,  -9.0f),
        Vec3(-13.0f,  8.0f,  -8.0f),
        Vec3( 16.0f,  7.5f,   6.0f),
        Vec3( -1.0f,  9.0f,  16.0f)
    };
    for (int i = 0; i < 14; ++i) {
        Jellyfish jf;
        jf.basePosition = zoneCenter + jellyCoords[i];
        jf.currentPosition = jf.basePosition;
        jf.bobPhase = i * 0.63f;
        jf.bobSpeed = 1.15f + (i % 5) * 0.30f;
        jf.bobAmplitude = 1.15f + (i % 3) * 0.45f;
        jf.scale = 0.80f + (i % 4) * 0.18f;
        jf.isCyan = (i % 4 == 3); // Mix of glowing pink and rare cyan jellyfish
        jellyfish.push_back(jf);
    }

    jellyfishBuzzSoundId = AudioManager::getInstance()->loadSound("assets/audio/zone3_jellyfish.wav");
    doorSfxSoundId = AudioManager::getInstance()->loadSound("assets/audio/door_open.wav");

    buildParkElements();
    buildControlRoom();
    buildFerrisBase();

    Logger::logInfo("Zone3_JellyfishPark initialized at (-50, 0, -50) with 14 jellyfish & Ferris wheel [GL_LIGHT3]");
}

void ParkZone::buildParkElements() {
    if (parkDisplayList != 0) {
        glDeleteLists(parkDisplayList, 1);
    }

    parkDisplayList = glGenLists(1);
    glNewList(parkDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Sandy stone park trail leading past the rock arch toward control room door
    glColor3f(0.84f, 0.78f, 0.60f);
    for (int i = 0; i < 8; ++i) {
        float px = -30.0f - i * 2.2f;
        float pz = -42.0f - i * 1.4f + 1.2f * std::sin(i * 0.8f);
        PrimitiveDrawer::drawCylinder(Vec3(px, 0.03f, pz), 1.6f, 0.12f, rockTextureId, 14, true);
    }

    // Wooden park signpost
    glColor3f(0.50f, 0.34f, 0.18f);
    PrimitiveDrawer::drawCylinder(Vec3(-33.5f, 0.0f, -43.5f), 0.22f, 4.4f, woodTextureId, 10, true);
    glColor3f(0.86f, 0.72f, 0.42f);
    PrimitiveDrawer::drawCube(Vec3(-33.5f, 3.8f, -43.5f), Vec3(3.4f, 0.85f, 0.22f), woodTextureId, true);
    glColor3f(0.95f, 0.45f, 0.80f);
    PrimitiveDrawer::drawSphere(Vec3(-34.6f, 3.8f, -43.35f), 0.26f, 0, 10, 10, true);

    // 5 multi-lobe rock formations matching AABB colliders
    const Vec3 rockOffsets[5] = {
        Vec3(-14.0f, 0.0f,  10.0f),
        Vec3(-26.0f, 0.0f, -14.0f),
        Vec3( -6.0f, 0.0f,  14.0f),
        Vec3( 14.0f, 0.0f,  12.0f),
        Vec3( -8.0f, 0.0f, -20.0f)
    };
    const float rockRadii[5] = { 3.2f, 3.8f, 2.8f, 3.0f, 3.5f };

    glColor3f(0.46f, 0.50f, 0.56f);
    for (int i = 0; i < 5; ++i) {
        Vec3 rp = zoneCenter + rockOffsets[i];
        float r = rockRadii[i];
        glPushMatrix();
        glTranslatef(rp.x, rp.y + r * 0.7f, rp.z);
        glScalef(1.0f, 1.38f, 0.92f);
        PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, 0.0f), r, rockTextureId, 16, 12, true);
        glPopMatrix();
        PrimitiveDrawer::drawSphere(rp + Vec3(r * 0.65f, r * 0.42f, r * 0.45f), r * 0.55f, rockTextureId, 12, 10, true);
    }

    // Branching coral reefs (pink, orange, violet)
    const Vec3 coralOffsets[8] = {
        Vec3(-10.0f, 0.0f,  6.0f),
        Vec3(  0.0f, 0.0f, 10.0f),
        Vec3(  8.0f, 0.0f,  6.0f),
        Vec3(-12.0f, 0.0f, -14.0f),
        Vec3(  2.0f, 0.0f, 16.0f),
        Vec3( -3.0f, 0.0f,  2.0f),
        Vec3( 18.0f, 0.0f, -4.0f),
        Vec3(-20.0f, 0.0f,  4.0f)
    };
    for (int i = 0; i < 8; ++i) {
        Vec3 cp = zoneCenter + coralOffsets[i];
        if (i % 3 == 0) {
            glColor3f(0.94f, 0.36f, 0.58f); // Pink
        } else if (i % 3 == 1) {
            glColor3f(0.96f, 0.60f, 0.22f); // Orange
        } else {
            glColor3f(0.68f, 0.38f, 0.92f); // Violet
        }
        PrimitiveDrawer::drawCylinder(cp, 0.46f, 4.4f, coralTextureId, 10, true);

        glPushMatrix();
        glTranslatef(cp.x, cp.y + 2.4f, cp.z);
        glRotatef(36.0f, 0.0f, 0.0f, 1.0f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.28f, 2.4f, coralTextureId, 10, true);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(cp.x, cp.y + 2.9f, cp.z);
        glRotatef(-42.0f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.24f, 2.0f, coralTextureId, 10, true);
        glPopMatrix();
    }

    // Sea anemone clusters
    const Vec3 anemonePos[4] = {
        zoneCenter + Vec3( 6.0f, 0.0f,  2.0f),
        zoneCenter + Vec3(-8.0f, 0.0f,  4.0f),
        zoneCenter + Vec3(10.0f, 0.0f, -10.0f),
        zoneCenter + Vec3(-16.0f, 0.0f, -1.0f)
    };
    for (const Vec3& ap : anemonePos) {
        glColor3f(0.68f, 0.24f, 0.72f);
        PrimitiveDrawer::drawCylinder(ap, 1.15f, 0.85f, coralTextureId, 12, true);
        glColor3f(0.98f, 0.56f, 0.88f);
        for (int t = 0; t < 5; ++t) {
            float ang = t * 72.0f;
            glPushMatrix();
            glTranslatef(ap.x, ap.y + 0.8f, ap.z);
            glRotatef(ang, 0.0f, 1.0f, 0.0f);
            glRotatef(26.0f, 0.0f, 0.0f, 1.0f);
            PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.14f, 1.25f, 0, 8, true);
            glPopMatrix();
        }
    }

    glPopAttrib();
    glEndList();
}

void ParkZone::buildFerrisBase() {
    if (ferrisBaseDisplayList != 0) {
        glDeleteLists(ferrisBaseDisplayList, 1);
    }

    ferrisBaseDisplayList = glGenLists(1);
    glNewList(ferrisBaseDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Concrete platform base at ferrisCenter
    glColor3f(0.42f, 0.48f, 0.54f);
    PrimitiveDrawer::drawCylinder(ferrisCenter, 4.6f, 0.8f, rockTextureId, 20, true);
    glColor3f(0.24f, 0.66f, 0.82f);
    PrimitiveDrawer::drawCylinder(ferrisCenter + Vec3(0.0f, 0.8f, 0.0f), 4.0f, 0.25f, metalTextureId, 20, true);

    // Twin A-frame steel support legs holding wheel axle at y = 10.0
    glColor3f(0.84f, 0.86f, 0.90f);
    for (float zSide : { -1.9f, 1.9f }) {
        glPushMatrix();
        glTranslatef(ferrisCenter.x - 3.2f, ferrisCenter.y + 0.8f, ferrisCenter.z + zSide);
        glRotatef(-20.0f, 0.0f, 0.0f, 1.0f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.28f, 9.8f, metalTextureId, 10, true);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(ferrisCenter.x + 3.2f, ferrisCenter.y + 0.8f, ferrisCenter.z + zSide);
        glRotatef(20.0f, 0.0f, 0.0f, 1.0f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.28f, 9.8f, metalTextureId, 10, true);
        glPopMatrix();
    }

    glPopAttrib();
    glEndList();
}

void ParkZone::buildControlRoom() {
    if (controlRoomDisplayList != 0) {
        glDeleteLists(controlRoomDisplayList, 1);
    }

    controlRoomDisplayList = glGenLists(1);
    glNewList(controlRoomDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Floor & roof
    glColor3f(0.32f, 0.42f, 0.50f);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(0.0f, 0.1f, 0.0f), Vec3(10.2f, 0.2f, 10.2f), controlRoomTextureId, true);
    glColor3f(0.26f, 0.38f, 0.48f);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(0.0f, 8.2f, 0.0f), Vec3(10.8f, 0.6f, 10.8f), metalTextureId, true);

    // South & North solid walls
    glColor3f(0.45f, 0.60f, 0.72f);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(0.0f, 4.0f, -5.0f), Vec3(10.4f, 8.0f, 0.5f), controlRoomTextureId, true);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(0.0f, 4.0f,  5.0f), Vec3(10.4f, 8.0f, 0.5f), controlRoomTextureId, true);

    // West wall split around large observation window overlooking the jellyfish field
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(-5.0f, 4.0f, -3.8f), Vec3(0.5f, 8.0f, 2.4f), controlRoomTextureId, true);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(-5.0f, 4.0f,  3.8f), Vec3(0.5f, 8.0f, 2.4f), controlRoomTextureId, true);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(-5.0f, 1.3f,  0.0f), Vec3(0.5f, 2.6f, 5.2f), controlRoomTextureId, true);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(-5.0f, 6.8f,  0.0f), Vec3(0.5f, 2.4f, 5.2f), controlRoomTextureId, true);

    // East wall split around +X doorway
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(5.0f, 4.0f, -3.35f), Vec3(0.5f, 8.0f, 3.3f), controlRoomTextureId, true);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(5.0f, 4.0f,  3.35f), Vec3(0.5f, 8.0f, 3.3f), controlRoomTextureId, true);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(5.0f, 6.6f,  0.0f),  Vec3(0.5f, 2.8f, 3.6f), controlRoomTextureId, true);

    // Research control consoles with indicator panels
    glColor3f(0.22f, 0.28f, 0.34f);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(-2.8f, 1.25f, 0.0f), Vec3(1.6f, 2.2f, 5.0f), metalTextureId, true);
    glColor3f(0.20f, 0.88f, 0.96f);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(-2.55f, 2.7f, -1.2f), Vec3(0.28f, 1.0f, 1.5f), 0, true);
    glColor3f(0.32f, 0.96f, 0.56f);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(-2.55f, 2.7f,  1.2f), Vec3(0.28f, 1.0f, 1.5f), 0, true);
    glColor3f(0.98f, 0.72f, 0.20f);
    PrimitiveDrawer::drawSphere(controlRoomCenter + Vec3(-2.25f, 2.4f, 0.0f), 0.24f, 0, 10, 10, true);

    // Frame for control room mirror on North wall facing -Z
    glColor3f(0.68f, 0.74f, 0.80f);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(0.5f, 4.0f, 4.70f), Vec3(5.0f, 4.0f, 0.14f), metalTextureId, true);

    // Roof sonar/beacon antenna
    glColor3f(0.62f, 0.68f, 0.74f);
    PrimitiveDrawer::drawCylinder(controlRoomCenter + Vec3(0.0f, 8.5f, 0.0f), 0.22f, 3.6f, metalTextureId, 10, true);
    glColor3f(0.28f, 0.90f, 1.0f);
    PrimitiveDrawer::drawSphere(controlRoomCenter + Vec3(0.0f, 12.3f, 0.0f), 0.58f, 0, 12, 10, true);

    glPopAttrib();
    glEndList();
}

void ParkZone::renderSwayingKelp() const {
    glPushAttrib(GL_CURRENT_BIT);
    const Vec3 kelpSpots[6] = {
        zoneCenter + Vec3(-22.0f, 0.0f,  12.0f),
        zoneCenter + Vec3(-18.0f, 0.0f,  16.0f),
        zoneCenter + Vec3( 12.0f, 0.0f,  -4.0f),
        zoneCenter + Vec3( 16.0f, 0.0f,   2.0f),
        zoneCenter + Vec3( -4.0f, 0.0f,  20.0f),
        zoneCenter + Vec3(-24.0f, 0.0f,  -4.0f)
    };

    for (int i = 0; i < 6; ++i) {
        const Vec3& kp = kelpSpots[i];
        float sway = 10.0f * std::sin(animationTime * 1.6f + i * 0.9f);
        glColor3f(0.16f, 0.62f, 0.30f);

        glPushMatrix();
        glTranslatef(kp.x, kp.y, kp.z);
        glRotatef(sway, 0.0f, 0.0f, 1.0f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.18f, 6.2f, 0, 8, true);
        glTranslatef(0.0f, 6.0f, 0.0f);
        glRotatef(sway * 0.8f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.14f, 4.2f, 0, 8, true);
        glPopMatrix();
    }

    glPopAttrib();
}

void ParkZone::renderFerrisWheel() const {
    if (ferrisBaseDisplayList != 0) {
        glCallList(ferrisBaseDisplayList);
    }

    const Vec3 hubPos = ferrisCenter + Vec3(0.0f, 10.0f, 0.0f);
    const float wheelRadius = 6.2f;
    const int numSpokes = 6;
    const Vec3 gondolaColors[6] = {
        Vec3(0.98f, 0.42f, 0.78f),
        Vec3(0.24f, 0.84f, 0.98f),
        Vec3(0.98f, 0.84f, 0.24f),
        Vec3(0.46f, 0.92f, 0.46f),
        Vec3(0.98f, 0.56f, 0.22f),
        Vec3(0.76f, 0.46f, 0.98f)
    };

    glPushAttrib(GL_CURRENT_BIT);
    glPushMatrix();
    glTranslatef(hubPos.x, hubPos.y, hubPos.z);

    // Central axle shaft
    glColor3f(0.82f, 0.84f, 0.88f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -2.1f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.45f, 4.2f, metalTextureId, 12, true);
    glPopMatrix();

    // Rotate wheel around Z axis
    glRotatef(ferrisAngle, 0.0f, 0.0f, 1.0f);

    // Spokes and upright gondolas
    for (int i = 0; i < numSpokes; ++i) {
        float angleDeg = i * (360.0f / numSpokes);
        glPushMatrix();
        glRotatef(angleDeg, 0.0f, 0.0f, 1.0f);

        // Twin spoke struts
        glColor3f(0.92f, 0.94f, 0.98f);
        PrimitiveDrawer::drawCube(Vec3(wheelRadius * 0.5f, 0.0f, -1.2f), Vec3(wheelRadius, 0.20f, 0.20f), metalTextureId, true);
        PrimitiveDrawer::drawCube(Vec3(wheelRadius * 0.5f, 0.0f,  1.2f), Vec3(wheelRadius, 0.20f, 0.20f), metalTextureId, true);

        // Rim connector bar
        glPushMatrix();
        glTranslatef(wheelRadius, 0.0f, 0.0f);
        // Counter-rotate gondola so passengers stay upright!
        glRotatef(-(ferrisAngle + angleDeg), 0.0f, 0.0f, 1.0f);
        const Vec3& gc = gondolaColors[i % 6];
        glColor3f(gc.x, gc.y, gc.z);
        PrimitiveDrawer::drawCube(Vec3(0.0f, -0.7f, 0.0f), Vec3(1.5f, 1.3f, 2.0f), 0, true);
        glColor3f(0.92f, 0.92f, 0.95f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 0.0f), Vec3(0.20f, 0.45f, 2.2f), metalTextureId, true);
        glPopMatrix();

        glPopMatrix();
    }

    glPopMatrix();
    glPopAttrib();
}

void ParkZone::updateJellyfish(float deltaTime) {
    animationTime += deltaTime;
    for (auto& jf : jellyfish) {
        jf.currentPosition.x = jf.basePosition.x + 0.7f * std::sin(jf.bobPhase + animationTime * 0.55f);
        jf.currentPosition.y = jf.basePosition.y + jf.bobAmplitude * std::sin(jf.bobPhase + animationTime * jf.bobSpeed);
        jf.currentPosition.z = jf.basePosition.z + 0.7f * std::cos(jf.bobPhase + animationTime * 0.45f);
    }
}

bool ParkZone::playerNearControlRoomDoor(const Camera& camera) const {
    return Math::distance(camera.getPosition(), controlRoomDoorPos + Vec3(0.0f, 2.5f, 0.0f)) <= Config::INTERACT_RANGE;
}

void ParkZone::update(float deltaTime) {
    updateJellyfish(deltaTime);

    // Smooth underwater Ferris wheel rotation
    ferrisAngle += 22.0f * deltaTime;
    if (ferrisAngle >= 360.0f) {
        ferrisAngle -= 360.0f;
    }

    float targetAngle = controlRoomDoorOpen ? 95.0f : 0.0f;
    controlRoomDoorAngle += (targetAngle - controlRoomDoorAngle) * Math::clamp(deltaTime * 6.0f, 0.0f, 1.0f);

    // Automatic proximity-based jellyfish buzz loop (independent `zone_loop` channel)
    if (cameraPtr && jellyfishBuzzSoundId >= 0) {
        float dist = Math::distance(cameraPtr->getPosition(), zoneCenter + Vec3(0.0f, 6.0f, 0.0f));
        if (dist < 38.0f) {
            float vol = Math::clamp(1.0f - (dist / 38.0f), 0.10f, 0.85f);
            if (!buzzPlaying) {
                AudioManager::getInstance()->playZoneLoop(jellyfishBuzzSoundId, vol);
                buzzPlaying = true;
            } else {
                AudioManager::getInstance()->setSoundVolume(jellyfishBuzzSoundId, vol);
            }
        } else if (buzzPlaying && dist > 42.0f) {
            AudioManager::getInstance()->stopSound(jellyfishBuzzSoundId);
            buzzPlaying = false;
        }
    }
}

void ParkZone::renderOpaque() {
    if (parkDisplayList != 0) glCallList(parkDisplayList);
    if (controlRoomDisplayList != 0) glCallList(controlRoomDisplayList);

    renderSwayingKelp();
    renderFerrisWheel();

    // [EXTERNAL MODEL SLOT: Z3_CORAL_PROP]
    // ObjModelLoader::renderModel(coralPropObjId, zoneCenter + Vec3(5.0f, 0.0f, 14.0f), 1.0f, 0.0f, coralTextureId);
    // [EXTERNAL MODEL SLOT: Z3_FISH_PROP]
    // ObjModelLoader::renderModel(fishPropObjId, zoneCenter + Vec3(0.0f, 6.0f, 5.0f), 1.0f, animationTime * 35.0f, 0);

    // Animated control room door facing +X
    glPushAttrib(GL_CURRENT_BIT);
    glPushMatrix();
    glTranslatef(controlRoomDoorPos.x, controlRoomDoorPos.y, controlRoomDoorPos.z - 1.65f);
    glRotatef(controlRoomDoorAngle, 0.0f, 1.0f, 0.0f);
    glColor3f(0.28f, 0.54f, 0.70f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 2.6f, 1.65f), Vec3(0.32f, 5.1f, 3.3f), metalTextureId, true);
    glColor3f(0.96f, 0.86f, 0.24f);
    PrimitiveDrawer::drawSphere(Vec3(0.22f, 2.5f, 2.8f), 0.22f, 0, 10, 10, true);
    glPopMatrix();
    glPopAttrib();
}

void ParkZone::renderMirrors() {
    // Control room planar mirror mounted on North wall facing -Z
    Vec3 mirrorPos = controlRoomCenter + Vec3(0.5f, 4.0f, 4.62f);
    Vec3 mirrorNormal(0.0f, 0.0f, -1.0f);

    PrimitiveDrawer::drawPlanarMirror(mirrorPos, mirrorNormal, 4.6f, 3.6f, [this]() {
        if (controlRoomDisplayList != 0) {
            glCallList(controlRoomDisplayList);
        }
    });
}

void ParkZone::renderTransparent() {
    glPushAttrib(GL_CURRENT_BIT);

    // Control room observation window overlooking jellyfish field
    glColor4f(0.45f, 0.85f, 0.98f, 0.34f);
    PrimitiveDrawer::drawCube(controlRoomCenter + Vec3(-5.0f, 4.1f, 0.0f), Vec3(0.16f, 3.0f, 5.0f), 0, true);

    // 14 animated glowing pink/cyan translucent jellyfish
    for (const auto& jf : jellyfish) {
        if (jf.isCyan) {
            glColor4f(0.22f, 0.86f, 1.00f, 0.70f);
        } else {
            glColor4f(0.98f, 0.44f, 0.84f, 0.66f);
        }

        // Translucent bell dome
        glPushMatrix();
        glTranslatef(jf.currentPosition.x, jf.currentPosition.y, jf.currentPosition.z);
        glScalef(jf.scale, jf.scale * 0.72f, jf.scale);
        PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, 0.0f), 1.15f, jellyfishTextureId, 16, 12, true);
        glPopMatrix();

        // Trailing swaying tentacles
        if (jf.isCyan) {
            glColor4f(0.35f, 0.92f, 1.00f, 0.50f);
        } else {
            glColor4f(0.98f, 0.58f, 0.88f, 0.48f);
        }
        float sway = 0.24f * std::sin(jf.bobPhase + animationTime * 3.2f);
        const Vec3 tentacleOffsets[4] = {
            Vec3(-0.45f, -2.4f, -0.35f),
            Vec3( 0.45f, -2.4f, -0.35f),
            Vec3(-0.35f, -2.4f,  0.40f),
            Vec3( 0.35f, -2.4f,  0.40f)
        };
        for (int t = 0; t < 4; ++t) {
            glPushMatrix();
            glTranslatef(jf.currentPosition.x + tentacleOffsets[t].x * jf.scale,
                         jf.currentPosition.y + tentacleOffsets[t].y * jf.scale,
                         jf.currentPosition.z + tentacleOffsets[t].z * jf.scale);
            glRotatef(sway * 38.0f * (t % 2 == 0 ? 1.0f : -1.0f), 1.0f, 0.0f, 0.0f);
            PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.11f * jf.scale, 2.2f * jf.scale, 0, 8, true);
            glPopMatrix();
        }
    }

    glPopAttrib();
}

void ParkZone::handleInput(const Camera& camera) {
    if (playerNearControlRoomDoor(camera)) {
        controlRoomDoorOpen = !controlRoomDoorOpen;
        CollisionManager::getInstance()->setBoxActive(controlRoomDoorColliderId, !controlRoomDoorOpen);
        Logger::logInfo(std::string("Zone3_JellyfishPark control room door ") +
                        (controlRoomDoorOpen ? "OPENED" : "CLOSED"));

        if (doorSfxSoundId >= 0) {
            AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
        }
    }
}

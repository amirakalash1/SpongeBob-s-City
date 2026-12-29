#include "HousesZone.h"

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

HousesZone::HousesZone()
    : doorColliderId(-1),
      doorOpen(false),
      doorAngle(0.0f),
      lampOn(true),
      curtainsOpen(false),
      curtainSlide(0.0f),
      pineappleTextureId(0),
      interiorWallTextureId(0),
      furnitureTextureId(0),
      leafTextureId(0),
      rockTextureId(0),
      metalTextureId(0),
      interiorAmbientSoundId(-1),
      doorSfxSoundId(-1),
      insideAudioPlaying(false),
      exteriorDisplayList(0),
      interiorDisplayList(0),
      neighborsDisplayList(0),
      zoneCenter(Config::ZONE1_CENTER),
      doorPosition(Config::ZONE1_CENTER.x, 0.0f, Config::ZONE1_CENTER.z + 8.0f),
      lampPosition(Config::ZONE1_CENTER.x + 1.8f, 1.8f, Config::ZONE1_CENTER.z - 5.6f),
      curtainPosition(Config::ZONE1_CENTER.x - 7.3f, 5.2f, Config::ZONE1_CENTER.z + 3.2f) {
    for (int i = 0; i < 5; ++i) exteriorWallColliderIds[i] = -1;
    for (int i = 0; i < 2; ++i) {
        dividerWallColliderIds[i] = -1;
        neighborColliderIds[i] = -1;
    }
}

HousesZone::~HousesZone() {
    if (exteriorDisplayList != 0) {
        glDeleteLists(exteriorDisplayList, 1);
        exteriorDisplayList = 0;
    }
    if (interiorDisplayList != 0) {
        glDeleteLists(interiorDisplayList, 1);
        interiorDisplayList = 0;
    }
    if (neighborsDisplayList != 0) {
        glDeleteLists(neighborsDisplayList, 1);
        neighborsDisplayList = 0;
    }
}

void HousesZone::init() {
    TextureManager* tm = TextureManager::getInstance();

    // Primary stb_image loading with automatic themed procedural fallback
    pineappleTextureId = tm->loadTexture("assets/textures/pineapple.png");
    interiorWallTextureId = tm->loadTexture("assets/textures/interior_wall.png");
    furnitureTextureId = tm->loadTexture("assets/textures/wood.png");
    rockTextureId = tm->loadTexture("assets/textures/rock.png");
    metalTextureId = tm->loadTexture("assets/textures/metal.png");
    leafTextureId = tm->createSolidColorTexture("z1_leaf_green", 38, 158, 54, 255);

    // [EXTERNAL MODEL SLOT: Z1_ARMCHAIR_PROP]
    // armchairObjId = ObjModelLoader::loadModel("assets/models/armchair.obj", 0.8f);
    // [EXTERNAL MODEL SLOT: Z1_LAMP_PROP]
    // lampObjId = ObjModelLoader::loadModel("assets/models/lamp.obj", 0.6f);

    // Exclusive GL_LIGHT1 for Zone1_Houses warm yellow-orange interior glow
    LightingManager* lm = LightingManager::getInstance();
    lm->registerZoneLight("Zone1_Houses", GL_LIGHT1);
    lm->setLightPosition("Zone1_Houses", Vec4(zoneCenter.x, 9.2f, zoneCenter.z + 0.5f, 1.0f));
    lm->setLightColor("Zone1_Houses",
                      Vec4(0.28f, 0.18f, 0.07f, 1.0f),
                      Vec4(0.98f, 0.72f, 0.28f, 1.0f),
                      Vec4(0.85f, 0.68f, 0.36f, 1.0f));
    lm->enableLight("Zone1_Houses", true);

    // Register exterior & interior collision boxes
    CollisionManager* cm = CollisionManager::getInstance();
    exteriorWallColliderIds[0] = cm->addBox(
        zoneCenter + Vec3(-8.2f, 0.0f, -8.2f), zoneCenter + Vec3(-7.4f, 12.0f, 8.2f)); // West
    exteriorWallColliderIds[1] = cm->addBox(
        zoneCenter + Vec3( 7.4f, 0.0f, -8.2f), zoneCenter + Vec3( 8.2f, 12.0f, 8.2f)); // East
    exteriorWallColliderIds[2] = cm->addBox(
        zoneCenter + Vec3(-8.2f, 0.0f, -8.2f), zoneCenter + Vec3( 8.2f, 12.0f, -7.4f)); // Back
    exteriorWallColliderIds[3] = cm->addBox(
        zoneCenter + Vec3(-8.2f, 0.0f,  7.4f), zoneCenter + Vec3(-1.9f, 12.0f, 8.2f)); // Front-L
    exteriorWallColliderIds[4] = cm->addBox(
        zoneCenter + Vec3( 1.9f, 0.0f,  7.4f), zoneCenter + Vec3( 8.2f, 12.0f, 8.2f)); // Front-R

    // Interior divider wall between living room (+Z) and bedroom (-Z) with central hallway opening
    dividerWallColliderIds[0] = cm->addBox(
        zoneCenter + Vec3(-7.5f, 0.0f, -0.8f), zoneCenter + Vec3(-2.1f, 9.5f, -0.2f));
    dividerWallColliderIds[1] = cm->addBox(
        zoneCenter + Vec3( 2.1f, 0.0f, -0.8f), zoneCenter + Vec3( 7.5f, 9.5f, -0.2f));

    // Dynamic front vault door collider toggled via 'E'
    doorColliderId = cm->addBox(
        doorPosition + Vec3(-1.9f, 0.0f, -0.55f), doorPosition + Vec3(1.9f, 5.6f, 0.55f));

    // Decorative neighbor colliders strictly within Zone 1 quadrant X in [-100,0], Z in [0,100]
    neighborColliderIds[0] = cm->addBox(
        Vec3(-81.5f, 0.0f, 44.5f), Vec3(-70.5f, 7.0f, 55.5f)); // Patrick's Rock
    neighborColliderIds[1] = cm->addBox(
        Vec3(-28.5f, 0.0f, 45.0f), Vec3(-19.5f, 20.0f, 55.0f)); // Squidward's Head

    interiorAmbientSoundId = AudioManager::getInstance()->loadSound("assets/audio/zone1_interior.wav");
    doorSfxSoundId = AudioManager::getInstance()->loadSound("assets/audio/door_open.wav");

    buildExterior();
    buildInterior();
    buildNeighbors();

    Logger::logInfo("Zone1_Houses (Pineapple + Patrick's Rock + Squidward's Head) initialized at (-50, 0, 50) [GL_LIGHT1]");
}

void HousesZone::buildExterior() {
    if (exteriorDisplayList != 0) {
        glDeleteLists(exteriorDisplayList, 1);
    }

    exteriorDisplayList = glGenLists(1);
    glNewList(exteriorDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Winding stepping-stone pathway leading from road to vault door
    glColor3f(0.68f, 0.70f, 0.74f);
    for (int i = 0; i < 6; ++i) {
        float xShift = 0.45f * std::sin(i * 1.1f);
        float zOff = 9.4f + i * 2.1f;
        PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(xShift, 0.02f, zOff), 1.45f, 0.16f, rockTextureId, 16, true);
    }

    // Little coral garden flowerbeds flanking doorway
    glColor3f(0.20f, 0.65f, 0.28f);
    PrimitiveDrawer::drawSphere(zoneCenter + Vec3(-4.5f, 0.6f, 9.2f), 0.9f, leafTextureId, 12, 10, true);
    PrimitiveDrawer::drawSphere(zoneCenter + Vec3( 4.5f, 0.6f, 9.2f), 0.9f, leafTextureId, 12, 10, true);
    glColor3f(0.96f, 0.42f, 0.62f);
    PrimitiveDrawer::drawSphere(zoneCenter + Vec3(-4.5f, 1.35f, 9.2f), 0.42f, 0, 10, 10, true);
    glColor3f(0.98f, 0.84f, 0.24f);
    PrimitiveDrawer::drawSphere(zoneCenter + Vec3( 4.5f, 1.35f, 9.2f), 0.42f, 0, 10, 10, true);

    // Pineapple rounded exterior corner pilasters & ribbed curved silhouette
    glColor3f(0.96f, 0.60f, 0.14f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-7.6f, 0.0f,  7.6f), 1.05f, 12.2f, pineappleTextureId, 16, true);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3( 7.6f, 0.0f,  7.6f), 1.05f, 12.2f, pineappleTextureId, 16, true);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-7.6f, 0.0f, -7.6f), 1.05f, 12.2f, pineappleTextureId, 16, true);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3( 7.6f, 0.0f, -7.6f), 1.05f, 12.2f, pineappleTextureId, 16, true);

    // Subtle vertical orange pineapple ribbing ridges on exterior walls (clear of window openings)
    glColor3f(0.88f, 0.48f, 0.10f);
    for (float off : { -5.0f, -1.5f, 0.9f, 5.8f }) {
        PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-8.15f, 0.0f, off), 0.35f, 11.8f, pineappleTextureId, 10, true);
        PrimitiveDrawer::drawCylinder(zoneCenter + Vec3( 8.15f, 0.0f, off), 0.35f, 11.8f, pineappleTextureId, 10, true);
        PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(off, 0.0f, -8.15f), 0.35f, 11.8f, pineappleTextureId, 10, true);
    }

    // Pineapple mid-upper curved shoulder band + sculpted dome crown
    glColor3f(0.96f, 0.62f, 0.16f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(0.0f, 11.4f, 0.0f), 8.6f, 2.5f, pineappleTextureId, 24, true);
    glPushMatrix();
    glTranslatef(zoneCenter.x, zoneCenter.y + 13.9f, zoneCenter.z);
    glScalef(1.06f, 0.80f, 1.06f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, 0.0f), 8.0f, pineappleTextureId, 24, 16, true);
    glPopMatrix();

    // Lush two-tier leafy green crown of angled blades/cones
    glColor3f(0.18f, 0.68f, 0.24f);
    PrimitiveDrawer::drawCone(zoneCenter + Vec3(0.0f, 19.6f, 0.0f), 2.5f, 7.6f, leafTextureId, 16, true);
    // Upper inner tier (6 fronds)
    for (int i = 0; i < 6; ++i) {
        float angle = i * 60.0f;
        glPushMatrix();
        glTranslatef(zoneCenter.x, zoneCenter.y + 19.2f, zoneCenter.z);
        glRotatef(angle, 0.0f, 1.0f, 0.0f);
        glRotatef(28.0f, 0.0f, 0.0f, 1.0f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 1.55f, 6.8f, leafTextureId, 12, true);
        glPopMatrix();
    }
    // Lower outer tier (8 fronds)
    glColor3f(0.14f, 0.56f, 0.20f);
    for (int i = 0; i < 8; ++i) {
        float angle = i * 45.0f + 22.5f;
        glPushMatrix();
        glTranslatef(zoneCenter.x, zoneCenter.y + 18.6f, zoneCenter.z);
        glRotatef(angle, 0.0f, 1.0f, 0.0f);
        glRotatef(52.0f, 0.0f, 0.0f, 1.0f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 1.65f, 6.2f, leafTextureId, 12, true);
        glPopMatrix();
    }

    // Iconic nautical metal chimney pipe with bent elbow
    glColor3f(0.42f, 0.52f, 0.62f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(8.8f, 6.5f, -2.5f), 0.72f, 7.0f, metalTextureId, 16, true);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(8.8f, 13.5f, -2.5f), 0.92f, 0.45f, metalTextureId, 16, true);
    glPushMatrix();
    glTranslatef(zoneCenter.x + 8.0f, zoneCenter.y + 7.2f, zoneCenter.z - 2.5f);
    glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.62f, 1.2f, metalTextureId, 12, true);
    glPopMatrix();

    // Hollow steel porthole window frames (open centers so glass is truly see-through!)
    glColor3f(0.32f, 0.46f, 0.60f);
    // West window frame around (zoneCenter.x - 7.8, 5.8, zoneCenter.z + 3.2), opening y in [4.5, 7.1], z in [1.9, 4.5]
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 7.22f, 3.2f), Vec3(0.95f, 0.28f, 3.15f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 4.38f, 3.2f), Vec3(0.95f, 0.28f, 3.15f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 5.80f, 1.76f), Vec3(0.95f, 2.60f, 0.28f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 5.80f, 4.64f), Vec3(0.95f, 2.60f, 0.28f), metalTextureId, true);
    // East window frame around (zoneCenter.x + 7.8, 5.8, zoneCenter.z + 3.2), opening y in [4.5, 7.1], z in [1.9, 4.5]
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 7.22f, 3.2f), Vec3(0.95f, 0.28f, 3.15f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 4.38f, 3.2f), Vec3(0.95f, 0.28f, 3.15f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 5.80f, 1.76f), Vec3(0.95f, 2.60f, 0.28f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 5.80f, 4.64f), Vec3(0.95f, 2.60f, 0.28f), metalTextureId, true);
    // Upper front bedroom window frame around (zoneCenter.x, 9.1, zoneCenter.z + 7.8), opening x in [-1.4, 1.4], y in [7.8, 10.4]
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 0.0f, 10.54f, 7.8f), Vec3(3.35f, 0.28f, 0.95f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 0.0f,  7.66f, 7.8f), Vec3(3.35f, 0.28f, 0.95f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-1.54f, 9.10f, 7.8f), Vec3(0.28f, 2.60f, 0.95f), metalTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 1.54f, 9.10f, 7.8f), Vec3(0.28f, 2.60f, 0.95f), metalTextureId, true);

    // Heavy nautical steel front vault doorway frame
    glColor3f(0.28f, 0.44f, 0.62f);
    PrimitiveDrawer::drawCube(doorPosition + Vec3(-2.05f, 2.85f, 0.0f), Vec3(0.65f, 5.7f, 1.0f), metalTextureId, true);
    PrimitiveDrawer::drawCube(doorPosition + Vec3( 2.05f, 2.85f, 0.0f), Vec3(0.65f, 5.7f, 1.0f), metalTextureId, true);
    PrimitiveDrawer::drawCube(doorPosition + Vec3( 0.0f, 5.75f, 0.0f), Vec3(4.8f, 0.72f, 1.0f), metalTextureId, true);
    // Decorative steel door arch cap
    PrimitiveDrawer::drawCylinder(doorPosition + Vec3(0.0f, 6.0f, -0.1f), 2.15f, 0.5f, metalTextureId, 16, true);

    glPopAttrib();
    glEndList();
}

void HousesZone::buildInterior() {
    if (interiorDisplayList != 0) {
        glDeleteLists(interiorDisplayList, 1);
    }

    interiorDisplayList = glGenLists(1);
    glNewList(interiorDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Interior floor
    glColor3f(0.76f, 0.68f, 0.50f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(0.0f, 0.05f, 0.0f), Vec3(15.6f, 0.12f, 15.6f), furnitureTextureId, true);

    // Outer walls (orange shell thickness) with REAL window cutouts for see-through portholes!
    glColor3f(0.95f, 0.60f, 0.15f);
    // West wall split around window opening (y in [4.5, 7.1], z in [1.9, 4.5])
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 5.8f, -3.0f), Vec3(0.6f, 11.6f, 9.8f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 5.8f,  6.2f), Vec3(0.6f, 11.6f, 3.4f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 2.25f, 3.2f), Vec3(0.6f, 4.5f,  2.6f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 9.35f, 3.2f), Vec3(0.6f, 4.5f,  2.6f), pineappleTextureId, true);
    // East wall split around window opening (y in [4.5, 7.1], z in [1.9, 4.5])
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 5.8f, -3.0f), Vec3(0.6f, 11.6f, 9.8f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 5.8f,  6.2f), Vec3(0.6f, 11.6f, 3.4f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 2.25f, 3.2f), Vec3(0.6f, 4.5f,  2.6f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 9.35f, 3.2f), Vec3(0.6f, 4.5f,  2.6f), pineappleTextureId, true);
    // Back wall
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 0.0f, 5.8f, -7.8f), Vec3(16.0f, 11.6f, 0.6f), pineappleTextureId, true);
    // Front wall split around vault doorway AND upper bedroom window (x in [-1.4, 1.4], y in [7.8, 10.4])
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.9f, 5.8f,  7.8f), Vec3(6.2f, 11.6f, 0.6f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 4.9f, 5.8f,  7.8f), Vec3(6.2f, 11.6f, 0.6f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 0.0f, 6.9f,  7.8f), Vec3(4.0f, 1.8f,  0.6f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 0.0f, 11.0f, 7.8f), Vec3(4.0f, 1.2f,  0.6f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-1.7f, 9.1f,  7.8f), Vec3(0.6f, 2.6f,  0.6f), pineappleTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 1.7f, 9.1f,  7.8f), Vec3(0.6f, 2.6f,  0.6f), pineappleTextureId, true);

    // Interior wall liners (cozy blue-teal wallpaper inside), split around window cutouts
    glColor3f(0.68f, 0.84f, 0.90f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.42f, 5.8f, -2.75f), Vec3(0.12f, 11.2f, 9.3f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.42f, 5.8f,  5.95f), Vec3(0.12f, 11.2f, 2.9f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.42f, 2.25f, 3.2f),  Vec3(0.12f, 4.5f,  2.6f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.42f, 9.25f, 3.2f),  Vec3(0.12f, 4.3f,  2.6f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.42f, 5.8f, -2.75f), Vec3(0.12f, 11.2f, 9.3f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.42f, 5.8f,  5.95f), Vec3(0.12f, 11.2f, 2.9f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.42f, 2.25f, 3.2f),  Vec3(0.12f, 4.5f,  2.6f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.42f, 9.25f, 3.2f),  Vec3(0.12f, 4.3f,  2.6f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 0.0f, 5.8f, -7.42f), Vec3(14.8f, 11.2f, 0.12f), interiorWallTextureId, true);

    // Ceiling slab
    glColor3f(0.70f, 0.80f, 0.86f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(0.0f, 11.4f, 0.0f), Vec3(15.4f, 0.3f, 15.4f), interiorWallTextureId, true);

    // Room divider wall separating Living Room (+Z) and Bedroom (-Z) with central hallway archway
    glColor3f(0.60f, 0.78f, 0.86f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.8f, 4.8f, -0.5f), Vec3(5.4f, 9.6f, 0.45f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 4.8f, 4.8f, -0.5f), Vec3(5.4f, 9.6f, 0.45f), interiorWallTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 0.0f, 8.2f, -0.5f), Vec3(4.2f, 2.8f, 0.45f), interiorWallTextureId, true);
    // Bamboo archway trim
    glColor3f(0.72f, 0.56f, 0.28f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-2.1f, 0.0f, -0.5f), 0.24f, 6.8f, furnitureTextureId, 10, true);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3( 2.1f, 0.0f, -0.5f), 0.24f, 6.8f, furnitureTextureId, 10, true);

    // === ROOM 1: LIVING ROOM (+Z half) ===
    // Circular woven rug
    glColor3f(0.84f, 0.28f, 0.28f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(0.0f, 0.12f, 4.0f), 3.2f, 0.06f, 0, 24, true);
    glColor3f(0.95f, 0.82f, 0.34f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(0.0f, 0.14f, 4.0f), 2.1f, 0.06f, 0, 24, true);

    // Bamboo-style sofa + armchair (manual OpenGL)
    glColor3f(0.84f, 0.34f, 0.26f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.4f, 0.85f, 3.6f), Vec3(3.8f, 1.15f, 1.75f), furnitureTextureId, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.4f, 1.85f, 2.9f), Vec3(3.8f, 1.15f, 0.45f), furnitureTextureId, true);
    glColor3f(0.94f, 0.78f, 0.22f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-6.1f, 1.35f, 3.6f), Vec3(0.45f, 0.75f, 1.75f), 0, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-2.7f, 1.35f, 3.6f), Vec3(0.45f, 0.75f, 1.75f), 0, true);

    // Iconic red armchair near window
    glColor3f(0.88f, 0.24f, 0.20f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.4f, 0.75f, 6.2f), Vec3(1.5f, 0.9f, 1.4f), 0, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.4f, 1.55f, 6.8f), Vec3(1.5f, 1.1f, 0.35f), 0, true);

    // Diving-helmet coffee table
    glColor3f(0.76f, 0.62f, 0.28f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-0.2f, 0.15f, 4.0f), 0.72f, 0.85f, metalTextureId, 16, true);
    PrimitiveDrawer::drawSphere(zoneCenter + Vec3(-0.2f, 1.0f, 4.0f), 0.68f, metalTextureId, 16, 12, true);
    glColor3f(0.55f, 0.38f, 0.22f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-0.2f, 1.25f, 4.0f), 1.35f, 0.16f, furnitureTextureId, 16, true);

    // Retro TV set with glowing screen + antennas
    glColor3f(0.28f, 0.32f, 0.38f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(5.6f, 1.5f, 3.8f), Vec3(1.6f, 1.7f, 2.3f), metalTextureId, true);
    glColor3f(0.32f, 0.88f, 0.96f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(4.75f, 1.55f, 3.8f), Vec3(0.14f, 1.15f, 1.75f), 0, true);
    glColor3f(0.75f, 0.78f, 0.82f);
    glPushMatrix();
    glTranslatef(zoneCenter.x + 5.6f, zoneCenter.y + 2.35f, zoneCenter.z + 3.4f);
    glRotatef(25.0f, 1.0f, 0.0f, 0.0f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.06f, 1.4f, 0, 8, true);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(zoneCenter.x + 5.6f, zoneCenter.y + 2.35f, zoneCenter.z + 4.2f);
    glRotatef(-25.0f, 1.0f, 0.0f, 0.0f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.06f, 1.4f, 0, 8, true);
    glPopMatrix();

    // Living room ceiling lantern
    glColor3f(0.96f, 0.82f, 0.28f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(0.0f, 9.6f, 3.5f), 0.72f, 1.8f, 0, 12, true);

    // === ROOM 2: BEDROOM (-Z half) ===
    // Iconic diving-board bed + headboard + blanket + pillow
    glColor3f(0.20f, 0.46f, 0.78f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.0f, 0.90f, -4.6f), Vec3(3.6f, 1.1f, 4.4f), 0, true);
    glColor3f(0.82f, 0.24f, 0.48f); // Blanket
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.0f, 1.50f, -3.9f), Vec3(3.4f, 0.25f, 2.8f), 0, true);
    glColor3f(0.96f, 0.94f, 0.88f); // Pillow
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.0f, 1.68f, -5.9f), Vec3(2.8f, 0.45f, 1.1f), 0, true);
    glColor3f(0.55f, 0.36f, 0.20f); // Headboard
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.0f, 2.0f, -6.9f), Vec3(3.8f, 2.6f, 0.35f), furnitureTextureId, true);

    // Bedside nightstand (interactive lamp rendered dynamically in renderOpaque)
    glColor3f(0.62f, 0.42f, 0.24f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-1.3f, 0.8f, -5.6f), Vec3(1.2f, 1.4f, 1.2f), furnitureTextureId, true);

    // Bedroom wall painting frame
    glColor3f(0.58f, 0.38f, 0.20f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.0f, 5.2f, -7.28f), Vec3(3.4f, 2.6f, 0.16f), 0, true);
    glColor3f(0.32f, 0.78f, 0.90f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-4.0f, 5.2f, -7.20f), Vec3(2.8f, 2.0f, 0.08f), 0, true);

    // Mirror outer wooden frame on bedroom east/back wall facing +Z
    glColor3f(0.72f, 0.76f, 0.82f);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(4.2f, 4.0f, -7.30f), Vec3(4.6f, 5.2f, 0.14f), metalTextureId, true);

    // Gary's little snail dish
    glColor3f(0.24f, 0.68f, 0.92f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(2.4f, 0.12f, -3.5f), 0.75f, 0.35f, 0, 14, true);

    glPopAttrib();
    glEndList();
}

void HousesZone::buildNeighbors() {
    if (neighborsDisplayList != 0) {
        glDeleteLists(neighborsDisplayList, 1);
    }

    neighborsDisplayList = glGenLists(1);
    glNewList(neighborsDisplayList, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // === PATRICK'S ROCK (west of Pineapple, centered at (-76, 0, 50)) ===
    const Vec3 patPos(-76.0f, 0.0f, 50.0f);
    glColor3f(0.46f, 0.28f, 0.22f);
    glPushMatrix();
    glTranslatef(patPos.x, patPos.y, patPos.z);
    glScalef(1.0f, 0.92f, 1.0f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, 0.0f), 6.2f, rockTextureId, 20, 14, true);
    glPopMatrix();
    // Bamboo weather vane antenna on top
    glColor3f(0.78f, 0.66f, 0.32f);
    PrimitiveDrawer::drawCylinder(patPos + Vec3(0.0f, 5.5f, 0.0f), 0.16f, 3.2f, furnitureTextureId, 8, true);
    PrimitiveDrawer::drawCube(patPos + Vec3(0.0f, 8.4f, 0.0f), Vec3(2.2f, 0.18f, 0.18f), 0, true);
    // Stone path to Patrick's rock
    glColor3f(0.62f, 0.60f, 0.58f);
    PrimitiveDrawer::drawCylinder(patPos + Vec3(0.0f, 0.02f, 7.2f), 1.3f, 0.15f, rockTextureId, 12, true);
    PrimitiveDrawer::drawCylinder(patPos + Vec3(0.0f, 0.02f, 9.6f), 1.1f, 0.15f, rockTextureId, 12, true);

    // === SQUIDWARD'S EASTER ISLAND HEAD (east of Pineapple, centered at (-24, 0, 50)) ===
    const Vec3 squidPos(-24.0f, 0.0f, 50.0f);
    glColor3f(0.28f, 0.38f, 0.48f);
    // Tall stone Moai head body
    PrimitiveDrawer::drawCube(squidPos + Vec3(0.0f, 9.5f, 0.0f), Vec3(8.2f, 19.0f, 8.0f), rockTextureId, true);
    // Protruding heavy brow ridge
    PrimitiveDrawer::drawCube(squidPos + Vec3(0.0f, 13.8f, 4.3f), Vec3(8.4f, 1.8f, 1.2f), rockTextureId, true);
    // Iconic long vertical nose
    PrimitiveDrawer::drawCube(squidPos + Vec3(0.0f, 9.2f, 4.8f), Vec3(2.2f, 7.6f, 2.2f), rockTextureId, true);
    // Side stone ears
    PrimitiveDrawer::drawCube(squidPos + Vec3(-4.6f, 9.8f, 0.0f), Vec3(1.2f, 7.2f, 2.8f), rockTextureId, true);
    PrimitiveDrawer::drawCube(squidPos + Vec3( 4.6f, 9.8f, 0.0f), Vec3(1.2f, 7.2f, 2.8f), rockTextureId, true);
    // Recessed eyes (warm glowing window panes inside)
    glColor3f(0.95f, 0.85f, 0.40f);
    PrimitiveDrawer::drawCylinder(squidPos + Vec3(-2.3f, 12.0f, 4.05f), 0.9f, 0.25f, 0, 12, true);
    PrimitiveDrawer::drawCylinder(squidPos + Vec3( 2.3f, 12.0f, 4.05f), 0.9f, 0.25f, 0, 12, true);
    // Arched wooden front door
    glColor3f(0.46f, 0.28f, 0.14f);
    PrimitiveDrawer::drawCube(squidPos + Vec3(0.0f, 2.6f, 4.08f), Vec3(2.8f, 5.2f, 0.25f), furnitureTextureId, true);

    glPopAttrib();
    glEndList();
}

bool HousesZone::playerNearDoor(const Camera& camera) const {
    return Math::distance(camera.getPosition(), doorPosition + Vec3(0.0f, 2.5f, 0.0f)) <= Config::INTERACT_RANGE;
}

bool HousesZone::playerNearLamp(const Camera& camera) const {
    return Math::distance(camera.getPosition(), lampPosition) <= 5.5f;
}

bool HousesZone::playerNearCurtains(const Camera& camera) const {
    return Math::distance(camera.getPosition(), curtainPosition) <= 5.5f;
}

bool HousesZone::playerInsideHouse(const Camera& camera) const {
    Vec3 p = camera.getPosition();
    return (p.x > zoneCenter.x - 7.4f && p.x < zoneCenter.x + 7.4f &&
            p.z > zoneCenter.z - 7.4f && p.z < zoneCenter.z + 7.4f &&
            p.y >= 0.0f && p.y <= 11.5f);
}

void HousesZone::update(float deltaTime) {
    // Animate swinging steel door
    float targetAngle = doorOpen ? 98.0f : 0.0f;
    doorAngle += (targetAngle - doorAngle) * Math::clamp(deltaTime * 6.0f, 0.0f, 1.0f);

    // Animate sliding living room curtains
    float targetSlide = curtainsOpen ? 1.0f : 0.0f;
    curtainSlide += (targetSlide - curtainSlide) * Math::clamp(deltaTime * 5.0f, 0.0f, 1.0f);
}

void HousesZone::renderOpaque() {
    if (neighborsDisplayList != 0) glCallList(neighborsDisplayList);
    if (exteriorDisplayList != 0) glCallList(exteriorDisplayList);
    if (interiorDisplayList != 0) glCallList(interiorDisplayList);

    // [EXTERNAL MODEL SLOT: Z1_ARMCHAIR_PROP]
    // ObjModelLoader::renderModel(armchairObjId, zoneCenter + Vec3(-4.4f, 0.1f, 6.2f), 1.0f, 180.0f, furnitureTextureId);
    // [EXTERNAL MODEL SLOT: Z1_LAMP_PROP]
    // ObjModelLoader::renderModel(lampObjId, lampPosition, 1.0f, 0.0f, metalTextureId);

    // Animated swinging steel front vault door
    glPushAttrib(GL_CURRENT_BIT);
    glPushMatrix();
    glTranslatef(doorPosition.x - 1.75f, doorPosition.y, doorPosition.z);
    glRotatef(-doorAngle, 0.0f, 1.0f, 0.0f);
    glColor3f(0.28f, 0.56f, 0.78f);
    PrimitiveDrawer::drawCube(Vec3(1.75f, 2.7f, 0.0f), Vec3(3.5f, 5.3f, 0.36f), metalTextureId, true);
    // Nautical vault wheel handle
    glColor3f(0.95f, 0.80f, 0.22f);
    PrimitiveDrawer::drawSphere(Vec3(2.85f, 2.6f, 0.28f), 0.32f, 0, 12, 10, true);
    glPopMatrix();

    // Interactive bedroom bedside lamp (emissive glow toggles with lampOn)
    glColor3f(0.32f, 0.36f, 0.42f);
    PrimitiveDrawer::drawCylinder(zoneCenter + Vec3(-1.3f, 1.5f, -5.6f), 0.12f, 0.85f, metalTextureId, 10, true);
    if (lampOn) {
        glColor3f(1.0f, 0.90f, 0.45f);
    } else {
        glColor3f(0.45f, 0.40f, 0.32f);
    }
    PrimitiveDrawer::drawCone(zoneCenter + Vec3(-1.3f, 2.25f, -5.6f), 0.55f, 0.75f, 0, 12, true);

    // Interactive living room curtains flanking west window
    glColor3f(0.76f, 0.22f, 0.42f);
    float spread = 0.85f + curtainSlide * 0.95f;
    PrimitiveDrawer::drawCube(curtainPosition + Vec3(0.0f, 0.6f, -spread), Vec3(0.18f, 3.8f, 0.85f), 0, true);
    PrimitiveDrawer::drawCube(curtainPosition + Vec3(0.0f, 0.6f,  spread), Vec3(0.18f, 3.8f, 0.85f), 0, true);

    glPopAttrib();
}

void HousesZone::renderMirrors() {
    // Planar hallway/bedroom mirror facing +Z inside the pineapple house
    Vec3 mirrorPos = zoneCenter + Vec3(4.2f, 4.0f, -7.20f);
    Vec3 mirrorNormal(0.0f, 0.0f, 1.0f);

    PrimitiveDrawer::drawPlanarMirror(mirrorPos, mirrorNormal, 4.2f, 4.8f, [this]() {
        if (interiorDisplayList != 0) {
            glCallList(interiorDisplayList);
        }
    });
}

void HousesZone::renderTransparent() {
    glPushAttrib(GL_CURRENT_BIT);
    glColor4f(0.42f, 0.86f, 0.96f, 0.36f);

    // Thin see-through glass panes inside the real window cutouts (visible outside-in and inside-out!)
    PrimitiveDrawer::drawCube(zoneCenter + Vec3(-7.8f, 5.8f, 3.2f), Vec3(0.12f, 2.55f, 2.55f), 0, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 7.8f, 5.8f, 3.2f), Vec3(0.12f, 2.55f, 2.55f), 0, true);
    PrimitiveDrawer::drawCube(zoneCenter + Vec3( 0.0f, 9.1f, 7.8f), Vec3(2.75f, 2.55f, 0.12f), 0, true);

    glPopAttrib();
}

void HousesZone::handleInput(const Camera& camera) {
    if (playerNearDoor(camera)) {
        doorOpen = !doorOpen;
        CollisionManager::getInstance()->setBoxActive(doorColliderId, !doorOpen);
        Logger::logInfo(std::string("Zone1_Houses door ") + (doorOpen ? "OPENED" : "CLOSED"));

        if (doorSfxSoundId >= 0) {
            AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
        }
        if (doorOpen && interiorAmbientSoundId >= 0) {
            AudioManager::getInstance()->playSound(interiorAmbientSoundId, true, 0.5f);
            insideAudioPlaying = true;
        } else if (!doorOpen && insideAudioPlaying) {
            AudioManager::getInstance()->stopSound(interiorAmbientSoundId);
            insideAudioPlaying = false;
        }
    } else if (playerNearLamp(camera)) {
        lampOn = !lampOn;
        LightingManager* lm = LightingManager::getInstance();
        if (lampOn) {
            lm->setLightColor("Zone1_Houses",
                              Vec4(0.28f, 0.18f, 0.07f, 1.0f),
                              Vec4(0.98f, 0.72f, 0.28f, 1.0f),
                              Vec4(0.85f, 0.68f, 0.36f, 1.0f));
        } else {
            lm->setLightColor("Zone1_Houses",
                              Vec4(0.08f, 0.06f, 0.04f, 1.0f),
                              Vec4(0.25f, 0.18f, 0.10f, 1.0f),
                              Vec4(0.15f, 0.12f, 0.08f, 1.0f));
        }
        Logger::logInfo(std::string("Zone1_Houses bedside lamp ") + (lampOn ? "ON" : "OFF"));
    } else if (playerNearCurtains(camera)) {
        curtainsOpen = !curtainsOpen;
        Logger::logInfo(std::string("Zone1_Houses curtains ") + (curtainsOpen ? "OPENED" : "CLOSED"));
    } else if (playerInsideHouse(camera) && interiorAmbientSoundId >= 0 && !insideAudioPlaying) {
        AudioManager::getInstance()->playSound(interiorAmbientSoundId, true, 0.5f);
        insideAudioPlaying = true;
    }
}

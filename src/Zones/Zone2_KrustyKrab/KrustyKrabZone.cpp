#include "KrustyKrabZone.h"

#include "../../Core/AudioManager.h"
#include "../../Core/Camera.h"
#include "../../Core/CollisionManager.h"
#include "../../Core/Config.h"
#include "../../Core/LightingManager.h"
#include "../../Core/Logger.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

#include <algorithm>
#include <cmath>

KrustyKrabZone::KrustyKrabZone()
    : center(Config::ZONE2_CENTER + Vec3(4.0f, 0.0f, 4.0f)),
    // Rotates local front (-Z) directly toward central Rocket at (0, 0, 0) (+45 deg)
    yawDeg(Math::degrees(std::atan2(Config::ZONE2_CENTER.x, Config::ZONE2_CENTER.z))),
    frontDoorOpen(false),
    frontDoorAngle(0.0f),
    kitchenDoorOpen(false),
    kitchenDoorAngle(0.0f),
    cameraPtr(nullptr),
    cookingSoundId(-1),
    doorSfxSoundId(-1),
    cookingAudioPlaying(false) {
}

Vec3 KrustyKrabZone::toWorld(const Vec3& local) const {
    float r = Math::radians(yawDeg), c = std::cos(r), s = std::sin(r);
    return Vec3(
        center.x + local.x * c + local.z * s,
        center.y + local.y,
        center.z - local.x * s + local.z * c
    );
}

Vec3 KrustyKrabZone::dirToWorld(const Vec3& dir) const {
    float r = Math::radians(yawDeg), c = std::cos(r), s = std::sin(r);
    return Math::normalize(Vec3(
        dir.x * c + dir.z * s,
        dir.y,
        -dir.x * s + dir.z * c
    ));
}

void KrustyKrabZone::addRotatedWall(Vec2 a, Vec2 b, float halfThick, float yMin, float yMax,
    std::vector<int>* outIds) {
    CollisionManager* cm = CollisionManager::getInstance();
    float dx = b.x - a.x, dz = b.y - a.y;
    int steps = std::max(1, static_cast<int>(std::ceil(std::sqrt(dx * dx + dz * dz) / (halfThick * 1.4f))));
    for (int i = 0; i <= steps; ++i) {
        float t = static_cast<float>(i) / steps;
        Vec3 wp = toWorld(Vec3(a.x + dx * t, 0.0f, a.y + dz * t));
        int id = cm->addBox(
            Vec3(wp.x - halfThick, center.y + yMin, wp.z - halfThick),
            Vec3(wp.x + halfThick, center.y + yMax, wp.z + halfThick)
        );
        if (outIds) outIds->push_back(id);
    }
}

void KrustyKrabZone::setupColliders() {
    frontDoorColliderIds.clear();
    kitchenDoorColliderIds.clear();

    // 1. Solid outer walls (continuous across front glass windows so player can ONLY enter via front doors)
    addRotatedWall(Vec2(-10.0f, -10.0f), Vec2(-10.0f, 12.0f), 0.55f, 0.0f, 11.0f); // West
    addRotatedWall(Vec2(10.0f, -10.0f), Vec2(10.0f, 12.0f), 0.55f, 0.0f, 11.0f); // East
    addRotatedWall(Vec2(-10.0f, 12.0f), Vec2(10.0f, 12.0f), 0.55f, 0.0f, 11.0f); // Back (+Z)
    // Front facade (-Z = -10.0) flanking wide double-doorway opening (x in [-2.6, +2.6])
    addRotatedWall(Vec2(-10.0f, -10.0f), Vec2(-3.35f, -10.0f), 0.55f, 0.0f, 11.0f);
    addRotatedWall(Vec2(3.35f, -10.0f), Vec2(10.0f, -10.0f), 0.55f, 0.0f, 11.0f);
    // Dynamic front double-door collider
    addRotatedWall(Vec2(-2.2f, -10.0f), Vec2(2.2f, -10.0f), 0.50f, 0.0f, 5.8f, &frontDoorColliderIds);

    // 2. Kitchen divider wall at z = +3.0 (blocks order window; ONLY kitchen door opens)
    addRotatedWall(Vec2(-10.0f, 3.0f), Vec2(-2.65f, 3.0f), 0.48f, 0.0f, 10.0f);
    addRotatedWall(Vec2(2.65f, 3.0f), Vec2(10.0f, 3.0f), 0.48f, 0.0f, 10.0f);
    // Dynamic kitchen door collider
    addRotatedWall(Vec2(-1.65f, 3.0f), Vec2(1.65f, 3.0f), 0.45f, 0.0f, 5.4f, &kitchenDoorColliderIds);

    // 3. Key interior furniture colliders (boat counter, 4 dining tables, kitchen stations)
    addRotatedWall(Vec2(-3.4f, -0.8f), Vec2(3.4f, -0.8f), 0.90f, 0.0f, 2.8f); // Boat counter
    addRotatedWall(Vec2(-7.8f, 9.8f), Vec2(-2.6f, 9.8f), 1.15f, 0.0f, 2.8f); // Grill station
    addRotatedWall(Vec2(2.4f, 9.8f), Vec2(7.6f, 9.8f), 1.10f, 0.0f, 2.6f); // Prep counter
    addRotatedWall(Vec2(2.0f, 5.8f), Vec2(8.6f, 5.8f), 0.90f, 0.0f, 2.6f); // Sink & cabinet

    const Vec2 tableLocals[4] = {
        Vec2(-5.8f, -6.2f), Vec2(-5.8f, -0.6f),
        Vec2(5.8f, -6.2f), Vec2(5.8f, -0.6f)
    };
    for (const Vec2& t : tableLocals) {
        addRotatedWall(t, t, 0.95f, 0.0f, 2.2f);
    }
}

void KrustyKrabZone::init() {
    TextureManager* tm = TextureManager::getInstance();

    // Custom SpongeBob cartoon wood & riveted metal textures (with automatic fallback)
    GLuint woodTex = tm->loadTexture("assets/textures/wood_bridge.png");
    GLuint metalTex = tm->loadTexture("assets/textures/tube_house10.png");
    GLuint tileTex = tm->generateProceduralTexture("z2_kitchen_tiles", ProceduralTextureType::KitchenTile);

    // Exclusive GL_LIGHT2 warm restaurant interior lighting
    LightingManager* lm = LightingManager::getInstance();
    Vec3 lightPos = toWorld(Vec3(0.0f, 8.2f, -1.0f));
    lm->registerZoneLight("Zone2_KrustyKrab", GL_LIGHT2);
    lm->setLightPosition("Zone2_KrustyKrab", Vec4(lightPos.x, lightPos.y, lightPos.z, 1.0f));
    lm->setLightColor("Zone2_KrustyKrab",
        Vec4(0.28f, 0.26f, 0.22f, 1.0f),
        Vec4(0.98f, 0.94f, 0.86f, 1.0f),
        Vec4(0.88f, 0.86f, 0.82f, 1.0f));
    lm->enableLight("Zone2_KrustyKrab", true);

    setupColliders();

    exterior.init(woodTex, metalTex);
    dining.init(woodTex, metalTex);
    kitchen.init(tileTex, woodTex, metalTex);

    cookingSoundId = AudioManager::getInstance()->loadSound("assets/audio/zone2_cooking.wav");
    doorSfxSoundId = AudioManager::getInstance()->loadSound("assets/audio/door_open.wav");

    Logger::logInfo("Zone2_KrustyKrab initialized (Rotated 45 deg facing Rocket road, curved lobster-trap roof) [GL_LIGHT2]");
}

bool KrustyKrabZone::isNearFrontDoor(const Vec3& camPos) const {
    Vec3 d = toWorld(Vec3(0.0f, 0.0f, -10.0f));
    float dx = camPos.x - d.x, dz = camPos.z - d.z;
    return (dx * dx + dz * dz) <= (10.5f * 10.5f);
}

bool KrustyKrabZone::isNearKitchenDoor(const Vec3& camPos) const {
    Vec3 d = toWorld(Vec3(0.0f, 0.0f, 3.0f));
    float dx = camPos.x - d.x, dz = camPos.z - d.z;
    return (dx * dx + dz * dz) <= (8.5f * 8.5f);
}

void KrustyKrabZone::update(float deltaTime) {
    float targetFront = frontDoorOpen ? 92.0f : 0.0f;
    frontDoorAngle += (targetFront - frontDoorAngle) * Math::clamp(deltaTime * 6.0f, 0.0f, 1.0f);

    float targetKitchen = kitchenDoorOpen ? 92.0f : 0.0f;
    kitchenDoorAngle += (targetKitchen - kitchenDoorAngle) * Math::clamp(deltaTime * 6.0f, 0.0f, 1.0f);

    // Proximity cooking sizzle loop when near the kitchen
    if (cameraPtr && cookingSoundId >= 0) {
        Vec3 kitchenWorld = toWorld(Vec3(0.0f, 2.0f, 7.5f));
        bool nearKitchen = Math::distance(cameraPtr->getPosition(), kitchenWorld) < 12.0f;
        bool shouldPlay = kitchenDoorOpen && nearKitchen;

        if (shouldPlay && !cookingAudioPlaying) {
            AudioManager::getInstance()->playSound(cookingSoundId, true, 0.7f);
            cookingAudioPlaying = true;
        }
        else if (!shouldPlay && cookingAudioPlaying) {
            AudioManager::getInstance()->stopSound(cookingSoundId);
            cookingAudioPlaying = false;
        }
    }
}

void KrustyKrabZone::renderOpaque() {
    glPushMatrix();
    glTranslatef(center.x, center.y, center.z);
    glRotatef(yawDeg, 0, 1, 0);

    exterior.renderOpaque(frontDoorAngle);
    dining.renderOpaque(kitchenDoorAngle);
    kitchen.renderOpaque();

    glPopMatrix();
}

void KrustyKrabZone::renderMirrors() {
    Vec3 mirrorPos = toWorld(Vec3(9.52f, 4.4f, -3.5f));
    Vec3 mirrorNorm = dirToWorld(Vec3(-1.0f, 0.0f, 0.0f));

    PrimitiveDrawer::drawPlanarMirror(mirrorPos, mirrorNorm, 5.2f, 4.1f, [this]() {
        glPushMatrix();
        glTranslatef(center.x, center.y, center.z);
        glRotatef(yawDeg, 0, 1, 0);
        dining.renderStaticList();
        glPopMatrix();
        });
}

void KrustyKrabZone::renderTransparent() {
    glPushMatrix();
    glTranslatef(center.x, center.y, center.z);
    glRotatef(yawDeg, 0, 1, 0);

    exterior.renderTransparent();
    dining.renderTransparent();

    glPopMatrix();
}

void KrustyKrabZone::handleInput(const Camera& camera) {
    CollisionManager* cm = CollisionManager::getInstance();
    Vec3 camPos = camera.getPosition();

    // Check kitchen door first if player is inside near the divider wall
    if (isNearKitchenDoor(camPos)) {
        kitchenDoorOpen = !kitchenDoorOpen;
        for (int id : kitchenDoorColliderIds) cm->setBoxActive(id, !kitchenDoorOpen);
        Logger::logInfo(std::string("Zone2_KrustyKrab kitchen door ") + (kitchenDoorOpen ? "OPENED" : "CLOSED"));
        if (doorSfxSoundId >= 0) AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
    }
    else if (isNearFrontDoor(camPos)) {
        frontDoorOpen = !frontDoorOpen;
        for (int id : frontDoorColliderIds) cm->setBoxActive(id, !frontDoorOpen);
        Logger::logInfo(std::string("Zone2_KrustyKrab front entrance doors ") + (frontDoorOpen ? "OPENED" : "CLOSED"));
        if (doorSfxSoundId >= 0) AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
    }
}
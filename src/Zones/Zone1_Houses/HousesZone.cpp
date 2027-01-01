#include "HousesZone.h"

#include "../../Core/AudioManager.h"
#include "../../Core/Camera.h"
#include "../../Core/Config.h"
#include "../../Core/LightingManager.h"
#include "../../Core/Logger.h"
#include "../../Core/TextureManager.h"

HousesZone::HousesZone()
    : spongeBob(Config::ZONE1_CENTER),
    squidward(Vec3(-24.0f, 0.0f, 50.0f)),
    patrick(Vec3(-76.0f, 0.0f, 50.0f)),
    boundCamera(nullptr),
    interiorAmbientSoundId(-1),
    doorSfxSoundId(-1),
    insideAudioPlaying(false) {
}

void HousesZone::init() {
    TextureManager* tm = TextureManager::getInstance();

    // TextureManager automatically resolves paths inside assets/textures/ or src/assets/textures/
    GLuint pineTex = tm->loadTexture("assets/textures/surface_house_spongebob2.png");
    GLuint squidTex = tm->loadTexture("assets/textures/surface_house_squidward.png");
    GLuint patTex = tm->loadTexture("assets/textures/house_patrick_rock.png");
    GLuint wallTex = tm->loadTexture("assets/textures/interior_wall.png");
    GLuint woodTex = tm->loadTexture("assets/textures/wood.png");
    GLuint metalTex = tm->loadTexture("assets/textures/metal.png");

    // Exclusive GL_LIGHT1 for Zone1_Houses
    LightingManager* lm = LightingManager::getInstance();
    lm->registerZoneLight("Zone1_Houses", GL_LIGHT1);
    lm->setLightPosition("Zone1_Houses", Vec4(Config::ZONE1_CENTER.x, 8.6f, Config::ZONE1_CENTER.z, 1.0f));
    lm->setLightColor("Zone1_Houses",
        Vec4(0.32f, 0.22f, 0.10f, 1.0f),
        Vec4(1.00f, 0.78f, 0.36f, 1.0f),
        Vec4(0.85f, 0.70f, 0.40f, 1.0f));
    lm->enableLight("Zone1_Houses", true);

    spongeBob.init(pineTex, wallTex, woodTex, metalTex);
    squidward.init(squidTex, wallTex, woodTex, metalTex);
    patrick.init(patTex, woodTex, metalTex);

    interiorAmbientSoundId = AudioManager::getInstance()->loadSound("assets/audio/zone1_interior.wav");
    doorSfxSoundId = AudioManager::getInstance()->loadSound("assets/audio/door_open.wav");

    Logger::logInfo("Zone1_Houses initialized (SpongeBob + Squidward + Patrick) [GL_LIGHT1]");
}

void HousesZone::update(float deltaTime) {
    spongeBob.update(deltaTime);
    squidward.update(deltaTime);
    patrick.update(deltaTime);

    if (boundCamera && interiorAmbientSoundId >= 0) {
        Vec3 pos = boundCamera->getPosition();
        bool inside = spongeBob.isInside(pos) || squidward.isInside(pos);
        if (inside && !insideAudioPlaying) {
            AudioManager::getInstance()->playSound(interiorAmbientSoundId, true, 0.5f);
            insideAudioPlaying = true;
        }
        else if (!inside && insideAudioPlaying) {
            AudioManager::getInstance()->stopSound(interiorAmbientSoundId);
            insideAudioPlaying = false;
        }
    }
}

void HousesZone::renderOpaque() {
    spongeBob.renderOpaque();
    squidward.renderOpaque();
    patrick.renderOpaque();
}

void HousesZone::renderMirrors() {
    spongeBob.renderMirrors();
}

void HousesZone::renderTransparent() {
    spongeBob.renderTransparent();
}

void HousesZone::handleInput(const Camera& camera) {
    Vec3 camPos = camera.getPosition();

    if (spongeBob.isNearDoor(camPos)) {
        bool opened = spongeBob.toggleDoor();
        Logger::logInfo(std::string("SpongeBob door ") + (opened ? "OPENED" : "CLOSED"));
        if (doorSfxSoundId >= 0) AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
    }
    else if (squidward.isNearDoor(camPos)) {
        bool opened = squidward.toggleDoor();
        Logger::logInfo(std::string("Squidward door ") + (opened ? "OPENED" : "CLOSED"));
        if (doorSfxSoundId >= 0) AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
    }
    else if (patrick.isNear(camPos)) {
        bool opened = patrick.toggleRock();
        Logger::logInfo(std::string("Patrick rock ") + (opened ? "OPENED" : "CLOSED"));
        if (doorSfxSoundId >= 0) AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
    }
    else if (spongeBob.isNearLamp(camPos)) {
        bool on = spongeBob.toggleLamp();
        LightingManager::getInstance()->setLightColor(
            "Zone1_Houses",
            on ? Vec4(0.32f, 0.22f, 0.10f, 1.0f) : Vec4(0.08f, 0.06f, 0.04f, 1.0f),
            on ? Vec4(1.00f, 0.78f, 0.36f, 1.0f) : Vec4(0.25f, 0.18f, 0.10f, 1.0f),
            on ? Vec4(0.85f, 0.70f, 0.40f, 1.0f) : Vec4(0.15f, 0.12f, 0.08f, 1.0f));
        Logger::logInfo(std::string("SpongeBob lamp ") + (on ? "ON" : "OFF"));
    }
}
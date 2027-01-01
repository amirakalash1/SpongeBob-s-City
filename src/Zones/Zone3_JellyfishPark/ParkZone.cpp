#include "ParkZone.h"

#include "../../Core/AudioManager.h"
#include "../../Core/Camera.h"
#include "../../Core/Config.h"
#include "../../Core/LightingManager.h"
#include "../../Core/Logger.h"
#include "../../Core/TextureManager.h"

ParkZone::ParkZone()
    : environment(Config::ZONE3_CENTER),
    ferrisWheel(Vec3(-68.0f, 0.0f, -34.0f)),
    controlRoom(Vec3(-44.0f, 0.0f, -58.0f)),
    cameraPtr(nullptr),
    jellyfishBuzzSoundId(-1),
    doorSfxSoundId(-1),
    buzzPlaying(false) {
}

void ParkZone::init() {
    TextureManager* tm = TextureManager::getInstance();

    GLuint rockTex = tm->loadTexture("assets/textures/rock.png");
    GLuint coralTex = tm->loadTexture("assets/textures/coral.png");
    GLuint wallTex = tm->loadTexture("assets/textures/interior_wall.png");
    GLuint woodTex = tm->loadTexture("assets/textures/wood.png");
    GLuint metalTex = tm->loadTexture("assets/textures/metal.png");
    GLuint jellyTex = tm->loadTexture("assets/textures/jellyfish_pink.png");
    GLuint signTextTex = tm->loadTexture("assets/textures/sign_jellyfish.png");
    GLuint signPosterTex = tm->loadTexture("assets/textures/sign_jellyfish_fields.png");

    // Exclusive GL_LIGHT3 cool blue-white park/control room lighting
    LightingManager* lm = LightingManager::getInstance();
    Vec3 lPos = controlRoom.getLightPos();
    lm->registerZoneLight("Zone3_JellyfishPark", GL_LIGHT3);
    lm->setLightPosition("Zone3_JellyfishPark", Vec4(lPos.x, lPos.y, lPos.z, 1.0f));
    lm->setLightColor("Zone3_JellyfishPark",
        Vec4(0.18f, 0.24f, 0.32f, 1.0f),
        Vec4(0.62f, 0.86f, 1.00f, 1.0f),
        Vec4(0.72f, 0.90f, 1.00f, 1.0f));
    lm->enableLight("Zone3_JellyfishPark", true);

    environment.init(rockTex, coralTex, woodTex, jellyTex, signTextTex, signPosterTex);
    ferrisWheel.init(rockTex, metalTex);
    controlRoom.init(wallTex, metalTex, signPosterTex);

    jellyfishBuzzSoundId = AudioManager::getInstance()->loadSound("assets/audio/zone3_jellyfish.wav");
    doorSfxSoundId = AudioManager::getInstance()->loadSound("assets/audio/door_open.wav");

    Logger::logInfo("Zone3_JellyfishPark initialized (Entrance Arch + 14 Jellyfish + Ferris Wheel + Control Room) [GL_LIGHT3]");
}

void ParkZone::update(float deltaTime) {
    environment.update(deltaTime);
    ferrisWheel.update(deltaTime);
    controlRoom.update(deltaTime);

    // Proximity-based jellyfish buzz on independent `zone_loop` channel
    if (cameraPtr && jellyfishBuzzSoundId >= 0) {
        float dist = Math::distance(cameraPtr->getPosition(), Config::ZONE3_CENTER + Vec3(0.0f, 6.0f, 0.0f));
        if (dist < 38.0f) {
            float vol = Math::clamp(1.0f - (dist / 38.0f), 0.10f, 0.85f);
            if (!buzzPlaying) {
                AudioManager::getInstance()->playZoneLoop(jellyfishBuzzSoundId, vol);
                buzzPlaying = true;
            }
            else {
                AudioManager::getInstance()->setSoundVolume(jellyfishBuzzSoundId, vol);
            }
        }
        else if (buzzPlaying && dist > 42.0f) {
            AudioManager::getInstance()->stopSound(jellyfishBuzzSoundId);
            buzzPlaying = false;
        }
    }
}

void ParkZone::renderOpaque() {
    environment.renderOpaque();
    ferrisWheel.renderOpaque();
    controlRoom.renderOpaque(ferrisWheel.isRunning());
}

void ParkZone::renderMirrors() {
    controlRoom.renderMirrors();
}

void ParkZone::renderTransparent() {
    controlRoom.renderTransparent();
    environment.renderTransparent();
}

void ParkZone::handleInput(const Camera& camera) {
    Vec3 camPos = camera.getPosition();

    if (controlRoom.isNearConsole(camPos)) {
        bool running = ferrisWheel.toggleRunning();
        Logger::logInfo(std::string("Zone3 Ferris wheel ") + (running ? "STARTED" : "PAUSED"));
    }
    else if (controlRoom.isNearDoor(camPos)) {
        bool opened = controlRoom.toggleDoor();
        Logger::logInfo(std::string("Zone3 control room door ") + (opened ? "OPENED" : "CLOSED"));
        if (doorSfxSoundId >= 0) {
            AudioManager::getInstance()->playSFX(doorSfxSoundId, 0.85f);
        }
    }
}
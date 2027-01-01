#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "HarborZone.h"

#include "../../Core/AudioManager.h"
#include "../../Core/Camera.h"
#include "../../Core/Config.h"
#include "../../Core/LightingManager.h"
#include "../../Core/Logger.h"
#include "../../Core/TextureManager.h"

HarborZone::HarborZone()
    : dock(Config::ZONE4_CENTER),
    cameraPtr(nullptr),
    insideSubmarine(false),
    prevSpotlightKeyDown(false),
    elapsedTime(0.0f),
    submarineEngineSoundId(-1),
    hatchSfxSoundId(-1) {
}

void HarborZone::init() {
    TextureManager* tm = TextureManager::getInstance();

    // Realistic procedural metal rivets, weathered timber & stone (zero external textures needed)
    GLuint woodTex = tm->generateProceduralTexture("z4_weathered_wood", ProceduralTextureType::Wood);
    GLuint metalTex = tm->generateProceduralTexture("z4_steel_rivets", ProceduralTextureType::MetalRivets);
    GLuint rockTex = tm->generateProceduralTexture("z4_harbor_rock", ProceduralTextureType::Rock);

    // Exclusive GL_LIGHT4 (interactive harbor lantern), GL_LIGHT5 (red cockpit glow), GL_LIGHT6 (interactive Spotlight)
    LightingManager* lm = LightingManager::getInstance();

    Vec3 dockLightPos = dock.getLightPos();
    lm->registerZoneLight("Zone4_Harbor_Dock", GL_LIGHT4);
    lm->setLightPosition("Zone4_Harbor_Dock", Vec4(dockLightPos.x, dockLightPos.y, dockLightPos.z, 1.0f));
    lm->setLightColor("Zone4_Harbor_Dock",
        Vec4(0.24f, 0.20f, 0.08f, 1.0f),
        Vec4(0.98f, 0.82f, 0.36f, 1.0f),
        Vec4(0.88f, 0.74f, 0.36f, 1.0f));
    lm->enableLight("Zone4_Harbor_Dock", true);

    Vec3 subPos = submarine.getPosition();
    Vec3 subFwd = submarine.getForward();

    lm->registerZoneLight("Zone4_Harbor_Submarine", GL_LIGHT5);
    lm->setLightPosition("Zone4_Harbor_Submarine", Vec4(subPos.x, subPos.y + 1.1f, subPos.z, 1.0f));
    lm->setLightColor("Zone4_Harbor_Submarine",
        Vec4(0.18f, 0.05f, 0.05f, 1.0f),
        Vec4(0.75f, 0.18f, 0.16f, 1.0f),
        Vec4(0.65f, 0.24f, 0.22f, 1.0f));
    lm->enableLight("Zone4_Harbor_Submarine", true);

    lm->registerZoneLight("Zone4_Harbor_Spotlight", GL_LIGHT6);
    Vec3 spotPos = subPos + subFwd * 8.9f + Vec3(0.0f, -0.35f, 0.0f);
    lm->setLightPosition("Zone4_Harbor_Spotlight", Vec4(spotPos.x, spotPos.y, spotPos.z, 1.0f));
    lm->setLightColor("Zone4_Harbor_Spotlight",
        Vec4(0.04f, 0.04f, 0.04f, 1.0f),
        Vec4(1.00f, 0.98f, 0.84f, 1.0f),
        Vec4(1.00f, 1.00f, 0.94f, 1.0f));
    lm->setSpotlight("Zone4_Harbor_Spotlight", subFwd, 32.0f, 10.0f);
    lm->enableLight("Zone4_Harbor_Spotlight", true);

    dock.init(woodTex, metalTex, rockTex);
    boats.init(woodTex);
    submarine.init(metalTex);

    submarineEngineSoundId = AudioManager::getInstance()->loadSound("assets/audio/zone4_submarine.wav");
    hatchSfxSoundId = AudioManager::getInstance()->loadSound("assets/audio/door_open.wav");

    Logger::logInfo("Zone4_Harbor initialized (Interactive Dock Lantern [E] + Submarine Spotlight [F]) [GL_LIGHT4/5/6]");
}

void HarborZone::exitSubmarine(bool repositionOnDock) {
    insideSubmarine = false;
    submarine.returnToDock();

    if (cameraPtr && repositionOnDock) {
        cameraPtr->detach();
        cameraPtr->setPosition(dock.getDisembarkPos());
        if (cameraPtr->isGroundWalk()) {
            cameraPtr->snapToGround();
        }
    }
    if (hatchSfxSoundId >= 0) {
        AudioManager::getInstance()->playSFX(hatchSfxSoundId, 0.85f);
    }
    if (submarineEngineSoundId >= 0) {
        AudioManager::getInstance()->stopSound(submarineEngineSoundId);
    }
    Logger::logInfo("Zone4_Harbor: exited submarine -> returning submarine to dock berth");
}

void HarborZone::update(float deltaTime) {
    elapsedTime += deltaTime;

    // Toggle submarine headlight spotlight anytime via 'F' (edge-triggered)
    bool fDown = (GetAsyncKeyState('F') & 0x8000) != 0;
    if (fDown && !prevSpotlightKeyDown) {
        bool on = submarine.toggleSpotlight();
        Logger::logInfo(std::string("Zone4_Harbor submarine spotlight ") + (on ? "ON" : "OFF"));
    }
    prevSpotlightKeyDown = fDown;

    // If user switched away from DriverSeat via keys 1/2/3, exit cleanly
    if (insideSubmarine && cameraPtr && cameraPtr->getMode() != CameraMode::DriverSeat) {
        exitSubmarine(false);
    }

    submarine.update(deltaTime);
}

void HarborZone::renderOpaque() {
    dock.renderOpaque(elapsedTime);
    boats.renderOpaque(elapsedTime);
    submarine.renderOpaque();
}

void HarborZone::renderMirrors() {
    submarine.renderMirrors();
}

void HarborZone::renderTransparent() {
    submarine.renderTransparent();
}

void HarborZone::handleInput(const Camera& camera) {
    if (insideSubmarine) {
        exitSubmarine(true);
        return;
    }

    Vec3 camPos = camera.getPosition();

    // Check dock lantern pole switch FIRST so standing beside the pole toggles the lantern
    if (dock.isNearLantern(camPos)) {
        bool on = dock.toggleLantern();
        Logger::logInfo(std::string("Zone4_Harbor dock lantern ") + (on ? "ON" : "OFF"));
    }
    else if (submarine.isNearEntry(camPos)) {
        insideSubmarine = true;
        submarine.startCruise();

        if (cameraPtr) {
            cameraPtr->attachToTarget(submarine.getPositionPtr(), submarine.getForwardPtr());
        }
        if (hatchSfxSoundId >= 0) {
            AudioManager::getInstance()->playSFX(hatchSfxSoundId, 0.85f);
        }
        if (submarineEngineSoundId >= 0) {
            AudioManager::getInstance()->playSound(submarineEngineSoundId, true, 0.72f);
        }
        Logger::logInfo("Zone4_Harbor: boarded metallic submarine (press 'F' to toggle spotlight, 'E' to disembark)");
    }
}
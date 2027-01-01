#pragma once

#include "../../Core/IZone.h"
#include "ParkControlRoom.h"
#include "ParkEnvironment.h"
#include "ParkFerrisWheel.h"

class ParkZone : public IZone {
private:
    ParkEnvironment environment;
    ParkFerrisWheel ferrisWheel;
    ParkControlRoom controlRoom;

    Camera* cameraPtr;
    int jellyfishBuzzSoundId;
    int doorSfxSoundId;
    bool buzzPlaying;

public:
    ParkZone();
    ~ParkZone() override = default;

    void init() override;
    void update(float deltaTime) override;
    void renderOpaque() override;
    void renderMirrors() override;
    void renderTransparent() override;
    void handleInput(const Camera& camera) override;
    void bindCamera(Camera* camera) override { cameraPtr = camera; }
};
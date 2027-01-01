#pragma once

#include "../../Core/IZone.h"
#include "HarborBoats.h"
#include "HarborDock.h"
#include "HarborSubmarine.h"

class HarborZone : public IZone {
private:
    HarborDock dock;
    HarborBoats boats;
    HarborSubmarine submarine;

    Camera* cameraPtr;
    bool insideSubmarine;
    bool prevSpotlightKeyDown;
    float elapsedTime;

    int submarineEngineSoundId;
    int hatchSfxSoundId;

    void exitSubmarine(bool repositionOnDock);

public:
    HarborZone();
    ~HarborZone() override = default;

    void init() override;
    void update(float deltaTime) override;
    void renderOpaque() override;
    void renderMirrors() override;
    void renderTransparent() override;
    void handleInput(const Camera& camera) override;
    void bindCamera(Camera* camera) override { cameraPtr = camera; }

    Vec3 getSubmarinePosition() const { return submarine.getPosition(); }
    Vec3 getSubmarineForward() const { return submarine.getForward(); }
    bool isInsideSubmarine() const { return insideSubmarine; }
};
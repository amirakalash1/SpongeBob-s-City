#pragma once

#include "../../Core/IZone.h"
#include "PatrickRock.h"
#include "SpongeBobHouse.h"
#include "SquidwardHouse.h"

class HousesZone : public IZone {
private:
    SpongeBobHouse spongeBob;
    SquidwardHouse squidward;
    PatrickRock patrick;

    Camera* boundCamera;
    int interiorAmbientSoundId;
    int doorSfxSoundId;
    bool insideAudioPlaying;

public:
    HousesZone();
    ~HousesZone() override = default;

    void init() override;
    void update(float deltaTime) override;
    void renderOpaque() override;
    void renderMirrors() override;
    void renderTransparent() override;
    void handleInput(const Camera& camera) override;
    void bindCamera(Camera* camera) override { boundCamera = camera; }
};
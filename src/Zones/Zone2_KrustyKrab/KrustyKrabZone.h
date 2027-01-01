#pragma once

#include "../../Core/IZone.h"
#include "../../Core/MathTypes.h"
#include "KrustyDining.h"
#include "KrustyExterior.h"
#include "KrustyKitchen.h"

#include <vector>

class KrustyKrabZone : public IZone {
private:
    KrustyExterior exterior;
    KrustyDining dining;
    KrustyKitchen kitchen;

    // Building transform (rotated 45 deg so front doors face central Rocket road)
    Vec3 center;
    float yawDeg;

    // Dynamic door colliders toggled via 'E'
    std::vector<int> frontDoorColliderIds;
    std::vector<int> kitchenDoorColliderIds;

    // Interactive animation states
    bool frontDoorOpen;
    float frontDoorAngle;
    bool kitchenDoorOpen;
    float kitchenDoorAngle;

    // Audio & bound camera
    Camera* cameraPtr;
    int cookingSoundId;
    int doorSfxSoundId;
    bool cookingAudioPlaying;

    Vec3 toWorld(const Vec3& local) const;
    Vec3 dirToWorld(const Vec3& dir) const;
    void addRotatedWall(Vec2 a, Vec2 b, float halfThick, float yMin, float yMax,
        std::vector<int>* outIds = nullptr);
    void setupColliders();

    bool isNearFrontDoor(const Vec3& camPos) const;
    bool isNearKitchenDoor(const Vec3& camPos) const;

public:
    KrustyKrabZone();
    ~KrustyKrabZone() override = default;

    void init() override;
    void update(float deltaTime) override;
    void renderOpaque() override;
    void renderMirrors() override;
    void renderTransparent() override;
    void handleInput(const Camera& camera) override;
    void bindCamera(Camera* camera) override { cameraPtr = camera; }
};
#pragma once

#include "../../Core/IZone.h"
#include "../../Core/MathTypes.h"

#include <GL/freeglut.h>

class KrustyKrabZone : public IZone {
private:
    // Collision boxes
    int buildingWallColliderIds[7];
    int kitchenDoorColliderId;

    // Interactive state
    bool kitchenDoorOpen;
    float kitchenDoorAngle;
    float entranceDoorAngle;

    // Textures
    GLuint exteriorTextureId;
    GLuint interiorFloorTextureId;
    GLuint counterTextureId;
    GLuint kitchenTextureId;
    GLuint metalTextureId;

    // Audio
    int cookingSoundId;
    int doorSfxSoundId;
    bool cookingAudioPlaying;

    // Geometry display lists
    GLuint exteriorDisplayList;
    GLuint diningAreaDisplayList;
    GLuint kitchenDisplayList;

    // Small decorative prop .obj slots (commented out by default)
    // [EXTERNAL MODEL SLOT: Z2_KRABBY_PATTY_PROP]
    // GLuint krabbyPattyObjId = 0;
    // [EXTERNAL MODEL SLOT: Z2_BARREL_CHAIR_PROP]
    // GLuint barrelChairObjId = 0;

    // Camera pointer for proximity audio cue
    Camera* cameraPtr;

    // Spatial coordinates (Zone center (50, 0, 50), kitchen door strictly at (50, 0, 42))
    Vec3 zoneCenter;
    Vec3 kitchenDoorPos;
    Vec3 frontEntrancePos;

    void buildExterior();
    void buildDiningArea();
    void buildKitchen();
    bool playerNearKitchenDoor(const Camera& camera) const;

public:
    KrustyKrabZone();
    ~KrustyKrabZone() override;

    void init() override;
    void update(float deltaTime) override;
    void renderOpaque() override;
    void renderMirrors() override;
    void renderTransparent() override;
    void handleInput(const Camera& camera) override;
    void bindCamera(Camera* camera) override { cameraPtr = camera; }
};

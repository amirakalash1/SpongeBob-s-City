#pragma once

#include "../../Core/IZone.h"
#include "../../Core/MathTypes.h"

#include <GL/freeglut.h>

class HousesZone : public IZone {
private:
    // Collision boxes
    int exteriorWallColliderIds[5];
    int dividerWallColliderIds[2];
    int neighborColliderIds[2]; // Patrick's Rock & Squidward's Head
    int doorColliderId;

    // Interactive state
    bool doorOpen;
    float doorAngle;
    bool lampOn;
    bool curtainsOpen;
    float curtainSlide;

    // Textures
    GLuint pineappleTextureId;
    GLuint interiorWallTextureId;
    GLuint furnitureTextureId;
    GLuint leafTextureId;
    GLuint rockTextureId;
    GLuint metalTextureId;

    // Audio
    int interiorAmbientSoundId;
    int doorSfxSoundId;
    bool insideAudioPlaying;

    // Geometry display lists
    GLuint exteriorDisplayList;
    GLuint interiorDisplayList;
    GLuint neighborsDisplayList;

    // Small decorative prop .obj slots (commented out by default)
    // [EXTERNAL MODEL SLOT: Z1_ARMCHAIR_PROP]
    // GLuint armchairObjId = 0;
    // [EXTERNAL MODEL SLOT: Z1_LAMP_PROP]
    // GLuint lampObjId = 0;

    // Spatial coordinates (Zone center (-50, 0, 50))
    Vec3 zoneCenter;
    Vec3 doorPosition;
    Vec3 lampPosition;
    Vec3 curtainPosition;

    void buildExterior();
    void buildInterior();
    void buildNeighbors();

    bool playerNearDoor(const Camera& camera) const;
    bool playerNearLamp(const Camera& camera) const;
    bool playerNearCurtains(const Camera& camera) const;
    bool playerInsideHouse(const Camera& camera) const;

public:
    HousesZone();
    ~HousesZone() override;

    void init() override;
    void update(float deltaTime) override;
    void renderOpaque() override;
    void renderMirrors() override;
    void renderTransparent() override;
    void handleInput(const Camera& camera) override;
};

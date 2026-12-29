#pragma once

#include "../../Core/IZone.h"
#include "../../Core/MathTypes.h"

#include <GL/freeglut.h>

class HarborZone : public IZone {
private:
    // Collision boxes
    int dockColliderId;
    int submarineHullColliderId;
    bool insideSubmarine;

    // Textures
    GLuint woodTextureId;
    GLuint submarineHullTextureId;
    GLuint cockpitTextureId;
    GLuint metalTextureId;

    // Audio
    int submarineEngineSoundId;
    int hatchSfxSoundId;

    // Geometry display lists
    GLuint dockDisplayList;
    GLuint boatDisplayList;
    GLuint submarineDisplayList;
    GLuint cockpitDisplayList;

    // Submarine state (pointers passed to Camera::attachToTarget for Driver's Seat)
    Vec3 submarineBasePosition;
    Vec3 submarinePosition;
    Vec3 submarineForward;
    float submarineYawDeg;
    float submarineSpeed;
    float bobTime;
    float propellerAngle;
    float helmWheelAngle;

    // Small decorative prop .obj slots (commented out by default)
    // [EXTERNAL MODEL SLOT: Z4_CRATE_PROP]
    // GLuint cratePropObjId = 0;
    // [EXTERNAL MODEL SLOT: Z4_HELM_PROP]
    // GLuint helmPropObjId = 0;

    // Zone center (50, 0, -50) & entry hatch (50, 2, -65)
    Vec3 zoneCenter;
    Vec3 entryHatchPosition;

    // Mutable camera pointer provided by WorldManager via bindCamera()
    Camera* cameraPtr;

    void buildDock();
    void buildBoats();
    void buildSubmarine();
    void buildCockpit();
    void updateSubmarineControls(float deltaTime);
    bool playerNearSubmarineEntry(const Camera& camera) const;

public:
    HarborZone();
    ~HarborZone() override;

    void init() override;
    void update(float deltaTime) override;
    void renderOpaque() override;
    void renderMirrors() override;
    void renderTransparent() override;
    void handleInput(const Camera& camera) override;
    void bindCamera(Camera* camera) override { cameraPtr = camera; }

    Vec3 getSubmarinePosition() const { return submarinePosition; }
    Vec3 getSubmarineForward() const { return submarineForward; }
    bool isInsideSubmarine() const { return insideSubmarine; }
};

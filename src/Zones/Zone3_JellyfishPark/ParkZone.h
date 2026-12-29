#pragma once

#include "../../Core/IZone.h"
#include "../../Core/MathTypes.h"

#include <GL/freeglut.h>

#include <vector>

class ParkZone : public IZone {
private:
    // Collision boxes
    int rockFormationColliderIds[5];
    int rideColliderId;
    int controlRoomWallColliderIds[6];
    int controlRoomDoorColliderId;

    // Interactive & animation state
    bool controlRoomDoorOpen;
    float controlRoomDoorAngle;
    float animationTime;
    float ferrisAngle;

    // Textures
    GLuint rockTextureId;
    GLuint coralTextureId;
    GLuint controlRoomTextureId;
    GLuint jellyfishTextureId;
    GLuint woodTextureId;
    GLuint metalTextureId;

    // Audio
    int jellyfishBuzzSoundId;
    int doorSfxSoundId;
    bool buzzPlaying;

    // Geometry display lists
    GLuint parkDisplayList;
    GLuint controlRoomDisplayList;
    GLuint ferrisBaseDisplayList;

    // Animated jellyfish swarm (14 glowing pink/cyan translucent jellyfish)
    struct Jellyfish {
        Vec3 basePosition;
        Vec3 currentPosition;
        float bobPhase = 0.0f;
        float bobSpeed = 1.5f;
        float bobAmplitude = 1.4f;
        float scale = 1.0f;
        bool isCyan = false;
    };
    std::vector<Jellyfish> jellyfish;

    // Small decorative prop .obj slots (commented out by default)
    // [EXTERNAL MODEL SLOT: Z3_CORAL_PROP]
    // GLuint coralPropObjId = 0;
    // [EXTERNAL MODEL SLOT: Z3_FISH_PROP]
    // GLuint fishPropObjId = 0;

    // Spatial coordinates
    Vec3 zoneCenter;          // (-50, 0, -50)
    Vec3 controlRoomCenter;   // (-45, 0, -55)
    Vec3 controlRoomDoorPos;  // (-40, 0, -55) facing +X
    Vec3 ferrisCenter;        // (-68, 0, -34)

    // Camera pointer for proximity-based jellyfish audio
    Camera* cameraPtr;

    void buildParkElements();
    void buildControlRoom();
    void buildFerrisBase();
    void updateJellyfish(float deltaTime);
    void renderSwayingKelp() const;
    void renderFerrisWheel() const;
    bool playerNearControlRoomDoor(const Camera& camera) const;

public:
    ParkZone();
    ~ParkZone() override;

    void init() override;
    void update(float deltaTime) override;
    void renderOpaque() override;
    void renderMirrors() override;
    void renderTransparent() override;
    void handleInput(const Camera& camera) override;
    void bindCamera(Camera* camera) override { cameraPtr = camera; }
};

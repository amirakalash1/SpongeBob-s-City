#pragma once

#include "MathTypes.h"

#include <functional>

enum class CameraMode {
    FreeRoam,
    Orbit,
    DriverSeat
};

class Camera {
private:
    // Position and orientation
    Vec3 position;
    Vec3 forward;
    Vec3 up;
    Vec3 right;
    Vec3 worldUp;

    // Camera parameters
    CameraMode mode;
    bool groundWalk;
    float eyeHeight;
    float yaw;
    float pitch;
    float moveSpeed;
    float mouseSensitivity;

    // Orbit mode parameters
    Vec3 orbitTarget;
    float orbitDistance;
    float orbitYaw;
    float orbitPitch;

    // Driver's Seat mode parameters (pointers per architecture override)
    Vec3* attachedPosition;
    Vec3* attachedForward;

    // Callback to query solid seabed elevation from Terrain
    std::function<float(float, float)> terrainHeightCallback;

    void updateVectors();
    float getGroundHeight(float x, float z) const;
    bool checkCollision(const Vec3& newPosition) const;
    void tryMove(const Vec3& displacement);

public:
    Camera();

    void update(float deltaTime);
    void applyView() const;

    void setMode(CameraMode newMode);
    CameraMode getMode() const { return mode; }

    // Ground Walk [1] vs. Underwater Free-Fly [2]
    void setGroundWalk(bool enabled);
    bool isGroundWalk() const { return groundWalk; }
    void setTerrainHeightCallback(std::function<float(float, float)> callback);
    void snapToGround();

    // Free Roam controls
    void moveForward(float deltaTime);
    void moveBackward(float deltaTime);
    void moveLeft(float deltaTime);
    void moveRight(float deltaTime);
    void moveUp(float deltaTime);
    void moveDown(float deltaTime);
    void rotate(float deltaYaw, float deltaPitch);

    // Orbit mode [3] around the Sine Rocket
    void setOrbitTarget(const Vec3& target, float distance);
    void setOrbitTargetPosition(const Vec3& target);
    void orbitRotate(float deltaYaw, float deltaPitch);
    void orbitZoom(float deltaDistance);

    // Driver's Seat mode [4] (pointer-based API)
    void attachToTarget(Vec3* targetPosition, Vec3* targetForward);
    void detach();
    bool isAttached() const { return attachedPosition != nullptr && attachedForward != nullptr; }

    Vec3 getPosition() const { return position; }
    Vec3 getForward() const { return forward; }
    Vec3 getRight() const { return right; }
    Vec3 getUp() const { return up; }

    void setPosition(const Vec3& pos) { position = pos; }
};
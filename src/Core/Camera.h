#pragma once

#include "MathTypes.h"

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

    void updateVectors();
    bool checkCollision(const Vec3& newPosition) const;
    void tryMove(const Vec3& displacement);

public:
    Camera();

    void update(float deltaTime);
    void applyView() const;

    void setMode(CameraMode newMode);
    CameraMode getMode() const { return mode; }

    // Free Roam controls
    void moveForward(float deltaTime);
    void moveBackward(float deltaTime);
    void moveLeft(float deltaTime);
    void moveRight(float deltaTime);
    void moveUp(float deltaTime);
    void moveDown(float deltaTime);
    void rotate(float deltaYaw, float deltaPitch);

    // Orbit mode
    void setOrbitTarget(const Vec3& target, float distance);
    void orbitRotate(float deltaYaw, float deltaPitch);

    // Driver's Seat mode (pointer-based API)
    void attachToTarget(Vec3* targetPosition, Vec3* targetForward);
    void detach();
    bool isAttached() const { return attachedPosition != nullptr && attachedForward != nullptr; }

    Vec3 getPosition() const { return position; }
    Vec3 getForward() const { return forward; }
    Vec3 getRight() const { return right; }
    Vec3 getUp() const { return up; }

    void setPosition(const Vec3& pos) { position = pos; }
};

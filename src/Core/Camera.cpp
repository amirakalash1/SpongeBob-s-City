#include "Camera.h"
#include "CollisionManager.h"
#include "Config.h"
#include "Logger.h"

#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>
#include <utility>

Camera::Camera()
    : position(Config::CAMERA_INITIAL_POSITION),
    forward(0.0f, 0.0f, -1.0f),
    up(0.0f, 1.0f, 0.0f),
    right(1.0f, 0.0f, 0.0f),
    worldUp(0.0f, 1.0f, 0.0f),
    mode(CameraMode::FreeRoam),
    groundWalk(true),
    eyeHeight(2.4f),
    yaw(-90.0f),
    pitch(-5.0f),
    moveSpeed(Config::CAMERA_MOVE_SPEED),
    mouseSensitivity(Config::CAMERA_MOUSE_SENSITIVITY),
    orbitTarget(Config::ROCKET_LAUNCHPAD_POS + Vec3(0.0f, 3.0f, 0.0f)),
    orbitDistance(26.0f),
    orbitYaw(45.0f),
    orbitPitch(22.0f),
    attachedPosition(nullptr),
    attachedForward(nullptr),
    terrainHeightCallback(nullptr) {
    updateVectors();
}

void Camera::updateVectors() {
    float yawRad = Math::radians(yaw);
    float pitchRad = Math::radians(pitch);

    Vec3 newForward;
    newForward.x = std::cos(yawRad) * std::cos(pitchRad);
    newForward.y = std::sin(pitchRad);
    newForward.z = std::sin(yawRad) * std::cos(pitchRad);
    forward = Math::normalize(newForward);

    right = Math::normalize(Math::cross(forward, worldUp));
    if (Math::lengthSq(right) < 1e-6f) {
        right = Vec3(1.0f, 0.0f, 0.0f);
    }
    up = Math::normalize(Math::cross(right, forward));
}

float Camera::getGroundHeight(float x, float z) const {
    if (terrainHeightCallback) {
        return terrainHeightCallback(x, z);
    }
    return 0.0f;
}

void Camera::setTerrainHeightCallback(std::function<float(float, float)> callback) {
    terrainHeightCallback = std::move(callback);
}

void Camera::snapToGround() {
    position.x = Math::clamp(position.x, -98.0f, 98.0f);
    position.z = Math::clamp(position.z, -98.0f, 98.0f);
    position.y = getGroundHeight(position.x, position.z) + eyeHeight;
}

void Camera::setGroundWalk(bool enabled) {
    groundWalk = enabled;
    if (groundWalk && mode == CameraMode::FreeRoam) {
        snapToGround();
        Logger::logInfo("Camera mode: [1] Ground Walk (solid terrain)");
    }
    else if (!groundWalk && mode == CameraMode::FreeRoam) {
        float minY = getGroundHeight(position.x, position.z) + 1.6f;
        if (position.y < minY) {
            position.y = minY;
        }
        Logger::logInfo("Camera mode: [2] Underwater Free-Fly");
    }
}

bool Camera::checkCollision(const Vec3& newPosition) const {
    return CollisionManager::getInstance()->checkSphereCollision(
        newPosition, Config::CAMERA_COLLISION_RADIUS);
}

void Camera::tryMove(const Vec3& displacement) {
    Vec3 candidate = position + displacement;
    candidate.x = Math::clamp(candidate.x, -98.0f, 98.0f);
    candidate.z = Math::clamp(candidate.z, -98.0f, 98.0f);

    float groundY = getGroundHeight(candidate.x, candidate.z);
    if (groundWalk) {
        // Follow hills, dunes, and trenches smoothly without ever clipping through seabed
        candidate.y = groundY + eyeHeight;
    }
    else {
        // Free-Fly with solid floor protection above seabed
        float minY = groundY + 1.6f;
        candidate.y = Math::clamp(candidate.y, minY, 85.0f);
    }

    if (!checkCollision(candidate)) {
        position = candidate;
        return;
    }

    // Axis-separated sliding for smooth wall contact
    float slideXGroundY = groundWalk
        ? (getGroundHeight(candidate.x, position.z) + eyeHeight)
        : std::max(position.y, getGroundHeight(candidate.x, position.z) + 1.6f);
    Vec3 tryX(candidate.x, slideXGroundY, position.z);
    if (!checkCollision(tryX)) {
        position.x = candidate.x;
        position.y = slideXGroundY;
    }

    float slideZGroundY = groundWalk
        ? (getGroundHeight(position.x, candidate.z) + eyeHeight)
        : std::max(position.y, getGroundHeight(position.x, candidate.z) + 1.6f);
    Vec3 tryZ(position.x, slideZGroundY, candidate.z);
    if (!checkCollision(tryZ)) {
        position.z = candidate.z;
        position.y = slideZGroundY;
    }

    if (!groundWalk) {
        float minY = getGroundHeight(position.x, position.z) + 1.6f;
        float targetY = Math::clamp(candidate.y, minY, 85.0f);
        Vec3 tryY(position.x, targetY, position.z);
        if (!checkCollision(tryY)) {
            position.y = targetY;
        }
    }
}

void Camera::update(float /*deltaTime*/) {
    if (mode == CameraMode::Orbit) {
        float yawRad = Math::radians(orbitYaw);
        float pitchRad = Math::radians(orbitPitch);

        position.x = orbitTarget.x + orbitDistance * std::cos(pitchRad) * std::cos(yawRad);
        position.y = orbitTarget.y + orbitDistance * std::sin(pitchRad);
        position.z = orbitTarget.z + orbitDistance * std::cos(pitchRad) * std::sin(yawRad);

        float minOrbitY = getGroundHeight(position.x, position.z) + 2.0f;
        if (position.y < minOrbitY) {
            position.y = minOrbitY;
        }

        forward = Math::normalize(orbitTarget - position);
        right = Math::normalize(Math::cross(forward, worldUp));
        if (Math::lengthSq(right) < 1e-6f) {
            right = Vec3(1.0f, 0.0f, 0.0f);
        }
        up = Math::normalize(Math::cross(right, forward));
    }
    else if (mode == CameraMode::DriverSeat) {
        if (attachedPosition && attachedForward) {
            Vec3 fwd = Math::normalize(*attachedForward);
            if (Math::lengthSq(fwd) < 1e-6f) {
                fwd = Vec3(0.0f, 0.0f, -1.0f);
            }
            forward = fwd;
            right = Math::normalize(Math::cross(forward, worldUp));
            if (Math::lengthSq(right) < 1e-6f) {
                right = Vec3(1.0f, 0.0f, 0.0f);
            }
            up = Math::normalize(Math::cross(right, forward));
            position = *attachedPosition + Vec3(0.0f, 1.2f, 0.0f) + forward * 1.5f;
        }
    }
    else {
        updateVectors();
        if (groundWalk) {
            position.y = getGroundHeight(position.x, position.z) + eyeHeight;
        }
        else {
            float minY = getGroundHeight(position.x, position.z) + 1.6f;
            if (position.y < minY) {
                position.y = minY;
            }
        }
    }
}

void Camera::applyView() const {
    glLoadIdentity();
    Vec3 target = position + forward;
    gluLookAt(
        position.x, position.y, position.z,
        target.x, target.y, target.z,
        up.x, up.y, up.z
    );
}

void Camera::setMode(CameraMode newMode) {
    if (newMode == CameraMode::DriverSeat && (!attachedPosition || !attachedForward)) {
        Logger::logInfo("Walk to the submarine in Zone 4 and press 'E' to enter Driver's Seat.");
        mode = CameraMode::FreeRoam;
        return;
    }

    if (mode == newMode) {
        return;
    }

    mode = newMode;
    switch (mode) {
    case CameraMode::FreeRoam:
        if (groundWalk) {
            snapToGround();
            Logger::logInfo("Camera mode: [1] Ground Walk (solid terrain)");
        }
        else {
            Logger::logInfo("Camera mode: [2] Underwater Free-Fly");
        }
        break;
    case CameraMode::Orbit:
        Logger::logInfo("Camera mode: [3] Orbit around Sine Rocket (left-drag to rotate, scroll or +/- to zoom)");
        break;
    case CameraMode::DriverSeat:
        Logger::logInfo("Camera mode: [4] Driver's Seat (attached)");
        break;
    }
}

void Camera::moveForward(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    if (groundWalk) {
        float yawRad = Math::radians(yaw);
        Vec3 flatForward(std::cos(yawRad), 0.0f, std::sin(yawRad));
        tryMove(flatForward * (moveSpeed * deltaTime));
    }
    else {
        tryMove(forward * (moveSpeed * deltaTime));
    }
}

void Camera::moveBackward(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    if (groundWalk) {
        float yawRad = Math::radians(yaw);
        Vec3 flatForward(std::cos(yawRad), 0.0f, std::sin(yawRad));
        tryMove(-flatForward * (moveSpeed * deltaTime));
    }
    else {
        tryMove(-forward * (moveSpeed * deltaTime));
    }
}

void Camera::moveLeft(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    Vec3 flatRight(right.x, 0.0f, right.z);
    if (Math::lengthSq(flatRight) > 1e-6f) {
        flatRight = Math::normalize(flatRight);
    }
    else {
        flatRight = right;
    }
    tryMove(-flatRight * (moveSpeed * deltaTime));
}

void Camera::moveRight(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    Vec3 flatRight(right.x, 0.0f, right.z);
    if (Math::lengthSq(flatRight) > 1e-6f) {
        flatRight = Math::normalize(flatRight);
    }
    else {
        flatRight = right;
    }
    tryMove(flatRight * (moveSpeed * deltaTime));
}

void Camera::moveUp(float deltaTime) {
    if (mode != CameraMode::FreeRoam || groundWalk) return;
    tryMove(worldUp * (moveSpeed * deltaTime));
}

void Camera::moveDown(float deltaTime) {
    if (mode != CameraMode::FreeRoam || groundWalk) return;
    tryMove(-worldUp * (moveSpeed * deltaTime));
}

void Camera::rotate(float deltaYaw, float deltaPitch) {
    if (mode == CameraMode::FreeRoam) {
        yaw += deltaYaw * mouseSensitivity;
        pitch = Math::clamp(pitch + deltaPitch * mouseSensitivity, -82.0f, 82.0f);
        updateVectors();
    }
    else if (mode == CameraMode::Orbit) {
        orbitRotate(deltaYaw * mouseSensitivity, -deltaPitch * mouseSensitivity);
    }
}

void Camera::setOrbitTarget(const Vec3& target, float distance) {
    orbitTarget = target;
    orbitDistance = Math::clamp(distance, 10.0f, 130.0f);
}

void Camera::setOrbitTargetPosition(const Vec3& target) {
    orbitTarget = target;
}

void Camera::orbitRotate(float deltaYaw, float deltaPitch) {
    orbitYaw += deltaYaw;
    orbitPitch = Math::clamp(orbitPitch + deltaPitch, 6.0f, 82.0f);
}

void Camera::orbitZoom(float deltaDistance) {
    if (mode != CameraMode::Orbit) return;
    orbitDistance = Math::clamp(orbitDistance + deltaDistance, 10.0f, 130.0f);
}

void Camera::attachToTarget(Vec3* targetPosition, Vec3* targetForward) {
    attachedPosition = targetPosition;
    attachedForward = targetForward;
    if (attachedPosition && attachedForward) {
        mode = CameraMode::DriverSeat;
        Logger::logInfo("Camera attached to Driver's Seat target");
    }
}

void Camera::detach() {
    attachedPosition = nullptr;
    attachedForward = nullptr;
    mode = CameraMode::FreeRoam;
    if (groundWalk) {
        snapToGround();
    }
    Logger::logInfo("Camera detached from Driver's Seat; returning to Free Roam");
}
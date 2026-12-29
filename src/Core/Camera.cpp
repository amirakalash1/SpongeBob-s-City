#include "Camera.h"
#include "CollisionManager.h"
#include "Config.h"
#include "Logger.h"

#include <GL/freeglut.h>

#include <cmath>

Camera::Camera()
    : position(Config::CAMERA_INITIAL_POSITION),
      forward(0.0f, 0.0f, -1.0f),
      up(0.0f, 1.0f, 0.0f),
      right(1.0f, 0.0f, 0.0f),
      worldUp(0.0f, 1.0f, 0.0f),
      mode(CameraMode::FreeRoam),
      yaw(-90.0f),
      pitch(-5.0f),
      moveSpeed(Config::CAMERA_MOVE_SPEED),
      mouseSensitivity(Config::CAMERA_MOUSE_SENSITIVITY),
      orbitTarget(0.0f, 4.0f, 0.0f),
      orbitDistance(75.0f),
      orbitYaw(45.0f),
      orbitPitch(25.0f),
      attachedPosition(nullptr),
      attachedForward(nullptr) {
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

bool Camera::checkCollision(const Vec3& newPosition) const {
    return CollisionManager::getInstance()->checkSphereCollision(
        newPosition, Config::CAMERA_COLLISION_RADIUS);
}

void Camera::tryMove(const Vec3& displacement) {
    Vec3 candidate = position + displacement;
    // Clamp minimum height above seabed and keep within world bounds
    candidate.x = Math::clamp(candidate.x, -98.0f, 98.0f);
    candidate.y = Math::clamp(candidate.y, 1.5f, 80.0f);
    candidate.z = Math::clamp(candidate.z, -98.0f, 98.0f);

    if (!checkCollision(candidate)) {
        position = candidate;
        return;
    }

    // Axis-separated sliding for smooth wall contact
    Vec3 tryX(candidate.x, position.y, position.z);
    if (!checkCollision(tryX)) {
        position.x = candidate.x;
    }

    Vec3 tryZ(position.x, position.y, candidate.z);
    if (!checkCollision(tryZ)) {
        position.z = candidate.z;
    }

    Vec3 tryY(position.x, candidate.y, position.z);
    if (!checkCollision(tryY)) {
        position.y = candidate.y;
    }
}

void Camera::update(float /*deltaTime*/) {
    if (mode == CameraMode::Orbit) {
        float yawRad = Math::radians(orbitYaw);
        float pitchRad = Math::radians(orbitPitch);

        position.x = orbitTarget.x + orbitDistance * std::cos(pitchRad) * std::cos(yawRad);
        position.y = orbitTarget.y + orbitDistance * std::sin(pitchRad);
        position.z = orbitTarget.z + orbitDistance * std::cos(pitchRad) * std::sin(yawRad);
        if (position.y < 2.0f) {
            position.y = 2.0f;
        }

        forward = Math::normalize(orbitTarget - position);
        right = Math::normalize(Math::cross(forward, worldUp));
        if (Math::lengthSq(right) < 1e-6f) {
            right = Vec3(1.0f, 0.0f, 0.0f);
        }
        up = Math::normalize(Math::cross(right, forward));
    } else if (mode == CameraMode::DriverSeat) {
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
            // Position camera inside submarine cockpit looking forward through viewport
            position = *attachedPosition + Vec3(0.0f, 1.2f, 0.0f) + forward * 1.5f;
        }
    } else {
        updateVectors();
    }
}

void Camera::applyView() const {
    glLoadIdentity();
    Vec3 target = position + forward;
    gluLookAt(
        position.x, position.y, position.z,
        target.x,   target.y,   target.z,
        up.x,       up.y,       up.z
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
            Logger::logInfo("Camera mode: Free Roam");
            break;
        case CameraMode::Orbit:
            Logger::logInfo("Camera mode: Orbit");
            break;
        case CameraMode::DriverSeat:
            Logger::logInfo("Camera mode: Driver's Seat (attached)");
            break;
    }
}

void Camera::moveForward(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    tryMove(forward * (moveSpeed * deltaTime));
}

void Camera::moveBackward(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    tryMove(-forward * (moveSpeed * deltaTime));
}

void Camera::moveLeft(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    tryMove(-right * (moveSpeed * deltaTime));
}

void Camera::moveRight(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    tryMove(right * (moveSpeed * deltaTime));
}

void Camera::moveUp(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    tryMove(worldUp * (moveSpeed * deltaTime));
}

void Camera::moveDown(float deltaTime) {
    if (mode != CameraMode::FreeRoam) return;
    tryMove(-worldUp * (moveSpeed * deltaTime));
}

void Camera::rotate(float deltaYaw, float deltaPitch) {
    if (mode == CameraMode::FreeRoam) {
        yaw += deltaYaw * mouseSensitivity;
        pitch = Math::clamp(pitch + deltaPitch * mouseSensitivity, -89.0f, 89.0f);
        updateVectors();
    } else if (mode == CameraMode::Orbit) {
        orbitRotate(deltaYaw * mouseSensitivity, -deltaPitch * mouseSensitivity);
    }
}

void Camera::setOrbitTarget(const Vec3& target, float distance) {
    orbitTarget = target;
    orbitDistance = (distance > 1.0f) ? distance : 1.0f;
}

void Camera::orbitRotate(float deltaYaw, float deltaPitch) {
    orbitYaw += deltaYaw;
    orbitPitch = Math::clamp(orbitPitch + deltaPitch, -80.0f, 80.0f);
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
    Logger::logInfo("Camera detached from Driver's Seat; returning to Free Roam");
}

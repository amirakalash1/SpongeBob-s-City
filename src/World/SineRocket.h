#pragma once

#include "../Core/MathTypes.h"

#include <GL/freeglut.h>

class SineRocket {
private:
    Vec3 launchpadPosition;

    Vec3 position;
    float verticalSpeed; // v_y
    bool active;
    float timeAlive;

    // Vertical sine wave trajectory parameters:
    // x(t) = x0 + amplitude * sin(frequency * t)
    // y(t) = y0 + verticalSpeed * t
    // z(t) = z0
    float amplitude;
    float frequency;
    float maxHeight;

    // Audio & rendering
    int launchSoundId;
    GLuint rocketTextureId;
    GLuint displayListId;
    GLuint padDisplayListId;

    void buildDisplayList();
    void buildLaunchpadDisplayList();

public:
    explicit SineRocket(const Vec3& launchpad);
    ~SineRocket();

    void init();
    void launch();
    void update(float deltaTime);
    void render() const;

    bool isActive() const { return active; }
    Vec3 getPosition() const { return position; }
};

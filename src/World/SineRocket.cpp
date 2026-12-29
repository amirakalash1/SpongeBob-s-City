#include "SineRocket.h"
#include "../Core/AudioManager.h"
#include "../Core/Config.h"
#include "../Core/Logger.h"
#include "../Core/PrimitiveDrawer.h"
#include "../Core/TextureManager.h"

#include <cmath>

SineRocket::SineRocket(const Vec3& launchpad)
    : launchpadPosition(launchpad),
      position(launchpad),
      verticalSpeed(Config::ROCKET_VELOCITY),
      active(false),
      timeAlive(0.0f),
      amplitude(Config::ROCKET_AMPLITUDE),
      frequency(Config::ROCKET_FREQUENCY),
      maxHeight(Config::ROCKET_MAX_HEIGHT),
      launchSoundId(-1),
      rocketTextureId(0),
      displayListId(0),
      padDisplayListId(0) {}

SineRocket::~SineRocket() {
    if (displayListId != 0) {
        glDeleteLists(displayListId, 1);
        displayListId = 0;
    }
    if (padDisplayListId != 0) {
        glDeleteLists(padDisplayListId, 1);
        padDisplayListId = 0;
    }
}

void SineRocket::buildLaunchpadDisplayList() {
    if (padDisplayListId != 0) {
        glDeleteLists(padDisplayListId, 1);
    }

    padDisplayListId = glGenLists(1);
    glNewList(padDisplayListId, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Stepped steel launchpad base resting at y = 0
    glColor3f(0.30f, 0.34f, 0.40f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 5.2f, 0.65f, 0, 24, true);
    glColor3f(0.92f, 0.76f, 0.14f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.65f, 0.0f), 4.0f, 0.25f, 0, 24, true);
    glColor3f(0.22f, 0.24f, 0.28f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.90f, 0.0f), 2.8f, 0.30f, 0, 24, true);

    // 4 gantry support towers + horizontal crossbars
    glColor3f(0.55f, 0.58f, 0.62f);
    const float gOff = 3.5f;
    PrimitiveDrawer::drawCube(Vec3( gOff, 2.8f, 0.0f), Vec3(0.42f, 4.4f, 0.42f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(-gOff, 2.8f, 0.0f), Vec3(0.42f, 4.4f, 0.42f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 2.8f,  gOff), Vec3(0.42f, 4.4f, 0.42f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 2.8f, -gOff), Vec3(0.42f, 4.4f, 0.42f), 0, true);

    // Upper gantry braces
    glColor3f(0.82f, 0.22f, 0.18f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 4.7f,  gOff), Vec3(gOff * 2.0f, 0.26f, 0.26f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 4.7f, -gOff), Vec3(gOff * 2.0f, 0.26f, 0.26f), 0, true);
    PrimitiveDrawer::drawCube(Vec3( gOff, 4.7f, 0.0f), Vec3(0.26f, 0.26f, gOff * 2.0f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(-gOff, 4.7f, 0.0f), Vec3(0.26f, 0.26f, gOff * 2.0f), 0, true);

    // Blast deflector shield at bottom
    glColor3f(0.42f, 0.44f, 0.48f);
    PrimitiveDrawer::drawCone(Vec3(0.0f, 0.88f, 0.0f), 1.4f, 0.55f, 0, 16, true);

    glPopAttrib();
    glEndList();
}

void SineRocket::buildDisplayList() {
    if (displayListId != 0) {
        glDeleteLists(displayListId, 1);
    }

    displayListId = glGenLists(1);
    glNewList(displayListId, GL_COMPILE);

    glPushAttrib(GL_CURRENT_BIT);

    // Local rocket aligned along +Y from y=0 to y=6.8
    // Main white metal fuselage
    glColor3f(0.94f, 0.94f, 0.96f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.78f, 4.2f, rocketTextureId, 20, true);

    // Red decorative racing stripes
    glColor3f(0.88f, 0.16f, 0.16f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.6f, 0.0f), 0.81f, 0.45f, 0, 20, true);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 2.9f, 0.0f), 0.81f, 0.55f, 0, 20, true);

    // Pointed red nose cone
    glColor3f(0.90f, 0.14f, 0.14f);
    PrimitiveDrawer::drawCone(Vec3(0.0f, 4.2f, 0.0f), 0.78f, 2.6f, 0, 20, true);

    // Steel rimmed porthole window
    glColor3f(0.28f, 0.30f, 0.34f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 2.0f, 0.68f), 0.36f, 0, 12, 10, true);
    glColor3f(0.32f, 0.84f, 0.98f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 2.0f, 0.75f), 0.28f, 0, 12, 10, true);

    // 4 swept tail fins
    glColor3f(0.85f, 0.18f, 0.18f);
    PrimitiveDrawer::drawCube(Vec3( 0.95f, 0.75f, 0.0f), Vec3(1.0f, 1.5f, 0.16f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(-0.95f, 0.75f, 0.0f), Vec3(1.0f, 1.5f, 0.16f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.75f,  0.95f), Vec3(0.16f, 1.5f, 1.0f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.75f, -0.95f), Vec3(0.16f, 1.5f, 1.0f), 0, true);

    // Thruster nozzle bell
    glColor3f(0.24f, 0.25f, 0.28f);
    PrimitiveDrawer::drawCone(Vec3(0.0f, -0.55f, 0.0f), 0.58f, 0.75f, 0, 16, true);

    glPopAttrib();
    glEndList();
}

void SineRocket::init() {
    TextureManager* tm = TextureManager::getInstance();
    rocketTextureId = tm->loadTexture("assets/textures/rocket.png");

    launchSoundId = AudioManager::getInstance()->loadSound("assets/audio/rocket_launch.wav");

    buildLaunchpadDisplayList();
    buildDisplayList();

    Logger::checkGLError("SineRocket::init");
    Logger::logInfo("SineRocket initialized at launchpad (" +
                    std::to_string(launchpadPosition.x) + ", " +
                    std::to_string(launchpadPosition.y) + ", " +
                    std::to_string(launchpadPosition.z) + ") [vertical sine wave mode]");
}

void SineRocket::launch() {
    position = launchpadPosition;
    timeAlive = 0.0f;
    active = true;

    // One-shot SFX channel: does NOT interrupt ambient music loop!
    if (launchSoundId >= 0) {
        AudioManager::getInstance()->playSFX(launchSoundId, 0.9f);
    }

    Logger::logInfo("SineRocket launched vertically along sine wave trajectory!");
}

void SineRocket::update(float deltaTime) {
    if (!active) {
        return;
    }

    timeAlive += deltaTime;

    // Vertical Sine Wave trajectory:
    //   x(t) = x0 + A * sin(omega * t)
    //   y(t) = y0 + v_y * t
    //   z(t) = z0
    position.x = launchpadPosition.x + amplitude * std::sin(frequency * timeAlive);
    position.y = launchpadPosition.y + verticalSpeed * timeAlive;
    position.z = launchpadPosition.z;

    // Reset cleanly after reaching maxHeight above launchpad
    if ((position.y - launchpadPosition.y) >= maxHeight) {
        active = false;
        position = launchpadPosition;
        timeAlive = 0.0f;
        Logger::logInfo("SineRocket reached maxHeight and reset to launchpad.");
    }
}

void SineRocket::render() const {
    // Ground launchpad
    if (padDisplayListId != 0) {
        glPushMatrix();
        glTranslatef(launchpadPosition.x, 0.0f, launchpadPosition.z);
        glCallList(padDisplayListId);
        glPopMatrix();
    }

    if (displayListId == 0) {
        return;
    }

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);

    if (active) {
        // Tangent vector to vertical sine trajectory:
        //   dx/dt = A * omega * cos(omega * t), dy/dt = v_y, dz/dt = 0
        float vx = amplitude * frequency * std::cos(frequency * timeAlive);
        Vec3 dir = Math::normalize(Vec3(vx, verticalSpeed, 0.0f));
        Vec3 yAxis(0.0f, 1.0f, 0.0f);
        float d = Math::clamp(Math::dot(yAxis, dir), -1.0f, 1.0f);
        if (d < -0.9999f) {
            glRotatef(180.0f, 0.0f, 0.0f, 1.0f);
        } else if (d < 0.9999f) {
            Vec3 axis = Math::cross(yAxis, dir);
            float angleDeg = Math::degrees(std::acos(d));
            glRotatef(angleDeg, axis.x, axis.y, axis.z);
        }
    }

    glCallList(displayListId);

    // Animated glowing thruster flame while ascending
    if (active) {
        float flicker = 0.85f + 0.30f * std::sin(timeAlive * 36.0f);
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);

        // Outer orange flame
        glColor3f(1.0f, 0.48f, 0.08f);
        glPushMatrix();
        glTranslatef(0.0f, -0.45f, 0.0f);
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 0.52f, 2.6f * flicker, 0, 12, true);
        glPopMatrix();

        // Bright yellow inner core
        glColor3f(1.0f, 0.92f, 0.35f);
        glPushMatrix();
        glTranslatef(0.0f, -0.45f, 0.0f);
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 0.28f, 1.5f * flicker, 0, 12, true);
        glPopMatrix();

        glPopAttrib();
    }

    glPopMatrix();
}

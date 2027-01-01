#include "SineRocket.h"
#include "../Core/AudioManager.h"
#include "../Core/Config.h"
#include "../Core/Logger.h"
#include "../Core/PrimitiveDrawer.h"
#include "../Core/TextureManager.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

namespace {

    bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str(), std::ios::binary);
        return f.good();
    }

    // Finds building_aqua.* or rocket.* whether placed in root assets/ or src/assets/
    std::string resolveRocketTextureFile() {
        const std::string prefixes[] = {
            "assets/textures/",
            "../assets/textures/",
            "../../assets/textures/",
            "src/assets/textures/",
            "../src/assets/textures/"
        };
        const std::string names[] = { "building_aqua", "rocket" };
        const std::string exts[] = { ".png", ".jpg", ".jpeg", ".bmp" };

        for (const std::string& name : names) {
            for (const std::string& prefix : prefixes) {
                for (const std::string& ext : exts) {
                    std::string candidate = prefix + name + ext;
                    if (fileExists(candidate)) {
                        return candidate;
                    }
                }
            }
        }
        return "assets/textures/rocket.png";
    }

    std::string resolveAudioFile(const std::string& fileName) {
        const std::string prefixes[] = {
            "assets/audio/",
            "../assets/audio/",
            "../../assets/audio/",
            "src/assets/audio/",
            "../src/assets/audio/"
        };
        for (const std::string& prefix : prefixes) {
            std::string candidate = prefix + fileName;
            if (fileExists(candidate)) {
                return candidate;
            }
        }
        return "assets/audio/" + fileName;
    }

} // namespace

SineRocket::SineRocket(const Vec3& launchpad)
    : launchpadPosition(launchpad),
    position(launchpad),
    verticalSpeed(Config::ROCKET_VELOCITY),
    active(false),
    timeAlive(0.0f),
    idleTime(0.0f),
    trailSpawnTimer(0.0f),
    amplitude(Config::ROCKET_AMPLITUDE),
    frequency(Config::ROCKET_FREQUENCY),
    maxHeight(Config::ROCKET_MAX_HEIGHT),
    launchSoundId(-1),
    rocketTextureId(0),
    displayListId(0),
    padDisplayListId(0) {
}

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

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

    // Brushed metal launchpad material (Lecture 5: specular + shininess)
    const GLfloat padSpec[4] = { 0.55f, 0.58f, 0.62f, 1.0f };
    const GLfloat noEmit[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, padSpec);
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
    glMaterialf(GL_FRONT, GL_SHININESS, 56.0f);

    // Stepped riveted-steel launchpad base resting at y = 0
    glColor3f(0.70f, 0.78f, 0.82f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 5.2f, 0.65f, rocketTextureId, 24, true);
    glColor3f(0.96f, 0.80f, 0.14f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.65f, 0.0f), 4.0f, 0.25f, 0, 24, true);
    glColor3f(0.24f, 0.28f, 0.34f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.90f, 0.0f), 2.8f, 0.30f, 0, 24, true);

    // 4 gantry support towers + horizontal crossbars
    glColor3f(0.78f, 0.84f, 0.86f);
    const float gOff = 3.5f;
    PrimitiveDrawer::drawCube(Vec3(gOff, 2.8f, 0.0f), Vec3(0.42f, 4.4f, 0.42f), rocketTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(-gOff, 2.8f, 0.0f), Vec3(0.42f, 4.4f, 0.42f), rocketTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 2.8f, gOff), Vec3(0.42f, 4.4f, 0.42f), rocketTextureId, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 2.8f, -gOff), Vec3(0.42f, 4.4f, 0.42f), rocketTextureId, true);

    // Upper red safety gantry braces
    glColor3f(0.88f, 0.22f, 0.18f);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 4.7f, gOff), Vec3(gOff * 2.0f, 0.26f, 0.26f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 4.7f, -gOff), Vec3(gOff * 2.0f, 0.26f, 0.26f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(gOff, 4.7f, 0.0f), Vec3(0.26f, 0.26f, gOff * 2.0f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(-gOff, 4.7f, 0.0f), Vec3(0.26f, 0.26f, gOff * 2.0f), 0, true);

    // Blast deflector shield at bottom
    glColor3f(0.42f, 0.45f, 0.50f);
    PrimitiveDrawer::drawCone(Vec3(0.0f, 0.88f, 0.0f), 1.4f, 0.55f, 0, 16, true);

    glDisable(GL_TEXTURE_2D);
    glPopAttrib();
    glEndList();
}

void SineRocket::buildDisplayList() {
    if (displayListId != 0) {
        glDeleteLists(displayListId, 1);
    }

    displayListId = glGenLists(1);
    glNewList(displayListId, GL_COMPILE);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

    // Shiny metallic hull material (Lecture 5: high specular & shininess)
    const GLfloat metalSpec[4] = { 0.82f, 0.86f, 0.90f, 1.0f };
    const GLfloat noEmit[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, metalSpec);
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
    glMaterialf(GL_FRONT, GL_SHININESS, 88.0f);

    // Local rocket aligned along +Y from y=0 to y=6.8
    // Main fuselage using building_aqua.png (pure white vertex color so texture shows cleanly)
    glColor3f(1.0f, 1.0f, 1.0f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.78f, 4.2f, rocketTextureId, 24, true);

    // Vibrant red & yellow racing stripes for crisp contrast against the underwater sky
    glColor3f(0.92f, 0.16f, 0.16f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.55f, 0.0f), 0.82f, 0.42f, 0, 24, true);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 3.05f, 0.0f), 0.82f, 0.50f, 0, 24, true);

    glColor3f(0.98f, 0.84f, 0.16f);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 3.55f, 0.0f), 0.81f, 0.18f, 0, 24, true);
    PrimitiveDrawer::drawCylinder(Vec3(0.0f, 4.05f, 0.0f), 0.80f, 0.16f, 0, 24, true);

    // Pointed red nose cone + bright yellow tip cap
    glColor3f(0.92f, 0.15f, 0.15f);
    PrimitiveDrawer::drawCone(Vec3(0.0f, 4.2f, 0.0f), 0.78f, 2.6f, 0, 24, true);
    glColor3f(1.0f, 0.86f, 0.20f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 6.75f, 0.0f), 0.12f, 0, 10, 8, true);

    // Steel-rimmed porthole windows on front (+Z) and back (-Z)
    glColor3f(0.32f, 0.36f, 0.42f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 2.0f, 0.68f), 0.36f, 0, 14, 10, true);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 2.0f, -0.68f), 0.36f, 0, 14, 10, true);
    glColor3f(0.98f, 0.94f, 0.45f);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 2.0f, 0.75f), 0.27f, 0, 14, 10, true);
    PrimitiveDrawer::drawSphere(Vec3(0.0f, 2.0f, -0.75f), 0.27f, 0, 14, 10, true);

    // 4 swept red tail fins with yellow tips
    glColor3f(0.90f, 0.16f, 0.16f);
    PrimitiveDrawer::drawCube(Vec3(0.98f, 0.75f, 0.0f), Vec3(1.05f, 1.55f, 0.16f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(-0.98f, 0.75f, 0.0f), Vec3(1.05f, 1.55f, 0.16f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.75f, 0.98f), Vec3(0.16f, 1.55f, 1.05f), 0, true);
    PrimitiveDrawer::drawCube(Vec3(0.0f, 0.75f, -0.98f), Vec3(0.16f, 1.55f, 1.05f), 0, true);

    // Thruster nozzle bell
    glColor3f(0.24f, 0.26f, 0.30f);
    PrimitiveDrawer::drawCone(Vec3(0.0f, -0.55f, 0.0f), 0.58f, 0.75f, 0, 16, true);

    glDisable(GL_TEXTURE_2D);
    glPopAttrib();
    glEndList();
}

void SineRocket::init() {
    TextureManager* tm = TextureManager::getInstance();

    std::string rocketTexPath = resolveRocketTextureFile();
    rocketTextureId = tm->loadTexture(rocketTexPath.c_str());

    std::string launchAudioPath = resolveAudioFile("rocket_launch.wav");
    launchSoundId = AudioManager::getInstance()->loadSound(launchAudioPath.c_str());

    buildLaunchpadDisplayList();
    buildDisplayList();

    Logger::checkGLError("SineRocket::init");
    Logger::logInfo("SineRocket initialized (texture=" + rocketTexPath +
        ", audio=" + launchAudioPath + ") [vertical sine wave mode]");
}

void SineRocket::launch() {
    position = launchpadPosition;
    timeAlive = 0.0f;
    trailSpawnTimer = 0.0f;
    trailBubbles.clear();
    active = true;

    // One-shot SFX channel: does NOT interrupt ambient ocean music loop
    if (launchSoundId >= 0) {
        AudioManager::getInstance()->playSFX(launchSoundId, 0.9f);
    }

    Logger::logInfo("SineRocket launched vertically along sine wave trajectory!");
}

void SineRocket::update(float deltaTime) {
    idleTime += deltaTime;

    // Always animate existing underwater exhaust bubbles so they fade smoothly
    for (TrailBubble& b : trailBubbles) {
        b.age += deltaTime;
        b.pos.y += 1.4f * deltaTime;
        b.pos.x += std::sin(idleTime * 4.5f + b.wobblePhase) * 0.45f * deltaTime;
        b.pos.z += std::cos(idleTime * 4.0f + b.wobblePhase) * 0.45f * deltaTime;
        b.radius += 0.22f * deltaTime;
    }
    trailBubbles.erase(
        std::remove_if(trailBubbles.begin(), trailBubbles.end(),
            [](const TrailBubble& b) { return b.age >= b.maxAge; }),
        trailBubbles.end()
    );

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

    // Spawn underwater exhaust bubbles tracing the sine wave curve
    trailSpawnTimer += deltaTime;
    while (trailSpawnTimer >= 0.055f) {
        trailSpawnTimer -= 0.055f;
        TrailBubble b;
        float jitterX = 0.25f * std::sin(timeAlive * 29.0f);
        float jitterZ = 0.25f * std::cos(timeAlive * 23.0f);
        b.pos = Vec3(position.x + jitterX, position.y - 0.55f, position.z + jitterZ);
        b.age = 0.0f;
        b.maxAge = 2.4f;
        b.radius = 0.22f + 0.12f * std::fabs(std::sin(timeAlive * 17.0f));
        b.wobblePhase = timeAlive * 7.0f;
        trailBubbles.push_back(b);
    }

    // Reset cleanly after reaching maxHeight above launchpad
    if ((position.y - launchpadPosition.y) >= maxHeight) {
        active = false;
        position = launchpadPosition;
        timeAlive = 0.0f;
        Logger::logInfo("SineRocket reached maxHeight and reset to launchpad.");
    }
}

void SineRocket::render() const {
    // 1. Ground launchpad + animated pulsing warning beacons on the 4 gantry posts
    if (padDisplayListId != 0) {
        glPushMatrix();
        glTranslatef(launchpadPosition.x, 0.0f, launchpadPosition.z);
        glCallList(padDisplayListId);

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
        float pulseSpeed = active ? 14.0f : 3.2f;
        float pulse = 0.45f + 0.55f * std::sin(idleTime * pulseSpeed);
        const GLfloat beaconEmit[4] = {
            active ? (0.95f * pulse) : (0.90f * pulse),
            active ? (0.20f * pulse) : (0.72f * pulse),
            0.08f,
            1.0f
        };
        const GLfloat zeroEmit[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, beaconEmit);
        glColor3f(active ? 1.0f : 1.0f, active ? 0.25f : 0.85f, 0.15f);

        const float gOff = 3.5f;
        const float beaconY = 5.15f;
        PrimitiveDrawer::drawSphere(Vec3(gOff, beaconY, 0.0f), 0.24f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(-gOff, beaconY, 0.0f), 0.24f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(0.0f, beaconY, gOff), 0.24f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(0.0f, beaconY, -gOff), 0.24f, 0, 10, 8, true);

        glMaterialfv(GL_FRONT, GL_EMISSION, zeroEmit);
        glPopAttrib();
        glPopMatrix();
    }

    if (displayListId == 0) {
        return;
    }

    // 2. Rocket body aligned to the sine wave tangent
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
        }
        else if (d < 0.9999f) {
            Vec3 axis = Math::cross(yAxis, dir);
            float axisLen = Math::length(axis);
            if (axisLen > 1e-5f) {
                float angleDeg = Math::degrees(std::acos(d));
                glRotatef(angleDeg, axis.x / axisLen, axis.y / axisLen, axis.z / axisLen);
            }
        }
    }

    glCallList(displayListId);

    // 3. Animated glowing thruster flame while ascending
    if (active) {
        float flicker = 0.85f + 0.30f * std::sin(timeAlive * 36.0f);
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);

        // Outer orange flame
        glColor3f(1.0f, 0.48f, 0.08f);
        glPushMatrix();
        glTranslatef(0.0f, -0.45f, 0.0f);
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 0.52f, 2.7f * flicker, 0, 14, true);
        glPopMatrix();

        // Bright yellow inner core
        glColor3f(1.0f, 0.94f, 0.38f);
        glPushMatrix();
        glTranslatef(0.0f, -0.45f, 0.0f);
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 0.28f, 1.6f * flicker, 0, 14, true);
        glPopMatrix();

        // Translucent outer exhaust halo
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glColor4f(1.0f, 0.78f, 0.30f, 0.32f);
        glPushMatrix();
        glTranslatef(0.0f, -0.40f, 0.0f);
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 0.0f, 0.0f), 0.78f, 3.4f * flicker, 0, 14, true);
        glPopMatrix();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        glPopAttrib();
    }

    glPopMatrix();

    // 4. Translucent underwater bubble trail tracing the rocket's sine wave path
    if (!trailBubbles.empty()) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        for (const TrailBubble& b : trailBubbles) {
            float life = 1.0f - Math::clamp(b.age / b.maxAge, 0.0f, 1.0f);
            glColor4f(0.84f, 0.97f, 1.0f, 0.58f * life);
            PrimitiveDrawer::drawSphere(b.pos, b.radius, 0, 10, 8, true);
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glPopAttrib();
    }
}
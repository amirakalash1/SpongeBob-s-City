#pragma once

#include "../../Core/CollisionManager.h"
#include "../../Core/LightingManager.h"
#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"

#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>
#include <vector>

class HarborSubmarine {
private:
    enum class CruiseState { Docked, Cruising, Returning };

    struct Bubble {
        Vec3 pos;
        float life = 0.0f;
        float radius = 0.18f;
    };

    // Smooth closed underwater path starting & ending cleanly alongside the pier ramp
    static constexpr int NUM_WAYPOINTS = 7;
    const Vec3 waypoints[NUM_WAYPOINTS] = {
        Vec3(50.0f, 2.5f, -71.5f), // 0: Docked at pier ramp (heading +X)
        Vec3(73.0f, 4.0f, -72.5f), // 1: Pulling out East
        Vec3(85.0f, 6.2f, -82.0f), // 2: South-East harbor turn
        Vec3(68.0f, 7.0f, -90.5f), // 3: Deep outer channel
        Vec3(32.0f, 6.4f, -90.5f), // 4: West outer basin (city & Rocket view)
        Vec3(19.0f, 4.8f, -80.5f), // 5: West harbor curve (Jellyfish Park view)
        Vec3(31.0f, 3.1f, -71.5f)  // 6: Final approach back to pier (+X)
    };

    CruiseState state = CruiseState::Docked;
    float pathT = 0.0f;
    float speedFactor = 0.0f;
    float bobTime = 0.0f;
    float propellerAngle = 0.0f;
    float helmWheelAngle = 0.0f;
    float bankRollDeg = 0.0f;
    bool spotlightOn = true;

    // World transform (pointers passed directly to Camera::attachToTarget)
    Vec3 position;
    Vec3 forward;
    float yawDeg = -90.0f;

    int hullColliderId = -1;
    GLuint hullList = 0;
    GLuint cockpitList = 0;
    GLuint metalTex = 0;

    std::vector<Bubble> bubbles;
    float bubbleSpawnTimer = 0.0f;

    // Closed Catmull-Rom spline evaluation
    Vec3 evalSpline(float t) const {
        float wrapped = t - std::floor(t);
        float scaled = wrapped * NUM_WAYPOINTS;
        int i1 = static_cast<int>(std::floor(scaled)) % NUM_WAYPOINTS;
        float u = scaled - std::floor(scaled);

        int i0 = (i1 + NUM_WAYPOINTS - 1) % NUM_WAYPOINTS;
        int i2 = (i1 + 1) % NUM_WAYPOINTS;
        int i3 = (i1 + 2) % NUM_WAYPOINTS;

        const Vec3& p0 = waypoints[i0];
        const Vec3& p1 = waypoints[i1];
        const Vec3& p2 = waypoints[i2];
        const Vec3& p3 = waypoints[i3];

        float u2 = u * u;
        float u3 = u2 * u;

        return (p1 * 2.0f +
            (p2 - p0) * u +
            (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * u2 +
            (-p0 + p1 * 3.0f - p2 * 3.0f + p3) * u3) * 0.5f;
    }

    // Curved transparent cockpit windshield dome
    static void drawCanopyGlass() {
        const int slices = 22, stacks = 10;
        const float rx = 1.48f, ry = 1.25f, rz = 2.05f;
        glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_CULL_FACE);

        glBegin(GL_QUADS);
        for (int st = 0; st < stacks; ++st) {
            float e0 = (static_cast<float>(st) / stacks) * (MATH_PI * 0.5f);
            float e1 = (static_cast<float>(st + 1) / stacks) * (MATH_PI * 0.5f);
            for (int sl = 0; sl < slices; ++sl) {
                float a0 = (static_cast<float>(sl) / slices) * 2.0f * MATH_PI;
                float a1 = (static_cast<float>(sl + 1) / slices) * 2.0f * MATH_PI;
                auto v = [&](float e, float a) {
                    float ce = std::cos(e), se = std::sin(e);
                    glNormal3f(ce * std::cos(a), se, ce * std::sin(a));
                    glVertex3f(rx * ce * std::cos(a), 0.72f + ry * se, -1.65f + rz * ce * std::sin(a));
                    };
                v(e0, a0); v(e1, a0); v(e1, a1); v(e0, a1);
            }
        }
        glEnd();
        glPopAttrib();
    }

    // Soft fading volumetric beam cone extending forward from the nose headlight when ON
    static void drawSpotlightBeam() {
        const int segs = 20;
        const float rNear = 0.34f, zNear = -8.85f, yNear = -0.35f;
        const float rFar = 4.40f, zFar = -25.0f, yFar = -2.60f;

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POLYGON_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_CULL_FACE);

        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segs; ++i) {
            float a = (static_cast<float>(i) / segs) * 2.0f * MATH_PI;
            float c = std::cos(a), s = std::sin(a);
            glColor4f(1.0f, 0.96f, 0.74f, 0.24f);
            glVertex3f(rNear * c, yNear + rNear * s, zNear);
            glColor4f(1.0f, 0.96f, 0.74f, 0.0f);
            glVertex3f(rFar * c, yFar + rFar * s, zFar);
        }
        glEnd();

        glPopAttrib();
    }

    void updatePoseFromPath(float dt) {
        Vec3 basePos = evalSpline(pathT);
        Vec3 aheadPos = evalSpline(pathT + 0.008f);
        Vec3 horizDir(aheadPos.x - basePos.x, 0.0f, aheadPos.z - basePos.z);
        if (Math::lengthSq(horizDir) > 1e-6f) {
            forward = Math::normalize(horizDir);
        }

        float newYaw = Math::degrees(std::atan2(-forward.x, -forward.z));
        float dYaw = newYaw - yawDeg;
        while (dYaw > 180.0f) dYaw -= 360.0f;
        while (dYaw < -180.0f) dYaw += 360.0f;
        yawDeg = newYaw;

        float yawRate = (dt > 0.0005f) ? (dYaw / dt) : 0.0f;
        float targetWheel = Math::clamp(yawRate * 1.4f, -45.0f, 45.0f);
        float targetBank = Math::clamp(-yawRate * 0.28f, -10.0f, 10.0f);
        helmWheelAngle += (targetWheel - helmWheelAngle) * Math::clamp(dt * 6.0f, 0.0f, 1.0f);
        bankRollDeg += (targetBank - bankRollDeg) * Math::clamp(dt * 4.0f, 0.0f, 1.0f);

        position.x = basePos.x;
        position.y = basePos.y + 0.22f * std::sin(bobTime * 1.6f);
        position.z = basePos.z;
    }

public:
    HarborSubmarine()
        : position(50.0f, 2.5f, -71.5f),
        forward(1.0f, 0.0f, 0.0f) {
    }

    ~HarborSubmarine() {
        if (hullList) glDeleteLists(hullList, 1);
        if (cockpitList) glDeleteLists(cockpitList, 1);
    }

    void init(GLuint metal) {
        metalTex = metal;
        updatePoseFromPath(0.016f);

        // Hull collider at docked berth (disabled automatically while cruising/riding)
        hullColliderId = CollisionManager::getInstance()->addBox(
            Vec3(41.5f, 0.0f, -74.0f), Vec3(58.5f, 5.5f, -69.0f));

        // === 1. REALISTIC METALLIC SUBMARINE HULL ===
        hullList = glGenLists(1);
        glNewList(hullList, GL_COMPILE);
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat steelSpec[4] = { 0.88f, 0.92f, 0.96f, 1.0f };
        const GLfloat bronzeSpec[4] = { 0.92f, 0.78f, 0.40f, 1.0f };
        const GLfloat noEmit[4] = { 0, 0, 0, 1 };

        glMaterialfv(GL_FRONT, GL_SPECULAR, steelSpec);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glMaterialf(GL_FRONT, GL_SHININESS, 88.0f);

        // Rear cylindrical steel hull (z = +0.2 .. +6.8)
        glColor3f(0.42f, 0.48f, 0.54f);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 6.8f);
        glRotatef(-90.0f, 1, 0, 0);
        PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 1.75f, 6.6f, metalTex, 24, true);
        glPopMatrix();

        // Forward lower armored deck & tapered bow (below eye height y=1.2)
        glColor3f(0.46f, 0.52f, 0.58f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, -0.35f, -2.2f), Vec3(3.10f, 1.95f, 5.2f), metalTex, true);
        glPushMatrix();
        glTranslatef(0.0f, -0.42f, -4.5f);
        glRotatef(-90.0f, 1, 0, 0);
        PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 1.28f, 3.0f, metalTex, 20, true);
        glPopMatrix();
        glColor3f(0.54f, 0.60f, 0.66f);
        PrimitiveDrawer::drawSphere(Vec3(0.0f, -0.42f, -7.5f), 1.28f, metalTex, 20, 14, true);

        // Tapered steel tail cone
        glColor3f(0.38f, 0.44f, 0.50f);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 6.8f);
        glRotatef(90.0f, 1, 0, 0);
        PrimitiveDrawer::drawCone(Vec3(0, 0, 0), 1.75f, 3.5f, metalTex, 20, true);
        glPopMatrix();

        // Brushed-aluminum reinforcement armor rings
        glColor3f(0.68f, 0.74f, 0.80f);
        for (float zRing : { 1.0f, 3.2f, 5.4f }) {
            glPushMatrix();
            glTranslatef(0.0f, 0.0f, zRing + 0.16f);
            glRotatef(-90.0f, 1, 0, 0);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 1.84f, 0.32f, metalTex, 24, true);
            glPopMatrix();
        }

        // Side armored ballast tanks & steel diving fins
        glColor3f(0.30f, 0.36f, 0.42f);
        PrimitiveDrawer::drawCube(Vec3(-1.68f, -0.45f, 1.2f), Vec3(0.45f, 0.85f, 8.8f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(1.68f, -0.45f, 1.2f), Vec3(0.45f, 0.85f, 8.8f), metalTex, true);

        glColor3f(0.56f, 0.62f, 0.68f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, -0.25f, -5.0f), Vec3(5.2f, 0.18f, 1.15f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.00f, 9.6f), Vec3(4.8f, 0.20f, 1.35f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.00f, 9.6f), Vec3(0.20f, 4.2f, 1.35f), metalTex, true);

        // Tall metallic conning tower behind cockpit + periscope
        glColor3f(0.40f, 0.46f, 0.52f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 2.35f, 2.6f), Vec3(1.85f, 2.1f, 3.6f), metalTex, true);
        glColor3f(0.62f, 0.68f, 0.74f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 3.40f, 3.2f), 0.68f, 0.25f, metalTex, 14, true);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 3.40f, 1.8f), 0.14f, 2.1f, metalTex, 10, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 5.45f, 1.50f), Vec3(0.36f, 0.30f, 0.76f), metalTex, true);

        // Slender canopy frame ribs
        glColor3f(0.58f, 0.64f, 0.70f);
        PrimitiveDrawer::drawCube(Vec3(-1.42f, 1.35f, -2.55f), Vec3(0.12f, 1.25f, 0.12f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(1.42f, 1.35f, -2.55f), Vec3(0.12f, 1.25f, 0.12f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 1.96f, -2.62f), Vec3(2.90f, 0.12f, 0.16f), metalTex, true);

        // Bronze propeller hub housing
        glMaterialfv(GL_FRONT, GL_SPECULAR, bronzeSpec);
        glMaterialf(GL_FRONT, GL_SHININESS, 96.0f);
        glColor3f(0.76f, 0.58f, 0.24f);
        PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.0f, 10.35f), 0.48f, metalTex, 12, 10, true);

        // Port red & starboard green navigation lights (nose headlight lens is rendered dynamically below)
        const GLfloat redEmit[4] = { 0.9f, 0.12f, 0.12f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, redEmit);
        glColor3f(1.0f, 0.2f, 0.2f);
        PrimitiveDrawer::drawSphere(Vec3(-2.62f, -0.25f, -5.0f), 0.16f, 0, 8, 6, true);

        const GLfloat grnEmit[4] = { 0.12f, 0.9f, 0.30f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, grnEmit);
        glColor3f(0.2f, 1.0f, 0.4f);
        PrimitiveDrawer::drawSphere(Vec3(2.62f, -0.25f, -5.0f), 0.16f, 0, 8, 6, true);

        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glPopAttrib();
        glEndList();

        // === 2. COCKPIT DASHBOARD & CAPTAIN'S SEAT ===
        cockpitList = glGenLists(1);
        glNewList(cockpitList, GL_COMPILE);
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat noEmit2[4] = { 0, 0, 0, 1 };
        glMaterialfv(GL_FRONT, GL_SPECULAR, steelSpec);
        glMaterialf(GL_FRONT, GL_SHININESS, 64.0f);

        // Armored metal dashboard console
        glColor3f(0.22f, 0.26f, 0.30f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.42f, -3.00f), Vec3(2.55f, 0.56f, 0.72f), metalTex, true);

        // Glowing green sonar screen & instrument dials
        const GLfloat sonarEmit[4] = { 0.10f, 0.72f, 0.38f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, sonarEmit);
        glColor3f(0.18f, 0.95f, 0.52f);
        PrimitiveDrawer::drawCube(Vec3(0.70f, 0.56f, -2.62f), Vec3(0.55f, 0.32f, 0.06f), 0, true);

        const GLfloat cyanEmit[4] = { 0.12f, 0.55f, 0.85f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, cyanEmit);
        glColor3f(0.24f, 0.84f, 1.00f);
        PrimitiveDrawer::drawSphere(Vec3(-0.72f, 0.56f, -2.63f), 0.14f, 0, 10, 8, true);

        const GLfloat warnEmit[4] = { 0.85f, 0.24f, 0.14f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, warnEmit);
        glColor3f(1.0f, 0.35f, 0.20f);
        PrimitiveDrawer::drawSphere(Vec3(-0.42f, 0.56f, -2.63f), 0.10f, 0, 10, 8, true);

        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit2);

        // Rearview mirror metal housing
        glColor3f(0.32f, 0.36f, 0.42f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 1.68f, -2.80f), Vec3(1.16f, 0.44f, 0.08f), metalTex, true);

        // Captain's leather-and-steel seat
        glColor3f(0.34f, 0.18f, 0.14f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.25f, -0.55f), Vec3(1.15f, 0.30f, 0.95f), 0, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.95f, -0.05f), Vec3(1.15f, 1.25f, 0.24f), 0, true);

        glPopAttrib();
        glEndList();
    }

    void startCruise() {
        state = CruiseState::Cruising;
        CollisionManager::getInstance()->setBoxActive(hullColliderId, false);
    }

    void returnToDock() {
        if (state == CruiseState::Docked) return;
        state = CruiseState::Returning;
    }

    bool toggleSpotlight() {
        spotlightOn = !spotlightOn;
        LightingManager::getInstance()->enableLight("Zone4_Harbor_Spotlight", spotlightOn);
        return spotlightOn;
    }

    bool isSpotlightOn() const { return spotlightOn; }

    void update(float dt) {
        bobTime += dt;

        if (state == CruiseState::Cruising) {
            speedFactor += (1.0f - speedFactor) * Math::clamp(dt * 1.8f, 0.0f, 1.0f);
            pathT += 0.032f * speedFactor * dt;
            if (pathT >= 1.0f) pathT -= 1.0f;
        }
        else if (state == CruiseState::Returning) {
            float remaining = (pathT > 0.001f) ? (1.0f - pathT) : 0.0f;
            float step = 0.055f * dt;
            if (remaining <= step || pathT < 0.01f) {
                pathT = 0.0f;
                speedFactor = 0.0f;
                state = CruiseState::Docked;
                CollisionManager::getInstance()->setBoxActive(hullColliderId, true);
            }
            else {
                speedFactor = 1.0f;
                pathT += step;
                if (pathT >= 1.0f) pathT -= 1.0f;
            }
        }
        else {
            speedFactor *= Math::clamp(1.0f - dt * 3.0f, 0.0f, 1.0f);
        }

        updatePoseFromPath(dt);

        propellerAngle += (90.0f + 560.0f * speedFactor) * dt;
        if (propellerAngle >= 360.0f) propellerAngle -= 360.0f;

        if (speedFactor > 0.15f) {
            bubbleSpawnTimer += dt;
            if (bubbleSpawnTimer >= 0.08f && bubbles.size() < 28) {
                bubbleSpawnTimer = 0.0f;
                Bubble b;
                b.pos = position - forward * 10.6f + Vec3(0.25f * std::sin(bobTime * 9.0f), -0.1f, 0.25f * std::cos(bobTime * 7.0f));
                b.life = 1.8f;
                b.radius = 0.14f + 0.10f * std::fabs(std::sin(bobTime * 5.0f));
                bubbles.push_back(b);
            }
        }
        for (size_t i = 0; i < bubbles.size();) {
            bubbles[i].pos.y += 1.6f * dt;
            bubbles[i].life -= dt;
            if (bubbles[i].life <= 0.0f) {
                bubbles[i] = bubbles.back();
                bubbles.pop_back();
            }
            else {
                ++i;
            }
        }

        // Keep GL_LIGHT5 inside cockpit & GL_LIGHT6 nose Spotlight aimed along submarineForward
        LightingManager* lm = LightingManager::getInstance();
        lm->setLightPosition("Zone4_Harbor_Submarine",
            Vec4(position.x, position.y + 1.1f, position.z, 1.0f));

        Vec3 spotPos = position + forward * 8.9f + Vec3(0.0f, -0.35f, 0.0f);
        Vec3 spotDir = Math::normalize(forward + Vec3(0.0f, -0.14f, 0.0f));
        lm->setLightPosition("Zone4_Harbor_Spotlight", Vec4(spotPos.x, spotPos.y, spotPos.z, 1.0f));
        lm->setSpotlight("Zone4_Harbor_Spotlight", spotDir, 32.0f, 10.0f);
        lm->enableLight("Zone4_Harbor_Spotlight", spotlightOn);
    }

    void renderOpaque() const {
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);
        const GLfloat brassSpec[4] = { 0.92f, 0.80f, 0.42f, 1.0f };
        const GLfloat noEmit[4] = { 0, 0, 0, 1 };

        glPushMatrix();
        glTranslatef(position.x, position.y, position.z);
        glRotatef(yawDeg, 0, 1, 0);
        glRotatef(bankRollDeg, 0, 0, 1);

        if (hullList) glCallList(hullList);
        if (cockpitList) glCallList(cockpitList);

        // Dynamic nose headlight lens + dashboard spotlight indicator (reflects spotlightOn ON/OFF!)
        if (spotlightOn) {
            const GLfloat headEmit[4] = { 0.98f, 0.94f, 0.68f, 1.0f };
            glMaterialfv(GL_FRONT, GL_EMISSION, headEmit);
            glColor3f(1.0f, 0.98f, 0.82f);
        }
        else {
            glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
            glColor3f(0.24f, 0.28f, 0.32f);
        }
        PrimitiveDrawer::drawSphere(Vec3(0.0f, -0.35f, -8.78f), 0.34f, 0, 12, 10, true);
        // Center dashboard spotlight status lamp
        PrimitiveDrawer::drawSphere(Vec3(0.0f, 0.56f, -2.63f), 0.11f, 0, 10, 8, true);

        // Animated brass & steel steering helm wheel
        glMaterialfv(GL_FRONT, GL_SPECULAR, brassSpec);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glMaterialf(GL_FRONT, GL_SHININESS, 92.0f);

        glPushMatrix();
        glTranslatef(0.0f, 0.84f, -2.52f);
        glRotatef(helmWheelAngle, 0, 0, 1);
        glColor3f(0.78f, 0.62f, 0.26f);
        PrimitiveDrawer::drawCube(Vec3(0, 0, 0), Vec3(0.86f, 0.07f, 0.07f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0, 0, 0), Vec3(0.07f, 0.86f, 0.07f), metalTex, true);
        glRotatef(45.0f, 0, 0, 1);
        PrimitiveDrawer::drawCube(Vec3(0, 0, 0), Vec3(0.86f, 0.06f, 0.06f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0, 0, 0), Vec3(0.06f, 0.86f, 0.06f), metalTex, true);
        glColor3f(0.55f, 0.60f, 0.66f);
        PrimitiveDrawer::drawSphere(Vec3(0, 0, 0), 0.12f, metalTex, 10, 8, true);
        glPopMatrix();

        // Spinning 4-blade bronze stern propeller
        glColor3f(0.80f, 0.62f, 0.24f);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 10.55f);
        glRotatef(propellerAngle, 0, 0, 1);
        PrimitiveDrawer::drawCube(Vec3(0, 0, 0), Vec3(3.1f, 0.36f, 0.10f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0, 0, 0), Vec3(0.36f, 3.1f, 0.10f), metalTex, true);
        glPopMatrix();

        glPopMatrix();
        glPopAttrib();
    }

    void renderMirrors() const {
        Vec3 mirrorPos = position + forward * 2.74f + Vec3(0.0f, 1.68f, 0.0f);
        Vec3 mirrorNormal = -forward;

        PrimitiveDrawer::drawPlanarMirror(mirrorPos, mirrorNormal, 1.04f, 0.34f, [this]() {
            glPushMatrix();
            glTranslatef(position.x, position.y, position.z);
            glRotatef(yawDeg, 0, 1, 0);
            glRotatef(bankRollDeg, 0, 0, 1);
            if (cockpitList) glCallList(cockpitList);
            if (hullList) glCallList(hullList);
            glPopMatrix();
            });
    }

    void renderTransparent() const {
        glPushAttrib(GL_CURRENT_BIT);

        glPushMatrix();
        glTranslatef(position.x, position.y, position.z);
        glRotatef(yawDeg, 0, 1, 0);
        glRotatef(bankRollDeg, 0, 0, 1);

        // Soft underwater volumetric spotlight beam when ON
        if (spotlightOn) {
            drawSpotlightBeam();
        }

        // Sleek tinted panoramic glass canopy dome & side portholes
        glColor4f(0.42f, 0.86f, 0.98f, 0.22f);
        drawCanopyGlass();

        glColor4f(0.36f, 0.82f, 0.98f, 0.42f);
        PrimitiveDrawer::drawSphere(Vec3(-1.72f, 0.35f, 2.2f), 0.44f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(1.72f, 0.35f, 2.2f), 0.44f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(-1.72f, 0.35f, 4.4f), 0.44f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(1.72f, 0.35f, 4.4f), 0.44f, 0, 10, 8, true);
        glPopMatrix();

        // Trailing translucent stern bubbles while cruising
        for (const auto& b : bubbles) {
            float alpha = Math::clamp(b.life / 1.8f, 0.0f, 1.0f) * 0.55f;
            glColor4f(0.76f, 0.95f, 1.0f, alpha);
            PrimitiveDrawer::drawSphere(b.pos, b.radius, 0, 8, 6, true);
        }

        glPopAttrib();
    }

    bool isNearEntry(const Vec3& camPos) const {
        float dxSub = camPos.x - position.x, dzSub = camPos.z - position.z;
        float dxRamp = camPos.x - 50.0f, dzRamp = camPos.z - (-67.5f);
        return (dxSub * dxSub + dzSub * dzSub) <= (11.0f * 11.0f) ||
            (dxRamp * dxRamp + dzRamp * dzRamp) <= (6.0f * 6.0f);
    }

    Vec3* getPositionPtr() { return &position; }
    Vec3* getForwardPtr() { return &forward; }
    Vec3 getPosition() const { return position; }
    Vec3 getForward() const { return forward; }
};
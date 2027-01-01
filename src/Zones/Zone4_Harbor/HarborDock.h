#pragma once

#include "../../Core/CollisionManager.h"
#include "../../Core/LightingManager.h"
#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"

#include <GL/freeglut.h>

#include <cmath>

class HarborDock {
private:
    Vec3 center;
    GLuint dockList = 0;
    GLuint woodTex = 0, metalTex = 0, rockTex = 0;
    bool lanternOn = true;

    // 4 channel marker buoys outlining the submarine's predefined cruise path
    Vec3 buoyPositions[4] = {
        Vec3(73.0f, 0.0f, -72.5f),
        Vec3(85.0f, 0.0f, -82.0f),
        Vec3(32.0f, 0.0f, -90.5f),
        Vec3(19.0f, 0.0f, -80.5f)
    };

public:
    HarborDock(const Vec3& pos) : center(pos) {}

    ~HarborDock() {
        if (dockList) glDeleteLists(dockList, 1);
    }

    void init(GLuint wood, GLuint metal, GLuint rock) {
        woodTex = wood;
        metalTex = metal;
        rockTex = rock;

        // Low collider under deck so camera walks smoothly across planks & boarding ramp
        CollisionManager::getInstance()->addBox(
            center + Vec3(-4.0f, -0.5f, -15.5f), center + Vec3(4.0f, 0.35f, 15.0f));

        dockList = glGenLists(1);
        glNewList(dockList, GL_COMPILE);
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat woodSpec[4] = { 0.14f, 0.12f, 0.10f, 1.0f };
        const GLfloat noEmit[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT, GL_SPECULAR, woodSpec);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glMaterialf(GL_FRONT, GL_SHININESS, 14.0f);

        // 1. Weathered wooden pier deck
        for (int i = 0; i < 16; ++i) {
            float zOff = 14.2f - i * 1.95f;
            float shade = (i % 2 == 0) ? 1.0f : 0.90f;
            glColor3f(0.56f * shade, 0.39f * shade, 0.23f * shade);
            PrimitiveDrawer::drawCube(center + Vec3(0.0f, 0.45f, zOff), Vec3(8.0f, 0.28f, 1.82f), woodTex, true);
        }

        // Side structural beams & vertical pilings anchored in seabed
        glColor3f(0.38f, 0.26f, 0.15f);
        PrimitiveDrawer::drawCube(center + Vec3(-3.8f, 0.20f, -0.4f), Vec3(0.36f, 0.35f, 31.0f), woodTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(3.8f, 0.20f, -0.4f), Vec3(0.36f, 0.35f, 31.0f), woodTex, true);

        for (int i = 0; i < 6; ++i) {
            float zOff = 13.5f - i * 5.6f;
            PrimitiveDrawer::drawCylinder(center + Vec3(-3.65f, -0.6f, zOff), 0.36f, 2.25f, woodTex, 10, true);
            PrimitiveDrawer::drawCylinder(center + Vec3(3.65f, -0.6f, zOff), 0.36f, 2.25f, woodTex, 10, true);
        }

        // Iron mooring cleats & rope side guardrails
        glColor3f(0.30f, 0.34f, 0.38f);
        for (int i = 0; i < 4; ++i) {
            float zOff = 12.0f - i * 8.4f;
            PrimitiveDrawer::drawCylinder(center + Vec3(-3.65f, 1.65f, zOff), 0.26f, 0.22f, metalTex, 10, true);
            PrimitiveDrawer::drawCylinder(center + Vec3(3.65f, 1.65f, zOff), 0.26f, 0.22f, metalTex, 10, true);
        }
        glColor3f(0.72f, 0.62f, 0.42f);
        PrimitiveDrawer::drawCube(center + Vec3(-3.65f, 1.48f, -0.5f), Vec3(0.12f, 0.12f, 26.0f), 0, true);
        PrimitiveDrawer::drawCube(center + Vec3(3.65f, 1.48f, -0.5f), Vec3(0.12f, 0.12f, 26.0f), 0, true);

        // Harbor cargo crates & steel barrel on deck edges
        glColor3f(0.62f, 0.42f, 0.22f);
        PrimitiveDrawer::drawCube(center + Vec3(-2.6f, 1.25f, 6.5f), Vec3(1.45f, 1.35f, 1.45f), woodTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(-2.3f, 2.48f, 6.5f), Vec3(1.10f, 1.10f, 1.10f), woodTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(2.6f, 1.25f, 1.5f), Vec3(1.50f, 1.35f, 1.65f), woodTex, true);

        glColor3f(0.32f, 0.44f, 0.52f);
        PrimitiveDrawer::drawCylinder(center + Vec3(2.6f, 0.60f, -4.5f), 0.55f, 1.45f, metalTex, 14, true);

        // Boarding ramp extending to submarine berth
        glColor3f(0.50f, 0.35f, 0.19f);
        PrimitiveDrawer::drawCube(center + Vec3(0.0f, 0.52f, -16.8f), Vec3(4.2f, 0.22f, 3.0f), woodTex, true);
        glColor3f(0.42f, 0.48f, 0.54f);
        PrimitiveDrawer::drawCube(center + Vec3(0.0f, 0.68f, -18.25f), Vec3(4.4f, 0.26f, 0.24f), metalTex, true);

        // Tall iron harbor lantern post & switch box housing (globe rendered dynamically in renderOpaque)
        const GLfloat metalSpec[4] = { 0.72f, 0.76f, 0.82f, 1.0f };
        glMaterialfv(GL_FRONT, GL_SPECULAR, metalSpec);
        glMaterialf(GL_FRONT, GL_SHININESS, 64.0f);

        glColor3f(0.24f, 0.28f, 0.32f);
        PrimitiveDrawer::drawCylinder(center + Vec3(3.5f, 0.55f, -11.5f), 0.20f, 6.8f, metalTex, 12, true);
        PrimitiveDrawer::drawCube(center + Vec3(2.7f, 7.25f, -11.5f), Vec3(1.8f, 0.18f, 0.18f), metalTex, true);
        // Switch box mounted on the pole at eye level
        PrimitiveDrawer::drawCube(center + Vec3(3.26f, 2.15f, -11.5f), Vec3(0.28f, 0.52f, 0.36f), metalTex, true);

        // Underwater anchor weights for the 4 channel marker buoys
        glColor3f(0.42f, 0.46f, 0.50f);
        for (int i = 0; i < 4; ++i) {
            PrimitiveDrawer::drawCylinder(buoyPositions[i], 0.85f, 0.55f, rockTex, 10, true);
            glColor3f(0.28f, 0.32f, 0.36f);
            PrimitiveDrawer::drawCylinder(buoyPositions[i] + Vec3(0.0f, 0.5f, 0.0f), 0.08f, 3.8f, metalTex, 8, true);
            glColor3f(0.42f, 0.46f, 0.50f);
        }

        glPopAttrib();
        glEndList();
    }

    void renderOpaque(float time) const {
        if (dockList) glCallList(dockList);

        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);
        const GLfloat noEmit[4] = { 0, 0, 0, 1 };
        const GLfloat metalSpec[4] = { 0.78f, 0.82f, 0.88f, 1.0f };
        glMaterialfv(GL_FRONT, GL_SPECULAR, metalSpec);
        glMaterialf(GL_FRONT, GL_SHININESS, 64.0f);

        // Interactive dock lantern globe (glows warmly when ON, muted glass when OFF)
        if (lanternOn) {
            const GLfloat lanternEmit[4] = { 0.90f, 0.76f, 0.28f, 1.0f };
            glMaterialfv(GL_FRONT, GL_EMISSION, lanternEmit);
            glColor3f(1.0f, 0.92f, 0.50f);
        }
        else {
            glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
            glColor3f(0.32f, 0.36f, 0.40f);
        }
        PrimitiveDrawer::drawSphere(center + Vec3(2.1f, 6.95f, -11.5f), 0.52f, 0, 12, 10, true);

        // Pole switch indicator LED (Green = ON, Red = OFF)
        if (lanternOn) {
            const GLfloat onEmit[4] = { 0.12f, 0.82f, 0.30f, 1.0f };
            glMaterialfv(GL_FRONT, GL_EMISSION, onEmit);
            glColor3f(0.22f, 0.96f, 0.42f);
        }
        else {
            const GLfloat offEmit[4] = { 0.82f, 0.14f, 0.12f, 1.0f };
            glMaterialfv(GL_FRONT, GL_EMISSION, offEmit);
            glColor3f(0.96f, 0.24f, 0.20f);
        }
        PrimitiveDrawer::drawSphere(center + Vec3(3.10f, 2.22f, -11.5f), 0.11f, 0, 10, 8, true);

        // Bobbing metallic channel buoys with pulsing beacon lights along the submarine path
        for (int i = 0; i < 4; ++i) {
            float bobY = 4.2f + 0.35f * std::sin(time * 1.8f + i * 1.4f);
            Vec3 bp(buoyPositions[i].x, bobY, buoyPositions[i].z);

            glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
            glColor3f(0.50f, 0.56f, 0.62f);
            PrimitiveDrawer::drawCylinder(bp, 0.58f, 1.25f, metalTex, 12, true);
            PrimitiveDrawer::drawCone(bp + Vec3(0.0f, 1.25f, 0.0f), 0.58f, 0.95f, metalTex, 12, true);

            float pulse = 0.55f + 0.45f * std::sin(time * 3.2f + i * 1.7f);
            if (i % 2 == 0) {
                const GLfloat gEmit[4] = { 0.10f * pulse, 0.75f * pulse, 0.45f * pulse, 1.0f };
                glMaterialfv(GL_FRONT, GL_EMISSION, gEmit);
                glColor3f(0.20f, 0.95f, 0.60f);
            }
            else {
                const GLfloat rEmit[4] = { 0.85f * pulse, 0.25f * pulse, 0.12f * pulse, 1.0f };
                glMaterialfv(GL_FRONT, GL_EMISSION, rEmit);
                glColor3f(0.98f, 0.38f, 0.22f);
            }
            PrimitiveDrawer::drawSphere(bp + Vec3(0.0f, 2.30f, 0.0f), 0.28f, 0, 10, 8, true);
        }

        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glPopAttrib();
    }

    bool isNearLantern(const Vec3& camPos) const {
        Vec3 polePos = center + Vec3(3.5f, 0.0f, -11.5f);
        float dx = camPos.x - polePos.x;
        float dz = camPos.z - polePos.z;
        return (dx * dx + dz * dz) <= (4.8f * 4.8f);
    }

    bool toggleLantern() {
        lanternOn = !lanternOn;
        LightingManager::getInstance()->enableLight("Zone4_Harbor_Dock", lanternOn);
        return lanternOn;
    }

    bool isLanternOn() const { return lanternOn; }
    Vec3 getLightPos() const { return center + Vec3(2.1f, 7.2f, -11.5f); }
    Vec3 getDisembarkPos() const { return center + Vec3(0.0f, 2.4f, -13.5f); }
};
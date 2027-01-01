#pragma once
#pragma once

#include "../../Core/CollisionManager.h"
#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"

#include <GL/freeglut.h>

#include <cmath>

class ParkFerrisWheel {
private:
    Vec3 center;
    float angle = 0.0f;
    bool running = true;

    GLuint baseList = 0;
    GLuint rockTex = 0, metalTex = 0;

    static void drawCircularRim(float innerR, float outerR, float zOff) {
        const int segs = 32;
        glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_CULL_FACE);

        glBegin(GL_QUAD_STRIP);
        glNormal3f(0.0f, 0.0f, zOff >= 0.0f ? 1.0f : -1.0f);
        for (int i = 0; i <= segs; ++i) {
            float a = (static_cast<float>(i) / segs) * 2.0f * MATH_PI;
            float c = std::cos(a), s = std::sin(a);
            glVertex3f(innerR * c, innerR * s, zOff);
            glVertex3f(outerR * c, outerR * s, zOff);
        }
        glEnd();
        glPopAttrib();
    }

public:
    ParkFerrisWheel(const Vec3& pos) : center(pos) {}

    ~ParkFerrisWheel() {
        if (baseList) glDeleteLists(baseList, 1);
    }

    void init(GLuint rock, GLuint metal) {
        rockTex = rock;
        metalTex = metal;

        CollisionManager::getInstance()->addBox(
            center + Vec3(-4.2f, 0.0f, -3.6f), center + Vec3(4.2f, 2.2f, 3.6f));

        baseList = glGenLists(1);
        glNewList(baseList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT);

        // Platform base
        glColor3f(0.44f, 0.50f, 0.56f);
        PrimitiveDrawer::drawCylinder(center, 4.6f, 0.8f, rockTex, 20, true);
        glColor3f(0.24f, 0.66f, 0.82f);
        PrimitiveDrawer::drawCylinder(center + Vec3(0.0f, 0.8f, 0.0f), 4.0f, 0.25f, metalTex, 20, true);

        // Twin A-frame steel legs supporting hub at y = 10.0
        glColor3f(0.84f, 0.86f, 0.90f);
        for (float zSide : { -1.9f, 1.9f }) {
            glPushMatrix();
            glTranslatef(center.x - 3.2f, center.y + 0.8f, center.z + zSide);
            glRotatef(-20.0f, 0, 0, 1);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.28f, 9.8f, metalTex, 10, true);
            glPopMatrix();

            glPushMatrix();
            glTranslatef(center.x + 3.2f, center.y + 0.8f, center.z + zSide);
            glRotatef(20.0f, 0, 0, 1);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.28f, 9.8f, metalTex, 10, true);
            glPopMatrix();
        }

        glPopAttrib();
        glEndList();
    }

    void update(float dt) {
        if (!running) return;
        angle += 22.0f * dt;
        if (angle >= 360.0f) angle -= 360.0f;
    }

    void renderOpaque() const {
        if (baseList) glCallList(baseList);

        const float wheelR = 6.2f;
        const Vec3 colors[6] = {
            Vec3(0.96f, 0.40f, 0.76f), Vec3(0.22f, 0.82f, 0.96f),
            Vec3(0.96f, 0.82f, 0.22f), Vec3(0.42f, 0.88f, 0.44f),
            Vec3(0.96f, 0.54f, 0.20f), Vec3(0.74f, 0.44f, 0.96f)
        };

        glPushAttrib(GL_CURRENT_BIT);
        glPushMatrix();
        glTranslatef(center.x, center.y + 10.0f, center.z);

        // Central axle & hub cap
        glColor3f(0.82f, 0.84f, 0.88f);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, -2.1f);
        glRotatef(90.0f, 1, 0, 0);
        PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.45f, 4.2f, metalTex, 12, true);
        glPopMatrix();

        glRotatef(angle, 0, 0, 1);

        // Complete double circular outer wheel rims + inner bracing ring
        glColor3f(0.92f, 0.94f, 0.98f);
        drawCircularRim(wheelR - 0.26f, wheelR + 0.12f, -1.2f);
        drawCircularRim(wheelR - 0.26f, wheelR + 0.12f, 1.2f);
        glColor3f(0.32f, 0.76f, 0.90f);
        drawCircularRim(wheelR * 0.52f, wheelR * 0.57f, -1.2f);
        drawCircularRim(wheelR * 0.52f, wheelR * 0.57f, 1.2f);

        // 6 spokes + upright colorful cabins
        for (int i = 0; i < 6; ++i) {
            float deg = i * 60.0f;
            glPushMatrix();
            glRotatef(deg, 0, 0, 1);

            glColor3f(0.90f, 0.92f, 0.96f);
            PrimitiveDrawer::drawCube(Vec3(wheelR * 0.5f, 0.0f, -1.2f), Vec3(wheelR, 0.18f, 0.18f), metalTex, true);
            PrimitiveDrawer::drawCube(Vec3(wheelR * 0.5f, 0.0f, 1.2f), Vec3(wheelR, 0.18f, 0.18f), metalTex, true);

            // Counter-rotated cabin so passengers stay upright
            glPushMatrix();
            glTranslatef(wheelR, 0.0f, 0.0f);
            glRotatef(-(angle + deg), 0, 0, 1);

            // Hanger bar
            glColor3f(0.84f, 0.86f, 0.90f);
            PrimitiveDrawer::drawCube(Vec3(0.0f, 0.0f, 0.0f), Vec3(0.18f, 0.22f, 2.45f), metalTex, true);
            PrimitiveDrawer::drawCube(Vec3(0.0f, -0.35f, -0.85f), Vec3(0.14f, 0.75f, 0.14f), metalTex, true);
            PrimitiveDrawer::drawCube(Vec3(0.0f, -0.35f, 0.85f), Vec3(0.14f, 0.75f, 0.14f), metalTex, true);

            // Colorful cabin bucket + canopy roof
            const Vec3& c = colors[i];
            glColor3f(c.x, c.y, c.z);
            PrimitiveDrawer::drawCube(Vec3(0.0f, -1.15f, 0.0f), Vec3(1.55f, 0.95f, 1.95f), 0, true);
            glColor3f(c.x * 0.82f, c.y * 0.82f, c.z * 0.82f);
            PrimitiveDrawer::drawCube(Vec3(0.0f, -0.08f, 0.0f), Vec3(1.65f, 0.18f, 2.05f), 0, true);

            glPopMatrix();
            glPopMatrix();
        }

        glPopMatrix();
        glPopAttrib();
    }

    bool toggleRunning() {
        running = !running;
        return running;
    }

    bool isRunning() const { return running; }
};
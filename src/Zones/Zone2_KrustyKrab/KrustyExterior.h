#pragma once
#pragma once

#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

#include <GL/freeglut.h>

#include <cmath>

class KrustyExterior {
private:
    GLuint exteriorList = 0;
    GLuint woodTex = 0, metalTex = 0;

    // Sculpted curved wooden lobster-trap barrel roof running along local Z (-10.6 .. +12.6)
    void drawLobsterTrapRoof() const {
        const int segs = 18;
        const float halfW = 10.6f;
        const float archH = 5.4f;
        const float yBase = 8.4f;
        const float zFront = -10.6f;
        const float zBack = 12.6f;

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POLYGON_BIT);
        glDisable(GL_CULL_FACE);
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(woodTex);

        // 1. Curved barrel-vault wooden roof shell
        glColor3f(0.84f, 0.56f, 0.36f);
        glBegin(GL_QUADS);
        for (int i = 0; i < segs; ++i) {
            float t0 = static_cast<float>(i) / segs;
            float t1 = static_cast<float>(i + 1) / segs;
            float a0 = t0 * MATH_PI;
            float a1 = t1 * MATH_PI;

            float x0 = halfW * std::cos(a0), y0 = yBase + archH * std::sin(a0);
            float x1 = halfW * std::cos(a1), y1 = yBase + archH * std::sin(a1);
            Vec3 n0 = Math::normalize(Vec3(archH * std::cos(a0), halfW * std::sin(a0), 0.0f));
            Vec3 n1 = Math::normalize(Vec3(archH * std::cos(a1), halfW * std::sin(a1), 0.0f));

            glNormal3fv(Math::valuePtr(n0)); glTexCoord2f(t0 * 6.0f, 0.0f); glVertex3f(x0, y0, zFront);
            glNormal3fv(Math::valuePtr(n1)); glTexCoord2f(t1 * 6.0f, 0.0f); glVertex3f(x1, y1, zFront);
            glNormal3fv(Math::valuePtr(n1)); glTexCoord2f(t1 * 6.0f, 4.0f); glVertex3f(x1, y1, zBack);
            glNormal3fv(Math::valuePtr(n0)); glTexCoord2f(t0 * 6.0f, 4.0f); glVertex3f(x0, y0, zBack);
        }
        glEnd();

        // 2. Front (-Z) and Back (+Z) semi-circular wooden gable end caps
        glColor3f(0.76f, 0.50f, 0.32f);
        for (float zCap : { zFront + 0.12f, zBack - 0.12f }) {
            glBegin(GL_TRIANGLE_FAN);
            glNormal3f(0.0f, 0.0f, zCap < 0.0f ? -1.0f : 1.0f);
            glTexCoord2f(0.5f, 0.0f);
            glVertex3f(0.0f, yBase, zCap);
            for (int i = 0; i <= segs; ++i) {
                float a = (static_cast<float>(i) / segs) * MATH_PI;
                float c = std::cos(a), s = std::sin(a);
                glTexCoord2f(0.5f + 0.5f * c, s);
                glVertex3f(halfW * c, yBase + archH * s, zCap);
            }
            glEnd();
        }

        // 3. Protruding dark-timber lobster-trap ribs arching across the roof
        glColor3f(0.52f, 0.34f, 0.22f);
        for (int r = 0; r < 6; ++r) {
            float zRib = -9.6f + r * 4.24f;
            float ribHalf = 0.26f;
            glBegin(GL_QUADS);
            for (int i = 0; i < segs; ++i) {
                float a0 = (static_cast<float>(i) / segs) * MATH_PI;
                float a1 = (static_cast<float>(i + 1) / segs) * MATH_PI;
                float x0 = (halfW + 0.28f) * std::cos(a0), y0 = yBase + (archH + 0.28f) * std::sin(a0);
                float x1 = (halfW + 0.28f) * std::cos(a1), y1 = yBase + (archH + 0.28f) * std::sin(a1);
                Vec3 n = Math::normalize(Vec3(std::cos(0.5f * (a0 + a1)), std::sin(0.5f * (a0 + a1)), 0.0f));
                glNormal3fv(Math::valuePtr(n));
                glTexCoord2f(0, 0); glVertex3f(x0, y0, zRib - ribHalf);
                glTexCoord2f(1, 0); glVertex3f(x1, y1, zRib - ribHalf);
                glTexCoord2f(1, 1); glVertex3f(x1, y1, zRib + ribHalf);
                glTexCoord2f(0, 1); glVertex3f(x0, y0, zRib + ribHalf);
            }
            glEnd();
        }

        glPopAttrib();
    }

    // Properly 3D coral tree (fixes the flat z=0 trunk from old code)
    void drawCoralTree(const Vec3& pos, float scale) const {
        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glScalef(scale, scale, scale);

        glColor3f(0.48f, 0.28f, 0.16f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.0f, 0.0f), 0.22f, 2.2f, woodTex, 10, true);

        glColor3f(0.95f, 0.38f, 0.52f);
        PrimitiveDrawer::drawSphere(Vec3(-0.50f, 2.2f, 0.15f), 0.62f, 0, 12, 10, true);
        PrimitiveDrawer::drawSphere(Vec3(0.50f, 2.35f, -0.15f), 0.66f, 0, 12, 10, true);
        PrimitiveDrawer::drawSphere(Vec3(0.00f, 2.95f, 0.00f), 0.72f, 0, 12, 10, true);
        glPopMatrix();
    }

    void drawStreetLamp(const Vec3& pos) const {
        const GLfloat noEmit[4] = { 0, 0, 0, 1 };
        const GLfloat bulbEmit[4] = { 0.80f, 0.68f, 0.24f, 1.0f };

        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);
        glColor3f(0.32f, 0.36f, 0.42f);
        PrimitiveDrawer::drawCube(pos + Vec3(0.0f, 0.25f, 0.0f), Vec3(0.55f, 0.50f, 0.55f), metalTex, true);
        PrimitiveDrawer::drawCylinder(pos + Vec3(0.0f, 0.45f, 0.0f), 0.11f, 3.6f, metalTex, 10, true);

        glMaterialfv(GL_FRONT, GL_EMISSION, bulbEmit);
        glColor3f(1.0f, 0.92f, 0.48f);
        PrimitiveDrawer::drawSphere(pos + Vec3(0.0f, 4.15f, 0.0f), 0.34f, 0, 12, 10, true);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);

        glColor3f(0.28f, 0.34f, 0.42f);
        PrimitiveDrawer::drawCone(pos + Vec3(0.0f, 4.40f, 0.0f), 0.54f, 0.36f, metalTex, 12, true);
        glPopAttrib();
    }

public:
    KrustyExterior() = default;

    ~KrustyExterior() {
        if (exteriorList) glDeleteLists(exteriorList, 1);
    }

    void init(GLuint wood, GLuint metal) {
        woodTex = wood;
        metalTex = metal;

        exteriorList = glGenLists(1);
        glNewList(exteriorList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat noEmit[4] = { 0, 0, 0, 1 };
        const GLfloat woodSpec[4] = { 0.14f, 0.12f, 0.10f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glMaterialfv(GL_FRONT, GL_SPECULAR, woodSpec);
        glMaterialf(GL_FRONT, GL_SHININESS, 14.0f);

        // 1. Outdoor timber patio plaza extending toward -Z (meets incoming road from Rocket)
        glColor3f(0.84f, 0.76f, 0.62f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.08f, -14.2f), Vec3(20.6f, 0.16f, 8.2f), woodTex, true);

        // 2. Main exterior wooden walls (width 20: x in [-10, +10], depth 22: z in [-10, +12], height 8.4)
        glColor3f(0.92f, 0.64f, 0.44f);
        PrimitiveDrawer::drawCube(Vec3(-10.0f, 4.2f, 1.0f), Vec3(0.6f, 8.4f, 22.4f), woodTex, true); // West
        PrimitiveDrawer::drawCube(Vec3(10.0f, 4.2f, 1.0f), Vec3(0.6f, 8.4f, 22.4f), woodTex, true); // East
        PrimitiveDrawer::drawCube(Vec3(0.0f, 4.2f, 12.0f), Vec3(20.6f, 8.4f, 0.6f), woodTex, true); // Back (+Z)

        // Front facade (-Z = -10.0): huge Krusty Krab glass windows flanking double wooden doors
        PrimitiveDrawer::drawCube(Vec3(-9.2f, 4.2f, -10.0f), Vec3(2.0f, 8.4f, 0.65f), woodTex, true); // Left corner
        PrimitiveDrawer::drawCube(Vec3(9.2f, 4.2f, -10.0f), Vec3(2.0f, 8.4f, 0.65f), woodTex, true); // Right corner
        PrimitiveDrawer::drawCube(Vec3(0.0f, 7.2f, -10.0f), Vec3(20.6f, 2.4f, 0.65f), woodTex, true);// Upper lintel
        // Low wooden sill under left & right front windows (leaving doorway x in [-2.6, +2.6] open to floor!)
        PrimitiveDrawer::drawCube(Vec3(-6.3f, 0.55f, -10.0f), Vec3(7.4f, 1.1f, 0.65f), woodTex, true);
        PrimitiveDrawer::drawCube(Vec3(6.3f, 0.55f, -10.0f), Vec3(7.4f, 1.1f, 0.65f), woodTex, true);

        // Door jamb posts & window mullions
        glColor3f(0.68f, 0.44f, 0.26f);
        PrimitiveDrawer::drawCube(Vec3(-2.75f, 3.6f, -10.0f), Vec3(0.45f, 7.2f, 0.78f), woodTex, true);
        PrimitiveDrawer::drawCube(Vec3(2.75f, 3.6f, -10.0f), Vec3(0.45f, 7.2f, 0.78f), woodTex, true);
        PrimitiveDrawer::drawCube(Vec3(-5.60f, 3.6f, -10.0f), Vec3(0.24f, 5.2f, 0.50f), woodTex, true);
        PrimitiveDrawer::drawCube(Vec3(5.60f, 3.6f, -10.0f), Vec3(0.24f, 5.2f, 0.50f), woodTex, true);

        // 3. Signature curved wooden lobster-trap roof
        drawLobsterTrapRoof();

        // 4. Iconic nautical pennant flags strung across the front roof arch!
        glColor3f(0.86f, 0.80f, 0.66f);
        PrimitiveDrawer::drawCylinder(Vec3(-9.6f, 8.2f, -10.3f), 0.16f, 5.2f, woodTex, 8, true);
        PrimitiveDrawer::drawCylinder(Vec3(9.6f, 8.2f, -10.3f), 0.16f, 5.2f, woodTex, 8, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 13.4f, -10.3f), Vec3(19.4f, 0.08f, 0.08f), 0, true);

        const Vec3 flagColors[5] = {
            Vec3(0.95f, 0.18f, 0.18f), Vec3(0.98f, 0.82f, 0.16f),
            Vec3(0.18f, 0.62f, 0.96f), Vec3(0.24f, 0.82f, 0.34f),
            Vec3(0.96f, 0.46f, 0.16f)
        };
        for (int i = 0; i < 9; ++i) {
            float fx = -8.0f + i * 2.0f;
            const Vec3& fc = flagColors[i % 5];
            glColor3f(fc.x, fc.y, fc.z);
            glPushMatrix();
            glTranslatef(fx, 13.35f, -10.3f);
            glRotatef(180.0f, 1, 0, 0);
            PrimitiveDrawer::drawCone(Vec3(0, 0, 0), 0.55f, 1.35f, 0, 4, true);
            glPopMatrix();
        }

        // 5. Metallic anchor emblem mounted above front double doors (-Z)
        glColor3f(0.60f, 0.68f, 0.74f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 6.9f, -10.55f), 0.28f, 3.0f, metalTex, 12, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 9.2f, -10.55f), Vec3(2.2f, 0.38f, 0.36f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 7.1f, -10.55f), Vec3(2.8f, 0.42f, 0.36f), metalTex, true);
        PrimitiveDrawer::drawSphere(Vec3(0.0f, 10.1f, -10.55f), 0.42f, metalTex, 12, 10, true);

        // 6. Iconic Clamshell "Krusty Krab" Pole Sign standing at front-left of plaza
        glColor3f(0.70f, 0.48f, 0.28f);
        PrimitiveDrawer::drawCylinder(Vec3(-8.8f, 0.0f, -16.0f), 0.32f, 8.2f, woodTex, 10, true);
        glColor3f(0.95f, 0.86f, 0.56f);
        glPushMatrix();
        glTranslatef(-8.8f, 8.9f, -16.0f);
        glScalef(1.55f, 1.20f, 0.48f);
        PrimitiveDrawer::drawSphere(Vec3(0, 0, 0), 1.65f, 0, 16, 12, true);
        glPopMatrix();
        glColor3f(0.86f, 0.16f, 0.14f);
        PrimitiveDrawer::drawCube(Vec3(-8.8f, 8.9f, -16.82f), Vec3(2.8f, 0.72f, 0.12f), 0, true);
        PrimitiveDrawer::drawCube(Vec3(-8.8f, 8.9f, -15.18f), Vec3(2.8f, 0.72f, 0.12f), 0, true);

        // 7. Outdoor patio umbrella tables (placed left & right so center entrance stays wide open!)
        for (float tx : { -5.8f, 5.8f }) {
            Vec3 tp(tx, 0.16f, -14.2f);
            glColor3f(0.62f, 0.42f, 0.24f);
            PrimitiveDrawer::drawCylinder(tp, 0.50f, 1.55f, woodTex, 12, true);
            glColor3f(0.92f, 0.88f, 0.76f);
            PrimitiveDrawer::drawCylinder(tp + Vec3(0.0f, 1.55f, 0.0f), 1.35f, 0.18f, woodTex, 16, true);
            glColor3f(0.56f, 0.36f, 0.20f);
            PrimitiveDrawer::drawCylinder(tp + Vec3(-1.8f, 0.0f, 0.0f), 0.44f, 0.95f, woodTex, 10, true);
            PrimitiveDrawer::drawCylinder(tp + Vec3(1.8f, 0.0f, 0.0f), 0.44f, 0.95f, woodTex, 10, true);
            // Umbrella
            glColor3f(0.74f, 0.78f, 0.82f);
            PrimitiveDrawer::drawCylinder(tp + Vec3(0.0f, 1.72f, 0.0f), 0.07f, 1.75f, metalTex, 8, true);
            glColor3f(0.92f, 0.22f, 0.18f);
            PrimitiveDrawer::drawCone(tp + Vec3(0.0f, 3.45f, 0.0f), 1.70f, 0.95f, 0, 14, true);
        }

        // 8. Coral trees & warm street lamps framing the outdoor entrance plaza
        drawCoralTree(Vec3(-11.8f, 0.1f, -11.5f), 1.15f);
        drawCoralTree(Vec3(11.8f, 0.1f, -11.5f), 1.15f);
        drawStreetLamp(Vec3(-9.5f, 0.16f, -17.5f));
        drawStreetLamp(Vec3(9.5f, 0.16f, -17.5f));

        glPopAttrib();
        glEndList();
    }

    void renderOpaque(float frontDoorAngle) const {
        if (exteriorList) glCallList(exteriorList);

        // Animated wooden double front entrance doors (hinged at ±2.55, swing smoothly inward on 'E')
        glPushAttrib(GL_CURRENT_BIT);
        glColor3f(0.76f, 0.48f, 0.28f);

        // Left door (-X)
        glPushMatrix();
        glTranslatef(-2.55f, 0.15f, -10.0f);
        glRotatef(-frontDoorAngle, 0, 1, 0);
        PrimitiveDrawer::drawCube(Vec3(1.25f, 2.85f, 0.0f), Vec3(2.45f, 5.7f, 0.28f), woodTex, true);
        glColor3f(0.94f, 0.80f, 0.22f);
        PrimitiveDrawer::drawSphere(Vec3(2.15f, 2.75f, -0.22f), 0.18f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(2.15f, 2.75f, 0.22f), 0.18f, 0, 10, 8, true);
        glPopMatrix();

        // Right door (+X)
        glColor3f(0.76f, 0.48f, 0.28f);
        glPushMatrix();
        glTranslatef(2.55f, 0.15f, -10.0f);
        glRotatef(frontDoorAngle, 0, 1, 0);
        PrimitiveDrawer::drawCube(Vec3(-1.25f, 2.85f, 0.0f), Vec3(2.45f, 5.7f, 0.28f), woodTex, true);
        glColor3f(0.94f, 0.80f, 0.22f);
        PrimitiveDrawer::drawSphere(Vec3(-2.15f, 2.75f, -0.22f), 0.18f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(-2.15f, 2.75f, 0.22f), 0.18f, 0, 10, 8, true);
        glPopMatrix();

        glPopAttrib();
    }

    void renderTransparent() const {
        glPushAttrib(GL_CURRENT_BIT);
        glColor4f(0.46f, 0.86f, 0.96f, 0.32f);
        // Large see-through front windows flanking double doors
        PrimitiveDrawer::drawCube(Vec3(-5.6f, 3.6f, -10.0f), Vec3(5.3f, 4.9f, 0.14f), 0, true);
        PrimitiveDrawer::drawCube(Vec3(5.6f, 3.6f, -10.0f), Vec3(5.3f, 4.9f, 0.14f), 0, true);
        glPopAttrib();
    }
};
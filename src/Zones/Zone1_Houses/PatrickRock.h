#pragma once

#include "../../Core/CollisionManager.h"
#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>
#include <vector>

class PatrickRock {
private:
    Vec3 center;
    float yawDeg;
    bool rockOpen = false;
    float rockAngle = 0.0f;

    std::vector<int> frontColliderIds;
    GLuint lidList = 0;
    GLuint underList = 0;
    GLuint rockTex = 0, woodTex = 0, metalTex = 0, sandTex = 0;

    Vec3 toWorld(const Vec3& l) const {
        float r = Math::radians(yawDeg), c = std::cos(r), s = std::sin(r);
        return Vec3(center.x + l.x * c + l.z * s, center.y + l.y, center.z - l.x * s + l.z * c);
    }

    void addWall(Vec2 a, Vec2 b, float halfThick, float yMin, float yMax, std::vector<int>* ids = nullptr) {
        CollisionManager* cm = CollisionManager::getInstance();
        float dx = b.x - a.x, dz = b.y - a.y;
        int steps = std::max(1, static_cast<int>(std::ceil(std::sqrt(dx * dx + dz * dz) / (halfThick * 1.4f))));
        for (int i = 0; i <= steps; ++i) {
            float t = static_cast<float>(i) / steps;
            Vec3 wp = toWorld(Vec3(a.x + dx * t, 0.0f, a.y + dz * t));
            int id = cm->addBox(Vec3(wp.x - halfThick, center.y + yMin, wp.z - halfThick),
                Vec3(wp.x + halfThick, center.y + yMax, wp.z + halfThick));
            if (ids) ids->push_back(id);
        }
    }

    void drawHollowDome(float rXZ, float hY) const {
        const int slices = 24, stacks = 12;

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
        const GLfloat noEmit[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        const GLfloat lowSpec[4] = { 0.10f, 0.09f, 0.09f, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmit);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, lowSpec);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);

        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(rockTex);

        auto pt = [&](float e, float a, float sc) {
            float ce = std::cos(e), se = std::sin(e);
            float bump = 1.0f + 0.04f * std::sin(a * 3.0f) * ce;
            return Vec3(rXZ * sc * bump * ce * std::cos(a), hY * sc * bump * se, rXZ * sc * bump * ce * std::sin(a));
            };
        auto nOut = [&](const Vec3& p) { return Math::normalize(Vec3(p.x / rXZ, p.y / hY, p.z / rXZ)); };

        // Outer dome
        glColor3f(0.88f, 0.82f, 0.82f);
        glBegin(GL_QUADS);
        for (int st = 0; st < stacks; ++st) {
            float t0 = static_cast<float>(st) / stacks, t1 = static_cast<float>(st + 1) / stacks;
            float e0 = t0 * MATH_PI * 0.5f, e1 = t1 * MATH_PI * 0.5f;
            for (int sl = 0; sl < slices; ++sl) {
                float u0 = static_cast<float>(sl) / slices, u1 = static_cast<float>(sl + 1) / slices;
                float a0 = u0 * 2.0f * MATH_PI, a1 = u1 * 2.0f * MATH_PI;
                Vec3 p00 = pt(e0, a0, 1.0f), p01 = pt(e1, a0, 1.0f), p11 = pt(e1, a1, 1.0f), p10 = pt(e0, a1, 1.0f);
                glNormal3fv(Math::valuePtr(nOut(p00))); glTexCoord2f(u0 * 4, t0 * 2); glVertex3fv(Math::valuePtr(p00));
                glNormal3fv(Math::valuePtr(nOut(p01))); glTexCoord2f(u0 * 4, t1 * 2); glVertex3fv(Math::valuePtr(p01));
                glNormal3fv(Math::valuePtr(nOut(p11))); glTexCoord2f(u1 * 4, t1 * 2); glVertex3fv(Math::valuePtr(p11));
                glNormal3fv(Math::valuePtr(nOut(p10))); glTexCoord2f(u1 * 4, t0 * 2); glVertex3fv(Math::valuePtr(p10));
            }
        }
        glEnd();

        // Inner hollow underside (visible when tilted open)
        glColor3f(0.54f, 0.44f, 0.42f);
        glBegin(GL_QUADS);
        for (int st = 0; st < stacks; ++st) {
            float t0 = static_cast<float>(st) / stacks, t1 = static_cast<float>(st + 1) / stacks;
            float e0 = t0 * MATH_PI * 0.5f, e1 = t1 * MATH_PI * 0.5f;
            for (int sl = 0; sl < slices; ++sl) {
                float u0 = static_cast<float>(sl) / slices, u1 = static_cast<float>(sl + 1) / slices;
                float a0 = u0 * 2.0f * MATH_PI, a1 = u1 * 2.0f * MATH_PI;
                Vec3 p00 = pt(e0, a0, 0.92f), p01 = pt(e1, a0, 0.92f), p11 = pt(e1, a1, 0.92f), p10 = pt(e0, a1, 0.92f);
                glNormal3fv(Math::valuePtr(-nOut(p00))); glTexCoord2f(u0 * 4, t0 * 2); glVertex3fv(Math::valuePtr(p00));
                glNormal3fv(Math::valuePtr(-nOut(p10))); glTexCoord2f(u1 * 4, t0 * 2); glVertex3fv(Math::valuePtr(p10));
                glNormal3fv(Math::valuePtr(-nOut(p11))); glTexCoord2f(u1 * 4, t1 * 2); glVertex3fv(Math::valuePtr(p11));
                glNormal3fv(Math::valuePtr(-nOut(p01))); glTexCoord2f(u0 * 4, t1 * 2); glVertex3fv(Math::valuePtr(p01));
            }
        }
        glEnd();

        // Solid bottom rim sealing outer & inner shells cleanly when lifted
        glColor3f(0.66f, 0.56f, 0.54f);
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0.0f, -1.0f, 0.0f);
        for (int sl = 0; sl <= slices; ++sl) {
            float u = static_cast<float>(sl) / slices;
            float a = u * 2.0f * MATH_PI;
            Vec3 pOut = pt(0.0f, a, 1.0f);
            Vec3 pIn = pt(0.0f, a, 0.92f);
            glTexCoord2f(u * 4, 0.0f); glVertex3fv(Math::valuePtr(pOut));
            glTexCoord2f(u * 4, 0.2f); glVertex3fv(Math::valuePtr(pIn));
        }
        glEnd();

        glPopAttrib();
    }

public:
    PatrickRock(const Vec3& pos)
        : center(pos), yawDeg(Math::degrees(std::atan2(pos.x, pos.z))) {
    }

    ~PatrickRock() {
        if (lidList) glDeleteLists(lidList, 1);
        if (underList) glDeleteLists(underList, 1);
    }

    void init(GLuint patTex, GLuint wood, GLuint metal) {
        rockTex = patTex; woodTex = wood; metalTex = metal;
        sandTex = TextureManager::getInstance()->generateProceduralTexture("patrick_sand_furniture", ProceduralTextureType::Sand);

        // Back rim always solid
        addWall(Vec2(-5.2f, 2.5f), Vec2(-4.0f, 5.6f), 0.75f, 0.0f, 5.5f);
        addWall(Vec2(-4.0f, 5.6f), Vec2(4.0f, 5.6f), 0.75f, 0.0f, 5.5f);
        addWall(Vec2(4.0f, 5.6f), Vec2(5.2f, 2.5f), 0.75f, 0.0f, 5.5f);

        // Front barrier disables when rock opens so player can step inside
        frontColliderIds.clear();
        addWall(Vec2(-5.2f, -2.5f), Vec2(-3.8f, -5.4f), 0.75f, 0.0f, 5.5f, &frontColliderIds);
        addWall(Vec2(-3.8f, -5.4f), Vec2(3.8f, -5.4f), 0.75f, 0.0f, 5.5f, &frontColliderIds);
        addWall(Vec2(3.8f, -5.4f), Vec2(5.2f, -2.5f), 0.75f, 0.0f, 5.5f, &frontColliderIds);

        // Hinged rock lid + bamboo weather vane
        lidList = glGenLists(1);
        glNewList(lidList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);
        drawHollowDome(6.4f, 5.8f);
        glColor3f(0.68f, 0.54f, 0.24f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 5.5f, 0.0f), 0.16f, 3.4f, woodTex, 8, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 8.5f, 0.0f), Vec3(2.6f, 0.18f, 0.18f), woodTex, true);
        glPopAttrib();
        glEndList();

        // Hidden under-rock sand living room (balanced matte colors so nothing blows out to white)
        underList = glGenLists(1);
        glNewList(underList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat noEmit[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        const GLfloat lowSpec[4] = { 0.06f, 0.06f, 0.06f, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmit);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, lowSpec);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 8.0f);

        // Warm textured sand floor + Patrick's green & purple rug + steel back hinges
        glColor3f(0.58f, 0.50f, 0.38f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.04f, 0.0f), 5.6f, 0.12f, sandTex, 24, true);

        glColor3f(0.18f, 0.48f, 0.18f); // Green outer rug
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.13f, -0.3f), 2.4f, 0.05f, 0, 20, true);
        glColor3f(0.42f, 0.16f, 0.54f); // Purple inner rug accent
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.16f, -0.3f), 1.25f, 0.04f, 0, 18, true);

        glColor3f(0.36f, 0.40f, 0.46f); // Back hinges
        PrimitiveDrawer::drawCube(Vec3(-2.0f, 0.35f, 6.0f), Vec3(0.9f, 0.45f, 0.6f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(2.0f, 0.35f, 6.0f), Vec3(0.9f, 0.45f, 0.6f), metalTex, true);

        // Patrick's Sand Armchair (rich golden-tan textured sand)
        glColor3f(0.68f, 0.52f, 0.32f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.75f, 2.2f), Vec3(2.4f, 1.0f, 2.0f), sandTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 1.80f, 3.0f), Vec3(2.4f, 1.4f, 0.55f), sandTex, true);
        PrimitiveDrawer::drawCube(Vec3(-1.12f, 1.25f, 2.2f), Vec3(0.40f, 0.75f, 2.0f), sandTex, true);
        PrimitiveDrawer::drawCube(Vec3(1.12f, 1.25f, 2.2f), Vec3(0.40f, 0.75f, 2.0f), sandTex, true);

        // Patrick's Sand TV with crisp aqua screen
        glColor3f(0.62f, 0.46f, 0.28f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 1.05f, -2.3f), Vec3(2.0f, 1.55f, 1.2f), sandTex, true);
        glColor3f(0.14f, 0.48f, 0.62f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 1.10f, -1.68f), Vec3(1.4f, 0.95f, 0.08f), 0, true);

        // Sand floor lamp with warm golden-amber shade
        glColor3f(0.58f, 0.44f, 0.26f);
        PrimitiveDrawer::drawCylinder(Vec3(-2.5f, 0.15f, 1.8f), 0.42f, 0.16f, sandTex, 12, true);
        PrimitiveDrawer::drawCylinder(Vec3(-2.5f, 0.30f, 1.8f), 0.13f, 2.25f, sandTex, 10, true);
        glColor3f(0.76f, 0.46f, 0.12f);
        PrimitiveDrawer::drawCone(Vec3(-2.5f, 2.5f, 1.8f), 0.62f, 0.80f, 0, 12, true);

        // Secret wooden treasure box
        glColor3f(0.56f, 0.34f, 0.16f);
        PrimitiveDrawer::drawCube(Vec3(2.5f, 0.60f, 1.0f), Vec3(1.4f, 0.95f, 0.95f), woodTex, true);
        glColor3f(0.78f, 0.58f, 0.12f);
        PrimitiveDrawer::drawCube(Vec3(2.5f, 0.65f, 0.50f), Vec3(0.28f, 0.28f, 0.08f), 0, true);

        glPopAttrib();
        glEndList();
    }

    void update(float dt) {
        rockAngle += ((rockOpen ? 64.0f : 0.0f) - rockAngle) * Math::clamp(dt * 4.5f, 0.0f, 1.0f);
    }

    void renderOpaque() const {
        glPushMatrix();
        glTranslatef(center.x, center.y, center.z);
        glRotatef(yawDeg, 0, 1, 0);

        if (underList) glCallList(underList);

        // Hinged lid pivots upward around its back edge (z = +6.1)
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 6.1f);
        glRotatef(rockAngle, 1, 0, 0);
        glTranslatef(0.0f, 0.0f, -6.1f);
        if (lidList) glCallList(lidList);
        glPopMatrix();

        glPopMatrix();
    }

    bool isNear(const Vec3& camPos) const {
        float dx = camPos.x - center.x, dz = camPos.z - center.z;
        return (dx * dx + dz * dz) <= (12.5f * 12.5f);
    }

    bool toggleRock() {
        rockOpen = !rockOpen;
        CollisionManager* cm = CollisionManager::getInstance();
        for (int id : frontColliderIds) cm->setBoxActive(id, !rockOpen);
        return rockOpen;
    }
};
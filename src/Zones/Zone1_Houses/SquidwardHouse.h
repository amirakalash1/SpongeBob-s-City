#pragma once
#pragma once

#include "../../Core/CollisionManager.h"
#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>
#include <vector>

class SquidwardHouse {
private:
    Vec3 center;
    float yawDeg;
    bool doorOpen = false;
    float doorAngle = 0.0f;

    std::vector<int> doorColliderIds;
    GLuint displayList = 0;
    GLuint stoneTex = 0, wallTex = 0, woodTex = 0, metalTex = 0;

    Vec3 toWorld(const Vec3& l) const {
        float r = Math::radians(yawDeg), c = std::cos(r), s = std::sin(r);
        return Vec3(center.x + l.x * c + l.z * s, center.y + l.y, center.z - l.x * s + l.z * c);
    }

    Vec3 toLocal(const Vec3& w) const {
        float dx = w.x - center.x, dz = w.z - center.z;
        float r = Math::radians(yawDeg), c = std::cos(r), s = std::sin(r);
        return Vec3(dx * c - dz * s, w.y - center.y, dx * s + dz * c);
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

    void drawTapered(const Vec3& base, float bw, float bd, float tw, float td, float h) const {
        float y0 = base.y, y1 = base.y + h, cx = base.x, cz = base.z;
        bw *= 0.5f; bd *= 0.5f; tw *= 0.5f; td *= 0.5f;
        Vec3 bFL(cx - bw, y0, cz - bd), bFR(cx + bw, y0, cz - bd), bBR(cx + bw, y0, cz + bd), bBL(cx - bw, y0, cz + bd);
        Vec3 tFL(cx - tw, y1, cz - td), tFR(cx + tw, y1, cz - td), tBR(cx + tw, y1, cz + td), tBL(cx - tw, y1, cz + td);

        auto quad = [](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, float u, float v) {
            Vec3 n = Math::normalize(Math::cross(b - a, d - a));
            glNormal3fv(Math::valuePtr(n));
            glTexCoord2f(0, 0); glVertex3fv(Math::valuePtr(a));
            glTexCoord2f(u, 0); glVertex3fv(Math::valuePtr(b));
            glTexCoord2f(u, v); glVertex3fv(Math::valuePtr(c));
            glTexCoord2f(0, v); glVertex3fv(Math::valuePtr(d));
            };

        glPushAttrib(GL_ENABLE_BIT);
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(stoneTex);
        glBegin(GL_QUADS);
        quad(bFR, bFL, tFL, tFR, bw * 0.45f, h * 0.22f);
        quad(bBL, bBR, tBR, tBL, bw * 0.45f, h * 0.22f);
        quad(bFL, bBL, tBL, tFL, bd * 0.45f, h * 0.22f);
        quad(bBR, bFR, tFR, tBR, bd * 0.45f, h * 0.22f);
        quad(tFL, tBL, tBR, tFR, tw * 0.45f, td * 0.45f);
        quad(bFL, bFR, bBR, bBL, bw * 0.45f, bd * 0.45f);
        glEnd();
        glPopAttrib();
    }

public:
    SquidwardHouse(const Vec3& pos)
        : center(pos), yawDeg(Math::degrees(std::atan2(pos.x, pos.z))) {
    }

    ~SquidwardHouse() {
        if (displayList) glDeleteLists(displayList, 1);
    }

    void init(GLuint stone, GLuint wall, GLuint wood, GLuint metal) {
        stoneTex = stone; wallTex = wall; woodTex = wood; metalTex = metal;

        // Hollow enterable lower room colliders with wide front doorway
        addWall(Vec2(-4.4f, -4.4f), Vec2(-4.4f, 4.4f), 0.55f, 0.0f, 10.5f);
        addWall(Vec2(4.4f, -4.4f), Vec2(4.4f, 4.4f), 0.55f, 0.0f, 10.5f);
        addWall(Vec2(-4.4f, 4.4f), Vec2(4.4f, 4.4f), 0.55f, 0.0f, 10.5f);
        addWall(Vec2(-4.4f, -4.4f), Vec2(-2.95f, -4.4f), 0.55f, 0.0f, 10.5f);
        addWall(Vec2(2.95f, -4.4f), Vec2(4.4f, -4.4f), 0.55f, 0.0f, 10.5f);
        CollisionManager::getInstance()->addBox(center + Vec3(-4.5f, 5.5f, -4.5f), center + Vec3(4.5f, 20.6f, 4.5f));

        doorColliderIds.clear();
        addWall(Vec2(-2.0f, -4.35f), Vec2(2.0f, -4.35f), 0.50f, 0.0f, 5.3f, &doorColliderIds);

        displayList = glGenLists(1);
        glNewList(displayList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);
        const GLfloat noEmit[4] = { 0, 0, 0, 1 };

        // Lower hollow stone walls
        glColor3f(0.92f, 0.96f, 1.0f);
        PrimitiveDrawer::drawCube(Vec3(-4.3f, 5.1f, 0.0f), Vec3(0.85f, 10.2f, 9.0f), stoneTex, true);
        PrimitiveDrawer::drawCube(Vec3(4.3f, 5.1f, 0.0f), Vec3(0.85f, 10.2f, 9.0f), stoneTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 5.1f, 4.2f), Vec3(9.4f, 10.2f, 0.85f), stoneTex, true);
        PrimitiveDrawer::drawCube(Vec3(-3.3f, 5.1f, -4.2f), Vec3(2.8f, 10.2f, 0.85f), stoneTex, true);
        PrimitiveDrawer::drawCube(Vec3(3.3f, 5.1f, -4.2f), Vec3(2.8f, 10.2f, 0.85f), stoneTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 7.7f, -4.2f), Vec3(3.8f, 5.0f, 0.85f), stoneTex, true);

        // Sculpted Moai upper head, brow, nose & ears
        drawTapered(Vec3(0.0f, 10.2f, 0.0f), 9.4f, 9.0f, 7.6f, 7.4f, 9.0f);
        drawTapered(Vec3(0.0f, 19.2f, 0.0f), 7.6f, 7.4f, 5.8f, 5.6f, 1.4f);
        drawTapered(Vec3(0.0f, 13.6f, -4.55f), 8.8f, 1.9f, 8.6f, 1.7f, 1.9f); // Brow
        drawTapered(Vec3(0.0f, 6.2f, -4.85f), 2.7f, 2.2f, 1.8f, 1.7f, 7.6f); // Nose
        drawTapered(Vec3(-4.95f, 6.2f, 0.0f), 1.3f, 2.8f, 1.1f, 2.4f, 7.6f); // Ears
        drawTapered(Vec3(4.95f, 6.2f, 0.0f), 1.3f, 2.8f, 1.1f, 2.4f, 7.6f);

        // Glowing round porthole eyes facing -Z
        for (float ex : { -2.25f, 2.25f }) {
            glColor3f(0.42f, 0.56f, 0.68f);
            glPushMatrix(); glTranslatef(ex, 11.9f, -4.25f); glRotatef(-90.0f, 1, 0, 0);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 1.18f, 0.45f, metalTex, 16, true);
            glPopMatrix();

            const GLfloat eyeEmit[4] = { 0.55f, 0.48f, 0.16f, 1.0f };
            glMaterialfv(GL_FRONT, GL_EMISSION, eyeEmit);
            glColor3f(1.0f, 0.92f, 0.48f);
            glPushMatrix(); glTranslatef(ex, 11.9f, -4.45f); glRotatef(-90.0f, 1, 0, 0);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.92f, 0.30f, 0, 16, true);
            glPopMatrix();
            glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        }

        // Interior room: floor, lavender walls, ceiling, rug, painting easel, clarinet, purple sofa
        glColor3f(0.68f, 0.54f, 0.40f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.06f, 0.0f), Vec3(8.0f, 0.12f, 7.8f), woodTex, true);
        glColor3f(0.70f, 0.66f, 0.80f);
        PrimitiveDrawer::drawCube(Vec3(-3.82f, 5.0f, 0.0f), Vec3(0.12f, 10.0f, 7.6f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(3.82f, 5.0f, 0.0f), Vec3(0.12f, 10.0f, 7.6f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 5.0f, 3.72f), Vec3(7.7f, 10.0f, 0.12f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 10.05f, 0.0f), Vec3(7.8f, 0.22f, 7.6f), wallTex, true);

        glColor3f(0.56f, 0.18f, 0.28f); // Rug
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.13f, 0.2f), 2.2f, 0.05f, 0, 18, true);

        // Easel + painting
        glColor3f(0.56f, 0.36f, 0.18f);
        PrimitiveDrawer::drawCube(Vec3(-1.8f, 1.5f, 2.2f), Vec3(1.5f, 0.12f, 0.25f), woodTex, true);
        glColor3f(0.95f, 0.92f, 0.80f);
        PrimitiveDrawer::drawCube(Vec3(-1.8f, 2.4f, 2.2f), Vec3(1.4f, 1.7f, 0.10f), 0, true);
        glColor3f(0.42f, 0.78f, 0.68f);
        PrimitiveDrawer::drawSphere(Vec3(-1.8f, 2.55f, 2.1f), 0.32f, 0, 10, 8, true);

        // Clarinet stand & purple sofa
        glColor3f(0.15f, 0.15f, 0.18f);
        PrimitiveDrawer::drawCylinder(Vec3(2.0f, 0.15f, 2.0f), 0.10f, 1.85f, 0, 10, true);
        glColor3f(0.94f, 0.80f, 0.24f);
        PrimitiveDrawer::drawCone(Vec3(2.0f, 0.15f, 2.0f), 0.24f, 0.35f, 0, 10, true);

        glColor3f(0.46f, 0.26f, 0.56f);
        PrimitiveDrawer::drawCube(Vec3(2.8f, 0.72f, -0.5f), Vec3(1.4f, 0.9f, 2.8f), 0, true);
        PrimitiveDrawer::drawCube(Vec3(3.35f, 1.55f, -0.5f), Vec3(0.36f, 1.0f, 2.8f), 0, true);

        glPopAttrib();
        glEndList();
    }

    void update(float dt) {
        doorAngle += ((doorOpen ? 95.0f : 0.0f) - doorAngle) * Math::clamp(dt * 6.0f, 0.0f, 1.0f);
    }

    void renderOpaque() const {
        glPushMatrix();
        glTranslatef(center.x, center.y, center.z);
        glRotatef(yawDeg, 0, 1, 0);

        if (displayList) glCallList(displayList);

        // Swinging wooden door (swings inward on 'E')
        glPushAttrib(GL_CURRENT_BIT);
        glPushMatrix();
        glTranslatef(1.85f, 0.0f, -4.35f);
        glRotatef(doorAngle, 0, 1, 0);
        glColor3f(0.58f, 0.36f, 0.18f);
        PrimitiveDrawer::drawCube(Vec3(-1.85f, 2.60f, 0.0f), Vec3(3.7f, 5.2f, 0.28f), woodTex, true);
        glColor3f(0.96f, 0.82f, 0.24f);
        PrimitiveDrawer::drawSphere(Vec3(-3.0f, 2.5f, -0.20f), 0.18f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(-3.0f, 2.5f, 0.20f), 0.18f, 0, 10, 8, true);
        glPopMatrix();
        glPopAttrib();

        glPopMatrix();
    }

    bool isNearDoor(const Vec3& camPos) const {
        Vec3 d = toWorld(Vec3(0.0f, 0.0f, -4.35f));
        float dx = camPos.x - d.x, dz = camPos.z - d.z;
        return (dx * dx + dz * dz) <= (11.5f * 11.5f);
    }

    bool isInside(const Vec3& camPos) const {
        Vec3 p = toLocal(camPos);
        return std::fabs(p.x) < 4.0f && std::fabs(p.z) < 4.0f && p.y >= 0.0f && p.y <= 10.0f;
    }

    bool toggleDoor() {
        doorOpen = !doorOpen;
        CollisionManager* cm = CollisionManager::getInstance();
        for (int id : doorColliderIds) cm->setBoxActive(id, !doorOpen);
        return doorOpen;
    }
};
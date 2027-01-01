#pragma once

#include "../../Core/CollisionManager.h"
#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>
#include <vector>

class SpongeBobHouse {
private:
    Vec3 center;
    float yawDeg;
    bool doorOpen = false;
    float doorAngle = 0.0f;
    bool lampOn = true;

    std::vector<int> doorColliderIds;
    GLuint shellList = 0;
    GLuint interiorList = 0;

    GLuint pineTex = 0, wallTex = 0, woodTex = 0, metalTex = 0;

    Vec3 toWorld(const Vec3& l) const {
        float r = Math::radians(yawDeg), c = std::cos(r), s = std::sin(r);
        return Vec3(center.x + l.x * c + l.z * s, center.y + l.y, center.z - l.x * s + l.z * c);
    }

    Vec3 dirToWorld(const Vec3& d) const {
        float r = Math::radians(yawDeg), c = std::cos(r), s = std::sin(r);
        return Math::normalize(Vec3(d.x * c + d.z * s, d.y, -d.x * s + d.z * c));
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

    static float radiusAt(float y) {
        if (y <= 0.0f) return 8.8f;
        if (y >= 20.5f) return 0.0f;
        if (y <= 6.0f) { float s = (6.0f - y) / 6.0f; return 9.8f - 1.0f * s * s; }
        float s = (y - 6.0f) / 14.5f;
        return 9.8f * std::sqrt(std::max(0.0f, 1.0f - s * s));
    }

    void drawShellMesh() const {
        // High resolution mesh so circular window cutouts stay cleanly hidden inside porthole rims
        const int slices = 96, stacks = 48;
        const float maxH = 20.5f;

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(pineTex);
        glColor3f(1.0f, 0.96f, 0.90f);

        auto normAt = [](float y, float a) {
            float dR = (radiusAt(std::min(20.49f, y + 0.08f)) - radiusAt(std::max(0.0f, y - 0.08f))) / 0.16f;
            return Math::normalize(Vec3(std::cos(a), -dR, std::sin(a)));
            };

        glBegin(GL_QUADS);
        for (int st = 0; st < stacks; ++st) {
            float t0 = static_cast<float>(st) / stacks, t1 = static_cast<float>(st + 1) / stacks;
            float y0 = t0 * maxH, y1 = t1 * maxH, yM = 0.5f * (y0 + y1);
            float r0 = radiusAt(y0), r1 = radiusAt(y1), rM = 0.5f * (r0 + r1);

            for (int sl = 0; sl < slices; ++sl) {
                float u0 = static_cast<float>(sl) / slices, u1 = static_cast<float>(sl + 1) / slices;
                float a0 = u0 * 2.0f * MATH_PI, a1 = u1 * 2.0f * MATH_PI, aM = 0.5f * (a0 + a1);
                float xM = rM * std::cos(aM), zM = rM * std::sin(aM);

                // 1. Front doorway cutout (-Z)
                if (zM < -5.5f && std::fabs(xM) < 2.35f && yM < 5.85f) continue;
                // 2. Upper front circular porthole cutout (rCut = 1.54 fits strictly between innerR=1.15 and outerR=1.95)
                if (zM < -5.5f && (xM * xM + (yM - 8.5f) * (yM - 8.5f) < 1.54f * 1.54f)) continue;
                // 3. West & East circular porthole cutouts
                if (std::fabs(xM) > 5.5f && ((zM + 2.2f) * (zM + 2.2f) + (yM - 5.4f) * (yM - 5.4f) < 1.54f * 1.54f)) continue;

                float c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
                Vec3 p00(r0 * c0, y0, r0 * s0), p01(r1 * c0, y1, r1 * s0);
                Vec3 p11(r1 * c1, y1, r1 * s1), p10(r0 * c1, y0, r0 * s1);
                Vec3 n00 = normAt(y0, a0), n10 = normAt(y0, a1);
                Vec3 n01 = (st + 1 == stacks) ? Vec3(0, 1, 0) : normAt(y1, a0);
                Vec3 n11 = (st + 1 == stacks) ? Vec3(0, 1, 0) : normAt(y1, a1);

                glNormal3fv(Math::valuePtr(n00)); glTexCoord2f(u0 * 10.0f, t0 * 4.2f); glVertex3fv(Math::valuePtr(p00));
                glNormal3fv(Math::valuePtr(n01)); glTexCoord2f(u0 * 10.0f, t1 * 4.2f); glVertex3fv(Math::valuePtr(p01));
                glNormal3fv(Math::valuePtr(n11)); glTexCoord2f(u1 * 10.0f, t1 * 4.2f); glVertex3fv(Math::valuePtr(p11));
                glNormal3fv(Math::valuePtr(n10)); glTexCoord2f(u1 * 10.0f, t0 * 4.2f); glVertex3fv(Math::valuePtr(p10));
            }
        }
        glEnd();
        glPopAttrib();
    }

    // Properly wound (CCW) circular nautical porthole frame + bolts + inner cylindrical sleeve
    void drawPorthole(float innerR, float outerR, float depth, float sleeveLen) const {
        const int segs = 28;
        float zOut = depth * 0.5f, zIn = -depth * 0.5f, zBack = -sleeveLen;

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(metalTex);
        glColor3f(0.42f, 0.68f, 0.86f);

        // 1. Front ring face (+Z, CCW outward)
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0, 0, 1);
        for (int i = 0; i <= segs; ++i) {
            float a = (static_cast<float>(i) / segs) * 2.0f * MATH_PI, c = std::cos(a), s = std::sin(a);
            glTexCoord2f(0.5f + 0.30f * c, 0.5f + 0.30f * s); glVertex3f(innerR * c, innerR * s, zOut);
            glTexCoord2f(0.5f + 0.50f * c, 0.5f + 0.50f * s); glVertex3f(outerR * c, outerR * s, zOut);
        }
        glEnd();

        // 2. Outer cylindrical rim (CCW outward)
        glColor3f(0.32f, 0.56f, 0.76f);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segs; ++i) {
            float a = (static_cast<float>(i) / segs) * 2.0f * MATH_PI, c = std::cos(a), s = std::sin(a);
            glNormal3f(c, s, 0);
            glTexCoord2f(static_cast<float>(i) / segs, 1); glVertex3f(outerR * c, outerR * s, zOut);
            glTexCoord2f(static_cast<float>(i) / segs, 0); glVertex3f(outerR * c, outerR * s, zIn);
        }
        glEnd();

        // 3. Inner circular tunnel wall (CCW inward toward window axis)
        glColor3f(0.28f, 0.48f, 0.66f);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segs; ++i) {
            float a = (static_cast<float>(i) / segs) * 2.0f * MATH_PI, c = std::cos(a), s = std::sin(a);
            glNormal3f(-c, -s, 0);
            glTexCoord2f(static_cast<float>(i) / segs, 0); glVertex3f(innerR * c, innerR * s, zBack);
            glTexCoord2f(static_cast<float>(i) / segs, 1); glVertex3f(innerR * c, innerR * s, zOut);
        }
        glEnd();

        // 4. Room-side inner trim ring at zBack (facing -Z into interior room)
        glColor3f(0.42f, 0.68f, 0.86f);
        float trimR = innerR + 0.42f;
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0, 0, -1);
        for (int i = 0; i <= segs; ++i) {
            float a = (static_cast<float>(i) / segs) * 2.0f * MATH_PI, c = std::cos(a), s = std::sin(a);
            glTexCoord2f(0.5f + 0.50f * c, 0.5f + 0.50f * s); glVertex3f(trimR * c, trimR * s, zBack);
            glTexCoord2f(0.5f + 0.30f * c, 0.5f + 0.30f * s); glVertex3f(innerR * c, innerR * s, zBack);
        }
        glEnd();

        // 5. Eight nautical steel rivets on outer front ring
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.84f, 0.92f, 0.98f);
        float boltR = 0.5f * (innerR + outerR);
        for (int i = 0; i < 8; ++i) {
            float a = (static_cast<float>(i) / 8.0f) * 2.0f * MATH_PI;
            PrimitiveDrawer::drawSphere(Vec3(boltR * std::cos(a), boltR * std::sin(a), zOut + 0.04f),
                0.11f, 0, 8, 6, true);
        }

        glPopAttrib();
    }

    static void drawGlassDisc(float r) {
        glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_CULL_FACE);
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0, 0, 1);
        glVertex3f(0, 0, 0);
        for (int i = 0; i <= 28; ++i) {
            float a = (static_cast<float>(i) / 28.0f) * 2.0f * MATH_PI;
            glVertex3f(r * std::cos(a), r * std::sin(a), 0);
        }
        glEnd();
        glPopAttrib();
    }

public:
    SpongeBobHouse(const Vec3& pos)
        : center(pos), yawDeg(Math::degrees(std::atan2(pos.x, pos.z))) {
    }

    ~SpongeBobHouse() {
        if (shellList) glDeleteLists(shellList, 1);
        if (interiorList) glDeleteLists(interiorList, 1);
    }

    void init(GLuint pine, GLuint wall, GLuint wood, GLuint metal) {
        pineTex = pine; wallTex = wall; woodTex = wood; metalTex = metal;

        // Solid walls & windows (ONLY the door opens!)
        addWall(Vec2(-7.8f, -7.8f), Vec2(-7.8f, 7.8f), 1.3f, 0.0f, 13.0f); // West (blocks window)
        addWall(Vec2(7.8f, -7.8f), Vec2(7.8f, 7.8f), 1.3f, 0.0f, 13.0f); // East (blocks window)
        addWall(Vec2(-7.8f, 7.8f), Vec2(7.8f, 7.8f), 1.3f, 0.0f, 13.0f); // Back
        // Front wall flanking wide doorway opening
        addWall(Vec2(-7.8f, -7.8f), Vec2(-3.55f, -7.8f), 0.85f, 0.0f, 13.0f);
        addWall(Vec2(3.55f, -7.8f), Vec2(7.8f, -7.8f), 0.85f, 0.0f, 13.0f);
        addWall(Vec2(-3.5f, -8.2f), Vec2(3.5f, -8.2f), 1.25f, 5.7f, 13.5f); // Blocks upper window
        // Interior divider wall with wide central archway
        addWall(Vec2(-5.7f, 0.5f), Vec2(-3.1f, 0.5f), 0.40f, 0.0f, 10.0f);
        addWall(Vec2(3.1f, 0.5f), Vec2(5.7f, 0.5f), 0.40f, 0.0f, 10.0f);
        // Dynamic front door collider
        doorColliderIds.clear();
        addWall(Vec2(-2.1f, -9.45f), Vec2(2.1f, -9.45f), 0.55f, 0.0f, 5.7f, &doorColliderIds);

        // Build exterior shell display list
        shellList = glGenLists(1);
        glNewList(shellList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT);

        drawShellMesh();

        // 2-tier leafy green pineapple crown
        glColor3f(0.18f, 0.68f, 0.24f);
        PrimitiveDrawer::drawCone(Vec3(0.0f, 19.6f, 0.0f), 2.3f, 7.2f, 0, 14, true);
        for (int i = 0; i < 8; ++i) {
            glPushMatrix();
            glTranslatef(0.0f, 19.0f, 0.0f);
            glRotatef(i * 45.0f, 0, 1, 0);
            glRotatef(44.0f, 0, 0, 1);
            PrimitiveDrawer::drawCone(Vec3(0, 0, 0), 1.45f, 6.4f, 0, 10, true);
            glPopMatrix();
        }

        // Steel chimney pipe
        glColor3f(0.46f, 0.62f, 0.76f);
        PrimitiveDrawer::drawCylinder(Vec3(-10.5f, 7.2f, 2.2f), 0.7f, 7.2f, metalTex, 14, true);
        glPushMatrix();
        glTranslatef(-10.5f, 7.9f, 2.2f);
        glRotatef(-90.0f, 0, 0, 1);
        PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.62f, 1.8f, metalTex, 12, true);
        glPopMatrix();

        // 3 proud circular nautical portholes (cleanly seated over curved shell with zero buried edges)
        // Upper Front (-Z)
        glPushMatrix();
        glTranslatef(0.0f, 8.5f, -9.85f);
        glRotatef(180.0f, 0, 1, 0);
        glRotatef(-10.0f, 1, 0, 0);
        drawPorthole(1.15f, 1.96f, 0.86f, 4.15f);
        glPopMatrix();

        // West (-X)
        glPushMatrix();
        glTranslatef(-9.70f, 5.4f, -2.24f);
        glRotatef(-103.0f, 0, 1, 0);
        drawPorthole(1.15f, 1.96f, 0.86f, 4.05f);
        glPopMatrix();

        // East (+X)
        glPushMatrix();
        glTranslatef(9.70f, 5.4f, -2.24f);
        glRotatef(103.0f, 0, 1, 0);
        drawPorthole(1.15f, 1.96f, 0.86f, 4.05f);
        glPopMatrix();

        // Front doorway frame (brought forward to z = -9.45 so curved pineapple never cuts across pillars)
        glColor3f(0.36f, 0.56f, 0.74f);
        PrimitiveDrawer::drawCube(Vec3(-2.35f, 2.95f, -9.45f), Vec3(0.68f, 5.9f, 1.45f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(2.35f, 2.95f, -9.45f), Vec3(0.68f, 5.9f, 1.45f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 5.85f, -9.45f), Vec3(5.38f, 0.72f, 1.45f), metalTex, true);
        // Vestibule tunnel connecting door (z=-9.45) to interior wall (z=-5.80)
        glColor3f(0.54f, 0.72f, 0.82f);
        PrimitiveDrawer::drawCube(Vec3(-2.30f, 2.85f, -7.62f), Vec3(0.28f, 5.7f, 3.70f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(2.30f, 2.85f, -7.62f), Vec3(0.28f, 5.7f, 3.70f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 5.66f, -7.62f), Vec3(4.90f, 0.28f, 3.70f), metalTex, true);
        glColor3f(0.80f, 0.72f, 0.54f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.06f, -7.62f), Vec3(4.65f, 0.12f, 3.80f), woodTex, true);

        glPopAttrib();
        glEndList();

        // Build clean 2-room interior display list
        interiorList = glGenLists(1);
        glNewList(interiorList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT);

        // Floor & ceiling
        glColor3f(0.80f, 0.72f, 0.54f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.05f, 0.0f), Vec3(11.8f, 0.12f, 11.8f), woodTex, true);
        glColor3f(0.74f, 0.84f, 0.90f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 10.2f, 0.0f), Vec3(11.8f, 0.24f, 11.8f), wallTex, true);

        // Interior walls with window & doorway openings aligned to porthole sleeves
        glColor3f(0.74f, 0.88f, 0.94f);
        // West (-5.8) & East (+5.8), opening centered around z=-1.45, y=5.4
        for (float sx : { -5.8f, 5.8f }) {
            PrimitiveDrawer::drawCube(Vec3(sx, 5.1f, 2.78f), Vec3(0.22f, 10.2f, 6.05f), wallTex, true);
            PrimitiveDrawer::drawCube(Vec3(sx, 5.1f, -4.23f), Vec3(0.22f, 10.2f, 3.15f), wallTex, true);
            PrimitiveDrawer::drawCube(Vec3(sx, 2.1f, -1.45f), Vec3(0.22f, 4.2f, 2.45f), wallTex, true);
            PrimitiveDrawer::drawCube(Vec3(sx, 8.4f, -1.45f), Vec3(0.22f, 3.6f, 2.45f), wallTex, true);
        }
        PrimitiveDrawer::drawCube(Vec3(0.0f, 5.1f, 5.8f), Vec3(11.8f, 10.2f, 0.22f), wallTex, true); // Back
        // Front (-5.8) around doorway & upper window (centered at y=7.8 inside)
        PrimitiveDrawer::drawCube(Vec3(-4.0f, 5.1f, -5.8f), Vec3(3.6f, 10.2f, 0.22f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(4.0f, 5.1f, -5.8f), Vec3(3.6f, 10.2f, 0.22f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 6.15f, -5.8f), Vec3(4.4f, 1.1f, 0.22f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 9.65f, -5.8f), Vec3(4.4f, 1.1f, 0.22f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(-1.7f, 7.90f, -5.8f), Vec3(1.0f, 2.4f, 0.22f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(1.7f, 7.90f, -5.8f), Vec3(1.0f, 2.4f, 0.22f), wallTex, true);

        // Divider wall between Living Room (-Z) and Bedroom (+Z)
        glColor3f(0.64f, 0.82f, 0.88f);
        PrimitiveDrawer::drawCube(Vec3(-4.2f, 5.0f, 0.5f), Vec3(3.2f, 10.0f, 0.34f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(4.2f, 5.0f, 0.5f), Vec3(3.2f, 10.0f, 0.34f), wallTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 8.3f, 0.5f), Vec3(5.2f, 3.4f, 0.34f), wallTex, true);

        // Living Room: rug, sofa, TV
        glColor3f(0.86f, 0.30f, 0.30f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.12f, -2.7f), 2.3f, 0.06f, 0, 20, true);
        glColor3f(0.86f, 0.36f, 0.26f);
        PrimitiveDrawer::drawCube(Vec3(4.1f, 0.8f, -2.6f), Vec3(1.6f, 1.0f, 3.2f), woodTex, true);
        PrimitiveDrawer::drawCube(Vec3(4.8f, 1.7f, -2.6f), Vec3(0.4f, 1.1f, 3.2f), woodTex, true);
        glColor3f(0.30f, 0.35f, 0.42f);
        PrimitiveDrawer::drawCube(Vec3(-4.4f, 1.4f, -2.6f), Vec3(1.4f, 1.5f, 2.0f), metalTex, true);
        glColor3f(0.38f, 0.90f, 0.98f);
        PrimitiveDrawer::drawCube(Vec3(-3.68f, 1.45f, -2.6f), Vec3(0.10f, 1.0f, 1.5f), 0, true);

        // Bedroom: bed, nightstand, mirror frame
        glColor3f(0.22f, 0.48f, 0.82f);
        PrimitiveDrawer::drawCube(Vec3(3.2f, 0.85f, 3.6f), Vec3(3.2f, 1.05f, 3.6f), 0, true);
        glColor3f(0.86f, 0.26f, 0.50f);
        PrimitiveDrawer::drawCube(Vec3(3.2f, 1.44f, 3.0f), Vec3(3.0f, 0.22f, 2.2f), 0, true);
        glColor3f(0.98f, 0.96f, 0.90f);
        PrimitiveDrawer::drawCube(Vec3(3.2f, 1.62f, 4.7f), Vec3(2.4f, 0.40f, 0.9f), 0, true);
        glColor3f(0.64f, 0.44f, 0.26f);
        PrimitiveDrawer::drawCube(Vec3(0.6f, 0.72f, 4.4f), Vec3(1.1f, 1.35f, 1.1f), woodTex, true);
        glColor3f(0.76f, 0.80f, 0.86f);
        PrimitiveDrawer::drawCube(Vec3(-2.8f, 3.8f, 5.64f), Vec3(4.1f, 4.7f, 0.14f), metalTex, true);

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

        if (shellList) glCallList(shellList);
        if (interiorList) glCallList(interiorList);

        glPushAttrib(GL_CURRENT_BIT);
        // Swinging steel front vault door (swings inward)
        glPushMatrix();
        glTranslatef(2.05f, 0.0f, -9.45f);
        glRotatef(doorAngle, 0, 1, 0);
        glColor3f(0.32f, 0.62f, 0.84f);
        PrimitiveDrawer::drawCube(Vec3(-2.05f, 2.75f, 0.0f), Vec3(4.1f, 5.45f, 0.36f), metalTex, true);
        glColor3f(0.96f, 0.82f, 0.24f);
        PrimitiveDrawer::drawSphere(Vec3(-3.35f, 2.65f, -0.26f), 0.30f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(-3.35f, 2.65f, 0.26f), 0.30f, 0, 10, 8, true);
        glPopMatrix();

        // Interactive bedroom lamp
        glColor3f(0.34f, 0.38f, 0.44f);
        PrimitiveDrawer::drawCylinder(Vec3(0.6f, 1.40f, 4.4f), 0.12f, 0.80f, metalTex, 10, true);
        glColor3f(lampOn ? 1.0f : 0.45f, lampOn ? 0.92f : 0.40f, lampOn ? 0.48f : 0.32f);
        PrimitiveDrawer::drawCone(Vec3(0.6f, 2.15f, 4.4f), 0.52f, 0.72f, 0, 12, true);
        glPopAttrib();

        glPopMatrix();
    }

    void renderMirrors() const {
        Vec3 mirrorPos = toWorld(Vec3(-2.8f, 3.8f, 5.54f));
        Vec3 mirrorNorm = dirToWorld(Vec3(0.0f, 0.0f, -1.0f));
        PrimitiveDrawer::drawPlanarMirror(mirrorPos, mirrorNorm, 3.7f, 4.3f, [this]() {
            if (interiorList) {
                glPushMatrix();
                glTranslatef(center.x, center.y, center.z);
                glRotatef(yawDeg, 0, 1, 0);
                glCallList(interiorList);
                glPopMatrix();
            }
            });
    }

    void renderTransparent() const {
        glPushMatrix();
        glTranslatef(center.x, center.y, center.z);
        glRotatef(yawDeg, 0, 1, 0);
        glPushAttrib(GL_CURRENT_BIT);
        glColor4f(0.46f, 0.88f, 0.98f, 0.34f);

        // Glass discs seated neatly inside each circular porthole frame
        glPushMatrix();
        glTranslatef(0.0f, 8.5f, -9.85f); glRotatef(180.0f, 0, 1, 0); glRotatef(-10.0f, 1, 0, 0);
        glTranslatef(0.0f, 0.0f, 0.12f);
        drawGlassDisc(1.15f);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(-9.70f, 5.4f, -2.24f); glRotatef(-103.0f, 0, 1, 0);
        glTranslatef(0.0f, 0.0f, 0.12f);
        drawGlassDisc(1.15f);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(9.70f, 5.4f, -2.24f); glRotatef(103.0f, 0, 1, 0);
        glTranslatef(0.0f, 0.0f, 0.12f);
        drawGlassDisc(1.15f);
        glPopMatrix();

        glPopAttrib();
        glPopMatrix();
    }

    bool isNearDoor(const Vec3& camPos) const {
        Vec3 d = toWorld(Vec3(0.0f, 0.0f, -9.45f));
        float dx = camPos.x - d.x, dz = camPos.z - d.z;
        return (dx * dx + dz * dz) <= (11.5f * 11.5f);
    }

    bool isNearLamp(const Vec3& camPos) const {
        Vec3 l = toWorld(Vec3(0.6f, 0.0f, 4.4f));
        float dx = camPos.x - l.x, dz = camPos.z - l.z;
        return (dx * dx + dz * dz) <= (5.5f * 5.5f);
    }

    bool isInside(const Vec3& camPos) const {
        Vec3 p = toLocal(camPos);
        return std::fabs(p.x) < 5.8f && std::fabs(p.z) < 5.8f && p.y >= 0.0f && p.y <= 10.2f;
    }

    bool toggleDoor() {
        doorOpen = !doorOpen;
        CollisionManager* cm = CollisionManager::getInstance();
        for (int id : doorColliderIds) cm->setBoxActive(id, !doorOpen);
        return doorOpen;
    }

    bool toggleLamp() {
        lampOn = !lampOn;
        return lampOn;
    }
};
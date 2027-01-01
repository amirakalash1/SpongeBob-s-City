#pragma once
#pragma once

#include "../../Core/CollisionManager.h"
#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

#include <GL/freeglut.h>

#include <cmath>

class ParkControlRoom {
private:
    Vec3 center;
    Vec3 doorPos;
    int doorColliderId = -1;
    bool doorOpen = false;
    float doorAngle = 0.0f;

    GLuint roomList = 0;
    GLuint wallTex = 0, metalTex = 0, posterTex = 0;

    static void drawWallPoster(float w, float h, GLuint texId) {
        float hw = w * 0.5f, hh = h * 0.5f;
        glPushAttrib(GL_ENABLE_BIT);
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(texId);
        glBegin(GL_QUADS);
        glNormal3f(0, 0, 1);
        glTexCoord2f(0, 0); glVertex3f(-hw, -hh, 0);
        glTexCoord2f(1, 0); glVertex3f(hw, -hh, 0);
        glTexCoord2f(1, 1); glVertex3f(hw, hh, 0);
        glTexCoord2f(0, 1); glVertex3f(-hw, hh, 0);
        glEnd();
        glPopAttrib();
    }

public:
    // Door faces +Z toward the park entrance road; observation window (-X) overlooks Jellyfish Field & Ferris wheel
    ParkControlRoom(const Vec3& pos)
        : center(pos), doorPos(pos + Vec3(0.0f, 0.0f, 5.0f)) {
    }

    ~ParkControlRoom() {
        if (roomList) glDeleteLists(roomList, 1);
    }

    void init(GLuint wall, GLuint metal, GLuint poster) {
        wallTex = wall; metalTex = metal; posterTex = poster;

        CollisionManager* cm = CollisionManager::getInstance();
        // Solid walls (including across West observation window so player can ONLY enter via door!)
        cm->addBox(center + Vec3(-5.3f, 0.0f, -5.0f), center + Vec3(-4.7f, 8.2f, 5.0f)); // West (blocks glass)
        cm->addBox(center + Vec3(4.7f, 0.0f, -5.0f), center + Vec3(5.3f, 8.2f, 5.0f)); // East
        cm->addBox(center + Vec3(-5.0f, 0.0f, -5.3f), center + Vec3(5.0f, 8.2f, -4.7f)); // Back (-Z)
        cm->addBox(center + Vec3(-5.0f, 0.0f, 4.7f), center + Vec3(-1.8f, 8.2f, 5.3f)); // Front-L (+Z)
        cm->addBox(center + Vec3(1.8f, 0.0f, 4.7f), center + Vec3(5.0f, 8.2f, 5.3f)); // Front-R (+Z)

        // Dynamic front door collider
        doorColliderId = cm->addBox(
            doorPos + Vec3(-1.8f, 0.0f, -0.5f), doorPos + Vec3(1.8f, 5.3f, 0.5f));

        roomList = glGenLists(1);
        glNewList(roomList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT);

        // Floor & roof
        glColor3f(0.32f, 0.42f, 0.50f);
        PrimitiveDrawer::drawCube(center + Vec3(0.0f, 0.1f, 0.0f), Vec3(10.2f, 0.2f, 10.2f), wallTex, true);
        glColor3f(0.26f, 0.38f, 0.48f);
        PrimitiveDrawer::drawCube(center + Vec3(0.0f, 8.2f, 0.0f), Vec3(10.8f, 0.6f, 10.8f), metalTex, true);

        // Back (-Z) & East (+X) solid walls
        glColor3f(0.46f, 0.62f, 0.74f);
        PrimitiveDrawer::drawCube(center + Vec3(0.0f, 4.0f, -5.0f), Vec3(10.4f, 8.0f, 0.5f), wallTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(5.0f, 4.0f, 0.0f), Vec3(0.5f, 8.0f, 10.4f), wallTex, true);

        // Front (+Z) wall split around doorway (x in [-1.75, +1.75], y < 5.2)
        PrimitiveDrawer::drawCube(center + Vec3(-3.4f, 4.0f, 5.0f), Vec3(3.4f, 8.0f, 0.5f), wallTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(3.4f, 4.0f, 5.0f), Vec3(3.4f, 8.0f, 0.5f), wallTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(0.0f, 6.6f, 5.0f), Vec3(3.6f, 2.8f, 0.5f), wallTex, true);

        // West (-X) wall split around observation window overlooking jellyfish field
        PrimitiveDrawer::drawCube(center + Vec3(-5.0f, 4.0f, -3.8f), Vec3(0.5f, 8.0f, 2.4f), wallTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(-5.0f, 4.0f, 3.8f), Vec3(0.5f, 8.0f, 2.4f), wallTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(-5.0f, 1.3f, 0.0f), Vec3(0.5f, 2.6f, 5.2f), wallTex, true);
        PrimitiveDrawer::drawCube(center + Vec3(-5.0f, 6.8f, 0.0f), Vec3(0.5f, 2.4f, 5.2f), wallTex, true);

        // Control console facing West observation window
        glColor3f(0.24f, 0.30f, 0.36f);
        PrimitiveDrawer::drawCube(center + Vec3(-3.0f, 1.2f, 0.0f), Vec3(1.6f, 2.2f, 4.8f), metalTex, true);
        glColor3f(0.20f, 0.88f, 0.96f);
        PrimitiveDrawer::drawCube(center + Vec3(-2.75f, 2.65f, -1.2f), Vec3(0.26f, 1.0f, 1.5f), 0, true);
        glColor3f(0.32f, 0.96f, 0.56f);
        PrimitiveDrawer::drawCube(center + Vec3(-2.75f, 2.65f, 1.2f), Vec3(0.26f, 1.0f, 1.5f), 0, true);

        // Mirror frame on Back (-Z) wall facing +Z
        glColor3f(0.68f, 0.74f, 0.80f);
        PrimitiveDrawer::drawCube(center + Vec3(0.4f, 4.0f, -4.68f), Vec3(5.0f, 4.0f, 0.14f), metalTex, true);

        // Framed Jellyfish Fields poster on East (+X) interior wall facing -X
        glColor3f(0.48f, 0.30f, 0.16f);
        PrimitiveDrawer::drawCube(center + Vec3(4.68f, 4.2f, 0.0f), Vec3(0.14f, 3.6f, 3.6f), 0, true);
        glColor3f(1.0f, 1.0f, 1.0f);
        glPushMatrix();
        glTranslatef(center.x + 4.58f, center.y + 4.2f, center.z);
        glRotatef(-90.0f, 0, 1, 0);
        drawWallPoster(3.2f, 3.2f, posterTex);
        glPopMatrix();

        // Roof sonar beacon
        glColor3f(0.62f, 0.68f, 0.74f);
        PrimitiveDrawer::drawCylinder(center + Vec3(0.0f, 8.5f, 0.0f), 0.22f, 3.5f, metalTex, 10, true);
        glColor3f(0.28f, 0.90f, 1.0f);
        PrimitiveDrawer::drawSphere(center + Vec3(0.0f, 12.2f, 0.0f), 0.55f, 0, 12, 10, true);

        glPopAttrib();
        glEndList();
    }

    void update(float dt) {
        doorAngle += ((doorOpen ? 95.0f : 0.0f) - doorAngle) * Math::clamp(dt * 6.0f, 0.0f, 1.0f);
    }

    void renderOpaque(bool ferrisRunning) const {
        if (roomList) glCallList(roomList);

        glPushAttrib(GL_CURRENT_BIT);
        // Swinging front door (+Z side, swings inward)
        glPushMatrix();
        glTranslatef(doorPos.x - 1.70f, doorPos.y, doorPos.z);
        glRotatef(doorAngle, 0, 1, 0);
        glColor3f(0.28f, 0.56f, 0.72f);
        PrimitiveDrawer::drawCube(Vec3(1.70f, 2.6f, 0.0f), Vec3(3.4f, 5.15f, 0.30f), metalTex, true);
        glColor3f(0.96f, 0.86f, 0.24f);
        PrimitiveDrawer::drawSphere(Vec3(2.85f, 2.5f, 0.22f), 0.22f, 0, 10, 8, true);
        PrimitiveDrawer::drawSphere(Vec3(2.85f, 2.5f, -0.22f), 0.22f, 0, 10, 8, true);
        glPopMatrix();

        // Ferris-wheel toggle button indicator on control console (Green = ON, Red = PAUSED)
        glColor3f(ferrisRunning ? 0.20f : 0.95f, ferrisRunning ? 0.95f : 0.22f, 0.20f);
        PrimitiveDrawer::drawSphere(center + Vec3(-2.35f, 2.45f, 0.0f), 0.26f, 0, 10, 8, true);
        glPopAttrib();
    }

    void renderMirrors() const {
        Vec3 mirrorPos = center + Vec3(0.4f, 4.0f, -4.58f);
        Vec3 mirrorNorm(0.0f, 0.0f, 1.0f);
        PrimitiveDrawer::drawPlanarMirror(mirrorPos, mirrorNorm, 4.6f, 3.6f, [this]() {
            if (roomList) glCallList(roomList);
            });
    }

    void renderTransparent() const {
        glPushAttrib(GL_CURRENT_BIT);
        glColor4f(0.45f, 0.86f, 0.98f, 0.34f);
        PrimitiveDrawer::drawCube(center + Vec3(-5.0f, 4.1f, 0.0f), Vec3(0.14f, 3.0f, 5.0f), 0, true);
        glPopAttrib();
    }

    bool isNearDoor(const Vec3& camPos) const {
        float dx = camPos.x - doorPos.x, dz = camPos.z - doorPos.z;
        return (dx * dx + dz * dz) <= (10.5f * 10.5f);
    }

    bool isNearConsole(const Vec3& camPos) const {
        Vec3 c = center + Vec3(-2.5f, 0.0f, 0.0f);
        float dx = camPos.x - c.x, dz = camPos.z - c.z;
        return (dx * dx + dz * dz) <= (4.8f * 4.8f);
    }

    bool toggleDoor() {
        doorOpen = !doorOpen;
        CollisionManager::getInstance()->setBoxActive(doorColliderId, !doorOpen);
        return doorOpen;
    }

    Vec3 getLightPos() const { return center + Vec3(0.0f, 7.2f, 0.0f); }
};
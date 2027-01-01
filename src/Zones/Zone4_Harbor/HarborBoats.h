#pragma once
#pragma once

#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"

#include <GL/freeglut.h>

#include <cmath>

class HarborBoats {
private:
    GLuint boatList = 0;

public:
    HarborBoats() = default;

    ~HarborBoats() {
        if (boatList) glDeleteLists(boatList, 1);
    }

    void init(GLuint woodTex) {
        boatList = glGenLists(1);
        glNewList(boatList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat woodSpec[4] = { 0.18f, 0.15f, 0.12f, 1.0f };
        const GLfloat noEmit[4] = { 0, 0, 0, 1 };
        glMaterialfv(GL_FRONT, GL_SPECULAR, woodSpec);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glMaterialf(GL_FRONT, GL_SHININESS, 16.0f);

        // Keel & wooden hull sidewalls
        glColor3f(0.44f, 0.27f, 0.14f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.25f, 0.0f), Vec3(2.8f, 0.45f, 6.2f), woodTex, true);

        glColor3f(0.58f, 0.36f, 0.19f);
        PrimitiveDrawer::drawCube(Vec3(-1.35f, 0.85f, 0.0f), Vec3(0.26f, 1.05f, 6.2f), woodTex, true);
        PrimitiveDrawer::drawCube(Vec3(1.35f, 0.85f, 0.0f), Vec3(0.26f, 1.05f, 6.2f), woodTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.85f, 3.0f), Vec3(2.96f, 1.05f, 0.28f), woodTex, true);

        // Pointed bow (-Z)
        glColor3f(0.52f, 0.32f, 0.17f);
        glPushMatrix();
        glTranslatef(0.0f, 0.78f, -3.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        PrimitiveDrawer::drawCone(Vec3(0, 0, 0), 1.48f, 2.2f, woodTex, 4, true);
        glPopMatrix();

        // Deep red gunwale rail
        glColor3f(0.74f, 0.18f, 0.16f);
        PrimitiveDrawer::drawCube(Vec3(-1.38f, 1.42f, 0.0f), Vec3(0.32f, 0.16f, 6.3f), 0, true);
        PrimitiveDrawer::drawCube(Vec3(1.38f, 1.42f, 0.0f), Vec3(0.32f, 0.16f, 6.3f), 0, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 1.42f, 3.02f), Vec3(3.04f, 0.16f, 0.32f), 0, true);

        // Rowing benches & small mast
        glColor3f(0.68f, 0.48f, 0.26f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.92f, -0.8f), Vec3(2.5f, 0.16f, 0.72f), woodTex, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.92f, 1.4f), Vec3(2.5f, 0.16f, 0.72f), woodTex, true);

        glColor3f(0.40f, 0.26f, 0.14f);
        PrimitiveDrawer::drawCylinder(Vec3(0.0f, 0.45f, -1.6f), 0.12f, 3.6f, woodTex, 8, true);
        glColor3f(0.86f, 0.82f, 0.74f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 3.2f, -1.45f), Vec3(2.2f, 0.85f, 0.12f), 0, true);

        glPopAttrib();
        glEndList();
    }

    void renderOpaque(float time) const {
        if (!boatList) return;

        // West moored boat
        glPushMatrix();
        glTranslatef(41.2f, 0.35f + 0.18f * std::sin(time * 1.6f), -53.0f);
        glRotatef(6.0f + 2.2f * std::sin(time * 1.1f), 0, 1, 0);
        glRotatef(2.5f * std::sin(time * 1.3f), 0, 0, 1);
        glCallList(boatList);
        glPopMatrix();

        // East moored boat
        glPushMatrix();
        glTranslatef(58.8f, 0.35f + 0.18f * std::sin(time * 1.5f + 2.1f), -44.0f);
        glRotatef(174.0f + 2.0f * std::cos(time * 1.0f), 0, 1, 0);
        glRotatef(2.4f * std::cos(time * 1.4f), 0, 0, 1);
        glCallList(boatList);
        glPopMatrix();
    }
};
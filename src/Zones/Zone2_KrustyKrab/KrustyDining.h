#pragma once
#pragma once

#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"

#include <GL/freeglut.h>

class KrustyDining {
private:
    GLuint diningList = 0;
    GLuint woodTex = 0, metalTex = 0;

public:
    KrustyDining() = default;

    ~KrustyDining() {
        if (diningList) glDeleteLists(diningList, 1);
    }

    void init(GLuint wood, GLuint metal) {
        woodTex = wood;
        metalTex = metal;

        diningList = glGenLists(1);
        glNewList(diningList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat noEmit[4] = { 0, 0, 0, 1 };
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);

        // 1. Main wooden plank restaurant floor (spans entire 20x22 interior)
        glColor3f(0.86f, 0.68f, 0.46f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.10f, 1.0f), Vec3(19.6f, 0.20f, 21.6f), woodTex, true);

        // 2. Four signature Krusty Krab barrel tables with red-and-white life-preserver tops & barrel stools
        const Vec3 tables[4] = {
            Vec3(-5.8f, 0.20f, -6.2f), Vec3(-5.8f, 0.20f, -0.6f),
            Vec3(5.8f, 0.20f, -6.2f), Vec3(5.8f, 0.20f, -0.6f)
        };
        for (const Vec3& tp : tables) {
            glColor3f(0.68f, 0.46f, 0.26f);
            PrimitiveDrawer::drawCylinder(tp, 0.58f, 1.75f, woodTex, 14, true);

            // Life-preserver tabletop
            glColor3f(0.96f, 0.94f, 0.90f);
            PrimitiveDrawer::drawCylinder(tp + Vec3(0.0f, 1.75f, 0.0f), 1.55f, 0.22f, 0, 18, true);
            glColor3f(0.86f, 0.18f, 0.16f);
            PrimitiveDrawer::drawCylinder(tp + Vec3(0.0f, 1.78f, 0.0f), 1.58f, 0.09f, 0, 18, true);

            // Wooden barrel stools
            glColor3f(0.60f, 0.40f, 0.22f);
            PrimitiveDrawer::drawCylinder(tp + Vec3(-1.95f, 0.0f, 0.0f), 0.52f, 1.00f, woodTex, 10, true);
            PrimitiveDrawer::drawCylinder(tp + Vec3(1.95f, 0.0f, 0.0f), 0.52f, 1.00f, woodTex, 10, true);
        }

        // 3. Squidward's iconic BOAT-SHAPED cash register counter facing the front doors (-Z)
        glColor3f(0.72f, 0.48f, 0.28f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 1.25f, -0.8f), Vec3(6.4f, 2.15f, 1.70f), woodTex, true);
        // Pointed boat bow & stern tips on ±X ends
        glPushMatrix();
        glTranslatef(-3.2f, 1.25f, -0.8f);
        glRotatef(90.0f, 0, 0, 1);
        PrimitiveDrawer::drawCone(Vec3(0, 0, 0), 1.10f, 1.65f, woodTex, 10, true);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(3.2f, 1.25f, -0.8f);
        glRotatef(-90.0f, 0, 0, 1);
        PrimitiveDrawer::drawCone(Vec3(0, 0, 0), 1.10f, 1.65f, woodTex, 10, true);
        glPopMatrix();
        // Boat gunwale trim strip
        glColor3f(0.86f, 0.20f, 0.16f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 2.38f, -0.8f), Vec3(6.6f, 0.16f, 1.82f), 0, true);

        // Metallic cash register & brass service bell
        glColor3f(0.78f, 0.82f, 0.86f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 2.90f, -0.8f), Vec3(1.15f, 0.88f, 0.90f), metalTex, true);
        glColor3f(0.96f, 0.82f, 0.20f);
        PrimitiveDrawer::drawSphere(Vec3(1.35f, 2.60f, -1.05f), 0.20f, 0, 10, 8, true);

        // 4. Kitchen divider wall at local z = +3.0 (with order pass-through window & central doorway)
        glColor3f(0.88f, 0.78f, 0.62f);
        PrimitiveDrawer::drawCube(Vec3(-8.4f, 4.2f, 3.0f), Vec3(3.2f, 8.4f, 0.50f), woodTex, true); // Far-Left
        PrimitiveDrawer::drawCube(Vec3(-5.1f, 1.7f, 3.0f), Vec3(3.4f, 3.4f, 0.50f), woodTex, true); // Under order window
        PrimitiveDrawer::drawCube(Vec3(-5.1f, 7.0f, 3.0f), Vec3(3.4f, 2.8f, 0.50f), woodTex, true); // Above order window
        PrimitiveDrawer::drawCube(Vec3(-2.65f, 4.2f, 3.0f), Vec3(1.5f, 8.4f, 0.50f), woodTex, true);// Between window & door
        PrimitiveDrawer::drawCube(Vec3(0.0f, 6.9f, 3.0f), Vec3(3.8f, 3.0f, 0.50f), woodTex, true); // Above kitchen door
        PrimitiveDrawer::drawCube(Vec3(5.95f, 4.2f, 3.0f), Vec3(8.1f, 8.4f, 0.50f), woodTex, true);// Right solid wall

        // Order window wooden serving shelf + fresh Krabby Patty waiting for pickup!
        glColor3f(0.66f, 0.44f, 0.24f);
        PrimitiveDrawer::drawCube(Vec3(-5.1f, 3.45f, 3.0f), Vec3(3.5f, 0.16f, 1.05f), woodTex, true);
        glColor3f(0.95f, 0.95f, 0.95f);
        PrimitiveDrawer::drawCylinder(Vec3(-5.1f, 3.55f, 2.9f), 0.52f, 0.08f, 0, 12, true);
        glColor3f(0.90f, 0.68f, 0.28f); // Top bun
        PrimitiveDrawer::drawSphere(Vec3(-5.1f, 3.82f, 2.9f), 0.34f, 0, 10, 8, true);

        // 5. "GALLEY GRUB" Menu Board mounted on divider wall facing -Z (toward diners)
        glColor3f(0.46f, 0.30f, 0.16f);
        PrimitiveDrawer::drawCube(Vec3(4.8f, 6.2f, 2.68f), Vec3(5.8f, 2.8f, 0.16f), woodTex, true);
        glColor3f(0.96f, 0.91f, 0.74f);
        PrimitiveDrawer::drawCube(Vec3(4.8f, 6.2f, 2.58f), Vec3(5.2f, 2.2f, 0.08f), 0, true);
        glColor3f(0.84f, 0.18f, 0.16f);
        PrimitiveDrawer::drawCube(Vec3(4.8f, 6.85f, 2.52f), Vec3(4.2f, 0.32f, 0.06f), 0, true);
        glColor3f(0.22f, 0.24f, 0.28f);
        PrimitiveDrawer::drawCube(Vec3(4.8f, 6.15f, 2.52f), Vec3(4.0f, 0.20f, 0.06f), 0, true);
        PrimitiveDrawer::drawCube(Vec3(4.8f, 5.55f, 2.52f), Vec3(3.6f, 0.20f, 0.06f), 0, true);

        // 6. Dining Hall Mirror wooden frame on East interior wall (+X facing -X)
        glColor3f(0.60f, 0.38f, 0.20f);
        PrimitiveDrawer::drawCube(Vec3(9.62f, 4.4f, -3.5f), Vec3(0.16f, 4.5f, 5.6f), woodTex, true);

        glPopAttrib();
        glEndList();
    }

    void renderStaticList() const {
        if (diningList) glCallList(diningList);
    }

    void renderOpaque(float kitchenDoorAngle) const {
        if (diningList) glCallList(diningList);

        // Animated swinging kitchen porthole door (hinged at x = -1.85, z = +3.0, swings into kitchen +Z)
        glPushAttrib(GL_CURRENT_BIT);
        glPushMatrix();
        glTranslatef(-1.85f, 0.15f, 3.0f);
        glRotatef(-kitchenDoorAngle, 0, 1, 0);

        glColor3f(0.74f, 0.46f, 0.26f);
        PrimitiveDrawer::drawCube(Vec3(1.85f, 2.60f, 0.0f), Vec3(3.65f, 5.20f, 0.28f), woodTex, true);
        // Round stainless-steel porthole accent on kitchen door
        glColor3f(0.84f, 0.88f, 0.92f);
        PrimitiveDrawer::drawSphere(Vec3(1.85f, 3.80f, -0.18f), 0.42f, metalTex, 12, 10, true);
        PrimitiveDrawer::drawSphere(Vec3(1.85f, 3.80f, 0.18f), 0.42f, metalTex, 12, 10, true);

        glPopMatrix();
        glPopAttrib();
    }

    void renderTransparent() const {
        glPushAttrib(GL_CURRENT_BIT);
        glColor4f(0.62f, 0.90f, 0.96f, 0.26f);
        // Translucent order pass-through window pane
        PrimitiveDrawer::drawCube(Vec3(-5.1f, 4.5f, 3.0f), Vec3(3.3f, 2.1f, 0.12f), 0, true);
        glPopAttrib();
    }
};
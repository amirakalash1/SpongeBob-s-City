#pragma once
#pragma once

#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"

#include <GL/freeglut.h>

class KrustyKitchen {
private:
    GLuint kitchenList = 0;

public:
    KrustyKitchen() = default;

    ~KrustyKitchen() {
        if (kitchenList) glDeleteLists(kitchenList, 1);
    }

    void init(GLuint tileTex, GLuint woodTex, GLuint metalTex) {
        kitchenList = glGenLists(1);
        glNewList(kitchenList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat metalSpec[4] = { 0.72f, 0.78f, 0.84f, 1.0f };
        const GLfloat noEmit[4] = { 0, 0, 0, 1 };
        glMaterialfv(GL_FRONT, GL_SPECULAR, metalSpec);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glMaterialf(GL_FRONT, GL_SHININESS, 56.0f);

        // 1. Classic checkered kitchen tile floor (z in [+3.3, +11.6])
        glColor3f(0.92f, 0.96f, 0.98f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 0.22f, 7.5f), Vec3(19.2f, 0.10f, 8.2f), tileTex, true);

        // 2. SpongeBob's Grill Station along back-left (+Z = +9.8, -X = -5.2)
        glColor3f(0.76f, 0.82f, 0.86f);
        PrimitiveDrawer::drawCube(Vec3(-5.2f, 1.40f, 9.8f), Vec3(5.6f, 2.4f, 2.4f), metalTex, true);
        glColor3f(0.18f, 0.18f, 0.20f); // Dark griddle surface
        PrimitiveDrawer::drawCube(Vec3(-5.2f, 2.68f, 9.8f), Vec3(5.1f, 0.20f, 1.95f), 0, true);
        // Overhead steel exhaust hood
        glColor3f(0.70f, 0.76f, 0.82f);
        PrimitiveDrawer::drawCube(Vec3(-5.2f, 6.60f, 9.8f), Vec3(5.8f, 1.4f, 2.6f), metalTex, true);

        // 3 sizzling Krabby Patties on the grill + SpongeBob's golden spatula
        glColor3f(0.48f, 0.22f, 0.10f);
        for (float px : { -6.8f, -5.2f, -3.6f }) {
            PrimitiveDrawer::drawCylinder(Vec3(px, 2.78f, 9.8f), 0.48f, 0.24f, 0, 12, true);
        }
        glColor3f(0.90f, 0.92f, 0.96f);
        PrimitiveDrawer::drawCube(Vec3(-2.8f, 3.55f, 9.6f), Vec3(0.16f, 2.1f, 0.10f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(-2.8f, 4.60f, 9.6f), Vec3(0.72f, 0.62f, 0.08f), metalTex, true);

        // 3. Preparation counter along back-right (+X = +5.0, +Z = +9.8)
        glColor3f(0.78f, 0.84f, 0.88f);
        PrimitiveDrawer::drawCube(Vec3(5.0f, 1.30f, 9.8f), Vec3(5.6f, 2.2f, 2.2f), metalTex, true);
        // Stacked Krabby Patty buns + ketchup & mustard bottles
        glColor3f(0.92f, 0.70f, 0.28f);
        PrimitiveDrawer::drawSphere(Vec3(3.8f, 2.70f, 9.8f), 0.52f, 0, 12, 10, true);
        PrimitiveDrawer::drawSphere(Vec3(5.0f, 2.70f, 9.8f), 0.52f, 0, 12, 10, true);
        glColor3f(0.88f, 0.14f, 0.12f); // Ketchup
        PrimitiveDrawer::drawCylinder(Vec3(6.4f, 2.40f, 9.9f), 0.22f, 0.92f, 0, 10, true);
        glColor3f(0.96f, 0.84f, 0.14f); // Mustard
        PrimitiveDrawer::drawCylinder(Vec3(7.1f, 2.40f, 9.5f), 0.22f, 0.92f, 0, 10, true);

        // Metal storage shelves & colorful sauce cans on back wall
        glColor3f(0.66f, 0.72f, 0.78f);
        PrimitiveDrawer::drawCube(Vec3(5.0f, 5.1f, 11.1f), Vec3(5.4f, 0.20f, 1.1f), metalTex, true);
        PrimitiveDrawer::drawCube(Vec3(5.0f, 6.6f, 11.1f), Vec3(5.4f, 0.20f, 1.1f), metalTex, true);
        glColor3f(0.24f, 0.70f, 0.36f);
        PrimitiveDrawer::drawCylinder(Vec3(3.8f, 5.2f, 11.1f), 0.26f, 0.72f, 0, 10, true);
        glColor3f(0.94f, 0.48f, 0.16f);
        PrimitiveDrawer::drawCylinder(Vec3(5.0f, 5.2f, 11.1f), 0.26f, 0.72f, 0, 10, true);
        glColor3f(0.26f, 0.54f, 0.90f);
        PrimitiveDrawer::drawCylinder(Vec3(6.2f, 6.7f, 11.1f), 0.26f, 0.72f, 0, 10, true);

        // 4. Kitchen Sink & Wooden Storage Cabinet on right side (+X = +3.2..+7.6, z = +5.6)
        glColor3f(0.68f, 0.74f, 0.80f);
        PrimitiveDrawer::drawCube(Vec3(3.4f, 1.10f, 5.8f), Vec3(3.4f, 2.2f, 1.7f), metalTex, true);
        glColor3f(0.22f, 0.38f, 0.48f);
        PrimitiveDrawer::drawCube(Vec3(3.4f, 2.25f, 5.8f), Vec3(2.6f, 0.14f, 1.2f), 0, true);
        glColor3f(0.80f, 0.84f, 0.88f);
        PrimitiveDrawer::drawCylinder(Vec3(3.4f, 2.35f, 5.2f), 0.07f, 0.65f, metalTex, 10, true);
        PrimitiveDrawer::drawCube(Vec3(3.4f, 2.98f, 5.45f), Vec3(0.12f, 0.12f, 0.55f), metalTex, true);

        glColor3f(0.66f, 0.44f, 0.26f);
        PrimitiveDrawer::drawCube(Vec3(7.8f, 1.50f, 6.0f), Vec3(2.6f, 3.0f, 1.7f), woodTex, true);

        // 5. Secret Krabby Patty Formula Bottle framed on back center wall (+Z = 11.35)
        glColor3f(0.56f, 0.34f, 0.16f);
        PrimitiveDrawer::drawCube(Vec3(-0.2f, 5.0f, 11.35f), Vec3(2.6f, 2.2f, 0.45f), woodTex, true);
        glColor3f(0.95f, 0.88f, 0.58f);
        PrimitiveDrawer::drawCube(Vec3(-0.2f, 5.0f, 11.08f), Vec3(2.0f, 1.6f, 0.08f), 0, true);
        // Glowing golden formula bottle silhouette
        const GLfloat formulaEmit[4] = { 0.45f, 0.36f, 0.10f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, formulaEmit);
        glColor3f(0.98f, 0.86f, 0.30f);
        PrimitiveDrawer::drawCylinder(Vec3(-0.2f, 4.35f, 10.95f), 0.26f, 1.15f, 0, 10, true);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);

        glPopAttrib();
        glEndList();
    }

    void renderOpaque() const {
        if (kitchenList) glCallList(kitchenList);
    }
};
#pragma once
#pragma once

#include "../../Core/CollisionManager.h"
#include "../../Core/MathTypes.h"
#include "../../Core/PrimitiveDrawer.h"
#include "../../Core/TextureManager.h"

#include <GL/freeglut.h>

#include <cmath>
#include <vector>

class ParkEnvironment {
private:
    struct Jellyfish {
        Vec3 basePos;
        Vec3 pos;
        float phase = 0.0f;
        float speed = 1.4f;
        float amp = 1.2f;
        float scale = 1.0f;
        bool isCyan = false;
    };

    Vec3 zoneCenter;
    Vec3 archPos;
    float archYawDeg;
    float animTime = 0.0f;

    std::vector<Jellyfish> swarm;
    GLuint staticList = 0;
    GLuint rockTex = 0, coralTex = 0, woodTex = 0;
    GLuint jellyTex = 0, signTextTex = 0, signPosterTex = 0;

    static void drawTexturedQuad(float w, float h, GLuint texId) {
        float hw = w * 0.5f, hh = h * 0.5f;
        glPushAttrib(GL_ENABLE_BIT);
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(texId);
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hw, -hh, 0.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(hw, -hh, 0.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(hw, hh, 0.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hw, hh, 0.0f);
        glEnd();
        glPopAttrib();
    }

    // Sculpted SpongeBob-style jellyfish bell dome + lower rim skirt
    void drawJellyBell(float r) const {
        const int slices = 20, stacks = 10;
        glPushAttrib(GL_ENABLE_BIT);
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(jellyTex);

        glBegin(GL_QUADS);
        for (int st = 0; st < stacks; ++st) {
            float t0 = static_cast<float>(st) / stacks;
            float t1 = static_cast<float>(st + 1) / stacks;
            float e0 = -0.18f + t0 * (MATH_PI * 0.5f + 0.18f);
            float e1 = -0.18f + t1 * (MATH_PI * 0.5f + 0.18f);

            float r0 = r * std::cos(e0) * (st == 0 ? 1.08f : 1.0f);
            float r1 = r * std::cos(e1);
            float y0 = r * 0.85f * std::sin(e0);
            float y1 = r * 0.85f * std::sin(e1);

            for (int sl = 0; sl < slices; ++sl) {
                float u0 = static_cast<float>(sl) / slices;
                float u1 = static_cast<float>(sl + 1) / slices;
                float a0 = u0 * 2.0f * MATH_PI, a1 = u1 * 2.0f * MATH_PI;
                float c0 = std::cos(a0), s0 = std::sin(a0);
                float c1 = std::cos(a1), s1 = std::sin(a1);

                glNormal3f(c0 * std::cos(e0), std::sin(e0), s0 * std::cos(e0));
                glTexCoord2f(u0 * 2.0f, t0); glVertex3f(r0 * c0, y0, r0 * s0);

                glNormal3f(c0 * std::cos(e1), std::sin(e1), s0 * std::cos(e1));
                glTexCoord2f(u0 * 2.0f, t1); glVertex3f(r1 * c0, y1, r1 * s0);

                glNormal3f(c1 * std::cos(e1), std::sin(e1), s1 * std::cos(e1));
                glTexCoord2f(u1 * 2.0f, t1); glVertex3f(r1 * c1, y1, r1 * s1);

                glNormal3f(c1 * std::cos(e0), std::sin(e0), s1 * std::cos(e0));
                glTexCoord2f(u1 * 2.0f, t0); glVertex3f(r0 * c1, y0, r0 * s1);
            }
        }
        glEnd();
        glPopAttrib();
    }

public:
    ParkEnvironment(const Vec3& center)
        : zoneCenter(center),
        archPos(-33.4f, 0.0f, -26.6f),
        archYawDeg(51.5f) {
    }

    ~ParkEnvironment() {
        if (staticList) glDeleteLists(staticList, 1);
    }

    void init(GLuint rock, GLuint coral, GLuint wood,
        GLuint jelly, GLuint signText, GLuint signPoster) {
        rockTex = rock; coralTex = coral; woodTex = wood;
        jellyTex = jelly; signTextTex = signText; signPosterTex = signPoster;

        CollisionManager* cm = CollisionManager::getInstance();

        // 5 rock formations cleanly outside the incoming diagonal road & Ferris wheel
        const Vec3 rockOffsets[5] = {
            Vec3(-18.0f, 0.0f,   6.0f),
            Vec3(-24.0f, 0.0f, -14.0f),
            Vec3(2.0f, 0.0f, -24.0f),
            Vec3(20.0f, 0.0f,  -8.0f),
            Vec3(-8.0f, 0.0f,  22.0f)
        };
        const float rockRadii[5] = { 3.0f, 3.6f, 3.2f, 3.0f, 2.8f };
        for (int i = 0; i < 5; ++i) {
            Vec3 rp = zoneCenter + rockOffsets[i];
            float r = rockRadii[i];
            cm->addBox(rp + Vec3(-r, 0.0f, -r), rp + Vec3(r, r * 1.9f, r));
        }

        // Archway side post colliders (leaves wide 8-unit walkway underneath)
        float rad = Math::radians(archYawDeg);
        float c = std::cos(rad), s = std::sin(rad);
        for (float side : { -4.8f, 4.8f }) {
            Vec3 p(archPos.x + side * c, 0.0f, archPos.z - side * s);
            cm->addBox(p + Vec3(-0.7f, 0.0f, -0.7f), p + Vec3(0.7f, 6.8f, 0.7f));
        }

        // 14 glowing pink & rare cyan jellyfish
        swarm.clear();
        const Vec3 jellyCoords[14] = {
            Vec3(-14.0f,  7.2f,   3.0f), Vec3(-6.0f,  9.2f,  10.0f),
            Vec3(6.0f,  7.0f,  10.0f), Vec3(14.0f,  8.6f,   4.0f),
            Vec3(-18.0f,  8.8f,  -4.0f), Vec3(-2.0f, 10.6f,   2.0f),
            Vec3(10.0f,  7.8f,  12.0f), Vec3(-10.0f,  7.2f,  15.0f),
            Vec3(2.0f, 11.0f,  -2.0f), Vec3(-8.0f,  7.6f, -14.0f),
            Vec3(-20.0f,  9.5f, -10.0f), Vec3(-14.0f,  8.2f,  -8.0f),
            Vec3(18.0f,  7.8f,   6.0f), Vec3(0.0f,  9.2f,  16.0f)
        };
        for (int i = 0; i < 14; ++i) {
            Jellyfish jf;
            jf.basePos = zoneCenter + jellyCoords[i];
            jf.pos = jf.basePos;
            jf.phase = i * 0.65f;
            jf.speed = 1.2f + (i % 5) * 0.28f;
            jf.amp = 1.1f + (i % 3) * 0.42f;
            jf.scale = 0.85f + (i % 4) * 0.16f;
            jf.isCyan = (i % 4 == 3);
            swarm.push_back(jf);
        }

        // Build static park geometry display list
        staticList = glGenLists(1);
        glNewList(staticList, GL_COMPILE);
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT);

        const GLfloat noEmit[4] = { 0, 0, 0, 1 };
        const GLfloat lowSpec[4] = { 0.12f, 0.12f, 0.12f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glMaterialfv(GL_FRONT, GL_SPECULAR, lowSpec);
        glMaterialf(GL_FRONT, GL_SHININESS, 12.0f);

        // 1. Entrance Wooden Archway spanning the road (facing central Rocket)
        glPushMatrix();
        glTranslatef(archPos.x, archPos.y, archPos.z);
        glRotatef(archYawDeg, 0.0f, 1.0f, 0.0f);

        glColor3f(0.56f, 0.36f, 0.18f);
        PrimitiveDrawer::drawCylinder(Vec3(-4.8f, 0.0f, 0.0f), 0.34f, 6.8f, woodTex, 12, true);
        PrimitiveDrawer::drawCylinder(Vec3(4.8f, 0.0f, 0.0f), 0.34f, 6.8f, woodTex, 12, true);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 6.6f, 0.0f), Vec3(10.6f, 0.55f, 0.65f), woodTex, true);

        // Framed overhead banner backing (text drawn cleanly in renderTransparent)
        glColor3f(0.50f, 0.30f, 0.14f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 8.2f, 0.0f), Vec3(7.6f, 3.1f, 0.32f), woodTex, true);
        glColor3f(0.95f, 0.94f, 0.88f);
        PrimitiveDrawer::drawCube(Vec3(0.0f, 8.2f, 0.0f), Vec3(7.0f, 2.55f, 0.38f), 0, true);

        // Scenic Jellyfish Fields poster board beside right post
        glColor3f(0.52f, 0.32f, 0.16f);
        PrimitiveDrawer::drawCylinder(Vec3(6.8f, 0.0f, 0.0f), 0.18f, 3.2f, woodTex, 10, true);
        PrimitiveDrawer::drawCube(Vec3(6.8f, 3.6f, 0.0f), Vec3(3.4f, 3.4f, 0.24f), woodTex, true);
        glColor3f(1.0f, 1.0f, 1.0f);
        glPushMatrix();
        glTranslatef(6.8f, 3.6f, 0.14f);
        drawTexturedQuad(3.0f, 3.0f, signPosterTex);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(6.8f, 3.6f, -0.14f);
        glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
        drawTexturedQuad(3.0f, 3.0f, signPosterTex);
        glPopMatrix();

        glPopMatrix();

        // 2. Rock formations
        glColor3f(0.52f, 0.56f, 0.62f);
        for (int i = 0; i < 5; ++i) {
            Vec3 rp = zoneCenter + rockOffsets[i];
            float r = rockRadii[i];
            glPushMatrix();
            glTranslatef(rp.x, rp.y + r * 0.65f, rp.z);
            glScalef(1.0f, 1.30f, 0.92f);
            PrimitiveDrawer::drawSphere(Vec3(0, 0, 0), r, rockTex, 14, 10, true);
            glPopMatrix();
            PrimitiveDrawer::drawSphere(rp + Vec3(r * 0.6f, r * 0.38f, r * 0.4f), r * 0.52f, rockTex, 10, 8, true);
        }

        // 3. Branching coral reefs (clear of road & buildings)
        const Vec3 coralOffsets[8] = {
            Vec3(-14.0f, 0.0f,  12.0f), Vec3(-2.0f, 0.0f,  18.0f),
            Vec3(14.0f, 0.0f,   2.0f), Vec3(-14.0f, 0.0f, -16.0f),
            Vec3(6.0f, 0.0f, -18.0f), Vec3(22.0f, 0.0f,   4.0f),
            Vec3(-24.0f, 0.0f,   0.0f), Vec3(16.0f, 0.0f, -16.0f)
        };
        for (int i = 0; i < 8; ++i) {
            Vec3 cp = zoneCenter + coralOffsets[i];
            if (i % 3 == 0)      glColor3f(0.92f, 0.36f, 0.58f);
            else if (i % 3 == 1) glColor3f(0.94f, 0.56f, 0.22f);
            else                 glColor3f(0.66f, 0.38f, 0.88f);

            PrimitiveDrawer::drawCylinder(cp, 0.42f, 4.2f, coralTex, 10, true);
            glPushMatrix();
            glTranslatef(cp.x, cp.y + 2.3f, cp.z);
            glRotatef(36.0f, 0, 0, 1);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.26f, 2.2f, coralTex, 8, true);
            glPopMatrix();
            glPushMatrix();
            glTranslatef(cp.x, cp.y + 2.7f, cp.z);
            glRotatef(-40.0f, 1, 0, 0);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.22f, 1.9f, coralTex, 8, true);
            glPopMatrix();
        }

        // 4. Sea anemones
        const Vec3 anemones[4] = {
            zoneCenter + Vec3(12.0f, 0.0f,  -4.0f),
            zoneCenter + Vec3(-12.0f, 0.0f,   4.0f),
            zoneCenter + Vec3(10.0f, 0.0f, -14.0f),
            zoneCenter + Vec3(-20.0f, 0.0f,  -6.0f)
        };
        for (const Vec3& ap : anemones) {
            glColor3f(0.64f, 0.24f, 0.68f);
            PrimitiveDrawer::drawCylinder(ap, 1.1f, 0.8f, coralTex, 12, true);
            glColor3f(0.96f, 0.54f, 0.86f);
            for (int t = 0; t < 5; ++t) {
                glPushMatrix();
                glTranslatef(ap.x, ap.y + 0.75f, ap.z);
                glRotatef(t * 72.0f, 0, 1, 0);
                glRotatef(28.0f, 0, 0, 1);
                PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.13f, 1.15f, 0, 8, true);
                glPopMatrix();
            }
        }

        glPopAttrib();
        glEndList();
    }

    void update(float dt) {
        animTime += dt;
        for (auto& jf : swarm) {
            jf.pos.x = jf.basePos.x + 0.75f * std::sin(jf.phase + animTime * 0.55f);
            jf.pos.y = jf.basePos.y + jf.amp * std::sin(jf.phase + animTime * jf.speed);
            jf.pos.z = jf.basePos.z + 0.75f * std::cos(jf.phase + animTime * 0.45f);
        }
    }

    void renderOpaque() const {
        if (staticList) glCallList(staticList);

        // Swaying multi-segment kelp stalks (placed cleanly away from Ferris wheel & road)
        const Vec3 kelpSpots[6] = {
            zoneCenter + Vec3(-26.0f, 0.0f,   4.0f),
            zoneCenter + Vec3(-22.0f, 0.0f,  -8.0f),
            zoneCenter + Vec3(16.0f, 0.0f,  -2.0f),
            zoneCenter + Vec3(22.0f, 0.0f, -12.0f),
            zoneCenter + Vec3(-4.0f, 0.0f,  24.0f),
            zoneCenter + Vec3(-12.0f, 0.0f, -24.0f)
        };
        glPushAttrib(GL_CURRENT_BIT);
        glColor3f(0.14f, 0.56f, 0.28f);
        for (int i = 0; i < 6; ++i) {
            float sway = 11.0f * std::sin(animTime * 1.6f + i * 0.9f);
            glPushMatrix();
            glTranslatef(kelpSpots[i].x, kelpSpots[i].y, kelpSpots[i].z);
            glRotatef(sway, 0, 0, 1);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.16f, 4.6f, 0, 8, true);
            glTranslatef(0.0f, 4.4f, 0.0f);
            glRotatef(sway * 0.9f, 1, 0, 0);
            PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.12f, 3.6f, 0, 8, true);
            glPopMatrix();
        }
        glPopAttrib();
    }

    void renderTransparent() const {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
        const GLfloat noEmit[4] = { 0, 0, 0, 1 };

        // 1. "JELLYFISH FIELDS" text banner on both faces of the entrance archway
        glPushMatrix();
        glTranslatef(archPos.x, archPos.y, archPos.z);
        glRotatef(archYawDeg, 0.0f, 1.0f, 0.0f);
        glColor4f(1.0f, 1.0f, 1.0f, 0.98f);
        glPushMatrix();
        glTranslatef(0.0f, 8.2f, 0.22f);
        drawTexturedQuad(6.6f, 2.35f, signTextTex);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(0.0f, 8.2f, -0.22f);
        glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
        drawTexturedQuad(6.6f, 2.35f, signTextTex);
        glPopMatrix();
        glPopMatrix();

        // 2. 14 glowing spotted translucent jellyfish with wavy 2-segment tentacles
        for (const auto& jf : swarm) {
            if (jf.isCyan) {
                const GLfloat cyanEmit[4] = { 0.12f, 0.36f, 0.44f, 1.0f };
                glMaterialfv(GL_FRONT, GL_EMISSION, cyanEmit);
                glColor4f(0.42f, 0.94f, 1.00f, 0.80f);
            }
            else {
                const GLfloat pinkEmit[4] = { 0.38f, 0.14f, 0.28f, 1.0f };
                glMaterialfv(GL_FRONT, GL_EMISSION, pinkEmit);
                glColor4f(1.00f, 0.82f, 0.90f, 0.82f);
            }

            glPushMatrix();
            glTranslatef(jf.pos.x, jf.pos.y, jf.pos.z);
            glScalef(jf.scale, jf.scale, jf.scale);
            drawJellyBell(1.15f);

            // 4 wavy 2-segment trailing tentacles
            glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
            if (jf.isCyan) glColor4f(0.32f, 0.88f, 1.00f, 0.62f);
            else           glColor4f(0.96f, 0.46f, 0.74f, 0.62f);

            const Vec3 tOff[4] = {
                Vec3(-0.42f, -0.15f, -0.34f), Vec3(0.42f, -0.15f, -0.34f),
                Vec3(-0.34f, -0.15f,  0.40f), Vec3(0.34f, -0.15f,  0.40f)
            };
            for (int t = 0; t < 4; ++t) {
                float w1 = 16.0f * std::sin(jf.phase + animTime * 3.2f + t * 1.1f);
                float w2 = 18.0f * std::cos(jf.phase + animTime * 3.2f + t * 1.1f);
                glPushMatrix();
                glTranslatef(tOff[t].x, tOff[t].y, tOff[t].z);
                glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
                glRotatef(w1, 1.0f, 0.0f, 0.0f);
                PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.10f, 1.25f, 0, 8, true);
                glTranslatef(0.0f, 1.20f, 0.0f);
                glRotatef(w2, 0.0f, 0.0f, 1.0f);
                PrimitiveDrawer::drawCylinder(Vec3(0, 0, 0), 0.07f, 1.15f, 0, 8, true);
                glPopMatrix();
            }
            glPopMatrix();
        }

        glMaterialfv(GL_FRONT, GL_EMISSION, noEmit);
        glPopAttrib();
    }
};
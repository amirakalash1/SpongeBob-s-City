#include "PrimitiveDrawer.h"
#include "Logger.h"
#include "TextureManager.h"

#include <cmath>

std::unordered_map<std::string, GLuint> PrimitiveDrawer::displayLists;

GLuint PrimitiveDrawer::getOrCreateDisplayList(const std::string& key,
                                               const std::function<void()>& drawFunc) {
    auto it = displayLists.find(key);
    if (it != displayLists.end()) {
        return it->second;
    }

    // Safety guard: NEVER call glNewList() while another display list is recording!
    // Doing so triggers GL_INVALID_OPERATION and closes the outer list prematurely,
    // causing unbalanced glPushMatrix/glPushAttrib calls -> GL_STACK_OVERFLOW (1283).
    GLint activeList = 0;
    glGetIntegerv(GL_LIST_INDEX, &activeList);
    if (activeList != 0) {
        return 0;
    }

    GLuint listId = glGenLists(1);
    if (listId == 0) {
        return 0;
    }

    glNewList(listId, GL_COMPILE);
    drawFunc();
    glEndList();

    displayLists[key] = listId;
    return listId;
}

void PrimitiveDrawer::drawCachedOrImmediate(const std::string& key,
                                            const std::function<void()>& drawFunc,
                                            bool useDisplayList) {
    if (!useDisplayList) {
        drawFunc();
        return;
    }

    // Reuse an already-compiled unit list even when inside an outer glNewList()
    auto it = displayLists.find(key);
    if (it != displayLists.end() && it->second != 0) {
        glCallList(it->second);
        return;
    }

    // Only compile a new display list when no other list is actively recording
    GLint activeList = 0;
    glGetIntegerv(GL_LIST_INDEX, &activeList);
    if (activeList != 0) {
        drawFunc();
        return;
    }

    GLuint listId = getOrCreateDisplayList(key, drawFunc);
    if (listId != 0) {
        glCallList(listId);
    } else {
        drawFunc();
    }
}

void PrimitiveDrawer::emitUnitCube() {
    glBegin(GL_QUADS);
    // Front (+Z)
    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f,  0.5f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f,  0.5f,  0.5f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f,  0.5f);

    // Back (-Z)
    glNormal3f(0.0f, 0.0f, -1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f,  0.5f, -0.5f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f( 0.5f,  0.5f, -0.5f);

    // Right (+X)
    glNormal3f(1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f,  0.5f, -0.5f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f( 0.5f,  0.5f,  0.5f);

    // Left (-X)
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-0.5f, -0.5f,  0.5f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-0.5f,  0.5f,  0.5f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, -0.5f);

    // Top (+Y)
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f,  0.5f,  0.5f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f,  0.5f,  0.5f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f,  0.5f, -0.5f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, -0.5f);

    // Bottom (-Y)
    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, -0.5f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, -0.5f, -0.5f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f, -0.5f,  0.5f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f, -0.5f,  0.5f);
    glEnd();
}

void PrimitiveDrawer::emitUnitPlane() {
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, 0.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, -0.5f, 0.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f,  0.5f, 0.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, 0.0f);
    glEnd();
}

void PrimitiveDrawer::emitUnitSphere(int slices, int stacks) {
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);
    gluSphere(quad, 1.0, slices, stacks);
    gluDeleteQuadric(quad);
}

void PrimitiveDrawer::emitUnitCylinder(int slices) {
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);

    gluCylinder(quad, 1.0, 1.0, 1.0, slices, 1);

    // Bottom cap
    glPushMatrix();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0, 1.0, slices, 1);
    glPopMatrix();

    // Top cap
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 1.0f);
    gluDisk(quad, 0.0, 1.0, slices, 1);
    glPopMatrix();

    gluDeleteQuadric(quad);
}

void PrimitiveDrawer::emitUnitCone(int slices) {
    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);
    gluCylinder(quad, 1.0, 0.0, 1.0, slices, 1);

    glPushMatrix();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0, 1.0, slices, 1);
    glPopMatrix();

    gluDeleteQuadric(quad);
}

void PrimitiveDrawer::init() {
    // Pre-compile reusable unit display lists before any zone starts compiling its own lists
    getOrCreateDisplayList("unit_cube", emitUnitCube);
    getOrCreateDisplayList("unit_plane", emitUnitPlane);
    getOrCreateDisplayList("unit_sphere_24_16", []() { emitUnitSphere(24, 16); });
    getOrCreateDisplayList("unit_sphere_16_12", []() { emitUnitSphere(16, 12); });
    getOrCreateDisplayList("unit_sphere_12_10", []() { emitUnitSphere(12, 10); });
    getOrCreateDisplayList("unit_sphere_10_10", []() { emitUnitSphere(10, 10); });
    getOrCreateDisplayList("unit_cylinder_24", []() { emitUnitCylinder(24); });
    getOrCreateDisplayList("unit_cylinder_20", []() { emitUnitCylinder(20); });
    getOrCreateDisplayList("unit_cylinder_16", []() { emitUnitCylinder(16); });
    getOrCreateDisplayList("unit_cylinder_12", []() { emitUnitCylinder(12); });
    getOrCreateDisplayList("unit_cylinder_10", []() { emitUnitCylinder(10); });
    getOrCreateDisplayList("unit_cylinder_8",  []() { emitUnitCylinder(8); });
    getOrCreateDisplayList("unit_cone_20", []() { emitUnitCone(20); });
    getOrCreateDisplayList("unit_cone_16", []() { emitUnitCone(16); });
    getOrCreateDisplayList("unit_cone_12", []() { emitUnitCone(12); });

    Logger::checkGLError("PrimitiveDrawer::init");
    Logger::logInfo("PrimitiveDrawer initialized (" + std::to_string(displayLists.size()) +
                    " unit display lists cached)");
}

void PrimitiveDrawer::drawCube(const Vec3& position,
                               const Vec3& scale,
                               GLuint textureId,
                               bool useDisplayList) {
    glPushAttrib(GL_ENABLE_BIT);
    if (textureId != 0) {
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(textureId);
    } else {
        glDisable(GL_TEXTURE_2D);
    }

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glScalef(scale.x, scale.y, scale.z);

    drawCachedOrImmediate("unit_cube", emitUnitCube, useDisplayList);

    glPopMatrix();
    glPopAttrib();
}

void PrimitiveDrawer::drawSphere(const Vec3& position,
                                 float radius,
                                 GLuint textureId,
                                 int slices,
                                 int stacks,
                                 bool useDisplayList) {
    glPushAttrib(GL_ENABLE_BIT);
    if (textureId != 0) {
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(textureId);
    } else {
        glDisable(GL_TEXTURE_2D);
    }

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glScalef(radius, radius, radius);

    std::string key = "unit_sphere_" + std::to_string(slices) + "_" + std::to_string(stacks);
    drawCachedOrImmediate(key, [slices, stacks]() { emitUnitSphere(slices, stacks); }, useDisplayList);

    glPopMatrix();
    glPopAttrib();
}

void PrimitiveDrawer::drawCylinder(const Vec3& position,
                                   float radius,
                                   float height,
                                   GLuint textureId,
                                   int slices,
                                   bool useDisplayList) {
    glPushAttrib(GL_ENABLE_BIT);
    if (textureId != 0) {
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(textureId);
    } else {
        glDisable(GL_TEXTURE_2D);
    }

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glScalef(radius, radius, height);

    std::string key = "unit_cylinder_" + std::to_string(slices);
    drawCachedOrImmediate(key, [slices]() { emitUnitCylinder(slices); }, useDisplayList);

    glPopMatrix();
    glPopAttrib();
}

void PrimitiveDrawer::drawCone(const Vec3& position,
                               float baseRadius,
                               float height,
                               GLuint textureId,
                               int slices,
                               bool useDisplayList) {
    glPushAttrib(GL_ENABLE_BIT);
    if (textureId != 0) {
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(textureId);
    } else {
        glDisable(GL_TEXTURE_2D);
    }

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glScalef(baseRadius, baseRadius, height);

    std::string key = "unit_cone_" + std::to_string(slices);
    drawCachedOrImmediate(key, [slices]() { emitUnitCone(slices); }, useDisplayList);

    glPopMatrix();
    glPopAttrib();
}

void PrimitiveDrawer::drawPlane(const Vec3& position,
                                const Vec3& normal,
                                float width,
                                float height,
                                GLuint textureId,
                                bool useDisplayList) {
    glPushAttrib(GL_ENABLE_BIT);
    if (textureId != 0) {
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(textureId);
    } else {
        glDisable(GL_TEXTURE_2D);
    }

    Vec3 zAxis(0.0f, 0.0f, 1.0f);
    Vec3 n = Math::normalize(normal);
    if (Math::lengthSq(n) < 1e-6f) {
        n = zAxis;
    }

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);

    float d = Math::clamp(Math::dot(zAxis, n), -1.0f, 1.0f);
    if (d < -0.9999f) {
        glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    } else if (d < 0.9999f) {
        Vec3 axis = Math::cross(zAxis, n);
        float angleDeg = Math::degrees(std::acos(d));
        glRotatef(angleDeg, axis.x, axis.y, axis.z);
    }

    glScalef(width, height, 1.0f);

    drawCachedOrImmediate("unit_plane", emitUnitPlane, useDisplayList);

    glPopMatrix();
    glPopAttrib();
}

void PrimitiveDrawer::drawPlanarMirror(const Vec3& position,
                                       const Vec3& normal,
                                       float width,
                                       float height,
                                       const std::function<void()>& renderScene) {
    Vec3 n = Math::normalize(normal);
    if (Math::lengthSq(n) < 1e-6f) {
        n = Vec3(0.0f, 0.0f, 1.0f);
    }

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_STENCIL_BUFFER_BIT | GL_POLYGON_BIT | GL_CURRENT_BIT);

    // Step 1: Write mirror quad into stencil buffer only
    glEnable(GL_STENCIL_TEST);
    glClear(GL_STENCIL_BUFFER_BIT);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    drawPlane(position, n, width, height, 0, false);

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);

    // Step 2: Render reflected scene where stencil == 1
    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

    GLdouble clipEq[4] = {
        static_cast<GLdouble>(n.x),
        static_cast<GLdouble>(n.y),
        static_cast<GLdouble>(n.z),
        static_cast<GLdouble>(-Math::dot(n, position))
    };

    Mat4 reflectionMatrix = Math::makeReflectionMatrix(position, n);

    glPushMatrix();
    glMultMatrixf(reflectionMatrix.data());
    glEnable(GL_CLIP_PLANE0);
    glClipPlane(GL_CLIP_PLANE0, clipEq);
    glCullFace(GL_FRONT); // Flip winding order for mirrored matrix

    if (renderScene) {
        renderScene();
    }

    glCullFace(GL_BACK);
    glDisable(GL_CLIP_PLANE0);
    glPopMatrix();

    // Step 3: Blend semi-transparent mirror surface glass tint
    glDisable(GL_STENCIL_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glColor4f(0.55f, 0.82f, 0.94f, 0.30f);

    drawPlane(position, n, width, height, 0, false);

    glDepthMask(GL_TRUE);
    glPopAttrib();
}

void PrimitiveDrawer::cleanup() {
    for (auto& entry : displayLists) {
        if (entry.second != 0) {
            glDeleteLists(entry.second, 1);
        }
    }
    displayLists.clear();
}

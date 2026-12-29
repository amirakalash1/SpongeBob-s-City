#pragma once

#include "MathTypes.h"

#include <GL/freeglut.h>

#include <functional>
#include <string>
#include <unordered_map>

class PrimitiveDrawer {
private:
    // Display list caching for reusable unit primitives
    static std::unordered_map<std::string, GLuint> displayLists;

    static GLuint getOrCreateDisplayList(const std::string& key,
                                         const std::function<void()>& drawFunc);

    // Safely renders a unit primitive using cached display list WITHOUT ever
    // calling glNewList() nested inside an already-active display list!
    static void drawCachedOrImmediate(const std::string& key,
                                      const std::function<void()>& drawFunc,
                                      bool useDisplayList);

    static void emitUnitCube();
    static void emitUnitPlane();
    static void emitUnitSphere(int slices, int stacks);
    static void emitUnitCylinder(int slices);
    static void emitUnitCone(int slices);

public:
    // Pre-compile common unit display lists BEFORE any zone starts glNewList()
    static void init();

    // Textured primitives (pass textureId == 0 to draw untextured with current glColor)
    static void drawCube(const Vec3& position,
                         const Vec3& scale,
                         GLuint textureId,
                         bool useDisplayList = false);

    static void drawSphere(const Vec3& position,
                           float radius,
                           GLuint textureId,
                           int slices = 24,
                           int stacks = 24,
                           bool useDisplayList = false);

    static void drawCylinder(const Vec3& position,
                             float radius,
                             float height,
                             GLuint textureId,
                             int slices = 24,
                             bool useDisplayList = false);

    static void drawCone(const Vec3& position,
                         float baseRadius,
                         float height,
                         GLuint textureId,
                         int slices = 24,
                         bool useDisplayList = false);

    static void drawPlane(const Vec3& position,
                          const Vec3& normal,
                          float width,
                          float height,
                          GLuint textureId,
                          bool useDisplayList = false);

    // 3-step stencil buffer planar mirror rendering
    static void drawPlanarMirror(const Vec3& position,
                                 const Vec3& normal,
                                 float width,
                                 float height,
                                 const std::function<void()>& renderScene);

    // Cleanup cached display lists
    static void cleanup();
};

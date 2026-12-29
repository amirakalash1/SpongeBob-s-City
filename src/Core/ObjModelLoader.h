#pragma once

#include "MathTypes.h"

#include <GL/freeglut.h>

#include <string>
#include <unordered_map>

// Lightweight pure C++17 Wavefront .obj parser compiling directly into OpenGL 2.1 Display Lists.
// UNIVERSITY COMPLIANCE: Use ONLY for small decorative props (fish, chairs, burgers, lamps,
// steering wheel). Main buildings, rooms, interiors, and structures MUST be built manually.
class ObjModelLoader {
private:
    static std::unordered_map<std::string, GLuint> modelCache;

    struct FaceVertex {
        int v = -1;
        int vt = -1;
        int vn = -1;
    };

    static bool parseFaceVertex(const std::string& token,
                                int numV,
                                int numVT,
                                int numVN,
                                FaceVertex& out);

public:
    // Load an .obj file and compile it into a cached OpenGL Display List.
    // Returns 0 safely on failure (logs warning/error).
    static GLuint loadModel(const std::string& filepath, float uniformScale = 1.0f);

    // Draw a pre-loaded model display list at the given transform with optional texture.
    static void renderModel(GLuint displayListId,
                            const Vec3& position,
                            float scale = 1.0f,
                            float rotationYDeg = 0.0f,
                            GLuint textureId = 0);

    // Delete all cached model display lists.
    static void cleanup();
};

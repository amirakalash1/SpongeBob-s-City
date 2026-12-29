#include "ObjModelLoader.h"
#include "Logger.h"
#include "TextureManager.h"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

std::unordered_map<std::string, GLuint> ObjModelLoader::modelCache;

static int resolveIndex(int rawIdx, int count) {
    if (rawIdx > 0) {
        return rawIdx - 1;
    }
    if (rawIdx < 0) {
        return count + rawIdx;
    }
    return -1;
}

bool ObjModelLoader::parseFaceVertex(const std::string& token,
                                     int numV,
                                     int numVT,
                                     int numVN,
                                     FaceVertex& out) {
    out = FaceVertex{};
    if (token.empty()) {
        return false;
    }

    size_t slash1 = token.find('/');
    if (slash1 == std::string::npos) {
        out.v = resolveIndex(std::atoi(token.c_str()), numV);
        return out.v >= 0 && out.v < numV;
    }

    std::string vStr = token.substr(0, slash1);
    out.v = resolveIndex(std::atoi(vStr.c_str()), numV);

    size_t slash2 = token.find('/', slash1 + 1);
    if (slash2 == std::string::npos) {
        std::string vtStr = token.substr(slash1 + 1);
        if (!vtStr.empty()) {
            out.vt = resolveIndex(std::atoi(vtStr.c_str()), numVT);
        }
    } else {
        std::string vtStr = token.substr(slash1 + 1, slash2 - slash1 - 1);
        std::string vnStr = token.substr(slash2 + 1);
        if (!vtStr.empty()) {
            out.vt = resolveIndex(std::atoi(vtStr.c_str()), numVT);
        }
        if (!vnStr.empty()) {
            out.vn = resolveIndex(std::atoi(vnStr.c_str()), numVN);
        }
    }

    return out.v >= 0 && out.v < numV;
}

GLuint ObjModelLoader::loadModel(const std::string& filepath, float uniformScale) {
    std::string cacheKey = filepath + "#" + std::to_string(uniformScale);
    auto it = modelCache.find(cacheKey);
    if (it != modelCache.end()) {
        return it->second;
    }

    // Never nest glNewList() calls
    GLint activeList = 0;
    glGetIntegerv(GL_LIST_INDEX, &activeList);
    if (activeList != 0) {
        Logger::logError("ObjModelLoader::loadModel called while another display list is recording: " + filepath);
        return 0;
    }

    std::ifstream file(filepath);
    if (!file.is_open()) {
        Logger::logWarning("OBJ model file not found: " + filepath);
        return 0;
    }

    std::vector<Vec3> positions;
    std::vector<Vec2> texCoords;
    std::vector<Vec3> normals;

    struct Triangle {
        FaceVertex verts[3];
    };
    std::vector<Triangle> triangles;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (iss >> x >> y >> z) {
                positions.emplace_back(x * uniformScale, y * uniformScale, z * uniformScale);
            }
        } else if (prefix == "vt") {
            float u = 0.0f, v = 0.0f;
            if (iss >> u >> v) {
                texCoords.emplace_back(u, v);
            }
        } else if (prefix == "vn") {
            float nx = 0.0f, ny = 0.0f, nz = 0.0f;
            if (iss >> nx >> ny >> nz) {
                normals.push_back(Math::normalize(Vec3(nx, ny, nz)));
            }
        } else if (prefix == "f") {
            std::vector<FaceVertex> poly;
            std::string tok;
            while (iss >> tok) {
                FaceVertex fv;
                if (parseFaceVertex(tok,
                                    static_cast<int>(positions.size()),
                                    static_cast<int>(texCoords.size()),
                                    static_cast<int>(normals.size()),
                                    fv)) {
                    poly.push_back(fv);
                }
            }

            // Fan triangulation for triangles, quads, and convex n-gons
            if (poly.size() >= 3) {
                for (size_t i = 1; i + 1 < poly.size(); ++i) {
                    Triangle tri;
                    tri.verts[0] = poly[0];
                    tri.verts[1] = poly[i];
                    tri.verts[2] = poly[i + 1];
                    triangles.push_back(tri);
                }
            }
        }
    }

    if (triangles.empty()) {
        Logger::logWarning("OBJ model contained no valid triangles: " + filepath);
        return 0;
    }

    GLuint listId = glGenLists(1);
    if (listId == 0) {
        Logger::logError("glGenLists failed while loading OBJ model: " + filepath);
        return 0;
    }

    glNewList(listId, GL_COMPILE);
    glBegin(GL_TRIANGLES);
    for (const Triangle& tri : triangles) {
        const Vec3& p0 = positions[tri.verts[0].v];
        const Vec3& p1 = positions[tri.verts[1].v];
        const Vec3& p2 = positions[tri.verts[2].v];
        Vec3 fallbackNormal = Math::normalize(Math::cross(p1 - p0, p2 - p0));

        for (int k = 0; k < 3; ++k) {
            const FaceVertex& fv = tri.verts[k];
            if (fv.vn >= 0 && fv.vn < static_cast<int>(normals.size())) {
                glNormal3fv(Math::valuePtr(normals[fv.vn]));
            } else {
                glNormal3fv(Math::valuePtr(fallbackNormal));
            }
            if (fv.vt >= 0 && fv.vt < static_cast<int>(texCoords.size())) {
                glTexCoord2f(texCoords[fv.vt].x, texCoords[fv.vt].y);
            } else {
                glTexCoord2f(0.0f, 0.0f);
            }
            glVertex3fv(Math::valuePtr(positions[fv.v]));
        }
    }
    glEnd();
    glEndList();

    modelCache[cacheKey] = listId;
    Logger::checkGLError("ObjModelLoader::loadModel(" + filepath + ")");
    Logger::logInfo("Loaded OBJ prop: " + filepath + " (" +
                    std::to_string(triangles.size()) + " tris)");
    return listId;
}

void ObjModelLoader::renderModel(GLuint displayListId,
                                 const Vec3& position,
                                 float scale,
                                 float rotationYDeg,
                                 GLuint textureId) {
    if (displayListId == 0) {
        return;
    }

    glPushAttrib(GL_ENABLE_BIT);
    if (textureId != 0) {
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(textureId);
    } else {
        glDisable(GL_TEXTURE_2D);
    }

    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    if (rotationYDeg != 0.0f) {
        glRotatef(rotationYDeg, 0.0f, 1.0f, 0.0f);
    }
    if (scale != 1.0f) {
        glScalef(scale, scale, scale);
    }
    glCallList(displayListId);
    glPopMatrix();

    glPopAttrib();
}

void ObjModelLoader::cleanup() {
    for (auto& entry : modelCache) {
        if (entry.second != 0) {
            glDeleteLists(entry.second, 1);
        }
    }
    modelCache.clear();
}

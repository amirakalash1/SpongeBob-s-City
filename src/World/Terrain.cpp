#include "Terrain.h"
#include "../Core/Config.h"
#include "../Core/Logger.h"
#include "../Core/TextureManager.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

namespace {

    bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str(), std::ios::binary);
        return f.good();
    }

    // Automatically finds texture whether placed in project root assets/ or src/assets/
    // and supports .png, .jpg, .jpeg, or .bmp extensions.
    std::string resolveTextureFile(const std::string& baseName) {
        const std::string prefixes[] = {
            "assets/textures/",
            "../assets/textures/",
            "../../assets/textures/",
            "src/assets/textures/",
            "../src/assets/textures/"
        };
        const std::string exts[] = { ".png", ".jpg", ".jpeg", ".bmp" };

        for (const std::string& prefix : prefixes) {
            for (const std::string& ext : exts) {
                std::string candidate = prefix + baseName + ext;
                if (fileExists(candidate)) {
                    return candidate;
                }
            }
        }
        return "assets/textures/" + baseName + ".png";
    }

    bool tryResolveTextureFile(const std::string& baseName, std::string& outPath) {
        const std::string prefixes[] = {
            "assets/textures/",
            "../assets/textures/",
            "../../assets/textures/",
            "src/assets/textures/",
            "../src/assets/textures/"
        };
        const std::string exts[] = { ".png", ".jpg", ".jpeg", ".bmp" };

        for (const std::string& prefix : prefixes) {
            for (const std::string& ext : exts) {
                std::string candidate = prefix + baseName + ext;
                if (fileExists(candidate)) {
                    outPath = candidate;
                    return true;
                }
            }
        }
        return false;
    }

    float smoothStepRange(float dist, float innerR, float outerR) {
        if (dist <= innerR) return 0.0f;
        if (dist >= outerR) return 1.0f;
        float t = (dist - innerR) / (outerR - innerR);
        return t * t * (3.0f - 2.0f * t);
    }

    float distancePointToSegmentXZ(float px, float pz,
        float ax, float az,
        float bx, float bz) {
        float abx = bx - ax;
        float abz = bz - az;
        float lenSq = abx * abx + abz * abz;
        if (lenSq < 1e-6f) {
            float dx = px - ax;
            float dz = pz - az;
            return std::sqrt(dx * dx + dz * dz);
        }
        float t = Math::clamp(((px - ax) * abx + (pz - az) * abz) / lenSq, 0.0f, 1.0f);
        float cx = ax + t * abx;
        float cz = az + t * abz;
        float dx = px - cx;
        float dz = pz - cz;
        return std::sqrt(dx * dx + dz * dz);
    }

    // Draws a faceted organic seafloor boulder/rock with outward CCW winding and proper normals.
    void drawProceduralRock(float cx, float cy, float cz,
        float rx, float ry, float rz,
        float seed, float rCol, float gCol, float bCol) {
        const int stacks = 7;
        const int slices = 10;

        auto rockPoint = [&](float lat, float lon) -> Vec3 {
            float cl = std::cos(lat);
            float sl = std::sin(lat);
            float cn = std::cos(lon);
            float sn = std::sin(lon);

            float bump = 1.0f
                + 0.16f * std::sin(lon * 3.0f + seed) * cl
                + 0.11f * std::cos(lat * 4.0f - seed * 1.7f)
                + 0.08f * std::sin((lon + lat) * 5.0f + seed * 0.5f);

            return Vec3(
                cx + rx * bump * cl * cn,
                cy + ry * bump * sl,
                cz + rz * bump * cl * sn
            );
            };

        glColor3f(rCol, gCol, bCol);
        for (int st = 0; st < stacks; ++st) {
            float lat0 = -MATH_PI * 0.5f + (static_cast<float>(st) / stacks) * MATH_PI;
            float lat1 = -MATH_PI * 0.5f + (static_cast<float>(st + 1) / stacks) * MATH_PI;

            glBegin(GL_QUAD_STRIP);
            for (int sl = 0; sl <= slices; ++sl) {
                float lon = (static_cast<float>(sl) / slices) * (2.0f * MATH_PI);

                Vec3 p0 = rockPoint(lat0, lon);
                Vec3 n0 = Math::normalize(Vec3((p0.x - cx) / rx, (p0.y - cy) / ry, (p0.z - cz) / rz));
                glNormal3f(n0.x, n0.y, n0.z);
                glTexCoord2f(static_cast<float>(sl) / slices, static_cast<float>(st) / stacks);
                glVertex3f(p0.x, p0.y, p0.z);

                Vec3 p1 = rockPoint(lat1, lon);
                Vec3 n1 = Math::normalize(Vec3((p1.x - cx) / rx, (p1.y - cy) / ry, (p1.z - cz) / rz));
                glNormal3f(n1.x, n1.y, n1.z);
                glTexCoord2f(static_cast<float>(sl) / slices, static_cast<float>(st + 1) / stacks);
                glVertex3f(p1.x, p1.y, p1.z);
            }
            glEnd();
        }
    }

    // Draws an iconic Bikini Bottom 5-petal hollow flower cloud (fallback if jf_sky_flowers.png is missing).
    void drawSkyFlowerCloud(float radius, float azimuthRad, float elevRad,
        float cloudSize, float r, float g, float b, float alpha) {
        float ce = std::cos(elevRad);
        float se = std::sin(elevRad);
        float ca = std::cos(azimuthRad);
        float sa = std::sin(azimuthRad);

        Vec3 center(radius * ce * ca, radius * se, radius * ce * sa);
        Vec3 forward = Math::normalize(Vec3(-center.x, -center.y, -center.z));

        Vec3 worldUp(0.0f, 1.0f, 0.0f);
        Vec3 right = Math::normalize(Vec3(
            worldUp.y * forward.z - worldUp.z * forward.y,
            worldUp.z * forward.x - worldUp.x * forward.z,
            worldUp.x * forward.y - worldUp.y * forward.x
        ));
        Vec3 up = Math::normalize(Vec3(
            forward.y * right.z - forward.z * right.y,
            forward.z * right.x - forward.x * right.z,
            forward.x * right.y - forward.y * right.x
        ));

        const int segs = 40;
        glColor4f(r, g, b, alpha);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segs; ++i) {
            float theta = (static_cast<float>(i) / segs) * (2.0f * MATH_PI);
            float petal = 0.5f + 0.5f * std::cos(5.0f * theta);
            float outerR = cloudSize * (0.52f + 0.48f * std::pow(petal, 0.72f));
            float innerR = outerR * 0.76f;

            float ct = std::cos(theta);
            float st = std::sin(theta);

            Vec3 pOut = center + right * (outerR * ct) + up * (outerR * st);
            Vec3 pIn = center + right * (innerR * ct) + up * (innerR * st);

            glVertex3f(pOut.x, pOut.y, pOut.z);
            glVertex3f(pIn.x, pIn.y, pIn.z);
        }
        glEnd();

        glColor4f(r, g, b, alpha * 0.85f);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 20; ++i) {
            float theta = (static_cast<float>(i) / 20) * (2.0f * MATH_PI);
            float ct = std::cos(theta);
            float st = std::sin(theta);
            Vec3 pOut = center + right * (cloudSize * 0.24f * ct) + up * (cloudSize * 0.24f * st);
            Vec3 pIn = center + right * (cloudSize * 0.14f * ct) + up * (cloudSize * 0.14f * st);
            glVertex3f(pOut.x, pOut.y, pOut.z);
            glVertex3f(pIn.x, pIn.y, pIn.z);
        }
        glEnd();
    }

} // namespace

Terrain::Terrain(int width, int depth, float size)
    : sandTextureId(0),
    pathTextureId(0),
    skyColorTextureId(0),
    skyFlowersTextureId(0),
    hasSkyColorTex(false),
    hasSkyFlowersTex(false),
    displayListId(0),
    pathsDisplayListId(0),
    domeDisplayListId(0),
    propsDisplayListId(0),
    gridWidth(width),
    gridDepth(depth),
    cellSize(size),
    originX(-0.5f * (width - 1) * size),
    originZ(-0.5f * (depth - 1) * size) {
    heightMap.resize(static_cast<size_t>(gridWidth) * static_cast<size_t>(gridDepth), 0.0f);
}

Terrain::~Terrain() {
    if (displayListId != 0) {
        glDeleteLists(displayListId, 1);
        displayListId = 0;
    }
    if (pathsDisplayListId != 0) {
        glDeleteLists(pathsDisplayListId, 1);
        pathsDisplayListId = 0;
    }
    if (domeDisplayListId != 0) {
        glDeleteLists(domeDisplayListId, 1);
        domeDisplayListId = 0;
    }
    if (propsDisplayListId != 0) {
        glDeleteLists(propsDisplayListId, 1);
        propsDisplayListId = 0;
    }
}

float Terrain::computeFlattenFactor(float worldX, float worldZ) const {
    auto padDist = [&](float cx, float cz) -> float {
        float dx = worldX - cx;
        float dz = worldZ - cz;
        return std::sqrt(dx * dx + dz * dz);
        };

    float factor = 1.0f;

    // 1. Central rocket launchpad plaza (flat at Y = 0)
    factor = std::min(factor, smoothStepRange(
        padDist(Config::ROCKET_LAUNCHPAD_POS.x, Config::ROCKET_LAUNCHPAD_POS.z), 10.5f, 20.0f));

    // 2. Four teammates' zone footprints (kept strictly flat at Y = 0)
    factor = std::min(factor, smoothStepRange(padDist(Config::ZONE1_CENTER.x, Config::ZONE1_CENTER.z), 16.0f, 27.0f));
    factor = std::min(factor, smoothStepRange(padDist(-76.0f, 50.0f), 10.0f, 18.0f));
    factor = std::min(factor, smoothStepRange(padDist(-24.0f, 50.0f), 10.0f, 18.0f));

    factor = std::min(factor, smoothStepRange(padDist(Config::ZONE2_CENTER.x, Config::ZONE2_CENTER.z), 18.0f, 29.0f));

    factor = std::min(factor, smoothStepRange(padDist(Config::ZONE3_CENTER.x, Config::ZONE3_CENTER.z), 18.0f, 29.0f));
    factor = std::min(factor, smoothStepRange(padDist(-68.0f, -34.0f), 10.0f, 18.0f));

    factor = std::min(factor, smoothStepRange(padDist(Config::ZONE4_CENTER.x, Config::ZONE4_CENTER.z), 21.0f, 33.0f));

    return factor;
}

void Terrain::generateHeightMap() {
    Vec3 plaza = Config::ROCKET_LAUNCHPAD_POS;
    const Vec3 roadTargets[4] = {
        Vec3(Config::ZONE1_CENTER.x, 0.0f, Config::ZONE1_CENTER.z - 16.0f),
        Vec3(Config::ZONE2_CENTER.x, 0.0f, Config::ZONE2_CENTER.z + 10.0f),
        Vec3(Config::ZONE3_CENTER.x, 0.0f, Config::ZONE3_CENTER.z + 10.0f),
        Vec3(Config::ZONE4_CENTER.x, 0.0f, Config::ZONE4_CENTER.z + 14.0f)
    };

    for (int z = 0; z < gridDepth; ++z) {
        for (int x = 0; x < gridWidth; ++x) {
            float worldX = originX + x * cellSize;
            float worldZ = originZ + z * cellSize;

            // Walkable rolling Bikini Bottom sand dunes/hills
            float dunes =
                2.2f * std::sin(worldX * 0.055f) * std::cos(worldZ * 0.055f) +
                1.4f * std::sin(worldX * 0.035f + worldZ * 0.045f) +
                0.7f * std::cos(worldX * 0.09f - worldZ * 0.07f);

            float roadMinDist = 999.0f;
            for (int r = 0; r < 4; ++r) {
                float d = distancePointToSegmentXZ(worldX, worldZ,
                    plaza.x, plaza.z,
                    roadTargets[r].x, roadTargets[r].z);
                roadMinDist = std::min(roadMinDist, d);
            }
            float roadDamping = 0.42f + 0.58f * smoothStepRange(roadMinDist, 4.0f, 11.0f);

            // Deep underwater trenches placed strictly outside zones & roads
            float trench = 0.0f;

            float dNorth = distancePointToSegmentXZ(worldX, worldZ, -16.0f, 76.0f, 16.0f, 76.0f);
            trench -= 8.5f * (1.0f - smoothStepRange(dNorth, 5.0f, 18.0f));

            float dSouth = distancePointToSegmentXZ(worldX, worldZ, -16.0f, -76.0f, 16.0f, -76.0f);
            trench -= 9.0f * (1.0f - smoothStepRange(dSouth, 5.0f, 19.0f));

            float dWest = distancePointToSegmentXZ(worldX, worldZ, -78.0f, -12.0f, -78.0f, 12.0f);
            trench -= 7.8f * (1.0f - smoothStepRange(dWest, 4.5f, 17.0f));

            float dEast = distancePointToSegmentXZ(worldX, worldZ, 78.0f, -12.0f, 78.0f, 12.0f);
            trench -= 7.8f * (1.0f - smoothStepRange(dEast, 4.5f, 17.0f));

            float trenchRoadMask = smoothStepRange(roadMinDist, 6.0f, 15.0f);
            trench *= trenchRoadMask;

            // Gentle outer dunes that blend cleanly into the endless sandy horizon skirt
            float edgeDist = std::max(std::fabs(worldX), std::fabs(worldZ));
            float outerRim = 2.0f * smoothStepRange(edgeDist, 82.0f, 94.0f) *
                (1.0f - smoothStepRange(edgeDist, 94.0f, 100.0f));

            float flatten = computeFlattenFactor(worldX, worldZ);
            float finalHeight = ((dunes * roadDamping) + trench + outerRim) * flatten;

            heightMap[static_cast<size_t>(z) * gridWidth + x] = finalHeight;
        }
    }
}

float Terrain::getHeight(int x, int z) const {
    x = std::clamp(x, 0, gridWidth - 1);
    z = std::clamp(z, 0, gridDepth - 1);
    return heightMap[static_cast<size_t>(z) * gridWidth + x];
}

Vec3 Terrain::calculateNormal(int x, int z) const {
    float hL = getHeight(x - 1, z);
    float hR = getHeight(x + 1, z);
    float hD = getHeight(x, z - 1);
    float hU = getHeight(x, z + 1);

    Vec3 normal(hL - hR, 2.0f * cellSize, hD - hU);
    return Math::normalize(normal);
}

void Terrain::buildMesh() {
    if (displayListId != 0) {
        glDeleteLists(displayListId, 1);
    }

    displayListId = glGenLists(1);
    glNewList(displayListId, GL_COMPILE);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

    const GLfloat sandSpec[4] = { 0.08f, 0.08f, 0.08f, 1.0f };
    const GLfloat sandEmit[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, sandSpec);
    glMaterialfv(GL_FRONT, GL_EMISSION, sandEmit);
    glMaterialf(GL_FRONT, GL_SHININESS, 8.0f);

    glEnable(GL_TEXTURE_2D);
    TextureManager::getInstance()->bindTexture(sandTextureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    const float uvPerWorldUnit = 0.065f;

    auto setDepthTintedSandColor = [](float h) {
        if (h < -0.5f) {
            float t = Math::clamp((-h - 0.5f) / 8.0f, 0.0f, 1.0f);
            glColor3f(1.0f - 0.48f * t, 1.0f - 0.28f * t, 1.0f - 0.14f * t);
        }
        else {
            glColor3f(1.0f, 1.0f, 1.0f);
        }
        };

    // 1. Playable high-detail terrain mesh
    for (int z = 0; z < gridDepth - 1; ++z) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int x = 0; x < gridWidth; ++x) {
            float wx = originX + x * cellSize;
            float wz1 = originZ + z * cellSize;
            float wz2 = originZ + (z + 1) * cellSize;

            float h1 = getHeight(x, z);
            Vec3 normal1 = calculateNormal(x, z);
            setDepthTintedSandColor(h1);
            glNormal3fv(Math::valuePtr(normal1));
            glTexCoord2f(wx * uvPerWorldUnit, wz1 * uvPerWorldUnit);
            glVertex3f(wx, h1, wz1);

            float h2 = getHeight(x, z + 1);
            Vec3 normal2 = calculateNormal(x, z + 1);
            setDepthTintedSandColor(h2);
            glNormal3fv(Math::valuePtr(normal2));
            glTexCoord2f(wx * uvPerWorldUnit, wz2 * uvPerWorldUnit);
            glVertex3f(wx, h2, wz2);
        }
        glEnd();
    }

    // 2. Seamless sandy seabed skirt extending out to the sky dome (eliminates dark navy void!)
    const float minX = originX;
    const float maxX = originX + (gridWidth - 1) * cellSize;
    const float minZ = originZ;
    const float maxZ = originZ + (gridDepth - 1) * cellSize;
    const float outerHalf = 275.0f;
    const int skirtRings = 8;

    auto emitSkirtVertex = [&](float px, float py, float pz) {
        glNormal3f(0.0f, 1.0f, 0.0f);
        glColor3f(1.0f, 0.99f, 0.95f);
        glTexCoord2f(px * uvPerWorldUnit, pz * uvPerWorldUnit);
        glVertex3f(px, py, pz);
        };

    // North skirt (z = maxZ -> +outerHalf)
    for (int r = 0; r < skirtRings; ++r) {
        float k0 = static_cast<float>(r) / skirtRings;
        float k1 = static_cast<float>(r + 1) / skirtRings;
        glBegin(GL_TRIANGLE_STRIP);
        for (int x = 0; x < gridWidth; ++x) {
            float tx = static_cast<float>(x) / (gridWidth - 1);
            float ix = originX + x * cellSize;
            float ox = -outerHalf + tx * (2.0f * outerHalf);
            float ih = getHeight(x, gridDepth - 1);

            emitSkirtVertex(ix + (ox - ix) * k0, ih * (1.0f - k0), maxZ + (outerHalf - maxZ) * k0);
            emitSkirtVertex(ix + (ox - ix) * k1, ih * (1.0f - k1), maxZ + (outerHalf - maxZ) * k1);
        }
        glEnd();
    }

    // South skirt (z = minZ -> -outerHalf)
    for (int r = 0; r < skirtRings; ++r) {
        float k0 = static_cast<float>(r) / skirtRings;
        float k1 = static_cast<float>(r + 1) / skirtRings;
        glBegin(GL_TRIANGLE_STRIP);
        for (int x = 0; x < gridWidth; ++x) {
            float tx = static_cast<float>(x) / (gridWidth - 1);
            float ix = originX + x * cellSize;
            float ox = -outerHalf + tx * (2.0f * outerHalf);
            float ih = getHeight(x, 0);

            emitSkirtVertex(ix + (ox - ix) * k1, ih * (1.0f - k1), minZ + (-outerHalf - minZ) * k1);
            emitSkirtVertex(ix + (ox - ix) * k0, ih * (1.0f - k0), minZ + (-outerHalf - minZ) * k0);
        }
        glEnd();
    }

    // West skirt (x = minX -> -outerHalf)
    for (int r = 0; r < skirtRings; ++r) {
        float k0 = static_cast<float>(r) / skirtRings;
        float k1 = static_cast<float>(r + 1) / skirtRings;
        glBegin(GL_TRIANGLE_STRIP);
        for (int z = 0; z < gridDepth; ++z) {
            float tz = static_cast<float>(z) / (gridDepth - 1);
            float iz = originZ + z * cellSize;
            float oz = -outerHalf + tz * (2.0f * outerHalf);
            float ih = getHeight(0, z);

            emitSkirtVertex(minX + (-outerHalf - minX) * k0, ih * (1.0f - k0), iz + (oz - iz) * k0);
            emitSkirtVertex(minX + (-outerHalf - minX) * k1, ih * (1.0f - k1), iz + (oz - iz) * k1);
        }
        glEnd();
    }

    // East skirt (x = maxX -> +outerHalf)
    for (int r = 0; r < skirtRings; ++r) {
        float k0 = static_cast<float>(r) / skirtRings;
        float k1 = static_cast<float>(r + 1) / skirtRings;
        glBegin(GL_TRIANGLE_STRIP);
        for (int z = 0; z < gridDepth; ++z) {
            float tz = static_cast<float>(z) / (gridDepth - 1);
            float iz = originZ + z * cellSize;
            float oz = -outerHalf + tz * (2.0f * outerHalf);
            float ih = getHeight(gridWidth - 1, z);

            emitSkirtVertex(maxX + (outerHalf - maxX) * k1, ih * (1.0f - k1), iz + (oz - iz) * k1);
            emitSkirtVertex(maxX + (outerHalf - maxX) * k0, ih * (1.0f - k0), iz + (oz - iz) * k0);
        }
        glEnd();
    }

    glDisable(GL_TEXTURE_2D);
    glPopAttrib();
    glEndList();
}

void Terrain::buildConnectingPaths() {
    if (pathsDisplayListId != 0) {
        glDeleteLists(pathsDisplayListId, 1);
    }

    pathsDisplayListId = glGenLists(1);
    glNewList(pathsDisplayListId, GL_COMPILE);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_POLYGON_BIT);

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2.0f, -2.0f);

    const GLfloat roadSpec[4] = { 0.12f, 0.12f, 0.12f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, roadSpec);
    glMaterialf(GL_FRONT, GL_SHININESS, 12.0f);

    glEnable(GL_TEXTURE_2D);
    TextureManager::getInstance()->bindTexture(pathTextureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glColor3f(0.86f, 0.85f, 0.80f);

    const float halfWidth = 2.6f;
    const float yOffset = 0.14f;
    const int widthSteps = 6;

    auto emitRoadStrip = [&](const Vec3& start, const Vec3& end) {
        Vec3 dir = end - start;
        dir.y = 0.0f;
        float dist = Math::length(dir);
        if (dist < 1e-3f) return;
        dir = dir / dist;
        Vec3 side(-dir.z, 0.0f, dir.x);

        int lengthSteps = std::max(8, static_cast<int>(std::ceil(dist / 1.0f)));

        for (int s = 0; s < widthSteps; ++s) {
            float u0 = static_cast<float>(s) / widthSteps;
            float u1 = static_cast<float>(s + 1) / widthSteps;
            float w0 = (u0 * 2.0f - 1.0f) * halfWidth;
            float w1 = (u1 * 2.0f - 1.0f) * halfWidth;

            glBegin(GL_TRIANGLE_STRIP);
            for (int i = 0; i <= lengthSteps; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(lengthSteps);
                Vec3 center = start + (end - start) * t;
                float vCoord = t * (dist * 0.22f);

                Vec3 p0 = center + side * w0;
                p0.y = getHeightAt(p0.x, p0.z) + yOffset;
                Vec3 n0 = getNormalAt(p0.x, p0.z);
                glNormal3f(n0.x, n0.y, n0.z);
                glTexCoord2f(u0, vCoord);
                glVertex3f(p0.x, p0.y, p0.z);

                Vec3 p1 = center + side * w1;
                p1.y = getHeightAt(p1.x, p1.z) + yOffset;
                Vec3 n1 = getNormalAt(p1.x, p1.z);
                glNormal3f(n1.x, n1.y, n1.z);
                glTexCoord2f(u1, vCoord);
                glVertex3f(p1.x, p1.y, p1.z);
            }
            glEnd();
        }
        };

    Vec3 plaza = Config::ROCKET_LAUNCHPAD_POS;
    plaza.y = 0.0f;

    const Vec3 targets[4] = {
        Vec3(Config::ZONE1_CENTER.x + 11.0f, 0.0f, Config::ZONE1_CENTER.z - 11.0f),
        Vec3(Config::ZONE2_CENTER.x - 10.0f, 0.0f, Config::ZONE2_CENTER.z - 10.0f),
        Vec3(Config::ZONE3_CENTER.x, 0.0f, Config::ZONE3_CENTER.z + 10.0f),
        Vec3(Config::ZONE4_CENTER.x, 0.0f, Config::ZONE4_CENTER.z + 14.0f)
    };

    for (int r = 0; r < 4; ++r) {
        emitRoadStrip(plaza, targets[r]);
    }

    const int ringSegs = 32;
    const float ringRadius = 9.0f;
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.5f, 0.5f);
    glVertex3f(plaza.x, getHeightAt(plaza.x, plaza.z) + yOffset + 0.02f, plaza.z);
    for (int i = ringSegs; i >= 0; --i) {
        float angle = (static_cast<float>(i) / ringSegs) * 2.0f * MATH_PI;
        float vx = plaza.x + std::cos(angle) * ringRadius;
        float vz = plaza.z + std::sin(angle) * ringRadius;
        glTexCoord2f(0.5f + 0.5f * std::cos(angle), 0.5f + 0.5f * std::sin(angle));
        glVertex3f(vx, getHeightAt(vx, vz) + yOffset + 0.02f, vz);
    }
    glEnd();

    glDisable(GL_TEXTURE_2D);

    glPolygonOffset(-3.0f, -3.0f);
    for (int r = 0; r < 4; ++r) {
        Vec3 dir = targets[r] - plaza;
        dir.y = 0.0f;
        float dist = Math::length(dir);
        if (dist < 1e-3f) continue;
        dir = dir / dist;
        Vec3 side(-dir.z, 0.0f, dir.x);

        glColor3f(0.98f, 0.96f, 0.86f);
        for (float d = 10.5f; d < dist - 3.0f; d += 4.5f) {
            float dEnd = std::min(d + 2.0f, dist - 2.5f);
            Vec3 c0 = plaza + dir * d;
            Vec3 c1 = plaza + dir * dEnd;
            const float dashHalfW = 0.14f;

            Vec3 a = c0 - side * dashHalfW; a.y = getHeightAt(a.x, a.z) + yOffset + 0.04f;
            Vec3 b = c0 + side * dashHalfW; b.y = getHeightAt(b.x, b.z) + yOffset + 0.04f;
            Vec3 c = c1 + side * dashHalfW; c.y = getHeightAt(c.x, c.z) + yOffset + 0.04f;
            Vec3 e = c1 - side * dashHalfW; e.y = getHeightAt(e.x, e.z) + yOffset + 0.04f;
            Vec3 n = getNormalAt(c0.x, c0.z);

            glBegin(GL_QUADS);
            glNormal3f(n.x, n.y, n.z);
            glVertex3f(a.x, a.y, a.z);
            glVertex3f(b.x, b.y, b.z);
            glVertex3f(c.x, c.y, c.z);
            glVertex3f(e.x, e.y, e.z);
            glEnd();
        }

        int curbIdx = 0;
        for (float d = 10.0f; d < dist - 2.0f; d += 3.2f, ++curbIdx) {
            Vec3 c = plaza + dir * d;
            float cr = (curbIdx % 2 == 0) ? 0.90f : 0.84f;
            float cg = (curbIdx % 2 == 0) ? 0.78f : 0.86f;
            float cb = (curbIdx % 2 == 0) ? 0.84f : 0.76f;

            Vec3 leftStone = c - side * (halfWidth + 0.35f);
            float ly = getHeightAt(leftStone.x, leftStone.z) + 0.12f;
            drawProceduralRock(leftStone.x, ly, leftStone.z, 0.36f, 0.22f, 0.36f,
                static_cast<float>(curbIdx + r * 17), cr, cg, cb);

            Vec3 rightStone = c + side * (halfWidth + 0.35f);
            float ry = getHeightAt(rightStone.x, rightStone.z) + 0.12f;
            drawProceduralRock(rightStone.x, ry, rightStone.z, 0.36f, 0.22f, 0.36f,
                static_cast<float>(curbIdx + r * 31 + 5), cr, cg, cb);
        }
    }

    glDisable(GL_POLYGON_OFFSET_FILL);
    glPopAttrib();
    glEndList();
}

void Terrain::buildRocksAndProps() {
    if (propsDisplayListId != 0) {
        glDeleteLists(propsDisplayListId, 1);
    }

    propsDisplayListId = glGenLists(1);
    glNewList(propsDisplayListId, GL_COMPILE);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

    const GLfloat rockSpec[4] = { 0.18f, 0.18f, 0.20f, 1.0f };
    const GLfloat rockEmit[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, rockSpec);
    glMaterialfv(GL_FRONT, GL_EMISSION, rockEmit);
    glMaterialf(GL_FRONT, GL_SHININESS, 18.0f);

    glEnable(GL_TEXTURE_2D);
    TextureManager::getInstance()->bindTexture(pathTextureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    struct RockSpec {
        float x, z;
        float rx, ry, rz;
        float r, g, b;
    };

    const RockSpec rocks[] = {
        { -18.0f,  66.0f, 3.8f, 2.8f, 3.2f, 0.56f, 0.62f, 0.68f },
        { 19.0f,  68.0f, 4.4f, 3.4f, 3.6f, 0.52f, 0.58f, 0.66f },
        { 0.0f,  90.0f, 6.5f, 5.5f, 4.5f, 0.48f, 0.54f, 0.68f },
        { -19.0f, -66.0f, 4.0f, 3.0f, 3.5f, 0.54f, 0.60f, 0.68f },
        { 20.0f, -67.0f, 4.2f, 3.2f, 3.4f, 0.58f, 0.62f, 0.66f },
        { 2.0f, -92.0f, 7.0f, 5.8f, 4.8f, 0.46f, 0.52f, 0.66f },
        { -64.0f,   4.0f, 3.6f, 2.7f, 3.1f, 0.60f, 0.58f, 0.68f },
        { -88.0f,  -6.0f, 5.8f, 5.0f, 4.6f, 0.48f, 0.52f, 0.66f },
        { -42.0f,  -4.0f, 2.6f, 2.0f, 2.4f, 0.64f, 0.64f, 0.68f },
        { 64.0f,   2.0f, 3.8f, 2.9f, 3.2f, 0.58f, 0.60f, 0.66f },
        { 88.0f,   6.0f, 6.0f, 5.2f, 4.8f, 0.48f, 0.54f, 0.66f },
        { 42.0f,   4.0f, 2.5f, 1.9f, 2.3f, 0.64f, 0.62f, 0.66f },
        { -92.0f,  88.0f, 6.2f, 6.4f, 5.4f, 0.50f, 0.56f, 0.70f },
        { 92.0f,  88.0f, 6.4f, 6.0f, 5.2f, 0.50f, 0.56f, 0.70f },
        { -92.0f, -88.0f, 6.5f, 6.2f, 5.5f, 0.48f, 0.54f, 0.68f },
        { 92.0f, -88.0f, 6.2f, 5.8f, 5.4f, 0.48f, 0.54f, 0.68f }
    };

    int idx = 0;
    for (const RockSpec& rk : rocks) {
        float groundY = getHeightAt(rk.x, rk.z);
        drawProceduralRock(rk.x, groundY + rk.ry * 0.42f, rk.z,
            rk.rx, rk.ry, rk.rz,
            static_cast<float>(idx * 2.3f + 1.1f),
            rk.r, rk.g, rk.b);
        ++idx;
    }

    glDisable(GL_TEXTURE_2D);
    glPopAttrib();
    glEndList();
}

void Terrain::buildUnderwaterDome() {
    if (domeDisplayListId != 0) {
        glDeleteLists(domeDisplayListId, 1);
    }

    domeDisplayListId = glGenLists(1);
    glNewList(domeDisplayListId, GL_COMPILE);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT |
        GL_POLYGON_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);

    const float radius = 260.0f;
    const int slices = 36;
    const int stacks = 18;
    const float minSkyPhi = -0.10f * (MATH_PI * 0.5f); // Extends cleanly below horizon so zero dark gap appears
    const float maxSkyPhi = MATH_PI * 0.5f;

    // LAYER 1: Sky Gradient Dome (uses jf_sky_color.png if present)
    if (hasSkyColorTex && skyColorTextureId != 0) {
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(skyColorTextureId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        glColor3f(1.0f, 1.0f, 1.0f);

        for (int st = 0; st < stacks; ++st) {
            float t0 = static_cast<float>(st) / stacks;
            float t1 = static_cast<float>(st + 1) / stacks;

            float phi0 = minSkyPhi + (maxSkyPhi - minSkyPhi) * t0;
            float phi1 = minSkyPhi + (maxSkyPhi - minSkyPhi) * t1;

            float y0 = radius * std::sin(phi0);
            float y1 = radius * std::sin(phi1);
            float r0 = radius * std::cos(phi0);
            float r1 = radius * std::cos(phi1);

            // Bottom of texture (deeper blue) at horizon, top (bright aqua) overhead
            float v0 = 0.02f + 0.96f * t0;
            float v1 = 0.02f + 0.96f * t1;

            glBegin(GL_QUAD_STRIP);
            for (int sl = 0; sl <= slices; ++sl) {
                float u = (static_cast<float>(sl) / slices) * 2.0f;
                float theta = (static_cast<float>(sl) / slices) * (2.0f * MATH_PI);
                float ct = std::cos(theta);
                float stheta = std::sin(theta);

                glTexCoord2f(u, v0);
                glVertex3f(r0 * ct, y0, r0 * stheta);

                glTexCoord2f(u, v1);
                glVertex3f(r1 * ct, y1, r1 * stheta);
            }
            glEnd();
        }
        glDisable(GL_TEXTURE_2D);
    }
    else {
        glDisable(GL_TEXTURE_2D);
        const Vec3 zenithColor(0.28f, 0.84f, 0.94f);
        const Vec3 midColor(0.10f, 0.62f, 0.78f);
        const Vec3 horizonColor(Config::FOG_COLOR.x, Config::FOG_COLOR.y, Config::FOG_COLOR.z);

        auto sampleGradient = [&](float t) -> Vec3 {
            if (t < 0.42f) {
                float k = t / 0.42f;
                return horizonColor + (midColor - horizonColor) * k;
            }
            float k = (t - 0.42f) / 0.58f;
            return midColor + (zenithColor - midColor) * k;
            };

        for (int st = 0; st < stacks; ++st) {
            float t0 = static_cast<float>(st) / stacks;
            float t1 = static_cast<float>(st + 1) / stacks;
            float phi0 = minSkyPhi + (maxSkyPhi - minSkyPhi) * t0;
            float phi1 = minSkyPhi + (maxSkyPhi - minSkyPhi) * t1;
            Vec3 c0 = sampleGradient(t0);
            Vec3 c1 = sampleGradient(t1);

            float y0 = radius * std::sin(phi0);
            float y1 = radius * std::sin(phi1);
            float r0 = radius * std::cos(phi0);
            float r1 = radius * std::cos(phi1);

            glBegin(GL_QUAD_STRIP);
            for (int sl = 0; sl <= slices; ++sl) {
                float theta = (static_cast<float>(sl) / slices) * (2.0f * MATH_PI);
                float ct = std::cos(theta);
                float stheta = std::sin(theta);

                glColor3f(c0.x, c0.y, c0.z);
                glVertex3f(r0 * ct, y0, r0 * stheta);

                glColor3f(c1.x, c1.y, c1.z);
                glVertex3f(r1 * ct, y1, r1 * stheta);
            }
            glEnd();
        }
    }

    // LAYER 2: SpongeBob Flower Clouds — bigger & fewer, matching the cartoon sky
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (hasSkyFlowersTex && skyFlowersTextureId != 0) {
        glEnable(GL_TEXTURE_2D);
        TextureManager::getInstance()->bindTexture(skyFlowersTextureId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glColor4f(1.0f, 1.0f, 1.0f, 0.85f);

        const float flowerRadius = radius - 8.0f;
        const int fStacks = 12;
        const float minPhi = 0.04f * (MATH_PI * 0.5f);
        const float maxPhi = 0.85f * (MATH_PI * 0.5f);
        const float repeatU = 3.0f; // Fewer & larger flowers around 360°
        const float repeatV = 1.0f; // Clean single vertical band with no clipped flowers

        for (int st = 0; st < fStacks; ++st) {
            float t0 = static_cast<float>(st) / fStacks;
            float t1 = static_cast<float>(st + 1) / fStacks;

            float phi0 = minPhi + (maxPhi - minPhi) * t0;
            float phi1 = minPhi + (maxPhi - minPhi) * t1;

            float y0 = flowerRadius * std::sin(phi0) - 6.0f;
            float y1 = flowerRadius * std::sin(phi1) - 6.0f;
            float r0 = flowerRadius * std::cos(phi0);
            float r1 = flowerRadius * std::cos(phi1);

            glBegin(GL_QUAD_STRIP);
            for (int sl = 0; sl <= slices; ++sl) {
                float u = (static_cast<float>(sl) / slices) * repeatU;
                float theta = (static_cast<float>(sl) / slices) * (2.0f * MATH_PI);
                float ct = std::cos(theta);
                float stheta = std::sin(theta);

                glTexCoord2f(u, t0 * repeatV);
                glVertex3f(r0 * ct, y0, r0 * stheta);

                glTexCoord2f(u, t1 * repeatV);
                glVertex3f(r1 * ct, y1, r1 * stheta);
            }
            glEnd();
        }
        glDisable(GL_TEXTURE_2D);
    }
    else {
        const float palette[5][3] = {
            { 0.96f, 0.94f, 0.55f },
            { 0.96f, 0.68f, 0.84f },
            { 0.58f, 0.94f, 0.82f },
            { 0.78f, 0.74f, 0.98f },
            { 0.55f, 0.88f, 0.98f }
        };
        const int numClouds = 12;
        for (int i = 0; i < numClouds; ++i) {
            float az = (static_cast<float>(i) / numClouds) * (2.0f * MATH_PI) + 0.21f * (i % 3);
            float el = 0.26f + 0.16f * static_cast<float>(i % 3);
            float sz = 24.0f + 6.0f * static_cast<float>(i % 3);
            const float* col = palette[i % 5];
            drawSkyFlowerCloud(radius - 10.0f, az, el, sz, col[0], col[1], col[2], 0.36f);
        }
    }

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glPopAttrib();
    glEndList();
}

void Terrain::init() {
    TextureManager* tm = TextureManager::getInstance();

    std::string sandPath = resolveTextureFile("sand");
    std::string pathTexPath = resolveTextureFile("rock");
    sandTextureId = tm->loadTexture(sandPath.c_str());
    pathTextureId = tm->loadTexture(pathTexPath.c_str());

    std::string skyColorPath;
    if (tryResolveTextureFile("jf_sky_color", skyColorPath)) {
        skyColorTextureId = tm->loadTexture(skyColorPath.c_str());
        hasSkyColorTex = (skyColorTextureId != 0);
        Logger::logInfo("Sky gradient texture loaded: " + skyColorPath);
    }

    std::string skyFlowersPath;
    if (tryResolveTextureFile("jf_sky_flowers", skyFlowersPath)) {
        skyFlowersTextureId = tm->loadTexture(skyFlowersPath.c_str());
        hasSkyFlowersTex = (skyFlowersTextureId != 0);
        Logger::logInfo("Sky flower clouds texture loaded: " + skyFlowersPath);
    }

    Logger::logInfo("Terrain textures resolved: sand=" + sandPath + ", path/rock=" + pathTexPath);

    generateHeightMap();
    buildMesh();
    buildConnectingPaths();
    buildRocksAndProps();
    buildUnderwaterDome();

    Logger::checkGLError("Terrain::init");
    Logger::logInfo("Terrain initialized (" + std::to_string(gridWidth) + "x" +
        std::to_string(gridDepth) +
        " seabed + horizon skirt + dunes + deep trenches + rocks + roads + Bikini Bottom dome)");
}

void Terrain::renderDome() const {
    if (domeDisplayListId != 0) {
        glCallList(domeDisplayListId);
    }
}

void Terrain::render() const {
    if (displayListId != 0) {
        glCallList(displayListId);
    }
    if (pathsDisplayListId != 0) {
        glCallList(pathsDisplayListId);
    }
    if (propsDisplayListId != 0) {
        glCallList(propsDisplayListId);
    }
}

float Terrain::getHeightAt(float worldX, float worldZ) const {
    float gx = (worldX - originX) / cellSize;
    float gz = (worldZ - originZ) / cellSize;

    int x0 = static_cast<int>(std::floor(gx));
    int z0 = static_cast<int>(std::floor(gz));
    int x1 = x0 + 1;
    int z1 = z0 + 1;

    float tx = Math::clamp(gx - x0, 0.0f, 1.0f);
    float tz = Math::clamp(gz - z0, 0.0f, 1.0f);

    float h00 = getHeight(x0, z0);
    float h10 = getHeight(x1, z0);
    float h01 = getHeight(x0, z1);
    float h11 = getHeight(x1, z1);

    float h0 = h00 * (1.0f - tx) + h10 * tx;
    float h1 = h01 * (1.0f - tx) + h11 * tx;
    return h0 * (1.0f - tz) + h1 * tz;
}

Vec3 Terrain::getNormalAt(float worldX, float worldZ) const {
    const float eps = cellSize * 0.5f;
    float hL = getHeightAt(worldX - eps, worldZ);
    float hR = getHeightAt(worldX + eps, worldZ);
    float hD = getHeightAt(worldX, worldZ - eps);
    float hU = getHeightAt(worldX, worldZ + eps);

    Vec3 n(hL - hR, 2.0f * eps, hD - hU);
    return Math::normalize(n);
}
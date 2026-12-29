#include "Terrain.h"
#include "../Core/Config.h"
#include "../Core/Logger.h"
#include "../Core/TextureManager.h"

#include <algorithm>
#include <cmath>

Terrain::Terrain(int width, int depth, float size)
    : sandTextureId(0),
      pathTextureId(0),
      displayListId(0),
      pathsDisplayListId(0),
      domeDisplayListId(0),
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
}

static float distancePointToSegmentXZ(float px, float pz,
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

float Terrain::computeFlattenFactor(float worldX, float worldZ) const {
    auto smoothPad = [](float dist, float innerR, float outerR) -> float {
        if (dist <= innerR) return 0.0f;
        if (dist >= outerR) return 1.0f;
        float t = (dist - innerR) / (outerR - innerR);
        return t * t * (3.0f - 2.0f * t);
    };

    auto padDist = [&](float cx, float cz) -> float {
        float dx = worldX - cx;
        float dz = worldZ - cz;
        return std::sqrt(dx * dx + dz * dz);
    };

    float factor = 1.0f;
    // Central launchpad plaza
    factor = std::min(factor, smoothPad(padDist(Config::ROCKET_LAUNCHPAD_POS.x,
                                                Config::ROCKET_LAUNCHPAD_POS.z), 9.0f, 18.0f));
    // Four zone building footprints
    factor = std::min(factor, smoothPad(padDist(Config::ZONE1_CENTER.x, Config::ZONE1_CENTER.z), 14.0f, 25.0f));
    factor = std::min(factor, smoothPad(padDist(Config::ZONE2_CENTER.x, Config::ZONE2_CENTER.z), 16.0f, 28.0f));
    factor = std::min(factor, smoothPad(padDist(Config::ZONE3_CENTER.x, Config::ZONE3_CENTER.z), 15.0f, 26.0f));
    factor = std::min(factor, smoothPad(padDist(Config::ZONE4_CENTER.x, Config::ZONE4_CENTER.z), 18.0f, 30.0f));

    // Also gently flatten corridors along the 4 radiating seafloor paths
    Vec3 origin = Config::ROCKET_LAUNCHPAD_POS;
    factor = std::min(factor, smoothPad(distancePointToSegmentXZ(worldX, worldZ, origin.x, origin.z,
                                                                 Config::ZONE1_CENTER.x, Config::ZONE1_CENTER.z), 3.2f, 7.5f));
    factor = std::min(factor, smoothPad(distancePointToSegmentXZ(worldX, worldZ, origin.x, origin.z,
                                                                 Config::ZONE2_CENTER.x, Config::ZONE2_CENTER.z), 3.2f, 7.5f));
    factor = std::min(factor, smoothPad(distancePointToSegmentXZ(worldX, worldZ, origin.x, origin.z,
                                                                 Config::ZONE3_CENTER.x, Config::ZONE3_CENTER.z), 3.2f, 7.5f));
    factor = std::min(factor, smoothPad(distancePointToSegmentXZ(worldX, worldZ, origin.x, origin.z,
                                                                 Config::ZONE4_CENTER.x, Config::ZONE4_CENTER.z), 3.2f, 7.5f));

    return factor;
}

void Terrain::generateHeightMap() {
    for (int z = 0; z < gridDepth; ++z) {
        for (int x = 0; x < gridWidth; ++x) {
            float worldX = originX + x * cellSize;
            float worldZ = originZ + z * cellSize;

            float waveHeight =
                1.8f * std::sin(x * 0.10f) +
                1.4f * std::cos(z * 0.14f) +
                0.9f * std::sin(x * 0.05f + z * 0.05f);

            float flatten = computeFlattenFactor(worldX, worldZ);
            heightMap[static_cast<size_t>(z) * gridWidth + x] = waveHeight * flatten;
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

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glEnable(GL_TEXTURE_2D);
    TextureManager::getInstance()->bindTexture(sandTextureId);
    glColor3f(0.96f, 0.90f, 0.72f);

    const float uvScale = 0.08f;

    for (int z = 0; z < gridDepth - 1; ++z) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int x = 0; x < gridWidth; ++x) {
            float wx = originX + x * cellSize;
            float wz1 = originZ + z * cellSize;
            float wz2 = originZ + (z + 1) * cellSize;

            Vec3 normal1 = calculateNormal(x, z);
            glNormal3fv(Math::valuePtr(normal1));
            glTexCoord2f(x * uvScale, z * uvScale);
            glVertex3f(wx, getHeight(x, z), wz1);

            Vec3 normal2 = calculateNormal(x, z + 1);
            glNormal3fv(Math::valuePtr(normal2));
            glTexCoord2f(x * uvScale, (z + 1) * uvScale);
            glVertex3f(wx, getHeight(x, z + 1), wz2);
        }
        glEnd();
    }

    glPopAttrib();
    glEndList();
}

void Terrain::buildConnectingPaths() {
    if (pathsDisplayListId != 0) {
        glDeleteLists(pathsDisplayListId, 1);
    }

    pathsDisplayListId = glGenLists(1);
    glNewList(pathsDisplayListId, GL_COMPILE);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glEnable(GL_TEXTURE_2D);
    TextureManager::getInstance()->bindTexture(pathTextureId);
    glColor3f(0.76f, 0.78f, 0.82f);

    const float halfWidth = 2.4f;
    const float yOffset = 0.08f;

    auto emitRoadStrip = [&](const Vec3& start, const Vec3& end) {
        Vec3 dir = end - start;
        dir.y = 0.0f;
        float dist = Math::length(dir);
        if (dist < 1e-3f) return;
        dir = dir / dist;
        Vec3 side(-dir.z, 0.0f, dir.x); // Perpendicular in XZ plane

        int segments = static_cast<int>(dist / 2.5f);
        if (segments < 1) segments = 1;

        glBegin(GL_TRIANGLE_STRIP);
        glNormal3f(0.0f, 1.0f, 0.0f);
        for (int i = 0; i <= segments; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(segments);
            Vec3 center = start + (end - start) * t;
            Vec3 leftP = center - side * halfWidth;
            Vec3 rightP = center + side * halfWidth;
            leftP.y = getHeightAt(leftP.x, leftP.z) + yOffset;
            rightP.y = getHeightAt(rightP.x, rightP.z) + yOffset;

            float vCoord = t * (dist * 0.25f);
            glTexCoord2f(0.0f, vCoord);
            glVertex3f(leftP.x, leftP.y, leftP.z);

            glTexCoord2f(1.0f, vCoord);
            glVertex3f(rightP.x, rightP.y, rightP.z);
        }
        glEnd();
    };

    Vec3 plaza = Config::ROCKET_LAUNCHPAD_POS;
    plaza.y = 0.0f;

    // 4 Bikini Bottom crossroads paths leading to each zone entrance
    emitRoadStrip(plaza, Vec3(Config::ZONE1_CENTER.x, 0.0f, Config::ZONE1_CENTER.z + 11.0f));
    emitRoadStrip(plaza, Vec3(Config::ZONE2_CENTER.x, 0.0f, Config::ZONE2_CENTER.z + 10.0f));
    emitRoadStrip(plaza, Vec3(Config::ZONE3_CENTER.x, 0.0f, Config::ZONE3_CENTER.z + 10.0f));
    emitRoadStrip(plaza, Vec3(Config::ZONE4_CENTER.x, 0.0f, Config::ZONE4_CENTER.z + 14.0f));

    // Central sandy plaza ring under the launchpad
    const int ringSegs = 28;
    const float ringRadius = 8.5f;
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.5f, 0.5f);
    glVertex3f(plaza.x, yOffset, plaza.z);
    for (int i = ringSegs; i >= 0; --i) {
        float angle = (static_cast<float>(i) / ringSegs) * 2.0f * MATH_PI;
        float vx = plaza.x + std::cos(angle) * ringRadius;
        float vz = plaza.z + std::sin(angle) * ringRadius;
        glTexCoord2f(0.5f + 0.5f * std::cos(angle), 0.5f + 0.5f * std::sin(angle));
        glVertex3f(vx, getHeightAt(vx, vz) + yOffset, vz);
    }
    glEnd();

    glPopAttrib();
    glEndList();
}

void Terrain::buildUnderwaterDome() {
    if (domeDisplayListId != 0) {
        glDeleteLists(domeDisplayListId, 1);
    }

    domeDisplayListId = glGenLists(1);
    glNewList(domeDisplayListId, GL_COMPILE);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_POLYGON_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_FOG);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);

    const float radius = 260.0f;
    const int slices = 28;
    const int stacks = 14;

    // Color gradient from sunlit turquoise surface zenith down to deep ocean horizon fog color
    const Vec3 zenithColor(0.08f, 0.62f, 0.78f);
    const Vec3 midColor(0.04f, 0.36f, 0.52f);
    const Vec3 horizonColor(Config::FOG_COLOR.x, Config::FOG_COLOR.y, Config::FOG_COLOR.z);

    auto sampleGradient = [&](float t) -> Vec3 {
        if (t < 0.45f) {
            float k = t / 0.45f;
            return horizonColor + (midColor - horizonColor) * k;
        } else {
            float k = (t - 0.45f) / 0.55f;
            return midColor + (zenithColor - midColor) * k;
        }
    };

    for (int st = 0; st < stacks; ++st) {
        float phi0 = (static_cast<float>(st) / stacks) * (MATH_PI * 0.5f);
        float phi1 = (static_cast<float>(st + 1) / stacks) * (MATH_PI * 0.5f);

        Vec3 c0 = sampleGradient(static_cast<float>(st) / stacks);
        Vec3 c1 = sampleGradient(static_cast<float>(st + 1) / stacks);

        float y0 = radius * std::sin(phi0) - 8.0f;
        float y1 = radius * std::sin(phi1) - 8.0f;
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

    glDepthMask(GL_TRUE);
    glPopAttrib();
    glEndList();
}

void Terrain::init() {
    TextureManager* tm = TextureManager::getInstance();
    sandTextureId = tm->loadTexture("assets/textures/sand.png");
    pathTextureId = tm->loadTexture("assets/textures/rock.png");

    generateHeightMap();
    buildMesh();
    buildConnectingPaths();
    buildUnderwaterDome();

    Logger::checkGLError("Terrain::init");
    Logger::logInfo("Terrain initialized (" + std::to_string(gridWidth) + "x" +
                    std::to_string(gridDepth) + " seabed + connecting paths + underwater dome)");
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

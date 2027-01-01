#pragma once

#include "../Core/MathTypes.h"

#include <GL/freeglut.h>

#include <vector>

class Terrain {
private:
    GLuint sandTextureId;
    GLuint pathTextureId;
    GLuint skyColorTextureId;
    GLuint skyFlowersTextureId;
    bool hasSkyColorTex;
    bool hasSkyFlowersTex;

    GLuint displayListId;
    GLuint pathsDisplayListId;
    GLuint domeDisplayListId;
    GLuint propsDisplayListId;

    int gridWidth;
    int gridDepth;
    float cellSize;
    float originX;
    float originZ;

    std::vector<float> heightMap;

    float getHeight(int x, int z) const;
    Vec3 calculateNormal(int x, int z) const;
    float computeFlattenFactor(float worldX, float worldZ) const;
    void generateHeightMap();
    void buildMesh();
    void buildConnectingPaths();
    void buildRocksAndProps();
    void buildUnderwaterDome();

public:
    Terrain(int width, int depth, float size);
    ~Terrain();

    void init();
    void renderDome() const;
    void render() const;

    float getHeightAt(float worldX, float worldZ) const;
    Vec3 getNormalAt(float worldX, float worldZ) const;

    float getMinX() const { return originX; }
    float getMaxX() const { return originX + (gridWidth - 1) * cellSize; }
    float getMinZ() const { return originZ; }
    float getMaxZ() const { return originZ + (gridDepth - 1) * cellSize; }
};
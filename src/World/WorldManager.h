#pragma once

#include "../Core/Camera.h"
#include "../Core/IZone.h"
#include "SineRocket.h"
#include "Terrain.h"

#include <memory>
#include <vector>

class WorldManager {
private:
    std::vector<std::unique_ptr<IZone>> zones;
    std::vector<Vec3> zoneCenters;
    Camera camera;
    SineRocket sineRocket;
    Terrain terrain;

    int lastElapsedMs;
    float deltaTime;

    bool keyStates[256];
    bool arrowUp;
    bool arrowDown;
    bool arrowLeft;
    bool arrowRight;
    bool shiftDown;

    bool leftMouseDown;
    bool firstMouse;
    int lastMouseX;
    int lastMouseY;
    bool showDebugColliders;
    bool initialized;
    bool cleanedUp;

    void updateDeltaTime();
    void processContinuousInput();

    void renderOpaquePass();
    void renderSineRocket();
    void renderMirrorPass();
    void renderTransparentPass();

public:
    WorldManager();
    ~WorldManager();

    void init();
    void cleanup();
    void update();
    void render();

    void handleKeyboard(unsigned char key, int x, int y);
    void handleKeyboardUp(unsigned char key, int x, int y);
    void handleSpecialKeys(int key, int x, int y);
    void handleSpecialKeysUp(int key, int x, int y);
    void handleMouseMotion(int x, int y);
    void handleMouseButton(int button, int state, int x, int y);

    Camera& getCamera() { return camera; }
    const Terrain& getTerrain() const { return terrain; }
    float getTerrainHeight(float x, float z) const { return terrain.getHeightAt(x, z); }
};
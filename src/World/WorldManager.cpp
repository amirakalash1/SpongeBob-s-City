#include "WorldManager.h"

#include "../Core/AudioManager.h"
#include "../Core/CollisionManager.h"
#include "../Core/Config.h"
#include "../Core/LightingManager.h"
#include "../Core/Logger.h"
#include "../Core/ObjModelLoader.h"
#include "../Core/PrimitiveDrawer.h"
#include "../Core/TextureManager.h"

#include "../Zones/Zone1_Houses/HousesZone.h"
#include "../Zones/Zone2_KrustyKrab/KrustyKrabZone.h"
#include "../Zones/Zone3_JellyfishPark/ParkZone.h"
#include "../Zones/Zone4_Harbor/HarborZone.h"

#include <GL/freeglut.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <numeric>
#include <string>

WorldManager::WorldManager()
    : sineRocket(Config::ROCKET_LAUNCHPAD_POS),
    terrain(Config::TERRAIN_GRID_WIDTH, Config::TERRAIN_GRID_DEPTH, Config::TERRAIN_CELL_SIZE),
    lastElapsedMs(0),
    deltaTime(0.016f),
    arrowUp(false),
    arrowDown(false),
    arrowLeft(false),
    arrowRight(false),
    shiftDown(false),
    leftMouseDown(false),
    firstMouse(true),
    lastMouseX(Config::WINDOW_WIDTH / 2),
    lastMouseY(Config::WINDOW_HEIGHT / 2),
    showDebugColliders(false),
    initialized(false),
    cleanedUp(false) {
    for (int i = 0; i < 256; ++i) {
        keyStates[i] = false;
    }
}

WorldManager::~WorldManager() {
    cleanup();
}

void WorldManager::init() {
    if (initialized) {
        return;
    }

    Logger::logInfo("Initializing WorldManager...");

    // Initialize core singleton managers FIRST
    TextureManager::getInstance();
    CollisionManager::getInstance()->clear();
    LightingManager::getInstance()->init();
    AudioManager::getInstance()->init();
    AudioManager::getInstance()->playAmbientLoop();

    // Pre-compile reusable unit display lists BEFORE any zone or world object calls glNewList()
    PrimitiveDrawer::init();

    // Instantiate all 4 isolated zones
    zones.clear();
    zoneCenters.clear();

    zones.push_back(std::make_unique<HousesZone>());
    zoneCenters.push_back(Config::ZONE1_CENTER);

    zones.push_back(std::make_unique<KrustyKrabZone>());
    zoneCenters.push_back(Config::ZONE2_CENTER);

    zones.push_back(std::make_unique<ParkZone>());
    zoneCenters.push_back(Config::ZONE3_CENTER);

    zones.push_back(std::make_unique<HarborZone>());
    zoneCenters.push_back(Config::ZONE4_CENTER);

    for (auto& zone : zones) {
        zone->bindCamera(&camera);
        zone->init();
    }

    // Initialize terrain (seabed + paths + rocks + underwater dome) and sine rocket
    terrain.init();
    camera.setTerrainHeightCallback([this](float x, float z) {
        return terrain.getHeightAt(x, z);
        });
    camera.setGroundWalk(true);
    camera.snapToGround();

    sineRocket.init();

    // Orbit target focuses on the Sine Rocket (tracks it live if launched)
    camera.setOrbitTarget(sineRocket.getPosition() + Vec3(0.0f, 3.0f, 0.0f), 26.0f);

    lastElapsedMs = glutGet(GLUT_ELAPSED_TIME);
    initialized = true;
    cleanedUp = false;

    Logger::checkGLError("WorldManager::init");
    Logger::logInfo("WorldManager initialized successfully with " +
        std::to_string(zones.size()) + " zones.");
}

void WorldManager::cleanup() {
    if (cleanedUp) {
        return;
    }
    cleanedUp = true;

    zones.clear();
    zoneCenters.clear();

    if (initialized) {
        ObjModelLoader::cleanup();
        TextureManager::getInstance()->cleanup();
        AudioManager::getInstance()->cleanup();
        PrimitiveDrawer::cleanup();
        CollisionManager::getInstance()->clear();
        Logger::logInfo("WorldManager cleanup complete.");
    }
    Logger::close();
}

void WorldManager::updateDeltaTime() {
    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    float dt = static_cast<float>(nowMs - lastElapsedMs) / 1000.0f;
    lastElapsedMs = nowMs;

    deltaTime = Math::clamp(dt, 0.0f, 0.1f);
}

void WorldManager::processContinuousInput() {
    if (keyStates['w'] || arrowUp)    camera.moveForward(deltaTime);
    if (keyStates['s'] || arrowDown)  camera.moveBackward(deltaTime);
    if (keyStates['a'] || arrowLeft)  camera.moveLeft(deltaTime);
    if (keyStates['d'] || arrowRight) camera.moveRight(deltaTime);
    if (keyStates[' '])               camera.moveUp(deltaTime);
    if (shiftDown || keyStates['q'])  camera.moveDown(deltaTime);
}

void WorldManager::update() {
    if (!initialized) {
        return;
    }

    updateDeltaTime();
    processContinuousInput();

    for (auto& zone : zones) {
        zone->update(deltaTime);
    }

    sineRocket.update(deltaTime);

    // Keep Orbit camera centered on the rocket (even while ascending along its sine wave)
    camera.setOrbitTargetPosition(sineRocket.getPosition() + Vec3(0.0f, 3.0f, 0.0f));
    camera.update(deltaTime);
}

void WorldManager::render() {
    if (!initialized) {
        return;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    // Guarantee clean ModelView matrix at the start of every frame
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    camera.applyView();

    // Re-apply OpenGL light positions in current eye space
    LightingManager::getInstance()->applyAllLights();

    // Strict 4-pass render pipeline
    renderOpaquePass();
    renderSineRocket();
    renderMirrorPass();
    renderTransparentPass();

    if (showDebugColliders) {
        CollisionManager::getInstance()->renderDebugBoxes();
    }

    Logger::checkGLError("WorldManager::render");
    glutSwapBuffers();
}

void WorldManager::renderOpaquePass() {
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_STENCIL_TEST);

    terrain.renderDome();
    terrain.render();

    for (auto& zone : zones) {
        zone->renderOpaque();
    }
}

void WorldManager::renderSineRocket() {
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_STENCIL_TEST);

    sineRocket.render();
}

void WorldManager::renderMirrorPass() {
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    for (auto& zone : zones) {
        zone->renderMirrors();
    }

    glDisable(GL_STENCIL_TEST);
}

void WorldManager::renderTransparentPass() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_STENCIL_TEST);

    // Sort zones back-to-front relative to camera position for correct alpha blending
    std::vector<size_t> order(zones.size());
    std::iota(order.begin(), order.end(), 0);

    Vec3 camPos = camera.getPosition();
    std::sort(order.begin(), order.end(), [this, &camPos](size_t a, size_t b) {
        float distA = Math::lengthSq(zoneCenters[a] - camPos);
        float distB = Math::lengthSq(zoneCenters[b] - camPos);
        return distA > distB;
        });

    for (size_t idx : order) {
        zones[idx]->renderTransparent();
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void WorldManager::handleKeyboard(unsigned char key, int /*x*/, int /*y*/) {
    unsigned char lower = static_cast<unsigned char>(std::tolower(key));
    keyStates[lower] = true;

    int mods = glutGetModifiers();
    shiftDown = (mods & GLUT_ACTIVE_SHIFT) != 0;

    if (lower == 27) { // ESC
        cleanup();
        std::exit(EXIT_SUCCESS);
    }
    else if (lower == '1') {
        camera.setMode(CameraMode::FreeRoam);
        camera.setGroundWalk(true);
    }
    else if (lower == '2') {
        camera.setMode(CameraMode::FreeRoam);
        camera.setGroundWalk(false);
    }
    else if (lower == '3') {
        camera.setMode(CameraMode::Orbit);
    }
    else if (lower == '4') {
        camera.setMode(CameraMode::DriverSeat);
    }
    else if (lower == '+' || lower == '=') {
        camera.orbitZoom(-4.0f);
    }
    else if (lower == '-' || lower == '_') {
        camera.orbitZoom(4.0f);
    }
    else if (lower == static_cast<unsigned char>(std::tolower(Config::KEY_LAUNCH_ROCKET))) {
        sineRocket.launch();
    }
    else if (lower == static_cast<unsigned char>(std::tolower(Config::KEY_INTERACT))) {
        for (auto& zone : zones) {
            zone->handleInput(camera);
        }
    }
    else if (lower == static_cast<unsigned char>(std::tolower(Config::KEY_DEBUG_COLLIDERS))) {
        showDebugColliders = !showDebugColliders;
        Logger::logInfo(std::string("Collision debug boxes: ") +
            (showDebugColliders ? "ON" : "OFF"));
    }
}

void WorldManager::handleKeyboardUp(unsigned char key, int /*x*/, int /*y*/) {
    unsigned char lower = static_cast<unsigned char>(std::tolower(key));
    keyStates[lower] = false;

    int mods = glutGetModifiers();
    shiftDown = (mods & GLUT_ACTIVE_SHIFT) != 0;
}

void WorldManager::handleSpecialKeys(int key, int /*x*/, int /*y*/) {
    int mods = glutGetModifiers();
    shiftDown = (mods & GLUT_ACTIVE_SHIFT) != 0;

    switch (key) {
    case GLUT_KEY_UP:    arrowUp = true; break;
    case GLUT_KEY_DOWN:  arrowDown = true; break;
    case GLUT_KEY_LEFT:  arrowLeft = true; break;
    case GLUT_KEY_RIGHT: arrowRight = true; break;
    case GLUT_KEY_SHIFT_L:
    case GLUT_KEY_SHIFT_R:
        shiftDown = true;
        break;
    default:
        break;
    }
}

void WorldManager::handleSpecialKeysUp(int key, int /*x*/, int /*y*/) {
    switch (key) {
    case GLUT_KEY_UP:    arrowUp = false; break;
    case GLUT_KEY_DOWN:  arrowDown = false; break;
    case GLUT_KEY_LEFT:  arrowLeft = false; break;
    case GLUT_KEY_RIGHT: arrowRight = false; break;
    case GLUT_KEY_SHIFT_L:
    case GLUT_KEY_SHIFT_R:
        shiftDown = false;
        break;
    default:
        break;
    }
}

void WorldManager::handleMouseMotion(int x, int y) {
    // Rotate camera ONLY while the Left Mouse Button is held down (no passive spinning)
    if (!leftMouseDown) {
        lastMouseX = x;
        lastMouseY = y;
        firstMouse = false;
        return;
    }

    if (firstMouse) {
        lastMouseX = x;
        lastMouseY = y;
        firstMouse = false;
        return;
    }

    float deltaX = static_cast<float>(x - lastMouseX);
    float deltaY = static_cast<float>(lastMouseY - y);

    lastMouseX = x;
    lastMouseY = y;

    if (std::abs(deltaX) > 150.0f || std::abs(deltaY) > 150.0f) {
        return;
    }

    camera.rotate(deltaX, deltaY);
}

void WorldManager::handleMouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        leftMouseDown = (state == GLUT_DOWN);
    }
    else if (state == GLUT_DOWN && button == 3) {
        // Mouse wheel up -> zoom in during Orbit mode
        camera.orbitZoom(-4.0f);
    }
    else if (state == GLUT_DOWN && button == 4) {
        // Mouse wheel down -> zoom out during Orbit mode
        camera.orbitZoom(4.0f);
    }
    lastMouseX = x;
    lastMouseY = y;
    firstMouse = false;
}
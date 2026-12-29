#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

#include "Core/Config.h"
#include "Core/Logger.h"
#include "World/WorldManager.h"

#include <GL/freeglut.h>

#include <cstdlib>
#include <string>

static WorldManager gWorldManager;

static void initGLUT(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_STENCIL);
    glutInitWindowSize(Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT);
    glutCreateWindow(Config::WINDOW_TITLE);

    const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    if (!version) {
        Logger::logError("Failed to retrieve OpenGL version.");
        std::exit(EXIT_FAILURE);
    }
    Logger::logInfo(std::string("OpenGL Version: ") + version);

    GLint stencilBits = 0;
    glGetIntegerv(GL_STENCIL_BITS, &stencilBits);
    if (stencilBits == 0) {
        Logger::logWarning("Stencil buffer not available; planar mirrors will not clip correctly.");
    } else {
        Logger::logInfo("Stencil buffer available: " + std::to_string(stencilBits) + " bits");
    }
}

static void initOpenGL() {
    // Deep underwater blue-green clear color matching fog
    glClearColor(Config::FOG_COLOR.x, Config::FOG_COLOR.y, Config::FOG_COLOR.z, Config::FOG_COLOR.w);
    glClearStencil(0);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    glShadeModel(GL_SMOOTH);

    Logger::checkGLError("initOpenGL");
}

static void reshapeCallback(int width, int height) {
    if (height == 0) {
        height = 1;
    }
    float aspect = static_cast<float>(width) / static_cast<float>(height);

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(Config::CAMERA_FOV, aspect, Config::CAMERA_NEAR_PLANE, Config::CAMERA_FAR_PLANE);
    glMatrixMode(GL_MODELVIEW);
}

static void displayCallback() {
    gWorldManager.render();
}

static void idleCallback() {
    gWorldManager.update();
    glutPostRedisplay();
}

static void timerCallback(int /*value*/) {
    glutPostRedisplay();
    int frameMs = 1000 / Config::TARGET_FPS;
    glutTimerFunc(frameMs, timerCallback, 0);
}

static void keyboardCallback(unsigned char key, int x, int y) {
    gWorldManager.handleKeyboard(key, x, y);
}

static void keyboardUpCallback(unsigned char key, int x, int y) {
    gWorldManager.handleKeyboardUp(key, x, y);
}

static void specialCallback(int key, int x, int y) {
    gWorldManager.handleSpecialKeys(key, x, y);
}

static void specialUpCallback(int key, int x, int y) {
    gWorldManager.handleSpecialKeysUp(key, x, y);
}

static void passiveMotionCallback(int x, int y) {
    gWorldManager.handleMouseMotion(x, y);
}

static void motionCallback(int x, int y) {
    gWorldManager.handleMouseMotion(x, y);
}

static void mouseCallback(int button, int state, int x, int y) {
    gWorldManager.handleMouseButton(button, state, x, y);
}

static void cleanupCallback() {
    gWorldManager.cleanup();
}

int main(int argc, char** argv) {
    Logger::init();
    Logger::logInfo("Starting Bikini Bottom Underwater Scene...");
    Logger::logInfo("Controls: WASD/Arrows move | Space up | Shift/Q down | Mouse look | 1/2/3 camera modes | R launch rocket | E interact | B debug colliders | ESC quit");

    initGLUT(argc, argv);
    initOpenGL();
    glutIgnoreKeyRepeat(1);

    gWorldManager.init();
    reshapeCallback(Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT);

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutIdleFunc(idleCallback);
    glutTimerFunc(1000 / Config::TARGET_FPS, timerCallback, 0);
    glutKeyboardFunc(keyboardCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialCallback);
    glutSpecialUpFunc(specialUpCallback);
    glutPassiveMotionFunc(passiveMotionCallback);
    glutMotionFunc(motionCallback);
    glutMouseFunc(mouseCallback);

    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);
    glutCloseFunc(cleanupCallback);

    glutMainLoop();

    gWorldManager.cleanup();
    return 0;
}

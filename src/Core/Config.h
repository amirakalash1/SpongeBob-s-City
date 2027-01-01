#pragma once

#include "MathTypes.h"

namespace Config {
    // Window settings
    constexpr int WINDOW_WIDTH = 1280;
    constexpr int WINDOW_HEIGHT = 720;
    constexpr const char* WINDOW_TITLE = "Bikini Bottom Underwater Scene";
    constexpr int TARGET_FPS = 60;

    // Camera settings
    constexpr float CAMERA_MOVE_SPEED = 16.0f;
    constexpr float CAMERA_MOUSE_SENSITIVITY = 0.12f;
    constexpr float CAMERA_NEAR_PLANE = 0.1f;
    constexpr float CAMERA_FAR_PLANE = 500.0f;
    constexpr float CAMERA_FOV = 60.0f;
    constexpr Vec3 CAMERA_INITIAL_POSITION(0.0f, 9.0f, 30.0f);

    // Collision settings
    constexpr float CAMERA_COLLISION_RADIUS = 1.0f;
    constexpr float INTERACT_RANGE = 8.5f;

    // Lighting & Fog (bright Bikini Bottom turquoise-aqua atmosphere matching sky horizon)
    constexpr Vec4 GLOBAL_AMBIENT(0.36f, 0.44f, 0.48f, 1.0f);
    constexpr Vec4 FOG_COLOR(0.12f, 0.58f, 0.82f, 1.0f);
    constexpr float FOG_DENSITY = 0.0045f;

    // Sine Rocket (Vertical Sine Wave: x = x0 + A*sin(w*t), y = y0 + vy*t, z = z0)
    constexpr float ROCKET_AMPLITUDE = 8.0f;
    constexpr float ROCKET_FREQUENCY = 2.6f;
    constexpr float ROCKET_VELOCITY = 16.0f;       // Vertical climb speed (v_y)
    constexpr float ROCKET_MAX_HEIGHT = 75.0f;     // Reset height above launchpad
    constexpr float ROCKET_MAX_DISTANCE = 150.0f;  // Legacy constant kept for compatibility
    constexpr Vec3 ROCKET_LAUNCHPAD_POS(0.0f, 1.2f, 0.0f);

    // Terrain
    constexpr int TERRAIN_GRID_WIDTH = 200;
    constexpr int TERRAIN_GRID_DEPTH = 200;
    constexpr float TERRAIN_CELL_SIZE = 1.0f;

    // Input keys
    constexpr unsigned char KEY_CAMERA_FREE_ROAM = '1';
    constexpr unsigned char KEY_CAMERA_FREE_FLY = '2';
    constexpr unsigned char KEY_CAMERA_ORBIT = '3';
    constexpr unsigned char KEY_CAMERA_DRIVER = '4';
    constexpr unsigned char KEY_LAUNCH_ROCKET = 'r';
    constexpr unsigned char KEY_INTERACT = 'e';
    constexpr unsigned char KEY_DEBUG_COLLIDERS = 'b';

    // Zone positions (4 quadrants centered at origin)
    constexpr Vec3 ZONE1_CENTER(-50.0f, 0.0f, 50.0f);   // NW: Houses (Pineapple)
    constexpr Vec3 ZONE2_CENTER(50.0f, 0.0f, 50.0f);    // NE: Krusty Krab
    constexpr Vec3 ZONE3_CENTER(-50.0f, 0.0f, -50.0f);  // SW: Jellyfish Park
    constexpr Vec3 ZONE4_CENTER(50.0f, 0.0f, -50.0f);   // SE: Harbor & Submarine
}
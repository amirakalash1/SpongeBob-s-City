#pragma once

#include "MathTypes.h"

#include <GL/freeglut.h>

#include <string>
#include <unordered_map>

class LightingManager {
private:
    static LightingManager* instance;

    struct LightConfig {
        GLenum lightId = GL_LIGHT0;
        Vec4 position = Vec4(0.0f, 10.0f, 0.0f, 1.0f);
        Vec4 ambient = Vec4(0.2f, 0.2f, 0.2f, 1.0f);
        Vec4 diffuse = Vec4(0.8f, 0.8f, 0.8f, 1.0f);
        Vec4 specular = Vec4(0.5f, 0.5f, 0.5f, 1.0f);
        bool isSpotlight = false;
        Vec3 spotDirection = Vec3(0.0f, 0.0f, -1.0f);
        float spotCutoff = 180.0f;
        float spotExponent = 0.0f;
        bool enabled = false;
    };

    std::unordered_map<std::string, LightConfig> lights;

    LightingManager();

    void applyLightConfig(const LightConfig& cfg);

public:
    LightingManager(const LightingManager&) = delete;
    LightingManager& operator=(const LightingManager&) = delete;

    static LightingManager* getInstance();

    void init();

    // Reserve light slot for zone
    void registerZoneLight(const std::string& zoneName, GLenum lightId);

    // Configure light parameters
    void setLightPosition(const std::string& zoneName, const Vec4& position);
    void setLightColor(const std::string& zoneName,
                       const Vec4& ambient,
                       const Vec4& diffuse,
                       const Vec4& specular);

    // Configure spotlight cone parameters (e.g. GL_LIGHT6 submarine headlight)
    void setSpotlight(const std::string& zoneName,
                      const Vec3& direction,
                      float cutoffDeg,
                      float exponent);

    // Enable/disable zone light
    void enableLight(const std::string& zoneName, bool enable);

    // Re-apply all active light positions & spotlight directions in eye space (after gluLookAt)
    void applyAllLights();

    // Setup global underwater lighting (GL_LIGHT0)
    void setupGlobalLighting();

    // Setup underwater fog
    void setupFog();
};

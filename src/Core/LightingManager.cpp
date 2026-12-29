#include "LightingManager.h"
#include "Config.h"
#include "Logger.h"

LightingManager* LightingManager::instance = nullptr;

LightingManager::LightingManager() = default;

LightingManager* LightingManager::getInstance() {
    if (!instance) {
        instance = new LightingManager();
    }
    return instance;
}

void LightingManager::applyLightConfig(const LightConfig& cfg) {
    glLightfv(cfg.lightId, GL_POSITION, Math::valuePtr(cfg.position));
    glLightfv(cfg.lightId, GL_AMBIENT, Math::valuePtr(cfg.ambient));
    glLightfv(cfg.lightId, GL_DIFFUSE, Math::valuePtr(cfg.diffuse));
    glLightfv(cfg.lightId, GL_SPECULAR, Math::valuePtr(cfg.specular));

    if (cfg.isSpotlight) {
        glLightfv(cfg.lightId, GL_SPOT_DIRECTION, Math::valuePtr(cfg.spotDirection));
        glLightf(cfg.lightId, GL_SPOT_CUTOFF, cfg.spotCutoff);
        glLightf(cfg.lightId, GL_SPOT_EXPONENT, cfg.spotExponent);
    } else {
        glLightf(cfg.lightId, GL_SPOT_CUTOFF, 180.0f);
        glLightf(cfg.lightId, GL_SPOT_EXPONENT, 0.0f);
    }

    if (cfg.enabled) {
        glEnable(cfg.lightId);
    } else {
        glDisable(cfg.lightId);
    }
}

void LightingManager::init() {
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    setupGlobalLighting();
    setupFog();

    Logger::checkGLError("LightingManager::init");
    Logger::logInfo("LightingManager initialized (GL_LIGHT0 global + fog configured)");
}

void LightingManager::registerZoneLight(const std::string& zoneName, GLenum lightId) {
    for (const auto& entry : lights) {
        if (entry.first != zoneName && entry.second.lightId == lightId) {
            Logger::logWarning("Light slot conflict: " + zoneName +
                               " attempted to claim slot already owned by " + entry.first);
        }
    }

    LightConfig cfg;
    cfg.lightId = lightId;
    cfg.enabled = true;
    lights[zoneName] = cfg;

    // Gentle distance attenuation for local point/spot lights (not directional GL_LIGHT0)
    if (lightId != GL_LIGHT0) {
        glLightf(lightId, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(lightId, GL_LINEAR_ATTENUATION, 0.015f);
        glLightf(lightId, GL_QUADRATIC_ATTENUATION, 0.0008f);
    }

    applyLightConfig(cfg);
    Logger::logInfo("Registered light for '" + zoneName + "' on slot GL_LIGHT" +
                    std::to_string(static_cast<int>(lightId - GL_LIGHT0)));
}

void LightingManager::setLightPosition(const std::string& zoneName, const Vec4& position) {
    auto it = lights.find(zoneName);
    if (it == lights.end()) {
        Logger::logWarning("setLightPosition: unknown light '" + zoneName + "'");
        return;
    }
    it->second.position = position;
    glLightfv(it->second.lightId, GL_POSITION, Math::valuePtr(position));
}

void LightingManager::setLightColor(const std::string& zoneName,
                                    const Vec4& ambient,
                                    const Vec4& diffuse,
                                    const Vec4& specular) {
    auto it = lights.find(zoneName);
    if (it == lights.end()) {
        Logger::logWarning("setLightColor: unknown light '" + zoneName + "'");
        return;
    }
    it->second.ambient = ambient;
    it->second.diffuse = diffuse;
    it->second.specular = specular;

    glLightfv(it->second.lightId, GL_AMBIENT, Math::valuePtr(ambient));
    glLightfv(it->second.lightId, GL_DIFFUSE, Math::valuePtr(diffuse));
    glLightfv(it->second.lightId, GL_SPECULAR, Math::valuePtr(specular));
}

void LightingManager::setSpotlight(const std::string& zoneName,
                                   const Vec3& direction,
                                   float cutoffDeg,
                                   float exponent) {
    auto it = lights.find(zoneName);
    if (it == lights.end()) {
        Logger::logWarning("setSpotlight: unknown light '" + zoneName + "'");
        return;
    }
    it->second.isSpotlight = true;
    it->second.spotDirection = Math::normalize(direction);
    it->second.spotCutoff = Math::clamp(cutoffDeg, 0.0f, 90.0f);
    it->second.spotExponent = Math::clamp(exponent, 0.0f, 128.0f);

    glLightfv(it->second.lightId, GL_SPOT_DIRECTION, Math::valuePtr(it->second.spotDirection));
    glLightf(it->second.lightId, GL_SPOT_CUTOFF, it->second.spotCutoff);
    glLightf(it->second.lightId, GL_SPOT_EXPONENT, it->second.spotExponent);
}

void LightingManager::enableLight(const std::string& zoneName, bool enable) {
    auto it = lights.find(zoneName);
    if (it == lights.end()) {
        Logger::logWarning("enableLight: unknown light '" + zoneName + "'");
        return;
    }
    it->second.enabled = enable;
    if (enable) {
        glEnable(it->second.lightId);
    } else {
        glDisable(it->second.lightId);
    }
}

void LightingManager::applyAllLights() {
    for (const auto& entry : lights) {
        applyLightConfig(entry.second);
    }
}

void LightingManager::setupGlobalLighting() {
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, Math::valuePtr(Config::GLOBAL_AMBIENT));
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);

    LightConfig global;
    global.lightId = GL_LIGHT0;
    // Directional sunlight filtering through ocean surface
    global.position = Vec4(0.3f, 1.0f, 0.2f, 0.0f);
    global.ambient  = Vec4(0.18f, 0.28f, 0.36f, 1.0f);
    global.diffuse  = Vec4(0.45f, 0.70f, 0.85f, 1.0f);
    global.specular = Vec4(0.6f, 0.8f, 0.9f, 1.0f);
    global.enabled  = true;

    lights["GlobalUnderwater"] = global;
    applyLightConfig(global);
}

void LightingManager::setupFog() {
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, Math::valuePtr(Config::FOG_COLOR));
    glFogf(GL_FOG_DENSITY, Config::FOG_DENSITY);
    glHint(GL_FOG_HINT, GL_NICEST);
}

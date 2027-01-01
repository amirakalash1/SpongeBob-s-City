#define _CRT_SECURE_NO_WARNINGS
#define STB_IMAGE_IMPLEMENTATION
#include "../../Libs/include/stb_image.h"

#include "TextureManager.h"
#include "Logger.h"
#include "MathTypes.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <vector>

namespace {

    bool textureFileExists(const std::string& path) {
        std::ifstream file(path.c_str(), std::ios::binary);
        return file.good();
    }

    // Automatically finds texture files whether assets/ is at project root, parent dir, or src/
    std::string resolveTexturePath(const std::string& normalizedPath) {
        if (textureFileExists(normalizedPath)) {
            return normalizedPath;
        }

        const std::string relPrefixes[] = {
            "../",
            "../../",
            "src/",
            "../src/"
        };
        for (const std::string& prefix : relPrefixes) {
            std::string candidate = prefix + normalizedPath;
            if (textureFileExists(candidate)) {
                return candidate;
            }
        }

        size_t slashPos = normalizedPath.find_last_of('/');
        std::string fileName = (slashPos == std::string::npos)
            ? normalizedPath
            : normalizedPath.substr(slashPos + 1);

        const std::string texDirs[] = {
            "assets/textures/",
            "../assets/textures/",
            "../../assets/textures/",
            "src/assets/textures/",
            "../src/assets/textures/"
        };
        for (const std::string& dir : texDirs) {
            std::string candidate = dir + fileName;
            if (textureFileExists(candidate)) {
                return candidate;
            }
        }

        return normalizedPath;
    }

} // namespace

TextureManager* TextureManager::instance = nullptr;

static inline unsigned char clampByte(int v) {
    return static_cast<unsigned char>((v < 0) ? 0 : ((v > 255) ? 255 : v));
}

// Fast deterministic integer hash for procedural grain/noise
static inline unsigned int hash2D(int x, int y) {
    unsigned int h = static_cast<unsigned int>(x) * 374761393u +
        static_cast<unsigned int>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

TextureManager::TextureManager() : errorTextureId(0) {
    errorTextureId = createErrorTexture();
}

TextureManager::~TextureManager() {
    cleanup();
}

TextureManager* TextureManager::getInstance() {
    if (!instance) {
        instance = new TextureManager();
    }
    return instance;
}

std::string TextureManager::normalizePath(const std::string& filepath) {
    std::string normalized = filepath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    return normalized;
}

ProceduralTextureType TextureManager::inferThemeFromPath(const std::string& path) {
    std::string lower = path;
    std::transform(lower.begin(), lower.end(), lower.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (lower.find("sand") != std::string::npos) return ProceduralTextureType::Sand;
    if (lower.find("pineapple") != std::string::npos) return ProceduralTextureType::Pineapple;
    if (lower.find("wood") != std::string::npos || lower.find("plank") != std::string::npos ||
        lower.find("dock") != std::string::npos) return ProceduralTextureType::Wood;
    if (lower.find("kitchen") != std::string::npos || lower.find("tile") != std::string::npos)
        return ProceduralTextureType::KitchenTile;
    if (lower.find("coral") != std::string::npos) return ProceduralTextureType::Coral;
    if (lower.find("jelly") != std::string::npos) return ProceduralTextureType::Jellyfish;
    if (lower.find("rock") != std::string::npos || lower.find("stone") != std::string::npos ||
        lower.find("road") != std::string::npos || lower.find("path") != std::string::npos)
        return ProceduralTextureType::Rock;
    if (lower.find("submarine") != std::string::npos || lower.find("rocket") != std::string::npos ||
        lower.find("metal") != std::string::npos || lower.find("hull") != std::string::npos ||
        lower.find("aqua") != std::string::npos || lower.find("building") != std::string::npos)
        return ProceduralTextureType::MetalRivets;
    if (lower.find("krusty") != std::string::npos) return ProceduralTextureType::KrustyExterior;
    if (lower.find("interior") != std::string::npos || lower.find("wall") != std::string::npos)
        return ProceduralTextureType::InteriorWall;

    return ProceduralTextureType::DefaultFallback;
}

GLuint TextureManager::uploadRGBAMipmaps(const unsigned char* pixels, int width, int height,
    GLenum wrapMode) {
    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGBA, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    return texId;
}

GLuint TextureManager::createErrorTexture() {
    // 2x2 magenta / black checkerboard kept as explicit error texture
    const unsigned char pixels[2 * 2 * 4] = {
        255,   0, 255, 255,     0,   0,   0, 255,
          0,   0,   0, 255,   255,   0, 255, 255
    };

    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    Logger::checkGLError("TextureManager::createErrorTexture");
    return texId;
}

GLuint TextureManager::generateProceduralTexture(const std::string& key, ProceduralTextureType type) {
    std::string normKey = normalizePath(key);
    auto it = textureCache.find(normKey);
    if (it != textureCache.end()) {
        return it->second;
    }

    constexpr int SIZE = 64;
    std::vector<unsigned char> pixels(SIZE * SIZE * 4, 255);

    for (int y = 0; y < SIZE; ++y) {
        for (int x = 0; x < SIZE; ++x) {
            size_t idx = static_cast<size_t>((y * SIZE + x) * 4);
            unsigned int h = hash2D(x, y);
            int noise = static_cast<int>(h % 29) - 14; // [-14, +14]

            int r = 180, g = 180, b = 180, a = 255;

            switch (type) {
            case ProceduralTextureType::Sand: {
                float ripple = std::sin(y * 0.35f + std::sin(x * 0.15f) * 1.6f);
                int shade = static_cast<int>(ripple * 14.0f) + noise;
                r = 224 + shade;
                g = 198 + shade;
                b = 132 + shade;
                break;
            }
            case ProceduralTextureType::Pineapple: {
                int d1 = (x + y) % 16;
                int d2 = (x - y + 128) % 16;
                bool seam = (d1 <= 1 || d2 <= 1);
                bool centerDot = (d1 >= 7 && d1 <= 9 && d2 >= 7 && d2 <= 9);
                if (seam) {
                    r = 162 + noise / 2;
                    g = 86 + noise / 2;
                    b = 18;
                }
                else if (centerDot) {
                    r = 252;
                    g = 192;
                    b = 58;
                }
                else {
                    r = 240 + noise / 2;
                    g = 148 + noise / 2;
                    b = 26;
                }
                break;
            }
            case ProceduralTextureType::Wood: {
                int plankY = y % 16;
                int plankId = y / 16;
                bool seam = (plankY == 0);
                int grain = static_cast<int>(std::sin((y + plankId * 7) * 0.9f +
                    std::sin(x * 0.25f) * 1.8f) * 12.0f);
                int plankTint = ((plankId % 2) == 0 ? 8 : -8);
                bool nail = ((x == 4 || x == 59) && (plankY == 4 || plankY == 12));
                if (seam) {
                    r = 72; g = 46; b = 26;
                }
                else if (nail) {
                    r = 60; g = 60; b = 66;
                }
                else {
                    r = 152 + grain + plankTint + noise / 3;
                    g = 104 + grain + plankTint + noise / 3;
                    b = 58 + grain / 2 + plankTint;
                }
                break;
            }
            case ProceduralTextureType::KitchenTile: {
                bool dark = ((x / 16) + (y / 16)) % 2 == 0;
                bool grout = (x % 16 == 0 || y % 16 == 0);
                if (grout) {
                    r = 128; g = 136; b = 142;
                }
                else if (dark) {
                    r = 190 + noise / 3;
                    g = 212 + noise / 3;
                    b = 220 + noise / 3;
                }
                else {
                    r = 236 + noise / 3;
                    g = 242 + noise / 3;
                    b = 245 + noise / 3;
                }
                break;
            }
            case ProceduralTextureType::Coral: {
                float bump = std::sin(x * 0.55f) * std::cos(y * 0.55f);
                bool pore = ((h % 17) == 0);
                if (pore) {
                    r = 185; g = 55; b = 98;
                }
                else {
                    int s = static_cast<int>(bump * 18.0f) + noise;
                    r = 236 + s / 2;
                    g = 96 + s;
                    b = 142 + s / 2;
                }
                break;
            }
            case ProceduralTextureType::Jellyfish: {
                float dx = (x - 31.5f) / 31.5f;
                float dy = (y - 31.5f) / 31.5f;
                float rad = std::sqrt(dx * dx + dy * dy);
                float glow = Math::clamp(1.0f - rad * 0.65f, 0.35f, 1.0f);
                r = static_cast<int>(250 * glow);
                g = static_cast<int>(130 * glow + 55);
                b = static_cast<int>(220 * glow + 25);
                a = 215;
                break;
            }
            case ProceduralTextureType::Rock: {
                float strata = std::sin(y * 0.25f + std::sin(x * 0.2f) * 2.2f);
                int s = static_cast<int>(strata * 18.0f) + noise;
                r = 108 + s;
                g = 114 + s;
                b = 122 + s;
                break;
            }
            case ProceduralTextureType::MetalRivets: {
                int px = x % 32;
                int py = y % 32;
                bool seam = (px == 0 || py == 0);
                bool rivet = ((px == 4 || px == 28) && (py == 4 || py == 28));
                int brush = static_cast<int>(hash2D(0, y) % 15) - 7;
                if (seam) {
                    r = 110; g = 114; b = 120;
                }
                else if (rivet) {
                    r = 238; g = 238; b = 242;
                }
                else {
                    r = 205 + brush + noise / 4;
                    g = 208 + brush + noise / 4;
                    b = 214 + brush + noise / 4;
                }
                break;
            }
            case ProceduralTextureType::KrustyExterior: {
                int plankY = y % 12;
                bool seam = (plankY == 0);
                bool barnacle = ((h % 37) == 0);
                if (seam) {
                    r = 78; g = 34; b = 22;
                }
                else if (barnacle) {
                    r = 188; g = 180; b = 160;
                }
                else {
                    r = 162 + noise;
                    g = 76 + noise / 2;
                    b = 48 + noise / 2;
                }
                break;
            }
            case ProceduralTextureType::InteriorWall: {
                bool stripe = (x % 16 < 8);
                int s = stripe ? 10 : -6;
                r = 158 + s + noise / 3;
                g = 202 + s + noise / 3;
                b = 218 + s + noise / 3;
                break;
            }
            case ProceduralTextureType::DefaultFallback:
            default: {
                r = 192 + noise;
                g = 204 + noise;
                b = 212 + noise;
                break;
            }
            }

            pixels[idx + 0] = clampByte(r);
            pixels[idx + 1] = clampByte(g);
            pixels[idx + 2] = clampByte(b);
            pixels[idx + 3] = clampByte(a);
        }
    }

    GLuint texId = uploadRGBAMipmaps(pixels.data(), SIZE, SIZE, GL_REPEAT);
    textureCache[normKey] = texId;
    Logger::checkGLError("TextureManager::generateProceduralTexture(" + normKey + ")");
    return texId;
}

GLuint TextureManager::createSolidColorTexture(const std::string& key,
    unsigned char r,
    unsigned char g,
    unsigned char b,
    unsigned char a) {
    std::string normKey = normalizePath(key);
    auto it = textureCache.find(normKey);
    if (it != textureCache.end()) {
        return it->second;
    }

    const unsigned char pixels[2 * 2 * 4] = {
        r, g, b, a,   r, g, b, a,
        r, g, b, a,   r, g, b, a
    };

    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    textureCache[normKey] = texId;
    return texId;
}

GLuint TextureManager::loadTexture(const std::string& filepath) {
    std::string key = normalizePath(filepath);

    auto it = textureCache.find(key);
    if (it != textureCache.end()) {
        return it->second;
    }

    std::string resolvedPath = resolveTexturePath(key);
    if (resolvedPath != key) {
        auto resolvedIt = textureCache.find(resolvedPath);
        if (resolvedIt != textureCache.end()) {
            textureCache[key] = resolvedIt->second;
            return resolvedIt->second;
        }
    }

    stbi_set_flip_vertically_on_load(1);

    int width = 0;
    int height = 0;
    int channels = 0;
    // Force 4 channels (RGBA) so 2-channel grayscale+alpha, indexed, or RGB PNGs all upload safely
    unsigned char* data = stbi_load(resolvedPath.c_str(), &width, &height, &channels, 4);

    if (!data) {
        ProceduralTextureType theme = inferThemeFromPath(key);
        Logger::logWarning("Texture file missing (" + filepath +
            "); generating procedural fallback texture.");
        return generateProceduralTexture(key, theme);
    }

    GLuint textureId = uploadRGBAMipmaps(data, width, height, GL_REPEAT);
    stbi_image_free(data);

    Logger::checkGLError("TextureManager::loadTexture(" + resolvedPath + ")");
    textureCache[key] = textureId;
    if (resolvedPath != key) {
        textureCache[resolvedPath] = textureId;
    }
    Logger::logInfo("Loaded texture: " + resolvedPath + " (" + std::to_string(width) + "x" +
        std::to_string(height) + ", src_ch=" + std::to_string(channels) + ")");
    return textureId;
}

void TextureManager::bindTexture(GLuint textureId, GLenum /*textureUnit*/) {
    glBindTexture(GL_TEXTURE_2D, textureId);
}

void TextureManager::cleanup() {
    std::vector<GLuint> uniqueIds;
    uniqueIds.reserve(textureCache.size());

    for (auto& entry : textureCache) {
        if (entry.second != 0 &&
            std::find(uniqueIds.begin(), uniqueIds.end(), entry.second) == uniqueIds.end()) {
            uniqueIds.push_back(entry.second);
        }
    }
    for (GLuint id : uniqueIds) {
        glDeleteTextures(1, &id);
    }
    textureCache.clear();

    if (errorTextureId != 0) {
        glDeleteTextures(1, &errorTextureId);
        errorTextureId = 0;
    }
}
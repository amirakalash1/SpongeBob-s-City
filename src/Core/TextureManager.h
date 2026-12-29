#pragma once

#include <GL/freeglut.h>

#include <string>
#include <unordered_map>

#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif

enum class ProceduralTextureType {
    Sand,
    Pineapple,
    Wood,
    KitchenTile,
    Coral,
    Jellyfish,
    Rock,
    MetalRivets,
    KrustyExterior,
    InteriorWall,
    DefaultFallback
};

class TextureManager {
private:
    static TextureManager* instance;
    std::unordered_map<std::string, GLuint> textureCache;
    GLuint errorTextureId;

    TextureManager();
    GLuint createErrorTexture();
    GLuint uploadRGBAMipmaps(const unsigned char* pixels, int width, int height,
                             GLenum wrapMode = GL_REPEAT);
    static std::string normalizePath(const std::string& filepath);
    static ProceduralTextureType inferThemeFromPath(const std::string& path);

public:
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    static TextureManager* getInstance();
    ~TextureManager();

    // Load texture from file via stb_image.h (cached).
    // If file is missing, logs a warning and generates a themed procedural fallback texture.
    GLuint loadTexture(const std::string& filepath);

    // Explicitly generate and cache a themed 64x64 procedural texture
    GLuint generateProceduralTexture(const std::string& key, ProceduralTextureType type);

    // Create/register a solid-color procedural 2x2 texture
    GLuint createSolidColorTexture(const std::string& key,
                                   unsigned char r,
                                   unsigned char g,
                                   unsigned char b,
                                   unsigned char a = 255);

    // Bind texture to active texture unit
    void bindTexture(GLuint textureId, GLenum textureUnit = GL_TEXTURE0);

    GLuint getErrorTextureId() const { return errorTextureId; }

    // Release all textures
    void cleanup();
};

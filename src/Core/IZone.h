#pragma once

class Camera;

class IZone {
public:
    virtual ~IZone() = default;

    // Initialize zone resources, collision boxes, lights
    virtual void init() = 0;

    // Update zone state and animations
    virtual void update(float deltaTime) = 0;

    // Render solid geometry with depth write enabled
    virtual void renderOpaque() = 0;

    // Render planar mirrors using stencil buffer
    virtual void renderMirrors() = 0;

    // Render transparent surfaces with alpha blending
    virtual void renderTransparent() = 0;

    // Handle zone-specific user input (door opening, submarine entry, etc.)
    virtual void handleInput(const Camera& camera) = 0;

    // Optional hook allowing WorldManager to provide a mutable Camera reference
    // (used by Zone4_Harbor for Driver's Seat attach/detach without const_cast).
    virtual void bindCamera(Camera* /*camera*/) {}
};

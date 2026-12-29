#pragma once

#include "MathTypes.h"

#include <vector>

struct AABB {
    Vec3 min;
    Vec3 max;
    bool active = true;
};

class CollisionManager {
private:
    static CollisionManager* instance;
    std::vector<AABB> collisionBoxes;
    int nextId;

    CollisionManager();

public:
    CollisionManager(const CollisionManager&) = delete;
    CollisionManager& operator=(const CollisionManager&) = delete;

    static CollisionManager* getInstance();

    // Add a new collision box, returns unique ID
    int addBox(const Vec3& min, const Vec3& max);

    // Enable/disable collision box dynamically (used by zone doors)
    void setBoxActive(int colliderId, bool active);

    // Query whether a collider is currently active
    bool isBoxActive(int colliderId) const;

    // Check if point collides with any active box
    bool checkPointCollision(const Vec3& point) const;

    // Check if sphere collides with any active box
    bool checkSphereCollision(const Vec3& center, float radius) const;

    // Helper: AABB-AABB intersection test
    bool aabbIntersect(const AABB& a, const AABB& b) const;

    // Reset all collision boxes (useful for testing/cleanup)
    void clear();

    // Debug visualization of active collision boxes
    void renderDebugBoxes() const;
};

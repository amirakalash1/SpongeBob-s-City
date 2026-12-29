#include "CollisionManager.h"

#include <GL/freeglut.h>

#include <algorithm>

CollisionManager* CollisionManager::instance = nullptr;

CollisionManager::CollisionManager() : nextId(0) {}

CollisionManager* CollisionManager::getInstance() {
    if (!instance) {
        instance = new CollisionManager();
    }
    return instance;
}

int CollisionManager::addBox(const Vec3& min, const Vec3& max) {
    AABB box;
    box.min = Vec3(std::min(min.x, max.x), std::min(min.y, max.y), std::min(min.z, max.z));
    box.max = Vec3(std::max(min.x, max.x), std::max(min.y, max.y), std::max(min.z, max.z));
    box.active = true;

    int id = nextId++;
    collisionBoxes.push_back(box);
    return id;
}

void CollisionManager::setBoxActive(int colliderId, bool active) {
    if (colliderId >= 0 && colliderId < static_cast<int>(collisionBoxes.size())) {
        collisionBoxes[colliderId].active = active;
    }
}

bool CollisionManager::isBoxActive(int colliderId) const {
    if (colliderId >= 0 && colliderId < static_cast<int>(collisionBoxes.size())) {
        return collisionBoxes[colliderId].active;
    }
    return false;
}

bool CollisionManager::checkPointCollision(const Vec3& point) const {
    for (const auto& box : collisionBoxes) {
        if (!box.active) continue;
        if (point.x >= box.min.x && point.x <= box.max.x &&
            point.y >= box.min.y && point.y <= box.max.y &&
            point.z >= box.min.z && point.z <= box.max.z) {
            return true;
        }
    }
    return false;
}

bool CollisionManager::checkSphereCollision(const Vec3& center, float radius) const {
    float radiusSq = radius * radius;
    for (const auto& box : collisionBoxes) {
        if (!box.active) continue;

        // Closest point on AABB to sphere center
        float closestX = Math::clamp(center.x, box.min.x, box.max.x);
        float closestY = Math::clamp(center.y, box.min.y, box.max.y);
        float closestZ = Math::clamp(center.z, box.min.z, box.max.z);

        float dx = center.x - closestX;
        float dy = center.y - closestY;
        float dz = center.z - closestZ;

        if ((dx * dx + dy * dy + dz * dz) <= radiusSq) {
            return true;
        }
    }
    return false;
}

bool CollisionManager::aabbIntersect(const AABB& a, const AABB& b) const {
    return (a.min.x <= b.max.x && a.max.x >= b.min.x) &&
           (a.min.y <= b.max.y && a.max.y >= b.min.y) &&
           (a.min.z <= b.max.z && a.max.z >= b.min.z);
}

void CollisionManager::clear() {
    collisionBoxes.clear();
    nextId = 0;
}

void CollisionManager::renderDebugBoxes() const {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POLYGON_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glLineWidth(1.5f);

    for (const auto& box : collisionBoxes) {
        if (!box.active) {
            glColor3f(0.0f, 1.0f, 0.0f); // Green for disabled (e.g. open doors)
        } else {
            glColor3f(1.0f, 0.0f, 0.0f); // Red for active colliders
        }

        const Vec3& mn = box.min;
        const Vec3& mx = box.max;

        glBegin(GL_LINES);
        // Bottom rectangle
        glVertex3f(mn.x, mn.y, mn.z); glVertex3f(mx.x, mn.y, mn.z);
        glVertex3f(mx.x, mn.y, mn.z); glVertex3f(mx.x, mn.y, mx.z);
        glVertex3f(mx.x, mn.y, mx.z); glVertex3f(mn.x, mn.y, mx.z);
        glVertex3f(mn.x, mn.y, mx.z); glVertex3f(mn.x, mn.y, mn.z);

        // Top rectangle
        glVertex3f(mn.x, mx.y, mn.z); glVertex3f(mx.x, mx.y, mn.z);
        glVertex3f(mx.x, mx.y, mn.z); glVertex3f(mx.x, mx.y, mx.z);
        glVertex3f(mx.x, mx.y, mx.z); glVertex3f(mn.x, mx.y, mx.z);
        glVertex3f(mn.x, mx.y, mx.z); glVertex3f(mn.x, mx.y, mn.z);

        // Vertical edges
        glVertex3f(mn.x, mn.y, mn.z); glVertex3f(mn.x, mx.y, mn.z);
        glVertex3f(mx.x, mn.y, mn.z); glVertex3f(mx.x, mx.y, mn.z);
        glVertex3f(mx.x, mn.y, mx.z); glVertex3f(mx.x, mx.y, mx.z);
        glVertex3f(mn.x, mn.y, mx.z); glVertex3f(mn.x, mx.y, mx.z);
        glEnd();
    }

    glPopAttrib();
}

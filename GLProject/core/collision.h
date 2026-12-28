#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <string>

struct BoundingBox {
    glm::vec3 min;
    glm::vec3 max;
    std::string tag;
    bool active = true;
};

class CollisionManager {
public:
    float floorY = 1.4f;

    void clear() { boxes.clear(); }

    void addBox(const glm::vec3& minP, const glm::vec3& maxP, const std::string& tag = "") {
        boxes.push_back({ minP, maxP, tag, true });
    }

    void addBoxCenterSize(const glm::vec3& center, const glm::vec3& size, const std::string& tag = "") {
        glm::vec3 half = size * 0.5f;
        boxes.push_back({ center - half, center + half, tag, true });
    }

    void setTagActive(const std::string& tag, bool isActive) {
        for (auto& b : boxes) {
            if (b.tag == tag) b.active = isActive;
        }
    }

    bool collides(const glm::vec3& pos, float radius = 0.5f) const {
        for (const auto& b : boxes) {
            if (!b.active) continue;
            bool overlapX = (pos.x + radius > b.min.x) && (pos.x - radius < b.max.x);
            bool overlapY = (pos.y + radius > b.min.y) && (pos.y - radius < b.max.y);
            bool overlapZ = (pos.z + radius > b.min.z) && (pos.z - radius < b.max.z);
            if (overlapX && overlapY && overlapZ) return true;
        }
        return false;
    }

    glm::vec3 resolveMove(const glm::vec3& oldPos, const glm::vec3& targetPos, float radius = 0.5f) const {
        glm::vec3 result = oldPos;

        glm::vec3 tryX(targetPos.x, result.y, result.z);
        if (!collides(tryX, radius)) result.x = targetPos.x;

        glm::vec3 tryZ(result.x, result.y, targetPos.z);
        if (!collides(tryZ, radius)) result.z = targetPos.z;

        glm::vec3 tryY(result.x, targetPos.y, result.z);
        if (tryY.y < floorY) tryY.y = floorY;
        if (!collides(tryY, radius)) result.y = tryY.y;

        return result;
    }

private:
    std::vector<BoundingBox> boxes;
};

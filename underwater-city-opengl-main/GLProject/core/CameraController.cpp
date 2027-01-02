#include "CameraController.h"
#include <algorithm>
#include <cmath>
#include <iostream>

CameraController::CameraController(glm::vec3 startPos) : freeCam(startPos) {}

void CameraController::setMode(CameraMode newMode) {
    mode = newMode;
    if (mode == CameraMode::FREE_ROAM)
        std::cout << "[Camera] Mode: FREE ROAM (WASD + Space/Shift + Mouse)" << std::endl;
    else if (mode == CameraMode::ORBIT)
        std::cout << "[Camera] Mode: ORBIT (Mouse to rotate, Scroll or W/S to zoom)" << std::endl;
    else if (mode == CameraMode::DRIVERS_SEAT)
        std::cout << "[Camera] Mode: DRIVER'S SEAT (Mouse to look around)" << std::endl;
}

void CameraController::setDriverTransform(const glm::vec3& pos, const glm::vec3& forward) {
    seatPosition = pos;
    if (glm::length(forward) > 0.001f)
        seatForward = glm::normalize(forward);
}

void CameraController::processKeyboard(GLFWwindow* window, float dt, const CollisionManager& collisions) {
    if (mode == CameraMode::FREE_ROAM) {
        glm::vec3 oldPos = freeCam.Position;
        float speedFactor = (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) ? 2.2f : 1.0f;
        float moveDt = dt * speedFactor * (swimSpeed / 2.5f);

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) freeCam.ProcessKeyboard(FORWARD, moveDt);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) freeCam.ProcessKeyboard(BACKWARD, moveDt);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) freeCam.ProcessKeyboard(LEFT, moveDt);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) freeCam.ProcessKeyboard(RIGHT, moveDt);
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) freeCam.Position.y += swimSpeed * speedFactor * dt;
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) freeCam.Position.y -= swimSpeed * speedFactor * dt;

        // تطبيق التصادم ومنع اختراق الجدران والقاع
        freeCam.Position = collisions.resolveMove(oldPos, freeCam.Position, 0.6f);
    }
    else if (mode == CameraMode::ORBIT) {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) orbitDistance = std::max(8.0f, orbitDistance - 20.0f * dt);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) orbitDistance = std::min(110.0f, orbitDistance + 20.0f * dt);
    }
}

void CameraController::processMouse(float xoffset, float yoffset) {
    if (mode == CameraMode::FREE_ROAM) {
        freeCam.ProcessMouseMovement(xoffset, yoffset);
    }
    else if (mode == CameraMode::ORBIT) {
        orbitYaw += xoffset * 0.25f;
        orbitPitch = std::clamp(orbitPitch + yoffset * 0.25f, 5.0f, 85.0f);
    }
    else if (mode == CameraMode::DRIVERS_SEAT) {
        seatLookYaw = std::clamp(seatLookYaw + xoffset * 0.15f, -75.0f, 75.0f);
        seatLookPitch = std::clamp(seatLookPitch + yoffset * 0.15f, -35.0f, 45.0f);
    }
}

void CameraController::processScroll(float yoffset) {
    if (mode == CameraMode::ORBIT) {
        orbitDistance = std::clamp(orbitDistance - yoffset * 2.5f, 8.0f, 110.0f);
    }
}

glm::vec3 CameraController::getPosition() const {
    if (mode == CameraMode::FREE_ROAM) {
        return freeCam.Position;
    }
    else if (mode == CameraMode::ORBIT) {
        float yawRad = glm::radians(orbitYaw);
        float pitchRad = glm::radians(orbitPitch);
        glm::vec3 offset(
            orbitDistance * cosf(pitchRad) * cosf(yawRad),
            orbitDistance * sinf(pitchRad),
            orbitDistance * cosf(pitchRad) * sinf(yawRad)
        );
        return orbitTarget + offset;
    }
    return seatPosition;
}

glm::vec3 CameraController::getFront() const {
    if (mode == CameraMode::FREE_ROAM) {
        return freeCam.Front;
    }
    else if (mode == CameraMode::ORBIT) {
        return glm::normalize(orbitTarget - getPosition());
    }
    // Driver's Seat: تدوير خفيف للرأس حول اتجاه المركبة
    float baseYaw = atan2f(seatForward.z, seatForward.x);
    float yaw = baseYaw + glm::radians(seatLookYaw);
    float pitch = glm::radians(seatLookPitch);
    return glm::normalize(glm::vec3(cosf(pitch) * cosf(yaw), sinf(pitch), cosf(pitch) * sinf(yaw)));
}

glm::mat4 CameraController::getViewMatrix() {
    if (mode == CameraMode::FREE_ROAM) {
        return freeCam.GetViewMatrix();
    }
    else if (mode == CameraMode::ORBIT) {
        return glm::lookAt(getPosition(), orbitTarget, glm::vec3(0.0f, 1.0f, 0.0f));
    }
    glm::vec3 pos = getPosition();
    return glm::lookAt(pos, pos + getFront(), glm::vec3(0.0f, 1.0f, 0.0f));
}

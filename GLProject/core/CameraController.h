#pragma once
#include <glad/glad.h>
#define GLFW_TNCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <learnopengl/camera.h>
#include "Collision.h"

enum class CameraMode {
    FREE_ROAM,
    ORBIT,
    DRIVERS_SEAT
};

class CameraController {
public:
    Camera freeCam;
    CameraMode mode = CameraMode::FREE_ROAM;

    // إعدادات Orbit
    glm::vec3 orbitTarget = glm::vec3(0.0f, 3.0f, 0.0f);
    float orbitDistance = 35.0f;
    float orbitYaw = -45.0f;
    float orbitPitch = 25.0f;

    // إعدادات Driver's Seat (بيرتبط بوسيلة النقل بالميناء)
    glm::vec3 seatPosition = glm::vec3(0.0f, 3.0f, 10.0f);
    glm::vec3 seatForward  = glm::vec3(0.0f, 0.0f, -1.0f);
    float seatLookYaw = 0.0f;
    float seatLookPitch = 0.0f;

    float swimSpeed = 10.0f;

    CameraController(glm::vec3 startPos = glm::vec3(0.0f, 3.0f, 18.0f));

    void setMode(CameraMode newMode);
    void setDriverTransform(const glm::vec3& pos, const glm::vec3& forward);

    void processKeyboard(GLFWwindow* window, float dt, const CollisionManager& collisions);
    void processMouse(float xoffset, float yoffset);
    void processScroll(float yoffset);

    glm::mat4 getViewMatrix() ;
    glm::vec3 getPosition() const;
    glm::vec3 getFront() const;
};

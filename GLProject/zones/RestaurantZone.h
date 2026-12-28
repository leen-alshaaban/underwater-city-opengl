#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "../core/SceneObject.h"
#include "../core/Mesh.h"
#include "../core/Collision.h"
#include "../core/TextureUtils.h"

class RestaurantZone : public SceneObject {
public:
    void init(GLuint defaultWhiteTex) override;
    void update(float dt, float totalTime) override;
    void drawOpaque(Shader& shader) override;
    void drawMirror(Shader& shader, const glm::vec3& camPos) override;
    void drawTransparent(Shader& shader) override;
    void registerCollisions(CollisionManager& cm) override;
    void onKeyPress(int key) override;

    bool isInteriorLampOn() const { return lampOn; }
    glm::vec3 getInteriorLampPos() const { return restPos + glm::vec3(0.0f, 4.1f, 0.5f); }
    glm::vec3 getPlazaLampPos() const { return restPos + glm::vec3(-6.5f, 7.2f, 9.5f); }

private:
    GLuint whiteTex = 0;
    TexAsset woodTex;
    TexAsset tileTex;

    CollisionManager* collisionRef = nullptr;

    Mesh boxMesh;
    Mesh floorMesh;
    Mesh plazaMesh;
    Mesh sphereMesh;
    Mesh hemiMesh;
    Mesh cylMesh;
    Mesh coneMesh;
    Mesh halfCylMesh;

    glm::vec3 restPos = glm::vec3(24.0f, 0.0f, -13.0f);

    bool doorsOpen = false;
    float doorAngle = 0.0f;
    bool curtainsOpen = true;
    float curtainFactor = 1.0f;
    bool lampOn = true;
    float flagWaveTime = 0.0f;

    void drawBuildingShell(Shader& shader, const glm::mat4& parent, bool isReflection);
    void drawDoorsFrame(Shader& shader, const glm::mat4& parent);
    void drawCurtains(Shader& shader, const glm::mat4& parent);
    void drawInterior(Shader& shader, const glm::mat4& parent);
    void drawExteriorPlaza(Shader& shader);
    void drawTableSet(Shader& shader, const glm::mat4& parent, const glm::vec3& localPos, bool withUmbrella);
};

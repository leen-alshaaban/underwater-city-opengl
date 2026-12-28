#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "../core/SceneObject.h"
#include "../core/Mesh.h"
#include "../core/Collision.h"
#include "../core/TextureUtils.h"

class HousesZone : public SceneObject {
public:
    void init(GLuint defaultWhiteTex) override;
    void update(float dt, float totalTime) override;
    void drawOpaque(Shader& shader) override;
    void drawTransparent(Shader& shader) override;
    void registerCollisions(CollisionManager& cm) override;
    void onKeyPress(int key) override;

    bool isInteriorLampOn() const { return lampOn; }
    glm::vec3 getInteriorLampPos() const { return pineapplePos + glm::vec3(0.0f, 4.2f, 0.0f); }

private:
    GLuint whiteTex = 0;
    TexAsset pineappleTex;
    TexAsset rockTex;
    TexAsset shellTex;
    TexAsset woodTex;
    TexAsset roadTex;

    CollisionManager* collisionRef = nullptr;

    Mesh boxMesh;
    Mesh sphereMesh;
    Mesh hemiMesh;
    Mesh cylMesh;
    Mesh coneMesh;

    glm::vec3 pineapplePos = glm::vec3(-18.0f, 0.0f, -13.0f);
    glm::vec3 rockPos      = glm::vec3(-31.0f, 0.0f, -13.0f);
    glm::vec3 shellPos     = glm::vec3(-43.0f, 0.0f, -13.0f);

    bool doorOpen = false;
    float doorAngle = 0.0f;
    bool lampOn = true;
    float vaneAngle = 0.0f;

    void drawPineappleHouse(Shader& shader);
    void drawPineappleInterior(Shader& shader);
    void drawRockHouse(Shader& shader);
    void drawShellHouse(Shader& shader);
    void drawNeighborhoodProps(Shader& shader);
};

#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <learnopengl/shader_m.h>
#include "Collision.h"

struct MaterialProps {
    glm::vec3 ambient  = glm::vec3(0.4f);
    glm::vec3 diffuse  = glm::vec3(0.85f);
    glm::vec3 specular = glm::vec3(0.3f);
    float shininess    = 32.0f;
};

inline void applyMaterial(Shader& shader, const glm::mat4& model, const glm::vec4& color, GLuint tex, const MaterialProps& mat = MaterialProps()) {
    glBindTexture(GL_TEXTURE_2D, tex);
    shader.setMat4("model", model);
    shader.setVec4("objectColor", color);
    shader.setVec3("material.ambient", mat.ambient);
    shader.setVec3("material.diffuse", mat.diffuse);
    shader.setVec3("material.specular", mat.specular);
    shader.setFloat("material.shininess", mat.shininess);
}

class SceneObject {
public:
    virtual void init(GLuint defaultWhiteTex) {}
    virtual void update(float dt, float totalTime) {}
    virtual void drawOpaque(Shader& shader) = 0;
    virtual void drawMirror(Shader& shader, const glm::vec3& camPos) {}
    virtual void drawTransparent(Shader& shader) {}
    virtual void registerCollisions(CollisionManager& cm) {}
    virtual void onKeyPress(int key) {}
    virtual ~SceneObject() = default;
};

#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

class Mesh {
public:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;
    unsigned int indexCount = 0;

    Mesh() = default;
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);

    void draw() const;
    void cleanup();

    // أشكال هندسية جاهزة مبنية بالكود
    static Mesh createBox(float w = 1.0f, float h = 1.0f, float d = 1.0f, float uvScale = 1.0f);
    static Mesh createPlane(float w = 1.0f, float d = 1.0f, float uvScale = 1.0f);
    static Mesh createSphere(float radius = 1.0f, int sectors = 24, int stacks = 16, bool hemisphere = false);
    static Mesh createCylinder(float radiusBottom = 1.0f, float radiusTop = 1.0f, float height = 1.0f, int sectors = 24, bool capped = true);
    static Mesh createHalfCylinder(float radius = 1.0f, float length = 1.0f, int sectors = 20);
};

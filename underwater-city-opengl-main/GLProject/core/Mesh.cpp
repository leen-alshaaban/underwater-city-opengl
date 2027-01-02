#include "Mesh.h"
#include <cmath>

static const float PI_VAL = 3.14159265359f;

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
    indexCount = static_cast<unsigned int>(indices.size());

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // 0: position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    glEnableVertexAttribArray(0);
    // 1: normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(1);
    // 2: texCoord
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Mesh::draw() const {
    if (VAO == 0 || indexCount == 0) return;
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Mesh::cleanup() {
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (EBO) glDeleteBuffers(1, &EBO);
    VAO = VBO = EBO = 0;
    indexCount = 0;
}

Mesh Mesh::createBox(float w, float h, float d, float uvScale) {
    float x = w * 0.5f, y = h * 0.5f, z = d * 0.5f;
    float u = uvScale, v = uvScale;

    std::vector<Vertex> verts = {
        // Front (+Z)
        {{-x,-y, z},{0,0,1},{0,0}}, {{ x,-y, z},{0,0,1},{u,0}}, {{ x, y, z},{0,0,1},{u,v}}, {{-x, y, z},{0,0,1},{0,v}},
        // Back (-Z)
        {{ x,-y,-z},{0,0,-1},{0,0}}, {{-x,-y,-z},{0,0,-1},{u,0}}, {{-x, y,-z},{0,0,-1},{u,v}}, {{ x, y,-z},{0,0,-1},{0,v}},
        // Left (-X)
        {{-x,-y,-z},{-1,0,0},{0,0}}, {{-x,-y, z},{-1,0,0},{u,0}}, {{-x, y, z},{-1,0,0},{u,v}}, {{-x, y,-z},{-1,0,0},{0,v}},
        // Right (+X)
        {{ x,-y, z},{1,0,0},{0,0}}, {{ x,-y,-z},{1,0,0},{u,0}}, {{ x, y,-z},{1,0,0},{u,v}}, {{ x, y, z},{1,0,0},{0,v}},
        // Top (+Y)
        {{-x, y, z},{0,1,0},{0,0}}, {{ x, y, z},{0,1,0},{u,0}}, {{ x, y,-z},{0,1,0},{u,v}}, {{-x, y,-z},{0,1,0},{0,v}},
        // Bottom (-Y)
        {{-x,-y,-z},{0,-1,0},{0,0}}, {{ x,-y,-z},{0,-1,0},{u,0}}, {{ x,-y, z},{0,-1,0},{u,v}}, {{-x,-y, z},{0,-1,0},{0,v}}
    };

    std::vector<unsigned int> idx;
    for (unsigned int f = 0; f < 6; f++) {
        unsigned int b = f * 4;
        idx.insert(idx.end(), { b, b + 1, b + 2, b, b + 2, b + 3 });
    }
    return Mesh(verts, idx);
}

Mesh Mesh::createPlane(float w, float d, float uvScale) {
    float x = w * 0.5f, z = d * 0.5f;
    std::vector<Vertex> verts = {
        {{-x, 0,  z}, {0, 1, 0}, {0, 0}},
        {{ x, 0,  z}, {0, 1, 0}, {uvScale, 0}},
        {{ x, 0, -z}, {0, 1, 0}, {uvScale, uvScale}},
        {{-x, 0, -z}, {0, 1, 0}, {0, uvScale}}
    };
    std::vector<unsigned int> idx = { 0, 1, 2, 0, 2, 3 };
    return Mesh(verts, idx);
}

Mesh Mesh::createSphere(float radius, int sectors, int stacks, bool hemisphere) {
    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;

    int maxStack = hemisphere ? stacks / 2 : stacks;
    for (int i = 0; i <= maxStack; ++i) {
        float stackAngle = PI_VAL / 2.0f - i * (PI_VAL / stacks); // from +pi/2 to -pi/2
        float xy = radius * cosf(stackAngle);
        float y = radius * sinf(stackAngle);

        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = j * (2.0f * PI_VAL / sectors);
            float x = xy * cosf(sectorAngle);
            float z = xy * sinf(sectorAngle);

            glm::vec3 pos(x, y, z);
            glm::vec3 norm = glm::normalize(pos);
            glm::vec2 uv((float)j / sectors, (float)i / maxStack);
            verts.push_back({ pos, norm, uv });
        }
    }

    for (int i = 0; i < maxStack; ++i) {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;
        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            idx.push_back(k1);
            idx.push_back(k2);
            idx.push_back(k1 + 1);

            idx.push_back(k1 + 1);
            idx.push_back(k2);
            idx.push_back(k2 + 1);
        }
    }
    return Mesh(verts, idx);
}

Mesh Mesh::createCylinder(float radiusBottom, float radiusTop, float height, int sectors, bool capped) {
    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;
    float halfH = height * 0.5f;

    // السطح الجانبي
    float slope = (radiusBottom - radiusTop) / height;
    for (int i = 0; i <= sectors; ++i) {
        float theta = i * (2.0f * PI_VAL / sectors);
        float c = cosf(theta), s = sinf(theta);
        glm::vec3 norm = glm::normalize(glm::vec3(c, slope, s));
        float u = (float)i / sectors;

        verts.push_back({ { radiusBottom * c, -halfH, radiusBottom * s }, norm, { u, 0.0f } });
        verts.push_back({ { radiusTop * c,     halfH, radiusTop * s    }, norm, { u, 1.0f } });
    }
    for (int i = 0; i < sectors; ++i) {
        unsigned int b = i * 2;
        idx.insert(idx.end(), { b, b + 2, b + 1, b + 1, b + 2, b + 3 });
    }

    if (capped) {
        // الغطاء السفلي
        if (radiusBottom > 0.001f) {
            unsigned int centerIdx = (unsigned int)verts.size();
            verts.push_back({ { 0, -halfH, 0 }, { 0, -1, 0 }, { 0.5f, 0.5f } });
            for (int i = 0; i <= sectors; ++i) {
                float theta = i * (2.0f * PI_VAL / sectors);
                float c = cosf(theta), s = sinf(theta);
                verts.push_back({ { radiusBottom * c, -halfH, radiusBottom * s }, { 0, -1, 0 }, { 0.5f + 0.5f * c, 0.5f + 0.5f * s } });
            }
            for (int i = 0; i < sectors; ++i)
                idx.insert(idx.end(), { centerIdx, centerIdx + 1 + i, centerIdx + 2 + i });
        }
        // الغطاء العلوي
        if (radiusTop > 0.001f) {
            unsigned int centerIdx = (unsigned int)verts.size();
            verts.push_back({ { 0, halfH, 0 }, { 0, 1, 0 }, { 0.5f, 0.5f } });
            for (int i = 0; i <= sectors; ++i) {
                float theta = i * (2.0f * PI_VAL / sectors);
                float c = cosf(theta), s = sinf(theta);
                verts.push_back({ { radiusTop * c, halfH, radiusTop * s }, { 0, 1, 0 }, { 0.5f + 0.5f * c, 0.5f + 0.5f * s } });
            }
            for (int i = 0; i < sectors; ++i)
                idx.insert(idx.end(), { centerIdx, centerIdx + 2 + i, centerIdx + 1 + i });
        }
    }
    return Mesh(verts, idx);
}

Mesh Mesh::createHalfCylinder(float radius, float length, int sectors) {
    // نص أسطوانة ممتدة على محور Z (مثالية لسقف مطعم سلطع برغر)
    std::vector<Vertex> verts;
    std::vector<unsigned int> idx;
    float halfL = length * 0.5f;

    for (int i = 0; i <= sectors; ++i) {
        float theta = i * (PI_VAL / sectors); // من 0 إلى pi (القوس العلوي)
        float c = cosf(theta), s = sinf(theta);
        glm::vec3 norm(c, s, 0.0f);
        float u = (float)i / sectors;

        verts.push_back({ { radius * c, radius * s, -halfL }, norm, { u, 0.0f } });
        verts.push_back({ { radius * c, radius * s,  halfL }, norm, { u, 1.0f } });
    }
    for (int i = 0; i < sectors; ++i) {
        unsigned int b = i * 2;
        idx.insert(idx.end(), { b, b + 1, b + 2, b + 1, b + 3, b + 2 });
    }
    return Mesh(verts, idx);
}

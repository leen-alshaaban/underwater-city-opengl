#include "HousesZone.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

using namespace glm;
using TextureUtils::texColor;

static const float PI_H = 3.14159265359f;

void HousesZone::init(GLuint defaultWhiteTex) {
    whiteTex   = defaultWhiteTex;
    boxMesh    = Mesh::createBox(1.0f, 1.0f, 1.0f);
    sphereMesh = Mesh::createSphere(1.0f, 24, 16, false);
    hemiMesh   = Mesh::createSphere(1.0f, 24, 16, true);
    cylMesh    = Mesh::createCylinder(1.0f, 1.0f, 1.0f, 20, true);
    coneMesh   = Mesh::createCylinder(1.0f, 0.05f, 1.0f, 14, true);

    pineappleTex = TextureUtils::loadTextureAsset("./textures/pineapple", whiteTex);
    rockTex      = TextureUtils::loadTextureAsset("./textures/rock", whiteTex);
    shellTex     = TextureUtils::loadTextureAsset("./textures/shell", whiteTex);
    woodTex      = TextureUtils::loadTextureAsset("./textures/wood", whiteTex);
    roadTex      = TextureUtils::loadTextureAsset("./textures/road", whiteTex);
}

void HousesZone::registerCollisions(CollisionManager& cm) {
    collisionRef = &cm;

    vec3 p = pineapplePos;
    cm.addBoxCenterSize(p + vec3( 0.0f, 3.0f, -4.3f), vec3(7.0f, 6.0f, 1.0f), "pineapple_back");
    cm.addBoxCenterSize(p + vec3(-4.2f, 3.0f,  0.0f), vec3(1.0f, 6.0f, 7.6f), "pineapple_left");
    cm.addBoxCenterSize(p + vec3( 4.2f, 3.0f,  0.0f), vec3(1.0f, 6.0f, 7.6f), "pineapple_right");
    cm.addBoxCenterSize(p + vec3(-2.7f, 3.0f,  4.1f), vec3(3.1f, 6.0f, 1.1f), "pineapple_front_l");
    cm.addBoxCenterSize(p + vec3( 2.7f, 3.0f,  4.1f), vec3(3.1f, 6.0f, 1.1f), "pineapple_front_r");
    cm.addBoxCenterSize(p + vec3( 0.0f, 1.8f,  4.35f), vec3(2.3f, 3.6f, 0.6f), "pineapple_door");

    cm.addBoxCenterSize(p + vec3(-2.5f, 0.8f, -1.2f), vec3(1.8f, 1.4f, 2.4f), "pineapple_bed");
    cm.addBoxCenterSize(p + vec3( 0.2f, 0.8f, -2.9f), vec3(2.8f, 1.5f, 1.2f), "pineapple_couch");
    cm.addBoxCenterSize(p + vec3( 2.6f, 0.9f, -1.0f), vec3(1.2f, 1.8f, 1.6f), "pineapple_tv");

    cm.addBoxCenterSize(rockPos + vec3(0.0f, 2.2f, 0.0f), vec3(7.4f, 4.4f, 7.2f), "rock_house");
    cm.addBoxCenterSize(shellPos + vec3(0.0f, 3.2f, 0.0f), vec3(6.8f, 6.4f, 6.8f), "shell_house");
}

void HousesZone::onKeyPress(int key) {
    if (key == GLFW_KEY_E) {
        doorOpen = !doorOpen;
        std::cout << "[HousesZone] Pineapple Door: " << (doorOpen ? "OPENING" : "CLOSING") << std::endl;
    }
    else if (key == GLFW_KEY_L) {
        lampOn = !lampOn;
        std::cout << "[HousesZone] Interior Lamp: " << (lampOn ? "ON" : "OFF") << std::endl;
    }
}

void HousesZone::update(float dt, float totalTime) {
    float targetAngle = doorOpen ? 95.0f : 0.0f;
    float speed = 130.0f;
    if (doorAngle < targetAngle) doorAngle = std::min(targetAngle, doorAngle + speed * dt);
    else if (doorAngle > targetAngle) doorAngle = std::max(targetAngle, doorAngle - speed * dt);

    if (collisionRef) {
        collisionRef->setTagActive("pineapple_door", doorAngle < 45.0f);
    }
    vaneAngle = totalTime * 55.0f;
}

void HousesZone::drawOpaque(Shader& shader) {
    drawPineappleHouse(shader);
    drawPineappleInterior(shader);
    drawRockHouse(shader);
    drawShellHouse(shader);
    drawNeighborhoodProps(shader);
}

void HousesZone::drawPineappleHouse(Shader& shader) {
    vec3 p = pineapplePos;
    vec4 bodyCol  = texColor(pineappleTex, vec4(0.95f, 0.62f, 0.14f, 1.0f), vec4(1.35f, 1.15f, 0.85f, 1.0f));
    vec4 bodyDark = texColor(pineappleTex, vec4(0.84f, 0.50f, 0.10f, 1.0f), vec4(1.18f, 1.00f, 0.75f, 1.0f));
    vec4 metalBlue(0.32f, 0.50f, 0.68f, 1.0f);
    vec4 leafGreen(0.18f, 0.62f, 0.24f, 1.0f);

    // أرضية داخلية خشبية
    mat4 m = translate(mat4(1.0f), p + vec3(0.0f, 0.08f, 0.0f));
    m = scale(m, vec3(4.35f, 0.16f, 4.35f));
    applyMaterial(shader, m, texColor(woodTex, vec4(0.55f, 0.44f, 0.30f, 1.0f), vec4(0.90f, 0.85f, 0.78f, 1.0f)), woodTex.id);
    cylMesh.draw();

    // جدران الأناناسة
    int segments = 12;
    float R = 4.35f;
    for (int i = 0; i < segments; ++i) {
        float theta = i * (2.0f * PI_H / segments);
        float rotY  = (PI_H * 0.5f) - theta;
        vec3 posLow(p.x + R * cos(theta), p.y, p.z + R * sin(theta));

        if (i == 3) {
            m = translate(mat4(1.0f), posLow + vec3(0.0f, 3.45f, 0.0f));
            m = rotate(m, rotY, vec3(0, 1, 0));
            m = scale(m, vec3(2.45f, 0.35f, 0.38f));
            applyMaterial(shader, m, bodyCol, pineappleTex.id);
            boxMesh.draw();
        }
        else if (i == 2 || i == 4) {
            m = translate(mat4(1.0f), posLow + vec3(0.0f, 0.7f, 0.0f));
            m = rotate(m, rotY, vec3(0, 1, 0));
            m = scale(m, vec3(2.45f, 1.4f, 0.36f));
            applyMaterial(shader, m, bodyCol, pineappleTex.id);
            boxMesh.draw();

            m = translate(mat4(1.0f), posLow + vec3(0.0f, 3.1f, 0.0f));
            m = rotate(m, rotY, vec3(0, 1, 0));
            m = scale(m, vec3(2.45f, 1.0f, 0.36f));
            applyMaterial(shader, m, bodyCol, pineappleTex.id);
            boxMesh.draw();

            for (float side : {-0.9f, 0.9f}) {
                m = translate(mat4(1.0f), posLow + vec3(0.0f, 2.0f, 0.0f));
                m = rotate(m, rotY, vec3(0, 1, 0));
                m = translate(m, vec3(side, 0.0f, 0.0f));
                m = scale(m, vec3(0.65f, 1.25f, 0.36f));
                applyMaterial(shader, m, bodyCol, pineappleTex.id);
                boxMesh.draw();
            }

            m = translate(mat4(1.0f), posLow + vec3(0.0f, 2.0f, 0.0f));
            m = rotate(m, rotY, vec3(0, 1, 0));
            m = translate(m, vec3(0.0f, -0.6f, 0.06f));
            m = scale(m, vec3(1.25f, 0.14f, 0.42f));
            applyMaterial(shader, m, metalBlue, whiteTex);
            boxMesh.draw();
        }
        else {
            m = translate(mat4(1.0f), posLow + vec3(0.0f, 1.8f, 0.0f));
            m = rotate(m, rotY, vec3(0, 1, 0));
            m = scale(m, vec3(2.45f, 3.6f, 0.36f));
            applyMaterial(shader, m, (i % 2 == 0) ? bodyCol : bodyDark, pineappleTex.id);
            boxMesh.draw();
        }

        float RTop = 3.92f;
        vec3 posUp(p.x + RTop * cos(theta), p.y + 4.95f, p.z + RTop * sin(theta));
        m = translate(mat4(1.0f), posUp);
        m = rotate(m, rotY, vec3(0, 1, 0));
        m = rotate(m, radians(-16.0f), vec3(1, 0, 0));
        m = scale(m, vec3(2.30f, 3.1f, 0.36f));
        applyMaterial(shader, m, (i % 2 == 1) ? bodyCol : bodyDark, pineappleTex.id);
        boxMesh.draw();
    }

    // قبة السطح
    m = translate(mat4(1.0f), p + vec3(0.0f, 6.2f, 0.0f));
    m = scale(m, vec3(3.65f, 2.2f, 3.65f));
    applyMaterial(shader, m, bodyCol, pineappleTex.id);
    hemiMesh.draw();

    // تاج الأوراق الخضراء
    for (int i = 0; i < 8; ++i) {
        float a = i * (2.0f * PI_H / 8.0f);
        m = translate(mat4(1.0f), p + vec3(0.0f, 8.2f, 0.0f));
        m = rotate(m, a, vec3(0, 1, 0));
        m = rotate(m, radians(42.0f), vec3(0, 0, 1));
        m = translate(m, vec3(0.0f, 1.5f, 0.0f));
        m = scale(m, vec3(0.55f, 3.0f, 0.22f));
        applyMaterial(shader, m, leafGreen, whiteTex);
        coneMesh.draw();
    }
    for (int i = 0; i < 5; ++i) {
        float a = i * (2.0f * PI_H / 5.0f) + 0.3f;
        m = translate(mat4(1.0f), p + vec3(0.0f, 8.3f, 0.0f));
        m = rotate(m, a, vec3(0, 1, 0));
        m = rotate(m, radians(16.0f), vec3(0, 0, 1));
        m = translate(m, vec3(0.0f, 1.8f, 0.0f));
        m = scale(m, vec3(0.45f, 3.6f, 0.22f));
        applyMaterial(shader, m, vec4(0.14f, 0.52f, 0.20f, 1.0f), whiteTex);
        coneMesh.draw();
    }

    // المدخنة
    m = translate(mat4(1.0f), p + vec3(4.5f, 5.2f, -0.5f));
    m = rotate(m, radians(90.0f), vec3(0, 0, 1));
    m = scale(m, vec3(0.32f, 1.4f, 0.32f));
    applyMaterial(shader, m, metalBlue, whiteTex);
    cylMesh.draw();

    m = translate(mat4(1.0f), p + vec3(5.15f, 6.2f, -0.5f));
    m = scale(m, vec3(0.35f, 2.2f, 0.35f));
    applyMaterial(shader, m, metalBlue, whiteTex);
    cylMesh.draw();

    // برواز الباب الأمامي
    m = translate(mat4(1.0f), p + vec3(-1.12f, 1.65f, 4.38f));
    m = scale(m, vec3(0.22f, 3.35f, 0.45f));
    applyMaterial(shader, m, metalBlue, whiteTex);
    boxMesh.draw();

    m = translate(mat4(1.0f), p + vec3(1.12f, 1.65f, 4.38f));
    m = scale(m, vec3(0.22f, 3.35f, 0.45f));
    applyMaterial(shader, m, metalBlue, whiteTex);
    boxMesh.draw();

    m = translate(mat4(1.0f), p + vec3(0.0f, 3.35f, 4.38f));
    m = scale(m, vec3(2.45f, 0.24f, 0.45f));
    applyMaterial(shader, m, metalBlue, whiteTex);
    boxMesh.draw();

    // الباب المتحرك
    mat4 doorPivot = translate(mat4(1.0f), p + vec3(-1.0f, 1.65f, 4.38f));
    doorPivot = rotate(doorPivot, radians(-doorAngle), vec3(0, 1, 0));
    doorPivot = translate(doorPivot, vec3(1.0f, 0.0f, 0.0f));

    MaterialProps metalMat;
    metalMat.specular = vec3(0.8f);
    metalMat.shininess = 64.0f;

    m = scale(doorPivot, vec3(2.0f, 3.25f, 0.16f));
    applyMaterial(shader, m, vec4(0.38f, 0.58f, 0.78f, 1.0f), whiteTex, metalMat);
    boxMesh.draw();

    m = translate(doorPivot, vec3(0.7f, 0.0f, 0.14f));
    m = scale(m, vec3(0.14f, 0.14f, 0.14f));
    applyMaterial(shader, m, vec4(0.95f, 0.82f, 0.22f, 1.0f), whiteTex, metalMat);
    sphereMesh.draw();
}

void HousesZone::drawPineappleInterior(Shader& shader) {
    vec3 p = pineapplePos;
    vec4 woodTint = texColor(woodTex, vec4(0.48f, 0.30f, 0.16f, 1.0f), vec4(0.92f, 0.86f, 0.80f, 1.0f));

    // سجادة
    mat4 m = translate(mat4(1.0f), p + vec3(0.0f, 0.17f, 0.4f));
    m = scale(m, vec3(1.8f, 0.04f, 1.8f));
    applyMaterial(shader, m, vec4(0.85f, 0.28f, 0.35f, 1.0f), whiteTex);
    cylMesh.draw();

    // السرير
    vec3 bedP = p + vec3(-2.5f, 0.16f, -1.1f);
    m = translate(mat4(1.0f), bedP + vec3(0.0f, 0.35f, 0.0f));
    m = scale(m, vec3(1.6f, 0.45f, 2.3f));
    applyMaterial(shader, m, woodTint, woodTex.id);
    boxMesh.draw();

    m = translate(mat4(1.0f), bedP + vec3(0.0f, 0.68f, 0.0f));
    m = scale(m, vec3(1.48f, 0.25f, 2.15f));
    applyMaterial(shader, m, vec4(0.95f, 0.95f, 0.92f, 1.0f), whiteTex);
    boxMesh.draw();

    m = translate(mat4(1.0f), bedP + vec3(0.0f, 0.72f, 0.35f));
    m = scale(m, vec3(1.52f, 0.22f, 1.35f));
    applyMaterial(shader, m, vec4(0.22f, 0.56f, 0.86f, 1.0f), whiteTex);
    boxMesh.draw();

    m = translate(mat4(1.0f), bedP + vec3(0.0f, 0.88f, -0.7f));
    m = scale(m, vec3(1.0f, 0.22f, 0.55f));
    applyMaterial(shader, m, vec4(0.98f, 0.88f, 0.45f, 1.0f), whiteTex);
    boxMesh.draw();

    // الكنبة
    vec3 couchP = p + vec3(0.2f, 0.16f, -2.9f);
    m = translate(mat4(1.0f), couchP + vec3(0.0f, 0.42f, 0.0f));
    m = scale(m, vec3(2.6f, 0.55f, 1.05f));
    applyMaterial(shader, m, vec4(0.86f, 0.25f, 0.28f, 1.0f), whiteTex);
    boxMesh.draw();

    m = translate(mat4(1.0f), couchP + vec3(0.0f, 0.98f, -0.42f));
    m = scale(m, vec3(2.6f, 0.85f, 0.28f));
    applyMaterial(shader, m, vec4(0.78f, 0.20f, 0.24f, 1.0f), whiteTex);
    boxMesh.draw();

    for (float sx : {-1.25f, 1.25f}) {
        m = translate(mat4(1.0f), couchP + vec3(sx, 0.65f, 0.0f));
        m = scale(m, vec3(0.26f, 0.65f, 1.05f));
        applyMaterial(shader, m, vec4(0.78f, 0.20f, 0.24f, 1.0f), whiteTex);
        boxMesh.draw();
    }

    // طاولة القهوة الخشبية
    m = translate(mat4(1.0f), p + vec3(0.2f, 0.68f, -1.4f));
    m = scale(m, vec3(1.5f, 0.12f, 0.8f));
    applyMaterial(shader, m, woodTint, woodTex.id);
    boxMesh.draw();
    for (float lx : {-0.6f, 0.6f}) {
        for (float lz : {-0.28f, 0.28f}) {
            m = translate(mat4(1.0f), p + vec3(0.2f + lx, 0.40f, -1.4f + lz));
            m = scale(m, vec3(0.1f, 0.52f, 0.1f));
            applyMaterial(shader, m, woodTint, woodTex.id);
            boxMesh.draw();
        }
    }

    // طاولة وتلفاز
    vec3 tvP = p + vec3(2.6f, 0.16f, -1.0f);
    m = translate(mat4(1.0f), tvP + vec3(0.0f, 0.45f, 0.0f));
    m = scale(m, vec3(0.95f, 0.85f, 1.4f));
    applyMaterial(shader, m, woodTint, woodTex.id);
    boxMesh.draw();

    m = translate(mat4(1.0f), tvP + vec3(0.0f, 1.25f, 0.0f));
    m = scale(m, vec3(0.75f, 0.78f, 1.05f));
    applyMaterial(shader, m, vec4(0.25f, 0.28f, 0.32f, 1.0f), whiteTex);
    boxMesh.draw();

    m = translate(mat4(1.0f), tvP + vec3(-0.39f, 1.25f, 0.0f));
    m = scale(m, vec3(0.04f, 0.56f, 0.82f));
    applyMaterial(shader, m, vec4(0.35f, 0.75f, 0.85f, 1.0f), whiteTex);
    boxMesh.draw();

    // المصباح الأرضي
    vec3 lampP = p + vec3(2.4f, 0.16f, 1.5f);
    m = translate(mat4(1.0f), lampP + vec3(0.0f, 1.1f, 0.0f));
    m = scale(m, vec3(0.08f, 2.2f, 0.08f));
    applyMaterial(shader, m, vec4(0.75f, 0.65f, 0.25f, 1.0f), whiteTex);
    cylMesh.draw();

    m = translate(mat4(1.0f), lampP + vec3(0.0f, 2.35f, 0.0f));
    m = scale(m, vec3(0.48f, 0.55f, 0.48f));
    vec4 shadeCol = lampOn ? vec4(1.0f, 0.95f, 0.60f, 1.0f) : vec4(0.45f, 0.42f, 0.35f, 1.0f);
    MaterialProps lampMat;
    lampMat.ambient = lampOn ? vec3(1.0f) : vec3(0.3f);
    applyMaterial(shader, m, shadeCol, whiteTex, lampMat);
    coneMesh.draw();

    // اللوحة البحرية
    m = translate(mat4(1.0f), p + vec3(0.2f, 2.4f, -3.95f));
    m = scale(m, vec3(1.8f, 1.2f, 0.08f));
    applyMaterial(shader, m, woodTint, woodTex.id);
    boxMesh.draw();

    m = translate(mat4(1.0f), p + vec3(0.2f, 2.4f, -3.90f));
    m = scale(m, vec3(1.55f, 0.95f, 0.08f));
    applyMaterial(shader, m, vec4(0.18f, 0.68f, 0.85f, 1.0f), whiteTex);
    boxMesh.draw();
}

void HousesZone::drawRockHouse(Shader& shader) {
    vec3 r = rockPos;

    mat4 m = translate(mat4(1.0f), r);
    m = scale(m, vec3(3.9f, 3.2f, 3.8f));
    applyMaterial(shader, m, texColor(rockTex, vec4(0.38f, 0.29f, 0.25f, 1.0f), vec4(0.95f, 0.92f, 0.90f, 1.0f)), rockTex.id);
    hemiMesh.draw();

    m = translate(mat4(1.0f), r + vec3(0.0f, 1.05f, 3.55f));
    m = scale(m, vec3(1.35f, 2.1f, 0.3f));
    applyMaterial(shader, m, texColor(woodTex, vec4(0.50f, 0.32f, 0.18f, 1.0f), vec4(0.88f, 0.82f, 0.75f, 1.0f)), woodTex.id);
    boxMesh.draw();

    m = translate(mat4(1.0f), r + vec3(0.0f, 3.8f, 0.0f));
    m = scale(m, vec3(0.10f, 1.5f, 0.10f));
    applyMaterial(shader, m, vec4(0.92f, 0.78f, 0.22f, 1.0f), whiteTex);
    cylMesh.draw();

    mat4 vane = translate(mat4(1.0f), r + vec3(0.0f, 4.45f, 0.0f));
    vane = rotate(vane, radians(vaneAngle), vec3(0, 1, 0));

    m = scale(vane, vec3(1.6f, 0.10f, 0.10f));
    applyMaterial(shader, m, vec4(0.95f, 0.82f, 0.25f, 1.0f), whiteTex);
    boxMesh.draw();

    m = translate(vane, vec3(0.85f, 0.0f, 0.0f));
    m = rotate(m, radians(-90.0f), vec3(0, 0, 1));
    m = scale(m, vec3(0.22f, 0.45f, 0.22f));
    applyMaterial(shader, m, vec4(0.95f, 0.45f, 0.20f, 1.0f), whiteTex);
    coneMesh.draw();
}

void HousesZone::drawShellHouse(Shader& shader) {
    vec3 s = shellPos;
    vec4 shellMain   = texColor(shellTex, vec4(0.92f, 0.76f, 0.68f, 1.0f), vec4(1.0f, 0.96f, 0.94f, 1.0f));
    vec4 shellAccent = texColor(shellTex, vec4(0.85f, 0.62f, 0.56f, 1.0f), vec4(0.92f, 0.86f, 0.84f, 1.0f));

    float heights[4] = { 1.4f, 3.2f, 4.7f, 5.9f };
    float radii[4]   = { 3.3f, 2.5f, 1.75f, 1.0f };
    float offsets[4] = { 0.0f, 0.25f, -0.2f, 0.15f };

    for (int i = 0; i < 4; ++i) {
        mat4 m = translate(mat4(1.0f), s + vec3(offsets[i], heights[i], 0.0f));
        m = scale(m, vec3(radii[i], radii[i] * 0.78f, radii[i]));
        applyMaterial(shader, m, (i % 2 == 0) ? shellMain : shellAccent, shellTex.id);
        sphereMesh.draw();
    }

    mat4 m = translate(mat4(1.0f), s + vec3(0.15f, 7.1f, 0.0f));
    m = scale(m, vec3(0.7f, 1.8f, 0.7f));
    applyMaterial(shader, m, shellMain, shellTex.id);
    coneMesh.draw();

    m = translate(mat4(1.0f), s + vec3(0.0f, 1.15f, 3.05f));
    m = scale(m, vec3(1.45f, 2.3f, 0.35f));
    applyMaterial(shader, m, texColor(woodTex, vec4(0.46f, 0.28f, 0.18f, 1.0f), vec4(0.85f, 0.78f, 0.72f, 1.0f)), woodTex.id);
    boxMesh.draw();
}

void HousesZone::drawNeighborhoodProps(Shader& shader) {
    vec3 houseCenters[3] = { pineapplePos, rockPos, shellPos };
    vec4 stoneCol = texColor(roadTex, vec4(0.62f, 0.60f, 0.56f, 1.0f), vec4(0.95f, 0.95f, 0.92f, 1.0f));

    for (int h = 0; h < 3; ++h) {
        for (int step = 0; step < 5; ++step) {
            float zPos = -3.4f - step * 1.15f;
            mat4 m = translate(mat4(1.0f), vec3(houseCenters[h].x, 0.06f, zPos));
            m = scale(m, vec3(1.4f, 0.10f, 0.75f));
            applyMaterial(shader, m, stoneCol, roadTex.id);
            cylMesh.draw();
        }

        vec3 mb = vec3(houseCenters[h].x + 2.6f, 0.0f, -4.5f);
        mat4 m = translate(mat4(1.0f), mb + vec3(0.0f, 0.75f, 0.0f));
        m = scale(m, vec3(0.12f, 1.5f, 0.12f));
        applyMaterial(shader, m, texColor(woodTex, vec4(0.45f, 0.30f, 0.18f, 1.0f)), woodTex.id);
        boxMesh.draw();

        m = translate(mat4(1.0f), mb + vec3(0.0f, 1.55f, 0.0f));
        m = scale(m, vec3(0.55f, 0.38f, 0.75f));
        applyMaterial(shader, m, vec4(0.20f, 0.45f, 0.75f, 1.0f), whiteTex);
        boxMesh.draw();
    }

    vec3 lampPost(-25.0f, 0.0f, -3.2f);
    mat4 m = translate(mat4(1.0f), lampPost + vec3(0.0f, 3.6f, 0.0f));
    m = scale(m, vec3(0.16f, 7.2f, 0.16f));
    applyMaterial(shader, m, vec4(0.25f, 0.30f, 0.35f, 1.0f), whiteTex);
    cylMesh.draw();

    MaterialProps glowMat;
    glowMat.ambient = vec3(1.0f);
    m = translate(mat4(1.0f), lampPost + vec3(0.0f, 7.4f, 0.0f));
    m = scale(m, vec3(0.48f, 0.48f, 0.48f));
    applyMaterial(shader, m, vec4(1.0f, 0.94f, 0.65f, 1.0f), whiteTex, glowMat);
    sphereMesh.draw();
}

void HousesZone::drawTransparent(Shader& shader) {
    MaterialProps glassMat;
    glassMat.specular  = vec3(0.95f);
    glassMat.shininess = 96.0f;
    vec4 glassColor(0.55f, 0.88f, 0.98f, 0.38f);

    int segments = 12;
    float R = 4.35f;
    for (int i : { 2, 4 }) {
        float theta = i * (2.0f * PI_H / segments);
        float rotY  = (PI_H * 0.5f) - theta;
        vec3 pos(pineapplePos.x + R * cos(theta), pineapplePos.y + 2.0f, pineapplePos.z + R * sin(theta));

        mat4 m = translate(mat4(1.0f), pos);
        m = rotate(m, rotY, vec3(0, 1, 0));
        m = scale(m, vec3(1.18f, 1.18f, 0.08f));
        applyMaterial(shader, m, glassColor, whiteTex, glassMat);
        boxMesh.draw();
    }

    for (float sx : {-1.1f, 1.1f}) {
        mat4 m = translate(mat4(1.0f), shellPos + vec3(sx, 3.1f, 2.35f));
        m = scale(m, vec3(0.52f, 0.52f, 0.12f));
        applyMaterial(shader, m, glassColor, whiteTex, glassMat);
        sphereMesh.draw();
    }
}

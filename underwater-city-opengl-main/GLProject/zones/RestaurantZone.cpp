#include "RestaurantZone.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

using namespace glm;
using TextureUtils::texColor;

void RestaurantZone::init(GLuint defaultWhiteTex) {
    whiteTex    = defaultWhiteTex;
    boxMesh     = Mesh::createBox(1.0f, 1.0f, 1.0f, 1.0f);
    floorMesh   = Mesh::createBox(1.0f, 1.0f, 1.0f, 4.0f);
    plazaMesh   = Mesh::createBox(1.0f, 1.0f, 1.0f, 5.0f);
    sphereMesh  = Mesh::createSphere(1.0f, 20, 14, false);
    hemiMesh    = Mesh::createSphere(1.0f, 20, 14, true);
    cylMesh     = Mesh::createCylinder(1.0f, 1.0f, 1.0f, 20, true);
    coneMesh    = Mesh::createCylinder(1.0f, 0.05f, 1.0f, 16, true);
    halfCylMesh = Mesh::createHalfCylinder(1.0f, 1.0f, 24);

    woodTex = TextureUtils::loadTextureAsset("./textures/wood", whiteTex);
    tileTex = TextureUtils::loadTextureAsset("./textures/tile", whiteTex);
}

void RestaurantZone::registerCollisions(CollisionManager& cm) {
    collisionRef = &cm;
    vec3 r = restPos;

    cm.addBoxCenterSize(r + vec3( 0.0f, 2.5f, -5.0f), vec3(12.4f, 5.0f, 0.6f), "rest_back");
    cm.addBoxCenterSize(r + vec3(-6.0f, 2.5f,  0.0f), vec3( 0.6f, 5.0f, 10.4f), "rest_left");
    cm.addBoxCenterSize(r + vec3( 6.0f, 2.5f,  0.0f), vec3( 0.6f, 5.0f, 10.4f), "rest_right");
    cm.addBoxCenterSize(r + vec3(-3.7f, 2.5f,  5.0f), vec3( 4.8f, 5.0f, 0.6f), "rest_front_l");
    cm.addBoxCenterSize(r + vec3( 3.7f, 2.5f,  5.0f), vec3( 4.8f, 5.0f, 0.6f), "rest_front_r");
    cm.addBoxCenterSize(r + vec3( 0.0f, 1.6f,  5.0f), vec3( 2.7f, 3.2f, 0.5f), "restaurant_door");

    cm.addBoxCenterSize(r + vec3(-1.8f, 2.2f, -2.0f), vec3(8.2f, 4.4f, 0.45f), "rest_kitchen_wall");
    cm.addBoxCenterSize(r + vec3(-3.4f, 0.9f, -0.3f), vec3(2.0f, 1.8f, 2.6f), "rest_cashier");
    cm.addBoxCenterSize(r + vec3(-1.5f, 0.9f, -4.2f), vec3(7.5f, 1.8f, 1.2f), "rest_kitchen_counters");

    cm.addBoxCenterSize(r + vec3(0.8f, 0.7f, 2.0f), vec3(1.5f, 1.4f, 1.5f), "rest_table1");
    cm.addBoxCenterSize(r + vec3(3.6f, 0.7f, 2.0f), vec3(1.5f, 1.4f, 1.5f), "rest_table2");
    cm.addBoxCenterSize(r + vec3(2.2f, 0.7f, -0.3f), vec3(1.5f, 1.4f, 1.5f), "rest_table3");

    cm.addBoxCenterSize(r + vec3(-4.2f, 0.7f, 7.6f), vec3(1.5f, 1.4f, 1.5f), "rest_out_table1");
    cm.addBoxCenterSize(r + vec3( 4.2f, 0.7f, 7.6f), vec3(1.5f, 1.4f, 1.5f), "rest_out_table2");
}

void RestaurantZone::onKeyPress(int key) {
    if (key == GLFW_KEY_R) {
        doorsOpen = !doorsOpen;
        std::cout << "[RestaurantZone] Doors: " << (doorsOpen ? "OPENING" : "CLOSING") << std::endl;
    }
    else if (key == GLFW_KEY_T) {
        curtainsOpen = !curtainsOpen;
        std::cout << "[RestaurantZone] Curtains: " << (curtainsOpen ? "OPENING" : "CLOSING") << std::endl;
    }
    else if (key == GLFW_KEY_K) {
        lampOn = !lampOn;
        std::cout << "[RestaurantZone] Interior Lamp: " << (lampOn ? "ON" : "OFF") << std::endl;
    }
}

void RestaurantZone::update(float dt, float totalTime) {
    float targetDoor = doorsOpen ? 95.0f : 0.0f;
    float doorSpeed = 140.0f;
    if (doorAngle < targetDoor) doorAngle = std::min(targetDoor, doorAngle + doorSpeed * dt);
    else if (doorAngle > targetDoor) doorAngle = std::max(targetDoor, doorAngle - doorSpeed * dt);

    if (collisionRef) {
        collisionRef->setTagActive("restaurant_door", doorAngle < 45.0f);
    }

    float targetCurtain = curtainsOpen ? 1.0f : 0.0f;
    float curtainSpeed = 1.6f;
    if (curtainFactor < targetCurtain) curtainFactor = std::min(targetCurtain, curtainFactor + curtainSpeed * dt);
    else if (curtainFactor > targetCurtain) curtainFactor = std::max(targetCurtain, curtainFactor - curtainSpeed * dt);

    flagWaveTime = totalTime;
}

void RestaurantZone::drawOpaque(Shader& shader) {
    mat4 identity(1.0f);
    drawBuildingShell(shader, identity, false);
    drawDoorsFrame(shader, identity);
    drawCurtains(shader, identity);
    drawInterior(shader, identity);
    drawExteriorPlaza(shader);
}

void RestaurantZone::drawBuildingShell(Shader& shader, const mat4& parent, bool isReflection) {
    vec3 r = restPos;
    vec4 woodMain  = texColor(woodTex, vec4(0.56f, 0.36f, 0.19f, 1.0f), vec4(0.95f, 0.88f, 0.80f, 1.0f));
    vec4 woodDark  = texColor(woodTex, vec4(0.40f, 0.24f, 0.12f, 1.0f), vec4(0.68f, 0.58f, 0.48f, 1.0f));
    vec4 woodRib   = texColor(woodTex, vec4(0.30f, 0.18f, 0.09f, 1.0f), vec4(0.50f, 0.42f, 0.35f, 1.0f));
    vec4 woodFloor = texColor(woodTex, vec4(0.66f, 0.50f, 0.32f, 1.0f), vec4(1.0f, 0.96f, 0.90f, 1.0f));
    vec4 goldFrame(0.86f, 0.70f, 0.22f, 1.0f);

    // أرضية المطعم الداخلية
    mat4 m = parent * translate(mat4(1.0f), r + vec3(0.0f, 0.10f, 0.0f));
    m = scale(m, vec3(12.1f, 0.20f, 10.1f));
    applyMaterial(shader, m, woodFloor, woodTex.id);
    floorMesh.draw();

    // الجدار الخلفي
    m = parent * translate(mat4(1.0f), r + vec3(0.0f, 2.2f, -5.0f));
    m = scale(m, vec3(12.2f, 4.4f, 0.35f));
    applyMaterial(shader, m, woodMain, woodTex.id);
    boxMesh.draw();

    // الجدار اليساري حول النافذة
    m = parent * translate(mat4(1.0f), r + vec3(-6.0f, 0.5f, 0.0f));
    m = scale(m, vec3(0.35f, 1.0f, 10.0f));
    applyMaterial(shader, m, woodMain, woodTex.id);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), r + vec3(-6.0f, 4.0f, 0.0f));
    m = scale(m, vec3(0.35f, 0.8f, 10.0f));
    applyMaterial(shader, m, woodMain, woodTex.id);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), r + vec3(-6.0f, 2.3f, -3.5f));
    m = scale(m, vec3(0.35f, 2.6f, 3.0f));
    applyMaterial(shader, m, woodMain, woodTex.id);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), r + vec3(-6.0f, 2.3f, 3.8f));
    m = scale(m, vec3(0.35f, 2.6f, 2.4f));
    applyMaterial(shader, m, woodMain, woodTex.id);
    boxMesh.draw();

    // الجدار اليميني حول المرآة
    if (!isReflection) {
        m = parent * translate(mat4(1.0f), r + vec3(6.0f, 2.2f, -3.25f));
        m = scale(m, vec3(0.35f, 4.4f, 3.5f));
        applyMaterial(shader, m, woodMain, woodTex.id);
        boxMesh.draw();

        m = parent * translate(mat4(1.0f), r + vec3(6.0f, 2.2f, 4.25f));
        m = scale(m, vec3(0.35f, 4.4f, 1.5f));
        applyMaterial(shader, m, woodMain, woodTex.id);
        boxMesh.draw();

        m = parent * translate(mat4(1.0f), r + vec3(6.0f, 0.4f, 1.0f));
        m = scale(m, vec3(0.35f, 0.8f, 5.0f));
        applyMaterial(shader, m, woodMain, woodTex.id);
        boxMesh.draw();

        m = parent * translate(mat4(1.0f), r + vec3(6.0f, 4.0f, 1.0f));
        m = scale(m, vec3(0.35f, 0.8f, 5.0f));
        applyMaterial(shader, m, woodMain, woodTex.id);
        boxMesh.draw();

        MaterialProps goldMat;
        goldMat.specular = vec3(0.95f);
        goldMat.shininess = 96.0f;

        for (float fy : { 0.8f, 3.6f }) {
            m = parent * translate(mat4(1.0f), r + vec3(5.85f, fy, 1.0f));
            m = scale(m, vec3(0.22f, 0.16f, 5.16f));
            applyMaterial(shader, m, goldFrame, whiteTex, goldMat);
            boxMesh.draw();
        }
        for (float fz : { -1.5f, 3.5f }) {
            m = parent * translate(mat4(1.0f), r + vec3(5.85f, 2.2f, fz));
            m = scale(m, vec3(0.22f, 2.96f, 0.16f));
            applyMaterial(shader, m, goldFrame, whiteTex, goldMat);
            boxMesh.draw();
        }
    }

    // الجدار الأمامي
    for (float sx : { -3.65f, 3.65f }) {
        m = parent * translate(mat4(1.0f), r + vec3(sx, 0.5f, 5.0f));
        m = scale(m, vec3(4.7f, 1.0f, 0.35f));
        applyMaterial(shader, m, woodMain, woodTex.id);
        boxMesh.draw();

        m = parent * translate(mat4(1.0f), r + vec3(sx, 3.95f, 5.0f));
        m = scale(m, vec3(4.7f, 0.9f, 0.35f));
        applyMaterial(shader, m, woodMain, woodTex.id);
        boxMesh.draw();
    }
    m = parent * translate(mat4(1.0f), r + vec3(0.0f, 3.8f, 5.0f));
    m = scale(m, vec3(2.8f, 1.2f, 0.35f));
    applyMaterial(shader, m, woodMain, woodTex.id);
    boxMesh.draw();

    for (float px : { -5.8f, -1.55f, 1.55f, 5.8f }) {
        m = parent * translate(mat4(1.0f), r + vec3(px, 2.2f, 5.0f));
        m = scale(m, vec3(0.45f, 4.4f, 0.45f));
        applyMaterial(shader, m, woodDark, woodTex.id);
        boxMesh.draw();
    }

    for (float wx : { -3.65f, 3.65f }) {
        m = parent * translate(mat4(1.0f), r + vec3(wx, 2.25f, 5.0f));
        m = scale(m, vec3(0.10f, 2.5f, 0.16f));
        applyMaterial(shader, m, woodDark, woodTex.id);
        boxMesh.draw();

        m = parent * translate(mat4(1.0f), r + vec3(wx, 2.25f, 5.0f));
        m = scale(m, vec3(3.8f, 0.10f, 0.16f));
        applyMaterial(shader, m, woodDark, woodTex.id);
        boxMesh.draw();
    }

    // سقف نص أسطوانة
    m = parent * translate(mat4(1.0f), r + vec3(0.0f, 4.35f, 0.0f));
    m = rotate(m, radians(90.0f), vec3(0, 1, 0));
    m = scale(m, vec3(5.2f, 2.9f, 12.5f));
    applyMaterial(shader, m, woodDark, woodTex.id);
    halfCylMesh.draw();

    for (float rx : { -5.9f, -3.0f, 0.0f, 3.0f, 5.9f }) {
        m = parent * translate(mat4(1.0f), r + vec3(rx, 4.35f, 0.0f));
        m = rotate(m, radians(90.0f), vec3(0, 1, 0));
        m = scale(m, vec3(5.32f, 3.02f, 0.25f));
        applyMaterial(shader, m, woodRib, woodTex.id);
        halfCylMesh.draw();
    }

    for (float gx : { -6.0f, 6.0f }) {
        if (isReflection && gx > 0.0f) continue;
        m = parent * translate(mat4(1.0f), r + vec3(gx, 4.35f, 0.0f));
        m = scale(m, vec3(0.22f, 2.85f, 5.15f));
        applyMaterial(shader, m, woodMain, woodTex.id);
        hemiMesh.draw();
    }
}

void RestaurantZone::drawDoorsFrame(Shader& shader, const mat4& parent) {
    vec3 r = restPos;
    vec4 frameCol = texColor(woodTex, vec4(0.36f, 0.22f, 0.11f, 1.0f), vec4(0.62f, 0.52f, 0.44f, 1.0f));
    vec4 handleCol(0.95f, 0.80f, 0.22f, 1.0f);

    mat4 leftPivot = parent * translate(mat4(1.0f), r + vec3(-1.32f, 1.6f, 5.0f));
    leftPivot = rotate(leftPivot, radians(-doorAngle), vec3(0, 1, 0));
    leftPivot = translate(leftPivot, vec3(0.64f, 0.0f, 0.0f));

    applyMaterial(shader, scale(translate(leftPivot, vec3(0,  1.48f, 0)), vec3(1.28f, 0.16f, 0.14f)), frameCol, woodTex.id);
    boxMesh.draw();
    applyMaterial(shader, scale(translate(leftPivot, vec3(0, -1.48f, 0)), vec3(1.28f, 0.16f, 0.14f)), frameCol, woodTex.id);
    boxMesh.draw();
    applyMaterial(shader, scale(translate(leftPivot, vec3(-0.56f, 0, 0)), vec3(0.16f, 3.12f, 0.14f)), frameCol, woodTex.id);
    boxMesh.draw();
    applyMaterial(shader, scale(translate(leftPivot, vec3( 0.56f, 0, 0)), vec3(0.16f, 3.12f, 0.14f)), frameCol, woodTex.id);
    boxMesh.draw();
    applyMaterial(shader, scale(translate(leftPivot, vec3(0.45f, 0.0f, 0.14f)), vec3(0.08f, 0.45f, 0.08f)), handleCol, whiteTex);
    boxMesh.draw();

    mat4 rightPivot = parent * translate(mat4(1.0f), r + vec3(1.32f, 1.6f, 5.0f));
    rightPivot = rotate(rightPivot, radians(doorAngle), vec3(0, 1, 0));
    rightPivot = translate(rightPivot, vec3(-0.64f, 0.0f, 0.0f));

    applyMaterial(shader, scale(translate(rightPivot, vec3(0,  1.48f, 0)), vec3(1.28f, 0.16f, 0.14f)), frameCol, woodTex.id);
    boxMesh.draw();
    applyMaterial(shader, scale(translate(rightPivot, vec3(0, -1.48f, 0)), vec3(1.28f, 0.16f, 0.14f)), frameCol, woodTex.id);
    boxMesh.draw();
    applyMaterial(shader, scale(translate(rightPivot, vec3(-0.56f, 0, 0)), vec3(0.16f, 3.12f, 0.14f)), frameCol, woodTex.id);
    boxMesh.draw();
    applyMaterial(shader, scale(translate(rightPivot, vec3( 0.56f, 0, 0)), vec3(0.16f, 3.12f, 0.14f)), frameCol, woodTex.id);
    boxMesh.draw();
    applyMaterial(shader, scale(translate(rightPivot, vec3(-0.45f, 0.0f, 0.14f)), vec3(0.08f, 0.45f, 0.08f)), handleCol, whiteTex);
    boxMesh.draw();
}

void RestaurantZone::drawCurtains(Shader& shader, const mat4& parent) {
    vec3 r = restPos;
    vec4 curtainRed(0.78f, 0.16f, 0.22f, 1.0f);
    vec4 rodCol(0.75f, 0.65f, 0.25f, 1.0f);

    float halfWidth = mix(1.85f, 0.45f, curtainFactor);
    float sideOffset = mix(0.95f, 1.65f, curtainFactor);

    for (float wx : { -3.65f, 3.65f }) {
        mat4 m = parent * translate(mat4(1.0f), r + vec3(wx, 3.55f, 4.72f));
        m = rotate(m, radians(90.0f), vec3(0, 0, 1));
        m = scale(m, vec3(0.05f, 4.0f, 0.05f));
        applyMaterial(shader, m, rodCol, whiteTex);
        cylMesh.draw();

        for (float dir : { -1.0f, 1.0f }) {
            m = parent * translate(mat4(1.0f), r + vec3(wx + dir * sideOffset, 2.25f, 4.72f));
            m = scale(m, vec3(halfWidth, 2.55f, 0.10f));
            applyMaterial(shader, m, curtainRed, whiteTex);
            boxMesh.draw();
        }
    }
}

void RestaurantZone::drawTableSet(Shader& shader, const mat4& parent, const vec3& localPos, bool withUmbrella) {
    vec3 p = restPos + localPos;
    vec4 barrelWood = texColor(woodTex, vec4(0.48f, 0.30f, 0.15f, 1.0f), vec4(0.80f, 0.72f, 0.65f, 1.0f));
    vec4 tableTop   = texColor(woodTex, vec4(0.62f, 0.42f, 0.22f, 1.0f), vec4(1.0f, 0.94f, 0.86f, 1.0f));

    mat4 m = parent * translate(mat4(1.0f), p + vec3(0.0f, 0.48f, 0.0f));
    m = scale(m, vec3(0.32f, 0.78f, 0.32f));
    applyMaterial(shader, m, barrelWood, woodTex.id);
    cylMesh.draw();

    MaterialProps polishedWood;
    polishedWood.specular = vec3(0.55f);
    polishedWood.shininess = 48.0f;

    m = parent * translate(mat4(1.0f), p + vec3(0.0f, 0.90f, 0.0f));
    m = scale(m, vec3(0.78f, 0.10f, 0.78f));
    applyMaterial(shader, m, tableTop, woodTex.id, polishedWood);
    cylMesh.draw();

    for (float sx : { -0.95f, 0.95f }) {
        m = parent * translate(mat4(1.0f), p + vec3(sx, 0.36f, 0.0f));
        m = scale(m, vec3(0.28f, 0.56f, 0.28f));
        applyMaterial(shader, m, barrelWood, woodTex.id);
        cylMesh.draw();
    }

    // صحن وسلطع برغر
    m = parent * translate(mat4(1.0f), p + vec3(0.22f, 0.98f, 0.1f));
    m = scale(m, vec3(0.24f, 0.04f, 0.24f));
    applyMaterial(shader, m, vec4(0.95f, 0.95f, 0.95f, 1.0f), whiteTex);
    cylMesh.draw();

    m = parent * translate(mat4(1.0f), p + vec3(0.22f, 1.03f, 0.1f));
    m = scale(m, vec3(0.14f, 0.05f, 0.14f));
    applyMaterial(shader, m, vec4(0.42f, 0.20f, 0.10f, 1.0f), whiteTex);
    cylMesh.draw();

    m = parent * translate(mat4(1.0f), p + vec3(0.22f, 1.08f, 0.1f));
    m = scale(m, vec3(0.15f, 0.09f, 0.15f));
    applyMaterial(shader, m, vec4(0.88f, 0.65f, 0.30f, 1.0f), whiteTex);
    hemiMesh.draw();

    if (withUmbrella) {
        m = parent * translate(mat4(1.0f), p + vec3(0.0f, 1.65f, 0.0f));
        m = scale(m, vec3(0.06f, 2.3f, 0.06f));
        applyMaterial(shader, m, vec4(0.85f, 0.85f, 0.85f, 1.0f), whiteTex);
        cylMesh.draw();

        m = parent * translate(mat4(1.0f), p + vec3(0.0f, 2.85f, 0.0f));
        m = scale(m, vec3(1.55f, 0.55f, 1.55f));
        applyMaterial(shader, m, vec4(0.92f, 0.25f, 0.25f, 1.0f), whiteTex);
        coneMesh.draw();
    }
}

void RestaurantZone::drawInterior(Shader& shader, const mat4& parent) {
    vec3 r = restPos;
    vec4 woodWall = texColor(woodTex, vec4(0.50f, 0.33f, 0.18f, 1.0f), vec4(0.88f, 0.80f, 0.72f, 1.0f));

    drawTableSet(shader, parent, vec3(0.8f, 0.0f, 2.0f), false);
    drawTableSet(shader, parent, vec3(3.6f, 0.0f, 2.0f), false);
    drawTableSet(shader, parent, vec3(2.2f, 0.0f, -0.3f), false);

    // الكاشير (القارب)
    vec3 boatP = r + vec3(-3.4f, 0.20f, -0.3f);
    mat4 m = parent * translate(mat4(1.0f), boatP + vec3(0.0f, 0.55f, 0.0f));
    m = scale(m, vec3(1.7f, 1.1f, 2.3f));
    applyMaterial(shader, m, woodWall, woodTex.id);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), boatP + vec3(0.0f, 0.55f, 1.55f));
    m = rotate(m, radians(90.0f), vec3(1, 0, 0));
    m = scale(m, vec3(0.85f, 0.95f, 0.60f));
    applyMaterial(shader, m, texColor(woodTex, vec4(0.45f, 0.27f, 0.13f, 1.0f), vec4(0.75f, 0.66f, 0.58f, 1.0f)), woodTex.id);
    coneMesh.draw();

    MaterialProps metalMat;
    metalMat.specular = vec3(0.9f);
    metalMat.shininess = 80.0f;

    m = parent * translate(mat4(1.0f), boatP + vec3(0.2f, 1.32f, 0.1f));
    m = scale(m, vec3(0.65f, 0.45f, 0.55f));
    applyMaterial(shader, m, vec4(0.75f, 0.78f, 0.80f, 1.0f), whiteTex, metalMat);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), r + vec3(-3.0f, 3.2f, -1.8f));
    m = scale(m, vec3(2.8f, 1.2f, 0.12f));
    applyMaterial(shader, m, vec4(0.18f, 0.32f, 0.22f, 1.0f), whiteTex);
    boxMesh.draw();

    // حاجز المطبخ
    m = parent * translate(mat4(1.0f), r + vec3(-1.8f, 0.65f, -2.0f));
    m = scale(m, vec3(8.2f, 1.3f, 0.28f));
    applyMaterial(shader, m, woodWall, woodTex.id);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), r + vec3(-1.8f, 3.55f, -2.0f));
    m = scale(m, vec3(8.2f, 1.7f, 0.28f));
    applyMaterial(shader, m, woodWall, woodTex.id);
    boxMesh.draw();

    for (float kx : { -5.2f, -1.8f, 1.8f }) {
        m = parent * translate(mat4(1.0f), r + vec3(kx, 2.0f, -2.0f));
        m = scale(m, vec3(1.2f, 1.5f, 0.28f));
        applyMaterial(shader, m, woodWall, woodTex.id);
        boxMesh.draw();
    }

    // معدات المطبخ
    m = parent * translate(mat4(1.0f), r + vec3(-2.5f, 0.65f, -4.2f));
    m = scale(m, vec3(2.8f, 1.1f, 1.1f));
    applyMaterial(shader, m, vec4(0.68f, 0.72f, 0.76f, 1.0f), whiteTex, metalMat);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), r + vec3(-2.5f, 1.24f, -4.2f));
    m = scale(m, vec3(2.5f, 0.08f, 0.9f));
    applyMaterial(shader, m, vec4(0.15f, 0.15f, 0.17f, 1.0f), whiteTex, metalMat);
    boxMesh.draw();

    for (float bx : { -3.1f, -2.5f, -1.9f }) {
        m = parent * translate(mat4(1.0f), r + vec3(bx, 1.32f, -4.2f));
        m = scale(m, vec3(0.22f, 0.07f, 0.22f));
        applyMaterial(shader, m, vec4(0.45f, 0.20f, 0.10f, 1.0f), whiteTex);
        cylMesh.draw();
    }

    m = parent * translate(mat4(1.0f), r + vec3(-2.5f, 3.0f, -4.2f));
    m = scale(m, vec3(2.9f, 0.7f, 1.15f));
    applyMaterial(shader, m, vec4(0.75f, 0.78f, 0.82f, 1.0f), whiteTex, metalMat);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), r + vec3(0.8f, 0.65f, -4.2f));
    m = scale(m, vec3(2.6f, 1.1f, 1.0f));
    applyMaterial(shader, m, vec4(0.78f, 0.74f, 0.68f, 1.0f), whiteTex);
    boxMesh.draw();

    m = parent * translate(mat4(1.0f), r + vec3(-4.9f, 1.35f, -4.1f));
    m = scale(m, vec3(1.3f, 2.5f, 1.1f));
    applyMaterial(shader, m, vec4(0.82f, 0.88f, 0.92f, 1.0f), whiteTex, metalMat);
    boxMesh.draw();

    // مصباح السقف
    m = parent * translate(mat4(1.0f), r + vec3(0.0f, 4.7f, 0.5f));
    m = scale(m, vec3(0.06f, 1.3f, 0.06f));
    applyMaterial(shader, m, vec4(0.2f, 0.2f, 0.2f, 1.0f), whiteTex);
    cylMesh.draw();

    MaterialProps bulbMat;
    bulbMat.ambient = lampOn ? vec3(1.0f) : vec3(0.25f);
    vec4 bulbCol = lampOn ? vec4(1.0f, 0.96f, 0.72f, 1.0f) : vec4(0.4f, 0.4f, 0.4f, 1.0f);
    m = parent * translate(mat4(1.0f), r + vec3(0.0f, 4.05f, 0.5f));
    m = scale(m, vec3(0.45f, 0.45f, 0.45f));
    applyMaterial(shader, m, bulbCol, whiteTex, bulbMat);
    sphereMesh.draw();
}

void RestaurantZone::drawExteriorPlaza(Shader& shader) {
    vec3 r = restPos;
    mat4 identity(1.0f);

    // بلاط الساحة الأمامية
    mat4 m = translate(mat4(1.0f), r + vec3(0.0f, 0.05f, 7.8f));
    m = scale(m, vec3(14.5f, 0.08f, 5.8f));
    applyMaterial(shader, m, texColor(tileTex, vec4(0.72f, 0.68f, 0.58f, 1.0f), vec4(0.96f, 0.94f, 0.90f, 1.0f)), tileTex.id);
    plazaMesh.draw();

    drawTableSet(shader, identity, vec3(-4.2f, 0.0f, 7.6f), true);
    drawTableSet(shader, identity, vec3( 4.2f, 0.0f, 7.6f), true);

    vec4 flagColors[5] = {
        vec4(0.92f, 0.22f, 0.22f, 1.0f),
        vec4(0.96f, 0.84f, 0.18f, 1.0f),
        vec4(0.20f, 0.52f, 0.88f, 1.0f),
        vec4(0.22f, 0.76f, 0.35f, 1.0f),
        vec4(0.95f, 0.52f, 0.16f, 1.0f)
    };
    for (int i = 0; i < 5; ++i) {
        float fx = -4.2f + i * 2.1f;
        float sway = sin(flagWaveTime * 2.5f + i * 0.9f) * 8.0f;
        m = translate(mat4(1.0f), r + vec3(fx, 4.15f, 5.25f));
        m = rotate(m, radians(sway), vec3(1, 0, 0));
        m = scale(m, vec3(0.65f, 0.75f, 0.06f));
        applyMaterial(shader, m, flagColors[i], whiteTex);
        boxMesh.draw();
    }

    vec3 signBase = r + vec3(6.8f, 0.0f, 9.2f);
    m = translate(mat4(1.0f), signBase + vec3(0.0f, 3.2f, 0.0f));
    m = scale(m, vec3(0.22f, 6.4f, 0.22f));
    applyMaterial(shader, m, texColor(woodTex, vec4(0.42f, 0.26f, 0.14f, 1.0f)), woodTex.id);
    cylMesh.draw();

    m = translate(mat4(1.0f), signBase + vec3(0.0f, 6.6f, 0.0f));
    m = scale(m, vec3(2.2f, 1.4f, 0.28f));
    applyMaterial(shader, m, vec4(0.95f, 0.86f, 0.72f, 1.0f), whiteTex);
    sphereMesh.draw();

    m = translate(mat4(1.0f), signBase + vec3(0.0f, 6.6f, 0.18f));
    m = scale(m, vec3(1.6f, 0.55f, 0.12f));
    applyMaterial(shader, m, vec4(0.85f, 0.18f, 0.20f, 1.0f), whiteTex);
    boxMesh.draw();

    vec3 lp = r + vec3(-6.5f, 0.0f, 9.5f);
    m = translate(mat4(1.0f), lp + vec3(0.0f, 3.5f, 0.0f));
    m = scale(m, vec3(0.16f, 7.0f, 0.16f));
    applyMaterial(shader, m, vec4(0.25f, 0.30f, 0.35f, 1.0f), whiteTex);
    cylMesh.draw();

    MaterialProps glowMat;
    glowMat.ambient = vec3(1.0f);
    m = translate(mat4(1.0f), lp + vec3(0.0f, 7.2f, 0.0f));
    m = scale(m, vec3(0.45f, 0.45f, 0.45f));
    applyMaterial(shader, m, vec4(1.0f, 0.95f, 0.72f, 1.0f), whiteTex, glowMat);
    sphereMesh.draw();

   // ==========================================
    // الجبال الصخرية - يسار المطعم
    // قمم حادة ومتداخلة وليست كروية
    // ==========================================

    vec4 rockDark(0.20f, 0.27f, 0.34f, 1.0f);
    vec4 rockMid(0.29f, 0.36f, 0.42f, 1.0f);
    vec4 rockLight(0.39f, 0.45f, 0.49f, 1.0f);

    // رسم قمة صخرية مخروطية مع ميل بسيط
    auto drawRockPeak = [&](vec3 pos, float radius, float height,
                            float yaw, float tiltX, float tiltZ,
                            vec4 color) {

        mat4 rock = translate(mat4(1.0f), r + pos);
        rock = rotate(rock, radians(yaw), vec3(0, 1, 0));
        rock = rotate(rock, radians(tiltX), vec3(1, 0, 0));
        rock = rotate(rock, radians(tiltZ), vec3(0, 0, 1));
        rock = scale(rock, vec3(radius, height, radius));

        applyMaterial(shader, rock, color, whiteTex);
        coneMesh.draw();
    };
    // المجموعة الصخرية الأولى - بعيدة يساراً
    drawRockPeak(vec3(-19.0f, 2.2f, 16.0f), 5.0f, 5.8f,  8,  5, -8, rockDark);
    drawRockPeak(vec3(-21.5f, 2.8f, 16.5f), 3.4f, 7.0f, 25, -5, 10, rockMid);
    drawRockPeak(vec3(-17.0f, 1.7f, 19.0f), 3.0f, 4.8f, 40,  8,  5, rockLight);
    drawRockPeak(vec3(-23.5f, 1.5f, 19.0f), 3.8f, 4.5f, 15, -7, -8, rockDark);

    // المجموعة الصخرية الثانية - أبعد في الخلف
    drawRockPeak(vec3(-28.0f, 2.0f, 25.0f), 5.5f, 7.5f, 18,  5,  7, rockMid);
    drawRockPeak(vec3(-31.0f, 2.5f, 26.0f), 4.0f, 8.5f, 35, -8,  9, rockDark);
    drawRockPeak(vec3(-25.0f, 1.8f, 29.0f), 3.8f, 5.5f,  5,  6, -6, rockLight);

    // المجموعة الصخرية الثالثة - موزعة على الطرف
    drawRockPeak(vec3(-37.0f, 1.8f, 17.0f), 4.5f, 6.0f, 30, -5,  8, rockDark);
    drawRockPeak(vec3(-40.0f, 2.2f, 20.0f), 3.6f, 7.0f, 12,  8, -5, rockMid);
    drawRockPeak(vec3(-35.0f, 1.5f, 23.0f), 3.2f, 4.8f, 42, -6,  7, rockLight);

    // صخور زاويّة صغيرة عند قواعد الجبال
    drawRockPeak(vec3(-17.0f, 0.7f, 14.0f), 2.2f, 2.6f, 25, 12, 10, rockMid);
    drawRockPeak(vec3(-24.0f, 0.8f, 22.0f), 2.0f, 2.8f, 50, -8, 12, rockDark);
    drawRockPeak(vec3(-33.0f, 0.7f, 23.0f), 2.3f, 3.0f, 15, 10, -8, rockMid);
    drawRockPeak(vec3(-39.0f, 0.8f, 15.0f), 2.0f, 2.5f, 35, -9,  8, rockLight);

    // ==========================================
    // المرجان - يمين المطعم
    // ==========================================

    // رسم فرع أسطواني بين نقطتين
    auto drawCoralBranch = [&](vec3 start, vec3 end,
                               float thickness, vec4 color) {

        vec3 direction = end - start;
        float length = glm::length(direction);

        if (length < 0.001f)
            return;

        vec3 dir = direction / length;
        vec3 up(0.0f, 1.0f, 0.0f);

        vec3 axis = glm::cross(up, dir);
        float axisLength = glm::length(axis);

        mat4 branch = translate(mat4(1.0f), r + (start + end) * 0.5f);

        if (axisLength > 0.001f) {
            axis = axis / axisLength;
            float angle = acos(glm::clamp(glm::dot(up, dir), -1.0f, 1.0f));
            branch = rotate(branch, angle, axis);
        }
        else if (glm::dot(up, dir) < 0.0f) {
            branch = rotate(branch, radians(180.0f), vec3(1, 0, 0));
        }

        branch = scale(branch, vec3(thickness, length, thickness));

        applyMaterial(shader, branch, color, whiteTex);
        cylMesh.draw();

        // نهاية صغيرة للفرع
        mat4 tip = translate(mat4(1.0f), r + end);
        tip = scale(tip, vec3(thickness * 1.15f));

        applyMaterial(shader, tip, color, whiteTex);
        sphereMesh.draw();
    };

    // رسم مجموعة مرجان متفرعة
    auto drawCoral = [&](vec3 base, float size, vec4 color, int style) {

        vec3 top = base + vec3(0.0f, size, 0.0f);

        // الجذع الرئيسي
        drawCoralBranch(base, top, 0.22f * size, color);

        // الفروع الجانبية
        drawCoralBranch(
            top,
            base + vec3(-0.65f * size, 1.35f * size, 0.10f * size),
            0.13f * size, color
        );

        drawCoralBranch(
            top,
            base + vec3(0.65f * size, 1.45f * size, -0.10f * size),
            0.13f * size, color
        );

        drawCoralBranch(
            base + vec3(-0.25f * size, 0.65f * size, 0.0f),
            base + vec3(-1.0f * size, 1.05f * size, 0.25f * size),
            0.10f * size, color
        );

        drawCoralBranch(
            base + vec3(0.25f * size, 0.75f * size, 0.0f),
            base + vec3(1.0f * size, 1.15f * size, -0.2f * size),
            0.10f * size, color
        );

        // فروع إضافية حسب نوع المرجان
        if (style >= 1) {
            drawCoralBranch(
                top,
                base + vec3(0.10f * size, 1.8f * size, 0.65f * size),
                0.11f * size, color
            );

            drawCoralBranch(
                base + vec3(-0.4f * size, 1.0f * size, 0.0f),
                base + vec3(-0.9f * size, 1.65f * size, -0.5f * size),
                0.09f * size, color
            );
        }
         if (style >= 2) {
            drawCoralBranch(
                top,
                base + vec3(-0.55f * size, 2.0f * size, -0.45f * size),
                0.09f * size, color
            );
        }
    };

    // ألوان المرجان
    vec4 coralOrange(0.95f, 0.30f, 0.12f, 1.0f);
    vec4 coralRed(0.78f, 0.12f, 0.20f, 1.0f);
    vec4 coralPurple(0.55f, 0.22f, 0.75f, 1.0f);
    vec4 coralYellow(0.95f, 0.68f, 0.16f, 1.0f);
    vec4 coralPink(0.95f, 0.35f, 0.52f, 1.0f);
    vec4 coralBlue(0.18f, 0.52f, 0.82f, 1.0f);

    // المجموعة الأولى - قريبة نسبياً من اليمين
    drawCoral(vec3(18.0f, 0.0f, 15.0f), 1.5f, coralOrange, 2);
    drawCoral(vec3(21.5f, 0.0f, 17.5f), 1.1f, coralPurple, 1);
    drawCoral(vec3(16.5f, 0.0f, 20.0f), 1.3f, coralYellow, 2);

    // المجموعة الثانية - أبعد للخلف
    drawCoral(vec3(26.0f, 0.0f, 23.0f), 1.8f, coralRed, 2);
    drawCoral(vec3(29.5f, 0.0f, 25.0f), 1.2f, coralPink, 1);
    drawCoral(vec3(24.0f, 0.0f, 28.0f), 1.4f, coralBlue, 2);

    // المجموعة الثالثة - موزعة على الطرف
    drawCoral(vec3(35.0f, 0.0f, 15.0f), 1.4f, coralPurple, 2);
    drawCoral(vec3(38.0f, 0.0f, 19.0f), 1.7f, coralOrange, 1);
    drawCoral(vec3(33.0f, 0.0f, 23.0f), 1.1f, coralYellow, 2);

    // مرجان صغير إضافي لملء المساحات
    drawCoral(vec3(19.0f, 0.0f, 29.0f), 0.85f, coralPink, 1);
    drawCoral(vec3(31.0f, 0.0f, 31.0f), 0.95f, coralRed, 1);
    drawCoral(vec3(40.0f, 0.0f, 28.0f), 0.90f, coralBlue, 1);
}


void RestaurantZone::drawMirror(Shader& shader, const vec3& camPos) {
    float mirrorX = restPos.x + 5.95f;
    vec3 mirrorCenter(mirrorX, restPos.y + 2.2f, restPos.z + 1.0f);

    if (camPos.x >= mirrorX) {
        mat4 backM = translate(mat4(1.0f), vec3(restPos.x + 6.0f, restPos.y + 2.2f, restPos.z + 1.0f));
        backM = scale(backM, vec3(0.35f, 2.85f, 5.05f));
        applyMaterial(shader, backM, texColor(woodTex, vec4(0.56f, 0.36f, 0.19f, 1.0f), vec4(0.95f, 0.88f, 0.80f, 1.0f)), woodTex.id);
        boxMesh.draw();
        return;
    }

    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilMask(0xFF);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);

    mat4 mirrorQuad = translate(mat4(1.0f), mirrorCenter);
    mirrorQuad = scale(mirrorQuad, vec3(0.02f, 2.8f, 5.0f));
    applyMaterial(shader, mirrorQuad, vec4(1.0f), whiteTex);
    boxMesh.draw();

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilMask(0x00);

    mat4 reflectMat = translate(mat4(1.0f), vec3(mirrorX, 0.0f, 0.0f));
    reflectMat = scale(reflectMat, vec3(-1.0f, 1.0f, 1.0f));
    reflectMat = translate(reflectMat, vec3(-mirrorX, 0.0f, 0.0f));

    drawBuildingShell(shader, reflectMat, true);
    drawDoorsFrame(shader, reflectMat);
    drawCurtains(shader, reflectMat);
    drawInterior(shader, reflectMat);

    glDepthMask(GL_FALSE);
    MaterialProps mirrorGlassMat;
    mirrorGlassMat.specular = vec3(1.0f);
    mirrorGlassMat.shininess = 128.0f;

    mat4 tintM = translate(mat4(1.0f), mirrorCenter - vec3(0.03f, 0.0f, 0.0f));
    tintM = scale(tintM, vec3(0.02f, 2.8f, 5.0f));
    applyMaterial(shader, tintM, vec4(0.75f, 0.92f, 0.98f, 0.24f), whiteTex, mirrorGlassMat);
    boxMesh.draw();

    glDepthMask(GL_TRUE);
    glStencilMask(0xFF);
    glDisable(GL_STENCIL_TEST);
}

void RestaurantZone::drawTransparent(Shader& shader) {
    vec3 r = restPos;
    MaterialProps glassMat;
    glassMat.specular  = vec3(0.95f);
    glassMat.shininess = 96.0f;
    vec4 glassCol(0.55f, 0.88f, 0.98f, 0.34f);

    for (float wx : { -3.65f, 3.65f }) {
        mat4 m = translate(mat4(1.0f), r + vec3(wx, 2.25f, 5.0f));
        m = scale(m, vec3(3.8f, 2.5f, 0.06f));
        applyMaterial(shader, m, glassCol, whiteTex, glassMat);
        boxMesh.draw();
    }

    mat4 m = translate(mat4(1.0f), r + vec3(-6.0f, 2.3f, 0.3f));
    m = scale(m, vec3(0.06f, 2.6f, 4.6f));
    applyMaterial(shader, m, glassCol, whiteTex, glassMat);
    boxMesh.draw();

    mat4 leftPivot = translate(mat4(1.0f), r + vec3(-1.32f, 1.6f, 5.0f));
    leftPivot = rotate(leftPivot, radians(-doorAngle), vec3(0, 1, 0));
    leftPivot = translate(leftPivot, vec3(0.64f, 0.0f, 0.0f));
    applyMaterial(shader, scale(leftPivot, vec3(0.98f, 2.80f, 0.05f)), glassCol, whiteTex, glassMat);
    boxMesh.draw();

    mat4 rightPivot = translate(mat4(1.0f), r + vec3(1.32f, 1.6f, 5.0f));
    rightPivot = rotate(rightPivot, radians(doorAngle), vec3(0, 1, 0));
    rightPivot = translate(rightPivot, vec3(-0.64f, 0.0f, 0.0f));
    applyMaterial(shader, scale(rightPivot, vec3(0.98f, 2.80f, 0.05f)), glassCol, whiteTex, glassMat);
    boxMesh.draw();
}

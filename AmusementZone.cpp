
#include "AmusementZone.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <iostream>
#include <initializer_list>

using namespace glm;
using TextureUtils::texColor;

namespace {
    const float PI = 3.14159265359f;
}

// =====================================================
// رسم قطعة أسطوانية بين نقطتين
// =====================================================

void AmusementZone::drawSegment(
    Shader& shader,
    Mesh& cylinder,
    const vec3& start,
    const vec3& end,
    float radius,
    const vec4& color,
    GLuint texture
) {
    vec3 difference = end - start;
    float len = length(difference);

    if (len < 0.001f) return;

    vec3 direction = difference / len;
    vec3 yAxis(0.0f, 1.0f, 0.0f);

    float angle = acos(clamp(dot(yAxis, direction), -1.0f, 1.0f));
    vec3 axis = cross(yAxis, direction);

    mat4 model(1.0f);
    model = translate(model, (start + end) * 0.5f);

    if (length(axis) > 0.001f) {
        model = rotate(model, angle, normalize(axis));
    }
    else if (dot(yAxis, direction) < 0.0f) {
        model = rotate(model, PI, vec3(1.0f, 0.0f, 0.0f));
    }

    model = scale(model, vec3(radius, len, radius));

    applyMaterial(shader, model, color, texture);
    cylinder.draw();
}

// =====================================================
// التهيئة
// =====================================================

void AmusementZone::init(GLuint defaultWhiteTex) {

    whiteTex = defaultWhiteTex;

    boxMesh = Mesh::createBox(1.0f, 1.0f, 1.0f, 2.0f);
    sphereMesh = Mesh::createSphere(1.0f, 24, 16, false);
    hemiMesh = Mesh::createSphere(1.0f, 24, 16, true);

    cylMesh = Mesh::createCylinder(1.0f, 1.0f, 1.0f, 24, true);
    coneMesh = Mesh::createCylinder(1.0f, 0.05f, 1.0f, 20, true);

    floorMesh = Mesh::createBox(1.0f, 1.0f, 1.0f, 5.0f);

    sandTex = TextureUtils::loadTextureAsset(
        "./textures/sand", whiteTex
    );

    rockTex = TextureUtils::loadTextureAsset(
        "./textures/rock", whiteTex
    );

    shellTex = TextureUtils::loadTextureAsset(
        "./textures/shell", whiteTex
    );


    std::cout << "[AmusementZone] Initialized" << std::endl;
}

// =====================================================
// التصادمات
// =====================================================
void AmusementZone::registerCollisions(CollisionManager& cm) {

    collisionRef = &cm;

    vec3 p = amusementPos;

    // الحاجز الخلفي
    cm.addBoxCenterSize(
        p + vec3(0.0f, 1.0f, -15.0f),
        vec3(34.0f, 2.0f, 0.5f),
        "amusement_back"
    );

    // الحاجز الجانبي الأيسر
    cm.addBoxCenterSize(
        p + vec3(-16.5f, 1.0f, 0.0f),
        vec3(0.5f, 2.0f, 30.0f),
        "amusement_left"
    );

    // الحاجز الجانبي الأيمن
    cm.addBoxCenterSize(
        p + vec3(16.5f, 1.0f, 0.0f),
        vec3(0.5f, 2.0f, 30.0f),
        "amusement_right"
    );

    // الكشك
    cm.addBoxCenterSize(
        p + vec3(10.0f, 1.0f, 5.0f),
        vec3(4.0f, 2.0f, 3.0f),
        "amusement_kiosk"
    );
}

// =====================================================
// التحكم بلوحة المفاتيح
// =====================================================

void AmusementZone::onKeyPress(int key) {

    if (key == GLFW_KEY_M) {
        ridesPaused = !ridesPaused;

        std::cout
            << "[AmusementZone] Rides "
            << (ridesPaused ? "PAUSED" : "RUNNING")
            << std::endl;
    }
}

// =====================================================
// تحديث الحركة
// =====================================================

void AmusementZone::update(float dt, float totalTime) {

    if (!ridesPaused) {
        wheelAngle += dt * 25.0f;
        carouselAngle += dt * 45.0f;
    }

    fishTime = totalTime;
    jellyfishTime = totalTime;
    plantsTime = totalTime;
}

// =====================================================
// رسم العناصر المعتمة
// =====================================================

void AmusementZone::drawOpaque(Shader& shader) {

    drawGround(shader);


drawFerrisWheel(shader);
    drawCarousel(shader);
    drawWaterSlide(shader);

    drawKiosk(shader);

    drawCorals(shader);
    drawSeaPlants(shader);
    drawFishGroup(shader);
}

// =====================================================
// رسم العناصر الشفافة
// =====================================================

void AmusementZone::drawTransparent(Shader& shader) {

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);

    drawJellyfishGroup(shader);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// =====================================================
// أرضية الملاهي
// =====================================================

void AmusementZone::drawGround(Shader& shader) {

    vec4 groundColor = texColor(
        sandTex,
        vec4(0.78f, 0.68f, 0.48f, 1.0f),
        vec4(1.0f)
    );

    mat4 model(1.0f);

    model = translate(
        model,
        amusementPos + vec3(0.0f, -0.10f, 0.0f)
    );

    model = scale(model, vec3(33.0f, 0.20f, 29.0f));

    applyMaterial(shader, model, groundColor, sandTex.id);
    floorMesh.draw();
}

// =====================================================
// عجلة الملاهي
// =====================================================

void AmusementZone::drawFerrisWheel(Shader& shader) {

    vec3 center = amusementPos + vec3(-7.0f, 7.0f, -5.0f);

    vec4 supportColor(0.12f, 0.35f, 0.52f, 1.0f);
    vec4 wheelColor(0.95f, 0.65f, 0.18f, 1.0f);
    vec4 spokeColor(0.85f, 0.90f, 0.95f, 1.0f);

    vec4 seatColors[] = {
        vec4(0.95f, 0.20f, 0.25f, 1.0f),
        vec4(0.20f, 0.75f, 0.90f, 1.0f),
        vec4(0.95f, 0.80f, 0.15f, 1.0f),
        vec4(0.45f, 0.85f, 0.40f, 1.0f)
    };

    drawSegment(
        shader, cylMesh,
        center + vec3(-3.2f, -6.5f, 0.0f),
        center,
        0.24f, supportColor, whiteTex
    );

    drawSegment(
        shader, cylMesh,
        center + vec3(3.2f, -6.5f, 0.0f),
        center,
        0.24f, supportColor, whiteTex
    );

    mat4 model(1.0f);

    model = translate(
        model,
        center + vec3(0.0f, -6.4f, 0.0f)
    );

    model = scale(model, vec3(7.5f, 0.45f, 2.0f));

    applyMaterial(shader, model, supportColor, whiteTex);
    boxMesh.draw();

    model = translate(mat4(1.0f), center);
    model = scale(model, vec3(0.65f));

    applyMaterial(shader, model, wheelColor, whiteTex);
    sphereMesh.draw();

    const int spokes = 12;

    for (int i = 0; i < spokes; i++) {

        float angle =
            radians(wheelAngle) + (2.0f * PI * i / spokes);

        vec3 point(
            4.7f * cos(angle),
            4.7f * sin(angle),
            0.0f
        );

        drawSegment(
            shader, cylMesh,
            center, center + point,
            0.09f, spokeColor, whiteTex
        );

        vec3 seatPosition = center + point;

        mat4 seat(1.0f);

        seat = translate(
            seat,
            seatPosition + vec3(0.0f, -0.45f, 0.0f)
        );

        seat = scale(seat, vec3(0.85f, 0.65f, 0.75f));

        applyMaterial(
            shader, seat,
            seatColors[i % 4], whiteTex
        );

        boxMesh.draw();

        drawSegment(
            shader, cylMesh,
            seatPosition + vec3(0.0f, -0.05f, 0.0f),
            seatPosition + vec3(0.0f, -0.85f, 0.0f),
            0.05f, wheelColor, whiteTex
        );
    }

    for (int i = 0; i < 48; i++) {

        float a1 = 2.0f * PI * i / 48.0f;
        float a2 = 2.0f * PI * (i + 1) / 48.0f;

        vec3 p1 = center + vec3(
            4.7f * cos(a1), 4.7f * sin(a1), 0.0f
        );

        vec3 p2 = center + vec3(
            4.7f * cos(a2), 4.7f * sin(a2), 0.0f
        );

        drawSegment(
            shader, cylMesh,
            p1, p2,
            0.10f, wheelColor, whiteTex
        );
    }
}

// =====================================================
// اللعبة الدوارة
// =====================================================

void AmusementZone::drawCarousel(Shader& shader) {

vec3 center = amusementPos + vec3(7.0f, 0.0f, -5.0f);

    vec4 baseColor(0.15f, 0.55f, 0.75f, 1.0f);
    vec4 topColor(0.95f, 0.70f, 0.18f, 1.0f);

    mat4 model(1.0f);

    model = translate(model, center + vec3(0.0f, 0.55f, 0.0f));
    model = scale(model, vec3(5.5f, 1.0f, 5.5f));

    applyMaterial(shader, model, baseColor, whiteTex);
    cylMesh.draw();

    model = translate(
        mat4(1.0f),
        center + vec3(0.0f, 2.7f, 0.0f)
    );

    model = scale(model, vec3(0.35f, 4.3f, 0.35f));

    applyMaterial(shader, model, topColor, whiteTex);
    cylMesh.draw();

    model = translate(
        mat4(1.0f),
        center + vec3(0.0f, 4.9f, 0.0f)
    );

    model = scale(model, vec3(5.0f, 0.45f, 5.0f));

    applyMaterial(shader, model, topColor, whiteTex);
    hemiMesh.draw();

    vec4 colors[] = {
        vec4(0.95f, 0.25f, 0.25f, 1.0f),
        vec4(0.20f, 0.75f, 0.95f, 1.0f),
        vec4(0.95f, 0.85f, 0.20f, 1.0f),
        vec4(0.55f, 0.85f, 0.35f, 1.0f)
    };

    for (int i = 0; i < 8; i++) {

        float angle =
            radians(carouselAngle) + (2.0f * PI * i / 8.0f);

        vec3 seatPos = center + vec3(
            3.0f * cos(angle),
            2.3f,
            3.0f * sin(angle)
        );

        drawSegment(
            shader, cylMesh,
            center + vec3(0.0f, 4.5f, 0.0f),
            seatPos,
            0.07f, topColor, whiteTex
        );

        mat4 seat(1.0f);

        seat = translate(seat, seatPos);
        seat = scale(seat, vec3(0.75f, 0.9f, 0.75f));

        applyMaterial(shader, seat, colors[i % 4], whiteTex);
        sphereMesh.draw();
    }
}

// =====================================================
// الزحليقة المائية
// =====================================================

void AmusementZone::drawWaterSlide(Shader& shader) {

    vec3 start = amusementPos + vec3(-7.0f, 0.0f, 6.0f);

    vec4 slideColor(0.10f, 0.65f, 0.95f, 1.0f);
    vec4 supportColor(0.90f, 0.75f, 0.25f, 1.0f);

    mat4 model(1.0f);

    model = translate(model, start + vec3(0.0f, 3.2f, 0.0f));
    model = scale(model, vec3(3.0f, 6.4f, 3.0f));

    applyMaterial(shader, model, supportColor, whiteTex);
    boxMesh.draw();

    for (int i = 0; i < 6; i++) {

        model = translate(
            mat4(1.0f),
            start + vec3(
                -1.8f,
                0.45f + i * 0.65f,
                -1.4f + i * 0.12f
            )
        );

        model = scale(model, vec3(1.2f, 0.15f, 0.65f));

        applyMaterial(
            shader, model,
            vec4(0.85f, 0.90f, 0.95f, 1.0f),
            whiteTex
        );

        boxMesh.draw();
    }

    vec3 points[] = {
        start + vec3(0.0f, 6.0f, 0.0f),
        start + vec3(2.0f, 5.5f, 1.5f),
        start + vec3(4.0f, 4.5f, 0.0f),
        start + vec3(5.0f, 3.0f, 2.0f),
        start + vec3(4.0f, 1.8f, 4.0f),
        start + vec3(2.0f, 0.4f, 5.0f)
    };

    for (int i = 0; i < 5; i++) {

        drawSegment(
            shader, cylMesh,
            points[i], points[i + 1],
            0.65f, slideColor, whiteTex
        );

        drawSegment(
            shader, cylMesh,
            points[i] + vec3(0.0f, -0.35f, 0.0f),
            points[i + 1] + vec3(0.0f, -0.35f, 0.0f),
            0.10f, supportColor, whiteTex
        );
    }

    model = translate(
        mat4(1.0f),
        start + vec3(2.0f, 0.15f, 6.0f)
    );

    model = scale(model, vec3(5.0f, 0.30f, 3.0f));

    applyMaterial(
        shader, model,
        vec4(0.05f, 0.45f, 0.75f, 1.0f),
        whiteTex
    );

    boxMesh.draw();
}

// =====================================================
// الكشك الخشبي ثلاثي الأبعاد
// =====================================================

void AmusementZone::drawKiosk(Shader& shader) {

    vec3 p = amusementPos + vec3(13.0f, 0.0f, 5.0f);

    vec4 woodColor = vec4(0.48f, 0.25f, 0.10f, 1.0f);

    vec4 darkWood = vec4(0.30f, 0.14f, 0.06f, 1.0f);

    vec4 roofColor = vec4(0.35f, 0.16f, 0.08f, 1.0f);

    vec4 gold = vec4(0.90f, 0.68f, 0.25f, 1.0f);
    
    vec4 goldColor(0.90f, 0.68f, 0.25f, 1.0f);


mat4 model(1.0f);

    // قاعدة الكشك
    model = translate(
        mat4(1.0f),
        p + vec3(0.0f, 0.15f, 0.0f)
    );

    model = scale(model, vec3(5.0f, 0.30f, 4.0f));

    applyMaterial(
        shader, model,
        rockTex.loaded
            ? vec4(0.55f, 0.48f, 0.38f, 1.0f)
            : darkWood,
        rockTex.id
    );

    boxMesh.draw();

    // الجدار الخلفي
    model = translate(
        mat4(1.0f),
        p + vec3(0.0f, 2.0f, -1.85f)
    );

    model = scale(model, vec3(4.8f, 3.7f, 0.25f));

    applyMaterial(shader, model, woodColor,whiteTex);
    boxMesh.draw();

    // الجدار الأيسر
    model = translate(
        mat4(1.0f),
        p + vec3(-2.35f, 2.0f, 0.0f)
    );

    model = scale(model, vec3(0.25f, 3.7f, 3.8f));

    applyMaterial(shader, model, woodColor,whiteTex );
    boxMesh.draw();

    // الجدار الأيمن
    model = translate(
        mat4(1.0f),
        p + vec3(2.35f, 2.0f, 0.0f)
    );

    model = scale(model, vec3(0.25f, 3.7f, 3.8f));

    applyMaterial(shader, model, woodColor, whiteTex);
    boxMesh.draw();

    // واجهة الكشك السفلية
    model = translate(
        mat4(1.0f),
        p + vec3(0.0f, 0.65f, 1.85f)
    );

    model = scale(model, vec3(4.8f, 1.0f, 0.25f));

    applyMaterial(shader, model, woodColor, whiteTex);
    boxMesh.draw();

    // طاولة البيع الأمامية
    model = translate(
        mat4(1.0f),
        p + vec3(0.0f, 1.45f, 2.15f)
    );

    model = scale(model, vec3(5.2f, 0.25f, 0.8f));

    applyMaterial(shader, model, darkWood, whiteTex);
    boxMesh.draw();

    // أعمدة الواجهة
    for (float x : { -2.25f, 2.25f }) {

        model = translate(
            mat4(1.0f),
            p + vec3(x, 2.0f, 1.75f)
        );

        model = scale(model, vec3(0.22f, 3.7f, 0.22f));

        applyMaterial(shader, model, darkWood, whiteTex);
        boxMesh.draw();
    }

    // سقف الكشك
    model = translate(
        mat4(1.0f),
        p + vec3(0.0f, 4.0f, 0.0f)
    );

    model = scale(model, vec3(5.8f, 0.35f, 4.8f));

    applyMaterial(shader, model, roofColor, whiteTex);
    boxMesh.draw();

    // حافة ذهبية أمام السقف
    model = translate(
        mat4(1.0f),
        p + vec3(0.0f, 3.78f, 2.35f)
    );

    model = scale(model, vec3(5.8f, 0.18f, 0.15f));

    applyMaterial(shader, model, goldColor, whiteTex);
    boxMesh.draw();

    // دعامات السقف
    for (float x : { -2.65f, 2.65f }) {

        drawSegment(
            shader, cylMesh,
            p + vec3(x, 3.6f, -1.8f),
            p + vec3(x, 4.5f, -1.8f),
            0.13f, goldColor, whiteTex
        );
    }

    // لوحة أعلى الواجهة
    model = translate(
        mat4(1.0f),
        p + vec3(0.0f, 3.25f, 2.0f)
    );

    model = scale(model, vec3(2.5f, 0.55f, 0.15f));

    applyMaterial(shader, model, darkWood, whiteTex);
    boxMesh.draw();

    // زخرفة أعلى اللوحة
    model = translate(
        mat4(1.0f),
        p + vec3(0.0f, 3.25f, 2.12f)
    );

    model = scale(model, vec3(0.12f, 0.35f, 0.08f));

    applyMaterial(shader, model, goldColor, whiteTex);
    boxMesh.draw();
}

// =====================================================
// رسم سمكة ثلاثية الأبعاد
// =====================================================

void AmusementZone::drawFish(
    Shader& shader,
    const vec3& position,
    float fishScale,
    float direction,
    float tailAngle,
    const vec4& color
) {

    mat4 parent(1.0f);

    parent = translate(parent, position);
    parent = rotate(parent, direction, vec3(0.0f, 1.0f, 0.0f));
    parent = scale(parent, vec3(fishScale));

    mat4 model(1.0f);

    // الجسم
    model = translate(parent, vec3(0.0f));
    model = scale(model, vec3(1.35f, 0.65f, 0.55f));

    applyMaterial(shader, model, color, whiteTex);
    sphereMesh.draw();

    // الرأس
    model = translate(parent, vec3(0.85f, 0.0f, 0.0f));
    model = scale(model, vec3(0.48f, 0.40f, 0.42f));

    applyMaterial(shader, model, color, whiteTex);
    sphereMesh.draw();

// الذيل المتحرك
    mat4 tail = translate(parent, vec3(-1.15f, 0.0f, 0.0f));
    tail = rotate(tail, tailAngle, vec3(0.0f, 1.0f, 0.0f));
    tail = scale(tail, vec3(0.65f, 0.70f, 0.12f));

    applyMaterial(shader, tail, color, whiteTex);
    sphereMesh.draw();

    // الزعنفة العلوية
    model = translate(parent, vec3(-0.1f, 0.55f, 0.0f));
    model = scale(model, vec3(0.65f, 0.28f, 0.20f));

    applyMaterial(
        shader,
        model,
        vec4(color.r * 0.8f, color.g * 0.8f, color.b * 0.8f, 1.0f),
        whiteTex
    );

    sphereMesh.draw();

    // الزعانف الجانبية
    for (float side : { -1.0f, 1.0f }) {

        model = translate(
            parent,
            vec3(0.0f, -0.05f, side * 0.43f)
        );

        model = scale(model, vec3(0.45f, 0.18f, 0.15f));

        applyMaterial(shader, model, color, whiteTex);
        sphereMesh.draw();
    }

    // العينان
    for (float side : { -1.0f, 1.0f }) {

        model = translate(
            parent,
            vec3(0.88f, 0.17f, side * 0.35f)
        );

        model = scale(model, vec3(0.13f));

        applyMaterial(shader, model, vec4(1.0f), whiteTex);
        sphereMesh.draw();

        model = translate(
            parent,
            vec3(0.93f, 0.17f, side * 0.45f)
        );

        model = scale(model, vec3(0.065f));

        applyMaterial(
            shader, model,
            vec4(0.03f, 0.03f, 0.05f, 1.0f),
            whiteTex
        );

        sphereMesh.draw();
    }
}

// =====================================================
// مجموعة الأسماك المتحركة
// =====================================================

void AmusementZone::drawFishGroup(Shader& shader) {

    vec3 p = amusementPos;

    vec4 fishColors[] = {
        vec4(1.0f, 0.35f, 0.12f, 1.0f),
        vec4(0.95f, 0.80f, 0.12f, 1.0f),
        vec4(0.15f, 0.75f, 0.95f, 1.0f),
        vec4(0.85f, 0.35f, 0.75f, 1.0f),
        vec4(0.35f, 0.90f, 0.45f, 1.0f)
    };

    for (int i = 0; i < 5; i++) {

        float phase = fishTime * 0.9f + i * 1.4f;

        float x = 9.0f * sin(phase);
        float z = 7.0f * cos(phase * 0.7f + i);
        float y = 2.5f + 2.0f * sin(phase * 1.3f);

        vec3 position = p + vec3(x, y, z);

        float direction = atan(
            9.0f * cos(phase),
            -4.9f * sin(phase * 0.7f + i)
        );

        float tail = sin(fishTime * 8.0f + i) * 0.35f;

        drawFish(
            shader,
            position,
            0.65f + 0.12f * (i % 3),
            direction,
            tail,
            fishColors[i]
        );
    }
}

// =====================================================
// قنديل البحر
// =====================================================

void AmusementZone::drawJellyfish(
    Shader& shader,
    const vec3& position,
    float jellyScale,
    float pulse
) {

    mat4 model(1.0f);

    model = translate(model, position);

    model = scale(
        model,
        vec3(
            jellyScale * (1.0f + pulse * 0.08f),
            jellyScale * 0.65f,
            jellyScale
        )
    );

    applyMaterial(
        shader, model,
        vec4(0.45f, 0.55f, 1.0f, 0.55f),
        whiteTex
    );

    hemiMesh.draw();

    model = translate(
        mat4(1.0f),
        position + vec3(0.0f, -0.15f * jellyScale, 0.0f)
    );

    model = scale(
        model,
        vec3(
            jellyScale * 0.35f,
            jellyScale * 0.25f,
            jellyScale * 0.35f
        )
    );

    applyMaterial(
        shader, model,
        vec4(0.65f, 0.75f, 1.0f, 0.75f),
        whiteTex
    );

    sphereMesh.draw();

    for (int i = 0; i < 8; i++) {

        float angle = 2.0f * PI * i / 8.0f;

        float wave = sin(jellyfishTime * 2.0f + i * 0.8f);

        vec3 start = position + vec3(
            0.55f * jellyScale * cos(angle),
            -0.25f * jellyScale,
            0.55f * jellyScale * sin(angle)
        );

        vec3 end = start + vec3(
            0.35f * jellyScale * wave,
            -1.5f * jellyScale,
            0.35f * jellyScale * sin(jellyfishTime + i)
        );

drawSegment(
            shader, cylMesh,
            start, end,
            0.045f * jellyScale,
            vec4(0.55f, 0.65f, 1.0f, 0.55f),
            whiteTex
        );
    }
}

// =====================================================
// مجموعة القناديل المتحركة
// =====================================================

void AmusementZone::drawJellyfishGroup(Shader& shader) {

    vec3 p = amusementPos;

    for (int i = 0; i < 4; i++) {

        float phase = jellyfishTime * 0.7f + i * 1.5f;

        vec3 position = p + vec3(
            -10.0f + i * 6.0f,
            6.0f + sin(phase) * 1.3f,
            5.0f + cos(phase * 0.8f) * 3.0f
        );

        float pulse = sin(phase * 2.0f);

        drawJellyfish(shader, position, 0.85f, pulse);
    }
}

// =====================================================
// الشعب المرجانية
// =====================================================

void AmusementZone::drawCorals(Shader& shader) {

    vec3 p = amusementPos;

    vec4 coralColors[] = {
        vec4(0.95f, 0.25f, 0.35f, 1.0f),
        vec4(0.95f, 0.50f, 0.20f, 1.0f),
        vec4(0.65f, 0.30f, 0.85f, 1.0f),
        vec4(0.95f, 0.35f, 0.65f, 1.0f)
    };

    vec3 locations[] = {
        p + vec3(-13.0f, 0.0f, 9.0f),
        p + vec3(12.0f, 0.0f, 9.0f),
        p + vec3(-13.0f, 0.0f, -10.0f),
        p + vec3(12.0f, 0.0f, -10.0f)
    };

    for (int i = 0; i < 4; i++) {

        vec3 base = locations[i];
        vec4 color = coralColors[i];

        drawSegment(
            shader, cylMesh,
            base, base + vec3(0.0f, 2.0f, 0.0f),
            0.45f, color, whiteTex
        );

        drawSegment(
            shader, cylMesh,
            base + vec3(0.0f, 1.0f, 0.0f),
            base + vec3(-1.0f, 2.5f, 0.0f),
            0.30f, color, whiteTex
        );

        drawSegment(
            shader, cylMesh,
            base + vec3(-1.0f, 2.5f, 0.0f),
            base + vec3(-1.2f, 3.5f, 0.0f),
            0.20f, color, whiteTex
        );

        drawSegment(
            shader, cylMesh,
            base + vec3(0.0f, 1.3f, 0.0f),
            base + vec3(1.0f, 2.6f, 0.0f),
            0.28f, color, whiteTex
        );

        drawSegment(
            shader, cylMesh,
            base + vec3(1.0f, 2.6f, 0.0f),
            base + vec3(1.2f, 3.4f, 0.0f),
            0.18f, color, whiteTex
        );

        drawSegment(
            shader, cylMesh,
            base + vec3(0.0f, 1.6f, 0.0f),
            base + vec3(0.0f, 2.8f, 0.9f),
            0.23f, color, whiteTex
        );

        for (float side : { -1.0f, 1.0f }) {

            mat4 model(1.0f);

            model = translate(
                model,
                base + vec3(side * 1.0f, 3.0f, 0.0f)
            );

            model = scale(model, vec3(0.28f));

            applyMaterial(shader, model, color, whiteTex);
            sphereMesh.draw();
        }
    }

    // الأصداف الزخرفية
    for (int i = 0; i < 5; i++) {

        mat4 model(1.0f);

        model = translate(
            model,
            p + vec3(-9.0f + i * 4.5f, 0.35f, 12.0f)
        );

        model = scale(model, vec3(0.75f, 0.40f, 0.70f));

        applyMaterial(
            shader,
            model,
            texColor(
                shellTex,
                vec4(0.90f, 0.72f, 0.58f, 1.0f),
                vec4(1.0f)
            ),
            shellTex.id
        );

        hemiMesh.draw();
    }
}

// =====================================================
// النباتات البحرية المنحنية
// =====================================================

void AmusementZone::drawSeaPlants(Shader& shader) {

    vec3 p = amusementPos;

    vec4 plantColors[] = {
        vec4(0.10f, 0.55f, 0.30f, 1.0f),
        vec4(0.15f, 0.70f, 0.40f, 1.0f),
        vec4(0.05f, 0.42f, 0.28f, 1.0f)
    };

    for (int i = 0; i < 9; i++) {

        float x = -13.0f + (i % 5) * 6.0f;
        float z = -7.0f + (i / 5) * 14.0f;

        vec3 base = p + vec3(x, 0.0f, z);

        for (int leaf = 0; leaf < 3; leaf++) {

float side = (leaf - 1) * 0.45f;
            float height = 2.8f + 0.5f * (leaf % 2);

            vec3 a = base;

            vec3 b = base + vec3(
                side * 0.4f,
                height * 0.35f,
                0.15f
            );

            vec3 c = base + vec3(
                side * 1.1f + sin(plantsTime * 1.5f + i + leaf) * 0.35f,
                height * 0.75f,
                0.35f
            );

            vec3 d = base + vec3(
                side * 1.6f + sin(plantsTime * 1.5f + i + leaf + 0.8f) * 0.55f,
                height,
                0.45f
            );

            vec4 color = plantColors[leaf];

            drawSegment(
                shader, cylMesh,
                a, b,
                0.22f, color, whiteTex
            );

            drawSegment(
                shader, cylMesh,
                b, c,
                0.16f, color, whiteTex
            );

            drawSegment(
                shader, cylMesh,
                c, d,
                0.09f, color, whiteTex
            );
        }
    }
}

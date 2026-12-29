#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "../core/SceneObject.h"
#include "../core/Mesh.h"
#include "../core/Collision.h"
#include "../core/TextureUtils.h"

class AmusementZone : public SceneObject {
public:

    void init(GLuint defaultWhiteTex) override;

    void update(float dt, float totalTime) override;

    void drawOpaque(Shader& shader) override;

    void drawTransparent(Shader& shader) override;

    void registerCollisions(CollisionManager& cm) override;

    void onKeyPress(int key) override;

private:

    // الخامات
    GLuint whiteTex = 0;

    TexAsset sandTex;
    TexAsset rockTex;
    TexAsset shellTex;
    

    // المجسمات
    Mesh boxMesh;
    Mesh sphereMesh;
    Mesh hemiMesh;
    Mesh cylMesh;
    Mesh coneMesh;
    Mesh floorMesh;

    // موقع منطقة الملاهي
    glm::vec3 amusementPos =
        glm::vec3(5.0f, 0.0f, -40.0f);

    // حالة الألعاب
    bool ridesPaused = false;

    // زوايا الحركة
    float wheelAngle = 0.0f;
    float carouselAngle = 0.0f;

    // أوقات الحركة
    float fishTime = 0.0f;
    float jellyfishTime = 0.0f;
    float plantsTime = 0.0f;

    // مدير التصادم
    CollisionManager* collisionRef = nullptr;

    // الأرضية
    void drawGround(Shader& shader);

    // الألعاب
    void drawFerrisWheel(Shader& shader);
    void drawCarousel(Shader& shader);
    void drawWaterSlide(Shader& shader);

    // الكشك
    void drawKiosk(Shader& shader);

    // رسم القطع الأسطوانية
    void drawSegment(
        Shader& shader,
        Mesh& cylinder,
        const glm::vec3& start,
        const glm::vec3& end,
        float radius,
        const glm::vec4& color,
        GLuint texture
    );

    // الأسماك
    void drawFish(
        Shader& shader,
        const glm::vec3& position,
        float fishScale,
        float direction,
        float tailAngle,
        const glm::vec4& color
    );

    void drawFishGroup(Shader& shader);

    // قناديل البحر
    void drawJellyfish(
        Shader& shader,
        const glm::vec3& position,
        float jellyScale,
        float pulse
    );

    void drawJellyfishGroup(Shader& shader);

    // المرجان والنباتات
    void drawCorals(Shader& shader);

    void drawSeaPlants(Shader& shader);
};
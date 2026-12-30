#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "../core/SceneObject.h"
#include "../core/Mesh.h"
#include "../core/Collision.h"
#include "../core/TextureUtils.h"

enum class RocketState {
    IDLE,
    LAUNCHING,
    HOLD_TOP,
    RETURNING
};

// منطقة الطالب 5: الميناء المحسّن والزوارق والغواصة ومنصة إطلاق الصاروخ بمسار جيبي (Sine Wave)
// موضوعة على الجهة المقابلة من الطريق (z > 0) لتوزيع المدينة بشكل متوازن
class HarborRocketZone : public SceneObject {
public:
    void init(GLuint defaultWhiteTex) override;
    void update(float dt, float totalTime) override;
    void drawOpaque(Shader& shader) override;
    void drawTransparent(Shader& shader) override;
    void registerCollisions(CollisionManager& cm) override;
    void onKeyPress(int key) override;

    glm::vec3 getZoneCenter() const { return harborPos; }
    glm::vec3 getRocketPadPos() const { return padPos; }
    glm::vec3 getLighthouseLampPos() const { return harborPos + glm::vec3(-10.5f, 12.6f, 5.0f); }
    bool isRocketLaunching() const { return rocketState == RocketState::LAUNCHING; }
    bool consumeLaunchSoundEvent() {
        bool ev = launchSoundPending;
        launchSoundPending = false;
        return ev;
    }

private:
    GLuint whiteTex = 0;

    TexAsset sandTex;
    TexAsset rockTex;
    TexAsset shellTex;
    TexAsset woodTex;

    // مجسمات أساسية مبنية بالكود (VAO/VBO عبر Mesh)
    Mesh boxMesh;
    Mesh pierBoxMesh;
    Mesh dockArmMesh;
    Mesh cylMesh;
    Mesh coneMesh;
    Mesh sphereMesh;
    Mesh hemiMesh;
    Mesh floorMesh;

    // على الجهة المقابلة من الطريق (جنوب الطريق z = 0) حتى لا تتجمع المدينة كلها بمكان واحد
    glm::vec3 harborPos = glm::vec3(-26.0f, 0.0f, -38.0f);
    glm::vec3 padPos    = glm::vec3(-42.0f, 0.0f, -38.0f);

    // حركة الغواصة والزوارق والرافعة والعوّامات
    float simTime = 0.0f;
    glm::vec3 subPos = glm::vec3(-26.0f, 3.0f, -48.0f);
    float subYaw = 0.0f;
    float propAngle = 0.0f;
    float boatBob = 0.0f;
    float beaconPulse = 0.0f;
    float beaconAngle = 0.0f;
    float craneSwing = 0.0f;

    // حالة الصاروخ (انطلاق سلس + توقف قصير بالقمة + هبوط سلس)
    RocketState rocketState = RocketState::IDLE;
    bool launchSoundPending = false;
    float rocketTime = 0.0f;
    float holdTimer = 0.0f;
    float rocketHeight = 0.0f;
    float rocketOffsetX = 0.0f;
    float rocketTiltZ = 0.0f;
    float maxRocketHeight = 46.0f;

    void drawGround(Shader& shader);
    void drawPierDetails(Shader& shader);
    void drawLighthouse(Shader& shader);
    void drawHarborCrane(Shader& shader);
    void drawBuoys(Shader& shader);
    void drawSubmarine(Shader& shader);
    void drawDockedBoats(Shader& shader);
    void drawRocketPad(Shader& shader);
    void drawRocket(Shader& shader, bool transparentPass);
};

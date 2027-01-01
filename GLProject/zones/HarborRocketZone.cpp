#include "HarborRocketZone.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <iostream>

using namespace glm;

void HarborRocketZone::init(GLuint defaultWhiteTex) {
    whiteTex = defaultWhiteTex;

    boxMesh     = Mesh::createBox(1.0f, 1.0f, 1.0f, 1.0f);
    pierBoxMesh = Mesh::createBox(18.5f, 0.34f, 7.6f, 2.5f);
    dockArmMesh = Mesh::createBox(4.8f, 0.32f, 5.2f, 1.4f);
    cylMesh    = Mesh::createCylinder(0.5f, 0.5f, 1.0f, 22, true);
    coneMesh   = Mesh::createCylinder(0.5f, 0.0f, 1.0f, 22, true);
    sphereMesh = Mesh::createSphere(0.5f, 22, 16, false);
    hemiMesh   = Mesh::createSphere(0.5f, 22, 12, true);
    floorMesh  = Mesh::createPlane(38.0f, 36.0f, 6.0f);

    sandTex  = TextureUtils::loadTextureAsset("./textures/sand", whiteTex);
    rockTex  = TextureUtils::loadTextureAsset("./textures/rock", whiteTex);
    shellTex = TextureUtils::loadTextureAsset("./textures/shell", whiteTex);
    woodTex  = TextureUtils::loadTextureAsset("./textures/wood", whiteTex);
}

void HarborRocketZone::update(float dt, float totalTime) {
    simTime = totalTime;
    propAngle += dt * 11.0f;
    boatBob = std::sin(totalTime * 2.1f) * 0.22f;
    beaconPulse = 0.65f + 0.35f * std::sin(totalTime * 3.8f);
    beaconAngle += dt * 1.4f;
    craneSwing = std::sin(totalTime * 1.2f) * 0.14f;

    // حركة الغواصة حول المرسى على مسار بيضوي ناعم (بعيدة عن غواصة BaseSeabed)
    float angle = totalTime * 0.40f;
    float rx = 11.0f;
    float rz = 4.0f;
    vec3 center = harborPos + vec3(0.0f, 3.0f, -10.0f);
    subPos = center + vec3(
        std::cos(angle) * rx,
        std::sin(totalTime * 1.5f) * 0.55f,
        std::sin(angle) * rz
    );
    float dx = -std::sin(angle) * rx;
    float dz =  std::cos(angle) * rz;
    subYaw = std::atan2(dx, dz);

    // حركة الصاروخ (صعود جيبي سلس -> توقف قصير بالقمة -> هبوط جيبي سلس)
    const float speedUp = 4.2f;
    const float speedDown = 3.6f;
    const float amp = 3.4f;
    const float freq = 1.75f;

    if (rocketState == RocketState::LAUNCHING) {
        rocketTime += dt;
        rocketHeight += speedUp * dt;
        rocketOffsetX = amp * std::sin(freq * rocketTime);
        float dxDt = amp * freq * std::cos(freq * rocketTime);
        rocketTiltZ = -std::atan2(dxDt, speedUp) * 0.72f;

        if (rocketHeight >= maxRocketHeight) {
            rocketHeight = maxRocketHeight;
            rocketState = RocketState::HOLD_TOP;
            holdTimer = 1.5f;
            std::cout << "[Rocket] Reached peak! Hovering before smooth landing..." << std::endl;
        }
    } else if (rocketState == RocketState::HOLD_TOP) {
        rocketTime += dt;
        holdTimer -= dt;
        rocketOffsetX = amp * std::sin(freq * rocketTime);
        rocketTiltZ *= 0.90f;

        if (holdTimer <= 0.0f) {
            rocketState = RocketState::RETURNING;
            std::cout << "[Rocket] Returning smoothly to launch pad..." << std::endl;
        }
    } else if (rocketState == RocketState::RETURNING) {
        rocketTime += dt;
        rocketHeight -= speedDown * dt;
        float heightRatio = glm::clamp(rocketHeight / maxRocketHeight, 0.0f, 1.0f);
        rocketOffsetX = (amp * heightRatio) * std::sin(freq * rocketTime);
        float dxDt = (amp * heightRatio) * freq * std::cos(freq * rocketTime);
        rocketTiltZ = std::atan2(dxDt, speedDown) * 0.45f * heightRatio;

        if (rocketHeight <= 0.0f) {
            rocketHeight = 0.0f;
            rocketOffsetX = 0.0f;
            rocketTiltZ = 0.0f;
            rocketTime = 0.0f;
            rocketState = RocketState::IDLE;
            std::cout << "[Rocket] Landed safely on launch pad! (Press P to launch again)" << std::endl;
        }
    }
}

void HarborRocketZone::onKeyPress(int key) {
    if (key == GLFW_KEY_P) {
        if (rocketState == RocketState::IDLE) {
            rocketState = RocketState::LAUNCHING;
            rocketTime = 0.0f;
            rocketHeight = 0.0f;
            rocketOffsetX = 0.0f;
            rocketTiltZ = 0.0f;
            launchSoundPending = true;
            std::cout << "[Rocket] Launching on smooth Sine Wave path!" << std::endl;
        }
    } else if (key == GLFW_KEY_O) {
        if (rocketState == RocketState::LAUNCHING || rocketState == RocketState::HOLD_TOP) {
            rocketState = RocketState::RETURNING;
            std::cout << "[Rocket] Manual smooth return started!" << std::endl;
        }
    }
}

void HarborRocketZone::registerCollisions(CollisionManager& cm) {
    cm.addBoxCenterSize(harborPos + vec3(-10.5f, 5.5f, 5.0f), vec3(3.4f, 11.0f, 3.4f), "harbor_lighthouse");
    cm.addBoxCenterSize(harborPos + vec3(3.8f, 3.0f, -0.5f), vec3(2.2f, 5.0f, 2.2f), "harbor_crane");
    cm.addBoxCenterSize(harborPos + vec3(-4.0f, 1.8f, 0.8f), vec3(3.2f, 2.0f, 2.2f), "harbor_crates");
    cm.addBoxCenterSize(padPos + vec3(0.0f, 1.2f, 0.0f), vec3(8.4f, 2.4f, 8.4f), "rocket_pad");
}

void HarborRocketZone::drawGround(Shader& shader) {
    mat4 m = translate(mat4(1.0f), harborPos + vec3(6.0f, 0.03f, 2.5f));
    applyMaterial(
        shader,
        m,
        TextureUtils::texColor(sandTex, vec4(0.76f, 0.68f, 0.46f, 1.0f), vec4(0.92f, 0.90f, 0.84f, 1.0f)),
        sandTex.id
    );
    floorMesh.draw();
}

void HarborRocketZone::drawPierDetails(Shader& shader) {
    vec4 woodLight(0.56f, 0.36f, 0.19f, 1.0f);
    vec4 woodMid(0.46f, 0.29f, 0.15f, 1.0f);
    vec4 woodDark(0.30f, 0.18f, 0.09f, 1.0f);
    vec4 ironColor(0.24f, 0.28f, 0.34f, 1.0f);

    // منصة الرصيف الخشبي بإكساء Texture حقيقي للخشب وإحداثيات UV (أبسط وأسرع ومطابق لمتطلبات الملف)
    vec4 woodTexCol = TextureUtils::texColor(woodTex, woodMid, vec4(1.0f));
    vec4 woodDarkTexCol = TextureUtils::texColor(woodTex, woodDark, vec4(0.72f, 0.62f, 0.54f, 1.0f));

    mat4 pierM = translate(mat4(1.0f), harborPos + vec3(-1.7f, 0.92f, 2.0f));
    applyMaterial(shader, pierM, woodTexCol, woodTex.id);
    pierBoxMesh.draw();

    // لسان رصيف إضافي نحو الزوارق بإكساء خشب
    mat4 armM = translate(mat4(1.0f), harborPos + vec3(4.5f, 0.92f, 8.4f));
    applyMaterial(shader, armM, woodTexCol, woodTex.id);
    dockArmMesh.draw();

    // أعمدة التثبيت الخشبية في الرمال
    for (float px : { -10.0f, -5.0f, 0.0f, 5.0f, 7.0f }) {
        for (float pz : { -1.5f, 5.5f }) {
            mat4 m = translate(mat4(1.0f), harborPos + vec3(px, 0.95f, pz));
            m = scale(m, vec3(0.56f, 2.3f, 0.56f));
            applyMaterial(shader, m, woodDarkTexCol, woodTex.id);
            cylMesh.draw();
        }
    }

    // سور/درابزين خشبي مواجه للطريق
    for (float rx = -9.0f; rx <= 6.0f; rx += 3.0f) {
        mat4 post = translate(mat4(1.0f), harborPos + vec3(rx, 1.55f, -1.5f));
        post = scale(post, vec3(0.24f, 1.1f, 0.24f));
        applyMaterial(shader, post, woodDarkTexCol, woodTex.id);
        boxMesh.draw();
    }
    mat4 rail = translate(mat4(1.0f), harborPos + vec3(-1.5f, 1.98f, -1.5f));
    rail = scale(rail, vec3(15.2f, 0.16f, 0.18f));
    applyMaterial(shader, rail, woodTexCol, woodTex.id);
    boxMesh.draw();

    // بوابة خشبية لمدخل الميناء (مواجهة للطريق z = 0)
    for (float gx : { -1.5f, 2.5f }) {
        mat4 gp = translate(mat4(1.0f), harborPos + vec3(gx, 2.85f, -1.5f));
        gp = scale(gp, vec3(0.36f, 3.8f, 0.36f));
        applyMaterial(shader, gp, woodDarkTexCol, woodTex.id);
        boxMesh.draw();
    }
    mat4 signBoard = translate(mat4(1.0f), harborPos + vec3(0.5f, 4.65f, -1.5f));
    signBoard = scale(signBoard, vec3(4.8f, 0.95f, 0.28f));
    applyMaterial(shader, signBoard, vec4(0.14f, 0.42f, 0.64f, 1.0f), whiteTex);
    boxMesh.draw();

    // مرابط حديدية للحبال (Bollards)
    for (float bx : { -8.0f, -3.0f, 2.0f, 6.4f }) {
        mat4 m = translate(mat4(1.0f), harborPos + vec3(bx, 1.48f, 5.2f));
        m = scale(m, vec3(0.40f, 0.85f, 0.40f));
        applyMaterial(shader, m, ironColor, whiteTex);
        cylMesh.draw();

        mat4 cap = translate(mat4(1.0f), harborPos + vec3(bx, 1.92f, 5.2f));
        cap = scale(cap, vec3(0.58f, 0.16f, 0.58f));
        applyMaterial(shader, cap, ironColor, whiteTex);
        cylMesh.draw();
    }

    // صناديق شحن ملوّنة
    struct Crate { vec3 off; vec3 sz; vec4 col; float rot; };
    const Crate crates[3] = {
        { vec3(-4.5f, 1.65f, 0.8f), vec3(1.2f, 1.2f, 1.2f), vec4(0.82f, 0.52f, 0.20f, 1.0f), 8.0f },
        { vec3(-3.1f, 1.55f, 1.0f), vec3(1.0f, 1.0f, 1.0f), vec4(0.18f, 0.56f, 0.72f, 1.0f), -18.0f },
        { vec3(-3.9f, 2.68f, 0.9f), vec3(0.95f, 0.95f, 0.95f), vec4(0.85f, 0.28f, 0.22f, 1.0f), 14.0f }
    };
    for (const auto& c : crates) {
        mat4 m = translate(mat4(1.0f), harborPos + c.off);
        m = rotate(m, radians(c.rot), vec3(0, 1, 0));
        m = scale(m, c.sz);
        applyMaterial(shader, m, c.col, whiteTex);
        boxMesh.draw();
    }

    // براميل زرقاء وحمراء
    for (int i = 0; i < 2; ++i) {
        mat4 b = translate(mat4(1.0f), harborPos + vec3(-6.2f + i * 0.95f, 1.62f, 0.9f));
        b = scale(b, vec3(0.75f, 1.1f, 0.75f));
        applyMaterial(shader, b, i == 0 ? vec4(0.16f, 0.44f, 0.78f, 1.0f) : vec4(0.86f, 0.26f, 0.18f, 1.0f), whiteTex);
        cylMesh.draw();
    }
}

void HarborRocketZone::drawLighthouse(Shader& shader) {
    vec3 base = harborPos + vec3(-10.5f, 0.0f, 5.0f);

    mat4 m = translate(mat4(1.0f), base + vec3(0.0f, 0.7f, 0.0f));
    m = scale(m, vec3(4.2f, 1.4f, 4.2f));
    applyMaterial(
        shader, m,
        TextureUtils::texColor(rockTex, vec4(0.36f, 0.34f, 0.32f, 1.0f), vec4(0.72f, 0.70f, 0.68f, 1.0f)),
        rockTex.id
    );
    cylMesh.draw();

    for (int i = 0; i < 4; ++i) {
        float y = 2.65f + i * 2.4f;
        float w = 2.8f - i * 0.22f;
        vec4 stripe = (i % 2 == 0) ? vec4(0.90f, 0.22f, 0.20f, 1.0f) : vec4(0.97f, 0.97f, 0.99f, 1.0f);
        m = translate(mat4(1.0f), base + vec3(0.0f, y, 0.0f));
        m = scale(m, vec3(w, 2.4f, w));
        applyMaterial(shader, m, stripe, whiteTex);
        cylMesh.draw();
    }

    m = translate(mat4(1.0f), base + vec3(0.0f, 11.15f, 0.0f));
    m = scale(m, vec3(3.15f, 0.35f, 3.15f));
    applyMaterial(shader, m, vec4(0.16f, 0.22f, 0.28f, 1.0f), whiteTex);
    cylMesh.draw();

    MaterialProps glowMat;
    glowMat.ambient = vec3(1.0f, 0.92f, 0.50f) * beaconPulse;
    glowMat.diffuse = vec3(1.0f, 0.96f, 0.65f);
    glowMat.specular = vec3(1.0f);
    glowMat.shininess = 80.0f;

    m = translate(mat4(1.0f), base + vec3(0.0f, 12.15f, 0.0f));
    m = scale(m, vec3(1.25f, 1.25f, 1.25f));
    applyMaterial(shader, m, vec4(1.0f, 0.96f, 0.58f, 1.0f), whiteTex, glowMat);
    sphereMesh.draw();

    m = translate(mat4(1.0f), base + vec3(0.0f, 13.75f, 0.0f));
    m = scale(m, vec3(2.9f, 1.85f, 2.9f));
    applyMaterial(shader, m, vec4(0.16f, 0.22f, 0.30f, 1.0f), whiteTex);
    coneMesh.draw();

    m = translate(mat4(1.0f), base + vec3(0.0f, 14.95f, 0.0f));
    m = scale(m, vec3(0.14f, 1.1f, 0.14f));
    applyMaterial(shader, m, vec4(0.85f, 0.88f, 0.92f, 1.0f), whiteTex);
    cylMesh.draw();
}

void HarborRocketZone::drawHarborCrane(Shader& shader) {
    vec3 base = harborPos + vec3(3.8f, 1.05f, -0.5f);
    vec4 craneYellow(0.96f, 0.72f, 0.10f, 1.0f);
    vec4 craneDark(0.22f, 0.26f, 0.32f, 1.0f);

    mat4 m = translate(mat4(1.0f), base + vec3(0.0f, 0.45f, 0.0f));
    m = scale(m, vec3(2.0f, 0.9f, 2.0f));
    applyMaterial(shader, m, craneDark, whiteTex);
    boxMesh.draw();

    m = translate(mat4(1.0f), base + vec3(0.0f, 3.6f, 0.0f));
    m = scale(m, vec3(0.65f, 5.8f, 0.65f));
    applyMaterial(shader, m, craneYellow, whiteTex);
    boxMesh.draw();

    mat4 arm = translate(mat4(1.0f), base + vec3(0.0f, 6.45f, 0.0f));
    arm = rotate(arm, craneSwing * 0.4f, vec3(0, 1, 0));
    mat4 boom = translate(arm, vec3(1.9f, 0.55f, 0.0f));
    boom = rotate(boom, radians(-18.0f), vec3(0, 0, 1));
    boom = scale(boom, vec3(5.2f, 0.45f, 0.45f));
    applyMaterial(shader, boom, craneYellow, whiteTex);
    boxMesh.draw();

    mat4 hang = translate(arm, vec3(3.9f, 1.1f, 0.0f));
    hang = rotate(hang, craneSwing, vec3(0, 0, 1));
    mat4 rope = translate(hang, vec3(0.0f, -1.6f, 0.0f));
    rope = scale(rope, vec3(0.10f, 3.2f, 0.10f));
    applyMaterial(shader, rope, vec4(0.15f, 0.15f, 0.18f, 1.0f), whiteTex);
    cylMesh.draw();

    mat4 load = translate(hang, vec3(0.0f, -3.55f, 0.0f));
    load = scale(load, vec3(1.1f, 0.9f, 1.1f));
    applyMaterial(shader, load, vec4(0.20f, 0.62f, 0.78f, 1.0f), whiteTex);
    boxMesh.draw();
}

void HarborRocketZone::drawBuoys(Shader& shader) {
    const vec3 offsets[3] = {
        vec3(-12.5f, 0.95f, 10.5f),
        vec3(11.5f, 0.95f, 10.0f),
        vec3(1.0f, 0.95f, 20.5f)
    };
    for (int i = 0; i < 3; ++i) {
        float bob = std::sin(simTime * 2.5f + i * 2.0f) * 0.25f;
        mat4 root = translate(mat4(1.0f), harborPos + offsets[i] + vec3(0.0f, bob, 0.0f));
        root = rotate(root, std::sin(simTime * 1.8f + i) * 0.12f, vec3(0, 0, 1));

        mat4 m = scale(root, vec3(1.0f, 1.0f, 1.0f));
        applyMaterial(shader, m, vec4(0.92f, 0.22f, 0.18f, 1.0f), whiteTex);
        cylMesh.draw();

        m = translate(root, vec3(0.0f, 0.75f, 0.0f));
        m = scale(m, vec3(0.62f, 0.55f, 0.62f));
        applyMaterial(shader, m, vec4(0.97f, 0.97f, 0.99f, 1.0f), whiteTex);
        cylMesh.draw();

        m = translate(root, vec3(0.0f, 1.15f, 0.0f));
        m = scale(m, vec3(0.28f, 0.28f, 0.28f));
        applyMaterial(shader, m, vec4(1.0f, 0.85f, 0.20f, 1.0f), whiteTex);
        sphereMesh.draw();
    }
}

void HarborRocketZone::drawSubmarine(Shader& shader) {
    // الغواصة الصفراء المطوّرة: أسطوانة + كرتين (مطابقة تماماً لجدول دليل المشروع)
    vec4 yellowHull(0.96f, 0.78f, 0.12f, 1.0f);
    vec4 redStripe(0.90f, 0.22f, 0.18f, 1.0f);
    vec4 darkTrim(0.18f, 0.24f, 0.30f, 1.0f);

    mat4 root = translate(mat4(1.0f), subPos);
    root = rotate(root, subYaw, vec3(0, 1, 0));

    mat4 m = rotate(root, radians(90.0f), vec3(1, 0, 0));
    m = scale(m, vec3(1.95f, 4.3f, 1.95f));
    applyMaterial(shader, m, yellowHull, whiteTex);
    cylMesh.draw();

    m = rotate(root, radians(90.0f), vec3(1, 0, 0));
    m = scale(m, vec3(2.02f, 0.75f, 2.02f));
    applyMaterial(shader, m, redStripe, whiteTex);
    cylMesh.draw();

    m = translate(root, vec3(0.0f, 0.0f, 2.1f));
    m = scale(m, vec3(1.95f, 1.95f, 1.95f));
    applyMaterial(shader, m, yellowHull, whiteTex);
    sphereMesh.draw();

    m = translate(root, vec3(0.0f, 0.0f, -2.1f));
    m = scale(m, vec3(1.88f, 1.88f, 1.88f));
    applyMaterial(shader, m, yellowHull, whiteTex);
    sphereMesh.draw();

    m = translate(root, vec3(0.0f, 1.15f, 0.15f));
    m = scale(m, vec3(0.95f, 1.1f, 1.55f));
    applyMaterial(shader, m, redStripe, whiteTex);
    cylMesh.draw();

    m = translate(root, vec3(0.0f, 2.1f, 0.25f));
    m = scale(m, vec3(0.14f, 0.95f, 0.14f));
    applyMaterial(shader, m, darkTrim, whiteTex);
    cylMesh.draw();

    for (float sx : { -1.2f, 1.2f }) {
        m = translate(root, vec3(sx, -0.05f, -0.95f));
        m = scale(m, vec3(0.95f, 0.14f, 0.9f));
        applyMaterial(shader, m, darkTrim, whiteTex);
        boxMesh.draw();
    }

    mat4 propRoot = translate(root, vec3(0.0f, 0.0f, -3.15f));
    propRoot = rotate(propRoot, propAngle, vec3(0, 0, 1));
    for (int i = 0; i < 2; ++i) {
        m = rotate(propRoot, radians(i * 90.0f), vec3(0, 0, 1));
        m = scale(m, vec3(1.5f, 0.22f, 0.12f));
        applyMaterial(shader, m, vec4(0.78f, 0.82f, 0.88f, 1.0f), whiteTex);
        boxMesh.draw();
    }
}

void HarborRocketZone::drawDockedBoats(Shader& shader) {
    // زورقين بتفاصيل أوضح بكثير (مقدمة مدبّبة + شريط + كابينة بنوافذ + مدخنة/علم + عجلة إنقاذ)
    struct BoatSpec { vec3 off; vec4 hull; vec4 stripe; float yawDeg; float phase; };
    const BoatSpec boats[2] = {
        { vec3(4.8f, 1.18f, 13.0f), vec4(0.14f, 0.44f, 0.80f, 1.0f), vec4(0.95f, 0.78f, 0.18f, 1.0f), 90.0f, 0.0f },
        { vec3(-4.2f, 1.15f, 8.6f), vec4(0.84f, 0.26f, 0.22f, 1.0f), vec4(0.97f, 0.97f, 0.99f, 1.0f), -68.0f, 1.8f }
    };

    vec4 deckWood(0.70f, 0.48f, 0.26f, 1.0f);
    vec4 cabinWhite(0.96f, 0.97f, 0.99f, 1.0f);
    vec4 windowBlue(0.20f, 0.64f, 0.86f, 1.0f);
    vec4 darkMetal(0.20f, 0.24f, 0.30f, 1.0f);

    for (const auto& b : boats) {
        float bob = std::sin(simTime * 2.1f + b.phase) * 0.20f;
        mat4 root = translate(mat4(1.0f), harborPos + b.off + vec3(0.0f, bob, 0.0f));
        root = rotate(root, radians(b.yawDeg), vec3(0, 1, 0));
        root = rotate(root, std::sin(simTime * 1.5f + b.phase) * 0.05f, vec3(0, 0, 1));

        // جسم القارب الرئيسي
        mat4 m = scale(root, vec3(2.35f, 0.95f, 4.4f));
        applyMaterial(shader, m, b.hull, whiteTex);
        boxMesh.draw();

        // شريط لوني جانبي بارز يعطي طابع القارب
        m = translate(root, vec3(0.0f, 0.22f, 0.0f));
        m = scale(m, vec3(2.44f, 0.20f, 4.48f));
        applyMaterial(shader, m, b.stripe, whiteTex);
        boxMesh.draw();

        // سطح خشبي فوق الهيكل
        m = translate(root, vec3(0.0f, 0.50f, -0.05f));
        m = scale(m, vec3(2.05f, 0.14f, 4.1f));
        applyMaterial(shader, m, TextureUtils::texColor(woodTex, deckWood, vec4(1.0f)), woodTex.id);
        boxMesh.draw();

        // مقدمة مدبّبة واضحة للقارب (Bow)
        m = translate(root, vec3(0.0f, 0.02f, 3.0f));
        m = rotate(m, radians(90.0f), vec3(1, 0, 0));
        m = scale(m, vec3(2.35f, 1.95f, 1.05f));
        applyMaterial(shader, m, b.hull, whiteTex);
        coneMesh.draw();

        // كابينة القيادة البيضاء مع سقف أزرق غامق
        m = translate(root, vec3(0.0f, 1.15f, -0.45f));
        m = scale(m, vec3(1.62f, 1.25f, 2.05f));
        applyMaterial(shader, m, cabinWhite, whiteTex);
        boxMesh.draw();

        m = translate(root, vec3(0.0f, 1.82f, -0.45f));
        m = scale(m, vec3(1.80f, 0.18f, 2.25f));
        applyMaterial(shader, m, darkMetal, whiteTex);
        boxMesh.draw();

        // شريط نوافذ أمامية وجانبية للكابينة
        m = translate(root, vec3(0.0f, 1.28f, -0.45f));
        m = scale(m, vec3(1.68f, 0.42f, 1.85f));
        applyMaterial(shader, m, windowBlue, whiteTex);
        boxMesh.draw();

        m = translate(root, vec3(0.0f, 1.28f, 0.58f));
        m = scale(m, vec3(1.18f, 0.42f, 0.10f));
        applyMaterial(shader, m, windowBlue, whiteTex);
        boxMesh.draw();

        // مدخنة قارب لطيفة (Tugboat stack) فوق الكابينة
        m = translate(root, vec3(0.0f, 2.28f, -0.95f));
        m = scale(m, vec3(0.48f, 0.85f, 0.48f));
        applyMaterial(shader, m, vec4(0.92f, 0.30f, 0.18f, 1.0f), whiteTex);
        cylMesh.draw();

        m = translate(root, vec3(0.0f, 2.66f, -0.95f));
        m = scale(m, vec3(0.54f, 0.18f, 0.54f));
        applyMaterial(shader, m, darkMetal, whiteTex);
        cylMesh.draw();

        // سارية وعلم ملوّن بالمقدمة
        m = translate(root, vec3(0.0f, 2.35f, 0.15f));
        m = scale(m, vec3(0.11f, 1.25f, 0.11f));
        applyMaterial(shader, m, darkMetal, whiteTex);
        cylMesh.draw();

        m = translate(root, vec3(0.32f, 2.75f, 0.15f));
        m = scale(m, vec3(0.62f, 0.36f, 0.06f));
        applyMaterial(shader, m, b.stripe, whiteTex);
        boxMesh.draw();

        // طوق نجاة أحمر على جانب القارب
        m = translate(root, vec3(1.22f, 0.25f, -0.8f));
        m = rotate(m, radians(90.0f), vec3(0, 0, 1));
        m = scale(m, vec3(0.52f, 0.12f, 0.52f));
        applyMaterial(shader, m, vec4(0.95f, 0.24f, 0.18f, 1.0f), whiteTex);
        cylMesh.draw();
    }
}

void HarborRocketZone::drawRocketPad(Shader& shader) {
    mat4 m = translate(mat4(1.0f), padPos + vec3(0.0f, 0.4f, 0.0f));
    m = scale(m, vec3(8.6f, 0.8f, 8.6f));
    applyMaterial(
        shader, m,
        TextureUtils::texColor(shellTex, vec4(0.32f, 0.36f, 0.40f, 1.0f), vec4(0.56f, 0.60f, 0.64f, 1.0f)),
        shellTex.id
    );
    boxMesh.draw();

    m = translate(mat4(1.0f), padPos + vec3(0.0f, 0.95f, 0.0f));
    m = scale(m, vec3(6.2f, 0.35f, 6.2f));
    applyMaterial(shader, m, vec4(0.22f, 0.25f, 0.30f, 1.0f), whiteTex);
    cylMesh.draw();

    m = translate(mat4(1.0f), padPos + vec3(0.0f, 1.18f, 0.0f));
    m = scale(m, vec3(4.6f, 0.14f, 4.6f));
    applyMaterial(shader, m, vec4(0.96f, 0.72f, 0.12f, 1.0f), whiteTex);
    cylMesh.draw();

    vec3 gantryBase = padPos + vec3(-3.6f, 0.8f, 0.0f);
    m = translate(mat4(1.0f), gantryBase + vec3(0.0f, 6.6f, 0.0f));
    m = scale(m, vec3(0.92f, 13.2f, 0.92f));
    applyMaterial(shader, m, vec4(0.86f, 0.22f, 0.18f, 1.0f), whiteTex);
    boxMesh.draw();

    for (float hy : { 3.8f, 7.6f, 11.2f }) {
        m = translate(mat4(1.0f), gantryBase + vec3(1.55f, hy, 0.0f));
        m = scale(m, vec3(3.1f, 0.30f, 0.50f));
        applyMaterial(shader, m, vec4(0.92f, 0.94f, 0.97f, 1.0f), whiteTex);
        boxMesh.draw();
    }
}

void HarborRocketZone::drawRocket(Shader& shader, bool transparentPass) {
    vec3 pos = padPos + vec3(rocketOffsetX, 4.4f + rocketHeight, 0.0f);
    mat4 root = translate(mat4(1.0f), pos);
    root = rotate(root, rocketTiltZ, vec3(0, 0, 1));

    if (!transparentPass) {
        mat4 m = scale(root, vec3(2.0f, 6.4f, 2.0f));
        applyMaterial(shader, m, vec4(0.96f, 0.97f, 0.99f, 1.0f), whiteTex);
        cylMesh.draw();

        m = translate(root, vec3(0.0f, 2.3f, 0.0f));
        m = scale(m, vec3(2.06f, 0.65f, 2.06f));
        applyMaterial(shader, m, vec4(0.90f, 0.18f, 0.18f, 1.0f), whiteTex);
        cylMesh.draw();

        m = translate(root, vec3(0.0f, -1.0f, 0.0f));
        m = scale(m, vec3(2.06f, 0.55f, 2.06f));
        applyMaterial(shader, m, vec4(0.14f, 0.45f, 0.85f, 1.0f), whiteTex);
        cylMesh.draw();

        m = translate(root, vec3(0.0f, 0.9f, 1.0f));
        m = scale(m, vec3(0.85f, 0.85f, 0.35f));
        applyMaterial(shader, m, vec4(0.28f, 0.78f, 0.95f, 1.0f), whiteTex);
        sphereMesh.draw();

        m = translate(root, vec3(0.0f, 4.45f, 0.0f));
        m = scale(m, vec3(2.02f, 2.5f, 2.02f));
        applyMaterial(shader, m, vec4(0.92f, 0.22f, 0.18f, 1.0f), whiteTex);
        coneMesh.draw();

        for (int i = 0; i < 4; ++i) {
            mat4 fin = rotate(root, radians(i * 90.0f), vec3(0, 1, 0));
            fin = translate(fin, vec3(1.22f, -2.05f, 0.0f));
            fin = scale(fin, vec3(0.98f, 2.2f, 0.18f));
            applyMaterial(shader, fin, vec4(0.88f, 0.20f, 0.18f, 1.0f), whiteTex);
            boxMesh.draw();
        }

        m = translate(root, vec3(0.0f, -3.45f, 0.0f));
        m = scale(m, vec3(1.30f, 0.72f, 1.30f));
        applyMaterial(shader, m, vec4(0.20f, 0.22f, 0.26f, 1.0f), whiteTex);
        cylMesh.draw();
    } else if (rocketState != RocketState::IDLE) {
        float thrustScale = (rocketState == RocketState::LAUNCHING) ? 1.25f : 0.72f;
        float flicker = 1.0f + 0.25f * std::sin(simTime * 36.0f);
        vec4 flameColor = (rocketState == RocketState::RETURNING)
            ? vec4(0.35f, 0.85f, 1.0f, 0.78f)
            : vec4(1.0f, 0.56f, 0.10f, 0.82f);

        mat4 flame = translate(root, vec3(0.0f, -4.65f, 0.0f));
        flame = rotate(flame, radians(180.0f), vec3(1, 0, 0));
        flame = scale(flame, vec3(1.18f, 2.6f * thrustScale * flicker, 1.18f));
        applyMaterial(shader, flame, flameColor, whiteTex);
        coneMesh.draw();

        for (int i = 0; i < 5; ++i) {
            float offset = (i + 1) * 1.35f;
            mat4 puff = translate(root, vec3(std::sin(simTime * 10.0f + i) * 0.5f, -5.2f - offset, 0.0f));
            float s = 0.80f + i * 0.36f;
            puff = scale(puff, vec3(s, s, s));
            applyMaterial(shader, puff, vec4(0.86f, 0.94f, 1.0f, 0.28f), whiteTex);
            sphereMesh.draw();
        }
    }
}

void HarborRocketZone::drawOpaque(Shader& shader) {
    drawGround(shader);
    drawPierDetails(shader);
    drawLighthouse(shader);
    drawHarborCrane(shader);
    drawBuoys(shader);
    drawSubmarine(shader);
    drawDockedBoats(shader);
    drawRocketPad(shader);
    drawRocket(shader, false);
}

void HarborRocketZone::drawTransparent(Shader& shader) {
    MaterialProps glassMat;
    glassMat.specular = vec3(0.95f);
    glassMat.shininess = 96.0f;

    vec3 lampCenter = harborPos + vec3(-10.5f, 11.4f, 5.0f);
    mat4 lm = translate(mat4(1.0f), lampCenter);
    lm = scale(lm, vec3(2.2f, 2.0f, 2.2f));
    applyMaterial(shader, lm, vec4(0.70f, 0.92f, 1.0f, 0.28f), whiteTex, glassMat);
    hemiMesh.draw();

    mat4 beam = translate(mat4(1.0f), harborPos + vec3(-10.5f, 12.15f, 5.0f));
    beam = rotate(beam, beaconAngle, vec3(0, 1, 0));
    beam = translate(beam, vec3(5.2f, 0.0f, 0.0f));
    beam = rotate(beam, radians(90.0f), vec3(0, 0, 1));
    beam = scale(beam, vec3(2.6f, 9.5f, 2.6f));
    applyMaterial(shader, beam, vec4(1.0f, 0.95f, 0.55f, 0.14f), whiteTex);
    coneMesh.draw();

    mat4 root = translate(mat4(1.0f), subPos);
    root = rotate(root, subYaw, vec3(0, 1, 0));
    mat4 m = translate(root, vec3(0.0f, 0.65f, 2.3f));
    m = scale(m, vec3(1.08f, 1.08f, 1.08f));
    applyMaterial(shader, m, vec4(0.55f, 0.90f, 1.0f, 0.38f), whiteTex, glassMat);
    hemiMesh.draw();

    drawRocket(shader, true);
}


#include "libs/glad_loader_docs.h"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <learnopengl/shader_m.h>
#include "stb_image.h"

#include <iostream>
#include <memory>
#include <vector>
#include <cmath>

#include "core/TextureUtils.h"
#include "core/Mesh.h"
#include "core/Collision.h"
#include "core/SceneObject.h"
#include "core/CameraController.h"

#include "zones/HousesZone.h"
#include "zones/RestaurantZone.h"
#include "zones/AmusementZone.h"

using namespace std;
using namespace glm;

int SCR_WIDTH = 1280;
int SCR_HEIGHT = 720;

CameraController camCtrl(vec3(24.0f, 3.2f, 7.0f));

CollisionManager collisionMgr;

vector<unique_ptr<SceneObject>> zones;

float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;

bool firstMouse = true;
bool flashlightOn = false;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);


// =====================================================
// أرضية البحر والمركبة
// =====================================================

class BaseSeabed : public SceneObject {
public:

    Mesh seabed;
    Mesh road;
    Mesh boatBody;
    Mesh boatDome;

    GLuint whiteTex = 0;

    TexAsset sandTex;
    TexAsset roadTex;

    vec3 boatPos = vec3(0.0f, 2.5f, 28.0f);
    vec3 boatDir = vec3(1.0f, 0.0f, 0.0f);

    void init(GLuint defaultWhiteTex) override {

        whiteTex = defaultWhiteTex;

        seabed = Mesh::createPlane(160.0f, 160.0f, 24.0f);

        road = Mesh::createBox(5.0f, 0.08f, 5.0f, 1.5f);

        boatBody = Mesh::createCylinder(0.8f, 0.8f, 3.2f, 16);

        boatDome = Mesh::createSphere(0.75f, 16, 12, true);

        sandTex = TextureUtils::loadTextureAsset(
            "./textures/sand", whiteTex
        );

        roadTex = TextureUtils::loadTextureAsset(
            "./textures/road", whiteTex
        );
    }

    void update(float dt, float t) override {

        float angle = t * 0.35f;

        float r = 18.0f;

        boatPos = vec3(
            cos(angle) * r,
            2.5f,
            32.0f + sin(angle) * 8.0f
        );

        boatDir = normalize(
            vec3(
                -sin(angle) * r,
                0.0f,
                cos(angle) * 8.0f
            )
        );
    }

    void drawOpaque(Shader& shader) override {

        applyMaterial(
            shader,
            mat4(1.0f),
            TextureUtils::texColor(
                sandTex,
                vec4(0.82f, 0.74f, 0.52f, 1.0f)
            ),
            sandTex.id
        );

        seabed.draw();

        mat4 m;

        vec4 roadCol = TextureUtils::texColor(
            roadTex,
            vec4(0.35f, 0.38f, 0.42f, 1.0f),
            vec4(0.62f, 0.64f, 0.68f, 1.0f)
        );

        for (float rx = -52.5f; rx <= 52.5f; rx += 5.0f) {

            m = translate(
                mat4(1.0f),
                vec3(rx, 0.04f, 0.0f)
            );

            applyMaterial(shader, m, roadCol, roadTex.id);

            road.draw();
        }

        float yaw = atan2(boatDir.x, boatDir.z);

        m = translate(
            mat4(1.0f),
            boatPos - vec3(0.0f, 0.9f, 0.0f)
        );

        m = rotate(m, yaw, vec3(0, 1, 0));

        m = rotate(m, radians(90.0f), vec3(1, 0, 0));

        applyMaterial(
            shader,
            m,
            vec4(0.95f, 0.80f, 0.15f, 1.0f),
            whiteTex
        );

        boatBody.draw();
    }

    void drawTransparent(Shader& shader) override {

        MaterialProps glassMat;

        glassMat.specular = vec3(0.95f);

        glassMat.shininess = 96.0f;

        mat4 m = translate(
            mat4(1.0f),
            boatPos - vec3(0.0f, 0.25f, 0.0f)
        );


applyMaterial(
            shader,
            m,
            vec4(0.6f, 0.9f, 1.0f, 0.35f),
            whiteTex,
            glassMat
        );

        boatDome.draw();
    }
};


// =====================================================
// الإضاءة
// =====================================================

void setupLighting(
    Shader& shader,
    const HousesZone* housesPtr,
    const RestaurantZone* restPtr
) {

    shader.setVec3(
        "dirLight.direction",
        vec3(-0.3f, -1.0f, -0.25f)
    );

    shader.setVec3(
        "dirLight.ambient",
        vec3(0.30f, 0.42f, 0.50f)
    );

    shader.setVec3(
        "dirLight.diffuse",
        vec3(0.65f, 0.82f, 0.92f)
    );

    shader.setVec3(
        "dirLight.specular",
        vec3(0.50f, 0.65f, 0.75f)
    );

    vec3 pPos[4] = {

        vec3(-25.0f, 7.5f, -3.2f),

        housesPtr
            ? housesPtr->getInteriorLampPos()
            : vec3(-18.0f, 4.2f, -13.0f),

        restPtr
            ? restPtr->getInteriorLampPos()
            : vec3(24.0f, 4.1f, -12.5f),

        restPtr
            ? restPtr->getPlazaLampPos()
            : vec3(17.5f, 7.2f, -3.5f)
    };

    bool houseLamp = housesPtr
        ? housesPtr->isInteriorLampOn()
        : true;

    bool restLamp = restPtr
        ? restPtr->isInteriorLampOn()
        : true;

    vec3 pCol[4] = {

        vec3(1.0f, 0.92f, 0.72f),

        houseLamp
            ? vec3(1.0f, 0.90f, 0.65f)
            : vec3(0.0f),

        restLamp
            ? vec3(1.0f, 0.95f, 0.78f)
            : vec3(0.0f),

        vec3(1.0f, 0.95f, 0.82f)
    };

    shader.setInt("numPointLights", 4);

    for (int i = 0; i < 4; ++i) {

        string base = "pointLights[" + to_string(i) + "].";

        shader.setVec3(base + "position", pPos[i]);

        shader.setVec3(base + "ambient", pCol[i] * 0.18f);

        shader.setVec3(base + "diffuse", pCol[i] * 0.95f);

        shader.setVec3(base + "specular", pCol[i]);

        shader.setFloat(base + "constant", 1.0f);

        shader.setFloat(base + "linear", 0.06f);

        shader.setFloat(base + "quadratic", 0.015f);
    }

    shader.setInt(
        "spotLight.enabled",
        flashlightOn ? 1 : 0
    );

    shader.setVec3(
        "spotLight.position",
        camCtrl.getPosition()
    );

    shader.setVec3(
        "spotLight.direction",
        camCtrl.getFront()
    );

    shader.setFloat(
        "spotLight.cutOff",
        cos(radians(14.0f))
    );

    shader.setFloat(
        "spotLight.outerCutOff",
        cos(radians(22.0f))
    );

    shader.setFloat("spotLight.constant", 1.0f);

    shader.setFloat("spotLight.linear", 0.045f);

    shader.setFloat("spotLight.quadratic", 0.0075f);

    shader.setVec3("spotLight.ambient", vec3(0.05f));

    shader.setVec3(
        "spotLight.diffuse",
        vec3(1.0f, 0.98f, 0.85f)
    );

    shader.setVec3("spotLight.specular", vec3(1.0f));

    shader.setInt("enableFog", 1);

    shader.setVec3(
        "fogColor",
        vec3(0.04f, 0.28f, 0.44f)
    );

    shader.setFloat("fogStart", 28.0f);

    shader.setFloat("fogEnd", 135.0f);
}


// =====================================================
// Main
// =====================================================

int main() {

    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);

    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    glfwWindowHint(GLFW_STENCIL_BITS, 8);

    GLFWwindow* window = glfwCreateWindow(
        SCR_WIDTH,
        SCR_HEIGHT,
        "Underwater City - Bikini Bottom Project",
        NULL,
        NULL
    );

    if (!window) {

        cout << "Failed to create GLFW window" << endl;

        glfwTerminate();

        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(
        window,
        framebuffer_size_callback
    );

    glfwSetCursorPosCallback(
        window,
        mouse_callback
    );

    glfwSetScrollCallback(
        window,
        scroll_callback
    );

glfwSetKeyCallback(
        window,
        key_callback
    );

    glfwSetInputMode(
        window,
        GLFW_CURSOR,
        GLFW_CURSOR_DISABLED
    );

    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    stbi_set_flip_vertically_on_load(true);

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    Shader allShader(
        "./shaders/vs/L6.vs",
        "./shaders/fs/L6.fs"
    );

    allShader.use();

    allShader.setInt("textureSample", 0);

    GLuint whiteTex = TextureUtils::createWhiteTexture();

    camCtrl.orbitTarget = vec3(3.0f, 4.0f, -12.0f);

    camCtrl.orbitDistance = 52.0f;


    // =================================================
    // تسجيل مناطق المدينة
    // =================================================

    auto seabedZone = make_unique<BaseSeabed>();

    BaseSeabed* seabedPtr = seabedZone.get();

    zones.push_back(move(seabedZone));


    auto housesZone = make_unique<HousesZone>();

    HousesZone* housesPtr = housesZone.get();

    zones.push_back(move(housesZone));


    auto restZone = make_unique<RestaurantZone>();

    RestaurantZone* restPtr = restZone.get();

    zones.push_back(move(restZone));


    // منطقة الملاهي والترفيه وشعب المرجان
    auto amusementZone = make_unique<AmusementZone>();

    AmusementZone* amusementPtr = amusementZone.get();

    zones.push_back(move(amusementZone));


    // تهيئة جميع المناطق وتسجيل التصادمات
    for (auto& z : zones) {

        z->init(whiteTex);

        z->registerCollisions(collisionMgr);
    }


    cout << "=== Controls ===" << endl;

    cout << "1: Free Roam | 2: Orbit | 3: Driver's Seat | F: Flashlight" << endl;

    cout << "Houses:     E = Pineapple Door | L = Pineapple Lamp" << endl;

    cout << "Restaurant: R = Double Doors | T = Curtains | K = Restaurant Lamp" << endl;

    cout << "Amusement:  M = Pause / Resume Rides" << endl;


    // =================================================
    // حلقة التشغيل والرسم
    // =================================================

    while (!glfwWindowShouldClose(window)) {

        float currentFrame = static_cast<float>(glfwGetTime());

        deltaTime = currentFrame - lastFrame;

        lastFrame = currentFrame;

        camCtrl.processKeyboard(
            window,
            deltaTime,
            collisionMgr
        );

        // تحديث حركة المناطق
        for (auto& z : zones) {

            z->update(deltaTime, currentFrame);
        }

        camCtrl.setDriverTransform(
            seabedPtr->boatPos + vec3(0.0f, 0.7f, 0.0f),
            seabedPtr->boatDir
        );

        glClearColor(
            0.04f,
            0.28f,
            0.44f,
            1.0f
        );

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT |
            GL_STENCIL_BUFFER_BIT
        );

        allShader.use();

        glActiveTexture(GL_TEXTURE0);

        mat4 projection = perspective(
            radians(45.0f),
            (float)SCR_WIDTH / (float)SCR_HEIGHT,
            0.1f,
            240.0f
        );

        mat4 view = camCtrl.getViewMatrix();

        allShader.setMat4("projection", projection);

        allShader.setMat4("view", view);

        allShader.setVec3(
            "viewPos",
            camCtrl.getPosition()
        );

        setupLighting(
            allShader,
            housesPtr,
            restPtr
        );


        // رسم الأجسام المعتمة
        glDepthMask(GL_TRUE);

        for (auto& z : zones) {

            z->drawOpaque(allShader);
        }


        // رسم المرايا وانعكاساتها
        for (auto& z : zones) {

            z->drawMirror(
                allShader,
                camCtrl.getPosition()
            );
        }


        // رسم الأجسام الشفافة
        glDepthMask(GL_FALSE);

        for (auto& z : zones) {

            z->drawTransparent(allShader);
        }

        glDepthMask(GL_TRUE);

        glfwSwapBuffers(window);

        glfwPollEvents();
    }

    glfwTerminate();


return 0;
}


// =====================================================
// أحداث لوحة المفاتيح
// =====================================================

void key_callback(
    GLFWwindow* window,
    int key,
    int scancode,
    int action,
    int mods
) {

    if (action != GLFW_PRESS)
        return;

    if (key == GLFW_KEY_ESCAPE) {

        glfwSetWindowShouldClose(window, true);
    }

    else if (key == GLFW_KEY_1) {

        camCtrl.setMode(CameraMode::FREE_ROAM);
    }

    else if (key == GLFW_KEY_2) {

        camCtrl.setMode(CameraMode::ORBIT);
    }

    else if (key == GLFW_KEY_3) {

        camCtrl.setMode(CameraMode::DRIVERS_SEAT);
    }

    else if (key == GLFW_KEY_F) {

        flashlightOn = !flashlightOn;
    }

    else {

        for (auto& z : zones) {

            z->onKeyPress(key);
        }
    }
}


// =====================================================
// حركة الماوس
// =====================================================

void mouse_callback(
    GLFWwindow* window,
    double xposIn,
    double yposIn
) {

    float xpos = static_cast<float>(xposIn);

    float ypos = static_cast<float>(yposIn);

    if (firstMouse) {

        lastX = xpos;

        lastY = ypos;

        firstMouse = false;
    }

    float xoffset = xpos - lastX;

    float yoffset = lastY - ypos;

    lastX = xpos;

    lastY = ypos;

    camCtrl.processMouse(xoffset, yoffset);
}


// =====================================================
// عجلة الماوس
// =====================================================

void scroll_callback(
    GLFWwindow* window,
    double xoffset,
    double yoffset
) {

    camCtrl.processScroll(
        static_cast<float>(yoffset)
    );
}


// =====================================================
// تغيير حجم النافذة
// =====================================================

void framebuffer_size_callback(
    GLFWwindow* window,
    int width,
    int height
) {

    SCR_WIDTH = width > 0 ? width : 1;

    SCR_HEIGHT = height > 0 ? height : 1;

    glViewport(
        0,
        0,
        SCR_WIDTH,
        SCR_HEIGHT
    );
}

#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <iostream>
#include <string>
#include <vector>
#include "stb_image.h"

struct TexAsset {
    GLuint id = 0;
    bool loaded = false;
};

namespace TextureUtils {

inline GLuint createWhiteTexture() {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    unsigned char white[4] = { 255, 255, 255, 255 };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}

inline GLuint loadTexture(const std::string& path, GLuint wrap = GL_REPEAT, GLuint filter = GL_LINEAR) {
    int width, height, nrChannels;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
    if (!data) return 0;

    GLenum format = GL_RGB;
    if (nrChannels == 1) format = GL_RED;
    else if (nrChannels == 3) format = GL_RGB;
    else if (nrChannels == 4) format = GL_RGBA;

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

    stbi_image_free(data);
    return tex;
}

// يبحث تلقائياً عن .jpg أو .png أو .jpeg أو .jfif وإذا لم يجدها يستخدم اللون الاحتياطي
inline TexAsset loadTextureAsset(const std::string& basePath, GLuint fallbackWhiteTex) {
    const std::vector<std::string> exts = { ".jpg", ".png", ".jpeg", ".jfif" };
    for (const auto& ext : exts) {
        std::string fullPath = basePath + ext;
        GLuint tex = loadTexture(fullPath);
        if (tex != 0) {
            std::cout << "[Texture] Loaded: " << fullPath << std::endl;
            return { tex, true };
        }
    }
    std::cout << "[Texture] Using fallback color for: " << basePath << std::endl;
    return { fallbackWhiteTex, false };
}

// إذا الصورة محمّلة يرجع لون التفتيح، وإذا غير محمّلة يرجع اللون الكرتوني
inline glm::vec4 texColor(const TexAsset& tex, const glm::vec4& fallbackColor, const glm::vec4& tint = glm::vec4(1.0f)) {
    return tex.loaded ? tint : fallbackColor;
}

}

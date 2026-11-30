#include "Renderer.h"

#include "Animation.h"
#include "Camera.h"
#include "CashInteraction.h"
#include "Payment.h"
#include "HeldDrink.h"
#include "SceneOptions.h"
#include "StaffMode.h"
#include "CampusLayout.h"
#include "StudentCrowd.h"
#include <glm/gtc/quaternion.hpp>

#include "VendingMachine.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
    static const std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.$-/";
    static const std::array<std::array<int, 7>, 40> glyphs{{
        {{14,17,17,31,17,17,17}},{{30,17,17,30,17,17,30}},
        {{14,17,16,16,16,17,14}},{{30,17,17,17,17,17,30}},
        {{31,16,16,30,16,16,31}},{{31,16,16,30,16,16,16}},
        {{14,17,16,23,17,17,14}},{{17,17,17,31,17,17,17}},
        {{31,4,4,4,4,4,31}},{{7,2,2,2,18,18,12}},
        {{17,18,20,24,20,18,17}},{{16,16,16,16,16,16,31}},
        {{17,27,21,21,17,17,17}},{{17,25,21,19,17,17,17}},
        {{14,17,17,17,17,17,14}},{{30,17,17,30,16,16,16}},
        {{14,17,17,17,21,18,13}},{{30,17,17,30,20,18,17}},
        {{15,16,16,14,1,1,30}},{{31,4,4,4,4,4,4}},
        {{17,17,17,17,17,17,14}},{{17,17,17,17,17,10,4}},
        {{17,17,17,21,21,21,10}},{{17,17,10,4,10,17,17}},
        {{17,17,10,4,4,4,4}},{{31,1,2,4,8,16,31}},
        {{14,17,19,21,25,17,14}},{{4,12,4,4,4,4,14}},
        {{14,17,1,2,4,8,31}},{{30,1,1,14,1,1,30}},
        {{2,6,10,18,31,2,2}},{{31,16,16,30,1,1,30}},
        {{14,16,16,30,17,17,14}},{{31,1,2,4,8,8,8}},
        {{14,17,17,14,17,17,14}},{{14,17,17,15,1,1,14}},
        {{0,0,0,0,0,6,6}},{{4,15,20,14,5,30,4}},
        {{0,0,0,31,0,0,0}},{{1,1,2,4,8,16,16}}
    }};

struct Face {
    std::array<int, 4> corners;
    glm::vec3 normal;
};

constexpr std::array<glm::vec3, 8> cubeCorners{{
    {-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f},
    {0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f},
    {-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f},
    {0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f},
}};

constexpr std::array<Face, 6> cubeFaces{{
    {{{4, 5, 6, 7}}, {0.0f, 0.0f, 1.0f}},
    {{{1, 0, 3, 2}}, {0.0f, 0.0f, -1.0f}},
    {{{0, 4, 7, 3}}, {-1.0f, 0.0f, 0.0f}},
    {{{5, 1, 2, 6}}, {1.0f, 0.0f, 0.0f}},
    {{{3, 7, 6, 2}}, {0.0f, 1.0f, 0.0f}},
    {{{0, 1, 5, 4}}, {0.0f, -1.0f, 0.0f}},
}};

void appendVertex(std::vector<float>& data, const glm::vec3& position,
                  const glm::vec3& normal) {
    data.insert(data.end(), {position.x, position.y, position.z,
                             normal.x, normal.y, normal.z});
}

std::pair<GLint, GLint> appendCylinder(std::vector<float>& data, float bottomRadius,
                                       float topRadius, int segments) {
    const GLint first = static_cast<GLint>(data.size() / 6);
    for (int i = 0; i < segments; ++i) {
        const float a0 = glm::two_pi<float>() * static_cast<float>(i) /
                         static_cast<float>(segments);
        const float a1 = glm::two_pi<float>() * static_cast<float>(i + 1) /
                         static_cast<float>(segments);
        const glm::vec3 bottom0{bottomRadius * std::cos(a0), -0.5f,
                                bottomRadius * std::sin(a0)};
        const glm::vec3 bottom1{bottomRadius * std::cos(a1), -0.5f,
                                bottomRadius * std::sin(a1)};
        const glm::vec3 top0{topRadius * std::cos(a0), 0.5f,
                             topRadius * std::sin(a0)};
        const glm::vec3 top1{topRadius * std::cos(a1), 0.5f,
                             topRadius * std::sin(a1)};
        const glm::vec3 normal0 =
            glm::normalize(glm::vec3(std::cos(a0), bottomRadius - topRadius,
                                     std::sin(a0)));
        const glm::vec3 normal1 =
            glm::normalize(glm::vec3(std::cos(a1), bottomRadius - topRadius,
                                     std::sin(a1)));
        appendVertex(data, bottom0, normal0);
        appendVertex(data, top0, normal0);
        appendVertex(data, top1, normal1);
        appendVertex(data, bottom0, normal0);
        appendVertex(data, top1, normal1);
        appendVertex(data, bottom1, normal1);

        appendVertex(data, {0.0f, -0.5f, 0.0f}, {0.0f, -1.0f, 0.0f});
        appendVertex(data, bottom1, {0.0f, -1.0f, 0.0f});
        appendVertex(data, bottom0, {0.0f, -1.0f, 0.0f});
        appendVertex(data, {0.0f, 0.5f, 0.0f}, {0.0f, 1.0f, 0.0f});
        appendVertex(data, top0, {0.0f, 1.0f, 0.0f});
        appendVertex(data, top1, {0.0f, 1.0f, 0.0f});
    }
    return {first, static_cast<GLint>(data.size() / 6) - first};
}
}

Renderer::Renderer(const std::string& shaderDirectory) {
    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, shaderDirectory + "/vertex.glsl");
    const GLuint fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, shaderDirectory + "/fragment.glsl");
    program_ = glCreateProgram();
    glAttachShader(program_, vertexShader);
    glAttachShader(program_, fragmentShader);
    glLinkProgram(program_);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLint logLength = 0;
        glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetProgramInfoLog(program_, logLength, nullptr, log.data());
        glDeleteProgram(program_);
        program_ = 0;
        throw std::runtime_error("Shader program link failed: " + log);
    }

    campusFrameLocation_ = glGetUniformLocation(program_, "uCampusFrame");
    skyLocation_ = glGetUniformLocation(program_, "uSky");
    floorLocation_ = glGetUniformLocation(program_, "uFloor");
    reflectionPassLocation_ = glGetUniformLocation(program_, "uReflectionPass");
    wireframeLocation_ = glGetUniformLocation(program_, "uWireframe");
    textureEnabledLocation_ = glGetUniformLocation(program_, "uUseTexture");
    cameraLocation_ = glGetUniformLocation(program_, "uCameraPosition");
    reflectionSamplerLocation_ = glGetUniformLocation(program_, "uReflectionTexture");
    viewportLocation_ = glGetUniformLocation(program_, "uViewportSize");
    mvpLocation_ = glGetUniformLocation(program_, "uMVP");
    modelLocation_ = glGetUniformLocation(program_, "uModel");
    colorLocation_ = glGetUniformLocation(program_, "uColor");
    opacityLocation_ = glGetUniformLocation(program_, "uOpacity");
    emissiveLocation_ = glGetUniformLocation(program_, "uEmissive");
    nightLocation_ = glGetUniformLocation(program_, "uNight");

    // Multiple Light Locations
    dirLightLoc_.direction = glGetUniformLocation(program_, "uDirLight.direction");
    dirLightLoc_.ambient = glGetUniformLocation(program_, "uDirLight.ambient");
    dirLightLoc_.diffuse = glGetUniformLocation(program_, "uDirLight.diffuse");
    dirLightLoc_.specular = glGetUniformLocation(program_, "uDirLight.specular");

    pointLightLoc_.position = glGetUniformLocation(program_, "uPointLight.position");
    pointLightLoc_.ambient = glGetUniformLocation(program_, "uPointLight.ambient");
    pointLightLoc_.diffuse = glGetUniformLocation(program_, "uPointLight.diffuse");
    pointLightLoc_.specular = glGetUniformLocation(program_, "uPointLight.specular");
    pointLightLoc_.constant = glGetUniformLocation(program_, "uPointLight.constant");
    pointLightLoc_.linear = glGetUniformLocation(program_, "uPointLight.linear");
    pointLightLoc_.quadratic = glGetUniformLocation(program_, "uPointLight.quadratic");

    spotLightLoc_.position = glGetUniformLocation(program_, "uSpotLight.position");
    spotLightLoc_.direction = glGetUniformLocation(program_, "uSpotLight.direction");
    spotLightLoc_.ambient = glGetUniformLocation(program_, "uSpotLight.ambient");
    spotLightLoc_.diffuse = glGetUniformLocation(program_, "uSpotLight.diffuse");
    spotLightLoc_.specular = glGetUniformLocation(program_, "uSpotLight.specular");
    spotLightLoc_.constant = glGetUniformLocation(program_, "uSpotLight.constant");
    spotLightLoc_.linear = glGetUniformLocation(program_, "uSpotLight.linear");
    spotLightLoc_.quadratic = glGetUniformLocation(program_, "uSpotLight.quadratic");
    spotLightLoc_.cutOff = glGetUniformLocation(program_, "uSpotLight.cutOff");
    spotLightLoc_.outerCutOff = glGetUniformLocation(program_, "uSpotLight.outerCutOff");
    spotLightLoc_.intensity = glGetUniformLocation(program_, "uSpotLight.intensity");

    std::vector<float> vertices;
    constexpr int triangleCorners[6] = {0, 1, 2, 0, 2, 3};
    vertices.reserve(36 * 6);
    for (const Face& face : cubeFaces) {
        for (const int corner : triangleCorners) {
            appendVertex(vertices, cubeCorners[static_cast<std::size_t>(
                                       face.corners[static_cast<std::size_t>(corner)])],
                         face.normal);
        }
    }
    // Tessellated rounded cube, reused for cabinet panels and controls.
    roundedFirst_ = static_cast<GLint>(vertices.size() / 6);
    for (const Face& face : cubeFaces) {
        const auto a = cubeCorners[face.corners[0]];
        const auto b = cubeCorners[face.corners[1]];
        const auto d = cubeCorners[face.corners[3]];
        constexpr int steps = 12;
        for (int y = 0; y < steps; ++y) {
            for (int x = 0; x < steps; ++x) {
                for (int corner : triangleCorners) {
                    const int dx = (corner == 1 || corner == 2) ? 1 : 0;
                    const int dy = (corner == 2 || corner == 3) ? 1 : 0;
                    const glm::vec3 point = a + (b - a) * (static_cast<float>(x + dx) / steps)
                                             + (d - a) * (static_cast<float>(y + dy) / steps);
                    const glm::vec3 inner = glm::clamp(point, glm::vec3(-0.43f), glm::vec3(0.43f));
                    const glm::vec3 normal = glm::normalize(point - inner);
                    appendVertex(vertices, inner + normal * 0.07f, normal);
                }
            }
        }
    }
    roundedCount_ = static_cast<GLint>(vertices.size() / 6) - roundedFirst_;
    sphereFirst_ = static_cast<GLint>(vertices.size() / 6);
    for (int latitude = 0; latitude < 10; ++latitude) {
        for (int longitude = 0; longitude < 16; ++longitude) {
            for (int corner : triangleCorners) {
                const int dx = corner == 1 || corner == 2;
                const int dy = corner == 2 || corner == 3;
                const float azimuth = (longitude + dx) * glm::two_pi<float>() / 16;
                const float elevation = -glm::half_pi<float>() + (latitude + dy) * glm::pi<float>() / 10;
                const glm::vec3 normal{std::cos(elevation) * std::cos(azimuth), std::sin(elevation), std::cos(elevation) * std::sin(azimuth)};
                appendVertex(vertices, normal * 0.5f, normal);
            }
        }
    }
    sphereCount_ = static_cast<GLint>(vertices.size() / 6) - sphereFirst_;
    const auto cylinderRange = appendCylinder(vertices, 0.5f, 0.5f, 32);
    cylinderFirst_ = cylinderRange.first;
    cylinderCount_ = cylinderRange.second;
    const auto frustumRange = appendCylinder(vertices, 0.5f, 0.24f, 32);
    frustumFirst_ = frustumRange.first;
    frustumCount_ = frustumRange.second;
    const auto coneRange = appendCylinder(vertices, 0.44f, 0.02f, 32);
    coneFirst_ = coneRange.first;
    coneCount_ = coneRange.second;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    createProductTextures();
}

Renderer::~Renderer() {
    glDeleteTextures(12, productTextures_);
    glDeleteTextures(1, &reflectionTexture_);
    glDeleteRenderbuffers(1, &reflectionDepth_);
    glDeleteFramebuffers(1, &reflectionFbo_);
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
    }
    if (program_ != 0) {
        glDeleteProgram(program_);
    }
}

std::string Renderer::readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Could not open shader file: " + path);
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

GLuint Renderer::compileShader(GLenum type, const std::string& path) {
    const std::string source = readFile(path);
    const char* sourcePointer = source.c_str();
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &sourcePointer, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength), '\0');
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compile failed (" + path + "): " + log);
    }
    return shader;
}

void Renderer::drawMesh(const glm::mat4& viewProjection, const glm::vec3& position,
                        const glm::vec3& scale, const glm::vec3& color, GLint first,
                        GLint count, float opacity, float emissive) {
    if (suppressGeometry_) return;
    glUniform1i(floorLocation_, floorMaterial_);
    glUniform1i(skyLocation_, skyMaterial_);
    glUniform1i(reflectionPassLocation_, reflectionPass_);
    glUniform1i(wireframeLocation_, wireframe_);
    glUniform1i(textureEnabledLocation_, useTexture_);
    if (useTexture_) { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, activeTexture_); }
    const glm::mat4 model = parentTransform_ * glm::translate(glm::mat4(1.0f), position) *
                            glm::scale(glm::mat4(1.0f), scale);
    const glm::mat4 mvp = viewProjection * model;
    glUniformMatrix4fv(modelLocation_, 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(mvpLocation_, 1, GL_FALSE, &mvp[0][0]);
    glUniform3fv(colorLocation_, 1, &color[0]);
    glUniform1f(opacityLocation_, opacity);
    glUniform1f(emissiveLocation_, emissive);
    glDrawArrays(GL_TRIANGLES, first, count);
}

void Renderer::drawBox(const glm::mat4& viewProjection, const glm::vec3& position,
                       const glm::vec3& scale, const glm::vec3& color, float emissive) {
    const bool smallDetail = scale.x < 0.035f || scale.y < 0.035f;
    drawMesh(viewProjection, position, scale, color,
             smallDetail ? 0 : roundedFirst_, smallDetail ? 36 : roundedCount_, 1.0f, emissive);
}

void Renderer::drawCylinder(const glm::mat4& viewProjection, const glm::vec3& position,
                            const glm::vec3& scale, const glm::vec3& color,
                            bool tapered) {
    drawMesh(viewProjection, position, scale, color,
             tapered ? frustumFirst_ : cylinderFirst_,
             tapered ? frustumCount_ : cylinderCount_);
}

// Small geometry font: labels stay attached to the cabinet when orbiting.
void Renderer::drawText(const glm::mat4& vp, const std::string& text,
                        glm::vec3 center, float height, glm::vec3 color) {
    if (reflectionPass_) return;
    const float pixel = height / 7.0f;
    const float left = center.x - (static_cast<float>(text.size()) * 6.0f - 1.0f) * pixel * 0.5f;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto index = alphabet.find(text[i]);
        if (index == std::string::npos) continue;
        for (int row = 0; row < 7; ++row)
            for (int col = 0; col < 5; ++col)
                if (glyphs[index][row] & (1 << (4 - col)))
                    drawBox(vp, {left + (i * 6 + col) * pixel,
                                 center.y + (3 - row) * pixel, center.z},
                            {pixel * 0.94f, pixel * 0.94f, 0.006f}, color, 0.15f);
    }
}

void Renderer::drawProduct(const glm::mat4& viewProjection, const Product& product,
                           const glm::vec3& position, bool selected, float opening, bool detailed) {
    const auto savedParent = parentTransform_;
    activeTexture_ = productTextures_[std::clamp(product.id - 1, 0, 11)];
    const float brightness = selected ? 1.16f : 1.0f;
    const glm::vec3 color = glm::min(product.color * brightness, glm::vec3(1.0f));
    switch (product.type) {
    case ProductType::Can: {
        useTexture_ = true;
        drawCylinder(viewProjection, position, {0.34f, 0.58f, 0.34f}, color);
        useTexture_ = false;
        drawCylinder(viewProjection, {position.x, position.y + 0.294f, position.z},
                     {0.34f, 0.025f, 0.34f}, {0.66f, 0.70f, 0.70f});
        drawCylinder(viewProjection, {position.x, position.y - 0.294f, position.z},
                     {0.34f, 0.018f, 0.34f}, {0.56f, 0.59f, 0.59f});
        const auto base = parentTransform_;
        // Dark drinking opening and a hinged metal flap stay visible after opening.
        if (opening > 0.42f) {
            drawCylinder(viewProjection, position + glm::vec3(0, 0.312f, 0.065f),
                         {0.075f, 0.005f, 0.105f}, {0.065f, 0.075f, 0.07f});
            parentTransform_ = base * glm::translate(glm::mat4(1), position + glm::vec3(0, 0.305f, 0.015f)) *
                glm::rotate(glm::mat4(1), glm::radians(65.0f * std::min((opening - 0.42f) / 0.25f, 1.0f)), glm::vec3(1, 0, 0));
            drawBox(viewProjection, {0, -0.01f, 0.04f}, {0.055f, 0.008f, 0.07f}, {0.57f, 0.63f, 0.62f});
        }
        parentTransform_ = base * glm::translate(glm::mat4(1), position + glm::vec3(0, 0.315f, -0.04f)) *
            glm::rotate(glm::mat4(1), glm::radians(-70.0f * std::clamp((opening - 0.18f) / 0.45f, 0.0f, 1.0f)), glm::vec3(1, 0, 0));
        for (int segment = 0; segment < 16; ++segment) {
            const float a = segment * glm::two_pi<float>() / 16;
            drawBox(viewProjection, {0.037f * std::cos(a), 0, 0.04f + 0.052f * std::sin(a)},
                    {0.017f, 0.012f, 0.021f}, {0.78f, 0.82f, 0.81f});
        }
        parentTransform_ = base;
        if (opening > 0.42f && opening < 0.95f) {
            for (int bubble = 0; bubble < 6; ++bubble) {
                const float rise = std::fmod(opening * 3 + bubble * 0.13f, 0.45f);
                drawCylinder(viewProjection, position + glm::vec3(std::sin(bubble * 2.0f) * 0.06f, 0.34f + rise, 0.06f),
                             {0.018f, 0.025f, 0.018f}, {0.85f, 0.96f, 0.94f});
            }
        }
        break;
    }
    case ProductType::Bottle: {
        const glm::vec3 clearPlastic{0.77f, 0.91f, 0.88f};
        useTexture_ = true;
        drawCylinder(viewProjection, {position.x, position.y - 0.045f, position.z},
                     {0.30f, 0.43f, 0.30f}, color);
        useTexture_ = false;
        drawCylinder(viewProjection, {position.x, position.y + 0.245f, position.z},
                     {0.30f, 0.18f, 0.30f}, glm::mix(color, clearPlastic, 0.28f), true);
        drawCylinder(viewProjection, {position.x, position.y + 0.36f, position.z},
                     {0.13f, 0.12f, 0.13f}, glm::mix(color, clearPlastic, 0.18f));
        drawCylinder(viewProjection, position + glm::vec3(0, -0.266f, 0), {0.285f, 0.025f, 0.285f}, glm::mix(color, glm::vec3(0.7f, 0.83f, 0.86f), 0.35f));
        if (detailed) {
            // Molded PET foot and grip rings give the bottle a less featureless silhouette.
            drawCylinder(viewProjection, position + glm::vec3(0, -0.245f, 0), {0.30f, 0.018f, 0.30f}, {0.70f, 0.85f, 0.86f});
            drawCylinder(viewProjection, position + glm::vec3(0, 0.17f, 0), {0.29f, 0.016f, 0.29f}, glm::mix(color, clearPlastic, 0.35f));
        }
        if (detailed) for (float y : {-0.23f, -0.19f, 0.11f, 0.15f})
            drawCylinder(viewProjection, position + glm::vec3(0, y, 0), {0.308f, 0.012f, 0.308f}, glm::mix(color, glm::vec3(0.87f, 0.96f, 0.98f), 0.23f));
        if (detailed) for (float y : {0.35f, 0.375f, 0.40f})
            drawCylinder(viewProjection, position + glm::vec3(0, y, 0), {0.145f, 0.010f, 0.145f}, {0.63f, 0.80f, 0.83f});
        if (opening < 1.0f) {
            const auto base = parentTransform_;
            const float twist = std::clamp((opening - 0.15f) / 0.65f, 0.0f, 1.0f);
            const float remove = std::clamp((opening - 0.8f) / 0.2f, 0.0f, 1.0f);
            parentTransform_ = base * glm::translate(glm::mat4(1), position + glm::vec3(remove * 0.30f, 0.43f + twist * 0.16f + remove * 0.15f, 0)) *
                glm::rotate(glm::mat4(1), twist * glm::two_pi<float>() * 4, glm::vec3(0, 1, 0));
            const glm::vec3 capColor = product.id == 6 ? glm::vec3(0.90f, 0.25f, 0.05f) : glm::vec3(0.12f, 0.32f, 0.72f);
            drawCylinder(viewProjection, {0, 0, 0}, {0.15f, 0.055f, 0.15f}, capColor);
            drawBox(viewProjection, {0, 0.031f, 0}, {0.11f, 0.005f, 0.018f}, {0.8f, 0.85f, 0.9f});
            if (detailed) for (int rib = 0; rib < 16; ++rib) {
                const float angle = rib * glm::two_pi<float>() / 16;
                drawCylinder(viewProjection, {std::cos(angle) * 0.076f, 0, std::sin(angle) * 0.076f},
                             {0.007f, 0.048f, 0.007f}, capColor * 0.8f);
            }
            parentTransform_ = base;
        } else {
            drawCylinder(viewProjection, position + glm::vec3(0, 0.425f, 0), {0.10f, 0.006f, 0.10f}, {0.13f, 0.22f, 0.23f});
        }

        break;
    }
    case ProductType::Cup:
        if (opening < 1.0f) {
        drawCylinder(viewProjection, {position.x, position.y - 0.025f, position.z},
                     {0.40f, 0.50f, 0.40f}, color, true);
        drawCylinder(viewProjection, {position.x, position.y + 0.235f, position.z},
                     {0.44f, 0.045f, 0.44f}, {0.96f, 0.94f, 0.86f});
        drawCylinder(viewProjection, {position.x, position.y + 0.27f, position.z},
                     {0.38f, 0.035f, 0.38f}, color);
        }
        drawCylinder(viewProjection, {position.x, position.y - 0.025f, position.z},
                     {0.40f, 0.50f, 0.40f}, color, true);
        drawBox(viewProjection, {position.x, position.y + 0.13f,
                                 position.z + 0.205f},
                {0.23f, 0.12f, 0.015f}, {0.96f, 0.91f, 0.78f});
        break;
    case ProductType::Snack:
        drawBox(viewProjection, position, {0.40f, 0.53f, 0.28f}, color);
        drawBox(viewProjection, {position.x, position.y + 0.25f, position.z},
                {0.39f, 0.055f, 0.29f},
                glm::min(color * 0.74f, glm::vec3(1.0f)));
        drawBox(viewProjection, {position.x, position.y + 0.015f,
                                 position.z + 0.145f},
                {0.31f, 0.13f, 0.014f}, {0.96f, 0.88f, 0.67f});
        break;
    case ProductType::Bakery:
        drawBox(viewProjection, position, {0.43f, 0.48f, 0.30f}, color);
        drawBox(viewProjection, {position.x, position.y, position.z + 0.156f},
                {0.34f, 0.17f, 0.016f}, {0.94f, 0.87f, 0.70f});
        drawBox(viewProjection, {position.x, position.y + 0.225f, position.z},
                {0.44f, 0.035f, 0.31f},
                glm::min(color * 0.72f, glm::vec3(1.0f)));
        break;
    }
    if (detailed && (product.type == ProductType::Can || product.type == ProductType::Bottle)) {
        const float radius = product.type == ProductType::Can ? 0.174f : 0.154f;
        for (int bead = 0; bead < 24; ++bead) {
            const float angle = bead * 2.39996f + product.id;
            const float size = 0.009f + (bead % 4) * 0.0025f;
            const float y = -0.20f + std::fmod(bead * 0.073f, 0.37f);
            const glm::vec3 center = position + glm::vec3(std::cos(angle) * radius, y, std::sin(angle) * radius);
            drawMesh(viewProjection, center, {size, size * 1.45f, size}, {0.64f, 0.84f, 0.88f}, sphereFirst_, sphereCount_);
            drawMesh(viewProjection, center + glm::vec3(0.002f, 0.003f, 0.002f),
                     {size * 0.4f, size * 0.4f, size * 0.4f}, {0.94f, 0.99f, 1.0f}, sphereFirst_, sphereCount_);
        }
    }
    if (selected) {
        drawBox(viewProjection, {position.x, position.y - 0.36f, position.z + 0.02f},
                {0.48f, 0.018f, 0.42f}, {0.20f, 0.96f, 0.86f}, 1.1f);
    }
    parentTransform_ = savedParent;
    useTexture_ = false;
}

void Renderer::render(const VendingMachine& machine, const Animation& animation,
                      const Camera& camera, const CashInteraction& cash, const Payment& payment, const HeldDrink& drink, const SceneOptions& options, int width, int height, const StaffMode* staff) {
    if (width <= 0 || height <= 0) {
        return;
    }
    if (!reflectionPass_ && !options.wireframe) {
        GLint previousFbo = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFbo);
        ensureReflectionTarget(std::max(width / 2, 1), std::max(height / 2, 1));
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, productTextures_[0]);
        glActiveTexture(GL_TEXTURE0);
        glBindFramebuffer(GL_FRAMEBUFFER, reflectionFbo_);
        reflectionPass_ = true;
        render(machine, animation, camera, cash, payment, drink, options, reflectionWidth_, reflectionHeight_, staff);
        reflectionPass_ = false;
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFbo));
    }
    wireframe_ = options.wireframe;
    nightMode_ = options.nightMode;
    glPolygonMode(GL_FRONT_AND_BACK, wireframe_ ? GL_LINE : GL_FILL);
    const bool cutaway = options.xray || (options.cinematic &&
        (animation.active() || (camera.presentationActive() && !camera.external())));
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    const auto clearColor = nightMode_ ? glm::vec3(0.015f, 0.025f, 0.055f) : glm::vec3(0.73f, 0.85f, 0.94f);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 reflection(1.0f);
    if (reflectionPass_) { reflection[1][1] = -1; reflection[3][1] = -0.2f; }
    const glm::mat4 viewProjection =
        camera.projectionMatrix(static_cast<float>(width) / static_cast<float>(height)) *
        camera.viewMatrix() * reflection;
    glUseProgram(program_);
    const auto campusFrame = CampusLayout::stationToCampus();
    glUniformMatrix4fv(campusFrameLocation_, 1, GL_FALSE, &campusFrame[0][0]);
    glUniform1i(glGetUniformLocation(program_, "uLabelTexture"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, productTextures_[0]);
    glUniform1i(reflectionSamplerLocation_, 1);
    glUniform2f(viewportLocation_, static_cast<float>(width), static_cast<float>(height));
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, reflectionPass_ || !reflectionTexture_ ? productTextures_[0] : reflectionTexture_);
    glActiveTexture(GL_TEXTURE0);

    glUniform1i(nightLocation_, options.nightMode ? 1 : 0);
    const bool night = options.nightMode;

    // 1. Directional Light: Ban ngày vs Ánh trăng ban đêm
    if (night) {
        glUniform3f(dirLightLoc_.direction, -0.25f, -1.0f, -0.4f);
        glUniform3f(dirLightLoc_.ambient, 0.06f, 0.08f, 0.14f);
        glUniform3f(dirLightLoc_.diffuse, 0.14f, 0.18f, 0.26f);
        glUniform3f(dirLightLoc_.specular, 0.20f, 0.22f, 0.30f);
    } else {
        glUniform3f(dirLightLoc_.direction, -0.4f, -1.0f, -0.6f);
        glUniform3f(dirLightLoc_.ambient, 0.35f, 0.38f, 0.40f);
        glUniform3f(dirLightLoc_.diffuse, 0.55f, 0.55f, 0.52f);
        glUniform3f(dirLightLoc_.specular, 0.30f, 0.30f, 0.30f);
    }

    // 2. Point Light: Đèn LED chiếu sáng bồn nước (đặt cao trên bồn)
    glUniform3f(pointLightLoc_.position, 0.0f, 4.5f, 0.0f);
    glUniform3f(pointLightLoc_.ambient, 0.12f, 0.15f, 0.18f);
    if (night) {
        glUniform3f(pointLightLoc_.diffuse, 2.20f, 2.30f, 2.40f);
        glUniform3f(pointLightLoc_.specular, 2.00f, 2.00f, 2.00f);
        glUniform1f(pointLightLoc_.constant, 1.0f);
        glUniform1f(pointLightLoc_.linear, 0.08f);
        glUniform1f(pointLightLoc_.quadratic, 0.04f);
    } else {
        glUniform3f(pointLightLoc_.diffuse, 0.85f, 0.95f, 1.00f);
        glUniform3f(pointLightLoc_.specular, 0.80f, 0.80f, 0.80f);
        glUniform1f(pointLightLoc_.constant, 1.0f);
        glUniform1f(pointLightLoc_.linear, 0.14f);
        glUniform1f(pointLightLoc_.quadratic, 0.07f);
    }

    // 3. Spot Light: Đèn chiếu rọi hắt vào khay lấy hàng (bừng sáng khi sản phẩm rơi xuống)
    const bool trayActive = animation.active() || animation.delivered();
    const float spotIntensity = night ? (trayActive ? 2.2f : 0.40f) : (trayActive ? 1.7f : 0.25f);
    glUniform3f(spotLightLoc_.position, -0.43f, 1.25f, 0.90f);
    glUniform3f(spotLightLoc_.direction, 0.0f, -0.95f, -0.31f);
    glUniform3f(spotLightLoc_.ambient, 0.0f, 0.0f, 0.0f);
    glUniform3f(spotLightLoc_.diffuse, 1.00f, 0.92f, 0.75f);
    glUniform3f(spotLightLoc_.specular, 0.80f, 0.80f, 0.70f);
    glUniform1f(spotLightLoc_.constant, 1.0f);
    glUniform1f(spotLightLoc_.linear, 0.22f);
    glUniform1f(spotLightLoc_.quadratic, 0.20f);
    glUniform1f(spotLightLoc_.cutOff, std::cos(glm::radians(22.0f)));
    glUniform1f(spotLightLoc_.outerCutOff, std::cos(glm::radians(34.0f)));
    glUniform1f(spotLightLoc_.intensity, spotIntensity);
    const auto eye = camera.position();
    glUniform3fv(cameraLocation_, 1, &eye[0]);
    glBindVertexArray(vao_);

    const glm::vec3 mint{0.49f, 0.78f, 0.68f};
    const glm::vec3 mintLight{0.65f, 0.86f, 0.77f};
    const glm::vec3 cream{0.96f, 0.93f, 0.84f};
    const glm::vec3 deepMint{0.20f, 0.43f, 0.36f};

    drawEnvironment(viewProjection);
        // Render water tank (emissive) – will be bright when night mode
        drawWaterTank(viewProjection);

    // Layered contact shadows keep the cabinet grounded without a hard dark disk.
    if (!reflectionPass_) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for (int layer = 0; layer < 8; ++layer)
            drawMesh(viewProjection, {0.10f, -0.097f + layer * 0.0001f, -0.05f},
                     {5.2f - layer * 0.2f, 0.001f, 2.8f - layer * 0.14f},
                     {0.23f, 0.28f, 0.25f}, cylinderFirst_, cylinderCount_, 0.024f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    suppressGeometry_ = cutaway;
    // Rounded-looking pastel shell, built from softly contrasting cabinet panels.
    drawBox(viewProjection, {0.0f, 2.77f, -1.34f}, {4.92f, 5.70f, 0.14f},
            mint);
    drawBox(viewProjection, {-2.38f, 2.77f, 0.0f}, {0.14f, 5.53f, 2.72f},
            mintLight);
    drawBox(viewProjection, {2.38f, 2.77f, 0.0f}, {0.12f, 5.53f, 2.72f},
            {0.40f, 0.70f, 0.60f});
    drawBox(viewProjection, {0.0f, 5.57f, 0.0f}, {4.82f, 0.14f, 2.72f},
            mint);
    drawBox(viewProjection, {0.0f, -0.03f, 0.0f}, {4.82f, 0.14f, 2.72f},
            mint);

    // Display chamber with a warm cream interior and a clean white surround.
    drawBox(viewProjection, {-0.43f, 2.78f, -1.29f}, {3.46f, 4.82f, 0.035f},
            {0.82f, 0.89f, 0.82f});
    drawBox(viewProjection, {-0.43f, 2.78f, -1.255f}, {3.30f, 4.66f, 0.035f},
            {0.89f, 0.91f, 0.84f});
    drawBox(viewProjection, {-2.05f, 2.76f, 0.015f}, {0.12f, 5.02f, 1.30f},
            mint);
    drawBox(viewProjection, {1.18f, 2.76f, 0.015f}, {0.12f, 5.02f, 1.30f},
            mint);

    suppressGeometry_ = false;
    // Three lit shelves; each shelf has four matching product positions.
    for (int shelf = 0; shelf < 3; ++shelf) {
        const float productY = 4.33f - static_cast<float>(shelf) * 1.32f;
        const float shelfY = productY - 0.40f;
        drawBox(viewProjection, {-0.43f, shelfY, -0.30f}, {3.18f, 0.075f, 2.02f},
                {0.83f, 0.86f, 0.78f});
        drawBox(viewProjection, {-0.43f, shelfY + 0.055f, 0.73f},
                {3.10f, 0.028f, 0.035f}, {0.94f, 0.98f, 0.91f}, 0.45f);
        drawBox(viewProjection, {-0.43f, shelfY - 0.09f, 0.75f},
                {3.08f, 0.13f, 0.035f}, {0.75f, 0.88f, 0.79f});
    }

    // Soft white interior LED strips.
    drawBox(viewProjection, {-1.97f, 2.78f, 0.54f}, {0.035f, 4.68f, 0.04f},
            {0.96f, 0.99f, 0.91f}, 0.85f);
    drawBox(viewProjection, {1.10f, 2.78f, 0.54f}, {0.035f, 4.68f, 0.04f},
            {0.96f, 0.99f, 0.91f}, 0.85f);

    for (int i = 0; i < static_cast<int>(machine.products().size()); ++i) {
        const Product& product = machine.products()[static_cast<std::size_t>(i)];
        glm::vec3 position = machine.productPosition(i);
        const bool highlighted = !(staff && staff->active()) &&
            (i == machine.selectedIndex() || i == machine.hoveredIndex());
        // A rotating helix and carriage sit behind each product.
        const auto original = parentTransform_;
        const bool pushing = animation.active() && animation.productIndex() == i;
        const float push = pushing ? std::min(animation.progress() * 3.0f, 1.0f) : 0;
        drawBox(viewProjection, {position.x, position.y - 0.12f, -1.15f + push * 1.58f},
                {0.23f, 0.28f, 0.035f}, {0.56f, 0.64f, 0.59f});
        const float phase = animation.active() && animation.productIndex() == i ? animation.progress() * 20.0f : 0;
        for (int segment = 0; segment < 36; ++segment) {
            const float t = segment / 35.0f;
            const float angle = t * glm::two_pi<float>() * 3 + phase;
            drawBox(viewProjection, {position.x + 0.12f * std::cos(angle),
                position.y - 0.23f + 0.07f * std::sin(angle), -1.12f + t * 1.60f},
                {0.035f, 0.035f, 0.045f}, {0.58f, 0.65f, 0.62f});
        }
        for (int unit = 0; unit < product.stock; ++unit) {
            glm::vec3 stockedPosition = position;
            stockedPosition.z = 0.48f - unit * 0.31f;
            const float scale = unit == 0 ? 1.0f : 0.66f;
            parentTransform_ = glm::translate(glm::mat4(1.0f), stockedPosition) *
                glm::scale(glm::mat4(1.0f), glm::vec3(scale));
            drawProduct(viewProjection, product, glm::vec3(0), highlighted && unit == 0, 0.0f, unit == 0);
        }
        parentTransform_ = original;
        if (animation.active() && animation.productIndex() == i) {
            const auto moving = animation.deliveryPosition(position);
            parentTransform_ = glm::translate(glm::mat4(1), moving) *
                glm::rotate(glm::mat4(1), glm::radians(animation.deliveryRotation()), glm::vec3(0, 0, 1));
            drawProduct(viewProjection, product, glm::vec3(0), false);
            parentTransform_ = original;
            drawBox(viewProjection, {position.x, position.y - 0.36f, 0.50f},
                {0.48f, 0.035f, 0.30f}, {0.35f, 0.95f, 0.70f}, 0.8f);
        }
    }

    const std::array<const char*, 12> labels{{
        "COLA", "SODA", "ENERGY", "LEMON", "WATER", "ORANGE",
        "APPLE", "PEACH", "MILK TEA", "MILK", "COFFEE", "MATCHA"}};
    for (int i = 0; i < 12; ++i) {
        const auto position = machine.productPosition(i);
        const auto& product = machine.products()[static_cast<std::size_t>(i)];
        char tag[24];
        std::snprintf(tag, sizeof(tag), "%s %.0fK %d/6", productCode(i).c_str(), product.price / 1000.0f, product.stock);
        const glm::vec3 stockTint = product.stock >= productSlotCapacity ? glm::vec3(0.78f, 0.91f, 0.75f) :
            product.stock == 0 ? glm::vec3(0.95f, 0.69f, 0.65f) : glm::vec3(0.97f, 0.88f, 0.64f);
        drawBox(viewProjection, {position.x, position.y - 0.49f, 0.825f},
                {0.73f, 0.13f, 0.025f}, stockTint);
        drawText(viewProjection, tag, {position.x, position.y - 0.49f, 0.844f}, 0.075f, deepMint);
        if (product.stock > 0)
            drawText(viewProjection, labels[i], {position.x, position.y, 0.652f}, 0.065f, deepMint);
    }

    // Angled internal chute and an optional dotted drop path for structural viewing.
    parentTransform_ = glm::translate(glm::mat4(1), {-0.43f, 0.86f, 0.25f}) *
        glm::rotate(glm::mat4(1), glm::radians(-7.0f), glm::vec3(0, 0, 1));
    drawBox(viewProjection, glm::vec3(0), {3.0f, 0.055f, 0.55f}, {0.62f, 0.71f, 0.67f});
    parentTransform_ = glm::mat4(1);
    if (cutaway) {
        const auto selected = machine.productPosition(machine.selectedIndex());
        for (int i = 0; i < 18; ++i) {
            const float t = i / 17.0f;
            drawCylinder(viewProjection, {selected.x, glm::mix(selected.y, 0.9f, t), 1.0f},
                         {0.022f, 0.05f, 0.022f}, {0.2f, 0.82f, 0.63f});
        }
    }

    // Cream control column with a mint bezel around the screen and keypad.
    drawBox(viewProjection, {1.69f, 2.72f, 0.57f}, {0.93f, 4.84f, 0.24f},
            cream);
    drawBox(viewProjection, {1.69f, 4.55f, 0.72f}, {0.83f, 0.91f, 0.08f},
            deepMint);
    drawBox(viewProjection, {1.69f, 4.55f, 0.77f}, {0.75f, 0.83f, 0.035f},
            {0.77f, 0.91f, 0.80f});
    drawBox(viewProjection, {1.69f, 4.92f, 0.794f}, {0.54f, 0.028f, 0.012f},
            {0.23f, 0.54f, 0.43f}, 0.7f);
    drawBox(viewProjection, {1.69f, 4.67f, 0.794f}, {0.54f, 0.022f, 0.012f},
            {0.31f, 0.61f, 0.48f}, 0.55f);
    drawBox(viewProjection, {1.69f, 4.42f, 0.794f}, {0.54f, 0.022f, 0.012f},
            {0.31f, 0.61f, 0.48f}, 0.55f);

    drawText(viewProjection, staff && staff->active() ? (staff->doorOpen() ? "STAFF OPEN" : "STAFF MODE") : labels[machine.selectedIndex()], {1.69f, 4.76f, 0.82f}, 0.075f, deepMint);

    if (const Product* selected = machine.selectedProduct()) {
        char price[24];
        std::snprintf(price, sizeof(price), "%s %.0fK", productCode(machine.selectedIndex()).c_str(), selected->price / 1000.0f);
        drawText(viewProjection, price, {1.69f, 4.56f, 0.82f}, 0.070f, deepMint);
    }

    const Product* selectedItem = machine.selectedProduct();
    const char* lcdState = staff && staff->active() ?
        ((staff->fullStockActive() || staff->doorOpen()) ? "RESTOCK" : "SERVICE") : animation.active() ? "VENDING" : animation.delivered() ? "THANK YOU" :
        selectedItem && selectedItem->stock <= 0 ? "SOLD OUT" :
        selectedItem && payment.balance() < selectedItem->price ? "ADD CASH" : "CONFIRM";
    drawText(viewProjection, lcdState, {1.69f, 4.91f, 0.82f}, 0.065f, deepMint);
    char credit[24];
    if (cash.isChange() || cash.state() == CashInteraction::State::Returning ||
        cash.state() == CashInteraction::State::AwaitingCollection || cash.state() == CashInteraction::State::Collecting)
        std::snprintf(credit, sizeof(credit), "RETURN %d", cash.amount());
    else std::snprintf(credit, sizeof(credit), "%.0f VND", payment.balance());
    drawText(viewProjection, credit, {1.69f, 4.39f, 0.82f}, 0.065f, deepMint);

    char stock[20];
    std::snprintf(stock, sizeof(stock), "STOCK %d OF 6", selectedItem ? selectedItem->stock : 0);
    drawText(viewProjection, stock, {1.69f, 4.25f, 0.82f}, 0.045f, deepMint);
    if (staff && staff->active() && staff->fullStockActive()) {
        const float progress = staff->fullStockTotal() > 0 ?
            static_cast<float>(staff->fullStockAdded()) / staff->fullStockTotal() : 0.0f;
        drawBox(viewProjection, {1.69f, 4.16f, 0.80f}, {0.62f, 0.045f, 0.015f}, {0.60f, 0.73f, 0.64f});
        drawBox(viewProjection, {1.38f + 0.31f * progress, 4.16f, 0.812f},
                {0.62f * progress, 0.025f, 0.012f}, {0.20f, 0.77f, 0.46f}, 0.4f);
    }

    for (int key = 0; key < 12; ++key) {
        const int row = key / 3;
        const int column = key % 3;
        const float x = 1.46f + static_cast<float>(column) * 0.22f;
        const float y = 3.70f - static_cast<float>(row) * 0.22f;
        const float depth = animation.buttonDepth(key);
        const bool lit = !(staff && staff->active()) && key == machine.selectedIndex();
        const bool soldOut = machine.products()[key].stock <= 0;
        drawBox(viewProjection, {x, y, 0.72f - depth}, {0.15f, 0.15f, 0.08f},
                {0.77f, 0.87f, 0.79f});
        drawBox(viewProjection, {x, y, 0.765f - depth}, {0.14f, 0.12f, 0.012f},
                staff && staff->active() ? glm::vec3(0.67f, 0.71f, 0.67f) :
                    soldOut ? glm::vec3(0.67f, 0.66f, 0.61f) : lit ? glm::vec3(0.56f, 0.94f, 0.69f) : cream,
                lit && !soldOut ? 0.3f : 0.0f);
    }

    for (int i = 0; i < 12; ++i) {
        char number[4];
        std::snprintf(number, sizeof(number), "%s", productCode(i).c_str());
        drawText(viewProjection, number,
                 {1.46f + (i % 3) * 0.22f, 3.70f - (i / 3) * 0.22f, 0.78f - animation.buttonDepth(i)},
                 0.09f, deepMint);
    }
    drawBox(viewProjection, {1.69f, 2.55f, 0.72f}, {0.51f, 0.06f, 0.09f},
            {0.23f, 0.27f, 0.24f});
    drawBox(viewProjection, {1.69f, 2.70f, 0.77f}, {0.51f, 0.035f, 0.02f},
            {0.72f, 0.77f, 0.72f});
    drawBox(viewProjection, {1.69f, 1.91f, 0.72f}, {0.53f, 0.13f, 0.10f},
            {0.79f, 0.88f, 0.80f});
    drawBox(viewProjection, {1.69f, 1.91f, 0.775f}, {0.34f, 0.026f, 0.018f},
            {0.35f, 0.44f, 0.37f});

    if (!cutaway)
        drawBox(viewProjection, {-0.43f, 0.62f, 0.85f}, {3.18f, 0.98f, 0.12f}, mint);

    // Wide delivery bay at the base with a softly illuminated mint lip.
    drawBox(viewProjection, {-0.43f, 0.51f, 0.53f}, {1.62f, 0.55f, 0.72f},
            {0.44f, 0.61f, 0.52f});
    drawBox(viewProjection, {-0.43f, 0.52f, 0.68f}, {1.40f, 0.37f, 0.47f},
            {0.13f, 0.20f, 0.18f});
    drawBox(viewProjection, {-0.43f, 0.79f, 0.91f}, {1.38f, 0.045f, 0.055f},
            {0.87f, 0.98f, 0.86f}, 0.65f);

    // Hollow-looking delivery opening, framed by four separate cream rails.
    drawBox(viewProjection, {-0.43f, 0.51f, 0.94f}, {1.90f, 0.58f, 0.035f}, cream);
    drawBox(viewProjection, {-0.43f, 0.50f, 0.965f}, {1.66f, 0.39f, 0.025f}, {0.12f, 0.18f, 0.16f});
    drawBox(viewProjection, {-0.43f, 0.66f, 0.99f}, {1.62f, 0.12f, 0.04f}, cream);
    drawBox(viewProjection, {-0.43f, 0.70f, 1.02f}, {0.35f, 0.045f, 0.05f}, mintLight);
    for (float x : {-1.85f, 1.85f})
        for (float z : {-1.0f, 1.0f})
            drawCylinder(viewProjection, {x, -0.035f, z}, {0.22f, 0.13f, 0.22f}, deepMint);

    suppressGeometry_ = cutaway;
    // Left-hinged glass door swings open for staff restocking.
    {
        // The left edge stays on the cabinet hinge; the free edge and handle swing outward.
        parentTransform_ = glm::translate(glm::mat4(1.0f), {-2.05f, 0.0f, 1.25f}) *
            glm::rotate(glm::mat4(1.0f), glm::radians(staff ? -staff->doorAngle() : 0.0f), glm::vec3(0, 1, 0));
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        // Stop the glass above the dispensing bay so the collection hatch stays exposed.
        drawMesh(viewProjection, {1.62f, 3.03f, 0.0f}, {3.18f, 4.00f, 0.018f},
                 {0.78f, 0.94f, 0.88f}, 0, 36, staff && staff->doorOpen() ? 0.035f : 0.085f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        {
            const auto frameColor = glm::vec3(0.68f, 0.86f, 0.77f);
            drawBox(viewProjection, {1.62f, 5.03f, 0.0f}, {3.28f, 0.12f, 0.10f}, frameColor);
            drawBox(viewProjection, {1.62f, 1.03f, 0.0f}, {3.28f, 0.12f, 0.10f}, frameColor);
            drawBox(viewProjection, {0.04f, 3.03f, 0.0f}, {0.11f, 4.00f, 0.10f}, frameColor);
            drawBox(viewProjection, {3.20f, 3.03f, 0.0f}, {0.11f, 4.00f, 0.10f}, frameColor);
            drawBox(viewProjection, {3.03f, 2.72f, 0.09f}, {0.045f, 0.52f, 0.055f}, deepMint);
            drawBox(viewProjection, {3.03f, 2.99f, 0.09f}, {0.14f, 0.06f, 0.07f}, mintLight);
        }
        parentTransform_ = glm::mat4(1.0f);
    }
    // Three visible knuckles pin the left-hinged door to the cabinet frame.
    for (float y : {1.28f, 3.03f, 4.78f}) {
        drawCylinder(viewProjection, {-2.05f, y, 1.30f}, {0.055f, 0.34f, 0.055f}, {0.62f, 0.70f, 0.65f});
        drawCylinder(viewProjection, {-2.05f, y + 0.12f, 1.30f}, {0.067f, 0.045f, 0.067f}, {0.82f, 0.86f, 0.77f});
    }

    // Reserve cartons beside the machine, with visible stock and hinged top flaps.
    const auto crate = StaffMode::stockCratePosition();
    const glm::vec3 carton{0.75f, 0.48f, 0.31f};
    if (staff && staff->active() && staff->crateCarried()) {
        const auto frame = glm::inverse(camera.viewMatrix());
        parentTransform_ = frame * glm::translate(glm::mat4(1.0f), {0.52f, -0.31f, -1.08f});
        drawBox(viewProjection, glm::vec3(0), {0.82f, 0.48f, 0.62f}, carton);
        drawBox(viewProjection, {0, -0.01f, 0.317f}, {0.78f, 0.40f, 0.018f}, {0.88f, 0.68f, 0.49f});
        drawText(viewProjection, "MINT FRESH", {0, -0.01f, 0.33f}, 0.075f, deepMint);
        parentTransform_ = frame * glm::translate(glm::mat4(1.0f), {0.22f, -0.58f, -1.03f}) *
            glm::rotate(glm::mat4(1.0f), glm::half_pi<float>(), glm::vec3(0, 0, 1));
        drawHand(viewProjection, false, true);
        parentTransform_ = glm::mat4(1.0f);
    } else if (staff && staff->active() && staff->cratePlacing()) {
        const float t = std::clamp(staff->cratePlacementProgress(), 0.0f, 1.0f);
        const float scale = 0.58f + 0.42f * t * t * (3.0f - 2.0f * t);
        parentTransform_ = glm::translate(glm::mat4(1.0f), staff->cratePlacementPosition()) *
            glm::scale(glm::mat4(1.0f), glm::vec3(scale));
        drawBox(viewProjection, glm::vec3(0), {1.42f, 0.78f, 1.05f}, carton);
        drawBox(viewProjection, {0, 0.01f, 0.54f}, {1.34f, 0.67f, 0.025f}, {0.82f, 0.57f, 0.37f});
        drawBox(viewProjection, {0, 0.02f, 0.56f}, {1.19f, 0.52f, 0.018f}, {0.88f, 0.68f, 0.49f});
        drawText(viewProjection, "MINT FRESH", {0, 0.06f, 0.575f}, 0.105f, {0.37f, 0.30f, 0.22f});
        parentTransform_ = glm::mat4(1.0f);
    } else if (staff && staff->active()) {
        const bool boxOpen = staff && staff->crateOpen();
        if (boxOpen) {
            // Keep the front wall low and split the carton into separate panels so
            // the reserve bottles remain visible from the player's POV.
            drawBox(viewProjection, crate + glm::vec3(0, 0.09f, 0), {1.42f, 0.18f, 1.05f}, carton);
            drawBox(viewProjection, crate + glm::vec3(-0.67f, 0.34f, 0), {0.08f, 0.52f, 1.05f}, carton);
            drawBox(viewProjection, crate + glm::vec3(0.67f, 0.34f, 0), {0.08f, 0.52f, 1.05f}, carton);
            drawBox(viewProjection, crate + glm::vec3(0, 0.34f, -0.485f), {1.42f, 0.52f, 0.08f}, carton);
            drawBox(viewProjection, crate + glm::vec3(0, 0.20f, 0.49f), {1.42f, 0.32f, 0.08f}, carton);
            drawText(viewProjection, "MINT FRESH", crate + glm::vec3(0, 0.20f, 0.535f), 0.085f, {0.37f, 0.30f, 0.22f});
            for (int index = 0; index < 12; ++index) {
                if (staff->reserve(index) <= 0) continue;
                const int column = index % 4;
                const int depth = index / 4;
                const auto& product = machine.products()[static_cast<std::size_t>(index)];
                const auto original = parentTransform_;
                const glm::vec3 itemPosition = crate + glm::vec3(-0.48f + column * 0.32f, 0.50f, 0.34f - depth * 0.34f);
                parentTransform_ = glm::translate(glm::mat4(1.0f), itemPosition) * glm::scale(glm::mat4(1.0f), glm::vec3(0.42f));
                drawProduct(viewProjection, product, glm::vec3(0), index == staff->selectedSupply(), 0.0f, false);
                parentTransform_ = original;
            }
            if (staff->selectedSupply() >= 0 && staff->selectedSupply() < static_cast<int>(machine.products().size())) {
                const std::string stockText = "STOCK " + std::to_string(staff->reserve(staff->selectedSupply()));
                drawText(viewProjection, stockText, crate + glm::vec3(0, 0.04f, 0.59f), 0.11f, deepMint);
            }
        } else {
            drawBox(viewProjection, crate + glm::vec3(0, 0.39f, 0), {1.42f, 0.78f, 1.05f}, carton);
            drawBox(viewProjection, crate + glm::vec3(0, 0.40f, 0.54f), {1.34f, 0.67f, 0.025f}, {0.82f, 0.57f, 0.37f});
            drawBox(viewProjection, crate + glm::vec3(0, 0.41f, 0.56f), {1.19f, 0.52f, 0.018f}, {0.88f, 0.68f, 0.49f});
            drawText(viewProjection, "MINT FRESH", crate + glm::vec3(0, 0.45f, 0.575f), 0.105f, {0.37f, 0.30f, 0.22f});
        }
        if (!boxOpen) {
            for (float side : {-1.0f, 1.0f}) {
                parentTransform_ = glm::translate(glm::mat4(1.0f), crate + glm::vec3(0, 0.80f, side * 0.28f));
                drawBox(viewProjection, glm::vec3(0), {1.44f, 0.045f, 0.51f}, {0.84f, 0.65f, 0.46f});
                parentTransform_ = glm::mat4(1.0f);
            }
        }
    }

    if (staff && staff->active() && staff->heldProduct() >= 0 && !staff->transferActive()) {
        const auto frame = glm::inverse(camera.viewMatrix());
        parentTransform_ = frame * glm::translate(glm::mat4(1.0f), {0.30f, -0.42f, -0.94f}) *
            glm::rotate(glm::mat4(1.0f), glm::radians(15.0f), glm::vec3(1, 0, 0));
        drawProduct(viewProjection, machine.products()[static_cast<std::size_t>(staff->heldProduct())], glm::vec3(0), false, 0.0f, true);
        parentTransform_ = frame * glm::translate(glm::mat4(1.0f), {0.44f, -0.58f, -1.02f}) *
            glm::rotate(glm::mat4(1.0f), glm::half_pi<float>(), glm::vec3(0, 0, 1));
        drawHand(viewProjection, false, true);
        parentTransform_ = glm::mat4(1.0f);
    }
    if (staff && staff->active() && staff->doorOpen() && staff->heldProduct() >= 0 && staff->hoveredSlot() >= 0) {
        const int slot = staff->hoveredSlot();
        const auto bin = machine.productPosition(slot);
        const bool valid = staff->canPlaceInHovered(machine);
        const glm::vec3 tint = valid ? glm::vec3(0.22f, 0.95f, 0.56f) : glm::vec3(0.96f, 0.24f, 0.21f);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        drawMesh(viewProjection, {bin.x, bin.y, 0.48f - machine.products()[static_cast<std::size_t>(slot)].stock * 0.31f},
                 {0.25f, 0.37f, 0.24f}, tint, sphereFirst_, sphereCount_, 0.42f, 0.3f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    if (staff && staff->transferActive() && staff->transferProduct() >= 0) {
        parentTransform_ = glm::translate(glm::mat4(1.0f), staff->transferPosition()) *
            glm::rotate(glm::mat4(1.0f), glm::radians(-12.0f), glm::vec3(0, 0, 1));
        drawProduct(viewProjection, machine.products()[static_cast<std::size_t>(staff->transferProduct())], glm::vec3(0), false, 0.0f, true);
        parentTransform_ = glm::mat4(1.0f);
    }
    if (staff && staff->active() && staff->doorBusy()) {
        const auto frame = glm::inverse(camera.viewMatrix());
        const glm::vec3 rest(frame * glm::vec4(0.34f, -0.48f, -0.96f, 1.0f));
        const glm::vec3 lockPosition{1.04f, 3.08f, 1.47f};
        const bool keyTurn = staff->doorPhase() == StaffMode::DoorPhase::Unlocking ||
                             staff->doorPhase() == StaffMode::DoorPhase::Locking;
        const float reach = keyTurn ? staff->doorActionProgress() * staff->doorActionProgress() *
            (3.0f - 2.0f * staff->doorActionProgress()) : 1.0f;
        const glm::vec3 handAt = glm::mix(rest, lockPosition, reach);
        parentTransform_ = glm::translate(glm::mat4(1.0f), handAt) * glm::mat4_cast(glm::quat_cast(glm::mat3(frame))) *
            glm::rotate(glm::mat4(1.0f), glm::radians(82.0f), glm::vec3(0, 0, 1));
        drawHand(viewProjection, true, false);
        if (keyTurn) {
            parentTransform_ *= glm::translate(glm::mat4(1.0f), {0.04f, 0.19f, 0.025f}) *
                glm::rotate(glm::mat4(1.0f), glm::radians(staff->doorActionProgress() * 90.0f), glm::vec3(0, 0, 1));
            drawCylinder(viewProjection, glm::vec3(0), {0.018f, 0.13f, 0.018f}, {0.72f, 0.75f, 0.67f});
            drawCylinder(viewProjection, {0, 0.075f, 0}, {0.05f, 0.02f, 0.02f}, {0.82f, 0.78f, 0.55f});
        }
        parentTransform_ = glm::mat4(1.0f);
    }

    // Dedicated cream brand fascia above the glass.
    drawBox(viewProjection, {0.0f, 5.38f, 0.69f}, {4.48f, 0.40f, 0.12f}, cream);
    drawText(viewProjection, "MINT FRESH", {0.24f, 5.38f, 0.76f}, 0.24f, deepMint);
    drawText(viewProjection, "VENDING MACHINE", {0.24f, 5.22f, 0.76f}, 0.075f, deepMint);
    drawCylinder(viewProjection, {-1.47f, 5.35f, 0.77f}, {0.19f, 0.17f, 0.07f}, mint);
    drawMesh(viewProjection, {-1.47f, 5.47f, 0.77f}, {0.19f, 0.20f, 0.07f},
             mint, coneFirst_, coneCount_);

    // Rounded corner bumpers and mint details complete the friendly silhouette.
    for (int side : {-1, 1}) {
        for (int end : {-1, 1}) {
            drawCylinder(viewProjection,
                         {static_cast<float>(side) * 2.40f,
                          end < 0 ? 0.12f : 5.55f, 0.64f},
                         {0.12f, 0.20f, 0.12f}, mint);
        }
    }

    suppressGeometry_ = false;
    if (animation.delivered()) {
        const auto moving = animation.deliveryPosition(machine.productPosition(animation.productIndex()));
        parentTransform_ = glm::translate(glm::mat4(1), moving) *
            glm::rotate(glm::mat4(1), glm::radians(animation.deliveryRotation()), glm::vec3(0, 0, 1));
        drawProduct(viewProjection, machine.products()[animation.productIndex()], glm::vec3(0), false);
        parentTransform_ = glm::mat4(1);
        drawBox(viewProjection, {-0.43f, 0.83f, 1.02f}, {0.65f, 0.035f, 0.03f}, {0.32f, 0.95f, 0.56f}, 0.8f);
    }
    // Rounded recycling station: inset mint facade, raised hood and recessed opening.
    drawBox(viewProjection, {-4.9f, 0.04f, 0.4f}, {1.22f, 0.15f, 1.12f}, deepMint);
    drawBox(viewProjection, {-4.9f, 0.84f, 0.4f}, {1.15f, 1.55f, 1.04f}, cream);
    drawBox(viewProjection, {-4.9f, 0.85f, 0.934f}, {0.98f, 1.27f, 0.035f}, mint);
    drawBox(viewProjection, {-4.9f, 1.65f, 0.4f}, {1.20f, 0.12f, 1.1f}, deepMint);
    drawBox(viewProjection, {-4.9f, 1.718f, 0.4f}, {0.84f, 0.02f, 0.72f}, {0.075f, 0.13f, 0.11f});
    drawBox(viewProjection, {-5.43f, 1.84f, 0.4f}, {0.14f, 0.34f, 1.05f}, cream);
    drawBox(viewProjection, {-4.37f, 1.84f, 0.4f}, {0.14f, 0.34f, 1.05f}, cream);
    drawBox(viewProjection, {-4.9f, 1.84f, -0.07f}, {1.08f, 0.34f, 0.12f}, mintLight);
    drawBox(viewProjection, {-4.9f, 2.04f, 0.4f}, {1.24f, 0.14f, 1.12f}, cream);
    drawBox(viewProjection, {-4.9f, 1.988f, 0.4f}, {0.83f, 0.015f, 0.50f}, {0.73f, 0.92f, 0.81f}, 0.25f);
    drawText(viewProjection, "RECYCLE", {-4.9f, 0.65f, 0.966f}, 0.11f, deepMint);
    drawText(viewProjection, "CANS - BOTTLES", {-4.9f, 0.40f, 0.966f}, 0.055f, deepMint);
    for (int side = 0; side < 3; ++side) {
        parentTransform_ = glm::translate(glm::mat4(1), {-4.9f, 1.05f, 0.97f}) *
            glm::rotate(glm::mat4(1), glm::radians(side * 120.0f), glm::vec3(0, 0, 1));
        drawBox(viewProjection, {0, 0.14f, 0}, {0.24f, 0.045f, 0.012f}, deepMint);
        drawBox(viewProjection, {0.11f, 0.11f, 0}, {0.045f, 0.11f, 0.014f}, deepMint);
    }
    parentTransform_ = glm::mat4(1);
    if (drink.tossing()) {
        const auto frame = glm::inverse(camera.viewMatrix());
        const glm::vec3 start(frame * glm::vec4(0.34f, -0.34f, -1.05f, 1));
        const float t = glm::clamp(drink.tossProgress(), 0.0f, 1.0f);
        const auto position = glm::mix(start, drink.trashTarget(), t) + glm::vec3(0, std::sin(t * glm::pi<float>()) * 0.7f, 0);
        parentTransform_ = glm::translate(glm::mat4(1), position) * glm::rotate(glm::mat4(1), t * 4, glm::vec3(1, 0, 1));
        drawProduct(viewProjection, drink.product(), glm::vec3(0), false, 1);
        parentTransform_ = glm::mat4(1);
    }
    if (!reflectionPass_ && !camera.presentationActive() && !cash.active() && !animation.pressing()) drawHeldDrink(viewProjection, camera, drink);
    if (!reflectionPass_) {
        drawPressHand(viewProjection, camera, animation);
        drawCash(viewProjection, camera, cash);
    }
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glBindVertexArray(0);
    glUseProgram(0);
}

void Renderer::drawCash(const glm::mat4& vp, const Camera& camera, const CashInteraction& cash) {
    if (!cash.active()) return;
    const auto cameraFrame = glm::inverse(camera.viewMatrix());
    const auto heldFrame = cameraFrame * glm::translate(glm::mat4(1.0f), {0.35f, -0.34f, -0.95f});
    const glm::vec3 heldPosition(heldFrame[3]);
    const auto heldRotation = glm::quat_cast(glm::mat3(cameraFrame));
    const auto slotRotation = glm::angleAxis(glm::radians(86.0f), glm::vec3(1, 0, 0));
    const bool returning = cash.state() == CashInteraction::State::Returning ||
        cash.state() == CashInteraction::State::AwaitingCollection || cash.state() == CashInteraction::State::Collecting;
    const float p = cash.progress();
    const auto ease = [](float t) { t = glm::clamp(t, 0.0f, 1.0f); return t * t * (3 - 2 * t); };
    float reach = 0.0f;
    glm::vec3 slot{1.69f, returning ? 1.91f : 2.55f, 0.98f};
    if (cash.state() == CashInteraction::State::Inserting)
        reach = ease(p / 0.45f) * (1.0f - ease((p - 0.82f) / 0.18f));
    if (returning) reach = cash.state() == CashInteraction::State::Collecting ? 1.0f - ease(p) : 1.0f;
    const auto handPosition = heldPosition;
    parentTransform_ = glm::translate(glm::mat4(1), handPosition) * glm::mat4_cast(heldRotation);
    parentTransform_ *= glm::translate(glm::mat4(1), {0, -0.10f, 0.07f});
    drawHand(vp, false, true);
    // Only the banknotes travel; the hand remains beside the camera.
    glm::vec3 billPosition = glm::mix(heldPosition, slot, reach);
    if (cash.state() == CashInteraction::State::Inserting && p > 0.45f)
        billPosition = slot + glm::vec3(0, 0, -0.55f * ease((p - 0.45f) / 0.43f));
    if (cash.state() == CashInteraction::State::Returning)
        billPosition = slot + glm::vec3(0, 0, -0.40f * (1.0f - ease(p)));
    if (cash.state() != CashInteraction::State::Inserting || p < 0.90f) {
        const auto billRotation = cash.state() == CashInteraction::State::Inserting && p > 0.45f ? slotRotation : glm::slerp(heldRotation, slotRotation, reach);
        parentTransform_ = glm::translate(glm::mat4(1), billPosition) * glm::mat4_cast(billRotation);
        const auto noteFrame = parentTransform_;
        int remaining = cash.amount();
        const std::array<int, 6> denominations{{50000, 20000, 10000, 5000, 2000, 1000}};
        int noteCount = 0;
        do {
            int denomination = cash.amount();
            if (returning) {
                denomination = 1000;
                for (int value : denominations) if (remaining >= value) { denomination = value; break; }
            }
            parentTransform_ = noteFrame * glm::translate(glm::mat4(1),
                {noteCount * 0.015f, noteCount * 0.008f, noteCount * 0.012f});
            const glm::vec3 noteColor = denomination == 10000 ? glm::vec3(0.86f, 0.68f, 0.35f) :
                denomination == 20000 ? glm::vec3(0.45f, 0.65f, 0.88f) : glm::vec3(0.88f, 0.61f, 0.74f);
            drawBox(vp, {0, 0, 0.02f}, {0.56f, 0.25f, 0.008f}, noteColor);
            drawBox(vp, {0, 0, 0.026f}, {0.51f, 0.21f, 0.003f}, glm::mix(noteColor, glm::vec3(1), 0.24f));
            for (int i = 0; i < 5; ++i)
                drawBox(vp, {-0.23f + i * 0.022f, 0, 0.03f}, {0.008f, 0.18f, 0.002f}, noteColor * 0.8f);
            drawCylinder(vp, {0.17f, 0, 0.03f}, {0.09f, 0.11f, 0.01f}, noteColor);
            drawText(vp, std::to_string(denomination), {0.03f, 0.02f, 0.036f}, 0.052f, {0.20f, 0.29f, 0.24f});
            drawText(vp, "VND", {0.03f, -0.06f, 0.036f}, 0.035f, {0.20f, 0.29f, 0.24f});
            remaining -= denomination;
            ++noteCount;
        } while (returning && remaining > 0 && noteCount < 20);

    }
    parentTransform_ = glm::mat4(1.0f);
}

void Renderer::drawPressHand(const glm::mat4& vp, const Camera& camera, const Animation& animation) {
    if (!animation.pressing()) return;
    const int key = animation.pressedIndex();
    const float p = animation.pressProgress();
    const auto smooth = [](float t) { t = glm::clamp(t, 0.0f, 1.0f); return t * t * (3 - 2 * t); };
    const float reach = smooth(p / 0.44f) * (1 - smooth((p - 0.69f) / 0.31f));
    const auto cameraFrame = glm::inverse(camera.viewMatrix());
    const auto rest = cameraFrame * glm::vec4(0.38f, -0.50f, -1.0f, 1);
    const glm::vec3 button{1.46f + key % 3 * 0.22f, 3.70f - key / 3 * 0.22f,
                           0.80f - animation.buttonDepth(key)};
    const auto palm = glm::mix(glm::vec3(rest), button + glm::vec3(0, -0.26f, 0.05f), reach);
    parentTransform_ = glm::translate(glm::mat4(1), palm);
    drawHand(vp, true, false);
    parentTransform_ = glm::mat4(1);
}

void Renderer::drawHeldDrink(const glm::mat4& vp, const Camera& camera, const HeldDrink& drink) {
    if (!drink.holding()) return;
    const auto cameraFrame = glm::inverse(camera.viewMatrix());
    const float p = drink.openingProgress();
    const float examine = drink.opening() ? std::sin(p * glm::pi<float>()) : 0;
    const float sip = drink.drinkBlend();
    auto localPosition = glm::mix(glm::vec3(0.34f, -0.34f, -1.05f), glm::vec3(0.06f, -0.14f, -0.60f), sip);
    localPosition = glm::mix(localPosition, glm::vec3(0.10f, -0.20f, -0.86f), examine);
    localPosition = glm::mix(localPosition, glm::vec3(0, -0.08f, -drink.inspectDistance()), drink.inspectBlend());
    glm::vec3 worldPosition(cameraFrame * glm::vec4(localPosition, 1));
    auto heldRotation = glm::quat_cast(glm::mat3(cameraFrame)) *
        glm::angleAxis(glm::radians(15.0f + 60.0f * sip + examine * 15.0f), glm::vec3(1, 0, 0));
    const auto gripRotation = heldRotation;
    heldRotation *= glm::angleAxis(glm::radians(drink.inspectYaw() * drink.inspectBlend()), glm::vec3(0, 1, 0)) *
                    glm::angleAxis(glm::radians(drink.inspectPitch() * drink.inspectBlend()), glm::vec3(1, 0, 0));
    if (drink.pickingUp()) {
        const float t = drink.pickupProgress();
        const float smooth = t * t * (3 - 2 * t);
        worldPosition = glm::mix(drink.trayPosition(), worldPosition, smooth);
        heldRotation = glm::slerp(drink.pickupFromTable() ? glm::quat(1, 0, 0, 0) : glm::angleAxis(glm::radians(90.0f), glm::vec3(0, 0, 1)), heldRotation, smooth);
    }
    parentTransform_ = glm::translate(glm::mat4(1), worldPosition) * glm::mat4_cast(heldRotation);
    const auto bottleFrame = parentTransform_;
    drawProduct(vp, drink.product(), glm::vec3(0), false, p);
    if (drink.time() < 3.5f) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for (int i = 0; i < 8; ++i) {
            const float rise = std::fmod(drink.time() * 0.15f + i * 0.07f, 0.45f);
            const float opacity = 0.16f * (1 - drink.time() / 3.5f) * (1 - rise / 0.5f);
            drawMesh(vp, {std::sin(i * 2.4f) * 0.18f, 0.3f + rise, std::cos(i * 2.4f) * 0.12f},
                     {0.035f, 0.065f, 0.035f}, {0.90f, 0.97f, 1.0f}, sphereFirst_, sphereCount_, opacity);
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    const glm::vec3 relaxedPosition(cameraFrame * glm::vec4(0.32f, -0.42f, -1.0f, 1));
    const auto handPosition = glm::mix(worldPosition, relaxedPosition, drink.inspectBlend());
    const auto handRotation = drink.pickingUp() ?
        glm::slerp(gripRotation, heldRotation, drink.pickupProgress()) : gripRotation;
    parentTransform_ = glm::translate(glm::mat4(1), handPosition) * glm::mat4_cast(handRotation) *
        glm::translate(glm::mat4(1), {0.14f, -0.16f, 0.13f}) *
        glm::rotate(glm::mat4(1), glm::half_pi<float>(), glm::vec3(0, 0, 1));
    drawHand(vp, false, true);
    if (drink.opening()) {
        const bool bottle = drink.product().type == ProductType::Bottle;
        const float reach = std::clamp(p / 0.20f, 0.0f, 1.0f) * (1 - std::clamp((p - 0.90f) / 0.10f, 0.0f, 1.0f));
        const float twist = std::clamp((p - 0.15f) / 0.65f, 0.0f, 1.0f);
        const float remove = std::clamp((p - 0.8f) / 0.2f, 0.0f, 1.0f);
        const glm::vec3 target = bottle ? glm::vec3(remove * 0.30f, 0.49f + twist * 0.16f + remove * 0.15f, 0) : glm::vec3(0, 0.39f, 0.07f);
        const auto handPosition = glm::mix(glm::vec3(-0.45f, -0.20f, 0.05f), target, reach);
        parentTransform_ = bottleFrame * glm::translate(glm::mat4(1), handPosition);
        parentTransform_ *= glm::translate(glm::mat4(1), {-0.17f, 0.02f, 0}) *
            glm::rotate(glm::mat4(1), -glm::half_pi<float>(), glm::vec3(0, 0, 1));
        drawHand(vp, !bottle, bottle);
    }
    parentTransform_ = glm::mat4(1);
}

void Renderer::createProductTextures() {
    constexpr int width = 512, height = 256;
    const auto products = createProducts();
    const std::array<const char*, 12> names{{"COLA", "SODA", "ENERGY", "LEMON", "WATER", "ORANGE", "APPLE", "PEACH", "MILK TEA", "MILK", "COFFEE", "MATCHA"}};
    glGenTextures(12, productTextures_);
    for (int index = 0; index < 12; ++index) {
        std::vector<unsigned char> pixels(width * height * 3);
        auto paint = [&](int x, int y, glm::vec3 color) {
            x = (x % width + width) % width;
            if (y < 0 || y >= height) return;
            for (int channel = 0; channel < 3; ++channel)
                pixels[(y * width + x) * 3 + channel] = static_cast<unsigned char>(glm::clamp(color[channel], 0.0f, 1.0f) * 255);
        };
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            auto color = products[index].color;
            if ((x + y / 2) % 90 < 12) color = glm::mix(color, glm::vec3(1), 0.28f);
            if (y > 88 && y < 164) color = {0.97f, 0.95f, 0.86f};
            paint(x, y, color);
        }
        auto lettering = [&](const std::string& text, int center, int y, int scale) {
            const int left = center - static_cast<int>(text.size()) * 6 * scale / 2;
            for (int i = 0; i < static_cast<int>(text.size()); ++i) {
                const auto code = alphabet.find(text[i]);
                if (code == std::string::npos) continue;
                for (int row = 0; row < 7; ++row) for (int col = 0; col < 5; ++col)
                    if (glyphs[code][row] & (1 << (4 - col)))
                        for (int dx = 0; dx < scale; ++dx) for (int dy = 0; dy < scale; ++dy)
                            paint(left + (i * 6 + col) * scale + dx, y + (6 - row) * scale + dy, {0.13f, 0.28f, 0.23f});
            }
        };
        for (int center : {0, 128, 256, 384}) {
            lettering(names[index], center, 130, 2);
            lettering(productCode(index) + "  " + std::to_string(static_cast<int>(products[index].price / 1000)) + "K", center, 105, 1);
        }
        glBindTexture(GL_TEXTURE_2D, productTextures_[index]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::ensureReflectionTarget(int width, int height) {
    if (reflectionFbo_ && width == reflectionWidth_ && height == reflectionHeight_) return;
    if (!reflectionFbo_) {
        glGenFramebuffers(1, &reflectionFbo_);
        glGenTextures(1, &reflectionTexture_);
        glGenRenderbuffers(1, &reflectionDepth_);
    }
    reflectionWidth_ = width; reflectionHeight_ = height;
    glBindTexture(GL_TEXTURE_2D, reflectionTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindRenderbuffer(GL_RENDERBUFFER, reflectionDepth_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, reflectionFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, reflectionTexture_, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, reflectionDepth_);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Could not create floor reflection framebuffer");
}

void Renderer::drawEnvironment(const glm::mat4& vp) {
    const glm::vec3 stone{0.72f, 0.75f, 0.71f};
    const glm::vec3 metal{0.23f, 0.30f, 0.30f};
    const glm::vec3 oak{0.61f, 0.40f, 0.23f};
    // A distant sky surrounds an open forecourt; there are no walls or ceiling around the machine.
    skyMaterial_ = true;
    glDepthFunc(GL_LEQUAL);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    drawMesh(vp, {0, 22, -5}, {160, 130, 160}, {0.73f, 0.85f, 0.94f}, 0, 36);
    skyMaterial_ = false;
    glDepthFunc(GL_LESS);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe_ ? GL_LINE : GL_FILL);
    if (!reflectionPass_) {
        floorMaterial_ = true;
        drawMesh(vp, {-3, -0.16f, 14}, {90, 0.12f, 80}, stone, 0, 36);
        floorMaterial_ = false;
    }
    drawCampusArchitecture(vp);
    drawLectureBlocks(vp);
    drawFountain(vp);
    drawStudents(vp);
    const auto initial = parentTransform_;
    auto plant = [&](glm::vec3 base, float scale, bool palm) {
        parentTransform_ = glm::translate(glm::mat4(1), base) * glm::scale(glm::mat4(1), glm::vec3(scale));
        const auto frame = parentTransform_;
        drawCylinder(vp, {0, 0.50f, 0}, {1.1f, 1.1f, 1.1f}, {0.82f, 0.80f, 0.71f});
        drawCylinder(vp, {0, 1.035f, 0}, {1.12f, 0.05f, 1.12f}, {0.66f, 0.64f, 0.52f});
        drawCylinder(vp, {0, 1.07f, 0}, {0.99f, 0.015f, 0.99f}, {0.22f, 0.19f, 0.14f});
        drawCylinder(vp, {0, palm ? 2.25f : 1.55f, 0}, {0.12f, palm ? 3.0f : 1.3f, 0.12f}, oak);
        for (int leaf = 0; leaf < (palm ? 10 : 9); ++leaf) {
            const float a = leaf * 2.39996f;
            const float height = palm ? 3.6f : 1.7f + (leaf % 3) * 0.25f;
            const auto crown = frame * glm::translate(glm::mat4(1), {0, height, 0}) *
                glm::rotate(glm::mat4(1), a, glm::vec3(0, 1, 0));
            for (int segment = 0; segment < 5; ++segment) {
                const float t0 = segment / 5.0f, t1 = (segment + 1) / 5.0f;
                auto point = [&](float t) {
                    return glm::vec3((palm ? 1.65f : 0.90f) * t,
                        0.48f * std::sin(t * glm::pi<float>()) - (palm ? 0.60f : 0.25f) * t * t, 0);
                };
                const auto start = point(t0), end = point(t1);
                const auto direction = end - start;
                const float mid = (t0 + t1) * 0.5f;
                parentTransform_ = crown * glm::translate(glm::mat4(1), (start + end) * 0.5f) *
                    glm::rotate(glm::mat4(1), std::atan2(-direction.x, direction.y), glm::vec3(0, 0, 1));
                const float leafWidth = 0.04f + 0.22f * std::sin(mid * glm::pi<float>());
                drawCylinder(vp, glm::vec3(0), {leafWidth, glm::length(direction) * 1.08f, 0.035f},
                    leaf % 2 ? glm::vec3(0.20f, 0.39f, 0.23f) : glm::vec3(0.31f, 0.49f, 0.28f), true);
            }
        }
        parentTransform_ = initial;
    };
    // Exactly two trees bracket the left-side row of amenities.
    for (float x : {-13.0f, 13.0f}) plant({x, -0.09f, -0.2f}, 1.0f, true);
    // Wood-and-metal outdoor benches sit either side of the circulation space.
    for (float x : {-9.0f, 9.0f}) {
        for (int slat = 0; slat < 5; ++slat) {
            drawBox(vp, {x, 1.08f, -0.35f + slat * 0.18f}, {4.7f, 0.12f, 0.13f}, oak);
            drawBox(vp, {x, 1.48f + slat * 0.18f, -0.50f}, {4.7f, 0.12f, 0.14f}, oak);
        }
        for (float dx : {-1.7f, 1.7f}) drawBox(vp, {x + dx, 0.48f, 0.0f}, {0.13f, 1.1f, 0.7f}, metal);

        // ---- Cột đèn bên ghế ngồi (chỉ sáng ban đêm) ----
        // Trụ đèn đứng phía sau lưng ghế (z âm = phía tòa nhà)
        parentTransform_ = initial;
        const glm::vec3 pole{x, 0.0f, -1.4f};  // phía sau lưng ghế
        // Thân trụ sơn đen
        drawMesh(vp, pole + glm::vec3(0, 2.0f, 0), {0.08f, 4.0f, 0.08f},
                 {0.22f, 0.24f, 0.26f}, 0, 36);
        // Cánh tay đèn nằm ngang chìa về phía ghế (+z)
        drawMesh(vp, pole + glm::vec3(0, 4.05f, 0.3f), {0.07f, 0.07f, 0.6f},
                 {0.22f, 0.24f, 0.26f}, 0, 36);
        // Chóa đèn hướng xuống (đầu cánh tay)
        drawMesh(vp, pole + glm::vec3(0, 3.95f, 0.55f), {0.40f, 0.14f, 0.40f},
                 {0.26f, 0.28f, 0.30f}, cylinderFirst_, cylinderCount_);

        // Đèn 2 cột đang TẮT: chỉ vẽ bóng đèn dạng kính mờ, không phát sáng.
        // Đổi benchLampsOn = true để bật lại.
        constexpr bool benchLampsOn = false;
        if (!benchLampsOn) {
            drawMesh(vp, pole + glm::vec3(0, 3.84f, 0.55f), {0.28f, 0.13f, 0.28f},
                     {0.55f, 0.56f, 0.54f}, cylinderFirst_, cylinderCount_);
        }
        if (benchLampsOn) {
            // Cường độ sáng: đêm rất mạnh, ngày vừa
            const float I = nightMode_ ? 1.0f : 0.55f;

            // === Bóng đèn lõi — sáng rực ===
            drawMesh(vp, pole + glm::vec3(0, 3.84f, 0.55f), {0.28f, 0.13f, 0.28f},
                     {1.0f, 0.95f, 0.70f},
                     cylinderFirst_, cylinderCount_, 1.0f, 2.5f);

            glEnable(GL_BLEND);
            // *** ADDITIVE BLENDING — cộng sáng lên nền, giống đèn thật ***
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);

            // === Hào quang tầng 1: gần bóng, sáng đậm ===
            drawMesh(vp, pole + glm::vec3(0, 3.84f, 0.55f), {1.6f, 0.9f, 1.6f},
                     {1.0f, 0.90f, 0.50f}, cylinderFirst_, cylinderCount_,
                     0.35f * I, 1.0f);
            // === Hào quang tầng 2: lớn hơn ===
            drawMesh(vp, pole + glm::vec3(0, 3.84f, 0.55f), {3.0f, 1.4f, 3.0f},
                     {1.0f, 0.80f, 0.40f}, cylinderFirst_, cylinderCount_,
                     0.15f * I, 1.0f);
            // === Hào quang tầng 3: lan tỏa xa ===
            drawMesh(vp, pole + glm::vec3(0, 3.84f, 0.55f), {5.0f, 2.2f, 5.0f},
                     {1.0f, 0.72f, 0.30f}, cylinderFirst_, cylinderCount_,
                     0.06f * I, 1.0f);

            // === Nón sáng chiếu xuống ===
            drawMesh(vp, pole + glm::vec3(0, 3.0f, 0.55f), {1.4f, 2.0f, 1.4f},
                     {1.0f, 0.92f, 0.55f}, cylinderFirst_, cylinderCount_,
                     0.28f * I, 1.0f);
            drawMesh(vp, pole + glm::vec3(0, 2.0f, 0.55f), {2.8f, 3.8f, 2.8f},
                     {1.0f, 0.85f, 0.45f}, cylinderFirst_, cylinderCount_,
                     0.14f * I, 1.0f);
            drawMesh(vp, pole + glm::vec3(0, 1.0f, 0.55f), {4.5f, 5.8f, 4.5f},
                     {1.0f, 0.78f, 0.35f}, cylinderFirst_, cylinderCount_,
                     0.06f * I, 1.0f);

            // === Vệt sáng trên sàn (light pool) ===
            drawMesh(vp, pole + glm::vec3(0, 0.04f, 0.55f), {3.5f, 0.05f, 3.5f},
                     {1.0f, 0.90f, 0.55f}, cylinderFirst_, cylinderCount_,
                     0.40f * I, 1.0f);
            drawMesh(vp, pole + glm::vec3(0, 0.03f, 0.55f), {5.5f, 0.05f, 5.5f},
                     {1.0f, 0.82f, 0.42f}, cylinderFirst_, cylinderCount_,
                     0.18f * I, 1.0f);
            drawMesh(vp, pole + glm::vec3(0, 0.02f, 0.55f), {8.0f, 0.05f, 8.0f},
                     {1.0f, 0.75f, 0.35f}, cylinderFirst_, cylinderCount_,
                     0.06f * I, 1.0f);

            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }
    parentTransform_ = initial;
}

void Renderer::drawCampusArchitecture(const glm::mat4& vp) {
    const auto previous = parentTransform_;
    parentTransform_ = CampusLayout::campusToStation();
    auto box = [&](glm::vec3 position, glm::vec3 size, glm::vec3 color, float emissive = 0.0f) {
        drawMesh(vp, position, size, color, 0, 36, 1.0f, emissive);
    };
    // Màu sắc tường/khung/kính sẽ tối hơn vào ban đêm
    const float wallBright = nightMode_ ? 0.35f : 1.0f;
    const glm::vec3 wall{0.87f * wallBright, 0.89f * wallBright, 0.85f * wallBright};
    const glm::vec3 frame{0.43f * wallBright, 0.56f * wallBright, 0.59f * wallBright};
    const glm::vec3 glass{0.22f * wallBright, 0.47f * wallBright, 0.64f * wallBright};
    const glm::vec3 stone{0.56f * wallBright, 0.64f * wallBright, 0.61f * wallBright};

    // Hàm tạo ánh sáng cửa sổ ngẫu nhiên theo vị trí (không thay đổi theo thời gian)
    auto windowEmissive = [&](float x, float y, float building) -> float {
        if (!nightMode_) return 0.0f;
        // Hash ngẫu nhiên từ vị trí để quyết định phòng có đèn hay không
        float h = std::fmod(std::abs(x * 7.3f + y * 13.1f + building * 31.7f), 1.0f);
        return h > 0.38f ? 0.85f : 0.0f; // ~62% số phòng có đèn
    };
    auto windowColor = [&](float x, float y, float building) -> glm::vec3 {
        float h = std::fmod(std::abs(x * 7.3f + y * 13.1f + building * 31.7f), 1.0f);
        // Màu đèn: vàng ấm (đèn học) hoặc trắng (đèn LED)
        return h > 0.65f ? glm::vec3(1.0f, 0.95f, 0.70f) : glm::vec3(0.90f, 0.95f, 1.0f);
    };

    for (float x : {-16.0f, 16.0f}) {
        box({x, 8.4f, -27.0f}, {18.2f, 17.0f, 3.8f}, wall);
        box({x, 16.9f, -27.0f}, {18.7f, 0.17f, 4.1f}, {0.77f * wallBright, 0.37f * wallBright, 0.34f * wallBright});
        for (int column = 0; column < 6; ++column) {
            const float px = x - 7.5f + column * 3.0f;
            box({px, 8.5f, -25.07f}, {0.035f, 16.6f, 0.025f}, {0.72f * wallBright, 0.77f * wallBright, 0.75f * wallBright});
            for (int floor = 0; floor < 3; ++floor) {
                const float py = 2.9f + floor * 5.0f;
                const float ew = windowEmissive(px, py, x);
                const glm::vec3 wc = windowColor(px, py, x);
                box({px + 1.2f, py, -24.99f}, {1.45f, 2.25f, 0.08f}, frame);
                // Kính cửa sổ: phát sáng vàng/trắng ban đêm nếu có đèn
                box({px + 1.2f, py, -24.93f}, {1.25f, 2.04f, 0.035f}, nightMode_ && ew > 0.0f ? wc : glass, ew);
                box({px + 1.2f, py, -24.89f}, {0.035f, 2.04f, 0.02f}, {0.74f * wallBright, 0.83f * wallBright, 0.82f * wallBright});
            }
        }
        for (float y : {0.8f, 5.8f, 10.8f, 15.8f})
            box({x, y, -25.04f}, {18.1f, 0.04f, 0.025f}, {0.72f * wallBright, 0.77f * wallBright, 0.75f * wallBright});
    }
    box({0, 10.1f, -28}, {14, 20.4f, 3.2f}, frame);
    box({0, 15.2f, -26.30f}, {13.5f, 8.9f, 0.12f}, glass);
    box({0, 20.5f, -27.7f}, {14.3f, 0.23f, 3.8f}, {0.92f * wallBright, 0.75f * wallBright, 0.36f * wallBright});
    for (int column = 0; column < 6; ++column)
        box({-6.6f + column * 2.65f, 15.2f, -26.19f}, {0.065f, 8.8f, 0.05f}, {0.65f * wallBright, 0.78f * wallBright, 0.80f * wallBright});
    for (float y : {12.0f, 14.8f, 17.6f, 19.5f})
        box({0, y, -26.19f}, {13.5f, 0.065f, 0.05f}, {0.65f * wallBright, 0.78f * wallBright, 0.80f * wallBright});
    // Mặt kính tòa chính phát sáng nhẹ ban đêm
    if (nightMode_) {
        box({0, 15.2f, -26.26f}, {13.5f, 8.9f, 0.06f}, {0.95f, 0.92f, 0.78f}, 0.55f);
    }
    drawText(vp, "V", {-1.2f, 14.9f, -26.03f}, 1.65f, {0.90f, 0.25f, 0.19f});
    drawText(vp, "K", {0, 14.9f, -26.03f}, 1.65f, {0.98f, 0.72f, 0.16f});
    drawText(vp, "U", {1.2f, 14.9f, -26.03f}, 1.65f, {0.25f, 0.30f, 0.66f});
    box({0, 4.2f, -26.20f}, {12.5f, 7.7f, 0.10f}, {0.20f * wallBright, 0.32f * wallBright, 0.37f * wallBright});
    for (float fx : {-5.8f, -2.1f, 2.1f, 5.8f})
        box({fx, 4.1f, -26.05f}, {0.10f, 7.4f, 0.09f}, {0.65f * wallBright, 0.74f * wallBright, 0.74f * wallBright});
    box({0, 4.6f, -26.04f}, {12.4f, 0.09f, 0.09f}, {0.65f * wallBright, 0.74f * wallBright, 0.74f * wallBright});
    box({0, 8.5f, -23.5f}, {18.5f, 0.38f, 6}, wall);
    for (float fx : {-7.3f, 7.3f}) box({fx, 4.2f, -21.5f}, {0.42f, 8.5f, 0.42f}, frame);
    // ---- Bảng hiệu trường ----
    // Ban đêm: nền bảng sáng (emissive), chữ màu sáng hơn
    {
        const float signBoardEmissive = nightMode_ ? 0.55f : 0.0f;
        // Nền bảng hiệu: ban đêm dùng màu kem sáng + emissive để chữ nổi rõ
        const glm::vec3 signBg = nightMode_
            ? glm::vec3(0.96f, 0.94f, 0.82f)                                            // kem sáng
            : glm::vec3(0.95f * wallBright, 0.94f * wallBright, 0.84f * wallBright);    // ngày: theo wallBright
        box({0, 9.5f, -20.43f}, {18.6f, 1.8f, 0.18f}, signBg, signBoardEmissive);

        // Chữ: ban đêm dùng màu tươi sáng để đọc được rõ
        const glm::vec3 textMain = nightMode_ ? glm::vec3(0.95f, 0.22f, 0.14f)  // đỏ tươi
                                              : glm::vec3(0.61f, 0.25f, 0.23f); // đỏ nâu
        const glm::vec3 textSub  = nightMode_ ? glm::vec3(0.15f, 0.22f, 0.60f)  // xanh đậm
                                              : glm::vec3(0.39f, 0.40f, 0.31f); // xám olive
        // Chữ nằm ở z=-20.30, trước nền (-20.43) nhưng SAU viền LED (-20.22)
        drawText(vp, "TRUONG DAI HOC CNTT - TT VIET HAN", {0, 9.85f, -20.30f}, 0.40f, textMain);
        drawText(vp, "NHAN BAN - PHUNG SU - KHAI PHONG",  {0, 9.17f, -20.30f}, 0.29f, textSub);
    }

    // ---- Dãy đèn LED viền bảng hiệu trường ----
    {
        // Nhấp nháy nhẹ theo thời gian (chỉ ban đêm)
        const float flicker = nightMode_
            ? (0.85f + 0.15f * std::sin(sceneTime_ * 3.1f) * std::sin(sceneTime_ * 1.7f))
            : 0.0f;
        const float ledEmissive = nightMode_ ? (1.2f * flicker) : 0.0f;
        const glm::vec3 ledOn  = {1.0f * flicker, 0.55f * flicker, 0.08f * flicker}; // vàng-cam ấm
        const glm::vec3 ledOff = {0.30f, 0.30f, 0.30f};  // xám (ban ngày)
        const glm::vec3 ledCol = nightMode_ ? ledOn : ledOff;

        // Viền LED nhô ra phía trước (z=-20.22) — TRƯỚC chữ (z=-20.30)
        // Nhưng chỉ là các thanh mỏng ở mép, KHÔNG che trung tâm bảng
        const float signZ = -20.22f;
        const float signCY = 10.42f; // y cạnh trên bảng
        const float signBY =  8.57f; // y cạnh dưới bảng
        const float signLX = -9.35f; // x cạnh trái
        const float signRX =  9.35f; // x cạnh phải

        // Thanh trên / dưới / trái / phải
        box({0,       signCY, signZ}, {18.75f, 0.085f, 0.085f}, ledCol, ledEmissive);
        box({0,       signBY, signZ}, {18.75f, 0.085f, 0.085f}, ledCol, ledEmissive);
        box({signLX,  9.5f,   signZ}, {0.085f, 1.95f,  0.085f}, ledCol, ledEmissive);
        box({signRX,  9.5f,   signZ}, {0.085f, 1.95f,  0.085f}, ledCol, ledEmissive);

        // Dãy bóng LED nhỏ — thanh trên
        for (int i = 0; i < 13; ++i) {
            const float bx = signLX + 0.75f + i * 1.4f;
            box({bx, signCY + 0.09f, signZ}, {0.10f, 0.18f, 0.10f}, ledCol, ledEmissive);
            if (nightMode_) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
                drawMesh(vp, {bx, signCY + 0.09f, signZ}, {0.38f, 0.38f, 0.38f},
                         {1.0f * flicker, 0.60f * flicker, 0.10f * flicker},
                         sphereFirst_, sphereCount_, 0.07f, 0.0f);
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }
        }
        // Dãy bóng LED nhỏ — thanh dưới
        for (int i = 0; i < 13; ++i) {
            const float bx = signLX + 0.75f + i * 1.4f;
            box({bx, signBY - 0.09f, signZ}, {0.10f, 0.18f, 0.10f}, ledCol, ledEmissive);
            if (nightMode_) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
                drawMesh(vp, {bx, signBY - 0.09f, signZ}, {0.38f, 0.38f, 0.38f},
                         {1.0f * flicker, 0.60f * flicker, 0.10f * flicker},
                         sphereFirst_, sphereCount_, 0.07f, 0.0f);
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }
        }

        // Hào quang toàn bảng: đặt SAU nền bảng (z=-20.50) → không che chữ
        if (nightMode_) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            drawMesh(vp, {0, 9.5f, -20.50f}, {20.0f, 2.8f, 0.1f},
                     {1.0f * flicker, 0.50f * flicker, 0.05f * flicker},
                     0, 36, 0.10f * flicker, 0.0f);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }
    for (int step = 0; step < 6; ++step) {
        const float top = -0.10f + (step + 1) * 0.22f;
        box({0, (top - 0.10f) * 0.5f, -18.7f - step * 0.65f}, {14.5f, top + 0.10f, 0.67f}, stone);
        box({0, top + 0.01f, -18.7f - step * 0.65f}, {14.6f, 0.03f, 0.67f}, {0.72f * wallBright, 0.77f * wallBright, 0.71f * wallBright});
    }

    parentTransform_ = previous;
}

void Renderer::update(float dt) {
    sceneTime_ += std::max(dt, 0.0f);
}

void Renderer::drawFountain(const glm::mat4& vp) {
    const auto previous = parentTransform_;
    // Center it on the brick promenade, in the courtyard between the two lecture halls.
    const auto fountainFrame = CampusLayout::campusToStation() *
        glm::translate(glm::mat4(1.0f), {0.0f, -0.08f, 16.0f});
    parentTransform_ = fountainFrame;

    const glm::vec3 paleStone{0.76f, 0.79f, 0.75f};
    const glm::vec3 darkStone{0.19f, 0.29f, 0.31f};
    const glm::vec3 aqua{0.10f, 0.66f, 0.70f};
    // Broad circular paving breaks the brick path into a small campus plaza.
    drawCylinder(vp, {0, 0.12f, 0}, {16.4f, 0.26f, 16.4f}, paleStone);
    drawCylinder(vp, {0, 0.275f, 0}, {15.7f, 0.07f, 15.7f}, {0.88f, 0.88f, 0.81f});
    drawCylinder(vp, {0, 0.34f, 0}, {12.2f, 0.08f, 12.2f}, {0.68f, 0.74f, 0.71f});

    // Layered dark-stone basin, polished coping and turquoise water.
    drawCylinder(vp, {0, 0.47f, 0}, {10.7f, 0.34f, 10.7f}, darkStone);
    drawCylinder(vp, {0, 0.65f, 0}, {10.9f, 0.10f, 10.9f}, {0.56f, 0.64f, 0.62f});
    drawCylinder(vp, {0, 0.72f, 0}, {10.35f, 0.06f, 10.35f}, {0.84f, 0.88f, 0.82f});
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    drawMesh(vp, {0, 0.735f, 0}, {9.95f, 0.035f, 9.95f}, aqua,
             cylinderFirst_, cylinderCount_, 0.88f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    drawCylinder(vp, {0, 0.77f, 0}, {9.65f, 0.035f, 9.65f}, {0.12f, 0.55f, 0.61f});
    drawMesh(vp, {0, 0.79f, 0}, {9.48f, 0.018f, 9.48f}, {0.17f, 0.72f, 0.75f},
             cylinderFirst_, cylinderCount_, 0.90f);

    // Central sculptural fountain: stepped pedestal, tapered stone form and crown.
    drawCylinder(vp, {0, 0.91f, 0}, {1.72f, 0.22f, 1.72f}, paleStone);
    drawCylinder(vp, {0, 1.08f, 0}, {1.25f, 0.14f, 1.25f}, {0.87f, 0.89f, 0.82f});
    drawCylinder(vp, {0, 2.12f, 0}, {0.70f, 2.05f, 0.70f}, {0.91f, 0.92f, 0.86f}, true);
    drawCylinder(vp, {0, 3.13f, 0}, {0.42f, 0.10f, 0.42f}, {0.78f, 0.85f, 0.81f});
    for (float side : {-1.0f, 1.0f}) {
        parentTransform_ = fountainFrame *
            glm::translate(glm::mat4(1.0f), {side * 0.20f, 2.20f, 0.0f}) *
            glm::rotate(glm::mat4(1.0f), glm::radians(side * 11.0f), glm::vec3(0, 0, 1));
        drawCylinder(vp, {0, 0.35f, 0}, {0.24f, 1.70f, 0.30f}, {0.96f, 0.96f, 0.90f}, true);
    }
    parentTransform_ = fountainFrame;

    // Dozens of narrow, animated water streams arc inward and fall back into the pool.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    constexpr int jetCount = 24;
    for (int jet = 0; jet < jetCount; ++jet) {
        const float angle = glm::two_pi<float>() * jet / jetCount;
        const float pulse = 0.88f + 0.12f * std::sin(sceneTime_ * 1.8f + jet * 0.83f);
        const float startRadius = 3.92f;
        const float endRadius = 2.25f + 0.20f * std::sin(jet * 2.1f);
        const float height = (1.35f + 0.38f * (0.5f + 0.5f * std::sin(jet * 1.71f))) * pulse;
        auto streamPoint = [&](float t) {
            const float radius = glm::mix(startRadius, endRadius, t);
            const float arc = std::sin(glm::pi<float>() * t);
            const float ripple = 0.035f * std::sin(sceneTime_ * 3.0f + t * 12.0f + jet);
            return glm::vec3(std::cos(angle) * radius, 0.81f + arc * height + ripple * arc,
                             std::sin(angle) * radius);
        };
        for (int segment = 0; segment < 9; ++segment) {
            const float t0 = segment / 9.0f;
            const float t1 = (segment + 1) / 9.0f;
            const auto a = streamPoint(t0), b = streamPoint(t1);
            const auto delta = b - a;
            const auto direction = glm::normalize(delta);
            const glm::quat streamRotation = glm::normalize(glm::quat(
                1.0f + direction.y, direction.z, 0.0f, -direction.x));
            parentTransform_ = fountainFrame *
                glm::translate(glm::mat4(1.0f), (a + b) * 0.5f) *
                glm::mat4_cast(streamRotation);
            drawMesh(vp, glm::vec3(0), {0.040f, glm::length(delta), 0.040f},
                     {0.74f, 0.94f, 1.0f}, cylinderFirst_, cylinderCount_, 0.46f, 0.04f);
        }
        // Bright moving beads make the streams read as water instead of rigid rods.
        for (int drop = 0; drop < 2; ++drop) {
            float t = std::fmod(sceneTime_ * (0.48f + jet % 4 * 0.035f) + jet * 0.137f + drop * 0.50f, 1.0f);
            const auto point = streamPoint(t);
            parentTransform_ = fountainFrame;
            drawMesh(vp, point, {0.075f, 0.11f, 0.075f}, {0.88f, 0.98f, 1.0f},
                     sphereFirst_, sphereCount_, 0.85f, 0.08f);
        }
    }
    // Short vertical center jets rise above the sculpture and shimmer independently.
    for (int jet = 0; jet < 7; ++jet) {
        const float angle = glm::two_pi<float>() * jet / 7.0f;
        const float radius = jet == 0 ? 0.0f : 0.62f;
        const float height = 2.0f + 0.55f * std::sin(sceneTime_ * 2.2f + jet * 1.4f);
        const float x = std::cos(angle) * radius, z = std::sin(angle) * radius;
        parentTransform_ = fountainFrame *
            glm::translate(glm::mat4(1.0f), {x, 0.81f + height * 0.5f, z});
        drawMesh(vp, glm::vec3(0), {0.055f, height, 0.055f}, {0.79f, 0.96f, 1.0f},
                 cylinderFirst_, cylinderCount_, 0.48f, 0.04f);
        parentTransform_ = fountainFrame;
        const float splash = 0.81f + height;
        drawMesh(vp, {x, splash, z}, {0.10f, 0.13f, 0.10f}, {0.88f, 0.98f, 1.0f},
                 sphereFirst_, sphereCount_, 0.82f, 0.08f);
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    parentTransform_ = previous;
}

void Renderer::drawHand(const glm::mat4& vp, bool pointing, bool gripping) {
    const auto hand = parentTransform_;
    const glm::vec3 skin{0.87f, 0.66f, 0.52f};
    const glm::vec3 sleeve{0.27f, 0.51f, 0.44f};
    drawMesh(vp, {0, -0.22f, 0}, {0.12f, 0.31f, 0.115f}, sleeve, sphereFirst_, sphereCount_);
    drawMesh(vp, {0, -0.075f, 0}, {0.135f, 0.055f, 0.13f}, {0.42f, 0.68f, 0.57f}, sphereFirst_, sphereCount_);
    // A compact, softly rounded hand reads more naturally than exposed stick-like fingers.
    drawMesh(vp, {0, 0.025f, 0}, {0.145f, 0.17f, 0.105f}, skin, sphereFirst_, sphereCount_);
    const float x[] = {-0.086f, -0.030f, 0.030f, 0.086f};
    const float lengths[] = {0.115f, 0.145f, 0.135f, 0.105f};
    for (int finger = 0; finger < 4; ++finger) {
        const float curl = pointing && finger != 3 ? -0.55f : gripping ? -0.48f : -0.12f;
        const float length = lengths[finger];
        parentTransform_ = hand * glm::translate(glm::mat4(1), {x[finger], 0.095f, 0});
        drawMesh(vp, {0, length * 0.34f, 0}, {0.034f, length * 0.56f, 0.034f}, skin, sphereFirst_, sphereCount_);
        parentTransform_ *= glm::translate(glm::mat4(1), {0, length * 0.57f, 0}) *
            glm::rotate(glm::mat4(1), curl, glm::vec3(1, 0, 0));
        drawMesh(vp, {0, length * 0.25f, 0}, {0.030f, length * 0.46f, 0.030f}, skin, sphereFirst_, sphereCount_);
        drawMesh(vp, {0, length * 0.48f, 0}, {0.029f, 0.032f, 0.029f}, skin, sphereFirst_, sphereCount_);
    }
    parentTransform_ = hand * glm::translate(glm::mat4(1), {-0.105f, 0.005f, 0}) *
        glm::rotate(glm::mat4(1), glm::radians(40.0f), glm::vec3(0, 0, 1));
    drawMesh(vp, {0, 0.052f, 0}, {0.044f, 0.095f, 0.040f}, skin, sphereFirst_, sphereCount_);
    drawMesh(vp, {0, 0.098f, 0}, {0.036f, 0.038f, 0.034f}, skin, sphereFirst_, sphereCount_);
    parentTransform_ = hand;
}

void Renderer::drawLectureBlocks(const glm::mat4& vp) {
    const auto previous = parentTransform_;
    auto box = [&](glm::vec3 p, glm::vec3 size, glm::vec3 color, float emissive = 0.0f) {
        drawMesh(vp, p, size, color, 0, 36, 1.0f, emissive);
    };
    const float wb = nightMode_ ? 0.32f : 1.0f;
    const glm::vec3 wall{0.90f * wb, 0.89f * wb, 0.81f * wb};
    const glm::vec3 cream{0.81f * wb, 0.80f * wb, 0.65f * wb};
    const glm::vec3 frame{0.58f * wb, 0.65f * wb, 0.65f * wb};
    const glm::vec3 glass{0.46f * wb, 0.61f * wb, 0.68f * wb};

    // Hash hash to determine if window light is on
    auto winLight = [&](float side, float bay, float floor_, float pane) -> float {
        if (!nightMode_) return 0.0f;
        float h = std::fmod(std::abs(side * 3.7f + bay * 11.3f + floor_ * 7.1f + pane * 17.9f), 1.0f);
        return h > 0.30f ? 0.90f : 0.0f;
    };
    auto winColor = [&](float side, float bay, float floor_, float pane) -> glm::vec3 {
        float h = std::fmod(std::abs(side * 3.7f + bay * 11.3f + floor_ * 7.1f + pane * 17.9f), 1.0f);
        return h > 0.60f ? glm::vec3(1.0f, 0.93f, 0.68f) : glm::vec3(0.88f, 0.94f, 1.0f);
    };

    for (float side : {-1.0f, 1.0f}) {
        parentTransform_ = glm::translate(glm::mat4(1), {side * 12.0f, 0, -14.5f});
        box({0, 7.8f, 0}, {20, 15.8f, 3.0f}, wall);
        box({0, 15.75f, 0}, {20.3f, 0.35f, 3.25f}, cream);
        box({0, 0.20f, 1.56f}, {20, 0.6f, 0.12f}, frame);
        for (float y : {4.6f, 9.2f, 13.8f}) box({0, y, 1.57f}, {20, 0.42f, 0.13f}, cream);
        // Mirrored projecting bays and recessed window pairs follow the lecture-hall reference.
        for (float bay : {-6.5f, 0.0f, 6.5f}) {
            box({bay - 2.75f, 7.9f, 1.85f}, {0.38f, 16.1f, 0.62f}, cream);
            box({bay + 2.75f, 7.9f, 1.85f}, {0.38f, 16.1f, 0.62f}, cream);
            box({bay, 15.45f, 1.85f}, {5.85f, 1.1f, 0.62f}, cream);
            for (int floor = 0; floor < 3; ++floor) {
                const float y = 2.45f + floor * 4.6f;
                for (float pane : {-1.28f, 1.28f}) {
                    const float ew = winLight(side, bay, static_cast<float>(floor), pane);
                    const glm::vec3 wc = winColor(side, bay, static_cast<float>(floor), pane);
                    box({bay + pane, y, 1.57f}, {2.22f, 2.45f, 0.12f}, frame);
                    // Kính cửa sổ phát sáng ban đêm
                    box({bay + pane, y, 1.66f}, {2.05f, 2.27f, 0.055f},
                        nightMode_ && ew > 0.0f ? wc : glass, ew);
                    box({bay + pane, y, 1.71f}, {0.045f, 2.27f, 0.03f}, {0.79f * wb, 0.84f * wb, 0.82f * wb});
                    box({bay + pane, y - 1.25f, 1.72f}, {2.4f, 0.09f, 0.30f}, cream);
                }
            }
        }
        drawText(vp, side < 0 ? "GIANG DUONG A" : "GIANG DUONG B", {0, 14.25f, 2.20f}, 0.28f, {0.29f, 0.42f, 0.42f});
    }
    parentTransform_ = previous;
}

void Renderer::drawStudents(const glm::mat4& vp) {
    // Existing student drawing code ...
}

// -----------------------------------------------------
// Water tank rendering (emissive, bright at night)
// -----------------------------------------------------
void Renderer::drawWaterTank(const glm::mat4& vp) {
    // Ensure texture sampling is disabled for pure color + emissive water tank
    const bool prevUseTexture = useTexture_;
    useTexture_ = false;
    const glm::vec3 waterColor = glm::vec3(1.0f, 1.0f, 1.0f); // màu trắng để kiểm tra
    const float emissive = nightMode_ ? 10.0f : 0.0f; // bật chỉ khi ở chế độ đêm
    // Đặt cao hơn để không bị chồng lên sàn
    drawBox(vp, {0.0f, 1.5f, 0.0f}, {0.8f, 1.0f, 0.6f}, waterColor, emissive);

    // Hình hộp đại diện cho bồn nước (đặt ở vị trí trung tâm, cao 1.0, rộng 0.8, sâu 0.6)
    drawBox(vp, {0.0f, 0.0f, 0.0f}, {0.8f, 1.0f, 0.6f}, waterColor, emissive);
    useTexture_ = prevUseTexture;
}



void Renderer::drawStudents(const glm::mat4& vp) {
    const auto previous = parentTransform_;
    const glm::vec3 white{0.93f, 0.95f, 0.94f}, blue{0.10f, 0.24f, 0.57f};
    const glm::vec3 yellow{0.98f, 0.75f, 0.18f}, red{0.80f, 0.12f, 0.12f};
    for (int student = 0; student < StudentCrowd::count; ++student) {
        const auto pose = StudentCrowd::sample(student, sceneTime_);
        const float gait = std::sin(pose.gait);
        if (!reflectionPass_) {
            parentTransform_ = glm::translate(glm::mat4(1), {pose.position.x, -0.096f, pose.position.z});
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
            drawMesh(vp, glm::vec3(0), {1.05f, 0.002f, 0.80f}, {0.20f, 0.25f, 0.23f}, cylinderFirst_, cylinderCount_, 0.10f);
            glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        }
        parentTransform_ = glm::translate(glm::mat4(1), pose.position + glm::vec3(0, std::abs(gait) * 0.035f, 0)) *
            glm::rotate(glm::mat4(1), pose.heading, glm::vec3(0, 1, 0));
        const auto body = parentTransform_;
        const glm::vec3 skin = student % 3 == 0 ? glm::vec3(0.74f, 0.52f, 0.37f) : glm::vec3(0.86f, 0.66f, 0.48f);
        const glm::vec3 pants{0.11f, 0.15f, 0.22f};
        const glm::vec3 bag = student % 3 == 0 ? glm::vec3(0.18f, 0.25f, 0.37f) : student % 3 == 1 ? glm::vec3(0.44f, 0.25f, 0.23f) : glm::vec3(0.29f, 0.36f, 0.31f);
        drawBox(vp, {0, 2.65f, 0}, {0.84f, 1.28f, 0.44f}, white);
        drawBox(vp, {0, 2.02f, 0}, {0.74f, 0.24f, 0.40f}, pants);
        drawCylinder(vp, {0, 3.34f, 0}, {0.23f, 0.23f, 0.23f}, skin);
        drawMesh(vp, {0, 3.72f, 0.015f}, {0.56f, 0.70f, 0.55f}, skin, sphereFirst_, sphereCount_);
        drawMesh(vp, {0, 3.98f, -0.025f}, {0.59f, 0.29f, 0.57f}, {0.10f, 0.08f, 0.07f}, sphereFirst_, sphereCount_);
        if (student % 2) drawMesh(vp, {0, 3.65f, -0.23f}, {0.55f, 0.84f, 0.24f}, {0.13f, 0.09f, 0.07f}, sphereFirst_, sphereCount_);
        for (float x : {-0.105f, 0.105f}) {
            drawMesh(vp, {x, 3.76f, 0.268f}, {0.085f, 0.048f, 0.035f}, {0.95f, 0.95f, 0.88f}, sphereFirst_, sphereCount_);
            drawMesh(vp, {x, 3.76f, 0.288f}, {0.035f, 0.038f, 0.018f}, {0.12f, 0.10f, 0.08f}, sphereFirst_, sphereCount_);
        }
        drawMesh(vp, {0, 3.66f, 0.29f}, {0.075f, 0.10f, 0.10f}, skin, sphereFirst_, sphereCount_);
        drawBox(vp, {0, 3.55f, 0.27f}, {0.11f, 0.015f, 0.015f}, {0.53f, 0.31f, 0.25f});
        // Reference uniform: white polo, blue/yellow trim and red placket.
        drawCylinder(vp, {0, 3.24f, 0}, {0.46f, 0.13f, 0.40f}, blue);
        drawCylinder(vp, {0, 3.285f, 0}, {0.47f, 0.027f, 0.41f}, yellow);
        drawBox(vp, {0, 3.03f, 0.236f}, {0.11f, 0.48f, 0.025f}, red);
        for (float y : {2.90f, 3.04f, 3.17f}) drawMesh(vp, {0, y, 0.26f}, {0.022f, 0.022f, 0.016f}, white, sphereFirst_, sphereCount_);
        drawText(vp, "V", {0.11f, 2.88f, 0.24f}, 0.105f, red);
        drawText(vp, "K", {0.19f, 2.88f, 0.24f}, 0.105f, yellow);
        drawText(vp, "U", {0.27f, 2.88f, 0.24f}, 0.105f, blue);
        // Backpacks have a body, pocket, zipper and shoulder straps.
        drawBox(vp, {0, 2.72f, -0.36f}, {0.73f, 0.98f, 0.38f}, bag);
        drawBox(vp, {0, 2.49f, -0.57f}, {0.57f, 0.41f, 0.12f}, bag * 0.8f);
        drawBox(vp, {0, 2.67f, -0.64f}, {0.46f, 0.025f, 0.015f}, {0.62f, 0.67f, 0.68f});
        for (float x : {-0.36f, 0.36f}) drawBox(vp, {x, 2.85f, 0.25f}, {0.065f, 0.90f, 0.045f}, bag);
        for (int side : {-1, 1}) {
            parentTransform_ = body * glm::translate(glm::mat4(1), {side * 0.21f, 1.97f, 0}) *
                glm::rotate(glm::mat4(1), glm::radians(gait * side * 24.0f), glm::vec3(1, 0, 0));
            drawBox(vp, {0, -0.45f, 0}, {0.29f, 0.91f, 0.33f}, pants);
            parentTransform_ *= glm::translate(glm::mat4(1), {0, -0.90f, 0}) *
                glm::rotate(glm::mat4(1), glm::radians(std::max(0.0f, -gait * side) * 28.0f), glm::vec3(1, 0, 0));
            drawBox(vp, {0, -0.43f, 0}, {0.25f, 0.86f, 0.30f}, pants);
            drawBox(vp, {0, -0.88f, 0.12f}, {0.31f, 0.19f, 0.56f}, {0.16f, 0.18f, 0.20f});
            parentTransform_ = body * glm::translate(glm::mat4(1), {side * 0.48f, 3.10f, 0}) *
                glm::rotate(glm::mat4(1), glm::radians(-gait * side * 19.0f), glm::vec3(1, 0, 0));
            drawCylinder(vp, {0, -0.23f, 0}, {0.33f, 0.49f, 0.35f}, white);
            drawCylinder(vp, {0, -0.47f, 0}, {0.34f, 0.06f, 0.36f}, blue);
            drawCylinder(vp, {0, -0.43f, 0}, {0.34f, 0.025f, 0.36f}, yellow);
            drawCylinder(vp, {0, -0.40f, 0}, {0.34f, 0.025f, 0.36f}, red);
            drawCylinder(vp, {0, -0.65f, 0}, {0.20f, 0.31f, 0.20f}, skin);
            parentTransform_ *= glm::translate(glm::mat4(1), {0, -0.80f, 0}) * glm::rotate(glm::mat4(1), -0.15f, glm::vec3(1, 0, 0));
            drawCylinder(vp, {0, -0.29f, 0}, {0.17f, 0.59f, 0.17f}, skin);
            drawMesh(vp, {0, -0.63f, 0}, {0.16f, 0.24f, 0.12f}, skin, sphereFirst_, sphereCount_);
        }
    }
    parentTransform_ = previous;
}

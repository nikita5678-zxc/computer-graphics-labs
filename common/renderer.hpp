#pragma once
#include "application.hpp"
#include <glm/glm.hpp>
#include <vector>

namespace scene {
struct Light {
    glm::vec3 position, color;
    float power, yaw = 0, pitch = -45, inner = 18, outer = 29;
};
struct Settings {
    glm::vec3 eye{3.1f, 2.5f, 5.0f};
    float yaw{-32}, pitch{-23}, fov{43};
    float lightYaw{-55}, lightElevation{35}, lightIntensity{1.25f}, ambientIntensity{0.27f};
    glm::vec3 lightColor{1.0f, 0.95f, 0.85f}, ambientColor{0.85f, 0.92f, 1.0f};
    glm::vec3 albedo{0.13f, 0.45f, 0.78f}, specular{0.32f};
    float shininess{32}, shadowHalfWidth{5}, bias{2.0f}, slopeBias{3.0f};
    std::vector<Light> points, spots;
    bool markers = false, animate = false, useSpecular = true, useEmission = true;
    int material[2]{1, 1};
    float time = 0, glow = 1, speed = 1;
    bool spotShadow = false;
};
extern Settings settings;
glm::vec3 direction(float azimuth, float elevation);
bool initializeRenderer();
void shutdownRenderer();
void updateUniforms();
void renderScene(const graphics::internal::FrameData& frame);

namespace panel {
void begin();
bool advanced();
void camera();
void lighting();
void sources();
void material();
void textures(bool floor);
bool end();
}
}

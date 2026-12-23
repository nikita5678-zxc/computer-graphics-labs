#pragma once
#include "renderer.hpp"

namespace scene {
glm::mat4 cameraMatrix();
void drawCones(const glm::mat4& viewProjection);

inline VkClearColorValue backgroundColor(const Settings& sceneSettings) {
    glm::vec3 color{0.018f, 0.026f, 0.042f};
    if constexpr (CG_LAB == 2) {
        // Preserve the original background at the default ambient settings.
        const Settings defaults{};
        color *= (sceneSettings.ambientColor * sceneSettings.ambientIntensity)
               / (defaults.ambientColor * defaults.ambientIntensity);
    }
    return {{color.r, color.g, color.b, 1.0f}};
}
}

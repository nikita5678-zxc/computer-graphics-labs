#include "renderer.hpp"
#include <imgui.h>

namespace application {
using namespace scene;

static void reset() {
    settings = Settings{};
}

static void shadowControls() {

    int mode = settings.spotShadow ? 1 : 0;
    const char* lights[] = {"Sun", "Spotlight 1"};
    if (ImGui::Combo("Shadow source", &mode, lights, 2)) {
        if (settings.spots.empty())
            settings.spots.push_back({{-2.4f,3.8f,1.3f},{1,0.8f,0.55f},0,118,-54,28,40});
        settings.spotShadow = mode == 1;
        settings.lightIntensity = mode ? 0.08f : 1.25f;
        settings.spots.front().power = mode ? 32.f : 0.f;
    }

}

bool initialize() {
    reset();
    return initializeRenderer();
}

void update(double) {
    panel::begin();
    panel::camera();
    panel::lighting();
    panel::material();
    if (ImGui::CollapsingHeader("Shadow map", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("Ortho half-width", &settings.shadowHalfWidth, 1, 9);
        ImGui::SliderFloat("Constant bias", &settings.bias, 0, 10);
        ImGui::SliderFloat("Slope bias", &settings.slopeBias, 0, 6);
        }
    if (panel::end()) reset();
    if (panel::advanced()) {
        shadowControls();
        panel::textures(true);
        panel::sources();
        ImGui::End();
    }
    if (settings.spotShadow && settings.spots.empty()) {
        settings.spotShadow = false;
        settings.lightIntensity = 1.25f;
    }
    if (settings.animate) settings.time += ImGui::GetIO().DeltaTime * settings.speed;
    updateUniforms();
}

void render(const graphics::internal::FrameData& frame) {
    renderScene(frame);
}

void shutdown() { shutdownRenderer(); }
}


#include "renderer.hpp"
#include <imgui.h>

namespace application {
using namespace scene;

static void reset() {
    settings = Settings{};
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
    if (panel::end()) reset();
    if (panel::advanced()) {
        panel::textures(false);
        panel::sources();
        ImGui::End();
    }
    if (settings.animate) settings.time += ImGui::GetIO().DeltaTime * settings.speed;
    updateUniforms();
}

void render(const graphics::internal::FrameData& frame) {
    renderScene(frame);
}

void shutdown() { shutdownRenderer(); }
}

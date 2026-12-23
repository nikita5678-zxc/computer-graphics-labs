#include "renderer.hpp"
#include <imgui.h>

namespace application {
using namespace scene;

static void reset() {
    settings = Settings{};
    settings.material[0] = 0; 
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
        panel::sources();
        ImGui::End();
    }
    updateUniforms();
}

void render(const graphics::internal::FrameData& frame) {
    renderScene(frame);
}

void shutdown() { shutdownRenderer(); }
}


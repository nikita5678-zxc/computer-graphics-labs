#include "renderer.hpp"
#include <imgui.h>

namespace scene::panel {
static bool showAdvanced = false;

void begin() {
    ImGui::SetNextWindowPos({14, 14}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({370, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Scene controls");
    ImGui::PushItemWidth(210);
    ImGui::TextUnformatted("Variant 5: Sphere (99 vertices)");
    if (ImGui::IsKeyPressed(ImGuiKey_F2, false) ||
        (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)))
        showAdvanced = !showAdvanced;
}

bool end() {
    bool reset = ImGui::Button("Reset settings");
    ImGui::PopItemWidth();
    ImGui::End();
    return reset;
}

bool advanced() {
    if (!showAdvanced) return false;
    ImGui::SetNextWindowPos({ImGui::GetIO().DisplaySize.x - 374, 14}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({360, 0}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Advanced settings (F2)", &showAdvanced)) return true;
    ImGui::End();
    return false;
}
}

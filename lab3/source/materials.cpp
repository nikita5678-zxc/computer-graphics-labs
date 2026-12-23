#include "renderer.hpp"
#include <imgui.h>

namespace scene::panel {
void textures(bool floor) {
    if (!ImGui::CollapsingHeader("Textures", ImGuiTreeNodeFlags_DefaultOpen)) return;
    const char* names[] = {"Malachite", "Mosaic", "Graphite"};
    ImGui::Combo("Sphere", &settings.material[0], names, 3);
    if (floor) ImGui::Combo("Floor", &settings.material[1], names, 3);
    ImGui::Checkbox("Specular map", &settings.useSpecular);
    ImGui::SameLine(180);
    ImGui::Checkbox("Emission", &settings.useEmission);
    ImGui::SliderFloat("Glow strength", &settings.glow,0,3,"%.2f");
    ImGui::Checkbox("Animate sphere texture", &settings.animate);
    if (settings.animate) ImGui::SliderFloat("Speed", &settings.speed,0,4,"%.2f");
}
}

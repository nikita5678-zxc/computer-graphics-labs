#include "lighting.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

namespace scene {
using graphics::internal::context;

glm::vec3 direction(float azimuth, float elevation) {
    const float yaw = glm::radians(azimuth), pitch = glm::radians(elevation);
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
}

void drawCones(const glm::mat4& vp) {
    const auto size = ImGui::GetIO().DisplaySize;
    auto line = [&](glm::vec3 a, glm::vec3 b) {
        auto p = vp * glm::vec4(a,1), q = vp * glm::vec4(b,1);
        if (p.w < 0.05f || q.w < 0.05f) return;
        auto screen = [size](glm::vec4 v) {
            return ImVec2((1+v.x/v.w)*size.x/2, (1+v.y/v.w)*size.y/2);
        };
        ImGui::GetBackgroundDrawList()->AddLine(screen(p), screen(q), IM_COL32(220,245,255,170), 1.4f);
    };
    for (auto& l : settings.spots) {
        auto d = direction(l.yaw, l.pitch);
        auto u = glm::normalize(glm::cross(d, glm::vec3(0,1,0)));
        auto v = glm::cross(d,u);
        auto ring = [&](int i) {
            float t = i * 6.2831853f / 32;
            return l.position + 0.8f * (d + std::tan(glm::radians(l.outer)) * (u*std::cos(t)+v*std::sin(t)));
        };
        for (int i=0; i<32; ++i) {
            line(ring(i), ring(i+1));
            if (i%8 == 0) line(l.position, ring(i));
        }
    }
}

glm::mat4 cameraMatrix() {
    const auto extent = context.swapchain_extent;
    auto projection = glm::perspectiveRH_ZO(glm::radians(settings.fov), float(extent.width) / extent.height, 0.05f, 100.0f);
    projection[1][1] *= -1;
    const glm::vec3 up{0, 1, 0};
    const auto forward = direction(settings.yaw, settings.pitch) * glm::vec3(1, 1, -1);
    const auto view = glm::lookAtRH(settings.eye, settings.eye + forward, up);
    return projection * view;
}

namespace panel {
namespace {
void color(const char* label, glm::vec3& value) {
    ImGui::ColorEdit3(label, &value.x, ImGuiColorEditFlags_NoInputs);
}
void editLights(std::vector<Light>& list, bool spot) {
    ImGui::PushID(spot ? "spots" : "points");
    if (ImGui::Button(spot ? "+ Spotlight" : "+ Point light", {-1,0})) {
        list.push_back(spot ? Light{{1.65f,1.3f,0.3f},{1,0.62f,0.28f},4,-100,-38}
                            : Light{{-1.4f,0.5f,0.8f},{0.28f,0.85f,1},2});
        settings.markers = true;
    }
    for (size_t i=0; i<list.size(); ++i) {
        ImGui::PushID(int(i));
        auto& l = list[i];
        bool remove = false;
        if (ImGui::TreeNode("lamp", "%s  %d", spot ? "Spotlight" : "Point light", int(i+1))) {
            ImGui::PushItemWidth(165);
            ImGui::DragFloat3("Position", &l.position.x, 0.02f, -12,12,"%.2f");
            color("Color", l.color);
            ImGui::SliderFloat("Power", &l.power, 0, 60,"%.2f");
            if (spot) {
                ImGui::SliderFloat("Azimuth", &l.yaw, -180,180,"%.0f deg");
                ImGui::SliderFloat("Pitch", &l.pitch, -89,89,"%.0f deg",ImGuiSliderFlags_AlwaysClamp);
                ImGui::SliderFloat("Inner angle", &l.inner, 1,l.outer-1,"%.0f deg",ImGuiSliderFlags_AlwaysClamp);
                ImGui::SliderFloat("Outer angle", &l.outer, l.inner+1,80,"%.0f deg",ImGuiSliderFlags_AlwaysClamp);
            }
            remove = ImGui::Button("Remove");
            ImGui::PopItemWidth();
            ImGui::TreePop();
        }
        ImGui::PopID();
        if (remove) { list.erase(list.begin()+i); break; }
    }
    ImGui::PopID();
}
}

void camera() {
    if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat3("Position", &settings.eye.x, 0.05f);
        ImGui::SliderFloat("Yaw", &settings.yaw, -180, 180, "%.0f deg");
        ImGui::SliderFloat("Pitch", &settings.pitch, -89, 89, "%.0f deg");
        ImGui::SliderFloat("Field of view", &settings.fov, 20, 95, "%.0f deg");
    }
}
void lighting() {
    if (ImGui::CollapsingHeader("Directional light", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("Azimuth", &settings.lightYaw, -180, 180, "%.0f deg");
        ImGui::SliderFloat("Elevation", &settings.lightElevation, 8, 89, "%.0f deg");
        ImGui::ColorEdit3("Light color", &settings.lightColor.x);
        ImGui::SliderFloat("Light intensity", &settings.lightIntensity, 0, 3);
        ImGui::ColorEdit3("Ambient color", &settings.ambientColor.x);
        ImGui::SliderFloat("Ambient intensity", &settings.ambientIntensity, 0, 1);
    }
}
void sources() {
    if (!ImGui::CollapsingHeader("Point lights and spotlights")) return;
    ImGui::Checkbox("Show lights and cones", &settings.markers);
    editLights(settings.points, false);
    editLights(settings.spots, true);
}
void material() {
    if (ImGui::CollapsingHeader("Sphere material", ImGuiTreeNodeFlags_DefaultOpen)) {
        if constexpr (CG_LAB == 2) ImGui::ColorEdit3("Albedo", &settings.albedo.x);
        ImGui::ColorEdit3("Specular color", &settings.specular.x);
        ImGui::SliderFloat("Shininess", &settings.shininess, 1, 128);
    }
}
}
}

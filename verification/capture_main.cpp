#include <imgui.h>

namespace ImGui { void NewFrameForCapture(); }

// Reuse the production main loop; feed events immediately before NewFrame.
#define NewFrame NewFrameForCapture
#include "../common/main.cpp"
#undef NewFrame

void ImGui::NewFrameForCapture() {
    static int frame = 0;
    auto& io = GetIO();
    io.AddFocusEvent(true);
    constexpr ImVec2 points[] = {{200, 84}, {25, 274}, {100, 113}, {163, 205}};
    const auto point = points[CG_LAB - 1];
    if (frame >= 50 && frame < 65) io.AddMousePosEvent(point.x, point.y);
    if (frame == 55) io.AddMouseButtonEvent(0, true);
    if (frame == 60) io.AddMouseButtonEvent(0, false);
    if (CG_LAB == 4 && frame >= 70 && frame < 88) io.AddMousePosEvent(112, 208);
    if (CG_LAB == 4 && frame == 75) io.AddMouseButtonEvent(0, true);
    if (CG_LAB == 4 && frame == 80) io.AddMouseButtonEvent(0, false);
    ++frame;
    NewFrame();
}


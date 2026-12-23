#include <cstdint>
#include <climits>

#include <iostream>
#include <filesystem>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>

#include "graphics_internal.hpp"
#include "application.hpp"

namespace {

constexpr int32_t default_window_width = 1280;
constexpr int32_t default_window_height = 720;

#define STR_IMPL(x) #x
#define STR(x) STR_IMPL(x)
constexpr char default_window_title[] = "Computer Graphics - Lab " STR(CG_LAB) " - Variant 5: Sphere";

GLFWwindow* glfw_window;

}

#ifdef _WIN32
int main() {
#else
int main(int argc, char** argv) {
#endif
	int status = EXIT_SUCCESS;
#ifdef _WIN32
	wchar_t module_path[32768];
	const auto length = GetModuleFileNameW(nullptr, module_path, 32768);
	if (length > 0 && length < 32768) {
		std::filesystem::current_path(std::filesystem::path(module_path).parent_path());
	}
#else
	if (argc > 0) std::filesystem::current_path(std::filesystem::absolute(argv[0]).parent_path());
#endif

	if (!glfwInit()) {
		std::cerr << "Failed to initialize GLFW\n";
		return EXIT_FAILURE;
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	glfw_window = glfwCreateWindow(default_window_width, default_window_height,
	                               default_window_title, nullptr, nullptr);
	if (glfw_window == nullptr) {
		status = EXIT_FAILURE;
		goto err_null_window;
	}

	glfwSetFramebufferSizeCallback(glfw_window, [](GLFWwindow*, int width, int height){
		if (width == 0 || height == 0) {
			return;
		}

		graphics::internal::resize(width, height);
	});

	if (ImGui::CreateContext() == nullptr) {
		std::cerr << "Failed to create ImGUI context\n";
		status = EXIT_FAILURE;
		goto err_imgui_init;
	}
	ImGui::GetIO().IniFilename = nullptr;


	if (!ImGui_ImplGlfw_InitForVulkan(glfw_window, true)) {
		std::cerr << "Failed to initialize ImGUI GLFW backend for Vulkan renderer\n";
		status = EXIT_FAILURE;
		goto err_imgui_glfw_init;
	}

	if (!graphics::internal::initialize(glfw_window, CG_LAB == 4)) {
		std::cerr << "Failed to initialize graphics\n";
		status = EXIT_FAILURE;
		goto err_graphics_init;
	}

	if (!application::initialize()) {
		std::cerr << "Failed to initialize application\n";
		status = EXIT_FAILURE;
		application::shutdown();
		goto err_application_init;
	}

	while (!glfwWindowShouldClose(glfw_window)) {
		const double time = glfwGetTime();

		glfwPollEvents();
		if (glfwGetWindowAttrib(glfw_window, GLFW_ICONIFIED)) {
			glfwWaitEvents();
			continue;
		}
		graphics::internal::FrameData fd = graphics::internal::prepare();
		if (!fd.command_buffer) continue;
		ImGui_ImplGlfw_NewFrame();

		ImGui::NewFrame();
		application::update(time);
		ImGui::Render();

		application::render(fd);
		graphics::internal::submitAndPresent();
	}

	application::shutdown();
err_application_init:
	graphics::internal::shutdown();
err_graphics_init:
	ImGui_ImplGlfw_Shutdown();
err_imgui_glfw_init:
	ImGui::DestroyContext();
err_imgui_init:
	glfwDestroyWindow(glfw_window);
err_null_window:
	glfwTerminate();

	return status;
}


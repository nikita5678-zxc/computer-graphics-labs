cmake_minimum_required(VERSION 3.24)
project(CG_Variant_5 LANGUAGES C CXX)

find_package(Vulkan REQUIRED COMPONENTS glslc)
include(FetchContent)

# Dependencies are local copies: this project does not use the original labs.
set(GLFW_LIBRARY_TYPE STATIC)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw SOURCE_DIR "${PROJECT_SOURCE_DIR}/third_party/glfw")
FetchContent_Declare(glm SOURCE_DIR "${PROJECT_SOURCE_DIR}/third_party/glm")
FetchContent_Declare(vk-bootstrap SOURCE_DIR "${PROJECT_SOURCE_DIR}/third_party/vk-bootstrap")
FetchContent_Declare(VulkanMemoryAllocator SOURCE_DIR "${PROJECT_SOURCE_DIR}/third_party/vulkanmemoryallocator")
FetchContent_MakeAvailable(glfw glm vk-bootstrap VulkanMemoryAllocator)
set(imgui_SOURCE_DIR "${PROJECT_SOURCE_DIR}/third_party/imgui")

add_library(lab_platform STATIC common/graphics_internal.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp ${imgui_SOURCE_DIR}/imgui_widgets.cpp)
target_compile_features(lab_platform PUBLIC cxx_std_20)
target_include_directories(lab_platform PUBLIC common ${imgui_SOURCE_DIR})
target_link_libraries(lab_platform PUBLIC glfw Vulkan::Vulkan vk-bootstrap::vk-bootstrap
    GPUOpen::VulkanMemoryAllocator glm::glm)

function(configure_lab target number)
    target_link_libraries(${target} PRIVATE lab_platform)
    target_compile_definitions(${target} PRIVATE CG_LAB=${number})
    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
    endif()
    # Make double-click launching work with the MSYS2 compiler, too.
    if(MINGW)
        get_filename_component(compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
        foreach(runtime libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
            if(EXISTS "${compiler_dir}/${runtime}")
                add_custom_command(TARGET ${target} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${compiler_dir}/${runtime}" "$<TARGET_FILE_DIR:${target}>"
                    VERBATIM)
            endif()
        endforeach()
    endif()
endfunction()

function(add_scene_lab number)
    set(target CG_Lab_${number})
    add_executable(${target} "${PROJECT_SOURCE_DIR}/common/main.cpp"
        "source/application.cpp" "${PROJECT_SOURCE_DIR}/common/renderer.cpp" "${PROJECT_SOURCE_DIR}/common/panel.cpp"
        "${PROJECT_SOURCE_DIR}/lab2/source/lighting.cpp" "${PROJECT_SOURCE_DIR}/common/resources.cpp")
    configure_lab(${target} ${number})
    target_compile_definitions(${target} PRIVATE CG_ASSET_DIR="lab${number}")
    set(shader_dir "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
    set(shaders scene.vert scene.frag)
    if(number GREATER_EQUAL 3)
        target_sources(${target} PRIVATE "${PROJECT_SOURCE_DIR}/lab3/source/texture.cpp"
        "${PROJECT_SOURCE_DIR}/lab3/source/materials.cpp")
        target_include_directories(${target} SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/third_party/stb")
    endif()
    if(number EQUAL 4)
        list(APPEND shaders shadow.vert)
        target_sources(${target} PRIVATE "${PROJECT_SOURCE_DIR}/lab4/source/shadow.cpp")
    endif()
    set(outputs)
    foreach(shader IN LISTS shaders)
        set(output "${CMAKE_CURRENT_BINARY_DIR}/${shader}.spv")
        add_custom_command(OUTPUT "${output}"
            COMMAND Vulkan::glslc -DCG_LAB=${number} -I "${shader_dir}"
                "${shader_dir}/${shader}" -o "${output}"
            DEPENDS "${shader_dir}/${shader}" "${shader_dir}/uniforms.glsl"
            VERBATIM)
        list(APPEND outputs "${output}")
    endforeach()
    add_custom_target(${target}_shaders DEPENDS ${outputs})
    add_custom_target(${target}_assets
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/lab${number}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${outputs}
            "$<TARGET_FILE_DIR:${target}>/lab${number}"
        DEPENDS ${target}_shaders VERBATIM)
    if(number GREATER_EQUAL 3)
        file(GLOB textures CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/lab3/assets/*.tga")
        add_custom_command(TARGET ${target}_assets POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${textures}
                "$<TARGET_FILE_DIR:${target}>/lab${number}"
            VERBATIM)
    endif()
    add_dependencies(${target} ${target}_assets)
endfunction()

add_subdirectory(lab1)
add_subdirectory(lab2)
add_subdirectory(lab3)
add_subdirectory(lab4)

option(CG_BUILD_VERIFICATION "Build an ImGui input driver for capture verification" OFF)
if(CG_BUILD_VERIFICATION)
    add_subdirectory(verification)
endif()

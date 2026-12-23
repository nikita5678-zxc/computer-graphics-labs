add_executable(CG_Lab_1 ../common/main.cpp source/application.cpp source/graphics.cpp)
configure_lab(CG_Lab_1 1)
target_include_directories(CG_Lab_1 PRIVATE source)

set(shader_outputs)
foreach(shader sphere.vert sphere.frag)
    set(output "${CMAKE_CURRENT_BINARY_DIR}/${shader}.spv")
    add_custom_command(OUTPUT "${output}"
        COMMAND Vulkan::glslc "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${shader}" -o "${output}"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${shader}" VERBATIM)
    list(APPEND shader_outputs "${output}")
endforeach()
add_custom_target(CG_Lab_1_assets
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CG_Lab_1>/lab1"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${shader_outputs}
        "$<TARGET_FILE_DIR:CG_Lab_1>/lab1"
    DEPENDS ${shader_outputs} VERBATIM)
add_dependencies(CG_Lab_1 CG_Lab_1_assets)

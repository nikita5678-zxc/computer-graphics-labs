foreach(number RANGE 1 4)
    set(target CG_Verify_${number})
    if(number EQUAL 1)
        add_executable(${target} capture_main.cpp
            ../lab1/source/application.cpp ../lab1/source/graphics.cpp)
        target_include_directories(${target} PRIVATE ../lab1/source)
    else()
        add_executable(${target} capture_main.cpp ../lab${number}/source/application.cpp ../common/renderer.cpp ../common/panel.cpp ../lab2/source/lighting.cpp ../common/resources.cpp)
        target_compile_definitions(${target} PRIVATE CG_ASSET_DIR="lab${number}")
        if(number GREATER_EQUAL 3)
            target_sources(${target} PRIVATE ../lab3/source/texture.cpp ../lab3/source/materials.cpp)
            target_include_directories(${target} SYSTEM PRIVATE ../third_party/stb)
        endif()
        if(number EQUAL 4)
            target_sources(${target} PRIVATE ../lab4/source/shadow.cpp)
        endif()
    endif()
    configure_lab(${target} ${number})
    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/verification/$<CONFIG>")
    add_dependencies(${target} CG_Lab_${number})
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "$<TARGET_FILE_DIR:CG_Lab_${number}>/lab${number}"
            "$<TARGET_FILE_DIR:${target}>/lab${number}" VERBATIM)
endforeach()

cmake_minimum_required(VERSION 3.10)
project(MyOpenGLProject C)

set(CMAKE_C_STANDARD 11)

find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_custom_target(
    run_python_script_target ALL
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/src/shader_gen.py
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/src/
    COMMENT "Updating Shader Src Include File"
)

add_executable(midnight_frost src/game_test.c lib/glad.c src/img_loader.c src/pixel_canvas.c)

target_include_directories(midnight_frost PRIVATE
    include/
    src/shaders/include
)

if(WIN32)
    target_link_libraries(midnight_frost
        ${CMAKE_SOURCE_DIR}/lib/glfw3.lib
        opengl32
    )
elseif(UNIX)
    find_package(glfw3 REQUIRED)
    target_link_libraries(midnight_frost
        glfw
        GL
        m
    )
endif()
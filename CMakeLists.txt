cmake_minimum_required(VERSION 3.24)

project(main LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(tinyobjloader CONFIG REQUIRED)
find_path(STB_INCLUDE_DIR stb_image.h PATH_SUFFIXES stb REQUIRED)

add_executable(main
    src/main.cpp
    src/renderer/renderer.cpp
    src/renderer/shader_utils.cpp
    src/acceleration/bruteforce.cpp
    src/scene/obj_loader.cpp
)

target_compile_features(main PRIVATE cxx_std_17)
target_include_directories(main PRIVATE ${STB_INCLUDE_DIR})
target_link_libraries(main PRIVATE glfw glad::glad glm::glm tinyobjloader::tinyobjloader OpenGL::GL)
target_compile_definitions(main PRIVATE
    ASSET_DIR="${CMAKE_SOURCE_DIR}/assets"
    SHADER_DIR="${CMAKE_SOURCE_DIR}/src/renderer/shaders"
)

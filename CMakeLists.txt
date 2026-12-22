cmake_minimum_required(VERSION 3.24)

project(main LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)

add_executable(main src/main.cpp)

target_compile_features(main PRIVATE cxx_std_17)
target_link_libraries(main PRIVATE glfw OpenGL::GL)

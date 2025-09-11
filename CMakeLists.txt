cmake_minimum_required(VERSION 3.8)

project(vulkan-graphics)

find_package(PkgConfig)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(Vulkan REQUIRED)

set(STB_INCLUDEDDIR "3rdparty/include" CACHE PATH "Path to include stb_image.h")

add_compile_options(-O0 -Wall -g -ggdb)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(src/common)
add_library(camera OBJECT src/common/camera.cpp)
add_library(shader OBJECT src/common/shader.cpp)
target_link_libraries(shader Vulkan::Vulkan)

add_subdirectory(src/samples/SSAO)
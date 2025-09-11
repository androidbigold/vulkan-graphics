cmake_minimum_required(VERSION 3.8)

project(SSAO)

add_executable(SSAO main.cpp)
target_link_libraries(SSAO Vulkan::Vulkan glfw stdc++fs camera shader)
target_include_directories(SSAO PRIVATE ${STB_INCLUDEDDIR})

configure_file(${CMAKE_SOURCE_DIR}/src/samples/SSAO/shader/basic.vert.spv ${CMAKE_CURRENT_BINARY_DIR}/shader/basic.vert.spv COPYONLY)
configure_file(${CMAKE_SOURCE_DIR}/src/samples/SSAO/shader/basic.frag.spv ${CMAKE_CURRENT_BINARY_DIR}/shader/basic.frag.spv COPYONLY)
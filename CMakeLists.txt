cmake_minimum_required(VERSION 3.10)
project(LiveSmoke)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 3.3 REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(LiveSmoke src/main.cpp src/glad.c)

target_include_directories(LiveSmoke PRIVATE third_party/include third_party)

target_link_libraries(LiveSmoke PRIVATE glfw ${OPENGL_LIBRARIES})

# Helper to copy shader and asset files to the build directory
file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})
file(COPY src/shaders DESTINATION ${CMAKE_BINARY_DIR})

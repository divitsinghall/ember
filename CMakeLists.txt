cmake_minimum_required(VERSION 3.20)
project(ember LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug)
endif()

include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE)
FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 21866938dc8288aec83f31bb02e655a0d3847cd7)
FetchContent_Declare(cgltf
    GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
    GIT_TAG v1.15
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glfw glm stb cgltf)

add_library(glad STATIC third_party/glad/src/glad.c)
target_include_directories(glad PUBLIC third_party/glad/include)

add_executable(ember
    src/main.cpp
    src/camera.cpp
    src/shader.cpp
    src/texture.cpp
    src/mesh.cpp
    src/model.cpp
    src/framebuffer.cpp
    src/renderer.cpp)
target_link_libraries(ember PRIVATE glad glfw glm::glm)
# SYSTEM keeps -Wall -Wextra from reporting warnings inside stb_image and cgltf themselves.
target_include_directories(ember SYSTEM PRIVATE ${stb_SOURCE_DIR} ${cgltf_SOURCE_DIR})

if(MSVC)
    target_compile_options(ember PRIVATE /W4)
else()
    target_compile_options(ember PRIVATE -Wall -Wextra)
endif()

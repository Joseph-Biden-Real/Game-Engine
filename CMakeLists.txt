cmake_minimum_required(VERSION 3.22)

project(VulkanTest VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# GLFW
include(FetchContent)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)

FetchContent_MakeAvailable(glfw)

# GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
)

FetchContent_MakeAvailable(glm)

# Vulkan
find_package(Vulkan REQUIRED)

# executable
add_executable(VulkanTest
    src/main.cpp
    src/vk_helper_SRC.cpp
    src/shape_helper_SRC.cpp
    src/general_helper_SRC.cpp
)

target_link_libraries(VulkanTest PRIVATE
    glfw
    Vulkan::Vulkan
    glm::glm
)
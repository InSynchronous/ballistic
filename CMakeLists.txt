cmake_minimum_required(VERSION 3.20)

project(Ballistic LANGUAGES C CXX)


set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"

)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(submodules/glfw)

set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_TOOLS ON CACHE BOOL "" FORCE)

set(RP3D_COMPILE_TESTBED OFF CACHE BOOL "" FORCE)
set(RP3D_COMPILE_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(submodules/reactphysics3d)

# imgui
add_library(imgui STATIC
    submodules/imgui/imgui.cpp
    submodules/imgui/imgui_draw.cpp
    submodules/imgui/imgui_tables.cpp
    submodules/imgui/imgui_widgets.cpp
)

target_sources(imgui PRIVATE
    submodules/imgui/backends/imgui_impl_glfw.cpp
)

target_include_directories(imgui PUBLIC
    submodules/imgui
    submodules/imgui/backends
)

target_link_libraries(imgui PUBLIC
    glfw
)

# imguizmo
add_library(ImGuizmo STATIC
  submodules/ImGuizmo/src/ImGuizmo.cpp
)

target_include_directories(ImGuizmo PUBLIC
  submodules/ImGuizmo/src/
)

target_link_libraries(ImGuizmo PUBLIC
  imgui
)

# bgfx
add_subdirectory(submodules/bgfx.cmake)

set(BGFX_DIR "${CMAKE_BINARY_DIR}/_deps/bgfx-src")
message(STATUS "BGFX_DIR = ${BGFX_DIR}")

set(SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")

bgfx_compile_shaders(
    TYPE VERTEX
    SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_scene.sc"
    VARYING_DEF "${CMAKE_CURRENT_SOURCE_DIR}/shaders/scene_varying.def.sc"
    INCLUDE_DIRS "${BGFX_DIR}/src"
    OUTPUT_DIR "${SHADER_OUTPUT_DIR}"
)

bgfx_compile_shaders(
    TYPE FRAGMENT
    SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_scene.sc"
    VARYING_DEF "${CMAKE_CURRENT_SOURCE_DIR}/shaders/scene_varying.def.sc"
    INCLUDE_DIRS "${BGFX_DIR}/src"
    OUTPUT_DIR "${SHADER_OUTPUT_DIR}"
)

bgfx_compile_shaders(
    TYPE VERTEX
    SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs_shadow.sc"
    VARYING_DEF "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shadow_varying.def.sc"
    INCLUDE_DIRS "${BGFX_DIR}/src"
    OUTPUT_DIR "${SHADER_OUTPUT_DIR}"
)

bgfx_compile_shaders(
    TYPE FRAGMENT
    SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs_shadow.sc"
    VARYING_DEF "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shadow_varying.def.sc"
    INCLUDE_DIRS "${BGFX_DIR}/src"
    OUTPUT_DIR "${SHADER_OUTPUT_DIR}"
)

add_executable(Ballistic 
  ${SOURCES}
  shaders/vs_scene.sc
  shaders/fs_scene.sc
  shaders/vs_shadow.sc
  shaders/fs_shadow.sc
)

target_include_directories(Ballistic PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    submodules/imgui
    submodules/imgui_backends
    submodules/imgui_impl_bgfx
    submodules/json
)

target_compile_definitions(Ballistic PRIVATE
    CGIMBGFX_DISABLE_MULTI_VIEWPORT
)

target_link_libraries(Ballistic PRIVATE
    glfw
    bgfx
    bx
    ReactPhysics3D::reactphysics3d
    imgui
    ImGuizmo
)

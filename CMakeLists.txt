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


set(JPH_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(JPH_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JPH_BUILD_VIEWER OFF CACHE BOOL "" FORCE)

set(JPH_USE_DX12 OFF CACHE BOOL "" FORCE)
set(JPH_USE_VK OFF CACHE BOOL "" FORCE)
set(JPH_USE_MTL OFF CACHE BOOL "" FORCE)
set(JPH_USE_CPU_COMPUTE OFF CACHE BOOL "" FORCE)

add_subdirectory(submodules/JoltPhysics/Build)

set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_TOOLS ON CACHE BOOL "" FORCE)

add_subdirectory(submodules/bgfx.cmake)

set(BGFX_DIR "${CMAKE_BINARY_DIR}/_deps/bgfx-src")
message(STATUS "BGFX_DIR = ${BGFX_DIR}")

set(SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")

bgfx_compile_shaders(
    TYPE VERTEX
    SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vs.sc"
    VARYING_DEF "${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc"
    INCLUDE_DIRS "${BGFX_DIR}/src"
    OUTPUT_DIR "${SHADER_OUTPUT_DIR}"
)

bgfx_compile_shaders(
    TYPE FRAGMENT
    SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/fs.sc"
    VARYING_DEF "${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc"
    INCLUDE_DIRS "${BGFX_DIR}/src"
    OUTPUT_DIR "${SHADER_OUTPUT_DIR}"
)

add_executable(Ballistic 
  ${SOURCES}
  shaders/vs.sc
  shaders/fs.sc
)

target_include_directories(Ballistic PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(Ballistic PRIVATE
    glfw
    Jolt
    bgfx
    bx
)

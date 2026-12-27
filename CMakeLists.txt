cmake_minimum_required(VERSION 3.30)
project(Fluid-Simulation LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE SRCS
    src/*.cpp
)

include(FetchContent)

# GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.3
)
FetchContent_MakeAvailable(glm)

# SDL3
set(SDL_SHARED OFF CACHE BOOL "Build SDL as static library" FORCE)
set(SDL_STATIC ON CACHE BOOL "Build SDL as static library" FORCE)
set(SDL_TESTS  OFF CACHE BOOL "Disable SDL tests" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "Disable SDL examples" FORCE)
set(SDL_X11_XTEST OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        preview-3.5.2
)
FetchContent_MakeAvailable(SDL3)

# GLSLang
set(ALLOW_TESTS OFF CACHE BOOL "Disable glslang tests" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "Disable testing" FORCE)
set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "Skip building standalone glslangValidator/glslangang executables to save build time" FORCE)
set(SKIP_GLSLANG_INSTALL ON CACHE BOOL "Skip installation rules for glslang" FORCE)
# Disable optimization and external SPIRV tools
set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
set(ALLOW_EXTERNAL_SPIRV_TOOLS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glslang
    GIT_REPOSITORY https://github.com/KhronosGroup/glslang.git
    GIT_TAG        main
    GIT_SUBMODULES_RECURSE TRUE
)
FetchContent_MakeAvailable(glslang)

# SPIRV-Reflect
set(SPIRV_REFLECT_EXECUTABLE OFF CACHE BOOL "Don't build spirv-reflect CLI" FORCE)
set(SPIRV_REFLECT_STATIC_LIB ON  CACHE BOOL "Build SPIRV-Reflect static library" FORCE)
set(SPIRV_REFLECT_SHARED_LIB OFF CACHE BOOL "" FORCE)
set(SPIRV_REFLECT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPIRV_REFLECT_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    spirv_reflect
    GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Reflect.git
    GIT_TAG        vulkan-sdk-1.4.363.0
)
FetchContent_MakeAvailable(spirv_reflect)

# assimp
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG        v5.4.3
)
FetchContent_MakeAvailable(assimp)

# Vendored libraries
add_subdirectory(vendor/FastNoiseLite)
add_subdirectory(vendor/imgui)
add_subdirectory(vendor/imguizmo)
add_subdirectory(vendor/stb)

# Graphique
add_executable(${PROJECT_NAME} ${SRCS})
target_include_directories(${PROJECT_NAME} PRIVATE src)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/pch.hpp)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    # Debug macro
    GPH_DEBUG=$<$<CONFIG:Debug>:1>$<$<NOT:$<CONFIG:Debug>>:0>
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    SDL3::SDL3
    assimp::assimp
    glm::glm
    glslang::SPIRV
    glslang::glslang
    glslang::glslang-default-resource-limits
    spirv-reflect-static

    FastNoiseLite
    imgui
    imguizmo
    stb
)



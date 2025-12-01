cmake_minimum_required(VERSION 3.16)
project(visage)

# Set C++ standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_COMPILER clang++)

set(C8_EXTERNAL_FOLDER "ext")
set(C8_EXTERNAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ext")

# SDL
set(SDL_DISABLE_UNINSTALL ON)
set(SDL_TEST_LIBRARY OFF)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_HIDAPI ON)
set(SDL_SENSOR OFF)
set(SDL_DIALOG OFF)
set(SDL_DIRECTX OFF)
set(SDL_OPENGLES OFF)
set(SDL_VULKAN OFF)
set(SDL_OFFSCREEN OFF)
set(SDL_RENDER ON)
set(SDL_CAMERA OFF)
add_subdirectory("${C8_EXTERNAL_DIR}/SDL" EXCLUDE_FROM_ALL)
target_compile_definitions(SDL3-static PUBLIC SDL_MAIN_HANDLED)
set_target_properties(SDL3-static PROPERTIES FOLDER "${C8_EXTERNAL_FOLDER}/SDL")
set_target_properties(SDL_uclibc PROPERTIES FOLDER "${C8_EXTERNAL_FOLDER}/SDL")

# Find all C++ source files in src directory
file(GLOB_RECURSE SOURCES "src/*.cc")

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})
target_link_libraries(${PROJECT_NAME} PRIVATE SDL3-static)
add_dependencies(${PROJECT_NAME} SDL3-static)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

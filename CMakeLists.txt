# Kiln - plays the content of Flash SWF files natively, to port Flash games.
#
# Builds on its own, or inside a game with add_subdirectory(kiln). The game
# then links kiln::engine and writes its includes "engine/display/MovieClip.h".
cmake_minimum_required(VERSION 3.24)

project(Kiln
    VERSION 0.1.0
    DESCRIPTION "Flash-like runtime and SWF asset pipeline for porting Flash games"
    LANGUAGES C CXX)

option(KILN_BUILD_ENGINE "Build the engine (needs SDL3 and OpenGL)" ON)
option(KILN_BUILD_TOOLS "Build the SWF inspection and asset conversion tools" ON)

# One interface target carries the warning policy, every target opts in.
add_library(kiln_warnings INTERFACE)
add_library(kiln::warnings ALIAS kiln_warnings)

if(MSVC)
    target_compile_options(kiln_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(kiln_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion
        -Wno-sign-conversion)
endif()

find_package(ZLIB REQUIRED)

add_subdirectory(third_party)
add_subdirectory(swf)
add_subdirectory(vector)

if(KILN_BUILD_ENGINE)
    include(cmake/Dependencies.cmake)
    add_subdirectory(engine)
endif()

if(KILN_BUILD_TOOLS)
    add_subdirectory(tools/swfdump)
    add_subdirectory(tools/shaperender)
    add_subdirectory(tools/assetpack)

    if(KILN_BUILD_ENGINE)
        add_subdirectory(tools/clipview)
    endif()
endif()

# Single-header libraries fetched by tools/fetch_third_parties.sh, each
# exposed as a CMake target. Their own warnings are not our concern, they are
# compiled without kiln::warnings and included as SYSTEM headers.

add_library(kiln_stb STATIC stb_impl.c)
target_include_directories(kiln_stb SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
add_library(kiln::stb ALIAS kiln_stb)

add_library(kiln_json INTERFACE)
target_include_directories(kiln_json SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
add_library(kiln::json ALIAS kiln_json)

if(KILN_BUILD_ENGINE)
    add_library(kiln_miniaudio STATIC miniaudio_impl.c)
    target_include_directories(kiln_miniaudio SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    find_package(Threads REQUIRED)
    target_link_libraries(kiln_miniaudio PUBLIC Threads::Threads ${CMAKE_DL_LIBS} m)
    add_library(kiln::miniaudio ALIAS kiln_miniaudio)
endif()

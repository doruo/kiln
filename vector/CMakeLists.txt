# vector - CPU rasterization of SWF draw lists (cairo backend).
find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)

add_library(kiln_vector src/Rasterizer.cpp)
add_library(kiln::vector ALIAS kiln_vector)
target_include_directories(kiln_vector PUBLIC include)
target_link_libraries(kiln_vector PUBLIC kiln::swf PRIVATE PkgConfig::CAIRO kiln::warnings)

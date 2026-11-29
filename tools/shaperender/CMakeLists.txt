add_executable(shaperender main.cpp)
find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
target_link_libraries(shaperender PRIVATE kiln::swf kiln::vector PkgConfig::CAIRO kiln::stb kiln::warnings)

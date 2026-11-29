add_executable(assetpack main.cpp BitmapDecoder.cpp)
target_link_libraries(assetpack PRIVATE kiln::swf kiln::stb kiln::json ZLIB::ZLIB kiln::warnings)

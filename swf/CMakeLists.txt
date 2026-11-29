# swf - parser for the SWF container format (dictionary, timelines, linkage).
add_library(kiln_swf
    src/Movie.cpp
    src/Records.cpp
    src/Shape.cpp
    src/DrawList.cpp
    src/TagCode.cpp
)
add_library(kiln::swf ALIAS kiln_swf)
target_include_directories(kiln_swf PUBLIC include)
target_compile_features(kiln_swf PUBLIC cxx_std_20)
target_link_libraries(kiln_swf PUBLIC ZLIB::ZLIB PRIVATE kiln::warnings)

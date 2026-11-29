# engine - a small Flash-like runtime (display list, timelines, rendering,
# audio, input) on SDL3 + OpenGL 3.3.
add_library(kiln_engine
    assets/Library.cpp
    assets/Symbols.cpp
    assets/TrueType.cpp
    audio/Sound.cpp
    audio/SoundManager.cpp
    core/As3.cpp
    core/Disposable.cpp
    core/Trash.cpp
    core/Tween.cpp
    events/EventDispatcher.cpp
    input/KeyboardDevice.cpp
    input/MouseDevice.cpp
    display/BitmapData.cpp
    display/DisplayObject.cpp
    display/DisplayObjectContainer.cpp
    display/Graphics.cpp
    display/MovieClip.cpp
    display/MovieClipButton.cpp
    display/Shape.cpp
    display/SimpleButton.cpp
    display/Stage.cpp
    display/TextField.cpp
    platform/Application.cpp
    raster/AnimationMaker.cpp
    raster/RasterAnimation.cpp
    raster/RasterLayer.cpp
    raster/RasterObject.cpp
    raster/ResourceManager.cpp
    platform/Window.cpp
    render/Gl.cpp
    render/Renderer.cpp
    render/ShapeCache.cpp
    render/Texture.cpp
)
add_library(kiln::engine ALIAS kiln_engine)
# Includes are written "engine/display/MovieClip.h".
target_include_directories(kiln_engine PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(kiln_engine
    PUBLIC kiln::swf kiln::vector SDL3::SDL3 kiln::stb
    PRIVATE kiln::json kiln::miniaudio kiln::warnings)

# Kiln

Kiln plays the content of Flash SWF files natively, to port Flash games to
C++. It reads the shapes, sprites, timelines, texts, bitmaps and sounds of a
SWF and gives them back through an API close to ActionScript 3
(`MovieClip`, `TextField`, `Stage`, events), so the game code can be ported
line by line on top of it.

It was written for [Takeover Reborn](https://github.com/doruo/takeover-reborn).

## What is inside

| Folder | Role |
|---|---|
| `swf/` | parser of the SWF format (dictionary, timelines, linkage classes) |
| `vector/` | CPU rasterizer of SWF shapes |
| `engine/` | the runtime, display list, timelines, rendering (SDL3 and OpenGL 3.3), audio, input, texts |
| `tools/assetpack` | converts a game SWF into an asset pack (stripped SWF, PNG bitmaps, MP3 sounds) |
| `tools/swfdump` | prints what a SWF contains |
| `tools/shaperender` | renders shapes to PNG, to check the rasterizer |
| `tools/clipview` | plays one symbol of an asset pack |

Texts can be translated (`Library::translate`), and TrueType fonts can stand
in for the SWF ones (`Library::replaceFont`), for letters a SWF lacks.

## Building

Kiln needs CMake 3.24, a C++20 compiler, zlib, cairo and SDL3 (fetched by
CMake when the system has none).

```bash
tools/fetch_third_parties.sh
cmake -S . -B build
cmake --build build -j
```

Inside a game, add it as a submodule and link the engine.

```cmake
add_subdirectory(kiln)
target_link_libraries(my_game PRIVATE kiln::engine)
```

`KILN_BUILD_ENGINE` and `KILN_BUILD_TOOLS` turn each half off.

## License

Kiln is free software under the GNU Lesser General Public License version 3
(see `COPYING.LESSER` and `COPYING`). A game may use it under any license, as
long as changes to Kiln itself stay free.

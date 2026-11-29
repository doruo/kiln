# Third-party code

Single-header libraries, fetched at pinned versions with their licenses by
`tools/fetch_third_parties.sh`. They are not versioned. Do not edit them,
change the pinned version in the script instead.

| Directory | Library | Version | License |
|---|---|---|---|
| `stb/` | stb_image, stb_image_write, stb_truetype | master | MIT / public domain |
| `miniaudio/` | miniaudio | 0.11.22 | MIT-0 / public domain |
| `nlohmann/` | JSON for Modern C++ | 3.11.3 | MIT |

SDL3 is not fetched here. CMake uses the system package (`libsdl3-dev`) when
available, and otherwise downloads the pinned release (see `cmake/Dependencies.cmake`).

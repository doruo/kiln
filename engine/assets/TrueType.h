// TrueType.h - a TrueType font read as an embedded SWF font.
//
// A language may need letters the SWF fonts lack (accents, other scripts).
// Its TrueType fonts become ordinary fonts of the Library, with the EM square
// and outlines of DefineFont3, so every text draws them unchanged.
#pragma once

#include "swf/Characters.h"
#include "swf/DrawList.h"

#include <filesystem>
#include <string>
#include <vector>

namespace kiln {

    struct TrueTypeFont {
        swf::FontDef definition;
        std::vector<swf::DrawList> outlines; ///< One per glyph, like Library::glyphs.
    };

    /// Reads the Latin, Greek and Cyrillic letters of a .ttf file. Throws
    /// std::runtime_error when the file can't be read.
    TrueTypeFont readTrueType(const std::filesystem::path& file, swf::CharacterId id, const std::string& name);

} // namespace kiln

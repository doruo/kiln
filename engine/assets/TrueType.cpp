#include "engine/assets/TrueType.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb/stb_truetype.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace kiln {

    namespace {

        // DefineFont3 outlines and metrics use a 1024-unit EM square at 20x.
        constexpr float kEmUnits = 1024.0f * 20.0f;

        // The characters a translation may need.
        constexpr std::pair<char32_t, char32_t> kRanges[] = {
            {0x0020, 0x024F}, // Latin with its accents
            {0x0370, 0x04FF}, // Greek and Cyrillic
            {0x2000, 0x206F}, // punctuation
            {0x20AC, 0x20AC}, // euro sign
        };

        swf::DrawList outline(const stbtt_fontinfo& info, int glyph, float scale) {
            using Op = swf::PathCommand::Op;

            stbtt_vertex* vertices = nullptr;
            const int count = stbtt_GetGlyphShape(&info, glyph, &vertices);

            // TrueType is y up and fills by winding, SWF is y down.
            const auto point = [&](short x, short y) { return swf::PathPoint{x * scale, -y * scale}; };
            swf::FillCommand fill;
            fill.nonZeroWinding = true;
            auto& path = fill.path.commands;
            swf::PathPoint from;

            for (int i = 0; i < count; ++i) {
                const stbtt_vertex& v = vertices[i];
                const swf::PathPoint to = point(v.x, v.y);

                if (v.type == STBTT_vmove) {
                    if (!path.empty())
                        path.push_back({Op::Close, {}, {}});

                    path.push_back({Op::MoveTo, {}, to});
                } else if (v.type == STBTT_vline) {
                    path.push_back({Op::LineTo, {}, to});
                } else if (v.type == STBTT_vcurve) {
                    path.push_back({Op::QuadTo, point(v.cx, v.cy), to});
                } else {
                    // OpenType cubic curves, close enough as one quadratic.
                    const swf::PathPoint c1 = point(v.cx, v.cy), c2 = point(v.cx1, v.cy1);
                    path.push_back({Op::QuadTo, {(3 * (c1.x + c2.x) - from.x - to.x) / 4, (3 * (c1.y + c2.y) - from.y - to.y) / 4}, to});
                }

                from = to;
            }

            stbtt_FreeShape(&info, vertices);

            swf::DrawList list;

            if (!path.empty()) {
                path.push_back({Op::Close, {}, {}});
                list.commands.emplace_back(std::move(fill));
            }

            return list;
        }

    } // namespace

    TrueTypeFont readTrueType(const std::filesystem::path& file, swf::CharacterId id, const std::string& name) {
        std::ifstream stream(file, std::ios::binary);
        const std::vector<unsigned char> data{std::istreambuf_iterator<char>(stream), {}};

        stbtt_fontinfo info;
        if (data.empty() || !stbtt_InitFont(&info, data.data(), stbtt_GetFontOffsetForIndex(data.data(), 0)))
            throw std::runtime_error("can't read the font " + file.string());

        const double scale = stbtt_ScaleForMappingEmToPixels(&info, kEmUnits);
        int ascent = 0, descent = 0, lineGap = 0;
        stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);

        TrueTypeFont font;
        swf::FontDef& definition = font.definition;
        definition.id = id;
        definition.name = name;
        definition.hasLayout = true;
        definition.ascent = static_cast<int>(std::lround(ascent * scale));
        definition.descent = static_cast<int>(std::lround(-descent * scale));
        definition.leading = static_cast<int>(std::lround(lineGap * scale));

        for (const auto& [first, last] : kRanges) {
            for (char32_t c = first; c <= last; ++c) {
                const int glyph = stbtt_FindGlyphIndex(&info, static_cast<int>(c));
                if (glyph == 0)
                    continue; // not in the font

                int advance = 0, bearing = 0;
                stbtt_GetGlyphHMetrics(&info, glyph, &advance, &bearing);

                definition.codeTable.push_back(static_cast<std::uint16_t>(c));
                definition.advances.push_back(static_cast<std::int16_t>(std::min(std::lround(advance * scale), 32767L)));
                definition.glyphShapes.emplace_back(); // the outline is already built
                font.outlines.push_back(outline(info, glyph, static_cast<float>(scale)));
            }
        }

        return font;
    }

} // namespace kiln

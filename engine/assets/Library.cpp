#include "engine/assets/Library.h"

#include "engine/assets/TrueType.h"
#include "engine/core/Utf8.h"

#include <algorithm>

#include <nlohmann/json.hpp>
#include <stb/stb_image.h>

#include <cmath>
#include <fstream>
#include <stdexcept>

namespace kiln {

    // /----- HELPERS -----/

    namespace {

        // DefineFont3 outlines and metrics use a 1024-unit EM square at 20x.
        constexpr double kEmUnits = 1024.0 * 20.0;

        swf::PathPoint transformPoint(const swf::Matrix& m, double x, double y) {
            return {
                static_cast<float>(m.a * x + m.c * y + m.tx), 
                static_cast<float>(m.b * x + m.d * y + m.ty)
            };
        }

        bool covers(const swf::FontDef& font, std::u32string_view text) {
            return std::ranges::all_of(text, [&](char32_t c) {
                return c == U' ' || std::ranges::find(font.codeTable, c) != font.codeTable.end();
            });
        }

        int lerpInt(int a, int b, double t) { 
            return static_cast<int>(std::lround(a + (b - a) * t)); 
        }

    } // namespace

    Library::Library(const std::filesystem::path& packDirectory)
        : root_(packDirectory), movie_(swf::Movie::loadFile(packDirectory / "library.swf")) 
    {

        std::ifstream manifestFile(root_ / "manifest.json");

        if (!manifestFile)
            throw std::runtime_error("missing manifest.json in " + root_.string());

        const nlohmann::json manifest = nlohmann::json::parse(manifestFile);

        stageWidth_ = manifest.at("stage").at("width").get<int>();
        stageHeight_ = manifest.at("stage").at("height").get<int>();
        frameRate_ = manifest.at("stage").at("frameRate").get<double>();

        for (const auto& b : manifest.at("bitmaps")) {
            bitmapFiles_
                [b.at("id").get<swf::CharacterId>()] 
                = root_ / b.at("file").get<std::string>();
        }

        for (const auto& s : manifest.at("sounds")) {

            SoundInfo info;

            info.id = s.at("id").get<swf::CharacterId>();
            info.file = root_ / s.at("file").get<std::string>();

            info.sampleRate = s.at("sampleRate").get<int>();
            info.stereo = s.at("stereo").get<bool>();
            info.sampleCount = s.at("sampleCount").get<std::uint32_t>();
            info.seekSamples = s.value("seekSamples", 0);
            sounds_[info.id] = info;
        }
    }

    // /----- SHAPES -----/

    const swf::DrawList* Library::drawList(swf::CharacterId id, std::uint16_t ratio) {
        if (const auto* morph = movie_.get<swf::MorphShapeDef>(id)) {
            const std::uint32_t key = (static_cast<std::uint32_t>(id) << 16) | ratio;
            auto& cached = morphDrawLists_[key];
            if (!cached) {
                auto& geometry = morphs_[id];
                if (!geometry)
                    geometry = std::make_unique<swf::MorphShapeGeometry>(swf::parseMorphShape(morph->records, morph->version));

                cached = std::make_unique<swf::DrawList>(
                    swf::buildDrawList(swf::interpolateMorph(*geometry, ratio / 65535.0)));
            }

            return cached.get();
        }

        auto& cached = drawLists_[id];
        if (cached)
            return cached.get();

        if (const auto* shape = movie_.get<swf::ShapeDef>(id)) {
            cached = std::make_unique<swf::DrawList>(
                swf::buildDrawList(swf::parseShapeWithStyle(shape->records, shape->version), shape->usesFillWindingRule));
        } else if (const auto* text = movie_.get<swf::TextDef>(id)) {
            cached = std::make_unique<swf::DrawList>(buildTextDrawList(*text));
        } else {
            drawLists_.erase(id);
            return nullptr;
        }

        return cached.get();
    }

    swf::Rect Library::bounds(swf::CharacterId id, std::uint16_t ratio) {
        if (const auto* shape = movie_.get<swf::ShapeDef>(id))
            return shape->bounds;

        if (const auto* text = movie_.get<swf::TextDef>(id)) {
            if (translate)
                drawList(id); // a translation may grow the text

            const auto grown = translatedBounds_.find(id);
            return grown != translatedBounds_.end() ? grown->second : text->bounds;
        }

        if (const auto* morph = movie_.get<swf::MorphShapeDef>(id)) {
            const double t = ratio / 65535.0;
            const swf::Rect& s = morph->startBounds;
            const swf::Rect& e = morph->endBounds;
            return {lerpInt(s.xMin, e.xMin, t), lerpInt(s.xMax, e.xMax, t), lerpInt(s.yMin, e.yMin, t),
                    lerpInt(s.yMax, e.yMax, t)};
        }

        return {};
    }

    // /----- FONTS AND TEXT -----/

    const std::vector<swf::DrawList>* Library::glyphs(swf::CharacterId fontId) {
        auto& cache = glyphs_[fontId];

        if (const auto* font = movie_.get<swf::FontDef>(fontId); font && cache.empty())
            for (const auto& g : font->glyphShapes)
                cache.push_back(swf::buildDrawList(swf::parseGlyph(g)));

        return cache.empty() ? nullptr : &cache;
    }

    void Library::replaceFont(const std::string& name, const std::filesystem::path& file) {
        // TrueType fonts take the ids above the SWF ones.
        const auto id = static_cast<swf::CharacterId>(0xFFFF - replacements_.size());
        TrueTypeFont font = readTrueType(file, id, name);
        glyphs_[id] = std::move(font.outlines);
        replacements_[name] = std::move(font.definition);
    }

    const swf::FontDef* Library::replacement(const std::string& name) const {
        const auto found = replacements_.find(name);
        return found != replacements_.end() ? &found->second : nullptr;
    }

    const swf::FontDef* Library::findFont(std::string_view name, bool bold, bool italic,
                                          std::u32string_view mustContain) const {
        if (const auto* replaced = replacement(std::string(name)))
            return replaced;

        const swf::FontDef* best = nullptr;
        int bestScore = -1;

        for (const auto& [id, character] : movie_.characters()) {
            const auto* font = std::get_if<swf::FontDef>(&character);
            if (!font || font->name != name || font->glyphShapes.empty())
                continue;

            int covered = 0;

            for (const char32_t c : mustContain)
                if (std::find(font->codeTable.begin(), font->codeTable.end(), c) != font->codeTable.end())
                    ++covered;
            // Coverage matters most, then style, then the larger subset.
            const int score = covered * 4 + (font->bold == bold ? 2 : 0) + (font->italic == italic ? 1 : 0);
            if (score > bestScore || (score == bestScore && font->glyphShapes.size() > best->glyphShapes.size())) {
                best = font;
                bestScore = score;
            }
        }

        return best;
    }

    const swf::FontDef* Library::findFontCovering(std::u32string_view text, bool bold, bool italic) const {
        const swf::FontDef* best = nullptr;
        int bestScore = -1;

        for (const auto& [id, character] : movie_.characters()) {
            const auto* font = std::get_if<swf::FontDef>(&character);
            if (!font || font->glyphShapes.empty())
                continue;

            if (!covers(*font, text))
                continue;

            const int score = (font->bold == bold ? 2 : 0) + (font->italic == italic ? 1 : 0);
            if (score > bestScore)
                best = font, bestScore = score;
        }

        if (!best)
            for (const auto& [replaced, font] : replacements_)
                if (covers(font, text))
                    return &font;

        return best;
    }

    swf::DrawList Library::buildTextDrawList(const swf::TextDef& text) {
        // Each glyph is a font shape in the EM square, scaled to the run's
        // height and placed on the baseline at the pen position.
        std::vector<PlacedGlyph> placed = placeGlyphs(text);
        const bool translated = translate && translateGlyphs(placed);
        swf::DrawList out;
        swf::Rect bounds = text.bounds;

        for (const PlacedGlyph& glyph : placed) {
            const auto* shapes = this->glyphs(glyph.font->id);
            if (!shapes || glyph.index >= shapes->size())
                continue;

            const double scale = glyph.height / kEmUnits;

            for (const auto& command : (*shapes)[glyph.index].commands) {
                const auto* fill = std::get_if<swf::FillCommand>(&command);
                if (!fill)
                    continue;

                swf::FillCommand drawn;
                drawn.style.color = glyph.color;
                drawn.nonZeroWinding = fill->nonZeroWinding;

                for (auto c : fill->path.commands) {
                    c.to = transformPoint(text.matrix, glyph.x + c.to.x * scale, glyph.y + c.to.y * scale);
                    c.control = transformPoint(text.matrix, glyph.x + c.control.x * scale, glyph.y + c.control.y * scale);
                    drawn.path.commands.push_back(c);

                    bounds.xMin = std::min(bounds.xMin, static_cast<std::int32_t>(std::floor(c.to.x)));
                    bounds.xMax = std::max(bounds.xMax, static_cast<std::int32_t>(std::ceil(c.to.x)));
                    bounds.yMin = std::min(bounds.yMin, static_cast<std::int32_t>(std::floor(c.to.y)));
                    bounds.yMax = std::max(bounds.yMax, static_cast<std::int32_t>(std::ceil(c.to.y)));
                }

                out.commands.emplace_back(std::move(drawn));
            }
        }

        if (translated)
            translatedBounds_[text.id] = bounds;

        return out;
    }

    std::vector<Library::PlacedGlyph> Library::placeGlyphs(const swf::TextDef& text) const {
        // Static text is a list of glyph runs. A run may change the font, the
        // color, the height and the pen position, each glyph moves the pen.
        std::vector<PlacedGlyph> out;
        PlacedGlyph pen;

        for (const auto& record : text.records) {
            if (record.fontId)
                pen.font = movie_.get<swf::FontDef>(*record.fontId);

            if (record.color)
                pen.color = *record.color;

            if (record.height)
                pen.height = *record.height;

            if (record.xOffset)
                pen.x = *record.xOffset;

            if (record.yOffset)
                pen.y = *record.yOffset;

            for (const auto& glyph : record.glyphs) {
                pen.index = glyph.index;
                pen.advance = glyph.advance;

                if (pen.font)
                    out.push_back(pen);

                pen.x += glyph.advance;
            }
        }

        return out;
    }

    bool Library::translateGlyphs(std::vector<PlacedGlyph>& glyphs) const {
        // The English text is read back from the fonts, one line per baseline.
        std::vector<std::vector<PlacedGlyph>> lines;
        std::u32string english;

        const auto endLine = [&] {
            while (english.ends_with(U' '))
                english.pop_back();
        };

        for (const PlacedGlyph& glyph : glyphs) {
            if (lines.empty() || glyph.y != lines.back().back().y) {
                if (!lines.empty()) {
                    endLine();
                    english += U'\n';
                }

                lines.emplace_back();
            }

            lines.back().push_back(glyph);
            english += glyph.index < glyph.font->codeTable.size() ? glyph.font->codeTable[glyph.index] : U'?';
        }

        endLine();

        const std::u32string translated = decodeUtf8(translate(encodeUtf8(english)));
        if (lines.empty() || translated == english)
            return false;

        // The alignment is baked in the positions, so it is guessed back.
        // Lines starting at one x are left aligned, lines ending at one x are
        // right aligned, anything else is centered (a single line too).
        const auto left = [](const auto& line) { return line.front().x; };
        const auto right = [](const auto& line) { return line.back().x + line.back().advance; };
        const auto shared = [&](auto edge) {
            return lines.size() > 1 && std::ranges::all_of(lines, [&](const auto& line) {
                return std::abs(edge(line) - edge(lines.front())) < swf::kTwipsPerPixel;
            });
        };
        const double align = shared(left) ? 0 : shared(right) ? 1 : 0.5;
        const double spacing = lines.size() > 1 ? lines[1].front().y - lines[0].front().y : lines[0].front().height * 1.2;

        // Each translated line takes the style and place of the English line
        // it replaces. Extra lines follow the last one.
        glyphs.clear();
        std::size_t row = 0;

        for (std::size_t begin = 0; begin <= translated.size(); ++row) {
            const std::size_t end = std::min(translated.find(U'\n', begin), translated.size());
            const std::u32string_view text = std::u32string_view(translated).substr(begin, end - begin);
            begin = end + 1;

            const auto& model = lines[std::min(row, lines.size() - 1)];
            PlacedGlyph pen = model.front();
            pen.y += spacing * static_cast<double>(row - std::min(row, lines.size() - 1));
            pen.x = 0;

            // Each static text embeds only its own letters, so another font
            // may be needed. The same name first, then any font.
            if (const auto* font = findFont(pen.font->name, pen.font->bold, pen.font->italic, text))
                pen.font = font;

            if (!covers(*pen.font, text))
                if (const auto* font = findFontCovering(text, pen.font->bold, pen.font->italic))
                    pen.font = font;

            const std::size_t first = glyphs.size();

            for (const char32_t c : text) {
                const auto found = std::find(pen.font->codeTable.begin(), pen.font->codeTable.end(), c);
                pen.index = static_cast<std::size_t>(found - pen.font->codeTable.begin());
                pen.advance = pen.font->hasLayout && pen.index < pen.font->advances.size()
                                  ? pen.font->advances[pen.index] * pen.height / kEmUnits
                                  : pen.height * 0.25; // a missing glyph leaves a space

                if (found != pen.font->codeTable.end())
                    glyphs.push_back(pen);

                pen.x += pen.advance;
            }

            const double anchor = left(model) + align * (right(model) - left(model));

            for (std::size_t i = first; i < glyphs.size(); ++i)
                glyphs[i].x += anchor - align * pen.x;
        }

        return true;
    }

    // /----- BITMAPS AND SOUNDS -----/

    const vector::Image* Library::bitmap(swf::CharacterId id) {
        auto& cached = bitmaps_[id];
        if (cached)
            return cached->width > 0 ? cached.get() : nullptr;

        cached = std::make_unique<vector::Image>();
        const auto file = bitmapFiles_.find(id);
        if (file == bitmapFiles_.end())
            return nullptr;

        int w = 0, h = 0, channels = 0;
        stbi_uc* rgba = stbi_load(file->second.c_str(), &w, &h, &channels, 4);
        if (!rgba)
            return nullptr;
        *cached = vector::Image(w, h);
        // PNG holds straight RGBA. The renderer works in premultiplied BGRA.
        for (std::size_t i = 0; i < static_cast<std::size_t>(w) * h; ++i) {
            const unsigned a = rgba[i * 4 + 3];
            auto premultiply = [a](unsigned c) { return static_cast<std::uint8_t>((c * a + 127) / 255); };
            cached->pixels[i * 4 + 0] = premultiply(rgba[i * 4 + 2]);
            cached->pixels[i * 4 + 1] = premultiply(rgba[i * 4 + 1]);
            cached->pixels[i * 4 + 2] = premultiply(rgba[i * 4 + 0]);
            cached->pixels[i * 4 + 3] = static_cast<std::uint8_t>(a);
        }

        stbi_image_free(rgba);
        return cached.get();
    }

    const SoundInfo* Library::sound(swf::CharacterId id) const {
        const auto it = sounds_.find(id);
        return it == sounds_.end() ? nullptr : &it->second;
    }

} // namespace kiln

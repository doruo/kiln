// Utf8.h - conversions between UTF-8 strings and code points.
#pragma once

#include <string>
#include <string_view>

namespace kiln {

    inline std::u32string decodeUtf8(std::string_view s) {
        std::u32string out;

        for (std::size_t i = 0; i < s.size();) {
            const auto c = static_cast<unsigned char>(s[i]);
            int extra = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
            char32_t cp = extra == 0 ? c : extra == 1 ? (c & 0x1F) : extra == 2 ? (c & 0x0F) : (c & 0x07);
            ++i;

            for (; extra > 0 && i < s.size(); --extra, ++i)
                cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 0x3F);

            out.push_back(cp);
        }

        return out;
    }

    inline std::string encodeUtf8(std::u32string_view s) {
        std::string out;

        for (const char32_t cp : s) {
            if (cp < 0x80) {
                out.push_back(static_cast<char>(cp));
            } else if (cp < 0x800) {
                out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else if (cp < 0x10000) {
                out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else {
                out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
        }

        return out;
    }

} // namespace kiln

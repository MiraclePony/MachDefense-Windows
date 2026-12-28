#pragma once
#include <cstddef>
#include <string_view>

namespace md::profile {
// The original slot reserves 32 bytes including a trailing NUL. Each allowed
// character occupies one UTF-16 code unit and at most three bytes in UTF-8.
inline constexpr std::size_t maxCharacters = 10;
static_assert(maxCharacters * 3 + 1 <= 32);

inline bool validName(std::string_view value) {
    if (value.empty() || value.size() > 31) return false;
    bool visible = false;
    std::size_t length = 0;
    for (std::size_t i = 0; i < value.size();) {
        if (++length > maxCharacters) return false;
        const auto first = static_cast<unsigned char>(value[i++]);
        unsigned ch = first;
        if (first >= 0x80) {
            if (first < 0xc2 || first >= 0xf0) return false;
            const unsigned extra = first < 0xe0 ? 1 : 2;
            if (i + extra > value.size()) return false;
            ch &= extra == 1 ? 0x1f : 0x0f;
            for (unsigned k = 0; k < extra; ++k) {
                const auto next = static_cast<unsigned char>(value[i++]);
                if ((next & 0xc0) != 0x80) return false;
                ch = (ch << 6) | (next & 0x3f);
            }
            if (extra == 2 && ch < 0x800) return false;
        }
        // Preserve all existing printable ASCII. Limit CJK to glyphs in the
        // embedded typeface so that names also work on English-only systems.
        const bool supported = (ch >= 0x20 && ch <= 0x7e) || ch == 0xb7 ||
             (ch >= 0x3000 && ch <= 0x301f) || (ch >= 0x3400 && ch <= 0x4db5) ||
             (ch >= 0x4e00 && ch <= 0x9fef) || (ch >= 0xff01 && ch <= 0xff5e);
        if (!supported) return false;
        if (ch != ' ' && ch != 0x3000) visible = true;
    }
    return visible;
}
}


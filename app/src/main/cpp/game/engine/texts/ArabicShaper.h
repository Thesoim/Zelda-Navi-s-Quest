/*
    Zelda Navi's Quest - Android port (The Soim)
    Arabic support: converts UTF-8 Arabic text into the game's one-byte glyph codes
    (contextual forms: isolated / final / initial / medial). [tags] are kept untouched.
*/
#ifndef __ARABIC_SHAPER_H__
#define __ARABIC_SHAPER_H__

#include <string>

namespace ArabicShaper {
    // UTF-8 line (may contain [c=1] style tags) -> byte string of glyph codes, in logical order
    std::string shape(const std::string& utf8);
    // true for the one-byte glyph cell codes produced by shape(): 0x80..0xFF, 1..8, 11, 12, 14..31
    inline bool isGlyphCode(unsigned char c) { return c >= 0x80 || (c >= 1 && c <= 8) || c == 11 || c == 12 || (c >= 14 && c <= 31); }
    // glyph cell code -> column index in font.png (counted from the first Arabic column)
    inline int glyphIndex(unsigned char c) {
        if (c >= 0x80) return c - 0x80;
        if (c <= 8) return 128 + (c - 1);
        if (c == 11) return 136;
        if (c == 12) return 137;
        return 138 + (c - 14);
    }
}

#endif

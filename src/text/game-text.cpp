#include "game-text.h"

#include <cstdint>

namespace {

bool isUtf8(const std::string& s) {
    size_t i = 0;
    while(i < s.size()) {
        const auto c = uint8_t(s[i++]);
        int n = 0;
        if(c < 0x80) continue;
        else if(c >= 0xc2 && c <= 0xdf) n = 1;
        else if(c >= 0xe0 && c <= 0xef) n = 2;
        else if(c >= 0xf0 && c <= 0xf4) n = 3;
        else return false;
        while(n-- > 0) {
            if(i >= s.size() || (uint8_t(s[i++]) & 0xc0) != 0x80) return false;
        }
    }
    return true;
}

} // namespace

std::string toDisplayUtf8(const std::string& text) {
    if(isUtf8(text)) return text;
    // 0x80-0x9f, where Windows-1252 differs from Latin-1 (0 = unassigned)
    static const uint16_t k1252[32] = {
        0x20ac, 0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021,
        0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017d, 0,
        0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,
        0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0, 0x017e, 0x0178
    };
    std::string out;
    out.reserve(text.size() + text.size() / 8);
    for(size_t i = 0; i < text.size(); i++) {
        const auto c = uint8_t(text[i]);
        // French letters of our own UTF-8 texts, joined to a game text
        if((c == 0xc2 || c == 0xc3) && i + 1 < text.size() &&
           (uint8_t(text[i + 1]) & 0xc0) == 0x80) {
            out += text[i++];
            out += text[i];
            continue;
        }
        uint32_t u = c;
        if(c >= 0x80 && c < 0xa0) u = k1252[c - 0x80];
        if(u == 0 && c != 0) continue; // unassigned
        if(u < 0x80) {
            out += char(u);
        } else if(u < 0x800) {
            out += char(0xc0 | (u >> 6));
            out += char(0x80 | (u & 0x3f));
        } else {
            out += char(0xe0 | (u >> 12));
            out += char(0x80 | ((u >> 6) & 0x3f));
            out += char(0x80 | (u & 0x3f));
        }
    }
    return out;
}

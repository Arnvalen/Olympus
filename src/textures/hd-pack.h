#ifndef HD_PACK_H
#define HD_PACK_H

#include <SDL2/SDL.h>
#include <string>

// Optional HD sprites, built from the player's own files by hd/build.py.
// DATA_HD/<sg name>.hdp holds a kScale-times larger PNG per .sg3 record:
//   "ZHDP", u32 version, u32 scale, u32 count,
//   count * { u32 offset, u32 length } (length 0 = no HD version), PNG blobs.
// No pack, or no entry for a record: the original sprite is used.
class HdPack {
public:
    static constexpr int kScale = 2;

    // Returns a new RGBA32 surface (caller owns) or nullptr.
    static SDL_Surface* load(const std::string& sgName, const int record);
    static bool available(const std::string& sgName);
};

#endif // HD_PACK_H

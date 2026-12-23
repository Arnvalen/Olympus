#include "hd-pack.h"

#include <SDL2/SDL_image.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <vector>

#include "game-dir.h"

namespace {

struct Pack {
    std::ifstream fFile;
    std::vector<uint32_t> fIndex; // offset, length pairs
};

Pack& openPack(const std::string& sgName) {
    static std::map<std::string, Pack> packs;
    const auto it = packs.find(sgName);
    if(it != packs.end()) return it->second;
    auto& pack = packs[sgName];
    const auto path = GameDir::path("DATA_HD/" + sgName + ".hdp");
    pack.fFile.open(path, std::ios::binary | std::ios::ate);
    if(!pack.fFile) return pack;
    const std::streamoff size = pack.fFile.tellg();
    pack.fFile.seekg(0);
    char magic[4];
    uint32_t head[3]; // version, scale, count
    pack.fFile.read(magic, 4);
    pack.fFile.read(reinterpret_cast<char*>(head), sizeof(head));
    if(!pack.fFile || memcmp(magic, "ZHDP", 4) != 0 || head[0] != 1 ||
       head[1] != uint32_t(HdPack::kScale) ||
       std::streamoff(16) + std::streamoff(head[2]) * 8 > size) {
        printf("HdPack: '%s' is not a valid pack\n", path.c_str());
        return pack;
    }
    pack.fIndex.resize(size_t(head[2]) * 2);
    pack.fFile.read(reinterpret_cast<char*>(pack.fIndex.data()),
                    std::streamsize(pack.fIndex.size() * 4));
    if(!pack.fFile) pack.fIndex.clear();
    return pack;
}

} // namespace

bool HdPack::available(const std::string& sgName) {
    return !openPack(sgName).fIndex.empty();
}

SDL_Surface* HdPack::load(const std::string& sgName, const int record) {
    auto& pack = openPack(sgName);
    if(record < 0 || size_t(record) * 2 + 1 >= pack.fIndex.size()) return nullptr;
    const uint32_t offset = pack.fIndex[size_t(record) * 2];
    const uint32_t length = pack.fIndex[size_t(record) * 2 + 1];
    if(length == 0 || length > (64u << 20)) return nullptr;
    std::vector<char> png(length);
    pack.fFile.clear();
    pack.fFile.seekg(offset);
    pack.fFile.read(png.data(), length);
    if(!pack.fFile) return nullptr;
    SDL_Surface* const loaded = IMG_Load_RW(
                SDL_RWFromConstMem(png.data(), int(length)), 1);
    if(!loaded) return nullptr;
    const auto rgba = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(loaded);
    return rgba;
}

// The Ninja Gaiden engine's menu sprites and their textures, for the patches that write words into them (the EXIT GAME
// rows: games/ngb/ngb_exitmenu.cpp for Black's European release, games/ng04/ng04_exitmenu.cpp for 2004's title menu).
// A sprite number gives a record (the game's lookup, eax = the number) whose +0x10 is a texture number; the texture
// table holds {texture, palette} per texture number, each a D3D pixel container in Xbox memory.
#pragma once

#include <cstddef>
#include <cstdint>

namespace xtex {

struct XTex { // the game's texture (a D3D pixel container)
    uint32_t common, data, lock, format, size;
    uint32_t width() const { return 1u << ((format >> 20) & 15); }  // swizzled: log2 sizes in the format
    uint32_t height() const { return 1u << ((format >> 24) & 15); }
    uint32_t colour() const { return (format >> 8) & 0xFF; }         // 0x0B P8, 0x19 A8
};

inline uint8_t *va(uint32_t phys) { return (uint8_t *)(uintptr_t)(phys | 0x80000000u); }

uint32_t fnv(const void *p, size_t n);

// Morton order of a swizzled texture: x and y bits interleaved from bit 0 while both have bits left
struct Swz {
    uint32_t mx = 0, my = 0;
    Swz(uint32_t w, uint32_t h);
    uint32_t at(uint32_t x, uint32_t y) const;
};

struct Sprite { // a sprite's texture and palette (nullptr: not loaded)
    XTex *tex = nullptr;
    const uint32_t *pal = nullptr;
    uint8_t *pixels() const { return va(tex->data); }
};
// lookup: the game's sprite record function (eax = the number); table / count: the texture table and its size
Sprite sprite(uint32_t lookup, uint32_t table, uint32_t count, uint32_t number);

// The palette entry nearest to an ARGB colour (all four channels)
uint8_t nearest(const uint32_t *pal, uint32_t argb);

// Pixels written into a texture: the texture cache uploads them again (d3d/texture.cpp)
void written(const void *p, uint32_t len);

} // namespace xtex

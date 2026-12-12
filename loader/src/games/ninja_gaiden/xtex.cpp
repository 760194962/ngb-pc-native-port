// The Ninja Gaiden engine's menu sprites and their textures (xtex.h).
#include "games/ninja_gaiden/xtex.h"

namespace xd3d { void texture_note_write(const void *p, uint32_t len); } // d3d/texture.cpp

namespace xtex {

uint32_t fnv(const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

Swz::Swz(uint32_t w, uint32_t h)
{
    for (uint32_t bit = 1; w > 1 || h > 1;) {
        if (w > 1) mx |= bit, bit <<= 1, w >>= 1;
        if (h > 1) my |= bit, bit <<= 1, h >>= 1;
    }
}

static uint32_t deposit(uint32_t v, uint32_t m)
{
    uint32_t r = 0;
    for (uint32_t i = 0, bit = 1; m >> i; i++)
        if ((m >> i) & 1) {
            if (v & bit) r |= 1u << i;
            bit <<= 1;
        }
    return r;
}

uint32_t Swz::at(uint32_t x, uint32_t y) const { return deposit(x, mx) | deposit(y, my); }

Sprite sprite(uint32_t lookup, uint32_t table, uint32_t count, uint32_t number)
{
    uint32_t rec = 0;
    __asm {
        mov eax, number
        call dword ptr [lookup]
        mov rec, eax
    }
    Sprite s;
    if (!rec) return s;
    uint32_t n = *(const uint32_t *)(uintptr_t)(rec + 0x10);
    if (n >= count) return s;
    const uint32_t *e = (const uint32_t *)(uintptr_t)(table + n * 8);
    s.tex = (XTex *)(uintptr_t)e[0];
    if (s.tex && e[1]) s.pal = (const uint32_t *)va(((const XTex *)(uintptr_t)e[1])->data);
    return s;
}

uint8_t nearest(const uint32_t *pal, uint32_t c)
{
    uint32_t best = ~0u;
    uint8_t bi = 0;
    for (int i = 0; i < 256; i++) {
        uint32_t q = pal[i], e2 = 0;
        for (int s = 0; s < 32; s += 8) {
            int e = (int)((c >> s) & 255) - (int)((q >> s) & 255);
            e2 += (uint32_t)(e * e);
        }
        if (e2 < best) best = e2, bi = (uint8_t)i;
    }
    return bi;
}

void written(const void *p, uint32_t len) { xd3d::texture_note_write(p, len); }

} // namespace xtex

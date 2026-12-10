// Changing the game's code in place (code_patch.h).
#include "code_patch.h"

#include <windows.h>

#include <cstring>

namespace codepatch {

bool is(uint32_t at, const void *bytes, size_t n) { return memcmp((const void *)(uintptr_t)at, bytes, n) == 0; }

bool is(uint32_t at, std::initializer_list<uint8_t> bytes) { return is(at, bytes.begin(), bytes.size()); }

void put(uint32_t at, const void *bytes, size_t n)
{
    void *p = (void *)(uintptr_t)at;
    DWORD old;
    VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy(p, bytes, n);
    VirtualProtect(p, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, n);
}

void put_u32(uint32_t at, uint32_t v) { put(at, &v, 4); }

void call_bytes(uint32_t at, uint32_t to, uint8_t out[5])
{
    out[0] = 0xE8;
    int32_t rel = (int32_t)(to - (at + 5));
    memcpy(out + 1, &rel, 4);
}

bool is_call(uint32_t at, uint32_t to)
{
    uint8_t b[5];
    call_bytes(at, to, b);
    return is(at, b, 5);
}

void branch(uint32_t at, uint8_t op, const void *to, uint32_t len)
{
    uint8_t b[16];
    b[0] = op;
    int32_t rel = (int32_t)((uintptr_t)to - (at + 5));
    memcpy(b + 1, &rel, 4);
    if (len < 5) len = 5; // the branch itself
    if (len > sizeof b) len = sizeof b;
    for (uint32_t i = 5; i < len; i++) b[i] = 0x90;
    put(at, b, len);
}

uint32_t moved_entry(uint32_t at, uint32_t len)
{
    // a page of our own for them (a few dozen bytes each, a handful in a run)
    static uint8_t *page;
    static size_t used;
    const size_t need = len + 5;
    if (!page || used + need > 4096) {
        page = (uint8_t *)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        used = 0;
        if (!page) return 0;
    }
    uint8_t *p = page + used;
    used += need;
    memcpy(p, (const void *)(uintptr_t)at, len);
    p[len] = 0xE9;
    int32_t rel = (int32_t)((at + len) - ((uintptr_t)p + len + 5));
    memcpy(p + len + 1, &rel, 4);
    FlushInstructionCache(GetCurrentProcess(), p, need);
    return (uint32_t)(uintptr_t)p;
}

} // namespace codepatch

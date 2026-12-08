// Ninja Gaiden Black's music and movie player on surround speakers (Dolby Digital / DTS / Dolby Surround): it splits the
// sound into six channels in three buffers and gives each channel the music volume from its table (0x44D926 in x2.1,
// hundredths of a dB: -962 is -9.62 dB), but the function that sets one channel's (FUN_00331940) multiplies it by ten
// first (lea ecx,[ecx+ecx*4]; shl ecx,1): -96.2 dB, the opening movie and the title music silent with 5.1 on. The stereo
// path sets the buffer's volume and never comes here. The ten goes (five NOPs); found by its bytes, the same at 0x331958
// in every Black build; Ninja Gaiden 2004 has no such code. (In main.cpp up to docs/33 stage 2.)
#include "games/games.h"

#include "common.h"

#include <windows.h>

#include <cstring>

void install_music51_fix(uint32_t text_va, uint32_t text_size)
{
    static const uint8_t pat[] = {0x8D, 0x0C, 0x89, 0xD1, 0xE1, 0x85, 0xC9, 0x7E, 0x04, 0x33, 0xC9,
                                  0xEB, 0x0D, 0x81, 0xF9, 0xF0, 0xD8, 0xFF, 0xFF};
    uint8_t *p = (uint8_t *)(uintptr_t)text_va, *hit = nullptr;
    int hits = 0;
    for (uint32_t i = 0; i + sizeof pat <= text_size; i++)
        if (p[i] == pat[0] && !memcmp(p + i, pat, sizeof pat)) hit = p + i, hits++;
    if (hits != 1) {
        if (hits) logf("music 5.1: the x10 found %d times, left as it is", hits);
        return;
    }
    DWORD old;
    VirtualProtect(hit, 5, PAGE_EXECUTE_READWRITE, &old);
    memset(hit, 0x90, 5);
    VirtualProtect(hit, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), hit, 5);
    logf("music 5.1: the channel volumes' x10 at 0x%08x removed", (uint32_t)(uintptr_t)hit);
}

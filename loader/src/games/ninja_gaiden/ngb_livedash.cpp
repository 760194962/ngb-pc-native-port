// Ninja Gaiden Black and Ninja Gaiden (2004): Ⓐ in the Xbox Live boxes (Black's Ranking, 2004's Master Ninja
// Tournament: the same code) that would open the dashboard ("修复玩家代号", network settings, a new account) cancels the
// box instead, as Ⓑ does. There is no dashboard here: XLaunchNewImage with no title (k_misc.cpp HalReturnToFirmware)
// starts the game afresh, so Ⓐ there threw the player back to the title. The addresses are the build's
// (games/patch_sites.h: PatchSites::live_boxes, ::downloader).
//
// The boxes' input (project/docs/09; r446 probed x2.1's FUN_00302560 while "此玩家代号无法使用" was up): three handlers
// read the port's buttons pressed this frame (0xD219A8 + port * 0x78; 0x110 Ⓐ, 0x220 Ⓑ) and, for Ⓐ, play sound 5, call
// FUN_0031F930 and launch the dashboard with a reason (6 network settings, 7 new account, 8 account recovery). Each
// such Ⓐ block starts with push 0x40 / push 5 / call (the sound): that becomes a jmp to the same box's Ⓑ code (sound 3,
// close), or, for the box with Ⓐ only (FUN_00302560 case 4), to the close the other cases share. Stack and registers
// at each jump are those the target expects (no push between them; 0x302409 pops esi first and its je sees ZF = 0
// from the Ⓐ test, so it falls into the Ⓑ code).
#include "build_profile.h"
#include "code_patch.h"
#include "games/games.h"

#include "common.h"

#include <cstdint>
#include <cstring>

namespace {

const uint8_t kExpect[5] = {0x6A, 0x40, 0x6A, 0x05, 0xE8}; // push 0x40; push 5; call (the sound)

void install_jumps(const LiveBoxJump *jumps)
{
    for (int i = 0; i < kLiveBoxJumps; i++)
        if (!codepatch::is(jumps[i].from, kExpect, sizeof kExpect)) {
            logf("live boxes: code at 0x%08x is not as expected; Ⓐ keeps opening the dashboard", jumps[i].from);
            return;
        }
    for (int i = 0; i < kLiveBoxJumps; i++) codepatch::branch(jumps[i].from, 0xE9, jumps[i].to);
    logf("live boxes: Ⓐ on the dashboard choices of the Xbox Live boxes cancels them (%d sites)", kLiveBoxJumps);
}

// Ninja Gaiden 2004's downloader.xbe (the disc's and the title update's: the same code here, r761): its three ways
// to the dashboard (FUN_00014ED7, XLaunchNewImage with a reason) go back instead, as Ⓑ does elsewhere in it.
//   0x1743A: an error box's Ⓐ: "je 0x17448" (the three errors that go back to the previous page) becomes a jmp, so
//            every error goes back there instead of to the dashboard's network settings or account pages;
//   0x17481: its Ⓑ for errors 0x0D / 0x12 / 0x2F (push [esi+4]; call FUN_00014ED7 after two pushed arguments):
//            add esp,8 and the other errors' way back (0x174A1);
//   0x189A0: the sign-in list's "New Account" (push ebp, ebp, 7; call FUN_00014ED7): nothing happens (jmp 0x18A9A).
struct Patch {
    uint32_t at;
    uint8_t expect[9], with[9];
    uint32_t len;
};
const Patch kDownloader[] = {
    {0x0001743A, {0x74, 0x0C}, {0xEB, 0x0C}, 2},
    {0x00017481, {0xFF, 0x76, 0x04, 0xE8, 0x4E, 0xDA, 0xFF, 0xFF}, {0x83, 0xC4, 0x08, 0xE9, 0x18, 0x00, 0x00, 0x00}, 8},
    {0x000189A0, {0x55, 0x55, 0x6A, 0x07, 0xE8, 0x2E, 0xC5, 0xFF, 0xFF}, {0xE9, 0xF5, 0x00, 0x00, 0x00, 0x90, 0x90, 0x90, 0x90}, 9},
};

void install_downloader_patches()
{
    for (const Patch &p : kDownloader)
        if (!codepatch::is(p.at, p.expect, p.len)) {
            logf("live boxes: the downloader's code at 0x%08x is not as expected; its dashboard choices stay", p.at);
            return;
        }
    for (const Patch &p : kDownloader) codepatch::put(p.at, p.with, p.len);
    logf("live boxes: the downloader's dashboard choices go back instead (%zu sites)", sizeof kDownloader / sizeof kDownloader[0]);
}

} // namespace

void install_live_boxes(const PatchSites &s)
{
    if (s.live_boxes) install_jumps(s.live_boxes);
    if (s.downloader) install_downloader_patches();
}

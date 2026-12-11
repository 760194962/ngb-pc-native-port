// Per-build facts the loader needs before it can run an XBE: which build it is (SHA-256 of default.xbe), how many
// fs:[KPCR] accesses the fs patcher should find, where the CRT initializer tables are (their entries are library
// code that must run natively), which XBE sections hold the libraries replaced by HLE, and which game and program it is
// (what the port does for it: game_features.h). Everything else (section layout, kernel imports, entry point) is read from the XBE itself.
//
// Builds: BLACK NTSC-U (the original black-pc target) and NINJA GAIDEN BLACK "Hurricane" vb-zh-x2.1 (this fork).
#pragma once

#include <cstdint>
#include <cstddef>

#include "games/patch_sites.h"

struct InitTableRange {
    uint32_t begin, end; // [begin, end) of function pointers in .data; 0 / -1 entries are skipped by the CRT
};

// The engine's load meter (game_load.cpp): where it keeps its frame's start, the GPU's share and the CPU percentage,
// and the GPU timer callback it pushes.
struct LoadMeter {
    uint32_t frame_start, gpu_cycles, cpu_load, gpu_callback;
};
// Ninja Gaiden Black (every build of x2.1's code): docs/04 §3.17.
inline constexpr LoadMeter kLoadMeterNgb = {0x00D21680, 0x00D21690, 0x00D21698, 0x0030E060};
// Ninja Gaiden 2004 1.06.04: the same engine; the four are where code paired with x2.1's refers to them (tools/x21_map.py,
// unanimous: 4/4, 2/2, 3/3 votes; the callback is the function paired with 0x30E060, an rdtsc site of the profile).
inline constexpr LoadMeter kLoadMeterNg04Tu = {0x00DFB2A0, 0x00DFB2B0, 0x00DFB2B8, 0x002FFAC0};

// Wider than 16:9 (d3d/draw.cpp squeeze_169): the draws the game makes from these places keep the 16:9 shape. The
// return addresses of the movie player's full-screen blit (a call of DrawVerticesUP) and of the underwater ripples'
// draw, and the menus' 2D routine.
struct Wide2D {
    uint32_t movie_ret, ripples_ret, menu_lo, menu_hi;
};
// Ninja Gaiden Black: FUN_0031DA50 + 0x13C, FUN_0013A050's 0x13A8E6, FUN_00222730 (r346, r503, r375).
inline constexpr Wide2D kWide2DNgb = {0x0031DB8C, 0x0013A8E6, 0x00222730, 0x0022281A};
// Ninja Gaiden 2004 1.06.04: the same routines (x21_map: 0x31DA50 -> 0x30EFB0, 0x13A050 -> 0x137290, 0x222730 ->
// 0x212410), each return address after the same call of DrawVerticesUP (0x3B0540), checked in the disassembly.
inline constexpr Wide2D kWide2DNg04Tu = {0x0030F0EC, 0x00137B26, 0x00212410, 0x002124FA};

// The game a build belongs to
enum class Game : uint8_t {
    Black,            // BLACK (Criterion / EA, 2006; 黑煞), the game black-pc -- this loader's origin -- was written for
    NinjaGaidenBlack, // Ninja Gaiden Black (忍者龙剑传 黑之章) and the builds patched from it
    NinjaGaiden2004,  // Ninja Gaiden (2004)
    XboxDashboard,    // the console's Xbox Live dashboard
};
// Which of its game's programs a build is: the game itself or a program it launches
enum class Program : uint8_t {
    Main,       // the game itself (default.xbe)
    Arcade,     // Ninja Gaiden Black's arcade Ninja Gaiden (NinjaTomoe, NinjaTrilogy)
    Snes,       // the SNES trilogy (Ninja Gaiden Black Hurricane's NinjaFCJ / NinjaFCU; Ninja Gaiden 2004's Tomoe / Trilogy)
    Downloader, // Ninja Gaiden 2004's Xbox Live content downloader
    Updater,    // Ninja Gaiden 2004's Xbox Live title updater
    Dashboard,  // the Xbox Live dashboard
};

struct BuildProfile {
    const char *name;          // shown in the log and in the "wrong build" message (the programs it runs: shared/known_xbes.inc)
    uint32_t title_id;
    int fs_patch_count;        // expected fs:[0x04/0x20/0x24/0x28/0x58] rewrites (xthread.cpp)
    Game game;
    Program program;
    InitTableRange init_tables[3]; // _rtinit, _cinit C and C++ tables (XAPI 5849 layout); unused = {0, 0}
    const char *hooked_sections[8]; // library sections whose every function is HLE or stop-on-first-call; nullptr-terminated
    uint32_t xdevice_type_gamepad; // XAPI's g_DeviceType_Gamepad descriptor (XbSymbolDatabase), the XDEVICE_TYPE_GAMEPAD value
    uint32_t switch_to_fiber;      // XAPI SwitchToFiber, replaced so Windows knows the fiber stacks (fiber.cpp); 0 = no fibers
    uint32_t fiber_tls_index;      // the dword holding XAPI's fiber TLS index (read by SwitchToFiber's first instruction)
    const uint32_t *rdtsc_sites;   // rdtsc instructions in game / XAPI code, trapped to a 733.33 MHz counter (hooks.cpp)
    int rdtsc_site_count;
    uint32_t rdtsc_qpc_site;       // the one inside XAPI's QueryPerformanceCounter: full rate; the engine's timer sites get --tsc-divisor
    const char *tables;            // its HLE tables' name (loader/src/aux, tools/gen_aux_tables.py); nullptr: the main tables
                                   // (BLACK, Ninja Gaiden Black). Builds of the same code share one (NG2004's SNES: NinjaFCJ / FCU)
    const wchar_t *window_title = nullptr; // Ninja Gaiden Black builds: the game window's title (nullptr: BLACK)
    bool chinese = false;                  // its menus have Chinese text (x2.1's language switch, [0xDB9890] = 0)
    const LoadMeter *load_meter = nullptr; // the engine's load meter (game_load.cpp); nullptr: none
    uint32_t aspect_const = 0;             // the game's 16/9 float (ngb_aspect.cpp: other widescreen shapes); 0: 16:9 only
    const Wide2D *wide2d = nullptr;        // its 2D that keeps the 16:9 shape when wider (draw.cpp); nullptr: none known
    // The addresses of the game patches that work at addresses (games/patch_sites.h: the EXIT GAME row, the Live boxes),
    // one set per build of the code; nullptr: none of them (game_features.cpp)
    const PatchSites *patch_sites = nullptr;
};

// BLACK (Criterion, NTSC-U): numbers from black-pc NOTES.md.
inline const BuildProfile kProfileBlack = {
    "BLACK NTSC-U",
    0x45410083,
    34,
    Game::Black, Program::Main,
    {{0x2964F0, 0x296B6C}, {0x296B70, 0x296B84}, {0, 0}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0027CF4C,
    0,
    0,
    nullptr,
    0,
    0,
};

// NINJA GAIDEN BLACK vb-zh-x2.1 (title 5443000D, XDK 5849): numbers from docs/02_静态分析.md of the port project.
//  - 41 fs sites (capstone census, tools/xbe_fs_scan.py);
//  - initializer tables read from XAPI's _rtinit (0x32CC3E) and _cinit (0x32CBE6): _rtinit 0x4162C0-0x4162CC,
//    C++ 0x4162D0-0x41634C, C 0x416350-0x416368;
//  - D3D, DSOUND and XPP are the library sections replaced; D3DX / XGRPH (CPU-only helpers), XONLINE / XNET
//    (networking; their kernel calls are stubbed) and the rest run natively.
// rdtsc sites (capstone scan of the executable sections for 0F 31): the engine's frame timer (FUN_0030E140 and
// neighbours, scaled by 0.113 from Xbox TSC ticks) and XAPI's QueryPerformanceCounter (0x376E40). The engine
// turns the character shadow and effect detail down when the measured frame time is high, and a host TSC runs
// 4x faster than the Xbox's 733 MHz (docs/04 §3.9). The D3D (0x3CF970) and DSOUND (0x39374F) copies sit in
// HLE-replaced sections and are left alone.
inline const uint32_t kNgbRdtscSites[] = {0x0030CA3F, 0x0030CAA1, 0x0030E060, 0x0030E284, 0x0030E58E, 0x00376E44};

// Ninja Gaiden Black and the builds patched from it: everything but the name, the hash, the fs site count (a patch's
// added HANZI section is code too), the window title and whether it has Chinese is the US release's.
constexpr BuildProfile ngb_family(const char *name, int fs_patch_count, const wchar_t *title, bool chinese)
{
    return {name, 0x5443000D, fs_patch_count, Game::NinjaGaidenBlack, Program::Main,
            {{0x4162C0, 0x4162CC}, {0x4162D0, 0x41634C}, {0x416350, 0x416368}},
            {"D3D", "DSOUND", "XPP", nullptr},
            0x003D9694, 0x0032A293, 0x0045E84C, kNgbRdtscSites, 6, 0x00376E44, nullptr, title, chinese, &kLoadMeterNgb,
            0x00414AF8, &kWide2DNgb, &kPatchSitesNgbUs};
}

// The user's Hurricane edition, Chinese / English: the port's own target. "Ninja Gaiden Black·Hurricane[中英文版]" (the
// user's name, 2026-10-22: no "X21" in the names).
inline const BuildProfile kProfileNgbHurricaneX21 = ngb_family(
    "NINJA GAIDEN BLACK Hurricane vb-zh-x2.1", 41,
    L"Ninja Gaiden Black\u00B7Hurricane[\u4E2D\u82F1\u6587\u7248]", true);

// NINJA GAIDEN BLACK NTSC-U, the original retail release (title 5443000D, version 5, XBE 2005-08-31), which every
// build here is patched from: the same 16 sections at the same addresses, the library sections (D3D, DSOUND, XPP,
// XGRPH, D3DX, XONLINE, XNET, DOLBY) byte for byte identical. x2.1's .text differs from it in 360 bytes at 65 places,
// the Japanese x2.1's in 341 at 61, the basic x2's in 153 at 31; none of them at an address the port uses (scratchpad
// xbe_hits.py, 2026-10-31). So x2.1's tables and patches hold for all four. Only English on its menus.
inline const BuildProfile kProfileNgbUs = ngb_family(
    "NINJA GAIDEN BLACK NTSC-U", 41,
    L"Ninja Gaiden Black", false);

// The same US release as Redump / extract-xiso dumps have it: byte for byte the above but for the certificate (title
// name "NINJA GAIDEN Black", region NA, media 0x202 instead of all regions and all media; 20 bytes at 0x192-0x224).
// The user's E:\games\pc\美版XISO, 2026-10-31.
inline const BuildProfile kProfileNgbUsRetail = ngb_family(
    "NINJA GAIDEN BLACK NTSC-U (retail certificate)", 41,
    L"Ninja Gaiden Black", false);

// The Japan / Korea release (Redump "Ninja Gaiden Black (Japan, Korea) (En,Ja)", the user's, 2026-12-09): the US build signed
// again for region 2 (certificate version 4): its code, sections and addresses byte for byte the US release's, as are
// its two arcade programs' and all its game files. Menus in English; Japanese with the console's language.
inline const BuildProfile kProfileNgbJapanKorea = ngb_family("NINJA GAIDEN BLACK NTSC-J (Japan, Korea)", 41, L"Ninja Gaiden Black", false);

// The European release (Redump "Ninja Gaiden Black (Europe) (En,Fr,De,Es,It)", the user's; project/docs/13): the same source
// compiled again on 2005-09-02 with five languages, its functions in the same order but every address moved (.text grew
// 0x26C0 bytes, the libraries are x2.1's moved by that, .data by 0x1B720 and more inside). Its HLE tables are x2.1's
// carried over by matching code (tools/gen_aux_tables.py "EU": all 145 entries); the addresses below likewise
// (tools/map_profile.py: each paired with x2.1's and checked against the bytes: the rdtsc sites are 0F 31, the init
// tables hold the paired functions, the 16/9 float and the gamepad descriptor the same bytes; the menu routine's end is
// its start + 0xEA, the same 234 bytes in both). The EXIT GAME row and the Live boxes: kPatchSitesNgbEu (games/patch_sites.h).
inline const uint32_t kNgbEuRdtscSites[] = {0x0030F08F, 0x0030F0F1, 0x003106B0, 0x003108D4, 0x00310BDE, 0x00379504};
inline constexpr LoadMeter kLoadMeterNgbEu = {0x00D4CC80, 0x00D4CC90, 0x00D4CC98, 0x003106B0};
inline constexpr Wide2D kWide2DNgbEu = {0x003201FC, 0x0013A846, 0x002242A0, 0x0022438A};
inline const BuildProfile kProfileNgbEurope = {
    "NINJA GAIDEN BLACK PAL (Europe)", 0x5443000D, 41, Game::NinjaGaidenBlack, Program::Main,
    {{0x4319E0, 0x4319EC}, {0x4319F0, 0x431A6C}, {0x431A70, 0x431A88}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003DBD54, 0x0032C963, 0x00489A6C, kNgbEuRdtscSites, 6, 0x00379504, "EU", L"Ninja Gaiden Black", false, &kLoadMeterNgbEu,
    0x004301C8, &kWide2DNgbEu, &kPatchSitesNgbEu,
};

// The user's Hurricane edition, Japanese / English (vb-jp-x2.1): x2.1's gameplay changes without the translation.
inline const BuildProfile kProfileNgbHurricaneJp = ngb_family(
    "NINJA GAIDEN BLACK Hurricane vb-jp-x2.1", 41,
    L"Ninja Gaiden Black\u00B7Hurricane[\u65E5\u82F1\u7248]", false);

// The user's basic edition, Chinese / English (va-zh-x2): the original game translated, with the camera fix and the
// bow's crosshair; no SFC trilogy.
inline const BuildProfile kProfileNgbBasicX2 = ngb_family(
    "NINJA GAIDEN BLACK va-zh-x2 (basic)", 41,
    L"Ninja Gaiden Black[\u4E2D\u82F1\u6587\u7248]", true);

// The programs Ninja Gaiden Black x2.1 launches (docs/06 of the port project): the arcade Ninja Gaiden of the original release
// (NinjaTomoe.xbe Japanese, NinjaTrilogy.xbe US; XDK 5849) and the SNES trilogy added by x2.1 (NinjaFCJ.xbe Japanese,
// NinjaFCU.xbe US; XDK 5659). Plain (non-LTCG) D3D8 / DSOUND: the HLE tables come from XbSymbolDatabase names
// (tools/gen_aux_tables.py). Initializer tables read from each XAPI's _rtinit / _cinit; rdtsc only in QueryPerformanceCounter.
inline const uint32_t kTomoeQpc[] = {0x0006CD14};
inline const BuildProfile kProfileNinjaTomoe = {
    "NINJA GAIDEN BLACK x2.1: NinjaTomoe.xbe (arcade Ninja Gaiden, Japanese)",
    0x5443000D, 31, Game::NinjaGaidenBlack, Program::Arcade,
    {{0x90440, 0x9044C}, {0x90450, 0x90468}, {0x9046C, 0x9047C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0008798C, 0, 0, kTomoeQpc, 1, 0x0006CD14, "NinjaTomoe",
};
inline const BuildProfile kProfileNinjaTrilogy = {
    "NINJA GAIDEN BLACK x2.1: NinjaTrilogy.xbe (arcade Ninja Gaiden, US)",
    0x5443000D, 31, Game::NinjaGaidenBlack, Program::Arcade,
    {{0x90440, 0x9044C}, {0x90450, 0x90468}, {0x9046C, 0x9047C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0008798C, 0, 0, kTomoeQpc, 1, 0x0006CD14, "NinjaTrilogy",
};

// The US release's two arcade programs with the retail certificate (4 bytes at 0x220-0x224, as default.xbe above).
inline const BuildProfile kProfileNinjaTomoeRetail = {
    "NINJA GAIDEN BLACK NTSC-U: NinjaTomoe.xbe (arcade Ninja Gaiden, Japanese; retail certificate)",
    0x5443000D, 31, Game::NinjaGaidenBlack, Program::Arcade,
    {{0x90440, 0x9044C}, {0x90450, 0x90468}, {0x9046C, 0x9047C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0008798C, 0, 0, kTomoeQpc, 1, 0x0006CD14, "NinjaTomoe",
};
inline const BuildProfile kProfileNinjaTrilogyRetail = {
    "NINJA GAIDEN BLACK NTSC-U: NinjaTrilogy.xbe (arcade Ninja Gaiden, US; retail certificate)",
    0x5443000D, 31, Game::NinjaGaidenBlack, Program::Arcade,
    {{0x90440, 0x9044C}, {0x90450, 0x90468}, {0x9046C, 0x9047C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0008798C, 0, 0, kTomoeQpc, 1, 0x0006CD14, "NinjaTrilogy",
};

inline const uint32_t kFcjQpc[] = {0x0033B5D4};
inline const BuildProfile kProfileNinjaFCJ = {
    "NINJA GAIDEN BLACK x2.1: NinjaFCJ.xbe (SNES trilogy, Japanese)",
    0x5443000D, -1, Game::NinjaGaidenBlack, Program::Snes,
    {{0x35C3C0, 0x35C3CC}, {0x35C3D0, 0x35C3E8}, {0x35C3EC, 0x35C3FC}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003547AC, 0, 0, kFcjQpc, 1, 0x0033B5D4, "NinjaFCJ",
};
inline const uint32_t kFcuQpc[] = {0x001D5E94};
inline const BuildProfile kProfileNinjaFCU = {
    "NINJA GAIDEN BLACK x2.1: NinjaFCU.xbe (SNES trilogy, US)",
    0x5443000D, -1, Game::NinjaGaidenBlack, Program::Snes,
    {{0x1F6C00, 0x1F6C0C}, {0x1F6C10, 0x1F6C28}, {0x1F6C2C, 0x1F6C3C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x001EF06C, 0, 0, kFcuQpc, 1, 0x001D5E94, "NinjaFCU",
};

// NINJA GAIDEN (2004, title 54430003): the title update 1.06.04 (Xbox Live, 2004-09-17; TDATA/54430003/$u/default.xbe),
// the main program the Hurricane Packs need. XDK 5659 (Black is 5849): every address differs, so it runs on tables
// generated like the bundled programs' (tools/gen_aux_tables.py, "NG04TU"; work/functions_NG04TU.csv from xboxrecomp
// + XbSymbolDatabase, 2026-10-31). Initializer tables from _rtinit 0x31E16D / _cinit 0x31E115; SwitchToFiber 0x31AF77
// reads the TLS index at 0x43EF3C; rdtsc in the engine's timer functions (FUN_002FE4D0, 2FFAC0, 2FFBA0, 2FFFC0) and in
// QueryPerformanceCounter 0x361470 (work/ng04/profile_probe.py). None of Black's game patches apply (aux).
inline const uint32_t kNg04TuRdtscSites[] = {0x002FE53F, 0x002FE5A1, 0x002FFAC0, 0x002FFCDA, 0x002FFFCE, 0x00361474};
inline const BuildProfile kProfileNg04Tu = {
    "NINJA GAIDEN (2004) title update 1.06.04",
    0x54430003, 42, Game::NinjaGaiden2004, Program::Main,
    {{0x3F6C00, 0x3F6C0C}, {0x3F6C10, 0x3F6C5C}, {0x3F6C60, 0x3F6C78}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003C0234, 0x0031AF77, 0x0043EF3C, kNg04TuRdtscSites, 6, 0x00361474, "NG04TU", L"Ninja Gaiden", false, &kLoadMeterNg04Tu,
    0x003F5284, // 16/9, 4/3 at 0x3F5280 (paired with x2.1's 0x414AF8 / 0x414AF4, 3/3 votes each; values checked)
    &kWide2DNg04Tu, &kPatchSitesNg04Tu,
};

// Ninja Gaiden 2004's disc program 1.02.04 (2004-02-20; XDK 5659): what runs when the title update is not installed
// (main.cpp; the user, 2026-10-31). The same way as the update: tables from x2.1's by code matching ("NG04DISC";
// work/functions_NG04DISC.csv), initializer tables from _rtinit 0x30A201 / _cinit 0x30A1A9, SwitchToFiber 0x30700B
// (TLS index 0x422A7C), rdtsc in FUN_002EA520 / 2EBB60 / 2EBC40 / 2EC060 and QueryPerformanceCounter 0x34D550.
// Load meter 0xDDD1A0 / B0 / B8 (4/4, 2/2, 3/3 votes), GPU callback 0x2EBB60 (paired with 0x30E060); 16/9 at 0x3DE74C
// (3/3, value checked); the movie blit returns to 0x2FB15C (the only push 6 / call DrawVerticesUP 0x39C980 / push 0;
// xor eax, eax), the ripples' draw to 0x129A26 (FUN_00129190 + 0x896 as in x2.1), the menus' 2D FUN_002007A0.
inline const uint32_t kNg04DiscRdtscSites[] = {0x002EA58F, 0x002EA5F1, 0x002EBB60, 0x002EBD7A, 0x002EC06E, 0x0034D554};
inline constexpr LoadMeter kLoadMeterNg04Disc = {0x00DDD1A0, 0x00DDD1B0, 0x00DDD1B8, 0x002EBB60};
inline constexpr Wide2D kWide2DNg04Disc = {0x002FB15C, 0x00129A26, 0x002007A0, 0x0020088A};
inline const BuildProfile kProfileNg04Disc = {
    "NINJA GAIDEN (2004) disc 1.02.04",
    0x54430003, 42, Game::NinjaGaiden2004, Program::Main,
    {{0x3E00E0, 0x3E00EC}, {0x3E00F0, 0x3E013C}, {0x3E0140, 0x3E0158}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003AC674, 0x0030700B, 0x00422A7C, kNg04DiscRdtscSites, 6, 0x0034D554, "NG04DISC", L"Ninja Gaiden", false,
    &kLoadMeterNg04Disc, 0x003DE74C, &kWide2DNg04Disc, &kPatchSitesNg04Disc,
};

// Ninja Gaiden 2004's European disc 1.10.05 (Redump "Ninja Gaiden (Europe, Australia) (En,Ja,Fr,De,Es,It)", the user's,
// 2026-12-09; built 2004-03-28): the game compiled again with six languages, every address moved. Tables from x2.1's by
// code matching as the US disc's ("NG04EU": the same entries found; work/disasm_NG04EU from the route-A disassembler,
// work/functions_NG04EU.csv); the addresses below the US disc's carried over by tools/map_profile.py ng04disc and checked
// (rdtsc sites 0F 31, init tables the paired functions, 16/9 and the gamepad descriptor the same bytes; the menus' 2D
// routine ends at its start + 0xEA, 234 bytes in both; the ripples' draw returns to 0x129AC6, found by its masked bytes,
// after a call of DrawVerticesUP 0x39F060). The EXIT GAME row and the Live boxes: kPatchSitesNg04Eu (games/patch_sites.h).
// No title update is known for it: the US disc's runs only for the US disc (main.cpp).
inline const uint32_t kNg04EuRdtscSites[] = {0x002ECC4F, 0x002ECCB1, 0x002EE1D0, 0x002EE3EA, 0x002EE6DE, 0x0034FC34};
inline constexpr LoadMeter kLoadMeterNg04Eu = {0x00E0AE80, 0x00E0AE90, 0x00E0AE98, 0x002EE1D0};
inline constexpr Wide2D kWide2DNg04Eu = {0x002FD7AC, 0x00129AC6, 0x002023E0, 0x002024CA};
inline const BuildProfile kProfileNg04Europe = {
    "NINJA GAIDEN (2004) PAL disc 1.10.05 (Europe, Australia)",
    0x54430003, 42, Game::NinjaGaiden2004, Program::Main,
    {{0x3FA360, 0x3FA36C}, {0x3FA370, 0x3FA3BC}, {0x3FA3C0, 0x3FA3D8}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003AED54, 0x003096CB, 0x0044FFBC, kNg04EuRdtscSites, 6, 0x0034FC34, "NG04EU", L"Ninja Gaiden", false,
    &kLoadMeterNg04Eu, 0x003F89B4, &kWide2DNg04Eu, &kPatchSitesNg04Eu,
};

// Ninja Gaiden 2004's European disc's title update 1.14.05 (Insignia, 2026-12-10; TDATA\54430003\$u\default.xbe, built
// 2004-09-12 as the US update 1.06.04): run instead of the European disc 1.10.05 (main.cpp). Every section moved against
// the US update's (.text 0x25A0 longer), so its tables come from x2.1's by code matching as the others' ("NG04EUTU": the
// same entries as NG04TU's) and the addresses below are the US update's carried over by tools/map_profile.py ng04tu and
// checked (rdtsc sites 0F 31, init tables the paired functions, 16/9 and the gamepad descriptor the same bytes, the menus'
// 2D routine 234 bytes in both). Its patch sites: kPatchSitesNg04EuTu (games/patch_sites.h, tools/map_patches.py ng04tu).
inline const uint32_t kNg04EuTuRdtscSites[] = {0x00300A5F, 0x00300AC1, 0x00301FE0, 0x003021FA, 0x003024EE, 0x00363A14};
inline constexpr LoadMeter kLoadMeterNg04EuTu = {0x00E22A80, 0x00E22A90, 0x00E22A98, 0x00301FE0};
inline constexpr Wide2D kWide2DNg04EuTu = {0x003115DC, 0x00137B36, 0x002139A0, 0x00213A8A};
inline const BuildProfile kProfileNg04EuTu = {
    "NINJA GAIDEN (2004) PAL title update 1.14.05 (Europe, Australia)",
    0x54430003, 42, Game::NinjaGaiden2004, Program::Main,
    {{0x40F820, 0x40F82C}, {0x40F830, 0x40F87C}, {0x40F880, 0x40F898}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003C27D4, 0x0031D517, 0x004666DC, kNg04EuTuRdtscSites, 6, 0x00363A14, "NG04EUTU", L"Ninja Gaiden", false,
    &kLoadMeterNg04EuTu, 0x0040DE7C, &kWide2DNg04EuTu, &kPatchSitesNg04EuTu,
};

// Ninja Gaiden 2004's Japanese shop demo (Redump "Ninja Gaiden (Japan) (Demo)"; title 54438003, certificate name "... (NINJA GAIDEN Stand",
// 1.00.32, built 2004-01-21, a month before the US disc; no bundled programs): a build of its own. Tables from x2.1's by
// code matching as the discs' ("NG04JPD"), addresses the US disc's carried over by tools/map_profile.py ng04disc and
// checked (rdtsc sites 0F 31: 0x2C79FA by hand, the same instruction after the same table read as the disc's 0x2EBD7A;
// the C++ initializer table holds the disc's entries in another order). Its menus are not the disc's: no EXIT GAME row,
// no Live boxes (no patch sites). fs patches 40: two fs:[0x20] reads fewer than the disc (capstone count over the function
// list: 20 against 22).
inline const uint32_t kNg04JpdRdtscSites[] = {0x002C622F, 0x002C6291, 0x002C7800, 0x002C79FA, 0x002C7CDE, 0x00325C24};
inline constexpr LoadMeter kLoadMeterNg04Jpd = {0x00DC8B40, 0x00DC8B50, 0x00DC8B58, 0x002C7800};
inline constexpr Wide2D kWide2DNg04Jpd = {0x002D434C, 0x00120786, 0x001EE610, 0x001EE6FA};
inline const BuildProfile kProfileNg04JpDemo = {
    "NINJA GAIDEN (2004) Japanese shop demo 1.00.32",
    0x54438003, 40, Game::NinjaGaiden2004, Program::Main,
    {{0x3B4640, 0x3B464C}, {0x3B4650, 0x3B469C}, {0x3B46A0, 0x3B46B8}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x00383014, 0x002DFD6B, 0x003F855C, kNg04JpdRdtscSites, 6, 0x00325C24, "NG04JPD", L"Ninja Gaiden", false,
    &kLoadMeterNg04Jpd, 0x003B2E7C, &kWide2DNg04Jpd, nullptr,
};

// Ninja Gaiden 2004's European disc's SNES trilogy programs (Japanese, US): builds of their own (2004-03-09), the two the
// same code but for 1801 bytes, with the same tables at the same addresses (tools/gen_aux_tables.py "NG04EUTomoe", by
// name: as many entries as x2.1's NinjaFCJ, each at its address + 0x80). Initializer tables and the gamepad descriptor at
// FCJ's + 0x80 (the same entries, the same 16 bytes), QueryPerformanceCounter's rdtsc at 0x33B674 (XbSymbolDatabase:
// QueryPerformanceCounter 0x33B670; 0F 31 there).
inline const uint32_t kNg04EuSnesQpc[] = {0x0033B674};
inline const BuildProfile kProfileNg04EuTomoe = {
    "NINJA GAIDEN (2004) PAL disc: NinjaTomoe.xbe (SNES trilogy, Japanese)",
    0x54430003, -1, Game::NinjaGaiden2004, Program::Snes,
    {{0x35C440, 0x35C44C}, {0x35C450, 0x35C468}, {0x35C46C, 0x35C47C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0035482C, 0, 0, kNg04EuSnesQpc, 1, 0x0033B674, "NG04EUTomoe", L"Ninja Gaiden",
};
inline const BuildProfile kProfileNg04EuTrilogy = {
    "NINJA GAIDEN (2004) PAL disc: NinjaTrilogy.xbe (SNES trilogy, US)",
    0x54430003, -1, Game::NinjaGaiden2004, Program::Snes,
    {{0x35C440, 0x35C44C}, {0x35C450, 0x35C468}, {0x35C46C, 0x35C47C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0035482C, 0, 0, kNg04EuSnesQpc, 1, 0x0033B674, "NG04EUTomoe", L"Ninja Gaiden",
};

// Ninja Gaiden 2004's own SNES trilogy programs: x2.1's NinjaFCJ / NinjaFCU are these with the title id changed and one
// byte patched (0x3305C8 / 0x1CAE88: jl -> jmp, not in any hooked function), so they run on those programs' tables.
inline const BuildProfile kProfileNg04Tomoe = {
    "NINJA GAIDEN (2004): NinjaTomoe.xbe (SNES trilogy, Japanese)",
    0x54430003, -1, Game::NinjaGaiden2004, Program::Snes,
    {{0x35C3C0, 0x35C3CC}, {0x35C3D0, 0x35C3E8}, {0x35C3EC, 0x35C3FC}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x003547AC, 0, 0, kFcjQpc, 1, 0x0033B5D4, "NinjaFCJ", L"Ninja Gaiden",
};
inline const BuildProfile kProfileNg04Trilogy = {
    "NINJA GAIDEN (2004): NinjaTrilogy.xbe (SNES trilogy, US)",
    0x54430003, -1, Game::NinjaGaiden2004, Program::Snes,
    {{0x1F6C00, 0x1F6C0C}, {0x1F6C10, 0x1F6C28}, {0x1F6C2C, 0x1F6C3C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x001EF06C, 0, 0, kFcuQpc, 1, 0x001D5E94, "NinjaFCU", L"Ninja Gaiden",
};

// NINJA GAIDEN (2004)'s downloader.xbe (disc 1.02.04): the XDK's Xbox Live content downloader (library DOWNLDR, XDK
// 5659, plain D3D8 / DSOUND), which the Xbox Live "NEW NOTICE!" starts (r750) and which goes back to the game when done.
// _rtinit 0x1DA0C / _cinit 0x1D9B4 (XbSymbolDatabase), no fibers; every rdtsc of .text is trapped (XONLINE's timing),
// QueryPerformanceCounter's at full rate (work/ng04/profile_probe.py, 2026-10-31).
inline const uint32_t kNg04DlRdtsc[] = {0x14FC0, 0x15004, 0x15033, 0x15067, 0x150AC, 0x150DC, 0x15700, 0x1577A,
                                        0x16DB7, 0x16DCB, 0x1711A, 0x17159, 0x172BF, 0x27A36, 0x27D81, 0x27E2B,
                                        0x27FC9, 0x2800A, 0x28163, 0x281EC, 0x3FBF1};
inline const BuildProfile kProfileNg04Downloader = {
    "NINJA GAIDEN (2004): downloader.xbe (Xbox Live content downloader)",
    0x54430003, -1, Game::NinjaGaiden2004, Program::Downloader,
    {{0xB6440, 0xB644C}, {0xB6450, 0xB6468}, {0xB646C, 0xB647C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x000AEB14, 0, 0, kNg04DlRdtsc, sizeof kNg04DlRdtsc / sizeof kNg04DlRdtsc[0], 0x0003FBF1, "NG04DL", L"Ninja Gaiden",
    false, nullptr, 0, nullptr, &kPatchSitesNg04Downloader,
};
// The title update's downloader.xbe (1.06.04, TDATA\54430003\$u): the disc's with one byte of .text changed (0x1D895
// jmp -> jge) and a new certificate; everything above holds. It is the one that runs once the update is installed.
inline const BuildProfile kProfileNg04DownloaderTu = {
    "NINJA GAIDEN (2004) title update (US 1.06.04, European 1.14.05): downloader.xbe (Xbox Live content downloader)",
    0x54430003, -1, Game::NinjaGaiden2004, Program::Downloader,
    {{0xB6440, 0xB644C}, {0xB6450, 0xB6468}, {0xB646C, 0xB647C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x000AEB14, 0, 0, kNg04DlRdtsc, sizeof kNg04DlRdtsc / sizeof kNg04DlRdtsc[0], 0x0003FBF1, "NG04DL", L"Ninja Gaiden",
    false, nullptr, 0, nullptr, &kPatchSitesNg04Downloader,
};

// NINJA GAIDEN (2004)'s update.xbe (disc 1.02.04): the XDK's online updater ("Online Updater Application", library
// UPDATE, XDK 5659, plain D3D8 / DSOUND), which the game starts when Xbox Live asks for the title update (the Master
// Ninja Tournament without the Hurricane Packs' update installed). _rtinit 0x1AC49 / _cinit 0x1ABF1, no fibers; the one
// rdtsc of .text is QueryPerformanceCounter's (work/ng04/profile_probe.py, 2026-11-01).
inline const uint32_t kNg04UpQpc[] = {0x17F5A};
inline const BuildProfile kProfileNg04Updater = {
    "NINJA GAIDEN (2004): update.xbe (Xbox Live title updater)",
    0x54430003, -1, Game::NinjaGaiden2004, Program::Updater,
    {{0x93CE0, 0x93CEC}, {0x93CF0, 0x93D30}, {0x93D34, 0x93D4C}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x0008C5B4, 0, 0, kNg04UpQpc, 1, 0x00017F5A, "NG04UP", L"Ninja Gaiden",
};

// The Xbox Live part of the console's dashboard (C:\xodash\xonlinedash.xbe, XODASH 5971 on XDK 5849 libraries, title
// FFFE0000): Xbox Live account creation (Insignia: the gamertag). The player's own file, from their xemu hard disk image;
// never shipped. Plain D3D8 as the 2004 updater's (tables: tools/gen_aux_tables.py "XOD"). _rtinit 0x8159D / _cinit
// 0x81545, no fibers, QueryPerformanceCounter's rdtsc 0x7BA16 (work/ng04/profile_probe.py, 2026-11-04).
inline const uint32_t kXodQpc[] = {0x7BA16};
inline const BuildProfile kProfileXod = {
    "Xbox Dashboard 5971: xonlinedash.xbe (Xbox Live)",
    0xFFFE0000, 43, Game::XboxDashboard, Program::Dashboard,
    {{0x14CF60, 0x14CF6C}, {0x14CF70, 0x14CFE0}, {0x14CFE4, 0x14CFFC}},
    {"D3D", "DSOUND", "XPP", nullptr},
    0x001439FC, 0, 0, kXodQpc, 1, 0x0007BA16, "XOD", L"Xbox Live",
};

// Every program the port knows, by SHA-256, and the profile that runs it: shared/known_xbes.inc, the list the launcher
// reads too (builds that differ only outside the code, as Redump's signed files, share a profile there)
enum class KnownNeed { Main, Bundled, Other, TitleUpdate }; // known_xbes.inc's need column
inline const struct {
    const char *sha256;
    const BuildProfile *profile;
    KnownNeed need;
} kKnownXbes[] = {
#define X(sha256, file, editions, need, profile) {sha256, &profile, KnownNeed::need},
#include "known_xbes.inc"
#undef X
};

// Whether this SHA-256 is a known title update (a program the console runs from TDATA\<title>\$u instead of the disc's)
inline bool known_title_update(const char *sha256_hex)
{
    auto same = [](const char *a, const char *b) {
        while (*a && *b && *a == *b) a++, b++;
        return !*a && !*b;
    };
    for (const auto &k : kKnownXbes)
        if (same(k.sha256, sha256_hex)) return k.need == KnownNeed::TitleUpdate;
    return false;
}

// The profile of the program whose SHA-256 (lower-case hex) this is, or nullptr for an unknown build.
inline const BuildProfile *build_profile_for(const char *sha256_hex)
{
    auto same = [](const char *a, const char *b) {
        while (*a && *b && *a == *b) a++, b++;
        return !*a && !*b;
    };
    for (const auto &k : kKnownXbes)
        if (same(k.sha256, sha256_hex)) return k.profile;
    return nullptr;
}

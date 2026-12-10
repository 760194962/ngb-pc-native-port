// The game patches that work at addresses (not found by their bytes): one set of addresses per build of the code, which
// BuildProfile::patch_sites points at (nullptr: none of them). Each patch checks the instructions at its addresses
// before it changes anything and leaves the game as it is if they differ. A new build's set is carried over from a known
// build's by tools/map_patches.py (matched code, checked bytes), which reads the sets here by the structs' field order:
// keep them in this form (one value a line in that order, the field's name after it).
#pragma once

#include <cstdint>

// Ninja Gaiden Black's main menu: a ninth row, EXIT GAME (games/ngb/ngb_exitmenu.cpp; the x2.1 names)
struct NgbExitMenuSites {
    uint32_t layout_row;     // FUN_0017A400, a row laid out (6 bytes: mov edx,[esp+8]; push ebx; push ebp)
    uint32_t row_text_call;  // its call of the text lookup (call text)
    uint32_t text;           // FUN_001E6AE0, the text lookup (6 bytes: push ebx; mov bl,[esp+8]; push edi)
    uint32_t enter_calls[2]; // the calls of enter, which writes the rows
    uint32_t enter;          // FUN_0017A9C0
    uint32_t leave_call;     // the call of leave, which writes them too
    uint32_t leave;          // FUN_0017B570
    uint32_t select_call;    // the menu's select (call select)
    uint32_t select;         // FUN_0017B010
    uint32_t input;          // FUN_0017B3E0, the menu's input (stdcall, the port; ebx = the object)
    uint8_t input_entry[12]; // its first instructions, which the hook moves (whole ones, 5 bytes or more, none relative)
    uint32_t input_entry_len;
    uint32_t spacing_load;   // mov di,[esi*2+spacing] (8 bytes)
    uint32_t spacing;        // the row spacing by the number of rows (u16)
    uint32_t draw_call;      // the menu's frame (call draw)
    uint32_t draw;           // FUN_0017AE80
    uint32_t menu;           // the list object (its descriptor at +0x40)
    uint32_t pads;           // the pad records (0x78 a port; +8 pressed this frame)
    uint32_t sound;          // FUN_001E3400 (id, 0x40)
    uint32_t box;            // FUN_0022D920, the green box
    uint32_t text_on;        // the box writes its text (u32)
    uint32_t column;         // the text column (u8)
    uint32_t style1, style2; // the text style (u32 each)
    uint32_t language;       // x2.1's language switch (u8; 0 = Chinese); the European release's language (0-5)
    // The rows as pictures of their words: the European release draws row r with sprite row_sprites + language *
    // sprites_per_language + r (0: the rows are text, as in the US code). The sprites' textures (games/ninja_gaiden/xtex.h):
    uint32_t row_sprites, sprites_per_language;
    // ... and the frame's call that draws the selected row's glow, given a width per row for this language (eight: the
    // ninth row's is read past them; 0: none)
    uint32_t row_widths_call;
    uint32_t sprite;         // FUN_0021A960, a sprite's record (eax = its number)
    uint32_t tex_table;      // {texture, palette} per texture number
    uint32_t tex_count;      // the texture table's size
};

// Ninja Gaiden (2004)'s title menu: an EXIT GAME row (games/ng04/ng04_exitmenu.cpp; the title update's names)
struct Ng04ExitMenuSites {
    uint32_t append;      // mov [count], cl after the build loop (6 bytes)
    uint32_t ids_write;   // mov [ecx+ids], al (disp at +2)
    uint32_t select;      // movzx edx, byte ptr [ecx+ids] (7 bytes); +7 the next instruction
    uint32_t ids_read2;   // movzx ecx, byte ptr [eax+ids] (disp at +3)
    uint32_t select_skip; // call menu_draw (the rows' drawing), where a select ends
    uint32_t menu_draw;   // FUN_00171E00
    uint32_t pad_test;    // FUN_00170F80 (8 bytes: xor eax,eax; cmp ecx,0x2000)
    uint32_t text;        // FUN_001D5AC0 (6 bytes: push ebx; mov bl,[esp+8]; push edi)
    uint32_t box;         // FUN_0021C020
    uint32_t sound;       // FUN_001D31F0
    uint32_t sprite;      // FUN_0020A8C0 (eax = sprite id -> its record)
    uint32_t tex_table;   // {texture, palette} per texture number
    uint32_t ids;         // the rows' ids (u8)
    uint32_t p2;          // the rows' sprite numbers (u8)
    uint32_t count;       // the number of rows (u8)
    uint32_t pad;         // the pad records (0x78 a port; +8 pressed this frame)
    uint32_t port;        // the menu's port (u8)
    uint32_t text_on;     // the box writes its text (u32)
    uint32_t tex_count;   // the texture table's size
};

// The Xbox Live boxes' Ⓐ on a dashboard choice (Ninja Gaiden Black's Ranking, 2004's Master Ninja Tournament): six
// blocks starting push 0x40 / push 5 / call (the sound), each made a jump to that box's Ⓑ code
// (games/ninja_gaiden/ngb_livedash.cpp)
struct LiveBoxJump {
    uint32_t from, to;
};
constexpr int kLiveBoxJumps = 6;

struct PatchSites {
    const NgbExitMenuSites *ngb_exit_menu = nullptr;
    const Ng04ExitMenuSites *ng04_exit_menu = nullptr;
    const LiveBoxJump *live_boxes = nullptr; // kLiveBoxJumps of them
    bool downloader = false;                 // 2004's downloader: its three ways to the dashboard (one build of its code)
};

// ---- Ninja Gaiden Black's US code (the US release, its Japan / Korea copy, x2 / x2.1: ngb_family) -------------------
inline const NgbExitMenuSites kNgbExitMenuUs = {
    0x0017A400, // layout_row
    0x0017A4EC, // row_text_call
    0x001E6AE0, // text
    {0x0017AB13, 0x0017AB39}, // enter_calls
    0x0017A9C0, // enter
    0x0017AF71, // leave_call
    0x0017B570, // leave
    0x0017B554, // select_call
    0x0017B010, // select
    0x0017B3E0, // input
    {0x83, 0xBB, 0xB4, 0x00, 0x00, 0x00, 0x02}, // input_entry: cmp dword ptr [ebx+0xB4],2
    7, // input_entry_len
    0x0017A44C, // spacing_load
    0x0045A9BA, // spacing
    0x0017B67D, // draw_call
    0x0017AE80, // draw
    0x00C075C0, // menu
    0x00D219A0, // pads
    0x001E3400, // sound
    0x0022D920, // box
    0x008F9488, // text_on
    0x008F94CE, // column
    0x0043B6C0, // style1
    0x0043B4A0, // style2
    0x00DB9890, // language
    0, // row_sprites
    0, // sprites_per_language
    0, // row_widths_call
    0x0021A960, // sprite
    0x008DBB28, // tex_table
    0x00000516, // tex_count
};
// FUN_002FFAB0: network settings (reason 6), account recovery (8); FUN_003023B0: new account (7) -> pop esi, its Ⓑ;
// FUN_00302560 cases 4 / 5, 6: account recovery, case 7: network settings
inline const LiveBoxJump kLiveBoxesNgbUs[kLiveBoxJumps] = {
    {0x002FFAE5, 0x002FFC04}, {0x002FFB39, 0x002FFB6B}, {0x003023CC, 0x00302409},
    {0x00302668, 0x00302782}, {0x00302698, 0x003026E4}, {0x00302751, 0x00302782},
};
inline const PatchSites kPatchSitesNgbUs = {&kNgbExitMenuUs, nullptr, kLiveBoxesNgbUs};

// ---- Ninja Gaiden Black's European release (compiled anew, every address moved) ----------------------------------
// tools/map_patches.py x21 (2026-12-10): carried over from the US sets by matched code and checked as the patches check
// them. The text lookup and the menu's frame were changed for the five languages: found as what the paired calls call;
// the menu's input as the function holding its select call, its entry the build's own (mov eax,[ebx+0xB4]). Its rows
// are sprites (0x6F1 + language * 13 + row, pushed for the list's draw), the ninth one's being the first difficulty's
// word: ngb_exitmenu.cpp writes EXIT GAME into it while the main menu is up.
inline const NgbExitMenuSites kNgbExitMenuEu = {
    0x0017AD20, // layout_row
    0x0017AE0C, // row_text_call
    0x001E76D0, // text
    {0x0017B46B, 0x0017B491}, // enter_calls
    0x0017B300, // enter
    0x0017BAB1, // leave_call
    0x0017C100, // leave
    0x0017C0D4, // select_call
    0x0017BB50, // select
    0x0017BF20, // input
    {0x8B, 0x83, 0xB4, 0x00, 0x00, 0x00}, // input_entry: mov eax, dword ptr [ebx + 0xb4]
    6, // input_entry_len
    0x0017AD6C, // spacing_load
    0x00485BAE, // spacing
    0x0017C20D, // draw_call
    0x0017B7A0, // draw
    0x00C32BD0, // menu
    0x00D4CFA0, // pads
    0x001E3FA0, // sound
    0x0022F940, // box
    0x00924A70, // text_on
    0x00924AB6, // column
    0x0045D850, // style1
    0x0045D630, // style2
    0x00E12E90, // language
    0x000006F1, // row_sprites
    0x0000000D, // sprites_per_language
    0x0017BA4B, // row_widths_call
    0x0021C280, // sprite
    0x00906D40, // tex_table
    0x00000590, // tex_count
};
inline const LiveBoxJump kLiveBoxesNgbEu[kLiveBoxJumps] = {
    {0x00301ED5, 0x00301FF4}, {0x00301F29, 0x00301F5B}, {0x003047BC, 0x003047F9},
    {0x00304A58, 0x00304B72}, {0x00304A88, 0x00304AD4}, {0x00304B41, 0x00304B72},
};
inline const PatchSites kPatchSitesNgbEu = {&kNgbExitMenuEu, nullptr, kLiveBoxesNgbEu};

// ---- Ninja Gaiden (2004) -------------------------------------------------------------------------------------------
// the title update 1.06.04
inline const Ng04ExitMenuSites kNg04ExitMenuTu = {
    0x0016FF80, // append
    0x0016FF5C, // ids_write
    0x00171C44, // select
    0x00171D0F, // ids_read2
    0x00171D9C, // select_skip
    0x00171E00, // menu_draw
    0x00170F80, // pad_test
    0x001D5AC0, // text
    0x0021C020, // box
    0x001D31F0, // sound
    0x0020A8C0, // sprite
    0x00988458, // tex_table
    0x00E7AC88, // ids
    0x00E7C5C0, // p2
    0x00E7C221, // count
    0x00DFB5C0, // pad
    0x00E8ECAC, // port
    0x009A4B1C, // text_on
    0x4C5, // tex_count
};
inline const LiveBoxJump kLiveBoxesNg04Tu[kLiveBoxJumps] = {
    {0x002EE385, 0x002EE4A4}, {0x002EE3D9, 0x002EE40B}, {0x002F3F8C, 0x002F3FC9},
    {0x002F4228, 0x002F4342}, {0x002F4258, 0x002F42A4}, {0x002F4311, 0x002F4342},
};
inline const PatchSites kPatchSitesNg04Tu = {nullptr, &kNg04ExitMenuTu, kLiveBoxesNg04Tu};

// the US disc 1.02.04 (the same code as the update, found by its instruction shapes, 2026-10-31)
inline const Ng04ExitMenuSites kNg04ExitMenuDisc = {
    0x00161240, // append
    0x0016121C, // ids_write
    0x00162F01, // select
    0x00162FCC, // ids_read2
    0x00163059, // select_skip
    0x001630C0, // menu_draw
    0x00162240, // pad_test
    0x001C4850, // text
    0x0020A380, // box
    0x001C1F60, // sound
    0x001F8740, // sprite
    0x0096B668, // tex_table
    0x00E5CB88, // ids
    0x00E5E4C0, // p2
    0x00E5E121, // count
    0x00DDD4C0, // pad
    0x00E70BA6, // port
    0x009875DC, // text_on
    0x3DB, // tex_count
};
inline const LiveBoxJump kLiveBoxesNg04Disc[kLiveBoxJumps] = {
    {0x002DA1F5, 0x002DA314}, {0x002DA249, 0x002DA27B}, {0x002DFE1C, 0x002DFE59},
    {0x002E00B8, 0x002E01D2}, {0x002E00E8, 0x002E0134}, {0x002E01A1, 0x002E01D2},
};
inline const PatchSites kPatchSitesNg04Disc = {nullptr, &kNg04ExitMenuDisc, kLiveBoxesNg04Disc};

// the European disc 1.10.05 (compiled anew): tools/map_patches.py ng04disc (2026-12-09), carried over from the US
// disc's sets and checked. The text lookup was changed for the languages: what its 31 paired calls call; the texture
// table by its palettes' dword (+4), its size by the bound checked before its look-ups (0x4C5, as the update's).
inline const Ng04ExitMenuSites kNg04ExitMenuEu = {
    0x001613E0, // append
    0x001613BC, // ids_write
    0x001630A1, // select
    0x0016316C, // ids_read2
    0x001631F9, // select_skip
    0x00163260, // menu_draw
    0x001623E0, // pad_test
    0x001C4F20, // text
    0x0020C7A0, // box
    0x001C2600, // sound
    0x001F9FB0, // sprite
    0x00998BA0, // tex_table
    0x00EAD868, // ids
    0x00EAF1A0, // p2
    0x00EAEE01, // count
    0x00E0B1A0, // pad
    0x00EC1886, // port
    0x009B5264, // text_on
    0x000004C5, // tex_count
};
inline const LiveBoxJump kLiveBoxesNg04Eu[kLiveBoxJumps] = {
    {0x002DCB15, 0x002DCC34}, {0x002DCB69, 0x002DCB9B}, {0x002E277C, 0x002E27B9},
    {0x002E2A18, 0x002E2B32}, {0x002E2A48, 0x002E2A94}, {0x002E2B01, 0x002E2B32},
};
inline const PatchSites kPatchSitesNg04Eu = {nullptr, &kNg04ExitMenuEu, kLiveBoxesNg04Eu};

// the European disc's title update 1.14.05 (built as the US update): tools/map_patches.py ng04tu (2026-12-10), carried
// over from the US update's sets and checked
inline const Ng04ExitMenuSites kNg04ExitMenuEuTu = {
    0x00170180, // append
    0x0017015C, // ids_write
    0x00171E44, // select
    0x00171F0F, // ids_read2
    0x00171F9C, // select_skip
    0x00172000, // menu_draw
    0x00171180, // pad_test
    0x001D5BC0, // text
    0x0021DDC0, // box
    0x001D32A0, // sound
    0x0020BA80, // sprite
    0x009AFBF8, // tex_table
    0x00ECA468, // ids
    0x00ECBDA0, // p2
    0x00ECBA01, // count
    0x00E22DA0, // pad
    0x00EDE48C, // port
    0x009CC2BC, // text_on
    0x000004C5, // tex_count
};
inline const LiveBoxJump kLiveBoxesNg04EuTu[kLiveBoxJumps] = {
    {0x002F06B5, 0x002F07D4}, {0x002F0709, 0x002F073B}, {0x002F62EC, 0x002F6329},
    {0x002F6588, 0x002F66A2}, {0x002F65B8, 0x002F6604}, {0x002F6671, 0x002F66A2},
};
inline const PatchSites kPatchSitesNg04EuTu = {nullptr, &kNg04ExitMenuEuTu, kLiveBoxesNg04EuTu};

// the downloader (the disc's and the update's: the same code; the European disc's too, signed for it)
inline const PatchSites kPatchSitesNg04Downloader = {nullptr, nullptr, nullptr, true};

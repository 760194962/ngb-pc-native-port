// Ninja Gaiden Black: a ninth main-menu row, EXIT GAME (退出游戏 in the Chinese builds), that asks "Exit the game?"
// Ⓐ Yes Ⓑ No in the game's own green box (the one Ranking shows for "create a new Gamertag") and leaves the program on Ⓐ.
// The addresses are the build's (games/patch_sites.h, NgbExitMenuSites; x2.1's below).
//
// The main menu (docs/08, r399-r405):
// - A list object at 0xC075C0 (FUN_0017A8B0): eight 8-byte rows inline at +0x00 {u32 unlock id, u8 +4 / +5 shown,
//   +6 new}, then the list descriptor at +0x40 {rows, count = 8}; the cursor is +0x90. FUN_0017A9C0 (entering the
//   menu) and FUN_0017B570 (leaving it) write the inline rows; the list code reads them through the descriptor:
//   FUN_0017A010 draws, FUN_0017A400 lays a row out (its text is message 0x90000 | (base + row), base 6: rows
//   0x90006-0x9000D; the row spacing comes from the u16 table 0x45A9BA by the number of shown rows, 36 for 8, and the
//   ninth entry of that table is already another value), FUN_00179EC0 moves the cursor.
// - FUN_0017B3E0 (stdcall, the pad port; ebx = the object) runs the menu's input while it is idle: the port's record
//   0xD219A0 + port * 0x78, +8 = buttons pressed this frame, 0x510 select -> FUN_0017B010 (row -> mode through the
//   8-row table 0x3E9D70), 0x220 back -> FUN_0017B260. Sounds: FUN_001E3400(1 move / 5 select / 3 back, 0x40).
// - Text: FUN_001E6AE0 (eax = id, cdecl column): table 0x436240[id >> 16] of {id, column 0, column 1}; x2.1's
//   Chinese is column 0 for 0x9xxxx and column 1 for 0x4xxxx (the hanhua session, 2026-10-22). Codes are x2.1's own
//   two-byte table (退 9ACD 出 8A8D 游 97B1 戏 94E3 要 8EBC 吗 8ACA ？ 8FD7 是 8CCF 否 8ACB, full-width space 8982); ASCII
//   is single bytes and @BA / @BB put the button pictures in.
// - The green box: FUN_0022D920 (cdecl, a struct whose first u16 is a message number in 0x4xxxx), drawn each frame
//   by the Live screens (0x3000BA) as sprites of the 2D lists (r404: message 0x40004 fetched at 0x22D9C2).
//
// The patch: the rows move to a nine-row copy here (refreshed after the two writers), row 8 always shown with the
// message 0x9000E answered as EXIT GAME at FUN_0017A400's own call (0x9000E is Mission mode's name elsewhere); the
// spacing table gets 32 for nine rows; selecting row 8 opens the box instead of FUN_0017B010, and while it is up
// FUN_0017B3E0 draws it and waits for Ⓐ (exit) or Ⓑ (close) instead of moving the menu. Builds without Chinese
// (the US release, the Japanese x2.1) show the English words.
#include "build_profile.h"
#include "code_patch.h"
#include "games/games.h"

#include "common.h"

#include <cstdint>
#include <cstring>

extern "C" {
// Read by the thunks
volatile uint32_t g_exitmenu_list;   // the list descriptor FUN_0017A400 is laying a row out for
volatile uint32_t g_exitmenu_dialog; // 1 while the box is up
uint32_t g_exitmenu_english;         // 1: English only (a build without Chinese)
uint32_t g_exitmenu_desc;            // the main menu's list descriptor (the object + 0x40)
// where the thunks go on: the moved entries of the three hooked functions, the functions of the replaced calls
uint32_t g_exitmenu_layout_go, g_exitmenu_text_go, g_exitmenu_input_go;
uint32_t g_exitmenu_text, g_exitmenu_enter, g_exitmenu_leave, g_exitmenu_select, g_exitmenu_draw;
}

namespace {

const NgbExitMenuSites *g_s;

constexpr uint32_t kRowMessage = 0x0009000E; // the ninth row's text: base 6 + row 8
constexpr uint32_t kBoxMessage = 0x0004F0E1; // the box's text (category 4: the green box adds 0x40000 itself)
// the entries of the layout and the text lookup, the same in every build (the input's are the build's)
constexpr uint8_t kLayoutEntry[] = {0x8B, 0x54, 0x24, 0x08, 0x53, 0x55}; // mov edx,[esp+8]; push ebx; push ebp
constexpr uint8_t kTextEntry[] = {0x53, 0x8A, 0x5C, 0x24, 0x08, 0x57};   // push ebx; mov bl,[esp+8]; push edi

struct Row {
    uint32_t id;
    uint8_t flag[4];
};
Row g_rows[9];
uint16_t g_spacing[16];
uint16_t g_box[8] = {(uint16_t)(kBoxMessage & 0xFFFF)};
uint32_t g_box_frames;

// 退出游戏 / 要退出游戏吗？ then the buttons, as Ranking's 0x40004 lays them out (a blank line, full-width spaces)
const char kRowZh[] = "\x9A\xCD\x8A\x8D\x97\xB1\x94\xE3";
const char kRowEn[] = "EXIT GAME";
const char kBoxZh[] = "\x8E\xBC\x9A\xCD\x8A\x8D\x97\xB1\x94\xE3\x8A\xCA\x8F\xD7\n\n"
                      "\x89\x82\x89\x82\x89\x82\x89\x82\x89\x82\x89\x82\x89\x82\x89\x82\x89\x82\x89\x82"
                      "@BA\x8C\xCF\x89\x82\x89\x82@BB\x8A\xCB";
const char kBoxEn[] = "Exit the game?\n\n                    @BA Yes   @BB No";

using SoundFn = void(__cdecl *)(int, int);
using BoxFn = void(__cdecl *)(void *);
void sound(int id) { ((SoundFn)(uintptr_t)g_s->sound)(id, 0x40); }

// The nine rows from the object's eight (after the game wrote them), and the descriptor pointed at them
extern "C" void __cdecl exitmenu_sync()
{
    uint32_t *desc = (uint32_t *)(uintptr_t)g_exitmenu_desc;
    memcpy(g_rows, (const void *)(uintptr_t)g_s->menu, 8 * sizeof(Row));
    g_rows[8] = {6, {1, 1, 0, 0}}; // unlock id 6 (always), shown, not new
    desc[0] = (uint32_t)(uintptr_t)g_rows;
    desc[1] = 9;
}

extern "C" void __cdecl exitmenu_open()
{
    sound(5);
    g_box_frames = 0;
    g_exitmenu_dialog = 1;
    logf("exit menu: EXIT GAME selected, asking");
}

// One idle frame of the menu while the box is up: Ⓐ / Ⓑ instead of the menu's input
extern "C" void __cdecl exitmenu_frame(uint32_t port)
{
    uint32_t pressed = *(const uint32_t *)(uintptr_t)(g_s->pads + (port & 0xFF) * 0x78 + 8);
    if (g_box_frames++ > 0) { // not the press that opened it
        if (pressed & 0x510) {
            if (!exit_requested()) {
                sound(5);
                logf("exit menu: yes, leaving");
                request_exit(0, "EXIT GAME on the main menu");
            }
        } else if (pressed & 0x220) {
            sound(3);
            g_exitmenu_dialog = 0;
            logf("exit menu: no, back to the menu");
        }
    }
}

// The box, after the menu has drawn its rows (so it is on top). Ranking's set-up (FUN_0022D250) gives the box its
// text: [text_on] = 1 (write the text), [column] = the text column (1, Chinese, when x2.1's [language] is 0), the
// style [style1] / [style2] (1 Chinese, 2 English). They are set for this call only and put back.
extern "C" void __cdecl exitmenu_draw()
{
    if (!g_exitmenu_dialog) return;
    auto *text_on = (uint32_t *)(uintptr_t)g_s->text_on;
    auto *column = (uint8_t *)(uintptr_t)g_s->column;
    auto *style1 = (uint32_t *)(uintptr_t)g_s->style1, *style2 = (uint32_t *)(uintptr_t)g_s->style2;
    bool chinese = !g_exitmenu_english && *(const uint8_t *)(uintptr_t)g_s->language == 0;
    uint32_t old_on = *text_on, old_s1 = *style1, old_s2 = *style2;
    uint8_t old_col = *column;
    *text_on = 1;
    *column = chinese ? 1 : 0;
    *style1 = *style2 = chinese ? 1 : 2;
    ((BoxFn)(uintptr_t)g_s->box)(g_box);
    *text_on = old_on, *column = old_col, *style1 = old_s1, *style2 = old_s2;
}

// FUN_0017A400's entry: note the list it lays a row out for, then its own first instructions
__declspec(naked) void list_thunk()
{
    __asm {
        mov edx, dword ptr [esp + 8]
        mov dword ptr [g_exitmenu_list], edx
        jmp dword ptr [g_exitmenu_layout_go]
    }
}

// FUN_0017A400's text lookup (call FUN_001E6AE0, eax = id, [esp+4] = column): the ninth main-menu row's text
__declspec(naked) void row_text_thunk()
{
    __asm {
        cmp eax, 0x0009000E // kRowMessage (inline assembly takes numbers, not constexpr names)
        jne game
        push edx // kept: LTCG code may count on the lookup leaving it (pop leaves the flags)
        mov edx, dword ptr [g_exitmenu_desc]
        cmp dword ptr [g_exitmenu_list], edx
        pop edx
        jne game
        cmp dword ptr [g_exitmenu_english], 0
        jne english
        cmp byte ptr [esp + 4], 0
        jne english
        mov eax, offset kRowZh
        ret
    english:
        mov eax, offset kRowEn
        ret
    game:
        jmp dword ptr [g_exitmenu_text]
    }
}

// FUN_001E6AE0's entry: the box's text, else its own first instructions
__declspec(naked) void message_thunk()
{
    __asm {
        cmp eax, 0x0004F0E1 // kBoxMessage
        je ours
        jmp dword ptr [g_exitmenu_text_go]
    ours:
        cmp dword ptr [g_exitmenu_english], 0
        jne english
        cmp byte ptr [esp + 4], 1
        jne english
        mov eax, offset kBoxZh
        ret
    english:
        mov eax, offset kBoxEn
        ret
    }
}

// The calls of the two row writers: the original, then the nine rows refreshed
__declspec(naked) void enter_thunk()
{
    __asm {
        call dword ptr [g_exitmenu_enter]
        pushad
        call exitmenu_sync
        popad
        ret
    }
}

__declspec(naked) void leave_thunk()
{
    __asm {
        call dword ptr [g_exitmenu_leave]
        pushad
        call exitmenu_sync
        popad
        ret
    }
}

// The menu's select (call FUN_0017B010, esi = the object): row 8 opens the box
__declspec(naked) void select_thunk()
{
    __asm {
        cmp dword ptr [esi + 0x90], 8
        jne game
        pushad
        call exitmenu_open
        popad
        ret
    game:
        jmp dword ptr [g_exitmenu_select]
    }
}

// FUN_0017B3E0's entry (stdcall, the port): the box's frame while it is up, else its own first instructions
__declspec(naked) void input_thunk()
{
    __asm {
        cmp dword ptr [g_exitmenu_dialog], 0
        jne box
        jmp dword ptr [g_exitmenu_input_go]
    box:
        pushad
        push dword ptr [esp + 0x24] // the port (above the 8 saved registers and the return address)
        call exitmenu_frame
        add esp, 4
        popad
        ret 4
    }
}

// The menu's frame (call FUN_0017AE80, edi = the object: the rows and their cursor): with the box up the rows are
// left out, as Ranking hides its list behind the box (the box is translucent), and the box is drawn instead
__declspec(naked) void draw_thunk()
{
    __asm {
        cmp dword ptr [g_exitmenu_dialog], 0
        jne box
        call dword ptr [g_exitmenu_draw]
    box:
        pushad
        call exitmenu_draw
        popad
        ret
    }
}

// The code each patch replaces, as the build's addresses say it must be (anything else: nothing is patched)
const char *mismatch(const NgbExitMenuSites &s)
{
    uint8_t spacing_load[8] = {0x66, 0x8B, 0x3C, 0x75};
    memcpy(spacing_load + 4, &s.spacing, 4);
    if (!codepatch::is(s.layout_row, kLayoutEntry, sizeof kLayoutEntry)) return "the row layout's entry";
    if (!codepatch::is(s.text, kTextEntry, sizeof kTextEntry)) return "the text lookup's entry";
    if (!codepatch::is(s.input, s.input_entry, s.input_entry_len) || s.input_entry_len < 5) return "the input's entry";
    if (!codepatch::is(s.spacing_load, spacing_load, 8)) return "the row spacing's load";
    if (!codepatch::is_call(s.row_text_call, s.text)) return "the row text's call";
    for (uint32_t c : s.enter_calls)
        if (!codepatch::is_call(c, s.enter)) return "a call of the rows' writer";
    if (!codepatch::is_call(s.leave_call, s.leave)) return "the other call of the rows' writer";
    if (!codepatch::is_call(s.select_call, s.select)) return "the select's call";
    if (!codepatch::is_call(s.draw_call, s.draw)) return "the menu frame's call";
    return nullptr;
}

} // namespace

void install_ngb_exitmenu(const NgbExitMenuSites &s)
{
    if (const char *what = mismatch(s)) {
        logf("exit menu: %s is not as expected in this build; no EXIT GAME row", what);
        return;
    }
    g_s = &s;
    g_exitmenu_english = !(g_cfg.profile && g_cfg.profile->chinese);
    g_exitmenu_desc = s.menu + 0x40;
    g_exitmenu_text = s.text, g_exitmenu_enter = s.enter, g_exitmenu_leave = s.leave;
    g_exitmenu_select = s.select, g_exitmenu_draw = s.draw;
    g_exitmenu_layout_go = codepatch::moved_entry(s.layout_row, sizeof kLayoutEntry);
    g_exitmenu_text_go = codepatch::moved_entry(s.text, sizeof kTextEntry);
    g_exitmenu_input_go = codepatch::moved_entry(s.input, s.input_entry_len);
    if (!g_exitmenu_layout_go || !g_exitmenu_text_go || !g_exitmenu_input_go) {
        logf("exit menu: no memory for the moved entries; no EXIT GAME row");
        return;
    }
    memcpy(g_spacing, (const void *)(uintptr_t)s.spacing, 9 * sizeof(uint16_t)); // 0 rows .. 8 rows
    g_spacing[9] = 32;                                                           // nine rows (36 for eight, -4 a row)
    codepatch::branch(s.layout_row, 0xE9, list_thunk, sizeof kLayoutEntry);
    codepatch::branch(s.row_text_call, 0xE8, row_text_thunk);
    codepatch::branch(s.text, 0xE9, message_thunk, sizeof kTextEntry);
    for (uint32_t c : s.enter_calls) codepatch::branch(c, 0xE8, enter_thunk);
    codepatch::branch(s.leave_call, 0xE8, leave_thunk);
    codepatch::branch(s.select_call, 0xE8, select_thunk);
    codepatch::branch(s.input, 0xE9, input_thunk, s.input_entry_len);
    codepatch::branch(s.draw_call, 0xE8, draw_thunk);
    codepatch::put_u32(s.spacing_load + 4, (uint32_t)(uintptr_t)g_spacing);
    logf("exit menu: EXIT GAME row installed (nine main-menu rows, the box from Ranking)");
}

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
// (the US release, the Japanese x2.1, the European release in each of its languages) show the English words.
// The European release draws the rows as pictures of their words (sprites, NgbExitMenuSites::row_sprites): there the
// ninth row's picture is made from the menu's own letters (below).
#include "build_profile.h"
#include "code_patch.h"
#include "frame_end.h"
#include "games/games.h"
#include "games/ninja_gaiden/xtex.h"

#include "common.h"

#include <cstdint>
#include <cstring>
#include <unordered_map>

extern "C" {
// Read by the thunks
volatile uint32_t g_exitmenu_list;   // the list descriptor FUN_0017A400 is laying a row out for
volatile uint32_t g_exitmenu_dialog; // 1 while the box is up
uint32_t g_exitmenu_english;         // 1: English only (a build without Chinese)
uint32_t g_exitmenu_desc;            // the main menu's list descriptor (the object + 0x40)
// where the thunks go on: the moved entries of the three hooked functions, the functions of the replaced calls
uint32_t g_exitmenu_layout_go, g_exitmenu_text_go, g_exitmenu_input_go;
uint32_t g_exitmenu_text, g_exitmenu_enter, g_exitmenu_leave, g_exitmenu_select, g_exitmenu_draw;
uint32_t g_exitmenu_widths; // the selected row's glow (the European release), called with the row widths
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

// ---- the rows as pictures (the European release) ----------------------------------------------------------------
// Row r is sprite row_sprites + language * sprites_per_language + r; the ninth's (r = 8) is the first difficulty's
// word (NINJA DOG in English; the difficulty selection shows it once that difficulty is open). From the main menu's
// frame to the frame's end (Swap: its sprites are drawn at the end of the frame), that sprite's texture holds EXIT
// GAME, put together from the
// menu's own letters: a monospaced font, 20 pixels a letter, each word centred in its 256 x 32 texture (P8, a palette
// of its own): E, G, A, M, E of NEW GAME, I of MISSIONS, T of OPTIONS, X of the Spanish PROXIMAMENTE; its own picture
// is back at every frame's end, so no other screen ever sees EXIT GAME there. The source pictures are checked by hash (the European release's, 2026-12-10):
// anything else and there is no ninth row.
struct Letter {
    int group, index, chars, cell; // its sprite (language group, row), the letters of that word, which one; group -1: a space
};
const Letter kExitGame[] = {{0, 0, 8, 1}, {5, 6, 12, 3}, {0, 2, 8, 1}, {0, 7, 7, 2}, {-1, 0, 0, 0},
                            {0, 0, 8, 4}, {0, 0, 8, 5}, {0, 0, 8, 6}, {0, 0, 8, 7}};
struct Source {
    int group, index;
    uint32_t pixels, palette; // fnv of the 256 x 32 swizzled pixels and of the palette
};
const Source kSources[] = {{0, 0, 0x300F6E67, 0x336E160E}, {0, 2, 0x7ABD256A, 0x8EE32976},
                           {0, 7, 0x5F4F8471, 0x24791D83}, {5, 6, 0xD4306FEC, 0x5176ECDE}};
constexpr uint32_t kCell = 20, kNinthRow = 8;

uint8_t g_word[512 * 32], g_kept[512 * 32]; // EXIT GAME for that texture, and its own picture while ours is in
const xtex::XTex *g_word_for;               // the texture g_word was made for (its width and palette)
uint8_t *g_word_in;                         // the pixels holding EXIT GAME during the frame (nullptr: none)
uint32_t g_word_len;
bool g_words_logged;

xtex::Sprite row_sprite(uint32_t group, uint32_t index)
{
    return xtex::sprite(g_s->sprite, g_s->tex_table, g_s->tex_count,
                        g_s->row_sprites + group * g_s->sprites_per_language + index);
}

bool word_picture(const xtex::Sprite &s, uint32_t max_width)
{
    return s.tex && s.pal && s.tex->colour() == 0x0B && s.tex->height() == 32 && s.tex->width() <= max_width;
}

// 1 the letters' pictures are the expected ones, 0 not loaded, -1 something else
int letters_state()
{
    for (const Source &c : kSources) {
        xtex::Sprite s = row_sprite(c.group, c.index);
        if (!s.tex) return 0;
        if (!word_picture(s, 256) || s.tex->width() != 256 || xtex::fnv(s.pixels(), 256 * 32) != c.pixels ||
            xtex::fnv(s.pal, 1024) != c.palette)
            return -1;
    }
    return 1;
}

// EXIT GAME into g_word for a texture of that width and palette
void compose(uint32_t width, const uint32_t *pal)
{
    static uint32_t argb[32][512];
    memset(argb, 0, sizeof argb);
    const uint32_t n = sizeof kExitGame / sizeof kExitGame[0], start = (width - kCell * n) / 2;
    xtex::Swz src(256, 32), dst(width, 32);
    for (uint32_t k = 0; k < n; k++) {
        const Letter &l = kExitGame[k];
        if (l.group < 0) continue;
        xtex::Sprite s = row_sprite(l.group, l.index);
        const uint8_t *px = s.pixels();
        uint32_t x0 = (256 - kCell * l.chars) / 2 + kCell * l.cell;
        for (uint32_t y = 0; y < 32; y++)
            for (uint32_t dx = 0; dx <= kCell && x0 + dx < 256; dx++) { // and the column of shadow after the cell
                uint32_t c = s.pal[px[src.at(x0 + dx, y)]], &d = argb[y][start + kCell * k + dx];
                if ((c >> 24) > (d >> 24)) d = c;
            }
    }
    std::unordered_map<uint32_t, uint8_t> to_index;
    for (uint32_t y = 0; y < 32; y++)
        for (uint32_t x = 0; x < width; x++) {
            uint32_t c = argb[y][x];
            auto it = to_index.find(c);
            if (it == to_index.end()) it = to_index.emplace(c, xtex::nearest(pal, c)).first;
            g_word[dst.at(x, y)] = it->second;
        }
}

// Before the menu's frame: the ninth row's picture is EXIT GAME (made once for its texture)
extern "C" void __cdecl exitmenu_words()
{
    if (!g_s->row_sprites || g_word_in) return; // (already in for this frame)
    uint32_t language = *(const uint32_t *)(uintptr_t)g_s->language;
    xtex::Sprite t = row_sprite(language, kNinthRow);
    if (!word_picture(t, 512) || t.tex->width() < kCell * 10) return;
    uint32_t len = t.tex->width() * 32;
    if (g_word_for != t.tex) {
        if (letters_state() <= 0) return;
        compose(t.tex->width(), t.pal);
        g_word_for = t.tex;
        if (!g_words_logged) logf("exit menu: EXIT GAME made for sprite 0x%x's texture (language %u)",
                                  g_s->row_sprites + language * g_s->sprites_per_language + kNinthRow, language);
        g_words_logged = true;
    }
    uint8_t *p = t.pixels();
    memcpy(g_kept, p, len);
    memcpy(p, g_word, len);
    xtex::written(p, len);
    g_word_in = p, g_word_len = len;
}

// At the frame's end: the texture's own picture back
void words_back()
{
    if (!g_word_in) return;
    memcpy(g_word_in, g_kept, g_word_len);
    xtex::written(g_word_in, g_word_len);
    g_word_in = nullptr;
}

// The selected row's glow is as wide as the row's word: the frame gives it this language's eight widths, so for the
// ninth row it read the next language's first (or past them). Nine here: the ninth that of LOAD GAME in English
// (nine letters, as EXIT GAME). Returned in place of the frame's.
extern "C" const float *__cdecl exitmenu_widths(const float *eight)
{
    static float nine[9];
    uint32_t language = *(const uint32_t *)(uintptr_t)g_s->language;
    memcpy(nine, eight, 8 * sizeof(float));
    nine[8] = (eight - language * 8)[1];
    return nine;
}

// The nine rows from the object's eight (after the game wrote them), and the descriptor pointed at them. Where the rows
// are pictures and the letters' are not the expected ones, the eight alone.
extern "C" void __cdecl exitmenu_sync()
{
    uint32_t *desc = (uint32_t *)(uintptr_t)g_exitmenu_desc;
    memcpy(g_rows, (const void *)(uintptr_t)g_s->menu, 8 * sizeof(Row));
    g_rows[8] = {6, {1, 1, 0, 0}}; // unlock id 6 (always), shown, not new
    desc[0] = (uint32_t)(uintptr_t)g_rows;
    desc[1] = 9;
    if (g_s->row_sprites && letters_state() < 0) {
        desc[1] = 8;
        if (!g_words_logged) logf("exit menu: the menu's letters are not the expected pictures; no EXIT GAME row");
        g_words_logged = true;
    }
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

// The frame's call of the selected row's glow (the European release; ebx, esi, eax hold arguments too): [esp+4] the
// list, [esp+8] the row widths, replaced by nine
__declspec(naked) void widths_thunk()
{
    __asm {
        pushad
        push dword ptr [esp + 0x28] // the widths (above the 8 saved registers and the return address, [esp+8])
        call exitmenu_widths
        add esp, 4
        mov dword ptr [esp + 0x28], eax
        popad
        jmp dword ptr [g_exitmenu_widths]
    }
}

// The menu's frame (call FUN_0017AE80, edi = the object: the rows and their cursor): with the box up the rows are
// left out, as Ranking hides its list behind the box (the box is translucent), and the box is drawn instead
__declspec(naked) void draw_thunk()
{
    __asm {
        cmp dword ptr [g_exitmenu_dialog], 0
        jne box
        pushad
        call exitmenu_words
        popad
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
    if (s.row_widths_call && !codepatch::is(s.row_widths_call, {0xE8})) return "the selected row's glow call";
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
    if (s.row_sprites) at_frame_end(words_back);
    if (s.row_widths_call) {
        g_exitmenu_widths = s.row_widths_call + 5 + *(const int32_t *)(uintptr_t)(s.row_widths_call + 1);
        codepatch::branch(s.row_widths_call, 0xE8, widths_thunk);
    }
    codepatch::put_u32(s.spacing_load + 4, (uint32_t)(uintptr_t)g_spacing);
    logf("exit menu: EXIT GAME row installed (nine main-menu rows, the box from Ranking)");
}

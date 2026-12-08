#include "settings.h"

#include "common.h"
#include "games/black/input/bindings.h"
#include "input/padkeys.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace {

std::wstring ini_file() { return g_cfg.port_dir.empty() ? L"black.ini" : g_cfg.port_dir + L"\\black.ini"; }
std::set<std::string> g_cli; // keys given on the command line
std::map<std::string, std::string> g_base; // each key's line as the settings stood once loaded (settings_save)
std::mutex g_lock;           // the menu (window thread) and the exit path may both save

bool cli(const char *key) { return g_cli.count(key) != 0; }

} // namespace

void settings_mark_cli(const char *key) { g_cli.insert(key); }

void load_file();
void take_base();
bool apply_line(const char *line, bool from_cli);

namespace {
std::vector<std::string> g_flag_lines; // the command line's settings (--fov 90 ...) as black.ini lines, in order
std::vector<std::string> g_cli_lines;  // --set key=value, in order (after those: as before, a --set wins over a flag)
}

void settings_cli_set(const std::string &key_value) { g_cli_lines.push_back(key_value); }
void settings_cli_flag(const char *key, const std::string &value) { g_flag_lines.push_back(std::string(key) + " = " + value); }

void settings_load()
{
    // --background (scripted runs) reads no black.ini, so a test's settings come only from its command line; --set
    // gives any of them in black.ini's own form (2026-11-16: a settings sweep wrote black.ini, and every run of it
    // ran with the defaults)
    if (!g_cfg.background) load_file();
    for (const std::string &line : g_flag_lines)
        if (!apply_line(line.c_str(), true)) logf("settings: the command line's %s not understood", line.c_str());
    for (const std::string &kv : g_cli_lines) {
        std::string line = kv;
        size_t eq = line.find('=');
        if (eq != std::string::npos) line = line.substr(0, eq) + " = " + line.substr(eq + 1);
        if (!apply_line(line.c_str(), true)) logf("settings: --set %s not understood", kv.c_str());
        else logf("settings: --set %s", kv.c_str());
    }
    if (!g_cfg.background) take_base();
}

void load_file()
{
    FILE *f = nullptr;
    if (_wfopen_s(&f, ini_file().c_str(), L"r") || !f) return;
    char line[1024];
    while (fgets(line, sizeof line, f)) apply_line(line, false);
    fclose(f);
}

// ---- the settings, each once: its black.ini key, how a value is read, how it is written ----
// One table for reading black.ini (and the command line's settings, which come as black.ini lines), for writing it and
// for knowing which keys exist; its order is the file's (docs/33 stage 3: before, a setting was written four times,
// in Config, the command line, the reading and the writing, and they had drifted apart).

namespace {

struct Setting {
    const char *key;
    void (*read)(const char *val, const char *line); // val: the value's first word; line: the whole line (paths)
    void (*write)(FILE *f, const char *key);         // nullptr: read only (never written)
};

float num(const char *val) { return (float)atof(val); } // the C runtime's default "C" locale: '.' decimals

// The rest of a path line after '=', spaces included, without quotes and the line's end
std::wstring path_value(const char *line)
{
    std::string rest = strchr(line, '=') + 1;
    while (!rest.empty() && strchr(" \t\r\n\"", rest.back())) rest.pop_back();
    size_t b = rest.find_first_not_of(" \t\"");
    return widen(b == std::string::npos ? "" : rest.substr(b));
}

#define BOOL_SETTING(KEY, FIELD)                                                                                        \
    {KEY, [](const char *v, const char *) { g_cfg.FIELD = num(v) != 0; },                                               \
     [](FILE *f, const char *k) { fprintf(f, "%s = %d\n", k, g_cfg.FIELD ? 1 : 0); }}
#define INT_SETTING(KEY, FIELD, LO, HI)                                                                                 \
    {KEY, [](const char *v, const char *) { g_cfg.FIELD = std::clamp(atoi(v), LO, HI); },                               \
     [](FILE *f, const char *k) { fprintf(f, "%s = %d\n", k, g_cfg.FIELD); }}
#define FLOAT_SETTING(KEY, FIELD, LO, HI, FMT)                                                                          \
    {KEY, [](const char *v, const char *) { g_cfg.FIELD = std::clamp(num(v), LO, HI); },                                \
     [](FILE *f, const char *k) { fprintf(f, "%s = " FMT "\n", k, g_cfg.FIELD); }}
#define PATH_SETTING(KEY, FIELD) /* written once given */                                                               \
    {KEY, [](const char *, const char *line) { g_cfg.FIELD = path_value(line); },                                       \
     [](FILE *f, const char *k) { if (!g_cfg.FIELD.empty()) fprintf(f, "%s = %s\n", k, narrow(g_cfg.FIELD).c_str()); }}

const Setting kSettings[] = {
    // the render size: "native" (the window's), a height, or "scale" (the Xbox's times scale)
    {"render",
     [](const char *v, const char *) {
         g_cfg.render_native = !strcmp(v, "native");
         g_cfg.render_h = g_cfg.render_native ? 0 : std::clamp(atoi(v), 0, 8192);
         g_cfg.render_w = 0;
         if (g_cfg.render_h && g_cfg.render_h < 240) g_cfg.render_h = 0;
     },
     [](FILE *f, const char *k) {
         if (g_cfg.render_native) fprintf(f, "%s = native\n", k);
         else if (g_cfg.render_h) fprintf(f, "%s = %d\n", k, g_cfg.render_h);
         else fprintf(f, "%s = scale\n", k);
     }},
    FLOAT_SETTING("render_factor", render_factor, 1.0f, 2.0f, "%.2f"),
    FLOAT_SETTING("scale", scale, 0.5f, 10.0f, "%.3f"),
    BOOL_SETTING("aa", aa),
    {"fps", [](const char *v, const char *) { g_cfg.fps = atoi(v) == 60 ? 60 : 30; },
     [](FILE *f, const char *k) { fprintf(f, "%s = %d\n", k, g_cfg.fps_next ? g_cfg.fps_next : g_cfg.fps); }}, // a menu's choice for the next run wins
    {"widescreen", [](const char *v, const char *) { g_cfg.widescreen = num(v) != 0; },
     [](FILE *f, const char *k) {
         fprintf(f, "%s = %d\n", k, (g_cfg.widescreen_next >= 0 ? g_cfg.widescreen_next != 0 : g_cfg.widescreen) ? 1 : 0);
     }},
    // 0 window, 1 borderless, 2 exclusive
    {"fullscreen",
     [](const char *v, const char *) {
         const float n = num(v);
         g_cfg.display = n == 2 ? DisplayMode::Fullscreen : n == 1 ? DisplayMode::Borderless : DisplayMode::Window;
     },
     [](FILE *f, const char *k) { fprintf(f, "%s = %d\n", k, (int)g_cfg.display); }},
    // where Alt+Enter goes from a window: 1 borderless, 2 exclusive
    {"fullscreen_kind",
     [](const char *v, const char *) { g_cfg.next_fullscreen = num(v) == 2 ? DisplayMode::Fullscreen : DisplayMode::Borderless; },
     [](FILE *f, const char *k) { fprintf(f, "%s = %d\n", k, (int)g_cfg.next_fullscreen); }},
    // 16:9, 16:10, 21:9 (widescreen shapes; 4:3 is widescreen = 0)
    {"aspect",
     [](const char *v, const char *) {
         int w = 0, h = 0;
         if (sscanf_s(v, "%d:%d", &w, &h) == 2 && w > 0 && h > 0 && w * 10 >= h * 15 && w * 10 <= h * 25)
             g_cfg.aspect_w = w, g_cfg.aspect_h = h;
     },
     [](FILE *f, const char *k) { fprintf(f, "%s = %d:%d\n", k, g_cfg.aspect_w, g_cfg.aspect_h); }},
    // the window's client size: "auto" (fit the screen) or WxH
    {"window",
     [](const char *v, const char *) {
         int w = 0, h = 0;
         if (sscanf_s(v, "%dx%d", &w, &h) == 2 && w >= 320 && h >= 240) g_cfg.window_w = w, g_cfg.window_h = h;
         else g_cfg.window_w = g_cfg.window_h = 0;
     },
     [](FILE *f, const char *k) {
         if (g_cfg.window_w > 0 && g_cfg.window_h > 0) fprintf(f, "%s = %dx%d\n", k, g_cfg.window_w, g_cfg.window_h);
         else fprintf(f, "%s = auto\n", k);
     }},
    // "screen" (default) or "window"
    {"fullscreen_res", [](const char *v, const char *) { g_cfg.fs_window_res = !strcmp(v, "window"); },
     [](FILE *f, const char *k) { fprintf(f, "%s = %s\n", k, g_cfg.fs_window_res ? "window" : "screen"); }},
    FLOAT_SETTING("gain", gain, 0.5f, 3.0f, "%.2f"),
    FLOAT_SETTING("gamma", gamma, 0.5f, 3.0f, "%.2f"),
    FLOAT_SETTING("mouse_sens", mouse_sens, 0.1f, 50.0f, "%.3f"),
    BOOL_SETTING("mouse_invert", mouse_invert),
    BOOL_SETTING("reverb", reverb),
    FLOAT_SETTING("reverb_gain", reverb_gain, 0.0f, 8.0f, "%.2f"),
    BOOL_SETTING("hrtf", hrtf),
    BOOL_SETTING("gpfx", gpfx),
    BOOL_SETTING("autoaim", autoaim),
    FLOAT_SETTING("fov", fov, 50.0f, 120.0f, "%.1f"),
    BOOL_SETTING("skipanymovie", skip_movies),
    INT_SETTING("language", language, 1, 9),
    {"audio_mode", [](const char *v, const char *) { g_cfg.audio_mode = !strcmp(v, "mono") ? 1 : !strcmp(v, "surround") ? 2 : 0; },
     [](FILE *f, const char *k) {
         fprintf(f, "%s = %s\n", k, g_cfg.audio_mode == 1 ? "mono" : g_cfg.audio_mode == 2 ? "surround" : "stereo");
     }},
    BOOL_SETTING("audio_ac3", audio_ac3),
    BOOL_SETTING("audio_dts", audio_dts),
    BOOL_SETTING("online", online), // Insignia (project/docs/09); the paths only once given
    PATH_SETTING("online_eeprom", online_eeprom),
    PATH_SETTING("online_hdd", online_hdd),
    PATH_SETTING("online_dns", online_dns),
    {"online_dns_mode",
     [](const char *v, const char *) {
         g_cfg.online_dns_console = !strcmp(v, "console");
         g_cfg.online_dns_pc = !strcmp(v, "insigniadns");
     },
     [](FILE *f, const char *k) {
         fprintf(f, "%s = %s\n", k, g_cfg.online_dns_pc ? "insigniadns" : g_cfg.online_dns_console ? "console" : "insignia");
     }},
    {"online_insigniadns", [](const char *v, const char *) { g_cfg.online_insigniadns = widen(v); },
     [](FILE *f, const char *k) {
         if (!g_cfg.online_insigniadns.empty()) fprintf(f, "%s = %s\n", k, narrow(g_cfg.online_insigniadns).c_str());
     }},
    BOOL_SETTING("seamfill", seam_fill),
    BOOL_SETTING("effectsnative", effects_native),
    // soft shadow edges (d3d/nv2a_psh.cpp; 1: over the host map, 2.2.18)
    {"shadowsoft", [](const char *v, const char *) { g_cfg.shadow_pcf = num(v) != 0 ? 1 : 0; },
     [](FILE *f, const char *k) { fprintf(f, "%s = %d\n", k, g_cfg.shadow_pcf ? 1 : 0); }},
    // ms a frame; -1 off (d3d/shader_cache.cpp)
    {"compile_budget",
     [](const char *v, const char *) {
         const float n = num(v);
         g_cfg.compile_budget_ms = n < 0 ? -1.0 : std::min(n, 100.0f);
     },
     [](FILE *f, const char *k) { fprintf(f, "%s = %g\n", k, g_cfg.compile_budget_ms < 0 ? -1.0 : g_cfg.compile_budget_ms); }},
    // d3d/device.cpp D3DDevice_Swap. The key 2.2.33 and the first 2.2.34 used, present_early, was written as 1 into every
    // player's black.ini while it was on by default; it is not read any more.
    BOOL_SETTING("low_latency_present", present_early),
    BOOL_SETTING("exclusive_60hz", fullscreen_60hz), // exclusive and borderless (common.h)
    BOOL_SETTING("timer_vblank", timer_vblank),      // the launcher's fixed game clock (59.94 Hz)
    BOOL_SETTING("move_flash", move_flash),          // d3d/draw.cpp skip_move_flash
    INT_SETTING("shadow", shadow_scale, 1, 16),
    BOOL_SETTING("vsync", vsync),
    BOOL_SETTING("perfhud", perfhud),
    INT_SETTING("aniso", aniso, 1, 16),
    BOOL_SETTING("multicore", multicore), // the launcher's CPU cores: automatic (experimental)
    INT_SETTING("msaa", msaa, 0, 16),     // MSAA samples (0 off)
    // read only: wider than 16:9, the HUD about the middle, as before
    {"hud_centre", [](const char *v, const char *) { g_cfg.hud_centre = num(v) != 0; }, nullptr},
};

#undef BOOL_SETTING
#undef INT_SETTING
#undef FLOAT_SETTING
#undef PATH_SETTING

const Setting *setting_named(const std::string &k)
{
    for (const Setting &s : kSettings)
        if (k == s.key) return &s;
    return nullptr;
}

} // namespace

// One black.ini line. from_cli: a --set or a command-line setting, which wins over the file and is marked so settings_save
// keeps the file's value
bool apply_line(const char *line, bool from_cli)
{
    char key[64] = "", val[128] = "";
    if (line[0] == '#' || sscanf_s(line, " %63[^= ] = %127s", key, (unsigned)sizeof key, val, (unsigned)sizeof val) != 2) return false;
    std::string k = key;
    if (from_cli) settings_mark_cli(k.c_str());
    else if (cli(k.c_str())) return true; // the command line wins for this run; the file keeps its value (settings_save)
    if (const Setting *s = setting_named(k)) s->read(val, line);
    else if (padkeys::load_ini(k.c_str(), val)) {} // kb_<input> = Key[,Key], padmap_<input> = <input> (Ninja Gaiden Black)
    else bindings::load_ini(k.c_str(), val);       // key_<action> = Key[,Key] (BLACK)
    return true;
}

// Every setting as black.ini lines, in file order: (key, whole line)
void write_all(FILE *f);
std::vector<std::pair<std::string, std::string>> all_lines()
{
    std::vector<std::pair<std::string, std::string>> v;
    std::wstring tmp = ini_file() + L".new";
    FILE *f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"w") || !f) return v;
    write_all(f);
    fclose(f);
    if (_wfopen_s(&f, tmp.c_str(), L"r") || !f) return v;
    char line[1024], key[64];
    while (fgets(line, sizeof line, f))
        if (line[0] != '#' && sscanf_s(line, " %63[^= ]", key, (unsigned)sizeof key) == 1) v.push_back({key, line});
    fclose(f);
    _wremove(tmp.c_str());
    return v;
}

// The settings as loaded: what this run has not changed is not this run's to write (settings_save)
void take_base()
{
    for (auto &kv : all_lines()) g_base[kv.first] = kv.second;
}

// Writes back only what changed in this run (Alt+Enter's fullscreen, the in-game menus) into black.ini as it is now;
// every other line stays as the file has it, so settings the launcher saved while the game ran are not overwritten
// with this run's older values (they were, when the whole file was written). Keys the file lacks are added (the first
// run writes them all); keys given on the command line are this run's only and never written.
void settings_save()
{
    if (g_cfg.background) return;
    std::lock_guard<std::mutex> g(g_lock);
    std::vector<std::string> file; // black.ini's lines now
    FILE *f = nullptr;
    char line[1024], key[64];
    if (!_wfopen_s(&f, ini_file().c_str(), L"r") && f) {
        while (fgets(line, sizeof line, f)) file.push_back(line);
        fclose(f);
    }
    if (file.empty()) file.push_back("# BLACK PC port settings (written by the launcher, the game's menus and on exit)\n");
    auto find = [&](const std::string &k) -> int {
        for (size_t i = 0; i < file.size(); i++)
            if (file[i][0] != '#' && sscanf_s(file[i].c_str(), " %63[^= ]", key, (unsigned)sizeof key) == 1 && k == key) return (int)i;
        return -1;
    };
    // The base follows what this run last wrote: a setting changed and changed back within one run (Alt+Enter to
    // fullscreen and back to a window) was saved at the first change, then matched the value read at the start and was
    // not written again, so the file kept the in-between value (black.ini said fullscreen while the game closed
    // windowed; 2026-11-23, the 2.2.37.9 Alt+Enter test).
    for (auto &kv : all_lines()) {
        if (cli(kv.first.c_str())) continue;
        int at = find(kv.first);
        auto base = g_base.find(kv.first);
        bool changed = base == g_base.end() || base->second != kv.second;
        if (at < 0) file.push_back(kv.second);
        else if (changed) file[at] = kv.second;
        if (at < 0 || changed) g_base[kv.first] = kv.second;
    }
    if (_wfopen_s(&f, ini_file().c_str(), L"w") || !f) return;
    for (const std::string &l : file) fputs(l.c_str(), f);
    fclose(f);
}

void write_all(FILE *f)
{
    for (const Setting &st : kSettings)
        if (st.write) st.write(f, st.key);
    padkeys::save_ini(f);
    bindings::save_ini(f);
}

void settings_dump(const std::wstring &path)
{
    FILE *f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"w") || !f) return;
    for (auto &kv : all_lines()) fputs(kv.second.c_str(), f);
    std::vector<std::string> keys(g_cli.begin(), g_cli.end());
    fputs("# set by the command line:", f);
    for (const std::string &k : keys) fprintf(f, " %s", k.c_str());
    fputs("\n", f);
    fclose(f);
}

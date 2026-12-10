// A title update on the hard disk in place of the disc's program (title_update.h).
#include "title_update.h"

#include "build_profile.h"
#include "common.h"
#include "sha256.h"

#include <windows.h>

#include <cstdio>

TitleUpdate title_update_for(const Xbe &disc, const std::wstring &disc_file)
{
    TitleUpdate t;
    const BuildProfile *as = build_profile_for(sha256_hex(disc.data).c_str());
    if (!as) return t; // not a program the port knows: none of its updates either
    wchar_t title[16];
    swprintf(title, 16, L"%08x", disc.title_id);
    std::wstring file = disc_file.substr(disc_file.find_last_of(L"\\/") + 1);
    std::wstring path = host_full_path(g_cfg.hdd_dir) + L"\\Partition1\\TDATA\\" + title + L"\\$u\\" + file;
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return t;
    t.path = path;
    std::string err;
    if (!t.xbe.load(path, err)) {
        t.why = "not an XBE (" + err + ")";
        return t;
    }
    t.sha256 = sha256_hex(t.xbe.data);
    const BuildProfile *up = build_profile_for(t.sha256.c_str());
    char v[64];
    if (!known_title_update(t.sha256.c_str()))
        t.why = up ? "a known program, not a title update" : "not a build the port knows (SHA-256 " + t.sha256 + ")";
    else if (up->game != as->game || up->program != as->program)
        t.why = std::string("an update of another program (") + up->name + ")";
    else if (!(t.xbe.region & disc.region))
        snprintf(v, sizeof v, "for another region (%x, the disc's %x)", t.xbe.region, disc.region), t.why = v;
    else if (t.xbe.version <= disc.version)
        snprintf(v, sizeof v, "not newer (%08x, the disc's %08x)", t.xbe.version, disc.version), t.why = v;
    else
        t.runs = true;
    return t;
}

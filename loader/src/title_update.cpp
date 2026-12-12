// A title update on the hard disk in place of the disc's program (title_update.h).
#include "title_update.h"

#include "build_profile.h"
#include "common.h"
#include "sha256.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>

// A build of a known game that is not a known build (a newer or the player's own patch of x2.1, say): the known build
// whose layout it has, or nullptr. Patches of Ninja Gaiden Black keep the US release's sections and addresses and
// leave its libraries as they are (build_profile.h), so a profile holds when everything it names is where it says:
// the title id, the replaced library sections, an rdtsc (0F 31) at each trapped site, the initializer tables inside
// the image, SwitchToFiber reading its TLS index, the 16/9 float. Every game patch of the port checks its own bytes
// first (expect()), so one that no longer fits stays off. Ninja Gaiden Black's builds all pass alike: one with x2.1's
// HANZI section runs as x2.1, another as the US release.
const BuildProfile *profile_by_shape(const Xbe &x)
{
    auto fits = [&](const BuildProfile &p) {
        if (p.title_id != x.title_id) return false;
        for (const char *const *s = p.hooked_sections; *s; s++)
            if (!x.section_named(*s)) return false;
        for (int i = 0; i < p.rdtsc_site_count; i++) {
            const uint8_t *b = x.at_va(p.rdtsc_sites[i], 2);
            if (!b || b[0] != 0x0F || b[1] != 0x31) return false;
        }
        for (const InitTableRange &r : p.init_tables)
            if (r.end > r.begin && !x.at_va(r.begin, r.end - r.begin)) return false;
        if (p.switch_to_fiber) { // mov edx, [tls index]
            const uint8_t *b = x.at_va(p.switch_to_fiber, 6);
            uint32_t idx;
            if (!b || b[0] != 0x8B || (memcpy(&idx, b + 2, 4), idx) != p.fiber_tls_index) return false;
        }
        if (p.aspect_const) {
            const uint8_t *b = x.at_va(p.aspect_const, 4);
            float f;
            if (!b || std::fabs((memcpy(&f, b, 4), f) - 16.0f / 9.0f) > 1e-6f) return false;
        }
        return true;
    };
    const BuildProfile *first = nullptr;
    for (const auto &k : kKnownXbes) {
        // the games' own default.xbe builds only (their profiles say the most to check)
        if (k.need != KnownNeed::Main && k.need != KnownNeed::TitleUpdate) continue;
        const BuildProfile *p = k.profile;
        if (!fits(*p)) continue;
        if (p == &kProfileNgbHurricaneX21 || p == &kProfileNgbUs) {
            // x2.1's HANZI section: 0x3000 bytes in the Chinese edition, 0x2000 in the Japanese one (its menus' text
            // and EXIT GAME row follow the edition)
            const XbeSection *h = x.section_named("HANZI");
            if (!h) return &kProfileNgbUs;
            return h->raw_size > 0x2000 ? &kProfileNgbHurricaneX21 : &kProfileNgbHurricaneJp;
        }
        if (!first) first = p;
    }
    return first;
}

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
    bool update = known_title_update(t.sha256.c_str());
    // a patch of the US update (tools/ng04_camera_menu.py) that keeps its layout counts as it
    if (!up && (up = profile_by_shape(t.xbe)) == &kProfileNg04Tu) update = true;
    if (!update)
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

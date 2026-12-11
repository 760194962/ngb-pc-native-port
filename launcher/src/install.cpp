#include "sha256.h"
#include "install.h"

#include <windows.h>
#include <bcrypt.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <iterator>
#include <vector>

namespace install {

namespace {

// XDVDFS: the volume descriptor is at sector 32 of the game partition: "MICROSOFT*XBOX*MEDIA", the root directory's
// sector and size. A directory is a binary tree of entries {u16 left, u16 right (in dwords from the directory's
// start, 0 = none), u32 sector, u32 size, u8 attributes (0x10 = directory), u8 name length, name}, each dword
// aligned; the rest of a sector is padding (0xFF). An extract-xiso image starts with the partition; a full disc
// image has it further in (XGD1 0x18300000, XGD2 0xFD90000, XGD3 0x2080000).
constexpr uint32_t kSector = 2048;
const uint64_t kPartitions[] = {0, 0x18300000ull, 0xFD90000ull, 0x2080000ull};
const char kMagic[] = "MICROSOFT*XBOX*MEDIA";

struct Entry {
    std::wstring path; // relative, with backslashes
    uint64_t offset;   // in the image
    uint32_t size;
    bool dir;
};

bool read_at(HANDLE h, uint64_t off, void *buf, DWORD n)
{
    LARGE_INTEGER li;
    li.QuadPart = (LONGLONG)off;
    DWORD got = 0;
    return SetFilePointerEx(h, li, nullptr, FILE_BEGIN) && ReadFile(h, buf, n, &got, nullptr) && got == n;
}

bool find_partition(HANDLE h, uint64_t *part, uint32_t *root_sector, uint32_t *root_size)
{
    for (uint64_t p : kPartitions) {
        uint8_t vd[kSector];
        if (!read_at(h, p + 32ull * kSector, vd, kSector)) continue;
        if (memcmp(vd, kMagic, 20) || memcmp(vd + 0x7EC, kMagic, 20)) continue;
        memcpy(root_sector, vd + 20, 4);
        memcpy(root_size, vd + 24, 4);
        *part = p;
        return true;
    }
    return false;
}

std::wstring widen(const char *s, size_t n)
{
    std::wstring w;
    for (size_t i = 0; i < n; i++) w += (wchar_t)(uint8_t)s[i]; // XDVDFS names are 8-bit (ASCII in practice)
    return w;
}

bool walk(HANDLE h, uint64_t part, uint32_t sector, uint32_t size, const std::wstring &prefix, std::vector<Entry> &out, int depth);

bool walk_tree(HANDLE h, uint64_t part, const std::vector<uint8_t> &dir, uint32_t off, const std::wstring &prefix,
               std::vector<Entry> &out, int depth, int guard)
{
    if (guard > 100000 || (size_t)off * 4 + 14 > dir.size()) return false;
    const uint8_t *e = &dir[(size_t)off * 4];
    uint16_t left, right;
    uint32_t sector, size;
    memcpy(&left, e, 2);
    memcpy(&right, e + 2, 2);
    memcpy(&sector, e + 4, 4);
    memcpy(&size, e + 8, 4);
    uint8_t attr = e[12], len = e[13];
    if ((size_t)off * 4 + 14 + len > dir.size()) return false;
    if (left && left != 0xFFFF && !walk_tree(h, part, dir, left, prefix, out, depth, guard + 1)) return false;
    std::wstring name = prefix + widen((const char *)e + 14, len);
    bool is_dir = (attr & 0x10) != 0;
    out.push_back({name, part + (uint64_t)sector * kSector, size, is_dir});
    if (is_dir && size && !walk(h, part, sector, size, name + L"\\", out, depth + 1)) return false;
    if (right && right != 0xFFFF && !walk_tree(h, part, dir, right, prefix, out, depth, guard + 1)) return false;
    return true;
}

bool walk(HANDLE h, uint64_t part, uint32_t sector, uint32_t size, const std::wstring &prefix, std::vector<Entry> &out, int depth)
{
    if (depth > 32 || size > 64u * 1024 * 1024) return false;
    std::vector<uint8_t> dir((size + kSector - 1) / kSector * kSector);
    if (!read_at(h, part + (uint64_t)sector * kSector, dir.data(), (DWORD)dir.size())) return false;
    return walk_tree(h, part, dir, 0, prefix, out, depth, 0);
}

bool list(const std::wstring &iso, std::vector<Entry> &out, std::wstring *error)
{
    HANDLE h = CreateFileW(iso.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        *error = L"open";
        return false;
    }
    uint64_t part;
    uint32_t root, root_size;
    bool ok = find_partition(h, &part, &root, &root_size);
    if (!ok) *error = L"not an Xbox disc image";
    else if (!(ok = walk(h, part, root, root_size, L"", out, 0))) *error = L"damaged directory";
    CloseHandle(h);
    return ok;
}

bool make_dirs(const std::wstring &path)
{
    if (CreateDirectoryW(path.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS) return true;
    size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos || slash < 3) return false;
    return make_dirs(path.substr(0, slash)) && (CreateDirectoryW(path.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS);
}

// The programs the port knows (shared/known_xbes.inc, the list the loader reads too): default.xbe tells the edition,
// then the programs it launches must be there. An edition is a bit of the list's editions column.
enum : unsigned {
    E_X21 = 1u << 0,     // the user's Hurricane edition x2.1, Chinese / English
    E_X21JP = 1u << 1,   // ... Japanese / English
    E_BASICX2 = 1u << 2, // the basic edition x2, Chinese / English
    E_US = 1u << 3,      // the US release they are all made from
    E_NG04 = 1u << 4,    // Ninja Gaiden (2004)'s disc
    E_JK = 1u << 5,      // Ninja Gaiden Black's Japan / Korea release
    E_EU = 1u << 6,      // Ninja Gaiden Black's European release
    E_NG04EU = 1u << 7,  // Ninja Gaiden (2004)'s European disc
    E_NG04JPD = 1u << 8, // Ninja Gaiden (2004)'s Japanese shop demo
    E_NGB_US_BASED = E_X21 | E_X21JP | E_BASICX2 | E_US,
};
enum Need { Main, Bundled, Other, TitleUpdate };
const struct {
    const char *sha256;
    const wchar_t *file;
    unsigned editions;
    Need need;
} kKnown[] = {
#define X(sha256, file, editions, need, profile) {sha256, L"" file, editions, need},
#include "known_xbes.inc"
#undef X
};
// Each edition's bit, the launcher's name for it and the name check_game reports
const struct {
    unsigned bit;
    Edition edition;
    const wchar_t *name;
} kEditions[] = {
    {E_X21, Edition::X21, L"x2.1 zh"}, {E_X21JP, Edition::X21Jp, L"x2.1 jp"}, {E_BASICX2, Edition::BasicX2, L"x2 basic"},
    {E_US, Edition::Us, L"US"},        {E_NG04, Edition::Ng04, L"NG2004"}, {E_JK, Edition::JapanKorea, L"Japan / Korea"},
    {E_EU, Edition::Europe, L"Europe"},        {E_NG04EU, Edition::Ng04Europe, L"NG2004 Europe"},
    {E_NG04JPD, Edition::Ng04JpDemo, L"NG2004 Japan demo"},
};

// The programs an edition must have beside default.xbe, in the list's order, each once
std::vector<std::wstring> bundled_files(unsigned bit)
{
    std::vector<std::wstring> out;
    for (const auto &k : kKnown)
        if (k.need == Bundled && (k.editions & bit) && std::find(out.begin(), out.end(), k.file) == out.end()) out.push_back(k.file);
    return out;
}

// Whether hash is one of file's known builds for that edition
bool known_for(const std::wstring &file, const std::string &hash, unsigned bit)
{
    for (const auto &k : kKnown)
        if (k.need == Bundled && (k.editions & bit) && file == k.file && hash == k.sha256) return true;
    return false;
}

// The edition a title update's program belongs to (the list's TitleUpdate entry), or Edition::None
Edition update_edition(const std::string &hash)
{
    for (const auto &k : kKnown)
        if (k.need == TitleUpdate && hash == k.sha256)
            for (const auto &e : kEditions)
                if (k.editions & e.bit) return e.edition;
    return Edition::None;
}

// Ninja Gaiden (2004)'s title updates (the list's TitleUpdate); bit: only one of that edition
bool is_ng04_update(const std::string &hash, unsigned bit = ~0u)
{
    for (const auto &k : kKnown)
        if (k.need == TitleUpdate && hash == k.sha256 && (k.editions & bit)) return true;
    return false;
}

} // namespace

uint64_t image_size(const std::wstring &iso, std::wstring *error)
{
    std::vector<Entry> files;
    if (!list(iso, files, error)) return 0;
    uint64_t total = 0;
    for (const Entry &e : files)
        if (!e.dir) total += e.size;
    return total;
}

bool check_game(const std::wstring &dir, std::wstring *detail, Edition *edition)
{
    if (edition) *edition = Edition::None;
    std::wstring xbe = dir + L"\\default.xbe";
    if (GetFileAttributesW(xbe.c_str()) == INVALID_FILE_ATTRIBUTES) {
        *detail = L"default.xbe: missing";
        return false;
    }
    std::string hash = sha256_file(xbe);
    const auto *main = std::find_if(std::begin(kKnown), std::end(kKnown), [&](const auto &k) { return k.need == Main && hash == k.sha256; });
    const auto *ed = main == std::end(kKnown) ? std::end(kEditions)
                                              : std::find_if(std::begin(kEditions), std::end(kEditions), [&](const auto &e) { return e.bit == main->editions; });
    if (ed == std::end(kEditions)) {
        *detail = L"default.xbe: another build";
        return false;
    }
    const std::vector<std::wstring> files = bundled_files(ed->bit);
    for (const std::wstring &f : files) {
        std::wstring p = dir + L"\\" + f;
        const bool there = GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
        if (is_ng04(ed->edition)) { // (its messages as they were)
            if (!there || !known_for(f, sha256_file(p), ed->bit)) {
                *detail = f + L": missing or another build";
                return false;
            }
            continue;
        }
        if (!there) {
            *detail = f + L": missing";
            return false;
        }
        if (!known_for(f, sha256_file(p), ed->bit)) {
            *detail = f + L": another build";
            return false;
        }
    }
    *detail = std::wstring(ed->name) + L": default.xbe + " + std::to_wstring(files.size());
    if (edition) *edition = ed->edition;
    return true;
}

static bool is_file(const std::wstring &p)
{
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool is_dir(const std::wstring &p)
{
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring ng04_tdata(const std::wstring &hdd) { return hdd + L"\\Partition1\\TDATA\\54430003"; }

DlcStatus dlc_status(const std::wstring &hdd)
{
    DlcStatus st;
    std::wstring t = ng04_tdata(hdd);
    st.update = is_file(t + L"\\$u\\default.xbe");
    if (st.update) st.update_for = update_edition(sha256_file(t + L"\\$u\\default.xbe"));
    auto pack = [&](const wchar_t *id) {
        std::wstring d = t + L"\\$c\\" + id;
        return is_file(d + L"\\ContentMeta.xbx") && is_file(d + L"\\live00.afs");
    };
    st.pack1 = pack(L"5443000300030002");
    st.pack2 = pack(L"5443000300030003");
    return st;
}

static uint64_t tree_bytes(const std::wstring &dir)
{
    uint64_t n = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) n += tree_bytes(dir + L"\\" + fd.cFileName);
        else n += (uint64_t)fd.nFileSizeHigh << 32 | fd.nFileSizeLow;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}

// A content package's name: ContentMeta.xbx holds UTF-16 text after its signed header, "[default]" then
// Name="..." (then the same per language)
static std::wstring content_name(const std::wstring &dir)
{
    HANDLE h = CreateFileW((dir + L"\\ContentMeta.xbx").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return L"";
    std::vector<uint8_t> b(64 * 1024);
    DWORD got = 0;
    ReadFile(h, b.data(), (DWORD)b.size(), &got, nullptr);
    CloseHandle(h);
    b.resize(got & ~1u);
    std::wstring text((const wchar_t *)b.data(), b.size() / 2);
    size_t at = text.find(L"[default]");
    size_t name = text.find(L"Name=\"", at == std::wstring::npos ? 0 : at);
    if (name == std::wstring::npos) return L"";
    name += 6;
    size_t end = text.find(L'"', name);
    if (end == std::wstring::npos || end - name > 64) return L"";
    return text.substr(name, end - name);
}

std::vector<ContentItem> installed_content(const std::wstring &hdd)
{
    std::vector<ContentItem> out;
    std::wstring t = ng04_tdata(hdd);
    if (is_dir(t + L"\\$u")) out.push_back({L"$u", L"", tree_bytes(t + L"\\$u")});
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((t + L"\\$c\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
            std::wstring d = t + L"\\$c\\" + fd.cFileName;
            std::wstring name = content_name(d);
            out.push_back({fd.cFileName, name.empty() ? std::wstring(fd.cFileName) : name, tree_bytes(d)});
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return out;
}

static bool remove_tree(const std::wstring &dir)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
            std::wstring p = dir + L"\\" + fd.cFileName;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) remove_tree(p);
            else {
                SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL);
                DeleteFileW(p.c_str());
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return RemoveDirectoryW(dir.c_str()) != 0;
}

bool remove_content(const std::wstring &hdd, const std::wstring &id, std::wstring *error)
{
    // only the update folder or a content id (16 hex digits) under this title's folder
    bool hex = id.size() == 16 && std::all_of(id.begin(), id.end(), [](wchar_t c) { return iswxdigit(c) != 0; });
    if (id != L"$u" && !hex) {
        *error = L"not a content id: " + id;
        return false;
    }
    std::wstring dir = ng04_tdata(hdd) + (id == L"$u" ? std::wstring(L"\\$u") : L"\\$c\\" + id);
    if (!is_dir(dir)) return true;
    if (!remove_tree(dir)) {
        *error = L"cannot delete " + dir + L" (is the game running?)";
        return false;
    }
    return true;
}

// Copies every file under from into to (folders made), replacing files of the same name.
static bool copy_tree(const std::wstring &from, const std::wstring &to, std::wstring *error)
{
    if (!make_dirs(to)) {
        *error = L"cannot make " + to;
        return false;
    }
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((from + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        std::wstring a = from + L"\\" + fd.cFileName, b = to + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ok = copy_tree(a, b, error);
        else if (!CopyFileW(a.c_str(), b.c_str(), FALSE)) {
            *error = L"cannot copy " + a;
            ok = false;
        } else {
            SetFileAttributesW(b.c_str(), FILE_ATTRIBUTE_NORMAL); // a read-only source stays writable here (the signature)
        }
    } while (ok && FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

// The Hurricane Packs' installers as a list of files: an extracted folder, or the installer as an Xbox disc image (its
// files read from the image, nothing extracted first). Paths relative, with backslashes; Entry::offset 0 for a folder's.
struct DlcSource {
    std::wstring folder, image; // one of them
    std::vector<Entry> files;
};

static void list_folder(const std::wstring &root, const std::wstring &rel, std::vector<Entry> &out, int depth)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((root + L"\\" + rel + L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE || depth > 16) return;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        std::wstring p = rel + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) list_folder(root, p + L"\\", out, depth + 1);
        else out.push_back({p, 0, fd.nFileSizeLow, false});
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static bool open_source(const std::wstring &src, DlcSource &s, std::wstring *error)
{
    if (is_dir(src)) {
        s.folder = src;
        list_folder(src, L"", s.files, 0);
        return true;
    }
    s.image = src;
    std::vector<Entry> all;
    if (!list(src, all, error)) return false;
    for (const Entry &e : all)
        if (!e.dir) s.files.push_back(e);
    return true;
}

// A file of the source copied to dst (its folder made)
static bool copy_out(const DlcSource &s, const Entry &e, const std::wstring &dst, std::wstring *error)
{
    size_t slash = dst.find_last_of(L'\\');
    if (!make_dirs(dst.substr(0, slash))) {
        *error = L"cannot make " + dst.substr(0, slash);
        return false;
    }
    if (!s.folder.empty()) {
        std::wstring from = s.folder + L"\\" + e.path;
        if (!CopyFileW(from.c_str(), dst.c_str(), FALSE)) {
            *error = L"cannot copy " + from;
            return false;
        }
        SetFileAttributesW(dst.c_str(), FILE_ATTRIBUTE_NORMAL); // a read-only source stays writable here (the signature)
        return true;
    }
    HANDLE h = CreateFileW(s.image.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    HANDLE o = h == INVALID_HANDLE_VALUE ? INVALID_HANDLE_VALUE
                                         : CreateFileW(dst.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    bool ok = o != INVALID_HANDLE_VALUE;
    std::vector<uint8_t> buf(4 << 20);
    for (uint64_t done = 0; ok && done < e.size;) {
        DWORD n = (DWORD)std::min<uint64_t>(buf.size(), e.size - done), put = 0;
        ok = read_at(h, e.offset + done, buf.data(), n) && WriteFile(o, buf.data(), n, &put, nullptr) && put == n;
        done += n;
    }
    if (o != INVALID_HANDLE_VALUE) CloseHandle(o);
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    if (!ok) *error = L"cannot copy " + e.path + L" out of the image";
    return ok;
}

static std::string source_sha256(const DlcSource &s, const Entry &e)
{
    if (!s.folder.empty()) return sha256_file(s.folder + L"\\" + e.path);
    HANDLE h = CreateFileW(s.image.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return "";
    std::vector<uint8_t> b(e.size);
    bool ok = read_at(h, e.offset, b.data(), e.size);
    CloseHandle(h);
    return ok ? sha256_hex(b) : "";
}

static std::wstring lower(std::wstring s)
{
    for (wchar_t &c : s) c = (wchar_t)towlower(c);
    return s;
}

bool install_dlc(const std::wstring &src, const std::wstring &hdd, Edition edition, bool *update, std::wstring *error)
{
    *update = false;
    DlcSource s;
    if (!open_source(src, s, error)) return false;
    // Each title update folder: one holding a default.xbe that is a known title update ($u, uNTSC, uPAL); this
    // edition's is copied (shared/known_xbes.inc), never another's
    const auto ed = std::find_if(std::begin(kEditions), std::end(kEditions), [&](const auto &e) { return e.edition == edition; });
    std::wstring update_dir; // relative, with its backslash
    bool any_update = false;
    std::vector<std::wstring> roots; // the folders holding the update folders (the installer's "content")
    for (const Entry &e : s.files) {
        std::wstring p = lower(e.path);
        if (p.size() < 12 || p.compare(p.size() - 12, 12, L"\\default.xbe")) continue;
        std::wstring dir = p.substr(0, p.size() - 11), name = dir.substr(0, dir.size() - 1);
        name = name.substr(name.find_last_of(L'\\') + 1);
        if (name != L"$u" && name != L"untsc" && name != L"upal") continue;
        std::string hash = source_sha256(s, e);
        if (!is_ng04_update(hash)) continue;
        any_update = true;
        roots.push_back(dir.substr(0, dir.size() - name.size() - 1));
        if (ed != std::end(kEditions) && is_ng04_update(hash, ed->bit)) update_dir = e.path.substr(0, dir.size());
    }
    // The packs: every content folder in the $c (v1) or c (v2) beside the update folders, or anywhere when there are
    // none (a folder exported with the packs only)
    auto pack_rel = [&](const std::wstring &p) -> size_t { // where the content id starts, or npos
        std::wstring l = lower(p);
        for (const wchar_t *c : {L"$c\\", L"c\\"})
            for (size_t at = l.find(c); at != std::wstring::npos; at = l.find(c, at + 1)) {
                if (at && l[at - 1] != L'\\') continue;
                std::wstring before = l.substr(0, at);
                if (!roots.empty() && std::find(roots.begin(), roots.end(), before) == roots.end()) continue;
                return at + wcslen(c);
            }
        return std::wstring::npos;
    };
    std::vector<std::pair<const Entry *, std::wstring>> packs; // the file, its path under $c
    for (const Entry &e : s.files) {
        size_t at = pack_rel(e.path);
        if (at != std::wstring::npos && e.path.find(L'\\', at) != std::wstring::npos) packs.push_back({&e, e.path.substr(at)});
    }
    if (!any_update && packs.empty()) {
        *error = L"no Hurricane Packs installer here (content\\$u and $c, or content\\uNTSC, uPAL and c)";
        return false;
    }
    std::wstring t = ng04_tdata(hdd);
    if (!update_dir.empty()) {
        // the update replaces the one installed (its files, of whichever edition, all of them)
        if (is_dir(t + L"\\$u") && !remove_tree(t + L"\\$u")) {
            *error = L"cannot delete " + t + L"\\$u (is the game running?)";
            return false;
        }
        for (const Entry &e : s.files)
            if (e.path.size() > update_dir.size() && !lower(e.path).compare(0, update_dir.size(), lower(update_dir)) &&
                !copy_out(s, e, t + L"\\$u\\" + e.path.substr(update_dir.size()), error))
                return false;
        *update = true;
    }
    for (const auto &p : packs)
        if (!copy_out(s, *p.first, t + L"\\$c\\" + p.second, error)) return false;
    return true;
}

bool export_dlc(const std::wstring &hdd, const std::wstring &dest, std::wstring *made, std::wstring *error)
{
    std::wstring t = ng04_tdata(hdd);
    bool have_u = is_dir(t + L"\\$u"), have_c = is_dir(t + L"\\$c");
    if (!have_u && !have_c) {
        *error = L"nothing installed";
        return false;
    }
    std::wstring out = dest + L"\\Ninja Gaiden DLC Installer\\content";
    if (!make_dirs(out)) {
        *error = L"cannot make " + out;
        return false;
    }
    if (have_u && !copy_tree(t + L"\\$u", out + L"\\$u", error)) return false;
    if (have_c && !copy_tree(t + L"\\$c", out + L"\\$c", error)) return false;
    *made = dest + L"\\Ninja Gaiden DLC Installer";
    return true;
}

void extract(const std::wstring &iso, const std::wstring &dest, Progress &p)
{
    auto fail = [&](const std::wstring &why) {
        std::lock_guard<std::mutex> g(p.lock);
        p.message = why;
        p.state = 3;
    };
    p.state = 1;
    std::vector<Entry> files;
    std::wstring error;
    if (!list(iso, files, &error)) return fail(error);
    uint64_t total = 0;
    int count = 0;
    for (const Entry &e : files)
        if (!e.dir) total += e.size, count++;
    p.total = total;
    p.file_count = count;
    if (!make_dirs(dest)) return fail(L"cannot make " + dest);
    HANDLE h = CreateFileW(iso.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return fail(L"cannot open the image");
    std::vector<uint8_t> buf(4 << 20);
    for (const Entry &e : files) {
        if (p.cancel) {
            CloseHandle(h);
            p.state = 4;
            return;
        }
        std::wstring out = dest + L"\\" + e.path;
        if (e.dir) {
            if (!make_dirs(out)) return CloseHandle(h), fail(L"cannot make " + out);
            continue;
        }
        {
            std::lock_guard<std::mutex> g(p.lock);
            p.message = e.path;
        }
        HANDLE o = CreateFileW(out.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (o == INVALID_HANDLE_VALUE) return CloseHandle(h), fail(L"cannot write " + out);
        uint64_t left = e.size, at = e.offset;
        bool ok = true;
        while (left && ok && !p.cancel) {
            DWORD n = (DWORD)std::min<uint64_t>(left, buf.size()), wrote = 0;
            ok = read_at(h, at, buf.data(), n) && WriteFile(o, buf.data(), n, &wrote, nullptr) && wrote == n;
            left -= n;
            at += n;
            p.done += n;
        }
        CloseHandle(o);
        if (!ok) return CloseHandle(h), fail(L"read / write error at " + e.path);
        p.files++;
    }
    CloseHandle(h);
    if (p.cancel) {
        p.state = 4;
        return;
    }
    std::wstring detail;
    if (!check_game(dest, &detail)) return fail(L"installed, but " + detail);
    p.state = 2;
}

} // namespace install

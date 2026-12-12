// Installing the game from an Xbox disc image (XDVDFS), and checking an installed copy.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace install {

// A worker's state, read by the window while the worker writes it.
struct Progress {
    std::atomic<uint64_t> done{0}, total{0}; // bytes
    std::atomic<int> files{0}, file_count{0};
    std::atomic<int> state{0}; // 0 idle, 1 running, 2 finished, 3 failed, 4 cancelled
    std::atomic<bool> cancel{false};
    std::mutex lock;
    std::wstring message; // the current file, or why it failed (writing or reading)
    bool check_failed = false; // failed: every file written, but the copy's check did not pass (state 3 set after it)
};

// The supported builds (shared/known_xbes.inc): the user's Hurricane edition x2.1 in Chinese / English and in
// Japanese / English, the basic edition x2 (Chinese / English), the original US release they are all made from and
// the Japan / Korea release (the US build signed for its region), the European release (compiled anew, five languages);
// and Ninja Gaiden (2004)'s discs (Ng04, Ng04Europe), a game of its own in the launcher.
// Ng04JpDemo: 2004's Japanese shop demo (one stage, no saves, no Xbox Live: no Hurricane Packs).
// NgbOther / Ng04Other: a default.xbe of another build whose certificate says Ninja Gaiden Black (5443000D) or Ninja
// Gaiden 2004 (54430003), e.g. a patched one: installed and started anyway, the loader matching it to a known build by
// its layout (loader/src/title_update.h profile_by_shape). Its other programs are not checked.
enum class Edition { None, X21, X21Jp, BasicX2, Us, Ng04, JapanKorea, Europe, Ng04Europe, Ng04JpDemo, NgbOther, Ng04Other };
// Whether an edition is Ninja Gaiden (2004)'s (the US disc, the European one, the Japanese demo), not Black's
inline bool is_ng04(Edition e) { return e == Edition::Ng04 || e == Edition::Ng04Europe || e == Edition::Ng04JpDemo || e == Edition::Ng04Other; }

// A supported build is default.xbe and the programs it launches, each with its known SHA-256 (shared/known_xbes.inc;
// the Hurricane editions: four programs, the other Black releases and 2004's discs: two, the 2004 demo: none).
// What a check found: the build, or what is wrong (the launcher words it; detail is the English for tests and logs).
enum class Fault { Ok, NoXbe, UnknownXbe, MissingFile, OtherFile };
struct GameCheck {
    Fault fault = Fault::NoXbe;
    Edition edition = Edition::None; // the build default.xbe is (also when one of its programs is wrong)
    std::wstring file;               // MissingFile / OtherFile: which program
    std::wstring detail;
    bool ok() const { return fault == Fault::Ok; }
};
// An installed copy: the folder dir
GameCheck check_game(const std::wstring &dir);

// What a disc image holds, read from it before anything is written: a game (check: its default.xbe and programs as
// check_game finds them, read inside the image), the Hurricane Packs installer (it holds a known 2004 title update;
// its own default.xbe is the installer), another Xbox image, or no Xbox image at all.
enum class ImageKind { NotXbox, Game, DlcInstaller, Other };
struct ImageInfo {
    ImageKind kind = ImageKind::NotXbox;
    GameCheck check;    // kind Game
    uint64_t bytes = 0; // its files
};
ImageInfo identify_image(const std::wstring &iso);

// Extracts every file of the image into dest (made if missing), then checks the copy (check_game: p.check).
// Runs on the calling thread; progress goes to p. Call it only with an image identify_image found to be a good game.
void extract(const std::wstring &iso, const std::wstring &dest, Progress &p);

// Ninja Gaiden (2004)'s downloadable content on the Xbox hard disk (<hdd>\Partition1\TDATA\54430003): the title update
// 1.06.04 ($u\default.xbe, the program the game program runs when it is there) and Hurricane Packs 1 and 2
// ($c\5443000300030002 and ...0003).
// What the 2004 hard disk holds (TDATA\54430003): the US and the European disc share it (one title ID), the packs ($c)
// serve both, the title update ($u) is one edition's (the US 1.06.04 or the European 1.14.05; the console keeps one)
struct DlcStatus {
    bool update = false;                // a title update in $u (its default.xbe)
    Edition update_for = Edition::None; // whose (shared/known_xbes.inc); None: a build the port does not know
    bool pack1 = false, pack2 = false;
};
DlcStatus dlc_status(const std::wstring &hdd);

// Copies a Hurricane Packs installer's content into <hdd>\Partition1\TDATA\54430003. src: an extracted folder (anywhere
// above its "content") or the installer's disc image (.iso, read in place). Two installers are known:
//   "Ninja Gaiden DLC Installer" (v1): content\$u (the US update 1.06.04) and content\$c\<id> (the hard disk's layout;
//     export_dlc writes it too)
//   "Ninja Gaiden DLC" (Downloadable Content Installer v2; also the "Ninja Gaiden UPD&DLC" image): content\uNTSC (the US
//     update 1.06.04), content\uPAL (the European update 1.14.05), content\c\<id> (packs 1 and 2, three tournament
//     notices)
// The packs always; a title update only the edition's own (shared/known_xbes.inc: never another edition's, none for an
// unknown edition or the demo), replacing the one installed. The game program signs the packs for the console at start
// (loader kernel/k_content.cpp).
struct DlcResult {
    enum State { Done, NotInstaller, Failed } state = Failed; // NotInstaller: src holds neither an update nor packs
    bool update = false; // Done: whether an update was copied
    std::wstring error;  // Failed: why (in English: a file, a folder)
};
DlcResult install_dlc(const std::wstring &src, const std::wstring &hdd, Edition edition);

// What is installed there, to uninstall: the title update (id "$u", no name: the launcher names it) first, then each
// content folder of $c (its id, the name its ContentMeta.xbx gives, e.g. "Hurricane 1" or a notice downloaded in the
// game), with its size on disk.
struct ContentItem {
    std::wstring id, name;
    uint64_t bytes = 0;
};
std::vector<ContentItem> installed_content(const std::wstring &hdd);
// Deletes one of them (its whole folder). *error: why not.
bool remove_content(const std::wstring &hdd, const std::wstring &id, std::wstring *error);

// Everything installed there (the update $u and every content folder of $c: the Hurricane Packs and what the game
// downloaded) copied into <dest>\Ninja Gaiden DLC Installer\content, the installer's layout, so another player installs it
// with install_dlc. The game signs content for its own console when it starts, so the copies work anywhere.
// *made: the folder written. *error: why not.
bool export_dlc(const std::wstring &hdd, const std::wstring &dest, std::wstring *made, std::wstring *error);

} // namespace install

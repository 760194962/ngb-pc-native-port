// A title update on the hard disk in place of the disc's program, as the console chooses: TDATA\<title>\$u\<the same
// file name> runs instead when it is a known title update (shared/known_xbes.inc need TitleUpdate) of the same game and
// program, for the disc's region (the certificates' game regions meet: the US update is not the European disc's) and
// newer (the certificates' versions). Used at start (main.cpp) and before a relaunch into $u (kernel/k_misc.cpp: a
// disc program sent to an update the port does not run would come back as itself, again and again).
#pragma once

#include "xbe.h"

#include <string>

struct BuildProfile;
// A build of a known game that is not a known build (a newer or the player's own patch): the known build whose layout it
// has, or nullptr
const BuildProfile *profile_by_shape(const Xbe &x);

struct TitleUpdate {
    std::wstring path; // TDATA\<title>\$u\<file> on the hard disk; "" when there is none
    bool runs = false; // it runs instead of the disc's program
    std::string why;   // when it is there and does not run: why
    Xbe xbe;           // it, loaded (when there)
    std::string sha256;
};

// The update for this disc program (disc_file: its path in the game folder)
TitleUpdate title_update_for(const Xbe &disc, const std::wstring &disc_file);

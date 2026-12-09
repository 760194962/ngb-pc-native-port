// Ninja Gaiden's keyboard layout in black.ini, one list for the game program (loader input/padkeys.cpp) and the launcher's
// Controls page (launcher keys.h), so what the page writes the game reads: the pad inputs in order, each one's name in
// kb_<name> / padmap_<name>, and its default keys (Windows virtual-key codes; the spelling of a key is keynames.h's).
#pragma once

#include <cstdint>

namespace padlayout {

constexpr int kInputs = 24;  // A B X Y BLACK WHITE LT RT START BACK LTHUMB RTHUMB, the D-pad, the two sticks' four sides
constexpr int kButtons = 12; // A .. RTHUMB: the inputs a PC pad button can be remapped to

inline constexpr const char *kIni[kInputs] = {
    "a",     "b",     "x",      "y",      "black", "white", "lt",    "rt",
    "start", "back",  "lthumb", "rthumb", "dup",   "ddown", "dleft", "dright",
    "lup",   "ldown", "lleft",  "lright", "rup",   "rdown", "rleft", "rright"};

// two keys an input at most; 0 = none. The right stick on the arrow keys (VK_UP 0x26, VK_DOWN 0x28, VK_LEFT 0x25,
// VK_RIGHT 0x27)
inline constexpr uint16_t kDefaults[kInputs][2] = {
    {'L', 0}, {'I', 0}, {'J', 0}, {'K', 0}, {'Z', 0}, {'X', 0}, {'O', 0}, {'Q', 0},
    {'B', 0}, {'V', 0}, {'C', 0}, {'N', 0},
    {'T', 0}, {'G', 0}, {'F', 0}, {'H', 0},
    {'W', 0}, {'S', 0}, {'A', 0}, {'D', 0}, {0x26, 0}, {0x28, 0}, {0x25, 0}, {0x27, 0}};

} // namespace padlayout

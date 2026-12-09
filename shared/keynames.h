// A PC key's name as the settings file spells it ("Space", "J", "F5", "Num3", "0xBA") and back: shared by every game's
// keys (input/padkeys.cpp for Ninja Gaiden, BLACK's input/bindings.cpp) and the launcher's Controls page, so all spell a
// key the same.
#pragma once

#include <cstdint>
#include <string>

namespace keynames {

// A key: a Windows virtual-key code (mouse buttons are VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1/2), or one
// of these.
enum : uint16_t { KEY_NONE = 0, KEY_WHEEL_UP = 0x100, KEY_WHEEL_DOWN = 0x101 };

std::string ini_name(uint16_t k);          // "none" for 0
uint16_t from_ini(const std::string &s);   // 0: none or unknown

} // namespace keynames

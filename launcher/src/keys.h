#pragma once
// Keys on the Controls page. black.ini's inputs, default keys and key spelling are the game program's own
// (shared/padlayout.h, shared/keynames.h), so what the page writes the game reads; here only what the page shows.
#include <windows.h>

#include <cstdint>
#include <string>

#include "keynames.h"
#include "padlayout.h"

namespace keys {

std::wstring display(uint16_t vk);           // what the key box shows; "" for none
uint16_t from_message(WPARAM vk, LPARAM lp); // a WM_KEYDOWN / WM_SYSKEYDOWN key, Shift / Ctrl / Alt as left or right

} // namespace keys

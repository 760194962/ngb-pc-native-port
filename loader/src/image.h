#pragma once

#include "common.h"

class Xbe;

// Map the XBE over black.exe's own image (which owns the XBE's address range). Copies the headers and
// preloaded sections; inserted-file sections are loaded later by XeLoadSection.
bool image_map(const Xbe &xbe);
const Xbe *image_xbe();

// Telling return addresses on a stack apart, by the program running (no build's addresses written in):
// the game's own code, its first section up to the first library section the port replaces (D3D);
bool in_game_code(uint32_t addr);
// and anything of the XBE's image, its libraries' code too.
bool in_xbe_image(uint32_t addr);

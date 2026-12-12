// What each game's own code (games/<game>/) offers the loader: installed from main.cpp as game_features.cpp's
// Patches say, for that game's programs only (docs/33 stage 2). BLACK's own patches have their headers in games/black/.
#pragma once

#include <cstdint>

#include "games/patch_sites.h"

// Ninja Gaiden Black (games/ngb/)
void install_ngb_exitmenu(const NgbExitMenuSites &s); // the main menu's EXIT GAME row (ngb_exitmenu.cpp)
void install_ngb_aspect();   // black.ini aspect 16:10 / 21:9 (ngb_aspect.cpp)
void install_music51_fix(uint32_t text_va, uint32_t text_size); // the music player's six channels at -96 dB (ngb_music51.cpp)

// Ninja Gaiden (2004) (games/ng04/)
void install_ng04_exitmenu(const Ng04ExitMenuSites &s); // the title menu's EXIT GAME row (ng04_exitmenu.cpp)

// Both Ninja Gaiden games (games/ninja_gaiden/)
// Ⓐ cancels the Xbox Live boxes (Black's Ranking, 2004's Master Ninja Tournament) instead of opening the dashboard; 2004's
// downloader goes back instead (ngb_livedash.cpp)
void install_live_boxes(const PatchSites &s);
void install_cpu_textures(uint32_t text_va, uint32_t text_size); // the ripple textures Ninja Gaiden makes on the CPU, made once, then copied (ngb_cpu_textures.cpp)
void install_saved_volumes(uint32_t text_va, uint32_t text_size); // the saved sound volumes at a cold start (ngb_sound_boot.cpp)

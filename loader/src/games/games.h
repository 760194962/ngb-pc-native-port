// What each game's own code (games/<game>/) offers the loader: installed from main.cpp as game_features.cpp's
// Patches say, for that game's programs only (docs/33 stage 2). BLACK's own patches have their headers in games/black/.
#pragma once

#include <cstdint>

// Ninja Gaiden Black (games/ngb/)
void install_ngb_exitmenu(); // the main menu's EXIT GAME row (ngb_exitmenu.cpp)
void install_ngb_aspect();   // black.ini aspect 16:10 / 21:9 (ngb_aspect.cpp)
void install_music51_fix(uint32_t text_va, uint32_t text_size); // the music player's six channels at -96 dB (ngb_music51.cpp)

// Ninja Gaiden (2004) (games/ng04/)
void install_ng04_exitmenu(); // the title menu's EXIT GAME row (ng04_exitmenu.cpp)

// Both Ninja Gaiden games (games/ninja_gaiden/)
void install_ngb_livedash();  // Ⓐ cancels Ranking's Xbox Live boxes instead of opening the dashboard (ngb_livedash.cpp)
void install_ng04_livedash(); // the same in Ninja Gaiden (2004)'s Master Ninja Tournament (ngb_livedash.cpp)
void install_cpu_textures(uint32_t text_va, uint32_t text_size); // the ripple textures Ninja Gaiden makes on the CPU, made once, then copied (ngb_cpu_textures.cpp)
void install_saved_volumes(uint32_t text_va, uint32_t text_size); // the saved sound volumes at a cold start (ngb_sound_boot.cpp)

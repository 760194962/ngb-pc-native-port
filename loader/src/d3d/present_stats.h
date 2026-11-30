// What the screen showed: the swap chain's present statistics (IDirect3DSwapChain9Ex::GetPresentStats). They exist for
// flip chains on a device made with D3DCREATE_ENABLE_PRESENTSTATS -- exclusive fullscreen and a window by flip
// (host.cpp) -- and say which Present reached the screen at which refresh. Before 2.3.1 the program only knew when it
// presented; what the player saw took a capture tool (tools/frame_dup.cpp).
//
// The log, every minute: Presents shown, never shown, shown again, and how many refreshes after its Present each was
// shown. Early frames (low-latency present) are judged here and the result goes to the gate (frame_clock::early_shown).
#pragma once

#include <cstdint>

namespace present_stats {

// Swap, right after a Present: its time and its tick's (QueryPerformanceCounter), whether it went before the tick
void after_present(int64_t sent, int64_t tick, bool early);
// The device was made again or Reset: Present ids and the refresh grid start over
void restart();
// Whether statistics come on this swap chain (a window by flip whose GPU's frames are copied to another's has none)
bool live();

} // namespace present_stats

// Work a game patch does when the game ends a frame (D3DDevice_Swap: the frame's drawing, the deferred 2D sprites too,
// is done by then). Registered once at install; run in the order registered.
#pragma once

using FrameEndFn = void (*)();
void at_frame_end(FrameEndFn fn);
void run_frame_end(); // d3d/device.cpp, at Swap

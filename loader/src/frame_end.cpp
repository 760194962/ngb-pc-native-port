// Work a game patch does when the game ends a frame (frame_end.h).
#include "frame_end.h"

namespace {
FrameEndFn g_fns[4];
int g_count;
} // namespace

void at_frame_end(FrameEndFn fn)
{
    if (g_count < (int)(sizeof g_fns / sizeof g_fns[0])) g_fns[g_count++] = fn;
}

void run_frame_end()
{
    for (int i = 0; i < g_count; i++) g_fns[i]();
}

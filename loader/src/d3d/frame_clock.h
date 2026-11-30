// The game's vblank clock: when the emulated vblank comes (device.cpp vblank_thread signals the game at each tick).
//
// A timer that never waits on the display. When the window's display refreshes at a whole multiple of a rate near the
// console's 59.94 Hz, the timer follows that display's vblanks (frame_clock_model.h): its period becomes 1, 2, 3...
// refreshes and every tick falls the same short time after a vblank, so each frame is shown for the same number of
// refreshes in a window, borderless or exclusive fullscreen alike. The display's phase comes from its scanline
// (D3DKMTGetScanLine: no wait) and its timing from QueryDisplayConfig. Anywhere else the tick is the console's 59.94 Hz.
//
// This replaces the 2.2.x clock: DwmFlush in a 60 Hz window (the tick waited on the compositor, returning 0.9-5.2 ms
// after the vblank) and a free 59.94 Hz timer everywhere else, which at 60.008 Hz showed a frame twice every ~14 s in
// exclusive fullscreen.
#pragma once

#include <cstdint>

namespace frame_clock {

// Runs on the vblank thread
class Ticker {
public:
    Ticker();
    int64_t wait();   // sleeps until the next tick; its time (QueryPerformanceCounter)
    void after_tick(); // readings, the display's timing, the next tick's time, the log
private:
    struct Impl;
    Impl *d;
};

// The tick period now, s (59.94 Hz, or the followed display's refreshes): what pace_swap expects before a target vblank
double tick_period();

// Swap, just before a Present (tick: the last tick's QueryPerformanceCounter time). Notes how long after it the Present
// comes, and holds it where the screen may refresh when a frame comes (decided every 2 s): with a variable refresh rate
// the screen shows each frame as it is presented, and the game presents 0.3-4 ms after the tick (it often waits for the
// vblank, then draws): G-SYNC at 165 Hz showed 60 frames a second spread over 14-19 ms (30% within 16.2-17.2 ms,
// 2026-11-26). There the Present waits until the same time after every tick (what most frames take, plus a margin), so
// the screen refreshes as evenly as the ticks come. A frame presented before its tick (present_before_tick, `early`) is
// held from the tick before in the same way; on G-SYNC / FreeSync at a rate the clock could follow (60 Hz modes) only such
// frames are held (frame_clock.cpp decide_hold).
void before_present(int64_t tick, bool early);

// Low-latency present (black.ini low_latency_present; Swap calls this only with it on, after the first 300 frames):
// whether the frame, ready at `now` (QueryPerformanceCounter time), is presented now instead of after its tick. Without
// it the picture goes out at the tick and reaches the screen a refresh later; early it can reach the screen at the
// refresh before the tick. The question is what a frame that misses that refresh does to the picture:
// - a queue of flips -- exclusive fullscreen with vsync, a window by flip (host.cpp) -- shows the frame a refresh late
//   and the next one in its own refresh: one picture twice, none lost. Only there does a frame go early:
//   - the display followed (60 Hz class, and 120 / 240 Hz): when the frame is ready a margin before the first refresh
//     after the last tick: 4 ms, or learned from what reached the screen (frame_shown). After a miss every frame waits
//     for its tick until 120 in a row would have made it, so a slow PC goes back to the tick instead of repeating
//     pictures. At 120 Hz that refresh is ~7 ms after the tick, at 240 Hz ~3.7 ms: there few or no frames make it.
//   - the display not followed (a fixed 144 / 165 Hz, G-SYNC / FreeSync, the fixed game clock): there is no refresh to
//     make; the frame goes now, held where the screen refreshes when a frame comes (before_present).
// - a window by COPY (the compositor copies the newest picture at each refresh): a frame that misses is shown a refresh
//   late and the next one in the same refresh, one picture twice and one never (2.2.34's windowed complaint; measured in
//   2.3: 13-16 of each a 150 s). Never early.
// - exclusive fullscreen without vsync: the Present is where the picture tears, and the tick puts that in the blanking
//   (target_phase). Never early.
// Leaving the queue of flips (Alt+Enter, a device without vsync) forgets the misses.
// In exclusive fullscreen the queue keeps whatever schedule it has: once one frame missed its refresh and was shown a
// refresh late, every later frame presented early queued behind the one before it and was shown on the late schedule
// too, early or not -- a refresh of lag for each miss, kept until a hitch emptied the queue (Iris Xe, 60 Hz, 2026-11-30,
// present statistics: frames shown 1 / 2 / 3 refreshes after their Present 720 / 293 / 1906, after 3 falls back; the
// 2.3.0 figures, 16.6 -> 1-5 ms, were the pad's age at the Present, not on the screen). So a frame goes early only when
// the one before it was presented before this tick's refresh began; when it was not (back from waiting), this frame is
// dropped (Drop: not presented) and the next one is on the early schedule: one picture lost on each return, as the
// compositor does for a window by flip.
enum class Early : uint8_t { Wait, Now, Drop };
Early present_before_tick(int64_t now);
// present_stats, a frame on the screen: its Present and when it was shown (0: never), from the tick it was presented
// after (QueryPerformanceCounter units), and whether it went early. An early frame shown later than early frames are
// widens the margin when it was presented close to the deadline, and makes the gate fall back either way; early frames
// that reach the screen no sooner than frames that wait turn going early off for a while (frame_clock.cpp EarlyGate).
void frame_shown(int64_t sent, int64_t shown, bool early);
// present_stats: a new swap chain (a Reset, a new device): what the screen said of the last one no longer holds
void early_restart();

// Whether the display keeps a fixed refresh: false when neither its scanline nor the compositor's vblanks hold a grid,
// as with G-SYNC / FreeSync (frame_clock.cpp no_fixed_refresh); present_stats then counts nothing by refresh
bool display_keeps_fixed_refresh();

// A refresh rate the clock can follow, as Windows and Direct3D 9 list modes in whole Hz: a whole multiple of ~60
// (59/60/61, 119/120/121, 239/240/241...; 59.94 Hz modes are listed as 59 or 60). Which mode exclusive and borderless
// fullscreen keep (host.cpp exclusive_mode, display_refresh.cpp); the clock itself checks the exact rate.
inline bool followable_hz(unsigned hz)
{
    int k = (int)((hz + 30) / 60);
    return k >= 1 && k <= 8 && (int)hz - 60 * k <= k && 60 * k - (int)hz <= k;
}

} // namespace frame_clock
